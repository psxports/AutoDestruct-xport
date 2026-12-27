#include <stdlib.h>

#include "psx.h"
#include "mission.h"
#include "actor_contacts.h"
#include "game_random.h"
#include "game_trig.h"

typedef struct
{
    WORLD_VECTOR pos;
    uint32 radius;
} BLAST;

typedef struct
{
    uint32 (*resolve)(const CONTACT *left, const CONTACT *right);
    uint8 reverse;
} CONTACT_RULE;

static const CONTACT_RULE rules[11][11] = {
    [0][1] = {collide_vehicles,          0},
      [0][2] = {collide_vehicles,          0},
      [0][3] = {collide_pedestrian,        0},
      [0][4] = {collide_proximity,         1},
      [0][5] = {collide_pickup,            0},
      [0][6] = {projectile_hit_model,      0},
      [0][7] = {collide_map_model,         0},
      [0][9] = {collide_vehicles,          0},
      [0][10] = {collide_map_model,         0},
      [1][0] = {collide_vehicles,          1},
      [1][1] = {collide_vehicles,          0},
      [1][2] = {collide_vehicles,          0},
      [1][3] = {collide_pedestrian,        0},
      [1][4] = {collide_proximity,         1},
      [1][6] = {projectile_hit_model,      0},
      [1][7] = {collide_map_model,         0},
      [1][9] = {collide_vehicles,          0},
      [1][10] = {collide_map_model,         0},
      [2][0] = {collide_vehicles,          1},
      [2][1] = {collide_vehicles,          0},
      [2][2] = {collide_vehicles,          0},
    [2][3] = {collide_pedestrian,        0},
      [2][4] = {collide_proximity,         1},
      [2][5] = {collide_pickup,            0},
      [2][6] = {projectile_hit_model,      0},
      [2][7] = {collide_map_model,         0},
      [2][9] = {collide_vehicles,          0},
      [2][10] = {collide_map_model,         0},
      [3][0] = {collide_pedestrian,        1},
      [3][1] = {collide_pedestrian,        1},
      [3][2] = {collide_pedestrian,        1},
      [3][6] = {projectile_hit_pedestrian, 1},
      [4][0] = {collide_proximity,         0},
      [4][1] = {collide_proximity,         0},
      [4][2] = {collide_proximity,         0},
      [5][0] = {collide_pickup,            1},
      [5][2] = {collide_pickup,            1},
      [6][0] = {projectile_hit_model,      1},
      [6][1] = {projectile_hit_model,      1},
      [6][2] = {projectile_hit_model,      1},
      [6][3] = {projectile_hit_pedestrian, 0},
      [6][7] = {projectile_hit_model,      1},
    [6][8] = {projectile_hit_model,      1},
      [6][9] = {projectile_hit_model,      1},
      [6][10] = {projectile_hit_model,      1},
      [7][0] = {collide_map_model,         1},
      [7][1] = {collide_map_model,         1},
      [7][2] = {collide_map_model,         1},
      [7][6] = {projectile_hit_model,      0},
      [7][9] = {collide_map_model,         1},
      [8][6] = {projectile_hit_model,      0},
      [9][0] = {collide_vehicles,          1},
      [9][1] = {collide_vehicles,          1},
      [9][2] = {collide_vehicles,          1},
      [9][6] = {projectile_hit_model,      0},
      [9][9] = {collide_vehicles,          1},
      [9][10] = {collide_map_model,         0},
      [10][0] = {collide_map_model,         1},
      [10][1] = {collide_map_model,         1},
      [10][2] = {collide_map_model,         1},
      [10][6] = {projectile_hit_model,      0},
      [10][9] = {collide_map_model,         1},
};

static CONTACT contacts[256];
static BLAST blasts[16];
static uint32 contact_count, blast_count;
static uint32 contact_i, contact_j;
uint32 impact_scale;

void reflect_motion(uint32 x, uint32 z, uint32 *vx, uint32 *vz)
{
    FUNCTION_MARKER(0x80023918, "1.EXE");
    *vx = 0 - *vx;
    *vz = 0 - *vz;
    uint32 bearing = vector_bearing(x, z);
    uint32 delta = bearing - vector_bearing((uint32)((sint32)*vx >> 8), (uint32)((sint32)*vz >> 8)) & 4095;
    impact_scale = (delta >= 2049 ? 4096 - delta : delta) * 24 + 0x4000;
    if (delta - 1025 >= 2047)
    {
        uint32 idx = bearing + delta & 4095;
        sint32 mag = (sint32)vector_len(*vx, *vz) >> 8;
        sint32 s = game_sine[idx] >> 4;
        sint32 c = game_cosine[idx] >> 4;
        uint32 scale = impact_scale >> 8;
        *vx = 0 - ((sint32)(mag * (uint32)s) >> 8) * scale;
        *vz = 0 - ((sint32)(mag * (uint32)c) >> 8) * scale;
    }
    *vx = 0 - *vx;
    *vz = 0 - *vz;
}

void clear_actor_contacts(void)
{
    while (contact_count)
    {
        release_object_block(&contacts[--contact_count].actor->block);
    }
}

