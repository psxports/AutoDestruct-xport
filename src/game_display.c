#include <stdlib.h>
#include <string.h>

#include "controller.h"
#include "sun.h"
#include "hud.h"
#include "xa_playback.h"
#include "actor_contacts.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "ambient_spawn.h"
#include "object_heap.h"
#include "placement_effect.h"
#include "scene_memory.h"
#include "game_display.h"
#include "game_time.h"
#include "psx.h"
#include "psx_gpu.h"

SCREEN_FADE scr_fade;

uint32 start_scr_fade(uint32 depth, uint32 rate, uint32 mode)
{
    FUNCTION_MARKER(0x800205C8, "1.EXE");
    scr_fade.mode = (uint8)mode;
    scr_fade.rate = (uint8)rate;
    scr_fade.depth = (uint16)depth;
    scr_fade.complete = 0;
    scr_fade.color = (mode & 1) ? 0xFFFFFF : 0;
    scr_fade.blend = (sint32)mode < 2 ? 2 : 1;
    scr_fade.remaining = 255;
    return 255;
}

static uint32 step_scr_fade(uint32 dir)
{
    FUNCTION_MARKER(0x8002066C, "1.EXE");
    uint32 delta = scr_fade.rate * frame_ticks;
    scr_fade.remaining = (uint16)(scr_fade.remaining - delta);
    if ((sint16)scr_fade.remaining < 0)
    {
        scr_fade.color = dir == 0xFFFFFFFF ? 0 : 0xFFFFFF;
        if ((sint16)scr_fade.remaining >= (sint32)(0 - (delta << 1)))
            return 0;
        scr_fade.remaining = 0;
        if (scr_fade.mode == 1 || scr_fade.mode == 3)
            scr_fade.blend = 0;
        return 1;
    }

    uint32 amount = delta * dir;
    scr_fade.color = (scr_fade.color & 0xFF) + amount | (scr_fade.color & 0xFF00) + (amount << 8) | (scr_fade.color & 0xFF0000) + (amount << 16);
    return 0;
}

uint32 update_scr_fade(void)
{
    FUNCTION_MARKER(0x8002062C, "1.EXE");
    scr_fade.complete = (uint8)step_scr_fade(((scr_fade.mode & 1) ? 0xFFFFFFFF : 1));
    return scr_fade.complete;
}

static uint32 quick_fade_in(void)
{
    FUNCTION_MARKER(0x80035730, "1.EXE");
    return start_scr_fade(1, 32, 1);
}

uint32 quick_fade_out(void)
{
    FUNCTION_MARKER(0x80035758, "1.EXE");
    return start_scr_fade(1, 32, 0);
}

GAME_DISPLAY game_disp;

enum
{
    PACKET_CAPACITY = 200 * 1024
};

static uint32 packets[2][PACKET_CAPACITY / sizeof(uint32)];

_Static_assert(sizeof(DR_AREA) == 12, "draw area packet size");

void allocate_prim_buffers(uint32 selection)
{
    FUNCTION_MARKER(0x80021144, "1.EXE");
    static const uint8 capacity_kib[] = {100, 190, 200, 190, 150, 100};
    if (selection >= 5)
        selection = 5;
    uint32 bytes = (uint32)capacity_kib[selection] << 10;
    for (uint32 i = 0; i < 2; ++i)
    {
        if (selection && !reserve_scene_space(bytes))
        {
            abort();
        }
        if (selection)
        {
            memset(packets[i], 0, bytes);
        }
    }
}

enum
{
    OT_TERMINATOR_LINK = 0x93C20
};

