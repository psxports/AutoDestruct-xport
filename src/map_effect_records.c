#include <stdlib.h>

#include "collision_shapes.h"
#include "map_objects.h"
#include "game_time.h"
#include "psx.h"

static void unlink_map_effect(uint32 tile, MAP_EFFECT *effect)
{
    FUNCTION_MARKER(0x80065308, "1.EXE");
    uint32 prev = effect->links & 4095;
    uint32 next = effect->links >> 12 & 4095;
    if (prev)
    {
        MAP_EFFECT *entry = map_effect(prev);
        entry->links = entry->links & 0xFF000FFF | next << 12;
    }
    else
        map_cell_at(tile)->effect_head = (uint16)next;
    if (next)
    {
        MAP_EFFECT *entry = map_effect(next);
        entry->links = entry->links & 0xFFFFF000 | prev;
    }
}

static void link_map_effect(uint32 tile, MAP_EFFECT *effect)
{
    FUNCTION_MARKER(0x800653C4, "1.EXE");
    MAP_CELL *cell = map_cell_at(tile);
    uint32 next = cell->effect_head;
    uint32 id = map_effect_id(effect);
    effect->links = effect->links & 0xFF000000 | next << 12;
    cell->effect_head = (uint16)id;
    if (next)
    {
        MAP_EFFECT *entry = map_effect(next);
        entry->links = entry->links & 0xFFFFF000 | id;
    }
}

uint16 move_map_effect(ACTOR *actor, MODEL_ANGLES angles)
{
    FUNCTION_MARKER(0x80065458, "1.EXE");
    MAP_EFFECT *effect = map_effect(actor->prop.id);
    const WORLD_VECTOR *pos = &actor->draw.pos;
    effect->orientation = effect->orientation & 0x80000000 | (angles.x >> 7 & 31u) << 16 | (angles.y >> 7 & 31u) << 21 | (angles.z >> 7 & 31u) << 26 | (uint16)(0 - pos->uy);
    effect->pos = effect->pos & 0xFF000000 | pos->ux & 4095 | (pos->uz & 4095) << 12;
    uint32 tile = (pos->x >> 12) + 80 * (pos->z >> 12);
    if (tile != actor->prop.tile)
    {
        unlink_map_effect(actor->prop.tile, effect);
        link_map_effect(tile, effect);
    }
    return (uint16)tile;
}

void settle_map_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052C98, "1.EXE");
    WRECK_MOTION *motion = &actor->prop.settling;
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR prev = *pos;
    SHORT_POINT outline[8] = {0};
    uint16 roll = (uint16)settle_roll(&motion->roll, actor);
    uint16 pitch = (uint16)settle_pitch(&motion->pitch);
    rotate_wreck(actor, motion);
    build_col_outline(actor, outline, col_shape_id(actor->draw.model));
    mirror_col_corners(outline);
    motion->vertical += 781 * (frame_ticks << 8);
    pos->uy += (sint32)motion->vertical >> 16;
    if (ground_corner_contact(actor, outline, NULL))
        motion->vertical = 0;
    if (motion->contact - 1u >= 8)
        abort();
    const SHORT_POINT *anchor = &outline[motion->contact - 1];
    motion->dx = (sint16)(motion->anchor_x - anchor->x);
    motion->dz = (sint16)(motion->anchor_z - anchor->z);
    motion->anchor_x = anchor->x;
    motion->anchor_z = anchor->z;
    pos->ux += motion->dx;
    pos->uz += motion->dz;
    if (!pitch && !roll)
        motion->contact = 0xFFFF;
    add_outline_midpoints(outline);
    sweep_wreck(motion, actor, outline, &prev, 0);
}
