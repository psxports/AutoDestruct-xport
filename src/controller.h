#ifndef AD_CONTROLLER_H
#define AD_CONTROLLER_H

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
    uint32 previous_buttons;
    uint32 buttons;
    uint32 held_buttons;
    uint32 filtered_buttons;
    uint32 button_delay[16];
    sint16 kind;
    uint8 twist_position;
    uint8 twist_primary;
    uint8 twist_secondary;
    uint8 stick_y;
    uint8 stick_x;
    uint8 raw_axis;
    uint8 packet_id;
} CONTROLLER_STATE;

extern CONTROLLER_STATE controller_state;

void controller_init(void);
uint32 controller_kind(void);
uint32 controller_steering(void);
uint32 controller_primary_axis(void);
uint32 controller_secondary_axis(void);
uint32 controller_set_deadzone(uint32 controller, uint32 value);
uint32 twist_reset_calibration(void);
uint32 stick_reset_calibration(void);
uint32 calibration_begin(void);
uint32 stick_track_range(void);
uint32 twist_track_range(void);
uint32 stick_finish_calibration(void);
uint32 twist_finish_calibration(void);
uint32 stick_capture_center(void);
uint32 twist_capture_center(void);

uint32 controller_delay_buttons(uint32 buttons);
uint32 controller_update_button(uint32 index, uint32 buttons, uint32 held_mask, uint32 delay_mask);
uint32 controller_filter_buttons(uint32 buttons, uint32 held_mask, uint32 delay_mask);

uint32 controller_start(void);
sint32 controller_poll(void);
sint32 controller_read_buttons(void);
sint32 controller_update(void);
void controller_set_previous(uint32 buttons);
uint32 controller_pressed(uint32 mask);
uint32 controller_buttons(void);

uint32 controller_layout_code(void);
uint32 controller_restore_layout(uint32 mode);
uint32 controller_apply_layout(void);
const uint8 *controller_layout_choices(uint32 twist);
uint16 controller_choice_mask(uint32 choice);

#endif
