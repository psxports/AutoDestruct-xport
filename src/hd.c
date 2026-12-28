#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "hd.h"
#include "model_render.h"
#include "game_display.h"
#include "map_objects.h"
#include "map_window.h"
#include "scene_actors.h"
#include "sprite_effects.h"
#include "scene_lighting.h"
#include "psx_gpu.h"
#include "vid_psx_sampling.h"
#include "vid_reflection.h"
#include "vid_shadow.h"
#include "hd_flares.h"
#include "sun.h"
#include "player_state.h"
#include "drive_loop.h"
#include "game_time.h"

typedef struct
{
    const uint16 *points;
    const LIT_CORNER *corners;
    const uint32 *uv;
    uint32 color, count, kind;
    uint16 normal, radius, center;
} HD_FACE;

static void hd_append_face(HD_MESH *mesh, const HD_FACE *face)
{
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    uint32 first = mesh->vertex_count;
    uint32 count = face->count == 3 ? 3 : 6;
    mesh->vertex_count += face->count;
    mesh->index_count += count;
    if (!mesh->vertices)
        return;

    uint32 left = 255, top = 255, right = 0, bottom = 0;
    for (uint32 i = 0; i < face->count; ++i)
    {
        VID_VERTEX16 *v = &mesh->vertices[first + i];
        uint32 point = face->corners ? face->corners[i].point : face->points ? face->points[i] : face->center;
        uint32 normal = face->corners ? face->corners[i].n : face->normal;
        memcpy(v->pos, model_vertex(scene_models.vertices, point)->axis, 3 * sizeof(sint16));
        if (normal != 65535)
        {
            memcpy(v->n, model_vertex(scene_models.vertices, normal)->axis, 3 * sizeof(sint16));
        }
        v->pos[3] = (sint16)face->kind;
        v->n[3] = (sint16)i;
        v->extra[0] = (float)face->radius;
        memcpy(v->color, &face->color, sizeof(v->color));
        if (face->uv)
        {
            uint32 u = face->uv[i] & 255, t = face->uv[i] >> 8 & 255;
            v->tex[0] = (uint16)(face->uv[1] >> 16);
            v->tex[1] = (uint16)(face->uv[0] >> 16);
            v->uv[0] = (sint16)u;
            v->uv[1] = (sint16)t;
            left = u < left ? u : left;
            top = t < top ? t : top;
            right = u > right ? u : right;
            bottom = t > bottom ? t : bottom;
        }
    }
    if (face->uv)
    {
        for (uint32 i = 0; i < face->count; ++i)
        {
            VID_VERTEX16 *v = &mesh->vertices[first + i];
            v->rect[0] = (uint16)left;
            v->rect[1] = (uint16)top;
            v->tex[2] = (uint16)(right - left + 1);
            v->tex[3] = (uint16)(bottom - top + 1);
        }
    }
    for (uint32 i = 0; i < count; ++i)
    {
        mesh->indices[mesh->index_count - count + i] = first + order[i];
    }
}

// read validated source groups before projection, clipping and affine subdivision
static void hd_read_model(const MODEL_ENTRY *model, HD_MESH *mesh)
{
    const uint32 *src = model_packets(model);
    uint32 remaining = model->count;
    while (remaining)
    {
        uint32 kind = *src >> 24, count = *src & 2047, words = (*src >> 12 & 4095) + 1;
        remaining -= count;
        for (uint32 i = 0; i < count; ++i)
        {
            HD_FACE face = {.kind = kind, .normal = 65535, .count = 4, .color = 0x808080};
            switch (kind)
            {
                case 1:
                case 3:
                case 16:
                    face.count = kind == 1 ? 3 : 4;
                    face.color = src[1];
                    face.normal = (uint16)src[2];
                    face.points = (const uint16 *)(src + 2) + 1;
                    break;
                case 2:
                case 14:
                    face.count = 3;
                    face.uv = src + 1;
                    face.normal = (uint16)src[4];
                    face.points = (const uint16 *)(src + 4) + 1;
                    break;
                case 4:
                case 15:
                    face.uv = src + 1;
                    face.normal = (uint16)src[5];
                    face.points = (const uint16 *)(src + 5) + 1;
                    break;
                case 5:
                case 12:
                    face.count = 3;
                    face.uv = src + 1;
                    face.color = src[4];
                    face.points = (const uint16 *)(src + 5);
                    break;
                case 6:
                case 7:
                case 13:
                    face.uv = src + 1;
                    face.color = src[5];
                    face.points = (const uint16 *)(src + 6);
                    break;
                case 8:
                case 10:
                    face.count = kind == 8 ? 3 : 4;
                    face.color = src[1];
                    face.corners = (const LIT_CORNER *)(src + 2);
                    break;
                case 9:
                case 11:
                case 19:
                case 20:
                    face.count = kind == 9 || kind == 19 ? 3 : 4;
                    face.uv = src + 1;
                    face.corners = (const LIT_CORNER *)(src + 1 + face.count);
                    break;
                case 17:
                case 18:
                    face.uv = src + 1;
                    face.color = src[5];
                    face.radius = (uint16)(src[3] >> 16);
                    face.center = (uint16)(src[4] >> 16);
                    break;
                case 24:
                {
                    const MODEL_STRIP *strip = (const MODEL_STRIP *)src;
                    words = (*src >> 12 & 4095) + 1;
                    face.uv = strip->uv;
                    for (uint32 part = 0; part < (words - 5) / 3; ++part)
                    {
                        face.normal = strip->faces[part].n;
                        face.points = strip->faces[part].point;
                        hd_append_face(mesh, &face);
                    }
                    break;
                }
                default:
                    abort();
            }
            if (kind != 24)
                hd_append_face(mesh, &face);
            src += words;
        }
    }
}

void hd_model_mesh(const MODEL_ENTRY *model, HD_MESH *mesh)
{
    HD_MESH size = {0};
    hd_read_model(model, &size);
    *mesh = (HD_MESH){.vertices = calloc(size.vertex_count, sizeof(VID_VERTEX16)), .indices = calloc(size.index_count, sizeof(uint32))};
    if (!mesh->vertices || !mesh->indices)
        abort();
    hd_read_model(model, mesh);
}

void hd_mesh_free(HD_MESH *mesh)
{
    free(mesh->vertices);
    free(mesh->indices);
    *mesh = (HD_MESH){0};
}

typedef struct
{
    uint32 offset, count;
    float radius;
    uint32 blend_mask;
    VID_GEOMETRY *geometry;
    VID_INDEX *indices;
} HD_MODEL;

typedef struct
{
    HD_MODEL model;
    sint32 tile;
    uint32 layer, count, offsets[CELL_PLACEMENT_LIMIT];
    VISIBLE_PLACEMENT entries[CELL_PLACEMENT_LIMIT];
} HD_CELL;

typedef struct
{
    HD_MODEL *model;
    // object and view rows, lighting matrices, ambient/type, fog, projection, sprite and clip
    float params[17][4];
    uint32 owner;
    uintptr part;
    sint32 prior;
} HD_DRAW;

typedef struct
{
    uint32 first, count, blend;
    float clip[4];
} HD_BATCH;

