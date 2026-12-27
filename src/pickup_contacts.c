#include "psx.h"
#include "actor_contacts.h"

static uint32 pickup_within_range(uint32 origin_coord, uint32 target_coord, sint32 limit)
{
    sint32 difference = origin_coord - target_coord;
    if (difference < 0)
        difference = target_coord - origin_coord;
    return difference < limit;
}

uint32 collide_pickup(const CONTACT *left, const CONTACT *right)
{
    ACTOR *object = left->actor, *other = right->actor;
    FUNCTION_MARKER(0x8002E190, "1.EXE");
    if (!pickup_within_range(other->draw.pos.ux, object->draw.pos.ux, 301) || !pickup_within_range(other->draw.pos.uz, object->draw.pos.uz, 301) || !pickup_within_range(other->draw.pos.uy, object->draw.pos.uy, 257))
        return 0;
    object->methods->impact(object, ((uint32)(sint16)right->size), &other->draw.pos);
    return 0;
}
