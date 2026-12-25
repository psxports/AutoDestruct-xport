#include "player_state.h"
#include "mission.h"
#include "guidance.h"
#include "weapons.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "object_heap.h"
#include "placement_effect.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "native_game_save.h"
#include "psx.h"
#include "draft_signatures.h"
#include "draft_adapters.h"

static sint32 draft12_abs(sint32 v)
{
    return v < 0 ? -v : v;
}

static sint32 draft12_angle(sint32 v)
{
    v &= 4095;
    return v >= 2049 ? v - 4096 : v;
}

static sint32 draft12_cos(uint32 a)
{
    return game_sine[a & 4095u];
}

static sint32 draft12_sin(uint32 a)
{
    return game_cosine[a & 4095u];
}

static sint32 draft12_div(sint32 n, sint32 d)
{
    if (d == 0)
    {
        xport_mips_break(7);
        return 0;
    }
    if (d == -1 && n == (sint32)0x80000000)
    {
        xport_mips_break(6);
        return 0;
    }
    return n / d;
}

// FUNCTION_MARKER sub_8005A54C
uint32 sub_8005A54C(uint32 file)
{
    size_t size = 0u;
    // The sole mission caller uses only the missing-file sentinel
    return xport_cd_file_size(file, "DATA", &size) ? 1u : 0xFFFFFFFFu;
}

