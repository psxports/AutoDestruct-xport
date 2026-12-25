#include "actor_contacts.h"
#include "native_call_dispatch.h"

static uint32 native_2E190_near(uint32 first, uint32 second, sint32 limit)
{
    uint32 difference = first - second;
    if ((sint32)difference < 0)
        difference = second - first;
    return (sint32)difference < limit;
}

uint32 collide_pickup(const CONTACT *left, const CONTACT *right)
{
    ACTOR *object = left->actor, *other = right->actor;
    uint32 parameter;
    FUNCTION_MARKER(0x8002E190u, "1.EXE");
    if (!native_2E190_near(other->draw.position[0], object->draw.position[0], 301))
        return 0u;
    if (!native_2E190_near(other->draw.position[2], object->draw.position[2], 301))
        return 0u;
    if (!native_2E190_near(other->draw.position[1], object->draw.position[1], 257))
        return 0;
    parameter = (uint32)(sint32)(sint16)right->size;
    object->methods->impact(object, parameter, other->draw.position);
    return 0;
}
