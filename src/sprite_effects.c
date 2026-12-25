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

static void copy_effect_position(ACTOR *actor, const uint32 *position)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor->draw.position[axis] = position[axis];
    }
}

static void flash_at_actor(const ACTOR *source)
{
    const uint32 *position = source->draw.position;
    start_light_flash(position[0] - camera_view.pos[0], position[1], position[2] - camera_view.pos[2]);
}

static void expire_sprite(ACTOR *actor)
{
    FUNCTION_MARKER(0x800613D0u, "1.EXE");
    if (actor->effect.lifetime <= 0)
        deactivate_actor(actor);
    else
        actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
}

static void emit_ring_sprites(const uint32 *position, uint32 count, sint16 lifetime, sint16 size, uint16 model)
{
    FUNCTION_MARKER(0x80061308u, "1.EXE");
    while ((sint32)count > 0)
    {
        ACTOR *child = create_sprite_actor(40);
        child->draw.depth_bias = 8;
        child->draw.sprite.angle = 0;
        child->draw.sprite.radius = size;
        copy_effect_position(child, position);
        child->draw.model = model;
        child->update = expire_sprite;
        child->effect.lifetime = lifetime;
        child->flags |= 2;
        --count;
    }
}

static void expand_sprite_ring(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061174u, "1.EXE");
    uint32 step = frame_ticks;
    uint16 material = scene_model_id(30);
    if (actor->effect.ring.size < 36)
    {
        deactivate_actor(actor);
        return;
    }
    sint32 divisor = actor->effect.ring.count;
    if (!divisor)
    {
        xport_mips_break(7);
        return;
    }
    uint32 increment = (uint32)(4096 / divisor);
    uint32 angle = 4096u - increment;
    for (;;)
    {
        uint32 index = angle & 4095u;
        uint32 radius = (uint32)actor->effect.ring.radius;
        sint32 dx = (sint32)(radius * (uint32)game_sine[index]);
        sint32 dz = (sint32)(radius * (uint32)game_cosine[index]);
        uint32 position[3] = {actor->draw.position[0] + (uint32)(dx >> 12),
                              actor->draw.position[1] - 75u,
                              actor->draw.position[2] + (uint32)(dz >> 12)};
        emit_ring_sprites(position, 1, 1, actor->effect.ring.size, material);
        if ((sint32)angle <= 0)
            break;
        angle -= increment;
    }
    actor->effect.ring.radius = (sint16)(actor->effect.ring.radius + 50u * step);
    actor->effect.ring.count = (sint16)(actor->effect.ring.count + 2u * step);
    actor->effect.ring.size = (sint16)(actor->effect.ring.size - 5u * step);
}

void start_sprite_ring(const ACTOR *source)
{
    FUNCTION_MARKER(0x8006108Cu, "1.EXE");
    flash_at_actor(source);
    ACTOR *actor = create_sprite_actor(40);
    copy_effect_position(actor, source->draw.position);
    actor->update = expand_sprite_ring;
    actor->effect.ring.radius = 160;
    actor->effect.ring.count = 2;
    actor->effect.ring.size = 288;
}

static void shrink_rising_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x800617A8u, "1.EXE");
    if (actor->draw.sprite.radius < 30)
    {
        deactivate_actor(actor);
        return;
    }
    uint32 step = frame_ticks;
    actor->draw.position[1] -= 12u * step;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - 10u * step);
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
}

static void raise_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061738u, "1.EXE");
    uint32 step = frame_ticks;
    if ((sint8)actor->spark_ticks <= 0)
    {
        actor->update = shrink_rising_spark;
        return;
    }
    actor->spark_ticks -= step;
    actor->draw.position[1] -= 12u * step;
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
}

static void scatter_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061628u, "1.EXE");
    uint32 step = frame_ticks;
    if ((sint8)actor->spark_ticks <= 0)
    {
        if ((game_random() & 3u) >= 2)
        {
            deactivate_actor(actor);
            return;
        }
        actor->effect.spark.spin >>= 1;
        actor->draw.model = scene_model_id(39);
        actor->spark_ticks = game_random() & 31u;
        actor->update = raise_spark;
        return;
    }
    actor->spark_ticks -= step;
    actor->draw.position[0] += step * (uint32)actor->effect.spark.dx;
    actor->draw.position[2] += step * (uint32)actor->effect.spark.dz;
    actor->draw.position[1] += step * (uint32)actor->effect.spark.dy;
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
}

static void emit_sparks(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061500u, "1.EXE");
    if (actor->effect.burst.remaining <= 0)
    {
        deactivate_actor(actor);
        return;
    }
    sint32 count = (sint32)frame_ticks;
    while (count > 0)
    {
        ACTOR *child = create_sprite_actor(40);
        child->draw.depth_bias = 8;
        child->draw.model = actor->effect.burst.model;
        child->flags |= 2;
        copy_effect_position(child, actor->draw.position);
        child->draw.sprite.radius = 288;
        child->update = scatter_spark;
        child->draw.sprite.angle = 0;
        child->spark_ticks = 18;
        child->effect.spark.dx = (sint16)((game_random() & 31u) - 16u);
        child->effect.spark.dy = (sint16)(0u - (game_random() & 15u));
        child->effect.spark.dz = (sint16)((game_random() & 31u) - 16u);
        child->effect.spark.spin = game_random() & 255u;
        --actor->effect.burst.remaining;
        --count;
    }
}

void start_sprite_burst(const ACTOR *source, uint16 model)
{
    FUNCTION_MARKER(0x80061418u, "1.EXE");
    flash_at_actor(source);
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 8;
    actor->update = emit_sparks;
    copy_effect_position(actor, source->draw.position);
    actor->effect.burst.remaining = 24;
    actor->effect.burst.model = model;
}

uint32 use_close_player_offset(const ACTOR *source)
{
    FUNCTION_MARKER(0x8003DB0Cu, "1.EXE");
    return (source->kind & 127u) == 1 && (r_u32(0x800A7E80u) & 0xFF00FF00u) == 0;
}

void emit_vehicle_sprites(const ACTOR *source)
{
    FUNCTION_MARKER(0x80063450u, "1.EXE");
    const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(source->draw.model));
    uint32 height = (uint32)(shape->length >> 1) + 20u;
    if (use_close_player_offset(source))
        return;
    uint32 distance = 200, lifetime = 75, model_offset = 62;
    for (uint32 i = 0; i < 8; ++i)
    {
        distance -= 25;
        lifetime -= 5;
        model_offset -= 2;
        ACTOR *particle = create_sprite_actor(40);
        particle->draw.depth_bias = 8;
        SHORT_POINT vector = {{0, 0, (sint16)(height + distance), 0}};
        transform_short_point(&source->draw.rotation, source->draw.position, &vector, particle->draw.position);
        particle->update = expire_sprite;
        particle->effect.lifetime = 1;
        particle->draw.sprite.radius = (sint16)lifetime;
        particle->draw.sprite.angle = (uint16)game_random();
        particle->draw.model = scene_model_id(model_offset / 2);
        particle->flags |= 2;
    }
}

static void animate_puff(ACTOR *actor)
{
    static const sint16 frames[] = {45, 46, 47, -1, 41, 42, 43, -1};
    FUNCTION_MARKER(0x80063008u, "1.EXE");
    uint32 dt = frame_ticks;
    actor->effect.puff.delay = (sint16)(actor->effect.puff.delay - dt);
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + dt * 2u);
    actor->draw.position[1] -= dt * (uint32)actor->effect.puff.rise;
    actor->draw.sprite.angle += dt * (uint32)actor->effect.puff.spin;
    if (actor->effect.puff.delay < 0)
    {
        sint16 index = frames[actor->effect.puff.frame];
        if (index < 0)
        {
            deactivate_actor(actor);
            return;
        }
        actor->draw.model = scene_model_id((uint32)index);
        ++actor->effect.puff.frame;
    }
}

