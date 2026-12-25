#include "model_render.h"
#include "psx.h"
#include <stdlib.h>

static const PRIMITIVE_HANDLER placement_handlers[] = {
    skip_map_primitives,
    draw_map_flat_triangles,
    draw_split_lit_triangles,
    draw_map_flat_quads,
    draw_lit_textured_quads,
    draw_map_textured_triangles,
    draw_map_textured_quads,
    skip_map_primitives,
    draw_gouraud_triangles,
    draw_map_gouraud_textured_triangles,
    draw_gouraud_quads,
    draw_map_gouraud_textured_quads,
    draw_depth_textured_triangles,
    draw_unlit_textured_quads,
    draw_lit_textured_triangles,
    draw_split_lit_quads,
    draw_split_flat_quads,
    draw_single_billboard,
    draw_billboard_group,
    draw_rotated_gouraud_triangles,
    draw_rotated_gouraud_quads,
    skip_map_primitives,
    skip_map_primitives,
    skip_map_primitives,
    draw_quad_strips
};

static const PRIMITIVE_HANDLER object_handlers[] = {
    skip_actor_primitives,
    draw_actor_flat_triangles,
    draw_split_lit_triangles,
    draw_actor_flat_quads,
    draw_lit_textured_quads,
    draw_actor_textured_triangles,
    draw_actor_textured_quads,
    draw_actor_textured_quads,
    draw_gouraud_triangles,
    draw_actor_gouraud_textured_triangles,
    draw_gouraud_quads,
    draw_actor_gouraud_textured_quads,
    draw_depth_textured_triangles,
    draw_unlit_textured_quads,
    draw_lit_textured_triangles,
    draw_split_lit_quads,
    draw_split_flat_quads,
    draw_single_billboard,
    draw_billboard_group,
    draw_rotated_gouraud_triangles,
    draw_rotated_gouraud_quads,
    skip_actor_primitives,
    skip_actor_primitives,
    skip_actor_primitives,
    draw_quad_strips
};

static uint32 draw_primitive_stream(uint32 cursor, const MODEL_RENDER *render, const PRIMITIVE_HANDLER *handlers, const uint32 *source, uint32 remaining)
{
    while (remaining)
    {
        uint32 header = *source;
        uint32 kind = header >> 24;
        uint32 count = header & 2047u;
        if (kind >= 25 || !count || count > remaining)
            abort();
        cursor = handlers[kind](cursor, render, source, count, &source);
        remaining -= count;
    }
    return cursor;
}

uint32 draw_model_groups(uint32 cursor, const MODEL_RENDER *render, const MODEL_ENTRY *model, uint32 terrain)
{
    return draw_primitive_stream(cursor, render, terrain ? placement_handlers : object_handlers, model_packets(model), model->count);
}

uint32 draw_object_stream(uint32 packet, const MODEL_RENDER *render, const uint32 *stream, uint32 count)
{
    FUNCTION_MARKER(0x8001BED0u, "1.EXE");
    return draw_primitive_stream(packet, render, object_handlers, stream, count);
}

void read_projected_triangle(uint32 *points)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        points[i] = xport_gte_read_data(12u + i);
    }
}

uint32 projected_visible(const uint32 *points, uint32 count)
{
    uint32 left = 0u, right = 0u, top = 0u, bottom = 0u;
    for (uint32 index = 0u; index < count; ++index)
    {
        sint32 x = (sint16)points[index], y = (sint16)(points[index] >> 16);
        left |= x < 320;
        right |= x > 0;
        top |= y < 240;
        bottom |= y > 0;
    }
    return left && right && top && bottom;
}

_Static_assert(sizeof(MODEL_VERTEX) == 8, "model vertex size");

const MODEL_VERTEX *model_vertex(MODEL_VERTICES vertices, uint32 index)
{
    if (index >= vertices.count)
        abort();
    return &vertices.items[index];
}

