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
#include "draft_signatures.h"
#include <stdlib.h>

SCREEN_FADE screen_fade;

uint32 start_screen_fade(uint32 depth, uint32 rate, uint32 mode)
{
    FUNCTION_MARKER(0x800205C8, "1.EXE");
    screen_fade.mode = (uint8)mode;
    screen_fade.rate = (uint8)rate;
    screen_fade.depth = (uint16)depth;
    screen_fade.complete = 0;
    screen_fade.color = (mode & 1u) ? 0xFFFFFFu : 0u;
    screen_fade.blend = (sint32)mode < 2 ? 2u : 1u;
    screen_fade.remaining = 255;
    return 255u;
}

static uint32 step_screen_fade(uint32 direction)
{
    FUNCTION_MARKER(0x8002066C, "1.EXE");
    uint32 delta = screen_fade.rate * frame_ticks;
    screen_fade.remaining = (uint16)(screen_fade.remaining - delta);
    if ((sint16)screen_fade.remaining < 0)
    {
        screen_fade.color = direction == 0xFFFFFFFFu ? 0u : 0xFFFFFFu;
        if ((sint16)screen_fade.remaining >= (sint32)(0u - (delta << 1)))
            return 0;
        screen_fade.remaining = 0;
        if (screen_fade.mode == 1 || screen_fade.mode == 3)
            screen_fade.blend = 0;
        return 1;
    }

    uint32 color = screen_fade.color;
    uint32 amount = delta * direction;
    screen_fade.color = ((color & 0xFFu) + amount) | ((color & 0xFF00u) + (amount << 8)) |
        ((color & 0xFF0000u) + (amount << 16));
    return 0;
}

uint32 update_screen_fade(void)
{
    FUNCTION_MARKER(0x8002062C, "1.EXE");
    uint32 direction = (screen_fade.mode & 1u) ? 0xFFFFFFFFu : 1u;
    screen_fade.complete = (uint8)step_screen_fade(direction);
    return screen_fade.complete;
}

uint32 quick_fade_in(void)
{
    FUNCTION_MARKER(0x80035730, "1.EXE");
    return start_screen_fade(1, 32, 1);
}

uint32 quick_fade_out(void)
{
    FUNCTION_MARKER(0x80035758, "1.EXE");
    return start_screen_fade(1, 32, 0);
}

GAME_DISPLAY game_display;

_Static_assert(sizeof(DR_AREA) == 12, "draw area packet size");

void allocate_primitive_buffers(uint32 selection)
{
    FUNCTION_MARKER(0x80021144, "1.EXE");
    static const uint8 capacity_kib[] = {100, 190, 200, 190, 150, 100};
    if (selection >= 5)
        selection = 5;
    uint32 bytes = (uint32)capacity_kib[selection] << 10;
    if (!selection)
    {
        game_display.pages[0].primitives = clear_scene_workspace(bytes) + bytes;
        game_display.pages[1].primitives = clear_scene_workspace(bytes) + 2u * bytes;
    }
    else
    {
        game_display.pages[0].primitives = reserve_scene_space(bytes);
        game_display.pages[1].primitives = reserve_scene_space(bytes);
    }
}

enum { OT_TERMINATOR_LINK = 0x93C20 };

void configure_video_pages(void)
{
    static uint32 terminator[5] = {0x04FFFFFFu, 0, 0, 0, 0};
    if (!gpu_register_packet_range_at(terminator, sizeof(terminator), OT_TERMINATOR_LINK))
        abort();
    VIDEO_PAGE *first = &game_display.pages[0];
    VIDEO_PAGE *second = &game_display.pages[1];
    SetDefDispEnv(&first->display, 0, 256, 320, 240);
    SetDefDispEnv(&second->display, 0, 0, 320, 240);
    SetDefDrawEnv(&first->draw, 0, 0, 320, 240);
    SetDefDrawEnv(&second->draw, 0, 256, 320, 240);
    first->display.isinter = second->display.isinter = 0;
    first->display.isrgb24 = second->display.isrgb24 = 0;
    first->draw.tpage = second->draw.tpage = GetTPage(0, 0, 320, 0);
    first->draw.dtd = second->draw.dtd = 1;
    first->draw.isbg = second->draw.isbg = 0;
    first->draw.dfe = second->draw.dfe = 0;
    first->ordering = 0x800B68B4u;
    second->ordering = 0x800B88B4u;
    ClearOTagR((uint32 *)psx_addr(first->ordering, 8192u), 2048);
    ClearOTagR((uint32 *)psx_addr(second->ordering, 8192u), 2048);
    game_display.active = 0;
    game_display.ordering = first->ordering;
    game_display.cursor = first->primitives;
}

