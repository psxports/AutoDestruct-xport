#include <string.h>
#include <stdlib.h>

#include "psx.h"
#include "camera_view.h"
#include "ambient_spawn.h"
#include "object_heap.h"
#include "map_window.h"
#include "map_objects.h"
#include "game_time.h"

MAP_WINDOW map_window = {.detail = 2, .pending_detail = 2, .last_x = 9000, .last_y = 9000, .last_z = 9000};
PLACEMENT_FRAME placement_frame;

const uint8 cell_visibility[196] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 1, 2, 2, 3, 3, 3, 3, 2, 2, 1, 0, 0, 0, 0, 1, 2, 3, 3, 4, 4, 3, 3, 2, 1, 0, 0, 0, 0, 1, 2, 3, 4, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 1, 2, 3, 4, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 1, 2, 3, 3, 4, 4, 3, 3, 2, 1, 0, 0, 0, 0, 1, 2, 2, 3, 3, 3, 3, 2, 2, 1, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

static const uint8 detail_levels[6][4] = {
    {2, 2, 2, 0},
    {2, 2, 2, 0},
    {2, 2, 2, 0},
    {2, 2, 2, 0},
    {2, 2, 3, 0},
    {3, 3, 3, 0},
};

static void invalidate_visible_cells(void)
{
    for (uint32 i = 0; i < 196; ++i)
    {
        VISIBLE_CELL *cell = &map_window.cells[i];
        cell->count = 0;
        cell->tile = -1;
        cell->effect_head = 0;
    }
    map_window.x = map_window.z = -1000;
}

void reset_map_window(void)
{
    FUNCTION_MARKER(0x80021550, "1.EXE");
    invalidate_visible_cells();
}

static void release_visible_cells(void)
{
    FUNCTION_MARKER(0x80021F80, "1.EXE");
    for (uint32 i = 0; i < 196; ++i)
    {
        VISIBLE_CELL *cell = &map_window.cells[i];
        cell->effect_head = 0;
        if (cell->count)
        {
            defer_object_free(cell->reservation);
            cell->reservation = NULL;
            cell->count = 0;
            cell->tile = -1;
        }
    }
}

static void collect_visible_placements(void)
{
    FUNCTION_MARKER(0x800219E8, "1.EXE");
    uint32 column = map_window.column, row = map_window.row;
    uint32 dx = map_window.last_x - map_window.view_x;
    uint32 dz = map_window.last_z - map_window.view_z;
    sint32 threshold = map_window.detail, tile;
    for (tile = 195; tile >= 0; --tile)
    {
        VISIBLE_CELL *cell = &map_window.cells[column + 14 * row];
        for (uint32 count = cell->count; count; --count)
        {
            VISIBLE_PLACEMENT *entry = &cell->entries[count - 1];
            entry->x += dx;
            entry->z += dz;
            if (cell_visibility[tile] < threshold || entry->dir == 4)
                continue;

            // a window shift can reuse this cell before drawing
            if (placement_frame.count >= sizeof(placement_frame.draws) / sizeof(placement_frame.draws[0]))
                abort();
            uint32 *last = &placement_frame.last[entry->dir];
            placement_frame.draws[placement_frame.count++] = (PLACEMENT_DRAW){*entry, *last};
            *last = placement_frame.count;
        }
        if (++column == 14u)
            column = 0;
        if (column == map_window.column && ++row == 14u)
            row = 0;
    }
}

typedef void (*MAP_EFFECT_SPAWNER)(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z);

static const MAP_EFFECT_SPAWNER effect_spawners[] = {
    spawn_rising_plume, spawn_swivel, spawn_breakable_prop, spawn_map_turret, spawn_rotor, spawn_rising_plume, spawn_movable_prop, spawn_movable_without_rotor, spawn_movable_with_impact_sound, spawn_breakable_fountain, spawn_breakable_prop, spawn_drifting_prop, spawn_rocking_model, spawn_breakable_prop, spawn_narrow_swivel, spawn_breakable_prop, spawn_breakable_prop, spawn_directed_plume, spawn_rotor, spawn_scattering_prop, spawn_level_yaw_effect, spawn_movable_rotor, spawn_breakable_prop, spawn_map_fire, spawn_movable_flame, spawn_breakable_prop, spawn_rolling_model, spawn_light_prop, spawn_map_fountain, spawn_firework_launcher, spawn_map_sound, spawn_barrier, spawn_floating_model,
};

