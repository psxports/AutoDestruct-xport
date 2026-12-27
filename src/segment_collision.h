#ifndef SEGMENT_COLLISION_H
#define SEGMENT_COLLISION_H

#include "camera_view.h"

uint32 clip_seg_to_map(WORLD_VECTOR *start, WORLD_VECTOR *end);
uint32 seg_clear_path(WORLD_VECTOR *start, WORLD_VECTOR *end, uint16 update);
uint32 clip_seg_to_quad(WORLD_VECTOR *start, WORLD_VECTOR *end, const SHORT_POINT *corners);

#endif
