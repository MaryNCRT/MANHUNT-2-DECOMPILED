// Two pack coordinators: cAI_CoordinateKillEnemy (state changes, the timer that keeps reporting a
// lost enemy, awareness thresholds, the lead entity) and cAI_CoordinateSearch (its node list,
// member delays, search time-out).
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_CoordinateSearch.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_SearchDetails_t.h"
#include "mh2/classes/cAI_SearchNode_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_MEMBERS = 16,
    SLOT_NOT_FOUND = 16,  // aAI_EntityIDArray_FindSlot: no such member

    // cAI_CoordinateKillEnemy::state
    KILL_BLIND_COMBAT = 0,
    KILL_COMBAT = 1,
    KILL_ORBIT = 2,
    KILL_CHASE = 3,
    KILL_GOTO_GUNFIRE = 4,
    KILL_FOLLOW_THROUGH = 5,
    KILL_NUM_STATES = 6,

    // Controller kinds, kept beside the controller in the coordinator's list
    CONTROLLER_COMBAT_BLIND = 3,
    CONTROLLER_GOTO = 9,
    CONTROLLER_FOLLOW_THROUGH = 0x0F,
    CONTROLLER_GOTO_GUNFIRE = 0x19,

    COMMAND_COORDINATOR = 0x15,

    AWARENESS_BLIND_COMBAT = 4,  // cAI_Awareness_t::flags

    MEMBER_STATE_2 = 2,  // the slot state that does not count as active

    SEARCH_MAX_DELAY_MS = 3000,
    SEARCH_MAX_AREAS = 16,
};

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern float g_SidestepMaxDistanceSq_00688330;
extern float g_SidestepMinDistanceSq_00688334;
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_CoordinateKillEnemy_0063DAC8[];
extern uint8_t vt_cAI_CoordinateSearch_0063DB14[];

int32_t Random_00401000();
word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, uint32_t count, void* constructor);
void* ListItem_t_ListItem_t_0057A1D0(void* self);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

void* CreateCommand_0046D670(word_t type);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);

uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
void aAI_EntityIDArray_Allocate16_00440FF0(aAI_EntityIDArray* self);

void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self);
void aAI_Coordinator_ResetAllSlots_00440B00(aAI_Coordinator* self);
void aAI_Coordinator_ClearControllerList_007BC000(aAI_Coordinator* self);
void aAI_Coordinator_DeleteAllControllers_0045BC20(aAI_Coordinator* self);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t kind);
aAI_Controller* aAI_Coordinator_CreateControllerCombatBlind_00440190(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerGotoGunfire_00440130(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerFollowThrough_00440280(aAI_Coordinator* self);
word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
word_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
void aAI_Coordinator_SendMessageTo_0040F040(aAI_Coordinator* self, int32_t entityId, int32_t priority, int32_t message);
void aAI_Coordinator_SetObjectiveDirty_004406E0(aAI_Coordinator* self);
word_t aAI_Objective_GetSubpackCombatType_00440FD0(aAI_Objective* self);
void aAI_Controller_SetAlertOnAdd_0043B510(aAI_Controller* self, word_t alert);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t type);

int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t state);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* contact);
int32_t cAI_LeaderMemoryManager_t_GetEnemyMemoryE4_007B5630(void* self, int32_t leaderId, int32_t enemyId, int32_t* outEntityId);
void cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(void* self, int32_t leaderId, int32_t enemyId);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
cAI_SearchDetails_t* cAI_Manager_t_GetSearchDetails_0042FB80(void* self, int32_t index);
uint8_t cAI_Manager_t_GetSubpackAreas_0042E0A0(void* self, word_t subpack, uint8_t* outAreas);
EnvironmentalExecution* EnvironmentalExecution_FindByNavNode_00537130(void* navNode);
int32_t cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(int32_t required, int32_t level);

