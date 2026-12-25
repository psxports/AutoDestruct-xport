#include "collision_shapes.h"
#include "game_display.h"
#include "game_time.h"
#include "native_call_dispatch.h"

uint64 native_dispatch_group_0(uint32 target, uint32 argument_count, va_list args)
{
    uint64 result;
    switch (target)
    {
        case 0x80029538u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 index = (uint32)va_arg(args, uint32);
            result = sub_80029538(index);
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
        case 0x80029D44u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80029D44(p0);
            break;
        }
        case 0x8002A300u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002A300(p0);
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
        case 0x8002DFF8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8002DFF8(p0, p1, p2);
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
            result = (uint64)record_centiseconds(p0, p1, p2, p3);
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
        default:
            abort();
    }
    return result;
}
