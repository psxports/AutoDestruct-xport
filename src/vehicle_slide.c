#include <stdlib.h>
#include <string.h>

#include "psx.h"
#include "ambient_spawn.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "sinking.h"

static uint32 slide_speed(ACTOR *actor)
{
    FUNCTION_MARKER(0x800537B0, "1.EXE");
    SLIDE_MOTION *slide = &actor->motion->slide;
    return vector_len((sint32)slide->dx >> 8, (sint32)slide->dz >> 8) << 8;
}

static void slide_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x800537E8, "1.EXE");
    motion->ux = 0 - actor->motion->slide.dx;
    motion->uy = 0;
    motion->uz = 0 - actor->motion->slide.dz;
}

static uint32 slide_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005381C, "1.EXE");
    return ((sint16)actor->motion->slide.yaw);
}

static void slide_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80053830, "1.EXE");
    *angles = (MODEL_ANGLES){0, actor->motion->slide.yaw, 0};
}

static void apply_slide_vel(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x8005384C, "1.EXE");
    actor->motion->slide.dx = motion->x >> 16;
    actor->motion->slide.dz = motion->z >> 16;
}

static void stopped_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x8005386C, "1.EXE");
    motion->ux = motion->uy = motion->uz = 0;
}

static uint32 stopped_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005387C, "1.EXE");
    return ((sint16)actor->motion->slide.yaw);
}

static const ACTOR_METHODS slide_methods = {.speed = slide_speed, .vel = slide_vel, .heading = slide_heading, .inclination = actor_stationary, .orientation = slide_orientation, .apply_vel = apply_slide_vel};

static const ACTOR_METHODS stopped_methods = {.speed = actor_stationary, .vel = stopped_vel, .heading = stopped_heading, .inclination = actor_stationary, .orientation = slide_orientation, .apply_vel = apply_slide_vel};

static void sink_sliding_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80053890, "1.EXE");
    release_vehicle_motion(actor);
    start_sinking(actor, 2);
    retire_traffic_vehicle(actor);
}

static void slide_wall_contact(ACTOR *actor, const SHORT_POINT *points, const WORLD_VECTOR *prev, sint32 speed)
{
    WALL_CONTACTS hits;
    uint32 last = sweep_vehicle(&hits, prev, &actor->draw.pos, points);
    if (!last)
        return;
    SLIDE_MOTION *slide = &actor->motion->slide;
    if (hits.mask & 1)
        slide->yaw += 50;
    if (hits.mask & 2)
        slide->yaw -= 50;
    if (hits.mask & 4)
        slide->yaw += 80;
    if (hits.mask & 8)
        slide->yaw -= 80;
    if (speed > 655360)
        emit_wall_impact(&actor->draw.pos, &hits, points, speed);
    reflect_motion(hits.n[last - 1].ux, hits.n[last - 1].uz, &slide->dx, &slide->dz);
}

static void rotate_slide(ACTOR *actor, const COLLISION_SHAPE *shape, const sint16 *height)
{
    SLIDE_MOTION *slide = &actor->motion->slide;
    sint32 pitch = (sint16)vector_bearing((height[3] + height[2] - height[0] - height[1]) >> 1, shape->len);
    uint32 roll = (sint16)vector_bearing((height[2] - height[3] + height[1] - height[0]) >> 1, shape->width);
    int upside_down = actor->draw.rot.coefficient[4] < 0;
    uint32 drag = upside_down ? 242 : 226;
    slide->dx = drag * ((sint32)slide->dx >> 8);
    slide->dz = drag * ((sint32)slide->dz >> 8);
    if (upside_down)
    {
        slide->spin = (sint16)((125 * slide->spin) >> 7);
        slide->yaw -= slide->spin;
        pitch = (sint16)-pitch;
    }
    else
    {
        slide->spin = (sint16)((3625 * slide->spin) >> 12);
        slide->yaw += slide->spin;
    }
    GAME_ROTATION rot;
    make_scene_rot(pitch, 0, roll, &actor->draw.rot);
    make_scene_rot(slide->pitch, ((sint16)slide->yaw), slide->roll, &rot);
    compose_rot(&rot, &actor->draw.rot, &actor->draw.rot);
}

