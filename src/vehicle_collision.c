#include <stdlib.h>
#include <string.h>

#include "collision_shapes.h"
#include "actor_contacts.h"
#include "mission.h"
#include "game_trig.h"
#include "map_objects.h"
#include "map_window.h"
#include "segment_collision.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "psx.h"

static void read_corner(SHORT_POINT *point)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        point->axis[i] = (sint16)xport_gte_read_data(9 + i);
    }
    point->pad = 0;
}

void rotate_col_corners(const ACTOR *actor, const COLLISION_SHAPE *shape, SHORT_POINT *output)
{
    FUNCTION_MARKER(0x80029EEC, "1.EXE");
    const uint32 commands[] = {0x486012, 0x48E012, 0x496012};
    uint32 reverse = actor->draw.rot.coefficient[4] < 0;
    load_rot(&actor->draw.rot);
    for (uint32 i = 0; i < 6; ++i)
    {
        xport_gte_write_data(i, shape->corners[i / 2].words[i & 1]);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_execute(commands[i]);
        read_corner(&output[i ^ reverse]);
    }
    xport_gte_write_data(0, shape->corners[3].words[0]);
    xport_gte_write_data(1, shape->corners[3].words[1]);
    xport_gte_execute(0x486012);
    read_corner(&output[3 ^ reverse]);
}

void rotate_symmetric_corners(const ACTOR *actor, const COLLISION_SHAPE *shape, SHORT_POINT *output)
{
    FUNCTION_MARKER(0x8002A090, "1.EXE");
    load_rot(&actor->draw.rot);
    for (uint32 i = 0; i < 4; ++i)
    {
        xport_gte_write_data(i, shape->corners[1 + i / 2].words[i & 1]);
    }
    xport_gte_execute(0x486012);
    read_corner(&output[1]);
    xport_gte_execute(0x48E012);
    read_corner(&output[2]);
    for (uint32 i = 0; i < 3; ++i)
    {
        output[0].axis[i] = (sint16)-output[2].axis[i];
        output[3].axis[i] = (sint16)-output[1].axis[i];
        xport_gte_write_control(2 * i, output[1].axis[i] - output[0].axis[i]);
        xport_gte_write_data(9 + i, output[2].axis[i] - output[0].axis[i]);
    }
    output[0].pad = output[3].pad = 0;
    xport_gte_execute(0x170000C);
    if ((sint32)xport_gte_read_data(26) < 0)
    {
        for (int i = 0; i < 4; i += 2)
        {
            SHORT_POINT saved_corner = output[i];
            output[i] = output[i + 1];
            output[i + 1] = saved_corner;
        }
    }
}

void add_outline_midpoints(SHORT_POINT *points)
{
    FUNCTION_MARKER(0x80029D44, "1.EXE");
    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            points[i + 4].axis[j] = (sint16)((points[i].axis[j] + points[i + 1 & 3].axis[j]) >> 1);
        }
        points[i + 4].pad = 0;
    }
}

void build_col_outline(const ACTOR *actor, SHORT_POINT *points, uint32 idx)
{
    FUNCTION_MARKER(0x80029DDC, "1.EXE");
    rotate_col_corners(actor, col_shape(((sint16)idx)), points);
    add_outline_midpoints(points);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(2 * i, points[1].axis[i] - points[0].axis[i]);
    }
    xport_gte_write_data(11, points[2].z - points[0].z);
    xport_gte_write_data(9, points[2].x - points[0].x);
    xport_gte_write_data(10, points[2].y - points[0].y);
    xport_gte_execute(0x170000C);
}

uint32 sweep_vehicle(WALL_CONTACTS *hits, const WORLD_VECTOR *prev, WORLD_VECTOR *pos, const SHORT_POINT *points)
{
    FUNCTION_MARKER(0x80030040, "1.EXE");
    WORLD_VECTOR start, end;
    uint32 last = 0;
    hits->mask = hits->secondary = 0;
    start = *prev;
    clip_seg_to_map(&start, pos);
    start = *pos;
    end.uy = pos->uy;
    for (uint32 i = 0; i < 8; ++i)
    {
        end.ux = pos->ux + points[i].x;
        end.uz = pos->uz + points[i].z;
        if ((uint16)clip_seg_to_map(&start, &end))
        {
            last = i + 1;
            if (i >= 4)
                hits->mask &= 15;
            hits->mask |= (uint16)(1u << i);
            hits->n[i].ux = start.ux;
            hits->n[i].uz = start.uz;
            if (start.ux)
                pos->ux = end.ux - points[i].x;
            if (start.uz)
                pos->uz = end.uz - points[i].z;
            start.ux = pos->ux;
            start.uz = pos->uz;
        }
    }
    return last;
}

