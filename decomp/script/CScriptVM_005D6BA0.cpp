// Script commands 0x1DB to 0x306, the third of the four groups. Each command takes its arguments
// off the VM's stack, last one first, and leaves its answer, if it has one, in CScriptVM::result.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CameraShake_t.h"
#include "mh2/classes/FlagSet20_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/Timer_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cDMAudio.h"

// CScriptVM::opcode, the commands CScriptVM_ExecuteGameCommands3 handles. The names are ours.
enum ScriptGameCommand3 : int32_t {
    kCmdCountTriggerEntities = 0x1DB,
    kCmdGetTriggerEntityName = 0x1DC,
    kCmdSetLightValue = 0x1DE,
    kCmdAiRemoveGoalDefinition = 0x1DF,
    kCmdFreezePlayer = 0x1E1,
    kCmdAiSetSubpackRange = 0x1E3,
    kCmdSetCameraShake = 0x1E5,
    kCmdEnableCameraShake = 0x1EB,
    kCmdAiGetSubpackEntityName = 0x1EC,
    kCmdSetHunterConditionPercent = 0x1ED,
    kCmdSetHunterLowHealth = 0x1EE,
    kCmdSetHunterRunTime = 0x1EF,
    kCmdSetHunterWalkSpeed = 0x1F0,
    kCmdSetHunterRunSpeed = 0x1F1,
    kCmdAiDefineGoalGotoNode = 0x1F2,
    kCmdAiDefineGoalGotoEntity = 0x1F6,
    kCmdAiDefineGoalOrbit = 0x1FA,
    kCmdAiDefineGoalGuardAtEntity = 0x1FC,
    kCmdIdleFacingEntity = 0x1FD,
    kCmdAiPlayCommunication = 0x1FE,
    kCmdAiDefineGoalCoverSeek = 0x200,
    kCmdAiDefineGoalCoverSeekAlt = 0x201,
    kCmdAiEnableSpeechType = 0x203,
    kCmdEndLevel1 = 0x204,
    kCmdAiModifyGoalC0 = 0x208,
    kCmdAiSetCrouchOverride = 0x209,
    kCmdAddTriggerFilter = 0x210,
    kCmdRemoveTriggerFilter = 0x211,
    kCmdRunUntimed = 0x215,
    kCmdRunTimed = 0x216,
    kCmdAiCancelAnim = 0x217,
    kCmdAiReturnToIdle = 0x218,
    kCmdHunterNothing = 0x219,
    kCmdSetBurstDelayMin = 0x222,
    kCmdSetBurstDelayMax = 0x223,
    kCmdSetBurstDurationMin = 0x224,
    kCmdSetBurstDurationMax = 0x225,
    kCmdCameraStartTargetBlend = 0x226,
    kCmdCameraStopTargetBlend = 0x227,
    kCmdAiModifyGoalC4 = 0x23F,
    kCmdAiSetWeaponDrawnOverride = 0x240,
    kCmdAddLevelGoal = 0x241,
    kCmdRemoveLevelGoal = 0x242,
    kCmdSetPedHeldSlotParam = 0x245,
    kCmdSetPedHeadTexture = 0x248,
    kCmdPedLookAtPosition = 0x249,
    kCmdPedClearAutoFlag4 = 0x24A,
    kCmdAiDefineGoalHideNamed = 0x24B,
    kCmdAiDefineGoalHide = 0x24C,
    kCmdAiSetNavTacticsFlag = 0x24E,
    kCmdAiSetDiedByKill = 0x24F,
    kCmdIsPedHoldingGun = 0x250,
    kCmdIsExecutionActive = 0x251,
    kCmdIsPedDead = 0x252,
    kCmdAiSetSubpackBoundaryDistance = 0x253,
    kCmdPedStopLookingAtEntity = 0x254,
    kCmdPedLookAtEntity = 0x255,
    kCmdNumberToString = 0x25B,
    kCmdPlaySoundFromEntity = 0x25C,
    kCmdPlaySoundAtPosition = 0x25D,
    kCmdLoopSoundFromEntity = 0x25E,
    kCmdStopSound = 0x260,
    kCmdIsSoundFinished = 0x261,
    kCmdSetCameraFlag3B8 = 0x262,
    kCmdSetCameraFlag3B9 = 0x263,
    kCmdSetCameraFlag3BA = 0x264,
    kCmdSetCameraFlag3BB = 0x265,
    kCmdAiSetHuntFollowMode = 0x266,
    kCmdAiDefineGoalMeleeAttackVector = 0x269,
    kCmdAiDefineGoalShootVector = 0x26A,
    kCmdSetPedFlag200000 = 0x26B,
    kCmdSetGunAmmo = 0x26C,
    kCmdAiDisableEntityCollision = 0x26D,
    kCmdAiSetReactToEnemies = 0x26E,
    kCmdAiIsEntityFlag100Set = 0x26F,
    kCmdAiTriggerSoundPlain = 0x271,
    kCmdAiSetPedByte26C = 0x272,
    kCmdSetPedMeleeTrait = 0x277,
    kCmdSetCameraFlag3BC = 0x279,
    kCmdSetAllCameraFlags = 0x27A,
    kCmdSetPedDeathTimer = 0x27B,
    kCmdPlayDirectorSpeech = 0x27C,
    kCmdNothing1 = 0x27E,
    kCmdShowHudItem = 0x27F,
    kCmdPlayerVirtual1C0 = 0x280,
    kCmdClearPedFlag800000 = 0x282,
    kCmdSetCounterRange = 0x286,
    kCmdIsPlayerInShadow = 0x289,
    kCmdAiCopySubpackAreas = 0x28B,
    kCmdGetLevelRestarts = 0x28C,
    kCmdEndLevel0 = 0x28E,
    kCmdShowSubtitle = 0x28F,
    kCmdPlayEffect = 0x290,
    kCmdScriptControlPlayer = 0x291,
    kCmdIsPlayerActFinished = 0x292,
    kCmdPlayerGotoNode = 0x293,
    kCmdPlayerPlayAnim = 0x294,
    kCmdPlayerEndAnim = 0x296,
    kCmdAllowLockOn = 0x297,
    kCmdSetDoorTargetAngle = 0x298,
    kCmdClearDoorTargetAngle = 0x299,
    kCmdSetPedBoxCollision = 0x29A,
    kCmdAiPlaySpecificSpeechAnim = 0x29B,
    kCmdAiPlaySpecificSpeech = 0x29C,
    kCmdShowSubtitle2 = 0x29D,
    kCmdCreateExplosion = 0x29E,
    kCmdGetDifficulty = 0x29F,
    kCmdRemoveCollectable = 0x2A0,
    kCmdSpawnEntity = 0x2A1,
    kCmdDisableEntityCollision = 0x2A2,
    kCmdShowRubbish = 0x2A4,
    kCmdAiIsGoalInSubpack = 0x2A5,
    kCmdForceWeather = 0x2A6,
    kCmdSetMaxRats = 0x2A8,
    kCmdAiSetAllowCombat = 0x2A9,
    kCmdAiSetAllowCombatForAll = 0x2AA,
    kCmdAiMakeEntityUse = 0x2AE,
    kCmdAiSetEntityWordDC = 0x2AF,
    kCmdPreparePedForAnim = 0x2B0,
    kCmdIncrementSecondHunterCount = 0x2B1,
    kCmdBlinkHudItem = 0x2B2,
    kCmdIsPlayerCarryingBody = 0x2B3,
    kCmdPlayerDropBody = 0x2B4,
    kCmdCameraZoom = 0x2B5,
    kCmdAiTriggerSoundUniqueNoRadar = 0x2B7,
    kCmdAiTriggerSoundNoRadar = 0x2B8,
    kCmdSetEntityDynamic = 0x2B9,
    kCmdHangEntity = 0x2BA,
    kCmdSetCameraOverride = 0x2BB,
    kCmdSetCameraOverridePosition = 0x2BC,
    kCmdPlayerFreeHands = 0x2BE,
    kCmdPlayerReleaseWeaponSwitch = 0x2BF,
    kCmdExplodePedHead = 0x2C0,
    kCmdSetLevelSoundSample = 0x2C1,
    kCmdIsValidLoopSlot = 0x2C2,
    kCmdPlayLevelSoundOnEntity = 0x2C3,
    kCmdPlayLevelSoundAtPosition = 0x2C4,
    kCmdLoopLevelSoundOnEntity = 0x2C5,
    kCmdClearLevelSound = 0x2C7,
    kCmdIsLevelSoundFinished = 0x2C8,
    kCmdPreloadStream = 0x2C9,
    kCmdIsStreamReady = 0x2CA,
    kCmdPlayStream = 0x2CB,
    kCmdSetCameraOverrideLookAt = 0x2CD,
    kCmdStopStream = 0x2CE,
    kCmdIsStreamFinished = 0x2CF,
    kCmdSetCountdown = 0x2D0,
    kCmdStartCountdown = 0x2D1,
    kCmdStopCountdown = 0x2D2,
    kCmdIsCountdownFinished = 0x2D3,
    kCmdShowCountdown = 0x2D4,
    kCmdHideCountdown = 0x2D5,
    kCmdNothing2 = 0x2D6,
    kCmdAiSetPedFlags308Bit1 = 0x2D7,
    kCmdPedPlayAnimAtPosition = 0x2D8,
    kCmdSetHunterDropAmmo = 0x2D9,
    kCmdSetColourRampFlag = 0x2DA,
    kCmdStartColourRamp = 0x2DB,
    kCmdIsDirectorSpeechActive = 0x2DC,
    kCmdIsSubtitleActive = 0x2DD,
    kCmdSetSubtitleUpdateFrequency = 0x2DE,
    kCmdGetTotalAmmo = 0x2DF,
    kCmdAddMapMarker = 0x2E0,
    kCmdRemoveMapMarker = 0x2E1,
    kCmdIsPlayerAtWall = 0x2E4,
    kCmdSetObjectUsable = 0x2E5,
    kCmdIgnoreArgument1 = 0x2E6,
    kCmdIsColourRampOn = 0x2E7,
    kCmdSetHunterCounts = 0x2E8,
    kCmdIsInventorySlotOfKind = 0x2E9,
    kCmdIgnoreArgument2 = 0x2EA,
    kCmdAiDoesLeaderHaveSubpack = 0x2EB,
    kCmdIsPlayerSneakWalking = 0x2EC,
    kCmdIsPlayerSneakRunning = 0x2ED,
    kCmdIsPlayerRunning = 0x2EE,
    kCmdIsPlayerSprinting = 0x2EF,
    kCmdIsPlayerHoldingObject = 0x2F0,
    kCmdAiIsEntityFlag104Set = 0x2F1,
    kCmdGetExecutionLevel = 0x2F2,
    kCmdCreateEffect = 0x2F3,
    kCmdDestroyEffect = 0x2F4,
    kCmdIsCutsceneRunning = 0x2F5,
    kCmdClearSubtitle = 0x2F6,
    kCmdDisableInventory = 0x2F8,
    kCmdSetBodyCount = 0x2F9,
    kCmdIncrementBodyCount = 0x2FB,
    kCmdDecrementBodyCount = 0x2FC,
    kCmdShowBodyCount = 0x2FD,
    kCmdGetInvertLook = 0x2FF,
    kCmdClearLevelGoals = 0x300,
    kCmdAiSetPedFlags308Bit20 = 0x301,
    kCmdSetLevelFlag = 0x302,
    kCmdGetLevelFlag = 0x303,
    kCmdIsLevelRecordSet = 0x304,
    kCmdIgnoreArgument3 = 0x306,
};

