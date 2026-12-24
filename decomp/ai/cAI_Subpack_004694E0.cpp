// cAI_Subpack: a group of up to 16 characters that shares up to 20 goals. Each goal has an
// objective object (hunt, scripted action, buddy, idle) that the members are assigned to.
// This file creates the objectives, adds and removes members and goals, and keeps the stance.
// At the end: two functions of AiHearing_t about being deaf for a while.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AiGoal_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiObjectiveSlot_t.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_LeaderMemory_t.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_ObjectiveIdle.h"
#include "mh2/classes/cAI_ObjectiveScriptedAction.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_MEMBERS = 16,      // also the index returned when a member is not found
    MAX_OBJECTIVES = 20,   // also the index for "no slot"
    NO_LEADER = 0x20,
    NO_PRIORITY = 9,
    LOWEST_URGENCY = 4,
};

// AiObjectiveSlot_t::type, cAI_Goal_t::type
enum GoalType {
    GOAL_HUNT_ENEMY = 0,
    GOAL_BE_BUDDY = 7,
    GOAL_IDLE = 0x11,
    GOAL_NONE = 0x12,  // free slot; as a filter: any type
};

// AiSubpackMember_t::state
enum MemberState {
    MEMBER_ASSIGNED = 0,
    MEMBER_FREE = 1,
    MEMBER_IDLING = 2,  // assigned to the idle objective
    MEMBER_UNAVAILABLE = 3,
};

// Byte offsets in the vtable of an objective
enum ObjectiveSlot {
    OBJECTIVE_INIT = 0x04,
    OBJECTIVE_SHUTDOWN = 0x18,
    OBJECTIVE_ON_MESSAGE = 0x2C,
    OBJECTIVE_ON_STANCE_CHANGED = 0x3C,
};

extern "C" uint8_t vt_aAI_EntityIDArray_0063D178[];
extern "C" uint8_t vt_cAI_ObjectiveBeBuddy_0063DB6C[];
extern "C" uint8_t vt_cAI_ObjectiveHuntEnemy_0063DBE4[];
extern "C" uint8_t vt_cAI_ObjectiveIdle_0063DC34[];
extern "C" uint8_t vt_cAI_ObjectiveScriptedAction_0063DC84[];
extern "C" uint8_t vt_cAI_Subpack_0063DCE4[];

extern "C" AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern "C" cAI_LeaderMemoryManager_t g_AiLeaderMemoryManager_006E6D80;

// ---- Called functions ----

// @abi 0x00580ED0 eax(s0)
extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x0041BE80 void(s0)
extern "C" void modAI_Delete_0041BE80(void* object);
// @abi 0x0046A3A0 void(s0)
extern "C" void DeleteAIGoalData_0046A3A0(AiGoal_t* goal);
// Sets the first word of any object to 0.
// @abi 0x004265E6 void(ecx)
extern "C" void AiSenses_t_ClearActive_004265E6(void* self);

// @abi 0x007BC3C0 eax(ecx)
extern "C" aAI_Objective* aAI_Objective_Constructor_007BC3C0(aAI_Objective* self);
// @abi 0x00427170 eax(ecx)
extern "C" AIContactInfo_t* AIContactInfo_t_AIContactInfo_t_00427170(AIContactInfo_t* self);
// @abi 0x00464140 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ResetFields_00464140(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00446510 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ResetFields_00446510(cAI_ObjectiveBeBuddy* self);
// @abi 0x004020C0 void(ecx)
extern "C" void cAI_ObjectiveIdle_ResetFields_004020C0(cAI_ObjectiveIdle* self);
// @abi 0x00466F30 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_ResetFields_00466F30(cAI_ObjectiveScriptedAction* self);

// @abi 0x00420550 void(ecx,s0)
extern "C" void AIEntity_t_SetDesiredWeaponKind_00420550(AIEntity_t* self, int32_t kind);
// @abi 0x0041CCC0 al(ecx,s0)
extern "C" uint8_t cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(cAI_LeaderMemoryManager_t* self, int32_t leaderId);

// @abi 0x00440DB0 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440E00 al(ecx)
extern "C" uint8_t aAI_EntityIDArray_FindFreeSlot_00440E00(aAI_EntityIDArray* self);
// @abi 0x00440F80 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_CopyIds_00440F80(aAI_EntityIDArray* self, int32_t* ids);
// @abi 0x00440F50 al(ecx)
extern "C" uint8_t aAI_EntityIDArray_GetCount_00440F50(aAI_EntityIDArray* self);
// @abi 0x00440D90 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t slot);
// @abi 0x00440D70 void(ecx,s0:b,s1)
extern "C" void aAI_EntityIDArray_SetId_00440D70(aAI_EntityIDArray* self, uint8_t slot, word_t entityId);
// @abi 0x007BC080 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_Allocate_007BC080(aAI_EntityIDArray* self, uint8_t capacity);

