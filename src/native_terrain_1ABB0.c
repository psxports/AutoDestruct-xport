#include "model_render.h"
#include "psx.h"

uint32 draw_billboard_group(uint32 cursor, const MODEL_RENDER *render, const uint32 *source, uint32 count, const uint32 **next_source)
{
    MODEL_VERTICES vertices = render->vertices;
    uint32 ordering = render->ordering;
    uint32 depth_bias = render->depth_bias;
    uint32 index;
    uint32 destination = cursor + 36u;
    FUNCTION_MARKER(0x8001ABB0u, "1.EXE");
    depth_bias <<= 2u;
    while (count != 0u)
    {
        const MODEL_BILLBOARD *face = (const MODEL_BILLBOARD *)source;
        source += 8;
        const MODEL_VERTEX *center = model_vertex(vertices, (uint16)(face->uv[3] >> 16));
        uint32 x = (uint32)(sint32)center->axis[0];
        uint32 y = (uint32)(sint32)center->axis[1];
        uint32 z = (uint32)(sint32)center->axis[2];
        uint32 radius = (uint16)(face->uv[2] >> 16);
        uint32 negative = (0u - radius) & 0xFFFFu;
        uint32 translation[3], depth;
        xport_gte_write_data(0u, (x & 0xFFFFu) | (y << 16u));
        xport_gte_write_data(1u, z);
        xport_gte_execute(0x480012u);
        for (index = 0u; index < 3u; ++index)
        {
            translation[index] = xport_gte_read_data(25u + index);
        }
        xport_gte_write_control(0u, 0x1000u);
        xport_gte_write_control(1u, 0u);
        xport_gte_write_control(2u, 0x1000u);
        xport_gte_write_control(3u, 0u);
        xport_gte_write_control(4u, 0x1000u);
        for (index = 0u; index < 3u; ++index)
        {
            xport_gte_write_control(5u + index, translation[index]);
        }
        xport_gte_write_data(0u, negative | (negative << 16u));
        xport_gte_write_data(1u, 0u);
        xport_gte_execute(0x180001u);
        --count;
        // Preserve the original speculative UV write even for a culled quad
        w_u32(destination - 24u, face->uv[0]);
        depth = xport_gte_read_data(19u);
        if (depth != 0u)
        {
            uint32 slot;
            w_u32(cursor + 32u, xport_gte_read_data(14u));
            xport_gte_write_data(0u, radius | (radius << 16u));
            xport_gte_write_data(1u, 0u);
            xport_gte_write_data(2u, negative | (radius << 16u));
            xport_gte_write_data(3u, 0u);
            xport_gte_write_data(4u, radius | (negative << 16u));
            xport_gte_write_data(5u, 0u);
            w_u32(destination - 32u, face->color);
            xport_gte_execute(0x280030u);
            w_u32(destination - 16u, face->uv[1]);
            w_u32(destination - 8u, face->uv[2]);
            slot = ordering + ((depth >> 5u) << 2u) + depth_bias;
            w_u32(destination, face->uv[3]);
            w_u32(cursor, (r_u32(slot) & 0xFFFFFFu) | 0x09000000u);
            w_u32(slot, (r_u32(slot) & 0xFF000000u) | (cursor & 0xFFFFFFu));
            w_u32(cursor + 8u, xport_gte_read_data(12u));
            w_u32(cursor + 16u, xport_gte_read_data(13u));
            w_u32(cursor + 24u, xport_gte_read_data(14u));
            destination += 40u;
            cursor += 40u;
        }
        load_view_transform(&render->model_view);
    }
    *next_source = source;
    return cursor;
}
