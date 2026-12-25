#include "map_objects.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "object_heap.h"
#include "game_random.h"
#include "game_time.h"
#include "native_call_dispatch.h"

void native_impact_allocated_sound(IMPACT_SOUND *sound)
{
    if (sound)
    {
        sound->sample = object_heap_cursor << 3;
        sound->pitch = 0;
    }
}
