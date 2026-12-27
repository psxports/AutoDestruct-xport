#include <stdlib.h>

#include "time_trial.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "mission.h"
#include "scene_models.h"
#include "segment_collision.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "psx.h"

WALL_CONTACTS player_object_hits;
WALL_CONTACTS player_wall_hits;

uint32 col_half_height(const ACTOR *actor)
{
    FUNCTION_MARKER(0x8002B6A8, "1.EXE");
    const COLLISION_SHAPE *model = col_shape(col_shape_id(actor->draw.model));
    SHORT_POINT offset = {.x = model->width / 2, .y = model->height / 2, .z = model->len / 2};
    WORLD_VECTOR rotated;
    camera_rotate_offset(&actor->draw.rot, &offset, &rotated);
    sint32 y = abs(rotated.y);
    return (y >= offset.y ? y : offset.y);
}

static void emit_vehicle_impact(const WORLD_VECTOR *pos, uint32 mask, const SHORT_POINT *points, sint32 strength)
{
    FUNCTION_MARKER(0x8002B7FC, "1.EXE");
    sint32 count = strength >> 18;
    if (count > 5)
        count = 5;
    if (strength > 1310720)
        strength = 1310720;
    if (strength <= 524288)
        return;
    for (int i = 0; i < 8; ++i)
    {
        if (!(mask & 1u << i))
            continue;
        WORLD_VECTOR point;
        for (int axis = 0; axis < 3; ++axis)
        {
            point.axis[axis] = pos->axis[axis] + points[i].axis[axis];
        }
        emit_ground_debris(&point, scene_model_id(38), (uint32)strength >> 6, count, NULL);
        sound_play(9, 2048, 0, &point);
        sound_play(15, 2048, 0, &point);
        return;
    }
}

static void clip_vehicle_pair(WALL_CONTACTS *hits, const WORLD_VECTOR *reference, WORLD_VECTOR *pos, const WORLD_VECTOR *base, const SHORT_POINT *outline, const SHORT_POINT *polygon)
{
    FUNCTION_MARKER(0x8002B93C, "1.EXE");
    static const uint8 order[4] = {2, 3, 1, 0};
    uint32 bx = base->ux, bz = base->uz;
    WORLD_VECTOR start = {reference->ux - bx, 0, reference->uz - bz};
    pos->ux -= bx;
    pos->uz -= bz;
    int inside = 1;
    for (int i = 0; i < 4; ++i)
    {
        const SHORT_POINT *a = &polygon[order[i]], *b = &polygon[order[i + 1 & 3]];
        if ((sint32)((a->z - b->z) * (start.ux - b->x) + (b->x - a->x) * (start.uz - b->z)) > 0)
            inside = 0;
    }
    if (inside)
    {
        uint32 angle = game_random() & 4095;
        start.ux += abs(game_sine[angle]);
        start.uz += abs(game_cosine[angle]);
    }
    clip_seg_to_quad(&start, pos, polygon);
    start.ux = pos->ux;
    start.uz = pos->uz;
    for (int i = 0; i < 8; ++i)
    {
        WORLD_VECTOR end = {pos->ux + (uint32)outline[i].x, 0, pos->uz + (uint32)outline[i].z};
        uint16 code = (uint16)clip_seg_to_quad(&start, &end, polygon);
        if (code)
        {
            hits->secondary = code;
            hits->mask |= (uint16)(1u << i);
            hits->n[i].ux = start.ux;
            hits->n[i].uz = start.uz;
            if (start.ux)
                pos->ux = end.ux - outline[i].x;
            if (start.uz)
                pos->uz = end.uz - outline[i].z;
            start.ux = pos->ux;
            start.uz = pos->uz;
        }
    }
    pos->ux += bx;
    pos->uz += bz;
}

