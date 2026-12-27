#include <string.h>
#include <stdlib.h>

#include "hud.h"
#include "message_view.h"
#include "radio.h"
#include "xa_playback.h"
#include "game_display.h"
#include "sound_bank.h"
#include "actor_contacts.h"
#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "map_objects.h"
#include "object_heap.h"
#include "map_window.h"
#include "ambient_spawn.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "controller.h"
#include "psx.h"
#include "drive_scene.h"
#include "time_trial.h"

uint16 controls_locked;
static uint32 cycle_held, icon_slot = 1;

static void copy_weapon_icon(uint32 slot, int wait)
{
    static const sint16 src[32][2] = {
        {504, 0 },
        {504, 0 },
        {496, 0 },
        {496, 0 },
        {504, 32},
        {456, 0 },
        {456, 0 },
        {456, 0 },
        {448, 32},
        {448, 32},
        {456, 32},
        {456, 32},
        {448, 0 },
        {448, 0 },
        {464, 0 },
        {464, 0 },
        {472, 0 },
        {472, 0 },
        {480, 0 },
        {488, 0 },
        {488, 0 },
        {488, 0 },
        {464, 32},
        {464, 32},
        {472, 32},
        {472, 32},
        {480, 32},
        {488, 32},
        {448, 0 },
        {448, 0 },
        {448, 0 },
        {496, 32},
    };
    static const sint16 target[4][2] = {
        {560, 0 },
        {568, 0 },
        {560, 32},
        {568, 32},
    };
    uint32 weapon = sel_weapon();
    if (weapon >= 32 || slot >= 4)
        abort();
    PSX_RECT rect = {src[weapon][0], src[weapon][1], 8, 32};
    if (wait)
        DrawSync(0);
    MoveImage(&rect, target[slot][0], target[slot][1]);
}

static void reset_pickup_notice(void)
{
    FUNCTION_MARKER(0x80058418, "1.EXE");
    pickups.kind = 0;
    pickups.level = 0;
    pickups.changed = 0;
    hud.pickup_ticks = 0;
}

static void cycle_weapon(uint32 flags)
{
    FUNCTION_MARKER(0x800596DC, "1.EXE");
    if (!(flags & 2))
    {
        cycle_held = 0;
        return;
    }
    if (cycle_held || previews.gate != 10)
        return;
    next_weapon();
    for (uint32 attempt = 0; (sint16)sel_ammo() <= 0 && attempt < 32; ++attempt)
    {
        next_weapon();
    }
    hud.weapon_ticks = 30;
    if ((sint16)sel_ammo() <= 0)
    {
        select_weapon(31);
        hud.weapon_ticks = 0;
    }
    cycle_held = 1;
    previews.gate = 0;
    copy_weapon_icon(icon_slot, 0);
    icon_slot = icon_slot + 1 & 3;
}

void check_ammo(void)
{
    FUNCTION_MARKER(0x8005982C, "1.EXE");
    if ((sint16)sel_ammo() <= 0)
        cycle_weapon(2);
}

static void fill_weapon_icons(void)
{
    FUNCTION_MARKER(0x8005A9FC, "1.EXE");
    if ((sint16)sel_ammo() <= 0)
        select_weapon(31);
    for (uint32 slot = 0; slot < 4; ++slot)
    {
        copy_weapon_icon(slot, 1);
    }
}

static uint32 initialize_weapon_disp(void)
{
    FUNCTION_MARKER(0x80057AB0, "1.EXE");
    previews.hud = (MODEL_PREVIEW){
        {0, 0, 0xD48},
        {0, 0, 0xC00}
    };
    reset_pickup_notice();
    reset_weapons();
    for (uint32 slot = 0; slot < 4; ++slot)
    {
        check_ammo();
        DrawSync(0);
    }
    hud.weapon_ticks = 0;
    return reset_damage_disp();
}

uint32 reset_weapon_disp(void)
{
    FUNCTION_MARKER(0x80057A90, "1.EXE");
    return initialize_weapon_disp();
}

static void reset_game_input(void)
{
    FUNCTION_MARKER(0x80038B78, "1.EXE");
    menu_buttons = 0;
    camera_control.buttons = 0;
    pad_state.held_buttons = 0;
    pad_state.suppress_first_action = 0;
}

