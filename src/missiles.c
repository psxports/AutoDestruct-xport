#include <string.h>

#include "psx.h"
#include "guidance.h"
#include "weapons.h"
#include "ground_effects.h"
#include "sprite_effects.h"
#include "actor_contacts.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "scene_models.h"
#include "segment_collision.h"
#include "sound_voices.h"

static sint32 signed_angle(uint32 val)
{
    val &= 4095;
    return val > 2048 ? (sint32)val - 4096 : (sint32)val;
}

static ACTOR *find_missile_target(WORLD_VECTOR *pos, uint32 pitch, uint32 yaw, uint32 faction, uint16 *category)
{
    FUNCTION_MARKER(0x8006BD08, "1.EXE");
    const ACTOR_QUEUE *targets = visible_targets();
    ACTOR *best = NULL, *secondary = NULL;
    sint32 best_cost = 27200, secondary_cost = 27200;
    faction &= 127;
    for (uint32 i = 0; i < targets->count; ++i)
    {
        ACTOR *candidate = targets->items[i].actor;
        WORLD_VECTOR *point = &candidate->draw.pos;
        uint32 dx = point->ux - pos->ux, dz = point->uz - pos->uz;
        if (!dx && !dz)
            continue;
        uint32 kind = candidate->kind & 127;
        switch (kind)
        {
            case 0:
            case 8:
                if (!candidate->health || faction != 1 && faction != 7)
                    continue;
                break;
            case 1:
                if (faction != 8 && faction != 0)
                    continue;
                break;
            case 2:
                if (!candidate->health)
                    continue;
                break;
            case 7:
                if (!candidate->health || faction != 8 && faction != 0)
                    continue;
                break;
            default:
                continue;
        }
        sint32 angle = signed_angle(vector_bearing(dx, dz) - yaw);
        if (angle >= 1024 || angle <= -1024)
            continue;
        sint32 distance = vector_len(dx, dz);
        sint32 vertical = signed_angle(vector_bearing(point->uy - pos->uy, distance) - pitch);
        if (distance >= 10001 || (uint16)(vertical + 1023) >= 1423)
            continue;
        sint32 horizontal_cost = angle / 32, vertical_cost = vertical / 16;
        horizontal_cost = horizontal_cost * horizontal_cost * horizontal_cost;
        vertical_cost = vertical_cost * vertical_cost * vertical_cost;
        sint32 cost = (horizontal_cost < 0 ? -horizontal_cost : horizontal_cost) + (vertical_cost < 0 ? -vertical_cost : vertical_cost) + distance;
        if (kind == 2)
        {
            if (cost < secondary_cost && (uint16)seg_clear_path(pos, point, 0))
            {
                secondary = candidate;
                secondary_cost = cost;
            }
        }
        else if (cost < best_cost && (uint16)seg_clear_path(pos, point, 0))
        {
            best = candidate;
            best_cost = cost;
        }
    }
    *category = best != NULL;
    return best ? best : secondary;
}

static ACTOR *aim_missile(ACTOR *owner, MODEL_ANGLES *angles, uint16 *category)
{
    owner->methods->orientation(owner, angles);
    angles->y = (uint16)signed_angle(angles->y + 2048);
    return find_missile_target(&owner->draw.pos, angles->x, angles->y, owner->kind, category);
}

static ACTOR *find_camera_target(MODEL_ANGLES *angles, uint16 *category)
{
    FUNCTION_MARKER(0x8006BC98, "1.EXE");
    return aim_missile(scene_actors.camera_target, angles, category);
}

ACTOR *camera_weapon_target(ACTOR *fallback, uint16 *category)
{
    FUNCTION_MARKER(0x8006E6AC, "1.EXE");
    MODEL_ANGLES angles;
    ACTOR *target = find_camera_target(&angles, category);
    return target ? target : fallback;
}

