#include <stdlib.h>

#include "time_trial.h"
#include "player_state.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "controller.h"
#include "game_time.h"
#include "game_trig.h"
#include "mission.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "weapons.h"
#include "psx.h"

static int analog_accelerator(void)
{
    FUNCTION_MARKER(0x80037D50, "1.EXE");
    if (pad_state.kind != 2)
        return 0;
    return (uint32)pad_state.action_masks[4] == 64 || (uint32)pad_state.action_masks[4] == 128 || (uint32)pad_state.action_masks[4] == 4;
}

static int analog_brake(void)
{
    FUNCTION_MARKER(0x80037D8C, "1.EXE");
    if (pad_state.kind != 2)
        return 0;
    return (uint32)pad_state.action_masks[5] == 64 || (uint32)pad_state.action_masks[5] == 128 || (uint32)pad_state.action_masks[5] == 4;
}

static void set_gear(PLAYER_VEHICLE *vehicle, uint32 gear)
{
    vehicle->flags = vehicle->flags & 0xFFFFFF00 | (uint8)gear;
}

static sint32 gear_divide(sint32 a, sint32 b)
{
    if (!b)
    {
        xport_mips_break(7);
        return 0;
    }
    if (b == -1 && (uint32)a == 0x80000000)
    {
        xport_mips_break(6);
        return 0;
    }
    return a / b;
}

static sint32 speed_difference(sint32 a, sint32 b)
{
    return a - (uint32)b;
}

