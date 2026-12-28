#include "sound_voices.h"
#include "map_window.h"
#include "camera_view.h"
#include "map_objects.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "psx.h"

uint32 pedestrian_effects;

static void copy_effect_pos(ACTOR *actor, const WORLD_VECTOR *pos)
{
    actor->draw.pos = *pos;
}

static void flash_at_actor(const ACTOR *src)
{
    const WORLD_VECTOR *pos = &src->draw.pos;
    start_light_flash(pos->ux - camera_view.pos.ux, pos->uy, pos->uz - camera_view.pos.uz);
}

static void expire_spr(ACTOR *actor)
{
    FUNCTION_MARKER(0x800613D0, "1.EXE");
    if (actor->effect.lifetime <= 0)
        deactivate_actor(actor);
    else
        actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
}

static void emit_ring_sprs(const WORLD_VECTOR *pos, uint32 count, sint16 lifetime, sint16 size, uint16 model)
{
    FUNCTION_MARKER(0x80061308, "1.EXE");
    while ((sint32)count > 0)
    {
        ACTOR *child = create_spr_actor(40);
        child->draw.depth_bias = 8;
        child->draw.spr.angle = 0;
        child->draw.spr.radius = size;
        copy_effect_pos(child, pos);
        child->draw.model = model;
        child->update = expire_spr;
        child->effect.lifetime = lifetime;
        child->flags |= 2;
        --count;
    }
}

static void expand_spr_ring(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061174, "1.EXE");
    uint32 step = frame_ticks;
    uint16 material = scene_model_id(30);
    if (actor->effect.ring.size < 36)
    {
        deactivate_actor(actor);
        return;
    }
    if (!actor->effect.ring.count)
    {
        xport_mips_break(7);
        return;
    }
    uint32 inc = 4096 / actor->effect.ring.count;
    uint32 angle = 4096 - inc;
    for (;;)
    {
        uint32 idx = angle & 4095;
        sint32 dx = actor->effect.ring.radius * game_sine[idx];
        sint32 dz = actor->effect.ring.radius * game_cosine[idx];
        WORLD_VECTOR pos = {actor->draw.pos.ux + (dx >> 12), actor->draw.pos.uy - 75, actor->draw.pos.uz + (dz >> 12)};
        emit_ring_sprs(&pos, 1, 1, actor->effect.ring.size, material);
        if ((sint32)angle <= 0)
            break;
        angle -= inc;
    }
    actor->effect.ring.radius = (sint16)(actor->effect.ring.radius + 50 * step);
    actor->effect.ring.count = (sint16)(actor->effect.ring.count + 2 * step);
    actor->effect.ring.size = (sint16)(actor->effect.ring.size - 5 * step);
}

void start_spr_ring(const ACTOR *src)
{
    FUNCTION_MARKER(0x8006108C, "1.EXE");
    flash_at_actor(src);
    ACTOR *actor = create_spr_actor(40);
    copy_effect_pos(actor, &src->draw.pos);
    actor->update = expand_spr_ring;
    actor->effect.ring.radius = 160;
    actor->effect.ring.count = 2;
    actor->effect.ring.size = 288;
}

static void shrink_rising_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x800617A8, "1.EXE");
    if (actor->draw.spr.radius < 30)
    {
        deactivate_actor(actor);
        return;
    }
    uint32 step = frame_ticks;
    actor->draw.pos.uy -= 12 * step;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - 10 * step);
    actor->draw.spr.angle += step * actor->effect.spark.spin;
}

static void raise_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061738, "1.EXE");
    uint32 step = frame_ticks;
    if ((sint8)actor->spark_ticks <= 0)
    {
        actor->update = shrink_rising_spark;
        return;
    }
    actor->spark_ticks -= step;
    actor->draw.pos.uy -= 12 * step;
    actor->draw.spr.angle += step * actor->effect.spark.spin;
}

static void scatter_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061628, "1.EXE");
    uint32 step = frame_ticks;
    if ((sint8)actor->spark_ticks <= 0)
    {
        if ((game_random() & 3) >= 2)
        {
            deactivate_actor(actor);
            return;
        }
        actor->effect.spark.spin >>= 1;
        actor->draw.model = scene_model_id(39);
        actor->spark_ticks = game_random() & 31;
        actor->update = raise_spark;
        return;
    }
    actor->spark_ticks -= step;
    actor->draw.pos.ux += step * actor->effect.spark.dx;
    actor->draw.pos.uz += step * actor->effect.spark.dz;
    actor->draw.pos.uy += step * actor->effect.spark.dy;
    actor->draw.spr.angle += step * actor->effect.spark.spin;
}

static void emit_sparks(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061500, "1.EXE");
    if (actor->effect.burst.remaining <= 0)
    {
        deactivate_actor(actor);
        return;
    }
    sint32 count = frame_ticks;
    while (count > 0)
    {
        ACTOR *child = create_spr_actor(40);
        child->draw.depth_bias = 8;
        child->draw.model = actor->effect.burst.model;
        child->flags |= 2;
        copy_effect_pos(child, &actor->draw.pos);
        child->draw.spr.radius = 288;
        child->update = scatter_spark;
        child->draw.spr.angle = 0;
        child->spark_ticks = 18;
        child->effect.spark.dx = (sint16)((game_random() & 31) - 16);
        child->effect.spark.dy = (sint16)(0 - (game_random() & 15));
        child->effect.spark.dz = (sint16)((game_random() & 31) - 16);
        child->effect.spark.spin = game_random() & 255;
        --actor->effect.burst.remaining;
        --count;
    }
}

void start_spr_burst(const ACTOR *src, uint16 model)
{
    FUNCTION_MARKER(0x80061418, "1.EXE");
    flash_at_actor(src);
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 8;
    actor->update = emit_sparks;
    copy_effect_pos(actor, &src->draw.pos);
    actor->effect.burst.remaining = 24;
    actor->effect.burst.model = model;
}

uint32 use_close_player_offset(const ACTOR *src)
{
    FUNCTION_MARKER(0x8003DB0C, "1.EXE");
    return (src->kind & 127u) == 1 && camera_control.follow.settled == 0 && camera_control.follow.mode == 0;
}

void emit_vehicle_sprs(const ACTOR *src)
{
    FUNCTION_MARKER(0x80063450, "1.EXE");
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(src->draw.model));
    uint32 height = (shape->len >> 1) + 20;
    if (use_close_player_offset(src))
        return;
    uint32 distance = 200, lifetime = 75, model_offset = 62;
    for (uint32 i = 0; i < 8; ++i)
    {
        distance -= 25;
        lifetime -= 5;
        model_offset -= 2;
        ACTOR *particle = create_spr_actor(40);
        particle->draw.depth_bias = 8;
        SHORT_POINT vector = {
            {0, 0, (sint16)(height + distance), 0}
        };
        transform_short_point(&src->draw.rot, &src->draw.pos, &vector, &particle->draw.pos);
        particle->update = expire_spr;
        particle->effect.lifetime = 1;
        particle->draw.spr.radius = (sint16)lifetime;
        particle->draw.spr.angle = (uint16)game_random();
        particle->draw.model = scene_model_id(model_offset / 2);
        particle->flags |= 2;
    }
}

static void animate_puff(ACTOR *actor)
{
    static const sint16 frames[] = {45, 46, 47, -1, 41, 42, 43, -1};
    FUNCTION_MARKER(0x80063008, "1.EXE");
    uint32 dt = frame_ticks;
    actor->effect.puff.delay = (sint16)(actor->effect.puff.delay - dt);
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + dt * 2);
    actor->draw.pos.uy -= dt * actor->effect.puff.rise;
    actor->draw.spr.angle += dt * actor->effect.puff.spin;
    if (actor->effect.puff.delay < 0)
    {
        sint16 idx = frames[actor->effect.puff.frame];
        if (idx < 0)
        {
            deactivate_actor(actor);
            return;
        }
        actor->draw.model = scene_model_id(idx);
        ++actor->effect.puff.frame;
    }
}

