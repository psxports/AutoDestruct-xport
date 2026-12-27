#include <stdlib.h>
#include <string.h>

#include "game_data.h"
#include "mission.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "road_network.h"
#include "segment_collision.h"
#include "psx.h"

static uint32 node_x(const ROAD_NODE *node)
{
    return (node->pos & 1023) << 9;
}

static uint32 node_z(const ROAD_NODE *node)
{
    return (node->pos >> 10 & 1023) << 9;
}

static void node_pos(sint16 id, WORLD_VECTOR *pos)
{
    const ROAD_NODE *node = route_node(id);
    pos->ux = node_x(node);
    pos->uy = 0 - (node->pos >> 12 & 0xFF00);
    pos->uz = node_z(node);
}

static sint32 angle_distance(uint32 angle)
{
    angle &= 4095;
    return angle > 2048 ? 4096 - (sint32)angle : (sint32)angle;
}

static sint16 choose_route_node(ACTOR *actor, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80047788, "1.EXE");
    sint16 from = actor->ai.nodes[0], to = actor->ai.nodes[1];
    ROAD_NODE *prev = route_node(from), *cur = route_node(to);
    uint32 distance0 = vector_len(pos->ux - node_x(prev), pos->uz - node_z(prev));
    uint32 distance = vector_len(pos->ux - node_x(cur), pos->uz - node_z(cur));
    uint32 degree = cur->flags & 15;
    if (!degree)
        return to;
    sint16 sel = (sint16)(game_random() % degree);
    sint16 angle = (sint16)vector_bearing(pos->ux - actor->draw.pos.ux, pos->uz - actor->draw.pos.uz);
    if ((sint32)(distance - distance0) >= 513 && (sint8)actor->ai.cooldown <= 0)
        actor->ai.cooldown = 2;
    if ((sint8)actor->ai.cooldown > 0)
        angle = (sint16)(angle + 2048);
    sint32 best = 2048;
    for (uint32 i = 0; i < degree; ++i)
    {
        uint32 candidate = route_neighbor(to, i);
        const ROAD_NODE *node = route_node(candidate);
        uint32 x = node_x(node), z = node_z(node);
        uint32 next = vector_len(pos->ux - x, pos->uz - z);
        sint32 delta = angle_distance(angle - vector_bearing(x - node_x(cur), z - node_z(cur)));
        if (candidate == (uint32)from || !(node->flags & 15))
            continue;
        if (delta < best || (sint32)next < (sint32)distance)
        {
            if (delta < best)
                best = delta;
            sel = (sint16)i;
            distance = next;
        }
    }
    if (actor->ai.route && actor->ai.resume < 0)
    {
        for (uint32 n = 0; n < mission_routes.node_count; ++n)
        {
            uint32 id = 0 - 1u - n;
            const ROAD_NODE *node = route_node(id);
            WORLD_VECTOR point = {node_x(node), actor->draw.pos.uy, node_z(node)};
            uint32 next = vector_len(pos->ux - point.ux, pos->uz - point.uz);
            if ((sint32)next < (sint32)distance && (uint16)seg_clear_path(&point, &actor->draw.pos, 0))
            {
                sel = (sint16)id;
                distance = next;
            }
        }
    }
    if (sel < 0)
        return sel;
    const ROAD_NODE *node = route_node(route_neighbor(to, sel));
    uint32 x = node_x(node), z = node_z(node);
    sint32 delta = angle_distance((uint16)actor->ai.yaw - vector_bearing(x - node_x(cur), z - node_z(cur)));
    if ((vector_len(x, z) < distance || delta >= 769) && (prev->flags & 15) < 3 && !game_random())
    {
        if ((uint16)from < degree)
            sel = from;
    }
    return (sint16)route_neighbor(to, sel);
}

static void approach_node(ACTOR *actor, sint16 id)
{
    FUNCTION_MARKER(0x800494F4, "1.EXE");
    uint32 bias = actor->vehicle_type == 22 ? 0 : 160 * (uint32)mission_data.lane_sign;
    const ROAD_NODE *node = route_node(id);
    uint32 angle = (uint16)actor->ai.heading & 4095;
    uint32 x = game_sine[angle], z = game_cosine[angle];
    actor->ai.goal_x = node_x(node) + ((sint32)(bias * z - 466 * x) >> 12);
    actor->ai.goal_z = node_z(node) + ((sint32)((0 - bias) * x - 466 * z) >> 12);
}

