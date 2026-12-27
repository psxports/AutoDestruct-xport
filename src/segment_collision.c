#include <stdlib.h>

#include "segment_collision.h"
#include "game_trig.h"
#include "map_objects.h"
#include "psx.h"

typedef struct
{
    uint32 x, z;
} SEGMENT_POINT;

static sint32 wall_slope(uint32 numerator, uint32 denominator)
{
    if (!denominator || denominator == 0xFFFFFFFF && numerator == 0x80000000)
        abort();
    return (sint32)numerator / (sint32)denominator;
}

static sint32 seg_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
    {
        xport_mips_break(7);
        return 0;
    }
    if (denominator == -1 && numerator == -2147483647 - 1)
    {
        xport_mips_break(6);
        return 0;
    }
    return numerator / denominator;
}

static uint32 intersect_edge(uint32 start_x, uint32 start_z, SEGMENT_POINT *point, uint32 edge_x0, uint32 edge_z0, uint32 edge_x1, uint32 edge_z1, SEGMENT_POINT *n, uint32 ray_slope, uint32 inverse_slope)
{
    FUNCTION_MARKER(0x8002F7E0, "1.EXE");
    sint32 sx0 = start_x, sz0 = start_z, ex0 = edge_x0, ez0 = edge_z0, ex1 = edge_x1, ez1 = edge_z1, signed_slope = ray_slope;
    sint32 end_x = point->x;
    sint32 end_z = point->z;
    sint32 x;
    sint32 z = sz0;
    sint32 edge_slope;
    sint32 x_q4;
    uint32 bias_x = -2;
    uint32 bias_z = -2;
    sint32 min_x;
    sint32 max_x;
    sint32 min_z;
    sint32 max_z;
    sint32 hit_sq;
    sint32 third_sq;
    uint32 region = 4, angle;
    if (sx0 == end_x && (ex0 == ex1 || sz0 == end_z) || (sz0 == end_z || ex0 == ex1) && ez0 == ez1)
        return 0;
    if (ex1 == ex0)
    {
        x = ex1;
        if (sz0 != end_z)
            z = start_z + ((sint32)(ray_slope * (start_x - edge_x1)) >> 10);
    }
    else
    {
        x = sx0;
        if (ez1 == ez0)
        {
            z = ez1;
            if (end_x != sx0)
                x = start_x + ((sint32)((edge_z1 - start_z) * inverse_slope) >> 10);
        }
        else if (end_x == sx0)
            z = edge_z0 + seg_divide((edge_z0 - edge_z1) * (edge_x0 - start_x), edge_x1 - edge_x0);
        else if (end_z == sz0)
            x = edge_x0 + seg_divide((start_z - edge_z0) * (edge_x1 - edge_x0), edge_z1 - edge_z0);
        else
        {
            edge_slope = seg_divide((edge_z0 - edge_z1) << 10, edge_x1 - edge_x0);
            if (signed_slope == edge_slope)
                return 0;
            x_q4 = seg_divide((((start_z - edge_z0) << 10) + ray_slope * start_x - edge_slope * edge_x0) << 4, ray_slope - edge_slope);
            z = (edge_slope < 0 ? (sint32)(0 - (uint32)edge_slope) : edge_slope) >= (signed_slope < 0 ? (sint32)(0 - ray_slope) : signed_slope) ? (sint32)(start_z + ((sint32)(ray_slope * ((start_x << 4) - x_q4)) >> 14)) : (sint32)(edge_z0 + ((sint32)(edge_slope * ((edge_x0 << 4) - x_q4)) >> 14));
            x = x_q4 >> 4;
        }
    }
    if (end_x < sx0)
    {
        bias_x = 2;
        min_x = end_x;
        max_x = sx0;
    }
    else
    {
        min_x = sx0;
        max_x = end_x;
    }
    if (end_z < sz0)
    {
        bias_z = 2;
        min_z = end_z;
        max_z = sz0;
    }
    else
    {
        min_z = sz0;
        max_z = end_z;
    }
    if (x < min_x || x > max_x || z < min_z || z > max_z || x < (ex0 < ex1 ? ex0 : ex1) || x > (ex0 < ex1 ? ex1 : ex0) || z < (ez0 < ez1 ? ez0 : ez1) || z > (ez0 < ez1 ? ez1 : ez0))
        return 0;
    third_sq = ((sint32)((edge_x1 - edge_x0) * (edge_x1 - edge_x0) + (edge_z1 - edge_z0) * (edge_z1 - edge_z0))) / 3;
    hit_sq = (x - edge_x0) * (x - edge_x0) + (z - edge_z0) * (z - edge_z0);
    if (hit_sq <= third_sq)
        region = 1;
    else if (hit_sq < (sint32)((uint32)third_sq << 1))
        region = 2;
    point->x = x + bias_x;
    point->z = z + bias_z;
    if (ex1 == ex0)
    {
        n->x = (uint32)((sint32)(edge_z1 - edge_z0) >> 31 | 1) << 16;
        n->z = 0;
    }
    else if (ez1 == ez0)
    {
        n->x = 0;
        n->z = (uint32)((sint32)(edge_x0 - edge_x1) >> 31 | 1) << 16;
    }
    else
    {
        angle = vector_bearing(edge_x1 - edge_x0, edge_z1 - edge_z0) & 4095;
        n->x = 16 * game_cosine[angle];
        angle = vector_bearing(edge_x1 - edge_x0, edge_z1 - edge_z0) & 4095;
        n->z = -16 * game_sine[angle];
    }
    return region;
}

