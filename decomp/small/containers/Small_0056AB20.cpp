// Small straight-line functions of the containers code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/cGEN_CharArray.h"

extern "C" {
void cGEN_CharArray_FreeData_0056AAC0(void*);
void Sub_005BB950(void*);
void aGEN_Array_Reset_0056A9E0(void*);
void String_t_String_t_005FDA60(void*);
void StaticDtorPathGLOBALLevelSetupIni_006361C0();
void StaticDtorPathSplinesIni_006361D0();
void StaticDtorPathSpl_759814_006361E0();
void StaticDtorPathSpl_006361F0();
void StaticDtorPathGlobalIni_7596F4_00636200();
void StaticDtorPathTimedVectorPairsIni_00636210();
void StaticDtorPathIfp_00636220();
void StaticDtorPathAllAnimsPc_00636230();
void StaticDtorPathPARTICLEEFFECTSIni_00636240();
void StaticDtorPathGlobalSfxMhFxPcTex_00636250();
void StaticDtorPathModelspcTex_00636260();
void StaticDtorPathModelspcMdl_00636270();
void StaticDtorPathSplinesSPL_00636280();
void StaticDtorPathLevelsGlobalGAMESCC_00636290();
void StaticDtorPathGlobalGmodelspcMdl_006362A0();
void StaticDtorPathGlobalGmodelspcTex_006362B0();
void StaticDtorPathMatPcBin_006362C0();
void StaticDtorPathMoviesSubtitles_006362D0();
void StaticDtorPathGlobal_006362E0();
void StaticDtorPathGlobalSfxMhFxPcTex_7597A4_006362F0();
void StaticDtorPathGlobalSfxMhFxPcFxb_00636300();
void StaticDtorPathGLOBALWeatherIni_00636310();
void StaticDtorPathGlobalBunPcMdl_00636320();
void StaticDtorPathGlobalBunPcTex_00636330();
void StaticDtorPathGlobalHelPcMdl_00636340();
void StaticDtorPathGlobalHelPcTex_00636350();
void StaticDtorPathGlobalTrmpPcMdl_00636360();
void StaticDtorPathGlobalTrmpPcTex_00636370();
void StaticDtorPathGlobalPigPcMdl_00636380();
void StaticDtorPathGlobalPigPcTex_00636390();
void StaticDtorPathGlobalPicturesTitlePcTex_006363A0();
void StaticDtorPathPicturesLoadLOADPCTex_006363B0();
void StaticDtorPathPICLOADPcTex_006363C0();
void StaticDtorPathGlobalInitscriptsFontDat_006363D0();
void StaticDtorPathGlobalInitscriptsResource32Glg_006363E0();
void StaticDtorPathGlobalInitscriptsResource32Glg_7597C4_006363F0();
void StaticDtorPathInitscriptsFrontendMeleeTxt_00636400();
void StaticDtorPathGlobalPicturesGuiPcTex_00636410();
void StaticDtorPathGlobalPicturesIngamePcTex_00636420();
void StaticDtorPathGlobalPicturesGlobalPcTex_00636430();
void StaticDtorPathGlobalInitscriptsNEOMENUTxt_00636440();
void StaticDtorPathControllerPage_00636450();
void StaticDtorPathGlobalInitscriptsOVERLAYTxt_00636460();
void StaticDtorPathGlobalInitscriptsSETTINGSTxt_00636470();
void StaticDtorPathInitscriptsFrontendHudTxt_00636480();
void StaticDtorPathGlobalInitscriptsSTATUSTxt_00636490();
void StaticDtorPathGlobalInitscriptsSwapTxt_006364A0();
void StaticDtorPathGlobalInitscriptsCharJapTxt_006364B0();
void StaticDtorPathGlobalInitscriptsKEY1Txt_006364C0();
void StaticDtorPathGlobalInitscriptsKEY2Txt_006364D0();
void StaticDtorPathGlobalInitscriptsKEY3Txt_006364E0();
void StaticDtorPathGlobalInitscriptsLEVELSTxt_006364F0();
void StaticDtorPathInitscriptsFrontendLanguagesEngTxt_00636500();
void StaticDtorPathInitscriptsFxFxsphereTxt_00636510();
extern uint8_t g_PigTexturePath_0075952C[];
extern uint8_t g_FontFileName_00759534[];
extern uint8_t g_SettingsFileName_00759544[];
extern uint8_t g_00759554[];
extern uint8_t g_SubtitleFolder_0075955C[];
extern uint8_t g_TextOverlaySettingsPath_00759564[];
extern uint8_t g_00759574[];
extern uint8_t g_PathAllAnimsPc_00759584[];
extern uint8_t g_TextDirectory_0075958C[];
extern uint8_t g_00759594[];
extern uint8_t g_IngamePicturesPath_0075959C[];
extern uint8_t g_MeleeFileName_007595B4[];
extern uint8_t g_GameScriptPath_007595BC[];
extern uint8_t g_StatusFileName_007595EC[];
extern uint8_t g_PathIfp_007595F4[];
extern uint8_t g_BunnyTexturePath_00759604[];
extern uint8_t g_0075960C[];
extern uint8_t g_00759614[];
extern uint8_t g_HudFileName_00759624[];
extern uint8_t g_PigModelPath_00759634[];
extern uint8_t g_MenuFilePath_0075963C[];
extern uint8_t g_EffectFileName_00759644[];
extern uint8_t g_0075965C[];
extern uint8_t g_PathTimedVectorPairsIni_0075966C[];
extern uint8_t g_GlobalSettingsFile_0075968C[];
extern uint8_t g_ModelPathB_007596B4[];
extern uint8_t g_007596C4[];
extern uint8_t g_MonkeyModelPath_007596CC[];
extern uint8_t g_007596E4[];
extern uint8_t g_007596EC[];
extern uint8_t g_PathGlobalIni_007596F4[];
extern uint8_t g_LoadingPictureFile_00759714[];
extern uint8_t g_0075972C[];
extern uint8_t g_00759734[];
extern uint8_t g_0075973C[];
extern uint8_t g_ModelPathA_00759744[];
extern uint8_t g_0075974C[];
extern uint8_t g_0075976C[];
extern uint8_t g_SwapFileName_0075977C[];
extern uint8_t g_0075978C[];
extern uint8_t g_MonkeyTexturePath_0075979C[];
extern uint8_t g_EffectTexturePath_007597A4[];
extern uint8_t g_007597BC[];
extern uint8_t g_007597C4[];
extern uint8_t g_WeatherIniPath_007597CC[];
extern uint8_t g_BunnyModelPath_007597D4[];
extern uint8_t g_007597E4[];
extern uint8_t g_FxPath_007597EC[];
extern uint8_t g_MaterialFileName_007597F4[];
extern uint8_t g_GuiPicturesPath_007597FC[];
extern uint8_t g_00759804[];
extern uint8_t g_00759814[];
extern uint8_t g_GlobalPicturesPath_0075982C[];
extern uint8_t g_00759834[];
}
// @abi 0x0056AAC0 void(ecx)
// @abi 0x005BB950 void(ecx)
// @abi 0x0056A9E0 void(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x006361C0 eax()
// @abi 0x006361D0 eax()
// @abi 0x006361E0 eax()
// @abi 0x006361F0 eax()
// @abi 0x00636200 eax()
// @abi 0x00636210 eax()
// @abi 0x00636220 eax()
// @abi 0x00636230 eax()
// @abi 0x00636240 eax()
// @abi 0x00636250 eax()
// @abi 0x00636260 eax()
// @abi 0x00636270 eax()
// @abi 0x00636280 eax()
// @abi 0x00636290 eax()
// @abi 0x006362A0 eax()
// @abi 0x006362B0 eax()
// @abi 0x006362C0 eax()
// @abi 0x006362D0 eax()
// @abi 0x006362E0 eax()
// @abi 0x006362F0 eax()
// @abi 0x00636300 eax()
// @abi 0x00636310 eax()
// @abi 0x00636320 eax()
// @abi 0x00636330 eax()
// @abi 0x00636340 eax()
// @abi 0x00636350 eax()
// @abi 0x00636360 eax()
// @abi 0x00636370 eax()
// @abi 0x00636380 eax()
// @abi 0x00636390 eax()
// @abi 0x006363A0 eax()
// @abi 0x006363B0 eax()
// @abi 0x006363C0 eax()
// @abi 0x006363D0 eax()
// @abi 0x006363E0 eax()
// @abi 0x006363F0 eax()
// @abi 0x00636400 eax()
// @abi 0x00636410 eax()
// @abi 0x00636420 eax()
// @abi 0x00636430 eax()
// @abi 0x00636440 eax()
// @abi 0x00636450 eax()
// @abi 0x00636460 eax()
// @abi 0x00636470 eax()
// @abi 0x00636480 eax()
// @abi 0x00636490 eax()
// @abi 0x006364A0 eax()
// @abi 0x006364B0 eax()
// @abi 0x006364C0 eax()
// @abi 0x006364D0 eax()
// @abi 0x006364E0 eax()
// @abi 0x006364F0 eax()
// @abi 0x00636500 eax()
// @abi 0x00636510 eax()

