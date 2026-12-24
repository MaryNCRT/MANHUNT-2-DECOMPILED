// The frontend's start: the settings file, the fonts, pictures and init scripts, the starting
// values of the frontend's globals, and the function that draws the whole HUD each frame.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/ScreenInfo_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WeaponSlotColours_t.h"

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

enum {
    kNumLevelNames = 128,
    kNumRepeatButtons = 6,
    kNumArtFilters = 5,
    kNumDebugLines = 26,
    kNumTimings = 3,
    kNumTimers = 6,
    kFrontendInGame = 2,
};

extern "C" {
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
// @abi 0x0042942B void(s0,s1,s2,s3,s4,s5,s6)
void Print8__0042942B(const char* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font);
// @abi 0x0042E162 eax()
LoadingBar_t* LoadingBar_t_GetInstance_0042E162();
// @abi 0x0042EC26 eax()
int32_t GetScreenWidth_0042EC26();
// @abi 0x004B0510 eax(s0)
const char* SetCurrentLevelName_004B0510(int32_t level);
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x00526F30 al(s0,s1:b,s2:b,s3:b)
bool Collectable_SetCategoryColour_00526F30(const char* name, uint8_t r, uint8_t g, uint8_t b);
// @abi 0x0053D600 eax()
uint32_t Pad_WasPressed80_0053D600();
// @abi 0x0053DE20 void()
void TapeCounter_Randomise_0053DE20();
// @abi 0x0053DEE0 eax()
int32_t Sub_0053DEE0();
// @abi 0x0053DF20 eax()
int32_t LoadGlobalPictures_0053DF20();
// @abi 0x0053DF70 eax()
int32_t LoadGuiPictures_0053DF70();
// @abi 0x0053DFF0 eax()
int32_t LoadIngamePictures_0053DFF0();
// @abi 0x0053E250 void()
void EnterFrontend_0053E250();
// @abi 0x0053E3C0 void()
void DrawPendingOverlayRect_0053E3C0();
// @abi 0x0053E540 al(s0,s1,s2,s3,s4)
bool SetFrontendColourByName_0053E540(const char* name, int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x0053E5C0 void()
void InitFrontendPalette_0053E5C0();
// @abi 0x0053E9D0 eax(s0)
int32_t LoadFonts_0053E9D0(const char* path);
// @abi 0x0053F220 void()
void PlayerConfig_ReadScript_0053F220();
// @abi 0x0053F230 void()
void ExecutionData_OnToken_0053F230();
// @abi 0x0053F270 void()
void ExecutionDecal_OnToken_0053F270();
// @abi 0x0053F310 void()
void TextScript_SkipToken_0053F310();
// @abi 0x0053F3B0 void(s0,s1,s2,s3)
void SetTextColourIndices_0053F3B0(int32_t corner0, int32_t corner1, int32_t corner2, int32_t corner3);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
// @abi 0x0053F7A0 void()
void DrawCrosshair_0053F7A0();
// @abi 0x0053FAA0 void()
void ShowLegalScreen_0053FAA0();
// @abi 0x00541850 void(s0)
void Frontend_UpdateTimers_00541850(uint32_t time);
// @abi 0x00541DC0 void()
void OpenStartPage_00541DC0();
// @abi 0x00541EE0 void()
void MenuRepeat_Update_00541EE0();
// @abi 0x00541F90 eax(s0,s1)
int32_t TextScript_Parse_00541F90(const char* path, void* parse);
// @abi 0x00543240 void()
void DrawMouseCursor_00543240();
// @abi 0x005435D0 void()
void MeleeDecal_OnToken_005435D0();
// @abi 0x00544460 void()
void DrawCountdownTimer_00544460();
// @abi 0x00544780 void()
void DrawBodyCount_00544780();
// @abi 0x005449E0 void(s0,s1,s2,s3,s4,s5,s6,s7)
void DrawTextWindow_005449E0(float x, float y, float width, float height, float scaleX, float scaleY, int32_t font,
                             float marginTop);
// @abi 0x00545070 void()
void DebugLines_Draw_00545070();
// @abi 0x00547F90 void()
void Menu_Init_00547F90();
// @abi 0x0054BCF0 void()
void MessageScreen_Update_0054BCF0();
// @abi 0x0054C430 void()
void Inventory_Update_0054C430();
// @abi 0x0054C860 al(s0,s1,s2,s3)
bool Map_SetColourByName_0054C860(const char* name, int32_t r, int32_t g, int32_t b);
// @abi 0x0054C8E0 al(s0,s1)
bool Map_SetBlipSize_0054C8E0(const char* name, float size);
// @abi 0x005553A0 void(ecx,s0,s1:b,s2:b,s3:b,s4:b)
void WeaponSlotColours_t_SetColour_005553A0(WeaponSlotColours_t* self, int32_t slot, uint8_t r, uint8_t g, uint8_t b,
                                            uint8_t a);
// @abi 0x005566B0 al(s0,s1,s2,s3,s4)
bool SetHealthBarColour_005566B0(const char* name, int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x00559870 void()
void HudLayout_OnToken_00559870();
// @abi 0x00559B00 void()
void InvStatusLayout_t_OnToken_00559B00();
// @abi 0x00559CE0 void(ecx,s0)
void HudManager_t_Render_00559CE0(HudManager_t* self, int32_t drawItems);
// @abi 0x0055A550 void()
void WeaponSwapperLayout_t_OnToken_0055A550();
// @abi 0x00561360 void(ecx,s0:b,s1:b,s2:b)
void LoadingBar_t_SetBackgroundColour_00561360(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3);
// @abi 0x00561380 void(ecx,s0:b,s1:b,s2:b)
void LoadingBar_t_SetForegroundColour_00561380(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3);
// @abi 0x005613A0 void(ecx,s0:b,s1:b,s2:b)
void LoadingBar_t_SetLoadingTextColour_005613A0(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3);
// @abi 0x005613C0 void(ecx,s0:b,s1:b,s2:b)
void LoadingBar_t_SetLevelNameColour_005613C0(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3);
// @abi 0x00562680 void(ecx,s0:b)
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00563860 void(ecx)
void MenuManager_t_UpdateAndRender_00563860(MenuManager_t* self);
// @abi 0x00567900 void(ecx,s0)
void ScreenInfo_t_Init_00567900(ScreenInfo_t* self, void* target);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00589B80 eax(ecx,s0,s1,s2,s3,s4)
int32_t CTextOverlay_SetPositionAndSize_00589B80(CTextOverlay* self, float x, float y, float width, float height,
                                                 int32_t a5);
// @abi 0x0058A260 eax(ecx)
int32_t CTextOverlay_InitDefaults_0058A260(CTextOverlay* self);
// @abi 0x00592540 void(ecx)
void FreeAim_t_Init_00592540(FreeAim_t* self);
// @abi 0x00594D60 eax()
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
// @abi 0x005B7840 eax()
word_t GetScreenHeight_005B7840();
// @abi 0x00605C90 al(s0,s1,s2)
bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime);
// @abi 0x00605DD0 al(s0,s1)
bool CColourRamp_t_SetDefaultRamp_00605DD0(const char* textureName, int32_t slice);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t a1, word_t a2);
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609AE0 void(s0)
void CIm_t_BeginQuads2D_00609AE0(void* texture);
// @abi 0x0060ACD0 eax(s0,s1,s2,s3,s4,s5,s6,s7)
int32_t CIm_t_AddSprite_0060ACD0(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                                 int32_t alpha);
// @abi 0x0060AF80 void(s0,s1,s2,s3,s4,s5,s6,s7,s8)
void CIm_t_DrawLine2D_0060AF80(float x1, float y1, float x2, float y2, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, int32_t keepOffscreenTest);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);

