#include <stdlib.h>
#include <string.h>

#include "road_network.h"
#include "map_objects.h"

MAP_OBJECTS map_objects;

_Static_assert(sizeof(MAP_PLACEMENT) == 8, "map placement record size");

_Static_assert(sizeof(MAP_CELL) == 8, "map cell size");
_Static_assert(sizeof(TERRAIN_BAND) == 6, "terrain band size");

MAP_CELL *map_cell_at(uint32 idx)
{
    XASSERT(idx < 6400 && map_objects.cells);
    if (idx >= 6400 || !map_objects.cells)
        abort();
    return &map_objects.cells[idx];
}

const TERRAIN_BAND *first_terrain_band(uint32 cell)
{
    return &map_objects.bands[map_cell_at(cell)->first_band_word / 3];
}

const TERRAIN_BAND *select_terrain_band(const TERRAIN_BAND *band, uint32 height)
{
    while (!(band->height_flags & 0x8000) && (sint32)height < 2 * (band->height_flags & 0x7FFF))
    {
        ++band;
    }
    return band;
}

uint32 placement_list_count(uint32 list_start)
{
    if (!list_start || list_start > map_objects.list_words)
        abort();
    uint32 count = map_objects.lists[list_start - 1];
    if (count > map_objects.list_words - list_start)
        abort();
    return count;
}

_Static_assert(sizeof(MAP_MARKER) == 8, "map marker size");

_Static_assert(sizeof(MAP_EFFECT) == 12, "map effect size");

MAP_EFFECT *map_effect(uint32 id)
{
    if (!id || id > map_objects.effect_count)
        abort();
    return &map_objects.effects[id - 1];
}

uint32 map_effect_id(const MAP_EFFECT *effect)
{
    return (uint32)(effect - map_objects.effects) + 1u;
}

void disable_map_effect(uint32 id)
{
    FUNCTION_MARKER(0x800652C0, "1.EXE");
    MAP_EFFECT *effect = map_effect(id);
    if (!(effect->pos & 0x80000000))
    {
        if (map_objects.disabled_count >= map_objects.effect_count)
            abort();
        map_objects.disabled_ids[map_objects.disabled_count++] = (uint16)id;
        effect->pos |= 0x80000000;
    }
}

void restore_map_effects(void)
{
    FUNCTION_MARKER(0x8006525C, "1.EXE");
    while (map_objects.disabled_count)
    {
        uint32 id = map_objects.disabled_ids[--map_objects.disabled_count];
        map_effect(id)->pos &= 0x7FFFFFFF;
    }
}

uint16 map_effect_model(uint32 idx)
{
    if (idx >= map_objects.effect_model_count)
        abort();
    return map_objects.effect_models[idx];
}

uint32 map_probe_enabled(sint32 cell)
{
    XASSERT((uint32)cell < 6400u);
    if ((uint32)cell >= 6400)
        abort();
    return map_objects.probe_mask[(uint32)cell >> 3] >> (cell & 7) & 1u;
}

_Static_assert(sizeof(TERRAIN_WALL) == 20, "terrain wall size");
_Static_assert(sizeof(TERRAIN_SURFACE) == 28, "terrain surface size");

static void validate_polygon_list(const uint16 *list, uint32 words, uint32 idx, uint32 count)
{
    if (idx == 0xFFFF)
        return;
    while (idx < words)
    {
        uint16 id = list[idx++];
        if ((id & 0x7FFFu) >= count)
            abort();
        if (id & 0x8000)
            return;
    }
    abort();
}

