#include <stdlib.h>
#include <string.h>

#include "game_trig.h"
#include "psx.h"
#include "weapons.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "map_objects.h"
#include "sprite_effects.h"
#include "scene_models.h"
#include "segment_collision.h"
#include "game_random.h"
#include "game_time.h"

void set_projectile_shooter(ACTOR *projectile, ACTOR *owner)
{
    projectile->shooter = owner;
    retain_object_block(&owner->block);
    projectile->block.retained = &owner->block;
}

void trigger_projectile(ACTOR *projectile)
{
    FUNCTION_MARKER(0x8002A8F0, "1.EXE");
    static const uint8 impact[] = {1, 3, 1, 1, 1, 9, 1, 1, 9, 1, 9, 9, 1, 1, 10, 10, 3, 6, 3, 1, 3, 6, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 0, 0};
    if (projectile->weapon_type >= sizeof(impact))
        abort();
    projectile->trigger = impact[projectile->weapon_type];
}

static void shrink_smoke(ACTOR *cloud)
{
    FUNCTION_MARKER(0x80040754, "1.EXE");
    cloud->draw.spr.radius -= 10 * frame_ticks;
    cloud->draw.spr.angle += frame_ticks * cloud->effect.cloud.spin;
    if (cloud->draw.spr.radius < 0)
    {
        cloud->draw.spr.radius = 0;
        deactivate_actor(cloud);
    }
}

static void expand_smoke(ACTOR *cloud)
{
    FUNCTION_MARKER(0x80040674, "1.EXE");
    uint32 tick = frame_ticks;
    cloud->draw.spr.angle += tick * cloud->effect.cloud.spin;
    if (cloud->draw.spr.radius < 500)
    {
        cloud->draw.spr.radius += 10 * tick;
        cloud->draw.pos.ux += tick * cloud->effect.cloud.dx;
        cloud->draw.pos.uy += tick * cloud->effect.cloud.dy;
        cloud->draw.pos.uz += tick * cloud->effect.cloud.dz;
    }
    cloud->effect.cloud.remaining -= tick;
    if (cloud->effect.cloud.remaining < 0)
        cloud->update = shrink_smoke;
}

static void emit_smoke_scr(ACTOR *emitter)
{
    FUNCTION_MARKER(0x80040500, "1.EXE");
    uint32 tick = frame_ticks;
    if (emitter->effect.dispenser.remaining <= 0)
    {
        deactivate_actor(emitter);
        return;
    }
    ACTOR *owner = emitter->owner;
    const WORLD_VECTOR offset = {0, 0, 300};
    transform_world_point(&owner->draw.rot, &owner->draw.pos, &offset, &emitter->draw.pos);
    emitter->effect.dispenser.remaining -= tick;
    while (tick > 0)
    {
        --tick;
        if (emitter->effect.dispenser.interval < 0)
        {
            ACTOR *cloud = create_spr_actor(40);
            cloud->draw.depth_bias = 11;
            cloud->draw.spr.radius = 50;
            cloud->draw.spr.angle = 0;
            cloud->draw.pos = emitter->draw.pos;
            cloud->flags |= 2;
            cloud->update = expand_smoke;
            cloud->effect.cloud.remaining = 1024;
            cloud->draw.model = scene_model_id(53);
            cloud->effect.cloud.dx = (sint16)(game_random() & 31) - 15;
            cloud->effect.cloud.dy = -9;
            cloud->effect.cloud.dz = (sint16)(game_random() & 31) - 15;
            cloud->effect.cloud.spin = (sint8)(game_random() & 31) - 15;
            emitter->effect.dispenser.interval = 1;
        }
        --emitter->effect.dispenser.interval;
    }
}

void deploy_smoke(ACTOR *owner, uint32 ignored)
{
    FUNCTION_MARKER(0x80040478, "1.EXE");
    ACTOR *emitter = create_child_spr(40, owner);
    emitter->draw.depth_bias = 11;
    emitter->draw.spr.radius = 50;
    emitter->draw.spr.angle = 0;
    emitter->flags |= 2;
    emitter->update = emit_smoke_scr;
    emitter->effect.dispenser.remaining = 64;
    emitter->effect.dispenser.interval = 1;
    emitter->draw.model = scene_model_id(53);
    sound_play(57, 1024, 128, NULL);
}

