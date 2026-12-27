#include <string.h>

#include "mission.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "sound_voices.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

void coast_vehicle(ACTOR *actor, WORLD_VECTOR *motion, uint32 mode)
{
    FUNCTION_MARKER(0x80048F9C, "1.EXE");
    actor->draw.pos.ux += (sint32)(frame_ticks * motion->ux) >> 8;
    actor->draw.pos.uz += (sint32)(frame_ticks * motion->uz) >> 8;
    uint32 heading = ((sint16)vector_bearing(motion->ux, motion->uz));
    sint32 speed = vector_len(motion->ux, motion->uz);
    sint32 extra = 0;
    if ((sint16)mode == 12 && speed >= 257)
    {
        sint32 cur = (uint16)actor->ai.yaw;
        sint32 angle = (sint32)heading - cur & 4095;
        if (angle > 2048)
            angle -= 4096;
        if (angle > -21 && angle < 21)
            actor->ai.yaw = (sint16)(angle + cur);
        else
            actor->ai.yaw = (sint16)(cur + (angle >> 31 | 1) * ((1280 * (sint32)(frame_ticks << 8)) >> 16));
        extra = speed >> 4;
    }
    speed -= (speed >> 5) + extra;
    if (speed < 64)
        speed = 0;
    motion->ux = (sint32)(speed * (uint32)game_sine[heading & 4095]) >> 12;
    motion->uz = (sint32)(speed * (uint32)game_cosine[heading & 4095]) >> 12;
}

static void coast_ground_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004D730, "1.EXE");
    if (!(actor->flags & 2) || actor->visibility < 4)
        return;
    uint32 height = col_shape(col_shape_id(actor->draw.model))->height;
    queue_actor_contact(actor, height, 2, 1, &actor->draw.pos);
    if (vector_len(actor->speed_x, actor->speed_z) < 17)
        return;
    WORLD_VECTOR prev, motion = {actor->speed_x, 0, actor->speed_z};
    prev = actor->ai.origin;
    coast_vehicle(actor, &motion, 12);
    resolve_vehicle_motion(actor, &motion, &prev);
    actor->speed_x = motion.ux;
    actor->speed_z = motion.uz;
    actor->ai.origin = actor->draw.pos;
}

void activate_mission_car(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004D874, "1.EXE");
    if (!begin_mission_vehicle(actor, update_mission_car))
        coast_ground_vehicle(actor);
}

void activate_mission_tank(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004F2F8, "1.EXE");
    if (!begin_mission_vehicle(actor, update_mission_tank))
        coast_ground_vehicle(actor);
    pos_turret(actor);
}

void activate_mission_helicopter(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004EC84, "1.EXE");
    if (begin_mission_vehicle(actor, update_mission_helicopter))
        return;
    if (actor->flags & 2 && actor->visibility >= 4)
    {
        pos_rotors(actor, actor->ai.yaw);
        uint32 height = col_shape(col_shape_id(actor->draw.model))->height;
        queue_actor_contact(actor, height, 2, 1, &actor->draw.pos);
        sound_start_loop(actor, &actor->voice, 1024, 18);
    }
    else
        sound_stop_loop(&actor->voice);
}

void activate_mission_walker(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004E3F0, "1.EXE");
    if (!begin_mission_vehicle(actor, update_mission_walker) && actor->flags & 2 && actor->visibility >= 4)
    {
        animate_mission_walker(actor);
        WORLD_VECTOR motion = {actor->speed_x, 0, actor->speed_z};
        coast_vehicle(actor, &motion, actor->ai.mode);
        resolve_walker_motion(actor, &motion);
        actor->speed_x = motion.ux;
        actor->speed_z = motion.uz;
        actor->ai.origin = actor->draw.pos;
    }
    actor->trigger = 0;
}
