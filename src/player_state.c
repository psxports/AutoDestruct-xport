#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "game_data.h"
#include "player_state.h"
#include "mission.h"
#include "scene_models.h"
#include "collision_shapes.h"
#include "weapons.h"
#include "psx.h"

typedef struct
{
    WORLD_VECTOR pos;
    sint16 id, health, dir;
    uint16 armor;
    uint8 reserved[64];
    sint16 vehicle, engine, fuel;
    uint8 enabled, unused;
    sint16 events[4];
    uint32 credits;
} PLAYER_RECORD;

_Static_assert(sizeof(PLAYER_RECORD) == 104 && offsetof(PLAYER_RECORD, events) == 92, "player record");

PLAYER_STATE player_state = {.cols = 1};
static PLAYER_RECORD saved_player = {
    .health = 2048,
    .armor = 511,
    .vehicle = 1,
    .engine = 1,
    .fuel = 100,
    .enabled = 1,
    .events = {-1, -1, -1, -1}
};

void reset_player_rec(void)
{
    FUNCTION_MARKER(0x8004F3D4, "1.EXE");
    saved_player = (PLAYER_RECORD){
        .health = 2048, .armor = 511, .vehicle = 1, .engine = 1, .fuel = 100, .enabled = 1, .events = {-1, -1, -1, -1}
    };
}

void capture_player_rec(void)
{
    FUNCTION_MARKER(0x80044E68, "1.EXE");
    ACTOR *actor = mission_targets.player;
    saved_player.pos = actor->draw.pos;
    saved_player.id = 0;
    saved_player.enabled = 1;
    sint32 angle = ((sint32)(actor->vehicle.heading * 652) >> 16) * 360;
    if (angle < 0)
        angle = (uint32)angle + 4095;
    saved_player.dir = (sint16)(-(angle >> 12) - 90);
    saved_player.fuel = (sint16)player_state.fuel;
    saved_player.armor = player_armor;
    saved_player.health = (sint16)player_state.health;
    saved_player.credits = player_credits;
    for (uint32 i = 0; i < 4; ++i)
    {
        saved_player.events[i] = -1;
    }
}

uint16 vehicle_model(uint32 type)
{
    static const uint16 models[25] = {0, 13, 162, 8, 160, 161, 163, 4, 3, 2, 15, 164, 6, 7, 1, 5, 166, 9, 10, 11, 12, 165, 0, 0, 0};
    if (type >= 25)
        abort();
    return models[type];
}

static uint32 player_heading(sint16 dir)
{
    uint32 angle = (-dir - 90u) << 12;
    sint32 val = ((sint32)(((uint32)(((sint64)(sint32)angle * -1240768329) >> 32)) + angle) >> 8) - ((sint32)angle >> 31);
    val = (val & 4095u) << 16;
    return ((sint32)(((sint64)val * 0x0C907DA5) >> 32) >> 5) - (val >> 31);
}

uint32 load_mission_player(void *rec, uint32 available, int clear_credits)
{
    FUNCTION_MARKER(0x8004F47C, "1.EXE");
    ACTOR *actor = create_model_actor(648);
    actor->draw.depth_bias = 8;
    select_camera_target(actor);
    set_mission_player(actor);
    PLAYER_RECORD player;
    if (rec)
    {
        if (available < sizeof player)
            abort();
        memcpy(&player, rec, sizeof player);
        if (clear_credits)
            ((PLAYER_RECORD *)rec)->credits = 0;
    }
    else
        player = saved_player;
    sint16 type = player.vehicle;
    if (!type || type >= 7 && type <= 9 || type == 22)
        type = saved_player.vehicle;
    if (type == 1)
        actor->vehicle.flags = 0x04000000;
    actor->draw.model = scene_model_id(type >= 1 && type <= 24 ? vehicle_model(type) : 13);
    actor->kind = 1;
    actor->flags |= 10;
    place_mission_actor(actor, &player.pos);
    sint16 height = col_shape(col_shape_id(actor->draw.model))->height;
    actor->draw.pos.uy -= height >> 1;
    actor->vehicle.heading = player_heading(player.dir);
    memcpy(actor->events, player.events, sizeof actor->events);
    actor->mission_pending = 1;
    actor->mission_id = player.id;
    player_state.fuel += player.fuel;
    if ((sint32)player_state.fuel > 100)
        player_state.fuel = 100;
    player_armor = rec && player.armor ? (uint16)((player.armor - 1u) << 8 | 255) : saved_player.armor;
    player_state.health = saved_player.health;
    if (!player.engine)
        player.engine = saved_player.engine;
    actor->team = 0;
    saved_player.engine = player.engine;
    saved_player.vehicle = type;
    bind_mission_actor(player.id, actor);
    add_mission_target(actor);
    set_vehicle_health(((sint16)player_state.health));
    equip_armor(((sint16)player_armor));
    equip_engine(((sint16)(player.engine - 1)));
    initialize_player_vehicle(actor);
    if (!demo_mode)
        attach_reticles(actor);
    if (type == 16)
        attach_trailer(actor, 167, 500, 450, 0);
    equipped_engine();
    capture_player_rec();
    reset_follow_camera(actor);
    return rec ? sizeof player : 0;
}

void restore_player_scene(void)
{
    FUNCTION_MARKER(0x800510E0, "1.EXE");
    create_mission_registry(1, 0);
    reset_mission_state();
    load_mission_player(NULL, 0, 0);
}
