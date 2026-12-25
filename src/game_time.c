#include "game_time.h"
#include "psx.h"

GAME_CLOCKS game_clocks;

uint64 game_duration(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds)
{
    FUNCTION_MARKER(0x8006984C, "1.EXE");
    uint32 total = hours * 360000u + minutes * 6000u + seconds * 100u + centiseconds;
    return (uint64)(sint64)(sint32)total << 16;
}

uint32 record_centiseconds(uint32 hours, uint32 minutes, uint32 seconds, uint32 centiseconds)
{
    FUNCTION_MARKER(0x80032AD8, "1.EXE");
    return (uint8)hours * 360000u + (uint8)minutes * 6000u + (uint8)seconds * 100u + (uint8)centiseconds;
}

CLOCK_READING split_game_time(uint64 time)
{
    FUNCTION_MARKER(0x800698C8, "1.EXE");
    sint32 remaining = (sint32)(uint32)(time >> 16);
    CLOCK_READING reading;
    reading.part[CLOCK_HOURS] = (uint32)(remaining / 360000);
    remaining %= 360000;
    reading.part[CLOCK_MINUTES] = (uint32)(remaining / 6000);
    remaining %= 6000;
    reading.part[CLOCK_SECONDS] = (uint32)(remaining / 100);
    reading.part[CLOCK_CENTISECONDS] = (uint32)(remaining % 100);
    return reading;
}

uint64 advance_game_time(uint64 time)
{
    FUNCTION_MARKER(0x80069974, "1.EXE");
    return time + (frame_ticks << 8) * 426u;
}

uint32 reset_game_clocks(void)
{
    FUNCTION_MARKER(0x800445E0, "1.EXE");
    game_clocks.race = 0;
    game_clocks.elapsed = 0;
    game_clocks.display = (CLOCK_READING){0};
    return 0;
}

uint64 update_game_clocks(void)
{
    FUNCTION_MARKER(0x80044618, "1.EXE");
    if (!r_u32(0x800A7BF4u) && r_u32(0x800A9864u) == 1 && r_u32(0x800A9760u) == 1)
        return 0x100000001ull;

    // the display uses the time before this frame's increment
    game_clocks.display = split_game_time(game_clocks.elapsed);
    game_clocks.display.part[CLOCK_HOURS] &= 255;
    game_clocks.display.part[CLOCK_MINUTES] &= 255;
    game_clocks.elapsed = advance_game_time(game_clocks.elapsed);
    game_clocks.race = advance_game_time(game_clocks.race);
    return game_clocks.race;
}
