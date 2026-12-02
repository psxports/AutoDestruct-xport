#include "native_call_dispatch.h"

uint64 native_dispatch_group_0(uint32 target, uint32 argument_count, va_list args)
{
    uint64 result;
    switch (target)
    {
        case 0x8002230Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 slot = (uint32)va_arg(args, uint32);
            uint32 tile = (uint32)va_arg(args, uint32);
            result = sub_8002230C(slot, tile);
            break;
        }
        case 0x80022528u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = sub_80022528();
            break;
        }
        case 0x800225D8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 packed = (uint32)va_arg(args, uint32);
            result = sub_800225D8(packed);
            break;
        }
        case 0x80029538u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 index = (uint32)va_arg(args, uint32);
            result = sub_80029538(index);
            break;
        }
        case 0x80031770u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_80031770();
            result = 0u;
            break;
        }
        case 0x80032388u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 password = (uint32)va_arg(args, uint32);
            result = sub_80032388(password);
            break;
        }
        case 0x80032620u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = sub_80032620();
            break;
        }
        case 0x800326BCu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = sub_800326BC();
            break;
        }

        case 0x8002A364u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_8002A364(object);
            break;
        }
        case 0x80026F98u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80026F98(object);
            break;
        }
        case 0x80033418u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 selection = (uint32)va_arg(args, uint32);
            result = sub_80033418(selection);
            break;
        }

        case 0x800325BCu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 text = (uint32)va_arg(args, uint32);
            uint32 value = (uint32)va_arg(args, uint32);
            result = sub_800325BC(text, value);
            break;
        }
        case 0x80032E6Cu:
        {
            native_dispatch_require(target, argument_count, 7u);
            uint32 unused = (uint32)va_arg(args, uint32);
            uint32 color = (uint32)va_arg(args, uint32);
            uint32 first = (uint32)va_arg(args, uint32);
            uint32 second = (uint32)va_arg(args, uint32);
            uint32 third = (uint32)va_arg(args, uint32);
            uint32 x = (uint32)va_arg(args, uint32);
            uint32 y = (uint32)va_arg(args, uint32);
            result = sub_80032E6C(unused, color, first, second, third, x, y);
            break;
        }

        case 0x80028F78u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 reason = (uint32)va_arg(args, uint32);
            result = sub_80028F78(object, reason);
            break;
        }
        case 0x80028E98u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80028E98(object);
            break;
        }
        case 0x8001545Cu:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001545C(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x80015E0Cu:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80015E0C(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x80016770u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80016770(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x800170D0u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800170D0(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x80017550u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80017550(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x800176BCu:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800176BC(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x80017FD0u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80017FD0(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x800188E4u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800188E4(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x80018D44u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80018D44(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x80019220u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80019220(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001937Cu:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001937C(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001998Cu:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001998C(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001A110u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001A110(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001A660u:
        {
            native_dispatch_require(target, argument_count, 7u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            // Original eight-argument terrain ABI includes an unused fifth argument
            if (argument_count != 7u && argument_count != 8u)
            {
#ifndef NDEBUG
                fprintf(stderr, "Native terrain call %08X requires 7 scalar or 8 original arguments\n", target);
#endif
                abort();
            }
            if (argument_count == 8u)
                (void)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001A660(p0, p1, p2, p3, p4, p5, p6);
            break;
        }
        case 0x8001A838u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001A838(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001A9B4u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001A9B4(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001AE8Cu:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001AE8C(p0, p1, p2, p3, p4);
            break;
        }
        case 0x8001B3B4u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001B3B4(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001B560u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001B560(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001B76Cu:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001B76C(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001BB70u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001BB70(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001BF94u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001BF94(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001C114u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001C114(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001C25Cu:
        {
            native_dispatch_require(target, argument_count, 7u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            // Original eight-argument terrain ABI includes an unused fifth argument
            if (argument_count != 7u && argument_count != 8u)
            {
#ifndef NDEBUG
                fprintf(stderr, "Native terrain call %08X requires 7 scalar or 8 original arguments\n", target);
#endif
                abort();
            }
            if (argument_count == 8u)
                (void)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001C25C(p0, p1, p2, p3, p4, p5, p6);
            break;
        }
        case 0x8001C384u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001C384(p0, p1, p2, p3, p4, p5, p6, p7);
            break;
        }
        case 0x8001C52Cu:
        {
            native_dispatch_require(target, argument_count, 10u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            uint32 p9 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001C52C(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9);
            break;
        }
        case 0x8001CB7Cu:
        {
            native_dispatch_require(target, argument_count, 10u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            uint32 p9 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001CB7C(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9);
            break;
        }
        case 0x8001D204u:
        {
            native_dispatch_require(target, argument_count, 10u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            uint32 p9 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001D204(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9);
            break;
        }
        case 0x8001D870u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001D870(p0, p1, p2, p3, p4);
            break;
        }
        case 0x8001DDA4u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001DDA4(p0, p1, p2, p3, p4);
            break;
        }
        case 0x8001E2C0u:
        {
            native_dispatch_require(target, argument_count, 9u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001E2C0(p0, p1, p2, p3, p4, p5, p6, p7, p8);
            break;
        }
        case 0x8001EABCu:
        {
            native_dispatch_require(target, argument_count, 10u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            uint32 p9 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001EABC(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9);
            break;
        }
        case 0x8001F008u:
        {
            native_dispatch_require(target, argument_count, 11u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            uint32 p9 = (uint32)va_arg(args, uint32);
            uint32 p10 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001F008(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);
            break;
        }
        case 0x8001F690u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8001F690();
            break;
        }
        case 0x8001F850u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_8001F850();
            result = 0;
            break;
        }
        case 0x8001F868u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8001F868(p0, p1, p2, p3, p4);
            break;
        }
        case 0x8001F968u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8001F968();
            break;
        }
        case 0x8001FF7Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8001FF7C(p0, &p1);
            break;
        }
        case 0x800202B0u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800202B0(p0);
            break;
        }
        case 0x80020300u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80020300(p0, p1, p2, p3, p4);
            break;
        }
        case 0x800205C8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800205C8(p0, p1, p2);
            break;
        }
        case 0x8002062Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8002062C();
            break;
        }
        case 0x8002066Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002066C(p0);
            break;
        }
        case 0x80020764u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80020764(p0, p1, p2, p3);
            break;
        }
        case 0x80020AB4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80020AB4(p0, p1, p2);
            break;
        }
        case 0x80020C60u:
        {
            native_dispatch_require(target, argument_count, 8u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p4 = {0};
            p4.stack_pointer = native_dispatch_stack(target, argument_count, 4u, args);
            result = (uint64)sub_80020C60(p0, p1, p2, p3, &p4);
            break;
        }
        case 0x80020D98u:
        {
            native_dispatch_require(target, argument_count, 7u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = native_dispatch_stack(target, argument_count, 4u, args);
            result = (uint64)sub_80020D98(p0, p1, p2, p3, p4);
            break;
        }
        case 0x80020E30u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80020E30();
            break;
        }
        case 0x80020E68u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80020E68(p0, p1);
            break;
        }
        case 0x80021144u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameSceneCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_80021144(p0, &p1);
            break;
        }
        case 0x80021200u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80021200(p0);
            break;
        }
        case 0x800212ECu:
        {
            native_dispatch_require(target, argument_count, 3u);
            sint32 p0 = (sint32)va_arg(args, uint32);
            sint32 p1 = (sint32)va_arg(args, uint32);
            sint32 p2 = (sint32)va_arg(args, uint32);
            result = (uint64)sub_800212EC(p0, p1, p2);
            break;
        }
        case 0x8002133Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8002133C();
            break;
        }
        case 0x80021368u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80021368();
            break;
        }
        case 0x800213F4u:
        {
            native_dispatch_require(target, argument_count, 6u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800213F4(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x800214C8u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800214C8(p0, p1);
            break;
        }
        case 0x80021550u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80021550(&p0);
            break;
        }
        case 0x800215A0u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_800215A0(&p0);
            break;
        }
        case 0x80021718u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80021718(p0, p1);
            break;
        }
        case 0x800219E8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800219E8();
            break;
        }
        case 0x80021BB0u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80021BB0(p0, p1);
            break;
        }
        case 0x80021E94u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80021E94();
            break;
        }
        case 0x80021F80u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80021F80();
            break;
        }
        case 0x8002201Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002201C(p0, p1);
            break;
        }
        case 0x800226E4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_800226E4(p0, &p1);
            break;
        }
        case 0x80022744u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p2 = {0};
            p2.stack_pointer = native_dispatch_stack(target, argument_count, 2u, args);
            result = (uint64)sub_80022744(p0, p1, &p2);
            break;
        }
        case 0x800227C4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800227C4(p0);
            break;
        }
        case 0x8002289Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002289C(p0);
            break;
        }
        case 0x800228DCu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800228DC();
            break;
        }
        case 0x80022908u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80022908(p0, p1, p2);
            break;
        }
        case 0x80022A68u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80022A68(p0);
            break;
        }
        case 0x80022FF8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80022FF8(p0, p1, p2, p3);
            break;
        }
        case 0x80023228u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80023228(p0, p1, p2, p3, p4);
            break;
        }
        case 0x80023388u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80023388(p0);
            break;
        }
        case 0x8002349Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002349C(p0, p1);
            break;
        }
        case 0x80023918u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80023918(p0, p1, p2, p3);
            break;
        }
        case 0x80023A7Cu:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80023A7C(p0, p1, p2, p3, p4);
            break;
        }
        case 0x80023C20u:
        {
            native_dispatch_require(target, argument_count, 6u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80023C20(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x800245ACu:
        {
            native_dispatch_require(target, argument_count, 6u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800245AC(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x80024820u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80024820(p0, p1);
            break;
        }
        case 0x80024B28u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80024B28(p0);
            break;
        }
        case 0x80024C9Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80024C9C(p0);
            break;
        }
        case 0x800255FCu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800255FC(p0);
            break;
        }
        case 0x80025874u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80025874(p0, p1, p2);
            break;
        }
        case 0x80025924u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80025924(p0);
            break;
        }
        case 0x80026BC4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80026BC4(p0);
            break;
        }
        case 0x80027024u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80027024(p0);
            break;
        }
        case 0x800283D4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800283D4(p0, p1, p2);
            break;
        }
        case 0x800284E8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800284E8(p0, p1, p2, p3);
            break;
        }
        case 0x800287B4u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800287B4(p0, p1, p2, p3);
            break;
        }
        case 0x800290B8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800290B8(p0);
            break;
        }
        case 0x8002912Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p2 = {0};
            p2.stack_pointer = native_dispatch_stack(target, argument_count, 2u, args);
            result = (uint64)sub_8002912C(p0, p1, &p2);
            break;
        }
        case 0x800296B0u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800296B0(p0);
            break;
        }
        case 0x80029758u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029758(p0, p1);
            break;
        }
        case 0x80029884u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029884(p0, p1);
            break;
        }
        case 0x800298A8u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800298A8(p0, p1);
            break;
        }
        case 0x80029968u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80029968();
            break;
        }
        case 0x80029970u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029970(p0, p1, p2, p3, p4);
            break;
        }
        case 0x80029A1Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029A1C(p0, p1);
            break;
        }
        case 0x80029AF4u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80029AF4(&p0);
            break;
        }
        case 0x80029C80u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = native_dispatch_stack(target, argument_count, 4u, args);
            result = (uint64)sub_80029C80(p0, p1, p2, p3, p4);
            break;
        }
        case 0x80029D44u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029D44(p0);
            break;
        }
        case 0x80029DDCu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029DDC(p0, p1, p2);
            break;
        }
        case 0x80029EECu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029EEC(p0, p1, p2);
            break;
        }
        case 0x8002A090u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A090(p0, p1, p2);
            break;
        }
        case 0x8002A300u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A300(p0);
            break;
        }
        case 0x8002A38Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A38C(p0, p1, p2);
            break;
        }
        case 0x8002A5DCu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A5DC(p0, p1);
            break;
        }
        case 0x8002A8F0u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A8F0(p0);
            break;
        }
        case 0x8002A908u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A908(p0, p1);
            break;
        }
        case 0x8002AA2Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002AA2C(p0, p1, p2);
            break;
        }
        case 0x8002ACCCu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002ACCC(p0, p1, p2);
            break;
        }
        case 0x8002AF4Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002AF4C(p0, p1, p2);
            break;
        }
        case 0x8002B198u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002B198(p0, p1);
            break;
        }
        case 0x8002B224u:
        {
            native_dispatch_require(target, argument_count, 6u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002B224(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x8002B6A8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002B6A8(p0);
            break;
        }
        case 0x8002B7FCu:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002B7FC(p0, p1, p2, p3);
            break;
        }
        case 0x8002B93Cu:
        {
            native_dispatch_require(target, argument_count, 6u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002B93C(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x8002BC6Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002BC6C(p0, p1, p2);
            break;
        }
        case 0x8002BE3Cu:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002BE3C(p0, p1, p2, p3);
            break;
        }
        case 0x8002C9D4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002C9D4(p0, p1, p2);
            break;
        }
        case 0x8002CE90u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002CE90(p0, p1, p2, p3);
            break;
        }
        case 0x8002D348u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002D348(p0, p1, p2, p3);
            break;
        }
        case 0x8002D7D4u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002D7D4(p0, p1, p2, p3);
            break;
        }
        case 0x8002DA84u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8002DA84();
            break;
        }
        case 0x8002DC94u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8002DC94();
            break;
        }
        case 0x8002DFF8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002DFF8(p0, p1, p2);
            break;
        }
        case 0x8002E310u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p3 = {0};
            p3.stack_pointer = native_dispatch_stack(target, argument_count, 3u, args);
            result = (uint64)sub_8002E310(p0, p1, p2, &p3);
            break;
        }
        case 0x8002EAE4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002EAE4(p0, p1, p2);
            break;
        }
        case 0x8002EDDCu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002EDDC(p0);
            break;
        }
        case 0x8002F3FCu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002F3FC(p0, p1);
            break;
        }
        case 0x8002F7E0u:
        {
            native_dispatch_require(target, argument_count, 10u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            uint32 p6 = (uint32)va_arg(args, uint32);
            uint32 p7 = (uint32)va_arg(args, uint32);
            uint32 p8 = (uint32)va_arg(args, uint32);
            uint32 p9 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002F7E0(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9);
            break;
        }
        case 0x8002FC90u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002FC90(p0, p1, p2, p3);
            break;
        }
        case 0x80030040u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80030040(p0, p1, p2, p3);
            break;
        }
        case 0x80030214u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80030214(p0, p1);
            break;
        }
        case 0x80030678u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80030678(p0, p1);
            break;
        }
        case 0x8003095Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8003095C(p0);
            break;
        }
        case 0x80030BACu:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80030BAC(p0, p1, p2, p3, p4);
            break;
        }
        case 0x80030E18u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80030E18(p0);
            break;
        }
        case 0x80030F08u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80030F08(p0, p1, p2);
            break;
        }
        case 0x80031290u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80031290();
            break;
        }
        case 0x800313ECu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800313EC(p0);
            break;
        }
        case 0x800314A8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800314A8();
            break;
        }
        case 0x80031754u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_80031754();
            result = 0;
            break;
        }
        case 0x80031A54u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80031A54(p0, p1);
            break;
        }
        case 0x80031B20u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80031B20(p0, p1, p2);
            break;
        }
        case 0x80031B6Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80031B6C(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80031BBCu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80031BBC(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80031C1Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80031C1C(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80031CC0u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            sub_80031CC0(p0, p1);
            result = 0;
            break;
        }
        case 0x80031CE8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            sub_80031CE8(p0, p1, p2, p3);
            result = 0;
            break;
        }
        case 0x80031D50u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            sub_80031D50(p0, p1, p2, p3);
            result = 0;
            break;
        }
        case 0x80031DC8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80031DC8(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80031E30u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80031E30(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80031EA8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80031EA8(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x800327C8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800327C8();
            break;
        }
        case 0x800329ECu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800329EC();
            break;
        }
        case 0x80032AD8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80032AD8(p0, p1, p2, p3);
            break;
        }
        case 0x80032B4Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80032B4C();
            break;
        }
        case 0x80032D80u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80032D80();
            break;
        }
        case 0x80032F44u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80032F44();
            break;
        }
        case 0x800330D4u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800330D4();
            break;
        }
        case 0x800330E0u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800330E0();
            break;
        }
        case 0x80033100u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80033100();
            break;
        }
        case 0x80033120u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80033120();
            break;
        }
        case 0x8003315Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = va_arg(args, uint32);
            result = (uint64)sub_8003315C(p0);
            break;
        }
        case 0x800331D8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_800331D8();
            result = 0;
            break;
        }
        case 0x80033200u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80033200();
            break;
        }
        case 0x800333C4u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_800333C4();
            break;
        }
        case 0x80033400u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80033400();
            break;
        }
        case 0x80033478u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80033478();
            break;
        }
        case 0x800334A8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_800334A8();
            result = 0;
            break;
        }
        case 0x800334D4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800334D4(p0, p1, p2);
            break;
        }
        case 0x80033724u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80033724(p0, p1);
            break;
        }
        case 0x80033764u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80033764(p0, p1);
            break;
        }
        case 0x800338D8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            sub_800338D8(p0, p1, p2, p3);
            result = 0;
            break;
        }
        case 0x800339D0u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800339D0(p0);
            break;
        }
        case 0x80033B0Cu:
        {
            native_dispatch_require(target, argument_count, 6u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80033B0C(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x80033D40u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_80033D40();
            result = 0;
            break;
        }
        case 0x80033E90u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80033E90();
            break;
        }
        case 0x80033EF8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80033EF8(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x8002E640:
        {
            native_dispatch_require(target, argument_count, 4);
            uint32 position = (uint32)va_arg(args, uint32);
            uint32 normal = (uint32)va_arg(args, uint32);
            uint32 mode = (uint32)va_arg(args, uint32);
            uint32 tag = (uint32)va_arg(args, uint32);
            result = sub_8002E640(position, normal, mode, tag);
            break;
        }
        default:
            abort();
    }
    return result;
}
