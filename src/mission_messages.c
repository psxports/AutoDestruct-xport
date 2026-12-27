#include <stdlib.h>

#include "message_view.h"
#include "mission.h"
#include "psx.h"

MESSAGE_QUEUE messages = {.countdown = 2};

void reset_messages(void)
{
    messages.head = messages.tail = messages.pending = messages.priority_tail = NULL;
    messages.playing = messages.sel = NULL;
}

static void add_message_subject(MESSAGE_ENTRY *entry, sint16 id)
{
    MESSAGE_SUBJECT **tail = &entry->subjects;
    while (*tail)
    {
        tail = &(*tail)->next;
    }
    *tail = (MESSAGE_SUBJECT *)allocate_object_block(8, sizeof(MESSAGE_SUBJECT));
    if (!*tail)
        abort();
    (*tail)->actor_id = id;
}

void queue_message(sint16 id, sint16 actor_id, uint8 event)
{
    FUNCTION_MARKER(0x80030F08, "1.EXE");
    if (id == -1)
        return;
    messages.changed = 1;
    messages.countdown = 2;
    if (messages.result_pending || !mission_result)
        messages.result_pending = 0;
    else
    {
        messages.result_pending = 1;
        messages.pending = NULL;
        messages.priority_tail = messages.tail;
    }

    int priority = 0;
    if (messages.tail)
    {
        for (MESSAGE_ENTRY *entry = messages.head; entry; entry = entry->next)
        {
            if (entry->id == id && entry->grp == messages.grp)
            {
                add_message_subject(entry, actor_id);
                return;
            }
        }
        if (!messages.pending || messages.priority_tail->grp != messages.grp)
            messages.priority_tail = messages.tail;
        priority = id && mission_message(id)->priority;
    }

    MESSAGE_ENTRY *entry = (MESSAGE_ENTRY *)allocate_object_block(12, sizeof(MESSAGE_ENTRY));
    if (!entry)
        abort();
    entry->id = id;
    entry->event = event;
    entry->grp = (uint8)messages.grp;
    if (!messages.tail)
        messages.head = messages.priority_tail = messages.tail = entry;
    else if (priority)
    {
        entry->next = messages.priority_tail->next;
        messages.priority_tail->next = entry;
        if (messages.tail == messages.priority_tail)
            messages.tail = entry;
        messages.priority_tail = entry;
    }
    else
    {
        messages.tail->next = entry;
        messages.tail = entry;
    }
    if (!messages.pending)
        messages.pending = entry;
    add_message_subject(entry, actor_id);
    if (priority)
        return;
    if (!id)
        messages.pending = NULL;
}

MESSAGE_ENTRY *take_message(int priority_only)
{
    FUNCTION_MARKER(0x80030E18, "1.EXE");
    MESSAGE_ENTRY *entry = messages.pending;
    messages.discard = 0;
    if (!entry)
        return NULL;
    MISSION_MESSAGE *message = mission_message(entry->id);
    if (priority_only && !message->priority)
        return NULL;
    messages.discard = !message->keep && entry != messages.head;
    messages.pending = entry->next;
    return entry;
}

static void unlink_message(MESSAGE_ENTRY *prev, MESSAGE_ENTRY *entry)
{
    if (entry == messages.tail)
        messages.tail = prev;
    if (entry == messages.priority_tail)
        messages.priority_tail = prev;
    if (entry == messages.sel)
        messages.sel = NULL;
    if (entry == messages.playing)
        messages.playing = NULL;
    prev->next = entry->next;
    defer_object_free(&entry->block);
}

void remove_message(MESSAGE_ENTRY *entry)
{
    FUNCTION_MARKER(0x800313EC, "1.EXE");
    MESSAGE_ENTRY *prev = messages.head;
    while (prev && prev->next != entry)
    {
        prev = prev->next;
    }
    if (!prev || !entry)
        abort();
    MESSAGE_SUBJECT *subject = entry->subjects;
    while (subject)
    {
        MESSAGE_SUBJECT *next = subject->next;
        defer_object_free(&subject->block);
        subject = next;
    }
    unlink_message(prev, entry);
}

void prune_messages(void)
{
    FUNCTION_MARKER(0x80031290, "1.EXE");
    MESSAGE_ENTRY *prev = messages.head;
    while (prev && prev->next && prev->next != messages.pending)
    {
        MESSAGE_ENTRY *entry = prev->next;
        MESSAGE_SUBJECT **link = &entry->subjects;
        while (*link)
        {
            MESSAGE_SUBJECT *subject = *link;
            if (mission_actor(subject->actor_id)->mission_active)
                link = &subject->next;
            else
            {
                *link = subject->next;
                defer_object_free(&subject->block);
            }
        }
        if (entry->subjects)
            prev = entry;
        else
            unlink_message(prev, entry);
    }
}

sint32 select_message(uint32 buttons)
{
    FUNCTION_MARKER(0x800339D0, "1.EXE");
    if (!messages.sel)
        messages.sel = messages.head;
    MESSAGE_ENTRY *original = messages.sel;
    if (!original)
        return -1;
    if (buttons & 0x2000)
    {
        MESSAGE_ENTRY *cursor = messages.head;
        while (cursor->next && cursor->next != original)
        {
            cursor = cursor->next;
        }
        messages.sel = cursor;
        reset_message_panel();
        if (original == messages.sel)
            return -1;
    }
    if (buttons & 0x8000)
    {
        messages.sel = messages.sel->next ? messages.sel->next : messages.head;
        reset_message_panel();
        if (original == messages.sel)
            return -1;
    }
    return 0;
}
