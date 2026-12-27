#include <stdlib.h>

#include "psx.h"
#include "game_display.h"
#include "model_render.h"
#include "scene_actors.h"

static uint8 *emit_gouraud_subquad(uint8 *cursor, MODEL_VERTEX *vertices, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 i0, uint32 i1, uint32 i2, uint32 i3, uint32 clut, uint32 page, uint32 *ordering_table, uint32 depth_bias, uint32 require_depth, uint32 project)
{
    uint32 idxs[4] = {i0, i1, i2, i3}, i, depth;
    if (project)
    {
        load_model_triangle(vertices + i0, vertices + i1, vertices + i2);
        xport_gte_execute(0x280030);
        load_model_vertex(vertices + i3, 0);
        xport_gte_execute(0x1400006);
    }
    if (require_depth && (sint32)xport_gte_read_data(24) < 0)
        return cursor;
    check_packet_space(cursor, sizeof(POLY_GT4));
    POLY_GT4 *poly = (POLY_GT4 *)cursor;
    for (i = 0; i < 3; ++i)
    {
        poly->p[i].xy.xy = xport_gte_read_data(12 + i);
    }
    xport_gte_execute(0x180001);
    if (require_depth)
    {
        poly->p[3].uv_attr = uv[i3].word;
        xport_gte_execute(0x168002E);
        depth = xport_gte_read_data(7);
        if (!depth)
            return cursor;
        poly->p[0].uv_attr = clut | uv[i0].word;
        poly->p[1].uv_attr = page | uv[i1].word;
        poly->p[2].uv_attr = uv[i2].word;
        poly->p[3].xy.xy = xport_gte_read_data(14);
        poly->p[0].rgbc.rgbc = colors[i0].word & 0xFFFFFF | 0x3C000000;
        for (i = 1; i < 4; ++i)
        {
            poly->p[i].rgbc.rgbc = colors[idxs[i]].word;
        }
    }
    else
    {
        poly->p[0].uv_attr = clut | uv[i0].word;
        poly->p[1].uv_attr = page | uv[i1].word;
        poly->p[2].uv_attr = uv[i2].word;
        poly->p[3].uv_attr = uv[i3].word;
        xport_gte_execute(0x168002E);
        poly->p[0].rgbc.rgbc = colors[i0].word & 0xFFFFFF | 0x3C000000;
        depth = xport_gte_read_data(7);
        poly->p[3].xy.xy = xport_gte_read_data(14);
        for (i = 1; i < 4; ++i)
        {
            poly->p[i].rgbc.rgbc = colors[idxs[i]].word;
        }
    }
    uint32 bucket = depth_bias + (depth >> 3);
    XASSERT(bucket < 2048);
    if (bucket >= 2048)
        abort();
    setlen(poly, 12);
    AddPrim(ordering_table + bucket, poly);
    return cursor + sizeof(*poly);
}

static uint8 *emit_two_sided_subquad(uint8 *packet, MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, uint32 *ot, uint32 clut, uint32 page, uint32 bias, uint32 a, uint32 b, uint32 c, uint32 d, uint32 require_depth)
{
    uint32 depth;
    load_model_vertex(grid + a, 0);
    load_model_vertex(grid + b, 1);
    load_model_vertex(grid + c, 2);
    xport_gte_execute(0x280030);
    load_model_vertex(grid + d, 0);
    check_packet_space(packet, sizeof(POLY_FT4));
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    poly->p[3].uv_attr = uv[d].word;
    xport_gte_execute(0x168002E);
    depth = xport_gte_read_data(7);
    if (require_depth && depth == 0)
        return packet;
    poly->p[3].xy.xy = xport_gte_read_data(14);
    poly->p[0].uv_attr = clut | uv[a].word;
    poly->p[1].uv_attr = page | uv[b].word;
    poly->p[2].uv_attr = uv[c].word;
    uint32 bucket = bias + (depth >> 3);
    XASSERT(bucket < 2048);
    if (bucket >= 2048)
        abort();
    setlen(poly, 9);
    AddPrim(ot + bucket, poly);
    poly->rgbc.rgbc = xport_gte_read_data(22);
    return packet + sizeof(*poly);
}

