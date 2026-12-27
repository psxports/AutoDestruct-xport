#include <stdlib.h>
#include <string.h>

#include "player_state.h"
#include "psx.h"
#include "weapons.h"
#include "ground_effects.h"
#include "controller.h"
#include "game_time.h"
#include "sound_voices.h"

typedef struct
{
    sint16 capacity;
    uint16 damage[3];
    uint32 mask;
} WEAPON_STATS;

typedef struct
{
    const WEAPON_STATS *stats;
    uint32 required;
    uint16 delay;
    void (*fire)(ACTOR *owner, uint32 weapon);
} WEAPON;

uint16 player_armor;
static LOADOUT equipment = {
    0xFFFFFFFF,
    {999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999},
    0,
    0,
    4096,
    0,
    0,
    0,
    5,
    0
};

static WEAPON_STATS stats[] = {
    {50,   {128, 128, 128},    0x1   },
    {50,   {256, 256, 256},    0x1   },
    {500,  {0, 0, 0},          0x2   },
    {100,  {0, 0, 0},          0x2   },
    {500,  {0, 0, 0},          0x4   },
    {200,  {70, 70, 120},      0x8   },
    {100,  {70, 256, 186},     0x8   },
    {50,   {70, 186, 512},     0x8   },
    {200,  {70, 70, 120},      0x8   },
    {100,  {70, 100, 342},     0x8   },
    {100,  {50, 90, 120},      0x8   },
    {100,  {50, 90, 120},      0x8   },
    {5000, {32, 30, 2},        0x10  },
    {5000, {32, 30, 2},        0x20  },
    {200,  {32, 30, 2},        0x40  },
    {100,  {100, 156, 256},    0x80  },
    {50,   {262, 250, 512},    0x100 },
    {100,  {252, 260, 256},    0x100 },
    {100,  {128, 1024, 640},   0x100 },
    {100,  {680, 280, 1080},   0x100 },
    {200,  {768, 32, 64},      0xA00 },
    {200,  {768, 32, 64},      0x1400},
    {200,  {768, 96, 32},      0xA00 },
    {200,  {768, 96, 32},      0x1400},
    {200,  {768, 256, 512},    0x2000},
    {1,    {4096, 4096, 4096}, 0x100 },
};

static void skip_weapon(ACTOR *owner, uint32 weapon);

static const WEAPON weapons[] = {
    {&stats[0],  1, 32,  deploy_mine           },
    {&stats[1],  1, 32,  deploy_quiet_mine     },
    {&stats[2],  1, 32,  deploy_slick          },
    {&stats[3],  1, 32,  start_slick_trail     },
    {&stats[4],  1, 128, deploy_smoke          },
    {&stats[5],  1, 40,  fire_rocket           },
    {&stats[6],  1, 40,  fire_medium_rocket    },
    {&stats[7],  1, 40,  fire_heavy_rocket     },
    {&stats[8],  1, 40,  fire_homer            },
    {&stats[9],  1, 40,  fire_homer            },
    {&stats[10], 1, 40,  fire_swarm            },
    {&stats[11], 1, 40,  fire_heavy_swarm      },
    {&stats[25], 1, 30,  fire_rocket           },
    {&stats[9],  1, 40,  fire_homer            },
    {&stats[12], 1, 8,   fire_machine_gun      },
    {&stats[13], 1, 8,   fire_twin_machine_guns},
    {&stats[14], 1, 20,  fire_cannon           },
    {&stats[15], 1, 60,  fire_heavy_cannon     },
    {&stats[16], 1, 30,  fire_bouncer          },
    {&stats[17], 1, 30,  fire_grenade          },
    {&stats[18], 1, 30,  fire_grenade          },
    {&stats[19], 1, 30,  fire_grenade          },
    {&stats[20], 1, 20,  fire_laser            },
    {&stats[21], 1, 20,  fire_double_laser     },
    {&stats[22], 1, 20,  fire_laser_beam       },
    {&stats[23], 1, 20,  fire_double_beam      },
    {&stats[24], 1, 30,  fire_plasma           },
    {&stats[25], 1, 30,  skip_weapon           },
    {&stats[25], 1, 30,  fire_rocket           },
    {&stats[25], 1, 30,  fire_grenade          },
    {&stats[25], 1, 30,  fire_grenade          },
    {&stats[25], 1, 30,  fire_grenade          },
    {&stats[25], 1, 30,  fire_grenade          },
    {&stats[25], 1, 30,  fire_grenade          },
};

