#include <string.h>

#include "sprite_effects.h"
#include "placement_effect.h"
#include "map_objects.h"
#include "psx.h"

static WORLD_VECTOR hits[8];
static uint32 next_hit;

void reset_placement_hits(void)
{
    memset(hits, 0, sizeof(hits));
    next_hit = 0;
}

void queue_placement_hit(uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x8006DF90, "1.EXE");
    hits[next_hit] = (WORLD_VECTOR){x, y, z};
    next_hit = next_hit + 1 & 7;
}

static uint32 within_hit_range(const WORLD_VECTOR *hit, const WORLD_VECTOR *probe)
{
    FUNCTION_MARKER(0x8006DFF8, "1.EXE");
    uint32 dx = probe->ux - hit->ux;
    if ((sint32)dx < 0)
        dx = 0 - dx;
    uint32 dy = probe->uy - hit->uy;
    if ((sint32)dy < 0)
        dy = 0 - dy;
    uint32 dz = probe->uz - hit->uz;
    if ((sint32)dz < 0)
        dz = 0 - dz;
    return (sint32)dx < 512 && (sint32)dz < 512 && (sint32)dy < 1024;
}

uint32 process_placement_hit(void)
{
    FUNCTION_MARKER(0x8006E06C, "1.EXE");
    uint32 slot = 0;
    while (slot < 8 && !hits[slot].ux)
    {
        ++slot;
    }
    if (slot == 8)
        return 1;
    WORLD_VECTOR *point = &hits[slot];
    uint32 cell = (point->x >> 12) + 80 * (point->z >> 12);
    uint32 list_start = map_cell_at(cell)->placements[0];
    uint32 count = list_start ? placement_list_count(list_start) : 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint16 *rec = &map_objects.lists[list_start + i];
        if (*rec == REMOVED_PLACEMENT)
            continue;
        const MAP_PLACEMENT *data = &map_objects.recs[*rec];
        for (const uint16 *type = map_objects.removable_types; *type != 0xFFFFu; ++type)
        {
            if (*type != data->type)
                continue;
            WORLD_VECTOR pos = {(point->ux & 0xFFFFF000) + (data->x_flags & 0xFFFu), 0u - data->height, (point->uz & 0xFFFFF000) + (data->z_flags & 0xFFFu)};
            if (within_hit_range(point, &pos))
            {
                spr_start_placement_fire(&pos, cell << 16 | i);
                *rec |= REMOVED_PLACEMENT;
            }
        }
    }
    point->ux = 0;
    return 0;
}
