#include <stdlib.h>

#include "menu.h"
#include "game_data.h"
#include "game_text.h"
#include "game_time.h"
#include "game_display.h"
#include "controller.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "xa_playback.h"
#include "map_objects.h"
#include "scene_models.h"
#include "mission.h"
#include "player_state.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "camera_view.h"
#include "message_view.h"
#include "radio.h"
#include "time_trial.h"
#include "sprite_effects.h"
#include "game_save.h"

typedef struct
{
    uint32 kind;
    void (*draw)(uint32);
    void (*adjust)(uint32);
    uint16 action, val;
} MENU_ITEM;

typedef struct
{
    uint16 title, labels;
    void (*draw)(void);
    MENU_ITEM *items;
    uint32 count;
} MENU_PAGE;

typedef struct
{
    uint32 page, selection, root, active;
    uint32 width, depth, stack[16];
    uint32 music_paused;
    sint32 prev_pad;
    uint16 sample;
} MENU_NAVIGATION;

static MENU_NAVIGATION navigation = {.active = 1};

MENU_RESULT menu_result;

static const uint16 vehicle_choices[15] = {5, 6, 7, 8, 9, 10, 11, 12, 15, 160, 161, 162, 163, 164, 165};
static const uint8 equipment_labels[3][9] = {
    {122, 123, 124},
    {126, 127, 128},
    {59, 60, 61, 58, 57, 43, 42, 68, 66},
};
static const uint8 equipment_limits[3] = {2, 2, 8};

static uint32 read_menu_buttons(void);
static void push_menu_val(uint32 val);
static uint32 pop_menu_val(void);
static void sync_equipment(void);
static void sync_volume(void);
static uint32 menu_row(uint32 idx);
static void draw_menu_labels(uint32 page);
static void update_menu_items(void);
static void activate_menu_item(void);
static void enter_submenu(void);
static void menu_back(void);
static void close_menu(void);
static void reset_menu(void);
static void sync_menu_pad(void);
static void return_to_menu(uint32 page);
static uint32 menu_accepts_input(uint32 root);
static void move_menu_selection(uint32 buttons);
static uint32 visible_selection(uint32 selection);
static void draw_menu_buttons(const uint8 *list);
static void draw_menu_help(uint32 page);
static uint32 adjust_slider(uint32 step, uint32 count, uint32 item);
static uint32 limit_menu_val(uint32 val, uint32 minimum, uint32 maximum);
static void apply_equipment(uint32 item, uint32 level);
static uint32 draw_version_text(uint32 y);
static void draw_toggle(uint32 item);
static void draw_mission_number(uint32 item);
static void adjust_mission_number(uint32 item);
static void pause_menu_music(void);
static void draw_slider(uint32 idx);
static void adjust_stream_volume(uint32 item);
static void adjust_volume(uint32 item);
static void draw_pad_bindings(void);
static void choose_pad_layout(uint32 row);
static void adjust_deadzone(uint32 item);
static void draw_vehicle_choice(uint32 item);
static void choose_vehicle(uint32 item);
static void enter_progress_code(uint32 item);
static void draw_progress_code(void);
static void draw_equipment(uint32 item);
static void choose_equipment(uint32 item);
static void draw_version(void);
static void calibrate_pad(uint32 item);

static MENU_ITEM main_items[] = {
    {1,   NULL, NULL, 23, 0 },
    {1,   NULL, NULL, 1,  12},
    {1,   NULL, NULL, 1,  2 },
    {259, NULL, NULL, 40, 0 },
    {1,   NULL, NULL, 1,  14},
};

static MENU_ITEM pause_items[] = {
    {1,   NULL, NULL, 3,  0 },
    {256, NULL, NULL, 4,  0 },
    {1,   NULL, NULL, 1,  4 },
    {1,   NULL, NULL, 1,  2 },
    {1,   NULL, NULL, 1,  6 },
    {257, NULL, NULL, 1,  3 },
    {267, NULL, NULL, 1,  30},
    {1,   NULL, NULL, 41, 0 },
};

static MENU_ITEM options_items[] = {
    {1,   NULL, NULL, 1, 7},
    {261, NULL, NULL, 1, 8},
};

static MENU_ITEM cheats_items[] = {
    {268, draw_mission_number, adjust_mission_number, 18, 10},
    {269, NULL,                NULL,                  35, 0 },
    {270, NULL,                NULL,                  11, 0 },
    {271, NULL,                NULL,                  12, 0 },
    {272, NULL,                NULL,                  14, 0 },
    {1,   draw_toggle,         NULL,                  15, 0 },
    {273, draw_toggle,         NULL,                  9,  0 },
    {274, draw_toggle,         NULL,                  16, 0 },
    {1,   draw_toggle,         NULL,                  34, 0 },
    {258, draw_toggle,         NULL,                  17, 0 },
    {275, NULL,                NULL,                  13, 0 },
    {276, NULL,                NULL,                  1,  29},
};

static MENU_ITEM retry_items[] = {
    {1, NULL, NULL, 2, 0},
    {1, NULL, NULL, 5, 0},
};

static MENU_ITEM trial_pause_items[] = {
    {1, NULL, NULL, 3,  0 },
    {1, NULL, NULL, 1,  15},
    {1, NULL, NULL, 1,  2 },
    {1, NULL, NULL, 1,  16},
    {1, NULL, NULL, 41, 0 },
};

static MENU_ITEM quit_items[] = {
    {1, NULL, NULL, 2, 0},
    {1, NULL, NULL, 6, 0},
};

