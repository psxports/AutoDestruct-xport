#ifndef DRIVE_SCENE_H
#define DRIVE_SCENE_H

#include "xport.h"

extern uint16 controls_locked;
void check_ammo(void);
uint32 reset_weapon_disp(void);
sint32 read_drive_buttons(void);
uint32 initialize_preview_scene(void);
void initialize_drive_scene(sint16 mode);
void reset_drive_icons(void);
#endif
