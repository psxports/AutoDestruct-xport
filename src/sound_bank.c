#include "sound_voices.h"
#include "game_scene.h"
#include "sound_bank.h"
#include "psx.h"
#include "psx_spu.h"
#include <stdlib.h>
#include <string.h>

enum { SOUND_COUNT = 72 };

typedef struct
{
    const uint8 *samples;
    uint32 length;
} SOUND_CLIP;

SOUND_MIX sound_mix = {.reverb_depth = 8191};
static uint32 sample_addresses[SOUND_COUNT];
static uint32 allocation_records[SOUND_COUNT + 1][2];
static uint32 failed_uploads;

void sub_80059E20(void);
uint32 sub_8005A040(GameGeometryCallContext *context);

uint32 sound_sample_address(sint16 sample)
{
    XASSERT(sample >= 0 && sample < SOUND_COUNT);
    if (sample < 0 || sample >= SOUND_COUNT)
        abort();
    return sample_addresses[sample];
}

void sound_set_effects_volume(sint16 volume)
{
    FUNCTION_MARKER(0x80036E9Cu, "1.EXE");
    sound_mix.effects = volume;
}

uint32 sound_set_cd_volume(uint32 volume)
{
    FUNCTION_MARKER(0x80036EDCu, "1.EXE");
    SpuCommonAttr attrib = {0};
    attrib.mask = 0xC0;
    attrib.cd.volume.left = attrib.cd.volume.right = (sint16)volume;
    SpuSetCommonAttr(&attrib);
    return 0;
}

static void sound_set_music_volume(uint32 volume)
{
    FUNCTION_MARKER(0x80036EA8u, "1.EXE");
    sound_mix.music = volume;
    SpuCommonAttr attrib = {0};
    attrib.mask = 0xC0;
    attrib.cd.volume.left = attrib.cd.volume.right = (sint16)volume;
    SpuSetCommonAttr(&attrib);
}

static uint32 sound_upload_clip(uint32 idx, const SOUND_CLIP *clip)
{
    FUNCTION_MARKER(0x800362B8u, "1.EXE");
    uint32 allocation = (uint32)SpuMalloc((sint32)clip->length);
    if (!allocation)
        return 0xFFFFFFFFu;
    sample_addresses[idx] = SpuSetTransferStartAddr(allocation);
    uint32 length = clip->length > 0x7EFF0u ? 0x7EFF0u : clip->length;
    spu_write_host(clip->samples, (length + 63u) & ~63u);
    if (spu_transfer_failed())
        abort();
    SpuIsTransferCompleted(1);
    return clip->length;
}

static void sound_upload_bank(const SOUND_CLIP *clips)
{
    FUNCTION_MARKER(0x80036348u, "1.EXE");
    SpuInit();
    SpuInitMalloc(SOUND_COUNT, (char *)allocation_records);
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
    FUNCTION_MARKER(0x800358DCu, "1.EXE");
    SpuReverbAttr attrib = {31, 4, {0, 0}, 40, 100};
    SpuSetReverbModeParam(&attrib);
    SpuSetReverbDepth(&attrib);
    if (SpuReserveReverbWorkArea(1) == 1 && SpuClearReverbWorkArea(attrib.mode) == -1)
        return;
    SpuIsReverbWorkAreaReserved(1);
}

static void sound_init(const SOUND_CLIP *clips)
{
    FUNCTION_MARKER(0x80035780u, "1.EXE");
    sound_reset_voices();
    w_u8(0x800A87EDu, 255u);
    w_u8(0x800A87ECu, 0u);
    sound_mix.music_active = 1;
    failed_uploads = 0;
    sound_upload_bank(clips);
    sound_init_reverb();
    sound_set_effects_volume(sound_mix.effects);
    sound_set_music_volume(sound_mix.music);
}

void sound_bank_load(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8003C5E4u, "1.EXE");
    static const char path[] = "\\DATA_1\\DATA2.NSF;1";
    GameGeometryCallContext loading = *context;
    size_t bytes, read;
    if (!xport_cd_file_size_native(path, "DATA", &bytes) || !bytes || bytes > 0x200000u)
        abort();
    // reserve the last partial dma block
    uint8 *bank = calloc(bytes + 63, 1);
    if (!bank)
        abort();
    if (!r_u32(0x800A7408u))
        sub_80059E20();
    sub_8005A040(&loading);
    if (!r_u32(0x800A7408u))
        sub_80059E20();
    sub_8005A040(&loading);
    if (!xport_cd_file_read_native(path, "DATA", bank, bytes, &read) || read != bytes)
    {
        xport_message_error("Auto Destruct", "Cannot read game data");
        abort();
    }
    w_u32(0x800A7408u, r_u32(0x800A7408u) + r_u32(0x800A740Cu));
    w_u32(0x800A7404u, r_u32(0x800A7404u) + 1u);

    SOUND_CLIP clips[SOUND_COUNT];
    uint32 cursor = 0;
    for (uint32 i = 0; i < SOUND_COUNT; ++i)
    {
        uint32 words, length;
        if (bytes - cursor < 52)
            abort();
        memcpy(&words, bank + cursor, sizeof(words));
        memcpy(&length, bank + cursor + 16, sizeof(length));
        // seagul and subrumlp extend one block into the following header
        if (words < 13 || words > (bytes - cursor) / 4 || length > bytes - cursor - 52)
            abort();
        clips[i].samples = bank + cursor + 52;
        clips[i].length = length;
        cursor += words * 4;
    }
    sound_init(clips);
    free(bank);
}
