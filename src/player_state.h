#ifndef AD_PLAYER_STATE_H
#define AD_PLAYER_STATE_H

#include "scene_actors.h"

typedef struct
{
    uint32 health, fuel, speed_limit, base_speed;
} PLAYER_STATE;

extern PLAYER_STATE player_state;
void reset_player_record(void);
void capture_player_record(void);
void reset_mission_state(void);
void restore_player_scene(void);
uint32 load_mission_player(void *record, uint32 available, int clear_credits);
uint16 vehicle_model(uint32 type);
void initialize_player_vehicle(ACTOR *actor);
void attach_trailer(ACTOR *actor, uint16 model, uint16 distance, uint16 offset, sint16 owner_id);
void reset_follow_camera(ACTOR *actor);

#endif
