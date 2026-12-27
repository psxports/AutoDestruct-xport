#include "scene_actors.h"
#include "game_random.h"
#include "map_objects.h"
#include "segment_collision.h"
#include "camera_view.h"
#include "game_trig.h"
#include "psx.h"

CAMERA_VIEW camera_view;

uint32 make_pitch_rot(uint32 angle, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055168, "1.EXE");
    uint32 idx = (0 - angle) & 4095;
    sint16 c = game_cosine[idx], s = game_sine[idx];
    GAME_ROTATION rot = {
        {ONE, 0, 0, 0, c, s, 0, (sint16)-s, c}
    };
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = rot.coefficient[i];
    }
    return -s;
}

uint32 make_yaw_rot(uint32 angle, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x800551CC, "1.EXE");
    uint32 idx = angle & 4095;
    sint16 c = game_cosine[idx], s = game_sine[idx];
    GAME_ROTATION rot = {
        {c, 0, s, 0, ONE, 0, (sint16)-s, 0, c}
    };
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = rot.coefficient[i];
    }
    return ONE;
}

uint32 make_roll_rot(uint32 angle, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055228, "1.EXE");
    uint32 idx = (0 - angle) & 4095;
    sint16 c = game_cosine[idx], s = game_sine[idx];
    GAME_ROTATION rot = {
        {c, s, 0, (sint16)-s, c, 0, 0, 0, ONE}
    };
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = rot.coefficient[i];
    }
    return ONE;
}

void load_rot(const GAME_ROTATION *matrix)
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

void compose_rot(const GAME_ROTATION *left, const GAME_ROTATION *right, GAME_ROTATION *dst)
{
    FUNCTION_MARKER(0x80031B20, "1.EXE");
    load_rot(left);
    apply_loaded_rot(right, dst);
}

void apply_loaded_rot(const GAME_ROTATION *src, GAME_ROTATION *dst)
{
    FUNCTION_MARKER(0x80031A54, "1.EXE");
    for (uint32 column = 0; column < 3; ++column)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            xport_gte_write_data(9 + row, (uint16)src->coefficient[3 * row + column]);
        }
        xport_gte_mvmva(0x49E012);
        for (uint32 row = 0; row < 3; ++row)
        {
            dst->coefficient[3 * row + column] = (sint16)xport_gte_read_data(9 + row);
        }
    }
}

void update_camera_view(void)
{
    FUNCTION_MARKER(0x8005E31C, "1.EXE");
    GAME_ROTATION roll = {0}, pitch = {0}, yaw = {0}, tilt = {0};
    const WORLD_VECTOR *dir = &camera_view.dir;
    uint32 distance = vector_len(dir->ux, dir->uz);
    camera_view.pitch = (uint16)vector_bearing(dir->uy, distance);
    if (!camera_view.override_yaw)
    {
        camera_view.yaw = (uint16)(0 - vector_bearing(dir->ux, dir->uz));
    }
    uint32 bank = camera_view.roll;
    if (!camera_control.rear_view)
    {
        bank = 0 - bank;
    }
    make_roll_rot(bank, &roll);
    make_pitch_rot(camera_view.pitch, &pitch);
    make_yaw_rot(camera_view.yaw, &yaw);
    compose_rot(&roll, &pitch, &tilt);
    compose_rot(&tilt, &yaw, &camera_view.view.transform.rot);
    camera_view.clip_angle = (uint16)(2048 - camera_view.yaw & 4095);

    // retain the GTE side effects and use the unclamped fixed-point translation
    sint16 height = (sint16) - ((uint16)camera_control.height);
    sint32 proj[3];
    gte_rotate_packed(tilt.words, (uint32)(uint16)height << 16, 0, proj);
    for (uint32 row = 0; row < 3; ++row)
    {
        sint64 height_product = tilt.coefficient[3 * row + 1] * height;
        camera_view.view.transform.translation.axis[row] = (uint32)(height_product >> 12);
    }
    camera_view.override_yaw = 0;
}

static void project_clip_corner(uint32 *corner, sint32 x, sint32 z)
{
    xport_gte_write_data(0, (uint16)x);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x486012);
    corner[0] = xport_gte_read_data(25);
    xport_gte_read_data(26);
    corner[1] = xport_gte_read_data(27);
}

