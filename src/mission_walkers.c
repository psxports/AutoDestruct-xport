#include <string.h>

#include "psx.h"
#include "mission.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "actor_animation.h"
#include "sound_voices.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"

static void wait_for_walker_exit(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004DBD4, "1.EXE");
    if (actor->visibility < 4)
    {
        actor->flags = 1;
        actor->update = retire_mission_vehicle;
    }
}

static void finish_walker(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004DC00, "1.EXE");
    actor->flags &= 0xF7;
    detach_mission_vehicle(actor);
    queue_message(actor->events[1], actor->mission_id, 1);
    place_pedestrian_mark(actor);
    actor->update = wait_for_walker_exit;
}

void reverse_vehicle_steering(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004C8A8, "1.EXE");
    if (actor->ai.delay > 0)
        --actor->ai.delay;
    if (actor->ai.mode == 9)
        actor->ai.saved_node = 0;
    actor->ai.timer = 120;
    actor->ai.turn_sign = (sint8)-actor->ai.turn_sign;
}

void resolve_walker_motion(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x8004E130, "1.EXE");
    WORLD_VECTOR prev;
    prev = actor->ai.origin;
    if ((uint16)clip_seg_to_map(&prev, &actor->draw.pos))
    {
        if (!actor->ai.colliding)
        {
            actor->draw.pos = actor->ai.origin;
            reverse_vehicle_steering(actor);
        }
        motion->ux <<= 8;
        motion->uz <<= 8;
        reflect_motion(prev.ux, prev.uz, &motion->ux, &motion->uz);
        motion->ux = motion->x >> 8;
        motion->uz = motion->z >> 8;
    }
    else
        actor->ai.colliding = 0;
    if (actor->anim.reaction != 2)
        queue_actor_contact(actor, 250, 3, 1, &actor->draw.pos);
    anim_pose(actor, actor->ai.yaw);
}

static uint32 actor_anim_step(void)
{
    return 4 * ((sint32)(frame_ticks << 16) / 5);
}

static void actor_anim_sound(ACTOR *object)
{
    uint32 pitch = (game_random() & 0x3FF) + 1536;
    sound_play(45, pitch, 0, &object->draw.pos);
}

void animate_mission_walker(ACTOR *object)
{
    uint32 clock, limit, surface;
    uint16 tag = 0;
    sint32 speed;
    FUNCTION_MARKER(0x8004DC5C, "1.EXE");
    if (object->visibility < 4)
        return;
    speed = vector_len(object->speed_x, object->speed_z);
    if (object->trigger || object->anim.reaction)
    {
        if (!object->anim.reaction)
        {
            if (object->anim.state != 3)
            {
                actor_anim_sound(object);
                object->anim.time = 0;
            }
            object->anim.state = 3;
            object->anim.reaction = 1;
        }
    }
    else if (speed)
        object->anim.state = speed >= 1024;
    else
    {
        if (object->team || object->ai.target)
            object->anim.time = 0;
        if (object->anim.state != 2 && object->anim.state != 6)
            object->anim.state = 2;
    }
    switch ((sint32)object->anim.state)
    {
        case 3:
            clock = object->anim.time + actor_anim_step();
            object->anim.time = clock;
            sint32 half_time = anim_duration(object->anim.state) << 16;
            half_time = (uint32)(half_time >> 17) << 16;
            if ((sint32)clock >= half_time)
                object->anim.reaction = 2;
            limit = (anim_duration(object->anim.state) - 1) << 16;
            if ((sint32)object->anim.time >= (sint32)limit)
            {
                object->anim.time = limit;
                if (!object->trigger)
                {
                    object->anim.reaction = 1;
                    object->anim.time = 0;
                    object->anim.state = 4;
                }
                if ((sint16)object->health <= 0)
                {
                    finish_walker(object);
                    return;
                }
            }
            break;
        case 4:
            object->speed_x = 0;
            object->speed_z = 0;
            if (!object->trigger && object->anim.reaction != 2)
            {
                clock = object->anim.time + actor_anim_step();
                object->anim.time = clock;
                limit = (anim_duration(object->anim.state) - 1) << 16;
                if ((sint32)clock >= (sint32)limit)
                {
                    object->anim.time = limit;
                    object->anim.reaction = 0;
                }
            }
            else
            {
                if (!object->anim.reaction)
                    actor_anim_sound(object);
                uint32 reverse_step = actor_anim_step();
                object->anim.reaction = 2;
                clock = object->anim.time - reverse_step;
                object->anim.time = clock;
                if ((sint32)clock <= 0)
                {
                    object->anim.time = 0;
                    if (!object->trigger)
                        object->anim.reaction = 1;
                    if ((sint16)object->health <= 0)
                    {
                        finish_walker(object);
                        return;
                    }
                }
            }
            break;
        case 2:
            clock = object->anim.time + actor_anim_step();
            object->anim.time = clock;
            limit = anim_duration(object->anim.state) << 16;
            if ((sint32)clock >= (sint32)limit)
            {
                object->anim.state = 6;
                object->anim.time = 0;
            }
            break;
        case 6:
            object->anim.time = 0;
            if ((game_random() & 0xFF) < 5)
                object->anim.state = 2;
            break;
        default:
            clock = object->anim.time + actor_anim_step();
            object->anim.time = clock;
            limit = anim_duration(object->anim.state) << 16;
            if ((sint32)clock >= (sint32)limit)
                object->anim.time = clock - limit;
            else if ((sint32)clock < 0)
                object->anim.time = limit + clock;
            break;
    }
    surface = terrain_height(&object->draw.pos, NULL, &tag, NULL);
    surface = 0 - surface - anim_height(object->anim.state, object->anim.time);
    sint32 ground_gap = object->draw.pos.uy - surface;
    if (ground_gap < 0)
        ground_gap = surface - object->draw.pos.uy;
    if (ground_gap < 400)
        object->draw.pos.uy = surface;
    if (tag == 6)
        sink_mission_vehicle(object, 1);
}
