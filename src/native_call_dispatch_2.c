#include "placement_effect.h"
#include "game_trig.h"
#include "native_call_dispatch.h"

uint64 native_dispatch_group_2(uint32 target, uint32 argument_count, va_list args)
{
    uint64 result;
    switch (target)
    {

        case 0x800514A0u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 angle = (uint32)va_arg(args, uint32);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_800514A0(angle, object);
            break;
        }
        case 0x800518C4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 angle = (uint32)va_arg(args, uint32);
            result = sub_800518C4(angle);
            break;
        }
        case 0x80051BA4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 motion = (uint32)va_arg(args, uint32);
            result = sub_80051BA4(object, motion);
            break;
        }
        case 0x80051A8Cu:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 motion = (uint32)va_arg(args, uint32);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 offsets = (uint32)va_arg(args, uint32);
            uint32 previous = (uint32)va_arg(args, uint32);
            uint32 emit_effect = (uint32)va_arg(args, uint32);
            result = sub_80051A8C(motion, object, offsets, previous, emit_effect);
            break;
        }
        case 0x80051D54u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80051D54(object);
            break;
        }
        case 0x80051C70u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80051C70(object);
            break;
        }
        case 0x80053890u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 allocation = (uint32)va_arg(args, uint32);
            result = sub_80053890(object, allocation);
            break;
        }

        case 0x80052284u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80052284(object);
            break;
        }

        case 0x8005B76Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 camera = (uint32)va_arg(args, uint32);
            result = sub_8005B76C(camera);
            break;
        }
        case 0x8005B32Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 current = (uint32)va_arg(args, uint32);
            uint32 target = (uint32)va_arg(args, uint32);
            uint32 step = (uint32)va_arg(args, uint32);
            result = sub_8005B32C(current, target, step);
            break;
        }
        case 0x8005DBA4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 camera = (uint32)va_arg(args, uint32);
            uint32 angle = (uint32)va_arg(args, uint32);
            result = sub_8005DBA4(camera, angle);
            break;
        }
        case 0x80052988u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80052988(object);
            break;
        }
        case 0x80052B28u:
        {
            native_dispatch_require(target, argument_count, 5u);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 unused = (uint32)va_arg(args, uint32);
            uint32 angular_y = (uint32)va_arg(args, uint32);
            uint32 angular_z = (uint32)va_arg(args, uint32);
            uint32 angular_extra = (uint32)va_arg(args, uint32);
            result = sub_80052B28(object, unused, angular_y, angular_z, angular_extra);
            break;
        }
        case 0x80052C00u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 mode = (uint32)va_arg(args, uint32);
            result = sub_80052C00(object, mode);
            break;
        }
        case 0x80052C58u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80052C58(object);
            break;
        }
        case 0x80052C78u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_80052C78(object);
            break;
        }

        case 0x8005CBC8u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 mode = (uint32)va_arg(args, uint32);
            uint32 position = (uint32)va_arg(args, uint32);
            result = sub_8005CBC8(mode, position);
            break;
        }
        case 0x8005CC08u:
        case 0x8005CC34u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = target == 0x8005CC08u ? sub_8005CC08(object) : sub_8005CC34(object);
            break;
        }
        case 0x8005E2BCu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 object = (uint32)va_arg(args, uint32);
            result = sub_8005E2BC(object);
            break;
        }
        case 0x8004915Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004915C(p0);
            break;
        }
        case 0x800494F4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800494F4(p0, p1);
            break;
        }
        case 0x80049648u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80049648(p0, p1, p2);
            break;
        }
        case 0x80049814u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80049814(p0);
            break;
        }
        case 0x800498D4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800498D4(p0, p1);
            break;
        }
        case 0x80049AC0u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80049AC0(p0, p1);
            break;
        }
        case 0x80049FBCu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80049FBC(p0);
            break;
        }
        case 0x8004A17Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004A17C(p0);
            break;
        }
        case 0x8004AA30u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004AA30(p0);
            break;
        }
        case 0x8004AB4Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004AB4C(p0);
            break;
        }
        case 0x8004BC94u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004BC94(p0);
            break;
        }
        case 0x8004C8F4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004C8F4(p0, p1);
            break;
        }
        case 0x8004CAD4u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004CAD4(p0, p1, p2, p3);
            break;
        }
        case 0x8004D04Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004D04C(p0);
            break;
        }
        case 0x8004D184u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004D184(p0);
            break;
        }
        case 0x8004D730u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004D730(p0);
            break;
        }
        case 0x8004D874u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004D874(p0);
            break;
        }
        case 0x8004E6A4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p2 = {0};
            p2.stack_pointer = native_dispatch_stack(target, argument_count, 2u, args);
            result = (uint64)sub_8004E6A4(p0, p1, &p2);
            break;
        }
        case 0x8004E80Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004E80C(p0, p1, p2);
            break;
        }
        case 0x8004E954u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004E954(p0);
            break;
        }
        case 0x8004EC84u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004EC84(p0);
            break;
        }
        case 0x8004ED64u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004ED64(p0);
            break;
        }
        case 0x8004F2F8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004F2F8(p0);
            break;
        }
        case 0x8004F394u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8004F394(p0, p1, p2, p3);
            break;
        }
        case 0x8004F938u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8004F938(p0, &p1);
            break;
        }
        case 0x800510D0u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_800510D0();
            result = 0;
            break;
        }
        case 0x80051328u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80051328(p0, p1, p2);
            break;
        }
        case 0x800535DCu:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p4 = {0};
            p4.stack_pointer = native_dispatch_stack(target, argument_count, 4u, args);
            result = (uint64)sub_800535DC(p0, p1, p2, p3, &p4);
            break;
        }
        case 0x800537E8u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800537E8(p0, p1);
            break;
        }
        case 0x800538ECu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800538EC(p0);
            break;
        }
        case 0x800540E0u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800540E0(p0, p1);
            break;
        }
        case 0x8005536Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005536C(p0, p1, p2);
            break;
        }
        case 0x80055A9Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)vector_bearing(p0, p1);
            break;
        }
        case 0x80055FA4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80055FA4(p0, p1);
            break;
        }
        case 0x8005603Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005603C(p0, p1);
            break;
        }
        case 0x8005612Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005612C(p0, p1, p2);
            break;
        }
        case 0x80056288u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80056288(p0);
            break;
        }
        case 0x80056364u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80056364(p0);
            break;
        }
        case 0x800563ACu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800563AC(p0);
            break;
        }
        case 0x80056AA8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80056AA8(p0);
            break;
        }
        case 0x800574F4u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_800574F4(&p0);
            break;
        }
        case 0x8005780Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005780C(p0, p1, p2);
            break;
        }
        case 0x8005792Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005792C(p0);
            break;
        }
        case 0x80057A90u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80057A90();
            break;
        }
        case 0x80057AB0u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80057AB0(&p0);
            break;
        }
        case 0x80057C7Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80057C7C(&p0);
            break;
        }
        case 0x80057D14u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80057D14(p0);
            break;
        }
        case 0x80057DD8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80057DD8();
            break;
        }
        case 0x80057FFCu:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80057FFC(p0, p1, p2, p3);
            break;
        }
        case 0x80058418u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            sub_80058418(&p0);
            result = 0;
            break;
        }
        case 0x80058430u:
        {
            native_dispatch_require(target, argument_count, 12u);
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
            uint32 p11 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80058430(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11);
            break;
        }
        case 0x80058508u:
        {
            native_dispatch_require(target, argument_count, 13u);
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
            uint32 p11 = (uint32)va_arg(args, uint32);
            uint32 p12 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80058508(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12);
            break;
        }
        case 0x80058600u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80058600();
            break;
        }
        case 0x80059274u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80059274();
            break;
        }
        case 0x80059400u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80059400();
            break;
        }
        case 0x80059420u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_80059420();
            break;
        }
        case 0x800595B8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_800595B8(p0);
            break;
        }
        case 0x80059610u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80059610(&p0);
            break;
        }
        case 0x800596DCu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_800596DC(p0, &p1);
            break;
        }
        case 0x8005982Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_8005982C(&p0);
            break;
        }
        case 0x80059860u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80059860(p0);
            break;
        }
        case 0x800598CCu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_800598CC(p0, &p1);
            break;
        }
        case 0x80059990u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_80059990(p0, &p1);
            break;
        }
        case 0x80059A88u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_80059A88(p0, p1);
            break;
        }
        case 0x80059C2Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80059C2C(&p0);
            break;
        }
        case 0x80059CE4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_80059CE4(p0, &p1);
            break;
        }
        case 0x80059E20u:
        {
            native_dispatch_require(target, argument_count, 0u);
            sub_80059E20();
            result = 0;
            break;
        }
        case 0x80059E2Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameSceneCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_80059E2C(&p0);
            break;
        }
        case 0x80059E4Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_80059E4C(p0, &p1);
            break;
        }
        case 0x8005A040u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_8005A040(&p0);
            break;
        }
        case 0x8005A0D8u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p3 = {0};
            p3.stack_pointer = native_dispatch_stack(target, argument_count, 3u, args);
            result = (uint64)sub_8005A0D8(p0, p1, p2, &p3);
            break;
        }
        case 0x8005A130u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p2 = {0};
            p2.stack_pointer = native_dispatch_stack(target, argument_count, 2u, args);
            result = (uint64)sub_8005A130(p0, p1, &p2);
            break;
        }
        case 0x8005A1ECu:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p4 = {0};
            p4.stack_pointer = native_dispatch_stack(target, argument_count, 4u, args);
            result = (uint64)sub_8005A1EC(p0, p1, p2, p3, &p4);
            break;
        }
        case 0x8005A3E4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p2 = {0};
            p2.stack_pointer = native_dispatch_stack(target, argument_count, 2u, args);
            result = (uint64)sub_8005A3E4(p0, p1, &p2);
            break;
        }
        case 0x8005A484u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            GameSceneCallContext p3 = {0};
            p3.stack_pointer = native_dispatch_stack(target, argument_count, 3u, args);
            result = (uint64)sub_8005A484(p0, p1, p2, &p3);
            break;
        }
        case 0x8005A4D8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameSceneCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8005A4D8(p0, &p1);
            break;
        }
        case 0x8005A54Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005A54C(p0);
            break;
        }
        case 0x8005A59Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8005A59C(p0, &p1);
            break;
        }
        case 0x8005A5F8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            sub_8005A5F8(p0, &p1);
            result = 0;
            break;
        }
        case 0x8005A69Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8005A69C(p0, &p1);
            break;
        }
        case 0x8005A7B8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8005A7B8(p0, &p1);
            break;
        }
        case 0x8005A884u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_8005A884(&p0);
            break;
        }
        case 0x8005A8F0u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_8005A8F0(&p0);
            break;
        }
        case 0x8005A9FCu:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            result = (uint64)sub_8005A9FC(&p0);
            break;
        }
        case 0x8005AB3Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005AB3C();
            break;
        }
        case 0x8005ABD8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005ABD8();
            break;
        }
        case 0x8005B2ECu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005B2EC(p0, p1, p2);
            break;
        }
        case 0x8005B364u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005B364(p0);
            break;
        }
        case 0x8005B668u:
        {
            native_dispatch_require(target, argument_count, 0u);
            GameGeometryCallContext p0 = {0};
            p0.stack_pointer = native_dispatch_stack(target, argument_count, 0u, args);
            sub_8005B668(&p0);
            result = 0;
            break;
        }
        case 0x8005B694u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005B694(p0);
            break;
        }
        case 0x8005B6B4u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005B6B4();
            break;
        }
        case 0x8005B70Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8005B70C(p0, p1);
            break;
        }
        case 0x8005BA08u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005BA08(p0);
            break;
        }
        case 0x8005BA64u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005BA64(p0);
            break;
        }
        case 0x8005BEECu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005BEEC(p0);
            break;
        }
        case 0x8005BF3Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            result = (uint64)sub_8005BF3C(p0, &p1);
            break;
        }
        case 0x8005C074u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C074(p0, p1, p2, p3);
            break;
        }
        case 0x8005C194u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C194(p0, p1, p2);
            break;
        }
        case 0x8005C270u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C270(p0, p1, p2);
            break;
        }
        case 0x8005C31Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C31C(p0);
            break;
        }
        case 0x8005C560u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C560(p0);
            break;
        }
        case 0x8005C5A4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C5A4(p0, p1, p2);
            break;
        }
        case 0x8005C8A4u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C8A4(p0, p1, p2);
            break;
        }
        case 0x8005C8E4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005C8E4(p0);
            break;
        }
        case 0x8005CA28u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            GameGeometryCallContext p1 = {0};
            p1.stack_pointer = native_dispatch_stack(target, argument_count, 1u, args);
            sub_8005CA28(p0, &p1);
            result = 0;
            break;
        }
        case 0x8005CB04u:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005CB04(p0, p1, p2);
            break;
        }
        case 0x8005CB7Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005CB7C();
            break;
        }
        case 0x8005CBE8u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005CBE8(p0, p1);
            break;
        }
        case 0x8005CC60u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005CC60(p0);
            break;
        }
        case 0x8005D5A8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005D5A8(p0, p1, p2, p3);
            break;
        }
        case 0x8005D5E8u:
        {
            native_dispatch_require(target, argument_count, 4u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005D5E8(p0, p1, p2, p3);
            break;
        }
        case 0x8005D76Cu:
        {
            native_dispatch_require(target, argument_count, 3u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_8005D76C(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x8005DAB4u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005DAB4(p0);
            break;
        }
        case 0x8005DB18u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005DB18(p0, p1);
            break;
        }
        case 0x8005DC0Cu:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005DC0C(p0);
            break;
        }
        case 0x8005E114u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005E114(p0, p1);
            break;
        }
        case 0x8005E198u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005E198(p0);
            break;
        }
        case 0x8005E258u:
        {
            native_dispatch_require(target, argument_count, 1u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005E258(p0);
            break;
        }
        case 0x8005E640u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005E640();
            break;
        }
        case 0x8005E6CCu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005E6CC();
            break;
        }
        case 0x8005E818u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005E818();
            break;
        }
        case 0x8005E89Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005E89C(p0, p1);
            break;
        }
        case 0x8005E95Cu:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = (uint64)sub_8005E95C(p0, p1);
            break;
        }
        case 0x8005EAD8u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005EAD8();
            break;
        }
        case 0x8005EB2Cu:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005EB2C();
            break;
        }
        case 0x8005EBE4u:
        {
            native_dispatch_require(target, argument_count, 0u);
            result = (uint64)sub_8005EBE4();
            break;
        }
        default:
            abort();
    }
    return result;
}
