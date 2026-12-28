#include <stdlib.h>

#include "game_time.h"
#include "hd.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_window.h"
#include "game_display.h"
#include "xport.h"
#include "psx.h"

PREVIEW_STATE previews = {.gate = 10};

static sint32 render_edge(uint32 a, uint32 b, uint32 c, uint32 d)
{
    return a * b + c * d;
}

static sint32 render_inside(const uint32 *quad, uint32 x, uint32 z, sint32 full_quad)
{
    const uint32 *q = quad;
    if (full_quad)
    {
        if (render_edge(q[5] - q[7], x - q[6], q[6] - q[4], z - q[7]) < 0 || render_edge(q[7] - q[1], x - q[0], q[0] - q[6], z - q[1]) < 0)
            return 0;
    }
    else if (render_edge(q[5] - q[1], x - q[0], q[0] - q[4], z - q[1]) < 0)
        return 0;
    if (render_edge(q[3] - q[5], x - q[4], q[4] - q[2], z - q[5]) < 0 || full_quad && render_edge(q[1] - q[3], x - q[2], q[2] - q[0], z - q[3]) < 0)
        return 0;
    return 1;
}

static uint8 *draw_map_placements(const uint32 *clip_quad, uint8 *output_cursor)
{
    GAME_ROTATION light = {0};
    MODEL_RENDER render = {scene_models.vertices, game_disp.ordering, 0x205, {0}};
    sint32 full_quad = camera_control.follow.visible >= 3;
    FUNCTION_MARKER(0x80014A68, "1.EXE");
    for (sint32 region = 3; region >= 0; --region)
    {
        const GAME_ROTATION *regional_matrix = &map_window.dir[region];
        compose_rot(&camera_view.view.transform.rot, regional_matrix, &render.model_view.transform.rot);
        compose_rot(&light_dirs, regional_matrix, &light);
        for (uint32 i = 0; i < 5; ++i)
        {
            xport_gte_write_control(8 + i, light.words[i]);
        }
        uint32 last = placement_frame.last[region];
        while (last)
        {
            const PLACEMENT_DRAW *draw = &placement_frame.draws[last - 1];
            last = draw->prev;
            const VISIBLE_PLACEMENT *face = &draw->placement;
            uint32 x = face->x, y = face->y, z = face->z;
            if (!render_inside(clip_quad, x, z, full_quad))
                continue;
            for (uint32 i = 0; i < 8; ++i)
            {
                xport_gte_write_control(i, camera_view.view.words[i]);
            }
            xport_gte_write_data(0, x & 0xFFFF | (y & 0xFFFF) << 16);
            xport_gte_write_data(1, z);
            const MODEL_ENTRY *asset = scene_model(face->model);
            xport_gte_execute(0x480012);
            for (uint32 i = 0; i < 3; ++i)
            {
                render.model_view.transform.translation.axis[i] = xport_gte_read_data(25 + i);
            }
            load_view_transform(&render.model_view);
            output_cursor = draw_model_grps(output_cursor, &render, asset, 1);
        }
    }
    return output_cursor;
}

static uint8 *draw_scene_objects(const uint32 *clip_quad, uint8 *cursor)
{
    FUNCTION_MARKER(0x8001AE8C, "1.EXE");

    GAME_ROTATION light = {0};
    uint32 camera_x = camera_view.pos.ux, camera_z = camera_view.pos.uz;
    MODEL_RENDER render = {scene_models.vertices, game_disp.ordering, 0, {0}};
    uint32 remaining = scene_actors.models.count;
    while (remaining)
    {
        ACTOR_ENTRY entry = scene_actors.models.items[--remaining];
        const ACTOR_DRAW *object = entry.draw;
        uint32 x = object->pos.ux - camera_x, y = object->pos.uy, z = object->pos.uz - camera_z;
        uint32 i;
        if ((sint32)((clip_quad[7] - clip_quad[1]) * (x - clip_quad[0]) + (clip_quad[0] - clip_quad[6]) * (z - clip_quad[1])) < 0)
            continue;
        if ((sint32)((clip_quad[3] - clip_quad[5]) * (x - clip_quad[4]) + (clip_quad[4] - clip_quad[2]) * (z - clip_quad[5])) < 0)
            continue;
        for (i = 0; i < 8; ++i)
        {
            xport_gte_write_control(i, camera_view.view.words[i]);
        }
        xport_gte_write_data(0, x & 0xFFFF | y << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        for (i = 0; i < 3; ++i)
        {
            render.model_view.transform.translation.axis[i] = xport_gte_read_data(25 + i);
        }
        const MODEL_ENTRY *asset = scene_model(object->model);
        if (object->camera_aligned)
        {
            load_rot(&object->rot);
            render.depth_bias = 200;
        }
        else
        {
            compose_rot(&camera_view.view.transform.rot, &object->rot, &render.model_view.transform.rot);
            select_lit_actor(entry);
            compose_rot(&light_dirs, &object->rot, &light);
            load_rot(&render.model_view.transform.rot);
            for (i = 0; i < 5; ++i)
            {
                xport_gte_write_control(8 + i, light.words[i]);
            }
            render.depth_bias = 500 + object->depth_bias;
        }
        for (i = 0; i < 3; ++i)
        {
            xport_gte_write_control(5 + i, render.model_view.transform.translation.axis[i]);
        }
        cursor = draw_model_grps(cursor, &render, asset, 0);
    }
    return cursor;
}

void draw_scene(void)
{
    FUNCTION_MARKER(0x8001F690, "1.EXE");
    uint8 *cursor = game_disp.cursor;
    if (hd_frame_active())
    {
        hd_capture_world();
        // preserve the final retained actor selected by the original reverse traversal
        const uint32 *q = camera_view.clip;
        for (uint32 i = 0; i < scene_actors.models.count; ++i)
        {
            ACTOR_ENTRY entry = scene_actors.models.items[i];
            uint32 x = entry.draw->pos.ux - camera_view.pos.ux;
            uint32 z = entry.draw->pos.uz - camera_view.pos.uz;
            if (!entry.draw->camera_aligned && render_edge(q[7] - q[1], x - q[0], q[0] - q[6], z - q[1]) >= 0 && render_edge(q[3] - q[5], x - q[4], q[4] - q[2], z - q[5]) >= 0)
            {
                select_lit_actor(entry);
                break;
            }
        }
    }
    else
    {
        cursor = draw_map_placements(camera_view.clip, cursor);
        cursor = draw_scene_objects(camera_view.clip, cursor);
    }
    if (scr_fade.blend)
    {
        cursor = queue_fade_tile(cursor);
        update_scr_fade();
    }
    game_disp.cursor = cursor;
    placement_frame.count = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        placement_frame.last[i] = 0;
    }
}