void configure_video_pages(void)
{
    static uint32 terminator[5] = {0x04FFFFFF, 0, 0, 0, 0};
    if (!gpu_register_packet_range_at(terminator, sizeof(terminator), OT_TERMINATOR_LINK))
        abort();
    for (uint32 i = 0; i < 2; ++i)
    {
        if (!gpu_register_packet_range(packets[i], sizeof packets[i]))
        {
            abort();
        }
        game_disp.pages[i].prims = (uint8 *)packets[i];
    }
    VIDEO_PAGE *page0 = &game_disp.pages[0];
    VIDEO_PAGE *page1 = &game_disp.pages[1];
    SetDefDispEnv(&page0->disp, 0, 256, 320, 240);
    SetDefDispEnv(&page1->disp, 0, 0, 320, 240);
    SetDefDrawEnv(&page0->draw, 0, 0, 320, 240);
    SetDefDrawEnv(&page1->draw, 0, 256, 320, 240);
    page0->disp.isinter = page1->disp.isinter = 0;
    page0->disp.isrgb24 = page1->disp.isrgb24 = 0;
    page0->draw.tpage = page1->draw.tpage = GetTPage(0, 0, 320, 0);
    page0->draw.dtd = page1->draw.dtd = 1;
    page0->draw.isbg = page1->draw.isbg = 0;
    page0->draw.dfe = page1->draw.dfe = 0;
    if (!gpu_register_packet_range_at(page0->ordering, sizeof page0->ordering, 0xB68B4) || !gpu_register_packet_range_at(page1->ordering, sizeof page1->ordering, 0xB88B4))
    {
        abort();
    }
    ClearOTagR(page0->ordering, 2048);
    ClearOTagR(page1->ordering, 2048);
    game_disp.active = 0;
    game_disp.ordering = page0->ordering;
    game_disp.cursor = page0->prims;
}

static void flip_video_page(void)
{
    game_disp.active = 1 - game_disp.active;
    PutDrawEnv(&game_disp.pages[game_disp.active].draw);
    PutDispEnv(&game_disp.pages[game_disp.active].disp);
}

void present_pending_game_page(void)
{
    if (game_disp.pending == 1)
    {
        DrawSync(0);
        flip_video_page();
        game_disp.pending = 0;
    }
}

void check_packet_space(const uint8 *cursor, uint32 size)
{
    const uint8 *base = game_disp.pages[game_disp.ordering == game_disp.pages[1].ordering].prims;
    if (size > PACKET_CAPACITY || (uintptr)cursor - (uintptr)base > PACKET_CAPACITY - size)
    {
        abort();
    }
}

static void measure_prim_usage(void)
{
    FUNCTION_MARKER(0x800202B0, "1.EXE");
    game_disp.used_bytes = (uint32)(game_disp.cursor - game_disp.pages[game_disp.ordering == game_disp.pages[1].ordering].prims);
    if (game_disp.peak_bytes < game_disp.used_bytes)
        game_disp.peak_bytes = game_disp.used_bytes;
}

sint32 configure_viewport(sint32 center_x, sint32 center_y, sint32 proj)
{
    FUNCTION_MARKER(0x800212EC, "1.EXE");
    game_disp.viewport = (GAME_VIEWPORT){
        4096, (sint16)proj, (sint16)center_x, (sint16)center_y, {0, 0, 320, 240}
    };
    return 240;
}

PSX_RECT cur_draw_clip(void)
{
    DRAWENV draw;
    if (GetDrawEnv(&draw))
        return draw.clip;
    return (PSX_RECT){-1, -1, -1, -1};
}

uint32 queue_draw_area(uint32 *head, uint8 *address, const PSX_RECT *clip)
{
    check_packet_space(address, 12);
    DR_AREA *packet = (DR_AREA *)address;
    SetDrawArea(packet, clip);
    AddPrim(head, packet);
    return *head;
}

static void queue_viewport_clip(PSX_RECT *original)
{
    FUNCTION_MARKER(0x800213F4, "1.EXE");
    PSX_RECT clip = game_disp.viewport.clip;
    *original = cur_draw_clip();
    clip.y = (sint16)(256 - original->y + clip.y);
    queue_draw_area(game_disp.ordering + 1999, game_disp.cursor, &clip);
    game_disp.cursor += (uint32)sizeof(DR_AREA);
}

static void queue_viewport_restore(PSX_RECT original)
{
    FUNCTION_MARKER(0x800214C8, "1.EXE");
    original.y ^= 256;
    queue_draw_area(game_disp.ordering + 200, game_disp.cursor, &original);
    game_disp.cursor += (uint32)sizeof(DR_AREA);
}

static void queue_viewport(void)
{
    FUNCTION_MARKER(0x80021368, "1.EXE");
    PSX_RECT original;
    const GAME_VIEWPORT *viewport = &game_disp.viewport;
    SetGeomOffset(viewport->center_x, viewport->center_y);
    gte_write_h(viewport->proj);
    queue_viewport_clip(&original);
    queue_viewport_restore(original);
}

