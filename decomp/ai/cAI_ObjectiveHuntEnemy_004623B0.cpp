// The hunters' "hunt the enemy" objective, second half: the tests on its members and the enemy
// (distance, sight, areas), handing new members to the running coordinator, the state transition
// table, and the update handlers of several states. Also one test of the "be a buddy" objective.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"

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

// cAI_ObjectiveHuntEnemy::boundaryState: where the enemy is, seen from the subpack's areas
enum BoundaryState : int32_t {
    kBoundaryUnknown = 0,
    kBoundaryInside = 1,
    kBoundaryOutside = 2,
    kBoundaryNoAreas = 3,  // the subpack has no areas of its own
};

enum {
    kMaxMembers = 16,
    kMaxAreas = 16,
    kMaxSubpackEntities = 32,
    kLevelNone = 9,  // sight, hearing, urgency and priority: nothing
    kCommandPerception = 0x14,
    kCommandInstructions = 0x16,  // the command type a coordinator is started with
    kAnimPurposeBoundary = 0x10,  // (?)
    kAnimPurposeNone = 0x22,
    kPhraseBoundaryTimeout = 8,  // (?)
    kPhraseGotoPed = 0x29,       // (?)
    kContactFlagVisible = 2,     // the enemy is in sight; as a criterion: it has to be
};

extern "C" {
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);

// @abi 0x00434950 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
// @abi 0x007B5780 void(ecx,s0,s1)
void cAI_LeaderMemoryManager_t_IncrementMemoryUsers_007B5780(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x007B57D0 void(ecx,s0,s1)
void cAI_LeaderMemoryManager_t_DecrementMemoryUsers_007B57D0(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x0042E0A0 al(ecx,s0,s1)
uint8_t cAI_Manager_t_GetSubpackAreas_0042E0A0(void* self, int32_t subpackId, uint8_t* areaIds);
// @abi 0x007B4F10 void(ecx,s0)
void cAI_Manager_t_RemoveRequestsByOwner_007B4F10(void* self, int32_t ownerId);
// @abi 0x007B3D30 eax(ecx)
int32_t cAI_Manager_t_IsRecentPositionTimerActive_007B3D30(void* self);
// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);

// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
// @abi 0x007BBD40 eax(s0)
AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info);

// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x00427980 void(ecx,s0)
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x00427F10 void(ecx,s0)
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);

// @abi 0x0041A380 eax(ecx,s0)
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004205B0 eax(ecx)
int32_t AIEntity_t_HasPedFlag10_004205B0(AIEntity_t* self);
// @abi 0x00420CC0 void(ecx,s0)
void Sub_00420CC0(AIEntity_t* self, word_t a1);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00420CF0 eax(ecx)
int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self);
// @abi 0x00421130 void(ecx,s0)
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
// @abi 0x00421200 void(ecx,s0,s1)
void AIEntity_t_RaiseAreaAlarm_00421200(AIEntity_t* self, int32_t subpackId, int32_t enemyId);
// @abi 0x00421210 void(ecx,s0,s1)
void AIEntity_t_ClearAreaAlarms_00421210(AIEntity_t* self, int32_t subpackId, int32_t enemyId);
// @abi 0x00421220 void(ecx,s0,s1)
void AIEntity_t_AnswerAreaAlarm_00421220(AIEntity_t* self, int32_t subpackId, int32_t enemyId);
// @abi 0x0043E000 void(ecx,s0,s1)
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);
// @abi 0x007ACE60 eax(ecx)
int32_t AIEntity_t_WasPlayerHitRecently_007ACE60(AIEntity_t* self);

// @abi 0x0045E9A0 eax(ecx)
word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
// @abi 0x00440950 void(ecx,s0)
void aAI_Coordinator_AddEntity_00440950(aAI_Coordinator* self, int32_t entityId);
// @abi 0x007C6420 void(ecx,s0,s1)
void NotifyEnemyComms_007C6420(void* self, int32_t memberId, int32_t targetId);
// @abi 0x00459320 eax(s0,s1)
int32_t cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(int32_t threshold, int32_t level);

// @abi 0x00440F70 al(ecx,s0)
uint8_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, int32_t* ids);
// @abi 0x00440FE0 eax(ecx)
word_t aAI_Objective_GetSubpackValue20_00440FE0(aAI_Objective* self);
// @abi 0x00441080 void(ecx,s0:b,s1)
void aAI_Objective_SetSlotState_00441080(aAI_Objective* self, uint8_t slot, word_t state);
// @abi 0x00441090 eax(ecx,s0:b)
word_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t slot);
// @abi 0x004411E0 eax(ecx)
void* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self);
// @abi 0x00441240 eax(ecx)
word_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self);
// @abi 0x004415D0 st0(ecx,s0)
float aAI_Objective_GetEnemySeenDistance_004415D0(aAI_Objective* self, int32_t enemyId);
// @abi 0x004416D0 st0(ecx)
float aAI_Objective_GetEnemyDistance_004416D0(aAI_Objective* self);

// @abi 0x00461B40 eax(ecx,s0)
int32_t cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(cAI_ObjectiveBeBuddy* self, float* distanceSquared);

