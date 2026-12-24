// Drawing a frame of the level, restarting and unloading a level, and reading the level's
// settings files into LevelSettings_t.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AISystem_t.h"
#include "mh2/classes/AmbientStreamManager_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/CollectableEffect_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FadedEntityRenderer_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/MaterialManager_t.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/PlayerConfig_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/StreamSoundPool_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextTable_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"

// MSVC std::vector of pointers.
struct PointerVector {
    void* unk_0;
    void** begin;
    void** end;
    void** capacityEnd;
};
MH2_SIZE(PointerVector, 0x10);

// MSVC std::vector<CollectableEffect_t>; LevelSettings_t::fxLists points to three.
struct EffectVector {
    void* unk_0;
    CollectableEffect_t* begin;
    CollectableEffect_t* end;
    CollectableEffect_t* capacityEnd;
};
MH2_SIZE(EffectVector, 0x10);
MH2_SIZE(CollectableEffect_t, 0x54);

struct LightChangeState {
    bool flag;
    float value;
};

// Bits of g_RenderLayers: which parts of the scene are drawn. All are on by default.
enum RenderLayer : uint32_t {
    LAYER_CLOUDS = 0x1,
    LAYER_SKYBOX = 0x2,
    LAYER_PLAYER = 0x8,
    LAYER_STUB = 0x20,  // draws nothing in this build
    LAYER_GLASS = 0x80,
    LAYER_DECALS = 0x100,
    LAYER_SHADOWS = 0x400,
    LAYER_VERMIN = 0x800,
    LAYER_EFFECTS = 0x1000,
    LAYER_RUBBISH = 0x2000,
    LAYER_LURE_TRAJECTORY = 0x4000,
    LAYER_FOG_PATCHES = 0x8000,
    LAYER_RAIN = 0x10000,
    LAYER_CORONAS = 0x20000,
    LAYER_TARGET_MARKER = 0x40000,
    LAYER_SCREEN_SPLATS = 0x80000,
    LAYER_LIGHT_CONES = 0x100000,
};

// D3D-like states of SetRenderState.
enum {
    RENDER_STATE_6 = 0x6,
    RENDER_STATE_8 = 0x8,
    RENDER_STATE_SRC_BLEND = 0xA,   // 5 = source alpha
    RENDER_STATE_DEST_BLEND = 0xB,  // 6 = inverse source alpha
    RENDER_STATE_C = 0xC,
    RENDER_STATE_E = 0xE,
};

enum { FOG_LINEAR = 0, FOG_EXP = 1, FOG_EXP2 = 2 };
enum { FX_LIST_COLLECTABLE = 0, FX_LIST_PED = 1, FX_LIST_PLAYER = 2 };
enum { RAMP_LEVEL_BASE = 1, RAMP_LEVEL_BOOKEND = 4 };  // (?) levels of the colour ramp stack

static const int32_t kGameStatePlaying = 1;
static const int32_t kMaxFrameCounter = 999999999;
static const uint32_t kPlayerFlag400 = 0x400;
static const int32_t kLevelOutcomeCompleted = 1;
static const int32_t kLevelOutcomePlaying = 5;
static const uint32_t kKeyCapacity = 0x100;
static const uint32_t kSavedInventoryOffset = 0x55D08;  // in SaveProfile_t

