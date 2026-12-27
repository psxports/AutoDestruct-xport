#include <stdlib.h>

#include "hud.h"
#include "message_view.h"
#include "radio.h"
#include "xa_playback.h"
#include "player_state.h"
#include "time_trial.h"
#include "game_text.h"
#include "game_data.h"
#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "object_heap.h"
#include "scene_memory.h"
#include "weapons.h"
#include "psx.h"

HUD hud;

static uint32 draw_navigation(void);

typedef struct
{
    uint32 active, falling, color, prev, channel, beeps;
} GAUGE_FLASH;

static GAUGE_FLASH flashes[2];
static uint32 left_pal[16], right_pal[16], blank_pal[32];

typedef struct
{
    uint32 flags;
    uint8 width, height, page, u;
    sint16 clut_x, clut_y, x;
    sint8 y;
    uint8 v;
    uint32 color;
} HUD_SPRITE;

static const HUD_SPRITE panel_sprs[] = {
    {0x54000040, 82, 21, 11, 64,  848, 481, 64,   83, 0,  0x707070},
    {0x54000040, 82, 21, 11, 64,  848, 481, -145, 83, 22, 0x707070},
    {0x64000040, 79, 18, 11, 159, 848, 481, 65,   84, 0,  0x202020},
    {0x64000040, 79, 18, 11, 159, 848, 481, -143, 84, 18, 0x202020},
    {0x54000040, 64, 64, 9,  128, 944, 480, -148, 17, 0,  0x707070},
    {0x54000040, 64, 64, 9,  191, 960, 480, 84,   17, 0,  0x707070},
    {0x54000040, 64, 64, 10, 0,   976, 480, -148, 17, 0,  0x707070},
    {0x54000040, 64, 64, 10, 0,   976, 480, 85,   17, 0,  0x707070},
    {0x55000040, 19, 19, 8,  64,  688, 480, 97,   50, 0,  0x707070},
    {0x55000040, 19, 19, 8,  64,  320, 481, 118,  50, 0,  0x707070},
    {0x64000040, 19, 19, 11, 159, 848, 480, 97,   29, 44, 0x202020},
    {0x64000040, 19, 19, 11, 159, 848, 480, 117,  29, 44, 0x202020},
    {0x64000040, 19, 19, 11, 159, 848, 480, 97,   50, 44, 0x202020},
    {0x64000040, 19, 19, 11, 159, 848, 480, 117,  50, 44, 0x202020},
};

static const HUD_SPRITE meters[] = {
    {0x55000040, 19, 19, 9,  32,  320, 482, 97,  29, 0,  0x606060},
    {0x55000040, 19, 19, 9,  32,  320, 482, 118, 29, 0,  0x606060},
    {0x54000040, 19, 19, 11, 159, 848, 481, 97,  29, 44, 0x4000  },
    {0x54000040, 19, 19, 11, 159, 848, 481, 118, 29, 44, 0x4000  },
};

static sint32 divide_gauge(sint32 n, sint32 d)
{
    if (d == 0)
    {
        xport_mips_break(7);
        return 0;
    }
    if (d == -1 && n == -2147483647 - 1)
    {
        xport_mips_break(6);
        return 0;
    }
    return n / d;
}

static sint32 radar_product(sint32 a, sint32 b)
{
    return (sint32)(a * (uint32)b) >> 12;
}

static uint32 upload_pal(sint16 y, sint16 x, sint16 width, uint32 *src)
{
    PSX_RECT rect = {x, y, width, 1};
    DrawSync(0);
    return LoadImagePSX(&rect, src);
}

static uint32 draw_hex(uint32 val, uint32 x, uint32 y)
{
    uint32 glyph, result = 0;
    sint32 shift;
    FUNCTION_MARKER(0x80044988, "1.EXE");
    for (shift = 28; shift >= 0; shift -= 4)
    {
        glyph = "0123456789ABCDEF"[val >> shift & 15u];
        result = draw_glyph(game_font, 0x54000040, glyph, 0x00808080, x, y, 0);
        if (shift != 0)
            x += game_font[glyph].width;
    }
    return result;
}

