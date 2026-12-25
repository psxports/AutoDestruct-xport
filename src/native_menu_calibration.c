#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include <stddef.h>
#include "sound_bank.h"
#include "scene_models.h"
#include "game_display.h"
#include "game_time.h"
#include "native_game_save.h"
#include "game_scene.h"
#include <string.h>
#include "native_call_dispatch.h"


static uint32 calibration_menu_entry(uint32 menu, uint32 item)
{
    return r_u32(0x80091EE0 + 12 * menu) + 16 * item;
}

uint32 sub_8007288C(uint32 item)
{
    uint32 menu, packed, phase, elapsed, controller = 0, show_hint = 0;
    uint32 text, result, mode;
    sint32 message = -1;
    FUNCTION_MARKER(0x8007288C, "1.EXE");
    menu = r_u32(0x800A645C);
    packed = (uint32)r_s16(calibration_menu_entry(menu, item) + 14);
    elapsed = (packed & 0xFF00) >> 8;
    phase = packed & 255;
    mode = r_u32(0x800A6464);
    if ((mode == 1 || mode == 5) && (uint16)controller_pressed(0x800))
    {
        w_u16(calibration_menu_entry(r_u32(0x800A645C), item) + 14, 0);
        sub_8007040C();
        stick_reset_calibration();
        return twist_reset_calibration();
    }
    if ((uint16)controller_pressed(16))
    {
        w_u16(calibration_menu_entry(r_u32(0x800A645C), item) + 14, 0);
        stick_reset_calibration();
        return twist_reset_calibration();
    }
    if ((sint16)controller_kind() == 2)
        controller = 2;
    controller_steering();
    queue_blended_tile(199, 0xFFFFFF, 2, -160, -28, 320, 42);
    switch (phase)
    {
        case 0:
            phase = 1;
            calibration_begin();
            break;
        case 1:
            message = (sint32)controller;
            show_hint = 1;
            if ((uint16)controller_pressed(64))
            {
                phase = 2;
                if (controller)
                    twist_capture_center();
                else
                    stick_capture_center();
            }
            break;
        case 2:
            message = (sint32)controller + 1;
            show_hint = 1;
            elapsed = 0;
            if (controller)
                twist_track_range();
            else
                stick_track_range();
            if ((uint16)controller_pressed(64))
            {
                phase = 4;
                result = controller ? twist_finish_calibration() : stick_finish_calibration();
                if (result)
                    phase = 3;
            }
            break;
        case 3:
        case 4:
            message = phase == 3 ? 5 : 4;
            if ((sint32)elapsed >= 96)
            {
                w_u16(calibration_menu_entry(r_u32(0x800A645C), item) + 14, 0);
                return sub_800703B4();
            }
            elapsed += frame_ticks;
            break;
    }
    if (message != -1)
    {
        text = sub_8006F554(r_u32(0x800A8BD0), (uint32)message);
        sub_80043820(text, r_u32(0x80092218 + 4 * (uint32)message), 30, show_hint ? 100 : 107, 100, 0);
        if (show_hint)
        {
            text = sub_8006F554(r_u32(0x800A8BD0), 6);
            result = sub_80043820(text, 0x7F7F7F, 30, 114, 100, 0);
            sub_80043820(controller ? 0x800A64F8 : 0x800A64FC, 0x7F7F7F, result + 44, 114, 100, 0);
        }
    }
    if (menu != r_u32(0x800A645C))
        return 0xFFFF0000;
    packed = ((packed & 0xFFFF00FF) | (elapsed << 8));
    packed = (packed & 0xFFFFFF00) | phase;
    result = calibration_menu_entry(menu, item);
    w_u16(result + 14, packed);
    return result;
}

uint32 sub_8007326C(void)
{
    sint16 value;
    FUNCTION_MARKER(0x8007326C, "1.EXE");
    w_u32(0x800A6510, 0);
    w_u32(0x800A6514, 0);
    w_u32(0x800A98F8, 0);
    w_u32(0x800A7E0C, 0);
    w_u32(0x800A7794, 0);
    w_u32(0x800A650C, 0);
    w_u32(0x800A6520, 0);
    value = scene_model_id(223);
    w_u32(0x800A7DF8, 0xFFFFFFFF);
    w_u32(0x800A7800, 0);
    w_u32(0x800A7804, 0);
    w_u32(0x800A7808, 725);
    w_u16(0x800A7810, 0);
    w_u16(0x800A7812, 0);
    w_u16(0x800A7814, 0);
    w_u16(0x800A77E8, (uint16)value);
    return 725;
}

// little-endian save layout on Windows and Web
typedef struct
{
    uint32 checksum;
    sint16 mission, credits, fuel, effects, music, speech;
    uint16 layout;
    sint16 selection;
    LOADOUT equipment;
    uint32 progress[75];
} GAME_SAVE;

