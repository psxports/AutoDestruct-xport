#ifndef AD_PROJECTILE_MOTION_H
#define AD_PROJECTILE_MOTION_H

#include "scene_actors.h"

uint32 advance_grenade(ACTOR *object, uint32 limit, uint32 acceleration);
uint32 bounce_grenade(const sint16 *normal, uint32 *velocity);
uint32 roll_grenade(ACTOR *object, sint16 *normal, uint16 *tag);

#endif
