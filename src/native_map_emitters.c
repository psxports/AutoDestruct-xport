#include "sprite_effects.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_random.h"
#include "game_time.h"
#include "sound_voices.h"
#include "psx.h"

static void emitter_place(ACTOR *actor, const MAP_EFFECT *record, uint32 base_x, uint32 base_z, ACTOR_UPDATE update)
{
    actor->draw.position[0] = base_x + (record->position & 4095u);
    actor->draw.position[1] = 0u - (uint16)record->orientation;
    actor->draw.position[2] = base_z + ((record->position >> 12) & 4095u);
    actor->flags |= 32;
    actor->update = update;
}

static void emitter_copy_pos(ACTOR *actor, const ACTOR *source)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor->draw.position[axis] = source->draw.position[axis];
    }
}

static void firework_fly(ACTOR *actor)
{
    FUNCTION_MARKER(0x800657F8u, "1.EXE");
    uint32 ticks = frame_ticks;
    if (actor->effect.firework.distance >= 4445)
    {
        uint32 count = (game_random() & 3u) + 1u;
        for (uint32 i = 0; i < count; ++i)
        {
            emit_directed_spark(actor, actor->draw.position);
        }
        emit_falling_fragments(actor->draw.position, scene_model_id(48), 10485, 24);
        deactivate_actor(actor);
        return;
    }
    sint16 speed = (sint16)(actor->effect.firework.speed + (uint32)actor->effect.firework.acceleration * ticks);
    actor->effect.firework.speed = speed >= 251 ? 250 : speed;
    actor->effect.firework.yaw += ticks << 7;
    make_pitch_yaw_rotation(actor->effect.firework.pitch, actor->effect.firework.yaw, &actor->draw.rotation);
    SHORT_POINT offset = {.z = (sint16)((0u - (uint32)actor->effect.firework.speed) * ticks)};
    transform_add_offset(&actor->draw.rotation, actor->draw.position, &offset);
    actor->effect.firework.distance -= offset.z;
    update_projectile_trail(actor, scene_model_id(23), 100, actor->effect.firework.radius, 0);
}

static void firework_launch(const ACTOR *source)
{
    FUNCTION_MARKER(0x80065704u, "1.EXE");
    ACTOR *actor = create_model_actor(88);
    actor->draw.depth_bias = 8;
    emitter_copy_pos(actor, source);
    actor->draw.model = scene_model_id(130);
    actor->flags |= 66;
    make_pitch_yaw_rotation(0xFC7C, 0, &actor->draw.rotation);
    actor->update = firework_fly;
    actor->effect.firework.speed = game_random() & 63u;
    actor->effect.firework.acceleration = (game_random() & 3u) + 1u;
    actor->effect.firework.distance = 0;
    actor->effect.firework.pitch = 0xFC7C;
    actor->effect.firework.yaw = 0;
    actor->voice = -1;
    actor->effect.firework.radius = (game_random() & 63u) + 100u;
    actor->trail.initialized = 0;
}

static void firework_update_launcher(ACTOR *actor)
{
    FUNCTION_MARKER(0x800656ACu, "1.EXE");
    if (actor->visibility < 4)
        return;
    actor->spark_ticks -= frame_ticks;
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->spark_ticks = 127;
        firework_launch(actor);
    }
}

uint32 spawn_firework_launcher(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80065610u, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    emitter_place(actor, record, base_x, base_z, firework_update_launcher);
    actor->spark_ticks = 127;
    return 0;
}

static void plume_move(ACTOR *actor, uint32 ticks)
{
    FUNCTION_MARKER(0x80065B84u, "1.EXE");
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + (ticks << 2));
    actor->spark_ticks -= ticks;
    actor->draw.sprite.angle += actor->effect.vapor.spin * ticks;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor->draw.position[axis] -= (uint32)actor->effect.vapor.velocity[axis] * ticks;
    }
}

static void plume_drift(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065C10u, "1.EXE");
    plume_move(actor, frame_ticks);
    if ((sint8)actor->spark_ticks < 0)
    {
        actor->draw.model = scene_model_id(45);
        actor->spark_ticks = (game_random() & 63u) + 20u;
        deactivate_actor(actor);
    }
}

