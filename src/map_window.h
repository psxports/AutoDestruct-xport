#ifndef MAP_WINDOW_H
#define MAP_WINDOW_H

#include "camera_view.h"
#include "object_heap.h"

enum
{
    CELL_PLACEMENT_LIMIT = 63
};

typedef struct
{
    uint32 x, y, z;
    uint16 model;
    uint16 dir;
} VISIBLE_PLACEMENT;

typedef struct
{
    VISIBLE_PLACEMENT placement;
    uint32 prev;
} PLACEMENT_DRAW;

typedef struct
{
    uint32 last[4];
    uint32 count;
    PLACEMENT_DRAW draws[196 * CELL_PLACEMENT_LIMIT];
} PLACEMENT_FRAME;

extern PLACEMENT_FRAME placement_frame;

typedef struct
{
    uint16 count;
    sint16 tile;
    OBJECT_BLOCK *reservation;
    VISIBLE_PLACEMENT entries[CELL_PLACEMENT_LIMIT];
    uint32 effect_head;
} VISIBLE_CELL;

typedef struct
{
    VISIBLE_CELL cells[196];
    GAME_ROTATION dir[4];
    GAME_ROTATION proj;
    uint32 layer;
    uint32 requested_layer;
    uint32 x;
    uint32 z;
    uint32 column;
    uint32 row;
    uint32 view_x, view_y, view_z;
    uint32 last_x;
    uint32 last_y;
    uint32 last_z;
    uint32 detail;
    uint32 pending_detail;
    uint32 stationary_frames;
    uint32 fixed_detail;
} MAP_WINDOW;

extern MAP_WINDOW map_window;
extern const uint8 cell_visibility[196];

void initialize_placement_rots(void);
void reset_map_window(void);
void update_map_window(const WORLD_VECTOR *camera, uint32 fixed_detail);
void hide_map_placement(uint32 packed);

#endif