void flip_video_page(void)
{
    game_display.active = 1u - game_display.active;
    PutDrawEnv(&game_display.pages[game_display.active].draw);
    PutDispEnv(&game_display.pages[game_display.active].display);
}

void present_pending_game_page(void)
{
    if (game_display.pending == 1)
    {
        DrawSync(0);
        flip_video_page();
        game_display.pending = 0;
    }
}

void measure_primitive_usage(void)
{
    FUNCTION_MARKER(0x800202B0, "1.EXE");
    uint32 base = game_display.pages[game_display.active].primitives;
    game_display.used_bytes = game_display.cursor - base;
    if (game_display.peak_bytes + base < game_display.cursor)
        game_display.peak_bytes = game_display.used_bytes;
}

sint32 configure_viewport(sint32 center_x, sint32 center_y, sint32 projection)
{
    FUNCTION_MARKER(0x800212EC, "1.EXE");
    game_display.viewport = (GAME_VIEWPORT){4096, (sint16)projection, (sint16)center_x, (sint16)center_y, {0, 0, 320, 240}};
    return 240;
}

PSX_RECT current_draw_clip(void)
{
    DRAWENV draw;
    if (GetDrawEnv(&draw))
        return draw.clip;
    return (PSX_RECT){-1, -1, -1, -1};
}

uint32 queue_draw_area(uint32 slot, uint32 address, const PSX_RECT *clip)
{
    DR_AREA *packet = (DR_AREA *)psx_addr(address, sizeof(DR_AREA));
    uint32 *head = (uint32 *)psx_addr(slot, sizeof(uint32));
    SetDrawArea(packet, clip);
    AddPrim(head, packet);
    return *head;
}

static void queue_viewport_clip(PSX_RECT *original)
{
    FUNCTION_MARKER(0x800213F4, "1.EXE");
    PSX_RECT clip = game_display.viewport.clip;
    *original = current_draw_clip();
    clip.y = (sint16)(256 - original->y + clip.y);
    queue_draw_area(game_display.ordering + 1999u * 4u, game_display.cursor, &clip);
    game_display.cursor += (uint32)sizeof(DR_AREA);
}

static void queue_viewport_restore(PSX_RECT original)
{
    FUNCTION_MARKER(0x800214C8, "1.EXE");
    original.y ^= 256;
    queue_draw_area(game_display.ordering + 200u * 4u, game_display.cursor, &original);
    game_display.cursor += (uint32)sizeof(DR_AREA);
}

uint32 queue_viewport(void)
{
    FUNCTION_MARKER(0x80021368, "1.EXE");
    PSX_RECT original;
    const GAME_VIEWPORT *viewport = &game_display.viewport;
    SetGeomOffset(viewport->center_x, viewport->center_y);
    gte_write_h((uint16)viewport->projection);
    queue_viewport_clip(&original);
    queue_viewport_restore(original);
    return game_display.cursor;
}

void reset_projection(void)
{
    FUNCTION_MARKER(0x8002133C, "1.EXE");
    SetGeomOffset(160, 120);
    gte_write_h(125);
}

void reset_viewport(void)
{
    FUNCTION_MARKER(0x800390E4, "1.EXE");
    configure_viewport(160, 120, 125);
    reset_projection();
}

void select_inset_viewport(void)
{
    FUNCTION_MARKER(0x80033E90, "1.EXE");
    game_display.viewport = (GAME_VIEWPORT){2112, 66, 228, 161, {146, 97, 165, 129}};
}

_Static_assert(sizeof(TILE) == 16 && sizeof(DR_TPAGE) == 8, "tile packet layout");

static void fill_tile(TILE *tile, uint32 color, sint16 x, sint16 y, sint16 width, sint16 height)
{
    setTile(tile);
    tile->rgbc.rgbc = color | 0x60000000u;
    tile->p[0].xy = (uint32)(sint32)x + ((uint32)y << 16) + 0x007800A0u;
    tile->wh = (uint32)(sint32)width + ((uint32)height << 16);
}

