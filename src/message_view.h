#ifndef MESSAGE_VIEW_H
#define MESSAGE_VIEW_H

#include "xport.h"

extern uint32 menu_buttons, show_diagnostics, overlay_actor_mode, browsing_history, message_input_delay;
extern uint16 history_requested, message_active;

uint32 select_first_message(void);
uint32 begin_priority_message(void);
void end_priority_message(void);
sint32 show_briefing(void);
uint32 begin_briefing(void);
void end_briefing(void);
uint32 reset_message_panel(void);
#endif