// CScriptVM::state
enum ScriptState : int32_t {
    SCRIPT_HALTED = 0,
    SCRIPT_RUNNING = 1,
    SCRIPT_UNTIMED = 4,  // (?)
};

// CEntity::classFlags
enum : uint32_t {
    CLASS_AUTO_PED = 0xF,
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,
};

enum : uint32_t { PLAYER_CARRYING = 0x200000 };  // CPlayer::playerFlags: carries a body

enum {
    WEAPON_CLASS_AMMO = 3,   // what CWeapon_GetClass returns for guns
    ACT_STATE_DEAD = 0x1B,   // CAutoPed::actState
    PHYSICS_HANGING = 5,     // CPhysicsTypeData::physicsClass
    SCRIPT_SHAKE_SET = 6,    // the set of camera shake values scripts may change
    AI_ERROR = 0x21,         // error number for a failed AI command; the reporting was compiled out
};

extern "C" {
extern CPlayer* g_Player_00789490;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern cAI_Manager_t g_AiManager_006E5F78;
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern cDMAudio g_DMAudio_00696ED8;
extern FxManager_t g_FxManager_0076BF38;
extern FlagSet20_t g_LevelFlags_0078D660;
extern const char g_NullEntityName_006D7824[];  // "!?!?_GetEntityNameFromNullEntity_!?!?"
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_0077B3F0;  // counted up by StartLevel
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_CountdownMinutes_0075B72C;
extern int32_t g_CountdownSeconds_0075B730;
extern int32_t g_CountdownActive_0075B728;
extern int32_t g_CountdownShown_0075B724;
extern int32_t g_BodyCount_0075B738;
extern int32_t g_BodyCountShown_0075B734;
extern int32_t g_InventoryEnabled_0075CDE8;
extern CTextOverlay g_SubtitleOverlay_006C07B8;
extern uint8_t g_0076F860;  // the camera's colour ramp is on

// @abi 0x005E0980 eax(ecx)
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
// @abi 0x005E08F0 eax(ecx)
word_t ScriptVM_t_PopEntityParam_005E08F0(CScriptVM* self);
// @abi 0x005E0B70 eax(s0)
int32_t IsEntityType400001_005E0B70(CEntity* entity);
// @abi 0x00531AE0 eax(ecx,s0)
int32_t CTrigger_CountEntitiesOfId_00531AE0(CTrigger* self, int32_t id);
// @abi 0x00531BA0 eax(ecx,s0,s1)
char* CTrigger_GetNthEntityOfId_00531BA0(CTrigger* self, int32_t id, int32_t n);
// @abi 0x005E08D0 void(ecx,s0)
void ScriptVM_t_PushParam_005E08D0(CScriptVM* self, word_t value);
// @abi 0x005E0960 st0(ecx)
float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self);
// @abi 0x005E0CE0 eax(s0)
int32_t IsEntityType4000001_005E0CE0(CEntity* entity);
// @abi 0x0048C890 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptRemoveGoalDefinition_0048C890(cAI_Manager_t* self, const char* goalName);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x00598060 void(ecx,s0)
void CPlayer_SetFrozen_00598060(CPlayer* self, int32_t frozen);
// @abi 0x007B3980 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptSetSubpackRange_007B3980(cAI_Manager_t* self, const char* leader, const char* subpack,
    uint32_t minimum, uint32_t maximum);
// @abi 0x00591160 void(ecx,s0,s1:b,s2,s3,s4)
void PlayerCamera_t_SetShakeParams_00591160(PlayerCamera_t* self, int32_t set, bool rotation, float amplitude,
    float frequency, float roughness);
// @abi 0x00595630 void(ecx,s0:b)
void CameraShake_t_SetEnabled_00595630(CameraShake_t* self, bool on);
// @abi 0x007B3590 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptGetSubpackEntityName_007B3590(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, int32_t index, char* name);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x005E0C60 eax(s0)
int32_t IsHunter_005E0C60(CEntity* entity);
// @abi 0x00473FA0 void(ecx,s0)
void PedCondition_t_SetRunTime_00473FA0(PedCondition_t* self, float runTime);
// @abi 0x0041E460 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGotoNode_0041E460(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, int32_t speed, int32_t reversePath, int32_t valueBC);
// @abi 0x007B4CA0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGotoEntity_007B4CA0(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* entityName, int32_t speed, int32_t reversePath, int32_t valueBC);
// @abi 0x00431170 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalOrbit_00431170(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* name30, uint32_t radius, int32_t duration, int32_t memberCount);
// @abi 0x00432F60 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGuardAtEntity_00432F60(cAI_Manager_t* self, const char* goalName,
    int32_t level, const char* nodeName, float radius, float duration, int32_t memberCount, const char* entityName);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0043DB80 eax(ecx,s0)
Vec3* Vec3DivideScalar_0043DB80(Vec3* self, float divisor);
// @abi 0x0051CCE0 eax(ecx,s0)
int32_t CAutoPed_StartIdle_0051CCE0(CAutoPed* self, const Vec4* direction);
// @abi 0x007B39F0 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptPlayCommunication_007B39F0(cAI_Manager_t* self, const char* name, const char* actionName,
    const char* typeName);
// @abi 0x00436C50 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptDefineGoalCoverSeek_00436C50(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* name30, int32_t memberCount);
// @abi 0x00489350 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptDefineGoalCoverSeekAlt_00489350(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* name30, int32_t memberCount);
// @abi 0x007B3B30 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetSpeechTypeEnabled_007B3B30(cAI_Manager_t* self, const char* name, int32_t speechType,
    int32_t enabled);
// @abi 0x005C2EC0 void(s0)
void EndLevel_005C2EC0(int32_t outcome);
// @abi 0x007B43F0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptModifyGoalC0_007B43F0(cAI_Manager_t* self, const char* goalName, int32_t value);
// @abi 0x004A7D20 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetCrouchOverride_004A7D20(cAI_Manager_t* self, const char* name, int32_t crouch);
// @abi 0x005FE3A0 void(ecx)
void Timer_t_Start_005FE3A0(Timer_t* self);
// @abi 0x0042DA80 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptEntityCancelAnim_0042DA80(cAI_Manager_t* self, const char* name, const char* anim);
// @abi 0x0041B080 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptReturnToIdleObjective_0041B080(cAI_Manager_t* self, const char* name);
// @abi 0x005E0910 void(ecx,s0)
void ScriptVM_t_PopVec4Param_005E0910(CScriptVM* self, Vec4* value);
// @abi 0x005E0AD0 eax(s0)
int32_t Sub_005E0AD0(const void* object);
// @abi 0x005AEF50 void(ecx,s0,s1,s2:b,s3:b,s4)
void StartTargetBlend_005AEF50(CPlayer* self, CEntity* target, const Vec4* offset, uint8_t usesOffset, uint8_t blend,
    float seconds);
// @abi 0x005AEFA0 void(s0,s1)
void StopTargetBlend_005AEFA0(word_t blend, float seconds);
// @abi 0x007B4450 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptModifyGoalC4_007B4450(cAI_Manager_t* self, const char* goalName, int32_t value);
// @abi 0x007B3490 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetWeaponDrawnOverride_007B3490(cAI_Manager_t* self, const char* name, int32_t drawn);
// @abi 0x005D28F0 void(s0)
void RemapNonInvertedTextKey_005D28F0(char* key);
// @abi 0x00548FE0 eax(s0)
int32_t Goals_Add_00548FE0(const char* key);
// @abi 0x00547B50 void(s0)
void Goals_Remove_00547B50(const char* key);
// @abi 0x005E0BF0 eax(s0)
int32_t IsPed_005E0BF0(CEntity* entity);
// @abi 0x00520650 eax(ecx,s0)
int32_t CAutoPed_SetHeldSlotParam_00520650(CAutoPed* self, uint32_t variant);
// @abi 0x004F7400 eax(ecx,s0)
int32_t CPedHead_SetHeadTextureVariant_004F7400(CPedHead* self, uint32_t variant);
// @abi 0x00437550 void(ecx,s0)
void CCharacter_SetLookAtPosition_00437550(CCharacter* self, const Vec4* position);
// @abi 0x00433120 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t cAI_Manager_t_ScriptDefineGoalHideNamed_00433120(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* name30, float radius, int32_t duration);
// @abi 0x00433190 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptDefineGoalHide_00433190(cAI_Manager_t* self, const char* goalName, int32_t level,
    const char* name30, int32_t memberCount);
// @abi 0x0045F250 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptClearOrSetNavTacticsFlag2FC_0045F250(cAI_Manager_t* self, const char* name, int32_t clear);
// @abi 0x0042ED60 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptSetDiedByKill_0042ED60(cAI_Manager_t* self, const char* name);
// @abi 0x004F6700 eax(ecx)
CWeapon* CCharacter_GetCurrentWeapon_004F6700(CCharacter* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x0042F6D0 eax(ecx)
int32_t cAI_Manager_t_IsExecutionActive_0042F6D0(cAI_Manager_t* self);
// @abi 0x0042E5D0 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetSubpackBoundaryDistance_0042E5D0(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, float distance);
// @abi 0x005E0C10 eax(s0)
int32_t IsAutoPed_005E0C10(CEntity* entity);
// @abi 0x00494940 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptEntityLookAtEntity_00494940(cAI_Manager_t* self, CEntity* entity, CEntity* target);
// @abi 0x004C9DF0 eax(s0)
int32_t FindBankByName_004C9DF0(const char* name);
// @abi 0x004C55C0 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayScriptOneShotFromEntity_004C55C0(CEntity* entity, int32_t bank, const char* sample,
    int32_t volume, int32_t radius);
// @abi 0x004C55E0 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayScriptLoopFromEntity_004C55E0(CEntity* entity, int32_t bank, const char* sample, int32_t volume,
    int32_t radius);
// @abi 0x004C55F0 void(s0)
void cDMAudio_StopScriptSound_004C55F0(int32_t id);
// @abi 0x004C5600 eax(s0)
int32_t cDMAudio_IsScriptSoundFinished_004C5600(int32_t id);
// @abi 0x004C55D0 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayScriptOneShotAtPosition_004C55D0(const float* position, int32_t bank, const char* sample,
    int32_t volume, int32_t radius);
// @abi 0x005AF010 void(s0:b)
void Sub_005AF010(bool on);
// @abi 0x005AF020 void(s0:b)
void Sub_005AF020(bool on);
// @abi 0x005AF030 void(s0:b)
void Sub_005AF030(bool on);
// @abi 0x005AF040 void(s0:b)
void Sub_005AF040(bool on);
// @abi 0x007B44A0 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptSetHuntFollowMode_007B44A0(cAI_Manager_t* self, const char* leader, const char* subpack,
    int32_t followLeader, int32_t mode);
