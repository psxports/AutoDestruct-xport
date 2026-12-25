#include "mission.h"
#include "weapons.h"
#include "camera_view.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_trig.h"
#include "draft_signatures.h"
#include <stdlib.h>

uint32 sub_8004ED64(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8004ED64u, "1.EXE");
    const SHORT_POINT offset = {{0, -185, -100, 0}};
    transform_short_point(a0 + 36u, a0 + 20u, &offset, a0 + 324u);
    make_yaw_rotation((uint32)(r_s16(a0 + 360u) - r_s16(a0 + 182u)), a0 + 340u);
    apply_loaded_rotation(a0 + 340u, a0 + 340u);
    return draft_scratch_result(native_stack_mark, 0);

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80057A90(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80057A90u, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80057AB0u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8003B170(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x8003B170u, "1.EXE");
    if (r_s16(0x800A6DDCu))
    {
        w_u32(0x800A8398u, 4u);
        w_u32(0x800A98F4u, 4u);
    }
    else
    {
        value = controller_buttons();
        // TODO Existing menu selection callee ABI boundary
        value = (uint32)draft_call_adapter(0x80038CDCu, (uint32)(sint16)value);
        w_u32(0x800A8398u, value);
    }
    if ((sint16)controller_kind() != -1)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    w_u32(0x800A8B30u, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800290B8(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    sint32 index;
    FUNCTION_MARKER(0x800290B8u, "1.EXE");
    value = r_u8(a0 + 64u);
    if (value)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    if (!r_u8(a0 + 66u))
        w_u32(a0, 0x80027024u);
    index = r_s16(a0 + 72u);
    w_u8(a0 + 64u, 1u);
    if (index == -1)
        index = 0;
    return draft_scratch_result(native_stack_mark, (uint64)(queue_message((uint32)index, (uint32)r_s16(a0 + 68u), 0u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80063600(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary, index, value = 0u;
    FUNCTION_MARKER(0x80063600u, "1.EXE");
    // TODO Reusable addressable output vectors and existing callee ABI boundary
    temporary = draft_scratch_adapter(16u);
    for (index = 4u; index > 0u; --index)
    {
        uint32 point = a0 + (index - 1u) * 12u;
        value = 0u - terrain_height(point, temporary, temporary + 8u, NULL);
        w_u32(point + 4u, value);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8004F2F8(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8004F2F8u, "1.EXE");
    if (!sub_80045AD8(a0, 0x8004EDF0u))
        draft_call_adapter(0x8004D730u, a0);
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8004ED64(a0)));

    draft_scratch_release(native_stack_mark);
}

static uint32 draft11_divide(uint32 value, uint32 divisor)
{
    if (divisor == 0u || (divisor == 0xFFFFFFFFu && value == 0x80000000u))
        abort();
    return (uint32)((sint32)value / (sint32)divisor);
}

uint32 sub_800296B0(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 divisor, x, z;
    FUNCTION_MARKER(0x800296B0u, "1.EXE");
    divisor = r_u32(0x800A56C0u);
    x = draft11_divide(r_u32(a0 + 476u) * 136u, divisor);
    z = draft11_divide(r_u32(a0 + 480u) * 136u, divisor);
    return draft_scratch_result(native_stack_mark, (uint64)(vector_length((uint32)((sint32)x >> 8), (uint32)((sint32)z >> 8)) << 8));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80066090(const MAP_EFFECT *a0, uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80066090u, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)(sub_800660D0(a0, a1, a2, 0u)));

    draft_scratch_release(native_stack_mark);
}
