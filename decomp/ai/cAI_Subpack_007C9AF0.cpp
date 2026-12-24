// The hunters' group logic. Four parts:
//  - cAI_ObjectiveHuntEnemy: the "watch" and "follow the leader" states of the hunt objective
//  - cAI_ObjectiveScriptedAction: taking over a goal, handing members to the controller
//  - cAI_Subpack: the main update; it rates the objectives, sorts them and spreads the members
//  - AiHearing_t: reports what was heard to the leader's memory, and plays the reaction
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiGoal_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiObjectiveSlot_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_ObjectiveScriptedAction.h"
#include "mh2/classes/cAI_Subpack.h"

enum {
    MAX_MEMBERS = 16,     // also the index returned when a member is not found
    MAX_OBJECTIVES = 20,
    NO_PRIORITY = 9,
    NO_URGENCY = 9,
    NO_LEVEL = 9,
    NO_ALERT_LEVEL = 9,
    COMMAND_CONTACT_REPORT = 0x14,
    COMMAND_SET_GOAL = 0x17,
    GOAL_NAME_LENGTH = 256,
};

// cAI_Goal_t::type, AiObjectiveSlot_t::type. The names are those GetGoalTypeName gives.
enum GoalType : int32_t {
    GOAL_HUNT_ENEMY = 0,
    GOAL_GOTO = 1,
    GOAL_GUARD = 4,
    GOAL_PATROL = 5,
    GOAL_IDLE = 0x11,
    GOAL_NONE = 0x12,  // free slot
};

// cAI_ObjectiveHuntEnemy::state, as the index of a transition test
enum HuntState : int32_t {
    HUNT_NONE = 0,
    HUNT_KILL_ENEMY = 1,
    HUNT_INVESTIGATE = 3,
    HUNT_WATCH = 5,
};

// AiSubpackMember_t::state
enum MemberState : int32_t {
    MEMBER_ASSIGNED = 0,
    MEMBER_FREE = 1,
    MEMBER_IDLING = 2,
    MEMBER_UNAVAILABLE = 3,
};

// Byte offsets in the vtable of an objective
enum ObjectiveVtable {
    OBJECTIVE_INIT = 0x04,
    OBJECTIVE_SET_GOAL = 0x1C,
    OBJECTIVE_UPDATE = 0x20,
    OBJECTIVE_GET_REMOVABLE_MEMBER = 0x24,
    OBJECTIVE_GET_REQUIRED_MEMBER = 0x28,
    OBJECTIVE_EVALUATE_STATUS = 0x30,
    OBJECTIVE_GET_MEMBER_LIMITS = 0x34,
    OBJECTIVE_REQUIRED_MEMBER_UNAVAILABLE = 0x40,
};

extern "C" {

extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint32_t g_AiFrameCounter_0075F71C;

// ---- Called functions ----

// @abi 0x0045E9A0 eax(ecx)
word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);
// @abi 0x0045EA10 eax(ecx)
word_t cAI_Goal_t_GetNode_0045EA10(cAI_Goal_t* self);
// @abi 0x0045EA50 eax(ecx)
float* cAI_Goal_t_GetPosition_0045EA50(cAI_Goal_t* self);
// @abi 0x0045EA70 eax(ecx)
word_t cAI_Goal_t_GetPath_0045EA70(cAI_Goal_t* self);
// @abi 0x0045EA90 al(ecx)
uint8_t cAI_Goal_t_GetByte5C_0045EA90(cAI_Goal_t* self);
// @abi 0x0045EAB0 eax(ecx)
word_t cAI_Goal_t_GetDistance_0045EAB0(cAI_Goal_t* self);
// @abi 0x0045EAD0 st0(ecx)
float cAI_Goal_t_GetRadius_0045EAD0(cAI_Goal_t* self);
// @abi 0x0045EAF0 eax(ecx)
word_t cAI_Goal_t_GetGuardFlag_0045EAF0(cAI_Goal_t* self);
// @abi 0x0045EB10 eax(ecx)
word_t cAI_Goal_t_GetMoveMode_0045EB10(cAI_Goal_t* self);
// Returns the word at +60: for a goal, its alert level.
// @abi 0x00425D20 eax(ecx)
word_t Sub_00425D20(void* self);
// @abi 0x0046BAC0 eax(ecx)
word_t AiGoal_t_GetType_0046BAC0(cAI_Goal_t* self);
// @abi 0x00438DE0 void(ecx,s0)
void cAI_Goal_t_GetName_00438DE0(cAI_Goal_t* self, char* name);
// @abi 0x0045EC60 eax(ecx)
word_t cAI_GoalDefinition_t_GetType_0045EC60(cAI_GoalDefinition_t* self);
// @abi 0x004305F0 void(s0,s1)
void GetGoalTypeName_004305F0(int32_t type, char* name);

// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x00427B70 void(ecx,s0)
void AITaskParams_t_SetGoal_00427B70(AITaskParams_t* self, cAI_Goal_t* goal);
// @abi 0x00427B90 eax(ecx)
cAI_Goal_t* AITaskParams_t_GetGoal_00427B90(AITaskParams_t* self);
// @abi 0x00427F10 void(ecx,s0)
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
// @abi 0x00427980 void(ecx,s0)
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427AB0 void(ecx,s0)
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427BA0 void(ecx,s0:b)
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x007AAFF0 void(s0)
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

// @abi 0x00434950 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, AIEntity_t* aiEntity);

// Creates a contact when it gets none.
// @abi 0x007BBD40 eax(s0)
AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);

// Tells whether the contact is strong enough to go from one state to another.
// @abi 0x00469360 eax(ecx,s0,s1,s2)
int32_t cAI_ObjectiveHuntEnemy_TestTransition_00469360(cAI_ObjectiveHuntEnemy* self, int32_t from, int32_t to,
                                                       AIContactInfo_t* contact);
