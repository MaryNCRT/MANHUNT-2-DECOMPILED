// The start of a scripted objective's action, the table of melee fighting styles, and the updates of two
// ped acts: looking for free space around a target, and keeping in a range of distances from it.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiGoal_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveScriptedAction.h"
#include "mh2/classes/cAI_Subpack.h"

// cAI_Goal_t::type, names from 004305F0
enum GoalType : int32_t {
    kGoalGoto = 1,
    kGoalSearch = 2,
    kGoalFollow = 3,
    kGoalGuard = 4,
    kGoalPatrol = 5,
    kGoalCamp = 6,
    kGoalCombatMelee = 8,
    kGoalCombatGun = 9,
    kGoalCombatGunInRadius = 10,
    kGoalMeleeAttackVector = 11,
    kGoalShootVector = 12,
    kGoalOrbit = 13,
    kGoalHide = 14,
    kGoalCoverSeek = 15,
    kGoalStop = 16,
};

// cAI_ObjectiveScriptedAction::state
enum ScriptedState : int32_t {
    kScriptedNone = 0,
    kScriptedGoto = 1,
    kScriptedSearch = 2,
    kScriptedFollow = 3,
    kScriptedGuard = 4,
    kScriptedPatrol = 5,
    kScriptedCamp = 6,
    kScriptedCombatMelee = 7,
    kScriptedCombatGun = 8,
    kScriptedCombatGunInRadius = 9,
    kScriptedOrbit = 10,
    kScriptedHide = 11,
    kScriptedCoverSeek = 12,
    kScriptedMeleeAttackVector = 13,
    kScriptedShootVector = 14,
    kScriptedStop = 15,
};

// AITaskParams_t::kind, as the scripted actions use it
enum TaskKind : int32_t {
    kTaskStop = 0,
    kTaskPatrol = 2,
    kTaskGuard = 3,
    kTaskFollow = 4,
    kTaskOrbit = 7,
    kTaskHide = 8,
    kTaskCoverSeek = 9,
    kTaskCombatMelee = 0xA,
    kTaskCombatGun = 0xB,
    kTaskCombatGunStance1 = 0xC,
    kTaskMeleeAttackVector = 0xD,
    kTaskShootVector = 0xF,
    kTaskGoto = 0x10,
    kTaskCamp = 0x12,
};

enum { kCommandInstructions = 0x16 };  // command type

// CNavPoint::type
enum NavPointType : int32_t {
    kNavPointPed = 0,
    kNavPointEntity = 1,
    kNavPointType4 = 4,
    kNavPointFormation = 5,
    kNavPointNone = 6,
};

enum { kEntityFlag8 = 0x8 };  // CEntity::flags
enum { kActFindSpace = 9 };   // CPedAct::m_type

// CPedActFindSpace::m_state
enum FindSpaceState : int32_t {
    kFindSpaceMove = 0,
    kFindSpaceWait = 2,    // for a while, when the ped cannot get further
    kFindSpaceStand = 3,   // in a good place
    kFindSpaceFailed = 5,
};

// CPedActGo::m_state
enum GoState : int32_t {
    kGoArrived = 0,
    kGoOnWay = 1,
    kGoState2 = 2,
    kGoNoWay = 3,
    kGoDetour = 4,  // the way does not lead in the wanted direction
};

extern "C" {
aAI_Coordinator* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self);
aAI_Coordinator* aAI_Objective_CreateCoordinateSearch_00441120(aAI_Objective* self);
aAI_Coordinator* aAI_Objective_CreateCoordinateGuard_00441180(aAI_Objective* self);
aAI_Coordinator* aAI_Objective_CreateCoordinateGenericCombat_00441210(aAI_Objective* self);
void* CreateCommand_0046D670(word_t type);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
void AITaskParams_t_SetPath_00489C14(AITaskParams_t* self, void* path);
word_t cAI_Goal_t_GetDistance_0045EAB0(cAI_Goal_t* self);
word_t AiGoal_t_GetType_0046BAC0(void* self);

