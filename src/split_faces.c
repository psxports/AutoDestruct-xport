#include <stdlib.h>

#include "psx.h"
#include "game_display.h"
#include "model_render.h"
#include "scene_actors.h"

uint8 *draw_split_lit_triangles(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x800170D0, "1.EXE");

    MODEL_VERTEX tmp[14] = {0};
    xport_gte_write_data(6, 0x24808080);
    while (count--)
    {
        const LIT_TEXTURED_TRIANGLE *face = (const LIT_TEXTURED_TRIANGLE *)src;
        src += 6;
        const MODEL_VERTEX *p[3];
        uint32 i;
        sint32 flag;
        sint32 area;
        for (i = 0; i < 3; ++i)
        {
            p[i] = model_vertex(vertices, face->point[i]);
        }
        load_model_triangle(p[0], p[1], p[2]);
        xport_gte_execute(0x280030);
        xport_gte_write_data(0, model_vertex(vertices, face->n)->words[0]);
        xport_gte_write_data(1, model_vertex(vertices, face->n)->words[1]);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (flag < 0 || area >= 1024)
        {
            read_proj_triangle(corners);
            if (proj_visible(corners, 3))
            {
                xport_gte_execute(0xE80413);
                build_triangle_grid(tmp, p);
                uv[0].word = (uint16)face->uv[0];
                uv[1].word = (uint16)face->uv[1];
                uv[2].word = face->uv[2];
                fill_triangle_attrib(uv, 2);
                cursor = subdiv_textured_triangle(cursor, ordering_table, uv, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias);
            }
        }
        else if (area >= 0)
        {
            uint32 depth;
            xport_gte_execute(0x158002D);
            check_packet_space(cursor, sizeof(POLY_FT3));
            POLY_FT3 *poly = (POLY_FT3 *)cursor;
            poly->p[2].uv_attr = face->uv[2];
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            poly->p[1].uv_attr = face->uv[1];
            xport_gte_execute(0xE80413);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 7);
            AddPrim(ordering_table + bucket, poly);
            poly->p[0].uv_attr = face->uv[0];
            poly->rgbc.rgbc = xport_gte_read_data(22);
            cursor += sizeof(*poly);
        }
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_split_lit_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x80016770, "1.EXE");

    MODEL_VERTEX tmp[14] = {0};
    xport_gte_write_data(6, 0x2C808080);
    while (prim_count)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)recs;
        recs += 8;
        sint32 flag;
        uint32 area = 0, depth;
        load_model_vertex(model_vertex(vertex_base, face->attrib.lit.point[0]), 0);
        load_model_vertex(model_vertex(vertex_base, face->attrib.lit.point[1]), 1);
        load_model_vertex(model_vertex(vertex_base, face->attrib.lit.point[2]), 2);
        xport_gte_execute(0x280030);
        load_model_vertex(model_vertex(vertex_base, face->attrib.lit.point[3]), 0);
        --prim_count;
        flag = xport_gte_read_control(31);
        if (flag >= 0)
        {
            xport_gte_execute(0x1400006);
            area = xport_gte_read_data(24);
        }
        if (flag < 0 || area + 1023 >= 0x7FF)
        {
            read_proj_triangle(corners);
            xport_gte_execute(0x180001);
            load_model_vertex(model_vertex(vertex_base, face->attrib.lit.n), 0);
            if (flag >= 0)
                xport_gte_read_control(31);
            corners[3] = xport_gte_read_data(14);
            if (proj_visible(corners, 4))
            {
                xport_gte_execute(0xE80413);
                build_indexed_textured_quad(vertex_base, face->attrib.lit.point, tmp, uv_grid, face->uv);
                if (flag < 0)
                    output = subdiv_two_sided_quad(output, ordering_table, uv_grid, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias);
                else
                    output = subdiv_textured_quad(output, ordering_table, uv_grid, tmp, face->uv[0] & 0xFFFF0000, face->uv[1] & 0xFFFF0000, depth_bias);
            }
        }
        else
        {
            check_packet_space(output, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)output;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            poly->p[0].uv_attr = face->uv[0];
            xport_gte_execute(0x180001);
            load_model_vertex(model_vertex(vertex_base, face->attrib.lit.n), 0);
            poly->p[3].uv_attr = face->uv[3];
            xport_gte_execute(0x168002E);
            poly->p[1].uv_attr = face->uv[1];
            poly->p[3].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            xport_gte_execute(0xE80413);
            poly->p[2].uv_attr = face->uv[2];
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ordering_table + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            output += sizeof(*poly);
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_split_flat_quads(uint8 *packet, const MODEL_RENDER *render, const uint32 *polygons, uint32 count, const uint32 **nextout)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ot = render->ordering;
    uint32 depth = render->depth_bias;

    const MODEL_VERTEX *p;
    MODEL_VERTEX scratch[14] = {0};
    uint32 idxs[4], flag, area, i, j, corners[4];
    FUNCTION_MARKER(0x8001937C, "1.EXE");
    while (count)
    {
        const LIT_QUAD *face = (const LIT_QUAD *)polygons;
        polygons += 5;
        for (i = 0; i < 4; i++)
        {
            idxs[i] = face->point[i];
        }
        for (i = 0; i < 3; i++)
        {
            p = model_vertex(vertices, idxs[i]);
            xport_gte_write_data(2 * i, p->words[0]);
            xport_gte_write_data(2 * i + 1, p->words[1]);
        }
        xport_gte_execute(0x280030);
        p = model_vertex(vertices, idxs[3]);
        xport_gte_write_data(0, p->words[0]);
        xport_gte_write_data(1, p->words[1]);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        count--;
        area = xport_gte_read_data(24);
        if ((sint32)flag >= 0 && area + 1023 < 2047)
        {
            check_packet_space(packet, sizeof(POLY_F4));
            POLY_F4 *poly = (POLY_F4 *)packet;
            for (i = 0; i < 3; i++)
            {
                poly->p[i].xy = xport_gte_read_data(12 + i);
            }
            xport_gte_execute(0x180001);
            p = model_vertex(vertices, face->n);
            xport_gte_write_data(0, p->words[0]);
            xport_gte_write_data(1, p->words[1]);
            poly->p[3].xy = xport_gte_read_data(14);
            xport_gte_execute(0x168002E);
            xport_gte_write_data(6, face->color);
            uint32 bucket = depth + (xport_gte_read_data(7) >> 3);
            xport_gte_execute(0x108041B);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 5);
            AddPrim(ot + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            packet += sizeof(*poly);
        }
        else
        {
            read_proj_triangle(corners);
            xport_gte_execute(0x180001);
            p = model_vertex(vertices, face->n);
            xport_gte_write_data(0, p->words[0]);
            xport_gte_write_data(1, p->words[1]);
            corners[3] = xport_gte_read_data(14);
            if (proj_visible(corners, 4))
            {
                xport_gte_write_data(6, face->color);
                xport_gte_execute(0x108041B);
                const MODEL_VERTEX *points[4];
                for (j = 0; j < 4; ++j)
                {
                    points[j] = model_vertex(vertices, idxs[j]);
                }
                build_quad_grid(scratch, points);
                packet = subdiv_two_sided_flat_quad(packet, ot, scratch, depth);
            }
        }
    }
    *nextout = polygons;
    return packet;
}
