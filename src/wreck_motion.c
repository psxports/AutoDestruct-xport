#include <stdlib.h>
#include <string.h>

#include "psx.h"
#include "camera_view.h"
#include "ambient_spawn.h"
#include "mission.h"
#include "scene_models.h"
#include "object_heap.h"
#include "game_random.h"
#include "game_time.h"
#include "collision_shapes.h"
#include "game_trig.h"

static uint32 wreck_speed(ACTOR *actor)
{
    FUNCTION_MARKER(0x80051258, "1.EXE");
    WRECK_MOTION *motion = &actor->motion->wreck;
    return vector_len(motion->dx, motion->dz) << 16;
}

static void wreck_vel(ACTOR *actor, WORLD_VECTOR *output)
{
    FUNCTION_MARKER(0x8005128C, "1.EXE");
    WRECK_MOTION *motion = &actor->motion->wreck;
    output->ux = (0u - motion->dx) << 16;
    output->uy = 0;
    output->uz = (0u - motion->dz) << 16;
}

static uint32 wreck_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x800512C8, "1.EXE");
    return ((sint16)actor->motion->wreck.yaw);
}

static void wreck_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x800512DC, "1.EXE");
    *angles = (MODEL_ANGLES){0, actor->motion->wreck.yaw, 0};
}

static void apply_wreck_vel(ACTOR *actor, const WORLD_VECTOR *input)
{
    FUNCTION_MARKER(0x800512F8, "1.EXE");
    actor->motion->wreck.dx = (sint16)(input->ux >> 16);
    actor->motion->wreck.dz = (sint16)(input->uz >> 16);
    actor->update = update_wreck;
}

static const ACTOR_METHODS wreck_methods = {.speed = wreck_speed, .vel = wreck_vel, .heading = wreck_heading, .inclination = actor_stationary, .orientation = wreck_orientation, .apply_vel = apply_wreck_vel};

void release_vehicle_motion(ACTOR *actor)
{
    if (actor->motion)
    {
        defer_object_free(&actor->motion->block);
        actor->motion = NULL;
    }
}

static WRECK_MOTION *create_wreck_motion(ACTOR *actor)
{
    release_vehicle_motion(actor);
    actor->motion = (VEHICLE_MOTION *)allocate_object_block(28, sizeof(VEHICLE_MOTION));
    XASSERT(actor->motion);
    if (!actor->motion)
        abort();
    return &actor->motion->wreck;
}

static void set_wreck_angles(ACTOR *actor, uint32 mode)
{
    FUNCTION_MARKER(0x80052C00, "1.EXE");
    MODEL_ANGLES angles = extract_rot(&actor->draw.rot, mode);
    WRECK_MOTION *motion = &actor->motion->wreck;
    motion->pitch = angles.y;
    motion->yaw = angles.x;
    motion->roll = angles.z;
}

static void set_wreck_side_angles(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052C58, "1.EXE");
    set_wreck_angles(actor, 17);
}

static void set_wreck_level_angles(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052C78, "1.EXE");
    set_wreck_angles(actor, 12);
}

void start_wreck_motion(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052988, "1.EXE");
    WRECK_MOTION *motion = create_wreck_motion(actor);
    if (actor->trigger == 1)
    {
        actor->flags |= 2;
        actor->trigger = 13;
        actor->draw.model = scene_model_id(217);
        release_traffic_lanes(actor);
    }
    else if (!actor->trigger)
    {
        camera_control.prev_mode = camera_control.follow.mode;
        raise_camera_mode(2);
        actor->flags |= 0x82;
    }
    else if (actor->trigger == 2)
    {
        detach_mission_vehicle(actor);
        actor->flags &= 127;
    }
    else
        actor->traffic.state = 7;
    actor->methods = &wreck_methods;
    actor->update = update_wreck;
    motion->pitch_rate = (sint16)((game_random() & 127) - 64);
    motion->roll_rate = (sint16)((game_random() & 127) - 64);
    motion->vertical = 0 - ((frame_ticks << 8) * 10240 & 0xFFFF0000);
    set_wreck_side_angles(actor);
}

void launch_wreck(ACTOR *actor, sint16 roll_rate, sint16 dx, sint16 dz, int sideways)
{
    FUNCTION_MARKER(0x80052B28, "1.EXE");
    release_traffic_lanes(actor);
    WRECK_MOTION *motion = create_wreck_motion(actor);
    actor->trigger = 13;
    motion->roll_rate = roll_rate;
    motion->dx = dx;
    motion->dz = dz;
    actor->update = update_wreck;
    actor->methods = &wreck_methods;
    if (sideways)
        set_wreck_side_angles(actor);
    else
        set_wreck_level_angles(actor);
}