static void leave_node(ACTOR *actor)
{
    FUNCTION_MARKER(0x80049648, "1.EXE");
    sint32 bias = 0;
    if (actor->vehicle_type != 22 && actor->vehicle_type - 8u >= 2)
        bias = 160 * mission_data.lane_sign;
    const ROAD_NODE *from = route_node(actor->ai.nodes[0]);
    actor->ai.goal_x = node_x(from);
    actor->ai.goal_z = node_z(from);
    if (actor->ai.nodes[0] == actor->ai.nodes[1])
        return;
    const ROAD_NODE *to = route_node(actor->ai.nodes[1]);
    uint32 angle = vector_bearing((node_x(to) >> 9) - (node_x(from) >> 9), (node_z(to) >> 9) - (node_z(from) >> 9)) & 4095;
    actor->ai.heading = (sint16)angle;
    uint32 x = game_sine[angle], z = game_cosine[angle];
    actor->ai.goal_x += (sint32)(466 * x + bias * z) >> 12;
    actor->ai.goal_z += (sint32)(466 * z - bias * x) >> 12;
}

static void advance_if_near(ACTOR *actor)
{
    FUNCTION_MARKER(0x80049814, "1.EXE");
    static const uint8 next_mode[] = {0, 1, 5, 6, 4, 5, 6, 4, 8, 9, 10, 11, 12, 5, 8, 15, 16, 17, 18, 19, 23, 24, 22, 23, 24, 22, 26, 23, 28, 29};
    sint32 distance = vector_len(actor->ai.goal_x - actor->draw.pos.ux, actor->ai.goal_z - actor->draw.pos.uz);
    uint32 limit = (vector_len(actor->speed_x, actor->speed_z) * frame_ticks) >> 4;
    if (limit < 256)
        limit = 256;
    if (limit > 2048)
        limit = 2048;
    uint8 mode = actor->ai.mode;
    if (mode == 2 || mode == 13)
        limit += 1280;
    if (distance < (sint32)limit)
    {
        XASSERT(mode < sizeof next_mode);
        if (mode >= sizeof next_mode)
            abort();
        actor->ai.mode = next_mode[mode];
    }
}

static int avoids_water(ACTOR *actor, sint16 heading)
{
    FUNCTION_MARKER(0x800498D4, "1.EXE");
    if (actor->vehicle_type - 8u < 2)
        return 1;
    uint32 dir = heading + (actor->ai.turn_sign < 0 ? 2048 : 0);
    for (int i = -16; i <= 16; i += 32)
    {
        uint32 angle = dir + i & 4095;
        WORLD_VECTOR point = {actor->draw.pos.ux + game_sine[angle] / 3, actor->draw.pos.uy - 400, actor->draw.pos.uz + game_cosine[angle] / 3};
        if (map_probe_enabled(80 * (point.z >> 12) + (point.x >> 12)))
        {
            uint16 tag = 0;
            terrain_height(&point, NULL, &tag, NULL);
            if (tag == 6)
                return 0;
        }
    }
    return 1;
}

int vehicle_path_status(VEHICLE_PLAN *plan, sint16 heading)
{
    FUNCTION_MARKER(0x80049AC0, "1.EXE");
    ACTOR *actor = plan->actor;
    if (actor->vehicle_type == 22)
    {
        if (!(uint16)seg_clear_path(&actor->draw.pos, &plan->desired, 0))
            return 1;
    }
    else
    {
        const COLLISION_SHAPE *model = col_shape(col_shape_id(actor->draw.model));
        for (int i = 0; i < 2; ++i)
        {
            const SHORT_POINT *a = &model->corners[i], *b = &model->corners[3 - i];
            SHORT_POINT offset = {
                {(sint16)(19 * (a->x + b->x) / 40), 0, (sint16)(19 * (a->z + b->z) / 40), 0}
            };
            WORLD_VECTOR point;
            point = actor->draw.pos;
            transform_add_offset(&actor->draw.rot, &point, &offset);
            if (!(uint16)seg_clear_path(&point, &plan->desired, 0))
                return 1;
        }
    }
    return avoids_water(actor, heading) ? 0 : 2;
}

