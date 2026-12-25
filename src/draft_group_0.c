#include "player_state.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "object_heap.h"
#include "ambient_spawn.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"
#include <stdlib.h>

// FUNCTION_MARKER sub_800376C0
void sub_800376C0(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    w_u32(0x800A87F0u, 0u);
    w_u32(0x800A9A3Cu, 0u);

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005E198
uint32 sub_8005E198(uint32 mode)
{
    uint32 native_stack_mark = draft_scratch_mark();

    if (!r_u8(0x800A7E84u))
    {
        w_u8(0x800A7E82u, 1u);
        w_u8(0x800A7E83u, (uint8)mode);
        w_u8(0x800A7E80u, (uint8)mode);
    }
    else if (!r_u8(0x800A7E83u))
    {
        w_u8(0x800A7E82u, 1u);
        w_u8(0x800A7E83u, 1u);
        w_u8(0x800A7E80u, 1u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005E2BC
uint32 sub_8005E2BC(uint32 mode)
{
    if ((sint32)mode < 0)
        mode = 0u;
    if ((sint32)mode >= 4)
        mode = 3u;
    if (r_u8(0x800A7E83u) >= mode)
        return 0u;
    sub_8005E198(mode);
    w_u16(0x800A7E7Au, 50u);
    return 50u;
}

// FUNCTION_MARKER sub_8005E258
uint32 sub_8005E258(uint32 mode)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 current;
    if ((int32)mode < 0)
        mode = 0u;
    if ((int32)mode >= 4)
        mode = 3u;
    current = r_u8(0x800A7E83u);
    if (current == mode)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    if (current < mode)
        return draft_scratch_result(native_stack_mark, (uint64)(sub_8005E198(mode)));
    // TODO Bind the decreasing camera-mode helper
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005E200u, mode)));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005BEEC
uint32 sub_8005BEEC(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 y = r_u32(object + 132u);
    // TODO Bind the integer vector-length helper
    uint32 result = vector_length(r_u32(object + 128u), r_u32(object + 136u));
    result = vector_length(result, y);
    w_u16(object + 124u, (uint16)result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005B6B4
uint32 sub_8005B6B4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = (uint32)(int32)(int16)r_u16(0x800A9468u);
    int32 desired = (int16)r_u16(0x800A946Au);
    if ((int32)result != desired)
    {
        // TODO Bind the existing reverb state helpers
        draft_call_adapter(desired ? 0x80035FD8u : 0x800360BCu);
        result = r_u16(0x800A946Au);
        w_u16(0x800A9468u, (uint16)result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005C194
uint32 sub_8005C194(uint32 position, uint32 target, uint32 distance)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 angle = vector_bearing((uint32)((int16)r_u16(target + 2u) - (int16)r_u16(position + 2u)), (uint32)((int16)r_u16(target + 4u) - (int16)r_u16(position + 4u))) & 0xFFFu;
    uint32 scale = (frame_ticks << 8);
    uint32 product = distance * (uint32)game_sine[angle];
    uint32 delta;
    product = (uint32)((int32)product >> 12) << 16;
    product = (uint32)((int32)product >> 8) * scale;
    delta = (uint32)((int32)product >> 16);
    w_u16(position + 2u, (uint16)(r_u16(position + 2u) + delta));
    product = distance * (uint32)game_cosine[angle];
    product = (uint32)((int32)product >> 12) << 16;
    product = (uint32)((int32)product >> 8) * scale;
    delta = (uint32)((int32)product >> 16);
    w_u16(position + 4u, (uint16)(r_u16(position + 4u) + delta));
    return draft_scratch_result(native_stack_mark, (uint64)(delta));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800374BC
uint32 sub_800374BC(uint32 index)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 location = r_u32(0x800A9058u), i;
    uint32 position = draft_scratch_adapter(8u);
    w_u8(0x800A9A40u, 1u);
    w_u8(0x800A9A41u, (uint8)index);
    w_u32(0x800A9308u, location);
    w_u32(0x800A7FA8u, location);
    w_u32(0x800A7EE0u, location + (uint32)(int32)(int16)r_u16(0x800A5C3Cu + 2u * index));
    // TODO Bind CD position and control calls
    draft_call_adapter(0x8007B7B4u, location, position);
    for (i = 0; i < 10u; ++i)
    {
        uint32 status = (uint32)draft_call_adapter(0x8007B4A0u, 13u, 0x800A9A40u);
        w_u32(0x800A7BE0u, status);
        if (status == 1u)
            break;
        draft_call_adapter(0x8007F8C8u, 3u);
    }
    for (i = 0; i < 10u; ++i)
    {
        uint32 status = (uint32)draft_call_adapter(0x8007B368u, 6u, position, 0u);
        w_u32(0x800A7BE0u, status);
        if (status == 1u)
            break;
        draft_call_adapter(0x8007F8C8u, 3u);
    }
    w_u32(0x800A5C60u, 0u);
    w_u32(0x800A966Cu, 60u);
    return draft_scratch_result(native_stack_mark, (uint64)(60u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005C074
uint32 sub_8005C074(uint32 object, uint32 angle, uint32 position, uint32 mode)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(20u), i;
    GAME_ROTATION matrix = {0};
    SHORT_POINT target;
    uint32 old_position = temporary + 8u;
    for (i = 0; i < 3u; ++i)
        w_u32(old_position + 4u * i, camera_view.pos[i]);
    // TODO Bind angular interpolation
    w_u16(object + 40u, (uint16)approach_angle((uint32)(int32)(int16)r_u16(object + 40u), (uint32)(int32)(int16)angle, 20u));
    target.words[0] = r_u32(object + 12u);
    target.words[1] = r_u32(object + 16u);
    project_camera_offset(&matrix, position, &target, (uint32)(sint32)(sint16)r_u16(object + 40u), object);
    for (i = 0; i < 3u; ++i)
        camera_view.pos[i] = r_u32(object + 4u * i);
    camera_view.pos[1] = sub_8005BA08(camera_view.pos[1]);
    w_u32(object + 4u, camera_view.pos[1]);
    adjust_camera_distance(position, camera_view.pos, old_position, object, &matrix, (uint32)(int32)(int16)r_u16(object + 40u), mode);
    w_u32(0x800A84E8u, camera_view.pos[1]);
    // TODO Bind camera finalization helper
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005B70Cu, position)));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8005C5A4
uint32 sub_8005C5A4(uint32 object, uint32 position, uint32 angle)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 state = r_u8(object + 48u), temporary, flags, i;
    GAME_ROTATION matrix = {0};
    switch (state)
    {
        case 0:
            temporary = draft_scratch_adapter(12u);
            for (i = 0; i < 3u; ++i)
                w_u32(temporary + 4u * i, camera_view.pos[i]);
            w_u32(object + 20u, r_u32(object + 12u));
            w_u32(object + 24u, r_u32(object + 16u));
            if (terrain_pair_flags(position, temporary) & 3u)
                w_u8(object + 48u, 1u);
            break;
        case 1:
            flags = r_u8(object + 47u);
            w_u8(object + 49u, (uint8)flags);
            if (flags >= 2u)
            {
                w_u32(object + 20u, r_u32(object + 12u));
                w_u32(object + 24u, r_u32(object + 16u));
                flags = r_u8(object + 50u);
                w_u8(object + 46u, 1u);
                w_u8(object + 126u, 1u);
                w_u16(object + 38u, 10000u);
                w_u8(object + 44u, (uint8)flags);
                w_u8(object + 45u, (uint8)flags);
                w_u8(object + 47u, (uint8)flags);
                w_u8(object + 47u, (uint8)flags);
            }
            // TODO Bind camera transition helper
            draft_call_adapter(0x8005B694u, 1u);
            w_u8(object + 48u, 2u);
            break;
        case 2:
        case 3:
        case 4:
            temporary = draft_scratch_adapter(12u);
            if (state == 2u)
                w_u8(object + 126u, 0u);
            uint32 selected = r_s16(object + 16u) >= r_s16(object + 24u) ? object + 12u : object + 20u;
            SHORT_POINT target = {.words = {r_u32(selected), r_u32(selected + 4u)}};
            project_camera_offset(&matrix, position, &target, (uint32)(int32)(int16)angle, temporary);
            w_u32(temporary + 4u, r_u32(position + 4u));
            if (state == 3u && map_objects.number == 4u)
                break;
            flags = terrain_pair_flags(position, temporary) & 3u;
            if (state == 2u)
            {
                if (flags == 3u)
                    w_u8(object + 48u, 3u);
                if (!flags && map_objects.number != 4u)
                    w_u8(object + 48u, 5u);
            }
            else if (state == 3u)
            {
                if (flags == 2u)
                    w_u8(object + 48u, 4u);
                if (flags == 1u)
                    w_u8(object + 48u, 2u);
                if (!flags)
                    w_u8(object + 48u, 5u);
            }
            else
            {
                if (!flags)
                    w_u8(object + 48u, 5u);
                if (flags == 3u)
                    w_u8(object + 48u, 3u);
            }
            break;
        case 5:
            w_u8(object + 48u, 0u);
            draft_call_adapter(0x8005B694u, 0u);
            flags = r_u8(object + 49u);
            w_u16(object + 38u, 50u);
            if (flags >= 2u)
                sub_8005E258(flags);
            break;
        default:
            break;
    }
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8005B6B4()));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80063904
uint32 sub_80063904(uint32 object)
{
    const COLLISION_SHAPE *terrain;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 owner = r_u32(object + 8u), result = sub_80063824(owner, object);
    uint32 temporary, angle, points;
    if (result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    if (!(r_u8(owner + 14u) & 2u))
    {
        result = r_u8(object + 14u) & 0xFDu;
        w_u8(object + 14u, (uint8)result);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    w_u8(object + 14u, (uint8)(r_u8(object + 14u) | 2u));
    if ((int32)player_state.health <= 0)
    {
        // TODO Bind existing object-position update
        return draft_scratch_result(native_stack_mark, (uint64)(deactivate_actor(object)));
    }
    temporary = draft_scratch_adapter(80u);
    points = temporary + 24u;
    GAME_ROTATION matrix = {0};
    // TODO Bind the owner orientation callback and terrain helpers
    draft_call_adapter(r_u32(r_u32(owner + 16u) + 20u), owner, temporary + 72u);
    terrain = scaled_collision_shape(collision_shape_id(r_u16(owner + 32u)));
    SHORT_POINT probes[3] = {0};
    make_ground_probes(terrain, probes);
    angle = (uint32)(int32)(int16)r_u16(temporary + 74u);
    make_yaw_rotation(angle, &matrix);
    load_rotation(&matrix);
    transform_short_point(&matrix, owner + 20u, probes, points);
    transform_next_point(&probes[1], points + 12u);
    transform_next_point(&probes[2], points + 24u);
    w_u32(points + 36u, r_u32(owner + 20u));
    w_u32(points + 40u, r_u32(owner + 24u));
    w_u32(points + 44u, r_u32(owner + 28u));
    draft_call_adapter(0x80063600u, points);
    result = align_to_ground(object + 36u, points, angle, terrain);
    w_u32(object + 20u, r_u32(owner + 20u));
    w_u32(object + 28u, r_u32(owner + 28u));
    result = result ? r_u32(points + 40u) : (uint32)((int32)(r_u32(points + 4u) + r_u32(points + 16u) + r_u32(points + 28u)) / 3);
    w_u32(object + 24u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 draw_actor_flat_triangles(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001C25Cu, "1.EXE");

    while (count--)
    {
        const LIT_TRIANGLE *face = (const LIT_TRIANGLE *)source;
        source += 4;
        uint32 depth, link;
        load_model_triangle(model_vertex(vertices, face->point[0]), model_vertex(vertices, face->point[1]), model_vertex(vertices, face->point[2]));
        xport_gte_execute(0x280030u);
        w_u32(cursor + 4u, face->color);
        xport_gte_execute(0x158002Du);
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) >= 0)
            {
                w_u32(cursor + 8u, xport_gte_read_data(12u));
                w_u32(cursor + 12u, xport_gte_read_data(13u));
                w_u32(cursor + 16u, xport_gte_read_data(14u));
                link = ordering_table + 4u * depth_bias + 4u * (uint32)((sint32)depth >> 3);
                w_u32(cursor, (r_u32(link) & 0xFFFFFFu) | 0x04000000u);
                w_u32(link, (r_u32(link) & 0xFF000000u) | (cursor & 0xFFFFFFu));
                cursor += 20u;
            }
        }
    }
    *next_source = source;
    return cursor;
}

static void draft0_link(uint32 cursor, uint32 ordering_table, uint32 depth_bias, uint32 depth, uint32 length)
{
    uint32 link = ordering_table + 4u * depth_bias + 4u * (uint32)((int32)depth >> 3);
    w_u32(cursor, (r_u32(link) & 0xFFFFFFu) | (length << 24));
    w_u32(link, (r_u32(link) & 0xFF000000u) | (cursor & 0xFFFFFFu));
}

static uint32 emit_gouraud_subquad(uint32 cursor, MODEL_VERTEX *vertices, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 i0, uint32 i1, uint32 i2, uint32 i3, uint32 clut, uint32 page, uint32 ordering_table, uint32 depth_bias, uint32 require_depth, uint32 project)
{
    uint32 indices[4] = {i0, i1, i2, i3}, i, depth;
    if (project)
    {
        load_model_triangle(vertices + i0, vertices + i1, vertices + i2);
        draft_gte_command_adapter(0x280030u);
        load_model_vertex(vertices + i3, 0);
        draft_gte_command_adapter(0x1400006u);
    }
    if (require_depth && (int32)xport_gte_read_data(24u) < 0)
        return cursor;
    for (i = 0; i < 3u; ++i)
        w_u32(cursor + 8u + 12u * i, xport_gte_read_data(12u + i));
    draft_gte_command_adapter(0x180001u);
    if (require_depth)
    {
        w_u32(cursor + 48, uv[i3].word);
        draft_gte_command_adapter(0x168002E);
        depth = xport_gte_read_data(7);
        if (!depth)
            return cursor;
        w_u32(cursor + 12, clut | uv[i0].word);
        w_u32(cursor + 24, page | uv[i1].word);
        w_u32(cursor + 36, uv[i2].word);
        w_u32(cursor + 44, xport_gte_read_data(14));
        w_u32(cursor + 4, (colors[i0].word & 0xFFFFFF) | 0x3C000000);
        for (i = 1; i < 4; ++i)
            w_u32(cursor + 4 + 12 * i, colors[indices[i]].word);
    }
    else
    {
        w_u32(cursor + 12, clut | uv[i0].word);
        w_u32(cursor + 24, page | uv[i1].word);
        w_u32(cursor + 36, uv[i2].word);
        w_u32(cursor + 48, uv[i3].word);
        draft_gte_command_adapter(0x168002E);
        w_u32(cursor + 4, (colors[i0].word & 0xFFFFFF) | 0x3C000000);
        depth = xport_gte_read_data(7);
        w_u32(cursor + 44, xport_gte_read_data(14));
        for (i = 1; i < 4; ++i)
            w_u32(cursor + 4 + 12 * i, colors[indices[i]].word);
    }
    draft0_link(cursor, ordering_table, depth_bias, depth, 12u);
    return cursor + 52u;
}

uint32 subdivide_gouraud_quad(uint32 cursor, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *vertices, uint32 clut, uint32 texture_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001E2C0, "1.EXE");

    uint32 base;
    for (base = 0u; base < 5u; base += (base == 1u ? 2u : 1u))
    {
        uint32 flag, area;
        load_model_triangle(vertices + base, vertices + (base + 1u), vertices + (base + 3u));
        xport_gte_execute(0x280030u);
        load_model_vertex(vertices + (base + 4u), 0);
        flag = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        area = xport_gte_read_data(24u);
        if ((sint32)flag < 0 || area >= 1024u)
        {
            read_projected_triangle(corners);
            xport_gte_execute(0x180001u);
            corners[3] = xport_gte_read_data(14u);
            if (!projected_visible(corners, 4u))
                continue;
            split_quad_edges(vertices, uv, colors, base);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, base, 9u, 10u, 11u, clut, texture_page, ordering_table, depth_bias, 1u, 1u);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, 9u, base + 1u, 11u, 12u, clut, texture_page, ordering_table, depth_bias, 1u, 1u);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, 10u, 11u, base + 3u, 13u, clut, texture_page, ordering_table, depth_bias, 1u, 1u);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, 11u, 12u, 13u, base + 4u, clut, texture_page, ordering_table, depth_bias, 1u, 1u);
        }
        else
        {
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, base, base + 1u, base + 3u, base + 4u, clut, texture_page, ordering_table, depth_bias, 0u, 0u);
        }
    }
    return cursor;
}

