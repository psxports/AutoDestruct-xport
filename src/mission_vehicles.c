#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "time_trial.h"
#include "game_data.h"
#include "mission.h"
#include "player_state.h"
#include "actor_animation.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_trig.h"
#include "guidance.h"
#include "map_objects.h"
#include "road_network.h"
#include "scene_models.h"
#include "psx.h"

typedef struct
{
    WORLD_VECTOR pos;
    sint16 id, health, dir, armor;
    uint32 weapons;
    uint16 type, speed;
    sint16 team;
    uint8 behavior, reserved;
    sint16 route_count, target, prerequisite, release_id;
    uint8 marked, enabled, unused[2], role, visible, padding[2];
    sint16 events[4];
    uint32 extra;
    sint16 next_id, prev_id;
} VEHICLE_RECORD;

_Static_assert(sizeof(VEHICLE_RECORD) == 64 && offsetof(VEHICLE_RECORD, events) == 48, "mission vehicle");

static const ACTOR_METHODS mission_vehicle_methods;
static uint16 vehicle_speeds[20][4];

void load_vehicle_speeds(const uint8 *data, uint32 bytes)
{
    if (bytes < 0x390 + sizeof vehicle_speeds)
        abort();
    memcpy(vehicle_speeds, data + 0x390, sizeof vehicle_speeds);
}

uint32 reset_wheel_contacts(ACTOR *actor)
{
    FUNCTION_MARKER(0x8002B198, "1.EXE");
    uint32 height = actor->draw.pos.uy;
    for (int i = 3; i >= 0; --i)
    {
        WHEEL_CONTACT *wheel = &actor->wheels[i];
        wheel->height[0] = wheel->height[1] = wheel->height[2] = (sint16)height;
        wheel->travel = 0;
        wheel->surface = wheel->surface & 0xFFF00000 | 0x1FFF;
        wheel->impulse &= 0xF0000000;
    }
    actor->suspension.height = (sint16)height;
    actor->suspension.contacts = 0;
    actor->suspension.initial = 1;
    actor->suspension.prev = height;
    return height;
}

void pos_turret(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004ED64, "1.EXE");
    const SHORT_POINT offset = {
        {0, -185, -100, 0}
    };
    ACTOR_DRAW *turret = &actor->parts[0];
    transform_short_point(&actor->draw.rot, &actor->draw.pos, &offset, &turret->pos);
    make_yaw_rot(actor->ai.turret - actor->ai.yaw, &turret->rot);
    apply_loaded_rot(&turret->rot, &turret->rot);
}

void pos_rotors(ACTOR *actor, uint32 angle)
{
    FUNCTION_MARKER(0x8004E6A4, "1.EXE");
    uint32 difference = (uint16)actor->ai.yaw - angle & 0xFFF;
    if (difference > 0x800)
        difference |= 0xF000;
    uint32 distance = vector_len(actor->speed_x, actor->speed_z);
    actor->ai.pitch = (sint16)approach_angle(actor->ai.pitch, distance >> 6, 4);
    actor->ai.roll = (sint16)approach_angle(actor->ai.roll, -((sint16)difference) * 3, 4);
    make_scene_rot(actor->ai.pitch, actor->ai.yaw + 2048, actor->ai.roll, &actor->draw.rot);
    const SHORT_POINT rear =
                          {
                              {0, -240, -520, 0}
    },
                      front = {{60, -100, 780, 0}};
    ACTOR_DRAW *main = &actor->parts[0], *tail = &actor->parts[1];
    transform_short_point(&actor->draw.rot, &actor->draw.pos, &rear, &main->pos);
    actor->ai.rotor = (sint16)(actor->ai.rotor - 512);
    make_yaw_rot(actor->ai.rotor, &main->rot);
    apply_loaded_rot(&main->rot, &main->rot);
    transform_next_point(&front, &tail->pos);
    make_pitch_rot(actor->ai.rotor, &tail->rot);
    apply_loaded_rot(&tail->rot, &tail->rot);
}

