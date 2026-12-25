#include <string.h>

#include "psx.h"
#include "controller.h"
#include "native_disabled_services.h"

uint32 controller_start(void)
{
    FUNCTION_MARKER(0x8003806C, "1.EXE");
    return StartTAP();
}

sint32 controller_poll(void)
{
    uint8 packet[34];
    uint32 offset = 0u;
    uint32 type = 0u;
    uint32 raw;
    uint32 buttons = 0u;
    uint32 high = 0u;
    sint32 center;
    sint32 tolerance;
    sint32 value;
    sint32 adjusted;
    sint32 result = 0;
    FUNCTION_MARKER(0x800380C8u, "1.EXE");
    uint32 released = PadRead(0) ^ 0xFFFF;
    memset(packet, 0xFF, sizeof(packet));
    packet[0] = 0;
    packet[1] = 0x41;
    packet[2] = (uint8)(released >> 8);
    packet[3] = (uint8)released;
    controller_state.kind = -1;
    raw = packet[0];
    if (raw != 0u)
        goto decode_buttons;
    raw = packet[1];
    controller_state.packet_id = (uint8)raw;
    offset = (raw == 0x80u) << 1u;
    type = packet[1 + offset];
    if (type == 0x41u)
    {
        controller_state.twist_position = 0u;
        controller_state.twist_primary = 0u;
        controller_state.twist_secondary = 0u;
        controller_state.kind = 0u;
        goto decode_buttons;
    }
    if (type == 0x23u)
    {
        center = (sint32)controller_state.twist.center;
        tolerance = (sint32)controller_state.twist.deadzone;
        value = packet[4 + offset];
        if ((sint32)((uint32)center + (uint32)tolerance) >= value && value >= (sint32)((uint32)center - (uint32)tolerance))
            controller_state.twist_position = (uint8)controller_state.twist.center;
        else
        {
            adjusted = (sint32)((uint32)value + 128u - (uint32)center);
            if (adjusted < 0)
                adjusted = 0;
            if (adjusted >= 256)
                adjusted = 255;
            controller_state.twist_position = (uint8)adjusted;
        }
        raw = controller_state.action_masks[4];
        if (raw == 64u)
            controller_state.twist_primary = packet[5 + offset];
        else if (raw == 128u)
            controller_state.twist_primary = packet[6 + offset];
        else if (raw == 4u)
            controller_state.twist_primary = packet[7 + offset];
        raw = controller_state.action_masks[5];
        if (raw == 64u)
            controller_state.twist_secondary = packet[5 + offset];
        else if (raw == 128u)
            controller_state.twist_secondary = packet[6 + offset];
        else if (raw == 4u)
            controller_state.twist_secondary = packet[7 + offset];
        value = packet[7 + offset];
        if ((sint32)controller_state.twist.deadzone < value)
            packet[3 + offset] ^= 4u;
        value = packet[5 + offset];
        if ((sint32)controller_state.twist.deadzone < value)
            packet[3 + offset] ^= 64u;
        value = packet[6 + offset];
        if ((sint32)controller_state.twist.deadzone < value)
            packet[3 + offset] ^= 128u;
        controller_state.kind = 2u;
        goto decode_buttons;
    }
    if (type != 0x53u && type != 0x73u)
        goto decode_buttons;
    tolerance = (sint32)controller_state.stick.deadzone;
    value = packet[7 + offset];
    if ((sint32)((uint32)tolerance + 128u) >= value && value >= (sint32)(128u - (uint32)tolerance))
        controller_state.stick_y = 128u;
    else
        controller_state.stick_y = (uint8)value;
    center = (sint32)controller_state.stick.center;
    tolerance = (sint32)controller_state.stick.deadzone;
    value = packet[6 + offset];
    if ((sint32)((uint32)center + (uint32)tolerance) >= value && value >= (sint32)((uint32)center - (uint32)tolerance))
        controller_state.stick_x = (uint8)controller_state.stick.center;
    else
    {
        controller_state.raw_axis = (uint8)value;
        adjusted = (sint32)((uint32)value + 128u - (uint32)center);
        if (adjusted < 0)
            adjusted = 0;
        if (adjusted >= 256)
            adjusted = 255;
        controller_state.stick_x = (uint8)adjusted;
    }
    controller_state.kind = 3u;
    high = packet[2 + offset] << 8u;
    if (packet[1 + offset] != 0x53u)
        goto decode_buttons;
    raw = packet[3 + offset];
    if (raw & 1u)
        buttons |= 1u;
    if (raw & 2u)
        buttons |= 4u;
    if (raw & 4u)
        buttons |= 128u;
    if (raw & 8u)
        buttons |= 16u;
    if (raw & 16u)
        buttons |= 8u;
    if (raw & 32u)
        buttons |= 32u;
    if (raw & 64u)
        buttons |= 64u;
    if (raw & 128u)
        buttons |= 2u;
decode_buttons:
    if (type == 0x23u)
    {
        controller_state.raw_axis = packet[4 + offset];
        result = (sint16)(((packet[2 + offset] << 8u) + packet[3 + offset]) ^ 0xFFFFu);
        goto done;
    }
    if (type == 0x73u)
    {
        result = (sint16)((high + packet[3 + offset]) ^ 0xFFFFu);
        goto done;
    }
    if (type == 0x41u)
        result = (sint16)(((packet[2 + offset] << 8u) + packet[3 + offset]) ^ 0xFFFFu);
    else if (type == 0x53u)
        result = (sint16)((high + buttons) ^ 0xFFFFu);
    xport_bios_exit_critical();
done:
    return result;
}

