#ifndef NATIVE_IMPACT_SOUND_H
#define NATIVE_IMPACT_SOUND_H
#include "psx.h"

typedef struct IMPACT_SOUND
{
    uint32 sample;
    uint32 pitch;
} IMPACT_SOUND;

void native_impact_allocated_sound(IMPACT_SOUND *sound);
#endif
