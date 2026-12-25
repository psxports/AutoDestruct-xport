#include "psx.h"
#include "scene_models.h"
#include "game_time.h"
#include <stdlib.h>

SCENE_MODELS scene_models;

_Static_assert(sizeof(MODEL_ENTRY) == 8, "model directory layout");

static void validate_model_stream(const MODEL_ENTRY *entry, uint32 end)
{
    static const uint8 words_per_face[25] = {
        0, 4, 6, 5, 8, 7, 8, 8, 5, 7, 6, 9, 7, 8, 6, 8, 5, 8, 8, 7, 9, 0, 0, 0, 0
    };
    uint32 pos = entry->offset / 4;
    uint32 limit = end / 4;
    uint32 remaining = entry->count;
    while (remaining)
    {
        if (pos >= limit)
            abort();
        uint32 header = scene_models.data[pos];
        uint32 count = header & 2047u;
        uint32 kind = header >> 24;
        if (!count || count > remaining || kind >= 25)
            abort();
        if (kind == 24)
        {
            for (uint32 i = 0; i < count; ++i)
            {
                if (pos >= limit)
                    abort();
                uint32 strip = scene_models.data[pos];
                uint32 words = ((strip >> 12) & 4095u) + 1u;
                if (strip >> 24 != 24 || !(strip & 2048u) || words < 8 ||
                    (words - 5) % 3 || words > limit - pos)
                    abort();
                pos += words;
            }
        }
        else
        {
            uint32 words = ((header >> 12) & 4095u) + 1u;
            if ((header & 2048u) || words != words_per_face[kind] ||
                words * count > limit - pos || (kind == 17 && remaining != 1))
                abort();
            pos += words * count;
        }
        remaining -= count;
    }
    if (pos != limit)
        abort();
}

void bind_scene_models(uint8 *section, uint32 id_bytes, uint32 bytes)
{
    if (!section || ((uintptr)section & 3u) || id_bytes != 512 || bytes < 20)
        abort();
    uint32 *header = (uint32 *)(section + id_bytes);
    uint32 count = header[2];
    uint32 vertices = header[3];
    uint32 vertex_count = header[4];
    if (header[0] != 0x41 || header[1] || !count || count > 500 ||
        vertices < 8 + count * 8 || vertices > bytes - 12 || vertex_count > (bytes - 12 - vertices) / 8)
        abort();

    scene_models.ids = (const uint16 *)section;
    scene_models.data = header + 3;
    scene_models.count = count;
    scene_models.entries = (MODEL_ENTRY *)(header + 5);
    // billboard centers follow the positions and normals counted by the header
    if ((vertices & 3u) || ((bytes - 12 - vertices) & 7u))
        abort();
    scene_models.vertices.items = (const MODEL_VERTEX *)(section + id_bytes + 12 + vertices);
    scene_models.vertices.count = (bytes - 12 - vertices) / sizeof(MODEL_VERTEX);
    for (uint32 i = 0; i < 256; ++i)
    {
        if (scene_models.ids[i] >= count)
            abort();
    }
    uint32 last = vertices;
    for (uint32 i = scene_models.count; i; --i)
    {
        const MODEL_ENTRY *entry = scene_model(i - 1);
        if (!entry->count || (entry->offset & 3u) || entry->offset < 8 + scene_models.count * 8 ||
            entry->offset >= last || last - entry->offset < 4)
            abort();
        validate_model_stream(entry, last);
        last = entry->offset;
    }
}

uint16 scene_model_id(uint32 index)
{
    XASSERT(index < 256 && scene_models.ids);
    if (index >= 256 || !scene_models.ids)
        abort();
    return scene_models.ids[index];
}

const MODEL_ENTRY *scene_model(uint32 id)
{
    XASSERT(id < scene_models.count);
    if (id >= scene_models.count)
        abort();
    return &scene_models.entries[id];
}

const uint32 *model_packets(const MODEL_ENTRY *model)
{
    return scene_models.data + model->offset / 4;
}

void prepare_scene_models(void)
{
    FUNCTION_MARKER(0x80021200u, "1.EXE");
    if (!scene_models.entries || scene_model_id(61) + 15u > scene_models.count)
        abort();
}

void set_preview_palette(void)
{
    FUNCTION_MARKER(0x8005AAE0u, "1.EXE");
    uint32 id = scene_model_id(22);
    const MODEL_ENTRY *model = scene_model(id);
    if (model->count != 4 || scene_model(id + 1)->offset < model->offset + 128)
        abort();
    uint32 *packet = scene_models.data + model->offset / 4;
    for (uint32 i = 0; i < 4; ++i)
    {
        packet[8 * i + 1] = (packet[8 * i + 1] & 65535u) | 0x78190000u;
    }
}

void reset_model_animation(void)
{
    FUNCTION_MARKER(0x8005A934u, "1.EXE");
    scene_models.animation = 0;
}

void advance_model_animation(void)
{
    FUNCTION_MARKER(0x8005A944u, "1.EXE");
    uint32 frame = scene_models.animation >> 16;
    scene_models.entries[scene_model_id(60)] = *scene_model(scene_model_id(61) + frame);
    scene_models.animation += 76u * (frame_ticks << 8);
    if (scene_models.animation >= (15u << 16))
        scene_models.animation -= 15u << 16;
}

GAME_TRANSFORM background_model;
uint16 background_model_id;

static void reset_background_transform(void)
{
    FUNCTION_MARKER(0x8005E790u, "1.EXE");
    background_model = (GAME_TRANSFORM){0};
    make_yaw_rotation(0, &background_model.transform.rotation);
}

static void select_background_model(void)
{
    FUNCTION_MARKER(0x8005E7C4u, "1.EXE");
    background_model_id = scene_model_id(21);
}

void initialize_background_model(void)
{
    FUNCTION_MARKER(0x8005E758u, "1.EXE");
    reset_background_transform();
    select_background_model();
}

void position_background_model(void)
{
    FUNCTION_MARKER(0x8005E7DCu, "1.EXE");
    background_model.transform.translation[0] = 0;
    background_model.transform.translation[1] = r_u32(0x800A84E8u) - 560u;
    background_model.transform.translation[2] = 0;
}
