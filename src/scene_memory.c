#include "scene_memory.h"
#include "psx.h"

SCENE_MEMORY scene_memory;

static void clear_scene_words(uint32 destination, uint32 limit)
{
    FUNCTION_MARKER(0x80069A70, "1.EXE");
    while (destination < limit)
    {
        w_u32(destination, 0u);
        destination += 4u;
    }
}

static void begin_scene_memory(void)
{
    FUNCTION_MARKER(0x80069A98, "1.EXE");
    if (!scene_memory.next)
        scene_memory.next = 0x800C15E8u;
}

uint32 reserve_scene_space(uint32 bytes)
{
    FUNCTION_MARKER(0x80069AD4, "1.EXE");
    begin_scene_memory();
    uint32 base = scene_memory.next;
    uint32 limit = base + bytes;
    if (limit > 0x80200000u)
        return 0;
    scene_memory.next = (limit + 3u) & ~3u;
    clear_scene_words(base, scene_memory.next);
    return base;
}

uint32 clear_scene_workspace(uint32 bytes)
{
    FUNCTION_MARKER(0x80069B38, "1.EXE");
    begin_scene_memory();
    uint32 limit = scene_memory.next + bytes;
    if (limit > 0x80200000u)
        return 0;
    clear_scene_words(scene_memory.next, limit);
    return scene_memory.next;
}

void save_scene_checkpoint(uint32 index)
{
    FUNCTION_MARKER(0x80069B84, "1.EXE");
    begin_scene_memory();
    scene_memory.checkpoints[index] = scene_memory.next;
}

void restore_scene_checkpoint(uint32 index)
{
    FUNCTION_MARKER(0x80069BC0, "1.EXE");
    scene_memory.next = scene_memory.checkpoints[index];
}
