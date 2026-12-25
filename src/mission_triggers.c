#include "mission.h"
#include "game_time.h"
#include "map_objects.h"
#include "psx.h"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    uint32 start[3], end[3];
    sint16 id, target, prerequisite, release_id;
    uint8 marked, enabled, reserved[2], role, require_slow;
    sint16 cancel, events[4];
} VOLUME_RECORD;

typedef struct
{
    sint16 id, unused;
    uint32 seconds;
    sint16 prerequisite, release_id;
    uint8 enabled, reserved[2], role, tail[8];
} TIMER_RECORD;

typedef struct
{
    sint16 id;
    uint8 blockers, reserved;
    sint16 release_id, unused;
} SWITCH_RECORD;

_Static_assert(sizeof(VOLUME_RECORD) == 48 && sizeof(TIMER_RECORD) == 24 && sizeof(SWITCH_RECORD) == 8, "mission triggers");

uint32 mission_seconds, mission_tick_rate;
sint16 mission_time_override;
static ACTOR *mission_timer;

uint32 mission_actor_cancelled(ACTOR *actor)
{
    FUNCTION_MARKER(0x80045DD4u, "1.EXE");
    sint8 blockers = (sint8)actor->blockers;
    if (blockers > 0)
        return 0;
    actor->flags = 1;
    actor->mission_active = 0;
    actor->mission_pending = blockers < -119;
    actor->blockers = 127;
    return 1;
}

uint32 send_result_message(ACTOR *actor)
{
    FUNCTION_MARKER(0x80045E18u, "1.EXE");
    if (!mission_result)
        return 0;
    if (mission_result == 1 || mission_result == 2)
    {
        uint8 event = (uint8)(mission_result + 1);
        queue_message(actor->events[event], actor->mission_id, event);
        actor->events[event] = -1;
    }
    return r_u32(0x800A9760u) == 0;
}

static int trigger_ready(ACTOR *actor)
{
    return (actor->prerequisite != -1 && !mission_actor(actor->prerequisite)->mission_pending) ||
           (sint8)actor->blockers <= 0;
}

void activate_mission_actor(ACTOR *actor, ACTOR_UPDATE update, int visible)
{
    FUNCTION_MARKER(0x8004557Cu, "1.EXE");
    if (!trigger_ready(actor))
        return;
    if (visible)
        actor->flags |= 2;
    actor->mission_active = 1;
    actor->prerequisite = -1;
    actor->update = update;
    actor->blockers = 1;
    queue_message(actor->events[0], actor->mission_id, 0);
}

static void release_trigger(ACTOR *actor)
{
    if (actor->release_id != -1)
    {
        ACTOR *other = mission_actor(actor->release_id);
        if (!other->mission_active)
        {
            --other->blockers;
            actor->release_id = -1;
        }
    }
}

static void update_switch(ACTOR *actor)
{
    FUNCTION_MARKER(0x80045F94u, "1.EXE");
    if ((sint8)actor->blockers <= 0)
    {
        actor->mission_pending = 0;
        release_trigger(actor);
        actor->update = idle_actor;
    }
}

static void complete_volume(ACTOR *actor, uint32 side)
{
    FUNCTION_MARKER(0x80046004u, "1.EXE");
    queue_message(actor->events[1], actor->mission_id, 1);
    actor->mission_pending = 0;
    release_trigger(actor);
    if (actor->volume.cancel != -1)
    {
        ACTOR *other = mission_actor(actor->volume.cancel);
        other->flags = 1;
        if (other->mission_active)
            other->blockers = 136;
        else
        {
            other->update = idle_actor;
            other->blockers = 1;
        }
        actor->volume.cancel = -1;
    }
    if (actor->mission_role && mission_actor(mission_targets.primary) == actor)
        reset_objectives();
    if (actor->mission_role == 1 || actor->mission_role == 2)
    {
        --mission_data.volumes[actor->mission_role - 1][side];
        check_mission_result(side);
    }
    actor->mission_active = 0;
    actor->update = idle_actor;
}

static void complete_unbound_volume(ACTOR *actor)
{
    FUNCTION_MARKER(0x800461BCu, "1.EXE");
    complete_volume(actor, 0);
}

static sint32 axis_distance(uint32 a, uint32 b)
{
    return (sint32)((sint32)(a - b) < 0 ? b - a : a - b);
}

static void update_volume(ACTOR *actor)
{
    FUNCTION_MARKER(0x800461DCu, "1.EXE");
    if (send_result_message(actor) || mission_actor_cancelled(actor))
    {
        if (actor->mission_role && mission_actor(mission_targets.primary) == actor)
            reset_objectives();
        actor->update = idle_actor;
        return;
    }
    ACTOR *target = mission_actor(actor->volume.target);
    if (!target->mission_active)
        return;
    if (actor->mission_role && !actor->volume.target)
        track_primary_objective(actor);
    const uint32 *point = target->draw.position;
    if (axis_distance(point[0], actor->draw.position[0]) > actor->volume.half_x ||
        axis_distance(point[2], actor->draw.position[2]) > actor->volume.half_z ||
        (sint32)point[1] > actor->volume.bottom || (sint32)point[1] < actor->volume.top)
        return;
    if (actor->volume.require_slow && (sint32)target->methods->speed(target) >= 8193)
        return;
    complete_volume(actor, mission_actor(actor->volume.target)->team == 1);
}

static void wait_for_volume(ACTOR *actor)
{
    FUNCTION_MARKER(0x800463F0u, "1.EXE");
    if (!send_result_message(actor))
        activate_mission_actor(actor, update_volume, 0);
}

static void wait_for_unbound_volume(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004644Cu, "1.EXE");
    if (!send_result_message(actor))
        activate_mission_actor(actor, complete_unbound_volume, 0);
}

