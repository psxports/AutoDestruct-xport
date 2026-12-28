#include <stdlib.h>

#include "psx.h"
#include "game_trig.h"
#include "game_display.h"
#include "model_render.h"
#include "scene_actors.h"
#include "hd.h"
#include "scene_lighting.h"
#include "sun.h"
#include "camera_view.h"
#include "map_objects.h"
#include "map_window.h"

uint8 *draw_single_billboard(uint8 *output, const MODEL_RENDER *render, const uint32 *recs, uint32 prim_count, const uint32 **next_src)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 *ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001A9B4, "1.EXE");

    const MODEL_BILLBOARD *face = (const MODEL_BILLBOARD *)recs;
    const MODEL_VERTEX *vertex = model_vertex(vertex_base, (uint16)(face->uv[3] >> 16));
    uint32 radius = (uint16)(face->uv[2] >> 16), negative = (0 - radius) & 0xFFFF, depth;
    WORLD_VECTOR translation;
    xport_gte_write_data(0, vertex->words[0]);
    xport_gte_write_data(1, vertex->axis[2]);
    xport_gte_mvmva(0x480012);
    for (uint32 idx = 0; idx < 3; ++idx)
    {
        translation.axis[idx] = xport_gte_read_data(25 + idx);
    }
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(4, 4096);
    for (uint32 idx = 0; idx < 3; ++idx)
    {
        xport_gte_write_control(5 + idx, translation.axis[idx]);
    }
    xport_gte_write_data(0, negative | negative << 16);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    check_packet_space(output, sizeof(POLY_FT4));
    POLY_FT4 *poly = (POLY_FT4 *)output;
    poly->p[2].uv_attr = face->uv[2];
    depth = xport_gte_read_data(19);
    if (depth != 0)
    {
        poly->p[3].xy.xy = xport_gte_read_data(14);
        xport_gte_write_data(0, radius | radius << 16);
        xport_gte_write_data(1, 0);
        xport_gte_write_data(2, negative | radius << 16);
        xport_gte_write_data(3, 0);
        xport_gte_write_data(4, radius | negative << 16);
        xport_gte_write_data(5, 0);
        poly->p[1].uv_attr = face->uv[1];
        xport_gte_execute(0x280030);
        poly->p[3].uv_attr = face->uv[3];
        poly->rgbc.rgbc = face->color;
        poly->p[0].uv_attr = face->uv[0];
        uint32 bucket = depth_bias + (depth >> 5);
        XASSERT(bucket < 2048);
        if (bucket >= 2048)
            abort();
        setlen(poly, 9);
        AddPrim(ordering_table + bucket, poly);
        poly->p[0].xy.xy = xport_gte_read_data(12);
        poly->p[1].xy.xy = xport_gte_read_data(13);
        poly->p[2].xy.xy = xport_gte_read_data(14);
        output += sizeof(*poly);
    }
    *next_src = recs;
    return output;
}

void draw_scene_sprs(void)
{
    FUNCTION_MARKER(0x8001F968, "1.EXE");
    uint32 camera_x = camera_view.pos.ux, camera_z = camera_view.pos.uz;
    uint32 *ot = game_disp.ordering;
    uint8 *cursor;
    GAME_TRANSFORM camera = camera_view.view;
    GAME_TRANSFORM spr = {0};
    sint32 old_radius = 0;
    SHORT_POINT corners[4] = {0};
    if (hd_frame_active())
        return;
    draw_sun();
    cursor = game_disp.cursor;
    if (map_window.layer == 0 && map_objects.number != 4)
    {
        load_view_transform(&camera);
        MODEL_RENDER render = {scene_models.vertices, ot, 1750, {0}};
        const WORLD_VECTOR *pos = &background_model.transform.translation;
        xport_gte_write_data(0, (uint16)pos->ux | pos->uy << 16);
        xport_gte_write_data(1, pos->uz);
        xport_gte_mvmva(0x480012);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            render.model_view.transform.translation.axis[axis] = xport_gte_read_data(25 + axis);
        }
        compose_rot(&camera.transform.rot, &background_model.transform.rot, &render.model_view.transform.rot);
        load_view_transform(&render.model_view);
        const MODEL_ENTRY *src = scene_model(background_model_id);
        cursor = draw_model_grps(cursor, &render, src, 0);
    }
    set_identity_rot(&spr.transform.rot);
    for (uint32 remaining = scene_actors.sprs.count; remaining; --remaining)
    {
        const ACTOR_DRAW *object = scene_actors.sprs.items[remaining - 1].draw;
        load_view_transform(&camera);
        xport_gte_write_data(0, object->pos.ux - camera_x & 0xFFFF | object->pos.uy << 16);
        xport_gte_write_data(1, object->pos.uz - camera_z);
        xport_gte_mvmva(0x480012);
        uint32 angle = object->spr.angle & 0xFFF;
        sint16 *rot = spr.transform.rot.coefficient;
        rot[0] = rot[4] = game_cosine[angle];
        rot[1] = game_sine[angle];
        rot[3] = (sint16)-rot[1];
        const MODEL_BILLBOARD *tex = (const MODEL_BILLBOARD *)model_packets(scene_model(object->model));
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            spr.transform.translation.axis[axis] = xport_gte_read_data(25 + axis);
        }
        load_view_transform(&spr);
        sint32 radius = object->spr.radius;
        if (radius != old_radius)
        {
            old_radius = radius;
            corners[0].x = corners[0].y = corners[1].y = corners[2].x = (sint16)radius;
            corners[1].x = corners[2].y = corners[3].x = corners[3].y = (sint16)-radius;
        }
        xport_gte_write_data(0, corners[3].words[0]);
        xport_gte_write_data(1, corners[3].words[1]);
        xport_gte_execute(0x180001);
        uint32 depth = xport_gte_read_data(19);
        if ((sint32)depth > 0)
        {
            check_packet_space(cursor, sizeof(POLY_FT4));
            POLY_FT4 *poly = (POLY_FT4 *)cursor;
            poly->p[3].xy.xy = xport_gte_read_data(14);
            for (uint32 vertex = 0; vertex < 3; ++vertex)
            {
                xport_gte_write_data(vertex * 2, corners[vertex].words[0]);
                xport_gte_write_data(vertex * 2 + 1, corners[vertex].words[1]);
            }
            xport_gte_execute(0x280030);
            poly->p[0].uv_attr = tex->uv[0];
            xport_gte_execute(0x1400006);
            if ((sint32)xport_gte_read_data(24) < 16000)
            {
                poly->p[0].xy.xy = xport_gte_read_data(12);
                poly->p[1].xy.xy = xport_gte_read_data(13);
                poly->p[2].xy.xy = xport_gte_read_data(14);
                poly->p[1].uv_attr = tex->uv[1];
                poly->p[2].uv_attr = tex->uv[2];
                poly->p[3].uv_attr = tex->uv[3];
                poly->rgbc.rgbc = tex->color;
                uint32 bucket = object->depth_bias + 500 + (depth >> 5);
                XASSERT(bucket < 2048);
                if (bucket >= 2048)
                    abort();
                setlen(poly, 9);
                AddPrim(ot + bucket, poly);
                cursor += sizeof(*poly);
            }
        }
    }
    game_disp.cursor = cursor;
}

