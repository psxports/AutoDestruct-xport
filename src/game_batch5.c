#include "player_state.h"
#include "mission.h"
#include "guidance.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "actor_animation.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include <stdlib.h>
#include "map_objects.h"
#include "object_heap.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

#include "game_scene.h"
uint32 sub_8005A9FC(GameGeometryCallContext *context);
uint32 sub_8002B198(uint32 source, uint32 destination);
uint32 sub_8004F394(uint32 unused, uint32 destination, uint32 count, uint32 incoming_v0);

uint32 sub_8002912C(uint32 object, uint32 mode, GameGeometryCallContext *context);
uint32 sub_800535DC(uint32 object, uint32 first, uint32 second, uint32 third, GameGeometryCallContext *context);
uint32 sub_8005BF3C(uint32 object, GameGeometryCallContext *context);
uint32 sub_8004F394(uint32 unused, uint32 destination, uint32 count, uint32 incoming_v0);
uint32 sub_8002B198(uint32 source, uint32 destination);
uint32 sub_80063888(uint32 object, GameGeometryCallContext *context);
uint32 sub_8002912C(uint32 object, uint32 mode, GameGeometryCallContext *context);
uint32 sub_8004F394(uint32 source, uint32 destination, uint32 count, uint32 incoming_v0);
uint32 sub_8004ED64(uint32 object);
uint32 sub_8004E6A4(uint32 object, uint32 mode, GameGeometryCallContext *context);
uint32 sub_8002B198(uint32 source, uint32 destination);
uint32 sub_800535DC(uint32 object, uint32 mode, uint32 value, uint32 duration, GameGeometryCallContext *context);
uint32 sub_8005BF3C(uint32 object, GameGeometryCallContext *context);
uint32 sub_8004F938(uint32 source, GameGeometryCallContext *context);

uint32 sub_8005A9FC(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8005A9FCu, "1.EXE");
    uint32 frame = context->stack_pointer - 0x30u;
    uint32 count = 0u;
    uint32 x_pointer = 0x80090EE4u;
    uint32 y_pointer = 0x80090EE6u;
    w_u32(frame + 0x2Cu, context->return_address);
    w_u32(frame + 0x28u, context->caller_s4);
    w_u32(frame + 0x24u, context->caller_s3);
    w_u32(frame + 0x20u, context->caller_s2);
    w_u32(frame + 0x1Cu, context->caller_s1);
    w_u32(frame + 0x18u, context->caller_s0);
    if ((sint32)(selected_ammo() << 16u) <= 0)
        select_weapon(31u);
    do
    {
        count += 2u;
        uint32 index = (uint32)((sint32)(selected_weapon() << 16u) >> 14);
        w_u16(frame + 0x10u, r_u16(0x80090E24u + index));
        index = (uint32)((sint32)(selected_weapon() << 16u) >> 14);
        uint32 y = r_u16(0x80090E26u + index);
        w_u16(frame + 0x14u, 8u);
        w_u16(frame + 0x16u, 32u);
        w_u16(frame + 0x12u, (uint16)y);
        DrawSync(0);
        uint32 destination_y = r_u16(y_pointer);
        y_pointer += 4u;
        uint32 destination_x = r_u16(x_pointer);
        x_pointer += 4u;
        MoveImage((PSX_RECT *)psx_addr(frame + 0x10u, sizeof(PSX_RECT)), (sint32)destination_x, (sint32)destination_y);
    } while ((sint32)count < 8);
    context->return_address = r_u32(frame + 0x2Cu);
    context->caller_s4 = r_u32(frame + 0x28u);
    context->caller_s3 = r_u32(frame + 0x24u);
    context->caller_s2 = r_u32(frame + 0x20u);
    context->caller_s1 = r_u32(frame + 0x1Cu);
    context->caller_s0 = r_u32(frame + 0x18u);
    return 0u;
}

