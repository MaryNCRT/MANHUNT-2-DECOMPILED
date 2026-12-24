// Small straight-line functions of the file code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void Sub_0053AF10(void*);
void String_t_Dtor_005FDB40(void*);
extern uint8_t g_IniFileHandler_006ECD10[];
extern uint8_t g_MeleeDecalFileName_0075954C[];
extern uint8_t g_ExecutionDecalFileName_0075956C[];
extern uint8_t g_TextFileFrench_007595DC[];
extern uint8_t g_TextFileSpanish_00759674[];
extern uint8_t g_ExecutionDataFileName_00759684[];
extern uint8_t g_TextFileEnglish_00759704[];
extern uint8_t g_00759734[];
extern uint8_t g_TextFileLanguage6_00759754[];
extern uint8_t g_0075976C[];
extern uint8_t g_00759774[];
extern uint8_t g_0075978C[];
extern uint8_t g_007597BC[];
extern uint8_t g_TextFileItalian_007597DC[];
extern uint8_t g_007597E4[];
}
// @abi 0x0053AF10 void(ecx)
// @abi 0x005FDB40 void(ecx)

// @fn 0x00635A90 void()
extern "C" void StaticDtorIniFileHandler_00635A90()
{
    Sub_0053AF10(g_IniFileHandler_006ECD10);
}

// @fn 0x006364D0 void()
extern "C" void StaticDtorPathGlobalInitscriptsKEY2Txt_006364D0()
{
    String_t_Dtor_005FDB40(g_0075976C);
}

// @fn 0x006364E0 void()
extern "C" void StaticDtorPathGlobalInitscriptsKEY3Txt_006364E0()
{
    String_t_Dtor_005FDB40(g_0075978C);
}

// @fn 0x006364F0 void()
extern "C" void StaticDtorPathGlobalInitscriptsLEVELSTxt_006364F0()
{
    String_t_Dtor_005FDB40(g_007597E4);
}

// @fn 0x00636500 void()
extern "C" void StaticDtorPathInitscriptsFrontendLanguagesEngTxt_00636500()
{
    String_t_Dtor_005FDB40(g_007597BC);
}

// @fn 0x00636510 void()
extern "C" void StaticDtorPathInitscriptsFxFxsphereTxt_00636510()
{
    String_t_Dtor_005FDB40(g_00759734);
}

// @fn 0x00636520 void()
extern "C" void StaticDtorPathPicturesMiscDamageBmp_00636520()
{
    String_t_Dtor_005FDB40(g_00759774);
}

// @fn 0x00636530 void()
extern "C" void StaticDtorPathGlobalInitscriptsPCEXECUTIONDATATxt_00636530()
{
    String_t_Dtor_005FDB40(g_ExecutionDataFileName_00759684);
}

// @fn 0x00636540 void()
extern "C" void StaticDtorPathGlobalInitscriptsEXECUTIONDECALDATATxt_00636540()
{
    String_t_Dtor_005FDB40(g_ExecutionDecalFileName_0075956C);
}

// @fn 0x00636550 void()
extern "C" void StaticDtorPathGlobalInitscriptsMELEEDECALDATATxt_00636550()
{
    String_t_Dtor_005FDB40(g_MeleeDecalFileName_0075954C);
}

// @fn 0x00636560 void()
extern "C" void StaticDtorPathGAMEGXT_00636560()
{
    String_t_Dtor_005FDB40(g_TextFileEnglish_00759704);
}

// @fn 0x00636580 void()
extern "C" void StaticDtorPathGAMEFREGXT_00636580()
{
    String_t_Dtor_005FDB40(g_TextFileFrench_007595DC);
}

// @fn 0x00636590 void()
extern "C" void StaticDtorPathGAMEITAGXT_00636590()
{
    String_t_Dtor_005FDB40(g_TextFileItalian_007597DC);
}

// @fn 0x006365A0 void()
extern "C" void StaticDtorPathGAMESPAGXT_006365A0()
{
    String_t_Dtor_005FDB40(g_TextFileSpanish_00759674);
}

// @fn 0x006365B0 void()
extern "C" void StaticDtorPathGAMERUSGXT_006365B0()
{
    String_t_Dtor_005FDB40(g_TextFileLanguage6_00759754);
}

// @fn 0x006365C0 void()
extern "C" void Sub_006365C0() {}

// @fn 0x007D8F20 eax(esi)
extern "C" word_t SimpleSectorReadable_Close_Part_007D8F20(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 0;
    return 0x6B0D;
}