// @abi 0x00468DD0 void(ecx)
extern "C" void cAI_Subpack_ResetFields_00468DD0(cAI_Subpack* self);
// 0 once every member has a place in an objective.
// @abi 0x00468E50 eax(ecx,s0,s1)
extern "C" int32_t cAI_Subpack_RaiseWantedForPriority_00468E50(cAI_Subpack* self, int32_t priority, int32_t urgency);
// @abi 0x00468F50 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearMemberSlot_00468F50(cAI_Subpack* self, uint8_t member);
// @abi 0x00468F90 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberState_00468F90(cAI_Subpack* self, uint8_t member, word_t state);
// @abi 0x00433761 eax(ecx,s0:b)
extern "C" int32_t cAI_Subpack_GetMemberState_00433761(cAI_Subpack* self, uint8_t member);
// @abi 0x00469020 eax(ecx,s0:b)
extern "C" word_t cAI_Subpack_GetMemberObjectiveSlot_00469020(cAI_Subpack* self, uint8_t member);
// @abi 0x00469030 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberNeedsReassign_00469030(cAI_Subpack* self, uint8_t member, word_t needsReassign);
// @abi 0x004690A0 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberBusyFlag_004690A0(cAI_Subpack* self, uint8_t member, word_t busy);
// @abi 0x007CB340 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_AssignMemberToObjective_007CB340(cAI_Subpack* self, uint8_t member, AiObjectiveSlot_t* slot);
// @abi 0x00469120 void(ecx,s0:b)
extern "C" void cAI_Subpack_UnassignMember_00469120(cAI_Subpack* self, uint8_t member);
// @abi 0x00469180 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearObjectiveEvaluation_00469180(cAI_Subpack* self, uint8_t index);
// @abi 0x007CB3D0 eax(ecx,s0)
extern "C" AiGoal_t* cAI_Subpack_FindGoalWithSameId_007CB3D0(cAI_Subpack* self, AiGoal_t* goal);
// @abi 0x0041E7B0 al(ecx,s0)
extern "C" uint8_t cAI_Subpack_FindObjectiveSlotByGoal_0041E7B0(cAI_Subpack* self, AiGoal_t* goal);
// @abi 0x007CB490 void(ecx,s0)
extern "C" void cAI_Subpack_UnassignMembersOfObjective_007CB490(cAI_Subpack* self, void* objective);
// @abi 0x007CB530 eax()
extern "C" AiGoal_t* cAI_Subpack_CreateDefaultGoal_007CB530();
// @abi 0x0046A9A0 void(ecx,s0)
extern "C" void cAI_Subpack_AddGoalUnchecked_0046A9A0(cAI_Subpack* self, AiGoal_t* goal);
// @abi 0x0046A800 eax(ecx)
extern "C" word_t cAI_Subpack_Shutdown_0046A800(cAI_Subpack* self);

// Returns the word at +2C. For a goal that is not its type but a flag: if set, AddGoalUnchecked gives
// the goal a scripted action objective whatever its type is.
// @abi 0x0045EC60 eax(ecx)
extern "C" word_t cAI_GoalDefinition_t_GetType_0045EC60(cAI_GoalDefinition_t* self);
// @abi 0x0045E9A0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
extern "C" word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);
// @abi 0x0045E9B0 void(ecx,s0)
extern "C" void cAI_Goal_t_SetType_0045E9B0(cAI_Goal_t* self, word_t type);

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
extern "C" word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t preset);

// ---- Helpers ----

static AiObjectiveSlot_t* ObjectiveSlots(cAI_Subpack* self)
{
    return (AiObjectiveSlot_t*)self->objectives;
}

// Stances 0 and 3 are counted together, 1 and 2 together.
static bool IsStance0Or3(int32_t stance)
{
    return stance == 0 || stance == 3;
}

// What the AI remembers for the leader who owns this subpack, or null.
static cAI_LeaderMemory_t* FindOwnerMemory(cAI_Subpack* self)
{
    cAI_LeaderMemoryManager_t* manager = &g_AiLeaderMemoryManager_006E6D80;
    int32_t leaderId = ((AIEntity_t*)self->owner)->id;
    uint8_t leader = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(manager, leaderId);
    return leader == NO_LEADER ? nullptr : manager->leaders[leader];
}

