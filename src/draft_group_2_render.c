#include "model_render.h"
#include "draft_signatures.h"

static void draft_group2_screens(uint32 destination, uint32 stride)
{
    w_u32(destination, xport_gte_read_data(12u));
    w_u32(destination + stride, xport_gte_read_data(13u));
    w_u32(destination + 2u * stride, xport_gte_read_data(14u));
}

static void draft_group2_link(uint32 packet, uint32 ordering, uint32 depth, uint32 bias, uint32 tag)
{
    uint32 entry = ordering + 4u * (depth >> 3) + 4u * bias;
    w_u32(packet, (r_u32(entry) & 0xFFFFFFu) | tag);
    w_u32(entry, (r_u32(entry) & 0xFF000000u) | (packet & 0xFFFFFFu));
    w_u32(packet + 4u, xport_gte_read_data(22u));
}

uint32 subdivide_textured_triangle(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001EABCu, "1.EXE");

    uint32 first = 0u, second = 3u, third = 5u, remaining = 4u, depth;
    do
    {
        sint32 area;
        load_model_vertex(grid + first, 0u);
        load_model_vertex(grid + second, 1u);
        load_model_vertex(grid + third, 2u);
        xport_gte_execute(0x280030u);
        w_u32(packet + 12u, clut | uv[first].word);
        area = (sint32)draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        if (area >= 0 && xport_gte_read_data(24u) < 1024)
        {
            xport_gte_execute(0x158002Du);
            w_u32(packet + 20u, texture_page | uv[second].word);
            w_u32(packet + 28u, uv[third].word);
            draft_group2_screens(packet + 8u, 8u);
            depth = xport_gte_read_data(7u);
            draft_group2_link(packet, ordering_table, depth, depth_bias, 0x07000000u);
            packet += 32u;
        }
        else
        {
            read_projected_triangle(corners);
            if (projected_visible(corners, 3u))
            {
                const uint32 indices[3] = {first, second, third};
                uint32 inner = 4u, i0 = first, i1 = 9u, i2 = 11u;
                split_triangle_edges(grid, uv, 0, indices);
                do
                {
                    load_model_vertex(grid + i0, 0u);
                    load_model_vertex(grid + i1, 1u);
                    load_model_vertex(grid + i2, 2u);
                    xport_gte_execute(0x280030u);
                    w_u32(packet + 12u, clut | uv[i0].word);
                    xport_gte_execute(0x158002Du);
                    depth = xport_gte_read_data(7u);
                    if (depth)
                    {
                        xport_gte_execute(0x1400006u);
                        if ((sint32)xport_gte_read_data(24u) >= 0)
                        {
                            uint32 entry = ordering_table + 4 * (depth >> 3) + 4 * depth_bias;
                            draft_group2_screens(packet + 8u, 8u);
                            w_u32(packet, (r_u32(entry) & 0xFFFFFF) | 0x07000000);
                            w_u32(entry, (r_u32(entry) & 0xFF000000) | (packet & 0xFFFFFF));
                            w_u32(packet + 20u, texture_page | uv[i1].word);
                            w_u32(packet + 28u, uv[i2].word);
                            w_u32(packet + 4, xport_gte_read_data(22));
                            packet += 32u;
                        }
                    }
                    --inner;
                    if (inner == 2u)
                    {
                        i1 = second;
                        i2 = 10u;
                    }
                    else
                    {
                        i0 = 11u;
                        if (inner == 3u)
                        {
                            i0 = 9u;
                            i1 = 10u;
                        }
                        else
                        {
                            i1 = 10u;
                            i2 = third;
                        }
                    }
                } while (inner);
            }
        }
        --remaining;
        if (remaining == 2u)
        {
            second = 1u;
            third = 4u;
        }
        else
        {
            first = 5u;
            if (remaining == 3u)
            {
                first = 3u;
                second = 4u;
            }
            else
            {
                second = 4u;
                third = 2u;
            }
        }
    } while (remaining);
    return packet;
}

