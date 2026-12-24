// Small straight-line functions of the text code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CSubtitleText.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cGEN_String.h"

extern "C" {
void TextTable_t_Free_0056AC20(void*);
void SetTextColour_0053F490(word_t, word_t, word_t, word_t);
void PrintText_00544180(word_t, float, float, float, float, float, word_t, uint8_t);
void cGEN_CharArray_Ctor_0056AA60(void*);
void cGEN_String_Release_00569960(void*);
void cGEN_String_Create_00569A30(void*, word_t);
word_t WideStrLen_0056B080(void*);
void WideStrNCpyPad_0056B160(word_t, word_t, word_t);
void Frontend_Shutdown_0053FCE0();
void AlwaysTrue_004202E6();
void CTextOverlay_Deactivate_00589B70(void*);
void ReturnZero_004E08D0();
void CTextOverlay_SetPriority_0058A0E0(void*, word_t);
void String_t_Assign_005FDCF0(void*, word_t, word_t);
void String_t_Allocate_005FDC90(void*, word_t);
void String_t_Append_005FDF40(void*, word_t, word_t);
void Sub_00636930();
void CSubtitleText_Ctor_0056B8C0(void*);
void StaticDtorSubtitleText_006369C0();
void ReturnThis_0056ABD0(void*);
void Sub_00636B20();
void StaticDtorTextOverlayA_00636B30();
void StaticDtorTextOverlayB_00636B40();
void StaticDtorSubtitleOverlay_00636B50();
void StaticDtorPeripheralOverlay_00636B60();
void String_t_String_t_005FDE50(void*, word_t);
void StaticDtorOverlayEmptyName_00636B80();
word_t CScreenStringsOverlay_Dtor_00589B40(void*);
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t vt_CText_00665598[];
extern uint8_t vt_CSubtitleText_0066736C[];
extern uint8_t vt_CTextOverlay_006686DC[];
extern uint8_t g_TextOverlayA_006B3FB8[];
extern uint8_t g_TextOverlayB_006BA3B8[];
extern uint8_t g_006C0750[];
extern uint8_t g_SubtitleOverlay_006C07B8[];
extern uint8_t g_SystemOverlay_006C6BB8[];
extern uint8_t g_Unknown_006CCFB8[];
extern uint8_t g_SubtitleOverlay_006F9D70[];
extern uint8_t g_006F9D74[];
extern uint8_t g_FontForStyle_0075ADE0[];
extern uint8_t g_FontHeights_0075AE10[];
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
extern uint8_t g_0075B6BC[];
extern uint8_t g_0075B6C0[];
extern uint8_t g_0075B6C4[];
extern uint8_t g_0075B6C8[];
extern uint8_t g_SubtitleText_0075FCB0[];
extern uint8_t g_0076DE3C[];
extern uint8_t g_FrontendCamera_0076DE44[];
extern uint8_t g_EmptyString_00797F4C[];
}
// @abi 0x0056AC20 void(ecx)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x0056AA60 eax(ecx)
// @abi 0x00569960 void(ecx)
// @abi 0x00569A30 void(ecx,s0)
// @abi 0x0056B080 eax(s0)
// @abi 0x0056B160 void(s0,s1,s2)
// @abi 0x0053FCE0 void()
// @abi 0x004202E6 eax()
// @abi 0x00589B70 void(ecx)
// @abi 0x004E08D0 eax()
// @abi 0x0058A0E0 void(ecx,s0)
// @abi 0x005FDCF0 void(ecx,s0,s1)
// @abi 0x005FDC90 void(ecx,s0)
// @abi 0x005FDF40 void(ecx,s0,s1)
// @abi 0x00636930 void()
// @abi 0x0056B8C0 eax(ecx)
// @abi 0x006369C0 eax()
// @abi 0x0056ABD0 eax(ecx)
// @abi 0x00636B20 void()
// @abi 0x00636B30 eax()
// @abi 0x00636B40 eax()
// @abi 0x00636B50 eax()
// @abi 0x00636B60 eax()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00636B80 eax()
// @abi 0x00589B40 eax(ecx)

// @fn 0x004B0090 void(ecx)
extern "C" void CSubtitleText_FreeTextTables_004B0090(CSubtitleText* self)
{
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0xC));
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0x4));
}

// @fn 0x004C36A0 void()
extern "C" void InitSubtitleOverlay_004C36A0()
{
    AT(uint8_t*, g_SubtitleOverlay_006F9D70, 0) = g_SubtitleOverlay_006C07B8;
}

