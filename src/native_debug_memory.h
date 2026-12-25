#ifndef NATIVE_DEBUG_MEMORY_H
#define NATIVE_DEBUG_MEMORY_H
#include "psx.h"
#include "object_heap.h"

void native_debug_heap_event(uint32 kind, uint32 pointer, uint32 size);
void native_debug_heap_region(const OBJECT_BLOCK *block, uint32 available);

#endif