void bind_map_objects(void *section, uint32 bytes, uint32 res)
{
    uint32 offsets[16];
    uint8 *data = section;
    if (!data || ((uintptr)data & 3u) || bytes < sizeof(offsets))
        abort();
    memcpy(offsets, data, sizeof(offsets));
    uint32 prev = sizeof(offsets);
    for (uint32 i = 0; i < 16; ++i)
    {
        if (offsets[i] < prev || offsets[i] > bytes || (offsets[i] & 1))
            abort();
        prev = offsets[i];
    }

    uint32 rec_bytes = offsets[3] - offsets[2];
    if (rec_bytes % sizeof(MAP_PLACEMENT) || offsets[1] - offsets[0] != 6400u * sizeof(MAP_CELL))
        abort();
    if (offsets[5] - offsets[4] != 4 || bytes - offsets[15] < 800)
        abort();
    uint32 number;
    memcpy(&number, data + offsets[4], sizeof(number));
    if (number < 1 || number > 4)
        abort();
    bind_roads(data + offsets[10], offsets[11] - offsets[10]);
    uint32 effect_bytes = offsets[12] - offsets[11];
    if (effect_bytes % 12 || effect_bytes / 12 > 4095)
        abort();
    if (offsets[11] & 3)
        abort();
    map_objects.effects = (MAP_EFFECT *)(data + offsets[11]);
    map_objects.effect_count = effect_bytes / sizeof(MAP_EFFECT);
    if (offsets[4] & 3)
        abort();
    map_objects.map_number = (const uint32 *)(data + offsets[4]);
    map_objects.impact_pitch_base = res + offsets[3];
    map_objects.effect_models = (const uint16 *)(data + offsets[12]);
    map_objects.effect_model_count = (offsets[13] - offsets[12]) / 2;
    map_objects.probe_mask = data + offsets[15];
    map_objects.markers = (const MAP_MARKER *)(data + offsets[13]);
    uint32 cursor = offsets[13];
    while (offsets[14] - cursor >= 2)
    {
        sint16 kind;
        memcpy(&kind, data + cursor, sizeof(kind));
        if (kind == -1)
            break;
        if (offsets[14] - cursor < sizeof(MAP_MARKER))
            abort();
        cursor += sizeof(MAP_MARKER);
    }
    if (cursor == offsets[14])
        abort();
    map_objects.marker_count = (cursor - offsets[13]) / sizeof(MAP_MARKER);
    if (number != 4 && !map_objects.marker_count)
        abort();

    uint32 wall_bytes = offsets[6] - offsets[5];
    uint32 surface_bytes = offsets[4] - offsets[3];
    if (wall_bytes % sizeof(TERRAIN_WALL) || surface_bytes % sizeof(TERRAIN_SURFACE))
        abort();
    map_objects.walls = (const TERRAIN_WALL *)(data + offsets[5]);
    map_objects.surfaces = (const TERRAIN_SURFACE *)(data + offsets[3]);
    map_objects.wall_lists = (const uint16 *)(data + offsets[7]);
    map_objects.surface_lists = (const uint16 *)(data + offsets[8]);
    map_objects.cells = (MAP_CELL *)(data + offsets[0]);
    map_objects.bands = (const TERRAIN_BAND *)(data + offsets[1]);
    uint32 band_count = (offsets[2] - offsets[1]) / sizeof(TERRAIN_BAND);
    map_objects.recs = (const MAP_PLACEMENT *)(data + offsets[2]);
    map_objects.rec_count = rec_bytes / sizeof(MAP_PLACEMENT);
    map_objects.lists = (uint16 *)(data + offsets[6]);
    map_objects.list_words = (offsets[7] - offsets[6]) / 2;
    map_objects.removable_types = (const uint16 *)(data + offsets[9]);
    map_objects.spawn_types = (const uint16 *)(data + offsets[14]);

    for (uint32 i = 0; i < 2; ++i)
    {
        uint32 slot = i ? 14 : 9;
        const uint16 *types = i ? map_objects.spawn_types : map_objects.removable_types;
        uint32 len = (offsets[slot + 1] - offsets[slot]) / 2;
        uint32 j = 0;
        while (j < len && types[j] != 0xFFFF)
        {
            ++j;
        }
        if (j == len)
            abort();
    }

    uint32 visited = 0;
    for (uint32 cell = 0; cell < 6400; ++cell)
    {
        const MAP_CELL *entry = &map_objects.cells[cell];
        uint32 prev = 0;
        for (uint32 id = entry->effect_head; id;)
        {
            const MAP_EFFECT *effect = map_effect(id);
            if ((effect->links & 4095) != prev || ++visited > map_objects.effect_count)
                abort();
            prev = id;
            id = (effect->links >> 12) & 4095;
        }
        if (entry->first_band_word % 3)
            abort();
        for (uint32 i = entry->first_band_word / 3;; ++i)
        {
            if (i >= band_count)
                abort();
            validate_polygon_list(map_objects.wall_lists, (offsets[8] - offsets[7]) / 2, map_objects.bands[i].walls, wall_bytes / sizeof(TERRAIN_WALL));
            validate_polygon_list(map_objects.surface_lists, (offsets[9] - offsets[8]) / 2, map_objects.bands[i].surfaces, surface_bytes / sizeof(TERRAIN_SURFACE));
            if (map_objects.bands[i].height_flags & 0x8000)
                break;
        }
        for (uint32 layer = 0; layer < 2; ++layer)
        {
            uint32 list_start = entry->placements[layer];
            if (!list_start)
                continue;
            uint32 count = placement_list_count(list_start);
            for (uint32 j = 0; j < count; ++j)
            {
                uint32 id = map_objects.lists[list_start + j];
                if (id != REMOVED_PLACEMENT && id >= map_objects.rec_count)
                    abort();
            }
        }
    }
}

