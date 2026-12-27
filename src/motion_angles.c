#include <stdlib.h>
#include <string.h>

#include "collision_shapes.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static uint32 angle_tick_step(uint32 mag)
{
    return (sint32)(mag * (frame_ticks << 8)) >> 16;
}

uint32 settle_roll(uint16 *roll, const ACTOR *actor)
{
    FUNCTION_MARKER(0x800514A0, "1.EXE");
    uint32 model = col_shape_id(actor->draw.model);
    const COLLISION_SHAPE *physical = col_shape(model);
    uint32 angle = *roll & 4095u;
    sint32 limit = (sint16)vector_bearing(physical->height, physical->width);
    sint32 cur = angle;
    uint32 next, target;
    switch (angle >> 10)
    {
        case 0u:
            if (cur > 1024 - limit)
            {
                next = *roll + 1u + angle_tick_step((uint32)(cur - 1024 + limit) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if ((1024u - ((sint16)next) & 4095) < 2049)
                    return angle;
                target = 1024;
            }
            else
            {
                next = *roll - 1u - angle_tick_step((uint32)(1024 - cur - limit) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if (((0u - ((sint16)next)) & 4095) >= 2048)
                    return angle;
                target = 0;
            }
            break;
        case 1u:
            if (cur < limit + 1024)
            {
                next = *roll - 1u - angle_tick_step((uint32)(limit - (cur - 1024)) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if ((1024u - ((sint16)next) & 4095) >= 2048)
                    return angle;
                target = 1024;
            }
            else
            {
                next = *roll + 1u + angle_tick_step((uint32)(cur - 1024 - limit) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if ((2048u - ((sint16)next) & 4095) < 2049)
                    return angle;
                target = 2048;
            }
            break;
        case 2u:
            if (cur > 3072 - limit)
            {
                next = *roll + 1u + angle_tick_step((uint32)(cur - 3072 + limit) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if ((3072u - ((sint16)next) & 4095) < 2049)
                    return angle;
                target = 3072;
            }
            else
            {
                next = *roll - 1u - angle_tick_step((uint32)(3072 - cur - limit) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if ((2048u - ((sint16)next) & 4095) >= 2048)
                    return angle;
                target = 2048;
            }
            break;
        default:
            if (cur > limit + 3072)
            {
                next = *roll + 1u + angle_tick_step((uint32)(cur - 3072 - limit) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if (((0u - ((sint16)next)) & 4095) < 2049)
                    return angle;
                target = 0;
            }
            else
            {
                next = *roll - 1u - angle_tick_step((uint32)(limit - (cur - 3072)) << 4 & 0xFF00u);
                *roll = (uint16)next;
                if ((3072u - ((sint16)next) & 4095) >= 2048)
                    return angle;
                target = 3072;
            }
            break;
    }
    *roll = (uint16)target;
    return 0;
}

uint32 settle_pitch(uint16 *pitch)
{
    FUNCTION_MARKER(0x800518C4, "1.EXE");
    uint32 original = *pitch, angle = original & 4095;
    uint32 next, target;
    switch (angle >> 10)
    {
        case 0u:
            next = original - 1 - angle_tick_step(((1024 - angle) >> 4) << 8);
            *pitch = (uint16)next;
            if (((0u - ((sint16)next)) & 4095) >= 2048)
                return angle;
            target = 0;
            break;
        case 1u:
            next = original + 1 + angle_tick_step(((angle - 1024) >> 4) << 8);
            *pitch = (uint16)next;
            if ((2048u - ((sint16)next) & 4095) < 2049)
                return angle;
            target = 2048;
            break;
        case 2u:
            next = original - 1 - angle_tick_step(((3072 - angle) >> 4) << 8);
            *pitch = (uint16)next;
            if ((2048u - ((sint16)next) & 4095) >= 2048)
                return angle;
            target = 2048;
            break;
        default:
            next = original + 1 + angle_tick_step(((angle - 3072) >> 4) << 8);
            *pitch = (uint16)next;
            if (((0u - ((sint16)next)) & 4095) < 2049)
                return angle;
            target = 0;
            break;
    }
    *pitch = (uint16)target;
    return 0;
}

static uint32 rot_element(const GAME_ROTATION *matrix, uint32 row, uint32 column)
{
    return matrix->coefficient[row * 3 + column];
}

MODEL_ANGLES extract_rot(const GAME_ROTATION *matrix, uint32 mode)
{
    FUNCTION_MARKER(0x8005536C, "1.EXE");
    static const uint8 axes[] = {0, 1, 2, 0};
    static const uint8 next[] = {1, 2, 0, 1};
    uint32 invert = mode >> 2 & 1, primary_axis = axes[mode >> 3 & 3];
    uint32 middle_axis = next[primary_axis + invert], final_axis = next[primary_axis + 1 - invert];
    MODEL_ANGLES angles;
    uint32 n, d, c, x, y;
    sint32 len;
    if (mode & 2)
    {
        n = rot_element(matrix, primary_axis, final_axis);
        d = rot_element(matrix, primary_axis, middle_axis);
        c = game_cosine[vector_bearing(n, d) & 4095];
        len = c ? (sint32)((sint64)(sint32)(d << 12) / (sint32)c) : (sint32)n;
        if (len > 0)
        {
            angles.x = (uint16)vector_bearing(rot_element(matrix, primary_axis, middle_axis), rot_element(matrix, primary_axis, final_axis));
            angles.y = (uint16)vector_bearing(len, rot_element(matrix, primary_axis, primary_axis));
            x = rot_element(matrix, middle_axis, primary_axis);
            y = 0 - rot_element(matrix, final_axis, primary_axis);
            angles.z = (uint16)vector_bearing(x, y);
        }
        else
        {
            angles.x = (uint16)vector_bearing(0 - rot_element(matrix, middle_axis, final_axis), rot_element(matrix, middle_axis, middle_axis));
            angles.y = (uint16)vector_bearing(len, rot_element(matrix, primary_axis, primary_axis));
            angles.z = 0;
        }
    }
    else
    {
        n = rot_element(matrix, middle_axis, primary_axis);
        d = rot_element(matrix, primary_axis, primary_axis);
        c = game_cosine[vector_bearing(n, d) & 4095];
        len = c ? (sint32)((sint64)(sint32)(d << 12) / (sint32)c) : (sint32)n;
        if (len > 0)
        {
            angles.x = (uint16)vector_bearing(rot_element(matrix, final_axis, middle_axis), rot_element(matrix, final_axis, final_axis));
            angles.y = (uint16)vector_bearing(0 - rot_element(matrix, final_axis, primary_axis), len);
            angles.z = (uint16)vector_bearing(rot_element(matrix, middle_axis, primary_axis), rot_element(matrix, primary_axis, primary_axis));
        }
        else
        {
            angles.x = (uint16)vector_bearing(0 - rot_element(matrix, middle_axis, final_axis), rot_element(matrix, middle_axis, middle_axis));
            angles.y = (uint16)vector_bearing(0 - rot_element(matrix, final_axis, primary_axis), len);
            angles.z = 0;
        }
    }
    if (invert)
    {
        angles.x = (uint16)-angles.x;
        angles.y = (uint16)-angles.y;
        angles.z = (uint16)-angles.z;
    }
    if (mode & 1)
    {
        uint16 swap = angles.x;
        angles.x = angles.z;
        angles.z = swap;
    }
    return angles;
}