extern "C" {
// Scene
extern World_t* g_World_0078947C;
extern World_t* g_SecondWorld_00789480;
extern World_t* g_AlphaWorld_00789484;
extern Camera_t* g_Camera_00789488;
extern int32_t g_GraphLoaded_0078948C;
extern CPlayer* g_Player_00789490;
extern CPlayer* g_PlayerEntity_0075752C;  // the player the entity manager made
extern Camera_t* g_FrontendCamera_0075B6F0;
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern void* g_Unknown_00789474;  // freed with the level
extern PointerVector g_RenderQueueA_007894C8;
extern PointerVector g_RenderQueueB_007895BC;
extern PointerVector g_RenderQueueC_007894E4;
extern Vec2 g_ViewWindow_007894C0;
extern LevelSettings_t g_LevelSettings_00789510;
extern String_t g_LevelName_007895E4;
extern String_t g_GraphName_007595A4;
extern uint32_t g_RenderLayers_006D384C;  // RenderLayer bits

// Game state
extern int32_t g_Paused_0078949C;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern int32_t g_Unknown_007894A4;  // set when a level starts without a player
extern int32_t g_LevelEnded_007894AC;
extern bool g_EndLevelAfterFrame_007894B6;  // (?) finish the level once this frame is drawn
extern float g_Unknown_00758850;  // the player's view is not updated while this is not 0
extern int32_t g_FrameCounter_00697ED4;
extern int32_t g_GameState_006D3834;  // 1 while playing
extern int32_t g_AppState_006EC990;
extern CutsceneCamera_t g_CutsceneCamera_0077E640;  // its first byte: a cutscene hides the scene (?)
extern uint8_t g_0076F860;  // the colour ramp is on
extern bool g_ExtraPlayerUpdate_0076F4FD;  // (?) asks Render to update the player before and after drawing
extern bool g_MayAskPlayerUpdate_0076F4FE;  // (?)
extern uint8_t g_0076F67C;
extern uint8_t g_0076F4BD;
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_LevelOutcome_006D3830;
extern int32_t g_Unknown_0075D050;
extern int32_t g_WorldLightChanged_0075B77C;
extern int32_t g_ClockPrevTimeMs_006ECE58;
extern int32_t g_ContinueSavedLevel_0075B71C;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern CMhGlobalData g_GlobalData_007604AC;
extern GameApp* g_GameApp_0079E700;
extern int32_t g_LoadingSteps_0075B858;  // total number of steps of the loading bar
extern int32_t g_LoadingStep_0075B85C;
extern bool g_InlineColoursEnabled_006A320C;
extern void* g_MarkerTarget_00758708;
extern float g_Unknown_006E5FC8;
extern float g_VisionLightBias_006EB034;
extern int32_t g_MostShadowTriangles_00699340;  // highest count seen in the level, -1 = none yet

// Managers
extern uint8_t g_Fx_0076BF2C[];
extern FxManager_t g_FxManager_0076BF38;
extern LureTrajectory_t g_LureTrajectory_007970A8;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern PlayerConfig_t g_PlayerConfig_0076E608;
extern AISystem_t g_AISystem_0075F720;
extern MaterialManager_t g_MaterialTypes_0077E918;
extern TextTable_t g_TextTable_0075FC94;
extern TextTable_t g_TextTable_0075FC8C;
extern cAudioManager g_AudioManager_006EE908;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
extern cSpeechManager* g_SpeechManager_006FCC90;
extern StreamSoundPool_t g_StreamSoundPool_006F9D98;
extern InputState_t g_InputState_0076BE7C;
extern Vec2 g_MouseDelta_0076BE64;
extern uint32_t g_MouseButtons_0076BE6C;

// Settings files
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_GlobalFolder_007597AC;        // folder of the settings shared by all levels
extern String_t g_GlobalSettingsFile_0075968C;  // levelSetup.ini in the shared folder
extern String_t g_LevelSettingsFile_007596BC;   // levelSetup.ini

// Weather and portal settings
extern int16_t g_WeatherType_00796178;
extern int16_t g_OldWeatherType_00796134;  // the weather before the last change
extern float g_RainStrength_006D8D34;
extern uint8_t g_RainColour_006D8D58[3];
extern float g_RainAngleBase_0079626C;
extern float g_RainAngleSpread_006D8D5C;
extern String_t g_RainFxName_0079684C;
extern uint8_t g_PortalColour_006B33A0[3];
extern int32_t g_SectorEntityTimeoutMs_006B33A4;  // PORTAL_FADETIME
extern float g_TargetAngleWeight_006CFCA4;

// Video effects
extern bool g_RenderPixels_006D8EE8;
extern bool g_RenderBorder_006D8EE9;
extern bool g_RenderColourShift_006D8EEA;
extern bool g_RenderColourNoise_006D8EEB;
extern int32_t g_PixelIntensity_006D8EEC;
extern int32_t g_PixelAlpha_006D8EF0;
extern int32_t g_ScanlineAlpha_006D8EF4;
extern float g_BorderRadius_006D8EF8;
extern float g_BorderCentreX_006D8EFC;
extern float g_BorderCentreY_006D8F00;
extern float g_ColourShiftProbability_006D8F04;
extern int32_t g_ColourShiftRed_006D8F08;
extern int32_t g_ColourShiftGreen_006D8F0C;
extern int32_t g_ColourShiftBlue_006D8F10;
extern int32_t g_LineNoiseAmount_006D8F14;
extern int32_t g_ColourNoiseAmount_006D8F18;
extern float g_ColourNoiseProbability_006D8F1C;
extern bool g_RenderGhostImage_006D8F20;
extern bool g_RenderVsyncEffect_006D8F21;
extern bool g_RenderVsyncEffectInIntro_006D8F22;
extern int32_t g_GhostImageAlpha_006D8F24;
extern float g_GhostImageSnapProbability_006D8F28;
extern float g_GhostImageSpeed_006D8F2C;
extern float g_VsyncEffectProbability_006D8F30;
extern float g_VsyncEffectMaxOffset_006D8F34;
extern float g_VsyncEffectMinSpeed_006D8F38;
extern float g_VsyncEffectMaxSpeed_006D8F3C;
extern float g_ExecutionRampFadeOut_006D8F44;
extern float g_ExecutionRampFlashTimes_006D8F48[3];
extern String_t g_ExecutionRampTexture_00797718;
// Index 0: cutscene, 1: execution.
extern String_t g_BookendExecutionNamesA_007976D8[2];  // animations
extern String_t g_BookendExecutionNamesB_007976E8[2];  // models
extern Vec4 g_BookendExecutionVectors_007976F8[2];

// Frame drawing
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
void CharDamage_t_RenderSplats_005B9380(CharDamage_t* self);
void CharDamage_t_Update_005BB160(CharDamage_t* self);
// @abi 0x005B9840 void(ecx,s0:b)
void CharDamage_t_Reset_005B9840(CharDamage_t* self, bool clearPlayer);
// @abi 0x005A93B0 al(ecx,s0:b)
bool CPlayer_TryStartExecution_005A93B0(CPlayer* self, bool allowed);
// @abi 0x00428520 eax(ecx)
int32_t CPed_IsTimer1354Set_00428520(CPlayer* self);
void UpdateLookAtEntity_005B1170(CPlayer* self);
// @abi 0x0042B786 void(ecx)
void Process_0042B786(CPlayer* self);
void ClearScreens_005C3700();
// @abi 0x005AF790 al()
bool Sub_005AF790();
void EndScene_005C34B0(Camera_t* camera);
// @abi 0x00605EF0 void(s0:b)
void RenderPostEffects_00605EF0(bool drawEffects);
void SetGameViewWindow_005C3A70();
void SetupCameraView_005C34C0(Camera_t* camera);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x00572B80 void(s0,s1)
void Fx_t_Update_00572B80(Camera_t* camera, float delta);
void UpdateRenderedMatrices_004EA600();
void BeginRender_005C3300(Camera_t* camera);
// @abi 0x005E3C10 void()
void CClouds_t_Render_005E3C10();
// @abi 0x005CF270 void()
void RenderSkybox_005CF270();
// @abi 0x005C5130 void()
void FindNearestFlaggedEntity_005C5130();
// @abi 0x005CD3E0 void(ecx)
void World_t_UpdatePortalVisibility_005CD3E0(World_t* self);
// @abi 0x005C3800 al(s0)
bool SetRenderPass_005C3800(int32_t pass);
void RenderWorld_00435616(Camera_t* camera);
// @abi 0x005C55B0 void()
void RenderEntities_005C55B0();
void RenderAlphaWorld_005C3390(Camera_t* camera);
void RenderTransparentEntities_005C3E80();
// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, int32_t value);
void RenderPlayer_005C32C0();
// @abi 0x005E4C80 void()
void CDecals_t_Render_005E4C80();
void NullStub_004E1150();
void ClearCurrentCamera_005B7720();
void RenderShadows_005C36D0();
// @abi 0x005B80D0 eax(ecx,s0)
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t a2);
void ClearTransparentList_005C5BD0();
// @abi 0x005E1810 void()
void CGlass_t_RenderShards_005E1810();
void Sub_005C3460(Camera_t* camera);
// @abi 0x00587AC0 eax()
FadedEntityRenderer_t* FadedEntityRenderer_t_GetInstance_00587AC0();
void FadedEntityRenderer_t_RenderAll_005879D0(FadedEntityRenderer_t* self);
void FadedEntityRenderer_t_InitLevel_005879C0(FadedEntityRenderer_t* self);
void FadedEntityRenderer_t_ClearPending_00587880(FadedEntityRenderer_t* self);
// @abi 0x005EFCD0 void()
void CVermin_t_Render_005EFCD0();
void RenderEffects_005C3430(Camera_t* camera);
// @abi 0x005F1F50 void()
void CRubbish_t_Render_005F1F50();
// @abi 0x005FD190 void(ecx)
void LureTrajectory_t_Render_005FD190(LureTrajectory_t* self);
// @abi 0x005E7660 void()
void CFogPatch_t_Render_005E7660();
// @abi 0x005F7060 void()
void CWeather_t_RenderRain_005F7060();
// @abi 0x005434E0 void()
void DrawCoronas_005434E0();
// @abi 0x0050C360 void()
void UpdateTargetMarker_0050C360();
void UpdateCrosshair_0053F700();
void Begin2DMode_0060CEA0();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();
// @abi 0x005B7440 void(ecx)
void ScreenSplatPool_t_Render_005B7440(ScreenSplatPool_t* self);
void CCoronas_t_Render_005EA2A0(Camera_t* camera);
void UpdateLightCones_005FB660();
void RenderLightCones_005FB6F0();
void Frontend_RenderFrame_00545B30(Camera_t* camera, int32_t offscreen);
void Sub_005C3470(Camera_t* camera);
void DrawFade_005C3A10();
void SetViewWindow_00522BD0(Camera_t* self, const Vec2* window);
void CCoronas_t_RemoveTemporary_005E8B80();
void EndLevel_005C2EC0(int32_t outcome);