uint32 sub_8004F938(uint32 source, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0xC8u;
    uint32 record = frame + 0x28u;
    uint32 object = 0u, index, table, value, value2, value3, result, kind, choice;
    uint32 counter = 0u;
    sint32 signed_value;
    GameGeometryCallContext child = *context;
    GameSceneCallContext scene;
    FUNCTION_MARKER(0x8004F938u, "1.EXE");
    value = r_u32(0x800A62FCu);
    w_u32(frame + 0xB8u, context->caller_s6);
    w_u32(frame + 0xC4u, context->return_address);
    w_u32(frame + 0xC0u, context->caller_fp);
    w_u32(frame + 0xBCu, context->caller_s7);
    w_u32(frame + 0xB4u, context->caller_s5);
    w_u32(frame + 0xB0u, context->caller_s4);
    w_u32(frame + 0xACu, context->caller_s3);
    w_u32(frame + 0xA8u, context->caller_s2);
    w_u32(frame + 0xA4u, context->caller_s1);
    w_u32(frame + 0xA0u, context->caller_s0);
    mission_result = 0u;
    mission_routes = (ROAD_NETWORK){0};
    messages.group = 0u;
    select_mission_target(NULL);
    w_u32(0x800A6ED4u, value);
    child.stack_pointer = frame;
    child.caller_s6 = source;
    reset_mission_state();
    result = 0;
    if (mission_file_bytes < sizeof(MISSION_HEADER))
        abort();
    uint8 *data = psx_addr(value, mission_file_bytes);
    load_mission_header(data);
    w_u32(0x800A6ED4u, value + sizeof(MISSION_HEADER));
    reset_contact_cursor();
    mission_tick_rate = 60;
    create_mission_registry(mission_data.max_id + 2u, 1);
    value = (uint32)mission_data.record_count;
    w_u32(0x800A9748u, 0u);
    clear_visible_targets();
    child.caller_fp = 0u;
    if ((sint32)value <= 0)
        goto finish;
    child.caller_s7 = record;
    child.caller_s5 = 8u;
    child.caller_s4 = 1u;
next_record:
    result = sub_8004F394(child.caller_s6, frame + 0x20u, 4u, result);
    kind = r_u32(frame + 0x20u);
    switch (kind)
    {
        case 1u:
        {
            table = r_u32(0x800A6ED4u);
            uint32 offset = table - r_u32(0x800A62FCu);
            if (offset > mission_file_bytes)
                abort();
            uint32 size = load_mission_player(data + offset, mission_file_bytes - offset, 1);
            w_u32(0x800A6ED4u, table + size);
        }
            goto advance;
        case 2u:
        case 3u:
        case 7u:
        case 9u:
        {
            table = r_u32(0x800A6ED4u);
            uint32 offset = table - r_u32(0x800A62FCu);
            if (offset > mission_file_bytes)
                abort();
            uint32 size = kind == 2 ? load_mission_pickup(data + offset, mission_file_bytes - offset) :
                                      load_mission_trigger(kind, data + offset, mission_file_bytes - offset);
            w_u32(0x800A6ED4u, table + size);
            goto advance;
        }
        case 4u:
        {
            table = r_u32(0x800A6ED4u);
            uint32 offset = table - r_u32(0x800A62FCu);
            if (offset > mission_file_bytes)
                abort();
            uint32 size = bind_mission_message(data + offset, mission_file_bytes - offset);
            w_u32(0x800A6ED4u, table + size);
        }
            goto advance;
        case 5u:
            value = r_u32(0x800A6ED4u);
            w_u32(frame + 0x98u, value);
            result = sub_8004F394(child.caller_s6, child.caller_s7, 64u, result);
            switch (r_s16(frame + 0x40u))
            {
                case 7:
                    child.caller_s1 = record;
                    child.return_address = 0x8005041Cu;
                    result = create_model_actor(364u);
                    object = child.caller_s0 = result;
                    child.caller_s2 = 0x800A8740u;
                    index = 0u;
                    do
                    {
                        w_u8(object + 56u + (uint32)(sint32)(sint16)index, 0u);
                        ++index;
                    } while ((uint16)index < 308u);
                    w_u8(object + 34u, child.caller_s5);
                    value = scene_model_id(4);
                    w_u32(object, 0x8004F2F8u);
                    w_u16(object + 32u, value);
                    child.return_address = 0x80050480u;
                    place_mission_actor(object, child.caller_s1);
                    value = r_u16(object + 32u);
                    value = collision_shape_id(value);
                    value = (uint16)collision_shape(value)->height;
                    w_u32(object + 24u, r_u32(object + 24u) - (uint32)((sint32)(value << 16u) >> 17));
                    if (r_u16(child.caller_s1 + 26u) >= 4u)
                        w_u16(child.caller_s1 + 26u, child.caller_s4);
                    value = ((uint32)r_s16(child.caller_s1 + 24u) << 2u) + (uint32)r_s16(child.caller_s1 + 26u);
                    w_u16(object + 178u, r_u16(child.caller_s2 + (value << 1u) - 18u));
                    value = scene_model_id(20);
                    w_u8(object + 338u, child.caller_s5);
                    w_u16(object + 336u, value);
                    child.return_address = 0x80050524u;
                    attach_actor_models(object, 1u);
                    child.return_address = 0x8005052Cu;
                    sub_8004ED64(object);
                    goto type5_bind;
                case 8:
                case 9:
                    child.caller_s1 = record;
                    child.return_address = 0x80050540u;
                    result = create_model_actor(300u);
                    object = child.caller_s0 = result;
                    child.caller_s3 = 0x800A8740u;
                    index = object + 56u;
                    do
                    {
                        w_u8(index, 0u);
                        ++index;
                        child.caller_s2 = object + 20u;
                    } while (index < object + 300u);
                    w_u8(object + 34u, child.caller_s5);
                    value = r_u16(0x800A5FF8u + ((uint32)r_s16(child.caller_s1 + 24u) << 1u));
                    value = scene_model_id(value);
                    w_u32(object, 0x8004EC84u);
                    w_u16(object + 32u, value);
                    child.return_address = 0x800505B0u;
                    place_mission_actor(object, child.caller_s1);
                    w_u32(object + 24u, r_u32(object + 24u) - 1200u);
                    if (r_u16(child.caller_s1 + 26u) >= 4u)
                        w_u16(child.caller_s1 + 26u, child.caller_s4);
                    value = ((uint32)r_s16(child.caller_s1 + 24u) << 2u) + (uint32)r_s16(child.caller_s1 + 26u);
                    w_u16(object + 178u, r_u16(child.caller_s3 + (value << 1u) - 18u));
                    value = scene_model_id(18);
                    w_u8(object + 214u, child.caller_s5);
                    w_u16(object + 212u, value);
                    value = scene_model_id(19);
                    w_u8(object + 250u, child.caller_s5);
                    w_u16(object + 248u, value);
                    child.return_address = 0x8005062Cu;
                    attach_actor_models(object, 2u);
                    child.return_address = 0x8005063Cu;
                    result = terrain_height(child.caller_s2, frame + 0x68u, frame + 0x70u, NULL);
                    child.return_address = 0x8005064Cu;
                    start_altitude_change(object, 0u - result - 1200u);
                    child.return_address = 0x80050658u;
                    sub_8004E6A4(object, 0u, &child);
                    w_u32(object + 276u, 0u);
                    goto type5_common;
                case 22:
                case 23:
                case 24:
                    child.caller_s2 = record;
                    child.return_address = 0x8005066Cu;
                    result = create_model_actor(572u);
                    object = child.caller_s0 = result;
                    index = 0u;
                    do
                    {
                        w_u8(object + 56u + (uint32)(sint32)(sint16)index, 0u);
                        ++index;
                    } while ((uint16)index < 516u);
                    w_u8(object + 34u, child.caller_s5);
                    signed_value = r_s16(child.caller_s2 + 24u);
                    choice = 1u;
                    if (signed_value == 23)
                        choice = r_s16(child.caller_s2 + 28u) ? 5u : 3u;
                    else if (signed_value == 24)
                        choice = r_s16(child.caller_s2 + 28u) ? 6u : 4u;
                    else if (signed_value == 22)
                        choice = r_s16(child.caller_s2 + 28u) ? 2u : 1u;
                    animation_set_parts(object, choice, (uint8)child.caller_s5);
                    w_u32(object, 0x8004E3F0u);
                    child.return_address = 0x800507ECu;
                    place_mission_actor(object, child.caller_s2);
                    child.caller_s1 = object + 200u;
                    object->animation.state = 6;
                    child.return_address = 0x80050808u;
                    attach_actor_models(object, 10u);
                    if (r_u16(child.caller_s2 + 26u) >= 4u)
                        w_u16(child.caller_s2 + 26u, child.caller_s4);
                    w_u16(object + 178u, r_u16(0x800A61C0u + ((uint32)r_s16(child.caller_s2 + 26u) << 1u)));
                    value = animation_height(object->animation.state, object->animation.time);
                    w_u32(object + 24u, r_u32(object + 24u) - value);
                    child.return_address = 0x80050878u;
                    animation_pose(object, 0u);
                    w_u16(child.caller_s7 + 24u, 22u);
                    goto type5_common;
                default:
                    child.caller_s1 = record;
                    child.return_address = 0x80050890u;
                    result = create_model_actor(328u);
                    object = child.caller_s0 = result;
                    child.caller_s2 = 0x800A8740u;
                    index = 0u;
                    do
                    {
                        w_u8(object + 56u + (uint32)(sint32)(sint16)index, 0u);
                        ++index;
                    } while ((uint16)index < 272u);
                    w_u8(object + 34u, child.caller_s5);
                    if (r_s16(child.caller_s1 + 24u) == (sint32)child.caller_s4)
                        w_u16(child.caller_s1 + 24u, 2u);
                    value = r_u16(0x800A5FF8u + ((uint32)r_s16(child.caller_s1 + 24u) << 1u));
                    value = scene_model_id(value);
                    w_u32(object, 0x8004D874u);
                    w_u16(object + 32u, value);
                    child.return_address = 0x80050924u;
                    place_mission_actor(object, child.caller_s1);
                    value = r_u16(object + 32u);
                    value = collision_shape_id(value);
                    value = (uint16)collision_shape(value)->height;
                    w_u32(object + 24u, r_u32(object + 24u) - (uint32)((sint32)(value << 16u) >> 17));
                    if (r_u16(child.caller_s1 + 26u) >= 4u)
                        w_u16(child.caller_s1 + 26u, child.caller_s4);
                    if (r_u32(0x800A9760u) != 0u && r_u32(0x800A9764u) == 4u)
                        value = 0xFA00u;
                    else
                    {
                        value = ((uint32)r_s16(child.caller_s1 + 24u) << 2u) + (uint32)r_s16(child.caller_s1 + 26u);
                        value = r_u16(child.caller_s2 + (value << 1u) - 18u);
                    }
                    w_u16(object + 178u, value);
                    w_u8(object + 324u, 255u);
                    w_u32(object + 8u, 0u);
                    if (r_u16(0x800A5FF8u + ((uint32)r_s16(child.caller_s1 + 24u) << 1u)) == 6u)
                        w_u32(object + 8u, 255u);
                type5_bind:
                    child.return_address = 0x80050A14u;
                    sub_8002B198(object, object + 200u);
                    goto type5_common;
            }
        type5_common:
            bind_mission_actor(r_s16(frame + 0x34u), object);
            w_u8(object + 196u, r_u8(frame + 0x46u));
            w_u8(object + 197u, r_u8(frame + 0x40u));
            object->next_id = (sint16)r_u16(frame + 0x64u);
            value = r_u16(frame + 0x66u);
            object->mission_pending = child.caller_s4;
            object->blockers = child.caller_s4;
            object->previous_id = (sint16)value;
            object->mission_id = (sint16)r_u16(frame + 0x34u);
            if (r_s16(frame + 0x66u) == -1)
            {
                if (r_u8(frame + 0x51u))
                    object->blockers = 0u;
                if (r_u8(frame + 0x55u))
                    w_u8(object + 14u, r_u8(object + 14u) | 2u);
                add_mission_target(object);
            }
            if (r_u8(frame + 0x50u))
                w_u8(object + 14u, r_u8(object + 14u) | 8u);
            w_u16(object + 160u, r_u16(frame + 0x4Cu));
            w_u16(object + 162u, r_u16(frame + 0x4Eu));
            object->mission_role = r_u8(frame + 0x54u);
            w_u16(object + 164u, r_u16(frame + 0x4Au));
            object->armor = (uint16)((((uint32)r_s16(frame + 0x3Au) - 1u) << 8u) | 255u);
            value = r_u16(frame + 0x44u);
            w_u16(object + 56u, 2u);
            object->team = (sint16)value;
            w_u16(object + 58u, r_u16(frame + 0x36u));
            w_u16(object + 166u, r_u16(frame + 0x36u));
            for (index = 0u; index < 4u; ++index)
                object->events[index] = r_s16(child.caller_s7 + 48u + index * 2u);
            w_u16(object + 170u, 5u);
            w_u8(object + 87u, child.caller_s4);
            w_u8(object + 198u, child.caller_s5);
            w_u8(object + 194u, 255u);
            w_u32(object + 148u, r_u32(r_u32(frame + 0x98u) + 20u));
            w_u8(object + 13u, child.caller_s5);
            object->team = r_s16(frame + 0x44u);
            if (!r_s16(frame + 0x44u))
            {
                w_u8(object + 13u, 7u);
                if (!scene_actors.mission_target)
                    select_mission_target(object);
            }
            value = r_u16(frame + 0x48u);
            w_u32(object + 144u, 0u);
            w_u16(object + 192u, value);
            if (r_s16(frame + 0x48u))
                w_u32(object + 144u, r_u32(frame + 0x98u) + 64u);
            value = (90u - (uint32)r_s16(frame + 0x38u)) << 12u;
            w_u32(object + 16u, 0x80090A84u);
            w_u16(object + 182u, (uint32)((sint32)value / 360) & 0xFFFu);
            value = r_u32(object + 20u);
            value2 = r_u32(object + 24u);
            value3 = r_u32(object + 28u);
            w_u32(object + 116u, value);
            w_u32(object + 120u, value2);
            w_u32(object + 124u, value3);
            value = r_u32(object + 20u);
            value2 = r_u32(object + 24u);
            value3 = r_u32(object + 28u);
            w_u32(object + 128u, value);
            w_u32(object + 132u, value2);
            w_u32(object + 136u, value3);
            scene.stack_pointer = frame;
            scene.return_address = 0x80050CA8u;
            scene.caller_s0 = child.caller_s0;
            make_scene_rotation(0u, (uint32)r_s16(object + 182u) + 2048u, 0u, object + 36u);
            child.caller_s0 = scene.caller_s0;
            if (r_s16(object + 164u) == -1)
                w_u16(object + 164u, 0u);
            if (r_s16(frame + 0x66u) == -1 && r_s16(frame + 0x40u) == 16)
            {
                w_u32(frame + 0x10u, 450u);
                w_u32(frame + 0x14u, 400u);
                value = (uint32)object->mission_id;
                w_u32(frame + 0x18u, value);
                child.return_address = 0x80050D04u;
                sub_800535DC(object, 1u, 167u, 500u, &child);
            }
            value = r_u16(frame + 0x48u);
            value = ((value & 1u) + (uint32)(sint32)(sint16)value) << 1u;
            w_u32(0x800A6ED4u, r_u32(0x800A6ED4u) + value);
            if (scene_actors.mission_target == object && r_u32(0x800A8690u))
            {
                select_camera_target(scene_actors.mission_target);
                child.return_address = 0x80050D5Cu;
                sub_8005BF3C(scene_actors.mission_target, &child);
            }
            goto advance;
        case 6u:
        {
            table = r_u32(0x800A6ED4u);
            uint32 offset = table - r_u32(0x800A62FCu);
            if (offset > mission_file_bytes)
                abort();
            uint32 size = bind_mission_list(data + offset, mission_file_bytes - offset);
            w_u32(0x800A6ED4u, table + size);
        }
            goto advance;
        case 8u:
            result = sub_8004F394(child.caller_s6, record, 4u, result);
            value = (uint32)r_s16(frame + 0x28u);
            table = r_u32(0x800A6ED4u);
            {
                uint32 offset = table - r_u32(0x800A62FCu);
                if (offset > mission_file_bytes)
                    abort();
                uint32 remaining = mission_file_bytes - offset;
                uint32 size = bind_mission_routes(data + offset, remaining, value);
                w_u32(0x800A6ED4u, table + size);
            }
            goto advance;
        default:
            goto advance;
    }
advance:
    ++child.caller_fp;
    if ((sint32)(sint16)child.caller_fp < mission_data.record_count)
        goto next_record;
finish:
    if (!mission_targets.player)
    {
        uint32 offset = r_u32(0x800A6ED4u) - r_u32(0x800A62FCu);
        if (offset > mission_file_bytes)
            abort();
        load_mission_player(data + offset, mission_file_bytes - offset, 0);
    }
    result = (uint32)mission_data.time_limit;
    mission_seconds = 0;
    mission_gates[0] = 1;
    mission_gates[1] = 1;
    mission_gates[2] = 1;
    mission_gates[3] = 1;
    create_mission_timer();
    context->return_address = r_u32(frame + 0xC4u);
    context->caller_fp = r_u32(frame + 0xC0u);
    context->caller_s7 = r_u32(frame + 0xBCu);
    context->caller_s6 = r_u32(frame + 0xB8u);
    context->caller_s5 = r_u32(frame + 0xB4u);
    context->caller_s4 = r_u32(frame + 0xB0u);
    context->caller_s3 = r_u32(frame + 0xACu);
    context->caller_s2 = r_u32(frame + 0xA8u);
    context->caller_s1 = r_u32(frame + 0xA4u);
    context->caller_s0 = r_u32(frame + 0xA0u);
    return result;
}