// Number of members in stance 0 or 3 (first byte) or in stance 1 or 2 (second byte).
static uint8_t* StanceCount(cAI_LeaderMemory_t* memory, int32_t stance0Or3)
{
    return &(&AT(uint8_t, memory, 0xC6))[stance0Or3 != 0 ? 0 : 1];
}

// ---- Creating objectives ----

// @fn 0x004694E0 eax()
extern "C" cAI_ObjectiveHuntEnemy* cAI_Subpack_CreateHuntEnemyObjective_004694E0()
{
    cAI_ObjectiveHuntEnemy* objective = (cAI_ObjectiveHuntEnemy*)Mem_Alloc_00580ED0(sizeof(cAI_ObjectiveHuntEnemy));
    if (objective == nullptr) {
        return nullptr;
    }
    aAI_Objective_Constructor_007BC3C0(objective);
    objective->vtable = (void**)vt_cAI_ObjectiveHuntEnemy_0063DBE4;
    objective->boundaryAlarm = 0;
    objective->ignoreBoundary = 0;
    AT(int32_t, objective, 0x22C) = 0;
    objective->investigateFound = 0;
    objective->investigateReached = 0;
    for (int i = 3; i >= 0; i--) {
        objective->lastInvestigatedPos[i] = 0.0f;
    }
    for (int i = 0; i < 4; i++) {
        AT(int32_t, (&AT(uint8_t, objective, 0x24C)), i * 4) = 0;
    }
    objective->scriptedActionActive = 0;
    AT(int32_t, objective, 0x288) = 0;
    // The header has "scriptedCriteria" here, but it is a contact info.
    AIContactInfo_t_AIContactInfo_t_00427170((AIContactInfo_t*)objective->scriptedCriteria);
    objective->followLeader = 0;
    objective->saySpottedPending = 0;
    objective->abortPending = 0;
    objective->initialised = 0;
    cAI_ObjectiveHuntEnemy_ResetFields_00464140(objective);
    return objective;
}

// @fn 0x004694F0 eax()
extern "C" cAI_ObjectiveBeBuddy* cAI_Subpack_CreateBeBuddyObjective_004694F0()
{
    cAI_ObjectiveBeBuddy* objective = (cAI_ObjectiveBeBuddy*)Mem_Alloc_00580ED0(sizeof(cAI_ObjectiveBeBuddy));
    if (objective == nullptr) {
        return nullptr;
    }
    aAI_Objective_Constructor_007BC3C0(objective);
    objective->vtable = (void**)vt_cAI_ObjectiveBeBuddy_0063DB6C;
    objective->leaderInCombat = 0;
    objective->lookFlagsState = 0;
    objective->initialised = 0;
    cAI_ObjectiveBeBuddy_ResetFields_00446510(objective);
    return objective;
}

// @fn 0x00469500 eax()
extern "C" cAI_ObjectiveIdle* cAI_Subpack_CreateIdleObjective_00469500()
{
    cAI_ObjectiveIdle* objective = (cAI_ObjectiveIdle*)Mem_Alloc_00580ED0(sizeof(cAI_ObjectiveIdle));
    if (objective == nullptr) {
        return nullptr;
    }
    aAI_Objective_Constructor_007BC3C0(objective);
    objective->vtable = (void**)vt_cAI_ObjectiveIdle_0063DC34;
    objective->flag224 = 0;
    objective->initialised = 0;
    cAI_ObjectiveIdle_ResetFields_004020C0(objective);
    return objective;
}

// @fn 0x00469510 eax()
extern "C" cAI_ObjectiveScriptedAction* cAI_Subpack_CreateScriptedActionObjective_00469510()
{
    cAI_ObjectiveScriptedAction* objective =
        (cAI_ObjectiveScriptedAction*)Mem_Alloc_00580ED0(sizeof(cAI_ObjectiveScriptedAction));
    if (objective == nullptr) {
        return nullptr;
    }
    aAI_Objective_Constructor_007BC3C0(objective);
    objective->vtable = (void**)vt_cAI_ObjectiveScriptedAction_0063DC84;
    for (int i = 3; i >= 0; i--) {
        objective->position[i] = 0.0f;
    }
    objective->hasPosition = 0;
    for (int i = 3; i >= 0; i--) {
        objective->position2[i] = 0.0f;
    }
    objective->hasPosition2 = 0;
    AT(int32_t, objective, 0xFC) = 0;
    objective->initialised = 0;
    cAI_ObjectiveScriptedAction_ResetFields_00466F30(objective);
    return objective;
}

