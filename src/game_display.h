#ifndef AD_GAME_DISPLAY_H
#define AD_GAME_DISPLAY_H

#include "xport.h"
#include "psx.h"

typedef struct
{
    DRAWENV draw;
    DISPENV display;
    uint32 ordering;
    uint32 primitives;
} VIDEO_PAGE;

typedef struct
{
    sint16 scale;
    sint16 projection;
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
    uint32 ordering;
    uint32 cursor;
    uint32 used_bytes;
    uint32 peak_bytes;
    uint32 reserved_bytes;
} GAME_DISPLAY;

extern GAME_DISPLAY game_display;

void draw_scene(void);
void reset_projection(void);
void reset_viewport(void);
void select_inset_viewport(void);
void allocate_primitive_buffers(uint32 selection);
void configure_video_pages(void);
void flip_video_page(void);
void present_pending_game_page(void);
void measure_primitive_usage(void);
sint32 configure_viewport(sint32 center_x, sint32 center_y, sint32 projection);
uint32 queue_viewport(void);
PSX_RECT current_draw_clip(void);
uint32 queue_draw_area(uint32 slot, uint32 address, const PSX_RECT *clip);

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

extern SCREEN_FADE screen_fade;

uint32 start_screen_fade(uint32 depth, uint32 rate, uint32 mode);
uint32 update_screen_fade(void);
uint32 quick_fade_in(void);
uint32 quick_fade_out(void);

uint32 queue_fade_tile(uint32 cursor);
uint32 queue_blended_tile(uint32 depth, uint32 color, uint32 mode, sint16 x, sint16 y, sint16 width, sint16 height);
uint32 queue_background(uint32 depth, uint32 color);
uint32 present_frame(uint32 mode);

#endif