static uint32 draw_digits(uint32 leading_idx, uint32 number, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80044C78, "1.EXE");
    sint32 val = number, digits[5];
    uint32 idx = leading_idx;
    digits[0] = val / 10000;
    val %= 10000;
    digits[1] = val / 1000;
    val %= 1000;
    digits[2] = val / 100;
    val %= 100;
    digits[3] = val / 10;
    digits[4] = val % 10;
    if (!idx)
        while (idx < 4 && !digits[idx])
        {
            ++idx;
        }
    while (idx < 5)
    {
        uint32 digit = digits[idx++];
        if (digit >= 10)
            continue;
        draw_glyph(small_digits, 0x54000040, digit, 8421504, x, y, 0);
        x += 1 + small_digits[digit].width;
    }
    return 0;
}

uint32 draw_diagnostics(void)
{
    uint32 first_x, first_y, second_x, second_y, distance;
    FUNCTION_MARKER(0x800446D8, "1.EXE");
    first_x = 639 - player_state.pos.z / 512;
    first_y = player_state.pos.x / 512;
    second_y = (sint32)mission_targets.markers[2].x / 512;
    second_x = 639 - (sint32)mission_targets.markers[2].z / 512;
    distance = vector_len(first_x - second_x, first_y - second_y);
    draw_hex(object_heap_base, (uint32)-60, 64);
    draw_hex(scene_pos(10), (uint32)-60, 76);
    draw_digits(4, text_language, 46, 64);
    draw_digits(4, game_language, 64, 64);
    draw_digits(4, boot_flags, 82, 64);
    draw_digits(2, first_x, (uint32)-60, 88);
    draw_digits(2, first_y, (uint32)-60, 95);
    draw_digits(2, second_x, (uint32)-42, 88);
    draw_digits(2, second_y, (uint32)-42, 95);
    draw_digits(1, distance, (uint32)-24, 95);
    draw_digits(3, game_clocks.disp.part[CLOCK_HOURS], (uint32)-24, 88);
    draw_digits(3, game_clocks.disp.part[CLOCK_MINUTES], (uint32)-16, 88);
    draw_digits(3, game_clocks.disp.part[CLOCK_SECONDS], (uint32)-8, 88);
    draw_digits(4, player_state.cols, 10, 88);
    draw_digits(4, frame_ticks, 10, 95);
    draw_digits(2, (sint32)player_state.speed_limit / 18204, 28, 88);
    draw_digits(2, game_disp.peak_bytes >> 9, 28, 95);
    draw_digits(2, game_disp.used_bytes >> 10, 46, 88);
    draw_digits(2, game_disp.used_bytes >> 9, 64, 88);
    return draw_digits(2, (sint32)game_disp.reserved_bytes / 1024, 46, 95);
}

static uint32 draw_credits(uint32 x, uint32 y, uint32 icon_x, uint32 icon_y)
{
    FUNCTION_MARKER(0x800433D4, "1.EXE");
    uint32 score = player_credits, digits[5], i = 0, cursor = x + 14, kind;
    if ((sint32)score > 99999)
    {
        score = 99999;
        player_credits = score;
    }
    digits[0] = (sint32)score / 10000;
    digits[1] = (sint32)score % 10000 / 1000;
    digits[2] = (sint32)score % 1000 / 100;
    digits[3] = (sint32)score % 100 / 10;
    digits[4] = (sint32)score % 10;
    while (i < 4 && !digits[i])
    {
        ++i;
    }
    draw_lines(0x808080, "$", ((sint16)(x + 1)), ((sint16)y), 150);
    for (; i < 5; ++i)
    {
        if (digits[i] >= 10)
            continue;
        draw_glyph(hud_symbols, 0x54000040, digits[i], 0x808080, cursor, y + 1, 180);
        draw_glyph(hud_symbols, 0x64000040, digits[i], 0x202020, cursor + 1, y + 2, 180);
        cursor += hud_symbols[digits[i]].width;
    }
    kind = ((sint16)nitro_count());
    if ((sint32)kind >= 6)
        kind = 5;
    kind &= 15;
    draw_glyph(hud_symbols, 0x54000040, kind, 0x808080, icon_x, icon_y, 180);
    return draw_glyph(hud_symbols, 0x64000040, kind, 0x202020, icon_x + 1, icon_y + 1, 180);
}

