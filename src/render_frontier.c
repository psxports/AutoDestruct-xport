#include "game_time.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_window.h"
#include "game_display.h"
#include "xport.h"
#include "psx.h"
#include "draft_adapters.h"

PREVIEW_STATE previews = {.gate = 10};

static sint32 ad_render_edge(uint32 a, uint32 b, uint32 c, uint32 d)
{
    return (sint32)(a * b + c * d);
}

static sint32 ad_render_inside(const uint32 *quad, uint32 x, uint32 z, sint32 full_quad)
{
    const uint32 *q = (const uint32 *)quad;
    if (full_quad)
    {
        if (ad_render_edge(q[5] - q[7], x - q[6], q[6] - q[4], z - q[7]) < 0)
            return 0;
        if (ad_render_edge(q[7] - q[1], x - q[0], q[0] - q[6], z - q[1]) < 0)
            return 0;
    }
    else if (ad_render_edge(q[5] - q[1], x - q[0], q[0] - q[4], z - q[1]) < 0)
        return 0;
    if (ad_render_edge(q[3] - q[5], x - q[4], q[4] - q[2], z - q[5]) < 0)
        return 0;
    if (full_quad && ad_render_edge(q[1] - q[3], x - q[2], q[2] - q[0], z - q[3]) < 0)
        return 0;
    return 1;
}

static uint32 draw_map_placements(const uint32 *clip_quad, uint32 output_cursor)
{
    GAME_ROTATION light = {0};
    MODEL_RENDER render = {scene_models.vertices, game_display.ordering, 0x205u, {0}};
    sint32 full_quad = r_u8(0x800A7E80u) >= 3u;
    FUNCTION_MARKER(0x80014A68u, "1.EXE");
    for (sint32 region = 3; region >= 0; --region)
    {
        const GAME_ROTATION *regional_matrix = &map_window.direction[region];
        compose_rotation(&camera_view.view.transform.rotation, regional_matrix, &render.model_view.transform.rotation);
        compose_rotation(&light_directions, regional_matrix, &light);
        for (uint32 i = 0; i < 5u; ++i)
        {
            xport_gte_write_control(8u + i, light.words[i]);
        }
        uint32 last = placement_frame.last[region];
        while (last)
        {
            const PLACEMENT_DRAW *draw = &placement_frame.draws[last - 1];
            last = draw->previous;
            const VISIBLE_PLACEMENT *face = &draw->placement;
            uint32 x = face->x, y = face->y, z = face->z;
            if (!ad_render_inside(clip_quad, x, z, full_quad))
                continue;
            for (uint32 i = 0; i < 8u; ++i)
            {
                xport_gte_write_control(i, camera_view.view.words[i]);
            }
            xport_gte_write_data(0u, (x & 0xFFFFu) | ((y & 0xFFFFu) << 16));
            xport_gte_write_data(1u, z);
            const MODEL_ENTRY *asset = scene_model(face->model);
            xport_gte_execute(0x480012u);
            for (uint32 i = 0; i < 3u; ++i)
            {
                render.model_view.transform.translation[i] = xport_gte_read_data(25u + i);
            }
            load_view_transform(&render.model_view);
            output_cursor = draw_model_groups(output_cursor, &render, asset, 1);
        }
    }
    return output_cursor;
}

static uint32 draw_scene_objects(const uint32 *clip_quad, uint32 cursor)
{
    FUNCTION_MARKER(0x8001AE8Cu, "1.EXE");

    GAME_ROTATION light = {0};
    uint32 camera_x = camera_view.pos[0], camera_z = camera_view.pos[2];
    MODEL_RENDER render = {scene_models.vertices, game_display.ordering, 0, {0}};
    uint32 remaining = scene_actors.models.count;
    while (remaining)
    {
        ACTOR_ENTRY entry = scene_actors.models.items[--remaining];
        const ACTOR_DRAW *object = entry.draw;
        uint32 x = object->position[0] - camera_x, y = object->position[1], z = object->position[2] - camera_z;
        uint32 i;
        if ((sint32)((clip_quad[7] - clip_quad[1]) * (x - clip_quad[0]) + (clip_quad[0] - clip_quad[6]) * (z - clip_quad[1])) < 0)
            continue;
        if ((sint32)((clip_quad[3] - clip_quad[5]) * (x - clip_quad[4]) + (clip_quad[4] - clip_quad[2]) * (z - clip_quad[5])) < 0)
            continue;
        for (i = 0; i < 8u; ++i)
        {
            xport_gte_write_control(i, camera_view.view.words[i]);
        }
        xport_gte_write_data(0u, (x & 0xFFFFu) | (y << 16));
        xport_gte_write_data(1u, z);
        xport_gte_execute(0x480012u);
        for (i = 0; i < 3u; ++i)
        {
            render.model_view.transform.translation[i] = xport_gte_read_data(25u + i);
        }
        const MODEL_ENTRY *asset = scene_model(object->model);
        if (object->camera_aligned)
        {
            load_rotation(&object->rotation);
            render.depth_bias = 200u;
        }
        else
        {
            compose_rotation(&camera_view.view.transform.rotation, &object->rotation, &render.model_view.transform.rotation);
            select_lit_actor(entry);
            compose_rotation(&light_directions, &object->rotation, &light);
            load_rotation(&render.model_view.transform.rotation);
            for (i = 0; i < 5u; ++i)
            {
                xport_gte_write_control(8u + i, light.words[i]);
            }
            render.depth_bias = 500u + object->depth_bias;
        }
        for (i = 0; i < 3u; ++i)
        {
            xport_gte_write_control(5u + i, render.model_view.transform.translation[i]);
        }
        cursor = draw_model_groups(cursor, &render, asset, 0);
    }
    return cursor;
}