static void load_placements(VISIBLE_CELL *cell, uint32 list_start, uint32 x, uint32 z)
{
    uint32 count = placement_list_count(list_start);
    if (count > CELL_PLACEMENT_LIMIT)
        abort();
    // retain the original heap budget and allocation order
    cell->reservation = allocate_object_block(16 * count, sizeof(OBJECT_BLOCK));
    if (!cell->reservation)
        abort();
    cell->count = (uint16)count;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id = map_objects.lists[list_start + i];
        VISIBLE_PLACEMENT *entry = &cell->entries[i];
        if ((id & 0x7FFF) == REMOVED_PLACEMENT)
        {
            entry->dir = 4;
            continue;
        }
        const MAP_PLACEMENT *rec = &map_objects.recs[id];
        entry->dir = rec->x_flags >> 14;
        entry->model = rec->type;
        entry->x = x + (rec->x_flags & 4095);
        entry->y = -rec->height;
        entry->z = z + (rec->z_flags & 4095);
    }
}

static void load_visible_cell(uint32 slot, uint32 tile)
{
    FUNCTION_MARKER(0x80021BB0, "1.EXE");
    uint32 row = (sint32)tile / 80;
    uint32 x = (tile - 80 * row) << 12, z = row << 12;
    uint32 local_x = x - map_window.view_x, local_z = z - map_window.view_z;
    uint32 node = map_cell_at(tile)->effect_head;
    VISIBLE_CELL *cell = &map_window.cells[slot];
    cell->effect_head = node;
    while (node)
    {
        const MAP_EFFECT *effect = map_effect(node);
        if (!(effect->pos & 0x80000000))
        {
            uint32 kind = effect->pos >> 24;
            if (kind >= sizeof(effect_spawners) / sizeof(effect_spawners[0]))
                abort();
            effect_spawners[kind](effect, x, z);
        }
        node = effect->links >> 12 & 0xFFF;
    }
    node = map_cell_at(tile)->placements[map_window.layer];
    if (node)
        load_placements(cell, node, local_x, local_z);
    cell->tile = (sint16)tile;
}

static void reload_cell_layer(uint32 slot, uint32 tile)
{
    FUNCTION_MARKER(0x8002230C, "1.EXE");
    uint32 row = (sint32)tile / 80;
    uint32 x = ((tile - row * 80) << 12) - map_window.view_x;
    uint32 z = (row << 12) - map_window.view_z;
    uint32 list_start = map_cell_at(tile)->placements[map_window.layer];
    if (!list_start)
        return;
    VISIBLE_CELL *cell = &map_window.cells[slot];
    load_placements(cell, list_start, x, z);
    cell->tile = (sint16)tile;
}

static void reload_visible_layer(void)
{
    FUNCTION_MARKER(0x80022528, "1.EXE");
    for (uint32 i = 0; i < 196; ++i)
    {
        VISIBLE_CELL *cell = &map_window.cells[i];
        if (cell->count)
        {
            defer_object_free(cell->reservation);
            cell->reservation = NULL;
            cell->count = 0;
        }
    }
    for (sint32 i = 195; i >= 0; --i)
    {
        sint32 tile = map_window.cells[i].tile;
        if (tile != -1)
            reload_cell_layer(i, tile);
    }
}

static void reload_map_window(void)
{
    FUNCTION_MARKER(0x80021E94, "1.EXE");
    map_window.row = map_window.column = 0;
    release_visible_cells();
    for (uint32 row = 0; row < 14; ++row)
    {
        uint32 z = row + map_window.z;
        if (z >= 80)
            continue;
        for (uint32 column = 0; column < 14; ++column)
        {
            uint32 slot = row * 14 + column;
            uint32 x = column + map_window.x;
            if (x < 80 && cell_visibility[slot])
                load_visible_cell(slot, z * 80 + x);
        }
    }
}