static MENU_ITEM sound_items[] = {
    {128, draw_slider, adjust_stream_volume, 21, 32},
    {129, draw_slider, adjust_volume,        19, 32},
    {130, draw_slider, adjust_stream_volume, 20, 32},
    {265, NULL,        NULL,                 22, 10},
    {1,   NULL,        NULL,                 2,  0 },
};

static MENU_ITEM buttons_items[] = {
    {1,   choose_pad_layout, NULL, 0,  0},
    {265, NULL,              NULL, 38, 0},
    {1,   NULL,              NULL, 2,  0},
};

static MENU_ITEM analog_items[] = {
    {1,   choose_pad_layout, NULL, 0,  0},
    {265, NULL,              NULL, 38, 0},
    {1,   NULL,              NULL, 2,  0},
};

static MENU_ITEM steering_items[] = {
    {1, NULL, NULL, 1, 9 },
    {1, NULL, NULL, 1, 11},
};

static MENU_ITEM calibration_items[] = {
    {1, draw_slider, adjust_deadzone, 0,  18},
    {1, NULL,        NULL,            1,  31},
    {1, NULL,        NULL,            39, 0 },
    {1, NULL,        NULL,            2,  0 },
};

static MENU_ITEM modes_items[] = {
    {1,   NULL, NULL, 24, 0},
    {262, NULL, NULL, 26, 0},
    {263, NULL, NULL, 25, 0},
    {264, NULL, NULL, 27, 0},
};

static MENU_ITEM vehicles_items[] = {
    {1, draw_vehicle_choice, choose_vehicle, 28, 0},
};

static MENU_ITEM code_items[] = {
    {1, enter_progress_code, NULL, 0, 0},
};

static MENU_ITEM progress_items[] = {
    {1,   NULL, NULL, 29, 0},
    {259, NULL, NULL, 41, 0},
};

static MENU_ITEM results_items[] = {
    {1, NULL, NULL, 33, 0},
    {1, NULL, NULL, 1,  6},
};

static MENU_ITEM trial_results_items[] = {
    {1,   NULL, NULL, 33, 0 },
    {266, NULL, NULL, 1,  28},
    {1,   NULL, NULL, 1,  6 },
};

static MENU_ITEM card_result_items[] = {
    {1, NULL, NULL, 0, 0},
};

static MENU_ITEM equipment_items[] = {
    {1,   draw_equipment, choose_equipment, 0,  0},
    {1,   draw_equipment, choose_equipment, 0,  0},
    {1,   draw_equipment, choose_equipment, 0,  0},
    {260, NULL,           choose_vehicle,   28, 0},
};

static MENU_ITEM extras_items[] = {
    {1, NULL,        NULL, 10, 0},
    {1, draw_toggle, NULL, 8,  0},
    {1, draw_toggle, NULL, 37, 0},
    {1, draw_toggle, NULL, 7,  1},
};

static MENU_ITEM calibrate_items[] = {
    {1, calibrate_pad, NULL, 0, 0},
};

static MENU_PAGE pages[32] = {
    [0] = {0,   18,  NULL,               main_items,          5 },
      [1] = {8,   25,  NULL,               pause_items,         8 },
      [2] = {3,   20,  NULL,               options_items,       2 },
      [3] = {11,  31,  NULL,               cheats_items,        12},
      [4] = {9,   30,  NULL,               retry_items,         2 },
      [5] = {8,   27,  NULL,               trial_pause_items,   5 },
      [6] = {10,  30,  NULL,               quit_items,          2 },
      [7] = {6,   24,  pause_menu_music,   sound_items,         5 },
      [8] = {4,   21,  draw_pad_bindings,  buttons_items,       3 },
      [9] = {4,   22,  draw_pad_bindings,  analog_items,        3 },
      [10] = {4,   28,  NULL,               steering_items,      2 },
      [11] = {14,  29,  NULL,               calibration_items,   4 },
      [12] = {2,   19,  NULL,               modes_items,         4 },
      [13] = {56,  56,  NULL,               vehicles_items,      1 },
      [14] = {5,   23,  NULL,               code_items,          1 },
      [15] = {129, 30,  NULL,               retry_items,         2 },
      [16] = {130, 30,  NULL,               quit_items,          2 },
      [17] = {12,  132, draw_progress_code, progress_items,      2 },
      [26] = {135, 136, NULL,               results_items,       2 },
      [27] = {154, 153, NULL,               trial_results_items, 3 },
      [28] = {16,  12,  NULL,               card_result_items,   1 },
      [29] = {53,  54,  NULL,               equipment_items,     4 },
      [30] = {159, 160, draw_version,       extras_items,        4 },
    [31] = {14,  36,  NULL,               calibrate_items,     1 },
};

static MENU_ITEM *menu_item(uint32 idx)
{
    MENU_PAGE *page = &pages[navigation.page];
    XASSERT(idx < page->count);
    if (idx >= page->count)
        abort();
    return &page->items[idx];
}

uint32 cur_menu_page(void)
{
    return navigation.page;
}

static uint32 read_menu_buttons(void)
{
    FUNCTION_MARKER(0x8006F58C, "1.EXE");
    uint32 masks[10] = {PADLup, PADLdown, (uint32)(sint16)PADLleft, PADLright, PADRup, PADRdown, PADRleft, PADRright, PADstart, PADselect}, result = 0;
    for (uint32 idx = 0; idx < 10; ++idx)
    {
        result |= ((sint16)pad_pressed(masks[idx]));
    }
    return result;
}

static void push_menu_val(uint32 val)
{
    FUNCTION_MARKER(0x8006F6E8, "1.EXE");
    XASSERT(navigation.depth < 16);
    if (navigation.depth >= 16)
        abort();
    navigation.stack[navigation.depth++] = val;
}

