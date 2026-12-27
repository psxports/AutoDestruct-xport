#include <stdlib.h>

#include "psx.h"
#include "mission.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "actor_animation.h"
#include "sprite_effects.h"
#include "game_trig.h"
#include "sound_voices.h"
#include "segment_collision.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "road_network.h"
#include "game_time.h"
#include "map_window.h"
#include "map_objects.h"
#include "ambient_spawn.h"
#include "game_random.h"

uint32 ambient_spawn_count;

typedef struct
{
    uint8 x;
    uint8 z;
} CELL_OFFSET;

static const CELL_OFFSET spawn_offsets[28] = {
    {3,  4 },
    {3,  5 },
    {3,  6 },
    {3,  7 },
    {3,  8 },
    {3,  9 },
    {4,  3 },
    {4,  4 },
    {4,  9 },
    {4,  10},
    {5,  3 },
    {5,  10},
    {6,  3 },
    {6,  10},
    {7,  3 },
    {7,  10},
    {8,  3 },
    {8,  10},
    {9,  3 },
    {9,  4 },
    {9,  9 },
    {9,  10},
    {10, 4 },
    {10, 5 },
    {10, 6 },
    {10, 7 },
    {10, 8 },
    {10, 9 },
};

static const uint8 spawn_models[6][10] = {
    {197, 195, 198, 198, 199, 199, 206, 206, 207, 207},
    {200, 84,  201, 201, 202, 202, 206, 206, 207, 207},
    {200, 84,  201, 201, 202, 202, 208, 208, 80,  80 },
    {203, 195, 204, 204, 205, 205, 81,  81,  82,  82 },
    {203, 83,  204, 204, 205, 205, 206, 206, 207, 207},
    {197, 196, 198, 198, 199, 199, 208, 208, 80,  80 },
};

static uint32 scan_spawn_candidates(uint32 list, uint32 count, uint32 ordinal, uint16 *sel)
{
    uint32 found = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id = map_objects.lists[list + i];
        if (id == REMOVED_PLACEMENT)
            continue;
        uint32 code = map_objects.recs[id].type;
        const uint16 *allowed = map_objects.spawn_types;
        for (;;)
        {
            uint32 tag = *allowed++;
            if (tag == 0xFFFF)
                break;
            if ((tag & 0x7FFF) == code)
            {
                if (sel && found == ordinal)
                {
                    *sel = (uint16)(id | tag & 0x8000);
                    return 1;
                }
                // only the current tag scan stops at match sixteen
                if (++found == 16u)
                    break;
            }
        }
    }
    return sel ? 0 : found;
}

static uint32 choose_spawn_pos(WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x800418E4, "1.EXE");
    const CELL_OFFSET *offset = &spawn_offsets[game_random() % 28];
    uint32 x = offset->x + map_window.x;
    uint32 z = offset->z + map_window.z;
    uint32 list, count, rng;
    uint16 sel;
    if (x >= 80 || z >= 80)
        return 0;
    list = map_cell_at(80 * z + x)->placements[0];
    if (!list)
        return 0;
    count = placement_list_count(list);
    uint32 found = scan_spawn_candidates(list, count, 0, NULL);
    if (!found || !scan_spawn_candidates(list, count, game_random() % found, &sel))
        return 0;
    const MAP_PLACEMENT *rec = &map_objects.recs[sel & 0x7FFF];
    pos->ux = x << 12 | rec->x_flags & 0xFFF;
    pos->uz = z << 12 | rec->z_flags & 0xFFF;
    pos->uy = -(rec->height + 64);
    if (!(game_random() & 3) || !(sel & 0x8000))
        return 2;
    WORLD_VECTOR old_pos = *pos;
    if (game_random() & 1)
    {
        pos->ux = pos->ux + ((game_random() & 4) ? 0 - 4000u : 4000);
        rng = game_random();
        pos->uz = pos->uz - 512 + (rng & 0x3FF);
    }
    else
    {
        pos->uz = pos->uz + ((game_random() & 4) ? 0 - 4000u : 4000);
        rng = game_random();
        pos->ux = pos->ux - 512 + (rng & 0x3FF);
    }
    if (seg_clear_path(&old_pos, pos, 1) << 16)
        return 0;
    pos->ux += ((sint16)(old_pos.ux >> 8));
    pos->uz += ((sint16)(old_pos.uz >> 8));
    return 1;
}

static void pedestrian_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80040E64, "1.EXE");
    *angles = (MODEL_ANGLES){0, actor->pedestrian.heading, 0};
}

static void pedestrian_apply_vel(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80040E78, "1.EXE");
    actor->pedestrian.vel.ux = motion->x >> 16;
    actor->pedestrian.vel.uy = 0;
    actor->pedestrian.vel.uz = motion->z >> 16;
}

