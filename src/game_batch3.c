#include "weapons.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "map_objects.h"
#include <stdlib.h>
#include "scene_memory.h"
#include "game_display.h"
#include "game_trig.h"
#include "psx.h"
#include "psx_spu.h"

uint32 _SpuInit(uint32 mode);

#include <string.h>
#include "game_scene.h"

uint32 sub_8005A3E4(uint32 filename, uint32 destination, GameGeometryCallContext *context);

uint32 sub_80039224(void);
uint32 sub_8005A59C(uint32 filename, GameGeometryCallContext *context);
uint32 sub_8005A69C(uint32 count, GameGeometryCallContext *context);
uint32 sub_8005A7B8(uint32 index, GameGeometryCallContext *context);
uint32 sub_8005A884(GameGeometryCallContext *context);
uint32 sub_8003C4B8(GameGeometryCallContext *context);
uint32 sub_8005A0D8(uint32 filename, uint32 destination, uint32 size, GameGeometryCallContext *context);
uint32 sub_8005A130(uint32 filename, uint32 destination, GameGeometryCallContext *context);
uint32 sub_8005A1EC(uint32 length, uint32 destination, uint32 mode, uint32 filename, GameGeometryCallContext *context);
uint32 sub_80059990(uint32 progress, GameGeometryCallContext *context);
uint32 sub_8003D7F0(uint32 language, GameGeometryCallContext *context);
uint32 sub_8007B8B8(uint32 time_address);
uint32 sub_8005A4D8(uint32 filename, GameSceneCallContext *context);
uint32 sub_80059E4C(uint32 filename, GameGeometryCallContext *context);
uint32 sub_8005A040(GameGeometryCallContext *context);
void sub_80059E20(void);
uint32 sub_800598CC(uint32 resource, GameGeometryCallContext *context);
uint32 sub_800439A4(uint32 color, uint32 number, uint32 subtract, uint32 x, GameGeometryCallContext *context);

uint32 sub_80059C2C(GameGeometryCallContext *context);
uint32 sub_80059CE4(uint32 value, GameGeometryCallContext *context);

sint32 CdRead(sint32 count, uint32 *destination, sint32 mode);
sint32 CdReadSync(sint32 mode, uint8 *result);

uint32 sub_80039224(void)
{
    uint32 destination = 0x800A8504u;
    uint32 offset = 6u;
    uint32 row;
    uint32 value;
    FUNCTION_MARKER(0x80039224u, "1.EXE");
    for (row = 1u; row < 5u; ++row)
    {
        w_u32(destination, 0u);
        value = (uint32)r_u8(0x800A976Du + offset) << 24u;
        w_u32(destination, value);
        value |= (uint32)r_u8(0x800A978Bu + offset) << 16u;
        w_u32(destination, value);
        value |= (uint32)r_u8(0x800A97A9u + offset) << 8u;
        w_u32(destination, value);
        value |= r_u8(0x800A97C7u + offset);
        offset += 6u;
        w_u32(destination, value);
        destination += 4u;
    }
    return 0u;
}

uint32 sub_8005A59C(uint32 filename, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x18u;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005A59Cu, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    child.caller_s0 = filename;
    w_u32(frame + 0x14u, context->return_address);
    child.stack_pointer = frame;
    for (;;)
    {
        result = CdSearchFileGuest(0x800A7438u, child.caller_s0);
        if (result != 0u)
            break;
        child.return_address = 0x8005A5CCu;
        sub_80059E4C(child.caller_s0, &child);
    }
    result = sub_8007B8B8(0x800A7438u);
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

uint32 sub_8005A69C(uint32 count, GameGeometryCallContext *context)
{
    uint32 pending = r_u32(0x800A7408u);
    uint32 frame = context->stack_pointer - 0x38u;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005A69Cu, "1.EXE");
    w_u32(frame + 0x28u, context->caller_s4);
    child.caller_s4 = count;
    w_u32(frame + 0x24u, context->caller_s3);
    child.caller_s3 = 0u;
    w_u32(frame + 0x20u, context->caller_s2);
    child.caller_s2 = 0u;
    w_u32(frame + 0x30u, context->caller_s6);
    child.caller_s6 = count + 99u;
    w_u32(frame + 0x34u, context->return_address);
    w_u32(frame + 0x2Cu, context->caller_s5);
    w_u32(frame + 0x1Cu, context->caller_s1);
    w_u32(frame + 0x18u, context->caller_s0);
    child.stack_pointer = frame;
    if (pending == 0u)
        sub_80059E20();
    child.caller_s1 = 0u;
    child.caller_s5 = 0x80090DFCu;
    child.caller_s0 = 0x800BB8B8u;
    do
    {
        // Resolve XA positions without presenting a bomb-countdown frame per file
        child.return_address = 0x8005A700u;
        sub_8005A7B8((uint32)(sint32)(sint16)child.caller_s3, &child);
        child.caller_s3 += 1u;
        child.caller_s2 += 1u;
        result = sub_8007B8B8(0x800A7438u);
        w_u32(child.caller_s0, result);
        child.caller_s0 += 4u;
    } while (child.caller_s2 != child.caller_s4);
    child.return_address = 0x8005A784u;
    result = sub_8005A884(&child);
    w_u32(0x800A9058u, result);
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x34u);
    context->caller_s6 = r_u32(frame + 0x30u);
    context->caller_s5 = r_u32(frame + 0x2Cu);
    context->caller_s4 = r_u32(frame + 0x28u);
    context->caller_s3 = r_u32(frame + 0x24u);
    context->caller_s2 = r_u32(frame + 0x20u);
    context->caller_s1 = r_u32(frame + 0x1Cu);
    context->caller_s0 = r_u32(frame + 0x18u);
    return result;
}