static void emit_trail_puff(ACTOR *actor)
{
    FUNCTION_MARKER(0x80062E70u, "1.EXE");
    ACTOR *owner = actor->owner;
    if (owner->trail_emitter != actor || (!(owner->flags & 2) && (owner->kind & 127) != 1))
    {
        deactivate_actor(actor);
        return;
    }
    if (actor->visibility < 4)
        return;
    copy_effect_position(actor, owner->draw.position);
    actor->effect.emitter.delay -= (uint8)frame_ticks;
    if ((sint8)actor->effect.emitter.delay >= 0)
        return;
    uint8 frame = actor->effect.emitter.first_frame;
    ACTOR *particle = create_sprite_actor(40);
    copy_effect_position(particle, actor->draw.position);
    particle->draw.depth_bias = 8;
    particle->draw.sprite.radius = 75;
    particle->draw.model = scene_model_id(frame ? 40 : 44);
    particle->update = animate_puff;
    particle->flags |= 2;
    particle->effect.puff.delay = (game_random() & 31u) + 48;
    particle->effect.puff.spin = (sint16)((game_random() & 63u) - 31u);
    particle->effect.puff.rise = 8;
    particle->effect.puff.frame = frame;
    actor->effect.emitter.delay = 8;
}

static ACTOR *create_trail_emitter(ACTOR *owner, uint8 delay, uint32 alternate)
{
    FUNCTION_MARKER(0x80062DD0u, "1.EXE");
    ACTOR *particle = create_child_sprite(40, owner);
    copy_effect_position(particle, owner->draw.position);
    particle->update = emit_trail_puff;
    particle->effect.emitter.delay = delay;
    particle->effect.emitter.first_frame = (uint16)alternate ? 4 : 0;
    return particle;
}

void start_trail_emitter(ACTOR *owner, uint32 alternate)
{
    FUNCTION_MARKER(0x80062D90u, "1.EXE");
    owner->trail_emitter = create_trail_emitter(owner, 8, alternate);
}

static void spawn_surface_puff(const uint32 *position)
{
    FUNCTION_MARKER(0x800630DCu, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 11;
    copy_effect_position(actor, position);
    actor->flags |= 2;
    actor->draw.sprite.radius = 50;
    actor->draw.model = scene_model_id(44);
    actor->draw.sprite.angle = (uint16)game_random();
    actor->update = animate_puff;
    actor->effect.puff.delay = 16;
    actor->flags |= 64;
    actor->effect.puff.spin = (sint16)((game_random() & 63u) - 31u);
    actor->effect.puff.frame = 0;
    actor->effect.puff.rise = 4;
}

static void expand_surface_sprite(ACTOR *actor)
{
    FUNCTION_MARKER(0x80063258u, "1.EXE");
    uint32 step = frame_ticks;
    if (actor->draw.sprite.radius >= 201)
    {
        deactivate_actor(actor);
        return;
    }
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + 2u * step);
    actor->draw.position[1] -= 2u * step;
    actor->draw.sprite.angle += (uint32)actor->effect.spin * step;
}

static void contract_surface_sprite(ACTOR *actor)
{
    FUNCTION_MARKER(0x800633A0u, "1.EXE");
    uint32 step = frame_ticks;
    if (actor->draw.sprite.radius < 30)
    {
        actor->draw.sprite.radius = 0;
        deactivate_actor(actor);
        return;
    }
    actor->draw.position[1] += step;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - 2u * step);
    actor->draw.sprite.angle += (uint32)actor->effect.spin * step;
}

static ACTOR *create_surface_sprite(const uint32 *position, uint32 model, sint16 radius, ACTOR_UPDATE update)
{
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 11;
    actor->draw.model = scene_model_id(model);
    actor->flags |= 2;
    copy_effect_position(actor, position);
    actor->draw.sprite.radius = radius;
    actor->draw.sprite.angle = (uint16)game_random();
    actor->update = update;
    actor->flags |= 64;
    actor->effect.spin = (sint16)((game_random() & 63u) - 31u);
    return actor;
}

static void spawn_expanding_sprite(const uint32 *position)
{
    FUNCTION_MARKER(0x800631A4u, "1.EXE");
    create_surface_sprite(position, 170, 50, expand_surface_sprite);
}

static void spawn_contracting_sprite(const uint32 *position)
{
    FUNCTION_MARKER(0x800632D0u, "1.EXE");
    if (game_random() & 2u)
        return;
    ACTOR *actor = create_surface_sprite(position, 169, 300, contract_surface_sprite);
    actor->draw.position[1] -= 50;
}

void emit_surface_sprites(const uint32 *position, const uint32 *midpoint, uint32 tag)
{
    FUNCTION_MARKER(0x80061834u, "1.EXE");
    tag &= 0xFEu;
    if (tag == 8)
        spawn_contracting_sprite(position);
    else if (tag == 2 || tag == 16)
    {
        spawn_surface_puff(position);
        spawn_surface_puff(midpoint);
    }
    else if (tag == 4 || tag == 64)
        spawn_expanding_sprite(position);
}

static void drift_fragment(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040DACu, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
    actor->draw.position[1] += step * (uint32)actor->effect.spark.dy;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - (step << 2));
    actor->draw.position[0] += step * (uint32)actor->effect.spark.dx;
    actor->draw.position[2] += step * (uint32)actor->effect.spark.dz;
    if (actor->draw.sprite.radius < 0)
    {
        actor->draw.sprite.radius = 0;
        deactivate_actor(actor);
    }
}

static void scatter_fragments(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040BC4u, "1.EXE");
    for (uint32 i = 0; i < 5; ++i)
    {
        ACTOR *child = create_sprite_actor(40);
        child->draw.depth_bias = 11;
        uint32 scale = (uint32)actor->draw.sprite.radius * 21760u;
        child->draw.sprite.radius = (sint16)(scale >> 15);
        child->draw.model = scene_model_id(44);
        child->flags |= 2;
        child->update = drift_fragment;
        uint32 dx = (game_random() & 63u) - 31u;
        uint32 dy = (game_random() & 63u) - 31u;
        uint32 dz = (game_random() & 63u) - 31u;
        child->draw.position[0] = actor->draw.position[0] + (uint32)((sint32)(dx * 163840u) >> 16);
        child->draw.position[1] = actor->draw.position[1] + (uint32)((sint32)(dy * 163840u) >> 16);
        child->draw.position[2] = actor->draw.position[2] + (uint32)((sint32)(dz * 163840u) >> 16);
        child->effect.spark.dx = (sint16)((sint32)(dx * 22784u) >> 16);
        child->effect.spark.dy = (sint16)((sint32)(dy * 22784u) >> 16);
        child->effect.spark.dz = (sint16)((sint32)(dz * 22784u) >> 16);
        child->effect.spark.spin = (sint16)((game_random() & 31u) - 15u);
    }
    deactivate_actor(actor);
}

void start_fragment_cloud(const uint32 *position)
{
    FUNCTION_MARKER(0x80040B54u, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 11;
    actor->draw.sprite.radius = 288;
    copy_effect_position(actor, position);
    actor->update = scatter_fragments;
}

static void drop_fragment(ACTOR *actor)
{
    FUNCTION_MARKER(0x80062CA0u, "1.EXE");
    uint32 tick = frame_ticks;
    actor->draw.position[0] += tick * (uint32)actor->effect.fragment.dx;
    actor->draw.position[1] += tick * (uint32)actor->effect.fragment.dy;
    actor->effect.fragment.dy = (sint16)(actor->effect.fragment.dy + tick);
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - (tick << 1));
    actor->draw.position[2] += tick * (uint32)actor->effect.fragment.dz;
    actor->draw.sprite.angle += tick * (uint32)actor->effect.fragment.spin;
    if (actor->draw.sprite.radius < 0 || actor->effect.fragment.floor < (sint32)actor->draw.position[1])
        deactivate_actor(actor);
}

