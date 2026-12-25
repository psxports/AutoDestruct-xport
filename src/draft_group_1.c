#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "ambient_spawn.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "object_heap.h"
#include "map_window.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"
#include "draft_signatures.h"

// FUNCTION_MARKER sub_8005D76C
void sub_8005D76C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();
    w_u16(0x800A8530u, a3);
    w_u16(0x800A8532u, a1);
    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80070428
uint32 sub_80070428(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 saved = r_u32(0x800A6464u);
    w_u32(0x800A6460u, 0u);
    w_u32(0x800A646Cu, 0u);
    w_u32(0x800A6454u, 0u);
    w_u32(0x800A6468u, 1u);
    w_u32(0x800A645Cu, saved);
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8006F7A8
uint32 sub_8006F7A8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sint32 x = (sint32)sound_mix.music / 512;
    sint32 y = (sint32)sound_mix.effects / 256;
    sint32 z = (sint32)sound_mix.speech / 512;
    w_u16(0x80091A36u, (uint32)x);
    w_u16(0x80091A46u, (uint32)y);
    w_u16(0x80091A56u, (uint32)z);
    w_u32(0x800A75C0u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)z));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800704B4
uint32 sub_800704B4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();
    w_u32(0x800A6464u, 0u);
    sub_80070428();
    w_u32(0x800A8B30u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8006F7A8()));
    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005C560
