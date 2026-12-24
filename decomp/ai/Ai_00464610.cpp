// Three kinds of AI objective (the shared aim of a group of characters) and their parent, the pack:
//  - cAI_ObjectiveHuntEnemy: set-up, per-frame update, the step from investigating to attacking
//  - cAI_ObjectiveIdle: all of it; a thin layer over a cAI_CoordinateIdle
//  - cAI_ObjectiveScriptedAction: set-up, member limits, urgency, update
//  - cAI_Pack: its table of up to 16 subpacks
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AiSubpackEntry_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_ObjectiveIdle.h"
#include "mh2/classes/cAI_ObjectiveScriptedAction.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"

enum {
    MAX_OBJECTIVE_MEMBERS = 16,  // also the slot returned when an entity is not a member
    MAX_PACK_MEMBERS = 48,
    MAX_SUBPACKS = 16,           // also the slot returned when all are taken
    NO_SUBPACK_ID = 0x21,
    UNLIMITED_MEMBERS = 0x7F,
    NO_URGENCY = 9,              // also "no priority"
    ANIM_PURPOSE_INVESTIGATE = 0xD,  // cancelled when an investigation ends (?)
    ANIM_PURPOSE_NONE = 0x22,
    PHRASE_AREA_ALARM = 0x1C,    // (?)
    EVENT_IDLE_MEMBER_ADDED = 0x18,
    ALERT_LEVEL_NO_CONTROLLERS = 6,  // from cAI_CoordinateGenericCombat_GetAlertLevel: nothing left to control
};

extern "C" {
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern CEntity* g_AiPeds_006E5A70[];         // by AI id
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern cAI_LeaderMemoryManager_t g_AiLeaderMemoryManager_006E6D80;
extern float g_DarkLightThreshold_00693878;
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_ObjectiveHuntEnemy_0063DBE4[];
extern uint8_t vt_cAI_ObjectiveIdle_0063DC34[];
extern uint8_t vt_cAI_ObjectiveScriptedAction_0063DC84[];

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0041BE80 void(s0)
void modAI_Delete_0041BE80(void* object);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

// @abi 0x00440D40 void(ecx)
void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
// @abi 0x00440D60 void(ecx)
void aAI_EntityIDArray_Reset_00440D60(aAI_EntityIDArray* self);
// @abi 0x00440DB0 al(ecx,s0)
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440FF0 void(ecx)
void aAI_EntityIDArray_Allocate16_00440FF0(aAI_EntityIDArray* self);

// @abi 0x007BC100 void(ecx)
void aAI_Objective_ResetBase_007BC100(aAI_Objective* self);
// @abi 0x00441030 void(ecx)
void aAI_Objective_ResetAllSlots_00441030(aAI_Objective* self);
// @abi 0x00441080 void(ecx,s0:b,s1)
void aAI_Objective_SetSlotState_00441080(aAI_Objective* self, uint8_t slot, word_t state);
// @abi 0x00441090 eax(ecx,s0:b)
word_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t slot);
// @abi 0x004410C0 eax(ecx)
aAI_Coordinator* aAI_Objective_CreateCoordinateIdle_004410C0(aAI_Objective* self);
// @abi 0x00441240 eax(ecx)
word_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self);
// @abi 0x004416D0 st0(ecx)
float aAI_Objective_GetEnemyDistance_004416D0(aAI_Objective* self);

// @abi 0x00440950 void(ecx,s0)
void aAI_Coordinator_AddEntity_00440950(aAI_Coordinator* self, int32_t entityId);
// @abi 0x007C3A80 void(ecx,s0)
void cAI_CoordinateIdle_RestartEntity_007C3A80(cAI_CoordinateIdle* self, int32_t entityId);
// @abi 0x00452D20 eax(ecx,s0)
int32_t cAI_CoordinateGenericAction_IsHidden_00452D20(cAI_CoordinateGenericAction* self, int32_t entityId);
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);

