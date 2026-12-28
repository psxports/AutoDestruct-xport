#include <string.h>

#include "front_end.h"
#include "hd.h"
#include "level_load.h"
#include "drive_loop.h"
#include "menu.h"
#include "drive_scene.h"
#include "hud.h"
#include "message_view.h"
#include "radio.h"
#include "xa_playback.h"
#include "time_trial.h"
#include "game_data.h"
#include "camera_view.h"
#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "object_heap.h"
#include "placement_effect.h"
#include "map_window.h"
#include "map_objects.h"
#include "ambient_spawn.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "scene_memory.h"
#include "game_display.h"
#include "game_time.h"
#include "controller.h"
#include "game_save.h"
#include "data_cd.h"
#include "xport.h"
#include "psx.h"
#include "psx_gpu.h"

uint32 boot_flags;
static LOADOUT mission_loadout;
void debug_memory_init(void);

static void reset_game_options(void)
{
    FUNCTION_MARKER(0x8003915C, "1.EXE");
    vehicle_audio.enabled = 1;
    game_paused = 0;
    message_active = 0;
    radio.inset = 1;
    hud.pal_ready = 0;
    radio.subtitles = 0;
}

static void initialize_proj(uint32 width, uint32 height, uint32 proj)
{
    FUNCTION_MARKER(0x8003C058, "1.EXE");
    InitGeom();
    sint32 center_x = (sint32)width >> 1;
    sint32 center_y = (sint32)height >> 1;
    SetGeomOffset((sint16)center_x, (sint16)center_y);
    gte_write_h((uint16)proj);
    configure_viewport(center_x, center_y, proj);
}

static void initialize_video(void)
{
    FUNCTION_MARKER(0x8003C114, "1.EXE");
    menu_buttons = 0;
    initialize_proj(320, 240, 125);
    SetGraphDebug(0);
    configure_video_pages();
}

static void initialize_graphics(void)
{
    FUNCTION_MARKER(0x8003C0C4, "1.EXE");
    menu_buttons = 0;
    boot_flags &= 2;
    ResetGraph(boot_flags ? 3 : 0);
    initialize_video();
    initialize_lighting(1);
}

static void draw_loading_banner(void)
{
    FUNCTION_MARKER(0x800431EC, "1.EXE");
    SCREEN_SPRITE spr;
    init_spr(&spr, 0x55000040, 255, 64, 10, 0, 0, 640, 480);
    pos_spr(&spr, -128, -32, 0);
    queue_spr(&spr, 180);
}

static void show_ending(void)
{
    FUNCTION_MARKER(0x800392B4, "1.EXE");
    DrawSync(0);
    VSync(0);
    load_game_img("\\TIM\\LOADING.TIM;1");
    export_trial_recs();
    for (uint32 i = 0; i < 2; ++i)
    {
        draw_loading_banner();
        clear_actor_draws();
        present_frame(0);
    }
    SetDispMask(1);
    DrawSync(0);
    VSync(0);
    // native credits share the campaign vblank callbacks
    boot_flags |= 2;
    ResetGraph(3);
    SetGraphDebug(0);
    initialize_disc();
    _96_init();
    ResetGraph(0);
    SetDispMask(0);
    run_credits();
}

