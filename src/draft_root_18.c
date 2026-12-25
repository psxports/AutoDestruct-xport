#include "player_state.h"
#include "sound_voices.h"
#include "model_render.h"
#include "game_trig.h"
#include "draft_signatures.h"
#include <stdlib.h>

static int32 draft18_div(int32 a, int32 b)
{
    if (!b)
    {
        xport_mips_break(7);
        return 0;
    }
    if (b == -1 && (uint32)a == 0x80000000)
    {
        xport_mips_break(6);
        return 0;
    }
    return a / b;
}

static int32 draft18_wrapsub(int32 a, int32 b)
{
    return (int32)((uint32)a - (uint32)b);
}

uint32 sub_80024C9C(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 maximum = (sint32)player_state.speed_limit;
    int32 sign = r_s8(object + 581), speed = r_s32(object + 472);
    int32 difference = draft18_wrapsub(maximum, speed), segment = maximum / 6, input = 0, value, temp, divisor, biased;
    uint32 index, target, counter, flags, boost, sound;
    FUNCTION_MARKER(0x80024C9Cu, "1.EXE");
    w_u32(0x800A5758u, 0);
    w_u8(object + 580, 1);
    if (segment)
        w_u8(object + 580, draft18_div(r_s32(object + 472), segment) + 1);
    if (sign == -1)
        w_u8(object + 580, 255);
    if (sub_80037D50() << 16)
    {
        if ((int16)draft_call_adapter(0x80037BB8u) == 2)
            input = (uint8)draft_call_adapter(0x80037D14u);
        if (input == 128)
            input = 0;
        if (input >= 5)
            w_u32(0x800A5758u, 1);
        segment = (int32)player_state.speed_limit / 6;
        if (!input)
            w_u32(object + 484, 0);
        w_u8(object + 580, 1);
        if (segment)
            w_u8(object + 580, draft18_div((int32)r_u32(object + 472), segment) + 1);
        if (input && r_s16(object + 594))
        {
            w_u32(object + 504, 65536);
            w_u32(object + 580, r_u32(object + 580) | 0x03000000);
        }
        if (sign == -1)
            w_u8(object + 580, 255);
        // Use the original gear tables where pseudocode omits cases
        index = (uint32)(int32)(int8)(r_u8(object + 580) + 1);
        target = index < 7 ? r_u32(0x80010028u + 4 * index) : 0x80025020u;
        switch (target)
        {
            case 0x80024E90u:
                speed = r_s32(object + 472);
                value = (int32)(4u * (uint32)segment);
                value = value >= speed ? draft18_wrapsub(value, speed) : draft18_wrapsub(speed, (int32)(3u * (uint32)segment));
                w_u32(object + 484, (uint32)(value >> 2));
                break;
            case 0x80024EC0u:
                speed = r_s32(object + 472);
                value = draft18_wrapsub((int32)(2u * (uint32)segment), speed) / 2;
                w_u32(object + 484, (uint32)input << 16);
                if (value < (input << 16))
                {
                    w_u32(object + 484, value);
                    if (input >= 201)
                    {
                        w_u32(object + 484, value / 4);
                        w_u32(object + 504, 131072);
                        w_u32(object + 580, r_u32(object + 580) | 0x01000000);
                    }
                }
                break;
            case 0x80024F24u:
                speed = r_s32(object + 472);
                temp = (int32)((uint32)(draft18_wrapsub((int32)(3u * (uint32)segment), speed) / 3) * (uint32)input);
                value = temp / 256;
                w_u32(object + 484, (uint32)input << 16);
                if (value < (input << 16))
                {
                    w_u32(object + 484, value);
                    if (input >= 201)
                    {
                        w_u32(object + 504, 131072);
                        w_u32(object + 580, r_u32(object + 580) | 0x01000000);
                        biased = temp < 0 ? temp + 255 : temp;
                        value = (int32)(((int64)value * 0x55555556) >> 32) - (biased >> 31);
                        w_u32(object + 484, value);
                    }
                }
                break;
            case 0x80024FACu:
            case 0x80024FC8u:
            case 0x80024FE8u:
                divisor = target == 0x80024FACu ? 10 : target == 0x80024FC8u ? 7 : 5;
                temp = (int32)((uint32)(difference / divisor) * (uint32)input);
                value = temp / 256;
                w_u32(object + 484, (uint32)input << 16);
                if (value < (input << 16))
                    w_u32(object + 484, value);
                break;
            default:
                temp = (int32)((uint32)(difference / 3) * (uint32)input);
                value = temp / 256;
                if (value < 0)
                    value = 0;
                w_u32(object + 484, (uint32)input << 16);
                if (value < (input << 16))
                    w_u32(object + 484, value);
                break;
        }
        w_u32(object + 484, r_u32(object + 484) * (uint32)sign);
        if (r_u32(0x800A9864u))
            w_u32(object + 484, 1);
    }
    else
    {
        if ((int16)draft_call_adapter(0x80037BB8u) == 3 && !(r_u32(0x800A8398u) & 1) && (uint8)draft_call_adapter(0x80037D14u) >= 201)
            sign = -1;
        maximum = (int32)player_state.speed_limit;
        segment = maximum / 6;
        w_u8(object + 580, 1);
        if (segment)
            w_u8(object + 580, draft18_div((int32)r_u32(object + 472), segment) + 1);
        if ((int32)r_u32(object + 472) <= 262143)
            w_u32(object + 580, r_u32(object + 580) & 0xFCFFFFFF);
        if (sign == -1)
            w_u8(object + 580, 255);
        if (sign)
        {
            w_u32(0x800A5758u, 1);
            if (r_s16(object + 594))
            {
                w_u32(object + 504, 65536);
                w_u32(object + 580, r_u32(object + 580) | 0x03000000);
            }
        }
        else
            w_u32(object + 484, 0);
        difference = draft18_wrapsub((int32)player_state.speed_limit, (int32)r_u32(object + 472));
        index = (uint32)(int32)(int8)(r_u8(object + 580) + 1);
        target = index < 8 ? r_u32(0x80010048u + 4 * index) : 0x80025388u;
        switch (target)
        {
            case 0x80025228u:
                speed = (int32)r_u32(object + 472);
                value = (int32)(4u * (uint32)segment);
                value = value >= speed ? draft18_wrapsub(value, speed) : draft18_wrapsub(speed, (int32)(3u * (uint32)segment));
                w_u32(object + 484, value >> 2);
                break;
            case 0x8002525Cu:
                w_u32(object + 484, difference / 16);
                if (sign && !(r_u32(object + 580) & 0xF0000000) && ((int32)r_u32(object + 472) > 131072 || r_u32(0x800A9760u)))
                {
                    w_u32(object + 504, 65536);
                    w_u32(object + 580, r_u32(object + 580) | 0x02000000);
                }
                w_u32(0x800A56D0u, 30);
                break;
            case 0x800252ACu:
                w_u32(object + 484, difference / 14);
                if (!(r_u32(object + 580) & 0xF0000000) && (sign & 1))
                {
                    w_u32(object + 504, 65536);
                    w_u32(object + 580, r_u32(object + 580) | 0x02000000);
                }
                w_u32(0x800A56D0u, 30);
                break;
            case 0x80025314u:
                w_u32(object + 484, difference / 10);
                break;
            case 0x80025330u:
                w_u32(object + 484, difference / 7);
                break;
            case 0x80025350u:
                w_u32(object + 484, difference / 5);
                break;
            case 0x8002536Cu:
                w_u32(object + 484, difference / 3);
                break;
            default:
                break;
        }
        w_u32(object + 484, r_u32(object + 484) * (uint32)sign);
        if (r_u32(0x800A9864u))
            w_u32(object + 484, 1);
        if (sign && !(r_u32(object + 580) & 0xF0000000))
        {
            counter = r_u32(0x800A56D0u);
            if ((int32)counter < 8 || r_u32(0x800A56BCu))
            {
                if ((int32)counter >= 9 && r_u32(0x800A56BCu))
                    w_u32(0x800A56D0u, 1);
                if ((int32)r_u32(object + 484) > 100000 || r_u32(0x800A56D0u) - 1 < 7)
                {
                    w_u32(object + 504, 65536);
                    flags = r_u32(object + 580);
                    counter = r_u32(0x800A56D0);
                    w_u32(object + 580, flags | 0x02000000);
                    boost = r_u32(0x800A56BC);
                    w_u32(0x800A56D0, counter + 1);
                    if (!boost && (int32)(counter + 1) >= 8)
                        w_u32(0x800A56D0, counter + 2);
                }
            }
        }
        if ((int32)r_u32(object + 472) <= 262144 || !sign || (r_u32(object + 580) & 0xF0000000))
            w_u32(0x800A56D0u, 0);
    }
    value = (int32)r_u32(object + 484);
    speed = (int32)r_u32(object + 472);
    temp = value < 0 ? (((speed / 14) >> 5) & 16383) + 1536 : (value ? 3584 - ((value >> 7) & 16383) : 1664) + (((speed / 14) >> 6) & 16383);
    speed = r_s32(object + 472);
    maximum = (sint32)player_state.speed_limit;
    if (maximum < speed)
    {
        w_u32(object + 484, 0);
        return draft_scratch_result(native_stack_mark, (uint64)(1));
    }
    value = (int32)(5u * r_u32(object + 484)) / 3;
    sound = vehicle_audio.engine;
    w_u32(object + 484, value);
    sound_set_pitch(sound, (uint32)(int16)temp);
    return draft_scratch_result(native_stack_mark, (uint64)(sound_set_volume(vehicle_audio.road, (uint32)(((int32)r_u32(object + 472) / 14) >> 10))));

    draft_scratch_release(native_stack_mark);
}