void CMeleeTraits_InitTraining_0046EC70(int32_t index);
void CMeleeTraits_InitDefault_0046EFD0(int32_t index);
void CMeleeTraits_InitHardest_0046F330(int32_t index);
void CMeleeTraits_InitOffensive_0046F630(int32_t index);
void CMeleeTraits_InitDefensive_0046F990(int32_t index);
void CMeleeTraits_InitHood_0046FF50(int32_t index);
void CMeleeTraits_InitSkin_004702F0(int32_t index);
void CMeleeTraits_InitWardog_004706A0(int32_t index);
void CMeleeTraits_InitInnocent_00470A60(int32_t index);
void CMeleeTraits_InitSmiley_00470E40(int32_t index);
void CMeleeTraits_InitPiggsy_004711F0(int32_t index);
void CMeleeTraits_InitHoodHard_00471560(int32_t index);
void CMeleeTraits_InitSkinHard_00471900(int32_t index);
void CMeleeTraits_InitInnocentHard_00471CC0(int32_t index);
void CMeleeTraits_InitWardogHard_00472080(int32_t index);
void CMeleeTraits_InitSmileyHard_00472450(int32_t index);
void CMeleeTraits_InitPiggsyHard_00472800(int32_t index);
void CMeleeTraits_InitQuickOnly_00472B70(int32_t index);
void CMeleeTraits_InitHardOnly_00472C40(int32_t index);
void CMeleeTraits_InitTauntOnly_00472D40(word_t index);
void CMeleeTraits_InitCounterOnly_00472DA0(int32_t index);
void CMeleeTraits_InitBlockOnly_00472F90(int32_t index);
void CMeleeTraits_InitGrappleOnly_004730E0(int32_t index);
void CMeleeTraits_SetAttackWeights_0046E980(CMeleeTraits* self, int32_t lastAction, float weight0, float quick, float hard,
                                            float grapple, float block, float unused6);
void CMeleeTraits_SetStanceWeights_0046EB90(CMeleeTraits* self, float a1, float a2, float a3, float a4);
void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5);
void CMeleeTraits_SetRangeParams_0046EC00(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5, float a6);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
word_t SaveProfile_t_GetDifficulty_00547CC0();

CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedSpace* Sub_004742F0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
PedCondition_t* CPedAct_GetPedCondition_00474310(CPedAct* self);
int32_t CNavPoint_IsTargetValid_00469BE0(CNavPoint* self);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, void* formationPoint);
void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point);
void CNavTactics_MoveToPosition_004A0020(CNavTactics* self, const Vec4* position);
int32_t CNavTactics_StrafeAround_004A00B0(CNavTactics* self, const CNavPoint* target, const Vec4* wantedDirection);
int32_t CNavTactics_GetSeparationOffset_004A0670(CNavTactics* self, float distance, Vec4* offset, CAutoPed** nearest,
                                                 PtrList_t* peds);
int32_t CPedSpace_IsLineBlockedByPed_004A2C70(CPedSpace* self, const Vec4* point, void* ignoredCollisionObject);
int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);
Vec3* CNavigation_GetMoveDir_00475620(CNavigation* self);
Vec3* CNavigation_GetSecondaryDir_00475640(CNavigation* self);
void CPedActGo_ComputeDirection_00478C10(CPedActGo* self);
float RandomFloatInRange_0057DC70(float min, float max);
float GetGameTimeSeconds_00414DA0();

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
void* VectorScale_00430900(void* out, const void* a, float scale);

extern CMeleeTraits g_MeleeTraits_006E7B80[33];
extern int32_t g_MeleeTraitsReady_006E7B78;
extern uint32_t g_GameTimeMs_006ECE6C;
}
// @abi 0x004411E0 eax(ecx)
// @abi 0x00441120 eax(ecx)
// @abi 0x00441180 eax(ecx)
// @abi 0x00441210 eax(ecx)
// @abi 0x0046D670 eax(s0)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427980 void(ecx,s0)
// @abi 0x004275E0 void(ecx,s0)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x00427AB0 void(ecx,s0)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x00489C14 void(ecx,s0)
// @abi 0x0045EAB0 eax(ecx)
// @abi 0x0046BAC0 eax(ecx)
// @abi 0x0046EC70 void(s0)
// @abi 0x0046EFD0 void(s0)
// @abi 0x0046F330 void(s0)
// @abi 0x0046F630 void(s0)
// @abi 0x0046F990 void(s0)
// @abi 0x0046FF50 void(s0)
// @abi 0x004702F0 void(s0)
// @abi 0x004706A0 void(s0)
// @abi 0x00470A60 void(s0)
// @abi 0x00470E40 void(s0)
// @abi 0x004711F0 void(s0)
// @abi 0x00471560 void(s0)
// @abi 0x00471900 void(s0)
// @abi 0x00471CC0 void(s0)
// @abi 0x00472080 void(s0)
// @abi 0x00472450 void(s0)
// @abi 0x00472800 void(s0)
// @abi 0x00472B70 void(s0)
// @abi 0x00472C40 void(s0)
// @abi 0x00472D40 void(s0)
// @abi 0x00472DA0 void(s0)
// @abi 0x00472F90 void(s0)
// @abi 0x004730E0 void(s0)
// @abi 0x0046E980 void(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x0046EB90 void(ecx,s0,s1,s2,s3)
// @abi 0x0046EBC0 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x0046EC00 void(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x00547CC0 eax()
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474310 eax(ecx)
// @abi 0x00469BE0 eax(ecx)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049D0D0 void(ecx,s0)
// @abi 0x00496090 void(ecx,s0)
// @abi 0x004A0020 void(ecx,s0)
// @abi 0x004A00B0 eax(ecx,s0,s1)
// @abi 0x004A0670 eax(ecx,s0,s1,s2,s3)
// @abi 0x004A2C70 eax(ecx,s0,s1)
// @abi 0x0051E770 eax(ecx,s0)
// @abi 0x00475620 eax(ecx)
// @abi 0x00475640 eax(ecx)
// @abi 0x00478C10 void(ecx)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00430900 eax(s0,s1,s2)