static struct
{
    XportCleanup previous;
    sint32 latched, active;
    uint32 clear, backdrop, page, version, width, height;
    uintptr hud_start, hud_end;
    uint32 has_hud;
    VID_TEXTURE *vram;
    VID_SHADER *world_shader, *ui_shader;
    VID_MATERIAL *world, *sky, *ui[5], *marker[4];
    VID_MATERIAL *caster, *receiver, *paint, *effect[4];
    VID_SHADER *receiver_shader, *paint_shader;
    VID_TARGET *cube, *shadows, *scene;
    VID_SHADER *resolve_shader;
    VID_MATERIAL *track, *track_effect[4];
    VID_MATERIAL *ghosts;
    HD_FLARES *flares;
    SUN_VIEW sun;
    VID_GEOMETRY *sun_mesh;
    float sun_uv[4];
    sint32 sun_present, sun_visible;
    uint64 stamp;
    HD_CELL cells[196];
    uint32 vehicle, vehicle_owner;
    uint32 shots[4], shot_count;
    float flash[4], directions[4][4];
    HD_MODEL models[500];
    uint32 model_count;
    float (*poses)[17][4];
    uint32 pose_capacity;
    HD_DRAW *draws;
    uint32 count, capacity;
    HD_DRAW *previous_draws;
    uint32 previous_count, previous_capacity;
    CAMERA_VIEW camera, previous_camera;
    uint32 camera_mode, previous_mode;
    sint32 captured, interpolate;
    VID_GEOMETRY *overlay;
    uint32 overlay_capacity;
    GpuDrawPrimitive *prims;
    uint32 prim_count, prim_capacity;
    HD_BATCH *batches;
    uint32 batch_count, batch_capacity;
} hd;

static void *hd_reserve(void *old, uint32 *capacity, uint32 count, uint32 stride)
{
    if (count <= *capacity)
        return old;
    *capacity = count + count / 2 + 64;
    void *result = realloc(old, *capacity * stride);
    if (!result)
        abort();
    return result;
}

static void hd_upload(HD_MODEL *model, const HD_MESH *mesh)
{
    float radius = 0;
    for (uint32 i = 0; i < mesh->vertex_count; ++i)
    {
        const VID_VERTEX16 *v = mesh->vertices + i;
        float x = v->pos[0], y = v->pos[1], z = v->pos[2];
        float r = sqrtf(x * x + y * y + z * z) + v->extra[0] + sqrtf(v->extra[1] * v->extra[1] + v->extra[2] * v->extra[2] + v->extra[3] * v->extra[3]);
        if (v->color[3] & 2)
            model->blend_mask |= 1u << (v->tex[0] >> 5 & 3);
        if (r > radius)
            radius = r;
    }
    model->radius = radius;
    model->count = mesh->index_count;
    model->geometry = vid_mesh_create_16(mesh->vertex_count);
    model->indices = vid_index_create(mesh->index_count);
    if (!model->geometry || !model->indices)
        abort();
    memcpy(vid_mesh_data_16(model->geometry), mesh->vertices, mesh->vertex_count * sizeof(*mesh->vertices));
    memcpy(vid_index_data(model->indices), mesh->indices, mesh->index_count * sizeof(*mesh->indices));
    vid_mesh_commit(model->geometry);
    vid_mesh_static(model->geometry);
    vid_index_commit(model->indices, mesh->index_count);
    vid_index_static(model->indices);
}

static void hd_drop_model(HD_MODEL *model)
{
    vid_mesh_free(model->geometry);
    vid_index_free(model->indices);
    *model = (HD_MODEL){0};
}

static HD_MODEL *hd_prepare_model(uint16 id)
{
    const MODEL_ENTRY *entry = scene_model(id);
    for (uint32 i = 0; i < hd.model_count; ++i)
    {
        if (hd.models[i].offset == entry->offset)
            return &hd.models[i];
    }
    if (hd.model_count >= 500)
        abort();
    HD_MODEL *model = &hd.models[hd.model_count++];
    HD_MESH source;
    hd_model_mesh(entry, &source);
    model->offset = entry->offset;
    hd_upload(model, &source);
    hd_mesh_free(&source);
    return model;
}

static void hd_matrix(float rows[][4], const GAME_ROTATION *matrix)
{
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            rows[row][column] = matrix ? matrix->coefficient[row * 3 + column] / 4096.0f : (float)(row == column);
        }
    }
}

enum
{
    HD_TERRAIN,
    HD_OBJECT,
    HD_SKY,
    HD_SPRITE,
    HD_ALIGNED,
    HD_PREVIEW,
    HD_TRACK
};

static HD_DRAW *hd_add(HD_MODEL *model, const GAME_ROTATION *rot, sint32 x, sint32 y, sint32 z, uint32 type)
{
    hd.draws = hd_reserve(hd.draws, &hd.capacity, hd.count + 1, sizeof(*hd.draws));
    HD_DRAW *draw = &hd.draws[hd.count++];
    *draw = (HD_DRAW){.model = model, .prior = -1};
    float(*p)[4] = draw->params;
    hd_matrix(p, rot);
    hd_matrix(p + 3, type == HD_PREVIEW ? NULL : &camera_view.view.transform.rot);
    hd_matrix(p + 6, &light_dirs);
    GAME_ROTATION colors;
    capture_scene_light(&colors, p[12], p[13]);
    hd_matrix(p + 9, &colors);
    p[0][3] = (float)x;
    p[1][3] = (float)y;
    p[2][3] = (float)z;
    if (type != HD_PREVIEW)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            p[3 + i][3] = (float)(sint32)camera_view.view.transform.translation.axis[i];
        }
    }
    p[12][3] = (float)type;
    p[14][0] = game_disp.viewport.center_x - 160.0f;
    p[14][1] = game_disp.viewport.center_y - 120.0f;
    p[14][2] = game_disp.viewport.proj;
    PSX_RECT clip = game_disp.viewport.clip;
    p[16][0] = clip.x;
    p[16][1] = clip.y;
    p[16][2] = clip.x + clip.w;
    p[16][3] = clip.y + clip.h;
    return draw;
}

void hd_capture_preview(uint16 id, const GAME_TRANSFORM *transform, sint32 x, sint32 y, sint32 projection)
{
    const WORLD_VECTOR *pos = &transform->transform.translation;
    HD_DRAW *draw = hd_add(hd_prepare_model(id), &transform->transform.rot, pos->x, pos->y, pos->z, HD_PREVIEW);
    draw->params[14][0] = x - 160.0f;
    draw->params[14][1] = y - 120.0f;
    draw->params[14][2] = (float)projection;
}

static void hd_capture_actors(const ACTOR_QUEUE *queue, sint32 sprites)
{
    for (uint32 i = queue->count; i; --i)
    {
        const ACTOR_DRAW *object = queue->items[i - 1].draw;
        const ACTOR *actor = queue->items[i - 1].actor;
        uint32 type = sprites ? HD_SPRITE : object->camera_aligned ? HD_ALIGNED : HD_OBJECT;
        if (type == HD_OBJECT && object == &actor->draw && is_wheel_track(actor))
            type = HD_TRACK;
        if (!sprites && (object->model == scene_model_id(218) || object->model == scene_model_id(225)) && actor->owner && actor->owner->methods == &player_methods)
            continue;
        HD_DRAW *draw = hd_add(hd_prepare_model(object->model), sprites ? NULL : &object->rot, (sint32)(object->pos.ux - camera_view.pos.ux), object->pos.y, (sint32)(object->pos.uz - camera_view.pos.uz), type);
        draw->owner = actor->render_id;
        if (object == &actor->draw && type == HD_OBJECT)
        {
            if (actor->methods == &player_methods || (!hd.vehicle && actor == scene_actors.camera_target && actor->methods && actor->methods->speed))
            {
                hd.vehicle = hd.count;
                hd.vehicle_owner = draw->owner;
            }
        }
        if (object == &actor->draw && actor->shooter && hd.shot_count < 4)
            hd.shots[hd.shot_count++] = hd.count - 1;
        draw->part = (uintptr)object;
        for (uint32 j = hd.previous_count; hd.interpolate && j; --j)
        {
            const HD_DRAW *prev = &hd.previous_draws[j - 1];
            if (prev->owner != draw->owner || prev->part != draw->part || prev->params[12][3] != (float)type)
                continue;
            float dx = prev->params[0][3] - draw->params[0][3], dy = prev->params[1][3] - draw->params[1][3];
            float dz = prev->params[2][3] - draw->params[2][3];
            if (dx * dx + dy * dy + dz * dz < 4096.0f * 4096.0f)
                draw->prior = (sint32)(j - 1);
            break;
        }
        if (sprites)
        {
            float angle = (object->spr.angle & 4095) * 0.001533980788f;
            draw->params[15][0] = object->spr.radius;
            draw->params[15][1] = cosf(angle);
            draw->params[15][2] = sinf(angle);
        }
    }
}

