#include <stdlib.h>
#include <string.h>

#include "message_view.h"
#include "xa_playback.h"
#include "time_trial.h"
#include "game_data.h"
#include "player_state.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "mission.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "weapons.h"
#include "psx.h"

static uint32 align_to_ground(GAME_ROTATION *matrix, WORLD_VECTOR ground_points[4], uint32 angle, const COLLISION_SHAPE *shape);

WHEEL_GROUND player_ground;

static uint32 vehicle_rate(uint32 val)
{
    if (!simulation_rate)
        abort();
    return (uint32)((sint32)val / (sint32)simulation_rate);
}

static uint32 player_speed(ACTOR *actor)
{
    FUNCTION_MARKER(0x800296B0, "1.EXE");
    sint32 x = vehicle_rate(actor->vehicle.dx * 136);
    sint32 z = vehicle_rate(actor->vehicle.dz * 136);
    return vector_len(x >> 8, z >> 8) << 8;
}

static void player_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80029758, "1.EXE");
    motion->ux = vehicle_rate(0 - 136 * actor->vehicle.vel.ux);
    motion->uz = vehicle_rate(0 - 136 * actor->vehicle.vel.uz);
    motion->uy = actor->vehicle.vel.uy;
}

static uint32 player_motion_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x800297FC, "1.EXE");
    return ((sint16)vector_bearing(-(actor->vehicle.vel.x >> 8), -(actor->vehicle.vel.z >> 8)));
}

static uint32 player_inclination(ACTOR *actor)
{
    FUNCTION_MARKER(0x80029838, "1.EXE");
    WORLD_VECTOR *vel = &actor->vehicle.vel;
    uint32 len = vector_len(vel->x >> 8, vel->z >> 8);
    return ((sint16)vector_bearing(vel->uy, len << 8));
}

static void player_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80029884, "1.EXE");
    *angles = actor->vehicle.angles;
}

static void apply_player_vel(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x800298A8, "1.EXE");
    actor->vehicle.dx = motion->x / -136 * simulation_rate;
    actor->vehicle.dz = motion->z / -136 * simulation_rate;
    actor->vehicle.speed = vector_len(motion->x >> 8, motion->z >> 8) << 8;
}

static int near_wheel(uint32 origin_coord, uint32 target_coord)
{
    sint32 difference = origin_coord - target_coord;
    if (difference < 0)
        difference = target_coord - origin_coord;
    return difference < 300;
}

static void player_surface_impact(ACTOR *actor, uint32 event, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80022F20, "1.EXE");
    actor->vehicle.surface_ticks = (sint16)((sint16)event == 51 ? simulation_rate : simulation_rate << 1);
    actor->vehicle.flags = actor->vehicle.flags & 0xFF00FFFF | (event & 255) << 16;
    for (int i = 0; i < 4; ++i)
    {
        const SHORT_POINT *corner = &actor->vehicle.outline[i];
        if (near_wheel(pos->ux, actor->draw.pos.ux + corner->x) && near_wheel(pos->uz, actor->draw.pos.uz + corner->z))
            actor->vehicle.surface_wheel[i] = 1;
    }
}

static void player_launch_impulse(ACTOR *actor, uint32 amount, uint32 duration)
{
    FUNCTION_MARKER(0x80029948, "1.EXE");
    actor->vehicle.impulse = (sint16)amount;
    actor->vehicle.impulse_ticks = (sint16)duration;
}

static void player_launch_torque(ACTOR *actor, uint32 amount, uint32 duration)
{
    FUNCTION_MARKER(0x80029954, "1.EXE");
    actor->vehicle.torque = (sint16)amount;
    actor->vehicle.torque_ticks = (sint16)duration;
}

const ACTOR_METHODS player_methods = {.speed = player_speed, .vel = player_vel, .heading = player_motion_heading, .inclination = player_inclination, .orientation = player_orientation, .apply_vel = apply_player_vel, .impact = player_surface_impact, .launch_impulse = player_launch_impulse, .launch_torque = player_launch_torque, .reverse = idle_actor};

static void sample_shadow_ground(WORLD_VECTOR points[4])
{
    FUNCTION_MARKER(0x80063600, "1.EXE");
    for (int i = 3; i >= 0; --i)
    {
        points[i].uy = 0 - terrain_height(&points[i], NULL, NULL, NULL);
    }
}

static int hide_shadow(const ACTOR *owner, ACTOR *shadow)
{
    FUNCTION_MARKER(0x80063824, "1.EXE");
    uint32 model = owner->draw.model;
    if (model == (uint32)(sint16)scene_model_id(13))
        return 0;
    if (model == (uint32)(sint16)scene_model_id(15) || model == (uint32)(sint16)scene_model_id(164))
    {
        shadow->flags &= 0xFD;
        return 1;
    }
    shadow->draw.model = scene_model_id(225);
    return 0;
}