// ---- Stance ----

// Tells a character which kind of weapon the stance of the subpack wants.
// @fn 0x00469520 void(ecx,s0)
extern "C" void cAI_Subpack_ApplyStanceToEntity_00469520(cAI_Subpack* self, AIEntity_t* entity)
{
    switch (self->stance) {
    case 0:
    case 3:
        AIEntity_t_SetDesiredWeaponKind_00420550(entity, 0);
        break;
    case 1:
    case 2:
        AIEntity_t_SetDesiredWeaponKind_00420550(entity, 1);
        break;
    }
}

// Tells every objective the new stance.
// @fn 0x00469560 void(ecx)
extern "C" void cAI_Subpack_NotifyStanceChanged_00469560(cAI_Subpack* self)
{
    if (self->objectiveCount == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        CallThis<void>(VFUNC(slot->objective, OBJECTIVE_ON_STANCE_CHANGED), slot->objective, self->stance);
        seen++;
        if (seen == self->objectiveCount) {
            return;
        }
    }
}

// ---- Members ----

// Counts one reassignment of the objective as done; after the last one no member of it is
// marked for reassignment any more.
// @fn 0x007CB570 void(ecx,s0)
extern "C" void cAI_Subpack_MarkObjectiveMembersReassign_007CB570(cAI_Subpack* self, AiObjectiveSlot_t* slot)
{
    slot->reassignCount--;
    if (slot->reassignCount != 0) {
        return;
    }
    int32_t ids[32];
    uint8_t count = aAI_EntityIDArray_CopyIds_00440F80((aAI_EntityIDArray*)slot->objective, ids);
    for (uint32_t i = 0; i < count; i++) {
        uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, ids[i]);
        cAI_Subpack_SetMemberNeedsReassign_00469030(self, member, 0);
    }
}

// Counts one more member with this kind of stance for the leader.
// @fn 0x00469630 void(ecx,s0)
extern "C" void cAI_Subpack_IncrementStanceCount_00469630(cAI_Subpack* self, int32_t stance0Or3)
{
    cAI_LeaderMemory_t* memory = FindOwnerMemory(self);
    if (memory != nullptr) {
        ++*StanceCount(memory, stance0Or3);
    }
}

// Counts one member less with this kind of stance for the leader, never below 0.
// @fn 0x00469650 void(ecx,s0)
extern "C" void cAI_Subpack_DecrementStanceCount_00469650(cAI_Subpack* self, int32_t stance0Or3)
{
    cAI_LeaderMemory_t* memory = FindOwnerMemory(self);
    if (memory != nullptr) {
        uint8_t* count = StanceCount(memory, stance0Or3);
        if (*count != 0) {
            --*count;
        }
    }
}

// Moves all members from the other stance count to this one.
// @fn 0x00469670 void(ecx,s0)
extern "C" void cAI_Subpack_MoveMembersStanceCount_00469670(cAI_Subpack* self, int32_t stance0Or3)
{
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        if (self->ids[i] != 0) {
            seen++;
            cAI_Subpack_DecrementStanceCount_00469650(self, stance0Or3 == 0);
            cAI_Subpack_IncrementStanceCount_00469630(self, stance0Or3);
        }
    }
}

// @fn 0x00469730 void(ecx,s0)
extern "C" void cAI_Subpack_AddMember_00469730(cAI_Subpack* self, int32_t entityId)
{
    uint8_t member = aAI_EntityIDArray_FindFreeSlot_00440E00(self);
    aAI_EntityIDArray_ClearId_00440D90(self, member);
    cAI_Subpack_ClearMemberSlot_00468F50(self, member);
    aAI_EntityIDArray_SetId_00440D70(self, member, entityId);
    self->count++;

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    cAI_Subpack_ApplyStanceToEntity_00469520(self, entity);
    entity->distanceOverrideA = self->entityFloat224;
    cAI_Subpack_IncrementStanceCount_00469630(self, IsStance0Or3(self->stance));
}