void update_camera_clip(void)
{
    FUNCTION_MARKER(0x80020E68, "1.EXE");
    uint32 *clip = camera_view.clip;
    GAME_ROTATION rot = {0};
    sint32 far_z = -25000, side = 4660, near_z = 3640, proj, first_x, second_x;
    uint32 mode = camera_control.follow.bypass ? camera_control.follow.prev_clip : camera_control.follow.visible;
    if (mode >= 2)
    {
        near_z = 4000;
        if (mode != 2)
        {
            far_z = -14000;
            if (camera_control.follow.settled == 3 && camera_control.follow.mode == 3)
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
    proj = far_z * 160 / 125;
    make_yaw_rot(camera_view.clip_angle, &rot);
    load_rot(&rot);
    first_x = (proj - side) >> 1;
    second_x = (side - proj) >> 1;
    project_clip_corner(clip, first_x, far_z >> 1);
    project_clip_corner(clip + 2, second_x, far_z >> 1);
    if (camera_control.follow.visible == 3)
    {
        project_clip_corner(clip + 4, second_x, near_z >> 1);
        project_clip_corner(clip + 6, first_x, near_z >> 1);
    }
    else
    {
        project_clip_corner(clip + 4, 0, near_z >> 1);
        clip[6] = xport_gte_read_data(25);
        xport_gte_read_data(26);
        clip[7] = xport_gte_read_data(27);
    }
    for (uint32 i = 0; i < 8; ++i)
    {
        clip[i] *= 2;
    }
    camera_control.follow.prev_clip = camera_control.follow.visible;
}

void transform_short_point(const GAME_ROTATION *matrix, const WORLD_VECTOR *translation, const SHORT_POINT *vector, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x80031CE8, "1.EXE");
    load_rot(matrix);
    uint32 ty = translation->uy;
    uint32 tz = translation->uz;
    xport_gte_write_control(5, translation->ux);
    xport_gte_write_control(6, ty);
    xport_gte_write_control(7, tz);
    xport_gte_write_data(0, vector->words[0]);
    xport_gte_write_data(1, vector->words[1]);
    xport_gte_mvmva(0x480012);
    dst->ux = xport_gte_read_data(25);
    dst->uy = xport_gte_read_data(26);
    dst->uz = xport_gte_read_data(27);
}

void project_camera_offset(GAME_ROTATION *matrix, const WORLD_VECTOR *translation, const SHORT_POINT *vector, uint32 angle, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x8005B9A0, "1.EXE");
    make_yaw_rot(angle, matrix);
    transform_short_point(matrix, translation, vector, dst);
}

uint32 make_scene_rot(uint32 x, uint32 y, uint32 z, GAME_ROTATION *output)
{
    uint32 yp = y + x & 0xFFF;
    uint32 ym = y - x & 0xFFF;
    uint32 zp = z + x & 0xFFF;
    uint32 zm = z - x & 0xFFF;
    uint32 neg = 0 - z - y;
    uint32 diff = y - z;
    uint32 np = neg + x & 0xFFF;
    uint32 nm = neg - x & 0xFFF;
    uint32 dp = diff + x & 0xFFF;
    uint32 dm = diff - x & 0xFFF;
    FUNCTION_MARKER(0x80054D38, "1.EXE");
    output->coefficient[2] = (sint16)((game_sine[yp] + game_sine[ym]) >> 1);
    output->coefficient[8] = (sint16)((game_cosine[yp] + game_cosine[ym]) >> 1);
    output->coefficient[3] = (sint16)((game_sine[zp] + game_sine[zm]) >> 1);
    output->coefficient[4] = (sint16)((game_cosine[zm] + game_cosine[zp]) >> 1);
    sint32 m07_sum = ((game_sine[nm] - game_sine[np]) >> 2) + (game_cosine[neg & 0xFFF] >> 1);
    sint32 m16_sum = ((game_cosine[np] - game_cosine[nm]) >> 2) + (game_sine[neg & 0xFFF] >> 1);
    output->coefficient[5] = game_sine[(0 - x) & 0xFFF];
    sint32 m07_diff = ((game_sine[dp] - game_sine[dm]) >> 2) + (game_cosine[diff & 0xFFF] >> 1);
    sint32 m16_diff = ((game_cosine[dm] - game_cosine[dp]) >> 2) + (game_sine[diff & 0xFFF] >> 1);
    output->coefficient[6] = (sint16)(m16_sum - m16_diff);
    output->coefficient[7] = (sint16)(m07_diff - m07_sum);
    output->coefficient[0] = (sint16)(m07_sum + m07_diff);
    sint32 row0_y = m16_sum + m16_diff;
    output->coefficient[1] = (sint16)row0_y;
    return row0_y;
}

