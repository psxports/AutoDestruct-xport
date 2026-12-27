#include <string.h>

#include "mission.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_time.h"
#include "game_trig.h"
#include "guidance.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "sound_voices.h"
#include "psx.h"

static int prepare_vehicle(ACTOR *actor, ACTOR_UPDATE restart)
{
    sint32 state = check_vehicle_objective(actor);
    if (state > 0)
    {
        actor->update = idle_actor;
        return 0;
    }
    if (state < 0)
        actor->update = restart;
    return 1;
}

static void commit_motion(ACTOR *actor, const WORLD_VECTOR *motion)
{
    actor->speed_x = motion->ux;
    actor->speed_z = motion->uz;
    actor->ai.origin = actor->draw.pos;
}

static sint32 vehicle_height(const ACTOR *actor)
{
    return col_shape(col_shape_id(actor->draw.model))->height;
}

static void move_distant_vehicle(ACTOR *actor, WORLD_VECTOR *motion, WORLD_VECTOR *prev, int tank)
{
    if ((uint16)clip_seg_to_map(prev, &actor->draw.pos))
    {
        if (!actor->ai.colliding)
        {
            actor->draw.pos = actor->ai.origin;
            if (tank)
                reverse_vehicle_steering(actor);
            else
            {
                actor->ai.timer = 120;
                actor->ai.turn_sign = (sint8)-actor->ai.turn_sign;
                if (actor->ai.delay > 0)
                    --actor->ai.delay;
            }
        }
        if (tank && actor->ai.delay > 0)
            --actor->ai.delay;
        motion->ux <<= 8;
        motion->uz <<= 8;
        reflect_motion(prev->ux, prev->uz, &motion->ux, &motion->uz);
        motion->ux = motion->x >> 8;
        motion->uz = motion->z >> 8;
    }
    else
        actor->ai.colliding = 0;
    uint32 half = vehicle_height(actor) >> 1;
    WORLD_VECTOR *pos = &actor->draw.pos;
    pos->uy += half;
    uint32 ground = 0 - terrain_height(pos, NULL, NULL, NULL) - half;
    uint32 delta = pos->uy - ground;
    if ((sint32)delta < 0)
        delta = 0 - delta;
    if ((sint32)delta >= 512)
        ground = pos->uy - half;
    pos->uy = ground;
    for (int i = 0; i < 4; ++i)
    {
        WHEEL_CONTACT *wheel = &actor->wheels[i];
        wheel->height[0] = wheel->height[1] = (sint16)ground;
        wheel->surface &= 0xFFF0FFFF;
        wheel->height[2] = (sint16)(ground + half);
    }
    actor->suspension.contacts = actor->suspension.initial = 0;
    actor->suspension.height = (sint16)ground;
    actor->suspension.prev = ground + half;
    sound_stop_loop(&actor->voice);
}

static void steer_skidding_car(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80048D30, "1.EXE");
    WORLD_VECTOR *pos = &actor->draw.pos;
    uint32 dx = actor->ai.goal_x - pos->ux, dz = actor->ai.goal_z - pos->uz;
    vector_bearing(dx, dz);
    uint32 bearing = vector_bearing(dx, dz);
    vector_len(dx, dz);
    uint32 angle = bearing - (uint16)actor->ai.yaw & 4095;
    sint32 difference = angle > 2048 ? (sint32)angle - 4096 : (sint32)angle;
    if (difference >= -20 && difference <= 20)
    {
        actor->ai.yaw = (sint16)(actor->ai.yaw + difference);
        actor->ai.steering = 0;
    }
    else
        actor->ai.yaw = (sint16)(actor->ai.yaw + 20 * (difference >> 31 | 1));
    angle = (uint16)actor->ai.yaw & 4095;
    uint32 acceleration = (actor->ai.turn_sign >> 31 | 1) * (frame_ticks << 4);
    uint32 vx = motion->ux + ((sint32)(acceleration * game_sine[angle]) >> 12);
    uint32 vz = motion->uz + ((sint32)(acceleration * game_cosine[angle]) >> 12);
    bearing = vector_bearing(vx, vz);
    uint32 mag = vector_len(vx, vz);
    mag -= (sint32)mag >> 7;
    if ((sint32)mag < 64)
        mag = 0;
    angle = bearing & 4095;
    motion->ux = (sint32)(mag * game_sine[angle]) >> 12;
    motion->uz = (sint32)(mag * game_cosine[angle]) >> 12;
    uint32 ticks = ((sint16)frame_ticks);
    pos->ux += (sint32)(ticks * vx) >> 8;
    pos->uz += (sint32)(ticks * vz) >> 8;
    actor->ai.braking = 0;
}

