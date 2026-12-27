#include "menu.h"
#include "controller.h"
#include "sound_voices.h"

uint16 menu_unlocked[20];

static const uint16 sequences[20][15] = {
    {PADLup, PADLdown, PADLleft, PADLright, PADLdown, PADLright, PADL1, PADR1, PADR1},
    {PADL1, PADLdown, PADR1, PADLleft, PADL1, PADLright, PADR1},
    {PADLleft, PADR1, PADLup, PADL1, PADLup, PADLright, PADR1, PADLdown, PADL1},
    {PADLup, PADR1, PADLdown, PADL1, PADLup, PADLleft, PADR1, PADLright, PADL1},
    {PADLup, PADLdown, PADLup, PADLleft, PADLright, PADR1, PADL1, PADR1, PADL1},
    {PADR1, PADL1, PADR1, PADL1, PADLup, PADLdown, PADLup, PADLleft, PADLright},
    {PADLleft, PADR1, PADLright, PADR1, PADLleft, PADR1, PADLright, PADR1},
    {PADL1, PADLright, PADLdown, PADLleft, PADLup, PADR1},
    {PADL1, PADLleft, PADLright, PADR1, PADLleft, PADLright, PADL1},
    {PADL1, PADLleft, PADL1, PADR1, PADLright, PADR1},
    {PADLup, PADLright, PADLleft, PADLdown, PADRright, PADL1, PADR1, PADR1, PADL1, PADRright, PADLdown, PADLleft, PADLright, PADLup},
    {PADLup, PADLdown, PADRright, PADL1, PADR1, PADL1, PADRright, PADLdown, PADLup},
    {PADRleft, PADRright, PADR1, PADL1, PADRright, PADLdown, PADL1, PADLup},
    {PADL1, PADRright, PADLdown, PADL1, PADLup, PADRleft, PADRright, PADR1},
    {PADL1, PADR1, PADLup, PADRright, PADLdown, PADRleft, PADLright, PADR1, PADL1},
    {PADLdown, PADL1, PADL1, PADRright, PADRright, PADR1, PADLup, PADRleft, PADL1},
    {PADL1, PADL1, PADL1, PADL1, PADLleft, PADRright, PADRright, PADRleft, PADL1},
    {PADL1, PADRright, PADLleft, PADL1, PADRright, PADR1, PADL1, PADLup, PADR1, PADLdown},
    {PADR1, PADL1, PADRright, PADLleft, PADRright, PADRright, PADLleft, PADL1, PADRright},
    {PADL1, PADR1, PADL1, PADLup, PADLdown, PADRright, PADLdown, PADLright, PADLleft, PADRleft, PADR1},
};

static uint32 menu_unlock_mask(void)
{
    FUNCTION_MARKER(0x8006F2B0, "1.EXE");
    uint32 mask = 0;
    for (uint32 i = 0; i < 20; ++i)
    {
        if (menu_unlocked[i] == 1)
            mask |= 1u << i;
    }
    return mask;
}

static void menu_restore_unlocks(uint32 mask)
{
    FUNCTION_MARKER(0x8006F2F4, "1.EXE");
    for (uint32 i = 0; i < 20; ++i)
    {
        menu_unlocked[i] = mask >> i & 1;
    }
}

static uint16 progress[20];

void menu_check_sequences(void)
{
    FUNCTION_MARKER(0x8006F338, "1.EXE");

    static const uint32 masks[] = {PADLup, (uint32)(sint16)PADLleft, PADLright, PADLdown, PADL1, PADL2, PADR1, PADR2, PADRright, PADRleft};
    uint32 bits = 0;
    for (uint32 i = 0; i < 10; ++i)
    {
        bits |= ((sint16)pad_pressed(masks[i]));
    }
    for (uint32 i = 0; i < 20; ++i)
    {
        if (menu_unlocked[i] == 1)
            continue;
        if (bits & ((sint16)sequences[i][progress[i]]))
        {
            if (!sequences[i][++progress[i]])
            {
                menu_unlocked[i] = 1;
                sound_play(47, 2048, 255, NULL);
            }
        }
        else if (bits)
            progress[i] = 0;
    }
}

uint32 menu_item_visible(uint32 kind)
{
    FUNCTION_MARKER(0x80070A0C, "1.EXE");
    if (kind == 256)
        return (sint16)pad_kind() == 2;
    if (kind == 261)
        return (sint16)pad_kind() != -1;
    if (kind == 257 || kind == 258)
        return menu_unlocked[kind - 257];
    if (kind == 260)
        return menu_unlocked[6];
    if (kind >= 262 && kind <= 264)
        return menu_unlocked[kind - 255];
    if (kind >= 267 && kind <= 276)
        return menu_unlocked[kind - 257];
    return 1;
}

void menu_reset_sequences(void)
{
    for (uint32 i = 0; i < 20; ++i)
    {
        progress[i] = 0;
    }
}
