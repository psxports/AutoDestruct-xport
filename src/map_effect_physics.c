#include <stdlib.h>
#include <string.h>

#include "actor_contacts.h"
#include "sinking.h"
#include "sprite_effects.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "scene_actors.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"

static uint32 map_effect_angle_mag(uint32 angle)
{
    sint32 signed_angle = angle >= 2049 ? (sint32)angle - 4096 : (sint32)angle;
    return (uint32)(signed_angle < 0 ? -signed_angle : signed_angle);
}

static void normalize_prop_motion(ACTOR *actor)
{
    FUNCTION_MARKER(0x80065588, "1.EXE");
    SHORT_VECTOR *motion = &actor->prop.vel;
    uint32 angle = vector_bearing(motion->x, motion->z) & 4095;
    motion->x = (sint16)((100 * game_sine[angle]) >> 12);
    motion->z = (sint16)((100 * game_cosine[angle]) >> 12);
}

static sint16 damp_prop_speed(sint16 val)
{
    FUNCTION_MARKER(0x800682B4, "1.EXE");
    return val == -1 ? 0 : (sint16)(val >> 1);
}

static void breakable_sound(ACTOR *actor)
{
    FUNCTION_MARKER(0x8006706C, "1.EXE");
    sound_play(actor->kind <= 3 ? 8 : 53, 2048, 0, &actor->draw.pos);
}

static void movable_sound(ACTOR *actor)
{
    FUNCTION_MARKER(0x80068988, "1.EXE");
    sound_play(actor->prop.category ? 53 : 8, 2048, 0, &actor->draw.pos);
}

static void adjust_prop_speed(sint16 *speed)
{
    sint32 amount = game_random() & 15;
    *speed += *speed > 0 ? amount : -amount;
}

static void spin_prop(ACTOR *actor)
{
    actor->prop.spin[0] = (sint16)((game_random() & 127) - 63);
    actor->prop.spin[1] = (sint16)((game_random() & 127) - 63);
}

static sint32 prop_speed(const ACTOR *actor)
{
    return vector_len(actor->prop.vel.x, actor->prop.vel.z);
}

static sint32 advance_prop(ACTOR *actor, int movable, uint16 *material)
{
    WORLD_VECTOR prev;
    WORLD_VECTOR *pos = &actor->draw.pos;
    prev = *pos;
    actor->prop.rot[0] += actor->prop.spin[0] * frame_ticks;
    actor->prop.rot[1] += actor->prop.spin[1] * frame_ticks;
    MODEL_ANGLES angles = actor->prop.angles;
    if (movable)
    {
        angles.x += actor->prop.rot[0];
        angles.z += actor->prop.rot[1];
        make_scene_rot(((sint16)angles.x), ((sint16)angles.y), ((sint16)angles.z), &actor->draw.rot);
    }
    else
    {
        angles.z = angles.x + actor->prop.rot[0];
        angles.y += actor->prop.rot[1];
        angles.x = 0;
        rotate_model(angles, &actor->draw.rot);
    }
    SHORT_VECTOR *vel = &actor->prop.vel;
    for (int i = 0; i < 3; ++i)
    {
        pos->axis[i] += vel->axis[i] * frame_ticks;
    }
    vel->y += frame_ticks;
    if ((uint16)clip_seg_to_map(&prev, pos))
    {
        uint32 dx = (uint32)vel->x << 16;
        uint32 dz = (uint32)vel->z << 16;
        reflect_motion(prev.ux, prev.uz, &dx, &dz);
        vel->x = (sint16)(dx >> 16);
        vel->z = (sint16)(dz >> 16);
    }
    if (vel->y < 0)
        return 0;
    SHORT_POINT outline[8] = {0};
    build_col_outline(actor, outline, col_shape_id(actor->draw.model));
    mirror_col_corners(outline);
    return ground_corner_contact(actor, outline, material);
}

static int bounce_prop(ACTOR *actor)
{
    SHORT_VECTOR *vel = &actor->prop.vel;
    actor->prop.spin[0] = damp_prop_speed(actor->prop.spin[0]);
    actor->prop.spin[1] = damp_prop_speed(actor->prop.spin[1]);
    vel->x = damp_prop_speed(vel->x);
    vel->z = damp_prop_speed(vel->z);
    vel->y = (sint16) - (vel->y >> 1);
    return -((5 * (sint32)frame_ticks) >> 1) < vel->y;
}

static void update_broken_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x80066D7C, "1.EXE");
    uint16 material = 0;
    if (!advance_prop(actor, 0, &material))
        return;
    if (material == 6)
        start_sinking(actor, 3);
    else
    {
        breakable_sound(actor);
        if (!bounce_prop(actor))
            return;
    }
    deactivate_actor(actor);
}