// FUNCTION_MARKER sub_80035664
void sub_80035664(uint32 count)
{
    uint32 native_stack_mark = draft_scratch_mark();
    uint32 frames;
    w_u32(0x800A6C64, 0);
    if ((sint32)count > 0)
    {
        do
        {
            update_frame_ticks();
            resolve_actor_contacts();
            update_scene_actors(2);
            clear_actor_draws();
            draft_call_adapter(0x8007F8C8, 0);
            frames = r_u32(0x800A6C64) + 1;
            w_u32(0x800A6C64, frames);
        } while ((sint32)frames < (sint32)count);
    }
    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8003708C
uint32 sub_8003708C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch;
    if (r_u32(0x800A5C60u) == 1u)
    {
        scratch = draft_scratch_adapter(8u);
        sound_mix.music_active = 1;
        w_u32(0x800A9308u, r_u32(0x800A5C30u));
        w_u32(0x800A7EE0u, r_u32(0x800A5C34u));
        w_u32(0x800A7FA8u, r_u32(0x800A5C38u));
        w_u8(0x800A9A40u, r_u8(0x800A9678u));
        w_u8(0x800A9A41u, r_u8(0x800A9679u));
        // TODO Bind original CD SDK targets
        w_u32(0x800A7BE0u, (uint32)draft_call_adapter(0x8007B4A0u, 13u, 0x800A9A40u));
        if ((sint32)r_u32(0x800A7FA8u) < (sint32)r_u32(0x800A9308u))
            w_u32(0x800A7FA8u, r_u32(0x800A9308u));
        draft_call_adapter(0x8007B7B4u, r_u32(0x800A7FA8u), scratch);
        w_u32(0x800A7BE0u, (uint32)draft_call_adapter(0x8007B368u, 6u, scratch, 0u));
        w_u32(0x800A5C60u, 0);
        sound_set_cd_volume(sound_mix.music);
        w_u32(0x800A966Cu, 60);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800734C0
uint32 sub_800734C0(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value, result;
    player_state.fuel = 100;
    player_state.health = 2048;
    // TODO Bind original parameter setter targets
    set_vehicle_health(2048u);
    value = (uint32)(sint32)(sint16)equipped_armor();
    equip_armor(value | 255u);
    saved_credits = player_credits;
    w_u32(0x800A7A1Cu, (uint32)(sint32)(sint16)equipped_armor());
    w_u32(0x800A7A20u, r_u32(0x800A854Cu));
    w_u32(0x800A7A24u, (uint32)(sint32)(sint16)equipped_tires());
    result = (uint32)(sint32)(sint16)equipped_engine();
    w_u32(0x800A7A28u, result);
    w_u32(0x800A7A2Cu, r_u32(0x800A84A0u));
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80048F9C
uint32 sub_80048F9C(uint32 position, uint32 velocity, uint32 direction, uint32 kind)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 tick = frame_ticks, heading, result;
    sint32 speed, extra = 0, angle, current;
    w_u32(position, r_u32(position) + (uint32)((sint32)(tick * r_u32(velocity)) >> 8));
    w_u32(position + 8u, r_u32(position + 8u) + (uint32)((sint32)(tick * r_u32(velocity + 8u)) >> 8));
    heading = (sint16)vector_bearing(r_u32(velocity), r_u32(velocity + 8u));
    // TODO Bind original distance target
    speed = (sint32)vector_length(r_u32(velocity), r_u32(velocity + 8u));
    if ((sint16)kind == 12 && speed >= 257)
    {
        current = r_u16(direction);
        angle = draft12_angle((sint32)heading - current);
        if (draft12_abs(angle) < 21)
            w_u16(direction, (uint32)(angle + current));
        else
            w_u16(direction, (uint32)(current + ((angle >> 31) | 1) * ((1280 * ((sint32)(frame_ticks << 8))) >> 16)));
        extra = speed >> 4;
    }
    speed -= (speed >> 5) + extra;
    if (speed < 64)
        speed = 0;
    w_u32(velocity, (uint32)((speed * draft12_cos(heading)) >> 12));
    result = (uint32)((speed * draft12_sin(heading)) >> 12);
    w_u32(velocity + 8u, result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 draw_map_flat_triangles(uint32 packet, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ot = render->ordering;
    uint32 bias = render->depth_bias;
    FUNCTION_MARKER(0x80019220, "1.EXE");

    const MODEL_VERTEX *address;
    uint32 i, j, depth, entry;
    for (i = 0; i < count; ++i)
    {
        const LIT_TRIANGLE *face = (const LIT_TRIANGLE *)source;
        source += 4;
        for (j = 0; j < 3; ++j)
        {
            address = model_vertex(vertices, face->point[j]);
            xport_gte_write_data(j * 2u, address->words[0]);
            xport_gte_write_data(j * 2u + 1u, address->words[1]);
        }
        xport_gte_execute(0x280030u);
        address = model_vertex(vertices, face->normal);
        xport_gte_write_data(0, address->words[0]);
        xport_gte_write_data(1, address->words[1]);
        xport_gte_execute(0x1400006u);
        if ((sint32)xport_gte_read_data(24) >= 0)
        {
            xport_gte_execute(0x158002Du);
            depth = xport_gte_read_data(7);
            if (depth)
            {
                w_u32(packet + 8u, xport_gte_read_data(12));
                w_u32(packet + 12u, xport_gte_read_data(13));
                w_u32(packet + 16u, xport_gte_read_data(14));
                xport_gte_write_data(6, face->color);
                xport_gte_execute(0x108041Bu);
                entry = ot + 4u * (bias + (depth >> 3));
                w_u32(packet, (r_u32(entry) & 0xffffffu) | 0x4000000u);
                w_u32(entry, (r_u32(entry) & 0xff000000u) | (packet & 0xffffffu));
                w_u32(packet + 4u, xport_gte_read_data(22));
                packet += 20u;
            }
        }
    }
    *next = source;
    return packet;
}

// FUNCTION_MARKER sub_8002BC6C
uint32 sub_8002BC6C(uint32 object, uint32 target, uint32 output)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(20u), vector = scratch + 8u, i, angle, result;
    sint32 velocity, magnitude;
    w_u32(scratch, r_u32(0x800A5794u));
    w_u32(scratch + 4u, r_u32(0x800A5798u));
    for (i = 0; i < 12; i += 4)
        w_u32(vector + i, r_u32(0x800A579Cu + i));
    // TODO Bind original indirect orientation and speed callbacks
    draft_call_adapter(r_u32(r_u32(object + 16u) + 20u), object, scratch);
    angle = (vector_bearing(r_u32(target + 20u) - r_u32(object + 20u), r_u32(target + 28u) - r_u32(object + 28u)) - 2048u - r_u16(scratch + 2u)) & 4095u;
    velocity = (sint32)draft_call_adapter(r_u32(r_u32(object + 16u)), object);
    velocity = angle < 2049u ? -(sint32)velocity >> 16 : velocity >> 16;
    if ((sint16)r_u16(object + 44u) < 0)
        velocity = -(sint16)velocity;
    velocity = (sint16)velocity;
    // reuse the orientation buffer as a vector with only its x component
    w_u16(scratch + 2u, 0u);
    w_u16(scratch + 4u, 0u);
    magnitude = draft12_abs(velocity);
    result = magnitude < 3;
    if (magnitude >= 3)
    {
        velocity = (magnitude >= 10 ? 15 : 10) * ((velocity >> 31) | 1);
        w_u16(scratch, (uint32)velocity);
        transform_add_offset(object + 36u, vector, scratch);
        w_u32(output, r_u32(output) + (r_u32(vector) << 16));
        result = r_u32(output + 8u) + (r_u32(vector + 8u) << 16);
        w_u32(output + 8u, result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8002B7FC
uint32 sub_8002B7FC(uint32 position, uint32 mask, uint32 offsets, uint32 strength)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i, scratch, result;
    sint32 count = (sint32)strength >> 18;
    if (count >= 6)
        count = 5;
    for (i = 0; i < 8; ++i)
        if ((mask & (1u << i)) << 16)
            break;
    if (i == 8)
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    scratch = draft_scratch_adapter(12u);
    w_u32(scratch, r_u32(position) + (sint16)r_u16(offsets + i * 8u));
    w_u32(scratch + 4u, r_u32(position + 4u) + (sint16)r_u16(offsets + i * 8u + 2u));
    w_u32(scratch + 8u, r_u32(position + 8u) + (sint16)r_u16(offsets + i * 8u + 4u));
    if ((sint32)strength > 1310720)
        strength = 1310720;
    result = (sint32)strength > 0x80000;
    if (result)
    {
        emit_ground_debris(scratch, scene_model_id(38), (uint32)((sint32)strength >> 6), (uint32)(sint32)(sint16)count, 0);
        // TODO Bind original sound target
        sound_play(9u, 2048u, 0u, scratch);
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(15u, 2048u, 0u, scratch)));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8004915C
uint32 sub_8004915C(uint32 parameters)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 object = r_u32(parameters), target, limit = 5, begin, end, index, frequency, random;
    sint32 angle;
    if (!r_u16(object + 70u) && r_u32(0x800A8690u))
        limit = 10;
    uint32 speed = vector_length(r_u32(object + 100u), r_u32(object + 104u));
    object = r_u32(parameters);
    if (speed < 4096u && ((sint32)limit < r_s8(object + 84u) || (r_s8(object + 86u) && limit < 10)))
    {
        if ((sint8)r_u8(object + 85u) <= 0)
        {
            w_u8(object + 198u, r_u8(object + 198u) ? 8u : 16u);
            random = game_random();
            object = r_u32(parameters);
            w_u8(object + 85u, random % 6u + 1u);
        }
        object = r_u32(parameters);
        if (r_s16(object + 166u) / 2 < r_s16(object + 58u))
            w_u8(object + 86u, 0);
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    w_u8(object + 86u, 0);
    target = r_u32(parameters + 4u);
    if ((segment_clear_path(object + 20u, target + 20u, 0) << 16) == 0)
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    object = r_u32(parameters);
    angle = draft12_abs((sint16)r_u16(parameters + 26u));
    if (angle < 1949 || r_u8(object + 197u) == 22u || r_u8(object + 197u) - 8u < 2u)
    {
        if (angle >= 100)
            return draft_scratch_result(native_stack_mark, (uint64)(0));
        begin = 0x800A60C8u + 20u * (uint32)(angle / 25);
        end = begin + 20u;
    }
    else
    {
        begin = 0x800A60B0u + 6u * (uint32)((2048 - angle) / 25);
        end = begin + 6u;
    }
    for (; begin < end; ++begin)
    {
        object = r_u32(parameters);
        index = r_u8(begin);
        if ((1u << (index & 31u)) & r_u32(object + 148u))
        {
            random = game_random();
            frequency = r_u8(0x800A6118u + r_u8(begin));
            if (!frequency)
            {
                xport_mips_break(7);
                return draft_scratch_result(native_stack_mark, 0);
            }
            if (random % frequency == 0)
            {
                object = r_u32(parameters);
                w_u8(object + 84u, r_u8(object + 84u) + 1u);
                return draft_scratch_result(native_stack_mark, (uint64)(r_u8(begin) + 1u));
            }
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80066AEC
uint32 sub_80066AEC(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sint32 speed, x, z, amount;
    uint32 remaining, kind;
    if (r_u8(object + 12u) < 4u)
        return draft_scratch_result(native_stack_mark, (uint64)(1));
    if (!r_u16(object + 56u))
        goto render;
    // TODO Bind original speed and velocity normalization targets
    speed = (sint32)vector_length((uint32)(sint32)(sint16)r_u16(object + 68u), (uint32)(sint32)(sint16)r_u16(object + 72u));
    remaining = r_u16(object + 80u) - 1u;
    w_u16(object + 80u, remaining);
    if ((sint16)r_u16(object + 82u) >= speed && (remaining << 16))
    {
        w_u16(object + 56u, 0);
        goto render;
    }
    if (speed >= 101)
        draft_call_adapter(0x80065588u, object + 68u, 100u);
    x = (sint16)r_u16(object + 68u) >> 2;
    z = (sint16)r_u16(object + 72u) >> 2;
    w_u16(object + 68u, (uint32)x);
    w_u16(object + 72u, (uint32)z);
    amount = game_random() & 15u;
    w_u16(object + 68u, (uint32)(x + (x <= 0 ? -amount : amount)));
    amount = game_random() & 15u;
    w_u16(object + 72u, (uint32)(z + (z <= 0 ? -amount : amount)));
    amount = speed >> 1;
    if (amount < 5)
        amount = 5;
    if (amount > 30)
        amount = 30;
    w_u32(object, 0x80066D7Cu);
    w_u8(object + 34u, 8);
    w_u16(object + 70u, r_u16(object + 70u) - (uint32)amount - (game_random() & 7u));
    w_u16(object + 66u, (game_random() & 127u) - 63u);
    w_u16(object + 74u, (game_random() & 127u) - 63u);
    kind = r_u8(object + 13u);
    sub_8006706C(object + 20u, kind, 0);
    disable_map_effect(r_u32(object + 8u));
    // TODO Bind original subtype initialization targets
    if (kind == 2)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80068C74u, object)));
    if (kind == 3)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80068BF0u, object)));
    if (kind == 1)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)sprite_start_fountain(object)));
    return draft_scratch_result(native_stack_mark, (uint64)(kind >= 3 ? 3u : 1u));
