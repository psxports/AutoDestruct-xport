#include "scene_actors.h"
#include "game_random.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "camera_view.h"
#include "game_trig.h"
#include "psx.h"

CAMERA_VIEW camera_view;

uint32 make_pitch_rotation(uint32 angle, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055168u, "1.EXE");
    uint32 index = (0u - angle) & 4095u;
    sint16 c = game_cosine[index], s = game_sine[index];
    GAME_ROTATION rotation = {{4096, 0, 0, 0, c, s, 0, (sint16)-s, c}};
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = rotation.coefficient[i];
    }
    return 0u - (uint32)s;
}

uint32 make_yaw_rotation(uint32 angle, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x800551CCu, "1.EXE");
    uint32 index = angle & 4095u;
    sint16 c = game_cosine[index], s = game_sine[index];
    GAME_ROTATION rotation = {{c, 0, s, 0, 4096, 0, (sint16)-s, 0, c}};
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = rotation.coefficient[i];
    }
    return 4096;
}

uint32 make_roll_rotation(uint32 angle, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055228u, "1.EXE");
    uint32 index = (0u - angle) & 4095u;
    sint16 c = game_cosine[index], s = game_sine[index];
    GAME_ROTATION rotation = {{c, s, 0, (sint16)-s, c, 0, 0, 0, 4096}};
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = rotation.coefficient[i];
    }
    return 4096;
}

void load_rotation(const GAME_ROTATION *matrix)
{
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, matrix->words[i]);
    }
}

void load_view_transform(const GAME_TRANSFORM *matrix)
{
    for (uint32 i = 0; i < 8; ++i)
    {
        xport_gte_write_control(i, matrix->words[i]);
    }
}

void compose_rotation(const GAME_ROTATION *left, const GAME_ROTATION *right, GAME_ROTATION *destination)
{
    FUNCTION_MARKER(0x80031B20u, "1.EXE");
    load_rotation(left);
    apply_loaded_rotation(right, destination);
}

void apply_loaded_rotation(const GAME_ROTATION *source, GAME_ROTATION *destination)
{
    FUNCTION_MARKER(0x80031A54u, "1.EXE");
    for (uint32 column = 0; column < 3; ++column)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            xport_gte_write_data(9 + row, (uint16)source->coefficient[3 * row + column]);
        }
        xport_gte_mvmva(0x49E012u);
        for (uint32 row = 0; row < 3; ++row)
        {
            destination->coefficient[3 * row + column] = (sint16)xport_gte_read_data(9 + row);
        }
    }
}

void update_camera_view(void)
{
    FUNCTION_MARKER(0x8005E31Cu, "1.EXE");
    GAME_ROTATION roll = {0}, pitch = {0}, yaw = {0}, tilt = {0};
    const uint32 *direction = camera_view.direction;
    uint32 distance = vector_length(direction[0], direction[2]);
    camera_view.pitch = (uint16)vector_bearing(direction[1], distance);
    if (!camera_view.override_yaw)
    {
        camera_view.yaw = (uint16)(0u - vector_bearing(direction[0], direction[2]));
    }
    uint32 bank = camera_view.roll;
    if (!r_u16(0x800A974Cu))
    {
        bank = 0u - bank;
    }
    make_roll_rotation(bank, &roll);
    make_pitch_rotation(camera_view.pitch, &pitch);
    make_yaw_rotation(camera_view.yaw, &yaw);
    compose_rotation(&roll, &pitch, &tilt);
    compose_rotation(&tilt, &yaw, &camera_view.view.transform.rotation);
    camera_view.clip_angle = (uint16)((2048u - camera_view.yaw) & 4095u);

    // retain the GTE side effects and use the unclamped fixed-point translation
    sint16 height = (sint16)(0u - r_u16(0x800A84E8u));
    sint32 projected[3];
    gte_rotate_packed(tilt.words, (uint32)(uint16)height << 16, 0, projected);
    for (uint32 row = 0; row < 3; ++row)
    {
        sint64 value = (sint64)tilt.coefficient[3 * row + 1] * height;
        camera_view.view.transform.translation[row] = (uint32)(value >> 12);
    }
    camera_view.override_yaw = 0;
}

