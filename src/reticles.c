#include "psx.h"
#include "scene_actors.h"
#include "scene_models.h"
#include "game_time.h"
#include "game_trig.h"
#include "guidance.h"
#include "sound_voices.h"
#include "weapons.h"
#include <stdlib.h>
#include <string.h>

static ACTOR *find_mission_target(ACTOR *owner, uint16 *role)
{
    FUNCTION_MARKER(0x8006A258u, "1.EXE");
    MODEL_ANGLES angles;
    owner->methods->orientation(owner, &angles);
    uint32 heading = angles.y + 2048;
    const ACTOR_QUEUE *targets = visible_targets();
    ACTOR *best = NULL;
    sint32 distance = 27200;
    for (uint32 i = 0; i < targets->count; ++i)
    {
        ACTOR *candidate = targets->items[i].actor;
        if (!(candidate->flags & 2))
            continue;
        switch (candidate->kind & 127)
        {
            case 3:
            case 4:
            case 6:
            case 11:
            case 12:
            case 14:
                break;
            default:
                continue;
        }
        uint32 dx = candidate->draw.position[0] - owner->draw.position[0];
        uint32 dz = candidate->draw.position[2] - owner->draw.position[2];
        sint32 angle = (vector_bearing(dx, dz) - heading) & 4095;
        if (angle > 2048)
            angle -= 4096;
        if (angle <= -1024 || angle >= 1024)
            continue;
        sint32 length = (sint32)vector_length(dx, dz);
        if (!best || (length < distance && (!best->mission_role ||
            (best->mission_role == 1 && candidate->mission_role == 1) ||
            (best->mission_role == 2 && candidate->mission_role))))
        {
            best = candidate;
            distance = length;
        }
    }
    if (best)
        *role = best->mission_role;
    return best;
}

static void detach_lock(ACTOR *marker)
{
    ACTOR *target = marker->lock_target;
    if (!target)
        return;
    if (marker->draw.camera_aligned == 1 && scene_actors.locked_target == target)
        scene_actors.locked_target = NULL;
    --target->links;
    marker->lock_target = NULL;
    marker->block.target = NULL;
    release_object_block(&target->block);
}

static void reset_reticle(ACTOR *marker)
{
    FUNCTION_MARKER(0x8006E790u, "1.EXE");
    marker->draw.depth_bias = 0;
    marker->flags &= 0xFD;
    detach_lock(marker);
}

static void lock_reticle(ACTOR *marker, ACTOR *target, uint16 category)
{
    FUNCTION_MARKER(0x8006E7BCu, "1.EXE");
    marker->lock_target = target;
    ++target->links;
    retain_object_block(&target->block);
    marker->block.target = &target->block;
    marker->kind = (uint8)category;
}

static void rotate_reticle(ACTOR *marker, uint32 step)
{
    sint16 *roll = &marker->draw.rotation.coefficient[9];
    *roll += 10 * step;
    make_roll_rotation((uint32)*roll, &marker->draw.rotation);
}

static uint32 reticle_distance(ACTOR *marker, ACTOR *target, uint32 *delta)
{
    target_offset(marker->draw.position, target->draw.position, delta);
    return vector_length(vector_length(delta[0], delta[1]), delta[2]);
}

static void update_lock_ring(ACTOR *ring)
{
    FUNCTION_MARKER(0x8006E8A4u, "1.EXE");
    uint32 step = frame_ticks;
    if (ring->draw.camera_aligned & 128)
    {
        deactivate_actor(ring);
        return;
    }
    ring->kind -= step;
    if ((sint8)ring->kind > 0)
        return;
    ring->kind = 0;
    ring->flags |= 2;
    rotate_reticle(ring, step);
    uint32 delta[3];
    if (reticle_distance(ring, ring->owner, delta) >= 200 * step)
        move_along_offset(ring->draw.position, delta, 150 * step);
    else
    {
        memcpy(ring->draw.position, ring->owner->draw.position, sizeof(ring->draw.position));
        ring->draw.camera_aligned |= 128;
    }
}

