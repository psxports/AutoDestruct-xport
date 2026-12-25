#include "mission.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "scene_models.h"
#include "map_objects.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"
#include "native_call_dispatch.h"

uint32 sub_80029538(uint32 index)
{
    FUNCTION_MARKER(0x80029538u, "1.EXE");
    ACTOR *object = mission_targets.player;
    object->draw.model = scene_model_id((sint16)index);
    uint32 model = collision_shape_id(object->draw.model);
    w_u32(object + 548u, 65536u);
    const COLLISION_SHAPE *shape = scaled_collision_shape(collision_shape_id(object->draw.model));
    uint32 size = (uint32)(5 * ((sint16)shape->length >> 8));
    uint32 product = (uint32)((sint32)(size << 24) >> 8) * 110u;
    w_u32(object + 508u, size << 8);
    uint32 portion = (uint32)((sint32)product >> 16);
    w_u32(object + 524u, portion);
    w_u32(object + 528u, r_u32(object + 508u) - portion);
    uint32 radius = (uint32)(sint32)collision_shape(model)->width;
    uint32 mass = r_u32(object + 508u);
    w_u32(object + 512u, (uint32)((sint32)(radius * radius + mass * mass) / 1632));
    if (object->draw.model == (uint32)(sint32)(sint16)scene_model_id(13))
    {
        object->flags |= 128u;
        w_u32(0x800A56C8u, 1u);
        return (uint32)draft_call_adapter(0x80063888u, object);
    }
    uint32 result = object->flags & 127u;
    object->flags = result;
    w_u32(0x800A56C8u, 0u);
    return result;
}

uint32 marker_bearing(uint32 kind)
{
    const uint32 gp = 0x800A5628u;
    FUNCTION_MARKER(0x800582D4u, "1.EXE");
    const MAP_MARKER *best = map_objects.markers;
    sint32 distance = 10000;
    XASSERT(map_objects.marker_count);
    for (uint32 i = 0; i < map_objects.marker_count; ++i)
    {
        const MAP_MARKER *entry = &map_objects.markers[i];
        if ((uint32)(sint32)entry->kind == kind)
        {
            sint32 current = (sint32)scaled_vector_length((uint32)(r_s32(gp + 0x27F8u) / 8) - entry->z, (uint32)(r_s32(gp + 0x27ECu) / 8) - entry->x);
            if (current < distance)
            {
                distance = current;
                best = entry;
            }
        }
    }
    return (vector_bearing(8u * best->x - r_u32(gp + 0x27ECu), 8u * best->z - r_u32(gp + 0x27F8u)) - r_u32(gp + 0x2EF0u) - 1024u) & 4095u;
}


void draw_target_indicator(void)
{
    FUNCTION_MARKER(0x80031770u, "1.EXE");
    if (mission_targets.markers[0].x && mission_targets.markers[0].z)
    {
        previews.remaining = 60u;
        if (mission_targets.markers[0].x == previews.last_x && mission_targets.markers[0].z == previews.last_z)
        {
            uint32 elapsed = previews.elapsed, tick = frame_ticks;
            if (((sint32)elapsed < 15 && (sint32)(elapsed + tick) >= 15) || ((sint32)elapsed < 30 && (sint32)(elapsed + tick) >= 30) || ((sint32)elapsed < 45 && (sint32)(elapsed + tick) >= 45))
            {
                sound_play(27u, 2048u, 255u, NULL);
                elapsed = previews.elapsed;
            }
            if ((sint32)elapsed < 50)
                previews.elapsed = elapsed + frame_ticks;
        }
        else
        {
            if (previews.last_x)
            {
                sound_play(27u, 2048u, 255u, NULL);
                previews.elapsed = 0u;
            }
            else
                previews.elapsed = 50u;
            previews.last_x = mission_targets.markers[0].x;
            previews.last_z = mission_targets.markers[0].z;
        }
        uint32 angle = (vector_bearing(previews.last_x - r_u32(0x800A7E14u), previews.last_z - r_u32(0x800A7E20u)) - r_u16(0x800A8518u) + 2048u) & 4095u;
        sint32 signed_angle = (sint16)(angle >= 2049u ? angle | 0xF000u : angle);
        uint32 target = (uint32)((signed_angle + 512) >> 10) << 10;
        uint32 current = previews.target_yaw, delta = (current - target) & 4095u;
        sint32 difference = (sint16)(delta >= 2049u ? delta | 0xF000u : delta);
        sint32 step = (sint32)((frame_ticks << 16) << 6) >> 16;
        if (difference < 0)
        {
            if (difference < -step)
                target = current + (uint32)step;
        }
        else if (step < difference)
            target = current - (uint32)step;
        previews.target_yaw = (uint16)target;
    }
    else
    {
        uint32 remaining = previews.remaining;
        if ((sint32)remaining <= 0)
            return;
        previews.remaining = remaining - frame_ticks;
    }
    MODEL_PREVIEW preview = {{0, 0, 500}, {200, previews.target_yaw, 0}};
    draw_model_preview(&preview, scene_model_id(226), game_display.ordering, 70u, 0u, (uint32)-88);
}

void reset_target_indicator(void)
{
    FUNCTION_MARKER(0x80031754u, "1.EXE");
    previews.remaining = previews.elapsed = 0;
    previews.target_yaw = 0;
    previews.last_x = previews.last_z = 0;
}
