#include <stdlib.h>

#include "psx.h"
#include "guidance.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"

static sint64 divide_height(sint64 numerator, sint32 denominator)
{
    if (!denominator)
        abort();
    uint64 quotient = (numerator < 0 ? 0 - (uint64)numerator : (uint64)numerator) / (uint64)(denominator < 0 ? (0 - (uint32)denominator) : (uint32)denominator);
    if (numerator < 0 != denominator < 0)
        quotient = 0 - quotient;
    return quotient;
}

static uint32 advance_height(HEIGHT_CURVE *curve, uint32 step)
{
    FUNCTION_MARKER(0x8006B198, "1.EXE");
    if ((sint32)curve->remaining <= 0)
        curve->rate = (sint32)curve->rate / 2;
    else
    {
        sint64 t = (sint32)step < (sint32)curve->remaining ? ((sint64)(sint32)(step << 10) / (sint64)(sint32)curve->remaining) : 1024;
        uint32 elapsed = (sint32)step < (sint32)curve->remaining ? step : curve->remaining;
        sint32 delta = curve->goal - curve->height;
        sint64 product = (sint64)(sint32)curve->remaining * (sint32)curve->rate, height_step;
        // keep signed factors and arithmetic shifts across wrapped 64-bit products
        height_step = (sint64)((uint64)((sint64)((uint64)(1024 - 2 * t) * (uint64)delta) >> 10) + (uint64)((sint64)((uint64)product * (uint64)(t - 1024)) >> 10));
        height_step = (sint64)((uint64)height_step * (uint64)(t - 1024));
        height_step = (height_step >> 10) + delta;
        height_step *= (uint64)t;
        height_step >>= 10;
        curve->rate = (uint32)divide_height(height_step, elapsed);
        uint32 next_pos = curve->height + (uint32)height_step;
        curve->remaining -= elapsed;
        curve->height = next_pos;
    }
    return (sint32)(curve->height + 512) >> 10;
}

void start_altitude_change(ACTOR *object, uint32 height)
{
    FUNCTION_MARKER(0x8004E4F4, "1.EXE");
    uint32 start_height = object->draw.pos.uy << 10;
    object->altitude.height = start_height;
    height <<= 10;
    object->altitude.rate = 0;
    object->altitude.dir = 0;
    object->altitude.goal = height;
    height = (sint32)(height - start_height + 0x200) >> 10;
    if ((sint32)height < 0)
        height = 0 - height;
    object->altitude.remaining = height << 2;
}

void adjust_altitude(ACTOR *object, uint32 ground, uint32 offset, uint32 enabled)
{
    FUNCTION_MARKER(0x8004E53C, "1.EXE");
    uint32 desired = (ground + offset) << 10;
    sint32 amount, distance, factor;
    if (object->altitude.goal != desired)
    {
        amount = (sint32)(desired - object->altitude.height + 512) >> 10;
        object->altitude.goal = desired;
        if (amount < 0)
            amount = -amount;
        object->altitude.remaining = amount * (enabled ? 4 : 2u);
    }
    distance = vector_len(object->speed_x, object->speed_z);
    if ((sint32)object->altitude.remaining > 0)
    {
        if (distance < 2048 && enabled)
            factor = (sint32)object->altitude.remaining >= 1360 ? 16 : 15 * (sint32)object->altitude.remaining / 1360 + 1;
        else
        {
            if (enabled)
                return;
            factor = distance >= 10240 ? 32 : (sint32)((uint32)distance << 4) / 10240 + 16;
        }
        object->draw.pos.uy = advance_height(&object->altitude, (sint32)((frame_ticks << 6) * factor + 32) >> 6);
    }
    return;
}

