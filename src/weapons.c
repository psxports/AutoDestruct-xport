#include "player_state.h"
#include "psx.h"
#include "weapons.h"
#include "ground_effects.h"
#include "controller.h"
#include "game_time.h"
#include "sound_voices.h"
#include <stdlib.h>
#include <string.h>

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
    0xFFFFFFFFu,
    {999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999, 999},
    0, 0, 4096, 0, 0, 0, 5, 0
};

static WEAPON_STATS stats[] = {
    {50, {128, 128, 128}, 0x1u},
    {50, {256, 256, 256}, 0x1u},
    {500, {0, 0, 0}, 0x2u},
    {100, {0, 0, 0}, 0x2u},
    {500, {0, 0, 0}, 0x4u},
    {200, {70, 70, 120}, 0x8u},
    {100, {70, 256, 186}, 0x8u},
    {50, {70, 186, 512}, 0x8u},
    {200, {70, 70, 120}, 0x8u},
    {100, {70, 100, 342}, 0x8u},
    {100, {50, 90, 120}, 0x8u},
    {100, {50, 90, 120}, 0x8u},
    {5000, {32, 30, 2}, 0x10u},
    {5000, {32, 30, 2}, 0x20u},
    {200, {32, 30, 2}, 0x40u},
    {100, {100, 156, 256}, 0x80u},
    {50, {262, 250, 512}, 0x100u},
    {100, {252, 260, 256}, 0x100u},
    {100, {128, 1024, 640}, 0x100u},
    {100, {680, 280, 1080}, 0x100u},
    {200, {768, 32, 64}, 0xA00u},
    {200, {768, 32, 64}, 0x1400u},
    {200, {768, 96, 32}, 0xA00u},
    {200, {768, 96, 32}, 0x1400u},
    {200, {768, 256, 512}, 0x2000u},
    {1, {4096, 4096, 4096}, 0x100u},
};

static void skip_weapon(ACTOR *owner, uint32 weapon);

static const WEAPON weapons[] = {
    {&stats[0], 1u, 32, deploy_mine},
    {&stats[1], 1u, 32, deploy_quiet_mine},
    {&stats[2], 1u, 32, deploy_slick},
    {&stats[3], 1u, 32, start_slick_trail},
    {&stats[4], 1u, 128, deploy_smoke},
    {&stats[5], 1u, 40, fire_rocket},
    {&stats[6], 1u, 40, fire_medium_rocket},
    {&stats[7], 1u, 40, fire_heavy_rocket},
    {&stats[8], 1u, 40, fire_homer},
    {&stats[9], 1u, 40, fire_homer},
    {&stats[10], 1u, 40, fire_swarm},
    {&stats[11], 1u, 40, fire_heavy_swarm},
    {&stats[25], 1u, 30, fire_rocket},
    {&stats[9], 1u, 40, fire_homer},
    {&stats[12], 1u, 8, fire_machine_gun},
    {&stats[13], 1u, 8, fire_twin_machine_guns},
    {&stats[14], 1u, 20, fire_cannon},
    {&stats[15], 1u, 60, fire_heavy_cannon},
    {&stats[16], 1u, 30, fire_bouncer},
    {&stats[17], 1u, 30, fire_grenade},
    {&stats[18], 1u, 30, fire_grenade},
    {&stats[19], 1u, 30, fire_grenade},
    {&stats[20], 1u, 20, fire_laser},
    {&stats[21], 1u, 20, fire_double_laser},
    {&stats[22], 1u, 20, fire_laser_beam},
    {&stats[23], 1u, 20, fire_double_beam},
    {&stats[24], 1u, 30, fire_plasma},
    {&stats[25], 1u, 30, skip_weapon},
    {&stats[25], 1u, 30, fire_rocket},
    {&stats[25], 1u, 30, fire_grenade},
    {&stats[25], 1u, 30, fire_grenade},
    {&stats[25], 1u, 30, fire_grenade},
    {&stats[25], 1u, 30, fire_grenade},
    {&stats[25], 1u, 30, fire_grenade},
};