uint32 sub_8005A7B8(uint32 index, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x30u;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 result;
    sint32 quotient = (sint16)index;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005A7B8u, "1.EXE");
    w_u32(frame + 0x28u, context->return_address);
    first = r_u32(0x800A62C4u);
    second = r_u32(0x800A62C8u);
    third = r_u32(0x800A62CCu);
    w_u32(frame + 0x10u, first);
    w_u32(frame + 0x14u, second);
    w_u32(frame + 0x18u, third);
    first = r_u32(0x800A62D0u);
    second = r_u8(0x800A62D4u);
    third = r_u8(0x800A62D5u);
    w_u32(frame + 0x1Cu, first);
    w_u8(frame + 0x20u, second);
    w_u8(frame + 0x21u, third);
    first = r_u8(0x800A8698u);
    w_u8(frame + 0x15u, first + 48u);
    if (quotient < 0)
        quotient += 15;
    quotient >>= 4;
    first = r_u8(0x800A62B4u + (uint32)quotient);
    w_u8(frame + 0x19u, first);
    w_u8(frame + 0x17u, first);
    first = r_u8(0x800A62B4u + (index & 15u));
    w_u8(frame + 0x1Au, first);
    child.stack_pointer = frame;
    child.return_address = 0x8005A874u;
    result = sub_8005A59C(frame + 0x10u, &child);
    context->caller_s0 = child.caller_s0;
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x28u);
    return result;
}

uint32 sub_8005A884(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x28u;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 result;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005A884u, "1.EXE");
    w_u32(frame + 0x20u, context->return_address);
    first = r_u32(0x800A62D8u);
    second = r_u32(0x800A62DCu);
    third = r_u32(0x800A62E0u);
    w_u32(frame + 0x10u, first);
    w_u32(frame + 0x14u, second);
    w_u32(frame + 0x18u, third);
    first = r_u32(0x800A62E4u);
    w_u32(frame + 0x1Cu, first);
    child.stack_pointer = frame;
    child.return_address = 0x8005A8E0u;
    result = sub_8005A59C(frame + 0x10u, &child);
    context->caller_s0 = child.caller_s0;
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x20u);
    return result;
}

uint32 sub_8003C4B8(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x38u;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 destination;
    uint32 result;
    GameSceneCallContext scene;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8003C4B8u, "1.EXE");
    w_u32(frame + 0x30u, context->return_address);
    w_u32(frame + 0x2Cu, context->caller_s1);
    w_u32(frame + 0x28u, context->caller_s0);
    first = r_u32(0x800A5DF8u);
    second = r_u32(0x800A5DFCu);
    third = r_u32(0x800A5E00u);
    w_u32(frame + 0x10u, first);
    w_u32(frame + 0x14u, second);
    w_u32(frame + 0x18u, third);
    first = r_u32(0x800A5E04u);
    second = r_u32(0x800A5E08u);
    third = r_u8(0x800A5E0Cu);
    w_u32(frame + 0x1Cu, first);
    w_u32(frame + 0x20u, second);
    w_u8(frame + 0x24u, third);
    child.stack_pointer = frame;
    child.caller_s1 = frame + 0x10u;
    first = r_u8(0x800A8698u);
    w_u8(frame + 0x15u, first + 48u);
    scene.stack_pointer = frame;
    scene.return_address = 0x8003C540u;
    scene.caller_s0 = child.caller_s0;
    child.caller_s0 = sub_8005A4D8(child.caller_s1, &scene);
    scene.caller_s0 = child.caller_s0;
    destination = reserve_scene_space(child.caller_s0);
    child.caller_s0 = scene.caller_s0;
    w_u32(0x800A7C68u, destination);
    child.return_address = 0x8003C564u;
    sub_8005A0D8(child.caller_s1, destination, child.caller_s0, &child);
    result = child.caller_s0;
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