static void add_side_impulse(ACTOR *actor, ACTOR *target, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x8002BC6C, "1.EXE");
    MODEL_ANGLES angles = {0};
    actor->methods->orientation(actor, &angles);
    uint32 bearing = vector_bearing(target->draw.pos.ux - actor->draw.pos.ux, target->draw.pos.uz - actor->draw.pos.uz);
    uint32 speed = actor->methods->speed(actor);
    if ((bearing - 2048 - angles.y & 4095) < 2049)
        speed = 0 - speed;
    sint32 vel = (sint32)speed >> 16;
    if (actor->draw.rot.coefficient[4] < 0)
        vel = (sint16)-vel;
    if (abs(vel) < 3)
        return;
    SHORT_POINT offset = {.x = (sint16)((abs(vel) >= 10 ? 15 : 10) * (vel >> 31 | 1))};
    WORLD_VECTOR vector = {0};
    transform_add_offset(&actor->draw.rot, &vector, &offset);
    motion->ux += vector.ux << 16;
    motion->uz += vector.uz << 16;
}

static uint32 col_mass(const ACTOR *actor)
{
    uint32 mass = actor->health ? (uint32)col_shape(col_shape_id(actor->draw.model))->mass : 1;
    if (actor->draw.model == 166)
        mass += col_shape(col_shape_id(167))->mass;
    return mass;
}

static void check_vehicle_reversal(ACTOR *actor, ACTOR *other, const WORLD_VECTOR *vel)
{
    uint32 bearing = vector_bearing(vel->ux, vel->uz);
    uint32 dir = vector_bearing(other->draw.pos.ux - actor->draw.pos.ux, other->draw.pos.uz - actor->draw.pos.uz);
    uint32 delta = bearing - dir & 4095;
    if (delta >= 1025 && delta < 3072)
    {
        actor->ai.turn_sign = (sint8)-actor->ai.turn_sign;
        actor->ai.timer = (sint16)(5 * frame_ticks);
    }
}

static uint32 impact_mag(const WORLD_VECTOR *vel, uint32 x, uint32 z)
{
    uint32 force = vector_len((sint32)(vel->ux - x) >> 17, (sint32)(vel->uz - z) >> 17);
    return (sint32)force >= 19 ? 18 : force;
}

static uint32 shared_vel(uint32 a, uint32 b, uint32 ma, uint32 mb, uint32 *relative)
{
    *relative = 160 * ((sint32)(b - a) >> 8);
    uint32 n = ma * (a - *relative) + mb * b;
    uint32 d = ma + mb;
    if (!d || d == 0xFFFFFFFF && n == 0x80000000)
        abort();
    return (uint32)((sint32)n / (sint32)d);
}

static void exchange_momentum(ACTOR *a, ACTOR *b, WORLD_VECTOR *va, WORLD_VECTOR *vb, WORLD_VECTOR *pa, WORLD_VECTOR *pb)
{
    uint32 ma = col_mass(a), mb = col_mass(b);
    if (a->health)
        a->methods->vel(a, va);
    if (b->health)
        b->methods->vel(b, vb);
    uint32 ax = va->ux, az = va->uz, bx = vb->ux, bz = vb->uz, dx, dz;
    vb->ux = shared_vel(ax, bx, ma, mb, &dx);
    vb->uz = shared_vel(az, bz, ma, mb, &dz);
    va->ux = dx + vb->ux;
    va->uz = dz + vb->uz;
    pa->ux = pa->uz = impact_mag(va, ax, az);
    pb->ux = pb->uz = impact_mag(vb, bx, bz);
}

static void hit_traffic_pair(ACTOR *actor, ACTOR *other, uint32 code, WORLD_VECTOR *vel, const WORLD_VECTOR *extent, int corner)
{
    add_side_impulse(other, actor, vel);
    if (!actor->health)
    {
        vel->ux *= 2;
        vel->uz *= 2;
    }
    hit_traffic_vehicle(actor, code, vel, extent, corner);
}