static void project_clip_corner(uint32 *corner, sint32 x, sint32 z)
{
    xport_gte_write_data(0u, (uint16)x);
    xport_gte_write_data(1u, (uint32)z);
    xport_gte_execute(0x486012u);
    corner[0] = xport_gte_read_data(25u);
    xport_gte_read_data(26u);
    corner[1] = xport_gte_read_data(27u);
}

void update_camera_clip(void)
{
    FUNCTION_MARKER(0x80020E68u, "1.EXE");
    uint32 *clip = camera_view.clip;
    GAME_ROTATION rotation = {0};
    sint32 far_z = -25000, side = 4660, near_z = 3640, projected, first_x, second_x;
    uint32 mode = r_u8(0x800A7ED2u) ? r_u8(0x800A7ED3u) : r_u8(0x800A7E80u);
    if (mode >= 2u)
    {
        near_z = 4000;
        if (mode != 2u)
        {
            far_z = -14000;
            if ((r_u32(0x800A7E80u) & 0xFF00FF00u) == 0x03000300u)
            {
                far_z = -8800;
                near_z = 8400;
                side = -250;
            }
            else
            {
                near_z = 6500;
                side = 0;
            }
        }
    }
    projected = far_z * 160 / 125;
    make_yaw_rotation(camera_view.clip_angle, &rotation);
    load_rotation(&rotation);
    first_x = (projected - side) >> 1;
    second_x = (side - projected) >> 1;
    project_clip_corner(clip, first_x, far_z >> 1);
    project_clip_corner(clip + 2, second_x, far_z >> 1);
    if (r_u8(0x800A7E80u) == 3u)
    {
        project_clip_corner(clip + 4, second_x, near_z >> 1);
        project_clip_corner(clip + 6, first_x, near_z >> 1);
    }
    else
    {
        project_clip_corner(clip + 4, 0, near_z >> 1);
        clip[6] = xport_gte_read_data(25u);
        xport_gte_read_data(26u);
        clip[7] = xport_gte_read_data(27u);
    }
    for (uint32 i = 0; i < 8; ++i)
    {
        clip[i] *= 2u;
    }
    w_u8(0x800A7ED3u, r_u8(0x800A7E80u));
}

void transform_short_point(const GAME_ROTATION *matrix, const uint32 *translation, const SHORT_POINT *vector, uint32 *destination)
{
    FUNCTION_MARKER(0x80031CE8u, "1.EXE");
    load_rotation(matrix);
    uint32 first = translation[0];
    uint32 second = translation[1];
    uint32 third = translation[2];
    xport_gte_write_control(5u, first);
    xport_gte_write_control(6u, second);
    xport_gte_write_control(7u, third);
    xport_gte_write_data(0u, vector->words[0]);
    xport_gte_write_data(1u, vector->words[1]);
    xport_gte_mvmva(0x480012u);
    destination[0] = xport_gte_read_data(25u);
    destination[1] = xport_gte_read_data(26u);
    destination[2] = xport_gte_read_data(27u);
}

void project_camera_offset(GAME_ROTATION *matrix, const uint32 *translation, const SHORT_POINT *vector, uint32 angle, uint32 *destination)
{
    FUNCTION_MARKER(0x8005B9A0u, "1.EXE");
    make_yaw_rotation(angle, matrix);
    transform_short_point(matrix, translation, vector, destination);
}

