#include <stdlib.h>
#include <string.h>

#include "time_trial.h"
#include "player_state.h"
#include "mission.h"
#include "weapons.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static void skid_wheels(ACTOR *actor, uint32 wheel0, uint32 wheel1)
{
    if ((sint32)actor->vehicle.lateral > -150000)
        actor->vehicle.skid[wheel0] = 1;
    if ((sint32)actor->vehicle.lateral <= 149999)
        actor->vehicle.skid[wheel1] = 1;
}

static int skid_active(ACTOR *actor, uint32 mask)
{
    if (actor->vehicle.flags & mask)
        return 1;
    sint32 speed = actor->vehicle.speed;
    if (speed > 0x100000 && actor->vehicle.drive)
        return 1;
    return speed > 1500000;
}

static void update_skid_sound(ACTOR *actor, const WHEEL_GROUND *tags)
{
    FUNCTION_MARKER(0x8002349C, "1.EXE");
    sint32 coefficient = 1024, channel;
    uint32 slip0 = actor->vehicle.slip[0], slip1 = actor->vehicle.slip[1];
    sint32 slip_s0 = game_sine[slip0 & 4095];
    sint32 slip_s1 = game_sine[slip1 & 4095];
    memset(actor->vehicle.skid, 0, sizeof actor->vehicle.skid);
    if (wheels_in_water(tags, 1) & 65535 || actor->mission_role == 15)
        goto stop_sound;
    if (!actor->vehicle.speed && !actor->vehicle.drive)
        goto stop_sound;
    uint32 terrain = tags->material[0] | (uint32)tags->material[1] << 8;
    if (terrain == 2313)
        goto stop_sound;
    sint32 prev = vehicle_audio.skid_sample;
    if (terrain == 257)
        vehicle_audio.skid_sample = (sint16)55;
    else if (terrain != 2056)
        vehicle_audio.skid_sample = (sint16)56;
    else if ((sint32)actor->vehicle.speed > 0x40000)
    {
        coefficient = ((sint32)actor->vehicle.speed >> 12) + 736;
        vehicle_audio.skid_sample = (sint16)62;
        actor->vehicle.skid[0] = 1;
        actor->vehicle.skid[1] = 1;
    }
    sint32 sound = vehicle_audio.skid_sample;
    if (prev != sound)
    {
        sound_stop_voice(vehicle_audio.skid);
        vehicle_audio.skid = -1;
        sound = vehicle_audio.skid_sample;
    }
    if (sound != 62)
    {
        if ((sint32)actor->vehicle.brake > 65535)
        {
            if (actor->vehicle.flags & 0x2000000)
                skid_wheels(actor, 2, 3);
            if (actor->vehicle.flags & 0x1000000)
                skid_wheels(actor, 1, 0);
            if ((sint32)actor->vehicle.speed > 0x100000)
                actor->vehicle.flags |= 0x3000000;
        }
        if (abs(slip_s0) >= 1537 && skid_active(actor, 0x1000000))
        {
            slip0 = actor->vehicle.slip[0];
            coefficient = abs(game_cosine[slip0 & 4095]) >> 2;
            skid_wheels(actor, 2, 3);
        }
        if (abs(slip_s1) >= 1537 && skid_active(actor, 0x2000000))
        {
            slip1 = actor->vehicle.slip[1];
            coefficient = abs(game_cosine[slip1 & 4095]) >> 2;
            skid_wheels(actor, 1, 0);
        }
    }
    if (actor->vehicle.skid[0] || actor->vehicle.skid[1] || actor->vehicle.skid[2] || actor->vehicle.skid[3])
    {
        channel = vehicle_audio.skid;
        if (channel != -1)
            sound_set_pitch(channel, ((sint16)coefficient));
        else
            vehicle_audio.skid = (sint16)sound_play(vehicle_audio.skid_sample, ((sint16)coefficient), 64, NULL);
        return;
    }
    if (vehicle_audio.skid == -1)
        return;
stop_sound:
    sound_stop_voice(vehicle_audio.skid);
    vehicle_audio.skid = -1;
}

static uint32 approach_load(uint32 cur, uint32 target)
{
    sint32 distance = cur - target;
    if (distance < 0)
        distance = target - cur;
    if (distance <= 32768)
        return target;
    return (sint32)target >= (sint32)cur ? cur + 32768 : cur - 32768;
}