extern const char* g_ScriptCursor_0075B0E0;
extern char g_ScriptToken_0075A448[];
extern char g_TextScratch_00759840[];
extern LevelName g_LevelNames_006EBF90[kNumLevelNames];
extern GameApp* g_GameApp_0079E700;
extern int32_t g_AppState_006EC990;

// What the settings file sets
extern int32_t g_StartLevel_0075A95C;  // negative: none
extern int32_t g_StartLanguage_0075A994;
extern int32_t g_InputModes_0075B568[2];  // player input mode for each control type
extern int32_t g_ControlType_0075B570;
extern int32_t g_InvertLook_0075B574;
extern int32_t g_InvertAim_0075B578;
extern int32_t g_FxMode_0075A444;
extern int32_t g_MiniMapEnabled_0075D038;
extern int32_t g_FullscreenMapEnabled_0075D03C;
extern int32_t g_PlayerNoiseRed_0075D024;
extern int32_t g_PlayerNoiseGreen_0075D028;
extern int32_t g_PlayerNoiseBlue_0075D02C;
extern int32_t g_PlayerNoiseStartAlpha_0075D030;
extern float g_MaxNoiseRadius_006A5688;  // also the visible area of the small map
extern int32_t g_SkipMenu_0075B564;
extern int32_t g_ButtonFix_0075AE2C;     // setting PS2_PC_BUTTON_FIX
extern int32_t g_HideFrontend_0075B62C;  // setting DISABLE: nothing of the frontend is drawn
extern int32_t g_UseMemoryCard_0076B334;
extern float g_ExecutionHpRewardMelee_006D0B18[6];
extern float g_ExecutionHpRewardEnv_006D0B30;
extern float g_ExecutionHpRewardJump_006D0B3C;
extern float g_MinHeightAbovePed_006D0B40;  // for jump executions
extern float g_MaxHeightAbovePed_006D0B44;
extern float g_JumpExecutionDistance_006D0B48;
extern float g_JumpExecutionAngle_006D0B4C;    // degrees
extern float g_HealthBarFlashPeriod_006A5DEC;  // seconds
extern float g_HealthBarFlashPart_006A5DF0;    // part of the period that shows the alert colours
extern WeaponSlotColours_t g_WeaponSlotColours_0075B57C;

// The files read at the start
extern String_t g_FontFileName_00759534;
extern String_t g_SettingsFileName_00759544;
extern String_t g_MeleeDecalFileName_0075954C;
extern String_t g_ExecutionDecalFileName_0075956C;
extern String_t g_MeleeFileName_007595B4;
extern String_t g_StatusFileName_007595EC;
extern String_t g_HudFileName_00759624;
extern String_t g_ExecutionDataFileName_00759684;
extern String_t g_SwapFileName_0075977C;

extern Camera_t* g_FrontendCamera_0075B6F0;
extern ScreenInfo_t g_ScreenInfo_0075A928;
extern CTextOverlay g_SystemOverlay_006C6BB8;  // controller, disc and save messages
extern FreeAim_t g_FreeAim_0076DE50;
extern void* g_PedWithFlag10_0075B784;
extern uint32_t g_LastTimer50_0075A964[kNumTimers];  // when each of the frontend's timers last fired
extern int32_t g_MenuFrames_00789450;
extern bool g_Unknown_006EC996;
extern uint8_t g_Unknown_0075B707;
extern int32_t g_Unknown_0075B6F4;
extern int32_t g_Unknown_0075B878;

extern float g_ConfigArtFilterRadius_0075B184[kNumArtFilters];
extern int32_t g_ConfigArtFilterRed_0075B198[kNumArtFilters];
extern int32_t g_ConfigArtFilterGreen_0075B1AC[kNumArtFilters];
extern int32_t g_ConfigArtFilterBlue_0075B1C0[kNumArtFilters];
extern float g_LiveArtFilterRadius_0075B1D4[kNumArtFilters];
extern int32_t g_LiveArtFilterRed_0075B1E8[kNumArtFilters];
extern int32_t g_LiveArtFilterGreen_0075B1FC[kNumArtFilters];
extern int32_t g_LiveArtFilterBlue_0075B210[kNumArtFilters];

extern int32_t g_RepeatDelay_0075B590[kNumRepeatButtons];  // left, right, up, down, accept, back
extern int32_t g_RepeatTimer_0075B5A8[kNumRepeatButtons];
extern int32_t g_DebugLineUsed_0075B38C[kNumDebugLines];
extern char* g_DebugLineText_0075B4C4[kNumDebugLines];
extern float g_Unknown_0075B53C[kNumTimings];
extern float g_TimingsMs_0075B548[kNumTimings];

extern int32_t g_NumShadowCameras_0075B338;
extern int32_t g_InLevel_0075B6F8;  // (?) set when a level is entered, cleared by the start page; gates the crosshair
extern void* g_ScopeTexture_0075BF14;
extern void* g_ScopeTexture2_0075BF18;
extern void* g_Callback1_0075B140;
extern void* g_Callback2_0075B14C;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern int32_t g_Unknown_007064CC;

