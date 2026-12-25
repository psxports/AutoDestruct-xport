#include "sound_bank.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "object_heap.h"
#include "scene_memory.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "controller.h"
#include "psx.h"

#include "game_scene.h"

uint32 sub_8003BE08(uint32 image, GameGeometryCallContext *context);
uint32 sub_8003BD78(uint32 source, uint32 destination);
uint32 sub_8003B864(GameGeometryCallContext *context);
uint32 sub_8003B574(uint32 selected, uint32 mode, GameGeometryCallContext *context);
uint32 sub_80059860(uint32 divisor);
uint32 sub_8003C3D4(GameGeometryCallContext *context);
uint32 sub_8003BFAC(GameGeometryCallContext *context);
void activate_map(GameGeometryCallContext *context);
uint32 sub_80059E2C(GameSceneCallContext *context);
uint32 sub_8005A4D8(uint32 filename, GameSceneCallContext *context);
uint32 sub_8005A3E4(uint32 filename, uint32 destination, GameGeometryCallContext *context);
uint32 sub_80080230(uint32 rectangle, uint32 buffer);
uint32 sub_80039198(void);
uint32 sub_8003C394(GameGeometryCallContext *context);

uint32 sub_80032D80(void);
uint32 sub_800376D0(void);
uint32 sub_80037864(void);
uint32 sub_80039224(void);
uint32 sub_8003BA80(uint32 mission, uint32 allocation, uint32 loading, GameGeometryCallContext *context);
uint32 sub_8003C4B8(GameGeometryCallContext *context);
uint32 sub_8003C6D8(uint32 language, GameGeometryCallContext *context);
uint32 sub_8003D7F0(uint32 language, GameGeometryCallContext *context);
uint32 sub_80059400(void);
uint32 sub_80059610(GameGeometryCallContext *context);
void sub_8005A5F8(uint32 value, GameGeometryCallContext *context);
uint32 sub_8005A69C(uint32 count, GameGeometryCallContext *context);
uint32 sub_8005E818(void);
uint32 sub_8005EB2C(void);
uint32 sub_80073B78(GameGeometryCallContext *context);

uint32 sub_8003BE08(uint32 image, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x40u;
    uint32 result;
    uint32 x;
    uint32 y;
    uint32 width;
    uint32 height;
    FUNCTION_MARKER(0x8003BE08u, "1.EXE");
    w_u32(frame + 0x38u, context->return_address);
    sub_8003BD78(image + 4u, frame + 0x18u);
    x = r_u16(frame + 0x1Cu);
    y = r_u16(frame + 0x1Eu);
    width = r_u16(frame + 0x20u);
    height = r_u16(frame + 0x22u);
    w_u16(frame + 0x10u, x);
    w_u16(frame + 0x12u, y);
    w_u16(frame + 0x14u, width);
    w_u16(frame + 0x16u, height);
    DrawSync(0);
    sub_80080230(frame + 0x10u, r_u32(frame + 0x24u));
    result = (r_u32(frame + 0x18u) >> 3u) & 1u;
    if (result != 0u)
    {
        x = r_u16(frame + 0x28u);
        y = r_u16(frame + 0x2Au);
        width = r_u16(frame + 0x2Cu);
        height = r_u16(frame + 0x2Eu);
        w_u16(frame + 0x10u, x);
        w_u16(frame + 0x12u, y);
        w_u16(frame + 0x14u, width);
        w_u16(frame + 0x16u, height);
        DrawSync(0);
        result = sub_80080230(frame + 0x10u, r_u32(frame + 0x30u));
    }
    context->return_address = r_u32(frame + 0x38u);
    return result;
}

uint32 sub_8003BD78(uint32 source, uint32 destination)
{
    uint32 pixels = source + 4u;
    uint32 value;
    uint32 size;
    FUNCTION_MARKER(0x8003BD78u, "1.EXE");
    w_u32(destination, r_u32(source));
    if ((r_u32(source) & 8u) != 0u)
    {
        value = r_u16(source + 8u);
        size = r_u32(source + 4u);
        w_u16(destination + 0x10u, value);
        value = r_u16(source + 0xAu);
        pixels = source + size + 4u;
        w_u16(destination + 0x12u, value);
        value = r_u16(source + 0xCu);
        w_u16(destination + 0x14u, value);
        value = r_u16(source + 0xEu);
        w_u32(destination + 0x18u, source + 0x10u);
        w_u16(destination + 0x16u, value);
    }
    pixels += 4u;
    value = r_u16(pixels);
    w_u16(destination + 4u, value);
    value = r_u16(pixels + 2u);
    pixels += 4u;
    w_u16(destination + 6u, value);
    value = r_u16(pixels);
    w_u16(destination + 8u, value);
    value = r_u16(pixels + 2u);
    pixels += 4u;
    w_u32(destination + 0xCu, pixels);
    w_u16(destination + 0xAu, value);
    return value;
}