render:
    return draft_scratch_result(native_stack_mark, (uint64)(queue_actor_contact(object, 0, map_objects.number == 4u || r_u8(object + 13u) == 4u ? 10u : 7u, 0, object->draw.position)));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800725D0
uint32 sub_800725D0(uint32 row)
{
    uint32 native_stack_mark = draft_scratch_mark();
    uint32 scratch = draft_scratch_adapter(16), selection = scratch + 8;
    uint32 x, y, kind, keys, result, first, second;
    sint32 index;

    first = r_u32(0x800A64EC);
    second = (uint32)r_s8(0x800A64F0);
    w_u32(scratch, first);
    w_u8(scratch + 4, second);
    first = (uint32)r_s8(0x800A64F4);
    second = (uint32)r_s8(0x800A64F5);
    w_u8(selection, first);
    w_u8(selection + 1, second);
    y = 12 * (sub_8006F818(row) + 1);
    x = r_u32(0x800A75C8) + 46;
    sub_80070D6C(x - 7, y + 28, 60, 15, 101);
    y += 30;
    sub_80043820(scratch, 0x4F4F4F, x, y, 98, 1);
    kind = (sint16)controller_kind() == 2;
    keys = (uint32)(sint32)(sint16)controller_pressed(0xFFFF8000);
    keys |= (uint32)(sint32)(sint16)controller_pressed(8192);
    index = controller_state.layout[kind];
    w_u8(selection, r_u8(scratch + (uint32)index));
    sub_80043820(selection, 0x7F7F7F, x + 15 * (uint32)index, y, 98, 1);
    result = keys & 0x8000;
    if (r_u32(0x800A6460) == row)
    {
        if (result)
            --index;
        if (keys & 8192)
            ++index;
        result = sub_80071960((uint32)index, 3);
        index = (sint32)result;
        if (index != controller_state.layout[kind])
            result = (uint32)sound_play(29, 2048, 255, NULL);
        controller_state.layout[kind] = (uint8)index;
    }
    return draft_scratch_result(native_stack_mark, result);
}