_Static_assert(sizeof(LOADOUT) == 84, "saved equipment size");
_Static_assert(offsetof(LOADOUT, selected) == 74, "saved weapon index");
_Static_assert(offsetof(GAME_SAVE, layout) == 16, "saved controller layout");
_Static_assert(offsetof(GAME_SAVE, equipment) == 20, "saved equipment");
_Static_assert(offsetof(GAME_SAVE, progress) == 104, "saved progress");
_Static_assert(sizeof(GAME_SAVE) == 404, "save size");

static GAME_SAVE ad_pending_save;
static sint32 ad_load_pending;
static const char *ad_save_message;
static uint32 ad_save_message_menu;

static sint32 ad_save_notify(sint32 result, const char *message)
{
    ad_save_message = message;
    ad_save_message_menu = r_u32(0x800A645Cu);
    return result;
}

const char *ad_save_notice(uint32 menu)
{
    if (menu != ad_save_message_menu)
        ad_save_message = NULL;
    return ad_save_message;
}

static void ad_add_pause_save(uint32 menu, uint32 storage, uint32 entries)
{
    uint32 old = r_u32(0x80091EE0u + menu * 12u);
    memcpy(psx_addr(storage, entries * 16u), psx_addr(old, entries * 16u), entries * 16u);
    xport_guest_fill(storage + entries * 16u, 0u, 32u);
    w_u32(storage + entries * 16u, 1u);
    w_u16(storage + entries * 16u + 12u, 41u);
    w_u32(0x80091EE0u + menu * 12u, storage);
}

void ad_init_save_menu(void)
{
    w_u16(0x800917D4u, 40u);
    w_u16(0x800917D6u, 0u);
    w_u16(0x80091C34u, 41u);
    w_u16(0x80091C36u, 0u);
    // Reuse obsolete card-menu storage while preserving every existing pause action
    ad_add_pause_save(1u, 0x80091C68u, 7u);
    ad_add_pause_save(5u, 0x80091CF8u, 4u);
}

static uint32 ad_load_le32(const uint8 *data)
{
    return (uint32)data[0] | ((uint32)data[1] << 8) | ((uint32)data[2] << 16) | ((uint32)data[3] << 24);
}

static uint32 save_checksum(const GAME_SAVE *save)
{
    FUNCTION_MARKER(0x800732C4u, "1.EXE");
    const uint8 *data = (const uint8 *)save;
    uint32 sum = 0;
    for (uint32 offset = 4; offset < sizeof(*save); offset += 4)
    {
        sum += ad_load_le32(data + offset);
    }
    return sum;
}

static void capture_game(GAME_SAVE *save)
{
    FUNCTION_MARKER(0x80073330u, "1.EXE");
    save->mission = r_s16(0x800A854Cu);
    save->credits = (sint16)player_credits;
    save->fuel = (sint16)player_state.fuel;
    save->effects = (sint16)sound_mix.effects;
    save->music = (sint16)sound_mix.music;
    save->speech = (sint16)sound_mix.speech;
    save->selection = r_s16(0x800A84A0u);
    save->layout = (uint16)controller_layout_code();
    capture_loadout(&save->equipment);
    for (uint32 i = 0; i < 75; ++i)
    {
        save->progress[i] = r_u32(0x800A9760u + 4 * i);
    }
}

sint32 ad_save_game(void)
{
    GAME_SAVE save;
    capture_game(&save);
    save.checksum = save_checksum(&save);
    sint32 result = xport_save(&save, sizeof(save));
    return ad_save_notify(result, result == 1 ? "GAME SAVED" : "SAVE FAILED");
}

static void ad_apply_saved_game(void)
{
    FUNCTION_MARKER(0x80073574u, "1.EXE");
    const GAME_SAVE *save = &ad_pending_save;
    w_u32(0x800A854Cu, (uint32)save->mission);
    player_state.fuel = (uint32)save->fuel;
    player_credits = (uint32)save->credits;
    sound_mix.effects = save->effects;
    sound_mix.music = (uint32)save->music;
    sound_mix.speech = (uint32)save->speech;
    w_u32(0x800A84A0u, (uint32)save->selection);
    controller_restore_layout(save->layout);
    restore_loadout(&save->equipment);
    for (uint32 i = 0; i < 75; ++i)
    {
        w_u32(0x800A9760u + 4 * i, save->progress[i]);
    }
    if (save->progress[0])
        w_u16(0x800A6DE0u, (uint16)save->progress[1]);
}

sint32 ad_restore_loaded_game(void)
{
    if (!ad_load_pending)
        return 0;
    ad_apply_saved_game();
    ad_load_pending = 0;
    return 1;
}

sint32 ad_load_game(void)
{
    GAME_SAVE save;
    sint32 size = xport_load(&save, sizeof(save));
    if (size <= 0)
        return ad_save_notify(size, size == 0 ? "NO SAVE DATA" : "LOAD FAILED");
    if (size != sizeof(save) || save.checksum != save_checksum(&save) || save.layout > 7)
        return ad_save_notify(-1, "LOAD FAILED");
    ad_pending_save = save;
    ad_apply_saved_game();
    ad_load_pending = 1;
    return ad_save_notify(1, "GAME LOADED");
}
