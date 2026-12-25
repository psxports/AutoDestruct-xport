#include "mission.h"
#include "guidance.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "ambient_spawn.h"
#include "segment_collision.h"
#include "map_objects.h"
#include "map_window.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"
#include "native_game_save.h"
#include "native_debug_memory.h"
#include <stdlib.h>

// FUNCTION_MARKER sub_80077A20
uint32 sub_80077A20(uint32 text, uint32 maximum_width)
{
    uint32 native_stack_mark = draft_scratch_mark();
    uint32 original = (uint32)r_s16(0x800A9A5C), packed_count = 0, output = 0x800A8334;
    for (;;)
    {
        uint32 c = r_u8(text), glyph_width, width;
        if (!c || c == 32 || c == 160 || c == 10 || c == 13)
            break;
        c = r_u8(text);
        packed_count += 0x10000;
        w_u8(output, c);
        c = r_u8(output);
        ++text;
        glyph_width = r_u8(0x800903F6 + 5 * c);
        width = r_u32(0x800A9A5C) + glyph_width;
        w_u32(0x800A9A5C, width);
        ++output;
        if ((sint32)maximum_width < (sint32)width)
        {
            w_u32(0x800A9A5C, original);
            return draft_scratch_result(native_stack_mark, 0);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint32)((sint32)packed_count >> 16));
}

