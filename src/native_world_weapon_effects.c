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
#include <string.h>

static void expire_beam_segment(ACTOR *segment)
{
    FUNCTION_MARKER(0x8003F2C4u, "1.EXE");
    if (segment->effect.lifetime <= 0)
        deactivate_actor(segment);
    else
        segment->effect.lifetime -= (uint16)frame_ticks;
}

static void create_beam_segment(const uint32 *position, const GAME_ROTATION *rotation)
{
    FUNCTION_MARKER(0x8003F0F8u, "1.EXE");
    ACTOR *segment = create_model_actor(56);
    segment->draw.depth_bias = 8;
    segment->flags |= 2;
    segment->draw.model = scene_model_id(50);
    memcpy(segment->draw.position, position, sizeof(segment->draw.position));
    segment->draw.rotation = *rotation;
    segment->effect.lifetime = 1;
    segment->update = expire_beam_segment;
}

static void update_laser_beam(ACTOR *beam)
{
    FUNCTION_MARKER(0x8003F310u, "1.EXE");
    ACTOR *owner = beam->owner;
    uint32 step = frame_ticks;
    sint32 start = beam->effect.beam.offset.z;
    if (use_close_player_offset(owner))
        start >>= 1;
    uint32 offset[3] = {(uint32)beam->effect.beam.offset.x, (uint32)beam->effect.beam.offset.y, (uint32)start};
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    GAME_ROTATION rotation = {0};
    make_scene_rotation(angles.x, angles.y, angles.z, &rotation);
    memcpy(beam->draw.rotation.coefficient, rotation.coefficient, 9 * sizeof(sint16));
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
    uint32 previous[3], point[3];
    memcpy(previous, owner->draw.position, sizeof(previous));
    transform_world_point(&rotation, owner->draw.position, offset, point);
    create_beam_segment(point, &rotation);
    offset[2] -= 620;
    for (uint32 i = 0; i < 10; ++i)
    {
        transform_world_point(&rotation, owner->draw.position, offset, point);
        uint16 hit = (uint16)clip_segment_to_map(previous, point);
        if (!hit)
            hit = (uint16)resolve_ground_contact(previous, point);
        offset[2] -= 620;
        if (hit)
        {
            sprite_emit_strike(point);
            break;
        }
        memcpy(previous, point, sizeof(previous));
        create_beam_segment(point, &rotation);
    }
    memcpy(previous, beam->draw.position, sizeof(previous));
    if (beam->effect.beam.distance < (sint32)offset[2])
        beam->effect.beam.distance = (sint16)-start;
    offset[2] = (uint32)beam->effect.beam.distance;
    transform_world_point(&rotation, owner->draw.position, offset, beam->draw.position);
    queue_actor_contact(beam, 136, 6, 1, previous);
    beam->effect.beam.distance -= step << 9;
    beam->effect.beam.remaining -= step;
}

static void launch_beam(ACTOR *owner, uint32 weapon, sint16 lateral)
{
    FUNCTION_MARKER(0x8003F1B8u, "1.EXE");
    ACTOR *beam = create_child_model(72, owner);
    beam->draw.depth_bias = 8;
    memcpy(beam->draw.position, owner->draw.position, sizeof(beam->draw.position));
    beam->weapon_type = 22;
    beam->effect.beam.remaining = 16;
    beam->effect.beam.distance = -700;
    beam->effect.beam.voice = (sint16)sound_play(21, 1024, 128, NULL);
    beam->effect.beam.offset = (SHORT_POINT){{lateral, 0, -600, 0}};
    beam->update = update_laser_beam;
    set_projectile_shooter(beam, owner);
    beam->trigger = 0;
    beam->weapon_type = (uint16)weapon;
}

void fire_laser_beam(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003EFDCu, "1.EXE");
    launch_beam(owner, weapon, 0);
}

void fire_double_beam(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003F038u, "1.EXE");
    launch_beam(owner, weapon, 125);
    launch_beam(owner, weapon, -125);
}
