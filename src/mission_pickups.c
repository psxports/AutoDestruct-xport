#include <stdlib.h>
#include <string.h>

#include "psx.h"
#include "hud.h"
#include "time_trial.h"
#include "game_data.h"
#include "camera_view.h"
#include "player_state.h"
#include "mission.h"
#include "actor_animation.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "weapons.h"

typedef struct
{
    WORLD_VECTOR pos;
    sint16 id, kind, prerequisite, release_id;
    uint8 marked, enabled, reserved[2], role, unused;
    sint16 respawn, events[4], amount, level;
} PICKUP_RECORD;

_Static_assert(sizeof(PICKUP_RECORD) == 40, "pickup record");

PICKUP_STATE pickups;

static void wait_for_bomb(ACTOR *actor);
static void update_pickup(ACTOR *actor);

static void show_pickup(uint32 kind, uint32 level)
{
    FUNCTION_MARKER(0x800595F0, "1.EXE");
    pickups.kind = kind;
    pickups.level = level;
    pickups.changed = 1;
    hud.fuel_chime = 0;
    hud.health_chime = 0;
}

static sint32 pickup_distance(const ACTOR *actor, uint32 axis)
{
    uint32 delta = actor->draw.pos.axis[axis] - mission_targets.player->draw.pos.axis[axis];
    return ((sint32)delta < 0 ? 0 - delta : delta);
}

static int pickup_in_range(ACTOR *actor)
{
    if (pickup_distance(actor, 0) >= 501 || pickup_distance(actor, 2) >= 501)
        return 0;
    uint32 shape = col_shape_id(actor->draw.model);
    return pickup_distance(actor, 1) <= col_shape(shape)->height + 400;
}

static void clear_pickup_target(ACTOR *actor)
{
    if (actor->mission_role && mission_actor(mission_targets.primary) == actor)
        reset_objectives();
}

static void rotate_pickup(ACTOR *actor, uint16 phase)
{
    GAME_ROTATION *rot = &actor->parts[0].rot;
    make_yaw_rot(((sint16)phase), rot);
    compose_rot(&actor->draw.rot, rot, rot);
}

static int bomb_expired(ACTOR *actor)
{
    FUNCTION_MARKER(0x800464B0, "1.EXE");
    actor->pickup.phase -= frame_ticks;
    if ((sint16)actor->pickup.phase < 0)
    {
        --actor->pickup.amount;
        actor->pickup.phase = (uint16)mission_tick_rate;
        if (actor->pickup.amount < 0)
        {
            pickups.seconds = 0;
            actor->pickup.amount = 0;
            if (actor->pickup.level == 27 || actor->pickup.level == 28)
            {
                queue_blast(3072, &actor->draw.pos);
                start_blast_wave(actor);
                deactivate_actor(actor);
                sound_play(13, 576, 128, &actor->draw.pos);
            }
            return 1;
        }
    }
    if (pickups.extra)
    {
        actor->pickup.amount += pickups.extra;
        pickups.extra = 0;
    }
    pickups.seconds = actor->pickup.amount;
    return 0;
}

static int finish_bomb(ACTOR *actor, int carried)
{
    FUNCTION_MARKER(0x800465A8, "1.EXE");
    if (send_result_message(actor) || mission_actor_cancelled(actor))
    {
        pickups.seconds = 0;
        actor->update = idle_actor;
        clear_pickup_target(actor);
        return 1;
    }
    if (mission_result)
        return 1;
    if (!bomb_expired(actor))
        return 0;
    actor->mission_pending = actor->mission_active = 0;
    actor->update = wait_for_bomb;
    clear_pickup_target(actor);
    if (demo_mode)
        return 1;
    ACTOR *player = mission_targets.player;
    if (carried)
    {
        start_wreck_motion(player);
        spr_start_actor_fire(player);
    }
    else
    {
        camera_control.prev_mode = camera_control.follow.mode;
        raise_camera_mode(2);
        player->flags |= 130;
        mission_result = 2;
        queue_message(player->events[3], 0, 3);
    }
    return 1;
}

static void carry_bomb(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004674C, "1.EXE");
    if (!finish_bomb(actor, 1))
        actor->draw.pos = mission_targets.player->draw.pos;
}

static void update_bomb(ACTOR *actor)
{
    FUNCTION_MARKER(0x800467A4, "1.EXE");
    if (finish_bomb(actor, 0) || actor->visibility < 6)
        return;
    actor->pickup.kind += (5120 * (frame_ticks << 8)) >> 16;
    rotate_pickup(actor, actor->pickup.kind);
    if (!pickup_in_range(actor))
        return;
    show_pickup(4, 28);
    clear_pickup_target(actor);
    if (actor->mission_role == 1 || actor->mission_role == 2)
    {
        --mission_data.objects[actor->mission_role - 1][0];
        check_mission_result(0);
    }
    actor->mission_active = 1;
    actor->release_id = -1;
    actor->update = carry_bomb;
    actor->pickup.phase = (uint16)mission_tick_rate;
    if (!actor->pickup.collected)
    {
        queue_message(actor->events[1], actor->mission_id, 1);
        actor->pickup.collected = 1;
    }
    actor->flags = 1;
}

