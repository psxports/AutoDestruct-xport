#include "model_render.h"
#include "draft_signatures.h"

static void emit_gouraud_subtriangle(uint32 packet, uint32 ot, MODEL_ATTRIBUTE *uv, uint32 clut, uint32 page, uint32 bias, MODEL_ATTRIBUTE *colors, const uint32 indices[3], uint32 depth)
{
    uint32 i, entry = ot + (bias + (depth >> 3)) * 4u;
    for (i = 0; i < 3u; ++i)
    {
        w_u32(packet + 8u + i * 12u, xport_gte_read_data(12u + i));
        w_u32(packet + 12u + i * 12u, uv[indices[i]].word | (i == 0u ? clut : i == 1u ? page : 0u));
        w_u32(packet + 4u + i * 12u, i == 0u ? (colors[indices[i]].word & 0xFFFFFFu) | 0x34000000u : colors[indices[i]].word);
    }
    w_u32(packet, (r_u32(entry) & 0xFFFFFFu) | 0x09000000u);
    w_u32(entry, (r_u32(entry) & 0xFF000000u) | (packet & 0xFFFFFFu));
}

uint32 subdivide_gouraud_triangle(uint32 packet, uint32 ordering_table, MODEL_ATTRIBUTE *uv, MODEL_VERTEX *grid, uint32 clut, uint32 texture_page, uint32 depth_bias, MODEL_ATTRIBUTE *colors)
{
    FUNCTION_MARKER(0x8001F008u, "1.EXE");

    static const uint32 triangles[4][3] = {{0u, 3u, 5u}, {3u, 4u, 5u}, {3u, 1u, 4u}, {5u, 4u, 2u}};
    uint32 outer;
    for (outer = 0; outer < 4u; ++outer)
    {
        const uint32 *indices = triangles[outer];
        uint32 i, depth, flag, area;
        int left = 0, right = 0, top = 0, bottom = 0;
        load_model_triangle(grid + indices[0], grid + indices[1], grid + indices[2]);
        xport_gte_execute(0x280030u);
        w_u32(packet + 12u, clut | uv[indices[0]].word);
        flag = draft_gte_control_adapter(31u);
        xport_gte_execute(0x1400006u);
        area = xport_gte_read_data(24u);
        if ((sint32)flag >= 0 && area < 1024u)
        {
            xport_gte_execute(0x158002Du);
            depth = xport_gte_read_data(7u);
            emit_gouraud_subtriangle(packet, ordering_table, uv, clut, texture_page, depth_bias, colors, indices, depth);
            packet += 40u;
            continue;
        }
        for (i = 0; i < 3u; ++i)
        {
            uint32 screen = xport_gte_read_data(12u + i);
            sint32 x = (sint16)screen, y = (sint16)(screen >> 16);
            left |= x < 320;
            right |= x > 0;
            top |= y < 240;
            bottom |= y > 0;
        }
        if (!(left && right && top && bottom))
            continue;
        split_triangle_edges(grid, uv, colors, indices);
        for (i = 0; i < 4u; ++i)
        {
            uint32 inner[3];
            if (i == 0u)
            {
                inner[0] = indices[0];
                inner[1] = 9u;
                inner[2] = 11u;
            }
            else if (i == 1u)
            {
                inner[0] = 9u;
                inner[1] = 10u;
                inner[2] = 11u;
            }
            else if (i == 2u)
            {
                inner[0] = 9u;
                inner[1] = indices[1];
                inner[2] = 10u;
            }
            else
            {
                inner[0] = 11u;
                inner[1] = 10u;
                inner[2] = indices[2];
            }
            load_model_triangle(grid + inner[0], grid + inner[1], grid + inner[2]);
            xport_gte_execute(0x280030u);
            w_u32(packet + 12u, clut | uv[inner[0]].word);
            xport_gte_execute(0x1400006u);
            if ((sint32)xport_gte_read_data(24u) < 0)
                continue;
            xport_gte_execute(0x158002Du);
            depth = xport_gte_read_data(7u);
            if (!depth)
                continue;
            emit_gouraud_subtriangle(packet, ordering_table, uv, clut, texture_page, depth_bias, colors, inner, depth);
            packet += 40u;
        }
    }
    return packet;
}
