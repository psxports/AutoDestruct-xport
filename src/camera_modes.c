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

typedef struct
{
    WORLD_VECTOR target, origin;
    sint16 speed, state;
    uint16 timer, mode;
} MESSAGE_CAMERA;

static MESSAGE_CAMERA move;

static void start_camera_transition(uint32 mode, const WORLD_VECTOR *pos, sint16 state)
{
    FUNCTION_MARKER(0x8005CB04, "1.EXE");
    move.target = *pos;
    move.speed = 0;
    move.state = state;
    move.mode = (sint32)mode <= 0 ? 1 : (uint16)mode;
    ACTOR *player = mission_targets.player;
    if (player->flags != 1)
        player->flags |= 0x82;
}

void start_camera_move(uint32 mode, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8005CBC8, "1.EXE");
    start_camera_transition(mode, pos, 0);
}

static void start_camera_cut(uint32 mode, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8005CBE8, "1.EXE");
    start_camera_transition(mode, pos, -1);
}

void start_message_camera(uint32 mode, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80034820, "1.EXE");
    if (camera_control.message_started)
        start_camera_move(mode, pos);
    else
    {
        start_camera_cut(mode, pos);
        camera_control.message_started = 1;
    }
}

void snap_message_camera(void)
{
    FUNCTION_MARKER(0x8005CB7C, "1.EXE");
    move.origin = move.target;
    camera_view.pos = move.target;
    camera_view.pos.uy -= 400;
}

void set_camera_origin(const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x8005CC08, "1.EXE");
    move.origin = *pos;
}

static int camera_settled(const FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8005CC34, "1.EXE");
    return camera->mode == camera->settled && camera->mode == camera->visible;
}

static uint32 approach_coord(uint32 cur, uint32 target, uint32 step)
{
    sint32 difference = target - cur;
    FUNCTION_MARKER(0x8005B32C, "1.EXE");
    if (difference > 0)
        return difference < (sint32)step ? target : cur + step;
    return (sint32)(0 - step) < difference ? target : cur - step;
}

static sint32 travel_rate(const WORLD_VECTOR *delta)
{
    FUNCTION_MARKER(0x8005B364, "1.EXE");
    sint32 d;
    d = scaled_vector_len(delta->ux, delta->uz);
    if (d < 5)
        return 0;
    if (d < 10)
        return 1;
    if (d < 24)
        return 2;
    if (d < 64)
        return 5;
    if (d < 256)
        return 10;
    if (d < 512)
        return 20;
    if (d < 1024)
        return 40;
    if (d < 4096)
        return 60;
    if (d < 8192)
        return 80;
    if (d < 16384)
        return 100;
    if (d <= 32767)
        return 150;
    if (d <= 65535)
        return 200;
    return -1;
}

