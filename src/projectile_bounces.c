#include <string.h>

#include "guidance.h"
#include "weapons.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "map_objects.h"
#include "camera_view.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "segment_collision.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"
#include "projectile_motion.h"

static void update_grenade(ACTOR *shot)
{
    FUNCTION_MARKER(0x8006CE00, "1.EXE");
    if (shot->trigger)
    {
        detonate_projectile(shot, shot->trigger);
        return;
    }
    shot->missile.age += (uint16)frame_ticks;
    WORLD_VECTOR prev;
    WORLD_VECTOR *pos = &shot->draw.pos;
    prev = *pos;
    advance_grenade(shot, 102400, 512);
    if ((uint16)clip_seg_to_map(&prev, pos))
        trigger_projectile(shot);
    else
    {
        sint16 surface = (sint16)resolve_ground_contact(&prev, pos);
        if (surface == 6)
        {
            start_sinking(shot, 3);
            deactivate_actor(shot);
            return;
        }
        if (surface)
            trigger_projectile(shot);
    }
    queue_actor_contact(shot, 136, 6, 1, &prev);
}

static void update_bouncer(ACTOR *shot)
{
    FUNCTION_MARKER(0x8006D010, "1.EXE");
    if (!shot->visibility)
    {
        deactivate_actor(shot);
        return;
    }
    if (shot->trigger)
    {
        detonate_projectile(shot, shot->trigger);
        return;
    }
    shot->missile.age += (uint16)frame_ticks;
    if (shot->missile.age >= 1201)
        goto destroy;
    WORLD_VECTOR prev, contact;
    WORLD_VECTOR *pos = &shot->draw.pos;
    WORLD_VECTOR *vel = &shot->missile.vel;
    prev = *pos;
    contact = prev;
    SHORT_VECTOR n;
    uint16 surface = 0;
    uint32 ground_y, grounded = 0;
    sint32 ground_delta = terrain_height(&prev, NULL, NULL, NULL) + pos->uy;
    // keep the current surface when rolling stops before a second contact
    uint32 difference = terrain_height(&prev, NULL, &surface, NULL) + pos->uy;
    if (ground_delta < 0)
        difference = 0 - difference;
    if ((sint32)difference < 10 && (sint32)(vel->y < 0 ? 0 - vel->uy : vel->uy) < 5120)
    {
        roll_grenade(shot, &n, &surface);
        grounded = 1;
        ground_y = pos->uy;
        uint32 len = vector_len(prev.ux - pos->ux, prev.uz - pos->uz);
        shot->missile.roll -= len << 4;
        uint32 heading = vector_bearing(vel->ux, vel->uz);
        make_scene_rot(shot->missile.roll, heading, 0, &shot->draw.rot);
    }
    else
    {
        advance_grenade(shot, 102400, 512);
        ground_y = 0 - terrain_height(pos, &n, &surface, NULL);
    }
    contact.uy -= 20;
    if ((uint16)clip_seg_to_map(&contact, pos))
    {
        uint32 x = vel->ux << 6, z = vel->uz << 6;
        reflect_motion(contact.ux, contact.uz, &x, &z);
        vel->ux = (sint32)(x + 32) >> 6;
        vel->uz = (sint32)(z + 32) >> 6;
    }
    else
    {
        if (!ground_y)
            goto destroy;
        if (pos->y < (sint32)ground_y)
            goto effects;
        if (surface == 6)
        {
            start_sinking(shot, 3);
            deactivate_actor(shot);
            return;
        }
        if (grounded)
            goto effects;
        bounce_grenade(&n, vel);
        pos->uy = ground_y;
    }
    if (shot->visibility < 3)
        return;
    sound_play(2, 2048, 0, pos);
effects:
    if (shot->visibility >= 3)
        queue_actor_contact(shot, 136, grounded ? 4 : 6, 1, &prev);
    return;
destroy:
    trigger_projectile(shot);
    detonate_projectile(shot, shot->trigger);
}

static uint32 launch_grenade(ACTOR *owner, uint32 weapon, ACTOR_UPDATE update)
{
    SHORT_POINT offset = {
        {0, -100, 0, 0}
    };
    ACTOR *shot = launch_missile(owner, offset, 30720, 0, (uint32)-600, (uint32)-16, 0, 0);
    shot->missile.pitch = 1024;
    shot->update = update;
    shot->missile.heading = 0;
    shot->missile.age = 0;
    set_projectile_shooter(shot, owner);
    shot->weapon_type = (uint16)weapon;
    shot->missile.roll = 0;
    shot->draw.model = scene_model_id(121);
    shot->flags |= 2;
    return sound_play(17, 2048, 255, &shot->draw.pos);
}

void fire_grenade(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006CF20, "1.EXE");
    launch_grenade(owner, weapon, update_grenade);
}

void fire_bouncer(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006D3D4, "1.EXE");
    launch_grenade(owner, weapon, update_bouncer);
}
