#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "map_window.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

static uint32 draft_round3_roll_scale(uint32 object)
{
    int32 scale = (int32)r_u32(object + 472u) >> 2;
    if (scale > 65536)
        scale = 65536;
    if (scale < 2048)
        scale = 2048;
    impact_scale = 0x8000u;
    return (uint32)(scale >> 8);
}

/* FUNCTION_MARKER: sub_800245AC */
uint32 sub_800245AC(uint32 a1, uint32 a2, uint32 unused0, uint32 unused1, uint32 force_x, uint32 force_z)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 contact = r_u16(a2 + 96u), flags, scale, result = 12u;
    if (contact & 64u)
    {
        if ((contact & 12u) == 12u)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    else
    {
        if (contact & 16u)
        {
            result = 3u;
            if ((contact & 3u) == 3u)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
        }
        else
        {
            if ((contact & 12u) == 12u)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
            result = 3u;
            if ((contact & 3u) == 3u)
                return draft_scratch_result(native_stack_mark, (uint64)(result));
        }
        scale = draft_round3_roll_scale(a1);
        flags = r_u16(0x800A8704u);
        if (flags & 1u)
            w_u32(a1 + 516u, r_u32(a1 + 516u) + (uint32)((int32)force_z >> 9) * scale);
        scale = draft_round3_roll_scale(a1);
        flags = r_u16(0x800A8704u);
        result = flags & 2u;
        if (result)
        {
            result = r_u32(a1 + 516u) + (uint32)((int32)(0u - force_z) >> 9) * scale;
            w_u32(a1 + 516u, result);
        }
        if (contact & 16u)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    scale = draft_round3_roll_scale(a1);
    flags = r_u16(0x800A8704u);
    if (flags & 4u)
        w_u32(a1 + 516u, r_u32(a1 + 516u) + (uint32)((int32)force_x >> 9) * scale);
    scale = draft_round3_roll_scale(a1);
    result = r_u16(0x800A8704u) & 8u;
    if (result)
    {
        result = r_u32(a1 + 516u) + (uint32)((int32)(0u - force_x) >> 9) * scale;
        w_u32(a1 + 516u, result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static void draft_round3_approach(uint32 field, uint32 target)
{
    uint32 current = r_u32(field), distance = current - target;
    if ((int32)distance < 0)
        distance = target - current;
    if ((int32)distance <= 32768)
        w_u32(field, target);
    else
        w_u32(field, (int32)target >= (int32)current ? current + 32768u : current - 32768u);
}

/* FUNCTION_MARKER: sub_80024820 */
uint32 sub_80024820(uint32 a1, uint32 a2)
{
    const COLLISION_SHAPE *row;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 product, common, x, oppositeX, z, oppositeZ, sums[4], i, result = 0u;
    draft_round3_approach(a1 + 540u, 0u - r_u32(a1 + 536u));
    row = scaled_collision_shape(collision_shape_id(r_u16(a1 + 32u)));
    product = r_u32(a1 + 540u) * (uint32)((int16)row->height >> 1);
    common = r_u32(a1 + 500u);
    x = ((uint32)((int32)common >> 8) << 7) + (uint32)((int64)(int32)product / (int16)row->length);
    oppositeX = common - x;
    draft_round3_approach(a1 + 544u, r_u32(a1 + 532u));
    row = scaled_collision_shape(collision_shape_id(r_u16(a1 + 32u)));
    product = r_u32(a1 + 544u) * (uint32)((int16)row->height >> 1);
    common = r_u32(a1 + 500u);
    z = ((uint32)((int32)common >> 8) << 7) + (uint32)((int64)(int32)product / (int16)row->width);
    oppositeZ = common - z;
    sums[0] = oppositeX + oppositeZ;
    sums[1] = oppositeX + z;
    sums[2] = x + z;
    sums[3] = x + oppositeZ;
    for (i = 0; i < 4u; ++i)
    {
        uint32 index = (uint32)((int32)(sums[i] - 65536u) >> 5) & 0x1FFEu;
        result = (uint32)((game_sine[index >> 1] + 4096) * 5 >> 10);
        w_u16(a2 + i * 2u, (uint16)result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80044C78 */
uint32 sub_80044C78(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 value = (int32)a2, digits[5];
    uint32 index = a1, result;
    digits[0] = value / 10000;
    value %= 10000;
    digits[1] = value / 1000;
    value %= 1000;
    digits[2] = value / 100;
    value %= 100;
    digits[3] = value / 10;
    digits[4] = value % 10;
    if (!index)
        while (index < 4u && !digits[index])
            ++index;
    result = (int32)index < 5;
    while ((int32)index < 5)
    {
        uint32 digit = (uint8)digits[index++];
        draft_call_adapter(0x8004328Cu, 0x800908E8u, 0x54000040u, digit, 8421504u, a3, a4, 0u);
        a3 += 1u + r_u8(0x800908EAu + digit * 5u);
        result = (int32)index < 5;
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80043DF4 */
uint32 sub_80043DF4(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = r_u32(0x800A7FB8u), code = 32u, offset = 0u, iteration;
    int32 x = -160;
    if (!result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    sint32 limit = r_s32(0x800A902C);
    for (iteration = 0; (int32)iteration < limit; ++iteration)
    {
        uint32 control = 0u, font;
        if (!code)
            break;
        code = r_u8(0x800BC4FCu + offset);
        if (!code)
        {
            w_u16(0x800A9744u, 1u);
            control = 1u;
        }
        if (code == 1u)
        {
            x = (int32)r_u8(0x800BC4FCu + offset + 1u) - 160;
            offset += 2u;
            control = 1u;
        }
        if (code == 2u)
        {
            ++offset;
            x = -144;
            control = 1u;
        }
        if (code == 3u)
        {
            x = 144 - (int32)r_u8(0x800BC4FCu + offset + 1u);
            offset += 2u;
            control = 1u;
        }
        if (code == 32u)
        {
            ++offset;
            control = 1u;
        }
        if (code == 10u)
        {
            x = -160;
            a1 += 13u;
            ++offset;
            control = 1u;
        }
        if (!control)
        {
            uint32 depth = offset + 100u, type;
            font = r_u32(0x800A5F68u);
            draft_call_adapter(0x8004328Cu, font, 0x54000040u, code, 8421504u, (uint32)x, a1, depth);
            font = r_u32(0x800A5F68u);
            type = r_u8(font + code * 5u + 4u);
            ++offset;
            if (type != 1u && type != 6u)
                draft_call_adapter(0x8004328Cu, font, 0x64000040u, code, 8421504u, (uint32)x + 1u, a1 + 1u, depth);
        }
        font = r_u32(0x800A5F68u);
        uint32 advance = r_u8(font + code * 5u + 2u);
        limit = r_s32(0x800A902C);
        x = (int32)((uint32)x + advance);
    }
    result = (uint32)r_s16(0x800A9744u);
    if (!result)
    {
        result = (uint32)((int32)frame_ticks / 2) + r_u32(0x800A902Cu);
        w_u32(0x800A902Cu, result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80033200 */
uint32 sub_80033200(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result;
    int32 y = -104;
    sint32 stage = r_s16(0x800A6CEC);
    w_u32(0x800A7BE0u, 0);
    if (stage < 16)
    {
        w_u32(0x800A902Cu, 1);
        w_u32(0x800A7FB8u, 1);
        w_u16(0x800A9744u, 0);
        w_u32(0x800A6C90u, sub_80077AC0(r_u32(0x800A8568u), 1, 1, 287));
        if (!r_u16(0x800A6CECu))
            w_u16(0x800A6CECu, 1);
        if ((int32)r_u32(0x800A9A68u) > 0 && sound_mix.speech && r_u16(0x800A6CECu) == 1)
            w_u32(0x800A7BE0u, sub_80033120());
        if (!r_u32(0x800A7BE0u))
            w_u16(0x800A6CECu, r_u16(0x800A6CECu) + 1u);
    }
    else
        w_u32(0x800A6C90u, sub_80077AC0(r_u32(0x800A8568u), 1, 1, 287));
    if (r_u32(0x800A8E70u) != 1)
        y = (int32)(13u * r_u32(0x800A6C90u)) / -2 - 7;
    sub_80043DF4((uint32)y);
    if ((int16)r_u16(0x800A6CF0u) >= 30)
    {
        sub_80033400();
        w_u32(0x800A973Cu, 2);
        w_u16(0x800A6CECu, 0);
        w_u16(0x800A6CF0u, 0);
        return draft_scratch_result(native_stack_mark, (uint64)(2));
    }
    if ((int32)r_u32(0x800A9A68u) > 0 && sound_mix.speech)
        w_u32(0x800A7BE0u, sub_8003315C(r_u32(0x800A9A68u)));
    result = 1;
    if (r_u16(0x800A9744u) == 1)
    {
        result = r_u32(0x800A7BE0u);
        if (!result)
        {
            result = r_u16(0x800A6CF0u) + 1u;
            w_u16(0x800A6CF0u, result);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8003B3B0 */
uint32 sub_8003B3B0(void)
{
    uint32 native_stack_mark = draft_scratch_mark();
    MESSAGE_ENTRY *entry;
    uint32 message, cooldown;
    MISSION_MESSAGE *object;
    sint32 index, sound;

    if (!r_s16(0x800A8B34) && sound_mix.music_active == 1)
    {
        cooldown = r_u32(0x800A9A48);
        if ((sint32)cooldown > 0)
            w_u32(0x800A9A48, cooldown - 1);
        else
        {
            if (messages.changed)
            {
                messages.changed = 0;
                return draft_scratch_result(native_stack_mark, 0);
            }
            entry = take_message(0);
            if (!entry)
                return draft_scratch_result(native_stack_mark, 0);
            index = entry->id;
            object = mission_message(index);
            messages.playing = entry;
            if (!object->priority)
            {
                sub_800331D8();
                if (r_u32(0x800A7FB0) == 1)
                {
                    index = entry->id;
                    object = mission_message(index);
                    message = object->text;
                }
                else
                    message = 0x8008FD9C;
                w_u32(0x800A8568, message);
                index = entry->id;
                object = mission_message(index);
                sound = messages.discard;
                w_u32(0x800A9A68, (uint32)object->speech);
                if (sound)
                    remove_message(entry);
                w_u16(0x800A8B34, 2);
                w_u32(0x800A9A48, 10);
                w_u32(0x800A973C, 1);
            }
            else
            {
                w_u16(0x800A8B34, 1);
                w_u32(0x800A9A48, 10);
            }
        }
    }
    if (r_s16(0x800A8B34) == 2 && r_u32(0x800A973C) == 2)
    {
        w_u32(0x800A973C, 0);
        w_u16(0x800A8B34, 0);
    }
    return draft_scratch_result(native_stack_mark, r_s16(0x800A8B34) == 1 ? (uint32) - (screen_fade.complete != 0) : 0);
}

/* FUNCTION_MARKER: sub_80066D7C */
uint32 sub_80066D7C(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temp = draft_scratch_adapter(104), old = temp + 8u, mesh = temp + 24u, vx = temp + 88u, vz = temp + 92u, hit = temp + 96u;
    int32 dt = (int32)frame_ticks;
    uint32 result;
    w_u32(old, r_u32(object + 20u));
    w_u32(old + 4u, r_u32(object + 24u));
    w_u32(old + 8u, r_u32(object + 28u));
    w_u16(object + 76u, r_u16(object + 76u) + r_u16(object + 66u) * (uint32)dt);
    w_u16(object + 78u, r_u16(object + 78u) + r_u16(object + 74u) * (uint32)dt);
    MODEL_ANGLES angles = {0, (uint16)(r_u16(object + 62u) + r_u16(object + 78u)), (uint16)(r_u16(object + 60u) + r_u16(object + 76u))};
    rotate_model(angles, object + 36u);
    w_u32(object + 20u, r_u32(object + 20u) + (uint32)(int16)r_u16(object + 68u) * (uint32)dt);
    w_u32(object + 24u, r_u32(object + 24u) + (uint32)(int16)r_u16(object + 70u) * (uint32)dt);
    w_u32(object + 28u, r_u32(object + 28u) + (uint32)(int16)r_u16(object + 72u) * (uint32)dt);
    w_u16(object + 70u, r_u16(object + 70u) + (uint32)dt);
    if (clip_segment_to_map(old, object + 20u) << 16)
    {
        w_u32(vx, (uint32)(int32)(int16)r_u16(object + 68u) << 16);
        w_u32(vz, (uint32)(int32)(int16)r_u16(object + 72u) << 16);
        reflect_motion(r_u32(old), r_u32(old + 8u), vx, vz);
        w_u16(object + 68u, r_u32(vx) >> 16);
        w_u16(object + 72u, r_u32(vz) >> 16);
        w_u32(old, r_u32(object + 20u));
        w_u32(old + 4u, r_u32(object + 24u));
        w_u32(old + 8u, r_u32(object + 28u));
    }
    result = (uint32)(int32)(int16)r_u16(object + 70u);
    if ((int32)result >= 0)
    {
        build_collision_outline(object, mesh, collision_shape_id(r_u16(object + 32u)));
        sub_8002A300(mesh);
        result = 6;
        if (sub_80051328(object, mesh, hit) << 16)
        {
            if (r_u16(hit) == 6)
            { /* TODO: Bridge the object impact routine */
                start_sinking(object, 3u);
                return draft_scratch_result(native_stack_mark, (uint64)(deactivate_actor(object)));
            }
            sub_8006706C(object + 20u, r_u8(object + 13u), 1);
            {
                static const uint32 fields[] = {66, 74, 68, 72};
                uint32 i;
                for (i = 0; i < 4; ++i)
                {
                    int32 speed = (int16)r_u16(object + fields[i]);
                    w_u16(object + fields[i], speed == -1 ? 0 : (uint32)(speed >> 1));
                }
            }
            {
                int32 speed = -((int16)r_u16(object + 70u) >> 1);
                result = -((5 * dt) >> 1) < speed;
                w_u16(object + 70u, (uint32)speed);
                if (result)
                    return draft_scratch_result(native_stack_mark, (uint64)(deactivate_actor(object)));
            }
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80038CDC */
uint32 sub_80038CDC(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 mode, bits, result = 0, masks;
    w_u32(0x800A7C74u, 0);
    w_u32(0x800A7E4Cu, 0);
    mode = controller_kind();
    masks = controller_state.action_masks[2] | controller_state.action_masks[3] | controller_state.action_masks[1] | 0x900u;
    if ((int16)mode != 2)
        masks |= controller_state.action_masks[6];
    bits = (uint16)(a1 & ~masks) | (uint32)(int32)(int16)controller_pressed(256);
    bits |= (uint32)(int32)(int16)controller_pressed(2048);
    bits |= (uint32)(int32)(int16)controller_pressed(controller_state.action_masks[1]);
    bits |= (uint32)(int32)(int16)controller_pressed(controller_state.action_masks[3]);
    if ((int16)controller_kind() != 2)
        bits |= (uint32)(int32)(int16)controller_pressed(controller_state.action_masks[6]);
    bits = (uint16)(bits | controller_pressed(controller_state.action_masks[2]));
    if (bits & 256u)
    {
        if (!r_u32(0x800A9760u) && (!r_u32(0x800A625Cu) || r_u32(0x800A625Cu) == 3))
            w_u16(0x800A967Cu, 1);
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    if (bits & 2048u)
    {
        if (!r_u16(0x800A901Cu))
            w_u32(0x800A8B30u, 1);
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    if (!r_u16(0x800A901Cu))
    {
        if ((int16)controller_kind() != 2 || (int16)controller_kind() != 3)
        {
            if (bits & 32768u)
                result = 8;
            else if (bits & 8192u)
                result = 16;
        }
        if (bits & 16384u)
            result |= 2;
        if (bits & controller_state.action_masks[3])
            w_u32(0x800A7C74u, 4);
        if (((controller_kind() << 16) == 0 || (int16)controller_kind() == 3) && (bits & controller_state.action_masks[6]))
            w_u32(0x800A7C74u, 1);
        w_u16(0x800A974Cu, (int16)controller_kind() == 2 ? (bits & 4096u) != 0 : (bits & 2u) != 0);
        if (bits & controller_state.action_masks[2])
            use_nitro();
        if (bits & controller_state.action_masks[0])
        {
            if (!controller_state.suppress_first_action)
                result |= 64;
        }
        else
            controller_state.suppress_first_action = 0;
        if (bits & controller_state.action_masks[4])
            result |= 1;
        if (((int16)controller_kind() != 2 || (int16)controller_kind() != 3) && (bits & 4096u))
            result |= 1;
        if (bits & controller_state.action_masks[5])
            result |= 4;
        if (bits & controller_state.action_masks[1])
        {
            w_u32(0x800A7E4Cu, 2); /* TODO: Bridge the audio routine */
            sound_play(7u, 2048u, 255u, NULL);
        }
        /* TODO: Bridge the movement mode routine */
        draft_call_adapter(0x800596DCu, r_u32(0x800A7E4Cu));
    }
    if ((uint32)(uint16)mission_result - 1u < 3u)
        result |= 4;
    if (r_u16(0x800A901Cu) == 1)
        result |= 4;
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int32)(int16)result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_80042598 */
uint32 sub_80042598(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = 0, i, paused;
    sound_clear_loops();
    sub_80037490();
    sound_set_cd_volume(0);
    sub_800379BC();
    sound_mix.music_active = 1;
    w_u32(0x800A8398u, 0);
    controller_set_previous(2112);
    if (r_u32(0x800A9760u))
    { /* TODO: Bridge the alternate audio resume routine */
        draft_call_adapter(0x80070484u);
    }
    else
        sub_8007044C();
    do
    {
        update_frame_ticks();
        w_u32(0x800A98F4, controller_buttons() & 0xF6FF);
        uint32 pressed = (uint32)(sint32)(sint16)controller_pressed(256);
        w_u32(0x800A98F4, r_u32(0x800A98F4) | pressed);
        pressed = (uint32)(sint32)(sint16)controller_pressed(2048);
        pressed |= r_u32(0x800A98F4);
        w_u32(0x800A98F4, pressed);
        if (pressed & 2048)
            w_u32(0x800A8B30, 0);
        resolve_actor_contacts();
        result = r_u32(0x800A7E04u);
        if (!result)
        {
            update_scene_actors(3);
            result = r_u32(0x800A7E04u);
        }
        if (result == 1)
            update_scene_actors(3);
        update_map_window(camera_view.pos, 0);
        camera_view.override_yaw = 1;
        update_camera_view();
        position_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprites();
        sound_update_loops();
        sub_80070568();
        /* TODO: Bridge the render submission routines */
        present_frame(1);
        advance_model_animation();
        clear_actor_draws();
        paused = r_u32(0x800A8B30);
        w_u32(0x800A7E04u, 0);
    } while (paused);
    sound_start_vehicle();
    uint32 resume = r_u16(0x800A9670);
    sound_mix.music_active = (sint16)(resume);
    if (resume || r_u32(0x800A5C50u) != 1)
    {
        sub_800379FC();
        for (i = 0; i < 10; ++i)
        { /* TODO: Bridge the sound status and frame delay SDK routines */
            result = (uint32)draft_call_adapter(0x8007B368u, 6u, 0u, 0u);
            w_u32(0x800A7BE0u, result);
            if (result == 1)
                break;
            draft_call_adapter(0x8007F8C8u, 3u);
        }
        result = sound_set_cd_volume(resume ? sound_mix.music : sound_mix.speech);
    }
    else
    {
        sub_8003732C(r_u32(0x800A9A68u), 1);
        draft_call_adapter(0x8007F8C8u, 3u);
        sub_8003732C(r_u32(0x800A9A68u), 4);
        draft_call_adapter(0x8007F8C8u, 3u);
        for (i = 0; i < 10; ++i)
        {
            result = (uint32)draft_call_adapter(0x8007B368u, 6u, 0u, 0u);
            w_u32(0x800A7BE0u, result);
            if (result == 1)
                break;
            draft_call_adapter(0x8007F8C8u, 3u);
            result = i + 1u < 10u;
        }
    }
    w_u32(0x800A966Cu, 60);
    w_u32(0x800A5C50u, 0);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static void draft_round3_meter(uint32 packet, int32 value, int32 divisor, uint32 tail)
{
    int32 count = value / divisor;
    if (count >= 20)
        count = 19;
    if (count <= 0)
        count = 1;
    if (value <= 0)
        count = 0;
    w_u8(packet + 5u, (uint32)count);
    w_u8(packet + 15u, 19u - (uint32)count + tail);
    w_u8(packet + 14u, 19u - (uint32)count + 29u);
    sub_80057D14(packet);
}

/* FUNCTION_MARKER: sub_80058600 */
uint32 sub_80058600(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i, code, pointer;
    int32 value;
    sub_80057FFC(0, 1, player_state.health, 512);
    sub_80057FFC(1, 0, player_state.fuel, 15);
    if (pickups.changed == 1)
    {
        pickups.changed = 0;
        w_u32(0x800A71C4u, 90);
    }
    value = (int32)r_u32(0x800A9A34u);
    if (value >= 10 && value < 40 && r_u32(0x800A6258u) && r_s16(0x800A8B34u) != 2 && sound_mix.music_active == 1)
    {
        sub_800331D8();
        w_u32(0x800A8568u, r_u32(0x800A7FB0u) == 1 ? r_u32(value < 20 ? 0x800A8D88u : 0x800A8D8Cu) : 0x80090DF8u);
        w_u32(0x800A9A68u, value < 20 ? 400 : 401);
        w_u16(0x800A8B34u, 2);
        w_u32(0x800A973Cu, 1);
        w_u32(0x800A6258u, 0);
    }
    if (r_s16(0x800A8B34u) == 2 && !r_u32(0x800A625Cu))
    {
        uint64 delay = game_duration(0, 0, 3, 0);
        uint64 clock = game_clocks.elapsed;
        game_clocks.warning_deadline = delay + clock;
        delay = game_duration(0, 0, 0, 20);
        clock = game_clocks.elapsed;
        w_u32(0x800A625Cu, 1);
        game_clocks.flash_deadline = delay + clock;
    }
    uint32 warning_state = r_u32(0x800A625C);
    if (warning_state == 3)
    {
        sub_80044534(32896, r_u32(0x800A8D6Cu), 0, 55);
        if ((sint64)game_clocks.elapsed >= (sint64)game_clocks.warning_deadline)
        {
            w_u32(0x800A625Cu, 2);
            w_u32(0x800A6270u, 0);
        }
        warning_state = r_u32(0x800A625C);
    }
    if (warning_state == 1)
    {
        sub_80044534(32896, r_u32(0x800A8D6Cu), 0, 55);
        if ((sint64)game_clocks.elapsed >= (sint64)game_clocks.flash_deadline)
        {
            uint64 delay = game_duration(0, 0, 0, 20);
            uint64 clock = game_clocks.elapsed;
            sint32 count = r_s32(0x800A6270);
            game_clocks.flash_deadline = delay + clock;
            if (count >= 3)
            {
                w_u32(0x800A625Cu, 3);
                w_u32(0x800A6270u, 0);
            }
            else
            { /* TODO: Bridge the warning sound routine */
                sound_play(0u, 3072u, 255u, NULL);
                w_u32(0x800A6270u, r_u32(0x800A6270u) + 1u);
            }
        }
    }
    if (!r_s16(0x800A8B34u) && r_u32(0x800A625Cu) == 2)
    {
        w_u32(0x800A625Cu, 0);
        w_u32(0x800A6270u, 0);
    }
    {
        static const uint32 timers[] = {0x800A73C8u, 0x800A71C4u, 0x800A9CD8u};
        for (i = 0; i < 3; ++i)
        {
            value = (int32)(r_u32(timers[i]) - 1u);
            w_u32(timers[i], (uint32)value);
            if (value <= 0)
                w_u32(timers[i], 0);
        }
    }
    if (value > 0)
    {
        code = r_u16(0x80090DE8u + r_u32(0x800A84A0u) * 2u);
        sub_80044534(8388736, r_u32(0x800A8B38u + code * 4u), 0, 87);
    }
    if (r_u32(0x800A73C8u))
    { /* TODO: Bridge the current equipment selector */
        code = r_u16(0x80090DA8u + (uint32)(int32)(int16)(uint32)selected_weapon() * 2u);
        sub_80044534(128, r_u32(0x800A8B38u + code * 4u), 0, 71);
    }
    else if (r_u32(0x800A71C4u))
    {
        static const uint32 tables[] = {0x80090D50, 0x80090D68, 0x80090D40, 0x80090D48};
        for (uint32 kind = 0; kind < 4; ++kind)
        {
            code = r_u16(0x80090D24 + 2 * pickups.kind);
            if (code == 65520 + kind)
            {
                code = r_u16(tables[kind] + 2 * pickups.level);
                sub_80044534(32896, r_u32(0x800A8B38 + 4 * code), 0, 71);
            }
        }
        pointer = 0x80090D24 + 2 * pickups.kind;
        code = r_u16(pointer);
        if ((uint16)(code + 16) >= 4)
        {
            code = r_u16(pointer);
            sub_80044534(32896, r_u32(0x800A8B38 + 4 * code), 0, 71);
        }
    }
    sint32 threshold;
    if (r_u32(0x800A6260) == 1)
    {
        sint32 fuel = (sint32)player_state.fuel;
        threshold = r_s32(0x800A9CD4);
        if (fuel < threshold)
        {
            w_u32(0x800A6260, 0);
            threshold = r_s32(0x800A9CD4);
        }
    }
    else
        threshold = r_s32(0x800A9CD4);
    if (threshold == (sint32)player_state.fuel && !r_u32(0x800A6260))
    {
        sound_play(40u, 2048u, 255u, NULL);
        w_u32(0x800A6260, 1);
    }
    if (r_u32(0x800A6264) == 1)
    {
        sint32 health = (sint32)player_state.health;
        threshold = r_s32(0x800A84A4);
        if (health < threshold)
        {
            w_u32(0x800A6264, 0);
            threshold = r_s32(0x800A84A4);
        }
    }
    else
        threshold = r_s32(0x800A84A4);
    if (threshold == (sint32)player_state.health && !r_u32(0x800A6264))
    {
        sound_play(40u, 2048u, 255u, NULL);
        w_u32(0x800A6264, 1);
    }
    for (pointer = 0x80090BA8u; r_u32(pointer) != 0xFFFFFFFFu; pointer += 20u)
        sub_80057D14(pointer);
    if (map_objects.number != 4 && ((int32)player_state.health < 1025 || (int32)player_state.fuel < 26))
    {
        sub_80058508(marker_bearing(17u), 8421504, 0x54000040u, 68, 10, 10, 64, 13, 992, 480, (uint32)-116, 49, 160);
    }
    for (i = 0; i < 2; ++i)
        if (r_u32(0x800A70A8u + i * 24u) == 1)
            sub_80058430(r_u32(0x800A70B0u + i * 24u), 0x54000040u, 19, 19, 11, 159, 44, 848, 481, 97u + 21u * i, 29u + 21u * i, 180);
    value = (sint32)player_state.health;
    if (value >= 121)
    {
        sint32 count = value / 107;
        w_u32(0x800A84A4u, 2048);
        if (count >= 20)
            count = 19;
        if (count <= 0)
            count = 1;
        if (value <= 0)
            count = 0;
        w_u8(0x80090CD9, (uint32)count);
        w_u8(0x80090CE3, 19 - (uint32)count);
        w_u8(0x80090CE2, 19 - (uint32)count + 29);
        sub_80057D14(0x80090CD4);
        w_u32(0x800A84A4u, 255);
        /* TODO: Bridge the packed ammunition getter */
        if ((uint32)equipped_armor() & 0xFF00u)
        {
            value = (uint8)(uint32)equipped_armor() / 13;
            if (value >= 20)
                value = 19;
            if (value <= 0)
                value = 1;
            if (!(uint8)(uint32)equipped_armor())
                value = 0;
            w_u8(0x80090D01u, (uint32)value);
            w_u8(0x80090D0Bu, 19u - (uint32)value + 44u);
            w_u8(0x80090D0Au, 19u - (uint32)value + 29u);
            sub_80057D14(0x80090CFCu);
        }
    }
    sint32 maximum = (sint16)r_u16(0x800A930C);
    if (maximum > 0)
    {
        value = maximum / 19;
        if (value > 0)
            draft_round3_meter(0x80090CE8u, (int16)r_u16(0x800A930Eu), value, 0);
        value = r_s16(0x800A9310);
        w_u32(0x800A84A4u, 255);
        if (value > 0)
            draft_round3_meter(0x80090D10u, (uint8)value, 13, 44);
    }
    for (i = 0; i < 3; ++i)
        if (mission_targets.markers[i].x || mission_targets.markers[i].z)
        {
            uint32 texture = mission_marker_angle(i);
            uint32 width = 10 - r_u8(0x800A6284u + i);
            uint32 v = r_u8(0x800A6280u + i) + 1;
            uint32 depth = r_u8(0x800A627Cu + i);
            sub_80058508(texture, 8421504, 0x54000040u, 68, width, 10, 64, v, 992, 480, (uint32)-116, 49, depth);
        }
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}
