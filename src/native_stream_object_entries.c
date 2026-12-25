#include "scene_models.h"
#include "scene_actors.h"
#include "game_random.h"
#include "game_time.h"
#include "native_call_dispatch.h"

uint32 sub_80067A1C(uint32 owner, uint32 yaw)
{
    uint32 model, mark, offset, phase, result;
    FUNCTION_MARKER(0x80067A1C, "1.EXE");
    model = (uint32)scene_model_id(182);
    mark = draft_scratch_mark();
    offset = draft_scratch_adapter(12);
    w_u32(offset, 0);
    w_u32(offset + 4, 0xFFFFFFB0);
    w_u32(offset + 8, 0);
    phase = game_random() & 0xFFF;
    result = sub_80067950(owner, yaw, 32, phase, offset, model);
    draft_scratch_release(mark);
    return result;
}