// keep the quarter-turn and tile offset separate from the compact source vertices
static void hd_capture_cell(uint32 slot)
{
    const VISIBLE_CELL *cell = &map_window.cells[slot];
    if (!cell->count || cell->tile < 0)
        return;
    HD_CELL *cache = hd.cells + slot;
    uint32 x = (cell->tile % 80) * 4096 - map_window.view_x;
    uint32 z = (cell->tile / 80) * 4096 - map_window.view_z;
    VISIBLE_PLACEMENT entries[CELL_PLACEMENT_LIMIT];
    uint32 offsets[CELL_PLACEMENT_LIMIT];
    uint32 count = 0;
    for (uint32 i = 0; i < cell->count; ++i)
    {
        VISIBLE_PLACEMENT entry = cell->entries[i];
        if (entry.dir == 4)
            continue;
        entry.x -= x;
        entry.z -= z;
        offsets[count] = scene_model(entry.model)->offset;
        entries[count++] = entry;
    }
    if (!count)
        return;
    if (cache->tile != cell->tile || cache->layer != map_window.layer || cache->count != count || memcmp(cache->entries, entries, count * sizeof(*entries)) || memcmp(cache->offsets, offsets, count * sizeof(*offsets)))
    {
        hd_drop_model(&cache->model);
        cache->count = count;
        cache->tile = cell->tile;
        cache->layer = map_window.layer;
        memcpy(cache->entries, entries, count * sizeof(*entries));
        memcpy(cache->offsets, offsets, count * sizeof(*offsets));
        HD_MESH size = {0};
        for (uint32 i = 0; i < count; ++i)
        {
            hd_read_model(scene_model(entries[i].model), &size);
        }
        HD_MESH mesh = {.vertices = calloc(size.vertex_count, sizeof(VID_VERTEX16)), .indices = calloc(size.index_count, sizeof(uint32))};
        if (!mesh.vertices || !mesh.indices)
            abort();
        for (uint32 i = 0; i < count; ++i)
        {
            const VISIBLE_PLACEMENT *item = entries + i;
            uint32 first = mesh.vertex_count;
            hd_read_model(scene_model(item->model), &mesh);
            for (uint32 j = first; j < mesh.vertex_count; ++j)
            {
                VID_VERTEX16 *v = mesh.vertices + j;
                v->extra[1] = (float)(sint32)item->x;
                v->extra[2] = (float)(sint32)item->y;
                v->extra[3] = (float)(sint32)item->z;
                v->n[3] += (sint16)(4 * item->dir);
            }
        }
        hd_upload(&cache->model, &mesh);
        hd_mesh_free(&mesh);
    }
    hd_add(&cache->model, NULL, (sint32)x, 0, (sint32)z, HD_TERRAIN);
}

void hd_capture_world(void)
{
    hd.camera = camera_view;
    hd.camera_mode = camera_control.follow.mode | (uint32)camera_control.rear_view << 16;
    hd.captured = 1;
    if (hd.previous_mode != hd.camera_mode || abs((sint32)(hd.camera.pos.ux - hd.previous_camera.pos.ux)) > 4096 || abs((sint32)(hd.camera.pos.uz - hd.previous_camera.pos.uz)) > 4096)
        hd.interpolate = 0;
    if (!map_window.layer && map_objects.number != 4)
    {
        const WORLD_VECTOR *pos = &background_model.transform.translation;
        hd_add(hd_prepare_model(background_model_id), &background_model.transform.rot, pos->x, pos->y, pos->z, HD_SKY);
    }
    for (uint32 i = 0; i < 196; ++i)
    {
        hd_capture_cell(i);
    }
    capture_scene_flash(hd.flash);
    hd.sun_present = capture_sun(&hd.sun);
    for (uint32 i = 0; i < 4; ++i)
    {
        const sint16 *r = map_window.dir[i].coefficient;
        hd.directions[i][0] = r[0] / 4096.0f;
        hd.directions[i][1] = r[2] / 4096.0f;
        hd.directions[i][2] = r[6] / 4096.0f;
        hd.directions[i][3] = r[8] / 4096.0f;
    }
    hd_capture_actors(&scene_actors.models, 0);
    hd_capture_actors(&scene_actors.sprs, 1);
}

static const char hd_vertex[] = "layout(location=0) in vec4 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aColor;\n"
                                "layout(location=3) in vec4 aNormal; layout(location=4) in vec4 aExtra;\n"
                                "layout(location=5) in uvec4 aTex; layout(location=6) in uvec2 aRect;\n"
                                "out vec2 vUV; out vec4 vColor; out float vDepth; out vec2 vFog; flat out uvec4 tex; flat out uvec2 origin;\n"
                                "flat out uint flags; out vec3 viewPos,worldPos,worldNormal; uniform vec4 uDraw[31];\n"
                                "vec3 rotate3(int i,vec3 p){return p*mat3(uDraw[i].xyz,uDraw[i+1].xyz,uDraw[i+2].xyz);}\n"
                                "void main(){int k=int(aPos.w); int type=int(uDraw[12].w); vec3 local=rotate3(0,aPos.xyz);\n"
                                "vec3 n=rotate3(0,aNormal.xyz/4096.);if(type==0){mat2 turn=mat2(uDraw[27+(int(aNormal.w)>>2)]);"
                                "local.xz=local.xz*turn;n.xz=n.xz*turn;local+=aExtra.yzw;}\n"
                                "vec3 offset=vec3(uDraw[0].w,uDraw[1].w,uDraw[2].w); vec3 p=rotate3(3,offset)+vec3(uDraw[3].w,uDraw[4].w,uDraw[5].w);\n"
                                "if(type!=3)p+=type==4?local:rotate3(3,local);\n"
                                "vec2 corner=vec2((int(aNormal.w)&1)==0?-1.:1.,(int(aNormal.w)&2)==0?-1.:1.);\n"
                                "if(type==3){vec3 s=uDraw[15].xyz;p.xy-=mat2(s.y,-s.z,s.z,s.y)*corner*s.x;}\n"
                                "else if(k==17||k==18)p.xy-=corner*aExtra.x;\n"
                                "vec3 light=max(rotate3(6,n),vec3(0.));\n"
                                "bool lit=(k==1||k==3)?type==0:(k==2||k==4||(k>=8&&k<=11)||(k>=14&&k<=16)||k==19||k==20||k==24);\n"
                                "vec3 rgb=aColor.rgb;if(lit)rgb=clamp(rgb*(uDraw[12].rgb+rotate3(9,light)),0.,255.);\n"
                                "vColor=vec4(rgb,1.);vUV=aUV;tex=aTex;origin=aRect;flags=aTex.z==0u?0u:(4u|(uint(aColor.a)&3u));\n"
                                "if(type==0&&k==24)flags|=16u;\n"
                                "if(k==19||k==20){flags|=8u;vUV.x=64.+64.*rotate3(3,n).x;origin.x=0u;tex.z=128u;}\n"
                                "vec4 a=uDraw[14];vec2 screen=p.xy*a.z+a.xy*p.z;gl_Position=vec4(screen.x/a.w,-screen.y/120.,1.000061*p.z-2.000061,p.z);\n"
                                "worldPos=local+offset;worldNormal=n;"
                                "if(uDraw[20].x>0.){vec3 q=rotate3(17,worldPos)+vec3(uDraw[17].w,uDraw[18].w,uDraw[19].w);"
                                "gl_Position=vec4(q.xy/uDraw[20].x,q.z/32768.,1.);}"
                                "viewPos=p;vDepth=p.z;vFog=vec2(0.);}\n";

