#include "mission.h"
#include "guidance.h"
#include "weapons.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "scene_lighting.h"
#include "camera_view.h"
#include "model_render.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "segment_collision.h"
#include "map_objects.h"
#include "object_heap.h"
#include "map_window.h"
#include "game_random.h"
#include "scene_memory.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "draft_signatures.h"
#include <stdlib.h>

static uint32 d02_call(uint32 target, uint32 a, uint32 b, uint32 c, uint32 d)
{
    // TODO Bind the original external boundary
    return (uint32)draft_call_adapter(target, a, b, c, d);
}

static int32 d02_div(uint32 n, uint32 d)
{
    if (!d || (d == 0xFFFFFFFFu && n == 0x80000000u))
        abort();
    return (int32)n / (int32)d;
}

// FUNCTION_MARKER sub_8003B8E8
uint32 sub_8003B8E8(uint32 index, uint32 mode)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = 0u;
    draft_call_adapter(0x80059E2Cu);
    restore_scene_checkpoint(2);
    w_u32(0x800A8690u, mode);
    if (mode == 2u)
    {
        result = d02_call(0x8003B990u, (uint32)(int32)(int16)index, 0u, 0u, 0u);
        if (result == 0xFFFFFFFFu)
            w_u32(0x800A8690u, 0u);
    }
    w_u16(0x800A6DE0u, d02_call(0x8003BA80u, index, 1u, 0u, 0u));
    draft_call_adapter(0x8003C394u, 0u);
    save_scene_checkpoint(3);
    initialize_object_heap();
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80049648
uint32 sub_80049648(uint32 object, uint32 first, uint32 second)
{
    uint32 native_stack_mark = draft_scratch_mark();

    ROAD_NODE *node;
    uint32 bias = 0u, index, result, angle;
    int32 dx, dz;
    if (r_u8(object + 197u) != 22u && r_u8(object + 197u) - 8u >= 2u)
        bias = 160u * (uint32)mission_data.lane_sign;
    node = route_node((uint32)(int32)(int16)first);
    w_u32(object + 92u, (node->position & 1023u) << 9);
    node = route_node((uint32)(int32)(int16)first);
    result = ((node->position >> 10) & 1023u) << 9;
    w_u32(object + 96u, result);
    if (r_u16(object + 172u) != r_u16(object + 174u))
    {
        node = route_node((uint32)(int32)(int16)second);
        dx = (int32)(node->position & 1023u) - ((int32)r_u32(object + 92u) >> 9);
        node = route_node((uint32)(int32)(int16)second);
        dz = (int32)((node->position >> 10) & 1023u) - ((int32)r_u32(object + 96u) >> 9);
        angle = vector_bearing((uint32)dx, (uint32)dz) & 4095u;
        w_u16(object + 180u, (uint16)angle);
        index = 2u * angle;
        w_u32(object + 92u, r_u32(object + 92u) + (uint32)((int32)(466u * (uint32)game_sine[index >> 1] + bias * (uint32)game_cosine[index >> 1]) >> 12));
        result = r_u32(object + 96u) + (uint32)((int32)(466u * (uint32)game_cosine[index >> 1] - bias * (uint32)game_sine[index >> 1]) >> 12);
        w_u32(object + 96u, result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80071050
uint32 sub_80071050(uint32 index, uint32 menu_index)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 item = r_u32(r_u32(0x80091EE0u + 12u * menu_index) + 16u * index), buttons, result;
    draft_call_adapter(0x80071148u);
    buttons = (uint32)(int32)(int16)controller_buttons();
    result = buttons & 0x4000u;
    if (buttons & (0x10u | 0x800u | 0x1000u | 0x4000u))
    {
        uint32 screen = r_u32(0x800A6464u);
        if (screen == 1u || screen == 5u)
        {
            if (item == 128u)
                draft_call_adapter(0x80036FE4u);
            else if (buttons & (0x800u | 0x10u))
                sound_mix.music_active = 1;
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x80037490u)));
        }
        result = 1u;
        if (item != 128u)
        {
            sound_mix.music_active = 1;
            return draft_scratch_result(native_stack_mark, (uint64)((uint32)draft_call_adapter(0x8003708Cu)));
        }
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8002A908
uint32 sub_8002A908(uint32 source, uint32 target)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 amount, health, quarter, half;
    w_u8(target + 86u, 1u);
    amount = apply_weapon_damage(&target->armor, (uint32)(sint16)r_u16(source + 58u));
    health = r_u16(target + 58u);
    if (!health)
        return draft_scratch_result(native_stack_mark, (uint64)(1u));
    if (health != 32767u)
        w_u16(target + 58u, (uint16)(health - amount));
    quarter = (uint32)((int32)(r_u16(target + 166u) << 16) >> 18);
    half = (uint32)((int32)(r_u16(target + 166u) << 16) >> 17);
    if ((int32)quarter >= (int16)r_u16(target + 58u))
        start_trail_emitter(target, 1);
    else if ((int32)half >= (int16)r_u16(target + 58u))
        start_trail_emitter(target, 0);
    if (r_u16(target + 70u) == 1u)
    {
        w_u16(0x800A930Eu, r_u16(target + 58u));
        w_u16(0x800A930Cu, r_u16(target + 166u));
        w_u16(0x800A9310u, (uint8)target->armor);
    }
    if ((int16)r_u16(target + 58u) <= 0)
    {
        w_u16(0x800A9310u, 0u);
        w_u16(0x800A930Eu, 0u);
        w_u16(target + 58u, 0u);
        sound_stop_loop(&target->voice);
        w_u8(target + 14u, r_u8(target + 14u) & ~128u);
        return draft_scratch_result(native_stack_mark, (uint64)(0u));
    }
    return draft_scratch_result(native_stack_mark, (uint64)(1u));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8002B6A8
uint32 sub_8002B6A8(uint32 object)
{
    uint32 native_stack_mark = draft_scratch_mark();

    const COLLISION_SHAPE *model = collision_shape(collision_shape_id(r_u16(object + 32u)));
    uint32 scratch = draft_scratch_adapter(24u), result;
    int32 height = (int16)model->height / 2, value;
    w_u32(scratch + 8u, 0u);
    w_u32(scratch + 12u, 0u);
    w_u16(scratch + 8u, (uint16)((int16)model->width / 2));
    w_u16(scratch + 10u, (uint16)height);
    w_u16(scratch + 12u, (uint16)((int16)model->length / 2));
    w_u32(scratch, r_u32(scratch + 8u));
    w_u32(scratch + 4u, r_u32(scratch + 12u));
    camera_rotate_offset(object + 36u, scratch, scratch + 16u);
    value = (int32)r_u32(scratch + 20u);
    if (value < 0)
        value = -value;
    result = (uint32)height;
    if (value >= height)
        result = (uint32)value;
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_8002ACCC
uint32 sub_8002ACCC(uint32 object, uint32 mask, uint32 velocity)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 i, result = 0u;
    static const uint32 zmask[4] = {3u, 6u, 192u, 384u};
    static const uint32 xmask[4] = {3072u, 24u, 48u, 1536u};
    for (i = 0; i < 4u; ++i)
    {
        uint32 p = object + 16u * i, word = r_u32(p + 12u), amount;
        if ((mask & zmask[i]) && !(r_u32(p + 8u) & 0xF0000u))
            amount = r_u32(velocity + 8u);
        else if ((mask & xmask[i]) && !(r_u32(p + 8u) & 0xF0000u))
            amount = r_u32(velocity);
        else
        {
            if (i == 3u)
                result = (mask & 0x200u) ? r_u32(p + 8u) & 0xF0000u : (mask & 0x400u) ? r_u32(p + 8u) & 0xF0000u : mask & 0x400u;
            continue;
        }
        result = ((uint32)((int32)(word << 4) >> 4) - (amount << 16)) & 0x0FFFFFFFu;
        w_u32(p + 12u, (word & 0xF0000000u) | result);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

void rotate_symmetric_corners(uint32 object, const COLLISION_SHAPE *shape, uint32 output)
{
    FUNCTION_MARKER(0x8002A090u, "1.EXE");
    uint32 i, result;
    for (i = 0; i < 5u; ++i)
    {
        xport_gte_write_control(i, r_u32(object + 36u + 4u * i));
    }
    for (i = 0; i < 4u; ++i)
    {
        xport_gte_write_data(i, shape->corners[1 + i / 2].words[i & 1]);
    }
    draft_gte_command_adapter(0x486012u);
    for (i = 0; i < 3u; ++i)
    {
        w_u16(output + 8u + 2u * i, (uint16)xport_gte_read_data(9u + i));
    }
    draft_gte_command_adapter(0x48E012u);
    for (i = 0; i < 3u; ++i)
    {
        w_u16(output + 16u + 2u * i, (uint16)xport_gte_read_data(9u + i));
    }
    for (i = 0; i < 3u; ++i)
    {
        w_u16(output + 2u * i, (uint16)(0u - r_u16(output + 16u + 2u * i)));
        w_u16(output + 24u + 2u * i, (uint16)(0u - r_u16(output + 8u + 2u * i)));
    }
    for (i = 0; i < 3u; ++i)
    {
        uint32 origin = (uint32)(int32)(int16)r_u16(output + 2u * i);
        xport_gte_write_control(2u * i, (uint32)(int32)(int16)r_u16(output + 8u + 2u * i) - origin);
        xport_gte_write_data(9u + i, (uint32)(int32)(int16)r_u16(output + 16u + 2u * i) - origin);
    }
    draft_gte_command_adapter(0x170000Cu);
    result = xport_gte_read_data(26u);
    if ((int32)result < 0)
    {
        for (i = 0; i < 2u; ++i)
        {
            uint32 p = output + 16u * i, a = r_u32(p), b = r_u32(p + 4u);
            w_u32(p, r_u32(p + 8u));
            w_u32(p + 4u, r_u32(p + 12u));
            w_u32(p + 8u, a);
            w_u32(p + 12u, b);
        }
    }
}

// FUNCTION_MARKER sub_8002B93C
uint32 sub_8002B93C(uint32 output, const uint32 *reference, uint32 position, uint32 base, uint32 corners, uint32 polygon)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 scratch = draft_scratch_adapter(24u), bx = r_u32(base), bz = r_u32(base + 8u), i, bit = 1u;
    uint32 x = reference[0] - bx, z = reference[2] - bz;
    int32 px[4], pz[4];
    uint32 inside = 1u;
    w_u32(position, r_u32(position) - bx);
    w_u32(position + 8u, r_u32(position + 8u) - bz);
    for (i = 0; i < 4u; ++i)
    {
        px[i] = (int16)r_u16(polygon + 8u * i);
        pz[i] = (int16)r_u16(polygon + 8u * i + 4u);
    }
    {
        uint32 order[4] = {2u, 3u, 1u, 0u};
        for (i = 0; i < 4u; ++i)
        {
            uint32 a = order[i], b = order[(i + 1u) & 3u];
            if ((int32)((uint32)(pz[a] - pz[b]) * (x - (uint32)px[b]) + (uint32)(px[b] - px[a]) * (z - (uint32)pz[b])) > 0)
                inside = 0u;
        }
    }
    w_u32(scratch, x);
    w_u32(scratch + 8u, z);
    if (inside)
    {
        uint32 angle = game_random() & 4095u;
        int32 dx = game_sine[angle], dz = game_cosine[angle];
        w_u32(scratch, x + (uint32)(dx < 0 ? -dx : dx));
        w_u32(scratch + 8u, z + (uint32)(dz < 0 ? -dz : dz));
    }
    clip_segment_to_quad(scratch, position, polygon);
    w_u32(scratch, r_u32(position));
    w_u32(scratch + 8u, r_u32(position + 8u));
    for (i = 0; i < 8u; ++i)
    {
        uint32 corner = corners + 8u * i, code;
        w_u32(scratch + 12u, (uint32)(int32)(int16)r_u16(corner) + r_u32(position));
        w_u32(scratch + 20u, (uint32)(int32)(int16)r_u16(corner + 4u) + r_u32(position + 8u));
        code = (uint32)(int32)(int16)clip_segment_to_quad(scratch, scratch + 12u, polygon);
        if (code)
        {
            w_u16(output + 98u, (uint16)code);
            w_u16(output + 96u, r_u16(output + 96u) | (uint16)bit);
            w_u32(output + 12u * i, r_u32(scratch));
            w_u32(output + 12u * i + 8u, r_u32(scratch + 8u));
            if (r_u32(scratch))
                w_u32(position, r_u32(scratch + 12u) - (uint32)(int32)(int16)r_u16(corner));
            if (r_u32(scratch + 8u))
                w_u32(position + 8u, r_u32(scratch + 20u) - (uint32)(int32)(int16)r_u16(corner + 4u));
            w_u32(scratch, r_u32(position));
            w_u32(scratch + 8u, r_u32(position + 8u));
        }
        bit *= 2u;
    }
    w_u32(position, bx + r_u32(position));
    w_u32(position + 8u, bz + r_u32(position + 8u));
    return draft_scratch_result(native_stack_mark, (uint64)(r_u32(position)));

    draft_scratch_release(native_stack_mark);
}

static void d02_line(uint32 scratch, uint32 depth)
{
    draft_call_adapter(0x80070CF4u, scratch, scratch + 8u, depth, 0x3F3F3Fu);
}

// FUNCTION_MARKER sub_80070D6C
uint32 sub_80070D6C(uint32 x, uint32 y, uint32 width, uint32 height, uint32 depth)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 p = draft_scratch_adapter(16u);
    uint16 xx = (uint16)x, yy = (uint16)y, w = (uint16)width, h = (uint16)height;
    w_u16(p, xx + 1u);
    w_u16(p + 2u, yy);
    w_u16(p + 8u, xx + 1u + w);
    w_u16(p + 10u, yy);
    d02_line(p, depth);
    w_u16(p + 2u, yy + h);
    w_u16(p + 10u, yy + h);
    d02_line(p, depth);
    w_u16(p, xx);
    w_u16(p + 2u, yy + 1u);
    w_u16(p + 8u, xx + w + 2u);
    w_u16(p + 10u, yy + 1u);
    d02_line(p, depth);
    w_u16(p + 2u, yy + 2u);
    w_u16(p + 10u, yy + 2u);
    draft_call_adapter(0x80070CF4u, p, p, depth, 0x3F3F3Fu);
    draft_call_adapter(0x80070CF4u, p + 8u, p + 8u, depth, 0x3F3F3Fu);
    w_u16(p + 2u, yy + h - 2u);
    w_u16(p + 10u, yy + h - 2u);
    draft_call_adapter(0x80070CF4u, p, p, depth, 0x3F3F3Fu);
    draft_call_adapter(0x80070CF4u, p + 8u, p + 8u, depth, 0x3F3F3Fu);
    w_u16(p + 2u, yy + h - 1u);
    w_u16(p + 10u, yy + h - 1u);
    d02_line(p, depth);
    w_u16(p, xx - 1u);
    w_u16(p + 2u, yy + 2u);
    w_u16(p + 8u, xx - 1u);
    w_u16(p + 10u, yy + h - 2u);
    d02_line(p, depth);
    w_u16(p, xx + w + 3u);
    w_u16(p + 8u, xx + w + 3u);
    d02_line(p, depth);
    return draft_scratch_result(native_stack_mark, (uint64)((uint32)queue_blended_tile(200u, 0x3F3F3Fu, 2u, (sint16)(xx - 160u), (sint16)(yy - 119u), (sint16)(w + 3u), (sint16)(h - 1u))));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_80070B88
uint32 sub_80070B88(uint32 index)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 x = r_u32(0x800A75C8u) + 46u, menu = r_u32(0x800A645Cu), entry = r_u32(0x80091EE0u + 12u * menu) + 16u * index;
    uint32 y = 12 * (index + 1);
    uint32 width = (uint32)(int32)(int16)r_u16(entry + 14);
    sub_80070D6C(x, y + 32, 64, 8, 100);
    return draft_scratch_result(native_stack_mark, (uint64)sub_80070C48(199, 65280, 255, 3, x, y + 33, width + 3, 7));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800723C4
uint32 sub_800723C4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 count = 7u, table = 0x80092084u, alternate = 0u, i, max = 0u, width, height;
    const uint8 *options;
    if ((int16)controller_kind() == 2)
    {
        count = 6u;
        table = 0x800920C0u;
        alternate = 1u;
    }
    for (i = 0; i < count; ++i)
    {
        uint32 text = d02_call(0x8006F554u, r_u32(0x800A8DACu), i, 0u, 0u);
        width = sub_80043820(text, 0x4F4F4Fu, 143u, 12u * (i + 1u) + 75u, 100u, 0u);
        if ((int32)max < (int32)width)
            max = width;
    }
    width = max + 52u;
    height = 12u * (count + 1u) + 12u;
    options = controller_layout_choices(alternate);
    for (i = 0; i < count; ++i)
    {
        uint32 choice = options[i];
        sub_80043820(r_u32(table + 4u * choice), 0x7F7F7Fu, width + 104u, 12u * (i + 1u) + 75u, 99u, 0u);
        controller_state.action_masks[i] = controller_choice_mask(choice);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(sub_80070D6C(130u, 75u, width, height, 101u)));

    draft_scratch_release(native_stack_mark);
}

// FUNCTION_MARKER sub_800352C4
uint32 sub_800352C4(void)
{
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 state, i;
    static const uint32 buttons[7] = {0xFFFF8000u, 8192u, 4096u, 16384u, 64u, 2048u, 256u};
    if (!r_u32(0x800A84D4u))
        w_u32(0x800A9A68u, 0u);
    draft_call_adapter(0x80078830u);
    if (r_u16(0x800A6D10u) == 2u)
        return draft_scratch_result(native_stack_mark, (uint64)(0xFFFFFFFFu));
    setup_message_view(messages.selected);
    w_u32(0x800A6CF8u, 0u);
    w_u32(0x800A6D04u, 0u);
    w_u32(0x800A6D08u, 0xFFFFFFFFu);
    w_u32(0x800A6CFCu, 0u);
    w_u32(0x800A6CF4u, 0u);
    w_u32(0x800A6D28u, 0u);
    w_u16(0x800A6D10u, 0u);
    draft_call_adapter(0x80038964u, 0xFFFFu);
    w_u32(0x800A6D0Cu, 0u);
    w_u32(0x800A6D24u, 0u);
    for (;;)
    {
        ACTOR *player;
        w_u32(0x800A98F4u, 0u);
        update_frame_ticks();
        w_u32(0x800A6D18u, 1u);
        play_message_voice(messages.selected);
        resolve_actor_contacts();
        update_scene_actors(0u);
        if (scene_actors.mission_target)
        {
            player = mission_actor(messages.selected->subjects->actor_id);
            select_camera_target(scene_actors.mission_target);
            draft_call_adapter(player->kind && (player->kind >= 9u || player->kind < 7u) ? 0x8005CC60u : 0x8005DC0Cu, 0x800A7E54u);
        }
        update_map_window(camera_view.pos, 1u);
        update_camera_view();
        position_background_model();
        prepare_scene_view();
        draw_scene();
        draw_scene_sprites();
        sound_update_loops();
        w_u32(0x800A6D14u, 0u);
        for (i = 0; i < 7u; ++i)
            w_u32(0x800A6D14u, r_u32(0x800A6D14u) + (uint32)(sint32)(sint16)draft_call_adapter(0x80038970u, buttons[i]));
        draw_message(messages.selected);
        present_frame(1);
        clear_actor_draws();
        advance_model_animation();
        state = r_u32(0x800A6D24u);
        if (!state)
        {
            if ((uint32)draft_call_adapter(0x80034264u) == 0xFFFFFFFFu)
                w_u32(0x800A6D0Cu, 1u);
            if ((r_u32(0x800A6D0Cu) == 1u && !messages.selected->next) || r_u16(0x800A6D10u) == 2u)
                w_u32(0x800A6D24u, 1u);
            if (r_u32(0x800A6D0Cu) == 1u && messages.selected->next && !r_u32(0x800A6D24u) && !game_display.active)
            {
                w_u32(0x800A6D0Cu, 0u);
                break;
            }
            state = r_u32(0x800A6D24u);
        }
        if (state == 1u)
        {
            start_screen_fade(0u, 12u, 0u);
            w_u32(0x800A6D24u, 2u);
        }
        if (r_u32(0x800A6D24u) == 2u && screen_fade.complete && !game_display.active)
            break;
    }
    draft_call_adapter(0x80034C88u);
    return draft_scratch_result(native_stack_mark, (uint64)(0u));

    draft_scratch_release(native_stack_mark);
}

uint32 projectile_hit_model(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002CE90u, "1.EXE");
    ACTOR *object = left->actor, *other = right->actor;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 result = 0, scratch = draft_scratch_adapter(80u);
    uint32 bound, dy, mode, code, x, z, polygon, i;
    if (object == other->shooter)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    bound = sub_8002B6A8(object) + right->size;
    dy = object->draw.position[1] - other->draw.position[1];
    if ((int32)dy < 0)
        dy = 0u - dy;
    result = 0;
    if ((int32)bound < (int32)dy)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    mode = left->category;
    if ((mode == 2u || mode == 0u) && other->shooter->team == object->team)
        return draft_scratch_result(native_stack_mark, (uint64)((uint32)(int32)(int16)object->team));
    result = 0;
    if (mode == 9u && other->shooter->team == object->owner->team)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    x = object->draw.position[0];
    z = object->draw.position[2];
    w_u32(scratch + 32u, right->previous[0] - x);
    w_u32(scratch + 40u, right->previous[2] - z);
    w_u32(scratch + 48u, other->draw.position[0] - x);
    w_u32(scratch + 56u, other->draw.position[2] - z);
    polygon = object + 160u;
    if (mode)
    {
        rotate_symmetric_corners(object, collision_shape(collision_shape_id(object->draw.model)), scratch);
        polygon = scratch;
    }
    result = (uint32)clip_segment_to_quad(scratch + 32u, scratch + 48u, polygon) << 16;
    code = (uint32)((int32)result >> 16);
    if (!code)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    trigger_projectile(other);
    if (mode == 7u || mode == 10u)
    {
        object->trigger = 12u;
        for (i = 0; i < 3u; ++i)
        {
            uint32 value = (other->draw.position[i] - right->previous[i]) << 16;
            if (frame_ticks)
                value = (uint32)d02_div(value, frame_ticks);
            w_u32(scratch + 64u + 4u * i, value);
        }
        draft_call_adapter(r_u32(r_u32(object + 16u) + 24u), object, scratch + 64u);
    }
    else if (mode == 8u)
        object->trigger = 12u;
    else
    {
        if (!mode)
        {
            uint32 mapped = 0u;
            switch (code)
            {
                case 1:
                case 2048:
                    mapped = 1u;
                    break;
                case 4:
                case 8:
                    mapped = 4u;
                    break;
                case 32:
                case 64:
                    mapped = 16u;
                    break;
                case 256:
                case 512:
                    mapped = 64u;
                    break;
                case 2:
                    mapped = 2u;
                    break;
                case 16:
                    mapped = 8u;
                    break;
                default:
                    break;
            }
            if (mapped)
                w_u16(0x800A8704u, (uint16)mapped);
        }
        draft_call_adapter(0x8002AA2Cu, other, object, mode);
    }
    other->draw.position[0] = x + r_u32(scratch + 48u);
    result = z + r_u32(scratch + 56u);
    other->draw.position[2] = result;
    return draft_scratch_result(native_stack_mark, (uint64)(result));

    draft_scratch_release(native_stack_mark);
}

