#ifndef GAME_TEXT_H
#define GAME_TEXT_H

#include "xport.h"

typedef struct
{
    uint8 u, v, width, height, bank;
} GLYPH;

extern const GLYPH game_font[256];
extern const uint8 *wrapped_text;
extern uint32 text_breaks;
uint32 wrap_text(const char *text, uint8 alignment, uint32 limit);
void release_text_layout(void);

extern const GLYPH small_digits[10], hud_symbols[24];
extern const uint16 glyph_pages[8], glyph_clut_x[8], glyph_offsets[8];
uint32 draw_glyph(const GLYPH *font, uint32 flags, uint8 idx, uint32 color, sint16 x, sint16 y, uint32 depth);
uint32 draw_centered_text(uint32 color, const char *text, sint16 x, sint16 y);
uint32 draw_menu_text(const char *text, uint32 color, uint32 x, uint32 y, uint32 depth, int fixed_width);
uint32 draw_lines(uint32 color, const char *text, sint16 x, sint16 y, uint32 depth);
uint32 draw_race_time(uint32 color, uint32 minutes, uint32 seconds, uint32 centiseconds, sint16 x, sint16 y);
uint32 draw_mission_time(void);
#endif