uint32 emit_falling_fragments(const uint32 *position, uint16 material, uint32 scale, uint32 count)
{
    FUNCTION_MARKER(0x80062B3Cu, "1.EXE");
    sint32 remaining = (sint16)count;
    uint32 multiplier = (uint32)((sint32)scale >> 8), result = 0;
    while (remaining > 0)
    {
        ACTOR *child = create_sprite_actor(40);
        child->draw.depth_bias = 11;
        child->draw.model = material;
        child->flags |= 2;
        copy_effect_position(child, position);
        child->effect.fragment.floor = (sint16)position[1];
        child->draw.sprite.radius = 200;
        child->draw.sprite.angle = (uint16)game_random();
        child->update = drop_fragment;
        uint32 dx = (uint32)(sint16)((game_random() & 255u) + 0xFF81u);
        uint32 dy = (uint32)(sint16)(0xFF01u - (game_random() & 127u));
        uint32 dz = (uint32)(sint16)((game_random() & 255u) + 0xFF81u);
        child->effect.fragment.dx = (sint16)((sint32)((dx << 8) * multiplier) >> 16);
        child->effect.fragment.dy = (sint16)((sint32)((dy << 8) * multiplier) >> 16);
        child->effect.fragment.dz = (sint16)((sint32)((dz << 8) * multiplier) >> 16);
        result = game_random() + 129u;
        child->effect.fragment.spin = (sint8)result;
        --remaining;
    }
    return result;
}

uint32 emit_collision_fragments(const ACTOR *object)
{
    FUNCTION_MARKER(0x80062B08u, "1.EXE");
    return emit_falling_fragments(object->draw.position, scene_model_id(175), 5242, 24);
}

static void shrink_trail_sprite(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040AECu, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - step * 2u);
    actor->draw.sprite.angle += step * (uint32)actor->effect.trail.spin;
    if (actor->draw.sprite.radius < 20)
        deactivate_actor(actor);
}

static void hold_trail_sprite(ACTOR *actor)
{
    FUNCTION_MARKER(0x800409E4u, "1.EXE");
    uint32 step = frame_ticks;
    actor->effect.trail.delay = (sint16)(actor->effect.trail.delay - step);
    actor->draw.sprite.angle += step * (uint32)actor->effect.trail.spin;
    if (actor->effect.trail.delay < 0)
        actor->update = shrink_trail_sprite;
}

static void animate_trail_sprite(ACTOR *actor)
{
    static const sint16 frames[] = {45, 46, 47, -1};
    FUNCTION_MARKER(0x80040A38u, "1.EXE");
    uint32 step = frame_ticks;
    actor->effect.trail.delay = (sint16)(actor->effect.trail.delay - step);
    actor->draw.sprite.angle += step * (uint32)actor->effect.trail.spin;
    if (actor->effect.trail.delay < 0)
    {
        actor->effect.trail.delay = 5;
        sint16 model = frames[actor->effect.trail.frame];
        if (model < 0)
        {
            deactivate_actor(actor);
            return;
        }
        actor->draw.model = scene_model_id((uint32)model);
        ++actor->effect.trail.frame;
    }
}

static void finish_trail_growth(uint32 step, ACTOR *actor, uint32 rotation)
{
    FUNCTION_MARKER(0x80040964u, "1.EXE");
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + step * 5u);
    actor->draw.sprite.angle += rotation;
    if (actor->draw.sprite.radius > actor->effect.trail.limit)
    {
        actor->draw.sprite.radius = actor->effect.trail.limit;
        if (actor->effect.trail.delay)
            actor->update = hold_trail_sprite;
        else
        {
            actor->effect.trail.frame = 0;
            actor->update = animate_trail_sprite;
        }
    }
}

static void grow_trail_to_limit(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004094Cu, "1.EXE");
    uint32 step = frame_ticks;
    finish_trail_growth(step, actor, step * (uint32)actor->effect.trail.spin);
}

static void grow_trail_to_three_quarters(ACTOR *actor)
{
    FUNCTION_MARKER(0x800408C0u, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + step * 5u);
    actor->draw.sprite.angle += step * (uint32)actor->effect.trail.spin;
    sint32 threshold = (sint32)((uint32)actor->effect.trail.limit * 768u) >> 10;
    if (actor->draw.sprite.radius > threshold)
    {
        actor->update = grow_trail_to_limit;
        actor->draw.model = scene_model_id(44);
    }
}

static void grow_trail_to_half(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040840u, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + step * 5u);
    actor->draw.sprite.angle += step * (uint32)actor->effect.trail.spin;
    if (actor->draw.sprite.radius > (actor->effect.trail.limit >> 1))
    {
        actor->update = grow_trail_to_three_quarters;
        actor->draw.model = scene_model_id(30);
    }
}

static void start_trail_growth(ACTOR *actor)
{
    FUNCTION_MARKER(0x800407C0u, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + step * 5u);
    actor->draw.sprite.angle += step * (uint32)actor->effect.trail.spin;
    if (actor->draw.sprite.radius > (actor->effect.trail.spin >> 2))
    {
        actor->update = grow_trail_to_half;
        actor->draw.model = scene_model_id(27);
    }
}

static ACTOR *create_trail_sprite(sint16 limit, uint16 model, sint16 delay)
{
    FUNCTION_MARKER(0x800621A4u, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 11;
    actor->draw.sprite.radius = 50;
    actor->effect.trail.limit = limit;
    actor->effect.trail.spin = (sint16)((game_random() & 63u) - 31u);
    actor->effect.trail.delay = delay;
    actor->update = start_trail_growth;
    actor->draw.model = model;
    actor->flags |= 0x42;
    return actor;
}

static SHORT_POINT point_difference(const uint32 *start, const uint32 *end)
{
    FUNCTION_MARKER(0x80061D90u, "1.EXE");
    SHORT_POINT delta = {0};
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        delta.axis[axis] = (sint16)(start[axis] - end[axis]);
    }
    return delta;
}

static void point_midpoint(const uint32 *start, const uint32 *end, uint32 *output)
{
    FUNCTION_MARKER(0x80061DD0u, "1.EXE");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        output[axis] = (uint32)((sint32)(start[axis] + end[axis]) >> 1);
    }
}

static void fill_projectile_trail(uint32 *start, const uint32 *end, uint16 model, uint32 spacing, sint16 limit, sint16 delay)
{
    FUNCTION_MARKER(0x80062240u, "1.EXE");
    SHORT_POINT vector = {{0, 0, (sint16)(0u - spacing), 0}};
    GAME_ROTATION matrix = {0};
    SHORT_POINT delta = point_difference(start, end);
    uint32 horizontal = vector_length((uint32)delta.x, (uint32)delta.z);
    sint32 distance = (sint32)vector_length(horizontal, (uint32)delta.y);
    uint32 yaw = vector_bearing((uint32)delta.x, (uint32)delta.z);
    uint32 pitch = 0u - vector_bearing((uint32)delta.y, horizontal);
    while ((sint32)spacing < distance)
    {
        ACTOR *particle = create_trail_sprite(limit, model, delay);
        uint32 position[3] = {start[0], start[1], start[2]};
        make_pitch_yaw_rotation(pitch, yaw, &matrix);
        transform_short_point(&matrix, position, &vector, start);
        point_midpoint(position, start, particle->draw.position);
        distance -= (sint32)spacing;
    }
}

uint32 update_projectile_trail(ACTOR *actor, uint16 model, uint32 spacing, sint16 limit, sint16 delay)
{
    FUNCTION_MARKER(0x800620A4u, "1.EXE");
    uint32 end[3];
    SHORT_POINT vector = {{0, 0, (sint16)spacing, 0}};
    transform_short_point(&actor->draw.rotation, actor->draw.position, &vector, end);
    if (actor->trail.initialized & 1)
    {
        fill_projectile_trail(actor->trail.position, end, model, spacing, limit, delay);
        return 0;
    }
    actor->trail.initialized = 1;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor->trail.position[axis] = end[axis];
    }
    return end[2];
}