// @fn 0x004697B0 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveMember_004697B0(cAI_Subpack* self, int32_t entityId)
{
    uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (member == MAX_MEMBERS) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity == nullptr) {
        return;
    }
    entity->distanceOverrideA = -1.0f;

    int32_t state = cAI_Subpack_GetMemberState_00433761(self, member);
    if (state == MEMBER_ASSIGNED || state == MEMBER_IDLING) {
        cAI_Subpack_UnassignMember_00469120(self, member);
    }
    cAI_Subpack_DecrementStanceCount_00469650(self, IsStance0Or3(self->stance));
    aAI_EntityIDArray_ClearId_00440D90(self, member);
    cAI_Subpack_ClearMemberSlot_00468F50(self, member);
    self->count--;
}

// Passes the result of a member's task to the objective the member works on.
// @fn 0x00469830 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_Subpack_ForwardMessage_00469830(cAI_Subpack* self, int32_t taskId, int32_t entityId, int32_t a2,
                                                    int32_t completed)
{
    if (self->objectiveCount == 0) {
        return;
    }
    uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (member == MAX_MEMBERS) {
        return;
    }
    AiObjectiveSlot_t* slot = (AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, member);
    if (slot == nullptr || slot->objective == nullptr) {
        return;
    }
    CallThis<void>(VFUNC(slot->objective, OBJECTIVE_ON_MESSAGE), slot->objective, taskId, entityId, a2, completed);
}

// Takes a member out of the distribution of objectives, or puts it back.
// @fn 0x007CB620 void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetMemberUnavailable_007CB620(cAI_Subpack* self, int32_t entityId, int32_t available)
{
    uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (member == MAX_MEMBERS) {
        return;
    }
    int32_t state = cAI_Subpack_GetMemberState_00433761(self, member);
    if (available != 0) {
        if (state == MEMBER_UNAVAILABLE) {
            cAI_Subpack_SetMemberState_00468F90(self, member, MEMBER_FREE);
        }
    } else if (state != MEMBER_UNAVAILABLE) {
        if (state == MEMBER_ASSIGNED || state == MEMBER_IDLING) {
            cAI_Subpack_UnassignMember_00469120(self, member);
        }
        cAI_Subpack_SetMemberState_00468F90(self, member, MEMBER_UNAVAILABLE);
    }
}

// Copies the "look at" state of each member; a member that is busy with it loses its objective.
// @fn 0x007CB6E0 void(ecx)
extern "C" void cAI_Subpack_RefreshBusyFlags_007CB6E0(cAI_Subpack* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        int32_t entityId = self->ids[i];
        if (entityId == 0) {
            continue;
        }
        seen++;
        AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (entity == nullptr) {
            continue;
        }
        int32_t busy = entity->lookAtActive;
        cAI_Subpack_SetMemberBusyFlag_004690A0(self, i, busy);
        if (busy != 0 && cAI_Subpack_GetMemberState_00433761(self, i) == MEMBER_ASSIGNED) {
            cAI_Subpack_UnassignMember_00469120(self, i);
        }
    }
}

// Frees the members of objectives that have no priority or want no members now.
// @fn 0x007CB7A0 void(ecx)
extern "C" void cAI_Subpack_UnassignFromInvalidObjectives_007CB7A0(cAI_Subpack* self)
{
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        if (self->ids[i] == 0) {
            continue;
        }
        seen++;
        if (cAI_Subpack_GetMemberState_00433761(self, i) != MEMBER_ASSIGNED) {
            continue;
        }
        AiObjectiveSlot_t* slot = (AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, i);
        if (slot->priority != NO_PRIORITY && slot->maxMembers != 0) {
            continue;
        }
        cAI_Subpack_UnassignMember_00469120(self, i);
        if (slot->objective != nullptr) {
            slot->memberCount = aAI_EntityIDArray_GetCount_00440F50((aAI_EntityIDArray*)slot->objective);
        }
    }
}

// Decides how many members each objective gets: starts at the priority and urgency of the first
// sorted objective and counts both down until every member has a place.
// @fn 0x007CB880 void(ecx)
extern "C" void cAI_Subpack_DistributeMemberSlots_007CB880(cAI_Subpack* self)
{
    if (self->sortedCount == 0) {
        return;
    }
    self->distributedCount = 0;
    int32_t urgency = self->sortedObjectives[0]->urgency;
    int32_t priority = self->sortedObjectives[0]->priority;
    while (cAI_Subpack_RaiseWantedForPriority_00468E50(self, priority, urgency) != 0) {
        if (urgency != 0 && urgency != NO_PRIORITY) {
            urgency--;
        } else {
            if (priority == 0) {
                return;
            }
            priority--;
            urgency = LOWEST_URGENCY;
        }
    }
}

