#include "native_call_dispatch.h"

void native_dispatch_require(uint32 target, uint32 count, uint32 minimum)
{
    if (count < minimum)
    {
#ifndef NDEBUG
        fprintf(stderr, "Native call %08X needs %u arguments, received %u\n", target, minimum, count);
#endif
        abort();
    }
}

uint32 native_dispatch_stack(uint32 target, uint32 count, uint32 consumed, va_list args)
{
    uint32 local_bytes, frame, i;
    uint32 argument_bytes = count > 4u ? count * 4u : 16u;
    switch (target)
    {
        case 0x8002912Cu:
            local_bytes = 40u;
            break;
        case 0x800360BCu:
            local_bytes = 72u;
            break;
        case 0x80037150u:
            local_bytes = 40u;
            break;
        case 0x8003806Cu:
            local_bytes = 24u;
            break;
        case 0x800380C8u:
            local_bytes = 24u;
            break;
        case 0x8003893Cu:
            local_bytes = 24u;
            break;
        case 0x800389A8u:
            local_bytes = 24u;
            break;
        case 0x800392B4u:
            local_bytes = 184u;
            break;
        case 0x800394B8u:
            local_bytes = 40u;
            break;
        case 0x8003AD54u:
            local_bytes = 24u;
            break;
        case 0x8003B574u:
            local_bytes = 32u;
            break;
        case 0x8003B864u:
            local_bytes = 24u;
            break;
        case 0x8003BA80u:
            local_bytes = 64u;
            break;
        case 0x8003BE08u:
            local_bytes = 64u;
            break;
        case 0x8003BEA8u:
            local_bytes = 24u;
            break;
        case 0x8003BEFCu:
            local_bytes = 24u;
            break;
        case 0x8003BF34u:
            local_bytes = 24u;
            break;
        case 0x8003BFACu:
            local_bytes = 48u;
            break;
        case 0x8003C058u:
            local_bytes = 32u;
            break;
        case 0x8003C0C4u:
            local_bytes = 24u;
            break;
        case 0x8003C114u:
            local_bytes = 32u;
            break;
        case 0x8003C2B8u:
            local_bytes = 24u;
            break;
        case 0x8003C394u:
            local_bytes = 24u;
            break;
        case 0x8003C3D4u:
            local_bytes = 56u;
            break;
        case 0x8003C4B8u:
            local_bytes = 56u;
            break;
        case 0x8003C6D8u:
            local_bytes = 80u;
            break;
        case 0x8003C87Cu:
            local_bytes = 64u;
            break;
        case 0x8003C958u:
            local_bytes = 56u;
            break;
        case 0x8003D7F0u:
            local_bytes = 88u;
            break;
        case 0x80041C9Cu:
            local_bytes = 56u;
            break;
        case 0x80041E24u:
            local_bytes = 88u;
            break;
        case 0x8004206Cu:
            local_bytes = 0u;
            break;
        case 0x800420C4u:
            local_bytes = 40u;
            break;
        case 0x80042130u:
            local_bytes = 32u;
            break;
        case 0x80042290u:
            local_bytes = 32u;
            break;
        case 0x80042318u:
            local_bytes = 48u;
            break;
        case 0x80042424u:
            local_bytes = 8u;
            break;
        case 0x800424BCu:
            local_bytes = 40u;
            break;
        case 0x80042D64u:
            local_bytes = 24u;
            break;
        case 0x80042E14u:
            local_bytes = 24u;
            break;
        case 0x80042ED4u:
            local_bytes = 32u;
            break;
        case 0x8004307Cu:
            local_bytes = 32u;
            break;
        case 0x800431ECu:
            local_bytes = 48u;
            break;
        case 0x8004328Cu:
            local_bytes = 64u;
            break;
        case 0x800439A4u:
            local_bytes = 80u;
            break;
        case 0x8004E6A4u:
            local_bytes = 40u;
            break;
        case 0x8004F938u:
            local_bytes = 200u;
            break;
        case 0x800535DCu:
            local_bytes = 72u;
            break;
        case 0x800574F4u:
            local_bytes = 24u;
            break;
        case 0x80057AB0u:
            local_bytes = 72u;
            break;
        case 0x80057C7Cu:
            local_bytes = 0u;
            break;
        case 0x80058418u:
            local_bytes = 0u;
            break;
        case 0x80059610u:
            local_bytes = 32u;
            break;
        case 0x800596DCu:
            local_bytes = 48u;
            break;
        case 0x8005982Cu:
            local_bytes = 24u;
            break;
        case 0x800598CCu:
            local_bytes = 48u;
            break;
        case 0x80059990u:
            local_bytes = 40u;
            break;
        case 0x80059C2Cu:
            local_bytes = 40u;
            break;
        case 0x80059CE4u:
            local_bytes = 40u;
            break;
        case 0x80059E2Cu:
            local_bytes = 24u;
            break;
        case 0x80059E4Cu:
            local_bytes = 40u;
            break;
        case 0x8005A040u:
            local_bytes = 24u;
            break;
        case 0x8005A0D8u:
            local_bytes = 32u;
            break;
        case 0x8005A130u:
            local_bytes = 56u;
            break;
        case 0x8005A1ECu:
            local_bytes = 40u;
            break;
        case 0x8005A3E4u:
            local_bytes = 56u;
            break;
        case 0x8005A484u:
            local_bytes = 24u;
            break;
        case 0x8005A4D8u:
            local_bytes = 48u;
            break;
        case 0x8005A59Cu:
            local_bytes = 24u;
            break;
        case 0x8005A5F8u:
            local_bytes = 40u;
            break;
        case 0x8005A69Cu:
            local_bytes = 56u;
            break;
        case 0x8005A7B8u:
            local_bytes = 48u;
            break;
        case 0x8005A884u:
            local_bytes = 40u;
            break;
        case 0x8005A8F0u:
            local_bytes = 32u;
            break;
        case 0x8005A9FCu:
            local_bytes = 48u;
            break;
        case 0x8005B668u:
            local_bytes = 24u;
            break;
        case 0x8005B70Cu:
            local_bytes = 16u;
            break;
        case 0x8005BF3Cu:
            local_bytes = 72u;
            break;
        case 0x8005CA28u:
            local_bytes = 24u;
            break;
        case 0x80063888u:
            local_bytes = 24u;
            break;
        case 0x800732F8u:
            local_bytes = 0u;
            break;
        case 0x8007361Cu:
            local_bytes = 40u;
            break;
        case 0x80073B78u:
            local_bytes = 32u;
            break;
        case 0x80073C48u:
            local_bytes = 56u;
            break;
        case 0x80076ED4u:
            local_bytes = 32u;
            break;
        case 0x800796DCu:
            local_bytes = 0u;
            break;
        case 0x80079C20u:
            local_bytes = 0u;
            break;
        case 0x8007B730u:
            local_bytes = 24u;
            break;
        case 0x8007D230u:
            local_bytes = 24u;
            break;
        case 0x8007D368u:
            local_bytes = 32u;
            break;
        case 0x80085BFCu:
            local_bytes = 24u;
            break;
        case 0x80085C54u:
            local_bytes = 24u;
            break;
        default:
#ifndef NDEBUG
            fprintf(stderr, "Unknown native callee frame %08X\n", target);
#endif
            abort();
    }
    frame = draft_scratch_adapter(local_bytes + argument_bytes) + local_bytes;
    for (i = consumed; i < count; ++i)
    {
        uint32 value = va_arg(args, uint32);
        if (i >= 4u)
            w_u32(frame + 16u + (i - 4u) * 4u, value);
    }
    return frame;
}

