#include "mission.h"
#include "weapons.h"
#include "sound_bank.h"
#include "camera_view.h"
#include "object_heap.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

uint32 sub_80057D14(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 b6, b4, b5, b7, b15, h8, h10, pointer;
    FUNCTION_MARKER(0x80057D14u, "1.EXE");
    b6 = r_u8(a0 + 6u);
    b4 = r_u8(a0 + 4u);
    b5 = r_u8(a0 + 5u);
    b7 = r_u8(a0 + 7u);
    b15 = r_u8(a0 + 15u);
    h8 = (uint32)r_s16(a0 + 8u);
    h10 = (uint32)r_s16(a0 + 10u);
    pointer = r_u32(a0);
    // TODO Existing sprite callee ABI boundaries
    draft_call_adapter(0x80041C9Cu, 0x800A7108u, pointer, b4, b5, b6, b7, b15, h8, h10);
    draft_call_adapter(0x80041DB4u, 0x800A7108u, (uint32)r_s16(a0 + 12u), (uint32)r_s8(a0 + 14u), 0u);
    draft_call_adapter(0x80041D90u, 0x800A7108u, r_u32(a0 + 16u));
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80020AB4u, 0x800A7108u, game_display.ordering + 0x2F8u, 1u, 0u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80059274(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x80059274u, "1.EXE");
    value = (uint32)selected_ammo();
    if (value & 0x8000u)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80044C78u, 1u, 0u, 74u, 107u)));
    value = (uint32)selected_ammo();
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80044C78u, 1u, (uint32)(sint16)value, 84u, 96u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005AB3C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x8005AB3Cu, "1.EXE");
    value = r_u32(0x800A7E14u);
    if ((sint32)value < 0)
        value += 1023u;
    w_u32(0x800A7458u, (uint32)((sint32)value >> 10) - 14u);
    value = r_u32(0x800A7E20u);
    if ((sint32)value < 0)
        value += 511u;
    w_u32(0x800A745Cu, 611u - (uint32)((sint32)value >> 9));
    draft_call_adapter(0x8005ABD8u);
    if (!r_u32(0x800A8B30u))
        update_game_clocks();
    value = r_u32(0x800A8540u) & 1u;
    return draft_scratch_result(native_stack_mark, (uint64)(value ? (uint32)draft_call_adapter(0x800446D8u) : value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800661CC(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 angle, shift, step, value;
    FUNCTION_MARKER(0x800661CCu, "1.EXE");
    angle = r_u32(a0 + 16u);
    shift = r_u8(a0 + 13u);
    value = (uint32)game_sine[angle & 0xFFFu];
    step = frame_ticks;
    value = (uint32)make_yaw_rotation((uint32)((sint32)value >> (shift & 31u)), a0 + 36u);
    w_u32(a0 + 16u, angle + step * 4u);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005EAD8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 packet, index;
    FUNCTION_MARKER(0x8005EAD8u, "1.EXE");
    packet = game_display.cursor;
    for (index = 6u; index > 0u; --index)
        packet = sub_8005E95C(packet, index);
    game_display.cursor = packet;
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

void sub_800331D8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800331D8u, "1.EXE");
    w_u16(0x800A6CECu, 0u);
    w_u16(0x800A6CF0u, 0u);
    // TODO Original return carrier is unchanged by the void callee
    sub_80037320();

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800298A8(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scale, x, z, value;
    FUNCTION_MARKER(0x800298A8u, "1.EXE");
    x = r_u32(a1);
    scale = r_u32(0x800A56C0u);
    w_u32(a0 + 476u, (uint32)((sint32)x / -136) * scale);
    z = r_u32(a1 + 8u);
    w_u32(a0 + 480u, (uint32)((sint32)z / -136) * scale);
    x = r_u32(a1);
    z = r_u32(a1 + 8u);
    value = vector_length((uint32)((sint32)x >> 8), (uint32)((sint32)z >> 8)) << 8;
    w_u32(a0 + 472u, value);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}
