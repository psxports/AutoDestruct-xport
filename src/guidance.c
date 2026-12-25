#include "psx.h"
#include "guidance.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include <stdlib.h>

static sint64 divide_height(sint64 numerator, sint32 denominator)
{
    if (!denominator)
        abort();
    uint64 magnitude = numerator < 0 ? 0 - (uint64)numerator : (uint64)numerator;
    uint64 divisor = denominator < 0 ? (uint32)(0 - (uint32)denominator) : (uint32)denominator;
    uint64 quotient = magnitude / divisor;
    if ((numerator < 0) != (denominator < 0))
        quotient = 0 - quotient;
    return (sint64)quotient;
}

static uint32 advance_height(HEIGHT_CURVE *curve, uint32 step)
{
    FUNCTION_MARKER(0x8006B198u, "1.EXE");
    sint32 remaining = (sint32)curve->remaining;
    if (remaining <= 0)
        curve->rate = (uint32)((sint32)curve->rate / 2);
    else
    {
        sint64 t = (sint32)step < remaining ? ((sint64)(sint32)(step << 10) / (sint64)remaining) : 1024;
        uint32 elapsed = (sint32)step < remaining ? step : (uint32)remaining;
        sint32 delta = (sint32)(curve->goal - curve->height);
        sint64 product = (sint64)remaining * (sint32)curve->rate, value;
        // keep signed factors and arithmetic shifts across wrapped 64-bit products
        uint64 weighted = (uint64)product * (uint64)(t - 1024);
        uint64 linear = (uint64)(1024 - 2 * t) * (uint64)(sint64)delta;
        value = (sint64)((uint64)((sint64)linear >> 10) + (uint64)((sint64)weighted >> 10));
        value = (sint64)((uint64)value * (uint64)(t - 1024));
        value = (sint64)((uint64)(value >> 10) + (uint64)(sint64)delta);
        value = (sint64)((uint64)value * (uint64)t);
        value >>= 10;
        curve->rate = (uint32)divide_height(value, (sint32)elapsed);
        uint32 next_remaining = curve->remaining - elapsed;
        uint32 next_position = curve->height + (uint32)value;
        curve->remaining = next_remaining;
        curve->height = next_position;
    }
    return (uint32)((sint32)(curve->height + 512u) >> 10);
}

void start_altitude_change(ACTOR *object, uint32 height)
{
    FUNCTION_MARKER(0x8004E4F4u, "1.EXE");
    uint32 value = object->draw.position[1] << 10;
    object->altitude.height = value;
    uint32 result = object->altitude.height;
    height <<= 10;
    object->altitude.rate = 0u;
    object->altitude.direction = 0u;
    object->altitude.goal = height;
    height = (uint32)((sint32)(height - result + 0x200u) >> 10);
    if ((sint32)height < 0)
        height = 0u - height;
    object->altitude.remaining = height << 2;
}

void adjust_altitude(ACTOR *object, uint32 ground, uint32 offset, uint32 enabled)
{
    FUNCTION_MARKER(0x8004E53Cu, "1.EXE");
    uint32 desired = (ground + offset) << 10, result;
    sint32 amount, distance, rate, factor;
    if (object->altitude.goal != desired)
    {
        amount = (sint32)(desired - object->altitude.height + 512u) >> 10;
        object->altitude.goal = desired;
        if (amount < 0)
            amount = -amount;
        object->altitude.remaining = (uint32)amount * (enabled ? 4u : 2u);
    }
    result = vector_length(object->speed_x, object->speed_z);
    distance = (sint32)result;
    rate = (sint32)object->altitude.remaining;
    if (rate > 0)
    {
        if (distance < 2048 && enabled)
            factor = rate >= 1360 ? 16 : 15 * rate / 1360 + 1;
        else
        {
            if (enabled)
                return;
            factor = distance >= 10240 ? 32 : (sint32)((uint32)distance << 4) / 10240 + 16;
        }
        uint32 tick = (frame_ticks << 6);
        uint32 step = tick * (uint32)factor + 32;
        result = advance_height(&object->altitude, (uint32)((sint32)step >> 6));
        object->draw.position[1] = result;
    }
    return;
}