uint32 sub_8005C560(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 index = r_u8(a1 + 47u), value;
    w_u16(a1 + 28u, 0u);
    w_u16(a1 + 30u, r_u16(0x80091044u + index * 2u));
    value = r_u16(0x8009104Cu + index * 2u);
    w_u16(a1 + 32u, value);
    if (index != 0u)
        camera_view.roll = 0;
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005B2EC
uint32 sub_8005B2EC(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 difference = r_u16(a1) - r_u16(a2);
    w_u16(a3, difference);
    difference = r_u16(a1 + 2u) - r_u16(a2 + 2u);
    w_u16(a3 + 2u, difference);
    difference = r_u16(a1 + 4u) - r_u16(a2 + 4u);
    w_u16(a3 + 4u, difference);
    return draft_scratch_result(native_stack_mark, (uint64)(difference));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005BA08
uint32 sub_8005BA08(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 mode = map_objects.number;
    sint32 minimum = mode == 2u ? -17000 : mode == 4u ? -15000 : mode == 1u ? -9000 : -7800;
    return draft_scratch_result(native_stack_mark, (uint64)((sint32)a1 >= minimum ? a1 : (uint32)minimum));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80063824
uint32 sub_80063824(uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 type = r_u16(a1 + 32u);
    if (type == (uint32)(sint32)(sint16)scene_model_id(13))
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    if (type == (uint32)(sint32)(sint16)scene_model_id(15) || type == (uint32)(sint32)(sint16)scene_model_id(164))
    {
        w_u8(a2 + 14u, r_u8(a2 + 14u) & 0xFDu);
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    }
    w_u16(a2 + 32u, scene_model_id(225));
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8004D874
uint32 sub_8004D874(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = sub_80045AD8(a1, 0x8004D184u);
    if (result == 0u)
        sub_8004D730(a1);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005C270
uint32 sub_8005C270(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    // TODO Bind addressable local vector
    uint32 difference = draft_scratch_adapter(8u), distance;
    sub_8005B2EC(a1, a2, difference);
    distance = vector_length((uint32)(sint32)(sint16)r_u16(difference + 4u), (uint32)(sint32)(sint16)r_u16(difference + 2u));
    if ((sint32)distance < (sint32)(a3 * frame_ticks))
    {
        w_u16(a1, r_u16(a2));
        w_u16(a1 + 2u, r_u16(a2 + 2u));
        w_u16(a1 + 4u, r_u16(a2 + 4u));
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    }
    sub_8005C194(a1, a2, a3);
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80045AD8
uint32 sub_80045AD8(uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 current = a1, found = 0u;
    sint32 link = (sint32)(sint16)r_u16(a1 + 160u);
    if ((link != -1 && mission_actor(link)->mission_pending == 0u) || (sint8)r_u8(a1 + 66u) <= 0)
    {
        if ((sint8)r_u8(a1 + 66u) < -119)
        {
            w_u8(a1 + 66u, 127u);
            w_u16(a1 + 160u, 0xFFFFu);
            w_u8(a1 + 14u, 1u);
            w_u8(a1 + 64u, 0u);
            w_u8(a1 + 65u, 1u);
            w_u32(a1, 0x80029968u);
            return draft_scratch_result(native_stack_mark, (uint64)(0u));
        }
        w_u32(a1, a2);
        link = (sint32)(sint16)r_u16(a1 + 158u);
        if (link == -1)
        {
            uint32 index = (uint32)(sint32)(sint16)r_u16(a1 + 72u), type = (uint32)r_s16(a1 + 68u), flags = r_u8(a1 + 14u);
            w_u8(a1 + 64u, 1u);
            w_u16(a1 + 160u, 0xFFFFu);
            w_u8(a1 + 66u, 1u);
            w_u8(a1 + 65u, 1u);
            w_u8(a1 + 14u, flags | 2u);
            queue_message(index, type, 0u);
            return draft_scratch_result(native_stack_mark, (uint64)(1u));
        }
        do
        {
            ACTOR *object = mission_actor(link);
            if (r_u8(object + 64u) != 0u)
                found = (uint32)link;
            link = mission_actor(link)->previous_id;
        } while (link != -1 && found == 0u);
        link = (sint32)(sint16)r_u16(a1 + 156u);
        if (link != -1 && found == 0u)
            do
            {
                ACTOR *object = mission_actor(link);
                if (r_u8(object + 64u) != 0u)
                    found = (uint32)link;
                link = mission_actor(link)->next_id;
            } while (link != -1 && found == 0u);
        if (found != 0u)
        {
            ACTOR *replacement = mission_actor(found);
            // TODO Bind original target 0x8004561C
            draft_call_adapter(0x8004561Cu, a1, replacement);
            w_u16(current + 160u, 0xFFFFu);
            w_u8(current + 66u, 1u);
            w_u8(current + 65u, 1u);
            current = replacement;
        }
        link = (sint32)(sint16)r_u16(current + 162u);
        w_u8(current + 14u, 1u);
        w_u8(current + 66u, 1u);
        w_u8(current + 65u, 1u);
        w_u8(current + 64u, 0u);
        if (link != -1 && found != 0u)
        {
            ACTOR *object = mission_actor(link);
            if (r_u8(object + 64u) == 0u)
            {
                w_u8(object + 66u, r_u8(object + 66u) - 1u);
                w_u16(current + 162u, 0xFFFFu);
            }
        }
        w_u16(current + 114u, 4u);
        w_u32(current, 0x80045510u);
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    }
    if ((sint16)r_u16(a1 + 158u) == -1 && mission_result != 0u)
    {
        w_u8(a1 + 14u, r_u8(a1 + 14u) | 2u);
        sint32 mission_state = mission_result;
        if (mission_state == 1)
        {
            queue_message((uint32)(sint32)(sint16)r_u16(a1 + 76u), (uint32)r_s16(a1 + 68u), 2u);
            w_u16(current + 76u, 0xFFFFu);
        }
        else if (mission_state == 2)
        {
            queue_message((uint32)(sint32)(sint16)r_u16(a1 + 78u), (uint32)r_s16(a1 + 68u), 3u);
            w_u16(current + 78u, 0xFFFFu);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80030BAC
uint32 sub_80030BAC(uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 first = draft_scratch_adapter(12u), second = draft_scratch_adapter(12u), original = draft_scratch_adapter(12u), collided;
    w_u16(a1 + 96u, 0u);
    w_u16(a1 + 98u, 0u);
    w_u32(first, r_u32(a4));
    w_u32(first + 8u, r_u32(a4 + 8u));
    w_u32(first + 4u, r_u32(a4 + 4u));
    w_u32(original, r_u32(a3));
    w_u32(original + 8u, r_u32(a3 + 8u));
    w_u32(original + 4u, r_u32(a3 + 4u));
    collided = (clip_segment_to_map(first, original) << 16) != 0u;
    w_u32(second, r_u32(a3));
    w_u32(first, r_u32(second));
    w_u32(second + 8u, r_u32(a3 + 8u));
    w_u32(first + 8u, r_u32(second + 8u));
    w_u32(second + 4u, r_u32(a3 + 4u) - 200u);
    w_u32(first + 4u, r_u32(a3 + 4u) + 200u);
    if (sub_8003095C(second) != 0u || sub_8003095C(first) != 0u)
    {
        collided = 1u;
        w_u32(a3 + 4u, r_u32(a4 + 4u));
    }
    w_u32(first, r_u32(a2));
    w_u32(first + 8u, r_u32(a2 + 8u));
    w_u32(first + 4u, r_u32(a3 + 4u));
    if (sub_8003095C(first) != 0u)
    {
        w_u32(a3, r_u32(original));
        collided = 1u;
        w_u32(a3 + 8u, r_u32(original + 8u));
    }
    else
    {
        w_u32(second + 4u, r_u32(a3 + 4u));
        if ((clip_segment_to_map(first, second) << 16) != 0u)
        {
            uint32 y = r_u32(second + 4u), z = r_u32(second + 8u);
            w_u32(a3, r_u32(second));
            w_u32(a3 + 4u, y);
            w_u32(a3 + 8u, z);
            collided = 1u;
        }
    }
    {
        uint32 y = r_u32(a3 + 4u), z = r_u32(a3 + 8u);
        w_u32(first, r_u32(a3));
        w_u32(first + 4u, y);
        w_u32(first + 8u, z);
    }
    w_u32(second + 4u, r_u32(a3 + 4u));
    for (uint32 index = 0u; (sint16)index < 8; ++index)
    {
        uint32 vertex = a5 + index * 8u;
        w_u32(second, (uint32)(sint32)(sint16)r_u16(vertex) + r_u32(a3));
        w_u32(second + 8u, (uint32)(sint32)(sint16)r_u16(vertex + 4u) + r_u32(a3 + 8u));
        if ((clip_segment_to_map(first, second) << 16) != 0u)
        {
            collided = 1u;
            if (r_u32(first) != 0u)
                w_u32(a3, r_u32(second) - (uint32)(sint32)(sint16)r_u16(vertex));
            if (r_u32(first + 8u) != 0u)
                w_u32(a3 + 8u, r_u32(second + 8u) - (uint32)(sint32)(sint16)r_u16(vertex + 4u));
            w_u32(first, r_u32(a3));
            w_u32(first + 8u, r_u32(a3 + 8u));
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(collided));

    draft_scratch_release(native_stack_mark);
}

static void draft1_link(uint32 packet, uint32 ot, uint32 length)
{
    w_u32(packet, (r_u32(ot) & 0xFFFFFFu) | (length << 24));
    w_u32(ot, (r_u32(ot) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

uint32 draw_lit_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80017550, "1.EXE");

    xport_gte_write_data(6u, 0x24808080u);
    while (primitive_count != 0u)
    {
        const LIT_TEXTURED_TRIANGLE *face = (const LIT_TEXTURED_TRIANGLE *)records;
        records += 6;
        load_model_vertex(model_vertex(vertex_base, face->point[0]), 0u);
        load_model_vertex(model_vertex(vertex_base, face->point[1]), 1u);
        load_model_vertex(model_vertex(vertex_base, face->point[2]), 2u);
        xport_gte_execute(0x280030u);
        load_model_vertex(model_vertex(vertex_base, face->normal), 0u);
        --primitive_count;
        xport_gte_execute(0x158002Du);
        {
            uint32 depth = xport_gte_read_data(7u);
            if (depth != 0u)
            {
                w_u32(output + 8u, xport_gte_read_data(12u));
                w_u32(output + 16u, xport_gte_read_data(13u));
                w_u32(output + 24u, xport_gte_read_data(14u));
                w_u32(output + 12u, face->uv[0]);
                xport_gte_execute(0xE80413u);
                draft1_link(output, ordering_table + 4u * depth_bias + 4u * (depth >> 3), 7u);
                w_u32(output + 20u, face->uv[1]);
                w_u32(output + 28u, face->uv[2]);
                w_u32(output + 4u, xport_gte_read_data(22u));
                output += 32u;
            }
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_actor_flat_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001C384u, "1.EXE");

    while (primitive_count != 0u)
    {
        const LIT_QUAD *face = (const LIT_QUAD *)records;
        records += 5;
        load_model_vertex(model_vertex(vertex_base, face->point[0]), 0u);
        load_model_vertex(model_vertex(vertex_base, face->point[1]), 1u);
        load_model_vertex(model_vertex(vertex_base, face->point[2]), 2u);
        xport_gte_execute(0x280030u);
        load_model_vertex(model_vertex(vertex_base, face->point[3]), 0u);
        xport_gte_execute(0x158002Du);
        --primitive_count;
        {
            uint32 depth = xport_gte_read_data(7u);
            if (depth != 0u)
            {
                xport_gte_execute(0x1400006u);
                if ((sint32)xport_gte_read_data(24u) >= 0)
                {
                    w_u32(output + 8u, xport_gte_read_data(12u));
                    w_u32(output + 12u, xport_gte_read_data(13u));
                    w_u32(output + 16u, xport_gte_read_data(14u));
                    xport_gte_execute(0x180001u);
                    w_u32(output + 4u, face->color);
                    w_u32(output + 20u, xport_gte_read_data(14u));
                    draft1_link(output, ordering_table + 4u * depth_bias + ((uint32)((sint32)depth >> 3) << 2), 5u);
                    output += 24u;
                }
            }
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_single_billboard(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001A9B4u, "1.EXE");

    const MODEL_BILLBOARD *face = (const MODEL_BILLBOARD *)records;
    const MODEL_VERTEX *vertex = model_vertex(vertex_base, (uint16)(face->uv[3] >> 16));
    uint32 radius = (uint16)(face->uv[2] >> 16), negative = (0u - radius) & 0xFFFFu, translation[3], depth;
    xport_gte_write_data(0u, vertex->words[0]);
    xport_gte_write_data(1u, (uint32)(sint32)vertex->axis[2]);
    xport_gte_mvmva(0x480012u);
    for (uint32 index = 0u; index < 3u; ++index)
    {
        translation[index] = xport_gte_read_data(25u + index);
    }
    xport_gte_write_control(0u, 4096u);
    xport_gte_write_control(1u, 0u);
    xport_gte_write_control(2u, 4096u);
    xport_gte_write_control(3u, 0u);
    xport_gte_write_control(4u, 4096u);
    for (uint32 index = 0u; index < 3u; ++index)
    {
        xport_gte_write_control(5u + index, translation[index]);
    }
    xport_gte_write_data(0u, negative | (negative << 16));
    xport_gte_write_data(1u, 0u);
    xport_gte_execute(0x180001u);
    w_u32(output + 28u, face->uv[2]);
    depth = xport_gte_read_data(19u);
    if (depth != 0u)
    {
        w_u32(output + 32u, xport_gte_read_data(14u));
        xport_gte_write_data(0u, radius | (radius << 16));
        xport_gte_write_data(1u, 0u);
        xport_gte_write_data(2u, negative | (radius << 16));
        xport_gte_write_data(3u, 0u);
        xport_gte_write_data(4u, radius | (negative << 16));
        xport_gte_write_data(5u, 0u);
        w_u32(output + 20u, face->uv[1]);
        xport_gte_execute(0x280030u);
        w_u32(output + 36u, face->uv[3]);
        w_u32(output + 4u, face->color);
        w_u32(output + 12u, face->uv[0]);
        draft1_link(output, ordering_table + 4u * depth_bias + 4u * (depth >> 5), 9u);
        w_u32(output + 8u, xport_gte_read_data(12u));
        w_u32(output + 16u, xport_gte_read_data(13u));
        w_u32(output + 24u, xport_gte_read_data(14u));
        output += 40u;
    }
    *next_source = records;
    return output;
}

static void reset_idle_deadline(void)
{
    game_clocks.idle_deadline = game_clocks.elapsed + game_duration(0, 0, 30, 0);
}

// FUNCTION_MARKER sub_800428B0
uint32 sub_800428B0(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    // TODO Bind original targets outside the scalar draft registry
    reset_game_clocks();
    reset_idle_deadline();
    if (r_u32(0x800A9758u) != 2u || r_u32(0x800A7FBCu) == 1u)
    {
        sub_800704B4();
        game_clocks.idle = 0;
        w_u32(0x800A7FBCu, 0u);
    }
    w_u32(0x800A8398u, 0u);
    start_screen_fade(1u, 12u, 3u);
    w_u32(0x800A7F0Cu, 0u);
    w_u32(0x800A6EC4u, 0u);
    w_u32(0x800A98F4u, 0u);
    w_u32(0x800A9758u, 1u);
    draft_call_adapter(0x8007FED0u, 1u);
    w_u32(0x800A87F4u, 0u);
    w_u32(0x800A9A30u, r_u32(0x800A9A30u) + 1u);
    for (;;)
    {
        uint32 mode = 0u, state;
        update_frame_ticks();
        if (r_u32(0x800A6EC4u) == 0u && r_u32(0x800A87F4u) == 0u)
        {
            update_game_clocks();
            if ((controller_buttons() << 16) != 0u)
            {
                if (game_clocks.idle == 1u)
                    controller_set_previous(0xFFFF);
                game_clocks.idle = 0;
                reset_idle_deadline();
            }
            else
            {
                if ((sint64)game_clocks.elapsed >= (sint64)game_clocks.idle_deadline)
                    game_clocks.idle = 1;
            }
            if ((sint16)controller_kind() == -1)
            {
                if (game_clocks.idle == 1u)
                    controller_set_previous(0xFFFF);
                game_clocks.idle = 0;
                reset_idle_deadline();
            }
        }
        resolve_actor_contacts();
        if (r_u32(0x800A87F4u) != 0u)
        {
            sound_clear_loops();
            sound_stop_all();
            draft_call_adapter(0x800360BCu);
            mode = 3u;
        }
        update_scene_actors(mode);
        if (scene_actors.mission_target)
        {
            select_camera_target(scene_actors.mission_target);
            if (r_u32(0x800A87F4u) == 0u)
                sub_8005DC0C(0x800A7E54u);
        }
        update_map_window(camera_view.pos, 0u);
        update_camera_view();
        position_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprites();
        sound_update_loops();
        if (game_clocks.idle != 0u)
        {
            if ((game_clocks.display.part[CLOCK_CENTISECONDS] - 51u) < 49u)
                draft_call_adapter(0x80044534u, 0x808080u, r_u32(0x800A8C34u), 0u, 83u);
        }
        else
            draft_call_adapter(0x80070568u);
        present_frame(1);
        advance_model_animation();
        clear_actor_draws();
        if (r_u32(0x800A7F0Cu) != 0u && r_u32(0x800A6EC4u) == 0u)
        {
            w_u32(0x800A9758u, 0u);
            w_u32(0x800A6EC4u, 1u);
        }
        if (((sint16)(uint16)mission_result != 0 || game_clocks.display.part[CLOCK_MINUTES] >= 3u) && r_u32(0x800A9758u) == 1u && r_u32(0x800A87F4u) == 0u && game_clocks.idle == 1u)
        {
            w_u32(0x800A9758u, 2u);
            w_u32(0x800A6EC4u, 1u);
            mission_result = 4u;
        }
        state = r_u32(0x800A6EC4u);
        if (state == 1u)
        {
            start_screen_fade(1u, 12u, 0u);
            w_u32(0x800A6EC4u, 2u);
            state = 2u;
        }
        if (state == 2u && screen_fade.complete != 0u)
        {
            if ((r_u32(0x800A9758u) - 2u) >= 2u)
                w_u32(0x800A9758u, 0u);
            if (game_display.active == 0u)
                return draft_scratch_result(native_stack_mark, (uint64)(0u));
        }
    }

    draft_scratch_release(native_stack_mark);
}

uint32 draw_map_gouraud_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    FUNCTION_MARKER(0x8001A110u, "1.EXE");

    MODEL_VERTEX grid[14] = {0};
    MODEL_ATTRIBUTE colors[14] = {0};
    xport_gte_write_data(6u, 0x34808080u);
    while (primitive_count != 0u)
    {
        const SHADED_TEXTURED_TRIANGLE *face = (const SHADED_TEXTURED_TRIANGLE *)records;
        records += 7;
        const MODEL_VERTEX *vertices[3];
        uint32 points[3], flags;
        sint32 area;
        for (uint32 index = 0u; index < 3u; ++index)
        {
            vertices[index] = model_vertex(vertex_base, face->corner[index].point);
            load_model_vertex(vertices[index], index);
        }
        xport_gte_execute(0x280030u);
        for (uint32 index = 0u; index < 3u; ++index)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[index].normal), index);
        }
        flags = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        --primitive_count;
        area = (sint32)xport_gte_read_data(24u);
        if ((sint32)flags < 0 || area >= 1024)
        {
            for (uint32 index = 0u; index < 3u; ++index)
            {
                points[index] = xport_gte_read_data(12u + index);
            }
            if (projected_visible(points, 3u))
            {
                uint32 first_uv = face->uv[0], second_uv = face->uv[1];
                xport_gte_execute(0xF80416u);
                build_triangle_grid(grid, vertices);
                uv_grid[0].word = first_uv & 0xFFFFu;
                uv_grid[1].word = second_uv & 0xFFFFu;
                uv_grid[2].word = face->uv[2];
                fill_triangle_attributes(uv_grid, 2);
                for (uint32 index = 0u; index < 3u; ++index)
                {
                    colors[index].word = xport_gte_read_data(20u + index);
                }
                fill_triangle_attributes(colors, 3);
                output = subdivide_gouraud_triangle(output, ordering_table, uv_grid, grid, first_uv & 0xFFFF0000u, second_uv & 0xFFFF0000u, depth_bias, colors);
            }
        }
        else if (area >= 0)
        {
            uint32 depth;
            xport_gte_execute(0x158002Du);
            w_u32(output + 8u, xport_gte_read_data(12u));
            w_u32(output + 20u, xport_gte_read_data(13u));
            w_u32(output + 32u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            w_u32(output + 12u, face->uv[0]);
            xport_gte_execute(0xF80416u);
            w_u32(output + 24u, face->uv[1]);
            w_u32(output + 36u, face->uv[2]);
            draft1_link(output, ordering_table + 4u * depth_bias + ((uint32)((sint32)depth >> 3) << 2), 9u);
            w_u32(output + 4u, xport_gte_read_data(20u));
            w_u32(output + 16u, xport_gte_read_data(21u));
            w_u32(output + 28u, xport_gte_read_data(22u));
            output += 40u;
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_map_flat_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80018D44, "1.EXE");

    MODEL_VERTEX grid[14] = {0};
    while (primitive_count != 0u)
    {
        const LIT_QUAD *face = (const LIT_QUAD *)records;
        records += 5;
        const MODEL_VERTEX *vertices[4];
        uint32 flags;
        sint32 area;
        for (uint32 index = 0u; index < 4u; ++index)
        {
            vertices[index] = model_vertex(vertex_base, face->point[index]);
        }
        for (uint32 index = 0u; index < 3u; ++index)
        {
            load_model_vertex(vertices[index], index);
        }
        xport_gte_execute(0x280030u);
        load_model_vertex(vertices[3], 0u);
        flags = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        --primitive_count;
        area = (sint32)xport_gte_read_data(24u);
        if ((sint32)flags < 0 || area >= 1024)
        {
            uint32 points[4];
            for (uint32 index = 0u; index < 3u; ++index)
            {
                points[index] = xport_gte_read_data(12u + index);
            }
            xport_gte_execute(0x180001u);
            load_model_vertex(model_vertex(vertex_base, face->normal), 0u);
            points[3] = xport_gte_read_data(14u);
            if (projected_visible(points, 4u))
            {
                xport_gte_write_data(6u, face->color);
                xport_gte_execute(0x108041Bu);
                build_quad_grid(grid, vertices);
                output = subdivide_flat_quad(output, ordering_table, grid, depth_bias);
            }
        }
        else if (area >= 0)
        {
            uint32 depth;
            w_u32(output + 8u, xport_gte_read_data(12u));
            w_u32(output + 12u, xport_gte_read_data(13u));
            w_u32(output + 16u, xport_gte_read_data(14u));
            xport_gte_execute(0x180001u);
            load_model_vertex(model_vertex(vertex_base, face->normal), 0u);
            w_u32(output + 20u, xport_gte_read_data(14u));
            xport_gte_execute(0x168002Eu);
            xport_gte_write_data(6u, face->color);
            depth = xport_gte_read_data(7u);
            xport_gte_execute(0x108041Bu);
            draft1_link(output, ordering_table + 4u * depth_bias + ((uint32)((sint32)depth >> 3) << 2), 5u);
            w_u32(output + 4u, xport_gte_read_data(22u));
            output += 24u;
        }
    }
    *next_source = records;
    return output;
}

void draw_scene_sprites(void)
{
    FUNCTION_MARKER(0x8001F968u, "1.EXE");
    uint32 camera_x = camera_view.pos[0], camera_z = camera_view.pos[2], ot = game_display.ordering, cursor;
    GAME_TRANSFORM camera = camera_view.view;
    GAME_TRANSFORM sprite = {0};
    sint32 old_radius = 0;
    SHORT_POINT corners[4] = {0};
    sub_8005EBE4();
    cursor = game_display.cursor;
    if (map_window.layer == 0u && map_objects.number != 4u)
    {
        load_view_transform(&camera);
        MODEL_RENDER render = {scene_models.vertices, ot, 1750, {0}};
        const uint32 *position = background_model.transform.translation;
        xport_gte_write_data(0, (uint16)position[0] | (position[1] << 16));
        xport_gte_write_data(1, position[2]);
        xport_gte_mvmva(0x480012u);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            render.model_view.transform.translation[axis] = xport_gte_read_data(25 + axis);
        }
        compose_rotation(&camera.transform.rotation, &background_model.transform.rotation, &render.model_view.transform.rotation);
        load_view_transform(&render.model_view);
        const MODEL_ENTRY *source = scene_model(background_model_id);
        cursor = draw_model_groups(cursor, &render, source, 0);
    }
    set_identity_rotation(&sprite.transform.rotation);
    for (uint32 remaining = scene_actors.sprites.count; remaining; --remaining)
    {
        const ACTOR_DRAW *object = scene_actors.sprites.items[remaining - 1].draw;
        load_view_transform(&camera);
        xport_gte_write_data(0u, ((object->position[0] - camera_x) & 0xFFFFu) | (object->position[1] << 16));
        xport_gte_write_data(1u, object->position[2] - camera_z);
        xport_gte_mvmva(0x480012u);
        uint32 angle = object->sprite.angle & 0xFFFu;
        sint16 *rotation = sprite.transform.rotation.coefficient;
        rotation[0] = rotation[4] = game_cosine[angle];
        rotation[1] = game_sine[angle];
        rotation[3] = (sint16)-rotation[1];
        const MODEL_BILLBOARD *texture = (const MODEL_BILLBOARD *)model_packets(scene_model(object->model));
        for (uint32 axis = 0u; axis < 3u; ++axis)
        {
            sprite.transform.translation[axis] = xport_gte_read_data(25u + axis);
        }
        load_view_transform(&sprite);
        sint32 radius = object->sprite.radius;
        if (radius != old_radius)
        {
            old_radius = radius;
            corners[0].x = corners[0].y = corners[1].y = corners[2].x = (sint16)radius;
            corners[1].x = corners[2].y = corners[3].x = corners[3].y = (sint16)-radius;
        }
        xport_gte_write_data(0, corners[3].words[0]);
        xport_gte_write_data(1, corners[3].words[1]);
        draft_gte_command_adapter(0x180001u);
        uint32 depth = xport_gte_read_data(19u);
        if ((sint32)depth > 0)
        {
            w_u32(cursor + 32u, xport_gte_read_data(14u));
            for (uint32 vertex = 0u; vertex < 3u; ++vertex)
            {
                xport_gte_write_data(vertex * 2, corners[vertex].words[0]);
                xport_gte_write_data(vertex * 2 + 1, corners[vertex].words[1]);
            }
            draft_gte_command_adapter(0x280030u);
            w_u32(cursor + 12u, texture->uv[0]);
            draft_gte_command_adapter(0x1400006u);
            uint32 area = xport_gte_read_data(24u);
            if ((sint32)area < 16000)
            {
                uint32 bucket = ot + 4u * (object->depth_bias + 500u) + ((uint32)((sint32)depth >> 5) << 2);
                w_u32(cursor + 8u, xport_gte_read_data(12u));
                w_u32(cursor + 16u, xport_gte_read_data(13u));
                w_u32(cursor + 24u, xport_gte_read_data(14u));
                w_u32(cursor + 20u, texture->uv[1]);
                w_u32(cursor + 28u, texture->uv[2]);
                w_u32(cursor + 36u, texture->uv[3]);
                w_u32(cursor + 4u, texture->color);
                draft1_link(cursor, bucket, 9u);
                cursor += 40u;
            }
        }
    }
    game_display.cursor = cursor;
}

static uint32 draw_textured_quad_faces(uint32 cursor, MODEL_VERTICES vertices, const uint32 *source, uint32 ot, uint32 bias, uint32 count, const uint32 **next_source, uint32 unlit)
{
    MODEL_ATTRIBUTE uv[14] = {0};
    MODEL_VERTEX grid[14] = {0};
    if (unlit == 0u)
        xport_gte_write_data(6u, 0x2C808080u);
    while (count != 0u)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)source;
        source += 8;
        const MODEL_VERTEX *positions[4];
        uint32 first_flags, subdivide = 0u, clipping = 0u;
        sint32 area = 0;
        for (uint32 index = 0u; index < 4u; ++index)
        {
            positions[index] = model_vertex(vertices, (unlit ? face->attributes.flat.point[index] : face->attributes.lit.point[index]));
        }
        for (uint32 index = 0u; index < 3u; ++index)
        {
            load_model_vertex(positions[index], index);
        }
        draft_gte_command_adapter(0x280030u);
        load_model_vertex(positions[3], 0u);
        --count;
        first_flags = draft_gte_control_adapter(31u);
        if ((sint32)first_flags < 0)
        {
            subdivide = 1u;
            clipping = 1u;
        }
        else
        {
            draft_gte_command_adapter(0x1400006u);
            area = (sint32)xport_gte_read_data(24u);
            if (unlit != 0u)
                subdivide = ((uint32)area + 1023u) >= 2047u;
            else if (area >= 0)
                subdivide = area >= 1024;
        }
        if (subdivide != 0u)
        {
            uint32 points[4];
            for (uint32 index = 0u; index < 3u; ++index)
            {
                points[index] = xport_gte_read_data(12u + index);
            }
            draft_gte_command_adapter(0x180001u);
            if (unlit != 0u)
                xport_gte_write_data(22u, face->attributes.flat.color);
            else
                load_model_vertex(model_vertex(vertices, face->attributes.lit.normal), 0u);
            if (clipping == 0u)
                (void)draft_gte_control_adapter(31u);
            points[3] = xport_gte_read_data(14u);
            if (projected_visible(points, 4u))
            {
                uint32 clut = face->uv[0] & 0xFFFF0000u, tpage = face->uv[1] & 0xFFFF0000u;
                if (unlit == 0u)
                    draft_gte_command_adapter(0xE80413u);
                build_quad_grid(grid, positions);
                build_quad_uv(uv, face->uv);
                if (clipping == 0u)
                    cursor = subdivide_textured_quad(cursor, ot, uv, grid, clut, tpage, bias);
                else
                {
                    if (unlit)
                        cursor = subdivide_two_sided_quad(cursor, ot, uv, grid, clut, tpage, bias);
                    else
                        cursor = subdivide_clipped_quad(cursor, ot, uv, grid, clut, tpage, bias);
                }
            }
        }
        else if (unlit != 0u || area >= 0)
        {
            uint32 depth;
            w_u32(cursor + 8u, xport_gte_read_data(12u));
            w_u32(cursor + 16u, xport_gte_read_data(13u));
            w_u32(cursor + 24u, xport_gte_read_data(14u));
            if (unlit != 0u)
            {
                w_u32(cursor + 12u, face->uv[0]);
                draft_gte_command_adapter(0x180001u);
                w_u32(cursor + 20u, face->uv[1]);
                w_u32(cursor + 28u, face->uv[2]);
                w_u32(cursor + 36u, face->uv[3]);
                w_u32(cursor + 4u, face->attributes.flat.color);
                draft_gte_command_adapter(0x168002Eu);
                w_u32(cursor + 32u, xport_gte_read_data(14u));
                depth = xport_gte_read_data(7u);
            }
            else
            {
                w_u32(cursor + 36u, face->uv[3]);
                draft_gte_command_adapter(0x180001u);
                load_model_vertex(model_vertex(vertices, face->attributes.lit.normal), 0u);
                w_u32(cursor + 12u, face->uv[0]);
                draft_gte_command_adapter(0x168002Eu);
                w_u32(cursor + 28u, face->uv[2]);
                w_u32(cursor + 32u, xport_gte_read_data(14u));
                depth = xport_gte_read_data(7u);
                draft_gte_command_adapter(0xE80413u);
            }
            draft1_link(cursor, ot + 4u * bias + ((uint32)((sint32)depth >> 3) << 2), 9u);
            if (unlit == 0u)
            {
                w_u32(cursor + 20u, face->uv[1]);
                w_u32(cursor + 4u, xport_gte_read_data(22u));
            }
            cursor += 40u;
        }
    }
    *next_source = source;
    return cursor;
}

uint32 draw_lit_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80015E0C, "1.EXE");
    return draw_textured_quad_faces(output, vertex_base, records, ordering_table, depth_bias, primitive_count, next_source, 0u);
}

uint32 draw_unlit_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80017FD0, "1.EXE");
    return draw_textured_quad_faces(output, vertex_base, records, ordering_table, depth_bias, primitive_count, next_source, 1u);
}