static uint16 armor_resistance[9][3] = {
    {16,   27,  27 },
    {16,   80,  90 },
    {32,   96,  90 },
    {90,   105, 105},
    {128,  160, 200},
    {70,   400, 256},
    {200,  128, 256},
    {128,  64,  512},
    {1024, 128, 250},
};
static sint16 engine_speeds[] = {120, 140, 160};

void load_weapon_parameters(const uint8 *data, uint32 bytes)
{
    if (bytes < 0x38E)
        abort();
    for (uint32 i = 0; i < 26; ++i)
    {
        const uint8 *row = data + 0xB4 + 20 * i;
        memcpy(&stats[i].capacity, row + 4, 2);
        memcpy(stats[i].damage, row + 6, 6);
    }
    for (uint32 i = 0; i < 9; ++i)
    {
        memcpy(armor_resistance[i], data + 0x2E6 + 16 * i, 6);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        memcpy(&engine_speeds[i], data + 0x374 + 12 * i, 2);
    }
}

static const WEAPON *weapon_desc(uint32 idx)
{
    if (idx >= 34)
        abort();
    return &weapons[idx];
}

static sint16 *ammo_slot(uint32 idx)
{
    if (idx >= 32)
        abort();
    return &equipment.ammo[idx];
}

void capture_loadout(LOADOUT *dst)
{
    FUNCTION_MARKER(0x8003CA68, "1.EXE");
    *dst = equipment;
}

void restore_loadout(const LOADOUT *src)
{
    FUNCTION_MARKER(0x8003CAB4, "1.EXE");
    equipment = *src;
}

uint32 sel_weapon_grp(void)
{
    FUNCTION_MARKER(0x8003CAFC, "1.EXE");
    return equipment.sel >= 8 && equipment.sel <= 11 ? 2 : 1;
}

void update_weapon_delay(void)
{
    FUNCTION_MARKER(0x8003CB14, "1.EXE");
    if (equipment.cooldown > 0)
    {
        equipment.cooldown -= (uint16)frame_ticks;
        if (equipment.cooldown < 0)
            equipment.cooldown = 0;
    }
}

void fire_weapon(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003CB54, "1.EXE");
    weapon = ((sint16)weapon);
    weapon_desc(weapon)->fire(owner, weapon);
}

sint32 fire_sel_weapon(ACTOR *owner)
{
    FUNCTION_MARKER(0x8003CB98, "1.EXE");
    uint32 idx = equipment.sel;
    const WEAPON *weapon = weapon_desc(idx);
    sint16 *ammo = ammo_slot(idx);
    if (!(weapon->stats->mask & equipment.unlocked))
    {
        sound_play(36, 2048, 255, NULL);
        return -1;
    }
    if ((uint32)*ammo < weapon->required)
    {
        sound_play(36, 2048, 255, NULL);
        equipment.cooldown = 100;
        return -1;
    }
    if (equipment.cooldown)
        return -2;
    equipment.cooldown = idx == 3 ? 128 : idx == 11 ? 80 : weapon->delay;
    --*ammo;
    weapon->fire(owner, idx);
    return 0;
}

static uint32 weapon_capacity(uint32 weapon)
{
    FUNCTION_MARKER(0x8003CE7C, "1.EXE");
    return weapon_desc(((sint16)weapon))->stats->capacity;
}

uint32 sel_ammo(void)
{
    FUNCTION_MARKER(0x8003CF6C, "1.EXE");
    return (uint32)*ammo_slot(equipment.sel);
}

