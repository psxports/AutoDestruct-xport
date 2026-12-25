#include "mission.h"
#include "weapons.h"
#include "sound_voices.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "game_random.h"
#include "psx.h"
#include "xport.h"
#include "draft_adapters.h"
#include "native_call_dispatch.h"

extern void sub_80031F3C(uint32 bytes, uint32 cursor, uint32 value, uint32 count);
extern uint32 sub_80031FBC(uint32 bytes, uint32 cursor, uint32 count);
extern uint32 sub_80032024(uint32 bytes, uint32 index);
extern uint32 sub_80032050(uint32 bytes, uint32 value, uint32 index);
extern uint32 sub_80032094(uint32 bytes, uint32 cursor);
extern uint32 sub_80032138(uint32 bytes);

uint32 sub_80068CC8(uint32 object, uint32 model, uint32 lifetime)
{
    uint32 particle = create_model_actor(84u);
    uint32 z, flags, a, b, result;
    FUNCTION_MARKER(0x80068CC8u, "1.EXE");
    w_u8(particle + 34u, 11u);
    w_u32(particle + 20u, r_u32(object + 20u));
    w_u32(particle + 24u, r_u32(object + 24u));
    z = r_u32(object + 28u);
    flags = r_u8(particle + 14u);
    w_u16(particle + 32u, model);
    w_u8(particle + 14u, flags | 2u);
    w_u32(particle + 28u, z);
    make_yaw_rotation(r_u32(object + 24u), particle + 36u);
    flags = r_u8(particle + 14u);
    w_u32(particle, 0x80068DD8u);
    w_u8(particle + 14u, flags | 32u);
    a = r_u32(object + 60u);
    b = r_u32(object + 64u);
    w_u32(particle + 60u, a);
    w_u32(particle + 64u, b);
    a = r_u32(object + 68u);
    b = r_u32(object + 72u);
    w_u32(particle + 68u, a);
    w_u32(particle + 72u, b);
    w_u16(particle + 76u, (game_random() & 127u) - 63u);
    w_u16(particle + 78u, (game_random() & 15u) - 7u);
    w_u16(particle + 80u, lifetime);
    w_u16(particle + 66u, 0u - ((game_random() & 31u) + 20u));
    result = game_random();
    w_u16(particle + 74u, result);
    return result;
}

uint32 sub_80068C74(uint32 object)
{
    uint32 result = 0u;
    FUNCTION_MARKER(0x80068C74u, "1.EXE");
    for (uint32 index = 0u; index < 10u; ++index)
        result = sub_80068CC8(object, (uint32)(sint32)(sint16)scene_model_id(174), 10u);
    return result;
}

uint32 sub_80068BF0(uint32 object)
{
    uint32 result = 0u;
    FUNCTION_MARKER(0x80068BF0u, "1.EXE");
    for (uint32 index = 0u; index < 10u; ++index)
        result = sub_80068CC8(object, (uint32)(sint32)(sint16)scene_model_id(180), 5u);
    return result;
}

uint32 sub_80032388(uint32 password)
{
    uint32 mark = draft_scratch_mark();
    uint32 packed = draft_scratch_adapter(24u), cursor = packed + 8u, shuffled = packed + 16u;
    uint32 result = 0xFFFFFFFFu, checksum, mission, score, secondary, mode, first, lives;
    FUNCTION_MARKER(0x80032388u, "1.EXE");
    for (uint32 i = 0u; i < 6u; ++i)
        w_u8(packed + i, 0u);
    w_u32(cursor, 0u);
    for (uint32 i = 0u; i < 9u; ++i)
    {
        uint32 value = r_u8(password + i), code;
        for (code = 0u; code < 32u; ++code)
            if (value == r_u8(0x800A5B78u + code))
                break;
        sub_80031F3C(packed, cursor, code, 5u);
    }
    sub_80032138(packed);
    for (uint32 i = 0u; i < 45u; ++i)
        sub_80032050(shuffled, sub_80032024(packed, r_u8(0x8008B88Cu + i)), i);
    for (uint32 i = 0u; i < 6u; ++i)
        w_u8(packed + i, r_u8(shuffled + i));
    checksum = sub_80031FBC(packed, cursor, 12u);
    if (checksum == sub_80032094(packed, cursor))
    {
        mission = sub_80031FBC(packed, cursor, 6u);
        score = sub_80031FBC(packed, cursor, 17u);
        secondary = sub_80031FBC(packed, cursor, 2u);
        mode = sub_80031FBC(packed, cursor, 3u);
        first = sub_80031FBC(packed, cursor, 2u);
        lives = sub_80031FBC(packed, cursor, 3u);
        if (mission && mission < 26u && score <= 99999u)
        {
            controller_restore_layout(mode);
            w_u32(0x800A854Cu, mission);
            equip_tires((uint32)(sint32)(sint16)first);
            equip_engine((uint32)(sint32)(sint16)secondary);
            player_credits = score;
            w_u32(0x800A84A0u, lives);
            equip_armor(255u);
            result = 0u;
        }
    }
    draft_scratch_release(mark);
    return result;
}
