#ifndef IMPACT_SOUND_H
#define IMPACT_SOUND_H
#include "psx.h"

typedef struct IMPACT_SOUND
{
    uint32 sample;
    uint32 pitch;
} IMPACT_SOUND;

void impact_sound_from_allocation(IMPACT_SOUND *sound);
#endif
