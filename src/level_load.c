#include "menu.h"
#include "sun.h"
#include "drive_scene.h"
#include "hud.h"
#include "time_trial.h"
#include "mission.h"
#include "data_cd.h"
#include "game_data.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "object_heap.h"
#include "scene_memory.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "controller.h"
#include "psx.h"
#include "psx_spu.h"
#include "level_load.h"
#include "map_window.h"
#include "player_state.h"
#include "weapons.h"

LEVEL_LOAD level_load;

static struct
{
    uint32 credits, mission, lives;
    sint16 engine, tires, armor;
} retry;

void initialize_disc(void)
{
    FUNCTION_MARKER(0x80059E2C, "1.EXE");
    CdInit();
}

static void clear_loading_pages(void)
{
    FUNCTION_MARKER(0x8003BFAC, "1.EXE");
    initialize_lighting(1);
    for (uint32 i = 0; i < 2; ++i)
    {
        queue_blended_tile(150, 0xFFFFFF, 2, -160, -120, 320, 256);
        update_lighting();
        clear_actor_draws();
        present_frame(0);
    }
    initialize_lighting(0);
}

static void activate_map(void)
{
    FUNCTION_MARKER(0x800651AC, "1.EXE");
    map_objects.number = *map_objects.map_number;
    map_objects.disabled_count = 0;
    initialize_placement_rots();
}

uint32 load_scene(uint32 sel)
{
    FUNCTION_MARKER(0x8003B574, "1.EXE");
    if (level_load.reload == 2)
    {
        uint32 grps = load_speech_lens();
        allocate_prim_buffers(0);
        clear_loading_pages();
        SetDispMask(1);
        reset_trial_times();
        if (boot_flags)
            import_trial_recs();
        else
            export_trial_recs();
        time_trial.unlock_first = 0;
        time_trial.unlock_second = 0;
        if (boot_flags & 8)
        {
            time_trial.unlock_first = 1;
            menu_unlocked[7] = 1;
            time_trial.unlock_second = 1;
            menu_unlocked[8] = 1;
        }
        time_trial.active = 0;
        discover_audio_sectors(grps);
        load_speech_idx();
        load_language();
        save_scene_checkpoint(5);
        save_scene_checkpoint(7);
        restore_scene_checkpoint(7);
        save_scene_checkpoint(2);
        save_scene_checkpoint(1);
    }
    initialize_lighting(1);
    restore_scene_checkpoint(1);
    uint32 start = scene_pos(1);
    allocate_prim_buffers(sel);
    game_disp.reserved_bytes = scene_pos(1) - start;
    SetDispMask(1);
    if (level_load.reload)
        sound_bank_load();
    load_map_files(((sint16)sel));
    level_load.loaded_map = sel;
    save_scene_checkpoint(2);
    if (time_trial.active)
        sel = load_mission_file(time_trial.course);
    else if (!demo_mode || demo_mode == 2)
        sel = load_mission_file(campaign_mission);
    else if (demo_mode == 1)
        sel = load_mission_file(sel);
    save_scene_checkpoint(3);
    initialize_object_heap();
    prepare_scene_models();
    set_preview_pal();
    activate_map();
    initialize_flares();
    if (!hud.pal_ready)
    {
        capture_gauges();
        hud.pal_ready = 1;
    }
    level_load.reload = 0;
    return sel;
}

void load_attract_scene(void)
{
    FUNCTION_MARKER(0x8003B864, "1.EXE");
    initialize_disc();
    restore_scene_checkpoint(2);
    uint32 prev = ((sint16)sel_map);
    demo_mode = 1;
    if (level_load.loaded_map != prev)
    {
        sel_map = load_scene(prev);
        initialize_preview_scene();
    }
    else
    {
        sel_map = load_mission_file(level_load.loaded_map);
        initialize_preview_scene();
        save_scene_checkpoint(3);
        initialize_object_heap();
    }
}

static sint32 mission_exists(const char *path)
{
    FUNCTION_MARKER(0x8005A54C, "1.EXE");
    size_t bytes;
    return xport_cd_file_size_native(path, "DATA", &bytes) ? 1 : -1;
}

static sint32 find_demo(uint32 idx)
{
    FUNCTION_MARKER(0x8003B990, "1.EXE");
    char path[] = "\\MI_DATA\\L0\\0\\00.MIS;1";
    sint32 number = (sint16)(idx + 50);
    path[10] = (char)('0' + text_language);
    path[12] = path[14] = (char)('0' + number / 10);
    path[15] = (char)('0' + number % 10);
    return mission_exists(path);
}

sint32 load_preview(uint32 idx, uint32 mode)
{
    FUNCTION_MARKER(0x8003B8E8, "1.EXE");
    sint32 demo_status = 0;
    initialize_disc();
    restore_scene_checkpoint(2);
    demo_mode = mode;
    if (mode == 2)
    {
        demo_status = find_demo(idx);
        if (demo_status == -1)
            demo_mode = 0;
    }
    sel_map = load_mission_file(idx);
    initialize_preview_scene();
    save_scene_checkpoint(3);
    initialize_object_heap();
    return demo_status;
}

void save_retry_state(void)
{
    FUNCTION_MARKER(0x800734C0, "1.EXE");
    player_state.fuel = 100;
    player_state.health = 2048;
    set_vehicle_health(2048);
    equip_armor(((sint16)equipped_armor()) | 255);
    retry.credits = player_credits;
    retry.armor = (sint16)equipped_armor();
    retry.mission = campaign_mission;
    retry.tires = (sint16)equipped_tires();
    retry.engine = (sint16)equipped_engine();
    retry.lives = player_lives;
}

void restore_retry_state(void)
{
    FUNCTION_MARKER(0x80073438, "1.EXE");
    player_credits = retry.credits;
    equip_armor(((sint16)(retry.armor | 255)));
    campaign_mission = retry.mission;
    equip_tires(retry.tires);
    equip_engine(retry.engine);
    player_state.fuel = 100;
    set_vehicle_health(2048);
    player_state.health = 2048;
    player_lives = retry.lives;
}
