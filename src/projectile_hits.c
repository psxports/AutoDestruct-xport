#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_time.h"
#include "game_trig.h"
#include "mission.h"
#include "player_state.h"
#include "segment_collision.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "weapons.h"
#include "psx.h"

DAMAGE_DISPLAY damage_disp[3];
uint32 traffic_kills, traffic_warning, player_invulnerable;

uint32 reset_damage_disp(void)
{
    FUNCTION_MARKER(0x80057C7C, "1.EXE");
    for (int i = 0; i < 3; ++i)
    {
        damage_disp[i].maximum = 0;
        damage_disp[i].health = 0;
    }
    return 0;
}

static void show_damage(const ACTOR *actor)
{
    damage_disp[0].health = actor->health;
    damage_disp[0].maximum = actor->ai.initial_health;
    damage_disp[0].armor = (uint8)actor->armor;
}

static void clear_damage(void)
{
    damage_disp[0].health = 0;
    damage_disp[0].armor = 0;
}

static int damage_mission_vehicle(ACTOR *src, ACTOR *target)
{
    FUNCTION_MARKER(0x8002A908, "1.EXE");
    target->ai.retreat = 1;
    uint32 amount = apply_weapon_damage(&target->armor, ((sint16)src->weapon_type));
    if (!target->health)
        return 1;
    if (target->health != 32767)
        target->health = (uint16)(target->health - amount);
    sint32 initial = (sint16)target->ai.initial_health;
    if (initial >> 2 >= (sint16)target->health)
        start_trail_emitter(target, 1);
    else if (initial >> 1 >= (sint16)target->health)
        start_trail_emitter(target, 0);
    if (target->team == 1)
        show_damage(target);
    if ((sint16)target->health > 0)
        return 1;
    clear_damage();
    target->health = 0;
    sound_stop_loop(&target->voice);
    target->flags &= 127;
    return 0;
}

void damage_vehicle(ACTOR *shot, ACTOR *actor, uint16 category)
{
    FUNCTION_MARKER(0x8002AA2C, "1.EXE");
    ACTOR *target = actor;
    trigger_projectile(shot);
    if (category == 1)
    {
        uint16 armor = 0;
        uint32 damage = apply_weapon_damage(&armor, ((sint16)shot->weapon_type));
        if (!target->health)
            return;
        target->health = (uint16)(target->health - damage);
        if ((sint16)target->health > 0)
            return;
        target->health = 0;
        sound_stop_loop(&target->voice);
        if (shot->shooter == mission_targets.player)
        {
            if (!mission_result)
                ++traffic_kills;
            if (traffic_kills == 10 || traffic_kills == 20 || traffic_kills == 40)
            {
                traffic_warning = 90;
                if (traffic_kills == 40)
                    mission_result = 2;
            }
        }
    }
    else if (!category)
    {
        if (!player_state.health || player_invulnerable)
            return;
        uint32 damage = ((sint16)apply_weapon_damage(&player_armor, ((sint16)shot->weapon_type)));
        equip_armor(((sint16)player_armor));
        player_state.health -= damage;
        set_vehicle_health(((sint16)player_state.health));
        if ((sint32)player_state.health > 0)
            return;
        player_state.health = 0;
    }
    else if (category == 2)
    {
        if (damage_mission_vehicle(shot, target))
            return;
    }
    else if (category == 9)
    {
        target = mission_actor((sint16)actor->tow_vehicle_id);
        category = target->trigger;
        if (!target->health || damage_mission_vehicle(shot, target))
            return;
        actor->trigger = 9;
        actor->health = 0;
        actor->kind = 2;
        start_wreck_motion(actor);
        spr_start_actor_fire(actor);
    }
    target->trigger = category;
    shot->trigger = 4;
    start_wreck_motion(target);
    spr_start_actor_fire(target);
}

static sint32 contact_distance(uint32 a, uint32 b)
{
    uint32 difference = a - b;
    return ((sint32)difference < 0 ? b - a : difference);
}

uint32 collide_pedestrian(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002C9D4, "1.EXE");
    ACTOR *actor = left->actor, *person = right->actor;
    const WORLD_VECTOR *a = &actor->draw.pos;
    const WORLD_VECTOR *b = &person->draw.pos;
    if (contact_distance(b->ux, a->ux) >= 220 || contact_distance(b->uz, a->uz) >= 220 || contact_distance(b->uy, a->uy) >= 300)
    {
        if ((sint16)person->health < 0 && vector_len(a->ux - b->ux, a->uz - b->uz) < 600)
        {
            person->trigger = 128;
            person->pedestrian.next_heading = (uint16)(vector_bearing(a->ux - b->ux, a->uz - b->uz) + 2048);
        }
        return 0;
    }
    WORLD_VECTOR motion = {0};
    person->trigger = 255;
    actor->methods->vel(actor, &motion);
    person->methods->apply_vel(person, &motion);
    if ((sint16)person->health > 0)
    {
        person->health -= (uint16)(vector_len(motion.ux, motion.uz) >> 16);
        if (person->team == 1)
            show_damage(person);
        if ((sint16)person->health < 0)
        {
            person->health = 0;
            clear_damage();
        }
    }
    return 0;
}

