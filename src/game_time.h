#ifndef GAME_TIME_H
#define GAME_TIME_H

#include "xport.h"

enum
{
    CLOCK_HOURS,
    CLOCK_MINUTES,
    CLOCK_SECONDS,
    CLOCK_CENTISECONDS,
    CLOCK_PARTS
};

typedef struct
{
    uint32 part[CLOCK_PARTS];
} CLOCK_READING;

typedef struct
{
    uint64 elapsed;
    uint64 race;
    uint64 idle_deadline;
    uint64 warning_deadline;
    uint64 flash_deadline;
    uint32 idle;
    CLOCK_READING disp;
    CLOCK_READING race_disp;
} GAME_CLOCKS;

extern GAME_CLOCKS game_clocks;
extern uint32 frame_ticks, simulation_rate;

uint32 reset_game_clocks(void);
uint64 update_game_clocks(void);
uint64 game_duration(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds);
CLOCK_READING split_game_time(uint64 time);
uint64 advance_game_time(uint64 time);
uint32 rec_centiseconds(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds);

void start_game_timing(void);
void close_frame_events(void);
void reset_frame_clock(void);
float frame_phase(void);
uint32 frame_should_present(void);
void prime_frame_counter(void);
uint32 update_frame_ticks(void);

#endif