static uint32 slide_step(uint32 vel)
{
    return (sint32)(((uint32)((sint32)vel >> 16) << 8) * (frame_ticks << 8)) >> 16;
}

static void update_slide(ACTOR *actor)
{
    FUNCTION_MARKER(0x800538EC, "1.EXE");
    if (actor->visibility < 2 || actor->trigger == 11 && (sint32)actor->traffic.remaining <= 0 && actor->traffic.state != 7)
    {
        release_vehicle_motion(actor);
        retire_traffic_vehicle(actor);
        return;
    }
    uint32 idx = col_shape_id(actor->draw.model);
    const COLLISION_SHAPE *shape = col_shape(idx);
    if (actor->trigger == 11)
    {
        queue_actor_contact(actor, shape->height, 1, 1, &actor->draw.pos);
        actor->traffic.remaining -= frame_ticks;
        return;
    }
    WORLD_VECTOR prev;
    prev = actor->draw.pos;
    SLIDE_MOTION *slide = &actor->motion->slide;
    actor->draw.pos.ux += slide_step(slide->dx);
    actor->draw.pos.uz += slide_step(slide->dz);
    sint32 speed = slide_speed(actor);
    SHORT_POINT outline[8];
    build_col_outline(actor, outline, idx);
    slide_wall_contact(actor, outline, &prev, speed);
    slide->spin = (sint16)((3625 * slide->spin) >> 12);
    WHEEL_GROUND ground;
    sample_wheel_ground(actor, &ground, outline, 0);
    update_wheel_targets(actor, &ground);
    sint16 heights[4] = {0};
    update_suspension(actor, speed, heights);
    if (wheels_in_water(&ground, 0))
    {
        sink_sliding_vehicle(actor);
        return;
    }
    rotate_slide(actor, shape, heights);
    if (speed < 16384)
    {
        slide->dx = slide->dz = 0;
        slide->spin = 0;
    }
    queue_actor_contact(actor, shape->height, 1, 1, &prev);
    if (speed >= 16384)
        return;
    for (int i = 0; i < 4; ++i)
    {
        WHEEL_CONTACT *wheel = &actor->wheels[i];
        if (wheel->height[0] != wheel->height[1] || wheel->surface & 0xF0000)
            return;
    }
    if (slide->delay)
        --slide->delay;
    else if (actor->trigger == 12)
    {
        actor->traffic.remaining = (game_random() % 30 + 30) * simulation_rate;
        actor->trigger = 11;
        actor->methods = &stopped_methods;
    }
    else
    {
        sint16 heading = (sint16)(slide->yaw - 2048);
        release_vehicle_motion(actor);
        resume_traffic(actor, 0, heading);
    }
}

static void start_slide(ACTOR *actor, uint16 kind)
{
    FUNCTION_MARKER(0x800540E0, "1.EXE");
    actor->update = update_slide;
    actor->methods = &slide_methods;
    actor->trigger = kind;
    actor->motion->slide.delay = game_random() & 31;
}

static void apply_wheel_impulse(WHEEL_CONTACT *wheel, uint32 amount)
{
    wheel->impulse = wheel->impulse & 0xF0000000 | wheel->impulse - (amount << 16) & 0xFFFFFFF;
}

void apply_edge_impulse(WHEEL_CONTACT *wheels, uint32 mask, const WORLD_VECTOR *extent)
{
    FUNCTION_MARKER(0x8002ACCC, "1.EXE");
    static const uint32 zmask[4] = {3, 6, 192, 384};
    static const uint32 xmask[4] = {3072, 24, 48, 1536};
    for (int i = 0; i < 4; ++i)
    {
        if (wheels[i].surface & 0xF0000)
            continue;
        if (mask & zmask[i])
            apply_wheel_impulse(&wheels[i], extent->uz);
        else if (mask & xmask[i])
            apply_wheel_impulse(&wheels[i], extent->ux);
    }
}

