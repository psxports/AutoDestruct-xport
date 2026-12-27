#include <stdlib.h>

#include "xa_playback.h"
#include "data_cd.h"
#include "sound_bank.h"
#include "psx_spu.h"
#include "game_time.h"
#include "time_trial.h"

typedef struct
{
    uint32 start, end, sector;
    uint8 filter[2];
} XA_TRACK;

static XA_TRACK playing;
static XA_TRACK saved_music = {.end = 100};
static XA_TRACK paused_track = {.end = 100};
static sint16 paused_music;
static uint32 music_saved, retry_loop, voice_end, seek_phase, radio_stage, poll_delay;
uint32 radio_track, game_paused, hold_music;

static uint32 xa_command(uint8 command, uint8 *argument, uint8 *result, int fast)
{
    sint32 streamed = data_cd_stream_command(command, argument, result);
    if (streamed >= 0)
        return streamed;
    if (!data_cd_prepare(command, argument))
        return 0;
    return fast ? CdControlF(command, argument) : CdControl(command, argument, result);
}

static uint32 retry_command(uint8 command, uint8 *argument, int fast)
{
    for (uint32 i = 0; i < 10; ++i)
    {
        if (xa_command(command, argument, NULL, fast) == 1)
            return 1;
        VSync(3);
    }
    return 0;
}

static uint32 poll_sector(void)
{
    uint8 status[8];
    if (xa_command(16, NULL, status, 0) != 1)
        return 0;
    CdlLOC pos = {status[0], status[1], status[2], 0};
    playing.sector = CdPosToInt(&pos);
    return 1;
}

void xa_set_mode(void)
{
    FUNCTION_MARKER(0x80037150, "1.EXE");
    uint8 mode[] = {0x68, 1};
    for (uint32 i = 0; i < 10; ++i)
    {
        if (CdControlB(14, mode, NULL) == 1)
            break;
        VSync(3);
    }
}

uint32 xa_pause(void)
{
    FUNCTION_MARKER(0x80037490, "1.EXE");
    return xa_command(9, NULL, NULL, 0);
}

void xa_suspend_music(void)
{
    FUNCTION_MARKER(0x80036F0C, "1.EXE");
    if (music_saved || sound_mix.music_active != 1)
        return;
    VSync(3);
    VSync(3);
    music_saved = 1;
    saved_music = playing;
    sound_mix.saved_music = sound_mix.music;
    sound_set_cd_volume(0);
    retry_command(9, NULL, 1);
    poll_delay = 60;
}

sint32 xa_interrupt_music(void)
{
    FUNCTION_MARKER(0x80036FE4, "1.EXE");
    if (music_saved)
        return 0;
    saved_music = playing;
    sound_mix.saved_music = sound_mix.music;
    sound_set_cd_volume(0);
    sound_set_cd_reverb(0);
    if (xa_command(9, NULL, NULL, 1) != 1)
        return -1;
    music_saved = 1;
    poll_delay = 60;
    return 0;
}

uint32 xa_resume_music(void)
{
    FUNCTION_MARKER(0x8003708C, "1.EXE");
    if (music_saved == 1)
    {
        sound_mix.music_active = 1;
        playing = saved_music;
        xa_command(13, playing.filter, NULL, 1);
        if ((sint32)playing.sector < (sint32)playing.start)
            playing.sector = playing.start;
        CdlLOC pos = {0};
        CdIntToPos(playing.sector, &pos);
        xa_command(6, (uint8 *)&pos, NULL, 0);
        music_saved = 0;
        sound_set_cd_volume(sound_mix.music);
        poll_delay = 60;
    }
    return 0;
}

void xa_continue(void)
{
    FUNCTION_MARKER(0x80037B3C, "1.EXE");
    if (music_saved)
        xa_resume_music();
    else
        retry_command(6, NULL, 0);
}

static uint32 music_end(uint32 channel)
{
    static const sint16 lens[] = {22966, 23700, 22726, 18075};
    if (channel >= 4)
        abort();
    return music_sector + lens[channel];
}

void xa_play_music(uint32 channel)
{
    FUNCTION_MARKER(0x800374BC, "1.EXE");
    playing = (XA_TRACK){
        music_sector, music_end(channel), music_sector, {1, (uint8)channel}
    };
    CdlLOC pos = {0};
    CdIntToPos(playing.start, &pos);
    retry_command(13, playing.filter, 1);
    retry_command(6, (uint8 *)&pos, 0);
    music_saved = 0;
    poll_delay = 60;
}

void xa_reset_loop(void)
{
    FUNCTION_MARKER(0x800376C0, "1.EXE");
    retry_loop = 0;
}

void xa_update_music(void)
{
    FUNCTION_MARKER(0x80037864, "1.EXE");
    if ((sint32)poll_delay > 0)
    {
        poll_delay -= frame_ticks;
        return;
    }
    if (!retry_loop && (!poll_sector() || (sint32)playing.sector < (sint32)playing.end))
        return;
    if (playing.filter[1] >= 4)
        return;
    playing.start = playing.sector = music_sector;
    playing.end = music_end(playing.filter[1]);
    CdlLOC pos = {0};
    CdIntToPos(playing.start, &pos);
    retry_loop = xa_command(6, (uint8 *)&pos, NULL, 0) != 1;
}

