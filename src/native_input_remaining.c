#include "game_time.h"
#include "native_call_dispatch.h"

static const uint32 button_masks[16] = {
    0x1000, 0x4000, 0x8000, 0x2000, 0x10, 0x40, 0x80, 0x20,
    0x200, 0x400, 0x100, 8, 2, 4, 1, 0x800,
};

uint32 controller_delay_buttons(uint32 buttons)
{
    FUNCTION_MARKER(0x800389E8, "1.EXE");
    for (uint32 index = 0; index < 16; ++index)
    {
        if (buttons & button_masks[index])
            controller_state.button_delay[index] = 75;
    }
    return 0;
}

uint32 controller_update_button(uint32 index, uint32 buttons, uint32 held_mask, uint32 delay_mask)
{
    FUNCTION_MARKER(0x80038A30, "1.EXE");
    XASSERT(index < 16);
    uint32 mask = button_masks[index];
    if (buttons & mask)
    {
        if (!(controller_state.held_buttons & mask) || !(held_mask & mask))
        {
            controller_state.filtered_buttons |= mask;
            controller_state.held_buttons |= mask;
            if (delay_mask & mask)
                controller_state.button_delay[index] = 75;
        }
    }
    else
        controller_state.held_buttons &= ~mask;
    return 0;
}

uint32 controller_filter_buttons(uint32 buttons, uint32 held_mask, uint32 delay_mask)
{
    FUNCTION_MARKER(0x80038AC4, "1.EXE");
    controller_state.filtered_buttons = 0;
    for (uint32 index = 0; index < 16; ++index)
    {
        uint32 remaining = controller_state.button_delay[index];
        if (remaining)
        {
            remaining -= frame_ticks;
            controller_state.button_delay[index] = (sint32)remaining < 0 ? 0 : remaining;
        }
        else
            controller_update_button(index, buttons, held_mask, delay_mask);
    }
    return controller_state.filtered_buttons;
}

uint32 sub_80038B98(uint32 buttons)
{
    FUNCTION_MARKER(0x80038B98, "1.EXE");
    return controller_filter_buttons(buttons, 0x800, 0);
}

uint32 sub_80038BBC(uint32 buttons)
{
    FUNCTION_MARKER(0x80038BBC, "1.EXE");
    return controller_filter_buttons(buttons, 0x840, 0x40);
}

uint32 sub_80038BE0(uint32 buttons)
{
    uint32 result;
    FUNCTION_MARKER(0x80038BE0, "1.EXE");
    result = controller_filter_buttons(buttons, 0xA900, 0);
    if (result & 0x100)
        w_u16(0x800A967C, 0);
    if (result & 0x800)
        w_u16(0x800A967C, 0);
    return result;
}

uint32 sub_80038C30(uint32 buttons)
{
    FUNCTION_MARKER(0x80038C30, "1.EXE");
    return controller_filter_buttons(buttons, 0x940, 0) & 0x940;
}

uint32 sub_80038C58(uint32 buttons)
{
    uint32 result, mode;
    FUNCTION_MARKER(0x80038C58, "1.EXE");
    result = controller_filter_buttons(buttons, 0x900, 0);
    if ((result & 0x100) && !r_u32(0x800A9760))
    {
        mode = r_u32(0x800A625C);
        if (!mode || mode == 3)
            w_u16(0x800A967C, 1);
    }
    if (result & 0x800)
        w_u32(0x800A8B30, 0);
    return result;
}

uint32 sub_80071988(uint32 value, uint32 minimum, uint32 maximum)
{
    FUNCTION_MARKER(0x80071988, "1.EXE");
    if ((sint32)value < (sint32)minimum)
        return minimum;
    if ((sint32)maximum < (sint32)value)
        return maximum;
    return value;
}

uint32 sub_8007035C(uint32 item)
{
    uint32 menu;
    FUNCTION_MARKER(0x8007035C, "1.EXE");
    sub_8006F6E8(r_u32(0x800A645C));
    sub_8006F6E8(r_u32(0x800A6460));
    menu = r_u8(0x80092068 + item);
    w_u32(0x800A6460, 0);
    w_u32(0x800A6468, 1);
    w_u32(0x800A645C, menu);
    return 1;
}
