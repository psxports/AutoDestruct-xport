#include "mission.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

static uint32 d03_call(uint32 target, uint32 a, uint32 b, uint32 c, uint32 d)
{
    // TODO Bind the external original boundary
    return (uint32)draft_call_adapter(target, a, b, c, d);
}

static int32 d03_div(uint32 n, uint32 d)
{
    if (!d)
    {
        xport_mips_break(7);
        return 0;
    }
    if (d == 0xFFFFFFFF && n == 0x80000000)
    {
        xport_mips_break(6);
        return 0;
    }
    return (int32)n / (int32)d;
}

static int32 d03_angle(uint32 value)
{
    value &= 4095u;
    return value >= 2049u ? (int32)value - 4096 : (int32)value;
}

// FUNCTION_MARKER sub_80023A7C
uint32 sub_80023A7C(uint32 object, uint32 mask, uint32 index, uint32 impulse, uint32 scale)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = (uint32)(int32)(int16)r_u16(0x800A6C04u) & mask, heading, difference, reflection, amount;
    int32 angle;
    if (!result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    heading = vector_bearing(r_u32(0x800A6BA4u + 12u * index), r_u32(0x800A6BACu + 12u * index));
    difference = (heading - vector_bearing((uint32)((int32)r_u32(object + 476u) >> 8), (uint32)((int32)r_u32(object + 480u) >> 8))) & 4095u;
    angle = d03_angle(difference);
    if (angle < 0)
        angle = -angle;
    impact_scale = 24u * (uint32)angle + 0x4000u;
    if (difference - 1025u >= 2047u)
    {
        reflection = (heading + difference) & 4095u;
        amount = (uint32)((int32)vector_length(r_u32(object + 476u), r_u32(object + 480u)) >> 8);
        w_u32(object + 476u, 0u - (uint32)((int32)(amount * (uint32)((sint32)game_sine[reflection & 4095] >> 4)) >> 8) * (uint32)((int32)impact_scale >> 8));
        w_u32(object + 480u, 0u - (uint32)((int32)(amount * (uint32)((sint32)game_cosine[reflection & 4095] >> 4)) >> 8) * (uint32)((int32)impact_scale >> 8));
    }
    result = (uint32)((int32)((uint32)((int32)impulse >> 8) * ((uint16)(0u - impact_scale) >> 8)) >> 8) * (uint32)((int32)scale >> 8) + r_u32(object + 516u);
    w_u32(object + 516u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80022FF8
uint32 sub_80022FF8(uint32 object, uint32 contacts, uint32 flags, uint32 corners)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(40u), i, height = 0u;
    if ((int32)r_u32(object + 492u) > -327680)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    for (i = 0; i < 4u; ++i)
    {
        uint32 corner = corners + 8u * i, j, ground, otherground;
        int32 model_height = collision_shape(collision_shape_id(r_u16(object + 32u)))->height;
        for (j = 0; j < 3u; ++j)
            w_u32(scratch + 12u + 4u * j, (uint32)(int32)(int16)r_u16(corner + 2u * j) + r_u32(object + 20u + 4u * j));
        w_u32(scratch, r_u32(scratch + 12u));
        w_u32(scratch + 8u, r_u32(scratch + 20u));
        height = (uint32)(int32)(int16)r_u16(corner + 2u) + r_u32(object + 248u) - (uint32)model_height;
        w_u32(scratch + 4u, height);
        ground = 0u - terrain_height(scratch, scratch + 24u, scratch + 32u, NULL);
        otherground = 0u - terrain_height(scratch + 12u, scratch + 24u, scratch + 32u, NULL);
        if ((int32)height < (int32)ground && (int32)r_u32(scratch + 16u) < (int32)ground && (int32)otherground < (int32)height && (int32)r_u32(scratch + 16u) < (int32)height)
        {
            for (j = 0; j < 4u; ++j)
            {
                uint32 p = contacts + 16u * j, word = r_u32(p + 12u);
                int32 magnitude = (int32)(word << 4) >> 4;
                if (magnitude < 0)
                    magnitude = -magnitude;
                w_u32(p + 12u, (word & 0xF0000000u) | ((uint32)magnitude & 0x0FFFFFFFu));
            }
            w_u16(contacts + 64u, (uint16)height);
            w_u32(object + 24u, (uint32)(int32)(int16)height + (uint32)model_height);
            w_u32(object + 476u, (uint32)((int32)r_u32(object + 476u) >> 1));
            w_u32(object + 480u, (uint32)((int32)r_u32(object + 480u) >> 1));
            w_u16(flags, r_u16(flags) | 256u);
            return draft_scratch_result(native_stack_mark, (uint64)(1u));
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

uint32 play_message_voice(MESSAGE_ENTRY *object)
{
    FUNCTION_MARKER(0x800345B0u, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result;
    MISSION_MESSAGE *message;
    if (r_u32(0x800A6D18u) == 1u)
    {
        if ((int32)r_u32(0x800A6CF4u) < 2)
        {
            if (r_u32(0x800A8690u) == 2u)
            {
                message = mission_message(object->id);
                if (message->release_id != -1)
                {
                    mission_actor(message->release_id)->blockers = 0;
                    message->release_id = -1;
                }
            }
            if (!r_u32(0x800A6CE0u))
                w_u32(0x800A6CE0u, 1u);
            if (!r_u32(0x800A84D4u) && sound_mix.speech)
            {
                message = mission_message(object->id);
                if (message->speech <= 0 && ((int32)r_u32(0x800A9A34u) < 40 || r_u32(0x800A8E70u)))
                    w_u32(0x800A9A68u, 0u);
                else if (r_u32(0x800A6CF4u) == 1u)
                {
                    w_u32(0x800A9A68u, (int32)r_u32(0x800A9A34u) >= 40 && !r_u32(0x800A8E70u) ? 402u : (uint32)(int32)message->speech);
                    draft_call_adapter(0x80033120u);
                }
            }
            if (!r_u32(0x800A8E70u))
                prepare_message_text(object);
            w_u32(0x800A6CF4u, r_u32(0x800A6CF4u) + 1u);
        }
        if (r_u32(0x800A6CF4u) == 2u && r_u32(0x800A9A68u) && mission_message(object->id)->speech && (uint16)sound_mix.music_active == 1u)
            w_u32(0x800A6CFCu, 1u);
    }
    result = r_u32(0x800A84D4u);
    if (!result && r_u32(0x800A9A68u))
    {
        result = sound_mix.speech;
        if (result)
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8003315Cu, r_u32(0x800A9A68u))));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 draw_message(MESSAGE_ENTRY *object)
{
    FUNCTION_MARKER(0x8003438Cu, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result, show = r_u32(0x800A8E70u);
    if (show == 1u)
    {
        uint32 text = (r_u32(0x800A84D4u) && messages.selected == messages.first) ? r_u32(0x800A8D70u) : mission_message(object->id)->text;
        result = sub_800788D4((uint32)object->id, object->next != NULL, r_u32(0x800A9D5Cu), r_u32(0x800A6CF8u), r_u32(0x800A6D14u), text, 0u - 104u);
        w_u32(0x800A6D04u, result);
    }
    else if (r_u32(0x800A6D18u) == 1u)
    {
        uint32 n = 13u * r_u32(0x800A6C90u);
        result = d03_call(0x80043DF4u, 0u - (uint32)((int32)n / 2) - 7u, 0u, 0u, 0u);
    }
    if (r_u32(0x800A8E70u) == 1u)
    {
        draw_map_markers();
        draft_call_adapter(0x80033EF8u, game_display.ordering, 0u - 152u, 0u - 22u);
        queue_background(2000, 0x202020u);
    }
    if (r_u32(0x800A8540u) & 1u)
        draft_call_adapter(0x800446D8u);
    result = r_u32(0x800A84D4u);
    if (!result)
    {
        result = r_u32(0x800A8E70u);
        if (!result)
            return draft_scratch_result(native_stack_mark, (uint64)(d03_call(0x80044074u, 83u, 0u, 0u, 0u)));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800255FC
uint32 sub_800255FC(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();
    uint32 result, bits, buttons, numerator, divisor;
    sint32 angle, speed, step, tick;
    if ((sint16)controller_kind() == 2)
    {
        result = (uint32)(((sint32)(uint8)draft_call_adapter(0x80037BD0) - 128) * 4);
        w_u16(object + 562, result);
        return draft_scratch_result(native_stack_mark, result);
    }
    if ((sint16)controller_kind() == 3)
    {
        angle = (uint8)draft_call_adapter(0x80037BD0) - 128;
        result = (uint32)(angle + angle / 2);
        w_u16(object + 562, result);
        return draft_scratch_result(native_stack_mark, result);
    }
    tick = (sint32)(frame_ticks << 16);
    buttons = r_u32(0x800A8398);
    bits = (uint32)(tick >> 8) * 1536;
    numerator = 60 * (uint32)((sint32)bits >> 16);
    divisor = r_u32(0x800A56C0);
    if (!divisor)
    {
        xport_mips_break(7);
        return draft_scratch_result(native_stack_mark, 0);
    }
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
    {
        xport_mips_break(6);
        return draft_scratch_result(native_stack_mark, 0);
    }
    step = (sint32)numerator / (sint32)divisor;
    if (buttons & 16)
    {
        angle = r_s16(object + 562);
        if (angle < 0)
            w_u16(object + 562, 0);
        speed = r_s32(object + 472);
        bits = (uint32)step;
        if (speed <= 0x3FFFF)
        {
            result = r_u32(0x800A5758);
            bits <<= 2;
            if (!result)
                w_u32(object + 484, 0x40000 - (uint32)speed);
        }
        w_u16(object + 562, r_u16(object + 562) + bits);
        angle = r_s16(object + 562);
        result = angle > 512;
        if (result)
            w_u16(object + 562, 512);
    }
    else if (buttons & 8)
    {
        angle = r_s16(object + 562);
        if (angle > 0)
            w_u16(object + 562, 0);
        speed = r_s32(object + 472);
        bits = (uint32)step;
        if (speed <= 0x3FFFF)
        {
            result = r_u32(0x800A5758);
            bits <<= 2;
            if (!result)
                w_u32(object + 484, 0x40000 - (uint32)speed);
        }
        w_u16(object + 562, r_u16(object + 562) - bits);
        angle = r_s16(object + 562);
        result = (uint32)-512;
        if (angle < -512)
            w_u16(object + 562, result);
    }
    else
    {
        angle = r_s16(object + 562);
        result = (uint32)step << 2;
        if (angle < 0)
        {
            bits = (uint32)angle + result;
            w_u16(object + 562, bits);
            result = bits << 16;
            if ((sint32)result > 0)
                w_u16(object + 562, 0);
        }
        else if (angle > 0)
        {
            bits = (uint32)angle - result;
            w_u16(object + 562, bits);
            result = bits << 16;
            if ((sint32)result < 0)
                w_u16(object + 562, 0);
        }
    }
    return draft_scratch_result(native_stack_mark, result);
}

// FUNCTION_MARKER sub_800433D4
uint32 sub_800433D4(uint32 x, uint32 y, uint32 icon_x, uint32 icon_y)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 score = player_credits, digits[5], i = 0u, cursor = x + 14u, kind;
    if ((int32)score > 99999)
    {
        score = 99999u;
        player_credits = score;
    }
    digits[0] = score / 10000u;
    digits[1] = score % 10000u / 1000u;
    digits[2] = score % 1000u / 100u;
    digits[3] = score % 100u / 10u;
    digits[4] = score % 10u;
    while (i < 4u && !digits[i])
        ++i;
    sub_800436D4(0x808080u, 0x800A5F6Cu, (uint32)(int32)(int16)(x + 1u), (uint32)(int32)(int16)y, 150u);
    for (; i < 5u; ++i)
    {
        draft_call_adapter(0x8004328Cu, 0x8009091Cu, 0x54000040u, digits[i], 0x808080u, cursor, y + 1u, 180u);
        draft_call_adapter(0x8004328Cu, 0x8009091Cu, 0x64000040u, digits[i], 0x202020u, cursor + 1u, y + 2u, 180u);
        cursor += r_u8(0x8009091Eu + 5u * digits[i]);
    }
    kind = (uint32)(int32)(int16)nitro_count();
    if ((int32)kind >= 6)
        kind = 5u;
    kind &= 15u;
    draft_call_adapter(0x8004328Cu, 0x8009091Cu, 0x54000040u, kind, 0x808080u, icon_x, icon_y, 180u);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8004328Cu, 0x8009091Cu, 0x64000040u, kind, 0x202020u, icon_x + 1u, icon_y + 1u, 180u)));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800782D8
uint32 sub_800782D8(uint32 glyph, uint32 x, uint32 y, uint32 depth, uint32 selector)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 entry = r_u32(0x800A5F68u) + 5u * glyph, index = r_u8(entry + 4u), color;
    draft_call_adapter(0x80041C9Cu, 0x800A98D4u, 0x54000040u, r_u8(entry + 2u), r_u8(entry + 3u), r_u16(0x800903B4u + 2u * index), r_u8(entry), r_u8(entry + 1u), (uint32)(int32)(int16)r_u16(0x800903C4u + 2u * index), 481u);
    color = (int32)r_u32(0x800A84E0u) >= 1024 && selector == r_u32(0x800A9A70u) ? 0x808080u : 0x404040u;
    draft_call_adapter(0x80041D90u, 0x800A98D4u, color);
    draft_call_adapter(0x80041DB4u, 0x800A98D4u, (uint32)(int32)(int16)x, (uint32)(int32)(int16)(y + 1u), 0u);
    draft_call_adapter(0x80020AB4u, 0x800A98D4u, game_display.ordering + 596u, 1u, depth);
    entry = r_u32(0x800A5F68u) + 5u * glyph;
    index = r_u8(entry + 4u);
    draft_call_adapter(0x80041C9Cu, 0x800A98D4u, 0x64000040u, r_u8(entry + 2u), r_u8(entry + 3u), r_u16(0x800903B4u + 2u * index), r_u8(entry), r_u8(entry + 1u), (uint32)(int32)(int16)r_u16(0x800903C4u + 2u * index), 481u);
    draft_call_adapter(0x80041D90u, 0x800A98D4u, 0x808080u);
    draft_call_adapter(0x80041DB4u, 0x800A98D4u, (uint32)(int32)(int16)(x + 1u), (uint32)(int32)(int16)(y + 2u), 0u);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80020AB4u, 0x800A98D4u, game_display.ordering + 596u, 1u, depth)));

    draft_scratch_release(native_stack_mark);
}

