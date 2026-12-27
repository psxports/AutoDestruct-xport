#include <stdlib.h>
#include <string.h>

#include "psx.h"
#include "player_state.h"
#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "game_time.h"

static uint32 motion_step(uint32 angular, uint32 tick)
{
    return (sint32)(((uint32)(sint16)angular << 8) * tick) >> 16;
}

static sint16 damp_wreck_speed(sint16 speed)
{
    return (sint16)((3600 * speed + 2048) >> 12);
}

void update_wreck(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052284, "1.EXE");
    WORLD_VECTOR prev;
    WORLD_VECTOR *pos = &actor->draw.pos;
    prev = *pos;
    WRECK_MOTION *motion = &actor->motion->wreck;
    uint32 tick = frame_ticks << 8;
    motion->pitch += (uint16)motion_step(motion->pitch_rate, tick);
    motion->roll += (uint16)motion_step(motion->roll_rate, tick);
    if (motion->contact)
    {
        if (abs(motion->roll_rate) < 8)
            settle_roll(&motion->roll, actor);
        if (abs(motion->pitch_rate) < 8)
            settle_pitch(&motion->pitch);
    }
    rotate_wreck(actor, motion);
    SHORT_POINT points[8];
    build_col_outline(actor, points, col_shape_id(actor->draw.model));
    mirror_col_corners(points);
    motion->vertical += 781 * tick;
    pos->uy += (sint32)motion->vertical >> 16;
    sint32 contact = ground_corner_contact(actor, points, NULL);
    if (contact)
    {
        contact = abs(contact);
        motion->vertical = 0;
        if (!motion->contact)
            sound_play(8, 500, 128, NULL);
        if (contact != motion->contact)
        {
            if (abs(motion->pitch_rate) >= 9 && abs(motion->roll_rate) >= 9)
                sound_play(8, 1024, 128, NULL);
            motion->anchor_x = points[contact - 1].x;
            motion->anchor_z = points[contact - 1].z;
        }
        motion->contact = (uint16)contact;
    }
    pos->ux += motion_step(motion->dx, tick);
    pos->uz += motion_step(motion->dz, tick);
    if (motion->contact)
    {
        motion->pitch_rate = damp_wreck_speed(motion->pitch_rate);
        motion->roll_rate = damp_wreck_speed(motion->roll_rate);
        motion->dx = damp_wreck_speed(motion->dx);
        motion->dz = damp_wreck_speed(motion->dz);
        const SHORT_POINT *corner = &points[motion->contact - 1];
        pos->ux += (uint32)(motion->anchor_x - corner->x);
        pos->uz += (uint32)(motion->anchor_z - corner->z);
        motion->anchor_x = corner->x;
        motion->anchor_z = corner->z;
    }
    queue_wreck_contact(actor, points, &prev, 1);
    if (motion->contact && abs(motion->pitch_rate) < 5 && abs(motion->roll_rate) < 5 && abs(motion->dx) < 5 && abs(motion->dz) < 5)
    {
        actor->update = settle_wreck;
        motion->dx = motion->dz = motion->pitch_rate = motion->roll_rate = 0;
        if (actor->trigger == 2)
        {
            queue_message(actor->events[1], actor->mission_id, 1);
            actor->traffic.state = 7;
        }
    }
    if (!actor->trigger)
        update_player_wheels(mission_targets.player);
}
