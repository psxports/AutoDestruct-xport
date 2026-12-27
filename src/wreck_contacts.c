#include <stdlib.h>
#include <string.h>

#include "psx.h"
#include "player_state.h"
#include "ambient_spawn.h"
#include "mission.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "map_objects.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_actors.h"
#include "object_heap.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"

sint32 vehicle_upright(const ACTOR *actor)
{
    FUNCTION_MARKER(0x8002A364, "1.EXE");
    return actor->draw.rot.coefficient[4] > 3968 ? 1 : (actor->draw.rot.coefficient[4] < -3968 ? -1 : 0);
}

void mirror_col_corners(SHORT_POINT *points)
{
    FUNCTION_MARKER(0x8002A300, "1.EXE");
    for (int i = 0; i < 4; ++i)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            points[i + 4].axis[axis] = (sint16)-points[i ^ 2].axis[axis];
        }
    }
}

sint32 ground_corner_contact(ACTOR *actor, const SHORT_POINT *points, uint16 *tag)
{
    FUNCTION_MARKER(0x80051328, "1.EXE");
    WORLD_VECTOR *pos = &actor->draw.pos;
    uint32 center = terrain_height(pos, NULL, tag, NULL);
    sint32 contact = 0;
    for (int i = 0; i < 8; ++i)
    {
        WORLD_VECTOR probe;
        for (int axis = 0; axis < 3; ++axis)
        {
            probe.axis[axis] = pos->axis[axis] + points[i].axis[axis];
        }
        uint32 height = terrain_height(&probe, NULL, NULL, NULL);
        sint32 difference = center - height;
        if (difference < 0)
            difference = height - center;
        uint32 ground = 0 - height;
        if ((sint32)ground < probe.y && difference < 200)
        {
            contact = i + 1;
            pos->uy = ground - points[i].y;
        }
        else if ((sint32)ground < pos->y && difference >= 201)
            contact = -contact;
    }
    return contact;
}

int rotate_wreck(ACTOR *actor, const WRECK_MOTION *motion)
{
    FUNCTION_MARKER(0x80051BA4, "1.EXE");
    GAME_ROTATION slope;
    GAME_ROTATION *rot = &actor->draw.rot;
    make_scene_rot(((sint16)motion->pitch), ((sint16)motion->yaw), ((sint16)motion->roll), rot);
    SHORT_VECTOR n = {0, ONE, 0};
    if (terrain_height(&actor->draw.pos, &n, NULL, NULL))
    {
        uint32 pitch = 0 - vector_bearing(n.z, n.y) - 2048;
        uint32 roll = vector_bearing(n.x, n.y) + 2048;
        make_scene_rot(pitch, 0, roll, &slope);
    }
    else
        set_identity_rot(&slope);
    compose_rot(&slope, rot, rot);
    return abs(n.y) < 4000;
}

void sweep_wreck(WRECK_MOTION *motion, ACTOR *actor, const SHORT_POINT *points, const WORLD_VECTOR *prev, int emit)
{
    FUNCTION_MARKER(0x80051A8C, "1.EXE");
    WALL_CONTACTS hits;
    uint32 last = sweep_vehicle(&hits, prev, &actor->draw.pos, points);
    if (!last || !motion)
        return;
    uint32 speed = vector_len(motion->dx, motion->dz);
    if (emit && speed - 6 < 14)
        emit_wall_impact(&actor->draw.pos, &hits, points, speed << 16);
    const WORLD_VECTOR *n = &hits.n[last - 1];
    uint32 dx = (uint32)motion->dx << 16;
    uint32 dz = (uint32)motion->dz << 16;
    reflect_motion(n->ux, n->uz, &dx, &dz);
    motion->dx = (sint16)(dx >> 16);
    motion->dz = (sint16)(dz >> 16);
}

