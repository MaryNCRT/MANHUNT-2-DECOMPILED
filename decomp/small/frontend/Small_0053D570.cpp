// Small straight-line functions of the frontend code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/BackgroundAnimManager_t.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/ConfirmNewGamePage.h"
#include "mh2/classes/EyeLayerInset.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/StartPageMH.h"
#include "mh2/classes/TexAnimator.h"
#include "mh2/classes/TvGlitch_t.h"
#include "mh2/classes/TvLayerInset.h"
#include "mh2/classes/neo_ConfirmIngameQuitPage.h"
#include "mh2/classes/neo_ControllerPage.h"
#include "mh2/classes/neo_FlexText.h"
#include "mh2/classes/neo_IngameMainPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"

extern "C" {
word_t Camera_t_CreateWithFrame_005B8B20();
word_t TextureDictionary_t_Load_005CBF20(word_t, word_t);
uint8_t* LoadingBar_t_GetInstance_0042E162();
word_t LoadingBar_t_DrawLoadingScreen_0041E6DE(void*, word_t, word_t);
word_t SetCurrentLevelName_004B0510(word_t);
void cMusicManager_StopAll_004C5C90(void*);
void cMusicManager_SetMode_004C5CD0(void*, uint8_t);
void CColourRamp_t_PushRamp_00606B80(word_t, word_t, word_t, float);
uint8_t CColourRamp_t_SetRamp_00605C90(word_t, word_t, float);
void UnloadGlobalPictures_0053DF50();
void UnloadGuiPictures_0053DFA0(uint8_t);
void UnloadIngamePictures_0053E020();
void FreeFonts_0053EC00();
void CGlass_t_DeletePanes_005E2720();
void Map_Shutdown_0054C9D0();
void CDecals_t_Shutdown_0042E95E();
void NullStub_004E1150();
void Sub_00547650();
void Camera_t_Destroy_005B7FC0(word_t);
void EnterFrontend_0053E250();
void QueueFrontendCallback1_0053E360(word_t);
void CIm_t_DrawSprite_0042041B(float, float, float, float, word_t, word_t, word_t, word_t, word_t, uint8_t, word_t, word_t);
void SetMenuState_005476B0(word_t);
void ResetLevelRecords_0056A3C0();
void CMhGlobalData_ResetProfile_0056BFF0(void*, word_t);
void StartLevelFromMenu_005472D0(word_t, word_t);
word_t CText_GetText_0056B730(void*, word_t, word_t);
void MessageBox_Open1_00547710(word_t, word_t, word_t, uint8_t);
void MessageBox_Open2_00547780(word_t, word_t, word_t, word_t, word_t, word_t, uint8_t);
void MessageBox_Open3_00547810(word_t, word_t, word_t, word_t, word_t, word_t, uint8_t);
void Page_Ctor_00563A10(void*);
void String_t_String_t_005FDA60(void*);
void String_t_Dtor_005FDB40(void*);
void Page_Dtor_00563AF0(void*);
void Page_Activate_005648F0(void*, uint8_t, word_t);
void Page_SetSelection_005642C0(void*, word_t, word_t);
word_t PageEffectSettings_t_StaticInit_00554E45(word_t);
void LayeredPage_Ctor_00553100(void*);
void LayeredPage_Dtor_005519E0(void*);
void String_t_String_t_005FDE50(void*, word_t);
void ControllerPage_DeleteList_00557260(void*);
void PtrList_t_Clear_00605A80(void*);
void Item_Ctor_0055C040(void*);
word_t TextStyle_t_GetHorizontalAlign_0055BF50();
word_t TextStyle_t_GetVerticalAlign_0055BF80();
word_t TextStyle_t_GetTextEffect_0055BFD0();
float TextStyle_t_GetIntraParagraphHeight_0055C000();
float TextStyle_t_GetExtraParagraphHeight_0055C030();
void PrintText_00544180(word_t, float, float, float, float, float, word_t, uint8_t);
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t g_00659424[];
extern uint8_t g_00659780[];
extern uint8_t g_00663E40[];
extern uint8_t g_00663EA4[];
extern uint8_t vt_TvLayerInset_0066449C[];
extern uint8_t vt_ConfirmNewGamePage_006644BC[];
extern uint8_t vt_StartPageMH_006647EC[];
extern uint8_t vt_TexAnimator_0066483C[];
extern uint8_t vt_neo_ConfirmIngameQuitPage_0066490C[];
extern uint8_t vt_neo_ControllerPage_006649AC[];
extern uint8_t vt_neo_FlexText_00664AA0[];
extern uint8_t vt_neo_IngameMainPage_00664E74[];
extern uint8_t g_006A328C[];
extern uint8_t g_006A378C[];
extern uint8_t g_InputEnabled_006B17C4[];
extern uint8_t g_MusicManager_006FC1B8[];
extern uint8_t g_StartLevel_0075A95C[];
extern uint8_t g_BlackScreenPending_0075B150[];
extern uint8_t g_FrontendCamera_0075B6F0[];
extern uint8_t g_Unknown_0075B6FC[];
extern uint8_t g_Unknown_0075B707[];
extern uint8_t g_0075B75C[];
extern uint8_t g_0075B760[];
extern uint8_t g_PedWithFlag10_0075B784[];
extern uint8_t g_0075B788[];
extern uint8_t g_0075B78C[];
extern uint8_t g_0075B790[];
extern uint8_t g_FrontendMode_0075B7AC[];
extern uint8_t g_CursorTexture_0075BF0C[];
extern uint8_t g_0075C750[];
extern uint8_t g_0075C754[];
extern uint8_t g_Blink_0075C75C[];
extern uint8_t g_0075C760[];
extern uint8_t g_Unknown_0075C764[];
extern uint8_t g_0075C768[];
extern uint8_t g_0075C76C[];
extern uint8_t g_0075C770[];
extern uint8_t g_0075C774[];
extern uint8_t g_0075C778[];
extern uint8_t g_0075C77C[];
extern uint8_t g_0075C780[];
extern uint8_t g_0075C784[];
extern uint8_t g_0075C788[];
extern uint8_t g_0075C78C[];
extern uint8_t g_0075C790[];
extern uint8_t g_0075C794[];
extern uint8_t g_0075C798[];
extern uint8_t g_0075C79C[];
extern uint8_t g_0075C7A0[];
extern uint8_t g_0075C7A4[];
extern uint8_t g_0075C7A8[];
extern uint8_t g_0075C7AC[];
extern uint8_t g_0075C7B0[];
extern uint8_t g_0075C7B4[];
extern uint8_t g_0075C7B8[];
extern uint8_t g_0075C7BC[];
extern uint8_t g_0075C7C0[];
extern uint8_t g_0075C7E4[];
extern uint8_t g_0075C7E8[];
extern uint8_t g_0075C7EC[];
extern uint8_t g_MousePromptsActive_0075C8E4[];
extern uint8_t g_0075C90C[];
extern uint8_t g_0075C91C[];
extern uint8_t g_MenuCursorX_0075C920[];
extern uint8_t g_MenuCursorY_0075C924[];
extern uint8_t g_MenuCursorWidth_0075C928[];
extern uint8_t g_MenuCursorHeight_0075C92C[];
extern uint8_t g_MessageBoxBackEnabled_0075C958[];
extern uint8_t g_0075C980[];
extern uint8_t g_NumSfxVolumeSteps_0075C984[];
extern uint8_t g_NumMusicVolumeSteps_0075C988[];
extern uint8_t g_0075C98C[];
extern uint8_t g_0075C9AC[];
extern uint8_t g_0075C9B0[];
extern uint8_t g_ScreenWidth_0075C9B4[];
extern uint8_t g_ScreenHeight_0075C9B8[];
extern uint8_t g_0075C9C0[];
extern uint8_t g_0075C9C4[];
extern uint8_t g_0075C9D4[];
extern uint8_t g_0075C9FC[];
extern uint8_t g_ReturnToFrontend_0075CA10[];
extern uint8_t g_TextStyleTop_0075F0EC[];
extern uint8_t g_GlobalText_0075FC9C[];
extern uint8_t g_GlobalData_007604AC[];
extern uint8_t g_SaveProfile_007604B0[];
extern uint8_t g_GameApp_0079E700[];
}
// @abi 0x005B8B20 eax()
// @abi 0x005CBF20 eax(s0,s1)
// @abi 0x0042E162 eax()
// @abi 0x0041E6DE eax(ecx,s0,s1)
// @abi 0x004B0510 eax(s0)
// @abi 0x004C5C90 void(ecx)
// @abi 0x004C5CD0 void(ecx,s0:b)
// @abi 0x00606B80 void(s0,s1,s2,s3)
// @abi 0x00605C90 al(s0,s1,s2)
// @abi 0x0053DF50 void()
// @abi 0x0053DFA0 void(s0:b)
// @abi 0x0053E020 void()
// @abi 0x0053EC00 void()
// @abi 0x005E2720 void()
// @abi 0x0054C9D0 void()
// @abi 0x0042E95E void()
// @abi 0x004E1150 void()
// @abi 0x00547650 void()
// @abi 0x005B7FC0 void(s0)
// @abi 0x0053E250 void()
// @abi 0x0053E360 void(s0)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x005476B0 void(s0)
// @abi 0x0056A3C0 void()
// @abi 0x0056BFF0 void(ecx,s0)
// @abi 0x005472D0 void(s0,s1)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x00547710 void(s0,s1,s2,s3:b)
// @abi 0x00547780 void(s0,s1,s2,s3,s4,s5,s6:b)
// @abi 0x00547810 void(s0,s1,s2,s3,s4,s5,s6:b)
// @abi 0x00563A10 eax(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00563AF0 void(ecx)
// @abi 0x005648F0 eax(ecx,s0:b,s1)
// @abi 0x005642C0 void(ecx,s0,s1)
// @abi 0x00554E45 eax(eax)
// @abi 0x00553100 eax(ecx)
// @abi 0x005519E0 void(ecx)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00557260 void(s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x0055C040 eax(ecx)
// @abi 0x0055BF50 eax()
// @abi 0x0055BF80 eax()
// @abi 0x0055BFD0 eax()
// @abi 0x0055C000 st0()
// @abi 0x0055C030 st0()
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)

