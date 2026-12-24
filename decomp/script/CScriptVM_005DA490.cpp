// The fourth group of script commands: messages between scripts, helicopters, scripted sound and
// music, the cutscene camera, HUD items, search lights, the radar and assorted switches.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/ScriptParam_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/forward.h"
#include "mh2/classes/neo_CHelicopter.h"

typedef uint16_t wchar16;

// CScriptVM::state
enum ScriptState : int32_t {
    kScriptHalted = 0,
    kScriptOwnerDestroyed = 8,  // (?) the script has destroyed the entity it belongs to
};

// ScriptParam_t::type
enum ScriptParamType : int32_t {
    kParamInt = 0,
    kParamFloat = 1,
    kParamString = 2,
    kParamNone = 3,
};

// CEntity::classFlags; a derived class has all the bits of its base
enum ClassFlags : uint32_t {
    kClassPed = 0x7,
    kClassAutoPed = 0xF,
    kClassHunter = 0x1F,
    kClassHelicopter = 0x181,
    kClassLight = 0x401,
    kClassTrigger = 0x400001,
    kClassEnvironmentalExecution = 0x80000001,
};

const int32_t kAiError = 0x21;
const int32_t kEventSavePoint = 0xD;       // (?) sent to a trigger when it saves the game
const int32_t kHighestLevel = 0x7F;
const uint32_t kSightLineFlags = 0x211;    // what ColLine_t_TestLineClear looks at
const float kChestHeight = 0.6f;

extern "C" {
// @abi 0x005E0980 eax(ecx)
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
// @abi 0x005E0AD0 eax(s0)
int32_t Sub_005E0AD0(const void* value);
// @abi 0x005DA470 eax(ecx)
ScriptParam_t* Sub_005DA470(ScriptParam_t* self);
// @abi 0x005E12C0 void(s0,s1,s2,s3)
void SetMessageParam_005E12C0(const char* scriptName, const char* entityName, int32_t index,
                              const ScriptParam_t* param);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005E0960 st0(ecx)
float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005E0EB0 eax(ecx,s0)
ScriptParam_t* ScriptEventQueue_t_GetParam_005E0EB0(CScriptVM* self, int32_t index);
// @abi 0x005DA340 void(ecx,s0)
void CScriptVM_SetResult_005DA340(CScriptVM* self, word_t a1);
// @abi 0x00416636 void(s0,s1,ecx)
void ReportTypeMismatch_00416636(int32_t variable, int32_t requiredType, int32_t foundType);
// @abi 0x005DA350 void(ecx,s0)
void CScriptVM_PushString_005DA350(CScriptVM* self, const char* text);
// @abi 0x005E0A00 eax(s0,s1)
CScriptVM* SendMessageToEntity_005E0A00(const char* scriptName, const char* entityName);
// @abi 0x005E1230 void(ecx)
void ScriptEventQueue_t_PushEmpty_005E1230(CScriptVM* self);
// @abi 0x005DF080 eax(s0,s1)
int32_t StartScriptOn_005DF080(const char* scriptName, const char* entityName);
// @abi 0x005E13C0 void(ecx,s0:b)
void ScriptEventQueue_t_PopFront_005E13C0(CScriptVM* self, bool newest);
// @abi 0x005E0ED0 eax(ecx)
int32_t ScriptEventQueue_t_HasEvents_005E0ED0(CScriptVM* self);
// @abi 0x005E08F0 eax(ecx)
CEntity* ScriptVM_t_PopEntityParam_005E08F0(CScriptVM* self);
// @abi 0x007B31B0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptGetEntitySubpackName_007B31B0(cAI_Manager_t* self, char* out, const char* name);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x007B3200 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptGetEntityLeaderName_007B3200(cAI_Manager_t* self, char* out, const char* name);
// @abi 0x00536F40 eax(s0,s1:b,s2)
EnvironmentalExecution* FindInRadius_00536F40(const Vec4* position, bool skipUsed, float radius);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00533190 void(ecx,s0:4,s4)
void CTrigger_SetSphere_00533190(CTrigger* self, Vec4 centre, float radius);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x00449CD0 void(ecx,s0,s1)
void CPed_SetFlags308_00449CD0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x005D0940 void(s0,s1,s2)
void RegisterSkipScript_005D0940(CEntity* entity, const char* scriptName, CScriptVM* script);
// @abi 0x004C56C0 eax(s0,s1,s2,s3)
int32_t cDMAudio_PlayScriptedStream_004C56C0(int32_t volume, CEntity* entity, const Vec4* position, int32_t radius);
// @abi 0x005E0FF0 eax(s0,s1)
int32_t DestroyEntity_005E0FF0(CEntity* entity, int32_t immediately);
// @abi 0x007D2B60 eax()
AmbientStreamManager_t* AmbientStreamManager_t_GetInstance_007D2B60();
// @abi 0x004B1FB0 void(s0,s1,s2)
void AmbientStreamManager_t_FadeInStream_004B1FB0(int32_t stream, int32_t volume, float seconds);
// @abi 0x004B1FE0 void(s0,s1)
void AmbientStreamManager_t_SetStreamPan_004B1FE0(int32_t stream, int32_t pan);
// @abi 0x004179DD eax(ecx)
void* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x005991A0 void(ecx,s0)
void CPlayer_SetPitch_005991A0(CPlayer* self, float pitch);
// @abi 0x00598D40 void(ecx)
void CPlayer_StartFreeLook_00598D40(CPlayer* self);
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x005DA180 void(ecx,s0)
void SetLightOn_005DA180(neo_CHelicopter* self, int32_t on);
// @abi 0x00537820 void(ecx,s0,s1:b,s2:b)
void CHelicopter_FlyTo_00537820(neo_CHelicopter* self, const Vec4* position, bool snap, bool slowDown);
// @abi 0x00539D10 void(ecx,s0,s1:b)
void CHelicopter_SetSearchlightTarget_00539D10(neo_CHelicopter* self, const Vec4* position, bool atOnce);
// @abi 0x00537870 void(ecx,s0)
void CHelicopter_SetSearchlightFollowEntity_00537870(neo_CHelicopter* self, CEntity* entity);
// @abi 0x005378A0 void(ecx,s0)
void CHelicopter_SetDetectTarget_005378A0(neo_CHelicopter* self, CEntity* target);
// @abi 0x005378F0 al(ecx,s0,s1)
bool CHelicopter_SetDetectOption_005378F0(neo_CHelicopter* self, float tolerance, int32_t enable);
// @abi 0x00585040 al(s0)
bool ReturnFalse_00585040(CEntity* target);
// @abi 0x005DA110 al(ecx,s0,s1,s2)
bool Sub_005DA110(neo_CHelicopter* self, float x, float y, float z);
// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
// @abi 0x005DA140 al(ecx,s0)
bool SetLightConeAngle_005DA140(neo_CHelicopter* self, float angle);
// @abi 0x005DA160 al(ecx,s0)
bool SetLightRadius_005DA160(neo_CHelicopter* self, float radius);
// @abi 0x00539A10 st0(ecx,s0)
float CHelicopter_GetFlatDistanceToSearchlight_00539A10(neo_CHelicopter* self, CEntity* entity);
// @abi 0x00537920 al(ecx,s0)
bool CHelicopter_SetMaxTurnAngle_00537920(neo_CHelicopter* self, float degrees);
// @abi 0x00537430 void(ecx,s0)
void CHelicopter_SetHeading_00537430(neo_CHelicopter* self, float a1);
// @abi 0x0053A810 al(s0,s1,s2,s3)
bool AddHeliPoint_0053A810(const char* name, float x, float y, float z);
// @abi 0x0053A8A0 al(s0,s1)
bool AddHeliPath_0053A8A0(const char* name, const char* pointNames);
// @abi 0x00539ED0 al(ecx,s0,s1:b,s2:b)
bool CHelicopter_FlyToPoint_00539ED0(neo_CHelicopter* self, const char* pointName, bool snap, bool slowDown);
// @abi 0x005379F0 eax(ecx)
char* CHelicopter_GetArrivedPointName_005379F0(neo_CHelicopter* self);
// @abi 0x005E08D0 void(ecx,s0)
void ScriptVM_t_PushParam_005E08D0(CScriptVM* self, word_t value);
// @abi 0x005E0910 void(ecx,s0)
void ScriptVM_t_PopVec4Param_005E0910(CScriptVM* self, Vec4* out);
// @abi 0x00539F50 al(ecx,s0,s1:b,s2)
bool CHelicopter_StartPath_00539F50(neo_CHelicopter* self, const char* pathName, bool loops, const Vec4* lookAt);
// @abi 0x0053A910 al(ecx,s0,s1:b,s2)
bool CHelicopter_StartDefaultPath_0053A910(neo_CHelicopter* self, const char* pointNames, bool loops,
                                           const Vec4* lookAt);
// @abi 0x00537A10 al(ecx)
bool CHelicopter_PausePath_00537A10(neo_CHelicopter* self);
// @abi 0x0053A000 al(ecx)
bool CHelicopter_ResumePath_0053A000(neo_CHelicopter* self);
// @abi 0x005AEFE0 void()
void Sub_005AEFE0();
// @abi 0x005CAE70 al(ecx,s0,s1,s2:b)
bool FollowCamera_t_SelectPreset_005CAE70(Camera_t* camera, const char* name, float startTime, bool a3);
// @abi 0x005AEFC0 void()
void Sub_005AEFC0();
// @abi 0x004171E0 eax(s0)
GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);
// @abi 0x0051D480 eax(ecx)
GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x004952A0 void(ecx)
void CCombat_t_MarkFired_004952A0(CCombat_t* self);
// @abi 0x0051D080 eax(ecx,s0,s1,s2,s3)
int32_t CAutoPed_StartBlindGunCombatC_0051D080(CAutoPed* self, GraphNode_t* node, const void* from, CAutoPed* target,
                                               float distance);