static void emit_trail_puff(ACTOR *actor)
{
    FUNCTION_MARKER(0x80062E70, "1.EXE");
    ACTOR *owner = actor->owner;
    if (owner->trail_emitter != actor || !(owner->flags & 2) && (owner->kind & 127) != 1)
    {
        deactivate_actor(actor);
        return;
    }
    if (actor->visibility < 4)
        return;
    copy_effect_pos(actor, &owner->draw.pos);
    actor->effect.emitter.delay -= (uint8)frame_ticks;
    if ((sint8)actor->effect.emitter.delay >= 0)
        return;
    uint8 frame = actor->effect.emitter.first_frame;
    ACTOR *particle = create_spr_actor(40);
    copy_effect_pos(particle, &actor->draw.pos);
    particle->draw.depth_bias = 8;
    particle->draw.spr.radius = 75;
    particle->draw.model = scene_model_id(frame ? 40 : 44);
    particle->update = animate_puff;
    particle->flags |= 2;
    particle->effect.puff.delay = (game_random() & 31) + 48;
    particle->effect.puff.spin = (sint16)((game_random() & 63) - 31);
    particle->effect.puff.rise = 8;
    particle->effect.puff.frame = frame;
    actor->effect.emitter.delay = 8;
}

static ACTOR *create_trail_emitter(ACTOR *owner, uint8 delay, uint32 alternate)
{
    FUNCTION_MARKER(0x80062DD0, "1.EXE");
    ACTOR *particle = create_child_spr(40, owner);
    copy_effect_pos(particle, &owner->draw.pos);
    particle->update = emit_trail_puff;
    particle->effect.emitter.delay = delay;
    particle->effect.emitter.first_frame = (uint16)alternate ? 4 : 0;
    return particle;
}

void start_trail_emitter(ACTOR *owner, uint32 alternate)
{
    FUNCTION_MARKER(0x80062D90, "1.EXE");
    owner->trail_emitter = create_trail_emitter(owner, 8, alternate);
}

static void spawn_surface_puff(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x800630DC, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 11;
    copy_effect_pos(actor, pos);
    actor->flags |= 2;
    actor->draw.spr.radius = 50;
    actor->draw.model = scene_model_id(44);
    actor->draw.spr.angle = (uint16)game_random();
    actor->update = animate_puff;
    actor->effect.puff.delay = 16;
    actor->flags |= 64;
    actor->effect.puff.spin = (sint16)((game_random() & 63) - 31);
    actor->effect.puff.frame = 0;
    actor->effect.puff.rise = 4;
}

static void expand_surface_spr(ACTOR *actor)
{
    FUNCTION_MARKER(0x80063258, "1.EXE");
    uint32 step = frame_ticks;
    if (actor->draw.spr.radius >= 201)
    {
        deactivate_actor(actor);
        return;
    }
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + 2 * step);
    actor->draw.pos.uy -= 2 * step;
    actor->draw.spr.angle += actor->effect.spin * step;
}

static void contract_surface_spr(ACTOR *actor)
{
    FUNCTION_MARKER(0x800633A0, "1.EXE");
    uint32 step = frame_ticks;
    if (actor->draw.spr.radius < 30)
    {
        actor->draw.spr.radius = 0;
        deactivate_actor(actor);
        return;
    }
    actor->draw.pos.uy += step;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - 2 * step);
    actor->draw.spr.angle += actor->effect.spin * step;
}

static ACTOR *create_surface_spr(const WORLD_VECTOR *pos, uint32 model, sint16 radius, ACTOR_UPDATE update)
{
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 11;
    actor->draw.model = scene_model_id(model);
    actor->flags |= 2;
    copy_effect_pos(actor, pos);
    actor->draw.spr.radius = radius;
    actor->draw.spr.angle = (uint16)game_random();
    actor->update = update;
    actor->flags |= 64;
    actor->effect.spin = (sint16)((game_random() & 63) - 31);
    return actor;
}

static void spawn_expanding_spr(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x800631A4, "1.EXE");
    create_surface_spr(pos, 170, 50, expand_surface_spr);
}

static void spawn_contracting_spr(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x800632D0, "1.EXE");
    if (game_random() & 2)
        return;
    ACTOR *actor = create_surface_spr(pos, 169, 300, contract_surface_spr);
    actor->draw.pos.uy -= 50;
}

static void emit_surface_sprs(const WORLD_VECTOR *pos, const WORLD_VECTOR *midpoint, uint32 tag)
{
    FUNCTION_MARKER(0x80061834, "1.EXE");
    tag &= 0xFE;
    if (tag == 8)
        spawn_contracting_spr(pos);
    else if (tag == 2 || tag == 16)
    {
        spawn_surface_puff(pos);
        spawn_surface_puff(midpoint);
    }
    else if (tag == 4 || tag == 64)
        spawn_expanding_spr(pos);
}

static void drift_fragment(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040DAC, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.spr.angle += step * actor->effect.spark.spin;
    actor->draw.pos.uy += step * actor->effect.spark.dy;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - (step << 2));
    actor->draw.pos.ux += step * actor->effect.spark.dx;
    actor->draw.pos.uz += step * actor->effect.spark.dz;
    if (actor->draw.spr.radius < 0)
    {
        actor->draw.spr.radius = 0;
        deactivate_actor(actor);
    }
}

static void expand_fragment_cloud(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040BC4, "1.EXE");
    for (uint32 i = 0; i < 5; ++i)
    {
        ACTOR *child = create_spr_actor(40);
        child->draw.depth_bias = 11;
        child->draw.spr.radius = (sint16)((actor->draw.spr.radius * 21760u) >> 15);
        child->draw.model = scene_model_id(44);
        child->flags |= 2;
        child->update = drift_fragment;
        uint32 dx = (game_random() & 63) - 31;
        uint32 dy = (game_random() & 63) - 31;
        uint32 dz = (game_random() & 63) - 31;
        child->draw.pos.ux = actor->draw.pos.ux + ((sint32)(dx * 163840) >> 16);
        child->draw.pos.uy = actor->draw.pos.uy + ((sint32)(dy * 163840) >> 16);
        child->draw.pos.uz = actor->draw.pos.uz + ((sint32)(dz * 163840) >> 16);
        child->effect.spark.dx = (sint16)((sint32)(dx * 22784) >> 16);
        child->effect.spark.dy = (sint16)((sint32)(dy * 22784) >> 16);
        child->effect.spark.dz = (sint16)((sint32)(dz * 22784) >> 16);
        child->effect.spark.spin = (sint16)((game_random() & 31) - 15);
    }
    deactivate_actor(actor);
}

void start_fragment_cloud(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80040B54, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 11;
    actor->draw.spr.radius = 288;
    copy_effect_pos(actor, pos);
    actor->update = expand_fragment_cloud;
}

static void drop_fragment(ACTOR *actor)
{
    FUNCTION_MARKER(0x80062CA0, "1.EXE");
    uint32 tick = frame_ticks;
    actor->draw.pos.ux += tick * actor->effect.fragment.dx;
    actor->draw.pos.uy += tick * actor->effect.fragment.dy;
    actor->effect.fragment.dy = (sint16)(actor->effect.fragment.dy + tick);
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - (tick << 1));
    actor->draw.pos.uz += tick * actor->effect.fragment.dz;
    actor->draw.spr.angle += tick * actor->effect.fragment.spin;
    if (actor->draw.spr.radius < 0 || actor->effect.fragment.floor < actor->draw.pos.y)
        deactivate_actor(actor);
}

