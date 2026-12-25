#ifndef AD_MODEL_RENDER_H
#define AD_MODEL_RENDER_H

#include "scene_models.h"

typedef struct
{
    uint16 normal, point;
} LIT_CORNER;

typedef struct
{
    uint16 normal, point[4], reserved;
} STRIP_FACE;

typedef struct
{
    uint32 header, uv[4];
    STRIP_FACE faces[];
} MODEL_STRIP;

typedef struct
{
    uint32 header;
    uint32 color;
    uint16 normal, point[3];
} LIT_TRIANGLE;

typedef struct
{
    uint32 header;
    uint32 color;
    uint16 normal, point[4], reserved;
} LIT_QUAD;

typedef struct
{
    uint32 header;
    uint32 uv[3];
    uint16 normal, point[3];
} LIT_TEXTURED_TRIANGLE;

typedef struct
{
    uint32 header;
    uint32 uv[3], color;
    uint16 point[3], reserved;
} TEXTURED_TRIANGLE;

typedef struct
{
    uint32 header;
    uint32 uv[4];
    union
    {
        STRIP_FACE lit;
        struct
        {
            uint32 color;
            uint16 point[4];
        } flat;
    } attributes;
} TEXTURED_QUAD;

typedef struct
{
    uint32 header;
    uint32 color;
    LIT_CORNER corner[3];
} GOURAUD_TRIANGLE;

typedef struct
{
    uint32 header;
    uint32 color;
    LIT_CORNER corner[4];
} GOURAUD_QUAD;

typedef struct
{
    uint32 header;
    uint32 uv[3];
    LIT_CORNER corner[3];
} SHADED_TEXTURED_TRIANGLE;

typedef struct
{
    uint32 header;
    uint32 uv[4];
    LIT_CORNER corner[4];
} SHADED_TEXTURED_QUAD;

typedef struct
{
    uint32 header;
    uint32 uv[4], color, reserved[2];
} MODEL_BILLBOARD;

_Static_assert(sizeof(MODEL_STRIP) == 20, "model file layout");
_Static_assert(sizeof(STRIP_FACE) == 12, "model file layout");
_Static_assert(sizeof(LIT_TRIANGLE) == 16, "model file layout");
_Static_assert(sizeof(LIT_QUAD) == 20, "model file layout");
_Static_assert(sizeof(LIT_TEXTURED_TRIANGLE) == 24, "model file layout");
_Static_assert(sizeof(TEXTURED_TRIANGLE) == 28, "model file layout");
_Static_assert(sizeof(TEXTURED_QUAD) == 32, "model file layout");
_Static_assert(sizeof(GOURAUD_TRIANGLE) == 20, "model file layout");
_Static_assert(sizeof(GOURAUD_QUAD) == 24, "model file layout");
_Static_assert(sizeof(SHADED_TEXTURED_TRIANGLE) == 28, "model file layout");
_Static_assert(sizeof(SHADED_TEXTURED_QUAD) == 36, "model file layout");
_Static_assert(sizeof(MODEL_BILLBOARD) == 32, "model file layout");

typedef union
{
    uint32 word;
    uint8 channel[4];
} MODEL_ATTRIBUTE;

typedef struct
{
    MODEL_VERTICES vertices;
    uint32 ordering;
    uint32 depth_bias;
    GAME_TRANSFORM model_view;
} MODEL_RENDER;

typedef uint32 (*PRIMITIVE_HANDLER)(uint32, const MODEL_RENDER *, const uint32 *, uint32, const uint32 **);

uint32 draw_model_groups(uint32 cursor, const MODEL_RENDER *render, const MODEL_ENTRY *model, uint32 terrain);
uint32 draw_object_stream(uint32 packet, const MODEL_RENDER *render, const uint32 *stream, uint32 count);

uint32 draw_quad_strips(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_lit_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_split_lit_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_split_lit_triangles(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_lit_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_map_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_unlit_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_map_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_map_flat_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_map_flat_triangles(uint32 packet, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next);
uint32 draw_split_flat_quads(uint32 packet, const MODEL_RENDER *render, const uint32 *polygons, uint32 count, const uint32 **nextout);
uint32 draw_depth_textured_triangles(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_map_gouraud_textured_quads(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_map_gouraud_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_gouraud_quads(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_gouraud_triangles(uint32 packet, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next);
uint32 draw_single_billboard(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_billboard_group(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_actor_gouraud_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_actor_gouraud_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_rotated_gouraud_quads(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_rotated_gouraud_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_actor_textured_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_actor_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 draw_actor_flat_triangles(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 draw_actor_flat_quads(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source);
uint32 skip_actor_primitives(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);
uint32 skip_map_primitives(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source);

void read_projected_triangle(uint32 *points);
uint32 projected_visible(const uint32 *points, uint32 count);
uint32 subdivide_textured_quad(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias);
uint32 subdivide_clipped_quad(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias);
uint32 subdivide_two_sided_quad(uint32 packet, uint32 ot, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 page, uint32 bias);
uint32 subdivide_flat_quad(uint32 packet, uint32 table, MODEL_VERTEX *vertices, uint32 bias);
uint32 subdivide_two_sided_flat_quad(uint32 packet, uint32 table, MODEL_VERTEX *vertices, uint32 bias);
uint32 subdivide_gouraud_quad(uint32 cursor, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *vertices, uint32 clut, uint32 texture_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors);
uint32 subdivide_textured_triangle(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias);
uint32 subdivide_gouraud_triangle(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors);

const MODEL_VERTEX *model_vertex(MODEL_VERTICES vertices, uint32 index);
void load_model_vertex(const MODEL_VERTEX *vertex, uint32 slot);
void load_model_triangle(const MODEL_VERTEX *first, const MODEL_VERTEX *second, const MODEL_VERTEX *third);
void build_quad_grid(MODEL_VERTEX *destination, const MODEL_VERTEX *const *vertices);
void build_triangle_grid(MODEL_VERTEX *destination, const MODEL_VERTEX *const *vertices);
void fill_quad_attributes(MODEL_ATTRIBUTE *values, uint32 channels);
void fill_triangle_attributes(MODEL_ATTRIBUTE *values, uint32 channels);
void build_quad_uv(MODEL_ATTRIBUTE *uv, const uint32 *coords);
void split_quad_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 base);
void split_triangle_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, const uint32 *indices);

#endif