static void restore_route_pos(VEHICLE_PLAN *plan, const WORLD_VECTOR *point)
{
    ACTOR *actor = plan->actor;
    actor->draw.pos = *point;
    actor->ai.origin = *point;
    if (plan->prev)
    {
        plan->prev->ux = point->ux;
        plan->prev->uy = point->uz;
        plan->prev->uz = point->uy;
    }
}

static int relocate_to_road(VEHICLE_PLAN *plan)
{
    FUNCTION_MARKER(0x80049D98, "1.EXE");
    ACTOR *actor = plan->actor;
    actor->ai.steering = 0;
    actor->ai.braking = 1;
    WORLD_VECTOR point;
    for (int i = 0; i < 10 && (uint32)actor->ai.route_idx < roads.node_count; ++i)
    {
        node_pos(actor->ai.route_idx, &point);
        uint32 distance = vector_len(actor->draw.pos.ux - point.ux, actor->draw.pos.uz - point.uz);
        if ((sint32)distance < (sint32)actor->ai.pursuit)
        {
            actor->ai.pursuit = distance;
            actor->ai.delay = actor->ai.route_idx;
        }
        ++actor->ai.route_idx;
    }
    if ((uint32)actor->ai.route_idx < roads.node_count)
        return 0;
    node_pos(actor->ai.delay, &point);
    restore_route_pos(plan, &point);
    actor->ai.braking = 0;
    actor->ai.turn_sign = 1;
    actor->ai.failures = 0;
    return 1;
}

static void scan_visible_roads(VEHICLE_PLAN *plan)
{
    FUNCTION_MARKER(0x80049FBC, "1.EXE");
    ACTOR *actor = plan->actor;
    for (int i = 0; i < 20 && (uint32)actor->ai.route_idx < roads.node_count; ++i)
    {
        const ROAD_NODE *node = route_node(actor->ai.route_idx);
        plan->desired.ux = node_x(node);
        plan->desired.uz = node_z(node);
        uint32 dx = actor->draw.pos.ux - node_x(node), dz = actor->draw.pos.uz - node_z(node);
        uint32 distance = vector_len(dx, dz);
        if ((sint32)distance < (sint32)actor->ai.pursuit)
        {
            plan->desired.uy = 0 - (node->pos >> 12 & 0xFF00);
            if (!vehicle_path_status(plan, (sint16)vector_bearing(0 - dx, 0 - dz)))
            {
                actor->ai.pursuit = distance;
                actor->ai.delay = actor->ai.route_idx;
            }
        }
        ++actor->ai.route_idx;
    }
    actor->ai.steering = 0;
    actor->ai.braking = 1;
    actor->ai.turn_sign = 1;
    actor->ai.timer = 0;
}

static void reserve_next_node(VEHICLE_PLAN *plan, uint8 mode)
{
    ACTOR *actor = plan->actor;
    if (plan->ground)
        route_node(actor->ai.nodes[1])->flags |= 512;
    actor->ai.saved_node = actor->ai.nodes[1];
    actor->ai.delay = 5;
    actor->ai.braking = 0;
    actor->ai.mode = mode;
    FUNCTION_MARKER(0x80044F50, "1.EXE");
    actor->ai.retries = actor->ai.failures ? (uint16)(actor->ai.retries + 1) : 0;
    actor->ai.failures = 0;
}

static void start_road_search(ACTOR *actor, uint8 mode)
{
    actor->ai.route_idx = 0;
    actor->ai.pursuit = 40960;
    actor->ai.delay = -1;
    actor->ai.mode = mode;
}

static sint16 node_heading(ACTOR *actor)
{
    const ROAD_NODE *point = route_node(actor->ai.nodes[0]);
    return (sint16)(vector_bearing(node_x(point) - actor->draw.pos.ux, node_z(point) - actor->draw.pos.uz) & 4095);
}

static void start_road_leg(ACTOR *actor, const WORLD_VECTOR *goal, uint8 mode)
{
    actor->ai.nodes[0] = actor->ai.nodes[1] = actor->ai.delay;
    actor->ai.nodes[1] = choose_route_node(actor, goal);
    actor->ai.heading = node_heading(actor);
    approach_node(actor, actor->ai.nodes[0]);
    actor->ai.braking = 0;
    actor->ai.saved_node = actor->ai.nodes[1];
    actor->ai.delay = 5;
    actor->ai.turn_sign = 1;
    actor->ai.timer = 0;
    actor->ai.mode = mode;
}

