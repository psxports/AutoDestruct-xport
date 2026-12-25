#include "projectile_motion.h"
#include "map_objects.h"
#include "game_time.h"
#include "game_trig.h"
#include "psx.h"
#include "scene_actors.h"

static uint32 projectile_mul_shift(uint32 first, uint32 second, uint32 rounding, uint32 shift)
{
    return (uint32)((sint32)(first * second + rounding) >> shift);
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
    uint32 value = projectile_mul_shift(tick, sum, 32, 6) + 1024;
    return (uint32)((sint32)value >> 11);
}

static uint32 rotate_projectile_vector(uint32 *vector, uint32 yaw, uint32 pitch)
{
    uint32 x = vector[0], z = vector[2];
    uint32 length, first, second, result;
    FUNCTION_MARKER(0x8006A474, "1.EXE");
    length = vector_length(x, z);
    yaw &= 0xFFF;
    first = projectile_mul_shift(x, (uint32)game_cosine[yaw], 2048, 12);
    second = projectile_mul_shift(z, (uint32)game_sine[yaw], 2048, 12);
    vector[0] = first - second;
    first = projectile_mul_shift(z, (uint32)game_cosine[yaw], 2048, 12);
    second = projectile_mul_shift(x, (uint32)game_sine[yaw], 2048, 12);
    pitch &= 0xFFF;
    vector[2] = first + second;
    first = (uint32)game_cosine[pitch];
    first = projectile_mul_shift(first, vector[1], 2048, 12);
    result = projectile_mul_shift(length, (uint32)game_sine[pitch], 2048, 12);
    vector[1] = first - result;
    return result;
}

uint32 advance_grenade(ACTOR *object, uint32 limit, uint32 acceleration)
{
    uint32 pitch = object->missile.pitch & 0xFFF;
    uint32 horizontal, ax, ay, az, old_x, old_y, old_z, tick, length, scale, x, y, z, result;
    FUNCTION_MARKER(0x8006C94C, "1.EXE");
    horizontal = projectile_mul_shift(acceleration, (uint32)game_cosine[pitch], 2048, 12);
    ay = projectile_mul_shift(acceleration, (uint32)game_sine[pitch], 2048, 12);
    ax = projectile_mul_shift(horizontal, (uint32)game_sine[object->missile.heading & 0xFFF], 2048, 12);
    az = projectile_mul_shift(horizontal, (uint32)game_cosine[object->missile.heading & 0xFFF], 2048, 12);
    tick = (frame_ticks << 6);
    old_x = object->missile.velocity[0];
    old_y = object->missile.velocity[1];
    old_z = object->missile.velocity[2];
    object->missile.velocity[0] = old_x + projectile_mul_shift(tick, ax, 32, 6);
    object->missile.velocity[1] = old_y + projectile_mul_shift(tick, ay, 32, 6);
    object->missile.velocity[2] = old_z + projectile_mul_shift(tick, az, 32, 6);
    length = vector_length(object->missile.velocity[0], object->missile.velocity[1]);
    length = vector_length(length, object->missile.velocity[2]);
    if ((sint32)limit < 0)
        limit = 0 - limit;
    if ((sint32)limit < (sint32)length)
    {
        scale = projectile_divide(limit << 10, (sint32)length);
        x = scale * object->missile.velocity[0];
        y = scale * object->missile.velocity[1];
        z = scale * object->missile.velocity[2];
        object->missile.velocity[0] = (uint32)((sint32)(x + 512) >> 10);
        object->missile.velocity[1] = (uint32)((sint32)(y + 512) >> 10);
        object->missile.velocity[2] = (uint32)((sint32)(z + 512) >> 10);
    }
    tick = (frame_ticks << 6);
    object->draw.position[0] = object->draw.position[0] + projectile_displacement(tick, object->missile.velocity[0] + old_x + ax);
    object->draw.position[1] = object->draw.position[1] + projectile_displacement(tick, object->missile.velocity[1] + old_y + ay);
    result = object->draw.position[2] + projectile_displacement(tick, object->missile.velocity[2] + old_z + az);
    object->draw.position[2] = result;
    return result;
}

