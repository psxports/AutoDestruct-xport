#include <string.h>

#include "time_trial.h"
#include "mission.h"
#include "sound_voices.h"
#include "road_network.h"
#include "sinking.h"
#include "sprite_effects.h"
#include "psx.h"

void retire_mission_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80045510, "1.EXE");
    if (actor->ai.timer >= 0 && actor->ai.timer-- == 0)
    {
        actor->flags = 1;
        actor->update = idle_actor;
        actor->trail_emitter = NULL;
    }
}

static void release_vehicle_trigger(ACTOR *actor, int unconditional)
{
    if (actor->release_id == -1)
        return;
    ACTOR *owner = mission_actor(actor->release_id);
    if (unconditional || !owner->mission_active)
    {
        --owner->blockers;
        actor->release_id = -1;
    }
}

static void transfer_vehicle(ACTOR *dst, ACTOR *src)
{
    FUNCTION_MARKER(0x8004561C, "1.EXE");
    if (scene_actors.camera_target == src)
        select_camera_target(dst);
    if (scene_actors.mission_target == src)
        select_mission_target(dst);
    if (mission_targets.primary == src->mission_id)
        mission_targets.primary = dst->mission_id;
    if (mission_targets.secondary == src->mission_id)
        mission_targets.secondary = dst->mission_id;
    dst->mission_active = src->mission_active;
    dst->flags = dst->flags & 8 | src->flags & 0xF7;
    dst->draw = src->draw;
    dst->health = src->health;
    dst->armor = src->armor;
    dst->speed_x = src->speed_x;
    dst->speed_z = src->speed_z;
    dst->ai.yaw = src->ai.yaw;
    dst->ai.heading = src->ai.heading;
    dst->ai.pitch = src->ai.pitch;
    dst->ai.roll = src->ai.roll;
    dst->ai.steering = src->ai.steering;
    dst->ai.goal_x = src->ai.goal_x;
    dst->ai.goal_z = src->ai.goal_z;
    dst->ai.prev = dst->draw.pos;
    dst->ai.origin = src->ai.origin;
    dst->trail_emitter = src->trail_emitter;
    memcpy(dst->events, src->events, sizeof dst->events);
    dst->prerequisite = -1;
    dst->mission_role = src->mission_role;
    if (src->vehicle_type == 8 || src->vehicle_type == 9)
    {
        dst->altitude = src->altitude;
        dst->parts[0] = src->parts[0];
        dst->parts[1] = src->parts[1];
        sound_stop_loop(&src->voice);
    }
    else if (src->vehicle_type == 22)
    {
        memcpy(dst->parts, src->parts, sizeof dst->parts);
        dst->anim = src->anim;
        dst->trigger = 0;
    }
    else
    {
        if (src->vehicle_type == 7)
            dst->parts[0] = src->parts[0];
        else
            sound_stop_loop(&src->skid_voice);
        memcpy(dst->wheels, src->wheels, sizeof dst->wheels);
        dst->suspension = src->suspension;
        sound_stop_loop(&src->voice);
    }
    replace_mission_actor(src, dst);
    rebind_mission_targets(src, dst);
    dst->prev_id = -1;
    release_vehicle_trigger(src, 0);
    src->flags = 1;
    src->trail_emitter = NULL;
}

static ACTOR *active_vehicle_link(sint16 id, int forward)
{
    while (id != -1)
    {
        ACTOR *actor = mission_actor(id);
        if (id && actor->mission_active)
            return actor;
        id = forward ? actor->next_id : actor->prev_id;
    }
    return NULL;
}

static void finish_vehicle_transfer(ACTOR *actor, int release)
{
    actor->flags = 1;
    actor->blockers = 1;
    actor->mission_pending = 1;
    actor->mission_active = 0;
    if (release)
        release_vehicle_trigger(actor, 0);
    actor->ai.timer = 4;
    actor->update = retire_mission_vehicle;
}

