#ifndef AD_SOUND_BANK_H
#define AD_SOUND_BANK_H

#include "xport.h"

struct GameGeometryCallContext;

typedef struct
{
    uint32 music, saved_music, speech, reverb_depth;
    sint16 effects, music_active;
} SOUND_MIX;

extern SOUND_MIX sound_mix;

void sound_bank_load(struct GameGeometryCallContext *context);
uint32 sound_sample_address(sint16 sample);
void sound_set_effects_volume(sint16 volume);
uint32 sound_set_cd_volume(uint32 volume);

#endif
