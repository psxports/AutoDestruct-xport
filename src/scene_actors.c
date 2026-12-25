#include "scene_actors.h"
#include "ambient_spawn.h"
#include "map_window.h"
#include "scene_models.h"
#include "psx.h"
#include <stdlib.h>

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
    free(scene_actors.models.items);
    free(scene_actors.sprites.items);
    free(scene_actors.targets[0].items);
    free(scene_actors.targets[1].items);
    scene_actors = (SCENE_ACTORS){0};
}

void reset_actor_list(void)
{
    FUNCTION_MARKER(0x800228DCu, "1.EXE");
    scene_actors.first = scene_actors.last = NULL;
    scene_actors.writing = 0;
    clear_actor_queue(&scene_actors.targets[0]);
    clear_actor_queue(&scene_actors.targets[1]);
}

void clear_actor_draws(void)
{
    FUNCTION_MARKER(0x8001F850u, "1.EXE");
    clear_actor_queue(&scene_actors.models);
    clear_actor_queue(&scene_actors.sprites);
}

static ACTOR *append_actor(uint32 size, ACTOR *owner, uint8 flags)
{
    ACTOR *actor = (ACTOR *)allocate_object_block(size, sizeof(ACTOR));
    if (!actor)
        abort();
    actor->flags = flags;
    if (owner)
    {
        actor->owner = owner;
        ++owner->links;
        actor->links = 128;
    }
    if (scene_actors.last)
        scene_actors.last->next = actor;
    else
        scene_actors.first = actor;
    scene_actors.last = actor;
    return actor;
}

const ACTOR_QUEUE *visible_targets(void)
{
    return &scene_actors.targets[1u - scene_actors.writing];
}

void clear_visible_targets(void)
{
    clear_actor_queue(&scene_actors.targets[1u - scene_actors.writing]);
}