static void wait_for_bomb(ACTOR *actor)
{
    FUNCTION_MARKER(0x800469E8, "1.EXE");
    if (!send_result_message(actor))
        activate_mission_actor(actor, update_bomb, 1);
    else
        actor->flags |= 2;
}

static void collect_pickup(ACTOR *object)
{
    FUNCTION_MARKER(0x80046A58, "1.EXE");
    sint32 kind = object->pickup.kind, level = object->pickup.level;
    sint32 amount = object->pickup.amount, high, low, next;
    show_pickup(kind, level);
    switch (kind)
    {
        case 0:
            if (mission_data.time_limit)
            {
                add_mission_time((sint16)amount);
            }
            break;
        case 3:
            high = player_armor >> 8;
            low = (uint8)player_armor;
            next = low;
            if (level - 1 < high)
            {
                next = amount;
                if (low >= amount)
                    next = low + 16 * level;
            }
            else
            {
                high = level - 1;
                if (low < amount)
                    next = amount;
            }
            if ((sint16)next >= 256)
                next = 255;
            player_armor = (uint16)((uint32)high << 8 & 0xFF00 | next & 255);
            equip_armor(((sint16)player_armor));
            break;
        case 4:
            unlock_weapon(level);
            add_ammo(level, amount);
            break;
        case 7:
            add_ammo(level, amount);
            break;
        case 6:
            add_nitro();
            break;
        case 12:
            level = object->pickup.level - 1;
            if ((sint16)equipped_engine() < level)
            {
                equip_engine(level);
                uint32 engine_limit = ((sint16)engine_speed());
                engine_limit *= 18204;
                player_state.speed_limit = engine_limit;
                player_state.base_speed = engine_limit;
            }
            player_credits += amount;
            break;
        case 13:
            level = object->pickup.level - 1;
            if ((sint16)equipped_tires() < level)
            {
                equip_tires(level);
            }
            player_credits += amount;
            break;
        default:
            player_credits += amount;
            break;
    }
    if (object->flags & 8)
        sound_play(40, 1024, 255, NULL);
    else
        sound_play(47, 2048, 255, NULL);
    clear_pickup_target(object);
    if (object->mission_role == 1 || object->mission_role == 2)
    {
        --mission_data.objects[0][0];
        check_mission_result(0);
    }
    object->prerequisite = -1;
    object->mission_pending = object->mission_active = 0;
    object->flags &= 0xFD;
    if (object->release_id != -1)
    {
        ACTOR *owner = mission_actor(object->release_id);
        if (!owner->mission_active)
            --owner->blockers;
    }
    object->release_id = -1;
    queue_message(object->events[1], object->mission_id, 1);
    object->events[1] = -1;
    object->mission_role = 0;
}

static void respawn_pickup(ACTOR *actor)
{
    FUNCTION_MARKER(0x80046DD4, "1.EXE");
    actor->pickup.phase -= frame_ticks;
    if ((sint16)actor->pickup.phase <= 0)
    {
        actor->update = update_pickup;
        actor->flags |= 2;
    }
}

static void respawn_cash(ACTOR *actor)
{
    FUNCTION_MARKER(0x80046E18, "1.EXE");
    if ((sint32)player_credits >= 500 || (sint32)pickups.prev_cash >= 500 || game_random() & 255)
        return;
    actor->flags |= 2;
    actor->update = update_pickup;
    pickups.prev_cash += actor->pickup.amount;
}

static int pickup_ready(ACTOR *actor)
{
    if (send_result_message(actor) || mission_actor_cancelled(actor))
    {
        clear_pickup_target(actor);
        actor->update = idle_actor;
        return 0;
    }
    if (actor->mission_role && !time_trial.active)
        track_primary_objective(actor);
    return actor->visibility >= 5;
}

static void update_pickup(ACTOR *actor)
{
    FUNCTION_MARKER(0x80046E9C, "1.EXE");
    if (actor->pickup.kind == 1)
        pickups.cash += actor->pickup.amount;
    if (!pickup_ready(actor))
        return;
    actor->pickup.phase += (5120 * (frame_ticks << 8)) >> 16;
    rotate_pickup(actor, actor->pickup.phase);
    if (!pickup_in_range(actor))
        return;
    collect_pickup(actor);
    if (actor->pickup.respawn)
    {
        actor->update = respawn_pickup;
        actor->pickup.phase = (uint16)(actor->pickup.respawn * mission_tick_rate);
    }
    else if (actor->pickup.kind == 1 && actor->pickup.amount < 1001)
        actor->update = respawn_cash;
    else
        actor->update = idle_actor;
}

static void wait_for_pickup(ACTOR *actor)
{
    FUNCTION_MARKER(0x80047124, "1.EXE");
    if (!send_result_message(actor))
        activate_mission_actor(actor, update_pickup, 1);
    else
        actor->flags |= 2;
}

