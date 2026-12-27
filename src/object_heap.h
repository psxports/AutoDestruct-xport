#ifndef OBJECT_HEAP_H
#define OBJECT_HEAP_H

#include "xport.h"

typedef struct OBJECT_BLOCK
{
    struct OBJECT_BLOCK *prev, *next, *retained, *target;
    uint32 offset, size, references;
} OBJECT_BLOCK;

extern uint32 object_heap_base;
extern uint32 object_heap_cursor;

void retain_object_block(OBJECT_BLOCK *block);
void release_object_block(OBJECT_BLOCK *block);
void clear_object_heap(void);
uint32 initialize_object_heap(void);
OBJECT_BLOCK *allocate_object_block(uint32 bytes, uintptr native_size);
uint32 defer_object_free(OBJECT_BLOCK *object);
uint32 process_deferred_free(void);

#endif