static void scan_missile_terrain(ACTOR *object, uint32 travel)
{
    FUNCTION_MARKER(0x8006A948, "1.EXE");
    WORLD_VECTOR probe;

    sint32 lookahead = travel * 10;
    sint32 offset = (uint32)object->missile.clearance << 10;
    sint32 terrain;
    uint32 saved_y = object->draw.pos.y;
    sint32 candidate;
    sint32 difference;
    SHORT_POINT probe_offset = {0};
    terrain = 0 - terrain_height(&object->draw.pos, NULL, NULL, NULL) * 1024;
    object->draw.pos.uy = saved_y - 1360;
    if ((sint32)object->altitude.height >= (sint32)(0 - terrain_height(&object->draw.pos, NULL, NULL, NULL) * 1024) && lookahead >= 401)
        lookahead = 400;
    if (object->altitude.lookahead + 100 < lookahead)
        lookahead = object->altitude.lookahead + 100;
    if (lookahead < (sint32)travel)
        lookahead = travel;
    if (lookahead < 400)
        lookahead = 400;
    object->draw.pos.uy = saved_y;
    probe_offset.z = (sint16)(0u - lookahead);
    transform_short_point(&object->draw.rot, &object->draw.pos, &probe_offset, &probe);
    probe.uy = (sint32)(object->altitude.goal + 512) >> 10;
    candidate = offset - (terrain_height(&probe, NULL, NULL, NULL) << 10);
    difference = candidate - object->altitude.goal;
    if (candidate == offset)
    {
        if (!((sint32)travel < (sint32)object->altitude.remaining))
            object->altitude.remaining = lookahead;
    }
    else if (candidate < (sint32)object->altitude.goal && (difference >= 0 ? difference < (sint32)((uint32)lookahead << 10) : (sint32)(object->altitude.goal - candidate) < (sint32)((uint32)lookahead << 10)))
    {
        object->altitude.goal = candidate;
        object->altitude.dir = 1;
        object->altitude.remaining = (sint32)(lookahead * 4u) / 5;
    }
    else if ((sint32)object->altitude.goal < candidate && (object->altitude.dir < 0 || (sint32)object->altitude.goal < (sint32)(terrain + (uint32)offset)))
    {
        object->altitude.remaining = (sint32)(lookahead * 3u) / 2;
        object->altitude.goal = candidate;
        object->altitude.dir = -1;
    }
    else
    {
        if (!((sint32)travel < (sint32)object->altitude.remaining))
        {
            object->altitude.remaining = lookahead;
            object->altitude.dir = 0;
        }
        else
        {
            if ((sint32)object->altitude.height < (sint32)(object->altitude.goal - offset))
            {
                object->altitude.remaining = (sint32)(lookahead * 3u) / 2;
            }
        }
    }
    object->altitude.lookahead = (uint16)lookahead;
}