// @fn 0x0056AB20 void(ecx)
extern "C" void cGEN_CharArray_Free_0056AB20(cGEN_CharArray* self)
{
    cGEN_CharArray_FreeData_0056AAC0(self);
    Sub_005BB950(self);
    aGEN_Array_Reset_0056A9E0(self);
}

// @fn 0x00633A40 eax()
extern "C" word_t StaticInit_75968C_00633A40()
{
    String_t_String_t_005FDA60(g_GlobalSettingsFile_0075968C);
    word_t v2 = (word_t)atexit(StaticDtorPathGLOBALLevelSetupIni_006361C0);
    return v2;
}

// @fn 0x00633A60 eax()
extern "C" word_t StaticInit_759594_00633A60()
{
    String_t_String_t_005FDA60(g_00759594);
    word_t v2 = (word_t)atexit(StaticDtorPathSplinesIni_006361D0);
    return v2;
}

// @fn 0x00633A80 eax()
extern "C" word_t StaticInit_759814_00633A80()
{
    String_t_String_t_005FDA60(g_00759814);
    word_t v2 = (word_t)atexit(StaticDtorPathSpl_759814_006361E0);
    return v2;
}

// @fn 0x00633AA0 eax()
extern "C" word_t StaticInit_7596EC_00633AA0()
{
    String_t_String_t_005FDA60(g_007596EC);
    word_t v2 = (word_t)atexit(StaticDtorPathSpl_006361F0);
    return v2;
}

