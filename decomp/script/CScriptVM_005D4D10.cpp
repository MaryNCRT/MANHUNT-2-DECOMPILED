// The second block of the game's script commands, 14D to 1D9: the AI manager's entities, packs,
// goals, areas and idling, vector maths, the script camera, animations, doors, triggers and ammo.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_Manager_t.h"

// CScriptVM::opcode, the commands CScriptVM_ExecuteGameCommands2 handles
enum ScriptGameCommand2 : int32_t {
    kCmdAiAddEntity = 0x14D,
    kCmdAiRemoveEntity = 0x14E,
    kCmdAiSetEntityAsLeader = 0x14F,
    kCmdAiAddSubpackForLeader = 0x150,
    kCmdAiRemoveSubpackFromLeader = 0x151,
    kCmdAiAddHunterToLeaderSubpack = 0x152,
    kCmdAiRemoveHunterFromLeader = 0x153,
    kCmdAiAddLeaderEnemy = 0x154,
    kCmdAiRemoveLeaderEnemy = 0x155,
    kCmdAiAddGoalForSubpack = 0x156,
    kCmdAiRemoveGoalFromSubpack = 0x157,
    kCmdAiDefineGoalHuntEnemy = 0x158,
    kCmdAiDefineGoalGuard = 0x159,
    kCmdAiAddPlayer = 0x15B,
    kCmdAiTriggerSoundUnique = 0x15D,
    kCmdSetEntityFlag100 = 0x15E,
    kCmdSetEntityWord94 = 0x161,
    kCmdSetEntityWord98 = 0x162,
    kCmdAiDefineGoalBuddy = 0x165,
    kCmdAiIsEntityInSubpack = 0x166,
    kCmdAiGetNumberInSubpack = 0x167,
    kCmdAiCopyLeaderEnemies = 0x168,
    kCmdAiIsEnemy = 0x169,
    kCmdAiIsEntityIdleOrDead = 0x16A,
    kCmdAiIsEnemyInRange = 0x16B,
    kCmdAiClearPedFlag20 = 0x16D,
    kCmdAiSetPedFlag20 = 0x16E,
    kCmdAiDefineGoalGotoNode = 0x16F,
    kCmdAiDefineGoalGotoNodeDirection = 0x170,
    kCmdAiDisableSight = 0x171,
    kCmdAiDisableHearing = 0x172,
    kCmdAiCanLeaderSenseEnemy = 0x175,
    kCmdAiHasPedFlag40 = 0x176,
    kCmdGetPedNodeName = 0x177,
    kCmdAiAddAreaToSubpack = 0x178,
    kCmdAiRemoveAreaFromSubpack = 0x179,
    kCmdAiSetIdleAction = 0x17F,
    kCmdAiSetIdleStandard = 0x180,
    kCmdAiClearIdleSlot = 0x181,
    kCmdAiSetSubpackCombatType = 0x182,
    kCmdAiSetHunterHomeNode = 0x183,
    kCmdSetVector = 0x184,
    kCmdAddVectors = 0x185,
    kCmdSubtractVectors = 0x186,
    kCmdScaleVector = 0x187,
    kCmdDivideVector = 0x188,
    kCmdNegateVector = 0x189,
    kCmdGetCameraPosition = 0x18E,
    kCmdSetCameraDirection = 0x18F,
    kCmdSetCameraPosition = 0x192,
    kCmdGetEntityVector = 0x193,
    kCmdAiSetSearchDetails = 0x197,
    kCmdAiSetSubpackSearchParams = 0x198,
    kCmdAiRemoveAllGoalsFromSubpack = 0x19A,
    kCmdSetSlideDoorDistance = 0x19B,
    kCmdAiSetHunterIdleDirection = 0x19C,
    kCmdAiSetHunterHomeNodeDirection = 0x19D,
    kCmdSetHeldSlotParam = 0x19F,
    kCmdPlayEntityAnim = 0x1A1,
    kCmdAiSetIdlePatrol = 0x1A3,
    kCmdAiSetIdleRadius = 0x1A4,
    kCmdAiAddIdlePathNode = 0x1A6,
    kCmdAiAddIdlePathNodeDirection = 0x1A7,
    kCmdAiSetActive = 0x1A8,
    kCmdAiIsActive = 0x1A9,
    kCmdIsEntityAlive = 0x1AA,
    kCmdSetHunterTimerPercent = 0x1AB,
    kCmdSetSlideDoorSpeed = 0x1AE,
    kCmdTurnCamera = 0x1AF,
    kCmdAiDefineGoalGuardLookAt = 0x1B0,
    kCmdAiDefineGoalGotoNodeAlt = 0x1B1,
    kCmdAiDefineGoalGotoNodeDirectionAlt = 0x1B2,
    kCmdAiEntityPlayAnim = 0x1B3,
    kCmdAiEntityPlayAnimLooped = 0x1B4,
    kCmdAiSetIdleScripted = 0x1B5,
    kCmdClearScriptText = 0x1B7,
    kCmdGetClipAmmo = 0x1B8,
    kCmdGetReserveAmmo = 0x1B9,
    kCmdAiClearAreaAssociations = 0x1BA,
    kCmdAiLinkArea1 = 0x1BB,
    kCmdAiLinkArea2 = 0x1BC,
    kCmdAiLinkArea3 = 0x1BD,
    kCmdAiLinkArea4 = 0x1BE,
    kCmdAiForceActivate = 0x1BF,
    kCmdGetUseableAnimProgress = 0x1C0,
    kCmdGetUseableAnimTimeLeft = 0x1C6,
    kCmdGetCharacterWord1C4 = 0x1C9,
    kCmdStartCameraPath = 0x1CA,
    kCmdStartCameraPathTimed = 0x1CB,
    kCmdSetUseableState = 0x1CC,
    kCmdAiModifyGoalFlag = 0x1CD,
    kCmdIsCameraPathActive = 0x1CE,
    kCmdSetCombatRangeNear = 0x1CF,
    kCmdSetCombatRangeMid = 0x1D0,
    kCmdSetCombatRangeFar = 0x1D1,
    kCmdHasEntityEnteredTrigger = 0x1D2,
    kCmdSetDoorAngleIn = 0x1D3,
    kCmdSetDoorAngleOut = 0x1D4,
    kCmdAiSetSubpackIgnoreBoundary = 0x1D5,
    kCmdIsEntityInsideTrigger = 0x1D6,
    kCmdAiDefineGoalGotoEntity = 0x1D7,
    kCmdAiDefineGoalGotoEntityAlt = 0x1D8,
    kCmdCopyScriptToEntity = 0x1D9,
};

enum {
    kScriptHalted = 0,           // CScriptVM::state
    kClassWeapon = 0x3001,       // CEntity::classFlags
    kWeaponClassAmmo = 3,        // CWeapon_GetClass
    kFxBone = 0x3E9,             // the bone a "PAT_" effect hangs on
    kGameStatePlaying = 1,       // (?)
    kAiCommandFailed = -1,
};

