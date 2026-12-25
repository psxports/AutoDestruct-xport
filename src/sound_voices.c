#include "sound_voices.h"
#include "sound_bank.h"
#include "game_trig.h"
#include "psx.h"
#include <stdlib.h>

enum { FIRST_LOOP = 14, VOICE_COUNT = 24 };

typedef struct
{
    SpuVoiceAttr attrib;
    SpuVolume volume;
    uint8 reverb;
    sint16 pitch;
    uint32 distance;
    ACTOR *emitter;
    sint8 *status;
} SOUND_VOICE;

typedef struct
{
    sint32 left, right, angle;
} SOUND_DIRECTION;

VEHICLE_AUDIO vehicle_audio = {.engine = -1, .road = -1, .nitro = -1, .skid = -1};
static SOUND_VOICE voices[VOICE_COUNT];
static uint32 last_voice;
static uint8 attenuation[256], panning[256];
static const GAME_ROTATION listener_matrix = {0};

static SOUND_VOICE *sound_voice(uint32 idx)
{
    XASSERT(idx < VOICE_COUNT);
    if (idx >= VOICE_COUNT)
        abort();
    return &voices[idx];
}

static void sound_detach(SOUND_VOICE *voice)
{
    if (voice->emitter)
        release_object_block(&voice->emitter->block);
    voice->emitter = NULL;
    voice->status = NULL;
}

void sound_release_emitters(void)
{
    for (uint32 i = FIRST_LOOP; i < VOICE_COUNT; ++i)
    {
        sound_detach(&voices[i]);
    }
}

void sound_reset_voices(void)
{
    sound_release_emitters();
    for (uint32 i = 0; i < 128; ++i)
    {
        attenuation[i] = (i * 96u) / 128u;
        attenuation[128 + i] = 96u - (i * 96u) / 128u;
        panning[i] = i / 4u;
        panning[128 + i] = 31u - i / 4u;
    }
    for (uint32 i = 0; i < VOICE_COUNT; ++i)
    {
        voices[i].volume = (SpuVolume){0};
        voices[i].reverb = 0;
    }
}

void sound_reverb_set(uint32 idx, uint8 enabled)
{
    sound_voice(idx)->reverb = enabled;
}

uint32 sound_reverb_enabled(uint32 idx)
{
    return sound_voice(idx)->reverb != 0;
}

void sound_stop_voice(sint16 idx)
{
    FUNCTION_MARKER(0x80035988u, "1.EXE");
    if (idx < 0 || idx >= VOICE_COUNT)
        return;
    SOUND_VOICE *voice = &voices[idx];
    SpuSetKey(0, 1u << idx);
    voice->attrib.volume = (SpuVolume){0};
    SpuSetVoiceAttr(&voice->attrib);
    voice->volume = (SpuVolume){0};
}

static SOUND_DIRECTION sound_direction(const uint32 *pos, uint32 with_angle)
{
    SHORT_POINT offset = {.x = -136};
    uint32 delta[3];
    uint32 dx = camera_view.pos[0] - pos[0];
    uint32 dz = camera_view.pos[2] - pos[2];
    SOUND_DIRECTION dir;
    camera_rotate_offset(&listener_matrix, &offset, delta);
    dir.left = (sint32)vector_length(dx + delta[0], dz + delta[2]);
    offset.x = 136;
    camera_rotate_offset(&listener_matrix, &offset, delta);
    dir.right = (sint32)vector_length(dx + delta[0], dz + delta[2]);
    dir.angle = with_angle ? (vector_bearing(dx, dz) - camera_view.listener_yaw) & 4095u : 0;
    if (dir.angle >= 2049)
        dir.angle -= 4096;
    return dir;
}

static sint32 sound_level(SOUND_DIRECTION dir)
{
    return (sint32)((uint32)dir.left + (uint32)dir.right) >> 7;
}

static sint16 sound_channel_volume(sint32 distance, sint32 pan)
{
    sint32 idx = (distance >> 6) + 128;
    if (idx < 0)
        idx = 0;
    if (idx > 255)
        idx = 255;
    sint32 level = (((sint32)attenuation[idx] << 7) + pan * 128) >> 1;
    level *= sound_mix.effects;
    sint64 product = (sint64)level * (sint32)0x80020009u;
    level = ((sint32)((uint32)(product >> 32) + (uint32)level) >> 13) - (level >> 31);
    return (level & 0x8000) ? 0 : (sint16)level;
}

static void sound_pan(SpuVoiceAttr *attrib, SOUND_DIRECTION dir)
{
    sint32 pan = panning[(uint8)(dir.angle >> 3)];
    attrib->volume.left = sound_channel_volume(dir.right, dir.angle > 0 ? -pan : pan);
    attrib->volume.right = sound_channel_volume(dir.left, dir.angle < 0 ? -pan : pan);
}