static ACTOR *create_mission_vehicle(VEHICLE_RECORD *rec)
{
    uint16 type = rec->type == 1 ? 2 : rec->type;
    uint16 speed = rec->speed >= 4 ? 1 : rec->speed;
    if (type < 2 || type > 24 || !speed)
        abort();
    int flying = type == 8 || type == 9;
    ACTOR *actor = create_model_actor(type >= 22 ? 572 : flying ? 300 : type == 7 ? 364 : 328);
    actor->draw.depth_bias = 8;
    if (type >= 22)
    {
        static const uint16 walking_speeds[] = {0, 4000, 7000, 10000};
        anim_set_parts(actor, (type == 22 ? (rec->team ? 2 : 1) : type - 20 + (rec->team ? 2 : 0)), 8);
        actor->update = activate_mission_walker;
        place_mission_actor(actor, &rec->pos);
        actor->anim.state = 6;
        attach_actor_models(actor, 10);
        actor->ai.max_speed = walking_speeds[speed];
        actor->draw.pos.uy -= anim_height(actor->anim.state, actor->anim.time);
        anim_pose(actor, 0);
        rec->type = 22;
        return actor;
    }
    rec->type = type;
    uint16 model = vehicle_model(type);
    actor->draw.model = scene_model_id(model);
    actor->update = flying ? activate_mission_helicopter : type == 7 ? activate_mission_tank : activate_mission_car;
    place_mission_actor(actor, &rec->pos);
    actor->ai.max_speed = vehicle_speeds[type - 2][speed - 1];
    if (flying)
    {
        actor->draw.pos.uy -= 1200;
        actor->parts[0].model = scene_model_id(18);
        actor->parts[1].model = scene_model_id(19);
        actor->parts[0].depth_bias = actor->parts[1].depth_bias = 8;
        attach_actor_models(actor, 2);
        start_altitude_change(actor, 0 - terrain_height(&actor->draw.pos, NULL, NULL, NULL) - 1200);
        pos_rotors(actor, 0);
        actor->ai.flight_time = 0;
        return actor;
    }
    actor->draw.pos.uy -= col_shape(col_shape_id(actor->draw.model))->height >> 1;
    if (type == 7)
    {
        actor->parts[0].model = scene_model_id(20);
        actor->parts[0].depth_bias = 8;
        attach_actor_models(actor, 1);
        pos_turret(actor);
    }
    else
    {
        if (time_trial.active && time_trial.city == 4)
            actor->ai.max_speed = 0xFA00;
        actor->skid_voice = -1;
        actor->ai.model_state = model == 6 ? 255 : 0;
    }
    reset_wheel_contacts(actor);
    return actor;
}

static uint32 load_mission_vehicle(const uint8 *data, uint32 available)
{
    VEHICLE_RECORD rec;
    if (available < sizeof rec)
        abort();
    memcpy(&rec, data, sizeof rec);
    uint32 bytes = sizeof rec + 2 * ((uint32)rec.route_count + 1 & ~1u);
    if (rec.route_count < 0 || bytes > available)
        abort();
    ACTOR *actor = create_mission_vehicle(&rec);
    bind_mission_actor(rec.id, actor);
    actor->ai.behavior = rec.behavior;
    actor->vehicle_type = (uint8)rec.type;
    actor->next_id = rec.next_id;
    actor->prev_id = rec.prev_id;
    actor->mission_pending = 1;
    actor->blockers = 1;
    actor->mission_id = rec.id;
    if (rec.prev_id == -1)
    {
        if (rec.enabled)
            actor->blockers = 0;
        if (rec.visible)
            actor->flags |= 2;
        add_mission_target(actor);
    }
    if (rec.marked)
        actor->flags |= 8;
    actor->prerequisite = rec.prerequisite;
    actor->release_id = rec.release_id;
    actor->mission_role = rec.role;
    actor->ai.target = rec.target;
    actor->armor = (uint16)((rec.armor - 1u) << 8 | 255);
    actor->trigger = 2;
    actor->team = rec.team;
    actor->health = actor->ai.initial_health = rec.health;
    memcpy(actor->events, rec.events, sizeof actor->events);
    actor->ai.delay = 5;
    actor->ai.turn_sign = 1;
    actor->ai.mode = 8;
    actor->voice = -1;
    actor->ai.weapons = rec.weapons;
    actor->kind = rec.team ? 8 : 7;
    if (!rec.team && !scene_actors.mission_target)
        select_mission_target(actor);
    actor->ai.route_count = rec.route_count;
    actor->ai.route = rec.route_count ? (const sint16 *)(data + sizeof rec) : NULL;
    actor->methods = &mission_vehicle_methods;
    actor->ai.yaw = (sint16)((90 - rec.dir) * 4096 / 360 & 4095);
    actor->ai.prev = actor->draw.pos;
    actor->ai.origin = actor->draw.pos;
    make_scene_rot(0, actor->ai.yaw + 2048, 0, &actor->draw.rot);
    if (actor->ai.target == -1)
        actor->ai.target = 0;
    if (rec.prev_id == -1 && rec.type == 16)
        attach_trailer(actor, 167, 500, 450, actor->mission_id);
    if (scene_actors.mission_target == actor && demo_mode)
    {
        select_camera_target(actor);
        reset_follow_camera(actor);
    }
    return bytes;
}

static uint32 read_mission_word(uint8 **cursor, uint32 *remaining)
{
    FUNCTION_MARKER(0x8004F394, "1.EXE");
    uint32 val;
    if (*remaining < sizeof val)
        abort();
    memcpy(&val, *cursor, sizeof val);
    *cursor += sizeof val;
    *remaining -= sizeof val;
    return val;
}