static void scan_target_terrain(ACTOR *object, uint32 travel)
{
    FUNCTION_MARKER(0x8006ABE8, "1.EXE");
    WORLD_VECTOR probe;
    ACTOR *target;
    sint32 offset = (uint32)object->missile.clearance << 10;
    sint32 lookahead = travel * 10;
    sint32 maximum;
    uint32 saved_y;
    sint32 candidate;
    sint32 ground;
    sint32 cur;
    sint32 difference;
    SHORT_POINT vector = {0};
    target = object->missile.target;
    maximum = vector_len(target->draw.pos.ux - object->draw.pos.ux, target->draw.pos.uz - object->draw.pos.uz) * 2 / 3;
    saved_y = object->draw.pos.y;
    object->draw.pos.uy = saved_y - 1360;
    uint32 terrain = terrain_height(&object->draw.pos, NULL, NULL, NULL);
    if ((sint32)object->altitude.height >= (sint32)(0 - terrain * 1024))
        maximum = 400;
    sint32 prev_speed = object->altitude.lookahead + 100;
    if (prev_speed < lookahead)
        lookahead = prev_speed;
    if (lookahead < (sint32)travel)
        lookahead = travel;
    if (lookahead < 400)
        lookahead = 400;
    if (maximum < lookahead)
        lookahead = maximum;
    object->draw.pos.uy = saved_y;
    vector.z = (sint16)(0u - lookahead);
    transform_short_point(&object->draw.rot, &object->draw.pos, &vector, &probe);
    cur = (sint32)(object->altitude.goal + 512) >> 10;
    if (object->missile.target->draw.pos.y < cur)
        cur = object->missile.target->draw.pos.y;
    probe.uy = cur;
    candidate = offset - (terrain_height(&probe, NULL, NULL, NULL) << 10);
    ground = offset - (terrain_height(&object->draw.pos, NULL, NULL, NULL) << 10);
    cur = object->missile.target->draw.pos.uy << 10;
    if (cur < candidate)
        candidate = cur + 10u;
    cur = object->altitude.goal;
    if (candidate == offset)
        object->altitude.remaining = lookahead;
    else if (candidate < cur)
    {
        object->altitude.goal = candidate;
        object->altitude.dir = 1;
        object->altitude.remaining = (sint32)(lookahead * 4u) / 5;
    }
    else if (cur < candidate && (object->altitude.dir < 0 || cur < ground))
    {
        object->altitude.goal = candidate;
        object->altitude.dir = -1;
        object->altitude.remaining = (sint32)(lookahead * 4u) / 5;
    }
    else if ((sint32)travel >= (sint32)object->altitude.remaining)
    {
        object->altitude.remaining = lookahead;
        object->altitude.dir = 0;
    }
    else if ((sint32)object->altitude.height < (sint32)(object->altitude.goal - offset))
        object->altitude.remaining = (sint32)(lookahead * 3u) / 2;
    difference = object->altitude.goal - object->altitude.height;
    if (difference < 0)
        difference = 0u - difference;
    maximum = (sint32)(difference * 2u + 512) >> 10;
    if ((sint32)object->altitude.remaining < maximum)
        object->altitude.remaining = maximum;
    object->altitude.lookahead = (uint16)lookahead;
}

void set_free_flight(ACTOR *object)
{
    FUNCTION_MARKER(0x8006AF08, "1.EXE");
    WORLD_VECTOR probe = {0, 0 - 100u, 0 - 250u};
    uint32 cur, target;
    transform_local_point(&object->draw.rot, &object->draw.pos, &probe);
    cur = object->draw.pos.uy << 10;
    target = probe.uy << 10;
    object->altitude.remaining = 200;
    object->altitude.height = cur;
    object->altitude.goal = target;
    object->altitude.rate = (sint32)(target - cur) / 200;
    object->altitude.lookahead = (uint16)object->altitude.remaining;
    object->altitude.dir = (sint32)object->altitude.goal < (sint32)object->altitude.height ? 1 : object->altitude.goal == object->altitude.height ? 0 : -1;
}

void set_target_flight(ACTOR *object)
{
    FUNCTION_MARKER(0x8006AFF4, "1.EXE");
    WORLD_VECTOR probe = {0, 0, 0 - 250u};
    ACTOR *target;
    uint32 target_y;
    uint32 rise;
    sint32 local_rise;
    sint32 span, difference, target_slope, local_slope;
    transform_local_point(&object->draw.rot, &object->draw.pos, &probe);
    target = object->missile.target;
    span = (sint32)(vector_len(target->draw.pos.ux - object->draw.pos.ux, target->draw.pos.uz - object->draw.pos.uz) * 2) / 3;
    target_y = target->draw.pos.uy;
    difference = target_y - object->draw.pos.uy;
    if (difference < 0)
        difference = object->draw.pos.uy - target_y;
    if (span < (sint32)(difference * 2u))
        span = difference * 2u;
    local_rise = (probe.uy - object->draw.pos.uy) << 10;
    rise = (target_y - object->draw.pos.uy) << 10;
    if (!span)
        xport_mips_break(7);
    if (span == -1 && rise == 0x80000000)
        xport_mips_break(6);
    target_slope = (sint32)rise / span;
    local_slope = local_rise / 200;
    if (local_slope < target_slope)
    {
        object->altitude.goal = probe.uy << 10;
        object->altitude.remaining = 200;
        object->altitude.rate = local_slope;
    }
    else
    {
        object->altitude.goal = target_y << 10;
        object->altitude.remaining = span;
        object->altitude.rate = target_slope;
    }
    object->altitude.height = object->draw.pos.uy << 10;
    object->altitude.lookahead = (uint16)object->altitude.remaining;
    object->altitude.dir = (sint32)object->altitude.goal < (sint32)object->altitude.height ? 1 : object->altitude.goal == object->altitude.height ? 0 : -1;
}