// @abi 0x0043FA90 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_ConsumeBoundaryTimeout_0043FA90(cAI_ObjectiveHuntEnemy* self);
// @abi 0x0045DCC0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(cAI_ObjectiveHuntEnemy* self, word_t contact);
// @abi 0x00462F80 void(ecx)
void cAI_ObjectiveHuntEnemy_ResetInvestigateState_00462F80(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00463080 eax(ecx,s0)
int32_t cAI_ObjectiveHuntEnemy_TestInvestigateNode_00463080(cAI_ObjectiveHuntEnemy* self, word_t awareness);
// @abi 0x00463290 void(ecx,s0,s1,s2)
void cAI_ObjectiveHuntEnemy_SetTransitionCriteria_00463290(cAI_ObjectiveHuntEnemy* self, word_t from, word_t to,
                                                           word_t criteria);
// @abi 0x00463310 void(ecx,s0:b,s1)
void cAI_ObjectiveHuntEnemy_SetSlotState_00463310(cAI_ObjectiveHuntEnemy* self, uint8_t slot, word_t state);
// @abi 0x00463400 void(ecx,s0,s1)
void cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(cAI_ObjectiveHuntEnemy* self, int32_t reversePath,
                                                    int32_t areaId);
// @abi 0x004634F0 void(ecx,s0,s1)
void cAI_ObjectiveHuntEnemy_StartInvestigate_004634F0(cAI_ObjectiveHuntEnemy* self, const void* awareness,
                                                      int32_t setFlag388);
// @abi 0x004638D0 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_FindUnassignedMember_004638D0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00463940 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_IsEnemyVisibleAndAlert_00463940(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464480 void(ecx)
void cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464550 void(ecx)
void cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464610 eax(ecx,s0)
int32_t cAI_ObjectiveHuntEnemy_IsFarFromLastInvestigated_00464610(cAI_ObjectiveHuntEnemy* self,
                                                                  const AIContactInfo_t* contact);
// @abi 0x00465A20 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_GetNearestDistanceUrgency_00465A20(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7A90 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_IsReinvestigateAllowed_007C7A90(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7D10 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C7E10 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_GetEnemyThreatPriority_007C7E10(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7FA0 void(ecx)
void cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutB_007C7FA0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8090 void(ecx)
void cAI_ObjectiveHuntEnemy_StartGiveUpTimer_007C8090(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8180 void(ecx)
void cAI_ObjectiveHuntEnemy_StartNoMemberTimerLong_007C8180(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C81E0 void(ecx)
void cAI_ObjectiveHuntEnemy_StartNoMemberTimerShort_007C81E0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8240 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8813 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_StartActionWithCriteria_007C8813(cAI_ObjectiveHuntEnemy* self, const int32_t* criteria);
// @abi 0x007C9440 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_GoKillEnemyAndReport_007C9440(cAI_ObjectiveHuntEnemy* self, word_t contact);

extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint32_t g_AiFrameCounter_0075F71C;
extern int32_t g_HuntTransitionTableCount_006E7B20;
}

// The header calls +54 "pack", but it is the AI entity that leads the pack.
static AIEntity_t* Leader(const aAI_Objective* self)
{
    return (AIEntity_t*)self->pack;
}

static int32_t EnemyId(const aAI_Objective* self)
{
    return (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
}

// The header's name for the field is combatType; it is the subpack's id.
static int32_t SubpackId(const aAI_Objective* self)
{
    return self->subpack->combatType;
}

// Where the entity's ped stands (the translation in its clump's frame), or null without a ped.
static const Vec3* PedPosition(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? (const Vec3*)(AT(word_t, ped->clump, 0) + 0x70) : nullptr;
}

static AIContactInfo_t* TransitionCriteria(const cAI_ObjectiveHuntEnemy* self, int32_t from, int32_t to)
{
    return (AIContactInfo_t*)self->transitions[from * 9 + to];
}

// contact +1C: how many of the leader's hunters are after the enemy already (007B5AB0 fills it in).
// While there are any, others do not leave their areas to join them.
static uint8_t PursuerCount(const AIContactInfo_t* contact)
{
    return AT(uint8_t, contact, 0x1C);
}

// Ends the running coordinator and falls back to following the leader (or to nothing).
static void StopHunting(cAI_ObjectiveHuntEnemy* self)
{
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
}

extern "C" int32_t cAI_ObjectiveHuntEnemy_TestTransition_00469360(cAI_ObjectiveHuntEnemy* self, int32_t from,
                                                                  int32_t to, const AIContactInfo_t* contact);

// Whether the buddy should let go of its combat target: its leader is not fighting, the target is
// no longer a known enemy, it is out of touch or too far away, or another enemy is nearer.
// @fn 0x004623B0 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldDropTarget_004623B0(cAI_ObjectiveBeBuddy* self,
                                                                  float maxDistanceSquared)
{
    if (self->leaderInCombat == 0) {
        return 1;
    }
    int32_t leaderId = Leader(self)->id;
    if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, self->enemyId)) {
        return 1;
    }
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                                            self->enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return 1;
    }
    int32_t sightLevel = info->sightLevel;
    int32_t hearingLevel = info->hearingLevel;
    const Vec3* enemyPosition = info->position;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);

    word_t buddyId = cAI_Goal_t_GetMemberId_0045EA00((cAI_Goal_t*)self->goal);
    const Vec3* buddyPosition = PedPosition(g_AiEntities_006E5B74[buddyId]);
    if (hearingLevel == kLevelNone && sightLevel == kLevelNone) {
        return 1;
    }
    if (maxDistanceSquared < Vec3DistanceSquared_00415C60(enemyPosition, buddyPosition)) {
        return 1;
    }
    float nearestDistanceSquared = maxDistanceSquared;
    int32_t nearestId = cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(self, &nearestDistanceSquared);
    if (nearestId == 0) {
        return 0;
    }
    return nearestId != self->enemyId;
}