extern int32_t g_HudEnabled_0075B0EC;  // nothing of the HUD and menus is drawn while it is 0
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set (?)
extern int32_t g_ShowScreenGuides_0075B108;  // centre lines, edges and the 17 pixel frame
extern int32_t g_TimersVisible_0075B10C;  // the countdown and the body count are drawn only when it is set
extern int32_t g_CrosshairVisible_0075B110;
extern int32_t g_CrosshairLockDisabled_0075B114;  // set by the player's post process (?)
extern float g_CrosshairX_0075B11C;  // 0 to 1
extern float g_CrosshairY_0075B120;
extern float g_CrosshairDepth_0075B124;
extern int32_t g_TextWindowShown_0075B128;
extern int32_t g_Callback1Pending_0075B138;
extern int32_t g_Callback1Level_0075B13C;
extern int32_t g_Callback2Pending_0075B144;
extern int32_t g_Callback2Level_0075B148;
extern int32_t g_BlackScreenPending_0075B150;
extern int32_t g_AaFilterEnabled_0075B160;
extern float g_AaFilterRadius_0075B164;
extern int32_t g_NightVisionFilterEnabled_0075B168;
extern int32_t g_NightVisionRed_0075B170;
extern int32_t g_NightVisionGreen_0075B174;
extern int32_t g_NightVisionBlue_0075B178;
extern int32_t g_ArtFilterEnabled_0075B17C;
extern float g_ArtFilterRadius_0075B224;
extern int32_t g_ArtFilterRed_0075B228;
extern int32_t g_ArtFilterGreen_0075B22C;
extern int32_t g_ArtFilterBlue_0075B230;
extern int32_t g_FilterRed_0075B248;
extern int32_t g_FilterGreen_0075B24C;
extern int32_t g_FilterBlue_0075B250;
extern int32_t g_DrugFilterEnabled_0075B258;
extern int32_t g_Hit1FilterEnabled_0075B268;
extern int32_t g_Hit2FilterEnabled_0075B28C;
extern int32_t g_Hit3FilterEnabled_0075B2BC;
extern float g_OverlayX_0075B2C8;
extern float g_OverlayY_0075B2CC;
extern float g_OverlayWidth_0075B2D0;
extern float g_OverlayHeight_0075B2D4;
extern int32_t g_OverlayPending_0075B2D8;
extern int32_t g_OverlayRed_0075B2DC;
extern int32_t g_OverlayGreen_0075B2E0;
extern int32_t g_OverlayBlue_0075B2E4;
extern int32_t g_OverlayAlpha_0075B2E8;
extern int32_t g_ShowCentreLine_0075B2F4;  // 1: horizontal, 2: vertical
extern int32_t g_HideTimings_0075B2FC;
extern int32_t g_ShowMemory_0075B300;
extern int32_t g_ShowShadowCameras_0075B334;
extern int32_t g_ScopeOverlayShown_0075B348;
extern int32_t g_HealthBarFlash_0075B354;  // (?) request, cleared when the health bar sees it
extern int32_t g_DebugLinesHidden_0075B384;
extern int32_t g_DebugLinesShown_0075B388;
extern int32_t g_ShowTimings_0075B52C;
extern int32_t g_ScopeOverlayType_0075B558;
extern int32_t g_AcceptArmed_0075B620;  // set once accept has been seen up
extern int32_t g_TextDrawingOff_0075B630;
extern int32_t g_InlineCommandsDraw_0075B634;
extern int32_t g_TextEffect_0075B690;
extern float g_TextEffectOffsetX_0075B694;
extern float g_TextEffectOffsetY_0075B698;
extern int32_t g_TextEffectRed_0075B69C;  // (?)
extern int32_t g_TextEffectGreen_0075B6A0;  // (?)
extern int32_t g_TextEffectBlue_0075B6A4;  // (?)
extern int32_t g_TextEffectAlpha_0075B6A8;  // (?)
extern int32_t g_WorldLightChanged_0075B77C;
extern int32_t g_FrontendMode_0075B7AC;
extern float g_Angle_0075B7C0;  // 0 to 360, one more every 50 ms
extern float g_LightBoost_0075B7C4;
extern float g_AppliedLightBoost_0075B7C8;
extern int32_t g_WantFixedStep_0075B7CC;
extern int32_t g_CheatActive_0075B7DC;

// Set by Frontend_Init; hardly any of them is read anywhere else in this version.
extern int32_t g_Unknown_0075B0E8, g_Unknown_0075B0FC, g_Unknown_0075B100, g_Unknown_0075B104;
extern int32_t g_Unknown_0075B12C, g_Unknown_0075B134, g_Unknown_0075B158, g_Unknown_0075B15C;
extern int32_t g_Unknown_0075B16C, g_Unknown_0075B234, g_Unknown_0075B238, g_Unknown_0075B23C;
extern int32_t g_Unknown_0075B240, g_Unknown_0075B244, g_Unknown_0075B254, g_Unknown_0075B26C;
extern int32_t g_Unknown_0075B270, g_Unknown_0075B274, g_Unknown_0075B278, g_Unknown_0075B27C;
extern int32_t g_Unknown_0075B280, g_Unknown_0075B284, g_Unknown_0075B290, g_Unknown_0075B294;
extern int32_t g_Unknown_0075B298, g_Unknown_0075B29C, g_Unknown_0075B2A0, g_Unknown_0075B2A4;
extern int32_t g_Unknown_0075B2A8, g_Unknown_0075B2AC, g_Unknown_0075B2B0, g_Unknown_0075B2C0;
extern int32_t g_Unknown_0075B2C4, g_Unknown_0075B304, g_Unknown_0075B308, g_Unknown_0075B30C;
extern int32_t g_Unknown_0075B310, g_Unknown_0075B314, g_Unknown_0075B318, g_Unknown_0075B31C;
extern int32_t g_Unknown_0075B320, g_Unknown_0075B324, g_Unknown_0075B328, g_Unknown_0075B32C;
extern int32_t g_Unknown_0075B330, g_Unknown_0075B33C, g_Unknown_0075B340, g_Unknown_0075B344;
extern int32_t g_Unknown_0075B34C, g_Unknown_0075B350, g_Unknown_0075B358, g_Unknown_0075B35C;
extern int32_t g_Unknown_0075B360, g_Unknown_0075B364, g_Unknown_0075B368, g_Unknown_0075B36C;
extern int32_t g_Unknown_0075B370, g_Unknown_0075B374, g_Unknown_0075B37C, g_Unknown_0075B380;
extern int32_t g_Unknown_0075B55C, g_Unknown_0075B6E4, g_Unknown_0075B774, g_Unknown_0075B780;
extern int32_t g_Unknown_0075B7A0, g_Unknown_0075B7A4, g_Unknown_0075B7A8, g_Unknown_0075B7B0;
extern int32_t g_Unknown_0075B7B4, g_Unknown_0075B7B8, g_Unknown_0075B7D0, g_Unknown_0075B7D4;
extern int32_t g_Unknown_0075B7D8, g_Unknown_0075B7E0, g_Unknown_0075B820, g_Unknown_0075B824;
extern int32_t g_Unknown_0075B828, g_Unknown_0075B848, g_Unknown_0075B84C, g_Unknown_0075B860;
extern int32_t g_Unknown_0075B864, g_Unknown_0075B870;
extern float g_Unknown_0075A988, g_Unknown_0075A98C, g_Unknown_0075A990, g_Unknown_0075B118;
extern float g_Unknown_0075B264, g_Unknown_0075B288, g_Unknown_0075B2B4, g_Unknown_0075B2B8;
extern float g_Unknown_0075B2EC, g_Unknown_0075B2F0, g_Unknown_0075B6D8, g_Unknown_0075B6DC;
extern float g_Unknown_0075B6E0, g_Unknown_0075B768, g_Unknown_0075B76C, g_Unknown_0075B770;
extern float g_Unknown_0075B778, g_PlayerStamina_0075B794, g_Unknown_0075B798, g_Unknown_0075B79C;
extern float g_Unknown_0075B834, g_Unknown_0075B838, g_Unknown_0075B83C, g_Unknown_0075B850;
}