static const char hd_sample[] = VID_PSX_SAMPLING_GLSL "uint vidPsxWord(ivec2 p){uvec4 c=uvec4(round(texelFetch(uTex,p,0)*vec4(31.,31.,31.,1.)));"
                                                      "return c.r|(c.g<<5u)|(c.b<<10u)|(c.a<<15u);}\n";

static const char hd_fragment[] = "flat in uvec4 tex;flat in uvec2 origin;flat in uint flags;in vec3 viewPos,worldPos,worldNormal;uniform vec4 uDraw[31];\n"
                                  "#ifdef RECEIVER\n"
                                  "uniform highp sampler2DArrayShadow uAux0;\n" VID_SHADOW_SAMPLING_GLSL "float shadowAt(vec3 q,float size,float layer){vec3 uv=vec3(q.xy/size,q.z/32768.)*.5+.5;"
                                  "vec2 slope=vidShadowGradient(dFdx(uv),dFdy(uv));"
                                  "if(any(lessThan(uv,vec3(.003)))||any(greaterThan(uv,vec3(.997))))return 1.;"
                                  "uv.z-=size*0.000000018;return vidShadowTent3Array(uAux0,uv,layer,1./vec2(textureSize(uAux0,0).xy),clamp(slope,vec2(-.5),vec2(.5)));}\n"
                                  "float shadow(){vec3 q=vec3(dot(uDraw[17],vec4(worldPos,1.)),dot(uDraw[18],vec4(worldPos,1.)),dot(uDraw[19],vec4(worldPos,1.)));"
                                  "float a=shadowAt(q,3072.,0.);float b=shadowAt(q,15360.,1.);return mix(a,b,smoothstep(2750.,3030.,max(abs(q.x),abs(q.y))));}\n"
                                  "#endif\n"
                                  "#ifdef PAINT\n"
                                  "uniform highp samplerCube uAux1;\n" VID_CUBE_REFLECTION_GLSL "#endif\n"
                                  "void main(){vec4 a=uDraw[14];vec4 clip=uDraw[16];"
                                  "if(clip.z-clip.x<320.){vec2 q=viewPos.xy*a.z/viewPos.z+a.xy+vec2(160.,120.);"
                                  "if(any(lessThan(q,clip.xy))||any(greaterThanEqual(q,clip.zw)))discard;}\n"
                                  "#ifdef RECEIVER\n"
                                  "float visibility=shadow();\n"
                                  "#endif\n"
                                  // map strips use clockwise winding and may share a plane with the opposite wall
                                  "if((flags&16u)!=0u&&gl_FrontFacing&&uDraw[20].x==0.)discard;"
                                  "uint pass=uint(uDraw[20].y);bool blended=(flags&2u)!=0u;"
                                  "if(pass!=0u&&(!blended||pass!=1u+((tex.x>>5u)&3u)))discard;"
                                  "bool glass=false;\n"
                                  "#ifdef PAINT\n"
                                  "glass=(flags&8u)!=0u;\n"
                                  "#endif\n"
                                  "vec3 color=vColor.rgb/255.;if(flags!=0u&&!glass){uint word;ivec4 region=ivec4(origin,tex.zw);"
                                  "vec4 t=vidPsxSample(vUV-vec2(origin),tex.x,tex.y,region,0u,blended?(pass==0u?1u:2u):0u,uDraw[20].x==0.,false,word);"
                                  "if(t.a==0.)discard;color=(flags&1u)!=0u?t.rgb:t.rgb*vColor.rgb/128.;}\n"
                                  "#ifdef RECEIVER\n"
                                  "color*=mix(.74,1.,visibility);"
                                  "for(int i=22;i<27;i++){vec4 lamp=uDraw[i];vec3 delta=worldPos-lamp.xyz;"
                                  "float glow=lamp.w*max(0.,1.-length(delta)/(i==22?1500.:520.));"
                                  "color+=(color+.15)*vec3(1.,.44,.14)*glow*glow;}\n"
                                  "#endif\n"
                                  "#ifdef PAINT\n"
                                  "if(dot(worldNormal,worldNormal)>.01){mat3 invView=mat3(uDraw[3].xyz,uDraw[4].xyz,uDraw[5].xyz);"
                                  "vec3 vn=normalize(worldNormal*invView);float nv=dot(normalize(viewPos),vn);"
                                  "mat3 rows=transpose(invView);vec3 ray=vidCubeRay(viewPos,vn,rows[0],rows[1],rows[2]);"
                                  "if(glass)color=.5*textureLod(uAux1,ray,0.).rgb;else{vec3 env=vidCubeSurface(uAux1,ray,.38,5.,.35,nv,.04);"
                                  "color=mix(color,env,.06+.125*vidCubeFresnel(nv,.04));}}\n"
                                  "#endif\n"
                                  "vec4 fog=uDraw[13];float cue=clamp(1.25*(1.-fog.w/max(length(viewPos),1.)),0.,1.);"
                                  "if(uDraw[12].w==0.&&fog.w>0.)color=mix(color,pass>1u?vec3(0.):fog.rgb,cue);outColor=vec4(color,pass==1u?.5:pass==4u?.25:1.);}\n";

