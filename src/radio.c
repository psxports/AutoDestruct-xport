#include "radio.h"
#include "xa_playback.h"
#include "game_text.h"
#include "game_time.h"
#include "game_display.h"
#include "mission.h"
#include "sound_bank.h"
#include "psx.h"

RADIO radio;
CAPTION caption;
static CAPTION saved_caption;

void save_caption(void)
{
    FUNCTION_MARKER(0x800330E0, "1.EXE");
    saved_caption = caption;
}

void restore_caption(void)
{
    FUNCTION_MARKER(0x80033100, "1.EXE");
    caption = saved_caption;
}

void reset_radio(void)
{
    FUNCTION_MARKER(0x800331D8, "1.EXE");
    radio.stage = 0;
    radio.linger = 0;
    xa_reset_seek();
}

uint32 hide_caption(void)
{
    FUNCTION_MARKER(0x80033400, "1.EXE");
    caption.limit = 1;
    caption.visible = 0;
    caption.complete = 0;
    return 1;
}

uint32 draw_caption(uint32 y)
{
    FUNCTION_MARKER(0x80043DF4, "1.EXE");
    uint32 result = caption.visible, code = 32, offset = 0, i;
    uint32 x = -160;
    if (!result)
        return result;
    sint32 limit = caption.limit;
    for (i = 0; (sint32)i < limit; ++i)
    {
        uint32 control = 0;
        if (!code)
            break;
        code = wrapped_text[offset];
        if (!code)
        {
            caption.complete = 1;
            control = 1;
        }
        if (code == 1)
        {
            x = wrapped_text[offset + 1] - 160;
            offset += 2;
            control = 1;
        }
        if (code == 2)
        {
            ++offset;
            x = -144;
            control = 1;
        }
        if (code == 3)
        {
            x = 144 - wrapped_text[offset + 1];
            offset += 2;
            control = 1;
        }
        if (code == 32)
        {
            ++offset;
            control = 1;
        }
        if (code == 10)
        {
            x = -160;
            y += 13;
            ++offset;
            control = 1;
        }
        if (!control)
        {
            uint32 depth = offset + 100, type;
            draw_glyph(game_font, 0x54000040, code, 8421504, x, y, depth);
            type = game_font[code].bank;
            ++offset;
            if (type != 1 && type != 6)
                draw_glyph(game_font, 0x64000040, code, 8421504, x + 1, y + 1, depth);
        }
        limit = caption.limit;
        x += game_font[code].width;
    }
    result = ((sint16)caption.complete);
    if (!result)
    {
        result = (sint32)frame_ticks / 2 + caption.limit;
        caption.limit = result;
    }
    return result;
}

sint32 draw_radio(void)
{
    FUNCTION_MARKER(0x80033200, "1.EXE");
    sint32 result, status;
    uint32 y = -104;
    status = 0;
    if (((sint16)radio.stage) < 16)
    {
        caption.limit = 1;
        caption.visible = 1;
        caption.complete = 0;
        radio.lines = wrap_text(radio.text, 1, 287);
        if (!radio.stage)
            radio.stage = 1;
        if ((sint32)radio_track > 0 && sound_mix.speech && radio.stage == 1)
            status = xa_begin_radio();
        if (!status)
            radio.stage += 1u;
    }
    else
        radio.lines = wrap_text(radio.text, 1, 287);
    if (radio.inset != 1)
        y = (sint32)(13 * radio.lines) / -2 - 7;
    draw_caption(y);
    if ((sint16)radio.linger >= 30)
    {
        hide_caption();
        radio.state = 2;
        radio.stage = 0;
        radio.linger = 0;
        return 2;
    }
    if ((sint32)radio_track > 0 && sound_mix.speech)
        status = xa_update_radio(radio_track);
    result = 1;
    if (caption.complete == 1)
    {
        result = status;
        if (!result)
        {
            result = radio.linger + 1;
            radio.linger = result;
        }
    }
    return result;
}

uint32 update_radio_queue(void)
{
    FUNCTION_MARKER(0x8003B3B0, "1.EXE");
    MESSAGE_ENTRY *entry;
    MISSION_MESSAGE *object;

    if (!(sint16)radio.mode && sound_mix.music_active == 1)
    {
        if ((sint32)radio.cooldown > 0)
            radio.cooldown -= 1;
        else
        {
            if (messages.changed)
            {
                messages.changed = 0;
                return 0;
            }
            entry = take_message(0);
            if (!entry)
                return 0;
            object = mission_message(entry->id);
            messages.playing = entry;
            if (!object->priority)
            {
                reset_radio();
                radio.text = radio.subtitles == 1 ? (const char *)object->text : " ";
                radio_track = object->speech;
                if (messages.discard)
                    remove_message(entry);
                radio.mode = 2;
                radio.cooldown = 10;
                radio.state = 1;
            }
            else
            {
                radio.mode = 1;
                radio.cooldown = 10;
            }
        }
    }
    if ((sint16)radio.mode == 2 && radio.state == 2)
    {
        radio.state = 0;
        radio.mode = 0;
    }
    return (sint16)radio.mode == 1 ? (uint32) - (scr_fade.complete != 0) : 0;
}

uint32 prepare_message_text(MESSAGE_ENTRY *selection)
{
    FUNCTION_MARKER(0x80033418, "1.EXE");
    if (caption.limit != 1)
        return 1;
    caption.limit = 1;
    caption.visible = 1;
    MISSION_MESSAGE *entry = mission_message(selection->id);
    caption.complete = 0;
    uint32 result = wrap_text((const char *)entry->text, 1, 287);
    radio.lines = result;
    return result;
}