// ---- Scripted action ----

// Takes the new coordinator, sets the state, and creates the instructions for the coordinator.
static AITaskParams_t* BeginAction(cAI_ObjectiveScriptedAction* self, aAI_Coordinator* coordinator, ScriptedState state)
{
    self->controller = coordinator;
    self->state = state;
    return (AITaskParams_t*)CreateCommand_0046D670(kCommandInstructions);
}

static void StartCoordinator(cAI_ObjectiveScriptedAction* self, AITaskParams_t* params)
{
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, params, self);
}

static void StartGoto(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedGoto);
    AITaskParams_t_SetNode_004272B0(params, self->node);
    AITaskParams_t_SetMoveSpeedKind_00427720(params, AT(int32_t, self, 0xE4));  // the goal's move mode
    params->kind = kTaskGoto;
    AITaskParams_t_SetContactLevel_00427980(params, self->priority);
    AT(int32_t, params, 0x60) = AT(int32_t, self->goal, 0x78);
    AT(int32_t, params, 0x68) = AT(int32_t, self->goal, 0x74);
    AITaskParams_t_SetReversePath_004275E0(params, 1);
    if (self->hasPosition) {
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)self->position);
    }
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    StartCoordinator(self, params);
}

static void StartSearch(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateSearch_00441120(self), kScriptedSearch);
    AITaskParams_t_SetNode_004272B0(params, self->node);
    StartCoordinator(self, params);
}

static void StartFollow(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedFollow);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    AITaskParams_t_SetMoveSpeedKind_00427720(params, 0);
    params->kind = kTaskFollow;
    StartCoordinator(self, params);
}

static void StartGuard(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGuard_00441180(self), kScriptedGuard);
    AITaskParams_t_SetNode_004272B0(params, self->node);
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    AITaskParams_t_SetDuration_00427C80(params, (int32_t)AT(float, self, 0xE0));
    params->kind = kTaskGuard;
    if (self->hasPosition2) {
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)self->position2);
    }
    AITaskParams_t_SetReversePath_004275E0(params, AT(int32_t, self, 0xFC));  // the goal's guard flag
    AITaskParams_t_SetSubjectId_00427AB0(params, AT(int32_t, self->goal, 0x7C));
    AITaskParams_t_SetContactLevel_00427980(params, self->priority);
    StartCoordinator(self, params);
}

static void StartPatrol(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedPatrol);
    AITaskParams_t_SetPath_00489C14(params, AT(void*, self, 0xD4));
    params->kind = kTaskPatrol;
    StartCoordinator(self, params);
}

static void StartCamp(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedCamp);
    AITaskParams_t_SetNode_004272B0(params, self->node);
    AITaskParams_t_SetDuration_00427C80(params, AT(int32_t, self, 0xD8));
    params->kind = kTaskCamp;
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    StartCoordinator(self, params);
}

// The combat actions wait until the subpack has a stance that allows them.
static bool HasMeleeStance(const cAI_ObjectiveScriptedAction* self)
{
    int32_t stance = self->subpack->stance;
    return stance == 0 || stance == 3;
}

static bool HasGunStance(const cAI_ObjectiveScriptedAction* self)
{
    int32_t stance = self->subpack->stance;
    return stance == 1 || stance == 2;
}

static void StartCombatMelee(cAI_ObjectiveScriptedAction* self)
{
    if (!HasMeleeStance(self)) {
        return;
    }
    AITaskParams_t* params =
        BeginAction(self, aAI_Objective_CreateCoordinateGenericCombat_00441210(self), kScriptedCombatMelee);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    params->kind = kTaskCombatMelee;
    StartCoordinator(self, params);
}

static void StartCombatGun(cAI_ObjectiveScriptedAction* self)
{
    if (!HasGunStance(self)) {
        return;
    }
    TaskKind kind = self->subpack->stance == 1 ? kTaskCombatGunStance1 : kTaskCombatGun;
    AITaskParams_t* params =
        BeginAction(self, aAI_Objective_CreateCoordinateGenericCombat_00441210(self), kScriptedCombatGun);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    params->kind = kind;
    StartCoordinator(self, params);
}

