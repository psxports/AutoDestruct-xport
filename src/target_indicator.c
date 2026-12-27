#include "psx.h"
#include "player_state.h"
#include "mission.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "scene_models.h"
#include "map_objects.h"
#include "game_display.h"
#include "game_time.h"
#include "game_trig.h"

uint32 marker_bearing(uint32 kind)
{
    FUNCTION_MARKER(0x800582D4, "1.EXE");
    const MAP_MARKER *best = map_objects.markers;
    sint32 distance = 10000;
    XASSERT(map_objects.marker_count);
    for (uint32 i = 0; i < map_objects.marker_count; ++i)
    {
        const MAP_MARKER *entry = &map_objects.markers[i];
        if ((uint32)entry->kind == kind)
        {
            sint32 cur = scaled_vector_len(player_state.pos.z / 8 - entry->z, player_state.pos.x / 8 - entry->x);
            if (cur < distance)
            {
                distance = cur;
                best = entry;
            }
        }
    }
    return vector_bearing(8 * best->x - player_state.pos.ux, 8 * best->z - player_state.pos.uz) - player_state.heading - 1024 & 4095;
}

void draw_target_indicator(void)
{
    FUNCTION_MARKER(0x80031770, "1.EXE");
    if (mission_targets.markers[0].x && mission_targets.markers[0].z)
    {
        previews.remaining = 60;
        if (mission_targets.markers[0].x == previews.last_x && mission_targets.markers[0].z == previews.last_z)
        {
            uint32 elapsed = previews.elapsed, tick = frame_ticks;
            if ((sint32)elapsed < 15 && (sint32)(elapsed + tick) >= 15 || (sint32)elapsed < 30 && (sint32)(elapsed + tick) >= 30 || (sint32)elapsed < 45 && (sint32)(elapsed + tick) >= 45)
            {
                sound_play(27, 2048, 255, NULL);
                elapsed = previews.elapsed;
            }
            if ((sint32)elapsed < 50)
                previews.elapsed = elapsed + frame_ticks;
        }
        else
        {
            if (previews.last_x)
            {
                sound_play(27, 2048, 255, NULL);
                previews.elapsed = 0;
            }
            else
                previews.elapsed = 50;
            previews.last_x = mission_targets.markers[0].x;
            previews.last_z = mission_targets.markers[0].z;
        }
        uint32 angle = vector_bearing(previews.last_x - player_state.pos.ux, previews.last_z - player_state.pos.uz) - (uint16)player_state.heading + 2048 & 4095;
        uint32 target = (uint32)((((sint16)(angle >= 2049 ? angle | 0xF000 : angle)) + 512) >> 10) << 10;
        uint32 cur = previews.target_yaw, delta = cur - target & 4095;
        sint32 difference = (sint16)(delta >= 2049 ? delta | 0xF000 : delta);
        sint32 step = (sint32)((frame_ticks << 16) << 6) >> 16;
        if (difference < 0)
        {
            if (difference < -step)
                target = cur + step;
        }
        else if (step < difference)
            target = cur - step;
        previews.target_yaw = (uint16)target;
    }
    else
    {
        if ((sint32)previews.remaining <= 0)
            return;
        previews.remaining -= frame_ticks;
    }
    MODEL_PREVIEW preview = {
        {0,   0,                   500},
        {200, previews.target_yaw, 0  }
    };
    draw_model_preview(&preview, scene_model_id(226), game_disp.ordering, 70, 0, (uint32)-88);
}

void reset_target_indicator(void)
{
    FUNCTION_MARKER(0x80031754, "1.EXE");
    previews.remaining = previews.elapsed = 0;
    previews.target_yaw = 0;
    previews.last_x = previews.last_z = 0;
}
