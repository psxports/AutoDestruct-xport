#ifndef GAME_DATA_H
#define GAME_DATA_H

#include "xport.h"

extern uint32 game_language;
void reset_game_font(void);
void load_countdown_images(void);
void load_game_img(const char *path);
uint32 game_file_size(const char *path);
void read_game_file(const char *path, void *data, uint32 bytes);

extern uint32 text_language;
extern uint32 demo_mode;
extern uint8 *mission_file;
extern uint32 mission_file_bytes;
uint32 load_mission_file(uint32 number);
void load_map_files(uint32 map);
void release_game_files(void);
void load_language(void);
const char *game_text(uint32 id);
const char *text_line(const char *text, uint32 row);
const char *pad_label(uint32 alternate, uint32 button);
extern uint32 boot_flags;
#endif