uint32 emit_falling_fragments(const WORLD_VECTOR *pos, uint16 material, uint32 scale, uint32 count)
{
    FUNCTION_MARKER(0x80062B3C, "1.EXE");
    sint32 remaining = (sint16)count;
    sint32 multiplier = (sint32)scale >> 8;
    uint32 result = 0;
    while (remaining > 0)
    {
        ACTOR *child = create_spr_actor(40);
        child->draw.depth_bias = 11;
        child->draw.model = material;
        child->flags |= 2;
        copy_effect_pos(child, pos);
        child->effect.fragment.floor = (sint16)pos->uy;
        child->draw.spr.radius = 200;
        child->draw.spr.angle = (uint16)game_random();
        child->update = drop_fragment;
        uint32 dx = ((sint16)((game_random() & 255) + 0xFF81));
        uint32 dy = ((sint16)(0xFF01 - (game_random() & 127)));
        uint32 dz = ((sint16)((game_random() & 255) + 0xFF81));
        child->effect.fragment.dx = (sint16)((sint32)((dx << 8) * multiplier) >> 16);
        child->effect.fragment.dy = (sint16)((sint32)((dy << 8) * multiplier) >> 16);
        child->effect.fragment.dz = (sint16)((sint32)((dz << 8) * multiplier) >> 16);
        result = game_random() + 129;
        child->effect.fragment.spin = (sint8)result;
        --remaining;
    }
    return result;
}

uint32 emit_col_fragments(const ACTOR *object)
{
    FUNCTION_MARKER(0x80062B08, "1.EXE");
    return emit_falling_fragments(&object->draw.pos, scene_model_id(175), 5242, 24);
}

static void shrink_trail_spr(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040AEC, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - step * 2);
    actor->draw.spr.angle += step * actor->effect.trail.spin;
    if (actor->draw.spr.radius < 20)
        deactivate_actor(actor);
}

static void hold_trail_spr(ACTOR *actor)
{
    FUNCTION_MARKER(0x800409E4, "1.EXE");
    uint32 step = frame_ticks;
    actor->effect.trail.delay = (sint16)(actor->effect.trail.delay - step);
    actor->draw.spr.angle += step * actor->effect.trail.spin;
    if (actor->effect.trail.delay < 0)
        actor->update = shrink_trail_spr;
}

static void animate_trail_spr(ACTOR *actor)
{
    static const sint16 frames[] = {45, 46, 47, -1};
    FUNCTION_MARKER(0x80040A38, "1.EXE");
    uint32 step = frame_ticks;
    actor->effect.trail.delay = (sint16)(actor->effect.trail.delay - step);
    actor->draw.spr.angle += step * actor->effect.trail.spin;
    if (actor->effect.trail.delay < 0)
    {
        actor->effect.trail.delay = 5;
        sint16 model = frames[actor->effect.trail.frame];
        if (model < 0)
        {
            deactivate_actor(actor);
            return;
        }
        actor->draw.model = scene_model_id(model);
        ++actor->effect.trail.frame;
    }
}

static void finish_trail_growth(uint32 step, ACTOR *actor, uint32 rot)
{
    FUNCTION_MARKER(0x80040964, "1.EXE");
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + step * 5);
    actor->draw.spr.angle += rot;
    if (actor->draw.spr.radius > actor->effect.trail.limit)
    {
        actor->draw.spr.radius = actor->effect.trail.limit;
        if (actor->effect.trail.delay)
            actor->update = hold_trail_spr;
        else
        {
            actor->effect.trail.frame = 0;
            actor->update = animate_trail_spr;
        }
    }
}

static void grow_trail_to_limit(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004094C, "1.EXE");
    uint32 step = frame_ticks;
    finish_trail_growth(step, actor, step * actor->effect.trail.spin);
}

static void grow_trail_to_three_quarters(ACTOR *actor)
{
    FUNCTION_MARKER(0x800408C0, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + step * 5);
    actor->draw.spr.angle += step * actor->effect.trail.spin;
    if (actor->draw.spr.radius > (sint32)(actor->effect.trail.limit * 768u) >> 10)
    {
        actor->update = grow_trail_to_limit;
        actor->draw.model = scene_model_id(44);
    }
}

static void grow_trail_to_half(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040840, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + step * 5);
    actor->draw.spr.angle += step * actor->effect.trail.spin;
    if (actor->draw.spr.radius > actor->effect.trail.limit >> 1)
    {
        actor->update = grow_trail_to_three_quarters;
        actor->draw.model = scene_model_id(30);
    }
}

static void start_trail_growth(ACTOR *actor)
{
    FUNCTION_MARKER(0x800407C0, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + step * 5);
    actor->draw.spr.angle += step * actor->effect.trail.spin;
    if (actor->draw.spr.radius > actor->effect.trail.spin >> 2)
    {
        actor->update = grow_trail_to_half;
        actor->draw.model = scene_model_id(27);
    }
}

static ACTOR *create_trail_spr(sint16 limit, uint16 model, sint16 delay)
{
    FUNCTION_MARKER(0x800621A4, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 11;
    actor->draw.spr.radius = 50;
    actor->effect.trail.limit = limit;
    actor->effect.trail.spin = (sint16)((game_random() & 63) - 31);
    actor->effect.trail.delay = delay;
    actor->update = start_trail_growth;
    actor->draw.model = model;
    actor->flags |= 0x42;
    return actor;
}

static SHORT_POINT point_difference(const WORLD_VECTOR *start, const WORLD_VECTOR *end)
{
    FUNCTION_MARKER(0x80061D90, "1.EXE");
    SHORT_POINT delta = {0};
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        delta.axis[axis] = (sint16)(start->axis[axis] - end->axis[axis]);
    }
    return delta;
}

static void point_midpoint(const WORLD_VECTOR *start, const WORLD_VECTOR *end, WORLD_VECTOR *output)
{
    FUNCTION_MARKER(0x80061DD0, "1.EXE");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        output->axis[axis] = (sint32)(start->axis[axis] + end->axis[axis]) >> 1;
    }
}

static void fill_projectile_trail(WORLD_VECTOR *start, const WORLD_VECTOR *end, uint16 model, uint32 spacing, sint16 limit, sint16 delay)
{
    FUNCTION_MARKER(0x80062240, "1.EXE");
    SHORT_POINT vector = {
        {0, 0, (sint16)(0 - spacing), 0}
    };
    GAME_ROTATION matrix = {0};
    SHORT_POINT delta = point_difference(start, end);
    uint32 horizontal = vector_len(delta.x, delta.z);
    sint32 distance = vector_len(horizontal, delta.y);
    uint32 yaw = vector_bearing(delta.x, delta.z);
    uint32 pitch = 0 - vector_bearing(delta.y, horizontal);
    while ((sint32)spacing < distance)
    {
        ACTOR *particle = create_trail_spr(limit, model, delay);
        WORLD_VECTOR pos = *start;
        make_pitch_yaw_rot(pitch, yaw, &matrix);
        transform_short_point(&matrix, &pos, &vector, start);
        point_midpoint(&pos, start, &particle->draw.pos);
        distance -= (sint32)spacing;
    }
}

uint32 update_projectile_trail(ACTOR *actor, uint16 model, uint32 spacing, sint16 limit, sint16 delay)
{
    FUNCTION_MARKER(0x800620A4, "1.EXE");
    WORLD_VECTOR end;
    SHORT_POINT vector = {
        {0, 0, (sint16)spacing, 0}
    };
    transform_short_point(&actor->draw.rot, &actor->draw.pos, &vector, &end);
    if (actor->trail.initialized & 1)
    {
        fill_projectile_trail(&actor->trail.pos, &end, model, spacing, limit, delay);
        return 0;
    }
    actor->trail.initialized = 1;
    actor->trail.pos = end;
    return end.uz;
}

static uint8 track_surface(uint8 material, uint32 forced)
{
    FUNCTION_MARKER(0x800618D4, "1.EXE");
    if (material == 8)
        return 16;
    if (material == 9)
        return 8;
    if (material == 51)
        return 32;
    if (material == 1)
        return forced ? 4 : 64;
    return 2;
}

static uint8 track_tag(uint8 material, uint8 prev, uint32 forced)
{
    FUNCTION_MARKER(0x80061938, "1.EXE");
    return track_surface(material, forced) | prev & 1;
}

static sint16 track_lifetime(uint8 surface, uint8 kind)
{
    FUNCTION_MARKER(0x8006197C, "1.EXE");
    surface &= 0xFE;
    if (surface == 16)
        return 16;
    if (surface == 8 || surface == 64)
        return 1;
    return kind == 15 || kind == 7 || kind == 8 || !kind ? 256 : 512;
}