uint32 sub_8005A0D8(uint32 filename, uint32 destination, uint32 size, GameGeometryCallContext *context)
{
    uint32 pending = r_u32(0x800A7408u);
    uint32 frame = context->stack_pointer - 0x20u;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005A0D8u, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    child.caller_s0 = filename;
    w_u32(frame + 0x14u, context->caller_s1);
    child.caller_s1 = destination;
    w_u32(frame + 0x18u, context->return_address);
    child.stack_pointer = frame;
    if (pending == 0u)
        sub_80059E20();
    child.return_address = 0x8005A108u;
    sub_8005A040(&child);
    child.return_address = 0x8005A114u;
    sub_8005A130(child.caller_s0, child.caller_s1, &child);
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x18u);
    context->caller_s1 = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return 1u;
}

uint32 sub_8005A130(uint32 filename, uint32 destination, GameGeometryCallContext *context)
{
    uint32 first, second, third;
    FUNCTION_MARKER(0x8005A130u, "1.EXE");
    if (r_u32(0x800A7408u) == 0u)
        sub_80059E20();
    sub_8005A3E4(filename, destination, context);
    first = r_u32(0x800A7408u);
    second = r_u32(0x800A740Cu);
    third = r_u32(0x800A7404u);
    w_u32(0x800A7408u, first + second);
    w_u32(0x800A7404u, third + 1u);
    return 0u;
}

uint32 sub_8005A1EC(uint32 length, uint32 destination, uint32 mode, uint32 filename, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x28u;
    uint32 sectors = length + 2047u;
    uint32 result;
    uint32 value;
    uint32 divisor;
    uint32 progress;
    uint32 total;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x8005A1ECu, "1.EXE");
    w_u32(frame + 0x20u, context->return_address);
    w_u32(frame + 0x1Cu, context->caller_s3);
    w_u32(frame + 0x18u, context->caller_s2);
    w_u32(frame + 0x14u, context->caller_s1);
    w_u32(frame + 0x10u, context->caller_s0);
    if ((sint32)sectors < 0)
        sectors = length + 4094u;
    child.caller_s1 = 0xFFFFFFFFu;
    child.stack_pointer = frame;
    result = 0xFFFFFFFFu;
    if (CdRead((sint32)sectors >> 11, (uint32 *)psx_addr(destination, 1u), (sint32)mode) != 1u)
        goto restore;
    child.caller_s2 = CdReadSync(1, NULL);
    if (child.caller_s2 == 0xFFFFFFFFu)
        goto restore;
    child.caller_s0 = 1u;
    if ((sint32)child.caller_s2 >= 5)
    {
        divisor = r_u32(0x800A73FCu);
        if (divisor == 0u)
            xport_mips_break(7u);
        if (divisor == 0xFFFFFFFFu && child.caller_s2 == 0x80000000u)
            xport_mips_break(6u);
        child.caller_s0 = (uint32)((sint32)child.caller_s2 / (sint32)divisor) + 1u;
    }
    child.caller_s3 = 100u;
    for (;;)
    {
        child.caller_s1 = CdReadSync(1, NULL);
        value = child.caller_s2 - child.caller_s1;
        if ((sint32)child.caller_s1 <= 0)
            break;
        divisor = child.caller_s0;
        if (divisor == 0u)
            xport_mips_break(7u);
        if (divisor == 0xFFFFFFFFu && value == 0x80000000u)
            xport_mips_break(6u);
        progress = (uint32)((sint32)value / (sint32)divisor);
        value = r_u32(0x800A73FCu);
        ++progress;
        w_u32(0x800A740Cu, progress);
        if ((sint32)value < (sint32)progress)
            w_u32(0x800A740Cu, value);
        if (r_u32(0x800A740Cu) >= 100u)
        {
            value = r_u32(0x800A7408u);
            w_u32(0x800A740Cu, child.caller_s3 - value);
        }
        progress = r_u32(0x800A740Cu);
        total = r_u32(0x800A7408u);
        child.return_address = 0x8005A324u;
        sub_80059990(total + progress, &child);
    }
    if (child.caller_s1 == 0xFFFFFFFFu)
        goto restore;
    value = r_u32(0x800A7404u);
    total = r_u32(0x800A7400u);
    if ((sint32)value >= (sint32)total)
    {
        progress = r_u32(0x800A740Cu);
        total = r_u32(0x800A7408u);
        child.return_address = 0x8005A360u;
        sub_80059CE4(total + progress, &child);
        child.return_address = 0x8005A368u;
        sub_80059C2C(&child);
        total = r_u32(0x800A7408u);
        w_u32(0x800A740Cu, 100u - total);
    }
    else
    {
        value = r_u32(0x800A740Cu);
        child.caller_s0 = 0u;
        if (value >= 100u)
            w_u32(0x800A740Cu, 100u - r_u32(0x800A7408u));
        do
        {
            progress = r_u32(0x800A740Cu);
            total = r_u32(0x800A7408u);
            ++child.caller_s0;
            child.return_address = 0x8005A3B8u;
            sub_80059990(total + progress, &child);
        } while ((sint32)child.caller_s0 < 2);
    }
    result = child.caller_s1;
