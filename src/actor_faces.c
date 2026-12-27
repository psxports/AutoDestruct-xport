#include <stdlib.h>

#include "psx.h"
#include "game_display.h"
#include "model_render.h"
#include "scene_actors.h"

uint8 *draw_actor_flat_triangles(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001C25C, "1.EXE");

    while (count--)
    {
        const LIT_TRIANGLE *face = (const LIT_TRIANGLE *)src;
        src += 4;
        uint32 depth;
        load_model_triangle(model_vertex(vertices, face->point[0]), model_vertex(vertices, face->point[1]), model_vertex(vertices, face->point[2]));
        xport_gte_execute(0x280030);
        check_packet_space(cursor, sizeof(POLY_F3));
        POLY_F3 *poly = (POLY_F3 *)cursor;
        poly->rgbc.rgbc = face->color;
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        if (depth)
        {
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) >= 0)
            {
                poly->p[0].xy = xport_gte_read_data(12);
                poly->p[1].xy = xport_gte_read_data(13);
                poly->p[2].xy = xport_gte_read_data(14);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 4);
                AddPrim(ordering_table + bucket, poly);
                cursor += sizeof(*poly);
            }
        }
    }
    *next_src = src;
    return cursor;
}

uint8 *draw_actor_flat_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001C384, "1.EXE");

    while (prim_count != 0)
    {
        const LIT_QUAD *face = (const LIT_QUAD *)recs;
        recs += 5;
        load_model_vertex(model_vertex(vertex_base, face->point[0]), 0);
        load_model_vertex(model_vertex(vertex_base, face->point[1]), 1);
        load_model_vertex(model_vertex(vertex_base, face->point[2]), 2);
        xport_gte_execute(0x280030);
        load_model_vertex(model_vertex(vertex_base, face->point[3]), 0);
        xport_gte_execute(0x158002D);
        --prim_count;
        {
            uint32 depth = xport_gte_read_data(7);
            if (depth != 0)
            {
                xport_gte_execute(0x1400006);
                if ((sint32)xport_gte_read_data(24) >= 0)
                {
                    check_packet_space(output, sizeof(POLY_F4));
                    POLY_F4 *poly = (POLY_F4 *)output;
                    poly->p[0].xy = xport_gte_read_data(12);
                    poly->p[1].xy = xport_gte_read_data(13);
                    poly->p[2].xy = xport_gte_read_data(14);
                    xport_gte_execute(0x180001);
                    poly->rgbc.rgbc = face->color;
                    poly->p[3].xy = xport_gte_read_data(14);
                    uint32 bucket = depth_bias + (depth >> 3);
                    XASSERT(bucket < 2048);
                    if (bucket >= 2048)
                        abort();
                    setlen(poly, 5);
                    AddPrim(ordering_table + bucket, poly);
                    output += sizeof(*poly);
                }
            }
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_actor_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001BF94, "1.EXE");

    while (prim_count)
    {
        const TEXTURED_QUAD *face = (const TEXTURED_QUAD *)recs;
        recs += 8;
        uint32 depth;
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[0]), 0);
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[1]), 1);
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[2]), 2);
        xport_gte_execute(0x280030);
        load_model_vertex(model_vertex(vertex_base, face->attrib.flat.point[3]), 0);
        xport_gte_execute(0x158002D);
        --prim_count;
        depth = xport_gte_read_data(7);
        if (depth)
        {
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) >= 0)
            {
                check_packet_space(output, sizeof(POLY_FT4));
                POLY_FT4 *poly = (POLY_FT4 *)output;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                poly->p[3].uv_attr = face->uv[3];
                xport_gte_execute(0x180001);
                poly->rgbc.rgbc = face->attrib.flat.color;
                poly->p[0].uv_attr = face->uv[0];
                poly->p[1].uv_attr = face->uv[1];
                poly->p[2].uv_attr = face->uv[2];
                poly->p[3].xy.xy = xport_gte_read_data(14);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 9);
                AddPrim(ordering_table + bucket, poly);
                output += sizeof(*poly);
            }
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_actor_gouraud_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001B3B4, "1.EXE");

    xport_gte_write_data(6, 0x34808080);
    while (prim_count)
    {
        const SHADED_TEXTURED_TRIANGLE *face = (const SHADED_TEXTURED_TRIANGLE *)recs;
        recs += 7;
        uint32 i, depth;
        for (i = 0; i < 3; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].point), i);
        }
        xport_gte_execute(0x280030);
        for (i = 0; i < 3; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].n), i);
        }
        xport_gte_execute(0x158002D);
        --prim_count;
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
                poly->p[2].uv_attr = face->uv[2];
                xport_gte_execute(0xF80416);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 9);
                AddPrim(ordering_table + bucket, poly);
                poly->p[0].uv_attr = face->uv[0];
                poly->p[1].uv_attr = face->uv[1];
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

