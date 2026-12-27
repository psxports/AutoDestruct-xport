#include <stddef.h>
#include <string.h>

#include "controller.h"
#include "psx.h"
#include "menu.h"
#include "time_trial.h"
#include "game_text.h"
#include "game_data.h"
#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "sound_bank.h"
#include "scene_models.h"
#include "game_display.h"
#include "game_time.h"
#include "game_save.h"

// little-endian save layout on Windows and Web
typedef struct
{
    uint32 checksum;
    sint16 mission, credits, fuel, effects, music, speech;
    uint16 layout;
    sint16 selection;
    LOADOUT equipment;
    TRIAL_PROGRESS progress;
} GAME_SAVE;

_Static_assert(sizeof(LOADOUT) == 84, "saved equipment size");
_Static_assert(offsetof(LOADOUT, sel) == 74, "saved weapon index");
_Static_assert(offsetof(GAME_SAVE, layout) == 16, "saved controller layout");
_Static_assert(offsetof(GAME_SAVE, equipment) == 20, "saved equipment");
_Static_assert(offsetof(GAME_SAVE, progress) == 104, "saved progress");
_Static_assert(offsetof(TRIAL_PROGRESS, best) == 12, "best times");
_Static_assert(offsetof(TRIAL_PROGRESS, last) == 132, "last times");
_Static_assert(offsetof(TRIAL_PROGRESS, new_rec) == 252, "record flag");
_Static_assert(offsetof(TRIAL_PROGRESS, unlock_first) == 274, "first unlock");
_Static_assert(offsetof(TRIAL_PROGRESS, unlock_second) == 280, "second unlock");
_Static_assert(sizeof(TRIAL_PROGRESS) == 300, "saved trial data");
_Static_assert(sizeof(GAME_SAVE) == 404, "save size");

static GAME_SAVE pending_save;
static sint32 load_pending;
static const char *save_message;
static uint32 save_message_menu;

static sint32 save_notify(sint32 result, const char *message)
{
    save_message = message;
    save_message_menu = cur_menu_page();
    return result;
}

const char *save_notice(uint32 menu)
{
    if (menu != save_message_menu)
        save_message = NULL;
    return save_message;
}

static uint32 save_checksum(const GAME_SAVE *save)
{
    FUNCTION_MARKER(0x800732C4, "1.EXE");
    const uint8 *data = (const uint8 *)save;
    uint32 sum = 0;
    for (uint32 offset = 4; offset < sizeof(*save); offset += 4)
    {
        uint32 word;
        memcpy(&word, data + offset, sizeof word);
        sum += word;
    }
    return sum;
}

static void capture_game(GAME_SAVE *save)
{
    FUNCTION_MARKER(0x80073330, "1.EXE");
    save->mission = (sint16)campaign_mission;
    save->credits = (sint16)player_credits;
    save->fuel = (sint16)player_state.fuel;
    save->effects = sound_mix.effects;
    save->music = (sint16)sound_mix.music;
    save->speech = (sint16)sound_mix.speech;
    save->selection = (sint16)player_lives;
    save->layout = (uint16)pad_layout_code();
    capture_loadout(&save->equipment);
    save->progress = time_trial;
}

sint32 save_game(void)
{
    GAME_SAVE save;
    capture_game(&save);
    save.checksum = save_checksum(&save);
    sint32 result = xport_save(&save, sizeof(save));
    return save_notify(result, result == 1 ? "GAME SAVED" : "SAVE FAILED");
}

static void apply_saved_game(void)
{
    FUNCTION_MARKER(0x80073574, "1.EXE");
    const GAME_SAVE *save = &pending_save;
    campaign_mission = save->mission;
    player_state.fuel = save->fuel;
    player_credits = save->credits;
    sound_mix.effects = save->effects;
    sound_mix.music = save->music;
    sound_mix.speech = save->speech;
    player_lives = save->selection;
    pad_restore_layout(save->layout);
    restore_loadout(&save->equipment);
    time_trial = save->progress;
    if (time_trial.active)
        sel_map = (uint16)time_trial.city;
}

sint32 restore_loaded_game(void)
{
    if (!load_pending)
        return 0;
    apply_saved_game();
    load_pending = 0;
    return 1;
}

sint32 load_game(void)
{
    GAME_SAVE save;
    sint32 size = xport_load(&save, sizeof(save));
    if (size <= 0)
        return save_notify(size, size == 0 ? "NO SAVE DATA" : "LOAD FAILED");
    if (size != sizeof(save) || save.checksum != save_checksum(&save) || save.layout > 7)
        return save_notify(-1, "LOAD FAILED");
    pending_save = save;
    apply_saved_game();
    load_pending = 1;
    return save_notify(1, "GAME LOADED");
}

void save_clear_pending(void)
{
    load_pending = 0;
    save_message = NULL;
}
