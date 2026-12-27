#include "impact_sound.h"
#include "psx.h"
#include "map_objects.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include "object_heap.h"
#include "game_random.h"
#include "game_time.h"

void impact_sound_from_allocation(IMPACT_SOUND *sound)
{
    if (sound)
    {
        sound->sample = object_heap_cursor << 3;
        sound->pitch = 0;
    }
}