uint32 draw_split_lit_triangles(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x800170D0, "1.EXE");

    MODEL_VERTEX temporary[14] = {0};
    xport_gte_write_data(6u, 0x24808080u);
    while (count--)
    {
        const LIT_TEXTURED_TRIANGLE *face = (const LIT_TEXTURED_TRIANGLE *)source;
        source += 6;
        const MODEL_VERTEX *p[3];
        uint32 i, flag, area;
        for (i = 0; i < 3u; ++i)
        {
            p[i] = model_vertex(vertices, face->point[i]);
        }
        load_model_triangle(p[0], p[1], p[2]);
        xport_gte_execute(0x280030u);
        xport_gte_write_data(0u, model_vertex(vertices, face->normal)->words[0]);
        xport_gte_write_data(1u, model_vertex(vertices, face->normal)->words[1]);
        flag = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        area = xport_gte_read_data(24u);
        if ((sint32)flag < 0 || (sint32)area >= 1024)
        {
            read_projected_triangle(corners);
            if (projected_visible(corners, 3u))
            {
                xport_gte_execute(0xE80413u);
                build_triangle_grid(temporary, p);
                uv[0].word = (uint16)face->uv[0];
                uv[1].word = (uint16)face->uv[1];
                uv[2].word = face->uv[2];
                fill_triangle_attributes(uv, 2);
                cursor = subdivide_textured_triangle(cursor, ordering_table, uv, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias);
            }
        }
        else if ((sint32)area >= 0)
        {
            uint32 depth;
            xport_gte_execute(0x158002Du);
            w_u32(cursor + 28u, face->uv[2]);
            w_u32(cursor + 8u, xport_gte_read_data(12u));
            w_u32(cursor + 16u, xport_gte_read_data(13u));
            w_u32(cursor + 24u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            w_u32(cursor + 20u, face->uv[1]);
            xport_gte_execute(0xE80413u);
            draft0_link(cursor, ordering_table, depth_bias, depth, 7u);
            w_u32(cursor + 12u, face->uv[0]);
            w_u32(cursor + 4u, xport_gte_read_data(22u));
            cursor += 32u;
        }
    }
    *next_source = source;
    return cursor;
}