static void check_breakable(ACTOR *actor)
{
    FUNCTION_MARKER(0x80066AEC, "1.EXE");
    if (actor->visibility < 4)
        return;
    if (actor->trigger)
    {
        sint32 speed = prop_speed(actor);
        --actor->prop.remaining;
        if (actor->prop.threshold < speed || !actor->prop.remaining)
        {
            if (speed >= 101)
                normalize_prop_motion(actor);
            SHORT_VECTOR *vel = &actor->prop.vel;
            vel->x >>= 2;
            vel->z >>= 2;
            adjust_prop_speed(&vel->x);
            adjust_prop_speed(&vel->z);
            sint32 amount = speed >> 1;
            if (amount < 5)
                amount = 5;
            if (amount > 30)
                amount = 30;
            actor->update = update_broken_prop;
            actor->draw.depth_bias = 8;
            vel->y -= amount + (game_random() & 7);
            spin_prop(actor);
            breakable_sound(actor);
            disable_map_effect(actor->prop.id);
            if (actor->kind == 2)
                scatter_fragments(actor);
            else if (actor->kind == 3)
                drift_fragments(actor);
            else if (actor->kind == 1)
                spr_start_fountain(actor);
            return;
        }
        actor->trigger = 0;
    }
    queue_actor_contact(actor, 0, map_objects.number == 4 || actor->kind == 4 ? 10 : 7, 0, &actor->draw.pos);
}

static ACTOR *create_breakable(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80066984, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 84);
    actor->draw.depth_bias = 17;
    actor->update = check_breakable;
    actor->flags |= 32;
    make_yaw_rot(actor->prop.angles.y, &actor->draw.rot);
    actor->methods = &prop_methods;
    actor->prop.remaining = 3;
    return actor;
}

static void check_movable(ACTOR *actor);

static void enable_movable(ACTOR *actor)
{
    FUNCTION_MARKER(0x80067898, "1.EXE");
    actor->draw.depth_bias = 11;
    actor->update = check_movable;
    actor->methods = &prop_methods;
    actor->prop.rot[0] = actor->prop.rot[1] = 0;
    actor->prop.remaining = actor->trigger = 0;
    actor->flags |= 32;
}

static ACTOR *create_movable(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067D7C, "1.EXE");
    ACTOR *actor = create_map_prop(rec, x, z, 84);
    MODEL_ANGLES *angles = &actor->prop.angles;
    angles->x = rec->orientation >> 9 & 0xF80;
    angles->z = rec->orientation >> 19 & 0xF80;
    make_model_rot(angles->x, angles->y, angles->z, &actor->draw.rot);
    enable_movable(actor);
    return actor;
}

static void resume_prop(const ACTOR *owner)
{
    FUNCTION_MARKER(0x800688AC, "1.EXE");
    ACTOR *actor = create_model_actor(84);
    actor->draw.pos = owner->draw.pos;
    actor->draw.model = owner->draw.model;
    actor->flags |= 2;
    actor->draw.rot = owner->draw.rot;
    actor->prop.tile = owner->prop.tile;
    actor->prop.id = owner->prop.id;
    const WRECK_MOTION *motion = &owner->prop.settling;
    actor->prop.angles = (MODEL_ANGLES){motion->pitch, motion->yaw, motion->roll};
    actor->prop.vel.x = owner->prop.vel.x;
    actor->prop.vel.z = owner->prop.vel.z;
    enable_movable(actor);
}

static void update_settling_prop(ACTOR *actor)
{
    FUNCTION_MARKER(0x800687EC, "1.EXE");
    if (!actor->trigger)
    {
        WRECK_MOTION *motion = &actor->prop.settling;
        if ((sint16)motion->contact > 0)
        {
            settle_map_prop(actor);
            queue_actor_contact(actor, 0, 10, 0, &actor->draw.pos);
            return;
        }
        actor->prop.tile = move_map_effect(actor, (MODEL_ANGLES){motion->pitch, motion->yaw, motion->roll});
    }
    resume_prop(actor);
    deactivate_actor(actor);
}

static void start_settling_prop(const ACTOR *owner, uint16 contact)
{
    FUNCTION_MARKER(0x800686BC, "1.EXE");
    ACTOR *actor = create_model_actor(104);
    actor->draw.depth_bias = 11;
    actor->draw.pos = owner->draw.pos;
    actor->draw.model = owner->draw.model;
    actor->flags |= 34;
    actor->draw.rot = owner->draw.rot;
    actor->prop.tile = owner->prop.tile;
    actor->methods = &prop_methods;
    actor->update = update_settling_prop;
    actor->prop.id = owner->prop.id;
    WRECK_MOTION *motion = &actor->prop.settling;
    motion->pitch_rate = motion->roll_rate = 20;
    motion->contact = contact;
    motion->pitch = owner->prop.angles.x + owner->prop.rot[0];
    motion->yaw = owner->prop.angles.y;
    motion->roll = owner->prop.angles.z + owner->prop.rot[1];
}

