#include <string.h>

#include "game_data.h"
#include "mission.h"
#include "game_random.h"
#include "game_trig.h"
#include "road_network.h"
#include "segment_collision.h"
#include "weapons.h"
#include "psx.h"

static uint32 choose_vehicle_weapon(const VEHICLE_PLAN *plan)
{
    FUNCTION_MARKER(0x8004915C, "1.EXE");
    static const uint8 rear[4][6] = {
        {1, 4, 0, 3, 2, 28},
        {3, 2, 1, 4, 0, 28},
        {4, 2, 3, 0, 1, 28},
        {0, 4, 2, 1, 3, 28},
    };
    static const uint8 front[4][20] = {
        {25, 23, 22, 11, 10, 9,  26, 24, 17, 18, 21, 15, 16, 14, 8,  7,  20, 19, 6,  5 },
        {9,  8,  15, 14, 16, 18, 19, 21, 20, 7,  6,  5,  10, 22, 24, 26, 25, 23, 17, 11},
        {20, 21, 7,  19, 6,  18, 5,  16, 10, 14, 22, 15, 24, 8,  26, 25, 9,  11, 23, 17},
        {5,  6,  19, 20, 7,  8,  14, 16, 15, 21, 18, 17, 24, 26, 9,  10, 11, 22, 23, 25},
    };
    static const uint8 frequency[32] = {65, 67, 67, 67, 91, 19, 27, 29, 25, 25, 47, 47, 27, 27, 29, 29, 31, 47, 41, 39, 31, 57, 27, 31, 47, 37, 57, 57, 57, 57, 57, 57};
    ACTOR *actor = plan->actor;
    int limit = !actor->team && demo_mode ? 10 : 5;
    if (vector_len(actor->speed_x, actor->speed_z) < 4096 && (limit < (sint8)actor->ai.shots || actor->ai.retreat && limit < 10))
    {
        if ((sint8)actor->ai.cooldown <= 0)
        {
            actor->ai.mode = actor->ai.mode ? 8 : 16;
            actor->ai.cooldown = (uint8)(game_random() % 6 + 1);
        }
        if ((sint16)actor->ai.initial_health / 2 < (sint16)actor->health)
            actor->ai.retreat = 0;
        return 0;
    }
    actor->ai.retreat = 0;
    if (!(uint16)seg_clear_path(&actor->draw.pos, &plan->target->draw.pos, 0))
        return 0;
    int angle = plan->angle < 0 ? -plan->angle : plan->angle;
    const uint8 *order;
    int count;
    if (angle < 1949 || actor->vehicle_type == 22 || actor->vehicle_type == 8 || actor->vehicle_type == 9)
    {
        if (angle >= 100)
            return 0;
        order = front[angle / 25];
        count = 20;
    }
    else
    {
        order = rear[(2048 - angle) / 25];
        count = 6;
    }
    for (int i = 0; i < count; ++i)
    {
        uint8 idx = order[i];
        if (actor->ai.weapons & 1u << idx && game_random() % frequency[idx] == 0)
        {
            ++actor->ai.shots;
            return idx + 1;
        }
    }
    return 0;
}

static void clear_vehicle_route(ACTOR *actor)
{
    if (actor->ai.mode - 16u >= 2 && (uint32)actor->ai.mode != 13 && (sint8)actor->ai.cooldown <= 0 && (uint32)actor->ai.mode != 18 && (uint32)actor->ai.mode != 29)
        actor->ai.mode = 0;
    route_node(actor->ai.nodes[0])->flags &= ~0x200;
    route_node(actor->ai.nodes[1])->flags &= ~0x200;
}

static uint32 distance_to(const ACTOR *actor, const WORLD_VECTOR *point)
{
    return vector_len(point->ux - actor->draw.pos.ux, point->uz - actor->draw.pos.uz);
}

static uint32 bearing_to(const ACTOR *actor, const WORLD_VECTOR *point)
{
    return vector_bearing(point->ux - actor->draw.pos.ux, point->uz - actor->draw.pos.uz);
}

static sint16 aim_delta(uint32 difference)
{
    difference &= 4095;
    return difference > 2048 ? (sint16)(difference - 4096) : (sint16)difference;
}

static void attack_vehicle(VEHICLE_PLAN *plan)
{
    ACTOR *actor = plan->actor, *target = plan->target;
    uint32 choice = choose_vehicle_weapon(plan);
    if (!choice)
        return;
    if (actor->visibility >= 4)
        fire_weapon(actor, choice - 1);
    else if (target != mission_targets.player && !actor->visibility && !target->visibility)
    {
        uint32 damage = apply_weapon_damage(&target->armor, choice - 1);
        target->health = (uint16)(target->health - damage);
        if ((sint16)target->health <= 0)
        {
            target->health = 0;
            detach_mission_vehicle(target);
            queue_message(actor->events[1], actor->mission_id, 1);
            target->update = retire_mission_vehicle;
        }
    }
}