// @abi 0x0044B510 void(ecx)
void cAI_ObjectiveHuntEnemy_StopWatchState_0044B510(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464480 void(ecx)
void cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464550 void(ecx)
void cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7D10 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x00463400 void(ecx,s0,s1)
void cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(cAI_ObjectiveHuntEnemy* self, int32_t reversePath, int32_t areaId);
// @abi 0x00465780 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C8720 eax(ecx,s0,s1,s2,s3)
int32_t cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact,
                                                       int32_t searchType, int32_t reversePath, int32_t keepMembers);
// @abi 0x007C7B30 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_AreMembersInAllowedAreas_007C7B30(cAI_ObjectiveHuntEnemy* self);
// @abi 0x0045DCC0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(cAI_ObjectiveHuntEnemy* self, word_t contact);
// @abi 0x00462ED0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_SetForceNoBoundary_00462ED0(cAI_ObjectiveHuntEnemy* self, word_t ignoreBoundary);
// Sets slotState of a member; the scripted objective shares this code.
// @abi 0x00463310 void(ecx,s0:b,s1)
void cAI_ObjectiveHuntEnemy_SetSlotState_00463310(void* self, uint8_t member, word_t state);

// @abi 0x00441240 eax(ecx)
word_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self);
// @abi 0x00441080 void(ecx,s0:b,s1)
void aAI_Objective_SetSlotState_00441080(aAI_Objective* self, uint8_t member, word_t pending);
// @abi 0x00441090 eax(ecx,s0:b)
word_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t member);
// @abi 0x004AE850 eax(ecx)
void* aAI_Objective_GetGoalPosition_004AE850(aAI_Objective* self);
// @abi 0x00440950 void(ecx,s0)
void aAI_Coordinator_AddEntity_00440950(aAI_Coordinator* self, int32_t entityId);

// @abi 0x00440DB0 al(ecx,s0)
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440F50 al(ecx)
uint8_t aAI_EntityIDArray_GetCount_00440F50(aAI_EntityIDArray* self);
// @abi 0x00440F80 al(ecx,s0)
uint8_t aAI_EntityIDArray_CopyIds_00440F80(aAI_EntityIDArray* self, int32_t* ids);
// @abi 0x004134CC eax(ecx,s0)
int32_t aAI_EntityIDArray_Contains_004134CC(aAI_EntityIDArray* self, int32_t entityId);

// @abi 0x00420A90 void(ecx,s0)
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
// @abi 0x00421130 void(ecx,s0)
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
// @abi 0x00421170 eax(ecx)
word_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self);
// @abi 0x00421F30 eax(ecx,s0)
int32_t AIEntity_t_IsEnemyVisible_00421F30(AIEntity_t* self, int32_t enemyId);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);

// @abi 0x00433761 eax(ecx,s0:b)
int32_t cAI_Subpack_GetMemberState_00433761(cAI_Subpack* self, uint8_t member);
// @abi 0x00468A80 eax(ecx)
word_t cAI_Subpack_GetIdleValueC_00468A80(cAI_Subpack* self);
// @abi 0x00469020 eax(ecx,s0:b)
word_t cAI_Subpack_GetMemberObjectiveSlot_00469020(cAI_Subpack* self, uint8_t member);
// @abi 0x00469030 void(ecx,s0:b,s1)
void cAI_Subpack_SetMemberNeedsReassign_00469030(cAI_Subpack* self, uint8_t member, word_t needsReassign);
// @abi 0x00469050 eax(ecx,s0:b)
word_t cAI_Subpack_GetMemberNeedsReassign_00469050(cAI_Subpack* self, uint8_t member);
// @abi 0x00469070 void(ecx,s0:b,s1)
void cAI_Subpack_SetMemberDisabledFlag_00469070(cAI_Subpack* self, uint8_t member, word_t disabled);
// @abi 0x00469090 eax(ecx,s0:b)
word_t cAI_Subpack_GetMemberDisabledFlag_00469090(cAI_Subpack* self, uint8_t member);
// @abi 0x004690C0 eax(ecx,s0:b)
word_t cAI_Subpack_GetMemberBusyFlag_004690C0(cAI_Subpack* self, uint8_t member);
// @abi 0x00469120 void(ecx,s0:b)
void cAI_Subpack_UnassignMember_00469120(cAI_Subpack* self, uint8_t member);
// @abi 0x00469180 void(ecx,s0:b)
void cAI_Subpack_ClearObjectiveEvaluation_00469180(cAI_Subpack* self, uint8_t index);
// @abi 0x007CB340 void(ecx,s0:b,s1)
void cAI_Subpack_AssignMemberToObjective_007CB340(cAI_Subpack* self, uint8_t member, AiObjectiveSlot_t* slot);
// @abi 0x007CB570 void(ecx,s0)
void cAI_Subpack_MarkObjectiveMembersReassign_007CB570(cAI_Subpack* self, AiObjectiveSlot_t* slot);
// @abi 0x007CB6E0 void(ecx)
void cAI_Subpack_RefreshBusyFlags_007CB6E0(cAI_Subpack* self);
// @abi 0x007CB7A0 void(ecx)
void cAI_Subpack_UnassignFromInvalidObjectives_007CB7A0(cAI_Subpack* self);
// @abi 0x007CB880 void(ecx)
void cAI_Subpack_DistributeMemberSlots_007CB880(cAI_Subpack* self);
// @abi 0x007CBD30 void(ecx)
void cAI_Subpack_RemoveFinishedGoals_007CBD30(cAI_Subpack* self);
// @abi 0x004D04F0 void(ecx)
void cAI_Subpack_AssignFreeMembersToIdle_004D04F0(cAI_Subpack* self);
// @abi 0x004692B0 al(ecx)
uint8_t cAI_Subpack_FindFreeObjectiveSlot_004692B0(cAI_Subpack* self);
// @abi 0x0046A070 void(ecx,s0:b)
void cAI_Subpack_ClearObjectiveSlot_0046A070(cAI_Subpack* self, uint8_t index);
// @abi 0x004C82A0 void(ecx,s0,s1)
void cAI_Subpack_RemoveGoalsWithBuddyOfType_004C82A0(cAI_Subpack* self, int32_t buddyId, int32_t type);
// @abi 0x00469510 eax()
cAI_ObjectiveScriptedAction* cAI_Subpack_CreateScriptedActionObjective_00469510();
// @abi 0x0046A1C0 eax(ecx,s0)
aAI_Objective* cAI_Subpack_CreateObjectiveForType_0046A1C0(cAI_Subpack* self, int32_t type);

