#include <string.h>
#include <stdlib.h>

#include "camera_view.h"
#include "player_state.h"
#include "mission.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "game_display.h"
#include "map_objects.h"
#include "map_window.h"
#include "segment_collision.h"
#include "sound_bank.h"
#include "controller.h"
#include "psx.h"

CAMERA_CONTROL camera_control;
static FOLLOW_CAMERA saved_camera;
static WORLD_VECTOR saved_pos;

void save_camera(void)
{
    FUNCTION_MARKER(0x8005E640, "1.EXE");
    saved_camera = camera_control.follow;
    saved_pos = camera_view.pos;
}

void restore_camera(void)
{
    FUNCTION_MARKER(0x8005E6CC, "1.EXE");
    camera_control.follow = saved_camera;
    camera_view.pos = saved_pos;
}

void initialize_follow_camera(void)
{
    FUNCTION_MARKER(0x8005CA28, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    camera->offset = camera->saved_offset = camera->dst = (SHORT_POINT){.y = -250, .z = 600};
    camera->distance = 600;
    camera->visible = camera->mode = camera->enclosed_mode = 1;
    for (int i = 7; i >= 0; --i)
    {
        uint32 angle = (8 - i) * 512 & 4095;
        camera->probes[i].x = (sint16)((61 * game_sine[angle]) >> 11);
        camera->probes[i].y = 0;
        camera->probes[i].z = (sint16)((61 * game_cosine[angle]) >> 11);
    }
    sound_reset_reverb();
    camera_control.state = 0;
}

void face_camera_target(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8005B70C, "1.EXE");
    camera_offset(pos, &camera_view.pos, &camera_view.dir);
}

uint32 camera_distance(void)
{
    FUNCTION_MARKER(0x8005BEEC, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    const WORLD_VECTOR *delta = &camera->distance_offset;
    uint32 len = vector_len(vector_len(delta->ux, delta->uz), delta->uy);
    camera->distance = (uint16)len;
    return len;
}

void reset_follow_camera(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005BF3C, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    GAME_ROTATION matrix = {0};
    WORLD_VECTOR delta;
    project_camera_offset(&matrix, &actor->draw.pos, &camera->dst, ((sint16)player_state.yaw), &camera->pos);
    for (int i = 0; i < 3; ++i)
    {
        camera_view.pos.axis[i] = camera->pos.axis[i];
        camera->distance_offset.axis[i] = camera->offset.axis[i];
    }
    camera_offset(&actor->draw.pos, &camera->pos, &delta);
    camera->distance = (uint16)vector_len(vector_len(delta.ux, delta.uz), delta.uy);
    camera->step = 10000;
    camera_view.roll = camera_view.override_yaw = 0;
    camera_view.listener_yaw = camera->orbit = player_state.yaw;
    camera_control.height = camera_view.pos.uy;
    face_camera_target(&actor->draw.pos);
}

static void increase_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8005E198, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    if (!camera->enclosure || !camera->mode)
    {
        camera->refresh = 1;
        camera->visible = camera->mode = camera->enclosure ? 1 : (uint8)mode;
    }
}

static void decrease_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8005E200, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    if (!camera->enclosure || camera->mode)
    {
        camera->refresh = 1;
        camera->mode = camera->enclosure ? 1 : (uint8)mode;
    }
}

void request_camera_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8005E258, "1.EXE");
    if ((sint32)mode < 0)
        mode = 0;
    if (mode > 3)
        mode = 3;
    if (camera_control.follow.mode < mode)
        increase_mode(mode);
    else if (camera_control.follow.mode > mode)
        decrease_mode(mode);
}

void raise_camera_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8005E2BC, "1.EXE");
    if ((sint32)mode < 0 || camera_control.follow.mode >= mode)
        return;
    if (mode > 3)
        mode = 3;
    if (camera_control.follow.mode < mode)
    {
        increase_mode(mode);
        camera_control.follow.step = 50;
    }
}

void set_orbit_mode(uint32 mode, uint32 step)
{
    FUNCTION_MARKER(0x8005E114, "1.EXE");
    request_camera_mode((sint32)mode <= 0 ? 1 : mode);
    camera_control.follow.step = (uint16)step;
    camera_control.follow.orbit = camera_view.listener_yaw;
}

