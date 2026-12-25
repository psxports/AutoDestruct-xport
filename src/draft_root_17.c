#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "map_window.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

uint32 show_message(MESSAGE_ENTRY *object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ACTOR *target;
    uint32 v, kind, i;
    static const uint32 masks[8] = {0xFFFF8000u, 8192, 4096, 16384, 16, 64, 2048, 256};
    FUNCTION_MARKER(0x80034CA8u, "1.EXE");
    if (!r_u32(0x800A84D4u))
        w_u32(0x800A9A68u, 0);
    draft_call_adapter(0x80078830u);
    if (r_s16(0x800A6D10u) == 2)
        return draft_scratch_result(native_stack_mark, (uint64)(r_u32(0x800A6D04u) == 3 ? 0xFFFFFFFE : 0xFFFFFFFF));
    setup_message_view(object);
    w_u32(0x800A6CF8u, 0);
    w_u32(0x800A6D04u, 0);
    w_u32(0x800A6D08u, 0xFFFFFFFF);
    w_u32(0x800A6CFCu, 0);
    w_u32(0x800A6CF4u, 0);
    w_u32(0x800A6C60u, 0);
    w_u32(0x800A6D28u, 0);
    w_u16(0x800A6D10u, 0);
    w_u32(0x800A6D0Cu, 0);
    w_u32(0x800A6D24u, 0);
    controller_set_previous(0xFFFF);
    w_u32(0x800A902Cu, 1);
    w_u32(0x800A6C60u, 1);
    uint64 elapsed = 0;
    uint64 timeout = game_duration(0, 0, mission_result == 3 ? 3 : 20, 0);
    for (;;)
    {
        w_u32(0x800A98F4u, 0);
        update_frame_ticks();
        if (r_u32(0x800A9760u) == 1)
        {
            if (r_u32(0x800A8E70u))
                goto after_initial_display;
            draft_call_adapter(0x800330E0u);
            draft_call_adapter(0x800326BCu);
            draft_call_adapter(0x80033100u);
            w_u16(0x800A6D10u, 2);
        }
        if (!r_u32(0x800A8E70u))
        {
            v = sub_80077AC0(mission_message(object->id)->text, 1u, 1u, 287u);
            w_u32(0x800A6C90u, v);
        }
    after_initial_display:
        if ((int32)r_u32(0x800A9A34u) >= 40 && !r_u32(0x800A8E70u))
        {
            v = (uint32)draft_call_adapter(0x80077AC0u, r_u32(0x800A8D90u), 1u, 1u, 287u);
            w_u32(0x800A6C90u, v);
            w_u16(0x800A6D10u, 2);
        }
        v = r_u32(0x800A8690u) == 2 ? 1 : (uint32)draft_call_adapter(0x8005CC60u, 0x800A7E54u);
        w_u32(0x800A6D18u, v);
        play_message_voice(object);
        if (r_u32(0x800A8690u) == 2)
        {
            resolve_actor_contacts();
            update_scene_actors(0);
            if (scene_actors.mission_target)
            {
                target = mission_actor(object->subjects->actor_id);
                select_camera_target(scene_actors.mission_target);
                kind = target->kind;
                if (kind && (kind >= 9 || kind < 7))
                    draft_call_adapter(0x8005CC60u, 0x800A7E54u);
                else
                    draft_call_adapter(0x8005DC0Cu, 0x800A7E54u);
            }
        }
        else
        {
            resolve_actor_contacts();
            v = r_u32(0x800A7E04u);
            if (!v)
            {
                update_scene_actors(3);
                v = r_u32(0x800A7E04u);
            }
            if (v == 1)
                update_scene_actors(3);
            if (r_u32(0x800A7E04u) == 2)
                update_scene_actors(0);
        }
        update_map_window(camera_view.pos, 1u);
        update_camera_view();
        position_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprites();
        sound_update_loops();
        for (i = 0; i < 8; i++)
        {
            v = (uint32)(int16)controller_pressed(masks[i]);
            w_u32(0x800A6D14u, i ? r_u32(0x800A6D14u) + v : v);
        }
        draw_message(object);
        present_frame(1);
        clear_actor_draws();
        advance_model_animation();
        v = r_u32(0x800A6C60u);
        if (v)
            w_u32(0x800A6C60u, v - 1);
        else
            draft_call_adapter(0x8007FED0u, 1u);
        elapsed = advance_game_time(elapsed);
        if (!r_u32(0x800A6D24u))
        {
            if ((sint64)elapsed >= (sint64)timeout && mission_result && sound_mix.music_active == 1)
                w_u32(0x800A6D0Cu, 1);
            else if (sub_80034264() == 0xFFFFFFFF)
            {
                if ((int32)r_u32(0x800A9A34u) < 40 && (r_u32(0x800A9760u) != 1 || r_u32(0x800A8E70u) || r_u32(0x800A84D4u)))
                {
                    w_u32(0x800A6D0Cu, 0);
                    break;
                }
                w_u32(0x800A6D0Cu, 1);
            }
            if (r_u32(0x800A6D0Cu) == 1)
                w_u32(0x800A6D24u, 1);
        }
        if (r_u32(0x800A6D24u) == 1)
        {
            start_screen_fade(0u, 6u, 0u);
            w_u32(0x800A6D24u, 2);
        }
        if (r_u32(0x800A6D24u) == 2 && screen_fade.complete && !game_display.active)
        {
            w_u16(0x800A6D10u, 2);
            break;
        }
    }
    sub_80034C88();
    return draft_scratch_result(native_stack_mark, (uint64)(0));

    draft_scratch_release(native_stack_mark);
}