// Restarting and unloading
// @abi 0x00515490 void(s0:b)
void SetCrawlEnabled_00515490(uint8_t enabled);
void CColourRamp_t_Restore_00606B60(word_t level);
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
// @abi 0x004362AB eax()
int32_t EndCutscene_004362AB();
// @abi 0x00590830 void(ecx)
void PlayerCamera_t_Reset_00590830(PlayerCamera_t* self);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
void HudManager_t_Reset_0055A320(HudManager_t* self);
// @abi 0x00547CC0 eax()
word_t SaveProfile_t_GetDifficulty_00547CC0();
void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self);
void RadarIcon_RemoveAll_0040DC53();
void SetDrugFilter_0053E4C0(int32_t enable);
void cAudioManager_ResetLevelSounds_004C4BB0(cAudioManager* self);
void cDMAudio_ResetTimers_004C5940();
void cDMAudio_StopAllMusic_004C5890();
// @abi 0x007D2B60 eax()
AmbientStreamManager_t* AmbientStreamManager_t_GetInstance_007D2B60();
void AmbientStreamManager_t_RestartCurrentStream_0043A2D0(AmbientStreamManager_t* self);
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB3B0 void(ecx)
void cSpeechManager_StopAll_004CB3B0(cSpeechManager* self);
// @abi 0x004CCC40 void(ecx)
void cSpeechManager_UnloadLevel_004CCC40(cSpeechManager* self);
// @abi 0x005CC2E0 void(s0)
void World_t_ClearCamera_005CC2E0(Camera_t* camera);
// @abi 0x005CC2C0 void(s0)
void World_t_SetCamera_005CC2C0(Camera_t* camera);
void ShutdownWorldLights_005C19A0();
// @abi 0x005CF6E0 void()
void World_t_ClearLightLists_005CF6E0();
void StreamedLevelSectorManager_Reset_00585D40(StreamedLevelSectorManager* self);
void DebugLines_Clear_0053D830();
void CGlass_t_Shutdown_005E2750();
void CGlass_t_DeletePanes_005E2720();
// @abi 0x0054D590 void()
void Map_Restart_0054D590();
void Map_Shutdown_0054C9D0();
void CDecals_t_Reinit_005E6180();
void CDecals_t_Shutdown_0042E95E();
void LureTrajectory_t_Reinit_005FC5F0(LureTrajectory_t* self);
void LureTrajectory_t_Reset_005FC5D0(LureTrajectory_t* self);
void CCoronas_t_Init_005E8820();
void CCoronas_t_RegisterLevelLights_005E9820();
void Inventory_Reset_0054C320();
void CWeather_t_RequestCoverCheck_005F56B0();
void CWeather_t_Shutdown_005F5690();
void ClearHeliPathsAndPoints_0053A6E0();
// @abi 0x004ECBB0 void()
void DestroyLevelEntities_004ECBB0();
void CEffectManager_t_ClearLevel_005F4660();
void FxManager_t_DestroyAllFxSystems_0057B920(FxManager_t* self);
void CWeaponManager_t_ClearActive_00605AC0();
void CWeaponManager_t_Shutdown_00605B40();
void DeleteSearchLights_005F9710();
void DeleteLightCones_005FC3D0();
void ShutdownCutscenes_005D08C0();
void InitCutscenes_005D06E0();
// @abi 0x005DFF70 void()
void DestroyAllManagers_005DFF70();
// @abi 0x00419650 void(s0:b)
void Graph_Term_00419650(bool freeNodes);
void AISystem_t_Shutdown_00569C80(AISystem_t* self);
void AISystem_t_Initialise_00569C00(AISystem_t* self);
// @abi 0x00403076 eax()
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
void EntityShadowManager_Shutdown_005BE2E0(EntityShadowManager* self);
void EntityShadowManager_InitLevel_005BE330(EntityShadowManager* self);
void CVermin_t_Shutdown_005F0020();
void CVermin_t_Init_005F0EA0();
void FollowCamera_t_ClearState_005CA8F0();
void FlushDeletedAnims_004AA840();
void ClearStore_00523CE0();
void Clock_t_Start_004B1820();
void Clock_t_ResetFrameCounters_007D2A70();
void Sub_0053E1A0();
// @abi 0x0042E162 eax()
LoadingBar_t* LoadingBar_t_GetInstance_0042E162();
// @abi 0x0041E6DE void(ecx,s0,s1)
void LoadingBar_t_DrawLoadingScreen_0041E6DE(LoadingBar_t* self, int32_t a2, int32_t a3);
void ResetHudForLevel_0053E1E0();
// @abi 0x00547BD0 void()
void Goals_Clear_00547BD0();
void Goals_RequestRefresh_0041CA06();
void LoadingScreen_Advance_0053E180();
// @abi 0x005C3250 eax(s0,s1:b)
int32_t LoadGraph_005C3250(const char* name, bool a2);
int32_t InitLevelEntities_004ECAF0(int32_t isFreshLoad);
void Graph_InitNodeLights_00417EF0();
// @abi 0x00416D90 void()
void Graph_ApplyObjectConnections_00416D90();
// @abi 0x004AA560 void()
void InitVision_004AA560();
// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool mainWorld);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void StartLevel_005B3680();
void CMhGlobalData_RestoreLevelStats_0056BCA0(CMhGlobalData* self);
int32_t InitLevelManager_005E0370(const char* levelName, int32_t restoreGlobals);
// @abi 0x005C1620 eax(s0)
int32_t InitWorldLights_005C1620(World_t* world);
void LevelSettings_t_ApplyClipPlanes_005C71D0(LevelSettings_t* self);
void ApplyControlSettingsToPlayer_0053E120();
void CPlayer_RestoreInventory_005A0DC0(CPlayer* self);
// @abi 0x00549490 eax(s0)
int32_t SetMessageScreen_00549490(int32_t screen);
// @abi 0x00580E30 eax()
void* GetHeap_00580E30();
void BspTriangleCheckInitialize_005CC340();
void UnloadLoadingTextures_0053E1B0();
void RestoreInventory_0056A720(SavedSlot_t* slots);
void InputState_t_ClearSticks_0056F380(InputState_t* self);
void ApplyCheatsToPlayer_0056F1B0();
void Sub_00541E80();
void cMusicManager_StopAll_004C5C90(cMusicManager* self);
void cMusicManager_ClearStreamNames_004C69A0(cMusicManager* self);
void cMusicManager_FreeStreamTags_007D5CA0(cMusicManager* self);
void Paths_ClearCashNames_0053CE10();
// @abi 0x007D5210 void(ecx)
void StreamSoundPool_t_ReleaseAll_007D5210(StreamSoundPool_t* self);
void cSampleManager_UnloadLevelBanks_007D68C0(cSampleManager* self);
// @abi 0x004031D8 eax()
LightChangeState* GetLightChangeState_004031D8();
// @abi 0x004202E6 eax()
int32_t AlwaysTrue_004202E6();
// @abi 0x004ECD90 void()
void ShutdownEntities_004ECD90();
void Grid_Clear_004E8820();
void Mem_Free_00580EF0(void* memory);
void ShutdownContactPools_004D0E30();
void ClearTextOverlays_00589150();
void UnloadLevelPrograms_005DF110();
void LevelSettings_t_Destruct_005C9A70(LevelSettings_t* self);
void ShutdownAnimGroups_007D1F60();
// @abi 0x007D1060 void()
void ShutdownVisionTargets_007D1060();
void World_t_Destroy_005CF8A0(World_t* world);
void MaterialAuxMap_t_DestroyAll_005C2BD0();
void CameraPath_t_DestroyAll_005CA180();
void MaterialManager_t_Shutdown_005BC690(MaterialManager_t* self);
void TextTable_t_Free_0056AC20(TextTable_t* self);
// @abi 0x005AF770 void(s0:b)
void Sub_005AF770(uint8_t a1);

// Settings files
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
char* String_t_Find_005FDBB0(String_t* self, const char* what);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005B6F40 eax(s0)
String_t* ReturnArgument_005B6F40(String_t* argument);
// @abi 0x0053CF10 eax()
String_t* Paths_GetLevelFolder_0053CF10();
// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
void CIniFileHandler_ReadBool_0053B2E0(CIniFileHandler* self, int32_t* result);
void CIniFileHandler_ReadBool2_0053B390(CIniFileHandler* self, bool* result);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
void CIniFileHandler_ReadByte4_0053B530(CIniFileHandler* self, uint8_t* a, uint8_t* b, uint8_t* c, uint8_t* d);
int32_t CWeather_t_ParseType_005F5BB0(String_t* name);
// Reads the setting if the key is one of its own; destroys the key itself.
// @abi 0x00570180 al(ecx,s0,s1:2)
bool PlayerConfig_t_ParseZoomHeadSetting_00570180(PlayerConfig_t* self, CIniFileHandler* ini, String_t key);
void LevelSettings_t_ParseArtFilter_005C78F0(LevelSettings_t* self, CIniFileHandler* ini);
void LevelSettings_t_ParseWeather_005C7690(LevelSettings_t* self, int32_t type, CIniFileHandler* ini);
void LevelSettings_t_ParseFogPatches_005C77C0(LevelSettings_t* self, CIniFileHandler* ini);
void LevelSettings_t_ParseFilters_005C7D40(LevelSettings_t* self, CIniFileHandler* ini);
// @abi 0x005C87E0 void(ecx,s0)
void LevelSettings_t_ParseCamSettings_005C87E0(LevelSettings_t* self, CIniFileHandler* ini);
void LevelSettings_t_ParseGlobalLightDirection_005C84B0(LevelSettings_t* self, CIniFileHandler* ini);
void LevelSettings_t_ParsePlayer_005C8650(LevelSettings_t* self, CIniFileHandler* ini);
void LevelSettings_t_ParseFx_005C9B10(LevelSettings_t* self, int32_t listIndex, CIniFileHandler* ini);
void LevelSettings_t_ParseSpotlightParams_005C8EC0(LevelSettings_t* self, CIniFileHandler* ini);

