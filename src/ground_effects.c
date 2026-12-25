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
#include "native_call_dispatch.h"

static void play_impact_sound(const uint32 *position, uint32 weapon, IMPACT_SOUND fallback)
{
    FUNCTION_MARKER(0x8003CCE0u, "1.EXE");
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
            uint32 first = (game_random() & 65535u) % 255u;
            uint32 second = (game_random() & 65535u) % 255u;
            if (second >= 201)
                sample = 33;
            else if (first - 101u < 49u)
                sample = 4;
            else if (first - 1u < 49u)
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
    sound_play((sint16)sample, (uint16)pitch, 0, position);
}

uint32 detonate_projectile(ACTOR *object, uint32 type)
{
    FUNCTION_MARKER(0x8002A5DCu, "1.EXE");

    uint32 sound = 0, volume = 0, size = 0, voice;
    IMPACT_SOUND fallback;
    type &= 255u;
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
        start_sprite_burst(object, scene_model_id(30));
        deactivate_actor(object);
    }
    else if (type == 3)
    {
        size = 2048;
        start_repeated_explosions(object);
        deactivate_actor(object);
        sound_play(61, 2048, 255, object->draw.position);
        sound = 13;
        volume = 2048;
    }
    else if (type == 4)
    {
        size = 3072;
        start_blast_wave(object);
        deactivate_actor(object);
        sound_play(63, 1024, 255, object->draw.position);
        sound_play(61, 2048, 255, object->draw.position);
        sound = 13;
        volume = 1536;
    }
    else if (type == 6)
    {
        size = 3072;
        start_sprite_ring(object);
        start_repeated_explosions(object);
        deactivate_actor(object);
        sound_play(63, 1024, 255, object->draw.position);
        sound_play(61, 1536, 255, object->draw.position);
        sound_play(13, 2048, 255, object->draw.position);
        sound = 14;
        volume = 2048;
    }
    if (type != 10)
        queue_placement_hit(object->draw.position[0], object->draw.position[1], object->draw.position[2]);
    voice = (uint32)sound_play(sound, volume, 128u, object->draw.position);
    if (sound == 0)
    {
        fallback.sample = sound_reverb_enabled(voice) != 0;
        fallback.pitch = ((1u << (voice & 31)) & 0xFFFFFF) >> 16;
        if (type == 8)
            emit_ground_debris(object->draw.position, (uint32)scene_model_id(38), 32768, 10, &fallback);
        else if (type == 9)
        {
            size = 512;
            start_small_fireball(object);
            native_impact_allocated_sound(&fallback);
        }
        else if (type == 10)
        {
            emit_shrinking_sparks(object);
            native_impact_allocated_sound(&fallback);
        }
        else if (type == 7)
            sprite_start_ground_fire(object, &fallback);
        if (type >= 7 && type <= 10)
            deactivate_actor(object);
        play_impact_sound(object->draw.position, object->weapon_type, fallback);
    }
    return queue_blast(size, object->draw.position);
}

static uint32 refund_weapon(ACTOR *owner, uint32 weapon, uint32 amount)
{
    FUNCTION_MARKER(0x8003F79Cu, "1.EXE");
    uint32 kind = owner->kind & 127u;
    if (kind == 1)
        return add_ammo((uint32)(sint32)(sint16)weapon, (uint32)(sint32)(sint16)amount);
    return kind;
}

static void ground_offset(const ACTOR *owner, uint32 *position, uint32 distance)
{
    FUNCTION_MARKER(0x8003F7D8u, "1.EXE");
    uint32 vector[3] = {0, 0, distance};
    transform_world_point(&owner->draw.rotation, owner->draw.position, vector, position);
}

static void update_slip_contact(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FE30u, "1.EXE");
    actor->effect.lifetime = (sint16)(actor->effect.lifetime - frame_ticks);
    if (actor->effect.lifetime < 0)
        deactivate_actor(actor);
    else
        queue_actor_contact(actor, actor->kind ? 51 : 50, 5, 1, actor->draw.position);
}

static uint32 clear_of_owner(ACTOR *actor)
{
    ACTOR *owner = actor->shooter;
    const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(owner->draw.model));
    uint32 limit = (uint32)(shape->length >> 1) + 100u;
    return limit < vector_length(actor->draw.position[0] - owner->draw.position[0], actor->draw.position[2] - owner->draw.position[2]);
}

