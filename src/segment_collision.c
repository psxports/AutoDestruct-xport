#include "segment_collision.h"
#include "game_trig.h"
#include "map_objects.h"
#include "psx.h"
#include <stdlib.h>

typedef struct
{
    uint32 x, z;
} SEGMENT_POINT;

static sint32 wall_slope(uint32 numerator, uint32 denominator)
{
    if (!denominator || (denominator == 0xFFFFFFFFu && numerator == 0x80000000u))
        abort();
    return (sint32)numerator / (sint32)denominator;
}

static sint32 segment_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
    {
        xport_mips_break(7);
        return 0;
    }
    if (denominator == -1 && numerator == (sint32)0x80000000)
    {
        xport_mips_break(6);
        return 0;
    }
    return numerator / denominator;
}

static uint32 intersect_edge(uint32 ua, uint32 ub, SEGMENT_POINT *point, uint32 uc, uint32 ud, uint32 ue, uint32 uf, SEGMENT_POINT *normal, uint32 us, uint32 ut)
{
    FUNCTION_MARKER(0x8002F7E0u, "1.EXE");
    sint32 a = (sint32)ua, b = (sint32)ub, c = (sint32)uc, d = (sint32)ud, e = (sint32)ue, f = (sint32)uf, s = (sint32)us;
    sint32 px = (sint32)point->x, pz = (sint32)point->z, x, z = b, k, q, m, n, sx = -2, sz = -2, lo, hi, za, zb, length, distance, third;
    uint32 result = 4, angle;
    if (a == px && (c == e || b == pz))
        return 0;
    if ((b == pz || c == e) && d == f)
        return 0;
    if (e == c)
    {
        x = e;
        if (b != pz)
            z = (sint32)(ub + (uint32)((sint32)(us * (ua - ue)) >> 10));
    }
    else
    {
        x = a;
        if (f == d)
        {
            z = f;
            if (px != a)
                x = (sint32)(ua + (uint32)((sint32)((uf - ub) * ut) >> 10));
        }
        else if (px == a)
            z = (sint32)(ud + (uint32)segment_divide((sint32)((ud - uf) * (uc - ua)), (sint32)(ue - uc)));
        else if (pz == b)
            x = (sint32)(uc + (uint32)segment_divide((sint32)((ub - ud) * (ue - uc)), (sint32)(uf - ud)));
        else
        {
            k = segment_divide((sint32)((ud - uf) << 10), (sint32)(ue - uc));
            if (s == k)
                return 0;
            q = segment_divide((sint32)((((ub - ud) << 10) + us * ua - (uint32)k * uc) << 4), (sint32)(us - (uint32)k));
            m = s < 0 ? (sint32)(0 - us) : s;
            n = k < 0 ? (sint32)(0 - (uint32)k) : k;
            z = n >= m ? (sint32)(ub + (uint32)((sint32)(us * ((ua << 4) - (uint32)q)) >> 14)) : (sint32)(ud + (uint32)((sint32)((uint32)k * ((uc << 4) - (uint32)q)) >> 14));
            x = q >> 4;
        }
    }
    if (px < a)
    {
        sx = 2;
        lo = px;
        hi = a;
    }
    else
    {
        lo = a;
        hi = px;
    }
    if (pz < b)
    {
        sz = 2;
        za = pz;
        zb = b;
    }
    else
    {
        za = b;
        zb = pz;
    }
    if (x < lo || x > hi || z < za || z > zb || x < (c < e ? c : e) || x > (c < e ? e : c) || z < (d < f ? d : f) || z > (d < f ? f : d))
        return 0;
    length = (sint32)((ue - uc) * (ue - uc) + (uf - ud) * (uf - ud));
    third = length / 3;
    distance = (sint32)(((uint32)x - uc) * ((uint32)x - uc) + ((uint32)z - ud) * ((uint32)z - ud));
    if (distance <= third)
        result = 1;
    else if (distance < (sint32)((uint32)third << 1))
        result = 2;
    point->x = (uint32)x + (uint32)sx;
    point->z = (uint32)z + (uint32)sz;
    if (e == c)
    {
        normal->x = (uint32)(((sint32)(uf - ud) >> 31) | 1) << 16;
        normal->z = 0;
    }
    else if (f == d)
    {
        normal->x = 0;
        normal->z = (uint32)(((sint32)(uc - ue) >> 31) | 1) << 16;
    }
    else
    {
        angle = vector_bearing(ue - uc, uf - ud) & 4095u;
        normal->x = (uint32)(16 * game_cosine[angle]);
        angle = vector_bearing(ue - uc, uf - ud) & 4095u;
        normal->z = (uint32)(-16 * game_sine[angle]);
    }
    return result;
}