// @fn 0x0053D570 void(ecx)
extern "C" void EyeLayerInset_SetFirstFrame_0053D570(EyeLayerInset* self)
{
    self->u0 = 0.0f;
    self->v0 = 0.0f;
    self->u1 = 1.0f;
    self->v1 = AT(float, g_00659424, 0);
}

// @fn 0x0053D680 void()
extern "C" void CreateFrontendCamera_0053D680()
{
    uint8_t* v1 = AT(uint8_t*, g_GameApp_0079E700, 0);
    AT(word_t, g_FrontendCamera_0075B6F0, 0) = Camera_t_CreateWithFrame_005B8B20();
}

// @fn 0x0053DEC0 void(s0)
extern "C" void SetFrontendMode_0053DEC0(word_t a1)
{
    AT(word_t, g_FrontendMode_0075B7AC, 0) = a1;
}

// @fn 0x0053DF00 eax(s0)
extern "C" word_t LoadTexDictionary_0053DF00(word_t a1)
{
    return TextureDictionary_t_Load_005CBF20(a1, 0);
}

// @fn 0x0053E160 eax(s0,s1)
extern "C" word_t LoadingScreen_Draw_0053E160(word_t a1, word_t a2)
{
    uint8_t* v1 = LoadingBar_t_GetInstance_0042E162();
    return LoadingBar_t_DrawLoadingScreen_0041E6DE(v1, a1, a2);
}