// Random effects
// @abi 0x005C95B0 eax(ecx,s0)
CollectableEffect_t* VectorAt_005C95B0(EffectVector* self, uint32_t index);
// @abi 0x005C9240 void()
void VectorXran_005C9240();
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
}

static bool LayerOn(uint32_t layer)
{
    return (g_RenderLayers_006D384C & layer) != 0;
}

static void RenderScenePass(Camera_t* camera, int32_t pass)
{
    if (SetRenderPass_005C3800(pass)) {
        RenderWorld_00435616(camera);
        RenderEntities_005C55B0();
        RenderAlphaWorld_005C3390(camera);
        RenderTransparentEntities_005C3E80();
    }
}

// Draws one frame of the level: world, entities, effects, the front end's 2D parts and the fade.
// With offscreen set the player is not updated and the scene is not ended.
// @fn 0x005C5C20 void(s0,s1:b)
extern "C" void Render_005C5C20(Camera_t* camera, bool offscreen)
{
    CharDamage_t_RenderSplats_005B9380(CharDamage_t_GetInstance_005B8D00());

    if (g_Player_00789490 != nullptr) {
        bool executionStarted = CPlayer_TryStartExecution_005A93B0(g_Player_00789490, true);
        bool clockStopped = g_Paused_0078949C != 0 || g_Unknown_0076E5B3;
        if (!offscreen && (!clockStopped || executionStarted) && g_Unknown_00758850 == 0.0f && g_Unknown_007894A4 == 0) {
            CPlayer* player = g_Player_00789490;
            if ((player->playerFlags & kPlayerFlag400) == 0) {
                if ((uint8_t)CPed_IsTimer1354Set_00428520(player) != 0) {
                    UpdateLookAtEntity_005B1170(player);
                } else {
                    Process_0042B786(player);
                }
            }
        }
    }

    g_FrameCounter_00697ED4++;
    if (g_FrameCounter_00697ED4 > kMaxFrameCounter) {
        g_FrameCounter_00697ED4 = 0;
    }

    if (g_GameState_006D3834 != kGameStatePlaying && AT(uint8_t, &g_CutsceneCamera_0077E640, 0x0) != 0) {
        ClearScreens_005C3700();
        return;
    }
    if (g_0076F860 != 0) {
        Sub_005AF790();
        EndScene_005C34B0(g_FrontendCamera_0075B6F0);
        RenderPostEffects_00605EF0(false);
        return;
    }

    bool updatePlayerAgain = false;
    if (!offscreen) {
        g_MayAskPlayerUpdate_0076F4FE = true;
        if (g_ExtraPlayerUpdate_0076F4FD) {
            updatePlayerAgain = true;
            Process_0042B786(g_Player_00789490);
            g_ExtraPlayerUpdate_0076F4FD = false;
            g_MayAskPlayerUpdate_0076F4FE = false;
        }
    }

    SetGameViewWindow_005C3A70();
    SetupCameraView_005C34C0(camera);
    if (g_Paused_0078949C == 0 && !g_Unknown_0076E5B3 && g_LevelSettings_00789510.enableSfx != 0) {
        float delta = GetFrameDelta_004892F0();
        Fx_t_Update_00572B80(g_Camera_00789488, delta);
    }
    UpdateRenderedMatrices_004EA600();
    CharDamage_t_Update_005BB160(CharDamage_t_GetInstance_005B8D00());

    BeginRender_005C3300(camera);
    if (LayerOn(LAYER_CLOUDS)) {
        CClouds_t_Render_005E3C10();
    }
    if (LayerOn(LAYER_SKYBOX)) {
        RenderSkybox_005CF270();
    }
    FindNearestFlaggedEntity_005C5130();
    if (g_World_0078947C != nullptr) {
        World_t_UpdatePortalVisibility_005CD3E0(g_World_0078947C);
    }
    RenderScenePass(camera, 1);
    RenderScenePass(camera, 2);
    SetRenderPass_005C3800(0);
    if (LayerOn(LAYER_PLAYER)) {
        SetRenderState_0060BFC0(RENDER_STATE_C, 1);
        RenderPlayer_005C32C0();
    }
    if (LayerOn(LAYER_DECALS)) {
        CDecals_t_Render_005E4C80();
    }
    if (LayerOn(LAYER_STUB)) {
        NullStub_004E1150();
    }
    ClearCurrentCamera_005B7720();
    if (LayerOn(LAYER_SHADOWS)) {
        RenderShadows_005C36D0();
    }

    Camera_t_BeginScene_005B80D0(camera, 0);
    RenderScenePass(camera, 3);
    SetRenderPass_005C3800(0);
    ClearTransparentList_005C5BD0();
    if (LayerOn(LAYER_GLASS)) {
        CGlass_t_RenderShards_005E1810();
    }
    Sub_005C3460(camera);
    SetRenderState_0060BFC0(RENDER_STATE_SRC_BLEND, 5);
    SetRenderState_0060BFC0(RENDER_STATE_DEST_BLEND, 6);
    SetRenderState_0060BFC0(RENDER_STATE_8, 1);
    SetRenderState_0060BFC0(RENDER_STATE_6, 1);
    SetRenderState_0060BFC0(RENDER_STATE_C, 1);
    SetRenderState_0060BFC0(RENDER_STATE_E, 1);
    FadedEntityRenderer_t_RenderAll_005879D0(FadedEntityRenderer_t_GetInstance_00587AC0());

    if (g_LevelSettings_00789510.enableRats != 0 && LayerOn(LAYER_VERMIN)) {
        CVermin_t_Render_005EFCD0();
    }
    if (g_LevelSettings_00789510.enableSfx != 0 && LayerOn(LAYER_EFFECTS)) {
        RenderEffects_005C3430(camera);
    }
    if (g_LevelSettings_00789510.enableRubbish != 0 && LayerOn(LAYER_RUBBISH)) {
        CRubbish_t_Render_005F1F50();
    }
    if (LayerOn(LAYER_LURE_TRAJECTORY)) {
        LureTrajectory_t_Render_005FD190(&g_LureTrajectory_007970A8);
    }
    if (g_LevelSettings_00789510.enableFogPatches != 0 && LayerOn(LAYER_FOG_PATCHES)) {
        CFogPatch_t_Render_005E7660();
    }
    if (g_LevelSettings_00789510.enableWeather != 0 && LayerOn(LAYER_RAIN)) {
        CWeather_t_RenderRain_005F7060();
    }
    if (LayerOn(LAYER_CORONAS)) {
        DrawCoronas_005434E0();
    }
    if (LayerOn(LAYER_TARGET_MARKER)) {
        UpdateTargetMarker_0050C360();
    }
    UpdateCrosshair_0053F700();

    Begin2DMode_0060CEA0();
    if (LayerOn(LAYER_SCREEN_SPLATS)) {
        ScreenSplatPool_t_Render_005B7440(&g_ScreenSplatPool_0077D788);
    }
    End2DMode_0060CEB0();
    Begin2DMode_0060CEA0();
    CCoronas_t_Render_005EA2A0(camera);
    End2DMode_0060CEB0();

    Camera_t_BeginScene_005B80D0(camera, 0);
    UpdateLightCones_005FB660();
    if (LayerOn(LAYER_LIGHT_CONES)) {
        RenderLightCones_005FB6F0();
    }
    ClearCurrentCamera_005B7720();
    if (g_AppState_006EC990 == 4) {
        RenderPostEffects_00605EF0(true);
    }

    Begin2DMode_0060CEA0();
    Frontend_RenderFrame_00545B30(camera, 1);
    Sub_005C3470(camera);
    DrawFade_005C3A10();
    End2DMode_0060CEB0();
    if (!offscreen) {
        EndScene_005C34B0(camera);
    }
    SetViewWindow_00522BD0(camera, &g_ViewWindow_007894C0);
    CCoronas_t_RemoveTemporary_005E8B80();
    if (!offscreen && updatePlayerAgain) {
        Process_0042B786(g_Player_00789490);
    }

    g_0076F67C = 0;
    if (g_EndLevelAfterFrame_007894B6) {
        EndLevel_005C2EC0(kLevelOutcomeCompleted);
        g_Unknown_0075B0F4 = 0;
    }
}