static bool ContainsArea(const uint8_t* areas, uint8_t count, uint8_t area)
{
    for (uint8_t i = 0; i < count; i++) {
        if (areas[i] == area) {
            return true;
        }
    }
    return false;
}

// Despite its name: 1 when some member stands outside the subpack's areas, 0 when all are inside
// (or the subpack has no areas).
// @fn 0x007C7B30 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_AreMembersInAllowedAreas_007C7B30(cAI_ObjectiveHuntEnemy* self)
{
    uint8_t areas[kMaxAreas];
    uint8_t areaCount = cAI_Manager_t_GetSubpackAreas_0042E0A0(g_AiManager_006E5F78, SubpackId(self), areas);
    if (areaCount == 0) {
        return 0;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers; slot++) {
        if (seen == self->count) {
            break;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        seen++;
        if (!member) {
            continue;
        }
        GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(member);
        if (!node) {
            continue;
        }
        uint8_t memberArea = node->AreaIndex;
        if (ContainsArea(areas, areaCount, memberArea)) {
            continue;
        }
        // Meant to forgive a member standing next to an allowed area. The original looks for the
        // member's own area again instead of the neighbour's, so this never finds anything.
        bool nextToAllowedArea = false;
        uint32_t connectionCount = node->NumConnections;
        for (uint8_t i = 0; i < connectionCount && !nextToAllowedArea; i++) {
            const GraphConnection_t* connection =
                (const GraphConnection_t*)GraphNode_t_GetConnection_0041A380(node, i);
            const GraphNode_t* neighbour = (const GraphNode_t*)connection->Node;
            if (neighbour->AreaIndex != memberArea) {
                nextToAllowedArea = ContainsArea(areas, areaCount, memberArea);
            }
        }
        if (!nextToAllowedArea) {
            return 1;
        }
    }
    return 0;
}

// Urgency from the distance to the enemy: 4 (under 2 metres) down to 0 (30 and more), one less when
// the enemy's ped has flag 10. 9 when the distance is unknown.
// @fn 0x00463A60 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_GetDistanceUrgency_00463A60(cAI_ObjectiveHuntEnemy* self)
{
    float distance = aAI_Objective_GetEnemyDistance_004416D0(self);
    if (distance < 0.0f) {
        return kLevelNone;
    }
    int32_t urgency;
    if (distance < 2.0f) {
        urgency = 4;
    } else if (distance < 8.0f) {
        urgency = 3;
    } else if (distance < 15.0) {
        urgency = 2;
    } else if (distance < 30.0) {
        urgency = 1;
    } else {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[EnemyId(self)];
    if (enemy && AIEntity_t_HasPedFlag10_004205B0(enemy)) {
        return urgency - 1;
    }
    return urgency;
}

// Whether any member sees the enemy at this level or a higher one. Level 9 accepts any sight.
// @fn 0x007C7E60 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveHuntEnemy_IsAnyMemberSeeingAtLevel_007C7E60(cAI_ObjectiveHuntEnemy* self,
                                                                            int32_t level)
{
    if (self->count == 0) {
        return 0;
    }
    int32_t enemyId = EnemyId(self);
    uint8_t checked = 0;
    for (uint8_t slot = 0; slot < kMaxMembers; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        int32_t sightLevel = AIEntity_t_GetSightLevel_00420CD0(g_AiEntities_006E5B74[memberId], enemyId);
        if (sightLevel == kLevelNone) {
            continue;  // not counted as checked
        }
        if (level == kLevelNone || sightLevel >= level) {
            return 1;
        }
        checked++;
        if (checked == self->count) {
            break;
        }
    }
    return 0;
}

// Tells the leader's memory where the enemy is right now, as if it had been seen there.
// @fn 0x007C82F0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ReportEnemyPosition_007C82F0(cAI_ObjectiveHuntEnemy* self)
{
    if (self->count == 0) {
        return;
    }
    int32_t enemyId = EnemyId(self);
    if (enemyId == 0) {
        return;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return;
    }
    const Vec3* position = PedPosition(enemy);
    if (!position) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(enemy);
    if (!node) {
        return;
    }
    AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(kCommandPerception);
    AITaskParams_t_SetSenseKind_00427F10(report, 0);
    AITaskParams_t_SetContactLevel_00427980(report, 3);
    AITaskParams_t_SetNode_004272B0(report, node);
    AITaskParams_t_SetPosition_00427460(report, (const Vec4*)position);
    AITaskParams_t_SetReversePath_004275E0(report, 1);
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, Leader(self)->id, enemyId, report);
}

