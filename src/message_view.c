#include <stdlib.h>
#include <string.h>

#include "hud.h"
#include "hd.h"
#include "message_view.h"
#include "radio.h"
#include "xa_playback.h"
#include "controller.h"
#include "player_state.h"
#include "time_trial.h"
#include "game_text.h"
#include "game_data.h"
#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "map_window.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static uint32 setup_message_view(MESSAGE_ENTRY *entry);
static sint32 play_message_voice(MESSAGE_ENTRY *object);
static uint32 draw_message(MESSAGE_ENTRY *object);

uint32 menu_buttons, show_diagnostics, overlay_actor_mode, browsing_history, message_input_delay;
uint16 history_requested, message_active;

static struct
{
    uint32 voice_stage, action, advance, keys, camera_settled, fade;
    uint32 selection, response, scrolling, scroll, down, up, pending, scroll_mode, phase, height;
    uint16 camera_ready, exit_mode;
} panel;

static uint32 message_fade_state(void)
{
    FUNCTION_MARKER(0x800330D4, "1.EXE");
    return panel.fade;
}

uint32 select_first_message(void)
{
    FUNCTION_MARKER(0x800333C4, "1.EXE");
    reset_message_panel();
    messages.sel = messages.head;
    return hide_caption();
}

uint32 begin_priority_message(void)
{
    FUNCTION_MARKER(0x80033478, "1.EXE");
    player_state.buttons = 4;
    panel.camera_ready = 0;
    panel.exit_mode = 0;
    caption.complete = 0;
    caption.limit = 0;
    message_active = 1;
    return 1;
}

void end_priority_message(void)
{
    FUNCTION_MARKER(0x800334A8, "1.EXE");
    menu_buttons = 0;
    message_active = 0;
    game_paused = 0;
}

static sint32 check_message_input(void)
{
    uint32 state;
    FUNCTION_MARKER(0x80034264, "1.EXE");
    if ((sint32)message_input_delay > 0)
    {
        message_input_delay -= 1;
        return 0;
    }
    if (browsing_history)
    {
        state = panel.action;
        menu_buttons = 0;
        if (state == 1)
            menu_buttons = 0x2000;
        select_message(menu_buttons);
        if (panel.action == 1)
            return -1;
    }
    state = panel.action;
    if (!radio.inset && !browsing_history && panel.keys & 0x900 || state == 2 || state == 3)
    {
        panel.exit_mode = 2;
        return -1;
    }
    return !browsing_history && state == 1 ? -1 : 0;
}

static uint32 close_message(void)
{
    FUNCTION_MARKER(0x80034C88, "1.EXE");
    return hide_caption();
}

sint32 show_briefing(void)
{
    FUNCTION_MARKER(0x800352C4, "1.EXE");
    uint32 i;
    static const uint32 buttons[7] = {(uint32)(sint16)PADLleft, PADLright, PADLup, PADLdown, PADRdown, PADstart, PADselect};
    if (!browsing_history)
        radio_track = 0;
    reset_message_panel();
    if (panel.exit_mode == 2)
        return -1;
    setup_message_view(messages.sel);
    panel.action = 0;
    panel.voice_stage = 0;
    panel.exit_mode = 0;
    pad_set_prev(0xFFFF);
    panel.advance = 0;
    panel.fade = 0;
    reset_frame_clock();
    for (;;)
    {
        ACTOR *player;
        menu_buttons = 0;
        update_frame_ticks();
        panel.camera_settled = 1;
        play_message_voice(messages.sel);
        resolve_actor_contacts();
        update_scene_actors(0);
        if (scene_actors.mission_target)
        {
            player = mission_actor(messages.sel->subjects->actor_id);
            select_camera_target(scene_actors.mission_target);
            if (player->kind && (player->kind >= 9 || player->kind < 7))
                update_message_camera();
            else
                update_director_camera();
        }
        update_map_window(&camera_view.pos, 1);
        update_camera_view();
        pos_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprs();
        sound_update_loops();
        panel.keys = 0;
        for (i = 0; i < 7; ++i)
        {
            panel.keys += ((sint16)pad_pressed(buttons[i]));
        }
        draw_message(messages.sel);
        present_frame(1);
        clear_actor_draws();
        advance_model_anim();
        if (!panel.fade)
        {
            if (check_message_input() == -1)
                panel.advance = 1;
            if (panel.advance == 1 && !messages.sel->next || panel.exit_mode == 2)
                panel.fade = 1;
            if (panel.advance == 1 && messages.sel->next && !panel.fade && !game_disp.active)
            {
                panel.advance = 0;
                break;
            }
        }
        if (panel.fade == 1)
        {
            start_scr_fade(0, 12, 0);
            panel.fade = 2;
        }
        if (panel.fade == 2 && scr_fade.complete && !game_disp.active)
            break;
    }
    close_message();
    return 0;
}