uint8 *draw_actor_gouraud_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001B560, "1.EXE");

    xport_gte_write_data(6, 0x3C808080);
    while (prim_count)
    {
        const SHADED_TEXTURED_QUAD *face = (const SHADED_TEXTURED_QUAD *)recs;
        recs += 9;
        uint32 i, depth;
        for (i = 0; i < 3; ++i)
        {
            load_model_vertex(model_vertex(vertex_base, face->corner[i].point), i);
        }
        xport_gte_execute(0x280030);
        load_model_vertex(model_vertex(vertex_base, face->corner[3].point), 0);
        xport_gte_execute(0x158002D);
        --prim_count;
        depth = xport_gte_read_data(7);
        if (depth)
        {
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) >= 0)
            {
                check_packet_space(output, sizeof(POLY_GT4));
                POLY_GT4 *poly = (POLY_GT4 *)output;
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                xport_gte_execute(0x180001);
                for (i = 0; i < 3; ++i)
                {
                    load_model_vertex(model_vertex(vertex_base, face->corner[i].n), i);
                }
                poly->p[3].xy.xy = xport_gte_read_data(14);
                poly->p[3].uv_attr = face->uv[3];
                xport_gte_execute(0xF80416);
                poly->p[0].uv_attr = face->uv[0];
                poly->p[1].uv_attr = face->uv[1];
                poly->p[2].uv_attr = face->uv[2];
                poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
                poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
                poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
                load_model_vertex(model_vertex(vertex_base, face->corner[3].n), 0);
                xport_gte_execute(0xE80413);
                uint32 bucket = depth_bias + (depth >> 3);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 12);
                AddPrim(ordering_table + bucket, poly);
                poly->p[3].rgbc.rgbc = xport_gte_read_data(22);
                output += sizeof(*poly);
            }
        }
    }
    *next_src = recs;
    return output;
}

uint8 *draw_actor_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001C114, "1.EXE");

    uint8 *cursor = output;
    uint32 i;
    for (i = 0; i < prim_count; ++i)
    {
        const TEXTURED_TRIANGLE *face = (const TEXTURED_TRIANGLE *)recs;
        recs += 7;
        uint32 j, depth, scr[3];
        for (j = 0; j < 3; ++j)
        {
            const MODEL_VERTEX *vertex = model_vertex(vertex_base, face->point[j]);
            xport_gte_write_data(j * 2, vertex->words[0]);
            xport_gte_write_data(j * 2 + 1, vertex->words[1]);
        }
        xport_gte_execute(0x280030);
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        if (!depth)
            continue;
        xport_gte_execute(0x1400006);
        if (((sint32)xport_gte_read_data(24)) < 0)
            continue;
        for (j = 0; j < 3; ++j)
        {
            scr[j] = xport_gte_read_data(12 + j);
        }
        check_packet_space(cursor, sizeof(POLY_FT3));
        POLY_FT3 *poly = (POLY_FT3 *)cursor;
        poly->p[0].xy.xy = scr[0];
        poly->p[1].xy.xy = scr[1];
        poly->p[2].xy.xy = scr[2];
        poly->p[0].uv_attr = face->uv[0];
        poly->p[1].uv_attr = face->uv[1];
        poly->p[2].uv_attr = face->uv[2];
        poly->rgbc.rgbc = face->color;
        uint32 bucket = depth_bias + (depth >> 3);
        XASSERT(bucket < 2048);
        if (bucket >= 2048)
            abort();
        setlen(poly, 7);
        AddPrim(ordering_table + bucket, poly);
        cursor += sizeof(*poly);
    }
    *next_src = recs;
    return cursor;
}
