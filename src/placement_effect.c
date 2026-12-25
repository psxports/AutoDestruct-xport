#include "sprite_effects.h"
#include "placement_effect.h"
#include "map_objects.h"
#include "psx.h"
#include <string.h>

typedef struct
{
    uint32 x, y, z;
} HIT_POINT;

static HIT_POINT hits[8];
static uint32 next_hit;

void reset_placement_hits(void)
{
    memset(hits, 0, sizeof(hits));
    next_hit = 0;
}

void queue_placement_hit(uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x8006DF90u, "1.EXE");
    hits[next_hit] = (HIT_POINT){x, y, z};
    next_hit = (next_hit + 1u) & 7u;
}

static uint32 within_hit_range(const HIT_POINT *first, const HIT_POINT *second)
{
    FUNCTION_MARKER(0x8006DFF8u, "1.EXE");
    uint32 dx = second->x - first->x;
    if ((sint32)dx < 0)
        dx = 0u - dx;
    uint32 dy = second->y - first->y;
    if ((sint32)dy < 0)
        dy = 0u - dy;
    uint32 dz = second->z - first->z;
    if ((sint32)dz < 0)
        dz = 0u - dz;
    return (sint32)dx < 512 && (sint32)dz < 512 && (sint32)dy < 1024;
}


uint32 process_placement_hit(void)
{
    FUNCTION_MARKER(0x8006E06Cu, "1.EXE");
    uint32 slot = 0;
    while (slot < 8 && !hits[slot].x)
    {
        ++slot;
    }
    if (slot == 8)
        return 1;
    HIT_POINT *point = &hits[slot];
    uint32 cell = (uint32)((sint32)point->x >> 12) + 80u * (uint32)((sint32)point->z >> 12);
    uint32 first = map_cell_at(cell)->placements[0];
    uint32 count = first ? placement_list_count(first) : 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint16 *record = &map_objects.lists[first + i];
        if (*record == REMOVED_PLACEMENT)
            continue;
        const MAP_PLACEMENT *data = &map_objects.records[*record];
        for (const uint16 *type = map_objects.removable_types; *type != 0xFFFFu; ++type)
        {
            if (*type != data->type)
                continue;
            HIT_POINT position = {
                (point->x & 0xFFFFF000u) + (data->x_flags & 0xFFFu),
                0u - data->height,
                (point->z & 0xFFFFF000u) + (data->z_flags & 0xFFFu)
            };
            if (within_hit_range(point, &position))
            {
                uint32 pos[3] = {position.x, position.y, position.z};
                sprite_start_placement_fire(pos, (cell << 16) | i);
                *record |= REMOVED_PLACEMENT;
            }
        }
    }
    point->x = 0;
    return 0;
}