// @fn 0x00633AC0 eax()
extern "C" word_t StaticInit_7596F4_00633AC0()
{
    String_t_String_t_005FDA60(g_PathGlobalIni_007596F4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalIni_7596F4_00636200);
    return v2;
}

// @fn 0x00633AE0 eax()
extern "C" word_t StaticInit_75966C_00633AE0()
{
    String_t_String_t_005FDA60(g_PathTimedVectorPairsIni_0075966C);
    word_t v2 = (word_t)atexit(StaticDtorPathTimedVectorPairsIni_00636210);
    return v2;
}

// @fn 0x00633B00 eax()
extern "C" word_t StaticInit_7595F4_00633B00()
{
    String_t_String_t_005FDA60(g_PathIfp_007595F4);
    word_t v2 = (word_t)atexit(StaticDtorPathIfp_00636220);
    return v2;
}

// @fn 0x00633B20 eax()
extern "C" word_t StaticInit_759584_00633B20()
{
    String_t_String_t_005FDA60(g_PathAllAnimsPc_00759584);
    word_t v2 = (word_t)atexit(StaticDtorPathAllAnimsPc_00636230);
    return v2;
}

// @fn 0x00633B40 eax()
extern "C" word_t StaticInit_759644_00633B40()
{
    String_t_String_t_005FDA60(g_EffectFileName_00759644);
    word_t v2 = (word_t)atexit(StaticDtorPathPARTICLEEFFECTSIni_00636240);
    return v2;
}