sint32 controller_read_buttons(void)
{
    FUNCTION_MARKER(0x8003893C, "1.EXE");
    return (sint16)controller_poll();
}

sint32 controller_update(void)
{
    FUNCTION_MARKER(0x800389A8, "1.EXE");
    controller_state.previous_buttons = controller_state.buttons;
    sint32 result = (sint16)controller_poll();
    controller_state.buttons = (uint32)result;
    return result;
}

void controller_set_previous(uint32 buttons)
{
    FUNCTION_MARKER(0x80038964, "1.EXE");
    controller_state.previous_buttons = buttons;
}

uint32 controller_pressed(uint32 mask)
{
    FUNCTION_MARKER(0x80038970, "1.EXE");
    mask = (uint32)(sint32)(sint16)mask;
    if (!(mask & controller_state.buttons) || (mask & controller_state.previous_buttons))
        return 0;
    return mask;
}

uint32 controller_buttons(void)
{
    FUNCTION_MARKER(0x800389DC, "1.EXE");
    return (uint32)(sint32)(sint16)controller_state.buttons;
}

static const uint8 standard_layouts[4][7] = {
    {9, 10, 6, 11, 5, 8, 13},
    {8, 6, 10, 11, 5, 9, 13},
    {8, 13, 6, 11, 5, 9, 10},
    {9, 10, 8, 11, 5, 6, 13},
};

static const uint8 twist_layouts[4][6] = {
    {9, 10, 6, 11, 5, 8},
    {5, 8, 10, 11, 9, 6},
    {11, 10, 9, 6, 8, 5},
    {6, 10, 8, 11, 9, 5},
};

uint16 controller_choice_mask(uint32 choice)
{
    static const uint16 masks[14] = {0x8000, 0x2000, 0x1000, 0x4000, 0x800, 64, 16, 256, 128, 32, 8, 4, 2, 1};
    XASSERT(choice < 14);
    return masks[choice];
}

const uint8 *controller_layout_choices(uint32 twist)
{
    return twist ? twist_layouts[controller_state.layout[1]] : standard_layouts[controller_state.layout[0]];
}

uint32 controller_layout_code(void)
{
    FUNCTION_MARKER(0x8007233C, "1.EXE");
    return controller_kind() == 2 ? controller_state.layout[1] + 4 : controller_state.layout[0];
}

uint32 controller_restore_layout(uint32 mode)
{
    FUNCTION_MARKER(0x80072388, "1.EXE");
    if (mode > 7)
        return 0;
    controller_state.layout[mode >> 2] = (uint8)(mode & 3);
    return controller_apply_layout();
}

uint32 controller_apply_layout(void)
{
    FUNCTION_MARKER(0x800727B0, "1.EXE");
    uint32 twist = controller_kind() == 2;
    const uint8 *choices = controller_layout_choices(twist);
    uint32 count = twist ? 6 : 7;
    do
    {
        --count;
        controller_state.action_masks[count] = controller_choice_mask(choices[count]);
    } while (count);
    return controller_state.action_masks[0];
}