static uint16 armor_resistance[9][3] = {
    {16, 27, 27},
    {16, 80, 90},
    {32, 96, 90},
    {90, 105, 105},
    {128, 160, 200},
    {70, 400, 256},
    {200, 128, 256},
    {128, 64, 512},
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

static const WEAPON *weapon_descriptor(uint32 index)
{
    if (index >= 34)
        abort();
    return &weapons[index];
}

static sint16 *ammo_slot(uint32 index)
{
    if (index >= 32)
        abort();
    return &equipment.ammo[index];
}

void capture_loadout(LOADOUT *destination)
{
    FUNCTION_MARKER(0x8003CA68u, "1.EXE");
    *destination = equipment;
}

void restore_loadout(const LOADOUT *source)
{
    FUNCTION_MARKER(0x8003CAB4u, "1.EXE");
    equipment = *source;
}

uint32 selected_weapon_group(void)
{
    FUNCTION_MARKER(0x8003CAFCu, "1.EXE");
    return equipment.selected >= 8 && equipment.selected <= 11 ? 2 : 1;
}

void update_weapon_delay(void)
{
    FUNCTION_MARKER(0x8003CB14u, "1.EXE");
    if (equipment.cooldown > 0)
    {
        equipment.cooldown -= (uint16)frame_ticks;
        if (equipment.cooldown < 0)
            equipment.cooldown = 0;
    }
}

void fire_weapon(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x8003CB54u, "1.EXE");
    weapon = (uint32)(sint16)weapon;
    weapon_descriptor(weapon)->fire(owner, weapon);
}

sint32 fire_selected_weapon(ACTOR *owner)
{
    FUNCTION_MARKER(0x8003CB98u, "1.EXE");
    uint32 index = (uint32)equipment.selected;
    const WEAPON *weapon = weapon_descriptor(index);
    sint16 *ammo = ammo_slot(index);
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
    equipment.cooldown = index == 3 ? 128 : index == 11 ? 80 : weapon->delay;
    --*ammo;
    weapon->fire(owner, index);
    return 0;
}

uint32 weapon_capacity(uint32 weapon)
{
    FUNCTION_MARKER(0x8003CE7Cu, "1.EXE");
    return (uint32)weapon_descriptor((uint32)(sint16)weapon)->stats->capacity;
}

uint32 selected_ammo(void)
{
    FUNCTION_MARKER(0x8003CF6Cu, "1.EXE");
    return (uint32)*ammo_slot((uint32)equipment.selected);
}

void next_weapon(void)
{
    FUNCTION_MARKER(0x8003CF8Cu, "1.EXE");
    controller_state.suppress_first_action = 1;
    if (++equipment.selected >= 32)
        equipment.selected = 0;
}

uint32 selected_weapon(void)
{
    FUNCTION_MARKER(0x8003CFECu, "1.EXE");
    return (uint32)equipment.selected;
}

void select_weapon(uint32 index)
{
    FUNCTION_MARKER(0x8003CFF8u, "1.EXE");
    equipment.selected = (sint16)index;
}

uint32 add_ammo(uint32 weapon, uint32 amount)
{
    FUNCTION_MARKER(0x8003D02Cu, "1.EXE");
    sint16 *ammo = ammo_slot((uint32)(sint16)weapon);
    if (*ammo == -1)
        *ammo = 0;
    *ammo = (sint16)((uint32)*ammo + amount);
    if (*ammo <= (sint16)weapon_capacity(weapon))
        return 0;
    *ammo = (sint16)weapon_capacity(weapon);
    return (uint32)*ammo;
}

uint32 consume_round(sint16 *ammo, uint32 value)
{
    FUNCTION_MARKER(0x8003D0D4u, "1.EXE");
    if ((sint32)value > 0)
        *ammo = (sint16)--value;
    return value;
}

uint32 decrement_weapon_stock(uint32 weapon)
{
    FUNCTION_MARKER(0x8003D0BCu, "1.EXE");
    sint16 *ammo = ammo_slot((uint32)(sint16)weapon);
    return consume_round(ammo, (uint32)*ammo);
}

void reset_weapons(void)
{
    FUNCTION_MARKER(0x8003D0F4u, "1.EXE");
    memset(equipment.ammo, 0, sizeof(equipment.ammo));
    equipment.unlocked = 11;
}

void grant_all_weapons(void)
{
    FUNCTION_MARKER(0x8003D13Cu, "1.EXE");
    for (uint32 i = 0; i < 27; ++i)
    {
        equipment.ammo[i] = (sint16)weapon_capacity(i);
    }
    equipment.ammo[12] = equipment.ammo[13] = 0;
    equipment.unlocked = 0xFFFFFFu;
}

uint32 equipped_armor(void)
{
    FUNCTION_MARKER(0x8003D270u, "1.EXE");
    return (uint32)equipment.armor;
}

uint32 equipped_engine(void)
{
    FUNCTION_MARKER(0x8003D67Cu, "1.EXE");
    return (uint32)equipment.engine;
}