// Moves the loading bar on. The original also passes the camera and the name of the step that
// follows, but the function no longer uses them.
static void LoadingStep(const char* /*name*/)
{
    LoadingScreen_Advance_0053E180();
}

// Restarts the loaded level: throws away everything that belongs to the running game, then sets it
// all up again. Returns 0 if the graph cannot be loaded.
// @fn 0x005C60B0 eax()
extern "C" int32_t ResetLevel_005C60B0()
{
    SetCrawlEnabled_00515490(0);
    CColourRamp_t_Restore_00606B60(0);
    EndCutscene_004362AB();
    PlayerCamera_t_Reset_00590830(&g_PlayerCamera_0076F240);
    g_Unknown_006E5FC8 = 15.0f;
    FadedEntityRenderer_t_InitLevel_005879C0(FadedEntityRenderer_t_GetInstance_00587AC0());
    HudManager_t_Reset_0055A320(HudManager_t_GetInstance_0041CD6C());
    NullStub_004E1150();
    g_InlineColoursEnabled_006A320C = (uint32_t)SaveProfile_t_GetDifficulty_00547CC0() == 0;
    ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
    RadarIcon_RemoveAll_0040DC53();
    ClearTransparentList_005C5BD0();
    SetDrugFilter_0053E4C0(0);
    g_MarkerTarget_00758708 = nullptr;
    g_0076F4BD = 0;
    cAudioManager_ResetLevelSounds_004C4BB0(&g_AudioManager_006EE908);
    cDMAudio_ResetTimers_004C5940();
    cDMAudio_StopAllMusic_004C5890();
    AmbientStreamManager_t_RestartCurrentStream_0043A2D0(AmbientStreamManager_t_GetInstance_007D2B60());
    cSpeechManager_StopAll_004CB3B0(cSpeechManager_GetInstance_004CB2A0());

    if (g_World_0078947C != nullptr) {
        World_t_ClearCamera_005CC2E0(g_Camera_00789488);
        ShutdownWorldLights_005C19A0();
        World_t_ClearLightLists_005CF6E0();
    }
    if (g_IsLevelStreamed_00789461) {
        StreamedLevelSectorManager_Reset_00585D40(g_SectorManager_00789464);
    }
    DebugLines_Clear_0053D830();
    CGlass_t_Shutdown_005E2750();
    Map_Restart_0054D590();
    CDecals_t_Reinit_005E6180();
    LureTrajectory_t_Reinit_005FC5F0(&g_LureTrajectory_007970A8);
    CCoronas_t_Init_005E8820();
    Inventory_Reset_0054C320();
    CWeather_t_RequestCoverCheck_005F56B0();
    CWeather_t_Shutdown_005F5690();
    ClearHeliPathsAndPoints_0053A6E0();
    DestroyLevelEntities_004ECBB0();
    CEffectManager_t_ClearLevel_005F4660();
    FxManager_t_DestroyAllFxSystems_0057B920(&g_FxManager_0076BF38);
    CWeaponManager_t_ClearActive_00605AC0();
    DeleteSearchLights_005F9710();
    DeleteLightCones_005FC3D0();
    ShutdownCutscenes_005D08C0();
    DestroyAllManagers_005DFF70();
    Graph_Term_00419650(false);
    g_GraphLoaded_0078948C = 0;
    AISystem_t_Shutdown_00569C80(&g_AISystem_0075F720);
    EntityShadowManager_Shutdown_005BE2E0(EntityShadowManager_GetInstance_00403076());
    CharDamage_t_GetInstance_005B8D00();
    NullStub_004E1150();
    CVermin_t_Shutdown_005F0020();
    FollowCamera_t_ClearState_005CA8F0();
    NullStub_004E1150();
    FlushDeletedAnims_004AA840();
    ClearStore_00523CE0();

    void* platform = g_GameApp_0079E700->platform;
    CallThis<void>(VFUNC(platform, 0x14), platform);
    Clock_t_Start_004B1820();
    Clock_t_ResetFrameCounters_007D2A70();
    platform = g_GameApp_0079E700->platform;
    CallThis<void>(VFUNC(platform, 0x10), platform);

    Sub_0053E1A0();
    LoadingBar_t_DrawLoadingScreen_0041E6DE(LoadingBar_t_GetInstance_0042E162(), 0, 0);
    Sub_0053E1A0();
    g_LoadingStep_0075B85C = 0;
    g_LoadingSteps_0075B858 = 18;
    g_LevelEnded_007894AC = 0;
    ResetHudForLevel_0053E1E0();
    Goals_Clear_00547BD0();

    LoadingStep("");
    LoadingStep("Set up AI");
    AISystem_t_Initialise_00569C00(&g_AISystem_0075F720);
    LoadingStep("LoadGraph");
    CVermin_t_Init_005F0EA0();
    if (LoadGraph_005C3250(g_GraphName_007595A4.text, false) == 0) {
        return 0;
    }
    LoadingStep("Entity Man : Init Instances");
    InitLevelEntities_004ECAF0(0);
    LoadingStep("Graph Darkness Calc");
    Graph_InitNodeLights_00417EF0();
    LoadingStep("Flock Man Init");
    g_Player_00789490 = g_PlayerEntity_0075752C;
    InitVision_004AA560();
    g_VisionLightBias_006EB034 = 0.0f;

    // The camera starts in the middle of the world.
    const World_t* world = GetWorld_005C31C0(false);
    const float* boxMin = world->boxMin;
    const float* boxMax = world->boxMax;
    Vec4 halfSize;
    halfSize.x = (float)(((double)boxMax[0] - boxMin[0]) * 0.5);
    halfSize.y = (float)(((double)boxMax[1] - boxMin[1]) * 0.5);
    halfSize.z = (float)(((double)boxMax[2] - boxMin[2]) * 0.5);
    halfSize.w = 0.0f;
    Vec4 corner = {boxMin[0], boxMin[1], boxMin[2], boxMin[3]};
    Vec3_Add_0060D800(((Frame_t*)g_Camera_00789488->frame)->local.m[3], &corner, &halfSize);
    Frame_t_MarkDirty_005C0820((Frame_t*)g_Camera_00789488->frame);

    Graph_ApplyObjectConnections_00416D90();
    LoadingStep("CutScene init");
    InitCutscenes_005D06E0();
    LoadingStep("Script Manager Init");
    StartLevel_005B3680();
    CMhGlobalData_RestoreLevelStats_0056BCA0(&g_GlobalData_007604AC);
    InitLevelManager_005E0370(g_LevelName_007895E4.text, 1);
    LoadingStep("Scene Level Load Complete");
    LoadingStep("Entity Manager : Init Archetypes");
    LoadingStep("Init the light flare FX @ reset");
    CCoronas_t_RegisterLevelLights_005E9820();
    LoadingStep("Lets Play!");
    Camera_t* camera = g_Camera_00789488;
    GetWorld_005C31C0(true);
    World_t_SetCamera_005CC2C0(camera);
    LoadingStep("init world lights");
    InitWorldLights_005C1620(g_World_0078947C);
    NullStub_004E1150();
    LevelSettings_t_ApplyClipPlanes_005C71D0(&g_LevelSettings_00789510);
    ApplyControlSettingsToPlayer_0053E120();
    LoadingStep("create player inventory");
    CPlayer_RestoreInventory_005A0DC0(g_Player_00789490);
    g_LevelOutcome_006D3830 = kLevelOutcomePlaying;
    SetMessageScreen_00549490(0);

    CPlayer* player = g_Player_00789490;
    g_Unknown_0075D050 = 0;
    AT(int32_t, player, 0x10FC) = 0;  // time the level ended
    AT(int32_t, player, 0x10F8) = 0;  // time from which play time is counted
    AT(int32_t, g_Player_00789490, 0x10F8) = g_ClockPrevTimeMs_006ECE58;

    GetHeap_00580E30();
    NullStub_004E1150();
    Clock_t_ResetFrameCounters_007D2A70();
    LoadingStep("BSPTriangleCheckInitialize");
    BspTriangleCheckInitialize_005CC340();
    g_WorldLightChanged_0075B77C = 1;
    LoadingStep("EntityShadowManager::getInstance().InitLevel()");
    EntityShadowManager_InitLevel_005BE330(EntityShadowManager_GetInstance_00403076());

    bool clearPlayer = true;
    if (g_ContinueSavedLevel_0075B71C != 0 || AT(int32_t, g_SaveProfile_007604B0, 0x5827C) != 0) {
        clearPlayer = false;
    }
    CharDamage_t_Reset_005B9840(CharDamage_t_GetInstance_005B8D00(), clearPlayer);
    Goals_RequestRefresh_0041CA06();
    LoadingStep("level loading: rest");
    UnloadLoadingTextures_0053E1B0();
    if (g_ContinueSavedLevel_0075B71C != 0) {
        RestoreInventory_0056A720(&AT(SavedSlot_t, g_SaveProfile_007604B0, kSavedInventoryOffset));
    }
    InputState_t_ClearSticks_0056F380(&g_InputState_0076BE7C);
    g_MouseDelta_0076BE64.y = 0.0f;
    g_MouseButtons_0076BE6C = 0;
    g_MouseDelta_0076BE64.x = 0.0f;
    ApplyCheatsToPlayer_0056F1B0();

    CColourRamp_t_Restore_00606B60(3);
    CColourRamp_t_PushRamp_00606B80(RAMP_LEVEL_BASE, g_LevelSettings_00789510.baseRampTexture.text,
                                    g_LevelSettings_00789510.baseRampRow, 0.0f);
    CColourRamp_t_PushRamp_00606B80(RAMP_LEVEL_BOOKEND, g_LevelSettings_00789510.bookendRampTexture.text,
                                    g_LevelSettings_00789510.bookendRampRow, 0.0f);
    return 1;
}