static uint16 track_model(uint8 surface)
{
    FUNCTION_MARKER(0x800619FC, "1.EXE");
    switch (surface & 0xFE)
    {
        case 8:
        case 64:
            return 0;
        case 4:
            return scene_model_id(172);
        case 16:
            return scene_model_id(173);
        case 32:
            return scene_model_id(171);
        default:
            return scene_model_id(101);
    }
}

static void expire_track(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061FAC, "1.EXE");
    if (actor->effect.lifetime < 0)
        deactivate_actor(actor);
    else
        actor->effect.lifetime = (sint16)(actor->effect.lifetime - (uint16)frame_ticks);
}

static void narrow_track(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061FF8, "1.EXE");
    sint32 scale = actor->effect.track_scale;
    if (scale < 500)
    {
        deactivate_actor(actor);
        return;
    }
    sint16 *matrix = actor->draw.rot.coefficient;
    for (sint32 row = 6; row >= 0; row -= 3)
    {
        matrix[row + 1] = (sint16)((matrix[row + 1] * scale) >> 12);
        matrix[row] = (sint16)((matrix[row] * scale) >> 12);
    }
    actor->effect.track_scale = (sint16)(scale - 100 * frame_ticks);
}

uint32 is_wheel_track(const ACTOR *actor)
{
    return actor->update == narrow_track || actor->update == expire_track;
}

static ACTOR *create_track_seg(sint16 lifetime, uint16 model, uint8 tag)
{
    FUNCTION_MARKER(0x80061CE4, "1.EXE");
    ACTOR *actor = create_model_actor(56);
    actor->draw.depth_bias = 10;
    if (model)
    {
        actor->draw.model = model;
        actor->flags |= 2;
    }
    actor->flags |= 64;
    if ((tag & 0xFE) == 16)
    {
        actor->update = narrow_track;
        actor->effect.track_scale = 4096;
    }
    else
    {
        actor->update = expire_track;
        actor->effect.lifetime = lifetime;
    }
    return actor;
}

static void extend_wheel_track(WORLD_VECTOR *start, const WORLD_VECTOR *end, sint16 lifetime, uint16 model, uint8 tag)
{
    FUNCTION_MARKER(0x80061E1C, "1.EXE");
    const SHORT_POINT step = {
        {0, 0, -200, 0}
    };
    SHORT_POINT delta = point_difference(start, end);
    uint32 distance = vector_len(delta.x, delta.z);
    while ((sint32)distance >= 201)
    {
        ACTOR *particle = create_track_seg(lifetime, model, tag);
        distance -= 200;
        uint32 yaw = vector_bearing(delta.x, delta.z);
        GAME_ROTATION matrix = {0};
        make_yaw_rot(yaw, &matrix);
        WORLD_VECTOR prev = *start;
        transform_short_point(&matrix, &prev, &step, start);
        start->uy = 0 - terrain_height(start, NULL, NULL, NULL);
        uint32 pitch = vector_bearing(start->uy - prev.uy, 200);
        make_pitch_yaw_rot(pitch, yaw, &particle->draw.rot);
        point_midpoint(&prev, start, &particle->draw.pos);
        emit_surface_sprs(&prev, &particle->draw.pos, tag);
    }
}

void update_wheel_tracks(ACTOR *actor, const uint8 *materials, uint32 force_mask, uint32 excluded_mask, uint32 count)
{
    FUNCTION_MARKER(0x80061A78, "1.EXE");
    XASSERT(count == 2 || count == 4);
    if (actor->visibility < 4)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            actor->track_tags[i] = 0;
        }
        return;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 bit = 1u << i;
        uint32 forced = force_mask & bit;
        if (!(excluded_mask & bit))
        {
            uint8 tag = track_tag(materials[i], actor->track_tags[i], forced);
            uint8 surface = tag & 0xFE;
            if (forced || surface == 64 || surface == 8 || surface == 16)
            {
                sint16 lifetime = track_lifetime(tag, actor->kind & 127);
                uint16 model = track_model(tag);
                WORLD_VECTOR local;
                const SHORT_POINT *corner = &scaled_col_shape(col_shape_id(actor->draw.model))->corners[i];
                transform_short_point(&actor->draw.rot, &actor->draw.pos, corner, &local);
                transform_next_point(corner, &local);
                if (tag & 1)
                    extend_wheel_track(&actor->tracks[i], &local, lifetime, model, tag);
                else
                {
                    tag |= 1;
                    local.uy = 0 - terrain_height(&local, NULL, NULL, NULL);
                    actor->tracks[i] = local;
                }
                actor->track_tags[i] = tag;
                continue;
            }
        }
        actor->track_tags[i] = 0;
    }
}

static ACTOR *create_explosion_spr(const WORLD_VECTOR *pos, uint16 model, sint16 radius, ACTOR_UPDATE update)
{
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 8;
    actor->draw.spr.radius = radius;
    actor->draw.spr.angle = 0;
    actor->flags |= 2;
    actor->draw.model = model;
    copy_effect_pos(actor, pos);
    actor->update = update;
    return actor;
}

static void move_explosion_spr(ACTOR *actor)
{
    uint32 step = frame_ticks;
    actor->spark_ticks -= step;
    actor->draw.pos.ux += step * actor->effect.spark.dx;
    actor->draw.pos.uy += step * actor->effect.spark.dy;
    actor->draw.pos.uz += step * actor->effect.spark.dz;
    actor->draw.spr.angle += step * actor->effect.spark.spin;
}

static void shrink_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005EFBC, "1.EXE");
    move_explosion_spr(actor);
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - 2 * frame_ticks);
    if ((sint8)actor->spark_ticks < 0 || actor->draw.spr.radius < 0)
    {
        actor->draw.spr.radius = 0;
        deactivate_actor(actor);
    }
}

void emit_shrinking_sparks(const ACTOR *src)
{
    FUNCTION_MARKER(0x8005EEC0, "1.EXE");
    for (uint32 i = 0; i < 15; ++i)
    {
        ACTOR *actor = create_explosion_spr(&src->draw.pos, scene_model_id(44), 50, shrink_spark);
        actor->spark_ticks = (game_random() & 63) + 6;
        actor->effect.spark.dx = (sint16)((game_random() & 15) - 7);
        actor->effect.spark.dy = (sint16)((game_random() & 15) - 7);
        actor->effect.spark.dz = (sint16)((game_random() & 15) - 7);
        actor->effect.spark.spin = game_random() & 255;
    }
}

static void fade_explosion_smoke(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F4E4, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.pos.uy -= step * 12;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - step * 10);
    actor->draw.spr.angle += step * actor->effect.spark.spin;
    if (actor->draw.spr.radius < 30)
    {
        actor->draw.spr.radius = 0;
        deactivate_actor(actor);
    }
}

static void raise_explosion_smoke(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F478, "1.EXE");
    uint32 step = frame_ticks;
    actor->spark_ticks -= step;
    actor->draw.pos.uy -= step * 12;
    actor->draw.spr.angle += step * actor->effect.spark.spin;
    if ((sint8)actor->spark_ticks < 0)
        actor->update = fade_explosion_smoke;
}

static void raise_fireball(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F3B8, "1.EXE");
    uint32 step = frame_ticks;
    actor->spark_ticks -= step;
    actor->draw.pos.uy -= step * actor->effect.spark.dy;
    actor->effect.spark.dy = (sint16)(actor->effect.spark.dy + 2 * step);
    actor->draw.spr.angle += step * actor->effect.spark.spin;
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->spark_ticks = game_random() & 31;
        actor->effect.spark.spin >>= 1;
        actor->draw.model = scene_model_id(39);
        actor->update = raise_explosion_smoke;
    }
}

static void drift_fireball(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F2D8, "1.EXE");
    move_explosion_spr(actor);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->effect.spark.dy = 2;
        actor->spark_ticks = game_random() & 15;
        actor->draw.model = scene_model_id(30);
        actor->update = raise_fireball;
    }
}