static uint32 pop_menu_val(void)
{
    FUNCTION_MARKER(0x8006F710, "1.EXE");
    XASSERT(navigation.depth);
    if (!navigation.depth)
        abort();
    return navigation.stack[--navigation.depth];
}

static void sync_equipment(void)
{
    FUNCTION_MARKER(0x8006F738, "1.EXE");
    cheats_items[0].val = (uint16)campaign_mission;
    equipment_items[0].val = (uint16)equipped_engine();
    equipment_items[1].val = (uint16)equipped_tires();
    equipment_items[2].val = player_armor >> 8;
}

void reset_menu_cheats(void)
{
    FUNCTION_MARKER(0x8006F790, "1.EXE");
    cheats_items[6].val = 0;
    cheats_items[7].val = 0;
}

static void sync_volume(void)
{
    FUNCTION_MARKER(0x8006F7A8, "1.EXE");
    sound_items[0].val = (uint16)((sint32)sound_mix.music / 512);
    sound_items[1].val = (uint16)(sound_mix.effects / 256);
    sound_items[2].val = (uint16)((sint32)sound_mix.speech / 512);
    navigation.music_paused = 0;
}

static uint32 menu_row(uint32 idx)
{
    FUNCTION_MARKER(0x8006F818, "1.EXE");
    uint32 row = 0;
    while (idx)
    {
        if (menu_item_visible(menu_item(--idx)->kind))
            ++row;
    }
    return row;
}

static void draw_menu_labels(uint32 page)
{
    FUNCTION_MARKER(0x8006F950, "1.EXE");
    static const uint32 tint[4] = {0x1F1F1F, 0, 0x2F2F2F, 0};
    uint32 row = 30;
    navigation.width = 0;
    draw_menu_text(game_text(pages[page].title), 0x7F7F7F, 28, 18, 100, 0);
    for (uint32 i = 0; i < pages[page].count; ++i)
    {
        MENU_ITEM *item = &pages[page].items[i];
        if (!menu_item_visible(item->kind))
            continue;
        uint32 color = navigation.selection == i ? 0x7F7F7F : 0x4F4F4F;
        const char *text = item->action == 41 ? "SAVE GAME" : item->action == 33 || item->action == 40 ? "LOAD GAME" : text_line(game_text(pages[page].labels), i);
        row += item->kind == 265 ? 18 : 12;
        uint32 width = draw_menu_text(text, color, 30, row, 100, 0);
        if ((sint32)navigation.width < (sint32)width)
            navigation.width = width;
    }
    const char *notice = save_notice(page);
    if (notice)
        draw_menu_text(notice, 0x7F7F7F, 30, row + 24, 100, 0);
    queue_blended_tile(199, 0x3F3F3F, 2, -140, -120, 50, 240);
    XASSERT(map_objects.number >= 1 && map_objects.number <= 4);
    if (map_objects.number < 1 || map_objects.number > 4)
        abort();
    queue_blended_tile(200, tint[map_objects.number - 1], 2, -160, -120, 320, 240);
}

static void update_menu_items(void)
{
    FUNCTION_MARKER(0x8006FB78, "1.EXE");
    MENU_PAGE *page = &pages[navigation.page];
    if (page->draw)
        page->draw();
    for (uint32 i = page->count; i;)
    {
        MENU_ITEM *item = menu_item(--i);
        if (menu_item_visible(item->kind) && item->draw)
            item->draw(i);
        if (i == navigation.selection)
        {
            item = menu_item(i);
            if (item->adjust)
                item->adjust(i);
        }
    }
}