uint32 sub_8004F394(uint32 unused, uint32 destination, uint32 count, uint32 incoming_v0)
{
    uint32 result = incoming_v0;
    FUNCTION_MARKER(0x8004F394u, "1.EXE");
    if ((sint32)count > 0)
    {
        uint32 end = destination + count;
        do
        {
            uint32 source = r_u32(0x800A6ED4u);
            w_u32(0x800A6ED4u, source + 1u);
            w_u8(destination, r_u8(source));
            ++destination;
            result = (sint32)destination < (sint32)end;
        } while (result != 0u);
    }
    return result;
}

uint32 sub_8002912C(uint32 object, uint32 mode, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8002912Cu, "1.EXE");
    uint32 frame = context->stack_pointer - 0x28u;
    GameGeometryCallContext child = *context;
    w_u32(frame + 0x18u, context->caller_s0);
    child.caller_s0 = object;
    w_u32(0x800A56C0u, 60u);
    w_u32(frame + 0x20u, context->return_address);
    w_u32(frame + 0x1Cu, context->caller_s1);
    w_u32(object, 0x800290B8u);
    w_u32(object + 0x10u, 0x8008B858u);
    uint32 index = r_u16(object + 0x20u);
    child.caller_s1 = mode;
    w_u16(object + 0x38u, 0u);
    uint32 entry = collision_shape_id(index);
    child.stack_pointer = frame;
    child.return_address = 0x800291B4u;
    scale_collision_shape(entry);
    object = child.caller_s0;
    uint32 selected = collision_shape_id(r_u16(object + 0x20u));
    w_u32(object + 0x224u, 0x10000u);
    uint32 value = (uint16)scaled_collision_shape(selected)->length;
    value = (uint32)((sint32)(value << 16) >> 24);
    uint32 v3 = (value << 2) + value;
    value = (uint32)((sint32)(v3 << 24) >> 8);
    uint32 product = (uint32)((sint64)(sint32)value * 110);
    w_u32(object + 0x1FCu, v3 << 8);
    v3 = r_u32(object + 0x1FCu);
    value = (uint32)((sint32)product >> 16);
    v3 -= value;
    w_u32(object + 0x20Cu, value);
    w_u32(object + 0x210u, v3);
    value = (uint32)(sint32)collision_shape(selected)->width;
    uint32 first, second;
    uint32 square = (uint32)((sint64)(sint32)value * (sint32)value);
    value = r_u32(object + 0x1FCu);
    square += (uint32)((sint64)(sint32)value * (sint32)value);
    sint64 full_product = (sint64)(sint32)square * (sint32)0xA0A0A0A1u;
    value = (uint32)((uint64)full_product >> 32);
    value += square;
    value = (uint32)((sint32)value >> 10) - (uint32)((sint32)square >> 31);
    w_u32(object + 0x200u, value);
    child.return_address = 0x800292A8u;
    sub_8002B198(object, object + 0x58u);
    object = child.caller_s0;
    for (uint32 i = 0u; i < 4u; ++i)
    {
        w_u8(object + i * 0x24u + 0x10Eu, 11u);
        value = scene_model_id(14);
        w_u16(object + i * 0x24u + 0x10Cu, (uint16)value);
    }
    first = r_u32(object + 0x14u);
    second = r_u32(object + 0x18u);
    uint32 third = r_u32(object + 0x1Cu);
    w_u32(object + 0xE8u, first);
    w_u32(object + 0xECu, second);
    w_u32(object + 0xF0u, third);
    first = r_u32(object + 0x14u);
    second = r_u32(object + 0x18u);
    third = r_u32(object + 0x1Cu);
    w_u32(object + 0xF4u, first);
    w_u32(object + 0xF8u, second);
    w_u32(object + 0xFCu, third);
    w_u8(object + 0x244u, 1u);
    w_u32(object + 0x1F4u, 0x10000u);
    w_u8(0x800A7E30u, 0u);
    value = (uint32)(sint32)(sint16)(uint16)engine_speed();
    v3 = (value << 3) + value;
    v3 = (v3 << 3) - value;
    v3 = (v3 << 3) + value;
    v3 = (v3 << 3) - value;
    v3 <<= 2;
    player_state.speed_limit = v3;
    for (uint32 i = 0u; i < 2u; ++i)
    {
        w_u8(object + i * 0x24u + 0x19Eu, 8u);
        value = scene_model_id(168);
        w_u16(object + i * 0x24u + 0x19Cu, (uint16)value);
    }
    child.return_address = 0x800293B8u;
    attach_actor_models(object, 6u);
    object = child.caller_s0;
    w_u16(object + 0x23Eu, 0x4000u);
    w_u16(object + 0x242u, 0x4000u);
    w_u16(0x800A6C04u, 0u);
    w_u16(0x800A6C06u, 0u);
    w_u16(0x800A8704u, 0u);
    w_u16(0x800A8706u, 0u);
    v3 = r_u32(object + 0x204u);
    w_u16(0x800A56A4u, 0u);
    w_u32(0x800A569Cu, 0u);
    w_u16(0x800A56A0u, 0u);
    w_u16(0x800A56A2u, 0u);
    impact_scale = 0u;
    vehicle_audio.skid = -1;
    vehicle_audio.skid_sample = (sint16)(0u);
    w_u32(0x800A56BCu, 0u);
    value = ((v3 << 2) + v3) << 3;
    value = ((value + v3) << 2) - v3;
    v3 = (uint16)player_state.health;
    value >>= 14;
    w_u16(object + 0x230u, (uint16)value);
    w_u16(0x800A632Cu, (uint16)value);
    w_u16(object + 0x3Au, (uint16)v3);
    first = r_u32(object + 0xF4u);
    second = r_u32(object + 0xF8u);
    third = r_u32(object + 0xFCu);
    w_u32(0x800A6C08u, first);
    w_u32(0x800A6C0Cu, second);
    w_u32(0x800A6C10u, third);
    value = r_u32(object + 0x244u);
    w_u32(0x800A5754u, 0u);
    w_u32(0x800A56C8u, (value & 0x0C000000u) != 0u ? 1u : 0u);
    if (r_u32(0x800A8690u) != 0u)
    {
        w_u8(object + 0xEu, 1u);
        w_u32(object, 0x80029968u);
        w_u32(0x800A56C8u, 0u);
    }
    index = r_u16(object + 0x20u);
    value = (uint32)(sint32)(sint16)scene_model_id(13);
    if (index == value)
    {
        child.return_address = 0x800294CCu;
        sub_80063888(object, &child);
    }
    object = child.caller_s0;
    if (r_u32(0x800A9760u) == 1u)
    {
        value = r_u32(0x800A9764u) == 4u ? 0x215520u : 0x378DE0u;
        player_state.speed_limit = value;
        object->trail_emitter = NULL;
    }
    uint32 result = player_state.speed_limit;
    player_state.base_speed = result;
    child.return_address = r_u32(frame + 0x20u);
    child.caller_s1 = r_u32(frame + 0x1Cu);
    child.caller_s0 = r_u32(frame + 0x18u);
    child.stack_pointer = context->stack_pointer;
    *context = child;
    return result;
}

