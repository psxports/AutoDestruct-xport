#ifndef HUD_H
#define HUD_H

#include "xport.h"

typedef struct
{
    uint32 warning, fuel_chime, health_chime, beeps;
    uint32 pickup_ticks, weapon_ticks, lives_ticks;
    uint32 health_threshold, fuel_threshold, pal_ready;
} HUD;

extern HUD hud;

uint32 draw_diagnostics(void);
uint32 update_gauges(void);
uint32 draw_hud(void);
uint32 reset_warning(uint32 reset);
void capture_gauges(void);
#endif