void xa_play_speech(uint32 track)
{
    FUNCTION_MARKER(0x800371C4, "1.EXE");
    xa_set_mode();
    uint32 code = speech_code(track);
    poll_delay = 60;
    playing.filter[0] = 1;
    playing.filter[1] = code & 7;
    retry_command(13, playing.filter, 1);
    playing.start = playing.sector = speech_sector(code / 8);
    playing.end = playing.start + speech_len(code) - 37;
    CdlLOC pos = {0};
    CdIntToPos(playing.start, &pos);
    retry_command(6, (uint8 *)&pos, 0);
    sound_set_cd_volume(sound_mix.speech);
    sound_mix.music_active = 0;
    voice_end = 0;
}

void xa_reset_seek(void)
{
    FUNCTION_MARKER(0x80037320, "1.EXE");
    seek_phase = 0;
}

static sint32 seek_speech(uint32 track, uint32 stage)
{
    FUNCTION_MARKER(0x8003732C, "1.EXE");
    poll_delay = 60;
    if (stage != 4)
        return 0;
    uint32 code = speech_code(track);
    uint32 channel = code & 7;
    uint32 base = speech_sector(code / 8);
    playing.start = playing.sector = base + channel;
    playing.end = base + speech_len(code) - 37;
    CdlLOC pos = {0};
    CdIntToPos(playing.start, &pos);
    if (!seek_phase)
        seek_phase = xa_command(2, (uint8 *)&pos, NULL, 0) == 1;
    sound_set_cd_volume(sound_mix.speech);
    playing.filter[0] = 1;
    playing.filter[1] = (uint8)channel;
    voice_end = 0;
    sound_mix.music_active = 0;
    if (seek_phase == 1 && xa_command(13, playing.filter, NULL, 1) == 1)
        seek_phase = 2;
    return seek_phase == 2 ? 0 : -1;
}

uint32 xa_begin_radio(void)
{
    FUNCTION_MARKER(0x80033120, "1.EXE");
    radio_stage = 0;
    while (xa_interrupt_music())
    {
    }
    xa_reset_seek();
    return 0;
}

sint32 xa_update_radio(uint32 track)
{
    FUNCTION_MARKER(0x8003315C, "1.EXE");
    if (game_paused || radio_stage >= 5)
        return 0;
    sint32 status = seek_speech(track, radio_stage);
    if (status != -1)
        ++radio_stage;
    return status;
}

void xa_update_speech(void)
{
    FUNCTION_MARKER(0x800376D0, "1.EXE");
    sound_set_cd_reverb(0);
    if (!voice_end && (sint32)poll_delay <= 0)
    {
        if (!poll_sector())
            return;
        countdown_enabled = 1;
    }
    if ((sint32)voice_end > 0)
    {
        if (++voice_end != 2)
            return;
        if (hold_music)
            xa_command(9, NULL, NULL, 1);
        else
        {
            xa_resume_music();
            sound_set_cd_reverb(1);
        }
        sound_mix.music_active = 1;
        voice_end = 0;
        return;
    }
    if ((sint32)playing.sector >= (sint32)playing.end)
    {
        // pause the finished voice before restoring music on the next frame
        ++voice_end;
        xa_command(9, NULL, NULL, 1);
        return;
    }
    if ((sint32)poll_delay >= 50)
        xa_command(6, NULL, NULL, 0);
    if ((sint32)poll_delay < 61)
        countdown_enabled = 1;
    poll_delay -= frame_ticks;
}

void xa_snapshot(void)
{
    FUNCTION_MARKER(0x800379BC, "1.EXE");
    paused_track = playing;
    paused_music = sound_mix.music_active;
}

static void restore_pos(void)
{
    FUNCTION_MARKER(0x800379FC, "1.EXE");
    playing.start = paused_track.start;
    playing.end = paused_track.end;
    playing.sector = paused_track.sector;
    if (sound_mix.music_active == 1 && paused_track.filter[1] < 4)
    {
        uint32 end = music_end(paused_track.filter[1]);
        if ((sint32)playing.sector >= (sint32)end && (sint32)music_sector >= (sint32)playing.sector)
        {
            playing.start = playing.sector = music_sector;
            playing.end = end;
        }
    }
    CdlLOC pos = {0};
    CdIntToPos(playing.sector, &pos);
    CdReadyCallback(NULL);
    retry_command(13, playing.filter, 0);
    retry_command(2, (uint8 *)&pos, 0);
    VSync(3);
    sound_mix.music_active = paused_music;
}

uint32 xa_unpause(void)
{
    uint32 result;
    sound_mix.music_active = paused_music;
    if (paused_music || hold_music != 1)
    {
        restore_pos();
        retry_command(6, NULL, 0);
        result = sound_set_cd_volume(paused_music ? sound_mix.music : sound_mix.speech);
    }
    else
    {
        seek_speech(radio_track, 1);
        VSync(3);
        seek_speech(radio_track, 4);
        VSync(3);
        result = retry_command(6, NULL, 0);
    }
    poll_delay = 60;
    hold_music = 0;
    return result;
}

void xa_reset_playback(void)
{
    playing = (XA_TRACK){0};
    saved_music = paused_track = (XA_TRACK){.end = 100};
    paused_music = music_saved = retry_loop = voice_end = seek_phase = radio_stage = poll_delay = 0;
    radio_track = game_paused = hold_music = 0;
}
