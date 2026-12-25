#include "collision_shapes.h"
#include "object_heap.h"
#include "scene_models.h"
#include <stdlib.h>

typedef struct
{
    OBJECT_BLOCK block;
    COLLISION_SHAPE entries[];
} SCALED_SHAPES;

_Static_assert(sizeof(COLLISION_SHAPE) == 40, "collision shape layout");

static COLLISION_SHAPE *shapes;
static SCALED_SHAPES *scaled;
static const uint8 *model_shapes;
static uint32 shape_count, model_count;

void bind_collision_shapes(uint8 *section, uint32 bytes)
{
    if (!section || ((uintptr)section & 3u) || bytes < 8)
        abort();
    const uint32 *header = (const uint32 *)section;
    shape_count = header[0];
    model_count = header[1];
    if (!shape_count || shape_count > 255 || model_count != scene_models.count ||
        8 + shape_count * sizeof(COLLISION_SHAPE) + ((model_count + 3u) & ~3u) != bytes)
        abort();
    shapes = (COLLISION_SHAPE *)(section + 8);
    model_shapes = (const uint8 *)(shapes + shape_count);
    for (uint32 i = 0; i < model_count; ++i)
    {
        if (model_shapes[i] != 255 && model_shapes[i] >= shape_count)
            abort();
    }
    scaled = NULL;
}

uint32 collision_shape_id(uint32 model)
{
    if (model >= model_count)
        abort();
    return model_shapes[model];
}

const COLLISION_SHAPE *collision_shape(uint32 index)
{
    XASSERT(index < shape_count);
    if (index >= shape_count)
        abort();
    return &shapes[index];
}

const COLLISION_SHAPE *scaled_collision_shape(uint32 index)
{
    XASSERT(scaled && index < shape_count);
    if (!scaled || index >= shape_count)
        abort();
    return &scaled->entries[index];
}

static sint16 scale_dimension(sint16 input, uint32 factor)
{
    uint32 value = ((uint32)(sint32)input << 8) * (factor >> 8);
    return (sint16)((sint32)value >> 16);
}

void scale_collision_shape(uint32 index)
{
    FUNCTION_MARKER(0x80029C80u, "1.EXE");
    const COLLISION_SHAPE *source = collision_shape(index);
    if (!scaled)
        abort();
    COLLISION_SHAPE *output = &scaled->entries[index];
    for (uint32 i = 0; i < 4; ++i)
    {
        output->corners[i].x = scale_dimension(source->corners[i].x, 0xCCCC);
        output->corners[i].z = scale_dimension(source->corners[i].z, 0xB333);
        output->corners[i].y = source->corners[i].y;
    }
    output->height = source->height;
    output->length = scale_dimension(source->length, 0xB333);
    output->width = scale_dimension(source->width, 0xCCCC);
}

void prepare_collision_shapes(void)
{
    FUNCTION_MARKER(0x80029AF4u, "1.EXE");
    uint32 index = collision_shape_id(scene_model_id(13));
    XASSERT(index < shape_count);
    if (index >= shape_count)
        abort();
    for (uint32 i = 0; i < 4; ++i)
    {
        shapes[index].corners[i].y = 100;
    }
    shapes[index].height = 220;
    uint32 bytes = shape_count * sizeof(COLLISION_SHAPE);
    scaled = (SCALED_SHAPES *)allocate_object_block(bytes, sizeof(SCALED_SHAPES) + bytes);
    if (!scaled)
        abort();
    for (uint32 i = 0; i < model_count; ++i)
    {
        if (model_shapes[i] != 255)
            scale_collision_shape(model_shapes[i]);
    }
}

void release_scaled_shapes(void)
{
    scaled = NULL;
}

void make_ground_probes(const COLLISION_SHAPE *shape, SHORT_POINT probes[3])
{
    FUNCTION_MARKER(0x80063590u, "1.EXE");
    const SHORT_POINT *corners = shape->corners;
    probes[0].x = corners[0].x;
    probes[0].z = corners[0].z;
    probes[1].x = corners[1].x;
    probes[1].z = corners[1].z;
    probes[2].x = (sint16)((corners[2].x + corners[3].x) >> 1);
    probes[2].z = (sint16)((corners[2].z + corners[3].z) >> 1);
    probes[0].y = probes[1].y = probes[2].y = 0;
}

// the fourth halfword limits vertical travel
const SHORT_POINT wheel_offsets[4] = {
    {{-120, 20, 195, 22}}, {{120, 20, 195, 22}},
    {{100, 38, -190, 10}}, {{-100, 38, -190, 10}}
};
sint16 wheel_travel[4];
const uint8 suspension_wheels[4] = {2, 3, 0, 1};
const uint32 suspension_acceleration[4] = {65000, 65000, 65500, 65500};