uint32 subdivide_textured_quad(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001C52Cu, "1.EXE");

    uint32 index = 0u;
    do
    {
        uint32 depth, indices[4] = {index, index + 1u, index + 3u, index + 4u};
        sint32 area;
        load_model_vertex(grid + indices[0], 0u);
        load_model_vertex(grid + indices[1], 1u);
        load_model_vertex(grid + indices[2], 2u);
        xport_gte_execute(0x280030u);
        load_model_vertex(grid + indices[3], 0u);
        xport_gte_execute(0x1400006u);
        area = (sint32)xport_gte_read_data(24u);
        if (area < 0)
            area = (sint32)(0u - (uint32)area);
        if (area < 1024)
        {
            draft_group2_screens(packet + 8u, 8u);
            xport_gte_execute(0x180001u);
            w_u32(packet + 12u, clut | uv[indices[0]].word);
            w_u32(packet + 20u, texture_page | uv[indices[1]].word);
            w_u32(packet + 28u, uv[indices[2]].word);
            w_u32(packet + 36u, uv[indices[3]].word);
            xport_gte_execute(0x168002Eu);
            w_u32(packet + 32u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            draft_group2_link(packet, ordering_table, depth, depth_bias, 0x09000000u);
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
                    draft_group2_screens(packet + 8u, 8u);
                    xport_gte_execute(0x180001u);
                    w_u32(packet + 36u, uv[i3].word);
                    xport_gte_execute(0x168002Eu);
                    depth = xport_gte_read_data(7u);
                    if (depth)
                    {
                        w_u32(packet + 32u, xport_gte_read_data(14u));
                        w_u32(packet + 12u, clut | uv[i0].word);
                        w_u32(packet + 20u, texture_page | uv[i1].word);
                        w_u32(packet + 28u, uv[i2].word);
                        draft_group2_link(packet, ordering_table, depth, depth_bias, 0x09000000u);
                        packet += 40u;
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

uint32 draw_actor_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001BF94u, "1.EXE");

    while (primitive_count)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)records;
        records += 8;
        uint32 depth, entry;
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[0]), 0u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[1]), 1u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[2]), 2u);
        xport_gte_execute(0x280030u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[3]), 0u);
        xport_gte_execute(0x158002Du);
        --primitive_count;
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) >= 0)
            {
                draft_group2_screens(output + 8u, 8u);
                w_u32(output + 36u, face->uv[3]);
                xport_gte_execute(0x180001u);
                w_u32(output + 4u, face->attributes.flat.color);
                w_u32(output + 12u, face->uv[0]);
                w_u32(output + 20u, face->uv[1]);
                w_u32(output + 28u, face->uv[2]);
                w_u32(output + 32u, xport_gte_read_data(14u));
                entry = ordering_table + 4u * depth_bias + 4u * (depth >> 3);
                w_u32(output, (r_u32(entry) & 0xFFFFFFu) | 0x09000000u);
                w_u32(entry, (r_u32(entry) & 0xFF000000u) | (output & 0xFFFFFFu));
                output += 40u;
            }
        }
    }
    *next_source = records;
    return output;
}

static void build_indexed_textured_quad(MODEL_VERTICES vertices, const uint16 *indices, MODEL_VERTEX *temporary, MODEL_ATTRIBUTE *uv, const uint32 *coords)
{
    uint32 i;
    const MODEL_VERTEX *points[4];
    for (i = 0; i < 4; ++i)
    {
        points[i] = model_vertex(vertices, indices[i]);
    }
    build_quad_grid(temporary, points);
    build_quad_uv(uv, coords);
}