static void scan_missile_terrain(ACTOR *object, uint32 travel)
{
    FUNCTION_MARKER(0x8006A948u, "1.EXE");
    uint32 probe[3], result;

    sint32 speed = (sint32)(travel * 10u), offset = (sint32)((uint32)(sint32)(sint16)(uint16)object->missile.clearance << 10), terrain, savedY = (sint32)object->draw.position[1], candidate, current, difference;
    SHORT_POINT vector = {0};
    terrain = (sint32)(0u - terrain_height(object->draw.position, NULL, NULL, NULL) * 1024u);
    object->draw.position[1] = (uint32)savedY - 1360u;
    if ((sint32)object->altitude.height >= (sint32)(0u - terrain_height(object->draw.position, NULL, NULL, NULL) * 1024u) && speed >= 401)
        speed = 400;
    if ((sint32)((uint16)object->altitude.lookahead + 100u) < speed)
        speed = (sint32)((uint16)object->altitude.lookahead + 100u);
    if (speed < (sint32)travel)
        speed = (sint32)travel;
    if (speed < 400)
        speed = 400;
    object->draw.position[1] = (uint32)savedY;
    vector.z = (sint16)(0u - (uint32)speed);
    transform_short_point(&object->draw.rotation, object->draw.position, &vector, probe);
    probe[1] = (uint32)((sint32)(object->altitude.goal + 512u) >> 10);
    candidate = (sint32)((uint32)offset - (terrain_height(probe, NULL, NULL, NULL) << 10));
    current = (sint32)object->altitude.goal;
    difference = (sint32)((uint32)candidate - (uint32)current);
    if (candidate == offset)
    {
        result = (sint32)travel < (sint32)object->altitude.remaining;
        if (!result)
            object->altitude.remaining = (uint32)speed;
    }
    else if (candidate < current && (difference >= 0 ? difference < (sint32)((uint32)speed << 10) : (sint32)((uint32)current - (uint32)candidate) < (sint32)((uint32)speed << 10)))
    {
        object->altitude.goal = (uint32)candidate;
        object->altitude.direction = 1u;
        result = (uint32)((sint32)((uint32)speed * 4u) / 5);
        object->altitude.remaining = result;
    }
    else if (current < candidate && ((sint16)(uint16)object->altitude.direction < 0 || current < (sint32)((uint32)terrain + (uint32)offset)))
    {
        object->altitude.remaining = (uint32)((sint32)((uint32)speed * 3u) / 2);
        object->altitude.goal = (uint32)candidate;
        object->altitude.direction = -1;
        result = 0xFFFFFFFFu;
    }
    else
    {
        result = (sint32)travel < (sint32)object->altitude.remaining;
        if (!result)
        {
            object->altitude.remaining = (uint32)speed;
            object->altitude.direction = 0u;
        }
        else
        {
            result = (uint32)speed * 2u;
            if ((sint32)object->altitude.height < (sint32)(object->altitude.goal - (uint32)offset))
            {
                result = (uint32)((sint32)((uint32)speed * 3u) / 2);
                object->altitude.remaining = result;
            }
        }
    }
    object->altitude.lookahead = (uint16)speed;
}