restore:
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x20u);
    context->caller_s3 = r_u32(frame + 0x1Cu);
    context->caller_s2 = r_u32(frame + 0x18u);
    context->caller_s1 = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_80059990(uint32 progress, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x80059990u, "1.EXE");
    // Loading progress no longer draws or waits for a presentation frame
    return r_u32(0x800A7410u);
}

uint32 sub_8003D7F0(uint32 language, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x58u;
    uint32 result;
    uint32 a, b, c, d;
    uint32 source, destination, index;
    GameGeometryCallContext child = *context;
    GameSceneCallContext scene;
    FUNCTION_MARKER(0x8003D7F0u, "1.EXE");
    w_u32(frame + 0x50u, context->return_address);
    w_u32(frame + 0x4Cu, context->caller_s5);
    w_u32(frame + 0x48u, context->caller_s4);
    w_u32(frame + 0x44u, context->caller_s3);
    w_u32(frame + 0x40u, context->caller_s2);
    w_u32(frame + 0x3Cu, context->caller_s1);
    w_u32(frame + 0x38u, context->caller_s0);
    if (language >= 5u)
        language = 0u;
    child.stack_pointer = frame;
    child.caller_s5 = 0x800A5EFCu;
    w_u8(frame + 0x28u, language + 48u);
    w_u8(frame + 0x29u, 0u);
    a = r_u32(child.caller_s5);
    b = r_u32(child.caller_s5 + 4u);
    c = r_u32(child.caller_s5 + 8u);
    w_u32(frame + 0x10u, a);
    w_u32(frame + 0x14u, b);
    w_u32(frame + 0x18u, c);
    child.caller_s1 = frame + 0x10u;
    child.caller_s2 = frame + 0x28u;
    strcat((char *)psx_addr(child.caller_s1, 1u), (const char *)psx_addr(child.caller_s2, 1u));
    strcat((char *)psx_addr(child.caller_s1, 1u), (const char *)psx_addr(0x800A5F08u, 1u));
    scene.stack_pointer = frame;
    scene.return_address = 0x8003D874u;
    scene.caller_s0 = child.caller_s0;
    child.caller_s0 = sub_8005A4D8(child.caller_s1, &scene);
    scene.caller_s0 = child.caller_s0;
    result = reserve_scene_space(child.caller_s0);
    child.caller_s0 = scene.caller_s0;
    child.caller_s4 = 0xFFFFFFFFu;
    child.caller_s3 = result;
    if (child.caller_s0 == child.caller_s4)
        goto restore;
    child.return_address = 0x8003D89Cu;
    sub_8005A0D8(child.caller_s1, child.caller_s3, child.caller_s0, &child);
    scene.caller_s0 = child.caller_s0;
    result = clear_scene_workspace(0x45Cu);
    child.caller_s0 = scene.caller_s0;
    a = r_u32(child.caller_s5);
    b = r_u32(child.caller_s5 + 4u);
    c = r_u32(child.caller_s5 + 8u);
    w_u32(frame + 0x10u, a);
    w_u32(frame + 0x14u, b);
    w_u32(frame + 0x18u, c);
    source = child.caller_s2;
    child.caller_s2 = result;
    strcat((char *)psx_addr(child.caller_s1, 1u), (const char *)psx_addr(source, 1u));
    strcat((char *)psx_addr(child.caller_s1, 1u), (const char *)psx_addr(0x800A5F10u, 1u));
    scene.caller_s0 = child.caller_s0;
    scene.return_address = 0x8003D8E4u;
    child.caller_s0 = sub_8005A4D8(child.caller_s1, &scene);
    result = child.caller_s0;
    if (child.caller_s0 == child.caller_s4)
        goto restore;
    child.return_address = 0x8003D8FCu;
    sub_8005A0D8(child.caller_s1, child.caller_s2, child.caller_s0, &child);
    a = r_u32(child.caller_s2);
    result = 12u;
    if (a != 12u)
        goto restore;
    source = child.caller_s2 + 0x390u;
    destination = 0x800A8740u;
    do
    {
        a = r_u32(source);
        b = r_u32(source + 4u);
        c = r_u32(source + 8u);
        d = r_u32(source + 12u);
        w_u32(destination, a);
        w_u32(destination + 4u, b);
        w_u32(destination + 8u, c);
        w_u32(destination + 12u, d);
        source += 16u;
        destination += 16u;
    } while (source != child.caller_s2 + 0x430u);
    load_weapon_parameters(xport_guest_cptr(child.caller_s2, child.caller_s0), child.caller_s0);
    result = r_u32(child.caller_s2 + 0x454u);
    if ((sint32)result > 0)
    {
        index = 0u;
        do
        {
            a = r_u32(child.caller_s2 + 0x45Cu + index * 4u);
            ++index;
            w_u32(0x800A8B38u + (index - 1u) * 4u, child.caller_s3 + a);
            result = (sint32)index < (sint32)r_u32(child.caller_s2 + 0x454u);
        } while (result != 0u);
    }
restore:
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x50u);
    context->caller_s5 = r_u32(frame + 0x4Cu);
    context->caller_s4 = r_u32(frame + 0x48u);
    context->caller_s3 = r_u32(frame + 0x44u);
    context->caller_s2 = r_u32(frame + 0x40u);
    context->caller_s1 = r_u32(frame + 0x3Cu);
    context->caller_s0 = r_u32(frame + 0x38u);
    return result;
}