// @fn 0x0053E1C0 void()
extern "C" void Sub_0053E1C0()
{
    AT(word_t, g_PedWithFlag10_0075B784, 0) = 0;
    AT(word_t, g_0075B788, 0) = 0;
    AT(word_t, g_0075B78C, 0) = 0;
    AT(word_t, g_0075B790, 0) = 0;
}

// @fn 0x0053E2C0 eax(s0)
extern "C" word_t SetCurrentLevel_0053E2C0(word_t a1)
{
    AT(word_t, g_StartLevel_0075A95C, 0) = a1;
    return SetCurrentLevelName_004B0510(a1);
}

// @fn 0x0053E300 void()
extern "C" void LeaveFrontend_0053E300()
{
    AT(word_t, g_Unknown_0075B6FC, 0) = 1;
    cMusicManager_StopAll_004C5C90(g_MusicManager_006FC1B8);
    cMusicManager_SetMode_004C5CD0(g_MusicManager_006FC1B8, (uint8_t)0);
    CColourRamp_t_PushRamp_00606B80(0, (word_t)g_00659780, 1, 0.0f);
    CColourRamp_t_SetRamp_00605C90(0, 0, 0.0f);
    AT(word_t, g_InputEnabled_006B17C4, 0) = 1;
}

// @fn 0x0053F5A0 void(s0:b)
extern "C" void Sub_0053F5A0(uint8_t a1)
{
    AT(uint8_t, g_Unknown_0075B707, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x0053F5B0 void(s0,s1,s2,s3)
extern "C" void Sub_0053F5B0(uint8_t* a1, uint8_t* a2, uint8_t* a3, uint8_t* a4)
{
    AT(float, a1, 0x0) = AT(float, g_006A328C, 0);
    AT(float, a3, 0x0) = AT(float, g_006A378C, 0);
    AT(float, a2, 0x0) = AT(float, g_0075B75C, 0);
    AT(float, a4, 0x0) = AT(float, g_0075B760, 0);
}

// @fn 0x0053FCE0 void()
extern "C" void Frontend_Shutdown_0053FCE0()
{
    UnloadGlobalPictures_0053DF50();
    UnloadGuiPictures_0053DFA0((uint8_t)0);
    UnloadIngamePictures_0053E020();
    FreeFonts_0053EC00();
    CGlass_t_DeletePanes_005E2720();
    Map_Shutdown_0054C9D0();
    CDecals_t_Shutdown_0042E95E();
    NullStub_004E1150();
    Sub_00547650();
    Camera_t_Destroy_005B7FC0(AT(word_t, g_FrontendCamera_0075B6F0, 0));
}

// @fn 0x00541E60 void()
extern "C" void ReturnToFrontend_00541E60()
{
    AT(word_t, g_BlackScreenPending_0075B150, 0) = 1;
    QueueFrontendCallback1_0053E360((word_t)&EnterFrontend_0053E250);
}

// @fn 0x00547120 void(ecx,s0:b)
extern "C" void Item_SetByte64_00547120(neo_Item* self, uint8_t a1)
{
    *(uint8_t*)&self->selected = (uint8_t)((uint8_t)a1);
}

// @fn 0x00547130 void()
extern "C" void Sub_00547130()
{
    AT(word_t, g_0075C980, 0) = 0;
    AT(word_t, g_NumSfxVolumeSteps_0075C984, 0) = 16;
    AT(word_t, g_NumMusicVolumeSteps_0075C988, 0) = 16;
    AT(word_t, g_0075C98C, 0) = 16;
}

// @fn 0x00547150 void()
extern "C" void Sub_00547150()
{
    AT(word_t, g_0075C9AC, 0) = 0;
    AT(word_t, g_0075C9B0, 0) = 0;
    AT(word_t, g_ScreenWidth_0075C9B4, 0) = 20;
    AT(word_t, g_ScreenHeight_0075C9B8, 0) = 20;
}

// @fn 0x00547170 void()
extern "C" void Sub_00547170()
{
    AT(word_t, g_0075C750, 0) = 0;
    AT(word_t, g_0075C754, 0) = -1;
    AT(word_t, g_Blink_0075C75C, 0) = 0;
    AT(word_t, g_0075C760, 0) = 0;
    AT(word_t, g_Unknown_0075C764, 0) = 0;
    AT(word_t, g_0075C768, 0) = 0;
    AT(word_t, g_0075C76C, 0) = 17;
    AT(word_t, g_0075C770, 0) = 18;
    AT(word_t, g_0075C774, 0) = 19;
    AT(word_t, g_0075C778, 0) = 20;
    AT(word_t, g_0075C77C, 0) = 27;
    AT(word_t, g_0075C780, 0) = 28;
    AT(word_t, g_0075C784, 0) = 2;
    AT(word_t, g_0075C788, 0) = 21;
    AT(word_t, g_0075C78C, 0) = 22;
    AT(word_t, g_0075C790, 0) = 38;
    AT(word_t, g_0075C794, 0) = 24;
    AT(word_t, g_0075C798, 0) = 7;
    AT(word_t, g_0075C79C, 0) = 8;
    AT(word_t, g_0075C7A0, 0) = 3;
    AT(word_t, g_0075C7A4, 0) = 0;
    AT(word_t, g_0075C7A8, 0) = 5;
    AT(word_t, g_0075C7AC, 0) = 43;
    AT(word_t, g_0075C7B0, 0) = 44;
    AT(word_t, g_0075C7B4, 0) = 39;
    AT(word_t, g_0075C7B8, 0) = 40;
    AT(word_t, g_0075C7BC, 0) = 41;
    AT(word_t, g_0075C7C0, 0) = 42;
}

// @fn 0x00547270 void()
extern "C" void Sub_00547270()
{
    float v1 = AT(float, g_00663E40, 0);
    AT(word_t, g_0075C7E4, 0) = 1;
    AT(float, g_0075C7EC, 0) = v1;
    AT(word_t, g_0075C7E8, 0) = 21;
}

// @fn 0x005478A0 void()
extern "C" void MessageBox_DisableBack_005478A0()
{
    AT(word_t, g_MessageBoxBackEnabled_0075C958, 0) = 0;
}

// @fn 0x00547C70 void()
extern "C" void Sub_00547C70()
{
    AT(word_t, g_0075C9C0, 0) = 1;
}

// @fn 0x00547C80 void()
extern "C" void DrawBlackScreen_00547C80()
{
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, 255, 0, (uint8_t)0, 0, 0);
}

// @fn 0x00547E00 eax()
extern "C" word_t Sub_00547E00()
{
    return AT(word_t, g_ReturnToFrontend_0075CA10, 0);
}

// @fn 0x00547E10 eax()
extern "C" word_t Sub_00547E10()
{
    return AT(word_t, g_MousePromptsActive_0075C8E4, 0);
}

// @fn 0x00547E20 eax()
extern "C" word_t Sub_00547E20()
{
    return AT(word_t, g_0075C91C, 0);
}

// @fn 0x00547E30 eax()
extern "C" word_t Sub_00547E30()
{
    return AT(word_t, g_0075C90C, 0);
}

// @fn 0x00547ED0 void()
extern "C" void DrawMenuCursor_00547ED0()
{
    CIm_t_DrawSprite_0042041B(AT(float, g_MenuCursorX_0075C920, 0), AT(float, g_MenuCursorY_0075C924, 0), AT(float, g_MenuCursorWidth_0075C928, 0), AT(float, g_MenuCursorHeight_0075C92C, 0), 255, 255, 255, 255, AT(word_t, g_CursorTexture_0075BF0C, 0), (uint8_t)1, 0, 0);
}

// @fn 0x00548540 void()
extern "C" void StartNewGame_00548540()
{
    SetMenuState_005476B0(-1);
    AT(word_t, g_0075C9D4, 0) = 0;
    ResetLevelRecords_0056A3C0();
    CMhGlobalData_ResetProfile_0056BFF0(g_GlobalData_007604AC, 0);
    AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xA0) = 0;
    AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0x9C) = 0;
    AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xA4) = -1;
    StartLevelFromMenu_005472D0(0, 0);
    AT(word_t, g_0075C9FC, 0) = 0;
    AT(word_t, g_0075C9C4, 0) = 1;
}

