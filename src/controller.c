#include <string.h>

#include "psx.h"
#include "controller.h"

static sint32 pad_poll(void)
{
    uint8 packet[34];
    uint32 offset = 0;
    uint32 type = 0;
    uint32 raw;
    uint32 buttons = 0;
    uint32 high = 0;
    uint32 center;
    sint32 axis_sample;
    sint32 adjusted;
    sint32 result = 0;
    FUNCTION_MARKER(0x800380C8, "1.EXE");
    uint32 released = PadRead(0) ^ 0xFFFF;
    memset(packet, 0xFF, sizeof(packet));
    packet[0] = 0;
    packet[1] = 0x41;
    packet[2] = (uint8)(released >> 8);
    packet[3] = (uint8)released;
    pad_state.kind = -1;
    if ((uint32)packet[0] != 0)
        goto decode_buttons;
    raw = packet[1];
    pad_state.packet_id = (uint8)raw;
    offset = (raw == 0x80) << 1;
    type = packet[1 + offset];
    if (type == 0x41)
    {
        pad_state.twist_pos = 0;
        pad_state.twist_primary = 0;
        pad_state.twist_secondary = 0;
        pad_state.kind = 0;
        goto decode_buttons;
    }
    if (type == 0x23)
    {
        center = pad_state.twist.center;
        axis_sample = packet[4 + offset];
        if ((sint32)(center + pad_state.twist.deadzone) >= axis_sample && axis_sample >= (sint32)(center - pad_state.twist.deadzone))
            pad_state.twist_pos = (uint8)pad_state.twist.center;
        else
        {
            adjusted = axis_sample + 128u - center;
            if (adjusted < 0)
                adjusted = 0;
            if (adjusted >= 256)
                adjusted = 255;
            pad_state.twist_pos = (uint8)adjusted;
        }
        raw = pad_state.action_masks[4];
        if (raw == 64)
            pad_state.twist_primary = packet[5 + offset];
        else if (raw == 128)
            pad_state.twist_primary = packet[6 + offset];
        else if (raw == 4)
            pad_state.twist_primary = packet[7 + offset];
        raw = pad_state.action_masks[5];
        if (raw == 64)
            pad_state.twist_secondary = packet[5 + offset];
        else if (raw == 128)
            pad_state.twist_secondary = packet[6 + offset];
        else if (raw == 4)
            pad_state.twist_secondary = packet[7 + offset];
        if ((sint32)pad_state.twist.deadzone < packet[7 + offset])
            packet[3 + offset] ^= 4;
        if ((sint32)pad_state.twist.deadzone < packet[5 + offset])
            packet[3 + offset] ^= 64;
        if ((sint32)pad_state.twist.deadzone < packet[6 + offset])
            packet[3 + offset] ^= 128;
        pad_state.kind = 2;
        goto decode_buttons;
    }
    if (type != 0x53 && type != 0x73)
        goto decode_buttons;
    axis_sample = packet[7 + offset];
    if ((sint32)((sint32)pad_state.stick.deadzone + 128u) >= axis_sample && axis_sample >= (sint32)(128u - (sint32)pad_state.stick.deadzone))
        pad_state.stick_y = 128;
    else
        pad_state.stick_y = (uint8)axis_sample;
    center = pad_state.stick.center;
    axis_sample = packet[6 + offset];
    if ((sint32)(center + pad_state.stick.deadzone) >= axis_sample && axis_sample >= (sint32)(center - pad_state.stick.deadzone))
        pad_state.stick_x = (uint8)pad_state.stick.center;
    else
    {
        pad_state.raw_axis = (uint8)axis_sample;
        adjusted = axis_sample + 128u - center;
        if (adjusted < 0)
            adjusted = 0;
        if (adjusted >= 256)
            adjusted = 255;
        pad_state.stick_x = (uint8)adjusted;
    }
    pad_state.kind = 3;
    high = packet[2 + offset] << 8;
    if (packet[1 + offset] != 0x53)
        goto decode_buttons;
    raw = packet[3 + offset];
    if (raw & 1)
        buttons |= 1;
    if (raw & 2)
        buttons |= 4;
    if (raw & 4)
        buttons |= 128;
    if (raw & 8)
        buttons |= 16;
    if (raw & 16)
        buttons |= 8;
    if (raw & 32)
        buttons |= 32;
    if (raw & 64)
        buttons |= 64;
    if (raw & 128)
        buttons |= 2;
decode_buttons:
    if (type == 0x23)
    {
        pad_state.raw_axis = packet[4 + offset];
        result = (sint16)((packet[2 + offset] << 8) + packet[3 + offset] ^ 0xFFFF);
        goto done;
    }
    if (type == 0x73)
    {
        result = (sint16)(high + packet[3 + offset] ^ 0xFFFF);
        goto done;
    }
    if (type == 0x41)
        result = (sint16)((packet[2 + offset] << 8) + packet[3 + offset] ^ 0xFFFF);
    else if (type == 0x53)
        result = (sint16)(high + buttons ^ 0xFFFF);
    xport_bios_exit_critical();
done:
    return result;
}