uint32 begin_briefing(void)
{
    FUNCTION_MARKER(0x800356D8, "1.EXE");
    player_state.buttons = 4;
    panel.camera_ready = 0;
    panel.exit_mode = 0;
    caption.complete = 0;
    caption.limit = 0;
    message_active = 1;
    return 1;
}

void end_briefing(void)
{
    FUNCTION_MARKER(0x8003570C, "1.EXE");
    menu_buttons = 0;
    message_active = 0;
    game_paused = 0;
}

static void draw_message_map(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80033EF8, "1.EXE");
    static const uint8 label_x[] = {17, 2, 31, 17}, label_y[] = {0, 14, 14, 28}, order[] = {0, 3, 1, 2};
    static const uint8 page[] = {5, 5, 5, 6}, u[] = {64, 128, 191, 0};
    static const uint8 tile_x[] = {0, 64, 0, 64}, tile_y[] = {0, 0, 64, 64};
    SCREEN_SPRITE spr;
    reset_proj();
    for (uint32 i = 0; i < 4; ++i)
    {
        const GLYPH *font = &game_font[(uint8)game_text(143)[order[i]]];
        init_spr(&spr, 1409286208, font->width, font->height, 13, font->u, font->v, glyph_clut_x[font->bank], 481);
        tint_spr(&spr, 32896);
        pos_spr(&spr, x + label_x[i], y + label_y[i], 0);
        queue_spr(&spr, 180);
    }
    init_spr(&spr, 1409286208, 64, 64, 8, 64, 0, 672, 480);
    pos_spr(&spr, x + 20, y + 19, 0);
    scale_spr(&spr, 64, 32, 1024, 256);
    spr.rot = player_state.heading + 3072;
    tint_spr(&spr, 8421504);
    queue_rotated_spr(&spr, 180);
    for (uint32 i = 0; i < 4; ++i)
    {
        init_spr(&spr, 1409286208, 64, 64, page[i], u[i], 0, 336, 480);
        pos_spr(&spr, x + tile_x[i], y + tile_y[i], 0);
        tint_spr(&spr, 0xFFFFFF);
        queue_spr(&spr, 180);
    }
    queue_blended_tile(180, 1052688, 2, (sint16)x, -120, 129, 240);
    queue_blended_tile(180, 0xFFFFFF, 2, -160, -92, 320, 62);
}

static uint32 draw_pad_warning(void)
{
    FUNCTION_MARKER(0x80044040, "1.EXE");
    return draw_lines(128, game_text(133), -142, 92, 0);
}

static uint32 draw_continue_hint(uint32 y)
{
    FUNCTION_MARKER(0x80044074, "1.EXE");
    char text[32] = "@ ";
    const char *suffix = game_text(146);
    if (strlen(suffix) >= sizeof text - 2)
    {
        abort();
    }
    strcat(text, suffix);
    return draw_centered_text(0x808080, text, 0, (sint16)y);
}

static uint32 draw_message_hints(uint32 message_id, uint32 has_next, uint32 yoffset)
{
    FUNCTION_MARKER(0x800440E0, "1.EXE");
    uint32 start = 2, end = 4;
    if ((sint16)pad_kind() == 2)
    {
        start = 7;
        end = 9;
        if (!has_next)
        {
            start = 11;
            end = 13;
        }
        if (!message_id && !has_next)
        {
            start = 8;
            end = 9;
        }
        if ((sint16)history_requested == 1)
        {
            start = 4;
            end = 7;
            if (!message_id && !has_next)
            {
                start = 13;
                end = 15;
            }
        }
    }
    else
    {
        if (!has_next)
        {
            start = 9;
            end = 11;
        }
        if ((sint16)history_requested == 1)
        {
            start = 0;
            end = 2;
            if (!message_id)
                start = !has_next;
        }
    }

    static const struct
    {
        const char *icon;
        uint8 label, x, y, text_x;
    } hints[] = {
        {"^", 144, 93, 30, 112},
        {"@", 146, 94, 44, 112},
        {"^", 144, 93, 30, 112},
        {"@", 146, 94, 44, 112},
        {"~", 158, 94, 23, 112},
        {"{", 144, 93, 37, 112},
        {"@", 146, 94, 51, 112},
        {"{", 144, 93, 30, 112},
        {"@", 146, 94, 44, 112},
        {"^", 146, 93, 30, 112},
        {"@", 146, 94, 44, 112},
        {"{", 146, 93, 30, 112},
        {"@", 146, 94, 44, 112},
        {"~", 158, 93, 30, 112},
        {"@", 146, 94, 44, 112},
    };

    for (uint32 row = start; row < end; ++row)
    {
        sint16 y = (sint16)(hints[row].y + yoffset);
        draw_lines(8421504, hints[row].icon, hints[row].x, y, 10);
        draw_lines(8421504, game_text(hints[row].label), hints[row].text_x, y, 10);
    }
    return 0;
}

