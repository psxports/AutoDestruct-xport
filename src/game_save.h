#ifndef GAME_SAVE_H
#define GAME_SAVE_H
#include "xport.h"

sint32 save_game(void);
sint32 load_game(void);
sint32 restore_loaded_game(void);
const char *save_notice(uint32 menu);
void save_clear_pending(void);
#endif
