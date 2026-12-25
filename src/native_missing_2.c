#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "sprite_effects.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "map_objects.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "segment_collision.h"
#include "object_heap.h"
#include "map_window.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "native_call_dispatch.h"
#include "game_scene.h"

uint32 sub_800329EC(void);
uint32 sub_80032B4C(void);
void sub_800796DC(GameMainCallContext *context);
void sub_80079C20(GameMainCallContext *context);

/* FUNCTION_MARKER: sub_800732F8 */
uint32 sub_800732F8(uint32 data, GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i, sum = 0;
    for (i = 1; i <= 100; ++i)
        sum += r_u32(data + i * 4u);
    return draft_scratch_result(native_stack_mark, (uint64)(sum != r_u32(data)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8007361C */
uint32 sub_8007361C(uint32 count, GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = 0;
    while (count--)
        result = (uint32)VSync(0);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8006F2F4 */
uint32 sub_8006F2F4(uint32 mask)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i;
    for (i = 0; i < 20; ++i)
        w_u16(0x800A905Cu + i * 2u, (mask & (1u << i)) != 0);
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80073438 */
uint32 sub_80073438(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    player_credits = saved_credits;
    equip_armor((uint32)(int32)(int16)(r_u16(0x800A7A1Cu) | 255u));
    w_u32(0x800A854Cu, r_u32(0x800A7A20u));
    equip_tires((uint32)(int32)(int16)r_u16(0x800A7A24u));
    equip_engine((uint32)(int32)(int16)r_u16(0x800A7A28u));
    player_state.fuel = 100;
    set_vehicle_health(2048);
    player_state.health = 2048;
    w_u32(0x800A84A0u, r_u32(0x800A7A2Cu));
    return draft_scratch_result(native_stack_mark, (uint64)(2048));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80070518(void);
uint32 sub_80070540(void);
uint32 sub_800704E8(void);
uint32 sub_80059E2C(GameSceneCallContext *context);
uint32 sub_8007A7AC(uint32 mode);
uint32 sub_8007D3F0(uint32 destination, uint32 filename);

static void native_missing_frame(uint32 mode, uint32 audio, GameGeometryCallContext *context)
{
    update_frame_ticks();
    resolve_actor_contacts();
    update_scene_actors(mode);
    update_map_window(camera_view.pos, 0);
    update_camera_view();
    position_background_model();
    prepare_scene_view();
    draw_scene();
    draw_scene_sprites();
    sound_update_loops();
    if (audio)
        sub_80070568();
    present_frame(1);
    advance_model_animation();
    clear_actor_draws();
}

/* FUNCTION_MARKER: sub_80042D64 */
uint32 sub_80042D64(uint32 count, GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    do
    {
        do
        {
            --count;
            native_missing_frame(0, 0, context);
        } while ((int32)count > 0);
    } while (game_display.active);
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80042E14 */
uint32 sub_80042E14(GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    start_screen_fade(1, 12, 0);
    do
    {
        native_missing_frame(0, 0, context);
    } while (!screen_fade.complete || game_display.active);
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80042ED4 */
uint32 sub_80042ED4(GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sound_mix.music_active = 1;
    sub_8003708C();
    w_u32(0x800A7BF8u, 0);
    w_u32(0x800A6EC4u, 0);
    controller_set_previous(65535);
    w_u32(0x800A7F0Cu, 0);
    w_u32(0x800A84DCu, 0);
    start_screen_fade(1, 12, 3);
    if (r_u32(0x800A9760u) == 1)
        sub_80070518();
    else
        sub_80070540();
    for (;;)
    {
        native_missing_frame(3, 1, context);
        if ((r_u32(0x800A7F0Cu) || r_u32(0x800A84DCu) == 1) && !r_u32(0x800A6EC4u))
        {
            w_u32(0x800A9758u, 0);
            w_u32(0x800A6EC4u, 1);
        }
        if (r_u32(0x800A6EC4u) == 1)
        {
            start_screen_fade(1, 12, 0);
            w_u32(0x800A6EC4u, 2);
        }
        if (r_u32(0x800A6EC4u) == 2 && screen_fade.complete && !game_display.active)
            return draft_scratch_result(native_stack_mark, (uint64)(0));
    }

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8004307C */
uint32 sub_8004307C(GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result;
    sound_mix.music_active = 1;
    sub_8003708C();
    w_u32(0x800A7BF8u, 0);
    w_u32(0x800A6EC4u, 0);
    start_screen_fade(1, 12, 3);
    result = r_u32(0x800A9760u);
    if (result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    sub_800704E8();
    for (;;)
    {
        native_missing_frame(3, 1, context);
        if (r_u32(0x800A7BF8u) && !r_u32(0x800A6EC4u))
        {
            w_u32(0x800A9758u, 0);
            w_u32(0x800A6EC4u, 1);
        }
        if (r_u32(0x800A6EC4u) == 1)
        {
            start_screen_fade(1, 12, 0);
            w_u32(0x800A6EC4u, 2);
        }
        if (r_u32(0x800A6EC4u) == 2 && screen_fade.complete && !game_display.active)
            return draft_scratch_result(native_stack_mark, (uint64)(0));
    }

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8003BF34 */
uint32 sub_8003BF34(uint32 filename, GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    for (;;)
    {
        sub_80044534(8421504, 0x800A5DC8u, 0, (uint32)-6);
        sub_80044534(8421504, filename, 0, 20);
        update_lighting();
        clear_actor_draws();
        present_frame(0);
    }

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80059E4C */
uint32 sub_80059E4C(uint32 filename, GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 found = 0;
    GameSceneCallContext scene = {context->stack_pointer, context->return_address, context->caller_s0};
    if (r_u32(0x800A9D58u) != 1)
        return draft_scratch_result(native_stack_mark, (uint64)(1));
    for (;;)
    {
        uint32 status = sub_8007A7AC(1);
        if (status & 16u)
        {
            sub_80044534(8421504, r_u32(0x800A8BFCu), 0, (uint32)-12);
            sub_80044534(8421504, r_u32(0x800A8BECu), 0, 1);
        }
        else if (status & 5u)
            sub_80044534(8421504, r_u32(0x800A8BE8u), 0, (uint32)-6);
        else if ((status & 2u) && !found)
        {
            if (!sub_8007D3F0(0x800A8670u, 0x800A6290u))
            {
                sub_80044534(8421504, r_u32(0x800A8C00u), 0, (uint32)-24);
                sub_80044534(8421504, r_u32(0x800A8BCCu), 0, 1);
                sub_80044534(8421504, r_u32(0x800A8BFCu), 0, 14);
                sub_80059E2C(&scene);
            }
            else if (sub_8007D3F0(0x800A8670u, filename))
            {
                sub_80044534(8421504, r_u32(0x800A8C3Cu), 0, (uint32)-6);
                found = 1;
            }
            else
            {
                sub_80044534(8421504, r_u32(0x800A8BCCu), 0, (uint32)-12);
                sub_80044534(8421504, r_u32(0x800A8BFCu), 0, 1);
            }
        }
        update_lighting();
        clear_actor_draws();
        present_frame(r_u32(0x800A9D60u) == 1 ? 2 : 0);
        if (found)
            return draft_scratch_result(native_stack_mark, (uint64)(1));
    }

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_800535DC */
uint32 sub_800535DC(uint32 object, uint32 mode, uint32 model, uint32 distance, GameGeometryCallContext *context)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 frame = context->stack_pointer - 72u, second = r_u16(context->stack_pointer + 16u), duration = r_u32(context->stack_pointer + 24u), child, i;
    child = create_model_actor(148);
    for (i = 56; i < 148; ++i)
        w_u8(child + i, 0);
    w_u8(child + 34u, 8);
    w_u32(child + 8u, object);
    w_u8(child + 14u, (r_u8(child + 14u) | 2u) & 0xF5u);
    w_u32(child, 0x80052FB0u);
    w_u16(child + 32u, scene_model_id((uint32)(int32)(int16)model));
    if (r_u8(object + 14u) & 2u)
        w_u8(child + 14u, r_u8(child + 14u) | 2u);
    if (r_u8(object + 14u) & 8u)
        w_u8(child + 14u, r_u8(child + 14u) | 8u);
    w_u32(child + 16u, 0x80090AE8u);
    w_u16(child + 56u, 9);
    w_u8(child + 13u, r_u8(object + 13u));
    for (i = 36; i <= 52; i += 4)
        w_u32(child + i, r_u32(object + i));
    w_u16(frame + 16u, 0);
    w_u16(frame + 18u, 0);
    w_u16(frame + 20u, distance + second);
    camera_rotate_offset(object + 36u, frame + 16u, frame + 24u);
    w_u32(child + 20u, r_u32(object + 20u) + r_u32(frame + 24u));
    w_u32(child + 28u, r_u32(object + 28u) + r_u32(frame + 32u));
    w_u32(child + 24u, r_u32(object + 24u));
    w_u16(child + 58u, duration);
    w_u16(child + 136u, vector_bearing(0u - r_u32(frame + 24u), 0u - r_u32(frame + 32u)));
    w_u16(child + 138u, 2048);
    w_u16(child + 144u, distance);
    w_u16(child + 146u, second);
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8002B198(child, child + 64u)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_800329EC */
uint32 sub_800329EC(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i, result = 1;
    if (r_u32(0x800A9760u) != 1)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    for (i = 0; i < 4; ++i)
    {
        result = 0x800A97E4u + i * 30u + 6u * r_u32(0x800A9764u) + r_u32(0x800A9768u);
        w_u8(result, (uint8)game_clocks.race_display.part[i]);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static uint32 native_missing_timer(uint32 base)
{
    uint32 offset = 6u * r_u32(0x800A9764u) + r_u32(0x800A9768u);
    return record_centiseconds(r_u8(base + offset), r_u8(base + 30u + offset), r_u8(base + 60u + offset), r_u8(base + 90u + offset));
}

/* FUNCTION_MARKER: sub_80032B4C */
uint32 sub_80032B4C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 previous = native_missing_timer(0x800A976Cu), result = (int32)native_missing_timer(0x800A97E4u) < (int32)previous, i;
    if (result)
    {
        for (i = 0; i < 4; ++i)
        {
            uint32 offset = i * 30u + 6u * r_u32(0x800A9764u) + r_u32(0x800A9768u);
            w_u8(0x800A976Cu + offset, r_u8(0x800A97E4u + offset));
        }
        w_u32(0x800A985Cu, 1);
        w_u32(0x800A6C4Cu, 0);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}


uint32 sub_80071434(void);

/* FUNCTION_MARKER: sub_80070518 */
uint32 sub_80070518(void)
{
    w_u32(0x800A6464u, 27);
    return sub_80070428();
}

/* FUNCTION_MARKER: sub_80070540 */
uint32 sub_80070540(void)
{
    w_u32(0x800A6464u, 26);
    return sub_80070428();
}

/* FUNCTION_MARKER: sub_800704E8 */
uint32 sub_800704E8(void)
{
    w_u32(0x800A6464u, 17);
    sub_80070428();
    return sub_80071434();
}


/* FUNCTION_MARKER: sub_80031F3C */
void sub_80031F3C(uint32 bytes, uint32 cursor, uint32 value, uint32 count)
{
    uint32 i;
    for (i = 0; (int32)i < (int32)count; ++i)
    {
        int32 bit = (int32)r_u32(cursor), byte = bit / 8;
        if ((value >> (i & 31u)) & 1u)
        {
            uint32 address = bytes + (uint32)byte;
            w_u8(address, r_u8(address) | (1u << ((uint32)(bit - byte * 8) & 31u)));
        }
        w_u32(cursor, (uint32)bit + 1u);
    }
}

/* FUNCTION_MARKER: sub_80031FBC */
uint32 sub_80031FBC(uint32 bytes, uint32 cursor, uint32 count)
{
    uint32 result = 0;
    int32 i = (int32)(count - 1u);
    for (; i >= 0; --i)
    {
        int32 bit = (int32)(r_u32(cursor) - 1u), byte = bit / 8;
        w_u32(cursor, (uint32)bit);
        if ((r_u8(bytes + (uint32)byte) >> ((uint32)(bit - byte * 8) & 31u)) & 1u)
            result |= 1u << ((uint32)i & 31u);
    }
    return result;
}

/* FUNCTION_MARKER: sub_80032024 */
uint32 sub_80032024(uint32 bytes, uint32 index)
{
    int32 bit = (int32)index, byte = bit / 8;
    return (r_u8(bytes + (uint32)byte) >> ((uint32)(bit - byte * 8) & 31u)) & 1u;
}

/* FUNCTION_MARKER: sub_80032050 */
uint32 sub_80032050(uint32 bytes, uint32 value, uint32 index)
{
    int32 bit = (int32)index, byte = bit / 8;
    uint32 shift = (uint32)(bit - byte * 8) & 31u, result = value << shift, address = bytes + (uint32)byte;
    w_u8(address, (r_u8(address) & ~(1u << shift)) | result);
    return result;
}

/* FUNCTION_MARKER: sub_80032094 */
uint32 sub_80032094(uint32 bytes, uint32 cursor)
{
    uint32 mark = draft_scratch_mark(), temp = draft_scratch_adapter(12), remaining = r_u32(cursor), result = 1, i = 0, n;
    for (n = 0; n < 6; ++n)
        w_u8(temp + n, r_u8(bytes + n));
    w_u32(temp + 8u, remaining);
    while (remaining)
    {
        uint32 bits = sub_80031FBC(temp, temp + 8u, 3);
        remaining -= 3u;
        result += 1u + 5u * (result + 2u * i + bits);
        ++i;
    }
    return (uint32)draft_scratch_result(mark, result & 4095u);
}

/* FUNCTION_MARKER: sub_80032138 */
uint32 sub_80032138(uint32 bytes)
{
    static const uint32 mask[] = {180, 147, 86, 169, 101, 150};
    uint32 i, result = 0;
    for (i = 0; i < 6; ++i)
    {
        uint32 value = r_u8(bytes + i) ^ mask[i];
        w_u8(bytes + i, value);
        if (i == 4)
            result = value;
    }
    return result;
}

/* FUNCTION_MARKER: sub_80071AAC */
uint32 sub_80071AAC(uint32 value, uint32 alphabet)
{
    uint32 i;
    for (i = 0; i < 32; ++i)
        if (r_u8(alphabet + i) == (value & 255u))
            return i;
    return 0;
}

/* FUNCTION_MARKER: sub_80071AE0 */
uint32 sub_80071AE0(uint32 source, uint32 destination, uint32 alphabet)
{
    uint32 i = 9, result;
    do
    {
        --i;
        result = 2u * sub_80071AAC(r_u8(source + i), alphabet);
        w_u8(destination + i, result);
    } while (i);
    return result;
}

/* FUNCTION_MARKER: sub_80032184 */
uint32 sub_80032184(void)
{
    uint32 mark = draft_scratch_mark(), temp = draft_scratch_adapter(48), packed = temp, cursor = temp + 8u, shuffled = temp + 16u, encoded = temp + 24u, extraction = temp + 32u, i, result;
    uint32 mode = controller_layout_code(), selected = r_u32(0x800A84A0u), total = r_u32(0x800A854Cu), first = (uint32)(int32)(int16)equipped_tires(), second = (uint32)(int32)(int16)equipped_engine(), score = player_credits;
    for (i = 0; i < 6; ++i)
        w_u8(packed + i, 0);
    w_u32(cursor, 0);
    sub_80031F3C(packed, cursor, selected, 3);
    sub_80031F3C(packed, cursor, first, 2);
    sub_80031F3C(packed, cursor, mode, 3);
    sub_80031F3C(packed, cursor, second, 2);
    sub_80031F3C(packed, cursor, score, 17);
    sub_80031F3C(packed, cursor, total, 6);
    result = sub_80032094(packed, cursor);
    sub_80031F3C(packed, cursor, result, 12);
    for (i = 0; i < 45; ++i)
        sub_80032050(shuffled, sub_80032024(packed, i), r_u8(0x8008B88Cu + i));
    sub_80032138(shuffled);
    for (i = 0; i < 6; ++i)
    {
        uint32 byte = r_u8(shuffled + i);
        w_u8(packed + i, byte);
        w_u8(encoded + i, byte);
    }
    w_u32(extraction, r_u32(cursor));
    for (i = 0; i < 9; ++i)
    {
        result = r_u8(0x800A5B78u + sub_80031FBC(encoded, extraction, 5));
        w_u8(0x800A852Cu - i, result);
    }
    w_u8(0x800A852Du, 0);
    return (uint32)draft_scratch_result(mark, result);
}

/* FUNCTION_MARKER: sub_80071434 */
uint32 sub_80071434(void)
{
    sub_80032184();
    w_u32(0x8009206Cu, r_u32(0x800A8524u));
    w_u32(0x80092070u, r_u32(0x800A8528u));
    w_u8(0x80092074u, r_u8(0x800A852Cu));
    return sub_80071AE0(0x8009206Cu, 0x80092078u, 0x800A5B78u);
}

uint32 sub_8005E200(uint32 mode)
{
    FUNCTION_MARKER(0x8005E200u, "1.EXE");
    if (r_u8(0x800A7E84u) == 0u)
    {
        w_u8(0x800A7E82u, 1u);
        w_u8(0x800A7E83u, mode);
    }
    else if (r_u8(0x800A7E83u) != 0u)
    {
        w_u8(0x800A7E82u, 1u);
        w_u8(0x800A7E83u, 1u);
    }
    return 1u;
}

uint32 sub_80049D98(uint32 wrapper)
{
    ROAD_NODE *entry;
    uint32 object, packed, distance, dx, mirror;
    FUNCTION_MARKER(0x80049D98u, "1.EXE");
    w_u32(0x800A6FD0u, 0u);
    w_u16(r_u32(wrapper) + 112u, 0u);
    w_u8(r_u32(wrapper) + 199u, 1u);
    object = r_u32(wrapper);
    while ((uint32)(sint32)(sint16)r_u16(object + 188u) < roads.node_count)
    {
        if ((sint32)r_u32(0x800A6FD0u) >= 10)
            break;
        entry = route_node((uint32)(sint32)(sint16)r_u16(object + 188u));
        dx = r_u32(r_u32(wrapper) + 20u) - ((entry->position & 0x3FFu) << 9u);
        entry = route_node((uint32)(sint32)(sint16)r_u16(r_u32(wrapper) + 188u));
        distance = vector_length(dx, r_u32(r_u32(wrapper) + 28u) - (((entry->position >> 10u) & 0x3FFu) << 9u));
        object = r_u32(wrapper);
        if ((sint32)distance < (sint32)r_u32(object + 80u))
        {
            w_u32(object + 80u, distance);
            object = r_u32(wrapper);
            w_u16(object + 170u, r_u16(object + 188u));
        }
        object = r_u32(wrapper);
        w_u16(object + 188u, r_u16(object + 188u) + 1u);
        object = r_u32(wrapper);
        w_u32(0x800A6FD0u, r_u32(0x800A6FD0u) + 1u);
    }
    if ((uint32)(sint32)(sint16)r_u16(r_u32(wrapper) + 188u) < roads.node_count)
        return 0u;
    entry = route_node((uint32)(sint32)(sint16)r_u16(r_u32(wrapper) + 170u));
    packed = entry->position;
    object = r_u32(wrapper);
    w_u32(object + 20u, (packed & 0x3FFu) << 9u);
    w_u32(object + 128u, (packed & 0x3FFu) << 9u);
    packed = entry->position;
    object = r_u32(wrapper);
    w_u32(object + 28u, ((packed >> 10u) & 0x3FFu) << 9u);
    w_u32(object + 136u, ((packed >> 10u) & 0x3FFu) << 9u);
    packed = entry->position;
    object = r_u32(wrapper);
    w_u32(object + 24u, 0u - ((packed >> 12u) & 0xFF00u));
    w_u32(object + 132u, 0u - ((packed >> 12u) & 0xFF00u));
    mirror = r_u32(0x800A6EF4u);
    if (mirror != 0u)
    {
        w_u32(mirror, r_u32(r_u32(wrapper) + 128u));
        w_u32(mirror + 4u, r_u32(r_u32(wrapper) + 136u));
        w_u32(mirror + 8u, r_u32(r_u32(wrapper) + 132u));
    }
    w_u8(r_u32(wrapper) + 199u, 0u);
    w_u8(r_u32(wrapper) + 87u, 1u);
    w_u16(r_u32(wrapper) + 152u, 0u);
    return 1u;
}

uint32 sub_80048D30(uint32 object, uint32 position, uint32 target, uint32 velocity, uint32 direction, uint32 drive, uint32 turn_step)
{
    uint32 bearing, angle, magnitude, acceleration, vx, vz, result;
    sint32 difference, absolute, step = (sint16)turn_step;
    FUNCTION_MARKER(0x80048D30u, "1.EXE");
    vector_bearing(r_u32(target) - r_u32(position), r_u32(target + 8u) - r_u32(position + 8u));
    bearing = vector_bearing(r_u32(target) - r_u32(position), r_u32(target + 8u) - r_u32(position + 8u));
    vector_length(r_u32(target) - r_u32(position), r_u32(target + 8u) - r_u32(position + 8u));
    angle = (bearing - r_u16(direction)) & 0xFFFu;
    difference = angle >= 2049u ? (sint16)(angle | 0xF000u) : (sint32)angle;
    absolute = difference < 0 ? -difference : difference;
    if (step >= absolute)
    {
        w_u16(direction, r_u16(direction) + (uint32)difference);
        w_u16(object + 112u, 0u);
    }
    else
    {
        w_u16(direction, r_u16(direction) + turn_step * (uint32)((difference >> 31) | 1));
    }
    angle = r_u16(direction) & 0xFFFu;
    acceleration = (uint32)(((sint32)drive >> 31) | 1) * (frame_ticks << 4u);
    vx = r_u32(velocity) + (uint32)((sint32)(acceleration * (uint32)game_sine[angle]) >> 12);
    vz = r_u32(velocity + 8u) + (uint32)((sint32)(acceleration * (uint32)game_cosine[angle]) >> 12);
    bearing = vector_bearing(vx, vz);
    magnitude = vector_length(vx, vz);
    magnitude -= (uint32)((sint32)magnitude >> 7);
    if ((sint32)magnitude < 64)
        magnitude = 0u;
    angle = bearing & 0xFFFu;
    w_u32(velocity, (uint32)((sint32)(magnitude * (uint32)game_sine[angle]) >> 12));
    w_u32(velocity + 8u, (uint32)((sint32)(magnitude * (uint32)game_cosine[angle]) >> 12));
    acceleration = (uint32)(sint32)(sint16)(uint16)frame_ticks;
    w_u32(position, r_u32(position) + (uint32)((sint32)(acceleration * vx) >> 8));
    result = r_u32(position + 8u) + (uint32)((sint32)(acceleration * vz) >> 8);
    w_u32(position + 8u, result);
    w_u8(object + 199u, 0u);
    return result;
}

uint32 projectile_hit_pedestrian(const CONTACT *left, const CONTACT *right)
{
    ACTOR *object = left->actor, *target = right->actor;
    uint32 mark = draft_scratch_mark();
    uint32 radius = left->size + right->size;
    uint32 dy = object->draw.position[1] - target->draw.position[1];
    uint32 result, scratch, x, z, angle, damage, remaining;
    static const sint16 square[8] = {100, -100, 100, 100, -100, 100, -100, -100};
    FUNCTION_MARKER(0x8002CBD8u, "1.EXE");
    if ((sint32)dy < 0)
        dy = target->draw.position[1] - object->draw.position[1];
    result = (sint32)radius < (sint32)dy;
    if (result)
        return draft_scratch_result(mark, result);
    result = 0;
    if (target == object->shooter)
        return draft_scratch_result(mark, result);
    result = (uint32)(sint32)(sint16)target->health;
    if (!result)
        return draft_scratch_result(mark, result);
    scratch = draft_scratch_adapter(88u);
    x = target->draw.position[0];
    z = target->draw.position[2];
    w_u32(scratch + 32u, left->previous[0] - x);
    w_u32(scratch + 40u, left->previous[2] - z);
    w_u32(scratch + 48u, object->draw.position[0] - x);
    w_u32(scratch + 56u, object->draw.position[2] - z);
    for (uint32 index = 0u; index < 8u; ++index)
        w_u16(scratch + 4u * index, (uint16)square[index]);
    result = (uint32)clip_segment_to_quad(scratch + 48u, scratch + 32u, scratch);
    if ((result << 16u) == 0u)
        return draft_scratch_result(mark, 255u);
    target->trigger = 255u;
    angle = vector_bearing(object->draw.position[0] - left->previous[0], object->draw.position[2] - left->previous[2]) & 0xFFFu;
    uint32 impulse[3] = {(uint32)game_sine[angle] << 8, 0, (uint32)game_cosine[angle] << 8};
    target->methods->apply_velocity(target, impulse);
    object->draw.position[0] = x + r_u32(scratch + 32u);
    object->draw.position[2] = z + r_u32(scratch + 40u);
    trigger_projectile(object);
    result = (uint32)(sint32)(sint16)target->health;
    if ((sint32)result < 0)
        return draft_scratch_result(mark, result);
    damage = (uint32)apply_weapon_damage(&target->armor, (uint32)(sint32)(sint16)object->weapon_type);
    remaining = target->health - damage;
    target->health = remaining;
    result = 1u;
    if ((sint16)remaining <= 0)
    {
        if ((sint16)remaining < 0)
        {
            target->health = 0u;
            w_u16(0x800A9310u, 0u);
            w_u16(0x800A930Eu, 0u);
        }
    }
    else if ((sint16)target->team == 1)
    {
        w_u16(0x800A930Eu, remaining);
        w_u16(0x800A930Cu, r_u16(target + 166u));
        result = (uint8)target->armor;
        w_u16(0x800A9310u, result);
    }
    return draft_scratch_result(mark, result);
}

uint32 sub_8004C8A8(uint32 object)
{
    sint32 timer = (sint16)r_u16(object + 170u);
    uint32 result;
    FUNCTION_MARKER(0x8004C8A8u, "1.EXE");
    if (timer > 0)
        w_u16(object + 170u, (uint32)timer - 1u);
    if (r_u8(object + 198u) == 9u)
        w_u16(object + 168u, 0u);
    result = 0u - (uint32)(sint32)(sint8)r_u8(object + 87u);
    w_u16(object + 114u, 120u);
    w_u8(object + 87u, result);
    return result;
}

uint32 sub_8004BBBC(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x8004BBBCu, "1.EXE");
    draft_call_adapter(0x8004D8B4u, object);
    queue_message((uint32)(sint32)(sint16)r_u16(object + 74u), (uint32)(sint32)(sint16)r_u16(object + 68u), 1u);
    start_sinking(object, mode);
    w_u32(object, 0x80045510u);
    return 0x80045510u;
}