static void queue_actor_entry(ACTOR_QUEUE *queue, ACTOR *actor, ACTOR_DRAW *draw)
{
    if (queue->count == queue->capacity)
    {
        if (queue->capacity >= 0x8000000u)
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
    queue_actor_entry(actor->flags & 4u ? &scene_actors.sprites : &scene_actors.models, actor, &actor->draw);
    if (actor->flags & 8u)
        queue_actor_entry(&scene_actors.targets[scene_actors.writing], actor, &actor->draw);
    if (actor->flags & 128u)
    {
        if (actor->model_count > 10)
            abort();
        for (uint32 i = 0; i < actor->model_count; ++i)
        {
            queue_actor_entry(&scene_actors.models, actor, &actor->parts[i]);
        }
        for (uint32 i = 0; i < actor->sprite_count; ++i)
        {
            queue_actor_entry(&scene_actors.sprites, actor, &actor->sprites[i]);
        }
    }
}

static uint8 object_visibility(const ACTOR *object)
{
    uint32 x = (uint32)((sint32)object->draw.position[0] >> 12) - map_window.x;
    uint32 z = (uint32)((sint32)object->draw.position[2] >> 12) - map_window.z;
    return x >= 14u || z >= 14u ? 0u : (uint8)(cell_visibility[z * 14u + x] + 1u);
}

void update_scene_actors(uint32 mode)
{
    FUNCTION_MARKER(0x80022A68u, "1.EXE");
    ACTOR *previous = NULL;
    clear_actor_queue(&scene_actors.targets[scene_actors.writing]);
    if (r_u32(0x800A9760u) == 0u && (mode & 3u) == 0u)
        update_traffic_spawns();
    ACTOR *object = scene_actors.first;
    while (object)
    {
        if (object->flags & 1u)
        {
            object->visibility = object_visibility(object);
            if (object->visibility >= ((object->flags & 0x70u) >> 4) &&
                (!(object->links & 128u) || (object->owner->flags & 1u)))
            {
                if (mode & 3u)
                    object->visibility = mode & 1u ? object_visibility(object) : 5u;
                if (!(mode & 1u))
                    object->update(object);
                if ((object->flags & 2u) && object->visibility >= 4u)
                    collect_actor_draws(object);
                if (object->flags & 1u)
                    goto retain_object;
            }
            else
            {
                deactivate_actor(object);
                object->update(object);
            }
        }
        if (!(object->links & 127u))
        {
            ACTOR *next = object->next;
            if (previous)
                previous->next = next;
            else
                scene_actors.first = next;
            if (scene_actors.last == object)
                scene_actors.last = previous;
            defer_object_free(&object->block);
            object = next;
            continue;
        }
    retain_object:
        previous = object;
        object = object->next;
    }
    scene_actors.writing = 1u - scene_actors.writing;
}

ACTOR *create_model_actor(uint32 size)
{
    FUNCTION_MARKER(0x800226E4u, "1.EXE");
    return append_actor(size, NULL, 1);
}

ACTOR *create_child_model(uint32 size, ACTOR *owner)
{
    FUNCTION_MARKER(0x80022744u, "1.EXE");
    XASSERT(owner);
    return append_actor(size, owner, 1);
}

ACTOR *create_sprite_actor(uint32 size)
{
    FUNCTION_MARKER(0x800227C4u, "1.EXE");
    return append_actor(size, NULL, 5);
}

ACTOR *create_child_sprite(uint32 size, ACTOR *owner)
{
    FUNCTION_MARKER(0x80022820u, "1.EXE");
    XASSERT(owner);
    return append_actor(size, owner, 5);
}

uint32 deactivate_actor(ACTOR *actor)
{
    FUNCTION_MARKER(0x8002289Cu, "1.EXE");
    if (actor->links & 128u)
    {
        actor->links &= 127u;
        --actor->owner->links;
    }
    actor->flags &= 0xFCu;
    return actor->flags;
}

void attach_actor_models(ACTOR *actor, uint32 count)
{
    FUNCTION_MARKER(0x80022908u, "1.EXE");
    if (count > 10)
        abort();
    actor->model_count = (uint8)count;
    actor->sprite_count = 0;
    actor->flags |= 128u;
    for (uint32 i = 0; i < count; ++i)
    {
        actor->parts[i].camera_aligned = 0;
    }
}

void attach_actor_sprites(ACTOR *actor, ACTOR_DRAW *sprites, uint32 count)
{
    FUNCTION_MARKER(0x8002298Cu, "1.EXE");
    actor->sprites = sprites;
    actor->sprite_count = count & 15u;
    actor->model_count = 0;
    actor->flags |= 128u;
}

void attach_actor_draws(ACTOR *actor, uint32 models, ACTOR_DRAW *sprites, uint32 count)
{
    FUNCTION_MARKER(0x800229D4u, "1.EXE");
    attach_actor_models(actor, models);
    actor->sprites = sprites;
    actor->sprite_count = count & 15u;
}

static void update_target_marker(ACTOR *marker)
{
    FUNCTION_MARKER(0x8006E3A4u, "1.EXE");
    ACTOR *owner = marker->owner;
    for (uint32 i = 0; i < 3; ++i)
    {
        marker->draw.position[i] = owner->draw.position[i];
    }
    uint32 kind = owner->kind & 127u;
    uint32 active = kind == 11u || kind == 12u || kind == 14u;
    if (kind == 0u || kind == 8u)
        active = owner->health != 0;
    if (!active || (owner->flags & 10u) != 10u)
        deactivate_actor(marker);
    if (!(owner->flags & marker->flags & 1u))
        owner->kind &= 127u;
}

void attach_target_marker(ACTOR *owner)
{
    FUNCTION_MARKER(0x8006E2B8u, "1.EXE");
    ACTOR *marker = create_child_model(56u, owner);
    for (uint32 i = 0; i < 3; ++i)
    {
        marker->draw.position[i] = owner->draw.position[i];
    }
    uint32 kind = owner->kind & 127u;
    uint32 index = kind == 11u || kind == 12u || kind == 14u ? 213u : 176u;
    marker->draw.model = scene_model_id(index);
    owner->kind |= 128u;
    set_identity_rotation(&marker->draw.rotation);
    marker->draw.camera_aligned = 1;
    marker->update = update_target_marker;
    marker->flags |= 0x42u;
}

uint32 actor_stationary(ACTOR *actor)
{
    FUNCTION_MARKER(0x80029968u, "1.EXE");
    (void)actor;
    return 0;
}

void idle_actor(ACTOR *actor)
{
    actor_stationary(actor);
}