// @abi 0x00420A90 void(ecx,s0)
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
// @abi 0x00421130 void(ecx,s0)
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
// @abi 0x00421230 eax(ecx,s0,s1)
int32_t AIEntity_t_TakeAreaAlarmAnswer_00421230(AIEntity_t* self, int32_t subpackId, int32_t enemyId);
// @abi 0x00427180 void(ecx)
void AIContactInfo_t_Release_00427180(AIContactInfo_t* self);
// @abi 0x007B2110 void(ecx,s0)
void cAI_IdentifierManager_t_FreeSubpack_007B2110(cAI_IdentifierManager_t* self, int32_t subpackId);
// @abi 0x00469270 void(ecx,s0,s1)
void cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                       int32_t enemyId);

// @abi 0x0045E980 eax(ecx)
word_t cAI_Goal_t_GetFlag30_0045E980(cAI_Goal_t* self);
// @abi 0x0045E9A0 eax(ecx)
word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);

// @abi 0x00462FD0 void(ecx)
void cAI_ObjectiveHuntEnemy_UpdateController_00462FD0(void* self);  // shared with ScriptedAction
// @abi 0x00463270 void(ecx)
void cAI_ObjectiveHuntEnemy_ClearTransitionTable_00463270(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00463400 void(ecx,s0,s1)
void cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(cAI_ObjectiveHuntEnemy* self, int32_t reversePath,
                                                    int32_t areaId);
// @abi 0x00464140 void(ecx)
void cAI_ObjectiveHuntEnemy_ResetFields_00464140(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464220 void(ecx)
void cAI_ObjectiveHuntEnemy_UpdateMembers_00464220(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464480 eax(ecx)
word_t cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464560 void(ecx)
void cAI_ObjectiveHuntEnemy_CaptureInvestigateResult_00464560(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464F20 eax(ecx,s0,s1)
int32_t cAI_ObjectiveHuntEnemy_FindMemberAtDistance_00464F20(cAI_ObjectiveHuntEnemy* self, int32_t enemyId,
                                                             float distance);
// @abi 0x004650A0 st0(ecx)
float cAI_ObjectiveHuntEnemy_GetNearestMemberDistance_004650A0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00465360 void(ecx)
void cAI_ObjectiveHuntEnemy_AlertMembersInRange_00465360(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00466640 void(ecx)
void cAI_ObjectiveHuntEnemy_UpdateState_00466640(cAI_ObjectiveHuntEnemy* self);
// @abi 0x004AE4A0 void(ecx)
void cAI_ObjectiveHuntEnemy_InitTransitionTable_004AE4A0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x004CD920 void(ecx)
void cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C80F0 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_ConsumeGiveUpTimer_007C80F0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C82F0 void(ecx)
void cAI_ObjectiveHuntEnemy_ReportEnemyPosition_007C82F0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8590 void(ecx)
void cAI_ObjectiveHuntEnemy_Shutdown_007C8590(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8680 void(ecx)
void cAI_ObjectiveHuntEnemy_SaySpottedLineAllMembers_007C8680(cAI_ObjectiveHuntEnemy* self);

// @abi 0x00466F30 void(ecx)
void cAI_ObjectiveScriptedAction_ResetFields_00466F30(cAI_ObjectiveScriptedAction* self);
// @abi 0x00467A90 void(ecx)
void cAI_ObjectiveScriptedAction_StartState_00467A90(cAI_ObjectiveScriptedAction* self);
// @abi 0x007CAA70 void(ecx)
void cAI_ObjectiveScriptedAction_UpdateMembers_007CAA70(cAI_ObjectiveScriptedAction* self);

// @abi 0x007CB2E0 void(ecx,s0)
void cAI_Subpack_MarkObjectiveFinished_007CB2E0(cAI_Subpack* self, aAI_Objective* objective);
// @abi 0x0046A800 eax(ecx)
word_t cAI_Subpack_Shutdown_0046A800(cAI_Subpack* self);
// @abi 0x0046AAC0 void(ecx)
void cAI_Subpack_Update_0046AAC0(cAI_Subpack* self);
// @abi 0x00468100 void(ecx,s0:b)
void cAI_Pack_ClearSubpackSlot_00468100(cAI_Pack* self, uint8_t slot);

// Defined below
void cAI_ObjectiveScriptedAction_ClearController_00466FE0(void* self);
}

static cAI_Goal_t* Goal(const aAI_Objective* self)
{
    return (cAI_Goal_t*)self->goal;
}

// The header calls +54 "pack", but it is the AI entity that leads the pack.
static AIEntity_t* Leader(const aAI_Objective* self)
{
    return (AIEntity_t*)self->pack;
}

static AiSubpackEntry_t* Subpacks(cAI_Pack* self)
{
    return (AiSubpackEntry_t*)self->subpacks;
}

// ---------------------------------------------------------------------------------------------
// cAI_ObjectiveHuntEnemy

// True when the contact is more than 5 m from the place that was investigated last.
// @fn 0x00464610 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveHuntEnemy_IsFarFromLastInvestigated_00464610(cAI_ObjectiveHuntEnemy* self,
                                                                            const AIContactInfo_t* contact)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, contact->position, self->lastInvestigatedPos);
    return Vec3_Length_0060DA40((const Vec3*)&difference) > 5.0f ? 1 : 0;
}

// Stores the outcome of the investigation; if something was found, the members that have already
// been given to the coordinator stop their investigation speech.
// @fn 0x007C8860 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_FinishInvestigate_007C8860(cAI_ObjectiveHuntEnemy* self)
{
    cAI_ObjectiveHuntEnemy_CaptureInvestigateResult_00464560(self);
    if (!self->investigateFound) {
        return;
    }
    for (uint8_t slot = 0; slot < MAX_OBJECTIVE_MEMBERS; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId != 0 && aAI_Objective_GetSlotState_00441090(self, slot) != 1) {
            AIEntity_t* member = g_AiEntities_006E5B74[memberId];
            if (member) {
                AIEntity_t_CancelSpeechWithAnim_00420A90(member, ANIM_PURPOSE_INVESTIGATE);
            }
        }
    }
}

// @fn 0x0041F6C0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_Dtor_0041F6C0(cAI_ObjectiveHuntEnemy* self)
{
    self->vtable = (void**)vt_cAI_ObjectiveHuntEnemy_0063DBE4;
    if (self->initialised) {
        cAI_ObjectiveHuntEnemy_Shutdown_007C8590(self);
    }
    AIContactInfo_t_Release_00427180((AIContactInfo_t*)self->scriptedCriteria);
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// The enemy was found while investigating: alert the others and attack. When the contact was at
// a dark spot, the leader's memory of the enemy gets flag 38.
// @fn 0x004658C0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_GoKillEnemyFromInvestigate_004658C0(cAI_ObjectiveHuntEnemy* self,
                                                                          const AIContactInfo_t* contact)
{
    cAI_ObjectiveHuntEnemy_FinishInvestigate_007C8860(self);
    cAI_ObjectiveHuntEnemy_AlertMembersInRange_00465360(self);
    cAI_ObjectiveHuntEnemy_ReportEnemyPosition_007C82F0(self);
    cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(self);
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 1, 0);

    const GraphNode_t* node = AT(const GraphNode_t*, contact, 0xC);
    if (!node) {
        return;
    }
    float light = node->ForceLit ? 1.0f : node->Light;
    if (g_DarkLightThreshold_00693878 > light) {
        int32_t leaderId = Leader(self)->id;
        int32_t enemyId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0(Goal(self));
        cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(&g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
    }
}

// Alerts the others, reports where the enemy is and attacks. The argument is not used.
// @fn 0x007C9440 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_GoKillEnemyAndReport_007C9440(cAI_ObjectiveHuntEnemy* self, word_t)
{
    cAI_ObjectiveHuntEnemy_AlertMembersInRange_00465360(self);
    cAI_ObjectiveHuntEnemy_ReportEnemyPosition_007C82F0(self);
    cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 1, 0);
}

