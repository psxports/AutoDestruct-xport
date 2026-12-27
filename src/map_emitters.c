#include "sprite_effects.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_random.h"
#include "game_time.h"
#include "sound_voices.h"
#include "psx.h"

static void emitter_place(ACTOR *actor, const MAP_EFFECT *rec, uint32 base_x, uint32 base_z, ACTOR_UPDATE update)
{
    actor->draw.pos.ux = base_x + (rec->pos & 4095);
    actor->draw.pos.uy = -((uint16)rec->orientation);
    actor->draw.pos.uz = base_z + (rec->pos >> 12 & 4095);
    actor->flags |= 32;
    actor->update = update;
}

static void emitter_copy_pos(ACTOR *actor, const ACTOR *src)
{
    actor->draw.pos = src->draw.pos;
}

static void firework_fly(ACTOR *actor)
{
    FUNCTION_MARKER(0x800657F8, "1.EXE");
    uint32 ticks = frame_ticks;
    if (actor->effect.firework.distance >= 4445)
    {
        uint32 count = (game_random() & 3) + 1;
        for (uint32 i = 0; i < count; ++i)
        {
            emit_directed_spark(actor, &actor->draw.pos);
        }
        emit_falling_fragments(&actor->draw.pos, scene_model_id(48), 10485, 24);
        deactivate_actor(actor);
        return;
    }
    sint16 speed = (sint16)(actor->effect.firework.speed + actor->effect.firework.acceleration * ticks);
    actor->effect.firework.speed = speed >= 251 ? 250 : speed;
    actor->effect.firework.yaw += ticks << 7;
    make_pitch_yaw_rot(actor->effect.firework.pitch, actor->effect.firework.yaw, &actor->draw.rot);
    SHORT_POINT offset = {.z = (sint16)((0 - (uint32)actor->effect.firework.speed) * ticks)};
    transform_add_offset(&actor->draw.rot, &actor->draw.pos, &offset);
    actor->effect.firework.distance -= offset.z;
    update_projectile_trail(actor, scene_model_id(23), 100, actor->effect.firework.radius, 0);
}

static void firework_launch(const ACTOR *src)
{
    FUNCTION_MARKER(0x80065704, "1.EXE");
    ACTOR *actor = create_model_actor(88);
    actor->draw.depth_bias = 8;
    emitter_copy_pos(actor, src);
    actor->draw.model = scene_model_id(130);
    actor->flags |= 66;
    make_pitch_yaw_rot(0xFC7C, 0, &actor->draw.rot);
    actor->update = firework_fly;
    actor->effect.firework.speed = game_random() & 63;
    actor->effect.firework.acceleration = (game_random() & 3) + 1;
    actor->effect.firework.distance = 0;
    actor->effect.firework.pitch = 0xFC7C;
    actor->effect.firework.yaw = 0;
    actor->voice = -1;
    actor->effect.firework.radius = (game_random() & 63) + 100;
    actor->trail.initialized = 0;
}

static void firework_update_launcher(ACTOR *actor)
{
    FUNCTION_MARKER(0x800656AC, "1.EXE");
    if (actor->visibility < 4)
        return;
    actor->spark_ticks -= frame_ticks;
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->spark_ticks = 127;
        firework_launch(actor);
    }
}

void spawn_firework_launcher(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80065610, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    emitter_place(actor, rec, base_x, base_z, firework_update_launcher);
    actor->spark_ticks = 127;
}

static void plume_move(ACTOR *actor, uint32 ticks)
{
    FUNCTION_MARKER(0x80065B84, "1.EXE");
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + (ticks << 2));
    actor->spark_ticks -= ticks;
    actor->draw.spr.angle += actor->effect.vapor.spin * ticks;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor->draw.pos.axis[axis] -= actor->effect.vapor.vel.axis[axis] * ticks;
    }
}

static void plume_drift(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065C10, "1.EXE");
    plume_move(actor, frame_ticks);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->draw.model = scene_model_id(45);
        actor->spark_ticks = (game_random() & 63) + 20;
        deactivate_actor(actor);
    }
}

