#include <stdlib.h>

#include "model_render.h"
#include "psx.h"

static const PRIMITIVE_HANDLER placement_handlers[] = {skip_map_prims, draw_map_flat_triangles, draw_split_lit_triangles, draw_map_flat_quads, draw_lit_textured_quads, draw_map_textured_triangles, draw_map_textured_quads, skip_map_prims, draw_gouraud_triangles, draw_map_gouraud_textured_triangles, draw_gouraud_quads, draw_map_gouraud_textured_quads, draw_depth_textured_triangles, draw_unlit_textured_quads, draw_lit_textured_triangles, draw_split_lit_quads, draw_split_flat_quads, draw_single_billboard, draw_billboard_grp, draw_rotated_gouraud_triangles, draw_rotated_gouraud_quads, skip_map_prims, skip_map_prims, skip_map_prims, draw_quad_strips};

static const PRIMITIVE_HANDLER object_handlers[] = {skip_actor_prims, draw_actor_flat_triangles, draw_split_lit_triangles, draw_actor_flat_quads, draw_lit_textured_quads, draw_actor_textured_triangles, draw_actor_textured_quads, draw_actor_textured_quads, draw_gouraud_triangles, draw_actor_gouraud_textured_triangles, draw_gouraud_quads, draw_actor_gouraud_textured_quads, draw_depth_textured_triangles, draw_unlit_textured_quads, draw_lit_textured_triangles, draw_split_lit_quads, draw_split_flat_quads, draw_single_billboard, draw_billboard_grp, draw_rotated_gouraud_triangles, draw_rotated_gouraud_quads, skip_actor_prims, skip_actor_prims, skip_actor_prims, draw_quad_strips};

static uint8 *draw_prim_stream(uint8 *cursor, const MODEL_RENDER *render, const PRIMITIVE_HANDLER *handlers, const uint32 *src, uint32 remaining)
{
    while (remaining)
    {
        uint32 header = *src;
        uint32 kind = header >> 24;
        uint32 count = header & 2047;
        if (kind >= 25 || !count || count > remaining)
            abort();
        cursor = handlers[kind](cursor, render, src, count, &src);
        remaining -= count;
    }
    return cursor;
}

uint8 *draw_model_grps(uint8 *cursor, const MODEL_RENDER *render, const MODEL_ENTRY *model, uint32 terrain)
{
    return draw_prim_stream(cursor, render, terrain ? placement_handlers : object_handlers, model_packets(model), model->count);
}

static uint8 *draw_object_stream(uint8 *packet, const MODEL_RENDER *render, const uint32 *stream, uint32 count)
{
    FUNCTION_MARKER(0x8001BED0, "1.EXE");
    return draw_prim_stream(packet, render, object_handlers, stream, count);
}

void read_proj_triangle(uint32 *points)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        points[i] = xport_gte_read_data(12 + i);
    }
}

uint32 proj_visible(const uint32 *points, uint32 count)
{
    uint32 left = 0, right = 0, top = 0, bottom = 0;
    for (uint32 idx = 0; idx < count; ++idx)
    {
        sint32 x = (sint16)points[idx], y = (sint16)(points[idx] >> 16);
        left |= x < 320;
        right |= x > 0;
        top |= y < 240;
        bottom |= y > 0;
    }
    return left && right && top && bottom;
}

_Static_assert(sizeof(MODEL_VERTEX) == 8, "model vertex size");

const MODEL_VERTEX *model_vertex(MODEL_VERTICES vertices, uint32 idx)
{
    if (idx >= vertices.count)
        abort();
    return &vertices.items[idx];
}

void load_model_vertex(const MODEL_VERTEX *vertex, uint32 slot)
{
    xport_gte_write_data(slot * 2, vertex->words[0]);
    xport_gte_write_data(slot * 2 + 1, vertex->words[1]);
}