uint32 clip_seg_to_quad(WORLD_VECTOR *start, WORLD_VECTOR *end, const SHORT_POINT *corners)
{
    FUNCTION_MARKER(0x8002A38C, "1.EXE");
    uint32 x = start->ux, z = start->uz, tx = end->ux, tz = end->uz, x_slope = 0, z_slope = 0;
    SEGMENT_POINT n = {0};
    SEGMENT_POINT point = {tx, tz};
    uint32 hit_mask = 0, i;
    if (tx != x)
        x_slope = (uint32)((sint64)(sint32)((z - tz) << 10) / (sint32)(tx - x));
    if (tz != z)
        z_slope = (uint32)((sint64)(sint32)((tx - x) << 10) / (sint32)(tz - z));
    for (i = 0; i < 4; ++i)
    {
        uint32 next = i + 1 & 3;
        uint32 hit = intersect_edge(x, z, &point, corners[i].x, corners[i].z, corners[next].x, corners[next].z, &n, x_slope, z_slope);
        if (hit)
        {
            end->ux = point.x;
            end->uz = point.z;
        }
        if (i == 0 || hit << 16)
        {
            if (i == 0)
                hit_mask = hit;
            else
                hit_mask = hit << (i * 3);
        }
    }
    hit_mask = ((sint16)hit_mask);
    if (hit_mask)
    {
        start->ux = n.x;
        start->uz = n.z;
    }
    return hit_mask;
}

static uint32 clip_against_walls(WORLD_VECTOR *ray_start, WORLD_VECTOR *ray_end, uint32 avg, uint32 idx, uint32 bx, uint32 bz)
{
    FUNCTION_MARKER(0x8002EDDC, "1.EXE");
    uint32 sx = ray_start->ux - bx, sz = ray_start->uz - bz;
    uint32 ex = ray_end->ux - bx, ez = ray_end->uz - bz, sum = 0, tag;
    uint32 x_slope = ex != sx ? (uint32)wall_slope((sz - ez) << 10, ex - sx) : 0;
    uint32 z_slope = ez != sz ? (uint32)wall_slope((ex - sx) << 10, ez - sz) : 0;
    SEGMENT_POINT point = {ex, ez};
    SEGMENT_POINT n = {0};
    uint32 touched = 0;
    do
    {
        sint32 y = 0 - avg;
        uint32 i;
        sint32 px[4], pz[4], minx = sx, maxx = point.x;
        sint32 minz = sz, maxz = point.z;
        uint32 left = 1, right = 1, below = 1, above = 1;
        tag = map_objects.wall_lists[idx++];
        const TERRAIN_WALL *polygon = &map_objects.walls[tag & 0x7FFF];
        if (y >= polygon->top || y <= polygon->bottom)
            continue;
        if (minx > maxx)
        {
            sint32 t = minx;
            minx = maxx;
            maxx = t;
        }
        if (minz > maxz)
        {
            sint32 t = minz;
            minz = maxz;
            maxz = t;
        }
        for (i = 0; i < 4; ++i)
        {
            px[i] = polygon->corners[i].x;
            pz[i] = polygon->corners[i].z;
            left &= px[i] < minx;
            right &= px[i] > maxx;
            below &= pz[i] < minz;
            above &= pz[i] > maxz;
        }
        if (!(left || right || below || above))
        {
            uint32 edge, contribution;
            edge = intersect_edge(sx, sz, &point, px[0], pz[0], px[1], pz[1], &n, x_slope, z_slope);
            touched |= edge;
            contribution = intersect_edge(sx, sz, &point, px[1], pz[1], px[2], pz[2], &n, x_slope, z_slope) * 4;
            touched |= contribution;
            if ((uint16)contribution)
            {
                contribution = ((sint16)contribution);
                if ((uint16)edge)
                {
                    sum += contribution;
                    continue;
                }
                edge = contribution;
            }
            contribution = intersect_edge(sx, sz, &point, px[2], pz[2], px[3], pz[3], &n, x_slope, z_slope) * 16;
            touched |= contribution;
            if ((uint16)contribution)
            {
                contribution = ((sint16)contribution);
                if ((uint16)edge)
                {
                    sum += contribution;
                    continue;
                }
                edge = contribution;
            }
            contribution = ((sint16)(intersect_edge(sx, sz, &point, px[3], pz[3], px[0], pz[0], &n, x_slope, z_slope) << 6));
            touched |= contribution;
            if ((uint16)contribution)
                contribution = contribution == 256 ? 1 : contribution & 0xFFFD;
            else
                contribution = edge;
            sum += contribution;
        }
    } while (!(tag & 0x8000));
    if (touched)
    {
        ray_start->ux = n.x;
        ray_start->uz = n.z;
    }
    if (!(uint16)sum)
        return 0;
    ray_end->ux = point.x + bx;
    ray_end->uz = point.z + bz;
    return 1;
}