#include "game_scene.h"


uint32 sub_80059990(uint32 progress, GameGeometryCallContext *context);
uint32 sub_800598CC(uint32 resource, GameGeometryCallContext *context);
uint32 sub_800439A4(uint32 color, uint32 number, uint32 subtract, uint32 x, GameGeometryCallContext *context);
uint32 sub_80059C2C(GameGeometryCallContext *context);



uint32 sub_8005A4D8(uint32 filename, GameSceneCallContext *context);
uint32 sub_8005A0D8(uint32 filename, uint32 destination, uint32 length, GameGeometryCallContext *context);

uint32 sub_8003BF34(uint32 filename, GameGeometryCallContext *context);
uint32 sub_8005A3E4(uint32 filename, uint32 destination, GameGeometryCallContext *context);
uint32 sub_8005A8F0(GameGeometryCallContext *context);
uint32 sub_80059A88(uint32 radius, uint32 angle);
uint32 sub_80059CE4(uint32 progress, GameGeometryCallContext *context);
uint32 sub_80059C2C(GameGeometryCallContext *context);
uint32 sub_8003C6D8(uint32 language, GameGeometryCallContext *context);
uint32 sub_8003BA80(uint32 mission, uint32 allocation, uint32 loading, GameGeometryCallContext *context);

uint32 sub_8005A8F0(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 pixels, result;
    FUNCTION_MARKER(0x8005A8F0u, "1.EXE");
    w_u16(frame + 0x10u, 0x140u);
    w_u16(frame + 0x14u, 0x2C0u);
    pixels = r_u32(0x800A62F0u);
    w_u32(frame + 0x18u, context->return_address);
    w_u16(frame + 0x12u, 0u);
    w_u16(frame + 0x16u, 0x200u);
    result = (uint32)LoadImagePSX((PSX_RECT *)psx_addr(frame + 0x10u, sizeof(PSX_RECT)), (uint32 *)psx_addr(pixels, 1u));
    context->return_address = r_u32(frame + 0x18u);
    return result;
}

