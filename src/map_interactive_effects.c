#include <string.h>

#include "time_trial.h"
#include "mission.h"
#include "player_state.h"
#include "weapons.h"
#include "scene_models.h"
#include "sprite_effects.h"
#include "actor_contacts.h"
#include "sinking.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "map_objects.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static void prop_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80065220, "1.EXE");
    *angles = actor->prop.angles;
}

static void push_prop(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80065244, "1.EXE");
    actor->prop.vel.x = (sint16)(motion->ux >> 16);
    actor->prop.vel.y = 0;
    actor->prop.vel.z = (sint16)(motion->uz >> 16);
}

static void stationary_prop_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
}

const ACTOR_METHODS prop_methods = {.vel = stationary_prop_vel, .speed = actor_stationary, .heading = actor_stationary, .inclination = actor_stationary, .orientation = prop_orientation, .apply_vel = push_prop, .reverse = idle_actor};

ACTOR *create_map_prop(const MAP_EFFECT *rec, uint32 x, uint32 z, uint32 budget)
{
    ACTOR *actor = create_model_actor(budget);
    actor->draw.pos.ux = x + (rec->pos & 4095);
    actor->draw.pos.uy = -((uint16)rec->orientation);
    actor->draw.pos.uz = z + (rec->pos >> 12 & 4095);
    actor->draw.model = map_effect_model(rec->links >> 24);
    actor->flags |= 2;
    actor->prop.id = map_effect_id(rec);
    actor->prop.angles.y = rec->orientation >> 14 & 0xF80;
    actor->prop.tile = (uint16)((actor->draw.pos.x >> 12) + 80 * (actor->draw.pos.z >> 12));
    return actor;
}

static void swivel(ACTOR *actor)
{
    FUNCTION_MARKER(0x800661CC, "1.EXE");
    make_yaw_rot((uint32)(game_sine[actor->prop.phase & 4095] >> (actor->kind & 31)), &actor->draw.rot);
    actor->prop.phase += frame_ticks * 4;
}

static void create_swivel(const MAP_EFFECT *rec, uint32 x, uint32 z, uint8 shift)
{
    FUNCTION_MARKER(0x800660D0, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 56);
    actor->draw.depth_bias = 11;
    actor->update = swivel;
    actor->flags |= 32;
    actor->prop.phase = game_random();
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->kind = shift;
}

void spawn_swivel(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80066090, "1.EXE");
    create_swivel(rec, x, z, 0);
}

void spawn_narrow_swivel(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x800660B0, "1.EXE");
    create_swivel(rec, x, z, 4);
}

static void rotate_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067160, "1.EXE");
    if (map_objects.number != 4)
    {
        if (actor->flags & 1)
            sound_start_loop(actor, &actor->voice, 1024, 46);
        else
            sound_stop_loop(&actor->voice);
    }
    actor->prop.phase += ((sint8)actor->kind) * frame_ticks;
    make_yaw_rot(actor->prop.phase, &actor->draw.rot);
}

static void create_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z, uint8 speed)
{
    FUNCTION_MARKER(0x80067390, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 56);
    actor->draw.depth_bias = 17;
    actor->update = rotate_prop;
    actor->flags |= 32;
    actor->prop.phase = game_random();
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->kind = speed;
    actor->voice = -1;
}

void spawn_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067140, "1.EXE");
    create_rotor(rec, x, z, 20);
}

static void roll_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067220, "1.EXE");
    actor->prop.phase += ((sint8)actor->kind) * frame_ticks;
    make_scene_rot(0, ((sint16)actor->prop.angles.y), actor->prop.phase, &actor->draw.rot);
}

static void create_rolling_prop(const MAP_EFFECT *rec, uint32 x, uint32 z, sint8 speed)
{
    FUNCTION_MARKER(0x80067284, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 56);
    actor->draw.depth_bias = 14;
    actor->update = roll_prop;
    actor->flags |= 32;
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->kind = speed;
}

void spawn_rolling_model(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067200, "1.EXE");
    create_rolling_prop(rec, x, z, -16);
}

static void rock_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x80068AD0, "1.EXE");
    uint32 yaw = map_effect(actor->prop.id)->orientation >> 21 & 31;
    make_pitch_yaw_rot(game_cosine[actor->prop.phase & 4095] >> 4, yaw, &actor->draw.rot);
    actor->prop.phase += frame_ticks << 3 & 4095;
}