// @fn 0x00633B60 eax()
extern "C" word_t StaticInit_75972C_00633B60()
{
    String_t_String_t_005FDA60(g_0075972C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalSfxMhFxPcTex_00636250);
    return v2;
}

// @fn 0x00633B80 eax()
extern "C" word_t StaticInit_75965C_00633B80()
{
    String_t_String_t_005FDA60(g_0075965C);
    word_t v2 = (word_t)atexit(StaticDtorPathModelspcTex_00636260);
    return v2;
}

// @fn 0x00633BA0 eax()
extern "C" word_t StaticInit_75960C_00633BA0()
{
    String_t_String_t_005FDA60(g_0075960C);
    word_t v2 = (word_t)atexit(StaticDtorPathModelspcMdl_00636270);
    return v2;
}

// @fn 0x00633BC0 eax()
extern "C" word_t StaticInit_759614_00633BC0()
{
    String_t_String_t_005FDA60(g_00759614);
    word_t v2 = (word_t)atexit(StaticDtorPathSplinesSPL_00636280);
    return v2;
}

// @fn 0x00633BE0 eax()
extern "C" word_t StaticInit_7595BC_00633BE0()
{
    String_t_String_t_005FDA60(g_GameScriptPath_007595BC);
    word_t v2 = (word_t)atexit(StaticDtorPathLevelsGlobalGAMESCC_00636290);
    return v2;
}

// @fn 0x00633C00 eax()
extern "C" word_t StaticInit_7596B4_00633C00()
{
    String_t_String_t_005FDA60(g_ModelPathB_007596B4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalGmodelspcMdl_006362A0);
    return v2;
}

// @fn 0x00633C20 eax()
extern "C" word_t StaticInit_759744_00633C20()
{
    String_t_String_t_005FDA60(g_ModelPathA_00759744);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalGmodelspcTex_006362B0);
    return v2;
}

// @fn 0x00633C40 eax()
extern "C" word_t StaticInit_7597F4_00633C40()
{
    String_t_String_t_005FDA60(g_MaterialFileName_007597F4);
    word_t v2 = (word_t)atexit(StaticDtorPathMatPcBin_006362C0);
    return v2;
}

// @fn 0x00633C60 eax()
extern "C" word_t StaticInit_75955C_00633C60()
{
    String_t_String_t_005FDA60(g_SubtitleFolder_0075955C);
    word_t v2 = (word_t)atexit(StaticDtorPathMoviesSubtitles_006362D0);
    return v2;
}

// @fn 0x00633C80 eax()
extern "C" word_t StaticInit_75958C_00633C80()
{
    String_t_String_t_005FDA60(g_TextDirectory_0075958C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobal_006362E0);
    return v2;
}

// @fn 0x00633CA0 eax()
extern "C" word_t StaticInit_7597A4_00633CA0()
{
    String_t_String_t_005FDA60(g_EffectTexturePath_007597A4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalSfxMhFxPcTex_7597A4_006362F0);
    return v2;
}

// @fn 0x00633CC0 eax()
extern "C" word_t StaticInit_7597EC_00633CC0()
{
    String_t_String_t_005FDA60(g_FxPath_007597EC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalSfxMhFxPcFxb_00636300);
    return v2;
}

// @fn 0x00633CE0 eax()
extern "C" word_t StaticInit_7597CC_00633CE0()
{
    String_t_String_t_005FDA60(g_WeatherIniPath_007597CC);
    word_t v2 = (word_t)atexit(StaticDtorPathGLOBALWeatherIni_00636310);
    return v2;
}