void draw_scene(void)
{
    FUNCTION_MARKER(0x8001F690u, "1.EXE");
    uint32 cursor = draw_map_placements(camera_view.clip, game_display.cursor);
    cursor = draw_scene_objects(camera_view.clip, cursor);
    if (screen_fade.blend)
    {
        cursor = queue_fade_tile(cursor);
        update_screen_fade();
    }
    game_display.cursor = cursor;
    placement_frame.count = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        placement_frame.last[i] = 0;
    }
}

uint32 skip_map_primitives(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    uint32 header = *source;
    uint32 bytes;
    FUNCTION_MARKER(0x8001F640u, "1.EXE");
    if (header & 0x800u)
        bytes = ((header >> 10u) & 0x3FFCu) + 4u;
    else
        bytes = ((((header >> 12u) & 0xFFFu) + 1u) * count) << 2u;
    *next_source = source + bytes / 4;
    return cursor;
}

uint32 skip_actor_primitives(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    uint32 header = *source;
    uint32 bytes;
    FUNCTION_MARKER(0x8001C4DCu, "1.EXE");
    if (header & 0x800u)
        bytes = ((header >> 10u) & 0x3FFCu) + 4u;
    else
        bytes = ((((header >> 12u) & 0xFFFu) + 1u) * count) << 2u;
    *next_source = source + bytes / 4;
    return cursor;
}

uint32 draw_depth_textured_triangles(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x80019854u, "1.EXE");
    while (count)
    {
        const TEXTURED_TRIANGLE *face = (const TEXTURED_TRIANGLE *)source;
        source += 7;
        uint32 index, depth;
        for (index = 0u; index < 3u; ++index)
        {
            const MODEL_VERTEX *vertex = model_vertex(vertices, face->point[index]);
            xport_gte_write_data(index * 2u, vertex->words[0]);
            xport_gte_write_data(index * 2u + 1u, vertex->words[1]);
        }
        xport_gte_execute(0x280030u);
        w_u32(cursor + 4u, face->color);
        xport_gte_execute(0x158002Du);
        --count;
        depth = xport_gte_read_data(7u);
        if (depth)
        {
            uint32 link;
            w_u32(cursor + 8u, xport_gte_read_data(12u));
            w_u32(cursor + 16u, xport_gte_read_data(13u));
            w_u32(cursor + 24u, xport_gte_read_data(14u));
            link = ordering_table + 4u * depth_bias + 4u * (depth >> 3u);
            w_u32(cursor, (r_u32(link) & 0xFFFFFFu) | 0x07000000u);
            w_u32(link, (r_u32(link) & 0xFF000000u) | (cursor & 0xFFFFFFu));
            w_u32(cursor + 12u, face->uv[0]);
            w_u32(cursor + 20u, face->uv[1]);
            w_u32(cursor + 28u, face->uv[2]);
            cursor += 32u;
        }
    }
    *next_source = source;
    return cursor;
}

uint32 draw_model_preview(const MODEL_PREVIEW *preview, uint16 id, uint32 parameter, uint32 detail, uint32 screen_x, uint32 screen_y)
{
    FUNCTION_MARKER(0x80020300u, "1.EXE");

    uint32 origin_x, origin_y;
    GAME_ROTATION rotation = {0}, light = {0};
    rotate_model(preview->angles, &rotation);
    compose_rotation(&light_directions, &rotation, &light);
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(8 + i, light.words[i]);
    }
    load_rotation(&rotation);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, preview->position[i]);
    }
    origin_x = draft_gte_control_adapter(24u);
    origin_y = draft_gte_control_adapter(25u);
    xport_gte_write_control(24u, (screen_x + (uint32)((sint32)origin_x >> 16)) << 16);
    xport_gte_write_control(25u, (screen_y + (uint32)((sint32)origin_y >> 16)) << 16);
    const MODEL_ENTRY *model = scene_model(id);
    MODEL_RENDER render = {scene_models.vertices, parameter, (uint32)(sint32)(sint16)detail, {0}};
    render.model_view.transform.rotation = rotation;
    for (uint32 i = 0; i < 3; ++i)
    {
        render.model_view.transform.translation[i] = preview->position[i];
    }
    game_display.cursor = draw_model_groups(game_display.cursor, &render, model, 0);
    xport_gte_write_control(24u, origin_x & 0xFFFF0000u);
    xport_gte_write_control(25u, origin_y & 0xFFFF0000u);
    return 0;
}

uint32 draw_hud_model(void)
{
    static const sint16 limits[4] = {1024, 2048, 3072, 4096};
    FUNCTION_MARKER(0x800592D4u, "1.EXE");
    if ((sint32)previews.gate < 10)
    {
        uint32 increment = (uint32)((sint32)(12800u * (frame_ticks << 8)) >> 16);
        previews.hud.angles.x = (uint16)(previews.hud.angles.x + increment);
        sint16 limit = limits[previews.step];
        if ((sint16)previews.hud.angles.x >= limit)
        {
            previews.gate = 10;
            previews.hud.angles.x = (uint16)limit;
            if (++previews.step >= 4)
            {
                previews.step = 0;
                previews.hud.angles.x = 0;
            }
        }
    }
    uint16 id = scene_model_id(22);
    draw_model_preview(&previews.hud, id, game_display.ordering, 70u, 113u, 93u);
    return draw_model_preview(&previews.hud, id, game_display.ordering, 70u, 113u, 93u);
}
