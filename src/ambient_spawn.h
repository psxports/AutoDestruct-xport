#ifndef AD_AMBIENT_SPAWN_H
#define AD_AMBIENT_SPAWN_H

#include "xport.h"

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
uint32 spawn_traffic_vehicle(uint32 node, uint32 model_index);

extern uint32 ambient_spawn_count;
uint32 spawn_ambient_actor(void);

#endif