void cAI_CoordinateKillEnemy_ResetData_0045B060(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_ClearThresholds_0045B4B0(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_CreateThresholds_007C5800(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_StateToThresholdIndex_0045B610(int32_t state);
void cAI_CoordinateKillEnemy_SetThreshold_0045B590(cAI_CoordinateKillEnemy* self, word_t from, word_t to, word_t threshold);
void cAI_CoordinateKillEnemy_ReportEnemyPosition_007C5540(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_SetLeadEntity_007C53E0(cAI_CoordinateKillEnemy* self, int32_t entityId);
void cAI_CoordinateKillEnemy_ClearLeadEntity_007C54C0(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_SendChaseTarget_0045B450(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_StartCombat_0045BFD0(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_RemoveOrbitController_0042AE60(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_IsEnemyUsingGun_007C5370(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_IsAnyPackMemberNear_0045C200(cAI_CoordinateKillEnemy* self);

void cAI_CoordinateSearch_ClearNodes_0045DA80(cAI_CoordinateSearch* self);
void ZeroSixWords_00434D7C(uint8_t* words);
void cAI_UniqueIdManager_t_Shutdown_00435190(void* self);
void DeleteAISearchSpot_00449E80(AiSearchSpot_t* spot);
GraphNode_t* AiSearchSpot_t_GetNode_00414E20(AiSearchSpot_t* self);
uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self);
int32_t SearchQueue_t_Pop_004592D0(SearchQueue_t* self, AiSearchSpot_t** outSpot);
void AiRoutines_t_AddUnvisitedAreaNode_0045F2E0(AiRoutines_t* self, word_t node);
word_t AiRoutines_t_RemoveVisitedAreaNode_0045F3C0(AiRoutines_t* self, uint32_t index);
}
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x0057A1D0 eax(ecx)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00427AB0 void(ecx,s0)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x00440FF0 void(ecx)
// @abi 0x0043FCE0 void(ecx)
// @abi 0x00440B00 void(ecx)
// @abi 0x007BC000 void(ecx)
// @abi 0x0045BC20 void(ecx)
// @abi 0x007BC040 void(ecx,s0,s1)
// @abi 0x00440190 eax(ecx)
// @abi 0x00440100 eax(ecx)
// @abi 0x00440130 eax(ecx)
// @abi 0x00440280 eax(ecx)
// @abi 0x0040F040 void(ecx,s0,s1,s2)
// @abi 0x004406E0 void(ecx)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x004204F0 eax(ecx)
// @abi 0x00420570 eax(ecx)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x004AF830 void(s0)
// @abi 0x007B5630 eax(ecx,s0,s1,s2)
// @abi 0x00469270 void(ecx,s0,s1)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x0042FB80 eax(ecx,s0)
// @abi 0x0042E0A0 al(ecx,s0,s1)
// @abi 0x00537130 eax(s0)
// @abi 0x00459320 eax(s0,s1)
// @abi 0x0045B060 void(ecx)
// @abi 0x007C5800 void(ecx)
// @abi 0x0045B610 eax(s0)
// @abi 0x007C5540 void(ecx)
// @abi 0x007C53E0 void(ecx,s0)
// @abi 0x007C54C0 void(ecx)
// @abi 0x0045B450 void(ecx)
// @abi 0x0045BFD0 void(ecx)
// @abi 0x007C5130 void(ecx)
// @abi 0x0042AE60 void(ecx)
// @abi 0x00468CA0 void(ecx)
// @abi 0x007C5370 eax(ecx)
// @abi 0x0045C200 eax(ecx)
// @abi 0x00435190 void(ecx)
// @abi 0x00449E80 void(s0)
// @abi 0x00414E20 eax(ecx)
// @abi 0x004592D0 eax(ecx,s0)
// @abi 0x0045F3C0 eax(ecx,s0)

// The 6 x 6 awareness thresholds, indexed [from * 6 + to].
static cAI_Awareness_t** Thresholds(cAI_CoordinateKillEnemy* self)
{
    return &AT(cAI_Awareness_t*, self, 0x2F0);
}

// The entity id in the pack at +10, by which the leader memory is looked up.
static int32_t LeaderId(const cAI_CoordinateKillEnemy* self)
{
    return AT(int32_t, self->pack, 0x10);
}

static cAI_SearchNode_t* Nodes(cAI_CoordinateSearch* self)
{
    return (cAI_SearchNode_t*)self->nodes;
}

// Virtual 2C of a controller: carry out a command from its coordinator.
static void GiveCommand(aAI_Controller* controller, AITaskParams_t* command, aAI_Coordinator* sender)
{
    CallThis<void>(VFUNC(controller, 0x2C), controller, command, sender);
}

// ---- cAI_CoordinateKillEnemy ----

// Starts the time, 2 or 3 seconds, for which a lost enemy's position is still reported.
// @fn 0x0045BD40 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_StartLostTimer_0045BD40(cAI_CoordinateKillEnemy* self)
{
    int32_t seconds = self->longLostTimer != 0 ? 3 : 2;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->lostTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// While the lost timer runs, reports the enemy's position to the leader and returns 1.
// @fn 0x007C5630 eax(ecx)
extern "C" int32_t cAI_CoordinateKillEnemy_UpdateLostTimer_007C5630(cAI_CoordinateKillEnemy* self)
{
    if (self->lostTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->lostTimer) == 0) {
        cAI_CoordinateKillEnemy_ReportEnemyPosition_007C5540(self);
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 1;
    }
    self->lostTimer = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 0;
}

// Frees the member list, the controllers and the thresholds.
// @fn 0x0045BEB0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_Shutdown_0045BEB0(cAI_CoordinateKillEnemy* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    aAI_Coordinator_DeleteAllControllers_0045BC20(self);
    self->initialised = 0;

    cAI_Awareness_t** thresholds = Thresholds(self);
    for (int32_t i = 0; i < KILL_NUM_STATES * KILL_NUM_STATES; i++) {
        AIContactInfo_t* threshold = (AIContactInfo_t*)thresholds[i];
        if (threshold != nullptr) {
            AIContactInfo_t_ClearValid_00427130(threshold);
            DeleteAIContactInfo_004AF830(threshold);
        }
    }
    cAI_CoordinateKillEnemy_ClearThresholds_0045B4B0(self);
}

// Sets the awareness needed to go from one state to another.
// @fn 0x007C56F0 void(ecx,s0,s1,s2)
extern "C" void cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(cAI_CoordinateKillEnemy* self, int32_t fromState,
                                                                       int32_t toState, cAI_Awareness_t* threshold)
{
    int32_t to = cAI_CoordinateKillEnemy_StateToThresholdIndex_0045B610(toState);
    int32_t from = cAI_CoordinateKillEnemy_StateToThresholdIndex_0045B610(fromState);
    cAI_CoordinateKillEnemy_SetThreshold_0045B590(self, from, to, (word_t)threshold);
}

// Follows the leader's memory of which member leads against this enemy: takes that member when
// there is no lead entity yet, drops the lead when it is unknown or no longer a member.
// @fn 0x007C5750 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_UpdateLeadEntity_007C5750(cAI_CoordinateKillEnemy* self)
{
    if (self->count == 0) {
        return;
    }
    int32_t entityId = 0;
    if (cAI_LeaderMemoryManager_t_GetEnemyMemoryE4_007B5630(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId,
                                                            &entityId) == 0
        || aAI_EntityIDArray_FindSlot_00440DB0(self, entityId) == SLOT_NOT_FOUND) {
        cAI_CoordinateKillEnemy_ClearLeadEntity_007C54C0(self);
        return;
    }
    if (self->hasLeadEntity == 0) {
        cAI_CoordinateKillEnemy_SetLeadEntity_007C53E0(self, entityId);
    }
}

// Starts fighting an enemy nobody can see.
// @fn 0x0045BF90 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(cAI_CoordinateKillEnemy* self)
{
    int32_t enemyId = self->enemyId;
    self->state = KILL_BLIND_COMBAT;
    if (AIEntity_t_IsHoldingGun_00420570(g_AiEntities_006E5B74[enemyId]) != 0) {
        self->enemyHadGun = 1;
        self->enemyHadGunCopy = 1;
    }

    aAI_Controller* controller = aAI_Coordinator_CreateControllerCombatBlind_00440190(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_COMBAT_BLIND);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->enemyId);
    AITaskParams_t_SetDuration_00427C80(command, self->longLostTimer);
    GiveCommand(controller, command, self);
}

// Starts running to where the enemy is. The argument is passed on to the controller unless the
// target node is that of an environmental execution.
// @fn 0x0045C040 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_StartChase_0045C040(cAI_CoordinateKillEnemy* self, uint32_t useHighLimit)
{
    self->state = KILL_CHASE;

    aAI_Controller* controller = aAI_Coordinator_CreateControllerGoto_00440100(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_GOTO);
    cAI_CoordinateKillEnemy_SendChaseTarget_0045B450(self);
    aAI_Controller_SetAlertOnAdd_0043B510(controller, 1);
    aAI_Controller_SetReactionType_0043B520(controller, 2);
    AT(int32_t, controller, 0x6DC) = 0;
    if (EnvironmentalExecution_FindByNavNode_00537130(self->targetNode) == nullptr) {
        AT(int32_t, controller, 0x4CC) = 1;
        controller->useHighLimit = useHighLimit;
    }
}

// Starts moving on the enemy from cover to cover.
// @fn 0x0045C050 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_StartGotoGunfire_0045C050(cAI_CoordinateKillEnemy* self)
{
    self->state = KILL_GOTO_GUNFIRE;

    aAI_Controller* controller = aAI_Coordinator_CreateControllerGotoGunfire_00440130(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_GOTO_GUNFIRE);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetNode_004272B0(command, self->targetNode);
    AITaskParams_t_SetPosition_00427460(command, (const Vec4*)self->targetPosition);
    GiveCommand(controller, command, self);
}

// Starts following the enemy past the place where it was lost.
// @fn 0x0045C060 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_StartFollowThrough_0045C060(cAI_CoordinateKillEnemy* self)
{
    self->state = KILL_FOLLOW_THROUGH;

    aAI_Controller* controller = aAI_Coordinator_CreateControllerFollowThrough_00440280(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_FOLLOW_THROUGH);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->enemyId);
    AITaskParams_t_SetNode_004272B0(command, self->targetNode);
    // Offset DC of the hunt objective is its ignoreBoundary.
    AITaskParams_t_SetReversePath_004275E0(command, AT(int32_t, self->objective, 0xDC));
    GiveCommand(controller, command, self);
}

// Whether the pack has seen or heard enough of the enemy to go from one state to another.
// @fn 0x0045C070 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(cAI_CoordinateKillEnemy* self, int32_t from, int32_t to,
                                                                       cAI_Awareness_t* awareness)
{
    cAI_Awareness_t* threshold = Thresholds(self)[from * KILL_NUM_STATES + to];
    if (cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(threshold->seenLevel, awareness->seenLevel) != 0) {
        return 1;
    }
    return cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(threshold->heardLevel, awareness->heardLevel) != 0;
}

// Takes over the enemy's position and node, where known, and passes the node to a chase.
// @fn 0x0045C0D0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateTarget_0045C0D0(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    const float* position = (const float*)awareness->position;
    if (position != nullptr) {
        self->targetPosition[0] = position[0];
        self->targetPosition[1] = position[1];
        self->targetPosition[2] = position[2];
        self->targetPosition[3] = position[3];
    }
    if (awareness->node != nullptr) {
        self->targetNode = awareness->node;
        cAI_CoordinateKillEnemy_SendChaseTarget_0045B450(self);
    }
}

// Whether two points are neither too close nor too far apart for a sidestep.
// @fn 0x0045C4E0 eax(s0,s1)
extern "C" int32_t IsDistanceInRange_0045C4E0(const Vec4* a, const Vec4* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    float distanceSq = Vec3_LengthSquared_0060DA30(&difference);
    if (g_SidestepMaxDistanceSq_00688330 < distanceSq || g_SidestepMinDistanceSq_00688334 > distanceSq) {
        return 0;
    }
    return 1;
}

// @fn 0x0045C740 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_Destructor_0045C740(cAI_CoordinateKillEnemy* self)
{
    self->vtable = (void**)vt_cAI_CoordinateKillEnemy_0063DAC8;
    if (self->initialised != 0) {
        cAI_CoordinateKillEnemy_Shutdown_0045BEB0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x0045C760 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_Init_0045C760(cAI_CoordinateKillEnemy* self, cAI_Pack* pack)
{
    cAI_CoordinateKillEnemy_ResetData_0045B060(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = pack;
    aAI_Coordinator_ClearControllerList_007BC000(self);
    cAI_CoordinateKillEnemy_ClearThresholds_0045B4B0(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
    cAI_CoordinateKillEnemy_CreateThresholds_007C5800(self);
}

// Virtual: during combat, replaces the combat controller by a new one.
// @fn 0x0045C7B0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_RestartMelee_0045C7B0(cAI_CoordinateKillEnemy* self, word_t /*unused*/)
{
    if (self->state == KILL_COMBAT) {
        cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
    }
}

// Orbit state: goes to blind combat, combat or a chase depending on what the pack knows.
// @fn 0x007C5D30 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateOrbit_007C5D30(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    if ((awareness->flags & AWARENESS_BLIND_COMBAT) != 0) {
        cAI_CoordinateKillEnemy_RemoveOrbitController_0042AE60(self);
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
    } else if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, KILL_ORBIT, KILL_COMBAT, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveOrbitController_0042AE60(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
    } else if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, KILL_ORBIT, KILL_ORBIT, awareness) == 0) {
        cAI_CoordinateKillEnemy_RemoveOrbitController_0042AE60(self);
        cAI_CoordinateKillEnemy_StartChase_0045C040(self, 0);
    }
}

// Goes after the enemy: from cover to cover if it uses a gun and the subpack's stance is not
// 0 or 3, otherwise straight.
// @fn 0x00445DF0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_StartChaseOrGunfire_00445DF0(cAI_CoordinateKillEnemy* self, uint32_t useHighLimit)
{
    int32_t stance = (int32_t)aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    if (stance != 0 && stance != 3 && cAI_CoordinateKillEnemy_IsEnemyUsingGun_007C5370(self) != 0) {
        cAI_CoordinateKillEnemy_StartGotoGunfire_0045C050(self);
    } else {
        cAI_CoordinateKillEnemy_StartChase_0045C040(self, useHighLimit);
    }
}

// @fn 0x0044BA10 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_SwitchToFollowThrough_0044BA10(cAI_CoordinateKillEnemy* self, word_t entity)
{
    if (entity != 0) {
        cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(self);
        cAI_CoordinateKillEnemy_StartFollowThrough_0045C060(self);
    }
}

// @fn 0x0045CCB0 eax(ecx,s0:b)
extern "C" cAI_CoordinateKillEnemy* cAI_CoordinateKillEnemy_ScalarDeletingDestructor_0045CCB0(cAI_CoordinateKillEnemy* self,
                                                                                              uint8_t flags)
{
    cAI_CoordinateKillEnemy_Destructor_0045C740(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Picks how to begin the fight: a chase when no member is near the enemy, blind combat when the
// enemy is armed, else normal combat (also when the enemy is gone).
// Returns nothing: the callers only save and restore eax around moved code.
// @fn 0x0045CE30 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ChooseCombatStart_0045CE30(cAI_CoordinateKillEnemy* self)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr) {
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
    } else if (cAI_CoordinateKillEnemy_IsAnyPackMemberNear_0045C200(self) == 0) {
        cAI_CoordinateKillEnemy_StartChaseOrGunfire_00445DF0(self, 0);
        return;
    } else if (AIEntity_t_IsHoldingWeapon_004204F0(enemy) == 0) {
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
    } else {
        cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId);
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
    }
    cAI_CoordinateKillEnemy_StartLostTimer_0045BD40(self);
}

// ---- cAI_CoordinateSearch ----

// Has a member make sound 0xC about the target, if the search is at a run.
// @fn 0x007C6420 void(ecx,s0,s1)
extern "C" void NotifyEnemyComms_007C6420(cAI_CoordinateSearch* self, int32_t memberId, int32_t targetId)
{
    if (self->runFlag != 0 && aAI_EntityIDArray_FindSlot_00440DB0(self, memberId) != SLOT_NOT_FOUND) {
        cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 0xC, g_AiPeds_006E5A70[memberId], targetId);
    }
}

