#include <stdlib.h>
#include <string.h>

#include "ambient_spawn.h"
#include "actor_contacts.h"
#include "collision_shapes.h"
#include "game_random.h"
#include "game_time.h"
#include "game_trig.h"
#include "map_objects.h"
#include "mission.h"
#include "road_network.h"
#include "scene_models.h"
#include "sound_voices.h"
#include "sprite_effects.h"
#include "segment_collision.h"
#include "psx.h"

static void update_traffic_vehicle(ACTOR *actor);

static uint32 traffic_speed(ACTOR *actor)
{
    FUNCTION_MARKER(0x80055F98, "1.EXE");
    return (uint32)actor->traffic.speed << 8;
}

static void traffic_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80055FA4, "1.EXE");
    uint32 angle = actor->traffic.heading & 4095;
    sint32 speed = abs(actor->traffic.speed);
    motion->ux = (sint32)(speed * (uint32)game_sine[angle]) >> 4;
    motion->uy = 0;
    motion->uz = (sint32)(speed * (uint32)game_cosine[angle]) >> 4;
}

static uint32 traffic_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x80056010, "1.EXE");
    return ((sint16)(actor->traffic.heading + 2048));
}

static void traffic_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80056028, "1.EXE");
    *angles = (MODEL_ANGLES){0, (uint16)actor->traffic.heading, 0};
}

static const ACTOR_METHODS traffic_methods = {.speed = traffic_speed, .vel = traffic_vel, .heading = traffic_heading, .inclination = actor_stationary, .orientation = traffic_orientation};

static uint32 road_heading(uint32 from, uint32 to)
{
    return vector_bearing((to & 1023) - (from & 1023), (to >> 10 & 1023) - (from >> 10 & 1023)) & 4095;
}

static void lane_target(ACTOR *actor, uint32 tile, sint32 forward, uint32 lateral)
{
    uint32 angle = actor->traffic.dir & 4095;
    uint32 s = game_sine[angle], c = game_cosine[angle];
    lateral *= mission_data.lane_sign;
    actor->traffic.x = ((tile & 1023) << 9) + ((sint32)(forward * s + lateral * c) >> 12);
    actor->traffic.z = ((tile >> 10 & 1023) << 9) + ((sint32)(forward * c - lateral * s) >> 12);
}

static void approach_intersection(ACTOR *actor, uint32 node)
{
    FUNCTION_MARKER(0x8005603C, "1.EXE");
    lane_target(actor, road_node(node)->pos, -900, 500);
}

static void leave_intersection(ACTOR *actor, uint32 from, uint32 to)
{
    FUNCTION_MARKER(0x8005612C, "1.EXE");
    uint32 tile = road_node(from)->pos;
    actor->traffic.dir = (uint16)road_heading(tile, road_node(to)->pos);
    lane_target(actor, tile, 900, 500);
}

static uint32 traffic_distance(const ACTOR *actor)
{
    return vector_len(actor->traffic.x - actor->draw.pos.ux, actor->traffic.z - actor->draw.pos.uz);
}

static void finish_traffic_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80056288, "1.EXE");
    if ((sint32)actor->traffic.remaining > 0)
        --actor->traffic.remaining;
    if (actor->traffic.remaining)
        return;
    actor->traffic.remaining = 0xFFFFFFFF;
    if (actor->traffic.state == 7)
    {
        actor->ai.timer = 4;
        actor->update = retire_mission_vehicle;
        if (actor->visibility >= 4)
            start_blast_wave(actor);
    }
    else
    {
        --traffic_scan.active;
        if (actor->visibility >= 4)
            start_blast_wave(actor);
        deactivate_actor(actor);
    }
    if (scene_actors.mission_target == actor)
        select_mission_target(NULL);
}

void retire_traffic_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80056364, "1.EXE");
    release_traffic_lanes(actor);
    actor->traffic.remaining = 4;
    actor->update = finish_traffic_vehicle;
    actor->flags &= 0xF5;
}