// @abi 0x00430C60 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptDefineGoalMeleeAttackVector_00430C60(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, const Vec4* target);
// @abi 0x00430DB0 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptDefineGoalShootVector_00430DB0(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, const Vec4* target);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x005E0D40 eax(s0)
int32_t IsAmmoWeaponCollectable_005E0D40(CEntity* entity);
// @abi 0x006037C0 void(ecx,s0)
void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x007B3250 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptDisableEntityCollision_007B3250(cAI_Manager_t* self, const char* name);
// @abi 0x0042AF00 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetReactToEnemies_0042AF00(cAI_Manager_t* self, const char* name, int32_t react);
// @abi 0x0045BF30 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptIsEntityFlag100Set_0045BF30(cAI_Manager_t* self, const char* name);
// @abi 0x00402B80 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptTriggerSoundPlain_00402B80(cAI_Manager_t* self, const char* soundName, CEntity* entity);
// @abi 0x007B34E0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetPedByte26C_007B34E0(cAI_Manager_t* self, const char* name, int32_t value);
// @abi 0x005AF050 void(s0:b)
void Sub_005AF050(bool on);
// @abi 0x005AF060 void(s0)
void SetAllFlags_005AF060(word_t on);
// @abi 0x004C5710 eax(ecx,s0,s1,s2,s3)
int32_t cDMAudio_PlayDirectorSpeech_004C5710(cDMAudio* self, const float* position, int32_t context, int32_t unused1,
    int32_t unused2);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x00559DA0 void(ecx,s0,s1:b)
void HudManager_t_SetItemVisible_00559DA0(HudManager_t* self, int32_t id, uint8_t visible);
// @abi 0x005D6B60 void(s0,s1)
void Sub_005D6B60(int32_t first, int32_t second);
// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self);
// @abi 0x007B2EB0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptCopySubpackAreas_007B2EB0(cAI_Manager_t* self, const char* fromSubpackName,
    const char* toSubpackName);
// @abi 0x0056A590 eax(s0)
word_t IsCurrentLevel_0056A590(int32_t level);
// @abi 0x004362AB eax()
int32_t EndCutscene_004362AB();
// @abi 0x004212F0 eax(s0)
int32_t ShowSubtitle_004212F0(const char* key);
// @abi 0x0057A3E0 eax(ecx,s0)
FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name);
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint,
    const Vec3* position, Matrix* parentMatrix, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x0057C810 void(ecx)
void FxSystem_t_PlayAndKill_0057C810(FxSystem_t* self);
// @abi 0x0051F4C0 void(ecx)
void CAutoPed_ResetTargetAndAct_0051F4C0(CAutoPed* self);
// @abi 0x0051D500 void(ecx)
void CAutoPed_ClearMoveRequest_0051D500(CAutoPed* self);
// @abi 0x0051D4B0 void(ecx)
void CAutoPed_StopNavigation_0051D4B0(CAutoPed* self);
// @abi 0x0051D300 eax(ecx)
int32_t CAutoPed_IsActFinished_0051D300(CAutoPed* self);
// @abi 0x004171E0 eax(s0)
GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);
// @abi 0x0051CB50 eax(ecx,s0,s1)
int32_t CAutoPed_GotoPosition_0051CB50(CAutoPed* self, GraphNode_t* node, const Vec4* finalPosition);
// @abi 0x0051D460 void(ecx)
void CAutoPed_SetMotionTurnLimit050_0051D460(CAutoPed* self);
// @abi 0x0051D450 void(ecx)
void CAutoPed_SetMotionTurnLimit075_0051D450(CAutoPed* self);
// @abi 0x005A3B00 eax(ecx,s0)
int32_t CPlayer_PlayScriptedAnim_005A3B00(CPlayer* self, const char* name);
// @abi 0x0043097C void(ecx)
void CAutoPed_ClearFlags18_0043097C(CAutoPed* self);
// @abi 0x0045BAA2 void(ecx)
void CAutoPed_ClearFlag10_0045BAA2(CAutoPed* self);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x005E0B10 eax(s0,s1)
int32_t IsEntityType60001_005E0B10(CEntity* entity, word_t unused);
// @abi 0x0052BED0 void(ecx,s0)
void CDoor_SetPhysicsTargetAngle_0052BED0(CDoor* self, float a1);
// @abi 0x0052BEF0 void(ecx)
void CDoor_ClearPhysicsTargetAngle_0052BEF0(CDoor* self);
// @abi 0x0042F4E0 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptPlaySpecificSpeechAnim_0042F4E0(cAI_Manager_t* self, const char* name, int32_t index,
    const char* anim);
// @abi 0x007B3AE0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptPlaySpecificSpeech_007B3AE0(cAI_Manager_t* self, const char* name, int32_t index);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x00605470 eax(s0,s1,s2)
int32_t CWeaponManager_t_CreateExplosion_00605470(const String_t* typeName, const Vec4* position,
    const Vec4* direction);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x004E8B30 al(s0)
bool IsLooseCollectable_004E8B30(CEntity* entity);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x005DF910 eax(s0)
CEScriptManager* FindManager_005DF910(CEntity* entity);
// @abi 0x005DFC80 void(s0)
void QueueManagerDestroy_005DFC80(CEScriptManager** manager);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x005D2890 eax()
char* MakeUniqueEntityName_005D2890();
// @abi 0x004E89F0 void(s0)
void DeleteEntity_004E89F0(CEntity** entity);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x005F2510 void(s0:b)
void CRubbish_t_SetVisibility_005F2510(bool on);
// @abi 0x007B3120 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptIsGoalNameInSubpack_007B3120(cAI_Manager_t* self, const char* leader,
    const char* subpack, const char* goal);
// @abi 0x005F5AA0 void(s0)
void CWeather_t_ForceWeatherNow_005F5AA0(int32_t weather);
// @abi 0x005F5A90 void(s0:w)
void CWeather_t_ForceWeather_005F5A90(uint16_t a1);
// @abi 0x005EE9D0 void(s0)
void CVermin_t_SetMaxRats_005EE9D0(int32_t maxRats);
// @abi 0x0044AD00 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetAllowCombat_0044AD00(cAI_Manager_t* self, const char* name, int32_t allow);
// @abi 0x0042F110 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptSetAllowCombatForAll_0042F110(cAI_Manager_t* self, int32_t allow);
// @abi 0x005E0AE0 eax(s0)
int32_t IsEntityTypeA0001_005E0AE0(CEntity* entity);
// @abi 0x0042F580 eax(ecx,s0,s1)
int32_t cAI_Manager_t_MakeEntityUse_0042F580(cAI_Manager_t* self, CEntity* entity, CEntity* target);
// @abi 0x0042ED70 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetEntityWordDC_0042ED70(cAI_Manager_t* self, const char* name, int32_t value);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x0051D990 void(ecx,s0)
void CAutoPed_PrepareForScriptedAnim_0051D990(CAutoPed* self, float heading);
// @abi 0x0056A5F0 void()
void IncrementSecondHunterCount_0056A5F0();
// @abi 0x00559E20 void(ecx,s0,s1)
void HudManager_t_SetItemBlinking_00559E20(HudManager_t* self, int32_t id, int32_t blinking);
// @abi 0x005A5D40 void(ecx,s0,s1,s2)
void CPlayer_DropCarried_005A5D40(CPlayer* self, int32_t quick, int32_t keepBodyAnim, int32_t bodyOnly);
// @abi 0x005AEC40 void(s0,s1,s2)
void StartZoom_005AEC40(float start, float end, float duration);
// @abi 0x004044C0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptTriggerSoundUniqueNoRadar_004044C0(cAI_Manager_t* self, const char* soundName,
    CEntity* entity);
// @abi 0x00415410 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptTriggerSoundNoRadar_00415410(cAI_Manager_t* self, const char* soundName, CEntity* entity);
// @abi 0x00429450 void(ecx,s0,s1)
void CEntity_SetFlags74_00429450(CEntity* self, uint32_t mask, int32_t set);
// @abi 0x005D6B30 void(ecx,s0)
void Sub_005D6B30(void* physics, const Vec4* offset);
// @abi 0x005AED10 void(s0:b)
void Sub_005AED10(bool on);
// @abi 0x005AED30 void(s0)
void SetOverridePosition_005AED30(const Vec4* position);
// @abi 0x005A6200 void(ecx,s0)
void CPlayer_FreeHands_005A6200(CPlayer* self, int32_t putAwayItem);
// @abi 0x00599D80 void(ecx,s0)
void CPlayer_ReleaseWeaponSwitch_00599D80(CPlayer* self, int32_t animate);
// @abi 0x0051D600 void(ecx)
void CAutoPed_DropDeadStop_0051D600(CAutoPed* self);
// @abi 0x00503050 void(ecx,s0,s1,s2)
void CPed_ExplodeHead_00503050(CPed* self, const Vec4* direction, int32_t headNumber, word_t fxArg);
// @abi 0x004C5610 eax(s0,s1)
int32_t cDMAudio_SetLevelSoundSample_004C5610(int32_t slot, uint32_t sample);
// @abi 0x004C5620 eax(s0)
int32_t cDMAudio_IsValidLoopSlot_004C5620(int32_t slot);
// @abi 0x004C5630 eax(s0,s1,s2,s3)
int32_t cDMAudio_PlayLevelSoundOnEntity_004C5630(CEntity* entity, int32_t slot, int32_t volume, int32_t radius);
// @abi 0x0046D630 eax(s0,s1,s2,s3)
int32_t cDMAudio_PlayLevelSoundAtPosition_0046D630(const float* position, int32_t slot, int32_t volume, int32_t radius);
// @abi 0x004C5670 eax(s0,s1,s2,s3)
int32_t cDMAudio_LoopLevelSoundOnEntity_004C5670(CEntity* entity, int32_t slot, int32_t volume, int32_t radius);
// @abi 0x004C5680 void(s0)
void cDMAudio_ClearLevelSound_004C5680(int32_t slot);
// @abi 0x004C5690 eax(s0)
int32_t cDMAudio_IsLevelSoundFinished_004C5690(int32_t id);
// @abi 0x004C56A0 eax(s0,s1)
int32_t cDMAudio_PreloadScriptedStream_004C56A0(const char* name, int32_t a2);
// @abi 0x004C56B0 eax()
int32_t cDMAudio_IsScriptedStreamReady_004C56B0();
// @abi 0x004C56C0 eax(s0,s1,s2,s3)
int32_t cDMAudio_PlayScriptedStream_004C56C0(int32_t volume, CEntity* entity, const float* position, int32_t radius);
// @abi 0x005AED60 void(s0,s1)
void SetOverrideLookAt_005AED60(CEntity* entity, const Vec4* point);
// @abi 0x004C56D0 void()
void cDMAudio_StopScriptedStream_004C56D0();
// @abi 0x004C56E0 eax()
int32_t cDMAudio_IsScriptedStreamFinished_004C56E0();
// @abi 0x005D6B80 eax()
int32_t IsCountdownFinished_005D6B80();
// @abi 0x0044B7C0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetPedFlags308Bit1_0044B7C0(cAI_Manager_t* self, const char* name, int32_t set);
// @abi 0x0051FB60 void(ecx,s0,s1,s2)
void CAutoPed_PlayScriptedAnim_0051FB60(CAutoPed* self, const Vec4* position, float time, const char* animName);
// @abi 0x005AF770 void(s0:b)
void Sub_005AF770(bool on);
// @abi 0x005AF780 void(s0)
void Sub_005AF780(int32_t time);
// @abi 0x005E0BD0 eax(s0)
int32_t IsCharacter_005E0BD0(CEntity* entity);
// @abi 0x005726F0 eax(ecx,s0)
CCollectable* CInventory_FindItemByTypeId2_005726F0(CInventory* self, int32_t type);
// @abi 0x0054D320 eax(s0,s1)
int32_t Map_AddMarker_0054D320(CEntity* entity, int32_t colourIndex);
// @abi 0x0054D370 void(s0)
void Map_RemoveMarker_0054D370(const CEntity* entity);
// @abi 0x005E0D10 eax(s0)
int32_t IsEntityType20001_005E0D10(CEntity* entity);
// @abi 0x005D6AF0 void(ecx)
void DisableUse_005D6AF0(CUseable* self);
// @abi 0x0056A5D0 void(s0,s1)
void SetHunterCounts_0056A5D0(int32_t total, int32_t remaining);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x00492360 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptDoesLeaderHaveSubpack_00492360(cAI_Manager_t* self, const char* leader,
    const char* subpack);