extern "C" {
extern cAI_Manager_t g_AiManager_006E5F78;
extern FxManager_t g_FxManager_0076BF38;
extern Vec4 g_ZeroVector_0076CAC0;
extern CutsceneCamera_t g_CutsceneCamera_0077E640;
extern Camera_t* g_Camera_00789488;
extern Camera_t* g_CutsceneCamera_0078D57C;
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_GameState_006D3834;
extern char g_InvalidNodeName_006D5BEC[];  // "...ERROR...INVALID...NODE...NAME..."

// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x005E09A0 void(s0,s1)
void OnScriptText_005E09A0(CAnimBlendAssociation* anim, void* entity);

// @abi 0x005E0980 eax(ecx)
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
// @abi 0x004CB5B0 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptAddEntity_004CB5B0(cAI_Manager_t* self, const char* name);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x00490240 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptRemoveEntity_00490240(cAI_Manager_t* self, const char* name);
// @abi 0x007B2AF0 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptSetEntityAsLeader_007B2AF0(cAI_Manager_t* self, const char* name);
// @abi 0x007B2B50 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptAddSubpackForLeader_007B2B50(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName);
// @abi 0x007B2BB0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptRemoveSubpackFromLeader_007B2BB0(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName);
// @abi 0x007B2C10 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptAddHunterToLeaderSubpack_007B2C10(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, const char* hunterName);
// @abi 0x007B2CA0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptRemoveHunterFromLeader_007B2CA0(cAI_Manager_t* self, const char* leaderName,
    const char* hunterName);
// @abi 0x007B2D10 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptAddLeaderEnemy_007B2D10(cAI_Manager_t* self, const char* leaderName,
    const char* enemyName);
// @abi 0x007B2D80 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptRemoveLeaderEnemy_007B2D80(cAI_Manager_t* self, const char* leaderName,
    const char* enemyName);
// @abi 0x007B4280 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptAddGoalForSubpack_007B4280(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, const char* goalName);
// @abi 0x007B4330 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptRemoveGoalFromSubpack_007B4330(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, const char* goalName);
// @abi 0x00466180 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptDefineGoalHuntEnemy_00466180(cAI_Manager_t* self, const char* goalName,
    const char* enemyName, int32_t /*unused*/, uint32_t duration);
// @abi 0x005E0960 st0(ecx)
float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self);
// @abi 0x00432E90 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t cAI_Manager_t_ScriptDefineGoalGuard_00432E90(cAI_Manager_t* self, const char* goalName, int32_t level,
    const char* nodeName, float radius, float duration, int32_t memberCount);
// @abi 0x004A4B30 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptAddPlayer_004A4B30(cAI_Manager_t* self, const char* name);
// @abi 0x005E08F0 eax(ecx)
CEntity* ScriptVM_t_PopEntityParam_005E08F0(CScriptVM* self);
// @abi 0x0042EA90 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptTriggerSoundUnique_0042EA90(cAI_Manager_t* self, const char* soundName, CEntity* entity);
// @abi 0x005E0AD0 eax(s0)
int32_t Sub_005E0AD0(const void* pointer);  // is it not null
// @abi 0x00429450 void(ecx,s0,s1)
void CEntity_SetFlags74_00429450(CEntity* self, uint32_t mask, int32_t set);
// @abi 0x00430EE0 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptDefineGoalBuddy_00430EE0(cAI_Manager_t* self, const char* goalName,
    const char* memberName, const char* targetName, const char* nodeName, float radius);
// @abi 0x007B2F70 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptIsEntityInSubpack_007B2F70(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, const char* entityName);
// @abi 0x007B2FF0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptGetNumberInSubpack_007B2FF0(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName);
// @abi 0x007B2DF0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptCopyLeaderEnemies_007B2DF0(cAI_Manager_t* self, const char* leaderName,
    const char* otherLeaderName);
// @abi 0x007B3060 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptIsEnemy_007B3060(cAI_Manager_t* self, const char* leaderName, const char* entityName);
// @abi 0x007B30D0 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptIsEntityIdleOrDead_007B30D0(cAI_Manager_t* self, const char* name);
// @abi 0x0042E800 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptIsEnemyInRange_0042E800(cAI_Manager_t* self, const char* name, const char* enemyName,
    float distance);
// @abi 0x0044F290 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptClearPedFlag20_0044F290(cAI_Manager_t* self, const char* name);
// @abi 0x007B32A0 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptSetPedFlag20_007B32A0(cAI_Manager_t* self, const char* name);
// @abi 0x0041E460 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGotoNode_0041E460(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, int32_t speed, int32_t reversePath,
    int32_t valueBC);
// @abi 0x005E0910 void(ecx,s0)
void ScriptVM_t_PopVec4Param_005E0910(CScriptVM* self, Vec4* out);
// @abi 0x0043A310 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
int32_t cAI_Manager_t_ScriptDefineGoalGotoNodeDirection_0043A310(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, Vec4* direction, int32_t speed, int32_t reversePath,
    int32_t valueBC);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x00459A40 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptDisableSight_00459A40(cAI_Manager_t* self, const char* name, int32_t seconds);
// @abi 0x007B3340 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptDisableHearing_007B3340(cAI_Manager_t* self, const char* name, int32_t seconds,
    int32_t deafFlag);
// @abi 0x007B4520 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptCanLeaderSenseEnemy_007B4520(cAI_Manager_t* self, const char* leaderName,
    const char* enemyName, int32_t level);
// @abi 0x007B32F0 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptHasPedFlag40_007B32F0(cAI_Manager_t* self, const char* name);
// @abi 0x005E0C10 eax(s0)
int32_t IsAutoPed_005E0C10(CEntity* entity);
// @abi 0x004F8C60 eax(ecx)
GraphNode_t* Sub_004F8C60(CPed* self);  // its node of the navigation graph (?)
// @abi 0x007A9DC0 eax(s0)
char* Graph_GetNodeName_007A9DC0(GraphNode_t* node);
// @abi 0x005E08D0 void(ecx,s0)
void ScriptVM_t_PushParam_005E08D0(CScriptVM* self, word_t a1);
// @abi 0x004684B0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptAddAreaToSubpack_004684B0(cAI_Manager_t* self, const char* subpackName,
    const char* areaName);
// @abi 0x007B2E50 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptRemoveAreaFromSubpack_007B2E50(cAI_Manager_t* self, const char* subpackName,
    const char* areaName);
// @abi 0x007B4850 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetIdleAction_007B4850(cAI_Manager_t* self, const char* name, int32_t action,
    int32_t scriptLevel);
// @abi 0x007B4770 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptSetIdleStandard_007B4770(cAI_Manager_t* self, const char* name, int32_t idleType,
    int32_t level, uint32_t minimum, uint32_t maximum);
// @abi 0x007B3690 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptClearIdleSlot_007B3690(cAI_Manager_t* self, const char* name, int32_t kind);
// @abi 0x007B2F10 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetSubpackCombatType_007B2F10(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, int32_t combatType);
// @abi 0x00402A80 eax(ecx,s0,s1)
word_t cAI_Manager_t_ScriptSetHunterHomeNodeNoDirection_00402A80(cAI_Manager_t* self, const char* name,
    const char* node);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x00414C10 void(ecx,s0,s1)
