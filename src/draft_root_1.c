#include "camera_view.h"
#include "road_network.h"
#include "map_objects.h"
#include "game_display.h"
#include "game_trig.h"
#include "draft_signatures.h"

uint32 sub_80044F50(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80044F50u, "1.EXE");
    uint32 object = r_u32(a0);
    if (r_u16(object + 0x98u) != 0u)
        w_u16(object + 0x9Au, (uint16)(r_u16(object + 0x9Au) + 1u));
    else
        w_u16(object + 0x9Au, 0u);
    uint32 result = r_u32(a0);
    w_u16(result + 0x98u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8006F6E8(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8006F6E8u, "1.EXE");
    uint32 count = r_u32(0x800A646Cu);
    w_u32(0x800A75CCu + (count << 2u), a0);
    w_u32(0x800A646Cu, count + 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(count + 1u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80070CF4(uint32 a0, uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80070CF4u, "1.EXE");
    uint32 packet = game_display.cursor;
    w_u32(packet + 4u, a3 | 0x40000000u);
    w_u32(packet + 8u, r_u32(a0));
    w_u32(packet + 12u, r_u32(a1));
    uint32 order = game_display.ordering + (a2 << 2u);
    w_u32(packet, (r_u32(order) & 0xFFFFFFu) | 0x03000000u);
    game_display.cursor = packet + 16u;
    uint32 result = (r_u32(order) & 0xFF000000u) | (packet & 0xFFFFFFu);
    w_u32(order, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80071960(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80071960u, "1.EXE");
    if ((sint32)a0 < 0)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    return draft_scratch_result(native_stack_mark, (uint64)((sint32)a1 >= (sint32)a0 ? a0 : a1));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005B694(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8005B694u, "1.EXE");
    uint32 result = r_u16(0x800A946Au);
    w_u16(0x800A946Au, a0 != 0u);
    w_u16(0x800A9468u, (uint16)result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

void set_map_probe_offset(SHORT_POINT *vector)
{
    static const sint16 offsets[5][2] = {
        {3000, -2770}, {1500, -3760}, {1500, -3760}, {1000, -3960}, {-2770, 189}
    };
    FUNCTION_MARKER(0x8005D7C8u, "1.EXE");
    const sint16 *offset = offsets[map_objects.number];
    vector->y = 0;
    vector->x = offset[0];
    vector->z = offset[1];
}

uint32 sub_8006F710(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8006F710u, "1.EXE");
    uint32 count = r_u32(0x800A646Cu) - 1u;
    w_u32(0x800A646Cu, count);
    return draft_scratch_result(native_stack_mark, (uint64)(r_u32(0x800A75CCu + (count << 2u))));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800452E8(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800452E8u, "1.EXE");
    w_u32(a1, r_u32(a0 + 100u) << 8u);
    uint32 second = r_u32(a0 + 104u);
    w_u32(a1 + 4u, 0u);
    uint32 result = second << 8u;
    w_u32(a1 + 8u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80055FA4(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80055FA4u, "1.EXE");
    uint32 index = (r_u16(a0 + 78u) & 0xFFFu) << 1u;
    sint32 magnitude = r_s16(a0 + 10u);
    sint32 sine = game_sine[index >> 1];
    if (magnitude < 0)
        magnitude = -magnitude;
    uint32 product = (uint32)magnitude * (uint32)sine;
    w_u32(a1, (uint32)((sint32)product >> 4));
    sint32 cosine = game_cosine[index >> 1];
    product = (uint32)magnitude * (uint32)cosine;
    w_u32(a1 + 4u, 0u);
    uint32 result = (uint32)((sint32)product >> 4);
    w_u32(a1 + 8u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8004549C(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8004549Cu, "1.EXE");
    w_u32(a0 + 100u, (uint32)((sint32)r_u32(a1) >> 8));
    uint32 result = (uint32)((sint32)r_u32(a1 + 8u) >> 8);
    w_u32(a0 + 104u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}