uint32 draw_split_flat_quads(uint32 packet, const MODEL_RENDER *render, const uint32 *polygons, uint32 count, const uint32 **nextout)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ot = render->ordering;
    uint32 depth = render->depth_bias;

    const MODEL_VERTEX *p;
    MODEL_VERTEX scratch[14] = {0};
    uint32 indices[4], flag, area, entry, i, j, color, corners[4];
    FUNCTION_MARKER(0x8001937Cu, "1.EXE");
    while (count)
    {
        const LIT_QUAD *face = (const LIT_QUAD *)polygons;
        polygons += 5;
        for (i = 0; i < 4; i++)
        {
            indices[i] = face->point[i];
        }
        for (i = 0; i < 3; i++)
        {
            p = model_vertex(vertices, indices[i]);
            xport_gte_write_data(2 * i, p->words[0]);
            xport_gte_write_data(2 * i + 1, p->words[1]);
        }
        // TODO Bind unsupported GTE commands through project fail-fast adapters
        xport_gte_execute(0x280030);
        p = model_vertex(vertices, indices[3]);
        xport_gte_write_data(0, p->words[0]);
        xport_gte_write_data(1, p->words[1]);
        flag = draft_gte_control_adapter(31);
        xport_gte_execute(0x1400006);
        count--;
        area = xport_gte_read_data(24);
        if ((sint32)flag >= 0 && area + 1023 < 2047)
        {
            for (i = 0; i < 3; i++)
            {
                w_u32(packet + 8 + 4 * i, xport_gte_read_data(12 + i));
            }
            xport_gte_execute(0x180001);
            p = model_vertex(vertices, face->normal);
            xport_gte_write_data(0, p->words[0]);
            xport_gte_write_data(1, p->words[1]);
            w_u32(packet + 20, xport_gte_read_data(14));
            xport_gte_execute(0x168002E);
            color = face->color;
            xport_gte_write_data(6, color);
            entry = ot + 4 * depth + 4 * (xport_gte_read_data(7) >> 3);
            xport_gte_execute(0x108041B);
            w_u32(packet, (r_u32(entry) & 0xFFFFFF) | 0x05000000);
            w_u32(entry, (r_u32(entry) & 0xFF000000) | (packet & 0xFFFFFF));
            w_u32(packet + 4, xport_gte_read_data(22));
            packet += 24;
        }
        else
        {
            read_projected_triangle(corners);
            xport_gte_execute(0x180001);
            p = model_vertex(vertices, face->normal);
            xport_gte_write_data(0, p->words[0]);
            xport_gte_write_data(1, p->words[1]);
            corners[3] = xport_gte_read_data(14);
            if (projected_visible(corners, 4))
            {
                xport_gte_write_data(6, face->color);
                xport_gte_execute(0x108041B);
                const MODEL_VERTEX *points[4];
                for (j = 0; j < 4; ++j)
                {
                    points[j] = model_vertex(vertices, indices[j]);
                }
                build_quad_grid(scratch, points);
                packet = subdivide_two_sided_flat_quad(packet, ot, scratch, depth);
            }
        }
    }
    *nextout = polygons;
    return packet;
}

