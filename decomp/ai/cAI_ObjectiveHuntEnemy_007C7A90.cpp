// The hunters' "hunt the enemy" objective, first half: starting and stopping its coordinators
// (kill, search, investigate, boundary, goto, scripted action, follow the leader), its timers,
// and the small tests on members and the enemy that its update functions use.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_CoordinateBoundary.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

// cAI_ObjectiveHuntEnemy::state: which coordinator is running
enum HuntState : int32_t {
    kHuntNone = 0,
    kHuntKillEnemy = 1,
    kHuntSearch = 2,
    kHuntInvestigate = 3,
    kHuntBoundary = 4,
    kHuntWatch = 5,
    kHuntGotoPed = 6,
    kHuntScriptedAction = 7,
    kHuntFollowLeader = 8,
};

enum {
    kMaxMembers = 16,
    kCommandInstructions = 0x16,  // the command type a coordinator is started with
    kTimePresetRandom = -3,       // GetTimeFromNow picks a random delay
};

extern "C" {
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);
// @abi 0x00401000 eax()
int32_t Random_00401000();

// @abi 0x004410F0 eax(ecx)
void* aAI_Objective_CreateCoordinateKillEnemy_004410F0(aAI_Objective* self);
// @abi 0x00441120 eax(ecx)
void* aAI_Objective_CreateCoordinateSearch_00441120(aAI_Objective* self);
// @abi 0x00441150 eax(ecx)
void* aAI_Objective_CreateCoordinateInvestigate_00441150(aAI_Objective* self);
// @abi 0x004411B0 eax(ecx)
void* aAI_Objective_CreateCoordinateBoundary_004411B0(aAI_Objective* self);
// @abi 0x004411E0 eax(ecx)
void* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self);
// @abi 0x0041BE80 void(s0)
void modAI_Delete_0041BE80(void* object);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);

// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x00427AB0 void(ecx,s0)
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427ED0 void(ecx,s0)
void AITaskParams_t_SetSearchType_00427ED0(AITaskParams_t* self, int32_t searchType);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427BA0 void(ecx,s0:b)
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x0045D8D2 void(ecx,s0)
void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);

// @abi 0x007C4850 eax(ecx,s0)
int32_t cAI_CoordinateInvestigate_IsBelowRunThreshold_007C4850(cAI_CoordinateInvestigate* self, word_t awareness);
void cAI_CoordinateInvestigate_SetForceMove_00458FB0(cAI_CoordinateInvestigate* self);
// @abi 0x00458FC0 void(ecx,s0)
void cAI_CoordinateInvestigate_SetAwareness_00458FC0(cAI_CoordinateInvestigate* self, const void* awareness);
word_t cAI_CoordinateInvestigate_IsWalking_00458F60(cAI_CoordinateInvestigate* self);
word_t cAI_CoordinateInvestigate_IsRunning_00458F50(cAI_CoordinateInvestigate* self);
word_t cAI_CoordinateInvestigate_GetValue33C_00458F70(cAI_CoordinateInvestigate* self);
word_t cAI_CoordinateInvestigate_GetHasHeard_00458F80(cAI_CoordinateInvestigate* self);
// @abi 0x00434E30 eax(ecx,s0)
int32_t cAI_CoordinateInvestigate_GetTargetPosition_00434E30(cAI_CoordinateInvestigate* self, const Vec4** position);

word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x004409F0 eax(ecx)
int32_t aAI_Coordinator_FindEntityInState2_004409F0(aAI_Coordinator* self);
// @abi 0x00440F30 eax(ecx)
int32_t aAI_Objective_GetFirstEntityId_00440F30(aAI_Objective* self);
word_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t slot);
// @abi 0x007BC2F0 void(ecx,s0,s1,s2)
void aAI_Objective_SendMessageTo_007BC2F0(aAI_Objective* self, int32_t memberId, int32_t priority, int32_t message);
// @abi 0x007BC100 void(ecx)
void aAI_Objective_ResetBase_007BC100(aAI_Objective* self);
// @abi 0x00441410 void(ecx)
void aAI_Objective_ReleaseBusySlots_00441410(aAI_Objective* self);
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
// @abi 0x00440DB0 al(ecx,s0)
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t id);
// @abi 0x00440D40 void(ecx)
void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x0043E000 void(ecx,s0,s1)
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);