static void wait_for_slick_clearance(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FD78u, "1.EXE");
    if (clear_of_owner(actor))
    {
        actor->update = update_slip_contact;
        --actor->shooter->links;
        actor->shooter = NULL;
    }
}

static void scale_ground_mark(GAME_ROTATION *matrix, uint32 scale)
{
    FUNCTION_MARKER(0x8003FEB4u, "1.EXE");
    for (sint32 i = 6; i >= 0; i -= 3)
    {
        matrix->coefficient[i] = (sint16)((sint32)((uint32)(sint32)matrix->coefficient[i] * scale) >> 12);
        matrix->coefficient[i + 2] = (sint16)((sint32)((uint32)(sint32)matrix->coefficient[i + 2] * scale) >> 12);
    }
}

static void resize_ground_mark(ACTOR *actor)
{
    make_scene_rotation((uint32)(sint32)actor->effect.mark.pitch, 0, (uint32)(sint32)actor->effect.mark.roll, &actor->draw.rotation);
    scale_ground_mark(&actor->draw.rotation, (uint32)(sint32)actor->effect.mark.size);
}

static void shrink_ground_mark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FFECu, "1.EXE");
    actor->effect.mark.size = (sint16)(actor->effect.mark.size - 50u * frame_ticks);
    if (actor->effect.mark.size < 0)
        deactivate_actor(actor);
    else
        resize_ground_mark(actor);
}

static void hold_ground_mark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FFB4u, "1.EXE");
    actor->effect.mark.lifetime = (sint16)(actor->effect.mark.lifetime - frame_ticks);
    if (actor->effect.mark.lifetime < 0)
        actor->update = shrink_ground_mark;
}

static void grow_ground_mark(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003FF08u, "1.EXE");
    actor->effect.mark.size = (sint16)(actor->effect.mark.size + 100u * frame_ticks);
    if (actor->effect.mark.size >= 6000)
    {
        actor->effect.mark.size = 6000;
        actor->update = hold_ground_mark;
    }
    else
        resize_ground_mark(actor);
}

static uint32 ground_too_far(const ACTOR *actor, const uint32 *position)
{
    uint32 first = terrain_height(position, NULL, NULL, NULL) + actor->draw.position[1];
    uint32 second = terrain_height(position, NULL, NULL, NULL) + actor->draw.position[1];
    return (sint32)((sint32)first < 0 ? 0u - second : second) >= 300;
}

static uint32 place_ground_marks(ACTOR *owner, uint32 pedestrian, uint16 model, uint32 duration)
{
    FUNCTION_MARKER(0x8003FAD0u, "1.EXE");
    uint32 position[3];
    if (pedestrian)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            position[i] = owner->draw.position[i];
        }
    }
    else
    {
        const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(owner->draw.model));
        ground_offset(owner, position, (uint32)((shape->length >> 1) - 50));
    }
    if (ground_too_far(owner, position))
        return 1;
    ACTOR *area = create_model_actor(60);
    area->update = pedestrian ? update_slip_contact : wait_for_slick_clearance;
    position[1] -= 100u;
    area->draw.position[0] = position[0];
    area->draw.position[2] = position[2];
    area->draw.position[1] = 0u - terrain_height(position, NULL, NULL, NULL);
    area->effect.lifetime = (sint16)(duration + 160);
    area->kind = (uint8)pedestrian;
    if (!pedestrian)
    {
        area->shooter = owner;
        ++owner->links;
    }
    sint16 normal[3] = {0};
    for (uint32 i = 0; i < 5; ++i)
    {
        ACTOR *mark = create_model_actor(56);
        mark->draw.depth_bias = 10;
        mark->update = grow_ground_mark;
        mark->draw.position[0] = (game_random() & 255u) + position[0] - 127u;
        mark->draw.position[1] = position[1];
        mark->draw.position[2] = (game_random() & 255u) + position[2] - 127u;
        mark->draw.position[1] = 0u - terrain_height(mark->draw.position, normal, NULL, NULL);
        mark->effect.mark.lifetime = (sint16)(duration + (game_random() & 127u));
        mark->effect.mark.size = 1024;
        mark->effect.mark.pitch = (sint16)(0u - (vector_bearing(normal[2], normal[1]) + 2048u));
        mark->effect.mark.roll = (sint16)(vector_bearing(normal[0], normal[1]) + 2048u);
        make_scene_rotation((uint32)(sint32)mark->effect.mark.pitch, 0, (uint32)(sint32)mark->effect.mark.roll, &mark->draw.rotation);
        mark->draw.model = model;
        mark->flags |= 2;
    }
    return 0;
}