// Reads the next word of the script into the token buffer.
static void ReadToken()
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", g_ScriptToken_0075A448);
    TextScript_SkipToken_0053F310();
}

static void ReadInt(int32_t* value)
{
    sscanf(g_ScriptCursor_0075B0E0, "%d", value);
    TextScript_SkipToken_0053F310();
}

static void ReadFloat(float* value)
{
    sscanf(g_ScriptCursor_0075B0E0, "%f", value);
    TextScript_SkipToken_0053F310();
}

// Any number above zero counts as on.
static void ReadSwitch(int32_t* value)
{
    ReadInt(value);
    *value = *value > 0;
}

// Reads through a local, as the original does (there it stays unset when the text is not a number).
static float ReadFloatValue()
{
    float value = 0.0f;
    ReadFloat(&value);
    return value;
}

struct ScriptColour {
    int32_t r, g, b, a;
};

static ScriptColour ReadRgb()
{
    ScriptColour c = {};
    ReadInt(&c.r);
    ReadInt(&c.g);
    ReadInt(&c.b);
    return c;
}

static ScriptColour ReadRgba()
{
    ScriptColour c = ReadRgb();
    ReadInt(&c.a);
    return c;
}

static bool TokenIs(const char* name)
{
    return strcmp(g_ScriptToken_0075A448, name) == 0;
}

static bool TokenContains(const char* part)
{
    return strstr(g_ScriptToken_0075A448, part) != nullptr;
}

static void ReadWeaponSlotColour(int32_t slot)
{
    ScriptColour c = ReadRgba();
    WeaponSlotColours_t_SetColour_005553A0(&g_WeaponSlotColours_0075B57C, slot, (uint8_t)c.r, (uint8_t)c.g, (uint8_t)c.b,
                                           (uint8_t)c.a);
}

