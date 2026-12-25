#include "mission.h"
#include "camera_view.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_actors.h"
#include "object_heap.h"
#include "map_objects.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"

uint32 sub_800452B8(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x800452B8u, "1.EXE");
    // TODO Bind the original length helper
    return draft_scratch_result(native_stack_mark, (uint64)(vector_length(r_u32(a1 + 100u), r_u32(a1 + 104u)) << 8));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8004530C(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8004530Cu, "1.EXE");
    uint32 result = (uint32)vector_bearing(r_u32(a1 + 100u), r_u32(a1 + 104u));
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)(sint32)(sint16)(uint16)result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005C8A4(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8005C8A4u, "1.EXE");
    uint32 temporary = draft_scratch_adapter(16u);
    w_u32(temporary, r_u32(a2));
    w_u32(temporary + 4u, r_u32(a2 + 4u));
    w_u32(temporary + 8u, r_u32(a2 + 8u));
    // TODO Bind the original position helper
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005C5A4u, a1, temporary, a3)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8005D5E8(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8005D5E8u, "1.EXE");
    if (a3 != 0u)
        sub_8005C8A4(a1, a2, (uint32)(sint32)(sint16)r_u16(a1 + 40u));
    if (r_u8(a1 + 46u) != 0u)
    {
        w_u8(a1 + 46u, 0u);
        draft_call_adapter(0x8005C560u, a1);
    }
    uint32 settled = (uint32)draft_call_adapter(0x8005C270u, a1 + 12u, a1 + 28u, (uint32)(sint32)(sint16)r_u16(a1 + 38u));
    if (settled != 0u && r_u32(a1) == camera_view.pos[0] && r_u32(a1 + 4u) == camera_view.pos[1] && r_u32(a1 + 8u) == camera_view.pos[2])
    {
        uint32 flag = r_u8(a1 + 47u);
        w_u8(a1 + 44u, (uint8)flag);
        w_u8(a1 + 45u, (uint8)flag);
    }
    // TODO Bind the original camera update helpers
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005C074u, a1, (uint32)(sint32)(sint16)r_u16(a1 + 118u), a2, a4)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_80045340(uint32 a1, uint32 a2)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x80045340u, "1.EXE");
    uint32 kind = r_u8(a1 + 197u);
    if (kind >= 8u && kind < 10u)
    {
        w_u16(a2, r_u16(a1 + 186u));
        w_u16(a2 + 4u, r_u16(a1 + 186u));
    }
    else if (kind == 22u)
    {
        w_u16(a2, 0u);
        w_u16(a2 + 4u, 0u);
    }
    else
    {
        sint32 value = (sint16)r_u16(a1 + 252u) + (sint16)r_u16(a1 + 236u) - ((sint16)r_u16(a1 + 204u) + (sint16)r_u16(a1 + 220u));
        uint32 entry = collision_shape_id(r_u16(a1 + 32u));
        uint32 scale = (uint32)(sint32)collision_shape(entry)->length;
        w_u16(a2, (uint16)vector_bearing((uint32)(value >> 1), scale));
        value = (sint16)r_u16(a1 + 236u) + (sint16)r_u16(a1 + 220u) - ((sint16)r_u16(a1 + 252u) + (sint16)r_u16(a1 + 204u));
        entry = collision_shape_id(r_u16(a1 + 32u));
        scale = (uint32)(sint32)collision_shape(entry)->width;
        w_u16(a2 + 4u, (uint16)vector_bearing((uint32)(value >> 1), scale));
    }
    uint32 result = r_u16(a1 + (r_u8(a1 + 197u) == 7u ? 360u : 182u)) + 2048u;
    w_u16(a2 + 2u, (uint16)result);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8004EC84(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8004EC84u, "1.EXE");
    uint32 result = (uint32)draft_call_adapter(0x80045AD8u, a1, 0x8004E954u);
    if (result != 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    if ((r_u8(a1 + 14u) & 2u) != 0u && r_u8(a1 + 12u) >= 4u)
    {
        draft_call_adapter(0x8004E6A4u, a1, (uint32)(sint32)(sint16)r_u16(a1 + 182u));
        uint32 entry = collision_shape_id(r_u16(a1 + 32u));
        uint32 model = (uint32)(sint32)collision_shape(entry)->height;
        queue_actor_contact(a1, model, 2u, 1u, a1->draw.position);
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_start_loop(a1, &a1->voice, 1024u, 18u)));
    }
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)sound_stop_loop(&a1->voice)));

    draft_scratch_release(native_stack_mark);
}