// @fn 0x00548690 void(s0,s1,s2)
extern "C" void MessageBox_OpenOk_00548690(word_t a1, word_t a2, word_t a3)
{
    MessageBox_Open1_00547710(a1, a2, CText_GetText_0056B730(g_GlobalText_0075FC9C, (word_t)g_00663EA4, 0), (uint8_t)a3);
}

// @fn 0x005491F0 void(s0,s1,s2,s3,s4,s5)
extern "C" void MessageBox_Ask2_005491F0(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    MessageBox_Open2_00547780(a1, 0, a2, a3, a4, a5, (uint8_t)a6);
}

// @fn 0x00549220 void(s0,s1,s2,s3,s4,s5)
extern "C" void MessageBox_Ask3_00549220(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    MessageBox_Open3_00547810(a1, 0, a2, a3, a4, a5, (uint8_t)a6);
}

// @fn 0x0054FE50 eax(ecx)
extern "C" void* TvGlitch_t_Ctor_0054FE50(TvGlitch_t* self)
{
    self->currentY = 0.0f;
    self->animator = nullptr;
    self->height = 0.0f;
    self->maxOnTime = 0.0f;
    self->maxOffTime = 0.0f;
    self->timer = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    self->probability = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    self->minY = 0.0f;
    self->maxY = 0.0f;
    return self;
}

