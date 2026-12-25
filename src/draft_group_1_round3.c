#include "player_state.h"
#include "mission.h"
#include "guidance.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "map_window.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"
#include "draft_signatures.h"
#include "draft_adapters.h"
#include <stdlib.h>

static sint32 draft_r3_abs(sint32 x)
{
    return x < 0 ? -x : x;
}

/* FUNCTION_MARKER sub_80057FFC */
uint32 sub_80057FFC(uint32 index, uint32 enabled, uint32 current, uint32 maximum)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 gauge = (uint32)-2146799448 + index * 24, result = 1;
    sint32 tick = (sint32)frame_ticks;
    if (!r_u32(gauge + 12))
        w_u32(gauge + 12, current);
    if (((sint32)current < (sint32)r_u32(gauge + 12) && enabled == 1) || (sint32)maximum >= (sint32)current)
    {
        w_u32(gauge, 1);
        w_u32(gauge + 16, 1);
    }
    if ((sint32)r_u32(gauge + 12) < (sint32)current)
    {
        w_u32(gauge, 1);
        w_u32(gauge + 16, 256);
    }
    if (r_u32(gauge) == 1)
    {
        if (!r_u32(gauge + 4))
        {
            sint32 value = r_u32(gauge + 8) + 10 * r_u32(gauge + 16) * tick;
            w_u32(gauge + 8, value);
            if (value >= (sint32)(r_u32(gauge + 16) << 7))
            {
                w_u32(gauge + 4, 1);
                w_u32(gauge + 8, r_u32(gauge + 16) << 7);
                if ((sint32)maximum < (sint32)current)
                    w_u32(gauge + 20, 0);
                else if ((sint32)r_u32(gauge + 20) < 11)
                {
                    w_u32(gauge + 20, r_u32(gauge + 20) + 1);
                    /* TODO Original sound boundary 80035A08 */
                    sound_play(0, 2048, 255, NULL);
                }
            }
        }
        if (r_u32(gauge + 4) == 1)
        {
            result = r_u32(gauge + 8) - 10 * r_u32(gauge + 16) * tick;
            w_u32(gauge + 8, result);
            if ((sint32)result <= (sint32)r_u32(gauge + 16))
            {
                result = r_u32(gauge + 16);
                w_u32(gauge + 4, 0);
                w_u32(gauge, 0);
                w_u32(gauge + 16, 0);
                w_u32(gauge + 12, current);
                w_u32(gauge + 8, result);
            }
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER sub_8005C31C */
uint32 sub_8005C31C(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 button = r_u32(0x800A7C74), choice = r_u8(object + 47), secondary = r_u8(object + 48);
    if (!(controller_kind() & 65535) || (sint16)controller_kind() == 3)
    {
        if ((button & 4) && ((choice < 3 && !secondary) || (secondary && !choice)))
        {
            w_u8(object + 45, 255);
            ++choice;
            w_u8(object + 47, choice);
            w_u8(object + 44, choice);
            if (secondary)
                w_u8(object + 50, choice);
            return draft_scratch_result(native_stack_mark, (uint64)(1));
        }
        if ((button & 1) && ((choice && !secondary) || (secondary && choice < 2 && choice)))
        {
            w_u8(object + 45, 255);
            --choice;
            w_u8(object + 47, choice);
            if (secondary)
                w_u8(object + 50, choice);
            return draft_scratch_result(native_stack_mark, (uint64)(1));
        }
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    if ((sint16)controller_kind() != 2 || !(button & 4))
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    if (choice >= 4 || secondary)
    {
        if (!secondary || choice >= 2)
            return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    ++choice;
    w_u8(object + 47, choice);
    uint32 update = 1;
    if (choice == 4)
    {
        choice = 0;
        w_u8(object + 47, 0);
        w_u16(object + 38, 10000);
        update = 0;
    }
    if (choice == 2 && secondary)
    {
        choice = 0;
        w_u8(object + 47, 0);
        update = 0;
    }
    if (update)
        w_u8(object + 44, choice);
    if (secondary)
        w_u8(object + 50, choice);
    return draft_scratch_result(native_stack_mark, (uint64)(1));

    draft_scratch_release(native_stack_mark);
}

uint32 align_to_ground(GAME_ROTATION *matrix, uint32 positions, uint32 angle, const COLLISION_SHAPE *shape)
{
    FUNCTION_MARKER(0x80063654u, "1.EXE");
    sint32 y0 = r_u32(positions + 4), y1 = r_u32(positions + 16), y2 = r_u32(positions + 28), extra = r_u32(positions + 40);
    sint32 span = shape->width, center;
    uint32 changed = 0;
    sint16 pitch = -(sint16)vector_bearing(y0 - y1, span), roll;
    if (draft_r3_abs(pitch) < 513)
        center = (y0 + y1) >> 1;
    else
    {
        sint32 delta = y0 - extra;
        if (draft_r3_abs(extra - y1) < draft_r3_abs(extra - y0))
            delta = extra - y1;
        changed = 1;
        pitch = vector_bearing(delta, span);
        center = extra;
    }
    span = shape->length;
    roll = -(sint16)vector_bearing(center - y2, span);
    if (draft_r3_abs(roll) >= 513)
    {
        sint32 delta = extra - y2;
        if (draft_r3_abs(delta) >= draft_r3_abs(extra - center))
            delta = center - extra;
        changed = 1;
        roll = -(sint16)vector_bearing(delta, span);
    }
    make_scene_rotation((sint32)roll, (sint32)(sint16)angle, (sint32)pitch, matrix);
    return changed;
}

/* FUNCTION_MARKER sub_800440E0 */
uint32 sub_800440E0(uint32 first, uint32 second, uint32 yoffset)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 start = 2, end = 4;
    if ((sint16)controller_kind() == 2)
    {
        start = 7;
        end = 9;
        if (!second)
        {
            start = 11;
            end = 13;
        }
        if (!first && !second)
        {
            start = 8;
            end = 9;
        }
        if (r_s16(0x800A967C) == 1)
        {
            start = 4;
            end = 7;
            if (!first && !second)
            {
                start = 13;
                end = 15;
            }
        }
    }
    else
    {
        if (!second)
        {
            start = 9;
            end = 11;
        }
        if (r_s16(0x800A967C) == 1)
        {
            start = 0;
            end = 2;
            if (!first)
                start = !second;
        }
    }
    for (uint32 row = start; row < end; ++row)
    {
        uint32 offset = row * 12;
        uint32 text = r_u32(0x800909D0 + offset);
        uint32 x = r_u8(0x800909D8 + offset);
        uint32 y = r_u8(0x800909D9 + offset) + yoffset;
        sub_800436D4(8421504, text, x, (uint32)(sint32)(sint16)y, 10);
        y = r_u8(0x800909D9 + offset);
        uint32 index = r_u32(0x800909D4 + offset);
        x = r_u8(0x800909DA + offset);
        text = r_u32(0x800A8B38 + 4 * index);
        sub_800436D4(8421504, text, x, (uint32)(sint32)(sint16)(y + yoffset), 10);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER sub_8003AF20 */
uint32 sub_8003AF20(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    const uint32 gp = 0x800A5628;
    uint32 countdown = r_u32(gp + 0x17CC);
    if (countdown)
        w_u32(gp + 0x17CC, countdown - 1);
    else if (!r_u32(gp + 0x17C0) && r_s16(gp + 0x4054) == 1 && !r_u32(gp + 0x4138))
        return draft_scratch_result(native_stack_mark, (uint64)(11));
    /* TODO Original menu service boundaries */
    if (!r_u32(gp + 0x17C0) && r_u32(gp + 0x3508) == 1)
        draft_call_adapter(0x80042598);
    if (r_u32(gp + 0x4058) == 1 && (sint32)draft_call_adapter(0x8003AC24) == -1)
        return draft_scratch_result(native_stack_mark, (uint64)(4));
    if (r_u32(0x800A84DC) == 1 && (sint32)draft_call_adapter(0x8003AC84) == -1)
        return draft_scratch_result(native_stack_mark, (uint64)(3));
    if (r_u32(gp + 0x474C) == 1)
    {
        if (r_u32(gp + 0x2E78) == 1)
            return draft_scratch_result(native_stack_mark, (uint64)(30));
        if ((sint32)draft_call_adapter(0x8003ACE4) == -1)
            return draft_scratch_result(native_stack_mark, (uint64)(2));
    }
    if (!r_u32(gp + 0x17C0))
    {
        uint32 selection = draft_call_adapter(0x8003ABE4);
        w_u32(gp + 0x1830, selection);
        if (selection)
        {
            if (selection - 2 < 2 && r_u32(gp + 0x2E78) == 1)
                return draft_scratch_result(native_stack_mark, (uint64)(31));
            w_u32(gp + 0x17E4, 1);
            w_u32(gp + 0x17C0, 1);
        }
    }
    uint32 stopped = r_u32(gp + 0x17C0);
    if (stopped == 1)
    {
        uint32 counter = r_u32(gp + 0x17E4);
        if (counter)
        {
            sint32 delay = (sint32)(counter + 1);
            w_u32(gp + 0x17E4, delay);
            if (delay >= 3)
            {
                uint32 selection = r_u32(gp + 0x1830);
                if (selection == 3)
                {
                    w_u32(gp + 0x1820, 4);
                    return draft_scratch_result(native_stack_mark, (uint64)(6));
                }
                if (selection == 2)
                {
                    w_u32(gp + 0x1820, 2);
                    return draft_scratch_result(native_stack_mark, (uint64)(6));
                }
                if (selection == stopped)
                {
                    w_u32(gp + 0x1820, 3);
                    return draft_scratch_result(native_stack_mark, (uint64)(5));
                }
            }
        }
    }
    if (!r_u32(gp + 0x17C0) && (sint32)draft_call_adapter(0x8003B3B0) == -1)
    {
        w_u32(gp + 0x17C0, 1);
        w_u32(gp + 0x17E8, 1);
    }
    if (r_u32(gp + 0x17C0) == 1)
    {
        uint32 counter = r_u32(gp + 0x17E8);
        if (counter)
        {
            sint32 delay = (sint32)(counter + 1);
            w_u32(gp + 0x17E8, delay);
            if (delay >= 3)
            {
                w_u32(gp + 0x17C0, 0);
                w_u32(gp + 0x17E8, 0);
                w_u16(gp + 0x4054, 0);
                return draft_scratch_result(native_stack_mark, (uint64)(9));
            }
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER sub_80066380 */
uint32 sub_80066380(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    if (r_u8(object + 12) < 4)
        return draft_scratch_result(native_stack_mark, (uint64)(1));
    /* TODO Original effect and sound boundaries */
    if (r_u16(object + 56))
    {
        uint32 child = r_u32(object + 8);
        emit_trailing_sparks(object, 0, 128, 98304, 9);
        emit_bouncing_debris(object + 20, 0, 0, (sint16)scene_model_id(38), 160, 114688, 15);
        draft_call_adapter(0x800665E0, object, object + 60);
        disable_map_effect(child);
        w_u16(object + 58, 0);
        sound_play(63, 1024, 255, object + 20);
        sound_play(61, 1536, 255, object + 20);
        sound_play(13, 2048, 255, object + 20);
        sound_play(14, 2048, 128, object + 20);
        start_sprite_ring(object);
        start_repeated_explosions(object);
        return draft_scratch_result(native_stack_mark, (uint64)(deactivate_actor(object)));
    }
    uint32 position_x = r_u32(object + 20);
    uint32 reference_x = r_u32(0x800A7E14);
    uint32 position_z = r_u32(object + 28);
    uint32 position_y = r_u32(object + 24);
    sint32 dx = (sint32)(position_x - reference_x);
    sint32 dz = (sint32)(position_z - r_u32(0x800A7E20));
    sint32 dy = (sint32)(position_y - r_u32(0x800A7E1C));
    sint32 distance = vector_length(dx, dz);
    uint32 yaw = (uint16)vector_bearing(dx, dz);
    uint32 pitch = 0 - (uint32)vector_bearing(dy, distance);
    w_u16(object + 60, pitch);
    w_u16(object + 64, 0);
    w_u16(object + 62, yaw);
    make_pitch_yaw_rotation(pitch, yaw, object + 36);
    if (distance < 6500)
    {
        uint32 countdown = r_u16(object + 66);
        countdown -= (uint16)frame_ticks;
        w_u16(object + 66, countdown);
        if ((sint16)countdown < 0 && r_u32(0x800A9760) != 1)
        {
            if (!mission_result)
                fire_laser(object, 22);
            w_u16(object + 66, 25);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(queue_actor_contact(object, 0, 8, 0, object->draw.position)));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER sub_8003B1EC */
uint32 sub_8003B1EC(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    const uint32 gp = 0x800A5628;
    uint32 result = 1, exit_code;
    sub_8003ADF4(r_u32(gp + 0x17FC));
    do
    {
        sub_800327C8();
        update_frame_ticks();
        if (r_u32(gp + 0x17FC) == 5)
            update_map_window(camera_view.pos, 0);
        if ((sint32)sub_8003B170() != -1)
        {
            resolve_actor_contacts();
            update_scene_actors(0);
        }
        if (r_u32(0x800A644C))
            sub_8005DC0C((uint32)-2146795948);
        else
            sub_8005C8E4((uint32)-2146795948);
        if (r_u32(gp + 0x17FC) != 5)
            update_map_window(camera_view.pos, 0);
        w_u32(gp + 0x17FC, 4);
        /* TODO Original frame service boundaries */
        update_camera_view();
        position_background_model();
        draft_call_adapter(0x8005982C);
        update_weapon_delay();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprites();
        sound_update_loops();
        if (r_u32(gp + 0x17C0) != 1)
            draft_call_adapter(0x80059420);
        present_frame(1);
        clear_actor_draws();
        advance_model_animation();
        if (r_u32(gp + 0x3D1C) == 1)
            mission_result = 1;
        exit_code = sub_8003AF20();
        w_u32(gp + 0x17D0, exit_code);
        w_u32(gp + 0x17F8, exit_code);
    } while (!exit_code);
    if (r_s16(gp + 0x4054) == 1)
        do
        {
            present_frame(1);
            clear_actor_draws();
            result = game_display.active;
        } while (result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static void draft_r3_skid_wheels(uint32 object, uint32 first, uint32 second)
{
    if (r_s32(object + 532) > -150000)
        w_u8(object + first, 1);
    if (r_s32(object + 532) <= 149999)
        w_u8(object + second, 1);
}

static int draft_r3_skid_active(uint32 object, uint32 mask)
{
    if (r_u32(object + 580) & mask)
        return 1;
    sint32 speed = r_s32(object + 472);
    if (speed > 0x100000 && r_u32(object + 484))
        return 1;
    return speed > 1500000;
}

/* FUNCTION_MARKER sub_8002349C */
uint32 sub_8002349C(uint32 object, uint32 tags)
{
    uint32 mark = draft_scratch_mark();
    const uint32 gp = 0x800A5628;
    sint32 coefficient = 1024, speed, channel;
    uint32 angle0 = (uint32)r_s16(object + 564), angle1 = (uint32)r_s16(object + 566);
    sint32 cosine0 = game_sine[angle0 & 4095];
    sint32 cosine1 = game_sine[angle1 & 4095];
    for (sint32 i = 3; i >= 0; --i)
        w_u8(object + 588 + (uint32)i, 0);
    if ((sub_80025874(6, tags, 1) & 65535) || r_u8(object + 67) == 15)
        goto stop_sound;
    speed = r_s32(object + 472);
    if (!speed && !r_u32(object + 484))
        goto stop_sound;
    uint32 terrain = r_u16(tags + 8);
    if (terrain == 2313)
        goto stop_sound;
    sint32 previous = vehicle_audio.skid_sample;
    if (terrain == 257)
        vehicle_audio.skid_sample = (sint16)(55);
    else if (terrain != 2056)
        vehicle_audio.skid_sample = (sint16)(56);
    else if (speed > 0x40000)
    {
        coefficient = (speed >> 12) + 736;
        vehicle_audio.skid_sample = (sint16)(62);
        w_u8(object + 588, 1);
        w_u8(object + 589, 1);
    }
    sint32 sound = vehicle_audio.skid_sample;
    if (previous != sound)
    {
        sound_stop_voice(vehicle_audio.skid);
        vehicle_audio.skid = -1;
        sound = vehicle_audio.skid_sample;
    }
    if (sound != 62)
    {
        if (r_s32(object + 504) > 65535)
        {
            if (r_u32(object + 580) & 0x2000000)
                draft_r3_skid_wheels(object, 590, 591);
            if (r_u32(object + 580) & 0x1000000)
                draft_r3_skid_wheels(object, 589, 588);
            if (r_s32(object + 472) > 0x100000)
                w_u32(object + 580, r_u32(object + 580) | 0x3000000);
        }
        if (draft_r3_abs(cosine0) >= 1537 && draft_r3_skid_active(object, 0x1000000))
        {
            angle0 = (uint32)r_s16(object + 564);
            coefficient = draft_r3_abs(game_cosine[angle0 & 4095]) >> 2;
            draft_r3_skid_wheels(object, 590, 591);
        }
        if (draft_r3_abs(cosine1) >= 1537 && draft_r3_skid_active(object, 0x2000000))
        {
            angle1 = (uint32)r_s16(object + 566);
            coefficient = draft_r3_abs(game_cosine[angle1 & 4095]) >> 2;
            draft_r3_skid_wheels(object, 589, 588);
        }
    }
    uint32 result = r_u32(object + 588);
    if (result)
    {
        channel = vehicle_audio.skid;
        if (channel != -1)
            return draft_scratch_result(mark, sound_set_pitch((uint32)channel, (uint32)(sint32)(sint16)coefficient));
        result = sound_play(vehicle_audio.skid_sample, (uint32)(sint32)(sint16)coefficient, 64, NULL);
        vehicle_audio.skid = (sint16)(result);
        return draft_scratch_result(mark, result);
    }
    channel = vehicle_audio.skid;
    if (channel == -1)
        return draft_scratch_result(mark, result);
    goto stop_channel;
stop_sound:
    channel = vehicle_audio.skid;
stop_channel:
    sound_stop_voice((uint32)channel);
    vehicle_audio.skid = -1;
    return draft_scratch_result(mark, (uint32)-1);
}

/* FUNCTION_MARKER sub_8005BA64 */
uint32 sub_8005BA64(uint32 camera)
{
    uint32 native_stack_mark = draft_scratch_mark();

    const uint32 gp = 0x800A5628;
    uint32 temporary = draft_scratch_adapter(48);
    GAME_ROTATION matrix = {0};
    uint32 owner = r_u32(gp + 0x4430), callbacks = r_u32(owner + 16);
    sint32 heading = (sint16)r_u16(gp + 0xD04);
    w_u32(temporary + 8, r_u32(0x800A633C));
    w_u32(temporary + 12, r_u32(0x800A6340));
    /* TODO Original indirect camera callbacks */
    sint32 speed = (sint32)draft_call_adapter(r_u32(callbacks), owner) >> 16;
    if (speed < 10)
        speed = 15;
    else if (speed >= 21)
        speed = 20;
    draft_call_adapter(r_u32(callbacks + 20), owner, temporary);
    uint32 difference = (heading - (sint16)r_u16(temporary + 2)) & 4095;
    if (difference > 1024 && difference < 3072)
        heading += 2048;
    /* TODO Original angle and matrix boundaries */
    sint16 angle = approach_angle((sint16)r_u16(camera + 40), (sint16)heading, speed);
    w_u16(camera + 40, angle);
    sint32 viewangle = angle + (r_u16(0x800A974C) ? 2048 : 0);
    make_yaw_rotation(viewangle, &matrix);
    load_rotation(&matrix);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_control(5 + i, r_u32(owner + 20 + i * 4));
    xport_gte_write_data(0, r_u32(camera + 12));
    xport_gte_write_data(1, r_u32(camera + 16));
    draft_gte_command_adapter(0x480012);
    for (uint32 i = 0; i < 3; ++i)
    {
        w_u32(temporary + 16 + i * 4, camera_view.pos[i]);
        w_u32(camera + i * 4, xport_gte_read_data(25 + i));
    }
    xport_gte_write_data(2, r_u32(temporary + 8));
    xport_gte_write_data(3, r_u32(temporary + 12));
    draft_gte_command_adapter(0x48E012);
    for (uint32 i = 0; i < 3; ++i)
    {
        camera_view.pos[i] = r_u32(camera + i * 4);
        w_u32(temporary + 32 + i * 4, xport_gte_read_data(25 + i));
    }
    uint32 height = sub_8005BA08(camera_view.pos[1]);
    camera_view.pos[1] = height;
    w_u32(camera + 4, height);
    adjust_camera_distance(owner + 20, camera_view.pos, temporary + 16, camera, &matrix, viewangle, 0);
    camera_view.direction[0] = r_u32(owner + 20) - camera_view.pos[0] - r_u32(temporary + 32);
    camera_view.direction[1] = r_u32(owner + 24) - camera_view.pos[1] - r_u32(temporary + 36);
    camera_view.direction[2] = r_u32(owner + 28) - camera_view.pos[2] - r_u32(temporary + 40);
    w_u32(0x800A84E8, camera_view.pos[1]);
    return draft_scratch_result(native_stack_mark, (uint64)(camera_view.pos[2]));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER sub_80033EF8 */
void sub_80033EF8(uint32 unused, uint32 x, uint32 y)
{
    uint32 native_stack_mark = draft_scratch_mark();

    const uint32 sprite = 0x800A6C94;
    reset_projection();
    /* TODO Original sprite and rectangle service boundaries */
    for (uint32 i = 0; i < 4; ++i)
    {
        uint32 font = r_u32(0x800A5F68) + 5 * r_u8(r_u32(0x800A8D74) + r_u8(0x800A5C1C + i));
        draft_call_adapter(0x80041C9C, sprite, 1409286208, r_u8(font + 2), r_u8(font + 3), 13u, r_u8(font), r_u8(font + 1), (sint32)(sint16)r_u16(0x800903C4u + 2u * r_u8(font + 4)), 481u);
        draft_call_adapter(0x80041D90, sprite, 32896);
        draft_call_adapter(0x80041DB4, sprite, x + r_u8(0x800A5C14 + i), y + r_u8(0x800A5C18 + i), 0);
        draft_call_adapter(0x80020AB4, sprite, game_display.ordering + 720, 1);
    }
    draft_call_adapter(0x80041C9C, sprite, 1409286208, 64, 64, 8u, 64u, 0u, 672u, 480u);
    draft_call_adapter(0x80041DB4, sprite, x + 20, y + 19, 0);
    sub_80041DF8(sprite, 64, 32, 1024, 256);
    sub_80041E1C(sprite, r_u32(0x800A8518) + 3072);
    draft_call_adapter(0x80041D90, sprite, 8421504);
    sub_80020764(sprite, game_display.ordering + 720, 1, 0);
    for (uint32 i = 0; i < 4; ++i)
    {
        draft_call_adapter(0x80041C9C, sprite, 1409286208, 64, 64, r_u8(0x800A5C20u + i), r_u8(0x800A5C24u + i), 0u, 336u, 480u);
        draft_call_adapter(0x80041DB4, sprite, x + r_u8(0x800A5C28 + i), y + r_u8(0x800A5C2C + i), 0);
        draft_call_adapter(0x80041D90, sprite, 0xFFFFFF);
        draft_call_adapter(0x80020AB4, sprite, game_display.ordering + 720, 1);
    }
    queue_blended_tile(180, 1052688, 2, (sint16)x, -120, 129, 240);
    queue_blended_tile(180, 0xFFFFFF, 2, -160, -92, 320, 62);

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER sub_80020764 */
uint32 sub_80020764(uint32 objects, uint32 ordering, uint32 count, uint32 depth)
{
    uint32 packet = game_display.cursor;
    GAME_ROTATION matrix = {0};
    while (count & 65535)
    {
        make_roll_rotation(r_u32(objects + 28), &matrix);
        load_rotation(&matrix);
        xport_gte_write_control(5, (sint16)r_u16(objects + 12) + 160);
        xport_gte_write_control(6, (sint16)r_u16(objects + 14) + 120);
        xport_gte_write_control(7, 0);
        sint16 left = ((uint32)(-(sint16)r_u16(objects + 20) * (sint16)r_u16(objects + 24))) >> 12;
        sint16 top = ((uint32)(-(sint16)r_u16(objects + 22) * (sint16)r_u16(objects + 26))) >> 12;
        sint16 right = ((r_u16(objects + 16) - (sint16)r_u16(objects + 20)) * (sint16)r_u16(objects + 24)) >> 12;
        sint16 bottom = ((r_u16(objects + 18) - (sint16)r_u16(objects + 22)) * (sint16)r_u16(objects + 26)) >> 12;
        const sint16 xs[4] = {left, right, left, right}, ys[4] = {top, top, bottom, bottom};
        for (uint32 i = 0; i < 3; ++i)
        {
            xport_gte_write_data(i * 2, (uint16)xs[i] | ((uint32)(uint16)ys[i] << 16));
            xport_gte_write_data(i * 2 + 1, 0);
        }
        const uint32 commands[4] = {0x480012, 0x488012, 0x490012, 0x480012};
        for (uint32 i = 0; i < 4; ++i)
        {
            if (i == 3)
            {
                xport_gte_write_data(0, (uint16)right | ((uint32)(uint16)bottom << 16));
                xport_gte_write_data(1, 0);
            }
            draft_gte_command_adapter(commands[i]);
            w_u16(packet + 8 + i * 8, xport_gte_read_data(9));
            w_u16(packet + 10 + i * 8, xport_gte_read_data(10));
            w_u16(packet + 12 + i * 8, xport_gte_read_data(11));
        }
        w_u32(packet + 4, r_u32(objects));
        uint32 bucket = ordering + 4 * (r_u16(objects + 10) + depth);
        w_u32(packet, (r_u32(bucket) & 0xFFFFFF) | 0x9000000);
        w_u32(bucket, (r_u32(bucket) & 0xFF000000) | (packet & 0xFFFFFF));
        uint32 u = r_u8(objects + 6), v = r_u8(objects + 7), width = r_u8(objects + 16), height = r_u8(objects + 18);
        w_u8(packet + 12, u);
        w_u8(packet + 13, v);
        w_u8(packet + 20, u + width);
        w_u8(packet + 21, v);
        w_u8(packet + 28, u);
        w_u8(packet + 29, v + height);
        w_u8(packet + 36, u + width);
        w_u8(packet + 37, v + height);
        w_u16(packet + 14, r_u16(objects + 4));
        w_u16(packet + 22, r_u16(objects + 8));
        --count;
        packet += 40;
        objects += 32;
    }
    game_display.cursor = packet;
    return count & 65535;
}

static uint32 draft_r3_reflect(uint32 object, uint32 contacts, uint32 offset)
{
    uint32 x = r_u32(contacts + offset);
    uint32 z = r_u32(contacts + offset + 8);
    uint32 heading = vector_bearing(x, z);
    x = r_u32(object + 476);
    z = r_u32(object + 480);
    uint32 difference = (heading - vector_bearing((uint32)((sint32)x >> 8), (uint32)((sint32)z >> 8))) & 4095;
    sint32 signed_difference = difference >= 2049 ? difference - 4096 : difference;
    sint32 scale = 24 * draft_r3_abs(signed_difference) + 16384;
    impact_scale = scale;
    uint32 result = heading + difference;
    if (difference - 1025 >= 2047)
    {
        uint32 angle = result & 4095;
        x = r_u32(object + 476);
        z = r_u32(object + 480);
        sint32 length = (sint32)vector_length(x, z) >> 8;
        sint32 sine = game_sine[angle] >> 4;
        sint32 attenuation = (sint32)impact_scale >> 8;
        sint32 component = (sint32)((uint32)length * (uint32)sine) >> 8;
        w_u32(object + 476, 0 - (uint32)component * (uint32)attenuation);
        sint32 cosine = game_cosine[angle] >> 4;
        component = (sint32)((uint32)length * (uint32)cosine) >> 8;
        result = 0 - (uint32)component * (uint32)attenuation;
        w_u32(object + 480, result);
    }
    return result;
}

/* FUNCTION_MARKER sub_80023C20 */
uint32 sub_80023C20(uint32 object, uint32 contacts, uint32 unused0, uint32 unused1, uint32 forcex, uint32 forcez)
{
    uint32 native_stack_mark = draft_scratch_mark();

    sint32 speed = r_u32(object + 472), limit = speed >> 2;
    if (limit > 65536)
        limit = 65536;
    if (limit < 2048)
        limit = 2048;
    if (r_u16(object + 32) == (uint32)(sint16)scene_model_id(13))
    {
        if (speed <= 0x7FFFF && r_u16(object + 562))
            return draft_scratch_result(native_stack_mark, (uint64)(196608));
        if (speed <= 0x3FFFF)
            return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    sint32 factor = r_s16(object + 474);
    sint32 sx = (sint32)(forcex * (uint32)factor) >> 4, sz = (sint32)(forcez * (uint32)factor) >> 4;
    uint32 flags = r_u16(contacts + 96), result;
    if (flags & 0x40)
    {
        if ((flags & 12) == 12)
            goto reflect_side;
        sub_80023A7C(object, 4, 2, sx, limit);
        sub_80023A7C(object, 8, 3, 0 - (uint32)sx, limit);
        draft_r3_reflect(object, contacts, 72);
    }
    flags = r_u16(contacts + 96);
    if (flags & 0x10)
    {
        if ((flags & 3) == 3)
            goto reflect_front;
        sub_80023A7C(object, 1, 0, sz, limit);
        sub_80023A7C(object, 2, 1, 0 - (uint32)sz, limit);
        draft_r3_reflect(object, contacts, 48);
    }
    flags = r_u16(contacts + 96);
    if (flags & 0x20)
    {
        result = draft_r3_reflect(object, contacts, 60);
        if ((flags & 6) != 6)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        sint32 force = (sint32)(0 - (uint32)sz) >> 8;
        uint32 attenuation = ((65536 - impact_scale) & 65535) >> 8;
        sint32 impulse = (sint32)((uint32)force * attenuation) >> 8;
        result = (uint32)impulse * (uint32)(limit >> 8) + r_u32(object + 516);
        w_u32(object + 516, result);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    if (flags & 0x80)
    {
        result = draft_r3_reflect(object, contacts, 84);
        if ((flags & 9) != 9)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
        uint32 attenuation = ((65536 - impact_scale) & 65535) >> 8;
        sint32 impulse = (sint32)((uint32)(sz >> 8) * attenuation) >> 8;
        result = (uint32)impulse * (uint32)(limit >> 8) + r_u32(object + 516);
        w_u32(object + 516, result);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    if ((flags & 12) == 12)
        goto reflect_side;
    if ((flags & 3) != 3)
    {
        sub_80023A7C(object, 1, 0, sz, limit);
        sub_80023A7C(object, 2, 1, 0 - (uint32)sz, limit);
        sub_80023A7C(object, 4, 2, sx, limit);
        return draft_scratch_result(native_stack_mark, (uint64)(sub_80023A7C(object, 8, 3, 0 - (uint32)sx, limit)));
    }
reflect_front:
    draft_r3_reflect(object, contacts, 0);
    return draft_scratch_result(native_stack_mark, (uint64)(draft_r3_reflect(object, contacts, 12)));
reflect_side:
    draft_r3_reflect(object, contacts, 24);
    return draft_scratch_result(native_stack_mark, (uint64)(draft_r3_reflect(object, contacts, 36)));

    draft_scratch_release(native_stack_mark);
}

static int draft_r3_vehicle_special(uint32 object)
{
    uint32 model = r_u16(object + 32);
    return model == (uint32)scene_model_id(13);
}

static sint32 draft_r3_vehicle_impact(uint32 object, uint32 bit, uint32 offset, uint32 primary)
{
    uint32 angle, vector;
    if (primary)
        vector = 0x800A6BA4 + offset;
    else if ((uint32)r_s16(0x800A8704) & bit)
        vector = 0x800A86A4 + offset;
    else
        vector = 0;
    if (vector)
    {
        uint32 x = r_u32(vector);
        uint32 z = r_u32(vector + 8);
        uint32 bearing = vector_bearing(x, z);
        angle = (uint32)r_s16(object + 560) - bearing;
    }
    else
        angle = 2048;
    sint32 cosine = game_cosine[angle & 4095];
    return (sint32)((uint32)cosine * r_u32(0x800A84AC));
}

static int draft_r3_vehicle_surface(uint32 kind)
{
    uint32 first = r_u8(0x800A6BA0);
    if (first != kind)
        return 0;
    uint32 second = r_u8(0x800A6BA1);
    if (second != first)
        return 0;
    uint32 third = r_u8(0x800A6BA2);
    return third == second && r_u8(0x800A6BA3) == third;
}

/* FUNCTION_MARKER sub_80027024 */
uint32 sub_80027024(uint32 object)
{
    const COLLISION_SHAPE *model;
    uint32 native_stack_mark = draft_scratch_mark();
    const uint32 gp = 0x800A5628, tags = 0x800A6B98, collisions = 0x800A6BA4;
    uint8 surface[4];
    uint32 local = draft_scratch_adapter(88), old = local, corners = local + 16, heights = local + 48, normal = local + 64, terrainout = local + 72;
    uint32 x, y, z, result, value, index;
    sint32 mission = mission_result;
    sound_mix.reverb_depth = 8191;
    if (mission)
    {
        sint32 handle = r_s16(object + 68);
        if (handle != 16383)
        {
            if (mission == 1)
                queue_message((uint32)r_s16(object + 76), (uint32)handle, 2);
            if (mission_result == 2)
                queue_message((uint32)r_s16(object + 78), (uint32)r_s16(object + 68), 3);
            w_u16(object + 68, 16383);
        }
    }
    sub_80024C9C(object);
    if (!r_u32(0x800A9864) || !r_u32(0x800A9760))
        draft_call_adapter(0x800255FC, object);
    equip_armor((uint32)(sint16)player_armor);
    x = r_u32(object + 244);
    y = r_u32(object + 248);
    z = r_u32(object + 252);
    w_u32(old, x);
    w_u32(old + 4, y);
    w_u32(old + 8, z);
    w_u16(gp + 0x15DC, 0);
    w_u16(gp + 0x15DE, 0);
    index = r_u16(object + 32);
    uint32 shape_id = collision_shape_id(index);
    build_collision_outline(object, object + 160, shape_id);
    if (r_u32(gp))
        draft_call_adapter(0x80030040, collisions, old, object + 20, object + 160);
    model = scaled_collision_shape(collision_shape_id(r_u16(object + 32u)));
    rotate_collision_corners(object, model, corners);
    draft_call_adapter(0x8002FC90, object, tags, corners, 1);
    sub_8002349C(object, tags);
    if (!r_u16(gp + 0x1570) && !r_u16(gp + 0x1572) && !r_u16(gp + 0x1574) && !r_u16(gp + 0x1576))
        mission_result = 2;
    if ((!r_s16(gp + 0x15DC) && !r_s16(0x800A8704)) || !r_u32(gp))
    {
        if (!r_u32(gp + 0x12C))
        {
            x = r_u32(object + 244);
            y = r_u32(object + 248);
            z = r_u32(object + 252);
            w_u32(0x800A6C08, x);
            w_u32(0x800A6C0C, y);
            w_u32(0x800A6C10, z);
            w_u32(gp + 0x15EC, r_u32(object + 516));
        }
        w_u16(object + 592, 0);
        w_u32(gp + 0x12C, 0);
    }
    else
    {
        sint32 speed = r_s32(object + 472);
        sint32 shield = (uint8)player_armor;
        if (speed > 0x40000)
            for (uint32 i = 0; i < 8; ++i)
            {
                uint32 bit = 1 << i;
                uint32 primary = (uint32)r_s16(gp + 0x15DC) & bit;
                if (!primary && !((uint32)r_s16(0x800A8704) & bit))
                    continue;
                if (r_u32(0x800A6450))
                    continue;
                uint32 multiplier = 256 - (uint32)shield;
                sint32 impact = draft_r3_vehicle_impact(object, bit, 12 * i, primary);
                sint32 magnitude;
                if (impact < 0)
                    magnitude = (sint32)(0 - (uint32)(draft_r3_vehicle_impact(object, bit, 12 * i, (uint32)r_s16(gp + 0x15DC) & bit) >> 12));
                else
                    magnitude = draft_r3_vehicle_impact(object, bit, 12 * i, (uint32)r_s16(gp + 0x15DC) & bit) >> 12;
                sint32 damage = (sint32)(multiplier * (uint32)magnitude) / 128;
                uint32 health = player_state.health - (uint32)damage;
                primary = (uint32)r_s16(gp + 0x15DC) & bit;
                player_state.health = health;
                impact = draft_r3_vehicle_impact(object, bit, 12 * i, primary);
                if (impact < 0)
                    shield = (sint32)((uint32)shield + (uint32)(draft_r3_vehicle_impact(object, bit, 12 * i, (uint32)r_s16(gp + 0x15DC) & bit) >> 14));
                else
                    shield = (sint32)((uint32)shield - (uint32)(draft_r3_vehicle_impact(object, bit, 12 * i, (uint32)r_s16(gp + 0x15DC) & bit) >> 14));
            }
        uint32 shield_byte = shield < 0 ? 0 : (uint32)shield & 255;
        uint32 shield_word = player_armor;
        sint32 health = (sint32)player_state.health;
        player_armor = (uint16)((shield_word & 0xFF00) | shield_byte);
        if (health <= 0)
        {
            value = r_u8(0x800A7E83);
            player_state.health = 0;
            w_u16(gp + 0x3A08, value);
            draft_call_adapter(0x8005E2BC, 2);
            value = draft_r3_vehicle_special(object) ? 0x82 : 0x80;
            w_u8(object + 14, r_u8(object + 14) | value);
            sprite_start_actor_fire(object);
            return draft_scratch_result(native_stack_mark, draft_call_adapter(0x80028F78, object, 1));
        }
        set_vehicle_health((uint32)(sint16)player_state.health);
        equip_armor((uint32)(sint16)player_armor);
        value = (uint16)player_state.health;
        sint32 contact = r_s16(object + 592);
        w_u16(object + 58, value);
        if (!contact)
            draft_call_adapter(0x80023228, object + 20, collisions, object + 160, 1, r_u32(object + 472));
        value = r_u16(gp + 0x15DC);
        uint32 secondary = r_u16(0x800A8704);
        uint32 attempts = r_u32(gp + 0x12C) + 1;
        w_u32(gp + 0x12C, attempts);
        w_u16(object + 592, value | secondary);
        if ((sint32)attempts >= 5)
        {
            if (!draft_r3_vehicle_special(object))
            {
                x = r_u32(0x800A6C08);
                y = r_u32(0x800A6C0C);
                z = r_u32(0x800A6C10);
                w_u32(object + 20, x);
                w_u32(object + 24, y);
                w_u32(object + 28, z);
                w_u32(object + 516, r_u32(gp + 0x15EC));
            }
            w_u32(object + 484, 0);
            w_u32(object + 472, 0);
            w_u32(object + 476, 0);
            w_u32(object + 480, 0);
            w_u32(gp + 0x12C, 0);
        }
    }
    if (r_s16(object + 592))
    {
        x = r_u32(object + 20);
        y = r_u32(object + 24);
        z = r_u32(object + 28);
        w_u32(object + 232, x);
        w_u32(object + 236, y);
        w_u32(object + 240, z);
    }
    x = r_u32(object + 20);
    y = r_u32(object + 24);
    z = r_u32(object + 28);
    w_u32(object + 244, x);
    w_u32(object + 248, y);
    w_u32(object + 252, z);
    draft_call_adapter(0x80025924, object);
    x = r_u32(object + 232);
    z = r_u32(object + 240);
    w_u32(object + 20, x);
    w_u32(object + 28, z);
    sub_800283D4(object, object + 88, tags);
    draft_call_adapter(0x80024820, object, heights);
    result = sub_800287B4(object, object + 88, r_u32(object + 472), heights);
    w_u8(object + 67, result);
    // The original doubled model-height argument is unused by 80022FF8
    draft_call_adapter(0x80022FF8, object, object + 88, object + 592, object + 160);
    index = r_u16(object + 32);
    sint32 h3 = r_s16(heights + 6);
    index = collision_shape_id(index);
    sint32 h2 = r_s16(heights + 4);
    model = scaled_collision_shape(index);
    sint32 dimension = model->length;
    sint32 h0 = r_s16(heights), h1 = r_s16(heights + 2);
    result = vector_bearing((uint32)((h3 + h2 - h0 - h1) >> 1), (uint32)dimension);
    index = r_u16(object + 32);
    w_u16(object + 224, result);
    h1 = r_s16(heights + 2);
    index = collision_shape_id(index);
    h2 = r_s16(heights + 4);
    model = scaled_collision_shape(index);
    dimension = model->width;
    h3 = r_s16(heights + 6);
    h0 = r_s16(heights);
    result = vector_bearing((uint32)((h2 + h1 - h3 - h0) >> 1), (uint32)dimension);
    value = r_u16(object + 560);
    uint32 airborne = r_u8(object + 67);
    w_u16(object + 228, result);
    w_u16(object + 226, value);
    if (airborne)
        w_u16(object + 80, r_u16(object + 224));
    else
    {
        draft_call_adapter(0x80023388, object);
        index = r_u16(object + 32);
        h3 = r_s16(object + 140);
        index = collision_shape_id(index);
        h2 = r_s16(object + 124);
        model = scaled_collision_shape(index);
        dimension = model->length;
        h0 = r_s16(object + 92);
        h1 = r_s16(object + 108);
        w_u16(object + 80, vector_bearing((uint32)((h3 + h2 - h0 - h1) >> 1), (uint32)dimension));
    }
    x = (uint32)r_s16(object + 224);
    y = (uint32)r_s16(object + 226);
    z = (uint32)r_s16(object + 228);
    value = r_u16(object + 226);
    result = r_u16(object + 228);
    w_u16(object + 82, value);
    w_u16(object + 84, result);
    make_scene_rotation(x, y, z, object + 36);
    uint32 time = (frame_ticks << 16);
    if (time)
        w_u32(gp + 0x128, time);
    sint32 vertical = (sint32)((r_u32(object + 24) - r_u32(object + 248)) << 16), divisor = (sint32)time >> 16;
    w_u32(object + 492, (uint32)vertical);
    if (divisor)
    {
        if (vertical == (sint32)0x80000000 && divisor == -1)
            abort();
        w_u32(object + 492, (uint32)(vertical / divisor));
    }
    model = collision_shape(collision_shape_id(r_u16(object + 32u)));
    queue_actor_contact(object, (uint32)model->height, 0, 1, object + 244);
    sint32 sound;
    if (r_u32(gp + 0x94) && r_s32(object + 484) > 0 && (sint32)player_state.fuel > 0)
    {
        emit_vehicle_sprites(object);
        sound = vehicle_audio.nitro;
        sound_set_volume((uint32)sound, 192);
    }
    else
    {
        sound = vehicle_audio.nitro;
        if (sound != -1)
            sound_set_volume((uint32)sound, 0);
    }
    x = r_u32(object + 244);
    y = r_u32(object + 20);
    z = r_u32(object + 252);
    value = r_u32(object + 28);
    uint32 distance = vector_length(x - y, z - value);
    uint32 factor = (uint32)(r_s32(object + 472) >> 19) + 1;
    value = r_u32(gp + 0x74) + distance * factor;
    w_u32(gp + 0x74, value);
    if (value > 100000)
    {
        if (!r_u32(gp + 0x6C))
            player_state.fuel = player_state.fuel - 1;
        w_u32(gp + 0x74, 0);
    }
    if ((sint32)player_state.fuel <= 0)
    {
        player_state.speed_limit = 728160;
        player_state.base_speed = 728160;
    }
    uint32 force_mask = 0, excluded_mask = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        value = r_u16(object + 98 + 16 * i);
        sint32 forced = r_s16(object + 594);
        excluded_mask |= (value & 15) << i;
        uint32 material;
        if (forced)
        {
            value = r_u8(object + 584 + i);
            material = r_u8(object + 582);
        }
        else
        {
            value = r_u8(object + 588 + i);
            material = r_u8(0x800A6BA0 + i);
        }
        force_mask |= value << i;
        surface[i] = (uint8)material;
    }
    update_wheel_tracks(object, surface, force_mask, excluded_mask, 4);
    w_u8(object + 581, 0);
    if (!(r_u32(0x800A8398) & 64))
        w_u32(gp + 0x156C, 0);
    else if (!(r_u32(gp + 0x156C) & 64))
    {
        if ((sint16)fire_selected_weapon(object) == -1)
            w_u32(gp + 0x156C, r_u32(0x800A8398));
        else
            w_u32(gp + 0x156C, 0);
    }
    uint32 buttons = r_u32(0x800A8398);
    if (buttons & 1)
        w_u8(object + 581, 1);
    else if (buttons & 2)
        w_u8(object + 581, 255);
    buttons = r_u32(0x800A8398);
    w_u32(object + 580, (r_u32(object + 580) & 0xFFFFFFF) | ((buttons & 4) ? 0x10000000 : 0));
    sint32 scaled_speed = r_s32(object + 472) >> 8;
    ACTOR *owner = mission_targets.player;
    z = r_u32(object + 28);
    y = r_u32(object + 24);
    result = (uint32)r_s16(object + 226);
    x = r_u32(object + 20);
    w_u32(0x800A84AC, (uint32)((sint32)((uint32)scaled_speed * 409) >> 16));
    w_u32(0x800A7E20, z);
    w_u32(0x800A7E1C, y);
    w_u32(0x800A8518, result);
    w_u32(0x800A7E14, x);
    draft_call_adapter(0x80026BC4, owner);
    if (!r_u32(0x800A9760))
    {
        if (r_s16(gp + 0x7C) == 1 && (sint32)player_state.health < 513)
        {
            w_u16(gp + 0x7C, 2);
            start_trail_emitter(object, 1);
        }
        if (!r_s16(gp + 0x7C) && (sint32)player_state.health < 1025)
        {
            w_u16(gp + 0x7C, 1);
            start_trail_emitter(object, 0);
        }
        sint32 state = r_s16(gp + 0x7C);
        if (state == 2 && (sint32)player_state.health >= 513)
        {
            w_u16(gp + 0x7C, 1);
            start_trail_emitter(object, 0);
            state = r_s16(gp + 0x7C);
        }
        if (state == 1 && (sint32)player_state.health >= 1025)
        {
            w_u16(gp + 0x7C, 0);
            object->trail_emitter = NULL;
        }
    }
    sint32 timer = r_s32(gp + 0x94);
    if (timer <= 0)
    {
        value = player_state.base_speed;
        sound = vehicle_audio.nitro;
        player_state.speed_limit = value;
        sound_stop_voice((uint32)sound);
        vehicle_audio.nitro = -1;
    }
    else
    {
        timer = (sint32)((uint32)timer - frame_ticks);
        w_u32(gp + 0x94, (uint32)timer);
        if (timer <= 0)
        {
            value = player_state.base_speed;
            w_u32(gp + 0x94, 0);
            player_state.speed_limit = value;
        }
    }
    if (r_u8(gp + 0x1578) < 10 && r_u8(gp + 0x1579) < 10 && r_u8(gp + 0x157A) < 10 && r_u8(gp + 0x157B) < 10)
    {
        terrain_height(object + 20, normal, terrainout, NULL);
        int water = r_u8(gp + 0x1578) == 6 || r_u8(gp + 0x1579) == 6 || r_u8(gp + 0x157A) == 6 || r_u8(gp + 0x157B) == 6;
        if (water && r_s16(terrainout) == 6 && !r_u8(object + 67))
        {
            w_u32(object, 0x80029968);
            w_u16(gp + 0x3A08, r_u8(0x800A7E83));
            draft_call_adapter(0x8005E2BC, 2);
            sound = vehicle_audio.engine;
            w_u16(gp + 0x7C, 0);
            object->trail_emitter = NULL;
            sound_stop_voice((uint32)sound);
            sound_stop_voice(vehicle_audio.skid);
            x = (uint32)r_s16(object + 74);
            y = (uint32)r_s16(object + 68);
            mission_result = 3;
            w_u32(object + 476, 0);
            w_u32(object + 480, 0);
            queue_message(x, y, 1);
            w_u32(gp + 0xA0, 0);
            return draft_scratch_result(native_stack_mark, start_sinking(object, 0));
        }
    }
    else
    {
        if ((sint32)player_state.fuel < 100 && (sint32)player_credits > 0 && draft_r3_vehicle_surface(17))
        {
            sint32 step = (sint16)frame_ticks;
            value = r_u16(gp + 0x78) - (uint32)step;
            w_u16(gp + 0x78, value);
            if ((sint16)value <= 0)
            {
                w_u16(gp + 0x78, 8);
                uint32 fuel = player_state.fuel;
                uint32 money = player_credits;
                player_state.fuel = fuel + 1;
                player_credits = money - 5;
                sound_play(54, 6000, 128, NULL);
                if (player_state.speed_limit == 728160)
                {
                    uint32 speed = 18204 * (uint32)(sint32)(sint16)engine_speed();
                    player_state.speed_limit = speed;
                    player_state.base_speed = speed;
                }
            }
        }
        if ((sint32)player_state.health < 2048 && (sint32)player_credits > 0 && draft_r3_vehicle_surface(18))
        {
            value = (frame_ticks << 16);
            uint32 health = player_state.health;
            sound_mix.reverb_depth = 4095;
            sint32 step = (sint32)(value << 2) >> 16;
            health += (uint32)step;
            sint32 cost = (sint32)((uint32)step * 5) >> 2;
            uint32 money = player_credits;
            player_state.health = health;
            player_credits = money - (uint32)cost;
            if ((sint32)health >= 2049)
                player_state.health = 2048;
            sound_play(54, 6000, 128, NULL);
        }
    }
    if ((sint32)player_credits < 0)
        player_credits = 0;
    uint32 visible = r_u8(0x800A7E80);
    w_u16(0x800A8704, 0);
    w_u16(0x800A8706, 0);
    if (visible)
        value = draft_r3_vehicle_special(object) ? 0x82 : 2;
    else
        value = 0;
    result = r_u8(object + 14);
    result = visible ? result | value : result & 0x7D;
    w_u8(object + 14, result);
    return draft_scratch_result(native_stack_mark, result);
}