uint32 clip_segment_to_quad(uint32 *start, uint32 *end, const SHORT_POINT *corners)
{
    FUNCTION_MARKER(0x8002A38Cu, "1.EXE");
    uint32 x = start[0], z = start[2], tx = end[0], tz = end[2], x_slope = 0u, z_slope = 0u;
    SEGMENT_POINT normal = {0};
    SEGMENT_POINT point = {tx, tz};
    uint32 result = 0u, i;
    if (tx != x)
        x_slope = (uint32)((sint64)(sint32)((z - tz) << 10) / (sint32)(tx - x));
    if (tz != z)
        z_slope = (uint32)((sint64)(sint32)((tx - x) << 10) / (sint32)(tz - z));
    for (i = 0; i < 4u; ++i)
    {
        uint32 next = (i + 1u) & 3u;
        uint32 hit = intersect_edge(x, z, &point, (uint32)corners[i].x, (uint32)corners[i].z, (uint32)corners[next].x, (uint32)corners[next].z, &normal, x_slope, z_slope);
        if (hit)
        {
            end[0] = point.x;
            end[2] = point.z;
        }
        if (i == 0u || (hit << 16))
        {
            if (i == 0u)
                result = hit;
            else
                result = hit << (i * 3u);
        }
    }
    result = (uint32)(sint32)(sint16)result;
    if (result)
    {
        start[0] = normal.x;
        start[2] = normal.z;
    }
    return result;
}

static uint32 clip_against_walls(uint32 *first, uint32 *second, uint32 average, uint32 index, uint32 bx, uint32 bz)
{
    FUNCTION_MARKER(0x8002EDDCu, "1.EXE");
    uint32 sx = first[0] - bx, sz = first[2] - bz;
    uint32 ex = second[0] - bx, ez = second[2] - bz, sum = 0u, tag;
    uint32 x_slope = ex != sx ? (uint32)wall_slope((sz - ez) << 10, ex - sx) : 0u;
    uint32 z_slope = ez != sz ? (uint32)wall_slope((ex - sx) << 10, ez - sz) : 0u;
    SEGMENT_POINT point = {ex, ez};
    SEGMENT_POINT normal = {0};
    uint32 touched = 0;
    do
    {
        uint32 y = 0u - average, i;
        sint32 px[4], pz[4], minx = (sint32)sx, maxx = (sint32)point.x;
        sint32 minz = (sint32)sz, maxz = (sint32)point.z;
        uint32 left = 1u, right = 1u, below = 1u, above = 1u;
        tag = map_objects.wall_lists[index++];
        const TERRAIN_WALL *polygon = &map_objects.walls[tag & 0x7FFFu];
        if ((sint32)y >= (sint32)polygon->top || (sint32)y <= (sint32)polygon->bottom)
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
        for (i = 0; i < 4u; ++i)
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
            edge = intersect_edge(sx, sz, &point, (uint32)px[0], (uint32)pz[0], (uint32)px[1], (uint32)pz[1], &normal, x_slope, z_slope);
            touched |= edge;
            contribution = intersect_edge(sx, sz, &point, (uint32)px[1], (uint32)pz[1], (uint32)px[2], (uint32)pz[2], &normal, x_slope, z_slope) * 4u;
            touched |= contribution;
            if ((uint16)contribution)
            {
                contribution = (uint32)(sint32)(sint16)contribution;
                if ((uint16)edge)
                {
                    sum += contribution;
                    continue;
                }
                edge = contribution;
            }
            contribution = intersect_edge(sx, sz, &point, (uint32)px[2], (uint32)pz[2], (uint32)px[3], (uint32)pz[3], &normal, x_slope, z_slope) * 16u;
            touched |= contribution;
            if ((uint16)contribution)
            {
                contribution = (uint32)(sint32)(sint16)contribution;
                if ((uint16)edge)
                {
                    sum += contribution;
                    continue;
                }
                edge = contribution;
            }
            contribution = (uint32)(sint32)(sint16)(intersect_edge(sx, sz, &point, (uint32)px[3], (uint32)pz[3], (uint32)px[0], (uint32)pz[0], &normal, x_slope, z_slope) << 6);
            touched |= contribution;
            if ((uint16)contribution)
                contribution = contribution == 256u ? 1u : contribution & 0xFFFDu;
            else
                contribution = edge;
            sum += contribution;
        }
    } while (!(tag & 0x8000u));
    if (touched)
    {
        first[0] = normal.x;
        first[2] = normal.z;
    }
    if (!(uint16)sum)
        return 0u;
    second[0] = point.x + bx;
    second[2] = point.z + bz;
    return 1u;
}