void Vec3Divide_00414C10(Vec3* out, const Vec3* v, float divisor);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(Vec3* out, const Vec3* v);
// @abi 0x005E0D10 eax(s0)
int32_t IsEntityType20001_005E0D10(CEntity* entity);
// @abi 0x005339C0 st0(ecx)
float CUseable_GetAnimTimeLeft_005339C0(CUseable* self);
// @abi 0x00533990 st0(ecx)
float CUseable_GetAnimProgress_00533990(CUseable* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005D0EB0 eax(s0)
int32_t SetCameraDirection_005D0EB0(Vec4* direction);
// @abi 0x005D0660 eax(s0)
int32_t SetCameraPosition_005D0660(const Vec4* position);
// @abi 0x004319C0 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
int32_t cAI_Manager_t_ScriptSetSearchDetails_004319C0(cAI_Manager_t* self, const char* name, float radius,
    int32_t restrictToArea, float maxLightPercent, int32_t keepPercent, int32_t markPercent, int32_t reassignTime,
    int32_t value1C);
// @abi 0x007B3890 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptSetSubpackSearchParams_007B3890(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, int32_t which, const char* searchName);
// @abi 0x0042B890 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptRemoveAllGoalsFromSubpack_0042B890(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName);
// @abi 0x005E0B40 eax(s0,s1)
int32_t IsEntityType200001_005E0B40(CEntity* entity, word_t /*unused*/);
// @abi 0x0042F050 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetHunterIdleDirection_0042F050(cAI_Manager_t* self, const char* name,
    const Vec3* direction);
// @abi 0x0042EFB0 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetHunterHomeNode_0042EFB0(cAI_Manager_t* self, const char* name, const char* nodeName,
    const float* direction);
// @abi 0x00520650 eax(ecx,s0)
int32_t CAutoPed_SetHeldSlotParam_00520650(CAutoPed* self, uint32_t variant);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDC70 void(ecx,s0)
void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDC10 void(ecx)
void String_t_ToLower_005FDC10(String_t* self);
// @abi 0x004AB3F0 eax(ecx,s0,s1,s2,s3)
void* Quat_t_Set_004AB3F0(Quat* self, float x, float y, float z, float w);
// @abi 0x0042BB60 eax(ecx,s0)
int32_t Hierarchy_t_FindBoneIndexById_0042BB60(Hierarchy_t* self, int32_t boneId);
// @abi 0x00434B3C eax(ecx)
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);  // Matrix constructor
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystem_0057A950(FxManager_t* self, const char* name, Matrix* offset,
    Matrix* parent, word_t a4);
// @abi 0x0057D410 void(ecx)
void FxSystem_t_CopyParentMatrix_0057D410(FxSystem_t* self);
// @abi 0x0057C810 void(ecx)
void FxSystem_t_PlayAndKill_0057C810(FxSystem_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self,
    void (*callback)(CAnimBlendAssociation*, void*), void* argument);
// @abi 0x00583AF0 void(ecx,s0)
void CutsceneCamera_t_AddAnimEntity_00583AF0(CutsceneCamera_t* self, CEntity* entity);
// @abi 0x004E2420 void(ecx)
void CEntity_StopAnimation_004E2420(CEntity* self);
// @abi 0x0041E4C0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptSetIdlePatrolDefault_0041E4C0(cAI_Manager_t* self, const char* name, int32_t idleType,
    int32_t level, uint32_t minimum, uint32_t maximum, const char* pathName, int32_t a8);
// @abi 0x00431710 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t cAI_Manager_t_ScriptSetIdleRadius_00431710(cAI_Manager_t* self, const char* name, int32_t idleType,
    int32_t scriptLevel, uint32_t waitMin, uint32_t waitMax, float radius);
// @abi 0x00433C30 eax(ecx,s0,s1,s2,s3)
int32_t cAI_Manager_t_ScriptAddIdlePathNodeNoDirection_00433C30(cAI_Manager_t* self, const char* name,
    const char* nodeName, int32_t a3, int32_t a4);
// @abi 0x007B4DC0 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptAddIdlePathNode_007B4DC0(cAI_Manager_t* self, const char* name, const char* nodeName,
    int32_t a3, int32_t a4, Vec4* direction);
// @abi 0x007B3400 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptSetActive_007B3400(cAI_Manager_t* self, const char* name, int32_t active);
// @abi 0x007B3450 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptIsActive_007B3450(cAI_Manager_t* self, const char* name);
// @abi 0x005E0C60 eax(s0)
int32_t IsHunter_005E0C60(CEntity* entity);
// @abi 0x005D4CC0 void(s0,s1)
void CameraTurnTimed_005D4CC0(const Vec4* target, int32_t milliseconds);
// @abi 0x00432EF0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGuardLookAt_00432EF0(cAI_Manager_t* self, const char* goalName,
    int32_t level, const char* nodeName, float radius, float duration, int32_t memberCount, const Vec4* lookAt);
// @abi 0x00453F50 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGotoNodeAlt_00453F50(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, int32_t speed, int32_t reversePath,
    int32_t valueBC);
// @abi 0x007B5120 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
int32_t cAI_Manager_t_ScriptDefineGoalGotoNodeDirectionAlt_007B5120(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* nodeName, Vec4* direction, int32_t speed, int32_t reversePath,
    int32_t valueBC);
// @abi 0x0042F2D0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptEntityPlayAnim_0042F2D0(cAI_Manager_t* self, const char* name, const char* anim);
// @abi 0x0042F330 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptEntityPlayAnimLooped_0042F330(cAI_Manager_t* self, const char* name, const char* anim,
    float time);
// @abi 0x007B33A0 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetIdleScripted_007B33A0(cAI_Manager_t* self, const char* name, int32_t scripted,
    int32_t withWeapon);
// @abi 0x005DF910 eax(s0)
CEScriptManager* FindManager_005DF910(CEntity* entity);
// @abi 0x005E0BD0 eax(s0)
int32_t IsCharacter_005E0BD0(CEntity* entity);
// @abi 0x005726F0 eax(ecx,s0)
CCollectable* CInventory_FindItemByTypeId2_005726F0(CInventory* self, int32_t type);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x0042F1E0 eax()
word_t cAI_Manager_t_ScriptClearAreaAssociations_0042F1E0();
// @abi 0x007B4920 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAI_Manager_t_ScriptLinkAreas_007B4920(cAI_Manager_t* self, const char* areaName, const char* linked1,
    const char* linked2, const char* linked3, const char* linked4);
// @abi 0x0044BC30 eax(ecx,s0)
int32_t cAI_Manager_t_ScriptForceActivate_0044BC30(cAI_Manager_t* self, const char* name);
// @abi 0x005C9FB0 eax(s0,s1,s2:b,s3:b,s4:b,s5)
int32_t CameraPath_t_Start_005C9FB0(const char* name, float duration, uint8_t linear, uint8_t movesCamera,
    uint8_t positionOnly, void* onFinished);
