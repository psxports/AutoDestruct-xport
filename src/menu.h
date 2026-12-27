#ifndef MENU_H
#define MENU_H

#include "xport.h"

extern uint16 menu_unlocked[20];
void menu_check_sequences(void);
uint32 menu_item_visible(uint32 kind);

typedef struct
{
    uint32 mode, retry, quit, finish, select_mission, continue_game;
    uint32 director_camera, unlimited_lives;
} MENU_RESULT;

extern MENU_RESULT menu_result;
uint32 cur_menu_page(void);
void reset_menu_cheats(void);
void open_pause_menu(void);
void open_trial_pause_menu(void);
void open_main_menu(void);
void open_progress_menu(void);
void open_trial_result_menu(void);
void open_result_menu(void);
void update_menu(void);

void menu_reset_settings(void);
void menu_reset_sequences(void);
#endif