void reset_proj(void)
{
    FUNCTION_MARKER(0x8002133C, "1.EXE");
    SetGeomOffset(160, 120);
    gte_write_h(125);
}

void reset_viewport(void)
{
    FUNCTION_MARKER(0x800390E4, "1.EXE");
    configure_viewport(160, 120, 125);
    reset_proj();
}

void select_inset_viewport(void)
{
    FUNCTION_MARKER(0x80033E90, "1.EXE");
    game_disp.viewport = (GAME_VIEWPORT){
        2112, 66, 228, 161, {146, 97, 165, 129}
    };
}

_Static_assert(sizeof(TILE) == 16 && sizeof(DR_TPAGE) == 8, "tile packet layout");

static void fill_tile(TILE *tile, uint32 color, sint16 x, sint16 y, sint16 width, sint16 height)
{
    setTile(tile);
    tile->rgbc.rgbc = color | 0x60000000;
    tile->p[0].xy = x + ((uint32)y << 16) + 0x007800A0;
    tile->wh = width + ((uint32)height << 16);
}

static uint8 *link_blended_tile(uint32 *slot, TILE *tile, uint8 *cursor, uint32 mode)
{
    DR_TPAGE *page = (DR_TPAGE *)(cursor + 16);
    AddPrim(slot, tile);
    setlen(page, 1);
    AddPrim(slot, page);
    uint32 mask = (GetGraphType() == 1 || GetGraphType() == 2) ? 0x27FF : 0x9FF;
    page->code[0] = 0xE1000000 | mode << 5 & mask;
    return cursor + 24;
}

uint8 *queue_fade_tile(uint8 *cursor)
{
    check_packet_space(cursor, 24);
    FUNCTION_MARKER(0x8001F868, "1.EXE");
    uint32 *slot = game_disp.ordering + scr_fade.depth;
    TILE *tile = (TILE *)cursor;
    fill_tile(tile, scr_fade.color | 0x03000000, -160, -120, 320, 240);
    return link_blended_tile(slot, tile, cursor, scr_fade.blend);
}

void queue_blended_tile(uint32 depth, uint32 color, uint32 mode, sint16 x, sint16 y, sint16 width, sint16 height)
{
    check_packet_space(game_disp.cursor, 24);
    FUNCTION_MARKER(0x80020C60, "1.EXE");
    uint32 *slot = game_disp.ordering + depth;
    TILE *tile = (TILE *)game_disp.cursor;
    fill_tile(tile, color | 0x03000000, x, y, width, height);
    game_disp.cursor = link_blended_tile(slot, tile, game_disp.cursor, mode);
}

uint32 queue_background(uint32 depth, uint32 color)
{
    check_packet_space(game_disp.cursor, 16);
    FUNCTION_MARKER(0x80020D98, "1.EXE");
    uint32 *slot = game_disp.ordering + depth;
    TILE *tile = (TILE *)game_disp.cursor;
    fill_tile(tile, color, -160, -120, 320, 240);
    AddPrim(slot, tile);
    game_disp.cursor += (uint32)sizeof(TILE);
    return *slot;
}

static uint32 submit_prev_page(void)
{
    uint32 active = game_disp.active;
    VIDEO_PAGE *page = &game_disp.pages[active];
    uint32 *prev = game_disp.pages[1 - active].ordering;
    game_disp.ordering = page->ordering;
    game_disp.cursor = page->prims;
    uint32 *ordering = page->ordering;
    ClearOTagR(ordering, 2048);
    ordering[0] = OT_TERMINATOR_LINK;
    DrawOTag(prev + 2047);
    return 0;
}

static uint32 idle_until_ready(void)
{
    FUNCTION_MARKER(0x800650C4, "1.EXE");
    return 0;
}

typedef uint32 (*WAIT_TASK)(void);

static const WAIT_TASK wait_tasks[] = {process_deferred_free, process_col_pair, scan_traffic_nodes, process_placement_hit, idle_until_ready};

static void wait_for_drawing(void)
{
    FUNCTION_MARKER(0x800650CC, "1.EXE");
    const WAIT_TASK *task = wait_tasks;
    while (DrawSync(1))
    {
        if ((*task)())
            ++task;
    }
}

