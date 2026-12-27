#ifndef PLAYER_STATE_H
#define PLAYER_STATE_H

#include "scene_actors.h"

typedef struct
{
    WORLD_VECTOR pos;
    uint32 heading, speed, buttons, fire_latch, cols, unlimited_fuel;
    uint32 health, fuel, speed_limit, base_speed;
    uint32 accelerating, wheelspin_ticks;
    uint32 fuel_distance, boost_ticks, retries;
    WORLD_VECTOR safe_pos;
    uint32 safe_heading, loss_reason;
    uint16 yaw, refuel_ticks;
    sint16 smoke;
    uint8 show_wheels;
} PLAYER_STATE;

extern const ACTOR_METHODS player_methods;
void update_player_drive(ACTOR *actor);
void update_player_steering(ACTOR *actor);
void integrate_player_motion(ACTOR *actor);
void update_player_vehicle(ACTOR *actor);
void change_player_model(uint32 idx);
void update_player_wheels(ACTOR *actor);
void destroy_player_vehicle(ACTOR *actor, uint32 reason);
void sink_player_vehicle(ACTOR *actor);

extern PLAYER_STATE player_state;
void reset_player_rec(void);
void capture_player_rec(void);
void reset_mission_state(void);
void restore_player_scene(void);
uint32 load_mission_player(void *rec, uint32 available, int clear_credits);
uint16 vehicle_model(uint32 type);
void initialize_player_vehicle(ACTOR *actor);
void attach_trailer(ACTOR *actor, uint16 model, uint16 distance, uint16 offset, sint16 owner_id);
void reset_follow_camera(ACTOR *actor);

#endif