uint32 sub_8002B198(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x8002B198u, "1.EXE");
    uint32 index = 4u;
    do
    {
        --index;
        uint32 entry = destination + ((uint32)(sint32)(sint16)index << 4u);
        uint32 value = r_u16(source + 0x18u);
        uint32 flags = r_u32(entry + 0xCu);
        w_u16(entry + 8u, 0x1FFFu);
        w_u16(entry + 6u, 0u);
        w_u16(entry + 2u, (uint16)value);
        w_u16(entry, (uint16)value);
        w_u16(entry + 4u, (uint16)value);
        uint32 packed = r_u32(entry + 8u);
        w_u32(entry + 0xCu, flags & 0xF0000000u);
        w_u32(entry + 8u, packed & 0xFFF0FFFFu);
    } while ((sint16)index > 0);
    w_u8(destination + 0x43u, 1u);
    w_u8(destination + 0x42u, 0u);
    w_u16(destination + 0x40u, r_u16(source + 0x18u));
    uint32 result = r_u32(source + 0x18u);
    w_u32(destination + 0x44u, result);
    return result;
}

#include "game_scene.h"
uint32 sub_8004E6A4(uint32 object, uint32 angle, GameGeometryCallContext *context);
uint32 sub_80037150(GameGeometryCallContext *context);
uint32 camera_offset(uint32 first, uint32 second, uint32 destination);
uint32 camera_offset(uint32 first, uint32 second, uint32 destination);
uint32 sub_8005BF3C(uint32 object, GameGeometryCallContext *context);
void xport_gte_mvmva(uint32 command);
uint32 sub_8005B70C(uint32 source, uint32 entry_sp);
uint32 sub_80063888(uint32 object, GameGeometryCallContext *context);