#define D18_GP(o) (0x800A5628u + (o))

uint32 sub_800788D4(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 keys, uint32 text, uint32 y)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 v, saved, result, offset;
    int32 draw_y = (int16)y;
    FUNCTION_MARKER(0x800788D4u, "1.EXE");
    w_u32(D18_GP(0x2490), 13824);
    w_u32(D18_GP(0x4740), 73);
    w_u32(D18_GP(0x2444), 0);
    if ((int16)draft_call_adapter(0x80037BB8u) == -1)
        draft_call_adapter(0x80044040u);
    else if ((int32)r_u32(D18_GP(0x25BC)) >= 4)
    {
        if (r_u32(D18_GP(0x249C)))
            sub_800442AC(35, (uint32)draw_y);
        if ((int32)r_u32(D18_GP(0x249C)) < (int32)(13 * r_u32(D18_GP(0x25BC)) - 39))
            sub_800442AC(43, (uint32)draw_y + 42);
        if ((keys & 0x5000) && !r_u32(D18_GP(0x24AC)))
            w_u32(D18_GP(0x24AC), 1);
        if (r_u32(D18_GP(0x24AC)) == 1 && !sub_800330D4())
        {
            v = (uint32)draft_call_adapter(0x800389DCu);
            sub_80078854((uint32)(int16)v);
        }
    }
    w_u32(D18_GP(0x2494), 0);
    v = r_u32(D18_GP(0x24A0));
    if (v)
    {
        w_u32(D18_GP(0x24A0), v - 1);
        w_u32(D18_GP(0x2494), 1);
        w_u32(D18_GP(0x249C), r_u32(D18_GP(0x249C)) + 1);
    }
    v = r_u32(D18_GP(0x24A4));
    if (v)
    {
        w_u32(D18_GP(0x24A4), v - 1);
        w_u32(D18_GP(0x2494), 1);
        w_u32(D18_GP(0x249C), r_u32(D18_GP(0x249C)) - 1);
    }
    if ((int32)r_u32(D18_GP(0x2EB8)) >= 2048)
    {
        if (r_u32(D18_GP(0x24AC)) == 2)
            w_u32(D18_GP(0x24AC), 0);
        if (!r_u32(0x800A84D4u) && (a0 || a1) && (keys & 64) && !r_u32(D18_GP(0x2494)))
        {
            w_u32(D18_GP(0x2EB8), 0);
            w_u32(D18_GP(0x24A8), 1);
        }
        if ((int32)a2 <= 0)
        {
            if (keys & 2048)
            {
                w_u32(D18_GP(0x24A8), 1);
                w_u32(D18_GP(0x2EB8), 0);
                w_u32(D18_GP(0x2444), 2);
            }
            if (keys & 256)
            {
                w_u32(D18_GP(0x24A8), 1);
                w_u32(D18_GP(0x2EB8), 0);
                w_u32(D18_GP(0x2444), 2);
            }
            if ((int16)draft_call_adapter(0x80037BB8u) == 2 && (keys & 16))
            {
                w_u32(D18_GP(0x2444), 3);
                w_u32(D18_GP(0x2EB8), 0);
                w_u32(D18_GP(0x24A8), 2);
            }
        }
        if (r_u32(0x800A84D4u) == 1 && a3 != 0xFFFFFFFF && (int32)a2 <= 0 && (a0 || a1) && (keys & 64) && !r_u32(D18_GP(0x2494)))
        {
            w_u32(D18_GP(0x2EB8), 0);
            w_u32(D18_GP(0x24A8), 1);
        }
        if (!r_u32(D18_GP(0x2EB8)))
            w_u32(D18_GP(0x24AC), 2);
    }
    if ((int32)r_u32(D18_GP(0x2EB8)) < 2048)
    {
        w_u32(D18_GP(0x2EB8), 2048);
        v = r_u32(D18_GP(0x24A8));
        if (v)
        {
            w_u32(D18_GP(0x2440), v);
            w_u32(D18_GP(0x24A8), 0);
            if ((a0 || a1) && !r_u32(D18_GP(0x2494)) && (int32)a2 <= 0 && !sub_800330D4())
                sound_play(30u, 2048u, 255u, NULL);
            w_u32(D18_GP(0x2498), 0);
            w_u32(D18_GP(0x2EB8), 2048);
            offset = (uint32)((int32)((uint32)(game_sine[2048] >> 4) * r_u32(D18_GP(0x2490))) >> 16);
            w_u32(D18_GP(0x4740), r_u32(D18_GP(0x4740)) - offset);
            if ((int32)a2 <= 0 && (int16)draft_call_adapter(0x80037BB8u) != -1)
                draft_call_adapter(0x800440E0u, a0, a1, (uint32)draw_y);
            sub_800784F4(text, (uint32)draw_y, (uint32)draw_y - (r_u32(D18_GP(0x249C)) - 16));
            w_u32(D18_GP(0x2EB8), 0);
            result = r_u32(D18_GP(0x2444));
            return draft_scratch_result(native_stack_mark, (uint64)(result ? result : r_u32(D18_GP(0x2440))));
        }
        w_u32(D18_GP(0x2EB8), 2048);
    }
    if ((int32)a2 <= 0 && (int16)draft_call_adapter(0x80037BB8u) != -1)
        draft_call_adapter(0x800440E0u, a0, a1, (uint32)draw_y);
    saved = r_u32(D18_GP(0x2EB8));
    w_u32(D18_GP(0x2EB8), 2048);
    sub_800784F4(text, (uint32)draw_y, (uint32)draw_y - (r_u32(D18_GP(0x249C)) - 16));
    result = r_u32(D18_GP(0x2444));
    w_u32(D18_GP(0x2EB8), saved);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

#undef D18_GP
