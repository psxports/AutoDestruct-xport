#include "road_network.h"
#include "map_objects.h"
#include <stdlib.h>
#include <string.h>

MAP_OBJECTS map_objects;

_Static_assert(sizeof(MAP_PLACEMENT) == 8, "map placement record size");

_Static_assert(sizeof(MAP_CELL) == 8, "map cell size");
_Static_assert(sizeof(TERRAIN_BAND) == 6, "terrain band size");

MAP_CELL *map_cell_at(uint32 index)
{
    XASSERT(index < 6400 && map_objects.cells);
    if (index >= 6400 || !map_objects.cells)
        abort();
    return &map_objects.cells[index];
}

const TERRAIN_BAND *first_terrain_band(uint32 cell)
{
    return &map_objects.bands[map_cell_at(cell)->first_band_word / 3u];
}

const TERRAIN_BAND *select_terrain_band(const TERRAIN_BAND *band, uint32 height)
{
    while (!(band->height_flags & 0x8000u) && (sint32)height < (sint32)(2u * (band->height_flags & 0x7FFFu)))
    {
        ++band;
    }
    return band;
}

uint32 placement_list_count(uint32 first)
{
    if (!first || first > map_objects.list_words)
        abort();
    uint32 count = map_objects.lists[first - 1];
    if (count > map_objects.list_words - first)
        abort();
    return count;
}

_Static_assert(sizeof(MAP_MARKER) == 8, "map marker size");

_Static_assert(sizeof(MAP_EFFECT) == 12, "map effect size");

MAP_EFFECT *map_effect(uint32 id)
{
    if (!id || id > map_objects.effect_count)
        abort();
    return &map_objects.effects[id - 1u];
}

uint32 map_effect_id(const MAP_EFFECT *effect)
{
    return (uint32)(effect - map_objects.effects) + 1u;
}

void disable_map_effect(uint32 id)
{
    FUNCTION_MARKER(0x800652C0u, "1.EXE");
    MAP_EFFECT *effect = map_effect(id);
    if (!(effect->position & 0x80000000u))
    {
        if (map_objects.disabled_count >= map_objects.effect_count)
            abort();
        map_objects.disabled_ids[map_objects.disabled_count++] = (uint16)id;
        effect->position |= 0x80000000u;
    }
}

void restore_map_effects(void)
{
    FUNCTION_MARKER(0x8006525Cu, "1.EXE");
    while (map_objects.disabled_count)
    {
        uint32 id = map_objects.disabled_ids[--map_objects.disabled_count];
        map_effect(id)->position &= 0x7FFFFFFFu;
    }
}

uint16 map_effect_model(uint32 index)
{
    if (index >= map_objects.effect_model_count)
        abort();
    return map_objects.effect_models[index];
}

uint32 map_probe_enabled(sint32 cell)
{
    XASSERT((uint32)cell < 6400u);
    if ((uint32)cell >= 6400u)
        abort();
    return (map_objects.probe_mask[(uint32)cell >> 3] >> (cell & 7)) & 1u;
}

_Static_assert(sizeof(TERRAIN_WALL) == 20, "terrain wall size");
_Static_assert(sizeof(TERRAIN_SURFACE) == 28, "terrain surface size");

static void validate_polygon_list(const uint16 *list, uint32 words, uint32 index, uint32 count)
{
    if (index == 0xFFFFu)
        return;
    while (index < words)
    {
        uint16 id = list[index++];
        if ((id & 0x7FFFu) >= count)
            abort();
        if (id & 0x8000u)
            return;
    }
    abort();
}

