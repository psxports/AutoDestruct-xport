#include "collision_shapes.h"
#include "map_objects.h"
#include "game_time.h"
#include "native_call_dispatch.h"

static void unlink_map_effect(uint32 tile, MAP_EFFECT *effect)
{
    FUNCTION_MARKER(0x80065308, "1.EXE");
    uint32 previous = effect->links & 4095u;
    uint32 next = (effect->links >> 12) & 4095u;
    if (previous)
    {
        MAP_EFFECT *entry = map_effect(previous);
        entry->links = (entry->links & 0xFF000FFFu) | (next << 12);
    }
    else
        map_cell_at(tile)->effect_head = (uint16)next;
    if (next)
    {
        MAP_EFFECT *entry = map_effect(next);
        entry->links = (entry->links & 0xFFFFF000u) | previous;
    }
}

static void link_map_effect(uint32 tile, MAP_EFFECT *effect)
{
    FUNCTION_MARKER(0x800653C4, "1.EXE");
    MAP_CELL *cell = map_cell_at(tile);
    uint32 next = cell->effect_head;
    uint32 id = map_effect_id(effect);
    effect->links = (effect->links & 0xFF000000u) | (next << 12);
    cell->effect_head = (uint16)id;
    if (next)
    {
        MAP_EFFECT *entry = map_effect(next);
        entry->links = (entry->links & 0xFFFFF000u) | id;
    }
}

uint32 move_map_effect(uint32 id, uint32 object, uint32 previous_tile, uint32 angles)
{
    FUNCTION_MARKER(0x80065458, "1.EXE");
    MAP_EFFECT *effect = map_effect(id);
    effect->orientation = (effect->orientation & 0x80000000u) |
        (((r_u16(angles) >> 7) & 31u) << 16) |
        (((r_u16(angles + 2) >> 7) & 31u) << 21) |
        (((r_u16(angles + 4) >> 7) & 31u) << 26) |
        (uint16)(0u - r_u16(object + 24));
    effect->position = (effect->position & 0xFF000000u) |
        (r_u32(object + 20) & 4095u) | ((r_u32(object + 28) & 4095u) << 12);
    uint32 tile = (uint32)(r_s32(object + 20) >> 12) + 80u * (uint32)(r_s32(object + 28) >> 12);
    if (tile != (uint32)(sint32)(sint16)previous_tile)
    {
        unlink_map_effect((uint32)(sint32)(sint16)previous_tile, effect);
        link_map_effect(tile, effect);
    }
    return (uint32)(sint32)(sint16)tile;
}

uint32 sub_80052C98(uint32 object, uint32 motion)
{
    uint32 mark, scratch, contacts, flags, first, second, velocity, selected, value, result;
    FUNCTION_MARKER(0x80052C98, "1.EXE");
    mark = draft_scratch_mark();
    scratch = draft_scratch_adapter(88);
    contacts = scratch + 16;
    flags = scratch + 80;
    w_u32(scratch, r_u32(object + 20));
    w_u32(scratch + 4, r_u32(object + 24));
    w_u32(scratch + 8, r_u32(object + 28));
    first = sub_800514A0(motion + 24, object);
    second = sub_800518C4(motion + 20);
    sub_80051BA4(object, motion);
    build_collision_outline(object, contacts, collision_shape_id(r_u16(object + 32)));
    sub_8002A300(contacts);
    velocity = 781 * (frame_ticks << 8) + r_u32(motion);
    w_u32(motion, velocity);
    w_u32(object + 24, r_u32(object + 24) + (uint32)((sint32)velocity >> 16));
    if ((uint16)sub_80051328(object, contacts, flags))
        w_u32(motion, 0);
    // Original one-based contact indexing can reach the preceding local buffer
    selected = contacts + (((uint32)r_s16(motion + 26) - 1) << 3);
    value = r_u16(motion + 4) - (uint32)r_u16(selected);
    selected = contacts + (((uint32)r_s16(motion + 26) - 1) << 3);
    w_u16(motion + 16, value);
    value = r_u16(motion + 8) - (uint32)r_u16(selected + 4);
    selected = contacts + (((uint32)r_s16(motion + 26) - 1) << 3);
    w_u16(motion + 18, value);
    value = (uint32)r_s16(selected);
    selected = contacts + (((uint32)r_s16(motion + 26) - 1) << 3);
    w_u32(motion + 4, value);
    w_u32(motion + 8, (uint32)r_s16(selected + 4));
    w_u32(object + 20, r_u32(object + 20) + (uint32)r_s16(motion + 16));
    w_u32(object + 28, r_u32(object + 28) + (uint32)r_s16(motion + 18));
    if (!(uint16)second && !(uint16)first)
        w_u16(motion + 26, 0xFFFF);
    sub_80029D44(contacts);
    result = sub_80051A8C(motion, object, contacts, scratch, 0);
    draft_scratch_release(mark);
    return result;
}
