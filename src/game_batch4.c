#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "map_objects.h"
#include "object_heap.h"
#include "map_window.h"
#include "ambient_spawn.h"
#include "game_random.h"
#include <string.h>

#include "game_time.h"
#include "game_trig.h"
#include "controller.h"
#include "psx.h"
#include "native_debug_memory.h"

#include "game_scene.h"


uint32 sub_80057AB0(GameGeometryCallContext *context);

uint32 sub_80041C9C(uint32 destination, uint32 flags, uint32 width, uint32 height, GameGeometryCallContext *context);
void sub_80041DB4(uint32 destination, uint32 x, uint32 y, uint32 rotation);
void sub_80058418(GameGeometryCallContext *context);
uint32 sub_8005982C(GameGeometryCallContext *context);
void nullsub_10(void);
uint32 sub_80057C7C(GameGeometryCallContext *context);
uint32 sub_80041DE0(uint32 object, uint32 x, uint32 y);
uint32 sub_8005E818(void);
uint32 sub_80059610(GameGeometryCallContext *context);
uint32 sub_8003C394(GameGeometryCallContext *context);
uint32 sub_80057AB0(GameGeometryCallContext *context);

uint32 sub_80041DE0(uint32 object, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80041DE0u, "1.EXE");
    w_u16(object + 0x18u, 0x1000u);
    w_u16(object + 0x1Au, 0x1000u);
    w_u16(object + 0x14u, x);
    w_u16(object + 0x16u, y);
    return 0x1000u;
}

uint32 sub_8005E818(void)
{
    uint32 count = 7u, offset = 70u, source = 0x80091074u;
    uint32 index, value;
    FUNCTION_MARKER(0x8005E818u, "1.EXE");
    do
    {
        index = (uint32)(sint32)(sint16)r_u16(source);
        offset -= 10u;
        value = (uint32)(sint32)(sint16)scene_model_id(index);
        --count;
        w_u16(0x800A9890u + offset, value);
        value = r_u8(0x80091078u + count);
        w_u16(0x800A9894u + offset, 202u);
        w_u16(0x800A9892u + offset, value);
        source -= 2u;
    } while ((sint32)count > 0);
    w_u16(0x800A9894u, 0x6D6u);
    return 0x6D6u;
}

uint32 sub_80059610(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 pointer, index, result;
    FUNCTION_MARKER(0x80059610u, "1.EXE");
    w_u16(frame + 0x10u, 0x2B0u);
    w_u16(frame + 0x12u, 0x1E0u);
    w_u16(frame + 0x14u, 32u);
    w_u32(frame + 0x18u, context->return_address);
    w_u16(frame + 0x16u, 1u);
    DrawSync(0);
    StoreImage((PSX_RECT *)psx_addr(frame + 0x10u, sizeof(PSX_RECT)), (uint32 *)psx_addr(0x800A71C8u, 1u));
    w_u16(frame + 0x10u, 0x2D0u);
    DrawSync(0);
    StoreImage((PSX_RECT *)psx_addr(frame + 0x10u, sizeof(PSX_RECT)), (uint32 *)psx_addr(0x800A7248u, 1u));
    DrawSync(0);
    pointer = 0x800A73C4u;
    for (index = 0u; index < 64u; ++index)
    {
        w_u32(pointer, 0u);
        pointer -= 4u;
    }
    w_u16(frame + 0x12u, 0x1E0u);
    w_u16(frame + 0x10u, 0x2B0u);
    w_u16(frame + 0x14u, 64u);
    DrawSync(0);
    LoadImagePSX((PSX_RECT *)psx_addr(frame + 0x10u, sizeof(PSX_RECT)), (uint32 *)psx_addr(0x800A72C8u, 1u));
    result = (uint32)DrawSync(0);
    context->return_address = r_u32(frame + 0x18u);
    return result;
}

void activate_map(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x800651ACu, "1.EXE");
    map_objects.number = *map_objects.map_number;
    map_objects.disabled_count = 0;
    GameGeometryCallContext child = *context;
    child.stack_pointer -= 0x18u;
    child.return_address = 0x80065210u;
    initialize_placement_rotations();
}