static void move_round(ACTOR *shot, WORLD_VECTOR *prev, WORLD_VECTOR *contact, uint32 delta)
{
    WORLD_VECTOR movement = {0, 0, delta};
    *prev = shot->draw.pos;
    translate_local(&shot->draw.rot, &shot->draw.pos, &movement);
    shot->projectile.distance -= (uint16)delta;
    *contact = *prev;
}

static void update_energy_shot(ACTOR *shot, uint32 plasma)
{
    if (shot->trigger)
    {
        detonate_projectile(shot, shot->trigger);
        return;
    }
    WORLD_VECTOR prev, contact;
    move_round(shot, &prev, &contact, (0 - frame_ticks) * shot->projectile.speed);
    if (plasma)
        start_fragment_cloud(&prev);
    if (shot->projectile.distance >= 20000)
    {
        deactivate_actor(shot);
        return;
    }
    if ((uint16)clip_seg_to_map(&contact, &shot->draw.pos))
    {
        if (!(game_random() & 63))
        {
            shot->trigger = 7;
            return;
        }
        emit_directed_spark(shot, &contact);
        trigger_projectile(shot);
    }
    else if ((uint16)resolve_ground_contact(&contact, &shot->draw.pos))
        trigger_projectile(shot);
    queue_actor_contact(shot, 136, 6, 1, &prev);
}

static void update_plasma(ACTOR *shot)
{
    FUNCTION_MARKER(0x8003DC50, "1.EXE");
    update_energy_shot(shot, 1);
}

static void update_laser(ACTOR *shot)
{
    FUNCTION_MARKER(0x8003E454, "1.EXE");
    update_energy_shot(shot, 0);
}

static void launch_energy_shot(ACTOR *owner, uint32 weapon, uint16 model, const WORLD_VECTOR *offset, ACTOR_UPDATE update)
{
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    ACTOR *shot = create_model_actor(60);
    make_scene_rot(angles.x, angles.y, angles.z, &shot->draw.rot);
    shot->draw.depth_bias = 8;
    shot->draw.pos = owner->draw.pos;
    shot->weapon_type = (uint16)weapon;
    set_projectile_shooter(shot, owner);
    shot->projectile.distance = 0;
    shot->trigger = 0;
    shot->flags |= 2;
    shot->update = update;
    shot->projectile.speed = 200;
    shot->draw.model = scene_model_id(model);
    translate_local(&shot->draw.rot, &shot->draw.pos, offset);
}

void fire_plasma(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003DB40, "1.EXE");
    const WORLD_VECTOR offset = {0, 0 - 125u, 0};
    launch_energy_shot(owner, weapon, 57, &offset, update_plasma);
    sound_play(41, 1024, 255, NULL);
}

static void launch_laser(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003E338, "1.EXE");
    sint16 side = owner->draw.rot.coefficient[9];
    const WORLD_VECTOR offset = {side ? 125 : 0 - 125u, 0 - 50u, 0};
    launch_energy_shot(owner, weapon, 49, &offset, update_laser);
    owner->draw.rot.coefficient[9] = side + 1 & 1;
}

static void update_muzzle_flash(ACTOR *flash)
{
    FUNCTION_MARKER(0x8003E07C, "1.EXE");
    if (flash->effect.lifetime < 0)
        deactivate_actor(flash);
    else
        flash->effect.lifetime -= (uint16)frame_ticks;
}

static void show_muzzle_flash(ACTOR *owner, MODEL_ANGLES angles, const WORLD_VECTOR *offset, uint16 model)
{
    FUNCTION_MARKER(0x8003DFB0, "1.EXE");
    ACTOR *flash = create_model_actor(56);
    flash->draw.depth_bias = 8;
    flash->draw.pos = owner->draw.pos;
    flash->draw.model = model;
    flash->flags |= 2;
    make_scene_rot(angles.x, angles.y, angles.z, &flash->draw.rot);
    flash->update = update_muzzle_flash;
    flash->effect.lifetime = 1;
    translate_local(&owner->draw.rot, &flash->draw.pos, offset);
}