// @fn 0x0054FE80 void(ecx,s0,s1)
extern "C" void TexAnimator_SetRangeY_0054FE80(TexAnimator* self, float a1, float a2)
{
    self->y0 = a1;
    self->y1 = a2;
}

// @fn 0x0054FEA0 void(ecx,s0)
extern "C" void TvGlitch_t_SetHeight_0054FEA0(TvGlitch_t* self, float a1)
{
    self->height = a1;
}

// @fn 0x0054FEB0 void(ecx,s0)
extern "C" void TvGlitch_t_SetMaxOnTime_0054FEB0(TvGlitch_t* self, float a1)
{
    self->maxOnTime = a1;
}

// @fn 0x0054FEC0 void(ecx,s0)
extern "C" void TvGlitch_t_SetMaxOffTime_0054FEC0(TvGlitch_t* self, float a1)
{
    self->maxOffTime = a1;
}

// @fn 0x0054FED0 void(ecx,s0)
extern "C" void TvGlitch_t_SetProbability_0054FED0(TvGlitch_t* self, float a1)
{
    self->probability = a1;
}

// @fn 0x00550220 eax(ecx)
extern "C" void* TvLayerInset_Ctor_00550220(TvLayerInset* self)
{
    AT(uint8_t*, self, 0x0) = vt_TvLayerInset_0066449C;
    self->picture = nullptr;
    self->u0 = 0.0f;
    self->v0 = 0.0f;
    self->u1 = 0.0f;
    self->v1 = 0.0f;
    *(uint8_t*)&self->flashVisible1 = (uint8_t)0;
    self->flashTimer1 = 0.0f;
    *(uint8_t*)&self->flashVisible2 = (uint8_t)0;
    self->flashTimer2 = 0.0f;
    self->flashPictureCount = 0;
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    AT(word_t, self, 0x4C) = 0;
    AT(word_t, self, 0x50) = 0;
    return self;
}

