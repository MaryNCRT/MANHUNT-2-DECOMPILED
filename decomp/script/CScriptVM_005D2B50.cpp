// The first group of the script machine's game commands: opcodes 0x77 to 0x14C.
//
// A command takes its parameters off the machine's stack, last one first, does its work and may
// leave a result in CScriptVM::result. Text is two parameters: the pointer, then the length.
// Structured results (positions, names, new triggers) are also pushed back on the stack.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/SaveProfile_t.h"

typedef uint16_t wchar16;

// CScriptVM::opcode, the commands of this file. The names are ours, from what the commands do.
enum ScriptGameOp : int32_t {
    kOpGetEntity = 0x77,
    kOpGetEntityPosition = 0x78,
    kOpSpawnEntity = 0x7A,
    kOpSpawnLockedEntity = 0x7B,
    kOpSpawnEntityFacing = 0x7C,
    kOpMoveEntity = 0x7D,
    kOpTurnEntity = 0x7E,
    kOpRemoveEntity = 0x80,
    kOpRemoveEntityNow = 0x81,
    kOpHideEntity = 0x82,
    kOpShowEntity = 0x83,
    kOpGetHealth = 0x84,
    kOpDamageEntity = 0x85,
    kOpGetEntityName = 0x86,
    kOpGetEntityTypeName = 0x88,
    kOpGetEntityClass = 0x89,
    kOpGetPlayer = 0x8A,
    kOpGetPlayerPosition = 0x8B,
    kOpSetNextLevel = 0x91,
    kOpGetGameTime = 0x92,
    kOpAttachToEntity = 0x93,
    kOpGetSwitchState = 0x94,
    kOpSetSwitchState = 0x95,
    kOpGetDoorState = 0x96,
    kOpSetDoorState = 0x97,
    kOpLockEntity = 0x98,
    kOpUnlockEntity = 0x99,
    kOpIsEntityLocked = 0x9A,
    kOpResetTrigger = 0xA2,
    kOpCreateSphereTrigger = 0xA3,
    kOpHasEnteredTrigger = 0xA4,
    kOpIsInsideTrigger = 0xA5,
    kOpWasInsideTrigger = 0xA6,
    kOpSetTriggerRadius = 0xA7,
    kOpCreateEffect = 0xA8,
    kOpStartEffect = 0xA9,
    kOpDestroyEffect = 0xAA,
    kOpSetEffectPosition = 0xAB,
    kOpSetEffectDirection = 0xAC,
    kOpSetEffectRadius = 0xB6,
    kOpSetEffectPauseLength = 0xB8,
    kOpSetEffectPauseCycle = 0xB9,
    kOpGiveItem = 0xBA,
    kOpPickUpItem = 0xBB,
    kOpDropItem = 0xBC,
    kOpDropItemInSlot = 0xBD,
    kOpDropCurrentItem = 0xBE,
    kOpSelectSlot = 0xC0,
    kOpHasItem = 0xC1,
    kOpFindSlotByItemName = 0xC5,
    kOpFindSlotByItemType = 0xC6,
    kOpFindItemByName = 0xC7,
    kOpCallPhysicsSlot38 = 0xC9,
    kOpGetPlayerDetection = 0xCB,
    kOpCreateLight = 0xCE,
    kOpSetLightColour = 0xD5,
    kOpTurnLightOff = 0xDA,
    kOpTurnLightOn = 0xDB,
    kOpClearLightEffect = 0xDD,
    kOpSetLightFlicker = 0xDF,
    kOpStartScript = 0xE4,
    kOpStopScript = 0xE5,
    kOpRemoveScript = 0xE6,
    kOpEndEvent = 0xE7,
    kOpRemoveThisScript = 0xE8,
    kOpSwitchWaypoints = 0xE9,
    kOpSwitchNamedWaypoints = 0xEA,
    kOpEnableInput = 0xF5,
    kOpDisableInput = 0xF6,
    kOpClearMouse = 0xF8,
    kOpWasButtonPressed = 0xFA,
    kOpIsButtonNewlyDown = 0xFB,
    kOpShowMessage = 0x104,
    kOpGetMessageFlag = 0x107,
    kOpClearMessageFlag = 0x108,
    kOpIgnoreInt = 0x109,
    kOpIgnoreTwoFloats = 0x10B,
    kOpIgnoreTwoFloats2 = 0x10C,
    kOpSetValue6BA36C = 0x10D,
    kOpSetValue6BA374 = 0x10E,
    kOpGetEntityMatrix = 0x10F,
    kOpAttachEffect = 0x110,
    kOpGetPlayerAreaName = 0x11D,
    kOpGetPedAreaName = 0x11F,
    kOpIgnoreInt2 = 0x120,
    kOpCreateBoxTrigger = 0x127,
    kOpCreateAxisBoxTrigger = 0x128,
    kOpAddAmmo = 0x129,
    kOpGetCurrentItemType = 0x12A,
    kOpGetNumLods = 0x12B,
    kOpLockDamageState = 0x12D,
    kOpSetHealth = 0x12F,
    kOpFindSlotIndex = 0x130,
    kOpGetPedAreaNameUnchecked = 0x135,
    kOpCallEntitySlot4C = 0x137,
    kOpMakeDynamic = 0x138,
    kOpGetMoverState = 0x139,
    kOpSetMoverState = 0x13A,
    kOpGetMoverTarget = 0x13B,
    kOpSetMoverTarget = 0x13C,
    kOpStartMover = 0x13D,
    kOpHasMoverArrived = 0x13E,
    kOpSetMoverSpeed = 0x140,
    kOpSetMoverNextState = 0x142,
    kOpStartCutscene = 0x148,
    kOpEndCutscene = 0x149,
    kOpCameraLookAt = 0x14A,
    kOpCamera14C = 0x14C,
};

// CScriptVM::state
enum ScriptState : int32_t {
    kScriptHalted = 0,
    kScriptSleeping = 3,
    kScriptEventHandled = 6,  // the event's handler has ended
    kScriptRemoved = 7,       // (?) ended, and its machine is to be destroyed
    kScriptEntityGone = 8,    // (?) the script removed its own entity
};

// Numbers of the script errors; the report itself is empty in the released game.
enum ScriptError : int32_t {
    kErrorNameInUse = 0xE,
    kErrorBadSlot = 0x20,
    kErrorNoWaypoints = 0x21,
    kErrorNoText = 0x24,
    kErrorCannotLock = 0x25,
};

// Bits of CEntity::classFlags
enum : uint32_t {
    kClassCharacter = 0x3,
    kClassHunter = 0x1F,
    kClassPlayer = 0x20F,
    kClassLight = 0x401,
    kClassWeapon = 0x3001,
    kClassUseable = 0x20001,
    kClassDoor = 0x60001,
    kClassSlideDoor = 0x200001,
    kClassTrigger = 0x400001,
};

enum : uint32_t { kEntityLocked = 8 };  // CEntity::flags
enum : uint32_t { kPlayerFlag8 = 8 };   // CPlayer::playerFlags; such a player is not removed
enum : int32_t { kPhysicsHanging = 5 };  // CPhysicsTypeData::physicsClass
enum : int32_t { kActDead = 0x1B };      // CAutoPed::actState