// Reads the whole of SETTINGS.txt: names followed by their values, up to <END>. Unknown names are
// passed over. START_LANGUAGE has no effect: the language is set back to 0 at the end.
// @fn 0x00542140 void()
extern "C" void Settings_OnToken_00542140()
{
    for (ReadToken(); !TokenIs("<END>"); ReadToken()) {
        if (TokenIs("GAME_CONTROL_TYPE_PS2")) {
            ReadInt(&g_ControlType_0075B570);
        } else if (TokenIs("GAME_CONTROL_TYPE")) {
            ReadInt(&g_ControlType_0075B570);
            g_InputModes_0075B568[0] = 0;
            g_InputModes_0075B568[1] = 1;
        } else if (TokenIs("GAME_CONTROL_INVERT_LOOK")) {
            ReadSwitch(&g_InvertLook_0075B574);
        } else if (TokenIs("GAME_CONTROL_INVERT_AIM")) {
            ReadSwitch(&g_InvertAim_0075B578);
        } else if (TokenIs("FX_MODE")) {
            ReadSwitch(&g_FxMode_0075A444);
        } else if (TokenIs("GAME_MAP_MINI")) {
            ReadSwitch(&g_MiniMapEnabled_0075D038);
        } else if (TokenIs("GAME_MAP_FULLSCREEN")) {
            ReadSwitch(&g_FullscreenMapEnabled_0075D03C);
        } else if (TokenIs("GAME_MAP_PLAYER_NOISE_RGB")) {
            ReadInt(&g_PlayerNoiseRed_0075D024);
            ReadInt(&g_PlayerNoiseGreen_0075D028);
            ReadInt(&g_PlayerNoiseBlue_0075D02C);
            g_PlayerNoiseStartAlpha_0075D030 = 128;
        } else if (TokenIs("GAME_MAP_MINI_VISIBLE_AREA")) {
            ReadFloat(&g_MaxNoiseRadius_006A5688);
        } else if (TokenIs("SKIP_MENU")) {
            ReadSwitch(&g_SkipMenu_0075B564);
        } else if (TokenIs("PS2_PC_BUTTON_FIX")) {
            ReadSwitch(&g_ButtonFix_0075AE2C);
        } else if (TokenIs("DISABLE")) {
            ReadSwitch(&g_HideFrontend_0075B62C);
        } else if (TokenIs("START_LEVEL")) {
            ReadInt(&g_StartLevel_0075A95C);
        } else if (TokenIs("START_LEVEL_NAME")) {
            char name[256];
            g_StartLevel_0075A95C = 0;
            sscanf(g_ScriptCursor_0075B0E0, "%s", name);
            TextScript_SkipToken_0053F310();
            for (int32_t i = 0; i < kNumLevelNames; i++) {
                if (_stricmp(g_LevelNames_006EBF90[i].text, name) == 0) {
                    g_StartLevel_0075A95C = i;
                    break;
                }
            }
        } else if (TokenIs("USE_MEMORY_CARD")) {
            int32_t value = 0;
            ReadInt(&value);
            g_UseMemoryCard_0076B334 = value;
        } else if (TokenIs("START_LANGUAGE")) {
            ReadInt(&g_StartLanguage_0075A994);
        } else if (TokenIs("EXECUTION_HP_REWARD_MELEE")) {
            // The index is not checked.
            int32_t index = 0;
            ReadInt(&index);
            g_ExecutionHpRewardMelee_006D0B18[index] = ReadFloatValue();
        } else if (TokenIs("EXECUTION_HP_REWARD_ENV")) {
            g_ExecutionHpRewardEnv_006D0B30 = ReadFloatValue();
        } else if (TokenIs("EXECUTION_HP_REWARD_JUMP")) {
            g_ExecutionHpRewardJump_006D0B3C = ReadFloatValue();
        } else if (TokenIs("JUMP_ATTACK_MIN_HEIGHT_DIFFERENCE")) {
            g_MinHeightAbovePed_006D0B40 = ReadFloatValue();
        } else if (TokenIs("JUMP_ATTACK_MAX_HEIGHT_DIFFERENCE")) {
            g_MaxHeightAbovePed_006D0B44 = ReadFloatValue();
        } else if (TokenIs("JUMP_ATTACK_MAX_HORIZONTAL_DISTANCE")) {
            g_JumpExecutionDistance_006D0B48 = ReadFloatValue();
        } else if (TokenIs("JUMP_ATTACK_MAX_PLAYER_HEADING_ANGLE")) {
            g_JumpExecutionAngle_006D0B4C = ReadFloatValue();
        } else if (TokenContains("MAP_COLOR_")) {
            ScriptColour c = ReadRgb();
            Map_SetColourByName_0054C860(g_ScriptToken_0075A448, c.r, c.g, c.b);
        } else if (TokenContains("HEALTHBAR_COLOR_")) {
            ScriptColour c = ReadRgba();
            SetHealthBarColour_005566B0(g_ScriptToken_0075A448, c.r, c.g, c.b, c.a);
        } else if (TokenIs("HEALTHBAR_DANGER_FLASH_INTERVAL")) {
            g_HealthBarFlashPeriod_006A5DEC = ReadFloatValue();
        } else if (TokenIs("HEALTHBAR_DANGER_FLASH_TRANSITION")) {
            g_HealthBarFlashPart_006A5DF0 = ReadFloatValue();
        } else if (TokenIs("LOADBAR_COLOR_NORMAL_BACKGROUND")) {
            // The loading bar's colours have an alpha in the file that is not used.
            ScriptColour c = ReadRgba();
            LoadingBar_t_SetBackgroundColour_00561360(LoadingBar_t_GetInstance_0042E162(), (uint8_t)c.r, (uint8_t)c.g,
                                                      (uint8_t)c.b);
        } else if (TokenIs("LOADBAR_COLOR_NORMAL_FOREGROUND")) {
            ScriptColour c = ReadRgba();
            LoadingBar_t_SetForegroundColour_00561380(LoadingBar_t_GetInstance_0042E162(), (uint8_t)c.r, (uint8_t)c.g,
                                                      (uint8_t)c.b);
        } else if (TokenIs("LOADBAR_COLOR_LEVEL_NAME")) {
            ScriptColour c = ReadRgba();
            LoadingBar_t_SetLevelNameColour_005613C0(LoadingBar_t_GetInstance_0042E162(), (uint8_t)c.r, (uint8_t)c.g,
                                                     (uint8_t)c.b);
        } else if (TokenIs("LOADBAR_COLOR_LOADING_TEXT")) {
            ScriptColour c = ReadRgba();
            LoadingBar_t_SetLoadingTextColour_005613A0(LoadingBar_t_GetInstance_0042E162(), (uint8_t)c.r, (uint8_t)c.g,
                                                       (uint8_t)c.b);
        } else if (TokenContains("MAP_BLIPSIZE_")) {
            float size = ReadFloatValue();
            Map_SetBlipSize_0054C8E0(g_ScriptToken_0075A448, size);
        } else if (TokenContains("HALO_COLOR_")) {
            ScriptColour c = ReadRgb();
            Collectable_SetCategoryColour_00526F30(g_ScriptToken_0075A448, (uint8_t)c.r, (uint8_t)c.g, (uint8_t)c.b);
        } else if (TokenContains("FE_COL_")) {
            ScriptColour c = ReadRgba();
            SetFrontendColourByName_0053E540(g_ScriptToken_0075A448, c.r, c.g, c.b, c.a);
        } else if (TokenIs("WEAPON_COL_SLOT_NONE")) {
            ReadWeaponSlotColour(0);
        } else if (TokenIs("WEAPON_COL_SLOT1")) {
            ReadWeaponSlotColour(1);
        } else if (TokenIs("WEAPON_COL_SLOT2")) {
            ReadWeaponSlotColour(2);
        } else if (TokenIs("WEAPON_COL_SLOT3")) {
            ReadWeaponSlotColour(3);
        } else if (TokenIs("WEAPON_COL_SLOT4")) {
            ReadWeaponSlotColour(4);
        }
    }
    g_StartLanguage_0075A994 = 0;
}

// Button repeat, text drawing and the text effects.
static void ResetInputAndText()
{
    for (int32_t i = 0; i < kNumRepeatButtons; i++) {
        g_RepeatDelay_0075B590[i] = i < 4 ? 4 : 8;  // the four directions repeat faster than accept and back
        g_RepeatTimer_0075B5A8[i] = 0;
    }
    g_AcceptArmed_0075B620 = 0;
    g_TextDrawingOff_0075B630 = 0;
    g_InlineCommandsDraw_0075B634 = 1;
    g_TextEffect_0075B690 = 0;
    g_TextEffectOffsetX_0075B694 = 0.003f;
    g_TextEffectOffsetY_0075B698 = 0.003f;
    g_TextEffectRed_0075B69C = 0;
    g_TextEffectGreen_0075B6A0 = 0;
    g_TextEffectBlue_0075B6A4 = 0;
    g_TextEffectAlpha_0075B6A8 = 255;
    g_Unknown_0075B6D8 = 0.0f;
    g_Unknown_0075B6DC = g_Unknown_0075B6E0 = 1.0f;
    g_Unknown_0075B6E4 = 0;
}