void bind_map_objects(void *section, uint32 bytes, uint32 resource)
{
    uint32 offsets[16];
    uint8 *data = section;
    if (!data || ((uintptr)data & 3u) || bytes < sizeof(offsets))
        abort();
    memcpy(offsets, data, sizeof(offsets));
    uint32 previous = sizeof(offsets);
    for (uint32 i = 0; i < 16; ++i)
    {
        if (offsets[i] < previous || offsets[i] > bytes || (offsets[i] & 1u))
            abort();
        previous = offsets[i];
    }

    uint32 record_bytes = offsets[3] - offsets[2];
    if (record_bytes % sizeof(MAP_PLACEMENT) || offsets[1] - offsets[0] != 6400u * sizeof(MAP_CELL))
        abort();
    if (offsets[5] - offsets[4] != 4u || bytes - offsets[15] < 800u)
        abort();
    uint32 number;
    memcpy(&number, data + offsets[4], sizeof(number));
    if (number < 1u || number > 4u)
        abort();
    bind_roads(data + offsets[10], offsets[11] - offsets[10]);
    uint32 effect_bytes = offsets[12] - offsets[11];
    if (effect_bytes % 12u || effect_bytes / 12u > 4095u)
        abort();
    if (offsets[11] & 3u)
        abort();
    map_objects.effects = (MAP_EFFECT *)(data + offsets[11]);
    map_objects.effect_count = effect_bytes / sizeof(MAP_EFFECT);
    if (offsets[4] & 3u)
        abort();
    map_objects.map_number = (const uint32 *)(data + offsets[4]);
    map_objects.impact_pitch_base = resource + offsets[3];
    map_objects.effect_models = (const uint16 *)(data + offsets[12]);
    map_objects.effect_model_count = (offsets[13] - offsets[12]) / 2u;
    map_objects.probe_mask = data + offsets[15];
    map_objects.markers = (const MAP_MARKER *)(data + offsets[13]);
    uint32 cursor = offsets[13];
    while (offsets[14] - cursor >= 2u)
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
    map_objects.records = (const MAP_PLACEMENT *)(data + offsets[2]);
    map_objects.record_count = record_bytes / sizeof(MAP_PLACEMENT);
    map_objects.lists = (uint16 *)(data + offsets[6]);
    map_objects.list_words = (offsets[7] - offsets[6]) / 2;
    map_objects.removable_types = (const uint16 *)(data + offsets[9]);
    map_objects.spawn_types = (const uint16 *)(data + offsets[14]);

    for (uint32 i = 0; i < 2; ++i)
    {
        uint32 slot = i ? 14 : 9;
        const uint16 *types = i ? map_objects.spawn_types : map_objects.removable_types;
        uint32 length = (offsets[slot + 1] - offsets[slot]) / 2;
        uint32 j = 0;
        while (j < length && types[j] != 0xFFFFu)
        {
            ++j;
        }
        if (j == length)
            abort();
    }

    uint32 visited = 0;
    for (uint32 cell = 0; cell < 6400; ++cell)
    {
        const MAP_CELL *entry = &map_objects.cells[cell];
        uint32 previous = 0;
        for (uint32 id = entry->effect_head; id;)
        {
            const MAP_EFFECT *effect = map_effect(id);
            if ((effect->links & 4095u) != previous || ++visited > map_objects.effect_count)
                abort();
            previous = id;
            id = (effect->links >> 12) & 4095u;
        }
        if (entry->first_band_word % 3u)
            abort();
        for (uint32 i = entry->first_band_word / 3u;; ++i)
        {
            if (i >= band_count)
                abort();
            validate_polygon_list(map_objects.wall_lists, (offsets[8] - offsets[7]) / 2u, map_objects.bands[i].walls, wall_bytes / sizeof(TERRAIN_WALL));
            validate_polygon_list(map_objects.surface_lists, (offsets[9] - offsets[8]) / 2u, map_objects.bands[i].surfaces, surface_bytes / sizeof(TERRAIN_SURFACE));
            if (map_objects.bands[i].height_flags & 0x8000u)
                break;
        }
        for (uint32 layer = 0; layer < 2; ++layer)
        {
            uint32 first = entry->placements[layer];
            if (!first)
                continue;
            uint32 count = placement_list_count(first);
            for (uint32 j = 0; j < count; ++j)
            {
                uint32 id = map_objects.lists[first + j];
                if (id != REMOVED_PLACEMENT && id >= map_objects.record_count)
                    abort();
            }
        }
    }
}

