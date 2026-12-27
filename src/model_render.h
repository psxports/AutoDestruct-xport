#ifndef MODEL_RENDER_H
#define MODEL_RENDER_H

#include "scene_models.h"

typedef struct
{
    uint16 n, point;
} LIT_CORNER;

typedef struct
{
    uint16 n, point[4], reserved;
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
    uint16 n, point[3];
} LIT_TRIANGLE;

typedef struct
{
    uint32 header;
    uint32 color;
    uint16 n, point[4], reserved;
} LIT_QUAD;

typedef struct
{
    uint32 header;
    uint32 uv[3];
    uint16 n, point[3];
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
    } attrib;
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
    uint32 *ordering;
    uint32 depth_bias;
    GAME_TRANSFORM model_view;
} MODEL_RENDER;

typedef uint8 *(*PRIMITIVE_HANDLER)(uint8 *, const MODEL_RENDER *, const uint32 *, uint32, const uint32 **);

uint8 *draw_model_grps(uint8 *cursor, const MODEL_RENDER *render, const MODEL_ENTRY *model, uint32 terrain);

uint8 *draw_quad_strips(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_lit_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_split_lit_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_split_lit_triangles(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_lit_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_map_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_unlit_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_map_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_map_flat_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_map_flat_triangles(uint8 *packet, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next);
uint8 *draw_split_flat_quads(uint8 *packet, const MODEL_RENDER *render, const uint32 *polygons, uint32 count, const uint32 **nextout);
uint8 *draw_depth_textured_triangles(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_map_gouraud_textured_quads(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_map_gouraud_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_gouraud_quads(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_gouraud_triangles(uint8 *packet, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next);
uint8 *draw_single_billboard(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_billboard_grp(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_actor_gouraud_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_actor_gouraud_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_rotated_gouraud_quads(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_rotated_gouraud_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_actor_textured_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_actor_textured_triangles(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *draw_actor_flat_triangles(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *draw_actor_flat_quads(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src);
uint8 *skip_actor_prims(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);
uint8 *skip_map_prims(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src);

void read_proj_triangle(uint32 *points);
uint32 proj_visible(const uint32 *points, uint32 count);
uint8 *subdiv_textured_quad(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias);
uint8 *subdiv_clipped_quad(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias);
uint8 *subdiv_two_sided_quad(uint8 *packet, uint32 *ot, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 page, uint32 bias);
uint8 *subdiv_flat_quad(uint8 *packet, uint32 *table, MODEL_VERTEX *vertices, uint32 bias);
uint8 *subdiv_two_sided_flat_quad(uint8 *packet, uint32 *table, MODEL_VERTEX *vertices, uint32 bias);
uint8 *subdiv_gouraud_quad(uint8 *cursor, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *vertices, uint32 clut, uint32 tex_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors);
uint8 *subdiv_textured_triangle(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias);
uint8 *subdiv_gouraud_triangle(uint8 *packet, uint32 *ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 tex_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors);

const MODEL_VERTEX *model_vertex(MODEL_VERTICES vertices, uint32 idx);
void load_model_vertex(const MODEL_VERTEX *vertex, uint32 slot);
void load_model_triangle(const MODEL_VERTEX *v0, const MODEL_VERTEX *v1, const MODEL_VERTEX *v2);
void build_quad_grid(MODEL_VERTEX *dst, const MODEL_VERTEX *const *vertices);
void build_triangle_grid(MODEL_VERTEX *dst, const MODEL_VERTEX *const *vertices);
void fill_quad_attrib(MODEL_ATTRIBUTE *vals, uint32 channels);
void fill_triangle_attrib(MODEL_ATTRIBUTE *vals, uint32 channels);
void build_indexed_textured_quad(MODEL_VERTICES vertices, const uint16 *idxs, MODEL_VERTEX *tmp, MODEL_ATTRIBUTE *uv, const uint32 *coords);
void build_quad_uv(MODEL_ATTRIBUTE *uv, const uint32 *coords);
void split_quad_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, uint32 base);
void split_triangle_edges(MODEL_VERTEX *grid, MODEL_ATTRIBUTE *uv, MODEL_ATTRIBUTE *colors, const uint32 *idxs);

#endif