// The colour filters. A level's own settings change most of them later.
static void ResetFilters()
{
    g_AaFilterEnabled_0075B160 = 0;
    g_AaFilterRadius_0075B164 = 0.003f;
    g_NightVisionFilterEnabled_0075B168 = 0;
    g_NightVisionRed_0075B170 = 0;
    g_NightVisionGreen_0075B174 = 255;
    g_NightVisionBlue_0075B178 = 0;
    g_ArtFilterEnabled_0075B17C = 0;
    g_Unknown_0075B158 = g_Unknown_0075B15C = g_Unknown_0075B16C = 0;
    for (int32_t i = 0; i < kNumArtFilters; i++) {
        g_ConfigArtFilterRadius_0075B184[i] = 0.002f;
        g_ConfigArtFilterRed_0075B198[i] = 100;
        g_ConfigArtFilterGreen_0075B1AC[i] = 120;
        g_ConfigArtFilterBlue_0075B1C0[i] = 100;
        g_LiveArtFilterRadius_0075B1D4[i] = 0.002f;
        g_LiveArtFilterRed_0075B1E8[i] = 100;
        g_LiveArtFilterGreen_0075B1FC[i] = 120;
        g_LiveArtFilterBlue_0075B210[i] = 100;
    }
    g_ArtFilterRadius_0075B224 = 0.002f;
    g_ArtFilterRed_0075B228 = 100;
    g_ArtFilterGreen_0075B22C = 120;
    g_ArtFilterBlue_0075B230 = 100;
    g_FilterRed_0075B248 = 255;
    g_FilterGreen_0075B24C = 255;
    g_FilterBlue_0075B250 = 255;
    g_DrugFilterEnabled_0075B258 = 0;
    g_Unknown_0075B234 = g_Unknown_0075B238 = g_Unknown_0075B23C = g_Unknown_0075B240 = 0;
    g_Unknown_0075B244 = 100;
    g_Unknown_0075B254 = 255;
    g_Unknown_0075B264 = 1.0f;

    // The three filters for being hit
    g_Hit1FilterEnabled_0075B268 = 0;
    g_Unknown_0075B26C = g_Unknown_0075B278 = 10;
    g_Unknown_0075B270 = 12;
    g_Unknown_0075B274 = 0;
    g_Unknown_0075B27C = g_Unknown_0075B284 = 1;
    g_Unknown_0075B280 = -1;
    g_Unknown_0075B288 = 0.56f;
    g_Hit2FilterEnabled_0075B28C = 0;
    g_Unknown_0075B290 = g_Unknown_0075B29C = 48;
    g_Unknown_0075B294 = 50;
    g_Unknown_0075B298 = g_Unknown_0075B2AC = g_Unknown_0075B2B0 = 0;
    g_Unknown_0075B2A0 = g_Unknown_0075B2A8 = 1;
    g_Unknown_0075B2A4 = -2;
    g_Unknown_0075B2B4 = 2.08f;
    g_Unknown_0075B2B8 = 1.0f;
    g_Hit3FilterEnabled_0075B2BC = 0;
    g_Unknown_0075B2C0 = g_Unknown_0075B2C4 = 5;
}

// Everything else: what is drawn, the pending overlay and callbacks, the debug displays.
static void ResetFrontendState()
{
    g_Unknown_0075A988 = g_Unknown_0075A98C = g_Unknown_0075A990 = 0.0f;
    g_HudEnabled_0075B0EC = 1;
    g_Unknown_0075B0F4 = 0;
    g_ShowScreenGuides_0075B108 = 0;
    g_TimersVisible_0075B10C = 1;
    g_CrosshairVisible_0075B110 = 1;
    g_CrosshairLockDisabled_0075B114 = 0;
    g_CrosshairX_0075B11C = 0.5f;
    g_CrosshairY_0075B120 = 0.5f;
    g_CrosshairDepth_0075B124 = 0.0f;
    g_TextWindowShown_0075B128 = 0;
    g_Callback1Pending_0075B138 = 0;
    g_Callback1Level_0075B13C = 255;
    g_Callback2Pending_0075B144 = 0;
    g_Callback2Level_0075B148 = 0;
    g_BlackScreenPending_0075B150 = 0;
    g_Unknown_0075B0E8 = 1;
    g_Unknown_0075B0FC = g_Unknown_0075B100 = g_Unknown_0075B104 = g_Unknown_0075B12C = 0;
    g_Unknown_0075B134 = 0;
    g_Unknown_0075B118 = 0.0f;
    g_OverlayX_0075B2C8 = 0.0f;
    g_OverlayY_0075B2CC = 0.0f;
    g_OverlayWidth_0075B2D0 = 1.0f;
    g_OverlayHeight_0075B2D4 = 1.0f;
    g_OverlayPending_0075B2D8 = 0;
    g_OverlayRed_0075B2DC = 255;
    g_OverlayGreen_0075B2E0 = 255;
    g_OverlayBlue_0075B2E4 = 255;
    g_OverlayAlpha_0075B2E8 = 255;
    g_Unknown_0075B2EC = g_Unknown_0075B2F0 = 0.0f;
    g_ShowCentreLine_0075B2F4 = 0;
    g_HideTimings_0075B2FC = 1;
    g_ShowMemory_0075B300 = 0;
    g_ShowShadowCameras_0075B334 = 0;
    g_ScopeOverlayShown_0075B348 = 0;
    g_HealthBarFlash_0075B354 = 0;
    g_DebugLinesHidden_0075B384 = 0;
    g_DebugLinesShown_0075B388 = 1;
    g_Unknown_0075B304 = g_Unknown_0075B31C = g_Unknown_0075B320 = g_Unknown_0075B32C = 1;
    g_Unknown_0075B330 = g_Unknown_0075B340 = g_Unknown_0075B358 = g_Unknown_0075B35C = 1;
    g_Unknown_0075B360 = 1;
    g_Unknown_0075B308 = g_Unknown_0075B310 = g_Unknown_0075B314 = g_Unknown_0075B318 = 0;
    g_Unknown_0075B324 = g_Unknown_0075B328 = g_Unknown_0075B33C = g_Unknown_0075B344 = 0;
    g_Unknown_0075B34C = g_Unknown_0075B350 = g_Unknown_0075B364 = g_Unknown_0075B368 = 0;
    g_Unknown_0075B36C = g_Unknown_0075B370 = g_Unknown_0075B374 = g_Unknown_0075B37C = 0;
    g_Unknown_0075B380 = 0;
    g_Unknown_0075B30C = 255;

    for (int32_t i = 0; i < kNumDebugLines; i++) {
        g_DebugLineUsed_0075B38C[i] = 0;
        g_DebugLineText_0075B4C4[i] = nullptr;
    }
    for (int32_t i = 0; i < kNumTimings; i++) {
        g_Unknown_0075B53C[i] = -1.0f;
        g_TimingsMs_0075B548[i] = -1.0f;
    }
    g_ShowTimings_0075B52C = 0;
    g_ScopeOverlayType_0075B558 = 0;
    g_Unknown_0075B55C = 0;

    g_PedWithFlag10_0075B784 = nullptr;
    g_WorldLightChanged_0075B77C = 0;
    g_FrontendMode_0075B7AC = 0;
    g_Angle_0075B7C0 = 0.0f;
    g_LightBoost_0075B7C4 = 0.0f;
    g_AppliedLightBoost_0075B7C8 = 0.0f;
    g_WantFixedStep_0075B7CC = 0;
    g_CheatActive_0075B7DC = 0;
    g_Unknown_0075B768 = g_Unknown_0075B76C = 0.7f;
    g_Unknown_0075B770 = 0.0f;
    g_Unknown_0075B774 = g_Unknown_0075B7A0 = g_Unknown_0075B7B4 = 1;
    g_Unknown_0075B778 = 0.009f;
    g_Unknown_0075B780 = 5;
    g_PlayerStamina_0075B794 = g_Unknown_0075B798 = 1.0f;
    g_Unknown_0075B79C = 0.4f;
    g_Unknown_0075B7A4 = g_Unknown_0075B7A8 = g_Unknown_0075B7B0 = g_Unknown_0075B7B8 = 0;
    g_Unknown_0075B7D0 = g_Unknown_0075B7D4 = g_Unknown_0075B7D8 = g_Unknown_0075B7E0 = 0;
    g_Unknown_0075B820 = g_Unknown_0075B824 = g_Unknown_0075B828 = g_Unknown_0075B848 = 0;
    g_Unknown_0075B84C = g_Unknown_0075B860 = g_Unknown_0075B864 = 0;
    g_Unknown_0075B834 = g_Unknown_0075B838 = g_Unknown_0075B83C = 0.0f;
    g_Unknown_0075B850 = 0.1f;
    g_Unknown_0075B870 = 1;
}