static void activate_menu_item(void)
{
    FUNCTION_MARKER(0x8006FCB4, "1.EXE");
    MENU_ITEM *entry = menu_item(navigation.selection);
    uint32 type = entry->action, old, buttons;
    sint32 setting = (sint16)entry->val;
    switch (type)
    {
        case 33:
        case 40:
            if (load_game() == 1)
            {
                menu_result.mode = 6;
                close_menu();
            }
            return;
        case 41:
            save_game();
            return;
        case 1:
            enter_submenu();
            return;
        case 2:
            menu_back();
            return;
        case 3:
            close_menu();
            break;
        case 4:
            close_menu();
            history_requested = 1;
            break;
        case 5:
            close_menu();
            menu_result.retry = 1;
            break;
        case 6:
            close_menu();
            menu_result.quit = 1;
            break;
        case 7:
            player_state.cols = 1 - setting;
            entry->val ^= 1;
            break;
        case 8:
            show_diagnostics = 1 - setting;
            entry->val ^= 1;
            break;
        case 9:
            player_invulnerable = 1 - setting;
            entry->val ^= 1;
            break;
        case 10:
            grant_all_weapons();
            break;
        case 11:
            set_nitro(5);
            break;
        case 12:
            player_credits = 99999;
            break;
        case 13:
            time_trial.unlock_first = 1;
            time_trial.unlock_second = 1;
            menu_unlocked[7] = 1;
            menu_unlocked[8] = 1;
            break;
        case 14:
            if (mission_seconds)
                mission_time_override = 60;
            if (pickups.seconds)
                pickups.extra = 60;
            break;
        case 15:
            menu_result.director_camera = 1 - setting;
            entry->val ^= 1;
            camera_control.follow.enclosure = 0;
            camera_control.state = 0;
            break;
        case 16:
            player_state.unlimited_fuel = 1 - setting;
            entry->val ^= 1;
            break;
        case 17:
            pedestrian_effects = 1 - setting;
            entry->val ^= 1;
            break;
        case 18:
            menu_result.select_mission = 1;
            sound_play(50, 2048, 192, NULL);
            campaign_mission = ((sint16)entry->val);
            close_menu();
            return;
        case 19:
            sound_play(2, 2048, 255, NULL);
            return;
        case 20:
            hold_music = 1;
            if (navigation.root == 1 || navigation.root == 5)
            {
                old = (uint16)sound_mix.effects;
                sound_mix.effects = (sint16)((sint32)sound_mix.speech >> 2);
                sound_play(((sint16)(navigation.sample + 64)), 2048, 255, NULL);
                sound_mix.effects = (sint16)old;
                navigation.sample = (uint16)(1 - navigation.sample);
                return;
            }
            xa_interrupt_music();
            xa_play_speech(496);
            break;
        case 21:
            hold_music = 1;
            if (navigation.root == 1 || navigation.root == 5)
                xa_continue();
            break;
        case 22:
            sound_mix.music = 16384;
            sound_items[0].val = 32;
            sound_items[1].val = 16;
            sound_items[2].val = 48;
            sound_set_cd_volume(16384);
            sound_mix.effects = 4096;
            sound_set_effects_volume(4096);
            sound_mix.speech = 24576;
            break;
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        {
            uint32 modes[5] = {5, 3, 2, 1, 4};
            close_menu();
            menu_result.mode = modes[type - 23];
            break;
        }
        case 28:
            change_player_model(((sint16)vehicle_choices[setting]));
            menu_back();
            return;
        case 29:
            menu_result.continue_game = 1;
            close_menu();
            return;
        case 34:
            menu_result.unlimited_lives = 1 - setting;
            entry->val ^= 1;
            break;
        case 35:
            close_menu();
            menu_result.finish = 1;
            break;
        case 37:
            radio.subtitles = 1 - setting;
            entry->val ^= 1;
            break;
        case 38:
            pad_state.layout[0] = 0;
            pad_state.layout[1] = 0;
            break;
        case 39:
            buttons = pad_buttons();
            calibration_items[0].val = (sint16)buttons == 2 ? 18 : 20;
            if ((sint16)buttons == 2)
                twist_reset_calibration();
            else
                stick_reset_calibration();
            break;
        default:
            return;
    }
    sound_play(39, 2048, 255, NULL);
}

static void enter_submenu(void)
{
    FUNCTION_MARKER(0x800702D4, "1.EXE");
    push_menu_val(navigation.page);
    push_menu_val(navigation.selection);
    navigation.page = menu_item(navigation.selection)->val;
    navigation.selection = 0;
    navigation.active = 1;
    sound_play(30, 2048, 255, NULL);
}

static void menu_back(void)
{
    FUNCTION_MARKER(0x800703B4, "1.EXE");
    if (!navigation.depth)
        return;
    navigation.selection = pop_menu_val();
    navigation.page = pop_menu_val();
    navigation.active = 1;
    sound_play(30, 2048, 255, NULL);
}

static void close_menu(void)
{
    FUNCTION_MARKER(0x8007040C, "1.EXE");
    navigation.depth = 0;
    game_paused = 0;
    navigation.active = 0;
}

static void reset_menu(void)
{
    FUNCTION_MARKER(0x80070428, "1.EXE");
    uint32 saved = navigation.root;
    navigation.selection = 0;
    navigation.depth = 0;
    navigation.active = 1;
    navigation.page = saved;
}

void open_pause_menu(void)
{
    FUNCTION_MARKER(0x8007044C, "1.EXE");
    navigation.root = 1;
    reset_menu();
    sync_equipment();
    sync_volume();
}

void open_trial_pause_menu(void)
{
    FUNCTION_MARKER(0x80070484, "1.EXE");
    navigation.root = 5;
    reset_menu();
    sync_volume();
}

void open_main_menu(void)
{
    FUNCTION_MARKER(0x800704B4, "1.EXE");
    navigation.root = 0;
    reset_menu();
    game_paused = 0;
    sync_volume();
}

void open_progress_menu(void)
{
    FUNCTION_MARKER(0x800704E8, "1.EXE");
    navigation.root = 17;
    reset_menu();
    prepare_progress_code();
}

void open_trial_result_menu(void)
{
    FUNCTION_MARKER(0x80070518, "1.EXE");
    navigation.root = 27;
    reset_menu();
}

void open_result_menu(void)
{
    FUNCTION_MARKER(0x80070540, "1.EXE");
    navigation.root = 26;
    reset_menu();
}

void update_menu(void)
{
    FUNCTION_MARKER(0x80070568, "1.EXE");
    uint32 buttons = read_menu_buttons(), result;
    sync_menu_pad();
    draw_menu_labels(navigation.page);
    update_menu_items();
    draw_menu_help(navigation.page);
    result = menu_accepts_input(navigation.root);
    if (result != 0)
    {
        pad_buttons();
        menu_check_sequences();
        move_menu_selection(buttons);
        if ((buttons & 16) != 0)
            menu_back();
        result = buttons & 64;
        if ((buttons & 2048) != 0 && menu_accepts_input(navigation.root) == 0)
            close_menu();
        if (result != 0)
            activate_menu_item();
    }
}

static void sync_menu_pad(void)
{
    FUNCTION_MARKER(0x80070634, "1.EXE");
    sint32 cur = (sint16)pad_kind();
    sint32 state = cur == navigation.prev_pad ? cur : -1;
    navigation.prev_pad = cur;
    if (state == 0)
        options_items[1].val = 8;
    else if (state == 2 || state == 3)
    {
        options_items[1].val = 10;
        pages[11].title = pages[31].title = state == 2 ? 14 : 48;
    }
    else
    {
        return_to_menu(2);
        calibrate_items[0].val = 0;
    }
}

