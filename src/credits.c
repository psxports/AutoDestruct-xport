#include <stdlib.h>
#include <string.h>

#include "credit_audio.h"
#include "front_end.h"
#include "game_data.h"
#include "game_trig.h"
#include "psx.h"
#include "psx_gpu.h"
#include "psx_gte.h"

typedef struct
{
    uint16 pal[256];
    uint8 pix[4096], heights[4096];
} CREDIT_PORTRAIT;

typedef struct
{
    uint16 a, b, c;
} CREDIT_FACE;

typedef struct
{
    uint8 v, left, right;
} CREDIT_GLYPH;

#include "credit_assets.inc"

typedef struct
{
    DISPENV disp;
    DRAWENV draw;
    uint32 ordering[4096];
    POLY_G3 triangles[668];
    POLY_G4 surface[62 * 62];
    POLY_FT4 text[32][32], names[2], banner;
    TILE fade;
    LINE_G2 streaks[300];
    DR_MODE fade_mode, star_mode;
} CREDIT_PAGE;

typedef struct
{
    SVECTOR vertices[4096];
    RGBC colors[4096];
    uint32 img, row, frame, hold, ticks;
    sint32 phase, swing, travel, distance;
    SVECTOR model_angles;
    SVECTOR stars[300], star_angles;
    uint32 seed, stage, delay, end_ticks, fade, exiting;
    sint32 scroll, line;
} CREDITS;

static CREDIT_PAGE pages[2];
static CREDITS credits;