// FUNCTION_MARKER sub_8002B224
uint32 sub_8002B224(uint32 object, uint32 ignored, uint32 flags, uint32 motion, uint32 parameter, uint32 callback)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 kind = r_u16(object + 56u), state, angles = draft_scratch_adapter(20u), i, result;
    sint32 tilt, sign = 0, speed = 40;
    if (kind == 13)
    {
        for (i = 0; i < 12; i += 4)
            w_u32(angles + 8u + i, r_u32(motion + i));
        // TODO Bind original indirect object motion callback
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(r_u32(r_u32(object + 16u) + 24u), object, angles + 8u)));
    }
    if (kind == 11)
    {
        tilt = (sint16)r_u16(object + 44u);
        sign = tilt >= 3969 ? 1 : (tilt < -3968 ? -1 : 0);
        if (!sign)
        {
            if (flags & 0x410u)
            {
                // TODO Bind original distance target
                speed = (sint32)vector_length((uint32)((sint32)r_u32(motion) >> 15), (uint32)((sint32)r_u32(motion + 8u) >> 15));
                if (flags & 16u)
                    speed = -speed;
            }
            // TODO Bind original motion and response targets
            draft_call_adapter(0x80052B28u, object, 0u, (uint32)(sint32)(sint16)speed, (uint32)(sint32)(sint16)r_u16(motion + 2u), (uint32)(sint32)(sint16)r_u16(motion + 10u));
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80052C58u, object)));
        }
    }
    else if (kind != 12)
    {
        speed = (sint32)vector_length((uint32)((sint32)r_u32(motion) >> 15), (uint32)((sint32)r_u32(motion + 8u) >> 15));
        if (flags & 0x410u)
        {
            if (flags & 16u)
                speed = -speed;
            draft_call_adapter(0x80052B28u, object, 0u, (uint32)(sint32)(sint16)speed, (uint32)(sint32)(sint16)r_u16(motion + 2u), (uint32)(sint32)(sint16)r_u16(motion + 10u));
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80052C78u, object)));
        }
        if (kind == 14)
            goto existing;
    }
    if (kind != 12 && kind != 14)
    {
        state = r_u32(object + 60u);
        if (state)
            defer_object_free(state);
        // TODO Bind original allocation target
        state = allocate_object_memory(92u);
        w_u32(object + 60u, state);
        sub_800540E0(object, kind == 11 ? 12u : 14u);
        for (i = 0; i < 4; ++i)
        {
            uint32 s = state + i * 16u;
            w_u16(s + 8u, 8191);
            w_u16(s + 6u, 0);
            w_u16(s, r_u16(object + 24u));
            w_u16(s + 2u, r_u16(object + 24u));
            w_u16(s + 4u, r_u16(object + 24u));
            w_u32(s + 12u, r_u32(s + 12u) & 0xf0000000u);
            w_u32(s + 8u, r_u32(s + 8u) & 0xfff0ffffu);
        }
        w_u8(state + 67u, 1);
        w_u8(state + 66u, 0);
        w_u16(state + 64u, r_u16(object + 24u));
        w_u32(state + 68u, r_u32(object + 24u));
        sub_8005536C(object + 36u, kind == 11 && sign != 1 ? 17u : 12u, angles);
        w_u16(state + 84u, r_u16(angles));
        w_u16(state + 82u, (r_u16(angles + 2u) & 4095u) - 1025u < 2047u ? 2048u : 0u);
        w_u16(state + 86u, (r_u16(angles + 4u) & 4095u) - 1025u < 2047u ? 2048u : 0u);
        goto apply;
    }