static void emit_gouraud_subtriangle(uint8 *packet, uint32 *ot, MODEL_ATTRIBUTE *uv, uint32 clut, uint32 page, uint32 bias, MODEL_ATTRIBUTE *colors, const uint32 idxs[3], uint32 depth)
{
    uint32 i;
    check_packet_space(packet, sizeof(POLY_GT3));
    POLY_GT3 *poly = (POLY_GT3 *)packet;
    for (i = 0; i < 3; ++i)
    {
        poly->p[i].xy.xy = xport_gte_read_data(12 + i);
        poly->p[i].uv_attr = uv[idxs[i]].word | (i == 0 ? clut : i == 1 ? page : 0);
        poly->p[i].rgbc.rgbc = i == 0 ? colors[idxs[i]].word & 0xFFFFFF | 0x34000000 : colors[idxs[i]].word;
    }
    uint32 bucket = bias + (depth >> 3);
    XASSERT(bucket < 2048);
    if (bucket >= 2048)
        abort();
    setlen(poly, 9);
    AddPrim(ot + bucket, poly);
}

uint8 *subdiv_gouraud_quad(uint8 *cursor, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *vertices, uint32 clut, uint32 tex_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001E2C0, "1.EXE");

    uint32 base;
    for (base = 0; base < 5; base += (base == 1 ? 2 : 1))
    {
        sint32 flag;
        uint32 area;
        load_model_triangle(vertices + base, vertices + (base + 1), vertices + (base + 3));
        xport_gte_execute(0x280030);
        load_model_vertex(vertices + (base + 4), 0);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (flag < 0 || area >= 1024)
        {
            read_proj_triangle(corners);
            xport_gte_execute(0x180001);
            corners[3] = xport_gte_read_data(14);
            if (!proj_visible(corners, 4))
                continue;
            split_quad_edges(vertices, uv, colors, base);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, base, 9, 10, 11, clut, tex_page, ordering_table, depth_bias, 1, 1);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, 9, base + 1, 11, 12, clut, tex_page, ordering_table, depth_bias, 1, 1);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, 10, 11, base + 3, 13, clut, tex_page, ordering_table, depth_bias, 1, 1);
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, 11, 12, 13, base + 4, clut, tex_page, ordering_table, depth_bias, 1, 1);
        }
        else
        {
            cursor = emit_gouraud_subquad(cursor, vertices, uv, colors, base, base + 1, base + 3, base + 4, clut, tex_page, ordering_table, depth_bias, 0, 0);
        }
    }
    return cursor;
}

uint8 *subdiv_flat_quad(uint8 *packet, uint32 *table, MODEL_VERTEX *vertices, uint32 bias)
{
    FUNCTION_MARKER(0x8001D870, "1.EXE");

    uint32 corners[4], start = 0, j;
    do
    {
        sint32 flag;
        uint32 depth;
        uint32 nclip;
        load_model_triangle(vertices + start, vertices + start + 1, vertices + start + 3);
        xport_gte_execute(0x280030);
        load_model_vertex(vertices + start + 4, 0);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        nclip = xport_gte_read_data(24);
        if (flag >= 0 && nclip < 1024)
        {
            check_packet_space(packet, sizeof(POLY_F4));
            POLY_F4 *poly = (POLY_F4 *)packet;
            for (j = 0; j < 3; ++j)
            {
                poly->p[j].xy = xport_gte_read_data(12 + j);
            }
            xport_gte_execute(0x180001);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            xport_gte_execute(0x168002E);
            poly->p[3].xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 5);
            AddPrim(table + bucket, poly);
            packet += sizeof(*poly);
            goto next;
        }
        read_proj_triangle(corners);
        load_model_vertex(vertices + start + 4, 0);
        xport_gte_execute(0x180001);
        corners[3] = xport_gte_read_data(14);
        if (!proj_visible(corners, 4))
            goto next;
        split_quad_edges(vertices, 0, 0, start);
        {
            uint32 idxs[4][4] =
                {
                    {start, 9,         10,        11       },
                    {9,     start + 1, 11,        12       },
                    {10,    11,        start + 3, 13       },
                    {11,    12,        13,        start + 4},
            },
                   part;
            for (part = 0; part < 4; ++part)
            {
                load_model_triangle(vertices + idxs[part][0], vertices + idxs[part][1], vertices + idxs[part][2]);
                xport_gte_execute(0x280030);
                load_model_vertex(vertices + idxs[part][3], 0);
                xport_gte_execute(0x1400006);
                if ((sint32)xport_gte_read_data(24) >= 0)
                {
                    check_packet_space(packet, sizeof(POLY_F4));
                    POLY_F4 *poly = (POLY_F4 *)packet;
                    for (j = 0; j < 3; ++j)
                    {
                        poly->p[j].xy = xport_gte_read_data(12 + j);
                    }
                    xport_gte_execute(0x180001);
                    xport_gte_execute(0x168002E);
                    depth = xport_gte_read_data(7);
                    if (depth)
                    {
                        poly->p[3].xy = xport_gte_read_data(14);
                        uint32 bucket = bias + (depth >> 3);
                        XASSERT(bucket < 2048);
                        if (bucket >= 2048)
                            abort();
                        setlen(poly, 5);
                        AddPrim(table + bucket, poly);
                        poly->rgbc.rgbc = xport_gte_read_data(22);
                        packet += sizeof(*poly);
                    }
                }
            }
        }
    next:
        ++start;
        if (start == 2)
            start = 3;
    } while (start < 5);
    return packet;
}