static void scan_target_terrain(ACTOR *object, uint32 travel)
{
    FUNCTION_MARKER(0x8006ABE8u, "1.EXE");
    uint32 probe[3], result;
    ACTOR *target;
    sint32 offset = (sint32)((uint32)(sint32)(sint16)(uint16)object->missile.clearance << 10), speed = (sint32)(travel * 10u), maximum, savedY, candidate, ground, current, difference;
    SHORT_POINT vector = {0};
    target = object->missile.target;
    maximum = (sint32)((vector_length(target->draw.position[0] - object->draw.position[0], target->draw.position[2] - object->draw.position[2]) * 2u) / 3u);
    savedY = (sint32)object->draw.position[1];
    object->draw.position[1] = (uint32)savedY - 1360u;
    uint32 terrain = terrain_height(object->draw.position, NULL, NULL, NULL);
    if ((sint32)object->altitude.height >= (sint32)(0u - terrain * 1024u))
        maximum = 400;
    uint32 previous_speed = (uint16)object->altitude.lookahead + 100u;
    if ((sint32)previous_speed < speed)
        speed = (sint32)previous_speed;
    if (speed < (sint32)travel)
        speed = (sint32)travel;
    if (speed < 400)
        speed = 400;
    if (maximum < speed)
        speed = maximum;
    object->draw.position[1] = (uint32)savedY;
    vector.z = (sint16)(0u - (uint32)speed);
    transform_short_point(&object->draw.rotation, object->draw.position, &vector, probe);
    current = (sint32)(object->altitude.goal + 512u) >> 10;
    target = object->missile.target;
    sint32 target_y = (sint32)target->draw.position[1];
    if (target_y < current)
        current = target_y;
    probe[1] = (uint32)current;
    candidate = (sint32)((uint32)offset - (terrain_height(probe, NULL, NULL, NULL) << 10));
    ground = (sint32)((uint32)offset - (terrain_height(object->draw.position, NULL, NULL, NULL) << 10));
    target = object->missile.target;
    current = (sint32)(target->draw.position[1] << 10);
    if (current < candidate)
        candidate = (sint32)((uint32)current + 10u);
    current = (sint32)object->altitude.goal;
    if (candidate == offset)
        object->altitude.remaining = (uint32)speed;
    else if (candidate < current)
    {
        object->altitude.goal = (uint32)candidate;
        object->altitude.direction = 1u;
        object->altitude.remaining = (uint32)((sint32)((uint32)speed * 4u) / 5);
    }
    else if (current < candidate && ((sint16)(uint16)object->altitude.direction < 0 || current < ground))
    {
        object->altitude.goal = (uint32)candidate;
        object->altitude.direction = -1;
        object->altitude.remaining = (uint32)((sint32)((uint32)speed * 4u) / 5);
    }
    else if ((sint32)travel >= (sint32)object->altitude.remaining)
    {
        object->altitude.remaining = (uint32)speed;
        object->altitude.direction = 0u;
    }
    else if ((sint32)object->altitude.height < (sint32)(object->altitude.goal - (uint32)offset))
        object->altitude.remaining = (uint32)((sint32)((uint32)speed * 3u) / 2);
    difference = (sint32)(object->altitude.goal - object->altitude.height);
    if (difference < 0)
        difference = (sint32)(0u - (uint32)difference);
    maximum = (sint32)((uint32)difference * 2u + 512u) >> 10;
    result = (sint32)object->altitude.remaining < maximum;
    if (result)
        object->altitude.remaining = (uint32)maximum;
    object->altitude.lookahead = (uint16)speed;
}

void set_free_flight(ACTOR *object)
{
    FUNCTION_MARKER(0x8006AF08u, "1.EXE");
    uint32 probe[3] = {0, 0u - 100u, 0u - 250u};
    uint32 current, target;
    transform_local_point(&object->draw.rotation, object->draw.position, probe);
    current = object->draw.position[1] << 10;
    target = probe[1] << 10;
    object->altitude.remaining = 200;
    object->altitude.height = current;
    object->altitude.goal = target;
    object->altitude.rate = (uint32)((sint32)(target - current) / 200);
    object->altitude.lookahead = (uint16)object->altitude.remaining;
    object->altitude.direction = (sint32)object->altitude.goal < (sint32)object->altitude.height ? 1 :
        object->altitude.goal == object->altitude.height ? 0 : -1;
}

void set_target_flight(ACTOR *object)
{
    FUNCTION_MARKER(0x8006AFF4u, "1.EXE");
    uint32 probe[3] = {0, 0, 0u - 250u};
    ACTOR *target;
    uint32 distance, targetY, objectY, rise, localRise;
    sint32 span, difference, targetSlope, localSlope;
    transform_local_point(&object->draw.rotation, object->draw.position, probe);
    target = object->missile.target;
    distance = vector_length(target->draw.position[0] - object->draw.position[0], target->draw.position[2] - object->draw.position[2]);
    span = (sint32)(distance * 2u) / 3;
    targetY = target->draw.position[1];
    objectY = object->draw.position[1];
    difference = (sint32)(targetY - objectY);
    if (difference < 0)
        difference = (sint32)(objectY - targetY);
    if (span < (sint32)((uint32)difference * 2u))
        span = (sint32)((uint32)difference * 2u);
    localRise = (probe[1] - objectY) << 10;
    rise = (targetY - objectY) << 10;
    if (!span)
        xport_mips_break(7);
    if (span == -1 && rise == 0x80000000)
        xport_mips_break(6);
    targetSlope = (sint32)rise / span;
    localSlope = (sint32)localRise / 200;
    if (localSlope < targetSlope)
    {
        object->altitude.goal = probe[1] << 10;
        object->altitude.remaining = 200u;
        object->altitude.rate = (uint32)localSlope;
    }
    else
    {
        object->altitude.goal = targetY << 10;
        object->altitude.remaining = (uint32)span;
        object->altitude.rate = (uint32)targetSlope;
    }
    object->altitude.height = object->draw.position[1] << 10;
    object->altitude.lookahead = (uint16)object->altitude.remaining;
    object->altitude.direction = (sint32)object->altitude.goal < (sint32)object->altitude.height ? 1 :
        object->altitude.goal == object->altitude.height ? 0 : -1;
}

