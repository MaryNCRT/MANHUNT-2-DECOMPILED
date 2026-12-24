// Small straight-line functions of the file code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CompressedMemoryStream.h"

extern "C" {
void Zlib_Alloc_0053AEA0();
void Zlib_Free_0053AEC0();
void Sub_006117A0(void*, word_t, word_t);
void CompressedMemoryStream_Close_0053BBA0(void*);
void CIniFileHandler_CIniFileHandler_0053AEE0(void*);
void StaticDtorIniFileHandler_00635A90();
void String_t_Dtor_005FDB40(void*);
extern uint8_t vt_BufferedStream_00661CFC[];
extern uint8_t vt_CompressedMemoryStream_00661E20[];
extern uint8_t g_00661E3C[];
extern uint8_t g_IniFileHandler_006ECD10[];
extern uint8_t g_PigTexturePath_0075952C[];
extern uint8_t g_FontFileName_00759534[];
extern uint8_t g_EntitySoundFileName_0075953C[];
extern uint8_t g_SettingsFileName_00759544[];
extern uint8_t g_00759554[];
extern uint8_t g_SubtitleFolder_0075955C[];
extern uint8_t g_TextOverlaySettingsPath_00759564[];
extern uint8_t g_00759574[];
extern uint8_t g_PathAllAnimsPc_00759584[];
extern uint8_t g_TextDirectory_0075958C[];
extern uint8_t g_00759594[];
extern uint8_t g_IngamePicturesPath_0075959C[];
extern uint8_t g_GraphName_007595A4[];
extern uint8_t g_MeleeFileName_007595B4[];
extern uint8_t g_GameScriptPath_007595BC[];
extern uint8_t g_LevelScriptExtension_007595D4[];
extern uint8_t g_StatusFileName_007595EC[];
extern uint8_t g_PathIfp_007595F4[];
extern uint8_t g_WeaponTypesFileName_007595FC[];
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
extern uint8_t g_007596A4[];
extern uint8_t g_ModelPathB_007596B4[];
extern uint8_t g_LevelSettingsFile_007596BC[];
extern uint8_t g_007596C4[];
extern uint8_t g_MonkeyModelPath_007596CC[];
extern uint8_t g_007596E4[];
extern uint8_t g_007596EC[];
extern uint8_t g_PathGlobalIni_007596F4[];
extern uint8_t g_InterestingSoundsFileName_007596FC[];
extern uint8_t g_LoadingPictureFile_00759714[];
extern uint8_t g_0075972C[];
extern uint8_t g_0075973C[];
extern uint8_t g_ModelPathA_00759744[];
extern uint8_t g_0075974C[];
extern uint8_t g_SwapFileName_0075977C[];
extern uint8_t g_MonkeyTexturePath_0075979C[];
extern uint8_t g_EffectTexturePath_007597A4[];
extern uint8_t g_007597C4[];
extern uint8_t g_WeatherIniPath_007597CC[];
extern uint8_t g_BunnyModelPath_007597D4[];
extern uint8_t g_FxPath_007597EC[];
extern uint8_t g_MaterialFileName_007597F4[];
extern uint8_t g_GuiPicturesPath_007597FC[];
extern uint8_t g_00759804[];
extern uint8_t g_00759814[];
extern uint8_t g_ShotTypesFileName_00759824[];
extern uint8_t g_GlobalPicturesPath_0075982C[];
extern uint8_t g_00759834[];
}
// @abi 0x0053AEA0 eax(s0,s1,s2)
// @abi 0x0053AEC0 eax(s0,s1)
// @abi 0x006117A0 eax(s0,s1,s2)
// @abi 0x0053BBA0 eax(ecx)
// @abi 0x0053AEE0 eax(ecx)
// @abi 0x00635A90 eax()
// @abi 0x005FDB40 void(ecx)