// The first member says that the wait at the boundary is over.
// @fn 0x007C8490 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_SayLineAnyMember_007C8490(cAI_ObjectiveHuntEnemy* self)
{
    if (self->count == 0) {
        return;
    }
    int32_t speakerId = 0;
    for (uint8_t slot = 0; slot < kMaxMembers && speakerId == 0; slot++) {
        speakerId = self->ids[slot];
    }
    aAI_Controller_Speak_007B91B0(self, speakerId, kAnimPurposeBoundary, kPhraseBoundaryTimeout);
}

// The entity this state cannot do without, or 0: the watched or followed one, or for an
// investigation the member who is to look (or who noticed the enemy, when there are no members).
// @fn 0x00464090 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_GetRequiredMember_00464090(cAI_ObjectiveHuntEnemy* self)
{
    int32_t state = self->state;
    if (state == kHuntWatch) {
        return self->watchEntityId;
    }
    if (state == kHuntGotoPed) {
        return self->gotoEntityId;
    }
    if (state == kHuntScriptedAction && self->scriptedActionActive != 0) {
        return self->watchEntityId;
    }
    if (state != kHuntInvestigate && state != kHuntScriptedAction) {
        return 0;
    }
    if (self->count > 0) {
        return cAI_ObjectiveHuntEnemy_FindUnassignedMember_004638D0(self);
    }
    if (state == kHuntInvestigate && self->abortPending != 0) {
        self->abortPending = 0;
        return 0;
    }
    int32_t leaderId = Leader(self)->id;
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, leaderId, EnemyId(self), &g_AiContactInfo_006E4AFC);
    if (!info) {
        return 0;
    }
    int32_t observerId = info->observerId;
    self->investigatorId = observerId;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    return observerId;
}

// Hands members that are still waiting to the running coordinator, with what each state adds.
// @fn 0x00464220 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateMembers_00464220(cAI_ObjectiveHuntEnemy* self)
{
    if (self->state == kHuntNone || self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        if (aAI_Objective_GetSlotState_00441090(self, slot) == 1) {
            aAI_Coordinator_AddEntity_00440950((aAI_Coordinator*)self->controller, memberId);
            aAI_Objective_SetSlotState_00441080(self, slot, 0);
            cAI_ObjectiveHuntEnemy_SetSlotState_00463310(self, slot, self->state);
            if (self->state == kHuntBoundary) {
                int32_t subpackId = SubpackId(self);
                int32_t enemyId = EnemyId(self);
                AIEntity_t_AnswerAreaAlarm_00421220(Leader(self), subpackId, enemyId);
            }
            // The first searcher tells the others about the enemy.
            if (self->state == kHuntSearch && ((aAI_Coordinator*)self->controller)->count == 1) {
                int32_t enemyId = EnemyId(self);
                NotifyEnemyComms_007C6420(self->controller, memberId, enemyId);
            }
            if (self->state == kHuntGotoPed && ((aAI_Coordinator*)self->controller)->count == 1) {
                aAI_Controller_Speak_007B91B0(self, memberId, kAnimPurposeNone, kPhraseGotoPed);
            }
            if (self->state == kHuntScriptedAction) {
                AIEntity_t* member = g_AiEntities_006E5B74[memberId];
                if (member) {
                    AIEntity_t_SetAlertState_00421130(member, 1);
                }
            }
        }
        seen++;
        if (seen == self->count) {
            return;
        }
    }
}

// Starts the watch state at the place where this entity stands now.
// @fn 0x004635F0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_StartWatchFromMember_004635F0(cAI_ObjectiveHuntEnemy* self, int32_t entityId)
{
    if (entityId == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(entity);
    if (!node) {
        return;
    }
    const Vec3* position = PedPosition(entity);
    if (!position) {
        return;
    }
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = kHuntWatch;
    AITaskParams_t* params = (AITaskParams_t*)CreateCommand_0046D670(kCommandInstructions);
    AITaskParams_t_SetNode_004272B0(params, node);
    AITaskParams_t_SetPosition_00427460(params, (const Vec4*)position);
    AITaskParams_t_SetMoveSpeedKind_00427720(params, 0);
    params->kind = 0x10;
    AITaskParams_t_SetRadius_00427DB0(params, 1.0f);
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, params, self);
    AT(int32_t, self->controller, 0x31C) = 1;
    self->forceMove = 0;
}