// Shows the legal screen, loads the fonts and pictures, reads every init script and gives the
// frontend's globals their starting values. False if a font or picture file is missing.
// The argument is not used.
// @fn 0x005436E0 eax(ecx)
extern "C" int32_t Frontend_Init_005436E0(void* self)
{
    g_Unknown_0075B707 = 0;
    ScreenInfo_t_Init_00567900(&g_ScreenInfo_0075A928, g_FrontendCamera_0075B6F0);
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x10), g_GameApp_0079E700->platform);
    g_FrontendCamera_0075B6F0->farClip = 150.0f;
    g_FrontendCamera_0075B6F0->nearClip = 0.1f;
    ShowLegalScreen_0053FAA0();
    InitFrontendPalette_0053E5C0();
    if (!LoadFonts_0053E9D0(g_FontFileName_00759534.text) || !LoadGlobalPictures_0053DF20()) {
        return 0;
    }

    CTextOverlay* overlay = &g_SystemOverlay_006C6BB8;
    CTextOverlay_InitDefaults_0058A260(overlay);
    overlay->alignCenter = true;
    CTextOverlay_SetPositionAndSize_00589B80(overlay, 0.074f, 0.13f, 0.8f, 0.25f, 0);
    overlay->textColour[0] = 220;
    overlay->textColour[1] = 210;
    overlay->textColour[2] = 180;
    overlay->textColour[3] = 200;
    g_Unknown_006EC996 = true;

    TextScript_Parse_00541F90(g_SettingsFileName_00759544.text, (void*)Settings_OnToken_00542140);
    TextScript_Parse_00541F90(g_MeleeFileName_007595B4.text, (void*)PlayerConfig_ReadScript_0053F220);
    TextScript_Parse_00541F90(g_HudFileName_00759624.text, (void*)HudLayout_OnToken_00559870);
    TextScript_Parse_00541F90(g_StatusFileName_007595EC.text, (void*)InvStatusLayout_t_OnToken_00559B00);
    TextScript_Parse_00541F90(g_SwapFileName_0075977C.text, (void*)WeaponSwapperLayout_t_OnToken_0055A550);
    TextScript_Parse_00541F90(g_ExecutionDataFileName_00759684.text, (void*)ExecutionData_OnToken_0053F230);
    TextScript_Parse_00541F90(g_ExecutionDecalFileName_0075956C.text, (void*)ExecutionDecal_OnToken_0053F270);
    TextScript_Parse_00541F90(g_MeleeDecalFileName_0075954C.text, (void*)MeleeDecal_OnToken_005435D0);

    ResetInputAndText();
    if (g_StartLevel_0075A95C >= 0) {
        SetCurrentLevelName_004B0510(g_StartLevel_0075A95C);
    }
    for (int32_t i = 0; i < kNumTimers; i++) {
        g_LastTimer50_0075A964[i] = Clock_t_GetElapsedMs_004B1840();
    }
    ResetFrontendState();
    ResetFilters();

    OpenStartPage_00541DC0();
    if (!LoadIngamePictures_0053DFF0() || !LoadGuiPictures_0053DF70()) {
        return 0;
    }
    FreeAim_t_Init_00592540(&g_FreeAim_0076DE50);
    CColourRamp_t_SetDefaultRamp_00605DD0("FE_colramps", 7);
    CColourRamp_t_SetRamp_00605C90(nullptr, 0, 0.0f);
    g_Unknown_0075B878 = 0;
    if (g_HideFrontend_0075B62C) {
        EnterFrontend_0053E250();
    }
    Menu_Init_00547F90();
    TapeCounter_Randomise_0053DE20();
    g_Unknown_0075B6F4 = 1;
    g_MenuFrames_00789450 = 30;
    if (g_SkipMenu_0075B564) {
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
        EnterFrontend_0053E250();
    }
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x10), g_GameApp_0079E700->platform);
    return 1;
}

static void DrawBlackScreen()
{
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, 255, nullptr, false, 0, 0);
}

static void DrawGuideLine(float x1, float y1, float x2, float y2)
{
    CIm_t_DrawLine2D_0060AF80(x1, y1, x2, y2, 0, 128, 0, 255, 1);
}

// The view through a scope: a centred picture with black bars at the sides where it does not reach.
static void DrawScopeOverlay()
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 1.5f;
    float height = 1.5f;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
    x = (float)((1.0 - width) * 0.5);
    y = (float)((1.0 - height) * 0.5);
    void* texture = g_ScopeOverlayType_0075B558 ? g_ScopeTexture2_0075BF18 : g_ScopeTexture_0075BF14;
    CIm_t_DrawSprite_0042041B(x, y, width, height, 255, 255, 255, 255, texture, false, 0, 0);
    if (x != 0.0f) {
        CIm_t_BeginQuads2D_00609AE0(nullptr);
        CIm_t_AddSprite_0060ACD0(0.0f, 0.0f, x, 1.0f, 0, 0, 0, 255);
        CIm_t_AddSprite_0060ACD0((float)(1.0 - x), 0.0f, x, 1.0f, 0, 0, 0, 255);
        CIm_t_Flush2D_00608730(0, 0);
    }
}