// Empties a vector and frees its storage.
static void ReleaseVector(PointerVector* vector)
{
    void** storage = vector->begin;
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacityEnd = nullptr;
    if (storage != nullptr) {
        Mem_Free_00580EF0(storage);
    }
}

// Throws away the loaded level with everything in it.
// @fn 0x005C6DD0 void()
extern "C" void UnloadLevel_005C6DD0()
{
    Sub_00541E80();
    ClearScreens_005C3700();
    cMusicManager_StopAll_004C5C90(&g_MusicManager_006FC1B8);
    g_MarkerTarget_00758708 = nullptr;
    g_0076F4BD = 0;
    String_t_Dtor_005FDB40(&g_LevelName_007895E4);
    cAudioManager_ResetLevelSounds_004C4BB0(&g_AudioManager_006EE908);
    cDMAudio_ResetTimers_004C5940();
    cMusicManager_ClearStreamNames_004C69A0(&g_MusicManager_006FC1B8);
    NullStub_004E1150();
    Paths_ClearCashNames_0053CE10();
    if (g_SpeechManager_006FCC90 != nullptr) {
        cSpeechManager_StopAll_004CB3B0(cSpeechManager_GetInstance_004CB2A0());
    }
    StreamSoundPool_t_ReleaseAll_007D5210(&g_StreamSoundPool_006F9D98);
    cMusicManager_FreeStreamTags_007D5CA0(&g_MusicManager_006FC1B8);
    if (g_GameState_006D3834 == kGameStatePlaying) {
        if (g_SpeechManager_006FCC90 != nullptr) {
            cSpeechManager_UnloadLevel_004CCC40(cSpeechManager_GetInstance_004CB2A0());
        }
        cSampleManager_UnloadLevelBanks_007D68C0(&g_SampleManager_006FC2E0);
    }

    FadedEntityRenderer_t_InitLevel_005879C0(FadedEntityRenderer_t_GetInstance_00587AC0());
    GetLightChangeState_004031D8()->flag = false;
    AlwaysTrue_004202E6();
    if (g_World_0078947C != nullptr) {
        World_t_ClearCamera_005CC2E0(g_Camera_00789488);
    }
    ShutdownEntities_004ECD90();
    Grid_Clear_004E8820();
    FadedEntityRenderer_t_ClearPending_00587880(FadedEntityRenderer_t_GetInstance_00587AC0());
    void* object = g_Unknown_00789474;
    if (object != nullptr) {
        NullStub_004E1150();
        Mem_Free_00580EF0(object);
    }
    g_Unknown_00789474 = nullptr;
    CWeaponManager_t_Shutdown_00605B40();
    ShutdownContactPools_004D0E30();
    ShutdownCutscenes_005D08C0();
    ClearTextOverlays_00589150();
    UnloadLevelPrograms_005DF110();
    DestroyAllManagers_005DFF70();
    if (g_StreamedAnimationManager_00789470 != nullptr) {
        CallThis<void>(VFUNC(g_StreamedAnimationManager_00789470, 0x0), g_StreamedAnimationManager_00789470, 1);  // delete
        g_StreamedAnimationManager_00789470 = nullptr;
    }
    FlushDeletedAnims_004AA840();
    LevelSettings_t_Destruct_005C9A70(&g_LevelSettings_00789510);
    ShutdownAnimGroups_007D1F60();
    g_VisionLightBias_006EB034 = 0.0f;
    ShutdownVisionTargets_007D1060();
    Graph_Term_00419650(true);
    g_GraphLoaded_0078948C = 0;
    CEffectManager_t_ClearLevel_005F4660();
    AISystem_t_Shutdown_00569C80(&g_AISystem_0075F720);

    // Only the second world's pointer is cleared.
    ShutdownWorldLights_005C19A0();
    World_t_Destroy_005CF8A0(g_World_0078947C);
    World_t_Destroy_005CF8A0(g_AlphaWorld_00789484);
    World_t_Destroy_005CF8A0(g_SecondWorld_00789480);
    StreamedLevelSector* sector = g_LevelSector_00789468;
    g_SecondWorld_00789480 = nullptr;
    if (sector != nullptr) {
        CallThis<void>(VFUNC(sector, 0x0), sector, 1);  // delete
        g_LevelSector_00789468 = nullptr;
    }

    DebugLines_Clear_0053D830();
    CGlass_t_DeletePanes_005E2720();
    Map_Shutdown_0054C9D0();
    CDecals_t_Shutdown_0042E95E();
    LureTrajectory_t_Reset_005FC5D0(&g_LureTrajectory_007970A8);
    DeleteSearchLights_005F9710();
    DeleteLightCones_005FC3D0();
    RadarIcon_RemoveAll_0040DC53();
    ClearHeliPathsAndPoints_0053A6E0();
    MaterialAuxMap_t_DestroyAll_005C2BD0();
    NullStub_004E1150();
    CWeather_t_Shutdown_005F5690();
    FxManager_t_DestroyAllFxSystems_0057B920(&g_FxManager_0076BF38);
    CameraPath_t_DestroyAll_005CA180();
    MaterialManager_t_Shutdown_005BC690(&g_MaterialTypes_0077E918);
    EntityShadowManager_Shutdown_005BE2E0(EntityShadowManager_GetInstance_00403076());
    CharDamage_t_GetInstance_005B8D00();
    NullStub_004E1150();
    TextTable_t_Free_0056AC20(&g_TextTable_0075FC94);
    TextTable_t_Free_0056AC20(&g_TextTable_0075FC8C);
    FollowCamera_t_ClearState_005CA8F0();
    NullStub_004E1150();
    NullStub_004E1150();
    Sub_005AF770(1);
    g_MostShadowTriangles_00699340 = -1;
    CColourRamp_t_Restore_00606B60(0);
    ClearTransparentList_005C5BD0();
    ReleaseVector(&g_RenderQueueA_007894C8);
    ReleaseVector(&g_RenderQueueB_007895BC);
    ReleaseVector(&g_RenderQueueC_007894E4);
}

