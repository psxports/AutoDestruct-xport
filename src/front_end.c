#include "menu.h"
#include "drive_scene.h"
#include "hud.h"
#include "message_view.h"
#include "xa_playback.h"
#include "radio.h"
#include "time_trial.h"
#include "game_text.h"
#include "game_data.h"
#include "player_state.h"
#include "mission.h"
#include "guidance.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "map_window.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "controller.h"
#include "drive_loop.h"
#include "front_end.h"
#include "data_cd.h"
#include "level_load.h"

TITLE_SCREEN title_scr;

static void draw_menu_scene(uint32 mode, uint32 show_menu)
{
    update_frame_ticks();
    resolve_actor_contacts();
    update_scene_actors(mode);
    update_map_window(&camera_view.pos, 0);
    update_camera_view();
    pos_background_model();
    prepare_scene_view();
    draw_scene();
    draw_scene_sprs();
    sound_update_loops();
    if (show_menu)
        update_menu();
    present_frame(1);
    advance_model_anim();
    clear_actor_draws();
}

static void reset_idle_deadline(void)
{
    game_clocks.idle_deadline = game_clocks.elapsed + game_duration(0, 0, 30, 0);
}

void run_title_scr(void)
{
    FUNCTION_MARKER(0x800428B0, "1.EXE");
    reset_game_clocks();
    reset_idle_deadline();
    if (title_scr.state != 2)
    {
        open_main_menu();
        game_clocks.idle = 0;
    }
    player_state.buttons = 0;
    start_scr_fade(1, 12, 3);
    menu_result.mode = 0;
    uint32 transition = 0;
    menu_buttons = 0;
    title_scr.state = 1;
    SetDispMask(1);
    title_scr.runs += 1;
    reset_frame_clock();
    for (;;)
    {
        uint32 state;
        update_frame_ticks();
        if (transition == 0)
        {
            update_game_clocks();
            if (pad_buttons() << 16 != 0)
            {
                if (game_clocks.idle == 1)
                    pad_set_prev(0xFFFF);
                game_clocks.idle = 0;
                reset_idle_deadline();
            }
            else
            {
                if ((sint64)game_clocks.elapsed >= (sint64)game_clocks.idle_deadline)
                    game_clocks.idle = 1;
            }
            if ((sint16)pad_kind() == -1)
            {
                if (game_clocks.idle == 1)
                    pad_set_prev(0xFFFF);
                game_clocks.idle = 0;
                reset_idle_deadline();
            }
        }
        resolve_actor_contacts();
        update_scene_actors(0);
        if (scene_actors.mission_target)
        {
            select_camera_target(scene_actors.mission_target);
            update_director_camera();
        }
        update_map_window(&camera_view.pos, 0);
        update_camera_view();
        pos_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprs();
        sound_update_loops();
        if (game_clocks.idle != 0)
        {
            if (game_clocks.disp.part[CLOCK_CENTISECONDS] - 51 < 49)
                draw_centered_text(0x808080, game_text(63), 0, 83);
        }
        else
            update_menu();
        present_frame(1);
        advance_model_anim();
        clear_actor_draws();
        if (menu_result.mode != 0 && transition == 0)
        {
            title_scr.state = 0;
            transition = 1;
        }
        if ((mission_result != 0 || game_clocks.disp.part[CLOCK_MINUTES] >= 3) && title_scr.state == 1 && game_clocks.idle == 1)
        {
            title_scr.state = 2;
            transition = 1;
            mission_result = 4;
        }
        state = transition;
        if (state == 1)
        {
            start_scr_fade(1, 12, 0);
            transition = 2;
            state = 2;
        }
        if (state == 2 && scr_fade.complete != 0)
        {
            if (title_scr.state - 2 >= 2)
                title_scr.state = 0;
            if (game_disp.active == 0)
                return;
        }
    }
}

void hold_scene(uint32 count)
{
    FUNCTION_MARKER(0x80042D64, "1.EXE");
    do
    {
        do
        {
            --count;
            draw_menu_scene(0, 0);
        } while ((sint32)count > 0);
    } while (game_disp.active);
}

void fade_scene(void)
{
    FUNCTION_MARKER(0x80042E14, "1.EXE");
    start_scr_fade(1, 12, 0);
    do
    {
        draw_menu_scene(0, 0);
    } while (!scr_fade.complete || game_disp.active);
}

void run_result_menu(void)
{
    FUNCTION_MARKER(0x80042ED4, "1.EXE");
    sound_mix.music_active = 1;
    xa_resume_music();
    menu_result.continue_game = 0;
    uint32 transition = 0;
    pad_set_prev(65535);
    menu_result.mode = 0;
    menu_result.quit = 0;
    start_scr_fade(1, 12, 3);
    if (time_trial.active == 1)
        open_trial_result_menu();
    else
        open_result_menu();
    for (;;)
    {
        draw_menu_scene(3, 1);
        if ((menu_result.mode || menu_result.quit == 1) && !transition)
        {
            title_scr.state = 0;
            transition = 1;
        }
        if (transition == 1)
        {
            start_scr_fade(1, 12, 0);
            transition = 2;
        }
        if (transition == 2 && scr_fade.complete && !game_disp.active)
            return;
    }
}

void run_progress_menu(void)
{
    FUNCTION_MARKER(0x8004307C, "1.EXE");
    sound_mix.music_active = 1;
    xa_resume_music();
    menu_result.continue_game = 0;
    uint32 transition = 0;
    start_scr_fade(1, 12, 3);
    if (time_trial.active)
        return;
    open_progress_menu();
    for (;;)
    {
        draw_menu_scene(3, 1);
        if (menu_result.continue_game && !transition)
        {
            title_scr.state = 0;
            transition = 1;
        }
        if (transition == 1)
        {
            start_scr_fade(1, 12, 0);
            transition = 2;
        }
        if (transition == 2 && scr_fade.complete && !game_disp.active)
            return;
    }
}

static void play_movie(const char *path, uint32 frames)
{
    FUNCTION_MARKER(0x80041E24, "1.EXE");
    sint32 result = xport_fmv_play_range(path, frames, 0);
    if (!data_cd_mount() || result < 0)
        xport_message_error("Auto Destruct", "Cannot play movie");
}

void play_intro(void)
{
    FUNCTION_MARKER(0x8003C87C, "1.EXE");
#ifdef AP_WEB
    #if 0
    xport_fmv_play("DATA/STREAM/S0/WEB_EA.STR");
    xport_fmv_play("DATA/STREAM/S0/WEB_NEURO.STR");
    #endif
    sint32 result = xport_fmv_play("DATA/STREAM/S0/WEB_STORY.STR");
    if (!data_cd_mount() || result < 0)
        xport_message_error("Auto Destruct", "Cannot play story introduction");
#else
    char path[] = "DATA/STREAM/S0/INTROF.STR";
    path[13] = (char)('0' + game_language);
    play_movie(path, 1005);
#endif
    level_load.loaded_map = 8;
}

void play_outro(void)
{
    FUNCTION_MARKER(0x8003C958, "1.EXE");
    char path[] = "DATA/STREAM/S0/OUTROF.STR";
    path[13] = (char)('0' + game_language);
    play_movie(path, 477);
    level_load.loaded_map = 8;
}