static void spread_fireball(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F1E0, "1.EXE");
    move_explosion_spr(actor);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->spark_ticks = game_random() & 7;
        actor->update = drift_fireball;
        actor->effect.spark.dx >>= 2;
        actor->effect.spark.dy >>= 2;
        actor->effect.spark.dz >>= 2;
    }
}

static void emit_fireballs(const WORLD_VECTOR *pos, sint32 count, uint8 ticks)
{
    while (count > 0)
    {
        ACTOR *actor = create_explosion_spr(pos, scene_model_id(31), 288, spread_fireball);
        actor->spark_ticks = ticks;
        actor->effect.spark.dx = (sint16)((game_random() & 31) - 16);
        actor->effect.spark.dy = (sint16)(0 - (game_random() & 15));
        actor->effect.spark.dz = (sint16)((game_random() & 31) - 16);
        actor->effect.spark.spin = game_random() & 255;
        --count;
    }
}

void start_fireball(const ACTOR *src)
{
    FUNCTION_MARKER(0x8005F080, "1.EXE");
    flash_at_actor(src);
    emit_fireballs(&src->draw.pos, 10, 16);
}

static void emit_small_fireballs(const ACTOR *src, uint16 model, sint16 radius, uint8 ticks)
{
    FUNCTION_MARKER(0x8005F598, "1.EXE");
    for (uint32 i = 0; i < 10; ++i)
    {
        ACTOR *actor = create_explosion_spr(&src->draw.pos, model, radius, spread_fireball);
        actor->spark_ticks = ticks;
        actor->effect.spark.dx = (sint16)((game_random() & 15) - 7);
        actor->effect.spark.dy = (sint16)(0 - (game_random() & 7));
        actor->effect.spark.dz = (sint16)((game_random() & 15) - 7);
        actor->effect.spark.spin = game_random() & 255;
    }
}

void start_small_fireball(const ACTOR *src)
{
    FUNCTION_MARKER(0x8005F568, "1.EXE");
    emit_small_fireballs(src, scene_model_id(23), 100, 12);
}

static void emit_offset_fireballs(const ACTOR *src)
{
    FUNCTION_MARKER(0x8005F7F0, "1.EXE");
    WORLD_VECTOR pos;
    pos.ux = src->draw.pos.ux - 255 + (game_random() & 511);
    pos.uy = src->draw.pos.uy - (game_random() & 511);
    pos.uz = src->draw.pos.uz - 255 + (game_random() & 511);
    emit_fireballs(&pos, 9, 32);
}

static void repeat_explosions(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F774, "1.EXE");
    uint32 step = frame_ticks;
    actor->effect.explosions.delay = (sint16)(actor->effect.explosions.delay - step);
    actor->effect.explosions.remaining = (sint16)(actor->effect.explosions.remaining - step);
    if (actor->effect.explosions.delay < 0)
    {
        emit_offset_fireballs(actor);
        actor->effect.explosions.delay = game_random() & 15;
    }
    if (actor->effect.explosions.remaining < 0)
        deactivate_actor(actor);
}

void start_repeated_explosions(const ACTOR *src)
{
    FUNCTION_MARKER(0x8005F69C, "1.EXE");
    flash_at_actor(src);
    ACTOR *actor = create_spr_actor(40);
    copy_effect_pos(actor, &src->draw.pos);
    actor->update = repeat_explosions;
    actor->effect.explosions.remaining = 48;
    actor->effect.explosions.delay = -1;
}

static void finish_blast_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FF38, "1.EXE");
    if (actor->effect.flame.delay <= 0)
        deactivate_actor(actor);
    else
        actor->effect.flame.delay = (sint16)(actor->effect.flame.delay - frame_ticks);
}

static void rotate_blast_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FEC0, "1.EXE");
    uint32 step = frame_ticks;
    if (actor->effect.flame.delay <= 0)
    {
        actor->effect.flame.delay = 4;
        actor->update = finish_blast_flame;
        actor->draw.model = scene_model_id(30);
    }
    else
    {
        actor->effect.flame.delay = (sint16)(actor->effect.flame.delay - 2 * step);
        actor->draw.spr.angle += step * actor->effect.flame.spin;
    }
}

static void emit_blast_flames(const WORLD_VECTOR *pos, sint32 count, sint16 delay)
{
    FUNCTION_MARKER(0x8005FDFC, "1.EXE");
    while (count > 0)
    {
        ACTOR *actor = create_explosion_spr(pos, scene_model_id(31), 288, rotate_blast_flame);
        actor->effect.flame.delay = delay;
        actor->effect.flame.spin = game_random() & 255;
        --count;
    }
}

static void emit_column_fireballs(const WORLD_VECTOR *pos, sint32 count)
{
    FUNCTION_MARKER(0x8005FF80, "1.EXE");
    emit_fireballs(pos, count, 16);
}

static void finish_blast_column(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FD2C, "1.EXE");
    uint32 is = frame_ticks;
    while ((sint32)is > 0)
    {
        --actor->spark_ticks;
        --actor->effect.column.delay;
        if ((sint8)actor->spark_ticks <= 0)
        {
            deactivate_actor(actor);
            return;
        }
        // the original drains the timer in one active frame
        ++is;
        if (actor->effect.column.delay < 0)
        {
            WORLD_VECTOR pos;
            pos.ux = actor->draw.pos.ux - 383 + (game_random() & 0x2FF);
            pos.uz = actor->draw.pos.uz - 383 + (game_random() & 0x2FF);
            pos.uy = actor->draw.pos.uy;
            emit_column_fireballs(&pos, 8);
            actor->effect.column.delay = 3;
        }
    }
}

static void raise_blast_column(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FC64, "1.EXE");
    uint32 step = frame_ticks;
    for (uint32 i = 0; i < step; ++i)
    {
        --actor->spark_ticks;
        WORLD_VECTOR pos = {actor->draw.pos.ux, (uint32)actor->effect.column.height, actor->draw.pos.uz};
        actor->effect.column.height = (sint16)(actor->effect.column.height - 96);
        emit_blast_flames(&pos, 1, 40);
        if ((sint8)actor->spark_ticks < 0)
        {
            actor->spark_ticks = 16;
            actor->effect.column.delay = 0;
            actor->update = finish_blast_column;
            actor->draw.pos.uy = actor->effect.column.height - 31;
            return;
        }
    }
}

static void expand_blast_wave(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FA24, "1.EXE");
    game_random();
    uint32 frames = frame_ticks;
    while (frames > 0)
    {
        --frames;
        if (actor->effect.wave.remaining == 24)
        {
            ACTOR *column = create_explosion_spr(&actor->draw.pos, scene_model_id(31), 288, raise_blast_column);
            column->spark_ticks = 16;
            column->effect.column.delay = 0;
            game_random();
            column->effect.column.height = (sint16)(actor->draw.pos.uy - 100);
        }
        --actor->effect.wave.remaining;
        --actor->spark_ticks;
        if ((sint8)actor->effect.wave.remaining <= 0)
        {
            deactivate_actor(actor);
            return;
        }
        if ((sint8)actor->spark_ticks < 0)
        {
            sint32 step = 4096 / actor->effect.wave.count;
            for (sint32 angle = 4096 - step;; angle -= step)
            {
                uint32 idx = angle & 4095;
                sint32 radius = actor->effect.wave.radius;
                WORLD_VECTOR pos = {actor->draw.pos.ux + ((radius * game_sine[idx]) >> 12), actor->draw.pos.uy - 100, actor->draw.pos.uz + ((radius * game_cosine[idx]) >> 12)};
                emit_blast_flames(&pos, 1, game_random() & 15);
                if (angle <= 0)
                    break;
            }
            actor->spark_ticks = 1;
            actor->effect.wave.radius += 160;
            actor->effect.wave.count += 3;
        }
    }
}

void start_blast_wave(const ACTOR *src)
{
    FUNCTION_MARKER(0x8005F920, "1.EXE");
    flash_at_actor(src);
    ACTOR *actor = create_spr_actor(40);
    copy_effect_pos(actor, &src->draw.pos);
    actor->update = expand_blast_wave;
    actor->effect.wave.remaining = 24;
    actor->spark_ticks = 0;
    game_random();
    actor->effect.wave.radius = 160;
    actor->effect.wave.count = 4;
}