static void update_bullet(ACTOR *shot)
{
    FUNCTION_MARKER(0x8003E0C8, "1.EXE");
    if (shot->trigger)
    {
        emit_bouncing_debris(&shot->draw.pos, NULL, 0, scene_model_id(38), 64, 0x8000, 1);
        detonate_projectile(shot, shot->trigger);
        return;
    }
    WORLD_VECTOR prev, contact;
    move_round(shot, &prev, &contact, (0 - frame_ticks) * shot->projectile.speed);
    if (shot->projectile.distance >= 20000)
    {
        deactivate_actor(shot);
        return;
    }
    if ((uint16)clip_seg_to_map(&contact, &shot->draw.pos) || (uint16)resolve_ground_contact(&contact, &shot->draw.pos))
    {
        emit_bouncing_debris(&shot->draw.pos, &contact, 0, scene_model_id(38), 64, 0x8000, 1);
        trigger_projectile(shot);
    }
    queue_actor_contact(shot, 136, 6, 1, &prev);
}

static void launch_bullet(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003DE6C, "1.EXE");
    MODEL_ANGLES angles;
    sint16 side = owner->draw.rot.coefficient[9];
    owner->methods->orientation(owner, &angles);
    ACTOR *shot = create_model_actor(60);
    make_scene_rot(angles.x, angles.y, angles.z, &shot->draw.rot);
    shot->draw.depth_bias = 8;
    const WORLD_VECTOR offset = {side ? 125 : 0 - 125u, 0 - 25u, use_close_player_offset(owner) ? 0 - 150u : 50};
    transform_world_point(&shot->draw.rot, &owner->draw.pos, &offset, &shot->draw.pos);
    shot->update = update_bullet;
    shot->weapon_type = (uint16)weapon;
    set_projectile_shooter(shot, owner);
    shot->projectile.speed = 600;
    shot->projectile.distance = 0;
    shot->trigger = 0;
    angles.z += game_random();
    show_muzzle_flash(owner, angles, &offset, scene_model_id(132));
    owner->draw.rot.coefficient[9] = side + 1 & 1;
}

static void update_cannon_round(ACTOR *shot)
{
    FUNCTION_MARKER(0x8003EE34, "1.EXE");
    if (shot->trigger)
    {
        detonate_projectile(shot, shot->trigger);
        return;
    }
    WORLD_VECTOR prev, contact;
    move_round(shot, &prev, &contact, -((sint32)(((uint32)shot->projectile.speed << 8) * (frame_ticks << 8)) >> 16));
    uint16 hit = (uint16)clip_seg_to_map(&contact, &shot->draw.pos);
    if (hit && !(game_random() & 15))
    {
        shot->trigger = 7;
        return;
    }
    if (hit || shot->projectile.distance >= 10240)
    {
        for (sint32 count = (sint8)shot->kind; count > 0; --count)
        {
            emit_directed_spark(shot, &contact);
        }
        trigger_projectile(shot);
    }
    else if ((uint16)resolve_ground_contact(&contact, &shot->draw.pos))
        trigger_projectile(shot);
    queue_actor_contact(shot, 136, 6, 1, &prev);
}

static void launch_cannon_round(ACTOR *owner, uint32 weapon, uint32 count)
{
    FUNCTION_MARKER(0x8003EC9C, "1.EXE");
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    ACTOR *shot = create_model_actor(60);
    shot->draw.depth_bias = 8;
    shot->draw.pos = owner->draw.pos;
    make_scene_rot(angles.x, angles.y, angles.z, &shot->draw.rot);
    shot->projectile.speed = 600;
    shot->update = update_cannon_round;
    shot->weapon_type = (uint16)weapon;
    shot->kind = (uint8)count;
    shot->projectile.distance = 0;
    set_projectile_shooter(shot, owner);
    shot->trigger = 0;
    const WORLD_VECTOR offset = {0, 0 - 80u, use_close_player_offset(owner) ? 0 - 200u : 0 - 250u};
    show_muzzle_flash(owner, angles, &offset, scene_model_id(58));
}