extern "C" {
extern CPlayer* g_Player_00789490;
extern Vec4 g_ZeroVector_0076CAC0;
extern char g_AutoName_006D728C[];        // "ScriptCreateName": the script asks for a made-up name
extern char g_TriggerRecord_006D781C[];   // "Trigger"
extern char g_NullEntityName_006D7824[];  // "!?!?_GetEntityNameFromNullEntity_!?!?"
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_ButtonsDown_0076BE8C;
extern uint32_t g_ButtonsPrevious_0076BE98;  // the same, one frame earlier
extern SaveProfile_t* g_SaveProfile_007604B0;
extern CText g_LevelText_0075FC88;
extern CTextOverlay g_TextOverlayA_006B3FB8;  // hints and game messages
extern int32_t g_MessageFlag_006BA350;        // (?)
extern int32_t g_006BA36C;
extern int32_t g_006BA374;
extern GraphArea_t* g_GraphAreas_006DE104;
extern uint8_t g_AiManager_006E5F78[];
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern CutsceneCamera_t g_CutsceneCamera_0077E640;

// ---- Script machine ----
// @abi 0x005E0980 eax(ecx)
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
// @abi 0x005E08F0 eax(ecx)
word_t ScriptVM_t_PopEntityParam_005E08F0(CScriptVM* self);
// @abi 0x005E0910 void(ecx,s0)
void ScriptVM_t_PopVec4Param_005E0910(CScriptVM* self, Vec4* out);
// @abi 0x005E0960 st0(ecx)
float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self);
// @abi 0x005E08D0 void(ecx,s0)
void ScriptVM_t_PushParam_005E08D0(CScriptVM* self, word_t value);
// @abi 0x005E0AD0 eax(s0)
word_t Sub_005E0AD0(word_t value);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t error);
// @abi 0x005DF080 eax(s0,s1)
int32_t StartScriptOn_005DF080(const char* scriptName, const char* entityName);
// @abi 0x005DE960 eax(s0,s1)
int32_t StopScriptOnEntity_005DE960(const char* scriptName, const char* entityName);
// @abi 0x005DE920 eax(s0,s1,s2)
int32_t IsScriptOnEntity_005DE920(const char* scriptName, const char* entityName, CScriptVM* vm);
// @abi 0x005DE8A0 eax(s0,s1,s2)
int32_t RemoveScriptFrom_005DE8A0(const char* scriptName, const char* entityName, int32_t a3);

// ---- Type tests ----
// @abi 0x005E0C80 eax(s0)
int32_t IsSwitchableEntity_005E0C80(CEntity* entity);
// @abi 0x005E0AE0 eax(s0)
int32_t IsEntityTypeA0001_005E0AE0(CEntity* entity);  // a switch
// @abi 0x005E0B10 eax(s0,s1)
int32_t IsEntityType60001_005E0B10(CEntity* entity, word_t unused);  // a hinged door
// @abi 0x005E0B40 eax(s0,s1)
int32_t IsEntityType200001_005E0B40(CEntity* entity, word_t unused);  // a sliding door
// @abi 0x005E0B70 eax(s0)
int32_t IsEntityType400001_005E0B70(CEntity* entity);  // a trigger
// @abi 0x005E0BD0 eax(s0)
int32_t IsCharacter_005E0BD0(CEntity* entity);
// @abi 0x005E0BA0 eax(s0)
int32_t IsCollectable_005E0BA0(CEntity* entity);
// @abi 0x005E0C30 eax(s0)
int32_t IsEntityLight_005E0C30(CEntity* entity);
// @abi 0x005E0CE0 eax(s0)
int32_t IsEntityType4000001_005E0CE0(CEntity* entity);  // a mover

// ---- Entities ----
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x00523F90 eax(s0)
CEntity* SpawnStoredEntity_00523F90(const char* name);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x005D2890 eax()
const char* MakeUniqueEntityName_005D2890();
// @abi 0x004E89F0 void(s0)
void DeleteEntity_004E89F0(CEntity** entity);
// @abi 0x005E0FF0 eax(s0,s1)
int32_t DestroyEntity_005E0FF0(CEntity* entity, int32_t immediately);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x004E8B00 void(s0)
void CEntity_SetPedTypeGlobal_004E8B00(CEntity* entity);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x004E1DC0 eax(ecx)
const char** CEntity_GetTypeName_004E1DC0(CEntity* self);
// @abi 0x004E1DB0 eax(ecx)
word_t CEntity_GetClassId_004E1DB0(CEntity* self);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004E2280 eax(ecx,s0)
word_t CEntity_LockDamageState_004E2280(CEntity* self, word_t useLowDetail);
// @abi 0x00434B3C eax(ecx)
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
// @abi 0x005BBFD0 void(ecx)
void Clump_t_HideAllAtomics_005BBFD0(Clump_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// ---- Maths ----
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(Matrix* self);  // prepares a matrix that is filled in later
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(float* self, const Vec4* from);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x00401AA0 void(ecx,s0,s1)
void VecCross_00401AA0(void* out, const void* a, const void* b);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);

// ---- Characters ----
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x0051C430 void(ecx)
void CObstacleProbe_t_FinishClimbOver_0051C430(CObstacleProbe_t* self);
// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force);
// @abi 0x0051C5B0 void(ecx)
void CPed_ClearInputs_0051C5B0(CPed* self);
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately);
// @abi 0x0051D480 eax(ecx)
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x004A88F0 st0(ecx)
float CVision_t_GetPlayerDetection_004A88F0(CVision_t* self);
// @abi 0x007B48D0 eax(s0,s1,s2)
int32_t cAI_Manager_t_ScriptSwitchLinkedWaypoints_007B48D0(CEntity* entity, int32_t scriptLevel, const char* fromName);
// @abi 0x0042F6D0 eax(ecx)
word_t cAI_Manager_t_IsExecutionActive_0042F6D0(void* self);

// ---- Items ----
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004F6500 eax(ecx,s0,s1)
int32_t CCharacter_GiveInventoryItem_004F6500(CCharacter* self, int32_t type, int32_t select);
// @abi 0x00572590 eax(ecx,s0)
word_t CInventory_ContainsItem_00572590(CInventory* self, CEntity* item);
// @abi 0x00572650 eax(ecx,s0)
CCollectable* CInventory_FindItemByName_00572650(CInventory* self, const char* name);
// @abi 0x005726F0 eax(ecx,s0)
CCollectable* CInventory_FindItemByTypeId2_005726F0(CInventory* self, int32_t type);
// @abi 0x00572740 eax(ecx,s0)
int32_t CInventory_FindSlotIndex_00572740(CInventory* self, int32_t type);
// @abi 0x00525D60 void(s0,s1)
void Collectable_RecordNameFromType_00525D60(int32_t type, char* name);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x005D2B30 void(ecx,s0)
void Sub_005D2B30(CWeapon* self, word_t rounds);  // adds to the weapon's ammunition

// ---- Doors, switches, movers ----
// @abi 0x00533C70 void(ecx,s0)
void CUseable_AttachToEntity_00533C70(CEntity* self, CEntity* parent);
// @abi 0x0052E210 void(ecx,s0)
void CEntityLight_AttachTo_0052E210(CEntity* self, CEntity* parent);
// @abi 0x00530A50 void(ecx,s0)
void CSlideDoor_AttachEntity_00530A50(CEntity* self, CEntity* entity);
// @abi 0x005312B0 eax(ecx)
word_t CSwitch_IsOn_005312B0(CEntity* self);
// @abi 0x005312E0 void(ecx,s0)
void CSwitch_SetState_005312E0(CEntity* self, int32_t on);
// @abi 0x0052B660 al(ecx)
bool CDoorPhysics_IsClosed_0052B660(void* self);
// @abi 0x00530850 eax(ecx,s0)
int32_t CSlideDoor_SetState_00530850(CEntity* self, int32_t state);
// @abi 0x004033C0 void(ecx)
void CDoor_Lock_004033C0(CEntity* self);
// @abi 0x0052BC20 void(ecx)
void CDoor_Unlock_0052BC20(CEntity* self);
// @abi 0x0052F490 void(ecx,s0)
void CMover_SetState_0052F490(CEntity* self, int32_t state);
// @abi 0x005D2800 void(ecx,s0,s1,s2,s3)
void Sub_005D2800(CEntity* self, float x, float y, float z, float w);  // sets the mover's target
// @abi 0x0052F570 eax(ecx)
int32_t CMover_HasReachedTarget_0052F570(CEntity* self);
// @abi 0x0052F5E0 void(ecx)
void CMover_Start_0052F5E0(CEntity* self);

