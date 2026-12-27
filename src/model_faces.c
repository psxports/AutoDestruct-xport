#include <stdlib.h>

#include "psx.h"
#include "game_display.h"
#include "model_render.h"
#include "scene_actors.h"

static uint8 *draw_textured_quad_faces(uint8 *cursor, MODEL_VERTICES vertices, const uint32 *src, uint32 *ot, uint32 bias, uint32 count, const uint32 **next_src, uint32 unlit)
{
    MODEL_ATTRIBUTE uv[14] = {0};
    MODEL_VERTEX grid[14] = {0};
    if (unlit == 0)
        xport_gte_write_data(6, 0x2C808080);
    while (count != 0)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)src;
        src += 8;
        const MODEL_VERTEX *quad_vertices[4];
        uint32 subdiv = 0, clipping = 0;
        sint32 area = 0;
        for (uint32 idx = 0; idx < 4; ++idx)
        {
            quad_vertices[idx] = model_vertex(vertices, (unlit ? face->attrib.flat.point[idx] : face->attrib.lit.point[idx]));
        }
        for (uint32 idx = 0; idx < 3; ++idx)
        {
            load_model_vertex(quad_vertices[idx], idx);
        }
        xport_gte_execute(0x280030);
        load_model_vertex(quad_vertices[3], 0);
        --count;
        if ((sint32)xport_gte_read_control(31) < 0)
        {
            subdiv = 1;
            clipping = 1;
        }
        else
        {
            xport_gte_execute(0x1400006);
            area = xport_gte_read_data(24);
            if (unlit != 0)
                subdiv = area + 1023u >= 2047;
            else if (area >= 0)
                subdiv = area >= 1024;
        }
        if (subdiv != 0)
        {
            uint32 points[4];
            for (uint32 idx = 0; idx < 3; ++idx)
            {
                points[idx] = xport_gte_read_data(12 + idx);
            }
            xport_gte_execute(0x180001);
            if (unlit != 0)
                xport_gte_write_data(22, face->attrib.flat.color);
            else
                load_model_vertex(model_vertex(vertices, face->attrib.lit.n), 0);
            if (clipping == 0)
                xport_gte_read_control(31);
            points[3] = xport_gte_read_data(14);
            if (proj_visible(points, 4))
            {
                uint32 clut = face->uv[0] & 0xFFFF0000, tpage = face->uv[1] & 0xFFFF0000;
                if (unlit == 0)
                    xport_gte_execute(0xE80413);
                build_quad_grid(grid, quad_vertices);
                build_quad_uv(uv, face->uv);
                if (clipping == 0)
                    cursor = subdiv_textured_quad(cursor, ot, uv, grid, clut, tpage, bias);
                else
                {
                    if (unlit)
                        cursor = subdiv_two_sided_quad(cursor, ot, uv, grid, clut, tpage, bias);
                    else
                        cursor = subdiv_clipped_quad(cursor, ot, uv, grid, clut, tpage, bias);
                }
            }
        }
        else if (unlit != 0 || area >= 0)
        {
            uint32 depth;
            check_packet_space(cursor, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)cursor;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            if (unlit != 0)
            {
                poly->p[0].uv_attr = face->uv[0];
                xport_gte_execute(0x180001);
                poly->p[1].uv_attr = face->uv[1];
                poly->p[2].uv_attr = face->uv[2];
                poly->p[3].uv_attr = face->uv[3];
                poly->rgbc.rgbc = face->attrib.flat.color;
                xport_gte_execute(0x168002E);
                poly->p[3].xy.xy = xport_gte_read_data(14);
                depth = xport_gte_read_data(7);
            }
            else
            {
                poly->p[3].uv_attr = face->uv[3];
                xport_gte_execute(0x180001);
                load_model_vertex(model_vertex(vertices, face->attrib.lit.n), 0);
                poly->p[0].uv_attr = face->uv[0];
                xport_gte_execute(0x168002E);
                poly->p[2].uv_attr = face->uv[2];
                poly->p[3].xy.xy = xport_gte_read_data(14);
                depth = xport_gte_read_data(7);
                xport_gte_execute(0xE80413);
            }
            uint32 bucket = bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ot + bucket, poly);
            if (unlit == 0)
            {
                poly->p[1].uv_attr = face->uv[1];
                poly->rgbc.rgbc = xport_gte_read_data(22);
            }
            cursor += sizeof(*poly);
        }
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_quad_strips(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    uint32 corners[4];
    FUNCTION_MARKER(0x8001545C, "1.EXE");

    MODEL_VERTEX tmp[14] = {0};
    xport_gte_write_data(6, 0x2C808080);
    while (count--)
    {
        const MODEL_STRIP *strip = (const MODEL_STRIP *)src;
        uint32 words = (strip->header >> 12 & 4095) + 1;
        uint32 faces = (words - 5) / 3;
        for (uint32 part = 0; part < faces; ++part)
        {
            const STRIP_FACE *strip_face = &strip->faces[part];
            const MODEL_VERTEX *p[4];
            uint32 i;
            sint32 flag;
            sint32 area = 0;
            for (i = 0; i < 4; ++i)
            {
                p[i] = model_vertex(vertices, strip_face->point[i]);
            }
            load_model_triangle(p[0], p[1], p[2]);
            xport_gte_execute(0x280030);
            xport_gte_write_data(0, p[3]->words[0]);
            xport_gte_write_data(1, p[3]->words[1]);
            flag = xport_gte_read_control(31);
            if (flag >= 0)
            {
                xport_gte_execute(0x1400006);
                area = xport_gte_read_data(24);
            }
            if (flag < 0 || area >= 0 && area >= 1024)
            {
                read_proj_triangle(corners);
                xport_gte_execute(0x180001);
                xport_gte_write_data(0, model_vertex(vertices, strip_face->n)->words[0]);
                xport_gte_write_data(1, model_vertex(vertices, strip_face->n)->words[1]);
                if (flag >= 0)
                    xport_gte_read_control(31);
                corners[3] = xport_gte_read_data(14);
                if (proj_visible(corners, 4))
                {
                    xport_gte_execute(0xE80413);
                    build_quad_grid(tmp, p);
                    build_quad_uv(uv, strip->uv);
                    if (flag < 0)
                    {
                        cursor = subdiv_clipped_quad(cursor, ordering_table, uv, tmp, strip->uv[0] & 0xFFFF0000, strip->uv[1] & 0xFFFF0000, depth_bias);
                    }
                    else
                    {
                        cursor = subdiv_textured_quad(cursor, ordering_table, uv, tmp, strip->uv[0] & 0xFFFF0000, strip->uv[1] & 0xFFFF0000, depth_bias);
                    }
                }
            }
            else if (area >= 0)
            {
                uint32 depth;
                check_packet_space(cursor, sizeof(POLY_FT4));
                POLY_FT4 *poly = (POLY_FT4 *)cursor;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                poly->p[0].uv_attr = strip->uv[0];
                xport_gte_execute(0x180001);
                xport_gte_write_data(0, model_vertex(vertices, strip_face->n)->words[0]);
                xport_gte_write_data(1, model_vertex(vertices, strip_face->n)->words[1]);
                poly->p[1].uv_attr = strip->uv[1];
                xport_gte_execute(0x168002E);
                poly->p[3].uv_attr = strip->uv[3];
                poly->p[3].xy.xy = xport_gte_read_data(14);
                depth = xport_gte_read_data(7);
                xport_gte_execute(0xE80413);
                poly->p[2].uv_attr = strip->uv[2];
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 9);
                AddPrim(ordering_table + bucket, poly);
                poly->rgbc.rgbc = xport_gte_read_data(22);
                cursor += sizeof(*poly);
            }
        }
        src += words;
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_gouraud_quads(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001A660, "1.EXE");

    while (count--)
    {
        const GOURAUD_QUAD *face = (const GOURAUD_QUAD *)src;
        src += 6;
        uint32 depth;
        load_model_triangle(model_vertex(vertices, face->corner[0].point), model_vertex(vertices, face->corner[1].point), model_vertex(vertices, face->corner[2].point));
        xport_gte_execute(0x280030);
        xport_gte_write_data(0, model_vertex(vertices, face->corner[3].point)->words[0]);
        xport_gte_write_data(1, model_vertex(vertices, face->corner[3].point)->words[1]);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) >= 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            if (depth)
            {
                check_packet_space(cursor, sizeof(POLY_G4));
                POLY_G4 *poly = (POLY_G4 *)cursor;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                xport_gte_execute(0x180001);
                load_model_triangle(model_vertex(vertices, face->corner[0].n), model_vertex(vertices, face->corner[1].n), model_vertex(vertices, face->corner[2].n));
                xport_gte_write_data(6, face->color);
                poly->p[3].xy.xy = xport_gte_read_data(14);
                xport_gte_execute(0x118043F);
                xport_gte_write_data(0, model_vertex(vertices, face->corner[3].n)->words[0]);
                xport_gte_write_data(1, model_vertex(vertices, face->corner[3].n)->words[1]);
                poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
                poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
                poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
                xport_gte_execute(0x108041B);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 8);
                AddPrim(ordering_table + bucket, poly);
                poly->p[3].rgbc.rgbc = xport_gte_read_data(22);
                cursor += sizeof(*poly);
            }
        }
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_rotated_gouraud_quads(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv[14] = {0};
    FUNCTION_MARKER(0x8001B76C, "1.EXE");

    uint32 saved[5], i;
    xport_gte_write_data(6, 0x3C808080);
    for (i = 0; i < 5; ++i)
    {
        saved[i] = xport_gte_read_control(i);
    }
    // read translation controls but restore only the rotation
    for (i = 5; i < 8; ++i)
    {
        xport_gte_read_control(i);
    }
    while (count--)
    {
        const SHADED_TEXTURED_QUAD *face = (const SHADED_TEXTURED_QUAD *)src;
        src += 9;
        uint32 depth;
        load_model_triangle(model_vertex(vertices, face->corner[0].point), model_vertex(vertices, face->corner[1].point), model_vertex(vertices, face->corner[2].point));
        xport_gte_execute(0x280030);
        xport_gte_write_data(0, model_vertex(vertices, face->corner[3].point)->words[0]);
        xport_gte_write_data(1, model_vertex(vertices, face->corner[3].point)->words[1]);
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        if (depth)
        {
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) >= 0)
            {
                check_packet_space(cursor, sizeof(POLY_GT4));
                POLY_GT4 *poly = (POLY_GT4 *)cursor;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                xport_gte_execute(0x180001);
                load_model_triangle(model_vertex(vertices, face->corner[0].n), model_vertex(vertices, face->corner[1].n), model_vertex(vertices, face->corner[2].n));
                poly->p[3].xy.xy = xport_gte_read_data(14);
                xport_gte_execute(0xF80416);
                uv[0].word = (uint16)face->uv[0];
                uv[2].word = (uint16)face->uv[1];
                XASSERT(scene_actors.lit.draw);
                if (!scene_actors.lit.draw)
                    abort();
                load_rot(&scene_actors.lit.draw->rot);
                xport_gte_execute(0x486012);
                uv[6].word = face->uv[2];
                uv[8].word = face->uv[3];
                uv[0].channel[0] = (uint8)(((sint16)xport_gte_read_data(9) >> 6) + 64);
                xport_gte_execute(0x48E012);
                xport_gte_write_data(0, model_vertex(vertices, face->corner[3].n)->words[0]);
                xport_gte_write_data(1, model_vertex(vertices, face->corner[3].n)->words[1]);
                uv[2].channel[0] = (uint8)(((sint16)xport_gte_read_data(9) >> 6) + 64);
                xport_gte_execute(0x496012);
                poly->p[0].uv_attr = face->uv[0] & 0xFFFF0000 | uv[0].word;
                uv[6].channel[0] = (uint8)(((sint16)xport_gte_read_data(9) >> 6) + 64);
                xport_gte_execute(0x486012);
                poly->p[1].uv_attr = face->uv[1] & 0xFFFF0000 | uv[2].word;
                uv[8].channel[0] = (uint8)(((sint16)xport_gte_read_data(9) >> 6) + 64);
                for (i = 0; i < 5; ++i)
                {
                    xport_gte_write_control(i, saved[i]);
                }
                poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
                poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
                poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
                xport_gte_execute(0xE80413);
                poly->p[3].uv_attr = uv[8].word;
                poly->p[2].uv_attr = uv[6].word;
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
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_lit_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80017550, "1.EXE");

    xport_gte_write_data(6, 0x24808080);
    while (prim_count != 0)
    {
        const LIT_TEXTURED_TRIANGLE *face = (const LIT_TEXTURED_TRIANGLE *)recs;
        recs += 6;
        load_model_vertex(model_vertex(vertex_base, face->point[0]), 0);
        load_model_vertex(model_vertex(vertex_base, face->point[1]), 1);
        load_model_vertex(model_vertex(vertex_base, face->point[2]), 2);
        xport_gte_execute(0x280030);
        load_model_vertex(model_vertex(vertex_base, face->n), 0);
        --prim_count;
        xport_gte_execute(0x158002D);
        {
            uint32 depth = xport_gte_read_data(7);
            if (depth != 0)
            {
                check_packet_space(output, sizeof(POLY_FT3));
                POLY_FT3 *poly = (POLY_FT3 *)output;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                poly->p[0].uv_attr = face->uv[0];
                xport_gte_execute(0xE80413);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 7);
                AddPrim(ordering_table + bucket, poly);
                poly->p[1].uv_attr = face->uv[1];
                poly->p[2].uv_attr = face->uv[2];
                poly->rgbc.rgbc = xport_gte_read_data(22);
                output += sizeof(*poly);
            }
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_lit_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80015E0C, "1.EXE");
    return draw_textured_quad_faces(output, vertex_base, recs, ordering_table, depth_bias, prim_count, next_src, 0);
}