ACTOR *launch_missile(ACTOR *owner, SHORT_POINT offset, uint32 speed, uint32 lateral, uint32 vertical, uint32 impulse, uint32 torque, uint32 duration)
{
    FUNCTION_MARKER(0x8006C094, "1.EXE");
    ACTOR *shot = create_model_actor(132);
    shot->draw.depth_bias = 8;
    if ((sint16)impulse)
        owner->methods->launch_impulse(owner, (uint32)(sint16)impulse, 0);
    if ((sint16)torque)
        owner->methods->launch_torque(owner, (uint32)(sint16)torque, (uint32)(sint16)duration);
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    make_scene_rot(angles.x, angles.y, angles.z, &shot->draw.rot);
    load_rot(&shot->draw.rot);
    xport_gte_write_data(0, offset.words[0]);
    xport_gte_write_data(1, offset.words[1]);
    xport_gte_execute(0x486012);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        shot->draw.pos.axis[axis] = owner->draw.pos.axis[axis] + xport_gte_read_data(25 + axis);
    }
    uint32 pitch = vertical + angles.x & 4095;
    uint32 heading = lateral + angles.y + 2048 & 4095;
    shot->missile.vel.ux = (sint32)(speed * game_sine[heading] + 2048) >> 12;
    shot->missile.vel.uz = (sint32)(speed * game_cosine[heading] + 2048) >> 12;
    shot->missile.vel.uy = (sint32)(speed * game_sine[pitch] + 2048) >> 12;
    WORLD_VECTOR motion;
    owner->methods->vel(owner, &motion);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        shot->missile.vel.axis[axis] += (sint32)(motion.axis[axis] + 32) >> 6;
    }
    shot->trigger = 0;
    return shot;
}

static void release_missile_target(ACTOR *shot)
{
    ACTOR *target = shot->missile.target;
    if (target)
    {
        --target->links;
        shot->missile.target = NULL;
        shot->block.target = NULL;
        release_object_block(&target->block);
    }
}

static void acquire_missile_target(ACTOR *shot, ACTOR *target)
{
    shot->missile.target = target;
    if (target)
    {
        ++target->links;
        retain_object_block(&target->block);
        shot->block.target = &target->block;
    }
}

static void update_missile(ACTOR *shot)
{
    FUNCTION_MARKER(0x8006C3D4, "1.EXE");
    if (!shot->visibility || shot->trigger)
    {
        release_missile_target(shot);
        sound_stop_loop(&shot->voice);
        if (shot->visibility)
            detonate_projectile(shot, shot->trigger);
        else
            deactivate_actor(shot);
        return;
    }
    uint32 force = 819;
    if (shot->missile.age >= 10)
    {
        force = 4096;
        if (shot->voice == -1)
            sound_start_loop(shot, &shot->voice, 2048, 19);
    }
    WORLD_VECTOR prev, contact;
    WORLD_VECTOR *pos = &shot->draw.pos;
    prev = *pos;
    if (shot->missile.search_delay >= 0)
    {
        shot->missile.search_delay -= (uint8)frame_ticks;
        if (shot->missile.search_delay < 0)
        {
            uint16 category;
            release_missile_target(shot);
            ACTOR *target = find_missile_target(pos, shot->missile.pitch, shot->missile.heading, shot->shooter->kind, &category);
            acquire_missile_target(shot, target);
            if (!target)
                shot->missile.search_delay = (sint8)((game_random() & 31) + 10);
        }
    }
    if (shot->missile.target)
        guide_projectile(shot, &shot->missile.target->draw.pos, 122880, force);
    else
        fly_unguided(shot, 122880, force);
    sint32 threshold = frame_ticks << 7;
    sint32 delta = prev.uy - pos->uy;
    if (delta < 0 ? threshold < (sint32)(pos->uy - prev.uy) : threshold < delta)
        shot->missile.age = 1200;
    else
        shot->missile.age += (uint16)frame_ticks;
    contact = prev;
    if ((uint16)clip_seg_to_map(&contact, pos) || (uint16)resolve_ground_contact(&contact, pos) || shot->missile.age >= 1200)
        trigger_projectile(shot);
    make_scene_rot(shot->missile.pitch, shot->missile.heading + 2048, 0, &shot->draw.rot);
    queue_actor_contact(shot, 136, 6, 1, &prev);
    update_projectile_trail(shot, scene_model_id(53), 150, 100, shot->kind);
}