static void launch_movable(ACTOR *actor, int repeated, sint32 len)
{
    spin_prop(actor);
    SHORT_VECTOR *vel = &actor->prop.vel;
    adjust_prop_speed(&vel->x);
    adjust_prop_speed(&vel->z);
    sint32 impulse = (repeated ? prop_speed(actor) : len) >> 1;
    if (impulse >= 31)
        impulse = 30;
    vel->y -= impulse + (game_random() & 7);
    if (!repeated)
        actor->trigger = 0;
    movable_sound(actor);
    actor->trigger = 0;
}

static void update_movable(ACTOR *actor)
{
    FUNCTION_MARKER(0x800682CC, "1.EXE");
    if (actor->trigger)
        launch_movable(actor, 1, 0);
    uint16 material = 0;
    sint32 contact = advance_prop(actor, 1, &material);
    if (!contact)
        return;
    if (material == 6)
    {
        start_sinking(actor, 3);
        disable_map_effect(actor->prop.id);
    }
    else
    {
        queue_actor_contact(actor, 0, 10, 0, &actor->draw.pos);
        movable_sound(actor);
        if (!bounce_prop(actor))
            return;
        actor->prop.remaining = (uint16)abs(contact);
        start_settling_prop(actor, actor->prop.remaining);
    }
    deactivate_actor(actor);
}

static void check_movable(ACTOR *actor)
{
    FUNCTION_MARKER(0x80068124, "1.EXE");
    if (actor->visibility < 4)
        return;
    if (!actor->trigger)
    {
        queue_actor_contact(actor, 0, 10, 0, &actor->draw.pos);
        return;
    }
    sint32 len = prop_speed(actor);
    if (len >= 101)
        normalize_prop_motion(actor);
    actor->update = update_movable;
    launch_movable(actor, 0, len);
}

void spawn_breakable_prop(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80066958, "1.EXE");
    ACTOR *actor = create_breakable(rec, x, z);
    actor->kind = 0;
    actor->prop.threshold = 40;
}

void spawn_breakable_fountain(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80068B64, "1.EXE");
    ACTOR *actor = create_breakable(rec, x, z);
    actor->kind = 1;
    actor->prop.threshold = 40;
}

void spawn_scattering_prop(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80068C44, "1.EXE");
    ACTOR *actor = create_breakable(rec, x, z);
    actor->kind = 2;
    actor->prop.threshold = 30;
}

void spawn_drifting_prop(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80068BC0, "1.EXE");
    ACTOR *actor = create_breakable(rec, x, z);
    actor->kind = 3;
    actor->prop.threshold = 30;
}

void spawn_light_prop(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80068B94, "1.EXE");
    ACTOR *actor = create_breakable(rec, x, z);
    actor->kind = 4;
    actor->prop.threshold = 0;
}

void spawn_movable_prop(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067F70, "1.EXE");
    ACTOR *actor = create_movable(rec, x, z);
    actor->prop.category = 0;
}

void spawn_movable_with_impact_sound(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067F94, "1.EXE");
    ACTOR *actor = create_movable(rec, x, z);
    actor->prop.category = 1;
}

void spawn_movable_without_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067FBC, "1.EXE");
    ACTOR *actor = create_movable(rec, x, z);
    actor->prop.category = 2;
}

void spawn_movable_flame(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067ED0, "1.EXE");
    ACTOR *actor = create_movable(rec, x, z);
    actor->prop.category = 1;
    if (map_effect_angle_mag(actor->prop.angles.x) >= 512 || map_effect_angle_mag(actor->prop.angles.z) >= 512)
        return;
    spr_attach_flame(actor);
}

void spawn_movable_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80068084, "1.EXE");
    ACTOR *actor = create_movable(rec, x, z);
    actor->prop.category = 2;
    if (map_effect_angle_mag(actor->prop.angles.x) >= 64 || map_effect_angle_mag(actor->prop.angles.z) >= 64)
        return;
    attach_prop_rotor(actor, actor->prop.angles.y);
}

void spawn_level_yaw_effect(const MAP_EFFECT *rec, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80067FE4, "1.EXE");
    ACTOR *actor = create_movable(rec, x, z);
    actor->prop.category = 2;
    if (map_effect_angle_mag(actor->prop.angles.x) >= 64 || map_effect_angle_mag(actor->prop.angles.z) >= 64)
        return;
    attach_level_rotor(actor, actor->prop.angles.y);
}
