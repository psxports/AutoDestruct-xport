#include <stdlib.h>

#include "game_display.h"
#include "camera_view.h"

void init_spr(SCREEN_SPRITE *spr, uint32 flags, uint16 width, uint16 height, uint16 page, uint8 u, uint8 v, sint16 clut_x, sint16 clut_y)
{
    FUNCTION_MARKER(0x80041C9C, "1.EXE");
    *spr = (SCREEN_SPRITE){.color = 0x2E808080u, .clut = GetClut(clut_x, clut_y), .page = page | flags >> 17 & 0x1C0 | (flags & 0x30000000) >> 23, .width = width, .height = height, .u = u, .v = v, .pivot_x = (sint16)width >> 1, .pivot_y = (sint16)height >> 1, .scale_x = ONE, .scale_y = ONE};
}

void tint_spr(SCREEN_SPRITE *spr, uint32 color)
{
    FUNCTION_MARKER(0x80041D90, "1.EXE");
    spr->color = spr->color & 0xFF000000 | color & 0xFFFFFF;
}

void pos_spr(SCREEN_SPRITE *spr, sint16 x, sint16 y, uint32 rot)
{
    FUNCTION_MARKER(0x80041DB4, "1.EXE");
    spr->x = x;
    spr->y = y;
    spr->rot = rot;
}

void scale_spr(SCREEN_SPRITE *spr, sint16 pivot_x, sint16 pivot_y, sint16 sx, sint16 sy)
{
    FUNCTION_MARKER(0x80041DF8, "1.EXE");
    spr->pivot_x = pivot_x;
    spr->pivot_y = pivot_y;
    spr->scale_x = sx;
    spr->scale_y = sy;
}

static POLY_FT4 *spr_packet(void)
{
    check_packet_space(game_disp.cursor, sizeof(POLY_FT4));
    return (POLY_FT4 *)game_disp.cursor;
}

static void submit_spr(POLY_FT4 *poly, const SCREEN_SPRITE *spr, uint32 depth)
{
    if (depth >= 2048)
    {
        abort();
    }
    poly->rgbc.rgbc = spr->color;
    for (uint32 i = 0; i < 4; ++i)
    {
        poly->p[i].uv.u = (uint8)(spr->u + ((i & 1) ? spr->width : 0));
        poly->p[i].uv.v = (uint8)(spr->v + ((i & 2) ? spr->height : 0));
    }
    poly->p[0].attr = spr->clut;
    poly->p[1].attr = spr->page;
    setlen(poly, 9);
    AddPrim(game_disp.ordering + depth, poly);
    game_disp.cursor += sizeof(*poly);
}

uint32 queue_spr(const SCREEN_SPRITE *spr, uint32 depth)
{
    FUNCTION_MARKER(0x80020AB4, "1.EXE");
    POLY_FT4 *poly = spr_packet();
    for (uint32 i = 0; i < 4; ++i)
    {
        poly->p[i].xy.x = (sint16)(spr->x + 160 + ((i & 1) ? spr->width : 0));
        poly->p[i].xy.y = (sint16)(spr->y + 120 + ((i & 2) ? spr->height : 0));
    }
    submit_spr(poly, spr, depth);
    return 0;
}

uint32 queue_rotated_spr(const SCREEN_SPRITE *spr, uint32 depth)
{
    FUNCTION_MARKER(0x80020764, "1.EXE");
    POLY_FT4 *poly = spr_packet();
    GAME_ROTATION matrix = {0};
    make_roll_rot(spr->rot, &matrix);
    load_rot(&matrix);
    xport_gte_write_control(5, spr->x + 160);
    xport_gte_write_control(6, spr->y + 120);
    xport_gte_write_control(7, 0);
    sint16 left = (sint16)((-spr->pivot_x * spr->scale_x) >> 12);
    sint16 top = (sint16)((-spr->pivot_y * spr->scale_y) >> 12);
    sint16 right = (sint16)(((spr->width - spr->pivot_x) * spr->scale_x) >> 12);
    sint16 bottom = (sint16)(((spr->height - spr->pivot_y) * spr->scale_y) >> 12);
    const sint16 xs[4] = {left, right, left, right}, ys[4] = {top, top, bottom, bottom};
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(i * 2, (uint16)xs[i] | (uint32)(uint16)ys[i] << 16);
        xport_gte_write_data(i * 2 + 1, 0);
    }
    const uint32 commands[4] = {0x480012, 0x488012, 0x490012, 0x480012};
    for (uint32 i = 0; i < 4; ++i)
    {
        if (i == 3)
        {
            xport_gte_write_data(0, (uint16)right | (uint32)(uint16)bottom << 16);
            xport_gte_write_data(1, 0);
        }
        xport_gte_execute(commands[i]);
        poly->p[i].xy.x = (sint16)xport_gte_read_data(9);
        poly->p[i].xy.y = (sint16)xport_gte_read_data(10);
        xport_gte_read_data(11);
    }
    submit_spr(poly, spr, depth);
    return 0;
}
