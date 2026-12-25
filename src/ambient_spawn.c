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
#include "native_call_dispatch.h"

uint32 ambient_spawn_count;

typedef struct
{
    uint8 x;
    uint8 z;
} CELL_OFFSET;

static const CELL_OFFSET spawn_offsets[28] = {
    {3, 4}, {3, 5}, {3, 6}, {3, 7}, {3, 8}, {3, 9}, {4, 3},
    {4, 4}, {4, 9}, {4, 10}, {5, 3}, {5, 10}, {6, 3}, {6, 10},
    {7, 3}, {7, 10}, {8, 3}, {8, 10}, {9, 3}, {9, 4}, {9, 9},
    {9, 10}, {10, 4}, {10, 5}, {10, 6}, {10, 7}, {10, 8}, {10, 9},
};

static const uint8 spawn_models[6][10] = {
    {197, 195, 198, 198, 199, 199, 206, 206, 207, 207},
    {200, 84, 201, 201, 202, 202, 206, 206, 207, 207},
    {200, 84, 201, 201, 202, 202, 208, 208, 80, 80},
    {203, 195, 204, 204, 205, 205, 81, 81, 82, 82},
    {203, 83, 204, 204, 205, 205, 206, 206, 207, 207},
    {197, 196, 198, 198, 199, 199, 208, 208, 80, 80},
};

static uint32 scan_spawn_candidates(uint32 list, uint32 count, uint32 ordinal, uint16 *selected)
{
    uint32 found = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id = map_objects.lists[list + i];
        if (id == REMOVED_PLACEMENT)
            continue;
        uint32 code = map_objects.records[id].type;
        const uint16 *allowed = map_objects.spawn_types;
        for (;;)
        {
            uint32 tag = *allowed++;
            if (tag == 0xFFFFu)
                break;
            if ((tag & 0x7FFFu) == code)
            {
                if (selected && found == ordinal)
                {
                    *selected = (uint16)(id | (tag & 0x8000u));
                    return 1;
                }
                // only the current tag scan stops at match sixteen
                if (++found == 16u)
                    break;
            }
        }
    }
    return selected ? 0 : found;
}

static uint32 choose_spawn_position(uint32 *position)
{
    FUNCTION_MARKER(0x800418E4, "1.EXE");
    const CELL_OFFSET *offset = &spawn_offsets[game_random() % 28u];
    uint32 x = offset->x + map_window.x;
    uint32 z = offset->z + map_window.z;
    uint32 list, count, rng;
    uint16 selected;
    if (x >= 80u || z >= 80u)
        return 0u;
    list = map_cell_at(80u * z + x)->placements[0];
    if (!list)
        return 0u;
    count = placement_list_count(list);
    uint32 found = scan_spawn_candidates(list, count, 0, NULL);
    if (!found || !scan_spawn_candidates(list, count, game_random() % found, &selected))
        return 0;
    const MAP_PLACEMENT *record = &map_objects.records[selected & 0x7FFFu];
    position[0] = (x << 12) | (record->x_flags & 0xFFFu);
    position[2] = (z << 12) | (record->z_flags & 0xFFFu);
    position[1] = 0u - (record->height + 64u);
    if (!(game_random() & 3u) || !(selected & 0x8000u))
        return 2u;
    uint32 old_position[3] = {position[0], position[1], position[2]};
    if (game_random() & 1u)
    {
        position[0] = position[0] + ((game_random() & 4u) ? 0u - 4000u : 4000u);
        rng = game_random();
        position[2] = position[2] - 512u + (rng & 0x3FFu);
    }
    else
    {
        position[2] = position[2] + ((game_random() & 4u) ? 0u - 4000u : 4000u);
        rng = game_random();
        position[0] = position[0] - 512u + (rng & 0x3FFu);
    }
    if (segment_clear_path(old_position, position, 1u) << 16)
        return 0u;
    position[0] = position[0] + (uint32)(sint32)(sint16)(old_position[0] >> 8);
    position[2] = position[2] + (uint32)(sint32)(sint16)(old_position[2] >> 8);
    return 1u;
}

static void pedestrian_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80040E64u, "1.EXE");
    *angles = (MODEL_ANGLES){0, actor->pedestrian.heading, 0};
}