static void return_to_menu(uint32 page)
{
    FUNCTION_MARKER(0x80070700, "1.EXE");
    for (uint32 i = 0; i < navigation.depth; i += 2)
    {
        if (navigation.stack[i] == page)
        {
            if (navigation.page != 7)
            {
                navigation.depth = i + 2;
                navigation.selection = pop_menu_val();
                navigation.page = pop_menu_val();
            }
            return;
        }
    }
}

static uint32 menu_accepts_input(uint32 root)
{
    FUNCTION_MARKER(0x80070788, "1.EXE");
    if (root == 17 || root == 0 || (sint32)root >= 26 && (sint32)root < 28)
        return 1;
    return navigation.active;
}

static void move_menu_selection(uint32 buttons)
{
    FUNCTION_MARKER(0x800707D4, "1.EXE");
    uint32 original = navigation.selection;
    uint32 forward = (buttons & 0x4000) != 0;
    uint32 backward = (buttons & 0x1000) != 0;
    for (;;)
    {
        navigation.selection += forward - backward;
        if (navigation.selection >= pages[navigation.page].count)
        {
            navigation.selection = original;
            return;
        }
        if (menu_item_visible(menu_item(navigation.selection)->kind))
            break;
        if (forward == backward)
        {
            navigation.selection = visible_selection(original);
            return;
        }
    }
    if (original != navigation.selection)
        sound_play(29, 2048, 255, NULL);
}

static uint32 visible_selection(uint32 selection)
{
    FUNCTION_MARKER(0x80070938, "1.EXE");
    uint32 prev = 255;
    for (uint32 i = 0; i < pages[navigation.page].count; ++i)
    {
        if (menu_item_visible(menu_item(i)->kind))
        {
            if (i >= selection)
                return prev != 255 ? prev : i;
            prev = i;
        }
    }
    return prev != 255 ? prev : 0;
}

static void draw_menu_buttons(const uint8 *list)
{
    FUNCTION_MARKER(0x80071B4C, "1.EXE");
    uint32 colors[4] = {0}, x = 0, val;
    const char *text;
    sint32 kind = (sint16)pad_kind();
    while ((val = *list++) != 255u)
    {
        if (kind == -1)
            draw_menu_text(game_text(133), 128, x + 18, 205, 100, 0);
        else
        {
            if (val >= 4)
            {
                text = pad_label(kind == 2, val);
                draw_menu_text(text, 0x7f7f7f, x + 78, 200, 101, 1);
                text = text_line(game_text(55), val);
                x += draw_menu_text(text, 0x4f4f4f, x + 78, 212, 100, 0) + 14;
            }
            else
                colors[val] = 0x9f9f9f;
            pad_apply_layout();
        }
    }
    if (kind != -1)
    {
        if (colors[0])
            draw_centered_text(colors[0], "\x81", -115, 77);
        if (colors[1])
            draw_centered_text(colors[1], "\x82", -115, 93);
        if (colors[2])
            draw_centered_text(colors[2], "\x83", -123, 86);
        if (colors[3])
            draw_centered_text(colors[3], "\x84", -107, 86);
        draw_centered_text(0x9f9f9f, "_", -115, 73);
    }
    queue_blended_tile(199, 0x3f3f3f, 2, -160, 78, 320, 28);
}

static void draw_menu_help(uint32 page)
{
    FUNCTION_MARKER(0x80071DC8, "1.EXE");
    static const uint8 pause_hints[32] = {0, 1, 0, 1, 0, 1, 0, 2, 2, 2, 0, 2, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 4};
    static const uint8 main_hints[32] = {1, 0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 2, 0, 0, 2, 0, 0, 1, 0, 0, 2, 2, 2, 0, 0, 0, 1, 1, 2, 0, 0, 3};
    static const uint8 hints[7][8] = {
        {0, 1, 5, 6, 255},
        {0, 1, 5, 255},
        {0, 1, 2, 3, 5, 6, 255},
        {0, 1, 5, 6, 7, 255},
        {0, 1, 5, 7, 255},
        {0, 1, 2, 3, 5, 6, 7, 255},
        {2, 3, 5, 6, 7, 255},
    };
    if (navigation.root == 1 || navigation.root == 5)
    {
        if (pause_hints[page] != 4)
            draw_menu_buttons(hints[3 + pause_hints[page]]);
    }
    else if (main_hints[page] != 3)
        draw_menu_buttons(hints[main_hints[page]]);
}

static uint32 adjust_slider(uint32 step, uint32 count, uint32 item)
{
    uint32 val, buttons, result;
    FUNCTION_MARKER(0x80072CAC, "1.EXE");
    val = ((sint16)menu_item(item)->val);
    buttons = pad_buttons();
    if ((sint16)buttons < 0)
        val -= step;
    if (buttons & 0x2000)
        val += step;
    result = clamp_menu_val(val, count);
    menu_item(item)->val = (uint16)result;
    return result;
}

static uint32 limit_menu_val(uint32 val, uint32 minimum, uint32 maximum)
{
    FUNCTION_MARKER(0x80071988, "1.EXE");
    if ((sint32)val < (sint32)minimum)
        return minimum;
    if ((sint32)maximum < (sint32)val)
        return maximum;
    return val;
}