void emit_wall_impact(const WORLD_VECTOR *pos, const WALL_CONTACTS *hits, const SHORT_POINT *points, sint32 power)
{
    FUNCTION_MARKER(0x80023228, "1.EXE");
    sint32 level = power >> 18;
    if (level > 5)
        level = 5;
    if (power > 1310720)
        power = 1310720;
    if (power <= 524288)
        return;
    for (int i = 0; i < 8; ++i)
    {
        if (!(hits->mask & 1u << i))
            continue;
        WORLD_VECTOR point;
        for (int j = 0; j < 3; ++j)
        {
            point.axis[j] = pos->axis[j] + points[i].axis[j];
        }
        emit_bouncing_debris(&point, &hits->n[i], 1, scene_model_id(38), 255, (uint32)power >> 6, (sint16)level);
        sound_play(9, 2048, 0, &point);
        return;
    }
}

int wheels_in_water(const WHEEL_GROUND *ground, int any)
{
    FUNCTION_MARKER(0x80025874, "1.EXE");
    for (int i = 0; i < 4; ++i)
    {
        if (any && ground->material[i] == 6)
            return 1;
        if (!any && ground->material[i] != 6)
            return 0;
    }
    return !any;
}

static void reflect_vehicle(ACTOR *actor, WORLD_VECTOR *motion, const WORLD_VECTOR *prev, const SHORT_POINT *points, int emit)
{
    WALL_CONTACTS hits = {0};
    uint32 hit = sweep_vehicle(&hits, prev, &actor->draw.pos, points);
    if (!hit)
    {
        actor->ai.colliding = 0;
        return;
    }
    if (!actor->ai.colliding)
    {
        actor->draw.pos = actor->ai.origin;
        reverse_vehicle_steering(actor);
    }
    sint32 power = emit ? vector_len(motion->ux, motion->uz) << 8 : 0;
    motion->ux <<= 8;
    motion->uz <<= 8;
    reflect_motion(hits.n[hit - 1].ux, hits.n[hit - 1].uz, &motion->ux, &motion->uz);
    if (power > 655360)
        emit_wall_impact(&actor->draw.pos, &hits, points, power);
    motion->ux = motion->x >> 8;
    motion->uz = motion->z >> 8;
    actor->ai.colliding = (uint8)hits.mask;
}

void resolve_helicopter_motion(ACTOR *actor, WORLD_VECTOR *motion, const WORLD_VECTOR *prev)
{
    FUNCTION_MARKER(0x8004E80C, "1.EXE");
    SHORT_POINT outline[8];
    build_col_outline(actor, outline, col_shape_id(actor->draw.model));
    reflect_vehicle(actor, motion, prev, outline, 0);
}

uint32 resolve_vehicle_motion(ACTOR *actor, WORLD_VECTOR *motion, WORLD_VECTOR *prev)
{
    FUNCTION_MARKER(0x8004CAD4, "1.EXE");
    SHORT_POINT outline[8];
    build_col_outline(actor, outline, col_shape_id(actor->draw.model));
    reflect_vehicle(actor, motion, prev, outline, 1);
    WHEEL_GROUND ground;
    sample_wheel_ground(actor, &ground, outline, 0);
    uint32 lifted = 0;
    for (int i = 0; i < 4; ++i)
    {
        lifted |= actor->wheels[i].surface & 0xF0000;
    }
    if (wheels_in_water(&ground, 0) && !lifted)
    {
        sink_mission_vehicle(actor, 2);
        return 0;
    }
    update_wheel_targets(actor, &ground);
    sint16 heights[4] = {0};
    uint32 damping = 92 * vector_len(motion->ux, motion->uz);
    if ((sint32)damping > 1560000)
        damping = 1560000;
    update_suspension(actor, damping, heights);
    const COLLISION_SHAPE *model = col_shape(col_shape_id(actor->draw.model));
    uint32 pitch = vector_bearing((heights[3] + heights[2] - heights[0] - heights[1]) >> 1, model->len);
    uint32 roll = vector_bearing((heights[2] + heights[1] - heights[3] - heights[0]) >> 1, model->width);
    make_scene_rot(pitch - actor->ai.pitch, actor->ai.yaw + 2048, actor->ai.roll + roll, &actor->draw.rot);
    if (actor->vehicle_type == 7)
        return 0;
    uint32 force = 0, excluded = 0;
    uint8 materials[2];
    if (actor->ai.skid_ticks)
        force = 3;
    else
    {
        uint32 bearing = vector_bearing(actor->speed_x, actor->speed_z);
        if (abs(game_sine[(uint16)actor->ai.yaw - bearing & 4095]) >= 2101 || actor->ai.braking)
            force = 3;
    }
    for (int i = 0; i < 2; ++i)
    {
        materials[i] = actor->ai.skid_ticks ? (uint8)actor->ai.skid_material : ground.material[i];
        excluded |= (actor->wheels[i].surface >> 16 & 15) << i;
    }
    update_wheel_tracks(actor, materials, force, excluded, 2);
    return excluded ? 0 : force & 1;
}