uint8 *subdiv_two_sided_flat_quad(uint8 *packet, uint32 *table, MODEL_VERTEX *vertices, uint32 bias)
{
    FUNCTION_MARKER(0x8001DDA4, "1.EXE");

    uint32 corners[4], start = 0, j;
    do
    {
        sint32 flag;
        uint32 depth;
        uint32 nclip;
        load_model_triangle(vertices + start, vertices + start + 1, vertices + start + 3);
        xport_gte_execute(0x280030);
        load_model_vertex(vertices + start + 4, 0);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        nclip = xport_gte_read_data(24);
        if (flag >= 0 && nclip + 1023 < 2047)
        {
            check_packet_space(packet, sizeof(POLY_F4));
            POLY_F4 *poly = (POLY_F4 *)packet;
            for (j = 0; j < 3; ++j)
            {
                poly->p[j].xy = xport_gte_read_data(12 + j);
            }
            xport_gte_execute(0x180001);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            xport_gte_execute(0x168002E);
            poly->p[3].xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 5);
            AddPrim(table + bucket, poly);
            packet += sizeof(*poly);
            goto next;
        }
        read_proj_triangle(corners);
        load_model_vertex(vertices + start + 4, 0);
        xport_gte_execute(0x180001);
        corners[3] = xport_gte_read_data(14);
        if (!proj_visible(corners, 4))
            goto next;
        split_quad_edges(vertices, 0, 0, start);
        {
            uint32 idxs[4][4] =
                {
                    {start, 9,         10,        11       },
                    {9,     start + 1, 11,        12       },
                    {10,    11,        start + 3, 13       },
                    {11,    12,        13,        start + 4},
            },
                   part;
            for (part = 0; part < 4; ++part)
            {
                load_model_triangle(vertices + idxs[part][0], vertices + idxs[part][1], vertices + idxs[part][2]);
                xport_gte_execute(0x280030);
                load_model_vertex(vertices + idxs[part][3], 0);
                {
                    check_packet_space(packet, sizeof(POLY_F4));
                    POLY_F4 *poly = (POLY_F4 *)packet;
                    for (j = 0; j < 3; ++j)
                    {
                        poly->p[j].xy = xport_gte_read_data(12 + j);
                    }
                    xport_gte_execute(0x180001);
                    xport_gte_execute(0x168002E);
                    depth = xport_gte_read_data(7);
                    if (depth)
                    {
                        poly->p[3].xy = xport_gte_read_data(14);
                        uint32 bucket = bias + (depth >> 3);
                        XASSERT(bucket < 2048);
                        if (bucket >= 2048)
                            abort();
                        setlen(poly, 5);
                        AddPrim(table + bucket, poly);
                        poly->rgbc.rgbc = xport_gte_read_data(22);
                        packet += sizeof(*poly);
                    }
                }
            }
        }
    next:
        ++start;
        if (start == 2)
            start = 3;
    } while (start < 5);
    return packet;
}