static void direct_debris_vel(SHORT_POINT *vel, const WORLD_VECTOR *dir)
{
    FUNCTION_MARKER(0x8005EE38, "1.EXE");
    uint32 angle = vector_bearing(dir->uz, dir->ux);
    uint32 bearing = vector_bearing(vel->z, vel->x);
    if (game_cosine[angle - bearing & 4095] < 0)
    {
        vel->z = (sint16)-vel->z;
        vel->x = (sint16)-vel->x;
    }
}

static SHORT_POINT random_debris_vel(uint32 factor, uint32 rise)
{
    uint32 x = (game_random() & 31) - 15;
    uint32 y = (game_random() & 31) + rise;
    uint32 z = (game_random() & 31) - 15;
    SHORT_POINT vel = {0};
    vel.x = (sint16)((sint32)((x << 8) * factor) >> 16);
    vel.y = (sint16)((sint32)((y << 8) * factor) >> 16);
    vel.z = (sint16)((sint32)((z << 8) * factor) >> 16);
    return vel;
}

static void fade_spark_trail(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061018, "1.EXE");
    if (actor->draw.spr.radius < 31)
    {
        deactivate_actor(actor);
        return;
    }
    uint32 step = frame_ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - step * 10);
    actor->draw.spr.angle += step * actor->effect.spin;
}

static void create_spark_trail(const ACTOR *src, uint16 model, sint16 size)
{
    FUNCTION_MARKER(0x80060F6C, "1.EXE");
    ACTOR *actor = create_explosion_spr(&src->draw.pos, model, size, fade_spark_trail);
    actor->effect.spin = (sint16)((game_random() & 127) - 63);
}

static void move_trailing_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060E20, "1.EXE");
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR prev = *pos;
    uint32 ticks = frame_ticks;
    SHORT_POINT *vel = &actor->effect.tracer.vel;
    for (uint32 i = 0; i < ticks; ++i)
    {
        pos->ux += vel->x;
        pos->uy -= vel->y;
        pos->uz += vel->z;
        --vel->y;
        if (actor->effect.tracer.delay < 0)
        {
            create_spark_trail(actor, scene_model_id(23), 100);
            create_spark_trail(actor, scene_model_id(30), 200);
            actor->effect.tracer.delay = 1;
        }
        --actor->effect.tracer.delay;
    }
    actor->effect.tracer.lifetime = (sint16)(actor->effect.tracer.lifetime - ticks);
    actor->draw.spr.angle += ticks * actor->effect.tracer.spin;
    if ((uint16)resolve_ground_contact(&prev, pos) || actor->effect.tracer.lifetime < 0)
        deactivate_actor(actor);
}

static void create_trailing_spark(const ACTOR *src, const WORLD_VECTOR *dir, sint16 lifetime, uint32 factor, uint32 rise)
{
    ACTOR *actor = create_spr_actor(40);
    actor->draw.depth_bias = 8;
    actor->draw.spr.radius = 288;
    actor->draw.spr.angle = 0;
    copy_effect_pos(actor, &src->draw.pos);
    actor->update = move_trailing_spark;
    actor->effect.tracer.vel = random_debris_vel(factor, rise);
    if (dir)
        direct_debris_vel(&actor->effect.tracer.vel, dir);
    actor->effect.tracer.lifetime = lifetime;
    actor->effect.tracer.spin = (sint8)(game_random() + 129);
    actor->effect.tracer.delay = 1;
}

void emit_trailing_sparks(const ACTOR *src, const WORLD_VECTOR *dir, sint16 lifetime, uint32 force, sint32 count)
{
    FUNCTION_MARKER(0x80060B84, "1.EXE");
    for (sint32 i = 0; i < count; ++i)
    {
        create_trailing_spark(src, dir, lifetime, (sint32)force >> 8, 7);
    }
}

void emit_directed_spark(const ACTOR *src, const WORLD_VECTOR *dir)
{
    FUNCTION_MARKER(0x80060D20, "1.EXE");
    create_trailing_spark(src, dir, 128, 256, 15);
}

static void move_debris(ACTOR *actor, uint32 ticks)
{
    make_pitch_yaw_rot(actor->effect.debris.pitch, actor->effect.debris.yaw, &actor->draw.rot);
    actor->effect.debris.pitch += ticks * actor->effect.debris.pitch_speed;
    actor->effect.debris.yaw += ticks * actor->effect.debris.yaw_speed;
    actor->draw.pos.ux += ticks * actor->effect.debris.vel.x;
    actor->draw.pos.uy -= ticks * actor->effect.debris.vel.y;
    actor->draw.pos.uz += ticks * actor->effect.debris.vel.z;
}

static void drop_debris(ACTOR *actor)
{
    FUNCTION_MARKER(0x80062588, "1.EXE");
    uint32 ticks = frame_ticks;
    if (actor->effect.debris.floor < actor->draw.pos.y)
    {
        deactivate_actor(actor);
        return;
    }
    move_debris(actor, ticks);
    actor->effect.debris.vel.y = (sint16)(actor->effect.debris.vel.y - ticks);
}

static ACTOR *create_debris(const WORLD_VECTOR *pos, uint16 model, ACTOR_UPDATE update, IMPACT_SOUND *sound)
{
    ACTOR *actor = create_model_actor(60);
    if (sound)
        impact_sound_from_allocation(sound);
    copy_effect_pos(actor, pos);
    actor->draw.model = model;
    actor->flags |= 2;
    actor->draw.depth_bias = 11;
    actor->update = update;
    actor->effect.debris.pitch = (uint16)game_random();
    actor->effect.debris.yaw = (uint16)game_random();
    actor->effect.debris.pitch_speed = (sint8)(game_random() + 129);
    actor->effect.debris.yaw_speed = (sint16)((game_random() & 255) - 127);
    return actor;
}

uint32 emit_ground_debris(const WORLD_VECTOR *pos, uint16 model, uint32 force, uint32 count, IMPACT_SOUND *sound)
{
    FUNCTION_MARKER(0x800623F8, "1.EXE");
    uint32 result = count << 16;
    uint32 ground = 0 - terrain_height(pos, NULL, NULL, sound);
    if (!ground)
        return result;
    for (sint32 i = 0; i < (sint16)count; ++i)
    {
        ACTOR *actor = create_debris(pos, model, drop_debris, sound);
        actor->effect.debris.floor = (sint16)ground;
        actor->effect.debris.vel = random_debris_vel((sint32)force >> 8, 7);
        result = actor->effect.debris.vel.z;
    }
    return result;
}

static sint16 damp_debris_speed(sint16 speed)
{
    return speed == -1 ? 0 : (sint16)(speed >> 1);
}

static void bounce_debris(ACTOR *actor)
{
    FUNCTION_MARKER(0x800628E4, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->effect.debris.lifetime = (sint16)(actor->effect.debris.lifetime - ticks);
    if (actor->effect.debris.lifetime < 0)
    {
        deactivate_actor(actor);
        return;
    }
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR prev = *pos;
    move_debris(actor, ticks);
    SHORT_POINT *vel = &actor->effect.debris.vel;
    if ((uint16)resolve_ground_contact(&prev, pos))
    {
        actor->effect.debris.pitch_speed = (sint8)damp_debris_speed(actor->effect.debris.pitch_speed);
        actor->effect.debris.yaw_speed = damp_debris_speed(actor->effect.debris.yaw_speed);
        vel->x = damp_debris_speed(vel->x);
        vel->z = damp_debris_speed(vel->z);
        vel->y = (sint16) - (vel->y >> 1);
        if (vel->y < (sint32)ticks)
        {
            deactivate_actor(actor);
            return;
        }
    }
    vel->y = (sint16)(vel->y - ticks);
}

uint32 emit_bouncing_debris(const WORLD_VECTOR *pos, const WORLD_VECTOR *dir, uint16 directed, uint16 model, sint16 lifetime, uint32 force, sint16 count)
{
    FUNCTION_MARKER(0x8006268C, "1.EXE");
    uint32 result = force;
    for (sint32 i = 0; i < count; ++i)
    {
        ACTOR *actor = create_debris(pos, model, bounce_debris, NULL);
        actor->effect.debris.lifetime = lifetime;
        SHORT_POINT vel = random_debris_vel((sint32)force >> 8, directed ? 15 : 7);
        if (directed && dir)
            direct_debris_vel(&vel, dir);
        actor->effect.debris.vel = vel;
        result = directed ? (uint16)vel.z : (uint32)vel.z;
    }
    return result;
}

static void smoke_fade(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060878, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->draw.pos.uy -= 12 * ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - 10 * ticks);
    actor->draw.spr.angle += ticks * actor->effect.smoke.spin;
    if (actor->draw.spr.radius < 30)
        deactivate_actor(actor);
}

