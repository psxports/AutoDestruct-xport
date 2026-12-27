#ifndef DEBUG_MEMORY_H
#define DEBUG_MEMORY_H
#include "psx.h"
#include "object_heap.h"

void debug_heap_event(uint32 kind, uint32 pointer, uint32 size);
void debug_heap_region(const OBJECT_BLOCK *block, uint32 available);

#endif