uint32 sub_8003C394(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result;
    GameGeometryCallContext child = *context;
    GameSceneCallContext scene;
    FUNCTION_MARKER(0x8003C394u, "1.EXE");
    w_u32(frame + 0x10u, context->return_address);
    seed_game_random(0u);
    child.stack_pointer = frame;
    child.return_address = 0x8003C3ACu;
    reset_traffic_links();
    child.return_address = 0x8003C3B4u;
    initialize_background_model();
    child.return_address = 0x8003C3BCu;
    sub_80057AB0(&child);
    scene.stack_pointer = frame;
    scene.return_address = 0x8003C3C4u;
    scene.caller_s0 = child.caller_s0;
    result = initialize_lighting(1u);
    context->caller_s0 = scene.caller_s0;
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_80057AB0(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x48u;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x80057AB0u, "1.EXE");
    w_u32(frame + 0x28u, context->caller_s0);
    child.caller_s0 = 1u;
    w_u32(frame + 0x2Cu, context->caller_s1);
    child.caller_s1 = 0x800A7148u;
    previews.hud = (MODEL_PREVIEW){{0, 0, 0xD48}, {0, 0, 0xC00}};
    w_u32(frame + 0x44u, context->return_address);
    w_u32(frame + 0x40u, context->caller_s6);
    w_u32(frame + 0x3Cu, context->caller_s5);
    w_u32(frame + 0x38u, context->caller_s4);
    w_u32(frame + 0x34u, context->caller_s3);
    w_u32(frame + 0x30u, context->caller_s2);
    child.stack_pointer = frame;
    do
    {
        child.caller_s6 = 5u;
        child.caller_s5 = 192u;
        child.caller_s4 = 20u;
        child.caller_s3 = 368u;
        child.caller_s2 = 480u;
        w_u32(frame + 0x10u, child.caller_s6);
        w_u32(frame + 0x14u, child.caller_s5);
        w_u32(frame + 0x18u, child.caller_s4);
        w_u32(frame + 0x1Cu, child.caller_s3);
        w_u32(frame + 0x20u, child.caller_s2);
        child.return_address = 0x80057B40u;
        sub_80041C9C(child.caller_s1, 0x55000040u, 62u, 6u, &child);
        sub_80041DB4(child.caller_s1, 0xFFFFFF8Du, 72u, 0u);
        ++child.caller_s0;
        child.caller_s1 += 32u;
    } while ((sint32)child.caller_s0 < 3);
    w_u32(frame + 0x10u, 10u);
    w_u32(frame + 0x14u, 32u);
    w_u32(frame + 0x18u, 0u);
    w_u32(frame + 0x1Cu, child.caller_s3);
    w_u32(frame + 0x20u, child.caller_s2);
    child.return_address = 0x80057B9Cu;
    sub_80041C9C(0x800A7188u, 0x55000040u, 32u, 64u, &child);
    sub_80041DB4(0x800A7188u, 0xFFFFFFC0u, 72u, 0u);
    sub_80041DE0(0x800A7188u, 16u, 32u);
    w_u32(frame + 0x10u, child.caller_s6);
    w_u32(frame + 0x14u, child.caller_s5);
    w_u32(frame + 0x18u, child.caller_s4);
    w_u32(frame + 0x1Cu, child.caller_s3);
    w_u32(frame + 0x20u, child.caller_s2);
    child.return_address = 0x80057BF8u;
    sub_80041C9C(0x800A7128u, 0x55000040u, 62u, 6u, &child);
    sub_80041DB4(0x800A7128u, 0xFFFFFF8Du, 72u, 0u);
    child.caller_s0 = 0u;
    child.return_address = 0x80057C18u;
    sub_80058418(&child);
    child.return_address = 0x80057C20u;
    reset_weapons();
    do
    {
        ++child.caller_s0;
        child.return_address = 0x80057C28u;
        sub_8005982C(&child);
        DrawSync(0);
    } while ((sint32)child.caller_s0 < 4);
    nullsub_10();
    w_u32(0x800A73C8u, 0u);
    child.return_address = 0x80057C50u;
    result = sub_80057C7C(&child);
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x44u);
    context->caller_s6 = r_u32(frame + 0x40u);
    context->caller_s5 = r_u32(frame + 0x3Cu);
    context->caller_s4 = r_u32(frame + 0x38u);
    context->caller_s3 = r_u32(frame + 0x34u);
    context->caller_s2 = r_u32(frame + 0x30u);
    context->caller_s1 = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}