uint8 *subdiv_two_sided_quad(uint8 *packet, uint32 *ot, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 page, uint32 bias)
{
    FUNCTION_MARKER(0x8001D204, "1.EXE");

    uint32 bases[4] = {0, 1, 3, 4}, q, i, b, flag;
    sint32 area;
    uint32 points[4], allright, allleft, allbottom, alltop;
    for (q = 0; q < 4; ++q)
    {
        b = bases[q];
        load_model_vertex(grid + b, 0);
        load_model_vertex(grid + b + 1, 1);
        load_model_vertex(grid + b + 3, 2);
        xport_gte_execute(0x280030);
        load_model_vertex(grid + b + 4, 0);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if ((sint32)flag >= 0 && (sint32)(area < 0 ? 0 - (uint32)area : (uint32)area) < 1024)
        {
            uint32 depth;
            check_packet_space(packet, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)packet;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_execute(0x180001);
            poly->p[0].uv_attr = clut | uv[b].word;
            poly->p[1].uv_attr = page | uv[(b + 1)].word;
            poly->p[2].uv_attr = uv[(b + 3)].word;
            poly->p[3].uv_attr = uv[(b + 4)].word;
            xport_gte_execute(0x168002E);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ot + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            packet += sizeof(*poly);
            continue;
        }
        for (i = 0; i < 3; ++i)
        {
            points[i] = xport_gte_read_data(12 + i);
        }
        load_model_vertex(grid + b + 4, 0);
        xport_gte_execute(0x180001);
        points[3] = xport_gte_read_data(14);
        allright = allleft = allbottom = alltop = 1;
        for (i = 0; i < 4; ++i)
        {
            sint32 x = (sint16)points[i], y = (sint16)(points[i] >> 16);
            allright &= x >= 320;
            allleft &= x <= 0;
            allbottom &= y >= 240;
            alltop &= y <= 0;
        }
        if (allright || allleft || allbottom || alltop)
            continue;
        split_quad_edges(grid, uv, 0, b);
        packet = emit_two_sided_subquad(packet, grid, uv, ot, clut, page, bias, b, 9, 10, 11, 1);
        packet = emit_two_sided_subquad(packet, grid, uv, ot, clut, page, bias, 9, b + 1, 11, 12, 1);
        packet = emit_two_sided_subquad(packet, grid, uv, ot, clut, page, bias, 10, 11, b + 3, 13, 1);
        packet = emit_two_sided_subquad(packet, grid, uv, ot, clut, page, bias, 11, 12, 13, b + 4, 1);
    }
    return packet;
}

