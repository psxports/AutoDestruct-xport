#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "game_random.h"
#include "psx.h"
#include "xport.h"
#include "draft_adapters.h"
#include "native_call_dispatch.h"

uint32 sub_800665E0(uint32 object, uint32 vector)
{
    uint32 particle, result, flags;
    FUNCTION_MARKER(0x800665E0u, "1.EXE");
    particle = create_model_actor(76u);
    for (uint32 offset = 20u; offset < 52u; offset += 16u)
    {
        uint32 a = r_u32(object + offset);
        uint32 b = r_u32(object + offset + 4u);
        uint32 c = r_u32(object + offset + 8u);
        uint32 d = r_u32(object + offset + 12u);
        w_u32(particle + offset, a);
        w_u32(particle + offset + 4u, b);
        w_u32(particle + offset + 8u, c);
        w_u32(particle + offset + 12u, d);
    }
    w_u32(particle + 52u, r_u32(object + 52u));
    w_u32(particle, 0x800666E8u);
    w_u8(particle + 34u, 11u);
    flags = r_u8(object + 14u);
    w_u32(particle + 8u, 0u);
    w_u8(particle + 14u, flags & 0xF7u);
    w_u16(particle + 60u, r_u16(vector));
    w_u16(particle + 62u, r_u16(vector + 2u));
    w_u16(particle + 64u, r_u16(vector + 4u));
    w_u16(particle + 66u, (game_random() & 63u) + 0xFFE1u);
    w_u16(particle + 68u, 128u);
    w_u16(particle + 70u, 30u);
    w_u16(particle + 72u, 20u);
    result = (game_random() & 63u) + 0xFFE1u;
    w_u16(particle + 74u, result);
    return result;
}
