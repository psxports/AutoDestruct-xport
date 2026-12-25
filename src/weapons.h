#ifndef AD_WEAPONS_H
#define AD_WEAPONS_H

#include "scene_actors.h"

typedef struct
{
    uint32 unlocked;
    sint16 ammo[32];
    sint16 cooldown, armor, health, selected, engine, tires, nitro, reserved;
} LOADOUT;

extern uint16 player_armor;
void load_weapon_parameters(const uint8 *data, uint32 bytes);
void capture_loadout(LOADOUT *destination);
void restore_loadout(const LOADOUT *source);
uint32 selected_weapon_group(void);
void update_weapon_delay(void);
void fire_weapon(ACTOR *owner, uint32 weapon);
sint32 fire_selected_weapon(ACTOR *owner);
uint32 weapon_capacity(uint32 weapon);
uint32 selected_ammo(void);
void next_weapon(void);
uint32 selected_weapon(void);
void select_weapon(uint32 index);
uint32 add_ammo(uint32 weapon, uint32 amount);
uint32 consume_round(sint16 *ammo, uint32 value);
uint32 decrement_weapon_stock(uint32 weapon);
void reset_weapons(void);
void grant_all_weapons(void);
uint32 equipped_armor(void);
uint32 equipped_engine(void);
uint32 equipped_tires(void);
uint32 nitro_count(void);
void equip_armor(uint32 value);
void set_vehicle_health(uint32 value);
void equip_engine(uint32 value);
void equip_tires(uint32 value);
void set_nitro(uint32 value);
void unlock_weapon(uint32 weapon);
uint32 engine_speed(void);
void add_nitro(void);
uint32 apply_weapon_damage(uint16 *state, uint32 kind);
uint32 use_nitro(void);

void set_projectile_shooter(ACTOR *projectile, ACTOR *owner);
void trigger_projectile(ACTOR *projectile);
void deploy_smoke(ACTOR *owner, uint32 ignored);
void fire_rocket(ACTOR *owner, uint32 weapon);
void fire_medium_rocket(ACTOR *owner, uint32 weapon);
void fire_heavy_rocket(ACTOR *owner, uint32 weapon);
void fire_homer(ACTOR *owner, uint32 weapon);
void fire_swarm(ACTOR *owner, uint32 weapon);
void fire_heavy_swarm(ACTOR *owner, uint32 weapon);
void fire_machine_gun(ACTOR *owner, uint32 damage);
void fire_twin_machine_guns(ACTOR *owner, uint32 damage);
void fire_cannon(ACTOR *owner, uint32 damage);
void fire_heavy_cannon(ACTOR *owner, uint32 damage);
void fire_bouncer(ACTOR *owner, uint32 weapon);
void fire_grenade(ACTOR *owner, uint32 weapon);
void fire_laser(ACTOR *object, uint32 mode);
void fire_double_laser(ACTOR *owner, uint32 damage);
void fire_laser_beam(ACTOR *owner, uint32 weapon);
void fire_double_beam(ACTOR *owner, uint32 weapon);
void fire_plasma(ACTOR *owner, uint32 weapon);

#endif
