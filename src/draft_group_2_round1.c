#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "segment_collision.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "object_heap.h"
#include "map_window.h"
#include "map_objects.h"
#include "ambient_spawn.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

/* FUNCTION_MARKER: sub_80056364 */
uint32 sub_80056364(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result;
    draft_call_adapter(0x8005792Cu, a1);
    w_u32(a1 + 80u, 4u);
    result = r_u8(a1 + 14u) & 0xF5u;
    w_u32(a1, 0x80056288u);
    w_u8(a1 + 14u, (uint8)result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80071DC8 */
uint32 sub_80071DC8(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 index, text;
    if (r_u32(0x800A6464u) == 1u || r_u32(0x800A6464u) == 5u)
    {
        index = r_u8(0x80092140u + a1);
        text = r_u32(0x8009218Cu + 4u * index);
        if (index == 4u)
            return draft_scratch_result(native_stack_mark, (uint64)(0u));
    }
    else
    {
        index = r_u8(0x80092160u + a1);
        text = r_u32(0x80092180u + 4u * index);
        if (index == 3u)
            return draft_scratch_result(native_stack_mark, (uint64)(0u));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(sub_80071B4C(text)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80070A0C */
uint32 sub_80070A0C(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 address;
    // Native save actions bypass card management
    if (a1 == 259)
        return draft_scratch_result(native_stack_mark, 1);
    if (a1 == 256u)
        return draft_scratch_result(native_stack_mark, (uint64)((sint16)controller_kind() == 2));
    if (a1 == 261u)
        return draft_scratch_result(native_stack_mark, (uint64)((sint16)controller_kind() != -1));
    if (a1 == 257u)
        address = 0x800A905Cu;
    else if (a1 == 258u)
        address = 0x800A905Eu;
    else if (a1 == 260u)
        address = 0x800A9068u;
    else if (a1 >= 262u && a1 <= 264u)
        address = 0x800A906Au + 2u * (a1 - 262u);
    else if (a1 >= 267u && a1 <= 276u)
        address = 0x800A9070u + 2u * (a1 - 267u);
    else
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int32)(int16)r_u16(address)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8005EB2C */
uint32 sub_8005EB2C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = (uint32)(int32)(int16)r_u16(0x800A997Cu), temporary, first, second, third;
    if (result)
    {
        temporary = draft_scratch_adapter(40u);
        w_u16(temporary + 4u, 4u);
        w_u16(temporary + 6u, 2u);
        w_u16(temporary, r_u16(0x800A9974u));
        w_u16(temporary + 2u, (uint16)(r_u16(0x800A9976u) + ((game_display.active != 0u) << 8)));
        draft_call_adapter(0x80080294u, temporary, temporary + 8u);
        first = r_u16(temporary + 10u) & 0x7EFEu;
        third = r_u32(temporary + 16u) & 0x7EFEu;
        second = r_u32(temporary + 12u) & 0x7EFEu;
        result = 0x7EFEu;
        if (first == result && second == first)
        {
            result = 1u;
            if (third == second)
            {
                w_u16(0x800A997Eu, 1u);
                return draft_scratch_result(native_stack_mark, (uint64)(result));
            }
        }
        w_u16(0x800A997Eu, 0u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80029D44 */
uint32 sub_80029D44(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 index, cursor = a1, result;
    for (index = 0u; index < 3u; ++index)
    {
        int32 y0 = (int16)r_u16(cursor + 2u), y1 = (int16)r_u16(cursor + 10u);
        w_u16(cursor + 32u, (uint16)(((int16)r_u16(cursor + 8u) + (int16)r_u16(cursor)) >> 1));
        result = (uint32)(int32)(int16)r_u16(cursor + 12u);
        y1 += y0;
        y0 = (int16)r_u16(cursor + 4u);
        w_u16(cursor + 34u, (uint16)(y1 >> 1));
        w_u16(cursor + 36u, (uint16)(((int32)result + y0) >> 1));
        cursor += 8u;
    }
    {
        int32 y1 = (int16)r_u16(a1 + 26u), y0 = (int16)r_u16(a1 + 2u), z0, z1;
        w_u16(a1 + 56u, (uint16)(((int16)r_u16(a1) + (int16)r_u16(a1 + 24u)) >> 1));
        z0 = (int16)r_u16(a1 + 4u);
        y0 += y1;
        z1 = (int16)r_u16(a1 + 28u);
        w_u16(a1 + 58u, (uint16)(y0 >> 1));
        result = (uint32)((z0 + z1) >> 1);
        w_u16(a1 + 60u, (uint16)result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_800494F4 */
uint32 sub_800494F4(uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ROAD_NODE *record;
    uint32 displacement = r_u8(a1 + 197u) == 22u ? 0u : 160u * (uint32)mission_data.lane_sign, angle, result, cosine, sine;
    record = route_node((uint32)(int32)(int16)a2);
    angle = r_u16(a1 + 180u) & 0xFFFu;
    cosine = (uint32)game_cosine[angle];
    sine = (uint32)game_sine[angle];
    w_u32(a1 + 92u, ((record->position & 0x3FFu) << 9) + (uint32)((int32)(displacement * cosine - 466u * sine) >> 12));
    record = route_node((uint32)(int32)(int16)a2);
    angle = r_u16(a1 + 180u) & 0xFFFu;
    result = 466u * (uint32)game_cosine[angle];
    w_u32(a1 + 96u, (((record->position >> 10) & 0x3FFu) << 9) + (uint32)((int32)((0u - displacement) * (uint32)game_sine[angle] - result) >> 12));
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8004D04C */
uint32 sub_8004D04C(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    if (send_result_message(a1))
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    if (mission_actor_cancelled(a1))
    {
        if (r_u8(a1 + 67u) && mission_actor(mission_targets.primary) == a1)
            reset_objectives();
        a1->trail_emitter = NULL;
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    }
    if ((sint16)mission_actor(r_s16(a1 + 164u))->health <= 0 || r_u8(a1 + 198u) == 11u)
    {
        w_u8(a1 + 198u, 8u);
        if (draft_call_adapter(0x80045EB0u, a1))
        {
            a1->trail_emitter = NULL;
            return draft_scratch_result(native_stack_mark, (uint64)(1u));
        }
    }
    if (r_u8(a1 + 67u) && !r_u32(0x800A9760u))
    {
        if (r_u16(a1 + 70u) == 1u)
            track_primary_objective(a1);
        else
            track_secondary_objective(a1);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

void build_collision_outline(uint32 object, uint32 output, uint32 index)
{
    FUNCTION_MARKER(0x80029DDCu, "1.EXE");
    uint32 component;
    rotate_collision_corners(object, collision_shape((uint32)(sint32)(sint16)index), output);
    sub_80029D44(output);
    for (component = 0u; component < 3u; ++component)
    {
        xport_gte_write_control(2u * component, (uint32)((int16)r_u16(output + 8u + 2u * component) - (int16)r_u16(output + 2u * component)));
    }
    xport_gte_write_data(11u, (uint32)((int16)r_u16(output + 20u) - (int16)r_u16(output + 4u)));
    xport_gte_write_data(9u, (uint32)((int16)r_u16(output + 16u) - (int16)r_u16(output)));
    xport_gte_write_data(10u, (uint32)((int16)r_u16(output + 18u) - (int16)r_u16(output + 2u)));
    draft_gte_command_adapter(0x170000Cu);
}

/* FUNCTION_MARKER: sub_8006FB78 */
uint32 sub_8006FB78(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 mode = r_u32(0x800A645Cu), result = r_u32(0x80091EDCu + 12u * mode), remaining, offset;
    if (result)
        result = (uint32)draft_call_adapter(result);
    remaining = r_u32(0x800A75C4u);
    offset = 4u * remaining;
    while ((int32)remaining > 0)
    {
        uint32 table, callback;
        offset -= 4u;
        --remaining;
        table = r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu));
        if (sub_80070A0C(r_u32(table + 4u * offset)))
        {
            callback = r_u32(r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu)) + 4u * (offset + 1u));
            if (callback)
                draft_call_adapter(callback, remaining);
        }
        result = r_u32(0x800A6460u);
        if (remaining == result)
        {
            result = r_u32(r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu)) + 4u * (offset + 2u));
            if (result)
                result = (uint32)draft_call_adapter(result, remaining);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8006F338 */
uint32 sub_8006F338(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    const uint32 masks[10] = {4096u, 0xFFFF8000u, 8192u, 16384u, 4u, 1u, 8u, 2u, 32u, 128u};
    uint32 bits = 0u, i;
    for (i = 0u; i < 10u; ++i)
        bits |= (uint32)(int32)(int16)controller_pressed(masks[i]);
    for (i = 0u; i < 20u; ++i)
    {
        uint32 progress = 0x800A7568u + 2u * i, completed = 0x800A905Cu + 2u * i, sequence = r_u32(0x80091728u + 4u * i);
        if (r_u16(completed) == 1u)
            continue;
        if (bits & (uint32)(int32)(int16)r_u16(sequence + 2u * (uint32)(int32)(int16)r_u16(progress)))
        {
            w_u16(progress, (uint16)(r_u16(progress) + 1u));
            w_u16(0x800A7590u + 2u * i, 300u);
            if (!r_u16(sequence + 2u * (uint32)(int32)(int16)r_u16(progress)))
            {
                w_u16(completed, 1u);
                sound_play(47u, 2048u, 255u, NULL);
            }
        }
        else if (r_u16(progress) && bits)
            w_u16(progress, 0u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(80u));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80049AC0 */
uint32 sub_80049AC0(uint32 a1, uint32 a2)
{
    const COLLISION_SHAPE *model;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 object = r_u32(a1), temporary, pass;
    if (r_u8(object + 197u) == 22u)
    {
        if (segment_clear_path(object + 20u, a1 + 12u, 0u) << 16)
            return draft_scratch_result(native_stack_mark, (uint64)(2u * (sub_800498D4(r_u32(a1), (uint32)(int32)(int16)a2) == 0u)));
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    }
    temporary = draft_scratch_adapter(24u);
    for (pass = 0u; pass < 2u; ++pass)
    {
        uint32 x, y, z;
        w_u16(temporary + 18, 0);
        model = collision_shape(collision_shape_id(r_u16(r_u32(a1) + 32u)));
        if (!pass)
            w_u16(temporary + 16u, (uint16)((19 * (model->corners[0].x + model->corners[3].x)) / 40));
        else
            w_u16(temporary + 16u, (uint16)((19 * (model->corners[1].x + model->corners[2].x)) / 40));
        model = collision_shape(collision_shape_id(r_u16(r_u32(a1) + 32u)));
        if (!pass)
            w_u16(temporary + 20u, (uint16)((19 * (model->corners[0].z + model->corners[3].z)) / 40));
        else
            w_u16(temporary + 20u, (uint16)((19 * (model->corners[1].z + model->corners[2].z)) / 40));
        object = r_u32(a1);
        x = r_u32(object + 20u);
        y = r_u32(object + 24u);
        z = r_u32(object + 28u);
        w_u32(temporary, x);
        w_u32(temporary + 4u, y);
        w_u32(temporary + 8u, z);
        transform_add_offset(r_u32(a1) + 36u, temporary, temporary + 16u);
        if (!(segment_clear_path(temporary, a1 + 12u, 0u) << 16))
            return draft_scratch_result(native_stack_mark, (uint64)(1u));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(2u * (sub_800498D4(r_u32(a1), (uint32)(int32)(int16)a2) == 0u)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_800442FC */
uint32 sub_800442FC(uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = sub_80077AC0(a4, 1u, 1u, 287u), cursor = 0u;
    int32 origin_x = (int16)a5, y = (int16)a6, x = origin_x - 144, line_x = x;
    for (;;)
    {
        uint32 ch = r_u8(0x800BC4FCu + cursor), glyph = ch;
        if (!ch)
        {
            ++cursor;
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        }
        if (ch == 1u)
        {
            ++cursor;
            result = r_u8(0x800BC4FCu + cursor);
            x = (int32)result + origin_x - 160;
            line_x = x;
        }
        else if (ch == 2u)
        {
            result = 3u;
            x = origin_x - 144;
            line_x = x;
        }
        else if (ch == 3u)
        {
            ++cursor;
            result = r_u8(0x800BC4FCu + cursor);
            x = origin_x + 144 - (int32)result;
            line_x = x;
        }
        else if (ch == 32u)
        {
            result = r_u8(a2 + 162u);
            x = (int32)((uint32)x + result);
        }
        else if (ch == 10u)
        {
            result = 10u;
            x = line_x;
            y += 13;
        }
        else
        {
            if (a1 == 1u && ch >= 48u)
                glyph -= 48u;
            draft_call_adapter(0x8004328Cu, a2, 0x54000040u, glyph, a3, (uint32)x, (uint32)y, a7);
            ch = r_u8(r_u32(0x800A5F68u) + 5u * glyph + 4u);
            if (ch != 1u && ch != 6u)
                draft_call_adapter(0x8004328Cu, a2, 0x64000040u, glyph, a3, (uint32)x + 1u, (uint32)y + 1u, a7 + 10u);
            result = r_u8(a2 + 5u * glyph + 2u);
            x = (int32)((uint32)x + result);
        }
        ++cursor;
    }

    draft_scratch_release(native_stack_mark);
}

uint32 spawn_traffic_vehicle(uint32 node, uint32 model_index)
{
    FUNCTION_MARKER(0x800570DCu, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    const ROAD_NODE *source = road_node(node);
    uint32 *record;
    uint32 next, object, model, angle, lane, temporary, value, cosine, sine;
    if (source->flags & 0x100u)
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    next = random_road_neighbor(node);
    if ((int32)next < 0)
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    const ROAD_NODE *destination = road_node(next);
    record = road_link(next, find_road_lane(node, next));
    if ((*record & 0xFFFFF000u) != 0xFFFFF000u)
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    object = create_model_actor(96u);
    w_u8(object + 34u, 8u);
    model = scene_model_id(model_index);
    w_u32(object, 0x80056AA8u);
    w_u8(object + 14u, (uint8)(r_u8(object + 14u) | 2u));
    w_u8(object + 13u, 2u);
    w_u8(object + 9u, 0u);
    w_u8(object + 14u, (uint8)(r_u8(object + 14u) | 8u));
    w_u32(object + 16u, 0x80090B6Cu);
    w_u32(object + 84u, 0u);
    w_u16(object + 10u, 0u);
    w_u16(object + 32u, (uint16)model);
    angle = vector_bearing((destination->position & 0x3FFu) - (source->position & 0x3FFu), ((destination->position >> 10) & 0x3FFu) - ((source->position >> 10) & 0x3FFu)) & 0xFFFu;
    w_u16(object + 76u, (uint16)angle);
    w_u16(object + 78u, (uint16)angle);
    lane = 608u * (uint32)mission_data.lane_sign;
    cosine = (uint32)game_cosine[angle];
    sine = (uint32)game_sine[angle];
    w_u32(object + 68u, ((source->position & 0x3FFu) << 9) + (uint32)((int32)(952u * sine + lane * cosine) >> 12));
    angle = r_u16(object + 76u) & 0xFFFu;
    cosine = (uint32)game_cosine[angle];
    sine = (uint32)game_sine[angle];
    w_u32(object + 72u, (((source->position >> 10) & 0x3FFu) << 9) + (uint32)((int32)(952u * cosine - lane * sine) >> 12));
    value = (source->position >> 12) & 0xFF00u;
    w_u32(object + 20u, r_u32(object + 68u));
    w_u32(object + 24u, 0u - value);
    w_u32(object + 28u, r_u32(object + 72u));
    temporary = draft_scratch_adapter(16u);
    value = terrain_height(object + 20u, temporary, temporary + 8u, NULL);
    const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(r_u16(object + 32u)));
    w_u32(object + 24u, 0u - value - (uint32)((int32)((uint32)(uint16)shape->height << 16) >> 17));
    sub_8005603C(object, next);
    w_u8(object + 89u, (uint8)find_road_lane(node, next));
    record = road_link(next, r_u8(object + 89u));
    *record = (*record & 0xFFFu) | ((object - object_heap_base) << 12);
    w_u16(object + 64u, (uint16)next);
    w_u16(object + 66u, (uint16)choose_traffic_turn(next, node));
    w_u8(object + 89u, (uint8)find_road_lane(r_u16(object + 64u), r_u16(object + 66u)));
    w_u16(object + 90u, 1u);
    make_scene_rotation(0u, (uint32)(int32)(int16)r_u16(object + 78u) + 2048u, 0u, object + 36u);
    value = vector_length(r_u32(object + 68u) - r_u32(object + 20u), r_u32(object + 72u) - r_u32(object + 28u));
    w_u32(object + 80u, value - 1000u);
    w_u16(object + 56u, 1u);
    w_u8(object + 8u, 255u);
    w_u16(object + 58u, 256u);
    w_u32(object + 60u, 0u);
    if (model_index == 6u)
    {
        value = game_random();
        if (!(value & 3u))
            return draft_scratch_result(native_stack_mark, (uint64)(0u));
        w_u8(object + 9u, 1u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

static uint32 draft_actor_route_distance(uint32 object)
{
    uint32 target_x = r_u32(object + 68), object_x = r_u32(object + 20);
    uint32 target_z = r_u32(object + 72), object_z = r_u32(object + 28);
    return vector_length(target_x - object_x, target_z - object_z);
}

/* FUNCTION_MARKER: sub_80056AA8 */
uint32 sub_80056AA8(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 flags = r_u8(a1 + 91);
    uint32 *record;
    uint32 state = r_u8(a1 + 90), node, other, distance, result, seed;
    w_u8(a1 + 91, flags & 0x80);
    switch (state)
    {
        case 3u:
        {
            draft_call_adapter(0x8005612Cu, a1, r_u16(a1 + 64u), r_u16(a1 + 66u));
            w_u32(a1 + 80, draft_actor_route_distance(a1));
            node = r_u16(a1 + 64);
            uint32 lane = r_u8(a1 + 88);
            record = road_link(node, lane);
            uint32 packed = *record;
            if ((packed >> 12) + object_heap_base == a1)
                *record = packed | 0xFFFFF000;
            w_u8(a1 + 90u, 2u);
            break;
        }
        case 4u:
            node = road_node(r_u16(a1 + 64u))->flags;
            if ((node & 0x300u) && (node & 15u) >= 3u)
                w_u8(a1 + 91u, (uint8)(r_u8(a1 + 91u) | 1u));
            else
            {
                uint32 lane = r_u8(a1 + 89);
                uint32 current_node = r_u16(a1 + 64), next_node = r_u16(a1 + 66);
                w_u8(a1 + 88, lane);
                w_u8(a1 + 89, find_road_lane(current_node, next_node));
                next_node = r_u16(a1 + 66);
                lane = r_u8(a1 + 89);
                record = road_link(next_node, lane);
                other = *record >> 12;
                if (other != 0xFFFFF)
                {
                    other += object_heap_base;
                    if (other == a1)
                        other = 0;
                }
                else
                    other = 0;
                w_u32(a1 + 84, other);
                next_node = r_u16(a1 + 66);
                lane = r_u8(a1 + 89);
                record = road_link(next_node, lane);
                uint32 packed = *record;
                uint32 base = object_heap_base;
                *record = (packed & 0xFFF) | ((a1 - base) << 12);
                road_node(r_u16(a1 + 64))->flags |= 0x100;
                w_u32(a1 + 80, draft_actor_route_distance(a1));
                w_u8(a1 + 90, 6);
                w_u8(a1 + 91, 0);
            }
            break;
        case 5u:
        {
            sub_8005603C(a1, r_u16(a1 + 66u));
            road_node(r_u16(a1 + 64u))->flags &= ~0x100u;
            uint32 next_node = r_u16(a1 + 66);
            node = r_u16(a1 + 64);
            w_u16(a1 + 64, next_node);
            next_node = choose_traffic_turn(r_u16(a1 + 64), node);
            uint32 target_x = r_u32(a1 + 68), object_x = r_u32(a1 + 20);
            w_u16(a1 + 66, next_node);
            uint32 target_z = r_u32(a1 + 72), object_z = r_u32(a1 + 28);
            w_u32(a1 + 80, vector_length(target_x - object_x, target_z - object_z) - 1000);
            w_u8(a1 + 90u, 1u);
            break;
        }
        case 7u:
        case 8u:
            if (r_u8(a1 + 12u) >= 4u)
            {
                uint32 countdown = r_u32(a1 + 80), step = frame_ticks;
                uint32 model = r_u16(a1 + 32);
                w_u32(a1 + 80, countdown - step);
                model = collision_shape_id(model);
                sint32 height = collision_shape(model)->height;
                queue_actor_contact(a1, (uint32)height, 1, 1, a1->draw.position);
            }
            if (r_u8(a1 + 12u))
            {
                result = r_u32(a1 + 80u);
                if ((int32)result > 0)
                    return draft_scratch_result(native_stack_mark, (uint64)(result));
            }
            return draft_scratch_result(native_stack_mark, (uint64)(sub_80056364(a1)));
        default:
            break;
    }
    if (!(r_u8(r_u32(a1 + 84u) + 14u) & 2u))
        w_u32(a1 + 84u, 0u);
    other = r_u32(a1 + 84u);
    if (other)
    {
        uint32 other_x = r_u32(other + 20), object_x = r_u32(a1 + 20);
        uint32 other_z = r_u32(other + 28), object_z = r_u32(a1 + 28);
        uint32 dx = other_x - object_x, dz = other_z - object_z;
        uint32 abs_x = (sint32)dx < 0 ? 0 - dx : dx, abs_z = (sint32)dz < 0 ? 0 - dz : dz;
        uint32 other_model = r_u16(other + 32);
        other_model = collision_shape_id(other_model);
        uint32 own_model = r_u16(a1 + 32);
        own_model = collision_shape_id(own_model);
        sint32 radius = collision_shape(other_model)->length;
        radius += collision_shape(own_model)->length;
        distance = (int32)abs_x < (int32)abs_z ? abs_z : abs_x;
        if ((radius >> 1) + 500 >= (int32)distance)
        {
            uint32 other_yaw = r_u16(other + 78), own_yaw = r_u16(a1 + 78);
            uint32 difference = (other_yaw - own_yaw) & 4095;
            uint32 bearing = vector_bearing(dx, dz);
            own_yaw = r_u16(a1 + 78);
            bearing = (bearing - own_yaw) & 4095;
            int32 signed_difference, signed_bearing;
            if (difference >= 2049u)
                difference |= 0xF000u;
            if (bearing >= 2049u)
                bearing |= 0xF000u;
            signed_difference = (int16)difference;
            signed_bearing = (int16)bearing;
            if (signed_difference < 0)
                signed_difference = -signed_difference;
            if (signed_bearing < 0)
                signed_bearing = -signed_bearing;
            if (signed_difference < 1024 && signed_bearing < 1024)
                w_u8(a1 + 91u, (uint8)(r_u8(a1 + 91u) | 1u));
            seed = game_random();
            w_u16(a1 + 92u, (uint16)(seed % 80u));
        }
    }
    sub_800563AC(a1);
    if ((int32)r_u32(a1 + 80u) < 49)
    {
        state = r_u8(a1 + 90);
        flags = r_u8(a1 + 91);
        state = r_u8(0x8001376C + state);
        w_u8(a1 + 91, flags & 0x7F);
        w_u8(a1 + 90u, (uint8)state);
    }
    if (r_u8(a1 + 91) & 1)
    {
        sint32 timer = r_s16(a1 + 92);
        if (timer)
        {
            uint32 next_timer = (uint32)timer - 1;
            w_u16(a1 + 92, next_timer);
            if (!(next_timer << 16))
            {
                seed = game_random();
                sound_play(60u, (seed & 127u) | 1024u, 0u, a1 + 20u);
                seed = game_random();
                w_u16(a1 + 92u, (uint16)(seed % 80u));
            }
        }
    }
    result = r_u8(a1 + 12u);
    return draft_scratch_result(native_stack_mark, (uint64)(result ? result : sub_80056364(a1)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8004CAD4 */
uint32 sub_8004CAD4(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    const COLLISION_SHAPE *model;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(12u), collision, distance, force = 0u, excluded = 0u, i;
    int32 tilt, roll;
    build_collision_outline(a1, 0x800A6EF8u, collision_shape_id(r_u16(a1 + 32u)));
    {
        uint32 x = r_u32(a3), y = r_u32(a3 + 4u), z = r_u32(a3 + 8u);
        w_u32(temporary, x);
        w_u32(temporary + 4u, y);
        w_u32(temporary + 8u, z);
    }
    collision = (uint32)(int32)(int16)sub_80030040(0x800A6F38u, temporary, a1 + 20u, 0x800A6EF8u);
    if (collision)
    {
        if (!r_u8(a1 + 88u))
        {
            uint32 x = r_u32(a1 + 128u), y = r_u32(a1 + 132u), z = r_u32(a1 + 136u);
            w_u32(a1 + 20u, x);
            w_u32(a1 + 24u, y);
            w_u32(a1 + 28u, z);
            draft_call_adapter(0x8004C8A8u, a1);
        }
        distance = vector_length(r_u32(a2), r_u32(a2 + 8u));
        {
            uint32 x = r_u32(a2) << 8;
            w_u32(a2 + 8u, r_u32(a2 + 8u) << 8);
            w_u32(a2, x);
        }
        distance <<= 8;
        reflect_motion(r_u32(0x800A6F38u + 12u * (collision - 1u)), r_u32(0x800A6F40u + 12u * (collision - 1u)), a2, a2 + 8u);
        if ((int32)distance > 655360)
            draft_call_adapter(0x80023228u, a1 + 20u, 0x800A6F38u, 0x800A6EF8u, 1u, distance);
        {
            uint32 z = (uint32)((int32)r_u32(a2 + 8u) >> 8);
            w_u32(a2, (uint32)((int32)r_u32(a2) >> 8));
            w_u32(a2 + 8u, z);
        }
        w_u8(a1 + 88u, r_u8(0x800A6F98u));
    }
    else
        w_u8(a1 + 88u, 0u);
    sub_8002FC90(a1, 0x800A6F38u, 0x800A6EF8u, 0u);
    if ((sub_80025874(6u, 0x800A6F38u, 0u) << 16) && !(r_u32(a1 + 208u) & 0xF0000u) && !(r_u32(a1 + 224u) & 0xF0000u) && !(r_u32(a1 + 240u) & 0xF0000u) && !(r_u32(a1 + 256u) & 0xF0000u))
    {
        draft_call_adapter(0x8004BBBCu, a1, 2u);
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    }
    sub_800283D4(a1, a4, 0x800A6F38u);
    w_u16(0x800A6EF8u, 0u);
    w_u16(0x800A6EFAu, 0u);
    w_u16(0x800A6EFCu, 0u);
    w_u16(0x800A6EFEu, 0u);
    distance = 92u * vector_length(r_u32(a2), r_u32(a2 + 8u));
    if ((int32)distance > 1560000)
        distance = 1560000;
    sub_800287B4(a1, a4, distance, 0x800A6EF8u);
    model = collision_shape(collision_shape_id(r_u16(a1 + 32u)));
    tilt = (int32)vector_bearing((uint32)(((int16)r_u16(0x800A6EFEu) + (int16)r_u16(0x800A6EFCu) - ((int16)r_u16(0x800A6EF8u) + (int16)r_u16(0x800A6EFAu))) >> 1), (uint32)(int32)(int16)model->length) - (int16)r_u16(a1 + 186u);
    model = collision_shape(collision_shape_id(r_u16(a1 + 32u)));
    roll = (int32)vector_bearing((uint32)(((int16)r_u16(0x800A6EFCu) + (int16)r_u16(0x800A6EFAu) - ((int16)r_u16(0x800A6EFEu) + (int16)r_u16(0x800A6EF8u))) >> 1), (uint32)(int32)(int16)model->width);
    make_scene_rotation((uint32)tilt, (uint32)(int32)(int16)r_u16(a1 + 182u) + 2048u, (uint32)(int32)(int16)r_u16(a1 + 184u) + (uint32)roll, a1 + 36u);
    uint8 materials[2];
    if (r_u8(a1 + 89u))
    {
        force = 3u;
        for (i = 0u; i < 2u; ++i)
        {
            materials[i] = r_u8(a1 + 90u);
            excluded |= (r_u16(a1 + 210u + 16u * i) & 15u) << i;
        }
    }
    else
    {
        int32 sine;
        uint32 bearing = vector_bearing(r_u32(a1 + 100u), r_u32(a1 + 104u));
        sine = game_sine[(r_u16(a1 + 182u) - bearing) & 0xFFFu];
        if (sine < 0)
        {
            bearing = vector_bearing(r_u32(a1 + 100u), r_u32(a1 + 104u));
            sine = -game_sine[(r_u16(a1 + 182u) - bearing) & 0xFFFu];
        }
        else
        {
            bearing = vector_bearing(r_u32(a1 + 100u), r_u32(a1 + 104u));
            sine = game_sine[(r_u16(a1 + 182u) - bearing) & 0xFFFu];
        }
        if (sine >= 2101 || r_u8(a1 + 89u) || r_u8(a1 + 199u))
            force = 3u;
        for (i = 0u; i < 2u; ++i)
        {
            materials[i] = r_u8(0x800A6F40u + i);
            excluded |= (r_u16(a1 + 210u + 16u * i) & 15u) << i;
        }
    }
    if (r_u8(a1 + 197u) == 7u)
        force = 0u;
    else
        update_wheel_tracks(a1, materials, force, excluded, 2);
    return draft_scratch_result(native_stack_mark, (uint64)(excluded ? 0u : force & 1u));

    draft_scratch_release(native_stack_mark);
}

static uint32 draft_round1_text_line(uint32 output, uint32 length, uint32 alignment, uint32 position, uint32 style, uint32 explicit_newline)
{
    uint32 line = r_u32(0x800A7BE4u), width = r_u32(0x800A9A5Cu), i;
    if (alignment == 1u)
    {
        int32 centered = (int32)(320u - width) / 2;
        w_u8(output++, 1u);
        w_u8(output++, (uint8)centered);
        if (style == 287u)
            w_u16(0x800A7A90u + 2u * line, (uint16)centered);
    }
    if (alignment == 2u)
    {
        w_u8(output++, 2u);
        if (style == 287u)
            w_u16(0x800A7A90u + 2u * line, (uint16)-104);
    }
    if (alignment == 3u)
    {
        w_u8(output++, 3u);
        w_u8(output++, (uint8)(width + (explicit_newline ? 0u : 1u)));
        if (style == 287u)
            w_u16(0x800A7A90u + 2u * line, (uint16)(304u - width));
    }
    if (alignment == 4u)
    {
        w_u8(output++, 4u);
        w_u8(output++, (uint8)position);
        if (style == 287u)
            w_u16(0x800A7A90u + 2u * line, (uint16)width);
    }
    if (style == 287u)
    {
        w_u16(0x800A7A70u + 2u * line, (uint16)(width + 1u));
        if ((int32)r_u32(0x800A8664u) < (int32)width)
            w_u32(0x800A8664u, width);
    }
    for (i = 0u; i < length; ++i)
        w_u8(output++, r_u8(0x800A9CF4u + i));
    return output;
}

/* FUNCTION_MARKER: sub_80077AC0 */
uint32 sub_80077AC0(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 output = 0x800BC4FCu, length = 0u, lines = 0u, position = 0u;
    a3 &= 255u;
    w_u32(0x800A7BE4u, 0u);
    w_u32(0x800A9A5Cu, 0u);
    w_u32(0x800A8664u, 0u);
    while (r_u8(a1))
    {
        uint32 ch = r_u8(a1), consumed;
        if (ch == 32u || ch == 160u)
        {
            w_u8(0x800A9CF4u + length++, 32u);
            w_u32(0x800A9A5Cu, r_u32(0x800A9A5Cu) + r_u8(r_u32(0x800A5F68u) + 162u));
            ++a1;
            continue;
        }
        if (ch == 92u)
        {
            uint32 command = r_u8(a1 + 1u);
            if (command == 'C' || command == 'c')
            {
                a3 = 1u;
                a1 += 2u;
            }
            else if (command == 'L' || command == 'l')
            {
                a3 = 2u;
                a1 += 2u;
            }
            else if (command == 'R' || command == 'r')
            {
                a3 = 3u;
                a1 += 2u;
            }
            else if (command == 'P' || command == 'p')
            {
                a3 = 4u;
                position = r_u8(a1 + 2u);
                a1 += 3u;
            }
            /* Original unsupported escape leaves the input cursor unchanged */
            continue;
        }
        if (ch == 13u)
        {
            ++a1;
            continue;
        }
        if (ch == 10u)
        {
            w_u8(0x800A9CF4u + length, 10u);
            ++lines;
            output = draft_round1_text_line(output, length + 1u, a3, position, a4, 1u);
            length = 0u;
            ++a1;
            w_u32(0x800A9A5Cu, 0u);
            w_u32(0x800A7BE4u, r_u32(0x800A7BE4u) + 1u);
            continue;
        }
        consumed = (uint32)(int32)(int16)(uint32)draft_call_adapter(0x80077A20u, a1, a4);
        a1 += consumed;
        if (consumed)
        {
            uint32 i;
            for (i = 0u; (int32)i < (int32)consumed; ++i)
                w_u8(0x800A9CF4u + length++, r_u8(0x800A8334u + i));
        }
        else
        {
            w_u8(0x800A9CF4u + length, 10u);
            ++lines;
            output = draft_round1_text_line(output, length + 1u, a3, position, a4, 0u);
            length = 0u;
            w_u32(0x800A9A5Cu, 0u);
            w_u32(0x800A7BE4u, r_u32(0x800A7BE4u) + 1u);
        }
    }
    w_u8(0x800A9CF4u + length, 0u);
    draft_round1_text_line(output, length + 1u, a3, position, a4, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(lines));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8004A17C */
uint32 sub_8004A17C(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ROAD_NODE *node;
    uint32 temporary = draft_scratch_adapter(24u), object, state, result, next, x, z, limit = 3072u, close = 2048u;
    w_u32(temporary, r_u32(a1 + 12u));
    w_u32(temporary + 4u, r_u32(a1 + 16u));
    w_u32(temporary + 8u, r_u32(a1 + 20u));
    w_u32(temporary + 16u, r_u32(0x800A6140u));
    w_u32(temporary + 20u, r_u32(0x800A6144u));
    object = r_u32(a1);
    state = r_u8(object + 198u);
    switch (state)
    {
        case 0u:
            w_u8(object + 199u, 0u);
            object = r_u32(a1);
            if (r_u8(object + 197u) == 8u || r_u8(object + 197u) == 9u)
            {
                limit = 4096u;
                close = 3072u;
            }
            if ((int32)r_u32(a1 + 8u) < (int32)limit)
            {
                if ((int32)r_u32(a1 + 8u) < (int32)close)
                    w_u8(object + 87u, 255u);
                else
                {
                    w_u8(object + 199u, 1u);
                    w_u8(r_u32(a1) + 87u, 1u);
                }
            }
            else
            {
                w_u8(object + 87u, 1u);
                transform_add_offset(r_u32(a1 + 4u) + 36u, temporary, temporary + 16u);
            }
            w_u32(r_u32(a1) + 92u, r_u32(temporary));
            w_u32(r_u32(a1) + 96u, r_u32(temporary + 8u));
            object = r_u32(a1);
            result = vector_bearing(r_u32(temporary) - r_u32(object + 20u), r_u32(temporary + 8u) - r_u32(object + 28u));
            w_u16(r_u32(a1) + 180u, (uint16)result);
            if ((int32)r_u32(a1 + 8u) > 16384)
            {
                w_u8(r_u32(a1) + 198u, 16u);
                goto common;
            }
            {
                uint32 y = r_u32(temporary + 4u);
                w_u32(a1 + 12u, r_u32(temporary));
                w_u32(a1 + 16u, y);
                w_u32(a1 + 20u, r_u32(temporary + 8u));
            }
            result = sub_80049AC0(a1, (uint32)(int32)(int16)r_u16(r_u32(a1) + 180u));
            if (result)
            {
                w_u8(r_u32(a1) + 198u, 16u);
                return draft_scratch_result(native_stack_mark, (uint64)(16u));
            }
            goto common;
        case 10u:
            w_u8(object + 198u, 10u);
            w_u8(r_u32(a1) + 87u, 1u);
            w_u16(r_u32(a1) + 114u, 0u);
            object = r_u32(a1);
            if ((int32)r_u32(a1 + 8u) > 4096)
            {
                result = vector_bearing(r_u32(object + 116u) - r_u32(object + 20u), r_u32(object + 124u) - r_u32(object + 28u));
                w_u16(r_u32(a1) + 180u, (uint16)result);
                w_u32(r_u32(a1) + 92u, r_u32(r_u32(a1) + 116u));
                w_u32(r_u32(a1) + 96u, r_u32(r_u32(a1) + 124u));
            }
            else
            {
                result = vector_bearing(r_u32(a1 + 12u) - r_u32(object + 20u), r_u32(a1 + 20u) - r_u32(object + 28u));
                w_u16(r_u32(a1) + 180u, (uint16)result);
                w_u32(r_u32(a1) + 92u, r_u32(a1 + 12u));
                w_u32(r_u32(a1) + 96u, r_u32(a1 + 20u));
            }
            w_u8(r_u32(a1) + 199u, (int32)r_u32(a1 + 8u) < 2048 ? 1u : 0u);
            goto common;
        case 8u:
        case 16u:
            object = r_u32(a1);
            w_u8(object + 198u, r_u8(object + 198u) == 8u ? 1u : 17u);
            goto reset;
        case 9u:
            w_u8(r_u32(a1) + 198u, 15u);
        reset:
            w_u8(r_u32(a1) + 199u, 1u);
            w_u16(r_u32(a1) + 188u, 0u);
            w_u32(r_u32(a1) + 80u, 40960u);
            w_u16(r_u32(a1) + 170u, 0xFFFFu);
            return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
        case 15u:
            result = (uint32)draft_call_adapter(0x80049D98u, a1);
            if (!result)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
            goto state_eight;
        case 1u:
        case 17u:
            sub_80049FBC(a1);
            object = r_u32(a1);
            result = (uint32)(int32)(int16)r_u16(object + 188u) < roads.node_count;
            if (result)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
            w_u16(object + 152u, (uint16)(r_u16(object + 152u) + 1u));
            object = r_u32(a1);
            result = (uint32)(int32)(int16)r_u16(object + 170u);
            if ((int32)result >= 0)
            {
                w_u16(object + 172u, (uint16)result);
                w_u16(r_u32(a1) + 174u, r_u16(r_u32(a1) + 170u));
                object = r_u32(a1);
                result = choose_route_node(object, mission_actor(r_s16(object + 164u))->draw.position);
                w_u16(r_u32(a1) + 174u, (uint16)result);
                node = route_node((uint32)(int32)(int16)r_u16(r_u32(a1) + 172u));
                x = ((node->position & 0x3FFu) << 9) - r_u32(r_u32(a1) + 20u);
                node = route_node((uint32)(int32)(int16)r_u16(r_u32(a1) + 172u));
                z = (((node->position >> 10) & 0x3FFu) << 9) - r_u32(r_u32(a1) + 28u);
                result = vector_bearing(x, z) & 0xFFFu;
                w_u16(r_u32(a1) + 180u, (uint16)result);
                sub_800494F4(r_u32(a1), (uint32)(int32)(int16)r_u16(r_u32(a1) + 172u));
                w_u8(r_u32(a1) + 199u, 0u);
                w_u16(r_u32(a1) + 168u, r_u16(r_u32(a1) + 174u));
                w_u16(r_u32(a1) + 170u, 5u);
                w_u8(r_u32(a1) + 87u, 1u);
                w_u16(r_u32(a1) + 114u, 0u);
                goto state_thirteen;
            }
            if (r_u32(0x800A8690u) && (scene_actors.camera_target == object || scene_actors.mission_target == object))
            {
                mission_result = 2u;
                return draft_scratch_result(native_stack_mark, (uint64)(2u));
            }
            object = r_u32(a1);
            if (r_u8(object + 12u) && r_u16(object + 152u) < 11u && r_u16(object + 154u) < 11u)
                goto state_eight;
            w_u8(r_u32(a1) + 198u, 9u);
            w_u16(r_u32(a1) + 152u, 0u);
            w_u16(r_u32(a1) + 154u, 0u);
            return draft_scratch_result(native_stack_mark, (uint64)(r_u32(a1)));
        case 4u:
            object = r_u32(a1);
            draft_call_adapter(0x80049648u, object, (uint32)(int32)(int16)r_u16(object + 172u), (uint32)(int32)(int16)r_u16(object + 174u));
            w_u8(r_u32(a1) + 198u, 3u);
            goto common;
        case 6u:
            sub_800494F4(r_u32(a1), (uint32)(int32)(int16)r_u16(r_u32(a1) + 174u));
            node = route_node((uint32)(int32)(int16)r_u16(r_u32(a1) + 172u));
            node->flags &= ~0x200u;
            object = r_u32(a1);
            result = choose_route_node(object, mission_actor(r_s16(object + 164u))->draw.position);
            w_u16(r_u32(a1) + 172u, r_u16(r_u32(a1) + 174u));
            w_u16(r_u32(a1) + 174u, (uint16)result);
            w_u8(r_u32(a1) + 198u, 2u);
            object = r_u32(a1);
            if ((int8)r_u8(object + 85u) > 0)
            {
                w_u8(object + 85u, (uint8)(r_u8(object + 85u) - 1u));
                object = r_u32(a1);
                if (!r_u8(object + 85u))
                    w_u8(object + 84u, 0u);
            }
            goto common;
        case 5u:
            if (r_u16(a1 + 24u))
            {
                node = route_node((uint32)(int32)(int16)r_u16(r_u32(a1) + 174u));
                node->flags |= 0x200u;
            }
            w_u16(r_u32(a1) + 168u, r_u16(r_u32(a1) + 174u));
            w_u16(r_u32(a1) + 170u, 5u);
            w_u8(r_u32(a1) + 199u, 0u);
            w_u8(r_u32(a1) + 198u, 7u);
            sub_80044F50(a1);
            goto common;
        case 14u:
            w_u8(r_u32(a1) + 199u, 0u);
            w_u8(r_u32(a1) + 87u, 1u);
            object = r_u32(a1);
            w_u32(a1 + 12u, r_u32(object + 92u));
            w_u32(a1 + 16u, r_u32(object + 24u));
            w_u32(a1 + 20u, r_u32(r_u32(a1) + 96u));
            if (sub_80049AC0(a1, (uint32)(int32)(int16)r_u16(r_u32(a1) + 182u)))
                goto state_eight;
        state_thirteen:
            w_u8(r_u32(a1) + 198u, 13u);
            return draft_scratch_result(native_stack_mark, (uint64)(13u));
        default:
            break;
    }
common:
    object = r_u32(a1);
    result = sub_800498D4(object, (uint32)(int32)(int16)r_u16(object + 182u));
    if (!result)
    {
        object = r_u32(a1);
        if (r_u8(object + 198u) == 18u)
        {
            w_u8(object + 198u, 8u);
            w_u8(r_u32(a1) + 85u, 2u);
            w_u16(r_u32(a1) + 114u, 0u);
            w_u8(r_u32(a1) + 87u, 1u);
            return draft_scratch_result(native_stack_mark, (uint64)(1u));
        }
        w_u16(object + 152u, (uint16)(r_u16(object + 152u) + 1u));
        w_u8(r_u32(a1) + 198u, 18u);
        w_u8(r_u32(a1) + 87u, 255u);
        w_u16(r_u32(a1) + 114u, 120u);
        return draft_scratch_result(native_stack_mark, (uint64)(120u));
    }
    object = r_u32(a1);
    if ((int16)r_u16(object + 170u) <= 0)
    {
        w_u16(object + 170u, 5u);
        next = r_u8(r_u32(a1) + 198u) ? 8u : 16u;
        w_u8(r_u32(a1) + 198u, (uint8)next);
        return draft_scratch_result(native_stack_mark, (uint64)(next));
    }
    if ((int16)r_u16(object + 114u) > 0)
    {
        w_u16(object + 114u, (uint16)(r_u16(object + 114u) - (uint16)frame_ticks));
        if ((int16)r_u16(r_u32(a1) + 114u) <= 0)
        {
            w_u8(r_u32(a1) + 87u, 1u);
            w_u16(r_u32(a1) + 114u, 0u);
            w_u8(r_u32(a1) + 198u, 8u);
            w_u8(r_u32(a1) + 85u, 2u);
            return draft_scratch_result(native_stack_mark, (uint64)(2u));
        }
    }
    result = sub_80049814(r_u32(a1)) << 16;
    if (result)
    {
        result = r_u32(a1);
        w_u8(result + 198u, r_u8(0x80010100u + r_u8(result + 198u)));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));
state_eight:
    w_u8(r_u32(a1) + 198u, 8u);
    return draft_scratch_result(native_stack_mark, (uint64)(8u));

    draft_scratch_release(native_stack_mark);
}