// original lookup at 0x800132E4 in 1.EXE
static const sint16 guidance_angles[512] = {
    0,   1,   2,   3,   5,   6,   7,   8,   10,  11,  12,  14,  15,  16,  17,  19,  20,  21,  22,  24,  25,  26,  28,  29,  30,  31,  33,  34,  35,  36,  38,  39,  40,  42,  43,  44,  45,  47,  48,  49,  50,  52,  53,  54,  56,  57,  58,  59,  61,  62,  63,  65,  66,  67,  68,  70,  71,  72,  74,  75,  76,  77,  79,  80,  81,  82,  84,  85,  86,  88,  89,  90,  91,  93,  94,  95,  97,  98,  99,  100, 102, 103, 104, 106, 107, 108, 110, 111, 112, 113, 115, 116, 117, 119, 120, 121, 122, 124, 125, 126, 128, 129, 130, 132, 133, 134, 135, 137, 138, 139, 141, 142, 143, 145, 146, 147, 148, 150, 151, 152, 154, 155, 156, 158, 159, 160, 162, 163, 164, 166, 167, 168, 169, 171, 172, 173, 175, 176, 177, 179, 180, 181, 183, 184, 185, 187, 188, 189, 191, 192, 193, 195, 196, 197, 199, 200, 201, 203, 204, 205, 207, 208, 209, 211, 212, 213, 215, 216, 217, 219, 220,
    221, 223, 224, 226, 227, 228, 230, 231, 232, 234, 235, 236, 238, 239, 241, 242, 243, 245, 246, 247, 249, 250, 251, 253, 254, 256, 257, 258, 260, 261, 262, 264, 265, 267, 268, 269, 271, 272, 274, 275, 276, 278, 279, 281, 282, 283, 285, 286, 288, 289, 290, 292, 293, 295, 296, 298, 299, 300, 302, 303, 305, 306, 307, 309, 310, 312, 313, 315, 316, 318, 319, 320, 322, 323, 325, 326, 328, 329, 331, 332, 334, 335, 336, 338, 339, 341, 342, 344, 345, 347, 348, 350, 351, 353, 354, 356, 357, 359, 360, 362, 363, 365, 366, 368, 369, 371, 372, 374, 375, 377, 378, 380, 381, 383, 384, 386, 387, 389, 390, 392, 394, 395, 397, 398, 400, 401, 403, 404, 406, 408, 409, 411, 412, 414, 416, 417, 419, 420, 422, 423, 425, 427, 428, 430, 432, 433, 435, 436, 438, 440, 441, 443, 445, 446, 448, 449, 451, 453, 454, 456, 458, 459, 461, 463, 464, 466, 468, 470, 471, 473, 475,
    476, 478, 480, 481, 483, 485, 487, 488, 490, 492, 494, 495, 497, 499, 501, 502, 504, 506, 508, 510, 511, 513, 515, 517, 519, 520, 522, 524, 526, 528, 530, 532, 533, 535, 537, 539, 541, 543, 545, 547, 549, 550, 552, 554, 556, 558, 560, 562, 564, 566, 568, 570, 572, 574, 576, 578, 580, 582, 584, 586, 588, 590, 592, 594, 596, 599, 601, 603, 605, 607, 609, 611, 613, 616, 618, 620, 622, 624, 627, 629, 631, 633, 636, 638, 640, 642, 645, 647, 649, 652, 654, 657, 659, 661, 664, 666, 669, 671, 674, 676, 679, 681, 684, 686, 689, 691, 694, 697, 699, 702, 705, 707, 710, 713, 716, 719, 721, 724, 727, 730, 733, 736, 739, 742, 745, 748, 751, 754, 758, 761, 764, 767, 771, 774, 778, 781, 785, 788, 792, 795, 799, 803, 807, 811, 815, 819, 823, 827, 832, 836, 841, 845, 850, 855, 860, 865, 871, 876, 882, 888, 894, 901, 908, 916, 924, 932, 942, 953, 966, 983,
};

