#include <stdlib.h>
#include <string.h>

#include "radio.h"
#include "time_trial.h"
#include "game_text.h"
#include "mission.h"
#include "weapons.h"
#include "scene_memory.h"
#include "scene_models.h"
#include "hd.h"
#include "scene_lighting.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "collision_shapes.h"
#include "game_display.h"
#include "game_data.h"
#include "psx.h"

static void ensure_game_font(void);

uint32 game_language;
static int font_ready;

uint32 game_file_size(const char *path)
{
    FUNCTION_MARKER(0x8005A4D8, "1.EXE");
    size_t bytes;
    return xport_cd_file_size_native(path, "DATA", &bytes) && bytes <= 0x200000u ? (uint32)bytes : 0;
}

static void read_data(const char *path, void *data, uint32 bytes)
{
    size_t read;
    if (!data || !bytes || !xport_cd_file_read_native(path, "DATA", data, bytes, &read) || read != bytes)
    {
        xport_message_error("Auto Destruct", "Cannot read game data");
        abort();
    }
}

void read_game_file(const char *path, void *data, uint32 bytes)
{
    FUNCTION_MARKER(0x8005A3E4, "1.EXE");
    ensure_game_font();
    read_data(path, data, bytes);
}

typedef struct
{
    PSX_RECT rect;
    uint32 *pix;
} IMAGE_BLOCK;

static uint32 img_block(IMAGE_BLOCK *block, uint8 *data, uint32 available)
{
    uint32 bytes;
    if (available < 12)
    {
        abort();
    }
    memcpy(&bytes, data, 4);
    memcpy(&block->rect, data + 4, 8);
    if (bytes < 12 || bytes > available || bytes & 3 || block->rect.w <= 0 || block->rect.h <= 0 || bytes - 12 != 2u * block->rect.w * block->rect.h)
    {
        abort();
    }
    block->pix = (uint32 *)(data + 12);
    return bytes;
}

static int parse_game_img(uint8 *data, uint32 bytes, IMAGE_BLOCK *img, IMAGE_BLOCK *pal)
{
    FUNCTION_MARKER(0x8003BD78, "1.EXE");
    if (bytes < 8)
    {
        abort();
    }
    uint32 offset = 8;
    if (data[4] & 8)
    {
        offset += img_block(pal, data + offset, bytes - offset);
    }
    img_block(img, data + offset, bytes - offset);
    return (data[4] & 8) != 0;
}

static void upload_game_img(uint8 *data, uint32 bytes)
{
    FUNCTION_MARKER(0x8003BE08, "1.EXE");
    IMAGE_BLOCK img, pal;
    int indexed = parse_game_img(data, bytes, &img, &pal);
    DrawSync(0);
    LoadImagePSX(&img.rect, img.pix);
    if (indexed)
    {
        DrawSync(0);
        LoadImagePSX(&pal.rect, pal.pix);
    }
}

static void read_img(const char *path)
{
    FUNCTION_MARKER(0x8003BEA8, "1.EXE");
    uint32 bytes = game_file_size(path);
    uint8 *data = malloc(bytes);
    read_data(path, data, bytes);
    upload_game_img(data, bytes);
    free(data);
}

void reset_game_font(void)
{
    font_ready = 0;
}

static void ensure_game_font(void)
{
    FUNCTION_MARKER(0x8005A040, "1.EXE");
    if (!font_ready)
    {
        read_img("\\TIM\\ADFONT.TIM;1");
        font_ready = 1;
    }
}

void load_game_img(const char *path)
{
    ensure_game_font();
    read_img(path);
}

void load_countdown_images(void)
{
    FUNCTION_MARKER(0x8003BEFC, "1.EXE");
    load_game_img("\\TIM\\DYNA_A.TIM;1");
    load_game_img("\\TIM\\NUMB_A.TIM;1");
}

uint32 text_language;
uint32 demo_mode;
uint8 *mission_file;
uint32 mission_file_bytes;
static uint8 *map_file;

void release_game_files(void)
{
    release_text_layout();
    hd_release_scene();
    free(map_file);
    map_file = NULL;
    radio.text = NULL;
    free(mission_file);
    mission_file = NULL;
    mission_file_bytes = 0;
}

static void upload_map_texs(uint32 *pix)
{
    FUNCTION_MARKER(0x8005A8F0, "1.EXE");
    PSX_RECT rect = {320, 0, 704, 512};
    LoadImagePSX(&rect, pix);
}