void select_camera_offset(void)
{
    FUNCTION_MARKER(0x8005C560, "1.EXE");
    static const sint16 height[] = {-150, -250, -1000, -5500};
    static const sint16 depth[] = {50, 600, 1200, 100};
    FOLLOW_CAMERA *camera = &camera_control.follow;
    uint32 mode = camera->mode;
    if (mode >= 4)
        abort();
    camera->dst = (SHORT_POINT){.y = height[mode], .z = depth[mode]};
    if (mode)
        camera_view.roll = 0;
}

static int inside_camera_wall(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8003095C, "1.EXE");
    uint32 x = pos->ux, z = pos->uz;
    uint32 base_x = x & 0xFFFFF000, base_z = z & 0xFFFFF000;
    uint32 cell = ((sint32)x >> 12) + 80 * ((sint32)z >> 12);
    sint32 height;
    uint32 wall_ref;
    uint32 cursor = select_terrain_band(first_terrain_band(cell), 0 - pos->uy)->walls;
    if (cursor == 0xFFFF)
        return 0;
    height = 0 - pos->uy;
    do
    {
        uint32 px[4], pz[4], i;
        int inside = 1;
        wall_ref = map_objects.wall_lists[cursor++];
        const TERRAIN_WALL *polygon = &map_objects.walls[wall_ref & 0x7FFF];
        if (height < polygon->top && polygon->bottom < height)
        {
            for (i = 0; i < 4; ++i)
            {
                px[i] = base_x + polygon->corners[i].x;
                pz[i] = base_z + polygon->corners[i].z;
            }
            x = pos->ux;
            z = pos->uz;
            for (i = 0; i < 4; ++i)
            {
                uint32 next = i + 1 & 3;
                if ((sint32)((pz[i] - pz[next]) * (x - px[next]) + (px[next] - px[i]) * (z - pz[next])) < 0)
                {
                    inside = 0;
                    break;
                }
            }
            if (inside)
                return 1;
        }
    } while (!(wall_ref & 0x8000));
    return 0;
}

static int clip_camera(const WORLD_VECTOR *origin, WORLD_VECTOR *pos, const WORLD_VECTOR *prev, const SHORT_POINT *probes)
{
    FUNCTION_MARKER(0x80030BAC, "1.EXE");
    WORLD_VECTOR probe_start, probe_end, original;
    probe_start = *prev;
    original = *pos;
    int hit = (uint16)clip_seg_to_map(&probe_start, &original) != 0;
    probe_start = *pos;
    probe_end = *pos;
    probe_start.uy += 200;
    probe_end.uy -= 200;
    if (inside_camera_wall(&probe_end) || inside_camera_wall(&probe_start))
    {
        hit = 1;
        pos->uy = prev->uy;
    }
    probe_start.ux = origin->ux;
    probe_start.uz = origin->uz;
    probe_start.uy = pos->uy;
    if (inside_camera_wall(&probe_start))
    {
        pos->ux = original.ux;
        pos->uz = original.uz;
        hit = 1;
    }
    else
    {
        probe_end.uy = pos->uy;
        if ((uint16)clip_seg_to_map(&probe_start, &probe_end))
        {
            *pos = probe_end;
            hit = 1;
        }
    }
    probe_start = *pos;
    probe_end.uy = pos->uy;
    for (int i = 0; i < 8; ++i)
    {
        probe_end.ux = pos->ux + probes[i].x;
        probe_end.uz = pos->uz + probes[i].z;
        if ((uint16)clip_seg_to_map(&probe_start, &probe_end))
        {
            hit = 1;
            if (probe_start.ux)
                pos->ux = probe_end.ux - probes[i].x;
            if (probe_start.uz)
                pos->uz = probe_end.uz - probes[i].z;
            probe_start.ux = pos->ux;
            probe_start.uz = pos->uz;
        }
    }
    return hit;
}

