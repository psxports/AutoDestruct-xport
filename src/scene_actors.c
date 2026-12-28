#include <stddef.h>
#include <stdlib.h>

#include "time_trial.h"
#include "scene_actors.h"
#include "ambient_spawn.h"
#include "road_network.h"
#include "map_window.h"
#include "scene_models.h"
#include "psx.h"

SCENE_ACTORS scene_actors;

static void clear_actor_queue(ACTOR_QUEUE *queue)
{
    while (queue->count)
    {
        ACTOR *actor = queue->items[--queue->count].actor;
        release_object_block(&actor->block);
    }
}

void select_lit_actor(ACTOR_ENTRY entry)
{
    if (entry.actor)
        retain_object_block(&entry.actor->block);
    if (scene_actors.lit.actor)
        release_object_block(&scene_actors.lit.actor->block);
    scene_actors.lit = entry;
}

static void replace_actor_reference(ACTOR **slot, ACTOR *actor)
{
    if (actor)
        retain_object_block(&actor->block);
    if (*slot)
        release_object_block(&(*slot)->block);
    *slot = actor;
}

void select_camera_target(ACTOR *actor)
{
    replace_actor_reference(&scene_actors.camera_target, actor);
}

void select_mission_target(ACTOR *actor)
{
    replace_actor_reference(&scene_actors.mission_target, actor);
}

void clear_actor_references(void)
{
    scene_actors.locked_target = NULL;
    select_camera_target(NULL);
    select_mission_target(NULL);
    clear_actor_draws();
    reset_actor_list();
    select_lit_actor((ACTOR_ENTRY){0});
}

void release_scene_actors(void)
{
    clear_actor_references();
    release_traffic_links();
    free(scene_actors.models.items);
    free(scene_actors.sprs.items);
    free(scene_actors.targets[0].items);
    free(scene_actors.targets[1].items);
    scene_actors = (SCENE_ACTORS){0};
}

void reset_actor_list(void)
{
    FUNCTION_MARKER(0x800228DC, "1.EXE");
    clear_lane_references();
    scene_actors.head = scene_actors.tail = NULL;
    scene_actors.writing = 0;
    clear_actor_queue(&scene_actors.targets[0]);
    clear_actor_queue(&scene_actors.targets[1]);
}

void clear_actor_draws(void)
{
    FUNCTION_MARKER(0x8001F850, "1.EXE");
    clear_actor_queue(&scene_actors.models);
    clear_actor_queue(&scene_actors.sprs);
}

static ACTOR *append_actor(uint32 size, ACTOR *owner, uint8 flags)
{
    static uint32 generation;
    ACTOR *actor = (ACTOR *)allocate_object_block(size, sizeof(ACTOR));
    if (!actor)
        abort();
    actor->render_id = ++generation;
    actor->flags = flags;
    if (owner)
    {
        actor->owner = owner;
        ++owner->links;
        actor->links = 128;
    }
    if (scene_actors.tail)
        scene_actors.tail->next = actor;
    else
        scene_actors.head = actor;
    scene_actors.tail = actor;
    return actor;
}

const ACTOR_QUEUE *visible_targets(void)
{
    return &scene_actors.targets[1 - scene_actors.writing];
}

void clear_visible_targets(void)
{
    clear_actor_queue(&scene_actors.targets[1 - scene_actors.writing]);
}

static void queue_actor_entry(ACTOR_QUEUE *queue, ACTOR *actor, ACTOR_DRAW *draw)
{
    if (queue->count == queue->capacity)
    {
        if (queue->capacity >= 0x8000000)
            abort();
        uint32 capacity = queue->capacity ? 2 * queue->capacity : 128;
        ACTOR_ENTRY *items = realloc(queue->items, capacity * sizeof(*items));
        if (!items)
            abort();
        queue->items = items;
        queue->capacity = capacity;
    }
    // drawing and targeting may outlive the logical heap allocation
    retain_object_block(&actor->block);
    queue->items[queue->count++] = (ACTOR_ENTRY){actor, draw};
}

static void collect_actor_draws(ACTOR *actor)
{
    queue_actor_entry(actor->flags & 4u ? &scene_actors.sprs : &scene_actors.models, actor, &actor->draw);
    if (actor->flags & 8)
        queue_actor_entry(&scene_actors.targets[scene_actors.writing], actor, &actor->draw);
    if (actor->flags & 128)
    {
        if (actor->model_count > 10)
            abort();
        for (uint32 i = 0; i < actor->model_count; ++i)
        {
            queue_actor_entry(&scene_actors.models, actor, &actor->parts[i]);
        }
        for (uint32 i = 0; i < actor->spr_count; ++i)
        {
            queue_actor_entry(&scene_actors.sprs, actor, &actor->sprs[i]);
        }
    }
}

static uint8 object_visibility(const ACTOR *object)
{
    uint32 x = (object->draw.pos.x >> 12) - map_window.x;
    uint32 z = (object->draw.pos.z >> 12) - map_window.z;
    return x >= 14 || z >= 14 ? 0 : (uint8)(cell_visibility[z * 14 + x] + 1);
}

