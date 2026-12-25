#include <stdlib.h>
#include "scene_actors.h"
#include "model_render.h"
#include "draft_signatures.h"

static void draft_round1_screens(uint32 destination, uint32 stride)
{
    w_u32(destination, xport_gte_read_data(12u));
    w_u32(destination + stride, xport_gte_read_data(13u));
    w_u32(destination + 2u * stride, xport_gte_read_data(14u));
}

static void draft_round1_link(uint32 packet, uint32 ordering, uint32 depth, uint32 bias, uint32 tag)
{
    uint32 entry = ordering + 4u * (depth >> 3) + 4u * bias;
    w_u32(packet, (r_u32(entry) & 0xFFFFFFu) | tag);
    w_u32(entry, (r_u32(entry) & 0xFF000000u) | (packet & 0xFFFFFFu));
    w_u32(packet + 4u, xport_gte_read_data(22u));
}

static void draft_round1_tag(uint32 packet, uint32 ordering, uint32 depth, uint32 bias, uint32 tag)
{
    uint32 entry = ordering + 4u * bias + 4u * (depth >> 3);
    w_u32(packet, (r_u32(entry) & 0xFFFFFFu) | tag);
    w_u32(entry, (r_u32(entry) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

uint32 draw_actor_gouraud_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001B3B4u, "1.EXE");

    xport_gte_write_data(6u, 0x34808080u);
    while (primitive_count)
    {
        const SHADED_TEXTURED_TRIANGLE *face = (const SHADED_TEXTURED_TRIANGLE *)records;
        records += 7;
        uint32 i, depth;
        for (i = 0u; i < 3u; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].point), i);
        }
        xport_gte_execute(0x280030u);
        for (i = 0u; i < 3u; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].normal), i);
        }
        xport_gte_execute(0x158002Du);
        --primitive_count;
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) >= 0)
            {
                draft_round1_screens(output + 8u, 12u);
                w_u32(output + 36u, face->uv[2]);
                xport_gte_execute(0xF80416u);
                draft_round1_tag(output, ordering_table, depth, depth_bias, 0x09000000u);
                w_u32(output + 12u, face->uv[0]);
                w_u32(output + 24u, face->uv[1]);
                w_u32(output + 4u, xport_gte_read_data(20u));
                w_u32(output + 16u, xport_gte_read_data(21u));
                w_u32(output + 28u, xport_gte_read_data(22u));
                output += 40u;
            }
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_actor_gouraud_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001B560u, "1.EXE");

    xport_gte_write_data(6u, 0x3C808080u);
    while (primitive_count)
    {
        const SHADED_TEXTURED_QUAD *face = (const SHADED_TEXTURED_QUAD *)records;
        records += 9;
        uint32 i, depth;
        for (i = 0u; i < 3u; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].point), i);
        }
        xport_gte_execute(0x280030u);
        load_model_vertex(model_vertex(vertex_base, face->corner[3].point), 0u);
        xport_gte_execute(0x158002Du);
        --primitive_count;
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) >= 0)
            {
                draft_round1_screens(output + 8u, 12u);
                xport_gte_execute(0x180001u);
                for (i = 0u; i < 3u; ++i)
                {
                    load_model_vertex(model_vertex(vertex_base, face->corner[i].normal), i);
                }
                w_u32(output + 44u, xport_gte_read_data(14u));
                w_u32(output + 48u, face->uv[3]);
                xport_gte_execute(0xF80416u);
                w_u32(output + 12u, face->uv[0]);
                w_u32(output + 24u, face->uv[1]);
                w_u32(output + 36u, face->uv[2]);
                w_u32(output + 4u, xport_gte_read_data(20u));
                w_u32(output + 16u, xport_gte_read_data(21u));
                w_u32(output + 28u, xport_gte_read_data(22u));
                load_model_vertex(model_vertex(vertex_base, face->corner[3].normal), 0u);
                xport_gte_execute(0xE80413u);
                draft_round1_tag(output, ordering_table, depth, depth_bias, 0x0C000000u);
                w_u32(output + 40u, xport_gte_read_data(22u));
                output += 52u;
            }
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_rotated_gouraud_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    FUNCTION_MARKER(0x8001BB70u, "1.EXE");

    uint32 saved[8], i;
    xport_gte_write_data(6u, 0x34808080u);
    for (i = 0u; i < 8u; ++i)
    {
        saved[i] = draft_gte_control_adapter(i);
    }
    while (primitive_count)
    {
        const SHADED_TEXTURED_TRIANGLE *face = (const SHADED_TEXTURED_TRIANGLE *)records;
        records += 7;
        uint32 depth, first_ir, second_ir, third_ir;
        for (i = 0u; i < 3u; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].point), i);
        }
        xport_gte_execute(0x280030u);
        for (i = 0u; i < 3u; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].normal), i);
        }
        --primitive_count;
        xport_gte_execute(0x158002Du);
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) >= 0)
            {
                draft_round1_screens(output + 8u, 12u);
                XASSERT(scene_actors.lit.draw);
                if (!scene_actors.lit.draw)
                    abort();
                load_rotation(&scene_actors.lit.draw->rotation);
                xport_gte_execute(0x486012u);
                uv_grid[0].word = (uint16)face->uv[0];
                uv_grid[1].word = (uint16)face->uv[1];
                first_ir = xport_gte_read_data(9u);
                (void)xport_gte_read_data(10u);
                (void)xport_gte_read_data(11u);
                xport_gte_execute(0x48E012u);
                uv_grid[0].channel[0] = (uint8)(((sint16)first_ir >> 6) + 64);
                uv_grid[2].word = face->uv[2];
                second_ir = xport_gte_read_data(9u);
                (void)xport_gte_read_data(10u);
                (void)xport_gte_read_data(11u);
                xport_gte_execute(0x496012u);
                uv_grid[1].channel[0] = (uint8)(((sint16)second_ir >> 6) + 64);
                third_ir = xport_gte_read_data(9u);
                (void)xport_gte_read_data(10u);
                (void)xport_gte_read_data(11u);
                for (i = 0u; i < 5u; ++i)
                {
                    xport_gte_write_control(i, saved[i]);
                }
                uv_grid[2].channel[0] = (uint8)(((sint16)third_ir >> 6) + 64);
                xport_gte_execute(0xF80416u);
                w_u32(output + 12u, (face->uv[0] & 0xFFFF0000u) | uv_grid[0].word);
                w_u32(output + 24u, (face->uv[1] & 0xFFFF0000u) | uv_grid[1].word);
                w_u32(output + 36u, uv_grid[2].word);
                draft_round1_tag(output, ordering_table, depth, depth_bias, 0x09000000u);
                w_u32(output + 4u, xport_gte_read_data(20u));
                w_u32(output + 16u, xport_gte_read_data(21u));
                w_u32(output + 28u, xport_gte_read_data(22u));
                output += 40u;
            }
        }
    }
    *next_source = records;
    return output;
}

