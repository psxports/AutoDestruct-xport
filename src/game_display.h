#ifndef GAME_DISPLAY_H
#define GAME_DISPLAY_H

#include "xport.h"
#include "psx.h"

typedef struct
{
    DRAWENV draw;
    DISPENV disp;
    uint32 ordering[2048];
    uint8 *prims;
} VIDEO_PAGE;

typedef struct
{
    sint16 scale;
    sint16 proj;
    sint16 center_x;
    sint16 center_y;
    PSX_RECT clip;
} GAME_VIEWPORT;

typedef struct
{
    VIDEO_PAGE pages[2];
    GAME_VIEWPORT viewport;
    uint32 active;
    uint32 submitted;
    uint32 pending;
    uint32 *ordering;
    uint8 *cursor;
    uint32 used_bytes;
    uint32 peak_bytes;
    uint32 reserved_bytes;
} GAME_DISPLAY;

extern GAME_DISPLAY game_disp;

typedef struct
{
    uint32 color;
    uint16 clut, page, width, height;
    uint8 u, v;
    sint16 x, y, pivot_x, pivot_y, scale_x, scale_y;
    uint32 rot;
} SCREEN_SPRITE;

void init_spr(SCREEN_SPRITE *spr, uint32 flags, uint16 width, uint16 height, uint16 page, uint8 u, uint8 v, sint16 clut_x, sint16 clut_y);
void tint_spr(SCREEN_SPRITE *spr, uint32 color);
void pos_spr(SCREEN_SPRITE *spr, sint16 x, sint16 y, uint32 rot);
void scale_spr(SCREEN_SPRITE *spr, sint16 pivot_x, sint16 pivot_y, sint16 sx, sint16 sy);
uint32 queue_spr(const SCREEN_SPRITE *spr, uint32 depth);
uint32 queue_rotated_spr(const SCREEN_SPRITE *spr, uint32 depth);

void draw_scene(void);
void reset_proj(void);
void reset_viewport(void);
void select_inset_viewport(void);
void allocate_prim_buffers(uint32 selection);
void configure_video_pages(void);
void present_pending_game_page(void);
void check_packet_space(const uint8 *cursor, uint32 size);
sint32 configure_viewport(sint32 center_x, sint32 center_y, sint32 proj);
PSX_RECT cur_draw_clip(void);
uint32 queue_draw_area(uint32 *head, uint8 *address, const PSX_RECT *clip);

typedef struct
{
    uint32 color;
    uint16 remaining;
    uint16 depth;
    uint8 blend;
    uint8 rate;
    uint8 mode;
    uint8 complete;
} SCREEN_FADE;

extern SCREEN_FADE scr_fade;

uint32 start_scr_fade(uint32 depth, uint32 rate, uint32 mode);
uint32 update_scr_fade(void);
uint32 quick_fade_out(void);

uint8 *queue_fade_tile(uint8 *cursor);
void queue_blended_tile(uint32 depth, uint32 color, uint32 mode, sint16 x, sint16 y, sint16 width, sint16 height);
uint32 queue_background(uint32 depth, uint32 color);
uint32 present_frame(uint32 mode);

uint32 draw_menu_frame(uint32 x, uint32 y, uint32 width, uint32 height, uint32 depth);
uint32 draw_menu_gradient(uint32 depth, uint32 left, uint32 right, uint32 x, uint32 y, uint32 width, uint32 height);
#endif