void load_model_vertex(const MODEL_VERTEX *vertex, uint32 slot)
{
    xport_gte_write_data(slot * 2u, vertex->words[0]);
    xport_gte_write_data(slot * 2u + 1u, vertex->words[1]);
}

void load_model_triangle(const MODEL_VERTEX *first, const MODEL_VERTEX *second, const MODEL_VERTEX *third)
{
    load_model_vertex(first, 0);
    load_model_vertex(second, 1);
    load_model_vertex(third, 2);
}

void build_quad_grid(MODEL_VERTEX *destination, const MODEL_VERTEX *const *vertices)
{
    for (uint32 axis = 0u; axis < 3u; ++axis)
    {
        sint32 a = vertices[0]->axis[axis], b = vertices[1]->axis[axis], c = vertices[2]->axis[axis], d = vertices[3]->axis[axis];
        sint32 values[9] = {a, (a + b) >> 1, b, (a + c) >> 1, (c + b) >> 1, (b + d) >> 1, c, (c + d) >> 1, d};
        for (uint32 index = 0u; index < 9u; ++index)
        {
            destination[index].axis[axis] = (sint16)values[index];
        }
    }
}

void build_triangle_grid(MODEL_VERTEX *destination, const MODEL_VERTEX *const *vertices)
{
    for (uint32 axis = 0u; axis < 3u; ++axis)
    {
        sint32 a = vertices[0]->axis[axis], b = vertices[1]->axis[axis], c = vertices[2]->axis[axis];
        destination[0].axis[axis] = (sint16)a;
        destination[1].axis[axis] = (sint16)b;
        destination[2].axis[axis] = (sint16)c;
        destination[3].axis[axis] = (sint16)((a + b) >> 1);
        destination[4].axis[axis] = (sint16)((b + c) >> 1);
        destination[5].axis[axis] = (sint16)((a + c) >> 1);
    }
}

static void interpolate_attribute(MODEL_ATTRIBUTE *values, uint32 dest, uint32 first, uint32 second, uint32 channels)
{
    for (uint32 i = 0; i < channels; ++i)
    {
        values[dest].channel[i] = (uint8)((values[first].channel[i] + values[second].channel[i]) >> 1);
    }
}

void fill_quad_attributes(MODEL_ATTRIBUTE *values, uint32 channels)
{
    interpolate_attribute(values, 1, 0, 2, channels);
    interpolate_attribute(values, 3, 0, 6, channels);
    interpolate_attribute(values, 4, 2, 6, channels);
    interpolate_attribute(values, 5, 2, 8, channels);
    interpolate_attribute(values, 7, 6, 8, channels);
}

void fill_triangle_attributes(MODEL_ATTRIBUTE *values, uint32 channels)
{
    interpolate_attribute(values, 3, 0, 1, channels);
    interpolate_attribute(values, 4, 1, 2, channels);
    interpolate_attribute(values, 5, 0, 2, channels);
}

void build_quad_uv(MODEL_ATTRIBUTE *uv, const uint32 *coords)
{
    uv[0].word = (uint16)coords[0];
    uv[2].word = (uint16)coords[1];
    uv[6].word = coords[2];
    uv[8].word = coords[3];
    fill_quad_attributes(uv, 2);
}

static void split_edge(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 dest, uint32 first, uint32 second)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        grid[dest].axis[axis] = (sint16)((grid[first].axis[axis] + grid[second].axis[axis]) >> 1);
    }
    if (uv)
    {
        interpolate_attribute(uv, dest, first, second, 2);
    }
    if (colors)
    {
        interpolate_attribute(colors, dest, first, second, 3);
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

void split_triangle_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, const uint32 *indices)
{
    split_edge(grid, uv, colors, 9, indices[0], indices[1]);
    split_edge(grid, uv, colors, 10, indices[1], indices[2]);
    split_edge(grid, uv, colors, 11, indices[0], indices[2]);
}
