#ifndef MISSION_H
#define MISSION_H

#include "scene_actors.h"

typedef struct
{
    uint16 map, version;
    char name[32];
    sint16 rec_count, max_id;
    uint32 reserved, music;
    sint16 time_limit, bonus;
    sint16 objects[2][2], volumes[2][2], vehicles[2][2];
    sint16 unused, lane_sign;
    uint8 extra[22];
    sint16 timed[2][2];
    uint8 tail[34];
} MISSION_HEADER;

typedef struct
{
    sint16 id, reserved[2], view, speech, bytes, release_id, unused;
    uint8 keep, priority, state, text[];
} MISSION_MESSAGE;

void create_mission_registry(uint32 count, int with_tags);
void clear_mission_registry(void);
void bind_mission_actor(sint32 id, ACTOR *actor);
void replace_mission_actor(ACTOR *src, ACTOR *dst);
ACTOR *mission_actor(sint32 id);
MISSION_MESSAGE *mission_message(sint32 id);
uint32 bind_mission_message(void *rec, uint32 available);
uint32 bind_mission_list(void *rec, uint32 available);

typedef struct MESSAGE_SUBJECT
{
    OBJECT_BLOCK block;
    sint16 actor_id;
    struct MESSAGE_SUBJECT *next;
} MESSAGE_SUBJECT;

typedef struct MESSAGE_ENTRY
{
    OBJECT_BLOCK block;
    sint16 id;
    uint8 event, grp;
    struct MESSAGE_ENTRY *next;
    MESSAGE_SUBJECT *subjects;
} MESSAGE_ENTRY;

typedef struct
{
    MESSAGE_ENTRY *head, *tail, *pending, *priority_tail, *sel, *playing;
    uint32 grp, countdown, result_pending;
    uint16 changed, discard;
} MESSAGE_QUEUE;

extern MESSAGE_QUEUE messages;

void reset_messages(void);
void queue_message(sint16 id, sint16 actor_id, uint8 event);
MESSAGE_ENTRY *take_message(int priority_only);
void prune_messages(void);
void remove_message(MESSAGE_ENTRY *entry);
sint32 select_message(uint32 buttons);
uint32 prepare_message_text(MESSAGE_ENTRY *selection);
sint32 show_message(MESSAGE_ENTRY *object);

typedef struct
{
    ACTOR *player, *actors[128];
    uint32 count;
    sint16 delay, primary, secondary;
    uint32 primary_distance, secondary_distance;

    struct
    {
        uint32 x, z;
    } markers[3];
} MISSION_TARGETS;

extern MISSION_TARGETS mission_targets;

void clear_mission_targets(void);
void set_mission_player(ACTOR *player);
void add_mission_target(ACTOR *actor);
void rebind_mission_targets(ACTOR *src, ACTOR *dst);
void reset_objectives(void);
void track_primary_objective(ACTOR *actor);
void track_secondary_objective(ACTOR *actor);
ACTOR *nearest_opponent(ACTOR *actor, uint32 range);
void update_mission_targets(void);
uint32 mission_marker_angle(uint32 idx);

extern uint32 mission_seconds, mission_tick_rate;
extern sint16 mission_time_override;

void clear_mission_timer(void);
void create_mission_timer(void);
void add_mission_time(sint16 amount);
uint32 load_mission_trigger(uint32 kind, const void *rec, uint32 available);
uint32 mission_actor_cancelled(ACTOR *actor);
uint32 send_result_message(ACTOR *actor);
void activate_mission_actor(ACTOR *actor, ACTOR_UPDATE update, int visible);

typedef struct
{
    uint16 seconds, extra;
    uint32 cash, prev_cash;
    uint32 kind, level, changed;
} PICKUP_STATE;

extern PICKUP_STATE pickups;
uint32 load_mission_pickup(const void *rec, uint32 available);

extern MISSION_HEADER mission_data;
extern sint16 mission_result, mission_gates[4];
extern uint32 player_credits, mission_credits;
extern uint32 campaign_mission, player_lives;
extern char progress_code[10];
uint32 prepare_progress_code(void);
void edit_progress_code(void);
sint32 restore_progress_code(void);
uint32 clamp_menu_val(uint32 val, uint32 maximum);

void place_mission_actor(ACTOR *actor, const WORLD_VECTOR *pos);
void load_mission_header(const void *src);
void check_mission_result(uint32 side);

void start_mission(void);
void load_vehicle_speeds(const uint8 *data, uint32 bytes);
void activate_mission_tank(ACTOR *actor);
void activate_mission_helicopter(ACTOR *actor);
void activate_mission_walker(ACTOR *actor);
void activate_mission_car(ACTOR *actor);

void update_mission_car(ACTOR *actor);
void update_mission_helicopter(ACTOR *actor);
void update_mission_tank(ACTOR *actor);
void update_mission_walker(ACTOR *actor);
void retire_mission_vehicle(ACTOR *actor);
void detach_mission_vehicle(ACTOR *actor);
void explode_mission_vehicle(ACTOR *actor);
void sink_mission_vehicle(ACTOR *actor, uint32 mode);
int begin_mission_vehicle(ACTOR *actor, ACTOR_UPDATE update);
sint32 check_vehicle_objective(ACTOR *actor);
void animate_mission_walker(ACTOR *actor);
void resolve_walker_motion(ACTOR *actor, WORLD_VECTOR *motion);
void reverse_vehicle_steering(ACTOR *actor);
void coast_vehicle(ACTOR *actor, WORLD_VECTOR *motion, uint32 mode);
uint32 resolve_vehicle_motion(ACTOR *actor, WORLD_VECTOR *motion, WORLD_VECTOR *prev);

typedef struct
{
    ACTOR *actor, *target;
    uint32 distance;
    WORLD_VECTOR desired, *prev;
    int ground;
    sint16 angle;
} VEHICLE_PLAN;

void follow_mission_route(VEHICLE_PLAN *plan);
void pursue_vehicle_target(VEHICLE_PLAN *plan);
int vehicle_path_status(VEHICLE_PLAN *plan, sint16 heading);
void plan_vehicle_motion(ACTOR *actor, WORLD_VECTOR *prev, int ground);
void resolve_helicopter_motion(ACTOR *actor, WORLD_VECTOR *motion, const WORLD_VECTOR *prev);
void steer_vehicle(ACTOR *actor, WORLD_VECTOR *motion);
void steer_walker(ACTOR *actor, WORLD_VECTOR *motion);
void reset_progress_code(void);
#endif
