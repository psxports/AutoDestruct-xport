#ifndef AD_SEGMENT_COLLISION_H
#define AD_SEGMENT_COLLISION_H

#include "camera_view.h"

uint32 clip_segment_to_map(uint32 *start, uint32 *end);
uint32 segment_clear_path(uint32 *start, uint32 *end, uint16 update);
uint32 clip_segment_to_quad(uint32 *start, uint32 *end, const SHORT_POINT *corners);

#endif
