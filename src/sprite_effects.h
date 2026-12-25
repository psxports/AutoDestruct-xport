#ifndef AD_SPRITE_EFFECTS_H
#define AD_SPRITE_EFFECTS_H

#include "scene_actors.h"
#include "native_impact_sound.h"

extern uint32 pedestrian_effects;
void start_sprite_ring(const ACTOR *source);
void start_sprite_burst(const ACTOR *source, uint16 model);
void emit_vehicle_sprites(const ACTOR *source);
uint32 use_close_player_offset(const ACTOR *source);

void start_trail_emitter(ACTOR *owner, uint32 alternate);
void emit_surface_sprites(const uint32 *position, const uint32 *midpoint, uint32 tag);
void start_fragment_cloud(const uint32 *position);
uint32 emit_collision_fragments(const ACTOR *object);
uint32 emit_falling_fragments(const uint32 *position, uint16 material, uint32 scale, uint32 count);

uint32 update_projectile_trail(ACTOR *actor, uint16 model, uint32 spacing, sint16 limit, sint16 delay);

void update_wheel_tracks(ACTOR *actor, const uint8 *materials, uint32 force_mask, uint32 excluded_mask, uint32 count);

void emit_shrinking_sparks(const ACTOR *source);
void start_fireball(const ACTOR *source);
void start_small_fireball(const ACTOR *source);
void start_repeated_explosions(const ACTOR *source);
void start_blast_wave(const ACTOR *source);

void emit_trailing_sparks(const ACTOR *source, const uint32 *direction, sint16 lifetime, uint32 force, sint32 count);
void emit_directed_spark(const ACTOR *source, const uint32 *direction);
uint32 emit_ground_debris(const uint32 *position, uint16 model, uint32 force, uint32 count, IMPACT_SOUND *sound);
uint32 emit_bouncing_debris(const uint32 *position, const uint32 *direction, uint16 directed, uint16 model, sint16 lifetime, uint32 force, sint16 count);

void sprite_start_placement_fire(uint32 *pos, uint32 placement);
void sprite_start_ground_fire(const ACTOR *source, IMPACT_SOUND *sound);
ACTOR *sprite_start_actor_fire(ACTOR *source);

uint32 sprite_start_fountain(ACTOR *source);
void sprite_emit_strike(const uint32 *pos);
void sprite_start_rising_marker(const ACTOR *source);
void sprite_attach_flame(ACTOR *owner);

#endif
