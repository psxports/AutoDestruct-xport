#ifndef MAP_OBJECTS_H
#define MAP_OBJECTS_H

#include "camera_view.h"
#include "impact_sound.h"

uint32 resolve_ground_contact(const WORLD_VECTOR *prev, WORLD_VECTOR *pos);
uint32 terrain_pair_flags(const WORLD_VECTOR *origin, const WORLD_VECTOR *dest);
uint32 terrain_band_contact(const WORLD_VECTOR *pos, SHORT_VECTOR *n, uint16 mode, uint16 *vertical);
uint32 terrain_height(const WORLD_VECTOR *pos, SHORT_VECTOR *n, uint16 *tag, IMPACT_SOUND *sound);

enum
{
    REMOVED_PLACEMENT = 0x7FFF
};

typedef struct
{
    uint16 type;
    uint16 x_flags;
    uint16 z_flags;
    uint16 height;
} MAP_PLACEMENT;

typedef struct
{
    uint16 placements[2];
    uint16 first_band_word;
    uint16 effect_head;
} MAP_CELL;

typedef struct
{
    uint16 height_flags;
    uint16 walls;
    uint16 surfaces;
} TERRAIN_BAND;

typedef struct
{
    sint16 x, z;
} TERRAIN_POINT;

typedef struct
{
    uint16 bottom, top;
    TERRAIN_POINT corners[4];
} TERRAIN_WALL;

typedef struct
{
    sint16 x, height, z;
    TERRAIN_POINT corners[3];
    sint16 nx, ny, nz;
    uint16 flags;
    uint16 reserved;
} TERRAIN_SURFACE;

typedef struct
{
    sint16 kind;
    uint16 x, z, reserved;
} MAP_MARKER;

typedef struct
{
    uint32 pos;
    uint32 orientation;
    uint32 links;
} MAP_EFFECT;

typedef struct
{
    MAP_EFFECT *effects;
    const uint32 *map_number;
    uint16 disabled_ids[4095];
    uint32 disabled_count;
    uint32 number;
    const MAP_MARKER *markers;
    uint32 marker_count;
    uint32 effect_count;
    const uint16 *effect_models;
    uint32 effect_model_count;
    const uint8 *probe_mask;
    const TERRAIN_WALL *walls;
    const TERRAIN_SURFACE *surfaces;
    const uint16 *wall_lists;
    const uint16 *surface_lists;
    uint32 impact_pitch_base;
    MAP_CELL *cells;
    const TERRAIN_BAND *bands;
    const MAP_PLACEMENT *recs;
    uint16 *lists;
    const uint16 *removable_types;
    const uint16 *spawn_types;
    uint32 rec_count;
    uint32 list_words;
} MAP_OBJECTS;

extern MAP_OBJECTS map_objects;

MAP_EFFECT *map_effect(uint32 id);
struct ACTOR;
struct ACTOR *create_map_prop(const MAP_EFFECT *rec, uint32 x, uint32 z, uint32 budget);
uint32 map_effect_id(const MAP_EFFECT *effect);
void disable_map_effect(uint32 id);
void restore_map_effects(void);
uint16 move_map_effect(struct ACTOR *actor, MODEL_ANGLES angles);
void settle_map_prop(struct ACTOR *actor);
void attach_prop_rotor(struct ACTOR *actor, uint32 yaw);
void attach_level_rotor(struct ACTOR *actor, uint32 yaw);
void scatter_fragments(struct ACTOR *actor);
void drift_fragments(struct ACTOR *actor);
void spawn_level_yaw_effect(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z);
uint16 map_effect_model(uint32 idx);
uint32 marker_bearing(uint32 kind);
uint32 map_probe_enabled(sint32 cell);
void set_map_probe_offset(SHORT_POINT *vector);
void draw_map_markers(void);
MAP_CELL *map_cell_at(uint32 idx);
const TERRAIN_BAND *first_terrain_band(uint32 cell);
const TERRAIN_BAND *select_terrain_band(const TERRAIN_BAND *band, uint32 height);
uint32 placement_list_count(uint32 list_start);
void bind_map_objects(void *section, uint32 bytes, uint32 res);

void spawn_rising_plume(const MAP_EFFECT *a1, uint32 a2, uint32 a3);
void spawn_directed_plume(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z);
void spawn_map_fire(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z);
void spawn_map_fountain(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z);
void spawn_firework_launcher(const MAP_EFFECT *rec, uint32 base_x, uint32 base_z);
void spawn_map_sound(const MAP_EFFECT *a0, uint32 a1, uint32 a2);

void spawn_swivel(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_narrow_swivel(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_rolling_model(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_rocking_model(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_barrier(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_floating_model(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_map_turret(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_breakable_prop(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_breakable_fountain(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_scattering_prop(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_drifting_prop(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_light_prop(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_movable_prop(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_movable_with_impact_sound(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_movable_without_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_movable_flame(const MAP_EFFECT *rec, uint32 x, uint32 z);
void spawn_movable_rotor(const MAP_EFFECT *rec, uint32 x, uint32 z);
#endif