#include "game_scene.h"
uint32 sub_8003AD54(GameGeometryCallContext *context);
uint32 sub_800596DC(uint32 mode, GameGeometryCallContext *context);
void sub_80058418(GameGeometryCallContext *context);
uint32 sub_8005982C(GameGeometryCallContext *context);
uint32 sub_80057C7C(GameGeometryCallContext *context);
void nullsub_10(void);
uint32 sub_800596DC(uint32 flags, GameGeometryCallContext *context);
void sub_800796DC(GameMainCallContext *context);
void sub_80079C20(GameMainCallContext *context);
sint32 StartRCnt(uint32 counter);

uint32 sub_8003AD54(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result;
    FUNCTION_MARKER(0x8003AD54u, "1.EXE");
    w_u32(frame + 0x10u, context->return_address);
    w_u16(0x800A6DDCu, 0u);
    w_u32(0x800A8398u, 0u);
    w_u32(0x800A98F4u, 0u);
    w_u32(0x800A6DFCu, 0u);
    w_u32(0x800A6E00u, 0u);
    w_u32(0x800A6E04u, 0u);
    w_u32(0x800A6DE8u, 0u);
    w_u32(0x800A8B30u, 0u);
    w_u16(0x800A967Cu, 0u);
    w_u32(0x800A8E70u, 1u);
    w_u32(0x800A6E34u, 0u);
    w_u32(0x800A6E08u, 0u);
    w_u32(0x800A973Cu, 0u);
    w_u16(0x800A6DD8u, 0u);
    w_u32(0x800A6E38u, 0u);
    w_u32(0x800A6E3Cu, 0u);
    w_u32(0x800A84D4u, 0u);
    w_u32(0x800A9D74u, 0u);
    w_u32(0x800A9680u, 0u);
    w_u32(0x800A6E40u, 0u);
    w_u32(0x800A6E48u, 0u);
    w_u16(0x800A8B34u, 0u);
    w_u32(0x800A6E30u, 0u);
    messages.changed = 0u;
    result = reset_game_clocks();
    context->return_address = r_u32(frame + 0x10u);
    return result;
}

void sub_80058418(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x80058418u, "1.EXE");
    pickups.kind = 0u;
    pickups.level = 0u;
    pickups.changed = 0u;
    w_u32(0x800A71C4u, 0u);
}

uint32 sub_8005982C(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005982Cu, "1.EXE");
    w_u32(frame + 0x10u, context->return_address);
    child.stack_pointer = frame;
    child.return_address = 0x8005983Cu;
    result = selected_ammo() << 16;
    if ((sint32)result <= 0)
    {
        child.return_address = 0x80059850u;
        result = sub_800596DC(2u, &child);
    }
    context->caller_s0 = child.caller_s0;
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_80057C7C(GameGeometryCallContext *context)
{
    uint32 row = 0u;
    uint32 address = 0x800A930Cu;
    uint32 result;
    FUNCTION_MARKER(0x80057C7Cu, "1.EXE");
    do
    {
        sint32 remaining = 1;
        uint32 cursor = address + 2u;
        do
        {
            w_u16(cursor, 0u);
            --remaining;
            cursor -= 2u;
        } while (remaining >= 0);
        ++row;
        result = (sint32)row < 3;
        address += 8u;
    } while (result != 0u);
    return result;
}

void nullsub_10(void)
{
    FUNCTION_MARKER(0x80057A88u, "1.EXE");
}

uint32 sub_800596DC(uint32 flags, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x800596DCu, "1.EXE");
    uint32 frame = context->stack_pointer - 0x30u;
    uint32 result = flags & 2u;
    w_u32(frame + 0x2Cu, context->return_address);
    w_u32(frame + 0x28u, context->caller_s0);
    if (result == 0u)
        w_u32(0x800A6288u, 0u);
    else
    {
        result = r_u32(0x800A6288u);
        if (result != 0u)
            result = 10u;
        else
        {
            uint32 gate = previews.gate;
            result = 10u;
            if (gate == 10u)
            {
                uint32 attempts = 0u;
                next_weapon();
                for (;;)
                {
                    result = selected_ammo();
                    if ((sint32)(result << 16) > 0 || (sint32)attempts >= 32)
                        break;
                    attempts += 1u;
                    next_weapon();
                }
                w_u32(0x800A73C8u, 30u);
                result = selected_ammo();
                if ((sint32)(result << 16) <= 0)
                {
                    select_weapon(31u);
                    w_u32(0x800A73C8u, 0u);
                }
                w_u32(0x800A6288u, 1u);
                previews.gate = 0;
                uint32 offset = (uint32)(((sint32)(selected_weapon() << 16)) >> 14);
                uint32 first = r_u16(0x80090E24u + offset);
                w_u16(frame + 0x10u, (uint16)first);
                offset = (uint32)(((sint32)(selected_weapon() << 16)) >> 14);
                uint32 second = r_u16(0x80090E26u + offset);
                uint32 index = r_u32(0x800A628Cu);
                w_u16(frame + 0x14u, 8u);
                w_u16(frame + 0x16u, 32u);
                w_u16(frame + 0x12u, (uint16)second);
                uint32 x = r_u16(0x80090EE4u + (index << 2));
                uint32 y = r_u16(0x80090EE6u + (index << 2));
                MoveImage((PSX_RECT *)psx_addr(frame + 0x10u, sizeof(PSX_RECT)), (sint32)x, (sint32)y);
                uint32 next = r_u32(0x800A628Cu) + 1u;
                w_u32(0x800A628Cu, next);
                result = (sint32)next < 4 ? 1u : 0u;
                if (result == 0u)
                    w_u32(0x800A628Cu, 0u);
            }
        }
    }
    context->return_address = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}

