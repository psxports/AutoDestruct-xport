#include "impact_sound.h"
#include "psx.h"
#include "weapons.h"
#include "ground_effects.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "map_window.h"
#include "placement_effect.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "sprite_effects.h"

static void play_impact_sound(const WORLD_VECTOR *pos, uint32 weapon, IMPACT_SOUND fallback)
{
    FUNCTION_MARKER(0x8003CCE0, "1.EXE");
    uint32 sample = 13, pitch = 2048;
    if (weapon >= 32)
        return;
    switch (weapon)
    {
        case 2:
        case 3:
        case 4:
        case 12:
        case 13:
        case 24:
        case 25:
            return;
        case 7:
        case 8:
        case 11:
            pitch = 1800;
            break;
        case 14:
        case 15:
        {
            uint32 variant_roll = (game_random() & 65535) % 255;
            uint32 override_roll = (game_random() & 65535) % 255;
            if (override_roll >= 201)
                sample = 33;
            else if (variant_roll - 101 < 49)
                sample = 4;
            else if (variant_roll - 1 < 49)
                sample = 5;
            else
            {
                sample = fallback.sample;
                pitch = fallback.pitch;
            }
            break;
        }
        case 17:
        case 21:
            sample = 15;
            break;
        case 22:
        case 23:
            sample = 22;
            break;
        default:
            break;
    }
    sound_play((sint16)sample, (uint16)pitch, 0, pos);
}

uint32 detonate_projectile(ACTOR *object, uint32 type)
{
    FUNCTION_MARKER(0x8002A5DC, "1.EXE");

    uint32 sound = 0, volume = 0, size = 0, voice;
    IMPACT_SOUND fallback;
    type &= 255;
    if (type == 1)
    {
        size = 512;
        start_fireball(object);
        deactivate_actor(object);
        sound = 15;
        volume = 2048;
    }
    else if (type == 2)
    {
        size = 1024;
        sound = 15;
        volume = 1536;
        start_spr_burst(object, scene_model_id(30));
        deactivate_actor(object);
    }
    else if (type == 3)
    {
        size = 2048;
        start_repeated_explosions(object);
        deactivate_actor(object);
        sound_play(61, 2048, 255, &object->draw.pos);
        sound = 13;
        volume = 2048;
    }
    else if (type == 4)
    {
        size = 3072;
        start_blast_wave(object);
        deactivate_actor(object);
        sound_play(63, 1024, 255, &object->draw.pos);
        sound_play(61, 2048, 255, &object->draw.pos);
        sound = 13;
        volume = 1536;
    }
    else if (type == 6)
    {
        size = 3072;
        start_spr_ring(object);
        start_repeated_explosions(object);
        deactivate_actor(object);
        sound_play(63, 1024, 255, &object->draw.pos);
        sound_play(61, 1536, 255, &object->draw.pos);
        sound_play(13, 2048, 255, &object->draw.pos);
        sound = 14;
        volume = 2048;
    }
    if (type != 10)
        queue_placement_hit(object->draw.pos.ux, object->draw.pos.uy, object->draw.pos.uz);
    voice = sound_play(sound, volume, 128, &object->draw.pos);
    if (sound == 0)
    {
        fallback.sample = sound_reverb_enabled(voice) != 0;
        fallback.pitch = (1u << (voice & 31) & 0xFFFFFF) >> 16;
        if (type == 8)
            emit_ground_debris(&object->draw.pos, scene_model_id(38), 32768, 10, &fallback);
        else if (type == 9)
        {
            size = 512;
            start_small_fireball(object);
            impact_sound_from_allocation(&fallback);
        }
        else if (type == 10)
        {
            emit_shrinking_sparks(object);
            impact_sound_from_allocation(&fallback);
        }
        else if (type == 7)
            spr_start_ground_fire(object, &fallback);
        if (type >= 7 && type <= 10)
            deactivate_actor(object);
        play_impact_sound(&object->draw.pos, object->weapon_type, fallback);
    }
    return queue_blast(size, &object->draw.pos);
}

static uint32 refund_weapon(ACTOR *owner, uint32 weapon, uint32 amount)
{
    FUNCTION_MARKER(0x8003F79C, "1.EXE");
    uint32 kind = owner->kind & 127;
    if (kind == 1)
        return add_ammo(((sint16)weapon), ((sint16)amount));
    return kind;
}

static void ground_offset(const ACTOR *owner, WORLD_VECTOR *pos, uint32 distance)
{
    FUNCTION_MARKER(0x8003F7D8, "1.EXE");
    WORLD_VECTOR vector = {0, 0, distance};
    transform_world_point(&owner->draw.rot, &owner->draw.pos, &vector, pos);
}