static void apply_equipment(uint32 item, uint32 level)
{
    uint32 coarse, fine, engine_limit;
    FUNCTION_MARKER(0x80051124, "1.EXE");
    if (item == 1)
    {
        if (level < 3)
            equip_tires(((sint16)level));
    }
    else if (item == 2)
    {
        coarse = player_armor >> 8;
        fine = (uint8)player_armor;
        if ((sint32)level < 9 || (sint32)level >= 0)
        {
            coarse = level;
            fine = 255;
        }
        if ((sint16)coarse >= 9)
            coarse = 8;
        if ((sint32)fine >= 256)
            fine = 255;
        player_armor = (uint16)(coarse << 8 & 0xFF00 | fine);
        equip_armor(((sint16)player_armor));
    }
    else if (!item && level < 3)
    {
        equip_engine(((sint16)level));
        engine_limit = 18204 * ((sint16)engine_speed());
        player_state.speed_limit = engine_limit;
        player_state.base_speed = engine_limit;
    }
}

static uint32 draw_version_text(uint32 y)
{
    FUNCTION_MARKER(0x80042560, "1.EXE");
    return draw_centered_text(0x808080, "Version Beta 07", 0, ((sint16)y));
}

static void draw_toggle(uint32 item)
{
    uint32 row, val;
    const char *text;
    FUNCTION_MARKER(0x8006F898, "1.EXE");
    row = menu_row(item);
    val = ((sint16)menu_item(item)->val);
    text = text_line(game_text(26), val != 0);
    draw_menu_text(text, (navigation.selection == item ? 0x7F7F7F : 0x4F4F4F), navigation.width + 46, 12 * (row + 1) + 30, 100, 0);
}

static void draw_mission_number(uint32 item)
{
    uint32 row, x;
    sint32 mission;
    FUNCTION_MARKER(0x80072E40, "1.EXE");
    row = menu_row(item);
    char text[3] = {0};
    mission = (sint16)menu_item(item)->val;
    x = navigation.width;
    text[0] = (char)(mission / 10 + 48);
    text[1] = (char)(mission % 10 + 48);
    row = 12 * (row + 1);
    draw_menu_text(text, (navigation.selection == item ? 0x7F7F7F : 0x4F4F4F), x + 46, row + 30, 100, 1);
    draw_menu_frame(x + 42, row + 28, 28, 15, 100);
}

static void adjust_mission_number(uint32 item)
{
    FUNCTION_MARKER(0x80072F6C, "1.EXE");
    uint32 old_val = ((sint16)menu_item(item)->val);
    uint32 buttons = (sint32)(sint16)pad_pressed((uint32)(sint16)PADLleft);
    uint32 mission;
    buttons |= (uint32)(sint32)(sint16)pad_pressed(PADLright);
    mission = old_val;
    if (buttons & 0x8000)
        --mission;
    if (buttons & 0x2000)
        ++mission;
    mission = limit_menu_val(mission, 1, 25);
    if (mission != old_val)
        sound_play(36, 2048, 192, NULL);
    menu_item(item)->val = (uint16)mission;
}

static void pause_menu_music(void)
{
    FUNCTION_MARKER(0x80070FF8, "1.EXE");
    if ((navigation.root == 1 || navigation.root == 5) && !navigation.music_paused)
    {
        xa_pause();
        navigation.music_paused = 1;
    }
}

static void draw_slider(uint32 idx)
{
    FUNCTION_MARKER(0x80070B88, "1.EXE");
    uint32 x = navigation.width + 46;
    uint32 y = 12 * (idx + 1);
    uint32 width = ((sint16)menu_item(idx)->val);
    draw_menu_frame(x, y + 32, 64, 8, 100);
    draw_menu_gradient(199, 65280, 255, x, y + 33, width + 3, 7);
}

static void adjust_stream_volume(uint32 item)
{
    FUNCTION_MARKER(0x8007104C, "1.EXE");
    uint32 kind = menu_item(item)->kind;
    uint32 buttons;
    adjust_volume(item);
    buttons = ((sint16)pad_buttons());
    if (!(buttons & 0x5810))
        return;
    if (navigation.root == 1 || navigation.root == 5)
    {
        if (kind == 128)
            xa_interrupt_music();
        else if (buttons & 0x810)
            sound_mix.music_active = 1;
        xa_pause();
    }
    else if (kind != 128)
    {
        sound_mix.music_active = 1;
        xa_resume_music();
    }
}

static void adjust_volume(uint32 item)
{
    FUNCTION_MARKER(0x80071148, "1.EXE");
    uint32 buttons = pad_buttons();
    sint32 volume = (sint16)menu_item(item)->val;
    uint32 kind;
    if (buttons & 0x8000)
        volume -= 2;
    if (buttons & 0x2000)
        volume += 2;
    volume = clamp_menu_val(volume, 64);
    menu_item(item)->val = (uint16)volume;
    kind = menu_item(item)->kind;
    if (kind == 128)
    {
        sound_mix.music = (uint32)volume << 9;
        sound_set_cd_volume(((sint16)((uint32)volume << 9)));
    }
    else if (kind == 129)
    {
        sound_mix.effects = (sint16)((uint32)volume << 8);
        sound_set_effects_volume(((sint16)((uint32)volume << 8)));
    }
    else
    {
        sound_mix.speech = (uint32)volume << 9;
        if (!(uint16)sound_mix.music_active)
            sound_set_cd_volume(((sint16)((uint32)volume << 9)));
    }
}