static void pedestrian_apply_velocity(ACTOR *actor, const uint32 *motion)
{
    FUNCTION_MARKER(0x80040E78u, "1.EXE");
    actor->pedestrian.velocity[0] = (uint32)((sint32)motion[0] >> 16);
    actor->pedestrian.velocity[1] = 0;
    actor->pedestrian.velocity[2] = (uint32)((sint32)motion[2] >> 16);
}

static void pedestrian_velocity(ACTOR *actor, uint32 *motion)
{
    (void)motion;
    actor_stationary(actor);
}

static const ACTOR_METHODS pedestrian_methods = {
    .speed = actor_stationary,
    .heading = actor_stationary,
    .orientation = pedestrian_orientation,
    .velocity = pedestrian_velocity,
    .apply_velocity = pedestrian_apply_velocity
};

static void pedestrian_choose_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040F94u, "1.EXE");
    const uint32 *position = actor->draw.position;
    uint32 start[3] = {position[0], position[1], position[2]};
    uint32 end[3] = {position[0], position[1], position[2]};
    if (actor->pedestrian.next_heading)
    {
        actor->pedestrian.heading = actor->pedestrian.next_heading;
        actor->pedestrian.next_heading = 0;
    }
    uint32 angle = actor->pedestrian.heading & 4095u;
    end[0] += (uint32)(game_sine[angle] >> 1);
    end[2] += (uint32)(game_cosine[angle] >> 1);
    if (clip_segment_to_map(start, end) << 16)
    {
        uint16 heading = (uint16)vector_bearing(start[0], start[2]);
        game_random();
        actor->pedestrian.next_heading = (uint16)(heading - 1024u);
        if (!actor->pedestrian.next_heading)
            actor->pedestrian.next_heading = 1;
    }
    sint32 distance = (sint32)vector_length(end[0] - position[0], end[2] - position[2]);
    actor->pedestrian.distance = distance > 32767 ? 32767 : (sint16)distance;
}

static void pedestrian_wait_for_removal(ACTOR *actor)
{
    FUNCTION_MARKER(0x800416CCu, "1.EXE");
    if (actor->visibility < 2)
    {
        --ambient_spawn_count;
        deactivate_actor(actor);
    }
}

static void pedestrian_move(ACTOR *actor, uint16 *tag)
{
    FUNCTION_MARKER(0x800410E4u, "1.EXE");
    static uint32 last_motion;
    uint32 *position = actor->draw.position;
    uint32 *velocity = actor->pedestrian.velocity;
    uint32 previous[3] = {position[0], position[1], position[2]};
    uint32 origin[3] = {position[0], position[1], position[2]};
    if (actor->animation.state != 3)
    {
        if (actor->trigger == 255)
        {
            actor->trigger = 0;
            actor->animation.state = 3;
            actor->animation.time = 0;
            actor->pedestrian.heading = (uint16)(vector_bearing(velocity[0], velocity[2]) + 2048u);
            sound_play(actor->parts[0].model == scene_model_id(84) ? 44u : 45u, 2048, 255, previous);
        }
        else if (actor->trigger == 128 && actor->animation.state != 4)
        {
            actor->trigger = 0;
            pedestrian_choose_heading(actor);
            actor->animation.time = 0;
            actor->animation.state = 5;
        }
    }
    uint32 state = actor->animation.state;
    if (state != 7)
        actor->animation.time += frame_ticks << 15;
    if (state == 3)
    {
        if ((sint32)actor->animation.time < (sint32)(animation_duration(3) << 16))
        {
            position[0] += velocity[0] * frame_ticks;
            position[2] += velocity[2] * frame_ticks;
            velocity[0] = (uint32)((sint32)(velocity[0] * 4u) / 5);
            velocity[2] = (uint32)((sint32)(velocity[2] * 4u) / 5);
            if (clip_segment_to_map(origin, position) << 16)
                reflect_motion(origin[0], origin[2], &velocity[0], &velocity[2]);
        }
        else
        {
            actor->animation.time -= frame_ticks << 15;
            actor->update = pedestrian_wait_for_removal;
            position[1] = 0u - terrain_height(position, NULL, tag, NULL) - 50u;
            if (pedestrian_effects)
                place_pedestrian_mark(actor);
            position[1] = 0u - terrain_height(position, NULL, tag, NULL) - animation_height(last_motion, actor->animation.time);
            if (pedestrian_effects)
                sprite_start_rising_marker(actor);
        }
    }
    else
    {
        uint32 duration = animation_duration(state) << 16;
        if ((sint32)actor->animation.time >= (sint32)duration)
        {
            actor->animation.time = state == 4 ? 0u : actor->animation.time - duration;
            actor->animation.state = 7;
        }
        state = actor->animation.state;
        uint32 step = animation_speed(state) * frame_ticks;
        uint32 angle = actor->pedestrian.heading & 4095u;
        position[0] += (uint32)((sint32)(step * (uint32)game_sine[angle]) >> 12);
        position[2] += (uint32)((sint32)(step * (uint32)game_cosine[angle]) >> 12);
    }
    actor->pedestrian.distance = (sint16)(actor->pedestrian.distance - animation_speed(state) * frame_ticks);
    last_motion = state;
    position[1] = 0u - terrain_height(position, NULL, tag, NULL) - animation_height(last_motion, actor->animation.time);
    animation_pose(actor, actor->pedestrian.heading & 4095u);
    if (actor->animation.state != 3 || (sint32)actor->animation.time <= (sint32)((animation_duration(3) / 2) << 16))
        queue_actor_contact(actor, 200, 3, 1, previous);
}

