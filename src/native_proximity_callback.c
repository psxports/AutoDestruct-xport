#include "actor_contacts.h"
#include "native_call_dispatch.h"

static uint32 proximity_within(uint32 first, uint32 second)
{
    uint32 difference = first - second;
    if ((sint32)difference < 0)
        difference = second - first;
    return (sint32)difference < 257;
}

uint32 collide_proximity(const CONTACT *left, const CONTACT *right)
{
    ACTOR *object = left->actor, *other = right->actor;
    FUNCTION_MARKER(0x8002E250, "1.EXE");
    if (!proximity_within(object->draw.position[0], other->draw.position[0]))
        return 0;
    if (!proximity_within(object->draw.position[2], other->draw.position[2]))
        return 0;
    if (!proximity_within(object->draw.position[1], other->draw.position[1]))
        return 0;
    return sub_8002AA2C(object, other, right->category);
}