static void sink_wreck(ACTOR *actor)
{
    FUNCTION_MARKER(0x80051C70, "1.EXE");
    actor->flags = 1;
    release_vehicle_motion(actor);
    switch (actor->trigger)
    {
        case 2:
            start_sinking(actor, 2);
            actor->update = retire_mission_vehicle;
            break;
        case 9:
            start_sinking(actor, 3);
            deactivate_actor(actor);
            break;
        case 0:
            actor->vehicle.recovery = 200;
            sink_player_vehicle(actor);
            start_sinking(actor, 0);
            break;
        default:
            retire_traffic_vehicle(actor);
            start_sinking(actor, 2);
            actor->update = idle_actor;
            break;
    }
}

void queue_wreck_contact(ACTOR *actor, SHORT_POINT *points, const WORLD_VECTOR *prev, int emit)
{
    uint32 category = actor->trigger >= 11 ? 1 : actor->trigger;
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(actor->draw.model));
    queue_actor_contact(actor, shape->height, category, 1, prev);
    add_outline_midpoints(points);
    sweep_wreck(actor->motion ? &actor->motion->wreck : NULL, actor, points, prev, emit);
}

void settle_wreck(ACTOR *actor)
{
    FUNCTION_MARKER(0x80051D54, "1.EXE");
    if (actor->visibility < 2 || actor->trigger == 11 && (sint32)actor->traffic.remaining <= 0 && actor->traffic.state != 7)
    {
        release_vehicle_motion(actor);
        retire_traffic_vehicle(actor);
        return;
    }
    if (actor->trigger == 11)
        actor->traffic.remaining -= frame_ticks;
    WRECK_MOTION *motion = &actor->motion->wreck;
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR prev;
    prev = *pos;
    uint32 rolling = settle_roll(&motion->roll, actor);
    uint32 pitching = settle_pitch(&motion->pitch);
    int tilted = rotate_wreck(actor, motion);
    SHORT_POINT points[8];
    build_col_outline(actor, points, col_shape_id(actor->draw.model));
    mirror_col_corners(points);
    motion->vertical += 781 * (frame_ticks << 8);
    pos->uy += (sint32)motion->vertical >> 16;
    uint16 tag = 0;
    if (ground_corner_contact(actor, points, &tag))
        motion->vertical = 0;
    XASSERT(motion->contact >= 1 && motion->contact <= 8);
    if (!motion->contact || motion->contact > 8)
        abort();
    const SHORT_POINT *corner = &points[motion->contact - 1];
    motion->dx = (sint16)(motion->anchor_x - corner->x);
    motion->dz = (sint16)(motion->anchor_z - corner->z);
    motion->anchor_x = corner->x;
    motion->anchor_z = corner->z;
    if (!tilted)
    {
        pos->ux += motion->dx;
        pos->uz += motion->dz;
    }
    sint32 drop = pos->uy - prev.uy;
    if (drop < 0)
        drop = prev.uy - pos->uy;
    if (!rolling && !pitching && drop < 4)
    {
        if (tag == 6)
        {
            sink_wreck(actor);
            return;
        }
        if (actor->trigger != 11)
            actor->traffic.remaining = (game_random() % 30 + 30) * simulation_rate;
        if (!actor->trigger)
        {
            release_vehicle_motion(actor);
            actor->vehicle.recovery = 200;
            destroy_player_vehicle(actor, 1);
            return;
        }
        int detached = actor->trigger == 2 || actor->trigger == 9;
        sint16 heading = (sint16)(motion->yaw - 2048);
        if (detached)
        {
            actor->traffic.state = 7;
            actor->traffic.heading = heading;
        }
        if (vehicle_upright(actor) == 1)
        {
            release_vehicle_motion(actor);
            resume_traffic(actor, 1, heading);
            if (detached)
                actor->traffic.state = 7;
        }
        else
            actor->trigger = 11;
    }
    queue_wreck_contact(actor, points, &prev, 0);
    if (!actor->trigger)
        update_player_wheels(mission_targets.player);
}
