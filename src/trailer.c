#include <stdlib.h>
#include <string.h>

#include "mission.h"
#include "actor_contacts.h"
#include "sprite_effects.h"
#include "collision_shapes.h"
#include "camera_view.h"
#include "game_trig.h"
#include "player_state.h"
#include "scene_models.h"
#include "psx.h"

static sint32 hitch_angle_delta(uint32 val)
{
    val &= 0xFFF;
    if (val >= 0x801)
        val |= 0xF000;
    return (sint16)val;
}

static uint32 damp_hitch_motion(uint32 val)
{
    return (sint32)(117 * ((uint32)((sint32)(val << 16) >> 8))) >> 16;
}

static ACTOR *trailer_owner(const ACTOR *actor)
{
    return mission_actor((sint16)actor->tow_vehicle_id);
}

static uint32 trailer_speed(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052E88, "1.EXE");
    ACTOR *owner = trailer_owner(actor);
    return owner->methods->speed(owner);
}

static void trailer_vel(ACTOR *actor, WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80052ED4, "1.EXE");
    ACTOR *owner = trailer_owner(actor);
    owner->methods->vel(owner, motion);
}

static uint32 trailer_heading(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052F20, "1.EXE");
    return ((sint16)vector_bearing(actor->trailer.dx, actor->trailer.dz));
}

static uint32 trailer_inclination(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052F54, "1.EXE");
    return ((sint16)vector_bearing(actor->trailer.dx, actor->trailer.dz));
}

static void trailer_orientation(ACTOR *actor, MODEL_ANGLES *angles)
{
    FUNCTION_MARKER(0x80052F88, "1.EXE");
    *angles = (MODEL_ANGLES){0};
}

static void apply_trailer_vel(ACTOR *actor, const WORLD_VECTOR *motion)
{
    FUNCTION_MARKER(0x80052F98, "1.EXE");
    actor->trailer.dx = (sint16)(motion->ux >> 16);
    actor->trailer.dz = (sint16)(motion->uz >> 16);
}

static const ACTOR_METHODS trailer_methods = {.speed = trailer_speed, .vel = trailer_vel, .heading = trailer_heading, .inclination = trailer_inclination, .orientation = trailer_orientation, .apply_vel = apply_trailer_vel};

static void reflect_trailer(ACTOR *actor, ACTOR *owner, const WORLD_VECTOR *n, const WORLD_VECTOR *proposed)
{
    uint32 x = (0u - actor->trailer.dx) << 16;
    uint32 z = (0u - actor->trailer.dz) << 16;
    reflect_motion(n->ux, n->uz, &x, &z);
    actor->trailer.dx = (sint16)((0 - x) >> 16);
    actor->trailer.dz = (sint16)((0 - z) >> 16);
    owner->draw.pos.ux += actor->draw.pos.ux - proposed->ux;
    owner->draw.pos.uz += actor->draw.pos.uz - proposed->uz;
    WORLD_VECTOR motion;
    owner->methods->vel(owner, &motion);
    reflect_motion(n->ux, n->uz, &motion.ux, &motion.uz);
    owner->methods->apply_vel(owner, &motion);
}

