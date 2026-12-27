#include <stdlib.h>

#include "mission.h"
#include "game_trig.h"
#include "segment_collision.h"
#include "psx.h"
#include "player_state.h"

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
    FUNCTION_MARKER(0x80045280, "1.EXE");
    if (mission_targets.count < 128)
    {
        retain_object_block(&actor->block);
        mission_targets.actors[mission_targets.count++] = actor;
    }
}

void rebind_mission_targets(ACTOR *src, ACTOR *dst)
{
    for (uint32 i = 0; i < mission_targets.count; ++i)
    {
        if (mission_targets.actors[i] == src)
        {
            retain_object_block(&dst->block);
            mission_targets.actors[i] = dst;
            release_object_block(&src->block);
        }
    }
}

void reset_objectives(void)
{
    FUNCTION_MARKER(0x8004525C, "1.EXE");
    mission_targets.delay = 2;
    mission_targets.primary_distance = mission_targets.secondary_distance = 655360;
    mission_targets.primary = mission_targets.secondary = 0;
}

static uint32 player_distance(const ACTOR *actor)
{
    const WORLD_VECTOR *player = &mission_targets.player->draw.pos;
    return vector_len(player->ux - actor->draw.pos.ux, player->uz - actor->draw.pos.uz);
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
    FUNCTION_MARKER(0x800451B4, "1.EXE");
    track_objective(actor, &mission_targets.primary, &mission_targets.primary_distance);
}

void track_secondary_objective(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004510C, "1.EXE");
    track_objective(actor, &mission_targets.secondary, &mission_targets.secondary_distance);
}

ACTOR *nearest_opponent(ACTOR *actor, uint32 range)
{
    FUNCTION_MARKER(0x8004BAA4, "1.EXE");
    ACTOR *best = NULL;
    for (uint32 i = 0; i < mission_targets.count; ++i)
    {
        ACTOR *other = mission_targets.actors[i];
        if (actor->team == other->team || !other->mission_active)
            continue;
        WORLD_VECTOR *pos = &actor->draw.pos;
        WORLD_VECTOR *target = &other->draw.pos;
        uint32 distance = vector_len(target->ux - pos->ux, target->uz - pos->uz);
        if ((sint32)distance < (sint32)range && (uint16)seg_clear_path(target, pos, 0))
        {
            range = distance;
            best = other;
        }
    }
    return best;
}

static void set_marker(uint32 idx, const ACTOR *actor)
{
    mission_targets.markers[idx].x = actor ? actor->draw.pos.ux : 0;
    mission_targets.markers[idx].z = actor ? actor->draw.pos.uz : 0;
}

void update_mission_targets(void)
{
    FUNCTION_MARKER(0x800314A8, "1.EXE");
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
        sint32 distance = player_distance(actor);
        uint32 grp = actor->team == 1 ? 0 : 1;
        if (actor->flags & 8 && distance < nearest[grp])
        {
            chosen[grp] = actor;
            nearest[grp] = distance;
        }
    }
    set_marker(1, chosen[0]);
    set_marker(2, chosen[1]);
    if ((sint32)messages.countdown > 0)
        --messages.countdown;
    if (!messages.countdown)
    {
        messages.countdown = 0xFFFFFFFF;
        ++messages.grp;
    }
}

uint32 mission_marker_angle(uint32 idx)
{
    FUNCTION_MARKER(0x80057CB8, "1.EXE");
    if (idx >= 3)
        abort();
    return vector_bearing(mission_targets.markers[idx].x - player_state.pos.ux, mission_targets.markers[idx].z - player_state.pos.uz) - (player_state.heading + 1024) & 4095;
}