static void plume_emit_directed(ACTOR *src)
{
    FUNCTION_MARKER(0x80065A4C, "1.EXE");
    if (src->visibility < 4)
        return;
    src->effect.plume.delay -= frame_ticks;
    if ((sint32)src->effect.plume.delay >= 0)
        return;
    ACTOR *actor = create_spr_actor(48);
    actor->draw.model = scene_model_id(44);
    actor->flags |= 66;
    emitter_copy_pos(actor, src);
    actor->draw.spr.radius = 75;
    actor->update = plume_drift;
    actor->spark_ticks = (game_random() & 31) + 32;
    actor->effect.vapor.spin = (game_random() & 127) - 63;
    actor->draw.depth_bias = 8;
    GAME_ROTATION matrix = {0};
    SHORT_VECTOR *vel = &actor->effect.vapor.vel;
    vel->x = -20;
    vel->y = vel->z = 0;
    make_yaw_rot(map_effect(src->effect.plume.effect_id)->orientation >> 14 & 0xF80, &matrix);
    rotate_short_vector(&matrix, vel->axis, vel->axis);
    src->effect.plume.delay = 3;
}

void spawn_directed_plume(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x800659AC, "1.EXE");
    ACTOR *actor = create_model_actor(56);
    emitter_place(actor, rec, base_x, base_z, plume_emit_directed);
    actor->effect.plume.effect_id = map_effect_id(rec);
    actor->effect.plume.delay = 3;
}

static void plume_rise(ACTOR *actor, uint32 ticks)
{
    FUNCTION_MARKER(0x80065EB0, "1.EXE");
    actor->draw.spr.radius = (sint16)(actor->draw.spr.radius + ticks);
    actor->spark_ticks -= ticks;
    actor->draw.pos.uy -= ticks << 2;
    actor->draw.spr.angle += ticks * actor->effect.vapor.spin;
}

static void plume_finish(ACTOR *actor)
{
    FUNCTION_MARKER(0x80066048, "1.EXE");
    plume_rise(actor, frame_ticks);
    if ((sint8)actor->spark_ticks < 0)
        deactivate_actor(actor);
}

static void plume_advance(ACTOR *actor, uint32 model, ACTOR_UPDATE next)
{
    plume_rise(actor, frame_ticks);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->draw.model = scene_model_id(model);
        actor->spark_ticks = (game_random() & 31) + 20;
        actor->update = next;
    }
}

static void plume_dissipate(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065FD8, "1.EXE");
    plume_advance(actor, 47, plume_finish);
}

static void plume_expand(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065F68, "1.EXE");
    plume_advance(actor, 46, plume_dissipate);
}

static void plume_form(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065EF8, "1.EXE");
    plume_advance(actor, 45, plume_expand);
}

static void plume_emit_rising(ACTOR *src)
{
    FUNCTION_MARKER(0x80065DD0, "1.EXE");
    if (src->visibility < 4)
        return;
    src->effect.plume.delay -= frame_ticks;
    if ((sint32)src->effect.plume.delay >= 0)
        return;
    ACTOR *actor = create_spr_actor(40);
    actor->flags |= 2;
    actor->draw.model = scene_model_id(44);
    emitter_copy_pos(actor, src);
    actor->draw.spr.radius = 140;
    actor->update = plume_form;
    actor->spark_ticks = (game_random() & 31) + 20;
    actor->effect.vapor.spin = (game_random() & 127) - 63;
    actor->draw.depth_bias = 11;
    src->effect.plume.delay = 15;
}

void spawn_rising_plume(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80065D34, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    emitter_place(actor, rec, base_x, base_z, plume_emit_rising);
    actor->effect.plume.delay = 15;
}

static void map_sound_update(ACTOR *actor)
{
    FUNCTION_MARKER(0x80069018, "1.EXE");
    if (!(actor->flags & 1))
    {
        sound_stop_loop(&actor->voice);
        return;
    }
    if (actor->visibility < 5 && !actor->effect.ambient_sound.started)
        return;
    sound_start_loop(actor, &actor->voice, 1024, actor->effect.ambient_sound.sample);
    actor->effect.ambient_sound.started = 1;
}

void spawn_map_sound(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80068F70, "1.EXE");
    ACTOR *actor = create_spr_actor(40);
    emitter_place(actor, rec, base_x, base_z, map_sound_update);
    actor->voice = -1;
    actor->effect.ambient_sound.started = 0;
    actor->effect.ambient_sound.sample = 69;
}