// Whether what is known of the enemy is enough to go from one state to another: seen or heard at
// least as well as the criteria for that step ask for.
// @fn 0x00469360 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_ObjectiveHuntEnemy_TestTransition_00469360(cAI_ObjectiveHuntEnemy* self, int32_t from,
                                                                  int32_t to, const AIContactInfo_t* contact)
{
    const AIContactInfo_t* criteria = TransitionCriteria(self, from, to);
    if ((criteria->flags & kContactFlagVisible) && !(contact->flags & kContactFlagVisible)) {
        // Only a player who was hit a moment ago is let through without the flag.
        int32_t enemyId = EnemyId(self);
        if (!IsPlayerIdentifier_0040FAA2(enemyId)) {
            return 0;
        }
        AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
        if (!enemy || !AIEntity_t_WasPlayerHitRecently_007ACE60(enemy)) {
            return 0;
        }
    }
    if (cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(criteria->sightLevel, contact->sightLevel)) {
        return 1;
    }
    return cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(criteria->hearingLevel, contact->hearingLevel) != 0;
}

// Whether some member by itself hears or sees the enemy well enough for this step.
// @fn 0x007C8900 eax(ecx,s0,s1)
extern "C" int32_t cAI_ObjectiveHuntEnemy_AnyMemberMeetsCriteria_007C8900(cAI_ObjectiveHuntEnemy* self, int32_t from,
                                                                          int32_t to)
{
    const AIContactInfo_t* criteria = TransitionCriteria(self, from, to);
    int32_t enemyId = EnemyId(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers; slot++) {
        if (seen == self->count) {
            break;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        seen++;
        if (!member) {
            continue;
        }
        int32_t hearingLevel = AIEntity_t_GetHearingLevel_00420CF0(member);
        if (cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(criteria->hearingLevel, hearingLevel)) {
            return 1;
        }
        int32_t sightLevel = AIEntity_t_GetSightLevel_00420CD0(member, enemyId);
        if (cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(criteria->sightLevel, sightLevel)) {
            return 1;
        }
    }
    return 0;
}

// Whether the member who made this contact is one of ours, sees the enemy (level 2) and stands
// within 4 metres of it.
// @fn 0x00464840 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveHuntEnemy_IsMemberNearVisibleEnemy_00464840(cAI_ObjectiveHuntEnemy* self,
                                                                            const AIContactInfo_t* contact)
{
    int32_t enemyId = EnemyId(self);
    if (enemyId == 0 || contact->sightLevel != 2) {
        return 0;
    }
    int32_t observerId = contact->observerId;
    if (observerId == 0) {
        return 0;
    }
    bool isMember = false;
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers && seen != self->count; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        seen++;
        if (memberId == observerId) {
            isMember = true;
            break;
        }
    }
    if (!isMember) {
        return 0;
    }
    AIEntity_t* observer = g_AiEntities_006E5B74[observerId];
    if (!observer || AIEntity_t_GetSightLevel_00420CD0(observer, enemyId) != 2) {
        return 0;
    }
    const Vec3* observerPosition = AIEntity_t_GetPosition_0041D3F0(observer);
    if (!observerPosition) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return 0;
    }
    const Vec3* enemyPosition = AIEntity_t_GetPosition_0041D3F0(enemy);
    if (!enemyPosition) {
        return 0;
    }
    return Vec3DistanceSquared_00415C60(enemyPosition, observerPosition) < 16.0f;
}

// A member is about to leave (vtable slot 4). When it is the last one, the area alarm ends and the
// wait for new members starts; it is shorter when the member was only knocked out.
// @fn 0x00464E20 void(ecx,s0:b)
extern "C" void cAI_ObjectiveHuntEnemy_OnMemberRemoved_00464E20(cAI_ObjectiveHuntEnemy* self, uint8_t slot)
{
    int32_t memberId = self->ids[slot];
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    Sub_00420CC0(member, 0);
    if (self->count == 1) {
        if (member->isIncapacitated != 0 && member->isDead == 0) {
            cAI_ObjectiveHuntEnemy_StartNoMemberTimerShort_007C81E0(self);
        } else {
            cAI_ObjectiveHuntEnemy_StartNoMemberTimerLong_007C8180(self);
        }
        self->abortPending = 0;
        if (self->boundaryAlarm != 0) {
            self->boundaryAlarm = 0;
            int32_t leaderId = Leader(self)->id;
            int32_t enemyId = EnemyId(self);
            cAI_LeaderMemoryManager_t_DecrementMemoryUsers_007B57D0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
            self->previousBoundaryState = kBoundaryUnknown;
            self->boundaryState = kBoundaryUnknown;
            AIEntity_t_ClearAreaAlarms_00421210(Leader(self), SubpackId(self), enemyId);
        }
    }
    if (AT(uint8_t, member, 0x22C) != 0 && AT(int32_t, self, 0x288) != 0) {
        cAI_Manager_t_RemoveRequestsByOwner_007B4F10(g_AiManager_006E5F78, memberId);
        AT(uint8_t, member, 0x22C) = 0;
    }
    if (self->investigatorId == memberId) {
        self->investigatorId = 0;
        if (memberId == 0) {
            self->investigatorId = 0;
        }
    }
    if (self->watchEntityId == memberId) {
        self->watchEntityId = 0;
    }
    if (self->gotoEntityId == memberId) {
        self->gotoEntityId = 0;
    }
}

