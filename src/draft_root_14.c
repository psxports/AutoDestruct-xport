#include "mission.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "road_network.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

uint32 sub_80036F0C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 a, b, c, d, e, f, v = r_u32(0x800A5C60u), i;
    FUNCTION_MARKER(0x80036F0Cu, "1.EXE");
    if (v)
        return draft_scratch_result(native_stack_mark, (uint64)(v));
    if (sound_mix.music_active != 1)
        return draft_scratch_result(native_stack_mark, (uint64)(1));
    draft_call_adapter(0x8007F8C8u, 3u);
    draft_call_adapter(0x8007F8C8u, 3u);
    a = r_u32(0x800A9308u);
    b = r_u32(0x800A7EE0u);
    c = r_u32(0x800A7FA8u);
    d = r_u8(0x800A9A40u);
    e = r_u8(0x800A9A41u);
    f = sound_mix.music;
    w_u32(0x800A5C60u, 1);
    w_u32(0x800A5C30u, a);
    w_u32(0x800A5C34u, b);
    w_u32(0x800A5C38u, c);
    w_u8(0x800A9678u, d);
    w_u8(0x800A9679u, e);
    sound_mix.saved_music = (uint32)(f);
    sound_set_cd_volume(0);
    for (i = 0; i < 10; i++)
    {
        v = (uint32)draft_call_adapter(0x8007B4A0u, 9u, 0u);
        w_u32(0x800A7BE0u, v);
        if (v == 1)
            break;
        draft_call_adapter(0x8007F8C8u, 3u);
    }
    w_u32(0x800A966Cu, 60);
    return draft_scratch_result(native_stack_mark, (uint64)(60));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80045EB0(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ACTOR *target, *other;
    int32 index;
    FUNCTION_MARKER(0x80045EB0u, "1.EXE");
    index = r_s16(a0 + 0x9Cu);
    if (index == -1)
    {
        w_u16(a0 + 0xA4u, 0);
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    target = mission_actor(index);
    draft_call_adapter(0x8004561Cu, target, a0);
    w_u32(target, r_u32(a0));
    index = r_s16(a0 + 0xA2u);
    w_u8(a0 + 0xEu, 1);
    w_u8(a0 + 0x40u, 0);
    w_u8(a0 + 0x42u, 1);
    w_u8(a0 + 0x41u, 1);
    if (index != -1)
    {
        other = mission_actor(index);
        if (!r_u8(other + 0x40u))
        {
            w_u8(other + 0x42u, r_u8(other + 0x42u) - 1);
            w_u16(a0 + 0xA2u, 0xFFFF);
        }
    }
    w_u16(a0 + 0x72u, 4);
    w_u32(a0, 0x80045510u);
    return draft_scratch_result(native_stack_mark, (uint64)(1));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80034264(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 state, v;
    FUNCTION_MARKER(0x80034264u, "1.EXE");
    v = r_u32(0x800A9D5Cu);
    if ((int32)v > 0)
    {
        w_u32(0x800A9D5Cu, v - 1);
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    if (r_u32(0x800A84D4u))
    {
        state = r_u32(0x800A6D04u);
        w_u32(0x800A98F4u, 0);
        if (state == 1)
            w_u32(0x800A98F4u, 0x2000u);
        v = (uint32)select_message(r_u32(0x800A98F4u));
        w_u32(0x800A6D08u, v);
        w_u32(0x800A6CF8u, 0);
        if (r_u32(0x800A6D04u) == 1)
            return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    }
    state = r_u32(0x800A6D04u);
    if ((!r_u32(0x800A8E70u) && !r_u32(0x800A84D4u) && (r_u32(0x800A6D14u) & 0x900)) || state == 2 || state == 3)
    {
        w_u16(0x800A6D10u, 2);
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(!r_u32(0x800A84D4u) && state == 1 ? 0xFFFFFFFFu : 0u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005C8E4(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ACTOR *target = scene_actors.camera_target;
    MODEL_ANGLES angles;
    uint32 v;
    FUNCTION_MARKER(0x8005C8E4u, "1.EXE");
    target->methods->orientation(target, &angles);
    sub_8005C8A4(a0, scene_actors.camera_target->draw.position, (uint32)r_s16(a0 + 40));
    if (r_u8(a0 + 46))
    {
        w_u8(a0 + 46, 0);
        sub_8005C560(a0);
    }
    else
    {
        w_u16(a0 + 38, 50);
        if (draft_call_adapter(0x8005C31Cu, a0))
            sub_8005C560(a0);
    }
    v = sub_8005C270(a0 + 12, a0 + 28, (uint32)r_s16(a0 + 38));
    if (v && r_u32(a0) == camera_view.pos[0] && r_u32(a0 + 4) == camera_view.pos[1] && r_u32(a0 + 8) == camera_view.pos[2])
    {
        w_u8(a0 + 44, r_u8(a0 + 47));
        w_u8(a0 + 45, r_u8(a0 + 47));
    }
    // update follow position even while collision offsets are still interpolating
    if (r_u8(a0 + 47))
        draft_call_adapter(0x8005BA64u, a0);
    else
    {
        camera_view.roll = (uint16)(0 - angles.z);
        draft_call_adapter(0x8005B76Cu, a0);
        w_u16(a0 + 40, angles.y);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8005BEEC(a0)));

    draft_scratch_release(native_stack_mark);
}

void draw_message_subjects(uint32 a0, MESSAGE_SUBJECT *a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 index;
    FUNCTION_MARKER(0x800338D8u, "1.EXE");
    while (a1)
    {
        index = (int8)draft_call_adapter(0x800334D4u, (uint32)a1->actor_id, (uint32)(int16)a2, (uint32)(int16)a3);
        if (index != -1)
        {
            draft_call_adapter(0x80041D90u, 0x800A6C94u, r_u32(0x800A6C70u + 12 * a0) & r_u32(0x8008B91Cu + 4 * (uint32)index));
            draft_call_adapter(0x80020AB4u, 0x800A6C94u, game_display.ordering + 716, 1u, 0u);
            draft_call_adapter(0x80020AB4u, 0x800A6CB4u, game_display.ordering + 720, 1u, 0u);
        }
        a1 = a1->next;
    }

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800660D0(const MAP_EFFECT *a0, uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 o, res, v;
    FUNCTION_MARKER(0x800660D0u, "1.EXE");
    o = create_model_actor(56u);
    w_u32(o + 20, a1 + (a0->position & 0xFFF));
    w_u32(o + 28, a2 + ((a0->position >> 12) & 0xFFF));
    w_u32(o + 24, 0 - (uint16)(a0->orientation));
    res = map_effect_model((uint8)(a0->links >> 24));
    w_u8(o + 14, r_u8(o + 14) | 2);
    w_u8(o + 34, 11);
    w_u32(o, 0x800661CCu);
    w_u16(o + 32, res);
    w_u8(o + 14, r_u8(o + 14) | 32);
    w_u32(o + 16, game_random());
    v = (uint32)make_yaw_rotation((a0->orientation >> 14) & 0xF80, o + 36);
    w_u8(o + 13, a3);
    return draft_scratch_result(native_stack_mark, (uint64)(v));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8003ADF4(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 v;
    FUNCTION_MARKER(0x8003ADF4u, "1.EXE");
    if (!a0)
    {
        draft_call_adapter(0x8005B668u);
        draft_call_adapter(0x8003AD54u);
        sub_8003ADE0();
        w_u16(0x800A7E7Au, 10000);
        camera_view.listener_yaw = r_u16(0x800A632Cu);
        draft_call_adapter(0x8005E258u, 1u);
        v = r_u32(0x800A9760u);
        if (v == 1)
        {
            draft_call_adapter(0x8005E258u, 0u);
            w_u32(0x800A9864u, v);
            w_u32(0x800A9868u, 0);
            w_u32(0x800A985Cu, 0);
            w_u32(0x800A9860u, 0);
            w_u32(0x800A5694u, v);
            w_u32(0x800A6450u, v);
            draft_call_adapter(0x80043BA0u);
        }
        else
        {
            w_u32(0x800A5694u, 0);
            w_u32(0x800A6450u, 0);
            sub_8006F790();
        }
        w_u32(0x800A6DF4u, 10);
        w_u32(0x800A9A48u, 10);
        sound_mix.music_active = 1;
        w_u32(0x800A9D5Cu, 0);
    }
    w_u32(0x800A6E64u, 0);
    w_u32(0x800A6DECu, 0);
    controller_set_previous(0xFFFF);
    sound_stop_all();
    sound_start_vehicle();
    v = (uint32)draft_call_adapter(0x8007FED0u, 1u);
    w_u32(0x800A6DF8u, 0);
    w_u32(0x800A6E0Cu, 0);
    w_u32(0x800A6E10u, 0);
    w_u32(0x800A84DCu, 0);
    w_u32(0x800A9344u, 0);
    return draft_scratch_result(native_stack_mark, (uint64)(v));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8004AA30(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 p = r_s16(a0 + 188), limit = r_s16(a0 + 192), i;
    ROAD_NODE *t;
    uint32 v;
    FUNCTION_MARKER(0x8004AA30u, "1.EXE");
    if (limit < p)
    {
        w_u8(a0 + 198, 11);
        w_u32(a0 + 144, 0);
        w_u16(a0 + 190, 0);
        w_u16(a0 + 188, 0);
        t = route_node((uint32)r_s16(a0 + 172));
        w_u32(a0 + 116, (t->position & 1023) << 9);
        t = route_node((uint32)r_s16(a0 + 172));
        v = t->position;
        w_u32(a0 + 124, ((v >> 10) & 1023) << 9);
        w_u32(a0 + 120, r_u32(a0 + 24));
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    }
    if (p < limit)
        w_u16(a0 + 190, p);
    i = r_s16(a0 + 190);
    if (i < 0)
        i = -i;
    v = r_u16(r_u32(a0 + 144) + 2 * (uint32)i);
    w_u16(a0 + 188, r_u16(a0 + 188) + 1);
    if ((int16)v == r_s16(r_u32(a0 + 144)))
    {
        i = r_s16(a0 + 190);
        if (i < 0)
            i = -i;
        if (i == r_s16(a0 + 192) - 1)
        {
            w_u16(a0 + 190, 0);
            w_u16(a0 + 188, 1);
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int16)v));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005B364(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    int32 d;
    FUNCTION_MARKER(0x8005B364u, "1.EXE");
    d = (int32)scaled_vector_length(r_u32(a0), r_u32(a0 + 8));
    if (d < 5)
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    if (d < 10)
        return draft_scratch_result(native_stack_mark, (uint64)(1));
    if (d < 24)
        return draft_scratch_result(native_stack_mark, (uint64)(2));
    if (d < 64)
        return draft_scratch_result(native_stack_mark, (uint64)(5));
    if (d < 256)
        return draft_scratch_result(native_stack_mark, (uint64)(10));
    if (d < 512)
        return draft_scratch_result(native_stack_mark, (uint64)(20));
    if (d < 1024)
        return draft_scratch_result(native_stack_mark, (uint64)(40));
    if (d < 4096)
        return draft_scratch_result(native_stack_mark, (uint64)(60));
    if (d < 8192)
        return draft_scratch_result(native_stack_mark, (uint64)(80));
    if (d < 16384)
        return draft_scratch_result(native_stack_mark, (uint64)(100));
    if (d <= 32767)
        return draft_scratch_result(native_stack_mark, (uint64)(150));
    if (d <= 65535)
        return draft_scratch_result(native_stack_mark, (uint64)(200));
    return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFF));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80058508(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7, uint32 a8, uint32 a9, uint32 a10, uint32 a11, uint32 a12)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80058508u, "1.EXE");
    // TODO Bind SDK polygon adapters using scalar arguments recovered from MIPS
    draft_call_adapter(0x80041C9Cu, 0x800A7108u, a2, (uint32)(int16)a3, (uint32)(int16)a4, (uint32)(uint16)a5, (uint32)(int16)a6, (uint32)(int16)a7, (uint32)(int16)a8, (uint32)(int16)a9);
    draft_call_adapter(0x80041DB4u, 0x800A7108u, a10, a11, 0u);
    sub_80041E1C(0x800A7108u, a0);
    draft_call_adapter(0x80041D90u, 0x800A7108u, a1);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80020764u, 0x800A7108u, game_display.ordering + 4 * a12, 1u, 0u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80067390(const MAP_EFFECT *a0, uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 o, res;
    FUNCTION_MARKER(0x80067390u, "1.EXE");
    o = create_model_actor(56u);
    w_u32(o + 20, a1 + (a0->position & 0xFFF));
    w_u32(o + 28, a2 + ((a0->position >> 12) & 0xFFF));
    w_u32(o + 24, 0 - (uint16)(a0->orientation));
    res = map_effect_model((uint8)(a0->links >> 24));
    w_u8(o + 14, r_u8(o + 14) | 2);
    w_u8(o + 34, 17);
    w_u32(o, 0x80067160u);
    w_u16(o + 32, res);
    w_u8(o + 14, r_u8(o + 14) | 32);
    w_u32(o + 16, game_random());
    make_yaw_rotation((a0->orientation >> 14) & 0xF80, o + 36);
    w_u8(o + 13, a3);
    w_u32(o + 8, 0xFFFFFFFF);
    return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFF));

    draft_scratch_release(native_stack_mark);
}
