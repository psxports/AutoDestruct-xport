#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "actor_animation.h"
#include "sprite_effects.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "native_call_dispatch.h"

/* FUNCTION_MARKER: sub_8002DFF8 */
uint32 sub_8002DFF8(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    if (a2 & 0x41u)
        w_u16(a1 + 80u, (uint16)(0u - (r_u16(a3 + 8u) << 4)));
    if (a2 & 0x208u)
        w_u16(a1 + 80u, (uint16)(0u - (r_u16(a3) << 4)));
    if (a2 & 0x104u)
        w_u16(a1 + 80u, (uint16)(r_u16(a3 + 8u) << 4));
    if (a2 & 0x820u)
        w_u16(a1 + 80u, (uint16)(r_u16(a3) << 4));
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8002ACCC(a1, a2 & 0xFFFFu, a3)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8005612C */
uint32 sub_8005612C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 first = road_node(a2)->position, second = road_node(a3)->position;
    uint32 lateral = 500u * (uint32)mission_data.lane_sign, angle = vector_bearing((second & 1023u) - (first & 1023u), ((second >> 10) & 1023u) - ((first >> 10) & 1023u)) & 4095u;
    uint32 sine = (uint32)game_sine[angle], cosine = (uint32)game_cosine[angle], result;
    w_u16(a1 + 76u, (uint16)angle);
    first = road_node(a2)->position;
    w_u32(a1 + 68u, ((first & 1023u) << 9) + (uint32)((int32)(900u * sine + lateral * cosine) >> 12));
    result = (((first >> 10) & 1023u) << 9) + (uint32)((int32)(900u * cosine - lateral * sine) >> 12);
    w_u32(a1 + 72u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80066984(const MAP_EFFECT *a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80066984u, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 object = create_model_actor(84u), packed = a1->position, i;
    w_u32(object + 20u, a2 + (packed & 4095u));
    w_u32(object + 28u, a3 + ((packed >> 12) & 4095u));
    w_u32(object + 24u, 0u - (uint16)(a1->orientation));
    w_u8(object + 14u, r_u8(object + 14u) | 2u);
    w_u8(object + 34u, 17u);
    w_u32(object, 0x80066AECu);
    w_u16(object + 32u, map_effect_model((uint8)(a1->links >> 24)));
    w_u8(object + 14u, r_u8(object + 14u) | 0x20u);
    make_yaw_rotation((a1->orientation >> 14) & 0xF80u, object + 36u);
    w_u32(object + 8u, map_effect_id(a1));
    w_u32(object + 16u, 0x800910B4u);
    w_u16(object + 60u, 0u);
    w_u16(object + 54u, (uint16)(((int32)r_u32(object + 20u) >> 12) + 80 * ((int32)r_u32(object + 28u) >> 12)));
    for (i = 0; i < 6u; ++i)
    {
        static const uint32 offsets[6] = {64u, 68u, 70u, 72u, 76u, 78u};
        w_u16(object + offsets[i], 0u);
    }
    w_u16(object + 62u, (uint16)((a1->orientation >> 14) & 0xF80u));
    if (map_objects.number == 4u)
        w_u16(object + 80u, 0u);
    w_u16(object + 80u, 3u);
    w_u16(object + 56u, 0u);
    return draft_scratch_result(native_stack_mark, (uint64)(object));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8002AF4C */
uint32 sub_8002AF4C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    static const uint32 zmask[4] = {0x11u, 0x12u, 0x44u, 0x48u};
    static const uint32 xmask[4] = {0x81u, 0x22u, 0x24u, 0x88u};
    uint32 i, result = 136u;
    for (i = 0; i < 4u; ++i)
    {
        uint32 entry = a1 + i * 16u, delta, value;
        if ((a2 & zmask[i]) == zmask[i] && !(r_u32(entry + 8u) & 0xF0000u))
            delta = r_u32(a3 + 8u);
        else if ((a2 & xmask[i]) == xmask[i])
        {
            result = r_u32(entry + 8u) & 0xF0000u;
            if (result)
                continue;
            delta = r_u32(a3);
        }
        else
        {
            if (i == 3u)
                result = 136u;
            continue;
        }
        value = r_u32(entry + 12u);
        result = ((uint32)((int32)(value << 4) >> 4) - (delta << 16)) & 0xFFFFFFFu;
        w_u32(entry + 12u, (value & 0xF0000000u) | result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8005780C */
uint32 sub_8005780C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(12u), result;
    w_u32(a1, 0x80056AA8u);
    w_u32(a1 + 16u, 0x80090B6Cu);
    w_u16(a1 + 56u, (uint16)a2);
    w_u16(a1 + 78u, (uint16)a3);
    w_u16(a1 + 10u, 0u);
    w_u32(a1 + 80u, vector_length(r_u32(a1 + 68u) - r_u32(a1 + 20u), r_u32(a1 + 72u) - r_u32(a1 + 28u)));
    w_u8(a1 + 91u, r_u8(a1 + 91u) | 0x80u);
    w_u32(scratch, r_u32(a1 + 68u));
    w_u32(scratch + 4u, r_u32(a1 + 24u));
    w_u32(scratch + 8u, r_u32(a1 + 72u));
    if (r_u8(a1 + 90u) != 7u)
    {
        result = segment_clear_path(a1 + 20u, scratch, 0u);
        if ((result << 16) && (int16)r_u16(a1 + 58u) > 0)
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int32)(int16)r_u16(a1 + 58u)));
        draft_call_adapter(0x8005792Cu, a1);
        w_u8(a1 + 90u, 8u);
    }
    result = (game_random() % 30u + 30u) * r_u32(0x800A56C0u);
    w_u32(a1 + 80u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 collide_pedestrian(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002C9D4u, "1.EXE");
    ACTOR *a1 = left->actor, *a2 = right->actor;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 motion[3] = {0}, result;
    int32 dx = (int32)(a2->draw.position[0] - a1->draw.position[0]), dz = (int32)(a2->draw.position[2] - a1->draw.position[2]), dy = (int32)(a2->draw.position[1] - a1->draw.position[1]);
    if (dx < 0)
        dx = (int32)(0u - (uint32)dx);
    if (dz < 0)
        dz = (int32)(0u - (uint32)dz);
    if (dy < 0)
        dy = (int32)(0u - (uint32)dy);
    if (dx >= 220 || dz >= 220 || dy >= 300)
    {
        result = (uint32)(int32)(int16)a2->health;
        if ((int32)result < 0)
        {
            result = vector_length(a1->draw.position[0] - a2->draw.position[0], a1->draw.position[2] - a2->draw.position[2]) < 600u;
            if (result)
            {
                result = vector_bearing(a1->draw.position[0] - a2->draw.position[0], a1->draw.position[2] - a2->draw.position[2]) + 2048u;
                a2->trigger = 128u;
                a2->pedestrian.next_heading = (uint16)result;
            }
        }
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    a2->trigger = 255u;
    a1->methods->velocity(a1, motion);
    a2->methods->apply_velocity(a2, motion);
    result = (uint32)(int32)(int16)a2->health;
    if ((int32)result > 0)
    {
        uint32 health = a2->health - (vector_length(motion[0], motion[2]) >> 16);
        a2->health = (uint16)health;
        if ((int16)a2->team == 1)
        {
            w_u16(0x800A930Eu, (uint16)health);
            w_u16(0x800A930Cu, r_u16(a2 + 166u));
            w_u16(0x800A9310u, (uint8)a2->armor);
        }
        result = (uint32)(int32)(int16)a2->health;
        if ((int32)result < 0)
        {
            a2->health = 0u;
            w_u16(0x800A9310u, 0u);
            w_u16(0x800A930Eu, 0u);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8003B990 */
uint32 sub_8003B990(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(24u), i;
    int32 number = (int16)(a1 + 50u), tens = number / 10;
    for (i = 0; i < 24u; ++i)
        w_u8(scratch + i, r_u8(0x800A5D58u + i));
    w_u8(scratch + 10u, (uint8)(r_u8(0x800A8FD4u) + 48u));
    w_u8(scratch + 12u, (uint8)(tens + 48));
    w_u8(scratch + 14u, (uint8)(tens + 48));
    w_u8(scratch + 15u, (uint8)(number % 10 + 48));
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int32)(int16)sub_8005A54C(scratch)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80071148 */
void sub_80071148(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 buttons = (uint32)draft_call_adapter(0x800389DCu), entry = r_u32(0x80091EE0u + r_u32(0x800A645Cu) * 12u) + a1 * 16u;
    int32 value = (int16)r_u16(entry + 14u);
    uint32 kind;
    if (buttons & 0x8000u)
        value -= 2;
    if (buttons & 0x2000u)
        value += 2;
    value = (int32)sub_80071960((uint32)value, 64u);
    entry = r_u32(0x80091EE0u + r_u32(0x800A645Cu) * 12u) + a1 * 16u;
    w_u16(entry + 14u, (uint16)value);
    kind = r_u32(entry);
    if (kind == 128u)
    {
        sound_mix.music = (uint32)((uint32)value << 9);
        sound_set_cd_volume((uint32)(int32)(int16)((uint32)value << 9));
    }
    else if (kind == 129u)
    {
        sound_mix.effects = (sint16)((uint16)((uint32)value << 8));
        sound_set_effects_volume((uint32)(int32)(int16)((uint32)value << 8));
    }
    else
    {
        sound_mix.speech = (uint32)((uint32)value << 9);
        if (!(uint16)sound_mix.music_active)
            sound_set_cd_volume((uint32)(int32)(int16)((uint32)value << 9));
    }

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_800717A8 */
uint32 sub_800717A8(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(2u), taps, held, old = r_u32(a4), selected = old, code = r_u8(a2 + old), result;
    w_u8(scratch, r_u8(0x800A647Cu));
    w_u8(scratch + 1u, r_u8(0x800A647Du));
    taps = (uint32)draft_call_adapter(0x80038970u, 0xFFFF8000u);
    taps |= (uint32)draft_call_adapter(0x80038970u, 0x2000u);
    held = (uint32)draft_call_adapter(0x800389DCu);
    if (held & 0x5000u)
    {
        if (held & 0x4000u)
            ++code;
        if (held & 0x1000u)
            --code;
        code &= 63u;
        w_u8(a1 + old, r_u8(0x800A5B78u + (code >> 1)));
        if ((code >> 1) != (r_u8(a2 + old) >> 1))
            sound_play(36u, 2048u, 192u, NULL);
        w_u8(a2 + old, (uint8)code);
    }
    else
    {
        if (taps & 0x2000u)
            ++selected;
        if (taps & 0x8000u)
            --selected;
        selected = sub_80071960(selected, a3);
        if (selected != old)
            sound_play(29u, 2048u, 255u, NULL);
    }
    w_u8(scratch, r_u8(a1 + old));
    result = sub_80043820(scratch, 0x7F7F7Fu, old * 15u + 125u, 87u, 99u, 1u);
    w_u32(a4, selected);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_800714A4 */
void sub_800714A4(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 menu = r_u32(0x800A645Cu), entry, buttons, state, timer;
    buttons = (uint32)draft_call_adapter(0x80038970u, 64u);
    buttons |= (uint32)draft_call_adapter(0x80038970u, 16u);
    entry = r_u32(0x80091EE0u + r_u32(0x800A645Cu) * 12u) + a1 * 16u;
    if (buttons & 16u)
    {
        w_u16(entry + 14u, 0u);
        sub_800703B4();
        {
            draft_scratch_release(native_stack_mark);
            return;
        }
    }
    state = r_u16(entry + 14u) & 255u;
    timer = r_u16(entry + 14u) >> 8;
    sub_80070D6C(95u, 70u, 186u, 50u, 101u);
    switch (state)
    {
        case 0u:
            if (r_u32(0x800A7F0Cu) != 6u)
            {
                timer = 0u;
                state = 1u;
            }
            break;
        case 1u:
            sub_800717A8(0x8009206Cu, 0x80092078u, 8u, 0x800A6478u);
            if (buttons & 64u)
            {
                timer = 0u;
                state = draft_call_adapter(0x80032388u, 0x8009206Cu) ? 3u : 2u;
            }
            break;
        case 2u:
        case 3u:
            sub_80043820(sub_8006F554(r_u32(0x800A8D44u), state == 3u), 0x7F7F7Fu, 125u, 100u, 100u, 0u);
            timer += frame_ticks;
            if ((int32)timer >= 64)
                state = state == 2u ? 4u : 5u;
            break;
        case 4u:
            w_u32(0x800A7F0Cu, 6u);
            w_u16(entry + 14u, 0u);
            sub_8007040C();
            {
                draft_scratch_release(native_stack_mark);
                return;
            }
        case 5u:
            w_u16(entry + 14u, 0u);
            sub_800703B4();
            {
                draft_scratch_release(native_stack_mark);
                return;
            }
        default:
            break;
    }
    sub_80043820(0x8009206Cu, 5197647u, 125u, 87u, 100u, 1u);
    if (menu == r_u32(0x800A645Cu))
        w_u16(r_u32(0x80091EE0u + menu * 12u) + a1 * 16u + 14u, (uint16)((timer << 8) | state));

    draft_scratch_release(native_stack_mark);
}

static uint32 draft_round2_matrix_element(uint32 matrix, uint32 row, uint32 column)
{
    return (uint32)(int32)(int16)r_u16(matrix + row * 6u + column * 2u);
}

/* FUNCTION_MARKER: sub_8005536C */
uint32 sub_8005536C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 invert = (a2 >> 2) & 1u, first = r_u8(0x800A61D8u + ((a2 >> 3) & 3u)), second = r_u8(0x800A61E0u + first + invert), third = r_u8(0x800A61E0u + first + 1u - invert);
    uint32 n, d, cosine, result, x, y;
    int32 length;
    if (a2 & 2u)
    {
        n = draft_round2_matrix_element(a1, first, third);
        d = draft_round2_matrix_element(a1, first, second);
        cosine = (uint32)game_cosine[vector_bearing(n, d) & 4095u];
        length = cosine ? (int32)((int64)(int32)(d << 12) / (int32)cosine) : (int32)n;
        if (length > 0)
        {
            w_u16(a3, (uint16)vector_bearing(draft_round2_matrix_element(a1, first, second), draft_round2_matrix_element(a1, first, third)));
            w_u16(a3 + 2u, (uint16)vector_bearing((uint32)length, draft_round2_matrix_element(a1, first, first)));
            x = draft_round2_matrix_element(a1, second, first);
            y = 0u - draft_round2_matrix_element(a1, third, first);
            result = vector_bearing(x, y);
            w_u16(a3 + 4u, (uint16)result);
        }
        else
        {
            w_u16(a3, (uint16)vector_bearing(0u - draft_round2_matrix_element(a1, second, third), draft_round2_matrix_element(a1, second, second)));
            result = vector_bearing((uint32)length, draft_round2_matrix_element(a1, first, first));
            w_u16(a3 + 2u, (uint16)result);
            w_u16(a3 + 4u, 0u);
        }
    }
    else
    {
        n = draft_round2_matrix_element(a1, second, first);
        d = draft_round2_matrix_element(a1, first, first);
        cosine = (uint32)game_cosine[vector_bearing(n, d) & 4095u];
        length = cosine ? (int32)((int64)(int32)(d << 12) / (int32)cosine) : (int32)n;
        if (length > 0)
        {
            w_u16(a3, (uint16)vector_bearing(draft_round2_matrix_element(a1, third, second), draft_round2_matrix_element(a1, third, third)));
            w_u16(a3 + 2u, (uint16)vector_bearing(0u - draft_round2_matrix_element(a1, third, first), (uint32)length));
            result = vector_bearing(draft_round2_matrix_element(a1, second, first), draft_round2_matrix_element(a1, first, first));
            w_u16(a3 + 4u, (uint16)result);
        }
        else
        {
            w_u16(a3, (uint16)vector_bearing(0u - draft_round2_matrix_element(a1, second, third), draft_round2_matrix_element(a1, second, second)));
            result = vector_bearing(0u - draft_round2_matrix_element(a1, third, first), (uint32)length);
            w_u16(a3 + 2u, (uint16)result);
            w_u16(a3 + 4u, 0u);
        }
    }
    if (invert)
    {
        w_u16(a3, (uint16)(0u - r_u16(a3)));
        w_u16(a3 + 4u, (uint16)(0u - r_u16(a3 + 4u)));
        result = 0u - r_u16(a3 + 2u);
        w_u16(a3 + 2u, (uint16)result);
    }
    if (a2 & 1u)
    {
        uint16 value = r_u16(a3);
        result = r_u16(a3 + 4u);
        w_u16(a3, (uint16)result);
        w_u16(a3 + 4u, value);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 setup_message_view(MESSAGE_ENTRY *a1)
{
    FUNCTION_MARKER(0x80034868u, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    MISSION_MESSAGE *message = a1->id ? mission_message(a1->id) : NULL;
    ACTOR *object, *follower;
    uint32 mode, rejected = 0u;
    if (r_u32(0x800A8E70u) == 1u)
        select_inset_viewport();
    if (!r_u16(0x800A6D10u))
    {
        if ((int32)r_u32(0x800A9A34u) >= 40 && !r_u32(0x800A8E70u))
        {
            sub_80034820(2u, mission_actor(0)->draw.position);
            goto record;
        }
        if (!message || !message->priority)
        {
            uint32 flags, type;
            follower = mission_actor(a1->subjects->actor_id);
            flags = follower->flags;
            rejected = !(flags & 8u);
            if (!rejected && !(flags & 2u))
            {
                type = follower->kind & 15u;
                rejected = type != 5u && type != 13u;
            }
        }
        if (rejected)
        {
            if (!r_u32(0x800A84D4u))
            {
                if (r_u32(0x800A8E70u) == 1u)
                    sub_80034820((message ? (uint32)message->view : 0u) - 1u, mission_actor(0)->draw.position);
                if (!r_u32(0x800A84D4u) && !r_u32(0x800A8E70u))
                    draft_call_adapter(0x8005CBC8u, 2u, mission_actor(0)->draw.position);
            }
        }
        else
        {
            if (!r_u32(0x800A84D4u) && r_u32(0x800A8E70u) == 1u)
            {
                follower = mission_actor(a1->subjects->actor_id);
                sub_80034820((message ? (uint32)message->view : 0u) - 1u, follower->draw.position);
            }
            if (!r_u32(0x800A84D4u) && !r_u32(0x800A8E70u))
            {
                follower = mission_actor(a1->subjects->actor_id);
                draft_call_adapter(0x8005CBC8u, 2u, follower->draw.position);
            }
        }
        mode = r_u32(0x800A84D4u);
        if (mode == 1u)
        {
            if (map_objects.number != 4u)
            {
                if (!rejected)
                    follower = mission_actor(a1->subjects->actor_id);
                sub_80034820(2u, rejected ? mission_actor(0)->draw.position : follower->draw.position);
            }
            if (mode == r_u32(0x800A84D4u) && map_objects.number == 4u)
                sub_80034820(2u, mission_actor(0)->draw.position);
        }
    record:
        messages.selected = a1;
    }
    if (!r_u16(0x800A6D00u))
    {
        if (r_u32(0x800A8E70u) == 1u)
        {
            w_u16(0x800A7E7Au, 10000u);
            draft_call_adapter(0x8005E258u, message ? (uint32)message->view : 0u);
            sub_8005CB7C();
        }
        else
            draft_call_adapter(0x8005CC08u, scene_actors.camera_target->draw.position);
        w_u16(0x800A6D00u, 1u);
    }
    if (r_u32(0x800A8690u) == 2u)
    {
        object = mission_actor(a1->subjects->actor_id);
        select_mission_target(object);
        select_camera_target(object);
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005BF3Cu, object)));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(2u));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8002AA2C */
uint32 sub_8002AA2C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 mode = (int16)a3;
    uint32 target = a2, result = 0u, damage;
    trigger_projectile(a1);
    if (mode == 1)
    {
        uint16 armor = 0;
        damage = (uint32)apply_weapon_damage(&armor, (uint32)(int32)(int16)r_u16(a1 + 58u));
        result = (uint32)(int32)(int16)r_u16(target + 58u);
        if (!result)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        w_u16(target + 58u, (uint16)(result - damage));
        result = (result - damage) << 16;
        if ((int32)result > 0)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        w_u16(target + 58u, 0u);
        sound_stop_loop(&target->voice);
        if (r_u32(a1 + 16u) == mission_targets.player)
        {
            uint32 kills;
            if (!mission_result)
                w_u32(0x800A9A34u, r_u32(0x800A9A34u) + 1u);
            kills = r_u32(0x800A9A34u);
            if (kills == 10u || kills == 20u || kills == 40u)
            {
                w_u32(0x800A6258u, 90u);
                if (kills == 40u)
                    mission_result = 2u;
            }
        }
    }
    else if (mode < 2)
    {
        if (mode == 0)
        {
            result = 1u;
            if (player_state.health && !r_u32(0x800A6450u))
            {
                damage = (uint32)(int32)(int16)apply_weapon_damage(&player_armor, (uint32)(int32)(int16)r_u16(a1 + 58u));
                equip_armor((uint32)(sint16)player_armor);
                player_state.health = player_state.health - damage;
                set_vehicle_health((uint32)(sint16)player_state.health);
                if ((int32)player_state.health <= 0)
                {
                    player_state.health = 0u;
                    result = 0u;
                }
            }
            if (result)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
        }
    }
    else if (mode == 2)
    {
        result = sub_8002A908(a1, a2);
        if (result)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    else if (mode == 9)
    {
        target = mission_actor(r_s16(a2 + 58u));
        mode = (int16)r_u16(target + 56u);
        result = (uint32)(int32)(int16)r_u16(target + 58u);
        if (!result)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        result = sub_8002A908(a1, target);
        if (result)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        w_u16(a2 + 56u, 9u);
        w_u16(a2 + 58u, 0u);
        w_u8(a2 + 13u, 2u);
        draft_call_adapter(0x80052988u, a2);
        sprite_start_actor_fire(a2);
    }
    w_u16(target + 56u, (uint16)mode);
    w_u16(a1 + 56u, 4u);
    draft_call_adapter(0x80052988u, target);
    ACTOR *fire = sprite_start_actor_fire(target);
    return draft_scratch_result(native_stack_mark, object_heap_base + fire->block.offset + 8u);

    draft_scratch_release(native_stack_mark);
}

uint32 draw_actor_textured_triangles(uint32 output, const MODEL_RENDER *render, const uint32 *records, uint32 primitive_count, const uint32 **next_source)
{
    MODEL_VERTICES vertex_base = render->vertices;
    uint32 ordering_table = render->ordering;
    uint32 depth_bias = render->depth_bias;
    FUNCTION_MARKER(0x8001C114u, "1.EXE");

    uint32 cursor = output, i;
    for (i = 0; i < primitive_count; ++i)
    {
        const TEXTURED_TRIANGLE *face = (const TEXTURED_TRIANGLE *)records;
        records += 7;
        uint32 j, depth, screen[3];
        sint32 area;
        for (j = 0; j < 3u; ++j)
        {
            const MODEL_VERTEX *vertex = model_vertex(vertex_base, face->point[j]);
            xport_gte_write_data(j * 2u, vertex->words[0]);
            xport_gte_write_data(j * 2u + 1u, vertex->words[1]);
        }
        xport_gte_execute(0x280030u);
        xport_gte_execute(0x158002Du);
        depth = xport_gte_read_data(7u);
        if (!depth)
            continue;
        xport_gte_execute(0x1400006u);
        area = (sint32)xport_gte_read_data(24u);
        if (area < 0)
            continue;
        for (j = 0; j < 3u; ++j)
        {
            screen[j] = xport_gte_read_data(12u + j);
        }
        w_u32(cursor + 8u, screen[0]);
        w_u32(cursor + 16u, screen[1]);
        w_u32(cursor + 24u, screen[2]);
        w_u32(cursor + 12u, face->uv[0]);
        w_u32(cursor + 20u, face->uv[1]);
        w_u32(cursor + 28u, face->uv[2]);
        w_u32(cursor + 4u, face->color);
        uint32 link = ordering_table + (depth_bias + (depth >> 3)) * 4u;
        w_u32(cursor, (r_u32(link) & 0xFFFFFFu) | 0x07000000u);
        w_u32(link, (r_u32(link) & 0xFF000000u) | (cursor & 0xFFFFFFu));
        cursor += 32u;
    }
    *next_source = records;
    return cursor;
}
