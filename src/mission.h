#ifndef AD_MISSION_H
#define AD_MISSION_H

#include "scene_actors.h"

typedef struct
{
    uint16 map, version;
    char name[32];
    sint16 record_count, max_id;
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
void replace_mission_actor(ACTOR *source, ACTOR *destination);
ACTOR *mission_actor(sint32 id);
MISSION_MESSAGE *mission_message(sint32 id);
uint32 bind_mission_message(void *record, uint32 available);
uint32 bind_mission_list(void *record, uint32 available);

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
    uint8 event, group;
    struct MESSAGE_ENTRY *next;
    MESSAGE_SUBJECT *subjects;
} MESSAGE_ENTRY;

typedef struct
{
    MESSAGE_ENTRY *first, *last, *pending, *priority_tail, *selected, *playing;
    uint32 group, countdown, result_pending;
    uint16 changed, discard;
} MESSAGE_QUEUE;

extern MESSAGE_QUEUE messages;

void reset_messages(void);
uint32 queue_message(sint16 id, sint16 actor_id, uint8 event);
MESSAGE_ENTRY *take_message(int priority_only);
void prune_messages(void);
void remove_message(MESSAGE_ENTRY *entry);
uint32 select_message(uint32 buttons);
void draw_message_subjects(uint32 layer, MESSAGE_SUBJECT *subject, uint32 x, uint32 y);
uint32 prepare_message_text(MESSAGE_ENTRY *selection);
uint32 draw_message(MESSAGE_ENTRY *object);
uint32 play_message_voice(MESSAGE_ENTRY *object);
uint32 show_message(MESSAGE_ENTRY *object);
uint32 setup_message_view(MESSAGE_ENTRY *entry);

typedef struct
{
    ACTOR *player, *actors[128];
    uint32 count;
    sint16 delay, primary, secondary;
    uint32 primary_distance, secondary_distance;
    struct { uint32 x, z; } markers[3];
} MISSION_TARGETS;

extern MISSION_TARGETS mission_targets;

void clear_mission_targets(void);
void set_mission_player(ACTOR *player);
void add_mission_target(ACTOR *actor);
void rebind_mission_targets(ACTOR *source, ACTOR *destination);
void reset_objectives(void);
void track_primary_objective(ACTOR *actor);
void track_secondary_objective(ACTOR *actor);
ACTOR *nearest_opponent(ACTOR *actor, uint32 range);
void update_mission_targets(void);
uint32 mission_marker_angle(uint32 index);

extern uint32 mission_seconds, mission_tick_rate;
extern sint16 mission_time_override;

void clear_mission_timer(void);
void create_mission_timer(void);
void add_mission_time(sint16 amount);
uint32 load_mission_trigger(uint32 kind, const void *record, uint32 available);
uint32 mission_actor_cancelled(ACTOR *actor);
uint32 send_result_message(ACTOR *actor);
void activate_mission_actor(ACTOR *actor, ACTOR_UPDATE update, int visible);

typedef struct
{
    uint16 seconds, extra;
    uint32 cash, previous_cash;
    uint32 kind, level, changed;
} PICKUP_STATE;

extern PICKUP_STATE pickups;
uint32 load_mission_pickup(const void *record, uint32 available);

extern MISSION_HEADER mission_data;
extern sint16 mission_result, mission_gates[4];
extern uint32 player_credits, mission_credits, saved_credits;

void place_mission_actor(ACTOR *actor, const uint32 *position);
void load_mission_header(const void *source);
void check_mission_result(uint32 side);

#endif
