#include <stdlib.h>
#include <string.h>

#include "road_network.h"
#include "game_random.h"
#include "psx.h"

static ACTOR **occupants;
ROAD_NETWORK roads;
ROAD_NETWORK mission_routes;

_Static_assert(sizeof(ROAD_NODE) == 8, "road node size");

void bind_roads(void *section, uint32 bytes)
{
    uint32 counts[2];
    if (((uintptr)section & 3u) || bytes < sizeof(counts))
        abort();
    memcpy(counts, section, sizeof(counts));
    if (8 + 8ull * counts[0] + 4ull * counts[1] != bytes || counts[0] > 2048)
        abort();
    release_traffic_links();
    occupants = calloc(counts[1], sizeof(*occupants));
    if (counts[1] && !occupants)
        abort();
    roads.node_count = counts[0];
    roads.link_count = counts[1];
    roads.nodes = (ROAD_NODE *)((uint8 *)section + 8);
    roads.links = (uint32 *)(roads.nodes + counts[0]);
    for (uint32 i = 0; i < roads.node_count; ++i)
    {
        uint32 flags = roads.nodes[i].flags;
        if ((flags >> 11) + (flags & 15) > roads.link_count)
            abort();
    }
    for (uint32 i = 0; i < roads.link_count; ++i)
    {
        if ((roads.links[i] & 4095) >= roads.node_count)
            abort();
    }
}

uint32 bind_mission_routes(void *section, uint32 bytes, uint32 count)
{
    if (!section || ((uintptr)section & 3u) || count > bytes / 8 || count > 2048)
        abort();
    ROAD_NODE *nodes = section;
    uint32 links = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 degree = nodes[i].flags & 15;
        if (nodes[i].pos & 1023)
            links += degree;
        if (degree && -((sint32)nodes[i].flags >> 11) != (sint32)links)
            abort();
    }
    uint32 size = 8 * count + 4 * links;
    if (size > bytes)
        abort();
    mission_routes = (ROAD_NETWORK){nodes, (uint32 *)(nodes + count), count, links};
    for (uint32 i = 0; i < links; ++i)
    {
        sint32 id = (sint32)(mission_routes.links[i] << 20) >> 20;
        if (id < -(sint32)count || id >= (sint32)roads.node_count)
            abort();
    }
    return size;
}

static void clear_road_occupancy(void)
{
    FUNCTION_MARKER(0x80069DC4, "1.EXE");
    for (uint32 i = 0; i < roads.node_count; ++i)
    {
        ROAD_NODE *node = &roads.nodes[i];
        node->flags &= ~0x300;
        for (uint32 j = 0; j < (node->flags & 15); ++j)
        {
            *traffic_lane(i, j) = NULL;
        }
    }
}

void reset_traffic_links(void)
{
    FUNCTION_MARKER(0x80069E54, "1.EXE");
    clear_road_occupancy();
}

ROAD_NODE *road_node(uint32 idx)
{
    if (idx >= roads.node_count)
        abort();
    return &roads.nodes[idx];
}

ROAD_NODE *route_node(uint32 id)
{
    FUNCTION_MARKER(0x800476D8, "1.EXE");
    sint32 idx = (sint16)id;
    if (idx >= 0)
        return road_node(idx);
    uint32 slot = -idx - 1;
    if (slot >= mission_routes.node_count)
        abort();
    return &mission_routes.nodes[slot];
}

static uint32 link_idx(uint32 node, uint32 ordinal)
{
    uint32 link_start = road_node(node)->flags >> 11;
    if (link_start > roads.link_count || ordinal >= roads.link_count - link_start)
        abort();
    return link_start + ordinal;
}

ACTOR **traffic_lane(uint32 node, uint32 ordinal)
{
    return &occupants[link_idx(node, ordinal)];
}

void forget_traffic_vehicle(ACTOR *actor)
{
    for (uint32 i = 0; i < roads.link_count; ++i)
    {
        if (occupants[i] == actor)
            occupants[i] = NULL;
    }
    for (ACTOR *other = scene_actors.head; other; other = other->next)
    {
        if (other->traffic.ahead == actor)
            other->traffic.ahead = NULL;
    }
}

void clear_lane_references(void)
{
    if (occupants)
        memset(occupants, 0, roads.link_count * sizeof(*occupants));
}

void release_traffic_links(void)
{
    free(occupants);
    occupants = NULL;
}

static uint32 road_neighbor(uint32 node, uint32 ordinal)
{
    FUNCTION_MARKER(0x80069D8C, "1.EXE");
    return (sint32)(roads.links[link_idx(node, ordinal)] << 20) >> 20;
}

uint32 route_neighbor(uint32 id, uint32 ordinal)
{
    FUNCTION_MARKER(0x80047718, "1.EXE");
    if ((sint32)id >= 0)
        return road_neighbor(id, ordinal);
    uint32 flags = route_node(id)->flags;
    uint32 degree = flags & 15;
    uint32 end = -((sint32)flags >> 11);
    if (ordinal >= degree || end < degree || end > mission_routes.link_count)
        abort();
    return (sint32)(mission_routes.links[end - degree + ordinal] << 20) >> 20;
}

sint32 find_vehicle_lane(uint32 node, const ACTOR *actor)
{
    FUNCTION_MARKER(0x80069E94, "1.EXE");
    uint32 count = road_node(node)->flags & 15;
    for (uint32 i = 0; i < count; ++i)
    {
        if (*traffic_lane(node, i) == actor)
            return i;
    }
    return -1;
}

sint32 find_road_lane(uint32 wanted, uint32 node)
{
    FUNCTION_MARKER(0x80069EFC, "1.EXE");
    uint32 count = road_node(node)->flags & 15;
    for (uint32 i = 0; i < count; ++i)
    {
        if (road_neighbor(node, i) == wanted)
            return i;
    }
    return -1;
}

sint32 random_road_neighbor(uint32 node)
{
    FUNCTION_MARKER(0x80069F84, "1.EXE");
    uint32 count = road_node(node)->flags & 15;
    if (!count)
        return -1;
    uint32 start_ordinal = game_random() % count;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 candidate = road_neighbor(node, (start_ordinal + i) % count);
        if (!(road_node(candidate)->flags & 0x400))
            return candidate;
    }
    return -1;
}

uint32 choose_traffic_turn(uint32 node, uint32 prev)
{
    FUNCTION_MARKER(0x8006A0A0, "1.EXE");
    uint32 count = road_node(node)->flags & 15;
    if (!count)
        return prev;
    uint32 start_ordinal = game_random() % count;
    uint32 sel = start_ordinal;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 idx = (start_ordinal + i) % count;
        uint32 candidate = road_neighbor(node, idx);
        if (candidate == prev)
            continue;
        uint32 flags = road_node(candidate)->flags;
        if (!(flags & 0x400))
        {
            sel = candidate;
            if (!*traffic_lane(candidate, idx) && !(flags & 0x300))
                return candidate;
        }
    }
    return sel;
}