static void update_trailer(ACTOR *actor)
{
    FUNCTION_MARKER(0x80052FB0, "1.EXE");
    ACTOR *owner = trailer_owner(actor);
    WORLD_VECTOR *pos = &actor->draw.pos;
    WORLD_VECTOR initial;
    initial = *pos;
    actor->flags = actor->flags & 0xF9 | owner->flags & 10;
    if (!(actor->flags & 2))
        return;

    SHORT_POINT hitch = {.z = actor->trailer.distance};
    WORLD_VECTOR hitch_offset, rotated;
    camera_rotate_offset(&owner->draw.rot, &hitch, &hitch_offset);
    uint32 dx = owner->draw.pos.ux + hitch_offset.ux - actor->trailer.dx - pos->ux;
    uint32 dz = owner->draw.pos.uz + hitch_offset.uz - actor->trailer.dz - pos->uz;
    uint32 heading = vector_bearing(0 - hitch_offset.ux, 0 - hitch_offset.uz);
    camera_rotate_offset(&owner->draw.rot, &hitch, &hitch_offset);
    uint32 desired = vector_bearing(dx, dz) + 2048;
    sint32 delta = hitch_angle_delta(heading - desired);
    if (abs(delta) < 1024)
        desired = delta > 0 ? heading - 1024 : heading + 1024;
    delta = hitch_angle_delta(desired - actor->trailer.heading);
    actor->trailer.heading = (uint16)desired;
    actor->trailer.angular = (sint16)((actor->trailer.angular - delta) >> 1);

    SHORT_POINT outline[8];
    WHEEL_GROUND ground;
    uint32 shape = col_shape_id(actor->draw.model);
    build_col_outline(actor, outline, shape);
    sample_wheel_ground(actor, &ground, outline, 0);
    update_wheel_targets(actor, &ground);
    sint16 heights[4] = {0};
    uint32 speed = vector_len(actor->trailer.dx, actor->trailer.dz);
    update_suspension(actor, speed << 8, heights);
    const COLLISION_SHAPE *physical = col_shape(shape);
    uint32 pitch = vector_bearing(owner->draw.pos.uy - hitch_offset.uy - ((heights[0] + heights[1]) >> 1), physical->len);
    uint32 roll = vector_bearing(heights[1] - heights[0], physical->width);
    make_scene_rot(pitch, ((sint16)desired), roll, &actor->draw.rot);
    hitch.z = (sint16)-actor->trailer.offset;
    camera_rotate_offset(&actor->draw.rot, &hitch, &rotated);

    WORLD_VECTOR prev, proposed;
    prev = *pos;
    for (int i = 0; i < 3; ++i)
    {
        pos->axis[i] = owner->draw.pos.axis[i] + hitch_offset.axis[i] - rotated.axis[i];
    }
    dz = (sint32)(pos->uz - prev.uz) >> 1;
    actor->trailer.dx = (sint16)damp_hitch_motion(actor->trailer.dx + ((sint32)(pos->ux - prev.ux) >> 1));
    sint32 motion_z = damp_hitch_motion(actor->trailer.dz + dz);
    actor->trailer.dz = (sint16)motion_z;
    if (abs(actor->trailer.dx) < 6 && abs(motion_z) < 6)
    {
        actor->trailer.dx = 0;
        actor->trailer.dz = 0;
    }
    proposed = *pos;
    WALL_CONTACTS hits;
    uint32 last = sweep_vehicle(&hits, &prev, pos, outline);
    if (last && last <= 8)
        reflect_trailer(actor, owner, &hits.n[last - 1], &proposed);
    queue_actor_contact(actor, physical->height, 9, 1, &initial);
    if (!owner->health)
    {
        actor->trigger = 9;
        actor->health = 0;
        actor->kind = 2;
        start_wreck_motion(actor);
        spr_start_actor_fire(actor);
    }
}

void attach_trailer(ACTOR *actor, uint16 model, uint16 distance, uint16 offset, sint16 owner_id)
{
    FUNCTION_MARKER(0x800535DC, "1.EXE");
    ACTOR *child = create_model_actor(148);
    child->draw.depth_bias = 8;
    child->owner = actor;
    retain_object_block(&actor->block);
    child->block.retained = &actor->block;
    child->flags = child->flags & 0xF5 | actor->flags & 10;
    child->update = update_trailer;
    child->draw.model = scene_model_id(((sint16)model));
    child->methods = &trailer_methods;
    child->trigger = 9;
    child->kind = actor->kind;
    child->draw.rot = actor->draw.rot;
    SHORT_POINT hitch = {.z = (sint16)(distance + offset)};
    WORLD_VECTOR initial;
    camera_rotate_offset(&actor->draw.rot, &hitch, &initial);
    child->draw.pos.ux = actor->draw.pos.ux + initial.ux;
    child->draw.pos.uy = actor->draw.pos.uy;
    child->draw.pos.uz = actor->draw.pos.uz + initial.uz;
    child->tow_vehicle_id = owner_id;
    child->trailer.heading = (uint16)vector_bearing(0 - initial.ux, 0 - initial.uz);
    child->trailer.angular = 2048;
    child->trailer.distance = distance;
    child->trailer.offset = offset;
    reset_wheel_contacts(child);
}
