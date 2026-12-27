#include "map_objects.h"
#include "scene_actors.h"
#include "mission.h"
#include "game_time.h"
#include "game_data.h"
#include "game_display.h"
#include "actor_contacts.h"

typedef struct
{
    uint8 u, v, width, height;
    uint32 mask;
} MARKER_ICON;

static const MARKER_ICON icons[] = {
    {88,  47, 5, 5, 0x00007F},
    {94,  47, 5, 5, 0x7F007F},
    {88,  53, 5, 5, 0x007F00},
    {88,  59, 5, 5, 0x007F7F},
    {94,  59, 5, 5, 0x007F7F},
    {100, 59, 5, 5, 0x007F7F},
    {106, 59, 5, 5, 0x007F7F},
    {88,  53, 5, 5, 0x7F7F7F},
    {88,  47, 5, 5, 0x00007F},
    {94,  47, 5, 5, 0x7F007F},
    {88,  53, 5, 5, 0x007F00},
    {88,  59, 5, 5, 0x007F7F},
    {94,  59, 5, 5, 0x007F7F},
    {100, 59, 5, 5, 0x007F7F},
    {106, 59, 5, 5, 0x007F7F},
    {88,  53, 5, 5, 0x7F1F1F},
    {88,  59, 4, 4, 0x00007F},
};

typedef struct
{
    uint32 falling, color, step;
} MARKER_PULSE;

static MARKER_PULSE pulses[2];

static void advance_marker_pulse(MARKER_PULSE *pulse, uint32 speed)
{
    FUNCTION_MARKER(0x80033764, "1.EXE");
    uint32 delta = speed * frame_ticks * pulse->step;
    if (!pulse->falling)
    {
        pulse->color += delta;
        if ((sint32)pulse->color >= (sint32)(pulse->step << 7))
        {
            pulse->falling = 1;
            pulse->color = pulse->step << 7;
        }
    }
    if (pulse->falling == 1)
    {
        pulse->color -= delta;
        if ((sint32)pulse->step >= (sint32)pulse->color)
        {
            pulse->falling = 0;
            pulse->color = pulse->step;
            pulse->step = 0;
        }
    }
}

static void pulse_marker(uint32 layer, uint32 speed)
{
    FUNCTION_MARKER(0x80033724, "1.EXE");
    pulses[layer].step = 0x10101;
    advance_marker_pulse(&pulses[layer], speed);
}

static void draw_coord_marker(uint32 idx, uint32 world_x, uint32 world_z, uint32 kind, uint32 offset_x, uint32 offset_y)
{
    FUNCTION_MARKER(0x80033B0C, "1.EXE");
    uint32 x = (sint32)world_x / 2560 - 2;
    uint32 z = 126 - (sint32)world_z / 2560;
    if (x >= 129 || z >= 129)
        return;
    SCREEN_SPRITE marker, shadow;
    kind &= 255;
    const MARKER_ICON *icon = &icons[kind];
    init_spr(&shadow, 0x64000040, icon->width, icon->height, 6, icon->u, icon->v, 352, 480);
    init_spr(&marker, 0x54000040, icon->width, icon->height, 6, icon->u, icon->v, 352, 480);
    pos_spr(&shadow, offset_x + x, offset_y + z, 0);
    pos_spr(&marker, offset_x + x, offset_y + z, 0);
    tint_spr(&marker, pulses[idx].color & icon->mask);
    queue_spr(&marker, 179);
    queue_spr(&shadow, 180);
}

static uint32 prepare_subject_marker(uint32 idx, uint32 offset_x, uint32 offset_y, SCREEN_SPRITE *marker, SCREEN_SPRITE *shadow)
{
    FUNCTION_MARKER(0x800334D4, "1.EXE");

    ACTOR *entity = mission_actor((sint16)idx);
    uint32 x = entity->draw.pos.x / 2560 - 2;
    uint32 z = 126 - entity->draw.pos.z / 2560;
    if (x >= 129 || z >= 129 || !(entity->flags & 8))
        return 255;
    if (!(entity->flags & 2))
    {
        uint32 type = entity->kind & 15;
        if (type != 5 && type != 13)
            return 255;
    }
    uint32 kind = entity->kind & 15;
    const MARKER_ICON *icon = &icons[kind];
    init_spr(shadow, 0x64000040, icon->width, icon->height, 6, icon->u, icon->v, 352, 480);
    init_spr(marker, 0x54000040, icon->width, icon->height, 6, icon->u, icon->v, 352, 480);
    uint32 scr_x = ((sint16)offset_x) + x;
    uint32 scr_y = ((sint16)offset_y) + z;
    pos_spr(shadow, scr_x, scr_y, 0);
    pos_spr(marker, scr_x, scr_y, 0);
    return kind;
}

static void draw_message_subjects(uint32 layer, MESSAGE_SUBJECT *subject, uint32 offset_x, uint32 offset_y)
{
    sint32 idx;
    FUNCTION_MARKER(0x800338D8, "1.EXE");
    while (subject)
    {
        SCREEN_SPRITE marker, shadow;
        idx = (sint8)prepare_subject_marker(subject->actor_id, offset_x, offset_y, &marker, &shadow);
        if (idx != -1)
        {
            tint_spr(&marker, pulses[layer].color & icons[idx].mask);
            queue_spr(&marker, 179);
            queue_spr(&shadow, 180);
        }
        subject = subject->next;
    }
}

void draw_map_markers(void)
{
    FUNCTION_MARKER(0x80033D40, "1.EXE");
    pulse_marker(0, 10);
    pulse_marker(1, 3);
    draw_message_subjects(0, messages.sel->subjects, 0xFFFFFF68, 0xFFFFFFEA);
    if (!demo_mode)
    {
        draw_message_subjects(1, messages.head->subjects, 0xFFFFFF68, 0xFFFFFFEA);
        if (mission_targets.markers[0].x || mission_targets.markers[0].z)
            draw_coord_marker(1, mission_targets.markers[0].x, mission_targets.markers[0].z, 2, 0xFFFFFF68, 0xFFFFFFEA);
    }
    for (uint32 i = 0; i < map_objects.marker_count; ++i)
    {
        const MAP_MARKER *entry = &map_objects.markers[i];
        if (entry->kind == 18)
            draw_coord_marker(1, 1024 + 8 * entry->x, 1024 + 8 * entry->z, 16, 0xFFFFFF68, 0xFFFFFFEA);
    }
}