void rotate_short_vector(const GAME_ROTATION *matrix, const sint16 *vector, sint16 *dst)
{
    FUNCTION_MARKER(0x80031C1C, "1.EXE");
    uint32 xy = (uint16)vector[0] | (uint32)(uint16)vector[1] << 16;
    sint32 result[3];
    gte_rotate_packed(matrix->words, xy, (uint16)vector[2], result);
    for (uint32 i = 0; i < 3; ++i)
    {
        dst[i] = (sint16)result[i];
    }
}

uint32 make_model_rot(uint32 x, uint32 y, uint32 z, GAME_ROTATION *matrix)
{
    uint32 negative_sum = 0 - z - y;
    uint32 difference = y - z;
    uint32 ymx = y - x & 0xFFF;
    uint32 ypx = y + x & 0xFFF;
    uint32 zpx = z + x & 0xFFF;
    uint32 zmx = z - x & 0xFFF;
    uint32 nm = negative_sum - x & 0xFFF;
    uint32 dm = difference - x & 0xFFF;
    uint32 np = negative_sum + x & 0xFFF;
    uint32 dp = difference + x & 0xFFF;
    FUNCTION_MARKER(0x80054F40, "1.EXE");
    matrix->coefficient[2] = game_sine[y & 0xFFF];
    matrix->coefficient[0] = (sint16)((game_cosine[difference & 0xFFF] + game_cosine[negative_sum & 0xFFF]) >> 1);
    matrix->coefficient[1] = (sint16)((game_sine[negative_sum & 0xFFF] + game_sine[difference & 0xFFF]) >> 1);
    matrix->coefficient[5] = (sint16)((game_sine[ymx] - game_sine[ypx]) >> 1);
    matrix->coefficient[8] = (sint16)((game_cosine[ypx] + game_cosine[ymx]) >> 1);
    // round each Q12 contribution separately before combining rows
    sint32 m46_zpx = ((game_sine[dm] - game_sine[nm]) >> 2) + (game_cosine[zpx] >> 1);
    sint32 m37_zpx = ((game_cosine[dm] - game_cosine[nm]) >> 2) + (game_sine[zpx] >> 1);
    sint32 m46_zmx = ((game_sine[np] - game_sine[dp]) >> 2) + (game_cosine[zmx] >> 1);
    sint32 m37_zmx = ((game_cosine[np] - game_cosine[dp]) >> 2) + (game_sine[zmx] >> 1);
    matrix->coefficient[3] = (sint16)(m37_zpx + m37_zmx);
    matrix->coefficient[4] = (sint16)(m46_zmx + m46_zpx);
    matrix->coefficient[6] = (sint16)(m46_zmx - m46_zpx);
    sint32 row2_y = m37_zpx - m37_zmx;
    matrix->coefficient[7] = (sint16)row2_y;
    return row2_y;
}

uint32 rotate_model(MODEL_ANGLES angles, GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055134, "1.EXE");
    return make_model_rot(((sint16)angles.x), ((sint16)angles.y), ((sint16)angles.z), matrix);
}

void transform_next_point(const SHORT_POINT *src, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x80031CC0, "1.EXE");
    xport_gte_write_data(0, src->words[0]);
    xport_gte_write_data(1, src->words[1]);
    xport_gte_mvmva(0x480012);
    dst->ux = xport_gte_read_data(25);
    dst->uy = xport_gte_read_data(26);
    dst->uz = xport_gte_read_data(27);
}

uint32 make_pitch_yaw_rot(uint32 pitch, uint32 yaw, GAME_ROTATION *matrix)
{
    uint32 x, y, sum, difference;
    sint32 sum_c, diff_c, sum_s, diff_s;
    FUNCTION_MARKER(0x80055288, "1.EXE");
    y = (0 - yaw) & 0xFFF;
    x = (0 - pitch) & 0xFFF;
    sum = x + y & 0xFFF;
    difference = x - y & 0xFFF;
    sum_c = game_cosine[sum];
    diff_c = game_cosine[difference];
    sum_s = game_sine[sum];
    diff_s = game_sine[difference];
    matrix->coefficient[0] = game_cosine[y];
    sint32 yaw_s = game_sine[y];
    matrix->coefficient[1] = (sint16)((diff_c - sum_c) >> 1);
    matrix->coefficient[8] = (sint16)((diff_c + sum_c) >> 1);
    matrix->coefficient[6] = (sint16)yaw_s;
    matrix->coefficient[4] = game_cosine[x];
    sint32 tilt_z = -((diff_s + sum_s) >> 1);
    uint32 pitch_s = game_sine[x];
    matrix->coefficient[7] = (sint16)tilt_z;
    matrix->coefficient[2] = (sint16)((diff_s - sum_s) >> 1);
    matrix->coefficient[3] = 0;
    matrix->coefficient[5] = (sint16)pitch_s;
    return tilt_z;
}