// ---- Triggers ----
// @abi 0x00533170 void(ecx,s0)
void CTrigger_Reset_00533170(CEntity* self, word_t a1);
// @abi 0x00533190 void(ecx,s0:4,s4)
void CTrigger_SetSphere_00533190(CEntity* self, Vec4 centre, float radius);
// @abi 0x00533250 void(ecx,s0,s1)
void CTrigger_SetBox_00533250(CEntity* self, const Vec4* start, const Vec4* end);
// @abi 0x00533330 void(ecx,s0,s1)
void CTrigger_SetAxisBox_00533330(CEntity* self, Vec4* min, Vec4* max);
// @abi 0x00531600 void(ecx,s0)
void CTrigger_SetRadius_00531600(CEntity* self, float radius);
// @abi 0x00531A20 eax(ecx,s0)
int32_t CTrigger_HasEntityEntered_00531A20(CEntity* self, CEntity* wanted);
// @abi 0x00531A80 eax(ecx,s0)
int32_t CTrigger_IsEntityInside_00531A80(CEntity* self, CEntity* wanted);
// @abi 0x005D2AD0 eax(ecx,s0)
int32_t CTrigger_WasEntityInside_005D2AD0(CEntity* self, CEntity* entity);

// ---- Effects and lights ----
// @abi 0x005F3FB0 eax(s0)
CSpecialEffect* CEffectManager_t_CreateEffect_005F3FB0(const char* name);
// @abi 0x005F44E0 eax(s0,s1)
int32_t CEffectManager_t_DestroyEffect_005F44E0(CSpecialEffect* effect, int32_t deleteIt);
// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
// @abi 0x0052D810 void(ecx,s0)
void CEntityLight_SetLightType_0052D810(CEntityLight* self, int32_t type);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);
// @abi 0x0052D490 void(ecx)
void CEntityLight_TurnOff_0052D490(CEntityLight* self);
// @abi 0x005371E0 void(ecx,s0,s1,s2,s3,s4)
void CEntityLight_SetEffect_005371E0(CEntityLight* self, word_t type, word_t a2, word_t a3, word_t a4, word_t a5);

// ---- Input, messages, level, cutscenes ----
// @abi 0x004B00B0 void()
void ClearMouseState_004B00B0();
// @abi 0x0053D5E0 eax(s0)
uint32_t Pad_WasPressed_0053D5E0(uint32_t mask);
// @abi 0x005D28F0 void(s0)
void RemapNonInvertedTextKey_005D28F0(char* key);
// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x0058A250 eax(ecx)
word_t CTextOverlay_GetTimeLeft_0058A250(CTextOverlay* self);
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x00559ED0 al(ecx,s0)
bool HudManager_t_IsItemActive_00559ED0(HudManager_t* self, int32_t id);
// @abi 0x004B04B0 void(s0)
void SetNextLevel_004B04B0(int32_t level);
// @abi 0x004B1810 eax()
word_t Clock_t_GetGameTimeMs_004B1810();
// @abi 0x005D02B0 eax()
int32_t StartCutscene_005D02B0();
// @abi 0x005D06B0 void(s0)
void SetCutsceneScript_005D06B0(CScriptVM* vm);
// @abi 0x004362AB eax()
int32_t EndCutscene_004362AB();
// @abi 0x00583B10 void(ecx,s0:b)
void CutsceneCamera_t_Reset_00583B10(CutsceneCamera_t* self, bool restoreView);
// @abi 0x005D2830 void(s0,s1)
void CameraLookAtTimed_005D2830(const Vec4* target, word_t timeMs);
// @abi 0x005D2860 void(s0,s1)
void Sub_005D2860(float a1, word_t a2);  // does nothing in the released game
}

// ---- Parameters and results ----

static inline word_t PopWord(CScriptVM* self) { return ScriptVM_t_PopIntParam_005E0980(self); }
static inline int32_t PopInt(CScriptVM* self) { return (int32_t)ScriptVM_t_PopIntParam_005E0980(self); }
static inline float PopFloat(CScriptVM* self) { return ScriptVM_t_PopFloatParam_005E0960(self); }
static inline CEntity* PopEntity(CScriptVM* self) { return (CEntity*)ScriptVM_t_PopEntityParam_005E08F0(self); }

static inline char* PopString(CScriptVM* self)
{
    ScriptVM_t_PopIntParam_005E0980(self);  // the length is not used
    return (char*)ScriptVM_t_PopIntParam_005E0980(self);
}

static inline Vec4 PopVector(CScriptVM* self)
{
    Vec4 v;
    ScriptVM_t_PopVec4Param_005E0910(self, &v);
    return v;
}

static inline CParticleEffect* PopEffect(CScriptVM* self) { return (CParticleEffect*)PopWord(self); }

// CScriptVM::result where it holds a pointer
static inline void SetResultPointer(CScriptVM* self, const void* p) { AT(word_t, self, 0x3C) = (word_t)p; }

static inline void ReturnPointer(CScriptVM* self, const void* p)
{
    SetResultPointer(self, p);
    ScriptVM_t_PushParam_005E08D0(self, (word_t)p);
}

static inline bool IsValid(const void* p) { return Sub_005E0AD0((word_t)p) != 0; }
static inline void ReportError(ScriptError error) { aAI_EntityInterface_NullStub_ret4_004670B0(error); }

static inline bool HasClass(const CEntity* entity, uint32_t mask) { return (entity->classFlags & mask) == mask; }
static inline Frame_t* FrameOf(const CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }
static inline float* PositionOf(const CEntity* entity) { return FrameOf(entity)->local.m[3]; }
static inline CInventory* InventoryOf(const CEntity* character) { return (CInventory*)((const CCharacter*)character)->inventory; }

// ---- Virtual functions of the entities ----

static inline void SetPosition(CEntity* entity, const Vec4* position) { CallThis<void>(VFUNC(entity, 0x3C), entity, position, (int32_t)1); }
static inline void SetMatrix(CEntity* entity, const Matrix* matrix) { CallThis<void>(VFUNC(entity, 0x40), entity, matrix); }
static inline void Spawn(CEntity* entity, const Vec4* position) { CallThis<void>(VFUNC(entity, 0x44), entity, position, (int32_t)0); }
static inline void SetVisible(CEntity* entity, int32_t visible) { CallThis<void>(VFUNC(entity, 0x64), entity, visible); }
static inline void DropItem(CEntity* character, void* item) { CallThis<void>(VFUNC(character, 0x80), character, item, (int32_t)1); }

// ---- Shared parts of the commands ----

// Creates an entity of the type. True if there is one; `entity` is set in any case.
static inline bool CreateOfType(CTypeData* typeData, CEntity** entity)
{
    *entity = nullptr;
    if (!IsValid(typeData)) {
        return false;
    }
    *entity = CreateEntity_004E12A0(typeData);
    return IsValid(*entity);
}

static inline bool CreateOfTypeName(const char* typeName, CEntity** entity)
{
    *entity = nullptr;
    return IsValid(typeName) && CreateOfType(FindTypeData_00410435(typeName), entity);
}

