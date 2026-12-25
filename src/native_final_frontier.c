#include "mission.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "game_time.h"
#include "native_call_dispatch.h"

uint32 sub_80032620(void)
{
    FUNCTION_MARKER(0x80032620u, "1.EXE");
    if (!r_u32(0x800A6C4Cu))
    {
        uint32 value = r_u32(0x800A6C48u) + 10u * frame_ticks;
        w_u32(0x800A6C48u, value);
        if ((sint32)value >= 128)
        {
            w_u32(0x800A6C4Cu, 1u);
            w_u32(0x800A6C48u, 128u);
        }
    }
    uint32 direction = r_u32(0x800A6C4Cu);
    if (direction != 1u)
        return 1u;
    uint32 value = r_u32(0x800A6C48u) - 10u * frame_ticks;
    w_u32(0x800A6C48u, value);
    uint32 result = (sint32)value < 2;
    if (result)
    {
        w_u32(0x800A6C4Cu, 0u);
        w_u32(0x800A6C48u, direction);
    }
    return result;
}

uint32 sub_800326BC(void)
{
    FUNCTION_MARKER(0x800326BCu, "1.EXE");
    if (r_u32(0x800A985Cu) == 1u)
        sub_80032620();
    else
        w_u32(0x800A6C48u, 0x808080u);
    if (r_u32(0x800A9760u) != 1u)
        return 1u;
    uint32 index = 6u * r_u32(0x800A9764u) + r_u32(0x800A9768u);
    sub_80032E6C(0x800A5BE8u, r_u32(0x800A6C48u), r_u8(0x800A978Au + index), r_u8(0x800A97A8u + index), r_u8(0x800A97C6u + index), 0u, (uint32)-100);
    return sub_80032E6C(0x800A5BE8u, 0x808000u, game_clocks.race_display.part[CLOCK_MINUTES], game_clocks.race_display.part[CLOCK_SECONDS], game_clocks.race_display.part[CLOCK_CENTISECONDS], 230u, (uint32)-100);
}

uint32 sub_8004BC18(uint32 object)
{
    FUNCTION_MARKER(0x8004BC18u, "1.EXE");
    sub_8004D8B4(object);
    queue_message((uint32)r_s16(object + 74u), (uint32)r_s16(object + 68u), 1u);
    if (r_u8(object + 12u) >= 4u)
    {
        start_blast_wave(object);
        sound_play(63u, 1024u, 255u, object + 20u);
    }
    w_u32(object, 0x80045510u);
    return 0x80045510u;
}
