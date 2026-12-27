#ifndef GROUND_EFFECTS_H
#define GROUND_EFFECTS_H

#include "scene_actors.h"

void deploy_mine(ACTOR *owner, uint32 weapon);
void deploy_quiet_mine(ACTOR *owner, uint32 weapon);
void deploy_slick(ACTOR *owner, uint32 weapon);
void start_slick_trail(ACTOR *owner, uint32 weapon);
void place_pedestrian_mark(ACTOR *owner);
uint32 detonate_projectile(ACTOR *object, uint32 type);

#endif
