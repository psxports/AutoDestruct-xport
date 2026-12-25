#include "sinking.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "map_objects.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_window.h"
#include "game_random.h"
#include "game_time.h"
#include "psx.h"
#include "xport.h"
#include "draft_adapters.h"
#include "native_call_dispatch.h"

uint32 sub_800666E8(uint32 object)
{
    uint32 mark = draft_scratch_mark();
    uint32 temporary, step = frame_ticks;
    uint32 pitch_delta, yaw_delta, pitch, yaw, velocity, x, y, z, dz;
    uint32 result = 6u;
    sint32 ground;
    FUNCTION_MARKER(0x800666E8u, "1.EXE");
    pitch_delta = (uint32)(sint32)(sint16)r_u16(object + 70u) * step;
    yaw_delta = (uint32)(sint32)(sint16)r_u16(object + 72u) * step;
    velocity = r_u16(object + 68u);
    pitch = r_u16(object + 60u);
    w_u16(object + 68u, velocity - 3u * step);
    yaw = r_u16(object + 62u);
    w_u16(object + 60u, pitch + pitch_delta);
    w_u16(object + 62u, yaw - yaw_delta);
    make_pitch_yaw_rotation(r_u16(object + 60), r_u16(object + 62), object + 36);
    x = (uint32)(sint32)(sint16)r_u16(object + 66u);
    x += r_u32(object + 20u);
    z = r_u32(object + 28u);
    velocity = (uint32)(sint32)(sint16)r_u16(object + 68u);
    dz = (uint32)(sint32)(sint16)r_u16(object + 74u);
    w_u32(object + 20u, x);
    y = r_u32(object + 24u) - velocity;
    w_u32(object + 28u, z + dz);
    w_u32(object + 24u, y);
    temporary = draft_scratch_adapter(16u);
    ground = (sint16)(0u - terrain_height(object + 20u, temporary, temporary + 8u, NULL));
    if (ground < (sint32)r_u32(object + 24u))
    {
        if ((sint16)r_u16(temporary + 8u) == 6)
        {
            start_sinking(object, 3u);
            result = deactivate_actor(object);
        }
        else
        {
            uint32 model;
            x = r_u16(object + 66u);
            z = r_u16(object + 74u);
            w_u32(object + 24u, (uint32)ground);
            w_u16(object + 66u, (uint32)((sint32)(sint16)x >> 1));
            pitch = r_u16(object + 70u);
            w_u16(object + 74u, (uint32)((sint32)(sint16)z >> 1));
            yaw = r_u16(object + 72u);
            w_u16(object + 70u, (uint32)((sint32)(sint16)pitch >> 1));
            velocity = (uint32)(sint32)(sint16)r_u16(object + 68u);
            w_u16(object + 72u, (uint32)((sint32)(sint16)yaw >> 1));
            w_u16(object + 68u, (uint32)((sint32)(0u - velocity) >> 1));
            sound_play(8u, 2048u, 0u, object + 20u);
            step = frame_ticks;
            velocity = (uint32)(sint32)(sint16)r_u16(object + 68u);
            model = (uint32)(sint32)(sint16)scene_model_id(38);
            if ((sint32)velocity < (sint32)(step << 1))
            {
                emit_bouncing_debris(object + 20u, 0u, 0u, model, 128u, 0x1C000u, 15u);
                emit_trailing_sparks(object, 0u, 128u, 0x18000u, 9u);
                sound_play(61u, 2048u, 255u, object + 20u);
                sound_play(13u, 2048u, 255u, object + 20u);
                start_repeated_explosions(object);
                result = deactivate_actor(object);
            }
            else
            {
                result = emit_bouncing_debris(object + 20u, 0u, 0u, model, 96u, 0x14CCCu, 3u);
            }
        }
    }
    draft_scratch_release(mark);
    return result;
}