uint32 sub_80059A88(uint32 radius, uint32 angle)
{
    uint32 color = (sint32)radius < 256 ? radius : 255u;
    uint32 pointer, phase, next, value, table, word, result;
    FUNCTION_MARKER(0x80059A88u, "1.EXE");
    w_u8(r_u32(0x800A7434u) + 3u, 5u);
    w_u8(r_u32(0x800A7434u) + 7u, 0x28u);
    pointer = r_u32(0x800A7434u);
    w_u8(pointer + 7u, r_u8(pointer + 7u) & 0xFDu);
    w_u8(r_u32(0x800A7434u) + 4u, color);
    w_u8(r_u32(0x800A7434u) + 5u, color);
    pointer = r_u32(0x800A7434u);
    angle <<= 7;
    w_u8(pointer + 6u, color);
    phase = (angle & 0xFFFu) << 1;
    value = (uint32)game_sine[phase >> 1] * radius;
    pointer = r_u32(0x800A7434u);
    w_u16(pointer + 8u, (uint32)((sint32)value / 4096) + 187u);
    value = (uint32)game_cosine[phase >> 1] * radius;
    w_u16(pointer + 10u, (uint32)((sint32)value / 4096) + 120u);
    next = ((angle + 128u) & 0xFFFu) << 1;
    value = (uint32)game_sine[next >> 1] * radius;
    w_u16(pointer + 12u, (uint32)((sint32)value / 4096) + 187u);
    value = (uint32)game_cosine[next >> 1] * radius;
    value = (uint32)((sint32)value / 4096) + 120u;
    table = game_display.ordering;
    w_u16(pointer + 14u, value);
    w_u16(pointer + 16u, 187u);
    w_u16(pointer + 20u, 187u);
    word = r_u32(pointer);
    w_u16(pointer + 18u, 144u);
    w_u16(pointer + 22u, 144u);
    value = r_u32(table + 0x140u);
    w_u32(pointer, (word & 0xFF000000u) | (value & 0xFFFFFFu));
    value = r_u32(table + 0x140u);
    w_u32(0x800A7434u, pointer + 0x18u);
    result = (value & 0xFF000000u) | (pointer & 0xFFFFFFu);
    w_u32(table + 0x140u, result);
    return result;
}

uint32 sub_80059CE4(uint32 progress, GameGeometryCallContext *context)
{
    FUNCTION_MARKER(0x80059CE4u, "1.EXE");
    // Skip the artificial countdown, explosion sound and white flash
    return sub_80059C2C(context);
}

uint32 sub_80059C2C(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x28u;
    uint32 result, mode;
    GameSceneCallContext scene;
    GameGeometryCallContext child = *context;
    FUNCTION_MARKER(0x80059C2Cu, "1.EXE");
    w_u32(frame + 0x24u, context->return_address);
    w_u32(frame + 0x20u, context->caller_s0);
    scene.stack_pointer = frame;
    scene.return_address = 0x80059C40u;
    scene.caller_s0 = context->caller_s0;
    initialize_lighting(1u);
    SetDispMask(1);
    child.stack_pointer = frame;
    child.caller_s0 = 0u;
    do
    {
        queue_blended_tile(150, 0xFFFFFFu, 1, -160, -120, 320, 256);
        update_lighting();
        mode = r_u32(0x800A9D60u) == 1u ? 2u : 0u;
        ++child.caller_s0;
        child.return_address = 0x80059CB4u;
        present_frame(mode);
        clear_actor_draws();
    } while ((sint32)child.caller_s0 < 2);
    scene.return_address = 0x80059CD0u;
    scene.caller_s0 = child.caller_s0;
    result = initialize_lighting(0u);
    context->caller_s1 = child.caller_s1;
    context->caller_s2 = child.caller_s2;
    context->caller_s3 = child.caller_s3;
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x24u);
    context->caller_s0 = r_u32(frame + 0x20u);
    return result;
}