static sint32 guided_missile_div(sint32 numerator, sint32 denominator)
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

void fly_unguided(ACTOR *object, uint32 maximum, uint32 force)
{
    FUNCTION_MARKER(0x8006BA1C, "1.EXE");
    sint32 wiggle = 0;
    sint32 angle;
    sint32 xforce;
    sint32 zforce;
    uint32 tick;
    uint32 x;
    uint32 z;
    sint32 len;
    sint32 factor;
    uint32 dx;
    uint32 dz;
    sint32 movement;
    if (object->missile.age >= 11)
        wiggle = (sint32)(((uint32)game_sine[80 * object->missile.age - 800 & 4095] << 7) + 2048) >> 12;
    angle = wiggle + object->missile.heading & 4095;
    xforce = (sint32)(force * game_sine[angle] + 2048) >> 12;
    zforce = (sint32)(force * game_cosine[angle] + 2048) >> 12;
    tick = frame_ticks << 6;
    x = ((sint32)(tick * xforce + 32) >> 6) + object->missile.vel.ux;
    z = ((sint32)(tick * zforce + 32) >> 6) + object->missile.vel.uz;
    len = vector_len(x, z);
    if ((sint32)maximum < len && (sint32)maximum > 0)
    {
        factor = guided_missile_div(maximum << 10, len);
        x = (sint32)(factor * x + 512) >> 10;
        z = (sint32)(factor * z + 512) >> 10;
    }
    tick = frame_ticks << 6;
    dx = (sint32)((uint32)((sint32)(tick * (x + object->missile.vel.ux + xforce) + 32) >> 6) + 1024) >> 11;
    dz = (sint32)((uint32)((sint32)(tick * (z + object->missile.vel.uz + zforce) + 32) >> 6) + 1024) >> 11;
    object->draw.pos.ux += dx;
    object->draw.pos.uz += dz;
    movement = vector_len(dx, dz);
    if (movement < 30)
        movement = 30;
    scan_missile_terrain(object, movement);
    object->draw.pos.uy = advance_height(&object->altitude, movement);
    object->missile.vel.uy = 0;
    object->missile.pitch = vector_bearing(object->altitude.rate, 1024);
    object->missile.vel.ux = x;
    object->missile.vel.uz = z;
}