void reset_contact_cursor(void)
{
    contact_i = 0;
    contact_j = 1;
}

uint32 queue_actor_contact(ACTOR *actor, uint32 size, uint32 category, uint32 active, const WORLD_VECTOR *prev)
{
    FUNCTION_MARKER(0x80029970, "1.EXE");
    if (contact_count >= 256)
        return contact_count << 2;
    if ((uint8)category >= 11)
        abort();
    uint32 idx = contact_count++;
    retain_object_block(&actor->block);
    contacts[idx] = (CONTACT){actor, *prev, (uint8)category, (uint8)active, (uint16)size};
    return idx * 20;
}

uint32 queue_blast(uint32 radius, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x80029A1C, "1.EXE");
    if (blast_count >= 16)
        return 0;
    blasts[blast_count++] = (BLAST){*pos, radius};
    return blast_count;
}

static void resolve_pair(const CONTACT *left, const CONTACT *right)
{
    if (!left->active && !right->active)
        return;
    uint32 dx = left->actor->draw.pos.ux - right->actor->draw.pos.ux;
    uint32 dz = left->actor->draw.pos.uz - right->actor->draw.pos.uz;
    if ((sint32)dx < 0)
        dx = 0 - dx;
    if ((sint32)dz < 0)
        dz = 0 - dz;
    if ((sint32)dx >= 2048 || (sint32)dz >= 2048)
        return;
    const CONTACT_RULE *rule = &rules[left->category][right->category];
    if (rule->reverse)
        rule->resolve(right, left);
    else if (rule->resolve)
        rule->resolve(left, right);
}

uint32 process_col_pair(void)
{
    FUNCTION_MARKER(0x8002DA84, "1.EXE");
    if (contact_count < 2 || contact_i == contact_count - 1)
        return 1;
    if (contact_i >= contact_count || contact_j >= contact_count)
        abort();
    resolve_pair(&contacts[contact_i], &contacts[contact_j]);
    if (++contact_j == contact_count)
    {
        ++contact_i;
        contact_j = contact_i + 1;
    }
    return contact_i == contact_count - 1;
}

static void apply_blast(const CONTACT *contact, const BLAST *blast, uint32 distance)
{
    FUNCTION_MARKER(0x8002D7D4, "1.EXE");
    ACTOR *actor = contact->actor;
    uint32 flags = game_random() & 0xBEF;
    uint32 strength = blast->radius - distance;
    if ((sint32)strength < 0)
        strength = 0 - strength;
    if ((sint32)strength >= 9)
        strength = 8;
    uint32 angle = vector_bearing(actor->draw.pos.ux - blast->pos.ux, actor->draw.pos.uz - blast->pos.uz) & 4095;
    uint32 x = (sint32)(strength * game_sine[angle]) >> 8;
    uint32 z = (sint32)(strength * game_cosine[angle]) >> 8;
    WORLD_VECTOR impulse = {x, 0, z};
    x = ((sint32)x < 0 ? 0 - x : x) >> 7;
    z = ((sint32)z < 0 ? 0 - z : z) >> 7;
    WORLD_VECTOR extent = {x < 19 ? x : 18, 0, z < 19 ? z : 18};
    WORLD_VECTOR vel = {0};
    actor->methods->vel(actor, &vel);
    if ((sint32)actor->methods->speed(actor) <= 1310719)
    {
        vel.ux += impulse.ux;
        vel.uz += impulse.uz;
    }
    if (contact->category == 2)
    {
        actor->methods->apply_vel(actor, &vel);
        if (actor->vehicle_type - 8u >= 2)
            apply_corner_impulse(actor->wheels, flags, &extent);
    }
    else if (contact->category == 3 || contact->category == 10)
    {
        actor->trigger = 255;
        actor->methods->apply_vel(actor, &impulse);
    }
    else if (contact->category == 1)
        hit_traffic_vehicle(actor, flags, &vel, &extent, 0);
}

void resolve_actor_contacts(void)
{
    FUNCTION_MARKER(0x8002DC94, "1.EXE");
    uint32 j = contact_j;
    for (uint32 i = contact_i; i + 1 < contact_count; ++i)
    {
        for (; j < contact_count; ++j)
        {
            resolve_pair(&contacts[i], &contacts[j]);
        }
        j = i + 2;
    }
    for (uint32 i = 0; i < blast_count; ++i)
    {
        const BLAST *blast = &blasts[i];
        for (uint32 k = 0; k < contact_count; ++k)
        {
            const CONTACT *contact = &contacts[k];
            const WORLD_VECTOR *pos = &contact->actor->draw.pos;
            uint32 distance = vector_len(blast->pos.ux - pos->ux, blast->pos.uz - pos->uz);
            if ((sint32)blast->radius < (sint32)distance)
                continue;
            uint32 dy = blast->pos.uy - pos->uy;
            if ((sint32)dy < 0)
                dy = 0 - dy;
            if ((sint32)blast->radius >= (sint32)dy && (contact->category < 4 || contact->category == 10))
                apply_blast(contact, blast, distance);
        }
    }
    blast_count = 0;
    clear_actor_contacts();
    reset_contact_cursor();
    update_mission_targets();
}