void spawn_rocking_model(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x800689DC, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 56);
    actor->draw.depth_bias = 17;
    actor->update = rock_prop;
    actor->flags |= 32;
    actor->prop.phase = game_random() & 2047;
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
}

static void move_barrier(ACTOR *actor);

static void hit_barrier(ACTOR *actor)
{
    actor->health = 1;
    actor->trigger = 0;
    sound_play(48, 2048, 128, &actor->draw.pos);
}

static void wait_for_barrier_hit(ACTOR *actor)
{
    FUNCTION_MARKER(0x8006922C, "1.EXE");
    if (actor->trigger)
    {
        actor->update = move_barrier;
        hit_barrier(actor);
    }
    queue_actor_contact(actor, 1, 7, 0, &actor->draw.pos);
}

static void move_barrier(ACTOR *actor)
{
    FUNCTION_MARKER(0x800692B0, "1.EXE");
    if (actor->trigger)
        hit_barrier(actor);
    sint32 height = col_shape(col_shape_id(actor->draw.model))->height >> 1;
    SHORT_POINT offset = {.z = (sint16)(30 - height)};
    MODEL_ANGLES *angles = &actor->prop.angles;
    make_pitch_yaw_rot(angles->x, angles->y, &actor->draw.rot);
    transform_short_point(&actor->draw.rot, &actor->prop.pivot, &offset, &actor->draw.pos);
    if (actor->health == 1)
    {
        angles->x -= 20 * frame_ticks;
        if ((sint16)angles->x < -1024)
        {
            angles->x = 0xFC00;
            const WORLD_VECTOR *player = &scene_actors.camera_target->draw.pos;
            if ((sint32)vector_len(actor->draw.pos.ux - player->ux, actor->draw.pos.uz - player->uz) >= 1001)
                actor->health = 2;
        }
    }
    else
    {
        angles->x += 20 * frame_ticks;
        if ((sint16)angles->x > 0)
        {
            angles->x = 0;
            actor->update = wait_for_barrier_hit;
            actor->health = 0;
        }
    }
    queue_actor_contact(actor, 1, 7, 0, &actor->draw.pos);
}

void spawn_barrier(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8006909C, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 88);
    actor->draw.depth_bias = 8;
    actor->update = wait_for_barrier_hit;
    actor->methods = &prop_methods;
    actor->flags |= 32;
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->prop.pivot = actor->draw.pos;
    uint32 height = col_shape(col_shape_id(actor->draw.model))->height >> 1;
    actor->prop.pivot.uz += height - 30;
}

static void float_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x800695C0, "1.EXE");
    if (map_objects.number != 3)
    {
        if (actor->flags & 1)
            sound_start_loop(actor, &actor->voice, 1024, 69);
        else
            sound_stop_loop(&actor->voice);
    }
    if (actor->visibility < 4)
        return;
    if (actor->trigger)
    {
        sint32 speed = vector_len(actor->prop.vel.x, actor->prop.vel.z);
        --actor->prop.remaining;
        if (speed > actor->prop.threshold && !actor->prop.remaining)
        {
            start_sinking(actor, 4);
            disable_map_effect(actor->prop.id);
            deactivate_actor(actor);
            return;
        }
        actor->trigger = 0;
    }
    else
        queue_actor_contact(actor, 1, 7, 0, &actor->draw.pos);
    actor->prop.phase = (uint16)(actor->prop.phase + (frame_ticks << 4));
    uint32 s = game_sine[actor->prop.phase & 4095] >> 6;
    uint32 c = game_cosine[actor->prop.phase & 4095] >> 7;
    uint32 x = map_objects.number == 1 ? c : s;
    make_scene_rot(x, ((sint16)actor->prop.angles.y), (map_objects.number == 1 ? s : c), &actor->draw.rot);
}

void spawn_floating_model(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8006946C, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 84);
    actor->draw.depth_bias = 17;
    actor->update = float_prop;
    actor->methods = &prop_methods;
    actor->flags |= 32;
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->prop.phase = (uint16)game_random();
    actor->voice = -1;
    actor->prop.remaining = 3;
    actor->prop.threshold = 40;
}