// @abi 0x00469FB0 eax(ecx,s0,s1)
int32_t cAI_Manager_t_ScriptModifyGoalFlag_00469FB0(cAI_Manager_t* self, const char* goalName, int32_t reverse);
// @abi 0x005D4CF0 eax()
int32_t IsCameraPathActive_005D4CF0();
// @abi 0x00494870 void(ecx,s0,s1)
void CCombat_t_SetRangeNear_00494870(CCombat_t* self, float distance, float spread);
// @abi 0x00494890 void(ecx,s0,s1)
void CCombat_t_SetRangeMid_00494890(CCombat_t* self, float distance, float spread);
// @abi 0x004948B0 void(ecx,s0,s1)
void CCombat_t_SetRangeFar_004948B0(CCombat_t* self, float distance, float spread);
// @abi 0x005E0B70 eax(s0)
int32_t IsEntityType400001_005E0B70(CEntity* entity);
// @abi 0x005318F0 eax(ecx,s0)
int32_t CTrigger_HasEntityIdEntered_005318F0(CTrigger* self, int32_t classId);
// @abi 0x005E0B10 eax(s0,s1)
int32_t IsEntityType60001_005E0B10(CEntity* entity, word_t /*unused*/);
// @abi 0x0046E450 eax(ecx,s0,s1,s2)
int32_t cAI_Manager_t_ScriptSetSubpackIgnoreBoundary_0046E450(cAI_Manager_t* self, const char* leaderName,
    const char* subpackName, int32_t ignoreBoundary);
// @abi 0x00531960 eax(ecx,s0)
int32_t CTrigger_IsEntityIdInside_00531960(CTrigger* self, int32_t id);
// @abi 0x007B4CA0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGotoEntity_007B4CA0(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* entityName, int32_t speed, int32_t reversePath,
    int32_t valueBC);
// @abi 0x00433050 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
int32_t cAI_Manager_t_ScriptDefineGoalGotoEntityAlt_00433050(cAI_Manager_t* self, const char* goalName,
    const char* memberName, int32_t level, const char* entityName, int32_t speed, int32_t reversePath,
    int32_t valueBC);
// @abi 0x005E0550 eax(s0,s1)
int32_t CopyScriptToEntity_005E0550(const char* entityName, const char* sourceName);
}

// A string argument is two words, its length on top of its address; the length is not used.
static const char* PopString(CScriptVM* self)
{
    ScriptVM_t_PopIntParam_005E0980(self);
    return (const char*)ScriptVM_t_PopIntParam_005E0980(self);
}

static int32_t PopInt(CScriptVM* self)
{
    return (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
}

static float PopFloat(CScriptVM* self)
{
    return ScriptVM_t_PopFloatParam_005E0960(self);
}

static CEntity* PopEntity(CScriptVM* self)
{
    return ScriptVM_t_PopEntityParam_005E08F0(self);
}

static void PopVector(CScriptVM* self, Vec4* out)
{
    ScriptVM_t_PopVec4Param_005E0910(self, out);
}

// CScriptVM::result, here a pointer
static void SetPointerResult(CScriptVM* self, const void* pointer)
{
    AT(word_t, self, 0x3C) = (word_t)pointer;
}

static void SetFloatResult(CScriptVM* self, float value)
{
    AT(float, &self->result, 0) = value;
}

// The gun of the given type the character carries, or null.
static CAmmoWeapon* FindGun(CEntity* entity, int32_t itemType)
{
    if (!IsCharacter_005E0BD0(entity)) {
        return nullptr;
    }
    CInventory* inventory = (CInventory*)((CCharacter*)entity)->inventory;
    if (inventory == nullptr) {
        return nullptr;
    }
    CCollectable* item = CInventory_FindItemByTypeId2_005726F0(inventory, itemType);
    if (item == nullptr || (item->classFlags & kClassWeapon) != kClassWeapon) {
        return nullptr;
    }
    CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)item)->primaryShot;
    if (weapon == nullptr || CWeapon_GetClass_00603490(weapon) != kWeaponClassAmmo) {
        return nullptr;
    }
    return (CAmmoWeapon*)weapon;
}

// Starts a particle effect on the entity's effect bone, or on the entity itself without one.
static void PlayEffectOnEntity(CEntity* entity, const char* effectName)
{
    String_t name;
    String_t_String_t_005FDE50(&name, effectName);
    String_t_ToLower_005FDC10(&name);

    Quat noTurn;
    Quat_t_Set_004AB3F0(&noTurn, 0.0f, 0.0f, 0.0f, 1.0f);

    Matrix* parent = nullptr;
    Hierarchy_t* hierarchy = ((Clump_t*)entity->clump)->hierarchy;
    if (hierarchy != nullptr) {
        int32_t bone = Hierarchy_t_FindBoneIndexById_0042BB60(hierarchy, kFxBone);
        if (bone != -1) {
            parent = hierarchy->matrices + bone;
        }
    }
    if (parent == nullptr) {
        parent = CEntity_GetWorldMatrix_00434B3C(entity);
    }

    Matrix offset;
    Sub_00476DE0(&offset);
    Quat_ToMatrix_0057FAB0(&noTurn, &offset);
    offset.m[3][0] = 0.0f;
    offset.m[3][1] = 0.0f;
    offset.m[3][2] = 0.0f;
    FxSystem_t* effect = FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, name.text, &offset, parent, 0);
    if (effect != nullptr) {
        FxSystem_t_CopyParentMatrix_0057D410(effect);
        FxSystem_t_PlayAndKill_0057C810(effect);
    }
    String_t_Dtor_005FDB40(&name);
}

// Command 1A1: plays an animation on the entity, stops the one it plays when the name is empty,
// or starts a particle effect when the name begins with "PAT_".
static void PlayEntityAnim(CScriptVM* self, CEntity* entity, const char* name, int32_t a2)
{
    String_t prefix;
    String_t_String_t_005FDE50(&prefix, name);
    String_t_Truncate_005FDC70(&prefix, 4);
    if (String_t_Equals_005FDA80(&prefix, "PAT_")) {
        PlayEffectOnEntity(entity, name + 4);
    } else if (strlen(name) == 0) {
        CEntity_StopAnimation_004E2420(entity);
        self->result = 1;
    } else {
        self->result = CallThis<int32_t>(VFUNC(entity, 0x60), entity, name, a2, (int32_t)1, (int32_t)1);
        if (self->result != 0) {
            CAnimBlendAssociation_SetFinishCallback_004AADD0((CAnimBlendAssociation*)entity->currentAnim,
                OnScriptText_005E09A0, entity);
        }
        if (g_GameState_006D3834 != kGameStatePlaying) {
            CutsceneCamera_t_AddAnimEntity_00583AF0(&g_CutsceneCamera_0077E640, entity);
        }
    }
    String_t_Dtor_005FDB40(&prefix);
}