static uint32 draw_hud_spr(const HUD_SPRITE *item)
{
    FUNCTION_MARKER(0x80057D14, "1.EXE");
    SCREEN_SPRITE spr;
    init_spr(&spr, item->flags, item->width, item->height, item->page, item->u, item->v, item->clut_x, item->clut_y);
    pos_spr(&spr, item->x, item->y, 0);
    tint_spr(&spr, item->color);
    return queue_spr(&spr, 190);
}

static void draw_meter(uint32 idx, sint32 val, sint32 divisor)
{
    HUD_SPRITE item = meters[idx];
    sint32 count = val / divisor;
    if (count >= 20)
        count = 19;
    if (count <= 0)
        count = val > 0;
    item.height = (uint8)count;
    item.v += (uint8)(19 - count);
    item.y += (sint8)(19 - count);
    draw_hud_spr(&item);
}

static uint32 upload_gauges(void)
{
    FUNCTION_MARKER(0x80057DD8, "1.EXE");
    sint16 row = 481;
    uint32 result = 0x210000;
    sint32 amount, len, numerator;
    upload_pal(row, 320, 64, blank_pal);
    amount = player_state.fuel;
    if (amount > 0)
    {
        hud.fuel_threshold = 100;
        len = ((sint32)((uint32)amount << 24) / 800) >> 16;
        if (len < 4)
            len = 4;
        if (len > 32)
            len = 32;
        upload_pal(row, 320, len, left_pal);
        upload_pal(row, 352, len, right_pal);
    }
    row = 480;
    upload_pal(row, 688, 64, blank_pal);
    if (((sint32)player_state.speed) > 0)
    {
        numerator = player_state.speed_limit;
        numerator = numerator > 2184479 ? (sint32)(409u * (numerator >> 8)) >> 16 : 53;
        len = divide_gauge(player_state.speed << 24, (sint32)(((uint32)numerator << 24) + ((numerator & 128) ? 8191 : 0)) >> 21) >> 16;
        if (len < 4)
            len = 4;
        if (len > 32)
            len = 32;
        upload_pal(row, 688, len, left_pal);
        result = upload_pal(row, 720, len, right_pal);
    }
    return result;
}

static uint32 update_gauge_flash(uint32 idx, uint32 enabled, uint32 cur, uint32 maximum)
{
    FUNCTION_MARKER(0x80057FFC, "1.EXE");
    GAUGE_FLASH *gauge = &flashes[idx];
    uint32 falling_color = 1;
    sint32 tick = frame_ticks;
    if (!gauge->prev)
        gauge->prev = cur;
    if ((sint32)cur < (sint32)gauge->prev && enabled == 1 || (sint32)maximum >= (sint32)cur)
    {
        gauge->active = 1;
        gauge->channel = 1;
    }
    if ((sint32)gauge->prev < (sint32)cur)
    {
        gauge->active = 1;
        gauge->channel = 256;
    }
    if (gauge->active == 1)
    {
        if (!gauge->falling)
        {
            sint32 rising_color = gauge->color + 10 * gauge->channel * tick;
            gauge->color = rising_color;
            if (rising_color >= (sint32)(gauge->channel << 7))
            {
                gauge->falling = 1;
                gauge->color = gauge->channel << 7;
                if ((sint32)maximum < (sint32)cur)
                    gauge->beeps = 0;
                else if ((sint32)gauge->beeps < 11)
                {
                    gauge->beeps += 1;

                    sound_play(0, 2048, 255, NULL);
                }
            }
        }
        if (gauge->falling == 1)
        {
            falling_color = gauge->color - 10 * gauge->channel * tick;
            gauge->color = falling_color;
            if ((sint32)falling_color <= (sint32)gauge->channel)
            {
                falling_color = gauge->channel;
                gauge->falling = 0;
                gauge->active = 0;
                gauge->channel = 0;
                gauge->prev = cur;
                gauge->color = falling_color;
            }
        }
    }
    return falling_color;
}

