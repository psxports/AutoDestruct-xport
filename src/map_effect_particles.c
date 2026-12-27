#include <string.h>

#include "map_objects.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static void spin_attached_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067B0C, "1.EXE");
    ACTOR *owner = actor->owner;
    actor->prop.phase = (uint16)(actor->prop.phase + ((sint8)actor->kind) * frame_ticks);
    GAME_ROTATION rot = {0};
    make_yaw_rot(((sint16)actor->prop.phase), &rot);
    compose_rot(&owner->draw.rot, &rot, &actor->draw.rot);
    const WORLD_VECTOR offset = {(uint32)actor->prop.radius, 0 - 80u, 0};
    transform_world_point(&owner->draw.rot, &owner->draw.pos, &offset, &actor->draw.pos);
}

static void attach_rotor(ACTOR *owner, uint32 yaw, uint32 phase, uint16 model)
{
    FUNCTION_MARKER(0x80067950, "1.EXE");
    ACTOR *actor = create_child_model(56, owner);
    actor->draw.depth_bias = 8;
    actor->update = spin_attached_prop;
    actor->prop.phase = phase;
    actor->draw.model = model;
    actor->flags |= 2;
    actor->kind = 32;
    const WORLD_VECTOR offset = {0, 0 - 80u, 0};
    actor->prop.radius = (sint16)offset.ux;
    transform_world_point(&owner->draw.rot, &owner->draw.pos, &offset, &actor->draw.pos);
    make_yaw_rot(yaw, &actor->draw.rot);
}

void attach_level_rotor(ACTOR *actor, uint32 yaw)
{
    FUNCTION_MARKER(0x80067A1C, "1.EXE");
    uint16 model = scene_model_id(182);
    attach_rotor(actor, yaw, game_random() & 4095, model);
}

void attach_prop_rotor(ACTOR *actor, uint32 yaw)
{
    FUNCTION_MARKER(0x80067A94, "1.EXE");
    uint16 model = scene_model_id(181);
    attach_rotor(actor, yaw, game_random() & 4095, model);
}

static void drift_fragment(ACTOR *actor)
{
    FUNCTION_MARKER(0x80068DD8, "1.EXE");
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR prev = *pos;
    sint16 *spin = actor->prop.spin;
    if (spin[0] <= 0)
    {
        pos->uy += spin[0];
        spin[0] += frame_ticks;
    }
    else
    {
        uint32 angle = spin[1] & 4095;
        pos->uy += 2 * frame_ticks;
        sint16 radius = actor->prop.remaining;
        sint16 dz = (sint16)((radius * game_cosine[angle]) >> 12);
        spin[1] += 20 * frame_ticks;
        pos->uz += 2 * dz;
        pos->ux += (radius * game_sine[angle]) >> 12;
        if ((uint16)resolve_ground_contact(&prev, pos))
            deactivate_actor(actor);
    }
    actor->prop.angles.x += actor->prop.rot[1] * frame_ticks;
    actor->prop.angles.y += actor->prop.rot[0] * frame_ticks;
    make_pitch_yaw_rot(actor->prop.angles.x, actor->prop.angles.y, &actor->draw.rot);
}

static void launch_fragment(const ACTOR *src, uint16 model, uint16 radius)
{
    FUNCTION_MARKER(0x80068CC8, "1.EXE");
    ACTOR *actor = create_model_actor(84);
    actor->draw.depth_bias = 11;
    actor->draw.pos = src->draw.pos;
    actor->draw.model = model;
    actor->flags |= 34;
    make_yaw_rot(src->draw.pos.uy, &actor->draw.rot);
    actor->update = drift_fragment;
    actor->prop.angles = src->prop.angles;
    actor->prop.vel = src->prop.vel;
    actor->prop.rot[0] = (uint16)((game_random() & 127) - 63);
    actor->prop.rot[1] = (uint16)((game_random() & 15) - 7);
    actor->prop.remaining = radius;
    actor->prop.spin[0] = (sint16)(0 - ((game_random() & 31) + 20));
    actor->prop.spin[1] = (sint16)game_random();
}

void scatter_fragments(ACTOR *actor)
{
    FUNCTION_MARKER(0x80068C74, "1.EXE");
    for (int i = 0; i < 10; ++i)
    {
        launch_fragment(actor, scene_model_id(174), 10);
    }
}

void drift_fragments(ACTOR *actor)
{
    FUNCTION_MARKER(0x80068BF0, "1.EXE");
    for (int i = 0; i < 10; ++i)
    {
        launch_fragment(actor, scene_model_id(180), 5);
    }
}
