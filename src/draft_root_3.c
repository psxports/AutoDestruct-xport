#include "mission.h"
#include "camera_view.h"
#include "scene_models.h"
#include "ambient_spawn.h"
#include "game_time.h"
#include "draft_signatures.h"

void sub_800510D0(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800510D0u, "1.EXE");
    traffic_scan.active = 0;

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800356D8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800356D8u, "1.EXE");
    w_u32(0x800A8398u, 4u);
    w_u16(0x800A6D00u, 0u);
    w_u16(0x800A6D10u, 0u);
    w_u16(0x800A9744u, 0u);
    w_u32(0x800A902Cu, 0u);
    w_u16(0x800A901Cu, 1u);
    w_u16(0x800A866Cu, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005CB04(uint32 a0, uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8005CB04u, "1.EXE");
    w_u32(0x800A87FCu, r_u32(a1));
    w_u32(0x800A8800u, r_u32(a1 + 4u));
    uint32 third = r_u32(a1 + 8u);
    w_u16(0x800A8814u, 0u);
    w_u16(0x800A8816u, (uint16)a2);
    w_u32(0x800A8804u, third);
    if ((sint32)a0 <= 0)
        a0 = 1u;
    ACTOR *object = mission_targets.player;
    w_u16(0x800A881Au, (uint16)a0);
    uint32 result = 1u;
    if (object->flags != 1u)
    {
        result = object->flags | 0x82u;
        object->flags = (uint8)result;
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005CB7C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8005CB7Cu, "1.EXE");
    uint32 second = r_u32(0x800A8800u);
    uint32 result = r_u32(0x800A87FCu);
    uint32 third = r_u32(0x800A8804u);
    w_u32(0x800A880Cu, second);
    second -= 400u;
    w_u32(0x800A8808u, result);
    camera_view.pos[0] = result;
    w_u32(0x800A8810u, third);
    camera_view.pos[2] = third;
    camera_view.pos[1] = second;
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80041DF8(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80041DF8u, "1.EXE");
    w_u16(a0 + 24u, (uint16)a3);
    w_u16(a0 + 20u, (uint16)a1);
    w_u16(a0 + 22u, (uint16)a2);
    w_u16(a0 + 26u, (uint16)a4);
    return draft_scratch_result(native_stack_mark, (uint64)(a4));

    draft_scratch_release(native_stack_mark);
}

void sub_80041E1C(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80041E1Cu, "1.EXE");
    w_u32(a0 + 28u, a1);

    draft_scratch_release(native_stack_mark);
}

void nullsub_9(void)
{
    FUNCTION_MARKER(0x800334CCu, "1.EXE");
}

void sub_80037320(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80037320u, "1.EXE");
    w_u32(0x800A6D2Cu, 0u);

    draft_scratch_release(native_stack_mark);
}