uint32 sub_80063888(uint32 object, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result, value;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x80063888u, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    child.caller_s0 = object;
    w_u32(frame + 0x14u, context->return_address);
    child.stack_pointer = frame;
    child.return_address = 0x800638A4u;
    result = create_child_model(56u, child.caller_s0);
    w_u8(result + 34u, 9u);
    w_u16(result + 32u, scene_model_id(218));
    w_u32(result + 20u, r_u32(child.caller_s0 + 20u));
    w_u32(result + 24u, r_u32(child.caller_s0 + 24u));
    value = r_u32(child.caller_s0 + 28u);
    w_u32(result, 0x80063904u);
    w_u32(result + 28u, value);
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->caller_fp = child.caller_fp;
    context->return_address = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_8005BF3C(uint32 object, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x48u;
    uint32 a, b, c, d, e, f, result, angle;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005BF3Cu, "1.EXE");
    w_u32(frame + 0x3Cu, context->caller_s1);
    child.caller_s1 = object;
    w_u32(frame + 0x38u, context->caller_s0);
    GAME_ROTATION matrix = {0};
    angle = (uint32)(sint32)(sint16)r_u16(0x800A632Cu);
    w_u32(frame + 0x40u, context->return_address);
    make_yaw_rotation(angle, &matrix);
    child.caller_s1 += 20u;
    child.caller_s0 = 0x800A7E54u;
    SHORT_POINT offset = {.words = {r_u32(0x800A7E70u), r_u32(0x800A7E74u)}};
    transform_short_point(&matrix, child.caller_s1, &offset, child.caller_s0);
    a = r_u32(0x800A7E54u);
    b = r_u32(0x800A7E58u);
    c = r_u32(0x800A7E5Cu);
    d = (uint32)(sint32)(sint16)r_u16(0x800A7E60u);
    e = (uint32)(sint32)(sint16)r_u16(0x800A7E62u);
    f = (uint32)(sint32)(sint16)r_u16(0x800A7E64u);
    camera_view.pos[0] = a;
    camera_view.pos[1] = b;
    camera_view.pos[2] = c;
    w_u32(0x800A7ED4u, d);
    w_u32(0x800A7ED8u, e);
    w_u32(0x800A7EDCu, f);
    camera_offset(child.caller_s1, child.caller_s0, frame + 0x10u);
    a = r_u32(frame + 0x10u);
    b = r_u32(frame + 0x18u);
    child.caller_s0 = r_u32(frame + 0x14u);
    result = vector_length(a, b);
    result = vector_length(result, child.caller_s0);
    angle = r_u16(0x800A632Cu);
    b = camera_view.pos[1];
    w_u16(0x800A7ED0u, result);
    w_u16(0x800A7E7Au, 10000u);
    camera_view.roll = 0;
    camera_view.override_yaw = 0;
    w_u16(0x800A7ECAu, angle);
    camera_view.listener_yaw = angle;
    w_u32(0x800A84E8u, b);
    child.stack_pointer = frame;
    child.return_address = 0x8005C05Cu;
    result = sub_8005B70C(child.caller_s1, child.stack_pointer);
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->caller_fp = child.caller_fp;
    context->return_address = r_u32(frame + 0x40u);
    context->caller_s1 = r_u32(frame + 0x3Cu);
    context->caller_s0 = r_u32(frame + 0x38u);
    return result;
}

