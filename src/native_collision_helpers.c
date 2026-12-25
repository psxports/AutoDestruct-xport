#include "mission.h"
#include "sound_voices.h"
#include "map_objects.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "native_call_dispatch.h"

uint32 sub_80045510(uint32 object)
{
    sint32 timer = (sint16)r_u16(object + 114u);
    uint32 result = (uint32)timer - 1u;
    FUNCTION_MARKER(0x80045510u, "1.EXE");
    if (timer > 0)
        w_u16(object + 114u, result);
    else if (timer == 0)
    {
        w_u16(object + 114u, result);
        /* Original 800510C8 is an empty leaf */
        w_u8(object + 14u, 1u);
        result = 0x80029968u;
        w_u32(object, result);
        object->trail_emitter = NULL;
    }
    return result;
}

static uint32 collision_link(uint32 object, uint32 offset)
{
    return mission_actor(r_s16(object + offset));
}

static void collision_detach_chain(uint32 object, uint32 offset)
{
    uint32 current = object;
    if ((sint16)r_u16(current + offset) == -1)
        return;
    do
    {
        uint32 previous, next;
        if ((sint16)r_u16(current + 162u) != -1)
        {
            uint32 owner = collision_link(current, 162u);
            w_u8(owner + 66u, r_u8(owner + 66u) - 1u);
            w_u16(current + 162u, 0xFFFFu);
        }
        w_u8(current + 65u, 0u);
        if (current != object)
        {
            w_u32(current, 0x80045510u);
            w_u16(current + 114u, 4u);
        }
        previous = current;
        next = collision_link(previous, offset);
        if (r_u16(previous + offset) == r_u16(next + offset))
            w_u16(next + offset, 0xFFFFu);
        current = next;
    } while ((sint16)r_u16(current + offset) != -1);
}

uint32 sub_8004D8B4(uint32 object)
{
    ROAD_NODE *model;
    uint32 type, index, group;
    FUNCTION_MARKER(0x8004D8B4u, "1.EXE");
    model = route_node((uint32)(sint32)(sint16)r_u16(object + 172u));
    model->flags &= ~0x200u;
    model = route_node((uint32)(sint32)(sint16)r_u16(object + 174u));
    model->flags &= ~0x200u;
    type = r_u8(object + 197u);
    w_u8(object + 13u, 2u);
    if (type < 7u || (type >= 10u && type != 22u))
        sound_stop_loop(&object->skid_voice);
    if (type != 22u)
        sound_stop_loop(&object->voice);
    w_u16(object + 188u, 0u);
    w_u8(object + 65u, 0u);
    w_u8(object + 64u, 0u);
    w_u16(object + 160u, 0xFFFFu);
    if ((sint16)r_u16(object + 162u) != -1)
    {
        uint32 owner = collision_link(object, 162u);
        if (r_u8(owner + 64u) == 0u)
        {
            w_u8(owner + 66u, r_u8(owner + 66u) - 1u);
            w_u16(object + 162u, 0xFFFFu);
        }
    }
    if (r_u8(object + 67u) != 0u)
    {
        ACTOR *player = mission_actor(mission_targets.primary);
        if (player == object || mission_actor(mission_targets.secondary) == object)
            reset_objectives();
    }
    index = r_u16(object + 70u) == 0u;
    type = r_u8(object + 67u);
    group = type == 1u ? 0u : 1u;
    if (type == 1u || type == 2u)
    {
        --mission_data.vehicles[group][index];
        check_mission_result(index);
    }
    collision_detach_chain(object, 156u);
    collision_detach_chain(object, 158u);
    w_u16(object + 114u, 4u);
    return 4u;
}