void load_map_files(uint32 map)
{
    FUNCTION_MARKER(0x8003C6D8, "1.EXE");
    char path[] = "\\DATA_1\\DATA1.NSF;1";
    if (map < 1 || map > 4)
    {
        abort();
    }
    path[6] = (char)('0' + map);
    uint32 bytes = game_file_size(path);
    if (bytes != 720896)
    {
        abort();
    }
    uint32 *pix = malloc(bytes);
    read_game_file(path, pix, bytes);
    upload_map_texs(pix);
    DrawSync(0);
    free(pix);
    path[12] = '3';
    bytes = game_file_size(path);
    uint32 base = reserve_scene_space(bytes);
    if (!base || bytes < 24)
    {
        abort();
    }
    hd_release_scene();
    free(map_file);
    map_file = malloc(bytes);
    read_game_file(path, map_file, bytes);
    uint32 header[6];
    memcpy(header, map_file, sizeof header);
    if (header[0] < 5 || header[0] >= bytes / 4)
    {
        abort();
    }
    uint32 offset = (header[0] + 1) * 4;
    if ((uint64)offset + header[1] + header[2] + header[3] + header[4] + header[5] > bytes)
    {
        abort();
    }
    offset += header[1];
    bind_scene_models(map_file + offset, header[2], header[3]);
    offset += header[2] + header[3];
    bind_map_objects(map_file + offset, header[4], base + offset);
    bind_col_shapes(map_file + offset + header[4], header[5]);
}

static void mission_load_error(const char *path)
{
    FUNCTION_MARKER(0x8003BF34, "1.EXE");
    for (;;)
    {
        draw_centered_text(8421504, "Error Loading Mission", 0, -6);
        draw_centered_text(8421504, path, 0, 20);
        update_lighting();
        clear_actor_draws();
        present_frame(0);
    }
}

uint32 load_mission_file(uint32 number)
{
    FUNCTION_MARKER(0x8003BA80, "1.EXE");
    char path[] = "\\MI_DATA\\L0\\0\\00.MIS;1";
    if (time_trial.active == 1)
    {
        number = time_trial.city;
        memcpy(path + 1, "TIME_TR", 7);
    }
    if (demo_mode == 2)
    {
        memcpy(path + 1, "MI_DATA", 7);
        number += 50;
    }
    if (demo_mode == 1)
    {
        memcpy(path + 1, "ATTRACT", 7);
    }
    path[10] = (char)('0' + text_language);
    path[12] = path[14] = (char)('0' + (sint32)number / 10);
    path[15] = (char)('0' + (sint32)number % 10);
    uint32 bytes = game_file_size(path);
    if (bytes < 4 || !reserve_scene_space(bytes))
    {
        mission_load_error(path);
    }
    radio.text = NULL;
    free(mission_file);
    mission_file = malloc(bytes);
    read_game_file(path, mission_file, bytes);
    if (mission_file[2] != 192 || mission_file[3])
    {
        mission_load_error(path);
    }
    mission_file_bytes = bytes;
    return mission_file[0];
}

enum
{
    TEXT_COUNT = 206
};

static char language_text[4172];
static const char *labels[TEXT_COUNT];

void load_language(void)
{
    FUNCTION_MARKER(0x8003D7F0, "1.EXE");
    char path[] = "\\LANGUAGE\\00.STR;1";
    path[11] = (char)('0' + (text_language < 5 ? text_language : 0));
    uint32 bytes = game_file_size(path);
    if (bytes != sizeof language_text || !reserve_scene_space(bytes))
    {
        abort();
    }
    read_game_file(path, language_text, bytes);
    memcpy(path + 13, "DAT", 3);
    uint32 parameters[0x45C / 4 + TEXT_COUNT];
    if (game_file_size(path) != sizeof parameters)
    {
        abort();
    }
    read_game_file(path, parameters, sizeof parameters);
    if (parameters[0] != 12 || parameters[277] != TEXT_COUNT)
    {
        abort();
    }
    load_vehicle_speeds((const uint8 *)parameters, sizeof parameters);
    load_weapon_parameters((const uint8 *)parameters, sizeof parameters);
    for (uint32 i = 0; i < TEXT_COUNT; ++i)
    {
        uint32 offset = parameters[279 + i];
        if (offset >= bytes || !memchr(language_text + offset, 0, bytes - offset))
        {
            abort();
        }
        labels[i] = language_text + offset;
    }
}

const char *game_text(uint32 id)
{
    if (id >= TEXT_COUNT || !labels[id])
    {
        abort();
    }
    return labels[id];
}

const char *text_line(const char *text, uint32 row)
{
    FUNCTION_MARKER(0x8006F554, "1.EXE");
    while (row)
    {
        if (text == language_text + sizeof language_text)
        {
            abort();
        }
        if (*text == '\n' || !*text)
        {
            --row;
        }
        ++text;
    }
    if (text == language_text + sizeof language_text)
    {
        abort();
    }
    return text;
}

const char *pad_label(uint32 alternate, uint32 button)
{
    static const char *const icons[2][15] = {
        {"<\n", ">\n", "#\n", "+\n", "@\n", "^\n", "[\n", "@\n", "\\\n", "]\n", "R1\n", "L1\n", "R2\n", "L2\n", "_\n"},
        {"<\n", ">\n", "#\n", "+\n", "@\n", "{\n", "~\n", "@\n", "|\n",  "}\n", "R1\n", "L1\n", "R1\n", "L1\n", "_\n"},
    };
    if (alternate >= 2 || button >= 15)
    {
        abort();
    }
    return icons[alternate][button];
}
