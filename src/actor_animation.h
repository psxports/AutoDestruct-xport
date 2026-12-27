#ifndef ACTOR_ANIMATION_H
#define ACTOR_ANIMATION_H

#include "scene_actors.h"

uint32 anim_duration(uint32 state);
uint32 anim_speed(uint32 state);
uint32 anim_height(uint32 state, uint32 time);
uint32 anim_pose(ACTOR *actor, uint32 angle);

void anim_set_limbs(ACTOR *actor, uint32 variant, uint8 depth);
void anim_set_parts(ACTOR *actor, uint32 variant, uint8 depth);
#endif