// @fn 0x00550540 eax(ecx)
extern "C" void* ConfirmNewGamePage_Ctor_00550540(ConfirmNewGamePage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_ConfirmNewGamePage_006644BC;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x27C));
    self->hasProgress = 0;
    self->pageType = 3;
    return self;
}

// @fn 0x00550570 void(ecx,s0)
extern "C" void Page_SetManager_00550570(neo_Page* self, word_t a1)
{
    self->manager = (void*)(a1);
}

// @fn 0x00550580 al(ecx,s0)
extern "C" uint8_t Page_StartTransition_00550580(neo_Page* self, word_t a1)
{
    self->transition = a1;
    return 0;
}

// @fn 0x00550590 void(ecx)
extern "C" void ConfirmNewGamePage_Dtor_00550590(ConfirmNewGamePage* self)
{
    self->vtable = (void**)vt_ConfirmNewGamePage_006644BC;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x27C));
    Page_Dtor_00563AF0(self);
}

// @fn 0x005505B0 void(ecx,s0,s1)
extern "C" void ConfirmNewGamePage_OnEnter_005505B0(ConfirmNewGamePage* self, word_t a1, word_t a2)
{
    Page_Activate_005648F0(self, (uint8_t)a1, a2);
    Page_SetSelection_005642C0(self, 2, 0);
}

