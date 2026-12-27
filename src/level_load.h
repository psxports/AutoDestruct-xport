#ifndef LEVEL_LOAD_H
#define LEVEL_LOAD_H
#include "xport.h"

typedef struct
{
    uint32 loaded_map;
    uint32 reload;
    sint32 preview;
} LEVEL_LOAD;

extern LEVEL_LOAD level_load;
void initialize_disc(void);
uint32 load_scene(uint32 sel);
void load_attract_scene(void);
sint32 load_preview(uint32 idx, uint32 mode);
void save_retry_state(void);
void restore_retry_state(void);
#endif
