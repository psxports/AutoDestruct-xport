#include <stdlib.h>

#include "sound_voices.h"
#include "sound_bank.h"
#include "game_trig.h"
#include "psx.h"

enum
{
    FIRST_LOOP = 14,
    VOICE_COUNT = 24
};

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
        attenuation[i] = i * 96 / 128;
        attenuation[128 + i] = 96 - i * 96 / 128;
        panning[i] = i / 4;
        panning[128 + i] = 31 - i / 4;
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
    FUNCTION_MARKER(0x80035988, "1.EXE");
    if (idx < 0 || idx >= VOICE_COUNT)
        return;
    SOUND_VOICE *voice = &voices[idx];
    SpuSetKey(0, 1u << idx);
    voice->attrib.volume = (SpuVolume){0};
    SpuSetVoiceAttr(&voice->attrib);
    voice->volume = (SpuVolume){0};
}

static SOUND_DIRECTION sound_dir(const WORLD_VECTOR *pos, uint32 with_angle)
{
    SHORT_POINT offset = {.x = -136};
    WORLD_VECTOR delta;
    uint32 dx = camera_view.pos.ux - pos->ux;
    uint32 dz = camera_view.pos.uz - pos->uz;
    SOUND_DIRECTION dir;
    camera_rotate_offset(&listener_matrix, &offset, &delta);
    dir.left = vector_len(dx + delta.ux, dz + delta.uz);
    offset.x = 136;
    camera_rotate_offset(&listener_matrix, &offset, &delta);
    dir.right = vector_len(dx + delta.ux, dz + delta.uz);
    dir.angle = with_angle ? vector_bearing(dx, dz) - camera_view.listener_yaw & 4095 : 0;
    if (dir.angle >= 2049)
        dir.angle -= 4096;
    return dir;
}

static sint32 sound_level(SOUND_DIRECTION dir)
{
    return (sint32)(dir.left + (uint32)dir.right) >> 7;
}

static sint16 sound_channel_volume(sint32 distance, sint32 pan)
{
    sint32 idx = (distance >> 6) + 128;
    if (idx < 0)
        idx = 0;
    if (idx > 255)
        idx = 255;
    sint32 level = ((attenuation[idx] << 7) + pan * 128) >> 1;
    level *= sound_mix.effects;
    level = ((sint32)((uint32)(((sint64)level * -2147352567) >> 32) + level) >> 13) - (level >> 31);
    return (level & 0x8000) ? 0 : (sint16)level;
}

static void sound_pan(SpuVoiceAttr *attrib, SOUND_DIRECTION dir)
{
    sint32 pan = panning[(uint8)(dir.angle >> 3)];
    attrib->volume.left = sound_channel_volume(dir.right, dir.angle > 0 ? -pan : pan);
    attrib->volume.right = sound_channel_volume(dir.left, dir.angle < 0 ? -pan : pan);
}

static void sound_pos_once(const WORLD_VECTOR *pos, SpuVoiceAttr *attrib)
{
    FUNCTION_MARKER(0x80035CD0, "1.EXE");
    SOUND_DIRECTION dir = sound_dir(pos, 1);
    sint32 level = sound_level(dir);
    if ((uint32)(level ? level + 126 : 127) < 253)
        sound_pan(attrib, dir);
}

