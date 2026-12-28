#ifndef SPRITE_EFFECTS_H
#define SPRITE_EFFECTS_H

#include "scene_actors.h"
#include "impact_sound.h"

extern uint32 pedestrian_effects;
void start_spr_ring(const ACTOR *src);
void start_spr_burst(const ACTOR *src, uint16 model);
void emit_vehicle_sprs(const ACTOR *src);
uint32 use_close_player_offset(const ACTOR *src);

void start_trail_emitter(ACTOR *owner, uint32 alternate);
void start_fragment_cloud(const WORLD_VECTOR *pos);
uint32 emit_col_fragments(const ACTOR *object);
uint32 emit_falling_fragments(const WORLD_VECTOR *pos, uint16 material, uint32 scale, uint32 count);

uint32 update_projectile_trail(ACTOR *actor, uint16 model, uint32 spacing, sint16 limit, sint16 delay);

uint32 is_wheel_track(const ACTOR *actor);
void update_wheel_tracks(ACTOR *actor, const uint8 *materials, uint32 force_mask, uint32 excluded_mask, uint32 count);

void emit_shrinking_sparks(const ACTOR *src);
void start_fireball(const ACTOR *src);
void start_small_fireball(const ACTOR *src);
void start_repeated_explosions(const ACTOR *src);
void start_blast_wave(const ACTOR *src);

void emit_trailing_sparks(const ACTOR *src, const WORLD_VECTOR *dir, sint16 lifetime, uint32 force, sint32 count);
void emit_directed_spark(const ACTOR *src, const WORLD_VECTOR *dir);
uint32 emit_ground_debris(const WORLD_VECTOR *pos, uint16 model, uint32 force, uint32 count, IMPACT_SOUND *sound);
uint32 emit_bouncing_debris(const WORLD_VECTOR *pos, const WORLD_VECTOR *dir, uint16 directed, uint16 model, sint16 lifetime, uint32 force, sint16 count);

void spr_start_placement_fire(WORLD_VECTOR *pos, uint32 placement);
void spr_start_ground_fire(const ACTOR *src, IMPACT_SOUND *sound);
ACTOR *spr_start_actor_fire(ACTOR *src);

uint32 spr_start_fountain(ACTOR *src);
void spr_emit_strike(const WORLD_VECTOR *pos);
void spr_start_rising_marker(const ACTOR *src);
void spr_attach_flame(ACTOR *owner);

#endif