uint32 make_scene_rotation(uint32 x, uint32 y, uint32 z, GAME_ROTATION *output)
{
    uint32 yp = (y + x) & 0xFFFu;
    uint32 ym = (y - x) & 0xFFFu;
    uint32 zp = (z + x) & 0xFFFu;
    uint32 zm = (z - x) & 0xFFFu;
    uint32 neg = 0u - z - y;
    uint32 diff = y - z;
    uint32 np = (neg + x) & 0xFFFu;
    uint32 nm = (neg - x) & 0xFFFu;
    uint32 dp = (diff + x) & 0xFFFu;
    uint32 dm = (diff - x) & 0xFFFu;
    sint32 a;
    sint32 b;
    sint32 c;
    sint32 p;
    sint32 q;
    sint32 r;
    sint32 s;
    uint32 result;
    FUNCTION_MARKER(0x80054D38u, "1.EXE");
    a = game_sine[yp];
    b = game_sine[ym];
    output->coefficient[2] = (sint16)((a + b) >> 1);
    b = game_cosine[ym];
    a = game_cosine[yp];
    output->coefficient[8] = (sint16)((a + b) >> 1);
    a = game_sine[zp];
    b = game_sine[zm];
    output->coefficient[3] = (sint16)((a + b) >> 1);
    b = game_cosine[zp];
    a = game_cosine[zm];
    output->coefficient[4] = (sint16)((a + b) >> 1);
    a = game_sine[nm];
    c = game_cosine[neg & 0xFFFu];
    b = game_sine[np];
    p = ((a - b) >> 2) + (c >> 1);
    a = game_cosine[np];
    c = game_sine[neg & 0xFFFu];
    b = game_cosine[nm];
    q = ((a - b) >> 2) + (c >> 1);
    a = game_sine[(0u - x) & 0xFFFu];
    output->coefficient[5] = (sint16)(a);
    a = game_sine[dp];
    c = game_cosine[diff & 0xFFFu];
    b = game_sine[dm];
    r = ((a - b) >> 2) + (c >> 1);
    b = game_cosine[dp];
    c = game_sine[diff & 0xFFFu];
    a = game_cosine[dm];
    s = ((a - b) >> 2) + (c >> 1);
    output->coefficient[6] = (sint16)(q - s);
    output->coefficient[7] = (sint16)(r - p);
    output->coefficient[0] = (sint16)(p + r);
    result = (uint32)(q + s);
    output->coefficient[1] = (sint16)(result);
    return result;
}

void rotate_short_vector(const GAME_ROTATION *matrix, const sint16 *vector, sint16 *destination)
{
    FUNCTION_MARKER(0x80031C1Cu, "1.EXE");
    uint32 xy = (uint16)vector[0] | ((uint32)(uint16)vector[1] << 16);
    sint32 result[3];
    gte_rotate_packed(matrix->words, xy, (uint16)vector[2], result);
    for (uint32 i = 0; i < 3; ++i)
    {
        destination[i] = (sint16)result[i];
    }
}

uint32 make_model_rotation(uint32 x, uint32 y, uint32 z, GAME_ROTATION *matrix)
{
    uint32 negative_sum = 0u - z - y;
    uint32 difference = y - z;
    uint32 ymx = (y - x) & 0xFFFu;
    uint32 ypx = (y + x) & 0xFFFu;
    uint32 zpx = (z + x) & 0xFFFu;
    uint32 zmx = (z - x) & 0xFFFu;
    uint32 nm = (negative_sum - x) & 0xFFFu;
    uint32 dm = (difference - x) & 0xFFFu;
    uint32 np = (negative_sum + x) & 0xFFFu;
    uint32 dp = (difference + x) & 0xFFFu;
    sint32 first, second, third, a, b, c, d;
    uint32 result;
    FUNCTION_MARKER(0x80054F40u, "1.EXE");
    first = game_sine[y & 0xFFFu];
    matrix->coefficient[2] = (sint16)((uint32)first);
    first = game_cosine[difference & 0xFFFu];
    second = game_cosine[negative_sum & 0xFFFu];
    matrix->coefficient[0] = (sint16)((uint32)((first + second) >> 1));
    first = game_sine[negative_sum & 0xFFFu];
    second = game_sine[difference & 0xFFFu];
    matrix->coefficient[1] = (sint16)((uint32)((first + second) >> 1));
    first = game_sine[ymx];
    second = game_sine[ypx];
    matrix->coefficient[5] = (sint16)((uint32)((first - second) >> 1));
    first = game_cosine[ypx];
    second = game_cosine[ymx];
    matrix->coefficient[8] = (sint16)((uint32)((first + second) >> 1));
    first = game_sine[dm];
    second = game_cosine[zpx];
    third = game_sine[nm];
    a = ((first - third) >> 2) + (second >> 1);
    first = game_cosine[dm];
    second = game_sine[zpx];
    third = game_cosine[nm];
    b = ((first - third) >> 2) + (second >> 1);
    first = game_sine[np];
    second = game_cosine[zmx];
    third = game_sine[dp];
    c = ((first - third) >> 2) + (second >> 1);
    first = game_cosine[np];
    second = game_sine[zmx];
    third = game_cosine[dp];
    d = ((first - third) >> 2) + (second >> 1);
    matrix->coefficient[3] = (sint16)((uint32)(b + d));
    matrix->coefficient[4] = (sint16)((uint32)(c + a));
    matrix->coefficient[6] = (sint16)((uint32)(c - a));
    result = (uint32)(b - d);
    matrix->coefficient[7] = (sint16)(result);
    return result;
}