// @abi 0x007B4F10 void(ecx,s0)
void cAI_Manager_t_RemoveRequestsByOwner_007B4F10(void* self, int32_t ownerId);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
// @abi 0x007B57D0 void(ecx,s0,s1)
void cAI_LeaderMemoryManager_t_DecrementMemoryUsers_007B57D0(void* self, word_t leaderId, word_t targetId);
// @abi 0x00421210 void(ecx,s0,s1)
void AIEntity_t_ClearAreaAlarms_00421210(AIEntity_t* self, int32_t subpackId, int32_t enemyId);
// @abi 0x00419B70 eax(s0)
Vec4* Graph_FindNearestNode_00419B70(const Vec4* position);

// @abi 0x00466FE0 void(ecx)
void cAI_ObjectiveScriptedAction_ClearController_00466FE0(void* self);
void cAI_ObjectiveHuntEnemy_ResetInvestigateState_00462F80(cAI_ObjectiveHuntEnemy* self);
void cAI_ObjectiveHuntEnemy_ClearNoMemberTimer_00463DD0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7990 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_ConsumeInvestigateTimer_007C7990(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7A30 void(ecx)
void cAI_ObjectiveHuntEnemy_StartReinvestigateTimer_007C7A30(cAI_ObjectiveHuntEnemy* self);

extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
}

// Moment `seconds` from now (negative: a preset), in the game clock's milliseconds.
static int32_t TimeFromNow(int32_t seconds)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t time = cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return time;
}

static word_t EnemyId(cAI_ObjectiveHuntEnemy* self)
{
    return cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
}

// Makes `controller` the running coordinator and creates the instructions to start it with.
static AITaskParams_t* SetController(cAI_ObjectiveHuntEnemy* self, void* controller, HuntState state)
{
    self->controller = controller;
    self->state = state;
    return (AITaskParams_t*)CreateCommand_0046D670(kCommandInstructions);
}

static void StartController(cAI_ObjectiveHuntEnemy* self, AITaskParams_t* params)
{
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, params, self);
}