// Members without anything to do go to the idle objective.
// @fn 0x004D04F0 void(ecx)
extern "C" void cAI_Subpack_AssignFreeMembersToIdle_004D04F0(cAI_Subpack* self)
{
    if (self->count == 0) {
        return;
    }
    AiObjectiveSlot_t* idleSlot = nullptr;
    if (self->idleSlot != MAX_OBJECTIVES) {
        idleSlot = &ObjectiveSlots(self)[self->idleSlot];
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS; i++) {
        if (self->ids[i] == 0) {
            continue;
        }
        if (cAI_Subpack_GetMemberState_00433761(self, i) == MEMBER_FREE) {
            cAI_Subpack_AssignMemberToObjective_007CB340(self, i, idleSlot);
            cAI_Subpack_SetMemberState_00468F90(self, i, MEMBER_IDLING);
        }
        seen++;
        if (seen == self->count) {
            return;
        }
    }
}

// @fn 0x007CBA40 void(ecx)
extern "C" void cAI_Subpack_ClearAllMemberSlots_007CBA40(cAI_Subpack* self)
{
    for (uint8_t i = 0; i < MAX_MEMBERS; i++) {
        aAI_EntityIDArray_ClearId_00440D90(self, i);
        cAI_Subpack_ClearMemberSlot_00468F50(self, i);
    }
}

// ---- Objectives ----

// @fn 0x0046A070 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearObjectiveSlot_0046A070(cAI_Subpack* self, uint8_t index)
{
    AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[index];
    slot->type = GOAL_NONE;
    slot->objective = nullptr;
    slot->goal = nullptr;
    slot->finished = 0;
    cAI_Subpack_ClearObjectiveEvaluation_00469180(self, index);
}

// Shuts down and deletes the objective in this slot and its goal.
// @fn 0x0046A0B0 void(ecx,s0:b)
extern "C" void cAI_Subpack_DestroyObjectiveAt_0046A0B0(cAI_Subpack* self, uint8_t index)
{
    AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[index];
    void* objective = slot->objective;
    int32_t type = slot->type;
    CallThis<void>(VFUNC(objective, OBJECTIVE_SHUTDOWN), objective);

    AiGoal_t* goal = slot->goal;
    if (cAI_GoalDefinition_t_GetType_0045EC60((cAI_GoalDefinition_t*)goal) != 0) {
        modAI_Delete_0041BE80(objective);
    } else {
        // The types for which CreateObjectiveForType makes no objective are left out.
        switch (type) {
        case GOAL_HUNT_ENEMY:
        case 1:
        case 4:
        case 6:
        case GOAL_BE_BUDDY:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case GOAL_IDLE:
            modAI_Delete_0041BE80(objective);
            break;
        }
    }
    AiSenses_t_ClearActive_004265E6(goal);
    DeleteAIGoalData_0046A3A0(goal);
    cAI_Subpack_ClearObjectiveSlot_0046A070(self, index);
}

// Creates and initialises the objective for a type of goal.
// Like the original, crashes for the types without one (2, 3, 5, 0x10, over 0x11).
// @fn 0x0046A1C0 eax(ecx,s0)
extern "C" aAI_Objective* cAI_Subpack_CreateObjectiveForType_0046A1C0(cAI_Subpack* self, int32_t type)
{
    aAI_Objective* objective = nullptr;
    switch (type) {
    case GOAL_HUNT_ENEMY:
        objective = cAI_Subpack_CreateHuntEnemyObjective_004694E0();
        break;
    case 1:
    case 4:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        objective = cAI_Subpack_CreateScriptedActionObjective_00469510();
        break;
    case GOAL_BE_BUDDY:
        objective = cAI_Subpack_CreateBeBuddyObjective_004694F0();
        break;
    case GOAL_IDLE:
        objective = cAI_Subpack_CreateIdleObjective_00469500();
        break;
    }
    CallThis<void>(VFUNC(objective, OBJECTIVE_INIT), objective, self->owner, self);
    return objective;
}

// @fn 0x007CBA90 void(ecx)
extern "C" void cAI_Subpack_ApplyStanceToMembers_007CBA90(cAI_Subpack* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        int32_t entityId = self->ids[i];
        if (entityId == 0) {
            continue;
        }
        seen++;
        AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (entity != nullptr) {
            cAI_Subpack_ApplyStanceToEntity_00469520(self, entity);
        }
    }
}