static int32 draft17_mul12(int32 a, int32 b)
{
    return (int32)((uint32)a * (uint32)b) >> 12;
}

uint32 sub_8005ABD8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 angle, font, glyph, i, j, type, uv, result;
    ACTOR *o;
    int32 sine, cosine, x, y, rx, ry;
    FUNCTION_MARKER(0x8005ABD8u, "1.EXE");
    // TODO Bind polygon SDK boundaries using real MIPS argument counts
    angle = (0 - (r_u32(0x800A8518u) + 2048)) & 4095;
    draft_call_adapter(0x80041C9Cu, 0x800A7460u, 0x54000040u, 3u, 3u, 6u, 68u, 31u, 352u, 480u);
    draft_call_adapter(0x80041DB4u, 0x800A7460u, 0xFFFFFF8Cu, 49u, 0u);
    draft_call_adapter(0x80041D90u, 0x800A7460u, 32768u);
    draft_call_adapter(0x80020AB4u, 0x800A7460u, game_display.ordering + 600, 1u, 0u);
    sine = game_sine[angle];
    cosine = game_cosine[angle];
    for (i = 0; i < 4; i++)
    {
        x = r_s8(0x80091039u + 3 * i);
        y = r_s8(0x8009103Au + 3 * i);
        glyph = 5 * r_u8(r_u32(0x800A8D74u) + r_u8(0x80091038u + 3 * i));
        rx = (int32)((uint32)draft17_mul12(x, cosine) - (uint32)draft17_mul12(y, sine));
        ry = (int32)((uint32)draft17_mul12(x, sine) + (uint32)draft17_mul12(y, cosine));
        font = r_u32(0x800A5F68u) + glyph;
        draft_call_adapter(0x80041C9Cu, 0x800A7460u, 0x54000040u, (uint32)r_u8(font + 2), (uint32)r_u8(font + 3), 13u, (uint32)r_u8(font), (uint32)r_u8(font + 1), (uint32)r_s16(0x800903C4u + 2 * r_u8(font + 4)), 481u);
        draft_call_adapter(0x80041D90u, 0x800A7460u, 28784u);
        draft_call_adapter(0x80041DB4u, 0x800A7460u, (uint32)rx - 120, (uint32)ry + 44, 0u);
        draft_call_adapter(0x80020AB4u, 0x800A7460u, game_display.ordering + 760, 1u, 0u);
        font = r_u32(0x800A5F68u) + glyph;
        draft_call_adapter(0x80041C9Cu, 0x800A7460u, 0x64000040u, (uint32)r_u8(font + 2), (uint32)r_u8(font + 3), 13u, (uint32)r_u8(font), (uint32)r_u8(font + 1), (uint32)r_s16(0x800903C4u + 2 * r_u8(font + 4)), 481u);
        draft_call_adapter(0x80041D90u, 0x800A7460u, 0x808080u);
        draft_call_adapter(0x80041DB4u, 0x800A7460u, (uint32)rx - 119, (uint32)ry + 45, 0u);
        draft_call_adapter(0x80020AB4u, 0x800A7460u, game_display.ordering + 760, 1u, 0u);
    }
    w_u32(0x800A7458u, (uint32)((int32)r_u32(0x800A7E14u) / 512) - 28);
    result = (uint32)((int32)r_u32(0x800A7E20u) / 512);
    w_u32(0x800A745Cu, 611 - result);
    if (!visible_targets()->count)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    for (i = 0;;)
    {
        o = visible_targets()->items[i].actor;
        type = o->kind;
        if (o->visibility >= 4 && !(type & 128) && (type & 15) >= 8)
            attach_target_marker(o);
        o = visible_targets()->items[i].actor;
        x = (int32)((uint32)((int32)o->draw.position[0] / 512) - r_u32(0x800A7458u));
        y = (int32)(639 - r_u32(0x800A745Cu) - (uint32)((int32)o->draw.position[2] / 512));
        if (x < 56 && y < 56 && x >= 0 && y >= 0)
        {
            x -= 28;
            y -= 28;
            rx = (int32)((uint32)draft17_mul12(x, cosine) - (uint32)draft17_mul12(y, sine));
            ry = (int32)((uint32)draft17_mul12(x, sine) + (uint32)draft17_mul12(y, cosine));
            for (j = 0; j < 2; j++)
            {
                o = visible_targets()->items[i].actor;
                uv = r_u8(0x80090F90u + (o->kind & 15));
                draft_call_adapter(0x80041C9Cu, 0x800A7460u, j ? 0x64000040u : 0x54000040u, 4u, 4u, 6u, (uint32)r_u8(0x80091008u + 2 * uv), (uint32)r_u8(0x80091009u + 2 * uv), 352u, 480u);
                draft_call_adapter(0x80041DB4u, 0x800A7460u, (uint32)rx - 116, (uint32)ry + 49, 0u);
                if (!j)
                {
                    o = visible_targets()->items[i].actor;
                    draft_call_adapter(0x80041D90u, 0x800A7460u, r_u32(0x80090FA8u + 4 * (o->kind & 15)));
                }
                draft_call_adapter(0x80020AB4u, 0x800A7460u, game_display.ordering + 600, 1u, 0u);
            }
        }
        ++i;
        result = i < visible_targets()->count;
        if (!result)
            break;
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005CC60(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch, flags, transition = 0, done = 0, v, step;
    int32 state, rate, angle;
    uint32 movement;
    FUNCTION_MARKER(0x8005CC60u, "1.EXE");
    // TODO Bind local vectors and matrix through project scratch adapter
    scratch = draft_scratch_adapter(80);
    camera_offset(0x800A8808u, 0x800A87FCu, scratch);
    angle = (int32)vector_bearing(r_u32(scratch), r_u32(scratch + 8));
    rate = (int32)sub_8005B364(scratch);
    step = frame_ticks;
    w_u16(scratch + 16, 0);
    w_u16(scratch + 18, 0);
    w_u16(scratch + 20, (0 - step) * (uint32)r_s16(0x800A8814u));
    make_yaw_rotation((uint32)angle, scratch + 24);
    camera_rotate_offset(scratch + 24, scratch + 16, scratch + 48);
    w_u16(scratch + 72, (uint16)map_window.requested_layer << 15);
    terrain_height(0x800A8808u, scratch + 64, scratch + 72, NULL);
    map_window.requested_layer = r_u16(scratch + 72) >> 15;
    flags = (uint32)terrain_pair_flags(0x800A8808u, 0x800A87FCu) & 3;
    w_u16(scratch + 72, 0);
    terrain_height(camera_view.pos, scratch + 64, scratch + 72, NULL);
    flags |= (r_u16(scratch + 72) >> 14) != 0;
    state = r_s16(0x800A8816u);
    switch (state)
    {
        case -1:
            w_u8(object + 48, 0);
            w_u16(object + 40, r_u16(object + 118));
            sub_8005E114(flags & 1 ? 1 : 2, 10000);
            w_u16(0x800A8816u, 665);
            transition = 1;
            break;
        case 0:
            w_u8(object + 48, 0);
            w_u16(object + 40, r_u16(object + 118));
            if (r_u32(0x800A8808u) == r_u32(0x800A87FCu) && r_u32(0x800A880Cu) == r_u32(0x800A8800u) && r_u32(0x800A8810u) == r_u32(0x800A8804u))
            {
                sub_8005E114(flags & 1 ? 1 : 2, 50);
                w_u16(0x800A8816u, 665);
            }
            else
                w_u16(0x800A8816u, r_u8(0x80091054u + flags));
            break;
        case 1:
            sub_8005E114(3, 50);
            if (rate == -1 || map_objects.number == 1)
                w_u16(0x800A8816u, 10);
            else
            {
                w_u16(0x800A8816u, 2);
                w_u8(object + 45, 255);
            }
            break;
        case 2:
            if (draft_call_adapter(0x8005CC34u, object))
                w_u16(0x800A8816u, 3);
            break;
        case 3:
            v = (uint32)draft_call_adapter(0x8005B32Cu, (uint32)r_s16(0x800A8814u), (uint32)rate, 10u);
            w_u16(0x800A8814u, v);
            movement = (uint32)((int32)(12800u * (frame_ticks << 8)) >> 16);
            v = (uint32)draft_call_adapter(0x8005B32Cu, r_u32(0x800A880Cu), r_u32(0x800A8800u), movement);
            w_u32(0x800A880Cu, v);
            if (!rate)
                w_u16(0x800A8816u, 4);
            break;
        case 4:
            sub_8005E114((uint32)r_s16(0x800A881Au), 50);
            w_u16(0x800A8816u, 5);
            break;
        case 5:
            if (draft_call_adapter(0x8005CC34u, object))
                w_u16(0x800A8816u, 665);
            break;
        case 10:
        case 21:
        case 41:
        case 61:
            if (!screen_fade.blend)
            {
                start_screen_fade(210u, 6u, 2u);
                w_u16(0x800A8816u, state + 1);
                w_u16(0x800A8818u, 64);
            }
            else if (screen_fade.complete == 1)
            {
                w_u16(0x800A8816u, state + 2);
                w_u16(0x800A8818u, 0);
            }
            break;
        case 11:
        case 22:
        case 42:
        case 62:
            v = r_u16(0x800A8818u) - (uint16)frame_ticks;
            w_u16(0x800A8818u, v);
            if ((int16)v < 0)
                w_u16(0x800A8816u, state + 1);
            break;
        case 12:
            start_screen_fade(210u, 6u, 3u);
            sub_8005CB7C();
            w_u16(0x800A8816u, 4);
            break;
        case 20:
            w_u16(0x800A8816u, 21);
            break;
        case 23:
            sub_8005CB7C();
            w_u16(0x800A8816u, 233);
            break;
        case 24:
            sub_8005E114((uint32)r_s16(0x800A881Au), 50);
            w_u16(0x800A8816u, 25);
            break;
        case 25:
        case 44:
            start_screen_fade(210u, 6u, 3u);
            w_u16(0x800A8816u, 665);
            break;
        case 40:
            sub_8005E114(3, 50);
            w_u16(0x800A8816u, 41);
            break;
        case 43:
            sub_8005CB7C();
            w_u16(0x800A8816u, 433);
            break;
        case 60:
            w_u16(0x800A8816u, 61);
            break;
        case 63:
            w_u16(0x800A8816u, 43);
            break;
        case 233:
            sub_8005E114(3, 10000);
            w_u16(0x800A8816u, 24);
            transition = 1;
            break;
        case 433:
            sub_8005E114(1, 10000);
            transition = 1;
            w_u16(0x800A8816u, 44);
            break;
        case 665:
            if (screen_fade.complete)
                w_u16(0x800A8816u, screen_fade.blend ? 44 : 666);
            break;
        case 666:
            done = 1;
            break;
        default:
            break;
    }
    w_u32(0x800A8808u, r_u32(0x800A8808u) + r_u32(scratch + 48));
    w_u32(0x800A8810u, r_u32(0x800A8810u) + r_u32(scratch + 56));
    if ((!flags || map_objects.number == 4) && r_u32(object + 28) == 0xFF060000u && r_s16(object + 32) == 600)
    {
        w_u16(object + 30, (uint16)-400);
        w_u16(object + 28, 0);
        w_u16(object + 32, 600);
    }
    sub_8005D5A8(object, 0x800A8808u, 0, transition);
    sub_8005BEEC(object);
    return draft_scratch_result(native_stack_mark, (uint64)(done));

    draft_scratch_release(native_stack_mark);
}