void next_weapon(void)
{
    FUNCTION_MARKER(0x8003CF8C, "1.EXE");
    pad_state.suppress_first_action = 1;
    if (++equipment.sel >= 32)
        equipment.sel = 0;
}

uint32 sel_weapon(void)
{
    FUNCTION_MARKER(0x8003CFEC, "1.EXE");
    return equipment.sel;
}

void select_weapon(uint32 idx)
{
    FUNCTION_MARKER(0x8003CFF8, "1.EXE");
    equipment.sel = (sint16)idx;
}

uint32 add_ammo(uint32 weapon, uint32 amount)
{
    FUNCTION_MARKER(0x8003D02C, "1.EXE");
    sint16 *ammo = ammo_slot(((sint16)weapon));
    if (*ammo == -1)
        *ammo = 0;
    *ammo = (sint16)((uint32)*ammo + amount);
    if (*ammo <= (sint16)weapon_capacity(weapon))
        return 0;
    *ammo = (sint16)weapon_capacity(weapon);
    return (uint32)*ammo;
}

static uint32 consume_round(sint16 *ammo, uint32 rounds)
{
    FUNCTION_MARKER(0x8003D0D4, "1.EXE");
    if ((sint32)rounds > 0)
        *ammo = (sint16)--rounds;
    return rounds;
}

static uint32 dec_weapon_stock(uint32 weapon)
{
    FUNCTION_MARKER(0x8003D0BC, "1.EXE");
    sint16 *ammo = ammo_slot(((sint16)weapon));
    return consume_round(ammo, (uint32)*ammo);
}

void reset_weapons(void)
{
    FUNCTION_MARKER(0x8003D0F4, "1.EXE");
    memset(equipment.ammo, 0, sizeof(equipment.ammo));
    equipment.unlocked = 11;
}

void grant_all_weapons(void)
{
    FUNCTION_MARKER(0x8003D13C, "1.EXE");
    for (uint32 i = 0; i < 27; ++i)
    {
        equipment.ammo[i] = (sint16)weapon_capacity(i);
    }
    equipment.ammo[12] = equipment.ammo[13] = 0;
    equipment.unlocked = 0xFFFFFF;
}

uint32 equipped_armor(void)
{
    FUNCTION_MARKER(0x8003D270, "1.EXE");
    return equipment.armor;
}

uint32 equipped_engine(void)
{
    FUNCTION_MARKER(0x8003D67C, "1.EXE");
    return equipment.engine;
}

uint32 equipped_tires(void)
{
    FUNCTION_MARKER(0x8003D688, "1.EXE");
    return equipment.tires;
}

uint32 nitro_count(void)
{
    FUNCTION_MARKER(0x8003D6AC, "1.EXE");
    return equipment.nitro;
}

void equip_armor(uint32 armor)
{
    FUNCTION_MARKER(0x8003D27C, "1.EXE");
    equipment.armor = (sint16)armor;
}

void set_vehicle_health(uint32 health)
{
    FUNCTION_MARKER(0x8003D324, "1.EXE");
    equipment.health = (sint16)health;
}

void equip_engine(uint32 engine)
{
    FUNCTION_MARKER(0x8003D694, "1.EXE");
    equipment.engine = (sint16)engine;
}

void equip_tires(uint32 tires)
{
    FUNCTION_MARKER(0x8003D6A0, "1.EXE");
    equipment.tires = (sint16)tires;
}

void set_nitro(uint32 nitro)
{
    FUNCTION_MARKER(0x8003D6B8, "1.EXE");
    equipment.nitro = (sint16)nitro;
}

void unlock_weapon(uint32 weapon)
{
    FUNCTION_MARKER(0x8003D5DC, "1.EXE");
    equipment.unlocked |= weapon_desc(((sint16)weapon))->stats->mask;
}