uint32 draw_map_gouraud_textured_quads(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x8001998C, "1.EXE");

    MODEL_VERTEX temporary[14] = {0};
    MODEL_ATTRIBUTE colors[14] = {0};
    xport_gte_write_data(6u, 0x3C808080u);
    while (count--)
    {
        const SHADED_TEXTURED_QUAD *face = (const SHADED_TEXTURED_QUAD *)source;
        source += 9;
        const MODEL_VERTEX *p[4];
        uint32 i, flag, area, depth;
        for (i = 0; i < 4u; ++i)
        {
            p[i] = model_vertex(vertices, face->corner[i].point);
        }
        load_model_triangle(p[0], p[1], p[2]);
        xport_gte_execute(0x280030u);
        xport_gte_write_data(0u, p[3]->words[0]);
        xport_gte_write_data(1u, p[3]->words[1]);
        flag = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        area = xport_gte_read_data(24u);
        if ((sint32)flag < 0 || (sint32)area >= 1024)
        {
            read_projected_triangle(corners);
            xport_gte_execute(0x180001u);
            corners[3] = xport_gte_read_data(14u);
            xport_gte_write_data(0u, model_vertex(vertices, face->corner[3].normal)->words[0]);
            xport_gte_write_data(1u, model_vertex(vertices, face->corner[3].normal)->words[1]);
            if (projected_visible(corners, 4u))
            {
                xport_gte_execute(0xE80413u);
                colors[8].word = xport_gte_read_data(22u);
                load_model_triangle(model_vertex(vertices, face->corner[0].normal), model_vertex(vertices, face->corner[1].normal), model_vertex(vertices, face->corner[2].normal));
                xport_gte_execute(0xF80416u);
                build_quad_grid(temporary, p);
                build_quad_uv(uv, face->uv);
                colors[0].word = xport_gte_read_data(20u);
                colors[2].word = xport_gte_read_data(21u);
                colors[6].word = xport_gte_read_data(22u);
                fill_quad_attributes(colors, 3);
                cursor = subdivide_gouraud_quad(cursor, ordering_table, uv, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias, colors);
            }
        }
        else if ((sint32)area >= 0)
        {
            w_u32(cursor + 8u, xport_gte_read_data(12u));
            w_u32(cursor + 20u, xport_gte_read_data(13u));
            w_u32(cursor + 32u, xport_gte_read_data(14u));
            xport_gte_execute(0x180001u);
            load_model_triangle(model_vertex(vertices, face->corner[0].normal), model_vertex(vertices, face->corner[1].normal), model_vertex(vertices, face->corner[2].normal));
            xport_gte_execute(0x168002Eu);
            w_u32(cursor + 44u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            xport_gte_execute(0xF80416u);
            w_u32(cursor + 36u, face->uv[2]);
            w_u32(cursor + 48u, face->uv[3]);
            w_u32(cursor + 24u, face->uv[1]);
            xport_gte_write_data(0u, model_vertex(vertices, face->corner[3].normal)->words[0]);
            xport_gte_write_data(1u, model_vertex(vertices, face->corner[3].normal)->words[1]);
            w_u32(cursor + 4u, xport_gte_read_data(20u));
            w_u32(cursor + 16u, xport_gte_read_data(21u));
            w_u32(cursor + 28u, xport_gte_read_data(22u));
            w_u32(cursor + 12u, face->uv[0]);
            xport_gte_execute(0xE80413u);
            draft0_link(cursor, ordering_table, depth_bias, depth, 12u);
            w_u32(cursor + 40u, xport_gte_read_data(22u));
            cursor += 52u;
        }
    }
    *next_source = source;
    return cursor;
}

