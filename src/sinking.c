#include "sinking.h"
#include "actor_animation.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "psx.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include <stdlib.h>

static void sinking_orientation(ACTOR *object, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x8005413Cu, "1.EXE");
    (void)object;
    *angles = (MODEL_ANGLES){0};
}

static const ACTOR_METHODS sinking_methods = {
    .speed = actor_stationary,
    .heading = actor_stationary,
    .orientation = sinking_orientation
};

static void update_bubble(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005414Cu, "1.EXE");
    uint32 movement = actor->effect.bubble.speed * frame_ticks;
    uint32 radius = (uint32)(sint32)actor->bubble_x_radius;
    uint32 *position = actor->draw.position;
    position[1] -= movement;
    sint32 dx = (sint32)(radius * (uint32)game_sine[actor->effect.bubble.x_phase]);
    sint32 dz = actor->draw.bubble_z_radius * game_cosine[actor->effect.bubble.z_phase];
    position[0] = ((uint32)(sint32)actor->effect.bubble.x << 4) + (uint32)(dx >> 12);
    position[2] = ((uint32)(sint32)actor->effect.bubble.z << 4) + (uint32)(dz >> 12);
    actor->effect.bubble.x_phase = (actor->effect.bubble.x_phase + movement) & 4095u;
    actor->effect.bubble.z_phase = (actor->effect.bubble.z_phase + radius * frame_ticks) & 4095u;
    if ((sint32)position[1] < (sint32)actor->owner->effect.sinking.surface || actor->visibility < 5)
        deactivate_actor(actor);
}

static void emit_bubbles(ACTOR *object, uint32 use_shape, uint32 count)
{
    FUNCTION_MARKER(0x800542C0u, "1.EXE");
    if (game_random() % 5u || object->visibility < 5)
        return;
    uint32 random = game_random();
    uint32 radius = random % 100u;
    const COLLISION_SHAPE *shape = NULL;
    if (use_shape)
    {
        shape = collision_shape(collision_shape_id(object->draw.model));
        uint32 divisor = (uint32)(sint32)shape->length;
        if (!divisor)
            abort();
        radius = (random % divisor) >> 1;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        ACTOR *bubble = create_child_sprite(44u, object);
        bubble->draw.depth_bias = 11;
        bubble->draw.sprite.angle = 0;
        bubble->draw.sprite.radius = (sint16)((game_random() & 15u) + 26u);
        bubble->flags |= 0x42u;
        bubble->update = update_bubble;
        bubble->draw.model = scene_model_id(56);
        uint32 angle = game_random() & 4095u;
        sint32 dx = (sint32)(radius * (uint32)game_sine[angle]);
        sint32 dz = (sint32)(radius * (uint32)game_cosine[angle]);
        uint32 *position = bubble->draw.position;
        position[0] = object->draw.position[0] + (uint32)(dx >> 12);
        position[2] = object->draw.position[2] + (uint32)(dz >> 12);
        position[1] = object->draw.position[1] + 100u;
        if (shape)
            position[1] += (uint32)(sint32)shape->height;
        if ((sint32)position[1] >= 0)
            position[1] = 0xFFFFFFFFu;
        bubble->effect.bubble.x = (sint16)((sint32)position[0] >> 4);
        bubble->effect.bubble.z = (sint16)((sint32)position[2] >> 4);
        bubble->effect.bubble.speed = game_random() & 15u;
        if (!bubble->effect.bubble.speed)
            bubble->effect.bubble.speed = 1;
        bubble->bubble_x_radius = (sint8)(game_random() & 63u);
        bubble->draw.bubble_z_radius = (sint8)(game_random() & 127u);
    }
}

static uint32 sinking_complete(ACTOR *actor)
{
    FUNCTION_MARKER(0x80054594u, "1.EXE");
    uint32 limit = actor->effect.sinking.surface + (uint32)(sint32)actor->effect.sinking.depth;
    if ((sint32)actor->draw.position[1] >= (sint32)limit)
        return 1;
    uint32 step = frame_ticks << 8;
    actor->draw.position[1] += (uint32)((sint32)(step * 768u) >> 16);
    actor->effect.sinking.phase += (uint16)((sint32)(step * 3584u) >> 16);
    sint32 tilt = game_sine[actor->effect.sinking.phase & 4095u] >> 4;
    make_pitch_rotation((uint32)tilt, &actor->draw.rotation);
    compose_rotation(&actor->effect.sinking.initial, &actor->draw.rotation, &actor->draw.rotation);
    return 0;
}

