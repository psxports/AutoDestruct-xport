#ifndef AD_SCENE_ACTORS_H
#define AD_SCENE_ACTORS_H

#include "camera_view.h"
#include "object_heap.h"

typedef struct ACTOR ACTOR;
typedef void (*ACTOR_UPDATE)(ACTOR *actor);

typedef struct
{
    uint32 position[3];
    uint16 model;
    uint8 depth_bias;
    union { uint8 camera_aligned; sint8 bubble_z_radius; };
    union
    {
        GAME_ROTATION rotation;
        struct
        {
            sint16 radius;
            uint16 angle;
        } sprite;
    };
} ACTOR_DRAW;

typedef struct
{
    uint32 (*speed)(ACTOR *actor);
    void (*velocity)(ACTOR *actor, uint32 *motion);
    void (*apply_velocity)(ACTOR *actor, const uint32 *motion);
    void (*impact)(ACTOR *actor, uint32 event, const uint32 *position);
    void (*launch_impulse)(ACTOR *actor, uint32 amount, uint32 duration);
    void (*launch_torque)(ACTOR *actor, uint32 amount, uint32 duration);
    uint32 (*heading)(ACTOR *actor);
    void (*orientation)(ACTOR *actor, MODEL_ANGLES *angles);
} ACTOR_METHODS;

typedef struct
{
    sint16 height[3], travel;
    uint32 surface, impulse;
} WHEEL_CONTACT;

typedef struct
{
    uint32 height, rate, remaining, goal;
    sint16 direction;
    uint16 lookahead;
} HEIGHT_CURVE;

struct ACTOR
{
    OBJECT_BLOCK block;
    HEIGHT_CURVE altitude;
    uint32 speed_x, speed_z;
    struct
    {
        uint32 heading, flags;
    } vehicle;
    struct
    {
        ACTOR *target;
        uint32 velocity[3], heading, pitch;
        sint16 clearance, age;
        uint16 roll;
        sint8 search_delay;
    } missile;
    WHEEL_CONTACT wheels[4];
    const ACTOR_METHODS *methods;
    ACTOR_UPDATE update;
    ACTOR *next, *owner, *shooter, *trail_emitter;
    sint8 voice, skid_voice;
    uint8 visibility;
    union { uint8 kind, spark_ticks; sint8 bubble_x_radius; };
    uint8 flags, links;
    ACTOR_DRAW draw;
    union { uint16 health, weapon_type, attachment_id; };
    uint16 trigger, armor;
    struct
    {
        sint16 speed, distance, acceleration, vertical_speed, trail_limit;
        uint16 pitch, yaw;
    } projectile;
    sint16 team;
    uint8 vehicle_type, mission_role;
    uint8 mission_active, mission_pending, blockers;
    sint16 mission_id, next_id, previous_id;
    sint16 events[4], prerequisite, release_id;
    struct
    {
        sint16 target, cancel;
        sint32 half_x, half_z, bottom, top;
        uint8 require_slow;
    } volume;
    struct
    {
        uint32 seconds;
        sint16 ticks;
        uint8 global, side;
    } timer;
    struct
    {
        sint16 kind, amount, level, respawn;
        uint16 phase;
        uint8 collected;
    } pickup;
    ACTOR *reticle, *lock_target;
    struct
    {
        uint32 velocity[3];
        sint16 distance;
        uint16 next_heading, heading;
    } pedestrian;
    struct
    {
        sint16 state, reaction;
        uint32 time;
    } animation;
    uint32 tracks[4][3];
    uint8 track_tags[4];
    struct
    {
        uint32 position[3];
        uint8 initialized;
    } trail;
    union
    {
        struct
        {
            SHORT_POINT velocity;
            uint16 pitch, yaw;
            sint16 yaw_speed;
            sint8 pitch_speed;
            union { sint16 floor, lifetime; };
        } debris;
        struct { SHORT_POINT velocity; sint16 lifetime; sint8 spin, delay; } tracer;
        struct { sint16 speed, threshold, spin; } smoke;
        struct { uint16 heading; sint16 speed, floor; } drop;
        struct
        {
            GAME_ROTATION initial;
            uint32 surface;
            sint16 depth;
            uint16 phase;
            uint8 persistent;
        } sinking;
        struct
        {
            sint16 x, z;
            uint16 x_phase, z_phase;
            uint8 speed;
        } bubble;
        struct { sint16 lifetime, size, pitch, roll; } mark;
        struct { sint16 remaining, interval; } dispenser;
        struct { sint16 remaining, distance, voice; SHORT_POINT offset; } beam;
        struct { sint16 dx, dy, dz, remaining; sint8 spin; } cloud;
        uint32 marker_distance;
        struct { sint16 speed, acceleration, distance, radius; uint16 pitch, yaw; } firework;
        struct { uint32 delay, effect_id; } plume;
        struct { sint16 velocity[3]; uint32 spin; } vapor;
        struct { sint16 sample; uint8 started; } ambient_sound;
        struct { sint16 remaining, elapsed, speed, interval; uint32 placement; } fire;
        struct { sint16 remaining, delay; } explosions;
        struct { sint16 radius, count; uint8 remaining; } wave;
        struct { sint16 height, delay; } column;
        struct { sint16 delay, spin; } flame;
        struct { sint16 radius, count, size; } ring;
        struct { sint16 remaining; uint16 model; } burst;
        struct { sint16 dx, dy, dz, spin; } spark;
        struct { sint16 delay, spin, frame, rise; } puff;
        struct { sint16 dx, dy, dz, floor; sint8 spin; } fragment;
        struct { uint8 delay, first_frame; } emitter;
        struct { sint16 limit, spin, delay, frame; } trail;
        sint16 spin, lifetime, track_scale;
    } effect;
    uint8 model_count, sprite_count;
    ACTOR_DRAW parts[10];
    ACTOR_DRAW *sprites;
};