uint32 rotate_model(MODEL_ANGLES angles, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055134u, "1.EXE");
    return make_model_rotation((uint32)(sint16)angles.x, (uint32)(sint16)angles.y, (uint32)(sint16)angles.z, matrix);
}

void transform_next_point(const SHORT_POINT *source, uint32 *destination)
{
    FUNCTION_MARKER(0x80031CC0u, "1.EXE");
    xport_gte_write_data(0u, source->words[0]);
    xport_gte_write_data(1u, source->words[1]);
    xport_gte_mvmva(0x480012u);
    destination[0] = xport_gte_read_data(25u);
    destination[1] = xport_gte_read_data(26u);
    destination[2] = xport_gte_read_data(27u);
}

uint32 make_pitch_yaw_rotation(uint32 pitch, uint32 yaw, GAME_ROTATION *matrix)
{
    uint32 x, y, sum, difference;
    sint32 cs, cd, ss, sd, value;
    FUNCTION_MARKER(0x80055288u, "1.EXE");
    y = (0u - yaw) & 0xFFFu;
    x = (0u - pitch) & 0xFFFu;
    sum = (x + y) & 0xFFFu;
    difference = (x - y) & 0xFFFu;
    value = game_cosine[y];
    cs = game_cosine[sum];
    cd = game_cosine[difference];
    ss = game_sine[sum];
    sd = game_sine[difference];
    matrix->coefficient[0] = (sint16)value;
    value = game_sine[y];
    matrix->coefficient[1] = (sint16)((cd - cs) >> 1);
    matrix->coefficient[8] = (sint16)((cd + cs) >> 1);
    matrix->coefficient[6] = (sint16)value;
    matrix->coefficient[4] = (sint16)game_cosine[x];
    value = -((sd + ss) >> 1);
    y = (uint32)game_sine[x];
    matrix->coefficient[7] = (sint16)value;
    matrix->coefficient[2] = (sint16)((sd - ss) >> 1);
    matrix->coefficient[3] = 0u;
    matrix->coefficient[5] = (sint16)y;
    return (uint32)value;
}

void set_identity_rotation(GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055A70u, "1.EXE");
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = i % 4 == 0 ? 4096 : 0;
    }
}

void camera_rotate_offset(const GAME_ROTATION *matrix, const SHORT_POINT *offset, uint32 *dst)
{
    FUNCTION_MARKER(0x80031B6Cu, "1.EXE");
    sint32 output[3];
    gte_rotate_packed(matrix->words, offset->words[0], offset->words[1], output);
    SHORT_POINT point = *offset;
    for (uint32 row = 0; row < 3; ++row)
    {
        const sint16 *axis = &matrix->coefficient[row * 3];
        sint64 dot = (sint64)axis[0] * point.x + (sint64)axis[1] * point.y + (sint64)axis[2] * point.z;
        dst[row] = (uint32)(dot >> 12);
    }
}

void camera_offset(const uint32 *pos, const uint32 *origin, uint32 *dst)
{
    FUNCTION_MARKER(0x8005B2ACu, "1.EXE");
    for (uint32 i = 0; i < 3; ++i)
    {
        dst[i] = pos[i] - origin[i];
    }
}