// @fn 0x0046A290 void(ecx,s0)
extern "C" void cAI_Subpack_SetStance_0046A290(cAI_Subpack* self, int32_t stance)
{
    if (self->stance == stance) {
        return;
    }
    bool is0Or3 = IsStance0Or3(stance);
    bool kindChanged = false;
    switch (self->stance) {
    case 0:
    case 3:
        kindChanged = !is0Or3;
        break;
    case 1:
    case 2:
        kindChanged = is0Or3;
        break;
    }
    self->stance = stance;
    if (kindChanged) {
        cAI_Subpack_MoveMembersStanceCount_00469670(self, is0Or3);
        cAI_Subpack_ApplyStanceToMembers_007CBA90(self);
    }
    cAI_Subpack_NotifyStanceChanged_00469560(self);
}

// ---- Goals ----

// Removes a goal with its objective and frees the members that worked on it. The goal must be
// in the list: the original does not check for "not found".
// @fn 0x0046A180 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoal_0046A180(cAI_Subpack* self, AiGoal_t* goal)
{
    uint8_t index = cAI_Subpack_FindObjectiveSlotByGoal_0041E7B0(self, goal);
    cAI_Subpack_UnassignMembersOfObjective_007CB490(self, ObjectiveSlots(self)[index].objective);
    cAI_Subpack_DestroyObjectiveAt_0046A0B0(self, index);
    self->objectiveCount--;
}

// Removes all goals but the idle one.
// @fn 0x007CBB00 void(ecx)
extern "C" void cAI_Subpack_RemoveAllGoals_007CBB00(cAI_Subpack* self)
{
    if (self->objectiveCount == 0) {
        return;
    }
    for (uint8_t i = 0; i < MAX_OBJECTIVES; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (i != self->idleSlot && slot->type != GOAL_NONE) {
            cAI_Subpack_RemoveGoal_0046A180(self, slot->goal);
        }
    }
}

// Removes the goal that has the same id as the given one, then deletes the given one.
// @fn 0x007CBB50 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoalByName_007CBB50(cAI_Subpack* self, AiGoal_t* goal)
{
    AiGoal_t* existing = cAI_Subpack_FindGoalWithSameId_007CB3D0(self, goal);
    if (existing != nullptr) {
        cAI_Subpack_RemoveGoal_0046A180(self, existing);
    }
    AiSenses_t_ClearActive_004265E6(goal);
    DeleteAIGoalData_0046A3A0(goal);
}

// The next loops compare the goals seen so far with objectiveCount, which RemoveGoal lowers.
// So after a removal they can end before the last goal. The original has this bug too.

// @fn 0x007CBBE0 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoalsWithTarget_007CBBE0(cAI_Subpack* self, int32_t targetId)
{
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen < self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        AiGoal_t* goal = slot->goal;
        seen++;
        int32_t goalTarget = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)goal);
        if (goalTarget != 0 && goalTarget == targetId) {
            cAI_Subpack_RemoveGoal_0046A180(self, goal);
        }
    }
}

// @fn 0x007CBC90 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoalsWithBuddy_007CBC90(cAI_Subpack* self, int32_t buddyId)
{
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen < self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        AiGoal_t* goal = slot->goal;
        seen++;
        int32_t goalBuddy = (int32_t)cAI_Goal_t_GetMemberId_0045EA00((cAI_Goal_t*)goal);
        if (goalBuddy != 0 && goalBuddy == buddyId) {
            cAI_Subpack_RemoveGoal_0046A180(self, goal);
        }
    }
}

// This one tests for equality, so it can also run past the last goal, which does no harm.
// @fn 0x007CBD30 void(ecx)
extern "C" void cAI_Subpack_RemoveFinishedGoals_007CBD30(cAI_Subpack* self)
{
    if (self->objectiveCount == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen != self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        seen++;
        if (slot->finished != 0) {
            cAI_Subpack_RemoveGoal_0046A180(self, slot->goal);
        }
    }
}

// @fn 0x0046A710 void(ecx)
extern "C" void cAI_Subpack_ClearAllObjectiveSlots_0046A710(cAI_Subpack* self)
{
    for (uint8_t i = 0; i < MAX_OBJECTIVES; i++) {
        cAI_Subpack_ClearObjectiveSlot_0046A070(self, i);
    }
    self->objectiveCount = 0;
}

