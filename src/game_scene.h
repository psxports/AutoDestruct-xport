#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include "xport.h"
#include "native_disabled_services.h"

typedef struct GameMainCallContext
{
    uint32 stack_pointer;
    uint32 return_address;
    uint32 caller_s0;
    uint32 caller_s1;
    uint32 caller_s2;
    uint32 caller_s3;
    uint32 caller_a0;
    uint32 caller_a1;
    uint32 caller_a2;
    uint32 caller_a3;
    uint32 caller_s4;
    uint32 caller_s5;
    uint32 caller_s6;
    uint32 caller_s7;
    uint32 caller_fp;
} GameMainCallContext;

typedef struct GameSceneCallContext
{
    uint32 stack_pointer;
    uint32 return_address;
    uint32 caller_s0;
} GameSceneCallContext;

// Required guest-target binding, including callee stack and preserved S0

typedef struct GameGeometryCallContext
{
    uint32 stack_pointer;
    uint32 return_address;
    uint32 caller_s0;
    uint32 caller_s1;
    uint32 caller_s2;
    uint32 caller_s3;
    uint32 caller_s4;
    uint32 caller_s5;
    uint32 caller_s6;
    uint32 caller_s7;
    uint32 caller_fp;
} GameGeometryCallContext;

// Required InitGeom binding with guest CPU, BIOS, GTE and memory effects
void game_call_init_geom(uint32 entry_sp, uint32 return_address);
sint32 sub_8003C058(uint32 width, uint32 height, uint32 projection, GameGeometryCallContext *context);

// Required original-callee bindings with guest stack and return-address context
void game_call_reset_graph(uint32 mode, uint32 entry_sp, uint32 return_address);
uint32 sub_8003C0C4(GameGeometryCallContext *context);

uint32 sub_8003C114(GameGeometryCallContext *context);


typedef struct GameCallbackCallContext
{
    uint32 stack_pointer;
    uint32 return_address;
    uint32 caller_fp;
} GameCallbackCallContext;




#endif