static uint8 track_surface(uint8 material, uint32 forced)
{
    FUNCTION_MARKER(0x800618D4u, "1.EXE");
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

static uint8 track_tag(uint8 material, uint8 previous, uint32 forced)
{
    FUNCTION_MARKER(0x80061938u, "1.EXE");
    return track_surface(material, forced) | (previous & 1);
}

static sint16 track_lifetime(uint8 surface, uint8 kind)
{
    FUNCTION_MARKER(0x8006197Cu, "1.EXE");
    surface &= 0xFE;
    if (surface == 16)
        return 16;
    if (surface == 8 || surface == 64)
        return 1;
    return kind == 15 || kind == 7 || kind == 8 || !kind ? 256 : 512;
}

static uint16 track_model(uint8 surface)
{
    FUNCTION_MARKER(0x800619FCu, "1.EXE");
    switch (surface & 0xFE)
    {
        case 8:
        case 64: return 0;
        case 4: return scene_model_id(172);
        case 16: return scene_model_id(173);
        case 32: return scene_model_id(171);
        default: return scene_model_id(101);
    }
}

static void expire_track(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061FACu, "1.EXE");
    if (actor->effect.lifetime < 0)
        deactivate_actor(actor);
    else
        actor->effect.lifetime = (sint16)(actor->effect.lifetime - (uint16)frame_ticks);
}

static void narrow_track(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061FF8u, "1.EXE");
    sint32 scale = actor->effect.track_scale;
    if (scale < 500)
    {
        deactivate_actor(actor);
        return;
    }
    sint16 *matrix = actor->draw.rotation.coefficient;
    for (sint32 row = 6; row >= 0; row -= 3)
    {
        matrix[row + 1] = (sint16)((matrix[row + 1] * scale) >> 12);
        matrix[row] = (sint16)((matrix[row] * scale) >> 12);
    }
    actor->effect.track_scale = (sint16)(scale - 100u * frame_ticks);
}

static ACTOR *create_track_segment(sint16 lifetime, uint16 model, uint8 tag)
{
    FUNCTION_MARKER(0x80061CE4u, "1.EXE");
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

static void extend_wheel_track(uint32 *start, const uint32 *end, sint16 lifetime, uint16 model, uint8 tag)
{
    FUNCTION_MARKER(0x80061E1Cu, "1.EXE");
    const SHORT_POINT step = {{0, 0, -200, 0}};
    SHORT_POINT delta = point_difference(start, end);
    uint32 distance = vector_length((uint32)delta.x, (uint32)delta.z);
    while ((sint32)distance >= 201)
    {
        ACTOR *particle = create_track_segment(lifetime, model, tag);
        distance -= 200;
        uint32 yaw = vector_bearing((uint32)delta.x, (uint32)delta.z);
        GAME_ROTATION matrix = {0};
        make_yaw_rotation(yaw, &matrix);
        uint32 previous[3] = {start[0], start[1], start[2]};
        transform_short_point(&matrix, previous, &step, start);
        start[1] = 0u - terrain_height(start, NULL, NULL, NULL);
        uint32 pitch = vector_bearing(start[1] - previous[1], 200u);
        make_pitch_yaw_rotation(pitch, yaw, &particle->draw.rotation);
        point_midpoint(previous, start, particle->draw.position);
        emit_surface_sprites(previous, particle->draw.position, tag);
    }
}

void update_wheel_tracks(ACTOR *actor, const uint8 *materials, uint32 force_mask, uint32 excluded_mask, uint32 count)
{
    FUNCTION_MARKER(0x80061A78u, "1.EXE");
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
                uint32 local[3];
                const SHORT_POINT *corner = &scaled_collision_shape(collision_shape_id(actor->draw.model))->corners[i];
                transform_short_point(&actor->draw.rotation, actor->draw.position, corner, local);
                transform_next_point(corner, local);
                if (tag & 1)
                    extend_wheel_track(actor->tracks[i], local, lifetime, model, tag);
                else
                {
                    tag |= 1;
                    local[1] = 0u - terrain_height(local, NULL, NULL, NULL);
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        actor->tracks[i][axis] = local[axis];
                    }
                }
                actor->track_tags[i] = tag;
                continue;
            }
        }
        actor->track_tags[i] = 0;
    }
}

static ACTOR *create_explosion_sprite(const uint32 *position, uint16 model, sint16 radius, ACTOR_UPDATE update)
{
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 8;
    actor->draw.sprite.radius = radius;
    actor->draw.sprite.angle = 0;
    actor->flags |= 2;
    actor->draw.model = model;
    copy_effect_position(actor, position);
    actor->update = update;
    return actor;
}

static void move_explosion_sprite(ACTOR *actor)
{
    uint32 step = frame_ticks;
    actor->spark_ticks -= step;
    actor->draw.position[0] += step * (uint32)actor->effect.spark.dx;
    actor->draw.position[1] += step * (uint32)actor->effect.spark.dy;
    actor->draw.position[2] += step * (uint32)actor->effect.spark.dz;
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
}

static void shrink_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005EFBCu, "1.EXE");
    move_explosion_sprite(actor);
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - 2u * frame_ticks);
    if ((sint8)actor->spark_ticks < 0 || actor->draw.sprite.radius < 0)
    {
        actor->draw.sprite.radius = 0;
        deactivate_actor(actor);
    }
}

void emit_shrinking_sparks(const ACTOR *source)
{
    FUNCTION_MARKER(0x8005EEC0u, "1.EXE");
    for (uint32 i = 0; i < 15; ++i)
    {
        ACTOR *actor = create_explosion_sprite(source->draw.position, scene_model_id(44), 50, shrink_spark);
        actor->spark_ticks = (game_random() & 63u) + 6u;
        actor->effect.spark.dx = (sint16)((game_random() & 15u) - 7u);
        actor->effect.spark.dy = (sint16)((game_random() & 15u) - 7u);
        actor->effect.spark.dz = (sint16)((game_random() & 15u) - 7u);
        actor->effect.spark.spin = game_random() & 255u;
    }
}

static void fade_explosion_smoke(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F4E4u, "1.EXE");
    uint32 step = frame_ticks;
    actor->draw.position[1] -= step * 12u;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - step * 10u);
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
    if (actor->draw.sprite.radius < 30)
    {
        actor->draw.sprite.radius = 0;
        deactivate_actor(actor);
    }
}

static void raise_explosion_smoke(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F478u, "1.EXE");
    uint32 step = frame_ticks;
    actor->spark_ticks -= step;
    actor->draw.position[1] -= step * 12u;
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
    if ((sint8)actor->spark_ticks < 0)
        actor->update = fade_explosion_smoke;
}

static void raise_fireball(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F3B8u, "1.EXE");
    uint32 step = frame_ticks;
    actor->spark_ticks -= step;
    actor->draw.position[1] -= step * (uint32)actor->effect.spark.dy;
    actor->effect.spark.dy = (sint16)(actor->effect.spark.dy + 2u * step);
    actor->draw.sprite.angle += step * (uint32)actor->effect.spark.spin;
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->spark_ticks = game_random() & 31u;
        actor->effect.spark.spin >>= 1;
        actor->draw.model = scene_model_id(39);
        actor->update = raise_explosion_smoke;
    }
}

static void drift_fireball(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F2D8u, "1.EXE");
    move_explosion_sprite(actor);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->effect.spark.dy = 2;
        actor->spark_ticks = game_random() & 15u;
        actor->draw.model = scene_model_id(30);
        actor->update = raise_fireball;
    }
}

static void spread_fireball(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F1E0u, "1.EXE");
    move_explosion_sprite(actor);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->spark_ticks = game_random() & 7u;
        actor->update = drift_fireball;
        actor->effect.spark.dx >>= 2;
        actor->effect.spark.dy >>= 2;
        actor->effect.spark.dz >>= 2;
    }
}

static void emit_fireballs(const uint32 *position, sint32 count, uint8 ticks)
{
    while (count > 0)
    {
        ACTOR *actor = create_explosion_sprite(position, scene_model_id(31), 288, spread_fireball);
        actor->spark_ticks = ticks;
        actor->effect.spark.dx = (sint16)((game_random() & 31u) - 16u);
        actor->effect.spark.dy = (sint16)(0u - (game_random() & 15u));
        actor->effect.spark.dz = (sint16)((game_random() & 31u) - 16u);
        actor->effect.spark.spin = game_random() & 255u;
        --count;
    }
}