static void adjust_camera_distance(const WORLD_VECTOR *origin, WORLD_VECTOR *pos, const WORLD_VECTOR *prev, const GAME_ROTATION *rot, uint32 angle, uint32 snap)
{
    FUNCTION_MARKER(0x8005BD4C, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    int hit = 0;
    if (!(camera->bypass & 1) && !snap)
    {
        hit = clip_camera(origin, pos, prev, camera->probes);
        camera_limit_height(pos, camera->pos.uy, 175);
    }
    if (!hit && !(camera->bypass & 1))
    {
        camera_view.yaw = (uint16)(0 - angle - 2048);
        camera_view.override_yaw = 1;
    }
    WORLD_VECTOR delta;
    camera_offset(pos, origin, &delta);
    uint32 distance = vector_len(vector_len(delta.ux, delta.uz), delta.uy);
    WORLD_VECTOR goal = {0, delta.uy, vector_len(delta.ux, delta.uz)};
    if ((sint32)(50 * frame_ticks) >= (sint32)(distance - ((sint16)camera->distance)) || snap)
        camera->distance_offset = goal;
    else
    {
        move_toward(&camera->distance_offset, &goal, 50 * frame_ticks);
        transform_world_point(rot, origin, &camera->distance_offset, pos);
    }
}

static uint32 clamp_camera_height(uint32 y)
{
    FUNCTION_MARKER(0x8005BA08, "1.EXE");
    sint32 minimum = map_objects.number == 2 ? -17000 : map_objects.number == 4 ? -15000 : map_objects.number == 1 ? -9000 : -7800;
    return (sint32)y >= minimum ? y : (uint32)minimum;
}

static int camera_input(FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8005C31C, "1.EXE");
    uint32 button = camera_control.buttons, choice = camera->mode, secondary = camera->enclosure;
    if (!(pad_kind() & 65535) || (sint16)pad_kind() == 3)
    {
        if (button & 4 && (choice < 3 && !secondary || secondary && !choice))
        {
            camera->settled = 255;
            ++choice;
            camera->mode = choice;
            camera->visible = choice;
            if (secondary)
                camera->enclosed_mode = choice;
            return 1;
        }
        if (button & 1 && (choice && !secondary || secondary && choice < 2 && choice))
        {
            camera->settled = 255;
            --choice;
            camera->mode = choice;
            if (secondary)
                camera->enclosed_mode = choice;
            return 1;
        }
        return 0;
    }
    if ((sint16)pad_kind() != 2 || !(button & 4))
        return 0;
    if (choice >= 4 || secondary)
    {
        if (!secondary || choice >= 2)
            return 0;
    }
    ++choice;
    camera->mode = choice;
    uint32 update = 1;
    if (choice == 4)
    {
        choice = 0;
        camera->mode = 0;
        camera->step = 10000;
        update = 0;
    }
    if (choice == 2 && secondary)
    {
        choice = 0;
        camera->mode = 0;
        update = 0;
    }
    if (update)
        camera->visible = choice;
    if (secondary)
        camera->enclosed_mode = choice;
    return 1;
}

static SHORT_POINT camera_difference(SHORT_POINT minuend, SHORT_POINT subtrahend)
{
    FUNCTION_MARKER(0x8005B2EC, "1.EXE");
    return (SHORT_POINT){.x = (sint16)(minuend.x - subtrahend.x), .y = (sint16)(minuend.y - subtrahend.y), .z = (sint16)(minuend.z - subtrahend.z)};
}

static void step_offset(SHORT_POINT *pos, const SHORT_POINT *target, uint32 distance)
{
    FUNCTION_MARKER(0x8005C194, "1.EXE");
    uint32 angle = vector_bearing(target->y - pos->y, target->z - pos->z) & 4095;
    uint32 scale = frame_ticks << 8;
    sint32 product = distance * game_sine[angle];
    product = (uint32)(product >> 12) << 16;
    product = (product >> 8) * scale;
    pos->y += product >> 16;
    product = distance * game_cosine[angle];
    product = (uint32)(product >> 12) << 16;
    product = (product >> 8) * scale;
    pos->z += product >> 16;
}

static int interpolate_offset(FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8005C270, "1.EXE");
    SHORT_POINT delta = camera_difference(camera->offset, camera->dst);
    sint32 distance = vector_len(delta.z, delta.y);
    uint32 step = ((sint16)camera->step);
    if (distance < (sint32)(step * frame_ticks))
    {
        camera->offset = camera->dst;
        return 1;
    }
    step_offset(&camera->offset, &camera->dst, step);
    return 0;
}

static void settle_camera(FOLLOW_CAMERA *camera)
{
    if (interpolate_offset(camera) && !memcmp(&camera->pos, &camera_view.pos, sizeof camera->pos))
        camera->visible = camera->settled = camera->mode;
}