uint32 clip_segment_to_map(uint32 *start, uint32 *end)
{
    FUNCTION_MARKER(0x8002F3FCu, "1.EXE");
    uint32 average = (uint32)((sint32)(start[1] + end[1]) >> 1);
    uint32 cells[4], xs[4], zs[4];
    uint32 index, value;
    xs[0] = xs[2] = start[0];
    xs[1] = xs[3] = end[0];
    zs[0] = zs[3] = start[2];
    zs[1] = zs[2] = end[2];
    for (index = 0; index < 4u; ++index)
    {
        cells[index] = (uint32)((sint32)xs[index] >> 12) + 80u * (uint32)((sint32)zs[index] >> 12);
        value = select_terrain_band(first_terrain_band(cells[index]), 0u - average)->walls;
        if (index == 1u && (value == 0xFFFFu || cells[1] == cells[0]))
            return 0u;
        if (index == 2u && (value == 0xFFFFu || cells[2] == cells[0] || cells[2] == cells[1]))
            return 0u;
        if (index == 3u && value == 0xFFFFu)
            return 0u;
        if (value == 0xFFFFu)
            continue;
        if (clip_against_walls(start, end, average, value, xs[index] & 0xFFFFF000u, zs[index] & 0xFFFFF000u))
            return 1u;
    }
    return 0u;
}


uint32 segment_clear_path(uint32 *start, uint32 *end, uint16 update)
{
    FUNCTION_MARKER(0x8002EAE4u, "1.EXE");
    sint32 dx = (sint32)(end[0] - start[0]);
    sint32 dy = (sint32)(end[1] - start[1]);
    sint32 dz = (sint32)(end[2] - start[2]);
    if (!dx && !dz)
        return 0;
    sint32 ax = dx < 0 ? (sint32)(0u - (uint32)dx) : dx;
    sint32 az = dz < 0 ? (sint32)(0u - (uint32)dz) : dz;
    uint32 axis = az < ax ? 0 : 2;
    sint32 extent = axis ? az : ax;
    if (!extent)
        return 0;
    sint32 sx = axis ? (sint32)((uint32)dx << 11) / extent : (dx < 0 ? -2048 : 2048);
    sint32 sy = (sint32)((uint32)dy << 11) / extent;
    sint32 sz = axis ? (dz < 0 ? -2048 : 2048) : (sint32)((uint32)dz << 11) / extent;
    uint32 point[3] = {start[0], start[1], start[2]}, next[3];
    for (;;)
    {
        sint32 delta = (sint32)(point[axis] - end[axis]);
        if (delta < 0)
            delta = (sint32)(0u - (uint32)delta);
        if (delta < 2049)
        {
            for (uint32 i = 0; i < 3; ++i)
            {
                next[i] = end[i];
            }
            if (!(uint16)clip_segment_to_map(point, next))
                return 1;
            break;
        }
        next[0] = point[0] + (uint32)sx;
        next[1] = point[1] + (uint32)sy;
        next[2] = point[2] + (uint32)sz;
        if ((uint16)clip_segment_to_map(point, next))
            break;
        for (uint32 i = 0; i < 3; ++i)
        {
            point[i] = next[i];
        }
    }
    if (update)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            start[i] = point[i];
            end[i] = next[i];
        }
    }
    return 0;
}
