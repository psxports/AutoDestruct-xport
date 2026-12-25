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
    uint32 position[3], screen, depth;
    uint8 flags, remaining, phase;
} SCENE_LIGHTING;

static SCENE_LIGHTING baseline, lighting;
GAME_ROTATION light_directions;

static void set_light(uint32 index, LIGHT_RGB color, uint16 intensity, LIGHT_ANGLES angles)
{
    baseline.colors.coefficient[index] = (sint16)(color.r << 7);
    baseline.colors.coefficient[3 + index] = (sint16)(color.g << 7);
    baseline.colors.coefficient[6 + index] = (sint16)(color.b << 7);
    baseline.intensity[index] = (sint16)intensity;
    baseline.angles[index] = angles;
}

static void set_single_light(LIGHT_RGB color, LIGHT_ANGLES angles)
{
    set_light(0, color, 2048, angles);
    baseline.intensity[1] = baseline.intensity[2] = 0;
}

static void light_first_map(void)
{
    FUNCTION_MARKER(0x80063AFCu, "1.EXE");
    baseline.background = (LIGHT_RGB){70, 60, 60};
    set_single_light((LIGHT_RGB){100, 63, 39}, (LIGHT_ANGLES){300, 1024, 0});
}

static void light_second_map(void)
{
    FUNCTION_MARKER(0x80063E28u, "1.EXE");
    baseline.background = (LIGHT_RGB){0};
    set_light(0, (LIGHT_RGB){40, 40, 40}, 2048, (LIGHT_ANGLES){256, 0xFF00, 0});
    set_light(1, (LIGHT_RGB){4, 16, 8}, 2048, (LIGHT_ANGLES){0, 1024, 0});
    set_light(2, (LIGHT_RGB){16, 48, 32}, 2048, (LIGHT_ANGLES){0xFC00, 0, 0});
}

static void light_third_map(void)
{
    FUNCTION_MARKER(0x80063C3Cu, "1.EXE");
    baseline.background = (LIGHT_RGB){66, 82, 90};
    set_light(0, (LIGHT_RGB){64, 64, 64}, 2048, (LIGHT_ANGLES){300, 1792, 0});
    set_light(1, (LIGHT_RGB){16, 16, 16}, 2048, (LIGHT_ANGLES){0, 768, 0});
    set_light(2, (LIGHT_RGB){16, 16, 16}, 2048, (LIGHT_ANGLES){0, 2816, 0});
}

static void light_fourth_map(void)
{
    FUNCTION_MARKER(0x80064020u, "1.EXE");
    baseline.background = (LIGHT_RGB){0};
    set_light(0, (LIGHT_RGB){48, 5, 5}, 2048, (LIGHT_ANGLES){256, 0, 0});
    set_light(1, (LIGHT_RGB){5, 48, 5}, 2048, (LIGHT_ANGLES){256, 1024, 0});
    set_light(2, (LIGHT_RGB){5, 5, 48}, 2048, (LIGHT_ANGLES){256, 0xFC00, 0});
}

static void light_default_scene(void)
{
    FUNCTION_MARKER(0x80064200u, "1.EXE");
    baseline.background = (LIGHT_RGB){0};
    set_single_light((LIGHT_RGB){64, 64, 64}, (LIGHT_ANGLES){0xFC00, 0, 0});
}

uint32 initialize_lighting(uint32 force_default)
{
    FUNCTION_MARKER(0x80064334u, "1.EXE");
    baseline.near_distance = 50000;
    baseline.far_distance = 0x31CE;
    baseline.ambient = (LIGHT_RGB){128, 128, 128};
    baseline.fog = (LIGHT_RGB){127, 127, 127};
    baseline.flags = 0;
    switch (force_default ? 0 : map_objects.number)
    {
        case 1: light_first_map(); break;
        case 2: light_second_map(); break;
        case 3: light_third_map(); break;
        case 4: light_fourth_map(); break;
        default: light_default_scene(); break;
    }
    lighting = baseline;
    return baseline.phase;
}

uint32 scene_clear_color(void)
{
    return lighting.background.r | ((uint32)lighting.background.g << 8) | ((uint32)lighting.background.b << 16);
}