uint32 projectile_hit_pedestrian(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002CBD8, "1.EXE");
    ACTOR *shot = left->actor, *person = right->actor;
    const WORLD_VECTOR *pos = &person->draw.pos;
    if (contact_distance(shot->draw.pos.uy, pos->uy) > left->size + right->size || person == shot->shooter || !person->health)
        return 0;
    static const SHORT_POINT sq[4] = {
        {.x = 100,  .z = -100},
        {.x = 100,  .z = 100 },
        {.x = -100, .z = 100 },
        {.x = -100, .z = -100},
    };
    uint32 x = pos->ux, z = pos->uz;
    WORLD_VECTOR prev = {left->prev.ux - x, 0, left->prev.uz - z};
    WORLD_VECTOR cur = {shot->draw.pos.ux - x, 0, shot->draw.pos.uz - z};
    if (!(uint16)clip_seg_to_quad(&cur, &prev, sq))
        return 0;
    person->trigger = 255;
    uint32 angle = vector_bearing(shot->draw.pos.ux - left->prev.ux, shot->draw.pos.uz - left->prev.uz) & 4095;
    WORLD_VECTOR impulse = {(uint32)game_sine[angle] << 8, 0, (uint32)game_cosine[angle] << 8};
    person->methods->apply_vel(person, &impulse);
    shot->draw.pos.ux = x + prev.ux;
    shot->draw.pos.uz = z + prev.uz;
    trigger_projectile(shot);
    if ((sint16)person->health < 0)
        return 0;
    uint32 damage = apply_weapon_damage(&person->armor, ((sint16)shot->weapon_type));
    person->health = (uint16)(person->health - damage);
    if ((sint16)person->health < 0)
    {
        person->health = 0;
        clear_damage();
    }
    else if (person->health && person->team == 1)
        show_damage(person);
    return 0;
}

static uint16 player_hit_mask(uint16 code)
{
    switch (code)
    {
        case 1:
        case 2048:
            return 1;
        case 4:
        case 8:
            return 4;
        case 32:
        case 64:
            return 16;
        case 256:
        case 512:
            return 64;
        case 2:
            return 2;
        case 16:
            return 8;
        default:
            return 0;
    }
}

uint32 projectile_hit_model(const CONTACT *left, const CONTACT *right)
{
    FUNCTION_MARKER(0x8002CE90, "1.EXE");
    ACTOR *actor = left->actor, *shot = right->actor;
    if (actor == shot->shooter)
        return 0;
    sint32 bound = col_half_height(actor) + right->size;
    if (bound < contact_distance(actor->draw.pos.uy, shot->draw.pos.uy))
        return 0;
    uint32 mode = left->category;
    if ((mode == 2 || !mode) && shot->shooter->team == actor->team || mode == 9 && shot->shooter->team == actor->owner->team)
        return 0;
    uint32 x = actor->draw.pos.ux, z = actor->draw.pos.uz;
    WORLD_VECTOR start = {right->prev.ux - x, 0, right->prev.uz - z};
    WORLD_VECTOR end = {shot->draw.pos.ux - x, 0, shot->draw.pos.uz - z};
    SHORT_POINT corners[4];
    if (mode)
        rotate_symmetric_corners(actor, col_shape(col_shape_id(actor->draw.model)), corners);
    uint16 code = (uint16)clip_seg_to_quad(&start, &end, mode ? corners : actor->vehicle.outline);
    if (!code)
        return 0;
    trigger_projectile(shot);
    if (mode == 7 || mode == 10)
    {
        actor->trigger = 12;
        WORLD_VECTOR motion;
        for (int i = 0; i < 3; ++i)
        {
            uint32 delta = (shot->draw.pos.axis[i] - right->prev.axis[i]) << 16;
            motion.axis[i] = frame_ticks ? (uint32)((sint32)delta / (sint32)frame_ticks) : delta;
        }
        actor->methods->apply_vel(actor, &motion);
    }
    else if (mode == 8)
        actor->trigger = 12;
    else
    {
        if (!mode)
        {
            uint16 mask = player_hit_mask(code);
            if (mask)
                player_object_hits.mask = mask;
        }
        damage_vehicle(shot, actor, (uint16)mode);
    }
    shot->draw.pos.ux = x + end.ux;
    shot->draw.pos.uz = z + end.uz;
    return 0;
}