uint8 *subdiv_textured_triangle(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001EABC, "1.EXE");

    uint32 v0 = 0, v1 = 3, v2 = 5, remaining = 4, depth;
    do
    {
        sint32 area;
        load_model_vertex(grid + v0, 0);
        load_model_vertex(grid + v1, 1);
        load_model_vertex(grid + v2, 2);
        xport_gte_execute(0x280030);
        check_packet_space(packet, sizeof(POLY_FT3));
        POLY_FT3 *poly = (POLY_FT3 *)packet;
        poly->p[0].uv_attr = clut | uv[v0].word;
        area = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        if (area >= 0 && xport_gte_read_data(24) < 1024)
        {
            xport_gte_execute(0x158002D);
            poly->p[1].uv_attr = tex_page | uv[v1].word;
            poly->p[2].uv_attr = uv[v2].word;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 7);
            AddPrim(ordering_table + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            packet += sizeof(*poly);
        }
        else
        {
            read_proj_triangle(corners);
            if (proj_visible(corners, 3))
            {
                const uint32 idxs[3] = {v0, v1, v2};
                uint32 inner = 4, i0 = v0, i1 = 9, i2 = 11;
                split_triangle_edges(grid, uv, 0, idxs);
                do
                {
                    load_model_vertex(grid + i0, 0);
                    load_model_vertex(grid + i1, 1);
                    load_model_vertex(grid + i2, 2);
                    xport_gte_execute(0x280030);
                    check_packet_space(packet, sizeof(POLY_FT3));
                    POLY_FT3 *poly = (POLY_FT3 *)packet;
                    poly->p[0].uv_attr = clut | uv[i0].word;
                    xport_gte_execute(0x158002D);
                    depth = xport_gte_read_data(7);
                    if (depth)
                    {
                        xport_gte_execute(0x1400006);
                        if ((sint32)xport_gte_read_data(24) >= 0)
                        {
                            poly->p[0].xy.xy = xport_gte_read_data(12);
                            poly->p[1].xy.xy = xport_gte_read_data(13);
                            poly->p[2].xy.xy = xport_gte_read_data(14);
                            uint32 bucket = depth_bias + (depth >> 3);
                            XASSERT(bucket < 2048);
                            if (bucket >= 2048)
                                abort();
                            setlen(poly, 7);
                            AddPrim(ordering_table + bucket, poly);
                            poly->p[1].uv_attr = tex_page | uv[i1].word;
                            poly->p[2].uv_attr = uv[i2].word;
                            poly->rgbc.rgbc = xport_gte_read_data(22);
                            packet += sizeof(*poly);
                        }
                    }
                    --inner;
                    if (inner == 2)
                    {
                        i1 = v1;
                        i2 = 10;
                    }
                    else
                    {
                        i0 = 11;
                        if (inner == 3)
                        {
                            i0 = 9;
                            i1 = 10;
                        }
                        else
                        {
                            i1 = 10;
                            i2 = v2;
                        }
                    }
                } while (inner);
            }
        }
        --remaining;
        if (remaining == 2)
        {
            v1 = 1;
            v2 = 4;
        }
        else
        {
            v0 = 5;
            if (remaining == 3)
            {
                v0 = 3;
                v1 = 4;
            }
            else
            {
                v1 = 4;
                v2 = 2;
            }
        }
    } while (remaining);
    return packet;
}

uint8 *subdiv_textured_quad(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001C52C, "1.EXE");

    uint32 idx = 0;
    do
    {
        uint32 depth, idxs[4] = {idx, idx + 1, idx + 3, idx + 4};
        sint32 area;
        load_model_vertex(grid + idxs[0], 0);
        load_model_vertex(grid + idxs[1], 1);
        load_model_vertex(grid + idxs[2], 2);
        xport_gte_execute(0x280030);
        load_model_vertex(grid + idxs[3], 0);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (area < 0)
            area = 0u - area;
        if (area < 1024)
        {
            check_packet_space(packet, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)packet;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_execute(0x180001);
            poly->p[0].uv_attr = clut | uv[idxs[0]].word;
            poly->p[1].uv_attr = tex_page | uv[idxs[1]].word;
            poly->p[2].uv_attr = uv[idxs[2]].word;
            poly->p[3].uv_attr = uv[idxs[3]].word;
            xport_gte_execute(0x168002E);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ordering_table + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            packet += sizeof(*poly);
        }
        else
        {
            read_proj_triangle(corners);
            load_model_vertex(grid + idxs[3], 0);
            xport_gte_execute(0x180001);
            corners[3] = xport_gte_read_data(14);
            if (proj_visible(corners, 4))
            {
                uint32 inner = 4, i0 = idx, i1 = 9, i2 = 10, i3 = 11;
                split_quad_edges(grid, uv, 0, idx);
                do
                {
                    load_model_vertex(grid + i0, 0);
                    load_model_vertex(grid + i1, 1);
                    load_model_vertex(grid + i2, 2);
                    xport_gte_execute(0x280030);
                    load_model_vertex(grid + i3, 0);
                    check_packet_space(packet, sizeof(POLY_FT4));
                    POLY_FT4 *poly = (POLY_FT4 *)packet;
                    poly->p[0].xy.xy = xport_gte_read_data(12);
                    poly->p[1].xy.xy = xport_gte_read_data(13);
                    poly->p[2].xy.xy = xport_gte_read_data(14);
                    xport_gte_execute(0x180001);
                    poly->p[3].uv_attr = uv[i3].word;
                    xport_gte_execute(0x168002E);
                    depth = xport_gte_read_data(7);
                    if (depth)
                    {
                        poly->p[3].xy.xy = xport_gte_read_data(14);
                        poly->p[0].uv_attr = clut | uv[i0].word;
                        poly->p[1].uv_attr = tex_page | uv[i1].word;
                        poly->p[2].uv_attr = uv[i2].word;
                        uint32 bucket = depth_bias + (depth >> 3);
                        XASSERT(bucket < 2048);
                        if (bucket >= 2048)
                            abort();
                        setlen(poly, 9);
                        AddPrim(ordering_table + bucket, poly);
                        poly->rgbc.rgbc = xport_gte_read_data(22);
                        packet += sizeof(*poly);
                    }
                    --inner;
                    if (inner == 2)
                    {
                        i0 = 10;
                        i1 = 11;
                        i2 = idx + 3;
                        i3 = 13;
                    }
                    else
                    {
                        i0 = 11;
                        if (inner == 3)
                        {
                            i0 = 9;
                            i1 = idx + 1;
                            i2 = 11;
                            i3 = 12;
                        }
                        else
                        {
                            i1 = 12;
                            i2 = 13;
                            i3 = idx + 4;
                        }
                    }
                } while (inner);
            }
        }
        if (idx++ == 1u)
            idx = 3;
    } while (idx < 5);
    return packet;
}

