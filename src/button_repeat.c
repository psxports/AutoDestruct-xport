#include "controller.h"
#include "psx.h"
#include "hud.h"
#include "message_view.h"
#include "xa_playback.h"
#include "time_trial.h"
#include "game_time.h"

static const uint32 button_masks[16] = {
    0x1000,
    0x4000,
    0x8000,
    0x2000,
    0x10,
    0x40,
    0x80,
    0x20,
    0x200,
    0x400,
    0x100,
    8,
    2,
    4,
    1,
    0x800,
};

uint32 pad_delay_buttons(uint32 buttons)
{
    FUNCTION_MARKER(0x800389E8, "1.EXE");
    for (uint32 idx = 0; idx < 16; ++idx)
    {
        if (buttons & button_masks[idx])
            pad_state.button_delay[idx] = 75;
    }
    return 0;
}

static uint32 pad_update_button(uint32 idx, uint32 buttons, uint32 held_mask, uint32 delay_mask)
{
    FUNCTION_MARKER(0x80038A30, "1.EXE");
    XASSERT(idx < 16);
    uint32 mask = button_masks[idx];
    if (buttons & mask)
    {
        if (!(pad_state.held_buttons & mask) || !(held_mask & mask))
        {
            pad_state.filtered_buttons |= mask;
            pad_state.held_buttons |= mask;
            if (delay_mask & mask)
                pad_state.button_delay[idx] = 75;
        }
    }
    else
        pad_state.held_buttons &= ~mask;
    return 0;
}

static uint32 pad_filter_buttons(uint32 buttons, uint32 held_mask, uint32 delay_mask)
{
    FUNCTION_MARKER(0x80038AC4, "1.EXE");
    pad_state.filtered_buttons = 0;
    for (uint32 idx = 0; idx < 16; ++idx)
    {
        uint32 remaining = pad_state.button_delay[idx];
        if (remaining)
        {
            remaining -= frame_ticks;
            pad_state.button_delay[idx] = (sint32)remaining < 0 ? 0 : remaining;
        }
        else
            pad_update_button(idx, buttons, held_mask, delay_mask);
    }
    return pad_state.filtered_buttons;
}