static void sound_position_once(const uint32 *pos, SpuVoiceAttr *attrib)
{
    FUNCTION_MARKER(0x80035CD0u, "1.EXE");
    SOUND_DIRECTION dir = sound_direction(pos, 1);
    sint32 level = sound_level(dir);
    if ((uint32)(level ? level + 126 : 127) < 253u)
        sound_pan(attrib, dir);
}

static sint16 sound_volume(sint32 volume)
{
    sint32 scale = (sound_mix.effects * 16383) / 16384;
    return (sint16)((scale * volume) / 256);
}

static void sound_prepare(uint32 idx, sint16 sample, uint16 pitch)
{
    SpuVoiceAttr *attrib = &voices[idx].attrib;
    attrib->mask = 0x93;
    attrib->pitch = pitch;
    attrib->loop_addr = sound_sample_address(sample);
    attrib->voice = 1u << idx;
    attrib->addr = attrib->loop_addr;
    attrib->volume = (SpuVolume){0};
}

uint32 sound_play(sint16 sample, uint16 pitch, uint8 volume, const uint32 *pos)
{
    FUNCTION_MARKER(0x80035A08u, "1.EXE");
    sint32 idx;
    do
    {
        last_voice = (last_voice + 1u) % FIRST_LOOP;
        idx = (sint32)last_voice;
    } while (vehicle_audio.engine == idx || vehicle_audio.road == idx || vehicle_audio.nitro == idx || vehicle_audio.skid == idx);
    sound_prepare(last_voice, sample, pitch);
    SOUND_VOICE *voice = &voices[idx];
    SpuVoiceAttr *attrib = &voice->attrib;
    if (pos)
    {
        sound_position_once(pos, attrib);
        sint32 left = attrib->volume.left;
        sint32 right = attrib->volume.right;
        attrib->volume.left = left < 0x4000 ? (sint16)(left * 3) : 0x3FFF;
        attrib->volume.right = right < 0x4000 ? (sint16)(right * 3) : 0x3FFF;
    }
    else
        attrib->volume.left = attrib->volume.right = sound_volume(volume);
    voice->volume = attrib->volume;
    SpuSetVoiceAttr(attrib);
    SpuSetReverbVoice(voice->reverb != 0, attrib->voice);
    SpuSetKey(0, attrib->voice);
    SpuSetKey(1, attrib->voice);
    return last_voice;
}

uint32 sound_set_pitch(sint16 idx, uint16 pitch)
{
    FUNCTION_MARKER(0x80036188u, "1.EXE");
    if (SpuGetKeyStatus(1u << ((uint32)idx & 31u)) != 1)
        return 0xFFFFFFFFu;
    SpuVoiceAttr *attrib = &sound_voice((uint32)idx)->attrib;
    attrib->pitch = pitch;
    SpuSetVoiceAttr(attrib);
    return (uint32)idx;
}

uint32 sound_set_volume(sint16 idx, sint16 volume)
{
    FUNCTION_MARKER(0x800361FCu, "1.EXE");
    if (SpuGetKeyStatus(1u << ((uint32)idx & 31u)) != 1)
        return 0xFFFFFFFFu;
    SpuVoiceAttr *attrib = &sound_voice((uint32)idx)->attrib;
    attrib->volume.left = attrib->volume.right = sound_volume(volume);
    SpuSetVoiceAttr(attrib);
    return (uint32)idx;
}

void sound_start_vehicle(void)
{
    FUNCTION_MARKER(0x800375F0u, "1.EXE");
    last_voice = 3;
    sound_play(10, 2048, 0, NULL);
    if (vehicle_audio.nitro != -1)
    {
        vehicle_audio.nitro = -1;
        vehicle_audio.nitro = (sint16)sound_play(58, 2048, 192, NULL);
    }
    vehicle_audio.skid = -1;
    vehicle_audio.road = -1;
    vehicle_audio.road = (sint16)sound_play(43, 2048, 128, NULL);
    vehicle_audio.engine = -1;
    vehicle_audio.engine = (sint16)sound_play(12, 2048, 128, NULL);
}

static uint32 sound_distance(const uint32 *pos)
{
    return vector_length(camera_view.pos[0] - pos[0], camera_view.pos[2] - pos[2]);
}

static uint32 sound_in_range(SOUND_VOICE *voice)
{
    FUNCTION_MARKER(0x80036434u, "1.EXE");
    const uint32 *pos = voice->emitter->draw.position;
    SOUND_DIRECTION dir = sound_direction(pos, 0);
    voice->distance = sound_distance(pos);
    return (uint32)sound_level(dir) + 126u < 253u;
}