static void create_lock_ring(ACTOR *marker, uint8 delay, uint16 category)
{
    FUNCTION_MARKER(0x8006E7D8u, "1.EXE");
    static const uint16 models[] = {177, 177, 211, 213};
    if (category >= 4)
        abort();
    ACTOR *ring = create_child_model(56, marker->lock_target);
    memcpy(ring->draw.position, marker->draw.position, sizeof(ring->draw.position));
    set_identity_rotation(&ring->draw.rotation);
    ring->draw.camera_aligned = 1;
    ring->update = update_lock_ring;
    ring->kind = delay;
    ring->draw.rotation.coefficient[9] = 0;
    ring->draw.model = scene_model_id(models[category]);
}

static uint16 reticle_model(uint8 category, uint32 locked)
{
    FUNCTION_MARKER(0x8006EA04u, "1.EXE");
    static const uint16 models[2][4] = {{212, 177, 211, 213}, {212, 178, 211, 215}};
    if (category >= 4)
        abort();
    return scene_model_id(models[locked][category]);
}

static void approach_lock(ACTOR *marker)
{
    FUNCTION_MARKER(0x8006EA48u, "1.EXE");
    uint32 step = frame_ticks, delta[3];
    ACTOR *target = marker->lock_target;
    if (reticle_distance(marker, target, delta) < 200 * step)
    {
        memcpy(marker->draw.position, target->draw.position, sizeof(marker->draw.position));
        marker->draw.depth_bias = 2;
        return;
    }
    rotate_reticle(marker, step);
    move_along_offset(marker->draw.position, delta, 150 * step);
    marker->draw.model = reticle_model(marker->kind, 0);
}

static void maintain_lock(ACTOR *marker, uint8 mode)
{
    FUNCTION_MARKER(0x8006EB64u, "1.EXE");
    ACTOR *target = marker->lock_target;
    sint32 distance = (sint32)target_distance(camera_view.pos, target->draw.position);
    if ((!target->health && mode != 4) || (target->flags & 10) != 10 || distance >= 12001)
    {
        reset_reticle(marker);
        return;
    }
    marker->draw.model = reticle_model(marker->kind, 1);
    if (marker->kind == 3)
        marker->draw.rotation.coefficient[9] = 0;
    rotate_reticle(marker, marker->kind == 3 ? 0 : frame_ticks);
    memcpy(marker->draw.position, target->draw.position, sizeof(marker->draw.position));
}

static void restart_lock(ACTOR *marker, ACTOR *nearby)
{
    FUNCTION_MARKER(0x8006EC70u, "1.EXE");
    if (!nearby || (sint32)target_distance(camera_view.pos, marker->lock_target->draw.position) >= 12001)
    {
        reset_reticle(marker);
        return;
    }
    marker->draw.depth_bias = 1;
    marker->draw.model = reticle_model(marker->kind, 0);
    sound_play(0, 2048, 255, NULL);
}

