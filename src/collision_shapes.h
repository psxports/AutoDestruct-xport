#ifndef AD_COLLISION_SHAPES_H
#define AD_COLLISION_SHAPES_H

#include "camera_view.h"

typedef struct
{
    SHORT_POINT corners[4];
    sint16 height, length, width, mass;
} COLLISION_SHAPE;

void bind_collision_shapes(uint8 *section, uint32 bytes);
void prepare_collision_shapes(void);
uint32 collision_shape_id(uint32 model);
const COLLISION_SHAPE *collision_shape(uint32 index);
const COLLISION_SHAPE *scaled_collision_shape(uint32 index);
void scale_collision_shape(uint32 index);

void release_scaled_shapes(void);
void rotate_collision_corners(uint32 object, const COLLISION_SHAPE *shape, uint32 output);
void build_collision_outline(uint32 object, uint32 output, uint32 index);
void rotate_symmetric_corners(uint32 object, const COLLISION_SHAPE *shape, uint32 output);
void make_ground_probes(const COLLISION_SHAPE *shape, SHORT_POINT probes[3]);
uint32 align_to_ground(GAME_ROTATION *matrix, uint32 positions, uint32 angle, const COLLISION_SHAPE *shape);

extern const SHORT_POINT wheel_offsets[4];
extern sint16 wheel_travel[4];
extern const uint8 suspension_wheels[4];
extern const uint32 suspension_acceleration[4];

#endif