static uint32 draw_scroll_arrow(uint32 glyph, uint32 y)
{
    FUNCTION_MARKER(0x800442AC, "1.EXE");
    return draw_glyph(game_font, 0x54000040, glyph & 255, 0x808080, -148, y + 16, 150);
}

static uint32 draw_panel_glyph(uint32 glyph, uint32 x, uint32 y, uint32 selector)
{
    FUNCTION_MARKER(0x800782D8, "1.EXE");
    const GLYPH *g = &game_font[(uint8)glyph];
    SCREEN_SPRITE spr;
    uint32 color = (sint32)panel.phase >= 1024 && selector == 0 ? 0x808080 : 0x404040;
    init_spr(&spr, 0x54000040, g->width, g->height, glyph_pages[g->bank], g->u, g->v, glyph_clut_x[g->bank], 481);
    tint_spr(&spr, color);
    pos_spr(&spr, x, y + 1, 0);
    queue_spr(&spr, 149);
    init_spr(&spr, 0x64000040, g->width, g->height, glyph_pages[g->bank], g->u, g->v, glyph_clut_x[g->bank], 481);
    tint_spr(&spr, 0x808080);
    pos_spr(&spr, x + 1, y + 2, 0);
    return queue_spr(&spr, 149);
}

static uint32 draw_panel_text(const char *text, uint32 top, uint32 baseline)
{
    FUNCTION_MARKER(0x800784F4, "1.EXE");
    PSX_RECT original, clip;
    uint32 result, idx = 0, glyph, control, width, rect_height;
    uint8 *cursor;
    sint32 x = -144;
    uint32 y = baseline;
    panel.phase = 1024;
    original = cur_draw_clip();
    clip = original;
    clip.y ^= 256;
    cursor = game_disp.cursor;
    queue_draw_area(game_disp.ordering + 145, cursor, &clip);
    game_disp.cursor = cursor + (uint32)sizeof(DR_AREA);
    wrap_text(text, 2, 210);
    do
    {
        glyph = wrapped_text[idx];
        control = 0;
        if (!glyph)
        {
            ++idx;
            control = 1;
        }
        if (glyph == 1)
        {
            x = wrapped_text[idx + 1] - 160;
            idx += 2;
            control = 1;
        }
        if (glyph == 2)
        {
            ++idx;
            control = 1;
            width = 0 - 304u;
            x = ((sint32)(width + (width >> 31)) >> 1) + 16;
        }
        if (glyph == 3)
        {
            x = 144 - wrapped_text[idx + 1];
            idx += 2;
            control = 1;
        }
        if (glyph == 32)
        {
            ++idx;
            control = 1;
            x += game_font[32].width;
        }
        if (glyph == 10)
        {
            y += 13;
            ++idx;
            x = -144;
            control = 1;
        }
        if (!control)
        {
            draw_panel_glyph(glyph, x, y, 0);
            ++idx;
            x += game_font[glyph].width;
        }
    } while (glyph);
    clip.w = 304;
    width = 0 - 304u;
    cursor = game_disp.cursor;
    clip.x = (sint16)(((sint32)(width + (width >> 31)) >> 1) + 160);
    rect_height = (uint16)panel.height;
    clip.y = (sint16)((uint16)(original.y ^ 256) + top + 136);
    clip.h = (sint16)(rect_height - 20);
    result = queue_draw_area(game_disp.ordering + 150, cursor, &clip);
    game_disp.cursor = cursor + (uint32)sizeof(DR_AREA);
    return result;
}

