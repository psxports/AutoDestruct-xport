#ifndef AD_GAME_TIME_H
#define AD_GAME_TIME_H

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
    CLOCK_READING display;
    CLOCK_READING race_display;
} GAME_CLOCKS;

extern GAME_CLOCKS game_clocks;
extern uint32 frame_ticks;

uint32 reset_game_clocks(void);
uint64 update_game_clocks(void);
uint64 game_duration(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds);
CLOCK_READING split_game_time(uint64 time);
uint64 advance_game_time(uint64 time);
uint32 record_centiseconds(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds);

uint32 on_frame_interrupt(void);
uint32 on_game_vblank(void);
void native_bios_init_callbacks(void);
void open_vblank_event(void);
void open_frame_counter(uint32 target);
void start_frame_events(void);
void start_game_timing(void);
void close_frame_events(void);
uint32 begin_vblank_wait(uint32 nonblocking);
uint32 poll_vblank(void);
uint32 consume_frame_interrupts(void);
void prime_frame_counter(void);
uint32 update_frame_ticks(void);

#endif