// @fn 0x00551600 void(ecx)
extern "C" void LayeredPage_ClearTransition_00551600(LayeredPage* self)
{
    self->transitionAnim = nullptr;
    self->transitionTime = 0.0f;
}

// @fn 0x00551840 eax(ecx)
extern "C" word_t LayeredPage_IsIdle_00551840(LayeredPage* self)
{
    return ((word_t)self->transition) == 0;
}

// @fn 0x0042B033 eax()
extern "C" word_t PageEffectSettings_t_GetInstance_0042B033()
{
    return PageEffectSettings_t_StaticInit_00554E45(1);
}

// @fn 0x00554E70 eax(ecx)
extern "C" void* StartPageMH_Ctor_00554E70(StartPageMH* self)
{
    LayeredPage_Ctor_00553100(self);
    self->vtable = (void**)vt_StartPageMH_006647EC;
    return self;
}

// @fn 0x00554E90 void(ecx)
extern "C" void StartPageMH_Dtor_00554E90(StartPageMH* self)
{
    self->vtable = (void**)vt_StartPageMH_006647EC;
    LayeredPage_Dtor_005519E0(self);
}

// @fn 0x00554F30 eax(ecx)
extern "C" void* TexAnimator_Ctor_00554F30(TexAnimator* self)
{
    self->frameSize = 0.0f;
    self->time = 0.0f;
    self->vtable = (void**)vt_TexAnimator_0066483C;
    self->texture = nullptr;
    self->frameCount = 0;
    self->fps = 0;
    self->direction = 2;
    self->tilesX = 1;
    self->tilesY = 1;
    *(uint8_t*)&self->enabled = (uint8_t)0;
    return self;
}

// @fn 0x00554F70 void(ecx,s0,s1)
extern "C" void TexAnimator_SetRangeX_00554F70(TexAnimator* self, float a1, float a2)
{
    self->x0 = a1;
    self->x1 = a2;
}

// @fn 0x00554FC0 void(ecx,s0)
extern "C" void TexAnimator_SetDirection_00554FC0(TexAnimator* self, word_t a1)
{
    self->direction = a1;
}

// @fn 0x00554FD0 void(ecx,s0:b)
extern "C" void TexAnimator_SetEnabled_00554FD0(TexAnimator* self, uint8_t a1)
{
    *(uint8_t*)&self->enabled = (uint8_t)((uint8_t)a1);
}

// @fn 0x00554FE0 void(ecx,s0,s1)
extern "C" void TexAnimator_SetTiling_00554FE0(TexAnimator* self, word_t a1, word_t a2)
{
    self->tilesX = a1;
    self->tilesY = a2;
}