// original lookup at 0x800132E4 in 1.EXE
static const sint16 guidance_angles[512] = {
    0, 1, 2, 3, 5, 6, 7, 8, 10, 11, 12, 14, 15, 16, 17, 19,
    20, 21, 22, 24, 25, 26, 28, 29, 30, 31, 33, 34, 35, 36, 38, 39,
    40, 42, 43, 44, 45, 47, 48, 49, 50, 52, 53, 54, 56, 57, 58, 59,
    61, 62, 63, 65, 66, 67, 68, 70, 71, 72, 74, 75, 76, 77, 79, 80,
    81, 82, 84, 85, 86, 88, 89, 90, 91, 93, 94, 95, 97, 98, 99, 100,
    102, 103, 104, 106, 107, 108, 110, 111, 112, 113, 115, 116, 117, 119, 120, 121,
    122, 124, 125, 126, 128, 129, 130, 132, 133, 134, 135, 137, 138, 139, 141, 142,
    143, 145, 146, 147, 148, 150, 151, 152, 154, 155, 156, 158, 159, 160, 162, 163,
    164, 166, 167, 168, 169, 171, 172, 173, 175, 176, 177, 179, 180, 181, 183, 184,
    185, 187, 188, 189, 191, 192, 193, 195, 196, 197, 199, 200, 201, 203, 204, 205,
    207, 208, 209, 211, 212, 213, 215, 216, 217, 219, 220, 221, 223, 224, 226, 227,
    228, 230, 231, 232, 234, 235, 236, 238, 239, 241, 242, 243, 245, 246, 247, 249,
    250, 251, 253, 254, 256, 257, 258, 260, 261, 262, 264, 265, 267, 268, 269, 271,
    272, 274, 275, 276, 278, 279, 281, 282, 283, 285, 286, 288, 289, 290, 292, 293,
    295, 296, 298, 299, 300, 302, 303, 305, 306, 307, 309, 310, 312, 313, 315, 316,
    318, 319, 320, 322, 323, 325, 326, 328, 329, 331, 332, 334, 335, 336, 338, 339,
    341, 342, 344, 345, 347, 348, 350, 351, 353, 354, 356, 357, 359, 360, 362, 363,
    365, 366, 368, 369, 371, 372, 374, 375, 377, 378, 380, 381, 383, 384, 386, 387,
    389, 390, 392, 394, 395, 397, 398, 400, 401, 403, 404, 406, 408, 409, 411, 412,
    414, 416, 417, 419, 420, 422, 423, 425, 427, 428, 430, 432, 433, 435, 436, 438,
    440, 441, 443, 445, 446, 448, 449, 451, 453, 454, 456, 458, 459, 461, 463, 464,
    466, 468, 470, 471, 473, 475, 476, 478, 480, 481, 483, 485, 487, 488, 490, 492,
    494, 495, 497, 499, 501, 502, 504, 506, 508, 510, 511, 513, 515, 517, 519, 520,
    522, 524, 526, 528, 530, 532, 533, 535, 537, 539, 541, 543, 545, 547, 549, 550,
    552, 554, 556, 558, 560, 562, 564, 566, 568, 570, 572, 574, 576, 578, 580, 582,
    584, 586, 588, 590, 592, 594, 596, 599, 601, 603, 605, 607, 609, 611, 613, 616,
    618, 620, 622, 624, 627, 629, 631, 633, 636, 638, 640, 642, 645, 647, 649, 652,
    654, 657, 659, 661, 664, 666, 669, 671, 674, 676, 679, 681, 684, 686, 689, 691,
    694, 697, 699, 702, 705, 707, 710, 713, 716, 719, 721, 724, 727, 730, 733, 736,
    739, 742, 745, 748, 751, 754, 758, 761, 764, 767, 771, 774, 778, 781, 785, 788,
    792, 795, 799, 803, 807, 811, 815, 819, 823, 827, 832, 836, 841, 845, 850, 855,
    860, 865, 871, 876, 882, 888, 894, 901, 908, 916, 924, 932, 942, 953, 966, 983,
};