uint8 *draw_unlit_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80017FD0, "1.EXE");
    return draw_textured_quad_faces(output, vertex_base, recs, ordering_table, depth_bias, prim_count, next_src, 1);
}

uint8 *draw_gouraud_triangles(uint8 *packet, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ot = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001A838, "1.EXE");

    const MODEL_VERTEX *vertex;
    uint32 i, j, depth;
    for (i = 0; i < count; ++i)
    {
        const GOURAUD_TRIANGLE *face = (const GOURAUD_TRIANGLE *)src;
        src += 5;
        for (j = 0; j < 3; ++j)
        {
            vertex = model_vertex(vertices, face->corner[j].point);
            xport_gte_write_data(j * 2, vertex->words[0]);
            xport_gte_write_data(j * 2 + 1, vertex->words[1]);
        }
        xport_gte_execute(0x280030);
        for (j = 0; j < 3; ++j)
        {
            vertex = model_vertex(vertices, face->corner[j].n);
            xport_gte_write_data(j * 2, vertex->words[0]);
            xport_gte_write_data(j * 2 + 1, vertex->words[1]);
        }
        xport_gte_execute(0x1400006);
        xport_gte_write_data(6, face->color);
        if ((sint32)xport_gte_read_data(24) >= 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            if (depth)
            {
                check_packet_space(packet, sizeof(POLY_G3));
                POLY_G3 *poly = (POLY_G3 *)packet;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                xport_gte_execute(0x118043F);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 6);
                AddPrim(ot + bucket, poly);
                poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
                poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
                poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
                packet += sizeof(*poly);
            }
        }
    }
    *next = src;
    return packet;
}

