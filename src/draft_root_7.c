#include "mission.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"
#include <stdlib.h>

uint32 sub_80070C48(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 packet, table, result;
    FUNCTION_MARKER(0x80070C48u, "1.EXE");
    packet = game_display.cursor;
    w_u16(packet + 8u, (uint16)a4);
    w_u16(packet + 24u, (uint16)a4);
    w_u32(packet + 4u, a1 | 0x38000000u);
    w_u32(packet + 20u, a1);
    w_u32(packet + 12u, a2);
    w_u32(packet + 28u, a2);
    table = game_display.ordering + a0 * 4u;
    w_u16(packet + 16u, (uint16)(a4 + a6));
    w_u16(packet + 32u, (uint16)(a4 + a6));
    w_u16(packet + 10u, (uint16)a5);
    w_u16(packet + 18u, (uint16)a5);
    w_u16(packet + 34u, (uint16)(a5 + a7));
    w_u16(packet + 26u, (uint16)(a5 + a7));
    w_u32(packet, (r_u32(table) & 0xFFFFFFu) | 0x08000000u);
    game_display.cursor = packet + 36u;
    result = (r_u32(table) & 0xFF000000u) | (packet & 0xFFFFFFu);
    w_u32(table, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static uint32 draft7_divide(uint32 value, uint32 divisor)
{
    if (divisor == 0u || (divisor == 0xFFFFFFFFu && value == 0x80000000u))
        abort();
    return (uint32)((sint32)value / (sint32)divisor);
}

uint32 sub_80033764(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 base, value, rate, delta;
    FUNCTION_MARKER(0x80033764u, "1.EXE");
    base = 0x800A6C6Cu + a0 * 12u;
    if (r_u32(base) == 0u)
    {
        delta = a1 * frame_ticks * r_u32(base + 8u);
        rate = r_u32(base + 8u) << 7;
        value = delta + r_u32(base + 4u);
        w_u32(base + 4u, value);
        if ((sint32)value >= (sint32)rate)
        {
            value = r_u32(base + 8u);
            w_u32(base, 1u);
            w_u32(base + 4u, value << 7);
        }
    }
    if (r_u32(base) != 1u)
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    delta = a1 * frame_ticks * r_u32(base + 8u);
    rate = r_u32(base + 8u);
    value = r_u32(base + 4u) - delta;
    w_u32(base + 4u, value);
    if ((sint32)rate >= (sint32)value)
    {
        value = r_u32(base + 8u);
        w_u32(base, 0u);
        w_u32(base + 8u, 0u);
        w_u32(base + 4u, value);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80078854(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value, threshold;
    FUNCTION_MARKER(0x80078854u, "1.EXE");
    value = r_u32(0x800A7AC8u);
    if (value != 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    value = a0 & 0x1000u;
    if (r_u32(0x800A7ACCu) != 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    if (value && r_u32(0x800A7AC4u))
        w_u32(0x800A7ACCu, 13u);
    value = a0 & 0x4000u;
    if (value == 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    threshold = 13u * r_u32(0x800A7BE4u) - 39u;
    if ((sint32)r_u32(0x800A7AC4u) < (sint32)threshold)
        w_u32(0x800A7AC8u, 13u);
    return draft_scratch_result(native_stack_mark, (uint64)(13u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005E89C(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sint32 dx, dy, value = 0;
    uint32 i, weight, offset = 70u;
    FUNCTION_MARKER(0x8005E89Cu, "1.EXE");
    w_u16(0x800A988Cu, r_u16(a0));
    w_u16(0x800A988Eu, r_u16(a0 + 2u));
    dx = (sint16)(r_u16(a1) - r_u16(a0));
    dy = (sint16)(r_u16(a1 + 2u) - r_u16(a0 + 2u));
    for (i = 0u; i < 6u; ++i)
    {
        weight = r_u8(0x800A6349u - i);
        offset -= 10u;
        w_u16(0x800A988Cu + offset, (uint16)(r_u16(a0) + ((dx * (sint32)weight) >> 8)));
        weight = r_u8(0x800A6349u - i);
        value = (dy * (sint32)weight) >> 8;
        w_u16(0x800A988Eu + offset, (uint16)(r_u16(a0 + 2u) + value));
    }
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005E95C(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 base, scale, product, positive, negative, index, table;
    uint16 coordinates[8];
    FUNCTION_MARKER(0x8005E95Cu, "1.EXE");
    base = 0x800A988Cu + a1 * 10u;
    scale = (uint32)game_display.viewport.scale;
    product = (uint32)r_s16(base + 6u) * scale;
    const MODEL_BILLBOARD *texture = (const MODEL_BILLBOARD *)model_packets(scene_model(r_u16(base + 4u)));
    positive = product >> 12;
    product = (uint32)r_s16(base + 6u) * scale;
    negative = (0u - product) >> 12;
    coordinates[0] = coordinates[1] = coordinates[3] = coordinates[4] = (uint16)positive;
    coordinates[2] = coordinates[5] = coordinates[6] = coordinates[7] = (uint16)negative;
    for (index = 4u; index > 0u; --index)
    {
        uint32 pair = (index - 1u) * 2u;
        coordinates[pair] = (uint16)(coordinates[pair] + r_u16(base));
        coordinates[pair + 1u] = (uint16)(coordinates[pair + 1u] + r_u16(base + 2u));
        w_u32(a0 + 8u + (index - 1u) * 8u, coordinates[pair] | ((uint32)coordinates[pair + 1u] << 16));
        w_u32(a0 + 12u + (index - 1u) * 8u, texture->uv[index - 1u]);
    }
    w_u32(a0 + 4u, texture->color);
    table = game_display.ordering + (uint32)r_s16(base + 8u) * 4u;
    w_u32(a0, (r_u32(table) & 0xFFFFFFu) | 0x09000000u);
    w_u32(table, (r_u32(table) & 0xFF000000u) | (a0 & 0xFFFFFFu));
    return draft_scratch_result(native_stack_mark, (uint64)(a0 + 40u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80023388(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 axis, amplitude, angle, product, step, result = 0u;
    FUNCTION_MARKER(0x80023388u, "1.EXE");
    for (axis = 0u; axis < 2u; ++axis)
    {
        uint32 field = a0 + 0x23Cu + axis * 4u;
        angle = (uint32)r_s16(field + 2u);
        result = angle & 0xFFFu;
        if ((sint32)angle >= 0x2000)
            continue;
        product = (uint32)r_s16(field) * (uint32)game_sine[result];
        amplitude = (uint32)r_s16(field);
        step = (frame_ticks << 16);
        w_u16(field, (uint16)((sint32)(amplitude * 64000u + 0x8000u) >> 16));
        angle = r_u16(field + 2u) + (uint32)((sint32)(step << 7) >> 16);
        amplitude = r_u16(a0 + 0xE0u + axis * 4u);
        w_u16(field + 2u, (uint16)angle);
        result = (uint32)((sint32)product >> 12);
        w_u16(a0 + 0xE0u + axis * 4u, (uint16)(amplitude + result));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80029758(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 divisor, value;
    FUNCTION_MARKER(0x80029758u, "1.EXE");
    divisor = r_u32(0x800A56C0u);
    value = 0u - 136u * r_u32(a0 + 0x1E8u);
    w_u32(a1, draft7_divide(value, divisor));
    value = 0u - 136u * r_u32(a0 + 0x1F0u);
    w_u32(a1 + 8u, draft7_divide(value, divisor));
    value = r_u32(a0 + 0x1ECu);
    w_u32(a1 + 4u, value);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}