uint32 terrain_height(const WORLD_VECTOR *pos, SHORT_VECTOR *n, uint16 *tag, IMPACT_SOUND *sound)
{
    uint32 x, z, ox, oz, flags;
    uint32 cursor, face_flag, face_idx;
    const TERRAIN_SURFACE *face;
    uint32 x0, x1, x2, x3, z0, z1, z2, z3, height = 0;
    uint32 numerator;
    sint32 edge_cross;
    sint32 divisor;
    FUNCTION_MARKER(0x8002E310, "1.EXE");
    x = pos->ux;
    z = pos->uz;
    ox = x & 0xFFFFF000;
    oz = z & 0xFFFFF000;
    uint32 cell = ((sint32)z >> 12) * 80 + ((sint32)x >> 12);
    const TERRAIN_BAND *band = first_terrain_band(cell);
next_layer:
    band = select_terrain_band(band, 0 - pos->uy);
    flags = band->height_flags;
    if ((uint32)band->surfaces == 0xFFFF)
        goto no_face;
    x = pos->ux;
    cursor = band->surfaces;
    z = pos->uz;
next_face:
    face_flag = map_objects.surface_lists[cursor];
    face_idx = face_flag & 0x7FFF;
    face = &map_objects.surfaces[face_idx];
    if (sound)
        sound->pitch = map_objects.impact_pitch_base + 28 * face_idx;
    z0 = face->z + oz;
    z1 = face->corners[0].z + oz;
    x1 = face->corners[0].x + ox;
    x0 = face->x + ox;
    edge_cross = (z0 - z1) * (x - x1) + (x1 - x0) * (z - z1);
    ++cursor;
    if (edge_cross < 0)
        goto rejected_face;
    z2 = face->corners[1].z + oz;
    x2 = face->corners[1].x + ox;
    if (sound)
        sound->sample = x2;
    if ((sint32)((z1 - z2) * (x - x2) + (x2 - x1) * (z - z2)) < 0)
        goto rejected_face;
    z3 = face->corners[2].z + oz;
    x3 = face->corners[2].x + ox;
    if ((sint32)((z2 - z3) * (x - x3) + (x3 - x2) * (z - z3)) < 0)
        goto rejected_face;
    if ((sint32)((z3 - z0) * (x - x0) + (x0 - x3) * (z - z0)) >= 0)
        goto found_face;
rejected_face:
    if ((face_flag & 0x8000) == 0)
        goto next_face;
no_face:
    if ((flags & 0x8000) != 0)
    {
        height = 0;
        goto finish;
    }
    ++band;
    goto next_layer;
found_face:
    if (tag)
        *tag = face->flags;
    if (n)
    {
        n->x = face->nx;
        n->y = face->ny;
        n->z = face->nz;
    }
    divisor = face->ny;
    numerator = 0 - face->nx * (pos->ux - ox - face->x) - face->nz * (pos->uz - oz - face->z);
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == -1 && numerator == 0x80000000)
        xport_mips_break(6);
    height = (sint32)numerator / divisor;
    height += face->height;
finish:
    return height;
}