void set_identity_rot(GAME_ROTATION *matrix)
{
    FUNCTION_MARKER(0x80055A70, "1.EXE");
    for (uint32 i = 0; i < 9; ++i)
    {
        matrix->coefficient[i] = i % 4 == 0 ? ONE : 0;
    }
}

void camera_rotate_offset(const GAME_ROTATION *matrix, const SHORT_POINT *offset, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x80031B6C, "1.EXE");
    sint32 output[3];
    gte_rotate_packed(matrix->words, offset->words[0], offset->words[1], output);
    SHORT_POINT point = *offset;
    for (uint32 row = 0; row < 3; ++row)
    {
        const sint16 *axis = &matrix->coefficient[row * 3];
        sint64 dot = axis[0] * point.x + (sint64)axis[1] * point.y + axis[2] * point.z;
        dst->axis[row] = (uint32)(dot >> 12);
    }
}

void camera_offset(const WORLD_VECTOR *pos, const WORLD_VECTOR *origin, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x8005B2AC, "1.EXE");
    for (uint32 i = 0; i < 3; ++i)
    {
        dst->axis[i] = pos->axis[i] - origin->axis[i];
    }
}

void target_offset(const WORLD_VECTOR *pos, const WORLD_VECTOR *target, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x8006E708, "1.EXE");
    for (uint32 i = 0; i < 3; ++i)
    {
        dst->axis[i] = pos->axis[i] - target->axis[i];
    }
}

uint32 target_distance(const WORLD_VECTOR *pos, const WORLD_VECTOR *target)
{
    FUNCTION_MARKER(0x8006E748, "1.EXE");
    WORLD_VECTOR delta;
    target_offset(pos, target, &delta);
    return vector_len(vector_len(delta.ux, delta.uy), delta.uz);
}

static sint32 camera_probe_ground(const WORLD_VECTOR *pos, sint32 dx, sint32 dz, uint32 layer_y)
{
    FUNCTION_MARKER(0x8005B434, "1.EXE");
    WORLD_VECTOR probe = {pos->ux + dx, layer_y, pos->uz + dz};
    return (sint32)(0 - terrain_height(&probe, NULL, NULL, NULL));
}

static uint32 camera_ground(WORLD_VECTOR *pos, uint32 layer_y)
{
    FUNCTION_MARKER(0x8005B47C, "1.EXE");
    pos->uy += 150;
    uint32 height = 0 - terrain_height(pos, NULL, NULL, NULL);
    pos->uy -= 150;
    if (height)
    {
        camera_view.ground_height = (sint16)height;
        return height;
    }
    uint32 reference = camera_view.ground_height;
    sint32 samples[3];
    samples[0] = camera_probe_ground(pos, 128, 128, layer_y);
    samples[1] = camera_probe_ground(pos, 47, -175, layer_y);
    samples[2] = camera_probe_ground(pos, -175, 47, layer_y);
    sint32 sum = 0;
    uint32 count = 0;
    for (sint32 i = 2; i >= 0; --i)
    {
        uint32 delta = samples[i] - reference;
        if (samples[i] && ((sint32)delta < 0 ? (sint32)(0 - delta) : (sint32)delta) < 128)
        {
            sum += ((uint32)samples[i]);
            ++count;
        }
    }
    return count ? (uint32)(sum / (sint32)count) : reference;
}

static void camera_set_clearance(WORLD_VECTOR *pos, uint32 clearance)
{
    FUNCTION_MARKER(0x8005B5D8, "1.EXE");
    // the original fallback probe inherits the saved camera address as a height
    pos->uy = camera_ground(pos, 0x800A7EE4) - clearance;
}

void camera_limit_height(WORLD_VECTOR *pos, uint32 height, uint32 clearance)
{
    FUNCTION_MARKER(0x8005B614, "1.EXE");
    uint32 limit = camera_ground(pos, clearance) - clearance;
    if ((sint32)limit < (sint32)height)
        pos->uy = limit;
}

uint32 camera_clip_path(const WORLD_VECTOR *origin, WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8005D6CC, "1.EXE");
    WORLD_VECTOR n = *origin;
    if ((uint16)seg_clear_path(&n, pos, 1))
        return 0;
    pos->ux += ((sint16)((n.x >> 8) * 2u));
    pos->uz += ((sint16)((n.z >> 8) * 2u));
    return 1;
}

void transform_add_offset(const GAME_ROTATION *matrix, WORLD_VECTOR *pos, const SHORT_POINT *offset)
{
    FUNCTION_MARKER(0x80031DC8, "1.EXE");
    transform_short_point(matrix, pos, offset, pos);
}

