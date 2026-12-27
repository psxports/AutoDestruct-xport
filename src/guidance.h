#ifndef GUIDANCE_H
#define GUIDANCE_H

#include "scene_actors.h"

void start_altitude_change(ACTOR *object, uint32 height);
void adjust_altitude(ACTOR *object, uint32 ground, uint32 offset, uint32 enabled);
void set_free_flight(ACTOR *object);
void set_target_flight(ACTOR *object);
void fly_unguided(ACTOR *object, uint32 maximum, uint32 force);
void guide_projectile(ACTOR *object, const WORLD_VECTOR *target_pos, uint32 speed_limit, uint32 thrust);

ACTOR *launch_missile(ACTOR *owner, SHORT_POINT offset, uint32 speed, uint32 lateral, uint32 vertical, uint32 impulse, uint32 torque, uint32 duration);
ACTOR *camera_weapon_target(ACTOR *fallback, uint16 *category);

#endif