// True while the wait after the last investigation is still running (the opposite of the name).
// Clears it when it is over.
// @fn 0x007C7A90 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_IsReinvestigateAllowed_007C7A90(cAI_ObjectiveHuntEnemy* self)
{
    if (self->reinvestigateTime == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(self->reinvestigateTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 1;
    }
    self->reinvestigateTime = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 0;
}

// Asks a temporary Investigate coordinator whether this awareness is too low to run there.
// @fn 0x00463080 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveHuntEnemy_TestInvestigateNode_00463080(cAI_ObjectiveHuntEnemy* self, word_t awareness)
{
    void* coordinator = aAI_Objective_CreateCoordinateInvestigate_00441150(self);
    int32_t belowThreshold =
        cAI_CoordinateInvestigate_IsBelowRunThreshold_007C4850((cAI_CoordinateInvestigate*)coordinator, awareness);
    CallThis<void>(VFUNC(coordinator, 0x1C), coordinator);
    modAI_Delete_0041BE80(coordinator);
    return belowThreshold;
}

// Reads and clears the "done" flag of the Investigate coordinator; 0 in any other state.
// @fn 0x00463210 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_ConsumeInvestigateDone_00463210(cAI_ObjectiveHuntEnemy* self)
{
    if (self->state != kHuntInvestigate) {
        return 0;
    }
    int32_t done = AT(int32_t, self->controller, 0x380);
    AT(int32_t, self->controller, 0x380) = 0;
    return done;
}

// Drops the investigator's pending requests to the AI manager.
// @fn 0x004CD920 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(cAI_ObjectiveHuntEnemy* self)
{
    if (self->count == 0 || self->investigatorId == 0) {
        return;
    }
    AIEntity_t* investigator = g_AiEntities_006E5B74[self->investigatorId];
    if (investigator && AT(uint8_t, investigator, 0x22C) != 0) {
        cAI_Manager_t_RemoveRequestsByOwner_007B4F10(g_AiManager_006E5F78, self->investigatorId);
        AT(uint8_t, investigator, 0x22C) = 0;
    }
}

// Forgets all transition criteria without freeing them.
// @fn 0x00463270 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ClearTransitionTable_00463270(cAI_ObjectiveHuntEnemy* self)
{
    for (int i = 0; i < 81; i++) {
        self->transitions[i] = nullptr;
    }
}

// Frees the criteria of all 9 x 9 state transitions.
// @fn 0x004632B0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_FreeTransitionTable_004632B0(cAI_ObjectiveHuntEnemy* self)
{
    for (int from = 0; from < 9; from++) {
        for (int to = 0; to < 9; to++) {
            AIContactInfo_t* criteria = (AIContactInfo_t*)self->transitions[from * 9 + to];
            if (criteria) {
                AIContactInfo_t_ClearValid_00427130(criteria);
                DeleteAIContactInfo_004AF830(criteria);
            }
        }
    }
    cAI_ObjectiveHuntEnemy_ClearTransitionTable_00463270(self);
}

// Shuts the running coordinator down and deletes it.
// @fn 0x00463320 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_DestroyController_00463320(cAI_ObjectiveHuntEnemy* self)
{
    if (!self->controller) {
        return;
    }
    CallThis<void>(VFUNC(self->controller, 0x1C), self->controller);
    if (self->state >= kHuntKillEnemy && self->state <= kHuntFollowLeader) {
        modAI_Delete_0041BE80(self->controller);
    }
    cAI_ObjectiveScriptedAction_ClearController_00466FE0(self);
}

// Starts searching for the enemy from the node of `contact`.
// @fn 0x00463480 void(ecx,s0,s1,s2)
extern "C" void cAI_ObjectiveHuntEnemy_StartSearch_00463480(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact,
                                                            int32_t searchType, int32_t reversePath)
{
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateSearch_00441120(self), kHuntSearch);
    AITaskParams_t_SetSubjectId_00427AB0(params, (int32_t)EnemyId(self));
    AITaskParams_t_SetNode_004272B0(params, AT(void*, contact, 0xC));
    AITaskParams_t_SetSearchType_00427ED0(params, searchType);
    AITaskParams_t_SetReversePath_004275E0(params, reversePath);
    StartController(self, params);
}

// Starts investigating, optionally with a known awareness of the enemy.
// @fn 0x004634F0 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveHuntEnemy_StartInvestigate_004634F0(cAI_ObjectiveHuntEnemy* self, const void* awareness,
                                                                 int32_t setFlag388)
{
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateInvestigate_00441150(self), kHuntInvestigate);
    AITaskParams_t_SetSubjectId_00427AB0(params, (int32_t)EnemyId(self));
    AITaskParams_t_SetReversePath_004275E0(params, cAI_ObjectiveHuntEnemy_ConsumeInvestigateTimer_007C7990(self));
    StartController(self, params);
    if (AT(int32_t, self, 0x24C) != 0) {
        cAI_CoordinateInvestigate_SetForceMove_00458FB0((cAI_CoordinateInvestigate*)self->controller);
    }
    if (awareness) {
        cAI_CoordinateInvestigate_SetAwareness_00458FC0((cAI_CoordinateInvestigate*)self->controller, awareness);
    }
    if (setFlag388 != 0) {
        AT(int32_t, self->controller, 0x388) = 1;
    }
    AT(int32_t, self, 0x24C) = 0;
}

// Starts holding the boundary the enemy is behind. The argument is not used.
// @fn 0x00463590 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_StartBoundary_00463590(cAI_ObjectiveHuntEnemy* self, word_t /*unused*/)
{
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateBoundary_004411B0(self), kHuntBoundary);
    AITaskParams_t_SetSubjectId_00427AB0(params, (int32_t)EnemyId(self));
    StartController(self, params);
    ((cAI_CoordinateBoundary*)self->controller)->distance = self->boundaryDistance;
}