static void update_reticle(ACTOR *marker)
{
    FUNCTION_MARKER(0x8006ED00u, "1.EXE");
    if (!(marker->flags & 1))
    {
        detach_lock(marker);
        return;
    }
    uint8 mode = marker->draw.camera_aligned;
    ACTOR *current = marker->lock_target, *target;
    uint16 category = 0;
    if (mode == 4)
    {
        target = find_mission_target(marker->owner, &category);
        if (category == 2)
            category = 1;
        category += 2;
    }
    else
        target = camera_weapon_target(current, &category);
    switch (marker->draw.depth_bias)
    {
        case 0:
        {
            if (!target || (mode != 1 && !category))
                return;
            if ((sint32)target_distance(camera_view.pos, target->draw.position) >= 12001)
                return;
            memcpy(marker->draw.position, camera_view.pos, sizeof(marker->draw.position));
            marker->flags |= 2;
            lock_reticle(marker, target, category);
            marker->draw.depth_bias = 1;
            uint32 sound = 0;
            if (marker->kind == 1 || mode != 1)
            {
                sound = 27;
                create_lock_ring(marker, 6, category);
                create_lock_ring(marker, 12, category);
            }
            sound_play(sound, 2048, 255, NULL);
            approach_lock(marker);
            return;
        }
        case 1:
            approach_lock(marker);
            return;
        case 2:
            if (marker->kind == 1 || mode != 1)
                sound_play(28, 2048, 255, NULL);
            if (mode == 1)
                scene_actors.locked_target = current;
            marker->draw.depth_bias = 20;
            // fall through
        case 20:
        {
            if (current == target || !target)
            {
                maintain_lock(marker, mode);
                return;
            }
            sint32 player_distance = (sint32)target_distance(camera_view.pos, target->draw.position);
            sint32 current_distance = (sint32)target_distance(current->draw.position, target->draw.position);
            if (mode != 1 && category != 1 && mode != 4)
            {
                maintain_lock(marker, mode);
                return;
            }
            if ((mode == 1 && !marker->kind && category == 1) || player_distance < current_distance)
                reset_reticle(marker);
            else
            {
                marker->draw.depth_bias = 3;
                detach_lock(marker);
                lock_reticle(marker, target, category);
            }
            if (mode == 1)
                scene_actors.locked_target = NULL;
            return;
        }
        case 3:
            restart_lock(marker, target);
            return;
    }
}

static ACTOR *spawn_reticle(ACTOR *manager)
{
    FUNCTION_MARKER(0x8006E62Cu, "1.EXE");
    ACTOR *marker = create_child_model(56, manager->owner);
    memcpy(marker->draw.position, manager->draw.position, sizeof(marker->draw.position));
    set_identity_rotation(&marker->draw.rotation);
    marker->update = update_reticle;
    marker->draw.depth_bias = 0;
    marker->draw.rotation.coefficient[9] = 0;
    marker->kind = 0;
    return marker;
}

static void create_mission_reticle(ACTOR *manager)
{
    FUNCTION_MARKER(0x8006E5B4u, "1.EXE");
    ACTOR *marker = spawn_reticle(manager);
    marker->draw.camera_aligned = 4;
}

static ACTOR *create_weapon_reticle(ACTOR *manager)
{
    FUNCTION_MARKER(0x8006E5DCu, "1.EXE");
    ACTOR *marker = spawn_reticle(manager);
    marker->draw.camera_aligned = 2;
    return marker;
}

static ACTOR *create_homing_reticle(ACTOR *manager)
{
    FUNCTION_MARKER(0x8006E604u, "1.EXE");
    ACTOR *marker = spawn_reticle(manager);
    marker->draw.camera_aligned = 1;
    return marker;
}

static void update_weapon_reticle(ACTOR *manager)
{
    FUNCTION_MARKER(0x8006E520u, "1.EXE");
    uint32 group = selected_weapon_group();
    if (group == manager->kind)
        return;
    if (manager->reticle)
    {
        detach_lock(manager->reticle);
        deactivate_actor(manager->reticle);
    }
    if (group == 1)
        manager->reticle = create_weapon_reticle(manager);
    else if (group == 2)
        manager->reticle = create_homing_reticle(manager);
    else
        manager->reticle = NULL;
    manager->kind = (uint8)group;
}

void attach_reticles(ACTOR *owner)
{
    FUNCTION_MARKER(0x8006E490u, "1.EXE");
    ACTOR *manager = create_child_model(56, owner);
    manager->draw.depth_bias = 0;
    memcpy(manager->draw.position, owner->draw.position, sizeof(manager->draw.position));
    set_identity_rotation(&manager->draw.rotation);
    manager->draw.camera_aligned = 1;
    manager->update = update_weapon_reticle;
    manager->kind = 0;
    create_mission_reticle(manager);
    scene_actors.locked_target = NULL;
}
