#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game_data.h"
#include "scene_memory.h"
#include "data_cd.h"
#include "psx_spu.h"

typedef struct XA_FILE
{
    const char *path;
    uint32 first_sector;
    uint32 sectors;
    uint32 header_bytes;
} XA_FILE;

#include "data_cd_files.h"

static FILE *cd_files[sizeof(cd_idx) / sizeof(cd_idx[0])];
static XportCleanup cd_prev_cleanup;

#ifdef AP_WEB
static sint32 cd_stream_sector;
static uint8 cd_stream_channel;
static uint8 cd_stream_file = 1;
static uint8 cd_stream_active;
static uint8 cd_stream_seek_pending;
#endif

static sint32 cd_find_sector(uint32 sector)
{
    for (uint32 i = 0; i < sizeof(cd_idx) / sizeof(cd_idx[0]); ++i)
    {
        if (sector >= cd_idx[i].first_sector && sector - cd_idx[i].first_sector < cd_idx[i].sectors)
            return i;
    }
    return -1;
}

static sint32 cd_read(void *context, uint32 sector, uint8 buffer[2352], uint32 *sector_bytes)
{
    sint32 idx = cd_find_sector(sector);
    const XA_FILE *entry;
    FILE *file;
    if (idx < 0 || !(file = cd_files[idx]))
        return 0;
    entry = &cd_idx[idx];
    if (fseek(file, (long)(entry->header_bytes + (sector - entry->first_sector) * 2352), SEEK_SET) != 0 || xport_fread(buffer, 1, 2352, file) != 2352u)
        return 0;
    *sector_bytes = 2352;
    return 1;
}

static CdlFILE *cd_search(void *context, CdlFILE *output, const char *name)
{
    char path[260];
    uint32 len = 0;
    while (*name == '/' || *name == '\\')
    {
        ++name;
    }
    if (strncmp(name, "DATA/", 5) == 0)
        name += 5u;
    while (*name && *name != ';' && len < sizeof(path) - 1u)
    {
        char c = *name++;
        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
        path[len++] = c == '\\' ? '/' : c;
    }
    path[len] = 0;
    if (*name && *name != ';')
        return NULL;
    for (uint32 i = 0; i < sizeof(cd_idx) / sizeof(cd_idx[0]); ++i)
    {
        const XA_FILE *entry = &cd_idx[i];
        if (strcmp(path, entry->path + 5) == 0)
        {
            const char *base = strrchr(entry->path, '/') + 1;
            memset(output, 0, sizeof(*output));
            CdIntToPos(entry->first_sector, &output->pos);
            output->size = entry->sectors * 2048;
            strncpy(output->name, base, sizeof(output->name) - 1);
            return output;
        }
    }
    return NULL;
}

static void cd_close(void *context)
{
    for (uint32 i = 0; i < sizeof(cd_files) / sizeof(cd_files[0]); ++i)
    {
        if (cd_files[i])
            fclose(cd_files[i]);
        cd_files[i] = NULL;
    }
}

static void cd_cleanup(void)
{
    cd_unmount_image();
    if (cd_prev_cleanup)
        cd_prev_cleanup();
}

sint32 data_cd_mount(void)
{
    XPORT_CD_SOURCE src = {0};
    const XA_FILE *last = &cd_idx[sizeof(cd_idx) / sizeof(cd_idx[0]) - 1u];
    src.sectors = last->first_sector + last->sectors;
    src.read_sector = cd_read;
    src.search_file = cd_search;
    src.close = cd_close;
    return xport_cd_mount_source(&src);
}

sint32 data_cd_install(void)
{
    if (!data_cd_mount())
        return 0;
    cd_prev_cleanup = xport_get_cleanup();
    xport_set_cleanup(cd_cleanup);
    return 1;
}

sint32 data_cd_prepare(uint32 command, const uint8 *argument)
{
    CdlLOC pos;
    sint32 sector, idx;
    FILE *file;
    if (command != 2 && command != 6 && command != 27 || !argument)
        return 1;
    pos.minute = argument[0];
    pos.second = argument[1];
    pos.sector = argument[2];
    pos.track = 0;
    sector = CdPosToInt(&pos);
    idx = sector < 0 ? -1 : cd_find_sector(sector);
    if (idx < 0)
        return 0;
#ifdef AP_WEB
    // streamed XA tracks are opened by the playback command
    return 1;
#endif
    if (cd_files[idx])
        return 1;
    // prepare Web assets on the main thread before entering the CD owner's lock
    file = xport_fopen(cd_idx[idx].path, "rb");
    if (!file)
        return 0;
    xport_audio_lock();
    cd_files[idx] = file;
    xport_audio_unlock();
    return 1;
}