void start_fireball(const ACTOR *source)
{
    FUNCTION_MARKER(0x8005F080u, "1.EXE");
    flash_at_actor(source);
    emit_fireballs(source->draw.position, 10, 16);
}

static void emit_small_fireballs(const ACTOR *source, uint16 model, sint16 radius, uint8 ticks)
{
    FUNCTION_MARKER(0x8005F598u, "1.EXE");
    for (uint32 i = 0; i < 10; ++i)
    {
        ACTOR *actor = create_explosion_sprite(source->draw.position, model, radius, spread_fireball);
        actor->spark_ticks = ticks;
        actor->effect.spark.dx = (sint16)((game_random() & 15u) - 7u);
        actor->effect.spark.dy = (sint16)(0u - (game_random() & 7u));
        actor->effect.spark.dz = (sint16)((game_random() & 15u) - 7u);
        actor->effect.spark.spin = game_random() & 255u;
    }
}

void start_small_fireball(const ACTOR *source)
{
    FUNCTION_MARKER(0x8005F568u, "1.EXE");
    emit_small_fireballs(source, scene_model_id(23), 100, 12);
}

static void emit_offset_fireballs(const ACTOR *source)
{
    FUNCTION_MARKER(0x8005F7F0u, "1.EXE");
    uint32 position[3];
    position[0] = source->draw.position[0] - 255u + (game_random() & 511u);
    position[1] = source->draw.position[1] - (game_random() & 511u);
    position[2] = source->draw.position[2] - 255u + (game_random() & 511u);
    emit_fireballs(position, 9, 32);
}

static void repeat_explosions(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005F774u, "1.EXE");
    uint32 step = frame_ticks;
    actor->effect.explosions.delay = (sint16)(actor->effect.explosions.delay - step);
    actor->effect.explosions.remaining = (sint16)(actor->effect.explosions.remaining - step);
    if (actor->effect.explosions.delay < 0)
    {
        emit_offset_fireballs(actor);
        actor->effect.explosions.delay = game_random() & 15u;
    }
    if (actor->effect.explosions.remaining < 0)
        deactivate_actor(actor);
}

void start_repeated_explosions(const ACTOR *source)
{
    FUNCTION_MARKER(0x8005F69Cu, "1.EXE");
    flash_at_actor(source);
    ACTOR *actor = create_sprite_actor(40);
    copy_effect_position(actor, source->draw.position);
    actor->update = repeat_explosions;
    actor->effect.explosions.remaining = 48;
    actor->effect.explosions.delay = -1;
}

static void finish_blast_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FF38u, "1.EXE");
    if (actor->effect.flame.delay <= 0)
        deactivate_actor(actor);
    else
        actor->effect.flame.delay = (sint16)(actor->effect.flame.delay - frame_ticks);
}

static void rotate_blast_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FEC0u, "1.EXE");
    uint32 step = frame_ticks;
    if (actor->effect.flame.delay <= 0)
    {
        actor->effect.flame.delay = 4;
        actor->update = finish_blast_flame;
        actor->draw.model = scene_model_id(30);
    }
    else
    {
        actor->effect.flame.delay = (sint16)(actor->effect.flame.delay - 2u * step);
        actor->draw.sprite.angle += step * (uint32)actor->effect.flame.spin;
    }
}

static void emit_blast_flames(const uint32 *position, sint32 count, sint16 delay)
{
    FUNCTION_MARKER(0x8005FDFCu, "1.EXE");
    while (count > 0)
    {
        ACTOR *actor = create_explosion_sprite(position, scene_model_id(31), 288, rotate_blast_flame);
        actor->effect.flame.delay = delay;
        actor->effect.flame.spin = game_random() & 255u;
        --count;
    }
}

static void emit_column_fireballs(const uint32 *position, sint32 count)
{
    FUNCTION_MARKER(0x8005FF80u, "1.EXE");
    emit_fireballs(position, count, 16);
}

static void finish_blast_column(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FD2Cu, "1.EXE");
    uint32 iterations = frame_ticks;
    while ((sint32)iterations > 0)
    {
        --actor->spark_ticks;
        --actor->effect.column.delay;
        if ((sint8)actor->spark_ticks <= 0)
        {
            deactivate_actor(actor);
            return;
        }
        // the original drains the timer in one active frame
        ++iterations;
        if (actor->effect.column.delay < 0)
        {
            uint32 position[3];
            position[0] = actor->draw.position[0] - 383u + (game_random() & 0x2FFu);
            position[2] = actor->draw.position[2] - 383u + (game_random() & 0x2FFu);
            position[1] = actor->draw.position[1];
            emit_column_fireballs(position, 8);
            actor->effect.column.delay = 3;
        }
    }
}

static void raise_blast_column(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FC64u, "1.EXE");
    uint32 step = frame_ticks;
    for (uint32 i = 0; i < step; ++i)
    {
        --actor->spark_ticks;
        uint32 position[3] = {actor->draw.position[0], (uint32)actor->effect.column.height, actor->draw.position[2]};
        actor->effect.column.height = (sint16)(actor->effect.column.height - 96u);
        emit_blast_flames(position, 1, 40);
        if ((sint8)actor->spark_ticks < 0)
        {
            actor->spark_ticks = 16;
            actor->effect.column.delay = 0;
            actor->update = finish_blast_column;
            actor->draw.position[1] = (uint32)actor->effect.column.height - 31u;
            return;
        }
    }
}

static void expand_blast_wave(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005FA24u, "1.EXE");
    game_random();
    uint32 frames = frame_ticks;
    while (frames > 0)
    {
        --frames;
        if (actor->effect.wave.remaining == 24)
        {
            ACTOR *column = create_explosion_sprite(actor->draw.position, scene_model_id(31), 288, raise_blast_column);
            column->spark_ticks = 16;
            column->effect.column.delay = 0;
            game_random();
            column->effect.column.height = (sint16)(actor->draw.position[1] - 100u);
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
                uint32 index = (uint32)angle & 4095u;
                sint32 radius = actor->effect.wave.radius;
                uint32 position[3] = {actor->draw.position[0] + (uint32)((radius * game_sine[index]) >> 12),
                                      actor->draw.position[1] - 100u,
                                      actor->draw.position[2] + (uint32)((radius * game_cosine[index]) >> 12)};
                emit_blast_flames(position, 1, game_random() & 15u);
                if (angle <= 0)
                    break;
            }
            actor->spark_ticks = 1;
            actor->effect.wave.radius += 160;
            actor->effect.wave.count += 3;
        }
    }
}

void start_blast_wave(const ACTOR *source)
{
    FUNCTION_MARKER(0x8005F920u, "1.EXE");
    flash_at_actor(source);
    ACTOR *actor = create_sprite_actor(40);
    copy_effect_position(actor, source->draw.position);
    actor->update = expand_blast_wave;
    actor->effect.wave.remaining = 24;
    actor->spark_ticks = 0;
    game_random();
    actor->effect.wave.radius = 160;
    actor->effect.wave.count = 4;
}

static void direct_debris_velocity(SHORT_POINT *velocity, const uint32 *direction)
{
    FUNCTION_MARKER(0x8005EE38u, "1.EXE");
    uint32 angle = vector_bearing(direction[2], direction[0]);
    uint32 bearing = vector_bearing((uint32)velocity->z, (uint32)velocity->x);
    if (game_cosine[(angle - bearing) & 4095u] < 0)
    {
        velocity->z = (sint16)-velocity->z;
        velocity->x = (sint16)-velocity->x;
    }
}

