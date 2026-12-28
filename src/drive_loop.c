#include "menu.h"
#include "drive_scene.h"
#include "hud.h"
#include "hd.h"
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

DRIVE_LOOP drive_loop;

void clear_video_memory(uint32 mode)
{
    PSX_RECT rect;
    FUNCTION_MARKER(0x8003AB60, "1.EXE");
    rect.x = mode == 1 ? 320 : 0;
    rect.y = 0;
    rect.w = 1024;
    rect.h = 512;
    DrawSync(0);
    VSync(0);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    VSync(0);
}

static uint32 mission_outcome(void)
{
    FUNCTION_MARKER(0x8003ABE4, "1.EXE");
    return mission_result >= 1 && mission_result <= 3 ? (uint32)mission_result : 0;
}

static uint32 fade_mission_select(void)
{
    FUNCTION_MARKER(0x8003AC24, "1.EXE");
    if (!drive_loop.stopped)
    {
        quick_fade_out();
        drive_loop.stopped = 1;
        drive_loop.exit_fade = 1;
        return 0;
    }
    if (drive_loop.exit_fade == 1)
        return -(scr_fade.complete != 0);
    return 0;
}

static uint32 fade_quit(void)
{
    FUNCTION_MARKER(0x8003AC84, "1.EXE");
    if (!drive_loop.stopped)
    {
        quick_fade_out();
        drive_loop.stopped = 1;
        drive_loop.exit_fade = 1;
        return 0;
    }
    if (drive_loop.exit_fade == 1)
        return -(scr_fade.complete != 0);
    return 0;
}

static sint32 fade_retry(void)
{
    FUNCTION_MARKER(0x8003ACE4, "1.EXE");
    if (!drive_loop.stopped)
    {
        quick_fade_out();
        drive_loop.stopped = 1;
        drive_loop.retry_fade = 1;
        return 0;
    }
    if (drive_loop.retry_fade != 1 || !scr_fade.complete)
        return 0;
    drive_loop.outcome = 1;
    return -1;
}

void reset_drive_state(void)
{
    FUNCTION_MARKER(0x8003AD54, "1.EXE");
    controls_locked = 0;
    player_state.buttons = 0;
    menu_buttons = 0;
    drive_loop.retry_fade = 0;
    drive_loop.stopped = 0;
    game_paused = 0;
    history_requested = 0;
    radio.inset = 1;
    drive_loop.advance = 0;
    drive_loop.exit_fade = 0;
    radio.state = 0;
    browsing_history = 0;
    menu_result.retry = 0;
    menu_result.select_mission = 0;
    drive_loop.game_over = 0;
    drive_loop.outcome = 0;
    radio.mode = 0;
    messages.changed = 0;
    reset_game_clocks();
}

static void reset_drive_result(void)
{
    FUNCTION_MARKER(0x8003ADE0, "1.EXE");
    mission_result = 0;
}

static void begin_drive(uint32 resume)
{
    uint32 trial;
    FUNCTION_MARKER(0x8003ADF4, "1.EXE");
    if (!resume)
    {
        sound_reset_reverb();
        reset_drive_state();
        reset_drive_result();
        camera_control.follow.step = 10000;
        camera_view.listener_yaw = player_state.yaw;
        request_camera_mode(1);
        trial = time_trial.active;
        if (trial == 1)
        {
            request_camera_mode(0);
            time_trial.countdown = trial;
            time_trial.show_go = 0;
            time_trial.new_rec = 0;
            time_trial.reserved = 0;
            player_state.unlimited_fuel = trial;
            player_invulnerable = trial;
            reset_countdown_icon();
        }
        else
        {
            player_state.unlimited_fuel = 0;
            player_invulnerable = 0;
            reset_menu_cheats();
        }
        drive_loop.history_delay = 10;
        radio.cooldown = 10;
        sound_mix.music_active = 1;
        message_input_delay = 0;
    }
    pad_set_prev(0xFFFF);
    sound_stop_all();
    sound_start_vehicle();
    SetDispMask(1);
    drive_loop.result_delay = 0;
    drive_loop.radio_delay = 0;
    menu_result.quit = 0;
    menu_result.finish = 0;
}

static PLACEMENT_FRAME paused_placements;

static void run_pause_menu(void)
{
    FUNCTION_MARKER(0x80042598, "1.EXE");
    uint32 paused;
    drive_loop.frozen = 1;
    sound_clear_loops();
    xa_pause();
    sound_set_cd_volume(0);
    xa_snapshot();
    sound_mix.music_active = 1;
    player_state.buttons = 0;
    pad_set_prev(2112);
    if (time_trial.active)
    {
        open_trial_pause_menu();
    }
    else
        open_pause_menu();
    reset_frame_clock();
    do
    {
        update_frame_ticks();
        menu_buttons = pad_buttons() & 0xF6FF;
        uint32 pressed = (sint32)(sint16)pad_pressed(PADselect);
        menu_buttons |= pressed;
        pressed = (sint32)(sint16)pad_pressed(PADstart);
        pressed |= menu_buttons;
        menu_buttons = pressed;
        if (pressed & 2048)
            game_paused = 0;
        placement_frame = paused_placements;
        draw_scene();
        draw_scene_sprs();
        update_menu();

        present_frame(1);
        paused = game_paused;
        overlay_actor_mode = 0;
    } while (paused);
    drive_loop.frozen = 0;
    sound_start_vehicle();
    xa_unpause();
    reset_frame_clock();
}

