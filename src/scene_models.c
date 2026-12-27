#include <stdlib.h>

#include "camera_view.h"
#include "psx.h"
#include "scene_models.h"
#include "game_time.h"

SCENE_MODELS scene_models;

_Static_assert(sizeof(MODEL_ENTRY) == 8, "model directory layout");

static void validate_model_stream(const MODEL_ENTRY *entry, uint32 end)
{
    static const uint8 words_per_face[25] = {0, 4, 6, 5, 8, 7, 8, 8, 5, 7, 6, 9, 7, 8, 6, 8, 5, 8, 8, 7, 9, 0, 0, 0, 0};
    uint32 pos = entry->offset / 4;
    uint32 limit = end / 4;
    uint32 remaining = entry->count;
    while (remaining)
    {
        if (pos >= limit)
            abort();
        uint32 header = scene_models.data[pos];
        uint32 count = header & 2047;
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
                uint32 words = (strip >> 12 & 4095) + 1;
                if (strip >> 24 != 24 || !(strip & 2048) || words < 8 || (words - 5) % 3 || words > limit - pos)
                    abort();
                pos += words;
            }
        }
        else
        {
            uint32 words = (header >> 12 & 4095) + 1;
            if (header & 2048 || words != words_per_face[kind] || words * count > limit - pos || kind == 17 && remaining != 1)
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
    if (header[0] != 0x41 || header[1] || !count || count > 500 || vertices < 8 + count * 8 || vertices > bytes - 12 || (header[4]) > (bytes - 12 - vertices) / 8)
        abort();

    scene_models.ids = (const uint16 *)section;
    scene_models.data = header + 3;
    scene_models.count = count;
    scene_models.entries = (MODEL_ENTRY *)(header + 5);
    // billboard centers follow the positions and normals counted by the header
    if ((vertices & 3) || ((bytes - 12 - vertices) & 7))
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
        if (!entry->count || (entry->offset & 3) || entry->offset < 8 + scene_models.count * 8 || entry->offset >= last || last - entry->offset < 4)
            abort();
        validate_model_stream(entry, last);
        last = entry->offset;
    }
}

uint16 scene_model_id(uint32 idx)
{
    XASSERT(idx < 256 && scene_models.ids);
    if (idx >= 256 || !scene_models.ids)
        abort();
    return scene_models.ids[idx];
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
    FUNCTION_MARKER(0x80021200, "1.EXE");
    if (!scene_models.entries || scene_model_id(61) + 15u > scene_models.count)
        abort();
}

void set_preview_pal(void)
{
    FUNCTION_MARKER(0x8005AAE0, "1.EXE");
    uint32 id = scene_model_id(22);
    const MODEL_ENTRY *model = scene_model(id);
    if (model->count != 4 || scene_model(id + 1)->offset < model->offset + 128)
        abort();
    uint32 *packet = scene_models.data + model->offset / 4;
    for (uint32 i = 0; i < 4; ++i)
    {
        packet[8 * i + 1] = packet[8 * i + 1] & 65535 | 0x78190000;
    }
}

void reset_model_anim(void)
{
    FUNCTION_MARKER(0x8005A934, "1.EXE");
    scene_models.anim = 0;
}

void advance_model_anim(void)
{
    FUNCTION_MARKER(0x8005A944, "1.EXE");
    uint32 frame = scene_models.anim >> 16;
    scene_models.entries[scene_model_id(60)] = *scene_model(scene_model_id(61) + frame);
    scene_models.anim += 76 * (frame_ticks << 8);
    if (scene_models.anim >= 15 << 16)
        scene_models.anim -= 15 << 16;
}

GAME_TRANSFORM background_model;
uint16 background_model_id;

static void reset_background_transform(void)
{
    FUNCTION_MARKER(0x8005E790, "1.EXE");
    background_model = (GAME_TRANSFORM){0};
    make_yaw_rot(0, &background_model.transform.rot);
}

static void select_background_model(void)
{
    FUNCTION_MARKER(0x8005E7C4, "1.EXE");
    background_model_id = scene_model_id(21);
}

void initialize_background_model(void)
{
    FUNCTION_MARKER(0x8005E758, "1.EXE");
    reset_background_transform();
    select_background_model();
}

void pos_background_model(void)
{
    FUNCTION_MARKER(0x8005E7DC, "1.EXE");
    background_model.transform.translation.ux = 0;
    background_model.transform.translation.uy = camera_control.height - 560;
    background_model.transform.translation.uz = 0;
}