// @abi 0x0046B0F0 void(ecx)
void AiHearing_t_ClearPendingSound_0046B0F0(AiHearing_t* self);

// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x0049D170 void(s0)
void DropPointToGround_0049D170(Vec4* point);
// @abi 0x00416420 eax(s0,s1,s2:b)
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);

}  // extern "C"

static inline AiObjectiveSlot_t* ObjectiveSlots(cAI_Subpack* self)
{
    return (AiObjectiveSlot_t*)self->objectives;
}

// ---- cAI_ObjectiveHuntEnemy ----

// One step of the "watch" state: attack, investigate or, when the watch is over, search.
// @fn 0x007C9AF0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateWatch_007C9AF0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact)
{
    // The field called pack holds the leader's AIEntity_t.
    int32_t leaderId = ((AIEntity_t*)self->pack)->id;
    int32_t enemyId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
    if (cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId) == 0) {
        cAI_ObjectiveHuntEnemy_StopWatchState_0044B510(self);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_NONE, HUNT_KILL_ENEMY, contact) != 0) {
        cAI_ObjectiveHuntEnemy_StopWatchState_0044B510(self);
        cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(self, contact);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_WATCH, HUNT_INVESTIGATE, contact) != 0) {
        cAI_ObjectiveHuntEnemy_StopWatchState_0044B510(self);
        cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(self, contact);
        return;
    }
    if (aAI_Objective_TakeDirty_00441240(self) != 0) {
        cAI_ObjectiveHuntEnemy_StopWatchState_0044B510(self);
        AIContactInfo_t* searchContact = AllocFactIfNull_007BBD40(nullptr);
        searchContact->node = AT(GraphNode_t*, self, 0x270);  // the node that was watched
        int32_t searchType = (int32_t)cAI_Subpack_GetIdleValueC_00468A80(self->subpack);
        cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(self, searchContact, searchType, 1, 0);
        AIContactInfo_t_ClearValid_00427130(searchContact);
        DeleteAIContactInfo_004AF830(searchContact);
    }
}

// One step of the "follow the leader" state: attack, investigate, stop when no longer asked to
// follow, or go over to guarding the boundary once the members are in their areas.
// @fn 0x007CA7F0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateFollowLeader_007CA7F0(cAI_ObjectiveHuntEnemy* self,
                                                                   AIContactInfo_t* contact)
{
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_NONE, HUNT_KILL_ENEMY, contact) != 0) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(self, contact);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_NONE, HUNT_INVESTIGATE, contact) != 0) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(self, contact);
        return;
    }
    if (self->followLeader == 0) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    } else if (cAI_ObjectiveHuntEnemy_AreMembersInAllowedAreas_007C7B30(self) != 0) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(self, (word_t)contact);
    }
}

// ---- cAI_ObjectiveScriptedAction ----