sint32 data_cd_stream_command(uint32 command, const uint8 *argument, uint8 *result)
{
#ifdef AP_WEB
    CdlLOC pos;
    sint32 idx;
    char path[64];
    if (command == 13u && argument)
    {
        if (cd_stream_file != argument[0] || cd_stream_channel != argument[1])
            cd_stream_seek_pending = 1u;
        cd_stream_file = argument[0];
        cd_stream_channel = argument[1];
    }
    if ((command == 2u || command == 6u || command == 27u) && argument)
    {
        memset(&pos, 0, sizeof(pos));
        pos.minute = argument[0];
        pos.second = argument[1];
        pos.sector = argument[2];
        cd_stream_sector = CdPosToInt(&pos);
        cd_stream_seek_pending = 1u;
    }
    if (command == 6u || command == 27u)
    {
        // repeated reads without a new seek continue the existing stream
        if (cd_stream_active && !cd_stream_seek_pending && !argument)
            return CdControl(3u, NULL, result);
        idx = cd_stream_sector < 0 ? -1 : cd_find_sector((uint32)cd_stream_sector);
        if (idx < 0 || cd_stream_file != 1u)
            return 0;
        if (idx == 0)
        {
            if (cd_stream_channel >= 4u)
                return 0;
            snprintf(path, sizeof(path), "MUSIC/XA_%03u.XA", (unsigned int)cd_stream_channel);
        }
        else
        {
            if (cd_stream_channel >= 8u)
                return 0;
            snprintf(path, sizeof(path), "VOICE/VOICE_%03u.XA", (unsigned int)((idx - 1) * 8 + cd_stream_channel));
        }
        cd_stream_active = (uint8)xport_xa_play_file_at(path, 0, cd_stream_sector);
        if (cd_stream_active)
            cd_stream_seek_pending = 0u;
        if (result)
            result[0] = cd_stream_active ? 2u : 1u;
        return cd_stream_active;
    }
    if (command == 16u && cd_stream_active)
    {
        if (!xport_xa_file_position(&pos, NULL))
            return 0;
        if (result)
        {
            result[0] = pos.minute;
            result[1] = pos.second;
            result[2] = pos.sector;
            result[3] = 2u;
            result[4] = cd_stream_file;
            result[5] = cd_stream_channel;
            result[6] = 0u;
            result[7] = 0u;
        }
        return 1;
    }
    if (command == 8u || command == 10u)
        cd_stream_active = 0u;
#endif
    return -1;
}

enum
{
    SPEECH_GROUPS = 62,
    SPEECH_COUNT = SPEECH_GROUPS * 8
};

static sint16 speech_lens[SPEECH_COUNT];
static sint16 speech_idx[SPEECH_COUNT];
static uint32 speech_sectors[SPEECH_GROUPS];
uint32 music_sector;

static void read_speech_table(char *path, sint16 *table)
{
    path[5] = (char)('0' + game_language);
    uint32 bytes = game_file_size(path);
    if (bytes != sizeof speech_lens || !reserve_scene_space(bytes))
    {
        abort();
    }
    read_game_file(path, table, bytes);
}

uint32 load_speech_lens(void)
{
    FUNCTION_MARKER(0x8003C3D4, "1.EXE");
    char path[] = "\\XA\\S0\\SPEECH.LEN;1";
    read_speech_table(path, speech_lens);
    return SPEECH_GROUPS;
}

void load_speech_idx(void)
{
    FUNCTION_MARKER(0x8003C4B8, "1.EXE");
    char path[] = "\\XA\\S0\\XA2INT.INX;1";
    read_speech_table(path, speech_idx);
}

uint32 speech_code(uint32 track)
{
    if (!track || track > SPEECH_COUNT || (uint32)speech_idx[track - 1] >= SPEECH_COUNT)
    {
        abort();
    }
    return speech_idx[track - 1];
}

uint32 speech_len(uint32 code)
{
    if (code >= SPEECH_COUNT)
    {
        abort();
    }
    return speech_lens[code];
}

uint32 speech_sector(uint32 grp)
{
    if (grp >= SPEECH_GROUPS)
    {
        abort();
    }
    return speech_sectors[grp];
}

static uint32 audio_sector(const char *path)
{
    FUNCTION_MARKER(0x8005A59C, "1.EXE");
    CdlFILE file;
    if (!cd_search(NULL, &file, path))
    {
        abort();
    }
    return CdPosToInt(&file.pos);
}

static uint32 find_speech_grp(uint32 grp)
{
    FUNCTION_MARKER(0x8005A7B8, "1.EXE");
    static const char digits[] = "0123456789ABCDEF";
    char path[] = "\\XA\\S0\\0\\00.XA;1";
    path[5] = (char)('0' + game_language);
    path[7] = path[9] = digits[grp / 16];
    path[10] = digits[grp % 16];
    return audio_sector(path);
}

static uint32 find_music_sector(void)
{
    FUNCTION_MARKER(0x8005A884, "1.EXE");
    return audio_sector("\\XA\\MUSIC.XA;1");
}

void discover_audio_sectors(uint32 grps)
{
    FUNCTION_MARKER(0x8005A69C, "1.EXE");
    if (grps != SPEECH_GROUPS)
    {
        abort();
    }
    for (uint32 i = 0; i < grps; ++i)
    {
        speech_sectors[i] = find_speech_grp(i);
    }
    music_sector = find_music_sector();
}
