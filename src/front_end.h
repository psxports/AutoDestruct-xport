#ifndef FRONT_END_H
#define FRONT_END_H
#include "xport.h"

typedef struct
{
    uint32 state, runs;
} TITLE_SCREEN;

extern TITLE_SCREEN title_scr;
void run_title_scr(void);
void hold_scene(uint32 count);
void fade_scene(void);
void run_result_menu(void);
void run_progress_menu(void);
void play_intro(void);
void play_outro(void);
void run_credits(void);
#endif