// @fn 0x0053B9D0 eax(ecx,s0,s1,s2)
extern "C" void* CompressedMemoryStream_CompressedMemoryStream_0053B9D0(CompressedMemoryStream* self, word_t a1, word_t a2, word_t a3)
{
    self->source = (void*)(a1);
    self->vtable = (void**)vt_CompressedMemoryStream_00661E20;
    self->compressedSize = a2;
    self->size = a3;
    self->position = 0;
    self->available = 0;
    AT(word_t, self, 0x103C) = (word_t)&Zlib_Alloc_0053AEA0;
    AT(word_t, self, 0x1040) = (word_t)&Zlib_Free_0053AEC0;
    AT(word_t, self, 0x1044) = 0;
    Sub_006117A0(((uint8_t*)self + 0x101C), (word_t)g_00661E3C, 56);
    word_t v3 = ((word_t)self->source);
    AT(word_t, self, 0x1020) = ((word_t)self->compressedSize);
    AT(word_t, ((uint8_t*)self + 0x101C), 0x0) = v3;
    return self;
}

// @fn 0x0053CB40 void(ecx)
extern "C" void CompressedMemoryStream_Dtor_0053CB40(CompressedMemoryStream* self)
{
    self->vtable = (void**)vt_CompressedMemoryStream_00661E20;
    CompressedMemoryStream_Close_0053BBA0(self);
    self->vtable = (void**)vt_BufferedStream_00661CFC;
}

// @fn 0x00632DC0 eax()
extern "C" word_t StaticInit_6ECD10_00632DC0()
{
    CIniFileHandler_CIniFileHandler_0053AEE0(g_IniFileHandler_006ECD10);
    word_t v2 = (word_t)atexit(StaticDtorIniFileHandler_00635A90);
    return v2;
}

// @fn 0x00636140 void()
extern "C" void StaticDtorPathMapaiPcGrf_00636140()
{
    String_t_Dtor_005FDB40(g_GraphName_007595A4);
}

// @fn 0x00636150 void()
extern "C" void StaticDtorPathSniperGrf_00636150()
{
    String_t_Dtor_005FDB40(g_007596A4);
}

// @fn 0x00636160 void()
extern "C" void StaticDtorPathAISOUNDSIni_00636160()
{
    String_t_Dtor_005FDB40(g_InterestingSoundsFileName_007596FC);
}

// @fn 0x00636170 void()
extern "C" void StaticDtorPathENTITYSTATESOUNDSIni_00636170()
{
    String_t_Dtor_005FDB40(g_EntitySoundFileName_0075953C);
}

// @fn 0x00636180 void()
extern "C" void StaticDtorPathSHOTTYPEDATAIni_00636180()
{
    String_t_Dtor_005FDB40(g_ShotTypesFileName_00759824);
}

// @fn 0x00636190 void()
extern "C" void StaticDtorPathWEAPONTYPEDATAIni_00636190()
{
    String_t_Dtor_005FDB40(g_WeaponTypesFileName_007595FC);
}

// @fn 0x006361A0 void()
extern "C" void StaticDtorPathMls_006361A0()
{
    String_t_Dtor_005FDB40(g_LevelScriptExtension_007595D4);
}

// @fn 0x006361B0 void()
extern "C" void StaticDtorPathLevelSetupIni_006361B0()
{
    String_t_Dtor_005FDB40(g_LevelSettingsFile_007596BC);
}

// @fn 0x006361C0 void()
extern "C" void StaticDtorPathGLOBALLevelSetupIni_006361C0()
{
    String_t_Dtor_005FDB40(g_GlobalSettingsFile_0075968C);
}

// @fn 0x006361D0 void()
extern "C" void StaticDtorPathSplinesIni_006361D0()
{
    String_t_Dtor_005FDB40(g_00759594);
}

// @fn 0x006361E0 void()
extern "C" void StaticDtorPathSpl_759814_006361E0()
{
    String_t_Dtor_005FDB40(g_00759814);
}

// @fn 0x006361F0 void()
extern "C" void StaticDtorPathSpl_006361F0()
{
    String_t_Dtor_005FDB40(g_007596EC);
}

// @fn 0x00636200 void()
extern "C" void StaticDtorPathGlobalIni_7596F4_00636200()
{
    String_t_Dtor_005FDB40(g_PathGlobalIni_007596F4);
}

// @fn 0x00636210 void()
extern "C" void StaticDtorPathTimedVectorPairsIni_00636210()
{
    String_t_Dtor_005FDB40(g_PathTimedVectorPairsIni_0075966C);
}

// @fn 0x00636220 void()
extern "C" void StaticDtorPathIfp_00636220()
{
    String_t_Dtor_005FDB40(g_PathIfp_007595F4);
}