// FUNCTION_MARKER sub_80070634
uint32 sub_80070634(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 current = (int16)controller_kind(), previous = (int32)r_u32(0x800A6474u);
    int32 state = current == previous ? current : -1;
    uint32 result;
    w_u32(0x800A6474u, (uint32)current);
    if (state == 0)
    {
        w_u16(r_u32(0x80091EF8u) + 30u, 8u);
        return draft_scratch_result(native_stack_mark, (uint64)(8u));
    }
    if (state == 2 || state == 3)
    {
        w_u16(r_u32(0x80091EF8u) + 30u, 10u);
        result = state == 2 ? 14u : 48u;
        w_u16(0x80091F5Cu, (uint16)result);
        w_u16(0x8009204Cu, (uint16)result);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    // TODO Bind menu transition helper
    draft_call_adapter(0x80070700u, 2u);
    result = r_u32(0x80092054u);
    w_u16(result + 14u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80043820
uint32 sub_80043820(uint32 text, uint32 color, uint32 x, uint32 y, uint32 depth, uint32 fixed_width)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 origin = x - 160u, cursor = origin, baseline = y - 120u;
    for (;;)
    {
        uint32 c = r_u8(text++), font;
        if (!c || c == 10u || c == 13u)
            break;
        font = r_u32(0x800A5F68u);
        if (c == 32u)
        {
            cursor += r_u8(font + 162u);
            continue;
        }
        // TODO Bind glyph primitive construction
        draft_call_adapter(0x8004328Cu, font, 0x54000040u, c, color, cursor, baseline + 1u, depth);
        font = r_u32(0x800A5F68u);
        if (r_u8(font + 5u * c + 4u) != 1u && r_u8(font + 5u * c + 4u) != 6u)
            draft_call_adapter(0x8004328Cu, font, 0x64000040u, c, color, cursor + 1u, baseline + 2u, depth);
        cursor += fixed_width ? 15u : r_u8(r_u32(0x800A5F68u) + 5u * c + 2u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(cursor - origin));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80056288
uint32 sub_80056288(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 timer = r_u32(object + 80u), result = 0xFFFFFFFFu;
    if ((int32)timer > 0)
        w_u32(object + 80u, timer - 1u);
    if (!r_u32(object + 80u))
    {
        uint32 state = r_u8(object + 90u);
        w_u32(object + 80u, 0xFFFFFFFFu);
        if (state == 7u)
        {
            // TODO The original null callback has no observable effects
            w_u16(object + 114u, 4u);
            w_u32(object, 0x80045510u);
            if (r_u8(object + 12u) >= 4u)
                start_blast_wave(object);
        }
        else
        {
            --traffic_scan.active;
            if (r_u8(object + 12u) >= 4u)
                start_blast_wave(object);
            deactivate_actor(object);
        }
        if (scene_actors.mission_target == object)
            select_mission_target(NULL);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005792C
uint32 sub_8005792C(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 state = r_u8(object + 90u), result = 7u, i;
    if (state == 7u)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    // TODO Bind voice cleanup and graph membership helper
    sound_stop_loop(&object->voice);
    for (i = 0; i < 2u; ++i)
    {
        uint32 node = r_u16(object + 64u + 2u * i);
        uint32 index = find_vehicle_lane(node, object);
        if (index != 0xFFFFFFFFu)
        {
            *road_link(node, index) |= 0xFFFFF000u;
        }
    }
    state = r_u8(object + 90u);
    result = (state - 1u) < 2u;
    if (state == 6u || state - 3u < 2u || state == 5u || result)
    {
        ROAD_NODE *entry = road_node(r_u16(object + 64u));
        result = entry->flags & 0xFFFFFEFFu;
        entry->flags = result;
    }
    w_u32(object + 80u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800707D4
uint32 sub_800707D4(uint32 buttons)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 original = r_u32(0x800A6460u), fallback = original, retry = 0u, result;
    uint32 forward = buttons & 0x4000u, backward = buttons & 0x1000u;
    do
    {
        uint32 current, menu, target, valid;
        if (forward)
            w_u32(0x800A6460u, r_u32(0x800A6460u) + 1u);
        else if (!backward && retry)
        {
            result = (uint32)draft_call_adapter(0x80070938u, fallback);
            w_u32(0x800A6460u, result);
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        }
        if (backward)
            w_u32(0x800A6460u, r_u32(0x800A6460u) - 1u);
        current = r_u32(0x800A6460u);
        menu = r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu));
        target = r_u32(menu + 16u * current);
        // TODO Bind menu-item availability
        valid = (uint32)draft_call_adapter(0x80070A0Cu, target);
        if (valid)
        {
            retry = 0u;
            if ((int32)current < 0 || current == r_u32(0x800A75C4u))
                w_u32(0x800A6460u, fallback);
        }
        else
        {
            retry = 1u;
            if ((int32)current < 0 || current == r_u32(0x800A75C4u))
            {
                w_u32(0x800A6460u, fallback);
                retry = 0u;
            }
        }
    } while (retry);
    result = r_u32(0x800A6460u);
    if (original != result)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(29u, 2048u, 255u, NULL)));
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80030040
uint32 sub_80030040(uint32 output, uint32 previous, uint32 position, uint32 offsets)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(24u), candidate = temporary + 12u, i, mask = 1u, result = 0u;
    w_u16(output + 96u, 0u);
    w_u16(output + 98u, 0u);
    for (i = 0; i < 3u; ++i)
        w_u32(temporary + 4u * i, r_u32(previous + 4u * i));
    clip_segment_to_map(temporary, position);
    for (i = 0; i < 3u; ++i)
        w_u32(temporary + 4u * i, r_u32(position + 4u * i));
    w_u32(candidate + 4u, r_u32(position + 4u));
    for (i = 0; i < 8u; ++i, mask = (mask * 2u) & 255u)
    {
        uint32 offset = offsets + 8u * i;
        w_u32(candidate, r_u32(position) + (uint32)(int32)(int16)r_u16(offset));
        w_u32(candidate + 8u, r_u32(position + 8u) + (uint32)(int32)(int16)r_u16(offset + 4u));
        if (clip_segment_to_map(temporary, candidate) << 16)
        {
            uint32 hit = output + 12u * i;
            result = i + 1u;
            if (i >= 4u)
                w_u16(output + 96u, (uint16)(r_u16(output + 96u) & 15u));
            w_u16(output + 96u, (uint16)(r_u16(output + 96u) | mask));
            w_u32(hit, r_u32(temporary));
            w_u32(hit + 8u, r_u32(temporary + 8u));
            if (r_u32(temporary))
                w_u32(position, r_u32(candidate) - (uint32)(int32)(int16)r_u16(offset));
            if (r_u32(temporary + 8u))
                w_u32(position + 8u, r_u32(candidate + 8u) - (uint32)(int32)(int16)r_u16(offset + 4u));
            w_u32(temporary, r_u32(position));
            w_u32(temporary + 8u, r_u32(position + 8u));
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8004E80C
uint32 sub_8004E80C(uint32 object, uint32 motion, uint32 previous)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(16u), result, x, y, z, model;
    int32 hit;
    x = r_u32(previous);
    y = r_u32(previous + 4);
    z = r_u32(previous + 8);
    w_u32(temporary, x);
    w_u32(temporary + 4, y);
    w_u32(temporary + 8, z);
    model = r_u16(object + 32);
    model = collision_shape_id(model);
    build_collision_outline(object, 0x800A6EF8, model);
    result = sub_80030040(0x800A6F38u, temporary, object + 20u, 0x800A6EF8u) << 16;
    hit = (int32)result >> 16;
    if (hit)
    {
        if (!r_u8(object + 88u))
        {
            x = r_u32(object + 128);
            y = r_u32(object + 132);
            z = r_u32(object + 136);
            w_u32(object + 20, x);
            w_u32(object + 24, y);
            w_u32(object + 28, z);
            draft_call_adapter(0x8004C8A8u, object);
        }
        x = r_u32(motion) << 8;
        z = r_u32(motion + 8) << 8;
        w_u32(motion + 8, z);
        w_u32(motion, x);
        // TODO Bind wall motion adjustment
        reflect_motion(r_u32(0x800A6F38u + 12u * ((uint32)hit - 1u)), r_u32(0x800A6F40u + 12u * ((uint32)hit - 1u)), motion, motion + 8u);
        x = r_u32(motion);
        z = r_u32(motion + 8);
        w_u32(motion, (uint32)((sint32)x >> 8));
        w_u32(motion + 8, (uint32)((sint32)z >> 8));
        result = r_u8(0x800A6F98);
        w_u8(object + 88u, (uint8)result);
    }
    else
        w_u8(object + 88u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

void rotate_collision_corners(uint32 object, const COLLISION_SHAPE *shape, uint32 output)
{
    FUNCTION_MARKER(0x80029EECu, "1.EXE");
    uint32 i, j, command[3] = {0x486012u, 0x48E012u, 0x496012u};
    uint32 reverse = (int16)r_u16(object + 44u) < 0;
    uint32 slots[4] = {reverse ? 1u : 0u, reverse ? 0u : 1u, reverse ? 3u : 2u, reverse ? 2u : 3u};
    for (i = 0; i < 5u; ++i)
    {
        xport_gte_write_control(i, r_u32(object + 36u + 4u * i));
    }
    for (i = 0; i < 6u; ++i)
    {
        xport_gte_write_data(i, shape->corners[i / 2].words[i & 1]);
    }
    for (i = 0; i < 3u; ++i)
    {
        draft_gte_command_adapter(command[i]);
        for (j = 0; j < 3u; ++j)
        {
            w_u16(output + 8u * slots[i] + 2u * j, (uint16)xport_gte_read_data(9u + j));
        }
    }
    xport_gte_write_data(0u, shape->corners[3].words[0]);
    xport_gte_write_data(1u, shape->corners[3].words[1]);
    draft_gte_command_adapter(0x486012u);
    for (j = 0; j < 3u; ++j)
    {
        w_u16(output + 8u * slots[3] + 2u * j, (uint16)xport_gte_read_data(9u + j));
    }
}

// FUNCTION_MARKER sub_80049FBC
uint32 sub_80049FBC(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 entity = r_u32(object);
    w_u32(0x800A6FD0u, 0u);
    while ((uint32)(int32)(int16)r_u16(entity + 188u) < roads.node_count)
    {
        ROAD_NODE *node;
        uint32 packed, distance;
        if ((int32)r_u32(0x800A6FD0u) >= 20)
            break;
        // TODO Bind waypoint lookup and vector length
        node = route_node((uint32)r_s16(entity + 188u));
        w_u32(object + 12u, (node->position & 0x3FFu) << 9);
        node = route_node((uint32)r_s16(r_u32(object) + 188u));
        w_u32(object + 20u, ((node->position >> 10) & 0x3FFu) << 9);
        entity = r_u32(object);
        distance = vector_length(r_u32(entity + 20u) - r_u32(object + 12u), r_u32(entity + 28u) - r_u32(object + 20u));
        if ((int32)distance < (int32)r_u32(r_u32(object) + 80u))
        {
            node = route_node((uint32)r_s16(r_u32(object) + 188u));
            packed = node->position;
            w_u32(object + 16u, 0u - 256u * ((packed >> 20) & 255u));
            entity = r_u32(object);
            w_u32(0x800A6FD4u, vector_bearing(r_u32(object + 12u) - r_u32(entity + 20u), r_u32(object + 20u) - r_u32(entity + 28u)));
            if (!draft_call_adapter(0x80049AC0u, object, (uint32)(int32)(int16)r_u16(0x800A6FD4u)))
            {
                entity = r_u32(object);
                w_u32(entity + 80u, distance);
                w_u16(entity + 170u, r_u16(entity + 188u));
            }
        }
        entity = r_u32(object);
        w_u16(entity + 188u, (uint16)(r_u16(entity + 188u) + 1u));
        w_u32(0x800A6FD0u, r_u32(0x800A6FD0u) + 1u);
    }
    entity = r_u32(object);
    w_u16(entity + 112u, 0u);
    w_u8(entity + 199u, 1u);
    w_u8(entity + 87u, 1u);
    w_u16(entity + 114u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(entity));

    draft_scratch_release(native_stack_mark);
}

static void d01_link(uint32 cursor, uint32 table, uint32 bias, uint32 depth, uint32 length)
{
    uint32 link = table + 4u * bias + 4u * (uint32)((int32)depth >> 3);
    w_u32(cursor, (r_u32(link) & 0xFFFFFFu) | (length << 24));
    w_u32(link, (r_u32(link) & 0xFF000000u) | (cursor & 0xFFFFFFu));
}

uint32 draw_gouraud_quads(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001A660u, "1.EXE");

    while (count--)
    {
        const GOURAUD_QUAD *face = (const GOURAUD_QUAD *)source;
        source += 6;
        uint32 depth;
        load_model_triangle(model_vertex(vertices, face->corner[0].point), model_vertex(vertices, face->corner[1].point), model_vertex(vertices, face->corner[2].point));
        xport_gte_execute(0x280030u);
        xport_gte_write_data(0u, model_vertex(vertices, face->corner[3].point)->words[0]);
        xport_gte_write_data(1u, model_vertex(vertices, face->corner[3].point)->words[1]);
        xport_gte_execute(0x1400006u);
        if ((sint32)xport_gte_read_data(24u) >= 0)
        {
            xport_gte_execute(0x158002Du);
            depth = xport_gte_read_data(7u);
            if (depth)
            {
                w_u32(cursor + 8u, xport_gte_read_data(12u));
                w_u32(cursor + 16u, xport_gte_read_data(13u));
                w_u32(cursor + 24u, xport_gte_read_data(14u));
                xport_gte_execute(0x180001u);
                load_model_triangle(model_vertex(vertices, face->corner[0].normal), model_vertex(vertices, face->corner[1].normal), model_vertex(vertices, face->corner[2].normal));
                xport_gte_write_data(6u, face->color);
                w_u32(cursor + 32u, xport_gte_read_data(14u));
                xport_gte_execute(0x118043Fu);
                xport_gte_write_data(0u, model_vertex(vertices, face->corner[3].normal)->words[0]);
                xport_gte_write_data(1u, model_vertex(vertices, face->corner[3].normal)->words[1]);
                w_u32(cursor + 4u, xport_gte_read_data(20u));
                w_u32(cursor + 12u, xport_gte_read_data(21u));
                w_u32(cursor + 20u, xport_gte_read_data(22u));
                xport_gte_execute(0x108041Bu);
                d01_link(cursor, ordering_table, depth_bias, depth, 8u);
                w_u32(cursor + 28u, xport_gte_read_data(22u));
                cursor += 36u;
            }
        }
    }
    *next_source = source;
    return cursor;
}

uint32 draw_rotated_gouraud_quads(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    FUNCTION_MARKER(0x8001B76Cu, "1.EXE");

    uint32 saved[5], i;
    xport_gte_write_data(6u, 0x3C808080u);
    for (i = 0; i < 5u; ++i)
    {
        saved[i] = draft_gte_control_adapter(i);
    }
    // TODO Original also reads translation controls without restoring them
    for (i = 5u; i < 8u; ++i)
    {
        draft_gte_control_adapter(i);
    }
    while (count--)
    {
        const SHADED_TEXTURED_QUAD *face = (const SHADED_TEXTURED_QUAD *)source;
        source += 9;
        uint32 depth;
        load_model_triangle(model_vertex(vertices, face->corner[0].point), model_vertex(vertices, face->corner[1].point), model_vertex(vertices, face->corner[2].point));
        xport_gte_execute(0x280030u);
        xport_gte_write_data(0u, model_vertex(vertices, face->corner[3].point)->words[0]);
        xport_gte_write_data(1u, model_vertex(vertices, face->corner[3].point)->words[1]);
        xport_gte_execute(0x158002Du);
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) >= 0)
            {
                w_u32(cursor + 8u, xport_gte_read_data(12u));
                w_u32(cursor + 20u, xport_gte_read_data(13u));
                w_u32(cursor + 32u, xport_gte_read_data(14u));
                xport_gte_execute(0x180001u);
                load_model_triangle(model_vertex(vertices, face->corner[0].normal), model_vertex(vertices, face->corner[1].normal), model_vertex(vertices, face->corner[2].normal));
                w_u32(cursor + 44u, xport_gte_read_data(14u));
                xport_gte_execute(0xF80416u);
                uv[0].word = (uint16)face->uv[0];
                uv[2].word = (uint16)face->uv[1];
                XASSERT(scene_actors.lit.draw);
                if (!scene_actors.lit.draw)
                    abort();
                load_rotation(&scene_actors.lit.draw->rotation);
                xport_gte_execute(0x486012u);
                uv[6].word = face->uv[2];
                uv[8].word = face->uv[3];
                uv[0].channel[0] = (uint8)(((sint16)xport_gte_read_data(9u) >> 6) + 64);
                xport_gte_execute(0x48E012u);
                xport_gte_write_data(0u, model_vertex(vertices, face->corner[3].normal)->words[0]);
                xport_gte_write_data(1u, model_vertex(vertices, face->corner[3].normal)->words[1]);
                uv[2].channel[0] = (uint8)(((sint16)xport_gte_read_data(9u) >> 6) + 64);
                xport_gte_execute(0x496012u);
                w_u32(cursor + 12u, (face->uv[0] & 0xFFFF0000u) | uv[0].word);
                uv[6].channel[0] = (uint8)(((sint16)xport_gte_read_data(9u) >> 6) + 64);
                xport_gte_execute(0x486012u);
                w_u32(cursor + 24u, (face->uv[1] & 0xFFFF0000u) | uv[2].word);
                uv[8].channel[0] = (uint8)(((sint16)xport_gte_read_data(9u) >> 6) + 64);
                for (i = 0; i < 5u; ++i)
                {
                    xport_gte_write_control(i, saved[i]);
                }
                w_u32(cursor + 4u, xport_gte_read_data(20u));
                w_u32(cursor + 16u, xport_gte_read_data(21u));
                w_u32(cursor + 28u, xport_gte_read_data(22u));
                xport_gte_execute(0xE80413u);
                w_u32(cursor + 48u, uv[8].word);
                w_u32(cursor + 36u, uv[6].word);
                d01_link(cursor, ordering_table, depth_bias, depth, 12u);
                w_u32(cursor + 40u, xport_gte_read_data(22u));
                cursor += 52u;
            }
        }
    }
    *next_source = source;
    return cursor;
}

// FUNCTION_MARKER sub_8006F950
uint32 sub_8006F950(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 row = 30u, index = 0u, entry, menu = r_u32(0x80091EE0u + 12u * object);
    uint32 title = r_u32(0x800A8B38u + 4u * r_u16(0x80091ED8u + 12u * object));
    w_u32(0x800A75C8u, 0u);
    sub_80043820(title, 0x7F7F7Fu, 28u, 18u, 100u, 0u);
    while ((entry = r_u32(menu + 16u * index)) != 0u)
    {
        // TODO Bind menu-entry filtering and string selection
        if (draft_call_adapter(0x80070A0Cu, entry))
        {
            uint32 color = r_u32(0x800A6460u) == index ? 0x7F7F7Fu : 0x4F4F4Fu;
            uint32 strings = r_u32(0x800A8B38u + 4u * r_u16(0x80091EDAu + 12u * object));
            uint32 text, width;
            uint32 action = r_u16(menu + 16u * index + 12u);
            if (action == 33u || action == 40u || action == 41u)
            {
                const char *label = action == 41u ? "SAVE GAME" : "LOAD GAME";
                text = draft_scratch_adapter(10u);
                for (uint32 letter = 0u; letter < 10u; ++letter)
                    w_u8(text + letter, label[letter]);
            }
            else
                text = (uint32)draft_call_adapter(0x8006F554u, strings, index);
            row += entry == 265u ? 18u : 12u;
            width = sub_80043820(text, color, 30u, row, 100u, 0u);
            if ((int32)r_u32(0x800A75C8u) < (int32)width)
                w_u32(0x800A75C8u, width);
        }
        ++index;
        menu = r_u32(0x80091EE0u + 12u * object);
    }
    w_u32(0x800A75C4u, index);
    const char *notice = ad_save_notice(object);
    if (notice)
    {
        uint32 text = draft_scratch_adapter(32u), i = 0u;
        do
        {
            w_u8(text + i, notice[i]);
        } while (notice[i++] && i < 31u);
        w_u8(text + 31u, 0u);
        sub_80043820(text, 0x7F7F7Fu, 30u, row + 24u, 100u, 0u);
    }
    queue_blended_tile(199u, 0x3F3F3Fu, 2u, -140, -120, 50u, 240u);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)queue_blended_tile(200u, r_u32(0x80092054u + 4u * map_objects.number), 2u, -160, -120, 320u, 240u)));

    draft_scratch_release(native_stack_mark);
}