uint32 update_message_camera(void)
{
    FUNCTION_MARKER(0x8005CC60, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    static const uint8 transitions[] = {1, 20, 40, 60};
    uint32 transition = 0, done = 0;
    WORLD_VECTOR delta, displacement;
    camera_offset(&move.origin, &move.target, &delta);
    uint32 angle = vector_bearing(delta.ux, delta.uz);
    sint32 rate = travel_rate(&delta);
    SHORT_POINT offset = {.z = (sint16)((0 - frame_ticks) * (uint32)move.speed)};
    GAME_ROTATION rot = {0};
    make_yaw_rot(angle, &rot);
    camera_rotate_offset(&rot, &offset, &displacement);
    uint16 tag = (uint16)(map_window.requested_layer << 15);
    terrain_height(&move.origin, NULL, &tag, NULL);
    map_window.requested_layer = tag >> 15;
    uint32 flags = terrain_pair_flags(&move.origin, &move.target) & 3;
    tag = 0;
    terrain_height(&camera_view.pos, NULL, &tag, NULL);
    flags |= tag >> 14 != 0;
    sint32 state = move.state;
    switch (state)
    {
        case -1:
            camera->enclosure = 0;
            camera->angle = camera->orbit;
            set_orbit_mode(flags & 1 ? 1 : 2, 10000);
            move.state = 665;
            transition = 1;
            break;
        case 0:
            camera->enclosure = 0;
            camera->angle = camera->orbit;
            if (move.origin.ux == move.target.ux && move.origin.uy == move.target.uy && move.origin.uz == move.target.uz)
            {
                set_orbit_mode(flags & 1 ? 1 : 2, 50);
                move.state = 665;
            }
            else
                move.state = transitions[flags];
            break;
        case 1:
            set_orbit_mode(3, 50);
            if (rate == -1 || map_objects.number == 1)
                move.state = 10;
            else
            {
                move.state = 2;
                camera->settled = 255;
            }
            break;
        case 2:
            if (camera_settled(camera))
                move.state = 3;
            break;
        case 3:
            move.speed = approach_coord(move.speed, rate, 10);
            move.origin.uy = approach_coord(move.origin.uy, move.target.uy, (sint32)(12800 * (frame_ticks << 8)) >> 16);
            if (!rate)
                move.state = 4;
            break;
        case 4:
            set_orbit_mode(((sint16)move.mode), 50);
            move.state = 5;
            break;
        case 5:
            if (camera_settled(camera))
                move.state = 665;
            break;
        case 10:
        case 21:
        case 41:
        case 61:
            if (!scr_fade.blend)
            {
                start_scr_fade(210, 6, 2);
                move.state = state + 1;
                move.timer = 64;
            }
            else if (scr_fade.complete == 1)
            {
                move.state = state + 2;
                move.timer = 0;
            }
            break;
        case 11:
        case 22:
        case 42:
        case 62:
            move.timer -= (uint16)frame_ticks;
            if ((sint16)move.timer < 0)
                move.state = state + 1;
            break;
        case 12:
            start_scr_fade(210, 6, 3);
            snap_message_camera();
            move.state = 4;
            break;
        case 20:
            move.state = 21;
            break;
        case 23:
            snap_message_camera();
            move.state = 233;
            break;
        case 24:
            set_orbit_mode(((sint16)move.mode), 50);
            move.state = 25;
            break;
        case 25:
        case 44:
            start_scr_fade(210, 6, 3);
            move.state = 665;
            break;
        case 40:
            set_orbit_mode(3, 50);
            move.state = 41;
            break;
        case 43:
            snap_message_camera();
            move.state = 433;
            break;
        case 60:
            move.state = 61;
            break;
        case 63:
            move.state = 43;
            break;
        case 233:
            set_orbit_mode(3, 10000);
            move.state = 24;
            transition = 1;
            break;
        case 433:
            set_orbit_mode(1, 10000);
            transition = 1;
            move.state = 44;
            break;
        case 665:
            if (scr_fade.complete)
                move.state = scr_fade.blend ? 44 : 666;
            break;
        case 666:
            done = 1;
            break;
        default:
            break;
    }
    move.origin.ux += displacement.ux;
    move.origin.uz += displacement.uz;
    if ((!flags || map_objects.number == 4) && camera->dst.x == 0 && camera->dst.y == -250 && camera->dst.z == 600)
        camera->dst.y = -400;
    orbit_camera(&move.origin, transition);
    camera_distance();
    return done;
}

static void reset_director(void)
{
    FUNCTION_MARKER(0x8005D76C, "1.EXE");
    camera_control.state = 0;
}

static void select_side_view(FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8005DAB4, "1.EXE");
    camera->visible = camera->mode = camera->settled = 2;
    request_camera_mode(2);
    select_camera_offset();
    camera->offset = camera->dst;
}

static void random_view(FOLLOW_CAMERA *camera, uint32 angle)
{
    FUNCTION_MARKER(0x8005DB18, "1.EXE");
    camera_control.timer = (uint16)((game_random() & 63) + 127);
    uint32 mode = (game_random() & 3) + 1;
    request_camera_mode(mode);
    camera->step = mode >= 3 ? 50 : 10000;
    select_camera_offset();
    camera_control.orbit_offset = 0;
    camera->angle = (uint16)angle;
}

static void close_view(FOLLOW_CAMERA *camera, uint32 angle)
{
    FUNCTION_MARKER(0x8005DBA4, "1.EXE");
    camera_control.timer = (uint16)((game_random() & 63) + 127);
    request_camera_mode(1);
    camera->step = 10000;
    select_camera_offset();
    camera_control.orbit_offset = 0;
    camera->angle = (uint16)angle;
}

