#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "native_call_dispatch.h"

uint32 sub_800689DC(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    uint32 object, index, flags, model, result;
    FUNCTION_MARKER(0x800689DC, "1.EXE");
    object = create_model_actor(56);
    w_u32(object + 20, base_x + (record->position & 0xFFF));
    w_u32(object + 28, base_z + ((record->position >> 12) & 0xFFF));
    w_u32(object + 24, 0 - (uint32)(uint16)(record->orientation));
    index = (uint8)(record->links >> 24);
    flags = r_u8(object + 14);
    model = map_effect_model(index);
    w_u8(object + 14, flags | 2);
    flags = r_u8(object + 14);
    w_u8(object + 34, 17);
    w_u32(object, 0x80068AD0);
    w_u16(object + 32, model);
    w_u8(object + 14, flags | 0x20);
    w_u32(object + 16, game_random() & 0x7FF);
    result = make_yaw_rotation((record->orientation >> 14) & 0xF80, object + 36);
    w_u32(object + 8, map_effect_id(record));
    return result;
}

uint32 sub_80068AD0(uint32 object)
{
    uint32 record, phase, packed, tick, result;
    FUNCTION_MARKER(0x80068AD0, "1.EXE");
    record = r_u32(object + 8);
    phase = r_u32(object + 16);
    packed = map_effect(record)->orientation;
    tick = frame_ticks;
    uint32 yaw = (packed >> 21) & 31;
    uint32 pitch = (uint32)((sint32)game_cosine[phase & 0xFFF] >> 4);
    result = make_pitch_yaw_rotation(pitch, yaw, object + 36);
    w_u32(object + 16, phase + ((tick << 3) & 0xFFF));
    return result;
}

uint32 sub_8006909C(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    const COLLISION_SHAPE *models;
    uint32 object, index, flags, model, packed, x, y, z, result;
    FUNCTION_MARKER(0x8006909C, "1.EXE");
    object = create_model_actor(88);
    w_u32(object + 20, base_x + (record->position & 0xFFF));
    w_u32(object + 28, base_z + ((record->position >> 12) & 0xFFF));
    w_u32(object + 24, 0 - (uint32)(uint16)(record->orientation));
    index = (uint8)(record->links >> 24);
    flags = r_u8(object + 14);
    model = map_effect_model(index);
    w_u8(object + 14, flags | 2);
    flags = r_u8(object + 14);
    w_u8(object + 34, 8);
    w_u32(object, 0x8006922C);
    w_u16(object + 32, model);
    w_u8(object + 14, flags | 0x20);
    make_yaw_rotation((record->orientation >> 14) & 0xF80, object + 36);
    x = r_u32(object + 20);
    z = r_u32(object + 28);
    w_u32(object + 8, map_effect_id(record));
    w_u32(object + 16, 0x800910B4);
    w_u16(object + 60, 0);
    w_u16(object + 54, (uint32)((sint32)x >> 12) + 80 * (uint32)((sint32)z >> 12));
    packed = record->orientation;
    x = r_u32(object + 20);
    y = r_u32(object + 24);
    w_u16(object + 64, 0);
    w_u32(object + 80, y);
    model = r_u16(object + 32);
    w_u32(object + 76, x);
    w_u16(object + 62, (packed >> 14) & 0xF80);
    index = collision_shape_id(model);
    models = collision_shape(index);
    z = r_u32(object + 28);
    result = (uint16)models->height;
    w_u16(object + 56, 0);
    result = (uint32)((sint32)(result << 16) >> 17);
    w_u32(object + 84, z - 30 + result);
    return result;
}

uint32 sub_8006922C(uint32 object)
{
    FUNCTION_MARKER(0x8006922C, "1.EXE");
    if (r_u16(object + 56))
    {
        w_u32(object, 0x800692B0);
        w_u16(object + 58, 1);
        w_u16(object + 56, 0);
        sound_play(48, 2048, 128, object + 20);
    }
    return queue_actor_contact(object, 1, 7, 0, object->draw.position);
}

