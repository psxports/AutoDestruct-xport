#include "mission.h"
#include "controller.h"
#include "game_text.h"
#include "sound_voices.h"
#include "weapons.h"

uint32 campaign_mission, player_lives;
char progress_code[10] = "BBBBBBBBB";
static uint8 letter_steps[9];
static uint32 sel_letter;

typedef struct
{
    uint8 bytes[6];
    uint32 count;
} CODE_BITS;

static const char alphabet[] = "BCFHJKLMNPRSTVWXYZbdfghkmnpqrstv";
static const uint8 bit_poss[45] = {27, 22, 9, 13, 19, 36, 33, 4, 17, 44, 5, 34, 10, 21, 41, 30, 29, 7, 42, 39, 32, 26, 23, 16, 14, 8, 1, 20, 11, 18, 28, 38, 2, 0, 35, 6, 25, 3, 24, 15, 12, 37, 43, 31, 40};

static void append_bits(CODE_BITS *code, uint32 val, uint32 count)
{
    FUNCTION_MARKER(0x80031F3C, "1.EXE");
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 bit = code->count++;
        code->bytes[bit / 8] |= (val >> i & 1u) << (bit % 8);
    }
}

static uint32 take_bits(CODE_BITS *code, uint32 count)
{
    FUNCTION_MARKER(0x80031FBC, "1.EXE");
    uint32 result = 0;
    while (count)
    {
        uint32 bit = --code->count;
        result |= (code->bytes[bit / 8] >> (bit % 8) & 1u) << --count;
    }
    return result;
}

static uint32 code_bit(const CODE_BITS *code, uint32 idx)
{
    FUNCTION_MARKER(0x80032024, "1.EXE");
    return code->bytes[idx / 8] >> (idx % 8) & 1u;
}

static void set_code_bit(CODE_BITS *code, uint32 idx, uint32 val)
{
    FUNCTION_MARKER(0x80032050, "1.EXE");
    uint32 shift = idx % 8;
    uint8 *byte = &code->bytes[idx / 8];
    *byte = (uint8)(*byte & ~(1u << shift) | val << shift);
}

static uint32 code_checksum(CODE_BITS code)
{
    FUNCTION_MARKER(0x80032094, "1.EXE");
    uint32 sum = 1;
    for (uint32 i = 0; code.count; ++i)
    {
        uint32 bits = take_bits(&code, 3);
        sum += 1 + 5 * (sum + 2 * i + bits);
    }
    return sum & 4095;
}

static void mask_code(CODE_BITS *code)
{
    FUNCTION_MARKER(0x80032138, "1.EXE");
    static const uint8 mask[] = {180, 147, 86, 169, 101, 150};
    for (uint32 i = 0; i < 6; ++i)
    {
        code->bytes[i] ^= mask[i];
    }
}

static void encode_progress(void)
{
    FUNCTION_MARKER(0x80032184, "1.EXE");
    CODE_BITS fields = {0}, output = {0};
    uint32 layout = pad_layout_code();
    append_bits(&fields, player_lives, 3);
    append_bits(&fields, equipped_tires(), 2);
    append_bits(&fields, layout, 3);
    append_bits(&fields, equipped_engine(), 2);
    append_bits(&fields, player_credits, 17);
    append_bits(&fields, campaign_mission, 6);
    append_bits(&fields, code_checksum(fields), 12);
    for (uint32 i = 0; i < 45; ++i)
    {
        set_code_bit(&output, bit_poss[i], code_bit(&fields, i));
    }
    output.count = fields.count;
    mask_code(&output);
    for (uint32 i = 0; i < 9; ++i)
    {
        progress_code[8 - i] = alphabet[take_bits(&output, 5)];
    }
    progress_code[9] = 0;
}

sint32 restore_progress_code(void)
{
    FUNCTION_MARKER(0x80032388, "1.EXE");
    CODE_BITS input = {0}, fields = {0};
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 code = 0;
        while (code < 32 && progress_code[i] != alphabet[code])
        {
            ++code;
        }
        append_bits(&input, code, 5);
    }
    mask_code(&input);
    for (uint32 i = 0; i < 45; ++i)
    {
        set_code_bit(&fields, i, code_bit(&input, bit_poss[i]));
    }
    fields.count = input.count;
    uint32 checksum = take_bits(&fields, 12);
    if (checksum != code_checksum(fields))
    {
        return -1;
    }
    uint32 mission = take_bits(&fields, 6);
    uint32 credits = take_bits(&fields, 17);
    uint32 engine = take_bits(&fields, 2);
    uint32 layout = take_bits(&fields, 3);
    uint32 tires = take_bits(&fields, 2);
    uint32 lives = take_bits(&fields, 3);
    if (!mission || mission >= 26 || credits > 99999)
    {
        return -1;
    }
    pad_restore_layout(layout);
    campaign_mission = mission;
    equip_tires(tires);
    equip_engine(engine);
    player_credits = credits;
    player_lives = lives;
    equip_armor(255);
    return 0;
}

static uint8 letter_idx(char letter)
{
    FUNCTION_MARKER(0x80071AAC, "1.EXE");
    for (uint8 i = 0; i < 32; ++i)
    {
        if (alphabet[i] == letter)
        {
            return i;
        }
    }
    return 0;
}

static uint32 update_letter_steps(void)
{
    FUNCTION_MARKER(0x80071AE0, "1.EXE");
    for (uint32 i = 9; i; --i)
    {
        letter_steps[i - 1] = 2 * letter_idx(progress_code[i - 1]);
    }
    return letter_steps[0];
}

uint32 prepare_progress_code(void)
{
    FUNCTION_MARKER(0x80071434, "1.EXE");
    encode_progress();
    return update_letter_steps();
}

uint32 clamp_menu_val(uint32 val, uint32 maximum)
{
    FUNCTION_MARKER(0x80071960, "1.EXE");
    if ((sint32)val < 0)
    {
        return 0;
    }
    return (sint32)val > (sint32)maximum ? maximum : val;
}

void edit_progress_code(void)
{
    FUNCTION_MARKER(0x800717A8, "1.EXE");
    uint32 old = sel_letter, sel = old;
    uint32 step = letter_steps[old];
    uint32 taps = pad_pressed((uint32)(sint16)PADLleft);
    taps |= pad_pressed(PADLright);
    uint32 held = pad_buttons();
    if (held & 0x5000)
    {
        if (held & 0x4000)
        {
            ++step;
        }
        if (held & 0x1000)
        {
            --step;
        }
        step &= 63;
        progress_code[old] = alphabet[step >> 1];
        if (step >> 1 != letter_steps[old] >> 1)
        {
            sound_play(36, 2048, 192, NULL);
        }
        letter_steps[old] = (uint8)step;
    }
    else
    {
        if (taps & 0x2000)
        {
            ++sel;
        }
        if (taps & 0x8000)
        {
            --sel;
        }
        sel = clamp_menu_val(sel, 8);
        if (sel != old)
        {
            sound_play(29, 2048, 255, NULL);
        }
    }
    char letter[2] = {progress_code[old], 0};
    draw_menu_text(letter, 0x7F7F7F, old * 15 + 125, 87, 99, 1);
    sel_letter = sel;
}

void reset_progress_code(void)
{
    for (uint32 i = 0; i < 9; ++i)
    {
        progress_code[i] = 'B';
        letter_steps[i] = 0;
    }
    progress_code[9] = 0;
    sel_letter = 0;
}