static SHORT_POINT random_debris_velocity(uint32 factor, uint32 rise)
{
    uint32 x = (game_random() & 31u) - 15u;
    uint32 y = (game_random() & 31u) + rise;
    uint32 z = (game_random() & 31u) - 15u;
    SHORT_POINT velocity = {0};
    velocity.x = (sint16)((sint32)((x << 8) * factor) >> 16);
    velocity.y = (sint16)((sint32)((y << 8) * factor) >> 16);
    velocity.z = (sint16)((sint32)((z << 8) * factor) >> 16);
    return velocity;
}

static void fade_spark_trail(ACTOR *actor)
{
    FUNCTION_MARKER(0x80061018u, "1.EXE");
    if (actor->draw.sprite.radius < 31)
    {
        deactivate_actor(actor);
        return;
    }
    uint32 step = frame_ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - step * 10u);
    actor->draw.sprite.angle += step * (uint32)actor->effect.spin;
}

static void create_spark_trail(const ACTOR *source, uint16 model, sint16 size)
{
    FUNCTION_MARKER(0x80060F6Cu, "1.EXE");
    ACTOR *actor = create_explosion_sprite(source->draw.position, model, size, fade_spark_trail);
    actor->effect.spin = (sint16)((game_random() & 127u) - 63u);
}

static void move_trailing_spark(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060E20u, "1.EXE");
    uint32 *position = actor->draw.position;
    uint32 previous[3] = {position[0], position[1], position[2]};
    uint32 ticks = frame_ticks;
    SHORT_POINT *velocity = &actor->effect.tracer.velocity;
    for (uint32 i = 0; i < ticks; ++i)
    {
        position[0] += (uint32)velocity->x;
        position[1] -= (uint32)velocity->y;
        position[2] += (uint32)velocity->z;
        --velocity->y;
        if (actor->effect.tracer.delay < 0)
        {
            create_spark_trail(actor, scene_model_id(23), 100);
            create_spark_trail(actor, scene_model_id(30), 200);
            actor->effect.tracer.delay = 1;
        }
        --actor->effect.tracer.delay;
    }
    actor->effect.tracer.lifetime = (sint16)(actor->effect.tracer.lifetime - ticks);
    actor->draw.sprite.angle += ticks * (uint32)actor->effect.tracer.spin;
    if ((uint16)resolve_ground_contact(previous, position) || actor->effect.tracer.lifetime < 0)
        deactivate_actor(actor);
}

static void create_trailing_spark(const ACTOR *source, const uint32 *direction, sint16 lifetime, uint32 factor, uint32 rise)
{
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.depth_bias = 8;
    actor->draw.sprite.radius = 288;
    actor->draw.sprite.angle = 0;
    copy_effect_position(actor, source->draw.position);
    actor->update = move_trailing_spark;
    actor->effect.tracer.velocity = random_debris_velocity(factor, rise);
    if (direction)
        direct_debris_velocity(&actor->effect.tracer.velocity, direction);
    actor->effect.tracer.lifetime = lifetime;
    actor->effect.tracer.spin = (sint8)(game_random() + 129u);
    actor->effect.tracer.delay = 1;
}

void emit_trailing_sparks(const ACTOR *source, const uint32 *direction, sint16 lifetime, uint32 force, sint32 count)
{
    FUNCTION_MARKER(0x80060B84u, "1.EXE");
    for (sint32 i = 0; i < count; ++i)
    {
        create_trailing_spark(source, direction, lifetime, (uint32)((sint32)force >> 8), 7);
    }
}

void emit_directed_spark(const ACTOR *source, const uint32 *direction)
{
    FUNCTION_MARKER(0x80060D20u, "1.EXE");
    create_trailing_spark(source, direction, 128, 256, 15);
}

static void move_debris(ACTOR *actor, uint32 ticks)
{
    make_pitch_yaw_rotation(actor->effect.debris.pitch, actor->effect.debris.yaw, &actor->draw.rotation);
    actor->effect.debris.pitch += ticks * (uint32)actor->effect.debris.pitch_speed;
    actor->effect.debris.yaw += ticks * (uint32)actor->effect.debris.yaw_speed;
    actor->draw.position[0] += ticks * (uint32)actor->effect.debris.velocity.x;
    actor->draw.position[1] -= ticks * (uint32)actor->effect.debris.velocity.y;
    actor->draw.position[2] += ticks * (uint32)actor->effect.debris.velocity.z;
}

static void drop_debris(ACTOR *actor)
{
    FUNCTION_MARKER(0x80062588u, "1.EXE");
    uint32 ticks = frame_ticks;
    if (actor->effect.debris.floor < (sint32)actor->draw.position[1])
    {
        deactivate_actor(actor);
        return;
    }
    move_debris(actor, ticks);
    actor->effect.debris.velocity.y = (sint16)(actor->effect.debris.velocity.y - ticks);
}

static ACTOR *create_debris(const uint32 *position, uint16 model, ACTOR_UPDATE update, IMPACT_SOUND *sound)
{
    ACTOR *actor = create_model_actor(60);
    if (sound)
        native_impact_allocated_sound(sound);
    copy_effect_position(actor, position);
    actor->draw.model = model;
    actor->flags |= 2;
    actor->draw.depth_bias = 11;
    actor->update = update;
    actor->effect.debris.pitch = (uint16)game_random();
    actor->effect.debris.yaw = (uint16)game_random();
    actor->effect.debris.pitch_speed = (sint8)(game_random() + 129u);
    actor->effect.debris.yaw_speed = (sint16)((game_random() & 255u) - 127u);
    return actor;
}

uint32 emit_ground_debris(const uint32 *position, uint16 model, uint32 force, uint32 count, IMPACT_SOUND *sound)
{
    FUNCTION_MARKER(0x800623F8u, "1.EXE");
    uint32 result = count << 16;
    uint32 ground = 0u - terrain_height(position, NULL, NULL, sound);
    if (!ground)
        return result;
    for (sint32 i = 0; i < (sint16)count; ++i)
    {
        ACTOR *actor = create_debris(position, model, drop_debris, sound);
        actor->effect.debris.floor = (sint16)ground;
        actor->effect.debris.velocity = random_debris_velocity((uint32)((sint32)force >> 8), 7);
        result = (uint32)actor->effect.debris.velocity.z;
    }
    return result;
}

static sint16 damp_debris_speed(sint16 speed)
{
    return speed == -1 ? 0 : (sint16)(speed >> 1);
}

static void bounce_debris(ACTOR *actor)
{
    FUNCTION_MARKER(0x800628E4u, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->effect.debris.lifetime = (sint16)(actor->effect.debris.lifetime - ticks);
    if (actor->effect.debris.lifetime < 0)
    {
        deactivate_actor(actor);
        return;
    }
    uint32 *position = actor->draw.position;
    uint32 previous[3] = {position[0], position[1], position[2]};
    move_debris(actor, ticks);
    SHORT_POINT *velocity = &actor->effect.debris.velocity;
    if ((uint16)resolve_ground_contact(previous, position))
    {
        actor->effect.debris.pitch_speed = (sint8)damp_debris_speed(actor->effect.debris.pitch_speed);
        actor->effect.debris.yaw_speed = damp_debris_speed(actor->effect.debris.yaw_speed);
        velocity->x = damp_debris_speed(velocity->x);
        velocity->z = damp_debris_speed(velocity->z);
        velocity->y = (sint16)-(velocity->y >> 1);
        if (velocity->y < (sint32)ticks)
        {
            deactivate_actor(actor);
            return;
        }
    }
    velocity->y = (sint16)(velocity->y - ticks);
}

uint32 emit_bouncing_debris(const uint32 *position, const uint32 *direction, uint16 directed, uint16 model, sint16 lifetime, uint32 force, sint16 count)
{
    FUNCTION_MARKER(0x8006268Cu, "1.EXE");
    uint32 result = force;
    for (sint32 i = 0; i < count; ++i)
    {
        ACTOR *actor = create_debris(position, model, bounce_debris, NULL);
        actor->effect.debris.lifetime = lifetime;
        SHORT_POINT velocity = random_debris_velocity((uint32)((sint32)force >> 8), directed ? 15 : 7);
        if (directed && direction)
            direct_debris_velocity(&velocity, direction);
        actor->effect.debris.velocity = velocity;
        result = directed ? (uint16)velocity.z : (uint32)velocity.z;
    }
    return result;
}

static void smoke_fade(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060878u, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->draw.position[1] -= 12u * ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - 10u * ticks);
    actor->draw.sprite.angle += ticks * (uint32)actor->effect.smoke.spin;
    if (actor->draw.sprite.radius < 30)
        deactivate_actor(actor);
}