void target_offset(const uint32 *pos, const uint32 *target, uint32 *dst)
{
    FUNCTION_MARKER(0x8006E708u, "1.EXE");
    for (uint32 i = 0; i < 3; ++i)
    {
        dst[i] = pos[i] - target[i];
    }
}

uint32 target_distance(const uint32 *pos, const uint32 *target)
{
    FUNCTION_MARKER(0x8006E748u, "1.EXE");
    uint32 delta[3];
    target_offset(pos, target, delta);
    return vector_length(vector_length(delta[0], delta[1]), delta[2]);
}

static sint32 camera_probe_ground(const uint32 *pos, sint32 dx, sint32 dz, uint32 layer_y)
{
    FUNCTION_MARKER(0x8005B434u, "1.EXE");
    uint32 probe[3] = {pos[0] + (uint32)dx, layer_y, pos[2] + (uint32)dz};
    return (sint32)(0u - terrain_height(probe, NULL, NULL, NULL));
}

static uint32 camera_ground(uint32 *pos, uint32 layer_y)
{
    FUNCTION_MARKER(0x8005B47Cu, "1.EXE");
    pos[1] += 150u;
    uint32 height = 0u - terrain_height(pos, NULL, NULL, NULL);
    pos[1] -= 150u;
    if (height)
    {
        camera_view.ground_height = (sint16)height;
        return height;
    }
    sint32 reference = camera_view.ground_height;
    sint32 samples[3];
    samples[0] = camera_probe_ground(pos, 128, 128, layer_y);
    samples[1] = camera_probe_ground(pos, 47, -175, layer_y);
    samples[2] = camera_probe_ground(pos, -175, 47, layer_y);
    uint32 sum = 0, count = 0;
    for (sint32 i = 2; i >= 0; --i)
    {
        uint32 delta = (uint32)samples[i] - (uint32)reference;
        sint32 distance = (sint32)delta < 0 ? (sint32)(0u - delta) : (sint32)delta;
        if (samples[i] && distance < 128)
        {
            sum += (uint32)samples[i];
            ++count;
        }
    }
    return count ? (uint32)((sint32)sum / (sint32)count) : (uint32)reference;
}

void camera_set_clearance(uint32 *pos, uint32 clearance)
{
    FUNCTION_MARKER(0x8005B5D8u, "1.EXE");
    // the original fallback probe inherits the saved camera address as a height
    pos[1] = camera_ground(pos, 0x800A7EE4u) - clearance;
}

void camera_limit_height(uint32 *pos, uint32 height, uint32 clearance)
{
    FUNCTION_MARKER(0x8005B614u, "1.EXE");
    uint32 limit = camera_ground(pos, clearance) - clearance;
    if ((sint32)limit < (sint32)height)
        pos[1] = limit;
}

uint32 camera_clip_path(const uint32 *origin, uint32 *pos)
{
    FUNCTION_MARKER(0x8005D6CCu, "1.EXE");
    uint32 normal[3] = {origin[0], origin[1], origin[2]};
    if ((uint16)segment_clear_path(normal, pos, 1))
        return 0;
    pos[0] += (uint32)(sint16)((uint32)((sint32)normal[0] >> 8) * 2u);
    pos[2] += (uint32)(sint16)((uint32)((sint32)normal[2] >> 8) * 2u);
    return 1;
}

void transform_add_offset(const GAME_ROTATION *matrix, uint32 *pos, const SHORT_POINT *offset)
{
    FUNCTION_MARKER(0x80031DC8u, "1.EXE");
    transform_short_point(matrix, pos, offset, pos);
}

void transform_world_point(const GAME_ROTATION *matrix, const uint32 *translation, const uint32 *vector, uint32 *destination)
{
    FUNCTION_MARKER(0x80031D50u, "1.EXE");
    SHORT_POINT offset = {.words = {(uint16)vector[0] | (vector[1] << 16), vector[2]}};
    transform_short_point(matrix, translation, &offset, destination);
}