#include "game_scene.h"
uint32 sub_800574F4(GameGeometryCallContext *context);
uint32 sub_80089118(void);
void sub_800360BC(GameGeometryCallContext *context);
void sub_8005B668(GameGeometryCallContext *context);
void sub_80038B78(void);
void sub_800360BC(GameGeometryCallContext *context);
void sub_8005B668(GameGeometryCallContext *context);
void sub_8005CA28(uint32 object, GameGeometryCallContext *context);
uint32 sub_800574F4(GameGeometryCallContext *context);
void sub_80038B78(void);
void sub_8005CA28(uint32 source, GameGeometryCallContext *context);
uint32 sub_8005A9FC(GameGeometryCallContext *context);
uint32 sub_80089118(void);
uint32 sub_8003C2B8(uint32 mode, GameGeometryCallContext *context);

uint32 sub_8003C2B8(uint32 mode, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result;
    GameGeometryCallContext child = *context;
    GameSceneCallContext scene;
    FUNCTION_MARKER(0x8003C2B8u, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    w_u32(frame + 0x14u, context->return_address);
    select_mission_target(NULL);
    map_window.layer = 0u;
    child.stack_pointer = frame;
    child.caller_s0 = mode;
    child.return_address = 0x8003C2DCu;
    prepare_collision_shapes();
    child.caller_s0 <<= 16u;
    child.return_address = 0x8003C2E4u;
    reset_actor_list();
    child.caller_s0 = (uint32)((sint32)child.caller_s0 >> 16);
    child.return_address = 0x8003C2ECu;
    sub_800574F4(&child);
    if (child.caller_s0 == 0u)
    {
        child.return_address = 0x8003C2FCu;
        initialize_placement_rotations();
        child.return_address = 0x8003C304u;
        sub_80038B78();
    }
    if (child.caller_s0 == 1u)
    {
        child.return_address = 0x8003C318u;
        restore_player_scene();
        reset_map_window();
    }
    seed_game_random(0u);
    child.return_address = 0x8003C330u;
    reset_traffic_links();
    child.return_address = 0x8003C338u;
    initialize_background_model();
    child.return_address = 0x8003C348u;
    sub_8005CA28(0x800A7E54u, &child);
    scene.stack_pointer = frame;
    scene.return_address = 0x8003C350u;
    scene.caller_s0 = child.caller_s0;
    initialize_lighting(0u);
    child.caller_s0 = scene.caller_s0;
    child.return_address = 0x8003C358u;
    reset_model_animation();
    child.return_address = 0x8003C360u;
    result = sub_8005A9FC(&child);
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_800574F4(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x800574F4u, "1.EXE");
    w_u32(frame + 0x10u, context->return_address);
    traffic_scan.active = 0;
    ambient_spawn_count = 0;
    traffic_scan.count = 0;
    select_mission_target(NULL);
    child.stack_pointer = frame;
    child.return_address = 0x80057518u;
    reset_traffic_links();
    result = 0;
    context->caller_s0 = child.caller_s0;
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x10u);
    return result;
}

void sub_80038B78(void)
{
    FUNCTION_MARKER(0x80038B78u, "1.EXE");
    w_u32(0x800A98F4u, 0u);
    w_u32(0x800A9A50u, 0u);
    w_u32(0x800A7C74u, 0u);
    w_u32(0x800A7E4Cu, 0u);
    controller_state.held_buttons = 0;
    controller_state.suppress_first_action = 0;
}

