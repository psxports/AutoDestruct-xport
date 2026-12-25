#include "game_display.h"
#include <stdlib.h>

#include "game_time.h"
#include "psx.h"

uint32 frame_ticks;
static uint32 pending_interrupts;
static uint32 vblank_received;
static uint32 vblank_event;
static uint32 counter_event;

uint32 on_frame_interrupt(void)
{
    FUNCTION_MARKER(0x80078D70, "1.EXE");
    ++pending_interrupts;
    return 0;
}

uint32 on_game_vblank(void)
{
    FUNCTION_MARKER(0x80078DB8, "1.EXE");
    vblank_received = 1;
    present_pending_game_page();
    return 0;
}

static sint32 native_bios_callback(void *context, uint32 target)
{
    switch (target)
    {
        case 0x80078D70u:
            on_frame_interrupt();
            return 1;
        case 0x80078DB8u:
            on_game_vblank();
            return 1;
        default:
#ifndef NDEBUG
            fprintf(stderr, "Unbound native BIOS callback %08X\n", target);
#endif
            abort();
    }
}

void native_bios_init_callbacks(void)
{
    frame_ticks = 0;
    pending_interrupts = 0;
    vblank_received = 0;
    vblank_event = 0;
    counter_event = 0;
    psx_bios_bind_guest_callback_service(native_bios_callback, NULL);
}

void open_vblank_event(void)
{
    FUNCTION_MARKER(0x8006F050, "1.EXE");
    xport_bios_enter_critical();
    vblank_event = (uint32)OpenEventPSX(0xF2000003, 2, 0x1000, 0x80078DB8);
    EnableEventPSX(vblank_event);
    SetRCnt(0xF2000003, 1, 0x1000);
    StartRCnt(0xF2000003);
    vblank_received = 0;
    xport_bios_exit_critical();
}

void open_frame_counter(uint32 target)
{
    FUNCTION_MARKER(0x8006F0CC, "1.EXE");
    xport_bios_enter_critical();
    counter_event = (uint32)OpenEventPSX(0xF2000002, 2, 0x1000, 0x80078D70);
    EnableEventPSX(counter_event);
    SetRCnt(0xF2000002, (uint16)target, 0x1000);
    StartRCnt(0xF2000002);
    pending_interrupts = 0;
    xport_bios_exit_critical();
}

void start_frame_events(void)
{
    FUNCTION_MARKER(0x8006F150, "1.EXE");
    open_vblank_event();
    open_frame_counter(0x4394);
}

void start_game_timing(void)
{
    FUNCTION_MARKER(0x8003C374, "1.EXE");
    start_frame_events();
}

void close_frame_events(void)
{
    FUNCTION_MARKER(0x8006F178, "1.EXE");
    xport_bios_enter_critical();
    DisableEventPSX(vblank_event);
    CloseEventPSX(vblank_event);
    DisableEventPSX(counter_event);
    CloseEventPSX(counter_event);
    xport_bios_exit_critical();
}

uint32 begin_vblank_wait(uint32 nonblocking)
{
    FUNCTION_MARKER(0x8006F1D0, "1.EXE");
    psx_native_poll_events();
    xport_bios_enter_critical();
    vblank_received = 0;
    xport_bios_exit_critical();
    if (!nonblocking)
    {
        while (!vblank_received)
        {
            if (VSync(0) < 0)
                abort();
        }
    }
    return 0;
}

uint32 poll_vblank(void)
{
    FUNCTION_MARKER(0x8006F22C, "1.EXE");
    psx_native_poll_events();
    return vblank_received;
}

uint32 consume_frame_interrupts(void)
{
    FUNCTION_MARKER(0x8006F23C, "1.EXE");
    xport_bios_enter_critical();
    uint32 elapsed = pending_interrupts;
    pending_interrupts = 0;
    xport_bios_exit_critical();
    return elapsed;
}

void prime_frame_counter(void)
{
    FUNCTION_MARKER(0x8006F27C, "1.EXE");
    xport_bios_enter_critical();
    pending_interrupts = 8;
    xport_bios_exit_critical();
}

uint32 update_frame_ticks(void)
{
    FUNCTION_MARKER(0x800697BC, "1.EXE");
    sint32 elapsed = (sint32)consume_frame_interrupts() / 4;
    if (elapsed < 1)
        elapsed = 1;
    if (elapsed > 5)
        elapsed = 5;
    frame_ticks = (uint32)elapsed;
    return frame_ticks << 16;
}
