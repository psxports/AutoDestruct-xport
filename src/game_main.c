#include "player_state.h"
#include "mission.h"
#include "weapons.h"
static LOADOUT mission_loadout;

#include "actor_contacts.h"
#include "sound_voices.h"
#include "sound_bank.h"
#include "scene_lighting.h"
#include "scene_models.h"
#include "scene_actors.h"
#include <string.h>
#include "road_network.h"
#include "object_heap.h"
#include "placement_effect.h"
#include "map_window.h"
#include "map_objects.h"
#include "ambient_spawn.h"
#include "game_random.h"
#include "scene_memory.h"
#include "game_display.h"
#include "game_time.h"
#include "controller.h"
#include "native_game_save.h"
#include "native_data_cd.h"
#include "xport.h"
#include "psx.h"
#include "psx_gpu.h"
#include "game_scene.h"
#include "game_entry.h"
uint32 sub_8007FAAC(uint32 mode);

const uint32 xport_gpu_graph_type_address = 0x80093C84u;

sint32 sub_8003915C(void)
{
    FUNCTION_MARKER(0x8003915Cu, "1.EXE");
    vehicle_audio.enabled = (sint16)(1u);
    w_u32(0x800A8B30u, 0u);
    w_u16(0x800A6D6Cu, 0u);
    w_u16(0x800A6D68u, 0u);
    w_u16(0x800A901Cu, 0u);
    w_u32(0x800A8E70u, 1u);
    w_u32(0x800A6E30u, 0u);
    w_u32(0x800A6E5Cu, 0u);
    w_u32(0x800A6E2Cu, 0u);
    w_u32(0x800A7FB0u, 0u);
    return 1;
}

uint32 sub_80082B68(void)
{
    FUNCTION_MARKER(0x80082B68u, "1.EXE");
    return r_u32(xport_gpu_graph_type_address);
}

uint32 sub_8008A3E4(uint32 value)
{
    uint32 previous;

    FUNCTION_MARKER(0x8008A3E4u, "1.EXE");
    previous = r_u32(0x800A7B84u);
    w_u32(0x800A7B84u, value);
    return previous;
}

// XPORT REVISION: 2026-09-29T20:00:00Z
void native_spu_init_binding(void);
void native_debug_memory_init(void);
void sub_800394B8(GameMainCallContext *context);

void xport_main(void)
{
#ifdef AP_WEB
    const char *image_path = "DATA/BOOT/1.EXE";
#else
    const char *image_path = "../orig/1.EXE";
#endif
    PSX_EXE image = {image_path,
        0x80010000u, 0x800A6720u, 0x800C15E8u, 0x8009242Cu, 0x800C15E8u, 0x001FFBF8u - 0x000C15E8u};
    GameMainCallContext context = {0};
    if (!xport_psx_exe_load(&image))
    {
        xport_message_error("Auto Destruct", "Cannot load ../orig/1.EXE");
        xport_set_exit_code(1);
        return;
    }
    clear_object_heap();
    traffic_scan = (TRAFFIC_SCAN){0};
    reset_placement_hits();
    mission_file_bytes = 0;
    roads = mission_routes = (ROAD_NETWORK){0};
    map_objects = (MAP_OBJECTS){0};
    scene_models = (SCENE_MODELS){0};
    memset(&map_window, 0, sizeof(map_window));
    memset(&placement_frame, 0, sizeof(placement_frame));
    map_window.detail = 2;
    map_window.pending_detail = 2;
    map_window.last_x = map_window.last_y = map_window.last_z = 9000;
    ambient_spawn_count = 0;
    seed_game_random(0);
    scene_memory = (SCENE_MEMORY){0};
    game_display = (GAME_DISPLAY){0};
    screen_fade = (SCREEN_FADE){0};
    game_clocks = (GAME_CLOCKS){0};
    controller_init();
    ad_init_save_menu();
    native_debug_memory_init();
    if (!ad_data_cd_install())
    {
        xport_message_error("Auto Destruct", "Cannot initialize extracted XA files");
        return;
    }
    context.stack_pointer = (r_u32(0x80092450u) - 8u) | 0x80000000u;
    context.caller_fp = context.stack_pointer;
    psx_root_counter_bind(0x80092454u, 0x8009245Cu);
    native_bios_init_callbacks();
    native_spu_init_binding();
    psx_bios_init_user_heap(0x800C15ECu, image.heap_size);
    sub_800394B8(&context);
    release_scene_actors();
    clear_object_heap();
    traffic_scan = (TRAFFIC_SCAN){0};
    reset_placement_hits();
    mission_file_bytes = 0;
    roads = mission_routes = (ROAD_NETWORK){0};
    map_objects = (MAP_OBJECTS){0};
    scene_models = (SCENE_MODELS){0};
}

uint32 sub_80079C60(uint32 replacement, uint32 *guest_sp)
{
    uint32 previous;

    FUNCTION_MARKER(0x80079C60u, "1.EXE");
    // Guest SP is explicit machine context, not an original A1 argument
    previous = *guest_sp;
    *guest_sp = replacement;
    return previous;
}

uint32 sub_80078830(void)
{
    FUNCTION_MARKER(0x80078830u, "1.EXE");
    w_u32(0x800A84E0u, 0x400u);
    w_u32(0x800A7AC0u, 0u);
    w_u32(0x800A7AC4u, 0u);
    w_u32(0x800A7AD0u, 0u);
    w_u32(0x800A7AD4u, 2u);
    return 2u;
}