uint32 resolve_ground_contact(const WORLD_VECTOR *prev, WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80030678, "1.EXE");
    uint32 x = pos->ux, z = pos->uz;
    uint32 cell = 80 * ((sint32)z >> 12) + ((sint32)x >> 12);
    uint32 list = select_terrain_band(first_terrain_band(cell), 0 - pos->uy)->surfaces;
    if (list == 0xFFFF)
        return 0;
    uint32 tag;
    x &= 4095;
    z &= 4095;
    do
    {
        tag = map_objects.surface_lists[list++];
        const TERRAIN_SURFACE *face = &map_objects.surfaces[tag & 0x7FFF];
        sint32 px[4] = {face->x}, pz[4] = {face->z};
        for (uint32 i = 1; i < 4; ++i)
        {
            px[i] = face->corners[i - 1].x;
            pz[i] = face->corners[i - 1].z;
        }
        uint32 inside = 1;
        for (uint32 i = 0; i < 4; ++i)
        {
            uint32 j = i + 1 & 3;
            if ((sint32)((pz[i] - pz[j]) * (x - px[j]) + (px[j] - px[i]) * (z - pz[j])) < 0)
                inside = 0;
        }
        if (inside)
        {
            uint32 numerator = 0 - face->nx * (x - px[0]) - face->nz * (z - pz[0]);
            if (!face->ny || face->ny == -1 && numerator == 0x80000000)
                abort();
            uint32 height = 0u - (sint32)numerator / face->ny - (uint32)face->height;
            if ((sint32)height < pos->y)
            {
                pos->uy = height;
                pos->ux = prev->ux;
                pos->uz = prev->uz;
                return face->flags ? (uint32)(sint16)face->flags : 16;
            }
        }
    } while (!(tag & 0x8000));
    return 0;
}

static uint32 terrain_surface_flags(const WORLD_VECTOR *pos)
{
    uint32 x = pos->ux, y = pos->uy, z = pos->uz;
    uint32 cell = ((sint32)z >> 12) * 80 + ((sint32)x >> 12);
    uint32 list = select_terrain_band(first_terrain_band(cell), 0 - y)->surfaces;
    if (list == 0xFFFF)
        return 0;
    for (;;)
    {
        uint32 tag = map_objects.surface_lists[list];
        const TERRAIN_SURFACE *polygon = &map_objects.surfaces[tag & 0x7FFF];
        uint32 bx = x & 0xFFFFF000, bz = z & 0xFFFFF000;
        uint32 x0 = bx + polygon->x;
        uint32 z0 = bz + polygon->z;
        uint32 x1 = bx + polygon->corners[0].x;
        uint32 z1 = bz + polygon->corners[0].z;
        uint32 x2 = bx + polygon->corners[1].x;
        uint32 z2 = bz + polygon->corners[1].z;
        uint32 x3 = bx + polygon->corners[2].x;
        uint32 z3 = bz + polygon->corners[2].z;
        if ((sint32)((z0 - z1) * (x - x1) + (x1 - x0) * (z - z1)) >= 0 && (sint32)((z1 - z2) * (x - x2) + (x2 - x1) * (z - z2)) >= 0 && (sint32)((z2 - z3) * (x - x3) + (x3 - x2) * (z - z3)) >= 0 && (sint32)((z3 - z0) * (x - x0) + (x0 - x3) * (z - z0)) >= 0)
            return polygon->flags;
        if (tag & 0x8000)
            return 0;
        ++list;
    }
}

uint32 terrain_pair_flags(const WORLD_VECTOR *origin, const WORLD_VECTOR *dest)
{
    FUNCTION_MARKER(0x80030214, "1.EXE");
    return terrain_surface_flags(origin) >> 14 | (terrain_surface_flags(dest) & 0x4000) >> 13;
}

static uint32 terrain_edge_contains(uint32 x, uint32 z, uint32 ax, uint32 az, uint32 bx, uint32 bz)
{
    return (sint32)((az - bz) * (x - bx) + (bx - ax) * (z - bz)) >= 0;
}

