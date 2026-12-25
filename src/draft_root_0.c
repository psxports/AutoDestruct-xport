#include "mission.h"
#include "scene_models.h"
#include "road_network.h"
#include "object_heap.h"
#include "draft_signatures.h"

uint32 sub_8006F554(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8006F554u, "1.EXE");
    while (a1 != 0u)
    {
        uint32 byte = r_u8(a0);
        if (byte == 10u || byte == 0u)
            --a1;
        ++a0;
    }
    return draft_scratch_result(native_stack_mark, (uint64)(a0));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80070788(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80070788u, "1.EXE");
    if (a0 == 17u || a0 == 0u || ((sint32)a0 >= 26 && (sint32)a0 < 28))
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    return draft_scratch_result(native_stack_mark, (uint64)(r_u32(0x800A6468u)));

    draft_scratch_release(native_stack_mark);
}