uint8 *draw_rotated_gouraud_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    MODEL_ATTRIBUTE uv_grid[14] = {0};
    FUNCTION_MARKER(0x8001BB70, "1.EXE");

    uint32 saved[8], i;
    xport_gte_write_data(6, 0x34808080);
    for (i = 0; i < 8; ++i)
    {
        saved[i] = xport_gte_read_control(i);
    }
    while (prim_count)
    {
        const SHADED_TEXTURED_TRIANGLE *face = (const SHADED_TEXTURED_TRIANGLE *)recs;
        recs += 7;
        uint32 depth, first_ir, second_ir, third_ir;
        for (i = 0; i < 3; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].point), i);
        }
        xport_gte_execute(0x280030);
        for (i = 0; i < 3; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].n), i);
        }
        --prim_count;
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        if (depth)
        {
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) >= 0)
            {
                check_packet_space(output, sizeof(POLY_GT3));
                POLY_GT3 *poly = (POLY_GT3 *)output;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                XASSERT(scene_actors.lit.draw);
                if (!scene_actors.lit.draw)
                    abort();
                load_rot(&scene_actors.lit.draw->rot);
                xport_gte_execute(0x486012);
                uv_grid[0].word = (uint16)face->uv[0];
                uv_grid[1].word = (uint16)face->uv[1];
                first_ir = xport_gte_read_data(9);
                xport_gte_read_data(10);
                xport_gte_read_data(11);
                xport_gte_execute(0x48E012);
                uv_grid[0].channel[0] = (uint8)(((sint16)first_ir >> 6) + 64);
                uv_grid[2].word = face->uv[2];
                second_ir = xport_gte_read_data(9);
                xport_gte_read_data(10);
                xport_gte_read_data(11);
                xport_gte_execute(0x496012);
                uv_grid[1].channel[0] = (uint8)(((sint16)second_ir >> 6) + 64);
                third_ir = xport_gte_read_data(9);
                xport_gte_read_data(10);
                xport_gte_read_data(11);
                for (i = 0; i < 5; ++i)
                {
                    xport_gte_write_control(i, saved[i]);
                }
                uv_grid[2].channel[0] = (uint8)(((sint16)third_ir >> 6) + 64);
                xport_gte_execute(0xF80416);
                poly->p[0].uv_attr = face->uv[0] & 0xFFFF0000 | uv_grid[0].word;
                poly->p[1].uv_attr = face->uv[1] & 0xFFFF0000 | uv_grid[1].word;
                poly->p[2].uv_attr = uv_grid[2].word;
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
    }
    *next_src = recs;
    return output;
}