// @fn 0x00636230 void()
extern "C" void StaticDtorPathAllAnimsPc_00636230()
{
    String_t_Dtor_005FDB40(g_PathAllAnimsPc_00759584);
}

// @fn 0x00636240 void()
extern "C" void StaticDtorPathPARTICLEEFFECTSIni_00636240()
{
    String_t_Dtor_005FDB40(g_EffectFileName_00759644);
}

// @fn 0x00636250 void()
extern "C" void StaticDtorPathGlobalSfxMhFxPcTex_00636250()
{
    String_t_Dtor_005FDB40(g_0075972C);
}

// @fn 0x00636260 void()
extern "C" void StaticDtorPathModelspcTex_00636260()
{
    String_t_Dtor_005FDB40(g_0075965C);
}

// @fn 0x00636270 void()
extern "C" void StaticDtorPathModelspcMdl_00636270()
{
    String_t_Dtor_005FDB40(g_0075960C);
}

// @fn 0x00636280 void()
extern "C" void StaticDtorPathSplinesSPL_00636280()
{
    String_t_Dtor_005FDB40(g_00759614);
}

// @fn 0x00636290 void()
extern "C" void StaticDtorPathLevelsGlobalGAMESCC_00636290()
{
    String_t_Dtor_005FDB40(g_GameScriptPath_007595BC);
}

// @fn 0x006362A0 void()
extern "C" void StaticDtorPathGlobalGmodelspcMdl_006362A0()
{
    String_t_Dtor_005FDB40(g_ModelPathB_007596B4);
}

// @fn 0x006362B0 void()
extern "C" void StaticDtorPathGlobalGmodelspcTex_006362B0()
{
    String_t_Dtor_005FDB40(g_ModelPathA_00759744);
}

// @fn 0x006362C0 void()
extern "C" void StaticDtorPathMatPcBin_006362C0()
{
    String_t_Dtor_005FDB40(g_MaterialFileName_007597F4);
}

// @fn 0x006362D0 void()
extern "C" void StaticDtorPathMoviesSubtitles_006362D0()
{
    String_t_Dtor_005FDB40(g_SubtitleFolder_0075955C);
}

// @fn 0x006362E0 void()
extern "C" void StaticDtorPathGlobal_006362E0()
{
    String_t_Dtor_005FDB40(g_TextDirectory_0075958C);
}

// @fn 0x006362F0 void()
extern "C" void StaticDtorPathGlobalSfxMhFxPcTex_7597A4_006362F0()
{
    String_t_Dtor_005FDB40(g_EffectTexturePath_007597A4);
}

// @fn 0x00636300 void()
extern "C" void StaticDtorPathGlobalSfxMhFxPcFxb_00636300()
{
    String_t_Dtor_005FDB40(g_FxPath_007597EC);
}

// @fn 0x00636310 void()
extern "C" void StaticDtorPathGLOBALWeatherIni_00636310()
{
    String_t_Dtor_005FDB40(g_WeatherIniPath_007597CC);
}

// @fn 0x00636320 void()
extern "C" void StaticDtorPathGlobalBunPcMdl_00636320()
{
    String_t_Dtor_005FDB40(g_BunnyModelPath_007597D4);
}

// @fn 0x00636330 void()
extern "C" void StaticDtorPathGlobalBunPcTex_00636330()
{
    String_t_Dtor_005FDB40(g_BunnyTexturePath_00759604);
}

// @fn 0x00636340 void()
extern "C" void StaticDtorPathGlobalHelPcMdl_00636340()
{
    String_t_Dtor_005FDB40(g_MonkeyModelPath_007596CC);
}

// @fn 0x00636350 void()
extern "C" void StaticDtorPathGlobalHelPcTex_00636350()
{
    String_t_Dtor_005FDB40(g_MonkeyTexturePath_0075979C);
}

// @fn 0x00636360 void()
extern "C" void StaticDtorPathGlobalTrmpPcMdl_00636360()
{
    String_t_Dtor_005FDB40(g_007596C4);
}

// @fn 0x00636370 void()
extern "C" void StaticDtorPathGlobalTrmpPcTex_00636370()
{
    String_t_Dtor_005FDB40(g_00759804);
}

// @fn 0x00636380 void()
extern "C" void StaticDtorPathGlobalPigPcMdl_00636380()
{
    String_t_Dtor_005FDB40(g_PigModelPath_00759634);
}