static sint32 guided_missile_div(sint32 numerator, sint32 denominator)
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

void fly_unguided(ACTOR *object, uint32 maximum, uint32 force)
{
    FUNCTION_MARKER(0x8006BA1Cu, "1.EXE");
    sint32 age = (sint16)object->missile.age, wiggle = 0, angle, xforce, zforce, tick, x, z, length, factor, dx, dz, movement;
    uint32 result, vertical, rate;
    if (age >= 11)
        wiggle = (sint32)(((uint32)game_sine[(80 * age - 800) & 4095] << 7) + 2048) >> 12;
    angle = ((uint32)wiggle + object->missile.heading) & 4095;
    xforce = (sint32)(force * (uint32)game_sine[angle] + 2048) >> 12;
    zforce = (sint32)(force * (uint32)game_cosine[angle] + 2048) >> 12;
    tick = (sint32)(frame_ticks << 6);
    x = (sint32)((uint32)((sint32)((uint32)tick * (uint32)xforce + 32) >> 6) + object->missile.velocity[0]);
    z = (sint32)((uint32)((sint32)((uint32)tick * (uint32)zforce + 32) >> 6) + object->missile.velocity[2]);
    length = (sint32)vector_length((uint32)x, (uint32)z);
    if ((sint32)maximum < length && (sint32)maximum > 0)
    {
        factor = guided_missile_div((sint32)(maximum << 10), length);
        x = (sint32)((uint32)factor * (uint32)x + 512) >> 10;
        z = (sint32)((uint32)factor * (uint32)z + 512) >> 10;
    }
    uint32 xsum = (uint32)x + object->missile.velocity[0] + (uint32)xforce;
    tick = (sint32)(frame_ticks << 6);
    uint32 zsum = (uint32)z + object->missile.velocity[2] + (uint32)zforce;
    dx = (sint32)((uint32)((sint32)((uint32)tick * xsum + 32) >> 6) + 1024) >> 11;
    dz = (sint32)((uint32)((sint32)((uint32)tick * zsum + 32) >> 6) + 1024) >> 11;
    object->draw.position[0] = object->draw.position[0] + (uint32)dx;
    object->draw.position[2] = object->draw.position[2] + (uint32)dz;
    movement = (sint32)vector_length((uint32)dx, (uint32)dz);
    if (movement < 30)
        movement = 30;
    scan_missile_terrain(object, (uint32)movement);
    vertical = advance_height(&object->altitude, (uint32)movement);
    rate = object->altitude.rate;
    object->draw.position[1] = vertical;
    object->missile.velocity[1] = 0;
    result = vector_bearing(rate, 1024);
    object->missile.pitch = result;
    object->missile.velocity[0] = (uint32)x;
    object->missile.velocity[2] = (uint32)z;
}