// @abi 0x007CCDE0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakWalking_007CCDE0(CPedBodyAnim_t* self);
// @abi 0x004903F0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
// @abi 0x0050C890 eax(ecx)
int32_t CPedBodyAnim_t_IsMovingDeadBody_0050C890(CPedBodyAnim_t* self);
// @abi 0x0050C830 eax(ecx)
int32_t CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// @abi 0x004D03F0 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptIsEntityFlag104Set_004D03F0(cAI_Manager_t* self, const char* name);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x0057B880 void(ecx,s0)
void FxManager_t_DestroyFxSystem_0057B880(FxManager_t* self, FxSystem_t* system);
// @abi 0x005D6B10 void()
void Sub_005D6B10();
// @abi 0x00547BD0 void()
void Goals_Clear_00547BD0();
// @abi 0x007B3530 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetPedFlags308Bit20_007B3530(cAI_Manager_t* self, const char* name, int32_t set);
// @abi 0x005D10A0 void(ecx,s0)
void FlagSet20_t_Set_005D10A0(FlagSet20_t* self, uint32_t index);
// @abi 0x005D10C0 eax(ecx,s0)
int32_t FlagSet20_t_Get_005D10C0(FlagSet20_t* self, uint32_t index);
}

static int32_t PopInt(CScriptVM* vm)
{
    return (int32_t)ScriptVM_t_PopIntParam_005E0980(vm);
}

static bool PopBool(CScriptVM* vm)
{
    return ScriptVM_t_PopIntParam_005E0980(vm) != 0;
}

static CEntity* PopEntity(CScriptVM* vm)
{
    return (CEntity*)ScriptVM_t_PopEntityParam_005E08F0(vm);
}

// A string argument is two words: its length, which no command here looks at, and its text.
static char* PopString(CScriptVM* vm)
{
    ScriptVM_t_PopIntParam_005E0980(vm);
    return (char*)ScriptVM_t_PopIntParam_005E0980(vm);
}

static void CopyString(char* destination, const char* source)
{
    do {
        *destination++ = *source;
    } while (*source++ != '\0');
}

// CScriptVM::result for the commands that return a pointer.
static void SetResultPointer(CScriptVM* vm, const void* pointer)
{
    AT(word_t, vm, 0x3C) = (word_t)pointer;
}

// The AI manager's script functions return -1 when they fail.
static void SetAiResult(CScriptVM* vm, int32_t result)
{
    vm->result = result;
    if (result == -1) {
        aAI_EntityInterface_NullStub_ret4_004670B0(AI_ERROR);
    }
}

static CHunter* FindHunter(const char* name)
{
    CEntity* entity = FindEntityByName_004EC530(name);
    return IsHunter_005E0C60(entity) ? (CHunter*)entity : nullptr;
}

static const Vec3* WorldPosition(const CEntity* entity)
{
    return &AT(const Vec3, *(uint8_t**)entity->clump, 0x70);
}

// Creates and starts the named effect. The two ways to start it differ in when it deletes itself.
static FxSystem_t* PlayEffect(const char* name, const Vec4* position, bool second)
{
    FxSystemBP_t* blueprint = FxManager_t_FindFxSystemBP_0057A3E0(&g_FxManager_0076BF38, name);
    if (!blueprint) {
        return nullptr;
    }
    FxSystem_t* effect = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(&g_FxManager_0076BF38, blueprint, (const Vec3*)position,
                                                                        nullptr, 0);
    if (!effect) {
        return nullptr;
    }
    if (second) {
        FxSystem_t_PlayAndKill2_0057C8C0(effect);
    } else {
        FxSystem_t_PlayAndKill_0057C810(effect);
    }
    return effect;
}

// Creates an entity of a named type at a position, moving if it has physics. The name
// "ScriptCreateName" asks for a unique one; a name already in use makes the command fail.
static CEntity* SpawnEntity(CScriptVM* vm)
{
    Vec4 velocity;
    ScriptVM_t_PopVec4Param_005E0910(vm, &velocity);
    const char* name = PopString(vm);
    Vec4 position;
    ScriptVM_t_PopVec4Param_005E0910(vm, &position);
    const char* typeName = PopString(vm);

    if (!Sub_005E0AD0(typeName)) {
        return nullptr;
    }
    CTypeData* type = FindTypeData_00410435(typeName);
    if (!Sub_005E0AD0(type)) {
        return nullptr;
    }
    CEntity* entity = CreateEntity_004E12A0(type);
    if (!Sub_005E0AD0(entity)) {
        return nullptr;
    }

    if (Sub_005E0AD0(name)) {
        if (strcmp(name, "ScriptCreateName") == 0) {
            name = MakeUniqueEntityName_005D2890();
        } else if (FindEntityByName_004EC530(name)) {
            aAI_EntityInterface_NullStub_ret4_004670B0(0xE);
            DeleteEntity_004E89F0(&entity);
            return nullptr;
        }
        CEntity_SetName_004E1D10(entity, name);
    }

    CallThis<void>(VFUNC(entity, 0x44), entity, &position, 0);  // SetPosition (?)
    CPointMassPhysics* physics = (CPointMassPhysics*)entity->physics;
    if (physics) {
        CEntity_SetDynamic_004E60D0(entity);
        CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
    }
    return entity;
}