static void update_turret_debris(ACTOR *actor)
{
    FUNCTION_MARKER(0x800666E8, "1.EXE");
    MODEL_ANGLES *angles = &actor->prop.angles;
    SHORT_VECTOR *vel = &actor->prop.vel;
    sint16 *spin = actor->prop.spin;
    WORLD_VECTOR *pos = &actor->draw.pos;
    vel->y -= 3 * frame_ticks;
    angles->x += spin[0] * frame_ticks;
    angles->y -= spin[1] * frame_ticks;
    make_pitch_yaw_rot(angles->x, angles->y, &actor->draw.rot);
    pos->ux += vel->x;
    pos->uy -= vel->y;
    pos->uz += vel->z;
    uint16 material = 0;
    sint32 ground = (sint16)(0 - terrain_height(pos, NULL, &material, NULL));
    if (ground >= pos->y)
        return;
    if (material == 6)
    {
        start_sinking(actor, 3);
        deactivate_actor(actor);
        return;
    }
    pos->uy = ground;
    vel->x >>= 1;
    vel->z >>= 1;
    spin[0] >>= 1;
    spin[1] >>= 1;
    vel->y = (sint16)(-vel->y >> 1);
    sound_play(8, 2048, 0, pos);
    uint16 model = scene_model_id(38);
    if (vel->y < (sint32)(frame_ticks << 1))
    {
        emit_bouncing_debris(pos, NULL, 0, model, 128, 0x1C000, 15);
        emit_trailing_sparks(actor, NULL, 128, 0x18000, 9);
        sound_play(61, 2048, 255, pos);
        sound_play(13, 2048, 255, pos);
        start_repeated_explosions(actor);
        deactivate_actor(actor);
    }
    else
        emit_bouncing_debris(pos, NULL, 0, model, 96, 0x14CCC, 3);
}

static void launch_turret_debris(const ACTOR *src)
{
    FUNCTION_MARKER(0x800665E0, "1.EXE");
    ACTOR *actor = create_model_actor(76);
    actor->draw = src->draw;
    actor->update = update_turret_debris;
    actor->draw.depth_bias = 11;
    actor->flags = src->flags & 0xF7;
    actor->prop.angles = src->prop.angles;
    actor->prop.vel.x = (sint16)((game_random() & 63) - 31);
    actor->prop.vel.y = 128;
    actor->prop.spin[0] = 30;
    actor->prop.spin[1] = 20;
    actor->prop.vel.z = (sint16)((game_random() & 63) - 31);
}

static void update_map_turret(ACTOR *actor)
{
    FUNCTION_MARKER(0x80066380, "1.EXE");
    if (actor->visibility < 4)
        return;
    const WORLD_VECTOR *pos = &actor->draw.pos;
    if (actor->trigger)
    {
        emit_trailing_sparks(actor, NULL, 128, 98304, 9);
        emit_bouncing_debris(pos, NULL, 0, scene_model_id(38), 160, 114688, 15);
        launch_turret_debris(actor);
        disable_map_effect(actor->prop.id);
        actor->health = 0;
        sound_play(63, 1024, 255, pos);
        sound_play(61, 1536, 255, pos);
        sound_play(13, 2048, 255, pos);
        sound_play(14, 2048, 128, pos);
        start_spr_ring(actor);
        start_repeated_explosions(actor);
        deactivate_actor(actor);
        return;
    }
    uint32 dx = pos->ux - player_state.pos.ux;
    uint32 dz = pos->uz - player_state.pos.uz;
    uint32 dy = pos->uy - player_state.pos.uy;
    uint32 distance = vector_len(dx, dz);
    uint32 yaw = (uint16)vector_bearing(dx, dz);
    uint32 pitch = 0 - vector_bearing(dy, distance);
    actor->prop.angles = (MODEL_ANGLES){(uint16)pitch, (uint16)yaw, 0};
    make_pitch_yaw_rot(pitch, yaw, &actor->draw.rot);
    if ((sint32)distance < 6500)
    {
        actor->prop.countdown -= (sint16)frame_ticks;
        if (actor->prop.countdown < 0 && time_trial.active != 1)
        {
            if (!mission_result)
                fire_laser(actor, 22);
            actor->prop.countdown = 25;
        }
    }
    queue_actor_contact(actor, 0, 8, 0, pos);
}

void spawn_map_turret(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8006623C, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 72);
    actor->draw.depth_bias = 11;
    actor->update = update_map_turret;
    actor->flags |= 32;
    if (time_trial.active != 1)
    {
        actor->kind = 8;
        actor->flags |= 8;
    }
    actor->methods = &prop_methods;
    actor->health = 127;
    actor->team = 1;
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->prop.angles.y = 0;
    actor->prop.countdown = 25;
}