static void update_slip_contact(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FE30, "1.EXE");
    actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
    if (actor->effect.lifetime < 0)
        deactivate_actor(actor);
    else
        queue_actor_contact(actor, actor->kind ? 51 : 50, 5, 1, &actor->draw.pos);
}

static uint32 clear_of_owner(ACTOR *actor)
{
    ACTOR *owner = actor->shooter;
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(owner->draw.model));
    uint32 limit = (shape->len >> 1) + 100;
    return limit < vector_len(actor->draw.pos.ux - owner->draw.pos.ux, actor->draw.pos.uz - owner->draw.pos.uz);
}

static void wait_for_slick_clearance(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FD78, "1.EXE");
    if (clear_of_owner(actor))
    {
        actor->update = update_slip_contact;
        --actor->shooter->links;
        actor->shooter = NULL;
    }
}

static void scale_ground_mark(GAME_ROTATION *matrix, uint32 scale)
{
    FUNCTION_MARKER(0x8003FEB4, "1.EXE");
    for (sint32 i = 6; i >= 0; i -= 3)
    {
        matrix->coefficient[i] = (sint16)((sint32)(matrix->coefficient[i] * scale) >> 12);
        matrix->coefficient[i + 2] = (sint16)((sint32)(matrix->coefficient[i + 2] * scale) >> 12);
    }
}

static void resize_ground_mark(ACTOR *actor)
{
    make_scene_rot(actor->effect.mark.pitch, 0, actor->effect.mark.roll, &actor->draw.rot);
    scale_ground_mark(&actor->draw.rot, actor->effect.mark.size);
}

static void shrink_ground_mark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FFEC, "1.EXE");
    actor->effect.mark.size = (sint16)(actor->effect.mark.size - 50 * frame_ticks);
    if (actor->effect.mark.size < 0)
        deactivate_actor(actor);
    else
        resize_ground_mark(actor);
}

static void hold_ground_mark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FFB4, "1.EXE");
    actor->effect.mark.lifetime = (sint16)(actor->effect.mark.lifetime - frame_ticks);
    if (actor->effect.mark.lifetime < 0)
        actor->update = shrink_ground_mark;
}

static void grow_ground_mark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FF08, "1.EXE");
    actor->effect.mark.size = (sint16)(actor->effect.mark.size + 100 * frame_ticks);
    if (actor->effect.mark.size >= 6000)
    {
        actor->effect.mark.size = 6000;
        actor->update = hold_ground_mark;
    }
    else
        resize_ground_mark(actor);
}

static uint32 ground_too_far(const ACTOR *actor, const WORLD_VECTOR *pos)
{
    sint32 sign_sample = terrain_height(pos, NULL, NULL, NULL) + actor->draw.pos.uy;
    uint32 height_delta = terrain_height(pos, NULL, NULL, NULL) + actor->draw.pos.uy;
    return (sint32)(sign_sample < 0 ? 0 - height_delta : height_delta) >= 300;
}

static uint32 place_ground_marks(ACTOR *owner, uint32 pedestrian, uint16 model, uint32 duration)
{
    FUNCTION_MARKER(0x8003FAD0, "1.EXE");
    WORLD_VECTOR pos;
    if (pedestrian)
    {
        pos = owner->draw.pos;
    }
    else
    {
        const COLLISION_SHAPE *shape = col_shape(col_shape_id(owner->draw.model));
        ground_offset(owner, &pos, (shape->len >> 1) - 50);
    }
    if (ground_too_far(owner, &pos))
        return 1;
    ACTOR *area = create_model_actor(60);
    area->update = pedestrian ? update_slip_contact : wait_for_slick_clearance;
    pos.uy -= 100;
    area->draw.pos.ux = pos.ux;
    area->draw.pos.uz = pos.uz;
    area->draw.pos.uy = 0 - terrain_height(&pos, NULL, NULL, NULL);
    area->effect.lifetime = (sint16)(duration + 160);
    area->kind = (uint8)pedestrian;
    if (!pedestrian)
    {
        area->shooter = owner;
        ++owner->links;
    }
    SHORT_VECTOR n = {0};
    for (uint32 i = 0; i < 5; ++i)
    {
        ACTOR *mark = create_model_actor(56);
        mark->draw.depth_bias = 10;
        mark->update = grow_ground_mark;
        mark->draw.pos.ux = (game_random() & 255) + pos.ux - 127;
        mark->draw.pos.uy = pos.uy;
        mark->draw.pos.uz = (game_random() & 255) + pos.uz - 127;
        mark->draw.pos.uy = 0 - terrain_height(&mark->draw.pos, &n, NULL, NULL);
        mark->effect.mark.lifetime = (sint16)(duration + (game_random() & 127));
        mark->effect.mark.size = 1024;
        mark->effect.mark.pitch = (sint16)(0 - (vector_bearing(n.z, n.y) + 2048));
        mark->effect.mark.roll = (sint16)(vector_bearing(n.x, n.y) + 2048);
        make_scene_rot(mark->effect.mark.pitch, 0, mark->effect.mark.roll, &mark->draw.rot);
        mark->draw.model = model;
        mark->flags |= 2;
    }
    return 0;
}