// @fn 0x00633D00 eax()
extern "C" word_t StaticInit_7597D4_00633D00()
{
    String_t_String_t_005FDA60(g_BunnyModelPath_007597D4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalBunPcMdl_00636320);
    return v2;
}

// @fn 0x00633D20 eax()
extern "C" word_t StaticInit_759604_00633D20()
{
    String_t_String_t_005FDA60(g_BunnyTexturePath_00759604);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalBunPcTex_00636330);
    return v2;
}

// @fn 0x00633D40 eax()
extern "C" word_t StaticInit_7596CC_00633D40()
{
    String_t_String_t_005FDA60(g_MonkeyModelPath_007596CC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalHelPcMdl_00636340);
    return v2;
}

// @fn 0x00633D60 eax()
extern "C" word_t StaticInit_75979C_00633D60()
{
    String_t_String_t_005FDA60(g_MonkeyTexturePath_0075979C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalHelPcTex_00636350);
    return v2;
}

// @fn 0x00633D80 eax()
extern "C" word_t StaticInit_7596C4_00633D80()
{
    String_t_String_t_005FDA60(g_007596C4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalTrmpPcMdl_00636360);
    return v2;
}

// @fn 0x00633DA0 eax()
extern "C" word_t StaticInit_759804_00633DA0()
{
    String_t_String_t_005FDA60(g_00759804);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalTrmpPcTex_00636370);
    return v2;
}

// @fn 0x00633DC0 eax()
extern "C" word_t StaticInit_759634_00633DC0()
{
    String_t_String_t_005FDA60(g_PigModelPath_00759634);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPigPcMdl_00636380);
    return v2;
}

// @fn 0x00633DE0 eax()
extern "C" word_t StaticInit_75952C_00633DE0()
{
    String_t_String_t_005FDA60(g_PigTexturePath_0075952C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPigPcTex_00636390);
    return v2;
}

// @fn 0x00633E00 eax()
extern "C" word_t StaticInit_759834_00633E00()
{
    String_t_String_t_005FDA60(g_00759834);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPicturesTitlePcTex_006363A0);
    return v2;
}

// @fn 0x00633E20 eax()
extern "C" word_t StaticInit_75974C_00633E20()
{
    String_t_String_t_005FDA60(g_0075974C);
    word_t v2 = (word_t)atexit(StaticDtorPathPicturesLoadLOADPCTex_006363B0);
    return v2;
}

// @fn 0x00633E40 eax()
extern "C" word_t StaticInit_759714_00633E40()
{
    String_t_String_t_005FDA60(g_LoadingPictureFile_00759714);
    word_t v2 = (word_t)atexit(StaticDtorPathPICLOADPcTex_006363C0);
    return v2;
}

// @fn 0x00633E60 eax()
extern "C" word_t StaticInit_759534_00633E60()
{
    String_t_String_t_005FDA60(g_FontFileName_00759534);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsFontDat_006363D0);
    return v2;
}

// @fn 0x00633E80 eax()
extern "C" word_t StaticInit_75973C_00633E80()
{
    String_t_String_t_005FDA60(g_0075973C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsResource32Glg_006363E0);
    return v2;
}

// @fn 0x00633EA0 eax()
extern "C" word_t StaticInit_7597C4_00633EA0()
{
    String_t_String_t_005FDA60(g_007597C4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsResource32Glg_7597C4_006363F0);
    return v2;
}

// @fn 0x00633EC0 eax()
extern "C" word_t StaticInit_7595B4_00633EC0()
{
    String_t_String_t_005FDA60(g_MeleeFileName_007595B4);
    word_t v2 = (word_t)atexit(StaticDtorPathInitscriptsFrontendMeleeTxt_00636400);
    return v2;
}

// @fn 0x00633EE0 eax()
extern "C" word_t StaticInit_7597FC_00633EE0()
{
    String_t_String_t_005FDA60(g_GuiPicturesPath_007597FC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPicturesGuiPcTex_00636410);
    return v2;
}

