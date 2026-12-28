#include <stdlib.h>

#include "sun.h"
#include "camera_view.h"
#include "game_display.h"
#include "game_trig.h"
#include "map_objects.h"
#include "model_render.h"
#include "scene_models.h"
#include "psx.h"

typedef struct
{
    uint16 x, y;
} SCREEN_POSITION;

typedef struct
{
    SCREEN_POSITION center;
    uint16 model, radius, depth;
} FLARE;

static FLARE flares[7];
static SCREEN_POSITION sample, proj;
static int on_scr, visible;
static const uint8 weights[] = {20, 81, 143, 163, 184, 245};

void initialize_flares(void)
{
    FUNCTION_MARKER(0x8005E818, "1.EXE");
    static const uint16 models[] = {189, 183, 184, 185, 186, 187, 188};
    static const uint8 radii[] = {16, 16, 8, 16, 16, 16, 8};
    for (uint32 i = 7; i;)
    {
        --i;
        uint16 model = scene_model_id(models[i]);
        const MODEL_ENTRY *entry = scene_model(model);
        if (entry->count != 1 || model + 1u >= scene_models.count || scene_model(model + 1)->offset - entry->offset != sizeof(MODEL_BILLBOARD))
            abort();
        flares[i].model = model;
        flares[i].radius = radii[i];
        flares[i].depth = i ? 202 : 1750;
    }
}

sint32 capture_sun(SUN_VIEW *view)
{
    if (map_objects.number != 1 && map_objects.number != 3)
        return 0;
    view->direction[0] = map_objects.number == 1 ? 4096.0f : (float)game_sine[1792];
    view->direction[1] = map_objects.number == 1 ? -1500.0f : -3175.0f;
    view->direction[2] = map_objects.number == 1 ? 0.0f : (float)game_sine[2816];
    for (uint32 i = 0; i < 7; ++i)
    {
        const MODEL_BILLBOARD *tex = (const MODEL_BILLBOARD *)model_packets(scene_model(flares[i].model));
        view->radius[i] = flares[i].radius;
        view->weight[i] = i ? weights[i - 1] : 0;
        view->color[i] = tex->color;
        for (uint32 j = 0; j < 4; ++j)
        {
            view->uv[i][j] = tex->uv[j];
        }
    }
    return 1;
}

static void pos_flares(SCREEN_POSITION src, SCREEN_POSITION opposite)
{
    FUNCTION_MARKER(0x8005E89C, "1.EXE");
    sint32 dx = (sint16)(opposite.x - src.x);
    sint32 dy = (sint16)(opposite.y - src.y);
    flares[0].center = src;
    for (uint32 i = 6; i; --i)
    {
        sint32 weight = weights[i - 1];
        flares[i].center.x = (uint16)(src.x + ((dx * weight) >> 8));
        flares[i].center.y = (uint16)(src.y + ((dy * weight) >> 8));
    }
}

static void queue_flare(const FLARE *flare)
{
    FUNCTION_MARKER(0x8005E95C, "1.EXE");
    uint32 size = flare->radius * game_disp.viewport.scale;
    uint32 positive = size >> 12;
    uint32 negative = (0 - size) >> 12;
    const MODEL_BILLBOARD *tex = (const MODEL_BILLBOARD *)model_packets(scene_model(flare->model));
    check_packet_space(game_disp.cursor, sizeof(POLY_FT4));
    POLY_FT4 *poly = (POLY_FT4 *)game_disp.cursor;
    for (uint32 i = 0; i < 4; ++i)
    {
        poly->p[i].xy.x = (sint16)(flare->center.x + ((i & 1) ? negative : positive));
        poly->p[i].xy.y = (sint16)(flare->center.y + ((i & 2) ? negative : positive));
        poly->p[i].uv_attr = tex->uv[i];
    }
    poly->rgbc.rgbc = tex->color;
    setlen(poly, 9);
    AddPrim(game_disp.ordering + flare->depth, poly);
    game_disp.cursor += sizeof(*poly);
}

static void draw_flares(void)
{
    FUNCTION_MARKER(0x8005EAD8, "1.EXE");
    for (uint32 i = 6; i; --i)
    {
        queue_flare(&flares[i]);
    }
}

void sample_sun(void)
{
    FUNCTION_MARKER(0x8005EB2C, "1.EXE");
    if (!on_scr)
        return;
    PSX_RECT rect = {(sint16)sample.x, (sint16)(sample.y + (game_disp.active ? 256 : 0)), 4, 2};
    uint32 pix[4];
    StoreImage(&rect, pix);
    visible = (pix[0] >> 16 & pix[1] & pix[2] & 0x7EFE) == 0x7EFE;
}

void draw_sun(void)
{
    FUNCTION_MARKER(0x8005EBE4, "1.EXE");
    uint32 xy, z;
    if (map_objects.number == 1)
    {
        xy = 4096 | (uint32)(uint16)-1500 << 16;
        z = 0;
    }
    else if (map_objects.number == 3)
    {
        xy = (uint16)game_sine[1792] | (uint32)(uint16)-3175 << 16;
        z = game_sine[2816];
    }
    else
    {
        on_scr = 0;
        return;
    }
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, camera_view.view.words[i]);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(i + 5, 0);
    }
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    uint32 scr = xport_gte_read_data(14);
    uint32 x = scr & 65535, y = scr >> 16;
    on_scr = x - 2 < 317 && y - 1 < 239;
    if (!on_scr)
        return;
    sample = proj;
    proj = (SCREEN_POSITION){(uint16)x, (uint16)y};
    pos_flares(proj, (SCREEN_POSITION){(uint16)(320 - x), (uint16)(240 - y)});
    if (visible)
    {
        draw_flares();
        if (x >= 161)
            x = 320 - x;
        uint32 color = (x * 17) >> 6;
        queue_blended_tile(201, color | color << 8 | color << 16, 1, -160, -120, 320, 240);
    }
    queue_flare(&flares[0]);
}