// The member whose distance to the enemy is closest to the wanted one, or 0.
// @fn 0x00464F20 eax(ecx,s0,s1)
extern "C" int32_t cAI_ObjectiveHuntEnemy_FindMemberAtDistance_00464F20(cAI_ObjectiveHuntEnemy* self, int32_t enemyId,
                                                                        float distance)
{
    if (self->count == 0) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return 0;
    }
    const Vec3* enemyPosition = PedPosition(enemy);
    if (!enemyPosition) {
        return 0;
    }
    float bestDifference = 999999.875f;
    int32_t bestId = 0;
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxMembers; slot++) {
        if (seen == self->count) {
            break;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        seen++;
        if (!member) {
            continue;
        }
        const Vec3* memberPosition = PedPosition(member);
        if (!memberPosition) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, memberPosition, enemyPosition);
        float difference = (float)((double)Vec3_Length_0060DA40((const Vec3*)&offset) - distance);
        if (difference < 0.0f) {
            difference = -difference;
        }
        if (bestDifference > difference) {
            bestDifference = difference;
            bestId = memberId;
        }
    }
    return bestId;
}

// Distance from the enemy to whoever the leader's memory names as having noticed it. When that is
// unknown, the distance to the first member (not the nearest, despite the name); -1 without members.
// @fn 0x004650A0 st0(ecx)
extern "C" float cAI_ObjectiveHuntEnemy_GetNearestMemberDistance_004650A0(cAI_ObjectiveHuntEnemy* self)
{
    int32_t enemyId = EnemyId(self);
    float seenDistance = aAI_Objective_GetEnemySeenDistance_004415D0(self, enemyId);
    if (seenDistance >= 0.0f) {
        return seenDistance;
    }
    if (self->count == 0) {
        return -1.0f;
    }
    int32_t memberId = 0;
    for (uint8_t slot = 0; slot < kMaxMembers && memberId == 0; slot++) {
        memberId = self->ids[slot];
    }
    if (memberId == 0) {
        return -1.0f;
    }
    const Vec3* enemyPosition = PedPosition(g_AiEntities_006E5B74[enemyId]);
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    if (!member) {
        return -1.0f;
    }
    const Vec3* memberPosition = PedPosition(member);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, enemyPosition, memberPosition);
    return Vec3_Length_0060DA40((const Vec3*)&offset);
}

// Works out whether the enemy is inside the subpack's areas, each time its area changes.
// @fn 0x007C8A20 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateBoundaryState_007C8A20(cAI_ObjectiveHuntEnemy* self,
                                                                    const AIContactInfo_t* contact)
{
    self->previousBoundaryState = self->boundaryState;
    const GraphNode_t* node = contact->node;
    if (!node ||
        !cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, kHuntNone, kHuntInvestigate, contact)) {
        self->enemyAreaId = 0xFF;
        self->boundaryState = kBoundaryUnknown;
        return;
    }
    if (node->AreaIndex == self->enemyAreaId) {
        return;
    }
    self->enemyAreaId = node->AreaIndex;
    uint8_t areas[kMaxAreas];
    uint8_t areaCount = cAI_Manager_t_GetSubpackAreas_0042E0A0(g_AiManager_006E5F78, SubpackId(self), areas);
    if (areaCount == 0) {
        self->boundaryState = kBoundaryNoAreas;
    } else if (ContainsArea(areas, areaCount, self->enemyAreaId)) {
        self->boundaryState = kBoundaryInside;
    } else {
        self->boundaryState = kBoundaryOutside;
    }
}

// Raises the area alarm while the members attack an enemy they see inside their areas, and takes it
// back when the attack ends or the enemy leaves.
// @fn 0x007C8C00 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateBoundaryAlarm_007C8C00(cAI_ObjectiveHuntEnemy* self)
{
    bool attacking = self->state == kHuntKillEnemy && self->count != 0;
    if (self->boundaryAlarm != 0) {
        if (self->boundaryState != kBoundaryUnknown && self->boundaryState != kBoundaryOutside && attacking) {
            return;
        }
        self->boundaryAlarm = 0;
        int32_t leaderId = Leader(self)->id;
        int32_t enemyId = EnemyId(self);
        cAI_LeaderMemoryManager_t_DecrementMemoryUsers_007B57D0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
        self->giveUpTime = 0;
        AIEntity_t_ClearAreaAlarms_00421210(Leader(self), SubpackId(self), enemyId);
        return;
    }
    if (!attacking || self->boundaryState != kBoundaryInside ||
        !cAI_ObjectiveHuntEnemy_IsAnyMemberSeeingAtLevel_007C7E60(self, 2)) {
        return;
    }
    self->boundaryAlarm = 1;
    int32_t leaderId = Leader(self)->id;
    int32_t enemyId = EnemyId(self);
    cAI_LeaderMemoryManager_t_IncrementMemoryUsers_007B5780(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
    cAI_ObjectiveHuntEnemy_StartGiveUpTimer_007C8090(self);
    AIEntity_t_RaiseAreaAlarm_00421200(Leader(self), SubpackId(self), enemyId);
}

// Makes everyone in the subpack within 60 metres of the enemy aware of it.
// @fn 0x00465360 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_AlertMembersInRange_00465360(cAI_ObjectiveHuntEnemy* self)
{
    int32_t enemyId = EnemyId(self);
    if (enemyId == 0) {
        return;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return;
    }
    const Vec3* enemyPosition = PedPosition(enemy);
    if (!enemyPosition) {
        return;
    }
    int32_t ids[kMaxSubpackEntities];
    uint8_t count = aAI_Objective_GetSubpackEntityIds_00440F70(self, ids);
    for (uint32_t i = 0; i < count; i++) {
        if (ids[i] == 0) {
            continue;
        }
        AIEntity_t* entity = g_AiEntities_006E5B74[ids[i]];
        if (!entity) {
            continue;
        }
        const Vec3* position = PedPosition(entity);
        if (position && !(Vec3DistanceSquared_00415C60(position, enemyPosition) > 3600.0)) {
            AIEntity_t_SetEnemyVisible_0043E000(entity, enemyId, 1);
        }
    }
}

// Update of the search state: attack when the enemy is found again, stop when the search is over.
// @fn 0x007C9140 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateSearch_007C9140(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact)
{
    if (self->count == 0 && cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(self)) {
        StopHunting(self);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, kHuntSearch, kHuntKillEnemy, contact) &&
        (contact->observerId != 0 || contact->sightLevel != 1)) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(self, contact);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        self->saySpottedPending = 1;
        return;
    }
    if (aAI_Objective_TakeDirty_00441240(self)) {
        StopHunting(self);
    }
}

