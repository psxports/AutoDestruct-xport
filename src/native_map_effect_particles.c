#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "game_random.h"
#include "game_time.h"
#include "native_call_dispatch.h"

void sub_80067B0C(uint32 object)
{
    uint32 mark, scratch, owner, phase, offset;
    FUNCTION_MARKER(0x80067B0C, "1.EXE");
    mark = draft_scratch_mark();
    scratch = draft_scratch_adapter(36);
    phase = (uint32)r_s8(object + 13) * frame_ticks;
    owner = r_u32(object + 8);
    phase += r_u16(object + 16);
    w_u16(object + 16, phase);
    make_yaw_rotation((uint32)(sint32)(sint16)phase, scratch);
    compose_rotation(owner + 36, scratch, object + 36);
    offset = (uint32)r_s16(object + 18);
    w_u32(scratch + 28, 0xFFFFFFB0);
    w_u32(scratch + 32, 0);
    w_u32(scratch + 24, offset);
    transform_world_point(owner + 36, owner + 20, scratch + 24, object + 20);
    draft_scratch_release(mark);
}

uint32 sub_80067950(uint32 owner, uint32 yaw, uint32 speed, uint32 phase, uint32 offset, uint32 model)
{
    uint32 object, flags, radius;
    FUNCTION_MARKER(0x80067950, "1.EXE");
    object = create_child_model(56, owner);
    w_u8(object + 34, 8);
    flags = r_u8(object + 14);
    w_u32(object, 0x80067B0C);
    w_u16(object + 16, phase);
    w_u16(object + 32, model);
    w_u8(object + 14, flags | 2);
    radius = r_u16(offset);
    w_u8(object + 13, speed);
    w_u16(object + 18, radius);
    transform_world_point(owner + 36, owner + 20, offset, object + 20);
    return make_yaw_rotation(yaw, object + 36);
}

uint32 sub_80067A94(uint32 owner, uint32 yaw)
{
    uint32 mark, offset, model, phase, result;
    FUNCTION_MARKER(0x80067A94, "1.EXE");
    model = (uint32)scene_model_id(181);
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
