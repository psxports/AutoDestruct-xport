#include "mission.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static sint32 actor_angle_delta(uint32 val)
{
    val &= 0xFFF;
    if (val >= 0x801)
        val |= 0xF000;
    return (sint16)val;
}

static sint32 motion_x(uint32 angle)
{
    return game_sine[angle & 4095];
}

static sint32 motion_z(uint32 angle)
{
    return game_cosine[angle & 4095];
}

static sint32 steering_divide(sint32 n, sint32 d)
{
    if (d == 0)
    {
        xport_mips_break(7);
        return 0;
    }
    if (d == -1 && n == -2147483647 - 1)
    {
        xport_mips_break(6);
        return 0;
    }
    return n / d;
}

static sint32 steering_abs(sint32 val)
{
    return val < 0 ? (sint32)(0u - val) : val;
}

void steer_vehicle(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80047CF0, "1.EXE");
    sint32 speed_limit = actor->ai.max_speed, acceleration_limit = speed_limit >> 6;
    uint32 step;
    uint32 inc_x;
    uint32 inc_z;
    sint32 vel_z;
    sint32 base;
    uint32 desired;
    sint32 turn;
    sint32 heading_delta;
    sint32 difference;
    sint32 speed;
    sint32 attenuation;
    sint32 limit;
    sint32 steering;
    sint32 energy;
    sint32 thrust = 0;
    uint32 drag = 0;
    uint32 tick;
    sint32 divisor;
    uint32 heading;
    uint32 x;
    uint32 z;
    uint32 motion_heading;
    sint32 slip_angle;
    sint32 mag;
    sint32 retained_speed;
    if (actor->ai.behavior == 7 && actor->ai.pursuit == 0xffffffff)
        speed_limit >>= 1;
    base = speed_limit;
    if (actor->ai.turn_sign < 0)
    {
        speed_limit = base >> 3;
        acceleration_limit = base >> 9;
    }
    desired = vector_bearing(actor->ai.goal_x - actor->draw.pos.ux, actor->ai.goal_z - actor->draw.pos.uz);
    heading = (uint16)actor->ai.yaw;
    turn = actor_angle_delta(desired - heading);
    heading_delta = actor_angle_delta(desired - (uint16)actor->ai.heading);
    difference = steering_abs(actor_angle_delta((uint16)actor->ai.heading - heading));
    if (difference >= 129)
        base = 20000;
    speed = vector_len(motion->ux, motion->uz);
    attenuation = 2048 - ((((sint32)(((sint64)-1240768329 * (difference << 8)) >> 32) + (difference << 8)) >> 7) - ((difference << 8) >> 31));
    if (attenuation & 0x8000)
        attenuation = 0;
    limit = (sint32)(base * (uint32)(sint16)attenuation) >> 11;
    if (limit < 12000)
        limit = 12000;
    actor->ai.steering = (sint16)(actor->ai.steering + (actor->ai.mode == 10 ? turn >> 2 : (sint32)((uint32)(speed >> 8) * (uint32)turn) >> 5));
    steering = actor->ai.steering;
    if (steering_abs(turn) < 1024 && steering_abs(heading_delta) < 1024 && actor->ai.turning == 0)
    {
        if (steering_abs(steering / 3) >> 6 >= 21)
            actor->ai.steering = (sint16)(3840 * (steering >> 15 | 1));
        energy = (sint32)((speed >> 4) * (uint32)(speed >> 4)) >> 8;
    }
    else
    {
        if (steering_abs(steering / 3) >> 6 >= 51)
            actor->ai.steering = (sint16)(9600 * (steering >> 15 | 1));
        actor->ai.turning = 1;
        if (speed >= 18001)
            speed_limit = 18000;
        energy = (sint32)((speed >> 4) * (uint32)(speed >> 4)) >> 10;
        if (steering_abs(turn) < 128 && steering_abs(heading_delta) < 128)
            actor->ai.turning = 0;
    }
    steering = actor->ai.steering;
    if (steering_abs(steering) >> 6 >= steering_abs(turn))
    {
        actor->ai.yaw = (sint16)(actor->ai.yaw + (uint32)turn);
        actor->ai.steering = (sint16)0;
    }
    else
    {
        sint32 yaw_step = (sint16)(steering / 3) >> 6;
        yaw_step = (sint32)(((uint32)yaw_step << 8) * (frame_ticks << 8)) >> 16;
        yaw_step = 60 * (uint32)yaw_step;
        yaw_step = steering_divide(yaw_step, simulation_rate);
        actor->ai.yaw = (sint16)(actor->ai.yaw + (uint32)yaw_step);
    }
    if (limit >= speed)
    {
        heading = vector_bearing(motion->ux, motion->uz);
        sint32 speed_error = (sint32)(speed_limit - (uint32)speed) / 100;
        thrust = (sint32)(speed_error * (uint32)motion_z(heading - actor->ai.yaw)) >> 12;
        if (thrust >= 128)
        {
            if (acceleration_limit < thrust)
                thrust = acceleration_limit;
        }
        else
            thrust = 128;
    }
    else
    {
        sint32 turn_drag = energy * (uint32)motion_x(turn);
        tick = frame_ticks << 8;
        turn_drag = steering_abs(turn_drag) / 8000;
        turn_drag = (sint32)((uint32)turn_drag << 16) >> 8;
        turn_drag = (sint32)(turn_drag * tick) >> 16;
        drag = 60 * (uint32)steering_divide(turn_drag, simulation_rate);
    }
    if (actor->ai.braking)
    {
        thrust = 0;
        drag = steering_abs((uint32)acceleration_limit << 1);
    }
    thrust *= actor->ai.turn_sign * frame_ticks;
    heading = (uint16)actor->ai.yaw & 4095;
    sint32 heading_s = motion_x(heading);
    divisor = simulation_rate;
    inc_x = steering_divide(60 * ((sint32)(thrust * (uint32)heading_s) >> 12), divisor);
    sint32 thrust_z = (sint32)(thrust * (uint32)motion_z(heading)) >> 12;
    inc_z = steering_divide(60 * thrust_z, divisor);
    x = inc_x + motion->ux;
    z = inc_z + motion->uz;
    motion_heading = vector_bearing(x, z);
    heading = (uint16)actor->ai.yaw;
    slip_angle = steering_abs(actor_angle_delta(motion_heading - heading));
    if (slip_angle < 32)
        motion_heading = heading;
    mag = vector_len(x, z) - drag;
    if (steering_abs(turn) < 1024 && slip_angle < 1024 && actor->ai.max_speed >= 8001)
    {
        sint32 slip_drag = energy * (uint32)motion_x(motion_heading - actor->ai.yaw);
        tick = frame_ticks << 8;
        slip_drag = steering_abs(slip_drag / 4400);
        slip_drag = (sint32)((uint32)slip_drag << 16) >> 8;
        slip_drag = (sint32)(slip_drag * tick) >> 16;
        retained_speed = mag - 60 * (uint32)steering_divide(slip_drag, simulation_rate) - (mag >> 8);
    }
    else
    {
        sint32 slip_s = motion_x(motion_heading - actor->ai.yaw);
        tick = frame_ticks << 8;
        sint32 slide_drag = steering_abs((sint32)(energy * (uint32)slip_s) >> 15);
        slide_drag = (sint32)((uint32)slide_drag << 16) >> 8;
        slide_drag = (sint32)(slide_drag * tick) >> 16;
        retained_speed = mag - 60 * (uint32)steering_divide(slide_drag, simulation_rate) - (mag >> 7);
    }
    if (retained_speed < 64)
        retained_speed = 0;
    if (speed_limit < retained_speed)
        retained_speed = speed_limit;
    uint32 vel_x = (sint32)(retained_speed * (uint32)motion_x(motion_heading)) >> 12;
    motion->ux = vel_x;
    vel_z = retained_speed * (uint32)motion_z(motion_heading);
    step = frame_ticks;
    divisor = simulation_rate;
    inc_x = steering_divide(60 * ((sint32)(x * step) >> 8), divisor);
    inc_z = steering_divide(60 * ((sint32)(z * step) >> 8), divisor);
    motion->uz = vel_z >> 12;
    actor->draw.pos.ux += inc_x;
    actor->draw.pos.uz += inc_z;
    actor->ai.braking = 0;
}

