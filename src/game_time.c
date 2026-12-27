#include "time_trial.h"
#include "game_time.h"
#include "psx.h"

GAME_CLOCKS game_clocks;
uint32 simulation_rate = 50;

uint64 game_duration(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds)
{
    FUNCTION_MARKER(0x8006984C, "1.EXE");
    return (uint64)(sint32)(hours * 360000 + minutes * 6000 + seconds * 100 + centiseconds) << 16;
}

uint32 rec_centiseconds(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds)
{
    FUNCTION_MARKER(0x80032AD8, "1.EXE");
    return (uint8)hours * 360000 + (uint8)minutes * 6000 + (uint8)seconds * 100 + (uint8)centiseconds;
}

CLOCK_READING split_game_time(uint64 time)
{
    FUNCTION_MARKER(0x800698C8, "1.EXE");
    sint32 remaining = (sint32)(time >> 16);
    CLOCK_READING reading;
    reading.part[CLOCK_HOURS] = remaining / 360000;
    remaining %= 360000;
    reading.part[CLOCK_MINUTES] = remaining / 6000;
    remaining %= 6000;
    reading.part[CLOCK_SECONDS] = remaining / 100;
    reading.part[CLOCK_CENTISECONDS] = remaining % 100;
    return reading;
}

uint64 advance_game_time(uint64 time)
{
    FUNCTION_MARKER(0x80069974, "1.EXE");
    return time + (frame_ticks << 8) * 426;
}

uint32 reset_game_clocks(void)
{
    FUNCTION_MARKER(0x800445E0, "1.EXE");
    game_clocks.race = 0;
    game_clocks.elapsed = 0;
    game_clocks.disp = (CLOCK_READING){0};
    return 0;
}

uint64 update_game_clocks(void)
{
    FUNCTION_MARKER(0x80044618, "1.EXE");
    if (!countdown_enabled && time_trial.countdown == 1 && time_trial.active == 1)
        return 0x100000001ull;

    // the display uses the time before this frame's increment
    game_clocks.disp = split_game_time(game_clocks.elapsed);
    game_clocks.disp.part[CLOCK_HOURS] &= 255;
    game_clocks.disp.part[CLOCK_MINUTES] &= 255;
    game_clocks.elapsed = advance_game_time(game_clocks.elapsed);
    game_clocks.race = advance_game_time(game_clocks.race);
    return game_clocks.race;
}
