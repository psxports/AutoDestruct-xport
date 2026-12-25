#include "mission.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "map_objects.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "segment_collision.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "native_call_dispatch.h"

uint32 sub_80068DD8(uint32 object)
{
    uint32 mark = draft_scratch_mark();
    uint32 previous = draft_scratch_adapter(12);
    uint32 tick, result, turn_x, turn_y;
    sint32 speed;
    FUNCTION_MARKER(0x80068DD8, "1.EXE");
    w_u32(previous, r_u32(object + 20));
    w_u32(previous + 4, r_u32(object + 24));
    w_u32(previous + 8, r_u32(object + 28));
    speed = r_s16(object + 66);
    tick = frame_ticks;
    if (speed <= 0)
    {
        uint32 next_speed = r_u16(object + 66) + tick;
        w_u32(object + 24, r_u32(object + 24) + (uint32)speed);
        w_u16(object + 66, next_speed);
    }
    else
    {
        uint32 heading = r_u16(object + 74) & 0xFFF;
        uint32 component, z;
        w_u32(object + 24, r_u32(object + 24) + 2 * tick);
        component = (uint32)((r_s16(object + 80) * game_cosine[heading]) >> 12);
        w_u16(object + 72, component);
        heading = r_u16(object + 74) & 0xFFF;
        component = (uint32)(r_s16(object + 80) * game_sine[heading]);
        z = r_u32(object + 28);
        result = (uint32)r_s16(object + 72);
        w_u16(object + 74, r_u16(object + 74) + 20 * tick);
        result += z;
        z = result + (uint32)r_s16(object + 72);
        w_u32(object + 28, result);
        w_u32(object + 28, z);
        z = r_u32(object + 20);
        component = (uint32)((sint32)component >> 12);
        w_u16(object + 68, component);
        w_u32(object + 20, z + (uint32)(sint32)(sint16)component);
        if ((uint16)resolve_ground_contact(previous, object + 20))
            deactivate_actor(object);
    }
    turn_x = (uint32)r_s16(object + 78) * tick;
    turn_y = (uint32)r_s16(object + 76) * tick;
    w_u16(object + 60, r_u16(object + 60) + turn_x);
    w_u16(object + 62, r_u16(object + 62) + turn_y);
    result = make_pitch_yaw_rotation(r_u16(object + 60), r_u16(object + 62), object + 36);
    draft_scratch_release(mark);
    return result;
}