uint32 reset_message_panel(void)
{
    FUNCTION_MARKER(0x80078830, "1.EXE");
    panel.phase = 0x400;
    panel.scroll = 0;
    panel.pending = 0;
    panel.scroll_mode = 2;
    return 2;
}

static uint32 scroll_message(uint32 buttons)
{
    FUNCTION_MARKER(0x80078854, "1.EXE");
    uint32 down_ticks = panel.down;
    if (down_ticks != 0)
        return down_ticks;
    uint32 up_pressed = buttons & 0x1000;
    if (panel.up != 0)
        return up_pressed;
    if (up_pressed && panel.scroll)
        panel.up = 13;
    uint32 down_pressed = buttons & 0x4000;
    if (down_pressed == 0)
        return down_pressed;
    if ((sint32)panel.scroll < (sint32)(13 * text_breaks - 39))
        panel.down = 13;
    return 13;
}

static uint32 draw_message_panel(uint32 id, uint32 has_next, uint32 delay, uint32 selection_status, uint32 keys, const char *text, uint32 y)
{
    uint32 saved, result;
    uint32 draw_y = (sint16)y;
    FUNCTION_MARKER(0x800788D4, "1.EXE");
    panel.height = 73;
    panel.response = 0;
    if ((sint16)pad_kind() == -1)
        draw_pad_warning();
    else if ((sint32)text_breaks >= 4)
    {
        if (panel.scroll)
            draw_scroll_arrow(35, draw_y);
        if ((sint32)panel.scroll < (sint32)(13 * text_breaks - 39))
            draw_scroll_arrow(43, draw_y + 42);
        if (keys & 0x5000 && !panel.scroll_mode)
            panel.scroll_mode = 1;
        if (panel.scroll_mode == 1 && !message_fade_state())
        {
            scroll_message(((sint16)pad_buttons()));
        }
    }
    panel.scrolling = 0;
    if (panel.down)
    {
        panel.down -= 1;
        panel.scrolling = 1;
        panel.scroll += 1;
    }
    if (panel.up)
    {
        panel.up -= 1;
        panel.scrolling = 1;
        panel.scroll -= 1;
    }
    if ((sint32)panel.phase >= 2048)
    {
        if (panel.scroll_mode == 2)
            panel.scroll_mode = 0;
        if (!browsing_history && (id || has_next) && keys & 64 && !panel.scrolling)
        {
            panel.phase = 0;
            panel.pending = 1;
        }
        if ((sint32)delay <= 0)
        {
            if (keys & 2048)
            {
                panel.pending = 1;
                panel.phase = 0;
                panel.response = 2;
            }
            if (keys & 256)
            {
                panel.pending = 1;
                panel.phase = 0;
                panel.response = 2;
            }
            if ((sint16)pad_kind() == 2 && keys & 16)
            {
                panel.response = 3;
                panel.phase = 0;
                panel.pending = 2;
            }
        }
        if (browsing_history == 1 && selection_status != 0xFFFFFFFF && (sint32)delay <= 0 && (id || has_next) && keys & 64 && !panel.scrolling)
        {
            panel.phase = 0;
            panel.pending = 1;
        }
        if (!panel.phase)
            panel.scroll_mode = 2;
    }
    if ((sint32)panel.phase < 2048)
    {
        panel.phase = 2048;
        if (panel.pending)
        {
            panel.selection = panel.pending;
            panel.pending = 0;
            if ((id || has_next) && !panel.scrolling && (sint32)delay <= 0 && !message_fade_state())
                sound_play(30, 2048, 255, NULL);
            panel.phase = 2048;
            panel.height -= (sint32)((game_sine[2048] >> 4) * 13824u) >> 16;
            if ((sint32)delay <= 0 && (sint16)pad_kind() != -1)
                draw_message_hints(id, has_next, draw_y);
            draw_panel_text(text, draw_y, draw_y - (panel.scroll - 16));
            panel.phase = 0;
            return panel.response ? panel.response : panel.selection;
        }
        panel.phase = 2048;
    }
    if ((sint32)delay <= 0 && (sint16)pad_kind() != -1)
        draw_message_hints(id, has_next, draw_y);
    saved = panel.phase;
    panel.phase = 2048;
    draw_panel_text(text, draw_y, draw_y - (panel.scroll - 16));
    result = panel.response;
    panel.phase = saved;
    return result;
}