static void smoke_rise(ACTOR *actor)
{
    FUNCTION_MARKER(0x8006080C, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->effect.smoke.speed = (sint16)(actor->effect.smoke.speed - ticks);
    actor->draw.pos.uy -= 12 * ticks;
    actor->draw.spr.angle += ticks * actor->effect.smoke.spin;
    if (actor->effect.smoke.speed < 0)
        actor->update = smoke_fade;
}

static void flame_rise(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060738, "1.EXE");
    uint32 ticks = frame_ticks;
    sint32 movement = ticks * actor->effect.smoke.speed;
    actor->effect.smoke.speed = (sint16)(actor->effect.smoke.speed + 2 * ticks);
    actor->draw.pos.uy -= movement / 3;
    actor->draw.spr.angle += ticks * actor->effect.smoke.spin;
    if (actor->effect.smoke.speed > actor->effect.smoke.threshold >> 1)
    {
        actor->update = smoke_rise;
        actor->draw.model = scene_model_id(39);
        actor->effect.smoke.speed = (game_random() & 15) + 32;
    }
}

static ACTOR *fire_create(const WORLD_VECTOR *pos, sint16 radius, ACTOR_UPDATE update)
{
    ACTOR *actor = create_explosion_spr(pos, scene_model_id(31), radius, update);
    actor->draw.depth_bias = 11;
    actor->voice = -1;
    return actor;
}

static void fire_emit(const ACTOR *src, sint16 radius, uint32 spread, sint16 threshold, uint32 vary)
{
    ACTOR *flame = fire_create(&src->draw.pos, radius, flame_rise);
    flame->draw.pos.ux += (game_random() & spread) - (spread >> 1);
    flame->draw.pos.uz += (game_random() & spread) - (spread >> 1);
    flame->effect.smoke.speed = 0;
    flame->effect.smoke.threshold = threshold;
    if (vary)
        flame->effect.smoke.threshold += game_random() & 127;
    flame->effect.smoke.spin = (sint16)((game_random() & 127) - 64);
}

static void fire_expire(ACTOR *actor, uint32 hide_placement)
{
    actor->effect.fire.remaining = (sint16)(actor->effect.fire.remaining - frame_ticks * 8);
    if (actor->effect.fire.remaining < 0)
    {
        if (hide_placement)
            hide_map_placement(actor->effect.fire.placement);
        sound_stop_loop(&actor->voice);
        deactivate_actor(actor);
    }
}

static void fire_emit_placement(ACTOR *actor, sint32 count, sint16 speed)
{
    FUNCTION_MARKER(0x80060154, "1.EXE");
    for (sint32 i = 0; i < count; ++i)
    {
        fire_emit(actor, 288, 511, speed, 0);
    }
    fire_expire(actor, 1);
}

static void fire_update_placement(ACTOR *actor)
{
    FUNCTION_MARKER(0x8006027C, "1.EXE");
    actor->spark_ticks += frame_ticks;
    sint32 count = (sint8)actor->spark_ticks / 3;
    if (count)
        actor->spark_ticks = 0;
    sound_start_loop(actor, &actor->voice, 2048, 16);
    fire_emit_placement(actor, count, (sint16)(actor->effect.fire.speed + (game_random() & 127)));
}

void spr_start_placement_fire(WORLD_VECTOR *pos, uint32 placement)
{
    FUNCTION_MARKER(0x80060078, "1.EXE");
    uint32 height = 0 - terrain_height(pos, NULL, NULL, NULL);
    if (height)
        pos->uy = height - 150;
    ACTOR *actor = fire_create(pos, 288, fire_update_placement);
    actor->effect.fire.remaining = 4096;
    actor->effect.fire.speed = 192;
    actor->effect.fire.placement = placement;
    actor->spark_ticks = 0;
    actor->flags |= 64;
}

static void fire_emit_ground(ACTOR *actor, sint32 steps)
{
    FUNCTION_MARKER(0x8006061C, "1.EXE");
    for (sint32 i = steps; i >= 0; --i)
    {
        fire_emit(actor, 288, 255, 192, 1);
    }
    fire_expire(actor, 0);
}

static void fire_update_ground(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060404, "1.EXE");
    actor->spark_ticks += frame_ticks;
    sint32 steps = (sint8)actor->spark_ticks / 5;
    if (steps)
        actor->spark_ticks = 0;
    sound_start_loop(actor, &actor->voice, 2048, 16);
    fire_emit_ground(actor, steps);
}

void spr_start_ground_fire(const ACTOR *src, IMPACT_SOUND *sound)
{
    FUNCTION_MARKER(0x80060320, "1.EXE");
    const WORLD_VECTOR *pos = &src->draw.pos;
    uint32 ground = 0 - terrain_height(pos, NULL, NULL, sound);
    if (!ground || (sint32)ground < pos->y || (sint32)(ground - 300) >= pos->y)
        return;
    ACTOR *actor = fire_create(pos, 288, fire_update_ground);
    impact_sound_from_allocation(sound);
    actor->draw.pos.uy = ground - 288;
    actor->effect.fire.remaining = 8192;
    actor->spark_ticks = 0;
    actor->flags |= 64;
}

static void fire_emit_actor(ACTOR *actor, sint32 count, sint16 radius)
{
    FUNCTION_MARKER(0x80060A60, "1.EXE");
    for (sint32 i = 0; i < count; ++i)
    {
        fire_emit(actor, radius, 255, 92, 1);
    }
    fire_expire(actor, 0);
}

static void fire_follow_actor(ACTOR *actor)
{
    FUNCTION_MARKER(0x800609A4, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->draw.spr.angle += 20 * ticks;
    copy_effect_pos(actor, &actor->owner->draw.pos);
    actor->effect.fire.elapsed = (sint16)(actor->effect.fire.elapsed + ticks);
    sint32 count = actor->effect.fire.elapsed / 2;
    if (count)
        actor->effect.fire.elapsed = 0;
    sound_start_loop(actor, &actor->voice, 2048, 16);
    fire_emit_actor(actor, count, actor->draw.spr.radius);
}

ACTOR *spr_start_actor_fire(ACTOR *src)
{
    FUNCTION_MARKER(0x800608F8, "1.EXE");
    ACTOR *actor = fire_create(&src->draw.pos, 200, fire_follow_actor);
    actor->owner = src;
    retain_object_block(&src->block);
    actor->block.retained = &src->block;
    actor->effect.fire.remaining = 4096;
    actor->effect.fire.elapsed = 0;
    actor->flags |= 64;
    return actor;
}

static void fire_emit_map(const ACTOR *src, uint32 dx, uint32 dz, sint16 threshold)
{
    FUNCTION_MARKER(0x80060540, "1.EXE");
    ACTOR *flame = fire_create(&src->draw.pos, 185, flame_rise);
    flame->draw.pos.ux += dx;
    flame->draw.pos.uy -= 92;
    flame->draw.pos.uz += dz;
    flame->effect.smoke.speed = 0;
    flame->effect.smoke.threshold = threshold;
    flame->effect.smoke.spin = (sint16)((game_random() & 127) - 64);
}

static void fire_update_map(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060498, "1.EXE");
    if (actor->visibility < 4)
        return;
    actor->spark_ticks -= frame_ticks;
    if ((sint8)actor->spark_ticks >= 0)
        return;
    actor->spark_ticks = (uint8)actor->effect.fire.interval;
    uint32 dx = (game_random() & 127) - 63;
    uint32 dz = (game_random() & 127) - 63;
    fire_emit_map(actor, dx, dz, (sint16)((game_random() & 63) + 175));
}