static void suspension_loads(ACTOR *actor, sint16 *heights)
{
    FUNCTION_MARKER(0x80024820, "1.EXE");
    PLAYER_VEHICLE *vehicle = &actor->vehicle;
    const COLLISION_SHAPE *shape = scaled_col_shape(col_shape_id(actor->draw.model));
    if (!shape->len || !shape->width)
        abort();
    vehicle->pitch_load = approach_load(vehicle->pitch_load, 0 - vehicle->longitudinal);
    vehicle->roll_load = approach_load(vehicle->roll_load, vehicle->lateral);
    uint32 half = (uint32)((sint32)vehicle->throttle >> 8) << 7;
    sint32 height = shape->height >> 1;
    uint32 x = half + (uint32)((sint64)(sint32)(vehicle->pitch_load * height) / shape->len);
    uint32 z = half + (uint32)((sint64)(sint32)(vehicle->roll_load * height) / shape->width);
    uint32 opposite_x = vehicle->throttle - x, opposite_z = vehicle->throttle - z;
    uint32 sums[4] = {opposite_x + opposite_z, opposite_x + z, x + z, x + opposite_z};
    for (int i = 0; i < 4; ++i)
    {
        uint32 idx = (sums[i] - 65536) >> 6 & 4095;
        heights[i] = (sint16)(((game_sine[idx] + 4096) * 5) >> 10);
    }
}

static void check_overhead_contact(ACTOR *actor)
{
    FUNCTION_MARKER(0x80022FF8, "1.EXE");
    PLAYER_VEHICLE *vehicle = &actor->vehicle;
    if (vehicle->vel.y > -327680)
        return;
    uint32 model_height = col_shape(col_shape_id(actor->draw.model))->height;
    for (int i = 0; i < 4; ++i)
    {
        const SHORT_POINT *corner = &vehicle->outline[i];
        WORLD_VECTOR point;
        for (int j = 0; j < 3; ++j)
        {
            point.axis[j] = actor->draw.pos.axis[j] + corner->axis[j];
        }
        sint32 height = vehicle->prev.uy + corner->y - model_height;
        WORLD_VECTOR upper = {point.ux, (uint32)height, point.uz};
        sint32 ground = 0 - terrain_height(&upper, NULL, NULL, NULL);
        sint32 other = 0 - terrain_height(&point, NULL, NULL, NULL);
        if (height < ground && point.y < ground && other < height && point.y < height)
        {
            for (int j = 0; j < 4; ++j)
            {
                uint32 impulse = actor->wheels[j].impulse;
                uint32 mag = abs((sint32)(impulse << 4) >> 4);
                actor->wheels[j].impulse = impulse & 0xF0000000 | mag & 0xFFFFFFF;
            }
            actor->suspension.height = (sint16)height;
            actor->draw.pos.uy = ((sint16)height) + model_height;
            vehicle->dx = (sint32)vehicle->dx >> 1;
            vehicle->dz = (sint32)vehicle->dz >> 1;
            vehicle->contact |= 256;
            return;
        }
    }
}

static void rock_vehicle(PLAYER_VEHICLE *vehicle)
{
    FUNCTION_MARKER(0x80023388, "1.EXE");
    for (int i = 0; i < 2; ++i)
    {
        sint16 *phase = i ? &vehicle->torque_ticks : &vehicle->impulse_ticks;
        sint16 *amplitude = i ? &vehicle->torque : &vehicle->impulse;
        uint16 *angle = i ? &vehicle->angles.z : &vehicle->angles.x;
        if (*phase >= 8192)
            continue;
        sint32 product = *amplitude * game_sine[*phase & 4095];
        *amplitude = (sint16)((*amplitude * 64000 + 32768) >> 16);
        *phase = (sint16)(*phase + (frame_ticks << 7));
        *angle += product >> 12;
    }
}

static int is_player_car(const ACTOR *actor)
{
    uint32 model = actor->draw.model;
    return model == (uint32)scene_model_id(13);
}

static sint32 col_speed(const ACTOR *actor, uint32 bit, uint32 idx, uint32 primary)
{
    uint32 angle;
    const WORLD_VECTOR *vector;
    if (primary)
        vector = &player_wall_hits.n[idx];
    else if (((sint16)player_object_hits.mask) & bit)
        vector = &player_object_hits.n[idx];
    else
        vector = 0;
    if (vector)
    {
        uint32 bearing = vector_bearing(vector->ux, vector->uz);
        angle = ((sint16)actor->vehicle.yaw) - bearing;
    }
    else
        angle = 2048;
    return game_cosine[angle & 4095] * player_state.speed;
}