// @fn 0x005D6BA0 void(ecx)
extern "C" void CScriptVM_ExecuteGameCommands3_005D6BA0(CScriptVM* vm)
{
    switch (vm->opcode) {
    case kCmdCountTriggerEntities: {
        vm->result = -1;
        int32_t id = PopInt(vm);
        CEntity* trigger = PopEntity(vm);
        if (IsEntityType400001_005E0B70(trigger)) {
            vm->result = CTrigger_CountEntitiesOfId_00531AE0((CTrigger*)trigger, id);
        }
        break;
    }

    case kCmdGetTriggerEntityName: {
        // Returns a string: its text and its length go back on the stack.
        const char* name = g_NullEntityName_006D7824;
        SetResultPointer(vm, name);
        int32_t length = (int32_t)strlen(name);
        int32_t index = PopInt(vm);
        int32_t id = PopInt(vm);
        CEntity* trigger = PopEntity(vm);
        if (IsEntityType400001_005E0B70(trigger)) {
            const char* found = CTrigger_GetNthEntityOfId_00531BA0((CTrigger*)trigger, id, index);
            if (found) {
                name = found;
                SetResultPointer(vm, name);
                length = (int32_t)strlen(name);
            }
        }
        ScriptVM_t_PushParam_005E08D0(vm, (word_t)name);
        ScriptVM_t_PushParam_005E08D0(vm, (word_t)length);
        break;
    }

    case kCmdSetLightValue: {
        float value = ScriptVM_t_PopFloatParam_005E0960(vm);
        CEntity* entity = PopEntity(vm);
        if (IsEntityType4000001_005E0CE0(entity)) {
            AT(float, entity, 0x200) = value;
        }
        break;
    }

    case kCmdAiRemoveGoalDefinition: {
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptRemoveGoalDefinition_0048C890(&g_AiManager_006E5F78, goal));
        break;
    }

    case kCmdFreezePlayer: {
        int32_t frozen = PopInt(vm);
        CPlayer_SetFrozen_00598060(g_Player_00789490, frozen);
        break;
    }

    case kCmdAiSetSubpackRange: {
        uint32_t maximum = (uint32_t)PopInt(vm);
        uint32_t minimum = (uint32_t)PopInt(vm);
        const char* subpack = PopString(vm);
        const char* leader = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetSubpackRange_007B3980(&g_AiManager_006E5F78, leader, subpack, minimum, maximum));
        break;
    }

    case kCmdSetCameraShake: {
        float rotationRoughness = ScriptVM_t_PopFloatParam_005E0960(vm);
        float rotationFrequency = ScriptVM_t_PopFloatParam_005E0960(vm);
        float rotationAmplitude = ScriptVM_t_PopFloatParam_005E0960(vm);
        float positionRoughness = ScriptVM_t_PopFloatParam_005E0960(vm);
        float positionFrequency = ScriptVM_t_PopFloatParam_005E0960(vm);
        float positionAmplitude = ScriptVM_t_PopFloatParam_005E0960(vm);
        PlayerCamera_t_SetShakeParams_00591160(&g_PlayerCamera_0076F240, SCRIPT_SHAKE_SET, false, positionAmplitude,
                                               positionFrequency, positionRoughness);
        PlayerCamera_t_SetShakeParams_00591160(&g_PlayerCamera_0076F240, SCRIPT_SHAKE_SET, true, rotationAmplitude,
                                               rotationFrequency, rotationRoughness);
        break;
    }

    case kCmdEnableCameraShake: {
        bool enabled = PopBool(vm);
        CameraShake_t_SetEnabled_00595630(&AT(CameraShake_t, g_Player_00789490, 0x10C4), enabled);
        break;
    }

    case kCmdAiGetSubpackEntityName: {
        char* name = PopString(vm);  // the buffer to fill
        int32_t index = PopInt(vm);
        const char* subpack = PopString(vm);
        const char* leader = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptGetSubpackEntityName_007B3590(&g_AiManager_006E5F78, leader, subpack, index, name));
        break;
    }

    // The next five change one hunter, found by name, and return whether that worked.
    case kCmdSetHunterConditionPercent: {
        int32_t percent = PopInt(vm);
        const char* name = PopString(vm);
        vm->result = 0;
        if ((uint32_t)percent <= 100) {
            CHunter* hunter = FindHunter(name);
            if (hunter && hunter->aiTimers) {
                AT(float, hunter->aiTimers, 0x24) = (float)percent;
                vm->result = 1;
            }
        }
        break;
    }

    case kCmdSetHunterLowHealth: {
        int32_t percent = PopInt(vm);
        const char* name = PopString(vm);
        vm->result = 0;
        CHunter* hunter = FindHunter(name);
        if (hunter && hunter->aiTimers) {
            ((PedCondition_t*)hunter->aiTimers)->lowHealthPercent = percent;
            vm->result = 1;
        }
        break;
    }

    case kCmdSetHunterRunTime: {
        float runTime = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        vm->result = 0;
        CHunter* hunter = FindHunter(name);
        if (hunter && hunter->aiTimers) {
            PedCondition_t_SetRunTime_00473FA0((PedCondition_t*)hunter->aiTimers, runTime);
            vm->result = 1;
        }
        break;
    }

    // These two write to the type data, so they change every hunter of the same type.
    case kCmdSetHunterWalkSpeed: {
        float speed = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        vm->result = 0;
        CHunter* hunter = FindHunter(name);
        if (hunter && hunter->typeData) {
            ((CPedTypeData*)hunter->typeData)->walkSpeed = speed;
            vm->result = 1;
        }
        break;
    }

    case kCmdSetHunterRunSpeed: {
        float speed = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        vm->result = 0;
        CHunter* hunter = FindHunter(name);
        if (hunter && hunter->typeData) {
            ((CPedTypeData*)hunter->typeData)->runSpeed = speed;
            vm->result = 1;
        }
        break;
    }

    case kCmdAiDefineGoalGotoNode: {
        int32_t reversePath = PopInt(vm);
        int32_t speed = PopInt(vm);
        const char* node = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalGotoNode_0041E460(&g_AiManager_006E5F78, goal, member, level, node, speed,
                                                                        reversePath, 1));
        break;
    }

    case kCmdAiDefineGoalGotoEntity: {
        int32_t reversePath = PopInt(vm);
        int32_t speed = PopInt(vm);
        const char* entity = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalGotoEntity_007B4CA0(&g_AiManager_006E5F78, goal, member, level, entity,
                                                                          speed, reversePath, 1));
        break;
    }

    case kCmdAiDefineGoalOrbit: {
        int32_t memberCount = PopInt(vm);
        int32_t duration = PopInt(vm);
        uint32_t radius = (uint32_t)PopInt(vm);
        const char* centre = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalOrbit_00431170(&g_AiManager_006E5F78, goal, member, level, centre, radius,
                                                                     duration, memberCount));
        break;
    }

    case kCmdAiDefineGoalGuardAtEntity: {
        const char* entity = PopString(vm);
        int32_t memberCount = PopInt(vm);
        float duration = ScriptVM_t_PopFloatParam_005E0960(vm);
        float radius = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* node = PopString(vm);
        int32_t level = PopInt(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalGuardAtEntity_00432F60(&g_AiManager_006E5F78, goal, level, node, radius,
                                                                             duration, memberCount, entity));
        break;
    }

    case kCmdIdleFacingEntity: {
        // Makes a ped idle facing another entity.
        const char* targetName = PopString(vm);
        const char* pedName = PopString(vm);
        CEntity* ped = FindEntityByName_004EC530(pedName);
        CEntity* target = FindEntityByName_004EC530(targetName);
        if (!ped || !target) {
            aAI_EntityInterface_NullStub_ret4_004670B0(5);
            vm->result = -1;
            break;
        }
        if ((ped->classFlags & CLASS_AUTO_PED) != CLASS_AUTO_PED) {
            aAI_EntityInterface_NullStub_ret4_004670B0(0x15);
            vm->result = -1;
            break;
        }
        Vec4 direction;
        Vec3Sub_00415CA0(&direction, WorldPosition(target), WorldPosition(ped));
        float distance = Vec3_Length_0060DA40((const Vec3*)&direction);
        if (distance <= 1e-05f) {
            aAI_EntityInterface_NullStub_ret4_004670B0(1);
            vm->result = -1;
            break;
        }
        Vec3DivideScalar_0043DB80((Vec3*)&direction, distance);
        CAutoPed_StartIdle_0051CCE0((CAutoPed*)ped, &direction);
        vm->result = 1;
        break;
    }

    case kCmdAiPlayCommunication: {
        const char* type = PopString(vm);
        const char* action = PopString(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptPlayCommunication_007B39F0(&g_AiManager_006E5F78, name, action, type));
        break;
    }

    case kCmdAiDefineGoalCoverSeek: {
        int32_t memberCount = PopInt(vm);
        const char* target = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalCoverSeek_00436C50(&g_AiManager_006E5F78, goal, member, level, target,
                                                                         memberCount));
        break;
    }

    case kCmdAiDefineGoalCoverSeekAlt: {
        int32_t memberCount = PopInt(vm);
        const char* target = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalCoverSeekAlt_00489350(&g_AiManager_006E5F78, goal, member, level, target,
                                                                            memberCount));
        break;
    }

    case kCmdAiEnableSpeechType: {
        int32_t enabled = PopInt(vm);
        int32_t speechType = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetSpeechTypeEnabled_007B3B30(&g_AiManager_006E5F78, name, speechType, enabled));
        break;
    }

    case kCmdEndLevel1:
        EndLevel_005C2EC0(1);
        break;

    case kCmdAiModifyGoalC0: {
        int32_t value = PopInt(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptModifyGoalC0_007B43F0(&g_AiManager_006E5F78, goal, value));
        break;
    }

    case kCmdAiSetCrouchOverride: {
        int32_t crouch = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetCrouchOverride_004A7D20(&g_AiManager_006E5F78, name, crouch));
        break;
    }

    case kCmdAddTriggerFilter: {
        uint32_t mask = (uint32_t)PopInt(vm);
        CEntity* trigger = PopEntity(vm);
        if (IsEntityType400001_005E0B70(trigger)) {
            ((CTrigger*)trigger)->filterMask |= mask;
        }
        break;
    }

    case kCmdRemoveTriggerFilter: {
        uint32_t mask = (uint32_t)PopInt(vm);
        CEntity* trigger = PopEntity(vm);
        if (IsEntityType400001_005E0B70(trigger)) {
            ((CTrigger*)trigger)->filterMask &= ~mask;
        }
        break;
    }

    case kCmdRunUntimed:
        vm->state = SCRIPT_UNTIMED;
        Timer_t_Start_005FE3A0(&AT(Timer_t, vm, 0x490));
        break;

    case kCmdRunTimed:
        vm->state = SCRIPT_RUNNING;
        break;

    case kCmdAiCancelAnim: {
        const char* anim = PopString(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptEntityCancelAnim_0042DA80(&g_AiManager_006E5F78, name, anim));
        break;
    }

    case kCmdAiReturnToIdle: {
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptReturnToIdleObjective_0041B080(&g_AiManager_006E5F78, name));
        break;
    }

    case kCmdHunterNothing: {
        // Looks the hunter up and does nothing with it.
        ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        FindHunter(name);
        break;
    }

    // The pauses between a hunter's bursts of fire and the length of the bursts.
    case kCmdSetBurstDelayMin: {
        float seconds = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        CHunter* hunter = FindHunter(name);
        if (hunter) {
            ((PedCondition_t*)hunter->aiTimers)->burstDelayMin = seconds;
        }
        break;
    }

    case kCmdSetBurstDelayMax: {
        float seconds = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        CHunter* hunter = FindHunter(name);
        if (hunter) {
            ((PedCondition_t*)hunter->aiTimers)->burstDelayMax = seconds;
        }
        break;
    }

    case kCmdSetBurstDurationMin: {
        float seconds = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        CHunter* hunter = FindHunter(name);
        if (hunter) {
            ((PedCondition_t*)hunter->aiTimers)->burstDurationMin = seconds;
        }
        break;
    }

    case kCmdSetBurstDurationMax: {
        float seconds = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        CHunter* hunter = FindHunter(name);
        if (hunter) {
            ((PedCondition_t*)hunter->aiTimers)->burstDurationMax = seconds;
        }
        break;
    }

    case kCmdCameraStartTargetBlend: {
        float seconds = ScriptVM_t_PopFloatParam_005E0960(vm);
        bool blend = PopBool(vm);
        bool usesOffset = PopBool(vm);
        Vec4 offset;
        ScriptVM_t_PopVec4Param_005E0910(vm, &offset);
        CEntity* target = PopEntity(vm);
        if (Sub_005E0AD0(target)) {
            StartTargetBlend_005AEF50(g_Player_00789490, target, &offset, usesOffset, blend, seconds);
        }
        break;
    }

    case kCmdCameraStopTargetBlend: {
        float seconds = ScriptVM_t_PopFloatParam_005E0960(vm);
        bool blend = PopBool(vm);
        StopTargetBlend_005AEFA0(blend, seconds);
        break;
    }

    case kCmdAiModifyGoalC4: {
        int32_t value = PopInt(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptModifyGoalC4_007B4450(&g_AiManager_006E5F78, goal, value));
        break;
    }

    case kCmdAiSetWeaponDrawnOverride: {
        int32_t drawn = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetWeaponDrawnOverride_007B3490(&g_AiManager_006E5F78, name, drawn));
        break;
    }

    // Level goals. The text keys differ with the execution setting, so removing tries both.
    case kCmdAddLevelGoal: {
        char* key = PopString(vm);
        if (g_SaveProfile_007604B0->execType == 0) {
            RemapNonInvertedTextKey_005D28F0(key);
        }
        Goals_Add_00548FE0(key);
        break;
    }

    case kCmdRemoveLevelGoal: {
        char* key = PopString(vm);
        Goals_Remove_00547B50(key);
        RemapNonInvertedTextKey_005D28F0(key);
        Goals_Remove_00547B50(key);
        break;
    }

    case kCmdSetPedHeldSlotParam: {
        vm->result = 0;
        uint32_t variant = (uint32_t)PopInt(vm);
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            vm->result = CAutoPed_SetHeldSlotParam_00520650((CAutoPed*)ped, variant);
        }
        break;
    }

    case kCmdSetPedHeadTexture: {
        vm->result = 0;
        uint32_t variant = (uint32_t)PopInt(vm);
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            vm->result = CPedHead_SetHeadTextureVariant_004F7400(((CPed*)ped)->head, variant);
        }
        break;
    }

    case kCmdPedLookAtPosition: {
        vm->result = 0;
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            CCharacter_SetLookAtPosition_00437550((CCharacter*)ped, &position);
            vm->result = 1;
        }
        break;
    }

    case kCmdPedClearAutoFlag4: {
        vm->result = 0;
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            ((CAutoPed*)ped)->autoPedFlags &= ~4u;
            vm->result = 1;
        }
        break;
    }

    case kCmdAiDefineGoalHideNamed: {
        int32_t duration = PopInt(vm);
        float radius = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* place = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalHideNamed_00433120(&g_AiManager_006E5F78, goal, member, level, place, radius,
                                                                         duration));
        break;
    }

    case kCmdAiDefineGoalHide: {
        int32_t memberCount = PopInt(vm);
        const char* place = PopString(vm);
        int32_t level = PopInt(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalHide_00433190(&g_AiManager_006E5F78, goal, level, place, memberCount));
        break;
    }

    case kCmdAiSetNavTacticsFlag: {
        int32_t clear = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptClearOrSetNavTacticsFlag2FC_0045F250(&g_AiManager_006E5F78, name, clear));
        break;
    }

    case kCmdAiSetDiedByKill: {
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetDiedByKill_0042ED60(&g_AiManager_006E5F78, name));
        break;
    }

    case kCmdIsPedHoldingGun: {
        vm->result = 0;
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700((CCharacter*)ped);
            if (weapon) {
                vm->result = CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO;
            }
        }
        break;
    }

    case kCmdIsExecutionActive:
        vm->result = cAI_Manager_t_IsExecutionActive_0042F6D0(&g_AiManager_006E5F78);
        break;

    case kCmdIsPedDead: {
        const char* name = PopString(vm);
        int32_t isDead = 0;
        CEntity* ped = FindEntityByName_004EC530(name);
        if (Sub_005E0AD0(ped) && (ped->classFlags & CLASS_AUTO_PED) == CLASS_AUTO_PED &&
            ((CAutoPed*)ped)->actState == ACT_STATE_DEAD) {
            isDead = 1;
        }
        vm->result = isDead;
        break;
    }

    case kCmdAiSetSubpackBoundaryDistance: {
        float distance = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* subpack = PopString(vm);
        const char* leader = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetSubpackBoundaryDistance_0042E5D0(&g_AiManager_006E5F78, leader, subpack, distance));
        break;
    }

    case kCmdPedStopLookingAtEntity: {
        // Stops looking at an entity; the second one named does not matter.
        vm->result = 0;
        CEntity* ped = PopEntity(vm);
        PopEntity(vm);
        if (IsAutoPed_005E0C10(ped)) {
            SetAiResult(vm, cAI_Manager_t_ScriptEntityLookAtEntity_00494940(&g_AiManager_006E5F78, ped, nullptr));
        }
        break;
    }

    case kCmdPedLookAtEntity: {
        vm->result = 0;
        CEntity* ped = PopEntity(vm);
        CEntity* target = PopEntity(vm);
        if (IsAutoPed_005E0C10(ped) && IsAutoPed_005E0C10(target)) {
            SetAiResult(vm, cAI_Manager_t_ScriptEntityLookAtEntity_00494940(&g_AiManager_006E5F78, ped, target));
        }
        break;
    }

    case kCmdNumberToString: {
        // Writes a number as text; an empty text if the script's buffer is too small.
        vm->result = 0;
        int32_t number = PopInt(vm);
        int32_t bufferSize = PopInt(vm);
        char* buffer = (char*)ScriptVM_t_PopIntParam_005E0980(vm);
        char text[32];
        int32_t length = _snprintf(text, sizeof(text), "%d", number);
        if (length < bufferSize && length != -1) {
            CopyString(buffer, text);
            vm->result = 1;
        } else {
            buffer[0] = '\0';
        }
        break;
    }

    // Sounds named by bank and sample. The result is the id used to stop or ask after them.
    case kCmdPlaySoundFromEntity: {
        vm->result = 0;
        int32_t radius = PopInt(vm);
        int32_t volume = PopInt(vm);
        const char* sample = PopString(vm);
        const char* bank = PopString(vm);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            int32_t bankIndex = FindBankByName_004C9DF0(bank);
            vm->result = cDMAudio_PlayScriptOneShotFromEntity_004C55C0(entity, bankIndex, sample, volume, radius);
        }
        break;
    }

    case kCmdPlaySoundAtPosition: {
        int32_t radius = PopInt(vm);
        int32_t volume = PopInt(vm);
        const char* sample = PopString(vm);
        const char* bank = PopString(vm);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        int32_t bankIndex = FindBankByName_004C9DF0(bank);
        vm->result = cDMAudio_PlayScriptOneShotAtPosition_004C55D0(&position.x, bankIndex, sample, volume, radius);
        break;
    }

    case kCmdLoopSoundFromEntity: {
        vm->result = 0;
        int32_t radius = PopInt(vm);
        int32_t volume = PopInt(vm);
        const char* sample = PopString(vm);
        const char* bank = PopString(vm);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            int32_t bankIndex = FindBankByName_004C9DF0(bank);
            vm->result = cDMAudio_PlayScriptLoopFromEntity_004C55E0(entity, bankIndex, sample, volume, radius);
        }
        break;
    }

    case kCmdStopSound:
        cDMAudio_StopScriptSound_004C55F0(PopInt(vm));
        break;

    case kCmdIsSoundFinished:
        vm->result = cDMAudio_IsScriptSoundFinished_004C5600(PopInt(vm));
        break;

    // Player camera collision flags.
    case kCmdSetCameraFlag3B8:
        Sub_005AF010(PopBool(vm));
        break;

    case kCmdSetCameraFlag3B9:
        Sub_005AF020(PopBool(vm));
        break;

    case kCmdSetCameraFlag3BA:
        Sub_005AF030(PopBool(vm));
        break;

    case kCmdSetCameraFlag3BB:
        Sub_005AF040(PopBool(vm));
        break;

    case kCmdAiSetHuntFollowMode: {
        int32_t mode = PopInt(vm);
        int32_t followLeader = PopInt(vm);
        const char* subpack = PopString(vm);
        const char* leader = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetHuntFollowMode_007B44A0(&g_AiManager_006E5F78, leader, subpack, followLeader, mode));
        break;
    }

    case kCmdAiDefineGoalMeleeAttackVector: {
        Vec4 target;
        ScriptVM_t_PopVec4Param_005E0910(vm, &target);
        const char* node = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalMeleeAttackVector_00430C60(&g_AiManager_006E5F78, goal, member, level, node,
                                                                                 &target));
        break;
    }

    case kCmdAiDefineGoalShootVector: {
        Vec4 target;
        ScriptVM_t_PopVec4Param_005E0910(vm, &target);
        const char* node = PopString(vm);
        int32_t level = PopInt(vm);
        const char* member = PopString(vm);
        const char* goal = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDefineGoalShootVector_00430DB0(&g_AiManager_006E5F78, goal, member, level, node,
                                                                           &target));
        break;
    }

    case kCmdSetPedFlag200000: {
        int32_t on = PopInt(vm);
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            CPed_SetPedFlag_004F95C0((CPed*)ped, 0x200000, on);
        }
        break;
    }

    case kCmdSetGunAmmo: {
        uint32_t ammo = (uint32_t)PopInt(vm);
        CEntity* gun = PopEntity(vm);
        if (IsAmmoWeaponCollectable_005E0D40(gun)) {
            CAmmoWeapon_SetTotalAmmo_006037C0((CAmmoWeapon*)((CWeaponCollectable*)gun)->primaryShot, ammo);
        }
        break;
    }

    case kCmdAiDisableEntityCollision: {
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDisableEntityCollision_007B3250(&g_AiManager_006E5F78, name));
        break;
    }

    case kCmdAiSetReactToEnemies: {
        int32_t react = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetReactToEnemies_0042AF00(&g_AiManager_006E5F78, name, react));
        break;
    }

    case kCmdAiIsEntityFlag100Set: {
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptIsEntityFlag100Set_0045BF30(&g_AiManager_006E5F78, name));
        break;
    }

    case kCmdAiTriggerSoundPlain: {
        CEntity* entity = PopEntity(vm);
        const char* sound = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptTriggerSoundPlain_00402B80(&g_AiManager_006E5F78, sound, entity));
        break;
    }

    case kCmdAiSetPedByte26C: {
        int32_t value = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetPedByte26C_007B34E0(&g_AiManager_006E5F78, name, value));
        break;
    }

    case kCmdSetPedMeleeTrait: {
        int32_t traitIndex = PopInt(vm);
        CEntity* ped = PopEntity(vm);
        if (IsAutoPed_005E0C10(ped)) {
            ((PedCondition_t*)((CAutoPed*)ped)->aiTimers)->meleeTraitIndex = traitIndex;
        }
        break;
    }

    case kCmdSetCameraFlag3BC:
        Sub_005AF050(PopBool(vm));
        break;

    case kCmdSetAllCameraFlags:
        SetAllFlags_005AF060(PopBool(vm));  // all the camera collision flags at once
        break;

    case kCmdSetPedDeathTimer: {
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            ((CPed*)ped)->deathTimer = 5.0f;
        }
        break;
    }

    case kCmdPlayDirectorSpeech: {
        vm->result = 0;
        int32_t unused2 = PopInt(vm);
        int32_t unused1 = PopInt(vm);
        int32_t context = PopInt(vm);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        vm->result = cDMAudio_PlayDirectorSpeech_004C5710(&g_DMAudio_00696ED8, &position.x, context, unused1, unused2);
        break;
    }

    case kCmdNothing1:
    case kCmdNothing2:  // these do nothing
        break;

    case kCmdShowHudItem: {
        bool visible = PopBool(vm);
        int32_t item = PopInt(vm);
        HudManager_t_SetItemVisible_00559DA0(HudManager_t_GetInstance_0041CD6C(), item, visible);
        break;
    }

    case kCmdPlayerVirtual1C0: {
        float value = ScriptVM_t_PopFloatParam_005E0960(vm);
        CallThis<void>(VFUNC(g_Player_00789490, 0x1C0), g_Player_00789490, value, 1);
        break;
    }

    case kCmdClearPedFlag800000: {
        int32_t off = PopInt(vm);
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            CPed_SetPedFlag_004F95C0((CPed*)ped, 0x800000, off == 0);
        }
        break;
    }

    case kCmdSetCounterRange: {
        int32_t second = PopInt(vm);
        int32_t first = PopInt(vm);
        Sub_005D6B60(first, second);  // sets the range of a counter (?)
        break;
    }

    case kCmdIsPlayerInShadow:
        vm->result = CCharacter_IsInShadow_00411EE7(g_Player_00789490);
        break;

    case kCmdAiCopySubpackAreas: {
        const char* to = PopString(vm);
        const char* from = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptCopySubpackAreas_007B2EB0(&g_AiManager_006E5F78, from, to));
        break;
    }

    case kCmdGetLevelRestarts: {
        // How often the level was restarted (?); 1 also when it is the save's current level.
        int32_t count = g_0077B3F0;
        if (count == 0 && (uint8_t)IsCurrentLevel_0056A590(g_LevelNumber_006ECBA0) == 1) {
            count = 1;
        }
        vm->result = count;
        break;
    }

    case kCmdEndLevel0:
        if (g_CutsceneRunning_0078D584 != 0) {
            EndCutscene_004362AB();
        }
        EndLevel_005C2EC0(0);
        break;

    case kCmdShowSubtitle:
    case kCmdShowSubtitle2: {
        const char* key = PopString(vm);
        vm->result = ShowSubtitle_004212F0(key);
        break;
    }

    case kCmdPlayEffect: {
        // Starts an effect at a place; returns whether it exists. kCmdCreateEffect returns the effect itself.
        vm->result = 0;
        bool second = PopBool(vm);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        const char* name = PopString(vm);
        if (PlayEffect(name, &position, second)) {
            vm->result = 1;
        }
        break;
    }

    // Scripted control of the player.
    case kCmdScriptControlPlayer:
        if (PopBool(vm)) {
            g_Player_00789490->autoPedFlags |= 2;
            CAutoPed_ResetTargetAndAct_0051F4C0(g_Player_00789490);
        } else {
            CAutoPed_ClearMoveRequest_0051D500(g_Player_00789490);
            CAutoPed_StopNavigation_0051D4B0(g_Player_00789490);
        }
        break;

    case kCmdIsPlayerActFinished:
        vm->result = CAutoPed_IsActFinished_0051D300(g_Player_00789490);
        break;

    case kCmdPlayerGotoNode: {
        vm->result = 0;
        bool run = PopBool(vm);  // (?) picks the higher turn limit
        Vec4 finalPosition;
        ScriptVM_t_PopVec4Param_005E0910(vm, &finalPosition);
        const char* nodeName = PopString(vm);
        GraphNode_t* node = Graph_FindNodeByName_004171E0(nodeName);
        if (node) {
            vm->result = CAutoPed_GotoPosition_0051CB50(g_Player_00789490, node, &finalPosition);
            if (run) {
                CAutoPed_SetMotionTurnLimit075_0051D450(g_Player_00789490);
            } else {
                CAutoPed_SetMotionTurnLimit050_0051D460(g_Player_00789490);
            }
        }
        break;
    }

    case kCmdPlayerPlayAnim: {
        const char* anim = PopString(vm);
        g_Player_00789490->m_pBodyAnim->m_blendDone = 1;
        vm->result = CPlayer_PlayScriptedAnim_005A3B00(g_Player_00789490, anim);
        break;
    }

    case kCmdPlayerEndAnim:
        CAutoPed_ClearFlags18_0043097C(g_Player_00789490);
        CAutoPed_ClearFlag10_0045BAA2(g_Player_00789490);
        g_Player_00789490->autoPedFlags &= ~0x20u;
        CPedBodyAnim_t_SetStateStand1_0048DC10(g_Player_00789490->m_pBodyAnim, 0x820);
        break;

    case kCmdAllowLockOn: {
        // Whether the player may lock on to the ped (?).
        int32_t allowed = PopInt(vm);
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            CPed_SetPedFlag_004F95C0((CPed*)ped, 0x80000000, allowed == 0);
            if (allowed == 0 && g_Player_00789490 && g_Player_00789490->target == ped) {
                CPlayer_ClearLockTarget_005A7150(g_Player_00789490);
            }
        }
        break;
    }

    case kCmdSetDoorTargetAngle: {
        float angle = ScriptVM_t_PopFloatParam_005E0960(vm);
        const char* name = PopString(vm);
        CEntity* door = FindEntityByName_004EC530(name);
        if (IsEntityType60001_005E0B10(door, 1)) {
            CDoor_SetPhysicsTargetAngle_0052BED0((CDoor*)door, angle);
        }
        break;
    }

    case kCmdClearDoorTargetAngle: {
        const char* name = PopString(vm);
        CEntity* door = FindEntityByName_004EC530(name);
        if (IsEntityType60001_005E0B10(door, 1)) {
            CDoor_ClearPhysicsTargetAngle_0052BEF0((CDoor*)door);
        }
        break;
    }

    case kCmdSetPedBoxCollision: {
        int32_t useBoxTest = PopInt(vm);
        const char* name = PopString(vm);
        CEntity* ped = FindEntityByName_004EC530(name);
        if (IsPed_005E0BF0(ped) && ped->collisionObject) {
            CColData* collision = (CColData*)ped->collisionObject;
            ((CPed*)ped)->moveX = 0.0f;
            ((CPed*)ped)->moveY = 0.0f;
            collision->useBoxTest = useBoxTest;
        }
        break;
    }

    case kCmdAiPlaySpecificSpeechAnim: {
        const char* anim = PopString(vm);
        int32_t index = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptPlaySpecificSpeechAnim_0042F4E0(&g_AiManager_006E5F78, name, index, anim));
        break;
    }

    case kCmdAiPlaySpecificSpeech: {
        int32_t index = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptPlaySpecificSpeech_007B3AE0(&g_AiManager_006E5F78, name, index));
        break;
    }

    case kCmdCreateExplosion: {
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        const char* name = PopString(vm);
        String_t typeName;
        String_t_String_t_005FDE50(&typeName, name);
        vm->result = CWeaponManager_t_CreateExplosion_00605470(&typeName, &position, nullptr);
        String_t_Dtor_005FDB40(&typeName);
        break;
    }

    case kCmdGetDifficulty:
        vm->result = g_SaveProfile_007604B0->difficulty;
        break;

    case kCmdRemoveCollectable: {
        // Takes a loose collectable out of the world.
        vm->result = 0;
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity) && g_Player_00789490->carriedEntity != entity && IsLooseCollectable_004E8B30(entity)) {
            CEntity_OnRemoved_004E4A00(entity);
            vm->result = 1;
            CEScriptManager* manager = FindManager_005DF910(entity);
            if (manager) {
                QueueManagerDestroy_005DFC80(&manager);
            }
        }
        break;
    }

    case kCmdSpawnEntity:
        SetResultPointer(vm, SpawnEntity(vm));
        break;

    case kCmdDisableEntityCollision: {
        bool disabled = PopBool(vm);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            CColData* collision = (CColData*)entity->collisionObject;
            if (disabled) {
                collision->disabled |= 1;
            } else {
                collision->disabled &= ~1;
                collision->ignoreEntities = 0;
            }
        }
        break;
    }

    case kCmdShowRubbish:
        CRubbish_t_SetVisibility_005F2510(PopBool(vm));
        break;

    case kCmdAiIsGoalInSubpack: {
        const char* goal = PopString(vm);
        const char* subpack = PopString(vm);
        const char* leader = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptIsGoalNameInSubpack_007B3120(&g_AiManager_006E5F78, leader, subpack, goal));
        break;
    }

    case kCmdForceWeather: {
        bool now = PopBool(vm);
        int32_t weather = PopInt(vm);
        if (now) {
            CWeather_t_ForceWeatherNow_005F5AA0(weather);
        } else {
            CWeather_t_ForceWeather_005F5A90((uint16_t)weather);
        }
        break;
    }

    case kCmdSetMaxRats:
        CVermin_t_SetMaxRats_005EE9D0(PopInt(vm));
        break;

    case kCmdAiSetAllowCombat: {
        int32_t allow = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetAllowCombat_0044AD00(&g_AiManager_006E5F78, name, allow));
        break;
    }

    case kCmdAiSetAllowCombatForAll: {
        int32_t allow = PopInt(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetAllowCombatForAll_0042F110(&g_AiManager_006E5F78, allow));
        break;
    }

    case kCmdAiMakeEntityUse: {
        CEntity* target = PopEntity(vm);
        CEntity* hunter = PopEntity(vm);
        vm->result = 0;
        if (IsHunter_005E0C60(hunter) && IsEntityTypeA0001_005E0AE0(target)) {
            vm->result = cAI_Manager_t_MakeEntityUse_0042F580(&g_AiManager_006E5F78, hunter, target);
        }
        break;
    }

    case kCmdAiSetEntityWordDC: {
        int32_t value = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetEntityWordDC_0042ED70(&g_AiManager_006E5F78, name, value));
        break;
    }

    case kCmdPreparePedForAnim: {
        float heading = ScriptVM_t_PopFloatParam_005E0960(vm);
        CEntity* entity = PopEntity(vm);
        if (IsAutoPed_005E0C10(entity)) {
            CAutoPed* ped = (CAutoPed*)entity;
            if (ped->classFlags == CLASS_PLAYER && CPedBodyAnim_t_IsInWallState_00402B00(ped->m_pBodyAnim)) {
                CPed_LeaveWallCover_00505360(ped, 1, 1);
                CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, 0);
                CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 1);
            }
            if (AT(uint8_t, ped->physics, 0x94) == 0) {
                CAutoPed_PrepareForScriptedAnim_0051D990(ped, heading);
            }
        }
        break;
    }

    case kCmdIncrementSecondHunterCount:
        IncrementSecondHunterCount_0056A5F0();
        break;

    case kCmdBlinkHudItem: {
        bool blinking = PopBool(vm);
        int32_t item = PopInt(vm);
        HudManager_t_SetItemBlinking_00559E20(HudManager_t_GetInstance_0041CD6C(), item, blinking);
        break;
    }

    case kCmdIsPlayerCarryingBody:
        vm->result = (g_Player_00789490->playerFlags & PLAYER_CARRYING) == PLAYER_CARRYING;
        break;

    case kCmdPlayerDropBody:
        if (g_Player_00789490->playerFlags & PLAYER_CARRYING) {
            CPlayer_DropCarried_005A5D40(g_Player_00789490, 1, 0, 0);
            vm->result = 1;
        } else {
            vm->result = 0;
        }
        break;

    case kCmdCameraZoom: {
        float duration = ScriptVM_t_PopFloatParam_005E0960(vm);
        float end = ScriptVM_t_PopFloatParam_005E0960(vm);
        float start = ScriptVM_t_PopFloatParam_005E0960(vm);
        StartZoom_005AEC40(start, end, duration);
        break;
    }

    case kCmdAiTriggerSoundUniqueNoRadar: {
        CEntity* entity = PopEntity(vm);
        const char* sound = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptTriggerSoundUniqueNoRadar_004044C0(&g_AiManager_006E5F78, sound, entity));
        break;
    }

    case kCmdAiTriggerSoundNoRadar: {
        CEntity* entity = PopEntity(vm);
        const char* sound = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptTriggerSoundNoRadar_00415410(&g_AiManager_006E5F78, sound, entity));
        break;
    }

    case kCmdSetEntityDynamic: {
        bool dynamic = PopBool(vm);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            if (dynamic) {
                CEntity_SetDynamic_004E60D0(entity);
            } else {
                CallThis<void>(VFUNC(entity, 0x4C), entity);
            }
            CEntity_SetFlags74_00429450(entity, 0x400000, dynamic);
            CEntity_SetFlags74_00429450(g_Player_00789490, 0x800, dynamic);  // the player, not the entity
        }
        break;
    }

    case kCmdHangEntity: {
        // Hangs an entity from another one, at an offset.
        Vec4 offset;
        ScriptVM_t_PopVec4Param_005E0910(vm, &offset);
        CEntity* holder = PopEntity(vm);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity) && Sub_005E0AD0(holder)) {
            CHangingPhysics* physics = (CHangingPhysics*)entity->physics;
            if (physics && ((CPhysicsTypeData*)((CPointMassPhysics*)physics)->typeData)->physicsClass == PHYSICS_HANGING) {
                physics->attachedEntity = holder;
                Sub_005D6B30(entity->physics, &offset);
            }
        }
        break;
    }

    case kCmdSetCameraOverride:
        Sub_005AED10(PopBool(vm));  // the camera override set by the next command and SetCameraOverrideLookAt (?)
        break;

    case kCmdSetCameraOverridePosition: {
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        SetOverridePosition_005AED30(&position);
        break;
    }

    case kCmdPlayerFreeHands:
        if (Sub_005E0AD0(g_Player_00789490)) {
            CPlayer_FreeHands_005A6200(g_Player_00789490, 0);
        }
        break;

    case kCmdPlayerReleaseWeaponSwitch:
        if (Sub_005E0AD0(g_Player_00789490)) {
            CPlayer_ReleaseWeaponSwitch_00599D80(g_Player_00789490, 0);
        }
        break;

    case kCmdExplodePedHead: {
        CEntity* ped = PopEntity(vm);
        if (IsPed_005E0BF0(ped)) {
            Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
            CAutoPed_DropDeadStop_0051D600((CAutoPed*)ped);
            CPed_ExplodeHead_00503050((CPed*)ped, &up, -1, 1);
        }
        break;
    }

    // Sounds that were given a slot in the level's list.
    case kCmdSetLevelSoundSample: {
        uint32_t sample = (uint32_t)PopInt(vm);
        int32_t slot = PopInt(vm);
        vm->result = cDMAudio_SetLevelSoundSample_004C5610(slot, sample);
        break;
    }

    case kCmdIsValidLoopSlot:
        vm->result = cDMAudio_IsValidLoopSlot_004C5620(PopInt(vm));
        break;

    case kCmdPlayLevelSoundOnEntity: {
        int32_t radius = PopInt(vm);
        int32_t volume = PopInt(vm);
        int32_t slot = PopInt(vm);
        CEntity* entity = PopEntity(vm);
        vm->result = 0;
        if (Sub_005E0AD0(entity)) {
            vm->result = cDMAudio_PlayLevelSoundOnEntity_004C5630(entity, slot, volume, radius);
        }
        break;
    }

    case kCmdPlayLevelSoundAtPosition: {
        int32_t radius = PopInt(vm);
        int32_t volume = PopInt(vm);
        int32_t slot = PopInt(vm);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        vm->result = cDMAudio_PlayLevelSoundAtPosition_0046D630(&position.x, slot, volume, radius);
        break;
    }

    case kCmdLoopLevelSoundOnEntity: {
        int32_t radius = PopInt(vm);
        int32_t volume = PopInt(vm);
        int32_t slot = PopInt(vm);
        CEntity* entity = PopEntity(vm);
        vm->result = 0;
        if (Sub_005E0AD0(entity)) {
            vm->result = cDMAudio_LoopLevelSoundOnEntity_004C5670(entity, slot, volume, radius);
        }
        break;
    }

    case kCmdClearLevelSound:
        cDMAudio_ClearLevelSound_004C5680(PopInt(vm));
        break;

    case kCmdIsLevelSoundFinished:
        vm->result = cDMAudio_IsLevelSoundFinished_004C5690(PopInt(vm));
        break;

    // The one scripted stream.
    case kCmdPreloadStream: {
        bool flag = PopBool(vm);
        const char* name = PopString(vm);
        vm->result = cDMAudio_PreloadScriptedStream_004C56A0(name, flag);
        break;
    }

    case kCmdIsStreamReady:
        vm->result = cDMAudio_IsScriptedStreamReady_004C56B0();
        break;

    case kCmdPlayStream:
        vm->result = cDMAudio_PlayScriptedStream_004C56C0(PopInt(vm), nullptr, nullptr, 20);
        break;

    case kCmdSetCameraOverrideLookAt: {
        Vec4 point;
        ScriptVM_t_PopVec4Param_005E0910(vm, &point);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            SetOverrideLookAt_005AED60(entity, &point);
        }
        break;
    }

    case kCmdStopStream:
        cDMAudio_StopScriptedStream_004C56D0();
        break;

    case kCmdIsStreamFinished:
        vm->result = cDMAudio_IsScriptedStreamFinished_004C56E0();
        break;

    // The countdown on the screen.
    case kCmdSetCountdown: {
        int32_t seconds = PopInt(vm);
        int32_t minutes = PopInt(vm);
        g_CountdownSeconds_0075B730 = seconds;
        g_CountdownMinutes_0075B72C = minutes;
        break;
    }

    case kCmdStartCountdown:
        g_CountdownActive_0075B728 = 1;
        break;

    case kCmdStopCountdown:
        g_CountdownActive_0075B728 = 0;
        break;

    case kCmdIsCountdownFinished:
        vm->result = IsCountdownFinished_005D6B80();
        break;

    case kCmdShowCountdown:
        g_CountdownShown_0075B724 = 1;
        break;

    case kCmdHideCountdown:
        g_CountdownShown_0075B724 = 0;
        break;

    case kCmdAiSetPedFlags308Bit1: {
        int32_t set = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetPedFlags308Bit1_0044B7C0(&g_AiManager_006E5F78, name, set));
        break;
    }

    case kCmdPedPlayAnimAtPosition: {
        const char* anim = PopString(vm);
        float time = ScriptVM_t_PopFloatParam_005E0960(vm);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        CEntity* ped = PopEntity(vm);
        if (IsAutoPed_005E0C10(ped)) {
            CAutoPed_PlayScriptedAnim_0051FB60((CAutoPed*)ped, &position, time, anim);
        }
        break;
    }

    case kCmdSetHunterDropAmmo: {
        int32_t dropAmmo = PopInt(vm);
        CEntity* hunter = PopEntity(vm);
        vm->result = 0;
        if (IsHunter_005E0C60(hunter)) {
            ((CHunter*)hunter)->dropAmmo = dropAmmo;
            vm->result = 1;
        }
        break;
    }

    // The player camera's colour ramp (?).
    case kCmdSetColourRampFlag:
        Sub_005AF770(PopBool(vm));
        break;

    case kCmdStartColourRamp:
        Sub_005AF780(PopInt(vm));
        break;

    case kCmdIsDirectorSpeechActive:
        vm->result = g_DMAudio_00696ED8.directorSpeechActive;
        break;

    case kCmdIsSubtitleActive:
        vm->result = g_SubtitleOverlay_006C07B8.isActive;
        break;

    case kCmdSetSubtitleUpdateFrequency:
        g_SubtitleOverlay_006C07B8.updateFrequencyMs = PopInt(vm);
        break;

    case kCmdGetTotalAmmo: {
        // How much ammunition a character has for the gun of the given type.
        int32_t type = PopInt(vm);
        CEntity* character = PopEntity(vm);
        vm->result = 0;
        if (!IsCharacter_005E0BD0(character) || !((CCharacter*)character)->inventory) {
            break;
        }
        CInventory* inventory = (CInventory*)((CCharacter*)character)->inventory;
        CCollectable* item = CInventory_FindItemByTypeId2_005726F0(inventory, type);
        if (item && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON) {
            CAmmoWeapon* gun = (CAmmoWeapon*)((CWeaponCollectable*)item)->primaryShot;
            if (gun && CWeapon_GetClass_00603490(gun) == WEAPON_CLASS_AMMO) {
                vm->result = (int32_t)(gun->clipAmmo + gun->reserveAmmo);
            }
        }
        break;
    }

    case kCmdAddMapMarker: {
        int32_t colour = PopInt(vm);
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            vm->result = Map_AddMarker_0054D320(entity, colour);
        }
        break;
    }

    case kCmdRemoveMapMarker: {
        CEntity* entity = PopEntity(vm);
        if (Sub_005E0AD0(entity)) {
            Map_RemoveMarker_0054D370(entity);
        }
        break;
    }

    case kCmdIsPlayerAtWall:
        vm->result = 0;
        if (g_Player_00789490 && g_Player_00789490->m_pBodyAnim) {
            vm->result = CPedBodyAnim_t_IsInWallState_00402B00(g_Player_00789490->m_pBodyAnim);
        }
        break;

    case kCmdSetObjectUsable: {
        bool usable = PopBool(vm);
        CEntity* object = PopEntity(vm);
        if (IsEntityType20001_005E0D10(object)) {
            if (usable) {
                AT(uint8_t, object, 0x1D9) = 0;  // the "use disabled" flag DisableUse sets
            } else {
                DisableUse_005D6AF0((CUseable*)object);
            }
        }
        break;
    }

    case kCmdIgnoreArgument1:
    case kCmdIgnoreArgument2:
    case kCmdIgnoreArgument3:  // take an argument and do nothing
        PopInt(vm);
        break;

    case kCmdIsColourRampOn:
        vm->result = g_0076F860;
        break;

    case kCmdSetHunterCounts: {
        int32_t remaining = PopInt(vm);
        int32_t total = PopInt(vm);
        SetHunterCounts_0056A5D0(total, remaining);
        break;
    }

    case kCmdIsInventorySlotOfKind: {
        // Whether the player has a melee weapon (0) or a gun (1) in an inventory slot.
        // The original does not check for a negative slot.
        int32_t kind = PopInt(vm);
        int32_t slot = PopInt(vm);
        vm->result = 0;
        CInventory* inventory = (CInventory*)g_Player_00789490->inventory;
        if (!inventory || slot >= (int32_t)inventory->numSlots) {
            break;
        }
        CWeaponCollectable* item = (CWeaponCollectable*)inventory->slots[slot];
        if (!item || item->classFlags != CLASS_WEAPON) {
            break;
        }
        if (kind == 0) {
            if (CWeaponData_t_IsMeleeType_007AEAE0((CWeapon*)item->primaryShot)) {
                vm->result = 1;
            }
        } else if (kind == 1) {
            if (CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) == WEAPON_CLASS_AMMO) {
                vm->result = 1;
            }
        }
        break;
    }

    case kCmdAiDoesLeaderHaveSubpack: {
        const char* subpack = PopString(vm);
        const char* leader = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptDoesLeaderHaveSubpack_00492360(&g_AiManager_006E5F78, leader, subpack));
        break;
    }

    // How the player moves.
    case kCmdIsPlayerSneakWalking:
        vm->result = 0;
        if (g_Player_00789490 && g_Player_00789490->m_pBodyAnim) {
            vm->result = CPedBodyAnim_t_IsSneakWalking_007CCDE0(g_Player_00789490->m_pBodyAnim);
        }
        break;

    case kCmdIsPlayerSneakRunning:
        vm->result = 0;
        if (g_Player_00789490 && g_Player_00789490->m_pBodyAnim) {
            CPedBodyAnim_t* anim = g_Player_00789490->m_pBodyAnim;
            vm->result = CPedBodyAnim_t_IsSneakRunning_004903F0(anim) || CPedBodyAnim_t_IsMovingDeadBody_0050C890(anim) ||
                         CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(anim);
        }
        break;

    case kCmdIsPlayerRunning:
        vm->result = 0;
        if (g_Player_00789490 && g_Player_00789490->m_pBodyAnim) {
            vm->result = CPedBodyAnim_t_IsRunning_004757C0(g_Player_00789490->m_pBodyAnim);
        }
        break;

    case kCmdIsPlayerSprinting:
        vm->result = 0;
        if (g_Player_00789490 && g_Player_00789490->m_pBodyAnim) {
            vm->result = CPedBodyAnim_t_IsSprinting_004891D0(g_Player_00789490->m_pBodyAnim);
        }
        break;

    case kCmdIsPlayerHoldingObject:
        vm->result = 0;
        if (g_Player_00789490) {
            vm->result = GetPedHeldObject_004E8A10(g_Player_00789490) != nullptr;
        }
        break;

    case kCmdAiIsEntityFlag104Set: {
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptIsEntityFlag104Set_004D03F0(&g_AiManager_006E5F78, name));
        // The original has no break here, so the next command replaces the result.
        [[fallthrough]];
    }

    case kCmdGetExecutionLevel: {
        CPlayer* player = g_Player_00789490;
        if (cAI_Manager_t_IsExecutionActive_0042F6D0(&g_AiManager_006E5F78)) {
            vm->result = CPlayer_GetExecutionLevel_00599840(player);
        } else {
            vm->result = -1;
        }
        break;
    }

    case kCmdCreateEffect: {
        vm->result = 0;
        bool second = PopBool(vm);
        Vec4 position;
        ScriptVM_t_PopVec4Param_005E0910(vm, &position);
        const char* name = PopString(vm);
        FxSystem_t* effect = PlayEffect(name, &position, second);
        if (effect) {
            SetResultPointer(vm, effect);
        }
        break;
    }

    case kCmdDestroyEffect: {
        FxSystem_t* effect = (FxSystem_t*)ScriptVM_t_PopIntParam_005E0980(vm);
        if (effect) {
            FxManager_t_DestroyFxSystem_0057B880(&g_FxManager_0076BF38, effect);
        }
        break;
    }

    case kCmdIsCutsceneRunning:
        vm->result = g_CutsceneRunning_0078D584;
        break;

    case kCmdClearSubtitle:
        Sub_005D6B10();  // deactivates the subtitle overlay and clears its priority
        break;

    case kCmdDisableInventory: {
        int32_t disabled = PopInt(vm);
        g_InventoryEnabled_0075CDE8 = disabled == 0;
        g_Player_00789490->playerFlags |= 0x20000000;
        break;
    }

    // The body count on the screen.
    case kCmdSetBodyCount:
        g_BodyCount_0075B738 = PopInt(vm);
        break;

    case kCmdIncrementBodyCount:
        g_BodyCount_0075B738++;
        break;

    case kCmdDecrementBodyCount:
        g_BodyCount_0075B738--;
        [[fallthrough]];  // no break in the original: counting down also shows the count

    case kCmdShowBodyCount:
        g_BodyCountShown_0075B734 = 1;
        break;

    case kCmdGetInvertLook:
        vm->result = g_SaveProfile_007604B0->invertLook;
        break;

    case kCmdClearLevelGoals:
        Goals_Clear_00547BD0();
        break;

    case kCmdAiSetPedFlags308Bit20: {
        int32_t set = PopInt(vm);
        const char* name = PopString(vm);
        SetAiResult(vm, cAI_Manager_t_ScriptSetPedFlags308Bit20_007B3530(&g_AiManager_006E5F78, name, set));
        break;
    }

    case kCmdSetLevelFlag:
        FlagSet20_t_Set_005D10A0(&g_LevelFlags_0078D660, (uint32_t)PopInt(vm));
        break;

    case kCmdGetLevelFlag:
        vm->result = FlagSet20_t_Get_005D10C0(&g_LevelFlags_0078D660, (uint32_t)PopInt(vm));
        break;

    case kCmdIsLevelRecordSet:
        // The first byte of this level's record in the save file.
        vm->result = AT(uint8_t, g_SaveProfile_007604B0, 0x104 + g_LevelNumber_006ECBA0 * 0x158);
        break;

    default:
        vm->state = SCRIPT_HALTED;
        break;
    }
}