uint8 *subdiv_clipped_quad(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias)
{
    uint32 corners[4];
    FUNCTION_MARKER(0x8001CB7C, "1.EXE");

    uint32 idx = 0;
    do
    {
        uint32 depth, idxs[4] = {idx, idx + 1, idx + 3, idx + 4};
        sint32 flag;
        uint32 area;
        load_model_vertex(grid + idxs[0], 0);
        load_model_vertex(grid + idxs[1], 1);
        load_model_vertex(grid + idxs[2], 2);
        xport_gte_execute(0x280030);
        load_model_vertex(grid + idxs[3], 0);
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (flag >= 0 && area < 1024)
        {
            check_packet_space(packet, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)packet;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_execute(0x180001);
            poly->p[0].uv_attr = clut | uv[idxs[0]].word;
            poly->p[1].uv_attr = tex_page | uv[idxs[1]].word;
            poly->p[2].uv_attr = uv[idxs[2]].word;
            xport_gte_execute(0x168002E);
            poly->p[3].uv_attr = uv[idxs[3]].word;
            poly->p[3].xy.xy = xport_gte_read_data(14);
            depth = xport_gte_read_data(7);
            uint32 bucket = depth_bias + (depth >> 3);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ordering_table + bucket, poly);
            poly->rgbc.rgbc = xport_gte_read_data(22);
            packet += sizeof(*poly);
        }
        else
        {
            read_proj_triangle(corners);
            load_model_vertex(grid + idxs[3], 0);
            xport_gte_execute(0x180001);
            corners[3] = xport_gte_read_data(14);
            if (proj_visible(corners, 4))
            {
                uint32 inner = 4, i0 = idx, i1 = 9, i2 = 10, i3 = 11;
                split_quad_edges(grid, uv, 0, idx);
                do
                {
                    load_model_vertex(grid + i0, 0);
                    load_model_vertex(grid + i1, 1);
                    load_model_vertex(grid + i2, 2);
                    xport_gte_execute(0x280030);
                    load_model_vertex(grid + i3, 0);
                    xport_gte_execute(0x1400006);
                    if ((sint32)xport_gte_read_data(24) >= 0)
                    {
                        check_packet_space(packet, sizeof(POLY_FT4));
                        POLY_FT4 *poly = (POLY_FT4 *)packet;
                        poly->p[0].xy.xy = xport_gte_read_data(12);
                        poly->p[1].xy.xy = xport_gte_read_data(13);
                        poly->p[2].xy.xy = xport_gte_read_data(14);
                        xport_gte_execute(0x180001);
                        poly->p[3].uv_attr = uv[i3].word;
                        xport_gte_execute(0x168002E);
                        depth = xport_gte_read_data(7);
                        if (depth)
                        {
                            poly->p[0].uv_attr = clut | uv[i0].word;
                            poly->p[1].uv_attr = tex_page | uv[i1].word;
                            poly->p[2].uv_attr = uv[i2].word;
                            poly->p[3].xy.xy = xport_gte_read_data(14);
                            uint32 bucket = depth_bias + (depth >> 3);
                            XASSERT(bucket < 2048);
                            if (bucket >= 2048)
                                abort();
                            setlen(poly, 9);
                            AddPrim(ordering_table + bucket, poly);
                            poly->rgbc.rgbc = xport_gte_read_data(22);
                            packet += sizeof(*poly);
                        }
                    }
                    --inner;
                    if (inner == 2)
                    {
                        i0 = 10;
                        i1 = 11;
                        i2 = idx + 3;
                        i3 = 13;
                    }
                    else
                    {
                        i0 = 11;
                        if (inner == 3)
                        {
                            i0 = 9;
                            i1 = idx + 1;
                            i2 = 11;
                            i3 = 12;
                        }
                        else
                        {
                            i1 = 12;
                            i2 = 13;
                            i3 = idx + 4;
                        }
                    }
                } while (inner);
            }
        }
        if (idx++ == 1u)
            idx = 3;
    } while (idx < 5);
    return packet;
}