void update_player_drive(ACTOR *actor)
{
    sint32 maximum = player_state.speed_limit;
    sint32 drive_sign = (sint8)(actor->vehicle.flags >> 8), speed = actor->vehicle.speed;
    sint32 difference = speed_difference(maximum, speed), gear_range = maximum / 6, input = 0, drive_limit, throttle_product, divisor, rounded_product;
    uint32 gear_case, wheelspin_ticks, boost_ticks, sound;
    FUNCTION_MARKER(0x80024C9C, "1.EXE");
    player_state.accelerating = 0;
    set_gear(&actor->vehicle, 1);
    if (gear_range)
        set_gear(&actor->vehicle, gear_divide(actor->vehicle.speed, gear_range) + 1);
    if (drive_sign == -1)
        set_gear(&actor->vehicle, 255);
    if (analog_accelerator())
    {
        if ((sint16)pad_kind() == 2)
            input = (uint8)pad_primary_axis();
        if (input == 128)
            input = 0;
        if (input >= 5)
            player_state.accelerating = 1;
        gear_range = (sint32)player_state.speed_limit / 6;
        if (!input)
            actor->vehicle.drive = 0;
        set_gear(&actor->vehicle, 1);
        if (gear_range)
            set_gear(&actor->vehicle, gear_divide(actor->vehicle.speed, gear_range) + 1);
        if (input && actor->vehicle.surface_ticks)
        {
            actor->vehicle.brake = 65536;
            actor->vehicle.flags |= 0x03000000;
        }
        if (drive_sign == -1)
            set_gear(&actor->vehicle, 255);
        gear_case = ((sint8)((uint8)actor->vehicle.flags + 1));
        switch (gear_case)
        {
            case 0:
                speed = actor->vehicle.speed;
                drive_limit = 4u * gear_range;
                drive_limit = drive_limit >= speed ? speed_difference(drive_limit, speed) : speed_difference(speed, 3u * gear_range);
                actor->vehicle.drive = drive_limit >> 2;
                break;
            case 2:
                speed = actor->vehicle.speed;
                drive_limit = speed_difference(2u * gear_range, speed) / 2;
                actor->vehicle.drive = (uint32)input << 16;
                if (drive_limit < input << 16)
                {
                    actor->vehicle.drive = drive_limit;
                    if (input >= 201)
                    {
                        actor->vehicle.drive = drive_limit / 4;
                        actor->vehicle.brake = 131072;
                        actor->vehicle.flags |= 0x01000000;
                    }
                }
                break;
            case 3:
                speed = actor->vehicle.speed;
                throttle_product = speed_difference(3u * gear_range, speed) / 3 * (uint32)input;
                drive_limit = throttle_product / 256;
                actor->vehicle.drive = (uint32)input << 16;
                if (drive_limit < input << 16)
                {
                    actor->vehicle.drive = drive_limit;
                    if (input >= 201)
                    {
                        actor->vehicle.brake = 131072;
                        actor->vehicle.flags |= 0x01000000;
                        rounded_product = throttle_product < 0 ? throttle_product + 255 : throttle_product;
                        drive_limit = (sint32)(((sint64)drive_limit * 0x55555556) >> 32) - (rounded_product >> 31);
                        actor->vehicle.drive = drive_limit;
                    }
                }
                break;
            case 4:
            case 5:
            case 6:
                divisor = gear_case == 4 ? 10 : gear_case == 5 ? 7 : 5;
                throttle_product = (uint32)(difference / divisor) * (uint32)input;
                drive_limit = throttle_product / 256;
                actor->vehicle.drive = (uint32)input << 16;
                if (drive_limit < input << 16)
                    actor->vehicle.drive = drive_limit;
                break;
            default:
                throttle_product = difference / 3 * (uint32)input;
                drive_limit = throttle_product / 256;
                if (drive_limit < 0)
                    drive_limit = 0;
                actor->vehicle.drive = (uint32)input << 16;
                if (drive_limit < input << 16)
                    actor->vehicle.drive = drive_limit;
                break;
        }
        actor->vehicle.drive *= drive_sign;
        if (time_trial.countdown)
            actor->vehicle.drive = 1;
    }
    else
    {
        if ((sint16)pad_kind() == 3 && !(player_state.buttons & 1) && (uint8)pad_primary_axis() >= 201)
            drive_sign = -1;
        gear_range = ((sint32)player_state.speed_limit) / 6;
        set_gear(&actor->vehicle, 1);
        if (gear_range)
            set_gear(&actor->vehicle, gear_divide(actor->vehicle.speed, gear_range) + 1);
        if ((sint32)actor->vehicle.speed <= 262143)
            actor->vehicle.flags &= 0xFCFFFFFF;
        if (drive_sign == -1)
            set_gear(&actor->vehicle, 255);
        if (drive_sign)
        {
            player_state.accelerating = 1;
            if (actor->vehicle.surface_ticks)
            {
                actor->vehicle.brake = 65536;
                actor->vehicle.flags |= 0x03000000;
            }
        }
        else
            actor->vehicle.drive = 0;
        difference = speed_difference(player_state.speed_limit, actor->vehicle.speed);
        gear_case = ((sint8)((uint8)actor->vehicle.flags + 1));
        switch (gear_case)
        {
            case 0:
                speed = actor->vehicle.speed;
                drive_limit = 4u * gear_range;
                drive_limit = drive_limit >= speed ? speed_difference(drive_limit, speed) : speed_difference(speed, 3u * gear_range);
                actor->vehicle.drive = drive_limit >> 2;
                break;
            case 2:
                actor->vehicle.drive = difference / 16;
                if (drive_sign && !(actor->vehicle.flags & 0xF0000000) && ((sint32)actor->vehicle.speed > 131072 || time_trial.active))
                {
                    actor->vehicle.brake = 65536;
                    actor->vehicle.flags |= 0x02000000;
                }
                player_state.wheelspin_ticks = 30;
                break;
            case 3:
                actor->vehicle.drive = difference / 14;
                if (!(actor->vehicle.flags & 0xF0000000) && drive_sign & 1)
                {
                    actor->vehicle.brake = 65536;
                    actor->vehicle.flags |= 0x02000000;
                }
                player_state.wheelspin_ticks = 30;
                break;
            case 4:
                actor->vehicle.drive = difference / 10;
                break;
            case 5:
                actor->vehicle.drive = difference / 7;
                break;
            case 6:
                actor->vehicle.drive = difference / 5;
                break;
            case 7:
                actor->vehicle.drive = difference / 3;
                break;
            default:
                break;
        }
        actor->vehicle.drive *= drive_sign;
        if (time_trial.countdown)
            actor->vehicle.drive = 1;
        if (drive_sign && !(actor->vehicle.flags & 0xF0000000))
        {
            wheelspin_ticks = player_state.wheelspin_ticks;
            if ((sint32)wheelspin_ticks < 8 || player_state.boost_ticks)
            {
                if ((sint32)wheelspin_ticks >= 9 && player_state.boost_ticks)
                    player_state.wheelspin_ticks = 1;
                if ((sint32)actor->vehicle.drive > 100000 || player_state.wheelspin_ticks - 1 < 7)
                {
                    actor->vehicle.brake = 65536;
                    wheelspin_ticks = player_state.wheelspin_ticks;
                    actor->vehicle.flags |= 0x02000000;
                    boost_ticks = player_state.boost_ticks;
                    player_state.wheelspin_ticks = wheelspin_ticks + 1;
                    if (!boost_ticks && (sint32)(wheelspin_ticks + 1) >= 8)
                        player_state.wheelspin_ticks = wheelspin_ticks + 2;
                }
            }
        }
        if ((sint32)actor->vehicle.speed <= 262144 || !drive_sign || actor->vehicle.flags & 0xF0000000)
            player_state.wheelspin_ticks = 0;
    }
    speed = actor->vehicle.speed;
    sint32 engine_pitch = (sint32)actor->vehicle.drive < 0 ? ((speed / 14) >> 5 & 16383) + 1536 : (actor->vehicle.drive ? 3584 - ((sint32)actor->vehicle.drive >> 7 & 16383) : 1664) + ((speed / 14) >> 6 & 16383);
    speed = actor->vehicle.speed;
    if (((sint32)player_state.speed_limit) < speed)
    {
        actor->vehicle.drive = 0;
        return;
    }
    sound = vehicle_audio.engine;
    actor->vehicle.drive = (sint32)(5 * actor->vehicle.drive) / 3;
    sound_set_pitch(sound, ((sint16)engine_pitch));
    sound_set_volume(vehicle_audio.road, ((sint32)actor->vehicle.speed / 14) >> 10);
}