static const char hd_overlay_vertex[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;layout(location=2) in vec4 aColor;"
                                        "layout(location=4) in float aAlpha;layout(location=5) in uvec4 aTex;layout(location=6) in uvec2 aRect;\n"
                                        "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;flat out uvec4 tex;flat out uvec2 windowBits;\n"
                                        "out vec2 screenXY;void main(){screenXY=aPos.xy;gl_Position=aPos;vUV=aUV;vColor=vec4(aColor.rgb,aAlpha);tex=aTex;windowBits=aRect;vDepth=0.;vFog=vec2(0.);}\n";

static const char hd_overlay_fragment[] = "flat in uvec4 tex;flat in uvec2 windowBits;\n"
                                          "in vec2 screenXY;uniform vec4 uDraw[1];uniform sampler2D uAux0;\n"
                                          "void main(){vec4 clip=uDraw[0];if(clip.z>clip.x&&(screenXY.x<clip.x||screenXY.x>=clip.z||screenXY.y<=clip.y||screenXY.y>clip.w))discard;"
                                          "if(uParams[0].x>0.&&texelFetch(uAux0,ivec2(0),0).r<.5)discard;"
                                          "vec3 color=vColor.rgb/255.;float alpha=vColor.a;"
                                          "if((tex.z&4u)!=0u){uvec2 mask=(uvec2(windowBits.x,windowBits.x>>5u)&31u)<<3u;"
                                          "uvec2 offset=(uvec2(windowBits.y,windowBits.y>>5u)&31u)<<3u;"
                                          "ivec2 uv=ivec2(((uvec2(ivec2(floor(vUV)))&~mask)|(offset&mask))&255u);"
                                          "uint word=vidPsxDecode(tex.x,tex.y,uv);vec4 t=vidPsxColor(word,tex.w,false);if(t.a==0.)discard;"
                                          "color=t.rgb*((tex.z&1u)!=0u?vec3(1.):vColor.rgb/128.);}"
                                          "outColor=vec4(color,alpha);}\n";

static VID_SHADER *hd_shader(const char *vertex, const char *body, const char *defines)
{
    char *source = malloc(sizeof(hd_sample) + strlen(body) + strlen(defines) + 1);
    if (!source)
        abort();
    strcpy(source, defines);
    strcat(source, hd_sample);
    strcat(source, "\n");
    strcat(source, body);
    VID_SHADER *shader = vid_shader_create(vertex, source);
    free(source);
    if (!shader)
        abort();
    return shader;
}

static VID_MATERIAL *hd_material(VID_SHADER *shader, uint32 blend, uint32 depth)
{
    VID_MATERIAL *material = vid_mat_create();
    if (!material)
        abort();
    VID_MATERIAL_DATA *data = vid_mat_data(material);
    data->texture = hd.vram;
    data->shader = shader;
    data->depth_test = data->depth_write = depth;
    data->blend = blend;
    if (shader == hd.receiver_shader || shader == hd.paint_shader)
    {
        data->aux[0] = vid_target_texture(hd.shadows);
        data->aux_filter[0] = VID_FILTER_LINEAR;
        if (shader == hd.paint_shader)
        {
            data->aux[1] = vid_target_texture(hd.cube);
            data->aux_filter[1] = VID_FILTER_TRILINEAR;
        }
    }
    vid_mat_commit(material);
    return material;
}

static VID_MATERIAL *hd_track_material(VID_SHADER *shader, uint32 blend)
{
    VID_MATERIAL *material = hd_material(shader, blend, blend == VID_BLEND_NONE);
    VID_MATERIAL_DATA *data = vid_mat_data(material);
    data->depth_test = 1;
    data->depth_bias_slope = -0.5f;
    data->depth_bias_units = -2.0f;
    vid_mat_commit(material);
    return material;
}

static const char hd_resolve[] = "uniform vec4 uDraw[1];\n"
                                 "uint pixel(vec2 offset){vec2 uv=uDraw[0].xy+offset*uDraw[0].zw;"
                                 "uvec3 c=uvec3(round(texture(uTex,uv).rgb*31.));return c.x|(c.y<<5u)|(c.z<<10u);}\n"
                                 "void main(){uint mask=pixel(vec2(1.,0.))&pixel(vec2(2.,0.))&pixel(vec2(0.,-1.));"
                                 "outColor=vec4((mask&0x7efeu)==0x7efeu?1.:0.,0.,0.,1.);}\n";

enum
{
    HD_SHADOW_SIZE = 1024
};

static void hd_update_vram(void)
{
    uint32 version = gpu_vram_version();
    if (!hd.vram)
    {
        hd.vram = vid_tex_create_fmt(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT, VID_RGBA5551);
        if (!hd.vram)
            abort();
        hd.world_shader = hd_shader(hd_vertex, hd_fragment, "");
        hd.ui_shader = hd_shader(hd_overlay_vertex, hd_overlay_fragment, "");
        hd.shadows = vid_target_create_depth_array(HD_SHADOW_SIZE, 2);
        hd.cube = vid_target_create_cube(256);
        if (!hd.shadows || !hd.cube)
            abort();
        vid_tex_set_mip_levels(vid_target_texture(hd.cube), 6);
        hd.receiver_shader = hd_shader(hd_vertex, hd_fragment, "#define RECEIVER\n");
        hd.paint_shader = hd_shader(hd_vertex, hd_fragment, "#define RECEIVER\n#define PAINT\n");
        hd.caster = hd_material(hd.world_shader, VID_BLEND_NONE, 1);
        vid_mat_data(hd.caster)->depth_bias_slope = 1.0f;
        vid_mat_data(hd.caster)->depth_bias_units = 1.0f;
        vid_mat_commit(hd.caster);
        hd.receiver = hd_material(hd.receiver_shader, VID_BLEND_NONE, 1);
        hd.track = hd_track_material(hd.receiver_shader, VID_BLEND_NONE);
        hd.paint = hd_material(hd.paint_shader, VID_BLEND_NONE, 1);
        for (uint32 i = 0; i < 4; ++i)
        {
            static const uint32 modes[] = {VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
            hd.marker[i] = hd_material(hd.world_shader, modes[i], 0);
            hd.track_effect[i] = hd_track_material(hd.world_shader, modes[i]);
            hd.effect[i] = hd_material(hd.world_shader, modes[i], 0);
            vid_mat_data(hd.effect[i])->depth_test = 1;
            vid_mat_commit(hd.effect[i]);
        }
        hd.scene = vid_target_create();
        hd.resolve_shader = vid_shader_create(hd_flares_vertex_shader(), hd_resolve);
        HD_FLARES_CONFIG config = {HD_FLARES_GPU, 1, 1, VID_RGBA8, hd.resolve_shader, 0};
        hd.flares = hd_flares_create(&config);
        hd.sun_mesh = vid_mesh_create_2d(48);
        hd.ghosts = hd_material(hd.ui_shader, VID_BLEND_ADD, 0);
        if (!hd.scene || !hd.resolve_shader || !hd.flares || !hd.sun_mesh)
            abort();
        hd.world = hd_material(hd.world_shader, VID_BLEND_NONE, 1);
        hd.sky = hd_material(hd.world_shader, VID_BLEND_NONE, 0);
        static const uint32 blends[] = {VID_BLEND_NONE, VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
        for (uint32 i = 0; i < 5; ++i)
        {
            hd.ui[i] = hd_material(hd.ui_shader, blends[i], 0);
        }
    }
    else if (hd.version == version)
        return;

    uint16 *pixels = (uint16 *)vid_tex_data(hd.vram);
    for (uint32 i = 0; i < GPU_VRAM_WIDTH * GPU_VRAM_HEIGHT; ++i)
    {
        uint32 word = VRAM[i];
        pixels[i] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | word >> 15);
    }
    vid_tex_commit(hd.vram);
    hd.version = version;
}

static void hd_observe(void *context, const GpuDrawPrimitive *primitive)
{
    if (!primitive || primitive->count < 2 || primitive->count > 4)
        return;
    hd.prims = hd_reserve(hd.prims, &hd.prim_capacity, hd.prim_count + 1, sizeof(*hd.prims));
    GpuDrawPrimitive *copy = hd.prims + hd.prim_count++;
    *copy = *primitive;
    uintptr packet = (uintptr)gpu_draw_observer_source(NULL);
    if (packet >= hd.hud_start && packet < hd.hud_end)
    {
        sint32 center = 0;
        for (uint32 i = 0; i < primitive->count; ++i)
        {
            center += primitive->vertex[i].x - 160;
        }
        if (center < -48 * (sint32)primitive->count)
            copy->flags |= 256;
        if (center > 48 * (sint32)primitive->count)
            copy->flags |= 512;
    }
}

void hd_backdrop(uint32 color)
{
    hd.backdrop = 0x1000000 | color;
}

void hd_ui_begin(uint32 page, uint32 clear)
{
    hd.width = 320;
    hd.height = 240;
    hd.page = page;
    hd.clear = hd.backdrop ? hd.backdrop & 0xFFFFFF : clear;
    hd.prim_count = 0;
    gpu_set_draw_observer(hd_observe, NULL);
}

void hd_hud_range(const void *start, const void *end)
{
    hd.hud_start = (uintptr)start;
    hd.hud_end = (uintptr)end;
}

void hd_credit_begin(uint32 page, uint32 width)
{
    if (hd_frame_active())
    {
        hd_ui_begin(page, 0);
        hd.width = width;
        hd.height = 256;
    }
}

static uint32 hd_ui_polygon(VID_VERTEX2D *vertices, uint32 first, const GpuDrawPrimitive *prim, float half_width, uint32 blend, uint32 stp)
{
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    uint32 count = prim->count == 3 ? 3 : 6;
    float clip[4] = {0};
    sint32 base = (sint32)hd.page * 256;
    if (prim->clip[0] > 0 || prim->clip[1] > base || prim->clip[2] < (sint32)hd.width || prim->clip[3] < base + (sint32)hd.height)
    {
        clip[0] = (prim->clip[0] * (320.0f / hd.width) - 160) / half_width;
        clip[1] = 1 - (prim->clip[3] - base) * (2.0f / hd.height);
        clip[2] = (prim->clip[2] * (320.0f / hd.width) - 160) / half_width;
        clip[3] = 1 - (prim->clip[1] - base) * (2.0f / hd.height);
    }
    if (!hd.batch_count || hd.batches[hd.batch_count - 1].blend != blend || memcmp(clip, hd.batches[hd.batch_count - 1].clip, sizeof(clip)))
    {
        hd.batches = hd_reserve(hd.batches, &hd.batch_capacity, hd.batch_count + 1, sizeof(*hd.batches));
        HD_BATCH *batch = &hd.batches[hd.batch_count++];
        *batch = (HD_BATCH){first, 0, blend};
        memcpy(batch->clip, clip, sizeof(clip));
    }
    hd.batches[hd.batch_count - 1].count += count;
    sint32 dx = prim->vertex[1].x - prim->vertex[0].x;
    sint32 dy = prim->vertex[1].y - prim->vertex[0].y;
    for (uint32 j = 0; j < count; ++j)
    {
        uint32 corner = order[j];
        const GpuDrawVertex *source = &prim->vertex[prim->count == 2 ? corner & 1 : corner];
        float x = source->x * (320.0f / hd.width) - 160.0f;
        float y = (source->y - hd.page * 256.0f) * (240.0f / hd.height) - 120.0f;
        if (prim->flags & 256)
            x -= half_width - 160;
        if (prim->flags & 512)
            x += half_width - 160;
        if (!(prim->flags & GPU_DRAW_TEXTURE) && prim->count == 4 && prim->vertex[0].x == 0 && prim->vertex[1].x == (sint32)hd.width)
            x *= half_width / 160;
        if (prim->count == 2 && corner >= 2)
        {
            if (abs(dx) >= abs(dy))
                y += 1.0f;
            else
                x += 1.0f;
        }
        VID_VERTEX2D *v = vertices + first + j;
        *v = (VID_VERTEX2D){
            .pos = {x / half_width, -y / 120.0f, 0, 1},
            .uv = {(float)source->u, (float)source->v},
            .alpha = blend == 1   ? 0.5f
                     : blend == 4 ? 0.25f
                                  : 1.0f,
            .tex = {prim->page, prim->clut, (uint16)prim->flags, (uint16)stp},
            .rect = {(uint16)(prim->texture_window & 1023), (uint16)(prim->texture_window >> 10 & 1023)}
        };
        memcpy(v->color, &source->rgb, 4);
    }
    return first + count;
}

static void hd_prepare_ui(float half_width)
{
    hd.batch_count = 0;
    if (!hd.prim_count)
        return;
    uint32 capacity = hd.prim_count * 12;
    if (hd.overlay_capacity < capacity)
    {
        vid_mesh_free(hd.overlay);
        hd.overlay_capacity = capacity + 1024;
        hd.overlay = vid_mesh_create_2d(hd.overlay_capacity);
        if (!hd.overlay)
            abort();
    }
    VID_VERTEX2D *vertices = vid_mesh_data_2d(hd.overlay);
    uint32 first = 0;
    for (uint32 i = 0; i < hd.prim_count; ++i)
    {
        const GpuDrawPrimitive *prim = &hd.prims[i];
        uint32 blend = prim->flags & GPU_DRAW_BLEND ? 1 + (prim->page >> 5 & 3) : 0;
        uint32 split = blend && (prim->flags & GPU_DRAW_TEXTURE);
        if (split)
            first = hd_ui_polygon(vertices, first, prim, half_width, 0, 1);
        first = hd_ui_polygon(vertices, first, prim, half_width, blend, split ? 2 : 0);
    }
    vid_mesh_commit_range(hd.overlay, 0, first);
}

static void hd_mix_rotation(float dst[][4], const float prev[][4], float phase)
{
    MATRIXF a = {0}, b = {0};
    QUATF qa, qb, result;
    float scale[3] = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        float la = 0, lb = 0;
        for (uint32 j = 0; j < 3; ++j)
        {
            la += prev[j][i] * prev[j][i];
            lb += dst[j][i] * dst[j][i];
        }
        if (la < 0.000001f || lb < 0.000001f)
            return;
        la = sqrtf(la);
        lb = sqrtf(lb);
        scale[i] = la + (lb - la) * phase;
        for (uint32 j = 0; j < 3; ++j)
        {
            a.m[j][i] = prev[j][i] / la;
            b.m[j][i] = dst[j][i] / lb;
        }
    }
    MatrixQuatf(&a, &qa);
    MatrixQuatf(&b, &qb);
    SlerpQuatf(&qa, &qb, phase, &result);
    QuatMatrixf(&result, &b);
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            dst[i][j] = b.m[i][j] * scale[j];
        }
    }
}

