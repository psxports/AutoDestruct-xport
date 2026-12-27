#include <stdlib.h>

#include "psx.h"
#include "game_display.h"
#include "model_render.h"
#include "scene_actors.h"

void build_indexed_textured_quad(MODEL_VERTICES vertices, const uint16 *idxs, MODEL_VERTEX *tmp, MODEL_ATTRIBUTE *uv, const uint32 *coords)
{
    uint32 i;
    const MODEL_VERTEX *points[4];
    for (i = 0; i < 4; ++i)
    {
        points[i] = model_vertex(vertices, idxs[i]);
    }
    build_quad_grid(tmp, points);
    build_quad_uv(uv, coords);
}

uint8 *draw_map_gouraud_textured_quads(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x8001998C, "1.EXE");

    MODEL_VERTEX tmp[14] = {0};
    MODEL_ATTRIBUTE colors[14] = {0};
    xport_gte_write_data(6, 0x3C808080);
    while (count--)
    {
        const SHADED_TEXTURED_QUAD *face = (const SHADED_TEXTURED_QUAD *)src;
        src += 9;
        const MODEL_VERTEX *p[4];
        uint32 i;
        sint32 flag;
        sint32 area;
        uint32 depth;
        for (i = 0; i < 4; ++i)
        {
            p[i] = model_vertex(vertices, face->corner[i].point);
        }
        load_model_triangle(p[0], p[1], p[2]);
        xport_gte_execute(0x280030);
        xport_gte_write_data(0, p[3]->words[0]);
        xport_gte_write_data(1, p[3]->words[1]);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (flag < 0 || area >= 1024)
        {
            read_proj_triangle(corners);
            xport_gte_execute(0x180001);
            corners[3] = xport_gte_read_data(14);
            xport_gte_write_data(0, model_vertex(vertices, face->corner[3].n)->words[0]);
            xport_gte_write_data(1, model_vertex(vertices, face->corner[3].n)->words[1]);
            if (proj_visible(corners, 4))
            {
                xport_gte_execute(0xE80413);
                colors[8].word = xport_gte_read_data(22);
                load_model_triangle(model_vertex(vertices, face->corner[0].n), model_vertex(vertices, face->corner[1].n), model_vertex(vertices, face->corner[2].n));
                xport_gte_execute(0xF80416);
                build_quad_grid(tmp, p);
                build_quad_uv(uv, face->uv);
                colors[0].word = xport_gte_read_data(20);
                colors[2].word = xport_gte_read_data(21);
                colors[6].word = xport_gte_read_data(22);
                fill_quad_attrib(colors, 3);
                cursor = subdiv_gouraud_quad(cursor, ordering_table, uv, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias, colors);
            }
        }
        else if (area >= 0)
        {
            check_packet_space(cursor, sizeof(POLY_GT4));
            POLY_GT4 *poly = (POLY_GT4 *)cursor;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_execute(0x180001);
            load_model_triangle(model_vertex(vertices, face->corner[0].n), model_vertex(vertices, face->corner[1].n), model_vertex(vertices, face->corner[2].n));
            xport_gte_execute(0x168002E);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            xport_gte_execute(0xF80416);
            poly->p[2].uv_attr = face->uv[2];
            poly->p[3].uv_attr = face->uv[3];
            poly->p[1].uv_attr = face->uv[1];
            xport_gte_write_data(0, model_vertex(vertices, face->corner[3].n)->words[0]);
            xport_gte_write_data(1, model_vertex(vertices, face->corner[3].n)->words[1]);
            poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
            poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
            poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
            poly->p[0].uv_attr = face->uv[0];
            xport_gte_execute(0xE80413);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 12);
            AddPrim(ordering_table + bucket, poly);
            poly->p[3].rgbc.rgbc = xport_gte_read_data(22);
            cursor += sizeof(*poly);
        }
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_map_gouraud_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    FUNCTION_MARKER(0x8001A110, "1.EXE");

    MODEL_VERTEX grid[14] = {0};
    MODEL_ATTRIBUTE colors[14] = {0};
    xport_gte_write_data(6, 0x34808080);
    while (prim_count != 0)
    {
        const SHADED_TEXTURED_TRIANGLE *face = (const SHADED_TEXTURED_TRIANGLE *)recs;
        recs += 7;
        const MODEL_VERTEX *vertices[3];
        uint32 points[3], flags;
        sint32 area;
        for (uint32 idx = 0; idx < 3; ++idx)
        {
            vertices[idx] = model_vertex(vertex_base, face->corner[idx].point);
            load_model_vertex(vertices[idx], idx);
        }
        xport_gte_execute(0x280030);
        for (uint32 idx = 0; idx < 3; ++idx)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[idx].n), idx);
        }
        flags = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        --prim_count;
        area = xport_gte_read_data(24);
        if ((sint32)flags < 0 || area >= 1024)
        {
            for (uint32 idx = 0; idx < 3; ++idx)
            {
                points[idx] = xport_gte_read_data(12 + idx);
            }
            if (proj_visible(points, 3))
            {
                uint32 first_uv = face->uv[0], second_uv = face->uv[1];
                xport_gte_execute(0xF80416);
                build_triangle_grid(grid, vertices);
                uv_grid[0].word = first_uv & 0xFFFF;
                uv_grid[1].word = second_uv & 0xFFFF;
                uv_grid[2].word = face->uv[2];
                fill_triangle_attrib(uv_grid, 2);
                for (uint32 idx = 0; idx < 3; ++idx)
                {
                    colors[idx].word = xport_gte_read_data(20 + idx);
                }
                fill_triangle_attrib(colors, 3);
                output = subdiv_gouraud_triangle(output, ordering_table, uv_grid, grid, first_uv & 0xFFFF0000, second_uv & 0xFFFF0000, depth_bias, colors);
            }
        }
        else if (area >= 0)
        {
            uint32 depth;
            xport_gte_execute(0x158002D);
            check_packet_space(output, sizeof(POLY_GT3));
            POLY_GT3 *poly = (POLY_GT3 *)output;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            poly->p[0].uv_attr = face->uv[0];
            xport_gte_execute(0xF80416);
            poly->p[1].uv_attr = face->uv[1];
            poly->p[2].uv_attr = face->uv[2];
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ordering_table + bucket, poly);
            poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
            poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
            poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
            output += sizeof(*poly);
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_map_flat_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80018D44, "1.EXE");

    MODEL_VERTEX grid[14] = {0};
    while (prim_count != 0)
    {
        const LIT_QUAD *face = (const LIT_QUAD *)recs;
        recs += 5;
        const MODEL_VERTEX *vertices[4];
        sint32 flags;
        sint32 area;
        for (uint32 idx = 0; idx < 4; ++idx)
        {
            vertices[idx] = model_vertex(vertex_base, face->point[idx]);
        }
        for (uint32 idx = 0; idx < 3; ++idx)
        {
            load_model_vertex(vertices[idx], idx);
        }
        xport_gte_execute(0x280030);
        load_model_vertex(vertices[3], 0);
        flags = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        --prim_count;
        area = xport_gte_read_data(24);
        if (flags < 0 || area >= 1024)
        {
            uint32 points[4];
            for (uint32 idx = 0; idx < 3; ++idx)
            {
                points[idx] = xport_gte_read_data(12 + idx);
            }
            xport_gte_execute(0x180001);
            load_model_vertex(model_vertex(vertex_base, face->n), 0);
            points[3] = xport_gte_read_data(14);
            if (proj_visible(points, 4))
            {
                xport_gte_write_data(6, face->color);
                xport_gte_execute(0x108041B);
                build_quad_grid(grid, vertices);
                output = subdiv_flat_quad(output, ordering_table, grid, depth_bias);
            }
        }
        else if (area >= 0)
        {
            uint32 depth;
            check_packet_space(output, sizeof(POLY_F4));
            POLY_F4 *poly = (POLY_F4 *)output;
            poly->p[0].xy = xport_gte_read_data(12);
            poly->p[1].xy = xport_gte_read_data(13);
            poly->p[2].xy = xport_gte_read_data(14);
            xport_gte_execute(0x180001);
            load_model_vertex(model_vertex(vertex_base, face->n), 0);
            poly->p[3].xy = xport_gte_read_data(14);
            xport_gte_execute(0x168002E);
            xport_gte_write_data(6, face->color);
            depth = xport_gte_read_data(7);
            xport_gte_execute(0x108041B);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 5);
            AddPrim(ordering_table + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            output += sizeof(*poly);
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_map_flat_triangles(uint8 *packet, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ot = render->ordering;
    uint32 bias = render->depth_bias;
    FUNCTION_MARKER(0x80019220, "1.EXE");

    const MODEL_VERTEX *vertex;
    uint32 i, j, depth;
    for (i = 0; i < count; ++i)
    {
        const LIT_TRIANGLE *face = (const LIT_TRIANGLE *)src;
        src += 4;
        for (j = 0; j < 3; ++j)
        {
            vertex = model_vertex(vertices, face->point[j]);
            xport_gte_write_data(j * 2, vertex->words[0]);
            xport_gte_write_data(j * 2 + 1, vertex->words[1]);
        }
        xport_gte_execute(0x280030);
        vertex = model_vertex(vertices, face->n);
        xport_gte_write_data(0, vertex->words[0]);
        xport_gte_write_data(1, vertex->words[1]);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) >= 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            if (depth)
            {
                check_packet_space(packet, sizeof(POLY_F3));
                POLY_F3 *poly = (POLY_F3 *)packet;
                poly->p[0].xy = xport_gte_read_data(12);
                poly->p[1].xy = xport_gte_read_data(13);
                poly->p[2].xy = xport_gte_read_data(14);
                xport_gte_write_data(6, face->color);
                xport_gte_execute(0x108041B);
                uint32 bucket = bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 4);
                AddPrim(ot + bucket, poly);
                poly->rgbc.rgbc = xport_gte_read_data(22);
                packet += sizeof(*poly);
            }
        }
    }
    *next = src;
    return packet;
}