uint32 terrain_height(const uint32 *position, sint16 *normal, uint16 *tag, IMPACT_SOUND *sound)
{
    uint32 x, z, origin_x, origin_z, flags;
    uint32 candidate, cursor, face_flag, face_index;
    const TERRAIN_SURFACE *face;
    uint32 x0, x1, x2, x3, z0, z1, z2, z3, result = 0u;
    uint32 numerator, value, first_product, second_product;
    sint32 divisor;
    FUNCTION_MARKER(0x8002E310u, "1.EXE");
    x = position[0];
    z = position[2];
    origin_x = x & 0xFFFFF000u;
    origin_z = z & 0xFFFFF000u;
    uint32 cell = (uint32)((sint32)z >> 12) * 80u + (uint32)((sint32)x >> 12);
    const TERRAIN_BAND *band = first_terrain_band(cell);
next_layer:
    band = select_terrain_band(band, 0u - position[1]);
    flags = band->height_flags;
    candidate = band->surfaces;
    if (candidate == 0xFFFFu)
        goto no_face;
    x = position[0];
    cursor = candidate;
    z = position[2];
next_face:
    face_flag = map_objects.surface_lists[cursor];
    face_index = face_flag & 0x7FFFu;
    face = &map_objects.surfaces[face_index];
    if (sound)
        sound->pitch = map_objects.impact_pitch_base + 28u * face_index;
    z0 = (uint32)(sint32)face->z + origin_z;
    z1 = (uint32)(sint32)face->corners[0].z + origin_z;
    x1 = (uint32)(sint32)face->corners[0].x + origin_x;
    x0 = (uint32)(sint32)face->x + origin_x;
    value = (z0 - z1) * (x - x1) + (x1 - x0) * (z - z1);
    ++cursor;
    if ((sint32)value < 0)
        goto rejected_face;
    z2 = (uint32)(sint32)face->corners[1].z + origin_z;
    x2 = (uint32)(sint32)face->corners[1].x + origin_x;
    if (sound)
        sound->sample = x2;
    value = (z1 - z2) * (x - x2) + (x2 - x1) * (z - z2);
    if ((sint32)value < 0)
        goto rejected_face;
    z3 = (uint32)(sint32)face->corners[2].z + origin_z;
    x3 = (uint32)(sint32)face->corners[2].x + origin_x;
    value = (z2 - z3) * (x - x3) + (x3 - x2) * (z - z3);
    if ((sint32)value < 0)
        goto rejected_face;
    value = (z3 - z0) * (x - x0) + (x0 - x3) * (z - z0);
    if ((sint32)value >= 0)
        goto found_face;
rejected_face:
    if ((face_flag & 0x8000u) == 0u)
        goto next_face;
no_face:
    if ((flags & 0x8000u) != 0u)
    {
        result = 0u;
        goto finish;
    }
    ++band;
    goto next_layer;
found_face:
    if (tag)
        *tag = face->flags;
    if (normal)
    {
        normal[0] = face->nx;
        normal[1] = face->ny;
        normal[2] = face->nz;
    }
    value = position[0];
    x0 = (uint32)(sint32)face->x;
    x1 = (uint32)(sint32)face->nx;
    first_product = x1 * (value - origin_x - x0);
    z1 = (uint32)(sint32)face->nz;
    value = position[2];
    z0 = (uint32)(sint32)face->z;
    second_product = z1 * (value - origin_z - z0);
    divisor = face->ny;
    numerator = 0u - first_product - second_product;
    if (divisor == 0)
        xport_mips_break(7u);
    if (divisor == -1 && numerator == 0x80000000u)
        xport_mips_break(6u);
    result = (uint32)((sint32)numerator / divisor);
    result += (uint32)(sint32)face->height;
finish:
    return result;
}