uint32 equipped_tires(void)
{
    FUNCTION_MARKER(0x8003D688u, "1.EXE");
    return (uint32)equipment.tires;
}

uint32 nitro_count(void)
{
    FUNCTION_MARKER(0x8003D6ACu, "1.EXE");
    return (uint32)equipment.nitro;
}

void equip_armor(uint32 value)
{
    FUNCTION_MARKER(0x8003D27Cu, "1.EXE");
    equipment.armor = (sint16)value;
}

void set_vehicle_health(uint32 value)
{
    FUNCTION_MARKER(0x8003D324u, "1.EXE");
    equipment.health = (sint16)value;
}

void equip_engine(uint32 value)
{
    FUNCTION_MARKER(0x8003D694u, "1.EXE");
    equipment.engine = (sint16)value;
}

void equip_tires(uint32 value)
{
    FUNCTION_MARKER(0x8003D6A0u, "1.EXE");
    equipment.tires = (sint16)value;
}

void set_nitro(uint32 value)
{
    FUNCTION_MARKER(0x8003D6B8u, "1.EXE");
    equipment.nitro = (sint16)value;
}

void unlock_weapon(uint32 weapon)
{
    FUNCTION_MARKER(0x8003D5DCu, "1.EXE");
    equipment.unlocked |= weapon_descriptor((uint32)(sint16)weapon)->stats->mask;
}

uint32 engine_speed(void)
{
    FUNCTION_MARKER(0x8003D654u, "1.EXE");
    if ((uint32)equipment.engine >= 3)
        abort();
    return (uint32)engine_speeds[equipment.engine];
}

void add_nitro(void)
{
    FUNCTION_MARKER(0x8003D6C4u, "1.EXE");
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
    FUNCTION_MARKER(0x8003D338u, "1.EXE");
    uint32 packed = *state;
    sint32 stage = (sint16)packed >> 8, value = packed & 255, x, y, z, scale, next, result;
    const uint16 *damage = weapon_descriptor((uint32)(sint16)kind)->stats->damage;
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
        x = armor_damage((sint32)((damage[0] + 1u) << 16), resistance[0]);
        y = armor_damage((sint32)((damage[1] + 1u) << 16), resistance[1]);
        z = armor_damage((sint32)((damage[2] + 1u) << 16), resistance[2]);
        scale = (value ^ 255) >> 2;
    }
    else
    {
        x = (sint32)((uint32)damage[0] << 16);
        if (x < 0)
            x += 3;
        x >>= 2;
        y = (sint32)((uint32)damage[1] << 16);
        if (y < 0)
            y += 3;
        y >>= 2;
        z = (sint32)((uint32)damage[2] << 16);
        if (z < 0)
            z += 3;
        z >>= 2;
        value = 0;
        scale = 15;
    }
    scale = scale ? scale << 8 : 256;
    next = value - ((value ^ 255) >> 3) - 1;
    if (next < 0)
        next = 0;
    x = (sint32)((uint32)(x / 256) * (uint32)scale) >> 16;
    y = (sint32)((uint32)(y / 256) * (uint32)scale) >> 16;
    z = (sint32)((uint32)(z / 256) * (uint32)scale) >> 16;
    result = (sint16)((x + y + z) / 3);
    *state = (uint16)(((stage + 1) << 8) + next);
    return (uint32)result;
}

uint32 use_nitro(void)
{
    sint32 n = equipment.nitro, kind;
    uint32 previous, v;
    FUNCTION_MARKER(0x8003D6F0u, "1.EXE");
    if (n <= 0)
        return (uint32)n;
    if ((sint32)r_u32(0x800A56BCu) > 0)
        return (uint32)(n - 1);
    previous = player_state.speed_limit;
    equipment.nitro = (sint16)(n - 1);
    w_u32(0x800A56BCu, 20 * r_u32(0x800A56C0u));
    player_state.base_speed = previous;
    kind = equipment.engine;
    if (kind == 0)
        player_state.speed_limit = previous + 546120;
    else if (kind == 1)
        player_state.speed_limit = previous + 455100;
    else if (kind == 2)
        player_state.speed_limit = previous + 364080;
    v = (uint32)sound_play(58u, 2048u, 192u, NULL);
    vehicle_audio.nitro = (sint16)(v);
    return (uint32)sound_play(59u, 2048u, 192u, NULL);
}


static void skip_weapon(ACTOR *owner, uint32 weapon)
{
    FUNCTION_MARKER(0x800464A8u, "1.EXE");
}