uint32 sub_8003B864(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 selected;
    uint32 previous;
    uint32 result;
    GameSceneCallContext child;
    GameGeometryCallContext geometry = *context;
    child.caller_s0 = context->caller_s0;
    FUNCTION_MARKER(0x8003B864u, "1.EXE");
    w_u32(frame + 0x10u, context->return_address);
    child.stack_pointer = frame;
    child.return_address = 0x8003B874u;
    sub_80059E2C(&child);
    context->caller_s0 = child.caller_s0;
    restore_scene_checkpoint(2u);
    previous = (uint32)(sint32)(sint16)r_u16(0x800A6DE0u);
    selected = r_u32(0x800A6E18u);
    w_u32(0x800A8690u, 1u);
    if (selected != previous)
    {
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B8A0u;
        geometry.caller_s0 = context->caller_s0;
        result = sub_8003B574(previous, 1u, &geometry);
        context->caller_s0 = geometry.caller_s0;
        context->caller_s1 = geometry.caller_s1;
        context->caller_s2 = geometry.caller_s2;
        w_u16(0x800A6DE0u, result);
        geometry = *context;
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B8ACu;
        result = sub_8003C394(&geometry);
        context->caller_s0 = geometry.caller_s0;
        context->caller_s1 = geometry.caller_s1;
        context->caller_s2 = geometry.caller_s2;
        context->caller_s3 = geometry.caller_s3;
        context->caller_s4 = geometry.caller_s4;
        context->caller_s5 = geometry.caller_s5;
        context->caller_s6 = geometry.caller_s6;
        context->caller_s7 = geometry.caller_s7;
    }
    else
    {
        geometry = *context;
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B8BCu;
        result = sub_8003BA80(selected, 1u, 0u, &geometry);
        context->caller_s0 = geometry.caller_s0;
        context->caller_s1 = geometry.caller_s1;
        context->caller_s2 = geometry.caller_s2;
        context->caller_s3 = geometry.caller_s3;
        context->caller_s4 = geometry.caller_s4;
        context->caller_s5 = geometry.caller_s5;
        context->caller_s6 = geometry.caller_s6;
        context->caller_s7 = geometry.caller_s7;
        w_u16(0x800A6DE0u, result);
        geometry = *context;
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B8C8u;
        sub_8003C394(&geometry);
        context->caller_s0 = geometry.caller_s0;
        context->caller_s1 = geometry.caller_s1;
        context->caller_s2 = geometry.caller_s2;
        context->caller_s3 = geometry.caller_s3;
        context->caller_s4 = geometry.caller_s4;
        context->caller_s5 = geometry.caller_s5;
        context->caller_s6 = geometry.caller_s6;
        context->caller_s7 = geometry.caller_s7;
        save_scene_checkpoint(3u);
        result = initialize_object_heap();
    }
    context->return_address = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_8003B574(uint32 selected, uint32 mode, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 resource = context->caller_s2;
    uint32 counter = context->caller_s0;
    uint32 state;
    uint32 value;
    GameSceneCallContext child;
    GameGeometryCallContext geometry = *context;
    FUNCTION_MARKER(0x8003B574u, "1.EXE");
    w_u32(frame + 0x14u, context->caller_s1);
    state = r_u32(0x800A6E1Cu);
    w_u32(frame + 0x1Cu, context->return_address);
    w_u32(frame + 0x18u, context->caller_s2);
    w_u32(frame + 0x10u, context->caller_s0);
    child.stack_pointer = frame;
    geometry.stack_pointer = frame;
    geometry.caller_s1 = selected;
    if (state == 2u)
    {
        sub_80059860(7u);
        counter = 0u;
        geometry.return_address = 0x8003B5A8u;
        geometry.caller_s0 = counter;
        geometry.caller_s2 = resource;
        resource = sub_8003C3D4(&geometry);
        allocate_primitive_buffers(0u);
        geometry.return_address = 0x8003B5BCu;
        geometry.caller_s0 = counter;
        geometry.caller_s2 = resource;
        sub_8003BFAC(&geometry);
        counter = geometry.caller_s0;
        SetDispMask(1);
        do
        {
            geometry.return_address = 0x8003B5CCu;
            geometry.caller_s0 = counter;
            geometry.caller_s1 = selected;
            geometry.caller_s2 = resource;
            sub_8005A5F8(resource + 1u, &geometry);
            counter = geometry.caller_s0;
            resource = geometry.caller_s2;
            ++counter;
        } while ((sint32)counter < 2);
        geometry.return_address = 0x8003B5E4u;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        value = sub_80073B78(&geometry);
        counter = geometry.caller_s0;
        resource = geometry.caller_s2;
        if (value == 0xFFFFFFFFu)
        {
            sub_80032D80();
            if (r_u32(0x800A87E4u) != 0u)
                sub_80039198();
            else
                sub_80039224();
            w_u8(0x800A9872u, 0u);
            w_u8(0x800A9878u, 0u);
        }
        else
        {
            value = r_u8(0x800A9872u);
            state = r_u8(0x800A9878u);
            w_u16(0x800A906Au, value);
            w_u16(0x800A906Cu, state);
        }
        if ((r_u32(0x800A87E4u) & 8u) != 0u)
        {
            w_u8(0x800A9872u, 1u);
            w_u16(0x800A906Au, 1u);
            w_u8(0x800A9878u, 1u);
            w_u16(0x800A906Cu, 1u);
        }
        w_u32(0x800A9760u, 0u);
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B69Cu;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        sub_8005A69C(resource, &geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B6A4u;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        sub_8003C4B8(&geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B6B0u;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        sub_8003D7F0(r_u32(0x800A8FD4u), &geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
        save_scene_checkpoint(5u);
        save_scene_checkpoint(7u);
        restore_scene_checkpoint(7u);
        save_scene_checkpoint(2u);
        save_scene_checkpoint(1u);
    }
    child.return_address = 0x8003B6E0u;
    child.caller_s0 = counter;
    initialize_lighting(1u);
    counter = child.caller_s0;
    restore_scene_checkpoint(1u);
    value = clear_scene_workspace(1);
    allocate_primitive_buffers(selected);
    game_display.reserved_bytes = clear_scene_workspace(1) - value;
    SetDispMask(1);
    state = r_u32(0x800A6E1Cu);
    if (state != 0u)
    {
        if (state == 1u)
            sub_80059860(4u);
        geometry.stack_pointer = frame;
        geometry.return_address = 0x8003B748u;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        sound_bank_load(&geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
    }
    else
        sub_80059860(3u);
    {
        geometry.stack_pointer = frame;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        geometry.return_address = 0x8003B764u;
        sub_8003C6D8((uint32)(sint32)(sint16)selected, &geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
    }
    w_u32(0x800A6E18u, selected);
    w_u32(0x800A6E44u, selected);
    save_scene_checkpoint(2u);
    if (r_u32(0x800A9760u) != 0u)
    {
        geometry.stack_pointer = frame;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        geometry.return_address = 0x8003B7DCu;
        value = sub_8003BA80(r_u32(0x800A9768u), 1u, 1u, &geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
        selected = value;
    }
    else
    {
        state = r_u32(0x800A8690u);
        if (state == 0u || state == 2u)
        {
            {
                geometry.stack_pointer = frame;
                geometry.caller_s0 = counter;
                geometry.caller_s1 = selected;
                geometry.caller_s2 = resource;
                geometry.return_address = 0x8003B7ACu;
                value = sub_8003BA80(r_u32(0x800A854Cu), 1u, 1u, &geometry);
                counter = geometry.caller_s0;
                selected = geometry.caller_s1;
                resource = geometry.caller_s2;
                selected = value;
            }
            state = r_u32(0x800A8690u);
        }
        if (state == 1u)
        {
            geometry.stack_pointer = frame;
            geometry.caller_s0 = counter;
            geometry.caller_s1 = selected;
            geometry.caller_s2 = resource;
            geometry.return_address = 0x8003B7DCu;
            value = sub_8003BA80(selected, 1u, 1u, &geometry);
            counter = geometry.caller_s0;
            selected = geometry.caller_s1;
            resource = geometry.caller_s2;
            selected = value;
        }
    }
    save_scene_checkpoint(3u);
    initialize_object_heap();
    prepare_scene_models();
    set_preview_palette();
    geometry.stack_pointer = frame;
    geometry.caller_s0 = counter;
    geometry.caller_s1 = selected;
    geometry.caller_s2 = resource;
    geometry.return_address = 0x8003B818u;
    activate_map(&geometry);
    counter = geometry.caller_s0;
    selected = geometry.caller_s1;
    resource = geometry.caller_s2;
    sub_8005E818();
    if (r_u32(0x800A6E2Cu) == 0u)
    {
        geometry.stack_pointer = frame;
        geometry.caller_s0 = counter;
        geometry.caller_s1 = selected;
        geometry.caller_s2 = resource;
        geometry.return_address = 0x8003B838u;
        sub_80059610(&geometry);
        counter = geometry.caller_s0;
        selected = geometry.caller_s1;
        resource = geometry.caller_s2;
        w_u32(0x800A6E2Cu, 1u);
    }
    w_u32(0x800A6E1Cu, 0u);
    context->caller_s3 = geometry.caller_s3;
    context->caller_s4 = geometry.caller_s4;
    context->caller_s5 = geometry.caller_s5;
    context->caller_s6 = geometry.caller_s6;
    context->caller_s7 = geometry.caller_s7;
    context->return_address = r_u32(frame + 0x1Cu);
    context->caller_s2 = r_u32(frame + 0x18u);
    context->caller_s1 = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return selected;
}

uint32 sub_80059860(uint32 divisor)
{
    FUNCTION_MARKER(0x80059860u, "1.EXE");
    if ((sint32)divisor < 2)
    {
        w_u32(0x800A73FCu, 100u);
        w_u32(0x800A7400u, 1u);
    }
    else
    {
        uint32 quotient = (uint32)(100 / (sint32)divisor);
        w_u32(0x800A7400u, divisor);
        w_u32(0x800A73FCu, quotient + 1u);
    }
    w_u32(0x800A7404u, 1u);
    w_u32(0x800A7408u, 0u);
    return 1u;
}

uint32 sub_8003C3D4(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x38u;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 size;
    uint32 buffer;
    uint32 result;
    GameSceneCallContext allocation;
    GameGeometryCallContext load = *context;
    FUNCTION_MARKER(0x8003C3D4u, "1.EXE");
    w_u32(frame + 0x30u, context->return_address);
    w_u32(frame + 0x2Cu, context->caller_s1);
    w_u32(frame + 0x28u, context->caller_s0);
    first = r_u32(0x800A5DE0u);
    second = r_u32(0x800A5DE4u);
    third = r_u32(0x800A5DE8u);
    w_u32(frame + 0x10u, first);
    w_u32(frame + 0x14u, second);
    w_u32(frame + 0x18u, third);
    first = r_u32(0x800A5DECu);
    second = r_u32(0x800A5DF0u);
    third = r_u8(0x800A5DF4u);
    w_u32(frame + 0x1Cu, first);
    w_u32(frame + 0x20u, second);
    w_u8(frame + 0x24u, third);
    w_u8(frame + 0x15u, r_u8(0x800A8698u) + 48u);
    allocation.stack_pointer = frame;
    allocation.return_address = 0x8003C45Cu;
    allocation.caller_s0 = frame + 0x10u;
    size = sub_8005A4D8(frame + 0x10u, &allocation);
    buffer = reserve_scene_space(size);
    w_u32(0x800A7BF0u, buffer);
    load.stack_pointer = frame;
    load.return_address = 0x8003C47Cu;
    load.caller_s0 = allocation.caller_s0;
    load.caller_s1 = size;
    sub_8005A3E4(frame + 0x10u, buffer, &load);
    size = load.caller_s1;
    result = (uint32)((sint32)size / 16);
    if (size != (result << 4u))
        ++result;
    context->caller_s2 = load.caller_s2;
    context->return_address = r_u32(frame + 0x30u);
    context->caller_s1 = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}

uint32 sub_8003BFAC(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x30u;
    uint32 counter = 0u;
    uint32 result;
    GameSceneCallContext scene;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8003BFACu, "1.EXE");
    w_u32(frame + 0x2Cu, context->return_address);
    w_u32(frame + 0x28u, context->caller_s2);
    w_u32(frame + 0x24u, context->caller_s1);
    w_u32(frame + 0x20u, context->caller_s0);
    scene.stack_pointer = frame;
    scene.return_address = 0x8003BFC8u;
    scene.caller_s0 = context->caller_s0;
    initialize_lighting(1u);
    child.stack_pointer = frame;
    child.caller_s1 = 0xFFFFFF88u;
    child.caller_s2 = 0xFFFFFF60u;
    do
    {
        ++counter;
        child.caller_s0 = counter;
        queue_blended_tile(150, 0xFFFFFFu, 2, (sint16)child.caller_s2, (sint16)child.caller_s1, 320, 256);
        update_lighting();
        child.return_address = 0x8003C020u;
        clear_actor_draws();
        child.return_address = 0x8003C028u;
        present_frame(0u);
        counter = child.caller_s0;
    } while ((sint32)counter < 2);
    scene.return_address = 0x8003C03Cu;
    scene.caller_s0 = counter;
    result = initialize_lighting(0u);
    context->return_address = r_u32(frame + 0x2Cu);
    context->caller_s2 = r_u32(frame + 0x28u);
    context->caller_s1 = r_u32(frame + 0x24u);
    context->caller_s0 = r_u32(frame + 0x20u);
    return result;
}

#include <string.h>
#include "game_scene.h"

void sub_8005A5F8(uint32 value, GameGeometryCallContext *context);
void sub_80059E20(void);
uint32 sub_800598CC(uint32 resource, GameGeometryCallContext *context);
uint32 sub_80041C9C(uint32 destination, uint32 flags, uint32 width, uint32 height, GameGeometryCallContext *context);
void sub_80041DB4(uint32 destination, uint32 x, uint32 y, uint32 rotation);
uint32 sub_80041D90(uint32 destination, uint32 color);
uint32 sub_80020AB4(uint32 source, uint32 table, uint32 count);
uint32 sub_800439A4(uint32 color, uint32 number, uint32 subtract, uint32 x, GameGeometryCallContext *context);
uint32 sub_8004328C(uint32 table, uint32 flags, uint32 index, uint32 color, GameGeometryCallContext *context);
uint32 sub_80076ED4(GameGeometryCallContext *context);
uint32 sub_80073B78(GameGeometryCallContext *context);
uint32 sub_80073C48(uint32 filename, GameGeometryCallContext *context);
uint32 sub_80032D80(void);

uint32 sub_800732F8(uint32 data, GameGeometryCallContext *context);
uint32 sub_8007361C(uint32 value, GameGeometryCallContext *context);

void sub_8005A5F8(uint32 value, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x8005A5F8u, "1.EXE");
    // Loading-resource discovery continues without the decorative countdown frame
}

void sub_80059E20(void)
{
    FUNCTION_MARKER(0x80059E20u, "1.EXE");
    w_u32(0x800A7410u, 0u);
}

uint32 sub_800598CC(uint32 resource, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x30u;
    uint32 first;
    uint32 second;
    uint32 parameter;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x800598CCu, "1.EXE");
    w_u32(frame + 0x28u, context->caller_s0);
    w_u32(frame + 0x2Cu, context->return_address);
    parameter = r_u8(resource + 6u);
    first = r_u8(resource + 4u);
    second = r_u8(resource + 5u);
    w_u32(frame + 0x10u, parameter);
    w_u32(frame + 0x14u, r_u8(resource + 7u));
    w_u32(frame + 0x18u, r_u8(resource + 15u));
    w_u32(frame + 0x1Cu, (uint32)(sint32)(sint16)r_u16(resource + 8u));
    w_u32(frame + 0x20u, (uint32)(sint32)(sint16)r_u16(resource + 10u));
    parameter = r_u32(resource);
    child.stack_pointer = frame;
    child.return_address = 0x80059930u;
    child.caller_s0 = resource;
    sub_80041C9C(0x800A7414u, parameter, first, second, &child);
    resource = child.caller_s0;
    first = (uint32)(sint32)(sint16)r_u16(resource + 12u);
    second = (uint32)(sint32)(sint8)r_u8(resource + 14u);
    sub_80041DB4(0x800A7414u, first, second, 0u);
    sub_80041D90(0x800A7414u, r_u32(resource + 16u));
    child.return_address = 0x8005997Cu;
    result = sub_80020AB4(0x800A7414u, game_display.ordering + 720u, 1u);
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}

uint32 sub_80041C9C(uint32 destination, uint32 flags, uint32 width, uint32 height, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x38u;
    uint32 mode;
    uint32 u;
    uint32 v;
    uint32 format;
    sint32 clut_x;
    sint32 clut_y;
    uint32 clut;
    FUNCTION_MARKER(0x80041C9Cu, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    mode = r_u32(frame + 0x48u);
    w_u32(frame + 0x20u, context->caller_s4);
    w_u32(frame + 0x1Cu, context->caller_s3);
    u = r_u16(frame + 0x4Cu);
    clut_x = (sint16)r_u16(frame + 0x54u);
    w_u32(frame + 0x24u, context->caller_s5);
    mode |= (flags >> 17u) & 0x1C0u;
    w_u32(frame + 0x14u, context->caller_s1);
    w_u32(frame + 0x18u, context->caller_s2);
    v = r_u16(frame + 0x50u);
    w_u32(frame + 0x28u, context->caller_s6);
    w_u32(frame + 0x2Cu, context->caller_s7);
    w_u32(frame + 0x30u, context->return_address);
    format = (uint32)((sint32)(flags & 0x30000000u) >> 23);
    clut_y = (sint16)r_u16(frame + 0x58u);
    mode |= format;
    clut = GetClut(clut_x, clut_y);
    w_u16(destination + 16u, width);
    w_u16(destination + 18u, height);
    w_u16(destination + 8u, mode);
    w_u8(destination + 6u, u);
    w_u8(destination + 7u, v);
    w_u16(destination + 4u, clut);
    w_u32(destination, (format & 0x30000000u) != 0u ? 0x2C808080u : 0x2E808080u);
    w_u16(destination + 20u, (sint16)width >> 1);
    w_u16(destination + 22u, (sint16)height >> 1);
    w_u16(destination + 24u, 4096u);
    w_u16(destination + 26u, 4096u);
    w_u32(destination + 28u, 0u);
    w_u16(destination + 10u, 0u);
    context->return_address = r_u32(frame + 0x30u);
    context->caller_s7 = r_u32(frame + 0x2Cu);
    context->caller_s6 = r_u32(frame + 0x28u);
    context->caller_s5 = r_u32(frame + 0x24u);
    context->caller_s4 = r_u32(frame + 0x20u);
    context->caller_s3 = r_u32(frame + 0x1Cu);
    context->caller_s2 = r_u32(frame + 0x18u);
    context->caller_s1 = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return 4096u;
}

void sub_80041DB4(uint32 destination, uint32 x, uint32 y, uint32 rotation)
{
    FUNCTION_MARKER(0x80041DB4u, "1.EXE");
    w_u16(destination + 12u, x);
    w_u16(destination + 14u, y);
    w_u32(destination + 28u, rotation);
}

uint32 sub_80041D90(uint32 destination, uint32 color)
{
    uint32 result;
    FUNCTION_MARKER(0x80041D90u, "1.EXE");
    result = (r_u32(destination) & 0xFF000000u) | (color & 0xFFFFFFu);
    w_u32(destination, result);
    return result;
}

uint32 sub_80020AB4(uint32 source, uint32 table, uint32 count)
{
    uint32 packet = game_display.cursor;
    uint32 value;
    uint32 other;
    uint32 slot;
    FUNCTION_MARKER(0x80020AB4u, "1.EXE");
    while ((count & 0xFFFFu) != 0u)
    {
        w_u16(packet + 8u, r_u16(source + 12u) + 160u);
        w_u16(packet + 10u, r_u16(source + 14u) + 120u);
        value = r_u16(source + 16u);
        other = r_u16(source + 12u);
        w_u16(packet + 16u, other + value + 160u);
        w_u16(packet + 18u, r_u16(source + 14u) + 120u);
        w_u16(packet + 24u, r_u16(source + 12u) + 160u);
        value = r_u16(source + 18u);
        other = r_u16(source + 14u);
        w_u16(packet + 26u, other + value + 120u);
        value = r_u16(source + 16u);
        other = r_u16(source + 12u);
        w_u16(packet + 32u, other + value + 160u);
        value = r_u16(source + 18u);
        other = r_u16(source + 14u);
        w_u16(packet + 34u, other + value + 120u);
        w_u8(packet + 12u, r_u8(source + 6u));
        w_u8(packet + 13u, r_u8(source + 7u));
        value = r_u8(source + 6u);
        other = r_u8(source + 16u);
        w_u8(packet + 20u, value + other);
        w_u8(packet + 21u, r_u8(source + 7u));
        w_u8(packet + 28u, r_u8(source + 6u));
        value = r_u8(source + 7u);
        other = r_u8(source + 18u);
        w_u8(packet + 29u, value + other);
        value = r_u8(source + 6u);
        other = r_u8(source + 16u);
        w_u8(packet + 36u, value + other);
        value = r_u8(source + 7u);
        other = r_u8(source + 18u);
        --count;
        w_u8(packet + 37u, value + other);
        w_u32(packet + 4u, r_u32(source));
        w_u16(packet + 14u, r_u16(source + 4u));
        w_u16(packet + 22u, r_u16(source + 8u));
        slot = table + ((uint32)r_u16(source + 10u) << 2u);
        source += 32u;
        value = r_u32(slot);
        w_u32(packet, (value & 0xFFFFFFu) | 0x09000000u);
        value = r_u32(slot);
        w_u32(slot, (value & 0xFF000000u) | (packet & 0xFFFFFFu));
        packet += 40u;
    }
    game_display.cursor = packet;
    return count & 0xFFFFu;
}

uint32 sub_800439A4(uint32 color, uint32 number, uint32 subtract, uint32 x, GameGeometryCallContext *context)
{
    uint32 remainder = number - subtract;
    sint32 leading = (sint32)remainder / 10000;
    sint32 thousands;
    sint32 hundreds;
    sint32 tens;
    uint32 frame = context->stack_pointer - 0x50u;
    uint32 digit;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x800439A4u, "1.EXE");
    remainder -= (uint32)leading * 10000u;
    thousands = (sint32)remainder / 1000;
    w_u32(frame + 0x48u, context->caller_s4);
    w_u32(frame + 0x38u, context->caller_s0);
    remainder -= (uint32)thousands * 1000u;
    hundreds = (sint32)remainder / 100;
    child.stack_pointer = frame;
    child.caller_s4 = color;
    child.caller_s0 = x;
    w_u32(frame + 0x44u, context->caller_s3);
    child.caller_s3 = 0x80090994u;
    w_u32(frame + 0x3Cu, context->caller_s1);
    child.caller_s1 = r_u32(frame + 0x60u);
    w_u32(frame + 0x40u, context->caller_s2);
    child.caller_s2 = r_u32(frame + 0x64u);
    remainder -= (uint32)hundreds * 100u;
    tens = (sint32)remainder / 10;
    w_u32(frame + 0x24u, (uint32)thousands);
    digit = (r_u8(frame + 0x24u) + 1u) & 0xFFu;
    w_u32(frame + 0x4Cu, context->return_address);
    w_u32(frame + 0x20u, (uint32)leading);
    w_u32(frame + 0x28u, (uint32)hundreds);
    remainder -= (uint32)tens * 10u;
    w_u32(frame + 0x2Cu, (uint32)tens);
    w_u32(frame + 0x30u, remainder);
    w_u32(frame + 0x10u, child.caller_s0);
    w_u32(frame + 0x14u, child.caller_s1);
    w_u32(frame + 0x18u, child.caller_s2);
    child.return_address = 0x80043AECu;
    sub_8004328C(child.caller_s3, 0x54000040u, digit, child.caller_s4, &child);
    child.caller_s0 += 12u;
    digit = (r_u8(frame + 0x28u) + 1u) & 0xFFu;
    w_u32(frame + 0x10u, child.caller_s0);
    child.caller_s0 += 16u;
    w_u32(frame + 0x14u, child.caller_s1);
    w_u32(frame + 0x18u, child.caller_s2);
    child.return_address = 0x80043B20u;
    sub_8004328C(child.caller_s3, 0x54000040u, digit, child.caller_s4, &child);
    digit = (r_u8(frame + 0x2Cu) + 1u) & 0xFFu;
    w_u32(frame + 0x10u, child.caller_s0);
    child.caller_s0 += 12u;
    w_u32(frame + 0x14u, child.caller_s1);
    w_u32(frame + 0x18u, child.caller_s2);
    child.return_address = 0x80043B50u;
    sub_8004328C(child.caller_s3, 0x54000040u, digit, child.caller_s4, &child);
    digit = (r_u8(frame + 0x30u) + 1u) & 0xFFu;
    w_u32(frame + 0x10u, child.caller_s0);
    w_u32(frame + 0x14u, child.caller_s1);
    w_u32(frame + 0x18u, child.caller_s2);
    child.return_address = 0x80043B7Cu;
    result = sub_8004328C(child.caller_s3, 0x54000040u, digit, child.caller_s4, &child);
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x4Cu);
    context->caller_s4 = r_u32(frame + 0x48u);
    context->caller_s3 = r_u32(frame + 0x44u);
    context->caller_s2 = r_u32(frame + 0x40u);
    context->caller_s1 = r_u32(frame + 0x3Cu);
    context->caller_s0 = r_u32(frame + 0x38u);
    return result;
}

uint32 sub_8004328C(uint32 table, uint32 flags, uint32 index, uint32 color, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x40u;
    uint32 entry = table + (index & 0xFFu) * 5u;
    uint32 bank;
    uint32 width;
    uint32 height;
    uint32 value;
    uint32 offset;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8004328Cu, "1.EXE");
    w_u32(frame + 0x34u, context->caller_s3);
    child.caller_s3 = color;
    w_u32(frame + 0x38u, context->return_address);
    w_u32(frame + 0x30u, context->caller_s2);
    w_u32(frame + 0x2Cu, context->caller_s1);
    w_u32(frame + 0x28u, context->caller_s0);
    bank = r_u8(entry + 4u);
    child.caller_s1 = r_u32(frame + 0x50u);
    child.caller_s2 = r_u32(frame + 0x54u);
    child.caller_s0 = r_u32(frame + 0x58u);
    width = r_u8(entry + 2u);
    height = r_u8(entry + 3u);
    w_u32(frame + 0x10u, r_u16(0x800903B4u + bank * 2u));
    bank = r_u8(entry + 4u);
    value = r_u8(entry);
    offset = r_u16(0x800903E4u + bank * 2u);
    w_u32(frame + 0x14u, (uint32)(sint32)(sint16)(value + offset));
    w_u32(frame + 0x18u, r_u8(entry + 1u));
    bank = r_u8(entry + 4u);
    w_u32(frame + 0x1Cu, (uint32)(sint32)(sint16)r_u16(0x800903C4u + bank * 2u));
    bank = r_u8(entry + 4u);
    w_u32(frame + 0x20u, (uint32)(sint32)(sint16)r_u16(0x800903D4u + bank * 2u));
    child.stack_pointer = frame;
    child.return_address = 0x80043368u;
    sub_80041C9C(0x800A98D4u, flags, width, height, &child);
    sub_80041D90(0x800A98D4u, child.caller_s3);
    sub_80041DB4(0x800A98D4u, child.caller_s1, child.caller_s2, 0u);
    value = game_display.ordering;
    child.caller_s0 <<= 2u;
    result = sub_80020AB4(0x800A98D4u, child.caller_s0 + value, 1u);
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x38u);
    context->caller_s3 = r_u32(frame + 0x34u);
    context->caller_s2 = r_u32(frame + 0x30u);
    context->caller_s1 = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}

uint32 sub_80076ED4(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 status;
    uint32 mask;
    FUNCTION_MARKER(0x80076ED4u, "1.EXE");
    w_u32(frame + 0x1Cu, context->return_address);
    w_u32(frame + 0x18u, context->caller_s0);
    MemCardExistPSX(0u);
    MemCardSyncPSX(0u, 0u, frame + 0x10u);
    status = r_u32(frame + 0x10u);
    mask = status == 0u || status == 3u ? 1u : 0u;
    MemCardExistPSX(16u);
    MemCardSyncPSX(0u, 0u, frame + 0x10u);
    status = r_u32(frame + 0x10u);
    if (status == 0u || status == 3u)
        mask |= 2u;
    w_u32(0x800A6518u, mask);
    context->return_address = r_u32(frame + 0x1Cu);
    context->caller_s0 = r_u32(frame + 0x18u);
    return mask;
}

uint32 sub_80073B78(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 first;
    uint32 second;
    uint32 result = 0u;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x80073B78u, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    child.caller_s0 = 1u;
    w_u32(frame + 0x1Cu, context->return_address);
    w_u32(frame + 0x18u, context->caller_s2);
    w_u32(frame + 0x14u, context->caller_s1);
    w_u32(0x800A651Cu, child.caller_s0);
    w_u32(0x800A98F8u, 0u);
    child.stack_pointer = frame;
    child.return_address = 0x80073BA0u;
    sub_80076ED4(&child);
    first = r_u32(0x800A6524u);
    second = r_u32(0x800A6528u);
    w_u32(0x800A7798u, first);
    w_u32(0x800A779Cu, second);
    first = r_u32(0x800A652Cu);
    second = r_u8(0x800A6530u);
    w_u32(0x800A77A0u, first);
    w_u8(0x800A77A4u, second);
    child.caller_s2 = 0x800A7798u;
    strcat((char *)psx_addr(child.caller_s2, 1u), (const char *)psx_addr(0x800A6534u, 1u));
    child.return_address = 0x80073C08u;
    child.caller_s1 = sub_80073C48(child.caller_s2, &child);
    if (child.caller_s1 == child.caller_s0)
    {
        w_u32(0x800A98F8u, child.caller_s1);
        child.return_address = 0x80073C20u;
        first = sub_80073C48(child.caller_s2, &child);
        if (first == child.caller_s1)
            result = 0xFFFFFFFFu;
    }
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x1Cu);
    context->caller_s2 = r_u32(frame + 0x18u);
    context->caller_s1 = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_80073C48(uint32 filename, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x38u;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x80073C48u, "1.EXE");
    w_u32(frame + 0x28u, context->caller_s0);
    child.caller_s0 = filename;
    w_u32(frame + 0x2Cu, context->caller_s1);
    child.caller_s1 = 0u;
    uint32 first = r_u32(0x800A98F8u);
    w_u32(frame + 0x30u, context->return_address);
    child.stack_pointer = frame;
    result = MemCardOpenPSX(first << 4u, filename, 1u);
    MemCardClosePSX();

    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x30u);
    context->caller_s1 = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}

uint32 sub_80032D80(void)
{
    uint32 row;
    uint32 column;
    uint32 offset = 0u;
    FUNCTION_MARKER(0x80032D80u, "1.EXE");
    for (row = 0u; row < 5u; ++row)
    {
        for (column = 0u; column < 6u; ++column)
        {
            w_u8(0x800A976Cu + offset + column, 0u);
            w_u8(0x800A97E4u + offset + column, 0u);
            w_u8(0x800A978Au + offset + column, 5u);
            w_u8(0x800A9802u + offset + column, 5u);
            w_u8(0x800A97A8u + offset + column, 0u);
            w_u8(0x800A9820u + offset + column, 0u);
            w_u8(0x800A97C6u + offset + column, 0u);
            w_u8(0x800A983Eu + offset + column, 0u);
        }
        offset += 6u;
    }
    w_u32(0x800A985Cu, 0u);
    return 0u;
}
