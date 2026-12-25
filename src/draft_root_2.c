#include "camera_view.h"
#include "scene_models.h"
#include "game_time.h"
#include "draft_signatures.h"

void sub_8007040C(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8007040Cu, "1.EXE");
    w_u32(0x800A646Cu, 0u);
    w_u32(0x800A6454u, 0u);
    w_u32(0x800A8B30u, 0u);
    w_u32(0x800A6468u, 0u);

    draft_scratch_release(native_stack_mark);
}