void guide_projectile(ACTOR *object, const WORLD_VECTOR *target_pos, uint32 speed_limit, uint32 thrust)
{
    FUNCTION_MARKER(0x8006B410, "1.EXE");

    uint32 old_x = object->missile.vel.ux, old_z = object->missile.vel.uz;
    uint32 target_x = target_pos->ux, ox = object->draw.pos.ux;
    uint32 target_z = target_pos->uz, oz = object->draw.pos.uz;
    uint32 dx = target_x - ox, dz = target_z - oz;
    uint32 speed = vector_len(old_x, old_z), bearing = vector_bearing(dx, dz);
    uint32 correction = 0, heading, acceleration_x, acceleration_z, vel_x, vel_z;
    uint32 distance, displacement_x, displacement_z, dt;
    old_x = object->missile.vel.ux;
    old_z = object->missile.vel.uz;
    sint32 difference = vector_bearing(old_x, old_z) - bearing & 4095;
    sint32 limit;
    if (difference >= 2049)
        difference -= 4096;
    object->missile.heading -= ((sint16)bearing);
    if ((sint32)speed >= 10240 && (difference < 0 ? -difference : difference) < 1025)
    {
        sint32 lateral = (sint32)(speed * game_sine[((uint32)(307 * difference) + 512) >> 10 & 4095] + 2048) >> 12;
        sint32 required = guided_missile_div(0 - ((uint32)lateral << 1), frame_ticks + 1);
        if ((required < 0 ? (sint32)(0 - (uint32)required) : required) >= (sint32)thrust)
            correction = lateral < 0 ? 1024 : (uint32)-1024;
        else if (thrust)
        {
            uint32 numerator = (uint32)required << 9;
            if (required <= 0)
                numerator = 0 - numerator;
            sint32 pos = guided_missile_div(numerator, thrust);
            XASSERT((uint32)pos < 512);
            correction = guidance_angles[pos];
            if (required <= 0)
                correction = 0 - correction;
        }
    }
    difference = correction - (uint16)object->missile.heading & 4095;
    if (difference >= 2049)
        difference -= 4096;
    if (((sint32)dx < 0 ? (sint32)(0 - dx) : (sint32)dx) < 2720 && ((sint32)dz < 0 ? (sint32)(0 - dz) : (sint32)dz) < 2720)
    {
        uint32 product = 61 * frame_ticks;
        limit = (sint16)((product + (product >> 31)) >> 1);
    }
    else
    {
        if (object->missile.age <= 0)
            limit = (sint16)frame_ticks;
        else if (object->missile.age >= 20)
            limit = (sint16)(60 * frame_ticks);
        else
            limit = (sint16)(((uint32)(sint16)((59 * (uint32)((object->missile.age << 10) / 20) + 1) * frame_ticks) + 512) >> 10);
    }
    if (limit < (difference < 0 ? -difference : difference))
        heading = difference >= 0 ? object->missile.heading + limit : object->missile.heading - limit;
    else
        heading = ((sint16)correction);
    object->missile.heading = heading;
    heading = ((sint16)bearing) + object->missile.heading;
    object->missile.heading = heading;
    heading &= 4095;
    acceleration_x = (sint32)(thrust * game_sine[heading] + 2048) >> 12;
    acceleration_z = (sint32)(thrust * game_cosine[heading] + 2048) >> 12;
    vel_x = acceleration_x * frame_ticks + object->missile.vel.ux;
    vel_z = acceleration_z * frame_ticks + object->missile.vel.uz;
    distance = vector_len(vel_x, vel_z);
    if ((sint32)speed_limit < (sint32)distance && (sint32)distance >= 17)
    {
        sint32 scale = guided_missile_div(speed_limit << 10, distance);
        if (scale < 0)
            scale = 0 - (uint32)scale;
        uint32 product_x = scale * vel_x, product_z = scale * vel_z;
        dt = frame_ticks;
        uint32 next_x = (sint32)(product_x + 512) >> 10;
        acceleration_x = guided_missile_div(next_x - vel_x, dt);
        vel_x = next_x;
        uint32 next_z = (sint32)(product_z + 512) >> 10;
        acceleration_z = guided_missile_div(next_z - vel_z, dt);
        vel_z = next_z;
    }
    old_x = object->missile.vel.ux;
    dt = frame_ticks;
    old_z = object->missile.vel.uz;
    object->missile.vel.ux = vel_x;
    object->missile.vel.uy = 0;
    object->missile.vel.uz = vel_z;
    displacement_x = (sint32)((vel_x + old_x + acceleration_x) * dt + 1024) >> 11;
    object->draw.pos.ux += displacement_x;
    displacement_z = (sint32)((vel_z + old_z + acceleration_z) * dt + 1024) >> 11;
    object->draw.pos.uz += displacement_z;
    distance = vector_len(displacement_x, displacement_z);
    if ((sint32)distance < 30)
        distance = 30;
    scan_target_terrain(object, distance);
    object->draw.pos.uy = advance_height(&object->altitude, distance);
    object->missile.vel.uy = 0;
    object->missile.pitch = vector_bearing(object->altitude.rate, 1024);
}
