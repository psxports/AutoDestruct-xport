#include "mission.h"
#include "psx.h"
#include "native_call_dispatch.h"

MESSAGE_QUEUE messages = {.countdown = 2};

void reset_messages(void)
{
    messages.first = messages.last = messages.pending = messages.priority_tail = NULL;
    messages.playing = messages.selected = NULL;
}

static MESSAGE_SUBJECT *add_message_subject(MESSAGE_ENTRY *entry, sint16 id)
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
    return *tail;
}

uint32 queue_message(sint16 id, sint16 actor_id, uint8 event)
{
    FUNCTION_MARKER(0x80030F08u, "1.EXE");
    if (id == -1)
        return 0xFFFFFFFFu;
    messages.changed = 1;
    messages.countdown = 2;
    if (messages.result_pending || !mission_result)
        messages.result_pending = 0;
    else
    {
        messages.result_pending = 1;
        messages.pending = NULL;
        messages.priority_tail = messages.last;
    }

    int priority = 0;
    if (messages.last)
    {
        for (MESSAGE_ENTRY *entry = messages.first; entry; entry = entry->next)
        {
            if (entry->id == id && entry->group == messages.group)
            {
                MESSAGE_SUBJECT *subject = add_message_subject(entry, actor_id);
                return object_heap_base + subject->block.offset + 8u;
            }
        }
        if (!messages.pending || messages.priority_tail->group != messages.group)
            messages.priority_tail = messages.last;
        priority = id && mission_message(id)->priority;
    }

    MESSAGE_ENTRY *entry = (MESSAGE_ENTRY *)allocate_object_block(12, sizeof(MESSAGE_ENTRY));
    if (!entry)
        abort();
    entry->id = id;
    entry->event = event;
    entry->group = (uint8)messages.group;
    if (!messages.last)
        messages.first = messages.priority_tail = messages.last = entry;
    else if (priority)
    {
        entry->next = messages.priority_tail->next;
        messages.priority_tail->next = entry;
        if (messages.last == messages.priority_tail)
            messages.last = entry;
        messages.priority_tail = entry;
    }
    else
    {
        messages.last->next = entry;
        messages.last = entry;
    }
    if (!messages.pending)
        messages.pending = entry;
    MESSAGE_SUBJECT *subject = add_message_subject(entry, actor_id);
    if (priority)
        return object_heap_base + subject->block.offset + 8u;
    if (!id)
        messages.pending = NULL;
    return (uint32)id << 16;
}

MESSAGE_ENTRY *take_message(int priority_only)
{
    FUNCTION_MARKER(0x80030E18u, "1.EXE");
    MESSAGE_ENTRY *entry = messages.pending;
    messages.discard = 0;
    if (!entry)
        return NULL;
    MISSION_MESSAGE *message = mission_message(entry->id);
    if (priority_only && !message->priority)
        return NULL;
    messages.discard = !message->keep && entry != messages.first;
    messages.pending = entry->next;
    return entry;
}

static void unlink_message(MESSAGE_ENTRY *previous, MESSAGE_ENTRY *entry)
{
    if (entry == messages.last)
        messages.last = previous;
    if (entry == messages.priority_tail)
        messages.priority_tail = previous;
    if (entry == messages.selected)
        messages.selected = NULL;
    if (entry == messages.playing)
        messages.playing = NULL;
    previous->next = entry->next;
    defer_object_free(&entry->block);
}

void remove_message(MESSAGE_ENTRY *entry)
{
    FUNCTION_MARKER(0x800313ECu, "1.EXE");
    MESSAGE_ENTRY *previous = messages.first;
    while (previous && previous->next != entry)
    {
        previous = previous->next;
    }
    if (!previous || !entry)
        abort();
    MESSAGE_SUBJECT *subject = entry->subjects;
    while (subject)
    {
        MESSAGE_SUBJECT *next = subject->next;
        defer_object_free(&subject->block);
        subject = next;
    }
    unlink_message(previous, entry);
}

void prune_messages(void)
{
    FUNCTION_MARKER(0x80031290u, "1.EXE");
    MESSAGE_ENTRY *previous = messages.first;
    while (previous && previous->next && previous->next != messages.pending)
    {
        MESSAGE_ENTRY *entry = previous->next;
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
            previous = entry;
        else
            unlink_message(previous, entry);
    }
}

uint32 select_message(uint32 buttons)
{
    FUNCTION_MARKER(0x800339D0u, "1.EXE");
    if (!messages.selected)
        messages.selected = messages.first;
    MESSAGE_ENTRY *original = messages.selected;
    if (!original)
        return 0xFFFFFFFFu;
    if (buttons & 0x2000)
    {
        MESSAGE_ENTRY *cursor = messages.first;
        while (cursor->next && cursor->next != original)
        {
            cursor = cursor->next;
        }
        messages.selected = cursor;
        sub_80078830();
        if (original == messages.selected)
            return 0xFFFFFFFFu;
    }
    if (buttons & 0x8000)
    {
        messages.selected = messages.selected->next ? messages.selected->next : messages.first;
        sub_80078830();
        if (original == messages.selected)
            return 0xFFFFFFFFu;
    }
    return 0;
}
