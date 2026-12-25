#ifndef AD_SCENE_MEMORY_H
#define AD_SCENE_MEMORY_H

#include "xport.h"

typedef struct
{
    uint32 next;
    uint32 checkpoints[8];
} SCENE_MEMORY;

extern SCENE_MEMORY scene_memory;

uint32 reserve_scene_space(uint32 bytes);
uint32 clear_scene_workspace(uint32 bytes);
void save_scene_checkpoint(uint32 index);
void restore_scene_checkpoint(uint32 index);

#endif
