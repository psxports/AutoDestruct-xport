#include <stdlib.h>

#include "object_heap.h"
#include "psx.h"
#include "xport_trace.h"
#include "debug_memory.h"

#if defined(_WIN32) && defined(_DEBUG)
    #include <windows.h>

typedef struct NATIVE_MEMORY_WRITER
{
    uint32 sequence;
    uint32 offset;
    uint32 width;
    uint32 before;
    uint32 after;
    uint32 depth;
    void *frames[10];
} NATIVE_MEMORY_WRITER;

NATIVE_MEMORY_WRITER *native_memory_writers;
static uint32 native_memory_write_sequence;

typedef struct NATIVE_HEAP_EVENT
{
    uint32 sequence;
    uint32 kind;
    uint32 pointer;
    uint32 size;
    uint32 depth;
    void *frames[10];
} NATIVE_HEAP_EVENT;

NATIVE_HEAP_EVENT *native_heap_events;
uint32 native_heap_event_count;
uint32 native_heap_region_state[6];
volatile uint32 native_heap_region_failures;

static void debug_heap_mismatch(void)
{
    ++native_heap_region_failures;
}

static void debug_memory_write(void *user, XportMemoryOperation operation, XportMemoryRegion region, uint32 offset, size_t width, uint32 before, uint32 after, uint32 byte_mask)
{
    NATIVE_MEMORY_WRITER rec;
    uint32 begin_word, last;
    if (operation != XPORT_MEMORY_WRITE || region != XPORT_MEMORY_DRAM || offset < 0xA0000 || !width || width > 4 || offset + width > 0x200000)
        return;
    rec.sequence = ++native_memory_write_sequence;
    rec.offset = offset;
    rec.width = (uint32)width;
    rec.before = before;
    rec.after = after;
    rec.depth = CaptureStackBackTrace(1, 10, rec.frames, NULL);
    begin_word = offset / 4;
    last = (offset + (uint32)width - 1) / 4;
    for (uint32 idx = begin_word; idx <= last; ++idx)
    {
        native_memory_writers[idx] = rec;
    }
}
#endif

void debug_heap_region(const OBJECT_BLOCK *block, uint32 available)
{
#if defined(_WIN32) && defined(_DEBUG)
    uint32 size_span, size_distance, gap;
    if (!native_heap_events)
        return;
    uint32 distance = block->prev ? block->offset - block->prev->offset : 0;
    uint32 span = block->next->offset - block->offset;
    size_span = ((block->size >> 12) << 20) | span;
    size_distance = (block->size << 20) | distance;
    gap = span - block->size - 8;
    if (gap != available)
    {
        native_heap_region_state[0] = object_heap_base + block->offset;
        native_heap_region_state[1] = available;
        native_heap_region_state[2] = size_span;
        native_heap_region_state[3] = size_distance;
        native_heap_region_state[4] = gap;
        native_heap_region_state[5] = object_heap_cursor;
        debug_heap_mismatch();
    }
#endif
}

void debug_heap_event(uint32 kind, uint32 pointer, uint32 size)
{
#if defined(_WIN32) && defined(_DEBUG)
    NATIVE_HEAP_EVENT *event;
    if (!native_heap_events)
        return;
    event = &native_heap_events[native_heap_event_count % 32768];
    event->sequence = ++native_heap_event_count;
    event->kind = kind;
    event->pointer = pointer;
    event->size = size;
    event->depth = CaptureStackBackTrace(1, 10, event->frames, NULL);
#endif
}

void debug_memory_init(void)
{
#if defined(_WIN32) && defined(_DEBUG)
    const char *enabled = getenv("AD_DEBUG_MEMORY_WRITERS");
    if (!enabled || enabled[0] != '1' || enabled[1])
        return;
    native_memory_writers = calloc(0x80000, sizeof(*native_memory_writers));
    if (!native_memory_writers)
        abort();
    native_heap_events = calloc(32768, sizeof(*native_heap_events));
    if (!native_heap_events)
        abort();
    // record host call stacks without changing guest memory
    xport_memory_bind_observer(debug_memory_write, NULL);
#endif
}
