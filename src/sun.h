#ifndef SUN_H
#define SUN_H

#include "xport.h"

typedef struct
{
    float direction[3];
    uint32 uv[7][4], color[7];
    uint16 radius[7], weight[7];
} SUN_VIEW;

sint32 capture_sun(SUN_VIEW *view);

void initialize_flares(void);
void sample_sun(void);
void draw_sun(void);

#endif