void plan_vehicle_motion(ACTOR *actor, WORLD_VECTOR *prev, int ground)
{
    FUNCTION_MARKER(0x8004BC94, "1.EXE");
    VEHICLE_PLAN plan = {.actor = actor, .prev = prev, .ground = ground};
    if (!mission_actor(actor->ai.target)->mission_active)
        actor->ai.target = 0;
    ACTOR *target = mission_actor(actor->ai.target), *candidate;
    plan.target = target;
    plan.distance = distance_to(actor, &target->draw.pos);
    uint32 base = (sint32)plan.distance < 2048 && !actor->ai.route && actor->vehicle_type == 7 ? (uint16)actor->ai.turret : (uint16)actor->ai.yaw;
    uint32 heading = bearing_to(actor, &target->draw.pos);
    plan.angle = aim_delta(heading - base);
    if (actor->ai.route)
    {
        actor->ai.shots = actor->ai.cooldown = 0;
        candidate = nearest_opponent(actor, 0x4000);
        if (candidate)
        {
            plan.target = target = candidate;
            plan.distance = distance_to(actor, &target->draw.pos);
            heading = bearing_to(actor, &target->draw.pos);
            plan.angle = aim_delta(heading - base);
        }
        if (actor->ai.behavior != 6)
            follow_mission_route(&plan);
        if (actor->ai.mode == 11)
            return;
    }
    int nearby;
    switch (actor->ai.behavior)
    {
        case 0:
            actor->ai.cooldown = actor->ai.shots = 0;
            if (actor->ai.route)
                break;
            plan.desired = target->draw.pos;
            if (!target->health || !actor->ai.target)
            {
                candidate = nearest_opponent(actor, 0x4000);
                if (!candidate)
                {
                    heading = bearing_to(actor, &actor->ai.prev);
                    goto return_home;
                }
                plan.target = target = candidate;
                plan.distance = distance_to(actor, &target->draw.pos);
                heading = bearing_to(actor, &target->draw.pos);
                plan.desired = target->draw.pos;
            }
            if ((sint32)plan.distance < 0x4000 && !vehicle_path_status(&plan, actor->ai.yaw))
                clear_vehicle_route(actor);
            else
            {
            return_home:
                plan.desired = actor->ai.prev;
                plan.distance = distance_to(actor, &actor->ai.prev);
                if ((uint16)seg_clear_path(&plan.desired, &actor->draw.pos, 0))
                    actor->ai.mode = 10;
                else if (!actor->ai.mode || actor->ai.mode == 10)
                    actor->ai.mode = 8;
            }
            plan.angle = aim_delta(heading - base);
            pursue_vehicle_target(&plan);
            break;
        case 1:
            actor->ai.cooldown = actor->ai.shots = 0;
            if (!actor->ai.route)
            {
                actor->ai.mode = 10;
                if (!target->health || !actor->ai.target)
                {
                    candidate = nearest_opponent(actor, 0x4000);
                    if (candidate)
                    {
                        plan.target = target = candidate;
                        plan.angle = aim_delta(bearing_to(actor, &target->draw.pos) - base);
                    }
                }
                plan.distance = distance_to(actor, &actor->ai.prev);
                plan.desired = target->draw.pos;
                pursue_vehicle_target(&plan);
            }
            nearby = distance_to(actor, &plan.target->draw.pos) < 0x4000;
            goto check_target;
        case 2:
        case 3:
            if (actor->ai.route)
                break;
            if (!target->health || !actor->ai.target)
            {
                candidate = nearest_opponent(actor, 0x4000);
                if (candidate)
                {
                    plan.target = target = candidate;
                    plan.distance = distance_to(actor, &target->draw.pos);
                    heading = bearing_to(actor, &target->draw.pos);
                    plan.angle = aim_delta(heading - base);
                }
                else if (actor->ai.behavior == 2)
                    plan.angle = aim_delta(heading - base);
            }
            plan.desired = target->draw.pos;
            if (actor->ai.behavior == 2 && actor->ai.mode && (sint32)plan.distance < 0x4000 && !vehicle_path_status(&plan, actor->ai.yaw))
                clear_vehicle_route(actor);
            pursue_vehicle_target(&plan);
            break;
        case 4:
        case 5:
            if (actor->ai.behavior == 5)
            {
                target = mission_actor(actor->ai.target);
                if ((sint32)distance_to(actor, &target->draw.pos) >= 6001 || !(uint16)seg_clear_path(&target->draw.pos, &actor->draw.pos, 0))
                    actor->ai.braking = 1;
            }
            if (!actor->ai.route)
                actor->ai.mode = 12;
            return;
        case 6:
            actor->ai.mode = 12;
            return;
        case 7:
        {
            target = mission_actor(actor->ai.target);
            sint32 angle = aim_delta(bearing_to(actor, &target->draw.pos) - (uint16)actor->ai.yaw);
            if (angle < 0)
                angle = -angle;
            actor->ai.pursuit = (sint32)distance_to(actor, &target->draw.pos) < 16385 || angle < 1281 ? 1 : 0xFFFFFFFF;
            if (!actor->ai.route)
                actor->ai.mode = 12;
            return;
        }
        default:
            attack_vehicle(&plan);
            return;
    }
    nearby = (sint32)plan.distance < 0x4000;
check_target:
    if (nearby && plan.target->team != actor->team && plan.target->mission_active)
        attack_vehicle(&plan);
}