void sub_8005CA28(uint32 object, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8005CA28u, "1.EXE");
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 pointer = object + 0x40u;
    uint32 angle = 0xFFFFF000u;
    uint32 remaining = 8u;
    w_u32(frame + 0x10u, context->return_address);
    w_u16(object + 0x16u, 0xFF06u);
    w_u16(object + 0xEu, 0xFF06u);
    w_u16(object + 0x1Eu, 0xFF06u);
    w_u16(object + 0x7Cu, 600u);
    w_u16(object + 0x18u, 600u);
    w_u16(object + 0x10u, 600u);
    w_u16(object + 0x20u, 600u);
    w_u16(object + 0x14u, 0u);
    w_u16(object + 0xCu, 0u);
    w_u16(object + 0x1Cu, 0u);
    w_u8(object + 0x2Fu, 1u);
    w_u8(object + 0x32u, 1u);
    w_u8(object + 0x2Cu, 1u);
    w_u16(object + 0x24u, 0u);
    do
    {
        angle += 0x200u;
        uint32 offset = (angle & 0xFFFu) << 1;
        pointer -= 8u;
        uint32 value = (uint32)game_sine[offset >> 1];
        uint32 product = (((value << 4) - value) << 2) + value;
        w_u16(pointer + 0x34u, (uint16)((sint32)product >> 11));
        value = (uint32)game_cosine[offset >> 1];
        remaining -= 1u;
        w_u16(pointer + 0x36u, 0u);
        product = (((value << 4) - value) << 2) + value;
        w_u16(pointer + 0x38u, (uint16)((sint32)product >> 11));
    } while ((sint32)remaining > 0);
    GameGeometryCallContext child = *context;
    child.stack_pointer = frame;
    child.return_address = 0x8005CAF0u;
    sub_8005B668(&child);
    w_u16(0x800A8530u, 0u);
    child.return_address = r_u32(frame + 0x10u);
    child.stack_pointer = context->stack_pointer;
    *context = child;
}

void sub_8005B668(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8005B668u, "1.EXE");
    uint32 frame = context->stack_pointer - 0x18u;
    w_u32(frame + 0x10u, context->return_address);
    w_u16(0x800A9468u, 0u);
    w_u16(0x800A946Au, 0u);
    GameGeometryCallContext child = *context;
    child.stack_pointer = frame;
    child.return_address = 0x8005B684u;
    sub_800360BC(&child);
    child.return_address = r_u32(frame + 0x10u);
    child.stack_pointer = context->stack_pointer;
    *context = child;
}

void sub_800360BC(GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x800360BCu, "1.EXE");
    uint32 frame = context->stack_pointer - 0x48u;
    w_u32(frame + 0x40u, context->return_address);
    w_u32(frame + 0x3Cu, context->caller_s1);
    w_u32(frame + 0x38u, context->caller_s0);
    if (sub_80089118() == 1u)
    {
        uint32 voice = 0u;
        do
        {
            sound_reverb_set(voice, 0);
            SpuSetReverbVoice(0, 1u << (voice & 31u));
            voice += 1u;
        } while ((sint32)voice < 24);
        w_u32(0x800A8204u, 31u);
        w_u32(0x800A8210u, 40u);
        w_u32(0x800A8208u, 0u);
        w_u16(0x800A820Cu, 0u);
        w_u16(0x800A820Eu, 0u);
        w_u32(0x800A8214u, 100u);
        SpuSetReverbModeParam((SpuReverbAttr *)psx_addr(0x800A8204u, sizeof(SpuReverbAttr)));
        SpuSetReverbDepth((SpuReverbAttr *)psx_addr(0x800A8204u, sizeof(SpuReverbAttr)));
        SpuSetReverb(0);
        w_u32(frame + 0x10u, 0x100u);
        w_u32(frame + 0x24u, 0u);
        SpuSetCommonAttr((SpuCommonAttr *)psx_addr(frame + 0x10u, sizeof(SpuCommonAttr)));
    }
    context->return_address = r_u32(frame + 0x40u);
    context->caller_s1 = r_u32(frame + 0x3Cu);
    context->caller_s0 = r_u32(frame + 0x38u);
}

uint32 sub_80089118(void)
{
    FUNCTION_MARKER(0x80089118u, "1.EXE");
    return (r_u16(r_u32(0x800A4E14u) + 0x1AAu) & 0x80u) != 0u;
}