static void pedestrian_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    actor_stationary(actor);
}

static const ACTOR_METHODS pedestrian_methods = {.speed = actor_stationary, .heading = actor_stationary, .orientation = pedestrian_orientation, .vel = pedestrian_vel, .apply_vel = pedestrian_apply_vel};

static void pedestrian_choose_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040F94, "1.EXE");
    const WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR start = *pos;
    WORLD_VECTOR end = *pos;
    if (actor->pedestrian.next_heading)
    {
        actor->pedestrian.heading = actor->pedestrian.next_heading;
        actor->pedestrian.next_heading = 0;
    }
    uint32 angle = actor->pedestrian.heading & 4095;
    end.ux += game_sine[angle] >> 1;
    end.uz += game_cosine[angle] >> 1;
    if (clip_seg_to_map(&start, &end) << 16)
    {
        uint16 heading = (uint16)vector_bearing(start.ux, start.uz);
        game_random();
        actor->pedestrian.next_heading = (uint16)(heading - 1024);
        if (!actor->pedestrian.next_heading)
            actor->pedestrian.next_heading = 1;
    }
    sint32 distance = vector_len(end.ux - pos->ux, end.uz - pos->uz);
    actor->pedestrian.distance = distance > 32767 ? 32767 : (sint16)distance;
}

static void pedestrian_wait_for_removal(ACTOR *actor)
{
    FUNCTION_MARKER(0x800416CC, "1.EXE");
    if (actor->visibility < 2)
    {
        --ambient_spawn_count;
        deactivate_actor(actor);
    }
}

static void pedestrian_move(ACTOR *actor, uint16 *tag)
{
    FUNCTION_MARKER(0x800410E4, "1.EXE");
    static uint32 last_motion;
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR *vel = &actor->pedestrian.vel;
    WORLD_VECTOR prev = *pos;
    WORLD_VECTOR origin = *pos;
    if (actor->anim.state != 3)
    {
        if (actor->trigger == 255)
        {
            actor->trigger = 0;
            actor->anim.state = 3;
            actor->anim.time = 0;
            actor->pedestrian.heading = (uint16)(vector_bearing(vel->ux, vel->uz) + 2048);
            sound_play(actor->parts[0].model == scene_model_id(84) ? 44 : 45, 2048, 255, &prev);
        }
        else if (actor->trigger == 128 && actor->anim.state != 4)
        {
            actor->trigger = 0;
            pedestrian_choose_heading(actor);
            actor->anim.time = 0;
            actor->anim.state = 5;
        }
    }
    uint32 state = actor->anim.state;
    if (state != 7)
        actor->anim.time += frame_ticks << 15;
    if (state == 3)
    {
        if ((sint32)actor->anim.time < (sint32)(anim_duration(3) << 16))
        {
            pos->ux += vel->ux * frame_ticks;
            pos->uz += vel->uz * frame_ticks;
            vel->ux = (sint32)(vel->ux * 4) / 5;
            vel->uz = (sint32)(vel->uz * 4) / 5;
            if (clip_seg_to_map(&origin, pos) << 16)
                reflect_motion(origin.ux, origin.uz, &vel->ux, &vel->uz);
        }
        else
        {
            actor->anim.time -= frame_ticks << 15;
            actor->update = pedestrian_wait_for_removal;
            pos->uy = 0 - terrain_height(pos, NULL, tag, NULL) - 50;
            if (pedestrian_effects)
                place_pedestrian_mark(actor);
            pos->uy = 0 - terrain_height(pos, NULL, tag, NULL) - anim_height(last_motion, actor->anim.time);
            if (pedestrian_effects)
                spr_start_rising_marker(actor);
        }
    }
    else
    {
        uint32 duration = anim_duration(state) << 16;
        if ((sint32)actor->anim.time >= (sint32)duration)
        {
            actor->anim.time = state == 4 ? 0 : actor->anim.time - duration;
            actor->anim.state = 7;
        }
        state = actor->anim.state;
        uint32 step = anim_speed(state) * frame_ticks;
        uint32 angle = actor->pedestrian.heading & 4095;
        pos->ux += (sint32)(step * game_sine[angle]) >> 12;
        pos->uz += (sint32)(step * game_cosine[angle]) >> 12;
    }
    actor->pedestrian.distance = (sint16)(actor->pedestrian.distance - anim_speed(state) * frame_ticks);
    last_motion = state;
    pos->uy = 0 - terrain_height(pos, NULL, tag, NULL) - anim_height(last_motion, actor->anim.time);
    anim_pose(actor, actor->pedestrian.heading & 4095);
    if (actor->anim.state != 3 || (sint32)actor->anim.time <= (sint32)((anim_duration(3) / 2) << 16))
        queue_actor_contact(actor, 200, 3, 1, &prev);
}