static void hd_interpolate(float p[][4], const HD_DRAW *draw, float phase, const float view[][4])
{
    uint32 type = (uint32)p[12][3];
    if (!hd.interpolate || phase >= 1 || type == HD_PREVIEW)
        return;
    memcpy(p + 3, view, 12 * sizeof(float));
    if (draw->prior >= 0)
    {
        const float(*prev)[4] = hd.previous_draws[draw->prior].params;
        for (uint32 j = 0; j < 3; ++j)
        {
            p[j][3] = prev[j][3] + (p[j][3] - prev[j][3]) * phase;
        }
        if (type == HD_SPRITE)
        {
            float a = atan2f(prev[15][2], prev[15][1]);
            float delta = atan2f(p[15][2], p[15][1]) - a;
            float angle = a + atan2f(sinf(delta), cosf(delta)) * phase;
            p[15][0] = prev[15][0] + (p[15][0] - prev[15][0]) * phase;
            p[15][1] = cosf(angle);
            p[15][2] = sinf(angle);
        }
        else
            hd_mix_rotation(p, prev, phase);
    }
    else if (type != HD_SKY)
    {
        p[0][3] += (sint32)(hd.camera.pos.ux - hd.previous_camera.pos.ux) * (1 - phase);
        p[2][3] += (sint32)(hd.camera.pos.uz - hd.previous_camera.pos.uz) * (1 - phase);
    }
}

typedef struct
{
    // shadow basis and pass, cube center, flash, four projectiles and four map rotations
    float lighting[14][4];
    float clear[3];
    sint32 shadows;
} HD_FRAME;