uint32 engine_speed(void)
{
    FUNCTION_MARKER(0x8003D654, "1.EXE");
    if ((uint32)equipment.engine >= 3)
        abort();
    return engine_speeds[equipment.engine];
}

void add_nitro(void)
{
    FUNCTION_MARKER(0x8003D6C4, "1.EXE");
    if (equipment.nitro < 5)
        ++equipment.nitro;
}

static sint32 armor_damage(sint32 amount, uint16 resistance)
{
    if (!resistance)
    {
        xport_mips_break(7);
        return 0;
    }
    return amount / resistance;
}

uint32 apply_weapon_damage(uint16 *state, uint32 kind)
{
    FUNCTION_MARKER(0x8003D338, "1.EXE");
    uint32 packed = *state;
    sint32 stage = (sint16)packed >> 8;
    sint32 armor_strength = packed & 255;
    sint32 damage0;
    sint32 damage1;
    sint32 damage2;
    sint32 scale;
    sint32 remaining_armor;
    uint32 avg_damage;
    const uint16 *damage = weapon_desc(((sint16)kind))->stats->damage;
    if (stage)
    {
        --stage;
        if (stage < 0)
            stage = 0;
        if (stage >= 9)
        {
            xport_mips_break(7);
            return 0;
        }
        const uint16 *resistance = armor_resistance[stage];
        damage0 = armor_damage((damage[0] + 1u) << 16, resistance[0]);
        damage1 = armor_damage((damage[1] + 1u) << 16, resistance[1]);
        damage2 = armor_damage((damage[2] + 1u) << 16, resistance[2]);
        scale = (armor_strength ^ 255) >> 2;
    }
    else
    {
        damage0 = (uint32)damage[0] << 16;
        if (damage0 < 0)
            damage0 += 3;
        damage0 >>= 2;
        damage1 = (uint32)damage[1] << 16;
        if (damage1 < 0)
            damage1 += 3;
        damage1 >>= 2;
        damage2 = (uint32)damage[2] << 16;
        if (damage2 < 0)
            damage2 += 3;
        damage2 >>= 2;
        armor_strength = 0;
        scale = 15;
    }
    scale = scale ? scale << 8 : 256;
    remaining_armor = armor_strength - ((armor_strength ^ 255) >> 3) - 1;
    if (remaining_armor < 0)
        remaining_armor = 0;
    damage0 = (sint32)(damage0 / 256 * (uint32)scale) >> 16;
    damage1 = (sint32)(damage1 / 256 * (uint32)scale) >> 16;
    damage2 = (sint32)(damage2 / 256 * (uint32)scale) >> 16;
    avg_damage = (sint16)((damage0 + damage1 + damage2) / 3);
    *state = (uint16)(((stage + 1) << 8) + remaining_armor);
    return avg_damage;
}

uint32 use_nitro(void)
{
    sint32 n = equipment.nitro;
    uint32 prev, channel;
    FUNCTION_MARKER(0x8003D6F0, "1.EXE");
    if (n <= 0)
        return n;
    if ((sint32)player_state.boost_ticks > 0)
        return n - 1;
    prev = player_state.speed_limit;
    equipment.nitro = (sint16)(n - 1);
    player_state.boost_ticks = 20 * simulation_rate;
    player_state.base_speed = prev;
    if (equipment.engine == 0)
        player_state.speed_limit = prev + 546120;
    else if (equipment.engine == 1)
        player_state.speed_limit = prev + 455100;
    else if (equipment.engine == 2)
        player_state.speed_limit = prev + 364080;
    channel = sound_play(58, 2048, 192, NULL);
    vehicle_audio.nitro = (sint16)channel;
    return sound_play(59, 2048, 192, NULL);
}

static void skip_weapon(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x800464A8, "1.EXE");
}

void reset_loadout(void)
{
    equipment = (LOADOUT){.unlocked = 0xFFFFFFFF, .health = 4096, .nitro = 5};
    for (uint32 i = 0; i < 32; ++i)
    {
        equipment.ammo[i] = 999;
    }
    player_armor = 0;
}