uint32 resolve_ground_contact(const uint32 *previous, uint32 *position)
{
    FUNCTION_MARKER(0x80030678u, "1.EXE");
    uint32 x = position[0], z = position[2];
    uint32 cell = 80u * (uint32)((sint32)z >> 12) + (uint32)((sint32)x >> 12);
    uint32 list = select_terrain_band(first_terrain_band(cell), 0u - position[1])->surfaces;
    if (list == 0xFFFFu)
        return 0;
    uint32 tag;
    x &= 4095u;
    z &= 4095u;
    do
    {
        tag = map_objects.surface_lists[list++];
        const TERRAIN_SURFACE *face = &map_objects.surfaces[tag & 0x7FFFu];
        sint32 px[4] = {face->x}, pz[4] = {face->z};
        for (uint32 i = 1; i < 4; ++i)
        {
            px[i] = face->corners[i - 1].x;
            pz[i] = face->corners[i - 1].z;
        }
        uint32 inside = 1;
        for (uint32 i = 0; i < 4; ++i)
        {
            uint32 j = (i + 1u) & 3u;
            uint32 cross = (uint32)(pz[i] - pz[j]) * (x - (uint32)px[j]) + (uint32)(px[j] - px[i]) * (z - (uint32)pz[j]);
            if ((sint32)cross < 0)
                inside = 0;
        }
        if (inside)
        {
            uint32 numerator = 0u - (uint32)face->nx * (x - (uint32)px[0]) - (uint32)face->nz * (z - (uint32)pz[0]);
            if (!face->ny || (face->ny == -1 && numerator == 0x80000000u))
                abort();
            uint32 height = 0u - (uint32)((sint32)numerator / face->ny) - (uint32)face->height;
            if ((sint32)height < (sint32)position[1])
            {
                position[1] = height;
                position[0] = previous[0];
                position[2] = previous[2];
                return face->flags ? (uint32)(sint16)face->flags : 16u;
            }
        }
    } while (!(tag & 0x8000u));
    return 0;
}

static uint32 terrain_surface_flags(const uint32 *position)
{
    uint32 x = position[0], y = position[1], z = position[2];
    uint32 cell = (uint32)((sint32)z >> 12) * 80u + (uint32)((sint32)x >> 12);
    uint32 list = select_terrain_band(first_terrain_band(cell), 0u - y)->surfaces;
    if (list == 0xFFFFu)
        return 0u;
    for (;;)
    {
        uint32 tag = map_objects.surface_lists[list];
        const TERRAIN_SURFACE *polygon = &map_objects.surfaces[tag & 0x7FFFu];
        uint32 bx = x & 0xFFFFF000u, bz = z & 0xFFFFF000u;
        uint32 x0 = bx + (uint32)(sint32)polygon->x;
        uint32 z0 = bz + (uint32)(sint32)polygon->z;
        uint32 x1 = bx + (uint32)(sint32)polygon->corners[0].x;
        uint32 z1 = bz + (uint32)(sint32)polygon->corners[0].z;
        uint32 x2 = bx + (uint32)(sint32)polygon->corners[1].x;
        uint32 z2 = bz + (uint32)(sint32)polygon->corners[1].z;
        uint32 x3 = bx + (uint32)(sint32)polygon->corners[2].x;
        uint32 z3 = bz + (uint32)(sint32)polygon->corners[2].z;
        if ((sint32)((z0 - z1) * (x - x1) + (x1 - x0) * (z - z1)) >= 0 && (sint32)((z1 - z2) * (x - x2) + (x2 - x1) * (z - z2)) >= 0 && (sint32)((z2 - z3) * (x - x3) + (x3 - x2) * (z - z3)) >= 0 && (sint32)((z3 - z0) * (x - x0) + (x0 - x3) * (z - z0)) >= 0)
            return polygon->flags;
        if (tag & 0x8000u)
            return 0u;
        ++list;
    }
}


uint32 terrain_pair_flags(const uint32 *origin, const uint32 *dest)
{
    FUNCTION_MARKER(0x80030214u, "1.EXE");
    return (terrain_surface_flags(origin) >> 14) | ((terrain_surface_flags(dest) & 0x4000u) >> 13);
}

static uint32 terrain_edge_contains(uint32 x, uint32 z, uint32 ax, uint32 az, uint32 bx, uint32 bz)
{
    uint32 cross = (az - bz) * (x - bx) + (bx - ax) * (z - bz);
    return (sint32)cross >= 0;
}


