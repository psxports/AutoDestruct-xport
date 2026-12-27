#ifndef GAME_TRIG_H
#define GAME_TRIG_H

#include "xport.h"

extern const sint16 game_sine[5120];
extern const sint16 *const game_cosine;

uint32 approach_angle(uint32 cur, uint32 target, uint32 step);
uint32 vector_bearing(uint32 x, uint32 z);

uint32 vector_len(uint32 component0, uint32 component1);
uint32 scaled_vector_len(uint32 component0, uint32 component1);

#endif