static uint32 draw_icon(uint32 color, uint32 flags, uint32 width, uint32 height, uint32 page, uint32 u, uint32 v, uint32 clut_x, uint32 clut_y, uint32 x, uint32 y, uint32 depth)
{
    FUNCTION_MARKER(0x80058430, "1.EXE");
    SCREEN_SPRITE spr;
    init_spr(&spr, flags, width, height, page, u, v, clut_x, clut_y);
    pos_spr(&spr, x, y, 0);
    tint_spr(&spr, color);
    return queue_spr(&spr, depth);
}

static uint32 draw_rotated_icon(uint32 rot, uint32 color, uint32 flags, uint32 width, uint32 height, uint32 page, uint32 u, uint32 v, uint32 clut_x, uint32 clut_y, uint32 x, uint32 y, uint32 depth)
{
    FUNCTION_MARKER(0x80058508, "1.EXE");
    SCREEN_SPRITE spr;
    init_spr(&spr, flags, width, height, page, u, v, clut_x, clut_y);
    pos_spr(&spr, x, y, rot);
    tint_spr(&spr, color);
    return queue_rotated_spr(&spr, depth);
}

static uint32 draw_gauges(void)
{
    FUNCTION_MARKER(0x80058600, "1.EXE");
    static const uint8 depths[3] = {180, 170, 175}, rows[3] = {0, 43, 52}, trims[3] = {0, 2, 2};
    static const uint16 life_text[] = {140, 140, 139, 138, 137, 137, 137, 0};
    uint32 i, code;
    update_gauge_flash(0, 1, player_state.health, 512);
    update_gauge_flash(1, 0, player_state.fuel, 15);
    if (pickups.changed == 1)
    {
        pickups.changed = 0;
        hud.pickup_ticks = 90;
    }
    sint32 kills = traffic_kills;
    if (kills >= 10 && kills < 40 && traffic_warning && (sint16)radio.mode != 2 && sound_mix.music_active == 1)
    {
        reset_radio();
        radio.text = radio.subtitles == 1 ? game_text(kills < 20 ? 148 : 149) : " ";
        radio_track = kills < 20 ? 400 : 401;
        radio.mode = 2;
        radio.state = 1;
        traffic_warning = 0;
    }
    if ((sint16)radio.mode == 2 && !hud.warning)
    {
        uint64 delay = game_duration(0, 0, 3, 0);
        uint64 clock;
        game_clocks.warning_deadline = delay + game_clocks.elapsed;
        delay = game_duration(0, 0, 0, 20);
        clock = game_clocks.elapsed;
        hud.warning = 1;
        game_clocks.flash_deadline = delay + clock;
    }
    uint32 warning_state = hud.warning;
    if (warning_state == 3)
    {
        draw_centered_text(32896, game_text(141), 0, 55);
        if ((sint64)game_clocks.elapsed >= (sint64)game_clocks.warning_deadline)
        {
            hud.warning = 2;
            hud.beeps = 0;
        }
        warning_state = hud.warning;
    }
    if (warning_state == 1)
    {
        draw_centered_text(32896, game_text(141), 0, 55);
        if ((sint64)game_clocks.elapsed >= (sint64)game_clocks.flash_deadline)
        {
            uint64 delay = game_duration(0, 0, 0, 20);
            sint32 count = hud.beeps;
            game_clocks.flash_deadline = delay + game_clocks.elapsed;
            if (count >= 3)
            {
                hud.warning = 3;
                hud.beeps = 0;
            }
            else
            {
                sound_play(0, 3072, 255, NULL);
                hud.beeps += 1;
            }
        }
    }
    if (!(sint16)radio.mode && hud.warning == 2)
    {
        hud.warning = 0;
        hud.beeps = 0;
    }
    if (hud.weapon_ticks)
        --hud.weapon_ticks;
    if (hud.pickup_ticks)
        --hud.pickup_ticks;
    if (hud.lives_ticks)
        --hud.lives_ticks;
    if (hud.lives_ticks)
    {
        if (player_lives >= 8)
            abort();
        draw_centered_text(8388736, game_text(life_text[player_lives]), 0, 87);
    }
    if (hud.weapon_ticks)
    {
        uint32 weapon = sel_weapon();
        if (weapon >= 32)
            abort();
        draw_centered_text(128, game_text(161 + weapon), 0, 71);
    }
    else if (hud.pickup_ticks)
    {
        static const uint16 labels[] = {69, 70, 71, 65520, 65521, 72, 73, 65521, 74, 75, 76, 77, 65522, 65523};
        static const uint8 base[] = {78, 89, 121, 125}, counts[] = {12, 32, 4, 4};
        if (pickups.kind >= 14)
            abort();
        code = labels[pickups.kind];
        if (code >= 65520)
        {
            uint32 grp = code - 65520;
            if (pickups.level >= counts[grp])
                abort();
            code = grp == 0 && pickups.level == 11 ? 0 : base[grp] + pickups.level;
        }
        draw_centered_text(32896, game_text(code), 0, 71);
    }
    sint32 threshold;
    if (hud.fuel_chime == 1)
    {
        threshold = hud.fuel_threshold;
        if (((sint32)player_state.fuel) < threshold)
        {
            hud.fuel_chime = 0;
            threshold = hud.fuel_threshold;
        }
    }
    else
        threshold = hud.fuel_threshold;
    if (threshold == (sint32)player_state.fuel && !hud.fuel_chime)
    {
        sound_play(40, 2048, 255, NULL);
        hud.fuel_chime = 1;
    }
    if (hud.health_chime == 1)
    {
        threshold = hud.health_threshold;
        if (((sint32)player_state.health) < threshold)
        {
            hud.health_chime = 0;
            threshold = hud.health_threshold;
        }
    }
    else
        threshold = hud.health_threshold;
    if (threshold == (sint32)player_state.health && !hud.health_chime)
    {
        sound_play(40, 2048, 255, NULL);
        hud.health_chime = 1;
    }
    for (i = 0; i < sizeof(panel_sprs) / sizeof(panel_sprs[0]); ++i)
    {
        draw_hud_spr(&panel_sprs[i]);
    }
    if (map_objects.number != 4 && ((sint32)player_state.health < 1025 || (sint32)player_state.fuel < 26))
    {
        draw_rotated_icon(marker_bearing(17), 8421504, 0x54000040, 68, 10, 10, 64, 13, 992, 480, (uint32)-116, 49, 160);
    }
    for (i = 0; i < 2; ++i)
    {
        if (flashes[i].active == 1)
            draw_icon(flashes[i].color, 0x54000040, 19, 19, 11, 159, 44, 848, 481, 97 + 21 * i, 29 + 21 * i, 180);
    }
    sint32 player_health = player_state.health;
    if (player_health >= 121)
    {
        hud.health_threshold = 2048;
        draw_meter(0, player_health, 107);
        hud.health_threshold = 255;
        if (equipped_armor() & 0xFF00)
            draw_meter(2, (uint8)equipped_armor(), 13);
    }
    if (damage_disp[0].maximum > 0)
    {
        sint32 health_per_bar = damage_disp[0].maximum / 19;
        if (health_per_bar > 0)
            draw_meter(1, damage_disp[0].health, health_per_bar);
        sint32 target_armor = damage_disp[0].armor;
        hud.health_threshold = 255;
        if (target_armor > 0)
            draw_meter(3, (uint8)target_armor, 13);
    }
    for (i = 0; i < 3; ++i)
    {
        if (mission_targets.markers[i].x || mission_targets.markers[i].z)
        {
            uint32 tex = mission_marker_angle(i);
            draw_rotated_icon(tex, 8421504, 0x54000040, 68, 10 - trims[i], 10, 64, rows[i] + 1, 992, 480, (uint32)-116, 49, depths[i]);
        }
    }
    return 0;
}