void start_light_flash(uint32 x, uint32 y, uint32 z)
{
    lighting.phase = 1;
    lighting.remaining = 20;
    lighting.flags |= 2;
    lighting.position[0] = x;
    lighting.position[1] = y;
    lighting.position[2] = z;
}

static void project_flash(void)
{
    FUNCTION_MARKER(0x80064784u, "1.EXE");
    load_view_transform(&camera_view.view);
    xport_gte_write_data(0, (uint16)lighting.position[0] | (lighting.position[1] << 16));
    xport_gte_write_data(1, lighting.position[2]);
    xport_gte_mvmva(0x480012u);
    uint32 x = xport_gte_read_data(25);
    uint32 y = xport_gte_read_data(26);
    uint32 z = xport_gte_read_data(27);
    load_rotation(&map_window.projection);
    xport_gte_write_control(5, x);
    xport_gte_write_control(6, y);
    xport_gte_write_control(7, z);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001u);
    lighting.screen = xport_gte_read_data(14);
    lighting.depth = xport_gte_read_data(19);
}

static void update_flash(void)
{
    FUNCTION_MARKER(0x80064594u, "1.EXE");
    if (lighting.phase == 1)
    {
        project_flash();
        sint32 depth = (sint16)lighting.depth;
        if (depth > 13000)
            depth = 13000;
        lighting.near_distance = (uint32)depth;
        lighting.depth = (lighting.depth & 0xFFFF0000u) | (uint16)depth;
        uint32 amount = lighting.remaining << 2;
        lighting.fog.r = (uint8)(baseline.fog.r + amount);
        lighting.fog.g = (uint8)(baseline.fog.g + amount);
        lighting.fog.b = (uint8)(baseline.fog.b + amount);
        lighting.phase = 2;
    }
    else if (lighting.phase == 2)
    {
        lighting.remaining = (uint8)(lighting.remaining - (uint32)(sint16)frame_ticks);
        if ((sint8)lighting.remaining <= 0)
        {
            lighting.phase = lighting.remaining = 0;
            lighting.flags &= 0xFDu;
            lighting.fog = baseline.fog;
            lighting.near_distance = baseline.near_distance;
            lighting.far_distance = baseline.far_distance;
            return;
        }
        uint32 amount = (uint32)((sint32)(frame_ticks << 18) >> 16);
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
    FUNCTION_MARKER(0x800648A4u, "1.EXE");
    lighting.angles[0].x += 5u * frame_ticks;
    lighting.angles[0].y += 10u * frame_ticks;
    lighting.angles[1].y -= 5u * frame_ticks;
    lighting.angles[2].y += 15u * frame_ticks;
    lighting.angles[2].z -= 8u * frame_ticks;
}

static void update_map_lights(void)
{
    FUNCTION_MARKER(0x8006499Cu, "1.EXE");
    if (map_objects.number == 4)
        animate_colored_lights();
}

void update_lighting(void)
{
    FUNCTION_MARKER(0x800643ECu, "1.EXE");
    update_map_lights();
    update_flash();
    SetBackColor(lighting.ambient.r, lighting.ambient.g, lighting.ambient.b);
    SetFarColor(lighting.fog.r, lighting.fog.g, lighting.fog.b);
    for (uint32 i = 0; i < 2; ++i)
    {
        game_display.pages[i].draw.r0 = lighting.background.r;
        game_display.pages[i].draw.g0 = lighting.background.g;
        game_display.pages[i].draw.b0 = lighting.background.b;
    }
    SetFogNear((sint32)lighting.near_distance, 125);
    SetFogNear((sint32)lighting.far_distance, 125);
    for (sint32 i = 2; i >= 0; --i)
    {
        GAME_ROTATION rotation = {0};
        LIGHT_ANGLES angles = lighting.angles[i];
        make_scene_rotation((uint32)(sint16)angles.x, (uint32)(sint16)angles.y, (uint32)(sint16)angles.z, &rotation);
        sint16 vector[3] = {0, 0, lighting.intensity[i]};
        rotate_short_vector(&rotation, vector, light_directions.coefficient + 3 * i);
    }
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(16 + i, lighting.colors.words[i]);
    }
}

void prepare_scene_view(void)
{
    FUNCTION_MARKER(0x80020E30u, "1.EXE");
    update_camera_clip();
    update_lighting();
}