// Runs one of the script commands 14D to 1D9. The arguments are popped last one first. The AI
// commands share the end of the function, which stores their result and reports a failure (to
// nobody: that function is empty). An unknown command halts the script.
// @fn 0x005D4D10 void(ecx)
extern "C" void CScriptVM_ExecuteGameCommands2_005D4D10(CScriptVM* self)
{
    cAI_Manager_t* ai = &g_AiManager_006E5F78;
    int32_t status;

    switch (self->opcode) {
    case kCmdAiAddEntity:
        status = cAI_Manager_t_ScriptAddEntity_004CB5B0(ai, PopString(self));
        break;
    case kCmdAiRemoveEntity:
        status = cAI_Manager_t_ScriptRemoveEntity_00490240(ai, PopString(self));
        break;
    case kCmdAiSetEntityAsLeader:
        status = cAI_Manager_t_ScriptSetEntityAsLeader_007B2AF0(ai, PopString(self));
        break;
    case kCmdAiAddSubpackForLeader: {
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptAddSubpackForLeader_007B2B50(ai, leader, subpack);
        break;
    }
    case kCmdAiRemoveSubpackFromLeader: {
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptRemoveSubpackFromLeader_007B2BB0(ai, leader, subpack);
        break;
    }
    case kCmdAiAddHunterToLeaderSubpack: {
        const char* hunter = PopString(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptAddHunterToLeaderSubpack_007B2C10(ai, leader, subpack, hunter);
        break;
    }
    case kCmdAiRemoveHunterFromLeader: {
        const char* hunter = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptRemoveHunterFromLeader_007B2CA0(ai, leader, hunter);
        break;
    }
    case kCmdAiAddLeaderEnemy: {
        const char* enemy = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptAddLeaderEnemy_007B2D10(ai, leader, enemy);
        break;
    }
    case kCmdAiRemoveLeaderEnemy: {
        const char* enemy = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptRemoveLeaderEnemy_007B2D80(ai, leader, enemy);
        break;
    }
    case kCmdAiAddGoalForSubpack: {
        const char* goal = PopString(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptAddGoalForSubpack_007B4280(ai, leader, subpack, goal);
        break;
    }
    case kCmdAiRemoveGoalFromSubpack: {
        const char* goal = PopString(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptRemoveGoalFromSubpack_007B4330(ai, leader, subpack, goal);
        break;
    }
    case kCmdAiDefineGoalHuntEnemy: {
        int32_t duration = PopInt(self);
        int32_t unused = PopInt(self);
        const char* enemy = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalHuntEnemy_00466180(ai, goal, enemy, unused, (uint32_t)duration);
        break;
    }
    case kCmdAiDefineGoalGuard: {
        int32_t memberCount = PopInt(self);
        float duration = PopFloat(self);
        float radius = PopFloat(self);
        const char* node = PopString(self);
        int32_t level = PopInt(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGuard_00432E90(ai, goal, level, node, radius, duration, memberCount);
        break;
    }
    case kCmdAiAddPlayer:
        status = cAI_Manager_t_ScriptAddPlayer_004A4B30(ai, PopString(self));
        break;
    case kCmdAiTriggerSoundUnique: {
        CEntity* entity = PopEntity(self);
        const char* sound = PopString(self);
        status = cAI_Manager_t_ScriptTriggerSoundUnique_0042EA90(ai, sound, entity);
        break;
    }

    case kCmdSetEntityFlag100: {
        int32_t set = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (Sub_005E0AD0(entity)) {
            CEntity_SetFlags74_00429450(entity, 0x100, set);
        }
        return;
    }
    case kCmdSetEntityWord94: {
        // On a plain CEntity this word is the head of the light list; the scripts give the address
        // of the value, and the entity itself as a plain number (?)
        uint32_t value = *(const uint32_t*)ScriptVM_t_PopIntParam_005E0980(self);
        CEntity* entity = (CEntity*)ScriptVM_t_PopIntParam_005E0980(self);
        if (Sub_005E0AD0(entity)) {
            AT(uint32_t, entity, 0x94) = value;
        }
        return;
    }
    case kCmdSetEntityWord98: {
        uint32_t value = *(const uint32_t*)ScriptVM_t_PopIntParam_005E0980(self);
        CEntity* entity = (CEntity*)ScriptVM_t_PopIntParam_005E0980(self);
        if (Sub_005E0AD0(entity)) {
            AT(uint32_t, entity, 0x98) = value;
        }
        return;
    }

    case kCmdAiDefineGoalBuddy: {
        float radius = PopFloat(self);
        const char* node = PopString(self);
        const char* target = PopString(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalBuddy_00430EE0(ai, goal, member, target, node, radius);
        break;
    }
    case kCmdAiIsEntityInSubpack: {
        const char* entity = PopString(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptIsEntityInSubpack_007B2F70(ai, leader, subpack, entity);
        break;
    }
    case kCmdAiGetNumberInSubpack: {
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptGetNumberInSubpack_007B2FF0(ai, leader, subpack);
        break;
    }
    case kCmdAiCopyLeaderEnemies: {
        const char* otherLeader = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptCopyLeaderEnemies_007B2DF0(ai, leader, otherLeader);
        break;
    }
    case kCmdAiIsEnemy: {
        const char* entity = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptIsEnemy_007B3060(ai, leader, entity);
        break;
    }
    case kCmdAiIsEntityIdleOrDead:
        self->result = cAI_Manager_t_ScriptIsEntityIdleOrDead_007B30D0(ai, PopString(self));
        return;
    case kCmdAiIsEnemyInRange: {
        float distance = PopFloat(self);
        const char* enemy = PopString(self);
        const char* name = PopString(self);
        self->result = cAI_Manager_t_ScriptIsEnemyInRange_0042E800(ai, name, enemy, distance);
        if (self->result == kAiCommandFailed) {
            self->result = 0;
        }
        return;
    }
    case kCmdAiClearPedFlag20:
        status = cAI_Manager_t_ScriptClearPedFlag20_0044F290(ai, PopString(self));
        break;
    case kCmdAiSetPedFlag20:
        status = cAI_Manager_t_ScriptSetPedFlag20_007B32A0(ai, PopString(self));
        break;
    case kCmdAiDefineGoalGotoNode: {
        int32_t reversePath = PopInt(self);
        int32_t speed = PopInt(self);
        const char* node = PopString(self);
        int32_t level = PopInt(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGotoNode_0041E460(ai, goal, member, level, node, speed, reversePath, 0);
        break;
    }
    case kCmdAiDefineGoalGotoNodeDirection: {
        int32_t reversePath = PopInt(self);
        int32_t speed = PopInt(self);
        Vec4 direction;
        PopVector(self, &direction);
        const char* node = PopString(self);
        int32_t level = PopInt(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGotoNodeDirection_0043A310(ai, goal, member, level, node, &direction,
            speed, reversePath, 0);
        break;
    }
    case kCmdAiDisableSight: {
        int32_t seconds = PopInt(self);
        const char* name = PopString(self);
        if (!Sub_005E0AD0(name) || FindEntityByName_004EC530(name) == nullptr) {
            self->result = 0;
            return;
        }
        status = cAI_Manager_t_ScriptDisableSight_00459A40(ai, name, seconds);
        break;
    }
    case kCmdAiDisableHearing: {
        int32_t seconds = PopInt(self);
        const char* name = PopString(self);
        // The original sets only the low byte of the flag; the other three are left over on its stack.
        bool deafFlag = false;
        if (seconds < 0) {
            seconds = (int32_t)(0u - (uint32_t)seconds);
            deafFlag = true;
        }
        if (!Sub_005E0AD0(name) || FindEntityByName_004EC530(name) == nullptr) {
            self->result = 0;
            return;
        }
        status = cAI_Manager_t_ScriptDisableHearing_007B3340(ai, name, seconds, deafFlag);
        break;
    }
    case kCmdAiCanLeaderSenseEnemy: {
        int32_t level = PopInt(self);
        const char* enemy = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptCanLeaderSenseEnemy_007B4520(ai, leader, enemy, level);
        break;
    }
    case kCmdAiHasPedFlag40:
        status = cAI_Manager_t_ScriptHasPedFlag40_007B32F0(ai, PopString(self));
        break;

    case kCmdGetPedNodeName: {
        CEntity* entity = PopEntity(self);
        const char* name = g_InvalidNodeName_006D5BEC;
        if (IsAutoPed_005E0C10(entity)) {
            name = Graph_GetNodeName_007A9DC0(Sub_004F8C60((CPed*)entity));
            if (name == nullptr) {
                name = g_InvalidNodeName_006D5BEC;
            }
        }
        SetPointerResult(self, name);
        word_t length = strlen(name);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)name);
        ScriptVM_t_PushParam_005E08D0(self, length);
        return;
    }

    case kCmdAiAddAreaToSubpack: {
        const char* area = PopString(self);
        const char* subpack = PopString(self);
        status = cAI_Manager_t_ScriptAddAreaToSubpack_004684B0(ai, subpack, area);
        break;
    }
    case kCmdAiRemoveAreaFromSubpack: {
        const char* area = PopString(self);
        const char* subpack = PopString(self);
        status = cAI_Manager_t_ScriptRemoveAreaFromSubpack_007B2E50(ai, subpack, area);
        break;
    }
    case kCmdAiSetIdleAction: {
        int32_t level = PopInt(self);
        int32_t action = PopInt(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetIdleAction_007B4850(ai, name, action, level);
        break;
    }
    case kCmdAiSetIdleStandard: {
        int32_t maximum = PopInt(self);
        int32_t minimum = PopInt(self);
        int32_t level = PopInt(self);
        int32_t idleType = PopInt(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetIdleStandard_007B4770(ai, name, idleType, level, (uint32_t)minimum,
            (uint32_t)maximum);
        break;
    }
    case kCmdAiClearIdleSlot: {
        int32_t kind = PopInt(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptClearIdleSlot_007B3690(ai, name, kind);
        break;
    }
    case kCmdAiSetSubpackCombatType: {
        int32_t combatType = PopInt(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptSetSubpackCombatType_007B2F10(ai, leader, subpack, combatType);
        break;
    }
    case kCmdAiSetHunterHomeNode: {
        const char* node = PopString(self);
        const char* name = PopString(self);
        status = (int32_t)cAI_Manager_t_ScriptSetHunterHomeNodeNoDirection_00402A80(ai, name, node);
        break;
    }

    case kCmdSetVector: {
        float z = PopFloat(self);
        float y = PopFloat(self);
        float x = PopFloat(self);
        Vec3* out = (Vec3*)ScriptVM_t_PopIntParam_005E0980(self);
        out->x = x;
        out->y = y;
        out->z = z;
        return;
    }
    case kCmdAddVectors: {
        Vec4 b;
        PopVector(self, &b);
        Vec4 a;
        PopVector(self, &a);
        Vec3* out = (Vec3*)ScriptVM_t_PopIntParam_005E0980(self);
        Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800((Vec3*)&sum, (const Vec3*)&a, (const Vec3*)&b);
        // Unlike the commands below, this one leaves the fourth number alone.
        out->x = sum.x;
        out->y = sum.y;
        out->z = sum.z;
        return;
    }
    case kCmdSubtractVectors: {
        Vec4 b;
        PopVector(self, &b);
        Vec4 a;
        PopVector(self, &a);
        Vec4* out = (Vec4*)ScriptVM_t_PopIntParam_005E0980(self);
        Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830((Vec3*)&difference, (const Vec3*)&a, (const Vec3*)&b);
        *out = difference;
        return;
    }
    case kCmdScaleVector: {
        Vec4 v;
        PopVector(self, &v);
        float scale = PopFloat(self);
        Vec4* out = (Vec4*)ScriptVM_t_PopIntParam_005E0980(self);
        Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860((Vec3*)&scaled, (const Vec3*)&v, scale);
        *out = scaled;
        return;
    }
    case kCmdDivideVector: {
        Vec4 v;
        PopVector(self, &v);
        float divisor = PopFloat(self);
        Vec4* out = (Vec4*)ScriptVM_t_PopIntParam_005E0980(self);
        Vec4 quotient = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3Divide_00414C10((Vec3*)&quotient, (const Vec3*)&v, divisor);
        *out = quotient;
        return;
    }
    case kCmdNegateVector: {
        Vec4* vector = (Vec4*)ScriptVM_t_PopIntParam_005E0980(self);
        Vec4 v = *vector;
        Vec3_Negate_0060D8C0((Vec3*)&v, (const Vec3*)&v);
        *vector = v;
        return;
    }

    case kCmdGetCameraPosition: {
        Camera_t* camera = g_CutsceneCamera_0078D57C;
        if (g_CutsceneRunning_0078D584 == 0) {
            camera = g_Camera_00789488;
        }
        const float* position = nullptr;
        if (camera != nullptr) {
            position = GetSyncedMatrix_0044FB40((Frame_t*)camera->frame)->m[3];
        }
        SetPointerResult(self, position);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)position);
        return;
    }
    case kCmdSetCameraDirection: {
        Vec4 direction;
        PopVector(self, &direction);
        self->result = SetCameraDirection_005D0EB0(&direction);
        return;
    }
    case kCmdSetCameraPosition: {
        Vec4 position;
        PopVector(self, &position);
        self->result = SetCameraPosition_005D0660(&position);
        return;
    }
    case kCmdGetEntityVector: {
        // Row 2 of the matrix at +40 of the entity's root frame, its facing (?)
        CEntity* entity = PopEntity(self);
        const void* vector = &g_ZeroVector_0076CAC0;
        if (Sub_005E0AD0(entity)) {
            vector = &AT(uint8_t, ((Clump_t*)entity->clump)->rootFrame, 0x60);
        }
        SetPointerResult(self, vector);
        ScriptVM_t_PushParam_005E08D0(self, (word_t)vector);
        return;
    }

    case kCmdAiSetSearchDetails: {
        int32_t value1C = PopInt(self);
        int32_t reassignTime = PopInt(self);
        int32_t markPercent = PopInt(self);
        int32_t keepPercent = PopInt(self);
        float maxLightPercent = PopFloat(self);
        int32_t restrictToArea = PopInt(self);
        float radius = PopFloat(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetSearchDetails_004319C0(ai, name, radius, restrictToArea, maxLightPercent,
            keepPercent, markPercent, reassignTime, value1C);
        break;
    }
    case kCmdAiSetSubpackSearchParams: {
        const char* search = PopString(self);
        int32_t which = PopInt(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptSetSubpackSearchParams_007B3890(ai, leader, subpack, which, search);
        break;
    }
    case kCmdAiRemoveAllGoalsFromSubpack: {
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptRemoveAllGoalsFromSubpack_0042B890(ai, leader, subpack);
        break;
    }
    case kCmdSetSlideDoorDistance: {
        float distance = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType200001_005E0B40(entity, 1)) {
            ((CSlideDoor*)entity)->slideDistance = distance;
        }
        return;
    }
    case kCmdAiSetHunterIdleDirection: {
        Vec4 direction;
        PopVector(self, &direction);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetHunterIdleDirection_0042F050(ai, name, (const Vec3*)&direction);
        break;
    }
    case kCmdAiSetHunterHomeNodeDirection: {
        Vec4 direction;
        PopVector(self, &direction);
        const char* node = PopString(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetHunterHomeNode_0042EFB0(ai, name, node, &direction.x);
        break;
    }
    case kCmdSetHeldSlotParam: {
        int32_t variant = PopInt(self);
        CEntity* entity = PopEntity(self);
        self->result = 0;
        if (IsAutoPed_005E0C10(entity)) {
            self->result = CAutoPed_SetHeldSlotParam_00520650((CAutoPed*)entity, (uint32_t)variant);
        }
        return;
    }
    case kCmdPlayEntityAnim: {
        int32_t a2 = PopInt(self);
        const char* name = PopString(self);
        CEntity* entity = PopEntity(self);
        self->result = 0;
        if (entity != nullptr && Sub_005E0AD0(name)) {
            PlayEntityAnim(self, entity, name, a2);
        }
        return;
    }

    case kCmdAiSetIdlePatrol: {
        const char* path = PopString(self);
        int32_t maximum = PopInt(self);
        int32_t minimum = PopInt(self);
        int32_t level = PopInt(self);
        int32_t idleType = PopInt(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetIdlePatrolDefault_0041E4C0(ai, name, idleType, level, (uint32_t)minimum,
            (uint32_t)maximum, path, 0);
        break;
    }
    case kCmdAiSetIdleRadius: {
        float radius = PopFloat(self);
        int32_t maximum = PopInt(self);
        int32_t minimum = PopInt(self);
        int32_t level = PopInt(self);
        int32_t idleType = PopInt(self);
        const char* name = PopString(self);
        if (name == nullptr) {
            self->result = kAiCommandFailed;
            aAI_EntityInterface_NullStub_ret4_004670B0(5);
            return;
        }
        status = cAI_Manager_t_ScriptSetIdleRadius_00431710(ai, name, idleType, level, (uint32_t)minimum,
            (uint32_t)maximum, radius);
        break;
    }
    case kCmdAiAddIdlePathNode: {
        int32_t a4 = PopInt(self);
        int32_t a3 = PopInt(self);
        const char* node = PopString(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptAddIdlePathNodeNoDirection_00433C30(ai, name, node, a3, a4);
        break;
    }
    case kCmdAiAddIdlePathNodeDirection: {
        Vec4 direction;
        PopVector(self, &direction);
        int32_t a4 = PopInt(self);
        int32_t a3 = PopInt(self);
        const char* node = PopString(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptAddIdlePathNode_007B4DC0(ai, name, node, a3, a4, &direction);
        break;
    }
    case kCmdAiSetActive: {
        int32_t active = PopInt(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetActive_007B3400(ai, name, active);
        break;
    }
    case kCmdAiIsActive:
        status = cAI_Manager_t_ScriptIsActive_007B3450(ai, PopString(self));
        break;
    case kCmdIsEntityAlive: {
        CEntity* entity = FindEntityByName_004EC530(PopString(self));
        self->result = entity != nullptr && entity->health > 0.0f;
        return;
    }
    case kCmdSetHunterTimerPercent: {
        int32_t percent = PopInt(self);
        const char* name = PopString(self);
        self->result = 0;
        if ((uint32_t)percent > 100) {
            return;
        }
        CEntity* entity = FindEntityByName_004EC530(name);
        if (!IsHunter_005E0C60(entity)) {
            return;
        }
        void* timers = ((CAutoPed*)entity)->aiTimers;
        if (timers == nullptr) {
            return;
        }
        AT(float, timers, 0x20) = (float)percent;
        AT(float, timers, 0x1C) = (float)percent;
        self->result = 1;
        return;
    }
    case kCmdSetSlideDoorSpeed: {
        float speed = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType200001_005E0B40(entity, 1)) {
            ((CSlideDoor*)entity)->speed = (float)fabs(speed);
        }
        return;
    }
    case kCmdTurnCamera: {
        int32_t milliseconds = PopInt(self);
        Vec4 target;
        PopVector(self, &target);
        CameraTurnTimed_005D4CC0(&target, milliseconds);
        return;
    }

    case kCmdAiDefineGoalGuardLookAt: {
        Vec4 lookAt;
        PopVector(self, &lookAt);
        int32_t memberCount = PopInt(self);
        float duration = PopFloat(self);
        float radius = PopFloat(self);
        const char* node = PopString(self);
        int32_t level = PopInt(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGuardLookAt_00432EF0(ai, goal, level, node, radius, duration,
            memberCount, &lookAt);
        break;
    }
    case kCmdAiDefineGoalGotoNodeAlt: {
        int32_t reversePath = PopInt(self);
        int32_t speed = PopInt(self);
        const char* node = PopString(self);
        int32_t level = PopInt(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGotoNodeAlt_00453F50(ai, goal, member, level, node, speed, reversePath,
            0);
        break;
    }
    case kCmdAiDefineGoalGotoNodeDirectionAlt: {
        int32_t reversePath = PopInt(self);
        int32_t speed = PopInt(self);
        Vec4 direction;
        PopVector(self, &direction);
        const char* node = PopString(self);
        int32_t level = PopInt(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGotoNodeDirectionAlt_007B5120(ai, goal, member, level, node, &direction,
            speed, reversePath, 0);
        break;
    }
    case kCmdAiEntityPlayAnim: {
        const char* anim = PopString(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptEntityPlayAnim_0042F2D0(ai, name, anim);
        break;
    }
    case kCmdAiEntityPlayAnimLooped: {
        float time = PopFloat(self);
        const char* anim = PopString(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptEntityPlayAnimLooped_0042F330(ai, name, anim, time);
        break;
    }
    case kCmdAiSetIdleScripted: {
        int32_t withWeapon = PopInt(self);
        int32_t scripted = PopInt(self);
        const char* name = PopString(self);
        status = cAI_Manager_t_ScriptSetIdleScripted_007B33A0(ai, name, scripted, withWeapon);
        break;
    }

    case kCmdClearScriptText: {
        self->result = 0;
        CEntity* entity = PopEntity(self);
        if (!Sub_005E0AD0(entity)) {
            return;
        }
        CEScriptManager* manager = FindManager_005DF910(entity);
        if (manager != nullptr) {
            memset(manager->textBuffer, ' ', 0x40);
            self->result = 1;
        }
        return;
    }
    case kCmdGetClipAmmo: {
        self->result = -1;
        int32_t itemType = PopInt(self);
        CEntity* entity = PopEntity(self);
        CAmmoWeapon* gun = FindGun(entity, itemType);
        if (gun != nullptr) {
            self->result = (int32_t)gun->clipAmmo;
        }
        return;
    }
    case kCmdGetReserveAmmo: {
        self->result = -1;
        int32_t itemType = PopInt(self);
        CEntity* entity = PopEntity(self);
        CAmmoWeapon* gun = FindGun(entity, itemType);
        if (gun != nullptr) {
            self->result = (int32_t)gun->reserveAmmo;
        }
        return;
    }

    case kCmdAiClearAreaAssociations:
        status = (int32_t)cAI_Manager_t_ScriptClearAreaAssociations_0042F1E0();
        break;
    case kCmdAiLinkArea1: {
        const char* linked1 = PopString(self);
        const char* area = PopString(self);
        status = cAI_Manager_t_ScriptLinkAreas_007B4920(ai, area, linked1, nullptr, nullptr, nullptr);
        break;
    }
    case kCmdAiLinkArea2: {
        const char* linked2 = PopString(self);
        const char* linked1 = PopString(self);
        const char* area = PopString(self);
        status = cAI_Manager_t_ScriptLinkAreas_007B4920(ai, area, linked1, linked2, nullptr, nullptr);
        break;
    }
    case kCmdAiLinkArea3: {
        const char* linked3 = PopString(self);
        const char* linked2 = PopString(self);
        const char* linked1 = PopString(self);
        const char* area = PopString(self);
        status = cAI_Manager_t_ScriptLinkAreas_007B4920(ai, area, linked1, linked2, linked3, nullptr);
        break;
    }
    case kCmdAiLinkArea4: {
        const char* linked4 = PopString(self);
        const char* linked3 = PopString(self);
        const char* linked2 = PopString(self);
        const char* linked1 = PopString(self);
        const char* area = PopString(self);
        status = cAI_Manager_t_ScriptLinkAreas_007B4920(ai, area, linked1, linked2, linked3, linked4);
        break;
    }
    case kCmdAiForceActivate:
        status = cAI_Manager_t_ScriptForceActivate_0044BC30(ai, PopString(self));
        break;

    case kCmdGetUseableAnimProgress: {
        CEntity* entity = PopEntity(self);
        SetFloatResult(self, 0.0f);
        if (IsEntityType20001_005E0D10(entity)) {
            SetFloatResult(self, CUseable_GetAnimProgress_00533990((CUseable*)entity));
        }
        return;
    }
    case kCmdGetUseableAnimTimeLeft: {
        CEntity* entity = PopEntity(self);
        SetFloatResult(self, 0.0f);
        if (IsEntityType20001_005E0D10(entity)) {
            SetFloatResult(self, CUseable_GetAnimTimeLeft_005339C0((CUseable*)entity));
        }
        return;
    }
    case kCmdGetCharacterWord1C4: {
        self->result = 0;
        CEntity* entity = PopEntity(self);
        if (IsCharacter_005E0BD0(entity)) {
            self->result = AT(int32_t, entity, 0x1C4);
        }
        return;
    }
    case kCmdStartCameraPath: {
        self->result = 0;
        const char* name = PopString(self);
        self->result = CameraPath_t_Start_005C9FB0(name, 0.0f, 1, 1, 1, (void*)NullStub_004E1150);
        return;
    }
    case kCmdStartCameraPathTimed: {
        self->result = 0;
        int32_t positionOnly = PopInt(self);
        int32_t movesCamera = PopInt(self);
        int32_t linear = PopInt(self);
        float duration = PopFloat(self);
        const char* name = PopString(self);
        self->result = CameraPath_t_Start_005C9FB0(name, duration, linear != 0, movesCamera != 0, positionOnly != 0,
            (void*)NullStub_004E1150);
        return;
    }
    case kCmdSetUseableState: {
        int32_t state = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType20001_005E0D10(entity)) {
            ((CUseable*)entity)->state = state;
        }
        return;
    }
    case kCmdAiModifyGoalFlag: {
        int32_t reverse = PopInt(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptModifyGoalFlag_00469FB0(ai, goal, reverse);
        break;
    }
    case kCmdIsCameraPathActive:
        self->result = IsCameraPathActive_005D4CF0();
        return;

    case kCmdSetCombatRangeNear: {
        float spread = PopFloat(self);
        float distance = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsAutoPed_005E0C10(entity)) {
            CCombat_t_SetRangeNear_00494870((CCombat_t*)((CAutoPed*)entity)->m_pAim, distance, spread);
        }
        return;
    }
    case kCmdSetCombatRangeMid: {
        float spread = PopFloat(self);
        float distance = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsAutoPed_005E0C10(entity)) {
            CCombat_t_SetRangeMid_00494890((CCombat_t*)((CAutoPed*)entity)->m_pAim, distance, spread);
        }
        return;
    }
    case kCmdSetCombatRangeFar: {
        float spread = PopFloat(self);
        float distance = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsAutoPed_005E0C10(entity)) {
            CCombat_t_SetRangeFar_004948B0((CCombat_t*)((CAutoPed*)entity)->m_pAim, distance, spread);
        }
        return;
    }

    case kCmdHasEntityEnteredTrigger: {
        self->result = 0;
        int32_t id = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType400001_005E0B70(entity)) {
            self->result = CTrigger_HasEntityIdEntered_005318F0((CTrigger*)entity, id);
        }
        return;
    }
    case kCmdSetDoorAngleIn: {
        self->result = 0;
        float degrees = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType60001_005E0B10(entity, 1)) {
            ((CDoor*)entity)->maxOpenAngleIn = (float)(degrees * 3.1415927410125732 / 180.0);
        }
        return;
    }
    case kCmdSetDoorAngleOut: {
        self->result = 0;
        float degrees = PopFloat(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType60001_005E0B10(entity, 1)) {
            ((CDoor*)entity)->maxOpenAngleOut = (float)(degrees * 3.1415927410125732 / 180.0);
        }
        return;
    }
    case kCmdAiSetSubpackIgnoreBoundary: {
        int32_t ignoreBoundary = PopInt(self);
        const char* subpack = PopString(self);
        const char* leader = PopString(self);
        status = cAI_Manager_t_ScriptSetSubpackIgnoreBoundary_0046E450(ai, leader, subpack, ignoreBoundary);
        break;
    }
    case kCmdIsEntityInsideTrigger: {
        self->result = 0;
        int32_t id = PopInt(self);
        CEntity* entity = PopEntity(self);
        if (IsEntityType400001_005E0B70(entity)) {
            self->result = CTrigger_IsEntityIdInside_00531960((CTrigger*)entity, id);
        }
        return;
    }
    case kCmdAiDefineGoalGotoEntity: {
        int32_t reversePath = PopInt(self);
        int32_t speed = PopInt(self);
        const char* entity = PopString(self);
        int32_t level = PopInt(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGotoEntity_007B4CA0(ai, goal, member, level, entity, speed, reversePath,
            0);
        break;
    }
    case kCmdAiDefineGoalGotoEntityAlt: {
        int32_t reversePath = PopInt(self);
        int32_t speed = PopInt(self);
        const char* entity = PopString(self);
        int32_t level = PopInt(self);
        const char* member = PopString(self);
        const char* goal = PopString(self);
        status = cAI_Manager_t_ScriptDefineGoalGotoEntityAlt_00433050(ai, goal, member, level, entity, speed,
            reversePath, 0);
        break;
    }
    case kCmdCopyScriptToEntity: {
        const char* entityName = PopString(self);
        const char* sourceName = PopString(self);
        self->result = CopyScriptToEntity_005E0550(entityName, sourceName);
        return;
    }

    default:
        self->state = kScriptHalted;
        return;
    }

    self->result = status;
    if (status == kAiCommandFailed) {
        aAI_EntityInterface_NullStub_ret4_004670B0(0x21);
    }
}