// Starts the generic action coordinator for a scripted action.
// @fn 0x00463780 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartGenericAction_00463780(cAI_ObjectiveHuntEnemy* self)
{
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kHuntScriptedAction);
    params->kind = 0;
    AITaskParams_t_SetStopMode_0045D8D2(params, 2);
    StartController(self, params);
}

// The member to give up first: while searching, one the coordinator names; otherwise the first.
// @fn 0x00463890 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_GetFirstRemovableMember_00463890(cAI_ObjectiveHuntEnemy* self)
{
    if (self->controller && self->state == kHuntSearch) {
        int32_t memberId = aAI_Coordinator_FindEntityInState2_004409F0((aAI_Coordinator*)self->controller);
        if (memberId != 0) {
            return memberId;
        }
    }
    return aAI_Objective_GetFirstEntityId_00440F30(self);
}

// While investigating: picks the first member in slot state 0 as the investigator. 0 if none.
// @fn 0x004638D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_FindUnassignedMember_004638D0(cAI_ObjectiveHuntEnemy* self)
{
    if (self->state != kHuntInvestigate) {
        return 0;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers && seen != self->count; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        seen++;
        if (aAI_Objective_GetSlotState_00441090(self, slot) == 0) {
            self->investigatorId = memberId;
            return memberId;
        }
    }
    return 0;
}

// True if the enemy holds a gun and has body flag 0x800000 set.
// @fn 0x00463940 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_IsEnemyVisibleAndAlert_00463940(cAI_ObjectiveHuntEnemy* self)
{
    word_t enemyId = EnemyId(self);
    if (enemyId == 0) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy || !AIEntity_t_IsHoldingGun_00420570(enemy)) {
        return 0;
    }
    CPedPerception_t* perception = (CPedPerception_t*)g_AiPeds_006E5A70[enemyId]->perception;
    return (perception->bodyFlags & 0x800000) != 0;
}

// A member has seen the enemy well enough: it calls out and makes the "spotted" sound.
// @fn 0x007C7D10 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact)
{
    if (!contact) {
        return;
    }
    int32_t memberId = AT(int32_t, contact, 0x18);
    if (memberId == 0 || aAI_EntityIDArray_FindSlot_00440DB0(self, memberId) == kMaxMembers) {
        return;
    }
    if (contact->sightLevel == 9 || contact->sightLevel < 3) {
        return;
    }
    aAI_Objective_SendMessageTo_007BC2F0(self, memberId, 8, 9);
    CAutoPed* ped = g_AiPeds_006E5A70[memberId];
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 0xC, ped, (int32_t)EnemyId(self));
}

// Lets a member say the "there he is" line while the kill coordinator is chasing.
// @fn 0x004639F0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_SaySpottedLine_004639F0(cAI_ObjectiveHuntEnemy* self, int32_t memberId)
{
    if (self->state != kHuntKillEnemy) {
        return;
    }
    if (CallThis<int32_t>(VFUNC(self->controller, 0x2C), self->controller) == 3 && g_AiEntities_006E5B74[memberId]) {
        aAI_Controller_Speak_007B91B0(self, memberId, 0x22, 0xD);
    }
}

// 1 if the enemy is incapacitated, else (or without an enemy) 3.
// @fn 0x007C7E10 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_GetEnemyThreatPriority_007C7E10(cAI_ObjectiveHuntEnemy* self)
{
    word_t enemyId = EnemyId(self);
    if (enemyId == 0) {
        return 3;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return 3;
    }
    return enemy->isIncapacitated == 0 ? 3 : 1;
}

// @fn 0x007C7F20 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutA_007C7F20(cAI_ObjectiveHuntEnemy* self)
{
    self->boundaryTimeA = TimeFromNow(self->followLeader != 0 ? 4 : 15);
}

// @fn 0x007C7FA0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutB_007C7FA0(cAI_ObjectiveHuntEnemy* self)
{
    self->boundaryTimeB = TimeFromNow(self->followLeader != 0 ? 4 : 6);
}

// @fn 0x007C8010 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutC_007C8010(cAI_ObjectiveHuntEnemy* self)
{
    self->boundaryTimeC = TimeFromNow(self->followLeader != 0 ? 4 : 15);
}

