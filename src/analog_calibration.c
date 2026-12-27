#include "controller.h"
#include "psx.h"
#include "game_trig.h"

CONTROLLER_STATE pad_state;
static sint16 maximum_sample;
static sint16 minimum_sample;

void pad_init(void)
{
    // initial extents differ from the menu reset values
    pad_state = (CONTROLLER_STATE){
        .twist = {6, 128, 128},
          .stick = {10, 128, 128},
          .kind = -1, .action_masks = {32, 8, 16, 4, 64, 128, 1}
    };
    maximum_sample = 0;
    minimum_sample = 0;
}

uint32 pad_kind(void)
{
    FUNCTION_MARKER(0x80037BB8, "1.EXE");
    return pad_state.kind;
}

uint32 pad_steering(void)
{
    sint32 type = pad_state.kind;
    sint32 divisor, deflection;
    uint32 product;
    FUNCTION_MARKER(0x80037BD0, "1.EXE");
    if (type == 2)
    {
        divisor = pad_state.twist.extent;
        if (!divisor)
            xport_mips_break(7);
        deflection = (uint32)(pad_state.twist_pos - 128) * (uint32)(128 / divisor);
    }
    else if (type == 3)
    {
        divisor = pad_state.stick.extent;
        if (!divisor)
            xport_mips_break(7);
        product = (uint32)(pad_state.stick_x - 128) * (uint32)(128 / divisor);
        product *= ((sint32)product < 0 ? 0 - product : product);
        if ((sint32)product < 0)
            product += 127;
        product = (sint32)product >> 3 & 0x1FF0;
        deflection = game_sine[product >> 1] >> 5;
    }
    else
    {
        return 3;
    }
    if (deflection >= 128)
        deflection = 127;
    if (deflection < -127)
        deflection = -127;
    return deflection - 128u & 255;
}

uint32 pad_primary_axis(void)
{
    sint32 type = pad_state.kind;
    FUNCTION_MARKER(0x80037D14, "1.EXE");
    if (type == 2)
        return pad_state.twist_primary;
    if (type == 3)
        return pad_state.stick_y;
    return 3;
}

uint32 pad_secondary_axis(void)
{
    FUNCTION_MARKER(0x80037D44, "1.EXE");
    return pad_state.twist_secondary;
}

uint32 pad_set_deadzone(uint32 pad, uint32 deadzone)
{
    FUNCTION_MARKER(0x80072D70, "1.EXE");
    if (pad == 2)
        pad_state.twist.deadzone = deadzone;
    else
        pad_state.stick.deadzone = deadzone;
    return 2;
}

uint32 twist_reset_calibration(void)
{
    FUNCTION_MARKER(0x8006F690, "1.EXE");
    pad_state.twist.deadzone = 6;
    pad_state.twist.extent = 127;
    pad_state.twist.center = 128;
    return 128;
}

uint32 stick_reset_calibration(void)
{
    FUNCTION_MARKER(0x8006F6BC, "1.EXE");
    pad_state.stick.deadzone = 10;
    pad_state.stick.extent = 127;
    pad_state.stick.center = 128;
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
    uint32 sample = pad_state.raw_axis;
    uint32 result;
    pad_state.packet_id = 128;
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

sint32 stick_finish_calibration(void)
{
    sint32 high_extent, low_extent, extent, center_offset;
    FUNCTION_MARKER(0x80037E2C, "1.EXE");
    high_extent = maximum_sample - 128;
    if (high_extent < 0)
        high_extent = -high_extent;
    low_extent = minimum_sample - 128;
    if (low_extent < 0)
        low_extent = -low_extent;
    if (minimum_sample < maximum_sample && high_extent >= 64 && low_extent >= 64)
    {
        if (pad_state.stick.center - 96 < 65)
        {
            extent = (high_extent + low_extent) / 2;
            center_offset = pad_state.stick.center - 128;
            if (center_offset < 0)
                center_offset = -center_offset;
            if (128 - center_offset < extent)
                extent = 128 - center_offset;
            pad_state.stick.extent = extent;
            return 0;
        }
    }
    pad_state.stick.center = 128;
    pad_state.stick.extent = 128;
    return -1;
}

sint32 twist_finish_calibration(void)
{
    sint32 high_extent, low_extent;
    FUNCTION_MARKER(0x80037F7C, "1.EXE");
    high_extent = maximum_sample - 128;
    if (high_extent < 0)
        high_extent = -high_extent;
    low_extent = minimum_sample - 128;
    if (low_extent < 0)
        low_extent = -low_extent;
    if (minimum_sample < maximum_sample && high_extent >= 64 && low_extent >= 64)
    {
        if (pad_state.twist.center - 96 < 65)
        {
            pad_state.twist.extent = (high_extent + low_extent) / 2;
            return 0;
        }
    }
    pad_state.twist.center = 128;
    pad_state.twist.extent = 128;
    return -1;
}

static uint32 analog_calibration_center(uint32 *dst)
{
    uint32 deadzone = pad_state.stick.deadzone;
    uint32 sample = pad_state.raw_axis;
    uint32 result;
    pad_state.packet_id = 128;
    result = (sint32)(deadzone + 128) < (sint32)sample;
    if (!result)
        result = (sint32)sample < (sint32)(128 - deadzone);
    *dst = result ? sample : 128;
    return result;
}

uint32 stick_capture_center(void)
{
    FUNCTION_MARKER(0x80037EE4, "1.EXE");
    return analog_calibration_center(&pad_state.stick.center);
}

uint32 twist_capture_center(void)
{
    FUNCTION_MARKER(0x8003800C, "1.EXE");
    return analog_calibration_center(&pad_state.twist.center);
}