uint8 *skip_map_prims(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    uint32 header = *src;
    uint32 bytes;
    FUNCTION_MARKER(0x8001F640, "1.EXE");
    if (header & 0x800)
        bytes = (header >> 10 & 0x3FFC) + 4;
    else
        bytes = (((header >> 12 & 0xFFF) + 1) * count) << 2;
    *next_src = src + bytes / 4;
    return cursor;
}

uint8 *skip_actor_prims(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    uint32 header = *src;
    uint32 bytes;
    FUNCTION_MARKER(0x8001C4DC, "1.EXE");
    if (header & 0x800)
        bytes = (header >> 10 & 0x3FFC) + 4;
    else
        bytes = (((header >> 12 & 0xFFF) + 1) * count) << 2;
    *next_src = src + bytes / 4;
    return cursor;
}

uint8 *draw_depth_textured_triangles(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80019854, "1.EXE");
    while (count)
    {
        const TEXTURED_TRIANGLE *face = (const TEXTURED_TRIANGLE *)src;
        src += 7;
        uint32 idx, depth;
        for (idx = 0; idx < 3; ++idx)
        {
            const MODEL_VERTEX *vertex = model_vertex(vertices, face->point[idx]);
            xport_gte_write_data(idx * 2, vertex->words[0]);
            xport_gte_write_data(idx * 2 + 1, vertex->words[1]);
        }
        xport_gte_execute(0x280030);
        check_packet_space(cursor, sizeof(POLY_FT3));
        POLY_FT3 *poly = (POLY_FT3 *)cursor;
        poly->rgbc.rgbc = face->color;
        xport_gte_execute(0x158002D);
        --count;
        depth = xport_gte_read_data(7);
        if (depth)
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
            poly->p[0].uv_attr = face->uv[0];
            poly->p[1].uv_attr = face->uv[1];
            poly->p[2].uv_attr = face->uv[2];
            cursor += sizeof(*poly);
        }
    }
    *next_src = src;
    return cursor;
}

uint32 draw_model_preview(const MODEL_PREVIEW *preview, uint16 id, uint32 *ordering, uint32 detail, uint32 scr_x, uint32 scr_y)
{
    FUNCTION_MARKER(0x80020300, "1.EXE");

    uint32 ox, oy;
    GAME_ROTATION rot = {0}, light = {0};
    rotate_model(preview->angles, &rot);
    compose_rot(&light_dirs, &rot, &light);
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(8 + i, light.words[i]);
    }
    load_rot(&rot);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, preview->pos.axis[i]);
    }
    ox = xport_gte_read_control(24) & 0xFFFF0000;
    oy = xport_gte_read_control(25) & 0xFFFF0000;
    xport_gte_write_control(24, (scr_x + ((sint32)ox >> 16)) << 16);
    xport_gte_write_control(25, (scr_y + ((sint32)oy >> 16)) << 16);
    const MODEL_ENTRY *model = scene_model(id);
    MODEL_RENDER render = {scene_models.vertices, ordering, (uint32)(sint16)detail, {0}};
    render.model_view.transform.rot = rot;
    render.model_view.transform.translation = preview->pos;
    if (hd_frame_active())
        hd_capture_preview(id, &render.model_view, (sint32)scr_x + ((sint32)ox >> 16), (sint32)scr_y + ((sint32)oy >> 16), xport_gte_read_control(26) & 65535);
    else
        game_disp.cursor = draw_model_grps(game_disp.cursor, &render, model, 0);
    xport_gte_write_control(24, ox & 0xFFFF0000);
    xport_gte_write_control(25, oy & 0xFFFF0000);
    return 0;
}

uint32 draw_hud_model(void)
{
    static const sint16 limits[4] = {1024, 2048, 3072, 4096};
    FUNCTION_MARKER(0x800592D4, "1.EXE");
    if ((sint32)previews.gate < 10)
    {
        previews.hud.angles.x = (uint16)(previews.hud.angles.x + ((sint32)(12800 * (frame_ticks << 8)) >> 16));
        sint16 limit = limits[previews.step];
        if ((sint16)previews.hud.angles.x >= limit)
        {
            previews.gate = 10;
            previews.hud.angles.x = limit;
            if (++previews.step >= 4)
            {
                previews.step = 0;
                previews.hud.angles.x = 0;
            }
        }
    }
    uint16 id = scene_model_id(22);
    draw_model_preview(&previews.hud, id, game_disp.ordering, 70, 113, 93);
    return draw_model_preview(&previews.hud, id, game_disp.ordering, 70, 113, 93);
}
