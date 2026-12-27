#ifndef SOUND_BANK_H
#define SOUND_BANK_H

#include "xport.h"

typedef struct
{
    uint32 music, saved_music, speech, reverb_depth;
    sint16 effects, music_active;
    uint16 prev_reverb, requested_reverb;
} SOUND_MIX;

extern SOUND_MIX sound_mix;

void sound_set_cd_reverb(int enabled);
void sound_enable_reverb(void);
void sound_disable_reverb(void);
void sound_reset_reverb(void);
void sound_request_reverb(uint32 enabled);
uint32 sound_update_reverb(void);
void sound_stop_scene(void);
void sound_bank_load(void);
uint32 sound_sample_address(sint16 sample);
void sound_set_effects_volume(sint16 volume);
uint32 sound_set_cd_volume(uint32 volume);

#endif
