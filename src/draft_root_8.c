#include "sound_voices.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "game_random.h"
#include "game_time.h"
#include "draft_signatures.h"

uint32 sub_800702D4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 selection, item, pointer;
    FUNCTION_MARKER(0x800702D4u, "1.EXE");
    sub_8006F6E8(r_u32(0x800A645Cu));
    sub_8006F6E8(r_u32(0x800A6460u));
    selection = r_u32(0x800A645Cu);
    item = r_u32(0x800A6460u);
    w_u32(0x800A6460u, 0u);
    pointer = r_u32(0x80091EE0u + selection * 12u);
    item = (uint32)r_s16(pointer + item * 16u + 14u);
    w_u32(0x800A6468u, 1u);
    w_u32(0x800A645Cu, item);
    // TODO Existing audio-call ABI adapter
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(30u, 2048u, 255u, NULL)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80070FFC(uint32 a0)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x80070FFCu, "1.EXE");
    // TODO Logical input represents the original incoming V1 carrier
    if (a0 != 1u && a0 != 5u)
        return draft_scratch_result(native_stack_mark, (uint64)(5u));
    value = r_u32(0x800A75C0u);
    if (value)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    value = (uint32)draft_call_adapter(0x80037490u);
    w_u32(0x800A75C0u, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800703B4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 value;
    FUNCTION_MARKER(0x800703B4u, "1.EXE");
    value = r_u32(0x800A646Cu);
    if (value == 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(value));
    w_u32(0x800A6460u, sub_8006F710());
    w_u32(0x800A645Cu, sub_8006F710());
    w_u32(0x800A6468u, 1u);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_play(30u, 2048u, 255u, NULL)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_800540E0(uint32 a0, uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 pointer, value;
    FUNCTION_MARKER(0x800540E0u, "1.EXE");
    pointer = r_u32(a0 + 60u);
    w_u32(a0, 0x800538ECu);
    value = 0x80090B1Cu;
    w_u32(a0 + 16u, value);
    w_u16(a0 + 56u, (uint16)a1);
    if (pointer)
    {
        value = game_random() & 31u;
        pointer = r_u32(a0 + 60u);
        w_u32(pointer + 88u, value);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(value));

    draft_scratch_release(native_stack_mark);
}
