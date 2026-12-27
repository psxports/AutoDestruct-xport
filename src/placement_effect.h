#ifndef PLACEMENT_EFFECT_H
#define PLACEMENT_EFFECT_H

#include "xport.h"

void reset_placement_hits(void);
void queue_placement_hit(uint32 x, uint32 y, uint32 z);
uint32 process_placement_hit(void);

#endif