// How urgent the hunt is, from the member nearest to the enemy: 3 (close) to 0, 9 without a distance.
// @fn 0x00465A20 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_GetNearestDistanceUrgency_00465A20(cAI_ObjectiveHuntEnemy* self)
{
    float distance = cAI_ObjectiveHuntEnemy_GetNearestMemberDistance_004650A0(self);
    if (distance < 0.0f) {
        return NO_URGENCY;
    }
    if (distance < 8.0f) {
        return 3;
    }
    if (distance < 15.0f) {
        return 2;
    }
    if (distance < 30.0f) {
        return 1;
    }
    return 0;
}

// @fn 0x00465A90 eax(ecx,s0:b)
extern "C" void* cAI_ObjectiveHuntEnemy_ScalarDeletingDtor_00465A90(cAI_ObjectiveHuntEnemy* self, uint8_t flags)
{
    cAI_ObjectiveHuntEnemy_Dtor_0041F6C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00465AB0 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveHuntEnemy_Init_00465AB0(cAI_ObjectiveHuntEnemy* self, AIEntity_t* leader,
                                                    cAI_Subpack* subpack)
{
    cAI_ObjectiveHuntEnemy_ResetFields_00464140(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->subpack = subpack;
    self->pack = (cAI_Pack*)leader;
    cAI_ObjectiveScriptedAction_ClearController_00466FE0(self);
    cAI_ObjectiveHuntEnemy_ClearTransitionTable_00463270(self);
    cAI_ObjectiveHuntEnemy_InitTransitionTable_004AE4A0(self);
    self->initialised = 1;
    aAI_Objective_ResetAllSlots_00441030(self);
}

// When another subpack has answered this subpack's area alarm about the enemy, the member whose distance
// to the enemy is nearest to 5 m says something about it.
static void SayAreaAlarmLine(cAI_ObjectiveHuntEnemy* self)
{
    int32_t subpackId = self->subpack->combatType;  // the header's name; it is the subpack's id
    int32_t enemyId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0(Goal(self));
    if (AIEntity_t_TakeAreaAlarmAnswer_00421230(Leader(self), subpackId, enemyId)) {
        int32_t speakerId = cAI_ObjectiveHuntEnemy_FindMemberAtDistance_00464F20(self, enemyId, 5.0f);
        if (speakerId) {
            aAI_Controller_Speak_007B91B0(self, speakerId, ANIM_PURPOSE_NONE, PHRASE_AREA_ALARM);
        }
    }
}

// @fn 0x004667B0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_Update_004667B0(cAI_ObjectiveHuntEnemy* self)
{
    cAI_ObjectiveHuntEnemy_UpdateState_00466640(self);
    cAI_ObjectiveHuntEnemy_UpdateMembers_00464220(self);
    cAI_ObjectiveHuntEnemy_UpdateController_00462FD0(self);
    if (self->saySpottedPending) {
        cAI_ObjectiveHuntEnemy_SaySpottedLineAllMembers_007C8680(self);
        self->saySpottedPending = 0;
    }
    if (cAI_ObjectiveHuntEnemy_ConsumeGiveUpTimer_007C80F0(self)) {
        SayAreaAlarmLine(self);
    }
}

// ---------------------------------------------------------------------------------------------
// cAI_ObjectiveIdle

// @fn 0x00466800 void(ecx)
extern "C" void cAI_ObjectiveIdle_Shutdown_00466800(cAI_ObjectiveIdle* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    CallThis<void>(VFUNC(self->coordinator, 0x1C), self->coordinator);  // Shutdown
    modAI_Delete_0041BE80(self->coordinator);
    self->coordinator = nullptr;
    self->initialised = 0;
}

// Passes a message about one of our members on to the coordinator.
// @fn 0x004668A0 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_ObjectiveIdle_OnMessage_004668A0(cAI_ObjectiveIdle* self, word_t message, int32_t entityId,
                                                    word_t arg2, word_t arg3)
{
    if (aAI_EntityIDArray_FindSlot_00440DB0(self, entityId) != MAX_OBJECTIVE_MEMBERS && self->coordinator) {
        CallThis<void>(VFUNC(self->coordinator, 0x28), self->coordinator, message, entityId, arg2, arg3);
    }
}

// Makes the coordinator start this member's idling afresh.
// @fn 0x007CA970 void(ecx,s0)
extern "C" void cAI_ObjectiveIdle_ForwardMemberToCoordinator_007CA970(cAI_ObjectiveIdle* self, int32_t entityId)
{
    if (self->coordinator && aAI_EntityIDArray_FindSlot_00440DB0(self, entityId) != MAX_OBJECTIVE_MEMBERS) {
        cAI_CoordinateIdle_RestartEntity_007C3A80((cAI_CoordinateIdle*)self->coordinator, entityId);
    }
}

// Whether the members have to stay in their allowed areas; kept here for a coordinator made later.
// @fn 0x00466910 void(ecx,s0)
extern "C" void cAI_ObjectiveIdle_SetFlag224_00466910(cAI_ObjectiveIdle* self, int32_t restrictToAreas)
{
    self->flag224 = restrictToAreas;
    aAI_Coordinator* coordinator = (aAI_Coordinator*)self->coordinator;
    if (coordinator) {
        coordinator->restrictToAreas = restrictToAreas;
    }
}

// @fn 0x004020C0 void(ecx)
extern "C" void cAI_ObjectiveIdle_ResetFields_004020C0(cAI_ObjectiveIdle* self)
{
    aAI_Objective_ResetBase_007BC100(self);
    self->coordinator = nullptr;
    self->flag224 = 0;
}

// Gives the members that are still pending to the coordinator.
// @fn 0x007CA9C0 void(ecx)
extern "C" void cAI_ObjectiveIdle_UpdateMembers_007CA9C0(cAI_ObjectiveIdle* self)
{
    if (!self->coordinator || self->count == 0) {
        return;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVE_MEMBERS; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        if (aAI_Objective_GetSlotState_00441090(self, slot) == 1) {
            aAI_Coordinator_AddEntity_00440950((aAI_Coordinator*)self->coordinator, memberId);
            aAI_Objective_SetSlotState_00441080(self, slot, 0);
        }
        numSeen++;
        if (numSeen == self->count) {
            break;
        }
    }
}

// A new member calms down, and its script is told.
// @fn 0x00466A10 void(ecx,s0:b)
extern "C" void cAI_ObjectiveIdle_OnMemberAdded_00466A10(cAI_ObjectiveIdle* self, uint8_t slot)
{
    int32_t memberId = self->ids[slot];
    AIEntity_t_SetAlertState_00421130(g_AiEntities_006E5B74[memberId], 0);
    TriggerEntityEvent_005DFCC0(g_AiPeds_006E5A70[memberId], EVENT_IDLE_MEMBER_ADDED);
}

// @fn 0x00413570 void(ecx)
extern "C" void cAI_ObjectiveIdle_Dtor_00413570(cAI_ObjectiveIdle* self)
{
    self->vtable = (void**)vt_cAI_ObjectiveIdle_0063DC34;
    if (self->initialised) {
        cAI_ObjectiveIdle_Shutdown_00466800(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x00466AC0 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveIdle_Init_00466AC0(cAI_ObjectiveIdle* self, AIEntity_t* leader, cAI_Subpack* subpack)
{
    cAI_ObjectiveIdle_ResetFields_004020C0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->subpack = subpack;
    self->pack = (cAI_Pack*)leader;
    self->initialised = 1;
    aAI_Objective_ResetAllSlots_00441030(self);

    aAI_Coordinator* coordinator = aAI_Objective_CreateCoordinateIdle_004410C0(self);
    self->coordinator = coordinator;
    CallThis<void>(VFUNC(coordinator, 0x20), coordinator, (void*)nullptr, self);  // Start, without instructions
    ((aAI_Coordinator*)self->coordinator)->restrictToAreas = self->flag224;
}

// @fn 0x00466B20 void(ecx)
extern "C" void cAI_ObjectiveIdle_Update_00466B20(cAI_ObjectiveIdle* self)
{
    cAI_ObjectiveIdle_UpdateMembers_007CA9C0(self);
    self->dirty = 0;
    if (self->coordinator) {
        CallThis<void>(VFUNC(self->coordinator, 0x24), self->coordinator);  // Update
    }
}

// @fn 0x00466B30 eax(ecx,s0:b)
extern "C" void* cAI_ObjectiveIdle_ScalarDeletingDtor_00466B30(cAI_ObjectiveIdle* self, uint8_t flags)
{
    cAI_ObjectiveIdle_Dtor_00413570(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// cAI_ObjectiveScriptedAction. state is the kind of action, 0 = none.

// The one member that the action is meant for, 0 when there is no action.
// @fn 0x00466DD0 eax(ecx)
extern "C" word_t cAI_ObjectiveScriptedAction_GetRequiredMember_00466DD0(cAI_ObjectiveScriptedAction* self)
{
    if (self->state == 0) {
        return 0;
    }
    return cAI_Goal_t_GetMemberId_0045EA00(Goal(self));
}

// How many members the action needs at least and can use at most. An unknown state sets nothing.
// @fn 0x00466DF0 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveScriptedAction_GetMemberLimits_00466DF0(cAI_ObjectiveScriptedAction* self,
                                                                    uint8_t* minMembers, uint8_t* maxMembers)
{
    const int32_t state = self->state;
    switch (state) {
    case 0:
        *minMembers = 0;
        *maxMembers = 0;
        break;
    case 1:
    case 10:
    case 11:
    case 12:
    case 14:
        *minMembers = 1;
        *maxMembers = self->maxMembers;
        break;
    case 2:
        *minMembers = 1;
        *maxMembers = UNLIMITED_MEMBERS;
        break;
    case 3:
    case 6:
    case 13:
    case 15:
        *minMembers = 1;
        *maxMembers = 1;
        break;
    case 4:
    case 5:
        *minMembers = self->minMembers;
        *maxMembers = self->maxMembers;
        break;
    case 7:
    case 8:
    case 9:
        // GetAlertLevel
        if (CallThis<int32_t>(VFUNC(self->controller, 0x2C), self->controller) == ALERT_LEVEL_NO_CONTROLLERS) {
            *minMembers = 0;
            *maxMembers = 0;
        } else {
            *minMembers = 1;
            *maxMembers = state == 9 ? 1 : UNLIMITED_MEMBERS;
        }
        break;
    }
}

// Passes a message about one of our members on to the coordinator. cAI_ObjectiveHuntEnemy uses it too.
// @fn 0x00466EF0 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_ObjectiveScriptedAction_OnMessage_00466EF0(cAI_ObjectiveScriptedAction* self, word_t message,
                                                              int32_t entityId, word_t arg2, word_t arg3)
{
    if (aAI_EntityIDArray_FindSlot_00440DB0(self, entityId) != MAX_OBJECTIVE_MEMBERS && self->controller) {
        CallThis<void>(VFUNC(self->controller, 0x28), self->controller, message, entityId, arg2, arg3);
    }
}

// Forgets the coordinator without deleting it. cAI_ObjectiveHuntEnemy, which has the two fields
// at the same place, uses it too.
// @fn 0x00466FE0 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_ClearController_00466FE0(void* self)
{
    cAI_ObjectiveScriptedAction* objective = (cAI_ObjectiveScriptedAction*)self;
    objective->controller = nullptr;
    objective->state = 0;
}

// Shuts the coordinator down and deletes it.
// @fn 0x00466FF0 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_DestroyController_00466FF0(cAI_ObjectiveScriptedAction* self)
{
    if (!self->controller) {
        return;
    }
    CallThis<void>(VFUNC(self->controller, 0x1C), self->controller);  // Shutdown
    // The original has a branch per coordinator class, all alike. Without a valid state it leaks.
    if (self->state >= 1 && self->state <= 15) {
        modAI_Delete_0041BE80(self->controller);
    }
    cAI_ObjectiveScriptedAction_ClearController_00466FE0(self);
}

// The action is over when its last member leaves, if the goal has flag 30.
// @fn 0x004670C0 void(ecx,s0)
extern "C" void cAI_ObjectiveScriptedAction_OnMemberRemoved_004670C0(cAI_ObjectiveScriptedAction* self, word_t)
{
    if (cAI_Goal_t_GetFlag30_0045E980(Goal(self)) && self->count == 1) {
        cAI_Subpack_MarkObjectiveFinished_007CB2E0(self->subpack, self);
    }
}

// Urgency from the distance to the enemy: 4 (closest) to 0, 9 without a distance.
// @fn 0x004677B0 eax(ecx)
extern "C" int32_t cAI_ObjectiveScriptedAction_GetUrgencyByEnemyDistance_004677B0(cAI_ObjectiveScriptedAction* self)
{
    float distance = aAI_Objective_GetEnemyDistance_004416D0(self);
    if (distance < 0.0f) {
        return NO_URGENCY;
    }
    if (distance < 2.0f) {
        return 4;
    }
    if (distance < 8.0f) {
        return 3;
    }
    if (distance < 15.0f) {
        return 2;
    }
    if (distance < 30.0f) {
        return 1;
    }
    return 0;
}

// The same with wider steps.
// @fn 0x00467830 eax(ecx)
extern "C" int32_t cAI_ObjectiveScriptedAction_GetUrgencyByEnemyDistanceWide_00467830(
    cAI_ObjectiveScriptedAction* self)
{
    float distance = aAI_Objective_GetEnemyDistance_004416D0(self);
    if (distance < 0.0f) {
        return NO_URGENCY;
    }
    if (distance < 8.0f) {
        return 4;
    }
    if (distance < 15.0f) {
        return 3;
    }
    if (distance < 25.0f) {
        return 2;
    }
    if (distance < 30.0f) {
        return 1;
    }
    return 0;
}

// The objective's own priority if the coordinator accepts the goal's member, else none.
// @fn 0x0041E750 eax(ecx)
extern "C" int32_t cAI_ObjectiveScriptedAction_GetGuardPriority_0041E750(cAI_ObjectiveScriptedAction* self)
{
    int32_t memberId = (int32_t)cAI_Goal_t_GetMemberId_0045EA00(Goal(self));
    if (cAI_CoordinateGenericAction_IsHidden_00452D20((cAI_CoordinateGenericAction*)self->controller, memberId)) {
        return self->priority;
    }
    return NO_URGENCY;
}

// @fn 0x00467950 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveScriptedAction_Init_00467950(cAI_ObjectiveScriptedAction* self, AIEntity_t* leader,
                                                         cAI_Subpack* subpack)
{
    cAI_ObjectiveScriptedAction_ResetFields_00466F30(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->subpack = subpack;
    self->pack = (cAI_Pack*)leader;
    cAI_ObjectiveScriptedAction_ClearController_00466FE0(self);
    self->initialised = 1;
    aAI_Objective_ResetAllSlots_00441030(self);
}

// @fn 0x0042E430 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_Shutdown_0042E430(cAI_ObjectiveScriptedAction* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    cAI_ObjectiveScriptedAction_DestroyController_00466FF0(self);
    self->initialised = 0;
}

// Returns how important the action is and stores how urgent it is; 9 and 9 when there is none.
// @fn 0x004679B0 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveScriptedAction_EvaluateStatus_004679B0(cAI_ObjectiveScriptedAction* self,
                                                                      int32_t* urgency)
{
    *urgency = NO_URGENCY;
    switch (self->state) {
    case 1:
    case 10:
    case 12:
        *urgency = 2;
        return self->priority;
    case 2:
    case 3:
        *urgency = 2;
        return 2;
    case 4:
    case 5:
    case 13:
    case 14:
        *urgency = 4;
        return self->priority;
    case 6:
    case 15:
        *urgency = 4;
        return 4;
    case 7:
        *urgency = cAI_ObjectiveScriptedAction_GetUrgencyByEnemyDistance_004677B0(self);
        return 3;
    case 8:
    case 9:
        *urgency = cAI_ObjectiveScriptedAction_GetUrgencyByEnemyDistanceWide_00467830(self);
        return 3;
    case 11:
        *urgency = 2;
        return cAI_ObjectiveScriptedAction_GetGuardPriority_0041E750(self);
    default:
        return NO_URGENCY;
    }
}

// @fn 0x007CABF0 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_Dtor_007CABF0(cAI_ObjectiveScriptedAction* self)
{
    self->vtable = (void**)vt_cAI_ObjectiveScriptedAction_0063DC84;
    if (self->initialised) {
        cAI_ObjectiveScriptedAction_Shutdown_0042E430(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// When the coordinator has reported that it is done, the objective may be finished; otherwise
// start the action if needed and update it.
// @fn 0x00467CA0 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_Update_00467CA0(cAI_ObjectiveScriptedAction* self)
{
    if (aAI_Objective_TakeDirty_00441240(self)) {
        if (cAI_Goal_t_GetFlag30_0045E980(Goal(self))) {
            cAI_Subpack_MarkObjectiveFinished_007CB2E0(self->subpack, self);
        }
        return;
    }
    cAI_ObjectiveScriptedAction_StartState_00467A90(self);
    cAI_ObjectiveScriptedAction_UpdateMembers_007CAA70(self);
    cAI_ObjectiveHuntEnemy_UpdateController_00462FD0(self);
}

// @fn 0x00467CD0 eax(ecx,s0:b)
extern "C" void* cAI_ObjectiveScriptedAction_ScalarDeletingDtor_00467CD0(cAI_ObjectiveScriptedAction* self,
                                                                        uint8_t flags)
{
    cAI_ObjectiveScriptedAction_Dtor_007CABF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// cAI_Pack

// @fn 0x007CAC40 void(ecx)
extern "C" void cAI_Pack_UpdateSubpacks_007CAC40(cAI_Pack* self)
{
    if (self->subpackCount == 0 || self->count == 0) {
        return;
    }
    for (int32_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        AiSubpackEntry_t* entry = &Subpacks(self)[slot];
        if (entry->id != NO_SUBPACK_ID) {
            cAI_Subpack_Update_0046AAC0(entry->subpack);
        }
    }
}

// Writes the ids of all members to the caller's array (room for 48) and returns how many there are.
// @fn 0x00467E90 al(ecx,s0)
extern "C" uint8_t cAI_Pack_GetMemberIds_00467E90(cAI_Pack* self, int32_t* outIds)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t numFound = 0;
    for (uint8_t slot = 0; slot < MAX_PACK_MEMBERS; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId != 0) {
            outIds[numFound++] = memberId;
            if (numFound == self->count) {
                break;
            }
        }
    }
    return self->count;
}

// @fn 0x007CAC90 void(ecx)
extern "C" void cAI_Pack_ResetFields_007CAC90(cAI_Pack* self)
{
    aAI_EntityIDArray_Reset_00440D60(self);
    self->owner = nullptr;
    AT(uint8_t, self, 0x159) = 0;
}

// Returns 16 when all slots are taken.
// @fn 0x004680D0 al(ecx)
extern "C" uint8_t cAI_Pack_FindFreeSubpackSlot_004680D0(cAI_Pack* self)
{
    if (self->subpackCount == MAX_SUBPACKS) {
        return MAX_SUBPACKS;
    }
    for (uint8_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        if (Subpacks(self)[slot].id == NO_SUBPACK_ID) {
            return slot;
        }
    }
    return MAX_SUBPACKS;
}

// Shuts down and deletes a subpack, and frees its id and its slot.
// @fn 0x007CACC0 void(ecx,s0:b)
extern "C" void cAI_Pack_DestroySubpackAt_007CACC0(cAI_Pack* self, uint8_t slot)
{
    int32_t subpackId = Subpacks(self)[slot].id;
    cAI_Subpack* subpack = Subpacks(self)[slot].subpack;
    cAI_Subpack_Shutdown_0046A800(subpack);
    modAI_Delete_0041BE80(subpack);
    cAI_IdentifierManager_t_FreeSubpack_007B2110(&g_AiIdentifierManager_006E5968, subpackId);
    cAI_Pack_ClearSubpackSlot_00468100(self, slot);
}