void transform_world_point(const GAME_ROTATION *matrix, const WORLD_VECTOR *translation, const WORLD_VECTOR *vector, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x80031D50, "1.EXE");
    SHORT_POINT offset = {
        .words = {(uint16)vector->ux | vector->uy << 16, vector->uz}
    };
    transform_short_point(matrix, translation, &offset, dst);
}

uint32 camera_target_distant(void)
{
    FUNCTION_MARKER(0x8005D780, "1.EXE");
    WORLD_VECTOR delta;
    camera_offset(&camera_view.pos, &scene_actors.camera_target->draw.pos, &delta);
    return (sint32)vector_len(delta.ux, delta.uz) >= 4097;
}

uint32 camera_place_height(uint32 low)
{
    FUNCTION_MARKER(0x8005D800, "1.EXE");
    WORLD_VECTOR *pos = &camera_view.pos;
    uint32 height;
    pos->uy = scene_actors.camera_target->draw.pos.uy - (low ? 150 : 350);
    camera_set_clearance(pos, low ? (game_random() & 255) + 150 : (game_random() & 511) + 700);
    height = scene_actors.camera_target->draw.pos.uy;
    if (low && (sint32)(pos->uy - height) < -405)
        return 0;
    return (sint32)height >= pos->y;
}

uint32 camera_try_side_view(uint32 orientation, uint32 low)
{
    FUNCTION_MARKER(0x8005D8D4, "1.EXE");
    WORLD_VECTOR saved = camera_view.pos;
    ACTOR *object = scene_actors.camera_target;
    uint32 angle = ((sint16)object->methods->heading(object)) + 2048;
    object = scene_actors.camera_target;
    if ((sint32)object->methods->speed(object) >> 16 < 2)
        angle = orientation;
    GAME_ROTATION matrix;
    make_yaw_rot(angle, &matrix);
    for (uint32 side = 0; side < 2; ++side)
    {
        SHORT_POINT vector = {0};
        WORLD_VECTOR candidate;
        set_map_probe_offset(&vector);
        if (side)
            vector.x = (sint16)-vector.x;
        const WORLD_VECTOR *origin = &scene_actors.camera_target->draw.pos;
        transform_short_point(&matrix, origin, &vector, &candidate);
        if (!camera_clip_path(origin, &candidate))
            continue;
        camera_view.pos.ux = candidate.ux;
        camera_view.pos.uz = candidate.uz;
        if (camera_place_height(low))
        {
            camera_view.override_yaw = 0;
            return 1;
        }
        camera_view.pos = saved;
        return 0;
    }
    return 0;
}

void translate_local(const GAME_ROTATION *matrix, WORLD_VECTOR *pos, const WORLD_VECTOR *offset)
{
    FUNCTION_MARKER(0x80031E30, "1.EXE");
    transform_world_point(matrix, pos, offset, pos);
}

void rotate_world_vector(const GAME_ROTATION *matrix, const WORLD_VECTOR *vector, WORLD_VECTOR *dst)
{
    FUNCTION_MARKER(0x80031BBC, "1.EXE");
    load_rot(matrix);
    xport_gte_write_data(0, (uint16)vector->ux | vector->uy << 16);
    xport_gte_write_data(1, vector->uz);
    xport_gte_execute(0x486012);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        dst->axis[axis] = xport_gte_read_data(25 + axis);
    }
}

void transform_local_point(const GAME_ROTATION *matrix, const WORLD_VECTOR *origin, WORLD_VECTOR *point)
{
    FUNCTION_MARKER(0x80031EA8, "1.EXE");
    transform_world_point(matrix, origin, point, point);
}

void move_along_offset(WORLD_VECTOR *pos, const WORLD_VECTOR *delta, uint32 step)
{
    FUNCTION_MARKER(0x80055818, "1.EXE");
    uint32 len = vector_len(delta->ux, delta->uz);
    uint32 pitch = vector_bearing(delta->uy, len);
    uint32 yaw = vector_bearing(delta->ux, delta->uz) + 2048;
    GAME_ROTATION rot = {0};
    make_pitch_yaw_rot(pitch, yaw, &rot);
    const WORLD_VECTOR offset = {0, 0, step};
    translate_local(&rot, pos, &offset);
}

void move_toward(WORLD_VECTOR *pos, const WORLD_VECTOR *target, uint32 step)
{
    FUNCTION_MARKER(0x800557C0, "1.EXE");
    WORLD_VECTOR delta;
    target_offset(pos, target, &delta);
    move_along_offset(pos, &delta, step);
}
