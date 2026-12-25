#ifndef AD_ROAD_NETWORK_H
#define AD_ROAD_NETWORK_H

#include "xport.h"

typedef struct
{
    uint32 position;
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
extern uint32 mission_file_bytes;

void bind_roads(void *section, uint32 bytes);
uint32 bind_mission_routes(void *section, uint32 bytes, uint32 count);
void reset_traffic_links(void);
ROAD_NODE *route_node(uint32 id);
ROAD_NODE *road_node(uint32 index);
uint32 *road_link(uint32 node, uint32 ordinal);
uint32 route_neighbor(uint32 id, uint32 ordinal);
uint32 choose_route_node(uint32 object, uint32 position);
uint32 find_road_lane(uint32 wanted, uint32 node);
uint32 find_vehicle_lane(uint32 node, uint32 object);
uint32 random_road_neighbor(uint32 node);
uint32 choose_traffic_turn(uint32 node, uint32 previous);

#endif