static void shift_map_window(uint32 dx, uint32 dz)
{
    FUNCTION_MARKER(0x8002201C, "1.EXE");
    sint32 x = map_window.column - dx, z = map_window.row - dz, i, j, xx, zz, cell, old, world, row;
    uint32 localx, localz, prev, cur;
    if (z < 0)
        z += 14;
    else if (z >= 14)
        z -= 14;
    map_window.row = z;
    if (x < 0)
        x += 14;
    else if (x >= 14)
        x -= 14;
    map_window.column = x;
    zz = z;
    for (j = 0; j < 14; ++j)
    {
        if ((uint32)(j + (sint32)map_window.z) < 80)
        {
            xx = x;
            for (i = 0; i < 14; ++i)
            {
                if ((uint32)(i + (sint32)map_window.x) < 80)
                {
                    cell = 14 * zz + xx;
                    VISIBLE_CELL *visible = &map_window.cells[cell];
                    old = visible->tile;
                    world = 80 * (j + (sint32)map_window.z) + (sint32)map_window.x + i;
                    row = old / 80;
                    localx = old - 80 * row - map_window.x;
                    localz = row - map_window.z;
                    prev = old == -1 || localx >= 14 || localz >= 14 ? 0 : cell_visibility[14 * localz + localx];
                    localx = world % 80 - map_window.x;
                    localz = world / 80 - map_window.z;
                    cur = localx < 14 && localz < 14 ? cell_visibility[14 * localz + localx] : 0;
                    if (!prev && old != -1)
                    {
                        visible->effect_head = 0;
                        if (visible->count)
                        {
                            defer_object_free(visible->reservation);
                            visible->reservation = NULL;
                            visible->count = 0;
                        }
                        visible->tile = -1;
                    }
                    if (old != world && cur)
                        load_visible_cell(cell, world);
                }
                if (++xx == 14)
                    xx = 0;
            }
        }
        if (++zz == 14)
            zz = 0;
    }
}

void hide_map_placement(uint32 packed)
{
    FUNCTION_MARKER(0x800225D8, "1.EXE");
    uint32 tile = packed >> 16, row = tile / 80;
    uint32 x = tile - 80 * row - map_window.x;
    if (x >= 14)
        return;
    uint32 z = row - map_window.z;
    if (z >= 14)
        return;
    sint32 column = (sint32)(x + map_window.column) % 14;
    sint32 ring_row = (sint32)(z + map_window.row) % 14;
    VISIBLE_CELL *cell = &map_window.cells[14 * ring_row + column];
    uint32 idx = packed & 65535;
    if (cell->tile != (sint32)tile || idx >= cell->count || !cell->reservation)
        return;
    cell->entries[idx].dir = 4;
}

static void remember_view_pos(void)
{
    map_window.last_x = map_window.view_x;
    map_window.last_y = map_window.view_y;
    map_window.last_z = map_window.view_z;
}

void update_map_window(const WORLD_VECTOR *camera, uint32 fixed_detail)
{
    FUNCTION_MARKER(0x80021718, "1.EXE");
    if (fixed_detail || map_window.fixed_detail)
    {
        map_window.detail = 3;
        map_window.fixed_detail = fixed_detail;
    }
    else
    {
        uint32 level = detail_levels[frame_ticks][map_window.detail - 1];
        if (level == map_window.pending_detail)
            map_window.detail = level;
        else
            map_window.pending_detail = level;
    }

    ++map_window.stationary_frames;
    uint32 prev_x = map_window.x;
    uint32 prev_z = map_window.z;
    uint32 y = camera->uy;
    uint32 camera_z = camera->uz;
    map_window.view_x = camera->ux;
    map_window.view_y = y;
    map_window.view_z = camera_z;
    uint32 x = ((sint32)(map_window.view_x + 2048) >> 12) - 7;
    camera_control.height = map_window.view_y;
    uint32 z = ((sint32)(map_window.view_z + 2048) >> 12) - 7;
    uint32 dx = prev_x - x;
    uint32 dz = prev_z - z;
    uint32 reload = dx + 13 > 26 || dz + 13 > 26;
    if (!reload && map_window.layer == map_window.requested_layer)
        collect_visible_placements();
    if (dx || dz)
    {
        map_window.x = x;
        map_window.z = z;
        if (reload)
        {
            reload_map_window();
            if (map_window.layer == map_window.requested_layer)
            {
                remember_view_pos();
                collect_visible_placements();
            }
        }
        else
            shift_map_window(dx, dz);
        map_window.stationary_frames = 0;
    }
    if (map_window.layer != map_window.requested_layer)
    {
        map_window.layer = map_window.requested_layer;
        reload_visible_layer();
        remember_view_pos();
        collect_visible_placements();
    }

    uint32 enabled = map_window.stationary_frames;
    remember_view_pos();
    reset_traffic_scan(enabled);
}

void initialize_placement_rots(void)
{
    FUNCTION_MARKER(0x800215A0, "1.EXE");
    memset(map_window.cells, 0, sizeof(map_window.cells));
    invalidate_visible_cells();
    for (sint32 i = 3; i >= 0; --i)
    {
        MODEL_ANGLES angles = {0, (uint16)(i << 10), 0};
        rotate_model(angles, &map_window.dir[i]);
    }
    rotate_model((MODEL_ANGLES){0}, &map_window.proj);
}