static void update_enclosure(FOLLOW_CAMERA *camera, const WORLD_VECTOR *pos, uint32 angle)
{
    FUNCTION_MARKER(0x8005C5A4, "1.EXE");
    uint32 state = camera->enclosure, flags;
    WORLD_VECTOR probe_pos;
    GAME_ROTATION matrix = {0};
    switch (state)
    {
        case 0:
            probe_pos = camera_view.pos;
            camera->saved_offset = camera->offset;
            if (terrain_pair_flags(pos, &probe_pos) & 3)
                camera->enclosure = 1;
            break;
        case 1:
            flags = camera->mode;
            camera->prev_mode = (uint8)flags;
            if (flags >= 2)
            {
                camera->saved_offset = camera->offset;
                flags = camera->enclosed_mode;
                camera->refresh = 1;
                camera->bypass = 1;
                camera->step = 10000;
                camera->visible = (uint8)flags;
                camera->settled = (uint8)flags;
                camera->mode = (uint8)flags;
            }
            sound_request_reverb(1);
            camera->enclosure = 2;
            break;
        case 2:
        case 3:
        case 4:
            if (state == 2)
                camera->bypass = 0;
            const SHORT_POINT *sel = camera->offset.z >= camera->saved_offset.z ? &camera->offset : &camera->saved_offset;
            project_camera_offset(&matrix, pos, sel, ((sint16)angle), &probe_pos);
            probe_pos.uy = pos->uy;
            if (state == 3 && map_objects.number == 4)
                break;
            flags = terrain_pair_flags(pos, &probe_pos) & 3;
            if (state == 2)
            {
                if (flags == 3)
                    camera->enclosure = 3;
                if (!flags && map_objects.number != 4)
                    camera->enclosure = 5;
            }
            else if (state == 3)
            {
                if (flags == 2)
                    camera->enclosure = 4;
                if (flags == 1)
                    camera->enclosure = 2;
                if (!flags)
                    camera->enclosure = 5;
            }
            else
            {
                if (!flags)
                    camera->enclosure = 5;
                if (flags == 3)
                    camera->enclosure = 3;
            }
            break;
        case 5:
            camera->enclosure = 0;
            sound_request_reverb(0);
            flags = camera->prev_mode;
            camera->step = 50;
            if (flags >= 2)
                request_camera_mode(flags);
            break;
        default:
            break;
    }
    sound_update_reverb();
}

static void probe_enclosure(FOLLOW_CAMERA *camera, const WORLD_VECTOR *target)
{
    FUNCTION_MARKER(0x8005C8A4, "1.EXE");
    WORLD_VECTOR pos;
    pos = *target;
    update_enclosure(camera, &pos, camera->angle);
}

static void cockpit_view(FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8005B76C, "1.EXE");
    ACTOR *owner = scene_actors.camera_target;
    SHORT_POINT offset = {.z = 50};
    SHORT_POINT displacement = camera->offset;
    WORLD_VECTOR relative;
    if (camera_control.rear_view)
    {
        offset.z = 550;
        displacement.z = (sint16)-displacement.z;
    }
    load_rot(&owner->draw.rot);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, owner->draw.pos.axis[i]);
    }
    xport_gte_write_data(0, displacement.words[0]);
    xport_gte_write_data(1, displacement.words[1]);
    xport_gte_execute(0x480012);
    xport_gte_write_data(2, offset.words[0]);
    xport_gte_write_data(3, offset.words[1]);
    for (uint32 i = 0; i < 3; ++i)
    {
        camera->pos.axis[i] = camera_view.pos.axis[i] = xport_gte_read_data(25 + i);
    }
    xport_gte_execute(0x488012);
    camera_control.height = camera_view.pos.uy;
    xport_gte_write_data(4, 200 << 16);
    xport_gte_write_data(5, 300);
    for (uint32 i = 0; i < 3; ++i)
    {
        relative.axis[i] = xport_gte_read_data(25 + i);
    }
    xport_gte_execute(0x496012);
    for (uint32 i = 0; i < 3; ++i)
    {
        camera_view.dir.axis[i] = relative.axis[i] - camera_view.pos.axis[i] - xport_gte_read_data(25 + i);
    }
}