// @fn 0x004C36D0 eax()
extern "C" word_t IsSubtitleActive_004C36D0()
{
    return AT(word_t, AT(uint8_t*, g_SubtitleOverlay_006F9D70, 0), 0x6398);
}

// @fn 0x004C36E0 eax(s0)
extern "C" word_t SetCurrentTagText_004C36E0(word_t a1)
{
    AT(word_t, g_006F9D74, 0) = a1;
    return a1;
}

// @fn 0x004C36F0 eax()
extern "C" word_t GetCurrentTagText_004C36F0()
{
    return AT(word_t, g_006F9D74, 0);
}

// @fn 0x0053E510 void(s0,s1,s2,s3,s4,s5)
extern "C" void SetPaletteEntry_0053E510(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    AT(word_t, (uint8_t*)((a2 << 4) + a1), 0x0) = a3;
    AT(word_t, (uint8_t*)((a2 << 4) + a1), 0x4) = a4;
    AT(word_t, (uint8_t*)((a2 << 4) + a1), 0x8) = a5;
    AT(word_t, (uint8_t*)((a2 << 4) + a1), 0xC) = a6;
}

// @fn 0x0053EC60 st0(s0,s1)
extern "C" float GetFontHeight_0053EC60(word_t a1, float a2)
{
    return (float)(AT(float, (g_FontHeights_0075AE10 + (AT(word_t, (g_FontForStyle_0075ADE0 + (a1 * 4)), 0x0) * 4)), 0x0) * a2);
}

// @fn 0x0053F500 void()
extern "C" void SaveTextColour_0053F500()
{
    word_t v2 = AT(word_t, g_0075B654, 0);
    word_t v3 = AT(word_t, g_0075B658, 0);
    AT(word_t, g_0075B6BC, 0) = AT(word_t, g_TextCornerColours_0075B650, 0);
    word_t v4 = AT(word_t, g_0075B65C, 0);
    AT(word_t, g_0075B6C0, 0) = v2;
    AT(word_t, g_0075B6C4, 0) = v3;
    AT(word_t, g_0075B6C8, 0) = v4;
}

// @fn 0x0053F530 void()
extern "C" void RestoreTextColour_0053F530()
{
    word_t v1 = AT(word_t, g_0075B6BC, 0);
    AT(word_t, g_0075B680, 0) = v1;
    AT(word_t, g_0075B670, 0) = v1;
    AT(word_t, g_0075B660, 0) = v1;
    AT(word_t, g_TextCornerColours_0075B650, 0) = v1;
    word_t v2 = AT(word_t, g_0075B6C0, 0);
    AT(word_t, g_0075B684, 0) = v2;
    AT(word_t, g_0075B674, 0) = v2;
    AT(word_t, g_0075B664, 0) = v2;
    AT(word_t, g_0075B654, 0) = v2;
    word_t v3 = AT(word_t, g_0075B6C4, 0);
    AT(word_t, g_0075B688, 0) = v3;
    AT(word_t, g_0075B678, 0) = v3;
    AT(word_t, g_0075B668, 0) = v3;
    AT(word_t, g_0075B658, 0) = v3;
    word_t v4 = AT(word_t, g_0075B6C8, 0);
    AT(word_t, g_0075B68C, 0) = v4;
    AT(word_t, g_0075B67C, 0) = v4;
    AT(word_t, g_0075B66C, 0) = v4;
    AT(word_t, g_0075B65C, 0) = v4;
}

// @fn 0x0053FA80 void()
extern "C" void SetDefaultTextColour_0053FA80()
{
    SetTextColour_0053F490(200, 210, 175, 170);
}

// @fn 0x00549320 void(s0,s1,s2,s3,s4,s5)
extern "C" void PrintTextAt_00549320(float a1, float a2, float a3, float a4, word_t a5, word_t a6)
{
    PrintText_00544180(a6, a1, a2, a3, a4, 0.0f, a5, (uint8_t)0);
}

// @fn 0x00569740 ax(ecx)
extern "C" uint16_t cGEN_String_GetLength_00569740(cGEN_String* self)
{
    return self->length;
}