static void halve_motion(WORLD_VECTOR *vel)
{
    vel->ux = vel->x >> 1;
    vel->uz = vel->z >> 1;
}

static WALL_CONTACTS *pair_contacts(const CONTACT *left, ACTOR *other, SHORT_POINT *outline, WALL_CONTACTS *local, int map_model)
{
    ACTOR *actor = left->actor;
    SHORT_POINT corners[4];
    rotate_symmetric_corners(other, col_shape(col_shape_id(other->draw.model)), corners);
    WALL_CONTACTS *hits = left->category ? local : &player_object_hits;
    hits->secondary = 0;
    const WORLD_VECTOR *reference = &left->prev;
    if (left->category)
        build_col_outline(actor, outline, col_shape_id(actor->draw.model));
    else if (map_model)
        reference = &actor->vehicle.prev;
    clip_vehicle_pair(hits, reference, &actor->draw.pos, &other->draw.pos, outline, corners);
    return hits;
}

uint32 collide_vehicles(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002BE3C, "1.EXE");
    ACTOR *actor = left->actor, *other = right->actor;
    uint32 bound = col_half_height(actor);
    bound += col_half_height(other);
    uint32 dy = actor->draw.pos.uy - other->draw.pos.uy;
    if ((sint32)dy < 0)
        dy = 0 - dy;
    if ((sint32)bound < (sint32)dy)
        return 0;
    uint32 mode = left->category;
    if (mode == 9 && mission_actor((sint16)actor->tow_vehicle_id) == other || right->category == 9 && mission_actor((sint16)other->tow_vehicle_id) == actor)
        return 0;
    SHORT_POINT points[8];
    SHORT_POINT *outline = mode ? points : actor->vehicle.outline;
    WALL_CONTACTS local = {0};
    WALL_CONTACTS *hits = pair_contacts(left, other, outline, &local, 0);
    uint32 code = ((sint16)hits->secondary);
    if (!code)
        return 0;
    WORLD_VECTOR va = {0};
    WORLD_VECTOR vb = {0};
    WORLD_VECTOR pa = {0};
    WORLD_VECTOR pb = {0};
    exchange_momentum(actor, other, &va, &vb, &pa, &pb);
    if (mode == 1)
        hit_traffic_pair(actor, other, code, &va, &pa, 1);
    else if (mode == 0)
        actor->methods->apply_vel(actor, &va);
    else if (mode == 2)
    {
        actor->methods->apply_vel(actor, &va);
        if (actor->vehicle_type - 8u >= 2)
            apply_corner_impulse(actor->wheels, hits->mask, &pa);
        check_vehicle_reversal(actor, other, &va);
    }
    if (right->category == 2)
    {
        if (mode == 2 || !mode)
        {
            uint32 type = other->vehicle_type;
            if (type == 14 || type == 16 || type == 7)
                halve_motion(&vb);
            else
            {
                add_side_impulse(actor, other, &vb);
                if (type - 8 >= 2)
                    apply_edge_impulse(other->wheels, code, &pb);
            }
        }
        other->methods->apply_vel(other, &vb);
        check_vehicle_reversal(other, actor, &vb);
        if (time_trial.active && other->vehicle_type - 8u < 2 && other->ai.behavior != 6)
        {
            start_wreck_motion(other);
            spr_start_actor_fire(other);
        }
    }
    else if (right->category == 1)
        hit_traffic_pair(other, actor, code, &vb, &pb, 0);
    else if (right->category == 9)
        halve_motion(&vb);
    sint32 impulse = vector_len((sint32)(va.ux + vb.ux) >> 8, (sint32)(va.uz + vb.uz) >> 8) << 8;
    uint32 level = 2 * ((pa.ux & 255) + (pb.ux & 255)) & 126;
    if (impulse <= 1310720)
        return 0;
    if (impulse <= 2621440)
        sound_play(48, 2048, level, &actor->draw.pos);
    else
    {
        int heavy = impulse > 5242880;
        sound_play(heavy ? 25 : 23, 2048, level, &actor->draw.pos);
        sound_play(61, game_random() & 1023 | 2048, heavy ? 255 : 127, heavy ? &actor->draw.pos : NULL);
    }
    emit_vehicle_impact(&actor->draw.pos, hits->mask, outline, impulse);
    return 0;
}