static sint16 sound_volume(sint32 volume)
{
    return (sint16)(sound_mix.effects * 16383 / 16384 * volume / 256);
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

uint32 sound_play(sint16 sample, uint16 pitch, uint8 volume, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80035A08, "1.EXE");
    sint32 idx;
    do
    {
        last_voice = (last_voice + 1) % FIRST_LOOP;
        idx = last_voice;
    } while (vehicle_audio.engine == idx || vehicle_audio.road == idx || vehicle_audio.nitro == idx || vehicle_audio.skid == idx);
    sound_prepare(last_voice, sample, pitch);
    SOUND_VOICE *voice = &voices[idx];
    SpuVoiceAttr *attrib = &voice->attrib;
    if (pos)
    {
        sound_pos_once(pos, attrib);
        sint32 right = attrib->volume.right;
        attrib->volume.left = attrib->volume.left < 0x4000 ? (sint16)(attrib->volume.left * 3) : 0x3FFF;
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

sint32 sound_set_pitch(sint16 idx, uint16 pitch)
{
    FUNCTION_MARKER(0x80036188, "1.EXE");
    if (SpuGetKeyStatus(1u << ((uint32)idx & 31)) != 1)
        return -1;
    SpuVoiceAttr *attrib = &sound_voice(idx)->attrib;
    attrib->pitch = pitch;
    SpuSetVoiceAttr(attrib);
    return idx;
}

sint32 sound_set_volume(sint16 idx, sint16 volume)
{
    FUNCTION_MARKER(0x800361FC, "1.EXE");
    if (SpuGetKeyStatus(1u << ((uint32)idx & 31)) != 1)
        return -1;
    SpuVoiceAttr *attrib = &sound_voice(idx)->attrib;
    attrib->volume.left = attrib->volume.right = sound_volume(volume);
    SpuSetVoiceAttr(attrib);
    return idx;
}

void sound_start_vehicle(void)
{
    FUNCTION_MARKER(0x800375F0, "1.EXE");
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

static uint32 sound_distance(const WORLD_VECTOR *pos)
{
    return vector_len(camera_view.pos.ux - pos->ux, camera_view.pos.uz - pos->uz);
}

static uint32 sound_in_range(SOUND_VOICE *voice)
{
    FUNCTION_MARKER(0x80036434, "1.EXE");
    const WORLD_VECTOR *pos = &voice->emitter->draw.pos;
    SOUND_DIRECTION dir = sound_dir(pos, 0);
    voice->distance = sound_distance(pos);
    return sound_level(dir) + 126u < 253;
}

static uint32 sound_update_emitter(const WORLD_VECTOR *pos, uint32 idx)
{
    FUNCTION_MARKER(0x80036584, "1.EXE");
    static const uint8 factors[] = {1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 23, 24, 24, 25, 25, 26, 26, 27, 27, 28, 28, 29, 29, 30, 30, 31, 31, 32, 32, 0};
    SOUND_DIRECTION dir = sound_dir(pos, 1);
    uint32 distance = sound_distance(pos);
    SOUND_VOICE *voice = sound_voice(idx);
    sint32 change = (sint32)(distance - voice->distance) >> 1;
    if (change >= 128)
        change = 127;
    if (change < -127)
        change = -127;
    sint32 level = sound_level(dir);
    uint32 band = voice->pitch >> 8;
    if (band >= sizeof(factors))
        abort();
    if (!level)
        level = 1;
    if (SpuGetKeyStatus(1u << idx) != 1 || level + 126u >= 253)
        return 0;
    voice->attrib.pitch = (uint16)(voice->pitch - change * factors[band]);
    sound_pan(&voice->attrib, dir);
    voice->distance = distance;
    return voice->attrib.volume.right != 0;
}

sint32 sound_start_loop(ACTOR *actor, sint8 *status, sint16 pitch, sint16 sample)
{
    FUNCTION_MARKER(0x800369E0, "1.EXE");
    if (vehicle_audio.enabled != 1 || *status >= 0)
        return -1;
    uint32 idx;
    for (idx = FIRST_LOOP; idx < VOICE_COUNT; ++idx)
    {
        sint32 key = SpuGetKeyStatus(1u << idx);
        if (!key || key == 3)
            break;
    }
    if (idx == VOICE_COUNT)
        return -1;
    SOUND_VOICE *voice = &voices[idx];
    retain_object_block(&actor->block);
    sound_detach(voice);
    voice->emitter = actor;
    voice->pitch = pitch;
    voice->status = status;
    *status = (sint8)idx;
    sound_prepare(idx, sample, pitch);
    if (!sound_in_range(voice))
    {
        *status = -2;
        sound_detach(voice);
        return -2;
    }
    SpuSetVoiceAttr(&voice->attrib);
    SpuSetKey(1, 1u << idx);
    return idx;
}

void sound_update_loops(void)
{
    FUNCTION_MARKER(0x80036BE4, "1.EXE");
    for (uint32 i = FIRST_LOOP; i < VOICE_COUNT; ++i)
    {
        SOUND_VOICE *voice = &voices[i];
        if (!voice->status || *voice->status < 0)
            continue;
        uint32 idx = (uint32)*voice->status;
        SpuGetKeyStatus(1u << (idx & 31));
        if (!sound_update_emitter(&voice->emitter->draw.pos, idx))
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
    FUNCTION_MARKER(0x80036CFC, "1.EXE");
    if (*status < 0)
        return (uint32)*status;
    uint32 idx = (uint32)*status;
    SOUND_VOICE *voice = sound_voice(idx);
    SpuSetKey(0, 1u << idx);
    sound_stop_voice((sint16)idx);
    *status = -2;
    sound_detach(voice);
    return 0xFFFFFFFE;
}

void sound_stop_all(void)
{
    FUNCTION_MARKER(0x800375A4, "1.EXE");
    SpuSetKey(0, 0xFFFFFF);
}

static void sound_stop_first_voice(void)
{
    FUNCTION_MARKER(0x800375CC, "1.EXE");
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
    FUNCTION_MARKER(0x80036D6C, "1.EXE");
    sound_disable_loops(1);
}

void sound_clear_loops(void)
{
    FUNCTION_MARKER(0x80036E10, "1.EXE");
    sound_disable_loops(0);
}

void sound_reset_channels(void)
{
    vehicle_audio = (VEHICLE_AUDIO){.engine = -1, .road = -1, .nitro = -1, .skid = -1};
    for (uint32 i = 0; i < VOICE_COUNT; ++i)
    {
        voices[i] = (SOUND_VOICE){0};
    }
    last_voice = 0;
}
