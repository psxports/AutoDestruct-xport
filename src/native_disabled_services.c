#include "native_disabled_services.h"

sint32 ad_todo_service(void)
{
    return 0;
}

uint32 ad_todo_service_unsigned(void)
{
    return 0;
}

uint32 ad_todo_card_exist(uint32 channel)
{
    return 0;
}

uint32 ad_todo_card_sync(uint32 mode, uint32 command, uint32 result)
{
    if (command)
        w_u32(command, 0);
    if (result)
        w_u32(result, 1);
    return 1;
}

uint32 ad_todo_card_open(uint32 channel, uint32 filename, uint32 mode)
{
    return 1;
}

uint32 ad_todo_card_read(uint32 channel, uint32 filename, uint32 output, uint32 offset, uint32 length)
{
    return 1;
}
