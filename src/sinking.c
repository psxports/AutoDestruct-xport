#include <stdlib.h>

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

static void sinking_orientation(ACTOR *object, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x8005413C, "1.EXE");
    *angles = (MODEL_ANGLES){0};
}

static const ACTOR_METHODS sinking_methods = {.speed = actor_stationary, .heading = actor_stationary, .orientation = sinking_orientation};

static void update_bubble(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005414C, "1.EXE");
    uint32 movement = actor->effect.bubble.speed * frame_ticks;
    uint32 radius = actor->bubble_x_radius;
    WORLD_VECTOR *pos = &actor->draw.pos;
    pos->uy -= movement;
    sint32 dz = actor->draw.bubble_z_radius * game_cosine[actor->effect.bubble.z_phase];
    pos->ux = ((uint32)actor->effect.bubble.x << 4) + (((sint32)(radius * game_sine[actor->effect.bubble.x_phase])) >> 12);
    pos->uz = ((uint32)actor->effect.bubble.z << 4) + (dz >> 12);
    actor->effect.bubble.x_phase = actor->effect.bubble.x_phase + movement & 4095;
    actor->effect.bubble.z_phase = actor->effect.bubble.z_phase + radius * frame_ticks & 4095;
    if (pos->y < (sint32)actor->owner->effect.sinking.surface || actor->visibility < 5)
        deactivate_actor(actor);
}

static void emit_bubbles(ACTOR *object, uint32 use_shape, uint32 count)
{
    FUNCTION_MARKER(0x800542C0, "1.EXE");
    if (game_random() % 5 || object->visibility < 5)
        return;
    uint32 random = game_random();
    uint32 radius = random % 100;
    const COLLISION_SHAPE *shape = NULL;
    if (use_shape)
    {
        shape = col_shape(col_shape_id(object->draw.model));
        uint32 divisor = shape->len;
        if (!divisor)
            abort();
        radius = (random % divisor) >> 1;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        ACTOR *bubble = create_child_spr(44, object);
        bubble->draw.depth_bias = 11;
        bubble->draw.spr.angle = 0;
        bubble->draw.spr.radius = (sint16)((game_random() & 15) + 26);
        bubble->flags |= 0x42;
        bubble->update = update_bubble;
        bubble->draw.model = scene_model_id(56);
        uint32 angle = game_random() & 4095;
        sint32 dz = radius * game_cosine[angle];
        WORLD_VECTOR *pos = &bubble->draw.pos;
        pos->ux = object->draw.pos.ux + (((sint32)(radius * game_sine[angle])) >> 12);
        pos->uz = object->draw.pos.uz + (dz >> 12);
        pos->uy = object->draw.pos.uy + 100;
        if (shape)
            pos->uy += shape->height;
        if (pos->y >= 0)
            pos->uy = 0xFFFFFFFF;
        bubble->effect.bubble.x = (sint16)(pos->x >> 4);
        bubble->effect.bubble.z = (sint16)(pos->z >> 4);
        bubble->effect.bubble.speed = game_random() & 15;
        if (!bubble->effect.bubble.speed)
            bubble->effect.bubble.speed = 1;
        bubble->bubble_x_radius = (sint8)(game_random() & 63);
        bubble->draw.bubble_z_radius = (sint8)(game_random() & 127);
    }
}

static uint32 sinking_complete(ACTOR *actor)
{
    FUNCTION_MARKER(0x80054594, "1.EXE");
    if (actor->draw.pos.y >= (sint32)(actor->effect.sinking.surface + actor->effect.sinking.depth))
        return 1;
    uint32 step = frame_ticks << 8;
    actor->draw.pos.uy += (sint32)(step * 768) >> 16;
    actor->effect.sinking.phase += (uint16)((sint32)(step * 3584) >> 16);
    make_pitch_rot(game_sine[actor->effect.sinking.phase & 4095] >> 4, &actor->draw.rot);
    compose_rot(&actor->effect.sinking.initial, &actor->draw.rot, &actor->draw.rot);
    return 0;
}