static int all_wheels_on(uint32 kind)
{
    return player_ground.material[0] == kind && player_ground.material[1] == kind && player_ground.material[2] == kind && player_ground.material[3] == kind;
}

void update_player_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80027024, "1.EXE");
    PLAYER_VEHICLE *vehicle = &actor->vehicle;
    const COLLISION_SHAPE *model;
    SHORT_POINT corners[4] = {0};
    sint16 heights[4];
    uint8 surface[4];
    sint32 mission = mission_result;
    sound_mix.reverb_depth = 8191;
    if (mission)
    {
        sint32 handle = actor->mission_id;
        if (handle != 16383)
        {
            if (mission == 1)
                queue_message(actor->events[2], handle, 2);
            if (mission_result == 2)
                queue_message(actor->events[3], actor->mission_id, 3);
            actor->mission_id = (uint16)16383;
        }
    }
    update_player_drive(actor);
    if (!time_trial.countdown || !time_trial.active)
        update_player_steering(actor);
    equip_armor(((sint16)player_armor));
    WORLD_VECTOR prev_pos;
    prev_pos = vehicle->prev;
    player_wall_hits.mask = 0;
    player_wall_hits.secondary = 0;
    uint32 shape_id = col_shape_id(actor->draw.model);
    build_col_outline(actor, vehicle->outline, shape_id);
    if (player_state.cols)
        sweep_vehicle(&player_wall_hits, &prev_pos, &actor->draw.pos, vehicle->outline);
    model = scaled_col_shape(col_shape_id(actor->draw.model));
    rotate_col_corners(actor, model, corners);
    sample_wheel_ground(actor, &player_ground, corners, 1);
    update_skid_sound(actor, &player_ground);
    if (!player_ground.height[0] && !player_ground.height[1] && !player_ground.height[2] && !player_ground.height[3])
        mission_result = 2;
    if (!(sint16)player_wall_hits.mask && !(sint16)player_object_hits.mask || !player_state.cols)
    {
        if (!player_state.retries)
        {
            player_state.safe_pos = vehicle->prev;
            player_state.safe_heading = actor->vehicle.heading;
        }
        actor->vehicle.contact = (uint16)0;
        player_state.retries = 0;
    }
    else
    {
        sint32 shield = (uint8)player_armor;
        if (((sint32)actor->vehicle.speed) > 0x40000)
        {
            for (uint32 i = 0; i < 8; ++i)
            {
                uint32 bit = 1 << i;
                uint32 primary = ((sint16)player_wall_hits.mask) & bit;
                if (!primary && !(((sint16)player_object_hits.mask) & bit))
                    continue;
                if (player_invulnerable)
                    continue;
                sint32 impact = col_speed(actor, bit, i, primary);
                sint32 mag;
                if (impact < 0)
                    mag = 0 - (col_speed(actor, bit, i, ((sint16)player_wall_hits.mask) & bit) >> 12);
                else
                    mag = col_speed(actor, bit, i, ((sint16)player_wall_hits.mask) & bit) >> 12;
                primary = ((sint16)player_wall_hits.mask) & bit;
                player_state.health -= (sint32)((256 - (uint32)shield) * mag) / 128;
                impact = col_speed(actor, bit, i, primary);
                if (impact < 0)
                    shield = shield + (uint32)(col_speed(actor, bit, i, ((sint16)player_wall_hits.mask) & bit) >> 14);
                else
                    shield = shield - (uint32)(col_speed(actor, bit, i, ((sint16)player_wall_hits.mask) & bit) >> 14);
            }
        }
        sint32 health = player_state.health;
        player_armor = (uint16)(player_armor & 0xFF00 | (shield < 0 ? 0 : (uint32)shield & 255));
        if (health <= 0)
        {
            uint32 camera_mode = camera_control.follow.mode;
            player_state.health = 0;
            camera_control.prev_mode = (uint16)camera_mode;
            raise_camera_mode(2);
            uint32 wreck_flags = is_player_car(actor) ? 0x82 : 0x80;
            actor->flags = (uint8)(actor->flags | wreck_flags);
            spr_start_actor_fire(actor);
            destroy_player_vehicle(actor, 1);
            return;
        }
        set_vehicle_health(((sint16)player_state.health));
        equip_armor(((sint16)player_armor));
        actor->health = (uint16)player_state.health;
        if (!((sint16)actor->vehicle.contact))
            emit_wall_impact(&actor->draw.pos, &player_wall_hits, vehicle->outline, actor->vehicle.speed);
        uint32 wall_mask = player_wall_hits.mask;
        uint32 secondary = player_object_hits.mask;
        uint32 attempts = player_state.retries + 1;
        player_state.retries = attempts;
        actor->vehicle.contact = (uint16)(wall_mask | secondary);
        if ((sint32)attempts >= 5)
        {
            if (!is_player_car(actor))
            {
                actor->draw.pos = player_state.safe_pos;
                actor->vehicle.heading = player_state.safe_heading;
            }
            actor->vehicle.drive = 0;
            actor->vehicle.speed = 0;
            actor->vehicle.dx = 0;
            actor->vehicle.dz = 0;
            player_state.retries = 0;
        }
    }
    if (vehicle->contact)
        vehicle->origin = actor->draw.pos;
    vehicle->prev = actor->draw.pos;
    integrate_player_motion(actor);
    actor->draw.pos.ux = vehicle->origin.ux;
    actor->draw.pos.uz = vehicle->origin.uz;
    update_wheel_targets(actor, &player_ground);
    suspension_loads(actor, heights);
    actor->mission_role = (uint8)update_suspension(actor, vehicle->speed, heights);
    check_overhead_contact(actor);
    model = scaled_col_shape(col_shape_id(actor->draw.model));
    vehicle->angles.x = (uint16)vector_bearing((heights[3] + heights[2] - heights[0] - heights[1]) >> 1, model->len);
    vehicle->angles.z = (uint16)vector_bearing((heights[2] + heights[1] - heights[3] - heights[0]) >> 1, model->width);
    vehicle->angles.y = vehicle->yaw;
    if (actor->mission_role)
        vehicle->ground_angles.x = vehicle->angles.x;
    else
    {
        rock_vehicle(vehicle);
        vehicle->ground_angles.x = (uint16)vector_bearing((actor->wheels[3].height[2] + actor->wheels[2].height[2] - actor->wheels[0].height[2] - actor->wheels[1].height[2]) >> 1, model->len);
    }
    vehicle->ground_angles.y = vehicle->angles.y;
    vehicle->ground_angles.z = vehicle->angles.z;
    make_scene_rot(((sint16)vehicle->angles.x), ((sint16)vehicle->angles.y), ((sint16)vehicle->angles.z), &actor->draw.rot);
    uint32 time = frame_ticks << 16;
    if (time)
        suspension_ticks = (sint16)(time >> 16);
    sint32 vertical = (actor->draw.pos.uy - actor->vehicle.prev.uy) << 16, divisor = (sint32)time >> 16;
    actor->vehicle.vel.uy = vertical;
    if (divisor)
    {
        if (vertical == -2147483647 - 1 && divisor == -1)
            abort();
        actor->vehicle.vel.uy = vertical / divisor;
    }
    model = col_shape(col_shape_id(actor->draw.model));
    queue_actor_contact(actor, model->height, 0, 1, &vehicle->prev);
    sint32 sound;
    if (player_state.boost_ticks && (sint32)actor->vehicle.drive > 0 && (sint32)player_state.fuel > 0)
    {
        emit_vehicle_sprs(actor);
        sound_set_volume(vehicle_audio.nitro, 192);
    }
    else
    {
        sound = vehicle_audio.nitro;
        if (sound != -1)
            sound_set_volume(sound, 0);
    }
    uint32 distance = vector_len(vehicle->prev.ux - actor->draw.pos.ux, vehicle->prev.uz - actor->draw.pos.uz);
    player_state.fuel_distance += distance * (((sint32)actor->vehicle.speed >> 19) + 1);
    if (player_state.fuel_distance > 100000)
    {
        if (!player_state.unlimited_fuel)
            player_state.fuel -= 1;
        player_state.fuel_distance = 0;
    }
    if ((sint32)player_state.fuel <= 0)
    {
        player_state.speed_limit = 728160;
        player_state.base_speed = 728160;
    }
    uint32 force_mask = 0, excluded_mask = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        excluded_mask |= (actor->wheels[i].surface >> 16 & 15) << i;
        uint32 material, skid;
        if (actor->vehicle.surface_ticks)
        {
            skid = vehicle->surface_wheel[i];
            material = (uint8)(vehicle->flags >> 16);
        }
        else
        {
            skid = vehicle->skid[i];
            material = player_ground.material[i];
        }
        force_mask |= skid << i;
        surface[i] = (uint8)material;
    }
    update_wheel_tracks(actor, surface, force_mask, excluded_mask, 4);
    vehicle->flags &= 0xFFFF00FF;
    if (!(player_state.buttons & 64))
        player_state.fire_latch = 0;
    else if (!(player_state.fire_latch & 64))
        player_state.fire_latch = (sint16)fire_sel_weapon(actor) == -1 ? player_state.buttons : 0;
    uint32 buttons = player_state.buttons;
    if (buttons & 1)
        vehicle->flags |= 0x100;
    else if (buttons & 2)
        vehicle->flags |= 0xFF00;
    vehicle->flags = vehicle->flags & 0xFFFFFFF | ((buttons & 4) ? 0x10000000 : 0);
    ACTOR *owner = mission_targets.player;
    uint32 heading = ((sint16)vehicle->angles.y);
    player_state.speed = (sint32)((uint32)((sint32)actor->vehicle.speed >> 8) * 409) >> 16;
    player_state.pos = actor->draw.pos;
    player_state.heading = heading;
    update_player_wheels(owner);
    if (!time_trial.active)
    {
        if (player_state.smoke == 1 && (sint32)player_state.health < 513)
        {
            player_state.smoke = 2;
            start_trail_emitter(actor, 1);
        }
        if (!player_state.smoke && (sint32)player_state.health < 1025)
        {
            player_state.smoke = 1;
            start_trail_emitter(actor, 0);
        }
        sint32 state = player_state.smoke;
        if (state == 2 && (sint32)player_state.health >= 513)
        {
            player_state.smoke = 1;
            start_trail_emitter(actor, 0);
            state = player_state.smoke;
        }
        if (state == 1 && (sint32)player_state.health >= 1025)
        {
            player_state.smoke = 0;
            actor->trail_emitter = NULL;
        }
    }
    sint32 timer = player_state.boost_ticks;
    if (timer <= 0)
    {
        sound = vehicle_audio.nitro;
        player_state.speed_limit = player_state.base_speed;
        sound_stop_voice(sound);
        vehicle_audio.nitro = -1;
    }
    else
    {
        timer -= frame_ticks;
        player_state.boost_ticks = timer;
        if (timer <= 0)
        {
            uint32 base_speed = player_state.base_speed;
            player_state.boost_ticks = 0;
            player_state.speed_limit = base_speed;
        }
    }
    if (player_ground.material[0] < 10 && player_ground.material[1] < 10 && player_ground.material[2] < 10 && player_ground.material[3] < 10)
    {
        uint16 material = 0;
        terrain_height(&actor->draw.pos, NULL, &material, NULL);
        if (wheels_in_water(&player_ground, 1) && material == 6 && !actor->mission_role)
        {
            sink_player_vehicle(actor);
            start_sinking(actor, 0);
            return;
        }
    }
    else
    {
        if ((sint32)player_state.fuel < 100 && (sint32)player_credits > 0 && all_wheels_on(17))
        {
            uint32 refuel_ticks = player_state.refuel_ticks - ((sint16)frame_ticks);
            player_state.refuel_ticks = refuel_ticks;
            if ((sint16)refuel_ticks <= 0)
            {
                player_state.refuel_ticks = 8;
                uint32 money = player_credits;
                player_state.fuel += 1;
                player_credits = money - 5;
                sound_play(54, 6000, 128, NULL);
                if (player_state.speed_limit == 728160)
                {
                    uint32 speed = 18204 * ((sint16)engine_speed());
                    player_state.speed_limit = speed;
                    player_state.base_speed = speed;
                }
            }
        }
        if ((sint32)player_state.health < 2048 && (sint32)player_credits > 0 && all_wheels_on(18))
        {
            uint32 repair_ticks = frame_ticks << 16;
            uint32 health = player_state.health;
            sound_mix.reverb_depth = 4095;
            uint32 step = (sint32)(repair_ticks << 2) >> 16;
            health += step;
            uint32 money = player_credits;
            player_state.health = health;
            player_credits = money - ((sint32)(step * 5) >> 2);
            if ((sint32)health >= 2049)
                player_state.health = 2048;
            sound_play(54, 6000, 128, NULL);
        }
    }
    if ((sint32)player_credits < 0)
        player_credits = 0;
    uint32 visible_flags;
    uint32 visible = camera_control.follow.visible;
    player_object_hits.mask = 0;
    player_object_hits.secondary = 0;
    if (visible)
        visible_flags = is_player_car(actor) ? 0x82 : 2;
    else
        visible_flags = 0;
    uint32 flags = actor->flags;
    flags = visible ? flags | visible_flags : flags & 0x7D;
    actor->flags = (uint8)flags;
}
