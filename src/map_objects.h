#ifndef AD_MAP_OBJECTS_H
#define AD_MAP_OBJECTS_H

#include "camera_view.h"
#include "native_impact_sound.h"

uint32 resolve_ground_contact(const uint32 *previous, uint32 *position);
uint32 terrain_pair_flags(const uint32 *origin, const uint32 *dest);
uint32 terrain_band_contact(const uint32 *position, sint16 *normal, uint16 mode, uint16 *vertical);
uint32 terrain_height(const uint32 *position, sint16 *normal, uint16 *tag, IMPACT_SOUND *sound);

enum { REMOVED_PLACEMENT = 0x7FFF };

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
    uint32 position;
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
    const MAP_PLACEMENT *records;
    uint16 *lists;
    const uint16 *removable_types;
    const uint16 *spawn_types;
    uint32 record_count;
    uint32 list_words;
} MAP_OBJECTS;

extern MAP_OBJECTS map_objects;

MAP_EFFECT *map_effect(uint32 id);
uint32 map_effect_id(const MAP_EFFECT *effect);
void disable_map_effect(uint32 id);
void restore_map_effects(void);
uint32 move_map_effect(uint32 id, uint32 object, uint32 previous_tile, uint32 angles);
uint32 spawn_level_yaw_effect(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint16 map_effect_model(uint32 index);
uint32 marker_bearing(uint32 kind);
uint32 map_probe_enabled(sint32 cell);
void set_map_probe_offset(SHORT_POINT *vector);
void draw_map_markers(void);
MAP_CELL *map_cell_at(uint32 index);
const TERRAIN_BAND *first_terrain_band(uint32 cell);
const TERRAIN_BAND *select_terrain_band(const TERRAIN_BAND *band, uint32 height);
uint32 placement_list_count(uint32 first);
void bind_map_objects(void *section, uint32 bytes, uint32 resource);

uint32 spawn_rising_plume(const MAP_EFFECT *a1, uint32 a2, uint32 a3);
uint32 sub_80066090(const MAP_EFFECT *a0, uint32 a1, uint32 a2);
uint32 sub_80066958(const MAP_EFFECT *descriptor, uint32 x, uint32 z);
uint32 sub_8006623C(const MAP_EFFECT *a0, uint32 a1, uint32 a2);
uint32 sub_80067140(const MAP_EFFECT *a0, uint32 a1, uint32 a2);
uint32 sub_80067F70(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80067FBC(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80067F94(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80068B64(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80068BC0(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_800689DC(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_800660B0(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 spawn_directed_plume(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80068C44(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80068084(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 spawn_map_fire(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80067ED0(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80067200(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80068B94(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 spawn_map_fountain(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 spawn_firework_launcher(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 spawn_map_sound(const MAP_EFFECT *a0, uint32 a1, uint32 a2);
uint32 sub_8006909C(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_8006946C(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_80066984(const MAP_EFFECT *a1, uint32 a2, uint32 a3);
uint32 sub_80067D7C(const MAP_EFFECT *record, uint32 base_x, uint32 base_z);
uint32 sub_800660D0(const MAP_EFFECT *a0, uint32 a1, uint32 a2, uint32 a3);
uint32 sub_80067390(const MAP_EFFECT *a0, uint32 a1, uint32 a2, uint32 a3);
uint32 sub_80067284(const MAP_EFFECT *record, uint32 base_x, uint32 base_z, uint32 speed);

#endif