static void update_pedestrian(ACTOR *actor)
{
    FUNCTION_MARKER(0x80041604u, "1.EXE");
    uint16 tag = 0;
    if (actor->visibility < 5)
        actor->flags &= 0x7Du;
    else
    {
        pedestrian_move(actor, &tag);
        actor->flags |= 0x82u;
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

uint32 spawn_ambient_actor(void)
{
    FUNCTION_MARKER(0x80041710u, "1.EXE");
    uint32 position[3];
    if (!choose_spawn_position(position))
        return 0xFFFFFFFFu;
    ACTOR *actor = create_model_actor(452);
    uint32 kind = game_random() % 6u;
    actor->update = update_pedestrian;
    for (uint32 i = 0; i < 3; ++i)
    {
        actor->draw.position[i] = position[i];
    }
    actor->draw.model = scene_model_id(spawn_models[kind][0]);
    actor->flags |= 2;
    actor->draw.depth_bias = 8;
    set_identity_rotation(&actor->draw.rotation);
    for (uint32 i = 0; i < 9; ++i)
    {
        actor->parts[i].model = scene_model_id(spawn_models[kind][i + 1]);
        actor->parts[i].depth_bias = 8;
    }
    set_identity_rotation(&actor->parts[9].rotation);
    actor->parts[9].depth_bias = 8;
    actor->health = 0xFFFFu;
    actor->methods = &pedestrian_methods;
    actor->animation.state = 7;
    actor->parts[9].model = scene_model_id(85);
    actor->pedestrian.heading = game_random() & 4095u;
    attach_actor_models(actor, 10);
    return 0;
}

TRAFFIC_SCAN traffic_scan;

void reset_traffic_scan(uint32 stationary_frames)
{
    FUNCTION_MARKER(0x800577F4u, "1.EXE");
    if (!stationary_frames)
    {
        traffic_scan.cursor = 0;
        traffic_scan.count = 0;
    }
}

uint32 scan_traffic_nodes(void)
{
    FUNCTION_MARKER(0x800576B0u, "1.EXE");
    uint32 total = roads.node_count;
    uint32 budget = 0;
    while (traffic_scan.cursor < total)
    {
        const ROAD_NODE *record = road_node(traffic_scan.cursor);
        uint32 position = record->position;
        uint32 x = position & 0x3FFu;
        if (x && !(record->flags & 0x400u))
        {
            uint32 column = (x >> 3) - map_window.x;
            uint32 row = ((position >> 13) & 127u) - map_window.z;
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
    FUNCTION_MARKER(0x80057528u, "1.EXE");
    uint32 count = traffic_scan.count;
    if (count)
    {
        uint32 rate = r_u8(0x80090B83u + r_u32(0x800A854Cu));
        uint32 threshold = (count * rate) >> 5;
        if (traffic_scan.active < threshold)
        {
            uint32 model = (game_random() & 65535u) % 19u;
            uint32 ordinal = (game_random() & 1023u) / (1024u / count);
            if (ordinal < count && !spawn_traffic_vehicle(traffic_scan.candidates[ordinal], models[model]))
                ++traffic_scan.active;
        }
    }
    traffic_scan.elapsed += frame_ticks;
    if (ambient_spawn_count < 10u && !spawn_ambient_actor())
        ++ambient_spawn_count;
    uint32 result = pickups.cash;
    pickups.cash = 0u;
    pickups.previous_cash = result;
}