// @fn 0x007C8090 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartGiveUpTimer_007C8090(cAI_ObjectiveHuntEnemy* self)
{
    self->giveUpTime = TimeFromNow(kTimePresetRandom);
}

// True once when time B is over, provided time C is over or not set.
// @fn 0x0043FA90 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_ConsumeBoundaryTimeout_0043FA90(cAI_ObjectiveHuntEnemy* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if ((self->boundaryTimeC == 0 || cGEN_Timer_t_HasPassed_00569AB0(self->boundaryTimeC))
        && self->boundaryTimeB != 0 && cGEN_Timer_t_HasPassed_00569AB0(self->boundaryTimeB)) {
        self->boundaryTimeB = 0;
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 1;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 0;
}

// True once when the give-up time is over.
// @fn 0x007C80F0 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_ConsumeGiveUpTimer_007C80F0(cAI_ObjectiveHuntEnemy* self)
{
    if (self->giveUpTime == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(self->giveUpTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    self->giveUpTime = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x007C8180 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartNoMemberTimerLong_007C8180(cAI_ObjectiveHuntEnemy* self)
{
    self->noMemberTime = TimeFromNow(10);
}

// @fn 0x007C81E0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartNoMemberTimerShort_007C81E0(cAI_ObjectiveHuntEnemy* self)
{
    self->noMemberTime = TimeFromNow(1);
}

// True once when the time without members is over.
// @fn 0x007C8240 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(cAI_ObjectiveHuntEnemy* self)
{
    if (self->noMemberTime == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(self->noMemberTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    cAI_ObjectiveHuntEnemy_ClearNoMemberTimer_00463DD0(self);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Tells the investigator (or else the first member that exists) that it can see the enemy.
// @fn 0x004AA4A0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_NotifyInvestigatorTargetSeen_004AA4A0(cAI_ObjectiveHuntEnemy* self)
{
    AIEntity_t* member = nullptr;
    if (self->investigatorId != 0) {
        member = g_AiEntities_006E5B74[self->investigatorId];
    }
    if (!member) {
        uint8_t missing = 0;
        for (uint8_t slot = 0; slot < kMaxMembers && !member; slot++) {
            int32_t memberId = self->ids[slot];
            if (memberId == 0) {
                continue;
            }
            member = g_AiEntities_006E5B74[memberId];
            if (!member && ++missing == self->count) {
                return;
            }
        }
        if (!member) {
            return;
        }
    }
    AIEntity_t_SetEnemyVisible_0043E000(member, (int32_t)EnemyId(self), 1);
}

// Gives up the enemy and frees everything the objective owns.
// @fn 0x007C8590 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_Shutdown_007C8590(cAI_ObjectiveHuntEnemy* self)
{
    if (self->boundaryAlarm != 0) {
        self->boundaryAlarm = 0;
        // The field called pack holds the leader's entity.
        AIEntity_t* leader = (AIEntity_t*)self->pack;
        word_t leaderId = (word_t)leader->id;
        word_t enemyId = EnemyId(self);
        cAI_LeaderMemoryManager_t_DecrementMemoryUsers_007B57D0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
        self->previousBoundaryState = 0;
        self->boundaryState = 0;
        AIEntity_t_ClearAreaAlarms_00421210(leader, self->subpack->combatType, (int32_t)enemyId);
    }
    aAI_EntityIDArray_FreeArray_00440D40(self);
    cAI_ObjectiveHuntEnemy_DestroyController_00463320(self);
    cAI_ObjectiveHuntEnemy_FreeTransitionTable_004632B0(self);
    self->initialised = 0;
}

// Sets every field to its default, unless the objective is already initialised.
// @fn 0x00464140 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ResetFields_00464140(cAI_ObjectiveHuntEnemy* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_Objective_ResetBase_007BC100(self);
    self->enemyAreaId = 0xFF;
    self->previousBoundaryState = 0;
    self->boundaryState = 0;
    self->boundaryAlarm = 0;
    self->boundaryMaxMembers = 6;
    self->boundaryTimeA = 0;
    self->boundaryTimeB = 0;
    self->boundaryTimeC = 0;
    self->giveUpTime = 0;
    self->ignoreBoundary = 0;
    self->investigateTime = 0;
    self->investigatorId = 0;
    cAI_ObjectiveHuntEnemy_ResetInvestigateState_00462F80(self);
    AT(int32_t, self, 0x258) = 0;
    self->nextBoundaryFrame = 0;
    self->noMemberTime = 0;
    uint32_t random = (uint32_t)Random_00401000();
    self->boundaryDistance = -1.0f;
    self->watchEntityId = 0;
    self->gotoEntityId = 0;
    AT(int32_t, self, 0x270) = 0;
    self->gotoNode = nullptr;
    self->scriptedActionArg = 0;
    self->scriptedActionActive = 0;
    AT(int32_t, self, 0x288) = 0;
    self->followLeader = 0;
    self->followMode = 2;
    self->saySpottedPending = 0;
    self->abortPending = 0;
    self->staggerIndex = (int32_t)(random % 199);
}

// Lets every member in slot state 0 say the "there he is" line.
// @fn 0x007C8680 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_SaySpottedLineAllMembers_007C8680(cAI_ObjectiveHuntEnemy* self)
{
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers && seen != self->count; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        seen++;
        if (aAI_Objective_GetSlotState_00441090(self, slot) == 0) {
            cAI_ObjectiveHuntEnemy_SaySpottedLine_004639F0(self, memberId);
        }
    }
}

// Starts attacking the enemy.
// @fn 0x00463400 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(cAI_ObjectiveHuntEnemy* self, int32_t reversePath,
                                                               int32_t areaId)
{
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateKillEnemy_004410F0(self), kHuntKillEnemy);
    AITaskParams_t_SetSubjectId_00427AB0(params, (int32_t)EnemyId(self));
    AITaskParams_t_SetDuration_00427C80(params, self->maxMembers);
    AITaskParams_t_SetReversePath_004275E0(params, reversePath);
    AITaskParams_t_SetAreaId_00427BA0(params, (uint8_t)areaId);
    StartController(self, params);
    ((aAI_Coordinator*)self->controller)->restrictToAreas = self->ignoreBoundary;
}

// Starts a search unless the search type is 10, and sets how many members may take part:
// at least 3 with a reversed path, at least 1 when `keepMembers` is set, otherwise no limit.
// @fn 0x007C8720 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(cAI_ObjectiveHuntEnemy* self,
                                                                  AIContactInfo_t* contact, int32_t searchType,
                                                                  int32_t reversePath, int32_t keepMembers)
{
    if (searchType == 10) {
        return 0;
    }
    cAI_ObjectiveHuntEnemy_StartSearch_00463480(self, contact, searchType, reversePath);
    if (reversePath != 0) {
        self->searchMaxMembers = self->count < 3 ? 3 : self->count;
    } else if (keepMembers != 0) {
        self->searchMaxMembers = self->count < 1 ? 1 : self->count;
    } else {
        self->searchMaxMembers = 0x7F;
    }
    return 1;
}

// Starts holding the boundary with the current members and starts its three times.
// @fn 0x0045DCC0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(cAI_ObjectiveHuntEnemy* self, word_t a1)
{
    cAI_ObjectiveHuntEnemy_StartBoundary_00463590(self, a1);
    self->boundaryMaxMembers = self->count;
    cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutA_007C7F20(self);
    cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutB_007C7FA0(self);
    cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutC_007C8010(self);
}

// @fn 0x0044B510 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StopWatchState_0044B510(cAI_ObjectiveHuntEnemy* self)
{
    aAI_Objective_ReleaseBusySlots_00441410(self);
    cAI_ObjectiveHuntEnemy_DestroyController_00463320(self);
    self->watchEntityId = 0;
}

// Sends the members to the graph node nearest to a ped.
// @fn 0x004636C0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_StartGotoPed_004636C0(cAI_ObjectiveHuntEnemy* self, CAutoPed* ped)
{
    // The clump's frame holds the ped's world matrix; its translation is at 70.
    word_t positionAddress = AT(word_t, ped->clump, 0) + 0x70;
    if (positionAddress == 0) {
        return;
    }
    const Vec4* position = (const Vec4*)positionAddress;
    Vec4* node = Graph_FindNearestNode_00419B70(position);
    if (!node) {
        return;
    }
    self->gotoNode = node;
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kHuntGotoPed);
    AITaskParams_t_SetNode_004272B0(params, node);
    AITaskParams_t_SetPosition_00427460(params, position);
    AITaskParams_t_SetMoveSpeedKind_00427720(params, 0);
    params->kind = 0x10;
    AITaskParams_t_SetRadius_00427DB0(params, 1.5f);
    StartController(self, params);
    AT(int32_t, self->controller, 0x320) = 1;
    AT(int32_t, self, 0x24C) = 0;
}