// Reads the [DEFAULT_SETTINGS] section: fog, clip planes, ambient light, weather and colour ramps.
// @fn 0x005C7230 void(ecx,s0)
extern "C" void LevelSettings_t_ParseDefaultSettings_005C7230(LevelSettings_t* self, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    auto is = [&key](const char* name) { return String_t_Equals_005FDA80(&key, name); };

    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        uint8_t unusedAlpha;
        if (is("FOG_COLOUR")) {
            CIniFileHandler_ReadByte4_0053B530(ini, &self->fogColour[0], &self->fogColour[1], &self->fogColour[2],
                                               &self->fogColour[3]);
        } else if (is("FOG_TYPE")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &key);
            if (is("LINEAR")) {
                self->fogType = FOG_LINEAR;
            } else if (is("EXP")) {
                self->fogType = FOG_EXP;
            } else if (is("EXP2")) {
                self->fogType = FOG_EXP2;
            }
        } else if (is("FOG_DENSITY")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->fogDensity);
        } else if (is("FOG_START")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->fogStart);
        } else if (is("NEAR_CLIP")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->nearClip);
        } else if (is("FAR_CLIP")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->farClip);
        } else if (is("ALPHA_BSP_DEPTH_OFFSET")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->alphaBspDepthOffset);
        } else if (is("AMBIENT")) {
            uint8_t red, green, blue, alpha;
            CIniFileHandler_ReadByte4_0053B530(ini, &red, &green, &blue, &alpha);
            self->ambient[0] = (float)(red / 255.0);
            self->ambient[1] = (float)(green / 255.0);
            self->ambient[2] = (float)(blue / 255.0);
            self->ambient[3] = (float)(alpha / 255.0);
        } else if (is("STARTUP_WEATHER")) {
            String_t name;
            String_t_String_t_005FDA60(&name);
            CIniFileHandler_ReadString_0053B8F0(ini, &name);
            int32_t type = CWeather_t_ParseType_005F5BB0(&name);
            if (type != -1) {
                g_WeatherType_00796178 = (int16_t)type;
                g_OldWeatherType_00796134 = (int16_t)type;
            }
            String_t_Dtor_005FDB40(&name);
        } else if (is("RAIN_STRENGTH")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_RainStrength_006D8D34);
        } else if (is("RAIN_COL")) {
            CIniFileHandler_ReadByte4_0053B530(ini, &g_RainColour_006D8D58[0], &g_RainColour_006D8D58[1],
                                               &g_RainColour_006D8D58[2], &unusedAlpha);
        } else if (is("RAIN_ANGLE")) {
            CIniFileHandler_ReadFloat2_0053B4C0(ini, &g_RainAngleBase_0079626C, &g_RainAngleSpread_006D8D5C);
        } else if (is("RAIN_FX")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &g_RainFxName_0079684C);
        } else if (is("PORTAL_COLOR")) {
            CIniFileHandler_ReadByte4_0053B530(ini, &g_PortalColour_006B33A0[0], &g_PortalColour_006B33A0[1],
                                               &g_PortalColour_006B33A0[2], &unusedAlpha);
        } else if (is("PORTAL_FADETIME")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_SectorEntityTimeoutMs_006B33A4);
        } else if (is("HELI_ALERT_DIST")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->heliAlertDistance);
        } else if (is("BASE_RAMP_TEXTURE")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &self->baseRampTexture);
        } else if (is("BASE_RAMP_ROW")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &self->baseRampRow);
        } else if (is("BOOKEND_RAMP_TEXTURE")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &self->bookendRampTexture);
        } else if (is("BOOKEND_RAMP_ROW")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &self->bookendRampRow);
        } else if (is("HIDE_RAMP_TEXTURE")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &self->hideRampTexture);
        } else if (is("HIDE_RAMP_ROW")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &self->hideRampRow);
        } else if (is("HIDE_RAMP_IN_TIME")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->hideRampInTime);
        } else if (is("HIDE_RAMP_OUT_TIME")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->hideRampOutTime);
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Reads the [GLOBAL_SETTINGS] section: which parts of the game the level uses.
// @fn 0x005C7AB0 void(ecx,s0)
extern "C" void LevelSettings_t_ParseGlobalSettings_005C7AB0(LevelSettings_t* self, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    auto is = [&key](const char* name) { return String_t_Equals_005FDA80(&key, name); };

    self->enableSafezoneCheck = 1;
    self->audioBoostLevel = 0;
    self->headSwap = 0;
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (is("ENABLE_NOISE")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableNoise);
        } else if (is("ENABLE_RATS")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableRats);
        } else if (is("ENABLE_RUBBISH")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableRubbish);
        } else if (is("ENABLE_WEATHER")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableWeather);
        } else if (is("ENABLE_CLOUDS")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableClouds);
        } else if (is("ENABLE_STARS")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableStars);
        } else if (is("ENABLE_FOG_PATCHES")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableFogPatches);
        } else if (is("ENABLE_FOG")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableFog);
        } else if (is("ENABLE_SFX")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableSfx);
        } else if (is("ENABLE_SAFEZONE_CHECK")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableSafezoneCheck);
        } else if (is("HEAD_SWAP")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &self->headSwap);
        } else if (is("SCARES")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &self->scares);
        } else {
            String_t keyCopy;  // destroyed by the callee
            String_t_String_t_005FDE20(&keyCopy, &key);
            if (PlayerConfig_t_ParseZoomHeadSetting_00570180(&g_PlayerConfig_0076E608, ini, keyCopy)) {
                continue;
            }
            if (is("AUDIO_BOOST_LEVEL")) {
                CIniFileHandler_ReadInt_0053B6D0(ini, &self->audioBoostLevel);
            } else if (is("THREAT_LEVEL_ANGLE_MULTIPLIER")) {
                CIniFileHandler_ReadFloat_0053B260(ini, &g_TargetAngleWeight_006CFCA4);
            } else if (is("GUN_REACTION_DELAY")) {
                CIniFileHandler_ReadInt_0053B6D0(ini, &self->gunReactionDelay);
            }
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Reads the [VIDEO_EFFECT_SETTINGS] section: the video tape look, the execution colour ramp and the
// bookend models. All of it goes to globals.
// @fn 0x005C7F60 void(ecx,s0)
extern "C" void LevelSettings_t_ParseVideoEffectSettings_005C7F60(LevelSettings_t* /*self, unused*/, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    auto is = [&key](const char* name) { return String_t_Equals_005FDA80(&key, name); };

    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (is("RENDER_PIXELS")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderPixels_006D8EE8);
        } else if (is("PIXEL_INTENSITY")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_PixelIntensity_006D8EEC);
        } else if (is("PIXEL_ALPHA")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_PixelAlpha_006D8EF0);
        } else if (is("SCANLINE_ALPHA")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_ScanlineAlpha_006D8EF4);
        } else if (is("LINE_NOISE_AMOUNT")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_LineNoiseAmount_006D8F14);
        } else if (is("RENDER_BORDER")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderBorder_006D8EE9);
        } else if (is("BORDER_RADIUS")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_BorderRadius_006D8EF8);
        } else if (is("BORDER_CENTER_X")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_BorderCentreX_006D8EFC);
        } else if (is("BORDER_CENTER_Y")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_BorderCentreY_006D8F00);
        } else if (is("RENDER_COLOR_SHIFT")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderColourShift_006D8EEA);
        } else if (is("COLOR_SHIFT_PROBABILITY")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_ColourShiftProbability_006D8F04);
        } else if (is("COLOR_SHIFT_RED")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_ColourShiftRed_006D8F08);
        } else if (is("COLOR_SHIFT_GREEN")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_ColourShiftGreen_006D8F0C);
        } else if (is("COLOR_SHIFT_BLUE")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_ColourShiftBlue_006D8F10);
        } else if (is("RENDER_COLOR_NOISE")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderColourNoise_006D8EEB);
        } else if (is("COLOR_NOISE_AMOUNT")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_ColourNoiseAmount_006D8F18);
        } else if (is("COLOR_NOISE_PROBABILITY")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_ColourNoiseProbability_006D8F1C);
        } else if (is("RENDER_GHOST_IMAGE")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderGhostImage_006D8F20);
        } else if (is("GHOST_IMAGE_ALPHA")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_GhostImageAlpha_006D8F24);
        } else if (is("GHOST_IMAGE_SNAP_PROBABILITY")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_GhostImageSnapProbability_006D8F28);
        } else if (is("GHOST_IMAGE_SPEED")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_GhostImageSpeed_006D8F2C);
        } else if (is("RENDER_VSYNC_EFFECT")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderVsyncEffect_006D8F21);
        } else if (is("VSYNC_EFFECT_PROBABILITY")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_VsyncEffectProbability_006D8F30);
        } else if (is("VSYNC_EFFECT_MAX_OFFSET")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_VsyncEffectMaxOffset_006D8F34);
        } else if (is("VSYNC_EFFECT_MIN_SPEED")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_VsyncEffectMinSpeed_006D8F38);
        } else if (is("VSYNC_EFFECT_MAX_SPEED")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_VsyncEffectMaxSpeed_006D8F3C);
        } else if (is("RENDER_VSYNC_EFFECT_IN_INTRO")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &g_RenderVsyncEffectInIntro_006D8F22);
        } else if (is("EXECUTION_COLRAMP_TEXTURE")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &g_ExecutionRampTexture_00797718);
        } else if (is("EXECUTION_COLRAMP_FLASH_TIMES")) {
            CIniFileHandler_ReadVec3_0053B490(ini, &g_ExecutionRampFlashTimes_006D8F48[0], &g_ExecutionRampFlashTimes_006D8F48[1],
                                              &g_ExecutionRampFlashTimes_006D8F48[2]);
        } else if (is("EXECUTION_COLRAMP_FADE_TIME")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_ExecutionRampFadeOut_006D8F44);
        } else if (is("BOOKEND_CUTSCENE_OBJECT")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &g_BookendExecutionNamesB_007976E8[0]);
        } else if (is("BOOKEND_CUTSCENE_ANIM")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &g_BookendExecutionNamesA_007976D8[0]);
        } else if (is("BOOKEND_CUTSCENE_OFFSET")) {
            Vec4* offset = &g_BookendExecutionVectors_007976F8[0];
            CIniFileHandler_ReadVec3_0053B490(ini, &offset->x, &offset->y, &offset->z);
        } else if (is("BOOKEND_EXECUTION_OBJECT")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &g_BookendExecutionNamesB_007976E8[1]);
        } else if (is("BOOKEND_EXECUTION_ANIM")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &g_BookendExecutionNamesA_007976D8[1]);
        } else if (is("BOOKEND_EXECUTION_OFFSET")) {
            Vec4* offset = &g_BookendExecutionVectors_007976F8[1];
            CIniFileHandler_ReadVec3_0053B490(ini, &offset->x, &offset->y, &offset->z);
        }
    }
    String_t_Dtor_005FDB40(&key);
}