uint64 draft_call_adapter_counted(uint32 argument_count, uint32 target, ...)
{
    uint32 mark = draft_scratch_mark();
    uint64 result;
    va_list args;
    if (argument_count > 24u)
    {
#ifndef NDEBUG
        fprintf(stderr, "Native call %08X exceeds 24 arguments\n", target);
#endif
        abort();
    }
    va_start(args, target);
    switch (target)
    {
        case 0x800558C4:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 matrix = (uint32)va_arg(args, uint32);
            uint32 scale = (uint32)va_arg(args, uint32);
            scale_rotation_columns(matrix, scale);
            /* Adapter placeholder without an original scalar-result claim */
            result = 0;
            break;
        }
        case 0x800559C4:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 angle = (uint32)va_arg(args, uint32);
            uint32 matrix = (uint32)va_arg(args, uint32);
            uint32 scale = (uint32)va_arg(args, uint32);
            result = build_scaled_yaw_matrix(angle, matrix, scale);
            break;
        }
        case 0x80055A44:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 matrix = (uint32)va_arg(args, uint32);
            uint32 product = (uint32)va_arg(args, uint32);
            result = sub_80055A44(matrix, product);
            break;
        }
        case 0x8007FAACu:
            native_dispatch_require(target, argument_count, 1u);
            result = sub_8007FAAC(va_arg(args, uint32));
            break;
        case 0x80045510u:
        {
            uint32 object;
            native_dispatch_require(target, argument_count, 1u);
            object = va_arg(args, uint32);
            result = sub_80045510(object);
            break;
        }
        case 0x8004D8B4u:
        {
            uint32 object;
            native_dispatch_require(target, argument_count, 1u);
            object = va_arg(args, uint32);
            result = sub_8004D8B4(object);
            break;
        }
        case 0x8004BBBCu:
        {
            uint32 object, mode;
            native_dispatch_require(target, argument_count, 2u);
            object = va_arg(args, uint32);
            mode = va_arg(args, uint32);
            result = sub_8004BBBC(object, mode);
            break;
        }
        case 0x8004C8A8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            result = sub_8004C8A8(va_arg(args, uint32));
            break;
        }
        case 0x80048D30u:
        {
            uint32 parameters[7], index;
            native_dispatch_require(target, argument_count, 7u);
            for (index = 0; index < 7u; ++index)
                parameters[index] = va_arg(args, uint32);
            result = sub_80048D30(parameters[0], parameters[1], parameters[2], parameters[3], parameters[4], parameters[5], parameters[6]);
            break;
        }
        case 0x80049D98u:
        {
            native_dispatch_require(target, argument_count, 1u);
            result = sub_80049D98(va_arg(args, uint32));
            break;
        }
        case 0x8005E200u:
        {
            native_dispatch_require(target, argument_count, 1u);
            result = sub_8005E200(va_arg(args, uint32));
            break;
        }
        case 0x80080294u:
        {
            uint32 rectangle, buffer;
            native_dispatch_require(target, argument_count, 2u);
            rectangle = va_arg(args, uint32);
            buffer = va_arg(args, uint32);
            result = sub_80080294(rectangle, buffer);
            break;
        }
        case 0x8007FED0u:
        {
            native_dispatch_require(target, argument_count, 1u);
            result = sub_8007FED0(va_arg(args, uint32));
            break;
        }
        case 0x8007F8C8u:
        {
            native_dispatch_require(target, argument_count, 1u);
            result = sub_8007F8C8(va_arg(args, uint32));
            break;
        }
        case 0x8007B4A0u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 command = va_arg(args, uint32);
            uint32 argument = va_arg(args, uint32);
            result = sub_8007B4A0(command, argument);
            break;
        }
        case 0x8007B7B4u:
        {
            native_dispatch_require(target, argument_count, 2u);
            uint32 sector = va_arg(args, uint32);
            uint32 position = va_arg(args, uint32);
            result = sub_8007B7B4(sector, position);
            break;
        }
        case 0x80020764u:
        case 0x80020AB4u:
        case 0x80022FF8u:
        case 0x80023228u:
        case 0x80023388u:
        case 0x8002349Cu:
        case 0x80023A7Cu:
        case 0x80023C20u:
        case 0x800245ACu:
        case 0x80024820u:
        case 0x80024B28u:
        case 0x80024C9Cu:
        case 0x800255FCu:
        case 0x80025874u:
        case 0x80025924u:
        case 0x80026BC4u:
        case 0x80027024u:
        case 0x800283D4u:
        case 0x800284E8u:
        case 0x800287B4u:
        case 0x800290B8u:
        case 0x8002912Cu:
        case 0x800296B0u:
        case 0x80029758u:
        case 0x80029884u:
        case 0x800298A8u:
        case 0x80029D44u:
        case 0x8002A300u:
        case 0x8002A908u:
        case 0x8002AA2Cu:
        case 0x8002ACCCu:
        case 0x8002AF4Cu:
        case 0x8002B198u:
        case 0x8002B224u:
        case 0x8002B6A8u:
        case 0x8002B7FCu:
        case 0x8002B93Cu:
        case 0x8002BC6Cu:
        case 0x8002DFF8u:
        case 0x8002FC90u:
        case 0x80030040u:
        case 0x8003095Cu:
        case 0x80030BACu:
        case 0x80028F78u:
        case 0x80028E98u:
        case 0x800327C8u:
        case 0x800329ECu:
        case 0x80032AD8u:
        case 0x80032B4Cu:
        case 0x80032D80u:
        case 0x80032F44u:
        case 0x800330D4u:
        case 0x800330E0u:
        case 0x80033100u:
        case 0x80033120u:
        case 0x8003315Cu:
        case 0x800331D8u:
        case 0x80033200u:
        case 0x800333C4u:
        case 0x80033400u:
        case 0x80033478u:
        case 0x800334A8u:
        case 0x800334D4u:
        case 0x80033724u:
        case 0x80033764u:
        case 0x80033B0Cu:
        case 0x80033EF8u:
            result = native_dispatch_group_0(target, argument_count, args);
            break;
        case 0x80034264u:
        case 0x80034820u:
        case 0x80034C88u:
        case 0x800352C4u:
        case 0x80035664u:
        case 0x800356D8u:
        case 0x8003570Cu:
        case 0x80035FD8u:
        case 0x800360BCu:
        case 0x80036F0Cu:
        case 0x80036FE4u:
        case 0x8003708Cu:
        case 0x80037150u:
        case 0x80037320u:
        case 0x8003732Cu:
        case 0x80037490u:
        case 0x800374BCu:
        case 0x800376C0u:
        case 0x800376D0u:
        case 0x80037864u:
        case 0x800379BCu:
        case 0x800379FCu:
        case 0x80037BB8u:
        case 0x80037D50u:
        case 0x80037D8Cu:
        case 0x8003806Cu:
        case 0x800380A8u:
        case 0x800380C8u:
        case 0x8003893Cu:
        case 0x80038964u:
        case 0x80038970u:
        case 0x800389A8u:
        case 0x800389DCu:
        case 0x800389E8u:
        case 0x80038B78u:
        case 0x80038CDCu:
        case 0x8003915Cu:
        case 0x80039198u:
        case 0x80039224u:
        case 0x800392B4u:
        case 0x800394B8u:
        case 0x8003AB60u:
        case 0x8003ABE4u:
        case 0x8003ACE4u:
        case 0x8003AD54u:
        case 0x8003ADE0u:
        case 0x8003ADF4u:
        case 0x8003AF20u:
        case 0x8003B170u:
        case 0x8003B1ECu:
        case 0x8003B3B0u:
        case 0x8003B574u:
        case 0x8003B864u:
        case 0x8003B8E8u:
        case 0x8003B990u:
        case 0x8003BA80u:
        case 0x8003BD78u:
        case 0x8003BE08u:
        case 0x8003BEA8u:
        case 0x8003BEFCu:
        case 0x8003BF34u:
        case 0x8003BFACu:
        case 0x8003C058u:
        case 0x8003C0C4u:
        case 0x8003C114u:
        case 0x8003C2B8u:
        case 0x8003C374u:
        case 0x8003C394u:
        case 0x8003C3D4u:
        case 0x8003C4B8u:
        case 0x8003C6D8u:
        case 0x8003C87Cu:
        case 0x8003C958u:
        case 0x8003CA20u:
        case 0x8003D7F0u:
        case 0x80041C9Cu:
        case 0x80041D90u:
        case 0x80041DB4u:
        case 0x80041DE0u:
        case 0x80041DF8u:
        case 0x80041E1Cu:
        case 0x80041E24u:
        case 0x8004206Cu:
        case 0x800420C4u:
        case 0x80042130u:
        case 0x80042290u:
        case 0x80042318u:
        case 0x80042424u:
        case 0x800424BCu:
        case 0x80042598u:
        case 0x800428B0u:
        case 0x80042D64u:
        case 0x80042E14u:
        case 0x80042ED4u:
        case 0x8004307Cu:
        case 0x800431ECu:
        case 0x8004328Cu:
        case 0x800433D4u:
        case 0x800436D4u:
        case 0x80043820u:
        case 0x800439A4u:
        case 0x80043DF4u:
        case 0x800440E0u:
        case 0x800442ACu:
        case 0x800442FCu:
        case 0x80044534u:
        case 0x800445E0u:
        case 0x80044618u:
        case 0x80044C78u:
        case 0x80044F50u:
        case 0x800452B8u:
        case 0x800452E8u:
        case 0x8004530Cu:
        case 0x80045340u:
        case 0x8004549Cu:
        case 0x80045AD8u:
        case 0x80045EB0u:
        case 0x80047CF0u:
        case 0x80048F9Cu:
            result = native_dispatch_group_1(target, argument_count, args);
            break;
        case 0x8004915Cu:
        case 0x800494F4u:
        case 0x80049648u:
        case 0x80049814u:
        case 0x800498D4u:
        case 0x80049AC0u:
        case 0x80049FBCu:
        case 0x8004A17Cu:
        case 0x8004AA30u:
        case 0x8004AB4Cu:
        case 0x8004BC94u:
        case 0x8004C8F4u:
        case 0x8004CAD4u:
        case 0x8004D04Cu:
        case 0x8004D184u:
        case 0x8004D730u:
        case 0x8004D874u:
        case 0x8004E6A4u:
        case 0x8004E80Cu:
        case 0x8004E954u:
        case 0x8004EC84u:
        case 0x8004ED64u:
        case 0x8004F2F8u:
        case 0x8004F394u:
        case 0x8004F938u:
        case 0x800510D0u:
        case 0x80051328u:
        case 0x800535DCu:
        case 0x800537E8u:
        case 0x800538ECu:
        case 0x800540E0u:
        case 0x8005536Cu:
        case 0x80055A9Cu:
        case 0x80055FA4u:
        case 0x8005603Cu:
        case 0x8005612Cu:
        case 0x80056288u:
        case 0x80056364u:
        case 0x800563ACu:
        case 0x80056AA8u:
        case 0x800574F4u:
        case 0x8005780Cu:
        case 0x8005792Cu:
        case 0x80057A90u:
        case 0x80057AB0u:
        case 0x80057C7Cu:
        case 0x80057D14u:
        case 0x80057DD8u:
        case 0x8005E2BCu:
        case 0x8005CBC8u:
        case 0x8005CC08u:
        case 0x8005CC34u:
        case 0x80057FFCu:
        case 0x80058418u:
        case 0x80058430u:
        case 0x80058508u:
        case 0x80058600u:
        case 0x80059274u:
        case 0x80059400u:
        case 0x80059420u:
        case 0x800595B8u:
        case 0x80059610u:
        case 0x800596DCu:
        case 0x8005982Cu:
        case 0x80059860u:
        case 0x800598CCu:
        case 0x80059990u:
        case 0x80059A88u:
        case 0x80059C2Cu:
        case 0x80059CE4u:
        case 0x80059E20u:
        case 0x80059E2Cu:
        case 0x80059E4Cu:
        case 0x8005A040u:
        case 0x8005A0D8u:
        case 0x8005A130u:
        case 0x8005A1ECu:
        case 0x8005A3E4u:
        case 0x8005A484u:
        case 0x8005A4D8u:
        case 0x8005A54Cu:
        case 0x8005A59Cu:
        case 0x8005A5F8u:
        case 0x8005A69Cu:
        case 0x8005A7B8u:
        case 0x8005A884u:
        case 0x8005A8F0u:
        case 0x8005A9FCu:
        case 0x8005AB3Cu:
        case 0x8005ABD8u:
        case 0x8005B2ECu:
        case 0x8005B364u:
        case 0x8005B668u:
        case 0x8005B694u:
        case 0x8005B6B4u:
        case 0x8005B70Cu:
        case 0x8005BA08u:
        case 0x8005BA64u:
        case 0x8005BEECu:
        case 0x8005BF3Cu:
        case 0x8005C074u:
        case 0x8005C194u:
        case 0x8005C270u:
        case 0x8005C31Cu:
        case 0x8005C560u:
        case 0x8005C5A4u:
        case 0x8005C8A4u:
        case 0x8005C8E4u:
        case 0x8005CA28u:
        case 0x8005CB04u:
        case 0x8005CB7Cu:
        case 0x8005CBE8u:
        case 0x8005CC60u:
        case 0x8005D5A8u:
        case 0x8005D5E8u:
        case 0x8005D76Cu:
        case 0x8005DAB4u:
        case 0x8005DB18u:
        case 0x8005DC0Cu:
        case 0x8005E114u:
        case 0x8005E198u:
        case 0x8005E258u:
        case 0x8005E640u:
        case 0x8005E6CCu:
        case 0x8005E818u:
        case 0x8005E89Cu:
        case 0x8005E95Cu:
        case 0x8005EAD8u:
        case 0x8005EB2Cu:
        case 0x8005EBE4u:
            result = native_dispatch_group_2(target, argument_count, args);
            break;
        case 0x80063600u:
        case 0x80063824u:
        case 0x80063888u:
        case 0x80063904u:
        case 0x80065244u:
        case 0x800661CCu:
        case 0x80066380u:
        case 0x80066AECu:
        case 0x80066D7Cu:
        case 0x8006706Cu:
        case 0x80067160u:
        case 0x800697BCu:
        case 0x8006984Cu:
        case 0x80069974u:
        case 0x80069BE0u:
        case 0x80069C78u:
        case 0x8006F050u:
        case 0x8006F0CCu:
        case 0x8006F150u:
        case 0x8006F178u:
        case 0x8006F1D0u:
        case 0x8006F22Cu:
        case 0x8006F23Cu:
        case 0x8006F27Cu:
        case 0x8006F2B0u:
        case 0x8006F2F4u:
        case 0x8006F338u:
        case 0x8006F554u:
        case 0x8006F58Cu:
        case 0x8006F6E8u:
        case 0x8006F710u:
        case 0x8006F738u:
        case 0x8006F790u:
        case 0x8006F7A8u:
        case 0x8006F818u:
        case 0x8006F950u:
        case 0x8006FB78u:
        case 0x8006FCB4u:
        case 0x800702D4u:
        case 0x800703B4u:
        case 0x8007040Cu:
        case 0x80070428u:
        case 0x8007044Cu:
        case 0x800704B4u:
        case 0x800704E8u:
        case 0x80070518u:
        case 0x80070540u:
        case 0x80070568u:
        case 0x80070634u:
        case 0x80070788u:
        case 0x800707D4u:
        case 0x80070A0Cu:
        case 0x80070B88u:
        case 0x80070C48u:
        case 0x80070CF4u:
        case 0x80070D6Cu:
        case 0x80070FFCu:
        case 0x80071050u:
        case 0x80071148u:
        case 0x800714A4u:
        case 0x800717A8u:
        case 0x80071960u:
        case 0x80071B4Cu:
        case 0x80071DC8u:
        case 0x80072388u:
        case 0x800723C4u:
        case 0x800725D0u:
        case 0x800727B0u:
        case 0x800732F8u:
        case 0x80073438u:
        case 0x800734C0u:
        case 0x8007361Cu:
        case 0x80073B78u:
        case 0x80073C48u:
        case 0x80076ED4u:
        case 0x80077A20u:
        case 0x80077AC0u:
        case 0x800782D8u:
        case 0x800784F4u:
        case 0x80078830u:
        case 0x80078854u:
        case 0x800788D4u:
        case 0x80078D70u:
        case 0x80078DB8u:
        case 0x800796DCu:
        case 0x80079C20u:
        case 0x8007A438u:
        case 0x8007A53Cu:
        case 0x8007A7ACu:
        case 0x8007B350u:
        case 0x8007B368u:
        case 0x8007B5CCu:
        case 0x8007B730u:
        case 0x8007B8B8u:
        case 0x8007CE2Cu:
        case 0x8007D110u:
        case 0x8007D230u:
        case 0x8007D2B4u:
        case 0x8007D368u:
        case 0x8007D3F0u:
        case 0x8007E9B0u:
        case 0x8007E9D0u:
        case 0x8007EA60u:
        case 0x8007EC14u:
        case 0x8007ECE0u:
        case 0x8007F438u:
        case 0x80080230u:
        case 0x80082B68u:
        case 0x80085BFCu:
        case 0x80085C54u:
        case 0x80085CC4u:
        case 0x800861E4u:
        case 0x80086214u:
        case 0x800863C4u:
        case 0x80086530u:
        case 0x800865ACu:
        case 0x80086668u:
        case 0x80086B58u:
        case 0x8008757Cu:
        case 0x80089118u:
        case 0x80070700u:
        case 0x80070938u:
        case 0x80086F78u:
        case 0x80089138u:
        case 0x80089238u:
        case 0x8008A3E4u:
            result = native_dispatch_group_3(target, argument_count, args);
            break;
        case 0x80037BD0u:
        case 0x80037D14u:
        case 0x80037D44u:
        case 0x80037B3Cu:
        case 0x800371C4u:
        case 0x80043BA0u:
            result = native_dispatch_group_1(target, argument_count, args);
            break;
        case 0x8005B76Cu:
        case 0x8005B32Cu:
        case 0x8005DBA4u:
        case 0x80052988u:
        case 0x80052B28u:
        case 0x80052C00u:
        case 0x80052C58u:
        case 0x80052C78u:
            result = native_dispatch_group_2(target, argument_count, args);
            break;
        case 0x80065588u:
            result = native_dispatch_group_3(target, argument_count, args);
            break;
        case 0x800325BCu:
        case 0x80032E6Cu:
            result = native_dispatch_group_0(target, argument_count, args);
            break;
        case 0x8004561Cu:
        case 0x80044588u:
        case 0x80044040u:
            result = native_dispatch_group_1(target, argument_count, args);
            break;
        case 0x80052284u:
            result = native_dispatch_group_2(target, argument_count, args);
            break;
        case 0x800665E0u:
        case 0x80076FE8u:
        case 0x80076FF4u:
        case 0x80077000u:
            result = native_dispatch_group_3(target, argument_count, args);
            break;
        case 0x8002A364u:
        case 0x80026F98u:
            result = native_dispatch_group_0(target, argument_count, args);
            break;
        case 0x8003AC24u:
        case 0x8003AC84u:
            result = native_dispatch_group_1(target, argument_count, args);
            break;
        case 0x800514A0u:
        case 0x800518C4u:
        case 0x80051BA4u:
        case 0x80051A8Cu:
        case 0x80051D54u:
        case 0x80051C70u:
        case 0x80053890u:
            result = native_dispatch_group_2(target, argument_count, args);
            break;
        case 0x800666E8u:
        case 0x80070484u:
            result = native_dispatch_group_3(target, argument_count, args);
            break;
        case 0x80029538u:
        case 0x80032388u:
        case 0x80032620u:
        case 0x800326BCu:
            result = native_dispatch_group_0(target, argument_count, args);
            break;
        case 0x800446D8u:
        case 0x80044988u:
        case 0x80043BBCu:
        case 0x80041E10u:
        case 0x8004BC18u:
            result = native_dispatch_group_1(target, argument_count, args);
            break;
        case 0x80068C74u:
        case 0x80068BF0u:
        case 0x80068CC8u:
            result = native_dispatch_group_3(target, argument_count, args);
            break;
        case 0x80068DD8:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_80068DD8((uint32)va_arg(args, uint32));
            break;
        }
        case 0x80052FB0:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_80052FB0((uint32)va_arg(args, uint32));
            break;
        }
        case 0x800487C0:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_800487C0((uint32)va_arg(args, uint32));
            break;
        }
        case 0x8004DBD4:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_8004DBD4((uint32)va_arg(args, uint32));
            break;
        }
        case 0x8004DC00:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_8004DC00((uint32)va_arg(args, uint32));
            break;
        }
        case 0x8004DC5C:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_8004DC5C((uint32)va_arg(args, uint32));
            break;
        }
        case 0x8004E130:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 object = (uint32)va_arg(args, uint32);
            uint32 velocity = (uint32)va_arg(args, uint32);
            result = sub_8004E130(object, velocity);
            break;
        }
        case 0x8004E244:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_8004E244((uint32)va_arg(args, uint32));
            break;
        }
        case 0x8004E3F0:
        {
            native_dispatch_require(target, argument_count, 1);
            result = sub_8004E3F0((uint32)va_arg(args, uint32));
            break;
        }
        case 0x800297FC:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800297FC(p0);
            break;
        }
        case 0x80029838:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80029838(p0);
            break;
        }
        case 0x80022F20:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = sub_80022F20(p0, p1, p2);
            break;
        }
        case 0x80029948:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80029948(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80029954:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            sub_80029954(p0, p1, p2);
            result = 0;
            break;
        }
        case 0x80029960:
        {
            native_dispatch_require(target, argument_count, 0);
            sub_80029960();
            result = 0;
            break;
        }
        case 0x8002E308:
        {
            native_dispatch_require(target, argument_count, 0);
            sub_8002E308();
            result = 0;
            break;
        }
        case 0x80052E88:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80052E88(p0);
            break;
        }
        case 0x80052ED4:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80052ED4(p0, p1);
            break;
        }
        case 0x80052F20:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80052F20(p0);
            break;
        }
        case 0x80052F54:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80052F54(p0);
            break;
        }
        case 0x80052F88:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            sub_80052F88(p0, p1);
            result = 0;
            break;
        }
        case 0x80052F98:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80052F98(p0, p1);
            break;
        }
        case 0x80051258:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80051258(p0);
            break;
        }
        case 0x8005128C:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_8005128C(p0, p1);
            break;
        }
        case 0x800512C8:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800512C8(p0);
            break;
        }
        case 0x800512DC:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_800512DC(p0, p1);
            break;
        }
        case 0x800512F8:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_800512F8(p0, p1);
            break;
        }
        case 0x800454C0:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_800454C0(p0, p1);
            break;
        }
        case 0x800454F8:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800454F8(p0);
            break;
        }
        case 0x800537B0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800537B0(p0);
            break;
        }
        case 0x8005381C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8005381C(p0);
            break;
        }
        case 0x80053830:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80053830(p0, p1);
            break;
        }
        case 0x8005384C:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_8005384C(p0, p1);
            break;
        }
        case 0x8005386C:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            sub_8005386C(p0, p1);
            result = 0;
            break;
        }
        case 0x8005387C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8005387C(p0);
            break;
        }
        case 0x80055F98:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80055F98(p0);
            break;
        }
        case 0x80056010:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80056010(p0);
            break;
        }
        case 0x80065220:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80065220(p0, p1);
            break;
        }
        case 0x80067220:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80067220(p0);
            break;
        }
        case 0x80067B0C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            sub_80067B0C(p0);
            result = 0;
            break;
        }
        case 0x80067950:
        {
            native_dispatch_require(target, argument_count, 6);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            uint32 p4 = (uint32)va_arg(args, uint32);
            uint32 p5 = (uint32)va_arg(args, uint32);
            result = sub_80067950(p0, p1, p2, p3, p4, p5);
            break;
        }
        case 0x80067A94:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80067A94(p0, p1);
            break;
        }
        case 0x80052C98:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80052C98(p0, p1);
            break;
        }
        case 0x80067898:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80067898(p0);
            break;
        }
        case 0x80068988:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = sub_80068988(p0, p1, p2);
            break;
        }
        case 0x800682B4:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800682B4(p0);
            break;
        }
        case 0x80068124:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80068124(p0);
            break;
        }
        case 0x800686BC:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = sub_800686BC(p0, p1, p2);
            break;
        }
        case 0x800688AC:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800688AC(p0);
            break;
        }
        case 0x800687EC:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800687EC(p0);
            break;
        }
        case 0x800682CC:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800682CC(p0);
            break;
        }
        case 0x80068AD0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80068AD0(p0);
            break;
        }
        case 0x8006922C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8006922C(p0);
            break;
        }
        case 0x800692B0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800692B0(p0);
            break;
        }
        case 0x800695C0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800695C0(p0);
            break;
        }
        case 0x80072E40:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80072E40(p0);
            break;
        }
        case 0x8006F898:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8006F898(p0);
            break;
        }
        case 0x80072CAC:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = sub_80072CAC(p0, p1, p2);
            break;
        }
        case 0x80072D70:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = controller_set_deadzone(p0, p1);
            break;
        }
        case 0x80072D9C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80072D9C(p0);
            break;
        }
        case 0x8007135C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8007135C(p0);
            break;
        }
        case 0x80071274:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80071274(p0);
            break;
        }
        case 0x8007306C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8007306C(p0);
            break;
        }
        case 0x80051124:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            sub_80051124(p0, p1);
            result = 0;
            break;
        }
        case 0x8007313C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            sub_8007313C(p0);
            result = 0;
            break;
        }
        case 0x800719B0:
        {
            native_dispatch_require(target, argument_count, 0);
            result = sub_800719B0();
            break;
        }
        case 0x80042560:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80042560(p0);
            break;
        }
        case 0x8006F670:
        {
            native_dispatch_require(target, argument_count, 0);
            result = sub_8006F670();
            break;
        }
        case 0x8004EDF0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8004EDF0(p0);
            break;
        }
        case 0x8002E0B4:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = sub_8002E0B4(p0, p1, p2);
            break;
        }
        case 0x80067A1C:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_80067A1C(p0, p1);
            break;
        }
        case 0x80059A48:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80059A48(p0);
            break;
        }
        case 0x80059A68:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80059A68(p0);
            break;
        }
        case 0x80031F20:
        {
            native_dispatch_require(target, argument_count, 0);
            result = sub_80031F20();
            break;
        }
        case 0x8005E178:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8005E178(p0);
            break;
        }
        case 0x800623B0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_800623B0(p0);
            break;
        }
        case 0x8005A08C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8005A08C(p0);
            break;
        }
        case 0x80044074:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80044074(p0);
            break;
        }
        case 0x8003C580:
        {
            native_dispatch_require(target, argument_count, 2);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            result = sub_8003C580(p0, p1);
            break;
        }
        case 0x80038A30:
        {
            native_dispatch_require(target, argument_count, 4);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            uint32 p3 = (uint32)va_arg(args, uint32);
            result = controller_update_button(p0, p1, p2, p3);
            break;
        }
        case 0x80038AC4:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = controller_filter_buttons(p0, p1, p2);
            break;
        }
        case 0x80038B98:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80038B98(p0);
            break;
        }
        case 0x80038BBC:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80038BBC(p0);
            break;
        }
        case 0x80038BE0:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80038BE0(p0);
            break;
        }
        case 0x80038C30:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80038C30(p0);
            break;
        }
        case 0x80038C58:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_80038C58(p0);
            break;
        }
        case 0x80071988:
        {
            native_dispatch_require(target, argument_count, 3);
            uint32 p0 = (uint32)va_arg(args, uint32);
            uint32 p1 = (uint32)va_arg(args, uint32);
            uint32 p2 = (uint32)va_arg(args, uint32);
            result = sub_80071988(p0, p1, p2);
            break;
        }
        case 0x8007035C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8007035C(p0);
            break;
        }
        case 0x8006F690:
        {
            native_dispatch_require(target, argument_count, 0);
            result = twist_reset_calibration();
            break;
        }
        case 0x8006F6BC:
        {
            native_dispatch_require(target, argument_count, 0);
            result = stick_reset_calibration();
            break;
        }
        case 0x80037DC8:
            native_dispatch_require(target, argument_count, 0);
            result = calibration_begin();
            break;
        case 0x80037DDC:
            native_dispatch_require(target, argument_count, 0);
            result = stick_track_range();
            break;
        case 0x80037F2C:
            native_dispatch_require(target, argument_count, 0);
            result = twist_track_range();
            break;
        case 0x80037E2C:
            native_dispatch_require(target, argument_count, 0);
            result = stick_finish_calibration();
            break;
        case 0x80037F7C:
            native_dispatch_require(target, argument_count, 0);
            result = twist_finish_calibration();
            break;
        case 0x80037EE4:
            native_dispatch_require(target, argument_count, 0);
            result = stick_capture_center();
            break;
        case 0x8003800C:
            native_dispatch_require(target, argument_count, 0);
            result = twist_capture_center();
            break;
        case 0x800510C8:
            native_dispatch_require(target, argument_count, 0);
            sub_800510C8();
            result = 0;
            break;
        case 0x8007288C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 p0 = (uint32)va_arg(args, uint32);
            result = sub_8007288C(p0);
            break;
        }
        case 0x8007326C:
        {
            native_dispatch_require(target, argument_count, 0);
            result = sub_8007326C();
            break;
        }
        case 0x80070FF8:
            native_dispatch_require(target, argument_count, 0);
            result = sub_80070FF8();
            break;
        case 0x8007104C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 item = (uint32)va_arg(args, uint32);
            sub_8007104C(item);
            result = 0;
            break;
        }
        case 0x80072F6C:
        {
            native_dispatch_require(target, argument_count, 1);
            uint32 item = (uint32)va_arg(args, uint32);
            result = sub_80072F6C(item);
            break;
        }
        case 0x800781CC:
        {
            native_dispatch_require(target, argument_count, 5);
            uint32 glyph = (uint32)va_arg(args, uint32);
            uint32 color = (uint32)va_arg(args, uint32);
            uint32 x = (uint32)va_arg(args, uint32);
            uint32 y = (uint32)va_arg(args, uint32);
            uint32 depth = (uint32)va_arg(args, uint32);
            result = sub_800781CC(glyph, color, x, y, depth);
            break;
        }
        default:
#ifndef NDEBUG
            fprintf(stderr, "Unbound native call %08X\n", target);
#endif
            abort();
    }
    va_end(args);
    draft_scratch_release(mark);
    return result;
}