uint32 terrain_band_contact(const WORLD_VECTOR *pos, SHORT_VECTOR *n, uint16 mode, uint16 *vertical)
{
    uint32 x;
    uint32 z;
    uint32 cell = 80 * ((sint32)pos->uz >> 12) + ((sint32)pos->ux >> 12);
    uint32 height = 0 - pos->uy;
    uint32 base_x, base_z;
    FUNCTION_MARKER(0x8002E640, "1.EXE");
    const TERRAIN_BAND *band = select_terrain_band(first_terrain_band(cell), height);
    uint32 idx = (uint16)mode ? band->walls : band->surfaces;
    if (idx == 0xFFFF)
        return 0;
    x = pos->ux;
    z = pos->uz;
    base_x = x & 0xFFFFF000;
    base_z = z & 0xFFFFF000;
    if (mode)
    {
        height = 0 - pos->uy;
        for (;;)
        {
            uint32 identifier = map_objects.wall_lists[idx++];
            const TERRAIN_WALL *polygon = &map_objects.walls[identifier & 0x7FFF];
            if ((sint32)height < polygon->top && polygon->bottom < (sint32)height)
            {
                uint32 z0 = base_z + polygon->corners[0].z;
                uint32 z1 = base_z + polygon->corners[1].z;
                uint32 x1, x0, z2, x2, z3, x3;
                x = pos->ux;
                x1 = base_x + polygon->corners[1].x;
                x0 = base_x + polygon->corners[0].x;
                z = pos->uz;
                if (terrain_edge_contains(x, z, x0, z0, x1, z1))
                {
                    z2 = base_z + polygon->corners[2].z;
                    x2 = base_x + polygon->corners[2].x;
                    if (terrain_edge_contains(x, z, x1, z1, x2, z2))
                    {
                        z3 = base_z + polygon->corners[3].z;
                        x3 = base_x + polygon->corners[3].x;
                        if (terrain_edge_contains(x, z, x2, z2, x3, z3) && terrain_edge_contains(x, z, x3, z3, x0, z0))
                            return 1;
                    }
                }
            }
            if (identifier & 0x8000)
                return 0;
        }
    }
    for (;;)
    {
        uint32 identifier = map_objects.surface_lists[idx++];
        const TERRAIN_SURFACE *polygon = &map_objects.surfaces[identifier & 0x7FFF];
        uint32 z0 = base_z + polygon->z;
        uint32 z1 = base_z + polygon->corners[0].z;
        uint32 x1 = base_x + polygon->corners[0].x;
        uint32 x0 = base_x + polygon->x;
        uint32 z2, x2, z3, x3;
        if (terrain_edge_contains(x, z, x0, z0, x1, z1))
        {
            z2 = base_z + polygon->corners[1].z;
            x2 = base_x + polygon->corners[1].x;
            if (terrain_edge_contains(x, z, x1, z1, x2, z2))
            {
                z3 = base_z + polygon->corners[2].z;
                x3 = base_x + polygon->corners[2].x;
                if (terrain_edge_contains(x, z, x2, z2, x3, z3) && terrain_edge_contains(x, z, x3, z3, x0, z0))
                {
                    uint32 numerator;
                    sint32 ny;
                    if (n)
                    {
                        n->x = polygon->nx;
                        n->y = polygon->ny;
                    }
                    if (vertical)
                        *vertical = polygon->ny;
                    if (n)
                        n->z = polygon->nz;
                    ny = polygon->ny;
                    numerator = 0 - (polygon->nx * (pos->ux - base_x - polygon->x) + polygon->nz * (pos->uz - base_z - polygon->z));
                    if (!ny)
                        xport_mips_break(7);
                    if (ny == -1 && numerator == 0x80000000)
                        xport_mips_break(6);
                    return (sint32)numerator / ny + (uint32)polygon->height;
                }
            }
        }
        if (identifier & 0x8000)
            return 0;
    }
}

void set_map_probe_offset(SHORT_POINT *vector)
{
    static const sint16 offsets[5][2] = {
        {3000,  -2770},
        {1500,  -3760},
        {1500,  -3760},
        {1000,  -3960},
        {-2770, 189  },
    };
    FUNCTION_MARKER(0x8005D7C8, "1.EXE");
    const sint16 *offset = offsets[map_objects.number];
    vector->y = 0;
    vector->x = offset[0];
    vector->z = offset[1];
}
