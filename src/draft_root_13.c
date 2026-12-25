#include "weapons.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_random.h"
#include "game_display.h"
#include "game_time.h"
#include "draft_signatures.h"

uint32 sub_8006F738(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value, flags;
    FUNCTION_MARKER(0x8006F738u, "1.EXE");
    w_u16(0x80091906u, r_u16(0x800A854Cu));
    w_u16(0x80091E26u, (uint16)equipped_engine());
    value = equipped_tires();
    flags = (player_armor >> 8);
    w_u16(0x80091E36u, (uint16)value);
    w_u16(0x80091E46u, (uint16)flags);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80067160(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 angle, value;
    FUNCTION_MARKER(0x80067160u, "1.EXE");
    if (map_objects.number != 4u)
    {
        if (r_u8(a0 + 14u) & 1u)
            sound_start_loop(a0, &a0->voice, 1024u, 46u);
        else
            sound_stop_loop(&a0->voice);
    }
    angle = (uint32)r_s8(a0 + 13u) * frame_ticks + r_u32(a0 + 16u);
    value = (uint32)make_yaw_rotation(angle, a0 + 36u);
    w_u32(a0 + 16u, angle);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80035FD8(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value, index, attributes;
    FUNCTION_MARKER(0x80035FD8u, "1.EXE");
    value = (uint32)draft_call_adapter(0x80089118u);
    if (value)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    for (index = 0u; index < 24u; ++index)
    {
        sound_reverb_set(index, 1);
        SpuSetReverbVoice(1, 1u << index);
    }
    value = (uint16)sound_mix.reverb_depth;
    w_u32(0x800A8204u, 31u);
    w_u32(0x800A8208u, 4u);
    w_u32(0x800A8210u, 40u);
    w_u32(0x800A8214u, 100u);
    w_u16(0x800A820Cu, (uint16)value);
    w_u16(0x800A820Eu, (uint16)value);
    draft_call_adapter(0x80086F78u, 0x800A8204u);
    draft_call_adapter(0x80089138u, 0x800A8204u);
    draft_call_adapter(0x80089238u, 1u);
    attributes = draft_scratch_adapter(40u);
    w_u32(attributes, 256u);
    w_u32(attributes + 20u, sound_mix.music_active != 0);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8008757Cu, attributes)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80037490(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x80037490u, "1.EXE");
    value = (uint32)draft_call_adapter(0x8007B368u, 9u, 0u, 0u);
    w_u32(0x800A7BE0u, value);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8007044C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8007044Cu, "1.EXE");
    w_u32(0x800A6464u, 1u);
    sub_80070428();
    sub_8006F738();
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8006F7A8()));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80058430(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7, uint32 a8, uint32 a9, uint32 a10, uint32 a11)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80058430u, "1.EXE");
    draft_call_adapter(0x80041C9Cu, 0x800A7108u, a1, (uint32)(sint16)a2, (uint32)(sint16)a3, (uint32)(uint16)a4, (uint32)(sint16)a5, (uint32)(sint16)a6, (uint32)(sint16)a7, (uint32)(sint16)a8);
    draft_call_adapter(0x80041DB4u, 0x800A7108u, a9, a10, 0u);
    draft_call_adapter(0x80041D90u, 0x800A7108u, a0);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80020AB4u, 0x800A7108u, game_display.ordering + a11 * 4u, 1u, 0u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80067140(const MAP_EFFECT *a0, uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80067140u, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)(sub_80067390(a0, a1, a2, 20u)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8003ACE4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8003ACE4u, "1.EXE");
    if (!r_u32(0x800A6DE8u))
    {
        quick_fade_out();
        w_u32(0x800A6DE8u, 1u);
        w_u32(0x800A6E04u, 1u);
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    }
    if (r_u32(0x800A6E04u) != 1u || !screen_fade.complete)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    w_u32(0x800A6E48u, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8006706C(uint32 a0, uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8006706Cu, "1.EXE");
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(a1 <= 3u ? 8u : 53u, 2048u, 0u, a0)));

    draft_scratch_release(native_stack_mark);
}