static void CopyPosition(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

// Takes the goal out of a "set goal" command, copies what its type needs, and deletes the command.
// @fn 0x00466B50 void(ecx,s0)
extern "C" void cAI_ObjectiveScriptedAction_SetGoal_00466B50(cAI_ObjectiveScriptedAction* self, AITaskParams_t* params)
{
    char typeName[128];  // filled in, never used

    cAI_Goal_t* goal = AITaskParams_t_GetGoal_00427B90(params);
    self->goal = goal;
    int32_t type = (int32_t)AiGoal_t_GetType_0046BAC0(goal);

    switch (type) {
        case 1:
        case 2:
        case 4:
        case 6:
        case 11:
            self->node = (void*)cAI_Goal_t_GetNode_0045EA10((cAI_Goal_t*)self->goal);
            GetGoalTypeName_004305F0(type, typeName);
            break;
        case 3:
        case 8:
        case 9:
        case 13:
        case 14:
        case 15:
            self->targetId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
            GetGoalTypeName_004305F0(type, typeName);
            break;
        case GOAL_PATROL:
            AT(void*, self, 0xD4) = (void*)cAI_Goal_t_GetPath_0045EA70((cAI_Goal_t*)self->goal);
            GetGoalTypeName_004305F0(type, typeName);
            break;
        case 10:
            self->targetId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
            GetGoalTypeName_004305F0(type, typeName);
            self->node = (void*)cAI_Goal_t_GetNode_0045EA10((cAI_Goal_t*)self->goal);
            GetGoalTypeName_004305F0(type, typeName);
            break;
        case 12:
            self->node = (void*)cAI_Goal_t_GetNode_0045EA10((cAI_Goal_t*)self->goal);
            break;
        default:
            break;
    }

    const float* position = cAI_Goal_t_GetPosition_0045EA50((cAI_Goal_t*)self->goal);
    if (position != nullptr) {
        CopyPosition(self->position, position);
        self->hasPosition = 1;
    }
    if (type == 12 && self->hasPosition == 0) {
        return;  // the original does not delete the command here
    }

    int32_t priority = (int32_t)Sub_00425D20(self->goal);
    if (priority != NO_ALERT_LEVEL) {
        self->priority = priority;
    }
    uint8_t maxMembers = cAI_Goal_t_GetByte5C_0045EA90((cAI_Goal_t*)self->goal);
    if (maxMembers != 0) {
        self->minMembers = 1;
        self->maxMembers = maxMembers;
    }

    if (type == 6) {
        AT(int32_t, self, 0xD8) = (int32_t)cAI_Goal_t_GetDistance_0045EAB0((cAI_Goal_t*)self->goal);
    } else if (type == 15) {
        AT(int32_t, self, 0x100) = (int32_t)cAI_Goal_t_GetDistance_0045EAB0((cAI_Goal_t*)self->goal);
    }

    switch (type) {
        case 1:
        case 6:
        case 8:
        case 9:
        case 14:
            self->radius = cAI_Goal_t_GetRadius_0045EAD0((cAI_Goal_t*)self->goal);
            break;
        case 4:
        case 10:
        case 13:
            self->radius = cAI_Goal_t_GetRadius_0045EAD0((cAI_Goal_t*)self->goal);
            AT(float, self, 0xE0) = (float)(int32_t)cAI_Goal_t_GetDistance_0045EAB0((cAI_Goal_t*)self->goal);
            break;
        default:
            break;
    }

    if (type == GOAL_GOTO) {
        AT(int32_t, self, 0xE4) = (int32_t)cAI_Goal_t_GetMoveMode_0045EB10((cAI_Goal_t*)self->goal);
    }

    position = cAI_Goal_t_GetPosition_0045EA50((cAI_Goal_t*)self->goal);
    if (type == GOAL_GUARD) {
        if (position != nullptr) {
            CopyPosition(self->position2, position);
            self->hasPosition2 = 1;
        }
        AT(int32_t, self, 0xFC) = (int32_t)cAI_Goal_t_GetGuardFlag_0045EAF0((cAI_Goal_t*)self->goal);
        if (self->minMembers == 0 && self->maxMembers == 0) {
            self->minMembers = 1;
            self->maxMembers = 0x7F;
        }
    }

    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// Hands the members that are still pending to the running controller.
// @fn 0x007CAA70 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_UpdateMembers_007CAA70(cAI_ObjectiveScriptedAction* self)
{
    if (self->state == 0 || self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS; i++) {
        int32_t id = self->ids[i];
        if (id == 0) {
            continue;
        }
        if (aAI_Objective_GetSlotState_00441090(self, i) == 1) {
            aAI_Coordinator_AddEntity_00440950((aAI_Coordinator*)self->controller, id);
            aAI_Objective_SetSlotState_00441080(self, i, 0);
            cAI_ObjectiveHuntEnemy_SetSlotState_00463310(self, i, self->state);

            AIEntity_t* entity = g_AiEntities_006E5B74[id];
            if ((self->state == 1 || self->state == 12) && self->priority != NO_PRIORITY && self->priority > 2 &&
                entity != nullptr) {
                AIEntity_t_CancelSpeechWithAnim_00420A90(entity, 10);
                AIEntity_t_CancelSpeechWithAnim_00420A90(entity, 11);
            }
            // goal +74 comes from valueB8 of the goal's definition
            if (AT(int32_t, self->goal, 0x74) != 0 && self->state == 1 && entity != nullptr) {
                AIEntity_t_SetAlertState_00421130(entity, 0);
            }
        }
        seen++;
        if (seen == self->count) {
            return;
        }
    }
}

// ---- cAI_Subpack ----

// Tells whether the subpack has a goal with this name.
// @fn 0x007CB1F0 eax(ecx,s0)
extern "C" int32_t cAI_Subpack_FindGoalByName_007CB1F0(cAI_Subpack* self, const char* name)
{
    char goalName[GOAL_NAME_LENGTH];
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen != self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        seen++;
        cAI_Goal_t_GetName_00438DE0((cAI_Goal_t*)slot->goal, goalName);
        if (strcmp(goalName, name) == 0) {
            return 1;
        }
    }
    return 0;
}

// 0 for no urgency, otherwise urgency + 1
static uint8_t UrgencyRank(const AiObjectiveSlot_t* slot)
{
    return slot->urgency == NO_URGENCY ? 0 : (uint8_t)(slot->urgency + 1);
}

// The sort order of objectives: priority, urgency, hunts, a required member, more members,
// a higher minimum. With everything equal the new one goes first.
static bool GoesBefore(const AiObjectiveSlot_t* slot, const AiObjectiveSlot_t* other)
{
    if (slot->priority != other->priority) {
        return slot->priority > other->priority;
    }
    uint8_t urgency = UrgencyRank(slot);
    uint8_t otherUrgency = UrgencyRank(other);
    if (urgency != otherUrgency) {
        return urgency > otherUrgency;
    }
    bool isHunt = slot->type == GOAL_HUNT_ENEMY;
    if (isHunt != (other->type == GOAL_HUNT_ENEMY)) {
        return isHunt;
    }
    bool hasRequiredMember = slot->requiredMemberId != 0;
    if (hasRequiredMember != (other->requiredMemberId != 0)) {
        return hasRequiredMember;
    }
    if (slot->memberCount != other->memberCount) {
        return slot->memberCount > other->memberCount;
    }
    return slot->minMembers >= other->minMembers;
}

// Puts an objective at its place in the sorted list.
// @fn 0x0044CA50 void(ecx,s0:b)
extern "C" void cAI_Subpack_InsertSortedObjective_0044CA50(cAI_Subpack* self, uint8_t index)
{
    AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[index];
    if (self->sortedCount == 0) {
        self->sortedObjectives[0] = slot;
        self->sortedCount = 1;
        return;
    }

    uint8_t position = 0;
    while (position < self->sortedCount && !GoesBefore(slot, self->sortedObjectives[position])) {
        position++;
    }
    for (int32_t i = (int8_t)self->sortedCount; i > position; i--) {
        self->sortedObjectives[i] = self->sortedObjectives[i - 1];
    }
    self->sortedObjectives[position] = slot;
    self->sortedCount++;
}

// Members under script control are disabled. Takes a disabled member off its objective; an idling
// one only when the script control has just begun and uses a weapon.
// @fn 0x00465510 void(ecx)
extern "C" void cAI_Subpack_RefreshDisabledFlags_00465510(cAI_Subpack* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        int32_t id = self->ids[i];
        if (id == 0) {
            continue;
        }
        AIEntity_t* entity = g_AiEntities_006E5B74[id];
        seen++;
        if (entity == nullptr) {
            continue;
        }
        bool wasDisabled = cAI_Subpack_GetMemberDisabledFlag_00469090(self, i) != 0;
        int32_t disabled = entity->idleScripted;
        cAI_Subpack_SetMemberDisabledFlag_00469070(self, i, disabled);
        if (disabled == 0) {
            continue;
        }
        int32_t state = cAI_Subpack_GetMemberState_00433761(self, i);
        if ((!wasDisabled && state == MEMBER_IDLING && entity->idleScriptedWeapon != 0) || state == MEMBER_ASSIGNED) {
            cAI_Subpack_UnassignMember_00469120(self, i);
        }
    }
}

