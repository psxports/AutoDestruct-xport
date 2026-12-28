PROJECT_ROOT := ../../..
SHORT_NAME := AD
FULL_NAME := Auto Destruct
APP_SOURCES := \
	../../../src/actor_animation.c \
	../../../src/actor_contacts.c \
	../../../src/actor_faces.c \
	../../../src/actor_steering.c \
	../../../src/ambient_spawn.c \
	../../../src/analog_calibration.c \
	../../../src/billboards.c \
	../../../src/button_repeat.c \
	../../../src/camera_follow.c \
	../../../src/camera_modes.c \
	../../../src/camera_view.c \
	../../../src/collision_shapes.c \
	../../../src/controller.c \
	../../../src/credit_audio.c \
	../../../src/credits.c \
	../../../src/data_cd.c \
	../../../src/debug_memory.c \
	../../../src/drive_loop.c \
	../../../src/drive_scene.c \
	../../../src/frame_events.c \
	../../../src/front_end.c \
	../../../src/game_data.c \
	../../../src/game_display.c \
	../../../src/hd.c \
	../../../src/game_main.c \
	../../../src/game_random.c \
	../../../src/game_save.c \
	../../../src/game_text.c \
	../../../src/game_time.c \
	../../../src/game_trig.c \
	../../../src/ground_effects.c \
	../../../src/guidance.c \
	../../../src/hud.c \
	../../../src/impact_sound.c \
	../../../src/laser_beams.c \
	../../../src/level_load.c \
	../../../src/map_effect_particles.c \
	../../../src/map_effect_physics.c \
	../../../src/map_effect_records.c \
	../../../src/map_emitters.c \
	../../../src/map_faces.c \
	../../../src/map_interactive_effects.c \
	../../../src/map_markers.c \
	../../../src/map_objects.c \
	../../../src/map_window.c \
	../../../src/menu.c \
	../../../src/menu_unlocks.c \
	../../../src/message_view.c \
	../../../src/missiles.c \
	../../../src/mission.c \
	../../../src/mission_messages.c \
	../../../src/mission_pickups.c \
	../../../src/mission_targets.c \
	../../../src/mission_triggers.c \
	../../../src/mission_vehicles.c \
	../../../src/mission_walkers.c \
	../../../src/model_faces.c \
	../../../src/model_render.c \
	../../../src/model_subdivision.c \
	../../../src/motion_angles.c \
	../../../src/object_heap.c \
	../../../src/pickup_contacts.c \
	../../../src/placement_effect.c \
	../../../src/player_destruction.c \
	../../../src/player_drive.c \
	../../../src/player_frame.c \
	../../../src/player_state.c \
	../../../src/player_vehicle.c \
	../../../src/progress_code.c \
	../../../src/projectile_bounces.c \
	../../../src/projectile_hits.c \
	../../../src/projectile_motion.c \
	../../../src/projectiles.c \
	../../../src/proximity_contacts.c \
	../../../src/radio.c \
	../../../src/reticles.c \
	../../../src/road_network.c \
	../../../src/scene_actors.c \
	../../../src/scene_lighting.c \
	../../../src/scene_memory.c \
	../../../src/scene_models.c \
	../../../src/scene_render.c \
	../../../src/screen_sprites.c \
	../../../src/segment_collision.c \
	../../../src/sinking.c \
	../../../src/sound_bank.c \
	../../../src/sound_voices.c \
	../../../src/split_faces.c \
	../../../src/sprite_effects.c \
	../../../src/sun.c \
	../../../src/suspension.c \
	../../../src/target_indicator.c \
	../../../src/time_trial.c \
	../../../src/traffic.c \
	../../../src/trailer.c \
	../../../src/vehicle_activation.c \
	../../../src/vehicle_ai.c \
	../../../src/vehicle_collision.c \
	../../../src/vehicle_motion.c \
	../../../src/vehicle_pairs.c \
	../../../src/vehicle_routes.c \
	../../../src/vehicle_slide.c \
	../../../src/vehicle_transfer.c \
	../../../src/weapons.c \
	../../../src/wreck_contacts.c \
	../../../src/wreck_motion.c \
	../../../src/wreck_update.c \
	../../../src/xa_playback.c
APP_DEFINES := -DFIELD_RATE=60 -DXPORT_NATIVE_GPU_CD -DWND_TITLE=\"AD\" -DWND_WIDTH=960 -DWND_HEIGHT=720
ifneq ($(CONFIG),Debug)
# omit diagnostic call markers and compiler debug information from release
APP_DEFINES += -DXPORT_DISABLE_FUNCTION_MARKERS
APP_COMPILE_FLAGS += -g0
APP_LINK_FLAGS += -g0 -sASSERTIONS=0 -sEMIT_PRODUCERS_SECTION=0
endif
WEB_PACKAGER_FLAGS := --include-str DATA/LANGUAGE/00.STR
WEB_EXCLUDE_FILES := DATA/BOOT/1.EXE DATA/LANGUAGE/00.EXE DATA/1.EXE DATA/SLUS_005.22 DATA/XA/*.XA DATA/XA/ATUL3.WAV
include ../../../../xport/src/platform/web/Makefile