static uint32 draw_ammo(void)
{
    uint32 rounds;
    FUNCTION_MARKER(0x80059274, "1.EXE");
    if (sel_ammo() & 0x8000)
        return draw_digits(1, 0, 74, 107);
    rounds = sel_ammo();
    return draw_digits(1, ((sint16)rounds), 84, 96);
}

uint32 update_gauges(void)
{
    FUNCTION_MARKER(0x80059400, "1.EXE");
    return upload_gauges();
}

uint32 draw_hud(void)
{
    uint32 idx = 0, y = 126;
    FUNCTION_MARKER(0x80059420, "1.EXE");
    uint32 paused = game_paused;
    if (paused == 1)
        return paused;
    if (radio.state == 1 && !(sint16)history_requested)
        draw_radio();
    if (mission_result && (uint32)mission_result != 4)
        return 4;
    if ((sint16)message_active == 1)
        return 1;
    if (time_trial.active == 1)
    {
        draw_target_indicator();
        return (uint32)update_game_clocks();
    }
    draw_gauges();
    for (;;)
    {
        uint32 weapon = sel_weapon();
        static const uint8 marks[] = {1, 2, 1, 2, 1, 1, 2, 3, 1, 2, 1, 2, 1, 1, 1, 2, 1, 2, 1, 1, 2, 3, 1, 2, 1, 2, 1, 1, 1, 1, 1, 1};
        if (weapon >= 32)
            abort();
        if (idx >= (uint32)marks[weapon])
            break;
        draw_icon(0x808080, 0x54000040, 1, 4, 6, 105, 6, 368, 480, y, 85, 180);
        y += 2;
        idx++;
    }
    draw_ammo();
    draw_navigation();
    draw_hud_model();
    return draw_credits(0xFFFFFF74, 88, 132, 88);
}