static void update_player_shadow(ACTOR *shadow)
{
    FUNCTION_MARKER(0x80063904, "1.EXE");
    ACTOR *owner = shadow->owner;
    if (hide_shadow(owner, shadow))
        return;
    if (!(owner->flags & 2))
    {
        shadow->flags &= 0xFD;
        return;
    }
    shadow->flags |= 2;
    if ((sint32)player_state.health <= 0)
    {
        deactivate_actor(shadow);
        return;
    }
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    const COLLISION_SHAPE *shape = scaled_col_shape(col_shape_id(owner->draw.model));
    SHORT_POINT probes[3] = {0};
    make_ground_probes(shape, probes);
    GAME_ROTATION matrix = {0};
    uint32 angle = ((sint16)angles.y);
    make_yaw_rot(angle, &matrix);
    load_rot(&matrix);
    WORLD_VECTOR points[4];
    transform_short_point(&matrix, &owner->draw.pos, probes, &points[0]);
    transform_next_point(&probes[1], &points[1]);
    transform_next_point(&probes[2], &points[2]);
    points[3] = owner->draw.pos;
    sample_shadow_ground(points);
    uint32 changed = align_to_ground(&shadow->draw.rot, points, angle, shape);
    shadow->draw.pos.ux = owner->draw.pos.ux;
    shadow->draw.pos.uz = owner->draw.pos.uz;
    shadow->draw.pos.uy = changed ? points[3].uy : (uint32)((sint32)(points[0].uy + points[1].uy + points[2].uy) / 3);
}

static void attach_player_shadow(ACTOR *actor)
{
    FUNCTION_MARKER(0x80063888, "1.EXE");
    ACTOR *shadow = create_child_model(56, actor);
    shadow->draw.depth_bias = 9;
    shadow->draw.model = scene_model_id(218);
    shadow->draw.pos = actor->draw.pos;
    shadow->update = update_player_shadow;
}

void update_player_wheels(ACTOR *actor)
{
    FUNCTION_MARKER(0x80026BC4, "1.EXE");
    if (!player_state.show_wheels)
        return;
    PLAYER_VEHICLE *vehicle = &actor->vehicle;
    sint32 force = vehicle->drive, speed = vehicle->speed;
    sint32 vel = (force >> 31 | 1) * (speed >> 10);
    if (vehicle->flags & 0x1000000)
        vel += 253;
    if (!game_paused && !(sint16)history_requested || time_trial.active)
    {
        vehicle->spin[1] = (uint16)(vehicle->spin[1] + (game_cosine[vehicle->slip[1] & 4095] >> 15 | 1) * vel & 4095);
        if (speed < force)
            vel = abs(force >> 10);
        vehicle->spin[0] = (uint16)(vehicle->spin[0] + (game_cosine[vehicle->slip[0] & 4095] >> 15 | 1) * vel & 4095);
    }
    load_rot(&actor->draw.rot);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, actor->draw.pos.axis[i]);
    }
    for (int i = 0; i < 4; ++i)
    {
        SHORT_POINT wheel = wheel_offsets[i];
        sint16 limit = wheel.pad;
        if (wheel_travel[i] > limit)
            wheel_travel[i] = limit;
        if (wheel_travel[i] < -limit)
            wheel_travel[i] = (sint16)-limit;
        wheel.y += wheel_travel[i];
        transform_next_point(&wheel, &actor->parts[i].pos);
    }
    for (int i = 0; i < 2; ++i)
    {
        GAME_ROTATION *rot = &actor->parts[2 * i].rot;
        make_pitch_yaw_rot(vehicle->spin[i] & 4095, i ? vehicle->steering : 0, rot);
        apply_loaded_rot(rot, rot);
        actor->parts[2 * i + 1].rot = *rot;
    }
    actor->model_count = vehicle->brake ? 6 : 4;
    if (vehicle->brake)
    {
        SHORT_POINT offset = {.x = 70, .y = -25, .z = 315};
        transform_next_point(&offset, &actor->parts[4].pos);
        offset.x = -70;
        transform_next_point(&offset, &actor->parts[5].pos);
        actor->parts[4].rot = actor->parts[5].rot = actor->draw.rot;
    }
}

static void set_vehicle_dimensions(ACTOR *actor, uint32 model)
{
    PLAYER_VEHICLE *vehicle = &actor->vehicle;
    vehicle->grip = 65536;
    uint32 size = 5 * (scaled_col_shape(model)->len >> 8);
    vehicle->wheelbase = size << 8;
    vehicle->front = (sint32)(((sint32)(size << 24) >> 8) * 110u) >> 16;
    vehicle->rear = vehicle->wheelbase - vehicle->front;
    uint32 width = col_shape(model)->width;
    vehicle->inertia = (sint32)(width * width + vehicle->wheelbase * vehicle->wheelbase) / 1632;
}