void place_pedestrian_mark(ACTOR *owner)
{
    FUNCTION_MARKER(0x80063418u, "1.EXE");
    if (pedestrian_effects)
        place_ground_marks(owner, 1, scene_model_id(59), 1024);
}

void deploy_slick(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003FA50u, "1.EXE");
    if (place_ground_marks(owner, 0, scene_model_id(102), 512))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    sound_play(37, 2048, 255, NULL);
}

static void update_slick_trail(ACTOR *actor)
{
    FUNCTION_MARKER(0x8003F974u, "1.EXE");
    uint32 *position = actor->draw.position;
    ACTOR *owner = actor->owner;
    uint32 dx = position[0] - owner->draw.position[0];
    uint32 dz = position[2] - owner->draw.position[2];
    for (uint32 i = 0; i < 3; ++i)
    {
        position[i] = owner->draw.position[i];
    }
    actor->effect.dispenser.remaining = (sint16)(actor->effect.dispenser.remaining - vector_length(dx, dz));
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
    FUNCTION_MARKER(0x8003F814u, "1.EXE");
    const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(owner->draw.model));
    uint32 position[3];
    ground_offset(owner, position, (uint32)((shape->length >> 1) - 50));
    if (ground_too_far(owner, position))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    ACTOR *actor = create_child_model(56, owner);
    actor->update = update_slick_trail;
    actor->kind = 48;
    actor->effect.dispenser.remaining = actor->effect.dispenser.interval = 300;
    for (uint32 i = 0; i < 3; ++i)
    {
        actor->draw.position[i] = owner->draw.position[i];
    }
    sound_play(38, 2048, 255, NULL);
}

static void update_armed_mine(ACTOR *actor)
{
    FUNCTION_MARKER(0x800403ECu, "1.EXE");
    if (actor->trigger)
    {
        detonate_projectile(actor, (uint32)(sint32)(sint16)actor->trigger);
        return;
    }
    sint32 remaining = actor->effect.lifetime - (sint32)frame_ticks;
    if (remaining < 0)
        deactivate_actor(actor);
    else
    {
        queue_actor_contact(actor, 30, 4, 1, actor->draw.position);
        actor->effect.lifetime = (sint16)remaining;
    }
}

static void wait_for_mine_clearance(ACTOR *actor)
{
    FUNCTION_MARKER(0x80040304u, "1.EXE");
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
    FUNCTION_MARKER(0x80040088u, "1.EXE");
    const COLLISION_SHAPE *shape = collision_shape(collision_shape_id(owner->draw.model));
    sint32 reach = shape->length >> 1;
    if (reach >= 151)
        reach -= 150;
    uint32 position[3];
    ground_offset(owner, position, (uint32)reach);
    uint32 surface = terrain_band_contact(position, NULL, 0, NULL) + 30;
    uint32 difference = surface + position[1];
    if ((sint32)difference < 0)
        difference = 0u - difference;
    sint32 speed = (sint32)owner->methods->speed(owner) >> 16;
    if ((sint32)difference >= 300 || speed < 5)
        return 1;
    ACTOR *mine = create_model_actor(60);
    mine->draw.depth_bias = 8;
    mine->draw.rotation = owner->draw.rotation;
    mine->draw.rotation.coefficient[9] = 0;
    mine->weapon_type = (uint16)weapon;
    mine->update = wait_for_mine_clearance;
    mine->shooter = owner;
    mine->block.retained = &owner->block;
    retain_object_block(&owner->block);
    mine->draw.position[0] = position[0];
    mine->draw.position[1] = 0u - surface;
    mine->draw.position[2] = position[2];
    mine->effect.lifetime = 1024;
    mine->flags |= 2;
    mine->draw.model = scene_model_id(120);
    ++owner->links;
    return 0;
}

void deploy_mine(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x80040224u, "1.EXE");
    if (place_mine(owner, weapon))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    sound_play(34, 2048, 128, NULL);
}

void deploy_quiet_mine(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x80040294u, "1.EXE");
    if (place_mine(owner, weapon))
    {
        refund_weapon(owner, weapon, 1);
        return;
    }
    sound_play(34, 1024, 128, NULL);
}
