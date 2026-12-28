#ifndef AD_HD_H
#define AD_HD_H

#include "scene_models.h"
#include "vid.h"

typedef struct
{
    VID_VERTEX16 *vertices;
    uint32 *indices;
    uint32 vertex_count, index_count;
} HD_MESH;

void hd_model_mesh(const MODEL_ENTRY *model, HD_MESH *mesh);
void hd_mesh_free(HD_MESH *mesh);
void hd_install(void);
void hd_release_scene(void);
sint32 hd_frame_active(void);
void hd_capture_world(void);
void hd_capture_preview(uint16 id, const GAME_TRANSFORM *transform, sint32 x, sint32 y, sint32 projection);
void hd_backdrop(uint32 color);
void hd_ui_begin(uint32 page, uint32 clear);
void hd_present(void);
void hd_credit_begin(uint32 page, uint32 width);
void hd_hud_range(const void *start, const void *end);
void hd_repeat(void);
void hd_reset_history(void);

#endif
