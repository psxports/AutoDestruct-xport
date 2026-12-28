#ifndef SCENE_LIGHTING_H
#define SCENE_LIGHTING_H

#include "camera_view.h"

extern GAME_ROTATION light_dirs;
void capture_scene_flash(float *flash);
void capture_scene_light(GAME_ROTATION *colors, float *ambient, float *fog);

uint32 initialize_lighting(uint32 force_default);
void prepare_scene_view(void);
void update_lighting(void);
uint32 scene_clear_color(void);
void start_light_flash(uint32 x, uint32 y, uint32 z);

#endif
