#include "native_call_dispatch.h"
#include "game_trig.h"

CONTROLLER_STATE controller_state;
static sint16 maximum_sample;
static sint16 minimum_sample;

void controller_init(void)
{
    // initial extents differ from the menu reset values
    controller_state = (CONTROLLER_STATE){.twist = {6, 128, 128}, .stick = {10, 128, 128}, .kind = -1, .action_masks = {32, 8, 16, 4, 64, 128, 1}};
    maximum_sample = 0;
    minimum_sample = 0;
}

uint32 controller_kind(void)
{
    FUNCTION_MARKER(0x80037BB8, "1.EXE");
    return (uint32)(sint32)controller_state.kind;
}

uint32 controller_steering(void)
{
    sint32 type = controller_state.kind;
    sint32 divisor, value;
    uint32 product, magnitude;
    FUNCTION_MARKER(0x80037BD0u, "1.EXE");
    if (type == 2)
    {
        divisor = (sint32)controller_state.twist.extent;
        if (!divisor)
            xport_mips_break(7u);
        value = (sint32)((uint32)((sint32)controller_state.twist_position - 128) * (uint32)(128 / divisor));
    }
    else if (type == 3)
    {
        divisor = (sint32)controller_state.stick.extent;
        if (!divisor)
            xport_mips_break(7u);
        product = (uint32)((sint32)controller_state.stick_x - 128) * (uint32)(128 / divisor);
        magnitude = (sint32)product < 0 ? 0u - product : product;
        product *= magnitude;
        if ((sint32)product < 0)
            product += 127u;
        product = (uint32)((sint32)product >> 3) & 0x1FF0u;
        value = (sint32)game_sine[product >> 1] >> 5;
    }
    else
    {
        return 3u;
    }
    if (value >= 128)
        value = 127;
    if (value < -127)
        value = -127;
    return ((uint32)value - 128u) & 255u;
}

uint32 controller_primary_axis(void)
{
    sint32 type = controller_state.kind;
    FUNCTION_MARKER(0x80037D14u, "1.EXE");
    if (type == 2)
        return controller_state.twist_primary;
    if (type == 3)
        return controller_state.stick_y;
    return 3u;
}

uint32 controller_secondary_axis(void)
{
    FUNCTION_MARKER(0x80037D44u, "1.EXE");
    return controller_state.twist_secondary;
}

uint32 controller_set_deadzone(uint32 controller, uint32 value)
{
    FUNCTION_MARKER(0x80072D70, "1.EXE");
    if (controller == 2)
        controller_state.twist.deadzone = value;
    else
        controller_state.stick.deadzone = value;
    return 2;
}

uint32 twist_reset_calibration(void)
{
    FUNCTION_MARKER(0x8006F690, "1.EXE");
    controller_state.twist.deadzone = 6;
    controller_state.twist.extent = 127;
    controller_state.twist.center = 128;
    return 128;
}

uint32 stick_reset_calibration(void)
{
    FUNCTION_MARKER(0x8006F6BC, "1.EXE");
    controller_state.stick.deadzone = 10;
    controller_state.stick.extent = 127;
    controller_state.stick.center = 128;
    return 128;
}

uint32 calibration_begin(void)
{
    FUNCTION_MARKER(0x80037DC8, "1.EXE");
    maximum_sample = 0;
    minimum_sample = 255;
    return 255;
}

static uint32 analog_calibration_track(void)
{
    sint32 maximum = maximum_sample;
    uint32 sample = controller_state.raw_axis;
    uint32 result;
    controller_state.packet_id = 128;
    if (maximum < (sint32)sample)
        maximum_sample = (sint16)sample;
    result = (sint32)sample < minimum_sample;
    if (result)
    {
        result = sample;
        minimum_sample = (sint16)result;
    }
    return result;
}

uint32 stick_track_range(void)
{
    FUNCTION_MARKER(0x80037DDC, "1.EXE");
    return analog_calibration_track();
}

uint32 twist_track_range(void)
{
    FUNCTION_MARKER(0x80037F2C, "1.EXE");
    return analog_calibration_track();
}

uint32 stick_finish_calibration(void)
{
    sint32 maximum, minimum, high_extent, low_extent, extent, center_offset;
    uint32 center;
    FUNCTION_MARKER(0x80037E2C, "1.EXE");
    maximum = maximum_sample;
    minimum = minimum_sample;
    high_extent = maximum - 128;
    if (high_extent < 0)
        high_extent = -high_extent;
    low_extent = minimum - 128;
    if (low_extent < 0)
        low_extent = -low_extent;
    if (minimum < maximum && high_extent >= 64 && low_extent >= 64)
    {
        center = controller_state.stick.center;
        if (center - 96 < 65)
        {
            extent = (high_extent + low_extent) / 2;
            center_offset = (sint32)(center - 128);
            if (center_offset < 0)
                center_offset = -center_offset;
            if (128 - center_offset < extent)
                extent = 128 - center_offset;
            controller_state.stick.extent = (uint32)extent;
            return 0;
        }
    }
    controller_state.stick.center = 128;
    controller_state.stick.extent = 128;
    return 0xFFFFFFFF;
}

uint32 twist_finish_calibration(void)
{
    sint32 maximum, minimum, high_extent, low_extent;
    uint32 center;
    FUNCTION_MARKER(0x80037F7C, "1.EXE");
    maximum = maximum_sample;
    minimum = minimum_sample;
    high_extent = maximum - 128;
    if (high_extent < 0)
        high_extent = -high_extent;
    low_extent = minimum - 128;
    if (low_extent < 0)
        low_extent = -low_extent;
    if (minimum < maximum && high_extent >= 64 && low_extent >= 64)
    {
        center = controller_state.twist.center;
        if (center - 96 < 65)
        {
            controller_state.twist.extent = (uint32)((high_extent + low_extent) / 2);
            return 0;
        }
    }
    controller_state.twist.center = 128;
    controller_state.twist.extent = 128;
    return 0xFFFFFFFF;
}

static uint32 analog_calibration_center(uint32 *destination)
{
    uint32 deadzone = controller_state.stick.deadzone;
    uint32 sample = controller_state.raw_axis;
    uint32 result;
    controller_state.packet_id = 128;
    result = (sint32)(deadzone + 128) < (sint32)sample;
    if (!result)
        result = (sint32)sample < (sint32)(128 - deadzone);
    *destination = result ? sample : 128;
    return result;
}

uint32 stick_capture_center(void)
{
    FUNCTION_MARKER(0x80037EE4, "1.EXE");
    return analog_calibration_center(&controller_state.stick.center);
}

uint32 twist_capture_center(void)
{
    FUNCTION_MARKER(0x8003800C, "1.EXE");
    return analog_calibration_center(&controller_state.twist.center);
}

void sub_800510C8(void)
{
    // Original empty entry contains JR RA and its NOP delay slot
}