static void run_campaign(void)
{
    FUNCTION_MARKER(0x800394B8, "1.EXE");
    uint32 events_open;
    uint32 completed = 0;
    uint32 show_preview = 0;
    uint32 playing;
    sint32 message_status;
    sint32 next_mission;

    xport_bios_enter_critical();
    SetConf(16, 4, 0x801FFFF0);
    ResetCallback();
    xport_bios_exit_critical();
    _96_init();
    FlushCache();
    reset_game_font();
    campaign_mission = 1;
    reset_game_options();
    initialize_graphics();
    initialize_disc();
    save_scene_checkpoint(5);
    save_scene_checkpoint(7);
    restore_scene_checkpoint(7);
    initialize_disc();
    {
        if ((boot_flags & 10) == 0)
            play_intro();
    }
    initialize_disc();
    restore_scene_checkpoint(7);
    SetDispMask(0);
    load_countdown_images();
    sel_map = 3;
    campaign_mission = 1;
    level_load.loaded_map = 0;
    level_load.reload = 2;
    menu_result.unlimited_lives = 0;
    if (boot_flags)
    {
        time_trial.unlock_first = 1;
        menu_unlocked[7] = 1;
        time_trial.unlock_second = 1;
        menu_unlocked[8] = 1;
        import_trial_recs();
    }
    while (1)
    {
        load_attract_scene();
        start_game_timing();
        events_open = 1;
        drive_loop.advance = 0;
        title_scr.state = 1;
        while (1)
        {
            do
            {
                map_window.requested_layer = 0;
                if (!drive_loop.advance)
                {
                    reset_game_options();
                    clear_actor_draws();
                    reset_drive_state();
                    initialize_preview_scene();
                    start_scr_fade(1, 12, 3);
                    time_trial.active = 0;
                    player_lives = 4;
                    reset_weapons();
                    title_scr.state = 1;
                    title_scr.runs = 0;
                    if (boot_flags)
                    {
                        time_trial.unlock_first = 1;
                        menu_unlocked[7] = 1;
                        time_trial.unlock_second = 1;
                        menu_unlocked[8] = 1;
                        import_trial_recs();
                        boot_flags = 0;
                    }
                title_loop:;
                    do
                    {
                        if (!title_scr.state)
                            goto select_mode;
                        map_window.requested_layer = 0;
                        if (title_scr.state == 3)
                        {
                            load_attract_scene();
                            title_scr.state = 1;
                            start_scr_fade(1, 12, 1);
                        }
                        if (title_scr.state == 2)
                            start_scr_fade(1, 12, 1);
                        restore_scene_checkpoint(3);
                        initialize_object_heap();
                        initialize_drive_scene(0);
                        start_mission();
                        if (title_scr.state != 2)
                        {
                            sound_mix.music_active = 1;
                            xa_set_mode();
                            xa_reset_loop();
                            xa_play_music(mission_data.music);
                        }
                        run_title_scr();
                        clear_actor_contacts();
                        sound_mix.saved_music = sound_mix.music;
                        restore_map_effects();
                        sound_stop_scene();
                        reset_traffic_count();
                        if (title_scr.runs != 1)
                            goto title_loop;
                    } while (title_scr.state != 2);
                    clear_video_memory(1);
                    restore_scene_checkpoint(7);
                    initialize_disc();
                    if (events_open == 1)
                    {
                        close_frame_events();
                        events_open = 0;
                    }
                    play_intro();
                    level_load.reload = 1;
                    clear_video_memory(0);
                    initialize_disc();
                    ResetCallback();
                    load_countdown_images();
                    campaign_mission = 1;
                    drive_loop.advance = 0;
                    level_load.loaded_map = 0;
                    sel_map = 3;
                select_mode:
                    if (title_scr.runs == 1 && title_scr.state == 2)
                        goto campaign_exit;
                    {
                        uint32 sel_mode = menu_result.mode;
                        if (sel_mode - 1 >= 4)
                        {
                            time_trial.active = 0;
                            time_trial.countdown = 0;
                            show_preview = 1;
                        }
                        else
                        {
                            if (sel_mode == 3)
                                time_trial.city = 3;
                            if (sel_mode == 2)
                                time_trial.city = 2;
                            if (sel_mode == 1)
                                time_trial.city = 1;
                            if (sel_mode == 4)
                                time_trial.city = sel_mode;
                            uint32 mode_halfword = (uint16)time_trial.city;
                            time_trial.active = 1;
                            time_trial.course = 1;
                            show_preview = 0;
                            sel_map = mode_halfword;
                        }
                    }
                    hud.lives_ticks = 60;
                    equip_armor(255);
                    if (menu_result.mode == 5)
                    {
                        player_credits = 0;
                        mission_credits = 0;
                    }
                    else
                    {
                        mission_credits = player_credits;
                    }
                    equip_tires(0);
                    equip_engine(0);
                    if ((sint32)campaign_mission >= 10)
                    {
                        time_trial.unlock_first = 1;
                        menu_unlocked[7] = 1;
                    }
                    if ((sint32)campaign_mission >= 17)
                    {
                        time_trial.unlock_second = 1;
                        menu_unlocked[8] = 1;
                    }
                    restore_loaded_game();
                    save_retry_state();
                    title_scr.state = 3;
                }
                drive_loop.outcome = 1;
                while (1)
                {
                    map_window.requested_layer = 0;
                    if (restore_loaded_game())
                        save_retry_state();
                    if (time_trial.active == 1)
                    {
                        demo_mode = 0;
                        load_preview(time_trial.course, 0);
                    }
                    if (!time_trial.active)
                    {
                        demo_mode = 2;
                        level_load.preview = load_preview(campaign_mission, 2);
                    }
                    if (level_load.loaded_map != ((sint16)sel_map))
                    {
                        {
                            sel_map = load_scene(((sint16)sel_map));
                        }
                        initialize_preview_scene();
                        demo_mode = 0;
                    }
                    if (show_preview != 1)
                        goto start_drive;
                    if (!time_trial.active)
                    {
                        if (level_load.preview != -1)
                        {
                            message_input_delay = 30;
                            radio.cooldown = 0;
                            demo_mode = 2;
                            capture_loadout(&mission_loadout);
                            drive_loop.advance = 0;
                            restore_scene_checkpoint(3);
                            initialize_object_heap();
                            initialize_drive_scene(0);
                            start_mission();
                            sound_mix.music_active = 1;
                            xa_set_mode();
                            xa_reset_loop();
                            xa_play_music(mission_data.music);
                            VSync(3);
                            VSync(3);
                            VSync(3);
                            VSync(3);
                            overlay_actor_mode = 0;
                            settle_scene(2);
                            begin_briefing();
                            start_scr_fade(180, 12, 3);
                            messages.changed = 0;
                            camera_control.message_started = 0;
                            do
                            {
                                MESSAGE_ENTRY *entry = take_message(0);
                                if (!entry)
                                    break;
                                uint32 object_idx = entry->id;
                                uint32 object_flag = mission_message(object_idx)->priority;
                                if (object_flag != 0)
                                {
                                    messages.sel = entry;
                                    show_briefing();
                                    clear_actor_contacts();
                                }
                                if (messages.discard)
                                    remove_message(entry);
                            } while (1);
                            xa_suspend_music();
                            restore_map_effects();
                            end_briefing();
                            reset_viewport();
                            demo_mode = 0;
                            sound_stop_scene();
                            reset_traffic_count();
                            load_preview(campaign_mission, 0);
                            if (level_load.loaded_map != ((sint16)sel_map))
                            {
                                {
                                    sel_map = load_scene(((sint16)sel_map));
                                }
                                initialize_preview_scene();
                            }
                        }
                        show_preview = 0;
                    start_drive:;
                    }
                    if (time_trial.active == 1)
                        level_load.preview = -1;
                    capture_loadout(&mission_loadout);
                    drive_loop.advance = 0;
                    restore_scene_checkpoint(3);
                    initialize_object_heap();
                    initialize_drive_scene(0);
                    start_mission();
                    sound_mix.music_active = 1;
                    if (level_load.preview == -1)
                    {
                        xa_set_mode();
                        xa_reset_loop();
                        xa_play_music(mission_data.music);
                    }
                    else
                    {
                        xa_set_mode();
                        xa_reset_loop();
                        xa_resume_music();
                    }
                    drive_loop.exit_code = 0;
                    drive_loop.resume = 0;
                    reset_weapons();
                    set_nitro(0);
                    reset_warning(1);
                    reset_weapon_disp();
                    player_state.fuel = 100;
                    player_state.health = 2048;
                    set_vehicle_health(2048);
                    equip_armor(((sint16)(((sint16)equipped_armor()) | 0xFFu)));
                    hud.lives_ticks = 60;
                    traffic_kills = 0;
                    traffic_warning = 0;
                    player_credits = mission_credits;
                    start_scr_fade(180, 12, 3);
                    playing = 1;
                    do
                    {
                        if (time_trial.active == 1)
                        {
                            set_nitro(0);
                            reset_target_indicator();
                            countdown_enabled = 0;
                        }
                        else
                        {
                            countdown_enabled = 1;
                        }
                        run_drive();
                        clear_actor_contacts();
                        if (drive_loop.exit_code == 11)
                        {
                            sound_pause_loops();
                            sound_stop_all();
                            save_camera();
                            start_scr_fade(180, 12, 1);
                            prune_messages();
                            save_caption();
                            select_first_message();
                            player_state.buttons = 0;
                            menu_buttons = 0;
                            browsing_history = 1;
                            overlay_actor_mode = 0;
                            update_scene_actors(2);
                            sound_pause_loops();
                            sound_stop_all();
                            clear_actor_draws();
                            game_paused = 1;
                            begin_briefing();
                            select_message(0x2000);
                            camera_control.message_started = 0;
                            do
                            {
                                message_status = show_message(messages.sel);
                                clear_actor_contacts();
                                player_state.buttons = 0;
                                menu_buttons = 0;
                            } while (message_status >= 0);
                            reset_viewport();
                            if (message_status == -1 || (sint16)pad_kind() != 2)
                                game_paused = 0;
                            player_state.buttons = 0;
                            menu_buttons = 0;
                            message_active = 0;
                            hide_caption();
                            restore_caption();
                            history_requested = 0;
                            browsing_history = 0;
                            start_scr_fade(1, 12, 3);
                            restore_camera();
                            drive_loop.resume = 5;
                            playing = 1;
                        }
                        if (drive_loop.exit_code == 9)
                        {
                            message_input_delay = 30;
                            player_state.buttons = 0;
                            menu_buttons = 0;
                            save_camera();
                            update_scene_actors(2);
                            sound_pause_loops();
                            sound_stop_all();
                            clear_actor_draws();
                            begin_priority_message();
                            pad_delay_buttons(64);
                            overlay_actor_mode = 0;
                            begin_briefing();
                            camera_control.message_started = 0;
                            show_message(messages.playing);
                            clear_actor_contacts();
                            if (messages.discard)
                                remove_message(messages.playing);
                            do
                            {
                                MESSAGE_ENTRY *entry = take_message(1);
                                if (!entry)
                                    break;
                                uint32 object_idx = entry->id;
                                uint32 object_flag = mission_message(object_idx)->priority;
                                if (object_flag != 0)
                                {
                                    show_message(entry);
                                    clear_actor_contacts();
                                }
                                if (messages.discard)
                                    remove_message(entry);
                            } while (1);
                            end_briefing();
                            end_priority_message();
                            reset_viewport();
                            radio.mode = 0;
                            sound_pause_loops();
                            sound_stop_all();
                            sound_reset_reverb();
                            reset_proj();
                            restore_camera();
                            drive_loop.resume = 5;
                            playing = 1;
                            start_scr_fade(1, 12, 3);
                        }
                        if (drive_loop.exit_code == 6 || drive_loop.exit_code == 31)
                        {
                            sound_stop_voice(vehicle_audio.nitro);
                            {
                                sint32 second_sound = vehicle_audio.skid;
                                vehicle_audio.nitro = -1;
                                sound_stop_voice(second_sound);
                            }
                            vehicle_audio.skid = -1;
                            if ((sint32)traffic_kills >= 40 || mission_result == 2)
                                hold_scene(2);
                            radio.inset = 0;
                            overlay_actor_mode = 1;
                            begin_briefing();
                            camera_control.message_started = 0;
                            do
                            {
                                if (messages.changed)
                                {
                                    messages.changed = 0;
                                }
                                else
                                {
                                    MESSAGE_ENTRY *entry = take_message(0);
                                    if (!entry)
                                        break;
                                    uint32 object_idx = entry->id;
                                    uint32 object_flag = mission_message(object_idx)->priority;
                                    if (object_flag != 0)
                                    {
                                        overlay_actor_mode = 2;
                                        show_message(entry);
                                        clear_actor_contacts();
                                    }
                                    if (messages.discard)
                                        remove_message(entry);
                                }
                            } while (1);
                            sound_mix.music_active = 1;
                            xa_resume_music();
                            end_briefing();
                            sound_stop_scene();
                            if (time_trial.active == 1)
                                drive_loop.exit_code = 31;
                            if (drive_loop.exit_code != 31)
                            {
                                if (!scr_fade.blend)
                                    fade_scene();
                                clear_actor_contacts();
                                reset_traffic_count();
                                restore_scene_checkpoint(3);
                                initialize_object_heap();
                            }
                            prime_frame_counter();
                            message_active = 0;
                            radio.inset = 1;
                            mission_result = 4;
                            restore_loadout(&mission_loadout);
                            show_preview = 1;
                            if (!time_trial.active && !menu_result.unlimited_lives)
                            {
                                player_lives -= 1;
                                if ((sint32)player_lives <= 0)
                                    drive_loop.game_over = 1;
                                hud.lives_ticks = 60;
                            }
                            playing = 0;
                            reset_weapon_disp();
                        }
                        if (drive_loop.exit_code == 5)
                        {
                            sound_stop_voice(vehicle_audio.nitro);
                            {
                                sint32 second_sound = vehicle_audio.skid;
                                vehicle_audio.nitro = -1;
                                sound_stop_voice(second_sound);
                            }
                            vehicle_audio.skid = -1;
                            mission_credits = player_credits;
                            capture_player_rec();
                            radio.inset = 0;
                            overlay_actor_mode = 2;
                            next_mission = campaign_mission + 1;
                            campaign_mission = next_mission;
                            if (next_mission >= 10)
                            {
                                time_trial.unlock_first = 1;
                                menu_unlocked[7] = 1;
                            }
                            if (next_mission >= 17)
                            {
                                time_trial.unlock_second = 1;
                                menu_unlocked[8] = 1;
                            }
                            if (next_mission < 26)
                            {
                                begin_briefing();
                                camera_control.message_started = 0;
                                do
                                {
                                    if (messages.changed)
                                    {
                                        messages.changed = 0;
                                    }
                                    else
                                    {
                                        MESSAGE_ENTRY *entry = take_message(0);
                                        if (!entry)
                                            break;
                                        uint32 object_idx = entry->id;
                                        uint32 object_flag = mission_message(object_idx)->priority;
                                        if (object_flag != 0)
                                        {
                                            overlay_actor_mode = 2;
                                            show_message(entry);
                                            clear_actor_contacts();
                                        }
                                        if (messages.discard)
                                            remove_message(entry);
                                    }
                                } while (1);
                                sound_mix.music_active = 1;
                                xa_resume_music();
                                end_briefing();
                                sound_stop_scene();
                                save_retry_state();
                                run_progress_menu();
                            }
                            else
                                fade_scene();
                            clear_actor_contacts();
                            sound_stop_scene();
                            if (time_trial.active == 1)
                                drive_loop.exit_code = 31;
                            if (drive_loop.exit_code != 31)
                            {
                                reset_traffic_count();
                                restore_scene_checkpoint(3);
                                initialize_object_heap();
                            }
                            prime_frame_counter();
                            message_active = 0;
                            radio.inset = 1;
                            drive_loop.advance = 1;
                            if (time_trial.active == 1)
                                time_trial.new_rec = 0;
                            else
                                drive_loop.exit_code = 22;
                            playing = 0;
                            reset_weapon_disp();
                            if ((campaign_mission & 1) != 0)
                            {
                                player_lives += 1;
                                if ((sint32)player_lives >= 4)
                                    player_lives = 4;
                            }
                        }
                        if (drive_loop.exit_code - 30 < 2)
                        {
                            start_scr_fade(1, 12, 3);
                            sound_stop_scene();
                            run_result_menu();
                            clear_actor_contacts();
                            if (menu_result.quit == 1)
                            {
                                drive_loop.exit_code = 2;
                                drive_loop.game_over = 1;
                                drive_loop.advance = 0;
                            }
                            else
                            {
                                sound_stop_scene();
                                reset_traffic_count();
                                show_preview = 1;
                                restore_loadout(&mission_loadout);
                                playing = 0;
                                reset_weapon_disp();
                                restore_retry_state();
                                hud.lives_ticks = 60;
                                drive_loop.game_over = 0;
                                drive_loop.advance = 1;
                                drive_loop.exit_code = 22;
                            }
                        }
                        if (drive_loop.exit_code == 2)
                        {
                            sound_stop_scene();
                            reset_traffic_count();
                            show_preview = 1;
                            restore_loadout(&mission_loadout);
                            if (!time_trial.active && !menu_result.unlimited_lives)
                            {
                                player_lives -= 1;
                                if ((sint32)player_lives <= 0)
                                    drive_loop.game_over = 1;
                                hud.lives_ticks = 60;
                            }
                            playing = 0;
                            reset_weapon_disp();
                        }
                        if (drive_loop.exit_code == 3)
                        {
                            sound_mix.music_active = 1;
                            xa_resume_music();
                            playing = 0;
                            reset_weapon_disp();
                        }
                        if (drive_loop.exit_code == 4)
                        {
                            sound_mix.music_active = 1;
                            xa_resume_music();
                            playing = 0;
                            reset_weapon_disp();
                        }
                    } while (playing);
                    restore_map_effects();
                    sound_disable_reverb();
                    if (drive_loop.advance == 1)
                        goto mission_exit;
                    if (drive_loop.game_over == 1)
                        break;
                    if (!drive_loop.outcome)
                        goto mission_exit;
                }
                SetDispMask(0);
                drive_loop.outcome = 0;
                drive_loop.advance = 0;
                campaign_mission = 1;
                close_frame_events();
                events_open = 0;
            mission_exit:
                if (drive_loop.game_over == 1)
                    goto campaign_exit;
                if (drive_loop.exit_code == 3)
                {
                    time_trial.active = 0;
                    SetDispMask(0);
                    sound_stop_scene();
                    reset_traffic_count();
                    close_frame_events();
                    events_open = 0;
                    SetDispMask(1);
                    campaign_mission = 1;
                    drive_loop.advance = 0;
                    goto campaign_exit;
                }
                if (drive_loop.exit_code == 4)
                {
                    time_trial.active = 0;
                    SetDispMask(0);
                    sound_stop_scene();
                    reset_traffic_count();
                    SetDispMask(1);
                    drive_loop.exit_code = 22;
                    drive_loop.advance = 1;
                }
            } while (drive_loop.exit_code != 22);
            restore_scene_checkpoint(2);
            if ((sint32)campaign_mission >= 26)
                break;
            drive_loop.resume = 0;
            show_preview = 1;
        }
        completed = 1;
    campaign_exit:
        if (completed == 1)
        {
            uint32 completion_flags = boot_flags;
            clear_actor_contacts();
            boot_flags = completion_flags | 8;
            clear_video_memory(1);
            restore_scene_checkpoint(7);
            if (events_open == 1)
            {
                close_frame_events();
            }
            initialize_disc();
            play_outro();
            sound_disable_reverb();
            SpuInit();
            clear_video_memory(0);
            boot_flags |= 4;
            show_ending();
            return;
        }
    }
}