static void draw_pad_bindings(void)
{
    FUNCTION_MARKER(0x800723C4, "1.EXE");
    uint32 count = 7, alternate = 0, i, max = 0, width, height;
    const uint8 *options;
    if ((sint16)pad_kind() == 2)
    {
        count = 6;
        alternate = 1;
    }
    for (i = 0; i < count; ++i)
    {
        const char *text = text_line(game_text(157), i);
        width = draw_menu_text(text, 0x4F4F4F, 143, 12 * (i + 1) + 75, 100, 0);
        if ((sint32)max < (sint32)width)
            max = width;
    }
    width = max + 52;
    height = 12 * (count + 1) + 12;
    options = pad_layout_choices(alternate);
    for (i = 0; i < count; ++i)
    {
        uint32 choice = options[i];
        draw_menu_text(pad_label(alternate, choice), 0x7F7F7F, width + 104, 12 * (i + 1) + 75, 99, 0);
        pad_state.action_masks[i] = pad_choice_mask(choice);
    }
    draw_menu_frame(130, 75, width, height, 101);
}

static void choose_pad_layout(uint32 row)
{
    FUNCTION_MARKER(0x800725D0, "1.EXE");
    const char scratch[] = "1234";
    char selection[2] = {0};
    uint32 x, y, kind, keys, left_pressed;
    sint32 idx;
    y = 12 * (menu_row(row) + 1);
    x = navigation.width + 46;
    draw_menu_frame(x - 7, y + 28, 60, 15, 101);
    y += 30;
    draw_menu_text(scratch, 0x4F4F4F, x, y, 98, 1);
    kind = (sint16)pad_kind() == 2;
    keys = (sint32)(sint16)pad_pressed((uint32)(sint16)PADLleft);
    keys |= (uint32)(sint32)(sint16)pad_pressed(PADLright);
    idx = pad_state.layout[kind];
    selection[0] = scratch[idx];
    draw_menu_text(selection, 0x7F7F7F, x + 15 * (uint32)idx, y, 98, 1);
    left_pressed = keys & 0x8000;
    if (navigation.selection == row)
    {
        if (left_pressed)
            --idx;
        if (keys & 8192)
            ++idx;
        idx = clamp_menu_val(idx, 3);
        if (idx != pad_state.layout[kind])
            sound_play(29, 2048, 255, NULL);
        pad_state.layout[kind] = (uint8)idx;
    }
}

static void adjust_deadzone(uint32 item)
{
    uint32 pad;
    sint32 deadzone;
    FUNCTION_MARKER(0x80072D9C, "1.EXE");
    pad = ((sint16)pad_kind());
    deadzone = adjust_slider(2, 64, item);
    if (pad == 2)
    {
        deadzone /= 3;
        if (deadzone < 3)
            deadzone = 3;
    }
    else
    {
        deadzone /= 2;
        if (deadzone < 11)
            deadzone = 10;
    }
    pad_set_deadzone(pad, deadzone);
}

static void draw_vehicle_choice(uint32 item)
{
    uint32 idx, model;
    FUNCTION_MARKER(0x8007135C, "1.EXE");
    idx = ((sint16)menu_item(item)->val);
    idx = vehicle_choices[idx];
    model = scene_model_id(idx);
    previews.menu_yaw = (uint16)(previews.menu_yaw + 20 * frame_ticks);
    MODEL_PREVIEW preview = {
        {0,   0,                 1000},
        {200, previews.menu_yaw, 0   }
    };
    draw_model_preview(&preview, (uint16)model, game_disp.ordering, 101, 40, 40);
}

static void choose_vehicle(uint32 item)
{
    uint32 old_val, vehicle_idx, buttons, sel_vehicle;
    FUNCTION_MARKER(0x80071274, "1.EXE");
    old_val = ((sint16)menu_item(item)->val);
    vehicle_idx = old_val;
    buttons = read_menu_buttons();
    draw_vehicle_choice(item);
    if (buttons & 0x8000)
        ++vehicle_idx;
    if (buttons & 0x2000)
        --vehicle_idx;
    sel_vehicle = clamp_menu_val(vehicle_idx, 14);
    menu_item(item)->val = (uint16)sel_vehicle;
    if (sel_vehicle != old_val)
        sound_play(36, 2048, 192, NULL);
}

static void enter_progress_code(uint32 item)
{
    FUNCTION_MARKER(0x800714A4, "1.EXE");
    uint32 menu = navigation.page, buttons, state, timer;
    buttons = pad_pressed(PADRdown);
    buttons |= pad_pressed(PADRup);
    if (buttons & 16)
    {
        menu_item(item)->val = 0;
        menu_back();
        return;
    }
    state = menu_item(item)->val & 255;
    timer = menu_item(item)->val >> 8;
    draw_menu_frame(95, 70, 186, 50, 101);
    switch (state)
    {
        case 0u:
            if (menu_result.mode != 6)
            {
                timer = 0;
                state = 1;
            }
            break;
        case 1u:
            edit_progress_code();
            if (buttons & 64)
            {
                timer = 0;
                state = restore_progress_code() ? 3 : 2;
            }
            break;
        case 2u:
        case 3u:
            draw_menu_text(text_line(game_text(131), state == 3), 0x7F7F7F, 125, 100, 100, 0);
            timer += frame_ticks;
            if ((sint32)timer >= 64)
                state = state == 2 ? 4 : 5;
            break;
        case 4u:
            menu_result.mode = 6;
            menu_item(item)->val = 0;
            close_menu();
            return;
        case 5u:
            menu_item(item)->val = 0;
            menu_back();
            return;
        default:
            break;
    }
    draw_menu_text(progress_code, 5197647, 125, 87, 100, 1);
    if (menu == navigation.page)
        menu_item(item)->val = (uint16)(timer << 8 | state);
}