uint32 draw_quad_strips(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x8001545C, "1.EXE");

    MODEL_VERTEX temporary[14] = {0};
    xport_gte_write_data(6u, 0x2C808080u);
    while (count--)
    {
        const MODEL_STRIP *strip = (const MODEL_STRIP *)source;
        uint32 words = ((strip->header >> 12) & 4095u) + 1u;
        uint32 faces = (words - 5u) / 3u;
        for (uint32 part = 0; part < faces; ++part)
        {
            const STRIP_FACE *strip_face = &strip->faces[part];
            const MODEL_VERTEX *p[4];
            uint32 i, flag, area = 0u;
            for (i = 0; i < 4u; ++i)
            {
                p[i] = model_vertex(vertices, strip_face->point[i]);
            }
            load_model_triangle(p[0], p[1], p[2]);
            xport_gte_execute(0x280030u);
            xport_gte_write_data(0u, p[3]->words[0]);
            xport_gte_write_data(1u, p[3]->words[1]);
            flag = draft_gte_control_adapter(31u);
            if ((sint32)flag >= 0)
            {
                xport_gte_execute(0x1400006u);
                area = xport_gte_read_data(24u);
            }
            if ((sint32)flag < 0 || ((sint32)area >= 0 && (sint32)area >= 1024))
            {
                read_projected_triangle(corners);
                xport_gte_execute(0x180001u);
                xport_gte_write_data(0u, model_vertex(vertices, strip_face->normal)->words[0]);
                xport_gte_write_data(1u, model_vertex(vertices, strip_face->normal)->words[1]);
                if ((sint32)flag >= 0)
                    (void)draft_gte_control_adapter(31u);
                corners[3] = xport_gte_read_data(14u);
                if (projected_visible(corners, 4u))
                {
                    xport_gte_execute(0xE80413u);
                    build_quad_grid(temporary, p);
                    build_quad_uv(uv, strip->uv);
                    if ((sint32)flag < 0)
                    {
                        cursor = subdivide_clipped_quad(cursor, ordering_table, uv, temporary, strip->uv[0] & 0xFFFF0000u, strip->uv[1] & 0xFFFF0000u, depth_bias);
                    }
                    else
                    {
                        cursor = subdivide_textured_quad(cursor, ordering_table, uv, temporary, strip->uv[0] & 0xFFFF0000u, strip->uv[1] & 0xFFFF0000u, depth_bias);
                    }
                }
            }
            else if ((sint32)area >= 0)
            {
                uint32 depth;
                w_u32(cursor + 8u, xport_gte_read_data(12u));
                w_u32(cursor + 16u, xport_gte_read_data(13u));
                w_u32(cursor + 24u, xport_gte_read_data(14u));
                w_u32(cursor + 12u, strip->uv[0]);
                xport_gte_execute(0x180001u);
                xport_gte_write_data(0u, model_vertex(vertices, strip_face->normal)->words[0]);
                xport_gte_write_data(1u, model_vertex(vertices, strip_face->normal)->words[1]);
                w_u32(cursor + 20u, strip->uv[1]);
                xport_gte_execute(0x168002Eu);
                w_u32(cursor + 36u, strip->uv[3]);
                w_u32(cursor + 32u, xport_gte_read_data(14u));
                depth = xport_gte_read_data(7u);
                xport_gte_execute(0xE80413u);
                w_u32(cursor + 28u, strip->uv[2]);
                draft0_link(cursor, ordering_table, depth_bias, depth, 9u);
                w_u32(cursor + 4u, xport_gte_read_data(22u));
                cursor += 40u;
            }
        }
        source += words;
    }
    *next_source = source;
    return cursor;
}