static uint32 setup_message_view(MESSAGE_ENTRY *entry)
{
    FUNCTION_MARKER(0x80034868, "1.EXE");
    MISSION_MESSAGE *message = entry->id ? mission_message(entry->id) : NULL;
    ACTOR *object, *follower;
    uint32 mode, rejected = 0;
    if (radio.inset == 1)
        select_inset_viewport();
    if (!panel.exit_mode)
    {
        if ((sint32)traffic_kills >= 40 && !radio.inset)
        {
            start_message_camera(2, &mission_actor(0)->draw.pos);
            goto rec;
        }
        if (!message || !message->priority)
        {
            uint32 type;
            follower = mission_actor(entry->subjects->actor_id);
            rejected = !(follower->flags & 8);
            if (!rejected && !(follower->flags & 2))
            {
                type = follower->kind & 15;
                rejected = type != 5 && type != 13;
            }
        }
        if (rejected)
        {
            if (!browsing_history)
            {
                if (radio.inset == 1)
                    start_message_camera((message ? (uint32)message->view : 0) - 1, &mission_actor(0)->draw.pos);
                if (!browsing_history && !radio.inset)
                    start_camera_move(2, &mission_actor(0)->draw.pos);
            }
        }
        else
        {
            if (!browsing_history && radio.inset == 1)
            {
                follower = mission_actor(entry->subjects->actor_id);
                start_message_camera((message ? (uint32)message->view : 0) - 1, &follower->draw.pos);
            }
            if (!browsing_history && !radio.inset)
            {
                follower = mission_actor(entry->subjects->actor_id);
                start_camera_move(2, &follower->draw.pos);
            }
        }
        mode = browsing_history;
        if (mode == 1)
        {
            if (map_objects.number != 4)
            {
                follower = mission_actor(rejected ? 0 : entry->subjects->actor_id);
                start_message_camera(2, &follower->draw.pos);
            }
            if (mode == browsing_history && map_objects.number == 4)
                start_message_camera(2, &mission_actor(0)->draw.pos);
        }
    rec:
        messages.sel = entry;
    }
    if (!panel.camera_ready)
    {
        if (radio.inset == 1)
        {
            camera_control.follow.step = 10000;
            request_camera_mode(message ? (uint32)message->view : 0);
            snap_message_camera();
        }
        else
            set_camera_origin(&scene_actors.camera_target->draw.pos);
        panel.camera_ready = 1;
    }
    if (demo_mode == 2)
    {
        object = mission_actor(entry->subjects->actor_id);
        select_mission_target(object);
        select_camera_target(object);
        reset_follow_camera(object);
        return camera_view.dir.uz;
    }
    return 2;
}

static sint32 play_message_voice(MESSAGE_ENTRY *object)
{
    FUNCTION_MARKER(0x800345B0, "1.EXE");
    sint32 result;
    MISSION_MESSAGE *message;
    if (panel.camera_settled == 1)
    {
        if ((sint32)panel.voice_stage < 2)
        {
            if (demo_mode == 2)
            {
                message = mission_message(object->id);
                if (message->release_id != -1)
                {
                    mission_actor(message->release_id)->blockers = 0;
                    message->release_id = -1;
                }
            }
            if (!browsing_history && sound_mix.speech)
            {
                message = mission_message(object->id);
                if (message->speech <= 0 && ((sint32)traffic_kills < 40 || radio.inset))
                    radio_track = 0;
                else if (panel.voice_stage == 1)
                {
                    radio_track = (sint32)traffic_kills >= 40 && !radio.inset ? 402 : (uint32)message->speech;
                    xa_begin_radio();
                }
            }
            if (!radio.inset)
                prepare_message_text(object);
            panel.voice_stage += 1;
        }
    }
    result = browsing_history;
    if (!result && radio_track)
    {
        result = sound_mix.speech;
        if (result)
            return xa_update_radio(radio_track);
    }
    return result;
}

