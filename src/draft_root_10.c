#include "sound_voices.h"
#include "sound_bank.h"
#include "camera_view.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_time.h"
#include "draft_signatures.h"

uint32 sub_80034820(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80034820u, "1.EXE");
    // TODO Inputs retain the original arguments passed through to the camera callee
    if (r_u32(0x800A7E50u))
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005CBC8u, a0, a1)));
    sub_8005CBE8(a0, a1);
    w_u32(0x800A7E50u, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005CBE8(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8005CBE8u, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8005CB04(a0, a1, 0xFFFFFFFFu)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005E114(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x8005E114u, "1.EXE");
    if ((sint32)a0 <= 0)
        a0 = 1u;
    if ((sint32)a0 >= 4)
        a0 = 3u;
    sub_8005E258(a0);
    value = camera_view.listener_yaw;
    w_u16(0x800A7ECCu, 0u);
    w_u16(0x800A7E7Au, (uint16)a1);
    w_u16(0x800A7ECAu, (uint16)value);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005D5A8(uint32 a0, uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x8005D5A8u, "1.EXE");
    w_u16(a0 + 118u, (uint16)(r_u16(a0 + 118u) + frame_ticks * 3u));
    value = sub_8005D5E8(a0, a1, a2, a3);
    camera_view.override_yaw = 0;
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80033724(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80033724u, "1.EXE");
    w_u32(0x800A6C74u + a0 * 12u, 0x10101u);
    return draft_scratch_result(native_stack_mark, (uint64)(sub_80033764(a0, a1)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80033120(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80033120u, "1.EXE");
    w_u32(0x800A5C08u, 0u);
    w_u32(0x800A5C0Cu, 0u);
    while (sub_80036FE4())
    {
    }
    sub_80037320();
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80036FE4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 first, second, third, fourth, attributes, value, flags;
    FUNCTION_MARKER(0x80036FE4u, "1.EXE");
    if (r_u32(0x800A5C60u))
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    first = r_u32(0x800A9308u);
    second = r_u32(0x800A7EE0u);
    third = r_u32(0x800A7FA8u);
    fourth = sound_mix.music;
    w_u32(0x800A5C30u, first);
    w_u32(0x800A5C34u, second);
    w_u32(0x800A5C38u, third);
    sound_mix.saved_music = (uint32)(fourth);
    sound_set_cd_volume(0u);
    // TODO Addressable SDK attributes preserve the unspecified fields
    attributes = draft_scratch_adapter(40u);
    w_u32(attributes, 256u);
    w_u32(attributes + 20u, 0u);
    draft_call_adapter(0x8008757Cu, attributes);
    flags = r_u8(0x800A9A40u);
    value = r_u8(0x800A9A41u);
    w_u8(0x800A9678u, (uint8)flags);
    w_u8(0x800A9679u, (uint8)value);
    value = (uint32)draft_call_adapter(0x8007B4A0u, 9u, 0u);
    if (value != 1u)
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    w_u32(0x800A5C60u, 1u);
    w_u32(0x800A966Cu, 60u);
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8003315C(uint32 track)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x8003315Cu, "1.EXE");
    value = r_u32(0x800A8B30u);
    w_u32(0x800A7BE0u, 0u);
    if (!value && (sint32)r_u32(0x800A5C08u) < 5 && !r_u32(0x800A5C0Cu))
    {
        value = (uint32)draft_call_adapter(0x8003732Cu, track, r_u32(0x800A5C08u));
        w_u32(0x800A7BE0u, value);
        if (value != 0xFFFFFFFFu)
            w_u32(0x800A5C08u, r_u32(0x800A5C08u) + 1u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(r_u32(0x800A7BE0u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800442AC(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800442ACu, "1.EXE");
    // TODO Full MIPS supplies the three real stack arguments missing from pseudocode
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8004328Cu, r_u32(0x800A5F68u), 0x54000040u, a0 & 255u, 0x808080u, (uint32)-148, a1 + 16u, 150u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80034C88(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80034C88u, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)(sub_80033400()));

    draft_scratch_release(native_stack_mark);
}