// @fn 0x005562F0 eax(ecx)
extern "C" void* BackgroundAnim_t_Ctor_005562F0(BackgroundAnim_t* self)
{
    String_t_String_t_005FDE50(self, (word_t)g_EmptyString_0063B731);
    self->frameCount = 0;
    self->currentFrame = 0;
    self->frameStartTime = 0;
    self->looped = 1;
    return self;
}

// @fn 0x00556370 eax(ecx)
extern "C" void* BackgroundAnimManager_t_Ctor_00556370(BackgroundAnimManager_t* self)
{
    AT(word_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    self->count = 0;
    return self;
}

// @fn 0x00556C50 eax(ecx)
extern "C" void* ConfirmIngameQuitPage_Ctor_00556C50(neo_ConfirmIngameQuitPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_neo_ConfirmIngameQuitPage_0066490C;
    self->pageType = 3;
    return self;
}

// @fn 0x005572C0 eax(ecx,s0)
extern "C" void* ControllerPage_Ctor_005572C0(neo_ControllerPage* self, word_t a1)
{
    LayeredPage_Ctor_00553100(self);
    self->vtable = (void**)vt_neo_ControllerPage_006649AC;
    self->currentKeysCount = 0;
    self->currentKeysFirst = nullptr;
    AT(word_t, self, 0x2E8) = 0;
    self->currentKeysCursor = nullptr;
    self->alternateKeysCount = 0;
    self->alternateKeysFirst = nullptr;
    AT(word_t, self, 0x2F8) = 0;
    self->alternateKeysCursor = nullptr;
    *(uint8_t*)&self->pictureDirty = (uint8_t)0;
    self->controllerPicture = nullptr;
    self->layered = a1;
    AT(word_t, self, 0x308) = -1;
    return self;
}

// @fn 0x00557330 void(ecx)
extern "C" void ControllerPage_Dtor_00557330(neo_ControllerPage* self)
{
    self->vtable = (void**)vt_neo_ControllerPage_006649AC;
    ControllerPage_DeleteList_00557260(((uint8_t*)self + 0x2E0));
    ControllerPage_DeleteList_00557260(((uint8_t*)self + 0x2F0));
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x2F0));
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x2E0));
    LayeredPage_Dtor_005519E0(self);
}

// @fn 0x00558600 eax(ecx)
extern "C" void* FlexText_Ctor_00558600(neo_FlexText* self)
{
    Item_Ctor_0055C040(self);
    self->type = 1;
    self->vtable = (void**)vt_neo_FlexText_00664AA0;
    self->boxWidth = 0.0f;
    self->boxHeight = 0.0f;
    self->partCount = 0;
    self->horizontalAlign = (int32_t)(TextStyle_t_GetHorizontalAlign_0055BF50());
    self->verticalAlign = (int32_t)(TextStyle_t_GetVerticalAlign_0055BF80());
    self->textEffect = (int32_t)(TextStyle_t_GetTextEffect_0055BFD0());
    self->intraParagraphHeight = TextStyle_t_GetIntraParagraphHeight_0055C000();
    self->extraParagraphHeight = TextStyle_t_GetExtraParagraphHeight_0055C030();
    self->type = 12;
    return self;
}

// @fn 0x00558D50 void(ecx,s0,s1,s2)
extern "C" void FlexText_DrawWord_00558D50(neo_FlexText* self, word_t a1, float a2, float a3)
{
    PrintText_00544180(a1, a2, a3, self->scaleX, self->scaleY, 0.0f, ((word_t)self->font), (uint8_t)1);
}

// @fn 0x0055ADC0 eax(ecx)
extern "C" void* IngameMainPage_Ctor_0055ADC0(neo_IngameMainPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_neo_IngameMainPage_00664E74;
    self->resumeRequested = 0;
    return self;
}

// @fn 0x0055BD20 void()
extern "C" void TextStyle_t_Pop_0055BD20()
{
    AT(word_t, g_TextStyleTop_0075F0EC, 0) = (AT(word_t, g_TextStyleTop_0075F0EC, 0) - 1);
}
