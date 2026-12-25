#include "game_trig.h"
#include "draft_signatures.h"

uint32 sub_80065588(uint32 vector, uint32 magnitude)
{
    FUNCTION_MARKER(0x80065588u, "1.EXE");
    uint32 angle = vector_bearing((uint32)r_s16(vector), (uint32)r_s16(vector + 4u)) & 4095u;
    uint32 product = magnitude * (uint32)game_sine[angle];
    w_u16(vector, (uint32)((sint32)product >> 12));
    product = magnitude * (uint32)game_cosine[angle];
    uint32 result = (uint32)((sint32)product >> 12);
    w_u16(vector + 4u, result);
    return result;
}

uint32 sub_80043BA0(void)
{
    FUNCTION_MARKER(0x80043BA0u, "1.EXE");
    w_u32(0x800A5F78u, 4u);
    w_u32(0x800A5F70u, 28672u);
    w_u32(0x800A5F74u, 28672u);
    return 28672u;
}