void load_model_triangle(const MODEL_VERTEX *v0, const MODEL_VERTEX *v1, const MODEL_VERTEX *v2)
{
    load_model_vertex(v0, 0);
    load_model_vertex(v1, 1);
    load_model_vertex(v2, 2);
}

void build_quad_grid(MODEL_VERTEX *dst, const MODEL_VERTEX *const *vertices)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 a = vertices[0]->axis[axis], b = vertices[1]->axis[axis], c = vertices[2]->axis[axis], d = vertices[3]->axis[axis];
        sint32 vals[9] = {a, (a + b) >> 1, b, (a + c) >> 1, (c + b) >> 1, (b + d) >> 1, c, (c + d) >> 1, d};
        for (uint32 idx = 0; idx < 9; ++idx)
        {
            dst[idx].axis[axis] = (sint16)vals[idx];
        }
    }
}

void build_triangle_grid(MODEL_VERTEX *dst, const MODEL_VERTEX *const *vertices)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 a = vertices[0]->axis[axis], b = vertices[1]->axis[axis], c = vertices[2]->axis[axis];
        dst[0].axis[axis] = (sint16)a;
        dst[1].axis[axis] = (sint16)b;
        dst[2].axis[axis] = (sint16)c;
        dst[3].axis[axis] = (sint16)((a + b) >> 1);
        dst[4].axis[axis] = (sint16)((b + c) >> 1);
        dst[5].axis[axis] = (sint16)((a + c) >> 1);
    }
}

static void interpolate_attribute(MODEL_ATTRIBUTE *vals, uint32 dest, uint32 edge_start, uint32 edge_end, uint32 channels)
{
    for (uint32 i = 0; i < channels; ++i)
    {
        vals[dest].channel[i] = (uint8)((vals[edge_start].channel[i] + vals[edge_end].channel[i]) >> 1);
    }
}

void fill_quad_attrib(MODEL_ATTRIBUTE *vals, uint32 channels)
{
    interpolate_attribute(vals, 1, 0, 2, channels);
    interpolate_attribute(vals, 3, 0, 6, channels);
    interpolate_attribute(vals, 4, 2, 6, channels);
    interpolate_attribute(vals, 5, 2, 8, channels);
    interpolate_attribute(vals, 7, 6, 8, channels);
}

void fill_triangle_attrib(MODEL_ATTRIBUTE *vals, uint32 channels)
{
    interpolate_attribute(vals, 3, 0, 1, channels);
    interpolate_attribute(vals, 4, 1, 2, channels);
    interpolate_attribute(vals, 5, 0, 2, channels);
}

void build_quad_uv(MODEL_ATTRIBUTE *uv, const uint32 *coords)
{
    uv[0].word = (uint16)coords[0];
    uv[2].word = (uint16)coords[1];
    uv[6].word = coords[2];
    uv[8].word = coords[3];
    fill_quad_attrib(uv, 2);
}

static void split_edge(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 dest, uint32 edge_start, uint32 edge_end)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        grid[dest].axis[axis] = (sint16)((grid[edge_start].axis[axis] + grid[edge_end].axis[axis]) >> 1);
    }
    if (uv)
    {
        interpolate_attribute(uv, dest, edge_start, edge_end, 2);
    }
    if (colors)
    {
        interpolate_attribute(colors, dest, edge_start, edge_end, 3);
    }
}

void split_quad_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 base)
{
    split_edge(grid, uv, colors, 9, base, base + 1);
    split_edge(grid, uv, colors, 10, base, base + 3);
    split_edge(grid, uv, colors, 11, base + 1, base + 3);
    split_edge(grid, uv, colors, 13, base + 4, base + 3);
    split_edge(grid, uv, colors, 12, base + 1, base + 4);
}

void split_triangle_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, const uint32 *idxs)
{
    split_edge(grid, uv, colors, 9, idxs[0], idxs[1]);
    split_edge(grid, uv, colors, 10, idxs[1], idxs[2]);
    split_edge(grid, uv, colors, 11, idxs[0], idxs[2]);
}