void fire_laser(ACTOR *object, uint32 mode)
{
    FUNCTION_MARKER(0x8003E2F0, "1.EXE");
    launch_laser(object, ((sint16)mode));
    sound_play(22, 1024, 192, &object->draw.pos);
}

void fire_double_laser(ACTOR *owner, uint32 damage)
{
    FUNCTION_MARKER(0x8003E278, "1.EXE");
    damage = ((sint16)damage);
    launch_laser(owner, damage);
    launch_laser(owner, damage);
    sound_play(22, 1024, 0xC0, NULL);
    sound_play(22, 1536, 0xC0, NULL);
}

void fire_machine_gun(ACTOR *owner, uint32 damage)
{
    FUNCTION_MARKER(0x8003DE24, "1.EXE");
    launch_bullet(owner, ((sint16)damage));
    sound_play(32, 2048, 0xFF, &owner->draw.pos);
}

void fire_twin_machine_guns(ACTOR *owner, uint32 damage)
{
    FUNCTION_MARKER(0x8003DDC4, "1.EXE");
    damage = ((sint16)damage);
    launch_bullet(owner, damage);
    launch_bullet(owner, damage);
    sound_play(31, 2048, 0xFF, NULL);
}

void fire_cannon(ACTOR *owner, uint32 damage)
{
    FUNCTION_MARKER(0x8003EDF4, "1.EXE");
    launch_cannon_round(owner, ((sint16)damage), 2);
    sound_play(24, 2048, 0xC0, NULL);
}

void fire_heavy_cannon(ACTOR *owner, uint32 damage)
{
    FUNCTION_MARKER(0x8003EDB4, "1.EXE");
    launch_cannon_round(owner, ((sint16)damage), 4);
    sound_play(24, 1540, 0xC0, NULL);
}

static uint32 follow_rocket_terrain(WORLD_VECTOR *pos, sint16 *vel, uint32 bounce, sint16 offset)
{
    FUNCTION_MARKER(0x8003E5C4, "1.EXE");
    sint32 speed = *vel;
    sint32 ground = 0 - terrain_height(pos, NULL, NULL, NULL) - offset;
    sint32 y = pos->y;
    if (y != ground)
    {
        speed += 5 * (sint32)frame_ticks;
        pos->uy += speed;
        y = pos->y;
        if (ground < y)
        {
            sint32 difference = ground - (uint32)y;
            if (difference < -128 * (sint32)frame_ticks)
                return 1;
            pos->uy = ground;
            speed = (sint16)(bounce + difference);
        }
    }
    *vel = (sint16)speed;
    return 0;
}

