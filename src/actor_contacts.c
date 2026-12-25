#include "mission.h"
#include "actor_contacts.h"
#include "game_random.h"
#include "game_trig.h"
#include "native_call_dispatch.h"
#include <stdlib.h>

typedef struct
{
    uint32 position[3];
    uint32 radius;
} BLAST;

typedef struct
{
    uint32 (*resolve)(const CONTACT *left, const CONTACT *right);
    uint8 reverse;
} CONTACT_RULE;

static const CONTACT_RULE rules[11][11] = {
    [0][1] = {collide_vehicles, 0},
    [0][2] = {collide_vehicles, 0},
    [0][3] = {collide_pedestrian, 0},
    [0][4] = {collide_proximity, 1},
    [0][5] = {collide_pickup, 0},
    [0][6] = {projectile_hit_model, 0},
    [0][7] = {collide_map_model, 0},
    [0][9] = {collide_vehicles, 0},
    [0][10] = {collide_map_model, 0},
    [1][0] = {collide_vehicles, 1},
    [1][1] = {collide_vehicles, 0},
    [1][2] = {collide_vehicles, 0},
    [1][3] = {collide_pedestrian, 0},
    [1][4] = {collide_proximity, 1},
    [1][6] = {projectile_hit_model, 0},
    [1][7] = {collide_map_model, 0},
    [1][9] = {collide_vehicles, 0},
    [1][10] = {collide_map_model, 0},
    [2][0] = {collide_vehicles, 1},
    [2][1] = {collide_vehicles, 0},
    [2][2] = {collide_vehicles, 0},
    [2][3] = {collide_pedestrian, 0},
    [2][4] = {collide_proximity, 1},
    [2][5] = {collide_pickup, 0},
    [2][6] = {projectile_hit_model, 0},
    [2][7] = {collide_map_model, 0},
    [2][9] = {collide_vehicles, 0},
    [2][10] = {collide_map_model, 0},
    [3][0] = {collide_pedestrian, 1},
    [3][1] = {collide_pedestrian, 1},
    [3][2] = {collide_pedestrian, 1},
    [3][6] = {projectile_hit_pedestrian, 1},
    [4][0] = {collide_proximity, 0},
    [4][1] = {collide_proximity, 0},
    [4][2] = {collide_proximity, 0},
    [5][0] = {collide_pickup, 1},
    [5][2] = {collide_pickup, 1},
    [6][0] = {projectile_hit_model, 1},
    [6][1] = {projectile_hit_model, 1},
    [6][2] = {projectile_hit_model, 1},
    [6][3] = {projectile_hit_pedestrian, 0},
    [6][7] = {projectile_hit_model, 1},
    [6][8] = {projectile_hit_model, 1},
    [6][9] = {projectile_hit_model, 1},
    [6][10] = {projectile_hit_model, 1},
    [7][0] = {collide_map_model, 1},
    [7][1] = {collide_map_model, 1},
    [7][2] = {collide_map_model, 1},
    [7][6] = {projectile_hit_model, 0},
    [7][9] = {collide_map_model, 1},
    [8][6] = {projectile_hit_model, 0},
    [9][0] = {collide_vehicles, 1},
    [9][1] = {collide_vehicles, 1},
    [9][2] = {collide_vehicles, 1},
    [9][6] = {projectile_hit_model, 0},
    [9][9] = {collide_vehicles, 1},
    [9][10] = {collide_map_model, 0},
    [10][0] = {collide_map_model, 1},
    [10][1] = {collide_map_model, 1},
    [10][2] = {collide_map_model, 1},
    [10][6] = {projectile_hit_model, 0},
    [10][9] = {collide_map_model, 1},
};

static CONTACT contacts[256];
static BLAST blasts[16];
static uint32 contact_count, blast_count;
static uint32 first, second;
uint32 impact_scale;

void reflect_motion(uint32 x, uint32 z, uint32 *vx, uint32 *vz)
{
    FUNCTION_MARKER(0x80023918u, "1.EXE");
    *vx = 0u - *vx;
    *vz = 0u - *vz;
    uint32 bearing = vector_bearing(x, z);
    uint32 delta = (bearing - vector_bearing((uint32)((sint32)*vx >> 8), (uint32)((sint32)*vz >> 8))) & 4095u;
    uint32 difference = delta >= 2049u ? 4096u - delta : delta;
    impact_scale = difference * 24u + 0x4000u;
    if (delta - 1025u >= 2047u)
    {
        uint32 index = (bearing + delta) & 4095u;
        uint32 magnitude = (uint32)((sint32)vector_length(*vx, *vz) >> 8);
        uint32 sine = (uint32)(game_sine[index] >> 4);
        uint32 cosine = (uint32)(game_cosine[index] >> 4);
        uint32 scale = impact_scale >> 8;
        *vx = 0u - (uint32)((sint32)(magnitude * sine) >> 8) * scale;
        *vz = 0u - (uint32)((sint32)(magnitude * cosine) >> 8) * scale;
    }
    *vx = 0u - *vx;
    *vz = 0u - *vz;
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
    first = 0;
    second = 1;
}