static void draw_progress_code(void)
{
    uint32 idx;
    const char *text;
    FUNCTION_MARKER(0x800719B0, "1.EXE");
    draw_menu_frame(95, 70, 186, 50, 101);
    text = text_line(game_text(131), 2);
    draw_menu_text(text, 0x4F4F4F, 125, 74, 100, 0);
    draw_menu_text(progress_code, 0x4F4F4F, 125, 87, 100, 1);
    idx = campaign_mission == 17 ? 156 : 155;
    if (campaign_mission == 10 || campaign_mission == 17)
        draw_menu_text(game_text(idx), 0x8000, 30, 160, 100, 0);
}

static void draw_equipment(uint32 item)
{
    uint32 level, row, x, sel;
    const char *text;
    FUNCTION_MARKER(0x8007306C, "1.EXE");
    level = ((sint16)menu_item(item)->val);
    row = menu_row(item);
    x = navigation.width + 46;
    XASSERT(item < 3 && level <= equipment_limits[item]);
    if (item >= 3 || level > equipment_limits[item])
        abort();
    sel = navigation.selection;
    text = game_text(equipment_labels[item][level]);
    draw_menu_text(text, sel == item ? 0x7F7F7F : 0x4F4F4F, x, 12 * (row + 1) + 30, 100, 0);
}

static void choose_equipment(uint32 item)
{
    uint32 old_val, level, buttons;
    FUNCTION_MARKER(0x8007313C, "1.EXE");
    old_val = ((sint16)menu_item(item)->val);
    buttons = (sint32)(sint16)pad_pressed((uint32)(sint16)PADLleft);
    buttons |= (uint32)(sint32)(sint16)pad_pressed(PADLright);
    level = old_val;
    if (buttons & 0x8000)
        --level;
    if (buttons & 0x2000)
        ++level;
    level = clamp_menu_val(level, equipment_limits[item]);
    if (level != old_val)
        sound_play(36, 2048, 192, NULL);
    menu_item(item)->val = (uint16)level;
    apply_equipment(item, ((sint16)menu_item(item)->val));
}

static void draw_version(void)
{
    FUNCTION_MARKER(0x8006F670, "1.EXE");
    draw_version_text(68);
}

static void calibrate_pad(uint32 item)
{
    uint32 menu, packed, phase, elapsed, pad = 0, show_hint = 0;
    uint32 mode;
    const char *text;
    static const uint32 colors[] = {0x808080, 0x808080, 0x808080, 0x808080, 0x8000, 0x80};
    sint32 message = -1;
    FUNCTION_MARKER(0x8007288C, "1.EXE");
    menu = navigation.page;
    packed = ((sint16)menu_item(item)->val);
    elapsed = (packed & 0xFF00) >> 8;
    phase = packed & 255;
    mode = navigation.root;
    if ((mode == 1 || mode == 5) && (uint16)pad_pressed(PADstart))
    {
        menu_item(item)->val = 0;
        close_menu();
        stick_reset_calibration();
        twist_reset_calibration();
        return;
    }
    if ((uint16)pad_pressed(PADRup))
    {
        menu_item(item)->val = 0;
        stick_reset_calibration();
        twist_reset_calibration();
        return;
    }
    if ((sint16)pad_kind() == 2)
        pad = 2;
    pad_steering();
    queue_blended_tile(199, 0xFFFFFF, 2, -160, -28, 320, 42);
    switch (phase)
    {
        case 0:
            phase = 1;
            calibration_begin();
            break;
        case 1:
            message = pad;
            show_hint = 1;
            if ((uint16)pad_pressed(PADRdown))
            {
                phase = 2;
                if (pad)
                    twist_capture_center();
                else
                    stick_capture_center();
            }
            break;
        case 2:
            message = (sint32)pad + 1;
            show_hint = 1;
            elapsed = 0;
            if (pad)
                twist_track_range();
            else
                stick_track_range();
            if ((uint16)pad_pressed(PADRdown))
            {
                phase = 4;
                if (pad ? twist_finish_calibration() : stick_finish_calibration())
                    phase = 3;
            }
            break;
        case 3:
        case 4:
            message = phase == 3 ? 5 : 4;
            if ((sint32)elapsed >= 96)
            {
                menu_item(item)->val = 0;
                menu_back();
                return;
            }
            elapsed += frame_ticks;
            break;
    }
    if (message != -1)
    {
        text = text_line(game_text(38), message);
        draw_menu_text(text, colors[message], 30, show_hint ? 100 : 107, 100, 0);
        if (show_hint)
        {
            text = text_line(game_text(38), 6);
            uint32 hint_width = draw_menu_text(text, 0x7F7F7F, 30, 114, 100, 0);
            const char *button = pad ? "{" : "^";
            draw_menu_text(button, 0x7F7F7F, hint_width + 44, 114, 100, 0);
        }
    }
    if (menu != navigation.page)
        return;
    packed = packed & 0xFFFF00FF | elapsed << 8;
    packed = packed & 0xFFFFFF00 | phase;
    menu_item(item)->val = (uint16)packed;
}

void menu_reset_settings(void)
{
    navigation = (MENU_NAVIGATION){.active = 1};
    menu_result = (MENU_RESULT){0};
    options_items[1].val = 8;
    calibration_items[0].val = 18;
    cheats_items[0].val = 10;
    for (uint32 i = 5; i <= 9; ++i)
    {
        cheats_items[i].val = 0;
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        sound_items[i].val = 32;
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        equipment_items[i].val = 0;
    }
    extras_items[1].val = extras_items[2].val = 0;
    extras_items[3].val = 1;
    buttons_items[0].val = analog_items[0].val = 0;
    vehicles_items[0].val = code_items[0].val = calibrate_items[0].val = 0;
}
