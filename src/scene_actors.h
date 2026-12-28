#ifndef SCENE_ACTORS_H
#define SCENE_ACTORS_H

#include "camera_view.h"
#include "object_heap.h"

typedef struct ACTOR ACTOR;
typedef void (*ACTOR_UPDATE)(ACTOR *actor);

typedef struct
{
    WORLD_VECTOR pos;
    uint16 model;
    uint8 depth_bias;

    union
    {
        uint8 camera_aligned;
        sint8 bubble_z_radius;
    };

    union
    {
        GAME_ROTATION rot;

        struct
        {
            sint16 radius;
            uint16 angle;
        } spr;
    };
} ACTOR_DRAW;

typedef struct
{
    uint32 (*speed)(ACTOR *actor);
    void (*vel)(ACTOR *actor, WORLD_VECTOR *motion);
    void (*apply_vel)(ACTOR *actor, const WORLD_VECTOR *motion);
    void (*impact)(ACTOR *actor, uint32 event, const WORLD_VECTOR *pos);
    void (*launch_impulse)(ACTOR *actor, uint32 amount, uint32 duration);
    void (*launch_torque)(ACTOR *actor, uint32 amount, uint32 duration);
    uint32 (*heading)(ACTOR *actor);
    void (*orientation)(ACTOR *actor, MODEL_ANGLES *angles);
    uint32 (*inclination)(ACTOR *actor);
    ACTOR_UPDATE reverse;
} ACTOR_METHODS;

typedef struct
{
    sint16 height[3], travel;
    uint32 surface, impulse;
} WHEEL_CONTACT;

typedef struct
{
    uint32 height, rate, remaining, goal;
    sint16 dir;
    uint16 lookahead;
} HEIGHT_CURVE;

typedef struct
{
    uint32 vertical;
    sint32 anchor_x, anchor_z;
    sint16 pitch_rate, roll_rate, dx, dz;
    uint16 pitch, yaw, roll, contact;
} WRECK_MOTION;

typedef struct
{
    uint32 dx, dz, delay;
    sint16 spin, pitch, roll;
    uint16 yaw;
} SLIDE_MOTION;

typedef struct
{
    OBJECT_BLOCK block;

    union
    {
        WRECK_MOTION wreck;
        SLIDE_MOTION slide;
    };
} VEHICLE_MOTION;

typedef struct
{
    ACTOR *ahead;
    uint32 x, z, remaining;
    uint16 nodes[2], dir;
    sint16 heading, speed, horn;
    uint8 lane, next_lane, state, flags, siren, spawned;
} TRAFFIC_VEHICLE;

typedef struct
{
    MODEL_ANGLES angles, ground_angles;
    uint32 lateral, longitudinal, pitch_load, roll_load;
    uint16 contact;
    SHORT_POINT outline[8];
    WORLD_VECTOR origin, prev;
    uint32 speed, dx, dz, drive;
    WORLD_VECTOR vel;
    uint32 throttle, brake;
    uint32 wheelbase, inertia, heading, yaw_rate, front, rear, grip;
    uint16 spin[2], yaw, steering, axle_heading[2];
    sint16 slip[2], impulse, impulse_ticks, torque, torque_ticks;
    uint32 flags, recovery;
    uint8 surface_wheel[4], skid[4];
    sint16 surface_ticks;
} PLAYER_VEHICLE;

struct ACTOR
{
    OBJECT_BLOCK block;
    uint32 render_id;
    VEHICLE_MOTION *motion;
    TRAFFIC_VEHICLE traffic;

    struct
    {
        uint16 heading;
        sint16 angular, dx, dz, distance, offset;
    } trailer;

    HEIGHT_CURVE altitude;
    uint32 speed_x, speed_z;
    PLAYER_VEHICLE vehicle;

    struct
    {
        MODEL_ANGLES angles;
        uint32 id, phase;
        WORLD_VECTOR pivot;
        SHORT_VECTOR vel;
        sint16 threshold;
        sint16 spin[2], countdown;
        uint16 rot[2];
        sint16 category, radius;
        WRECK_MOTION settling;
        uint16 tile, remaining;
    } prop;

    struct
    {
        ACTOR *target;
        WORLD_VECTOR vel;
        uint32 heading, pitch;
        sint16 clearance, age;
        uint16 roll;
        sint8 search_delay;
    } missile;

    WHEEL_CONTACT wheels[4];

    struct
    {
        sint16 height;
        uint8 contacts, initial;
        uint32 prev;
    } suspension;

    struct
    {
        const sint16 *route;
        uint32 weapons;
        WORLD_VECTOR prev, origin;
        uint32 flight_time, model_state;
        sint16 route_count, target, yaw, pitch, roll, rotor, turret, delay;
        uint16 max_speed, initial_health;
        uint32 goal_x, goal_z;
        sint16 heading, steering, timer, nodes[2], saved_node, route_idx;
        sint16 resume;
        uint16 failures, retries;
        sint8 turn_sign;
        uint8 behavior, mode, colliding, turning, braking;
        sint8 skid_ticks;
        uint16 skid_material;
        uint16 pitch_phase, roll_phase;
        uint32 pursuit;
        uint8 shots, cooldown, retreat;
    } ai;