static void plume_emit_directed(ACTOR *source)
{
    FUNCTION_MARKER(0x80065A4Cu, "1.EXE");
    if (source->visibility < 4)
        return;
    source->effect.plume.delay -= frame_ticks;
    if ((sint32)source->effect.plume.delay >= 0)
        return;
    ACTOR *actor = create_sprite_actor(48);
    actor->draw.model = scene_model_id(44);
    actor->flags |= 66;
    emitter_copy_pos(actor, source);
    actor->draw.sprite.radius = 75;
    actor->update = plume_drift;
    actor->spark_ticks = (game_random() & 31u) + 32u;
    actor->effect.vapor.spin = (game_random() & 127u) - 63u;
    actor->draw.depth_bias = 8;
    GAME_ROTATION matrix = {0};
    sint16 *velocity = actor->effect.vapor.velocity;
    velocity[0] = -20;
    velocity[1] = velocity[2] = 0;
    make_yaw_rotation((map_effect(source->effect.plume.effect_id)->orientation >> 14) & 0xF80u, &matrix);
    rotate_short_vector(&matrix, velocity, velocity);
    source->effect.plume.delay = 3;
}

uint32 spawn_directed_plume(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x800659ACu, "1.EXE");
    ACTOR *actor = create_model_actor(56);
    emitter_place(actor, record, base_x, base_z, plume_emit_directed);
    actor->effect.plume.effect_id = map_effect_id(record);
    actor->effect.plume.delay = 3;
    return 0;
}

static void plume_rise(ACTOR *actor, uint32 ticks)
{
    FUNCTION_MARKER(0x80065EB0u, "1.EXE");
    actor->draw.sprite.radius = (sint16)(actor->draw.sprite.radius + ticks);
    actor->spark_ticks -= ticks;
    actor->draw.position[1] -= ticks << 2;
    actor->draw.sprite.angle += ticks * actor->effect.vapor.spin;
}

static void plume_finish(ACTOR *actor)
{
    FUNCTION_MARKER(0x80066048u, "1.EXE");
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
        actor->spark_ticks = (game_random() & 31u) + 20u;
        actor->update = next;
    }
}

static void plume_dissipate(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065FD8u, "1.EXE");
    plume_advance(actor, 47, plume_finish);
}

static void plume_expand(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065F68u, "1.EXE");
    plume_advance(actor, 46, plume_dissipate);
}

static void plume_form(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065EF8u, "1.EXE");
    plume_advance(actor, 45, plume_expand);
}

static void plume_emit_rising(ACTOR *source)
{
    FUNCTION_MARKER(0x80065DD0u, "1.EXE");
    if (source->visibility < 4)
        return;
    source->effect.plume.delay -= frame_ticks;
    if ((sint32)source->effect.plume.delay >= 0)
        return;
    ACTOR *actor = create_sprite_actor(40);
    actor->flags |= 2;
    actor->draw.model = scene_model_id(44);
    emitter_copy_pos(actor, source);
    actor->draw.sprite.radius = 140;
    actor->update = plume_form;
    actor->spark_ticks = (game_random() & 31u) + 20u;
    actor->effect.vapor.spin = (game_random() & 127u) - 63u;
    actor->draw.depth_bias = 11;
    source->effect.plume.delay = 15;
}

uint32 spawn_rising_plume(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80065D34u, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    emitter_place(actor, record, base_x, base_z, plume_emit_rising);
    actor->effect.plume.delay = 15;
    return 0;
}

static void map_sound_update(ACTOR *actor)
{
    FUNCTION_MARKER(0x80069018u, "1.EXE");
    if (!(actor->flags & 1u))
    {
        sound_stop_loop(&actor->voice);
        return;
    }
    if (actor->visibility < 5 && !actor->effect.ambient_sound.started)
        return;
    sound_start_loop(actor, &actor->voice, 1024, actor->effect.ambient_sound.sample);
    actor->effect.ambient_sound.started = 1;
}

uint32 spawn_map_sound(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    FUNCTION_MARKER(0x80068F70u, "1.EXE");
    ACTOR *actor = create_sprite_actor(40);
    emitter_place(actor, record, base_x, base_z, map_sound_update);
    actor->voice = -1;
    actor->effect.ambient_sound.started = 0;
    actor->effect.ambient_sound.sample = 69;
    return 0;
}
