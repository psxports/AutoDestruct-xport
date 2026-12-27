#ifndef RADIO_H
#define RADIO_H

#include "xport.h"

typedef struct
{
    uint32 limit, visible;
    uint16 complete;
} CAPTION;

typedef struct
{
    const char *text;
    uint32 lines, inset, state, subtitles, cooldown;
    uint16 stage, linger, mode;
} RADIO;

extern RADIO radio;
extern CAPTION caption;

void save_caption(void);
void restore_caption(void);
void reset_radio(void);
uint32 hide_caption(void);
uint32 draw_caption(uint32 y);
sint32 draw_radio(void);
uint32 update_radio_queue(void);
#endif