// @fn 0x00569980 eax(ecx)
extern "C" void* cGEN_String_Ctor_00569980(cGEN_String* self)
{
    AT(word_t, self, 0x0) = 0;
    self->locked = 0;
    self->created = 0;
    cGEN_CharArray_Ctor_0056AA60(((uint8_t*)self + 0xC));
    AT(word_t, self, 0x2C) = 0;
    cGEN_CharArray_Ctor_0056AA60(((uint8_t*)self + 0x30));
    cGEN_String_Release_00569960(self);
    return self;
}

// @fn 0x005699C0 void(ecx,s0:w,s1:w)
extern "C" void cGEN_String_Init_005699C0(cGEN_String* self, uint16_t a1, uint16_t a2)
{
    AT(word_t, self, 0x0) = 0;
    cGEN_String_Release_00569960(self);
    self->maximum = (uint16_t)((uint16_t)((uint16_t)a1));
    self->growBy = (uint16_t)((uint16_t)((uint16_t)a2));
    self->created = 1;
}

// @fn 0x005699F0 void(ecx)
extern "C" void cGEN_String_Shutdown_005699F0(cGEN_String* self)
{
    cGEN_String_Release_00569960(self);
    self->created = 0;
}

// @fn 0x00569A50 eax(ecx,s0)
extern "C" void* cGEN_String_CtorText_00569A50(cGEN_String* self, word_t a1)
{
    AT(word_t, self, 0x0) = 0;
    self->locked = 0;
    self->created = 0;
    cGEN_CharArray_Ctor_0056AA60(((uint8_t*)self + 0xC));
    AT(word_t, self, 0x2C) = 0;
    cGEN_CharArray_Ctor_0056AA60(((uint8_t*)self + 0x30));
    cGEN_String_Create_00569A30(self, a1);
    return self;
}

// @fn 0x0056B040 eax(s0)
extern "C" void* GetEmptyString_0056B040(word_t a1)
{
    return g_EmptyString_0063B731;
}

// @fn 0x0056B540 eax(ecx)
extern "C" void* CText_Ctor_0056B540(CText* self)
{
    self->vtable = (void**)vt_CText_00665598;
    self->keys = nullptr;
    self->keyCount = 0;
    self->data = nullptr;
    self->dataCount = 0;
    return self;
}

// @fn 0x0056B560 void(s0,s1,s2)
extern "C" void WideStrNCat_0056B560(uint8_t* a1, word_t a2, word_t a3)
{
    word_t v1 = WideStrLen_0056B080(a1);
    WideStrNCpyPad_0056B160(((word_t)a1 + (v1 * 2)), a2, a3);
    AT(uint16_t, (a1 + ((v1 + a3) * 2)), 0x0) = 0;
}

// @fn 0x0056B8F0 void(ecx)
extern "C" void CSubtitleText_Dtor_0056B8F0(CSubtitleText* self)
{
    self->vtable = (void**)vt_CSubtitleText_0066736C;
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0xC));
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0x4));
    self->vtable = (void**)vt_CText_00665598;
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0xC));
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0x4));
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0xC));
    TextTable_t_Free_0056AC20(((uint8_t*)self + 0x4));
}

// @fn 0x00589100 eax()
extern "C" word_t ShutdownTextOverlays_00589100()
{
    Frontend_Shutdown_0053FCE0();
    AlwaysTrue_004202E6();
    AlwaysTrue_004202E6();
    AlwaysTrue_004202E6();
    CTextOverlay_Deactivate_00589B70(g_SystemOverlay_006C6BB8);
    AlwaysTrue_004202E6();
    ReturnZero_004E08D0();
    return 1;
}

// @fn 0x00589150 void()
extern "C" void ClearTextOverlays_00589150()
{
    CTextOverlay_Deactivate_00589B70(g_TextOverlayA_006B3FB8);
    CTextOverlay_Deactivate_00589B70(g_TextOverlayB_006BA3B8);
    CTextOverlay_Deactivate_00589B70(g_SubtitleOverlay_006C07B8);
    CTextOverlay_Deactivate_00589B70(g_SystemOverlay_006C6BB8);
}

// @fn 0x00589770 void()
extern "C" void HideSecondOverlay_00589770()
{
    AT(word_t, g_006C0750, 0) = 0;
    CTextOverlay_SetPriority_0058A0E0(g_TextOverlayB_006BA3B8, 0);
}

// @fn 0x0058A250 eax(ecx)
extern "C" word_t CTextOverlay_GetTimeLeft_0058A250(CTextOverlay* self)
{
    return (word_t)self->timeLeftMs;
}