static void chase_view(FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8005BA64, "1.EXE");
    ACTOR *owner = scene_actors.camera_target;
    MODEL_ANGLES angles;
    GAME_ROTATION matrix = {0};
    WORLD_VECTOR prev, relative;
    sint32 heading = (sint16)player_state.yaw;
    sint32 speed = (sint32)owner->methods->speed(owner) >> 16;
    if (speed < 10)
        speed = 15;
    else if (speed >= 21)
        speed = 20;
    owner->methods->orientation(owner, &angles);
    uint32 difference = heading - (sint16)angles.y & 4095;
    if (difference > 1024 && difference < 3072)
        heading += 2048;
    camera->angle = (uint16)approach_angle(((sint16)camera->angle), ((sint16)heading), speed);
    uint32 angle = ((sint16)camera->angle) + (camera_control.rear_view ? 2048 : 0);
    make_yaw_rot(angle, &matrix);
    load_rot(&matrix);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, owner->draw.pos.axis[i]);
    }
    xport_gte_write_data(0, camera->offset.words[0]);
    xport_gte_write_data(1, camera->offset.words[1]);
    xport_gte_execute(0x480012);
    for (uint32 i = 0; i < 3; ++i)
    {
        prev.axis[i] = camera_view.pos.axis[i];
        camera->pos.axis[i] = xport_gte_read_data(25 + i);
    }
    xport_gte_write_data(2, 200 << 16);
    xport_gte_write_data(3, 300);
    xport_gte_execute(0x48E012);
    for (uint32 i = 0; i < 3; ++i)
    {
        camera_view.pos.axis[i] = camera->pos.axis[i];
        relative.axis[i] = xport_gte_read_data(25 + i);
    }
    camera->pos.uy = camera_view.pos.uy = clamp_camera_height(camera_view.pos.uy);
    adjust_camera_distance(&owner->draw.pos, &camera_view.pos, &prev, &matrix, angle, 0);
    for (int i = 0; i < 3; ++i)
    {
        camera_view.dir.axis[i] = owner->draw.pos.axis[i] - camera_view.pos.axis[i] - relative.axis[i];
    }
    camera_control.height = camera_view.pos.uy;
}

void update_follow_camera(void)
{
    FUNCTION_MARKER(0x8005C8E4, "1.EXE");
    ACTOR *target = scene_actors.camera_target;
    FOLLOW_CAMERA *camera = &camera_control.follow;
    MODEL_ANGLES angles;
    target->methods->orientation(target, &angles);
    probe_enclosure(camera, &scene_actors.camera_target->draw.pos);
    if (camera->refresh)
    {
        camera->refresh = 0;
        select_camera_offset();
    }
    else
    {
        camera->step = 50;
        if (camera_input(camera))
            select_camera_offset();
    }
    settle_camera(camera);
    // keep following while the collision offset changes
    if (camera->mode)
        chase_view(camera);
    else
    {
        camera_view.roll = (uint16)-angles.z;
        cockpit_view(camera);
        camera->angle = angles.y;
    }
    camera_distance();
}

static void orbit_view(FOLLOW_CAMERA *camera, const WORLD_VECTOR *pos, uint32 snap)
{
    FUNCTION_MARKER(0x8005C074, "1.EXE");
    GAME_ROTATION matrix = {0};
    WORLD_VECTOR prev;
    prev = camera_view.pos;
    camera->angle = (uint16)approach_angle(((sint16)camera->angle), ((sint16)camera->orbit), 20);
    project_camera_offset(&matrix, pos, &camera->offset, ((sint16)camera->angle), &camera->pos);
    camera_view.pos = camera->pos;
    camera->pos.uy = camera_view.pos.uy = clamp_camera_height(camera_view.pos.uy);
    adjust_camera_distance(pos, &camera_view.pos, &prev, &matrix, ((sint16)camera->angle), snap);
    camera_control.height = camera_view.pos.uy;
    face_camera_target(pos);
}

void update_orbit_camera(const WORLD_VECTOR *pos, uint32 check, uint32 snap)
{
    FUNCTION_MARKER(0x8005D5E8, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    if (check)
        probe_enclosure(camera, pos);
    if (camera->refresh)
    {
        camera->refresh = 0;
        select_camera_offset();
    }
    settle_camera(camera);
    orbit_view(camera, pos, snap);
}

void orbit_camera(const WORLD_VECTOR *pos, uint32 transition)
{
    FUNCTION_MARKER(0x8005D5A8, "1.EXE");
    camera_control.follow.orbit += frame_ticks * 3;
    update_orbit_camera(pos, 0, transition);
    camera_view.override_yaw = 0;
}

static uint32 ease_orbit_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8005E178, "1.EXE");
    set_orbit_mode(mode, 50);
    return camera_view.listener_yaw;
}