void update_player_steering(ACTOR *actor)
{
    FUNCTION_MARKER(0x800255FC, "1.EXE");
    uint32 analog_angle, steering_step, numerator;
    sint32 angle;
    sint32 speed;
    uint32 step;
    if ((sint16)pad_kind() == 2)
    {
        analog_angle = (((uint8)pad_steering()) - 128) * 4;
        actor->vehicle.steering = (uint16)analog_angle;
        return;
    }
    if ((sint16)pad_kind() == 3)
    {
        angle = (uint8)pad_steering() - 128;
        actor->vehicle.steering = (uint16)(angle + angle / 2);
        return;
    }
    numerator = 60 * ((sint32)((uint32)(((sint32)(frame_ticks << 16)) >> 8) * 1536) >> 16);
    if (!simulation_rate)
    {
        xport_mips_break(7);
        return;
    }
    if (simulation_rate == 0xFFFFFFFF && numerator == 0x80000000)
    {
        xport_mips_break(6);
        return;
    }
    step = (sint32)numerator / (sint32)simulation_rate;
    if (player_state.buttons & 16)
    {
        if (((sint16)actor->vehicle.steering) < 0)
            actor->vehicle.steering = (uint16)0;
        speed = actor->vehicle.speed;
        steering_step = step;
        if (speed <= 0x3FFFF)
        {
            steering_step <<= 2;
            if (!player_state.accelerating)
                actor->vehicle.drive = 0x40000 - (uint32)speed;
        }
        actor->vehicle.steering = (uint16)(actor->vehicle.steering + steering_step);
        if (((sint16)actor->vehicle.steering) > 512)
            actor->vehicle.steering = (uint16)512;
    }
    else if (player_state.buttons & 8)
    {
        if (((sint16)actor->vehicle.steering) > 0)
            actor->vehicle.steering = (uint16)0;
        speed = actor->vehicle.speed;
        steering_step = step;
        if (speed <= 0x3FFFF)
        {
            steering_step <<= 2;
            if (!player_state.accelerating)
                actor->vehicle.drive = 0x40000 - (uint32)speed;
        }
        actor->vehicle.steering = (uint16)(actor->vehicle.steering - steering_step);
        uint32 left_limit = -512;
        if (((sint16)actor->vehicle.steering) < -512)
            actor->vehicle.steering = (uint16)left_limit;
    }
    else
    {
        angle = (sint16)actor->vehicle.steering;
        uint32 center_step = step << 2;
        if (angle < 0)
        {
            steering_step = angle + center_step;
            actor->vehicle.steering = (uint16)steering_step;
            if ((sint32)(steering_step << 16) > 0)
                actor->vehicle.steering = (uint16)0;
        }
        else if (angle > 0)
        {
            steering_step = angle - center_step;
            actor->vehicle.steering = (uint16)steering_step;
            if ((sint32)(steering_step << 16) < 0)
                actor->vehicle.steering = (uint16)0;
        }
    }
    return;
}