static void smoke_rise(ACTOR *actor)
{
    FUNCTION_MARKER(0x8006080Cu, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->effect.smoke.speed = (sint16)(actor->effect.smoke.speed - ticks);
    actor->draw.position[1] -= 12u * ticks;
    actor->draw.sprite.angle += ticks * (uint32)actor->effect.smoke.spin;
    if (actor->effect.smoke.speed < 0)
        actor->update = smoke_fade;
}

static void flame_rise(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060738u, "1.EXE");
    uint32 ticks = frame_ticks;
    sint32 movement = (sint32)(ticks * (uint32)actor->effect.smoke.speed);
    actor->effect.smoke.speed = (sint16)(actor->effect.smoke.speed + 2u * ticks);
    actor->draw.position[1] -= (uint32)(movement / 3);
    actor->draw.sprite.angle += ticks * (uint32)actor->effect.smoke.spin;
    if (actor->effect.smoke.speed > (actor->effect.smoke.threshold >> 1))
    {
        actor->update = smoke_rise;
        actor->draw.model = scene_model_id(39);
        actor->effect.smoke.speed = (game_random() & 15u) + 32u;
    }
}

static ACTOR *fire_create(const uint32 *pos, sint16 radius, ACTOR_UPDATE update)
{
    ACTOR *actor = create_explosion_sprite(pos, scene_model_id(31), radius, update);
    actor->draw.depth_bias = 11;
    actor->voice = -1;
    return actor;
}

static void fire_emit(const ACTOR *source, sint16 radius, uint32 spread, sint16 threshold, uint32 vary)
{
    ACTOR *flame = fire_create(source->draw.position, radius, flame_rise);
    flame->draw.position[0] += (game_random() & spread) - (spread >> 1);
    flame->draw.position[2] += (game_random() & spread) - (spread >> 1);
    flame->effect.smoke.speed = 0;
    flame->effect.smoke.threshold = threshold;
    if (vary)
        flame->effect.smoke.threshold += game_random() & 127u;
    flame->effect.smoke.spin = (sint16)((game_random() & 127u) - 64u);
}

static void fire_expire(ACTOR *actor, uint32 hide_placement)
{
    actor->effect.fire.remaining = (sint16)(actor->effect.fire.remaining - frame_ticks * 8u);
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
    FUNCTION_MARKER(0x80060154u, "1.EXE");
    for (sint32 i = 0; i < count; ++i)
    {
        fire_emit(actor, 288, 511, speed, 0);
    }
    fire_expire(actor, 1);
}

static void fire_update_placement(ACTOR *actor)
{
    FUNCTION_MARKER(0x8006027Cu, "1.EXE");
    actor->spark_ticks += frame_ticks;
    sint32 count = (sint8)actor->spark_ticks / 3;
    if (count)
        actor->spark_ticks = 0;
    sound_start_loop(actor, &actor->voice, 2048, 16);
    fire_emit_placement(actor, count, (sint16)(actor->effect.fire.speed + (game_random() & 127u)));
}

void sprite_start_placement_fire(uint32 *pos, uint32 placement)
{
    FUNCTION_MARKER(0x80060078u, "1.EXE");
    uint32 height = 0u - terrain_height(pos, NULL, NULL, NULL);
    if (height)
        pos[1] = height - 150u;
    ACTOR *actor = fire_create(pos, 288, fire_update_placement);
    actor->effect.fire.remaining = 4096;
    actor->effect.fire.speed = 192;
    actor->effect.fire.placement = placement;
    actor->spark_ticks = 0;
    actor->flags |= 64;
}

static void fire_emit_ground(ACTOR *actor, sint32 steps)
{
    FUNCTION_MARKER(0x8006061Cu, "1.EXE");
    for (sint32 i = steps; i >= 0; --i)
    {
        fire_emit(actor, 288, 255, 192, 1);
    }
    fire_expire(actor, 0);
}

static void fire_update_ground(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060404u, "1.EXE");
    actor->spark_ticks += frame_ticks;
    sint32 steps = (sint8)actor->spark_ticks / 5;
    if (steps)
        actor->spark_ticks = 0;
    sound_start_loop(actor, &actor->voice, 2048, 16);
    fire_emit_ground(actor, steps);
}

void sprite_start_ground_fire(const ACTOR *source, IMPACT_SOUND *sound)
{
    FUNCTION_MARKER(0x80060320u, "1.EXE");
    const uint32 *pos = source->draw.position;
    uint32 ground = 0u - terrain_height(pos, NULL, NULL, sound);
    if (!ground || (sint32)ground < (sint32)pos[1] || (sint32)(ground - 300u) >= (sint32)pos[1])
        return;
    ACTOR *actor = fire_create(pos, 288, fire_update_ground);
    native_impact_allocated_sound(sound);
    actor->draw.position[1] = ground - 288u;
    actor->effect.fire.remaining = 8192;
    actor->spark_ticks = 0;
    actor->flags |= 64;
}

static void fire_emit_actor(ACTOR *actor, sint32 count, sint16 radius)
{
    FUNCTION_MARKER(0x80060A60u, "1.EXE");
    for (sint32 i = 0; i < count; ++i)
    {
        fire_emit(actor, radius, 255, 92, 1);
    }
    fire_expire(actor, 0);
}

static void fire_follow_actor(ACTOR *actor)
{
    FUNCTION_MARKER(0x800609A4u, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->draw.sprite.angle += 20u * ticks;
    copy_effect_position(actor, actor->owner->draw.position);
    actor->effect.fire.elapsed = (sint16)(actor->effect.fire.elapsed + ticks);
    sint32 count = actor->effect.fire.elapsed / 2;
    if (count)
        actor->effect.fire.elapsed = 0;
    sound_start_loop(actor, &actor->voice, 2048, 16);
    fire_emit_actor(actor, count, actor->draw.sprite.radius);
}

ACTOR *sprite_start_actor_fire(ACTOR *source)
{
    FUNCTION_MARKER(0x800608F8u, "1.EXE");
    ACTOR *actor = fire_create(source->draw.position, 200, fire_follow_actor);
    actor->owner = source;
    retain_object_block(&source->block);
    actor->block.retained = &source->block;
    actor->effect.fire.remaining = 4096;
    actor->effect.fire.elapsed = 0;
    actor->flags |= 64;
    return actor;
}

static void fire_emit_map(const ACTOR *source, uint32 dx, uint32 dz, sint16 threshold)
{
    FUNCTION_MARKER(0x80060540u, "1.EXE");
    ACTOR *flame = fire_create(source->draw.position, 185, flame_rise);
    flame->draw.position[0] += dx;
    flame->draw.position[1] -= 92u;
    flame->draw.position[2] += dz;
    flame->effect.smoke.speed = 0;
    flame->effect.smoke.threshold = threshold;
    flame->effect.smoke.spin = (sint16)((game_random() & 127u) - 64u);
}

static void fire_update_map(ACTOR *actor)
{
    FUNCTION_MARKER(0x80060498u, "1.EXE");
    if (actor->visibility < 4)
        return;
    actor->spark_ticks -= frame_ticks;
    if ((sint8)actor->spark_ticks >= 0)
        return;
    actor->spark_ticks = (uint8)actor->effect.fire.interval;
    uint32 dx = (game_random() & 127u) - 63u;
    uint32 dz = (game_random() & 127u) - 63u;
    fire_emit_map(actor, dx, dz, (sint16)((game_random() & 63u) + 175u));
}

uint32 spawn_map_fire(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80065C7Cu, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.position[0] = base_x + (record->position & 4095u);
    actor->draw.position[1] = 0u - (uint16)record->orientation;
    actor->draw.position[2] = base_z + ((record->position >> 12) & 4095u);
    actor->draw.depth_bias = 11;
    actor->draw.sprite.radius = 288;
    actor->draw.sprite.angle = 0;
    actor->update = fire_update_map;
    actor->spark_ticks = 4;
    actor->effect.fire.interval = 4;
    actor->flags |= 32;
    return 0;
}

static void fountain_keep_base(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067494u, "1.EXE");
    (void)actor;
}

