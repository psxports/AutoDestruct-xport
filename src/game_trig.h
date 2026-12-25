#ifndef AD_GAME_TRIG_H
#define AD_GAME_TRIG_H

#include "xport.h"

extern const sint16 game_sine[5120];
extern const sint16 *const game_cosine;

uint32 approach_angle(uint32 current, uint32 target, uint32 step);
uint32 vector_bearing(uint32 x, uint32 z);

uint32 vector_length(uint32 first, uint32 second);
uint32 scaled_vector_length(uint32 first, uint32 second);

#endif
