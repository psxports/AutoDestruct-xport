#include <stdlib.h>
#include <stddef.h>
#include <string.h>

#include "time_trial.h"
#include "player_state.h"
#include "map_objects.h"
#include "psx.h"
#include "mission.h"

_Static_assert(sizeof(MISSION_HEADER) == 144 && offsetof(MISSION_HEADER, timed) == 102, "mission header");

MISSION_HEADER mission_data = {.lane_sign = 1};
sint16 mission_result, mission_gates[4];
uint32 player_credits, mission_credits;

void load_mission_header(const void *src)
{
    memcpy(&mission_data, src, sizeof mission_data);
    if (mission_data.version != 192 || mission_data.max_id < 0 || mission_data.rec_count < 0 || mission_data.rec_count > mission_data.max_id + 2)
        abort();
}

void check_mission_result(uint32 side)
{
    FUNCTION_MARKER(0x80044F8C, "1.EXE");
    if (mission_result)
        return;
    if (side > 1)
        abort();
    if (mission_gates[side] > 0 && (mission_data.timed[1][side] > 0 || mission_data.timed[0][side] > 0 || mission_data.objects[1][side] > 0 || mission_data.objects[0][side] > 0 || mission_data.vehicles[1][side] > 0 || mission_data.vehicles[0][side] > 0 || mission_data.volumes[1][side] > 0 || mission_data.volumes[0][side] > 0))
        return;
    if (side)
    {
        mission_result = 2;
        return;
    }
    mission_result = 1;
    if (time_trial.active)
    {
        capture_trial_time();
        compare_trial_time();
        if (!time_trial.new_rec)
            mission_result = 2;
    }
    player_credits += mission_data.bonus;
    capture_player_rec();
}

typedef struct
{
    sint16 id, count, entries[];
} MISSION_LIST;

typedef struct
{
    ACTOR *actor;
    MISSION_MESSAGE *message;
    MISSION_LIST *list;
} MISSION_SLOT;

typedef struct
{
    OBJECT_BLOCK block;
    uint32 count;
    MISSION_SLOT slots[];
} MISSION_REGISTRY;

static MISSION_REGISTRY *registry;

void clear_mission_registry(void)
{
    reset_messages();
    if (!registry)
        return;
    for (uint32 i = 0; i < registry->count; ++i)
    {
        ACTOR *actor = registry->slots[i].actor;
        if (actor)
            release_object_block(&actor->block);
    }
    registry = NULL;
}

void create_mission_registry(uint32 count, int with_tags)
{
    if (!count || count > 32769)
        abort();
    clear_mission_registry();
    registry = (MISSION_REGISTRY *)allocate_object_block(count * 4, sizeof(*registry) + count * sizeof(MISSION_SLOT));
    if (!registry)
        abort();
    registry->count = count;
    // preserve the allocation order of the original tag table
    if (with_tags && !allocate_object_block(count, sizeof(OBJECT_BLOCK)))
        abort();
}

static MISSION_SLOT *mission_slot(sint32 id)
{
    if (!registry || (uint32)id >= registry->count)
        abort();
    return &registry->slots[id];
}

void bind_mission_actor(sint32 id, ACTOR *actor)
{
    MISSION_SLOT *slot = mission_slot(id);
    if (slot->message || slot->list)
        abort();
    retain_object_block(&actor->block);
    if (slot->actor)
        release_object_block(&slot->actor->block);
    slot->actor = actor;
}

void replace_mission_actor(ACTOR *src, ACTOR *dst)
{
    for (sint32 i = 0; i < mission_data.rec_count; ++i)
    {
        if (mission_slot(i)->actor == src)
            bind_mission_actor(i, dst);
    }
}

ACTOR *mission_actor(sint32 id)
{
    ACTOR *actor = mission_slot(id)->actor;
    if (!actor)
        abort();
    return actor;
}

MISSION_MESSAGE *mission_message(sint32 id)
{
    MISSION_MESSAGE *message = mission_slot(id)->message;
    if (!message)
        abort();
    return message;
}

_Static_assert(offsetof(MISSION_MESSAGE, text) == 19, "message payload");

uint32 bind_mission_message(void *rec, uint32 available)
{
    MISSION_MESSAGE *message = rec;
    if (available < sizeof(*message) || message->bytes < 20 || (uint32)message->bytes > available || !memchr(message->text, 0, message->bytes - 19))
        abort();
    MISSION_SLOT *slot = mission_slot(message->id);
    if (slot->actor || slot->message || slot->list)
        abort();
    message->state = 0;
    slot->message = message;
    return message->bytes;
}

uint32 bind_mission_list(void *rec, uint32 available)
{
    MISSION_LIST *list = rec;
    if (available < sizeof(*list) || list->count < 0)
        abort();
    uint32 bytes = 4 + 2 * (list->count + (list->count & 1));
    if (bytes > available)
        abort();
    MISSION_SLOT *slot = mission_slot(list->id);
    if (slot->actor || slot->message || slot->list)
        abort();
    slot->list = list;
    return bytes;
}

void place_mission_actor(ACTOR *actor, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8004F340, "1.EXE");
    WORLD_VECTOR *point = &actor->draw.pos;
    point->ux = pos->ux;
    point->uz = pos->uz;
    point->uy = ((sint16)pos->uy);
    point->uy = 0 - terrain_height(point, NULL, NULL, NULL);
}

void reset_mission_state(void)
{
    FUNCTION_MARKER(0x8004F8E4, "1.EXE");
    messages.changed = 1;
    mission_targets.delay = 1;
    reset_messages();
    mission_targets.primary = 0;
    mission_targets.secondary = 0;
    mission_seconds = 0;
    pickups.seconds = 0;
    mission_time_override = 0;
    pickups.extra = 0;
    clear_mission_targets();
    mission_targets.primary_distance = 0xA0000;
    mission_targets.secondary_distance = 0xA0000;
}
