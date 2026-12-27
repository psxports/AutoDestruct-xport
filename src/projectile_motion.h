#ifndef PROJECTILE_MOTION_H
#define PROJECTILE_MOTION_H

#include "scene_actors.h"

uint32 advance_grenade(ACTOR *object, uint32 limit, uint32 acceleration);
uint32 bounce_grenade(const SHORT_VECTOR *n, WORLD_VECTOR *vel);
uint32 roll_grenade(ACTOR *object, SHORT_VECTOR *n, uint16 *tag);

#endif