uint32 sub_8004D730(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    FUNCTION_MARKER(0x8004D730u, "1.EXE");
    uint32 result = r_u8(a1 + 14u) & 2u;
    if (result == 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    result = r_u8(a1 + 12u) < 4u;
    if (result != 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    uint32 entry = collision_shape_id(r_u16(a1 + 32u));
    uint32 model = (uint32)(sint32)collision_shape(entry)->height;
    queue_actor_contact(a1, model, 2u, 1u, a1->draw.position);
    result = vector_length(r_u32(a1 + 100u), r_u32(a1 + 104u)) < 17u;
    if (result != 0u)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    uint32 vectors = draft_scratch_adapter(32u);
    uint32 first = r_u32(a1 + 128u);
    uint32 second = r_u32(a1 + 132u);
    uint32 third = r_u32(a1 + 136u);
    w_u32(vectors + 16u, first);
    w_u32(vectors + 20u, second);
    w_u32(vectors + 24u, third);
    w_u32(vectors, r_u32(a1 + 100u));
    w_u32(vectors + 8u, r_u32(a1 + 104u));
    draft_call_adapter(0x80048F9Cu, a1 + 20u, vectors, a1 + 182u, 12u);
    draft_call_adapter(0x8004CAD4u, a1, vectors, vectors + 16u, a1 + 200u);
    w_u32(a1 + 100u, r_u32(vectors));
    w_u32(a1 + 104u, r_u32(vectors + 8u));
    result = r_u32(a1 + 20u);
    second = r_u32(a1 + 24u);
    third = r_u32(a1 + 28u);
    w_u32(a1 + 128u, result);
    w_u32(a1 + 132u, second);
    w_u32(a1 + 136u, third);
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8003095C */
uint32 sub_8003095C(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 x = r_u32(a1), z = r_u32(a1 + 8u);
    uint32 base_x = x & 0xFFFFF000u, base_z = z & 0xFFFFF000u;
    uint32 cell = (uint32)((sint32)x >> 12) + 80u * (uint32)((sint32)z >> 12);
    uint32 cursor, height;
    uint32 value = select_terrain_band(first_terrain_band(cell), 0u - r_u32(a1 + 4u))->walls;
    if (value == 0xFFFFu)
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    height = 0u - r_u32(a1 + 4u);
    cursor = value;
    do
    {
        uint32 px[4], pz[4], i;
        int inside = 1;
        value = map_objects.wall_lists[cursor++];
        const TERRAIN_WALL *polygon = &map_objects.walls[value & 0x7FFFu];
        if ((int32)height < (int32)polygon->top && (int32)polygon->bottom < (int32)height)
        {
            for (i = 0u; i < 4u; ++i)
            {
                px[i] = base_x + (uint32)(int32)polygon->corners[i].x;
                pz[i] = base_z + (uint32)(int32)polygon->corners[i].z;
            }
            x = r_u32(a1);
            z = r_u32(a1 + 8u);
            for (i = 0u; i < 4u; ++i)
            {
                uint32 next = (i + 1u) & 3u;
                if ((int32)((pz[i] - pz[next]) * (x - px[next]) + (px[next] - px[i]) * (z - pz[next])) < 0)
                {
                    inside = 0;
                    break;
                }
            }
            if (inside)
                return draft_scratch_result(native_stack_mark, (uint64)(1u));
        }
    } while (!(value & 0x8000u));
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

void adjust_camera_distance(uint32 origin, uint32 *position, uint32 prior, uint32 camera, const GAME_ROTATION *rotation, uint32 angle, uint32 snap)
{
    FUNCTION_MARKER(0x8005BD4Cu, "1.EXE");
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 temporary = draft_scratch_adapter(144u), hit = 0u, distance, vertical, horizontal;
    if (!(r_u8(camera + 126u) & 1u) && !snap)
    {
        hit = (uint32)(sint32)(sint16)draft_call_adapter(0x80030BACu, temporary + 40u, origin, position, prior, camera + 52u);
        camera_limit_height(position, r_u32(camera + 4u), 175u);
    }
    if (!hit && !(r_u8(camera + 126u) & 1u))
    {
        camera_view.yaw = (uint16)(0u - (uint32)(sint32)(sint16)(angle + 2048u));
        camera_view.override_yaw = 1;
    }
    camera_offset(position, origin, temporary + 8u);
    vertical = r_u32(temporary + 12u);
    horizontal = vector_length(r_u32(temporary + 8u), r_u32(temporary + 16u));
    distance = vector_length(horizontal, vertical);
    w_u32(temporary + 24u, 0u);
    w_u32(temporary + 28u, r_u32(temporary + 12u));
    w_u32(temporary + 32u, vector_length(r_u32(temporary + 8u), r_u32(temporary + 16u)));
    if ((int32)(50u * frame_ticks) >= (int32)(distance - (uint32)(int32)(int16)r_u16(camera + 124u)) || snap)
    {
        vertical = r_u32(temporary + 28u);
        horizontal = r_u32(temporary + 32u);
        w_u32(camera + 128u, 0u);
        w_u32(camera + 132u, vertical);
        w_u32(camera + 136u, horizontal);
    }
    else
    {
        move_toward(camera + 128u, temporary + 24u, 50u * frame_ticks);
        transform_world_point(rotation, origin, camera + 128u, position);
    }

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8005EBE4 */
uint32 sub_8005EBE4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 mode = map_objects.number, translation[3], result = 3u, i, screen, temporary;
    uint32 xy, z;
    translation[0] = r_u32(0x800A634Cu);
    translation[1] = r_u32(0x800A6350u);
    translation[2] = r_u32(0x800A6354u);
    if (mode == 1u)
    {
        xy = 4096u | ((uint32)(uint16)-1500 << 16);
        z = 0u;
    }
    else if (mode == 3u)
    {
        xy = (uint16)game_sine[1792] | ((uint32)(uint16)-3175 << 16);
        z = (uint32)game_sine[2816];
    }
    else
    {
        w_u16(0x800A997Cu, 0u);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, camera_view.view.words[i]);
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_control(i + 5u, translation[i]);
    xport_gte_write_data(0u, xy);
    xport_gte_write_data(1u, z);
    draft_gte_command_adapter(0x180001u);
    screen = xport_gte_read_data(14u);
    result = ((screen & 0xFFFFu) - 2u) < 0x13Du;
    if (!result)
    {
        w_u16(0x800A997Cu, 0u);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    result = 1u;
    if ((screen >> 16) - 1u >= 0xEFu)
    {
        w_u16(0x800A997Cu, 0u);
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    temporary = draft_scratch_adapter(16u);
    w_u32(temporary, screen);
    w_u16(0x800A997Cu, 1u);
    w_u32(0x800A9974u, r_u32(0x800A9978u));
    w_u16(temporary + 8u, (uint16)(320u - (screen & 0xFFFFu)));
    w_u16(temporary + 10u, (uint16)(240u - (screen >> 16)));
    w_u32(0x800A9978u, screen);
    draft_call_adapter(0x8005E89Cu, temporary, temporary + 8u);
    if (r_u16(0x800A997Eu))
    {
        int32 x;
        uint32 color;
        draft_call_adapter(0x8005EAD8u, temporary, temporary + 8u);
        x = (int16)r_u16(temporary);
        if (x >= 161)
            x = 320 - x;
        color = (uint32)((int32)((uint32)x * 17u) >> 6);
        queue_blended_tile(201u, color | (color << 8) | (color << 16), 1u, -160, -120, 320u, 240u);
    }
    result = (uint32)draft_call_adapter(0x8005E95Cu, game_display.cursor, 0u);
    game_display.cursor = result;
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

/* FUNCTION_MARKER: sub_8005DC0C */
uint32 sub_8005DC0C(uint32 a1)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ACTOR *object = scene_actors.camera_target;
    MODEL_ANGLES angles;
    uint32 direction, delta, state;
    sint32 angle = (sint16)object->methods->heading(object);
    object = scene_actors.camera_target;
    object->methods->orientation(object, &angles);
    angle += 2048;
    object = scene_actors.camera_target;
    if ((sint32)object->methods->speed(object) <= 0x3FFFF)
        angle = (sint16)angles.y;
    sint32 orientation = (sint16)angles.y;
    delta = ((uint32)angle - (uint32)orientation) & 0xFFFu;
    if ((int32)(delta - 2048u) < 0)
    {
        if (2048u - delta < 1024u)
            angle += 2048;
    }
    else if (delta - 2048u < 1024u)
        angle += 2048;
    state = (uint32)(int32)(int16)r_u16(0x800A8530u);
    if (state == 0u)
    {
        w_u8(a1 + 49u, 1u);
        draft_call_adapter(0x8005D76Cu, 2u, scene_actors.camera_target->draw.position, 0u);
        draft_call_adapter(0x8005E258u, 2u);
        w_u16(a1 + 38u, 50u);
        w_u16(a1 + 118u, (uint16)angle);
        w_u16(a1 + 40u, (uint16)angle);
        w_u16(0x800A8534u, 256u);
        w_u16(0x800A8530u, (uint16)(r_u16(0x800A8530u) + 1u));
        draft_call_adapter(0x8005C560u, a1);
        sub_8005D5E8(a1, scene_actors.camera_target->draw.position, 1u, 0u);
    }
    else if (state == 1u)
    {
        object = scene_actors.camera_target;
        w_u16(a1 + 118u, (uint16)((uint32)angle + r_u16(0x800A8536u)));
        w_u16(0x800A8534u, (uint16)(r_u16(0x800A8534u) - (uint16)frame_ticks));
        sub_8005D5E8(a1, object->draw.position, 1u, 0u);
        if ((int16)r_u16(0x800A8534u) < 0)
        {
            w_u16(0x800A8534u, 0xFFFFu);
            direction = (uint32)terrain_pair_flags(scene_actors.camera_target->draw.position, camera_view.pos) & 3u;
            draft_call_adapter(0x8005B694u, direction);
            if (!camera_try_side_view( (uint32)orientation, direction))
                w_u16(0x800A8530u, 1u);
            else
            {
                w_u16(0x800A8530u, direction ? 3u : 2u);
                draft_call_adapter(0x8005B70Cu, scene_actors.camera_target->draw.position);
                w_u16(0x800A8534u, 512u);
                draft_call_adapter(0x8005DAB4u, a1);
            }
        }
    }
    else if (state == 2u || state == 3u)
    {
        object = scene_actors.camera_target;
        camera_clip_path(object->draw.position, camera_view.pos);
        direction = (uint32)terrain_pair_flags(scene_actors.camera_target->draw.position, camera_view.pos) & 3u;
        draft_call_adapter(0x8005B694u, direction);
        if (state == 2u)
        {
            if (direction)
            {
                w_u16(0x800A8534u, 512u);
                w_u16(0x800A8530u, 3u);
                draft_call_adapter(0x80035FD8u);
                if (camera_place_height(direction))
                    goto countdown;
            }
            else
            {
                if (!camera_target_distant())
                    goto countdown;
                if (camera_try_side_view( (uint32)orientation, 0u))
                {
                    w_u16(0x800A8530u, 2u);
                    draft_call_adapter(0x8005B70Cu, scene_actors.camera_target->draw.position);
                    w_u16(0x800A8534u, 512u);
                    draft_call_adapter(0x8005DAB4u, a1);
                    goto countdown;
                }
            }
            draft_call_adapter(0x8005DB18u, a1, (uint32)angle);
            w_u16(0x800A8530u, 1u);
        countdown:
            w_u16(0x800A8534u, (uint16)(r_u16(0x800A8534u) - (uint16)frame_ticks));
            if (r_u16(0x800A8534u) & 0x8000u)
            {
                draft_call_adapter(0x8005DB18u, a1, (uint32)angle);
                w_u16(0x800A8530u, 1u);
            }
            draft_call_adapter(0x8005B70Cu, scene_actors.camera_target->draw.position);
        }
        else
        {
            if (camera_target_distant())
            {
                if (camera_try_side_view( (uint32)orientation, direction))
                {
                    w_u16(0x800A8530u, direction ? 3u : 2u);
                    draft_call_adapter(0x8005B70Cu, scene_actors.camera_target->draw.position);
                    w_u16(0x800A8534u, 512u);
                    draft_call_adapter(0x8005DAB4u, a1);
                }
                else
                {
                    draft_call_adapter(0x8005DBA4u, a1, (uint32)angle);
                    w_u16(0x800A8530u, 1u);
                }
            }
            draft_call_adapter(0x8005B70Cu, scene_actors.camera_target->draw.position);
            delta = r_u16(0x800A8534u) - (uint16)frame_ticks;
            w_u16(0x800A8534u, (uint16)delta);
            uint32 height = scene_actors.camera_target->draw.position[1];
            if ((sint32)height < (int32)camera_view.pos[1] || (int32)(camera_view.pos[1] - height) < -405 || (delta & 0x8000u))
            {
                draft_call_adapter(0x8005DBA4u, a1, (uint32)angle);
                w_u16(0x800A8530u, 1u);
            }
        }
    }
    w_u32(0x800A84E8u, camera_view.pos[1]);
    draft_call_adapter(0x8005B6B4u);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8005BEECu, a1)));

    draft_scratch_release(native_stack_mark);
}