static void update_rescue(ACTOR *actor)
{
    FUNCTION_MARKER(0x80047194, "1.EXE");
    if (!pickup_ready(actor))
        return;
    actor->anim.time += (frame_ticks << 8) << 7;
    uint32 limit = anim_duration(actor->anim.state) << 16;
    if ((sint32)actor->anim.time >= (sint32)limit)
        actor->anim.time -= limit;
    const WORLD_VECTOR *player = &mission_targets.player->draw.pos;
    WORLD_VECTOR *pos = &actor->draw.pos;
    anim_pose(actor, ((sint16)vector_bearing(player->ux - pos->ux, player->uz - pos->uz)));
    pos->uy = 0 - terrain_height(pos, NULL, NULL, NULL) - anim_height(actor->anim.state, actor->anim.time) + 40;
    if (pickup_distance(actor, 0) < 501 && pickup_distance(actor, 2) < 501 && pickup_distance(actor, 1) < 401)
    {
        collect_pickup(actor);
        actor->update = idle_actor;
    }
}

static void wait_for_rescue(ACTOR *actor)
{
    FUNCTION_MARKER(0x800473C8, "1.EXE");
    if (!send_result_message(actor))
        activate_mission_actor(actor, update_rescue, 1);
    else
        actor->flags |= 2;
}

static void init_pickup_model(ACTOR *actor)
{
    static const uint16 detail[] = {144, 143, 143, 145, 147, 143, 148, 146};
    static const uint16 engines[] = {0, 219, 219, 220};
    static const uint16 tires[] = {0, 221, 221, 222};
    uint16 model;
    sint16 kind = actor->pickup.kind;
    actor->kind = actor->mission_role ? 11 : 3;
    switch (kind)
    {
        case 0:
        case 1:
        case 5:
        case 6:
            model = detail[kind];
            break;
        case 3:
        case 4:
        case 7:
            actor->kind = actor->mission_role ? 14 : 6;
            model = detail[kind];
            break;
        case 12:
        case 13:
            if ((uint16)actor->pickup.level >= 4)
                abort();
            model = kind == 12 ? engines[actor->pickup.level] : tires[actor->pickup.level];
            break;
        default:
            return;
    }
    ACTOR_DRAW *part = &actor->parts[0];
    part->model = scene_model_id(model);
    part->depth_bias = 8;
    make_scene_rot(0, 0, 0, &part->rot);
    attach_actor_models(actor, 1);
    sint16 height = col_shape(col_shape_id(actor->draw.model))->height;
    actor->draw.pos.uy -= height >> 1;
    part->pos = actor->draw.pos;
    part->pos.uy -= 350;
}

uint32 load_mission_pickup(const void *rec, uint32 available)
{
    static const uint16 models[] = {142, 142, 0, 142, 142, 142, 142, 142, 192, 193, 190, 191, 142, 142, 0, 0};
    const PICKUP_RECORD *item = rec;
    if (available < sizeof(*item) || (uint16)item->kind >= 16)
        abort();
    int rescue = item->kind == 2;
    ACTOR *actor = create_model_actor(rescue ? 460 : 124);
    actor->draw.depth_bias = 8;
    if (rescue)
    {
        anim_set_parts(actor, (item->level == 2 ? 4 : item->level == 1 ? 3 : 1), 8);
        actor->anim.state = 2;
        attach_actor_models(actor, 10);
        actor->update = wait_for_rescue;
    }
    else
        actor->update = wait_for_pickup;
    make_scene_rot(0, 0, 0, &actor->draw.rot);
    memcpy(actor->events, item->events, sizeof actor->events);
    if (!rescue)
        actor->draw.model = scene_model_id(models[item->kind]);
    if (item->enabled)
        actor->flags |= 2;
    if (item->marked)
        actor->flags |= 8;
    place_mission_actor(actor, &item->pos);
    actor->pickup.kind = item->kind == 7 ? 4 : item->kind;
    actor->pickup.level = item->level;
    actor->pickup.amount = item->amount;
    actor->mission_id = item->id;
    actor->mission_role = item->role;
    actor->prerequisite = item->prerequisite;
    actor->release_id = item->release_id;
    actor->mission_pending = 1;
    actor->blockers = !item->enabled;
    if (rescue)
    {
        actor->kind = item->role ? 12 : 4;
        const WORLD_VECTOR *player = &mission_targets.player->draw.pos;
        WORLD_VECTOR *pos = &actor->draw.pos;
        anim_pose(actor, ((sint16)(0 - vector_bearing(player->ux - pos->ux, player->uz - pos->uz))));
        pos->uy -= anim_height(actor->anim.state, actor->anim.time);
    }
    else
    {
        actor->pickup.phase = (uint16)mission_tick_rate;
        init_pickup_model(actor);
        actor->pickup.respawn = item->respawn;
        if (item->level == 27 || item->level == 28)
        {
            actor->update = wait_for_bomb;
            actor->parts[0].model = scene_model_id(224);
        }
    }
    bind_mission_actor(item->id, actor);
    return sizeof(*item);
}
