#include <stdlib.h>

#include "credit_audio.h"
#include "psx.h"
#include "psx_spu.h"

typedef struct
{
    uint8 tuned, volume;
    sint16 loop;
    uint16 sample;
} INSTRUMENT;

typedef struct
{
    const uint8 *data;
    uint32 len;
} CREDIT_SAMPLE;

#include "credit_samples.inc"

typedef struct
{
    SpuVoiceAttr voice;
    sint32 period, volume, slide, note;
    uint32 instrument;
} CHANNEL;

static struct
{
    CHANNEL channels[24];
    uint32 address[18];
    sint32 pos, row, speed, remaining;
} tracker;

void credit_audio_volume(sint16 volume)
{
    SpuCommonAttr attr = {0};
    attr.mask = 3;
    attr.mvol.left = attr.mvol.right = volume;
    SpuSetCommonAttr(&attr);
}

static uint32 upload_sample(const CREDIT_SAMPLE *sample)
{
    FUNCTION_MARKER(0x801BB274, "00.EXE");
    uint32 allocation = SpuMalloc(sample->len);
    if (!allocation)
        abort();
    uint32 address = SpuSetTransferStartAddr(allocation);
    spu_write_host(sample->data, sample->len);
    if (spu_transfer_failed())
        abort();
    SpuIsTransferCompleted(1);
    return address;
}

static void upload_samples(void)
{
    FUNCTION_MARKER(0x801BB304, "00.EXE");
    static uint32 recs[33][2];
    SpuInit();
    SpuInitMalloc(32, (char *)recs);
    credit_audio_volume(0);
    SpuSetTransferMode(0);
    for (uint32 i = 0; i < 18; ++i)
    {
        tracker.address[i] = upload_sample(&samples[i]);
    }
}

void credit_audio_start(void)
{
    FUNCTION_MARKER(0x801BA508, "00.EXE");
    upload_samples();
    SpuReverbAttr reverb = {
        31, 4, {0, 0},
          127, 127
    };
    SpuSetReverbModeParam(&reverb);
    SpuSetReverbDepth(&reverb);
    if (SpuReserveReverbWorkArea(1) == 1)
        SpuClearReverbWorkArea(4);
    SpuIsReverbWorkAreaReserved(1);
    tracker.pos = tracker.row = tracker.remaining = 0;
    tracker.speed = 6;
    for (uint32 i = 0; i < 24; ++i)
    {
        CHANNEL *channel = &tracker.channels[i];
        *channel = (CHANNEL){0};
        channel->voice.voice = 1u << i;
        channel->voice.mask = 0x10093;
    }
    SpuReverbControl state;
    spu_reverb_export(&state);
    if (!(state.control & 0x80))
    {
        SpuSetReverbVoice(1, 0xFFFFFF);
        reverb = (SpuReverbAttr){
            31, 4, {4095, 4095},
              64, 64
        };
        SpuSetReverbModeParam(&reverb);
        SpuSetReverbDepth(&reverb);
        SpuSetReverb(1);
    }
}

static sint32 find_period(sint32 period)
{
    FUNCTION_MARKER(0x801BA8B8, "00.EXE");
    for (sint32 i = 0; i < 84; ++i)
    {
        if (base_periods[i] == period)
            return i;
    }
    return -1;
}

static void channel_effect(CHANNEL *channel, uint8 effect, uint8 effect_param)
{
    FUNCTION_MARKER(0x801BA648, "00.EXE");
    // only commands present in the embedded patterns
    channel->slide = 0;
    switch (effect)
    {
        case 0:
            XASSERT(!effect_param);
            break;
        case 10:
            channel->slide = effect_param & 15;
            break;
        case 11:
            tracker.row = -1;
            tracker.pos = effect_param;
            break;
        case 12:
            channel->volume = effect_param;
            break;
        case 15:
            tracker.speed = tracker.remaining = effect_param;
            break;
        default:
            abort();
    }
}

static void update_channel(CHANNEL *channel, uint32 idx, int row, int trigger)
{
    FUNCTION_MARKER(0x801BA91C, "00.EXE");
    sint32 note = find_period(channel->period);
    if (note >= 0)
        channel->note = note;
    channel->volume -= channel->slide;
    if (channel->volume < 0)
        channel->volume = 0;
    if (!channel->period)
        return;
    const INSTRUMENT *instrument = &instruments[channel->instrument];
    if (instrument->tuned)
    {
        if ((uint32)channel->note >= 72)
            abort();
        channel->period = tuned_periods[channel->note];
    }
    SpuVoiceAttr *voice = &channel->voice;
    voice->pitch = (uint16)((0x320AB9u / (channel->period * 16) * 3625u) >> 11);
    voice->volume.left = (sint16)(channel->volume * (idx & 1 ? 192 : 224));
    voice->volume.right = (sint16)(channel->volume * (idx & 1 ? 224 : 192));
    if (row)
    {
        voice->addr = tracker.address[instrument->sample];
        if (trigger)
            voice->loop_addr = voice->addr + instrument->loop;
    }
    SpuSetVoiceAttr(voice);
    if (trigger)
        SpuSetKey(1, voice->voice);
}

void credit_audio_tick(void)
{
    FUNCTION_MARKER(0x801BAC8C, "00.EXE");
    int row = !tracker.remaining;
    if (row)
    {
        tracker.remaining = tracker.speed;
        if (tracker.row == 64)
        {
            tracker.row = 0;
            tracker.pos = (tracker.pos + 1) % 56;
        }
    }
    else
        --tracker.remaining;
    for (uint32 i = 0; i < 24; ++i)
    {
        CHANNEL *channel = &tracker.channels[i];
        int trigger = 0;
        if (row)
        {
            // a position jump changes the row for later channels in the same tick
            sint32 cell = 64 * pattern_order[i][tracker.pos] + tracker.row;
            if ((uint32)cell >= sizeof credit_patterns / 4)
                abort();
            const uint8 *rec = credit_patterns + 4 * cell;
            uint32 instrument = rec[1] & 0xF0 | rec[3] >> 4;
            if (instrument)
            {
                channel->instrument = instrument;
                channel->volume = instruments[instrument].volume;
            }
            channel_effect(channel, rec[3] & 15, rec[2]);
            sint32 period = rec[0] + ((rec[1] & 15) << 8);
            if (period)
            {
                trigger = 1;
                channel->period = period;
                channel->note = find_period(period);
            }
        }
        update_channel(channel, i, row, trigger);
    }
    if (row)
        ++tracker.row;
}

void credit_audio_stop(void)
{
    FUNCTION_MARKER(0x801BB42C, "00.EXE");
    SpuSetKey(0, 0xFFFFFF);
}
