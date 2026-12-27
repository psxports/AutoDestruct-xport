#include "game_random.h"
#include "psx.h"

static uint32 random_state;

void seed_game_random(uint32 seed)
{
    FUNCTION_MARKER(0x80069A04, "1.EXE");
    random_state = seed;
}

uint32 game_random(void)
{
    FUNCTION_MARKER(0x80069A50, "1.EXE");
    random_state = random_state * 5 + 1;
    return random_state;
}