uint32 sub_800692B0(uint32 object)
{
    uint32 model, index, height, phase;
    ACTOR *player;
    FUNCTION_MARKER(0x800692B0, "1.EXE");
    if (r_u16(object + 56))
    {
        w_u16(object + 58, 1);
        w_u16(object + 56, 0);
        sound_play(48, 2048, 128, object + 20);
    }
    model = r_u16(object + 32);
    index = collision_shape_id(model);
    height = (uint16)collision_shape(index)->height;
    height = (uint32)((sint32)(height << 16) >> 17);
    SHORT_POINT offset = {{0, 0, (sint16)(30 - height), 0}};
    make_pitch_yaw_rotation(r_u16(object + 60), r_u16(object + 62), object + 36);
    transform_short_point(object + 36, object + 76, &offset, object + 20);
    if (r_s16(object + 58) == 1)
    {
        phase = r_u16(object + 60) - 20 * frame_ticks;
        w_u16(object + 60, phase);
        if ((sint16)phase < -1024)
        {
            w_u16(object + 60, 0xFC00);
            player = scene_actors.camera_target;
            phase = vector_length(r_u32(object + 20) - player->draw.position[0], r_u32(object + 28) - player->draw.position[2]);
            if ((sint32)phase >= 1001)
                w_u16(object + 58, 2);
        }
    }
    else
    {
        phase = r_u16(object + 60) + 20 * frame_ticks;
        w_u16(object + 60, phase);
        if ((sint16)phase > 0)
        {
            w_u16(object + 60, 0);
            w_u32(object, 0x8006922C);
            w_u16(object + 58, 0);
        }
    }
    return queue_actor_contact(object, 1, 7, 0, object->draw.position);
}

uint32 sub_8006946C(const MAP_EFFECT *record, uint32 base_x, uint32 base_z)
{
    uint32 object, index, flags, model, x, z;
    FUNCTION_MARKER(0x8006946C, "1.EXE");
    object = create_model_actor(84);
    w_u32(object + 20, base_x + (record->position & 0xFFF));
    w_u32(object + 28, base_z + ((record->position >> 12) & 0xFFF));
    w_u32(object + 24, 0 - (uint32)(uint16)(record->orientation));
    index = (uint8)(record->links >> 24);
    flags = r_u8(object + 14);
    model = map_effect_model(index);
    w_u8(object + 14, flags | 2);
    flags = r_u8(object + 14);
    w_u8(object + 34, 17);
    w_u32(object, 0x800695C0);
    w_u16(object + 32, model);
    w_u8(object + 14, flags | 0x20);
    make_yaw_rotation((record->orientation >> 14) & 0xF80, object + 36);
    x = r_u32(object + 20);
    z = r_u32(object + 28);
    w_u32(object + 8, map_effect_id(record));
    w_u32(object + 16, 0x800910B4);
    w_u16(object + 54, (uint32)((sint32)x >> 12) + 80 * (uint32)((sint32)z >> 12));
    w_u16(object + 62, (record->orientation >> 14) & 0xF80);
    w_u16(object + 76, game_random());
    w_u16(object + 78, 0xFFFF);
    w_u16(object + 80, 3);
    w_u16(object + 56, 0);
    w_u8(object + 13, 0);
    w_u16(object + 82, 40);
    return 40;
}

uint32 sub_800695C0(uint32 object)
{
    uint32 length, remaining, phase, mode, sine, cosine, x, z;
    FUNCTION_MARKER(0x800695C0, "1.EXE");
    if (map_objects.number != 3)
    {
        if (r_u8(object + 14) & 1)
            sound_start_loop(object, &object->voice, 1024, 69);
        else
            sound_stop_loop(&object->voice);
    }
    if (r_u8(object + 12) < 4)
        return 1;
    if (r_u16(object + 56))
    {
        length = vector_length((uint32)r_s16(object + 68), (uint32)r_s16(object + 72));
        remaining = r_u16(object + 80) - 1;
        mode = (sint32)length > r_s16(object + 82);
        w_u16(object + 80, remaining);
        if (mode && !(uint16)remaining)
        {
            start_sinking(object, 4);
            disable_map_effect(r_u32(object + 8));
            return deactivate_actor(object);
        }
        w_u16(object + 56, 0);
    }
    else
        queue_actor_contact(object, 1, 7, 0, object->draw.position);
    phase = r_u16(object + 76) + (frame_ticks << 4);
    mode = map_objects.number;
    w_u16(object + 76, phase);
    sine = (uint32)(game_sine[phase & 0xFFF] >> 6);
    phase = r_u16(object + 76);
    cosine = (uint32)(game_cosine[phase & 0xFFF] >> 7);
    x = mode == 1 ? cosine : sine;
    z = mode == 1 ? sine : cosine;
    return (uint32)make_scene_rotation(x, (uint32)r_s16(object + 62), z, object + 36);
}