static void update_rocket(ACTOR *rocket)
{
    FUNCTION_MARKER(0x8003E988, "1.EXE");
    uint32 step = frame_ticks;
    if (rocket->trigger)
    {
        sound_stop_loop(&rocket->voice);
        detonate_projectile(rocket, rocket->trigger);
        return;
    }
    WORLD_VECTOR prev, contact;
    WORLD_VECTOR *pos = &rocket->draw.pos;
    prev = *pos;
    uint32 delta = (sint32)(0 - 60 * step * rocket->projectile.speed) / 50;
    rocket->projectile.distance -= delta;
    WORLD_VECTOR movement = {0, 0, delta};
    rotate_world_vector(&rocket->draw.rot, &movement, &movement);
    pos->ux += movement.ux;
    pos->uz += movement.uz;
    uint32 old_y = pos->uy;
    uint32 terrain = follow_rocket_terrain(pos, &rocket->projectile.vertical_speed, movement.uy, 200);
    uint32 heading = vector_bearing(movement.ux, movement.uz) - ((sint16)rocket->projectile.yaw);
    if ((sint32)heading < 0)
        heading = 0 - heading;
    uint32 len = vector_len(movement.ux, movement.uz);
    uint32 angle = 0 - ((sint16)vector_bearing((heading < 1025 ? pos->uy - old_y : old_y - pos->uy), len));
    angle = approach_angle(((sint16)rocket->projectile.pitch), ((sint16)angle), 10 * frame_ticks);
    rocket->projectile.pitch = (uint16)angle;
    make_pitch_yaw_rot(angle, rocket->projectile.yaw, &rocket->draw.rot);
    if (rocket->projectile.speed < 200)
        rocket->projectile.speed += (sint32)(60 * step * rocket->projectile.acceleration) / 50;
    else
        rocket->projectile.speed = 200;
    update_projectile_trail(rocket, scene_model_id(23), 150, rocket->projectile.trail_limit, 48);
    contact = prev;
    uint16 hit = (uint16)clip_seg_to_map(&contact, pos);
    if (hit && !(game_random() & 15))
    {
        rocket->trigger = 7;
        return;
    }
    if (hit || rocket->projectile.distance >= 18000 || terrain)
        trigger_projectile(rocket);
    queue_actor_contact(rocket, 136, 6, 1, &prev);
}

static ACTOR *launch_rocket(ACTOR *owner, uint32 weapon, uint32 acceleration)
{
    FUNCTION_MARKER(0x8003E690, "1.EXE");
    static const sint16 trail_limits[] = {150, 150, 125, 100};
    if (acceleration >= 4)
        abort();
    sint16 side = owner->draw.rot.coefficient[9];
    const ACTOR_METHODS *methods = owner->methods;
    sint32 speed = (sint32)methods->speed(owner) >> 16;
    uint16 heading = (uint16)(methods->heading(owner) + 2048);
    MODEL_ANGLES angles;
    methods->orientation(owner, &angles);
    sint32 difference = (heading - angles.y & 4095) - 2048;
    if (difference < 0)
        difference = -difference;
    if (difference < 1024)
        speed = -speed;
    ACTOR *rocket = create_model_actor(92);
    rocket->draw.depth_bias = 8;
    rocket->draw.pos = owner->draw.pos;
    rocket->flags |= 2;
    rocket->draw.model = scene_model_id(130);
    make_pitch_yaw_rot(angles.x, angles.y, &rocket->draw.rot);
    rocket->update = update_rocket;
    set_projectile_shooter(rocket, owner);
    rocket->weapon_type = (uint16)weapon;
    rocket->projectile.speed = (sint16)speed;
    rocket->projectile.acceleration = (sint16)acceleration;
    rocket->projectile.distance = 0;
    rocket->projectile.vertical_speed = 0;
    rocket->voice = -1;
    rocket->projectile.yaw = angles.y;
    rocket->projectile.trail_limit = trail_limits[acceleration];
    rocket->projectile.pitch = angles.x;
    const WORLD_VECTOR offset = {side ? 125 : 0 - 125u, 0 - 150u, (uint32)rocket->projectile.speed * frame_ticks};
    translate_local(&rocket->draw.rot, &rocket->draw.pos, &offset);
    rocket->trail.initialized = 0;
    rocket->trigger = 0;
    owner->draw.rot.coefficient[9] = side + 1 & 1;
    return rocket;
}

void fire_rocket(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003E868, "1.EXE");
    ACTOR *rocket = launch_rocket(owner, weapon, 3);
    sound_play(50, 2048, 255, NULL);
    sound_start_loop(rocket, &rocket->voice, 2048, 26);
}

void fire_medium_rocket(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003E8C8, "1.EXE");
    ACTOR *rocket = launch_rocket(owner, weapon, 2);
    sound_play(35, 2048, 255, NULL);
    sound_start_loop(rocket, &rocket->voice, 1800, 49);
}

void fire_heavy_rocket(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003E928, "1.EXE");
    ACTOR *rocket = launch_rocket(owner, weapon, 1);
    sound_play(35, 2048, 255, NULL);
    sound_start_loop(rocket, &rocket->voice, 1600, 26);
}