uint32 reset_warning(uint32 reset)
{
    FUNCTION_MARKER(0x800595B8, "1.EXE");
    if (hud.warning == 1)
    {
        hud.warning = 2;
        hud.beeps = 0;
    }
    if (reset == 1)
    {
        hud.warning = 0;
        hud.beeps = 0;
    }
    return 2;
}

void capture_gauges(void)
{
    FUNCTION_MARKER(0x80059610, "1.EXE");
    PSX_RECT rect = {688, 480, 32, 1};
    DrawSync(0);
    StoreImage(&rect, left_pal);
    rect.x = 720;
    DrawSync(0);
    StoreImage(&rect, right_pal);
    DrawSync(0);
    upload_pal(480, 688, 64, blank_pal);
    DrawSync(0);
}

static uint32 draw_radar(void)
{
    static const sint8 compass[4][3] = {
        {0, 0,   -30},
        {1, 30,  0  },
        {3, -30, 0  },
        {2, 0,   30 },
    };
    static const uint8 icons[16] = {0, 1, 7, 3, 4, 5, 6, 2, 0, 1, 7, 3, 4, 5, 6, 2};
    static const uint8 coords[8][2] = {
        {72, 31},
        {76, 31},
        {72, 35},
        {72, 39},
        {72, 39},
        {72, 43},
        {72, 43},
        {72, 35},
    };
    static const uint32 colors[16] = {255, 65280, 8421504, 65535, 65535, 65535, 65535, 16711680, 255, 65280, 65280, 65280, 65280, 65280, 65280, 65280};
    SCREEN_SPRITE spr;
    uint32 angle, i, j, uv, has_more;
    ACTOR *actor;
    sint32 s;
    sint32 c;
    sint32 x;
    sint32 y;
    uint32 rx;
    uint32 ry;
    FUNCTION_MARKER(0x8005ABD8, "1.EXE");
    angle = (0 - (player_state.heading + 2048)) & 4095;
    init_spr(&spr, 0x54000040, 3, 3, 6, 68, 31, 352, 480);
    pos_spr(&spr, -116, 49, 0);
    tint_spr(&spr, 32768);
    queue_spr(&spr, 150);
    s = game_sine[angle];
    c = game_cosine[angle];
    for (i = 0; i < 4; i++)
    {
        x = compass[i][1];
        y = compass[i][2];
        const GLYPH *font = &game_font[(uint8)game_text(143)[compass[i][0]]];
        rx = radar_product(x, c) - (uint32)radar_product(y, s);
        ry = radar_product(x, s) + (uint32)radar_product(y, c);
        init_spr(&spr, 0x54000040, font->width, font->height, 13, font->u, font->v, glyph_clut_x[font->bank], 481);
        tint_spr(&spr, 28784);
        pos_spr(&spr, rx - 120, ry + 44, 0);
        queue_spr(&spr, 190);
        init_spr(&spr, 0x64000040, font->width, font->height, 13, font->u, font->v, glyph_clut_x[font->bank], 481);
        tint_spr(&spr, 0x808080);
        pos_spr(&spr, rx - 119, ry + 45, 0);
        queue_spr(&spr, 190);
    }
    sint32 ox = player_state.pos.x / 512 - 28;
    uint32 map_z = player_state.pos.z / 512;
    if (!visible_targets()->count)
        return map_z;
    for (i = 0;;)
    {
        actor = visible_targets()->items[i].actor;
        if (actor->visibility >= 4 && !(actor->kind & 128) && ((uint32)actor->kind & 15) >= 8)
            attach_target_marker(actor);
        actor = visible_targets()->items[i].actor;
        x = actor->draw.pos.x / 512 - ox;
        y = 639 - (611 - map_z) - actor->draw.pos.z / 512;
        if (x < 56 && y < 56 && x >= 0 && y >= 0)
        {
            x -= 28;
            y -= 28;
            rx = radar_product(x, c) - (uint32)radar_product(y, s);
            ry = radar_product(x, s) + (uint32)radar_product(y, c);
            for (j = 0; j < 2; j++)
            {
                actor = visible_targets()->items[i].actor;
                uv = icons[actor->kind & 15];
                init_spr(&spr, j ? 0x64000040 : 0x54000040, 4, 4, 6, coords[uv][0], coords[uv][1], 352, 480);
                pos_spr(&spr, rx - 116, ry + 49, 0);
                if (!j)
                {
                    actor = visible_targets()->items[i].actor;
                    tint_spr(&spr, colors[actor->kind & 15]);
                }
                queue_spr(&spr, 150);
            }
        }
        ++i;
        has_more = i < visible_targets()->count;
        if (!has_more)
            break;
    }
    return has_more;
}

static uint32 draw_navigation(void)
{
    uint32 diagnostics;
    FUNCTION_MARKER(0x8005AB3C, "1.EXE");
    draw_radar();
    if (!game_paused)
        update_game_clocks();
    diagnostics = show_diagnostics & 1;
    return diagnostics ? draw_diagnostics() : diagnostics;
}