existing:
    state = r_u32(object + 60u);
apply:
    w_u32(state + 72u, r_u32(motion));
    w_u32(state + 76u, r_u32(motion + 8u));
    w_u16(state + 80u, 0);
    // TODO Bind original indirect response callback
    result = (uint32)draft_call_adapter(callback, state, (uint32)(sint32)(sint16)flags, parameter);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8006FCB4
uint32 sub_8006FCB4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 menu = r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu)), entry = menu + 16u * r_u32(0x800A6460u), value = entry + 14u, type = r_u16(entry + 12u), toggle = 0, address = 0, result, old;
    sint32 setting = (sint16)r_u16(value);
    switch (type)
    {
        case 33:
        case 40:
            result = (uint32)ad_load_game();
            if ((sint32)result == 1)
            {
                w_u32(0x800A7F0Cu, 6u);
                sub_8007040C();
            }
            return draft_scratch_result(native_stack_mark, result);
        case 41:
            result = (uint32)ad_save_game();
            return draft_scratch_result(native_stack_mark, result);
        case 1:
            return draft_scratch_result(native_stack_mark, (uint64)(sub_800702D4()));
        case 2:
            return draft_scratch_result(native_stack_mark, (uint64)(sub_800703B4()));
        case 3:
            sub_8007040C();
            break;
        case 4:
            sub_8007040C();
            w_u16(0x800A967Cu, 1);
            break;
        case 5:
            sub_8007040C();
            w_u32(0x800A9D74u, 1);
            break;
        case 6:
            sub_8007040C();
            w_u32(0x800A84DCu, 1);
            break;
        case 7:
            address = 0x800A5628u;
            toggle = 1;
            break;
        case 8:
            address = 0x800A8540u;
            toggle = 1;
            break;
        case 9:
            address = 0x800A6450u;
            toggle = 1;
            break;
        // TODO Bind original menu action boundaries
        case 10:
            grant_all_weapons();
            break;
        case 11:
            set_nitro(5);
            break;
        case 12:
            player_credits = 99999;
            break;
        case 13:
            w_u8(0x800A9872u, 1);
            w_u8(0x800A9878u, 1);
            w_u16(0x800A906Au, 1);
            w_u16(0x800A906Cu, 1);
            break;
        case 14:
            if (mission_seconds)
                mission_time_override = 60;
            if (pickups.seconds)
                pickups.extra = 60;
            break;
        case 15:
            w_u32(0x800A644Cu, 1u - (uint32)setting);
            w_u16(value, r_u16(value) ^ 1u);
            w_u8(0x800A7E84u, 0);
            w_u16(0x800A8530u, 0);
            break;
        case 16:
            address = 0x800A5694u;
            toggle = 1;
            break;
        case 17:
            pedestrian_effects = 1u - (uint32)setting;
            w_u16(value, r_u16(value) ^ 1u);
            break;
        case 18:
            w_u32(0x800A9680u, 1);
            sound_play(50u, 2048u, 192u, NULL);
            menu = r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu));
            w_u32(0x800A854Cu, (uint32)(sint32)(sint16)r_u16(menu + 16u * r_u32(0x800A6460u) + 14u));
            result = r_u32(0x800A854Cu);
            sub_8007040C();
            return draft_scratch_result(native_stack_mark, (uint64)result);
        case 19:
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(2u, 2048u, 255u, NULL)));
        case 20:
            w_u32(0x800A5C50u, 1);
            if (r_u32(0x800A6464u) == 1u || r_u32(0x800A6464u) == 5u)
            {
                old = (uint16)sound_mix.effects;
                sound_mix.effects = (sint16)((uint32)((sint32)sound_mix.speech >> 2));
                sound_play((uint32)(sint32)(sint16)(r_u16(0x800A6470u) + 64u), 2048u, 255u, NULL);
                sound_mix.effects = (sint16)(old);
                result = 1u - r_u16(0x800A6470u);
                w_u16(0x800A6470u, result);
                return draft_scratch_result(native_stack_mark, (uint64)(result));
            }
            sub_80036FE4();
            draft_call_adapter(0x800371C4u, 496u);
            break;
        case 21:
            w_u32(0x800A5C50u, 1);
            if (r_u32(0x800A6464u) == 1u || r_u32(0x800A6464u) == 5u)
                draft_call_adapter(0x80037B3Cu);
            break;
        case 22:
            sound_mix.music = 16384;
            w_u16(menu + 14u, 32);
            menu = r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu));
            w_u16(menu + 30u, 16);
            menu = r_u32(0x80091EE0u + 12u * r_u32(0x800A645Cu));
            w_u16(menu + 46u, 48);
            sound_set_cd_volume(16384);
            sound_mix.effects = 4096;
            sound_set_effects_volume(4096u);
            sound_mix.speech = 24576;
            break;
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        {
            uint32 modes[5] = {5, 3, 2, 1, 4};
            sub_8007040C();
            w_u32(0x800A7F0Cu, type == 33 ? 7u : modes[type - 23u]);
            break;
        }
        case 28:
            draft_call_adapter(0x80029538u, (uint32)(sint32)(sint16)r_u16(0x80091778u + (uint32)setting * 2u));
            return draft_scratch_result(native_stack_mark, (uint64)(sub_800703B4()));
        case 29:
            w_u32(0x800A7BF8u, 1);
            sub_8007040C();
            return draft_scratch_result(native_stack_mark, (uint64)1);
        case 30:
            draft_call_adapter(0x80076FF4u, (uint32)setting);
            return draft_scratch_result(native_stack_mark, (uint64)(sub_800703B4()));
        case 31:
            draft_call_adapter(0x80076FE8u, (uint32)setting);
            return draft_scratch_result(native_stack_mark, (uint64)(sub_800703B4()));
        case 32:
            draft_call_adapter(0x80077000u, (uint32)setting);
            return draft_scratch_result(native_stack_mark, (uint64)(sub_800703B4()));
        case 34:
            address = 0x800A8660u;
            toggle = 1;
            break;
        case 35:
            sub_8007040C();
            w_u32(0x800A9344u, 1);
            break;
        case 37:
            address = 0x800A7FB0u;
            toggle = 1;
            break;
        case 38:
            controller_state.layout[0] = 0;
            controller_state.layout[1] = 0;
            break;
        case 39:
            result = controller_buttons();
            menu = r_u32(0x80091F64u);
            w_u16(menu + 14u, (sint16)result == 2 ? 18u : 20u);
            draft_call_adapter((sint16)result == 2 ? 0x8006F690u : 0x8006F6BCu);
            break;
        default:
            // The unused table slot returns directly through the original epilogue
            return draft_scratch_result(native_stack_mark, (uint64)(type == 36 ? 0x800702C0 : 0));
    }
    if (toggle)
    {
        w_u32(address, 1u - (uint32)setting);
        w_u16(value, r_u16(value) ^ 1u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(39u, 2048u, 255u, NULL)));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800538EC