// @fn 0x0058A3C0 void(ecx)
extern "C" void CTextOverlay_Dtor_0058A3C0(CTextOverlay* self)
{
    self->vtable = (void**)vt_CTextOverlay_006686DC;
}

// @fn 0x005FDA60 eax(ecx)
extern "C" void* String_t_String_t_005FDA60(String_t* self)
{
    self->text = (char*)g_EmptyString_00797F4C;
    self->length = (int16_t)((uint16_t)0);
    self->capacity = (int16_t)((uint16_t)0);
    return self;
}

// @fn 0x005FDD40 eax(ecx,s0)
extern "C" void* String_t_AssignString_005FDD40(String_t* self, uint8_t* a1)
{
    String_t_Assign_005FDCF0(self, (int32_t)(int16_t)(AT(uint16_t, a1, 0x4)), AT(word_t, a1, 0x0));
    return self;
}

// @fn 0x005FDDF0 eax(ecx,s0)
extern "C" void* String_t_String_t_005FDDF0(String_t* self, word_t a1)
{
    self->length = (int16_t)((uint16_t)0);
    self->capacity = (int16_t)((uint16_t)0);
    self->text = (char*)g_EmptyString_00797F4C;
    String_t_Allocate_005FDC90(self, a1);
    return self;
}

// @fn 0x005FDE20 eax(ecx,s0)
extern "C" void* String_t_String_t_005FDE20(String_t* self, uint8_t* a1)
{
    self->length = (int16_t)((uint16_t)0);
    self->capacity = (int16_t)((uint16_t)0);
    self->text = (char*)g_EmptyString_00797F4C;
    String_t_Assign_005FDCF0(self, (int32_t)(int16_t)(AT(uint16_t, a1, 0x4)), AT(word_t, a1, 0x0));
    return self;
}

// @fn 0x005FE050 eax(ecx,s0)
extern "C" void* String_t_AppendString_005FE050(String_t* self, uint8_t* a1)
{
    String_t_Append_005FDF40(self, (int32_t)(int16_t)(AT(uint16_t, a1, 0x4)), AT(word_t, a1, 0x0));
    return self;
}

// @fn 0x00634580 eax()
extern "C" word_t Sub_00634580()
{
    word_t v1 = (word_t)atexit(Sub_00636930);
    return v1;
}

// @fn 0x006345D0 eax()
extern "C" word_t StaticInitSubtitleText_006345D0()
{
    CSubtitleText_Ctor_0056B8C0(g_SubtitleText_0075FCB0);
    word_t v2 = (word_t)atexit(StaticDtorSubtitleText_006369C0);
    return v2;
}

// @fn 0x00634910 eax()
extern "C" word_t Sub_00634910()
{
    ReturnThis_0056ABD0(g_FrontendCamera_0076DE44);
    word_t v2 = (word_t)atexit(Sub_00636B20);
    return v2;
}

// @fn 0x00634930 eax()
extern "C" word_t StaticInitTextOverlayA_00634930()
{
    word_t v1 = (word_t)atexit(StaticDtorTextOverlayA_00636B30);
    return v1;
}

// @fn 0x00634940 eax()
extern "C" word_t StaticInitTextOverlayB_00634940()
{
    word_t v1 = (word_t)atexit(StaticDtorTextOverlayB_00636B40);
    return v1;
}

// @fn 0x00634950 eax()
extern "C" word_t StaticInitSubtitleOverlay_00634950()
{
    word_t v1 = (word_t)atexit(StaticDtorSubtitleOverlay_00636B50);
    return v1;
}

// @fn 0x00634960 eax()
extern "C" word_t StaticInitPeripheralOverlay_00634960()
{
    word_t v1 = (word_t)atexit(StaticDtorPeripheralOverlay_00636B60);
    return v1;
}

// @fn 0x006349B0 eax()
extern "C" word_t StaticInitOverlayEmptyName_006349B0()
{
    String_t_String_t_005FDE50(g_0076DE3C, (word_t)g_EmptyString_0063B731);
    word_t v2 = (word_t)atexit(StaticDtorOverlayEmptyName_00636B80);
    return v2;
}

// @fn 0x00636860 void()
extern "C" void Sub_00636860() {}

// @fn 0x00636B70 eax()
extern "C" word_t StaticDtorScreenStrings_00636B70()
{
    return CScreenStringsOverlay_Dtor_00589B40(g_Unknown_006CCFB8);
}