uint32 sub_8003C6D8(uint32 language, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x50u;
    uint32 stage, first, second, third, fourth, result, offset, base, file_bytes = 0;
    GameGeometryCallContext child = *context;
    GameSceneCallContext scene;
    FUNCTION_MARKER(0x8003C6D8u, "1.EXE");
    w_u32(frame + 0x48u, context->return_address);
    w_u32(frame + 0x44u, context->caller_s3);
    w_u32(frame + 0x40u, context->caller_s2);
    w_u32(frame + 0x3Cu, context->caller_s1);
    w_u32(frame + 0x38u, context->caller_s0);
    if ((sint16)language < 5)
    {
        w_u8(frame + 0x28u, language + 48u);
        w_u8(frame + 0x29u, 0u);
    }
    child.stack_pointer = frame;
    child.caller_s2 = 0x800A5E28u;
    child.caller_s0 = frame + 0x10u;
    child.caller_s1 = frame + 0x28u;
    for (stage = 0u; stage < 2u; ++stage)
    {
        first = r_u32(child.caller_s2);
        second = r_u16(child.caller_s2 + 4u);
        third = r_u8(child.caller_s2 + 6u);
        w_u32(frame + 0x10u, first);
        w_u16(frame + 0x14u, second);
        w_u8(frame + 0x16u, third);
        strcat((char *)psx_addr(child.caller_s0, 1u), (char *)psx_addr(child.caller_s1, 1u));
        strcat((char *)psx_addr(child.caller_s0, 1u), (char *)psx_addr(stage == 0u ? 0x800A5E30u : 0x800A5E40u, 1u));
        scene.stack_pointer = frame;
        scene.return_address = stage == 0u ? 0x8003C75Cu : 0x8003C7CCu;
        scene.caller_s0 = child.caller_s0;
        child.caller_s3 = sub_8005A4D8(child.caller_s0, &scene);
        child.caller_s0 = scene.caller_s0;
        file_bytes = child.caller_s3;
        base = stage == 0u ? clear_scene_workspace(child.caller_s3) : reserve_scene_space(child.caller_s3);
        child.caller_s0 = scene.caller_s0;
        if (stage == 0u)
            w_u32(0x800A62F0u, base);
        first = child.caller_s0;
        if (stage != 0u)
            child.caller_s0 = base;
        child.return_address = stage == 0u ? 0x8003C780u : 0x8003C7ECu;
        sub_8005A0D8(first, base, child.caller_s3, &child);
        if (stage == 0u)
        {
            child.return_address = 0x8003C788u;
            sub_8005A8F0(&child);
            DrawSync(0);
        }
    }
    base = child.caller_s0;
    if (!base || file_bytes < 24u)
        abort();
    uint32 sections = r_u32(base);
    if (sections < 5u || sections >= file_bytes / 4u)
        abort();
    offset = (sections + 1u) << 2;
    first = r_u32(base + 4u);
    second = r_u32(base + 8u);
    third = r_u32(base + 12u);
    fourth = r_u32(base + 16u);
    uint32 fifth = r_u32(base + 20u);
    if ((uint64)offset + first + second + third + fourth + fifth > file_bytes)
        abort();
    uint32 directory = base + offset + first;
    uint8 *data = psx_addr(directory, second + third + fourth + fifth);
    bind_scene_models(data, second, third);
    result = first + second + third;
    bind_map_objects(data + second + third, fourth, base + offset + result);
    result += fourth;
    bind_collision_shapes(data + second + third + fourth, fifth);
    context->caller_s4 = child.caller_s4;
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x48u);
    context->caller_s3 = r_u32(frame + 0x44u);
    context->caller_s2 = r_u32(frame + 0x40u);
    context->caller_s1 = r_u32(frame + 0x3Cu);
    context->caller_s0 = r_u32(frame + 0x38u);
    return result;
}