// @abi 0x0051CD20 eax(ecx)
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x00589790 eax(s0)
int32_t ShowMessage_00589790(const wchar16* text);
// @abi 0x00531740 void(ecx)
void CTrigger_SaveCheckpoint_00531740(CTrigger* self);
// @abi 0x00432931 eax(s0,s1,s2:b)
CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAll);
// @abi 0x004CFA50 eax(s0)
int32_t FindLevelIndexByName_004CFA50(const char* name);
// @abi 0x004B04B0 void(s0)
void SetNextLevel_004B04B0(int32_t level);
// @abi 0x005DA1B0 void(ecx,s0)
void Sub_005DA1B0(CEntity* self, float value);
// @abi 0x005DA1E0 void(ecx,s0)
void Sub_005DA1E0(CEntity* self, float value);
// @abi 0x00537950 void(s0:b,s1:b,s2:b)
void SetLightColour_00537950(uint8_t a1, uint8_t a2, uint8_t a3);
// @abi 0x005DA0F0 void(ecx,s0:b)
void SetFlag8000_005DA0F0(CEntity* self, bool on);
// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
// @abi 0x00415471 void(s0,s1)
void StartCameraShake_00415471(float amplitude, float frames);
// @abi 0x00411442 eax(s0)
word_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
// @abi 0x00420DD0 eax(ecx,s0,s1,s2)
int32_t AIEntity_t_CanSeePositionAtRange_00420DD0(AIEntity_t* self, word_t target, float range, int32_t* outLevel);
// @abi 0x00502B40 void(s0,s1)
void Sub_00502B40(const Vec4* position, word_t a2);
// @abi 0x005839C0 void(ecx,s0,s1)
void CutsceneCamera_t_AddPositionKey_005839C0(CutsceneCamera_t* self, float time, const Vec4* position);
// @abi 0x00583A20 void(ecx,s0,s1)
void CutsceneCamera_t_AddTargetKey_00583A20(CutsceneCamera_t* self, float time, const Vec4* target);
// @abi 0x00583AB0 void(ecx,s0,s1)
void CutsceneCamera_t_AddFovKey_00583AB0(CutsceneCamera_t* self, float time, float fov);
// @abi 0x00583A80 void(ecx,s0,s1)
void CutsceneCamera_t_AddRollKey_00583A80(CutsceneCamera_t* self, float time, float roll);
// @abi 0x00581D60 void(ecx)
void CutsceneCamera_t_Start_00581D60(CutsceneCamera_t* self);
// @abi 0x00583B10 void(ecx,s0:b)
void CutsceneCamera_t_Reset_00583B10(CutsceneCamera_t* self, bool restoreView);
// @abi 0x004C5700 void(s0:b)
void cDMAudio_SetScriptedStreamOcclusion_004C5700(bool useOcclusion);
// @abi 0x00599E90 void(s0,s1:b)
void CPlayer_SetWeaponSlotEnabled_00599E90(int32_t slot, bool enabled);
// @abi 0x00599EA0 al(s0)
bool CPlayer_IsWeaponSlotEnabled_00599EA0(int32_t slot);
// @abi 0x00423470 al(ecx,s0,s1)
bool cMusicManager_PreloadScriptedStream_00423470(cMusicManager* self, const char* name, int32_t volume);
// @abi 0x004172F0 void(ecx,s0,s1,s2,s3,s4,s5)
void cMusicManager_PrepareScriptedStream2D_004172F0(cMusicManager* self, const char* name, int32_t volume,
                                                    void* entity, const float* position, int32_t radius,
                                                    int32_t unused);
// @abi 0x004C67D0 void(ecx)
void cMusicManager_StopScriptedStream_004C67D0(cMusicManager* self);
// @abi 0x004C67E0 eax(ecx)
const char* GetFirstField_004C67E0(cMusicManager* self);
// @abi 0x004C6780 al(ecx)
bool cMusicManager_IsScriptedStreamReady_004C6780(cMusicManager* self);
// @abi 0x004C67C0 al(ecx)
bool cMusicManager_IsScriptedStreamFinished_004C67C0(cMusicManager* self);
// @abi 0x007D58A0 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
void cMusicManager_PrepareScriptedStream_007D58A0(cMusicManager* self, const char* name, int32_t volume,
                                                  CEntity* entity, const Vec4* position, int32_t radius, int32_t a6,
                                                  bool useStreamB);
// @abi 0x00427FF6 eax(ecx)
int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self);
// @abi 0x005F3FD0 void()
void CEffectManager_t_RemoveLevelDebris_005F3FD0();
// @abi 0x005DA230 void(ecx,s0)
void Sub_005DA230(CEntity* self, float value);
// @abi 0x0043097C void(ecx)
void CAutoPed_ClearFlags18_0043097C(CAutoPed* self);
// @abi 0x0045BAA2 void(ecx)
void CAutoPed_ClearFlag10_0045BAA2(CAutoPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x0051F4C0 void(ecx)
void CAutoPed_ResetTargetAndAct_0051F4C0(CAutoPed* self);
// @abi 0x004C6350 void(ecx,s0)
void cMusicManager_StartAmbientTrack_004C6350(cMusicManager* self, int32_t track);
// @abi 0x004C6470 eax(ecx)
word_t cMusicManager_GetCurrentAmbientTrack_004C6470(cMusicManager* self);
// @abi 0x0053F5A0 void(s0:b)
void Sub_0053F5A0(bool on);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x00559D70 void(ecx,s0,s1,s2,s3,s4)
void HudManager_t_SetItemColour_00559D70(HudManager_t* self, int32_t id, int32_t red, int32_t green, int32_t blue,
                                         int32_t alpha);
// @abi 0x00559D50 void(ecx,s0,s1)
void HudManager_t_SetItemValue_00559D50(HudManager_t* self, int32_t id, CEntity* value);
// @abi 0x00559DA0 void(ecx,s0,s1:b)
void HudManager_t_SetItemVisible_00559DA0(HudManager_t* self, int32_t id, bool visible);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x00559E90 void(ecx,s0,s1)
void HudManager_t_SetItemText_00559E90(HudManager_t* self, int32_t id, const String_t* text);
// @abi 0x00599F80 void(ecx,s0:b)
void CPlayer_SetExecutionsAllowed_00599F80(CPlayer* self, bool allowed);
// @abi 0x004E2470 void(ecx)
void CEntity_CreateFadeController_004E2470(CEntity* self);
// @abi 0x00584140 void(ecx,s0,s1)
void EntityFadeController_StartFade_00584140(neo_EntityFadeController* self, float targetAlpha, float duration);
// @abi 0x005DA390 void(s0)
void ForAllEntities_005DA390(void (*callback)(CEntity* entity));
// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x0041A390 eax(ecx,s0)
GraphConnection_t* GraphNode_t_FindConnectionTo_0041A390(GraphNode_t* self, GraphNode_t* to);
// @abi 0x007A9E50 eax(s0,s1,s2,s3)
int32_t Graph_ConnectNodesByName_007A9E50(const char* fromName, const char* toName, int32_t flags, int32_t bothWays);
// @abi 0x005E0BF0 eax(s0)
int32_t IsPed_005E0BF0(CEntity* entity);
// @abi 0x005E87E0 void(s0:b,s1:b,s2:b)
void SetGlobalColour_005E87E0(uint8_t a1, uint8_t a2, uint8_t a3);
// @abi 0x005E0C60 eax(s0)
int32_t IsHunter_005E0C60(CEntity* entity);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00414C60 eax(ecx,s0)
Vec4* Vec3ScaleAssign_00414C60(Vec4* self, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D6730 eax(ecx,s0)
int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t flags);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);
// @abi 0x004344F0 void(ecx)
void cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(cAI_Manager_t* self);
// @abi 0x005F97B0 void(s0,s1,s2,s3)
void CreateSearchLight_005F97B0(const char* name, CEntity* entity, float angle, float length);
// @abi 0x005F96B0 eax(s0)
SearchLight_t* FindSearchLight_005F96B0(const char* name);
// @abi 0x005F8F40 void(ecx,s0,s1,s2,s3)
void SearchLight_t_LookAt_005F8F40(SearchLight_t* self, float x, float y, float z, float w);
// @abi 0x005F8FB0 void(ecx,s0)
void SearchLight_t_SetTurnTime_005F8FB0(SearchLight_t* self, float a1);
// @abi 0x005F8E50 void(ecx,s0)
void SearchLight_t_SetMode_005F8E50(SearchLight_t* self, const char* modeName);
// @abi 0x005F9670 al(s0,s1,s2)
bool IsSeenBySearchLight_005F9670(const char* name, CEntity* entity, float heightOffset);
// @abi 0x00500E80 void(ecx,s0:b)
void CPed_ScriptKnockDown_00500E80(CPed* self, bool on);
// @abi 0x005DF200 void(ecx,s0)
void CEScriptManager_SetOnUseByPlayer_005DF200(void* self, word_t value);
// @abi 0x00428C00 st0(ecx)
float cAI_SoundManager_t_GetPlayerSoundRadius_00428C00(cAI_SoundManager_t* self);
// @abi 0x0054D9B0 void(s0,s1)
void Map_AddNoiseAt_0054D9B0(const Vec4* position, float radius);
// @abi 0x00606B80 void(s0,s1,s2,s3)
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
// @abi 0x0059A0F0 void(s0,s1)
void CPlayer_SetQteDifficultyParam_0059A0F0(float value, uint32_t param);
// @abi 0x0059A150 void(s0)
void CPlayer_SetQteParam_0059A150(float a1);
// @abi 0x0059A0D0 void(ecx,s0)
void CPlayer_SetQteCount_0059A0D0(CPlayer* self, int32_t count);
// @abi 0x0054FD10 void(s0)
void RadarIcon_Create_0054FD10(const char* name);
// @abi 0x0054F960 void(s0)
void RadarIcon_Remove_0054F960(const char* name);
// @abi 0x0054DF10 void(s0,s1)
void RadarIcon_SetPosition_0054DF10(const char* name, const Vec4* position);
// @abi 0x0054DF40 void(s0,s1)
void RadarIcon_SetDirection_0054DF40(const char* name, const Vec4* direction);
// @abi 0x0054DF70 void(s0,s1)
void RadarIcon_SetColour_0054DF70(const char* name, int32_t colourId);
// @abi 0x0054DFB0 void(s0,s1,s2)
void RadarIcon_MoveTo_0054DFB0(const char* name, const Vec4* position, float seconds);
// @abi 0x0054DFE0 al(s0)
bool RadarIcon_IsStill_0054DFE0(const char* name);
// @abi 0x0054E000 void(s0,s1,s2,s3)
void RadarIcon_Wander_0054E000(const char* name, const Vec4* centre, float radius, float speed);
// @abi 0x0054E030 void(s0,s1,s2,s3,s4)
void RadarIcon_Patrol_0054E030(const char* name, const Vec4* a, const Vec4* b, float unused, float speed);
// @abi 0x0040DC53 void()
void RadarIcon_RemoveAll_0040DC53();
// @abi 0x004F9540 void(ecx,s0:b)
void CPed_SetJitterEffect_004F9540(CPed* self, bool enable);
// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x004C6520 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetEntityPercent_004C6520(cAI_Manager_t* self, const char* name, int32_t percent);
// @abi 0x004C6D20 eax(ecx)
ScriptedStream_t* cMusicManager_GetSecondScriptedStream_004C6D20(cMusicManager* self);
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB6C0 void(ecx,s0,s1)
void cSpeechManager_SetScriptedSpeaker_004CB6C0(cSpeechManager* self, CEntity* speaker, ScriptedStream_t* stream);
// @abi 0x0045EA10 eax(ecx)
ScriptedStream_t* cAI_Goal_t_GetNode_0045EA10(cMusicManager* self);
// @abi 0x005DF910 eax(s0)
CEScriptManager* FindManager_005DF910(CEntity* entity);
// @abi 0x005DF1B0 eax(ecx,s0)
CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName);
// @abi 0x007B3E50 eax(ecx,s0)
cAI_GoalDefinition_t* cAI_Manager_t_FindGoal_007B3E50(cAI_Manager_t* self, const char* name);
// @abi 0x0053D300 eax(s0,s1)
int32_t RandomRangeInt_0053D300(int32_t min, int32_t max);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x00533440 void(ecx,s0,s1)
void CTrigger_SetLine_00533440(CTrigger* self, const Vec4* start, const Vec4* end);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);

extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern int32_t g_RenderCount_00789478;
extern cAI_Manager_t g_AiManager_006E5F78;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern cAI_SoundManager_t g_AiSoundManager_006E4B28;
extern cMusicManager g_MusicManager_006FC1B8;
extern CutsceneCamera_t g_CutsceneCamera_0077E640;
extern CText g_GlobalText_0075FC9C;

extern int32_t g_ShowHunterNoise_0075D054;
extern bool g_PlayerCamera_0076F240;  // first byte of the player camera
extern int32_t g_Unknown_006BA3A4;
extern int32_t g_Unknown_006BA3A8;
extern int32_t g_Unknown_006944AC;  // (?) the level to go on with
extern bool g_Unknown_0075884C;
extern int32_t g_MaxViolence_0075F764;
extern int32_t g_CutsceneSkipped_0078D5EC;
extern bool g_KeepHudInCutscene_0078D5F2;
extern int32_t g_ReturnToFrontend_0075CA10;  // (?) read by 00547E00
extern int32_t g_NightVisionFilterEnabled_0075B168;
extern float g_Unknown_006E5FC8;
extern int32_t g_ForcedSightLevel_006E6D6C;
extern CEntity* g_ForcedSightEntity_006E6D70;
extern bool g_Unknown_006E6D7C;
extern CEntity* g_DeafZoneEntity_00706514;
extern float g_DeafZoneRadius_00706518;
extern const char* g_ResultString_006D671C;  // (?) returned to scripts by command 3D4
extern char g_NullEntityName_006D7824[];     // "!?!?_GetEntityNameFromNullEntity_!?!?" until command 3B4 empties it

// The callback of command 383, applied to every entity.
void SetPedField310_005DA250(CEntity* entity);
}

// ---- Command arguments. The last argument is popped first. ----

