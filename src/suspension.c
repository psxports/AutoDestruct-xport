#include <stdlib.h>
#include <string.h>

#include "collision_shapes.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "map_window.h"
#include "sound_voices.h"
#include "psx.h"

sint16 suspension_ticks = 1;

void sample_wheel_ground(const ACTOR *actor, WHEEL_GROUND *ground, const SHORT_POINT *corners, int update_layer)
{
    FUNCTION_MARKER(0x8002FC90, "1.EXE");
    const COLLISION_SHAPE *model = col_shape(col_shape_id(actor->draw.model));
    uint32 y = actor->draw.pos.uy + (model->height >> 1) - 256;
    for (int i = 3; i >= 0; --i)
    {
        WORLD_VECTOR point = {actor->draw.pos.ux + (uint32)corners[i].x, y, actor->draw.pos.uz + (uint32)corners[i].z};
        // no surface in the four maps uses this tag
        uint16 tag = 0xFFFF;
        ground->height[i] = (sint16)terrain_height(&point, NULL, &tag, NULL);
        ground->material[i] = tag == 0xFFFF ? 0 : (uint8)tag;
        if (update_layer && tag != 0xFFFF)
            map_window.requested_layer = tag >> 15;
    }
}

void update_wheel_targets(ACTOR *actor, const WHEEL_GROUND *ground)
{
    FUNCTION_MARKER(0x800283D4, "1.EXE");
    uint32 half = col_shape(col_shape_id(actor->draw.model))->height >> 1;
    WORLD_VECTOR point = {actor->draw.pos.ux, actor->draw.pos.uy - 256 + half, actor->draw.pos.uz};
    uint16 material = 0;
    uint32 height = 0 - terrain_height(&point, NULL, &material, NULL);
    for (int i = 0; i < 4; ++i)
    {
        if (ground->height[i])
            actor->wheels[i].height[2] = material == 6 ? (sint16)height : (sint16)-ground->height[i];
    }
}

static sint32 wheel_vel(const WHEEL_CONTACT *wheel)
{
    return (sint32)(wheel->impulse << 4) >> 4;
}

static void set_wheel_vel(WHEEL_CONTACT *wheel, uint32 val)
{
    wheel->impulse = wheel->impulse & 0xF0000000 | val & 0x0FFFFFFF;
}

static void move_wheel(WHEEL_CONTACT *wheel)
{
    sint32 vel = wheel_vel(wheel) >> 8;
    wheel->height[0] = (sint16)(wheel->height[0] + ((sint32)(vel * (frame_ticks << 8)) >> 16));
}

static void drop_wheel(WHEEL_CONTACT *wheel, uint32 acceleration)
{
    move_wheel(wheel);
    set_wheel_vel(wheel, wheel->impulse + (acceleration >> 8) * (frame_ticks << 8));
    if (wheel_vel(wheel) > 32768000)
        set_wheel_vel(wheel, 32768000);
}

static void stop_wheel(WHEEL_CONTACT *wheel, uint32 acceleration, sint32 damping)
{
    if (wheel_vel(wheel) < (sint32)(acceleration << 4) && damping > 0x200000 || damping <= 0x7FFFF)
        set_wheel_vel(wheel, 0);
}

static void damp_wheel(WHEEL_CONTACT *wheel, sint32 damping)
{
    if (damping <= 0x1FFFFF)
        set_wheel_vel(wheel, (wheel_vel(wheel) >> 8) * (uint32)(damping >> 13));
}

static void follow_wheel_ground(WHEEL_CONTACT *wheel, uint32 acceleration, sint32 damping, sint32 offset)
{
    FUNCTION_MARKER(0x800284E8, "1.EXE");
    sint16 target = (sint16)(wheel->height[2] + offset);
    if (damping <= 655359)
    {
        wheel->height[0] = target;
        set_wheel_vel(wheel, 0);
        wheel->surface &= 0xFFF0FFFF;
        return;
    }
    if (wheel->height[0] < target)
    {
        drop_wheel(wheel, acceleration);
        if (target < wheel->height[0])
        {
            wheel->height[0] = target;
            stop_wheel(wheel, acceleration, damping);
        }
    }
    else if (wheel_vel(wheel) < 0)
    {
        damp_wheel(wheel, damping);
        move_wheel(wheel);
    }
    if (wheel->height[0] >= target)
    {
        sint32 numerator = (uint32)(target - wheel->height[1]) << 16;
        if (!suspension_ticks)
        {
            xport_mips_break(7);
            return;
        }
        if (suspension_ticks == -1 && numerator == -2147483647 - 1)
        {
            xport_mips_break(6);
            return;
        }
        wheel->height[0] = target;
        set_wheel_vel(wheel, (uint32)(numerator / suspension_ticks));
        if (wheel_vel(wheel) < -1703936)
            set_wheel_vel(wheel, (uint32)-1703936);
        damp_wheel(wheel, damping);
    }
}