void update_director_camera(void)
{
    FUNCTION_MARKER(0x8005DC0C, "1.EXE");
    FOLLOW_CAMERA *camera = &camera_control.follow;
    ACTOR *object = scene_actors.camera_target;
    MODEL_ANGLES angles;
    uint32 dir, delta, state;
    sint32 angle = (sint16)object->methods->heading(object);
    object = scene_actors.camera_target;
    object->methods->orientation(object, &angles);
    angle += 2048;
    object = scene_actors.camera_target;
    if ((sint32)object->methods->speed(object) <= 0x3FFFF)
        angle = (sint16)angles.y;
    uint32 orientation = (sint16)angles.y;
    delta = angle - orientation & 0xFFF;
    if ((sint32)(delta - 2048) < 0)
    {
        if (2048 - delta < 1024)
            angle += 2048;
    }
    else if (delta - 2048 < 1024)
        angle += 2048;
    state = ((sint16)camera_control.state);
    if (state == 0)
    {
        camera->prev_mode = 1;
        reset_director();
        request_camera_mode(2);
        camera->step = 50;
        camera->orbit = (uint16)angle;
        camera->angle = (uint16)angle;
        camera_control.timer = 256;
        camera_control.state = (uint16)(camera_control.state + 1);
        select_camera_offset();
        update_orbit_camera(&scene_actors.camera_target->draw.pos, 1, 0);
    }
    else if (state == 1)
    {
        object = scene_actors.camera_target;
        camera->orbit = (uint16)((uint32)angle + camera_control.orbit_offset);
        camera_control.timer = (uint16)(camera_control.timer - (uint16)frame_ticks);
        update_orbit_camera(&object->draw.pos, 1, 0);
        if ((sint16)camera_control.timer < 0)
        {
            camera_control.timer = 0xFFFF;
            dir = terrain_pair_flags(&scene_actors.camera_target->draw.pos, &camera_view.pos) & 3;
            sound_request_reverb(dir);
            if (!camera_try_side_view(orientation, dir))
                camera_control.state = 1;
            else
            {
                camera_control.state = dir ? 3 : 2;
                face_camera_target(&scene_actors.camera_target->draw.pos);
                camera_control.timer = 512;
                select_side_view(camera);
            }
        }
    }
    else if (state == 2 || state == 3)
    {
        camera_clip_path(&scene_actors.camera_target->draw.pos, &camera_view.pos);
        dir = terrain_pair_flags(&scene_actors.camera_target->draw.pos, &camera_view.pos) & 3;
        sound_request_reverb(dir);
        if (state == 2)
        {
            if (dir)
            {
                camera_control.timer = 512;
                camera_control.state = 3;
                sound_enable_reverb();
                if (camera_place_height(dir))
                    goto countdown;
            }
            else
            {
                if (!camera_target_distant())
                    goto countdown;
                if (camera_try_side_view(orientation, 0))
                {
                    camera_control.state = 2;
                    face_camera_target(&scene_actors.camera_target->draw.pos);
                    camera_control.timer = 512;
                    select_side_view(camera);
                    goto countdown;
                }
            }
            random_view(camera, angle);
            camera_control.state = 1;
        countdown:
            camera_control.timer = (uint16)(camera_control.timer - (uint16)frame_ticks);
            if (camera_control.timer & 0x8000)
            {
                random_view(camera, angle);
                camera_control.state = 1;
            }
            face_camera_target(&scene_actors.camera_target->draw.pos);
        }
        else
        {
            if (camera_target_distant())
            {
                if (camera_try_side_view(orientation, dir))
                {
                    camera_control.state = dir ? 3 : 2;
                    face_camera_target(&scene_actors.camera_target->draw.pos);
                    camera_control.timer = 512;
                    select_side_view(camera);
                }
                else
                {
                    close_view(camera, angle);
                    camera_control.state = 1;
                }
            }
            face_camera_target(&scene_actors.camera_target->draw.pos);
            delta = camera_control.timer - (uint16)frame_ticks;
            camera_control.timer = (uint16)delta;
            if ((sint32)scene_actors.camera_target->draw.pos.uy < camera_view.pos.y || (sint32)(camera_view.pos.uy - scene_actors.camera_target->draw.pos.uy) < -405 || delta & 0x8000)
            {
                close_view(camera, angle);
                camera_control.state = 1;
            }
        }
    }
    camera_control.height = camera_view.pos.uy;
    sound_update_reverb();
    camera_distance();
}