static uint32 contains_surface_point(const TERRAIN_SURFACE *polygon, uint32 x, uint32 z, uint32 bx, uint32 bz)
{
    uint32 px[4], pz[4], i;
    px[0] = bx + (uint32)(sint32)polygon->x;
    pz[0] = bz + (uint32)(sint32)polygon->z;
    for (i = 1; i < 4u; ++i)
    {
        px[i] = bx + (uint32)(sint32)polygon->corners[i - 1].x;
        pz[i] = bz + (uint32)(sint32)polygon->corners[i - 1].z;
    }
    for (i = 0; i < 4u; ++i)
    {
        uint32 j = (i + 1u) & 3u;
        if ((int32)((pz[i] - pz[j]) * (x - px[j]) + (px[j] - px[i]) * (z - pz[j])) < 0)
            return 0u;
    }
    return 1u;
}

static int32 d01_div(uint32 numerator, uint32 denominator)
{
    if (!denominator || (denominator == 0xFFFFFFFFu && numerator == 0x80000000u))
        abort();
    return (int32)numerator / (int32)denominator;
}

// FUNCTION_MARKER sub_8002FC90
uint32 sub_8002FC90(uint32 object, uint32 output, uint32 corners, uint32 update_flag)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i, result = 0u;
    const COLLISION_SHAPE *model = collision_shape(collision_shape_id(r_u16(object + 32u)));
    uint32 vertical = (uint32)((int16)model->height >> 1) - 256u;
    for (i = 4u; i > 0u;)
    {
        uint32 corner = corners + 8u * --i;
        uint32 x = r_u32(object + 20u) + (uint32)(int32)(int16)r_u16(corner);
        uint32 z = r_u32(object + 28u) + (uint32)(int32)(int16)r_u16(corner + 4u);
        uint32 bx = x & 0xFFFFF000u, bz = z & 0xFFFFF000u;
        uint32 cell = (uint32)((sint32)z >> 12) * 80u + (uint32)((sint32)x >> 12);
        const TERRAIN_BAND *band = first_terrain_band(cell);
        uint32 list;
        const TERRAIN_SURFACE *polygon = NULL;
        for (;;)
        {
            band = select_terrain_band(band, 0u - (vertical + r_u32(object + 24u)));
            list = band->surfaces;
            result = band->height_flags & 0x8000u;
            if (list != 0xFFFFu)
            {
                for (;;)
                {
                    uint32 tag = map_objects.surface_lists[list];
                    polygon = &map_objects.surfaces[tag & 0x7FFFu];
                    if (contains_surface_point(polygon, x, z, bx, bz))
                        break;
                    polygon = NULL;
                    if (tag & 0x8000u)
                        break;
                    ++list;
                }
            }
            if (polygon)
                break;
            ++band;
            if (result)
            {
                w_u16(output + 2u * i, 0u);
                break;
            }
        }
        if (polygon)
        {
            uint32 nx = (uint32)(int32)polygon->nx, ny = (uint32)(int32)polygon->ny, nz = (uint32)(int32)polygon->nz;
            uint32 plane = 0u - (nx * (x - bx - (uint32)(int32)polygon->x) + nz * (z - bz - (uint32)(int32)polygon->z));
            uint32 flags = polygon->flags;
            w_u16(output + 2u * i, (uint16)((uint32)d01_div(plane, ny) + (uint32)(int32)polygon->height));
            w_u8(output + 8u + i, (uint8)flags);
            result = flags >> 15;
            if ((int16)update_flag)
                map_window.requested_layer = result;
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8004E954
uint32 sub_8004E954(uint32 object)
{
    const COLLISION_SHAPE *model;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(80u), motion = temporary, previous = temporary + 16u, normal = temporary + 32u, tag = temporary + 40u, desired = temporary + 48u;
    uint32 result, height, ground, old_angle, x, y, z, index;
    // TODO Bind vehicle mode update
    result = (uint32)draft_call_adapter(0x8004D04Cu, object);
    if (result)
    {
        if ((int32)result >= 0)
        {
            w_u32(object, 0x80029968u);
            return draft_scratch_result(native_stack_mark, (uint64)(0x80029968u));
        }
        w_u32(object, 0x8004EC84u);
    }
    w_u16(tag, 0);
    old_angle = r_u16(object + 182u);
    x = r_u32(object + 128);
    y = r_u32(object + 132);
    z = r_u32(object + 136);
    w_u32(previous, x);
    w_u32(previous + 4, y);
    w_u32(previous + 8, z);
    w_u32(0x800A6EF4u, previous);
    w_u32(0x800A6F9Cu, object);
    w_u16(0x800A6FB4, 0);
    sub_8004BC94(0x800A6F9Cu);
    w_u32(motion, r_u32(object + 100u));
    w_u32(motion + 8u, r_u32(object + 104u));
    ground = terrain_height(object + 20u, normal, tag, NULL);
    if (ground)
    {
        ground = 0u - ground;
        w_u32(object + 276u, 0u);
    }
    else
    {
        ground = r_u32(object + 24u) + 1200u;
        w_u32(object + 276u, r_u32(object + 276u) + 1u);
    }
    if ((int32)r_u32(object + 276u) >= 1801)
        draft_call_adapter(0x8004BC18u, object);
    index = r_u16(object + 32);
    index = collision_shape_id(index);
    model = collision_shape(index);
    height = (uint32)((int16)model->height / 2) + r_u32(object + 24u);
    result = height - ground;
    if ((int32)result < 0)
        result = 0u - result;
    if (r_u8(object + 198u) == 12u)
        draft_call_adapter(0x80048F9Cu, object + 20u, motion, object + 182u, 12u);
    else if ((int32)result >= 273)
    {
        uint32 speed = r_u16(object + 178u);
        w_u32(0x800A6FC4u, speed);
        speed = r_u16(object + 178);
        w_u32(0x800A6FB8u, object);
        w_u32(0x800A6FC0u, motion);
        w_u32(0x800A6FC8u, speed >> 6);
        w_u32(desired, r_u32(object + 92u));
        z = r_u32(object + 96);
        w_u32(0x800A6FBCu, desired);
        w_u32(desired + 8, z);
        draft_call_adapter(0x80047CF0u, 0x800A6FB8u);
    }
    if (r_u8(object + 196u) == 6u)
    {
        int32 h;
        index = r_u16(object + 32);
        index = collision_shape_id(index);
        model = collision_shape(index);
        h = model->height;
        adjust_altitude(object, ground, (uint32)(-h / 2), 1u);
    }
    else
        adjust_altitude(object, ground, 0u - 1200u, 0u);
    sub_8004E80C(object, motion, previous);
    if (r_u8(object + 12u) < 4u)
        sound_stop_loop(&object->voice);
    else
    {
        draft_call_adapter(0x8004E6A4u, object, (uint32)(int32)(int16)old_angle);
        index = r_u16(object + 32);
        index = collision_shape_id(index);
        model = collision_shape(index);
        queue_actor_contact(object, (uint32)model->height, 2u, 1u, previous);
        sound_start_loop(object, &object->voice, 1024u, 18u);
    }
    w_u32(object + 100u, r_u32(motion));
    w_u32(object + 104u, r_u32(motion + 8u));
    result = r_u32(object + 20);
    y = r_u32(object + 24);
    z = r_u32(object + 28);
    w_u32(object + 128, result);
    w_u32(object + 132, y);
    w_u32(object + 136, z);
    return draft_scratch_result(native_stack_mark, (uint64)result);

    draft_scratch_release(native_stack_mark);
}

static uint32 d01_length(uint32 x, uint32 z)
{
    return vector_length(x, z);
}

static uint32 d01_waypoint_x(const ROAD_NODE *node)
{
    return (node->position & 0x3FFu) << 9;
}

static uint32 d01_waypoint_z(const ROAD_NODE *node)
{
    return ((node->position >> 10) & 0x3FFu) << 9;
}

static int32 d01_angle_delta(uint32 value)
{
    value &= 4095u;
    return value >= 2049u ? (int32)value - 4096 : (int32)value;
}

uint32 choose_route_node(uint32 object, uint32 position)
{
    FUNCTION_MARKER(0x80047788u, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    ROAD_NODE *previous = route_node(r_u16(object + 172u)), *current = route_node(r_u16(object + 174u));
    uint32 distance0 = d01_length(r_u32(position) - d01_waypoint_x(previous), r_u32(position + 8u) - d01_waypoint_z(previous));
    uint32 distance = d01_length(r_u32(position) - d01_waypoint_x(current), r_u32(position + 8u) - d01_waypoint_z(current));
    uint32 degree = current->flags & 15u, i, candidate;
    int32 best_angle = 2048, selected;
    int16 angle;
    if (!degree)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int32)(int16)r_u16(object + 174u)));
    selected = (int16)(game_random() % degree);
    angle = (int16)vector_bearing(r_u32(position) - r_u32(object + 20u), r_u32(position + 8u) - r_u32(object + 28u));
    if ((int32)(distance - distance0) >= 513 && (int8)r_u8(object + 85u) <= 0)
        w_u8(object + 85u, 2u);
    if ((int8)r_u8(object + 85u) > 0)
        angle = (int16)(angle + 2048);
    for (i = 0u; i < (current->flags & 15u); ++i)
    {
        ROAD_NODE *node = route_node(route_neighbor((uint32)(int32)(int16)r_u16(object + 174u), i));
        uint32 x = d01_waypoint_x(node);
        uint32 z = d01_waypoint_z(route_node(route_neighbor((uint32)(int32)(int16)r_u16(object + 174u), i)));
        uint32 next_distance = d01_length(r_u32(position) - x, r_u32(position + 8u) - z);
        int32 delta = d01_angle_delta((uint32)angle - vector_bearing(x - d01_waypoint_x(current), z - d01_waypoint_z(current)));
        int32 absolute = delta < 0 ? -delta : delta, best = best_angle < 0 ? -best_angle : best_angle;
        candidate = route_neighbor((uint32)(int32)(int16)r_u16(object + 174u), i);
        if (absolute < best && candidate != (uint32)(int32)(int16)r_u16(object + 172u) && (route_node(candidate)->flags & 15u))
        {
            distance = next_distance;
            selected = (int16)i;
            best_angle = delta;
        }
        else if ((int32)next_distance < (int32)distance && candidate != (uint32)(int32)(int16)r_u16(object + 172u) && (route_node(candidate)->flags & 15u))
        {
            selected = (int16)i;
            distance = next_distance;
        }
    }
    if (r_u32(object + 144u) && (int16)r_u16(object + 190u) < 0)
    {
        uint32 temporary = draft_scratch_adapter(12u);
        int32 n;
        for (n = 0; n < (int32)mission_routes.node_count; ++n)
        {
            uint32 index = (uint32)(int32)(int16)(-1 - n);
            uint32 x = d01_waypoint_x(route_node(index)), z = d01_waypoint_z(route_node(index));
            uint32 next_distance = d01_length(r_u32(position) - x, r_u32(position + 8u) - z);
            w_u32(temporary, x);
            w_u32(temporary + 4u, r_u32(object + 24u));
            w_u32(temporary + 8u, z);
            if ((int32)next_distance < (int32)distance && ((uint32)segment_clear_path(temporary, object + 20u, 0u) << 16))
            {
                selected = (int16)index;
                distance = next_distance;
            }
        }
    }
    if (selected >= 0)
    {
        uint32 index = (uint32)selected;
        ROAD_NODE *node = route_node(route_neighbor((uint32)(int32)(int16)r_u16(object + 174u), index));
        uint32 x = d01_waypoint_x(node), z = d01_waypoint_z(route_node(route_neighbor((uint32)(int32)(int16)r_u16(object + 174u), index)));
        int32 delta = d01_angle_delta(r_u16(object + 182u) - vector_bearing(x - d01_waypoint_x(current), z - d01_waypoint_z(current)));
        if (d01_length(x, z) < distance || (delta < 0 ? -delta : delta) >= 769)
        {
            if ((previous->flags & 15u) < 3u && !game_random())
            {
                uint32 override = r_u16(object + 172u);
                if (override < degree)
                    selected = (sint16)override;
            }
        }
        return draft_scratch_result(native_stack_mark, (uint64)(route_neighbor((uint32)(int32)(int16)r_u16(object + 174u), (uint32)(int32)selected)));
    }
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)selected));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800563AC
uint32 sub_800563AC(uint32 object)
{
    const COLLISION_SHAPE *model;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(76u), old_position = temporary, normal = temporary + 16u, tag = temporary + 24u, point = temporary + 32u, normal2 = temporary + 48u, tag2 = temporary + 56u;
    uint32 i, active = 0u, vertical, ground, speed, turn_step, angle, direction, movement;
    int32 target = (r_u8(object + 91u) & 1u) ? 0 : -5120;
    for (i = 0; i < 3u; ++i)
        w_u32(old_position + 4u * i, r_u32(object + 20u + 4u * i));
    speed = r_u16(object + 10u);
    if (((int32)(speed << 16) >> 24) != (target >> 8))
    {
        uint32 numerator = (uint32)((int16)speed >= target ? 6720u : 11520u) * frame_ticks;
        uint32 step = (uint32)d01_div(numerator, r_u32(0x800A56C0u));
        w_u16(object + 10u, (uint16)((int16)speed >= target ? speed - step : speed + step));
    }
    if (r_u8(object + 91u) || r_u32(object + 84u))
        active = 1u;
    model = collision_shape(collision_shape_id(r_u16(object + 32u)));
    if ((int16)r_u16(object + 10u) < 255)
    {
        uint32 old_angle = r_u16(object + 78u), scale = (frame_ticks << 8), product;
        int32 delta = d01_angle_delta(r_u16(object + 76u) - old_angle), absolute = delta < 0 ? -delta : delta;
        vertical = (uint32)((int16)model->height >> 1);
        product = (absolute < 1025 ? 7680u : 10240u) * scale;
        turn_step = (uint32)d01_div(60u * (uint32)((int32)product >> 16), r_u32(0x800A56C0u));
        angle = vector_bearing(r_u32(object + 68u) - r_u32(object + 20u), r_u32(object + 72u) - r_u32(object + 28u));
        direction = (r_u8(object + 91u) & 128u) ? angle - r_u16(object + 78u) : ((angle - r_u16(object + 76u)) & 4095u) + ((angle - r_u16(object + 78u)) & 4095u);
        delta = d01_angle_delta(direction);
        absolute = delta < 0 ? -delta : delta;
        if ((int16)turn_step >= absolute)
            w_u16(object + 78u, (uint16)(old_angle + (uint32)delta));
        else
            w_u16(object + 78u, (uint16)(old_angle + turn_step * (delta < 0 ? 0xFFFFFFFFu : 1u)));
        if (absolute >= 257 && (r_u8(object + 91u) & 128u))
        {
            movement = 0u;
            w_u16(object + 10u, 0u);
        }
        else
            movement = (uint32)d01_div(60u * (uint32)((int32)((uint32)r_u16(object + 10u) << 16) >> 24) * frame_ticks, r_u32(0x800A56C0u));
        w_u32(object + 80u, r_u32(object + 80u) + movement);
        angle = r_u16(object + 78u) & 4095u;
        product = (uint32)game_sine[angle] * movement;
        w_u32(object + 20u, r_u32(object + 20u) - (uint32)((int32)product >> 12));
        product = (uint32)game_cosine[angle] * movement;
        w_u32(object + 28u, r_u32(object + 28u) - (uint32)((int32)product >> 12));
        w_u32(object + 24u, r_u32(object + 24u) - vertical);
        ground = 0u - terrain_height(object + 20u, normal, tag, NULL);
        delta = (int32)(ground - r_u32(object + 24u));
        if ((delta < 0 ? 0u - (uint32)delta : (uint32)delta) < 512u)
            w_u32(object + 24u, ground - vertical);
        else
            w_u32(object + 24u, r_u32(object + 24u) + vertical);
        speed = (uint32)((int16)model->length >> 1);
        for (i = 0; i < 8u; ++i)
            w_u8(normal + i, 0u);
        w_u16(normal + 4u, (uint16)(0u - speed));
        camera_rotate_offset(object + 36u, normal, point);
        w_u32(point, r_u32(point) + r_u32(object + 20u));
        w_u32(point + 4u, r_u32(point + 4u) + ground - vertical);
        w_u32(point + 8u, r_u32(point + 8u) + r_u32(object + 28u));
        product = 0u - terrain_height(point, normal2, tag2, NULL);
        if (product)
        {
            int16 pitch = (int16)vector_bearing(product - ground, speed);
            int32 abs_pitch = pitch < 0 ? -pitch : pitch;
            if (abs_pitch >= 513)
                pitch = pitch < 0 ? -512 : 512;
            make_scene_rotation((uint32)(int32)pitch, old_angle + 2048u, (uint32)(((int16)r_u16(object + 78u) - (int16)old_angle) >> 1), object + 36u);
        }
    }
    if (r_u8(object + 12u) < 4u)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_stop_loop(&object->voice)));
    queue_actor_contact(object, (uint16)model->height, 1u, active, old_position);
    if (r_u8(object + 9u))
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_start_loop(object, &object->voice, 1000u, 42u)));
    speed = game_random();
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_start_loop(object, &object->voice, (speed & 0xFFFFu) % 1000u + 3596u, 11u)));

    draft_scratch_release(native_stack_mark);
}