static float hd_dot(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void hd_prepare_sun(float half_width)
{
    hd.sun_visible = 0;
    if (!hd.sun_present || !hd.count)
        return;
    const float(*p)[4] = hd.poses[0];
    float z = hd_dot(p[5], hd.sun.direction);
    if (z <= 0)
        return;
    float x = p[14][0] + p[14][2] * hd_dot(p[3], hd.sun.direction) / z;
    float y = p[14][1] + p[14][2] * hd_dot(p[4], hd.sun.direction) / z;
    if (fabsf(x) >= half_width - 2 || fabsf(y) >= 119)
        return;
    hd.sun_uv[0] = 0.5f + x / (2 * half_width);
    hd.sun_uv[1] = 0.5f - y / 240;
    hd.sun_uv[2] = 0.5f / half_width;
    hd.sun_uv[3] = 1.0f / 240;
    hd.sun_visible = 1;
    VID_VERTEX2D *vertices = vid_mesh_data_2d(hd.sun_mesh);
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    for (uint32 i = 0; i < 8; ++i)
    {
        float weight = i == 7 ? 0 : 1 - hd.sun.weight[i] / 128.0f;
        float radius = i == 7 ? 0 : hd.sun.radius[i] * p[14][2] / 125;
        for (uint32 j = 0; j < 6; ++j)
        {
            uint32 idx = order[j];
            float dx = idx & 1 ? -1.0f : 1.0f, dy = idx & 2 ? -1.0f : 1.0f;
            VID_VERTEX2D *v = vertices + i * 6 + j;
            *v = (VID_VERTEX2D){
                .pos = {(x * weight + dx * radius) / half_width, -(y * weight + dy * radius) / 120, 0, 1},
                  .alpha = 1
            };
            if (i == 7)
            {
                v->pos[0] = dx;
                v->pos[1] = dy;
                memset(v->color, (int)((160 - fabsf(x) * 160 / half_width) * 17 / 64), 3);
            }
            else
            {
                uint32 uv = hd.sun.uv[i][idx];
                v->uv[0] = (uv & 255) + 0.5f;
                v->uv[1] = (uv >> 8 & 255) + 0.5f;
                v->tex[0] = (uint16)(hd.sun.uv[i][1] >> 16);
                v->tex[1] = (uint16)(hd.sun.uv[i][0] >> 16);
                v->tex[2] = GPU_DRAW_TEXTURE | GPU_DRAW_RAW;
                memcpy(v->color, &hd.sun.color[i], 4);
            }
        }
    }
    vid_mesh_commit(hd.sun_mesh);
}

static void hd_frame_lighting(HD_FRAME *frame)
{
    float(*p)[4] = frame->lighting;
    if (hd.vehicle)
    {
        const float(*vehicle)[4] = hd.poses[hd.vehicle - 1];
        for (uint32 i = 0; i < 3; ++i)
            p[4][i] = vehicle[i][3];
    }
    memcpy(p[5], hd.flash, sizeof(hd.flash));
    for (uint32 i = 0; i < hd.shot_count; ++i)
    {
        const float(*shot)[4] = hd.poses[hd.shots[i]];
        for (uint32 j = 0; j < 3; ++j)
            p[6 + i][j] = shot[j][3];
        p[6 + i][3] = 1;
    }
    memcpy(p + 10, hd.directions, sizeof(hd.directions));
    if (!hd.captured || !hd.count)
        return;
    // use the visible sun in daylight and the primary scene light elsewhere
    const float *source = hd.sun_present ? hd.sun.direction : hd.poses[0][6];
    float len = sqrtf(hd_dot(source, source));
    if (len < 0.0001f)
        return;
    // positive y points down, keep the shadow camera above the ground
    for (uint32 i = 0; i < 3; ++i)
    {
        p[2][i] = -source[i] / len;
    }
    p[2][1] = fmaxf(fabsf(p[2][1]), 0.3f);
    len = sqrtf(hd_dot(p[2], p[2]));
    for (uint32 i = 0; i < 3; ++i)
        p[2][i] /= len;
    float horizontal = sqrtf(p[2][0] * p[2][0] + p[2][2] * p[2][2]);
    if (horizontal > 0.0001f)
    {
        p[0][0] = p[2][2] / horizontal;
        p[0][2] = -p[2][0] / horizontal;
    }
    else
        p[0][0] = 1;
    p[1][0] = p[2][1] * p[0][2];
    p[1][1] = p[2][2] * p[0][0] - p[2][0] * p[0][2];
    p[1][2] = -p[2][1] * p[0][0];
    for (uint32 i = 0; i < 3; ++i)
    {
        p[i][3] = -hd_dot(p[i], p[4]);
    }
    frame->shadows = 1;
}

static sint32 hd_submit_pass(const HD_FRAME *frame, const VID_CUBE_FACE *face, float cascade, uint32 effects)
{
    for (uint32 i = 0; i < hd.count; ++i)
    {
        const HD_DRAW *draw = hd.draws + i;
        if (effects && !draw->model->blend_mask)
            continue;
        float p[31][4];
        memcpy(p, hd.poses[i], sizeof(hd.poses[i]));
        memcpy(p + 17, frame->lighting, sizeof(frame->lighting));
        uint32 type = (uint32)p[12][3];
        float offset[3] = {p[0][3], p[1][3], p[2][3]};
        float radius = draw->model->radius + fabsf(p[15][0]);
        VID_MATERIAL *material = type == HD_SKY ? hd.sky : type == HD_PREVIEW || !frame->shadows ? hd.world : hd.receiver;
        if (cascade)
        {
            if (type != HD_TERRAIN && type != HD_OBJECT)
                continue;
            if (fabsf(hd_dot(p[17], offset) + p[17][3]) > cascade + radius || fabsf(hd_dot(p[18], offset) + p[18][3]) > cascade + radius)
                continue;
            material = hd.caster;
            p[20][0] = cascade;
            p[16][2] = 320;
            p[16][0] = 0;
        }
        else
        {
            if (face)
            {
                if (draw->owner == hd.vehicle_owner || type == HD_PREVIEW || type == HD_ALIGNED)
                    continue;
                for (uint32 j = 0; j < 3; ++j)
                {
                    memcpy(p[3 + j], face->rotation[j], 3 * sizeof(float));
                    p[3 + j][3] = -hd_dot(p[3 + j], p[21]);
                }
                p[14][0] = p[14][1] = p[16][0] = 0;
                p[14][2] = p[14][3] = 120;
                p[16][2] = 320;
            }
            else if (i + 1 == hd.vehicle && frame->shadows)
                material = hd.paint;
            if (type == HD_TRACK)
                material = hd.track;
            if (type != HD_SKY && type != HD_PREVIEW && p[16][2] - p[16][0] >= 320)
            {
                float z = hd_dot(p[5], offset) + p[5][3];
                float x = hd_dot(p[3], offset) + p[3][3];
                float y = hd_dot(p[4], offset) + p[4][3];
                float extent = z + radius;
                if (extent <= 0 || fabsf(x) * p[14][2] > extent * p[14][3] + radius * p[14][2] || fabsf(y) * p[14][2] > extent * 120 + radius * p[14][2])
                    continue;
            }
        }
        if (effects)
        {
            for (uint32 mode = 0; mode < 4; ++mode)
            {
                if (!(draw->model->blend_mask & (1u << mode)))
                    continue;
                p[20][1] = (float)(mode + 1);
                vid_uniforms(&p[0][0], 31);
                vid_pass(type == HD_ALIGNED ? hd.marker[mode] : type == HD_TRACK ? hd.track_effect[mode] : hd.effect[mode]);
                if (!vid_submit(draw->model->geometry, draw->model->indices, 0, draw->model->count))
                    return 0;
            }
            continue;
        }
        vid_uniforms(&p[0][0], 31);
        vid_pass(type == HD_ALIGNED ? hd.sky : material);
        if (!vid_submit(draw->model->geometry, draw->model->indices, 0, draw->model->count))
            return 0;
        if (type == HD_SKY && hd.sun_visible && !face)
        {
            vid_uniforms((float[4]){0}, 1);
            vid_pass(hd.ui[2]);
            if (!vid_submit(hd.sun_mesh, NULL, 0, 6))
                return 0;
        }
    }
    return 1;
}

static sint32 hd_submit_world(const HD_FRAME *frame, const VID_CUBE_FACE *face, float cascade)
{
    return hd_submit_pass(frame, face, cascade, 0) && (cascade || hd_submit_pass(frame, face, 0, 1));
}

static sint32 hd_reflect_face(void *context, const VID_CUBE_FACE *face)
{
    return hd_submit_world(context, face, 0);
}

static sint32 hd_capture_lighting(HD_FRAME *frame)
{
    hd_frame_lighting(frame);
    if (frame->shadows)
    {
        if (!vid_begin(0, 0, 0))
            return 0;
        static const float extents[] = {3072, 15360};
        for (uint32 layer = 0; layer < 2; ++layer)
        {
            if (!(layer ? vid_target_next_part(layer) : vid_target_select_depth_layer(hd.shadows, layer)))
                goto cancel;
            vid_viewport((VID_RECT){0, 0, HD_SHADOW_SIZE, HD_SHADOW_SIZE});
            if (!hd_submit_world(frame, NULL, extents[layer]))
                goto cancel;
        }
        if (!vid_end())
            return 0;
    }
    return !hd.vehicle || vid_cube_capture(hd.cube, frame->clear, hd_reflect_face, frame);
cancel:
    vid_cancel();
    return 0;
}

static void hd_render(void)
{
    sint32 width, height;
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
        return;
    float half_width = 120.0f * width / height;
    hd_update_vram();
    hd_prepare_ui(half_width);
    HD_FRAME frame = {
        .clear = {(hd.clear & 255) / 255.0f, (hd.clear >> 8 & 255) / 255.0f, (hd.clear >> 16 & 255) / 255.0f}
    };
    hd.poses = hd_reserve(hd.poses, &hd.pose_capacity, hd.count, sizeof(*hd.poses));
    float phase = frame_phase();
    float view[3][4] = {0}, prior[3][4] = {0};
    if (hd.interpolate)
    {
        hd_matrix(view, &hd.camera.view.transform.rot);
        hd_matrix(prior, &hd.previous_camera.view.transform.rot);
        hd_mix_rotation(view, prior, phase);
        for (uint32 i = 0; i < 3; ++i)
        {
            float from = (float)(sint32)hd.previous_camera.view.transform.translation.axis[i];
            view[i][3] = from + ((sint32)hd.camera.view.transform.translation.axis[i] - from) * phase;
        }
    }
    for (uint32 i = 0; i < hd.count; ++i)
    {
        const HD_DRAW *draw = &hd.draws[i];
        float(*params)[4] = hd.poses[i];
        memcpy(params, draw->params, sizeof(draw->params));
        params[14][3] = half_width;
        if (params[12][3] == HD_PREVIEW && hd.has_hud && params[14][0] > 48)
            params[14][0] += half_width - 160;
        hd_interpolate(params, draw, phase, view);
    }
    hd_prepare_sun(half_width);
    if (!hd.sun_visible && !drive_loop.frozen)
        hd_flares_reset(hd.flares);
    if (!hd_capture_lighting(&frame))
        abort();
    if (!vid_begin(frame.clear[0], frame.clear[1], frame.clear[2]))
        return;
    if (hd.sun_visible && !vid_target_select_offscreen(hd.scene))
        goto cancel;
    if (!hd_submit_world(&frame, NULL, 0))
        goto cancel;
    if (hd.sun_visible)
    {
        if (!vid_end())
            abort();
        HD_FLARES_FRAME sample = {.stamp = hd.stamp, .hold = drive_loop.frozen, .texture = vid_target_texture(hd.scene), .uniforms = hd.sun_uv, .uniform_vectors = 1};
        HD_FLARES_RESULT history;
        if (!hd_flares_resolve(hd.flares, &sample, &history))
            abort();
        if (!vid_begin(0, 0, 0))
        {
            hd_flares_finish(hd.flares, 0);
            return;
        }
        if (!vid_blit_target(hd.scene, 0))
            goto cancel;
        if (history.previous_ready || (drive_loop.frozen && history.ready))
        {
            VID_MATERIAL_DATA *data = vid_mat_data(hd.ghosts);
            data->aux[0] = history.previous_ready ? history.previous : history.current;
            data->params[0] = 1;
            vid_mat_commit(hd.ghosts);
            vid_uniforms((float[4]){0}, 1);
            vid_pass(hd.ghosts);
            if (!vid_submit(hd.sun_mesh, NULL, 6, 42))
                goto cancel;
        }
    }
    vid_uniforms(NULL, 0);
    for (uint32 i = 0; i < hd.batch_count; ++i)
    {
        HD_BATCH *batch = &hd.batches[i];
        vid_uniforms(batch->clip, 1);
        vid_pass(hd.ui[batch->blend]);
        if (!vid_submit(hd.overlay, NULL, batch->first, batch->count))
            goto cancel;
    }
    sint32 success = vid_end();
    if (hd.sun_visible)
        hd_flares_finish(hd.flares, success);
    if (!success)
        abort();
    return;
cancel:
    vid_cancel();
    if (hd.sun_visible)
        hd_flares_finish(hd.flares, 0);
    abort();
}

sint32 hd_frame_active(void)
{
    if (!hd.latched)
    {
        hd.latched = 1;
        hd.backdrop = 0;
        hd.active = xport_hd && !xport_is_headless();
        gpu_set_raster(!hd.active);
        hd.previous_camera = hd.camera;
        hd.previous_mode = hd.camera_mode;
        hd.interpolate = hd.captured && hd.active && !drive_loop.frozen;
        hd.captured = 0;
        HD_DRAW *old = hd.previous_draws;
        uint32 capacity = hd.previous_capacity;
        hd.previous_draws = hd.draws;
        hd.previous_count = hd.count;
        hd.previous_capacity = hd.capacity;
        hd.draws = old;
        hd.capacity = capacity;
        hd.count = 0;
        hd.sun_present = 0;
        ++hd.stamp;
        hd.vehicle = hd.vehicle_owner = hd.shot_count = 0;
    }
    return hd.active;
}

void hd_repeat(void)
{
    if (hd.active)
        hd_render();
    else
    {
        if (drive_loop.frozen)
        {
            gpu_frame_begin();
            DrawOTag(game_disp.pages[game_disp.submitted].ordering + 2047);
            DrawSync(0);
            gpu_frame_end();
        }
        if (gpu_present())
            xport_present_complete();
    }
}

void hd_reset_history(void)
{
    hd.captured = hd.interpolate = 0;
    if (hd.flares && !drive_loop.frozen)
        hd_flares_reset(hd.flares);
}

void hd_present(void)
{
    if (hd.active)
        gpu_set_draw_observer(NULL, NULL);
    hd.has_hud = hd.hud_end != 0;
    if (frame_should_present())
        hd_repeat();
    hd.hud_start = hd.hud_end = 0;
    hd.latched = 0;
}

void hd_release_scene(void)
{
    for (uint32 i = 0; i < hd.model_count; ++i)
    {
        hd_drop_model(hd.models + i);
    }
    for (uint32 i = 0; i < 196; ++i)
    {
        hd_drop_model(&hd.cells[i].model);
        hd.cells[i].count = 0;
    }
    hd.count = hd.previous_count = hd.model_count = 0;
    hd.vehicle = hd.vehicle_owner = hd.shot_count = hd.prim_count = 0;
    hd.sun_present = hd.sun_visible = 0;
    reset_frame_clock();
}

static void hd_cleanup(void)
{
    XportCleanup previous = hd.previous;
    gpu_set_draw_observer(NULL, NULL);
    hd_release_scene();
    free(hd.poses);
    free(hd.draws);
    free(hd.previous_draws);
    free(hd.prims);
    free(hd.batches);
    vid_mesh_free(hd.overlay);
    for (uint32 i = 0; i < 5; ++i)
    {
        vid_mat_free(hd.ui[i]);
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        vid_mat_free(hd.marker[i]);
        vid_mat_free(hd.track_effect[i]);
        vid_mat_free(hd.effect[i]);
    }
    vid_mat_free(hd.ghosts);
    vid_mesh_free(hd.sun_mesh);
    hd_flares_free(hd.flares);
    vid_shader_free(hd.resolve_shader);
    vid_target_free(hd.scene);
    vid_mat_free(hd.track);
    vid_mat_free(hd.paint);
    vid_mat_free(hd.receiver);
    vid_mat_free(hd.caster);
    vid_shader_free(hd.paint_shader);
    vid_shader_free(hd.receiver_shader);
    vid_target_free(hd.shadows);
    vid_target_free(hd.cube);
    vid_mat_free(hd.world);
    vid_mat_free(hd.sky);
    vid_shader_free(hd.world_shader);
    vid_shader_free(hd.ui_shader);
    vid_tex_free(hd.vram);
    memset(&hd, 0, sizeof(hd));
    if (previous)
        previous();
}

void hd_install(void)
{
    hd.previous = xport_get_cleanup();
    xport_set_cleanup(hd_cleanup);
}