uint8 *draw_billboard_grp(uint8 *cursor, const MODEL_RENDER *render, const uint32 *src, uint32 count, const uint32 **next_src)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 *ordering = render->ordering;
    uint32 depth_bias = render->depth_bias;
    uint32 idx;
    FUNCTION_MARKER(0x8001ABB0, "1.EXE");
    while (count != 0)
    {
        const MODEL_BILLBOARD *face = (const MODEL_BILLBOARD *)src;
        src += 8;
        const MODEL_VERTEX *center = model_vertex(vertices, (uint16)(face->uv[3] >> 16));
        uint32 x = center->axis[0];
        uint32 y = center->axis[1];
        uint32 z = center->axis[2];
        uint32 radius = (uint16)(face->uv[2] >> 16);
        uint32 negative = (0 - radius) & 0xFFFF;
        WORLD_VECTOR translation;
        uint32 depth;
        xport_gte_write_data(0, x & 0xFFFF | y << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        for (idx = 0; idx < 3; ++idx)
        {
            translation.axis[idx] = xport_gte_read_data(25 + idx);
        }
        xport_gte_write_control(0, 0x1000);
        xport_gte_write_control(1, 0);
        xport_gte_write_control(2, 0x1000);
        xport_gte_write_control(3, 0);
        xport_gte_write_control(4, 0x1000);
        for (idx = 0; idx < 3; ++idx)
        {
            xport_gte_write_control(5 + idx, translation.axis[idx]);
        }
        xport_gte_write_data(0, negative | negative << 16);
        xport_gte_write_data(1, 0);
        xport_gte_execute(0x180001);
        --count;
        // preserve the original speculative UV write even for a culled quad
        check_packet_space(cursor, sizeof(POLY_FT4));
        POLY_FT4 *poly = (POLY_FT4 *)cursor;
        poly->p[0].uv_attr = face->uv[0];
        depth = xport_gte_read_data(19);
        if (depth != 0)
        {
            poly->p[3].xy.xy = xport_gte_read_data(14);
            xport_gte_write_data(0, radius | radius << 16);
            xport_gte_write_data(1, 0);
            xport_gte_write_data(2, negative | radius << 16);
            xport_gte_write_data(3, 0);
            xport_gte_write_data(4, radius | negative << 16);
            xport_gte_write_data(5, 0);
            poly->rgbc.rgbc = face->color;
            xport_gte_execute(0x280030);
            poly->p[1].uv_attr = face->uv[1];
            poly->p[2].uv_attr = face->uv[2];
            poly->p[3].uv_attr = face->uv[3];
            uint32 bucket = depth_bias + (depth >> 5);
            XASSERT(bucket < 2048);
            if (bucket >= 2048)
                abort();
            setlen(poly, 9);
            AddPrim(ordering + bucket, poly);
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            cursor += sizeof(*poly);
        }
        load_view_transform(&render->model_view);
    }
    *next_src = src;
    return cursor;
}