// @fn 0x0046A740 void(ecx)
extern "C" void cAI_Subpack_DestroyAllObjectives_0046A740(cAI_Subpack* self)
{
    for (uint8_t i = 0; i < MAX_OBJECTIVES; i++) {
        if (ObjectiveSlots(self)[i].type != GOAL_NONE) {
            cAI_Subpack_DestroyObjectiveAt_0046A0B0(self, i);
        }
    }
}

// Removes the goals about a buddy that have the flag at +2C (always a scripted action objective);
// type GOAL_NONE matches every type.
// @fn 0x004C82A0 void(ecx,s0,s1)
extern "C" void cAI_Subpack_RemoveGoalsWithBuddyOfType_004C82A0(cAI_Subpack* self, int32_t buddyId, int32_t type)
{
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen < self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        int32_t slotType = slot->type;
        if (slotType == GOAL_NONE) {
            continue;
        }
        AiGoal_t* goal = slot->goal;
        seen++;
        if (cAI_GoalDefinition_t_GetType_0045EC60((cAI_GoalDefinition_t*)goal) == 0) {
            continue;
        }
        if ((int32_t)cAI_Goal_t_GetMemberId_0045EA00((cAI_Goal_t*)goal) != buddyId) {
            continue;
        }
        if (type == GOAL_NONE || slotType == type) {
            cAI_Subpack_RemoveGoal_0046A180(self, goal);
        }
    }
}

// @fn 0x007CBDA0 void(ecx)
extern "C" void cAI_Subpack_Dtor_007CBDA0(cAI_Subpack* self)
{
    self->vtable = (void**)vt_cAI_Subpack_0063DCE4;
    if (self->active != 0) {
        cAI_Subpack_Shutdown_0046A800(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Adds a goal unless there is one with the same id. Returns 1 if it was added.
// @fn 0x0041D820 eax(ecx,s0)
extern "C" int32_t cAI_Subpack_AddGoal_0041D820(cAI_Subpack* self, AiGoal_t* goal)
{
    if (cAI_Subpack_FindGoalWithSameId_007CB3D0(self, goal) != nullptr) {
        return 0;
    }
    cAI_Subpack_AddGoalUnchecked_0046A9A0(self, goal);
    return 1;
}

// @fn 0x007CBDE0 void(ecx)
extern "C" void cAI_Subpack_AddDefaultIdleGoal_007CBDE0(cAI_Subpack* self)
{
    AiGoal_t* goal = cAI_Subpack_CreateDefaultGoal_007CB530();
    cAI_Goal_t_SetType_0045E9B0((cAI_Goal_t*)goal, GOAL_IDLE);
    cAI_Subpack_AddGoal_0041D820(self, goal);
}

// @fn 0x0046ABB0 eax(ecx,s0:b)
extern "C" cAI_Subpack* cAI_Subpack_ScalarDeletingDtor_0046ABB0(cAI_Subpack* self, uint8_t flags)
{
    cAI_Subpack_Dtor_007CBDA0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Prepares a new subpack of a leader, with only the idle goal.
// @fn 0x007CBE30 void(ecx,s0,s1)
extern "C" void cAI_Subpack_Init_007CBE30(cAI_Subpack* self, void* owner, cAI_Pack* pack)
{
    cAI_Subpack_ResetFields_00468DD0(self);
    aAI_EntityIDArray_Allocate_007BC080(self, MAX_MEMBERS);
    self->pack = pack;
    self->owner = owner;
    self->active = 1;
    cAI_Subpack_ClearAllMemberSlots_007CBA40(self);
    cAI_Subpack_ClearAllObjectiveSlots_0046A710(self);
    cAI_Subpack_AddDefaultIdleGoal_007CBDE0(self);
}

// ---- AiHearing_t ----

// Makes a character deaf: negative ends it, 0 is without a time limit, else a time preset.
// @fn 0x0046AC60 void(ecx,s0,s1:b)
extern "C" void AiHearing_t_SetDeaf_0046AC60(AiHearing_t* self, int32_t timePreset, uint8_t mode)
{
    self->deafExpiry = 0;
    if (timePreset < 0) {
        self->deaf = 0;
        return;
    }
    self->deaf = 1;
    (&AT(uint8_t, self, 0x28))[0] = mode;
    if (timePreset != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        self->deafExpiry = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(timePreset);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// Lets the character hear again when the time is over.
// @fn 0x007CBEC0 void(ecx)
extern "C" void AiHearing_t_UpdateDeafTimer_007CBEC0(AiHearing_t* self)
{
    if (self->deafExpiry == 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->deafExpiry) != 0) {
        self->deafExpiry = 0;
        self->deaf = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}