uint32 sub_800538EC(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(236u), previous = scratch, original = scratch + 12u, heights = scratch + 24u, offsets = scratch + 32u, tags = scratch + 96u, intersections = scratch + 112u, matrix = scratch + 208u, state, model, i, count, stable = 0, result;
    sint32 speed, pitch, roll, yaw, coefficient;
    if (r_u8(object + 12u) < 2u || (r_u16(object + 56u) == 11u && (sint32)r_u32(object + 80u) <= 0 && r_u8(object + 90u) != 7u))
    {
        defer_object_free(r_u32(object + 60u));
        w_u32(object + 60u, 0);
        return draft_scratch_result(native_stack_mark, (uint64)(sub_80056364(object)));
    }
    model = collision_shape_id(r_u16(object + 32u));
    const COLLISION_SHAPE *shape = collision_shape(model);
    if (r_u16(object + 56u) == 11u)
    {
        queue_actor_contact(object, (uint16)shape->height, 1, 1, object->draw.position);
        result = r_u32(object + 80u) - frame_ticks;
        w_u32(object + 80u, result);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    for (i = 0; i < 12; i += 4)
    {
        w_u32(original + i, r_u32(object + 20u + i));
        w_u32(previous + i, r_u32(object + 20u + i));
    }
    state = r_u32(object + 60u);
    coefficient = (sint32)(frame_ticks << 8);
    w_u32(object + 20u, r_u32(object + 20u) + (uint32)((((sint16)r_u16(state + 74u) << 8) * coefficient) >> 16));
    w_u32(object + 28u, r_u32(object + 28u) + (uint32)((((sint16)r_u16(state + 78u) << 8) * coefficient) >> 16));
    // TODO Bind original speed target
    speed = (sint32)(vector_length((uint32)((sint32)r_u32(state + 72u) >> 8), (uint32)((sint32)r_u32(state + 76u) >> 8)) << 8);
    build_collision_outline(object, offsets, model);
    count = (uint32)(sint32)(sint16)sub_80030040(intersections, previous, object + 20u, offsets);
    if (count)
    {
        if (speed > 655360)
        {
            // TODO Bind original collision correction target
            draft_call_adapter(0x80023228u, object + 20u, intersections, offsets, 1u, (uint32)speed);
        }
        state = r_u32(object + 60u);
        reflect_motion(r_u32(intersections + 12u * count - 12u), r_u32(intersections + 12u * count - 4u), state + 72u, state + 76u);
    }
    state = r_u32(object + 60u);
    w_u16(state + 80u, (uint32)(3625 * (sint16)r_u16(state + 80u)) >> 12);
    sub_8002FC90(object, tags, offsets, 0);
    sub_800283D4(object, r_u32(object + 60u), tags);
    sub_800287B4(object, r_u32(object + 60u), (uint32)speed, heights);
    if (sub_80025874(6, tags, 0) << 16)
    {
        // TODO Bind original suspension correction target
        draft_call_adapter(0x80053890u, object, r_u32(object + 60u));
    }
    pitch = (sint16)vector_bearing(0, (uint32)(sint32)(sint16)shape->length);
    roll = (sint16)vector_bearing(0, (uint32)(sint32)(sint16)shape->width);
    state = r_u32(object + 60u);
    if ((sint16)r_u16(object + 44u) >= 0)
    {
        w_u32(state + 72u, (uint32)(226 * ((sint32)r_u32(state + 72u) >> 8)));
        w_u32(state + 76u, (uint32)(226 * ((sint32)r_u32(state + 76u) >> 8)));
        w_u16(state + 80u, (uint32)(3625 * (sint16)r_u16(state + 80u)) >> 12);
        w_u16(state + 84u, r_u16(state + 84u) + r_u16(state + 80u));
    }
    else
    {
        w_u32(state + 72u, (uint32)(242 * ((sint32)r_u32(state + 72u) >> 8)));
        w_u32(state + 76u, (uint32)(242 * ((sint32)r_u32(state + 76u) >> 8)));
        w_u16(state + 80u, (uint32)(125 * (sint16)r_u16(state + 80u)) >> 7);
        w_u16(state + 84u, r_u16(state + 84u) - r_u16(state + 80u));
        pitch = (sint16)-pitch;
    }
    // TODO Bind original angle matrix target
    make_scene_rotation((uint32)pitch, 0u, (uint32)roll, object + 36u);
    state = r_u32(object + 60u);
    pitch = (sint16)r_u16(state + 82u);
    roll = (sint16)r_u16(state + 86u);
    yaw = (sint16)r_u16(state + 84u);
    make_scene_rotation((uint32)pitch, (uint32)yaw, (uint32)roll, matrix);
    compose_rotation(matrix, object + 36u, object + 36u);
    if (speed < 16384)
    {
        state = r_u32(object + 60u);
        w_u32(state + 72u, 0);
        w_u32(state + 76u, 0);
        w_u16(state + 80u, 0);
    }
    queue_actor_contact(object, (uint16)shape->height, 1, 1, original);
    for (i = 0; i < 4; ++i)
    {
        state = r_u32(object + 60u) + 16u * i;
        if (r_u16(state) == r_u16(state + 2u) && (r_u16(state + 10u) & 15u) == 0)
            ++stable;
    }
    result = stable << 16;
    if (speed < 16384)
    {
        result = (uint32)(sint32)(sint16)stable;
        if (stable == 4)
        {
            state = r_u32(object + 60u);
            count = r_u32(state + 88u);
            result = count - 1u;
            if (count)
                w_u32(state + 88u, result);
            else if (r_u16(object + 56u) == 12u)
            {
                result = (game_random() % 30u + 30u) * r_u32(0x800A56C0u);
                w_u16(object + 56u, 11);
                w_u32(object + 16u, 0x80090B38u);
                w_u32(object + 80u, result);
            }
            else
            {
                defer_object_free(state);
                w_u32(object + 60u, 0);
                return draft_scratch_result(native_stack_mark, (uint64)(sub_8005780C(object, 0, (uint32)(sint32)(sint16)(yaw - 2048))));
            }
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}