uint32 queue_actor_contact(ACTOR *actor, uint32 size, uint32 category, uint32 active, const uint32 *previous)
{
    FUNCTION_MARKER(0x80029970u, "1.EXE");
    if (contact_count >= 256)
        return contact_count << 2;
    if ((uint8)category >= 11)
        abort();
    uint32 index = contact_count++;
    retain_object_block(&actor->block);
    contacts[index] = (CONTACT){actor, {previous[0], previous[1], previous[2]}, (uint8)category, (uint8)active, (uint16)size};
    return index * 20u;
}

uint32 queue_blast(uint32 radius, const uint32 *position)
{
    FUNCTION_MARKER(0x80029A1Cu, "1.EXE");
    if (blast_count >= 16)
        return 0;
    blasts[blast_count++] = (BLAST){{position[0], position[1], position[2]}, radius};
    return blast_count;
}

static void resolve_pair(const CONTACT *left, const CONTACT *right)
{
    if (!left->active && !right->active)
        return;
    uint32 dx = left->actor->draw.position[0] - right->actor->draw.position[0];
    uint32 dz = left->actor->draw.position[2] - right->actor->draw.position[2];
    if ((sint32)dx < 0)
        dx = 0u - dx;
    if ((sint32)dz < 0)
        dz = 0u - dz;
    if ((sint32)dx >= 2048 || (sint32)dz >= 2048)
        return;
    const CONTACT_RULE *rule = &rules[left->category][right->category];
    if (rule->reverse)
        rule->resolve(right, left);
    else if (rule->resolve)
        rule->resolve(left, right);
}

uint32 process_collision_pair(void)
{
    FUNCTION_MARKER(0x8002DA84u, "1.EXE");
    if (contact_count < 2 || first == contact_count - 1)
        return 1;
    if (first >= contact_count || second >= contact_count)
        abort();
    resolve_pair(&contacts[first], &contacts[second]);
    if (++second == contact_count)
    {
        ++first;
        second = first + 1;
    }
    return first == contact_count - 1;
}

static void apply_blast(const CONTACT *contact, const BLAST *blast, uint32 distance)
{
    FUNCTION_MARKER(0x8002D7D4u, "1.EXE");
    ACTOR *actor = contact->actor;
    uint32 flags = game_random() & 0xBEFu;
    uint32 strength = blast->radius - distance;
    if ((sint32)strength < 0)
        strength = 0u - strength;
    if ((sint32)strength >= 9)
        strength = 8;
    uint32 angle = vector_bearing(actor->draw.position[0] - blast->position[0], actor->draw.position[2] - blast->position[2]) & 4095u;
    uint32 x = (uint32)((sint32)(strength * (uint32)game_sine[angle]) >> 8);
    uint32 z = (uint32)((sint32)(strength * (uint32)game_cosine[angle]) >> 8);
    uint32 impulse[3] = {x, 0, z};
    x = ((sint32)x < 0 ? 0u - x : x) >> 7;
    z = ((sint32)z < 0 ? 0u - z : z) >> 7;
    uint32 extent[3] = {x < 19 ? x : 18, 0, z < 19 ? z : 18};
    uint32 velocity[3] = {0};
    actor->methods->velocity(actor, velocity);
    if ((sint32)actor->methods->speed(actor) <= 1310719)
    {
        velocity[0] += impulse[0];
        velocity[2] += impulse[2];
    }
    if (contact->category == 2)
    {
        actor->methods->apply_velocity(actor, velocity);
        if (actor->vehicle_type - 8u >= 2u)
            sub_8002AF4C(actor->wheels, flags, extent);
    }
    else if (contact->category == 3 || contact->category == 10)
    {
        actor->trigger = 255;
        actor->methods->apply_velocity(actor, impulse);
    }
    else if (contact->category == 1)
        sub_8002B224(actor, 0, flags, velocity, extent, 0x8002DFF8u);
}

void resolve_actor_contacts(void)
{
    FUNCTION_MARKER(0x8002DC94u, "1.EXE");
    uint32 j = second;
    for (uint32 i = first; i + 1 < contact_count; ++i)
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
            const uint32 *position = contact->actor->draw.position;
            uint32 distance = vector_length(blast->position[0] - position[0], blast->position[2] - position[2]);
            if ((sint32)blast->radius < (sint32)distance)
                continue;
            uint32 dy = blast->position[1] - position[1];
            if ((sint32)dy < 0)
                dy = 0u - dy;
            if ((sint32)blast->radius >= (sint32)dy && (contact->category < 4 || contact->category == 10))
                apply_blast(contact, blast, distance);
        }
    }
    blast_count = 0;
    clear_actor_contacts();
    reset_contact_cursor();
    update_mission_targets();
}