// @fn 0x004AF260 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StopGotoPedState_004AF260(cAI_ObjectiveHuntEnemy* self)
{
    aAI_Objective_ReleaseBusySlots_00441410(self);
    cAI_ObjectiveHuntEnemy_DestroyController_00463320(self);
    self->gotoEntityId = 0;
}

// @fn 0x007C87C0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_StartScriptedAction_007C87C0(cAI_ObjectiveHuntEnemy* self, int32_t actionArg)
{
    self->scriptedActionArg = actionArg;
    self->scriptedActionActive = 1;
    AT(int32_t, self, 0x288) = 0;
    cAI_ObjectiveHuntEnemy_StartGenericAction_00463780(self);
}

// Starts a scripted action with a copy of the criteria record that goes with it.
// @fn 0x007C8813 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_StartActionWithCriteria_007C8813(cAI_ObjectiveHuntEnemy* self,
                                                                        const int32_t* criteria)
{
    self->scriptedActionActive = 0;
    AT(int32_t, self, 0x288) = 0;
    for (int i = 0; i < 8; i++) {
        self->scriptedCriteria[i] = criteria[i];
    }
    cAI_ObjectiveHuntEnemy_StartGenericAction_00463780(self);
}

// Starts following the leader if the objective is set to, unless it is already doing so.
// @fn 0x00464550 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(cAI_ObjectiveHuntEnemy* self)
{
    if (self->followLeader == 0) {
        return;
    }
    if (self->controller && self->state == kHuntFollowLeader) {
        return;
    }
    AITaskParams_t* params =
        SetController(self, aAI_Objective_CreateCoordinateGenericAction_004411E0(self), kHuntFollowLeader);
    AITaskParams_t_SetSubjectId_00427AB0(params, (int32_t)EnemyId(self));
    AITaskParams_t_SetMoveSpeedKind_00427720(params, self->followMode);
    params->kind = 4;
    StartController(self, params);
    AT(int32_t, self, 0x24C) = 0;
}