static void update_sinking_model(ACTOR *actor)
{
    FUNCTION_MARKER(0x80054660u, "1.EXE");
    if (sinking_complete(actor))
    {
        if (!actor->effect.sinking.persistent)
            deactivate_actor(actor);
        return;
    }
    if ((sint32)actor->effect.sinking.surface < (sint32)actor->draw.position[1])
        emit_bubbles(actor, 0, 1);
}

static void sinking_wheels(ACTOR *actor)
{
    FUNCTION_MARKER(0x800546D4u, "1.EXE");
    load_rotation(&actor->draw.rotation);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(i + 5u, actor->draw.position[i]);
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        transform_next_point(&wheel_offsets[i], actor->parts[i].position);
        actor->parts[i].rotation = actor->draw.rotation;
    }
}

static void update_sinking_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x800547ECu, "1.EXE");
    if (sinking_complete(actor))
        return;
    if ((sint32)actor->effect.sinking.surface < (sint32)actor->draw.position[1])
    {
        emit_bubbles(actor, 0, 4);
        if (game_random() % 7u == 0)
            sound_play(3, 2048, 128, NULL);
    }
    if (actor->draw.model == (uint32)(sint32)(sint16)scene_model_id(13))
        sinking_wheels(actor);
}

static void update_sinking_character(ACTOR *actor)
{
    FUNCTION_MARKER(0x800548B0u, "1.EXE");
    if (sinking_complete(actor))
    {
        if (!actor->effect.sinking.persistent)
            deactivate_actor(actor);
        return;
    }
    if ((sint32)actor->effect.sinking.surface < (sint32)actor->draw.position[1])
        emit_bubbles(actor, 0, 1);
    animation_pose(actor, 0);
}

uint32 start_sinking(ACTOR *object, uint32 mode)
{
    FUNCTION_MARKER(0x80054934u, "1.EXE");
    if (!mode)
        sound_play(51, 1024, 255, NULL);
    ACTOR *actor = create_model_actor(mode == 1 ? 456u : mode == 0 ? 228u : 84u);
    actor->draw.depth_bias = 11;
    for (uint32 i = 0; i < 3; ++i)
    {
        actor->draw.position[i] = object->draw.position[i];
    }
    actor->flags |= mode > 1 ? 0x42u : 2u;
    actor->draw.model = object->draw.model;
    actor->update = update_sinking_model;
    if (mode == 1)
    {
        actor->update = update_sinking_character;
        animation_set_limbs(actor, 0, 0);
        attach_actor_models(actor, 10);
        actor->animation.state = 1;
    }
    else if (!mode)
    {
        actor->update = update_sinking_vehicle;
        object->flags = 1;
        if (object->draw.model == (uint32)(sint32)(sint16)scene_model_id(13))
        {
            attach_actor_models(actor, 4);
            for (uint32 i = 0; i < 4; ++i)
            {
                actor->parts[i].depth_bias = 15;
                actor->parts[i].model = scene_model_id(14);
            }
        }
    }
    actor->draw.rotation = object->draw.rotation;
    actor->draw.rotation.coefficient[9] = 0;
    actor->effect.sinking.initial = actor->draw.rotation;
    actor->methods = &sinking_methods;
    actor->effect.sinking.persistent = mode == 4;
    if (scene_actors.camera_target == object)
    {
        ACTOR *follower = create_model_actor(56);
        follower->update = idle_actor;
        follower->methods = &sinking_methods;
        follower->draw.position[0] = object->draw.position[0];
        follower->draw.position[1] = object->draw.position[1];
        select_camera_target(follower);
        follower->draw.position[2] = object->draw.position[2];
    }
    uint32 depth = 0u - terrain_height(object->draw.position, NULL, NULL, NULL);
    actor->effect.sinking.surface = depth;
    if ((sint32)depth < 0)
        depth = 0u - depth;
    const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(object->draw.model));
    depth -= (uint32)(shape->height / 2);
    actor->effect.sinking.depth = (sint16)depth > 1200 ? 1200 : (sint16)depth;
    uint32 result = emit_collision_fragments(actor);
    if (mode)
        result = (uint32)sound_play(51, 1024, 0, object->draw.position);
    return result;
}