static void d02_packet(uint32 packet, uint32 table, uint32 bias, uint32 depth)
{
    uint32 link = table + 4u * bias + 4u * (depth >> 3);
    w_u32(packet, (r_u32(link) & 0xFFFFFFu) | 0x05000000u);
    w_u32(link, (r_u32(link) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

uint32 subdivide_flat_quad(uint32 packet, uint32 table, MODEL_VERTEX *vertices, uint32 bias)
{
    FUNCTION_MARKER(0x8001D870, "1.EXE");

    uint32 corners[4], start = 0u, j;
    do
    {
        uint32 flag, depth, nclip;
        load_model_triangle(vertices + start, vertices + start + 1, vertices + start + 3);
        xport_gte_execute(0x280030u);
        load_model_vertex(vertices + start + 4, 0);
        flag = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        nclip = xport_gte_read_data(24u);
        if ((sint32)flag >= 0 && nclip < 1024u)
        {
            for (j = 0; j < 3u; ++j)
            {
                w_u32(packet + 8u + 4u * j, xport_gte_read_data(12u + j));
            }
            xport_gte_execute(0x180001u);
            w_u32(packet + 4u, xport_gte_read_data(22u));
            xport_gte_execute(0x168002Eu);
            w_u32(packet + 20u, xport_gte_read_data(14u));
            depth = xport_gte_read_data(7u);
            d02_packet(packet, table, bias, depth);
            packet += 24u;
            goto next;
        }
        read_projected_triangle(corners);
        load_model_vertex(vertices + start + 4, 0);
        xport_gte_execute(0x180001u);
        corners[3] = xport_gte_read_data(14u);
        if (!projected_visible(corners, 4))
            goto next;
        split_quad_edges(vertices, 0, 0, start);
        {
            uint32 indices[4][4] = {{start, 9u, 10u, 11u}, {9u, start + 1u, 11u, 12u}, {10u, 11u, start + 3u, 13u}, {11u, 12u, 13u, start + 4u}}, part;
            for (part = 0; part < 4u; ++part)
            {
                load_model_triangle(vertices + indices[part][0], vertices + indices[part][1], vertices + indices[part][2]);
                xport_gte_execute(0x280030u);
                load_model_vertex(vertices + indices[part][3], 0);
                xport_gte_execute(0x1400006u);
                if ((sint32)xport_gte_read_data(24u) >= 0)
                {
                    for (j = 0; j < 3u; ++j)
                    {
                        w_u32(packet + 8u + 4u * j, xport_gte_read_data(12u + j));
                    }
                    xport_gte_execute(0x180001u);
                    xport_gte_execute(0x168002Eu);
                    depth = xport_gte_read_data(7u);
                    if (depth)
                    {
                        w_u32(packet + 20u, xport_gte_read_data(14u));
                        d02_packet(packet, table, bias, depth);
                        w_u32(packet + 4u, xport_gte_read_data(22u));
                        packet += 24u;
                    }
                }
            }
        }
    next:
        ++start;
        if (start == 2u)
            start = 3u;
    } while (start < 5u);
    return packet;
}

static int32 d02_angle(uint32 value)
{
    value &= 4095u;
    return value >= 2049u ? (int32)value - 4096 : (int32)value;
}

static uint32 d02_mass(uint32 object)
{
    uint32 result = r_u16(object + 58u) ? (uint32)(int32)collision_shape(collision_shape_id(r_u16(object + 32u)))->mass : 1u;
    if (r_u16(object + 32u) == 166u)
        result += (uint32)(int32)collision_shape(collision_shape_id(167u))->mass;
    return result;
}

static void d02_velocity(uint32 object, uint32 output)
{
    if (r_u16(object + 58u))
        draft_call_adapter(r_u32(r_u32(object + 16u) + 4u), object, output);
    else
    {
        w_u32(output, 0u);
        w_u32(output + 8u, 0u);
    }
}

static void d02_bounce(uint32 object, uint32 other, uint32 velocity)
{
    int32 angle = d02_angle(vector_bearing(r_u32(velocity), r_u32(velocity + 8u)) - vector_bearing(r_u32(other + 20u) - r_u32(object + 20u), r_u32(other + 28u) - r_u32(object + 28u)));
    if (angle < 0)
        angle = -angle;
    if (angle >= 1025)
    {
        w_u8(object + 87u, 0u - r_u8(object + 87u));
        w_u16(object + 114u, (uint16)((5u * (frame_ticks << 8)) >> 8));
    }
}

uint32 collide_vehicles(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002BE3Cu, "1.EXE");
    ACTOR *object = left->actor, *other = right->actor;
    uint32 native_stack_mark = draft_scratch_mark();

    uint32 bound = sub_8002B6A8(object) + sub_8002B6A8(other), dy = object->draw.position[1] - other->draw.position[1], result;
    uint32 scratch = draft_scratch_adapter(272u), polygon = scratch, corners = scratch + 64u, contacts = scratch + 96u, va = scratch + 200u, vb = scratch + 212u, pa = scratch + 224u, pb = scratch + 236u;
    uint32 flags, code, ma, mb, i, impulse, normal, total, dx, dz, ax, az, bx, bz, impact_a, impact_b, mode, other_mode;
    if ((int32)dy < 0)
        dy = 0u - dy;
    result = (int32)bound < (int32)dy;
    if (result)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    result = 0;
    mode = left->category;
    other_mode = right->category;
    if (mode == 9u && mission_actor(object->attachment_id) == other)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    if (other_mode == 9u)
    {
        result = mission_actor(other->attachment_id);
        if (result == object)
            return draft_scratch_result(native_stack_mark, (uint64)(result));
    }
    rotate_symmetric_corners(other, collision_shape(collision_shape_id(other->draw.model)), corners);
    if (mode)
    {
        w_u16(contacts + 96u, 0u);
        w_u16(contacts + 98u, 0u);
        rotate_collision_corners(object, collision_shape(collision_shape_id(object->draw.model)), polygon);
        draft_call_adapter(0x80029D44u, polygon);
        for (i = 0; i < 3u; ++i)
        {
            uint32 origin = (uint32)(int32)(int16)r_u16(polygon + 2u * i);
            xport_gte_write_control(2u * i, (uint32)(int32)(int16)r_u16(polygon + 8u + 2u * i) - origin);
            xport_gte_write_data(9u + i, (uint32)(int32)(int16)r_u16(polygon + 16u + 2u * i) - origin);
        }
        draft_gte_command_adapter(0x170000Cu);
        result = sub_8002B93C(contacts, left->previous, object->draw.position, other->draw.position, polygon, corners);
        code = (uint32)(int32)(int16)r_u16(contacts + 98u);
        flags = r_u16(contacts + 96u);
    }
    else
    {
        w_u16(0x800A8706u, 0u);
        result = sub_8002B93C(0x800A86A4u, left->previous, object->draw.position, other->draw.position, object + 160u, corners);
        code = (uint32)(int32)(int16)r_u16(0x800A8706u);
        flags = r_u16(0x800A8704u);
    }
    if (!code)
        return draft_scratch_result(native_stack_mark, (uint64)(result));
    ma = d02_mass(object);
    mb = d02_mass(other);
    d02_velocity(object, va);
    d02_velocity(other, vb);
    ax = r_u32(va);
    az = r_u32(va + 8u);
    bx = r_u32(vb);
    bz = r_u32(vb + 8u);
    w_u32(pa, ax);
    w_u32(pa + 8u, az);
    w_u32(pb, bx);
    w_u32(pb + 8u, bz);
    dx = 160u * (uint32)((int32)(bx - ax) >> 8);
    dz = 160u * (uint32)((int32)(bz - az) >> 8);
    total = ma + mb;
    bx = (uint32)d02_div(ma * (ax - dx) + mb * bx, total);
    bz = (uint32)d02_div(ma * (az - dz) + mb * bz, total);
    ax = dx + bx;
    az = dz + bz;
    w_u32(va, ax);
    w_u32(va + 8u, az);
    w_u32(vb, bx);
    w_u32(vb + 8u, bz);
    impact_a = vector_length((uint32)((int32)(ax - r_u32(pa)) >> 17), (uint32)((int32)(az - r_u32(pa + 8u)) >> 17));
    if ((int32)impact_a >= 19)
        impact_a = 18u;
    impact_b = vector_length((uint32)((int32)(bx - r_u32(pb)) >> 17), (uint32)((int32)(bz - r_u32(pb + 8u)) >> 17));
    if ((int32)impact_b >= 19)
        impact_b = 18u;
    w_u32(pa, impact_a);
    w_u32(pa + 8u, impact_a);
    w_u32(pb, impact_b);
    w_u32(pb + 8u, impact_b);
    mode = left->category;
    if (mode == 1u)
    {
        sub_8002BC6C(other, object, va);
        if (!object->health)
        {
            w_u32(va, 2u * r_u32(va));
            w_u32(va + 8u, 2u * r_u32(va + 8u));
        }
        sub_8002B224(object, 0, code, va, pa, 0x8002E0B4u);
    }
    else if (mode == 0u)
        draft_call_adapter(r_u32(r_u32(object + 16u) + 24u), object, va);
    else if (mode == 2u)
    {
        draft_call_adapter(r_u32(r_u32(object + 16u) + 24u), object, va);
        if (object->vehicle_type - 8u >= 2u)
            sub_8002AF4C(object->wheels, r_u16(contacts + 96u), pa);
        d02_bounce(object, other, va);
    }
    other_mode = right->category;
    if (other_mode == 2u)
    {
        if (mode == 2u || !mode)
        {
            uint32 state = other->vehicle_type;
            if (state == 14u || state == 16u || state == 7u)
            {
                w_u32(vb, (uint32)((int32)r_u32(vb) >> 1));
                w_u32(vb + 8u, (uint32)((int32)bz >> 1));
            }
            else
            {
                sub_8002BC6C(object, other, vb);
                if (state - 8u >= 2u)
                    sub_8002ACCC(other->wheels, code, pb);
            }
        }
        draft_call_adapter(r_u32(r_u32(other + 16u) + 24u), other, vb);
        d02_bounce(other, object, vb);
        if (r_u32(0x800A9760u) && other->vehicle_type - 8u < 2u && r_u8(other + 196u) != 6u)
        {
            draft_call_adapter(0x80052988u, other);
            sprite_start_actor_fire(other);
        }
    }
    else if (other_mode == 1u)
    {
        sub_8002BC6C(object, other, vb);
        if (!other->health)
        {
            w_u32(vb, 2u * r_u32(vb));
            w_u32(vb + 8u, 2u * bz);
        }
        sub_8002B224(other, 0, code, vb, pb, 0x8002DFF8u);
    }
    else if (other_mode == 9u)
    {
        w_u32(vb, (uint32)((int32)r_u32(vb) >> 1));
        w_u32(vb + 8u, (uint32)((int32)bz >> 1));
    }
    impulse = vector_length((uint32)((int32)(r_u32(va) + r_u32(vb)) >> 8), (uint32)((int32)(r_u32(va + 8u) + r_u32(vb + 8u)) >> 8)) << 8;
    normal = 2u * ((impact_a & 255u) + (impact_b & 255u)) & 126u;
    if ((int32)impulse <= 1310720)
        return draft_scratch_result(native_stack_mark, (uint64)(0));
    if ((int32)impulse <= 2621440)
        sound_play(48u, 2048u, normal, object->draw.position);
    else
    {
        uint32 random;
        sound_play((int32)impulse > 5242880 ? 25u : 23u, 2048u, normal, object->draw.position);
        random = game_random();
        sound_play(61u, (random & 1023u) | 2048u, (int32)impulse > 5242880 ? 255u : 127u, (int32)impulse > 5242880 ? object->draw.position : 0u);
    }
    return draft_scratch_result(native_stack_mark, (uint64)(sub_8002B7FC(object->draw.position, flags, mode ? polygon : object + 160u, impulse)));

    draft_scratch_release(native_stack_mark);
}