static sint32 traffic_delta(uint32 val)
{
    val &= 4095;
    return val >= 2049 ? (sint32)val - 4096 : (sint32)val;
}

static sint32 traffic_step(uint32 numerator)
{
    XASSERT(simulation_rate > 0);
    if (!simulation_rate)
        abort();
    return (sint32)numerator / (sint32)simulation_rate;
}

static void align_traffic_vehicle(ACTOR *actor, const COLLISION_SHAPE *model, uint16 old_heading)
{
    WORLD_VECTOR *pos = &actor->draw.pos;
    uint32 vertical = model->height >> 1;
    pos->uy -= vertical;
    uint32 ground = 0 - terrain_height(pos, NULL, NULL, NULL);
    uint32 delta = ground - pos->uy;
    if (((sint32)delta < 0 ? 0 - delta : delta) < 512)
        pos->uy = ground - vertical;
    else
        pos->uy += vertical;
    sint32 len = model->len >> 1;
    SHORT_POINT offset = {.z = (sint16)-len};
    WORLD_VECTOR point;
    camera_rotate_offset(&actor->draw.rot, &offset, &point);
    point.ux += pos->ux;
    point.uy += ground - vertical;
    point.uz += pos->uz;
    uint32 front = 0 - terrain_height(&point, NULL, NULL, NULL);
    if (front)
    {
        sint16 pitch = (sint16)vector_bearing(front - ground, len);
        if (abs(pitch) >= 513)
            pitch = pitch < 0 ? -512 : 512;
        make_scene_rot(pitch, old_heading + 2048, (actor->traffic.heading - (sint16)old_heading) >> 1, &actor->draw.rot);
    }
}

static void drive_traffic_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x800563AC, "1.EXE");
    TRAFFIC_VEHICLE *car = &actor->traffic;
    WORLD_VECTOR prev;
    WORLD_VECTOR *pos = &actor->draw.pos;
    prev = *pos;
    sint32 target = (car->flags & 1) ? 0 : -5120;
    if (car->speed >> 8 != target >> 8)
    {
        sint32 step = traffic_step((car->speed >= target ? 6720 : 11520) * frame_ticks);
        car->speed = (sint16)(car->speed + (car->speed >= target ? -step : step));
    }
    const COLLISION_SHAPE *model = col_shape(col_shape_id(actor->draw.model));
    if (car->speed < 255)
    {
        uint16 old_heading = car->heading;
        sint32 delta = traffic_delta(car->dir - old_heading);
        uint32 scale = abs(delta) < 1025 ? 7680 : 10240;
        sint32 step = traffic_step(60 * ((scale * (frame_ticks << 8)) >> 16));
        uint32 angle = vector_bearing(car->x - pos->ux, car->z - pos->uz);
        uint32 turn = angle - old_heading;
        if (!(car->flags & 128))
            turn = (angle - car->dir & 4095) + (turn & 4095);
        delta = traffic_delta(turn);
        car->heading = (sint16)(old_heading + ((sint16)step >= abs(delta) ? delta : (delta < 0 ? -step : step)));
        if (abs(delta) >= 257 && car->flags & 128)
            car->speed = 0;
        uint32 movement = traffic_step(60 * (car->speed >> 8) * frame_ticks);
        car->remaining += movement;
        angle = car->heading & 4095;
        pos->ux -= (sint32)(game_sine[angle] * movement) >> 12;
        pos->uz -= (sint32)(game_cosine[angle] * movement) >> 12;
        align_traffic_vehicle(actor, model, old_heading);
    }
    if (actor->visibility < 4)
    {
        sound_stop_loop(&actor->voice);
        return;
    }
    queue_actor_contact(actor, model->height, 1, car->flags || car->ahead, &prev);
    if (car->siren)
        sound_start_loop(actor, &actor->voice, 1000, 42);
    else
        sound_start_loop(actor, &actor->voice, (game_random() & 65535) % 1000 + 3596, 11);
}