void start_mission(void)
{
    FUNCTION_MARKER(0x8004F938, "1.EXE");
    mission_result = 0;
    mission_routes = (ROAD_NETWORK){0};
    messages.grp = 0;
    select_mission_target(NULL);
    reset_mission_state();
    uint32 remaining = mission_file_bytes;
    if (remaining < sizeof(MISSION_HEADER))
        abort();
    uint8 *cursor = mission_file;
    load_mission_header(cursor);
    cursor += sizeof(MISSION_HEADER);
    remaining -= sizeof(MISSION_HEADER);
    reset_contact_cursor();
    mission_tick_rate = 60;
    create_mission_registry(mission_data.max_id + 2, 1);
    clear_visible_targets();
    for (int i = 0; i < mission_data.rec_count; ++i)
    {
        uint32 kind = read_mission_word(&cursor, &remaining);
        uint32 bytes;
        switch (kind)
        {
            case 1:
                bytes = load_mission_player(cursor, remaining, 1);
                break;
            case 2:
                bytes = load_mission_pickup(cursor, remaining);
                break;
            case 3:
            case 7:
            case 9:
                bytes = load_mission_trigger(kind, cursor, remaining);
                break;
            case 4:
                bytes = bind_mission_message(cursor, remaining);
                break;
            case 5:
                bytes = load_mission_vehicle(cursor, remaining);
                break;
            case 6:
                bytes = bind_mission_list(cursor, remaining);
                break;
            case 8:
            {
                sint16 count = (sint16)read_mission_word(&cursor, &remaining);
                bytes = bind_mission_routes(cursor, remaining, count);
                break;
            }
            default:
                continue;
        }
        if (bytes > remaining)
            abort();
        cursor += bytes;
        remaining -= bytes;
    }
    if (!mission_targets.player)
        load_mission_player(cursor, remaining, 0);
    mission_seconds = 0;
    for (int i = 0; i < 4; ++i)
    {
        mission_gates[i] = 1;
    }
    create_mission_timer();
}

static uint32 mission_vehicle_speed(ACTOR *actor)
{
    FUNCTION_MARKER(0x800452B8, "1.EXE");
    return vector_len(actor->speed_x, actor->speed_z) << 8;
}

static void mission_vehicle_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x800452E8, "1.EXE");
    motion->ux = actor->speed_x << 8;
    motion->uy = 0;
    motion->uz = actor->speed_z << 8;
}

static uint32 mission_vehicle_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x8004530C, "1.EXE");
    return ((sint16)vector_bearing(actor->speed_x, actor->speed_z));
}

static void mission_vehicle_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80045340, "1.EXE");
    if (actor->vehicle_type == 8 || actor->vehicle_type == 9)
        angles->x = angles->z = actor->ai.pitch;
    else if (actor->vehicle_type == 22)
        angles->x = angles->z = 0;
    else
    {
        const COLLISION_SHAPE *shape = col_shape(col_shape_id(actor->draw.model));
        const WHEEL_CONTACT *wheels = actor->wheels;
        sint32 roll = wheels[2].height[2] + wheels[1].height[2] - wheels[3].height[2] - wheels[0].height[2];
        angles->x = (uint16)vector_bearing((wheels[3].height[2] + wheels[2].height[2] - wheels[0].height[2] - wheels[1].height[2]) >> 1, shape->len);
        angles->z = (uint16)vector_bearing(roll >> 1, shape->width);
    }
    angles->y = (uint16)((actor->vehicle_type == 7 ? actor->ai.turret : actor->ai.yaw) + 2048);
}

static void apply_mission_vel(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x8004549C, "1.EXE");
    actor->speed_x = motion->x >> 8;
    actor->speed_z = motion->z >> 8;
}

static void mission_vehicle_impact(ACTOR *actor, uint32 event, const WORLD_VECTOR *pos)
{
    FUNCTION_MARKER(0x800454C0, "1.EXE");
    actor->ai.skid_material = (uint16)event;
    actor->ai.skid_ticks = (sint16)event == 51 ? (sint8)mission_tick_rate : -128;
}

static void mission_vehicle_reverse(ACTOR *actor)
{
    FUNCTION_MARKER(0x800454F8, "1.EXE");
    actor->ai.timer = 120;
    actor->ai.turn_sign = (sint8)-actor->ai.turn_sign;
}

static void ignore_launch(ACTOR *actor, uint32 amount, uint32 duration)
{
}

static const ACTOR_METHODS mission_vehicle_methods = {.speed = mission_vehicle_speed, .vel = mission_vehicle_vel, .heading = mission_vehicle_heading, .inclination = actor_stationary, .orientation = mission_vehicle_orientation, .apply_vel = apply_mission_vel, .impact = mission_vehicle_impact, .launch_impulse = ignore_launch, .launch_torque = ignore_launch, .reverse = mission_vehicle_reverse};
