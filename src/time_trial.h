#ifndef TIME_TRIAL_H
#define TIME_TRIAL_H

#include "game_time.h"

typedef struct
{
    uint8 part[CLOCK_PARTS][30];
} TRIAL_TIMES;

typedef struct
{
    uint32 active, city, course;
    TRIAL_TIMES best, last;
    uint32 new_rec, reserved, countdown, show_go;
    uint8 reserved_flags[6], unlock_first, reserved_menu[5], unlock_second, reserved_tail[19];
} TRIAL_PROGRESS;

extern TRIAL_PROGRESS time_trial;
extern uint32 countdown_enabled;
extern uint16 sel_map;

void reset_trial_times(void);
void import_trial_recs(void);
void export_trial_recs(void);
void capture_trial_time(void);
void compare_trial_time(void);
void reset_countdown_icon(void);
void draw_trial_result(void);
void draw_timers(void);

#endif
