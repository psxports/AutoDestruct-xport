#ifndef ACTOR_CONTACTS_H
#define ACTOR_CONTACTS_H

#include "scene_actors.h"

typedef struct
{
    ACTOR *actor;
    WORLD_VECTOR prev;
    uint8 category, active;
    uint16 size;
} CONTACT;

extern uint32 impact_scale;
void reflect_motion(uint32 x, uint32 z, uint32 *vx, uint32 *vz);
void clear_actor_contacts(void);
void reset_contact_cursor(void);
uint32 queue_actor_contact(ACTOR *actor, uint32 size, uint32 category, uint32 active, const WORLD_VECTOR *prev);
uint32 queue_blast(uint32 radius, const WORLD_VECTOR *pos);
uint32 process_col_pair(void);
void resolve_actor_contacts(void);

uint32 collide_vehicles(const CONTACT *left, const CONTACT *right);
uint32 collide_pedestrian(const CONTACT *left, const CONTACT *right);
uint32 projectile_hit_pedestrian(const CONTACT *left, const CONTACT *right);
uint32 projectile_hit_model(const CONTACT *left, const CONTACT *right);
uint32 collide_map_model(const CONTACT *left, const CONTACT *right);
uint32 collide_pickup(const CONTACT *left, const CONTACT *right);
uint32 collide_proximity(const CONTACT *left, const CONTACT *right);
void hit_traffic_vehicle(ACTOR *actor, uint32 mask, const WORLD_VECTOR *vel, const WORLD_VECTOR *extent, int corner);
void apply_edge_impulse(WHEEL_CONTACT *wheels, uint32 mask, const WORLD_VECTOR *extent);
void apply_corner_impulse(WHEEL_CONTACT *wheels, uint32 mask, const WORLD_VECTOR *extent);

typedef struct
{
    sint16 maximum, health, armor;
} DAMAGE_DISPLAY;

extern DAMAGE_DISPLAY damage_disp[3];
extern uint32 traffic_kills, traffic_warning, player_invulnerable;
uint32 reset_damage_disp(void);
void damage_vehicle(ACTOR *shot, ACTOR *actor, uint16 category);
#endif