// Makes a member wait up to 3 seconds before it starts searching.
// @fn 0x007C64A0 void(ecx,s0:b)
extern "C" void cAI_CoordinateSearch_StartSlotDelay_007C64A0(cAI_CoordinateSearch* self, uint8_t slot)
{
    uint32_t delay = (uint32_t)Random_00401000() % SEARCH_MAX_DELAY_MS;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->slotDelayTimers[slot] = (int32_t)((uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Whether a member may search: it has no delay, or the delay is over (and is then cleared).
// @fn 0x004C39A0 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateSearch_CheckSlotDelay_004C39A0(cAI_CoordinateSearch* self, uint8_t slot)
{
    int32_t* delayEnd = &self->slotDelayTimers[slot];
    int32_t end = *delayEnd;
    if (end == 0) {
        return 1;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(end) == 0) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    *delayEnd = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Copies the settings of a kind of search.
// @fn 0x0045DA00 void(ecx,s0)
extern "C" void cAI_CoordinateSearch_ReadSearchParams_0045DA00(cAI_CoordinateSearch* self, int32_t searchIndex)
{
    cAI_SearchDetails_t* details = cAI_Manager_t_GetSearchDetails_0042FB80(g_AiManager_006E5F78, searchIndex);
    if (details != nullptr) {
        self->radius = details->radius;
        self->maxLight = AT(float, details, 0x0C);
        self->restrictToArea = AT(int32_t, details, 0x08);
        self->keepPercent = AT(int32_t, details, 0x10);
        self->markPercent = AT(int32_t, details, 0x14);
        self->reassignTime = AT(int32_t, details, 0x18);
        AT(int32_t, self, 0x340) = AT(int32_t, details, 0x1C);  // seconds until the search times out
    }
}

// Clears and deletes a search spot. The clearing function is shared with cAI_UniqueIdManager_t,
// whose Shutdown compiled to the same code.
// @fn 0x004128A0 void(s0)
extern "C" void FreeSearchSpot_004128A0(AiSearchSpot_t* spot)
{
    if (spot != nullptr) {
        cAI_UniqueIdManager_t_Shutdown_00435190(spot);
        DeleteAISearchSpot_00449E80(spot);
    }
}

// Frees a node's spot and clears the node.
// @fn 0x00447CA0 void(ecx,s0)
extern "C" void cAI_SearchNode_t_ResetSearchNode_00447CA0(cAI_CoordinateSearch* /*self*/, cAI_SearchNode_t* node)
{
    if (node != nullptr) {
        FreeSearchSpot_004128A0((AiSearchSpot_t*)node->spot);
        ZeroSixWords_00434D7C((uint8_t*)node);
    }
}

// Drops the nodes that lie outside the subpack's areas, if it has any.
// @fn 0x0045DAF0 void(ecx)
extern "C" void cAI_CoordinateSearch_FilterNodesByArea_0045DAF0(cAI_CoordinateSearch* self)
{
    uint8_t areas[SEARCH_MAX_AREAS];
    word_t subpack = aAI_Objective_GetSubpackCombatType_00440FD0(self->objective);
    uint8_t numAreas = cAI_Manager_t_GetSubpackAreas_0042E0A0(g_AiManager_006E5F78, subpack, areas);
    if (numAreas == 0) {
        return;
    }
    uint32_t numNodes = self->numNodes;
    for (uint32_t i = 0; i < numNodes; i++) {
        uint8_t nodeArea = AiSearchSpot_t_GetNode_00414E20((AiSearchSpot_t*)Nodes(self)[i].spot)->AreaIndex;
        bool inside = false;
        for (uint8_t area = 0; area < numAreas && !inside; area++) {
            inside = nodeArea == areas[area];
        }
        if (!inside) {
            Nodes(self)[i].valid = 0;
        }
    }
}

// Drops nodes at random until only keepPercent of them (at least one) are left.
// @fn 0x007C6530 void(ecx)
extern "C" void cAI_CoordinateSearch_ThinNodes_007C6530(cAI_CoordinateSearch* self)
{
    uint32_t numNodes = self->numNodes;
    if (numNodes < 2) {
        return;
    }
    uint32_t numToKeep = (uint32_t)self->keepPercent * numNodes / 100;
    if (numToKeep == 0) {
        numToKeep = 1;
    }
    uint32_t numToDrop = numNodes - numToKeep;
    if (numToDrop == 0) {
        return;
    }
    for (uint32_t i = 0; i < numNodes; i++) {
        if ((uint32_t)Random_00401000() % (numNodes - i) < numToDrop) {
            numToDrop--;
            Nodes(self)[i].valid = 0;
            if (numToDrop == 0) {
                return;
            }
        }
    }
}

// Makes every visited area node unvisited again.
// @fn 0x0045DBC2 void(ecx)
extern "C" void cAI_EntityIdle_t_RecycleUsedNodes_0045DBC2(AiRoutines_t* self)
{
    while (self->visitedCount != 0) {
        word_t node = AiRoutines_t_RemoveVisitedAreaNode_0045F3C0(self, (uint32_t)self->visitedCount - 1);
        AiRoutines_t_AddUnvisitedAreaNode_0045F2E0(self, node);
    }
}

// Marks about markPercent of the nodes, chosen at random.
// @fn 0x007C65E0 void(ecx)
extern "C" void cAI_CoordinateSearch_MarkRandomNodes_007C65E0(cAI_CoordinateSearch* self)
{
    uint32_t numNodes = self->numNodes;
    if (numNodes < 3) {
        return;
    }
    uint32_t numToMark = (uint32_t)self->markPercent * numNodes / 100 + 1;
    for (uint32_t i = 0; i < numNodes; i++) {
        if ((uint32_t)Random_00401000() % 100 < (uint32_t)self->markPercent) {
            numToMark--;
            Nodes(self)[i].marked = 1;
            if (numToMark == 0) {
                return;
            }
        }
    }
}

// Ends the search when its time is up: the first member says so and the objective is looked at
// again. Returns 1 when that happened.
// @fn 0x00449EE0 eax(ecx)
extern "C" int32_t cAI_CoordinateSearch_CheckTimeout_00449EE0(cAI_CoordinateSearch* self)
{
    if (self->timeoutTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->timeoutTimer) == 0) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    if (self->count != 0) {
        for (int32_t slot = 0; slot < MAX_MEMBERS; slot++) {
            int32_t memberId = self->ids[slot];
            if (memberId != 0) {
                aAI_Coordinator_SendMessageTo_0040F040(self, memberId, 8, 6);
                break;
            }
        }
    }
    aAI_Coordinator_SetObjectiveDirty_004406E0(self);
    self->timeoutTimer = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x004300A0 al(ecx)
extern "C" uint8_t cAI_CoordinateSearch_CountActiveMembers_004300A0(cAI_CoordinateSearch* self)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t numSeen = 0;
    uint8_t numActive = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS && numSeen != self->count; slot++) {
        if (self->ids[slot] != 0) {
            numSeen++;
            if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) != MEMBER_STATE_2) {
                numActive++;
            }
        }
    }
    return numActive;
}