static uint32 link_blended_tile(uint32 *slot, TILE *tile, uint32 cursor, uint32 mode)
{
    DR_TPAGE *page = (DR_TPAGE *)psx_addr(cursor + 16u, sizeof(DR_TPAGE));
    AddPrim(slot, tile);
    setlen(page, 1);
    AddPrim(slot, page);
    uint32 mask = (GetGraphType() == 1 || GetGraphType() == 2) ? 0x27FFu : 0x9FFu;
    page->code[0] = 0xE1000000u | ((mode << 5) & mask);
    return cursor + 24u;
}

uint32 queue_fade_tile(uint32 cursor)
{
    FUNCTION_MARKER(0x8001F868, "1.EXE");
    uint32 *slot = (uint32 *)psx_addr(game_display.ordering + 4u * screen_fade.depth, sizeof(uint32));
    TILE *tile = (TILE *)psx_addr(cursor, sizeof(TILE));
    fill_tile(tile, screen_fade.color | 0x03000000u, -160, -120, 320, 240);
    return link_blended_tile(slot, tile, cursor, screen_fade.blend);
}

uint32 queue_blended_tile(uint32 depth, uint32 color, uint32 mode, sint16 x, sint16 y, sint16 width, sint16 height)
{
    FUNCTION_MARKER(0x80020C60, "1.EXE");
    uint32 *slot = (uint32 *)psx_addr(game_display.ordering + 4u * depth, sizeof(uint32));
    TILE *tile = (TILE *)psx_addr(game_display.cursor, sizeof(TILE));
    fill_tile(tile, color | 0x03000000u, x, y, width, height);
    game_display.cursor = link_blended_tile(slot, tile, game_display.cursor, mode);
    return game_display.cursor;
}

uint32 queue_background(uint32 depth, uint32 color)
{
    FUNCTION_MARKER(0x80020D98, "1.EXE");
    uint32 *slot = (uint32 *)psx_addr(game_display.ordering + 4u * depth, sizeof(uint32));
    TILE *tile = (TILE *)psx_addr(game_display.cursor, sizeof(TILE));
    fill_tile(tile, color, -160, -120, 320, 240);
    AddPrim(slot, tile);
    game_display.cursor += (uint32)sizeof(TILE);
    return *slot;
}

static uint32 submit_previous_page(void)
{
    uint32 active = game_display.active;
    const VIDEO_PAGE *page = &game_display.pages[active];
    uint32 previous = game_display.pages[1u - active].ordering;
    game_display.ordering = page->ordering;
    game_display.cursor = page->primitives;
    uint32 *ordering = (uint32 *)psx_addr(page->ordering, 8192u);
    ClearOTagR(ordering, 2048);
    ordering[0] = OT_TERMINATOR_LINK;
    DrawOTag((uint32 *)psx_addr(previous + 8188u, sizeof(uint32)));
    return 0;
}

static uint32 idle_until_ready(void)
{
    FUNCTION_MARKER(0x800650C4u, "1.EXE");
    return 0;
}

typedef uint32 (*WAIT_TASK)(void);

static const WAIT_TASK wait_tasks[] = {
    process_deferred_free,
    process_collision_pair,
    scan_traffic_nodes,
    process_placement_hit,
    idle_until_ready
};

static void wait_for_drawing(void)
{
    FUNCTION_MARKER(0x800650CCu, "1.EXE");
    const WAIT_TASK *task = wait_tasks;
    while (DrawSync(1))
    {
        if ((*task)())
            ++task;
    }
}

static void wait_for_vblank(void)
{
    FUNCTION_MARKER(0x80065124u, "1.EXE");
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
    game_display.pending = 0;
    controller_update();
    switch ((sint16)mode)
    {
        case 2:
            game_display.submitted = game_display.active;
            queue_background(1998, 0);
            measure_primitive_usage();
            DrawSync(0);
            queue_viewport();
            game_display.pending = 1;
            VSync(0);
            submit_previous_page();
            break;
        case 1:
        {
            uint32 color = scene_clear_color();
            game_display.submitted = game_display.active;
            queue_background(1998, color & 0xFFFFFFu);
            measure_primitive_usage();
            wait_for_drawing();
            queue_viewport();
            sub_80059400();
            sub_8005EB2C();
            game_display.pending = 1;
            wait_for_vblank();
            submit_previous_page();
            if ((uint16)sound_mix.music_active)
                sub_80037864();
            else
                sub_800376D0();
            break;
        }
        case 0:
            game_display.submitted = game_display.active;
            queue_background(1998, 0);
            DrawSync(0);
            measure_primitive_usage();
            VSync(0);
            flip_video_page();
            return submit_previous_page();
    }
    return mode << 16;
}
