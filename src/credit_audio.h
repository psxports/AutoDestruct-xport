#ifndef CREDIT_AUDIO_H
#define CREDIT_AUDIO_H
#include "xport.h"

void credit_audio_start(void);
void credit_audio_volume(sint16 volume);
void credit_audio_tick(void);
void credit_audio_stop(void);
#endif