uint32 camera_target_distant(void)
{
    FUNCTION_MARKER(0x8005D780u, "1.EXE");
    uint32 delta[3];
    camera_offset(camera_view.pos, scene_actors.camera_target->draw.position, delta);
    return (sint32)vector_length(delta[0], delta[2]) >= 4097;
}

uint32 camera_place_height(uint32 low)
{
    FUNCTION_MARKER(0x8005D800u, "1.EXE");
    uint32 *position = camera_view.pos;
    uint32 height = scene_actors.camera_target->draw.position[1];
    position[1] = height - (low ? 150u : 350u);
    camera_set_clearance(position, low ? (game_random() & 255u) + 150u : (game_random() & 511u) + 700u);
    height = scene_actors.camera_target->draw.position[1];
    if (low && (sint32)(position[1] - height) < -405)
        return 0;
    return (sint32)height >= (sint32)position[1];
}

uint32 camera_try_side_view(uint32 orientation, uint32 low)
{
    FUNCTION_MARKER(0x8005D8D4u, "1.EXE");
    uint32 saved[3] = {camera_view.pos[0], camera_view.pos[1], camera_view.pos[2]};
    ACTOR *object = scene_actors.camera_target;
    uint32 angle = (uint32)(sint32)(sint16)object->methods->heading(object) + 2048u;
    object = scene_actors.camera_target;
    if (((sint32)object->methods->speed(object) >> 16) < 2)
        angle = orientation;
    GAME_ROTATION matrix;
    make_yaw_rotation(angle, &matrix);
    for (uint32 side = 0; side < 2; ++side)
    {
        SHORT_POINT vector = {0};
        uint32 candidate[3];
        set_map_probe_offset(&vector);
        if (side)
            vector.x = (sint16)-vector.x;
        const uint32 *origin = scene_actors.camera_target->draw.position;
        transform_short_point(&matrix, origin, &vector, candidate);
        if (!camera_clip_path(origin, candidate))
            continue;
        camera_view.pos[0] = candidate[0];
        camera_view.pos[2] = candidate[2];
        if (camera_place_height(low))
        {
            camera_view.override_yaw = 0;
            return 1;
        }
        for (uint32 i = 0; i < 3; ++i)
        {
            camera_view.pos[i] = saved[i];
        }
        return 0;
    }
    return 0;
}

void translate_local(const GAME_ROTATION *matrix, uint32 *position, const uint32 *offset)
{
    FUNCTION_MARKER(0x80031E30u, "1.EXE");
    transform_world_point(matrix, position, offset, position);
}

void rotate_world_vector(const GAME_ROTATION *matrix, const uint32 *vector, uint32 *destination)
{
    FUNCTION_MARKER(0x80031BBCu, "1.EXE");
    load_rotation(matrix);
    xport_gte_write_data(0, (uint16)vector[0] | (vector[1] << 16));
    xport_gte_write_data(1, vector[2]);
    xport_gte_execute(0x486012u);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        destination[axis] = xport_gte_read_data(25 + axis);
    }
}

void transform_local_point(const GAME_ROTATION *matrix, const uint32 *origin, uint32 *point)
{
    FUNCTION_MARKER(0x80031EA8u, "1.EXE");
    transform_world_point(matrix, origin, point, point);
}

void move_along_offset(uint32 *position, const uint32 *delta, uint32 step)
{
    FUNCTION_MARKER(0x80055818u, "1.EXE");
    uint32 length = vector_length(delta[0], delta[2]);
    uint32 pitch = vector_bearing(delta[1], length);
    uint32 yaw = vector_bearing(delta[0], delta[2]) + 2048;
    GAME_ROTATION rotation = {0};
    make_pitch_yaw_rotation(pitch, yaw, &rotation);
    const uint32 offset[3] = {0, 0, step};
    translate_local(&rotation, position, offset);
}

void move_toward(uint32 *position, const uint32 *target, uint32 step)
{
    FUNCTION_MARKER(0x800557C0u, "1.EXE");
    uint32 delta[3];
    target_offset(position, target, delta);
    move_along_offset(position, delta, step);
}