uint32 terrain_band_contact(const uint32 *position, sint16 *normal, uint16 mode, uint16 *vertical)
{
    uint32 x = position[0];
    uint32 z = position[2];
    uint32 cell = 80 * (uint32)((sint32)z >> 12) + (uint32)((sint32)x >> 12);
    uint32 height = 0u - position[1];
    uint32 base_x, base_z;
    FUNCTION_MARKER(0x8002E640, "1.EXE");
    const TERRAIN_BAND *band = select_terrain_band(first_terrain_band(cell), height);
    uint32 index = (uint16)mode ? band->walls : band->surfaces;
    if (index == 0xFFFF)
        return 0;
    x = position[0];
    z = position[2];
    base_x = x & 0xFFFFF000;
    base_z = z & 0xFFFFF000;
    if ((uint16)mode)
    {
        height = 0u - position[1];
        for (;;)
        {
            uint32 identifier = map_objects.wall_lists[index++];
            const TERRAIN_WALL *polygon = &map_objects.walls[identifier & 0x7FFF];
            if ((sint32)height < polygon->top && polygon->bottom < (sint32)height)
            {
                uint32 z0 = base_z + (uint32)polygon->corners[0].z;
                uint32 z1 = base_z + (uint32)polygon->corners[1].z;
                uint32 x1, x0, z2, x2, z3, x3;
                x = position[0];
                x1 = base_x + (uint32)polygon->corners[1].x;
                x0 = base_x + (uint32)polygon->corners[0].x;
                z = position[2];
                if (terrain_edge_contains(x, z, x0, z0, x1, z1))
                {
                    z2 = base_z + (uint32)polygon->corners[2].z;
                    x2 = base_x + (uint32)polygon->corners[2].x;
                    if (terrain_edge_contains(x, z, x1, z1, x2, z2))
                    {
                        z3 = base_z + (uint32)polygon->corners[3].z;
                        x3 = base_x + (uint32)polygon->corners[3].x;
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
        uint32 identifier = map_objects.surface_lists[index++];
        const TERRAIN_SURFACE *polygon = &map_objects.surfaces[identifier & 0x7FFF];
        uint32 z0 = base_z + (uint32)polygon->z;
        uint32 z1 = base_z + (uint32)polygon->corners[0].z;
        uint32 x1 = base_x + (uint32)polygon->corners[0].x;
        uint32 x0 = base_x + (uint32)polygon->x;
        uint32 z2, x2, z3, x3;
        if (terrain_edge_contains(x, z, x0, z0, x1, z1))
        {
            z2 = base_z + (uint32)polygon->corners[1].z;
            x2 = base_x + (uint32)polygon->corners[1].x;
            if (terrain_edge_contains(x, z, x1, z1, x2, z2))
            {
                z3 = base_z + (uint32)polygon->corners[2].z;
                x3 = base_x + (uint32)polygon->corners[2].x;
                if (terrain_edge_contains(x, z, x2, z2, x3, z3) && terrain_edge_contains(x, z, x3, z3, x0, z0))
                {
                    uint32 value, local_x, local_z, nx, nz, numerator;
                    sint32 ny;
                    if (normal)
                    {
                        normal[0] = polygon->nx;
                        normal[1] = polygon->ny;
                    }
                    if (vertical)
                        *vertical = (uint16)polygon->ny;
                    if (normal)
                        normal[2] = polygon->nz;
                    local_x = position[0] - base_x - (uint32)polygon->x;
                    nx = (uint32)polygon->nx;
                    value = (uint32)polygon->z;
                    local_z = position[2] - base_z - value;
                    nz = (uint32)polygon->nz;
                    ny = polygon->ny;
                    numerator = 0u - (nx * local_x + nz * local_z);
                    if (!ny)
                        xport_mips_break(7);
                    if (ny == -1 && numerator == 0x80000000)
                        xport_mips_break(6);
                    return (uint32)((sint32)numerator / ny) + (uint32)polygon->height;
                }
            }
        }
        if (identifier & 0x8000)
            return 0;
    }
}