uint32 sub_8005B70C(uint32 source, uint32 entry_sp)
{
    FUNCTION_MARKER(0x8005B70Cu, "1.EXE");
    uint32 first = r_u32(source);
    uint32 baseline = camera_view.pos[0];
    uint32 frame = entry_sp - 0x10u;
    first -= baseline;
    w_u32(frame, first);
    uint32 second = r_u32(source + 4u);
    baseline = camera_view.pos[1];
    second -= baseline;
    w_u32(frame + 4u, second);
    uint32 result = r_u32(source + 8u);
    baseline = camera_view.pos[2];
    camera_view.direction[0] = first;
    camera_view.direction[1] = second;
    result -= baseline;
    w_u32(frame + 8u, result);
    camera_view.direction[2] = result;
    return result;
}

uint32 sub_8004E6A4(uint32 object, uint32 angle, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8004E6A4u, "1.EXE");
    uint32 frame = context->stack_pointer - 0x28u;
    w_u32(frame + 0x20u, context->caller_s2);
    w_u32(frame + 0x24u, context->return_address);
    w_u32(frame + 0x1Cu, context->caller_s1);
    w_u32(frame + 0x18u, context->caller_s0);
    uint32 difference = (r_u16(object + 0xB6u) - angle) & 0xFFFu;
    if (difference >= 0x801u)
        difference |= 0xF000u;
    uint32 first = r_u32(object + 0x64u);
    uint32 second = r_u32(object + 0x68u);
    uint32 distance = vector_length(first, second);
    uint32 result = approach_angle((uint32)r_s16(object + 0xBAu), distance >> 6u, 4u);
    uint32 target = 0u - (uint32)(sint32)(sint16)difference;
    target += target << 1u;
    uint32 current = (uint32)r_s16(object + 0xB8u);
    w_u16(object + 0xBAu, (uint16)result);
    result = approach_angle(current, target, 4u);
    uint32 z = (uint32)(sint32)(sint16)result;
    uint32 x = (uint32)r_s16(object + 0xBAu);
    uint32 y = (uint32)r_s16(object + 0xB6u);
    w_u16(object + 0xB8u, (uint16)result);
    GameSceneCallContext scene;
    scene.stack_pointer = frame;
    scene.return_address = 0x8004E744u;
    scene.caller_s0 = object + 0x24u;
    make_scene_rotation(x, y + 0x800u, z, object + 0x24u);
    const SHORT_POINT rear = {{0, -240, -520, 0}};
    transform_short_point(object + 0x24u, object + 0x14u, &rear, object + 0xC8u);
    uint32 rotated_angle = r_u16(object + 0x110u) - 0x200u;
    w_u16(object + 0x110u, (uint16)rotated_angle);
    make_yaw_rotation((uint32)(sint32)(sint16)rotated_angle, object + 0xD8u);
    apply_loaded_rotation(object + 0xD8u, object + 0xD8u);
    const SHORT_POINT front = {{60, -100, 780, 0}};
    transform_next_point(&front, object + 0xECu);
    make_pitch_rotation((uint32)r_s16(object + 0x110u), object + 0xFCu);
    apply_loaded_rotation(object + 0xFCu, object + 0xFCu);
    context->return_address = r_u32(frame + 0x24u);
    context->caller_s2 = r_u32(frame + 0x20u);
    context->caller_s1 = r_u32(frame + 0x1Cu);
    context->caller_s0 = r_u32(frame + 0x18u);
    return 0;
}

uint32 sub_80037150(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x80037150u, "1.EXE");
    uint32 frame = context->stack_pointer - 0x28u;
    uint32 attempts = 0u;
    uint32 result;
    w_u32(frame + 0x18u, context->caller_s0);
    w_u32(frame + 0x1Cu, context->caller_s1);
    w_u8(frame + 0x10u, 0x68u);
    w_u32(frame + 0x20u, context->return_address);
    w_u8(frame + 0x11u, 1u);
    do
    {
        result = (uint32)CdControlB(14u, (uint8 *)psx_addr(frame + 0x10u, 8u), NULL);
        w_u32(0x800A7BE0u, result);
        if (result == 1u)
            break;
        VSync(3);
        ++attempts;
        result = (sint32)attempts < 10 ? 1u : 0u;
    } while (result != 0u);
    context->return_address = r_u32(frame + 0x20u);
    context->caller_s1 = r_u32(frame + 0x1Cu);
    context->caller_s0 = r_u32(frame + 0x18u);
    return result;
}