static void d01_desired(uint32 context, uint32 source)
{
    uint32 x = r_u32(source);
    uint32 y = r_u32(source + 4);
    uint32 z = r_u32(source + 8);
    w_u32(context + 12, x);
    w_u32(context + 16, y);
    w_u32(context + 20, z);
}

static void d01_clear_route(uint32 entity)
{
    uint32 mode = r_u8(entity + 198u);
    ROAD_NODE *node;
    if (mode - 16u >= 2u && mode != 13u && (int8)r_u8(entity + 85u) <= 0)
    {
        if (mode != (mode >= 20u ? 29u : 18u))
            w_u8(entity + 198u, 0u);
    }
    node = route_node(r_u16(entity + 172u));
    node->flags &= ~0x200u;
    node = route_node(r_u16(entity + 174u));
    node->flags &= ~0x200u;
}

static uint32 d01_target_distance(uint32 entity, uint32 target)
{
    return d01_length(r_u32(target + 20u) - r_u32(entity + 20u), r_u32(target + 28u) - r_u32(entity + 28u));
}

static uint32 d01_target_heading(uint32 entity, uint32 target)
{
    return vector_bearing(r_u32(target + 20u) - r_u32(entity + 20u), r_u32(target + 28u) - r_u32(entity + 28u));
}

