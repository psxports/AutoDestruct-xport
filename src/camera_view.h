#ifndef AD_CAMERA_VIEW_H
#define AD_CAMERA_VIEW_H

#include "xport.h"

typedef union
{
    struct { sint16 x, y, z, pad; };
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
        GAME_ROTATION rotation;
        uint32 translation[3];
    } transform;
    uint32 words[8];
} GAME_TRANSFORM;

typedef struct
{
    uint32 pos[3];
    uint16 listener_yaw;
    sint16 ground_height;
    uint32 direction[3];
    uint16 pitch, yaw, roll, override_yaw;
    uint16 clip_angle;
    GAME_TRANSFORM view;
    uint32 clip[8];
} CAMERA_VIEW;

typedef struct
{
    uint16 x, y, z;
} MODEL_ANGLES;

extern CAMERA_VIEW camera_view;

uint32 make_model_rotation(uint32 x, uint32 y, uint32 z, GAME_ROTATION *matrix);
uint32 rotate_model(MODEL_ANGLES angles, GAME_ROTATION *matrix);

uint32 make_pitch_rotation(uint32 angle, GAME_ROTATION *matrix);
uint32 make_yaw_rotation(uint32 angle, GAME_ROTATION *matrix);
uint32 make_roll_rotation(uint32 angle, GAME_ROTATION *matrix);
void apply_loaded_rotation(const GAME_ROTATION *source, GAME_ROTATION *destination);
void compose_rotation(const GAME_ROTATION *left, const GAME_ROTATION *right, GAME_ROTATION *destination);
void load_view_transform(const GAME_TRANSFORM *matrix);
void update_camera_view(void);
void update_camera_clip(void);
void load_rotation(const GAME_ROTATION *matrix);
void transform_short_point(const GAME_ROTATION *matrix, const uint32 *translation, const SHORT_POINT *vector, uint32 *destination);
void transform_world_point(const GAME_ROTATION *matrix, const uint32 *translation, const uint32 *vector, uint32 *destination);
void project_camera_offset(GAME_ROTATION *matrix, const uint32 *translation, const SHORT_POINT *vector, uint32 angle, uint32 *destination);
void adjust_camera_distance(uint32 origin, uint32 *position, uint32 prior, uint32 camera, const GAME_ROTATION *rotation, uint32 angle, uint32 snap);
uint32 make_scene_rotation(uint32 x, uint32 y, uint32 z, GAME_ROTATION *output);
void rotate_short_vector(const GAME_ROTATION *matrix, const sint16 *vector, sint16 *destination);

void transform_next_point(const SHORT_POINT *source, uint32 *destination);

uint32 make_pitch_yaw_rotation(uint32 pitch, uint32 yaw, GAME_ROTATION *matrix);
void set_identity_rotation(GAME_ROTATION *matrix);
void camera_rotate_offset(const GAME_ROTATION *matrix, const SHORT_POINT *offset, uint32 *dst);
void camera_offset(const uint32 *pos, const uint32 *origin, uint32 *dst);
void move_toward(uint32 *position, const uint32 *target, uint32 step);
void move_along_offset(uint32 *position, const uint32 *delta, uint32 step);
void target_offset(const uint32 *pos, const uint32 *target, uint32 *dst);
uint32 target_distance(const uint32 *pos, const uint32 *target);
void camera_set_clearance(uint32 *pos, uint32 clearance);
void camera_limit_height(uint32 *pos, uint32 height, uint32 clearance);
uint32 camera_clip_path(const uint32 *origin, uint32 *pos);
void rotate_world_vector(const GAME_ROTATION *matrix, const uint32 *vector, uint32 *destination);
void transform_local_point(const GAME_ROTATION *matrix, const uint32 *origin, uint32 *point);
void translate_local(const GAME_ROTATION *matrix, uint32 *position, const uint32 *offset);
void transform_add_offset(const GAME_ROTATION *matrix, uint32 *pos, const SHORT_POINT *offset);
uint32 camera_target_distant(void);
uint32 camera_place_height(uint32 low);
uint32 camera_try_side_view(uint32 orientation, uint32 low);
#endif
