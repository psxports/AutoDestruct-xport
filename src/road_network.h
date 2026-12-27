#ifndef ROAD_NETWORK_H
#define ROAD_NETWORK_H

#include "scene_actors.h"

typedef struct
{
    uint32 pos;
    uint32 flags;
} ROAD_NODE;

typedef struct
{
    ROAD_NODE *nodes;
    uint32 *links;
    uint32 node_count;
    uint32 link_count;
} ROAD_NETWORK;

extern ROAD_NETWORK roads;
extern ROAD_NETWORK mission_routes;

void bind_roads(void *section, uint32 bytes);
uint32 bind_mission_routes(void *section, uint32 bytes, uint32 count);
void reset_traffic_links(void);
ROAD_NODE *route_node(uint32 id);
ROAD_NODE *road_node(uint32 idx);
ACTOR **traffic_lane(uint32 node, uint32 ordinal);
void forget_traffic_vehicle(ACTOR *actor);
void release_traffic_links(void);
void clear_lane_references(void);
uint32 route_neighbor(uint32 id, uint32 ordinal);
sint32 find_road_lane(uint32 wanted, uint32 node);
sint32 find_vehicle_lane(uint32 node, const ACTOR *actor);
sint32 random_road_neighbor(uint32 node);
uint32 choose_traffic_turn(uint32 node, uint32 prev);

#endif