void place_pedestrian_mark(ACTOR *owner)
{
    FUNCTION_MARKER(0x80063418, "1.EXE");
    if (pedestrian_effects)
        place_ground_marks(owner, 1, scene_model_id(59), 1024);
}

void deploy_slick(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003FA50, "1.EXE");
    if (place_ground_marks(owner, 0, scene_model_id(102), 512))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    sound_play(37, 2048, 255, NULL);
}

static void update_slick_trail(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003F974, "1.EXE");
    WORLD_VECTOR *pos = &actor->draw.pos;
    ACTOR *owner = actor->owner;
    uint32 dx = pos->ux - owner->draw.pos.ux;
    uint32 dz = pos->uz - owner->draw.pos.uz;
    *pos = owner->draw.pos;
    actor->effect.dispenser.remaining = (sint16)(actor->effect.dispenser.remaining - vector_len(dx, dz));
    actor->kind = (uint8)(actor->kind - frame_ticks);
    if (actor->effect.dispenser.remaining < 0)
    {
        actor->effect.dispenser.remaining = actor->effect.dispenser.interval;
        deploy_slick(owner, 0);
    }
    if ((sint8)actor->kind < 0)
        deactivate_actor(actor);
}

void start_slick_trail(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003F814, "1.EXE");
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(owner->draw.model));
    WORLD_VECTOR pos;
    ground_offset(owner, &pos, (shape->len >> 1) - 50);
    if (ground_too_far(owner, &pos))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    ACTOR *actor = create_child_model(56, owner);
    actor->update = update_slick_trail;
    actor->kind = 48;
    actor->effect.dispenser.remaining = actor->effect.dispenser.interval = 300;
    actor->draw.pos = owner->draw.pos;
    sound_play(38, 2048, 255, NULL);
}

static void update_armed_mine(ACTOR *actor)
{
    FUNCTION_MARKER(0x800403EC, "1.EXE");
    if (actor->trigger)
    {
        detonate_projectile(actor, ((sint16)actor->trigger));
        return;
    }
    sint32 remaining = actor->effect.lifetime - (sint32)frame_ticks;
    if (remaining < 0)
        deactivate_actor(actor);
    else
    {
        queue_actor_contact(actor, 30, 4, 1, &actor->draw.pos);
        actor->effect.lifetime = (sint16)remaining;
    }
}

static void wait_for_mine_clearance(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040304, "1.EXE");
    actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
    if (actor->effect.lifetime < 0)
    {
        --actor->shooter->links;
        deactivate_actor(actor);
    }
    else if (clear_of_owner(actor))
    {
        actor->update = update_armed_mine;
        --actor->shooter->links;
    }
}

static uint32 place_mine(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x80040088, "1.EXE");
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(owner->draw.model));
    sint32 reach = shape->len >> 1;
    if (reach >= 151)
        reach -= 150;
    WORLD_VECTOR pos;
    ground_offset(owner, &pos, reach);
    uint32 surface = terrain_band_contact(&pos, NULL, 0, NULL) + 30;
    uint32 difference = surface + pos.uy;
    if ((sint32)difference < 0)
        difference = 0 - difference;
    sint32 speed = (sint32)owner->methods->speed(owner) >> 16;
    if ((sint32)difference >= 300 || speed < 5)
        return 1;
    ACTOR *mine = create_model_actor(60);
    mine->draw.depth_bias = 8;
    mine->draw.rot = owner->draw.rot;
    mine->draw.rot.coefficient[9] = 0;
    mine->weapon_type = (uint16)weapon;
    mine->update = wait_for_mine_clearance;
    mine->shooter = owner;
    mine->block.retained = &owner->block;
    retain_object_block(&owner->block);
    mine->draw.pos.ux = pos.ux;
    mine->draw.pos.uy = 0 - surface;
    mine->draw.pos.uz = pos.uz;
    mine->effect.lifetime = 1024;
    mine->flags |= 2;
    mine->draw.model = scene_model_id(120);
    ++owner->links;
    return 0;
}

void deploy_mine(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x80040224, "1.EXE");
    if (place_mine(owner, weapon))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    sound_play(34, 2048, 128, NULL);
}

void deploy_quiet_mine(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x80040294, "1.EXE");
    if (place_mine(owner, weapon))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    sound_play(34, 1024, 128, NULL);
}
