#include "mission.h"
#include "sinking.h"
#include "sound_voices.h"
#include "camera_view.h"
#include "object_heap.h"
#include "game_display.h"
#include "native_call_dispatch.h"

uint32 prepare_message_text(MESSAGE_ENTRY *selection)
{
    FUNCTION_MARKER(0x80033418u, "1.EXE");
    if (r_u32(0x800A902Cu) != 1u)
        return 1u;
    w_u32(0x800A902Cu, 1u);
    w_u32(0x800A7FB8u, 1u);
    MISSION_MESSAGE *entry = mission_message(selection->id);
    w_u16(0x800A9744u, 0u);
    uint32 result = sub_80077AC0(entry->text, 1u, 1u, 287u);
    w_u32(0x800A6C90u, result);
    return result;
}

uint32 sub_80053890(uint32 object, uint32 allocation)
{
    FUNCTION_MARKER(0x80053890u, "1.EXE");
    defer_object_free(allocation);
    w_u32(object + 60u, 0u);
    start_sinking(object, 2u);
    return sub_80056364(object);
}

uint32 sub_8003AC24(void)
{
    FUNCTION_MARKER(0x8003AC24u, "1.EXE");
    if (!r_u32(0x800A6DE8u))
    {
        quick_fade_out();
        w_u32(0x800A6DE8u, 1u);
        w_u32(0x800A6E08u, 1u);
        return 0u;
    }
    if (r_u32(0x800A6E08u) == 1u)
        return 0u - (screen_fade.complete != 0u);
    return 0u;
}

uint32 sub_8003AC84(void)
{
    FUNCTION_MARKER(0x8003AC84u, "1.EXE");
    if (!r_u32(0x800A6DE8u))
    {
        quick_fade_out();
        w_u32(0x800A6DE8u, 1u);
        w_u32(0x800A6E08u, 1u);
        return 0u;
    }
    if (r_u32(0x800A6E08u) == 1u)
        return 0u - (screen_fade.complete != 0u);
    return 0u;
}

uint32 sub_80070484(void)
{
    FUNCTION_MARKER(0x80070484u, "1.EXE");
    w_u32(0x800A6464u, 5u);
    sub_80070428();
    return sub_8006F7A8();
}
