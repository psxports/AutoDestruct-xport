#ifndef AD_ACTOR_ANIMATION_H
#define AD_ACTOR_ANIMATION_H

#include "scene_actors.h"

uint32 animation_duration(uint32 state);
uint32 animation_speed(uint32 state);
uint32 animation_height(uint32 state, uint32 time);
uint32 animation_pose(ACTOR *actor, uint32 angle);

void animation_set_limbs(ACTOR *actor, uint32 variant, uint8 depth);
void animation_set_parts(ACTOR *actor, uint32 variant, uint8 depth);
#endif