static void d03_packet(uint32 packet, uint32 table, uint32 bias, uint32 depth)
{
    uint32 link = table + 4u * bias + 4u * (depth >> 3);
    w_u32(packet, (r_u32(link) & 0xFFFFFFu) | 0x05000000u);
    w_u32(link, (r_u32(link) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

uint32 subdivide_two_sided_flat_quad(uint32 packet, uint32 table, MODEL_VERTEX *vertices, uint32 bias)
{
    FUNCTION_MARKER(0x8001DDA4, "1.EXE");

    uint32 corners[4], start = 0u, j;
    do
    {
        uint32 flag, depth, nclip;
        load_model_triangle(vertices + start, vertices + start + 1, vertices + start + 3);
        xport_gte_execute(0x280030u);
        load_model_vertex(vertices + start + 4, 0);
        flag = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        nclip = xport_gte_read_data(24u);
        if ((sint32)flag >= 0 && nclip + 1023u < 2047u)
        {
            for (j = 0; j < 3u; ++j)
            {
                w_u32(packet + 8u + 4u * j, xport_gte_read_data(12u + j));
            }
            xport_gte_execute(0x180001u);
            w_u32(packet + 4u, xport_gte_read_data(22u));
            xport_gte_execute(0x168002Eu);
            w_u32(packet + 20u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            d03_packet(packet, table, bias, depth);
            packet += 24u;
            goto next;
        }
        read_projected_triangle(corners);
        load_model_vertex(vertices + start + 4, 0);
        xport_gte_execute(0x180001u);
        corners[3] = xport_gte_read_data(14u);
        if (!projected_visible(corners, 4))
            goto next;
        split_quad_edges(vertices, 0, 0, start);
        {
            uint32 indices[4][4] = {{start, 9u, 10u, 11u}, {9u, start + 1u, 11u, 12u}, {10u, 11u, start + 3u, 13u}, {11u, 12u, 13u, start + 4u}}, part;
            for (part = 0; part < 4u; ++part)
            {
                load_model_triangle(vertices + indices[part][0], vertices + indices[part][1], vertices + indices[part][2]);
                xport_gte_execute(0x280030u);
                load_model_vertex(vertices + indices[part][3], 0);
                {
                    for (j = 0; j < 3u; ++j)
                    {
                        w_u32(packet + 8u + 4u * j, xport_gte_read_data(12u + j));
                    }
                    xport_gte_execute(0x180001u);
                    xport_gte_execute(0x168002Eu);
                    depth = xport_gte_read_data(7u);
                    if (depth)
                    {
                        w_u32(packet + 20u, xport_gte_read_data(14u));
                        d03_packet(packet, table, bias, depth);
                        w_u32(packet + 4u, xport_gte_read_data(22u));
                        packet += 24u;
                    }
                }
            }
        }
    next:
        ++start;
        if (start == 2u)
            start = 3u;
    } while (start < 5u);
    return packet;
}

static uint32 d03_copy_rotation(uint32 destination, uint32 source)
{
    uint32 first = r_u32(source), second = r_u32(source + 4);
    uint32 third = r_u32(source + 8), fourth = r_u32(source + 12);
    w_u32(destination, first);
    w_u32(destination + 4, second);
    w_u32(destination + 8, third);
    w_u32(destination + 12, fourth);
    uint32 tail = (uint32)r_s16(source + 16);
    w_u16(destination + 16, tail);
    return tail;
}

// FUNCTION_MARKER sub_80026BC4
uint32 sub_80026BC4(uint32 object)
{
    uint32 result = r_u32(0x800A56C8);
    if (!result)
        return result;
    sint32 force = r_s32(object + 484), speed = r_s32(object + 472);
    sint32 velocity = ((force >> 31) | 1) * (speed >> 10);
    if (r_u32(object + 580) & 0x1000000)
        velocity = (sint32)((uint32)velocity + 253);
    if ((!r_u32(0x800A8B30) && !r_s16(0x800A967C)) || r_u32(0x800A9760))
    {
        uint32 angle = (uint32)r_s16(object + 566);
        sint32 direction = ((sint32)game_cosine[angle & 4095] >> 15) | 1;
        uint32 rotation = r_u16(object + 558);
        w_u16(object + 558, (rotation + (uint32)direction * (uint32)velocity) & 4095);
        speed = r_s32(object + 472);
        force = r_s32(object + 484);
        if (speed < force)
        {
            velocity = force >> 10;
            if (velocity < 0)
                velocity = -velocity;
        }
        angle = (uint32)r_s16(object + 564);
        direction = ((sint32)game_cosine[angle & 4095] >> 15) | 1;
        rotation = r_u16(object + 556);
        w_u16(object + 556, (rotation + (uint32)direction * (uint32)velocity) & 4095);
    }
    uint32 first = r_u32(object + 36), second = r_u32(object + 40);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    first = r_u32(object + 44);
    second = r_u32(object + 48);
    uint32 third = r_u32(object + 52);
    xport_gte_write_control(2, first);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, third);
    first = r_u32(object + 20);
    second = r_u32(object + 24);
    third = r_u32(object + 28);
    xport_gte_write_control(5, first);
    xport_gte_write_control(6, second);
    xport_gte_write_control(7, third);
    for (uint32 i = 0; i < 4; ++i)
    {
        SHORT_POINT wheel = wheel_offsets[i];
        sint32 limit = wheel.pad;
        if (wheel_travel[i] > limit)
            wheel_travel[i] = (sint16)limit;
        if (wheel_travel[i] < -limit)
            wheel_travel[i] = (sint16)-limit;
        wheel.y = (sint16)(wheel.y + wheel_travel[i]);
        transform_next_point(&wheel, object + 256 + 36 * i);
    }
    uint32 steering = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        uint32 p = object + 256 + 72 * i, q = object + 292 + 72 * i;
        make_pitch_yaw_rotation(r_u16(object + 556 + 2 * i) & 4095, steering, p + 16);
        apply_loaded_rotation(p + 16, p + 16);
        d03_copy_rotation(q + 16, p + 16);
        steering = r_u16(object + 562);
    }
    if (r_u32(object + 504))
    {
        w_u32(object + 8, (r_u32(object + 8) & 0xFFFF0FFF) | 0x6000);
        SHORT_POINT offset = {{70, -25, 315, 0}};
        transform_next_point(&offset, object + 400);
        offset.x = -70;
        transform_next_point(&offset, object + 436);
        d03_copy_rotation(object + 416, object + 36);
        result = d03_copy_rotation(object + 452, object + 36);
    }
    else
    {
        result = (r_u32(object + 8) & 0xFFFF0FFF) | 0x4000;
        w_u32(object + 8, result);
    }
    return result;
}

uint32 collide_map_model(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002D348u, "1.EXE");
    ACTOR *object = left->actor, *other = right->actor;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(272u), polygon = scratch, corners = scratch + 64u, contacts = scratch + 96u, velocity = scratch + 200u, extra = scratch + 224u;
    uint32 bound = sub_8002B6A8(other) + sub_8002B6A8(object), dy = other->draw.position[1] - object->draw.position[1], result, old_flags = r_u16(0x800A8704u), old_code = r_u16(0x800A8706u), x = object->draw.position[0], z = object->draw.position[2], mode, i, bounce = 0u;
    if ((int32)dy < 0)
        dy = 0u - dy;
    result = (int32)bound < (int32)dy;
    if (result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    rotate_symmetric_corners(other, collision_shape(collision_shape_id(other->draw.model)), corners);
    mode = left->category;
    if (mode)
    {
        w_u16(contacts + 96u, 0u);
        w_u16(contacts + 98u, 0u);
        rotate_collision_corners(object, collision_shape(collision_shape_id(object->draw.model)), polygon);
        draft_call_adapter(0x80029D44u, polygon);
        for (i = 0; i < 3u; ++i)
        {
            xport_gte_write_control(2u * i, (uint32)((int16)r_u16(polygon + 8u + 2u * i) - (int16)r_u16(polygon + 2u * i)));
            xport_gte_write_data(9u + i, r_u32(extra + 4u * i));
        }
        draft_gte_command_adapter(0x170000Cu);
        for (i = 0; i < 3u; ++i)
            w_u32(extra + 4u * i, xport_gte_read_data(25u + i));
        sub_8002B93C(contacts, left->previous, object->draw.position, other->draw.position, polygon, corners);
        result = (uint32)(int32)(int16)r_u16(contacts + 98u);
    }
    else
    {
        w_u16(0x800A8706u, 0u);
        sub_8002B93C(0x800A86A4u, object + 244u, object->draw.position, other->draw.position, object + 160u, corners);
        result = (uint32)(int32)(int16)r_u16(0x800A8706u);
    }
    if (result)
    {
        draft_call_adapter(r_u32(r_u32(object + 16u) + 4u), object, velocity);
        draft_call_adapter(r_u32(r_u32(other + 16u) + 24u), other, velocity);
        other->trigger = 11u;
        if (right->category == 7u)
        {
            if (vector_length(r_u32(velocity), r_u32(velocity + 8u)) <= 0x3BFFFFu || right->size == 1u)
            {
                bounce = 1u;
                w_u32(velocity, 0u - (uint32)((int32)r_u32(velocity) >> 1));
                w_u32(velocity + 8u, 0u - (uint32)((int32)r_u32(velocity + 8u) >> 1));
            }
            if (r_u32(0x800A9760u))
                bounce = 0u;
            result = mode < 2u;
            if (mode == 1u)
            {
                if (bounce)
                    result = sub_8002B224(object, 0u, r_u16(contacts + 96u), velocity, extra, 0x8002E0B4u);
            }
            else
            {
                result = mode >= 2u ? 1u : 2u;
                if (mode == 2u)
                {
                    w_u8(object + 88u, 1u);
                    w_u16(object + 114u, (uint16)((3u * (frame_ticks << 8)) >> 7));
                    result = 0u - (uint32)(int32)(int8)r_u8(object + 87u);
                    w_u8(object + 87u, (uint8)result);
                }
                if (bounce)
                    result = (uint32)draft_call_adapter(r_u32(r_u32(object + 16u) + 24u), object, velocity);
            }
        }
        else
        {
            uint32 moved_x = object->draw.position[0], moved_z = object->draw.position[2];
            object->draw.position[0] = x;
            object->draw.position[2] = z;
            other->draw.position[0] = other->draw.position[0] + x - moved_x;
            result = other->draw.position[2];
            other->draw.position[2] = result + z - moved_z;
        }
    }
    w_u16(0x800A8706u, (uint16)old_code);
    w_u16(0x800A8704u, (uint16)old_flags);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800784F4
uint32 sub_800784F4(uint32 text, uint32 top, uint32 baseline)
{
    uint32 native_stack_mark = draft_scratch_mark();

    PSX_RECT original, clip;
    uint32 cursor, ot, result, index = 0u, glyph, control, width, rect_height;
    int32 x = -144;
    uint32 y = baseline;
    uint32 phase = r_u32(0x800A84E0);
    if ((int32)phase >= 2048)
        w_u32(0x800A84E0u, 2048u);
    else
    {
        int32 value = (sint32)game_sine[phase & 4095];
        w_u32(0x800A8200u, (uint32)value);
        if (value >= 4001)
            w_u32(0x800A8200, 4000);
    }
    w_u32(0x800A84E0u, 1024u);
    original = current_draw_clip();
    clip = original;
    clip.y ^= 256;
    cursor = game_display.cursor;
    ot = game_display.ordering;
    queue_draw_area(ot + 580u, cursor, &clip);
    game_display.cursor = cursor + (uint32)sizeof(DR_AREA);
    draft_call_adapter(0x80077AC0u, text, 1u, 2u, 210u);
    w_u32(0x800A9D64u, 304u);
    do
    {
        glyph = r_u8(0x800BC4FCu + index);
        control = 0u;
        if (!glyph)
        {
            ++index;
            control = 1u;
        }
        if (glyph == 1u)
        {
            x = (int32)r_u8(0x800BC4FDu + index) - 160;
            index += 2u;
            control = 1u;
        }
        if (glyph == 2u)
        {
            ++index;
            control = 1u;
            width = 0 - r_u32(0x800A9D64);
            x = ((int32)(width + (width >> 31)) >> 1) + 16;
        }
        if (glyph == 3u)
        {
            x = 144 - (int32)r_u8(0x800BC4FDu + index);
            index += 2u;
            control = 1u;
        }
        if (glyph == 32u)
        {
            ++index;
            control = 1u;
            x += (int32)r_u8(r_u32(0x800A5F68u) + 162);
        }
        if (glyph == 10u)
        {
            y += 13u;
            ++index;
            x = -144;
            control = 1u;
        }
        if (!control)
        {
            w_u32(0x800A9A70u, 0u);
            sub_800782D8(glyph, (uint32)x, y, 150u, 0u);
            ++index;
            x += r_u8(r_u32(0x800A5F68u) + 5u * glyph + 2u);
        }
    } while (glyph);
    w_u32(0x800A8664u, 218u);
    clip.w = 304;
    width = 0u - r_u32(0x800A9D64);
    cursor = game_display.cursor;
    clip.x = (sint16)(((sint32)(width + (width >> 31)) >> 1) + 160);
    rect_height = r_u16(0x800A9D68);
    clip.y = (sint16)((uint16)(original.y ^ 256) + top + 136u);
    clip.h = (sint16)(rect_height - 20u);
    ot = game_display.ordering;
    result = queue_draw_area(ot + 600u, cursor, &clip);
    game_display.cursor = cursor + (uint32)sizeof(DR_AREA);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static int32 d03_mul(int32 a, int32 b)
{
    return (int32)((uint32)a * (uint32)b);
}

// Preserve ADDU and SUBU results before signed branches and shifts
static int32 d03_add(int32 first, int32 second)
{
    return (int32)((uint32)first + (uint32)second);
}

static int32 d03_sub(int32 first, int32 second)
{
    return (int32)((uint32)first - (uint32)second);
}

static int32 d03_abs(int32 value)
{
    return value < 0 ? (int32)(0u - (uint32)value) : value;
}

static int32 d03_clamp(int32 value, int32 limit)
{
    if (value > limit)
        value = limit;
    if (value < d03_sub(0, limit))
        value = d03_sub(0, limit);
    return value;
}

// FUNCTION_MARKER sub_80025924
uint32 sub_80025924(uint32 object)
{
    const COLLISION_SHAPE *model;
    uint32 native_stack_mark = draft_scratch_mark();

    int32 tick = (sint32)(frame_ticks << 16), step;
    int32 speed = (int32)r_u32(object + 472u), quarter = speed >> 2, steer = 0, pitch = 0, roll = 0;
    int32 cos_heading, sin_heading, cos_steer, sin_steer, sin_front, sin_rear, slope, energy, front_load, rear_load, transfer, front_total, rear_total;
    int32 front_drag, rear_drag, front_lateral, rear_lateral, front_limit, rear_limit, front_brake = 0, rear_brake = 0, fx = 0, fz = 0, rx = 0, rz = 0;
    int32 damping, coefficient, front_grip, rear_grip, old_x, old_z, value, x, z, y, yaw, angle;
    uint32 kind = r_u8(object + 67u), heading, terrain, i, result;
    if (kind < 4u)
        steer = (int16)r_u16(object + 562u);
    step = d03_div((uint32)tick, (uint32)(r_s32(0x800A56C0u) / 5));
    heading = r_u16(object + 560u);
    cos_heading = 16 * (sint32)game_cosine[heading & 4095];
    sin_heading = 16 * (sint32)game_sine[heading & 4095];
    cos_steer = 16 * (sint32)game_cosine[(heading + (uint32)steer) & 4095];
    sin_steer = 16 * (sint32)game_sine[(heading + (uint32)steer) & 4095];
    sin_front = (sint32)game_sine[r_u16(object + 564u) & 4095];
    sin_rear = (sint32)game_sine[r_u16(object + 566u) & 4095];
    if ((!kind || kind == 3u || kind == 6u || kind == 12u || kind == 9u) && !r_u8(object + 154u))
    {
        pitch = (int16)r_u16(object + 80u);
        roll = (int16)r_u16(object + 84u);
        if (d03_abs(pitch) >= 64)
            pitch = pitch < 0 ? -64 : 64;
        if (d03_abs(roll) >= 64)
            roll = roll < 0 ? -64 : 64;
    }
    old_x = r_s32(object + 476u);
    old_z = r_s32(object + 480u);
    draft_call_adapter(0x80024B28u, object);
    slope = d03_mul((sint32)game_cosine[(uint32)pitch & 4095] >> 4, (sint32)game_cosine[(uint32)roll & 4095] >> 4);
    speed = r_s32(object + 472u);
    energy = d03_mul(d03_mul(589, speed >> 8) >> 16, speed >> 8) >> 1;
    front_load = r_s32(object + 524u);
    value = r_s32(object + 508u);
    front_load = d03_div((uint32)d03_mul(energy, front_load), (uint32)value);
    rear_load = d03_div((uint32)d03_mul(energy, (int32)r_u32(object + 528u)), (uint32)value);
    model = scaled_collision_shape(collision_shape_id(r_u16(object + 32u)));
    transfer = d03_div((uint32)d03_mul((int16)model->height >> 1, (int32)r_u32(object + 536u)), (uint32)value);
    front_total = d03_add(d03_div((uint32)d03_mul(d03_mul(slope >> 8, 2511), r_s32(object + 524u)), (uint32)value), d03_add(transfer, rear_load));
    rear_total = d03_add(d03_div((uint32)d03_mul(d03_mul(slope >> 8, 2511), r_s32(object + 528u)), (uint32)value), d03_sub(front_load, transfer));
    value = r_s32(object + 504u);
    terrain = r_u32(0x800A575Cu);
    front_drag = d03_add(d03_mul(15, front_total >> 8), value);
    rear_drag = d03_add(d03_mul(15, rear_total >> 8), value);
    value = r_u32(0x800A9760u) ? 1 : (int16)equipped_tires();
    w_u32(0x800A5698u, (uint32)value);
    for (i = 0; i < 4u; ++i)
    {
        uint32 byte = r_u8(0x800A6BA0u + i);
        if (byte < 10u)
            terrain = (terrain & ~(255u << (8u * i))) | (byte << (8u * i));
    }
    if ((int16)r_u16(object + 594u) <= 0 || r_s32(object + 472u) < 16385)
    {
        front_grip = (int32)(r_u32(0x800A56E0u + 4u * (terrain & 255u)) + r_u32(0x800A56E0u + 4u * ((terrain >> 8) & 255u))) >> 1;
        rear_grip = (int32)(r_u32(0x800A56E0u + 4u * ((terrain >> 16) & 255u)) + r_u32(0x800A56E0u + 4u * (terrain >> 24))) >> 1;
    }
    else
    {
        int32 a = r_u8(object + 584u) ? 8192 : (int32)r_u32(0x800A56E0u + 4u * (terrain & 255u));
        int32 b = r_u8(object + 585u) ? 8192 : (int32)r_u32(0x800A56E0u + 4u * ((terrain >> 8) & 255u));
        int32 c = r_u8(object + 586u) ? 8192 : (int32)r_u32(0x800A56E0u + 4u * ((terrain >> 16) & 255u));
        int32 d = r_u8(object + 587u) ? 8192 : (int32)r_u32(0x800A56E0u + 4u * (terrain >> 24));
        front_grip = d03_add(a, b) / 2;
        rear_grip = d03_add(c, d) / 2;
    }
    coefficient = (int32)r_u32(0x800A56D4u + 4u * r_u32(0x800A5698u)) >> 8;
    damping = d03_mul(d03_mul(rear_grip >> 8, coefficient) >> 8, rear_total >> 8);
    rear_lateral = d03_mul(sin_rear >> 4, damping >> 8);
    rear_limit = d03_abs(d03_mul((sint32)game_cosine[r_u16(object + 566u) & 4095] >> 4, damping >> 8));
    value = d03_mul(d03_mul(front_grip >> 8, coefficient) >> 8, front_total >> 8) >> 8;
    front_lateral = d03_mul(sin_front >> 4, value);
    front_limit = d03_abs(d03_mul((sint32)game_cosine[r_u16(object + 564u) & 4095] >> 4, value));
    if ((int16)r_u16(object + 594u) <= 0)
    {
        w_u16(object + 594u, 0u);
        for (i = 4; i != 0; --i)
            w_u8(object + 583u + i, 0);
    }
    else
        w_u16(object + 594u, r_u16(object + 594u) - (uint16)frame_ticks);
    if ((sint32)game_cosine[r_u16(object + 564u) & 4095] >= 0)
        front_drag = d03_sub(0, front_drag);
    if ((sint32)game_cosine[r_u16(object + 566u) & 4095] >= 0)
        rear_drag = d03_sub(0, rear_drag);
    if (!r_u32(object + 504u))
    {
        int32 distribution = (int32)r_u32(object + 548u);
        value = d03_add(d03_mul(d03_mul(2511, slope >> 8) >> 8, game_sine[(uint32)pitch & 4095] >> 4), r_s32(object + 484u)) >> 8;
        front_brake = d03_mul(distribution >> 8, value);
        rear_brake = d03_mul(d03_sub(65536, distribution) >> 8, value);
        if (d03_abs(front_brake) < 3000)
            front_brake = 0;
        if (d03_abs(rear_brake) < 3000)
            rear_brake = 0;
    }
    front_brake = d03_clamp(front_brake, front_limit);
    rear_brake = d03_clamp(rear_brake, rear_limit);
    if (r_u8(object + 67u) == 15)
    {
        front_brake = 0;
        front_lateral = 0;
        front_drag = 0;
        rear_brake = 0;
        rear_lateral = 0;
        rear_drag = 0;
    }
    if (r_s32(object + 472u) <= 0x3FFFF)
    {
        rear_lateral = d03_mul(quarter >> 8, rear_lateral >> 8);
        front_lateral = d03_mul(quarter >> 8, front_lateral >> 8);
        front_drag = d03_mul(quarter >> 8, front_drag >> 8);
        rear_drag = d03_mul(quarter >> 8, rear_drag >> 8);
    }
    if (r_u16(object + 592u))
    {
        front_brake = 0;
        rear_brake = 0;
        w_u32(object + 520u, !r_u32(object + 504u) && (int32)r_u16(object + 32u) == scene_model_id(13) ? 32u * (uint32)(int32)(int16)r_u16(object + 562u) : 0u);
        if (r_u16(0x800A6C04u))
        {
            uint32 sound;
            speed = r_s32(object + 472u);
            sound = speed > 1820400 ? 25u : speed > 1456320 ? 23u : speed > 910200 ? 48u : 0u;
            if (sound)
                sound_play(sound, 2048u, 128u, NULL);
            sub_80023C20(object, 0x800A6BA4u, (uint32)old_x, (uint32)old_z, 0x4000u, 4096u);
        }
        if (r_u16(0x800A8704u))
            sub_800245AC(object, 0x800A86A4u, (uint32)old_x, (uint32)old_z, 0x4000u, 0x1000u);
        if (r_u16(0x800A6C04u) || r_u16(0x800A8704u))
        {
            value = d03_mul((int32)(0x10000u - impact_scale) >> 8, (int32)r_u32(object + 472u) >> 8);
            w_u16(object + 574u, 0u);
            w_u16(object + 572u, (uint16)((uint32)value >> 16));
        }
    }
    else
    {
        rx = d03_add(d03_mul(rear_lateral >> 8, cos_steer >> 8), d03_mul(d03_add(rear_brake, rear_drag) >> 8, sin_steer >> 8));
        rz = d03_sub(d03_mul(d03_add(rear_brake, rear_drag) >> 8, cos_steer >> 8), d03_mul(rear_lateral >> 8, sin_steer >> 8));
        fx = d03_add(d03_mul(front_lateral >> 8, cos_heading >> 8), d03_mul(d03_add(front_brake, front_drag) >> 8, sin_heading >> 8));
        fz = d03_sub(d03_mul(d03_add(front_brake, front_drag) >> 8, cos_heading >> 8), d03_mul(front_lateral >> 8, sin_heading >> 8));
        w_u32(object + 476u, r_u32(object + 476u) + (uint32)d03_mul(d03_add(rx, fx) >> 8, step >> 8));
        w_u32(object + 480u, r_u32(object + 480u) + (uint32)d03_mul(d03_add(rz, fz) >> 8, step >> 8));
    }
    if ((int32)r_u32(object + 472u) >= 0x4000 || d03_add(d03_abs(rear_drag), d03_abs(front_drag)) < d03_add(d03_abs(front_brake), d03_abs(rear_brake)))
    {
        value = d03_sub(d03_mul(d03_sub(d03_mul(rx >> 8, cos_heading >> 8), d03_mul(rz >> 8, sin_heading >> 8)), r_s32(object + 524u)), d03_mul(d03_sub(d03_mul(fx >> 8, cos_heading >> 8), d03_mul(fz >> 8, sin_heading >> 8)), r_s32(object + 528u)));
        yaw = d03_mul(d03_div((uint32)value, r_u32(object + 512u)) >> 8, step >> 8) >> 1;
        yaw = d03_add(yaw, r_s32(object + 520u));
        w_u32(object + 520u, (uint32)yaw);
        if (!r_u32(object + 484u) && !r_u32(object + 504u))
        {
            if (yaw > 20000)
                w_u32(object + 520u, 20000u);
            if (yaw < -20000)
                w_u32(object + 520u, (uint32)-20000);
        }
    }
    else
    {
        w_u32(object + 520u, !r_u32(object + 504u) && (int32)r_u16(object + 32u) == scene_model_id(13) ? 32u * (uint32)(int32)(int16)r_u16(object + 562u) : 0u);
        w_u32(object + 476u, 0u);
        w_u32(object + 480u, 0u);
    }
    angle = d03_add(d03_mul(r_s32(object + 520u) >> 8, step >> 8), r_s32(object + 516u));
    w_u32(object + 516u, (uint32)angle);
    if (angle > 205886)
        w_u32(object + 516u, (uint32)d03_sub(angle, 411775));
    angle = (int32)r_u32(object + 516u);
    if (angle < -205887)
        w_u32(object + 516u, (uint32)d03_add(angle, 411775));
    value = d03_div((uint32)d03_mul((int32)r_u32(object + 520u), (int32)r_u32(object + 524u)), 136u) >> 8;
    x = d03_add(d03_mul(value, cos_heading >> 8), r_s32(object + 476u)) >> 8;
    z = d03_sub(r_s32(object + 480u), d03_mul(value, sin_heading >> 8)) >> 8;
    w_u16(object + 560u, (uint16)((163u * r_u32(object + 516u)) >> 14));
    w_u16(object + 568u, (uint16)vector_bearing((uint32)x, (uint32)z));
    if (!x && !z)
        w_u16(object + 568u, r_u16(object + 560u));
    value = d03_div((uint32)d03_mul((int32)r_u32(object + 520u), (int32)r_u32(object + 528u)), 136u) >> 8;
    x = d03_sub(r_s32(object + 476u), d03_mul(value, cos_heading >> 8)) >> 8;
    z = d03_add(d03_mul(value, sin_heading >> 8), r_s32(object + 480u)) >> 8;
    w_u16(object + 570u, (uint16)vector_bearing((uint32)x, (uint32)z));
    if (!x && !z)
        w_u16(object + 570u, r_u16(object + 560u));
    w_u16(object + 564u, r_u16(object + 560u) - r_u16(object + 570u));
    w_u16(object + 566u, r_u16(object + 560u) - r_u16(object + 568u) + (uint16)steer);
    w_u32(object + 472u, vector_length((uint32)((int32)r_u32(object + 476u) >> 8), (uint32)((int32)r_u32(object + 480u) >> 8)) << 8);
    w_u32(object + 496u, r_u32(object + 480u));
    w_u32(object + 488u, r_u32(object + 476u));
    z = (int32)r_u32(object + 496u) >> 8;
    w_u32(object + 496u, (uint32)d03_mul(z, (sint32)game_cosine[(uint32)pitch & 4095] >> 4));
    y = d03_mul(z, (sint32)game_sine[(uint32)pitch & 4095] >> 4);
    w_u32(object + 492u, (uint32)y);
    x = (int32)r_u32(object + 488u) >> 8;
    w_u32(object + 488u, (uint32)d03_sub(d03_mul(x, (sint32)game_cosine[(uint32)roll & 4095] >> 4), d03_mul(y >> 8, (sint32)game_sine[(uint32)roll & 4095] >> 4)));
    w_u32(object + 492u, (uint32)d03_add(d03_mul(x, (sint32)game_sine[(uint32)roll & 4095] >> 4), d03_mul(y >> 8, (sint32)game_cosine[(uint32)roll & 4095] >> 4)));
    x = ((int32)(r_u32(object + 476u) - (uint32)old_x)) >> 8;
    z = ((int32)(r_u32(object + 480u) - (uint32)old_z)) >> 8;
    w_u32(object + 532u, (uint32)d03_sub(d03_mul(x, cos_heading >> 8), d03_mul(z, sin_heading >> 8)));
    w_u32(object + 536u, 4u * (uint32)d03_add(d03_mul(x, sin_heading >> 8), d03_mul(z, cos_heading >> 8)));
    w_u32(object + 232u, r_u32(object + 232u) - (uint32)(d03_mul(27, d03_mul((int32)r_u32(object + 488u) >> 8, step >> 8)) >> 16));
    w_u32(object + 240u, r_u32(object + 240u) - (uint32)(d03_mul(d03_mul(27, (int32)r_u32(object + 496u) >> 8), step >> 8) >> 16));
    if ((int32)r_u32(object + 472u) > 99999)
        result = r_u16(object + 570u);
    else
    {
        w_u32(object + 536u, (uint32)d03_mul(quarter >> 10, (int32)r_u32(object + 536u) >> 8));
        w_u32(object + 532u, (uint32)d03_mul(quarter >> 10, (int32)r_u32(object + 532u) >> 8));
        w_u16(0x800A632Cu, r_u16(object + 560u));
        result = r_u32(object + 504u);
        if (!result)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        result = r_u16(object + 560u);
    }
    w_u16(0x800A632Cu, (uint16)result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}