static void StartCombatGunInRadius(cAI_ObjectiveScriptedAction* self)
{
    if (!HasGunStance(self)) {
        return;
    }
    AITaskParams_t* params =
        BeginAction(self, aAI_Objective_CreateCoordinateGenericCombat_00441210(self), kScriptedCombatGunInRadius);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    params->kind = kTaskCombatGun;
    AITaskParams_t_SetNode_004272B0(params, self->node);
    AITaskParams_t_SetDuration_00427C80(params, (int32_t)AT(float, self, 0xE0));
    StartCoordinator(self, params);
}

static void StartMeleeAttackVector(cAI_ObjectiveScriptedAction* self)
{
    if (!HasMeleeStance(self)) {
        return;
    }
    AITaskParams_t* params =
        BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedMeleeAttackVector);
    AITaskParams_t_SetNode_004272B0(params, self->node);
    if (self->hasPosition) {
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)self->position);
    }
    params->kind = kTaskMeleeAttackVector;
    StartCoordinator(self, params);
}

static void StartShootVector(cAI_ObjectiveScriptedAction* self)
{
    if (!HasGunStance(self)) {
        return;
    }
    AITaskParams_t* params =
        BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedShootVector);
    AITaskParams_t_SetNode_004272B0(params, self->node);
    if (self->hasPosition) {
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)self->position);
    }
    params->kind = kTaskShootVector;
    StartCoordinator(self, params);
}

static void StartOrbit(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedOrbit);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    AITaskParams_t_SetDuration_00427C80(params, (int32_t)AT(float, self, 0xE0));
    params->kind = kTaskOrbit;
    StartCoordinator(self, params);
}

static void StartHide(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedHide);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    params->kind = kTaskHide;
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    AITaskParams_t_SetDuration_00427C80(params, (int32_t)cAI_Goal_t_GetDistance_0045EAB0((cAI_Goal_t*)self->goal));
    StartCoordinator(self, params);
}

static void StartCoverSeek(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params =
        BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedCoverSeek);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->targetId);
    AITaskParams_t_SetDuration_00427C80(params, AT(int32_t, self, 0x100));
    params->kind = kTaskCoverSeek;
    StartCoordinator(self, params);
}

static void StartStop(cAI_ObjectiveScriptedAction* self)
{
    AITaskParams_t* params = BeginAction(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kScriptedStop);
    params->kind = kTaskStop;
    StartCoordinator(self, params);
}

// Starts the action the goal asks for, unless one is running: creates the coordinator that fits the goal
// type and gives it its instructions.
// @fn 0x00467A90 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_StartState_00467A90(cAI_ObjectiveScriptedAction* self)
{
    if (self->state != kScriptedNone) {
        return;
    }
    switch ((int32_t)AiGoal_t_GetType_0046BAC0(self->goal)) {
    case kGoalGoto: StartGoto(self); break;
    case kGoalSearch: StartSearch(self); break;
    case kGoalFollow: StartFollow(self); break;
    case kGoalGuard: StartGuard(self); break;
    case kGoalPatrol: StartPatrol(self); break;
    case kGoalCamp: StartCamp(self); break;
    case kGoalCombatMelee: StartCombatMelee(self); break;
    case kGoalCombatGun: StartCombatGun(self); break;
    case kGoalCombatGunInRadius: StartCombatGunInRadius(self); break;
    case kGoalMeleeAttackVector: StartMeleeAttackVector(self); break;
    case kGoalShootVector: StartShootVector(self); break;
    case kGoalOrbit: StartOrbit(self); break;
    case kGoalHide: StartHide(self); break;
    case kGoalCoverSeek: StartCoverSeek(self); break;
    case kGoalStop: StartStop(self); break;
    default: break;
    }
}

// ---- Melee fighting styles ----

static void SetTraitsName(CMeleeTraits* traits, const char* name)
{
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, name);
}