static void wait_for_vblank(void)
{
    FUNCTION_MARKER(0x80065124, "1.EXE");
    const WAIT_TASK *task = wait_tasks;
    begin_vblank_wait(1);
    while (!poll_vblank())
    {
        if ((*task)())
            ++task;
    }
}

uint32 present_frame(uint32 mode)
{
    FUNCTION_MARKER(0x8001FF7C, "1.EXE");
    game_disp.pending = 0;
    pad_update();
    switch ((sint16)mode)
    {
        case 2:
            game_disp.submitted = game_disp.active;
            queue_background(1998, 0);
            measure_prim_usage();
            DrawSync(0);
            queue_viewport();
            game_disp.pending = 1;
            VSync(0);
            submit_prev_page();
            break;
        case 1:
        {
            uint32 color = scene_clear_color();
            game_disp.submitted = game_disp.active;
            queue_background(1998, color & 0xFFFFFF);
            measure_prim_usage();
            wait_for_drawing();
            queue_viewport();
            update_gauges();
            sample_sun();
            game_disp.pending = 1;
            wait_for_vblank();
            submit_prev_page();
            if (sound_mix.music_active)
                xa_update_music();
            else
                xa_update_speech();
            break;
        }
        case 0:
            game_disp.submitted = game_disp.active;
            queue_background(1998, 0);
            DrawSync(0);
            measure_prim_usage();
            VSync(0);
            flip_video_page();
            return submit_prev_page();
    }
    return mode << 16;
}

uint32 draw_menu_gradient(uint32 depth, uint32 left, uint32 right, uint32 x, uint32 y, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x80070C48, "1.EXE");
    if (depth >= 2048)
        abort();
    check_packet_space(game_disp.cursor, sizeof(POLY_G4));
    POLY_G4 *poly = (POLY_G4 *)game_disp.cursor;
    poly->p[0].rgbc.rgbc = poly->p[2].rgbc.rgbc = left;
    poly->p[1].rgbc.rgbc = poly->p[3].rgbc.rgbc = right;
    setPolyG4(poly);
    poly->p[0].xy.x = poly->p[2].xy.x = (sint16)x;
    poly->p[1].xy.x = poly->p[3].xy.x = (sint16)(x + width);
    poly->p[0].xy.y = poly->p[1].xy.y = (sint16)y;
    poly->p[2].xy.y = poly->p[3].xy.y = (sint16)(y + height);
    game_disp.cursor += sizeof(*poly);
    AddPrim(game_disp.ordering + depth, poly);
    return game_disp.ordering[depth];
}

static void draw_frame_line(uint32 depth, uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    FUNCTION_MARKER(0x80070CF4, "1.EXE");
    check_packet_space(game_disp.cursor, sizeof(LINE_F2));
    LINE_F2 *line = (LINE_F2 *)game_disp.cursor;
    line->rgbc.rgbc = 0x3F3F3F;
    setLineF2(line);
    setXY2(line, x0, y0, x1, y1);
    game_disp.cursor += sizeof(*line);
    AddPrim(game_disp.ordering + depth, line);
}

uint32 draw_menu_frame(uint32 x, uint32 y, uint32 width, uint32 height, uint32 depth)
{
    FUNCTION_MARKER(0x80070D6C, "1.EXE");
    if (depth >= 2048)
        abort();
    uint32 right = x + width + 2;
    uint32 bottom = y + height;
    draw_frame_line(depth, x + 1, y, right - 1, y);
    draw_frame_line(depth, x + 1, bottom, right - 1, bottom);
    draw_frame_line(depth, x, y + 1, right, y + 1);
    draw_frame_line(depth, x, y + 2, x, y + 2);
    draw_frame_line(depth, right, y + 2, right, y + 2);
    draw_frame_line(depth, x, bottom - 2, x, bottom - 2);
    draw_frame_line(depth, right, bottom - 2, right, bottom - 2);
    draw_frame_line(depth, x, bottom - 1, right, bottom - 1);
    draw_frame_line(depth, x - 1, y + 2, x - 1, bottom - 2);
    draw_frame_line(depth, right + 1, y + 2, right + 1, bottom - 2);
    queue_blended_tile(200, 0x3F3F3F, 2, (sint16)(x - 160), (sint16)(y - 119), (sint16)(width + 3), (sint16)(height - 1));
    return 0;
}