uint8 *subdiv_gouraud_triangle(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors)
{
    FUNCTION_MARKER(0x8001F008, "1.EXE");

    static const uint32 triangles[4][3] = {
        {0, 3, 5},
        {3, 4, 5},
        {3, 1, 4},
        {5, 4, 2},
    };
    uint32 outer;
    for (outer = 0; outer < 4; ++outer)
    {
        const uint32 *idxs = triangles[outer];
        uint32 i;
        uint32 depth;
        sint32 flag;
        uint32 area;
        int left = 0, right = 0, top = 0, bottom = 0;
        load_model_triangle(grid + idxs[0], grid + idxs[1], grid + idxs[2]);
        xport_gte_execute(0x280030);
        check_packet_space(packet, sizeof(POLY_GT3));
        POLY_GT3 *poly = (POLY_GT3 *)packet;
        poly->p[0].uv_attr = clut | uv[idxs[0]].word;
        flag = xport_gte_read_control(31);
        xport_gte_execute(0x1400006);
        area = xport_gte_read_data(24);
        if (flag >= 0 && area < 1024)
        {
            xport_gte_execute(0x158002D);
            emit_gouraud_subtriangle(packet, ordering_table, uv, clut, tex_page, depth_bias, colors, idxs, xport_gte_read_data(7));
            packet += sizeof(*poly);
            continue;
        }
        for (i = 0; i < 3; ++i)
        {
            uint32 scr = xport_gte_read_data(12 + i);
            sint32 x = (sint16)scr, y = (sint16)(scr >> 16);
            left |= x < 320;
            right |= x > 0;
            top |= y < 240;
            bottom |= y > 0;
        }
        if (!(left && right && top && bottom))
            continue;
        split_triangle_edges(grid, uv, colors, idxs);
        for (i = 0; i < 4; ++i)
        {
            uint32 inner[3];
            if (i == 0)
            {
                inner[0] = idxs[0];
                inner[1] = 9;
                inner[2] = 11;
            }
            else if (i == 1)
            {
                inner[0] = 9;
                inner[1] = 10;
                inner[2] = 11;
            }
            else if (i == 2)
            {
                inner[0] = 9;
                inner[1] = idxs[1];
                inner[2] = 10;
            }
            else
            {
                inner[0] = 11;
                inner[1] = 10;
                inner[2] = idxs[2];
            }
            load_model_triangle(grid + inner[0], grid + inner[1], grid + inner[2]);
            xport_gte_execute(0x280030);
            check_packet_space(packet, sizeof(POLY_GT3));
            POLY_GT3 *poly = (POLY_GT3 *)packet;
            poly->p[0].uv_attr = clut | uv[inner[0]].word;
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) < 0)
                continue;
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            if (!depth)
                continue;
            emit_gouraud_subtriangle(packet, ordering_table, uv, clut, tex_page, depth_bias, colors, inner, depth);
            packet += sizeof(*poly);
        }
    }
    return packet;
}
