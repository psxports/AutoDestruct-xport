#include <stdlib.h>
#include <string.h>

#include "time_trial.h"
#include "game_text.h"
#include "game_display.h"
#include "psx.h"

TRIAL_PROGRESS time_trial;
static uint32 trial_recs[4];
uint32 countdown_enabled;
uint16 sel_map;

static uint32 rec_color, rec_dimming;
static uint32 scale_x = 28672, scale_y = 28672, countdown_icon = 3;

static uint32 course_idx(void)
{
    XASSERT(time_trial.city < 5 && time_trial.course < 6);
    if (time_trial.city >= 5 || time_trial.course >= 6)
    {
        abort();
    }
    return time_trial.city * 6 + time_trial.course;
}

void reset_trial_times(void)
{
    FUNCTION_MARKER(0x80032D80, "1.EXE");
    time_trial.best = (TRIAL_TIMES){0};
    memset(time_trial.best.part[CLOCK_MINUTES], 5, 30);
    time_trial.last = time_trial.best;
    time_trial.new_rec = 0;
}

void import_trial_recs(void)
{
    FUNCTION_MARKER(0x80039198, "1.EXE");
    for (uint32 city = 1; city < 5; ++city)
    {
        uint32 rec = trial_recs[city - 1];
        for (uint32 part = 0; part < CLOCK_PARTS; ++part)
        {
            time_trial.best.part[part][city * 6 + 1] = (uint8)(rec >> (24 - 8 * part));
        }
    }
}

void export_trial_recs(void)
{
    FUNCTION_MARKER(0x80039224, "1.EXE");
    for (uint32 city = 1; city < 5; ++city)
    {
        uint32 rec = 0;
        for (uint32 part = 0; part < CLOCK_PARTS; ++part)
        {
            rec = rec << 8 | time_trial.best.part[part][city * 6 + 1];
        }
        trial_recs[city - 1] = rec;
    }
}

void capture_trial_time(void)
{
    FUNCTION_MARKER(0x800329EC, "1.EXE");
    if (time_trial.active == 1)
    {
        uint32 idx = course_idx();
        for (uint32 part = 0; part < CLOCK_PARTS; ++part)
        {
            time_trial.last.part[part][idx] = (uint8)game_clocks.race_disp.part[part];
        }
    }
}

static uint32 trial_centiseconds(const TRIAL_TIMES *times, uint32 idx)
{
    return rec_centiseconds(times->part[CLOCK_HOURS][idx], times->part[CLOCK_MINUTES][idx], times->part[CLOCK_SECONDS][idx], times->part[CLOCK_CENTISECONDS][idx]);
}

void compare_trial_time(void)
{
    FUNCTION_MARKER(0x80032B4C, "1.EXE");
    uint32 idx = course_idx();
    if (trial_centiseconds(&time_trial.last, idx) < trial_centiseconds(&time_trial.best, idx))
    {
        for (uint32 part = 0; part < CLOCK_PARTS; ++part)
        {
            time_trial.best.part[part][idx] = time_trial.last.part[part][idx];
        }
        time_trial.new_rec = 1;
        rec_dimming = 0;
    }
}

void reset_countdown_icon(void)
{
    FUNCTION_MARKER(0x80043BA0, "1.EXE");
    countdown_icon = 4;
    scale_x = scale_y = 28672;
}

