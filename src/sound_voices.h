#ifndef SOUND_VOICES_H
#define SOUND_VOICES_H

#include "scene_actors.h"

typedef struct
{
    sint16 engine, road, nitro, skid, skid_sample, enabled;
} VEHICLE_AUDIO;

extern VEHICLE_AUDIO vehicle_audio;

void sound_release_emitters(void);
void sound_reset_voices(void);
void sound_reverb_set(uint32 idx, uint8 enabled);
uint32 sound_reverb_enabled(uint32 idx);
void sound_stop_voice(sint16 idx);
uint32 sound_play(sint16 sample, uint16 pitch, uint8 volume, const WORLD_VECTOR *pos);
sint32 sound_set_pitch(sint16 idx, uint16 pitch);
sint32 sound_set_volume(sint16 idx, sint16 volume);
void sound_start_vehicle(void);
sint32 sound_start_loop(ACTOR *actor, sint8 *status, sint16 pitch, sint16 sample);
void sound_update_loops(void);
uint32 sound_stop_loop(sint8 *status);
void sound_stop_all(void);
void sound_pause_loops(void);
void sound_clear_loops(void);

void sound_reset_channels(void);
#endif
