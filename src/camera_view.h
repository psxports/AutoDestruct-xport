#ifndef CAMERA_VIEW_H
#define CAMERA_VIEW_H

#include "xport.h"

// signed world components share storage with modulo-32 arithmetic and indexed GTE transfers
typedef union
{
    struct
    {
        uint32 ux, uy, uz;
    };

    struct
    {
        sint32 x, y, z;
    };

    uint32 axis[3];
} WORLD_VECTOR;

typedef union
{
    struct
    {
        sint16 x, y, z;
    };

    sint16 axis[3];
} SHORT_VECTOR;

_Static_assert(sizeof(WORLD_VECTOR) == 12 && sizeof(SHORT_VECTOR) == 6, "vector layout");

typedef union
{
    struct
    {
        sint16 x, y, z, pad;
    };

    uint32 words[2];
    sint16 axis[4];
} SHORT_POINT;

typedef union
{
    sint16 coefficient[10];
    uint32 words[5];
} GAME_ROTATION;

typedef union
{
    struct
    {
        GAME_ROTATION rot;
        WORLD_VECTOR translation;
    } transform;

    uint32 words[8];
} GAME_TRANSFORM;

typedef struct
{
    WORLD_VECTOR pos;
    uint16 listener_yaw;
    sint16 ground_height;
    WORLD_VECTOR dir;
    uint16 pitch, yaw, roll, override_yaw;
    uint16 clip_angle;
    GAME_TRANSFORM view;
    uint32 clip[8];
} CAMERA_VIEW;

typedef struct
{
    uint16 x, y, z;
} MODEL_ANGLES;

typedef struct
{
    WORLD_VECTOR pos, distance_offset;
    SHORT_POINT offset, saved_offset, dst, probes[8];
    uint16 step, angle, orbit, distance;
    uint8 visible, settled, refresh, mode, enclosure, prev_mode, enclosed_mode, bypass, prev_clip;
} FOLLOW_CAMERA;

typedef struct
{
    FOLLOW_CAMERA follow;
    uint32 buttons, height, message_started;
    uint16 rear_view, prev_mode, state, timer, orbit_offset;
} CAMERA_CONTROL;

extern CAMERA_CONTROL camera_control;
extern CAMERA_VIEW camera_view;
void initialize_follow_camera(void);
void save_camera(void);
void restore_camera(void);
void update_follow_camera(void);
void update_director_camera(void);
void request_camera_mode(uint32 mode);
void raise_camera_mode(uint32 mode);
void start_camera_move(uint32 mode, const WORLD_VECTOR *pos);
void start_message_camera(uint32 mode, const WORLD_VECTOR *pos);
void snap_message_camera(void);
void set_camera_origin(const WORLD_VECTOR *pos);
uint32 update_message_camera(void);
void orbit_camera(const WORLD_VECTOR *pos, uint32 transition);
uint32 camera_distance(void);
void set_orbit_mode(uint32 mode, uint32 step);
void update_orbit_camera(const WORLD_VECTOR *pos, uint32 check, uint32 snap);
void select_camera_offset(void);
void face_camera_target(const WORLD_VECTOR *pos);

uint32 make_model_rot(uint32 x, uint32 y, uint32 z, GAME_ROTATION *matrix);
uint32 rotate_model(MODEL_ANGLES angles, GAME_ROTATION *matrix);

uint32 make_pitch_rot(uint32 angle, GAME_ROTATION *matrix);
uint32 make_yaw_rot(uint32 angle, GAME_ROTATION *matrix);
uint32 make_roll_rot(uint32 angle, GAME_ROTATION *matrix);
void apply_loaded_rot(const GAME_ROTATION *src, GAME_ROTATION *dst);
void compose_rot(const GAME_ROTATION *left, const GAME_ROTATION *right, GAME_ROTATION *dst);
void load_view_transform(const GAME_TRANSFORM *matrix);
void update_camera_view(void);
void update_camera_clip(void);
void load_rot(const GAME_ROTATION *matrix);
void transform_short_point(const GAME_ROTATION *matrix, const WORLD_VECTOR *translation, const SHORT_POINT *vector, WORLD_VECTOR *dst);
void transform_world_point(const GAME_ROTATION *matrix, const WORLD_VECTOR *translation, const WORLD_VECTOR *vector, WORLD_VECTOR *dst);
void project_camera_offset(GAME_ROTATION *matrix, const WORLD_VECTOR *translation, const SHORT_POINT *vector, uint32 angle, WORLD_VECTOR *dst);
uint32 make_scene_rot(uint32 x, uint32 y, uint32 z, GAME_ROTATION *output);
void rotate_short_vector(const GAME_ROTATION *matrix, const sint16 *vector, sint16 *dst);

void transform_next_point(const SHORT_POINT *src, WORLD_VECTOR *dst);

uint32 make_pitch_yaw_rot(uint32 pitch, uint32 yaw, GAME_ROTATION *matrix);
void set_identity_rot(GAME_ROTATION *matrix);
void camera_rotate_offset(const GAME_ROTATION *matrix, const SHORT_POINT *offset, WORLD_VECTOR *dst);
void camera_offset(const WORLD_VECTOR *pos, const WORLD_VECTOR *origin, WORLD_VECTOR *dst);
void move_toward(WORLD_VECTOR *pos, const WORLD_VECTOR *target, uint32 step);
void move_along_offset(WORLD_VECTOR *pos, const WORLD_VECTOR *delta, uint32 step);
void target_offset(const WORLD_VECTOR *pos, const WORLD_VECTOR *target, WORLD_VECTOR *dst);
uint32 target_distance(const WORLD_VECTOR *pos, const WORLD_VECTOR *target);
void camera_limit_height(WORLD_VECTOR *pos, uint32 height, uint32 clearance);
uint32 camera_clip_path(const WORLD_VECTOR *origin, WORLD_VECTOR *pos);
void rotate_world_vector(const GAME_ROTATION *matrix, const WORLD_VECTOR *vector, WORLD_VECTOR *dst);
void transform_local_point(const GAME_ROTATION *matrix, const WORLD_VECTOR *origin, WORLD_VECTOR *point);
void translate_local(const GAME_ROTATION *matrix, WORLD_VECTOR *pos, const WORLD_VECTOR *offset);
void transform_add_offset(const GAME_ROTATION *matrix, WORLD_VECTOR *pos, const SHORT_POINT *offset);
uint32 camera_target_distant(void);
uint32 camera_place_height(uint32 low);
uint32 camera_try_side_view(uint32 orientation, uint32 low);
#endif