static void configure_missile(ACTOR *shot, ACTOR *owner, ACTOR *target, MODEL_ANGLES angles, uint16 model, sint16 clearance, sint16 age)
{
    shot->missile.clearance = clearance;
    acquire_missile_target(shot, target);
    shot->missile.search_delay = target ? -1 : (sint8)((game_random() & 31) + 5);
    shot->update = update_missile;
    set_projectile_shooter(shot, owner);
    shot->draw.model = scene_model_id(model);
    shot->flags |= 2;
    shot->missile.heading = ((sint16)angles.y);
    shot->missile.age = age;
    shot->trail.initialized = 0;
    shot->missile.pitch = ((sint16)angles.x);
    if (target)
        set_target_flight(shot);
    else
        set_free_flight(shot);
    shot->voice = -1;
}

void fire_homer(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006C714, "1.EXE");
    static uint16 side;
    SHORT_POINT offset = {
        {(sint16)(300 * side - 150), -50, -200, 0}
    };
    ACTOR *shot = launch_missile(owner, offset, 5120, 0, 0, (uint32)-16, (uint32)-32, 6144);
    side ^= 1;
    MODEL_ANGLES angles;
    uint16 category;
    ACTOR *target = aim_missile(owner, &angles, &category);
    configure_missile(shot, owner, target, angles, 100, -272, 0);
    sound_play(20, 1024, 255, &shot->draw.pos);
    shot->weapon_type = (uint16)weapon;
    shot->kind = 48;
}

typedef struct
{
    SHORT_POINT offset;
    sint16 lateral, vertical, impulse, clearance, age;
} SALVO_ROUND;

static void launch_salvo(ACTOR *owner, uint32 weapon, uint32 speed, const SALVO_ROUND *rounds, uint32 count)
{
    MODEL_ANGLES angles;
    uint16 category;
    ACTOR *target = aim_missile(owner, &angles, &category);
    for (uint32 i = 0; i < count; ++i)
    {
        const SALVO_ROUND *round = &rounds[i];
        ACTOR *shot = launch_missile(owner, round->offset, speed, round->lateral, round->vertical, round->impulse, 0, 0);
        configure_missile(shot, owner, target, angles, 130, round->clearance, round->age);
        shot->weapon_type = (uint16)weapon;
        shot->kind = 0;
        if (!i)
            sound_play(20, 2048, 255, NULL);
    }
}

void fire_swarm(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006D4C8, "1.EXE");
    static const SALVO_ROUND rounds[] = {
        {{{-150, -20, 0, 0}}, 1024,  -200, 0,   -200, -30},
        {{{150, -20, 0, 0}},  -1024, -200, 0,   -200, -40},
        {{{0, -80, 0, 0}},    0,     -900, -16, -300, -30},
    };
    launch_salvo(owner, weapon, 0x2000, rounds, 3);
}

void fire_heavy_swarm(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006D908, "1.EXE");
    static const SALVO_ROUND rounds[] = {
        {{{0, -80, 0, 0}},    0,     -800, 0,   -400, -40},
        {{{40, -60, 0, 0}},   -600,  -300, 0,   -300, -35},
        {{{-40, -60, 0, 0}},  600,   -300, 0,   -300, -35},
        {{{150, -20, 0, 0}},  -1024, -100, 0,   -200, -30},
        {{{-150, -20, 0, 0}}, 1024,  -100, -16, -200, -30},
    };
    launch_salvo(owner, weapon, 0x3800, rounds, 5);
}
