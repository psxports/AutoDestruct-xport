#include <stdlib.h>
#include <string.h>

#include "game_data.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "psx.h"
#include "psx_spu.h"

enum
{
    SOUND_COUNT = 72
};

typedef struct
{
    const uint8 *samples;
    uint32 len;
} SOUND_CLIP;

SOUND_MIX sound_mix = {.reverb_depth = 8191};
static uint32 sample_addresses[SOUND_COUNT];
static uint32 allocation_recs[SOUND_COUNT + 1][2];
static uint32 failed_uploads;

uint32 sound_sample_address(sint16 sample)
{
    XASSERT(sample >= 0 && sample < SOUND_COUNT);
    if (sample < 0 || sample >= SOUND_COUNT)
        abort();
    return sample_addresses[sample];
}

void sound_set_effects_volume(sint16 volume)
{
    FUNCTION_MARKER(0x80036E9C, "1.EXE");
    sound_mix.effects = volume;
}

uint32 sound_set_cd_volume(uint32 volume)
{
    FUNCTION_MARKER(0x80036EDC, "1.EXE");
    SpuCommonAttr attrib = {0};
    attrib.mask = 0xC0;
    attrib.cd.volume.left = attrib.cd.volume.right = (sint16)volume;
    SpuSetCommonAttr(&attrib);
    return 0;
}

static void sound_set_music_volume(uint32 volume)
{
    FUNCTION_MARKER(0x80036EA8, "1.EXE");
    sound_mix.music = volume;
    SpuCommonAttr attrib = {0};
    attrib.mask = 0xC0;
    attrib.cd.volume.left = attrib.cd.volume.right = (sint16)volume;
    SpuSetCommonAttr(&attrib);
}

static uint32 sound_upload_clip(uint32 idx, const SOUND_CLIP *clip)
{
    FUNCTION_MARKER(0x800362B8, "1.EXE");
    uint32 allocation = SpuMalloc(clip->len);
    if (!allocation)
        return 0xFFFFFFFF;
    sample_addresses[idx] = SpuSetTransferStartAddr(allocation);
    spu_write_host(clip->samples, (clip->len > 0x7EFF0 ? 0x7EFF0 : clip->len) + 63 & ~63);
    if (spu_transfer_failed())
        abort();
    SpuIsTransferCompleted(1);
    return clip->len;
}

static void sound_upload_bank(const SOUND_CLIP *clips)
{
    FUNCTION_MARKER(0x80036348, "1.EXE");
    SpuInit();
    SpuInitMalloc(SOUND_COUNT, (char *)allocation_recs);
    SpuCommonAttr attrib = {0};
    attrib.mask = 0x3C3;
    attrib.mvol.left = attrib.mvol.right = 0x3FFF;
    attrib.cd.volume.left = attrib.cd.volume.right = 0x3FFF;
    attrib.cd.mix = attrib.cd.reverb = 1;
    sound_mix.music = sound_mix.saved_music = 0x4000;
    sound_mix.speech = 0x6000;
    sound_mix.effects = 0x1000;
    SpuSetCommonAttr(&attrib);
    SpuSetTransferMode(0);
    for (uint32 i = 0; i < SOUND_COUNT; ++i)
    {
        failed_uploads += sound_upload_clip(i, &clips[i]) >> 31;
    }
}

static void sound_init_reverb(void)
{
    FUNCTION_MARKER(0x800358DC, "1.EXE");
    SpuReverbAttr attrib = {
        31, 4, {0, 0},
          40, 100
    };
    SpuSetReverbModeParam(&attrib);
    SpuSetReverbDepth(&attrib);
    if (SpuReserveReverbWorkArea(1) == 1 && SpuClearReverbWorkArea(attrib.mode) == -1)
        return;
    SpuIsReverbWorkAreaReserved(1);
}

static void sound_init(const SOUND_CLIP *clips)
{
    FUNCTION_MARKER(0x80035780, "1.EXE");
    sound_reset_voices();
    sound_mix.music_active = 1;
    failed_uploads = 0;
    sound_upload_bank(clips);
    sound_init_reverb();
    sound_set_effects_volume(sound_mix.effects);
    sound_set_music_volume(sound_mix.music);
}

void sound_bank_load(void)
{
    FUNCTION_MARKER(0x8003C5E4, "1.EXE");
    static const char path[] = "\\DATA_1\\DATA2.NSF;1";
    uint32 bytes = game_file_size(path);
    // reserve the last partial dma block
    uint8 *bank = calloc(bytes + 63, 1);
    read_game_file(path, bank, bytes);

    SOUND_CLIP clips[SOUND_COUNT];
    uint32 cursor = 0;
    for (uint32 i = 0; i < SOUND_COUNT; ++i)
    {
        uint32 words, len;
        if (bytes - cursor < 52)
            abort();
        memcpy(&words, bank + cursor, sizeof(words));
        memcpy(&len, bank + cursor + 16, sizeof(len));
        // seagul and subrumlp extend one block into the following header
        if (words < 13 || words > (bytes - cursor) / 4 || len > bytes - cursor - 52)
            abort();
        clips[i].samples = bank + cursor + 52;
        clips[i].len = len;
        cursor += words * 4;
    }
    sound_init(clips);
    free(bank);
}

void sound_set_cd_reverb(int enabled)
{
    SpuCommonAttr attr = {0};
    attr.mask = 0x100;
    attr.cd.reverb = enabled;
    SpuSetCommonAttr(&attr);
}

static void configure_reverb(int enabled)
{
    for (uint32 i = 0; i < 24; ++i)
    {
        sound_reverb_set(i, (uint8)enabled);
        SpuSetReverbVoice(enabled, 1u << i);
    }
    sint16 depth = enabled ? (sint16)sound_mix.reverb_depth : 0;
    SpuReverbAttr attr = {
        31, enabled ? 4 : 0, {depth, depth},
              40, 100
    };
    SpuSetReverbModeParam(&attr);
    SpuSetReverbDepth(&attr);
    SpuSetReverb(enabled);
    sound_set_cd_reverb(enabled && sound_mix.music_active);
}

void sound_enable_reverb(void)
{
    FUNCTION_MARKER(0x80035FD8, "1.EXE");
    SpuReverbControl state;
    spu_reverb_export(&state);
    if (!(state.control & 0x80))
        configure_reverb(1);
}

void sound_disable_reverb(void)
{
    FUNCTION_MARKER(0x800360BC, "1.EXE");
    SpuReverbControl state;
    spu_reverb_export(&state);
    if (state.control & 0x80)
        configure_reverb(0);
}

void sound_reset_reverb(void)
{
    FUNCTION_MARKER(0x8005B668, "1.EXE");
    sound_mix.prev_reverb = sound_mix.requested_reverb = 0;
    sound_disable_reverb();
}

void sound_request_reverb(uint32 enabled)
{
    FUNCTION_MARKER(0x8005B694, "1.EXE");
    sound_mix.prev_reverb = sound_mix.requested_reverb;
    sound_mix.requested_reverb = enabled != 0;
}

uint32 sound_update_reverb(void)
{
    FUNCTION_MARKER(0x8005B6B4, "1.EXE");
    if (sound_mix.prev_reverb != sound_mix.requested_reverb)
    {
        if (sound_mix.requested_reverb)
            sound_enable_reverb();
        else
            sound_disable_reverb();
        sound_mix.prev_reverb = sound_mix.requested_reverb;
    }
    return sound_mix.prev_reverb;
}

void sound_stop_scene(void)
{
    FUNCTION_MARKER(0x8003CA20, "1.EXE");
    sound_clear_loops();
    sound_stop_all();
    sound_disable_reverb();
}