// FUNCTION_MARKER sub_8004BC94
uint32 sub_8004BC94(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ACTOR *target, *candidate;
    uint32 entity = r_u32(object), distance, heading, base, result, mode;
    if (!mission_actor(r_s16(entity + 164u))->mission_active)
        w_u16(entity + 164u, 0u);
    target = mission_actor(r_s16(entity + 164u));
    w_u32(object + 4u, target);
    distance = d01_target_distance(entity, target);
    w_u32(object + 8u, distance);
    base = ((int32)distance < 2048 && !r_u32(entity + 144u) && r_u8(entity + 197u) == 7u) ? r_u16(entity + 360u) : r_u16(entity + 182u);
    heading = d01_target_heading(entity, target);
    w_u16(object + 26u, (uint16)d01_angle_delta(heading - base));
    if (r_u32(entity + 144u))
    {
        w_u8(entity + 84u, 0u);
        w_u8(entity + 85u, 0u);
        candidate = nearest_opponent(entity, 0x4000u);
        if (candidate)
        {
            target = candidate;
            w_u32(object + 4u, target);
            w_u32(object + 8u, d01_target_distance(entity, target));
            heading = d01_target_heading(entity, target);
            w_u16(object + 26u, (uint16)d01_angle_delta(heading - base));
        }
        // TODO Bind the external movement-state transition
        if (r_u8(entity + 196u) != 6u)
            draft_call_adapter(0x8004AB4Cu, object);
        if (r_u8(entity + 198u) == 11u)
            return draft_scratch_result(native_stack_mark, (uint64)(11u));
    }
    switch (r_u8(entity + 196u))
    {
        case 0:
            w_u8(entity + 85u, 0u);
            w_u8(entity + 84u, 0u);
            if (r_u32(entity + 144u))
                goto proximity;
            d01_desired(object, target + 20u);
            if (r_u16(target + 58u) && r_u16(entity + 164u))
                goto valid_target;
            candidate = nearest_opponent(entity, 0x4000u);
            if (candidate)
            {
                target = candidate;
                w_u32(object + 4u, target);
                w_u32(object + 8u, d01_target_distance(entity, target));
                heading = d01_target_heading(entity, target);
                d01_desired(object, target + 20u);
            valid_target:
                if ((int32)r_u32(object + 8u) < 0x4000 && !sub_80049AC0(object, r_u16(entity + 182u)))
                {
                    d01_clear_route(entity);
                    goto finish_heading;
                }
            }
            else
            {
                w_u32(object + 8u, d01_length(r_u32(entity + 116u) - r_u32(entity + 20u), r_u32(entity + 124u) - r_u32(entity + 28u)));
                heading = vector_bearing(r_u32(entity + 116u) - r_u32(entity + 20u), r_u32(entity + 124u) - r_u32(entity + 28u));
            }
            d01_desired(object, entity + 116u);
            w_u32(object + 8u, d01_length(r_u32(entity + 116u) - r_u32(entity + 20u), r_u32(entity + 124u) - r_u32(entity + 28u)));
            if ((uint16)segment_clear_path(object + 12u, entity + 20u, 0u))
                w_u8(entity + 198u, 10u);
            else if (!r_u8(entity + 198u) || r_u8(entity + 198u) == 10u)
                w_u8(entity + 198u, 8u);
        finish_heading:
            w_u16(object + 26u, (uint16)d01_angle_delta(heading - base));
            sub_8004A17C(object);
            goto proximity;
        case 1:
            w_u8(entity + 85u, 0u);
            w_u8(entity + 84u, 0u);
            if (!r_u32(entity + 144u))
            {
                w_u8(entity + 198u, 10u);
                if (!r_u16(target + 58u) || !r_u16(entity + 164u))
                {
                    candidate = nearest_opponent(entity, 0x4000u);
                    if (candidate)
                    {
                        target = candidate;
                        w_u32(object + 4u, target);
                        w_u16(object + 26u, (uint16)d01_angle_delta(d01_target_heading(entity, target) - base));
                    }
                }
                w_u32(object + 8u, d01_length(r_u32(entity + 116u) - r_u32(entity + 20u), r_u32(entity + 124u) - r_u32(entity + 28u)));
                d01_desired(object, target + 20u);
                sub_8004A17C(object);
            }
            result = d01_target_distance(r_u32(object), r_u32(object + 4u)) < 0x4000u;
            goto proximity_result;
        case 2:
        case 3:
            mode = r_u8(entity + 196u);
            if (r_u32(entity + 144u))
                goto proximity;
            if (!r_u16(target + 58u) || !r_u16(entity + 164u))
            {
                candidate = nearest_opponent(entity, 0x4000u);
                if (candidate)
                {
                    target = candidate;
                    w_u32(object + 4u, target);
                    w_u32(object + 8u, d01_target_distance(entity, target));
                    heading = d01_target_heading(entity, target);
                    w_u16(object + 26u, (uint16)d01_angle_delta(heading - base));
                }
                else if (mode == 2u)
                    w_u16(object + 26u, (uint16)d01_angle_delta(heading - base));
            }
            d01_desired(object, target + 20u);
            if (mode == 2u && r_u8(entity + 198u) && (int32)r_u32(object + 8u) < 0x4000 && !sub_80049AC0(object, r_u16(entity + 182u)))
                d01_clear_route(entity);
            sub_8004A17C(object);
            goto proximity;
        case 5:
            target = mission_actor(r_s16(entity + 164u));
            w_u32(object + 4u, target);
            distance = d01_target_distance(entity, target);
            w_u32(object + 8u, distance);
            if ((int32)distance >= 6001 || !(uint16)segment_clear_path(target + 20u, entity + 20u, 0u))
                w_u8(entity + 199u, 1u);
            goto passive;
        case 4:
        passive:
            result = r_u32(entity + 144u);
            if (result)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
            w_u8(entity + 198u, 12u);
            return draft_scratch_result(native_stack_mark, (uint64)(12u));
        case 6:
            w_u8(entity + 198u, 12u);
            return draft_scratch_result(native_stack_mark, (uint64)(12u));
        case 7:
            target = mission_actor(r_s16(entity + 164u));
            w_u32(object + 4u, target);
            {
                int32 angle = d01_angle_delta(d01_target_heading(entity, target) - r_u16(entity + 182u));
                distance = d01_target_distance(entity, target);
                w_u32(object + 8u, distance);
                if (angle < 0)
                    angle = -angle;
                w_u32(entity + 80u, (int32)distance < 16385 || angle < 1281 ? 1u : 0xFFFFFFFFu);
            }
            if (!r_u32(entity + 144u))
                w_u8(entity + 198u, 12u);
            return draft_scratch_result(native_stack_mark, (uint64)(12u));
        default:
            goto impact;
    }
proximity:
    result = r_s32(object + 8u) < 0x4000;
proximity_result:
    if (!result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    entity = r_u32(object);
    target = r_u32(object + 4u);
    result = (uint32)(int32)(int16)r_u16(entity + 70u);
    if ((int16)r_u16(target + 70u) == (int32)result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    result = r_u8(target + 64u);
    if (!result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
impact:
    // TODO Bind collision damage and target destruction boundaries
    distance = (uint32)draft_call_adapter(0x8004915Cu, object);
    result = distance << 16;
    if (!result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    entity = r_u32(object);
    target = r_u32(object + 4u);
    uint32 damage_kind = (uint32)(int32)(int16)(distance - 1);
    if (r_u8(entity + 12u) >= 4u)
    {
        fire_weapon(entity, damage_kind);
        draft_scratch_release(native_stack_mark);
        return 0;
    }
    if (target != mission_targets.player && !r_u8(entity + 12u))
    {
        result = r_u8(target + 12u);
        if (!result)
        {
            uint32 damage = (uint32)apply_weapon_damage(&target->armor, damage_kind);
            target = r_u32(object + 4u);
            w_u16(target + 58u, r_u16(target + 58u) - damage);
            target = r_u32(object + 4u);
            result = (uint32)(int32)(int16)r_u16(target + 58u);
            if ((int32)result <= 0)
            {
                w_u16(target + 58u, 0u);
                draft_call_adapter(0x8004D8B4u, target);
                entity = r_u32(object);
                queue_message((uint32)r_s16(entity + 74u), (uint32)r_s16(entity + 68u), 1u);
                result = 0x80045510u;
                w_u32(r_u32(object + 4u), result);
            }
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}