void update_scene_actors(uint32 mode)
{
    FUNCTION_MARKER(0x80022A68, "1.EXE");
    ACTOR *prev = NULL;
    clear_actor_queue(&scene_actors.targets[scene_actors.writing]);
    if (time_trial.active == 0 && (mode & 3) == 0)
        update_traffic_spawns();
    ACTOR *object = scene_actors.head;
    while (object)
    {
        if (object->flags & 1)
        {
            object->visibility = object_visibility(object);
            if (object->visibility >= (object->flags & 0x70u) >> 4 && (!(object->links & 128) || object->owner->flags & 1))
            {
                if (mode & 3)
                    object->visibility = mode & 1 ? object_visibility(object) : 5;
                if (!(mode & 1))
                    object->update(object);
                if (object->flags & 2 && object->visibility >= 4)
                    collect_actor_draws(object);
                if (object->flags & 1)
                    goto retain_object;
            }
            else
            {
                deactivate_actor(object);
                object->update(object);
            }
        }
        if (!(object->links & 127))
        {
            ACTOR *next = object->next;
            if (prev)
                prev->next = next;
            else
                scene_actors.head = next;
            if (scene_actors.tail == object)
                scene_actors.tail = prev;
            if (object->traffic.spawned)
                forget_traffic_vehicle(object);
            defer_object_free(&object->block);
            object = next;
            continue;
        }
    retain_object:
        prev = object;
        object = object->next;
    }
    scene_actors.writing = 1 - scene_actors.writing;
}

ACTOR *create_model_actor(uint32 size)
{
    FUNCTION_MARKER(0x800226E4, "1.EXE");
    return append_actor(size, NULL, 1);
}

ACTOR *create_child_model(uint32 size, ACTOR *owner)
{
    FUNCTION_MARKER(0x80022744, "1.EXE");
    XASSERT(owner);
    return append_actor(size, owner, 1);
}

ACTOR *create_spr_actor(uint32 size)
{
    FUNCTION_MARKER(0x800227C4, "1.EXE");
    return append_actor(size, NULL, 5);
}

ACTOR *create_child_spr(uint32 size, ACTOR *owner)
{
    FUNCTION_MARKER(0x80022820, "1.EXE");
    XASSERT(owner);
    return append_actor(size, owner, 5);
}

uint32 deactivate_actor(ACTOR *actor)
{
    FUNCTION_MARKER(0x8002289C, "1.EXE");
    if (actor->links & 128)
    {
        actor->links &= 127;
        --actor->owner->links;
    }
    actor->flags &= 0xFC;
    return actor->flags;
}

void attach_actor_models(ACTOR *actor, uint32 count)
{
    FUNCTION_MARKER(0x80022908, "1.EXE");
    if (count > 10)
        abort();
    actor->model_count = (uint8)count;
    actor->spr_count = 0;
    actor->flags |= 128;
    for (uint32 i = 0; i < count; ++i)
    {
        actor->parts[i].camera_aligned = 0;
    }
}

static void attach_actor_sprs(ACTOR *actor, ACTOR_DRAW *sprs, uint32 count)
{
    FUNCTION_MARKER(0x8002298C, "1.EXE");
    actor->sprs = sprs;
    actor->spr_count = count & 15;
    actor->model_count = 0;
    actor->flags |= 128;
}

static void attach_actor_draws(ACTOR *actor, uint32 models, ACTOR_DRAW *sprs, uint32 count)
{
    FUNCTION_MARKER(0x800229D4, "1.EXE");
    attach_actor_models(actor, models);
    actor->sprs = sprs;
    actor->spr_count = count & 15;
}

static void update_target_marker(ACTOR *marker)
{
    FUNCTION_MARKER(0x8006E3A4, "1.EXE");
    ACTOR *owner = marker->owner;
    marker->draw.pos = owner->draw.pos;
    uint32 kind = owner->kind & 127;
    uint32 active = kind == 11 || kind == 12 || kind == 14;
    if (kind == 0 || kind == 8)
        active = owner->health != 0;
    if (!active || (owner->flags & 10u) != 10)
        deactivate_actor(marker);
    if (!(owner->flags & marker->flags & 1u))
        owner->kind &= 127;
}

void attach_target_marker(ACTOR *owner)
{
    FUNCTION_MARKER(0x8006E2B8, "1.EXE");
    ACTOR *marker = create_child_model(56, owner);
    marker->draw.pos = owner->draw.pos;
    uint32 kind = owner->kind & 127;
    marker->draw.model = scene_model_id((kind == 11 || kind == 12 || kind == 14 ? 213 : 176));
    owner->kind |= 128;
    set_identity_rot(&marker->draw.rot);
    marker->draw.camera_aligned = 1;
    marker->update = update_target_marker;
    marker->flags |= 0x42;
}

uint32 actor_stationary(ACTOR *actor)
{
    FUNCTION_MARKER(0x80029968, "1.EXE");
    return 0;
}

void idle_actor(ACTOR *actor)
{
    actor_stationary(actor);
}

_Static_assert(offsetof(ACTOR, block) == 0, "actor allocation header");
