#include "camera_view.h"
#include "map_window.h"
#include "scene_lighting.h"
#include "game_display.h"
#include "game_time.h"
#include "map_objects.h"
#include "psx.h"

typedef struct
{
    uint8 r, g, b;
} LIGHT_RGB;

typedef struct
{
    uint16 x, y, z;
} LIGHT_ANGLES;

typedef struct
{
    uint32 near_distance, far_distance;
    LIGHT_RGB ambient, fog, background;
    GAME_ROTATION colors;
    sint16 intensity[3];
    LIGHT_ANGLES angles[3];
    WORLD_VECTOR pos;
    uint32 scr, depth;
    uint8 flags, remaining, phase;
} SCENE_LIGHTING;

static SCENE_LIGHTING baseline, lighting;
GAME_ROTATION light_dirs;

void capture_scene_flash(float *flash)
{
    flash[0] = (float)lighting.pos.x;
    flash[1] = (float)lighting.pos.y;
    flash[2] = (float)lighting.pos.z;
    flash[3] = lighting.remaining * 0.05f;
}

void capture_scene_light(GAME_ROTATION *colors, float *ambient, float *fog)
{
    *colors = lighting.colors;
    ambient[0] = lighting.ambient.r / 256.0f;
    ambient[1] = lighting.ambient.g / 256.0f;
    ambient[2] = lighting.ambient.b / 256.0f;
    fog[0] = lighting.fog.r / 255.0f;
    fog[1] = lighting.fog.g / 255.0f;
    fog[2] = lighting.fog.b / 255.0f;
    fog[3] = (float)lighting.far_distance;
}

static void set_light(uint32 idx, LIGHT_RGB color, uint16 intensity, LIGHT_ANGLES angles)
{
    baseline.colors.coefficient[idx] = (sint16)(color.r << 7);
    baseline.colors.coefficient[3 + idx] = (sint16)(color.g << 7);
    baseline.colors.coefficient[6 + idx] = (sint16)(color.b << 7);
    baseline.intensity[idx] = intensity;
    baseline.angles[idx] = angles;
}

static void set_single_light(LIGHT_RGB color, LIGHT_ANGLES angles)
{
    set_light(0, color, 2048, angles);
    baseline.intensity[1] = baseline.intensity[2] = 0;
}

static void light_first_map(void)
{
    FUNCTION_MARKER(0x80063AFC, "1.EXE");
    baseline.background = (LIGHT_RGB){70, 60, 60};
    set_single_light((LIGHT_RGB){100, 63, 39}, (LIGHT_ANGLES){300, 1024, 0});
}

static void light_second_map(void)
{
    FUNCTION_MARKER(0x80063E28, "1.EXE");
    baseline.background = (LIGHT_RGB){0};
    set_light(0, (LIGHT_RGB){40, 40, 40}, 2048, (LIGHT_ANGLES){256, 0xFF00, 0});
    set_light(1, (LIGHT_RGB){4, 16, 8}, 2048, (LIGHT_ANGLES){0, 1024, 0});
    set_light(2, (LIGHT_RGB){16, 48, 32}, 2048, (LIGHT_ANGLES){0xFC00, 0, 0});
}

static void light_third_map(void)
{
    FUNCTION_MARKER(0x80063C3C, "1.EXE");
    baseline.background = (LIGHT_RGB){66, 82, 90};
    set_light(0, (LIGHT_RGB){64, 64, 64}, 2048, (LIGHT_ANGLES){300, 1792, 0});
    set_light(1, (LIGHT_RGB){16, 16, 16}, 2048, (LIGHT_ANGLES){0, 768, 0});
    set_light(2, (LIGHT_RGB){16, 16, 16}, 2048, (LIGHT_ANGLES){0, 2816, 0});
}

static void light_fourth_map(void)
{
    FUNCTION_MARKER(0x80064020, "1.EXE");
    baseline.background = (LIGHT_RGB){0};
    set_light(0, (LIGHT_RGB){48, 5, 5}, 2048, (LIGHT_ANGLES){256, 0, 0});
    set_light(1, (LIGHT_RGB){5, 48, 5}, 2048, (LIGHT_ANGLES){256, 1024, 0});
    set_light(2, (LIGHT_RGB){5, 5, 48}, 2048, (LIGHT_ANGLES){256, 0xFC00, 0});
}

static void light_default_scene(void)
{
    FUNCTION_MARKER(0x80064200, "1.EXE");
    baseline.background = (LIGHT_RGB){0};
    set_single_light((LIGHT_RGB){64, 64, 64}, (LIGHT_ANGLES){0xFC00, 0, 0});
}

uint32 initialize_lighting(uint32 force_default)
{
    FUNCTION_MARKER(0x80064334, "1.EXE");
    baseline.near_distance = 50000;
    baseline.far_distance = 0x31CE;
    baseline.ambient = (LIGHT_RGB){128, 128, 128};
    baseline.fog = (LIGHT_RGB){127, 127, 127};
    baseline.flags = 0;
    switch (force_default ? 0 : map_objects.number)
    {
        case 1:
            light_first_map();
            break;
        case 2:
            light_second_map();
            break;
        case 3:
            light_third_map();
            break;
        case 4:
            light_fourth_map();
            break;
        default:
            light_default_scene();
            break;
    }
    lighting = baseline;
    return baseline.phase;
}