static void advance_road_leg(ACTOR *actor, const WORLD_VECTOR *goal)
{
    approach_node(actor, actor->ai.nodes[1]);
    route_node(actor->ai.nodes[0])->flags &= ~512;
    sint16 next = choose_route_node(actor, goal);
    actor->ai.nodes[0] = actor->ai.nodes[1];
    actor->ai.nodes[1] = next;
}

void pursue_vehicle_target(VEHICLE_PLAN *plan)
{
    FUNCTION_MARKER(0x8004A17C, "1.EXE");
    ACTOR *actor = plan->actor;
    sint32 distance = plan->distance;
    switch (actor->ai.mode)
    {
        case 0:
        {
            WORLD_VECTOR approach_pos;
            approach_pos = plan->desired;
            actor->ai.braking = 0;
            int flying = actor->vehicle_type == 8 || actor->vehicle_type == 9;
            if (distance < (flying ? 4096 : 3072))
            {
                if (distance < (flying ? 3072 : 2048))
                    actor->ai.turn_sign = -1;
                else
                {
                    actor->ai.braking = 1;
                    actor->ai.turn_sign = 1;
                }
            }
            else
            {
                const SHORT_POINT offset = {
                    {0, 0, 1536, 0}
                };
                actor->ai.turn_sign = 1;
                transform_add_offset(&plan->target->draw.rot, &approach_pos, &offset);
            }
            actor->ai.goal_x = approach_pos.ux;
            actor->ai.goal_z = approach_pos.uz;
            actor->ai.heading = (sint16)vector_bearing(approach_pos.ux - actor->draw.pos.ux, approach_pos.uz - actor->draw.pos.uz);
            if (distance > 16384)
                actor->ai.mode = 16;
            else
            {
                plan->desired = approach_pos;
                if (vehicle_path_status(plan, actor->ai.heading))
                {
                    actor->ai.mode = 16;
                    return;
                }
            }
            break;
        }
        case 10:
        {
            actor->ai.turn_sign = 1;
            actor->ai.timer = 0;
            const WORLD_VECTOR *goal = distance > 4096 ? &actor->ai.prev : &plan->desired;
            actor->ai.heading = (sint16)vector_bearing(goal->ux - actor->draw.pos.ux, goal->uz - actor->draw.pos.uz);
            actor->ai.goal_x = goal->ux;
            actor->ai.goal_z = goal->uz;
            actor->ai.braking = distance < 2048;
            break;
        }
        case 8:
        case 9:
        case 16:
            actor->ai.braking = 1;
            start_road_search(actor, actor->ai.mode == 8 ? 1 : actor->ai.mode == 9 ? 15 : 17);
            return;
        case 15:
            if (relocate_to_road(plan))
                actor->ai.mode = 8;
            return;
        case 1:
        case 17:
            scan_visible_roads(plan);
            if ((uint32)actor->ai.route_idx < roads.node_count)
                return;
            ++actor->ai.failures;
            if (actor->ai.delay >= 0)
                start_road_leg(actor, &mission_actor(actor->ai.target)->draw.pos, 13);
            else if (demo_mode && (scene_actors.camera_target == actor || scene_actors.mission_target == actor))
                mission_result = 2;
            else if (actor->visibility && actor->ai.failures < 11 && actor->ai.retries < 11)
                actor->ai.mode = 8;
            else
            {
                actor->ai.mode = 9;
                actor->ai.failures = actor->ai.retries = 0;
            }
            return;
        case 4:
            leave_node(actor);
            actor->ai.mode = 3;
            break;
        case 6:
            advance_road_leg(actor, &mission_actor(actor->ai.target)->draw.pos);
            actor->ai.mode = 2;
            if ((sint8)actor->ai.cooldown > 0 && !--actor->ai.cooldown)
                actor->ai.shots = 0;
            break;
        case 5:
            reserve_next_node(plan, 7);
            break;
        case 14:
            actor->ai.braking = 0;
            actor->ai.turn_sign = 1;
            plan->desired.ux = actor->ai.goal_x;
            plan->desired.uy = actor->draw.pos.uy;
            plan->desired.uz = actor->ai.goal_z;
            actor->ai.mode = vehicle_path_status(plan, actor->ai.yaw) ? 8 : 13;
            return;
    }
    if (!avoids_water(actor, actor->ai.yaw))
    {
        if (actor->ai.mode == 18)
        {
            actor->ai.mode = 8;
            actor->ai.cooldown = 2;
            actor->ai.timer = 0;
            actor->ai.turn_sign = 1;
        }
        else
        {
            ++actor->ai.failures;
            actor->ai.mode = 18;
            actor->ai.turn_sign = -1;
            actor->ai.timer = 120;
        }
        return;
    }
    if (actor->ai.delay <= 0)
    {
        actor->ai.delay = 5;
        actor->ai.mode = actor->ai.mode ? 8 : 16;
        return;
    }
    if (actor->ai.timer > 0)
    {
        actor->ai.timer = (sint16)(actor->ai.timer - (uint16)frame_ticks);
        if (actor->ai.timer <= 0)
        {
            actor->ai.turn_sign = 1;
            actor->ai.timer = 0;
            actor->ai.mode = 8;
            actor->ai.cooldown = 2;
            return;
        }
    }
    advance_if_near(actor);
}