uint32 clip_seg_to_map(WORLD_VECTOR *start, WORLD_VECTOR *end)
{
    FUNCTION_MARKER(0x8002F3FC, "1.EXE");
    uint32 avg = (sint32)(start->uy + end->uy) >> 1;
    uint32 cells[4], xs[4], zs[4];
    uint32 idx, wall_list;
    xs[0] = xs[2] = start->ux;
    xs[1] = xs[3] = end->ux;
    zs[0] = zs[3] = start->uz;
    zs[1] = zs[2] = end->uz;
    for (idx = 0; idx < 4; ++idx)
    {
        cells[idx] = ((sint32)xs[idx] >> 12) + 80 * ((sint32)zs[idx] >> 12);
        wall_list = select_terrain_band(first_terrain_band(cells[idx]), 0 - avg)->walls;
        if (idx == 1 && (wall_list == 0xFFFF || cells[1] == cells[0]) || idx == 2 && (wall_list == 0xFFFF || cells[2] == cells[0] || cells[2] == cells[1]) || idx == 3 && wall_list == 0xFFFF)
            return 0;
        if (wall_list == 0xFFFF)
            continue;
        if (clip_against_walls(start, end, avg, wall_list, xs[idx] & 0xFFFFF000, zs[idx] & 0xFFFFF000))
            return 1;
    }
    return 0;
}

uint32 seg_clear_path(WORLD_VECTOR *start, WORLD_VECTOR *end, uint16 update)
{
    FUNCTION_MARKER(0x8002EAE4, "1.EXE");
    sint32 dx = end->ux - start->ux;
    uint32 dy = end->uy - start->uy;
    sint32 dz = end->uz - start->uz;
    if (!dx && !dz)
        return 0;
    sint32 ax = dx < 0 ? (sint32)(0u - dx) : dx;
    sint32 az = dz < 0 ? (sint32)(0u - dz) : dz;
    uint32 axis = az < ax ? 0 : 2;
    sint32 extent = axis ? az : ax;
    if (!extent)
        return 0;
    uint32 sx = axis ? (sint32)((uint32)dx << 11) / extent : (dx < 0 ? -2048 : 2048);
    uint32 sy = (sint32)(dy << 11) / extent;
    uint32 sz = axis ? (dz < 0 ? -2048 : 2048) : (sint32)((uint32)dz << 11) / extent;
    WORLD_VECTOR point = *start;
    WORLD_VECTOR next;
    for (;;)
    {
        sint32 delta = point.axis[axis] - end->axis[axis];
        if (delta < 0)
            delta = 0u - delta;
        if (delta < 2049)
        {
            next = *end;
            if (!(uint16)clip_seg_to_map(&point, &next))
                return 1;
            break;
        }
        next.ux = point.ux + sx;
        next.uy = point.uy + sy;
        next.uz = point.uz + sz;
        if ((uint16)clip_seg_to_map(&point, &next))
            break;
        point = next;
    }
    if (update)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            start->axis[i] = point.axis[i];
            end->axis[i] = next.axis[i];
        }
    }
    return 0;
}