// Update of the boundary state: the members wait at the edge of their areas for the enemy.
// @fn 0x007C9290 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateBoundary_007C9290(cAI_ObjectiveHuntEnemy* self,
                                                               const AIContactInfo_t* contact)
{
    if (self->count == 0 && cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(self)) {
        StopHunting(self);
        return;
    }
    int32_t leaderId = Leader(self)->id;
    if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, EnemyId(self))) {
        StopHunting(self);
        return;
    }
    if (self->boundaryState != kBoundaryUnknown) {
        cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutB_007C7FA0(self);
    }
    if (self->boundaryState == kBoundaryOutside && (PursuerCount(contact) != 0 || self->ignoreBoundary != 0)) {
        return;
    }
    if (self->boundaryState == kBoundaryOutside || self->boundaryState == kBoundaryInside) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_IsAnyMemberSeeingAtLevel_007C7E60(self, 1)) {
        cAI_ObjectiveHuntEnemy_StartBoundaryTimeoutB_007C7FA0(self);
        return;
    }
    if (!cAI_ObjectiveHuntEnemy_ConsumeBoundaryTimeout_0043FA90(self)) {
        return;
    }
    cAI_ObjectiveHuntEnemy_SayLineAnyMember_007C8490(self);
    StopHunting(self);
}

// Sends someone to look at what was noticed, unless the same member looked at the same place a
// moment ago. While the manager's recent-position timer runs, a member more than 10 metres away
// from the place gets a scripted action instead.
// @fn 0x00465780 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(cAI_ObjectiveHuntEnemy* self,
                                                               const AIContactInfo_t* contact)
{
    if (self->investigatorId != 0 && self->hasInvestigatedPos != 0) {
        bool newPlace = false;
        if (contact->observerId == self->investigatorId &&
            cAI_ObjectiveHuntEnemy_TestInvestigateNode_00463080(self, (word_t)contact) &&
            self->investigateHasHeard != 0) {
            newPlace = cAI_ObjectiveHuntEnemy_IsFarFromLastInvestigated_00464610(self, contact) != 0;
            // True while the wait after the last investigation still runs.
            bool waiting = cAI_ObjectiveHuntEnemy_IsReinvestigateAllowed_007C7A90(self) != 0;
            if (waiting) {
                if (!newPlace) {
                    return;
                }
                self->forceMove = 1;
            }
        }
        if (!newPlace) {
            cAI_ObjectiveHuntEnemy_ResetInvestigateState_00462F80(self);
        }
    }

    if (cAI_Manager_t_IsRecentPositionTimerActive_007B3D30(g_AiManager_006E5F78) &&
        (!cAI_ObjectiveHuntEnemy_TestInvestigateNode_00463080(self, (word_t)contact) || self->forceMove != 0) &&
        contact && contact->node && contact->position) {
        const Vec3* place = contact->position;
        AIEntity_t* observer = g_AiEntities_006E5B74[contact->observerId];
        const Vec3* observerPosition = observer ? AIEntity_t_GetPosition_0041D3F0(observer) : nullptr;
        if (!observerPosition || Vec3DistanceSquared_00415C60(observerPosition, place) > 100.0) {
            cAI_ObjectiveHuntEnemy_StartActionWithCriteria_007C8813(self, (const int32_t*)contact);
            return;
        }
    }

    uint32_t flags = contact->flags;
    int32_t setFlag388 = (flags & 8) != 0 && (flags & 0x10) == 0;
    cAI_ObjectiveHuntEnemy_StartInvestigate_004634F0(self, nullptr, setFlag388);
    AT(int32_t, self, 0x258) = 0;
}