static uint32 draw_message(MESSAGE_ENTRY *object)
{
    FUNCTION_MARKER(0x8003438C, "1.EXE");
    if (radio.inset == 1)
    {
        const char *text = (browsing_history && messages.sel == messages.head) ? game_text(142) : (const char *)mission_message(object->id)->text;
        panel.action = draw_message_panel(object->id, object->next != NULL, message_input_delay, 0, panel.keys, text, 0 - 104u);
    }
    else if (panel.camera_settled == 1)
    {
        draw_caption(-((sint32)(13 * radio.lines) / 2) - 7);
    }
    if (radio.inset == 1)
    {
        draw_map_markers();
        draw_message_map(0 - 152u, 0 - 22u);
        // the briefing backdrop precedes the inset world in the ordering table
        if (hd_frame_active())
            hd_backdrop(0x202020);
        else
            queue_background(2000, 0x202020);
    }
    if (show_diagnostics & 1)
        draw_diagnostics();
    uint32 show_history_or_inset = browsing_history;
    if (!show_history_or_inset)
    {
        show_history_or_inset = radio.inset;
        if (!show_history_or_inset)
            return draw_continue_hint(83);
    }
    return show_history_or_inset;
}

sint32 show_message(MESSAGE_ENTRY *object)
{
    ACTOR *target;
    uint32 i;
    static const uint32 masks[8] = {(uint32)(sint16)PADLleft, PADLright, PADLup, PADLdown, PADRup, PADRdown, PADstart, PADselect};
    FUNCTION_MARKER(0x80034CA8, "1.EXE");
    if (!browsing_history)
        radio_track = 0;
    reset_message_panel();
    if ((sint16)panel.exit_mode == 2)
        return panel.action == 3 ? -2 : -1;
    setup_message_view(object);
    panel.action = 0;
    panel.voice_stage = 0;
    panel.exit_mode = 0;
    panel.advance = 0;
    panel.fade = 0;
    pad_set_prev(0xFFFF);
    caption.limit = 1;
    reset_frame_clock();
    uint32 disp_delay = 1;
    uint64 elapsed = 0;
    uint64 timeout = game_duration(0, 0, mission_result == 3 ? 3 : 20, 0);
    for (;;)
    {
        menu_buttons = 0;
        update_frame_ticks();
        if (time_trial.active == 1)
        {
            if (radio.inset)
                goto after_initial_disp;
            save_caption();
            draw_trial_result();
            restore_caption();
            panel.exit_mode = 2;
        }
        if (!radio.inset)
        {
            radio.lines = wrap_text((const char *)mission_message(object->id)->text, 1, 287);
        }
    after_initial_disp:
        if ((sint32)traffic_kills >= 40 && !radio.inset)
        {
            radio.lines = wrap_text(game_text(150), 1, 287);
            panel.exit_mode = 2;
        }
        panel.camera_settled = demo_mode == 2 ? 1 : update_message_camera();
        play_message_voice(object);
        if (demo_mode == 2)
        {
            resolve_actor_contacts();
            update_scene_actors(0);
            if (scene_actors.mission_target)
            {
                target = mission_actor(object->subjects->actor_id);
                select_camera_target(scene_actors.mission_target);
                if (target->kind && ((uint32)target->kind >= 9 || (uint32)target->kind < 7))
                    update_message_camera();
                else
                    update_director_camera();
            }
        }
        else
        {
            resolve_actor_contacts();
            if (!overlay_actor_mode)
            {
                update_scene_actors(3);
            }
            if (overlay_actor_mode == 1)
                update_scene_actors(3);
            if (overlay_actor_mode == 2)
                update_scene_actors(0);
        }
        update_map_window(&camera_view.pos, 1);
        update_camera_view();
        pos_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprs();
        sound_update_loops();
        for (i = 0; i < 8; i++)
        {
            uint32 pressed = ((sint16)pad_pressed(masks[i]));
            panel.keys = i ? panel.keys + pressed : pressed;
        }
        draw_message(object);
        present_frame(1);
        clear_actor_draws();
        advance_model_anim();
        if (disp_delay)
            --disp_delay;
        else
            SetDispMask(1);
        elapsed = advance_game_time(elapsed);
        if (!panel.fade)
        {
            if ((sint64)elapsed >= (sint64)timeout && mission_result && sound_mix.music_active == 1)
                panel.advance = 1;
            else if (check_message_input() == -1)
            {
                if ((sint32)traffic_kills < 40 && (time_trial.active != 1 || radio.inset || browsing_history))
                {
                    panel.advance = 0;
                    break;
                }
                panel.advance = 1;
            }
            if (panel.advance == 1)
                panel.fade = 1;
        }
        if (panel.fade == 1)
        {
            start_scr_fade(0, 6, 0);
            panel.fade = 2;
        }
        if (panel.fade == 2 && scr_fade.complete && !game_disp.active)
        {
            panel.exit_mode = 2;
            break;
        }
    }
    close_message();
    return 0;
}
