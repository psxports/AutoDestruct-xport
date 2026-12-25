#ifndef AD_ACTOR_CONTACTS_H
#define AD_ACTOR_CONTACTS_H

#include "scene_actors.h"

typedef struct
{
    ACTOR *actor;
    uint32 previous[3];
    uint8 category, active;
    uint16 size;
} CONTACT;

extern uint32 impact_scale;
void reflect_motion(uint32 x, uint32 z, uint32 *vx, uint32 *vz);
void clear_actor_contacts(void);
void reset_contact_cursor(void);
uint32 queue_actor_contact(ACTOR *actor, uint32 size, uint32 category, uint32 active, const uint32 *previous);
uint32 queue_blast(uint32 radius, const uint32 *position);
uint32 process_collision_pair(void);
void resolve_actor_contacts(void);

uint32 collide_vehicles(const CONTACT *left, const CONTACT *right);
uint32 collide_pedestrian(const CONTACT *left, const CONTACT *right);
uint32 projectile_hit_pedestrian(const CONTACT *left, const CONTACT *right);
uint32 projectile_hit_model(const CONTACT *left, const CONTACT *right);
uint32 collide_map_model(const CONTACT *left, const CONTACT *right);
uint32 collide_pickup(const CONTACT *left, const CONTACT *right);
uint32 collide_proximity(const CONTACT *left, const CONTACT *right);
#endif