static sint32 pad_read_buttons(void)
{
    FUNCTION_MARKER(0x8003893C, "1.EXE");
    return (sint16)pad_poll();
}

sint32 pad_update(void)
{
    FUNCTION_MARKER(0x800389A8, "1.EXE");
    pad_state.prev_buttons = pad_state.buttons;
    sint32 result = (sint16)pad_poll();
    pad_state.buttons = result;
    return result;
}

void pad_set_prev(uint32 buttons)
{
    FUNCTION_MARKER(0x80038964, "1.EXE");
    pad_state.prev_buttons = buttons;
}

uint32 pad_pressed(uint32 mask)
{
    FUNCTION_MARKER(0x80038970, "1.EXE");
    mask = ((sint16)mask);
    if (!(mask & pad_state.buttons) || mask & pad_state.prev_buttons)
        return 0;
    return mask;
}

uint32 pad_buttons(void)
{
    FUNCTION_MARKER(0x800389DC, "1.EXE");
    return ((sint16)pad_state.buttons);
}

static const uint8 standard_layouts[4][7] = {
    {9, 10, 6,  11, 5, 8, 13},
    {8, 6,  10, 11, 5, 9, 13},
    {8, 13, 6,  11, 5, 9, 10},
    {9, 10, 8,  11, 5, 6, 13},
};

static const uint8 twist_layouts[4][6] = {
    {9,  10, 6,  11, 5, 8},
    {5,  8,  10, 11, 9, 6},
    {11, 10, 9,  6,  8, 5},
    {6,  10, 8,  11, 9, 5},
};

uint16 pad_choice_mask(uint32 choice)
{
    static const uint16 masks[14] = {PADLleft, PADLright, PADLup, PADLdown, PADstart, PADRdown, PADRup, PADselect, PADRleft, PADRright, PADR1, PADL1, PADR2, PADL2};
    XASSERT(choice < 14);
    return masks[choice];
}

const uint8 *pad_layout_choices(uint32 twist)
{
    return twist ? twist_layouts[pad_state.layout[1]] : standard_layouts[pad_state.layout[0]];
}

uint32 pad_layout_code(void)
{
    FUNCTION_MARKER(0x8007233C, "1.EXE");
    return pad_kind() == 2 ? pad_state.layout[1] + 4 : pad_state.layout[0];
}

uint32 pad_restore_layout(uint32 mode)
{
    FUNCTION_MARKER(0x80072388, "1.EXE");
    if (mode > 7)
        return 0;
    pad_state.layout[mode >> 2] = (uint8)(mode & 3);
    return pad_apply_layout();
}

uint32 pad_apply_layout(void)
{
    FUNCTION_MARKER(0x800727B0, "1.EXE");
    uint32 twist = pad_kind() == 2;
    const uint8 *choices = pad_layout_choices(twist);
    uint32 count = twist ? 6 : 7;
    do
    {
        --count;
        pad_state.action_masks[count] = pad_choice_mask(choices[count]);
    } while (count);
    return pad_state.action_masks[0];
}