// Rebuilds the sorted list from the objectives that can take members now.
// @fn 0x00469AC0 void(ecx)
extern "C" void cAI_Subpack_SortObjectives_00469AC0(cAI_Subpack* self)
{
    for (int32_t i = 0; i < MAX_OBJECTIVES; i++) {
        self->sortedObjectives[i] = nullptr;
    }
    self->sortedCount = 0;

    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen != self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        seen++;
        if (slot->priority == NO_PRIORITY || slot->urgency == NO_URGENCY || slot->maxMembers == 0) {
            continue;
        }
        if (slot->requiredMemberId == 0 || aAI_EntityIDArray_Contains_004134CC(self, slot->requiredMemberId) != 0) {
            cAI_Subpack_InsertSortedObjective_0044CA50(self, i);
        }
    }
}

// Takes members that are still marked for reassignment off objectives that have too many.
// @fn 0x00469CE0 void(ecx)
extern "C" void cAI_Subpack_ReassignMarkedMembers_00469CE0(cAI_Subpack* self)
{
    // Hunts first: each names the member it gives up.
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen != self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        seen++;
        if (slot->type != GOAL_HUNT_ENEMY || slot->reassignCount == 0 || slot->objective == nullptr) {
            continue;
        }
        int32_t memberId = CallThis<int32_t>(VFUNC(slot->objective, OBJECTIVE_GET_REMOVABLE_MEMBER), slot->objective);
        uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, memberId);
        if (cAI_Subpack_GetMemberNeedsReassign_00469050(self, member) == 0) {
            break;  // the original ends the whole loop here
        }
        cAI_Subpack_SetMemberNeedsReassign_00469030(self, member, 0);
        cAI_Subpack_MarkObjectiveMembersReassign_007CB570(self, slot);
        cAI_Subpack_UnassignMember_00469120(self, member);
    }

    seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        if (self->ids[i] == 0) {
            continue;
        }
        seen++;
        if (cAI_Subpack_GetMemberNeedsReassign_00469050(self, i) == 0) {
            continue;
        }
        cAI_Subpack_SetMemberNeedsReassign_00469030(self, i, 0);
        AiObjectiveSlot_t* slot = (AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, i);
        if (slot == nullptr) {
            continue;
        }
        cAI_Subpack_MarkObjectiveMembersReassign_007CB570(self, slot);
        if (slot->memberCount > slot->maxMembers) {
            cAI_Subpack_UnassignMember_00469120(self, i);
        }
    }
}

// Tells whether a member may move to the objective at sortedIndex: it must be available, and
// not busy with an objective of the same or a higher place in the sorted list.
// @fn 0x007CB920 eax(ecx,s0,s1:b)
extern "C" int32_t cAI_Subpack_CanMemberTakeObjective_007CB920(cAI_Subpack* self, int32_t memberId,
                                                               uint8_t sortedIndex)
{
    uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, memberId);
    if (cAI_Subpack_GetMemberDisabledFlag_00469090(self, member) != 0 ||
        cAI_Subpack_GetMemberBusyFlag_004690C0(self, member) != 0) {
        return 0;
    }
    int32_t state = cAI_Subpack_GetMemberState_00433761(self, member);
    if (state == MEMBER_UNAVAILABLE) {
        return 0;
    }
    if (state == MEMBER_FREE || state == MEMBER_IDLING) {
        return 1;
    }
    if (cAI_Subpack_GetMemberNeedsReassign_00469050(self, member) != 0) {
        return 1;
    }
    uint8_t sortedCount = self->sortedCount;
    for (uint8_t i = 0; i < sortedCount && i <= sortedIndex; i++) {
        AiObjectiveSlot_t* slot = (AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, member);
        if (slot == self->sortedObjectives[i]) {
            return 0;
        }
    }
    return 1;
}

