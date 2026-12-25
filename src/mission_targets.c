#include "mission.h"
#include "game_trig.h"
#include "segment_collision.h"
#include "psx.h"
#include <stdlib.h>

MISSION_TARGETS mission_targets;

void set_mission_player(ACTOR *player)
{
    if (player)
        retain_object_block(&player->block);
    if (mission_targets.player)
        release_object_block(&mission_targets.player->block);
    mission_targets.player = player;
}

void clear_mission_targets(void)
{
    set_mission_player(NULL);
    for (uint32 i = 0; i < mission_targets.count; ++i)
    {
        release_object_block(&mission_targets.actors[i]->block);
        mission_targets.actors[i] = NULL;
    }
    mission_targets.count = 0;
}

void add_mission_target(ACTOR *actor)
{
    FUNCTION_MARKER(0x80045280u, "1.EXE");
    if (mission_targets.count < 128)
    {
        retain_object_block(&actor->block);
        mission_targets.actors[mission_targets.count++] = actor;
    }
}

void rebind_mission_targets(ACTOR *source, ACTOR *destination)
{
    for (uint32 i = 0; i < mission_targets.count; ++i)
    {
        if (mission_targets.actors[i] == source)
        {
            retain_object_block(&destination->block);
            mission_targets.actors[i] = destination;
            release_object_block(&source->block);
        }
    }
}

void reset_objectives(void)
{
    FUNCTION_MARKER(0x8004525Cu, "1.EXE");
    mission_targets.delay = 2;
    mission_targets.primary_distance = mission_targets.secondary_distance = 655360;
    mission_targets.primary = mission_targets.secondary = 0;
}

static uint32 player_distance(const ACTOR *actor)
{
    const uint32 *player = mission_targets.player->draw.position;
    return vector_length(player[0] - actor->draw.position[0], player[2] - actor->draw.position[2]);
}

static void track_objective(ACTOR *actor, sint16 *id, uint32 *nearest)
{
    if (mission_targets.delay <= 0 && *id)
        return;
    if (actor->mission_id < 0 || actor->mission_id > mission_data.max_id)
        return;
    uint32 distance = player_distance(actor);
    if ((sint32)distance < (sint32)*nearest)
    {
        *nearest = distance;
        *id = actor->mission_id;
    }
}

void track_primary_objective(ACTOR *actor)
{
    FUNCTION_MARKER(0x800451B4u, "1.EXE");
    track_objective(actor, &mission_targets.primary, &mission_targets.primary_distance);
}

void track_secondary_objective(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004510Cu, "1.EXE");
    track_objective(actor, &mission_targets.secondary, &mission_targets.secondary_distance);
}

ACTOR *nearest_opponent(ACTOR *actor, uint32 range)
{
    FUNCTION_MARKER(0x8004BAA4u, "1.EXE");
    ACTOR *best = NULL;
    for (uint32 i = 0; i < mission_targets.count; ++i)
    {
        ACTOR *other = mission_targets.actors[i];
        if (actor->team == other->team || !other->mission_active)
            continue;
        uint32 *position = actor->draw.position;
        uint32 *target = other->draw.position;
        uint32 distance = vector_length(target[0] - position[0], target[2] - position[2]);
        if ((sint32)distance < (sint32)range && (uint16)segment_clear_path(target, position, 0))
        {
            range = distance;
            best = other;
        }
    }
    return best;
}

static void set_marker(uint32 index, const ACTOR *actor)
{
    mission_targets.markers[index].x = actor ? actor->draw.position[0] : 0;
    mission_targets.markers[index].z = actor ? actor->draw.position[2] : 0;
}

void update_mission_targets(void)
{
    FUNCTION_MARKER(0x800314A8u, "1.EXE");
    if (mission_targets.delay >= 0 || !mission_targets.primary || !mission_targets.secondary)
    {
        sint16 id = mission_targets.primary ? mission_targets.primary : mission_targets.secondary;
        set_marker(0, id ? mission_actor(id) : NULL);
        if (mission_targets.delay > 0)
            --mission_targets.delay;
    }

    ACTOR *chosen[2] = {NULL, NULL};
    sint32 nearest[2] = {655360, 655360};
    for (uint32 i = 1; i < mission_targets.count; ++i)
    {
        ACTOR *actor = mission_targets.actors[i];
        if (!actor->mission_active || !(actor->flags & 1))
            continue;
        sint32 distance = (sint32)player_distance(actor);
        uint32 group = actor->team == 1 ? 0 : 1;
        if ((actor->flags & 8) && distance < nearest[group])
        {
            chosen[group] = actor;
            nearest[group] = distance;
        }
    }
    set_marker(1, chosen[0]);
    set_marker(2, chosen[1]);
    if ((sint32)messages.countdown > 0)
        --messages.countdown;
    if (!messages.countdown)
    {
        messages.countdown = 0xFFFFFFFFu;
        ++messages.group;
    }
}

uint32 mission_marker_angle(uint32 index)
{
    FUNCTION_MARKER(0x80057CB8u, "1.EXE");
    if (index >= 3)
        abort();
    uint32 x = mission_targets.markers[index].x - r_u32(0x800A7E14u);
    uint32 z = mission_targets.markers[index].z - r_u32(0x800A7E20u);
    return (vector_bearing(x, z) - (r_u32(0x800A8518u) + 1024u)) & 4095u;
}