    const ACTOR_METHODS *methods;
    ACTOR_UPDATE update;
    ACTOR *next, *owner, *shooter, *trail_emitter;
    sint8 voice, skid_voice;
    uint8 visibility;

    union
    {
        uint8 kind, spark_ticks;
        sint8 bubble_x_radius;
    };

    uint8 flags, links;
    ACTOR_DRAW draw;

    union
    {
        uint16 health, weapon_type, tow_vehicle_id;
    };

    uint16 trigger, armor;

    struct
    {
        sint16 speed, distance, acceleration, vertical_speed, trail_limit;
        uint16 pitch, yaw;
    } projectile;

    sint16 team;
    uint8 vehicle_type, mission_role;
    uint8 mission_active, mission_pending, blockers;
    sint16 mission_id, next_id, prev_id;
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
        WORLD_VECTOR vel;
        sint16 distance;
        uint16 next_heading, heading;
    } pedestrian;

    struct
    {
        sint16 state, reaction;
        uint32 time;
    } anim;

    WORLD_VECTOR tracks[4];
    uint8 track_tags[4];

    struct
    {
        WORLD_VECTOR pos;
        uint8 initialized;
    } trail;

    union
    {
        struct
        {
            SHORT_POINT vel;
            uint16 pitch, yaw;
            sint16 yaw_speed;
            sint8 pitch_speed;

            union
            {
                sint16 floor, lifetime;
            };
        } debris;

        struct
        {
            SHORT_POINT vel;
            sint16 lifetime;
            sint8 spin, delay;
        } tracer;

        struct
        {
            sint16 speed, threshold, spin;
        } smoke;

        struct
        {
            uint16 heading;
            sint16 speed, floor;
        } drop;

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

        struct
        {
            sint16 lifetime, size, pitch, roll;
        } mark;

        struct
        {
            sint16 remaining, interval;
        } dispenser;

        struct
        {
            sint16 remaining, distance, voice;
            SHORT_POINT offset;
        } beam;

        struct
        {
            sint16 dx, dy, dz, remaining;
            sint8 spin;
        } cloud;

        uint32 marker_distance;

        struct
        {
            sint16 speed, acceleration, distance, radius;
            uint16 pitch, yaw;
        } firework;

        struct
        {
            uint32 delay, effect_id;
        } plume;

        struct
        {
            SHORT_VECTOR vel;
            uint32 spin;
        } vapor;

        struct
        {
            sint16 sample;
            uint8 started;
        } ambient_sound;

        struct
        {
            sint16 remaining, elapsed, speed, interval;
            uint32 placement;
        } fire;

        struct
        {
            sint16 remaining, delay;
        } explosions;

        struct
        {
            sint16 radius, count;
            uint8 remaining;
        } wave;

        struct
        {
            sint16 height, delay;
        } column;

        struct
        {
            sint16 delay, spin;
        } flame;

        struct
        {
            sint16 radius, count, size;
        } ring;

        struct
        {
            sint16 remaining;
            uint16 model;
        } burst;

        struct
        {
            sint16 dx, dy, dz, spin;
        } spark;

        struct
        {
            sint16 delay, spin, frame, rise;
        } puff;

        struct
        {
            sint16 dx, dy, dz, floor;
            sint8 spin;
        } fragment;

        struct
        {
            uint8 delay, first_frame;
        } emitter;

        struct
        {
            sint16 limit, spin, delay, frame;
        } trail;

        sint16 spin, lifetime, track_scale;
    } effect;

    uint8 model_count, spr_count;
    ACTOR_DRAW parts[10];
    ACTOR_DRAW *sprs;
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
    ACTOR *head, *tail;
    ACTOR *camera_target, *mission_target, *locked_target;
    ACTOR_QUEUE models;
    ACTOR_QUEUE sprs;
    ACTOR_QUEUE targets[2];
    uint32 writing;
    ACTOR_ENTRY lit;
} SCENE_ACTORS;

extern SCENE_ACTORS scene_actors;

extern const ACTOR_METHODS prop_methods;
void start_wreck_motion(ACTOR *actor);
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
ACTOR *create_spr_actor(uint32 size);
ACTOR *create_child_spr(uint32 size, ACTOR *owner);
uint32 deactivate_actor(ACTOR *actor);
void attach_actor_models(ACTOR *actor, uint32 count);
void attach_reticles(ACTOR *owner);
void attach_target_marker(ACTOR *owner);
const ACTOR_QUEUE *visible_targets(void);
void clear_visible_targets(void);
void update_scene_actors(uint32 mode);

void draw_scene_sprs(void);
void pos_turret(ACTOR *actor);
void pos_rotors(ACTOR *actor, uint32 angle);
uint32 reset_wheel_contacts(ACTOR *actor);
#endif
