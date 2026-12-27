#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "xport.h"

typedef struct
{
    uint32 deadzone;
    uint32 extent;
    uint32 center;
} AXIS_CALIBRATION;

typedef struct
{
    AXIS_CALIBRATION twist;
    AXIS_CALIBRATION stick;
    uint8 layout[2];
    uint16 action_masks[7];
    uint32 suppress_first_action;
    uint32 prev_buttons;
    uint32 buttons;
    uint32 held_buttons;
    uint32 filtered_buttons;
    uint32 button_delay[16];
    sint16 kind;
    uint8 twist_pos;
    uint8 twist_primary;
    uint8 twist_secondary;
    uint8 stick_y;
    uint8 stick_x;
    uint8 raw_axis;
    uint8 packet_id;
} CONTROLLER_STATE;

extern CONTROLLER_STATE pad_state;

void pad_init(void);
uint32 pad_kind(void);
uint32 pad_steering(void);
uint32 pad_primary_axis(void);
uint32 pad_secondary_axis(void);
uint32 pad_set_deadzone(uint32 pad, uint32 deadzone);
uint32 twist_reset_calibration(void);
uint32 stick_reset_calibration(void);
uint32 calibration_begin(void);
uint32 stick_track_range(void);
uint32 twist_track_range(void);
sint32 stick_finish_calibration(void);
sint32 twist_finish_calibration(void);
uint32 stick_capture_center(void);
uint32 twist_capture_center(void);

uint32 pad_delay_buttons(uint32 buttons);

sint32 pad_update(void);
void pad_set_prev(uint32 buttons);
uint32 pad_pressed(uint32 mask);
uint32 pad_buttons(void);

uint32 pad_layout_code(void);
uint32 pad_restore_layout(uint32 mode);
uint32 pad_apply_layout(void);
const uint8 *pad_layout_choices(uint32 twist);
uint16 pad_choice_mask(uint32 choice);

#endif