static void update_car_tilt(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x8004C8F4, "1.EXE");
    uint32 angle = (uint16)actor->ai.yaw & 4095;
    sint32 dx = (sint32)((motion->ux - actor->speed_x) << 8) >> 8;
    sint32 dz = (sint32)((motion->uz - actor->speed_z) << 8) >> 8;
    sint32 x = game_sine[angle] >> 4;
    sint32 z = game_cosine[angle] >> 4;
    uint32 forward = (sint32)(dx * (uint32)x + dz * (uint32)z) >> 11;
    uint32 lateral = (sint32)(dx * (uint32)z - dz * (uint32)x) >> 10;
    if (vector_len(motion->ux, motion->uz) >= 4097)
    {
        forward += game_sine[actor->ai.pitch_phase & 4095] >> 9;
        lateral += game_sine[actor->ai.roll_phase & 4095] >> 9;
    }
    actor->ai.pitch_phase += (uint16)((16128 * (frame_ticks << 8)) >> 16);
    actor->ai.roll_phase += (uint16)((19712 * (frame_ticks << 8)) >> 16);
    actor->ai.pitch = (sint16)approach_angle(actor->ai.pitch, forward, 4);
    actor->ai.roll = (sint16)approach_angle(actor->ai.roll, lateral, 4);
    if (actor->ai.pitch < -60)
        actor->ai.pitch = -60;
    if (actor->ai.pitch > 60)
        actor->ai.pitch = 60;
}

void update_mission_car(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004D184, "1.EXE");
    if (!prepare_vehicle(actor, activate_mission_car))
        return;
    WORLD_VECTOR prev;
    prev = actor->ai.origin;
    plan_vehicle_motion(actor, &prev, 1);
    WORLD_VECTOR motion = {actor->speed_x, 0, actor->speed_z};
    uint32 sum = 0;
    for (int i = 0; i < 4; ++i)
    {
        sum += actor->wheels[i].surface >> 16 & 15;
    }
    if (actor->ai.mode == 12 || actor->visibility >= 4 && sum == 4)
        coast_vehicle(actor, &motion, actor->ai.mode);
    else if (actor->ai.skid_ticks)
        steer_skidding_car(actor, &motion);
    else
        steer_vehicle(actor, &motion);
    if (actor->visibility < 4)
    {
        memset(actor->track_tags, 0, sizeof actor->track_tags);
        move_distant_vehicle(actor, &motion, &prev, 0);
        sound_stop_loop(&actor->skid_voice);
    }
    else
    {
        update_car_tilt(actor, &motion);
        if (resolve_vehicle_motion(actor, &motion, &prev) && vector_len(motion.ux, motion.uz) >= 1281)
            sound_start_loop(actor, &actor->skid_voice, 1000, 56);
        else
            sound_stop_loop(&actor->skid_voice);
        queue_actor_contact(actor, vehicle_height(actor), 2, 1, &prev);
        if (actor->vehicle_type == 12)
            sound_start_loop(actor, &actor->voice, 1000, 42);
        else
            sound_start_loop(actor, &actor->voice, 3000, 11);
    }
    commit_motion(actor, &motion);
    actor->ai.skid_ticks = actor->ai.skid_ticks > 0 ? (sint8)(actor->ai.skid_ticks - (sint16)frame_ticks) : 0;
}

