#ifndef COLLISION_SHAPES_H
#define COLLISION_SHAPES_H

#include "scene_actors.h"

typedef struct
{
    SHORT_POINT corners[4];
    sint16 height, len, width, mass;
} COLLISION_SHAPE;

void bind_col_shapes(uint8 *section, uint32 bytes);
void prepare_col_shapes(void);
uint32 col_shape_id(uint32 model);
const COLLISION_SHAPE *col_shape(uint32 idx);
const COLLISION_SHAPE *scaled_col_shape(uint32 idx);
void scale_col_shape(uint32 idx);

void release_scaled_shapes(void);

typedef struct
{
    WORLD_VECTOR n[8];
    uint16 mask, secondary;
} WALL_CONTACTS;

extern WALL_CONTACTS player_object_hits, player_wall_hits;
uint32 col_half_height(const ACTOR *actor);

typedef struct
{
    sint16 height[4];
    uint8 material[4];
} WHEEL_GROUND;

extern WHEEL_GROUND player_ground;

void rotate_col_corners(const ACTOR *actor, const COLLISION_SHAPE *shape, SHORT_POINT *output);
void rotate_symmetric_corners(const ACTOR *actor, const COLLISION_SHAPE *shape, SHORT_POINT *output);
void add_outline_midpoints(SHORT_POINT *points);
void build_col_outline(const ACTOR *actor, SHORT_POINT *points, uint32 idx);
uint32 sweep_vehicle(WALL_CONTACTS *hits, const WORLD_VECTOR *prev, WORLD_VECTOR *pos, const SHORT_POINT *points);
void emit_wall_impact(const WORLD_VECTOR *pos, const WALL_CONTACTS *hits, const SHORT_POINT *points, sint32 power);
int wheels_in_water(const WHEEL_GROUND *ground, int any);
void sample_wheel_ground(const ACTOR *actor, WHEEL_GROUND *ground, const SHORT_POINT *corners, int update_layer);
void update_wheel_targets(ACTOR *actor, const WHEEL_GROUND *ground);
uint32 update_suspension(ACTOR *actor, uint32 resistance, sint16 *heights);
extern sint16 suspension_ticks;
void make_ground_probes(const COLLISION_SHAPE *shape, SHORT_POINT probes[3]);

extern const SHORT_POINT wheel_offsets[4];
extern sint16 wheel_travel[4];
extern const uint8 suspension_wheels[4];
extern const uint32 suspension_acceleration[4];

void release_vehicle_motion(ACTOR *actor);
void launch_wreck(ACTOR *actor, sint16 roll_rate, sint16 dx, sint16 dz, int sideways);
void update_wreck(ACTOR *actor);
void settle_wreck(ACTOR *actor);
void queue_wreck_contact(ACTOR *actor, SHORT_POINT *points, const WORLD_VECTOR *prev, int emit);
void mirror_col_corners(SHORT_POINT *points);
sint32 ground_corner_contact(ACTOR *actor, const SHORT_POINT *points, uint16 *tag);
int rotate_wreck(ACTOR *actor, const WRECK_MOTION *motion);
void sweep_wreck(WRECK_MOTION *motion, ACTOR *actor, const SHORT_POINT *points, const WORLD_VECTOR *prev, int emit);
sint32 vehicle_upright(const ACTOR *actor);
uint32 settle_pitch(uint16 *angle);
uint32 settle_roll(uint16 *angle, const ACTOR *actor);
MODEL_ANGLES extract_rot(const GAME_ROTATION *matrix, uint32 mode);
void turn_after_vehicle_hit(ACTOR *actor, uint32 force_x, uint32 force_z);
#endif