static uint32 sound_update_emitter(const uint32 *pos, uint32 idx)
{
    FUNCTION_MARKER(0x80036584u, "1.EXE");
    static const uint8 factors[] = {
        1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9,
        9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17,
        17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 23, 24, 24, 25,
        25, 26, 26, 27, 27, 28, 28, 29, 29, 30, 30, 31, 31, 32, 32, 0
    };
    SOUND_DIRECTION dir = sound_direction(pos, 1);
    uint32 distance = sound_distance(pos);
    SOUND_VOICE *voice = sound_voice(idx);
    sint32 change = (sint32)(distance - voice->distance) >> 1;
    if (change >= 128)
        change = 127;
    if (change < -127)
        change = -127;
    sint32 level = sound_level(dir);
    uint32 band = (uint32)(voice->pitch >> 8);
    if (band >= sizeof(factors))
        abort();
    if (!level)
        level = 1;
    if (SpuGetKeyStatus(1u << idx) != 1 || (uint32)level + 126u >= 253u)
        return 0;
    voice->attrib.pitch = (uint16)(voice->pitch - change * factors[band]);
    sound_pan(&voice->attrib, dir);
    voice->distance = distance;
    return voice->attrib.volume.right != 0;
}

uint32 sound_start_loop(ACTOR *actor, sint8 *status, sint16 pitch, sint16 sample)
{
    FUNCTION_MARKER(0x800369E0u, "1.EXE");
    if (vehicle_audio.enabled != 1 || *status >= 0)
        return 0xFFFFFFFFu;
    uint32 idx;
    for (idx = FIRST_LOOP; idx < VOICE_COUNT; ++idx)
    {
        sint32 key = SpuGetKeyStatus(1u << idx);
        if (!key || key == 3)
            break;
    }
    if (idx == VOICE_COUNT)
        return 0xFFFFFFFFu;
    SOUND_VOICE *voice = &voices[idx];
    retain_object_block(&actor->block);
    sound_detach(voice);
    voice->emitter = actor;
    voice->pitch = pitch;
    voice->status = status;
    *status = (sint8)idx;
    sound_prepare(idx, sample, (uint16)pitch);
    if (!sound_in_range(voice))
    {
        *status = -2;
        sound_detach(voice);
        return 0xFFFFFFFEu;
    }
    SpuSetVoiceAttr(&voice->attrib);
    SpuSetKey(1, 1u << idx);
    return idx;
}

void sound_update_loops(void)
{
    FUNCTION_MARKER(0x80036BE4u, "1.EXE");
    for (uint32 i = FIRST_LOOP; i < VOICE_COUNT; ++i)
    {
        SOUND_VOICE *voice = &voices[i];
        if (!voice->status || *voice->status < 0)
            continue;
        uint32 idx = (uint32)*voice->status;
        SpuGetKeyStatus(1u << (idx & 31u));
        if (!sound_update_emitter(voice->emitter->draw.position, idx))
        {
            SpuSetKey(0, 1u << idx);
            *voice->status = -2;
            sound_detach(voice);
        }
        else
            SpuSetVoiceAttr(&voices[idx].attrib);
    }
}

uint32 sound_stop_loop(sint8 *status)
{
    FUNCTION_MARKER(0x80036CFCu, "1.EXE");
    if (*status < 0)
        return (uint32)*status;
    uint32 idx = (uint32)*status;
    SOUND_VOICE *voice = sound_voice(idx);
    SpuSetKey(0, 1u << idx);
    sound_stop_voice((sint16)idx);
    *status = -2;
    sound_detach(voice);
    return 0xFFFFFFFEu;
}

void sound_stop_all(void)
{
    FUNCTION_MARKER(0x800375A4u, "1.EXE");
    SpuSetKey(0, 0xFFFFFFu);
}

void sound_stop_first_voice(void)
{
    FUNCTION_MARKER(0x800375CCu, "1.EXE");
    SpuSetKey(0, 1);
}

static void sound_disable_loops(uint32 reset_status)
{
    for (uint32 i = FIRST_LOOP; i < VOICE_COUNT; ++i)
    {
        SOUND_VOICE *voice = &voices[i];
        if (!voice->status || *voice->status < 0)
            continue;
        SpuSetReverbVoice(0, 1u << ((uint32)*voice->status & 31u));
        if (reset_status)
            *voice->status = -1;
        sound_detach(voice);
    }
    sound_stop_all();
}

void sound_pause_loops(void)
{
    FUNCTION_MARKER(0x80036D6Cu, "1.EXE");
    sound_disable_loops(1);
}

void sound_clear_loops(void)
{
    FUNCTION_MARKER(0x80036E10u, "1.EXE");
    sound_disable_loops(0);
}
