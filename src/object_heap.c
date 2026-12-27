#include <string.h>
#include <stdlib.h>

#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "scene_actors.h"
#include "collision_shapes.h"
#include "object_heap.h"
#include "scene_memory.h"
#include "debug_memory.h"
#include "psx.h"

typedef struct
{
    OBJECT_BLOCK *block;
    uint32 available;
} FREE_REGION;

uint32 object_heap_base;
uint32 object_heap_cursor;
static FREE_REGION regions[256];
static uint32 region_end;
static OBJECT_BLOCK *pending[2048];
static OBJECT_BLOCK first_block, end_block;
static uint32 write_slot;
static uint32 read_slot;

void retain_object_block(OBJECT_BLOCK *block)
{
    if (!block->references || block->references == 0xFFFFFFFF)
        abort();
    ++block->references;
}

void release_object_block(OBJECT_BLOCK *block)
{
    if (!block->references)
        abort();
    if (!--block->references)
    {
        if (block->retained)
            release_object_block(block->retained);
        if (block->target)
            release_object_block(block->target);
        free(block);
    }
}

void clear_object_heap(void)
{
    clear_mission_timer();
    clear_mission_targets();
    clear_mission_registry();
    sound_release_emitters();
    clear_actor_contacts();
    clear_actor_references();
    release_scaled_shapes();
    OBJECT_BLOCK *block = first_block.next;
    while (block && block != &end_block)
    {
        OBJECT_BLOCK *next = block->next;
        release_object_block(block);
        block = next;
    }
    first_block = (OBJECT_BLOCK){0};
    end_block = (OBJECT_BLOCK){0};
    object_heap_base = object_heap_cursor = region_end = 0;
    write_slot = read_slot = 0;
    memset(regions, 0, sizeof(regions));
    memset(pending, 0, sizeof(pending));
}

static uint32 align_heap_word(uint32 val)
{
    FUNCTION_MARKER(0x800649D4, "1.EXE");
    return val + 3 & ~3;
}

static uint32 reset_heap_regions(uint32 base, uint32 size)
{
    FUNCTION_MARKER(0x80064A44, "1.EXE");
    clear_object_heap();
    object_heap_base = base;
    uint32 start = align_heap_word(base);
    uint32 end = align_heap_word(base + size - 16);
    uint32 span = end - start;
    XASSERT(span >= 8u && span <= 0xFFFFFu);
    first_block.next = &end_block;
    first_block.offset = start - base;
    end_block.prev = &first_block;
    end_block.offset = end - base;
    region_end = 1;
    regions[0] = (FREE_REGION){&first_block, span - 8};
    return end;
}

uint32 initialize_object_heap(void)
{
    FUNCTION_MARKER(0x800649E4, "1.EXE");
    uint32 base = scene_pos(1);
    uint32 size = 0x801FFC00 - base;
    if (size > 0xF0000)
        size = 0xF0000;
    return reset_heap_regions(reserve_scene_space(size), size);
}

static uint32 enqueue_release(OBJECT_BLOCK *block)
{
    FUNCTION_MARKER(0x80064CEC, "1.EXE");
    debug_heap_event(2, object_heap_base + block->offset + 8, 0);
    pending[write_slot] = block;
    write_slot = write_slot + 1 & 2047;
    uint32 release_slot = write_slot - 1;
    if (write_slot == read_slot)
    {
        write_slot = release_slot;
        process_deferred_free();
        release_slot = ++write_slot;
    }
    return release_slot;
}

uint32 defer_object_free(OBJECT_BLOCK *object)
{
    FUNCTION_MARKER(0x80064D60, "1.EXE");
    return enqueue_release(object);
}

static uint32 find_region(const OBJECT_BLOCK *block)
{
    FUNCTION_MARKER(0x80064D80, "1.EXE");
    uint32 idx = object_heap_cursor;
    do
    {
        if (idx < 256 && regions[idx].block == block)
            return idx;
        idx = idx + 1 & 255;
    } while (idx != region_end);
    return 0xFFFFFFFF;
}

static uint32 pop_region(void)
{
    FUNCTION_MARKER(0x80064DCC, "1.EXE");
    region_end = region_end - 1 & 255;
    return region_end;
}

static void track_free_space(OBJECT_BLOCK *block)
{
    FUNCTION_MARKER(0x80064DF4, "1.EXE");
    if (region_end == object_heap_cursor)
        return;
    uint32 remaining = block->next->offset - block->offset - block->size - 8;
    if ((sint32)remaining >= 128)
    {
        regions[region_end] = (FREE_REGION){block, remaining};
        region_end = region_end + 1 & 255;
    }
}

uint32 process_deferred_free(void)
{
    FUNCTION_MARKER(0x80064E78, "1.EXE");
    if (read_slot == write_slot)
        return 1;
    OBJECT_BLOCK *block = pending[read_slot];
    pending[read_slot] = NULL;
    debug_heap_event(3, object_heap_base + block->offset + 8, 0);
    OBJECT_BLOCK *left = block->prev;
    OBJECT_BLOCK *right = block->next;
    uint32 left_idx = find_region(left);
    uint32 right_idx = find_region(block);
    uint32 span = right->offset - left->offset;
    if (left_idx < 256 || right_idx < 256)
    {
        uint32 active = left_idx < 256 ? left_idx : right_idx;
        uint32 size = span - left->size - 8;
        regions[active] = (FREE_REGION){left, size};
        if (left_idx < 256 && right_idx < 256)
        {
            uint32 last = pop_region();
            if (last != right_idx)
                regions[right_idx] = regions[last];
        }
    }
    left->next = right;
    right->prev = left;
    release_object_block(block);
    if (left_idx >= 256 && right_idx >= 256)
        track_free_space(left);
    read_slot = read_slot + 1 & 2047;
    return 0;
}

OBJECT_BLOCK *allocate_object_block(uint32 bytes, uintptr native_size)
{
    FUNCTION_MARKER(0x80064B04, "1.EXE");
    if (native_size < sizeof(OBJECT_BLOCK))
        abort();
    uint32 size = align_heap_word(bytes);
    uint32 required = size + 8;
    while (object_heap_cursor >= 256 || regions[object_heap_cursor].available < required)
    {
        uint32 next = object_heap_cursor + 1 & 255;
        if (next == region_end)
        {
            object_heap_cursor = 0xFFFFFFFF;
            do
            {
                if (process_deferred_free())
                {
                    debug_heap_event(1, 0, bytes);
                    return 0;
                }
            } while (next == region_end);
        }
        object_heap_cursor = next;
    }
    FREE_REGION *region = &regions[object_heap_cursor];
    OBJECT_BLOCK *block = region->block;
    debug_heap_region(block, region->available);
    OBJECT_BLOCK *node = calloc(1, native_size);
    if (!node)
        abort();
    // keep the original eight-byte header in the allocation budget
    node->offset = block->offset + block->size + 8;
    node->size = size;
    node->references = 1;
    node->prev = block;
    node->next = block->next;
    node->next->prev = node;
    block->next = node;
    region->available -= required;
    region->block = node;
    debug_heap_event(1, object_heap_base + node->offset + 8, bytes);
    return node;
}
