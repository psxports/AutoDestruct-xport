#include "mission.h"
#include "camera_view.h"
#include "scene_models.h"
#include "draft_signatures.h"

uint32 sub_80037D8C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x80037D8Cu, "1.EXE");
    if (controller_state.kind != 2)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    value = controller_state.action_masks[5];
    return draft_scratch_result(native_stack_mark, (uint64)(value == 64u || value == 128u || value == 4u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800537E8(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x800537E8u, "1.EXE");
    value = 0u - r_u32(r_u32(a0 + 0x3Cu) + 0x48u);
    w_u32(a1, value);
    value = r_u32(r_u32(a0 + 0x3Cu) + 0x4Cu);
    w_u32(a1 + 4u, 0u);
    value = 0u - value;
    w_u32(a1 + 8u, value);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80065244(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sint32 value;
    FUNCTION_MARKER(0x80065244u, "1.EXE");
    value = r_s16(a1 + 2u);
    w_u16(a0 + 0x46u, 0u);
    w_u16(a0 + 0x44u, (uint16)value);
    value = r_s16(a1 + 0xAu);
    w_u16(a0 + 0x48u, (uint16)value);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8002A300(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 iteration, x, y, z;
    FUNCTION_MARKER(0x8002A300u, "1.EXE");
    for (iteration = 0u; iteration < 2u; ++iteration, a0 += 8u)
    {
        x = r_u16(a0 + 0x10u);
        y = r_u16(a0 + 0x12u);
        w_u16(a0 + 0x20u, (uint16)(0u - x));
        z = r_u16(a0 + 0x14u);
        w_u16(a0 + 0x22u, (uint16)(0u - y));
        x = r_u16(a0);
        w_u16(a0 + 0x24u, (uint16)(0u - z));
        y = r_u16(a0 + 2u);
        w_u16(a0 + 0x30u, (uint16)(0u - x));
        z = r_u16(a0 + 4u);
        w_u16(a0 + 0x32u, (uint16)(0u - y));
        w_u16(a0 + 0x34u, (uint16)(0u - z));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

static void draft5_copy_block(uint32 source, uint32 destination, uint32 words)
{
    uint32 a = r_u32(source), b = r_u32(source + 4u), c = r_u32(source + 8u);
    uint32 d = words == 4u ? r_u32(source + 12u) : 0u;
    w_u32(destination, a);
    w_u32(destination + 4u, b);
    w_u32(destination + 8u, c);
    if (words == 4u)
        w_u32(destination + 12u, d);
}

uint32 sub_8005E640(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 offset, value, y, z;
    FUNCTION_MARKER(0x8005E640u, "1.EXE");
    for (offset = 0u; offset < 0x80u; offset += 16u)
        draft5_copy_block(0x800A7E54u + offset, 0x800A96A0u + offset, 4u);
    draft5_copy_block(0x800A7ED4u, 0x800A9720u, 3u);
    value = camera_view.pos[0];
    y = camera_view.pos[1];
    z = camera_view.pos[2];
    w_u32(0x800A881Cu, value);
    w_u32(0x800A8820u, y);
    w_u32(0x800A8824u, z);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80033478(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80033478u, "1.EXE");
    w_u32(0x800A8398u, 4u);
    w_u16(0x800A6D00u, 0u);
    w_u16(0x800A6D10u, 0u);
    w_u16(0x800A9744u, 0u);
    w_u32(0x800A902Cu, 0u);
    w_u16(0x800A901Cu, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

void sub_800334A8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800334A8u, "1.EXE");
    w_u32(0x800A98F4u, 0u);
    w_u16(0x800A866Cu, 0u);
    w_u16(0x800A901Cu, 0u);
    w_u32(0x800A8B30u, 0u);

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005E6CC(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 offset, value, y, z;
    FUNCTION_MARKER(0x8005E6CCu, "1.EXE");
    for (offset = 0u; offset < 0x80u; offset += 16u)
        draft5_copy_block(0x800A96A0u + offset, 0x800A7E54u + offset, 4u);
    draft5_copy_block(0x800A9720u, 0x800A7ED4u, 3u);
    value = r_u32(0x800A881Cu);
    y = r_u32(0x800A8820u);
    z = r_u32(0x800A8824u);
    camera_view.pos[0] = value;
    camera_view.pos[1] = y;
    camera_view.pos[2] = z;
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}