static void check_traffic_spacing(ACTOR *actor)
{
    TRAFFIC_VEHICLE *car = &actor->traffic;
    ACTOR *other = car->ahead;
    if (!other || !(other->flags & 2))
    {
        car->ahead = NULL;
        return;
    }
    uint32 dx = other->draw.pos.ux - actor->draw.pos.ux;
    uint32 dz = other->draw.pos.uz - actor->draw.pos.uz;
    sint32 x = ((sint32)dx < 0 ? 0 - dx : dx);
    sint32 z = ((sint32)dz < 0 ? 0 - dz : dz);
    sint32 len = col_shape(col_shape_id(other->draw.model))->len;
    len += col_shape(col_shape_id(actor->draw.model))->len;
    if ((len >> 1) + 500 >= (x < z ? z : x))
    {
        sint32 difference = traffic_delta(other->traffic.heading - car->heading);
        sint32 bearing = traffic_delta(vector_bearing(dx, dz) - car->heading);
        if (abs(difference) < 1024 && abs(bearing) < 1024)
            car->flags |= 1;
        car->horn = (sint16)(game_random() % 80);
    }
}

static void update_traffic_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80056AA8, "1.EXE");
    static const uint8 next_state[] = {0, 4, 5, 3, 4, 5, 3, 7, 8, 9};
    TRAFFIC_VEHICLE *car = &actor->traffic;
    car->flags &= 128;
    switch (car->state)
    {
        case 3:
        {
            leave_intersection(actor, car->nodes[0], car->nodes[1]);
            car->remaining = traffic_distance(actor);
            ACTOR **lane = traffic_lane(car->nodes[0], car->lane);
            if (*lane == actor)
                *lane = NULL;
            car->state = 2;
            break;
        }
        case 4:
        {
            ROAD_NODE *node = road_node(car->nodes[0]);
            if (node->flags & 0x300 && (node->flags & 15) >= 3)
                car->flags |= 1;
            else
            {
                car->lane = car->next_lane;
                car->next_lane = (uint8)find_road_lane(car->nodes[0], car->nodes[1]);
                ACTOR **lane = traffic_lane(car->nodes[1], car->next_lane);
                car->ahead = *lane == actor ? NULL : *lane;
                *lane = actor;
                node->flags |= 0x100;
                car->remaining = traffic_distance(actor);
                car->state = 6;
                car->flags = 0;
            }
            break;
        }
        case 5:
        {
            approach_intersection(actor, car->nodes[1]);
            road_node(car->nodes[0])->flags &= ~0x100;
            uint16 prev = car->nodes[0];
            car->nodes[0] = car->nodes[1];
            car->nodes[1] = (uint16)choose_traffic_turn(car->nodes[0], prev);
            car->remaining = traffic_distance(actor) - 1000;
            car->state = 1;
            break;
        }
        case 7:
        case 8:
            if (actor->visibility >= 4)
            {
                car->remaining -= frame_ticks;
                uint32 height = col_shape(col_shape_id(actor->draw.model))->height;
                queue_actor_contact(actor, height, 1, 1, &actor->draw.pos);
            }
            if (!actor->visibility || (sint32)car->remaining <= 0)
                retire_traffic_vehicle(actor);
            return;
    }
    check_traffic_spacing(actor);
    drive_traffic_vehicle(actor);
    if ((sint32)car->remaining < 49)
    {
        if (car->state >= sizeof next_state)
            abort();
        car->flags &= 127;
        car->state = next_state[car->state];
    }
    if (car->flags & 1 && car->horn && !--car->horn)
    {
        sound_play(60, game_random() & 127 | 1024, 0, &actor->draw.pos);
        car->horn = (sint16)(game_random() % 80);
    }
    if (!actor->visibility)
        retire_traffic_vehicle(actor);
}