// Finds the available member nearest to the position; MAX_MEMBERS when there is none.
// @fn 0x00469E90 al(ecx,s0,s1,s2)
extern "C" uint8_t cAI_Subpack_FindNearestAvailableMember_00469E90(cAI_Subpack* self, const Vec3* position,
                                                                   int32_t mustSeeEnemy, int32_t enemyId)
{
    float bestDistance = -1.0f;
    uint8_t best = MAX_MEMBERS;
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
        int32_t id = self->ids[i];
        if (id == 0) {
            continue;
        }
        seen++;
        if (cAI_Subpack_GetMemberDisabledFlag_00469090(self, i) != 0 ||
            cAI_Subpack_GetMemberBusyFlag_004690C0(self, i) != 0) {
            continue;
        }
        int32_t state = cAI_Subpack_GetMemberState_00433761(self, i);
        if (state == MEMBER_UNAVAILABLE) {
            continue;
        }
        if (state == MEMBER_ASSIGNED && cAI_Subpack_GetMemberNeedsReassign_00469050(self, i) == 0) {
            continue;
        }
        AIEntity_t* entity = g_AiEntities_006E5B74[id];
        if (mustSeeEnemy != 0 && AIEntity_t_IsEnemyVisible_00421F30(entity, enemyId) == 0) {
            continue;
        }
        const Vec3* memberPosition = nullptr;
        CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
        if (ped != nullptr) {
            uint8_t* frame = AT(uint8_t*, ped->clump, 0);
            memberPosition = &AT(const Vec3, frame, 0x70);
        }
        float distance = Vec3DistanceSquared_00415C60(position, memberPosition);
        if (best == MAX_MEMBERS || bestDistance > distance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

// Marks all members of objectives that have more of them than they should get. The idle
// objective is left alone.
static void MarkSurplusMembers(cAI_Subpack* self)
{
    int32_t ids[32];
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen != self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        seen++;
        if (i == self->idleSlot || slot->memberCount <= slot->wantedMembers) {
            continue;
        }
        slot->reassignCount = slot->memberCount - slot->wantedMembers;
        uint8_t idCount = aAI_EntityIDArray_CopyIds_00440F80((aAI_EntityIDArray*)slot->objective, ids);
        for (int32_t k = 0; k < idCount; k++) {
            uint8_t member = aAI_EntityIDArray_FindSlot_00440DB0(self, ids[k]);
            cAI_Subpack_SetMemberNeedsReassign_00469030(self, member, 1);
        }
    }
}

// Asks every objective for its priority, urgency, required member and member limits, then
// sorts them and decides how many members each should have.
// @fn 0x0046A4D0 void(ecx)
extern "C" void cAI_Subpack_EvaluateObjectives_0046A4D0(cAI_Subpack* self)
{
    if (self->objectiveCount == 0 || self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_OBJECTIVES && seen != self->objectiveCount; i++) {
        AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[i];
        if (slot->type == GOAL_NONE) {
            continue;
        }
        seen++;
        aAI_Objective* objective = (aAI_Objective*)slot->objective;
        cAI_Subpack_ClearObjectiveEvaluation_00469180(self, i);

        int32_t urgency = NO_URGENCY;
        int32_t priority = CallThis<int32_t>(VFUNC(objective, OBJECTIVE_EVALUATE_STATUS), objective, &urgency);
        slot->urgency = urgency;
        slot->priority = priority;
        slot->requiredMemberId = CallThis<int32_t>(VFUNC(objective, OBJECTIVE_GET_REQUIRED_MEMBER), objective);
        slot->memberCount = aAI_EntityIDArray_GetCount_00440F50(objective);

        uint8_t minMembers = 0;
        uint8_t maxMembers = 0;
        CallThis<void>(VFUNC(objective, OBJECTIVE_GET_MEMBER_LIMITS), objective, &minMembers, &maxMembers);
        // With a required member the original sets both limits to 1, but only after storing them
        // here, so that has no effect.
        slot->minMembers = minMembers;
        slot->maxMembers = maxMembers;

        if (slot->type == GOAL_HUNT_ENEMY && priority != NO_PRIORITY) {
            slot->targetId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)slot->goal);
        }
    }
    cAI_Subpack_UnassignFromInvalidObjectives_007CB7A0(self);
    cAI_Subpack_SortObjectives_00469AC0(self);
    cAI_Subpack_DistributeMemberSlots_007CB880(self);
    MarkSurplusMembers(self);
}

// Gives the objective one more member: the one it requires, or the nearest available.
// Returns 0 when there is nobody.
// @fn 0x0046A610 eax(ecx,s0,s1:b)
extern "C" int32_t cAI_Subpack_FillObjectiveMember_0046A610(cAI_Subpack* self, AiObjectiveSlot_t* slot,
                                                            uint8_t sortedIndex)
{
    int32_t requiredId = slot->requiredMemberId;
    aAI_Objective* objective = (aAI_Objective*)slot->objective;
    uint8_t member;
    if (requiredId != 0) {
        if (cAI_Subpack_CanMemberTakeObjective_007CB920(self, requiredId, sortedIndex) == 0) {
            CallThis<void>(VFUNC(objective, OBJECTIVE_REQUIRED_MEMBER_UNAVAILABLE), objective);
            return 0;
        }
        member = aAI_EntityIDArray_FindSlot_00440DB0(self, requiredId);
    } else {
        const Vec3* position = (const Vec3*)aAI_Objective_GetGoalPosition_004AE850(objective);
        int32_t mustSeeEnemy = 0;
        int32_t enemyId = 0;
        if (slot->type == GOAL_HUNT_ENEMY) {
            mustSeeEnemy = ((cAI_ObjectiveHuntEnemy*)slot->objective)->followLeader == 0;
            enemyId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)slot->goal);
        }
        member = cAI_Subpack_FindNearestAvailableMember_00469E90(self, position, mustSeeEnemy, enemyId);
        if (member == MAX_MEMBERS) {
            return 0;
        }
    }

    int32_t state = cAI_Subpack_GetMemberState_00433761(self, member);
    if (state == MEMBER_ASSIGNED) {
        if (cAI_Subpack_GetMemberNeedsReassign_00469050(self, member) != 0) {
            cAI_Subpack_SetMemberNeedsReassign_00469030(self, member, 0);
            cAI_Subpack_MarkObjectiveMembersReassign_007CB570(
                self, (AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, member));
        }
        cAI_Subpack_UnassignMember_00469120(self, member);
    } else if (state == MEMBER_IDLING) {
        cAI_Subpack_UnassignMember_00469120(self, member);
    }
    cAI_Subpack_AssignMemberToObjective_007CB340(self, member, slot);
    slot->memberCount = aAI_EntityIDArray_GetCount_00440F50(objective);
    return 1;
}