uint32 subdivide_clipped_quad(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001CB7Cu, "1.EXE");

    uint32 index = 0u;
    do
    {
        uint32 depth, indices[4] = {index, index + 1u, index + 3u, index + 4u};
        sint32 flag, area;
        load_model_vertex(grid + indices[0], 0u);
        load_model_vertex(grid + indices[1], 1u);
        load_model_vertex(grid + indices[2], 2u);
        xport_gte_execute(0x280030u);
        load_model_vertex(grid + indices[3], 0u);
        flag = (sint32)draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        area = (sint32)xport_gte_read_data(24u);
        if (flag >= 0 && (uint32)area < 1024)
        {
            draft_round1_screens(packet + 8u, 8u);
            xport_gte_execute(0x180001u);
            w_u32(packet + 12u, clut | uv[indices[0]].word);
            w_u32(packet + 20u, texture_page | uv[indices[1]].word);
            w_u32(packet + 28u, uv[indices[2]].word);
            xport_gte_execute(0x168002Eu);
            w_u32(packet + 36u, uv[indices[3]].word);
            w_u32(packet + 32u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            draft_round1_link(packet, ordering_table, depth, depth_bias, 0x09000000u);
            packet += 40u;
        }
        else
        {
            read_projected_triangle(corners);
            load_model_vertex(grid + indices[3], 0u);
            xport_gte_execute(0x180001u);
            corners[3] = xport_gte_read_data(14u);
            if (projected_visible(corners, 4u))
            {
                uint32 inner = 4u, i0 = index, i1 = 9u, i2 = 10u, i3 = 11u;
                split_quad_edges(grid, uv, 0, index);
                do
                {
                    load_model_vertex(grid + i0, 0u);
                    load_model_vertex(grid + i1, 1u);
                    load_model_vertex(grid + i2, 2u);
                    xport_gte_execute(0x280030u);
                    load_model_vertex(grid + i3, 0u);
                    xport_gte_execute(0x1400006u);
                    if ((sint32)xport_gte_read_data(24u) >= 0)
                    {
                        draft_round1_screens(packet + 8u, 8u);
                        xport_gte_execute(0x180001u);
                        w_u32(packet + 36u, uv[i3].word);
                        xport_gte_execute(0x168002Eu);
                        depth = xport_gte_read_data(7u);
                        if (depth)
                        {
                            w_u32(packet + 12u, clut | uv[i0].word);
                            w_u32(packet + 20u, texture_page | uv[i1].word);
                            w_u32(packet + 28u, uv[i2].word);
                            w_u32(packet + 32u, xport_gte_read_data(14u));
                            draft_round1_link(packet, ordering_table, depth, depth_bias, 0x09000000u);
                            packet += 40u;
                        }
                    }
                    --inner;
                    if (inner == 2u)
                    {
                        i0 = 10u;
                        i1 = 11u;
                        i2 = index + 3u;
                        i3 = 13u;
                    }
                    else
                    {
                        i0 = 11u;
                        if (inner == 3u)
                        {
                            i0 = 9u;
                            i1 = index + 1u;
                            i2 = 11u;
                            i3 = 12u;
                        }
                        else
                        {
                            i1 = 12u;
                            i2 = 13u;
                            i3 = index + 4u;
                        }
                    }
                } while (inner);
            }
        }
        if (index++ == 1u)
            index = 3u;
    } while (index < 5u);
    return packet;
}