static void reset_after_credits(void)
{
    release_scene_actors();
    clear_object_heap();
    release_game_files();
    reset_placement_hits();
    scene_memory = (SCENE_MEMORY){0};
    map_window = (MAP_WINDOW){.detail = 2, .pending_detail = 2, .last_x = 9000, .last_y = 9000, .last_z = 9000};
    map_objects = (MAP_OBJECTS){0};
    scene_models = (SCENE_MODELS){0};
    seed_game_random(0);
    // boot flags, language, unlocked modes and trial records survive the handoff
    roads = mission_routes = (ROAD_NETWORK){0};
    previews = (PREVIEW_STATE){.gate = 10};
    game_disp = (GAME_DISPLAY){0};
    scr_fade = (SCREEN_FADE){0};
    game_clocks = (GAME_CLOCKS){0};
    frame_ticks = 0;
    camera_view = (CAMERA_VIEW){0};
    camera_control = (CAMERA_CONTROL){0};
    drive_loop = (DRIVE_LOOP){0};
    level_load = (LEVEL_LOAD){0};
    title_scr = (TITLE_SCREEN){0};
    reset_drive_icons();
    mission_data = (MISSION_HEADER){.lane_sign = 1};
    messages = (MESSAGE_QUEUE){.countdown = 2};
    mission_targets = (MISSION_TARGETS){0};
    pickups = (PICKUP_STATE){0};
    player_state = (PLAYER_STATE){.cols = 1};
    player_credits = mission_credits = 0;
    mission_result = mission_time_override = 0;
    mission_seconds = mission_tick_rate = 0;
    time_trial = (TRIAL_PROGRESS){0};
    countdown_enabled = 0;
    hud = (HUD){0};
    radio = (RADIO){0};
    caption = (CAPTION){0};
    show_diagnostics = overlay_actor_mode = browsing_history = message_input_delay = 0;
    history_requested = 0;
    sound_mix = (SOUND_MIX){.reverb_depth = 8191};
    sound_reset_channels();
    xa_reset_playback();
    reset_player_rec();
    reset_progress_code();
    reset_loadout();
    save_clear_pending();
    pad_init();
    menu_reset_settings();
    menu_reset_sequences();
}

void xport_main(void)
{
    pad_init();
    debug_memory_init();
    hd_install();
    if (!data_cd_install())
    {
        xport_message_error("Auto Destruct", "Cannot initialize extracted XA files");
        return;
    }
    psx_root_counter_bind(0, 0);
    for (;;)
    {
        run_campaign();
        reset_after_credits();
    }
}