void steer_walker(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x800487C0, "1.EXE");
    sint32 speed_limit = actor->ai.max_speed, acceleration_limit = speed_limit >> 6;
    sint16 turn_limit;
    uint32 len, minimum, heading, cur, acceleration;
    uint32 brake = 0;
    uint32 force;
    uint32 idx;
    uint32 x;
    uint32 z;
    uint32 next_yaw;
    sint32 product_z;
    uint32 travel_x;
    uint32 travel_z;
    uint32 tick;
    sint32 yaw_delta, heading_delta, yaw_error, heading_error, divisor, speed, penalty;
    len = vector_len(motion->ux, motion->uz);
    minimum = (sint32)((frame_ticks << 16) << 5) >> 16;
    minimum = steering_divide(60 * minimum, simulation_rate);
    len >>= 6;
    turn_limit = (sint16)len;
    if ((sint16)len < (sint32)minimum)
        turn_limit = (sint16)minimum;
    heading = vector_bearing(actor->ai.goal_x - actor->draw.pos.ux, actor->ai.goal_z - actor->draw.pos.uz);
    cur = (uint16)actor->ai.yaw;
    yaw_delta = actor_angle_delta(heading - cur);
    heading_delta = actor_angle_delta(heading - (uint16)actor->ai.heading);
    yaw_error = yaw_delta < 0 ? -yaw_delta : yaw_delta;
    heading_error = heading_delta < 0 ? -heading_delta : heading_delta;
    if (turn_limit >= yaw_error)
        next_yaw = cur + yaw_delta;
    else
        next_yaw = cur + (yaw_delta >> 31 | 1) * (uint32)turn_limit;
    actor->ai.yaw = (sint16)next_yaw;
    if (yaw_error < 1024 && heading_error < 1024 && !actor->ai.turning)
    {
        acceleration = (speed_limit - vector_len(actor->speed_x, actor->speed_z)) >> 7;
        if ((sint32)acceleration < 8)
            acceleration = 8;
        else if (acceleration_limit < (sint32)acceleration)
            acceleration = acceleration_limit;
    }
    else
    {
        actor->ai.turning = 1;
        acceleration = 64;
        if (yaw_error < 128 && heading_error < 128)
            actor->ai.turning = 0;
    }
    if (actor->ai.braking)
    {
        acceleration = 0;
        brake = 12 * acceleration_limit;
    }
    force = actor->ai.turn_sign * frame_ticks * acceleration;
    idx = (uint16)actor->ai.yaw & 0xFFF;
    divisor = simulation_rate;
    x = steering_divide(60 * ((sint32)(force * game_sine[idx]) >> 12), divisor);
    z = steering_divide(60 * ((sint32)(force * game_cosine[idx]) >> 12), divisor);
    x += motion->ux;
    z += motion->uz;
    heading = vector_bearing(x, z);
    uint32 braked_speed = vector_len(x, z) - brake;
    penalty = game_sine[((uint32)(sint16)heading - (uint32)actor->ai.yaw & 0xFFF)];
    if (penalty < 0)
        penalty = -penalty;
    speed = braked_speed - (penalty >> 3);
    if (speed < 64)
        speed = 0;
    if (speed_limit < speed)
        speed = speed_limit;
    idx = heading & 0xFFF;
    motion->ux = (sint32)(speed * (uint32)game_sine[idx]) >> 12;
    product_z = speed * (uint32)game_cosine[idx];
    tick = frame_ticks;
    divisor = simulation_rate;
    travel_x = steering_divide(60 * ((sint32)(x * tick) >> 8), divisor);
    travel_z = steering_divide(60 * ((sint32)(z * tick) >> 8), divisor);
    motion->uz = product_z >> 12;
    actor->draw.pos.ux += travel_x;
    actor->draw.pos.uz += travel_z;
    actor->ai.braking = 0;
}
