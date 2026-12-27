#include "projectile_motion.h"
#include "map_objects.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"
#include "scene_actors.h"

static uint32 projectile_mul_shift(uint32 multiplicand, uint32 multiplier, uint32 rounding, uint32 shift)
{
    return (uint32)((sint32)(multiplicand * multiplier + rounding) >> shift);
}

static uint32 projectile_divide(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        xport_mips_break(7);
    if (denominator == -1 && numerator == 0x80000000)
        xport_mips_break(6);
    return (uint32)((sint32)numerator / denominator);
}

static uint32 projectile_displacement(uint32 tick, uint32 sum)
{
    sint32 val = projectile_mul_shift(tick, sum, 32, 6) + 1024;
    return val >> 11;
}

static uint32 rotate_projectile_vector(WORLD_VECTOR *vector, uint32 yaw, uint32 pitch)
{
    uint32 x = vector->ux, z = vector->uz;
    uint32 len, cos_term, sin_term, result;
    FUNCTION_MARKER(0x8006A474, "1.EXE");
    len = vector_len(x, z);
    yaw &= 0xFFF;
    cos_term = projectile_mul_shift(x, game_cosine[yaw], 2048, 12);
    vector->ux = cos_term - projectile_mul_shift(z, game_sine[yaw], 2048, 12);
    cos_term = projectile_mul_shift(z, game_cosine[yaw], 2048, 12);
    sin_term = projectile_mul_shift(x, game_sine[yaw], 2048, 12);
    pitch &= 0xFFF;
    vector->uz = cos_term + sin_term;
    cos_term = game_cosine[pitch];
    cos_term = projectile_mul_shift(cos_term, vector->uy, 2048, 12);
    result = projectile_mul_shift(len, game_sine[pitch], 2048, 12);
    vector->uy = cos_term - result;
    return result;
}

uint32 advance_grenade(ACTOR *object, uint32 limit, uint32 acceleration)
{
    uint32 pitch = object->missile.pitch & 0xFFF;
    uint32 horizontal, ax, ay, az, old_x, old_y, old_z, tick, len, scale, y, z, result;
    FUNCTION_MARKER(0x8006C94C, "1.EXE");
    horizontal = projectile_mul_shift(acceleration, game_cosine[pitch], 2048, 12);
    ay = projectile_mul_shift(acceleration, game_sine[pitch], 2048, 12);
    ax = projectile_mul_shift(horizontal, game_sine[object->missile.heading & 0xFFF], 2048, 12);
    az = projectile_mul_shift(horizontal, game_cosine[object->missile.heading & 0xFFF], 2048, 12);
    tick = frame_ticks << 6;
    old_x = object->missile.vel.ux;
    old_y = object->missile.vel.uy;
    old_z = object->missile.vel.uz;
    object->missile.vel.ux = old_x + projectile_mul_shift(tick, ax, 32, 6);
    object->missile.vel.uy = old_y + projectile_mul_shift(tick, ay, 32, 6);
    object->missile.vel.uz = old_z + projectile_mul_shift(tick, az, 32, 6);
    len = vector_len(object->missile.vel.ux, object->missile.vel.uy);
    len = vector_len(len, object->missile.vel.uz);
    if ((sint32)limit < 0)
        limit = 0 - limit;
    if ((sint32)limit < (sint32)len)
    {
        scale = projectile_divide(limit << 10, len);
        y = scale * object->missile.vel.uy;
        z = scale * object->missile.vel.uz;
        object->missile.vel.ux = (sint32)(scale * object->missile.vel.ux + 512) >> 10;
        object->missile.vel.uy = (sint32)(y + 512) >> 10;
        object->missile.vel.uz = (sint32)(z + 512) >> 10;
    }
    tick = frame_ticks << 6;
    object->draw.pos.ux = object->draw.pos.ux + projectile_displacement(tick, object->missile.vel.ux + old_x + ax);
    object->draw.pos.uy = object->draw.pos.uy + projectile_displacement(tick, object->missile.vel.uy + old_y + ay);
    result = object->draw.pos.uz + projectile_displacement(tick, object->missile.vel.uz + old_z + az);
    object->draw.pos.uz = result;
    return result;
}