// Clears everything, unless the coordinator is in use.
// @fn 0x0045DF30 void(ecx)
extern "C" void cAI_CoordinateSearch_ResetData_0045DF30(cAI_CoordinateSearch* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    self->centreNode = nullptr;
    self->entityId = 0;
    self->runFlag = 0;
    cAI_CoordinateSearch_ClearNodes_0045DA80(self);
    self->radius = 0.0f;
    self->restrictToArea = 0;
    self->maxLight = 0.0f;
    self->keepPercent = 0;
    self->markPercent = 0;
    self->reassignTime = 0;
    AT(int32_t, self, 0x340) = 0;
}

// Virtual: a member joined. Alerts it and, if it is not alone, lets it start a little later.
// @fn 0x0045DF90 void(ecx,s0)
extern "C" void cAI_CoordinateSearch_OnEntityAdded_0045DF90(cAI_CoordinateSearch* self, uint32_t slot)
{
    AIEntity_t_SetAlertState_00421130(g_AiEntities_006E5B74[self->ids[(uint8_t)slot]], 1);
    if (self->count > 1) {
        cAI_CoordinateSearch_StartSlotDelay_007C64A0(self, (uint8_t)slot);
    }
}

// new cAI_SearchNode_t[numNodes]: the count is kept in the word before the array.
// @fn 0x007C66D0 void(ecx)
extern "C" void cAI_CoordinateSearch_AllocNodes_007C66D0(cAI_CoordinateSearch* self)
{
    uint32_t numNodes = self->numNodes;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(numNodes * sizeof(cAI_SearchNode_t) + 4);
    if (block == nullptr) {
        self->nodes = nullptr;
        return;
    }
    block[0] = numNodes;
    VectorConstructorIterator_004149D0(block + 1, sizeof(cAI_SearchNode_t), numNodes, (void*)ListItem_t_ListItem_t_0057A1D0);
    self->nodes = block + 1;
}