static uint32 drive_transition(void)
{
    FUNCTION_MARKER(0x8003AF20, "1.EXE");
    if (drive_loop.history_delay)
        drive_loop.history_delay -= 1;
    else if (!drive_loop.stopped && (sint16)history_requested == 1 && !time_trial.active)
        return 11;

    if (!drive_loop.stopped && game_paused == 1)
        run_pause_menu();
    if (menu_result.select_mission == 1 && (sint32)fade_mission_select() == -1)
        return 4;
    if (menu_result.quit == 1 && (sint32)fade_quit() == -1)
        return 3;
    if (menu_result.retry == 1)
    {
        if (player_lives == 1)
            return 30;
        if (fade_retry() == -1)
            return 2;
    }
    if (!drive_loop.stopped)
    {
        uint32 selection = mission_outcome();
        drive_loop.result = selection;
        if (selection)
        {
            if (selection - 2 < 2 && player_lives == 1)
                return 31;
            drive_loop.result_delay = 1;
            drive_loop.stopped = 1;
        }
    }
    uint32 stopped = drive_loop.stopped;
    if (stopped == 1)
    {
        if (drive_loop.result_delay)
        {
            sint32 delay = drive_loop.result_delay + 1;
            drive_loop.result_delay = delay;
            if (delay >= 3)
            {
                if (drive_loop.result == 3)
                {
                    drive_loop.outcome = 4;
                    return 6;
                }
                if (drive_loop.result == 2)
                {
                    drive_loop.outcome = 2;
                    return 6;
                }
                if (drive_loop.result == stopped)
                {
                    drive_loop.outcome = 3;
                    return 5;
                }
            }
        }
    }
    if (!drive_loop.stopped && (sint32)update_radio_queue() == -1)
    {
        drive_loop.stopped = 1;
        drive_loop.radio_delay = 1;
    }
    if (drive_loop.stopped == 1)
    {
        if (drive_loop.radio_delay)
        {
            sint32 delay = drive_loop.radio_delay + 1;
            drive_loop.radio_delay = delay;
            if (delay >= 3)
            {
                drive_loop.stopped = 0;
                drive_loop.radio_delay = 0;
                history_requested = 0;
                return 9;
            }
        }
    }
    return 0;
}

void run_drive(void)
{
    FUNCTION_MARKER(0x8003B1EC, "1.EXE");
    uint32 exit_code;
    begin_drive(drive_loop.resume);
    reset_frame_clock();
    do
    {
        update_frame_ticks();
        draw_timers();
        if (drive_loop.resume == 5)
            update_map_window(&camera_view.pos, 0);
        if (read_drive_buttons() != -1)
        {
            resolve_actor_contacts();
            update_scene_actors(0);
        }
        if (menu_result.director_camera)
            update_director_camera();
        else
            update_follow_camera();
        if (drive_loop.resume != 5)
            update_map_window(&camera_view.pos, 0);
        drive_loop.resume = 4;

        update_camera_view();
        pos_background_model();
        check_ammo();
        update_weapon_delay();
        prepare_scene_view();
        if (game_paused == 1 && !drive_loop.stopped)
            paused_placements = placement_frame;
        draw_scene();
        draw_scene_sprs();
        sound_update_loops();
        if (drive_loop.stopped != 1)
        {
            const uint8 *start = game_disp.cursor;
            draw_hud();
            hd_hud_range(start, game_disp.cursor);
        }
        present_frame(1);
        uint32 retain = game_paused == 1 && !drive_loop.stopped;
        if (!retain)
        {
            clear_actor_draws();
            advance_model_anim();
        }
        if (menu_result.finish == 1)
            mission_result = 1;
        exit_code = drive_transition();
        if (retain)
        {
            clear_actor_draws();
            advance_model_anim();
        }
        drive_loop.exit_code = exit_code;
    } while (!exit_code);
    if ((sint16)history_requested == 1)
    {
        do
        {
            present_frame(1);
            clear_actor_draws();
        } while (game_disp.active);
    }
}

void settle_scene(uint32 count)
{
    FUNCTION_MARKER(0x80035664, "1.EXE");
    for (sint32 i = 0; i < (sint32)count; ++i)
    {
        frame_ticks = 1;
        resolve_actor_contacts();
        update_scene_actors(2);
        clear_actor_draws();
        VSync(0);
    }
}
