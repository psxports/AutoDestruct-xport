#ifndef AMBIENT_SPAWN_H
#define AMBIENT_SPAWN_H

#include "scene_actors.h"

void reset_traffic(void);
void release_traffic_lanes(ACTOR *actor);
void retire_traffic_vehicle(ACTOR *actor);
void resume_traffic(ACTOR *actor, uint16 kind, sint16 heading);

typedef struct
{
    uint16 candidates[64];
    uint32 count;
    uint32 cursor;
    uint32 active;
    uint32 elapsed;
} TRAFFIC_SCAN;

extern TRAFFIC_SCAN traffic_scan;
uint32 scan_traffic_nodes(void);
void reset_traffic_scan(uint32 stationary_frames);
void update_traffic_spawns(void);
sint32 spawn_traffic_vehicle(uint32 node, uint32 model_idx);

extern uint32 ambient_spawn_count;

void reset_traffic_count(void);
#endif
