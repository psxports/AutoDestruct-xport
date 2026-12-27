#ifndef SCENE_MODELS_H
#define SCENE_MODELS_H

#include "camera_view.h"

typedef struct
{
    uint32 offset, count;
} MODEL_ENTRY;

typedef union
{
    sint16 axis[4];
    uint32 words[2];
} MODEL_VERTEX;

typedef struct
{
    const MODEL_VERTEX *items;
    uint32 count;
} MODEL_VERTICES;

typedef struct
{
    MODEL_VERTICES vertices;
    uint32 count;
    uint32 anim;
    uint32 *data;
    MODEL_ENTRY *entries;
    const uint16 *ids;
} SCENE_MODELS;

extern SCENE_MODELS scene_models;
extern GAME_TRANSFORM background_model;
extern uint16 background_model_id;

void initialize_background_model(void);
void pos_background_model(void);

void bind_scene_models(uint8 *section, uint32 id_bytes, uint32 bytes);
void prepare_scene_models(void);
void set_preview_pal(void);
void reset_model_anim(void);
void advance_model_anim(void);
uint16 scene_model_id(uint32 idx);
const MODEL_ENTRY *scene_model(uint32 id);
const uint32 *model_packets(const MODEL_ENTRY *model);

typedef struct
{
    WORLD_VECTOR pos;
    MODEL_ANGLES angles;
} MODEL_PREVIEW;

typedef struct
{
    MODEL_PREVIEW hud;
    uint32 gate, step;
    uint16 menu_yaw;
    uint16 target_yaw;
    uint32 remaining, elapsed, last_x, last_z;
} PREVIEW_STATE;

extern PREVIEW_STATE previews;

void draw_target_indicator(void);
void reset_target_indicator(void);
uint32 draw_hud_model(void);
uint32 draw_model_preview(const MODEL_PREVIEW *preview, uint16 id, uint32 *ordering, uint32 detail, uint32 scr_x, uint32 scr_y);

#endif
