#include "scene_memory.h"
#include "psx.h"

SCENE_MEMORY scene_memory;

static void begin_scene_memory(void)
{
    FUNCTION_MARKER(0x80069A98, "1.EXE");
    if (!scene_memory.next)
        scene_memory.next = 0x800C15E8;
}

uint32 reserve_scene_space(uint32 bytes)
{
    FUNCTION_MARKER(0x80069AD4, "1.EXE");
    begin_scene_memory();
    uint32 base = scene_memory.next;
    uint32 limit = base + bytes;
    if (limit > 0x80200000)
        return 0;
    scene_memory.next = limit + 3 & ~3;
    return base;
}

uint32 scene_pos(uint32 bytes)
{
    FUNCTION_MARKER(0x80069B38, "1.EXE");
    begin_scene_memory();
    if (scene_memory.next + bytes > 0x80200000)
        return 0;
    return scene_memory.next;
}

void save_scene_checkpoint(uint32 idx)
{
    FUNCTION_MARKER(0x80069B84, "1.EXE");
    begin_scene_memory();
    scene_memory.checkpoints[idx] = scene_memory.next;
}

void restore_scene_checkpoint(uint32 idx)
{
    FUNCTION_MARKER(0x80069BC0, "1.EXE");
    scene_memory.next = scene_memory.checkpoints[idx];
}