void spawn_map_fire(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80065C7C, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    actor->draw.pos.ux = base_x + (rec->pos & 4095);
    actor->draw.pos.uy = -((uint16)rec->orientation);
    actor->draw.pos.uz = base_z + (rec->pos >> 12 & 4095);
    actor->draw.depth_bias = 11;
    actor->draw.spr.radius = 288;
    actor->draw.spr.angle = 0;
    actor->update = fire_update_map;
    actor->spark_ticks = 4;
    actor->effect.fire.interval = 4;
    actor->flags |= 32;
}

static void fountain_keep_base(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067494, "1.EXE");
}

static void fountain_place_base(ACTOR *src, uint16 model)
{
    FUNCTION_MARKER(0x8006749C, "1.EXE");
    ACTOR *base = create_model_actor(56);
    base->draw.depth_bias = 8;
    copy_effect_pos(base, &src->draw.pos);
    src->draw.pos.uy = 0 - terrain_band_contact(&src->draw.pos, NULL, 0, NULL);
    base->draw.model = model;
    base->flags |= 66;
    set_identity_rot(&base->draw.rot);
    base->update = fountain_keep_base;
}

static void fountain_move_drop(ACTOR *actor)
{
    FUNCTION_MARKER(0x800677A4, "1.EXE");
    uint32 heading = actor->effect.drop.heading & 4095;
    uint32 ticks = frame_ticks;
    uint32 step = ticks << 2;
    sint32 dz = step * game_sine[heading];
    actor->draw.pos.ux += (sint32)(step * game_cosine[heading]) >> 12;
    actor->draw.pos.uz += dz >> 12;
    actor->draw.pos.uy -= actor->effect.drop.speed * ticks;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + (actor->effect.drop.speed > 0 ? 2 * ticks : 0 - 2 * ticks));
    actor->effect.drop.speed = (sint16)(actor->effect.drop.speed - ticks);
    if (actor->effect.drop.floor < actor->draw.pos.y)
        deactivate_actor(actor);
}

static void fountain_emit(ACTOR *src)
{
    FUNCTION_MARKER(0x80067690, "1.EXE");
    if (src->visibility < 4)
        return;
    uint32 count = frame_ticks;
    for (uint32 i = 0; i < count; ++i)
    {
        ACTOR *drop = create_spr_actor(40);
        drop->draw.depth_bias = 11;
        drop->draw.spr.radius = 100;
        drop->draw.spr.angle = (uint16)game_random();
        drop->draw.model = scene_model_id(175);
        drop->flags |= 2;
        copy_effect_pos(drop, &src->draw.pos);
        drop->update = fountain_move_drop;
        drop->effect.drop.heading = (uint16)game_random();
        drop->effect.drop.speed = (game_random() & 7) + 48;
        drop->effect.drop.floor = (sint16)src->draw.pos.uy;
        drop->draw.pos.uy -= i * 50;
    }
    sound_start_loop(src, &src->voice, 2048, 68);
}

void spawn_map_fountain(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x8006754C, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    actor->draw.pos.ux = base_x + (rec->pos & 4095);
    actor->draw.pos.uy = -((uint16)rec->orientation);
    actor->draw.pos.uz = base_z + (rec->pos >> 12 & 4095);
    actor->flags |= 32;
    actor->update = fountain_emit;
    fountain_place_base(actor, scene_model_id(38));
    actor->voice = -1;
}

uint32 spr_start_fountain(ACTOR *src)
{
    FUNCTION_MARKER(0x80067604, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    copy_effect_pos(actor, &src->draw.pos);
    actor->draw.pos.uy += 100;
    actor->flags |= 64;
    actor->update = fountain_emit;
    fountain_place_base(src, scene_model_id(38));
    actor->voice = -1;
    return 255;
}

static void spr_move_strike(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003F6D0, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->draw.pos.ux += ticks * actor->effect.spark.dx;
    actor->draw.pos.uy += ticks * actor->effect.spark.dy;
    actor->draw.pos.uz += ticks * actor->effect.spark.dz;
    actor->draw.spr.angle += ticks * actor->effect.spark.spin;
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius - ticks * ((sint8)actor->spark_ticks));
    if (actor->draw.spr.radius < 10)
        deactivate_actor(actor);
}

void spr_emit_strike(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8003F5CC, "1.EXE");
    uint32 ticks = frame_ticks;
    for (uint32 i = 0; i < ticks; ++i)
    {
        ACTOR *actor = create_explosion_spr(pos, scene_model_id(110), 100, spr_move_strike);
        actor->draw.depth_bias = 11;
        actor->effect.spark.dx = (sint16)(((game_random() & 31) - 15) >> 1);
        actor->effect.spark.dy = (sint16)(0 - (game_random() & 7));
        actor->effect.spark.dz = (sint16)(((game_random() & 31) - 15) >> 1);
        actor->effect.spark.spin = (sint16)((game_random() & 255) - 127);
        actor->spark_ticks = (game_random() & 3) + 2;
    }
}

static void spr_raise_marker(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040E94, "1.EXE");
    actor->effect.marker_distance -= frame_ticks << 2;
    if ((sint32)actor->effect.marker_distance < 0)
        deactivate_actor(actor);
    actor->draw.pos.uy -= frame_ticks << 2;
}

void spr_start_rising_marker(const ACTOR *src)
{
    FUNCTION_MARKER(0x80040EF4, "1.EXE");
    if (!pedestrian_effects)
        return;
    ACTOR *actor = create_explosion_spr(&src->draw.pos, scene_model_id(209), 128, spr_raise_marker);
    actor->draw.pos.uy -= 256;
    actor->effect.marker_distance = 4000;
}

static void spr_raise_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067CF4, "1.EXE");
    uint32 ticks = frame_ticks;
    sint32 movement = ticks * actor->effect.smoke.speed;
    actor->effect.smoke.speed = (sint16)(actor->effect.smoke.speed + 2 * ticks);
    actor->draw.pos.uy -= movement >> 2;
    actor->draw.spr.angle += ticks * actor->effect.smoke.spin;
    if (actor->effect.smoke.threshold < actor->effect.smoke.speed)
        deactivate_actor(actor);
}

static void spr_emit_attached_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067BB4, "1.EXE");
    if (actor->visibility < 4)
        return;
    actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
    if (actor->effect.lifetime > 0)
        return;
    actor->effect.lifetime = 3;
    ACTOR *flame = create_spr_actor(40);
    const WORLD_VECTOR offset = {0, 0 - 75u, 0};
    transform_world_point(&actor->owner->draw.rot, &actor->owner->draw.pos, &offset, &actor->draw.pos);
    flame->draw.depth_bias = 11;
    flame->draw.pos.ux = actor->draw.pos.ux + (game_random() & 63) - 31;
    flame->draw.pos.uy = actor->draw.pos.uy - 22;
    flame->draw.pos.uz = actor->draw.pos.uz + (game_random() & 63) - 31;
    flame->draw.model = scene_model_id(31);
    flame->flags |= 2;
    flame->draw.spr.radius = 45;
    flame->draw.spr.angle = 0;
    flame->update = spr_raise_flame;
    flame->effect.smoke.speed = 0;
    flame->effect.smoke.threshold = (game_random() & 15) + 32;
    flame->effect.smoke.spin = (sint16)((game_random() & 127) - 63);
}

void spr_attach_flame(ACTOR *owner)
{
    FUNCTION_MARKER(0x800678D8, "1.EXE");
    if (owner->visibility < 4)
        return;
    ACTOR *actor = create_child_spr(40, owner);
    copy_effect_pos(actor, &owner->draw.pos);
    actor->draw.pos.uy -= 75;
    actor->update = spr_emit_attached_flame;
    actor->effect.lifetime = 3;
}