static void update_braking(ACTOR *actor)
{
    uint32 brake;
    FUNCTION_MARKER(0x80024B28, "1.EXE");
    if (analog_brake() && !mission_result)
    {
        brake = (pad_secondary_axis() & 255) << 10;
        actor->vehicle.brake = brake;
        if (brake || (sint32)actor->vehicle.drive < 0 && game_cosine[(uint16)actor->vehicle.slip[0] & 4095] >= 0 && (sint32)actor->vehicle.speed > 262144)
        {
            actor->vehicle.flags = actor->vehicle.flags & 0x0FFFFFFF | 0x10000000;
            return;
        }
        actor->vehicle.flags &= 0xFCFFFFFF;
        return;
    }
    if (!(actor->vehicle.flags & 0xF0000000) && !((sint32)actor->vehicle.drive < 0 && game_cosine[(uint16)actor->vehicle.slip[0] & 4095] >= 0 && (sint32)actor->vehicle.speed > 262144))
    {
        actor->vehicle.brake = 0;
        actor->vehicle.flags &= 0xFCFFFFFF;
        return;
    }
    brake = actor->vehicle.brake + 28000;
    actor->vehicle.brake = brake;
    if ((sint32)brake > 262144)
    {
        actor->vehicle.brake = 262144;
        return;
    }
    return;
}

static void reflect_player(ACTOR *actor, uint32 idx)
{
    uint32 heading = vector_bearing(player_wall_hits.n[idx].ux, player_wall_hits.n[idx].uz);
    uint32 difference = heading - vector_bearing((sint32)actor->vehicle.dx >> 8, (sint32)actor->vehicle.dz >> 8) & 4095;
    sint32 scale = 24 * abs((sint32)difference - (difference >= 2049 ? 4096 : 0)) + 16384;
    impact_scale = scale;
    uint32 reflected_heading = heading + difference;
    if (difference - 1025 >= 2047)
    {
        uint32 angle = reflected_heading & 4095;
        sint32 len = (sint32)vector_len(actor->vehicle.dx, actor->vehicle.dz) >> 8;
        uint32 attenuation = (sint32)impact_scale >> 8;
        actor->vehicle.dx = 0 - ((sint32)(len * (uint32)(game_sine[angle] >> 4)) >> 8) * attenuation;
        actor->vehicle.dz = 0 - ((sint32)(len * (uint32)(game_cosine[angle] >> 4)) >> 8) * attenuation;
    }
}

static void turn_at_corner(ACTOR *actor, uint32 mask, uint32 idx, uint32 impulse, uint32 scale)
{
    FUNCTION_MARKER(0x80023A7C, "1.EXE");
    if (!(player_wall_hits.mask & mask))
        return;
    reflect_player(actor, idx);
    actor->vehicle.heading += ((sint32)(((sint32)impulse >> 8) * (uint32)((uint16)(0 - impact_scale) >> 8)) >> 8) * (uint32)((sint32)scale >> 8);
}

static void turn_after_wall_hit(ACTOR *actor, uint32 forcex, uint32 forcez)
{
    FUNCTION_MARKER(0x80023C20, "1.EXE");
    sint32 speed = actor->vehicle.speed, limit = speed >> 2;
    if (limit > 65536)
        limit = 65536;
    if (limit < 2048)
        limit = 2048;
    if (actor->draw.model == (uint32)(sint16)scene_model_id(13))
    {
        if (speed <= 0x7FFFF && actor->vehicle.steering)
            return;
        if (speed <= 0x3FFFF)
            return;
    }
    sint32 factor = (sint32)actor->vehicle.speed >> 16;
    uint32 sx = (sint32)(forcex * factor) >> 4;
    sint32 sz = (sint32)(forcez * factor) >> 4;
    uint32 flags = player_wall_hits.mask;
    if (flags & 0x40)
    {
        if ((flags & 12) == 12)
            goto reflect_side;
        turn_at_corner(actor, 4, 2, sx, limit);
        turn_at_corner(actor, 8, 3, 0 - sx, limit);
        reflect_player(actor, 6);
    }
    flags = player_wall_hits.mask;
    if (flags & 0x10)
    {
        if ((flags & 3) == 3)
            goto reflect_front;
        turn_at_corner(actor, 1, 0, sz, limit);
        turn_at_corner(actor, 2, 1, -sz, limit);
        reflect_player(actor, 4);
    }
    flags = player_wall_hits.mask;
    if (flags & 0x20)
    {
        reflect_player(actor, 5);
        if ((flags & 6) != 6)
            return;
        actor->vehicle.heading = ((sint32)(((sint32)(0 - (uint32)sz) >> 8) * ((65536 - impact_scale & 65535) >> 8)) >> 8) * (uint32)(limit >> 8) + actor->vehicle.heading;
        return;
    }
    if (flags & 0x80)
    {
        reflect_player(actor, 7);
        if ((flags & 9) != 9)
            return;
        actor->vehicle.heading = ((sint32)((sz >> 8) * ((65536 - impact_scale & 65535) >> 8)) >> 8) * (uint32)(limit >> 8) + actor->vehicle.heading;
        return;
    }
    if ((flags & 12) == 12)
        goto reflect_side;
    if ((flags & 3) != 3)
    {
        turn_at_corner(actor, 1, 0, sz, limit);
        turn_at_corner(actor, 2, 1, -sz, limit);
        turn_at_corner(actor, 4, 2, sx, limit);
        turn_at_corner(actor, 8, 3, 0 - sx, limit);
        return;
    }
reflect_front:
    reflect_player(actor, 0);
    reflect_player(actor, 1);
    return;
reflect_side:
    reflect_player(actor, 2);
    reflect_player(actor, 3);
}