static inline void SetLocked(CEntity* entity)
{
    entity->flags |= kEntityLocked;
    if (entity->collisionObject) {
        AT(int32_t, entity->collisionObject, 0x2C) = 1;  // disabled
    }
}

// Hiding or showing the player: either way the model of the item in hand is hidden.
static inline void HideItemInHand(const CEntity* entity)
{
    if (entity->classFlags != kClassPlayer) {
        return;
    }
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(g_Player_00789490);
    if (item && item->clump) {
        Clump_t_HideAllAtomics_005BBFD0((Clump_t*)item->clump);
    }
}

// Ends climbing over an obstacle, if the character is doing so.
static inline void FinishClimbOver(CEntity* entity)
{
    if (AT(uint8_t, entity->physics, 0x94)) {
        CObstacleProbe_t_FinishClimbOver_0051C430(&((CPed*)entity)->obstacleProbe);
    }
}

// Names and places a new trigger.
static inline void FinishTrigger(CEntity* trigger, const char* name, const Vec4* position)
{
    CEntity_SetName_004E1D10(trigger, name);
    Spawn(trigger, position);
}

// Returns the name of the navigation area the character stands in. A character outside all
// areas has no name, and measuring it crashes, as in the original.
static inline void ReturnAreaName(CScriptVM* self, CEntity* ped)
{
    const char* name = nullptr;
    GraphNode_t* node = (GraphNode_t*)CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)ped);
    if (node) {
        GraphArea_t* area = g_GraphAreas_006DE104 + node->AreaIndex;
        if (area) {
            name = (const char*)area->Name;
        }
    }
    ReturnPointer(self, name);
    int32_t length = (int32_t)strlen(name);
    AT(int32_t, self, 0x44) = length;
    ScriptVM_t_PushParam_005E08D0(self, length);
}

static inline void SwitchWaypoints(CScriptVM* self, CEntity* entity, int32_t scriptLevel, const char* fromName)
{
    self->result = cAI_Manager_t_ScriptSwitchLinkedWaypoints_007B48D0(entity, scriptLevel, fromName);
    if (self->result == -1) {
        ReportError(kErrorNoWaypoints);
    }
}

// The slot of the item with this entity name, or -1.
static inline int32_t FindSlotByItemName(const CInventory* inventory, const char* name)
{
    const uint32_t numSlots = inventory->numSlots;
    CEntity** slots = (CEntity**)inventory->slots;
    for (uint32_t i = 0; i < numSlots; i++) {
        if (slots[i] && strcmp(slots[i]->name, name) == 0) {
            return (int32_t)i;
        }
    }
    return -1;
}

// The slot of the item of this type, found by the name of its type record, or -1.
static inline int32_t FindSlotByItemType(const CInventory* inventory, int32_t type)
{
    char recordName[64];
    Collectable_RecordNameFromType_00525D60(type, recordName);
    for (uint32_t i = 0; i < inventory->numSlots; i++) {
        CEntity* item = (CEntity*)inventory->slots[i];
        if (item && strcmp(*CEntity_GetTypeName_004E1DC0(item), recordName) == 0) {
            return (int32_t)i;
        }
    }
    return -1;
}

