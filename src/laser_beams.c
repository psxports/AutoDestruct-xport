#include <string.h>

#include "psx.h"
#include "weapons.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "map_objects.h"
#include "sprite_effects.h"
#include "scene_models.h"
#include "segment_collision.h"
#include "game_time.h"

static void expire_beam_seg(ACTOR *seg)
{
    FUNCTION_MARKER(0x8003F2C4, "1.EXE");
    if (seg->effect.lifetime <= 0)
        deactivate_actor(seg);
    else
        seg->effect.lifetime -= (uint16)frame_ticks;
}

static void create_beam_seg(const WORLD_VECTOR *pos, const GAME_ROTATION *rot)
{
    FUNCTION_MARKER(0x8003F0F8, "1.EXE");
    ACTOR *seg = create_model_actor(56);
    seg->draw.depth_bias = 8;
    seg->flags |= 2;
    seg->draw.model = scene_model_id(50);
    seg->draw.pos = *pos;
    seg->draw.rot = *rot;
    seg->effect.lifetime = 1;
    seg->update = expire_beam_seg;
}

static void update_laser_beam(ACTOR *beam)
{
    FUNCTION_MARKER(0x8003F310, "1.EXE");
    ACTOR *owner = beam->owner;
    uint32 step = frame_ticks;
    sint32 start = beam->effect.beam.offset.z;
    if (use_close_player_offset(owner))
        start >>= 1;
    WORLD_VECTOR offset = {(uint32)beam->effect.beam.offset.x, (uint32)beam->effect.beam.offset.y, (uint32)start};
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    GAME_ROTATION rot = {0};
    make_scene_rot(angles.x, angles.y, angles.z, &rot);
    memcpy(beam->draw.rot.coefficient, rot.coefficient, 9 * sizeof(sint16));
    if (beam->trigger)
    {
        detonate_projectile(beam, beam->trigger);
        return;
    }
    if (beam->effect.beam.remaining < 0)
    {
        deactivate_actor(beam);
        return;
    }
    WORLD_VECTOR prev, point;
    prev = owner->draw.pos;
    transform_world_point(&rot, &owner->draw.pos, &offset, &point);
    create_beam_seg(&point, &rot);
    offset.uz -= 620;
    for (uint32 i = 0; i < 10; ++i)
    {
        transform_world_point(&rot, &owner->draw.pos, &offset, &point);
        uint16 hit = (uint16)clip_seg_to_map(&prev, &point);
        if (!hit)
            hit = (uint16)resolve_ground_contact(&prev, &point);
        offset.uz -= 620;
        if (hit)
        {
            spr_emit_strike(&point);
            break;
        }
        prev = point;
        create_beam_seg(&point, &rot);
    }
    prev = beam->draw.pos;
    if (beam->effect.beam.distance < offset.z)
        beam->effect.beam.distance = (sint16)-start;
    offset.uz = beam->effect.beam.distance;
    transform_world_point(&rot, &owner->draw.pos, &offset, &beam->draw.pos);
    queue_actor_contact(beam, 136, 6, 1, &prev);
    beam->effect.beam.distance -= step << 9;
    beam->effect.beam.remaining -= step;
}

static void launch_beam(ACTOR *owner, uint32 weapon, sint16 lateral)
{
    FUNCTION_MARKER(0x8003F1B8, "1.EXE");
    ACTOR *beam = create_child_model(72, owner);
    beam->draw.depth_bias = 8;
    beam->draw.pos = owner->draw.pos;
    beam->weapon_type = 22;
    beam->effect.beam.remaining = 16;
    beam->effect.beam.distance = -700;
    beam->effect.beam.voice = (sint16)sound_play(21, 1024, 128, NULL);
    beam->effect.beam.offset = (SHORT_POINT){
        {lateral, 0, -600, 0}
    };
    beam->update = update_laser_beam;
    set_projectile_shooter(beam, owner);
    beam->trigger = 0;
    beam->weapon_type = (uint16)weapon;
}

void fire_laser_beam(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003EFDC, "1.EXE");
    launch_beam(owner, weapon, 0);
}

void fire_double_beam(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003F038, "1.EXE");
    launch_beam(owner, weapon, 125);
    launch_beam(owner, weapon, -125);
}