static void transform_credits(SVECTOR angle, VECTOR offset)
{
    MATRIX matrix;
    RotMatrix(&angle, &matrix);
    TransMatrix(&matrix, &offset);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

static void project_triangle(const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, XY *x, XY *y, XY *z)
{
    gte_ldv3(a, b, c);
    gte_rtpt();
    gte_stsxy3(x, y, z);
}

static void project_corner(const SVECTOR *vertex, XY *xy)
{
    gte_ldv0(vertex);
    gte_rtps();
    gte_stsxy(xy);
}

static void draw_credit_model(CREDIT_PAGE *page, const SVECTOR *vertices, const CREDIT_FACE *faces, uint32 count, int animated)
{
    FUNCTION_MARKER(0x801B8C28, "00.EXE");
    for (uint32 i = 0; i < count; ++i)
    {
        const CREDIT_FACE *face = &faces[i];
        POLY_G3 *poly = &page->triangles[i];
        setPolyG3(poly);
        setcode(poly, 0x32);
        POINT_C *p = poly->p;
        project_triangle(vertices + face->a, vertices + face->b, vertices + face->c, &p[0].xy, &p[1].xy, &p[2].xy);
        gte_nclip();
        if ((sint32)xport_gte_read_data(24) > 0)
            continue;
        uint32 depth;
        if (animated)
        {
            depth = 0;
            for (uint32 j = 0; j < 3; ++j)
            {
                uint32 z = xport_gte_read_data(17 + j);
                depth += z;
                p[j].rgbc.rgbc = 0x32000000 | (z >= 4096 ? 0 : 255 - z / 16);
            }
            depth /= 12;
            if (depth < 127)
                depth = 127;
        }
        else
        {
            gte_avsz3();
            gte_stotz(&depth);
            uint32 shade = (((sint32)depth - 700) / 4 ^ 255) - 57;
            p[0].rgbc.rgbc = p[1].rgbc.rgbc = p[2].rgbc.rgbc = 0x32000000 + (shade << 16);
        }
        if (depth < 4096)
            AddPrim(&page->ordering[depth], poly);
    }
    SetGeomOffset(256, 120);
}

static void animate_credit_model(CREDIT_PAGE *page)
{
    FUNCTION_MARKER(0x801B5C08, "00.EXE");
    if (credits.hold)
        --credits.hold;
    else if (++credits.ticks == 2)
    {
        credits.ticks = 0;
        credits.frame = (credits.frame + 1) % 30;
        if (credits.frame % 10 == 9)
            credits.hold = 115;
    }
    FUNCTION_MARKER(0x801B8FA4, "00.EXE");
    SetGeomOffset(448, 152);
    draw_credit_model(page, anim_frames[credits.frame], anim_faces, 558, 1);
}

static void portrait_row(uint32 row, uint32 img)
{
    FUNCTION_MARKER(0x801B6204, "00.EXE");
    const CREDIT_PORTRAIT *src = &portraits[img];
    const uint8 *h = src->heights;
    const uint8 *pix = src->pix;
    const uint16 *pal = src->pal;
    for (uint32 col = 0; col < 64; ++col)
    {
        uint32 i = 64 * row + col;
        sint32 height = (h[i] + h[64 * row + (col - 1 & 63)] + h[64 * row + (col + 1 & 63)] + h[i - 64 & 4095] + h[i + 64 & 4095]) / 3;
        uint16 color = pal[pix[i]];
        uint16 visible = 0;
        if (row < 62 && col < 62)
            visible = (uint16)(color + pal[pix[i + 1]] + pal[pix[i + 64]] + pal[pix[i + 65]]);
        credits.vertices[i] = (SVECTOR){(sint16)(32 * col - 1024), (sint16)(20 * row - 640), (sint16)(-height - height / 4), (sint16)visible};
        credits.colors[i] = (RGBC){.r = (color & 31) << 3, .g = color >> 2 & 248, .b = color >> 7 & 248, .code = 0x38};
    }
}

static void morph_portrait(void)
{
    FUNCTION_MARKER(0x801B7334, "00.EXE");
    portrait_row(credits.row, (credits.img + 1) % 11);
    if (++credits.row == 64)
    {
        credits.row = 0;
        if (++credits.img == 11)
        {
            credits.img = 0;
            credits.stage = 1;
        }
    }
}

static void draw_portrait(CREDIT_PAGE *page)
{
    for (uint32 y = 0; y < 62; ++y)
    {
        for (uint32 x = 0; x < 62; ++x)
        {
            uint32 i = 64 * y + x;
            const SVECTOR *v = credits.vertices + i;
            if (!v->pad)
                continue;
            POLY_G4 *poly = &page->surface[62 * y + x];
            POINT_C *p = poly->p;
            project_triangle(v, v + 1, v + 64, &p[0].xy, &p[1].xy, &p[2].xy);
            gte_avsz3();
            uint32 depth;
            gte_stotz(&depth);
            if (!depth || depth >= 3096)
                continue;
            project_corner(v + 65, &p[3].xy);
            setPolyG4(poly);
            p[0].rgbc = credits.colors[i];
            p[1].rgbc = credits.colors[i + 1];
            p[2].rgbc = credits.colors[i + 64];
            p[3].rgbc = credits.colors[i + 65];
            AddPrim(&page->ordering[1000 + depth], poly);
        }
    }
}

static void credit_spr(POLY_FT4 *poly, sint32 x, sint32 y, sint32 w, sint32 h, uint16 tex, uint16 clut, uint8 tint)
{
    setPolyFT4(poly);
    setcode(poly, 0x2e);
    setRGB0(poly, tint, tint, tint);
    setXY4(poly, x, y, x + w, y, x, y + h, x + w, y + h);
    poly->p[0].attr = clut;
    poly->p[1].attr = tex;
}

static void credit_portraits(CREDIT_PAGE *page)
{
    static const uint8 name_rows[11] = {0, 5, 9, 6, 3, 1, 7, 2, 8, 10, 4};
    if (credits.row)
        morph_portrait();
    sint32 phase = credits.phase, swing = credits.swing;
    SVECTOR tilt = {((game_sine[phase / 2 & 4095] * 25) >> 9) - 64, (game_sine[swing / 2 & 4095] * 75) >> 10, 0, 0};
    VECTOR offset = {(game_sine[phase / 4 & 4095] >> 4) - credits.distance, game_sine[swing / 4 & 4095] >> 3, ((game_sine[credits.travel] + 4096) >> 2) + 768, 0};
    credits.model_angles.vy += 16;
    VECTOR model = {credits.distance >> 2, 0, 1152, 0};
    credits.phase += 96;
    credits.swing -= 35;
    if (!credits.row)
    {
        credits.travel = credits.travel + 12 & 4095;
        if (credits.travel >= 1019 && credits.travel <= 1030)
            credits.row = 1;
    }
    if (credits.img == 10 && credits.travel < 1024)
        credits.distance += 30;
    if (!credits.img && credits.distance)
        credits.distance -= 40;
    transform_credits(credits.model_angles, model);
    animate_credit_model(page);
    transform_credits(tilt, offset);
    draw_portrait(page);
    for (uint32 i = 0; i < 2; ++i)
    {
        POLY_FT4 *poly = &page->names[i];
        uint32 v = name_rows[(credits.img + i) % 11] * 32;
        uint8 tint = (uint8)(i ? 2 * credits.row : 128 - 2 * credits.row);
        credit_spr(poly, 384 + (credits.distance >> 2), 200, 128, 32, GetTPage(0, 1, 512, v & 256), GetClut(512, 500), tint);
        setUV4(poly, 0, v, 128, v, 0, v + 31, 128, v + 31);
        AddPrim(&page->ordering[100], poly);
    }
}

static void scroll_credits(CREDIT_PAGE *page)
{
    FUNCTION_MARKER(0x801B9D48, "00.EXE");
    credits.scroll += 2;
    if (credits.scroll >= 100)
    {
        credits.scroll -= 100;
        ++credits.line;
        if (credits.line == (sint32)(sizeof credit_lines / sizeof credit_lines[0]))
            credits.stage = 2;
    }
    transform_credits((SVECTOR){3456, 0, 0, 0}, (VECTOR){0, -300, 1792, 0});
    for (sint32 row = 0; row < 32; ++row)
    {
        sint32 line = credits.line - 33 + row;
        if (line < 0)
            continue;
        const char *text = credit_lines[line];
        sint16 x = (sint16)(-47 * (sint32)strlen(text));
        sint16 y = (sint16)(100 * row - 1600 - credits.scroll);
        for (sint32 col = 0; text[col]; ++col, x += 94)
        {
            if (text[col] == ' ')
                continue;
            const CREDIT_GLYPH *glyph = &credit_glyphs[(uint8)text[col]];
            POLY_FT4 *poly = &page->text[row][col];
            setPolyFT4(poly);
            setcode(poly, 0x2e);
            setRGB0(poly, 4 * row, 4 * row, 0);
            poly->p[0].attr = GetClut(768, 254);
            poly->p[1].attr = GetTPage(0, 1, 768, 0);
            uint8 u = glyph->left - 8, right = glyph->right - 8, v = glyph->v;
            setUV4(poly, u, v, right, v, u, v + 26, right, v + 26);
            SVECTOR a = {x, y, 0, 0}, b = {x + 94, y, 0, 0}, c = {x, y + 100, 0, 0}, d = {x + 94, y + 100, 0, 0};
            project_triangle(&a, &b, &c, &poly->p[0].xy, &poly->p[1].xy, &poly->p[2].xy);
            project_corner(&d, &poly->p[3].xy);
            AddPrim(&page->ordering[200], poly);
        }
    }
}

static void credit_title(CREDIT_PAGE *page)
{
    sint32 distance = credits.distance;
    SVECTOR rot = {3072, 2048, (sint16)(2048 - credits.phase / 4), 0};
    credits.phase += 96;
    int ending = credits.stage == 2;
    if (!ending)
    {
        credits.swing = 0;
        if (distance)
            credits.distance -= 20;
        scroll_credits(page);
    }
    else if (distance != 4000)
        credits.distance += 20;
    FUNCTION_MARKER(0x801B8D90, "00.EXE");
    transform_credits(rot, (VECTOR){distance, 0, 4096, 0});
    SetGeomOffset(400, 40);
    draw_credit_model(page, scroll_vertices, scroll_faces, 668, 0);
    if (ending)
    {
        POLY_FT4 *poly = &page->banner;
        credit_spr(poly, 128, 64, 255, 127, GetTPage(1, 1, 768, 256), GetClut(768, 500), (uint8)credits.swing);
        setUV4(poly, 0, 0, 255, 0, 0, 127, 255, 127);
        if (credits.swing != 128)
            credits.swing += 8;
        AddPrim(&page->ordering[100], poly);
        if (++credits.end_ticks > 1200)
            credits.exiting = 1;
    }
}

static uint32 star_random(void)
{
    credits.seed = credits.seed * 69069 + 1;
    return credits.seed;
}

static void initialize_stars(void)
{
    FUNCTION_MARKER(0x801B9340, "00.EXE");
    credits.seed = 0x3A5F41;
    credits.star_angles.vx = 1024;
    for (uint32 i = 0; i < 300; ++i)
    {
        SVECTOR *star = &credits.stars[i];
        star->vx = (sint16)(star_random() % 12000 - 6000);
        star->vy = (sint16)(star_random() % 12000 - 6000);
        star->vz = (sint16)(star_random() % 12000 - 6000);
        star->pad = (sint16)(star_random() % 30 + 30);
    }
}

static void draw_stars(CREDIT_PAGE *page, uint32 ticks)
{
    FUNCTION_MARKER(0x801B961C, "00.EXE");
    static const uint32 colors[] = {0x010101, 0x000101, 0x010001, 0x000101, 0x010100, 0x000100, 0x010000};
    credits.star_angles.vx += 2;
    credits.star_angles.vy += 4;
    credits.star_angles.vz -= 3;
    transform_credits(credits.star_angles, (VECTOR){0, 0, 4096, 0});
    gte_write_h(128);
    for (uint32 i = 0; i < 300; ++i)
    {
        SVECTOR *star = &credits.stars[i];
        SVECTOR tail = *star;
        tail.vy -= 150;
        LINE_G2 *line = &page->streaks[i];
        XY origin;
        project_triangle(&(SVECTOR){0}, star, &tail, &origin, &line->p[0].xy, &line->p[1].xy);
        star->vy = (sint16)(star->vy + ticks * star->pad);
        if (star->vy > 8000)
        {
            star->vy -= 16000;
            star->pad = (sint16)(star_random() % 30 + 30);
        }
        sint32 z = (sint32)xport_gte_read_data(19) >> 2;
        if (z <= 256 || z >= 4096)
            continue;
        sint32 intensity = 125 - ((z - 256) >> 4);
        if (intensity < 0)
            intensity = 0;
        setlen(line, 4);
        line->p[0].rgbc.rgbc = (page == pages ? 0x50000000 : 0x52000000) + colors[i % 7] * intensity;
        line->p[1].rgbc.rgbc = 0;
        AddPrim(&page->ordering[4000], line);
    }
    setDrawMode1(&page->star_mode, 0, 1, 0x60);
    AddPrim(&page->ordering[3999], &page->star_mode);
    gte_write_h(256);
}

static void credit_input(void)
{
    FUNCTION_MARKER(0x801BB568, "00.EXE");
    if (PadRead(0) & 0x840)
    {
        if (!credits.delay)
        {
            credits.delay = 30;
            if (credits.stage == 2)
                credits.exiting = 1;
            else if (++credits.stage == 1)
                credits.distance = 3600;
        }
    }
    else if (credits.delay)
        --credits.delay;
}

static void fade_credits(CREDIT_PAGE *page)
{
    TILE *tile = &page->fade;
    setlen(tile, 3);
    setcode(tile, 0x62);
    setRGB0(tile, credits.fade, credits.fade, credits.fade);
    tile->w = 512;
    tile->h = 256;
    setDrawMode1(&page->fade_mode, 0, 1, 0x40);
    AddPrim(&page->ordering[99], tile);
    AddPrim(&page->ordering[99], &page->fade_mode);
}

static void clear_credits(void)
{
    FUNCTION_MARKER(0x801B5CF8, "00.EXE");
    PSX_RECT rect = {0, 0, 1024, 512};
    DrawSync(0);
    VSync(0);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    VSync(0);
}

static void credit_img(PSX_RECT img_rect, const uint32 *pix, PSX_RECT pal_rect, const uint32 *colors)
{
    FUNCTION_MARKER(0x801B5A14, "00.EXE");
    DrawSync(0);
    LoadImagePSX(&img_rect, (uint32 *)pix);
    DrawSync(0);
    LoadImagePSX(&pal_rect, (uint32 *)colors);
    DrawSync(0);
}

static void initialize_credits(void)
{
    FUNCTION_MARKER(0x801B6698, "00.EXE");
    ResetCallback();
    ResetGraph(0);
    credit_audio_start();
    InitGeom();
    SetGeomOffset(256, 120);
    gte_write_h(256);
    SetGraphDebug(0);
    credits = (CREDITS){
        .travel = 0x406, .distance = 3600, .model_angles = {2048, 0, 1024, 0},
                .scroll = 98
    };
    for (uint32 i = 0; i < 2; ++i)
    {
        CREDIT_PAGE *page = &pages[i];
        if (!gpu_register_packet_range(page, sizeof *page))
            abort();
        SetDefDispEnv(&page->disp, 0, 256 - i * 256, 512, 256);
        SetDefDrawEnv(&page->draw, 0, i * 256, 512, 256);
        page->draw.dtd = 1;
        page->draw.dfe = 0;
        page->draw.isbg = 1;
        page->draw.r0 = page->draw.g0 = page->draw.b0 = 0;
        page->draw.tpage = GetTPage(0, 1, 0, 0);
        ClearOTagR(page->ordering, 4096);
    }
    clear_credits();
    credit_img((PSX_RECT){768, 256, 128, 128}, end_title_pix, (PSX_RECT){768, 500, 256, 1}, end_title_pal);
    credit_img((PSX_RECT){768, 0, 64, 256}, credit_font_pix, (PSX_RECT){768, 254, 16, 1}, credit_font_pal);
    credit_img((PSX_RECT){512, 0, 32, 512}, name_strip_pix, (PSX_RECT){512, 500, 16, 1}, name_strip_pal);
    for (uint32 i = 0; i < 64; ++i)
    {
        portrait_row(i, 0);
    }
    initialize_stars();
}

static uint32 active_page, pending_page, elapsed;

static sint32 credit_vblank(void)
{
    FUNCTION_MARKER(0x801B5960, "00.EXE");
    if (pending_page)
    {
        PutDispEnv(&pages[active_page].disp);
        PutDrawEnv(&pages[active_page].draw);
        pending_page = 0;
    }
    ++elapsed;
    credit_audio_tick();
    return 0;
}

static sint32 open_credit_event(void)
{
    FUNCTION_MARKER(0x801B599C, "00.EXE");
    xport_bios_enter_critical();
    sint32 event = OpenEvent(0xF2000003, 2, 0x1000, credit_vblank);
    EnableEvent(event);
    SetRCnt(0xF2000003, 1, 0x1000);
    StartRCnt(0xF2000003);
    xport_bios_exit_critical();
    return event;
}

static void play_credits(void)
{
    FUNCTION_MARKER(0x801B744C, "00.EXE");
    SetDispMask(1);
    for (;;)
    {
        DrawSync(0);
        CREDIT_PAGE *page = &pages[1 - active_page];
        ClearOTagR(page->ordering, 4096);
        pending_page = 1;
        VSync(0);
        uint32 ticks = elapsed;
        elapsed = 0;
        pending_page = 0;
        DrawOTag(pages[active_page].ordering + 4095);
        active_page = 1 - active_page;
        if (!credits.stage)
            credit_portraits(page);
        else
            credit_title(page);
        credit_input();
        int done = credits.fade == 240;
        if (credits.exiting)
        {
            fade_credits(page);
            if (!done)
                credits.fade += 8;
        }
        draw_stars(page, ticks);
        credit_audio_volume((sint16)(0x3000 - 48 * credits.fade));
        if (done)
            break;
    }
    credit_audio_stop();
    VSync(0);
    SetDispMask(0);
}

static void show_return_banner(void)
{
    clear_credits();
    static uint32 loading[16928 / 4];
    const char *path = "\\TIM\\LOADING.TIM;1";
    if (game_file_size(path) != sizeof loading)
        abort();
    read_game_file(path, loading, sizeof loading);
    credit_img((PSX_RECT){896, 0, 128, 64}, loading + 136, (PSX_RECT){896, 64, 256, 1}, loading + 5);
    POLY_FT4 *poly = &pages[0].banner;
    credit_spr(poly, 32, 88, 255, 64, GetTPage(1, 1, 896, 0), GetClut(896, 64), 128);
    setUV4(poly, 0, 0, 255, 0, 0, 64, 255, 64);
    for (sint32 i = 0; i < 2; ++i)
    {
        CREDIT_PAGE *page = &pages[i];
        SetDefDispEnv(&page->disp, 0, 256 - i * 256, 320, 256);
        SetDefDrawEnv(&page->draw, 0, i * 256, 320, 256);
        DrawSync(0);
        VSync(0);
        PutDispEnv(&page->disp);
        PutDrawEnv(&page->draw);
        DrawPrim(poly);
    }
    DrawSync(0);
    SetDispMask(1);
}

void run_credits(void)
{
    FUNCTION_MARKER(0x801B5D7C, "00.EXE");
    active_page = pending_page = elapsed = 0;
    initialize_credits();
    sint32 event = open_credit_event();
    play_credits();
    xport_bios_enter_critical();
    DisableEvent(event);
    CloseEvent(event);
    xport_bios_exit_critical();
    show_return_banner();
    ResetCallback();
    SpuInit();
    ResetGraph(3);
    SetGraphDebug(0);
}