// Runs one game command, the one in self->opcode. An opcode outside the group halts the script.
// @fn 0x005D2B50 void(ecx)
extern "C" void CScriptVM_ExecuteGameCommands1_005D2B50(CScriptVM* self)
{
    switch (self->opcode) {
    // ---- Entities ----
    case kOpGetEntity: {
        const char* name = PopString(self);
        CEntity* entity = nullptr;
        if (IsValid(name)) {
            entity = FindEntityByName_004EC530(name);
            if (!entity) {
                entity = SpawnStoredEntity_00523F90(name);
            }
        }
        SetResultPointer(self, entity);
        break;
    }
    case kOpGetEntityPosition: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            ReturnPointer(self, PositionOf(entity));
        } else {
            ReturnPointer(self, &g_ZeroVector_0076CAC0);
        }
        break;
    }
    case kOpSpawnEntity: {
        const char* name = PopString(self);
        Vec4 position = PopVector(self);
        const char* typeName = PopString(self);
        CEntity* entity;
        if (CreateOfTypeName(typeName, &entity)) {
            if (IsValid(name)) {
                if (strcmp(name, g_AutoName_006D728C) == 0) {
                    name = MakeUniqueEntityName_005D2890();
                } else if (FindEntityByName_004EC530(name)) {
                    ReportError(kErrorNameInUse);
                    DeleteEntity_004E89F0(&entity);
                    self->result = 0;
                    break;
                }
                CEntity_SetName_004E1D10(entity, name);
            }
            if (entity) {
                Spawn(entity, &position);
                CEntity_SetPedTypeGlobal_004E8B00(entity);
            }
        }
        SetResultPointer(self, entity);
        break;
    }
    case kOpSpawnLockedEntity: {
        const char* name = PopString(self);
        Vec4 position = PopVector(self);
        const char* typeName = PopString(self);
        CEntity* entity;
        if (CreateOfTypeName(typeName, &entity)) {
            if (IsValid(name)) {
                if (strcmp(name, g_AutoName_006D728C) == 0) {
                    name = MakeUniqueEntityName_005D2890();
                }
                CEntity_SetName_004E1D10(entity, name);
            }
            SetLocked(entity);
            Spawn(entity, &position);
        }
        SetResultPointer(self, entity);
        break;
    }
    case kOpSpawnEntityFacing: {
        Vec4 direction = PopVector(self);
        const char* name = PopString(self);
        Vec4 position = PopVector(self);
        direction.w = 0.0f;
        position.w = 0.0f;
        const char* typeName = PopString(self);
        CEntity* entity;
        if (CreateOfTypeName(typeName, &entity)) {
            if (IsValid(name)) {
                bool nameInUse = false;
                if (strcmp(name, g_AutoName_006D728C) == 0) {
                    name = MakeUniqueEntityName_005D2890();
                } else if (FindEntityByName_004EC530(name)) {
                    nameInUse = true;
                }
                if (nameInUse) {
                    // Bug of the original: it goes on without the entity and crashes at SetMatrix.
                    ReportError(kErrorNameInUse);
                    DeleteEntity_004E89F0(&entity);
                    entity = nullptr;
                } else {
                    CEntity_SetName_004E1D10(entity, name);
                }
            }
            Matrix matrix;  // rows: right, up, forward, position
            Sub_00476DE0(&matrix);
            Vec3Normalise_0041A840(&direction);
            Vec4_t_Set_00414BF0(matrix.m[2], &direction);
            Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
            Vec3_Cross_0060D910(matrix.m[0], &up, &direction);
            Vec3Normalise_0041A840(matrix.m[0]);
            VecCross_00401AA0(matrix.m[1], &direction, matrix.m[0]);
            Vec3Normalise_0041A840(matrix.m[1]);
            matrix.m[3][0] = position.x;
            matrix.m[3][1] = position.y;
            matrix.m[3][2] = position.z;
            matrix.m[3][3] = position.w;
            SetMatrix(entity, &matrix);
        }
        SetResultPointer(self, entity);
        break;
    }
    case kOpMoveEntity: {
        PopInt(self);
        Vec4 position = PopVector(self);
        CEntity* entity = PopEntity(self);
        if (!IsValid(entity)) {
            break;
        }
        if (entity->classFlags == kClassPlayer) {
            CPed* ped = (CPed*)entity;
            if (CPedBodyAnim_t_IsInWallState_00402B00(ped->m_pBodyAnim)) {
                CPed_LeaveWallCover_00505360(ped, 1, 1);
                CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, 0);
                CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 1);
            }
            FinishClimbOver(entity);
            SetPosition(entity, &position);
            CCharacter_UpdateLightingFromGround_004F7020(g_Player_00789490, false);
        } else {
            if (entity->classFlags == kClassHunter) {
                FinishClimbOver(entity);
            }
            SetPosition(entity, &position);
        }
        break;
    }
    case kOpTurnEntity: {
        float angle = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
            Matrix_Rotate_0057F6A0(&FrameOf(entity)->local, &up, angle);
            Frame_t_MarkDirty_005C0820(FrameOf(entity));
        }
        break;
    }
    case kOpRemoveEntity: {
        CEntity* entity = PopEntity(self);
        if (!IsValid(entity)) {
            break;
        }
        CPlayer* player = g_Player_00789490;
        if (entity == player && (player->playerFlags & kPlayerFlag8)) {
            break;
        }
        bool isOwnEntity = entity == self->entity;
        DestroyEntity_005E0FF0(entity, 0);
        if (isOwnEntity) {
            self->state = kScriptEntityGone;
        }
        break;
    }
    case kOpRemoveEntityNow: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            DestroyEntity_005E0FF0(entity, 1);
            if (entity == self->entity) {
                self->state = kScriptEntityGone;
            }
        }
        break;
    }
    case kOpHideEntity: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            SetVisible(entity, 0);
            HideItemInHand(entity);
        }
        break;
    }
    case kOpShowEntity: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            SetVisible(entity, 1);
            HideItemInHand(entity);  // hides here too
        }
        break;
    }
    case kOpGetHealth: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            self->result = (int32_t)entity->health;
        }
        break;
    }
    case kOpSetHealth: {
        int32_t health = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            CEntity_SetHealth_004E1D20(entity, (float)health);
        }
        break;
    }
    case kOpDamageEntity: {
        int32_t damageClass = PopInt(self);
        int32_t damage = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            CallThis<void>(VFUNC(entity, 0x54), entity, (float)damage, damageClass, (int32_t)0, (int32_t)0);
        }
        break;
    }
    case kOpGetEntityName: {
        CEntity* entity = PopEntity(self);
        SetResultPointer(self, g_NullEntityName_006D7824);
        word_t length = strlen(g_NullEntityName_006D7824);
        if (IsValid(entity)) {
            SetResultPointer(self, entity->name);
            length = strlen(entity->name);
        }
        ScriptVM_t_PushParam_005E08D0(self, AT(word_t, self, 0x3C));
        ScriptVM_t_PushParam_005E08D0(self, length);
        break;
    }
    case kOpGetEntityTypeName: {
        CEntity* entity = PopEntity(self);
        SetResultPointer(self, g_NullEntityName_006D7824);
        word_t length = strlen(g_NullEntityName_006D7824);
        if (IsValid(entity)) {
            SetResultPointer(self, *CEntity_GetTypeName_004E1DC0(entity));
            length = strlen(entity->name);  // bug of the original: not the type name's length
        }
        ScriptVM_t_PushParam_005E08D0(self, AT(word_t, self, 0x3C));
        ScriptVM_t_PushParam_005E08D0(self, length);
        break;
    }
    case kOpGetEntityClass: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            self->result = (int32_t)CEntity_GetClassId_004E1DB0(entity);
        }
        break;
    }
    case kOpGetPlayer: {
        CPlayer* player = g_Player_00789490;
        IsValid(player);  // the answer is not used
        SetResultPointer(self, player);
        break;
    }
    case kOpGetPlayerPosition: {
        CPlayer* player = g_Player_00789490;
        float* position = PositionOf(player);
        IsValid(player);  // the answer is not used
        ReturnPointer(self, position);
        break;
    }
    case kOpGetEntityMatrix: {
        CEntity* entity = PopEntity(self);
        SetResultPointer(self, IsValid(entity) ? CEntity_GetWorldMatrix_00434B3C(entity) : nullptr);
        break;
    }
    case kOpGetNumLods: {
        CEntity* entity = PopEntity(self);
        self->result = -1;
        if (IsValid(entity)) {
            self->result = entity->numLods;
        }
        break;
    }
    case kOpLockDamageState: {
        word_t useLowDetail = PopWord(self);
        CEntity* entity = PopEntity(self);
        self->result = 0;
        if (IsValid(entity)) {
            self->result = (int32_t)CEntity_LockDamageState_004E2280(entity, useLowDetail);
        }
        break;
    }
    case kOpCallEntitySlot4C: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            CallThis<void>(VFUNC(entity, 0x4C), entity);  // come to rest (?)
        }
        break;
    }
    case kOpMakeDynamic: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            CEntity_SetDynamic_004E60D0(entity);
        }
        break;
    }
    case kOpCallPhysicsSlot38: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            CallThis<void>(VFUNC(entity->physics, 0x38), entity->physics);  // put to sleep (?)
        }
        break;
    }

    // ---- Level ----
    case kOpSetNextLevel: {
        int32_t level = PopInt(self);
        if (level < 0x80) {
            SetNextLevel_004B04B0(level);
        }
        break;
    }
    case kOpGetGameTime:
        self->result = (int32_t)g_GameTimeMs_006ECE6C;
        break;

    // ---- Switches and doors ----
    case kOpAttachToEntity: {
        CEntity* parent = PopEntity(self);
        CEntity* entity = PopEntity(self);
        if (!IsSwitchableEntity_005E0C80(entity)) {
            break;
        }
        if (HasClass(entity, kClassUseable)) {
            CUseable_AttachToEntity_00533C70(entity, parent);
        }
        if (HasClass(entity, kClassLight)) {
            CEntityLight_AttachTo_0052E210(entity, parent);
        }
        if (HasClass(entity, kClassSlideDoor)) {
            CSlideDoor_AttachEntity_00530A50(entity, parent);
        }
        if (HasClass(entity, kClassTrigger)) {
            ((CTrigger*)entity)->parent = parent;
        }
        break;
    }
    case kOpGetSwitchState: {
        CEntity* entity = PopEntity(self);
        int32_t isOn = -1;
        if (IsEntityTypeA0001_005E0AE0(entity)) {
            isOn = (int32_t)CSwitch_IsOn_005312B0(entity);
        }
        self->result = isOn;
        break;
    }
    case kOpSetSwitchState: {
        int32_t on = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityTypeA0001_005E0AE0(entity)) {
            CSwitch_SetState_005312E0(entity, on);
        }
        break;
    }
    case kOpGetDoorState: {
        CEntity* entity = PopEntity(self);
        int32_t state = -1;
        if (IsEntityType60001_005E0B10(entity, 0)) {
            state = CDoorPhysics_IsClosed_0052B660(entity->physics) ? 2 : 0;
        } else if (IsEntityType200001_005E0B40(entity, 1)) {
            state = ((CSlideDoor*)entity)->state;
        }
        self->result = state;
        break;
    }
    case kOpSetDoorState: {
        int32_t state = PopInt(self);
        CEntity* entity = PopEntity(self);
        // a hinged door is left alone
        if (!IsEntityType60001_005E0B10(entity, 0) && IsEntityType200001_005E0B40(entity, 1)) {
            CSlideDoor_SetState_00530850(entity, state);
        }
        break;
    }
    case kOpLockEntity: {
        CEntity* entity = PopEntity(self);
        if (!IsValid(entity)) {
            break;
        }
        if (HasClass(entity, kClassDoor)) {
            CDoor_Lock_004033C0(entity);
        } else if (HasClass(entity, kClassCharacter)) {
            ReportError(kErrorCannotLock);
        } else {
            SetLocked(entity);
        }
        break;
    }
    case kOpUnlockEntity: {
        CEntity* entity = PopEntity(self);
        if (!IsValid(entity)) {
            break;
        }
        if (HasClass(entity, kClassDoor)) {
            CDoor_Unlock_0052BC20(entity);
            break;
        }
        CPointMassPhysics* physics = (CPointMassPhysics*)entity->physics;
        if (physics) {
            CallThis<void>(VFUNC(physics, 0x44), physics);
        }
        entity->flags &= ~kEntityLocked;
        if (entity->collisionObject) {
            AT(int32_t, entity->collisionObject, 0x2C) = 0;  // enabled
        }
        if (physics && ((CPhysicsTypeData*)physics->typeData)->physicsClass == kPhysicsHanging) {
            CEntity_SetDynamic_004E60D0(entity);
        }
        break;
    }
    case kOpIsEntityLocked: {
        CEntity* entity = PopEntity(self);
        self->result = IsValid(entity) ? (entity->flags & kEntityLocked) != 0 : 0;
        break;
    }

    // ---- Triggers ----
    case kOpResetTrigger: {
        word_t value = PopWord(self);
        CEntity* trigger = PopEntity(self);
        if (IsEntityType400001_005E0B70(trigger)) {
            CTrigger_Reset_00533170(trigger, value);
        }
        break;
    }
    case kOpCreateSphereTrigger: {
        const char* name = PopString(self);
        float radius = PopFloat(self);
        Vec4 centre = PopVector(self);
        if (FindEntityByName_004EC530(name)) {
            self->result = 0;
            break;
        }
        CEntity* trigger;
        if (CreateOfType(FindTypeData_00410435("Trigger"), &trigger)) {
            CTrigger_SetSphere_00533190(trigger, centre, radius);
            FinishTrigger(trigger, name, &centre);
        }
        ReturnPointer(self, trigger);
        break;
    }
    case kOpCreateBoxTrigger: {
        const char* name = PopString(self);
        Vec4 end = PopVector(self);
        Vec4 start = PopVector(self);
        if (FindEntityByName_004EC530(name)) {
            self->result = 0;
            break;
        }
        CEntity* trigger;
        if (CreateOfType(FindTypeData_00410435(g_TriggerRecord_006D781C), &trigger)) {
            CTrigger_SetBox_00533250(trigger, &start, &end);
            FinishTrigger(trigger, name, &start);
        }
        ReturnPointer(self, trigger);
        break;
    }
    case kOpCreateAxisBoxTrigger: {
        const char* name = PopString(self);
        Vec4 max = PopVector(self);
        Vec4 min = PopVector(self);
        if (FindEntityByName_004EC530(name)) {
            self->result = 0;
            break;
        }
        CEntity* trigger;
        if (CreateOfType(FindTypeData_00410435(g_TriggerRecord_006D781C), &trigger)) {
            CTrigger_SetAxisBox_00533330(trigger, &min, &max);
            FinishTrigger(trigger, name, &min);
        }
        ReturnPointer(self, trigger);
        break;
    }
    case kOpHasEnteredTrigger: {
        self->result = 0;
        CEntity* entity = PopEntity(self);
        CEntity* trigger = PopEntity(self);
        if (IsEntityType400001_005E0B70(trigger)) {
            self->result = CTrigger_HasEntityEntered_00531A20(trigger, entity);
        }
        break;
    }
    case kOpIsInsideTrigger: {
        CEntity* entity = PopEntity(self);
        CEntity* trigger = PopEntity(self);
        if (IsEntityType400001_005E0B70(trigger)) {
            self->result = CTrigger_IsEntityInside_00531A80(trigger, entity) != 0;
        }
        break;
    }
    case kOpWasInsideTrigger: {
        CEntity* entity = PopEntity(self);
        CEntity* trigger = PopEntity(self);
        if (IsEntityType400001_005E0B70(trigger)) {
            self->result = CTrigger_WasEntityInside_005D2AD0(trigger, entity) != 0;
        }
        break;
    }
    case kOpSetTriggerRadius: {
        float radius = PopFloat(self);
        CEntity* trigger = PopEntity(self);
        if (IsEntityType400001_005E0B70(trigger)) {
            CTrigger_SetRadius_00531600(trigger, radius);
        }
        break;
    }

    // ---- Effects ----
    case kOpCreateEffect: {
        const char* name = PopString(self);
        CSpecialEffect* effect = nullptr;
        if (IsValid(name)) {
            effect = CEffectManager_t_CreateEffect_005F3FB0(name);
            IsValid(effect);  // the answer is not used
        }
        SetResultPointer(self, effect);
        break;
    }
    case kOpStartEffect: {
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            CallThis<void>(VFUNC(effect, 0x10), effect);  // (?) starts it
        }
        break;
    }
    case kOpDestroyEffect: {
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            CEffectManager_t_DestroyEffect_005F44E0(effect, 1);
        }
        break;
    }
    case kOpSetEffectPosition: {
        Vec4 position = PopVector(self);
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            effect->position[0] = position.x;
            effect->position[1] = position.y;
            effect->position[2] = position.z;
            effect->position[3] = position.w;
        }
        break;
    }
    case kOpSetEffectDirection: {
        Vec4 direction = PopVector(self);
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            effect->direction[0] = direction.x;
            effect->direction[1] = direction.y;
            effect->direction[2] = direction.z;
            effect->direction[3] = direction.w;
        }
        break;
    }
    case kOpSetEffectRadius: {
        float radius = PopFloat(self);
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            effect->radius = radius;
        }
        break;
    }
    case kOpSetEffectPauseLength: {
        float length = PopFloat(self);
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            effect->pauseLength = length;
        }
        break;
    }
    case kOpSetEffectPauseCycle: {
        float cycle = PopFloat(self);
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(effect)) {
            effect->pauseCycle = cycle;
        }
        break;
    }
    case kOpAttachEffect: {
        Matrix* parentMatrix = (Matrix*)PopWord(self);
        CParticleEffect* effect = PopEffect(self);
        if (IsValid(parentMatrix) && IsValid(effect)) {
            effect->parentMatrix = parentMatrix;
        }
        break;
    }

    // ---- Items ----
    case kOpGiveItem: {
        int32_t select = PopInt(self);
        CEntity* character = PopEntity(self);
        int32_t type = PopInt(self);
        self->result = 0;
        if (IsCharacter_005E0BD0(character)) {
            self->result = CCharacter_GiveInventoryItem_004F6500((CCharacter*)character, type, select);
        }
        break;
    }
    case kOpPickUpItem: {
        CEntity* item = PopEntity(self);
        CEntity* character = PopEntity(self);
        self->result = -1;
        if (IsCharacter_005E0BD0(character) && IsCollectable_005E0BA0(item)) {
            CallThis<void>(VFUNC(item, 0x78), item, character, (int32_t)1, (int32_t)0, (int32_t)0);
        }
        break;
    }
    case kOpDropItem: {
        CEntity* item = PopEntity(self);
        CEntity* character = PopEntity(self);
        if (IsCharacter_005E0BD0(character) && IsCollectable_005E0BA0(item)) {
            DropItem(character, item);
        }
        break;
    }
    case kOpDropItemInSlot: {
        int32_t slot = PopInt(self);
        CEntity* character = PopEntity(self);
        if (!IsCharacter_005E0BD0(character)) {
            break;
        }
        if (slot < 0 || slot >= (int32_t)InventoryOf(character)->numSlots) {
            ReportError(kErrorBadSlot);
            break;
        }
        void* item = InventoryOf(character)->slots[slot];
        if (item) {
            DropItem(character, item);
        }
        break;
    }
    case kOpDropCurrentItem: {
        CEntity* character = PopEntity(self);
        if (!IsCharacter_005E0BD0(character)) {
            break;
        }
        CPed* ped = (CPed*)character;
        CPed_ClearInputs_0051C5B0(ped);
        CPedTorsoAnim_t_RequestDefault_0041F300(ped->m_pTorsoAnim, 1);
        CPedTorsoAnim_t_ForceStateChange_00493740(ped->m_pTorsoAnim, 1);
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
        if (item) {
            DropItem(ped, item);
        }
        break;
    }
    case kOpSelectSlot: {
        int32_t slot = PopInt(self);
        CEntity* character = PopEntity(self);
        if (!IsCharacter_005E0BD0(character)) {
            break;
        }
        // Bug of the original: "or" where "and" was meant, so nearly every number passes.
        if (slot >= 0 || slot <= (int32_t)InventoryOf(character)->numSlots) {
            CPed_SwitchToInventorySlot_00506BE0((CPed*)character, slot, 0);
        } else {
            ReportError(kErrorBadSlot);
        }
        break;
    }
    case kOpHasItem: {
        self->result = 0;
        CEntity* item = PopEntity(self);
        CEntity* character = PopEntity(self);
        if (IsCharacter_005E0BD0(character) && IsCollectable_005E0BA0(item)) {
            self->result = (int32_t)CInventory_ContainsItem_00572590(InventoryOf(character), item);
        }
        break;
    }
    case kOpFindSlotByItemName: {
        const char* name = PopString(self);
        CEntity* character = PopEntity(self);
        int32_t slot = -1;
        if (IsCharacter_005E0BD0(character) && InventoryOf(character)) {
            slot = FindSlotByItemName(InventoryOf(character), name);
        }
        self->result = slot;
        break;
    }
    case kOpFindSlotByItemType: {
        int32_t type = PopInt(self);
        CEntity* character = PopEntity(self);
        int32_t slot = -1;
        if (IsCharacter_005E0BD0(character) && InventoryOf(character)) {
            slot = FindSlotByItemType(InventoryOf(character), type);
        }
        self->result = slot;
        break;
    }
    case kOpFindItemByName: {
        const char* name = PopString(self);
        CEntity* character = PopEntity(self);
        CCollectable* item = nullptr;
        if (IsCharacter_005E0BD0(character) && InventoryOf(character)) {
            item = CInventory_FindItemByName_00572650(InventoryOf(character), name);
        }
        SetResultPointer(self, item);
        break;
    }
    case kOpFindSlotIndex: {
        int32_t type = PopInt(self);
        CEntity* character = PopEntity(self);
        if (IsCharacter_005E0BD0(character)) {
            self->result = CInventory_FindSlotIndex_00572740(InventoryOf(character), type);
        }
        break;
    }
    case kOpAddAmmo: {
        word_t rounds = PopWord(self);
        int32_t type = PopInt(self);
        CEntity* character = PopEntity(self);
        self->result = 0;
        if (!IsCharacter_005E0BD0(character) || !InventoryOf(character)) {
            break;
        }
        CCollectable* item = CInventory_FindItemByTypeId2_005726F0(InventoryOf(character), type);
        if (!item || !HasClass(item, kClassWeapon)) {
            break;
        }
        CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)item)->primaryShot;
        if (weapon && CWeapon_GetClass_00603490(weapon) == 3) {
            Sub_005D2B30(weapon, rounds);
            self->result = 1;
        }
        break;
    }
    case kOpGetCurrentItemType: {
        CEntity* character = PopEntity(self);
        self->result = 0;
        if (IsCharacter_005E0BD0(character)) {
            CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F((CCharacter*)character);
            if (item) {
                self->result = ((CCollectableTypeData*)item->typeData)->collectableType;
            }
        }
        break;
    }

    // ---- Characters ----
    case kOpGetPlayerDetection: {
        CEntity* character = PopEntity(self);
        if (IsCharacter_005E0BD0(character)) {
            CSenses* senses = CallThis<CSenses*>(VFUNC(character, 0x5C), character);
            AT(float, &self->result, 0) = CVision_t_GetPlayerDetection_004A88F0((CVision_t*)senses->vision);
        }
        break;
    }
    case kOpSwitchWaypoints: {
        int32_t scriptLevel = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (entity) {
            SwitchWaypoints(self, entity, scriptLevel, nullptr);
        }
        break;
    }
    case kOpSwitchNamedWaypoints: {
        const char* fromName = PopString(self);
        int32_t scriptLevel = PopInt(self);
        CEntity* entity = PopEntity(self);
        SwitchWaypoints(self, entity, scriptLevel, fromName);
        break;
    }
    case kOpGetPlayerAreaName:
        ReturnAreaName(self, g_Player_00789490);
        break;
    case kOpGetPedAreaName: {
        CEntity* entity = PopEntity(self);
        if (IsValid(entity)) {
            ReturnAreaName(self, entity);
        }
        break;
    }
    case kOpGetPedAreaNameUnchecked:
        ReturnAreaName(self, PopEntity(self));
        break;

    // ---- Lights ----
    case kOpCreateLight: {
        int32_t lightsEverything = PopInt(self);
        Vec4 position = PopVector(self);
        CEntityLight* light = nullptr;
        CTypeData* typeData = FindTypeData_00410435("light");
        if (typeData) {
            light = (CEntityLight*)CreateEntity_004E12A0(typeData);
            if (light) {
                CEntityLight_SetLightType_0052D810(light, 0);
                if (!lightsEverything) {
                    ((Light_t*)light->light)->flags &= ~3u;  // neither objects nor the map (?)
                }
                Spawn(light, &position);
            }
        }
        SetResultPointer(self, light);
        break;
    }
    case kOpSetLightColour: {
        const uint32_t rgba = *(const uint32_t*)PopWord(self);  // red in the low byte
        CEntity* light = PopEntity(self);
        if (IsEntityLight_005E0C30(light)) {
            Vec4 colour;
            colour.w = (float)((int32_t)(rgba >> 24) / 255.0);
            colour.x = (float)((int32_t)(rgba & 0xFF) / 255.0);
            colour.y = (float)((int32_t)(rgba >> 8 & 0xFF) / 255.0);
            colour.z = (float)((int32_t)(rgba >> 16 & 0xFF) / 255.0);
            CEntityLight_SetColour_00403201((CEntityLight*)light, &colour);
        }
        break;
    }
    case kOpTurnLightOff: {
        CEntity* light = PopEntity(self);
        if (IsEntityLight_005E0C30(light)) {
            CEntityLight_TurnOff_0052D490((CEntityLight*)light);
        }
        break;
    }
    case kOpTurnLightOn: {
        CEntity* light = PopEntity(self);
        if (IsEntityLight_005E0C30(light)) {
            CEntityLight_TurnOn_0052D410((CEntityLight*)light);
        }
        break;
    }
    case kOpClearLightEffect: {
        CEntity* entity = PopEntity(self);
        if (IsEntityLight_005E0C30(entity)) {
            CEntityLight* light = (CEntityLight*)entity;
            light->effectType = 0;
            light->effectTimeLeft = 0;
            light->effectDuration = 0;
            light->flickerOnTime = 0;
            light->flickerOffTime = 0;
            AT(int32_t, light, 0x1D8) = 0;
            light->switchOffAfterDuration = false;
            AT(uint8_t, light, 0x229) = 1;
        }
        break;
    }
    case kOpSetLightFlicker: {
        word_t a5 = PopWord(self);
        word_t a4 = PopWord(self);
        word_t a3 = PopWord(self);
        word_t a2 = PopWord(self);
        CEntity* light = PopEntity(self);
        if (IsEntityLight_005E0C30(light)) {
            CEntityLight_SetEffect_005371E0((CEntityLight*)light, 2, a2, a3, a4, a5);
        }
        break;
    }

    // ---- Scripts ----
    case kOpStartScript: {
        const char* scriptName = PopString(self);
        const char* entityName = PopString(self);
        self->result = IsValid(scriptName) && IsValid(entityName) && StartScriptOn_005DF080(scriptName, entityName) != 0;
        break;
    }
    case kOpStopScript: {
        const char* scriptName = PopString(self);
        const char* entityName = PopString(self);
        self->result = IsValid(scriptName) && IsValid(entityName) && StopScriptOnEntity_005DE960(scriptName, entityName) != 0;
        break;
    }
    case kOpRemoveScript: {
        const char* scriptName = PopString(self);
        const char* entityName = PopString(self);
        int32_t removed = 0;
        if (IsValid(scriptName) && IsValid(entityName)) {
            if (IsScriptOnEntity_005DE920(scriptName, entityName, self)) {
                removed = 1;
                self->state = kScriptRemoved;  // it is this script: it goes once it has returned
            } else {
                removed = RemoveScriptFrom_005DE8A0(scriptName, entityName, 1) != 0;
            }
        }
        self->result = removed;
        break;
    }
    case kOpEndEvent:
        self->state = kScriptEventHandled;
        break;
    case kOpRemoveThisScript:
        self->state = kScriptRemoved;
        break;

    // ---- Input ----
    case kOpEnableInput:
        g_InputEnabled_006B17C4 = 1;
        break;
    case kOpDisableInput:
        g_InputEnabled_006B17C4 = 0;
        break;
    case kOpClearMouse:
        ClearMouseState_004B00B0();
        break;
    case kOpWasButtonPressed:
        self->result = Pad_WasPressed_0053D5E0((uint32_t)PopInt(self)) != 0;
        break;
    case kOpIsButtonNewlyDown: {
        uint32_t mask = (uint32_t)PopInt(self);
        self->result = g_InputEnabled_006B17C4 != 0 && (g_ButtonsPrevious_0076BE98 & mask) == 0 &&
                       (g_ButtonsDown_0076BE8C & mask) != 0;
        break;
    }

    // ---- Messages ----
    case kOpShowMessage: {
        char* key = PopString(self);
        if (g_SaveProfile_007604B0->execType == 0) {
            RemapNonInvertedTextKey_005D28F0(key);
        }
        int32_t duration;
        const wchar16* text = CText_GetText_0056B730(&g_LevelText_0075FC88, key, &duration);
        if (!text || text[0] == 0) {
            ReportError(kErrorNoText);
            self->result = 0;
            break;
        }
        int32_t timeLeft = (int32_t)CTextOverlay_GetTimeLeft_0058A250(&g_TextOverlayA_006B3FB8);
        if (timeLeft > 0) {
            char warning[256] = {0};  // formatted, then dropped: the output call is gone
            _snprintf(warning, sizeof(warning),
                      "Message [%s] replaced old one %ims too early! Put more space between them.", key, timeLeft);
        }
        if (!HudManager_t_IsItemActive_00559ED0(HudManager_t_GetInstance_0041CD6C(), 12)) {
            CTextOverlay_SetText_0058B2B0(&g_TextOverlayA_006B3FB8, text, 1, duration);
        }
        break;
    }
    case kOpGetMessageFlag:
        self->result = g_MessageFlag_006BA350;
        break;
    case kOpClearMessageFlag:
        g_MessageFlag_006BA350 = 0;
        CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayA_006B3FB8, 0);
        break;

    // ---- Commands that only take their parameters, or store them ----
    case kOpIgnoreInt:
    case kOpIgnoreInt2:
        PopInt(self);
        break;
    case kOpIgnoreTwoFloats:
    case kOpIgnoreTwoFloats2:
        PopFloat(self);
        PopFloat(self);
        self->result = 0;
        break;
    case kOpSetValue6BA36C:
        g_006BA36C = PopInt(self);
        break;
    case kOpSetValue6BA374:
        g_006BA374 = PopInt(self);
        break;

    // ---- Movers ----
    case kOpGetMoverState: {
        CEntity* mover = PopEntity(self);
        self->result = IsEntityType4000001_005E0CE0(mover) ? ((CMover*)mover)->state : -1;
        break;
    }
    case kOpSetMoverState: {
        int32_t state = PopInt(self);
        CEntity* mover = PopEntity(self);
        if (IsEntityType4000001_005E0CE0(mover)) {
            CMover_SetState_0052F490(mover, state);
        }
        break;
    }
    case kOpGetMoverTarget: {
        CEntity* mover = PopEntity(self);
        ReturnPointer(self, IsEntityType4000001_005E0CE0(mover) ? ((CMover*)mover)->targetPosition : nullptr);
        break;
    }
    case kOpSetMoverTarget: {
        Vec4 target = PopVector(self);
        CEntity* mover = PopEntity(self);
        if (IsEntityType4000001_005E0CE0(mover)) {
            Sub_005D2800(mover, target.x, target.y, target.z, target.w);
        }
        break;
    }
    case kOpStartMover: {
        CEntity* mover = PopEntity(self);
        if (IsEntityType4000001_005E0CE0(mover)) {
            CMover_Start_0052F5E0(mover);
        }
        break;
    }
    case kOpHasMoverArrived: {
        CEntity* mover = PopEntity(self);
        if (IsEntityType4000001_005E0CE0(mover)) {
            self->result = CMover_HasReachedTarget_0052F570(mover);
        }
        break;
    }
    case kOpSetMoverSpeed: {
        float speed = PopFloat(self);
        CEntity* mover = PopEntity(self);
        if (IsEntityType4000001_005E0CE0(mover)) {
            ((CMover*)mover)->speed = (float)fabs(speed);
        }
        break;
    }
    case kOpSetMoverNextState: {
        int32_t state = PopInt(self);
        CEntity* mover = PopEntity(self);
        if (IsEntityType4000001_005E0CE0(mover)) {
            ((CMover*)mover)->nextState = state;
        }
        break;
    }

    // ---- Cutscenes and camera ----
    case kOpStartCutscene: {
        CPlayer* player = g_Player_00789490;
        if (cAI_Manager_t_IsExecutionActive_0042F6D0(g_AiManager_006E5F78) || !player || player->actState == kActDead ||
            player->health < 0.0f) {
            // Not now: sleep for a moment, then run this same command again.
            self->sleepDuration = 1;
            self->sleepStart = (int32_t)Clock_t_GetGameTimeMs_004B1810();
            self->programCounter -= 4;
            self->savedState = self->state;
            self->state = kScriptSleeping;
        } else {
            StartCutscene_005D02B0();
        }
        if (g_GameState_006D3834 != 1) {
            SetCutsceneScript_005D06B0(self);
        }
        break;
    }
    case kOpEndCutscene:
        PopInt(self);  // handed to EndCutscene, which ignores it
        EndCutscene_004362AB();
        CutsceneCamera_t_Reset_00583B10(&g_CutsceneCamera_0077E640, true);
        AT(uint8_t, &g_CutsceneCamera_0077E640, 0) = 1;
        break;
    case kOpCameraLookAt: {
        word_t timeMs = PopWord(self);
        Vec4 target = PopVector(self);
        CameraLookAtTimed_005D2830(&target, timeMs);
        break;
    }
    case kOpCamera14C: {
        word_t a2 = PopWord(self);
        float a1 = PopFloat(self);
        Sub_005D2860(a1, a2);
        break;
    }
    default:
        self->state = kScriptHalted;
        break;
    }
}