static uint32 map_drive_buttons(uint32 buttons)
{
    FUNCTION_MARKER(0x80038CDC, "1.EXE");
    uint32 mode, bits, result = 0, masks;
    camera_control.buttons = 0;
    uint32 cycle = 0;
    mode = pad_kind();
    masks = pad_state.action_masks[2] | pad_state.action_masks[3] | pad_state.action_masks[1] | 0x900;
    if ((sint16)mode != 2)
        masks |= pad_state.action_masks[6];
    bits = (uint16)(buttons & ~masks) | (uint32)(sint32)(sint16)pad_pressed(PADselect);
    bits |= (uint32)(sint32)(sint16)pad_pressed(PADstart);
    bits |= ((sint16)pad_pressed(pad_state.action_masks[1]));
    bits |= ((sint16)pad_pressed(pad_state.action_masks[3]));
    if ((sint16)pad_kind() != 2)
        bits |= ((sint16)pad_pressed(pad_state.action_masks[6]));
    bits = (uint16)(bits | pad_pressed(pad_state.action_masks[2]));
    if (bits & 256)
    {
        if (!time_trial.active && (!hud.warning || hud.warning == 3))
            history_requested = 1;
        return 0;
    }
    if (bits & 2048)
    {
        if (!message_active)
            game_paused = 1;
        return 0;
    }
    if (!message_active)
    {
        if ((sint16)pad_kind() != 2 || (sint16)pad_kind() != 3)
        {
            if (bits & 32768)
                result = 8;
            else if (bits & 8192)
                result = 16;
        }
        if (bits & 16384)
            result |= 2;
        if (bits & pad_state.action_masks[3])
            camera_control.buttons = 4;
        if ((pad_kind() << 16 == 0 || (sint16)pad_kind() == 3) && bits & pad_state.action_masks[6])
            camera_control.buttons = 1;
        camera_control.rear_view = (sint16)pad_kind() == 2 ? (bits & 4096) != 0 : (bits & 2) != 0;
        if (bits & pad_state.action_masks[2])
            use_nitro();
        if (bits & pad_state.action_masks[0])
        {
            if (!pad_state.suppress_first_action)
                result |= 64;
        }
        else
            pad_state.suppress_first_action = 0;
        if (bits & pad_state.action_masks[4])
            result |= 1;
        if (((sint16)pad_kind() != 2 || (sint16)pad_kind() != 3) && bits & 4096)
            result |= 1;
        if (bits & pad_state.action_masks[5])
            result |= 4;
        if (bits & pad_state.action_masks[1])
        {
            cycle = 2;
            sound_play(7, 2048, 255, NULL);
        }

        cycle_weapon(cycle);
    }
    if (((uint16)mission_result) - 1u < 3)
        result |= 4;
    if (message_active == 1)
        result |= 4;
    return ((sint16)result);
}

sint32 read_drive_buttons(void)
{
    uint32 buttons;
    FUNCTION_MARKER(0x8003B170, "1.EXE");
    if (controls_locked)
    {
        player_state.buttons = 4;
        menu_buttons = 4;
    }
    else
    {
        buttons = pad_buttons();
        buttons = map_drive_buttons(((sint16)buttons));
        player_state.buttons = buttons;
    }
    if ((sint16)pad_kind() != -1)
        return 0;
    game_paused = 1;
    return -1;
}

uint32 initialize_preview_scene(void)
{
    FUNCTION_MARKER(0x8003C394, "1.EXE");
    seed_game_random(0);
    reset_traffic_links();
    initialize_background_model();
    initialize_weapon_disp();
    return initialize_lighting(1);
}

void initialize_drive_scene(sint16 mode)
{
    FUNCTION_MARKER(0x8003C2B8, "1.EXE");
    select_mission_target(NULL);
    map_window.layer = 0;
    prepare_col_shapes();
    reset_actor_list();
    reset_traffic();
    if (mode == 0)
    {
        initialize_placement_rots();
        reset_game_input();
    }
    if (mode == 1)
    {
        restore_player_scene();
        reset_map_window();
    }
    seed_game_random(0);
    reset_traffic_links();
    initialize_background_model();
    initialize_follow_camera();
    initialize_lighting(0);
    reset_model_anim();
    fill_weapon_icons();
}

void reset_drive_icons(void)
{
    controls_locked = cycle_held = 0;
    icon_slot = 1;
}