uint32 scene_clear_color(void)
{
    return lighting.background.r | (uint32)lighting.background.g << 8 | (uint32)lighting.background.b << 16;
}

void start_light_flash(uint32 x, uint32 y, uint32 z)
{
    lighting.phase = 1;
    lighting.remaining = 20;
    lighting.flags |= 2;
    lighting.pos.ux = x;
    lighting.pos.uy = y;
    lighting.pos.uz = z;
}

static void project_flash(void)
{
    FUNCTION_MARKER(0x80064784, "1.EXE");
    load_view_transform(&camera_view.view);
    xport_gte_write_data(0, (uint16)lighting.pos.ux | lighting.pos.uy << 16);
    xport_gte_write_data(1, lighting.pos.uz);
    xport_gte_mvmva(0x480012);
    uint32 x = xport_gte_read_data(25);
    uint32 y = xport_gte_read_data(26);
    uint32 z = xport_gte_read_data(27);
    load_rot(&map_window.proj);
    xport_gte_write_control(5, x);
    xport_gte_write_control(6, y);
    xport_gte_write_control(7, z);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    lighting.scr = xport_gte_read_data(14);
    lighting.depth = xport_gte_read_data(19);
}

static void update_flash(void)
{
    FUNCTION_MARKER(0x80064594, "1.EXE");
    if (lighting.phase == 1)
    {
        project_flash();
        sint32 depth = (sint16)lighting.depth;
        if (depth > 13000)
            depth = 13000;
        lighting.near_distance = depth;
        lighting.depth = lighting.depth & 0xFFFF0000 | (uint16)depth;
        uint32 amount = lighting.remaining << 2;
        lighting.fog.r = (uint8)(baseline.fog.r + amount);
        lighting.fog.g = (uint8)(baseline.fog.g + amount);
        lighting.fog.b = (uint8)(baseline.fog.b + amount);
        lighting.phase = 2;
    }
    else if (lighting.phase == 2)
    {
        lighting.remaining = (uint8)(lighting.remaining - ((sint16)frame_ticks));
        if ((sint8)lighting.remaining <= 0)
        {
            lighting.phase = lighting.remaining = 0;
            lighting.flags &= 0xFD;
            lighting.fog = baseline.fog;
            lighting.near_distance = baseline.near_distance;
            lighting.far_distance = baseline.far_distance;
            return;
        }
        uint32 amount = (sint32)(frame_ticks << 18) >> 16;
        lighting.fog.r = (uint8)(lighting.fog.r - amount);
        lighting.fog.g = (uint8)(lighting.fog.g - amount);
        lighting.fog.b = (uint8)(lighting.fog.b - amount);
    }
    else
        return;
    sint32 distance = (sint16)lighting.depth - (sint8)lighting.remaining * 200;
    lighting.far_distance = distance < 0 ? 0 : (uint32)distance;
}

static void animate_colored_lights(void)
{
    FUNCTION_MARKER(0x800648A4, "1.EXE");
    lighting.angles[0].x += 5 * frame_ticks;
    lighting.angles[0].y += 10 * frame_ticks;
    lighting.angles[1].y -= 5 * frame_ticks;
    lighting.angles[2].y += 15 * frame_ticks;
    lighting.angles[2].z -= 8 * frame_ticks;
}

static void update_map_lights(void)
{
    FUNCTION_MARKER(0x8006499C, "1.EXE");
    if (map_objects.number == 4)
        animate_colored_lights();
}

void update_lighting(void)
{
    FUNCTION_MARKER(0x800643EC, "1.EXE");
    update_map_lights();
    update_flash();
    SetBackColor(lighting.ambient.r, lighting.ambient.g, lighting.ambient.b);
    SetFarColor(lighting.fog.r, lighting.fog.g, lighting.fog.b);
    for (uint32 i = 0; i < 2; ++i)
    {
        game_disp.pages[i].draw.r0 = lighting.background.r;
        game_disp.pages[i].draw.g0 = lighting.background.g;
        game_disp.pages[i].draw.b0 = lighting.background.b;
    }
    SetFogNear(lighting.near_distance, 125);
    SetFogNear(lighting.far_distance, 125);
    for (sint32 i = 2; i >= 0; --i)
    {
        GAME_ROTATION rot = {0};
        LIGHT_ANGLES angles = lighting.angles[i];
        make_scene_rot(((sint16)angles.x), ((sint16)angles.y), ((sint16)angles.z), &rot);
        SHORT_VECTOR vector = {.z = lighting.intensity[i]};
        rotate_short_vector(&rot, vector.axis, light_dirs.coefficient + 3 * i);
    }
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(16 + i, lighting.colors.words[i]);
    }
}

void prepare_scene_view(void)
{
    FUNCTION_MARKER(0x80020E30, "1.EXE");
    update_camera_clip();
    update_lighting();
}
