#include <stdlib.h>
#include <string.h>

#include "mission.h"
#include "sound_voices.h"
#include "game_display.h"
#include "game_text.h"
#include "psx.h"

const GLYPH game_font[256] = {
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   48, 0,  0,   0},
    {0,   0,  4,  11,  0},
    {4,   0,  2,  11,  0},
    {6,   0,  4,  11,  0},
    {212, 27, 10, 9,   1},
    {17,  0,  8,  11,  0},
    {25,  0,  10, 11,  0},
    {35,  0,  9,  11,  0},
    {44,  0,  3,  11,  0},
    {47,  0,  4,  11,  0},
    {51,  0,  4,  11,  0},
    {55,  0,  6,  11,  0},
    {222, 27, 10, 9,   1},
    {68,  0,  2,  11,  0},
    {70,  0,  4,  11,  0},
    {74,  0,  2,  11,  0},
    {76,  0,  8,  11,  0},
    {84,  0,  8,  11,  0},
    {92,  0,  5,  11,  0},
    {97,  0,  7,  11,  0},
    {104, 0,  7,  11,  0},
    {111, 0,  8,  11,  0},
    {119, 0,  8,  11,  0},
    {127, 0,  8,  11,  0},
    {135, 0,  7,  11,  0},
    {142, 0,  8,  11,  0},
    {150, 0,  8,  11,  0},
    {158, 0,  2,  11,  0},
    {160, 0,  2,  11,  0},
    {192, 27, 10, 9,   1},
    {169, 0,  7,  11,  0},
    {202, 27, 10, 9,   1},
    {183, 0,  7,  11,  0},
    {205, 37, 11, 9,   1},
    {9,   12, 8,  11,  0},
    {17,  12, 8,  11,  0},
    {25,  12, 8,  11,  0},
    {33,  12, 8,  11,  0},
    {41,  12, 7,  11,  0},
    {48,  12, 7,  11,  0},
    {55,  12, 8,  11,  0},
    {63,  12, 8,  11,  0},
    {71,  12, 3,  11,  0},
    {74,  12, 6,  11,  0},
    {80,  12, 8,  11,  0},
    {88,  12, 7,  11,  0},
    {95,  12, 10, 11,  0},
    {105, 12, 8,  11,  0},
    {113, 12, 8,  11,  0},
    {121, 12, 8,  11,  0},
    {129, 12, 9,  11,  0},
    {138, 12, 8,  11,  0},
    {146, 12, 7,  11,  0},
    {153, 12, 7,  11,  0},
    {160, 12, 8,  11,  0},
    {168, 12, 8,  11,  0},
    {176, 12, 12, 11,  0},
    {0,   24, 8,  11,  0},
    {8,   24, 8,  11,  0},
    {16,  24, 7,  11,  0},
    {206, 0,  14, 12,  1},
    {192, 0,  14, 12,  1},
    {234, 0,  14, 12,  1},
    {220, 0,  14, 12,  1},
    {1,   1,  36, 36,  6},
    {1,   1,  36, 36,  6},
    {27,  24, 6,  11,  0},
    {33,  24, 7,  11,  0},
    {40,  24, 6,  11,  0},
    {46,  24, 6,  11,  0},
    {52,  24, 6,  11,  0},
    {58,  24, 4,  11,  0},
    {62,  24, 6,  11,  0},
    {68,  24, 6,  11,  0},
    {74,  24, 3,  11,  0},
    {77,  24, 3,  11,  0},
    {80,  24, 6,  11,  0},
    {86,  24, 3,  11,  0},
    {89,  24, 10, 11,  0},
    {99,  24, 6,  11,  0},
    {105, 24, 7,  11,  0},
    {112, 24, 7,  11,  0},
    {119, 24, 6,  11,  0},
    {125, 24, 6,  11,  0},
    {131, 24, 6,  11,  0},
    {137, 24, 5,  11,  0},
    {142, 24, 6,  11,  0},
    {148, 24, 6,  11,  0},
    {154, 24, 9,  11,  0},
    {163, 24, 6,  11,  0},
    {169, 24, 6,  11,  0},
    {175, 24, 6,  11,  0},
    {192, 13, 14, 12,  1},
    {206, 13, 14, 12,  1},
    {220, 13, 14, 12,  1},
    {234, 13, 14, 12,  1},
    {0,   0,  4,  12,  0},
    {0,   0,  4,  12,  0},
    {47,  0,  9,  12,  6},
    {47,  26, 9,  12,  6},
    {47,  40, 12, 10,  6},
    {47,  14, 12, 10,  6},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {97,  48, 2,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {99,  48, 5,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {104, 48, 5,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {90,  48, 7,  11,  0},
    {181, 24, 8,  11,  0},
    {0,   36, 8,  11,  0},
    {8,   36, 8,  11,  0},
    {0,   0,  4,  11,  0},
    {16,  36, 8,  11,  0},
    {24,  36, 8,  11,  0},
    {0,   0,  4,  11,  0},
    {32,  36, 8,  11,  0},
    {40,  36, 7,  11,  0},
    {47,  36, 7,  11,  0},
    {54,  36, 7,  11,  0},
    {0,   0,  4,  11,  0},
    {61,  36, 3,  11,  0},
    {64,  36, 3,  11,  0},
    {67,  36, 4,  11,  0},
    {71,  36, 4,  11,  0},
    {0,   0,  4,  11,  0},
    {75,  36, 8,  11,  0},
    {83,  36, 8,  11,  0},
    {91,  36, 8,  11,  0},
    {99,  36, 8,  11,  0},
    {0,   0,  4,  11,  0},
    {139, 36, 8,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {107, 36, 8,  11,  0},
    {115, 36, 8,  11,  0},
    {123, 36, 8,  11,  0},
    {131, 36, 8,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {147, 36, 7,  11,  0},
    {154, 36, 6,  11,  0},
    {160, 36, 6,  11,  0},
    {166, 36, 6,  11,  0},
    {0,   0,  4,  11,  0},
    {172, 36, 6,  11,  0},
    {178, 36, 6,  11,  0},
    {0,   0,  4,  11,  0},
    {184, 36, 6,  11,  0},
    {0,   48, 6,  11,  0},
    {6,   48, 6,  11,  0},
    {12,  48, 6,  11,  0},
    {0,   0,  4,  11,  0},
    {18,  48, 3,  11,  0},
    {21,  48, 3,  11,  0},
    {24,  48, 4,  11,  0},
    {28,  48, 4,  11,  0},
    {0,   0,  4,  11,  0},
    {32,  48, 6,  11,  0},
    {38,  48, 7,  11,  0},
    {45,  48, 7,  11,  0},
    {52,  48, 7,  11,  0},
    {0,   0,  4,  11,  0},
    {83,  48, 7,  11,  0},
    {0,   0,  4,  11,  0},
    {0,   0,  4,  11,  0},
    {59,  48, 6,  11,  0},
    {65,  48, 6,  11,  0},
    {71,  48, 6,  11,  0},
    {77,  48, 6,  11,  0},
    {0,   0,  0,  128, 0},
    {3,   5,  7,  132, 0},
    {3,   5,  7,  136, 0},
};

const uint8 *wrapped_text;
uint32 text_breaks;
static uint8 *layout;
static uint32 layout_capacity;

void release_text_layout(void)
{
    free(layout);
    layout = NULL;
    layout_capacity = 0;
    wrapped_text = NULL;
    text_breaks = 0;
}

static uint32 measure_word(const uint8 *text, uint32 limit, uint32 *width)
{
    FUNCTION_MARKER(0x80077A20, "1.EXE");
    uint32 count = 0;
    uint32 prev = (uint32)(sint16)*width;
    while (*text && *text != 32 && *text != 160 && *text != 10 && *text != 13)
    {
        *width += game_font[*text++].width;
        if ((sint32)limit < (sint32)*width)
        {
            *width = prev;
            return 0;
        }
        ++count;
    }
    return count;
}

static uint8 *finish_line(uint8 *out, const uint8 *line, uint32 len, uint32 width, uint8 align, uint8 pos, uint8 end)
{
    *out++ = align;
    if (align == 1)
    {
        *out++ = (uint8)((sint32)(320 - width) / 2);
    }
    else if (align == 3)
    {
        *out++ = (uint8)(width + (end == 1 ? 0 : 1));
    }
    else if (align == 4)
    {
        *out++ = pos;
    }
    memcpy(out, line, len);
    out += len;
    *out++ = end ? 10 : 0;
    return out;
}

uint32 wrap_text(const char *text, uint8 alignment, uint32 limit)
{
    FUNCTION_MARKER(0x80077AC0, "1.EXE");
    const uint8 *input = (const uint8 *)text;
    size_t bytes = strlen(text);
    // each input byte can add a line break and two alignment bytes
    if (bytes > 0x7fff)
    {
        abort();
    }
    uint32 capacity = (uint32)bytes * 5 + 3;
    if (capacity > layout_capacity)
    {
        uint8 *memory = realloc(layout, capacity);
        if (!memory)
        {
            abort();
        }
        layout = memory;
        layout_capacity = capacity;
    }
    uint8 *out = layout;
    uint8 *line = layout + bytes * 4 + 3;
    uint8 pos = 0;
    uint32 len = 0, width = 0;
    text_breaks = 0;
    while (*input)
    {
        uint8 ch = *input;
        if (ch == 32 || ch == 160)
        {
            line[len++] = 32;
            width += game_font[32].width;
            ++input;
            continue;
        }
        if (ch == '\\')
        {
            switch (input[1])
            {
                case 'C':
                case 'c':
                    alignment = 1;
                    break;
                case 'L':
                case 'l':
                    alignment = 2;
                    break;
                case 'R':
                case 'r':
                    alignment = 3;
                    break;
                case 'P':
                case 'p':
                    pos = input[2];
                    if (!pos)
                    {
                        goto complete;
                    }
                    alignment = 4;
                    ++input;
                    break;
                default:
                    goto complete;
            }
            input += 2;
            continue;
        }
        if (ch == 13)
        {
            ++input;
            continue;
        }
        if (ch != 10)
        {
            uint32 word = measure_word(input, limit, &width);
            if (word)
            {
                memcpy(line + len, input, word);
                input += word;
                len += word;
                continue;
            }
            if (!len)
            {
                break;
            }
        }
        out = finish_line(out, line, len, width, alignment, pos, ch == 10 ? 1 : 2);
        ++text_breaks;
        len = width = 0;
        if (ch == 10)
        {
            ++input;
        }
    }
complete:
    finish_line(out, line, len, width, alignment, pos, 0);
    wrapped_text = layout;
    return text_breaks;
}

const uint16 glyph_pages[8] = {13, 13, 5, 12, 11, 12, 6, 6};

const uint16 glyph_clut_x[8] = {896, 912, 320, 832, 832, 880, 384, 368};

static const uint16 glyph_clut_y[8] = {481, 481, 480, 481, 481, 481, 480, 480};

const uint16 glyph_offsets[8] = {0, 0, 0, 128, 0, 192, 192, 0};

const GLYPH small_digits[10] = {
    {128, 0, 3, 5, 7},
    {132, 0, 3, 5, 7},
    {136, 0, 3, 5, 7},
    {140, 0, 3, 5, 7},
    {144, 0, 3, 5, 7},
    {148, 0, 3, 5, 7},
    {152, 0, 3, 5, 7},
    {156, 0, 3, 5, 7},
    {160, 0, 3, 5, 7},
    {164, 0, 3, 5, 7},
};

const GLYPH hud_symbols[24] = {
    {0,  0,  10, 9,  2},
    {10, 0,  7,  9,  2},
    {17, 0,  9,  9,  2},
    {26, 0,  8,  9,  2},
    {34, 0,  8,  9,  2},
    {42, 0,  9,  9,  2},
    {51, 0,  8,  9,  2},
    {0,  10, 8,  9,  2},
    {8,  10, 8,  9,  2},
    {16, 10, 9,  9,  2},
    {0,  20, 7,  6,  2},
    {7,  20, 6,  6,  2},
    {13, 20, 7,  6,  2},
    {20, 20, 9,  6,  2},
    {0,  28, 9,  9,  2},
    {9,  28, 8,  9,  2},
    {17, 28, 8,  9,  2},
    {26, 28, 13, 9,  2},
    {31, 10, 3,  9,  2},
    {35, 10, 3,  9,  2},
    {0,  0,  64, 63, 4},
    {0,  0,  16, 63, 3},
    {16, 0,  24, 63, 3},
    {40, 0,  24, 63, 3},
};

static const GLYPH clock_digits[11] = {
    {49, 16, 12, 16, 5},
    {49, 16, 12, 16, 5},
    {1,  0,  12, 16, 5},
    {13, 0,  12, 16, 5},
    {25, 0,  12, 16, 5},
    {37, 0,  12, 16, 5},
    {49, 0,  12, 16, 5},
    {1,  16, 12, 16, 5},
    {13, 16, 12, 16, 5},
    {25, 16, 12, 16, 5},
    {37, 16, 12, 16, 5},
};

uint32 draw_glyph(const GLYPH *font, uint32 flags, uint8 idx, uint32 color, sint16 x, sint16 y, uint32 depth)
{
    FUNCTION_MARKER(0x8004328C, "1.EXE");
    if (font == small_digits && idx >= 10 || font == hud_symbols && idx >= 24 || font == clock_digits && idx >= 11)
    {
        abort();
    }
    const GLYPH *g = &font[idx];
    uint32 bank = g->bank;
    SCREEN_SPRITE spr;
    init_spr(&spr, flags, g->width, g->height, glyph_pages[bank], g->u + glyph_offsets[bank], g->v, glyph_clut_x[bank], glyph_clut_y[bank]);
    tint_spr(&spr, color);
    pos_spr(&spr, x, y, 0);
    return queue_spr(&spr, depth);
}

static uint32 draw_aligned_text(int numeric, const GLYPH *font, uint32 color, const char *text, sint16 origin, sint16 baseline, uint32 depth)
{
    FUNCTION_MARKER(0x800442FC, "1.EXE");
    uint32 layout_result = wrap_text(text, 1, 287), cursor = 0;
    sint32 ox = origin, y = baseline, x = ox - 144, line_x = x;
    for (;;)
    {
        uint32 ch = wrapped_text[cursor], glyph = ch;
        if (!ch)
        {
            ++cursor;
            return layout_result;
        }
        if (ch == 1)
        {
            ++cursor;
            layout_result = wrapped_text[cursor];
            x = (sint32)layout_result + ox - 160;
            line_x = x;
        }
        else if (ch == 2)
        {
            layout_result = 3;
            x = ox - 144;
            line_x = x;
        }
        else if (ch == 3)
        {
            ++cursor;
            layout_result = wrapped_text[cursor];
            x = ox + 144 - (sint32)layout_result;
            line_x = x;
        }
        else if (ch == 32)
        {
            layout_result = font == hud_symbols ? clock_digits[8].width : game_font[32].width;
            x += layout_result;
        }
        else if (ch == 10)
        {
            layout_result = 10;
            x = line_x;
            y += 13;
        }
        else
        {
            if (numeric == 1 && ch >= 48)
                glyph -= 48;
            draw_glyph(font, 0x54000040, glyph, color, x, y, depth);
            uint32 bank = game_font[glyph].bank;
            if (bank != 1 && bank != 6)
                draw_glyph(font, 0x64000040, glyph, color, x + 1u, y + 1u, depth + 10);
            layout_result = font[glyph].width;
            x += layout_result;
        }
        ++cursor;
    }
}

uint32 draw_centered_text(uint32 color, const char *text, sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x80044534, "1.EXE");
    return draw_aligned_text(0, game_font, color, text, x, y, 150);
}

static uint32 draw_clock_text(uint32 color, const char *text, sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x80044588, "1.EXE");
    return draw_aligned_text(1, hud_symbols, color, text, x, y, 180);
}

static void format_pair(char *text, uint32 val)
{
    FUNCTION_MARKER(0x800325BC, "1.EXE");
    uint8 tens = (uint8)((sint32)val / 10);
    text[0] = (char)(tens + 48);
    text[1] = (char)(val - 10u * tens + 48);
}

uint32 draw_race_time(uint32 color, uint32 minutes, uint32 seconds, uint32 centiseconds, sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x80032E6C, "1.EXE");
    char text[] = "\\l00:00:00";
    format_pair(text + 2, minutes);
    format_pair(text + 5, seconds);
    format_pair(text + 8, centiseconds);
    text[4] = text[7] = 18;
    return draw_clock_text(color, text, x, y);
}

static sint16 prev_second;

uint32 draw_mission_time(void)
{
    FUNCTION_MARKER(0x80032F44, "1.EXE");
    char text[] = "\\l00:00";
    uint32 color, other = pickups.seconds | (uint32)pickups.extra << 16;
    sint32 time = (sint16)mission_seconds, minutes, seconds;
    if (!time || other && (sint32)other < time)
        time = (sint16)other;
    if (!time)
        return 0x88880000;
    minutes = time / 60;
    seconds = time - 60 * minutes;
    if (prev_second != seconds)
    {
        prev_second = (sint16)seconds;
        sound_play(seconds < 10 && !minutes ? 71 : 54, 2048, 255, NULL);
    }
    format_pair(text + 2, minutes);
    format_pair(text + 5, seconds);
    text[4] = seconds & 1 ? 19 : 18;
    color = minutes == 1 ? 32896 : 32768;
    if (!minutes)
    {
        color = 128;
        if (seconds < 10)
            color = seconds & 1 ? 128 : 64;
    }
    return draw_clock_text(color, text, 254, -100);
}

static void draw_letter(uint8 ch, uint32 color, uint32 x, uint32 y, uint32 depth)
{
    draw_glyph(game_font, 0x54000040, ch, color, x, y, depth);
    if (game_font[ch].bank != 1 && game_font[ch].bank != 6)
    {
        draw_glyph(game_font, 0x64000040, ch, color, x + 1, y + 1, depth);
    }
}

uint32 draw_menu_text(const char *text, uint32 color, uint32 x, uint32 y, uint32 depth, int fixed_width)
{
    FUNCTION_MARKER(0x80043820, "1.EXE");
    uint32 origin = x - 160, cursor = origin;
    while (*text && *text != 10 && *text != 13)
    {
        uint8 ch = (uint8)*text++;
        if (ch != 32)
        {
            draw_letter(ch, color, cursor, y - 119, depth);
        }
        cursor += fixed_width && ch != 32 ? 15 : game_font[ch].width;
    }
    return cursor - origin;
}

uint32 draw_lines(uint32 color, const char *text, sint16 x, sint16 y, uint32 depth)
{
    FUNCTION_MARKER(0x800436D4, "1.EXE");
    uint32 cursor = x;
    while (*text)
    {
        uint8 ch = (uint8)*text++;
        if (ch == 10)
        {
            cursor = x;
            y += 13;
            continue;
        }
        if (ch != 32)
        {
            draw_letter(ch, color, cursor, y, depth);
        }
        cursor += game_font[ch].width;
    }
    return 32;
}