void guide_projectile(ACTOR *object, const uint32 *target_position, uint32 speed_limit, uint32 thrust)
{
    FUNCTION_MARKER(0x8006B410, "1.EXE");

    uint32 old_x = object->missile.velocity[0], old_z = object->missile.velocity[2];
    uint32 target_x = target_position[0], origin_x = object->draw.position[0];
    uint32 target_z = target_position[2], origin_z = object->draw.position[2];
    uint32 dx = target_x - origin_x, dz = target_z - origin_z;
    uint32 speed = vector_length(old_x, old_z), bearing = vector_bearing(dx, dz);
    uint32 correction = 0, heading, acceleration_x, acceleration_z, velocity_x, velocity_z;
    uint32 distance, displacement_x, displacement_z, result, dt;
    old_x = object->missile.velocity[0];
    old_z = object->missile.velocity[2];
    sint32 difference = (vector_bearing(old_x, old_z) - bearing) & 4095;
    sint32 turn, limit;
    if (difference >= 2049)
        difference -= 4096;
    object->missile.heading = object->missile.heading - (uint32)(sint32)(sint16)bearing;
    if ((sint32)speed >= 10240 && (difference < 0 ? -difference : difference) < 1025)
    {
        uint32 index = ((uint32)(307 * difference) + 512) >> 10;
        sint32 lateral = (sint32)(speed * (uint32)game_sine[index & 4095] + 2048) >> 12;
        sint32 required = guided_missile_div((sint32)(0 - ((uint32)lateral << 1)), (sint32)(frame_ticks + 1));
        sint32 magnitude = required < 0 ? (sint32)(0 - (uint32)required) : required;
        if (magnitude >= (sint32)thrust)
            correction = lateral < 0 ? 1024 : (uint32)-1024;
        else if (thrust)
        {
            uint32 numerator = (uint32)required << 9;
            if (required <= 0)
                numerator = 0 - numerator;
            sint32 position = guided_missile_div((sint32)numerator, (sint32)thrust);
            XASSERT((uint32)position < 512);
            correction = (uint32)guidance_angles[position];
            if (required <= 0)
                correction = 0 - correction;
        }
    }
    difference = (correction - (uint16)object->missile.heading) & 4095;
    if (difference >= 2049)
        difference -= 4096;
    if (((sint32)dx < 0 ? (sint32)(0 - dx) : (sint32)dx) < 2720 && ((sint32)dz < 0 ? (sint32)(0 - dz) : (sint32)dz) < 2720)
    {
        uint32 product = 61 * frame_ticks;
        limit = (sint16)((product + (product >> 31)) >> 1);
    }
    else
    {
        sint32 handling = (sint16)object->missile.age;
        if (handling <= 0)
            limit = (sint16)(uint16)frame_ticks;
        else if (handling >= 20)
            limit = (sint16)(60 * frame_ticks);
        else
            limit = (sint16)(((uint32)(sint32)(sint16)((59 * (uint32)((handling << 10) / 20) + 1) * frame_ticks) + 512) >> 10);
    }
    turn = difference < 0 ? -difference : difference;
    if (limit < turn)
        heading = difference >= 0 ? object->missile.heading + (uint32)limit : object->missile.heading - (uint32)limit;
    else
        heading = (uint32)(sint32)(sint16)correction;
    object->missile.heading = heading;
    heading = (uint32)(sint32)(sint16)bearing + object->missile.heading;
    object->missile.heading = heading;
    heading &= 4095;
    uint32 force_x = thrust * (uint32)game_sine[heading];
    uint32 force_z = thrust * (uint32)game_cosine[heading];
    dt = frame_ticks;
    acceleration_x = (uint32)((sint32)(force_x + 2048) >> 12);
    acceleration_z = (uint32)((sint32)(force_z + 2048) >> 12);
    velocity_x = acceleration_x * dt + object->missile.velocity[0];
    velocity_z = acceleration_z * dt + object->missile.velocity[2];
    distance = vector_length(velocity_x, velocity_z);
    if ((sint32)speed_limit < (sint32)distance && (sint32)distance >= 17)
    {
        sint32 scale = guided_missile_div((sint32)(speed_limit << 10), (sint32)distance);
        if (scale < 0)
            scale = (sint32)(0 - (uint32)scale);
        uint32 product_x = (uint32)scale * velocity_x, product_z = (uint32)scale * velocity_z;
        dt = frame_ticks;
        uint32 next_x = (uint32)((sint32)(product_x + 512) >> 10);
        acceleration_x = (uint32)guided_missile_div((sint32)(next_x - velocity_x), (sint32)dt);
        velocity_x = next_x;
        uint32 next_z = (uint32)((sint32)(product_z + 512) >> 10);
        acceleration_z = (uint32)guided_missile_div((sint32)(next_z - velocity_z), (sint32)dt);
        velocity_z = next_z;
    }
    old_x = object->missile.velocity[0];
    dt = frame_ticks;
    uint32 product_x = (velocity_x + old_x + acceleration_x) * dt;
    old_z = object->missile.velocity[2];
    uint32 product_z = (velocity_z + old_z + acceleration_z) * dt;
    object->missile.velocity[0] = velocity_x;
    object->missile.velocity[1] = 0;
    object->missile.velocity[2] = velocity_z;
    displacement_x = (uint32)((sint32)(product_x + 1024) >> 11);
    object->draw.position[0] = object->draw.position[0] + displacement_x;
    displacement_z = (uint32)((sint32)(product_z + 1024) >> 11);
    object->draw.position[2] = object->draw.position[2] + displacement_z;
    distance = vector_length(displacement_x, displacement_z);
    if ((sint32)distance < 30)
        distance = 30;
    scan_target_terrain(object, distance);
    uint32 height = advance_height(&object->altitude, distance);
    uint32 rate = object->altitude.rate;
    object->draw.position[1] = height;
    object->missile.velocity[1] = 0;
    result = vector_bearing(rate, 1024);
    object->missile.pitch = result;
}