// Lines through the centre, around the edge, and 17 pixels inside it.
static void DrawScreenGuides()
{
    DrawGuideLine(0.0f, 0.5f, 1.0f, 0.5f);
    DrawGuideLine(0.5f, 0.0f, 0.5f, 1.0f);
    DrawGuideLine(0.0f, 0.0f, 1.0f, 0.0f);
    DrawGuideLine(1.0f, 0.0f, 1.0f, 1.0f);
    DrawGuideLine(0.0f, 1.0f, 1.0f, 1.0f);
    DrawGuideLine(0.0f, 0.0f, 0.0f, 1.0f);

    float screenWidth = (float)GetScreenWidth_0042EC26();
    float screenHeight = (float)(int32_t)GetScreenHeight_005B7840();
    float left = (float)(17.0 / screenWidth);
    float right = (float)(1.0 - left);
    float top = (float)(17.0 / screenHeight);
    float bottom = (float)(1.0 - top);
    DrawGuideLine(left, top, left, bottom);
    DrawGuideLine(right, top, right, bottom);
    DrawGuideLine(left, top, right, top);
    DrawGuideLine(left, bottom, right, bottom);
}

// Draws the HUD, the menus and the debug displays, runs the two queued callbacks and the
// frontend's timers. Without offscreen the items of the HUD and the inventory are left out.
// @fn 0x00545270 void(s0,s1)
extern "C" void Hud_DrawAll_00545270(Camera_t* camera, int32_t offscreen)
{
    MenuRepeat_Update_00541EE0();
    if (!g_HudEnabled_0075B0EC) {
        return;
    }
    Begin2D_0060B610(0);

    if (g_ShowShadowCameras_0075B334) {
        SetTextColourIndices_0053F3B0(1, 1, 1, 1);
        sprintf(g_TextScratch_00759840, "%d shadow cameras active", g_NumShadowCameras_0075B338);
        Print8__0042942B(g_TextScratch_00759840, 0.61f, 0.64f, 0.7f, 0.7f, 0.0f, 1);
        g_NumShadowCameras_0075B338 = 0;
    }

    if (g_ShowTimings_0075B52C && !g_HideTimings_0075B2FC) {
        SetTextColourIndices_0053F3B0(1, 1, 1, 1);
        for (int32_t i = 0; i < kNumTimings; i++) {
            if (Pad_WasPressed80_0053D600()) {
                g_TimingsMs_0075B548[i] = 0.0f;
            }
            sprintf(g_TextScratch_00759840, "(%d : %.3f ms)", i, (double)g_TimingsMs_0075B548[i]);
            float y = (float)(i * (double)0.03f + (double)0.04f);
            Print8__0042942B(g_TextScratch_00759840, 0.02f, y, 0.7f, 0.7f, 0.0f, 1);
        }
    }

    if (g_ShowCentreLine_0075B2F4 == 1) {
        CIm_t_DrawSprite_0042041B(0.0f, 0.5f, 1.0f, 0.001f, 0, 100, 0, 255, nullptr, false, 0, 0);
    }
    if (g_ShowCentreLine_0075B2F4 == 2) {
        CIm_t_DrawSprite_0042041B(0.5f, 0.0f, 0.001f, 1.0f, 0, 100, 0, 255, nullptr, false, 0, 0);
    }

    if (Sub_0053DEE0()) {
        g_ScopeOverlayShown_0075B348 = 0;
    } else if (g_ScopeOverlayShown_0075B348) {
        DrawScopeOverlay();
    }

    HudManager_t_Render_00559CE0(HudManager_t_GetInstance_0041CD6C(), offscreen);
    NullStub_004E1150();
    if (HudManager_t_GetInstance_0041CD6C()->visible && g_CrosshairVisible_0075B110 && g_InLevel_0075B6F8) {
        PushBlendState_006094C0();
        SetBlendFunc_00609480(2, 2);
        if (!g_CrosshairLockDisabled_0075B114) {
            DrawCrosshair_0053F7A0();
        }
        PopBlendState_006094F0();
    }

    if (offscreen) {
        Inventory_Update_0054C430();
    }
    DrawCountdownTimer_00544460();
    DrawBodyCount_00544780();
    MenuManager_t_UpdateAndRender_00563860(MenuManager_t_GetInstance_00562DF0());
    if (g_AppState_006EC990 == 1 && !ExecutionTutorial_t_GetInstance_00594D60()->textStateSaved) {
        DrawMouseCursor_00543240();
    }
    if (g_TextWindowShown_0075B128) {
        DrawTextWindow_005449E0(0.12f, 0.02f, 0.75f, 0.15f, 0.8f, 0.7f, 1, 0.03f);
    }
    if (!g_DebugLinesHidden_0075B384) {
        DebugLines_Draw_00545070();
    }

    if (g_ShowMemory_0075B300) {
        char text[232];
        SetTextColourIndices_0053F3B0(1, 1, 1, 1);
        sprintf(text, "Mem. used = %d", GetHeap_00580E30()->currentBytes);
        Print8__0042942B(text, 0.3f, 0.93f, 1.0f, 0.6f, 0.0f, 1);
        sprintf(text, "Mem2. used = %d", GetHeap_00580E30()->currentBytes);
        Print8__0042942B(text, 0.6f, 0.93f, 1.0f, 0.6f, 0.0f, 1);
    }
    MessageScreen_Update_0054BCF0();
    if (g_ShowScreenGuides_0075B108) {
        DrawScreenGuides();
    }

    // Outside the game the black screen stays until the mode changes.
    if (g_BlackScreenPending_0075B150 && GetFrontendMode_004103A7() != kFrontendInGame) {
        DrawBlackScreen();
    } else {
        g_BlackScreenPending_0075B150 = 0;
    }

    if (g_Callback1Pending_0075B138) {
        g_Callback1Pending_0075B138 = 0;
        g_Callback1Level_0075B13C = 255;
        CallC<void>(g_Callback1_0075B140);
    }
    if (g_Callback2Pending_0075B144) {
        g_Callback2Pending_0075B144 = 0;
        g_Callback2Level_0075B148 = 0;
        CallC<void>(g_Callback2_0075B14C);
        DrawBlackScreen();
    }
    DrawPendingOverlayRect_0053E3C0();

    // Never happens in this version: the function always returns 0.
    if (ReturnZero_004E08D0()) {
        g_Unknown_0076E5B3 = false;
        if (g_Unknown_0075B100 == 0 && g_Unknown_007064CC == 0) {
            g_Unknown_0075B0F4 ^= 1;
        }
    }

    Begin2D_0060B610(1);
    Frontend_UpdateTimers_00541850(Clock_t_GetElapsedMs_004B1840());
}