// Fills the objectives in sorted order up to the wanted number of members. Places that could
// not be filled are then given to objectives that can keep or take more.
// @fn 0x0046A820 void(ecx)
extern "C" void cAI_Subpack_AssignMembersToObjectives_0046A820(cAI_Subpack* self)
{
    if (self->count == 0 || self->sortedCount == 0) {
        return;
    }
    int32_t unfilled = 0;
    for (uint8_t i = 0; i < self->sortedCount; i++) {
        AiObjectiveSlot_t* slot = self->sortedObjectives[i];
        if (slot->wantedMembers == 0) {
            break;
        }
        while (slot->wantedMembers > slot->memberCount) {
            if (cAI_Subpack_FillObjectiveMember_0046A610(self, slot, i) == 0) {
                unfilled += slot->wantedMembers - slot->memberCount;
                break;
            }
        }
    }
    if (unfilled == 0) {
        return;
    }

    for (uint8_t i = 0; i < self->sortedCount; i++) {
        AiObjectiveSlot_t* slot = self->sortedObjectives[i];
        uint8_t memberCount = slot->memberCount;

        // Keep members that were marked to leave.
        uint8_t seen = 0;
        uint8_t found = 0;
        for (uint8_t member = 0; member < MAX_MEMBERS && found != memberCount && seen != self->count; member++) {
            if (self->ids[member] == 0) {
                continue;
            }
            seen++;
            if ((AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, member) != slot) {
                continue;
            }
            found++;
            if (cAI_Subpack_GetMemberNeedsReassign_00469050(self, member) != 0) {
                cAI_Subpack_SetMemberNeedsReassign_00469030(self, member, 0);
                cAI_Subpack_MarkObjectiveMembersReassign_007CB570(self, slot);
                unfilled--;
                if (unfilled == 0) {
                    return;
                }
            }
        }

        while (slot->memberCount < slot->maxMembers) {
            if (cAI_Subpack_FillObjectiveMember_0046A610(self, slot, i) == 0) {
                break;
            }
            unfilled--;
            if (unfilled == 0) {
                return;
            }
        }
    }
}

// Creates the objective for a goal and stores both in a free slot.
// @fn 0x0046A9A0 void(ecx,s0)
extern "C" void cAI_Subpack_AddGoalUnchecked_0046A9A0(cAI_Subpack* self, cAI_Goal_t* goal)
{
    uint8_t index = cAI_Subpack_FindFreeObjectiveSlot_004692B0(self);
    cAI_Subpack_ClearObjectiveSlot_0046A070(self, index);
    AITaskParams_t* params = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_SET_GOAL);
    AITaskParams_t_SetGoal_00427B70(params, goal);

    aAI_Objective* objective;
    // The getter is shared with cAI_GoalDefinition_t; here it reads the same offset of the goal.
    if (cAI_GoalDefinition_t_GetType_0045EC60((cAI_GoalDefinition_t*)goal) != 0) {
        int32_t memberId = (int32_t)cAI_Goal_t_GetMemberId_0045EA00(goal);
        if (memberId != 0) {
            cAI_Subpack_RemoveGoalsWithBuddyOfType_004C82A0(self, memberId, GOAL_NONE);
        }
        objective = cAI_Subpack_CreateScriptedActionObjective_00469510();
        CallThis<void>(VFUNC(objective, OBJECTIVE_INIT), objective, self->owner, self);
    } else {
        objective = cAI_Subpack_CreateObjectiveForType_0046A1C0(self, (int32_t)AiGoal_t_GetType_0046BAC0(goal));
    }
    CallThis<void>(VFUNC(objective, OBJECTIVE_SET_GOAL), objective, params);

    AiObjectiveSlot_t* slot = &ObjectiveSlots(self)[index];
    slot->type = (int32_t)AiGoal_t_GetType_0046BAC0(goal);
    slot->goal = (AiGoal_t*)goal;
    slot->objective = objective;
    self->objectiveCount++;

    if (AiGoal_t_GetType_0046BAC0(goal) == GOAL_IDLE) {
        self->idleSlot = index;
        return;
    }
    if (AiGoal_t_GetType_0046BAC0(goal) == GOAL_HUNT_ENEMY) {
        cAI_ObjectiveHuntEnemy* hunt = (cAI_ObjectiveHuntEnemy*)objective;
        cAI_ObjectiveHuntEnemy_SetForceNoBoundary_00462ED0(hunt, self->ignoreBoundary);
        hunt->boundaryDistance = self->boundaryDistance;
    }
}

static void UpdateObjectives(cAI_Subpack* self)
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
        CallThis<void>(VFUNC(slot->objective, OBJECTIVE_UPDATE), slot->objective);
        seen++;
        if (seen == self->objectiveCount) {
            return;
        }
    }
}

// The subpack's main update: spreads the members over the objectives and runs each objective.
// @fn 0x0046AAC0 void(ecx)
extern "C" void cAI_Subpack_Update_0046AAC0(cAI_Subpack* self)
{
    if (self->count != 0) {
        uint8_t seen = 0;
        for (uint8_t i = 0; i < MAX_MEMBERS && seen != self->count; i++) {
            if (self->ids[i] != 0) {
                seen++;
                cAI_Subpack_SetMemberNeedsReassign_00469030(self, i, 0);
            }
        }
        cAI_Subpack_RemoveFinishedGoals_007CBD30(self);
        cAI_Subpack_RefreshDisabledFlags_00465510(self);
        cAI_Subpack_RefreshBusyFlags_007CB6E0(self);
        cAI_Subpack_EvaluateObjectives_0046A4D0(self);
        cAI_Subpack_AssignMembersToObjectives_0046A820(self);
        cAI_Subpack_ReassignMarkedMembers_00469CE0(self);
        cAI_Subpack_AssignFreeMembersToIdle_004D04F0(self);
    }
    UpdateObjectives(self);
}

// ---- AiHearing_t ----

