// Small straight-line functions of the text code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/cGEN_String.h"

extern "C" {
void cGEN_String_Init_005699C0(void*, uint16_t, uint16_t);
void cGEN_String_SetText_005698E0(void*, word_t);
void String_t_String_t_005FDA60(void*);
void String_t_AssignConcat_005FDD90(void*, word_t, word_t, word_t, word_t);
void CText_Ctor_0056B540(void*);
void StaticDtorGlobalText_00636940();
void StaticDtorLevelText_00636980();
void CSubtitleText_Dtor_0056B8F0(void*);
void CTextOverlay_Dtor_0058A3C0(void*);
void String_t_Dtor_005FDB40(void*);
extern uint8_t g_TextOverlayA_006B3FB8[];
extern uint8_t g_TextOverlayB_006BA3B8[];
extern uint8_t g_SubtitleOverlay_006C07B8[];
extern uint8_t g_SystemOverlay_006C6BB8[];
extern uint8_t g_TextCornerColours_0075B650[];
extern uint8_t g_0075B654[];
extern uint8_t g_0075B658[];
extern uint8_t g_0075B65C[];
extern uint8_t g_0075B660[];
extern uint8_t g_0075B664[];
extern uint8_t g_0075B668[];
extern uint8_t g_0075B66C[];
extern uint8_t g_0075B670[];
extern uint8_t g_0075B674[];
extern uint8_t g_0075B678[];
extern uint8_t g_0075B67C[];
extern uint8_t g_0075B680[];
extern uint8_t g_0075B684[];
extern uint8_t g_0075B688[];
extern uint8_t g_0075B68C[];
extern uint8_t g_LevelText_0075FC88[];
extern uint8_t g_GlobalText_0075FC9C[];
extern uint8_t g_SubtitleText_0075FCB0[];
extern uint8_t g_0076DE3C[];
}
// @abi 0x005699C0 void(ecx,s0:w,s1:w)
// @abi 0x005698E0 void(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDD90 void(ecx,s0,s1,s2,s3)
// @abi 0x0056B540 eax(ecx)
// @abi 0x00636940 void()
// @abi 0x00636980 void()
// @abi 0x0056B8F0 void(ecx)
// @abi 0x0058A3C0 void(ecx)
// @abi 0x005FDB40 void(ecx)

// @fn 0x0053F490 void(s0,s1,s2,s3)
extern "C" void SetTextColour_0053F490(word_t a1, word_t a2, word_t a3, word_t a4)
{
    AT(word_t, g_0075B65C, 0) = a4;
    AT(word_t, g_0075B66C, 0) = a4;
    AT(word_t, g_0075B67C, 0) = a4;
    AT(word_t, g_0075B68C, 0) = a4;
    AT(word_t, g_TextCornerColours_0075B650, 0) = a1;
    AT(word_t, g_0075B654, 0) = a2;
    AT(word_t, g_0075B658, 0) = a3;
    AT(word_t, g_0075B660, 0) = a1;
    AT(word_t, g_0075B664, 0) = a2;
    AT(word_t, g_0075B668, 0) = a3;
    AT(word_t, g_0075B670, 0) = a1;
    AT(word_t, g_0075B674, 0) = a2;
    AT(word_t, g_0075B678, 0) = a3;
    AT(word_t, g_0075B680, 0) = a1;
    AT(word_t, g_0075B684, 0) = a2;
    AT(word_t, g_0075B688, 0) = a3;
}

// @fn 0x00569A30 void(ecx,s0)
extern "C" void cGEN_String_Create_00569A30(cGEN_String* self, word_t a1)
{
    cGEN_String_Init_005699C0(self, (uint16_t)0, (uint16_t)16);
    cGEN_String_SetText_005698E0(self, a1);
}

// @fn 0x00589B70 void(ecx)
extern "C" void CTextOverlay_Deactivate_00589B70(CTextOverlay* self)
{
    self->isActive = 0;
}

// @fn 0x0058A0E0 void(ecx,s0)
extern "C" void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t a1)
{
    self->priority = a1;
}

// @fn 0x005FDE90 eax(s0,s1,s2)
extern "C" void* ConcatStringString_005FDE90(uint8_t* a1, uint8_t* a2, uint8_t* a3)
{
    String_t_String_t_005FDA60(a1);
    String_t_AssignConcat_005FDD90(a1, (int32_t)(int16_t)(AT(uint16_t, a2, 0x4)), AT(word_t, a2, 0x0), (int32_t)(int16_t)(AT(uint16_t, a3, 0x4)), AT(word_t, a3, 0x0));
    return a1;
}

// @fn 0x00634590 eax()
extern "C" word_t StaticInitGlobalText_00634590()
{
    CText_Ctor_0056B540(g_GlobalText_0075FC9C);
    word_t v2 = (word_t)atexit(StaticDtorGlobalText_00636940);
    return v2;
}

// @fn 0x006345B0 eax()
extern "C" word_t StaticInitLevelText_006345B0()
{
    CText_Ctor_0056B540(g_LevelText_0075FC88);
    word_t v2 = (word_t)atexit(StaticDtorLevelText_00636980);
    return v2;
}

// @fn 0x00636930 void()
extern "C" void Sub_00636930() {}

// @fn 0x006369C0 void()
extern "C" void StaticDtorSubtitleText_006369C0()
{
    CSubtitleText_Dtor_0056B8F0(g_SubtitleText_0075FCB0);
}

// @fn 0x00636B20 void()
extern "C" void Sub_00636B20() {}

// @fn 0x00636B30 void()
extern "C" void StaticDtorTextOverlayA_00636B30()
{
    CTextOverlay_Dtor_0058A3C0(g_TextOverlayA_006B3FB8);
}

// @fn 0x00636B40 void()
extern "C" void StaticDtorTextOverlayB_00636B40()
{
    CTextOverlay_Dtor_0058A3C0(g_TextOverlayB_006BA3B8);
}

// @fn 0x00636B50 void()
extern "C" void StaticDtorSubtitleOverlay_00636B50()
{
    CTextOverlay_Dtor_0058A3C0(g_SubtitleOverlay_006C07B8);
}

// @fn 0x00636B60 void()
extern "C" void StaticDtorPeripheralOverlay_00636B60()
{
    CTextOverlay_Dtor_0058A3C0(g_SystemOverlay_006C6BB8);
}

// @fn 0x00636B80 void()
extern "C" void StaticDtorOverlayEmptyName_00636B80()
{
    String_t_Dtor_005FDB40(g_0076DE3C);
}