static void update_pedestrian(ACTOR *actor)
{
    FUNCTION_MARKER(0x80041604, "1.EXE");
    uint16 tag = 0;
    if (actor->visibility < 5)
        actor->flags &= 0x7D;
    else
    {
        pedestrian_move(actor, &tag);
        actor->flags |= 0x82;
    }
    if (actor->visibility < 2 || tag == 6)
    {
        --ambient_spawn_count;
        deactivate_actor(actor);
        return;
    }
    if (actor->pedestrian.distance < 201)
        pedestrian_choose_heading(actor);
}

static sint32 spawn_ambient_actor(void)
{
    FUNCTION_MARKER(0x80041710, "1.EXE");
    WORLD_VECTOR pos;
    if (!choose_spawn_pos(&pos))
        return -1;
    ACTOR *actor = create_model_actor(452);
    uint32 kind = game_random() % 6;
    actor->update = update_pedestrian;
    actor->draw.pos = pos;
    actor->draw.model = scene_model_id(spawn_models[kind][0]);
    actor->flags |= 2;
    actor->draw.depth_bias = 8;
    set_identity_rot(&actor->draw.rot);
    for (uint32 i = 0; i < 9; ++i)
    {
        actor->parts[i].model = scene_model_id(spawn_models[kind][i + 1]);
        actor->parts[i].depth_bias = 8;
    }
    set_identity_rot(&actor->parts[9].rot);
    actor->parts[9].depth_bias = 8;
    actor->health = 0xFFFF;
    actor->methods = &pedestrian_methods;
    actor->anim.state = 7;
    actor->parts[9].model = scene_model_id(85);
    actor->pedestrian.heading = game_random() & 4095;
    attach_actor_models(actor, 10);
    return 0;
}

TRAFFIC_SCAN traffic_scan;

void reset_traffic_scan(uint32 stationary_frames)
{
    FUNCTION_MARKER(0x800577F4, "1.EXE");
    if (!stationary_frames)
    {
        traffic_scan.cursor = 0;
        traffic_scan.count = 0;
    }
}

uint32 scan_traffic_nodes(void)
{
    FUNCTION_MARKER(0x800576B0, "1.EXE");
    uint32 total = roads.node_count;
    uint32 budget = 0;
    while (traffic_scan.cursor < total)
    {
        const ROAD_NODE *rec = road_node(traffic_scan.cursor);
        uint32 x = rec->pos & 0x3FF;
        if (x && !(rec->flags & 0x400))
        {
            uint32 column = (x >> 3) - map_window.x;
            uint32 row = (rec->pos >> 13 & 127) - map_window.z;
            if (column < 14 && row < 14 && !cell_visibility[14 * row + column])
            {
                traffic_scan.candidates[traffic_scan.count++] = (uint16)traffic_scan.cursor;
                if (traffic_scan.count == 64)
                {
                    traffic_scan.cursor = total;
                    break;
                }
            }
        }
        // resume at the last inspected node when the budget expires
        if (budget == 16)
            break;
        ++traffic_scan.cursor;
        ++budget;
    }
    return traffic_scan.cursor == total;
}

void update_traffic_spawns(void)
{
    static const uint16 models[19] = {9, 10, 11, 12, 165, 10, 9, 10, 11, 12, 165, 9, 6, 7, 9, 10, 11, 12, 165};
    FUNCTION_MARKER(0x80057528, "1.EXE");
    uint32 count = traffic_scan.count;
    if (count)
    {
        static const uint8 rates[25] = {10, 10, 10, 16, 32, 48, 64, 64, 64, 64, 64, 64, 64, 64, 64, 0, 32, 32, 32, 32, 32, 32, 32, 32, 0};
        XASSERT(campaign_mission >= 1 && campaign_mission <= 25);
        if (!campaign_mission || campaign_mission > 25)
            abort();
        if (traffic_scan.active < (count * rates[campaign_mission - 1]) >> 5)
        {
            uint32 model = (game_random() & 65535) % 19;
            uint32 ordinal = (game_random() & 1023) / (1024 / count);
            if (ordinal < count && !spawn_traffic_vehicle(traffic_scan.candidates[ordinal], models[model]))
                ++traffic_scan.active;
        }
    }
    traffic_scan.elapsed += frame_ticks;
    if (ambient_spawn_count < 10 && !spawn_ambient_actor())
        ++ambient_spawn_count;
    uint32 result = pickups.cash;
    pickups.cash = 0;
    pickups.prev_cash = result;
}

void reset_traffic_count(void)
{
    FUNCTION_MARKER(0x800510D0, "1.EXE");
    traffic_scan.active = 0;
}