static uint32 draw_countdown_icon(uint32 color, uint32 icon, uint32 x, uint32 y)
{
    uint32 result;
    uint32 step;
    FUNCTION_MARKER(0x80043BBC, "1.EXE");
    icon &= 255;
    if (countdown_icon == icon)
    {
        step = (sint16)(2 * (frame_ticks << 8));
        scale_x -= step;
        scale_y -= step;
        if ((sint32)scale_x <= 0)
        {
            scale_x = 0;
            time_trial.show_go = 0;
        }
        if ((sint32)scale_y <= 0)
        {
            scale_y = 0;
            time_trial.show_go = 0;
        }
    }
    else
    {
        scale_x = 28672;
        scale_y = 28672;
        countdown_icon = icon;
    }
    XASSERT(icon < 4);
    if (icon > 3)
    {
        abort();
    }
    const GLYPH *g = &hud_symbols[20 + icon];
    uint8 bank = g->bank;
    SCREEN_SPRITE spr;
    init_spr(&spr, 0x74000040, g->width - 1, g->height, glyph_pages[bank], g->u + glyph_offsets[bank], g->v, glyph_clut_x[bank], 481);
    tint_spr(&spr, color);
    pos_spr(&spr, x, y, 0);
    scale_spr(&spr, g->width >> 1, g->height >> 1, scale_x, scale_y);
    queue_rotated_spr(&spr, 180);
    result = time_trial.show_go;
    if (result == 0)
    {
        result = 28672;
        if (icon == 0)
        {
            scale_x = 28672;
            scale_y = 28672;
            countdown_icon = 4;
            result = 4;
        }
    }
    return result;
}

static uint32 pulse_rec_color(void)
{
    FUNCTION_MARKER(0x80032620, "1.EXE");
    if (!rec_dimming)
    {
        uint32 intensity = rec_color + 10 * frame_ticks;
        rec_color = intensity;
        if ((sint32)intensity >= 128)
        {
            rec_dimming = 1;
            rec_color = 128;
        }
    }
    uint32 dir = rec_dimming;
    if (dir != 1)
        return 1;
    uint32 intensity = rec_color - 10 * frame_ticks;
    rec_color = intensity;
    uint32 at_minimum = (sint32)intensity < 2;
    if (at_minimum)
    {
        rec_dimming = 0;
        rec_color = dir;
    }
    return at_minimum;
}

static void draw_best_time(uint32 color)
{
    uint32 idx = course_idx();
    draw_race_time(color, time_trial.best.part[CLOCK_MINUTES][idx], time_trial.best.part[CLOCK_SECONDS][idx], time_trial.best.part[CLOCK_CENTISECONDS][idx], 0, -100);
}

void draw_trial_result(void)
{
    FUNCTION_MARKER(0x800326BC, "1.EXE");
    if (time_trial.new_rec == 1)
    {
        pulse_rec_color();
    }
    else
    {
        rec_color = 0x808080;
    }
    if (time_trial.active == 1)
    {
        draw_best_time(rec_color);
        draw_race_time(0x808000, game_clocks.race_disp.part[CLOCK_MINUTES], game_clocks.race_disp.part[CLOCK_SECONDS], game_clocks.race_disp.part[CLOCK_CENTISECONDS], 230, -100);
    }
}

void draw_timers(void)
{
    FUNCTION_MARKER(0x800327C8, "1.EXE");
    game_clocks.race_disp = split_game_time(game_clocks.race);
    if (time_trial.active == 1)
    {
        if (time_trial.countdown == 1)
        {
            draw_race_time(0x808000, 0, 0, 0, 230, -100);
        }
        else
        {
            draw_race_time(0x808000, game_clocks.race_disp.part[CLOCK_MINUTES], game_clocks.race_disp.part[CLOCK_SECONDS], game_clocks.race_disp.part[CLOCK_CENTISECONDS], 230, -100);
        }
        draw_best_time(0x808080);
    }
    else
    {
        draw_mission_time();
    }
    if (time_trial.countdown == 1 && countdown_enabled == 1)
    {
        uint32 seconds = game_clocks.race_disp.part[CLOCK_SECONDS];
        draw_countdown_icon(0x808080, 3 - seconds, 0, 0);
        if (seconds == 3)
        {
            game_clocks.race = 0;
            time_trial.countdown = 0;
            time_trial.show_go = 1;
        }
    }
    else if (time_trial.active == 1 && time_trial.show_go == 1 && countdown_enabled == 1)
    {
        draw_countdown_icon(0x808080, 0, 0, 0);
    }
}