// @fn 0x0045E390 void(ecx)
extern "C" void cAI_CoordinateSearch_FreeNodes_0045E390(cAI_CoordinateSearch* self)
{
    if (self->nodes == nullptr) {
        return;
    }
    uint32_t numNodes = self->numNodes;
    for (uint32_t i = 0; i < numNodes; i++) {
        cAI_SearchNode_t_ResetSearchNode_00447CA0(self, &Nodes(self)[i]);
    }
    if (self->nodes != nullptr) {
        Mem_Free_00580EF0((uint32_t*)self->nodes - 1);
    }
    cAI_CoordinateSearch_ClearNodes_0045DA80(self);
}

// @fn 0x007C67A0 void(ecx)
extern "C" void cAI_CoordinateSearch_Shutdown_007C67A0(cAI_CoordinateSearch* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    aAI_Coordinator_DeleteAllControllers_0045BC20(self);
    cAI_CoordinateSearch_FreeNodes_0045E390(self);
    self->initialised = 0;
}

// Turns the spots found around the centre node into the list of nodes to search.
// @fn 0x007C6810 void(ecx,s0,s1,s2)
extern "C" void cAI_CoordinateSearch_BuildNodes_007C6810(cAI_CoordinateSearch* self, void* centreNode, word_t /*unused*/,
                                                         SearchQueue_t* spots)
{
    self->centreNode = centreNode;
    // The queue's count is at the same offset as a sorted array's, so they share one function.
    self->numNodes = SortedArray_t_GetCount_00415560((SortedArray_t*)spots);
    cAI_CoordinateSearch_AllocNodes_007C66D0(self);

    uint32_t numNodes = self->numNodes;
    for (uint32_t i = 0; i < numNodes; i++) {
        cAI_SearchNode_t* node = &Nodes(self)[i];
        ZeroSixWords_00434D7C((uint8_t*)node);
        node->valid = 1;
        AiSearchSpot_t* spot = nullptr;
        SearchQueue_t_Pop_004592D0(spots, &spot);
        node->spot = spot;
    }

    if (self->restrictToAreas != 0) {
        cAI_CoordinateSearch_FilterNodesByArea_0045DAF0(self);
    }
    cAI_CoordinateSearch_ThinNodes_007C6530(self);
    cAI_CoordinateSearch_MarkRandomNodes_007C65E0(self);
}

// @fn 0x007C6950 void(ecx)
extern "C" void cAI_CoordinateSearch_Destructor_007C6950(cAI_CoordinateSearch* self)
{
    self->vtable = (void**)vt_cAI_CoordinateSearch_0063DB14;
    if (self->initialised != 0) {
        cAI_CoordinateSearch_Shutdown_007C67A0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x0045E8E0 eax(ecx,s0:b)
extern "C" cAI_CoordinateSearch* cAI_CoordinateSearch_ScalarDeletingDestructor_0045E8E0(cAI_CoordinateSearch* self, uint8_t flags)
{
    cAI_CoordinateSearch_Destructor_007C6950(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
