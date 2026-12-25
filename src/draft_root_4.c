#include "mission.h"
#include "game_time.h"
#include "draft_signatures.h"

uint32 sub_800330D4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800330D4u, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)(r_u32(0x800A6D24u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80033400(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80033400u, "1.EXE");
    w_u32(0x800A902Cu, 1u);
    w_u32(0x800A7FB8u, 0u);
    w_u16(0x800A9744u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

void sub_8003570C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8003570Cu, "1.EXE");
    w_u32(0x800A98F4u, 0u);
    w_u16(0x800A866Cu, 0u);
    w_u16(0x800A901Cu, 0u);
    w_u32(0x800A8B30u, 0u);

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800595B8(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800595B8u, "1.EXE");
    if (r_u32(0x800A625Cu) == 1u)
    {
        w_u32(0x800A625Cu, 2u);
        w_u32(0x800A6270u, 0u);
    }
    if (a0 == 1u)
    {
        w_u32(0x800A625Cu, 0u);
        w_u32(0x800A6268u, 0u);
        w_u32(0x800A626Cu, 0u);
        w_u32(0x800A6270u, 0u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(2u));

    draft_scratch_release(native_stack_mark);
}

void sub_8003ADE0(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8003ADE0u, "1.EXE");
    mission_result = 0u;
    w_u32(0x800A6E4Cu, 0u);

    draft_scratch_release(native_stack_mark);
}

void sub_8006F790(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8006F790u, "1.EXE");
    w_u16(0x80091966u, 0u);
    w_u16(0x80091976u, 0u);

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80029884(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x80029884u, "1.EXE");
    value = r_u16(a0 + 0x50u);
    w_u16(a1, (uint16)value);
    value = r_u16(a0 + 0x52u);
    w_u16(a1 + 2u, (uint16)value);
    value = r_u16(a0 + 0x54u);
    w_u16(a1 + 4u, (uint16)value);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8003ABE4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sint32 value;
    FUNCTION_MARKER(0x8003ABE4u, "1.EXE");
    value = mission_result;
    return draft_scratch_result(native_stack_mark, (uint64)(value >= 1 && value <= 3 ? (uint32)value : 0u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80037D50(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x80037D50u, "1.EXE");
    if (controller_state.kind != 2)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    value = controller_state.action_masks[4];
    return draft_scratch_result(native_stack_mark, (uint64)(value == 64u || value == 128u || value == 4u));

    draft_scratch_release(native_stack_mark);
}

void nullsub_11(void)
{
    FUNCTION_MARKER(0x8003D330u, "1.EXE");
}