// Fills the table of melee fighting styles, once. The hunter types get their harder versions unless the
// difficulty is 0.
// @fn 0x004731E0 void(ecx)
extern "C" void CMeleeTraits_InitAll_004731E0(void* /*self*/)
{
    if (g_MeleeTraitsReady_006E7B78) {
        return;
    }
    g_MeleeTraitsReady_006E7B78 = 1;

    CMeleeTraits_InitTraining_0046EC70(0);
    CMeleeTraits_InitDefault_0046EFD0(26);
    CMeleeTraits_InitQuickOnly_00472B70(30);
    CMeleeTraits_InitHardOnly_00472C40(31);
    CMeleeTraits_InitTauntOnly_00472D40(29);
    CMeleeTraits_InitCounterOnly_00472DA0(27);
    CMeleeTraits_InitBlockOnly_00472F90(28);
    CMeleeTraits_InitGrappleOnly_004730E0(32);
    CMeleeTraits_InitOffensive_0046F630(13);
    CMeleeTraits_InitOffensive_0046F630(14);
    CMeleeTraits_InitDefensive_0046F990(16);
    CMeleeTraits_InitDefensive_0046F990(17);

    CMeleeTraits_InitInnocent_00470A60(22);
    CMeleeTraits* grappler = &g_MeleeTraits_006E7B80[22];
    CMeleeTraits_SetAttackWeights_0046E980(grappler, 0, 20.0f, 30.0f, 10.0f, 40.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(grappler, 1, 25.0f, 25.0f, 0.0f, 40.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(grappler, 2, 25.0f, 25.0f, 0.0f, 40.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(grappler, 3, 55.0f, 10.0f, 5.0f, 30.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(grappler, 8, 35.0f, 5.0f, 0.0f, 30.0f, 30.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(grappler, 9, 35.0f, 5.0f, 0.0f, 30.0f, 30.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(grappler, 1.0f, 4.5f, 1.5f, 2.5f, 4.0f, 2.0f);
    SetTraitsName(grappler, "grappler");

    CMeleeTraits_InitDefensive_0046F990(23);
    CMeleeTraits_InitDefensive_0046F990(24);
    CMeleeTraits_InitHardest_0046F330(25);

    CMeleeTraits_InitCounterOnly_00472DA0(19);
    CMeleeTraits* counterEasy = &g_MeleeTraits_006E7B80[19];
    SetTraitsName(counterEasy, "counter (easy)");
    counterEasy->chance12C = 100.0f;
    counterEasy->chance130 = 65.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(counterEasy, 80.0f, 0.0f, 0.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterEasy, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterEasy, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterEasy, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(counterEasy, 1.0f, 4.5f, 1.8f, 4.5f, 7.0f, 2.0f);

    CMeleeTraits_InitCounterOnly_00472DA0(20);
    CMeleeTraits* counterMedium = &g_MeleeTraits_006E7B80[20];
    SetTraitsName(counterMedium, "counter (medium)");
    counterMedium->chance12C = 100.0f;
    counterMedium->chance130 = 65.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(counterMedium, 50.0f, 10.0f, 0.0f, 50.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterMedium, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterMedium, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterMedium, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(counterMedium, 1.0f, 4.5f, 1.4f, 3.5f, 7.0f, 2.0f);

    CMeleeTraits_InitCounterOnly_00472DA0(21);
    CMeleeTraits* counterHard = &g_MeleeTraits_006E7B80[21];
    SetTraitsName(counterHard, "counter (hard)");
    counterHard->chance12C = 100.0f;
    counterHard->chance130 = 65.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(counterHard, 40.0f, 10.0f, 30.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterHard, 0, 30.0f, 60.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterHard, 1, 30.0f, 60.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(counterHard, 2, 30.0f, 60.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(counterHard, 0.6f, 4.5f, 0.8f, 2.0f, 4.0f, 1.5f);

    CMeleeTraits_InitDefensive_0046F990(18);
    CMeleeTraits* veryDefensive = &g_MeleeTraits_006E7B80[18];
    SetTraitsName(veryDefensive, "defensive (very)");
    CMeleeTraits_SetAttackWeights_0046E980(veryDefensive, 4, 5.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryDefensive, 5, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryDefensive, 6, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryDefensive, 10, 10.0f, 10.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(veryDefensive, 100.0f, 50.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(veryDefensive, 1.0f, 4.5f, 1.2f, 8.1f, 9.0f, 2.0f);

    CMeleeTraits_InitOffensive_0046F630(15);
    CMeleeTraits* veryOffensive = &g_MeleeTraits_006E7B80[15];
    SetTraitsName(veryOffensive, "offensive (very)");
    veryOffensive->chance12C = 0.0f;
    veryOffensive->chance130 = 0.0f;
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 0, 5.0f, 50.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 1, 5.0f, 60.0f, 20.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 2, 5.0f, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 3, 5.0f, 0.0f, 80.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 4, 50.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 5, 5.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 6, 5.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 7, 50.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 8, 10.0f, 20.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 9, 10.0f, 20.0f, 0.0f, 20.0f, 0.0f, 0.0f);
    // A slip of the original: this row goes to the very defensive style, over the one set above.
    CMeleeTraits_SetAttackWeights_0046E980(veryDefensive, 10, 10.0f, 70.0f, 0.0f, 50.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(veryOffensive, 11, 5.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(veryOffensive, 20.0f, 20.0f, 20.0f, 10.0f, 10.0f);

    if ((int32_t)SaveProfile_t_GetDifficulty_00547CC0() == 0) {
        CMeleeTraits_InitHood_0046FF50(1);
        CMeleeTraits_InitHood_0046FF50(2);
        CMeleeTraits_InitHood_0046FF50(3);
        CMeleeTraits_InitSkin_004702F0(4);
        CMeleeTraits_InitSkin_004702F0(5);
        CMeleeTraits_InitSkin_004702F0(6);
        CMeleeTraits_InitInnocent_00470A60(7);
        CMeleeTraits_InitInnocent_00470A60(8);
        CMeleeTraits_InitInnocent_00470A60(9);
        CMeleeTraits_InitWardog_004706A0(10);
        CMeleeTraits_InitSmiley_00470E40(11);
        CMeleeTraits_InitPiggsy_004711F0(12);
    } else {
        CMeleeTraits_InitHoodHard_00471560(1);
        CMeleeTraits_InitHoodHard_00471560(2);
        CMeleeTraits_InitHoodHard_00471560(3);
        CMeleeTraits_InitSkinHard_00471900(4);
        CMeleeTraits_InitSkinHard_00471900(5);
        CMeleeTraits_InitSkinHard_00471900(6);
        CMeleeTraits_InitInnocentHard_00471CC0(7);
        CMeleeTraits_InitInnocentHard_00471CC0(8);
        CMeleeTraits_InitInnocentHard_00471CC0(9);
        CMeleeTraits_InitWardogHard_00472080(10);
        CMeleeTraits_InitSmileyHard_00472450(11);
        CMeleeTraits_InitPiggsyHard_00472800(12);
    }
}

// ---- Ped acts ----

static CNavTactics* Navigation(CPedAct* act) { return CPedAct_GetPedNavigation_004742D0(act); }

// Virtual functions of the ped's navigation, by vtable offset.
static void Navigation_Stop(CNavigation* navigation)
{
    CallThis<void>(VFUNC(navigation, 0x10), navigation, (const Vec4*)nullptr);  // no direction to turn to
}
static int32_t Navigation_HasArrived(CNavigation* navigation)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation);
}
static int32_t Navigation_IsWithin(CNavigation* navigation, float distance)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x1C), navigation, distance);
}

// Whether the point refers to something usable: a ped, a formation place, or an entity without flag 8.
static bool HasLiveReference(const CNavPoint* point)
{
    switch (point->type) {
    case kNavPointEntity:
        return (((const CEntity*)point->reference)->flags & kEntityFlag8) == 0;
    case kNavPointPed:
    case kNavPointType4:
    case kNavPointFormation:
        return true;
    default:
        return false;
    }
}

// Moves the point to where its ped or formation place is now.
static void FollowReference(CNavPoint* point)
{
    if (point->type == kNavPointPed) {
        CNavPoint_SetPed_0049D140(point, (CAutoPed*)point->reference);
    } else if (point->type == kNavPointFormation) {
        CNavPoint_SetFormationPoint_0049D0D0(point, point->reference);
    }
}

static bool IsTiny(float value)
{
    return __builtin_fabsf(value) <= 1e-05f;
}

// ---- CPedActFindSpace ----

// Where the ped is.
static const Vec3* OwnPosition(CPedActFindSpace* self)
{
    // The original finds the CNavPoint inside the navigation first, and tests that for null.
    const uintptr_t position = (uintptr_t)&Navigation(self)->m_posPos;
    return position != sizeof(void*) ? (const Vec3*)position : nullptr;
}

static CNavPoint* SpaceTarget(CPedActFindSpace* self) { return &AT(CNavPoint, self, 0x20); }
static CNavPoint* SpaceNeighbour(CPedActFindSpace* self) { return &AT(CNavPoint, self, 0x3C); }
static Vec4* SpaceDirection(CPedActFindSpace* self) { return &AT(Vec4, self, 0x58); }

// Set when the navigation stopped the ped because a wall or another ped blocks its next step.
static bool IsHeldUp(CPedActFindSpace* self)
{
    return AT(int32_t, Navigation(self), 0x448) != 0;
}

static void WaitForAWhile(CPedActFindSpace* self)
{
    float duration = RandomFloatInRange_0057DC70(2.5f, 4.0f);
    double end = (double)GetGameTimeSeconds_00414DA0() + duration;
    self->m_state = kFindSpaceWait;
    self->m_waitEnd = (float)end;
}

// Finds the nearest ped within the distance, and the direction away from the peds there.
static int32_t FindNeighbours(CPedActFindSpace* self, float distance, CAutoPed** nearest, PtrList_t* peds)
{
    return CNavTactics_GetSeparationOffset_004A0670(Navigation(self), distance, SpaceDirection(self), nearest, peds);
}

// Whether a ped other than the owner of the ignored collision object is in the way to the target.
static int32_t IsPedInTheWay(CPedActFindSpace* self, void* ignored)
{
    return CPedSpace_IsLineBlockedByPed_004A2C70(Sub_004742F0(self), (const Vec4*)&SpaceTarget(self)->m_pos, ignored);
}

// Walks along the line through the target, positive scale towards it.
static void MoveAlongLine(CPedActFindSpace* self, const Vec4* toTarget, float scale)
{
    Vec4 position;
    VectorScale_00430900(&position, toTarget, scale);
    Vec3_Add_0060D800(&position, OwnPosition(self), &position);
    CNavTactics_MoveToPosition_004A0020(Navigation(self), &position);
    if (IsHeldUp(self)) {
        WaitForAWhile(self);
    } else if (Navigation_HasArrived(Navigation(self))) {
        self->m_state = kFindSpaceStand;
    }
}

// Strafes around the target, away from the other peds.
static void StrafeAway(CPedActFindSpace* self)
{
    if (!CNavTactics_StrafeAround_004A00B0(Navigation(self), SpaceTarget(self), SpaceDirection(self))) {
        self->m_state = kFindSpaceFailed;
        return;
    }
    if (IsHeldUp(self)) {
        Navigation_Stop(Navigation(self));
        WaitForAWhile(self);
    }
}

// The distance to the target is right: gets away from peds close by and out from behind others.
static void MakeRoom(CPedActFindSpace* self)
{
    CNavPoint* target = SpaceTarget(self);
    CNavPoint* neighbour = SpaceNeighbour(self);
    CAutoPed* nearest = nullptr;

    int32_t crowded = FindNeighbours(self, self->field14, &nearest, (PtrList_t*)AT(void*, self, 0x90));
    void* targetCollision = nullptr;
    if (target->type == kNavPointPed) {
        targetCollision = ((CAutoPed*)target->reference)->collisionObject;
    }
    int32_t blocked = IsPedInTheWay(self, targetCollision);

    if (!crowded) {
        if (!blocked || !FindNeighbours(self, 10.0f, &nearest, nullptr)) {
            self->m_state = kFindSpaceStand;
            return;
        }
        StrafeAway(self);
        return;
    }

    // The other one is looking for space itself.
    if (CAutoPed_HasActiveAct_0051E770(nearest, kActFindSpace) && !blocked) {
        self->m_state = kFindSpaceStand;
        return;
    }
    // Out of the way of one ped and in the way of another: gives up.
    if (neighbour->type == kNavPointPed && neighbour->reference != nearest) {
        self->m_state = kFindSpaceFailed;
        Navigation_Stop(Navigation(self));
        return;
    }
    CNavPoint_SetPed_0049D140(neighbour, nearest);
    StrafeAway(self);
}

// Keeps the ped within a range of distances from the target, with no other ped close by or in between.
// @fn 0x00477520 void(ecx)
extern "C" void CPedActFindSpace_Update_00477520(CPedActFindSpace* self)
{
    CNavPoint* target = SpaceTarget(self);
    CNavPoint* neighbour = SpaceNeighbour(self);
    const float& maxDistance = self->field18;
    const float& minDistance = self->field1C;

    const Vec3* ownPosition = OwnPosition(self);
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, &target->m_pos, ownPosition);
    float distance = Vec3_Length_0060DA40(&toTarget);
    if (!(IsTiny(toTarget.x) && IsTiny(toTarget.y) && IsTiny(toTarget.z))) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&toTarget));
        Vec3_Scale_0060D860(&toTarget, &toTarget, scale);
    }

    if (HasLiveReference(target)) {
        FollowReference(target);
    }
    if (HasLiveReference(neighbour)) {
        FollowReference(neighbour);
    }
    CCombat_t_SetTarget_00496090(CPedAct_GetPedMovement_00474300(self), target);
    CPedAct_GetPedMovement_00474300(self)->weaponDrawn = 1;

    float wantedDistance = (float)((double)minDistance + 0.5);
    switch (self->m_state) {
    case kFindSpaceMove:
        if (maxDistance < distance) {
            MoveAlongLine(self, &toTarget, (float)((double)distance - wantedDistance + 0.5));
        } else if (minDistance > distance) {
            MoveAlongLine(self, &toTarget, (float)((double)distance - wantedDistance - 0.5));
        } else {
            MakeRoom(self);
        }
        return;
    case kFindSpaceWait:
    case kFindSpaceStand: {
        if (self->m_state == kFindSpaceWait) {
            float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
            if (now > self->m_waitEnd) {
                self->m_state = kFindSpaceStand;
            }
        }
        CAutoPed* nearest = nullptr;
        if (FindNeighbours(self, self->field14, &nearest, (PtrList_t*)AT(void*, self, 0x90))) {
            self->m_state = kFindSpaceMove;
            break;
        }
    }
        [[fallthrough]];
    case 4:
    case kFindSpaceFailed:
        if (minDistance > distance || maxDistance < distance || IsPedInTheWay(self, nullptr)) {
            self->m_state = kFindSpaceMove;
        }
        break;
    default:
        return;
    }
    Navigation_Stop(Navigation(self));
}

// ---- CPedActGo ----

// Goes on in the act's direction (00476780 CPedActGo_StartTowards).
static void Go_StartTowards(CPedActGo* self, int32_t a2)
{
    CallThis<void>(VFUNC(self, 0x20), self, &self->m_dir, a2);
}

// Direction the ped is moving in, null when it is not.
static const Vec3* MoveDirection(const CNavigation* navigation)
{
    return navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
}

// The point and the act's direction can be compared with the way only when the direction is worked out
// from a usable target.
static bool HasComputedDirection(CPedActGo* self, CNavPoint* target)
{
    return self->m_useComputedDir != 0 && CNavPoint_IsTargetValid_00469BE0(target);
}

// Turns to the wanted direction again when the way does not lead there.
static void CorrectWrongWay(CPedActGo* self, CNavPoint* target)
{
    if (HasComputedDirection(self, target)
        && Vec3_Dot_0060D8E0(&self->m_dir, CNavigation_GetMoveDir_00475620(Navigation(self))) <= 0.0f) {
        Go_StartTowards(self, 1);
    }
}

// Keeps the ped at a distance from the target between two limits by going in the act's direction.
// @fn 0x00478D20 void(ecx)
extern "C" void CPedActGo_Update_00478D20(CPedActGo* self)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x28);
    const float& minDistance = AT(float, self, 0x1C);
    const float& maxDistance = AT(float, self, 0x20);
    float& distance = AT(float, self, 0x24);

    PedCondition_t* condition = CPedAct_GetPedCondition_00474310(self);
    condition->stamina = condition->maxRunTime;

    if (HasLiveReference(target)) {
        if (self->m_useComputedDir) {
            CPedActGo_ComputeDirection_00478C10(self);
        }
        FollowReference(target);
    }

    const Vec3* ownPosition = &Navigation(self)->m_posPos;
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, &target->m_pos, ownPosition);
    float length = Vec3_Length_0060DA40(&toTarget);
    distance = length;
    Vec3_Scale_0060D860(&toTarget, &toTarget, length == 0.0f ? 0.0f : (float)(1.0 / length));

    // Near a limit and moving over it: as if arrived.
    if (MoveDirection(Navigation(self))) {
        if ((minDistance + 1.0 > distance
             && Vec3_Dot_0060D8E0(MoveDirection(Navigation(self)), &toTarget) > 0.0f)
            || (maxDistance - 1.0 < distance
                && Vec3_Dot_0060D8E0(MoveDirection(Navigation(self)), &toTarget) < 0.0f)) {
            self->m_state = kGoArrived;
        }
    }

    switch (self->m_state) {
    case kGoArrived:
        if (minDistance < distance && maxDistance > distance) {
            Go_StartTowards(self, 1);
            return;
        }
        // Outside the limits, but the direction leads back.
        if ((maxDistance < distance && Vec3_Dot_0060D8E0(&self->m_dir, &toTarget) > 0.0f)
            || (minDistance > distance && Vec3_Dot_0060D8E0(&self->m_dir, &toTarget) < 0.0f)) {
            Go_StartTowards(self, 1);
            return;
        }
        Navigation_Stop(Navigation(self));
        return;
    case kGoOnWay:
        if (Navigation_IsWithin(Navigation(self), 4.0f)) {
            Go_StartTowards(self, 1);
            return;
        }
        CorrectWrongWay(self, target);
        return;
    case kGoState2:
        if (Navigation_IsWithin(Navigation(self), 2.0f)) {
            self->m_state = kGoNoWay;
            return;
        }
        if (distance < 5.0f) {
            Go_StartTowards(self, 0);
            return;
        }
        CorrectWrongWay(self, target);
        return;
    case kGoNoWay:
        if (distance < 5.0f) {
            Go_StartTowards(self, 0);
        }
        return;
    case kGoDetour:
        if (Navigation_IsWithin(Navigation(self), 2.0f)) {
            Go_StartTowards(self, 1);
            return;
        }
        if (HasComputedDirection(self, target)) {
            float secondaryDot =
                Vec3_Dot_0060D8E0(&self->m_dir, CNavigation_GetSecondaryDir_00475640(Navigation(self)));
            float moveDot = Vec3_Dot_0060D8E0(&self->m_dir, CNavigation_GetMoveDir_00475620(Navigation(self)));
            if (secondaryDot > 0.94f && moveDot > 0.94f) {
                Go_StartTowards(self, 1);
            }
        }
        return;
    default:
        return;
    }
}