// @fn 0x00633F00 eax()
extern "C" word_t StaticInit_75959C_00633F00()
{
    String_t_String_t_005FDA60(g_IngamePicturesPath_0075959C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPicturesIngamePcTex_00636420);
    return v2;
}

// @fn 0x00633F20 eax()
extern "C" word_t StaticInit_75982C_00633F20()
{
    String_t_String_t_005FDA60(g_GlobalPicturesPath_0075982C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPicturesGlobalPcTex_00636430);
    return v2;
}

// @fn 0x00633F40 eax()
extern "C" word_t StaticInit_75963C_00633F40()
{
    String_t_String_t_005FDA60(g_MenuFilePath_0075963C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsNEOMENUTxt_00636440);
    return v2;
}

// @fn 0x00633F60 eax()
extern "C" word_t StaticInit_759574_00633F60()
{
    String_t_String_t_005FDA60(g_00759574);
    word_t v2 = (word_t)atexit(StaticDtorPathControllerPage_00636450);
    return v2;
}

// @fn 0x00633F80 eax()
extern "C" word_t StaticInit_759564_00633F80()
{
    String_t_String_t_005FDA60(g_TextOverlaySettingsPath_00759564);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsOVERLAYTxt_00636460);
    return v2;
}

// @fn 0x00633FA0 eax()
extern "C" word_t StaticInit_759544_00633FA0()
{
    String_t_String_t_005FDA60(g_SettingsFileName_00759544);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsSETTINGSTxt_00636470);
    return v2;
}

// @fn 0x00633FC0 eax()
extern "C" word_t StaticInit_759624_00633FC0()
{
    String_t_String_t_005FDA60(g_HudFileName_00759624);
    word_t v2 = (word_t)atexit(StaticDtorPathInitscriptsFrontendHudTxt_00636480);
    return v2;
}

// @fn 0x00633FE0 eax()
extern "C" word_t StaticInit_7595EC_00633FE0()
{
    String_t_String_t_005FDA60(g_StatusFileName_007595EC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsSTATUSTxt_00636490);
    return v2;
}

// @fn 0x00634000 eax()
extern "C" word_t StaticInit_75977C_00634000()
{
    String_t_String_t_005FDA60(g_SwapFileName_0075977C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsSwapTxt_006364A0);
    return v2;
}

// @fn 0x00634020 eax()
extern "C" word_t StaticInit_759554_00634020()
{
    String_t_String_t_005FDA60(g_00759554);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsCharJapTxt_006364B0);
    return v2;
}

// @fn 0x00634040 eax()
extern "C" word_t StaticInit_7596E4_00634040()
{
    String_t_String_t_005FDA60(g_007596E4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsKEY1Txt_006364C0);
    return v2;
}

// @fn 0x00634060 eax()
extern "C" word_t StaticInit_75976C_00634060()
{
    String_t_String_t_005FDA60(g_0075976C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsKEY2Txt_006364D0);
    return v2;
}

// @fn 0x00634080 eax()
extern "C" word_t StaticInit_75978C_00634080()
{
    String_t_String_t_005FDA60(g_0075978C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsKEY3Txt_006364E0);
    return v2;
}

// @fn 0x006340A0 eax()
extern "C" word_t StaticInit_7597E4_006340A0()
{
    String_t_String_t_005FDA60(g_007597E4);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsLEVELSTxt_006364F0);
    return v2;
}

// @fn 0x006340C0 eax()
extern "C" word_t StaticInit_7597BC_006340C0()
{
    String_t_String_t_005FDA60(g_007597BC);
    word_t v2 = (word_t)atexit(StaticDtorPathInitscriptsFrontendLanguagesEngTxt_00636500);
    return v2;
}

// @fn 0x006340E0 eax()
extern "C" word_t StaticInit_759734_006340E0()
{
    String_t_String_t_005FDA60(g_00759734);
    word_t v2 = (word_t)atexit(StaticDtorPathInitscriptsFxFxsphereTxt_00636510);
    return v2;
}