static sint16 route_entry(const ACTOR *actor, int idx)
{
    XASSERT(actor->ai.route && idx >= 0 && idx < actor->ai.route_count);
    if (!actor->ai.route || idx < 0 || idx >= actor->ai.route_count)
        abort();
    return actor->ai.route[idx];
}

static sint16 next_mission_node(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004AA30, "1.EXE");
    if (actor->ai.route_idx > actor->ai.route_count)
    {
        actor->ai.mode = 11;
        actor->ai.route = NULL;
        actor->ai.resume = actor->ai.route_idx = 0;
        const ROAD_NODE *node = route_node(actor->ai.nodes[0]);
        actor->ai.prev.ux = node_x(node);
        actor->ai.prev.uy = actor->draw.pos.uy;
        actor->ai.prev.uz = node_z(node);
        return 0;
    }
    if (actor->ai.route_idx < actor->ai.route_count)
        actor->ai.resume = actor->ai.route_idx;
    int idx = abs(actor->ai.resume);
    sint16 next = route_entry(actor, idx);
    ++actor->ai.route_idx;
    if (next == route_entry(actor, 0) && idx == actor->ai.route_count - 1)
    {
        actor->ai.resume = 0;
        actor->ai.route_idx = 1;
    }
    return next;
}

static void select_route_leg(VEHICLE_PLAN *plan, int rewind)
{
    ACTOR *actor = plan->actor;
    actor->ai.nodes[0] = route_entry(actor, abs(actor->ai.route_idx));
    if (++actor->ai.route_idx >= actor->ai.route_count)
        actor->ai.route_idx = 0;
    actor->ai.nodes[1] = next_mission_node(actor);
    if (rewind)
        --actor->ai.route_idx;
    actor->ai.heading = node_heading(actor);
    approach_node(actor, actor->ai.nodes[0]);
    actor->ai.saved_node = actor->ai.nodes[1];
    plan->desired.ux = actor->ai.goal_x;
    plan->desired.uy = actor->draw.pos.uy;
    plan->desired.uz = actor->ai.goal_z;
}

static void rejoin_route(VEHICLE_PLAN *plan)
{
    ACTOR *actor = plan->actor;
    sint16 old = actor->ai.resume;
    sint16 start = (sint16)(old - 1);
    if (start < 0)
        start = 0;
    actor->ai.route_idx = start;
    select_route_leg(plan, 0);
    if (vehicle_path_status(plan, actor->ai.heading))
    {
        actor->ai.resume = old;
        actor->ai.steering = 0;
        actor->ai.braking = 1;
        actor->ai.route_idx = start;
        int trial;
        for (trial = start; trial < start + 4 && trial < actor->ai.route_count; ++trial)
        {
            select_route_leg(plan, 1);
            if (!vehicle_path_status(plan, actor->ai.heading))
                break;
        }
        if (trial >= start + 4 || trial >= actor->ai.route_count)
        {
            actor->ai.resume = route_entry(actor, abs(old));
            start_road_search(actor, 19);
            return;
        }
        actor->ai.resume = actor->ai.route_idx++;
    }
    if (actor->ai.mode != 11)
        actor->ai.mode = 13;
    actor->ai.braking = 0;
    actor->ai.turn_sign = 1;
    actor->ai.delay = 5;
    actor->ai.timer = 0;
}