void apply_corner_impulse(WHEEL_CONTACT *wheels, uint32 mask, const WORLD_VECTOR *extent)
{
    FUNCTION_MARKER(0x8002AF4C, "1.EXE");
    static const uint32 zmask[4] = {0x11, 0x12, 0x44, 0x48};
    static const uint32 xmask[4] = {0x81, 0x22, 0x24, 0x88};
    for (int i = 0; i < 4; ++i)
    {
        if (wheels[i].surface & 0xF0000)
            continue;
        if ((mask & zmask[i]) == zmask[i])
            apply_wheel_impulse(&wheels[i], extent->uz);
        else if ((mask & xmask[i]) == xmask[i])
            apply_wheel_impulse(&wheels[i], extent->ux);
    }
}

static void slide_edge_impact(ACTOR *actor, uint32 mask, const WORLD_VECTOR *extent)
{
    FUNCTION_MARKER(0x8002DFF8, "1.EXE");
    SLIDE_MOTION *slide = &actor->motion->slide;
    if (mask & 0x41)
        slide->spin = (sint16)(0 - (extent->uz << 4));
    if (mask & 0x208)
        slide->spin = (sint16)(0 - (extent->ux << 4));
    if (mask & 0x104)
        slide->spin = (sint16)(extent->uz << 4);
    if (mask & 0x820)
        slide->spin = (sint16)(extent->ux << 4);
    apply_edge_impulse(actor->wheels, mask, extent);
}

static void slide_corner_impact(ACTOR *actor, uint32 mask, const WORLD_VECTOR *extent)
{
    FUNCTION_MARKER(0x8002E0B4, "1.EXE");
    SLIDE_MOTION *slide = &actor->motion->slide;
    if ((mask & 0x81) == 0x81 || (mask & 0x24) == 0x24)
        slide->spin = (sint16)(extent->ux << 4);
    if ((mask & 0x48) == 0x48 || (mask & 0x12) == 0x12)
        slide->spin = (sint16)(extent->uz << 4);
    if ((mask & 0x11) == 0x11 || (mask & 0x88) == 0x88)
        slide->spin = (sint16)(0 - (extent->uz << 4));
    if ((mask & 0x22) == 0x22 || (mask & 0x44) == 0x44)
        slide->spin = (sint16)(0 - (extent->ux << 4));
    apply_corner_impulse(actor->wheels, mask, extent);
}

void hit_traffic_vehicle(ACTOR *actor, uint32 mask, const WORLD_VECTOR *vel, const WORLD_VECTOR *extent, int corner)
{
    FUNCTION_MARKER(0x8002B224, "1.EXE");
    uint16 kind = actor->trigger;
    if (kind == 13)
    {
        actor->methods->apply_vel(actor, vel);
        return;
    }
    sint32 upright = kind == 11 ? vehicle_upright(actor) : 1;
    if (kind != 12 && (kind != 11 || !upright))
    {
        uint32 speed = 40;
        if (kind != 11 || mask & 0x410)
            speed = vector_len(vel->x >> 15, vel->z >> 15);
        if (kind == 11 || mask & 0x410)
        {
            if (mask & 16)
                speed = 0 - speed;
            launch_wreck(actor, (sint16)speed, (sint16)(vel->ux >> 16), (sint16)(vel->uz >> 16), kind == 11);
            return;
        }
    }
    if (kind != 12 && kind != 14)
    {
        release_vehicle_motion(actor);
        actor->motion = (VEHICLE_MOTION *)allocate_object_block(92, sizeof(VEHICLE_MOTION));
        XASSERT(actor->motion);
        if (!actor->motion)
            abort();
        start_slide(actor, kind == 11 ? 12 : 14);
        memset(actor->wheels, 0, sizeof actor->wheels);
        reset_wheel_contacts(actor);
        MODEL_ANGLES angles = extract_rot(&actor->draw.rot, upright == 1 ? 12 : 17);
        actor->motion->slide.yaw = angles.x;
        actor->motion->slide.pitch = (angles.y & 4095) - 1025u < 2047 ? 2048 : 0;
        actor->motion->slide.roll = (angles.z & 4095) - 1025u < 2047 ? 2048 : 0;
    }
    actor->motion->slide.dx = vel->ux;
    actor->motion->slide.dz = vel->uz;
    actor->motion->slide.spin = 0;
    if (corner)
        slide_corner_impact(actor, mask, extent);
    else
        slide_edge_impact(actor, mask, extent);
}