void update_mission_tank(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004EDF0, "1.EXE");
    if (!prepare_vehicle(actor, activate_mission_helicopter))
        return;
    WORLD_VECTOR prev;
    prev = actor->ai.origin;
    plan_vehicle_motion(actor, &prev, 1);
    WORLD_VECTOR motion = {actor->speed_x, 0, actor->speed_z};
    int all_lifted = 1;
    for (int i = 0; i < 4; ++i)
    {
        if (!(actor->wheels[i].surface & 0xF0000))
            all_lifted = 0;
    }
    if (actor->ai.mode == 12 || actor->visibility >= 4 && all_lifted)
        coast_vehicle(actor, &motion, actor->ai.mode);
    else
    {
        actor->ai.turret = (sint16)approach_angle(actor->ai.turret, actor->ai.heading, 20);
        steer_vehicle(actor, &motion);
    }
    if (actor->visibility >= 4)
    {
        resolve_vehicle_motion(actor, &motion, &prev);
        pos_turret(actor);
        queue_actor_contact(actor, vehicle_height(actor), 2, 1, &prev);
        sound_start_loop(actor, &actor->voice, 1536, 52);
    }
    else
        move_distant_vehicle(actor, &motion, &prev, 1);
    commit_motion(actor, &motion);
}

void update_mission_helicopter(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004E954, "1.EXE");
    if (!prepare_vehicle(actor, activate_mission_helicopter))
        return;
    sint16 old_yaw = actor->ai.yaw;
    WORLD_VECTOR prev;
    prev = actor->ai.origin;
    plan_vehicle_motion(actor, &prev, 0);
    WORLD_VECTOR motion = {actor->speed_x, 0, actor->speed_z};
    uint32 ground = terrain_height(&actor->draw.pos, NULL, NULL, NULL);
    if (ground)
    {
        ground = 0 - ground;
        actor->ai.flight_time = 0;
    }
    else
    {
        ground = actor->draw.pos.uy + 1200;
        ++actor->ai.flight_time;
    }
    if ((sint32)actor->ai.flight_time >= 1801)
        explode_mission_vehicle(actor);
    uint32 clearance = vehicle_height(actor) / 2 + actor->draw.pos.uy - ground;
    if ((sint32)clearance < 0)
        clearance = 0 - clearance;
    if (actor->ai.mode == 12)
        coast_vehicle(actor, &motion, 12);
    else if ((sint32)clearance >= 273)
        steer_vehicle(actor, &motion);
    if (actor->ai.behavior == 6)
        adjust_altitude(actor, ground, (uint32)(-vehicle_height(actor) / 2), 1);
    else
        adjust_altitude(actor, ground, 0 - 1200u, 0);
    resolve_helicopter_motion(actor, &motion, &prev);
    if (actor->visibility < 4)
        sound_stop_loop(&actor->voice);
    else
    {
        pos_rotors(actor, old_yaw);
        queue_actor_contact(actor, vehicle_height(actor), 2, 1, &prev);
        sound_start_loop(actor, &actor->voice, 1024, 18);
    }
    commit_motion(actor, &motion);
}

void update_mission_walker(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004E244, "1.EXE");
    if (!prepare_vehicle(actor, activate_mission_walker))
        return;
    animate_mission_walker(actor);
    plan_vehicle_motion(actor, NULL, 0);
    WORLD_VECTOR motion = {actor->speed_x, 0, actor->speed_z};
    if (actor->anim.reaction == 1 || actor->ai.mode == 12)
        coast_vehicle(actor, &motion, actor->ai.mode);
    else if (actor->anim.reaction != 2)
        steer_walker(actor, &motion);
    if (actor->visibility < 4)
        actor->flags &= 0xFD;
    else
    {
        actor->flags |= 2;
        resolve_walker_motion(actor, &motion);
    }
    commit_motion(actor, &motion);
    actor->trigger = 0;
}