// Copies what the Investigate coordinator found out before it is stopped.
// @fn 0x00464560 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_CaptureInvestigateResult_00464560(cAI_ObjectiveHuntEnemy* self)
{
    cAI_ObjectiveHuntEnemy_ResetInvestigateState_00462F80(self);
    cAI_CoordinateInvestigate* investigate = (cAI_CoordinateInvestigate*)self->controller;
    if (cAI_CoordinateInvestigate_IsWalking_00458F60(investigate)) {
        self->investigateReached = 1;
    }
    if (cAI_CoordinateInvestigate_IsRunning_00458F50(investigate)) {
        self->investigateFound = 1;
    }
    if (cAI_CoordinateInvestigate_GetValue33C_00458F70(investigate)) {
        AT(int32_t, self, 0x250) = 1;
    }
    AT(int32_t, self, 0x254) = (int32_t)cAI_CoordinateInvestigate_GetHasHeard_00458F80(investigate);
    const Vec4* position = nullptr;
    if (cAI_CoordinateInvestigate_GetTargetPosition_00434E30(investigate, &position)) {
        AT(int32_t, self, 0x22C) = 1;
        self->lastInvestigatedPos[0] = position->x;
        self->lastInvestigatedPos[1] = position->y;
        self->lastInvestigatedPos[2] = position->z;
        self->lastInvestigatedPos[3] = position->w;
        cAI_ObjectiveHuntEnemy_StartReinvestigateTimer_007C7A30(self);
    }
}