uint8 *draw_map_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x800176BC, "1.EXE");

    MODEL_VERTEX tmp[14] = {0};
    while (prim_count)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)recs;
        recs += 8;
        sint32 flag, area = 0;
        uint32 depth;
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[0]), 0);
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[1]), 1);
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[2]), 2);
        xport_gte_execute(0x280030);
        --prim_count;
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[3]), 0);
        flag = xport_gte_read_control(31);
        if (flag >= 0)
        {
            xport_gte_execute(0x1400006);
            area = xport_gte_read_data(24);
        }
        if (flag < 0 || area >= 1024)
        {
            read_proj_triangle(corners);
            xport_gte_execute(0x180001);
            xport_gte_write_data(22, face->attrib.flat.color);
            if (flag >= 0)
                xport_gte_read_control(31);
            corners[3] = xport_gte_read_data(14);
            if (proj_visible(corners, 4))
            {
                build_indexed_textured_quad(vertex_base, face->attrib.flat.point, tmp, uv_grid, face->uv);
                if (flag < 0)
                    output = subdiv_clipped_quad(output, ordering_table, uv_grid, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias);
                else
                    output = subdiv_textured_quad(output, ordering_table, uv_grid, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias);
            }
        }
        else if (area >= 0)
        {
            check_packet_space(output, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)output;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            poly->p[0].uv_attr = face->uv[0];
            xport_gte_execute(0x180001);
            poly->p[1].uv_attr = face->uv[1];
            poly->p[2].uv_attr = face->uv[2];
            poly->p[3].uv_attr = face->uv[3];
            xport_gte_execute(0x168002E);
            poly->rgbc.rgbc = face->attrib.flat.color;
            poly->p[3].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ordering_table + bucket, poly);
            output += sizeof(*poly);
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_map_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x800188E4, "1.EXE");

    MODEL_VERTEX tmp[14] = {0};
    while (prim_count)
    {
        const TEXTURED_TRIANGLE *face = (const TEXTURED_TRIANGLE *)recs;
        recs += 7;
        uint32 i, vertex[3], depth;
        sint32 flag, area;
        for (i = 0; i < 3; ++i)
        {
            vertex[i] = face->point[i];
            load_model_vertex(model_vertex(vertex_base, vertex[i]), i);
        }
        xport_gte_execute(0x280030);
        --prim_count;
        xport_gte_write_data(22, face->color);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (flag < 0 || area >= 1024)
        {
            read_proj_triangle(corners);
            if (proj_visible(corners, 3))
            {
                const MODEL_VERTEX *points[3];
                for (i = 0; i < 3; ++i)
                {
                    points[i] = model_vertex(vertex_base, vertex[i]);
                }
                build_triangle_grid(tmp, points);
                uv_grid[0].word = face->uv[0] & 0xFFFF;
                uv_grid[1].word = (uint16)face->uv[1];
                uv_grid[2].word = face->uv[2];
                fill_triangle_attrib(uv_grid, 2);
                output = subdiv_textured_triangle(output, ordering_table, uv_grid, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias);
            }
        }
        else if (area >= 0)
        {
            check_packet_space(output, sizeof(POLY_FT3));
            POLY_FT3 *poly = (POLY_FT3 *)output;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            poly->p[0].uv_attr = face->uv[0];
            xport_gte_execute(0x158002D);
            poly->p[1].uv_attr = face->uv[1];
            poly->p[2].uv_attr = face->uv[2];
            poly->rgbc.rgbc = face->color;
            depth = xport_gte_read_data(7);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 7);
            AddPrim(ordering_table + bucket, poly);
            output += sizeof(*poly);
        }
    }
    *next_src = recs;
    return output;
}