// Sets what one state transition asks for.
static void AddTransition(cAI_ObjectiveHuntEnemy* self, HuntState from, HuntState to, bool visible, int32_t sightLevel,
                          int32_t hearingLevel)
{
    AIContactInfo_t* criteria = AllocFactIfNull_007BBD40(nullptr);
    if (visible) {
        criteria->flags |= kContactFlagVisible;
    } else {
        criteria->flags &= ~(uint32_t)kContactFlagVisible;
    }
    criteria->hearingLevel = hearingLevel;
    criteria->sightLevel = sightLevel;
    cAI_ObjectiveHuntEnemy_SetTransitionCriteria_00463290(self, from, to, (word_t)criteria);
}

// Fills in the default criteria for the transitions that depend on the enemy being noticed.
// @fn 0x004AE4A0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_InitTransitionTable_004AE4A0(cAI_ObjectiveHuntEnemy* self)
{
    g_HuntTransitionTableCount_006E7B20++;
    AddTransition(self, kHuntSearch, kHuntKillEnemy, false, 1, 1);
    AddTransition(self, kHuntInvestigate, kHuntKillEnemy, true, 2, 2);
    AddTransition(self, kHuntNone, kHuntKillEnemy, true, 2, 2);
    AddTransition(self, kHuntNone, kHuntInvestigate, false, 0, 1);
    AddTransition(self, kHuntWatch, kHuntInvestigate, false, 1, 2);
}

// How important this objective is now: returns its priority and stores its urgency (9: none).
// @fn 0x00465B00 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveHuntEnemy_EvaluateStatus_00465B00(cAI_ObjectiveHuntEnemy* self, int32_t* urgency)
{
    if (self->noMemberTime == 0 && self->count == 0) {
        cAI_ObjectiveHuntEnemy_StartNoMemberTimerLong_007C8180(self);
    }
    *urgency = kLevelNone;
    if (self->finished != 0) {
        return kLevelNone;
    }
    switch (self->state) {
    case kHuntNone:
        *urgency = kLevelNone;
        return kLevelNone;
    case kHuntKillEnemy:
        *urgency = cAI_ObjectiveHuntEnemy_GetDistanceUrgency_00463A60(self);
        return cAI_ObjectiveHuntEnemy_GetEnemyThreatPriority_007C7E10(self);
    case kHuntSearch:
        *urgency = 4;
        return 1;
    case kHuntInvestigate:
        *urgency = cAI_ObjectiveHuntEnemy_GetNearestDistanceUrgency_00465A20(self);
        return 2;
    case kHuntBoundary:
        *urgency = 3;
        return 1;
    case kHuntWatch:
    case kHuntGotoPed:
        *urgency = 0;
        return 3;
    case kHuntScriptedAction:
        *urgency = 0;
        return self->scriptedActionActive != 0 ? 3 : 0;
    case kHuntFollowLeader:
        *urgency = 0;
        return 0;
    default:
        return kLevelNone;
    }
}

static void StartBoundary(cAI_ObjectiveHuntEnemy* self, const AIContactInfo_t* contact)
{
    cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(self, (word_t)contact);
    self->boundaryMaxMembers = self->maxMembers;
}

// Update of the state with nothing running: decides from the latest contact whether to attack,
// guard the boundary, investigate or follow the leader.
// @fn 0x00465BF0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateNone_00465BF0(cAI_ObjectiveHuntEnemy* self,
                                                           const AIContactInfo_t* contact)
{
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, kHuntNone, kHuntKillEnemy, contact)) {
        if (self->boundaryState == kBoundaryOutside &&
            (PursuerCount(contact) != 0 || self->ignoreBoundary != 0)) {
            StartBoundary(self, contact);
        } else if (self->boundaryState == kBoundaryNoAreas && PursuerCount(contact) != 0) {
            cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        } else {
            cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
            self->nextBoundaryFrame = g_AiFrameCounter_0075F71C + 10;
        }
        return;
    }
    if (!cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, kHuntNone, kHuntInvestigate, contact)) {
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_IsEnemyVisibleAndAlert_00463940(self)) {
        cAI_ObjectiveHuntEnemy_GoKillEnemyAndReport_007C9440(self, (word_t)contact);
        return;
    }

    // Only something noticed by our own subpack is looked into.
    int32_t ids[kMaxSubpackEntities];
    uint8_t count = aAI_Objective_GetSubpackEntityIds_00440F70(self, ids);
    bool noticedByUs = false;
    for (uint8_t i = 0; i < count && !noticedByUs; i++) {
        noticedByUs = ids[i] == contact->observerId;
    }
    if (!noticedByUs) {
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    word_t stance = aAI_Objective_GetSubpackValue20_00440FE0(self);
    bool mayLeaveAreas = stance == 0 || stance == 3;
    if (self->ignoreBoundary != 0 && self->boundaryState == kBoundaryOutside && !mayLeaveAreas) {
        StartBoundary(self, contact);
    } else {
        cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(self, contact);
    }
}