// Triggers the character's "heard something" events. A louder level triggers its own event and
// the general ones of the levels below it.
// @fn 0x0046E1B0 void(ecx,s0)
extern "C" void AiHearing_t_PlayHeardReaction_0046E1B0(AiHearing_t* self, int32_t level)
{
    if (level == NO_LEVEL) {
        return;
    }
    CEntity* entity =
        cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, (AIEntity_t*)self->entity);
    switch (level) {
        case 4:
        case 3:
            TriggerEntityEvent_005DFCC0(entity, level == 4 ? 0x2F : 0x30);
            TriggerEntityEvent_005DFCC0(entity, 0x31);
            TriggerEntityEvent_005DFCC0(entity, 0x33);
            TriggerEntityEvent_005DFCC0(entity, 0x35);
            TriggerEntityEvent_005DFCC0(entity, 0x37);
            break;
        case 2:
            TriggerEntityEvent_005DFCC0(entity, 0x32);
            TriggerEntityEvent_005DFCC0(entity, 0x33);
            TriggerEntityEvent_005DFCC0(entity, 0x35);
            TriggerEntityEvent_005DFCC0(entity, 0x37);
            break;
        case 1:
            TriggerEntityEvent_005DFCC0(entity, 0x34);
            TriggerEntityEvent_005DFCC0(entity, 0x35);
            TriggerEntityEvent_005DFCC0(entity, 0x37);
            break;
        case 0:
            TriggerEntityEvent_005DFCC0(entity, 0x36);
            TriggerEntityEvent_005DFCC0(entity, 0x37);
            break;
        default:
            break;
    }
}

// This character heard another one that is on alert or being executed: reports where the enemy
// is to the leader's memory.
// @fn 0x004B5750 void(ecx,s0,s1)
extern "C" void AiHearing_t_ReportHeardEntity_004B5750(AiHearing_t* self, int32_t heardId, int32_t enemyId)
{
    int32_t ownId = ((AIEntity_t*)self->entity)->id;
    if (ownId == 0 || heardId == ownId) {
        return;
    }
    AIEntity_t* heard = g_AiEntities_006E5B74[heardId];
    if (heard == nullptr) {
        return;
    }
    int32_t beingExecuted = heard->beingExecuted;
    if (AIEntity_t_IsInAlertState3_00421170(heard) == 0 && beingExecuted == 0) {
        return;
    }
    if (AIEntity_t_IsInAlertState3_00421170((AIEntity_t*)self->entity) != 0) {
        return;
    }
    int32_t leaderId = ((AIEntity_t*)self->entity)->leaderId;
    if (leaderId == 0) {
        return;
    }
    // Somebody of the same leader has reported it already, unless he is being executed.
    if (beingExecuted == 0 && leaderId == heard->leaderId) {
        return;
    }
    if (cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId) == 0) {
        return;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (enemy == nullptr) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(enemy);
    if (node == nullptr) {
        return;
    }
    Vec3* position = AIEntity_t_GetPosition_0041D3F0(enemy);
    if (position == nullptr) {
        return;
    }

    AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_CONTACT_REPORT);
    AITaskParams_t_SetSenseKind_00427F10(report, 0);
    AITaskParams_t_SetContactLevel_00427980(report, 3);
    AITaskParams_t_SetNode_004272B0(report, node);
    AITaskParams_t_SetPosition_00427460(report, (const Vec4*)position);
    if (beingExecuted != 0) {
        AITaskParams_t_SetSubjectId_00427AB0(report, ownId);
    }
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId, report);
}

// Reports the sound that was queued this frame to the leader's memory.
// @fn 0x0046B120 void(ecx)
extern "C" void AiHearing_t_FlushPendingSound_0046B120(AiHearing_t* self)
{
    self->heardLevel = NO_LEVEL;
    if (self->pendingSoundFrame != g_AiFrameCounter_0075F71C) {
        return;
    }
    int32_t leaderId = ((AIEntity_t*)self->entity)->leaderId;
    if (leaderId != 0) {
        if (cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                               self->pendingSoundSourceId) == 0) {
            AiHearing_t_ClearPendingSound_0046B0F0(self);
            return;
        }
        AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_CONTACT_REPORT);
        AITaskParams_t_SetSenseKind_00427F10(report, 1);
        AITaskParams_t_SetContactLevel_00427980(report, self->pendingSoundLevel);
        AITaskParams_t_SetNode_004272B0(report, self->pendingSoundNode);
        AITaskParams_t_SetPosition_00427460(report, (const Vec4*)self->pendingSoundPos);
        AIEntity_t* entity = (AIEntity_t*)self->entity;
        AITaskParams_t_SetSubjectId_00427AB0(report, entity->lookAtActive != 0 ? entity->lookAtId : entity->id);
        AITaskParams_t_SetReversePath_004275E0(report, AT(int32_t, self, 0x78) == 0);
        AITaskParams_t_SetAreaId_00427BA0(report, (uint8_t)self->pendingSoundAreaId);
        cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                             self->pendingSoundSourceId, report);
        self->heardLevel = self->pendingSoundLevel;
        CopyPosition(self->heardPos, self->pendingSoundPos);
    }
    AiHearing_t_ClearPendingSound_0046B0F0(self);
}

// Finds a point on the ground for a sound: the sound's own position when it is at about the
// height of the node and in its line of sight, else the point halfway, else the node itself.
// @fn 0x0046B3E0 eax(s0,s1,s2)
extern "C" Vec4* AiHearing_t_AdjustPositionToNode_0046B3E0(Vec4* out, const Vec4* nodePosition,
                                                           const Vec4* soundPosition)
{
    Vec4 point = *soundPosition;
    bool reachable = false;
    for (int32_t attempt = 0; attempt < 2; attempt++) {
        DropPointToGround_0049D170(&point);
        point.y = (float)((double)point.y + 1.0);
        float heightDifference = (float)((double)nodePosition->y - point.y);
        if (__builtin_fabsf(heightDifference) <= 0.5f && IsLineBlocked_00416420(nodePosition, &point, false) == 0) {
            reachable = true;
            break;
        }
        if (attempt == 0) {
            point.x = (float)(((double)nodePosition->x - point.x) * 0.5 + point.x);
            point.y = (float)(((double)nodePosition->y - point.y) * 0.5 + point.y);
            point.z = (float)(((double)nodePosition->z - point.z) * 0.5 + point.z);
            point.w = 0.0f;
        }
    }
    if (!reachable) {
        point = *nodePosition;
    }
    DropPointToGround_0049D170(&point);
    *out = point;
    return out;
}