static void finish_timer(ACTOR *actor)
{
    FUNCTION_MARKER(0x80047438u, "1.EXE");
    if (actor->timer.ticks > 0)
        --actor->timer.ticks;
    if (!actor->timer.ticks)
    {
        actor->timer.ticks = -1;
        actor->update = idle_actor;
    }
}

static void update_timer(ACTOR *actor)
{
    FUNCTION_MARKER(0x80047480u, "1.EXE");
    if (mission_actor_cancelled(actor))
    {
        actor->timer.ticks = 4;
        actor->mission_pending = 1;
        actor->update = finish_timer;
        return;
    }
    actor->timer.ticks -= frame_ticks;
    if (actor->timer.ticks < 0)
    {
        actor->timer.ticks += mission_tick_rate;
        if ((sint32)--actor->timer.seconds < 0)
        {
            mission_seconds = 0;
            actor->timer.seconds = 0;
            actor->mission_pending = actor->mission_active = 0;
            if (!actor->mission_role)
            {
                actor->prerequisite = -1;
                release_trigger(actor);
                actor->release_id = -1;
            }
            else if (actor->timer.global)
            {
                if (actor->timer.side <= 1)
                {
                    --mission_gates[0];
                    check_mission_result(actor->timer.side);
                }
            }
            else if (actor->mission_role <= 2)
            {
                --mission_data.timed[actor->mission_role - 1][1];
                check_mission_result(0);
            }
            actor->timer.ticks = 4;
            actor->update = finish_timer;
        }
    }
    if (actor->timer.global)
    {
        if (mission_time_override)
        {
            actor->timer.seconds = (uint32)mission_time_override;
            mission_time_override = 0;
        }
        mission_seconds = actor->timer.seconds;
    }
}

static void wait_for_timer(ACTOR *actor)
{
    FUNCTION_MARKER(0x80047670u, "1.EXE");
    if (trigger_ready(actor))
    {
        actor->mission_active = 1;
        actor->blockers = 1;
        actor->prerequisite = -1;
        actor->update = update_timer;
    }
}

void clear_mission_timer(void)
{
    if (mission_timer)
        release_object_block(&mission_timer->block);
    mission_timer = NULL;
}

void create_mission_timer(void)
{
    clear_mission_timer();
    if (!mission_data.time_limit)
        return;
    ACTOR *actor = create_model_actor(72);
    retain_object_block(&actor->block);
    mission_timer = actor;
    actor->mission_role = 1;
    actor->timer.global = 1;
    actor->timer.side = mission_data.time_limit < 0;
    actor->timer.seconds = actor->timer.side ? -mission_data.time_limit : mission_data.time_limit;
    actor->timer.ticks = (sint16)mission_tick_rate;
    actor->prerequisite = actor->release_id = -1;
    actor->mission_pending = 1;
    actor->mission_id = mission_data.max_id + 1;
    actor->update = wait_for_timer;
}

void add_mission_time(sint16 amount)
{
    mission_timer->timer.seconds += (uint32)amount;
}

static void init_volume(ACTOR *actor, const VOLUME_RECORD *record)
{
    uint32 *center = actor->draw.position;
    center[0] = (uint32)((sint32)(record->start[0] + record->end[0]) >> 1);
    center[2] = (uint32)((sint32)(record->start[2] + record->end[2]) >> 1);
    actor->volume.bottom = (sint16)record->start[1];
    actor->volume.top = (sint16)record->end[1];
    center[1] = (uint32)(sint16)((actor->volume.bottom + actor->volume.top) / 2);
    place_mission_actor(actor, center);
    center[1] += 136;
    if ((sint32)center[1] > 0)
        center[1] = 0;
    actor->volume.half_x = (sint32)(record->end[0] - record->start[0]) >> 1;
    actor->volume.half_z = (sint32)(record->end[2] - record->start[2]) >> 1;
    actor->volume.target = record->target;
    actor->volume.cancel = record->cancel;
    actor->volume.require_slow = record->require_slow;
    actor->update = record->target < 0 || record->target > mission_data.max_id ? wait_for_unbound_volume : wait_for_volume;
    actor->mission_id = record->id;
    actor->prerequisite = record->prerequisite;
    actor->release_id = record->release_id;
    actor->blockers = !record->enabled;
    actor->mission_role = record->role;
    actor->kind = record->role ? 13 : 5;
    if (record->marked)
        actor->flags |= 8;
    memcpy(actor->events, record->events, sizeof actor->events);
}

uint32 load_mission_trigger(uint32 kind, const void *record, uint32 available)
{
    uint32 size = kind == 3 ? sizeof(VOLUME_RECORD) : kind == 7 ? sizeof(TIMER_RECORD) : sizeof(SWITCH_RECORD);
    if (size > available)
        abort();
    ACTOR *actor = create_model_actor(72);
    actor->mission_pending = 1;
    if (kind == 3)
        init_volume(actor, record);
    else if (kind == 7)
    {
        const TIMER_RECORD *timer = record;
        actor->update = wait_for_timer;
        actor->mission_id = timer->id;
        actor->mission_role = timer->role;
        actor->timer.seconds = timer->seconds;
        actor->timer.ticks = (sint16)mission_tick_rate;
        actor->prerequisite = timer->prerequisite;
        actor->release_id = timer->release_id;
        actor->blockers = !timer->enabled;
    }
    else if (kind == 9)
    {
        const SWITCH_RECORD *item = record;
        actor->update = update_switch;
        actor->mission_id = item->id;
        actor->blockers = item->blockers;
        actor->release_id = item->release_id;
    }
    else
        abort();
    bind_mission_actor(actor->mission_id, actor);
    return size;
}