static int32_t PopInt(CScriptVM* self)
{
    return (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
}

static bool PopBool(CScriptVM* self)
{
    return PopInt(self) != 0;
}

static float PopFloat(CScriptVM* self)
{
    return ScriptVM_t_PopFloatParam_005E0960(self);
}

static CEntity* PopEntity(CScriptVM* self)
{
    return ScriptVM_t_PopEntityParam_005E08F0(self);
}

// A string takes two words: the text and its size, which is not used.
static char* PopString(CScriptVM* self)
{
    PopInt(self);
    return (char*)ScriptVM_t_PopIntParam_005E0980(self);
}

// A vector passed by address.
static Vec4 PopVectorPointer(CScriptVM* self)
{
    return *(const Vec4*)ScriptVM_t_PopIntParam_005E0980(self);
}

// ---- Results ----

static word_t FloatBits(float value)
{
    return AT(uint32_t, &value, 0);
}

static void StorePointerResult(CScriptVM* self, const void* value)
{
    self->result = (int32_t)(word_t)value;
}

// ---- Entities ----

static bool IsClass(const CEntity* entity, uint32_t classFlags)
{
    return (entity->classFlags & classFlags) == classFlags;
}

static neo_CHelicopter* AsHelicopter(CEntity* entity)
{
    return entity != nullptr && entity->classFlags == kClassHelicopter ? (neo_CHelicopter*)entity : nullptr;
}

static neo_CHelicopter* PopHelicopter(CScriptVM* self)
{
    return AsHelicopter(PopEntity(self));
}

// Position in the frame of the entity's model.
static const Vec4* EntityPosition(const CEntity* entity)
{
    return &AT(Vec4, AT(void*, entity->clump, 0), 0x70);
}

// ---- Shared by several commands ----

// Receiver of the message being put together: the script's name and its entity's name.
static const char*& MessageScript(CScriptVM* self) { return AT(const char*, self, 0x10); }
static const char*& MessageEntity(CScriptVM* self) { return AT(const char*, self, 0x14); }

static bool HasMessageReceiver(CScriptVM* self)
{
    return Sub_005E0AD0(MessageEntity(self)) && Sub_005E0AD0(MessageScript(self));
}

static void SendParam(CScriptVM* self, int32_t index, ScriptParam_t* param)
{
    SetMessageParam_005E12C0(MessageScript(self), MessageEntity(self), index, param);
    String_t_Dtor_005FDB40(&param->text);
}

static void SetPedFlag308(CEntity* entity, uint32_t mask, int32_t on)
{
    if (IsPed_005E0BF0(entity)) {
        CPed_SetFlags308_00449CD0((CPed*)entity, mask, on);
    }
}

// The search light with this name; null if the name is empty or unknown.
static SearchLight_t* LookUpSearchLight(const char* name, int32_t nameSize)
{
    if (nameSize == 0 || !Sub_005E0AD0(name)) {
        return nullptr;
    }
    return FindSearchLight_005F96B0(name);
}

// Finds a point behind an entity, seen from the player. If the player is nearer than 1.2 m, tries
// points further and further away from him, up to 2.5 m from the entity's chest, and returns the
// first with nothing in between. Returns the chest position itself if the player is further away
// or something is in the way of all of them.
static void FindSpotBehindEntity(const CEntity* entity, Vec3* out)
{
    Vec4 direction;
    Vec3Sub_00415CA0(&direction, EntityPosition(entity), EntityPosition(g_Player_00789490));
    direction.y += kChestHeight;
    Vec4 start = *EntityPosition(entity);
    start.y += kChestHeight;
    if (!(Vec3_Length_0060DA40(&direction) < 1.2f)) {
        *out = {start.x, start.y, start.z};
        return;
    }

    Vec3Normalise_0041A840(&direction);
    Vec3 found = {start.x, start.y, start.z};
    for (int32_t step = 1; step <= 5; step++) {
        Vec4 end = *EntityPosition(entity);
        end.y += kChestHeight;
        Vec4 offset = direction;
        Vec3ScaleAssign_00414C60(&offset, (float)(step * 0.5));
        Vec3_Add_0060D800(&end, &end, &offset);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
        // Despite its name it returns non-zero for a hit.
        if (!ColLine_t_TestLineClear_004D6730(&line, kSightLineFlags)) {
            found = {end.x, end.y, end.z};
            break;
        }
    }
    *out = found;
}

// Runs the pending command if it is one of 307-3D8. Any other number, and 343-345, which do not
// exist, halts the script. Commands that hand something back leave it in `result`.
// @fn 0x005DA490 void(ecx)
extern "C" void CScriptVM_ExecuteGameCommands4_005DA490(CScriptVM* self)
{
    const int32_t opcode = self->opcode;
    switch (opcode) {
    // ---- Messages to other scripts ----

    case 0x307: {  // set an integer parameter of the message
        int32_t value = PopInt(self);
        int32_t index = PopInt(self);
        if (HasMessageReceiver(self)) {
            ScriptParam_t param;
            Sub_005DA470(&param);
            param.type = kParamInt;
            param.intValue = value;
            SendParam(self, index, &param);
        }
        break;
    }

    case 0x308: {  // set a float parameter
        float value = PopFloat(self);
        int32_t index = PopInt(self);
        if (HasMessageReceiver(self)) {
            ScriptParam_t param;
            Sub_005DA470(&param);
            param.floatValue = value;
            param.type = kParamFloat;
            SendParam(self, index, &param);
        }
        break;
    }

    case 0x309: {  // set a string parameter
        const char* value = PopString(self);
        int32_t index = PopInt(self);
        if (HasMessageReceiver(self)) {
            ScriptParam_t param;
            Sub_005DA470(&param);
            param.type = kParamString;
            CStrId_t_SetString_005FDD60(&param.text, value);
            SendParam(self, index, &param);
        }
        break;
    }

    // Read a parameter of the received message, or the given default if it was not sent. A
    // parameter of the wrong type is reported and then read all the same.
    case 0x30A: {
        int32_t defaultValue = PopInt(self);
        int32_t index = PopInt(self);
        const ScriptParam_t* param = ScriptEventQueue_t_GetParam_005E0EB0(self, index);
        if (param->type == kParamNone) {
            CScriptVM_SetResult_005DA340(self, (word_t)defaultValue);
            break;
        }
        if (param->type != kParamInt) {
            ReportTypeMismatch_00416636(index, kParamInt, param->type);
        }
        CScriptVM_SetResult_005DA340(self, (word_t)param->intValue);
        break;
    }

    case 0x30B: {
        float defaultValue = PopFloat(self);
        int32_t index = PopInt(self);
        const ScriptParam_t* param = ScriptEventQueue_t_GetParam_005E0EB0(self, index);
        if (param->type == kParamNone) {
            CScriptVM_SetResult_005DA340(self, FloatBits(defaultValue));
            break;
        }
        if (param->type != kParamFloat) {
            ReportTypeMismatch_00416636(index, kParamFloat, param->type);
        }
        CScriptVM_SetResult_005DA340(self, FloatBits(param->floatValue));
        break;
    }

    case 0x30C: {
        const char* defaultValue = PopString(self);
        int32_t index = PopInt(self);
        const ScriptParam_t* param = ScriptEventQueue_t_GetParam_005E0EB0(self, index);
        if (param->type == kParamNone) {
            CScriptVM_PushString_005DA350(self, defaultValue);
            break;
        }
        if (param->type != kParamString) {
            ReportTypeMismatch_00416636(index, kParamString, param->type);
        }
        CScriptVM_PushString_005DA350(self, param->text.text);
        break;
    }

    case 0x30D: {  // begin a message to a script of an entity
        MessageScript(self) = PopString(self);
        MessageEntity(self) = PopString(self);
        CScriptVM* receiver = SendMessageToEntity_005E0A00(MessageScript(self), MessageEntity(self));
        if (receiver != nullptr) {
            ScriptEventQueue_t_PushEmpty_005E1230(receiver);
        }
        break;
    }

    case 0x30E: {  // send it: start the script, or drop the message if that fails
        bool started = false;
        if (HasMessageReceiver(self)) {
            started = StartScriptOn_005DF080(MessageScript(self), MessageEntity(self)) != 0;
            if (!started) {
                CScriptVM* receiver = SendMessageToEntity_005E0A00(MessageScript(self), MessageEntity(self));
                if (receiver != nullptr) {
                    ScriptEventQueue_t_PopFront_005E13C0(receiver, true);
                }
            }
        }
        self->result = started;
        MessageScript(self) = nullptr;
        MessageEntity(self) = nullptr;
        break;
    }

    case 0x30F:
    case 0x32F:
    case 0x3B7:
    case 0x3C8:
    case 0x3C9:
        break;

    case 0x310:
        self->result = ScriptEventQueue_t_HasEvents_005E0ED0(self);
        break;

    // ---- Entities, level AI and strings ----

    case 0x311: {
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity)) {
            entity->flags |= 0x4000000;
        }
        break;
    }

    case 0x312: {
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity)) {
            entity->flags &= ~0x4000000u;
        }
        break;
    }

    case 0x313:
        PopEntity(self);
        self->result = -1;
        break;

    case 0x314:
        PopInt(self);
        PopEntity(self);
        break;

    case 0x315: {  // name of the subpack an entity is in
        const char* name = PopString(self);
        char* out = PopString(self);
        self->result = cAI_Manager_t_ScriptGetEntitySubpackName_007B31B0(&g_AiManager_006E5F78, out, name);
        if (self->result == -1) {
            aAI_EntityInterface_NullStub_ret4_004670B0(kAiError);
        }
        break;
    }

    case 0x316: {  // name of the entity's leader
        const char* name = PopString(self);
        char* out = PopString(self);
        self->result = cAI_Manager_t_ScriptGetEntityLeaderName_007B3200(&g_AiManager_006E5F78, out, name);
        if (self->result == -1) {
            aAI_EntityInterface_NullStub_ret4_004670B0(kAiError);
        }
        break;
    }

    case 0x317: {  // substring
        int32_t count = PopInt(self);
        int32_t first = PopInt(self);
        const char* source = PopString(self);
        int32_t destSize = PopInt(self);
        char* dest = (char*)ScriptVM_t_PopIntParam_005E0980(self);
        int32_t copied = 0;
        if (source != nullptr) {
            int32_t length = (int32_t)strlen(source);
            if (first < length) {
                copied = first + count > length ? length - first : count;
                if (copied > destSize) {
                    copied = destSize;
                }
                if (copied != 0) {
                    memcpy(dest, source + first, (size_t)copied);
                }
            }
        }
        dest[copied] = '\0';  // one past the end if the destination is full
        break;
    }

    case 0x318:  // string to integer
        self->result = atoi(PopString(self));
        break;

    case 0x319: {  // nearest environmental execution
        float radius = PopFloat(self);
        bool skipUsed = PopBool(self);
        Vec4 position = PopVectorPointer(self);
        StorePointerResult(self, FindInRadius_00536F40(&position, skipUsed, radius));
        break;
    }

    case 0x31A: {  // distance from an entity to a point
        Vec4 position = PopVectorPointer(self);
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity)) {
            Vec4 difference;
            Vec3Sub_00415CA0(&difference, &position, EntityPosition(entity));
            float distance = Vec3_Length_0060DA40(&difference);
            self->result = (int32_t)FloatBits(distance);
        }
        break;
    }

    case 0x31B: {
        PopInt(self);
        int32_t radius = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity)) {
            entity->steadyNoiseRadius = (uint8_t)(radius < 255 ? radius : 255);
            self->result = 1;
        }
        break;
    }

    case 0x31C: {
        int32_t enable = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr && entity->classFlags == kClassEnvironmentalExecution) {
            ((EnvironmentalExecution*)entity)->enabled = enable > 0;
        }
        break;
    }

    case 0x31D: {  // move a trigger; a spherical one also gets a new radius
        float radius = PopFloat(self);
        Vec4 position = PopVectorPointer(self);
        CTrigger* trigger = (CTrigger*)PopEntity(self);
        if (IsClass(trigger, kClassTrigger)) {
            CallThis<void>(VFUNC(trigger, 0x3C), trigger, &position, 1);
            if (trigger->volumeType == 1) {
                CTrigger_SetSphere_00533190(trigger, position, radius);
            }
        }
        break;
    }

    case 0x31E: {
        bool on = PopInt(self) > 0;
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        if (entity != nullptr && IsClass(entity, kClassPed)) {
            CPed_SetFlags308_00449CD0((CPed*)entity, 0x20, on);
        }
        break;
    }

    case 0x31F:
        g_ShowHunterNoise_0075D054 = PopInt(self) > 0;
        break;

    case 0x320: {
        const char* scriptName = PopString(self);
        CEntity* entity = PopEntity(self);
        RegisterSkipScript_005D0940(entity, scriptName, self);
        break;
    }

    case 0x321: {  // play the scripted stream at an entity
        int32_t radius = PopInt(self);
        CEntity* entity = PopEntity(self);
        int32_t volume = PopInt(self);
        self->result = cDMAudio_PlayScriptedStream_004C56C0(volume, entity, nullptr, radius);
        break;
    }

    case 0x322: {  // play the scripted stream at a point
        int32_t radius = PopInt(self);
        Vec4 position = PopVectorPointer(self);
        int32_t volume = PopInt(self);
        self->result = cDMAudio_PlayScriptedStream_004C56C0(volume, nullptr, &position, radius);
        break;
    }

    case 0x323: {  // destroy an entity
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity)) {
            AT(int32_t, entity, 0x21C) = 1;
            bool isOwner = entity == self->entity;
            DestroyEntity_005E0FF0(entity, 0);
            if (isOwner) {
                self->state = kScriptOwnerDestroyed;
            }
        }
        break;
    }

    case 0x324: {
        int32_t value = PopInt(self);
        AT(int32_t, g_Player_00789490, 0x220) = value == 0;
        break;
    }

    case 0x325: {  // switch a light on
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity) && IsClass(entity, kClassLight)) {
            AT(bool, entity, 0x264) = true;  // CEntityLight::visible
        }
        break;
    }

    case 0x326: {  // and off
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity) && IsClass(entity, kClassLight)) {
            AT(bool, entity, 0x264) = false;
        }
        break;
    }

    case 0x327: {
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        if (entity != nullptr && IsClass(entity, kClassAutoPed)) {
            void* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(((CPed*)entity)->m_pBodyAnim);
            AT(uint16_t, anim, 0x2E) |= 0x800;
        }
        break;
    }

    case 0x328:
        PopString(self);
        break;

    case 0x329:  // look around freely
        CallThis<void>(VFUNC(g_Player_00789490, 0x64), g_Player_00789490, 0);
        g_PlayerCamera_0076F240 = true;
        CPlayer_SetPitch_005991A0(g_Player_00789490, 0.0f);
        CallThis<void>(VFUNC(g_Player_00789490, 0x1C0), g_Player_00789490, 0.0f, 0);
        CPlayer_StartFreeLook_00598D40(g_Player_00789490);
        break;

    case 0x32A:
        CPlayer_StopFreeLook_00598EB0(g_Player_00789490);
        g_PlayerCamera_0076F240 = false;
        break;

    case 0x32B:
        g_Unknown_006BA3A4 = PopInt(self);
        break;

    case 0x32C:
        g_Unknown_006BA3A8 = PopInt(self);
        break;

    // The ambient streams a script can use are numbered from 4. The manager is fetched but not used.
    case 0x32D: {
        float seconds = PopFloat(self);
        int32_t volume = PopInt(self);
        int32_t stream = PopInt(self) + 4;
        AmbientStreamManager_t_GetInstance_007D2B60();
        AmbientStreamManager_t_FadeInStream_004B1FB0(stream, volume, seconds);
        break;
    }

    case 0x32E: {
        int32_t pan = PopInt(self);
        int32_t stream = PopInt(self) + 4;
        AmbientStreamManager_t_GetInstance_007D2B60();
        AmbientStreamManager_t_SetStreamPan_004B1FE0(stream, pan);
        break;
    }

    // ---- Helicopters ----

    case 0x330: {
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CEntity_OnRemoved_004E4A00(helicopter);
        }
        break;
    }

    case 0x331: {
        int32_t on = PopInt(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            SetLightOn_005DA180(helicopter, on);
        }
        break;
    }

    case 0x332: {
        bool slowDown = PopBool(self);
        bool snap = PopBool(self);
        Vec4 position = PopVectorPointer(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_FlyTo_00537820(helicopter, &position, snap, slowDown);
        }
        break;
    }

    case 0x333: {
        bool atOnce = PopBool(self);
        Vec4 position = PopVectorPointer(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_SetSearchlightTarget_00539D10(helicopter, &position, atOnce);
        }
        break;
    }

    case 0x334: {
        const char* targetName = PopString(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        CEntity* target = nullptr;
        if (helicopter != nullptr) {
            target = FindEntityByName_004EC530(targetName);
            if (target != nullptr) {
                CHelicopter_SetSearchlightFollowEntity_00537870(helicopter, target);
            }
        }
        StorePointerResult(self, target);
        break;
    }

    case 0x335: {
        PopInt(self);
        const char* targetName = PopString(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        CEntity* target = nullptr;
        if (helicopter != nullptr) {
            target = FindEntityByName_004EC530(targetName);
            if (target != nullptr) {
                CHelicopter_SetDetectTarget_005378A0(helicopter, target);
            }
        }
        StorePointerResult(self, target);
        break;
    }

    case 0x336: {
        float tolerance = PopFloat(self);
        int32_t enable = PopInt(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        self->result = helicopter != nullptr && CHelicopter_SetDetectOption_005378F0(helicopter, tolerance, enable);
        break;
    }

    case 0x337: {  // always false
        const char* targetName = PopString(self);
        bool result = false;
        if (PopHelicopter(self) != nullptr) {
            CEntity* target = FindEntityByName_004EC530(targetName);
            result = target != nullptr && ReturnFalse_00585040(target);
        }
        self->result = result;
        break;
    }

    case 0x338: {
        float value = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            AT(float, helicopter, 0x210) = value;
        }
        self->result = helicopter != nullptr;
        break;
    }

    case 0x339: {
        float z = PopFloat(self);
        float y = PopFloat(self);
        float x = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        self->result = helicopter != nullptr && Sub_005DA110(helicopter, x, y, z);
        break;
    }

    case 0x33A: {
        float speed = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            AT(float, helicopter, 0x29C) = speed;  // neo_CHelicopter::speedSetting
        }
        self->result = helicopter != nullptr;
        break;
    }

    case 0x33B: {  // colour of the searchlight
        Vec4 colour;
        colour.w = PopFloat(self);
        colour.z = PopFloat(self);
        colour.y = PopFloat(self);
        colour.x = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CEntityLight_SetColour_00403201(AT(CEntityLight*, helicopter, 0x204), &colour);
        }
        self->result = helicopter != nullptr;
        break;
    }

    case 0x33C: {
        float angle = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        self->result = helicopter != nullptr && SetLightConeAngle_005DA140(helicopter, angle);
        break;
    }

    case 0x33D: {
        float radius = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        self->result = helicopter != nullptr && SetLightRadius_005DA160(helicopter, radius);
        break;
    }

    // ---- Camera presets, combat, level progress ----

    case 0x33E: {  // use a preset of the follow camera
        bool option = PopBool(self);
        float startTime = PopFloat(self);
        const char* presetName = PopString(self);
        Sub_005AEFE0();
        bool found = FollowCamera_t_SelectPreset_005CAE70(g_Camera_00789488, presetName, startTime, option);
        Sub_005AEFC0();
        self->result = found;
        break;
    }

    case 0x33F: {  // make a hunter fire blindly at a target from a node; his own node if none is named
        PopFloat(self);
        PopFloat(self);
        PopFloat(self);
        const char* targetName = PopString(self);
        PopInt(self);
        const char* nodeName = PopString(self);
        CAutoPed* ped = (CAutoPed*)FindEntityByName_004EC530(PopString(self));
        CAutoPed* target = (CAutoPed*)FindEntityByName_004EC530(targetName);
        GraphNode_t* node = strlen(nodeName) != 0 ? Graph_FindNodeByName_004171E0(nodeName)
                                                  : CAutoPed_GetCurrentNavNode_0051D480(ped);
        CCombat_t_MarkFired_004952A0((CCombat_t*)ped->m_pAim);
        CAutoPed_StartBlindGunCombatC_0051D080(ped, node, nullptr, target, 100.0f);
        break;
    }

    case 0x340:
        CAutoPed_StopAct_0051CD20((CAutoPed*)FindEntityByName_004EC530(PopString(self)));
        break;

    case 0x341:
    case 0x342:
        PopInt(self);
        break;

    case 0x346:
        self->result = g_CutsceneSkipped_0078D5EC;
        break;

    case 0x347: {  // save the game at a save point
        int32_t showMessage = PopInt(self);
        CTrigger* trigger = (CTrigger*)PopEntity(self);
        bool saved = false;
        if (Sub_005E0AD0(trigger) && IsClass(trigger, kClassTrigger)) {
            TriggerEntityEvent_005DFCC0(trigger, kEventSavePoint);
            CallThis<void>(VFUNC(trigger, 0x58), trigger, 0);
            if (showMessage == 1) {
                ShowMessage_00589790(CText_GetText_0056B730(&g_GlobalText_0075FC9C, "CHEKPNT", nullptr));
            }
            CTrigger_SaveCheckpoint_00531740(trigger);
            saved = true;
        }
        self->result = saved;
        break;
    }

    case 0x348:
        StorePointerResult(self, g_Player_00789490->carriedEntity);
        break;

    case 0x349: {  // length of an animation in milliseconds, -1 if there is none
        const char* name = PopString(self);
        int32_t milliseconds = -1;
        CAnimBlendHierarchy_t* hierarchy = FindHierarchy_00432931(name, "PlayerAnims", true);
        if (hierarchy != nullptr) {
            milliseconds = (int32_t)(hierarchy->totalTime * 1000.0);
        }
        self->result = milliseconds;
        break;
    }

    case 0x34A: {
        int32_t level = FindLevelIndexByName_004CFA50(PopString(self));
        if (level >= 0 && level <= kHighestLevel) {
            SetNextLevel_004B04B0(level);
        }
        break;
    }

    case 0x34B: {  // first byte of a level's record in the save
        int32_t level = FindLevelIndexByName_004CFA50(PopString(self));
        self->result = level >= 0 ? AT(uint8_t, g_SaveProfile_007604B0, 0x104 + level * 0x158) : 0;
        break;
    }

    case 0x34C: {
        int32_t level = FindLevelIndexByName_004CFA50(PopString(self));
        if (level >= 0) {
            g_Unknown_006944AC = level;
            self->result = 1;
        }
        break;
    }

    // ---- Settings of hunters and other entities ----

    case 0x34D: {
        bool on = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            AT(bool, entity, 0x2FC) = on;
        }
        break;
    }

    case 0x34E: {
        float second = PopFloat(self);
        float first = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            AT(float, entity, 0x1174) = first;
            AT(float, entity, 0x1178) = second;
        }
        break;
    }

    case 0x34F: {  // fills entity +1164 to +1170
        float fourth = PopFloat(self);
        float third = PopFloat(self);
        float second = PopFloat(self);
        float first = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            Sub_005DA1B0(entity, first);
            AT(float, entity, 0x1168) = second;
            AT(float, entity, 0x116C) = third;
            Sub_005DA1E0(entity, fourth);
        }
        break;
    }

    case 0x350: {
        uint8_t blue = (uint8_t)PopInt(self);
        uint8_t green = (uint8_t)PopInt(self);
        uint8_t red = (uint8_t)PopInt(self);
        SetLightColour_00537950(red, green, blue);
        break;
    }

    case 0x351: {
        bool on = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            SetFlag8000_005DA0F0(entity, on);
        }
        break;
    }

    case 0x352: {
        uint32_t value = (uint32_t)PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsClass(entity, kClassHunter) && value <= 4) {
            AIEntity_t* ai = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
            if (ai != nullptr) {
                AT(uint32_t, ai, 0x29C) = value;
            }
        }
        break;
    }

    case 0x353: {  // how well a hunter sees another entity; 9 if not at all
        CEntity* target = PopEntity(self);
        CEntity* hunter = PopEntity(self);
        if (target != nullptr && hunter != nullptr) {
            AIEntity_t* ai = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, hunter);
            int32_t level = 9;
            if (CEntity_GetAiIdentifier_00411442(target) != 0) {
                word_t targetId = CEntity_GetAiIdentifier_00411442(target);
                if (!AIEntity_t_CanSeePositionAtRange_00420DD0(ai, targetId, 100.0f, &level)) {
                    level = 9;
                }
            }
            CScriptVM_SetResult_005DA340(self, (word_t)level);
        }
        break;
    }

    case 0x354:
        g_Unknown_0075884C = true;
        break;

    case 0x355: {
        float frames = PopFloat(self);
        float amplitude = PopFloat(self);
        StartCameraShake_00415471(amplitude, frames);
        break;
    }

    case 0x356:
        self->result = 0;
        break;

    case 0x357:
        aAI_EntityInterface_NullStub_ret4_004670B0(PopBool(self));
        break;

    case 0x358: {
        word_t value = ScriptVM_t_PopIntParam_005E0980(self);
        Vec4 position = PopVectorPointer(self);
        Sub_00502B40(&position, value);
        break;
    }

    case 0x359:
        g_MaxViolence_0075F764 = PopInt(self);
        break;

    // ---- Cutscene camera ----

    case 0x35A: {
        Vec4 position;
        position.z = PopFloat(self);
        position.y = PopFloat(self);
        position.x = PopFloat(self);
        position.w = 0.0f;
        float time = PopFloat(self);
        CutsceneCamera_t_AddPositionKey_005839C0(&g_CutsceneCamera_0077E640, time, &position);
        break;
    }

    case 0x35B: {
        Vec4 target;
        target.z = PopFloat(self);
        target.y = PopFloat(self);
        target.x = PopFloat(self);
        target.w = 0.0f;
        float time = PopFloat(self);
        CutsceneCamera_t_AddTargetKey_00583A20(&g_CutsceneCamera_0077E640, time, &target);
        break;
    }

    case 0x35C: {
        float fov = PopFloat(self);
        float time = PopFloat(self);
        CutsceneCamera_t_AddFovKey_00583AB0(&g_CutsceneCamera_0077E640, time, fov);
        break;
    }

    case 0x35D: {
        float roll = PopFloat(self);
        float time = PopFloat(self);
        CutsceneCamera_t_AddRollKey_00583A80(&g_CutsceneCamera_0077E640, time, roll);
        break;
    }

    case 0x35E:
        CutsceneCamera_t_Start_00581D60(&g_CutsceneCamera_0077E640);
        break;

    case 0x35F:
        CutsceneCamera_t_Reset_00583B10(&g_CutsceneCamera_0077E640, false);
        break;

    case 0x360: {
        float z = PopFloat(self);
        float y = PopFloat(self);
        g_CutsceneCamera_0077E640.positionOffset[0] = PopFloat(self);
        g_CutsceneCamera_0077E640.positionOffset[1] = y;
        g_CutsceneCamera_0077E640.positionOffset[2] = z;
        g_CutsceneCamera_0077E640.positionOffset[3] = 0.0f;
        break;
    }

    // ---- Scripted sound, weapon slots ----

    case 0x361:
        cDMAudio_SetScriptedStreamOcclusion_004C5700(PopBool(self));
        break;

    case 0x362: {
        bool enabled = PopBool(self);
        int32_t slot = PopInt(self);
        CPlayer_SetWeaponSlotEnabled_00599E90(slot, enabled);
        break;
    }

    case 0x363:
        self->result = CPlayer_IsWeaponSlotEnabled_00599EA0(PopInt(self));
        break;

    case 0x364: {
        uint8_t value = (uint8_t)PopInt(self);
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        if (entity != nullptr && IsClass(entity, kClassPed)) {
            AT(uint8_t, entity, 0x418) = value;
        }
        break;
    }

    case 0x365:
        cMusicManager_PreloadScriptedStream_00423470(&g_MusicManager_006FC1B8, PopString(self), 0);
        break;

    case 0x366: {
        int32_t radius = PopInt(self);
        int32_t volume = PopInt(self);
        const char* name = PopString(self);
        cMusicManager_PrepareScriptedStream2D_004172F0(&g_MusicManager_006FC1B8, name, volume, nullptr,
                                                       nullptr, radius, 1);
        break;
    }

    case 0x367:
        PopString(self);
        cMusicManager_StopScriptedStream_004C67D0(&g_MusicManager_006FC1B8);
        break;

    case 0x368: {  // is this the current stream, and ready; the result is kept if it is another one
        const char* name = PopString(self);
        if (strcmp(name, GetFirstField_004C67E0(&g_MusicManager_006FC1B8)) == 0) {
            self->result = cMusicManager_IsScriptedStreamReady_004C6780(&g_MusicManager_006FC1B8);
        }
        break;
    }

    case 0x369: {  // has this stream finished
        const char* name = PopString(self);
        if (strcmp(name, GetFirstField_004C67E0(&g_MusicManager_006FC1B8)) == 0) {
            self->result = cMusicManager_IsScriptedStreamFinished_004C67C0(&g_MusicManager_006FC1B8);
        } else {
            self->result = 1;
        }
        break;
    }

    // Prepare a scripted stream that plays everywhere, at an entity or at a point.
    case 0x36A:
    case 0x371:
    case 0x3D7: {
        int32_t volume = PopInt(self);
        const char* name = PopString(self);
        cMusicManager_PrepareScriptedStream_007D58A0(&g_MusicManager_006FC1B8, name, volume, nullptr, nullptr, 0,
                                                     opcode == 0x371, opcode == 0x3D7);
        break;
    }

    case 0x36B:
    case 0x372:
    case 0x3D0: {
        int32_t radius = PopInt(self);
        CEntity* entity = PopEntity(self);
        int32_t volume = PopInt(self);
        const char* name = PopString(self);
        cMusicManager_PrepareScriptedStream_007D58A0(&g_MusicManager_006FC1B8, name, volume, entity, nullptr, radius,
                                                     opcode == 0x372, opcode == 0x3D0);
        break;
    }

    case 0x36C:
    case 0x373: {
        int32_t radius = PopInt(self);
        Vec4 position = PopVectorPointer(self);
        int32_t volume = PopInt(self);
        const char* name = PopString(self);
        cMusicManager_PrepareScriptedStream_007D58A0(&g_MusicManager_006FC1B8, name, volume, nullptr, &position, radius,
                                                     opcode == 0x373, false);
        break;
    }

    case 0x36D:
        AT(bool, &g_CutsceneCamera_0077E640, 0x34) = PopBool(self);
        break;

    // ---- Player, hunters, HUD ----

    case 0x36E:
        CScriptVM_SetResult_005DA340(self, (word_t)cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78));
        break;

    case 0x36F:
        CEffectManager_t_RemoveLevelDebris_005F3FD0();
        break;

    case 0x370: {
        float value = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            Sub_005DA230(entity, value);
        }
        break;
    }

    case 0x374: {  // make a ped forget what it was doing
        CAutoPed* ped = (CAutoPed*)PopEntity(self);
        if (ped != nullptr && IsClass(ped, kClassAutoPed)) {
            void* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(ped->m_pBodyAnim);
            AT(uint16_t, anim, 0x2E) |= 0x800;
            ped->autoPedFlags &= ~0x1000u;
            CAutoPed_ClearFlags18_0043097C(ped);
            CAutoPed_ClearFlag10_0045BAA2(ped);
            ped->autoPedFlags &= ~0x20u;
            CPed_SetPedFlag_004F95C0(ped, 0x400, 0);
            ped->autoPedFlags |= 2;
            CAutoPed_ResetTargetAndAct_0051F4C0(ped);
        }
        break;
    }

    case 0x375:
        cMusicManager_StartAmbientTrack_004C6350(&g_MusicManager_006FC1B8, PopInt(self));
        break;

    case 0x376: {
        bool on = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr && IsClass(entity, kClassPed)) {
            AT(bool, entity, 0xEF5) = on;
        }
        break;
    }

    case 0x377:
        CScriptVM_SetResult_005DA340(self, cMusicManager_GetCurrentAmbientTrack_004C6470(&g_MusicManager_006FC1B8));
        break;

    case 0x378: {
        float value = PopFloat(self);
        CEntity* entity = PopEntity(self);
        AT(float, entity, 0x2E0) = value;
        break;
    }

    case 0x379: {
        float value = PopFloat(self);
        CEntity* entity = PopEntity(self);
        AT(float, entity, 0x2E4) = value;
        break;
    }

    case 0x37A:
        Sub_0053F5A0(PopBool(self));
        break;

    case 0x37B: {
        int32_t alpha = PopInt(self);
        int32_t blue = PopInt(self);
        int32_t green = PopInt(self);
        int32_t red = PopInt(self);
        int32_t id = PopInt(self);
        HudManager_t_SetItemColour_00559D70(HudManager_t_GetInstance_0041CD6C(), id, red, green, blue, alpha);
        break;
    }

    case 0x37C: {
        CEntity* value = PopEntity(self);
        int32_t id = PopInt(self);
        if (Sub_005E0AD0(value)) {
            HudManager_t_SetItemValue_00559D50(HudManager_t_GetInstance_0041CD6C(), id, value);
        }
        break;
    }

    case 0x37D: {
        bool visible = PopBool(self);
        int32_t id = PopInt(self);
        HudManager_t_SetItemVisible_00559DA0(HudManager_t_GetInstance_0041CD6C(), id, visible);
        break;
    }

    case 0x37E: {
        const char* text = PopString(self);
        int32_t id = PopInt(self);
        String_t string;
        String_t_String_t_005FDE50(&string, text);
        HudManager_t_SetItemText_00559E90(HudManager_t_GetInstance_0041CD6C(), id, &string);
        String_t_Dtor_005FDB40(&string);
        break;
    }

    case 0x37F: {
        bool on = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr && IsClass(entity, kClassPed)) {
            AT(bool, entity, 0xEFC) = on;
        }
        break;
    }

    case 0x380: {
        bool allowed = PopBool(self);
        CPlayer_SetExecutionsAllowed_00599F80(g_Player_00789490, allowed);
        break;
    }

    case 0x381: {
        float value = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            AT(float, entity, 0x15A4) = value;
        }
        break;
    }

    case 0x382: {  // fade an entity
        float duration = PopFloat(self);
        float targetAlpha = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            if (entity->fadeController == nullptr) {
                CEntity_CreateFadeController_004E2470(entity);
            }
            EntityFadeController_StartFade_00584140(entity->fadeController, targetAlpha, duration);
        }
        break;
    }

    case 0x383:
        ForAllEntities_005DA390(SetPedField310_005DA250);
        break;

    case 0x384: {
        bool crawling = g_Player_00789490 != nullptr && CPed_IsCrawling_0042E11D(g_Player_00789490);
        CScriptVM_SetResult_005DA340(self, crawling);
        break;
    }

    case 0x385: {
        uint8_t crouching = g_Player_00789490 != nullptr ? (uint8_t)CPed_IsCrouching_004F8D70(g_Player_00789490) : 0;
        CScriptVM_SetResult_005DA340(self, crouching);
        break;
    }

    case 0x386:
        g_KeepHudInCutscene_0078D5F2 = PopBool(self);
        break;

    case 0x387: {  // open or close the connection between two navigation nodes, keeping its climb flag
        PopInt(self);
        int32_t open = PopInt(self);
        const char* toName = PopString(self);
        const char* fromName = PopString(self);
        int32_t flags = 0;
        if (open != 0) {
            flags = 3;
            GraphNode_t* from = Graph_FindNodeByName_004171E0(fromName);
            GraphNode_t* to = Graph_FindNodeByName_004171E0(toName);
            const GraphConnection_t* there = GraphNode_t_FindConnectionTo_0041A390(from, to);
            const GraphConnection_t* back = GraphNode_t_FindConnectionTo_0041A390(to, from);
            if ((there->Flags & 0x20) && (back->Flags & 0x20)) {
                flags = 0x23;
            }
        }
        Graph_ConnectNodesByName_007A9E50(fromName, toName, flags, 1);
        break;
    }

    case 0x388:
        g_ReturnToFrontend_0075CA10 = PopInt(self);
        break;

    case 0x389: {
        int32_t value = PopInt(self);
        SetPedFlag308(PopEntity(self), 0x100, value == 0);
        break;
    }

    case 0x38A: {
        int32_t value = PopInt(self);
        SetPedFlag308(PopEntity(self), 0x200, value == 0);
        break;
    }

    case 0x38B: {
        int32_t on = PopInt(self);
        SetPedFlag308(PopEntity(self), 0x400, on);
        break;
    }

    case 0x38C: {
        int32_t on = PopInt(self);
        SetPedFlag308(PopEntity(self), 0x800, on);
        break;
    }

    case 0x39D: {
        int32_t on = PopInt(self);
        SetPedFlag308(PopEntity(self), 0x1000, on);
        break;
    }

    case 0x38D: {  // heading of a ped
        CEntity* entity = PopEntity(self);
        float heading = IsClass(entity, kClassPed) ? ((CPed*)entity)->heading : 0.0f;
        CScriptVM_SetResult_005DA340(self, FloatBits(heading));
        break;
    }

    case 0x38E:
    case 0x38F:
    case 0x390:
    case 0x391:
        PopInt(self);
        PopInt(self);
        break;

    case 0x392:
        g_NightVisionFilterEnabled_0075B168 = PopInt(self);
        break;

    case 0x393: {
        uint8_t blue = (uint8_t)PopInt(self);
        uint8_t green = (uint8_t)PopInt(self);
        uint8_t red = (uint8_t)PopInt(self);
        SetGlobalColour_005E87E0(red, green, blue);
        break;
    }

    case 0x394: {
        uint32_t value = (uint32_t)PopInt(self);
        CEntity* entity = PopEntity(self);
        if (value <= 2 && IsHunter_005E0C60(entity)) {
            AIEntity_t* ai = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
            if (ai != nullptr) {
                AT(uint32_t, ai, 0x2A4) = value;
            }
        }
        break;
    }

    case 0x395:
        self->result = AT(uint8_t, &g_SaveProfile_007604B0->replaying, 0);
        break;

    case 0x396: {
        Vec3* out = (Vec3*)ScriptVM_t_PopIntParam_005E0980(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr) {
            FindSpotBehindEntity(entity, out);
        }
        break;
    }

    case 0x397:
        g_Unknown_006E5FC8 = PopFloat(self);
        break;

    case 0x398: {  // push an object at a point
        Vec4 point = PopVectorPointer(self);
        Vec4 impulse = PopVectorPointer(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr && entity->physics != nullptr) {
            CEntity_SetDynamic_004E60D0(entity);
            void* physics = entity->physics;
            int32_t kind = AT(int32_t, AT(void*, physics, 0x24), 4);
            if (kind == 0 || kind == 3) {  // point masses have no point to push at
                CPointMassPhysics_ApplyImpulse_0058BC80((CPointMassPhysics*)physics, &impulse);
            } else {
                CallThis<void>(VFUNC(physics, 0x54), physics, &impulse, &point, 0);
            }
        }
        break;
    }

    case 0x399:
    case 0x39A: {  // make a hunter see the player
        int32_t level = PopInt(self);
        CEntity* hunter = PopEntity(self);
        if (level > 4 || level < 0) {
            level = 0;
        }
        if (IsHunter_005E0C60(hunter)) {
            g_ForcedSightEntity_006E6D70 = hunter;
            g_ForcedSightLevel_006E6D6C = level;
        }
        break;
    }

    case 0x39B:
        g_Unknown_006E6D7C = PopBool(self);
        break;

    case 0x39C:
        cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(&g_AiManager_006E5F78);
        break;

    case 0x39E:
        g_CutsceneCamera_0077E640.tension = PopFloat(self);
        break;

    // ---- Search lights ----

    case 0x39F: {
        float length = PopFloat(self);
        float angle = PopFloat(self);
        CEntity* entity = PopEntity(self);
        int32_t nameSize = PopInt(self);
        const char* name = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        if (nameSize != 0 && Sub_005E0AD0(name) && Sub_005E0AD0(entity)) {
            CreateSearchLight_005F97B0(name, entity, angle, length);
        }
        break;
    }

    case 0x3A0: {
        Vec4 target;
        ScriptVM_t_PopVec4Param_005E0910(self, &target);
        int32_t nameSize = PopInt(self);
        const char* name = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        SearchLight_t* light = LookUpSearchLight(name, nameSize);
        if (light != nullptr) {
            SearchLight_t_LookAt_005F8F40(light, target.x, target.y, target.z, target.w);
        }
        break;
    }

    case 0x3A1: {
        float turnTime = PopFloat(self);
        int32_t nameSize = PopInt(self);
        const char* name = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        SearchLight_t* light = LookUpSearchLight(name, nameSize);
        if (light != nullptr) {
            SearchLight_t_SetTurnTime_005F8FB0(light, turnTime);
        }
        break;
    }

    case 0x3A2: {
        int32_t modeSize = PopInt(self);
        const char* modeName = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        int32_t nameSize = PopInt(self);
        const char* name = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        if (nameSize != 0 && Sub_005E0AD0(name) && modeSize != 0 && Sub_005E0AD0(modeName)) {
            SearchLight_t* light = FindSearchLight_005F96B0(name);
            if (light != nullptr) {
                SearchLight_t_SetMode_005F8E50(light, modeName);
            }
        }
        break;
    }

    case 0x3A3: {
        float heightOffset = PopFloat(self);
        CEntity* entity = PopEntity(self);
        const char* name = PopString(self);
        self->result = Sub_005E0AD0(name) && Sub_005E0AD0(entity)
                       && IsSeenBySearchLight_005F9670(name, entity, heightOffset);
        break;
    }

    case 0x3A4: {
        bool on = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity) && IsClass(entity, kClassPed)) {
            CPed_ScriptKnockDown_00500E80((CPed*)entity, on);
        }
        break;
    }

    case 0x3A5: {  // set or clear the switch at +28 of navigation nodes, given as "name,name,..."
        int32_t enable = PopInt(self);
        int32_t namesSize = PopInt(self);
        const char* names = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        if (namesSize > 0 && Sub_005E0AD0(names)) {
            for (;;) {
                char name[256];  // not checked for overflow
                int32_t length = 0;
                while (*names != '\0' && *names != ',') {
                    name[length++] = *names++;
                }
                name[length] = '\0';
                GraphNode_t* node = Graph_FindNodeByName_004171E0(name);
                if (node != nullptr) {
                    // The node's own setter has the same code as this one, so the linker kept only one.
                    CEScriptManager_SetOnUseByPlayer_005DF200(node, enable == 0);
                }
                if (*names == '\0') {
                    break;
                }
                names++;
            }
        }
        break;
    }

    case 0x3A6:
        CScriptVM_SetResult_005DA340(
            self, FloatBits(cAI_SoundManager_t_GetPlayerSoundRadius_00428C00(&g_AiSoundManager_006E4B28)));
        break;

    // ---- More helicopter commands ----

    case 0x3A7: {  // distance from the searchlight to an entity
        const char* name = PopString(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        float distance = 0.0f;
        if (helicopter != nullptr) {
            CEntity* entity = FindEntityByName_004EC530(name);
            if (entity != nullptr) {
                distance = CHelicopter_GetFlatDistanceToSearchlight_00539A10(helicopter, entity);
            }
        }
        CScriptVM_SetResult_005DA340(self, FloatBits(distance));
        break;
    }

    case 0x3A8: {
        float degrees = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        self->result = helicopter != nullptr && CHelicopter_SetMaxTurnAngle_00537920(helicopter, degrees);
        break;
    }

    case 0x3A9: {
        float heading = PopFloat(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_SetHeading_00537430(helicopter, heading);
        }
        break;
    }

    case 0x3AA: {
        float radius = PopFloat(self);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(self, &position);
        Map_AddNoiseAt_0054D9B0(&position, radius);
        break;
    }

    case 0x3AB: {
        float fadeTime = PopFloat(self);
        int32_t slice = PopInt(self);
        const char* textureName = PopString(self);
        CColourRamp_t_PushRamp_00606B80(1, textureName, slice, fadeTime);
        break;
    }

    case 0x3AC:
        CPlayer_SetQteDifficultyParam_0059A0F0(PopFloat(self), 0);
        break;

    case 0x3C5:
        CPlayer_SetQteDifficultyParam_0059A0F0(PopFloat(self), 1);
        break;

    case 0x3C6:
        CPlayer_SetQteDifficultyParam_0059A0F0(PopFloat(self), 2);
        break;

    case 0x3C7:
        CPlayer_SetQteDifficultyParam_0059A0F0(PopFloat(self), 3);
        break;

    case 0x3AD:
        CPlayer_SetQteParam_0059A150(PopFloat(self));
        break;

    case 0x3AE: {
        CPlayer* player = g_Player_00789490;
        CPlayer_SetQteCount_0059A0D0(player, PopInt(self));
        break;
    }

    case 0x3AF: {
        float radius = PopFloat(self);
        CEntity* entity = PopEntity(self);
        g_DeafZoneRadius_00706518 = radius;
        g_DeafZoneEntity_00706514 = entity;
        break;
    }

    case 0x3B0:
        self->result = cMusicManager_IsScriptedStreamFinished_004C67C0(&g_MusicManager_006FC1B8);
        break;

    case 0x3B1: {
        float z = PopFloat(self);
        float y = PopFloat(self);
        float x = PopFloat(self);
        const char* name = PopString(self);
        AddHeliPoint_0053A810(name, x, y, z);
        break;
    }

    case 0x3B2: {
        const char* pointNames = PopString(self);
        const char* name = PopString(self);
        AddHeliPath_0053A8A0(name, pointNames);
        break;
    }

    case 0x3B3: {
        bool slowDown = PopBool(self);
        bool snap = PopBool(self);
        const char* pointName = PopString(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_FlyToPoint_00539ED0(helicopter, pointName, snap, slowDown);
        }
        break;
    }

    case 0x3B4: {  // name of the point the helicopter has arrived at, as text and length; "" if none
        CEntity* entity = PopEntity(self);
        g_NullEntityName_006D7824[0] = '\0';
        const char* name = g_NullEntityName_006D7824;
        StorePointerResult(self, name);
        neo_CHelicopter* helicopter = AsHelicopter(entity);
        if (helicopter != nullptr) {
            const char* pointName = CHelicopter_GetArrivedPointName_005379F0(helicopter);
            if (pointName != nullptr) {
                name = pointName;
                StorePointerResult(self, name);
            }
        }
        word_t length = (word_t)strlen(name);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)name);
        ScriptVM_t_PushParam_005E08D0(self, length);
        break;
    }

    case 0x3B5: {
        Vec4 lookAt;
        ScriptVM_t_PopVec4Param_005E0910(self, &lookAt);
        bool loops = PopBool(self);
        const char* pathName = PopString(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_StartPath_00539F50(helicopter, pathName, loops, &lookAt);
        }
        break;
    }

    case 0x3B6: {
        Vec4 lookAt;
        ScriptVM_t_PopVec4Param_005E0910(self, &lookAt);
        bool loops = PopBool(self);
        const char* pointNames = PopString(self);
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_StartDefaultPath_0053A910(helicopter, pointNames, loops, &lookAt);
        }
        break;
    }

    case 0x3B8: {
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_PausePath_00537A10(helicopter);
        }
        break;
    }

    case 0x3B9: {
        neo_CHelicopter* helicopter = PopHelicopter(self);
        if (helicopter != nullptr) {
            CHelicopter_ResumePath_0053A000(helicopter);
        }
        break;
    }

    // ---- Radar icons ----

    case 0x3BA: {
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_Create_0054FD10(name);
        }
        break;
    }

    case 0x3BB: {
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_Remove_0054F960(name);
        }
        break;
    }

    case 0x3BC: {
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(self, &position);
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_SetPosition_0054DF10(name, &position);
        }
        break;
    }

    case 0x3BD: {
        Vec4 direction;
        ScriptVM_t_PopVec4Param_005E0910(self, &direction);
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_SetDirection_0054DF40(name, &direction);
        }
        break;
    }

    case 0x3BE: {
        int32_t colourId = PopInt(self);
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_SetColour_0054DF70(name, colourId);
        }
        break;
    }

    case 0x3BF: {
        float seconds = PopFloat(self);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(self, &position);
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_MoveTo_0054DFB0(name, &position, seconds);
        }
        break;
    }

    case 0x3C0: {
        const char* name = PopString(self);
        self->result = Sub_005E0AD0(name) && RadarIcon_IsStill_0054DFE0(name);
        break;
    }

    case 0x3C1: {
        float speed = PopFloat(self);
        float radius = PopFloat(self);
        Vec4 centre;
        ScriptVM_t_PopVec4Param_005E0910(self, &centre);
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_Wander_0054E000(name, &centre, radius, speed);
        }
        break;
    }

    case 0x3C2: {
        float speed = PopFloat(self);
        float unused = PopFloat(self);
        Vec4 second;
        ScriptVM_t_PopVec4Param_005E0910(self, &second);
        Vec4 first;
        ScriptVM_t_PopVec4Param_005E0910(self, &first);
        const char* name = PopString(self);
        if (Sub_005E0AD0(name)) {
            RadarIcon_Patrol_0054E030(name, &first, &second, unused, speed);
        }
        break;
    }

    case 0x3C3:
        RadarIcon_RemoveAll_0040DC53();
        break;

    // ---- Later additions ----

    case 0x3C4: {
        bool enable = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity) && IsClass(entity, kClassPed)) {
            CPed_SetJitterEffect_004F9540((CPed*)entity, enable);
        }
        break;
    }

    case 0x3CA: {
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        if (Sub_005E0AD0(entity) && IsClass(entity, kClassHunter)) {
            self->result = CCharacter_IsInShadow_00411EE7((CCharacter*)entity);
        } else {
            self->result = 0;
        }
        break;
    }

    case 0x3CB: {
        CPed* ped = (CPed*)FindEntityByName_004EC530(PopString(self));
        self->result = Sub_005E0AD0(ped) && IsClass(ped, kClassHunter) && (ped->pedFlags & 0x2000)
                       && IsValue150InRange_007C1630(ped->m_pBodyAnim) && ped->health > 0.0f;
        break;
    }

    case 0x3CC: {
        int32_t percent = PopInt(self);
        const char* name = PopString(self);
        if (cAI_Manager_t_ScriptSetEntityPercent_004C6520(&g_AiManager_006E5F78, name, percent) == -1) {
            aAI_EntityInterface_NullStub_ret4_004670B0(kAiError);
        }
        break;
    }

    case 0x3CD:
        self->result = g_SaveProfile_007604B0->controllerSetup;
        break;

    case 0x3CE: {
        bool on = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr && IsClass(entity, kClassHunter)) {
            AIEntity_t* ai = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
            if (ai != nullptr) {
                AT(int32_t, ai, 0xA8) = on;
            }
        }
        break;
    }

    case 0x3CF: {  // the ped speaks the first or the second scripted stream
        bool useSecond = PopBool(self);
        CEntity* entity = PopEntity(self);
        if (entity != nullptr && IsClass(entity, kClassPed)) {
            ScriptedStream_t* stream = useSecond
                ? cMusicManager_GetSecondScriptedStream_004C6D20(&g_MusicManager_006FC1B8)
                : cAI_Goal_t_GetNode_0045EA10(&g_MusicManager_006FC1B8);  // same code as the first stream's getter
            cSpeechManager_SetScriptedSpeaker_004CB6C0(cSpeechManager_GetInstance_004CB2A0(), entity, stream);
        }
        break;
    }

    case 0x3D1: {
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        self->result = CEntity_GetAiIdentifier_00411442(entity) != 0;
        break;
    }

    case 0x3D2: {  // does the entity have this script
        const char* scriptName = PopString(self);
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        bool found = false;
        if (entity != nullptr) {
            CEScriptManager* manager = FindManager_005DF910(entity);
            found = manager != nullptr && CEScriptManager_FindVM_005DF1B0(manager, scriptName) != nullptr;
        }
        self->result = found;
        break;
    }

    case 0x3D3:
        self->result = cAI_Manager_t_FindGoal_007B3E50(&g_AiManager_006E5F78, PopString(self)) != nullptr;
        break;

    case 0x3D4: {
        const char* text = g_ResultString_006D671C;
        StorePointerResult(self, text);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)text);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)strlen(g_ResultString_006D671C));
        break;
    }

    case 0x3D5:
        self->result = (g_Player_00789490->playerFlags & 0x40000) != 0;
        break;

    case 0x3D6: {  // stir the random numbers: throw away 18 to 108 of them, depending on the frame
        int32_t count = (int32_t)((uint32_t)g_RenderCount_00789478 * 10 % 100) + 20;
        for (int32_t i = 2; i < count; i++) {
            RandomRangeInt_0053D300(0, 3);
        }
        break;
    }

    case 0x3D8: {  // create a line trigger; 0 if the name is taken
        const char* name = PopString(self);
        Vec4 end;
        ScriptVM_t_PopVec4Param_005E0910(self, &end);
        Vec4 start;
        ScriptVM_t_PopVec4Param_005E0910(self, &start);
        if (FindEntityByName_004EC530(name) != nullptr) {
            self->result = 0;
            break;
        }
        CEntity* trigger = nullptr;
        CTypeData* type = FindTypeData_00410435("Trigger");
        if (Sub_005E0AD0(type)) {
            trigger = CreateEntity_004E12A0(type);
            if (Sub_005E0AD0(trigger)) {
                CTrigger_SetLine_00533440((CTrigger*)trigger, &start, &end);
                CEntity_SetName_004E1D10(trigger, name);
                CallThis<void>(VFUNC(trigger, 0x44), trigger, &start, 0);
            }
        }
        StorePointerResult(self, trigger);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)trigger);
        break;
    }

    default:
        self->state = kScriptHalted;
        break;
    }
}