static int32_t CountEffects(const EffectVector* list)
{
    if (list->begin == nullptr) {
        return 0;
    }
    return (int32_t)((const uint8_t*)list->end - (const uint8_t*)list->begin) / (int32_t)sizeof(CollectableEffect_t);
}

// vector::operator[] with the library's checks, as the compiler inlined it here.
static CollectableEffect_t* EffectAt(const EffectVector* list, uint32_t index)
{
    CollectableEffect_t* begin = list->begin;
    CollectableEffect_t* end = list->end;
    if ((uint32_t)CountEffects(list) <= index) {
        VectorXran_005C9240();  // throws std::out_of_range, never returns
    }
    if (begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    CollectableEffect_t* effect = begin + index;
    if (effect > list->end || effect < list->begin) {
        _invalid_parameter_noinfo_00618954();
    }
    if (effect >= list->end) {
        _invalid_parameter_noinfo_00618954();
    }
    return effect;
}

// Picks an effect from one of the three lists at random, weighted by the effects' probabilities.
// Returns null if the list is empty.
// @fn 0x005C96E0 eax(ecx,s0)
extern "C" CollectableEffect_t* LevelSettings_t_PickRandomFx_005C96E0(LevelSettings_t* self, int32_t kind)
{
    if (CountEffects((EffectVector*)self->fxLists + kind) == 0) {
        return nullptr;
    }

    float total = 0.0f;
    for (uint32_t i = 0; i < (uint32_t)CountEffects((EffectVector*)self->fxLists + kind); i++) {
        total = (float)((double)VectorAt_005C95B0((EffectVector*)self->fxLists + kind, i)->probability + total);
    }

    float remaining = (float)((double)RandomFloat_00401040() * total);
    for (uint32_t i = 0; i < (uint32_t)CountEffects((EffectVector*)self->fxLists + kind); i++) {
        float probability = EffectAt((EffectVector*)self->fxLists + kind, i)->probability;
        if (probability > remaining || remaining <= 0.0f) {
            return EffectAt((EffectVector*)self->fxLists + kind, i);
        }
        remaining = (float)((double)remaining - probability);
    }
    return nullptr;
}

// Reads a settings file, either the one shared by all levels or the current level's own.
// Returns 0 if it cannot be opened.
// @fn 0x005C9B50 eax(ecx,s0:b)
extern "C" int32_t LevelSettings_t_ParseFile_005C9B50(LevelSettings_t* self, bool globalFile)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    String_t section;
    String_t unused;
    String_t path;
    String_t_String_t_005FDDF0(&section, kKeyCapacity);
    String_t_String_t_005FDDF0(&unused, kKeyCapacity);
    String_t_String_t_005FDA60(&path);

    if (globalFile) {
        String_t_AssignString_005FDD40(&path, ReturnArgument_005B6F40(&g_GlobalFolder_007597AC));
        String_t_AppendString_005FE050(&path, &g_GlobalSettingsFile_0075968C);
    } else {
        String_t_AssignString_005FDD40(&path, Paths_GetLevelFolder_0053CF10());
        String_t_AppendString_005FE050(&path, &g_LevelSettingsFile_007596BC);
    }

    int32_t opened = 0;
    if (CIniFileHandler_Open_0053BDE0(ini, &path, 0)) {
        auto is = [&section](const char* name) { return String_t_Equals_005FDA80(&section, name); };

        while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
            if (is("CLOUDY") || is("RAINY") || is("THUNDERSTORM") || is("FOGGY") || is("CLEAR") || is("WINDY") ||
                is("THUNDERNORAIN")) {
                int32_t type = CWeather_t_ParseType_005F5BB0(&section);
                LevelSettings_t_ParseWeather_005C7690(self, type, ini);
            } else if (is("ARTFILTER")) {
                LevelSettings_t_ParseArtFilter_005C78F0(self, ini);
            }

            // The original goes on comparing even after one of the sections above.
            if (is("INSIDE")) {
                // Nothing to read.
            } else if (String_t_Find_005FDBB0(&section, "DEFAULT_SETTINGS") != nullptr) {
                LevelSettings_t_ParseDefaultSettings_005C7230(self, ini);
            } else if (is("FOGPATCHES")) {
                LevelSettings_t_ParseFogPatches_005C77C0(self, ini);
            } else if (is("GLOBAL_SETTINGS")) {
                LevelSettings_t_ParseGlobalSettings_005C7AB0(self, ini);
            } else if (is("FILTERS")) {
                LevelSettings_t_ParseFilters_005C7D40(self, ini);
            } else if (is("CAM_SETTINGS")) {
                LevelSettings_t_ParseCamSettings_005C87E0(self, ini);
            } else if (is("VIDEO_EFFECT_SETTINGS")) {
                LevelSettings_t_ParseVideoEffectSettings_005C7F60(self, ini);
            } else if (is("GLOBAL_LIGHT_DIRECTION")) {
                LevelSettings_t_ParseGlobalLightDirection_005C84B0(self, ini);
            } else if (is("PLAYER")) {
                LevelSettings_t_ParsePlayer_005C8650(self, ini);
            } else if (is("COLLECTABLE_FX")) {
                LevelSettings_t_ParseFx_005C9B10(self, FX_LIST_COLLECTABLE, ini);
            } else if (is("PED_FX")) {
                LevelSettings_t_ParseFx_005C9B10(self, FX_LIST_PED, ini);
            } else if (is("PLAYER_FX")) {
                LevelSettings_t_ParseFx_005C9B10(self, FX_LIST_PLAYER, ini);
            } else if (is("SPOTLIGHT_PARAMS")) {
                LevelSettings_t_ParseSpotlightParams_005C8EC0(self, ini);
            }
        }
        CIniFileHandler_Close_0053AFA0(ini);
        opened = 1;
    }

    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&unused);
    String_t_Dtor_005FDB40(&section);
    return opened;
}