void change_player_model(uint32 idx)
{
    FUNCTION_MARKER(0x80029538, "1.EXE");
    ACTOR *actor = mission_targets.player;
    actor->draw.model = scene_model_id(((sint16)idx));
    set_vehicle_dimensions(actor, col_shape_id(actor->draw.model));
    if (actor->draw.model == (uint32)(sint16)scene_model_id(13))
    {
        actor->flags |= 128;
        player_state.show_wheels = 1;
        attach_player_shadow(actor);
    }
    else
    {
        actor->flags &= 127;
        player_state.show_wheels = 0;
    }
}

static void activate_player(ACTOR *actor)
{
    FUNCTION_MARKER(0x800290B8, "1.EXE");
    if (actor->mission_active)
        return;
    if (!actor->blockers)
        actor->update = update_player_vehicle;
    actor->mission_active = 1;
    queue_message(actor->events[0] == -1 ? 0 : actor->events[0], actor->mission_id, 0);
}

void initialize_player_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x8002912C, "1.EXE");
    simulation_rate = 60;
    actor->update = activate_player;
    actor->methods = &player_methods;
    actor->trigger = 0;
    uint32 model = col_shape_id(actor->draw.model);
    scale_col_shape(model);
    set_vehicle_dimensions(actor, model);
    reset_wheel_contacts(actor);
    for (int i = 0; i < 4; ++i)
    {
        actor->parts[i].depth_bias = 11;
        actor->parts[i].model = scene_model_id(14);
    }
    PLAYER_VEHICLE *vehicle = &actor->vehicle;
    vehicle->origin = actor->draw.pos;
    vehicle->prev = actor->draw.pos;
    vehicle->flags = vehicle->flags & 0xFFFFFF00 | 1;
    vehicle->throttle = 65536;
    player_state.speed_limit = 18204 * ((sint16)engine_speed());
    for (int i = 4; i < 6; ++i)
    {
        actor->parts[i].depth_bias = 8;
        actor->parts[i].model = scene_model_id(168);
    }
    attach_actor_models(actor, 6);
    vehicle->impulse_ticks = vehicle->torque_ticks = 0x4000;
    player_wall_hits.mask = player_wall_hits.secondary = 0;
    player_object_hits.mask = player_object_hits.secondary = 0;
    player_state.smoke = 0;
    player_state.fuel_distance = 0;
    player_state.refuel_ticks = 0;
    impact_scale = 0;
    vehicle_audio.skid = -1;
    vehicle_audio.skid_sample = 0;
    player_state.boost_ticks = 0;
    player_state.yaw = vehicle->yaw = (uint16)((163 * vehicle->heading) >> 14);
    actor->health = (uint16)player_state.health;
    player_state.safe_pos = vehicle->prev;
    player_state.retries = 0;
    player_state.show_wheels = (vehicle->flags & 0x0C000000) != 0;
    if (demo_mode)
    {
        actor->flags = 1;
        actor->update = idle_actor;
        player_state.show_wheels = 0;
    }
    if (actor->draw.model == (uint32)(sint16)scene_model_id(13))
        attach_player_shadow(actor);
    if (time_trial.active == 1)
    {
        player_state.speed_limit = time_trial.city == 4 ? 0x215520 : 0x378DE0;
        actor->trail_emitter = NULL;
    }
    player_state.base_speed = player_state.speed_limit;
}

static uint32 align_to_ground(GAME_ROTATION *matrix, WORLD_VECTOR ground_points[4], uint32 angle, const COLLISION_SHAPE *shape)
{
    FUNCTION_MARKER(0x80063654, "1.EXE");
    sint32 y0 = ground_points[0].y, y1 = ground_points[1].y, y2 = ground_points[2].y, extra = ground_points[3].y;
    sint32 span = shape->width, center;
    uint32 changed = 0;
    sint16 pitch = -(sint16)vector_bearing(y0 - y1, span), roll;
    if (abs(pitch) < 513)
        center = (y0 + y1) >> 1;
    else
    {
        sint32 delta = y0 - extra;
        if (abs(extra - y1) < abs(extra - y0))
            delta = extra - y1;
        changed = 1;
        pitch = vector_bearing(delta, span);
        center = extra;
    }
    span = shape->len;
    roll = -(sint16)vector_bearing(center - y2, span);
    if (abs(roll) >= 513)
    {
        sint32 delta = extra - y2;
        if (abs(delta) >= abs(extra - center))
            delta = center - extra;
        changed = 1;
        roll = -(sint16)vector_bearing(delta, span);
    }
    make_scene_rot(roll, ((sint16)angle), pitch, matrix);
    return changed;
}