static void fountain_place_base(ACTOR *source, uint16 model)
{
    FUNCTION_MARKER(0x8006749Cu, "1.EXE");
    ACTOR *base = create_model_actor(56);
    base->draw.depth_bias = 8;
    copy_effect_position(base, source->draw.position);
    source->draw.position[1] = 0u - terrain_band_contact(source->draw.position, NULL, 0, NULL);
    base->draw.model = model;
    base->flags |= 66;
    set_identity_rotation(&base->draw.rotation);
    base->update = fountain_keep_base;
}

static void fountain_move_drop(ACTOR *actor)
{
    FUNCTION_MARKER(0x800677A4u, "1.EXE");
    uint32 heading = actor->effect.drop.heading & 4095u;
    uint32 ticks = frame_ticks;
    uint32 step = ticks << 2;
    uint32 dx = step * (uint32)game_cosine[heading];
    uint32 dz = step * (uint32)game_sine[heading];
    sint16 speed = actor->effect.drop.speed;
    actor->draw.position[0] += (uint32)((sint32)dx >> 12);
    actor->draw.position[2] += (uint32)((sint32)dz >> 12);
    actor->draw.position[1] -= (uint32)speed * ticks;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + (speed > 0 ? 2u * ticks : 0u - 2u * ticks));
    actor->effect.drop.speed = (sint16)(speed - ticks);
    if (actor->effect.drop.floor < (sint32)actor->draw.position[1])
        deactivate_actor(actor);
}

static void fountain_emit(ACTOR *source)
{
    FUNCTION_MARKER(0x80067690u, "1.EXE");
    if (source->visibility < 4)
        return;
    uint32 count = frame_ticks;
    for (uint32 i = 0; i < count; ++i)
    {
        ACTOR *drop = create_sprite_actor(40);
        drop->draw.depth_bias = 11;
        drop->draw.sprite.radius = 100;
        drop->draw.sprite.angle = (uint16)game_random();
        drop->draw.model = scene_model_id(175);
        drop->flags |= 2;
        copy_effect_position(drop, source->draw.position);
        drop->update = fountain_move_drop;
        drop->effect.drop.heading = (uint16)game_random();
        drop->effect.drop.speed = (game_random() & 7u) + 48u;
        drop->effect.drop.floor = (sint16)source->draw.position[1];
        drop->draw.position[1] -= i * 50u;
    }
    sound_start_loop(source, &source->voice, 2048, 68);
}

uint32 spawn_map_fountain(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x8006754Cu, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    actor->draw.position[0] = base_x + (record->position & 4095u);
    actor->draw.position[1] = 0u - (uint16)record->orientation;
    actor->draw.position[2] = base_z + ((record->position >> 12) & 4095u);
    actor->flags |= 32;
    actor->update = fountain_emit;
    fountain_place_base(actor, scene_model_id(38));
    actor->voice = -1;
    return 255;
}

uint32 sprite_start_fountain(ACTOR *source)
{
    FUNCTION_MARKER(0x80067604u, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    copy_effect_position(actor, source->draw.position);
    actor->draw.position[1] += 100;
    actor->flags |= 64;
    actor->update = fountain_emit;
    fountain_place_base(source, scene_model_id(38));
    actor->voice = -1;
    return 255;
}

static void sprite_move_strike(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003F6D0u, "1.EXE");
    uint32 ticks = frame_ticks;
    actor->draw.position[0] += ticks * (uint32)actor->effect.spark.dx;
    actor->draw.position[1] += ticks * (uint32)actor->effect.spark.dy;
    actor->draw.position[2] += ticks * (uint32)actor->effect.spark.dz;
    actor->draw.sprite.angle += ticks * (uint32)actor->effect.spark.spin;
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius - ticks * (uint32)(sint8)actor->spark_ticks);
    if (actor->draw.sprite.radius < 10)
        deactivate_actor(actor);
}

void sprite_emit_strike(const uint32 *pos)
{
    FUNCTION_MARKER(0x8003F5CCu, "1.EXE");
    uint32 ticks = frame_ticks;
    for (uint32 i = 0; i < ticks; ++i)
    {
        ACTOR *actor = create_explosion_sprite(pos, scene_model_id(110), 100, sprite_move_strike);
        actor->draw.depth_bias = 11;
        actor->effect.spark.dx = (sint16)(((game_random() & 31u) - 15u) >> 1);
        actor->effect.spark.dy = (sint16)(0u - (game_random() & 7u));
        actor->effect.spark.dz = (sint16)(((game_random() & 31u) - 15u) >> 1);
        actor->effect.spark.spin = (sint16)((game_random() & 255u) - 127u);
        actor->spark_ticks = (game_random() & 3u) + 2u;
    }
}

static void sprite_raise_marker(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040E94u, "1.EXE");
    actor->effect.marker_distance -= frame_ticks << 2;
    if ((sint32)actor->effect.marker_distance < 0)
        deactivate_actor(actor);
    actor->draw.position[1] -= frame_ticks << 2;
}

void sprite_start_rising_marker(const ACTOR *source)
{
    FUNCTION_MARKER(0x80040EF4u, "1.EXE");
    if (!pedestrian_effects)
        return;
    ACTOR *actor = create_explosion_sprite(source->draw.position, scene_model_id(209), 128, sprite_raise_marker);
    actor->draw.position[1] -= 256u;
    actor->effect.marker_distance = 4000;
}

static void sprite_raise_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067CF4u, "1.EXE");
    uint32 ticks = frame_ticks;
    uint32 movement = ticks * (uint32)actor->effect.smoke.speed;
    actor->effect.smoke.speed = (sint16)(actor->effect.smoke.speed + 2u * ticks);
    actor->draw.position[1] -= (uint32)((sint32)movement >> 2);
    actor->draw.sprite.angle += ticks * (uint32)actor->effect.smoke.spin;
    if (actor->effect.smoke.threshold < actor->effect.smoke.speed)
        deactivate_actor(actor);
}

static void sprite_emit_attached_flame(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067BB4u, "1.EXE");
    if (actor->visibility < 4)
        return;
    actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
    if (actor->effect.lifetime > 0)
        return;
    actor->effect.lifetime = 3;
    ACTOR *flame = create_sprite_actor(40);
    const uint32 offset[3] = {0, 0u - 75u, 0};
    transform_world_point(&actor->owner->draw.rotation, actor->owner->draw.position, offset, actor->draw.position);
    flame->draw.depth_bias = 11;
    flame->draw.position[0] = actor->draw.position[0] + (game_random() & 63u) - 31u;
    flame->draw.position[1] = actor->draw.position[1] - 22u;
    flame->draw.position[2] = actor->draw.position[2] + (game_random() & 63u) - 31u;
    flame->draw.model = scene_model_id(31);
    flame->flags |= 2;
    flame->draw.sprite.radius = 45;
    flame->draw.sprite.angle = 0;
    flame->update = sprite_raise_flame;
    flame->effect.smoke.speed = 0;
    flame->effect.smoke.threshold = (game_random() & 15u) + 32u;
    flame->effect.smoke.spin = (sint16)((game_random() & 127u) - 63u);
}

void sprite_attach_flame(ACTOR *owner)
{
    FUNCTION_MARKER(0x800678D8u, "1.EXE");
    if (owner->visibility < 4)
        return;
    ACTOR *actor = create_child_sprite(40, owner);
    copy_effect_position(actor, owner->draw.position);
    actor->draw.position[1] -= 75u;
    actor->update = sprite_emit_attached_flame;
    actor->effect.lifetime = 3;
}
