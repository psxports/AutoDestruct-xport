#include "road_network.h"
#include "game_random.h"
#include "object_heap.h"
#include "psx.h"
#include <stdlib.h>
#include <string.h>

ROAD_NETWORK roads;
ROAD_NETWORK mission_routes;
uint32 mission_file_bytes;

_Static_assert(sizeof(ROAD_NODE) == 8, "road node size");

void bind_roads(void *section, uint32 bytes)
{
    uint32 counts[2];
    if (((uintptr)section & 3u) || bytes < sizeof(counts))
        abort();
    memcpy(counts, section, sizeof(counts));
    if (8u + 8ull * counts[0] + 4ull * counts[1] != bytes || counts[0] > 2048)
        abort();
    roads.node_count = counts[0];
    roads.link_count = counts[1];
    roads.nodes = (ROAD_NODE *)((uint8 *)section + 8);
    roads.links = (uint32 *)(roads.nodes + counts[0]);
    for (uint32 i = 0; i < roads.node_count; ++i)
    {
        uint32 flags = roads.nodes[i].flags;
        if ((flags >> 11) + (flags & 15u) > roads.link_count)
            abort();
    }
    for (uint32 i = 0; i < roads.link_count; ++i)
    {
        if ((roads.links[i] & 4095u) >= roads.node_count)
            abort();
    }
}

uint32 bind_mission_routes(void *section, uint32 bytes, uint32 count)
{
    if (!section || ((uintptr)section & 3u) || count > bytes / 8u || count > 2048)
        abort();
    ROAD_NODE *nodes = section;
    uint32 links = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 degree = nodes[i].flags & 15u;
        if (nodes[i].position & 1023u)
            links += degree;
        if (degree && -((sint32)nodes[i].flags >> 11) != (sint32)links)
            abort();
    }
    uint32 size = 8u * count + 4u * links;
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
    FUNCTION_MARKER(0x80069DC4u, "1.EXE");
    for (uint32 i = 0; i < roads.node_count; ++i)
    {
        ROAD_NODE *node = &roads.nodes[i];
        node->flags &= ~0x300u;
        for (uint32 j = 0; j < (node->flags & 15u); ++j)
        {
            *road_link(i, j) |= 0xFFFFF000u;
        }
    }
}

void reset_traffic_links(void)
{
    FUNCTION_MARKER(0x80069E54u, "1.EXE");
    clear_road_occupancy();
}

ROAD_NODE *road_node(uint32 index)
{
    if (index >= roads.node_count)
        abort();
    return &roads.nodes[index];
}

ROAD_NODE *route_node(uint32 id)
{
    FUNCTION_MARKER(0x800476D8u, "1.EXE");
    sint32 index = (sint16)id;
    if (index >= 0)
        return road_node((uint32)index);
    uint32 slot = (uint32)(-index - 1);
    if (slot >= mission_routes.node_count)
        abort();
    return &mission_routes.nodes[slot];
}

uint32 *road_link(uint32 node, uint32 ordinal)
{
    uint32 first = road_node(node)->flags >> 11;
    if (first > roads.link_count || ordinal >= roads.link_count - first)
        abort();
    return &roads.links[first + ordinal];
}

static uint32 road_neighbor(uint32 node, uint32 ordinal)
{
    FUNCTION_MARKER(0x80069D8Cu, "1.EXE");
    return (uint32)((sint32)(*road_link(node, ordinal) << 20) >> 20);
}

uint32 route_neighbor(uint32 id, uint32 ordinal)
{
    FUNCTION_MARKER(0x80047718u, "1.EXE");
    if ((sint32)id >= 0)
        return road_neighbor(id, ordinal);
    uint32 flags = route_node(id)->flags;
    uint32 degree = flags & 15u;
    uint32 end = (uint32)(-((sint32)flags >> 11));
    if (ordinal >= degree || end < degree || end > mission_routes.link_count)
        abort();
    uint32 link = mission_routes.links[end - degree + ordinal];
    return (uint32)((sint32)(link << 20) >> 20);
}

uint32 find_vehicle_lane(uint32 node, uint32 object)
{
    FUNCTION_MARKER(0x80069E94u, "1.EXE");
    uint32 count = road_node(node)->flags & 15u;
    for (uint32 i = 0; i < count; ++i)
    {
        if ((*road_link(node, i) >> 12) + object_heap_base == object)
            return i;
    }
    return 0xFFFFFFFFu;
}

uint32 find_road_lane(uint32 wanted, uint32 node)
{
    FUNCTION_MARKER(0x80069EFCu, "1.EXE");
    uint32 count = road_node(node)->flags & 15u;
    for (uint32 i = 0; i < count; ++i)
    {
        if (road_neighbor(node, i) == wanted)
            return i;
    }
    return 0xFFFFFFFFu;
}

uint32 random_road_neighbor(uint32 node)
{
    FUNCTION_MARKER(0x80069F84u, "1.EXE");
    uint32 count = road_node(node)->flags & 15u;
    if (!count)
        return 0xFFFFFFFFu;
    uint32 first = game_random() % count;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 candidate = road_neighbor(node, (first + i) % count);
        if (!(road_node(candidate)->flags & 0x400u))
            return candidate;
    }
    return 0xFFFFFFFFu;
}

uint32 choose_traffic_turn(uint32 node, uint32 previous)
{
    FUNCTION_MARKER(0x8006A0A0u, "1.EXE");
    uint32 count = road_node(node)->flags & 15u;
    if (!count)
        return previous;
    uint32 first = game_random() % count;
    uint32 selected = first;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 index = (first + i) % count;
        uint32 candidate = road_neighbor(node, index);
        if (candidate == previous)
            continue;
        uint32 flags = road_node(candidate)->flags;
        if (!(flags & 0x400u))
        {
            selected = candidate;
            if ((*road_link(candidate, index) >> 12) == 0xFFFFFu && !(flags & 0x300u))
                return candidate;
        }
    }
    return selected;
}