static void update_sinking_model(ACTOR *actor)
{
    FUNCTION_MARKER(0x80054660, "1.EXE");
    if (sinking_complete(actor))
    {
        if (!actor->effect.sinking.persistent)
            deactivate_actor(actor);
        return;
    }
    if ((sint32)actor->effect.sinking.surface < actor->draw.pos.y)
        emit_bubbles(actor, 0, 1);
}

static void sinking_wheels(ACTOR *actor)
{
    FUNCTION_MARKER(0x800546D4, "1.EXE");
    load_rot(&actor->draw.rot);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(i + 5, actor->draw.pos.axis[i]);
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        transform_next_point(&wheel_offsets[i], &actor->parts[i].pos);
        actor->parts[i].rot = actor->draw.rot;
    }
}

static void update_sinking_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x800547EC, "1.EXE");
    if (sinking_complete(actor))
        return;
    if ((sint32)actor->effect.sinking.surface < actor->draw.pos.y)
    {
        emit_bubbles(actor, 0, 4);
        if (game_random() % 7 == 0)
            sound_play(3, 2048, 128, NULL);
    }
    if (actor->draw.model == (uint32)(sint16)scene_model_id(13))
        sinking_wheels(actor);
}

static void update_sinking_character(ACTOR *actor)
{
    FUNCTION_MARKER(0x800548B0, "1.EXE");
    if (sinking_complete(actor))
    {
        if (!actor->effect.sinking.persistent)
            deactivate_actor(actor);
        return;
    }
    if ((sint32)actor->effect.sinking.surface < actor->draw.pos.y)
        emit_bubbles(actor, 0, 1);
    anim_pose(actor, 0);
}

uint32 start_sinking(ACTOR *object, uint32 mode)
{
    FUNCTION_MARKER(0x80054934, "1.EXE");
    if (!mode)
        sound_play(51, 1024, 255, NULL);
    ACTOR *actor = create_model_actor(mode == 1 ? 456 : mode == 0 ? 228 : 84);
    actor->draw.depth_bias = 11;
    actor->draw.pos = object->draw.pos;
    actor->flags |= mode > 1 ? 0x42 : 2u;
    actor->draw.model = object->draw.model;
    actor->update = update_sinking_model;
    if (mode == 1)
    {
        actor->update = update_sinking_character;
        anim_set_limbs(actor, 0, 0);
        attach_actor_models(actor, 10);
        actor->anim.state = 1;
    }
    else if (!mode)
    {
        actor->update = update_sinking_vehicle;
        object->flags = 1;
        if (object->draw.model == (uint32)(sint16)scene_model_id(13))
        {
            attach_actor_models(actor, 4);
            for (uint32 i = 0; i < 4; ++i)
            {
                actor->parts[i].depth_bias = 15;
                actor->parts[i].model = scene_model_id(14);
            }
        }
    }
    actor->draw.rot = object->draw.rot;
    actor->draw.rot.coefficient[9] = 0;
    actor->effect.sinking.initial = actor->draw.rot;
    actor->methods = &sinking_methods;
    actor->effect.sinking.persistent = mode == 4;
    if (scene_actors.camera_target == object)
    {
        ACTOR *follower = create_model_actor(56);
        follower->update = idle_actor;
        follower->methods = &sinking_methods;
        follower->draw.pos.ux = object->draw.pos.ux;
        follower->draw.pos.uy = object->draw.pos.uy;
        select_camera_target(follower);
        follower->draw.pos.uz = object->draw.pos.uz;
    }
    uint32 depth = 0 - terrain_height(&object->draw.pos, NULL, NULL, NULL);
    actor->effect.sinking.surface = depth;
    if ((sint32)depth < 0)
        depth = 0 - depth;
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(object->draw.model));
    depth -= shape->height / 2;
    actor->effect.sinking.depth = (sint16)depth > 1200 ? 1200 : (sint16)depth;
    uint32 result = emit_col_fragments(actor);
    if (mode)
        result = sound_play(51, 1024, 0, &object->draw.pos);
    return result;
}