int begin_mission_vehicle(ACTOR *actor, ACTOR_UPDATE update)
{
    FUNCTION_MARKER(0x80045AD8, "1.EXE");
    if (actor->prerequisite != -1 && !mission_actor(actor->prerequisite)->mission_pending || (sint8)actor->blockers <= 0)
    {
        if ((sint8)actor->blockers < -119)
        {
            actor->blockers = 127;
            actor->prerequisite = -1;
            actor->flags = 1;
            actor->mission_active = 0;
            actor->mission_pending = 1;
            actor->update = idle_actor;
            return 0;
        }
        actor->update = update;
        if (actor->prev_id == -1)
        {
            actor->mission_active = 1;
            actor->prerequisite = -1;
            actor->blockers = 1;
            actor->mission_pending = 1;
            actor->flags |= 2;
            queue_message(actor->events[0], actor->mission_id, 0);
            return 1;
        }
        ACTOR *src = active_vehicle_link(actor->prev_id, 0);
        if (!src)
            src = active_vehicle_link(actor->next_id, 1);
        if (src)
        {
            transfer_vehicle(actor, src);
            actor->prerequisite = -1;
            actor->blockers = 1;
            actor->mission_pending = 1;
        }
        finish_vehicle_transfer(src ? src : actor, src != NULL);
        return 1;
    }
    if (actor->prev_id == -1 && mission_result)
    {
        actor->flags |= 2;
        if (mission_result == 1 || mission_result == 2)
        {
            uint8 event = (uint8)(mission_result + 1);
            queue_message(actor->events[event], actor->mission_id, event);
            actor->events[event] = -1;
        }
    }
    return 0;
}

static int advance_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80045EB0, "1.EXE");
    if (actor->next_id == -1)
    {
        actor->ai.target = 0;
        return 0;
    }
    ACTOR *next = mission_actor(actor->next_id);
    transfer_vehicle(next, actor);
    next->update = actor->update;
    finish_vehicle_transfer(actor, 1);
    return 1;
}

sint32 check_vehicle_objective(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004D04C, "1.EXE");
    if (send_result_message(actor))
        return -1;
    if (mission_actor_cancelled(actor))
    {
        if (actor->mission_role && mission_actor(mission_targets.primary) == actor)
            reset_objectives();
        actor->trail_emitter = NULL;
        return 1;
    }
    if ((sint16)mission_actor(actor->ai.target)->health <= 0 || actor->ai.mode == 11)
    {
        actor->ai.mode = 8;
        if (advance_vehicle(actor))
        {
            actor->trail_emitter = NULL;
            return 1;
        }
    }
    if (actor->mission_role && !time_trial.active)
    {
        if (actor->team == 1)
            track_primary_objective(actor);
        else
            track_secondary_objective(actor);
    }
    return 0;
}

static void detach_vehicle_chain(ACTOR *actor, int forward)
{
    ACTOR *cur = actor;
    sint16 id = forward ? cur->next_id : cur->prev_id;
    while (id != -1)
    {
        release_vehicle_trigger(cur, 1);
        cur->mission_pending = 0;
        if (cur != actor)
        {
            cur->update = retire_mission_vehicle;
            cur->ai.timer = 4;
        }
        cur = mission_actor(id);
        sint16 *link = forward ? &cur->next_id : &cur->prev_id;
        if (*link == id)
            *link = -1;
        id = *link;
    }
}

void detach_mission_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004D8B4, "1.EXE");
    route_node(actor->ai.nodes[0])->flags &= ~0x200;
    route_node(actor->ai.nodes[1])->flags &= ~0x200;
    uint8 type = actor->vehicle_type;
    actor->kind = 2;
    if (type < 7 || type >= 10 && type != 22)
        sound_stop_loop(&actor->skid_voice);
    if (type != 22)
        sound_stop_loop(&actor->voice);
    actor->ai.route_idx = 0;
    actor->mission_pending = 0;
    actor->mission_active = 0;
    actor->prerequisite = -1;
    release_vehicle_trigger(actor, 0);
    if (actor->mission_role && (mission_actor(mission_targets.primary) == actor || mission_actor(mission_targets.secondary) == actor))
        reset_objectives();
    uint32 side = actor->team == 0;
    if (actor->mission_role == 1 || actor->mission_role == 2)
    {
        --mission_data.vehicles[actor->mission_role - 1][side];
        check_mission_result(side);
    }
    detach_vehicle_chain(actor, 1);
    detach_vehicle_chain(actor, 0);
    actor->ai.timer = 4;
}

void sink_mission_vehicle(ACTOR *actor, uint32 mode)
{
    FUNCTION_MARKER(0x8004BBBC, "1.EXE");
    detach_mission_vehicle(actor);
    queue_message(actor->events[1], actor->mission_id, 1);
    start_sinking(actor, mode);
    actor->update = retire_mission_vehicle;
}

void explode_mission_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004BC18, "1.EXE");
    detach_mission_vehicle(actor);
    queue_message(actor->events[1], actor->mission_id, 1);
    if (actor->visibility >= 4)
    {
        start_blast_wave(actor);
        sound_play(63, 1024, 255, &actor->draw.pos);
    }
    actor->update = retire_mission_vehicle;
}