uint32 bounce_grenade(const sint16 *normal, uint32 *velocity)
{
    uint32 first, second, angle_x, angle_z, length_x, length_z, value, tick, result;
    FUNCTION_MARKER(0x8006CC30, "1.EXE");
    first = vector_bearing((uint32)(sint16)normal[1], 0 - (uint32)(sint16)normal[0]);
    second = vector_bearing(velocity[1], velocity[0]);
    angle_x = 2 * first - second + 2048;
    first = vector_bearing((uint32)(sint16)normal[1], 0 - (uint32)(sint16)normal[2]);
    second = vector_bearing(velocity[1], velocity[2]);
    angle_z = 2 * first - second + 2048;
    length_x = vector_length(velocity[1], velocity[0]);
    length_z = vector_length(velocity[1], velocity[2]);
    value = velocity[1];
    if ((sint32)value < 0)
        value = 0 - value;
    tick = (frame_ticks << 6) << 3;
    if ((sint32)tick < (sint32)value)
    {
        value = projectile_mul_shift(length_x, (uint32)game_sine[angle_x & 0xFFF], 2048, 12);
        value = projectile_mul_shift(768, value, 512, 10);
        velocity[1] = value;
    }
    else
        velocity[1] = 0;
    value = projectile_mul_shift(length_x, (uint32)game_cosine[angle_x & 0xFFF], 2048, 12);
    velocity[0] = projectile_mul_shift(819, value, 512, 10);
    value = projectile_mul_shift(length_z, (uint32)game_cosine[angle_z & 0xFFF], 2048, 12);
    result = projectile_mul_shift(819, value, 512, 10);
    velocity[2] = result;
    return result;
}

uint32 roll_grenade(ACTOR *object, sint16 *normal, uint16 *tag)
{
    uint32 displacement[3];
    uint32 result, length, pitch, yaw, pitch_turn, saved_pitch, saved_yaw, magnitude;
    uint32 x_force, z_force, slope, horizontal, angle, tick, x, z, inverse_yaw, inverse_pitch;
    sint32 divisor;
    FUNCTION_MARKER(0x8006A5AC, "1.EXE");
    result = terrain_band_contact(object->draw.position, normal, 0, NULL);
    if (!result)
    {
        object->draw.position[1] = 0;
        return 0;
    }
    length = vector_length((uint32)(sint16)normal[2], (uint32)(sint16)normal[0]);
    pitch = vector_bearing((uint32)(sint16)normal[1], length);
    yaw = vector_bearing(0 - (uint32)(sint16)normal[2], 0 - (uint32)(sint16)normal[0]);
    pitch_turn = pitch + 1024;
    saved_yaw = (uint16)(0 - yaw);
    rotate_projectile_vector(object->missile.velocity, (uint32)(sint32)(sint16)saved_yaw, (uint32)(sint32)(sint16)pitch_turn);
    length = vector_length(object->missile.velocity[0], object->missile.velocity[2]);
    divisor = (sint32)(length + 32772) >> 3;
    magnitude = projectile_divide(253952, divisor) + 81;
    slope = 0 - projectile_mul_shift(512, (uint32)game_sine[pitch & 0xFFF], 2048, 12);
    horizontal = projectile_mul_shift(512, (uint32)game_cosine[pitch & 0xFFF], 2048, 12);
    saved_pitch = (uint16)pitch;
    slope = projectile_mul_shift(slope, magnitude, 512, 10);
    if ((sint32)length < 512)
    {
        if ((sint32)horizontal < (sint32)slope)
        {
            result = rotate_projectile_vector(object->missile.velocity, (uint32)(sint32)(sint16)yaw, (uint32)(sint32)(sint16)(0 - pitch_turn));
            return result;
        }
        x_force = horizontal - slope;
        z_force = 0;
    }
    else
    {
        angle = (vector_bearing(object->missile.velocity[2], object->missile.velocity[0]) + 2048) & 0xFFF;
        x_force = horizontal + projectile_mul_shift(slope, (uint32)game_cosine[angle], 2048, 12);
        z_force = projectile_mul_shift(slope, (uint32)game_sine[angle], 2048, 12);
    }
    tick = (frame_ticks << 6);
    x = object->missile.velocity[0];
    z = object->missile.velocity[2];
    uint32 old_x = x;
    uint32 old_z = z;
    x = object->missile.velocity[0] + projectile_mul_shift(tick, x_force, 32, 6);
    z = object->missile.velocity[2] + projectile_mul_shift(tick, z_force, 32, 6);
    object->missile.velocity[1] = 0;
    object->missile.velocity[0] = x;
    object->missile.velocity[2] = z;
    x = object->missile.velocity[0] + old_x + x_force;
    displacement[1] = 0;
    displacement[0] = projectile_displacement(tick, x);
    z = object->missile.velocity[2] + old_z + z_force;
    inverse_yaw = (uint32)(sint32)(sint16)(0 - saved_yaw);
    inverse_pitch = (uint32)(sint32)(sint16)(0 - (saved_pitch + 1024));
    displacement[2] = projectile_displacement(tick, z);
    rotate_projectile_vector(object->missile.velocity, inverse_yaw, inverse_pitch);
    rotate_projectile_vector(displacement, inverse_yaw, inverse_pitch);
    object->draw.position[0] = object->draw.position[0] + displacement[0];
    object->draw.position[2] = object->draw.position[2] + displacement[2];
    result = 0 - terrain_height(object->draw.position, normal, tag, NULL);
    if (result)
        object->draw.position[1] = result;
    return result;
}