sint32 spawn_traffic_vehicle(uint32 node, uint32 model_idx)
{
    FUNCTION_MARKER(0x800570DC, "1.EXE");
    const ROAD_NODE *src = road_node(node);
    if (src->flags & 0x100)
        return -1;
    sint32 next = random_road_neighbor(node);
    if (next < 0)
        return -1;
    const ROAD_NODE *dst = road_node(next);
    ACTOR **lane = traffic_lane(next, find_road_lane(node, next));
    if (*lane)
        return -1;
    ACTOR *actor = create_model_actor(96);
    TRAFFIC_VEHICLE *car = &actor->traffic;
    car->spawned = 1;
    actor->draw.depth_bias = 8;
    actor->update = update_traffic_vehicle;
    actor->flags |= 10;
    actor->kind = 2;
    actor->methods = &traffic_methods;
    actor->draw.model = scene_model_id(model_idx);
    car->dir = (uint16)road_heading(src->pos, dst->pos);
    car->heading = car->dir;
    lane_target(actor, src->pos, 952, 608);
    WORLD_VECTOR *pos = &actor->draw.pos;
    pos->ux = car->x;
    pos->uy = 0 - (src->pos >> 12 & 0xFF00);
    pos->uz = car->z;
    uint32 ground = terrain_height(pos, NULL, NULL, NULL);
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(actor->draw.model));
    pos->uy = 0 - ground - (shape->height >> 1);
    approach_intersection(actor, next);
    *lane = actor;
    car->nodes[0] = (uint16)next;
    car->nodes[1] = (uint16)choose_traffic_turn(next, node);
    car->next_lane = (uint8)find_road_lane(next, car->nodes[1]);
    car->state = 1;
    make_scene_rot(0, car->heading + 2048, 0, &actor->draw.rot);
    car->remaining = traffic_distance(actor) - 1000;
    actor->trigger = 1;
    actor->voice = -1;
    actor->health = 256;
    if (model_idx == 6 && game_random() & 3)
        car->siren = 1;
    return 0;
}

void reset_traffic(void)
{
    FUNCTION_MARKER(0x800574F4, "1.EXE");
    traffic_scan.active = 0;
    ambient_spawn_count = 0;
    traffic_scan.count = 0;
    select_mission_target(NULL);
    reset_traffic_links();
}

void resume_traffic(ACTOR *actor, uint16 kind, sint16 heading)
{
    FUNCTION_MARKER(0x8005780C, "1.EXE");
    TRAFFIC_VEHICLE *car = &actor->traffic;
    actor->update = update_traffic_vehicle;
    actor->methods = &traffic_methods;
    actor->trigger = kind;
    car->heading = heading;
    car->speed = 0;
    car->remaining = traffic_distance(actor);
    car->flags |= 128;
    WORLD_VECTOR target = {car->x, actor->draw.pos.uy, car->z};
    if (car->state != 7)
    {
        if ((uint16)seg_clear_path(&actor->draw.pos, &target, 0) && (sint16)actor->health > 0)
            return;
        release_traffic_lanes(actor);
        car->state = 8;
    }
    car->remaining = (game_random() % 30 + 30) * simulation_rate;
}

void release_traffic_lanes(ACTOR *actor)
{
    FUNCTION_MARKER(0x8005792C, "1.EXE");
    TRAFFIC_VEHICLE *car = &actor->traffic;
    if (car->state == 7)
        return;
    sound_stop_loop(&actor->voice);
    for (int i = 0; i < 2; ++i)
    {
        uint32 node = car->nodes[i];
        sint32 idx = find_vehicle_lane(node, actor);
        if (idx >= 0)
            *traffic_lane(node, idx) = NULL;
    }
    if (car->state >= 1 && car->state <= 6)
        road_node(car->nodes[0])->flags &= ~0x100;
    car->remaining = 0;
}