sint32 sub_8003C058(uint32 width, uint32 height, uint32 projection, GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 center_x;
    uint32 center_y;
    sint32 result;

    FUNCTION_MARKER(0x8003C058u, "1.EXE");
    w_u32(frame + 0x10u, context->caller_s0);
    w_u32(frame + 0x14u, context->caller_s1);
    w_u32(frame + 0x18u, context->caller_s2);
    w_u32(frame + 0x1Cu, context->return_address);
    InitGeom();
    // Unsigned operations preserve SRA for every 32-bit argument
    center_x = (width >> 1) | (width & 0x80000000u);
    center_y = (height >> 1) | (height & 0x80000000u);
    SetGeomOffset((sint16)center_x, (sint16)center_y);
    gte_write_h((uint16)projection);
    result = configure_viewport((sint32)center_x, (sint32)center_y, (sint32)projection);
    context->return_address = r_u32(frame + 0x1Cu);
    context->caller_s2 = r_u32(frame + 0x18u);
    context->caller_s1 = r_u32(frame + 0x14u);
    context->caller_s0 = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_8003C0C4(GameGeometryCallContext *context)
{
    uint32 loaded;
    uint32 frame;
    uint32 result;
    GameSceneCallContext child;
    GameGeometryCallContext display;

    FUNCTION_MARKER(0x8003C0C4u, "1.EXE");
    loaded = r_u32(0x800A87E4u);
    frame = context->stack_pointer - 0x18u;
    w_u32(frame + 0x10u, context->return_address);
    w_u32(0x800A98F4u, 0u);
    loaded &= 2u;
    w_u32(0x800A87E4u, loaded);
    sub_8007FAAC(loaded ? 3u : 0u);
    display = *context;
    display.stack_pointer = frame;
    display.return_address = 0x8003C0FCu;
    sub_8003C114(&display);
    context->caller_s1 = display.caller_s1;
    context->caller_s2 = display.caller_s2;
    child.stack_pointer = frame;
    child.return_address = 0x8003C104u;
    child.caller_s0 = display.caller_s0;
    result = initialize_lighting(1u);
    context->caller_s0 = child.caller_s0;
    context->return_address = r_u32(frame + 0x10u);
    return result;
}

uint32 sub_8003C114(GameGeometryCallContext *context)
{
    uint32 frame = context->stack_pointer - 0x20u;
    uint32 debug_frame;
    GameGeometryCallContext geometry;

    FUNCTION_MARKER(0x8003C114u, "1.EXE");
    w_u32(frame + 0x1Cu, context->return_address);
    w_u32(frame + 0x18u, context->caller_s0);
    w_u32(0x800A98F4u, 0u);
    geometry = *context;
    geometry.stack_pointer = frame;
    geometry.return_address = 0x8003C138u;
    sub_8003C058(320u, 240u, 125u, &geometry);
    context->caller_s1 = geometry.caller_s1;
    context->caller_s2 = geometry.caller_s2;
    debug_frame = frame - 0x18u;
    w_u32(debug_frame + 0x14u, 0x8003C140u);
    w_u32(debug_frame + 0x10u, geometry.caller_s0);
    (void)r_u8(0x80093B66u);
    w_u8(0x80093B66u, 0u);
    (void)r_u32(debug_frame + 0x14u);
    context->caller_s0 = r_u32(debug_frame + 0x10u);
    configure_video_pages();
    context->return_address = r_u32(frame + 0x1Cu);
    context->caller_s0 = r_u32(frame + 0x18u);
    return game_display.ordering;
}

void game_main_initialize_globals(uint32 initial_state)
{
    uint32 startup_0;
    uint32 startup_1;
    uint32 startup_2;
    uint32 startup_3;
    uint32 startup_4;
    uint32 startup_5;
    uint32 startup_6;
    uint32 startup_7;

    w_u32(0x800A6DE4u, 0x8015FFF0u);
    w_u32(0x800A6DE4u, 0x8015FFE0u);
    w_u32(0x800A9D58u, 0u);
    w_u32(0x800A9D60u, 0u);
    startup_0 = r_u32(0x8015FFF0u);
    startup_1 = r_u32(0x8015FFF4u);
    startup_2 = r_u32(0x8015FFF8u);
    startup_3 = r_u32(0x8015FFFCu);
    startup_4 = r_u32(0x8015FFE0u);
    startup_5 = r_u32(0x8015FFE4u);
    startup_6 = r_u32(0x8015FFE8u);
    startup_7 = r_u32(0x8015FFECu);
    w_u32(0x800A854Cu, initial_state);
    w_u32(0x800A6E50u, 0u);
    w_u32(0x800A87F8u, startup_0);
    w_u32(0x800A87E4u, startup_1);
    w_u32(0x800A8698u, startup_2);
    w_u32(0x800A8FD4u, startup_3);
    w_u32(0x800A8504u, startup_4);
    w_u32(0x800A8508u, startup_5);
    w_u32(0x800A850Cu, startup_6);
    w_u32(0x800A8510u, startup_7);
    w_u32(0x800A8698u, 0u);
    w_u32(0x800A8FD4u, 0u);
}

#include <stdlib.h>
#include "game_scene.h"

sint32 sub_8003C058(uint32 width, uint32 height, uint32 projection, GameGeometryCallContext *context);
uint32 sub_8003C0C4(GameGeometryCallContext *context);
uint32 sub_8003C114(GameGeometryCallContext *context);
void sub_800796DC(GameMainCallContext *context);
void sub_80079C20(GameMainCallContext *context);
uint32 sub_8008A3E4(uint32 value);
sint32 sub_8003915C(void);
uint32 sub_80082B68(void);
uint32 sub_80079C60(uint32 replacement, uint32 *guest_sp);

void sub_800394B8(GameMainCallContext *context);

// Draft interfaces for later recorded game translations
uint32 sub_800330E0(void);
uint32 sub_80033100(void);
uint32 sub_800333C4(void);
uint32 sub_80033400(void);
uint32 sub_80033478(void);
void sub_800334A8(void);
uint32 sub_800352C4(void);
void sub_80035664(uint32 argument_0);
uint32 sub_800356D8(void);
void sub_8003570C(void);
void sub_800360BC(GameGeometryCallContext *context);
uint32 sub_80036F0C(void);
uint32 sub_8003708C(void);
uint32 sub_80037150(GameGeometryCallContext *context);
uint32 sub_800374BC(uint32 argument_0);
void sub_800376C0(void);
uint32 sub_80039198(void);
uint32 sub_800392B4(GameGeometryCallContext *context);
uint32 sub_8003AB60(uint32 argument_0);
uint32 sub_8003AD54(GameGeometryCallContext *context);
uint32 sub_8003B1EC(void);
uint32 sub_8003B574(uint32 selected, uint32 mode, GameGeometryCallContext *context);
uint32 sub_8003B864(GameGeometryCallContext *context);
uint32 sub_8003B8E8(uint32 argument_0, uint32 argument_1);
uint32 sub_8003BEFC(GameGeometryCallContext *context);
uint32 sub_8003C2B8(uint32 mode, GameGeometryCallContext *context);
uint32 sub_8003C394(GameGeometryCallContext *context);
uint32 sub_8003C87C(GameGeometryCallContext *context);
uint32 sub_8003C958(GameGeometryCallContext *context);
uint32 sub_8003CA20(void);
uint32 sub_800428B0(void);
uint32 sub_80042D64(uint32 argument_0, GameGeometryCallContext *context);
uint32 sub_80042E14(GameGeometryCallContext *context);
uint32 sub_80042ED4(GameGeometryCallContext *context);
uint32 sub_8004307C(GameGeometryCallContext *context);
uint32 sub_8004F938(uint32 source, GameGeometryCallContext *context);
void sub_800510D0(void);
uint32 sub_80057A90(void);
uint32 sub_800595B8(uint32 argument_0);
uint32 sub_80059E2C(GameSceneCallContext *context);
void sub_8005B668(GameGeometryCallContext *context);
uint32 sub_8005E640(void);
uint32 sub_8005E6CC(void);
uint32 sub_8006F2F4(uint32 argument_0);
uint32 sub_80073438(void);
uint32 sub_800734C0(void);

void sub_800796DC(GameMainCallContext *context)
{
    FUNCTION_MARKER(0x800796DCu, "1.EXE");
    // BIOS syscall 1 disables callback interruption on the host thread
    xport_bios_enter_critical();
}

void sub_80079C20(GameMainCallContext *context)
{
    FUNCTION_MARKER(0x80079C20u, "1.EXE");
    // BIOS syscall 2 restores callback interruption on the host thread
    xport_bios_exit_critical();
}

void sub_800394B8(GameMainCallContext *context)
{
    int v0;     // $v0
    int v1;     // $v0
    sint16 v4;  // $v0
    int v5;     // $v1
    int v7;     // $v1
    int v8;     // $v0
    int v10;    // $v1
    int v13;    // $v0
    int v14;    // $v1

    uint32 frame = context->stack_pointer - 0x28u;
    context->stack_pointer = frame;
    FUNCTION_MARKER(0x800394B8u, "1.EXE");
    w_u32(frame + 0x20u, context->return_address);
    w_u32(frame + 0x1Cu, context->caller_s3);
    w_u32(frame + 0x18u, context->caller_s2);
    w_u32(frame + 0x14u, context->caller_s1);
    w_u32(frame + 0x10u, context->caller_s0);
    context->return_address = 0x800394D4u;
    {
        uint32 initialized = r_u32(0x80092428u);
        uint32 startup_frame = context->stack_pointer - 0x10u;
        w_u32(startup_frame + 4u, context->caller_s0);
        w_u32(startup_frame + 8u, context->caller_s1);
        w_u32(startup_frame + 0xCu, context->return_address);
        if (initialized == 0u)
            w_u32(0x80092428u, 1u);
        context->return_address = r_u32(startup_frame + 0xCu);
        context->caller_s1 = r_u32(startup_frame + 8u);
        context->caller_s0 = r_u32(startup_frame + 4u);
    }
    w_u32(0x80092450u, 0x200000);
    w_u32(0x8009244Cu, 1024);
    context->caller_s0 = 1u;
    context->return_address = 0x800394F4u;
    sub_800796DC(context);
    SetConf(16, 4, 0x801FFFF0u);
    sub_80079C60(0x801FFFF0u, &context->stack_pointer);
    ResetCallback();
    sub_80079C20(context);
    _96_init();
    FlushCache();
    w_u32(0x800A6DE4u, 0x8015FFF0u);
    w_u32(0x800A6DE4u, 0x8015FFE0u);
    w_u32(0x800A9D58u, 0u);
    w_u32(0x800A9D60u, 0u);
    {
        uint32 boot_first = r_u32(0x8015FFF0u);
        uint32 boot_flags = r_u32(0x8015FFF4u);
        uint32 boot_third = r_u32(0x8015FFF8u);
        uint32 boot_fourth = r_u32(0x8015FFFCu);
        uint32 data_first = r_u32(0x8015FFE0u);
        uint32 data_second = r_u32(0x8015FFE4u);
        uint32 data_third = r_u32(0x8015FFE8u);
        uint32 data_fourth = r_u32(0x8015FFECu);
        w_u32(0x800A854Cu, 1u);
        w_u32(0x800A6E50u, 0u);
        w_u32(0x800A87F8u, boot_first);
        w_u32(0x800A87E4u, boot_flags);
        w_u32(0x800A8698u, boot_third);
        w_u32(0x800A8FD4u, boot_fourth);
        w_u32(0x800A8504u, data_first);
        w_u32(0x800A8508u, data_second);
        w_u32(0x800A850Cu, data_third);
        w_u32(0x800A8510u, data_fourth);
    }
    w_u32(0x800A8698u, 0u);
    w_u32(0x800A8FD4u, 0u);
    sub_8003915C();
    {
        GameGeometryCallContext graphics;
        graphics.stack_pointer = context->stack_pointer;
        graphics.return_address = 0x800395DCu;
        graphics.caller_s0 = context->caller_s0;
        graphics.caller_s1 = context->caller_s1;
        graphics.caller_s2 = context->caller_s2;
        sub_8003C0C4(&graphics);
        context->caller_s0 = graphics.caller_s0;
        context->caller_s1 = graphics.caller_s1;
        context->caller_s2 = graphics.caller_s2;
    }
    controller_start();
    MemCardInitPSX();
    MemCardStartPSX();
    {
        GameSceneCallContext call_context;
        call_context.stack_pointer = context->stack_pointer;
        call_context.return_address = 0x800395FCu;
        call_context.caller_s0 = context->caller_s0;
        sub_80059E2C(&call_context);
        context->caller_s0 = call_context.caller_s0;
    }
    save_scene_checkpoint(5);
    save_scene_checkpoint(7);
    w_u32(0x800A6444u, 1);
    restore_scene_checkpoint(7);
    {
        GameSceneCallContext call_context;
        call_context.stack_pointer = context->stack_pointer;
        call_context.return_address = 0x80039624u;
        call_context.caller_s0 = context->caller_s0;
        sub_80059E2C(&call_context);
        context->caller_s0 = call_context.caller_s0;
    }
    {
        uint32 boot_flags = r_u32(0x800A87E4u);
        w_u32(0x800A6D70u, 0u);
        if ((boot_flags & 10u) == 0u)
        {
            GameGeometryCallContext call_context;
            call_context.stack_pointer = context->stack_pointer;
            call_context.return_address = 0x80039648u;
            call_context.caller_s0 = context->caller_s0;
            call_context.caller_s1 = context->caller_s1;
            call_context.caller_s2 = context->caller_s2;
            call_context.caller_s3 = context->caller_s3;
            call_context.caller_s4 = context->caller_s4;
            call_context.caller_s5 = context->caller_s5;
            call_context.caller_s6 = context->caller_s6;
            call_context.caller_s7 = context->caller_s7;
            sub_8003C87C(&call_context);
            context->caller_s0 = call_context.caller_s0;
            context->caller_s1 = call_context.caller_s1;
            context->caller_s2 = call_context.caller_s2;
        }
    }
    {
        GameSceneCallContext call_context;
        call_context.stack_pointer = context->stack_pointer;
        call_context.return_address = 0x80039650u;
        call_context.caller_s0 = context->caller_s0;
        sub_80059E2C(&call_context);
        context->caller_s0 = call_context.caller_s0;
    }
    restore_scene_checkpoint(7);
    SetDispMask(0);
    {
        GameGeometryCallContext call_context;
        call_context.stack_pointer = context->stack_pointer;
        call_context.return_address = 0x80039668u;
        call_context.caller_s0 = context->caller_s0;
        call_context.caller_s1 = context->caller_s1;
        call_context.caller_s2 = context->caller_s2;
        call_context.caller_s3 = context->caller_s3;
        call_context.caller_s4 = context->caller_s4;
        call_context.caller_s5 = context->caller_s5;
        call_context.caller_s6 = context->caller_s6;
        call_context.caller_s7 = context->caller_s7;
        sub_8003BEFC(&call_context);
        context->caller_s0 = call_context.caller_s0;
        context->caller_s1 = call_context.caller_s1;
        context->caller_s2 = call_context.caller_s2;
    }
    w_u16(0x800A6DE0u, 3);
    w_u32(0x800A854Cu, 1);
    w_u32(0x800A6E18u, 0);
    w_u32(0x800A6E1Cu, 2);
    w_u32(0x800A8660u, 0);
    if (r_u32(0x800A87E4u))
    {
        sub_8006F2F4(r_u32(0x800A87F8u));
        w_u8(0x800A9872u, 1);
        w_u16(0x800A906Au, 1);
        w_u8(0x800A9878u, 1);
        w_u16(0x800A906Cu, 1);
        sub_80039198();
    }
    context->caller_s0 = 1u;
    context->caller_s3 = 3u;
    context->caller_s1 = 2u;
    context->caller_s2 = 0xFFFFFFFFu;
    while (1)
    {
        {
            GameGeometryCallContext call_context;
            call_context.stack_pointer = context->stack_pointer;
            call_context.return_address = 0x800396E4u;
            call_context.caller_s0 = context->caller_s0;
            call_context.caller_s1 = context->caller_s1;
            call_context.caller_s2 = context->caller_s2;
            call_context.caller_s3 = context->caller_s3;
            call_context.caller_s4 = context->caller_s4;
            call_context.caller_s5 = context->caller_s5;
            call_context.caller_s6 = context->caller_s6;
            call_context.caller_s7 = context->caller_s7;
            sub_8003B864(&call_context);
            context->caller_s1 = call_context.caller_s1;
            context->caller_s2 = call_context.caller_s2;
            context->caller_s0 = call_context.caller_s0;
        }
        start_game_timing();
        context->caller_a0 = 0x4394u;
        w_u32(0x800A9D60u, 1);
        w_u32(0x800A6E34u, 0);
        w_u32(0x800A9758u, 1);
        while (1)
        {
            do
            {
                map_window.requested_layer = 0;
                if (!r_u32(0x800A6E34u))
                {
                    sub_8003915C();
                    clear_actor_draws();
                    {
                        GameGeometryCallContext reset_context;
                        reset_context.stack_pointer = context->stack_pointer;
                        reset_context.return_address = 0x80039724u;
                        reset_context.caller_s0 = context->caller_s0;
                        reset_context.caller_s1 = context->caller_s1;
                        reset_context.caller_s2 = context->caller_s2;
                        reset_context.caller_s3 = context->caller_s3;
                        reset_context.caller_s4 = context->caller_s4;
                        reset_context.caller_s5 = context->caller_s5;
                        reset_context.caller_s6 = context->caller_s6;
                        reset_context.caller_s7 = context->caller_s7;
                        sub_8003AD54(&reset_context);
                        context->caller_s0 = reset_context.caller_s0;
                        context->caller_s1 = reset_context.caller_s1;
                        context->caller_s2 = reset_context.caller_s2;
                        context->caller_s3 = reset_context.caller_s3;
                        context->caller_s4 = reset_context.caller_s4;
                        context->caller_s5 = reset_context.caller_s5;
                        context->caller_s6 = reset_context.caller_s6;
                        context->caller_s7 = reset_context.caller_s7;
                    }
                    {
                        GameGeometryCallContext scene_context;
                        scene_context.stack_pointer = context->stack_pointer;
                        scene_context.return_address = 0x8003972Cu;
                        scene_context.caller_s0 = context->caller_s0;
                        scene_context.caller_s1 = context->caller_s1;
                        scene_context.caller_s2 = context->caller_s2;
                        scene_context.caller_s3 = context->caller_s3;
                        scene_context.caller_s4 = context->caller_s4;
                        scene_context.caller_s5 = context->caller_s5;
                        scene_context.caller_s6 = context->caller_s6;
                        scene_context.caller_s7 = context->caller_s7;
                        sub_8003C394(&scene_context);
                        context->caller_s0 = scene_context.caller_s0;
                        context->caller_s1 = scene_context.caller_s1;
                        context->caller_s2 = scene_context.caller_s2;
                        context->caller_s3 = scene_context.caller_s3;
                        context->caller_s4 = scene_context.caller_s4;
                        context->caller_s5 = scene_context.caller_s5;
                        context->caller_s6 = scene_context.caller_s6;
                        context->caller_s7 = scene_context.caller_s7;
                    }
                    start_screen_fade(1, 12, 3);
                    w_u32(0x800A9760u, 0);
                    w_u32(0x800A84A0u, 4);
                    w_u32(0x800A6D74u, 0);
                    reset_weapons();
                    w_u32(0x800A9758u, 1);
                    w_u32(0x800A9A30u, 0);
                    if (r_u32(0x800A87E4u))
                    {
                        w_u8(0x800A9872u, 1);
                        w_u16(0x800A906Au, 1);
                        w_u8(0x800A9878u, 1);
                        w_u16(0x800A906Cu, 1);
                        sub_80039198();
                        w_u32(0x800A87E4u, 0);
                    }
                LABEL_21:
                    v0 = r_u32(0x800A9758u);
                    do
                    {
                        if (!v0)
                            goto LABEL_23;
                        map_window.requested_layer = 0;
                        if (r_u32(0x800A9758u) == 3)
                        {
                            {
                                GameGeometryCallContext call_context;
                                call_context.stack_pointer = context->stack_pointer;
                                call_context.return_address = 0x800397B8u;
                                call_context.caller_s0 = context->caller_s0;
                                call_context.caller_s1 = context->caller_s1;
                                call_context.caller_s2 = context->caller_s2;
                                call_context.caller_s3 = context->caller_s3;
                                call_context.caller_s4 = context->caller_s4;
                                call_context.caller_s5 = context->caller_s5;
                                call_context.caller_s6 = context->caller_s6;
                                call_context.caller_s7 = context->caller_s7;
                                sub_8003B864(&call_context);
                                context->caller_s1 = call_context.caller_s1;
                                context->caller_s2 = call_context.caller_s2;
                                context->caller_s0 = call_context.caller_s0;
                            }
                            w_u32(0x800A9758u, 1);
                            start_screen_fade(1, 12, 1);
                        }
                        if (r_u32(0x800A9758u) == 2)
                            start_screen_fade(1, 12, 1);
                        restore_scene_checkpoint(3);
                        initialize_object_heap();
                        {
                            GameGeometryCallContext scene_context;
                            scene_context.stack_pointer = context->stack_pointer;
                            scene_context.return_address = 0x80039800u;
                            scene_context.caller_s0 = context->caller_s0;
                            scene_context.caller_s1 = context->caller_s1;
                            scene_context.caller_s2 = context->caller_s2;
                            scene_context.caller_s3 = context->caller_s3;
                            scene_context.caller_s4 = context->caller_s4;
                            scene_context.caller_s5 = context->caller_s5;
                            scene_context.caller_s6 = context->caller_s6;
                            scene_context.caller_s7 = context->caller_s7;
                            sub_8003C2B8(0u, &scene_context);
                            context->caller_s0 = scene_context.caller_s0;
                            context->caller_s1 = scene_context.caller_s1;
                            context->caller_s2 = scene_context.caller_s2;
                            context->caller_s3 = scene_context.caller_s3;
                            context->caller_s4 = scene_context.caller_s4;
                            context->caller_s5 = scene_context.caller_s5;
                            context->caller_s6 = scene_context.caller_s6;
                            context->caller_s7 = scene_context.caller_s7;
                        }
                        {
                            GameGeometryCallContext load_context;
                            load_context.stack_pointer = context->stack_pointer;
                            load_context.return_address = 0x80039808u;
                            load_context.caller_fp = context->caller_fp;
                            load_context.caller_s0 = context->caller_s0;
                            load_context.caller_s1 = context->caller_s1;
                            load_context.caller_s2 = context->caller_s2;
                            load_context.caller_s3 = context->caller_s3;
                            load_context.caller_s4 = context->caller_s4;
                            load_context.caller_s5 = context->caller_s5;
                            load_context.caller_s6 = context->caller_s6;
                            load_context.caller_s7 = context->caller_s7;
                            sub_8004F938(0u, &load_context);
                            context->caller_fp = load_context.caller_fp;
                            context->caller_s0 = load_context.caller_s0;
                            context->caller_s1 = load_context.caller_s1;
                            context->caller_s2 = load_context.caller_s2;
                            context->caller_s3 = load_context.caller_s3;
                            context->caller_s4 = load_context.caller_s4;
                            context->caller_s5 = load_context.caller_s5;
                            context->caller_s6 = load_context.caller_s6;
                            context->caller_s7 = load_context.caller_s7;
                        }
                        if (r_u32(0x800A9758u) != 2)
                        {
                            sound_mix.music_active = 1;
                            {
                                GameGeometryCallContext cd_context;
                                cd_context.stack_pointer = context->stack_pointer;
                                cd_context.return_address = 0x80039828u;
                                cd_context.caller_s0 = context->caller_s0;
                                cd_context.caller_s1 = context->caller_s1;
                                cd_context.caller_s2 = context->caller_s2;
                                cd_context.caller_s3 = context->caller_s3;
                                cd_context.caller_s4 = context->caller_s4;
                                cd_context.caller_s5 = context->caller_s5;
                                cd_context.caller_s6 = context->caller_s6;
                                cd_context.caller_s7 = context->caller_s7;
                                cd_context.caller_fp = context->caller_fp;
                                sub_80037150(&cd_context);
                                context->caller_s0 = cd_context.caller_s0;
                                context->caller_s1 = cd_context.caller_s1;
                                context->caller_s2 = cd_context.caller_s2;
                                context->caller_s3 = cd_context.caller_s3;
                                context->caller_s4 = cd_context.caller_s4;
                                context->caller_s5 = cd_context.caller_s5;
                                context->caller_s6 = cd_context.caller_s6;
                                context->caller_s7 = cd_context.caller_s7;
                                context->caller_fp = cd_context.caller_fp;
                            }
                            sub_800376C0();
                            sub_800374BC(mission_data.music);
                        }
                        w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                        sub_800428B0();
                        {
                            uint32 restored_stack = r_u32(0x800A9CE0u);
                            clear_actor_contacts();
                            sub_80079C60(restored_stack, &context->stack_pointer);
                        }
                        sound_mix.saved_music = sound_mix.music;
                        restore_map_effects();
                        sub_8003CA20();
                        sub_800510D0();
                        if (r_u32(0x800A9A30u) != 1)
                            goto LABEL_21;
                        v0 = r_u32(0x800A9758u);
                    } while (r_u32(0x800A9758u) != 2);
                    sub_8003AB60(1u);
                    restore_scene_checkpoint(7);
                    {
                        GameSceneCallContext call_context;
                        call_context.stack_pointer = context->stack_pointer;
                        call_context.return_address = 0x800398D4u;
                        call_context.caller_s0 = context->caller_s0;
                        sub_80059E2C(&call_context);
                        context->caller_s0 = call_context.caller_s0;
                    }
                    if (r_u32(0x800A9D60u) == 1)
                    {
                        close_frame_events();
                        w_u32(0x800A9D60u, 0);
                    }
                    {
                        GameGeometryCallContext call_context;
                        call_context.stack_pointer = context->stack_pointer;
                        call_context.return_address = 0x800398F8u;
                        call_context.caller_s0 = context->caller_s0;
                        call_context.caller_s1 = context->caller_s1;
                        call_context.caller_s2 = context->caller_s2;
                        call_context.caller_s3 = context->caller_s3;
                        call_context.caller_s4 = context->caller_s4;
                        call_context.caller_s5 = context->caller_s5;
                        call_context.caller_s6 = context->caller_s6;
                        call_context.caller_s7 = context->caller_s7;
                        sub_8003C87C(&call_context);
                        context->caller_s0 = call_context.caller_s0;
                        context->caller_s1 = call_context.caller_s1;
                        context->caller_s2 = call_context.caller_s2;
                    }
                    w_u32(0x800A6E1Cu, 1);
                    sub_8003AB60(0u);
                    {
                        GameSceneCallContext call_context;
                        call_context.stack_pointer = context->stack_pointer;
                        call_context.return_address = 0x8003990Cu;
                        call_context.caller_s0 = context->caller_s0;
                        sub_80059E2C(&call_context);
                        context->caller_s0 = call_context.caller_s0;
                    }
                    ResetCallback();
                    {
                        GameGeometryCallContext call_context;
                        call_context.stack_pointer = context->stack_pointer;
                        call_context.return_address = 0x8003991Cu;
                        call_context.caller_s0 = context->caller_s0;
                        call_context.caller_s1 = context->caller_s1;
                        call_context.caller_s2 = context->caller_s2;
                        call_context.caller_s3 = context->caller_s3;
                        call_context.caller_s4 = context->caller_s4;
                        call_context.caller_s5 = context->caller_s5;
                        call_context.caller_s6 = context->caller_s6;
                        call_context.caller_s7 = context->caller_s7;
                        sub_8003BEFC(&call_context);
                        context->caller_s0 = call_context.caller_s0;
                        context->caller_s1 = call_context.caller_s1;
                        context->caller_s2 = call_context.caller_s2;
                    }
                    w_u32(0x800A854Cu, 1);
                    w_u32(0x800A6E34u, 0);
                    w_u32(0x800A6E18u, 0);
                    w_u16(0x800A6DE0u, 3);
                LABEL_23:
                    if (r_u32(0x800A9A30u) == 1 && r_u32(0x800A9758u) == 2)
                        goto LABEL_175;
                    {
                        uint32 selected_mode = r_u32(0x800A7F0Cu);
                        if (selected_mode - 1u >= 4u)
                        {
                            w_u32(0x800A9760u, 0u);
                            w_u32(0x800A9864u, 0u);
                            w_u32(0x800A6E60u, 1u);
                        }
                        else
                        {
                            if (selected_mode == 3u)
                                w_u32(0x800A9764u, 3u);
                            if (selected_mode == 2u)
                                w_u32(0x800A9764u, 2u);
                            if (selected_mode == 1u)
                                w_u32(0x800A9764u, 1u);
                            if (selected_mode == 4u)
                                w_u32(0x800A9764u, selected_mode);
                            uint32 mode_halfword = r_u16(0x800A9764u);
                            w_u32(0x800A9760u, 1u);
                            w_u32(0x800A9768u, 1u);
                            w_u32(0x800A6E60u, 0u);
                            w_u16(0x800A6DE0u, mode_halfword);
                        }
                    }
                    w_u32(0x800A9CD8u, 60);
                    equip_armor(255);
                    if (r_u32(0x800A7F0Cu) == 5)
                    {
                        player_credits = 0;
                        mission_credits = 0;
                    }
                    else
                    {
                        mission_credits = player_credits;
                    }
                    equip_tires(0);
                    equip_engine(0);
                    if ((sint32)r_u32(0x800A854Cu) >= 10)
                    {
                        w_u8(0x800A9872u, 1);
                        w_u16(0x800A906Au, 1);
                    }
                    if ((sint32)r_u32(0x800A854Cu) >= 17)
                    {
                        w_u8(0x800A9878u, 1);
                        w_u16(0x800A906Cu, 1);
                    }
                    ad_restore_loaded_game();
                    sub_800734C0();
                    w_u32(0x800A9758u, 3);
                }
                w_u32(0x800A6E48u, 1);
                while (1)
                {
                    map_window.requested_layer = 0;
                    if (ad_restore_loaded_game())
                        sub_800734C0();
                    if (r_u32(0x800A9760u) == 1)
                    {
                        w_u32(0x800A8690u, 0);
                        sub_8003B8E8(r_u32(0x800A9768u), 0);
                    }
                    if (!r_u32(0x800A9760u))
                    {
                        w_u32(0x800A8690u, 2);
                        w_u32(0x800A6E68u, sub_8003B8E8(r_u32(0x800A854Cu), 2));
                    }
                    if (r_u32(0x800A6E18u) != (sint32)(sint16)r_u16(0x800A6DE0u))
                    {
                        {
                            uint32 selected;
                            GameGeometryCallContext call_context;
                            call_context.stack_pointer = context->stack_pointer;
                            call_context.return_address = 0x80039B2Cu;
                            call_context.caller_s0 = context->caller_s0;
                            call_context.caller_s1 = context->caller_s1;
                            call_context.caller_s2 = context->caller_s2;
                            call_context.caller_s3 = context->caller_s3;
                            call_context.caller_s4 = context->caller_s4;
                            call_context.caller_s5 = context->caller_s5;
                            call_context.caller_s6 = context->caller_s6;
                            call_context.caller_s7 = context->caller_s7;
                            selected = sub_8003B574((uint32)(sint32)(sint16)r_u16(0x800A6DE0u), 0u, &call_context);
                            context->caller_s0 = call_context.caller_s0;
                            context->caller_s1 = call_context.caller_s1;
                            context->caller_s2 = call_context.caller_s2;
                            w_u16(0x800A6DE0u, selected);
                        }
                        {
                            GameGeometryCallContext scene_context;
                            scene_context.stack_pointer = context->stack_pointer;
                            scene_context.return_address = 0x80039B38u;
                            scene_context.caller_s0 = context->caller_s0;
                            scene_context.caller_s1 = context->caller_s1;
                            scene_context.caller_s2 = context->caller_s2;
                            scene_context.caller_s3 = context->caller_s3;
                            scene_context.caller_s4 = context->caller_s4;
                            scene_context.caller_s5 = context->caller_s5;
                            scene_context.caller_s6 = context->caller_s6;
                            scene_context.caller_s7 = context->caller_s7;
                            sub_8003C394(&scene_context);
                            context->caller_s0 = scene_context.caller_s0;
                            context->caller_s1 = scene_context.caller_s1;
                            context->caller_s2 = scene_context.caller_s2;
                            context->caller_s3 = scene_context.caller_s3;
                            context->caller_s4 = scene_context.caller_s4;
                            context->caller_s5 = scene_context.caller_s5;
                            context->caller_s6 = scene_context.caller_s6;
                            context->caller_s7 = scene_context.caller_s7;
                        }
                        w_u32(0x800A8690u, 0);
                    }
                    if (r_u32(0x800A6E60u) != 1)
                        goto LABEL_65;
                    v1 = r_u32(0x800A9760u);
                    if (!r_u32(0x800A9760u))
                    {
                        if (r_u32(0x800A6E68u) != 0xFFFFFFFFu)
                        {
                            w_u32(0x800A9D5Cu, 30);
                            w_u32(0x800A9A48u, 0);
                            w_u32(0x800A8690u, 2);
                            capture_loadout(&mission_loadout);
                            w_u32(0x800A6E34u, 0);
                            restore_scene_checkpoint(3);
                            initialize_object_heap();
                            {
                                GameGeometryCallContext scene_context;
                                scene_context.stack_pointer = context->stack_pointer;
                                scene_context.return_address = 0x80039BA4u;
                                scene_context.caller_s0 = context->caller_s0;
                                scene_context.caller_s1 = context->caller_s1;
                                scene_context.caller_s2 = context->caller_s2;
                                scene_context.caller_s3 = context->caller_s3;
                                scene_context.caller_s4 = context->caller_s4;
                                scene_context.caller_s5 = context->caller_s5;
                                scene_context.caller_s6 = context->caller_s6;
                                scene_context.caller_s7 = context->caller_s7;
                                sub_8003C2B8(0u, &scene_context);
                                context->caller_s0 = scene_context.caller_s0;
                                context->caller_s1 = scene_context.caller_s1;
                                context->caller_s2 = scene_context.caller_s2;
                                context->caller_s3 = scene_context.caller_s3;
                                context->caller_s4 = scene_context.caller_s4;
                                context->caller_s5 = scene_context.caller_s5;
                                context->caller_s6 = scene_context.caller_s6;
                                context->caller_s7 = scene_context.caller_s7;
                            }
                            {
                                GameGeometryCallContext load_context;
                                load_context.stack_pointer = context->stack_pointer;
                                load_context.return_address = 0x80039BACu;
                                load_context.caller_fp = context->caller_fp;
                                load_context.caller_s0 = context->caller_s0;
                                load_context.caller_s1 = context->caller_s1;
                                load_context.caller_s2 = context->caller_s2;
                                load_context.caller_s3 = context->caller_s3;
                                load_context.caller_s4 = context->caller_s4;
                                load_context.caller_s5 = context->caller_s5;
                                load_context.caller_s6 = context->caller_s6;
                                load_context.caller_s7 = context->caller_s7;
                                sub_8004F938(0u, &load_context);
                                context->caller_fp = load_context.caller_fp;
                                context->caller_s0 = load_context.caller_s0;
                                context->caller_s1 = load_context.caller_s1;
                                context->caller_s2 = load_context.caller_s2;
                                context->caller_s3 = load_context.caller_s3;
                                context->caller_s4 = load_context.caller_s4;
                                context->caller_s5 = load_context.caller_s5;
                                context->caller_s6 = load_context.caller_s6;
                                context->caller_s7 = load_context.caller_s7;
                            }
                            sound_mix.music_active = 1;
                            {
                                GameGeometryCallContext cd_context;
                                cd_context.stack_pointer = context->stack_pointer;
                                cd_context.return_address = 0x80039BBCu;
                                cd_context.caller_s0 = context->caller_s0;
                                cd_context.caller_s1 = context->caller_s1;
                                cd_context.caller_s2 = context->caller_s2;
                                cd_context.caller_s3 = context->caller_s3;
                                cd_context.caller_s4 = context->caller_s4;
                                cd_context.caller_s5 = context->caller_s5;
                                cd_context.caller_s6 = context->caller_s6;
                                cd_context.caller_s7 = context->caller_s7;
                                cd_context.caller_fp = context->caller_fp;
                                sub_80037150(&cd_context);
                                context->caller_s0 = cd_context.caller_s0;
                                context->caller_s1 = cd_context.caller_s1;
                                context->caller_s2 = cd_context.caller_s2;
                                context->caller_s3 = cd_context.caller_s3;
                                context->caller_s4 = cd_context.caller_s4;
                                context->caller_s5 = cd_context.caller_s5;
                                context->caller_s6 = cd_context.caller_s6;
                                context->caller_s7 = cd_context.caller_s7;
                                context->caller_fp = cd_context.caller_fp;
                            }
                            sub_800376C0();
                            sub_800374BC(mission_data.music);
                            VSync(3);
                            VSync(3);
                            VSync(3);
                            VSync(3);
                            w_u32(0x800A6E30u, 1);
                            w_u32(0x800A7E04u, 0);
                            w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                            sub_80035664(2);
                            sub_80079C60(r_u32(0x800A9CE0u), &context->stack_pointer);
                            sub_800356D8();
                            start_screen_fade(180, 12, 3);
                            messages.changed = 0;
                            w_u32(0x800A7E50u, 0);
                            do
                            {
                                MESSAGE_ENTRY *entry = take_message(0);
                                if (!entry)
                                    break;
                                uint32 object_index = entry->id;
                                uint32 object_flag = mission_message(object_index)->priority;
                                if (object_flag != 0u)
                                {
                                    uint32 old_stack = sub_80079C60(0x1F8003FCu, &context->stack_pointer);
                                    w_u32(0x800A9CE0u, old_stack);
                                    messages.selected = entry;
                                    sub_800352C4();
                                    {
                                        uint32 restored_stack = r_u32(0x800A9CE0u);
                                        clear_actor_contacts();
                                        sub_80079C60(restored_stack, &context->stack_pointer);
                                    }
                                }
                                if (messages.discard)
                                    remove_message(entry);
                            } while (1);
                            sub_80036F0C();
                            restore_map_effects();
                            sub_8003570C();
                            reset_viewport();
                            w_u32(0x800A6E30u, 0);
                            w_u32(0x800A8690u, 0);
                            sub_8003CA20();
                            sub_800510D0();
                            sub_8003B8E8(r_u32(0x800A854Cu), 0);
                            if (r_u32(0x800A6E18u) != (sint32)(sint16)r_u16(0x800A6DE0u))
                            {
                                {
                                    uint32 selected;
                                    GameGeometryCallContext call_context;
                                    call_context.stack_pointer = context->stack_pointer;
                                    call_context.return_address = 0x80039D60u;
                                    call_context.caller_s0 = context->caller_s0;
                                    call_context.caller_s1 = context->caller_s1;
                                    call_context.caller_s2 = context->caller_s2;
                                    call_context.caller_s3 = context->caller_s3;
                                    call_context.caller_s4 = context->caller_s4;
                                    call_context.caller_s5 = context->caller_s5;
                                    call_context.caller_s6 = context->caller_s6;
                                    call_context.caller_s7 = context->caller_s7;
                                    selected = sub_8003B574((uint32)(sint32)(sint16)r_u16(0x800A6DE0u), 0u, &call_context);
                                    context->caller_s0 = call_context.caller_s0;
                                    context->caller_s1 = call_context.caller_s1;
                                    context->caller_s2 = call_context.caller_s2;
                                    w_u16(0x800A6DE0u, selected);
                                }
                                {
                                    GameGeometryCallContext scene_context;
                                    scene_context.stack_pointer = context->stack_pointer;
                                    scene_context.return_address = 0x80039D6Cu;
                                    scene_context.caller_s0 = context->caller_s0;
                                    scene_context.caller_s1 = context->caller_s1;
                                    scene_context.caller_s2 = context->caller_s2;
                                    scene_context.caller_s3 = context->caller_s3;
                                    scene_context.caller_s4 = context->caller_s4;
                                    scene_context.caller_s5 = context->caller_s5;
                                    scene_context.caller_s6 = context->caller_s6;
                                    scene_context.caller_s7 = context->caller_s7;
                                    sub_8003C394(&scene_context);
                                    context->caller_s0 = scene_context.caller_s0;
                                    context->caller_s1 = scene_context.caller_s1;
                                    context->caller_s2 = scene_context.caller_s2;
                                    context->caller_s3 = scene_context.caller_s3;
                                    context->caller_s4 = scene_context.caller_s4;
                                    context->caller_s5 = scene_context.caller_s5;
                                    context->caller_s6 = scene_context.caller_s6;
                                    context->caller_s7 = scene_context.caller_s7;
                                }
                            }
                        }
                        w_u32(0x800A6E60u, 0);
                    LABEL_65:
                        v1 = r_u32(0x800A9760u);
                    }
                    if (v1 == 1)
                        w_u32(0x800A6E68u, -1);
                    capture_loadout(&mission_loadout);
                    w_u32(0x800A6E34u, 0);
                    restore_scene_checkpoint(3);
                    initialize_object_heap();
                    {
                        GameGeometryCallContext scene_context;
                        scene_context.stack_pointer = context->stack_pointer;
                        scene_context.return_address = 0x80039DB0u;
                        scene_context.caller_s0 = context->caller_s0;
                        scene_context.caller_s1 = context->caller_s1;
                        scene_context.caller_s2 = context->caller_s2;
                        scene_context.caller_s3 = context->caller_s3;
                        scene_context.caller_s4 = context->caller_s4;
                        scene_context.caller_s5 = context->caller_s5;
                        scene_context.caller_s6 = context->caller_s6;
                        scene_context.caller_s7 = context->caller_s7;
                        sub_8003C2B8(0u, &scene_context);
                        context->caller_s0 = scene_context.caller_s0;
                        context->caller_s1 = scene_context.caller_s1;
                        context->caller_s2 = scene_context.caller_s2;
                        context->caller_s3 = scene_context.caller_s3;
                        context->caller_s4 = scene_context.caller_s4;
                        context->caller_s5 = scene_context.caller_s5;
                        context->caller_s6 = scene_context.caller_s6;
                        context->caller_s7 = scene_context.caller_s7;
                    }
                    {
                        GameGeometryCallContext load_context;
                        load_context.stack_pointer = context->stack_pointer;
                        load_context.return_address = 0x80039DB8u;
                        load_context.caller_fp = context->caller_fp;
                        load_context.caller_s0 = context->caller_s0;
                        load_context.caller_s1 = context->caller_s1;
                        load_context.caller_s2 = context->caller_s2;
                        load_context.caller_s3 = context->caller_s3;
                        load_context.caller_s4 = context->caller_s4;
                        load_context.caller_s5 = context->caller_s5;
                        load_context.caller_s6 = context->caller_s6;
                        load_context.caller_s7 = context->caller_s7;
                        sub_8004F938(0u, &load_context);
                        context->caller_fp = load_context.caller_fp;
                        context->caller_s0 = load_context.caller_s0;
                        context->caller_s1 = load_context.caller_s1;
                        context->caller_s2 = load_context.caller_s2;
                        context->caller_s3 = load_context.caller_s3;
                        context->caller_s4 = load_context.caller_s4;
                        context->caller_s5 = load_context.caller_s5;
                        context->caller_s6 = load_context.caller_s6;
                        context->caller_s7 = load_context.caller_s7;
                    }
                    sound_mix.music_active = 1;
                    if (r_u32(0x800A6E68u) == 0xFFFFFFFFu)
                    {
                        {
                            GameGeometryCallContext cd_context;
                            cd_context.stack_pointer = context->stack_pointer;
                            cd_context.return_address = 0x80039DD8u;
                            cd_context.caller_s0 = context->caller_s0;
                            cd_context.caller_s1 = context->caller_s1;
                            cd_context.caller_s2 = context->caller_s2;
                            cd_context.caller_s3 = context->caller_s3;
                            cd_context.caller_s4 = context->caller_s4;
                            cd_context.caller_s5 = context->caller_s5;
                            cd_context.caller_s6 = context->caller_s6;
                            cd_context.caller_s7 = context->caller_s7;
                            cd_context.caller_fp = context->caller_fp;
                            sub_80037150(&cd_context);
                            context->caller_s0 = cd_context.caller_s0;
                            context->caller_s1 = cd_context.caller_s1;
                            context->caller_s2 = cd_context.caller_s2;
                            context->caller_s3 = cd_context.caller_s3;
                            context->caller_s4 = cd_context.caller_s4;
                            context->caller_s5 = cd_context.caller_s5;
                            context->caller_s6 = cd_context.caller_s6;
                            context->caller_s7 = cd_context.caller_s7;
                            context->caller_fp = cd_context.caller_fp;
                        }
                        sub_800376C0();
                        sub_800374BC(mission_data.music);
                    }
                    else
                    {
                        {
                            GameGeometryCallContext cd_context;
                            cd_context.stack_pointer = context->stack_pointer;
                            cd_context.return_address = 0x80039E00u;
                            cd_context.caller_s0 = context->caller_s0;
                            cd_context.caller_s1 = context->caller_s1;
                            cd_context.caller_s2 = context->caller_s2;
                            cd_context.caller_s3 = context->caller_s3;
                            cd_context.caller_s4 = context->caller_s4;
                            cd_context.caller_s5 = context->caller_s5;
                            cd_context.caller_s6 = context->caller_s6;
                            cd_context.caller_s7 = context->caller_s7;
                            cd_context.caller_fp = context->caller_fp;
                            sub_80037150(&cd_context);
                            context->caller_s0 = cd_context.caller_s0;
                            context->caller_s1 = cd_context.caller_s1;
                            context->caller_s2 = cd_context.caller_s2;
                            context->caller_s3 = cd_context.caller_s3;
                            context->caller_s4 = cd_context.caller_s4;
                            context->caller_s5 = cd_context.caller_s5;
                            context->caller_s6 = cd_context.caller_s6;
                            context->caller_s7 = cd_context.caller_s7;
                            context->caller_fp = cd_context.caller_fp;
                        }
                        sub_800376C0();
                        sub_8003708C();
                    }
                    w_u32(0x800A6E20u, 0);
                    w_u32(0x800A6E24u, 0);
                    reset_weapons();
                    set_nitro(0);
                    sub_800595B8(1);
                    sub_80057A90();
                    player_state.fuel = 100;
                    player_state.health = 2048;
                    set_vehicle_health(2048);
                    v4 = equipped_armor();
                    equip_armor((sint32)(sint16)((uint32)v4 | 0xFFu));
                    w_u32(0x800A9CD8u, 60);
                    w_u32(0x800A9A34u, 0);
                    w_u32(0x800A6258u, 0);
                    player_credits = mission_credits;
                    start_screen_fade(180, 12, 3);
                    w_u32(0x800A6E54u, 1);
                    do
                    {
                        if (r_u32(0x800A9760u) == 1)
                        {
                            set_nitro(0);
                            reset_target_indicator();
                            w_u32(0x800A7BF4u, 0);
                        }
                        else
                        {
                            w_u32(0x800A7BF4u, 1);
                        }
                        w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                        sub_8003B1EC();
                        {
                            uint32 restored_stack = r_u32(0x800A9CE0u);
                            clear_actor_contacts();
                            w_u32(0x800A6E14u, 0u);
                            sub_80079C60(restored_stack, &context->stack_pointer);
                        }
                        v5 = r_u32(0x800A6E20u);
                        if (r_u32(0x800A6E20u) == 11)
                        {
                            sound_pause_loops();
                            sound_stop_all();
                            sub_8005E640();
                            start_screen_fade(180, 12, 1);
                            prune_messages();
                            sub_800330E0();
                            sub_800333C4();
                            w_u32(0x800A8398u, 0);
                            w_u32(0x800A98F4u, 0);
                            w_u32(0x800A84D4u, 1);
                            w_u32(0x800A7E04u, 0);
                            update_scene_actors(2);
                            sound_pause_loops();
                            sound_stop_all();
                            clear_actor_draws();
                            w_u32(0x800A8B30u, 1);
                            sub_800356D8();
                            select_message(0x2000);
                            w_u32(0x800A7E50u, 0);
                            do
                            {
                                w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                w_u32(0x800A6DF0u, show_message(messages.selected));
                                {
                                    uint32 restored_stack = r_u32(0x800A9CE0u);
                                    clear_actor_contacts();
                                    sub_80079C60(restored_stack, &context->stack_pointer);
                                }
                                w_u32(0x800A8398u, 0);
                                w_u32(0x800A98F4u, 0);
                            } while ((sint32)r_u32(0x800A6DF0u) >= 0);
                            reset_viewport();
                            if (r_u32(0x800A6DF0u) == -1 || (sint16)controller_kind() != 2)
                                w_u32(0x800A8B30u, 0);
                            w_u32(0x800A8398u, 0);
                            w_u32(0x800A98F4u, 0);
                            w_u16(0x800A901Cu, 0);
                            sub_80033400();
                            sub_80033100();
                            w_u16(0x800A967Cu, 0);
                            w_u32(0x800A84D4u, 0);
                            start_screen_fade(1, 12, 3);
                            sub_8005E6CC();
                            w_u32(0x800A6E24u, 5);
                            w_u32(0x800A6E54u, 1);
                            v5 = r_u32(0x800A6E20u);
                        }
                        if (v5 == 9)
                        {
                            w_u32(0x800A9D5Cu, 30);
                            w_u32(0x800A6E30u, 1);
                            w_u32(0x800A8398u, 0);
                            w_u32(0x800A98F4u, 0);
                            sub_8005E640();
                            update_scene_actors(2);
                            sound_pause_loops();
                            sound_stop_all();
                            clear_actor_draws();
                            sub_80033478();
                            controller_delay_buttons(64);
                            w_u16(0x800A866Cu, 1);
                            w_u32(0x800A7E04u, 0);
                            sub_800356D8();
                            w_u32(0x800A7E50u, 0);
                            w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                            show_message(messages.playing);
                            {
                                uint32 restored_stack = r_u32(0x800A9CE0u);
                                clear_actor_contacts();
                                sub_80079C60(restored_stack, &context->stack_pointer);
                            }
                            if (messages.discard)
                                remove_message(messages.playing);
                            do
                            {
                                MESSAGE_ENTRY *entry = take_message(1);
                                if (!entry)
                                    break;
                                uint32 object_index = entry->id;
                                uint32 object_flag = mission_message(object_index)->priority;
                                if (object_flag != 0u)
                                {
                                    w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                    show_message(entry);
                                    {
                                        uint32 restored_stack = r_u32(0x800A9CE0u);
                                        clear_actor_contacts();
                                        sub_80079C60(restored_stack, &context->stack_pointer);
                                    }
                                }
                                if (messages.discard)
                                    remove_message(entry);
                            } while (1);
                            sub_8003570C();
                            sub_800334A8();
                            reset_viewport();
                            w_u16(0x800A8B34u, 0);
                            w_u32(0x800A6E30u, 0);
                            sound_pause_loops();
                            sound_stop_all();
                            {
                                GameGeometryCallContext sound_context;
                                sound_context.stack_pointer = context->stack_pointer;
                                sound_context.return_address = 0x8003A248u;
                                sound_context.caller_s0 = context->caller_s0;
                                sound_context.caller_s1 = context->caller_s1;
                                sound_context.caller_s2 = context->caller_s2;
                                sound_context.caller_s3 = context->caller_s3;
                                sound_context.caller_s4 = context->caller_s4;
                                sound_context.caller_s5 = context->caller_s5;
                                sound_context.caller_s6 = context->caller_s6;
                                sound_context.caller_s7 = context->caller_s7;
                                sub_8005B668(&sound_context);
                                context->caller_s0 = sound_context.caller_s0;
                                context->caller_s1 = sound_context.caller_s1;
                                context->caller_s2 = sound_context.caller_s2;
                                context->caller_s3 = sound_context.caller_s3;
                                context->caller_s4 = sound_context.caller_s4;
                                context->caller_s5 = sound_context.caller_s5;
                                context->caller_s6 = sound_context.caller_s6;
                                context->caller_s7 = sound_context.caller_s7;
                            }
                            reset_projection();
                            sub_8005E6CC();
                            w_u32(0x800A6E24u, 5);
                            w_u32(0x800A6E54u, 1);
                            start_screen_fade(1, 12, 3);
                        }
                        v7 = r_u32(0x800A6E20u);
                        if (r_u32(0x800A6E20u) == 6 || r_u32(0x800A6E20u) == 31)
                        {
                            sound_stop_voice(vehicle_audio.nitro);
                            {
                                sint32 second_sound = vehicle_audio.skid;
                                vehicle_audio.nitro = -1;
                                sound_stop_voice(second_sound);
                            }
                            vehicle_audio.skid = -1;
                            if ((sint32)r_u32(0x800A9A34u) >= 40 || (v8 = (sint32)(sint16)(uint16)mission_result, v8 == 2))
                            {
                                {
                                    GameGeometryCallContext bridge = {0};
                                    bridge.stack_pointer = context->stack_pointer;
                                    bridge.return_address = context->return_address;
                                    bridge.caller_s0 = context->caller_s0;
                                    bridge.caller_s1 = context->caller_s1;
                                    bridge.caller_s2 = context->caller_s2;
                                    bridge.caller_s3 = context->caller_s3;
                                    bridge.caller_s4 = context->caller_s4;
                                    bridge.caller_s5 = context->caller_s5;
                                    bridge.caller_s6 = context->caller_s6;
                                    bridge.caller_s7 = context->caller_s7;
                                    bridge.caller_fp = context->caller_fp;
                                    sub_80042D64(2, &bridge);
                                    context->caller_s0 = bridge.caller_s0;
                                    context->caller_s1 = bridge.caller_s1;
                                    context->caller_s2 = bridge.caller_s2;
                                    context->caller_s3 = bridge.caller_s3;
                                    context->caller_s4 = bridge.caller_s4;
                                    context->caller_s5 = bridge.caller_s5;
                                    context->caller_s6 = bridge.caller_s6;
                                    context->caller_s7 = bridge.caller_s7;
                                    context->caller_fp = bridge.caller_fp;
                                }
                                v8 = (sint32)(sint16)(uint16)mission_result;
                            }
                            w_u32(0x800A8E70u, 0);
                            w_u32(0x800A7E04u, 1);
                            if (v8 == 3)
                                w_u32(0x800A6E14u, 1);
                            sub_800356D8();
                            w_u32(0x800A7E50u, 0);
                            do
                            {
                                if (messages.changed)
                                {
                                    messages.changed = 0;
                                }
                                else
                                {
                                    MESSAGE_ENTRY *entry = take_message(0);
                                    if (!entry)
                                        break;
                                    uint32 object_index = entry->id;
                                    uint32 object_flag = mission_message(object_index)->priority;
                                    if (object_flag != 0u)
                                    {
                                        w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                        w_u32(0x800A7E04u, 2);
                                        show_message(entry);
                                        {
                                            uint32 restored_stack = r_u32(0x800A9CE0u);
                                            clear_actor_contacts();
                                            sub_80079C60(restored_stack, &context->stack_pointer);
                                        }
                                    }
                                    if (messages.discard)
                                        remove_message(entry);
                                }
                            } while (1);
                            sound_mix.music_active = 1;
                            sub_8003708C();
                            sub_8003570C();
                            sub_8003CA20();
                            if (r_u32(0x800A9760u) == 1)
                                w_u32(0x800A6E20u, 31);
                            if (r_u32(0x800A6E20u) != 31)
                            {
                                w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                if (!screen_fade.blend)
                                {
                                    GameGeometryCallContext bridge = {0};
                                    bridge.stack_pointer = context->stack_pointer;
                                    bridge.return_address = context->return_address;
                                    bridge.caller_s0 = context->caller_s0;
                                    bridge.caller_s1 = context->caller_s1;
                                    bridge.caller_s2 = context->caller_s2;
                                    bridge.caller_s3 = context->caller_s3;
                                    bridge.caller_s4 = context->caller_s4;
                                    bridge.caller_s5 = context->caller_s5;
                                    bridge.caller_s6 = context->caller_s6;
                                    bridge.caller_s7 = context->caller_s7;
                                    bridge.caller_fp = context->caller_fp;
                                    sub_80042E14(&bridge);
                                    context->caller_s0 = bridge.caller_s0;
                                    context->caller_s1 = bridge.caller_s1;
                                    context->caller_s2 = bridge.caller_s2;
                                    context->caller_s3 = bridge.caller_s3;
                                    context->caller_s4 = bridge.caller_s4;
                                    context->caller_s5 = bridge.caller_s5;
                                    context->caller_s6 = bridge.caller_s6;
                                    context->caller_s7 = bridge.caller_s7;
                                    context->caller_fp = bridge.caller_fp;
                                }
                                {
                                    uint32 restored_stack = r_u32(0x800A9CE0u);
                                    clear_actor_contacts();
                                    sub_80079C60(restored_stack, &context->stack_pointer);
                                }
                                sub_800510D0();
                                restore_scene_checkpoint(3);
                                initialize_object_heap();
                            }
                            prime_frame_counter();
                            w_u16(0x800A901Cu, 0);
                            w_u32(0x800A6E30u, 0);
                            w_u32(0x800A8E70u, 1);
                            mission_result = 4;
                            restore_loadout(&mission_loadout);
                            w_u32(0x800A6E60u, 1);
                            if (!r_u32(0x800A9760u) && !r_u32(0x800A8660u))
                            {
                                w_u32(0x800A84A0u, r_u32(0x800A84A0u) - 1u);
                                if ((sint32)r_u32(0x800A84A0u) <= 0)
                                    w_u32(0x800A6E40u, 1);
                                w_u32(0x800A9CD8u, 60);
                            }
                            w_u32(0x800A6E54u, 0);
                            sub_80057A90();
                            v7 = r_u32(0x800A6E20u);
                        }
                        if (v7 == 5)
                        {
                            sound_stop_voice(vehicle_audio.nitro);
                            {
                                sint32 second_sound = vehicle_audio.skid;
                                vehicle_audio.nitro = -1;
                                sound_stop_voice(second_sound);
                            }
                            vehicle_audio.skid = -1;
                            mission_credits = player_credits;
                            capture_player_record();
                            w_u32(0x800A8E70u, 0);
                            w_u32(0x800A7E04u, 2);
                            v10 = (sint32)(r_u32(0x800A854Cu) + 1u);
                            w_u32(0x800A854Cu, (uint32)v10);
                            if (v10 >= 10)
                            {
                                w_u8(0x800A9872u, 1);
                                w_u16(0x800A906Au, 1);
                            }
                            if (v10 >= 17)
                            {
                                w_u8(0x800A9878u, 1);
                                w_u16(0x800A906Cu, 1);
                            }
                            if (v10 < 26)
                            {
                                sub_800356D8();
                                w_u32(0x800A7E50u, 0);
                                do
                                {
                                    if (messages.changed)
                                    {
                                        messages.changed = 0;
                                    }
                                    else
                                    {
                                        MESSAGE_ENTRY *entry = take_message(0);
                                        if (!entry)
                                            break;
                                        uint32 object_index = entry->id;
                                        uint32 object_flag = mission_message(object_index)->priority;
                                        if (object_flag != 0u)
                                        {
                                            w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                            w_u32(0x800A7E04u, 2);
                                            show_message(entry);
                                            {
                                                uint32 restored_stack = r_u32(0x800A9CE0u);
                                                clear_actor_contacts();
                                                sub_80079C60(restored_stack, &context->stack_pointer);
                                            }
                                        }
                                        if (messages.discard)
                                            remove_message(entry);
                                    }
                                } while (1);
                                sound_mix.music_active = 1;
                                sub_8003708C();
                                sub_8003570C();
                                sub_8003CA20();
                                w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                sub_800734C0();
                                {
                                    GameGeometryCallContext bridge = {0};
                                    bridge.stack_pointer = context->stack_pointer;
                                    bridge.return_address = context->return_address;
                                    bridge.caller_s0 = context->caller_s0;
                                    bridge.caller_s1 = context->caller_s1;
                                    bridge.caller_s2 = context->caller_s2;
                                    bridge.caller_s3 = context->caller_s3;
                                    bridge.caller_s4 = context->caller_s4;
                                    bridge.caller_s5 = context->caller_s5;
                                    bridge.caller_s6 = context->caller_s6;
                                    bridge.caller_s7 = context->caller_s7;
                                    bridge.caller_fp = context->caller_fp;
                                    sub_8004307C(&bridge);
                                    context->caller_s0 = bridge.caller_s0;
                                    context->caller_s1 = bridge.caller_s1;
                                    context->caller_s2 = bridge.caller_s2;
                                    context->caller_s3 = bridge.caller_s3;
                                    context->caller_s4 = bridge.caller_s4;
                                    context->caller_s5 = bridge.caller_s5;
                                    context->caller_s6 = bridge.caller_s6;
                                    context->caller_s7 = bridge.caller_s7;
                                    context->caller_fp = bridge.caller_fp;
                                }
                            }
                            else
                            {
                                w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                                {
                                    GameGeometryCallContext bridge = {0};
                                    bridge.stack_pointer = context->stack_pointer;
                                    bridge.return_address = context->return_address;
                                    bridge.caller_s0 = context->caller_s0;
                                    bridge.caller_s1 = context->caller_s1;
                                    bridge.caller_s2 = context->caller_s2;
                                    bridge.caller_s3 = context->caller_s3;
                                    bridge.caller_s4 = context->caller_s4;
                                    bridge.caller_s5 = context->caller_s5;
                                    bridge.caller_s6 = context->caller_s6;
                                    bridge.caller_s7 = context->caller_s7;
                                    bridge.caller_fp = context->caller_fp;
                                    sub_80042E14(&bridge);
                                    context->caller_s0 = bridge.caller_s0;
                                    context->caller_s1 = bridge.caller_s1;
                                    context->caller_s2 = bridge.caller_s2;
                                    context->caller_s3 = bridge.caller_s3;
                                    context->caller_s4 = bridge.caller_s4;
                                    context->caller_s5 = bridge.caller_s5;
                                    context->caller_s6 = bridge.caller_s6;
                                    context->caller_s7 = bridge.caller_s7;
                                    context->caller_fp = bridge.caller_fp;
                                }
                            }
                            {
                                uint32 restored_stack = r_u32(0x800A9CE0u);
                                clear_actor_contacts();
                                sub_80079C60(restored_stack, &context->stack_pointer);
                            }
                            sub_8003CA20();
                            if (r_u32(0x800A9760u) == 1)
                                w_u32(0x800A6E20u, 31);
                            if (r_u32(0x800A6E20u) != 31)
                            {
                                sub_800510D0();
                                restore_scene_checkpoint(3);
                                initialize_object_heap();
                            }
                            prime_frame_counter();
                            w_u16(0x800A901Cu, 0);
                            w_u32(0x800A6E30u, 0);
                            w_u32(0x800A8E70u, 1);
                            w_u32(0x800A6E34u, 1);
                            if (r_u32(0x800A9760u) == 1)
                                w_u32(0x800A985Cu, 0);
                            else
                                w_u32(0x800A6E20u, 22);
                            w_u32(0x800A6E54u, 0);
                            sub_80057A90();
                            if ((r_u32(0x800A854Cu) & 1) != 0)
                            {
                                w_u32(0x800A84A0u, r_u32(0x800A84A0u) + 1u);
                                if ((sint32)r_u32(0x800A84A0u) >= 4)
                                    w_u32(0x800A84A0u, 4);
                            }
                        }
                        if ((unsigned int)(r_u32(0x800A6E20u) - 30) < 2)
                        {
                            start_screen_fade(1, 12, 3);
                            sub_8003CA20();
                            w_u32(0x800A9CE0u, sub_80079C60(0x1F8003FCu, &context->stack_pointer));
                            {
                                GameGeometryCallContext bridge = {0};
                                bridge.stack_pointer = context->stack_pointer;
                                bridge.return_address = context->return_address;
                                bridge.caller_s0 = context->caller_s0;
                                bridge.caller_s1 = context->caller_s1;
                                bridge.caller_s2 = context->caller_s2;
                                bridge.caller_s3 = context->caller_s3;
                                bridge.caller_s4 = context->caller_s4;
                                bridge.caller_s5 = context->caller_s5;
                                bridge.caller_s6 = context->caller_s6;
                                bridge.caller_s7 = context->caller_s7;
                                bridge.caller_fp = context->caller_fp;
                                sub_80042ED4(&bridge);
                                context->caller_s0 = bridge.caller_s0;
                                context->caller_s1 = bridge.caller_s1;
                                context->caller_s2 = bridge.caller_s2;
                                context->caller_s3 = bridge.caller_s3;
                                context->caller_s4 = bridge.caller_s4;
                                context->caller_s5 = bridge.caller_s5;
                                context->caller_s6 = bridge.caller_s6;
                                context->caller_s7 = bridge.caller_s7;
                                context->caller_fp = bridge.caller_fp;
                            }
                            {
                                uint32 restored_stack = r_u32(0x800A9CE0u);
                                clear_actor_contacts();
                                sub_80079C60(restored_stack, &context->stack_pointer);
                            }
                            if (r_u32(0x800A84DCu) == 1)
                            {
                                w_u32(0x800A6E20u, 2);
                                w_u32(0x800A6E40u, 1);
                                w_u32(0x800A6E34u, 0);
                            }
                            else
                            {
                                sub_8003CA20();
                                sub_800510D0();
                                w_u32(0x800A6E60u, 1);
                                restore_loadout(&mission_loadout);
                                w_u32(0x800A6E54u, 0);
                                sub_80057A90();
                                sub_80073438();
                                w_u32(0x800A9CD8u, 60);
                                w_u32(0x800A6E40u, 0);
                                w_u32(0x800A6E34u, 1);
                                w_u32(0x800A6E20u, 22);
                            }
                        }
                        v13 = r_u32(0x800A6E20u);
                        if (v13 == 2)
                        {
                            sub_8003CA20();
                            sub_800510D0();
                            w_u32(0x800A6E60u, 1);
                            restore_loadout(&mission_loadout);
                            if (!r_u32(0x800A9760u) && !r_u32(0x800A8660u))
                            {
                                w_u32(0x800A84A0u, r_u32(0x800A84A0u) - 1u);
                                if ((sint32)r_u32(0x800A84A0u) <= 0)
                                    w_u32(0x800A6E40u, 1);
                                w_u32(0x800A9CD8u, 60);
                            }
                            w_u32(0x800A6E54u, 0);
                            sub_80057A90();
                            v13 = r_u32(0x800A6E20u);
                        }
                        if (v13 == 3)
                        {
                            sound_mix.music_active = 1;
                            sub_8003708C();
                            w_u32(0x800A6E54u, 0);
                            sub_80057A90();
                        }
                        v14 = (sint32)r_u32(0x800A6E20);
                        if (v14 == 4)
                        {
                            sound_mix.music_active = 1;
                            sub_8003708C();
                            w_u32(0x800A6E54u, 0);
                            sub_80057A90();
                        }
                    } while (r_u32(0x800A6E54u));
                    restore_map_effects();
                    {
                        GameGeometryCallContext sound_context;
                        sound_context.stack_pointer = context->stack_pointer;
                        sound_context.return_address = 0x8003A9A0u;
                        sound_context.caller_s0 = context->caller_s0;
                        sound_context.caller_s1 = context->caller_s1;
                        sound_context.caller_s2 = context->caller_s2;
                        sound_context.caller_s3 = context->caller_s3;
                        sound_context.caller_s4 = context->caller_s4;
                        sound_context.caller_s5 = context->caller_s5;
                        sound_context.caller_s6 = context->caller_s6;
                        sound_context.caller_s7 = context->caller_s7;
                        sub_800360BC(&sound_context);
                        context->caller_s0 = sound_context.caller_s0;
                        context->caller_s1 = sound_context.caller_s1;
                        context->caller_s2 = sound_context.caller_s2;
                        context->caller_s3 = sound_context.caller_s3;
                        context->caller_s4 = sound_context.caller_s4;
                        context->caller_s5 = sound_context.caller_s5;
                        context->caller_s6 = sound_context.caller_s6;
                        context->caller_s7 = sound_context.caller_s7;
                    }
                    if (r_u32(0x800A6E34u) == 1)
                        goto LABEL_167;
                    if (r_u32(0x800A6E40u) == 1)
                        break;
                    if (!r_u32(0x800A6E48u))
                        goto LABEL_167;
                }
                SetDispMask(0);
                w_u32(0x800A6E48u, 0);
                w_u32(0x800A6E34u, 0);
                w_u32(0x800A854Cu, 1);
                close_frame_events();
                w_u32(0x800A9D60u, 0);
            LABEL_167:
                if (r_u32(0x800A6E40u) == 1)
                    goto LABEL_175;
                v14 = r_u32(0x800A6E20u);
                if (v14 == 3)
                {
                    w_u32(0x800A9760u, 0);
                    SetDispMask(0);
                    sub_8003CA20();
                    sub_800510D0();
                    close_frame_events();
                    w_u32(0x800A9D60u, 0);
                    SetDispMask(1);
                    w_u32(0x800A854Cu, 1);
                    w_u32(0x800A6E34u, 0);
                    goto LABEL_175;
                }
                if (v14 == 4)
                {
                    w_u32(0x800A9760u, 0);
                    SetDispMask(0);
                    sub_8003CA20();
                    sub_800510D0();
                    SetDispMask(1);
                    w_u32(0x800A6E20u, 22);
                    w_u32(0x800A6E34u, 1);
                    v14 = (sint32)r_u32(0x800A6E20u);
                }
            } while (v14 != 22);
            restore_scene_checkpoint(2);
            if ((sint32)r_u32(0x800A854Cu) >= 26)
                break;
            w_u32(0x800A6E24u, 0);
            w_u32(0x800A6E60u, 1);
        }
        w_u32(0x800A6E50u, 1);
    LABEL_175:
        if (r_u32(0x800A6E50u) == 1)
        {
            uint32 completion_flags = r_u32(0x800A87E4u);
            clear_actor_contacts();
            w_u32(0x800A87E4u, completion_flags | 8u);
            sub_8003AB60(1u);
            restore_scene_checkpoint(7);
            if (r_u32(0x800A9D60u) == 1)
            {
                close_frame_events();
                w_u32(0x800A9D60u, 0);
            }
            {
                GameSceneCallContext call_context;
                call_context.stack_pointer = context->stack_pointer;
                call_context.return_address = 0x8003AAC0u;
                call_context.caller_s0 = context->caller_s0;
                sub_80059E2C(&call_context);
                context->caller_s0 = call_context.caller_s0;
            }
            {
                GameGeometryCallContext bridge = {0};
                bridge.stack_pointer = context->stack_pointer;
                bridge.return_address = context->return_address;
                bridge.caller_s0 = context->caller_s0;
                bridge.caller_s1 = context->caller_s1;
                bridge.caller_s2 = context->caller_s2;
                bridge.caller_s3 = context->caller_s3;
                bridge.caller_s4 = context->caller_s4;
                bridge.caller_s5 = context->caller_s5;
                bridge.caller_s6 = context->caller_s6;
                bridge.caller_s7 = context->caller_s7;
                bridge.caller_fp = context->caller_fp;
                sub_8003C958(&bridge);
                context->caller_s0 = bridge.caller_s0;
                context->caller_s1 = bridge.caller_s1;
                context->caller_s2 = bridge.caller_s2;
                context->caller_s3 = bridge.caller_s3;
                context->caller_s4 = bridge.caller_s4;
                context->caller_s5 = bridge.caller_s5;
                context->caller_s6 = bridge.caller_s6;
                context->caller_s7 = bridge.caller_s7;
                context->caller_fp = bridge.caller_fp;
            }
            {
                GameGeometryCallContext sound_context;
                sound_context.stack_pointer = context->stack_pointer;
                sound_context.return_address = 0x8003AAD0u;
                sound_context.caller_s0 = context->caller_s0;
                sound_context.caller_s1 = context->caller_s1;
                sound_context.caller_s2 = context->caller_s2;
                sound_context.caller_s3 = context->caller_s3;
                sound_context.caller_s4 = context->caller_s4;
                sound_context.caller_s5 = context->caller_s5;
                sound_context.caller_s6 = context->caller_s6;
                sound_context.caller_s7 = context->caller_s7;
                sub_800360BC(&sound_context);
                context->caller_s0 = sound_context.caller_s0;
                context->caller_s1 = sound_context.caller_s1;
                context->caller_s2 = sound_context.caller_s2;
                context->caller_s3 = sound_context.caller_s3;
                context->caller_s4 = sound_context.caller_s4;
                context->caller_s5 = sound_context.caller_s5;
                context->caller_s6 = sound_context.caller_s6;
                context->caller_s7 = sound_context.caller_s7;
            }
            SpuInit();
            sub_8003AB60(0u);
            w_u32(0x800A87E4u, r_u32(0x800A87E4u) | (4u));
            {
                GameGeometryCallContext bridge = {0};
                bridge.stack_pointer = context->stack_pointer;
                bridge.return_address = context->return_address;
                bridge.caller_s0 = context->caller_s0;
                bridge.caller_s1 = context->caller_s1;
                bridge.caller_s2 = context->caller_s2;
                bridge.caller_s3 = context->caller_s3;
                bridge.caller_s4 = context->caller_s4;
                bridge.caller_s5 = context->caller_s5;
                bridge.caller_s6 = context->caller_s6;
                bridge.caller_s7 = context->caller_s7;
                bridge.caller_fp = context->caller_fp;
                sub_800392B4(&bridge);
                context->caller_s0 = bridge.caller_s0;
                context->caller_s1 = bridge.caller_s1;
                context->caller_s2 = bridge.caller_s2;
                context->caller_s3 = bridge.caller_s3;
                context->caller_s4 = bridge.caller_s4;
                context->caller_s5 = bridge.caller_s5;
                context->caller_s6 = bridge.caller_s6;
                context->caller_s7 = bridge.caller_s7;
                context->caller_fp = bridge.caller_fp;
            }
        }
    }
}