// @fn 0x00636390 void()
extern "C" void StaticDtorPathGlobalPigPcTex_00636390()
{
    String_t_Dtor_005FDB40(g_PigTexturePath_0075952C);
}

// @fn 0x006363A0 void()
extern "C" void StaticDtorPathGlobalPicturesTitlePcTex_006363A0()
{
    String_t_Dtor_005FDB40(g_00759834);
}

// @fn 0x006363B0 void()
extern "C" void StaticDtorPathPicturesLoadLOADPCTex_006363B0()
{
    String_t_Dtor_005FDB40(g_0075974C);
}

// @fn 0x006363C0 void()
extern "C" void StaticDtorPathPICLOADPcTex_006363C0()
{
    String_t_Dtor_005FDB40(g_LoadingPictureFile_00759714);
}

// @fn 0x006363D0 void()
extern "C" void StaticDtorPathGlobalInitscriptsFontDat_006363D0()
{
    String_t_Dtor_005FDB40(g_FontFileName_00759534);
}

// @fn 0x006363E0 void()
extern "C" void StaticDtorPathGlobalInitscriptsResource32Glg_006363E0()
{
    String_t_Dtor_005FDB40(g_0075973C);
}

// @fn 0x006363F0 void()
extern "C" void StaticDtorPathGlobalInitscriptsResource32Glg_7597C4_006363F0()
{
    String_t_Dtor_005FDB40(g_007597C4);
}

// @fn 0x00636400 void()
extern "C" void StaticDtorPathInitscriptsFrontendMeleeTxt_00636400()
{
    String_t_Dtor_005FDB40(g_MeleeFileName_007595B4);
}

// @fn 0x00636410 void()
extern "C" void StaticDtorPathGlobalPicturesGuiPcTex_00636410()
{
    String_t_Dtor_005FDB40(g_GuiPicturesPath_007597FC);
}

// @fn 0x00636420 void()
extern "C" void StaticDtorPathGlobalPicturesIngamePcTex_00636420()
{
    String_t_Dtor_005FDB40(g_IngamePicturesPath_0075959C);
}

// @fn 0x00636430 void()
extern "C" void StaticDtorPathGlobalPicturesGlobalPcTex_00636430()
{
    String_t_Dtor_005FDB40(g_GlobalPicturesPath_0075982C);
}

// @fn 0x00636440 void()
extern "C" void StaticDtorPathGlobalInitscriptsNEOMENUTxt_00636440()
{
    String_t_Dtor_005FDB40(g_MenuFilePath_0075963C);
}

// @fn 0x00636450 void()
extern "C" void StaticDtorPathControllerPage_00636450()
{
    String_t_Dtor_005FDB40(g_00759574);
}

// @fn 0x00636460 void()
extern "C" void StaticDtorPathGlobalInitscriptsOVERLAYTxt_00636460()
{
    String_t_Dtor_005FDB40(g_TextOverlaySettingsPath_00759564);
}

// @fn 0x00636470 void()
extern "C" void StaticDtorPathGlobalInitscriptsSETTINGSTxt_00636470()
{
    String_t_Dtor_005FDB40(g_SettingsFileName_00759544);
}

// @fn 0x00636480 void()
extern "C" void StaticDtorPathInitscriptsFrontendHudTxt_00636480()
{
    String_t_Dtor_005FDB40(g_HudFileName_00759624);
}

// @fn 0x00636490 void()
extern "C" void StaticDtorPathGlobalInitscriptsSTATUSTxt_00636490()
{
    String_t_Dtor_005FDB40(g_StatusFileName_007595EC);
}

// @fn 0x006364A0 void()
extern "C" void StaticDtorPathGlobalInitscriptsSwapTxt_006364A0()
{
    String_t_Dtor_005FDB40(g_SwapFileName_0075977C);
}

// @fn 0x006364B0 void()
extern "C" void StaticDtorPathGlobalInitscriptsCharJapTxt_006364B0()
{
    String_t_Dtor_005FDB40(g_00759554);
}

// @fn 0x006364C0 void()
extern "C" void StaticDtorPathGlobalInitscriptsKEY1Txt_006364C0()
{
    String_t_Dtor_005FDB40(g_007596E4);
}
