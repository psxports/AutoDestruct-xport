#include "game_time.h"
#include "hd.h"
#include "psx.h"
#include "psx_gpu.h"

uint32 frame_ticks;

typedef struct
{
    uint64 cursor;
    uint32 pending;
    sint32 initialized, mode;
} FRAME_CLOCK;

static FRAME_CLOCK clock_state;

void reset_frame_clock(void)
{
    clock_state = (FRAME_CLOCK){0};
    hd_reset_history();
}

void start_game_timing(void)
{
    reset_frame_clock();
}

void close_frame_events(void)
{
    reset_frame_clock();
}

void prime_frame_counter(void)
{
    reset_frame_clock();
}

// the USA game advances 426/256 centiseconds per single tick
static uint32 plan_frame_steps(FRAME_CLOCK *state, uint64 field, sint32 mode)
{
    if (!state->initialized || field < state->cursor || field - state->cursor > 12)
    {
        *state = (FRAME_CLOCK){.cursor = field, .initialized = 1, .mode = mode};
        return 1;
    }
    uint64 due = field - state->cursor;
    if (state->mode != mode && due)
    {
        state->cursor = field;
        state->mode = mode;
        return 1;
    }
    state->pending = due > 4 ? 4 : (uint32)due;
    return 0;
}

float frame_phase(void)
{
    uint64 field;
    float phase = xport_frame_fract(&field);
    return field == clock_state.cursor ? phase : 1.0f;
}

uint32 frame_should_present(void)
{
    return clock_state.pending == 0;
}

uint32 update_frame_ticks(void)
{
    FUNCTION_MARKER(0x800697BC, "1.EXE");
    while (!clock_state.pending)
    {
        gpu_frame_begin();
        psx_native_poll_events();
        gpu_frame_end();
        if (plan_frame_steps(&clock_state, xport_frame(), xport_hd))
        {
            hd_reset_history();
            break;
        }
        if (!clock_state.pending)
            hd_repeat();
    }
    if (clock_state.pending)
    {
        ++clock_state.cursor;
        --clock_state.pending;
    }
    frame_ticks = 1;
    return frame_ticks << 16;
}