typedef struct
{
    ACTOR *actor;
    ACTOR_DRAW *draw;
} ACTOR_ENTRY;

typedef struct
{
    ACTOR_ENTRY *items;
    uint32 count;
    uint32 capacity;
} ACTOR_QUEUE;

typedef struct
{
    ACTOR *first, *last;
    ACTOR *camera_target, *mission_target, *locked_target;
    ACTOR_QUEUE models;
    ACTOR_QUEUE sprites;
    ACTOR_QUEUE targets[2];
    uint32 writing;
    ACTOR_ENTRY lit;
} SCENE_ACTORS;

extern SCENE_ACTORS scene_actors;

void idle_actor(ACTOR *actor);
uint32 actor_stationary(ACTOR *actor);
void clear_actor_references(void);
void release_scene_actors(void);
void reset_actor_list(void);
void clear_actor_draws(void);
void select_camera_target(ACTOR *actor);
void select_mission_target(ACTOR *actor);
void select_lit_actor(ACTOR_ENTRY entry);
ACTOR *create_model_actor(uint32 size);
ACTOR *create_child_model(uint32 size, ACTOR *owner);
ACTOR *create_sprite_actor(uint32 size);
ACTOR *create_child_sprite(uint32 size, ACTOR *owner);
uint32 deactivate_actor(ACTOR *actor);
void attach_actor_models(ACTOR *actor, uint32 count);
void attach_actor_sprites(ACTOR *actor, ACTOR_DRAW *sprites, uint32 count);
void attach_actor_draws(ACTOR *actor, uint32 models, ACTOR_DRAW *sprites, uint32 count);
void attach_reticles(ACTOR *owner);
void attach_target_marker(ACTOR *owner);
const ACTOR_QUEUE *visible_targets(void);
void clear_visible_targets(void);
void update_scene_actors(uint32 mode);

void draw_scene_sprites(void);
#endif
