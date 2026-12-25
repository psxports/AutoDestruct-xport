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
#include <string.h>

static void update_grenade(ACTOR *shot)
{
    FUNCTION_MARKER(0x8006CE00u, "1.EXE");
    if (shot->trigger)
    {
        detonate_projectile(shot, shot->trigger);
        return;
    }
    shot->missile.age += (uint16)frame_ticks;
    uint32 previous[3], *position = shot->draw.position;
    memcpy(previous, position, sizeof(previous));
    advance_grenade(shot, 102400, 512);
    if ((uint16)clip_segment_to_map(previous, position))
        trigger_projectile(shot);
    else
    {
        sint16 surface = (sint16)resolve_ground_contact(previous, position);
        if (surface == 6)
        {
            start_sinking(shot, 3);
            deactivate_actor(shot);
            return;
        }
        if (surface)
            trigger_projectile(shot);
    }
    queue_actor_contact(shot, 136, 6, 1, previous);
}

static void update_bouncer(ACTOR *shot)
{
    FUNCTION_MARKER(0x8006D010u, "1.EXE");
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
    uint32 previous[3], contact[3], *position = shot->draw.position;
    uint32 *velocity = shot->missile.velocity;
    memcpy(previous, position, sizeof(previous));
    memcpy(contact, previous, sizeof(contact));
    sint16 normal[3];
    uint16 surface = 0;
    uint32 ground_y, grounded = 0;
    uint32 first = terrain_height(previous, NULL, NULL, NULL) + position[1];
    // keep the current surface when rolling stops before a second contact
    uint32 difference = terrain_height(previous, NULL, &surface, NULL) + position[1];
    if ((sint32)first < 0)
        difference = 0u - difference;
    uint32 vertical = (sint32)velocity[1] < 0 ? 0u - velocity[1] : velocity[1];
    if ((sint32)difference < 10 && (sint32)vertical < 5120)
    {
        roll_grenade(shot, normal, &surface);
        grounded = 1;
        ground_y = position[1];
        uint32 length = vector_length(previous[0] - position[0], previous[2] - position[2]);
        shot->missile.roll -= length << 4;
        uint32 heading = vector_bearing(velocity[0], velocity[2]);
        make_scene_rotation(shot->missile.roll, heading, 0, &shot->draw.rotation);
    }
    else
    {
        advance_grenade(shot, 102400, 512);
        ground_y = 0u - terrain_height(position, normal, &surface, NULL);
    }
    contact[1] -= 20;
    if ((uint16)clip_segment_to_map(contact, position))
    {
        uint32 x = velocity[0] << 6, z = velocity[2] << 6;
        reflect_motion(contact[0], contact[2], &x, &z);
        velocity[0] = (uint32)((sint32)(x + 32) >> 6);
        velocity[2] = (uint32)((sint32)(z + 32) >> 6);
    }
    else
    {
        if (!ground_y)
            goto destroy;
        if ((sint32)position[1] < (sint32)ground_y)
            goto effects;
        if (surface == 6)
        {
            start_sinking(shot, 3);
            deactivate_actor(shot);
            return;
        }
        if (grounded)
            goto effects;
        bounce_grenade(normal, velocity);
        position[1] = ground_y;
    }
    if (shot->visibility < 3)
        return;
    sound_play(2, 2048, 0, position);
effects:
    if (shot->visibility >= 3)
        queue_actor_contact(shot, 136, grounded ? 4 : 6, 1, previous);
    return;
destroy:
    trigger_projectile(shot);
    detonate_projectile(shot, shot->trigger);
}

static uint32 launch_grenade(ACTOR *owner, uint32 weapon, ACTOR_UPDATE update)
{
    SHORT_POINT offset = {{0, -100, 0, 0}};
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
    return sound_play(17, 2048, 255, shot->draw.position);
}

void fire_grenade(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006CF20u, "1.EXE");
    launch_grenade(owner, weapon, update_grenade);
}

void fire_bouncer(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8006D3D4u, "1.EXE");
    launch_grenade(owner, weapon, update_bouncer);
}
