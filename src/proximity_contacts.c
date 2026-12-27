#include "psx.h"
#include "actor_contacts.h"

static uint32 proximity_within(uint32 origin_coord, uint32 target_coord)
{
    sint32 difference = origin_coord - target_coord;
    if (difference < 0)
        difference = target_coord - origin_coord;
    return difference < 257;
}

uint32 collide_proximity(const CONTACT *left, const CONTACT *right)
{
    ACTOR *object = left->actor, *other = right->actor;
    FUNCTION_MARKER(0x8002E250, "1.EXE");
    if (!proximity_within(object->draw.pos.ux, other->draw.pos.ux) || !proximity_within(object->draw.pos.uz, other->draw.pos.uz) || !proximity_within(object->draw.pos.uy, other->draw.pos.uy))
        return 0;
    damage_vehicle(object, other, right->category);
    return 0;
}