static int match_route_node(ACTOR *actor, int first_only)
{
    for (sint16 i = 0; i < actor->ai.route_count; ++i)
    {
        if (route_entry(actor, i) == actor->ai.resume)
        {
            actor->ai.resume = actor->ai.route_idx = i;
            actor->ai.steering = 0;
            if (first_only)
                return 1;
        }
    }
    return 0;
}

void follow_mission_route(VEHICLE_PLAN *plan)
{
    FUNCTION_MARKER(0x8004AB4C, "1.EXE");
    ACTOR *actor = plan->actor;
    WORLD_VECTOR point;
    if (actor->ai.failures >= 11 || actor->ai.retries >= 11)
    {
        if (actor->ai.mode < 19)
            node_pos(route_entry(actor, actor->ai.resume), &point);
        else
        {
            node_pos(actor->ai.resume, &point);
            match_route_node(actor, 0);
        }
        point.uy = -30000;
        point.uy = 0 - terrain_height(&point, NULL, NULL, NULL);
        restore_route_pos(plan, &point);
        actor->ai.mode = 8;
        actor->ai.failures = actor->ai.retries = 0;
    }
    switch (actor->ai.mode)
    {
        case 8:
        case 9:
            actor->ai.braking = 1;
            actor->ai.delay = 5;
            actor->ai.mode = 1;
            // fall through
        case 1:
            rejoin_route(plan);
            return;
        case 4:
            leave_node(actor);
            actor->ai.mode = 3;
            return;
        case 6:
        {
            approach_node(actor, actor->ai.nodes[1]);
            route_node(actor->ai.nodes[0])->flags &= ~512;
            actor->ai.nodes[0] = actor->ai.nodes[1];
            sint16 next = next_mission_node(actor);
            if (actor->ai.route_idx <= actor->ai.route_count)
                actor->ai.nodes[1] = next;
            if (actor->ai.mode != 11)
                actor->ai.mode = 2;
            return;
        }
        case 5:
            reserve_next_node(plan, 7);
            return;
        case 11:
            return;
        case 28:
            if (relocate_to_road(plan))
                start_road_search(actor, 19);
            return;
        case 19:
            scan_visible_roads(plan);
            if ((uint32)actor->ai.route_idx < roads.node_count)
                return;
            ++actor->ai.failures;
            if (actor->ai.delay < 0)
            {
                actor->ai.timer = 120;
                actor->ai.braking = 0;
                if (!actor->visibility)
                {
                    actor->ai.failures = actor->ai.retries = 0;
                    actor->ai.mode = 26;
                }
                else
                    start_road_search(actor, 19);
                return;
            }
            node_pos(actor->ai.resume, &point);
            start_road_leg(actor, &point, 20);
            return;
        case 22:
            leave_node(actor);
            actor->ai.mode = 21;
            break;
        case 24:
            node_pos(actor->ai.resume, &point);
            advance_road_leg(actor, &point);
            if (actor->ai.nodes[0] != actor->ai.resume)
                actor->ai.mode = 20;
            else
            {
                actor->ai.mode = 1;
                if (match_route_node(actor, 1))
                    return;
            }
            break;
        case 23:
            reserve_next_node(plan, 25);
            break;
        case 26:
            start_road_search(actor, 28);
            break;
    }
    if (!avoids_water(actor, actor->ai.yaw))
    {
        if (actor->ai.mode == 18)
        {
            actor->ai.route_idx = actor->ai.resume;
            actor->ai.mode = 9;
            actor->ai.timer = 0;
            actor->ai.turn_sign = 1;
        }
        else if (actor->ai.mode == 29)
        {
            actor->ai.cooldown = 2;
            actor->ai.timer = 0;
            actor->ai.turn_sign = 1;
            start_road_search(actor, 19);
        }
        else
        {
            ++actor->ai.failures;
            actor->ai.mode = actor->ai.mode < 19 ? 18 : 29;
            actor->ai.turn_sign = -1;
            actor->ai.timer = 120;
        }
        return;
    }
    if (actor->ai.timer > 0)
    {
        actor->ai.timer = (sint16)(actor->ai.timer - (uint16)frame_ticks);
        if (actor->ai.timer <= 0)
        {
            actor->ai.turn_sign = 1;
            actor->ai.timer = 0;
            if (actor->ai.mode >= 19)
                start_road_search(actor, 19);
            else
                actor->ai.mode = 9;
            return;
        }
    }
    advance_if_near(actor);
}
