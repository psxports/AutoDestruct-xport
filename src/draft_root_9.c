#include "weapons.h"
#include "sound_voices.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "ambient_spawn.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

uint64 sub_8005DAB4(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 low, high;
    FUNCTION_MARKER(0x8005DAB4u, "1.EXE");
    w_u8(a0 + 44u, 2u);
    w_u8(a0 + 47u, 2u);
    w_u8(a0 + 45u, 2u);
    sub_8005E258(2u);
    sub_8005C560(a0);
    low = r_u32(a0 + 28u);
    high = r_u32(a0 + 32u);
    w_u32(a0 + 12u, low);
    w_u32(a0 + 16u, high);
    return draft_scratch_result(native_stack_mark, (uint64)(low | ((uint64)high << 32)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8006F818(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 count = 0u, pointer;
    FUNCTION_MARKER(0x8006F818u, "1.EXE");
    while ((sint32)a0 > 0)
    {
        --a0;
        pointer = r_u32(0x80091EE0u + r_u32(0x800A645Cu) * 12u);
        if (sub_80070A0C(r_u32(pointer + a0 * 16u)))
            ++count;
    }
    return draft_scratch_result(native_stack_mark, (uint64)(count));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005DB18(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 choice, value;
    FUNCTION_MARKER(0x8005DB18u, "1.EXE");
    w_u16(0x800A8534u, (uint16)((game_random() & 63u) + 127u));
    choice = (game_random() & 3u) + 1u;
    sub_8005E258(choice);
    w_u16(a0 + 38u, choice >= 3u ? 50u : 10000u);
    value = sub_8005C560(a0);
    w_u16(0x800A8536u, 0u);
    w_u16(a0 + 40u, (uint16)a1);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80066958(const MAP_EFFECT *descriptor, uint32 x, uint32 z)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 object;
    FUNCTION_MARKER(0x80066958u, "1.EXE");
    /* Preserve incoming arguments across the original wrapper */
    object = sub_80066984(descriptor, x, z);
    w_u8(object + 13u, 0u);
    w_u16(object + 82u, 40u);
    return draft_scratch_result(native_stack_mark, (uint64)(object));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8003CA20(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8003CA20u, "1.EXE");
    sound_clear_loops();
    // TODO Existing callee ABI boundaries
    sound_stop_all();
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x800360BCu)));

    draft_scratch_release(native_stack_mark);
}