uint32 collide_map_model(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002D348, "1.EXE");
    ACTOR *actor = left->actor, *other = right->actor;
    uint32 bound = col_half_height(other);
    bound += col_half_height(actor);
    uint32 dy = other->draw.pos.uy - actor->draw.pos.uy;
    if ((sint32)dy < 0)
        dy = 0 - dy;
    if ((sint32)bound < (sint32)dy)
        return 0;
    uint16 mask = player_object_hits.mask, code = player_object_hits.secondary;
    uint32 x = actor->draw.pos.ux, z = actor->draw.pos.uz;
    WALL_CONTACTS local = {0};
    SHORT_POINT points[8];
    WALL_CONTACTS *hits = pair_contacts(left, other, left->category ? points : actor->vehicle.outline, &local, 1);
    if (hits->secondary)
    {
        WORLD_VECTOR vel;
        actor->methods->vel(actor, &vel);
        other->methods->apply_vel(other, &vel);
        other->trigger = 11;
        if (right->category == 7)
        {
            int bounce = vector_len(vel.ux, vel.uz) <= 0x3BFFFF || right->size == 1;
            if (bounce)
            {
                vel.ux = -(vel.x >> 1);
                vel.uz = -(vel.z >> 1);
            }
            if (time_trial.active)
                bounce = 0;
            if (left->category == 1)
            {
                const WORLD_VECTOR extent = {0};
                if (bounce)
                    hit_traffic_vehicle(actor, hits->mask, &vel, &extent, 1);
            }
            else
            {
                if (left->category == 2)
                {
                    actor->ai.colliding = 1;
                    actor->ai.timer = (sint16)(6 * frame_ticks);
                    actor->ai.turn_sign = (sint8)-actor->ai.turn_sign;
                }
                if (bounce)
                    actor->methods->apply_vel(actor, &vel);
            }
        }
        else
        {
            other->draw.pos.ux += x - actor->draw.pos.ux;
            other->draw.pos.uz += z - actor->draw.pos.uz;
            actor->draw.pos.ux = x;
            actor->draw.pos.uz = z;
        }
    }
    player_object_hits.mask = mask;
    player_object_hits.secondary = code;
    return 0;
}

static uint32 col_turn_scale(const ACTOR *actor)
{
    sint32 scale = (sint32)actor->vehicle.speed >> 2;
    if (scale > 65536)
        scale = 65536;
    if (scale < 2048)
        scale = 2048;
    impact_scale = 0x8000;
    return scale >> 8;
}

void turn_after_vehicle_hit(ACTOR *actor, uint32 force_x, uint32 force_z)
{
    FUNCTION_MARKER(0x800245AC, "1.EXE");
    uint32 mask = player_object_hits.mask;
    if (mask & 64)
    {
        if ((mask & 12) == 12)
            return;
    }
    else
    {
        if ((mask & 3) == 3 || !(mask & 16) && (mask & 12) == 12)
            return;
        uint32 scale = col_turn_scale(actor);
        if (mask & 1)
            actor->vehicle.heading += ((sint32)force_z >> 9) * scale;
        if (mask & 2)
            actor->vehicle.heading += ((sint32)(0 - force_z) >> 9) * scale;
        if (mask & 16)
            return;
    }
    uint32 scale = col_turn_scale(actor);
    if (mask & 4)
        actor->vehicle.heading += ((sint32)force_x >> 9) * scale;
    if (mask & 8)
        actor->vehicle.heading += ((sint32)(0 - force_x) >> 9) * scale;
}