uint32 bounce_grenade(const SHORT_VECTOR *n, WORLD_VECTOR *vel)
{
    uint32 surface_angle, angle_x, angle_z, len_x, len_z, vertical_speed, damped_z;
    FUNCTION_MARKER(0x8006CC30, "1.EXE");
    surface_angle = vector_bearing(n->y, -n->x);
    angle_x = 2 * surface_angle - vector_bearing(vel->uy, vel->ux) + 2048;
    surface_angle = vector_bearing(n->y, -n->z);
    angle_z = 2 * surface_angle - vector_bearing(vel->uy, vel->uz) + 2048;
    len_x = vector_len(vel->uy, vel->ux);
    len_z = vector_len(vel->uy, vel->uz);
    vertical_speed = vel->uy;
    if ((sint32)vertical_speed < 0)
        vertical_speed = 0 - vertical_speed;
    if ((sint32)((frame_ticks << 6) << 3) < (sint32)vertical_speed)
    {
        uint32 bounce_y = projectile_mul_shift(len_x, game_sine[angle_x & 0xFFF], 2048, 12);
        bounce_y = projectile_mul_shift(768, bounce_y, 512, 10);
        vel->uy = bounce_y;
    }
    else
        vel->uy = 0;
    uint32 bounce_x = projectile_mul_shift(len_x, game_cosine[angle_x & 0xFFF], 2048, 12);
    vel->ux = projectile_mul_shift(819, bounce_x, 512, 10);
    uint32 bounce_z = projectile_mul_shift(len_z, game_cosine[angle_z & 0xFFF], 2048, 12);
    damped_z = projectile_mul_shift(819, bounce_z, 512, 10);
    vel->uz = damped_z;
    return damped_z;
}

uint32 roll_grenade(ACTOR *object, SHORT_VECTOR *n, uint16 *tag)
{
    WORLD_VECTOR displacement;
    uint32 len, pitch, yaw, pitch_turn, saved_pitch, saved_yaw, mag;
    uint32 x_force, z_force, slope, horizontal, angle, tick, x, z, inverse_yaw, inverse_pitch;
    FUNCTION_MARKER(0x8006A5AC, "1.EXE");
    if (!terrain_band_contact(&object->draw.pos, n, 0, NULL))
    {
        object->draw.pos.uy = 0;
        return 0;
    }
    len = vector_len(n->z, n->x);
    pitch = vector_bearing(n->y, len);
    yaw = vector_bearing(-n->z, -n->x);
    pitch_turn = pitch + 1024;
    saved_yaw = (uint16)(0 - yaw);
    rotate_projectile_vector(&object->missile.vel, ((sint16)saved_yaw), ((sint16)pitch_turn));
    len = vector_len(object->missile.vel.ux, object->missile.vel.uz);
    mag = projectile_divide(253952, (sint32)(len + 32772) >> 3) + 81;
    slope = 0 - projectile_mul_shift(512, game_sine[pitch & 0xFFF], 2048, 12);
    horizontal = projectile_mul_shift(512, game_cosine[pitch & 0xFFF], 2048, 12);
    saved_pitch = (uint16)pitch;
    slope = projectile_mul_shift(slope, mag, 512, 10);
    if ((sint32)len < 512)
    {
        if ((sint32)horizontal < (sint32)slope)
        {
            return rotate_projectile_vector(&object->missile.vel, ((sint16)yaw), ((sint16)(0 - pitch_turn)));
        }
        x_force = horizontal - slope;
        z_force = 0;
    }
    else
    {
        angle = vector_bearing(object->missile.vel.uz, object->missile.vel.ux) + 2048 & 0xFFF;
        x_force = horizontal + projectile_mul_shift(slope, game_cosine[angle], 2048, 12);
        z_force = projectile_mul_shift(slope, game_sine[angle], 2048, 12);
    }
    tick = frame_ticks << 6;
    uint32 old_x = object->missile.vel.ux;
    uint32 old_z = object->missile.vel.uz;
    x = object->missile.vel.ux + projectile_mul_shift(tick, x_force, 32, 6);
    z = object->missile.vel.uz + projectile_mul_shift(tick, z_force, 32, 6);
    object->missile.vel.uy = 0;
    object->missile.vel.ux = x;
    object->missile.vel.uz = z;
    displacement.uy = 0;
    displacement.ux = projectile_displacement(tick, object->missile.vel.ux + old_x + x_force);
    inverse_yaw = ((sint16)(0 - saved_yaw));
    inverse_pitch = ((sint16)(0 - (saved_pitch + 1024)));
    displacement.uz = projectile_displacement(tick, object->missile.vel.uz + old_z + z_force);
    rotate_projectile_vector(&object->missile.vel, inverse_yaw, inverse_pitch);
    rotate_projectile_vector(&displacement, inverse_yaw, inverse_pitch);
    object->draw.pos.ux += displacement.ux;
    object->draw.pos.uz += displacement.uz;
    uint32 ground_y = 0 - terrain_height(&object->draw.pos, n, tag, NULL);
    if (ground_y)
        object->draw.pos.uy = ground_y;
    return ground_y;
}
