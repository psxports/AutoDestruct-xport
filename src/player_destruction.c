#include <stdlib.h>

#include "psx.h"
#include "camera_view.h"
#include "mission.h"
#include "actor_contacts.h"
#include "sound_voices.h"
#include "collision_shapes.h"
#include "game_time.h"
#include "player_state.h"

void sink_player_vehicle(ACTOR *actor)
{
    FUNCTION_MARKER(0x80026F98, "1.EXE");
    actor->update = idle_actor;
    camera_control.prev_mode = camera_control.follow.mode;
    raise_camera_mode(2);
    player_state.smoke = 0;
    actor->trail_emitter = NULL;
    sound_stop_voice(vehicle_audio.engine);
    sound_stop_voice(vehicle_audio.skid);
    mission_result = 3;
    actor->vehicle.dx = actor->vehicle.dz = 0;
    queue_message(actor->events[1], actor->mission_id, 1);
    player_state.show_wheels = 0;
}

static void update_destroyed_player(ACTOR *actor)
{
    FUNCTION_MARKER(0x80028E98, "1.EXE");
    if (actor->vehicle.impulse_ticks > 0)
    {
        uint32 reason = player_state.loss_reason;
        if (reason >= 4)
            abort();
        mission_result = reason == 2 ? 2 : 3;
        queue_message(actor->events[reason], actor->mission_id, (uint8)reason);
    }
    else
        actor->vehicle.impulse_ticks -= (sint16)frame_ticks;
    const COLLISION_SHAPE *shape = col_shape(col_shape_id(actor->draw.model));
    queue_actor_contact(actor, shape->height, 0, 1, &actor->vehicle.prev);
    update_player_wheels(mission_targets.player);
}

void destroy_player_vehicle(ACTOR *actor, uint32 reason)
{
    FUNCTION_MARKER(0x80028F78, "1.EXE");
    actor->update = update_destroyed_player;
    player_state.loss_reason = reason;
    actor->methods = &player_methods;
    actor->trigger = 0;
    actor->vehicle.impulse_ticks = (sint16)(5 * simulation_rate);
    sound_stop_voice(vehicle_audio.engine);
    sound_stop_voice(vehicle_audio.skid);
    actor->vehicle.speed = actor->vehicle.dx = actor->vehicle.dz = 0;
    if (wheels_in_water(&player_ground, 0) && !actor->mission_role)
        sink_player_vehicle(actor);
}