static sint32 motion_divide(uint32 n, uint32 d)
{
    if (!d)
    {
        xport_mips_break(7);
        return 0;
    }
    if (d == 0xFFFFFFFF && n == 0x80000000)
    {
        xport_mips_break(6);
        return 0;
    }
    return (sint32)n / (sint32)d;
}

static sint32 wrap_multiply(sint32 a, sint32 b)
{
    return a * (uint32)b;
}

static sint32 wrap_add(sint32 lhs, sint32 rhs)
{
    return lhs + (uint32)rhs;
}

static sint32 wrap_subtract(sint32 lhs, sint32 rhs)
{
    return lhs - (uint32)rhs;
}

static sint32 motion_mag(sint32 val)
{
    return val < 0 ? (sint32)(0u - val) : val;
}

static sint32 limit_force(sint32 val, sint32 limit)
{
    if (val > limit)
        val = limit;
    if (val < wrap_subtract(0, limit))
        val = wrap_subtract(0, limit);
    return val;
}

void integrate_player_motion(ACTOR *actor)
{
    const COLLISION_SHAPE *model;
    FUNCTION_MARKER(0x80025924, "1.EXE");

    uint32 tick = frame_ticks << 16;
    sint32 step;
    sint32 speed = actor->vehicle.speed, quarter = speed >> 2, steer = 0, pitch = 0, roll = 0;
    sint32 cos_heading, sin_heading, cos_steer, sin_steer, sin_front, sin_rear, slope, energy, front_load, rear_load, transfer, front_total, rear_total;
    sint32 front_drag, rear_drag, front_lateral, rear_lateral, front_limit, rear_limit, front_brake = 0, rear_brake = 0, fx = 0, fz = 0, rx = 0, rz = 0;
    sint32 damping, coefficient, front_grip, rear_grip, old_x, old_z, x, z, y, yaw, angle;
    uint32 kind = actor->mission_role, i;
    if (kind < 4)
        steer = (sint16)actor->vehicle.steering;
    step = motion_divide(tick, (sint32)simulation_rate / 5);
    cos_heading = 16 * game_cosine[(uint32)actor->vehicle.yaw & 4095];
    sin_heading = 16 * game_sine[(uint32)actor->vehicle.yaw & 4095];
    cos_steer = 16 * game_cosine[(uint32)actor->vehicle.yaw + steer & 4095];
    sin_steer = 16 * game_sine[(uint32)actor->vehicle.yaw + steer & 4095];
    sin_front = game_sine[(uint16)actor->vehicle.slip[0] & 4095];
    sin_rear = game_sine[(uint16)actor->vehicle.slip[1] & 4095];
    if ((!kind || kind == 3 || kind == 6 || kind == 12 || kind == 9) && !actor->suspension.contacts)
    {
        pitch = (sint16)actor->vehicle.ground_angles.x;
        roll = (sint16)actor->vehicle.ground_angles.z;
        if (motion_mag(pitch) >= 64)
            pitch = pitch < 0 ? -64 : 64;
        if (motion_mag(roll) >= 64)
            roll = roll < 0 ? -64 : 64;
    }
    old_x = actor->vehicle.dx;
    old_z = actor->vehicle.dz;
    update_braking(actor);
    slope = wrap_multiply(game_cosine[(uint32)pitch & 4095] >> 4, game_cosine[(uint32)roll & 4095] >> 4);
    speed = actor->vehicle.speed;
    energy = wrap_multiply(wrap_multiply(589, speed >> 8) >> 16, speed >> 8) >> 1;
    front_load = actor->vehicle.front;
    uint32 wheelbase = actor->vehicle.wheelbase;
    front_load = motion_divide(wrap_multiply(energy, front_load), wheelbase);
    rear_load = motion_divide(wrap_multiply(energy, actor->vehicle.rear), wheelbase);
    model = scaled_col_shape(col_shape_id(actor->draw.model));
    transfer = motion_divide(wrap_multiply(model->height >> 1, actor->vehicle.longitudinal), wheelbase);
    front_total = wrap_add(motion_divide(wrap_multiply(wrap_multiply(slope >> 8, 2511), actor->vehicle.front), wheelbase), wrap_add(transfer, rear_load));
    rear_total = wrap_add(motion_divide(wrap_multiply(wrap_multiply(slope >> 8, 2511), actor->vehicle.rear), wheelbase), wrap_subtract(front_load, transfer));
    sint32 brake_force = actor->vehicle.brake;
    front_drag = wrap_add(wrap_multiply(15, front_total >> 8), brake_force);
    rear_drag = wrap_add(wrap_multiply(15, rear_total >> 8), brake_force);
    sint32 tire_idx = time_trial.active ? 1 : (sint16)equipped_tires();
    static const sint32 tire_grip[3] = {39321, 52428, 65536};
    static const sint32 surface_grip[10] = {85196, 42598, 55705, 45875, 52428, 45875, 65536, 58982, 49152, 52428};
    XASSERT((uint32)tire_idx < 3);
    if ((uint32)tire_idx >= 3)
        abort();
    coefficient = tire_grip[tire_idx] >> 8;
    int forced = actor->vehicle.surface_ticks > 0 && (sint32)actor->vehicle.speed >= 16385;
    sint32 grip[4];
    for (i = 0; i < 4; ++i)
    {
        uint8 material = player_ground.material[i];
        grip[i] = forced && actor->vehicle.surface_wheel[i] ? 8192 : surface_grip[material < 10 ? material : 0];
    }
    front_grip = (grip[0] + grip[1]) / 2;
    rear_grip = (grip[2] + grip[3]) / 2;
    damping = wrap_multiply(wrap_multiply(rear_grip >> 8, coefficient) >> 8, rear_total >> 8);
    rear_lateral = wrap_multiply(sin_rear >> 4, damping >> 8);
    rear_limit = motion_mag(wrap_multiply(game_cosine[(uint16)actor->vehicle.slip[1] & 4095] >> 4, damping >> 8));
    sint32 front_damping = wrap_multiply(wrap_multiply(front_grip >> 8, coefficient) >> 8, front_total >> 8) >> 8;
    front_lateral = wrap_multiply(sin_front >> 4, front_damping);
    front_limit = motion_mag(wrap_multiply(game_cosine[(uint16)actor->vehicle.slip[0] & 4095] >> 4, front_damping));
    if (actor->vehicle.surface_ticks <= 0)
    {
        actor->vehicle.surface_ticks = (uint16)0;
        for (i = 0; i < 4; ++i)
        {
            actor->vehicle.surface_wheel[i] = 0;
        }
    }
    else
        actor->vehicle.surface_ticks = (uint16)(actor->vehicle.surface_ticks - (uint16)frame_ticks);
    if (game_cosine[(uint16)actor->vehicle.slip[0] & 4095] >= 0)
        front_drag = wrap_subtract(0, front_drag);
    if (game_cosine[(uint16)actor->vehicle.slip[1] & 4095] >= 0)
        rear_drag = wrap_subtract(0, rear_drag);
    if (!actor->vehicle.brake)
    {
        sint32 distribution = actor->vehicle.grip;
        sint32 drive_force = wrap_add(wrap_multiply(wrap_multiply(2511, slope >> 8) >> 8, game_sine[(uint32)pitch & 4095] >> 4), actor->vehicle.drive) >> 8;
        front_brake = wrap_multiply(distribution >> 8, drive_force);
        rear_brake = wrap_multiply(wrap_subtract(65536, distribution) >> 8, drive_force);
        if (motion_mag(front_brake) < 3000)
            front_brake = 0;
        if (motion_mag(rear_brake) < 3000)
            rear_brake = 0;
    }
    front_brake = limit_force(front_brake, front_limit);
    rear_brake = limit_force(rear_brake, rear_limit);
    if (actor->mission_role == 15)
    {
        front_brake = 0;
        front_lateral = 0;
        front_drag = 0;
        rear_brake = 0;
        rear_lateral = 0;
        rear_drag = 0;
    }
    if ((sint32)actor->vehicle.speed <= 0x3FFFF)
    {
        rear_lateral = wrap_multiply(quarter >> 8, rear_lateral >> 8);
        front_lateral = wrap_multiply(quarter >> 8, front_lateral >> 8);
        front_drag = wrap_multiply(quarter >> 8, front_drag >> 8);
        rear_drag = wrap_multiply(quarter >> 8, rear_drag >> 8);
    }
    if (actor->vehicle.contact)
    {
        front_brake = 0;
        rear_brake = 0;
        actor->vehicle.yaw_rate = !actor->vehicle.brake && actor->draw.model == scene_model_id(13) ? 32 * (uint32)(sint16)actor->vehicle.steering : 0;
        if (player_wall_hits.mask)
        {
            uint32 sound;
            speed = actor->vehicle.speed;
            sound = speed > 1820400 ? 25 : speed > 1456320 ? 23 : speed > 910200 ? 48 : 0;
            if (sound)
                sound_play(sound, 2048, 128, NULL);
            turn_after_wall_hit(actor, 0x4000, 4096);
        }
        if (player_object_hits.mask)
            turn_after_vehicle_hit(actor, 0x4000, 0x1000);
        if (player_wall_hits.mask || player_object_hits.mask)
        {
            uint32 impact_impulse = wrap_multiply((sint32)(0x10000 - impact_scale) >> 8, (sint32)actor->vehicle.speed >> 8);
            actor->vehicle.impulse_ticks = (uint16)0;
            actor->vehicle.impulse = (uint16)(impact_impulse >> 16);
        }
    }
    else
    {
        rx = wrap_add(wrap_multiply(rear_lateral >> 8, cos_steer >> 8), wrap_multiply(wrap_add(rear_brake, rear_drag) >> 8, sin_steer >> 8));
        rz = wrap_subtract(wrap_multiply(wrap_add(rear_brake, rear_drag) >> 8, cos_steer >> 8), wrap_multiply(rear_lateral >> 8, sin_steer >> 8));
        fx = wrap_add(wrap_multiply(front_lateral >> 8, cos_heading >> 8), wrap_multiply(wrap_add(front_brake, front_drag) >> 8, sin_heading >> 8));
        fz = wrap_subtract(wrap_multiply(wrap_add(front_brake, front_drag) >> 8, cos_heading >> 8), wrap_multiply(front_lateral >> 8, sin_heading >> 8));
        actor->vehicle.dx = actor->vehicle.dx + wrap_multiply(wrap_add(rx, fx) >> 8, step >> 8);
        actor->vehicle.dz = actor->vehicle.dz + wrap_multiply(wrap_add(rz, fz) >> 8, step >> 8);
    }
    if ((sint32)actor->vehicle.speed >= 0x4000 || wrap_add(motion_mag(rear_drag), motion_mag(front_drag)) < wrap_add(motion_mag(front_brake), motion_mag(rear_brake)))
    {
        uint32 yaw_torque = wrap_subtract(wrap_multiply(wrap_subtract(wrap_multiply(rx >> 8, cos_heading >> 8), wrap_multiply(rz >> 8, sin_heading >> 8)), actor->vehicle.front), wrap_multiply(wrap_subtract(wrap_multiply(fx >> 8, cos_heading >> 8), wrap_multiply(fz >> 8, sin_heading >> 8)), actor->vehicle.rear));
        yaw = wrap_multiply(motion_divide(yaw_torque, actor->vehicle.inertia) >> 8, step >> 8) >> 1;
        yaw = wrap_add(yaw, actor->vehicle.yaw_rate);
        actor->vehicle.yaw_rate = yaw;
        if (!actor->vehicle.drive && !actor->vehicle.brake)
        {
            if (yaw > 20000)
                actor->vehicle.yaw_rate = 20000;
            if (yaw < -20000)
                actor->vehicle.yaw_rate = -20000;
        }
    }
    else
    {
        actor->vehicle.yaw_rate = !actor->vehicle.brake && actor->draw.model == scene_model_id(13) ? 32 * (uint32)(sint16)actor->vehicle.steering : 0;
        actor->vehicle.dx = 0;
        actor->vehicle.dz = 0;
    }
    angle = wrap_add(wrap_multiply((sint32)actor->vehicle.yaw_rate >> 8, step >> 8), actor->vehicle.heading);
    actor->vehicle.heading = angle;
    if (angle > 205886)
        actor->vehicle.heading = wrap_subtract(angle, 411775);
    angle = actor->vehicle.heading;
    if (angle < -205887)
        actor->vehicle.heading = wrap_add(angle, 411775);
    sint32 front_turn_speed = motion_divide(wrap_multiply(actor->vehicle.yaw_rate, actor->vehicle.front), 136) >> 8;
    x = wrap_add(wrap_multiply(front_turn_speed, cos_heading >> 8), actor->vehicle.dx) >> 8;
    z = wrap_subtract(actor->vehicle.dz, wrap_multiply(front_turn_speed, sin_heading >> 8)) >> 8;
    actor->vehicle.yaw = (uint16)((163 * actor->vehicle.heading) >> 14);
    actor->vehicle.axle_heading[0] = (uint16)vector_bearing(x, z);
    if (!x && !z)
        actor->vehicle.axle_heading[0] = actor->vehicle.yaw;
    sint32 rear_turn_speed = motion_divide(wrap_multiply(actor->vehicle.yaw_rate, actor->vehicle.rear), 136) >> 8;
    x = wrap_subtract(actor->vehicle.dx, wrap_multiply(rear_turn_speed, cos_heading >> 8)) >> 8;
    z = wrap_add(wrap_multiply(rear_turn_speed, sin_heading >> 8), actor->vehicle.dz) >> 8;
    actor->vehicle.axle_heading[1] = (uint16)vector_bearing(x, z);
    if (!x && !z)
        actor->vehicle.axle_heading[1] = actor->vehicle.yaw;
    actor->vehicle.slip[0] = (uint16)(actor->vehicle.yaw - actor->vehicle.axle_heading[1]);
    actor->vehicle.slip[1] = (uint16)(actor->vehicle.yaw - actor->vehicle.axle_heading[0] + (uint16)steer);
    actor->vehicle.speed = vector_len((sint32)actor->vehicle.dx >> 8, (sint32)actor->vehicle.dz >> 8) << 8;
    actor->vehicle.vel.uz = actor->vehicle.dz;
    actor->vehicle.vel.ux = actor->vehicle.dx;
    z = actor->vehicle.vel.z >> 8;
    actor->vehicle.vel.uz = wrap_multiply(z, game_cosine[(uint32)pitch & 4095] >> 4);
    y = wrap_multiply(z, game_sine[(uint32)pitch & 4095] >> 4);
    actor->vehicle.vel.uy = y;
    x = actor->vehicle.vel.x >> 8;
    actor->vehicle.vel.ux = wrap_subtract(wrap_multiply(x, game_cosine[(uint32)roll & 4095] >> 4), wrap_multiply(y >> 8, game_sine[(uint32)roll & 4095] >> 4));
    actor->vehicle.vel.uy = wrap_add(wrap_multiply(x, game_sine[(uint32)roll & 4095] >> 4), wrap_multiply(y >> 8, game_cosine[(uint32)roll & 4095] >> 4));
    x = ((sint32)(actor->vehicle.dx - old_x)) >> 8;
    z = ((sint32)(actor->vehicle.dz - old_z)) >> 8;
    actor->vehicle.lateral = wrap_subtract(wrap_multiply(x, cos_heading >> 8), wrap_multiply(z, sin_heading >> 8));
    actor->vehicle.longitudinal = 4u * wrap_add(wrap_multiply(x, sin_heading >> 8), wrap_multiply(z, cos_heading >> 8));
    actor->vehicle.origin.ux = actor->vehicle.origin.ux - (wrap_multiply(27, wrap_multiply(actor->vehicle.vel.x >> 8, step >> 8)) >> 16);
    actor->vehicle.origin.uz = actor->vehicle.origin.uz - (wrap_multiply(wrap_multiply(27, actor->vehicle.vel.z >> 8), step >> 8) >> 16);
    if ((sint32)actor->vehicle.speed > 99999)
        player_state.yaw = actor->vehicle.axle_heading[1];
    else
    {
        actor->vehicle.longitudinal = wrap_multiply(quarter >> 10, (sint32)actor->vehicle.longitudinal >> 8);
        actor->vehicle.lateral = wrap_multiply(quarter >> 10, (sint32)actor->vehicle.lateral >> 8);
        player_state.yaw = actor->vehicle.yaw;
    }
}