uint32 sub_8003BA80(uint32 mission, uint32 allocation, uint32 loading, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x40u;
    uint32 words[4], i, phase, source, flag, quotient, remainder, result, destination;
    GameGeometryCallContext child = *context;
    GameSceneCallContext scene;
    FUNCTION_MARKER(0x8003BA80u, "1.EXE");
    w_u32(frame + 0x34u, context->caller_s3);
    w_u32(frame + 0x38u, context->caller_s4);
    w_u32(frame + 0x3Cu, context->return_address);
    w_u32(frame + 0x30u, context->caller_s2);
    w_u32(frame + 0x2Cu, context->caller_s1);
    w_u32(frame + 0x28u, context->caller_s0);
    child.stack_pointer = frame;
    child.caller_s3 = allocation;
    child.caller_s4 = loading;
    for (i = 0u; i < 4u; ++i)
        words[i] = r_u32(0x800A5D58u + i * 4u);
    for (i = 0u; i < 4u; ++i)
        w_u32(frame + 0x10u + i * 4u, words[i]);
    words[0] = r_u32(0x800A5D68u);
    words[1] = r_u32(0x800A5D6Cu);
    w_u32(frame + 0x20u, words[0]);
    w_u32(frame + 0x24u, words[1]);
    flag = r_u32(0x800A9760u);
    child.caller_s2 = 1u;
    child.caller_s1 = frame + 0x10u;
    if (flag == 1u)
    {
        mission = r_u32(0x800A9764u);
        flag = r_u32(0x800A9760u);
    }
    for (phase = 0u; phase < 4u; ++phase)
    {
        source = 0x800A5D58u;
        if (phase == 1u)
        {
            if (flag != child.caller_s2)
                continue;
            source = 0x800A5D70u;
        }
        if (phase == 2u)
        {
            if (r_u32(0x800A8690u) != 2u)
                continue;
        }
        if (phase == 3u)
        {
            if (r_u32(0x800A8690u) != child.caller_s2)
                continue;
            source = 0x800A5D88u;
        }
        if (phase == 0u || phase == 2u)
        {
            for (i = 0u; i < 4u; ++i)
                words[i] = r_u32(source + i * 4u);
            for (i = 0u; i < 4u; ++i)
                w_u32(frame + 0x10u + i * 4u, words[i]);
            words[0] = r_u32(source + 0x10u);
            words[1] = r_u16(source + 0x14u);
            words[2] = r_u8(source + 0x16u);
            w_u32(frame + 0x20u, words[0]);
            w_u16(frame + 0x24u, words[1]);
            w_u8(frame + 0x26u, words[2]);
        }
        else
        {
            for (i = 0u; i < 3u; ++i)
                words[i] = r_u32(source + i * 4u);
            for (i = 0u; i < 3u; ++i)
                w_u32(frame + 0x10u + i * 4u, words[i]);
            words[0] = r_u32(source + 0xCu);
            words[1] = r_u32(source + 0x10u);
            words[2] = r_u16(source + 0x14u);
            w_u32(frame + 0x1Cu, words[0]);
            w_u32(frame + 0x20u, words[1]);
            w_u16(frame + 0x24u, words[2]);
            w_u8(frame + 0x26u, r_u8(source + 0x16u));
        }
        if (phase == 2u)
            mission += 50u;
    }
    quotient = (uint32)((sint32)mission / 10);
    remainder = mission - quotient * 10u;
    w_u8(frame + 0x1Au, (uint32)r_u8(0x800A8FD4u) + 48u);
    child.caller_s0 = quotient;
    w_u8(frame + 0x1Cu, quotient + 48u);
    w_u8(frame + 0x1Eu, quotient + 48u);
    w_u8(frame + 0x1Fu, remainder + 48u);
    scene.stack_pointer = frame;
    scene.return_address = 0x8003BCA4u;
    scene.caller_s0 = child.caller_s0;
    child.caller_s0 = sub_8005A4D8(child.caller_s1, &scene);
    if ((sint32)child.caller_s0 <= 0)
    {
        child.return_address = 0x8003BCB8u;
        sub_8003BF34(child.caller_s1, &child);
    }
    if (child.caller_s3 == child.caller_s2)
    {
        scene.caller_s0 = child.caller_s0;
        result = reserve_scene_space(child.caller_s0);
        child.caller_s0 = scene.caller_s0;
        w_u32(0x800A62FCu, result);
    }
    if (child.caller_s3 == 0u)
    {
        scene.caller_s0 = child.caller_s0;
        result = clear_scene_workspace(child.caller_s0);
        child.caller_s0 = scene.caller_s0;
        w_u32(0x800A62FCu, result);
    }
    destination = r_u32(0x800A62FCu);
    if (child.caller_s4 == 0u)
    {
        child.return_address = 0x8003BD00u;
        sub_8005A3E4(child.caller_s1, destination, &child);
    }
    else
    {
        child.return_address = 0x8003BD18u;
        sub_8005A0D8(child.caller_s1, destination, child.caller_s0, &child);
    }
    destination = r_u32(0x800A62FCu);
    if ((sint16)r_u16(destination + 2u) != 192 || (sint32)child.caller_s0 <= 0)
    {
        child.return_address = 0x8003BD44u;
        sub_8003BF34(frame + 0x10u, &child);
    }
    mission_file_bytes = child.caller_s0;
    result = r_u8(r_u32(0x800A62FCu));
    context->caller_s5 = child.caller_s5;
    context->caller_s6 = child.caller_s6;
    context->caller_s7 = child.caller_s7;
    context->return_address = r_u32(frame + 0x3Cu);
    context->caller_s4 = r_u32(frame + 0x38u);
    context->caller_s3 = r_u32(frame + 0x34u);
    context->caller_s2 = r_u32(frame + 0x30u);
    context->caller_s1 = r_u32(frame + 0x2Cu);
    context->caller_s0 = r_u32(frame + 0x28u);
    return result;
}
