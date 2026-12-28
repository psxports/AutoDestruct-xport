#ifndef DRIVE_LOOP_H
#define DRIVE_LOOP_H

#include "xport.h"

typedef struct
{
    uint32 exit_code, resume, advance, game_over, outcome;
    uint32 stopped, retry_fade, exit_fade, history_delay;
    uint32 result_delay, radio_delay, result;
    uint32 frozen;
} DRIVE_LOOP;

extern DRIVE_LOOP drive_loop;

void clear_video_memory(uint32 mode);
void reset_drive_state(void);
void run_drive(void);

void settle_scene(uint32 count);
#endif