uint32 draw_map_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x800176BC, "1.EXE");

    MODEL_VERTEX temporary[14] = {0};
    while (primitive_count)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)records;
        records += 8;
        sint32 flag, area = 0;
        uint32 entry, depth;
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[0]), 0u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[1]), 1u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[2]), 2u);
        xport_gte_execute(0x280030u);
        --primitive_count;
        load_model_vertex(model_vertex(vertex_base, face->attributes.flat.point[3]), 0u);
        flag = (sint32)draft_gte_control_adapter(31u);
        if (flag >= 0)
        {
            xport_gte_execute(0x1400006u);
            area = (sint32)xport_gte_read_data(24u);
        }
        if (flag < 0 || area >= 1024)
        {
            read_projected_triangle(corners);
            xport_gte_execute(0x180001u);
            xport_gte_write_data(22u, face->attributes.flat.color);
            if (flag >= 0)
                (void)draft_gte_control_adapter(31u);
            corners[3] = xport_gte_read_data(14u);
            if (projected_visible(corners, 4u))
            {
                build_indexed_textured_quad(vertex_base, face->attributes.flat.point, temporary, uv_grid, face->uv);
                if (flag < 0)
                    output = subdivide_clipped_quad(output, ordering_table, uv_grid, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias);
                else
                    output = subdivide_textured_quad(output, ordering_table, uv_grid, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias);
            }
        }
        else if (area >= 0)
        {
            draft_group2_screens(output + 8u, 8u);
            w_u32(output + 12u, face->uv[0]);
            xport_gte_execute(0x180001u);
            w_u32(output + 20u, face->uv[1]);
            w_u32(output + 28u, face->uv[2]);
            w_u32(output + 36u, face->uv[3]);
            xport_gte_execute(0x168002Eu);
            w_u32(output + 4u, face->attributes.flat.color);
            w_u32(output + 32u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            entry = ordering_table + 4u * depth_bias + 4u * (depth >> 3);
            w_u32(output, (r_u32(entry) & 0xFFFFFFu) | 0x09000000u);
            w_u32(entry, (r_u32(entry) & 0xFF000000u) | (output & 0xFFFFFFu));
            output += 40u;
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_split_lit_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x80016770, "1.EXE");

    MODEL_VERTEX temporary[14] = {0};
    xport_gte_write_data(6u, 0x2C808080u);
    while (primitive_count)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)records;
        records += 8;
        sint32 flag;
        uint32 area = 0u, depth;
        load_model_vertex(model_vertex(vertex_base, face->attributes.lit.point[0]), 0u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.lit.point[1]), 1u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.lit.point[2]), 2u);
        xport_gte_execute(0x280030u);
        load_model_vertex(model_vertex(vertex_base, face->attributes.lit.point[3]), 0u);
        --primitive_count;
        flag = (sint32)draft_gte_control_adapter(31u);
        if (flag >= 0)
        {
            xport_gte_execute(0x1400006u);
            area = xport_gte_read_data(24u);
        }
        if (flag < 0 || area + 1023u >= 0x7FFu)
        {
            read_projected_triangle(corners);
            xport_gte_execute(0x180001u);
            load_model_vertex(model_vertex(vertex_base, face->attributes.lit.normal), 0u);
            if (flag >= 0)
                (void)draft_gte_control_adapter(31u);
            corners[3] = xport_gte_read_data(14u);
            if (projected_visible(corners, 4u))
            {
                xport_gte_execute(0xE80413u);
                build_indexed_textured_quad(vertex_base, face->attributes.lit.point, temporary, uv_grid, face->uv);
                if (flag < 0)
                    output = subdivide_two_sided_quad(output, ordering_table, uv_grid, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias);
                else
                    output = subdivide_textured_quad(output, ordering_table, uv_grid, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias);
            }
        }
        else
        {
            draft_group2_screens(output + 8u, 8u);
            w_u32(output + 12u, face->uv[0]);
            xport_gte_execute(0x180001u);
            load_model_vertex(model_vertex(vertex_base, face->attributes.lit.normal), 0u);
            w_u32(output + 36u, face->uv[3]);
            xport_gte_execute(0x168002Eu);
            w_u32(output + 20u, face->uv[1]);
            w_u32(output + 32u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            xport_gte_execute(0xE80413u);
            w_u32(output + 28u, face->uv[2]);
            draft_group2_link(output, ordering_table, depth, depth_bias, 0x09000000u);
            output += 40u;
        }
    }
    *next_source = records;
    return output;
}

uint32 draw_map_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x800188E4, "1.EXE");

    MODEL_VERTEX temporary[14] = {0};
    while (primitive_count)
    {
        const TEXTURED_TRIANGLE *face = (const TEXTURED_TRIANGLE *)records;
        records += 7;
        uint32 i, vertex[3], entry, depth;
        sint32 flag, area;
        for (i = 0u; i < 3u; ++i)
        {
            vertex[i] = face->point[i];
            load_model_vertex(model_vertex(vertex_base, vertex[i]), i);
        }
        xport_gte_execute(0x280030u);
        --primitive_count;
        xport_gte_write_data(22u, face->color);
        flag = (sint32)draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        area = (sint32)xport_gte_read_data(24u);
        if (flag < 0 || area >= 1024)
        {
            read_projected_triangle(corners);
            if (projected_visible(corners, 3u))
            {
                const MODEL_VERTEX *points[3];
                for (i = 0; i < 3; ++i)
                {
                    points[i] = model_vertex(vertex_base, vertex[i]);
                }
                build_triangle_grid(temporary, points);
                uv_grid[0].word = face->uv[0] & 0xFFFFu;
                uv_grid[1].word = (uint16)face->uv[1];
                uv_grid[2].word = face->uv[2];
                fill_triangle_attributes(uv_grid, 2);
                output = subdivide_textured_triangle(output, ordering_table, uv_grid, temporary, face->uv[0] & 0xFFFF0000u, face->uv[1] & 0xFFFF0000u, depth_bias);
            }
        }
        else if (area >= 0)
        {
            draft_group2_screens(output + 8u, 8u);
            w_u32(output + 12u, face->uv[0]);
            xport_gte_execute(0x158002Du);
            w_u32(output + 20u, face->uv[1]);
            w_u32(output + 28u, face->uv[2]);
            w_u32(output + 4u, face->color);
            depth = xport_gte_read_data(7u);
            entry = ordering_table + 4u * depth_bias + 4u * (depth >> 3);
            w_u32(output, (r_u32(entry) & 0xFFFFFFu) | 0x07000000u);
            w_u32(entry, (r_u32(entry) & 0xFF000000u) | (output & 0xFFFFFFu));
            output += 32u;
        }
    }
    *next_source = records;
    return output;
}