uint32 update_suspension(ACTOR *actor, uint32 resistance, sint16 *heights)
{
    FUNCTION_MARKER(0x800287B4, "1.EXE");
    sint32 damping = resistance;
    sint32 offset = -(col_shape(col_shape_id(actor->draw.model))->height >> 1);
    WORLD_VECTOR point;
    point = actor->draw.pos;
    if (offset >= -109)
        point.uy -= 100;
    sint32 ground = 0 - terrain_height(&point, NULL, NULL, NULL);
    sint32 base = actor->suspension.prev;
    if (actor->suspension.height < (sint32)(ground - (uint32)offset) && ground)
        base = ground;
    actor->suspension.prev = base;
    uint32 y = actor->draw.pos.uy;
    actor->suspension.contacts = (sint32)(y - base) < offset;
    uint32 mask = 0, bit = 1;
    int bounce = 0;
    for (int i = 0; i < 4; ++i)
    {
        WHEEL_CONTACT *wheel = &actor->wheels[i];
        uint32 acceleration = suspension_acceleration[i];
        wheel->height[1] = wheel->height[0];
        if (!wheel->height[2])
            wheel->height[2] = (sint16)base;
        if (wheel->height[0] - wheel->height[2] < offset - ((sint32)(7680 * (frame_ticks << 8)) >> 16))
            wheel->surface = wheel->surface & 0xFFF0FFFF | 0x10000;
        if (wheel->surface & 0xF0000)
        {
            if (actor->suspension.contacts || actor->suspension.initial)
            {
                drop_wheel(wheel, acceleration);
                sint16 target = (sint16)(offset + wheel->height[2]);
                if (target < wheel->height[0])
                {
                    wheel->height[0] = target;
                    wheel->travel = (sint16)((sint16)(wheel->impulse >> 12) >> 4);
                    wheel->surface &= 0xFFF00000;
                    stop_wheel(wheel, acceleration, damping);
                    if (wheel_vel(wheel) > (sint32)(acceleration << 5))
                        bounce = 1;
                }
            }
            else if (offset < (sint32)(base - (uint32)wheel->height[2]))
                wheel->height[0] = (sint16)(offset + wheel->height[2]);
            if (wheel->surface & 0xF0000)
                mask |= bit;
            bit <<= 1;
        }
        else
        {
            if (actor->suspension.initial)
                follow_wheel_ground(wheel, acceleration, damping, offset);
            sint32 oscillation = 0;
            sint16 phase = (sint16)wheel->surface;
            if (phase < 8190)
            {
                oscillation = (uint32)(wheel->travel * game_sine[phase & 4095]) >> 12;
                wheel->travel = (sint16)((475 * wheel->travel) >> 9);
                wheel->surface = wheel->surface & 0xFFFF0000 | (uint16)(phase + (frame_ticks << 7));
            }
            heights[i] = (sint16)(heights[i] + oscillation);
            if (!actor->trigger)
                wheel_travel[suspension_wheels[i]] = heights[i];
        }
        if (ground < (sint32)y)
            wheel->height[0] = (sint16)(wheel->height[0] + (uint32)ground - y);
        if (damping <= 0x1FFFFF && base < wheel->height[0] + offset)
            wheel->height[0] = wheel->height[1];
        heights[i] = (sint16)(heights[i] + wheel->height[0]);
    }
    sint32 mean = (heights[0] + heights[1] + heights[2] + heights[3]) >> 2;
    int hold = mask && damping <= 0x100000 ? mean - offset - 40 >= base : offset + mean + 30 >= base;
    actor->draw.pos.uy = hold ? (uint32)actor->suspension.height : (uint32)mean;
    actor->suspension.initial = !(mask && hold);
    sint32 delta = mean - (uint32)ground - (actor->suspension.height - (uint32)base);
    if (frame_ticks)
        delta /= (sint32)frame_ticks;
    if (bounce && delta >= 36)
        sound_play(48, 1600, 128, &actor->draw.pos);
    actor->suspension.height = (sint16)actor->draw.pos.uy;
    return mask;
}
