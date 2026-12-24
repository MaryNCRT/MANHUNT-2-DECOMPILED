// AIEntity_t: small accessors and forwarders. They pass requests on to the entity's perform
// manager (speech and actions) or, for leaders, to its pack, subpacks and list of enemies.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/AiSubpackEntry_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/aAI_EntityInterface.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_Subpack.h"

enum {
    MAX_SUBPACKS = 16,
    MAX_SUBPACK_MEMBERS = 32,  // room the original reserves; a subpack holds 16
    NO_SUBPACK = 0x21,         // subpack id of an empty slot, or "in no subpack"
    NO_MEMBER_SLOT = 0x30,     // cAI_Pack: the entity is not a member

    // CAutoPed::autoPedFlags
    PED_FLAG_10 = 0x10,
    PED_FLAG_1000 = 0x1000,  // keeps PED_FLAG_10 from being cleared
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" uint32_t g_AiFrameCounter_0075F71C;
extern "C" uint8_t g_AiLeaderMemoryManager_006E6D80[];

// ---- Called functions ----

// Two folded getters: AITask_t +4 and +8.
// @abi 0x0056A9C0 eax(ecx)
extern "C" int32_t aGEN_Array_IsAllocated_0056A9C0(AITask_t* self);
// @abi 0x0053AC60 eax(ecx)
extern "C" int32_t MemoryBufferedStream_GetSize_0053AC60(AITask_t* self);
// @abi 0x00550570 void(ecx,s0)
extern "C" void Page_SetManager_00550570(AITask_t* self, word_t sequenceId);
// @abi 0x00439240 eax()
extern "C" word_t NextTaskCounter_00439240();

// @abi 0x00453AF0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_CancelTask_00453AF0(cAI_PerformSequence_t* self, int32_t sequenceId);
// @abi 0x00439210 void(ecx)
extern "C" void cAI_PerformManager_t_ReleaseAction_00439210(cAI_PerformManager_t* self);
// @abi 0x007B8300 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_ReleaseComms_007B8300(cAI_PerformManager_t* self, word_t requestId);
// @abi 0x007B8360 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_CancelPendingComms_007B8360(cAI_PerformManager_t* self, word_t requestId);
// @abi 0x007B8500 void(ecx,s0)
extern "C" void cAI_PerformManager_t_StartAction_007B8500(cAI_PerformManager_t* self, AITask_t* task);
// @abi 0x0043A890 void(ecx)
extern "C" void AISpeech_t_AbortSpeech_0043A890(AISpeech_t* self);

// @abi 0x00411442 eax(s0)
extern "C" word_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
// @abi 0x0040FAA2 eax(s0)
extern "C" int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x00420510 void(ecx,s0)
extern "C" void AIEntity_t_SetWeaponDrawn_00420510(AIEntity_t* self, int32_t drawn);

// @abi 0x007CADE0 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_Pack_ForwardMessage_007CADE0(cAI_Pack* self, int32_t taskId, int32_t memberId, int32_t a2,
                                                 int32_t completed);
// @abi 0x004680D0 al(ecx)
extern "C" uint8_t cAI_Pack_FindFreeSubpackSlot_004680D0(cAI_Pack* self);
// @abi 0x0045A2B0 eax(ecx)
extern "C" cAI_Subpack* cAI_Pack_CreateSubpack_0045A2B0(cAI_Pack* self);
// @abi 0x007CAD50 al(ecx,s0)
extern "C" uint8_t cAI_Pack_FindSubpackSlot_007CAD50(cAI_Pack* self, int32_t subpackId);
// @abi 0x007CACC0 void(ecx,s0:b)
extern "C" void cAI_Pack_DestroySubpackAt_007CACC0(cAI_Pack* self, uint8_t slot);
// @abi 0x0041DFB0 eax(ecx,s0)
extern "C" cAI_Subpack* cAI_Pack_GetSubpackById_0041DFB0(cAI_Pack* self, int32_t subpackId);

// @abi 0x0041D820 eax(ecx,s0)
extern "C" int32_t cAI_Subpack_AddGoal_0041D820(cAI_Subpack* self, cAI_Goal_t* goal);
// @abi 0x007CBB50 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoalByName_007CBB50(cAI_Subpack* self, cAI_Goal_t* goal);
// @abi 0x007CBB00 void(ecx)
extern "C" void cAI_Subpack_RemoveAllGoals_007CBB00(cAI_Subpack* self);
// @abi 0x007CBBE0 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoalsWithTarget_007CBBE0(cAI_Subpack* self, int32_t targetId);
// @abi 0x007CBC90 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveGoalsWithBuddy_007CBC90(cAI_Subpack* self, int32_t buddyId);
// @abi 0x0046A290 void(ecx,s0)
extern "C" void cAI_Subpack_SetStance_0046A290(cAI_Subpack* self, int32_t stance);
// @abi 0x0043E7DC void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetDistance_0043E7DC(cAI_Subpack* self, int32_t which, word_t distance);
// @abi 0x007CB14C void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetIdleAnimRange_007CB14C(cAI_Subpack* self, int32_t first, int32_t last);
// @abi 0x00468AF0 void(ecx,s0)
extern "C" void cAI_Subpack_SetFlag578_00468AF0(cAI_Subpack* self, int32_t ignoreBoundary);
// @abi 0x0042B6A0 void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetHuntFollowMode_0042B6A0(cAI_Subpack* self, int32_t followLeader,
                                                            int32_t followMode);
// @abi 0x00468A30 eax(ecx)
extern "C" int32_t cAI_Subpack_GetMemberCount_00468A30(cAI_Subpack* self);

// @abi 0x00440DB0 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440F80 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_CopyIds_00440F80(aAI_EntityIDArray* self, int32_t* ids);
// @abi 0x004134CC eax(ecx,s0)
extern "C" int32_t aAI_EntityIDArray_Contains_004134CC(aAI_EntityIDArray* self, int32_t entityId);

// @abi 0x004681D0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_AddLeaderEnemy_004681D0(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x007B59D0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_RemoveLeaderEnemy_007B59D0(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x00434950 eax(ecx,s0,s1)
extern "C" int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);

// ---- Helpers the original also has as functions of the perform manager and the pack ----

static cAI_PerformManager_t* GetPerformManager(AIEntity_t* self)
{
    return reinterpret_cast<cAI_PerformManager_t*>(self->perform);
}

static AiSubpackEntry_t* GetSubpackEntries(cAI_Pack* pack)
{
    return reinterpret_cast<AiSubpackEntry_t*>(pack->subpacks);
}

static int32_t GetPackOwnerId(cAI_Pack* pack)
{
    return static_cast<AIEntity_t*>(pack->owner)->id;
}

// Takes the current action out of the sequence it plays in and releases it.
static void CancelCurrentAction(cAI_PerformManager_t* manager, AITask_t* task)
{
    int32_t sequenceId = MemoryBufferedStream_GetSize_0053AC60(task);
    cAI_PerformSequence_t_CancelTask_00453AF0(manager->sequences[0], sequenceId);
    cAI_PerformManager_t_ReleaseAction_00439210(manager);
}

// ---- Perform manager ----

// Cancels the entity's current action if it is the given task.
// @fn 0x00420720 void(ecx,s0)
extern "C" void AIEntity_t_CancelPerformRequest_00420720(AIEntity_t* self, int32_t taskId)
{
    cAI_PerformManager_t* manager = GetPerformManager(self);
    if (!manager) {
        return;
    }
    AITask_t* task = static_cast<AITask_t*>(manager->currentAction);
    if (task && aGEN_Array_IsAllocated_0056A9C0(task) == taskId) {
        CancelCurrentAction(manager, static_cast<AITask_t*>(manager->currentAction));
    }
}

// Cancels the entity's current action, whatever it is.
// @fn 0x00420730 void(ecx)
extern "C" void AIEntity_t_CancelCurrentPerform_00420730(AIEntity_t* self)
{
    cAI_PerformManager_t* manager = GetPerformManager(self);
    if (!manager) {
        return;
    }
    AITask_t* task = static_cast<AITask_t*>(manager->currentAction);
    if (task) {
        CancelCurrentAction(manager, task);
    }
}

// Tells the leader's pack that a member's task was cancelled. Only for tasks without a source.
// @fn 0x007ACE00 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_ReportTaskCancelled_007ACE00(AIEntity_t* self, int32_t taskId, int32_t memberId,
                                                        int32_t sourceId)
{
    if (sourceId == 0 && self->pack) {
        cAI_Pack_ForwardMessage_007CADE0(self->pack, taskId, memberId, 0, 0);
    }
}

// Tells the leader's pack that a member finished its task. Only for tasks without a source.
// @fn 0x00417930 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_ReportTaskComplete_00417930(AIEntity_t* self, int32_t taskId, int32_t memberId,
                                                       int32_t sourceId)
{
    if (sourceId == 0 && self->pack) {
        cAI_Pack_ForwardMessage_007CADE0(self->pack, taskId, memberId, 0, 1);
    }
}

// Drops the speech request if it is being spoken, else cancels it if it is the next in line.
// @fn 0x004207A0 void(ecx,s0)
extern "C" void AIEntity_t_CancelSpeechRequestById_004207A0(AIEntity_t* self, word_t requestId)
{
    cAI_PerformManager_t* manager = GetPerformManager(self);
    if (!cAI_PerformManager_t_ReleaseComms_007B8300(manager, requestId)) {
        cAI_PerformManager_t_CancelPendingComms_007B8360(manager, requestId);
    }
}

// ---- State ----

// @fn 0x004207B0 void(ecx,s0)
extern "C" void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state)
{
    self->debugState = state;
}

// @fn 0x004207C0 void(ecx,s0)
extern "C" void AIEntity_t_SetViewDistance_004207C0(AIEntity_t* self, float distance)
{
    self->viewDistance = distance;
    self->viewDistanceSq = distance * distance;
}

// True when the entity is scripted to idle, not activated, or in alert state 0 or 4.
// @fn 0x00421C10 eax(ecx)
extern "C" int32_t AIEntity_t_IsIdleOrInactive_00421C10(AIEntity_t* self)
{
    return self->idleScripted != 0 || self->isActivated == 0 || self->alertState == 0 || self->alertState == 4;
}

// @fn 0x00420810 eax(ecx)
extern "C" int32_t AIEntity_t_IsAlertState1_00420810(AIEntity_t* self)
{
    return self->idleScripted == 0 && self->alertState == 1;
}

// Notes whether the entity plays a gesture and marks its ped accordingly.
// @fn 0x00420830 void(ecx,s0)
extern "C" void AIEntity_t_SetGestureActive_00420830(AIEntity_t* self, int32_t active)
{
    AT(int32_t, self, 0x120) = active;  // gestureActive
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    if (active) {
        ped->autoPedFlags |= PED_FLAG_10;
        AT(uint32_t, self, 0x124) = g_AiFrameCounter_0075F71C;  // gestureFrame
    } else if (!(ped->autoPedFlags & PED_FLAG_1000)) {
        ped->autoPedFlags &= ~PED_FLAG_10;
    }
}

// Called while a gesture goes on; without it the gesture is ended after a frame.
// @fn 0x00420880 void(ecx)
extern "C" void AIEntity_t_KeepGestureAlive_00420880(AIEntity_t* self)
{
    if (AT(int32_t, self, 0x120)) {
        AT(uint32_t, self, 0x124) = g_AiFrameCounter_0075F71C;
    }
}

// AI identifier of the game entity in entityHandle, 0 without one.
// @fn 0x0046002C eax(ecx)
extern "C" word_t AIEntity_t_GetHandleIdentifier_0046002C(AIEntity_t* self)
{
    CEntity* entity = AT(CEntity*, self, 0x1C0);
    if (!entity) {
        return 0;
    }
    return CEntity_GetAiIdentifier_00411442(entity);
}

// @fn 0x004208E0 eax(ecx)
extern "C" int32_t AIEntity_t_IsCrouching_004208E0(AIEntity_t* self)
{
    if (!self->entityInterface) {
        return 0;
    }
    aAI_EntityInterface* entityInterface = self->entityInterface;
    return CallThis<int32_t>(VFUNC(entityInterface, 0x6C), entityInterface);
}

// Script override: makes the ped crouch or stand.
// @fn 0x00420930 void(ecx,s0)
extern "C" void AIEntity_t_SetCrouchOverride_00420930(AIEntity_t* self, int32_t crouch)
{
    self->crouchOverride = crouch;
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped && ped->motion) {
        ped->motion->m_crouch = crouch != 0;
    }
}

// Script override: makes the ped draw or put away its weapon.
// @fn 0x00420960 void(ecx,s0)
extern "C" void AIEntity_t_SetWeaponDrawnOverride_00420960(AIEntity_t* self, int32_t drawn)
{
    self->weaponDrawnOverride = drawn;
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped) {
        AT(int32_t, ped->m_pAim, 0x1EC) = drawn;
        AIEntity_t_SetWeaponDrawn_00420510(self, drawn);
    }
}

// Cuts off what the entity is saying.
// @fn 0x00420990 void(ecx)
extern "C" void AIEntity_t_StopAllPerforming_00420990(AIEntity_t* self)
{
    cAI_PerformManager_t* manager = GetPerformManager(self);
    if (manager && manager->audioTask) {
        AISpeech_t_AbortSpeech_0043A890(manager->audioTask->speech);
    }
}

// True in debug states 15h and 17h, else whether the entity is scripted to idle.
// @fn 0x00402D00 eax(ecx)
extern "C" int32_t AIEntity_t_IsScriptedOrDebugState_00402D00(AIEntity_t* self)
{
    if (self->debugState == 0x17 || self->debugState == 0x15) {
        return 1;
    }
    return self->idleScripted;
}

// ---- Things that happened in the last few frames ----

// Remembers the frame in which this entity, when it is a player, was reported hit.
// @fn 0x0044B970 void(ecx)
extern "C" void AIEntity_t_MarkPlayerHit_0044B970(AIEntity_t* self)
{
    if (self->id && IsPlayerIdentifier_0040FAA2(self->id)) {
        AT(uint32_t, self, 0x254) = g_AiFrameCounter_0075F71C;  // playerHitFrame
    }
}

// @fn 0x007ACE60 eax(ecx)
extern "C" int32_t AIEntity_t_WasPlayerHitRecently_007ACE60(AIEntity_t* self)
{
    if (self->id && IsPlayerIdentifier_0040FAA2(self->id)) {
        return g_AiFrameCounter_0075F71C < AT(uint32_t, self, 0x254) + 4;
    }
    return 0;
}

// Hands out flag20Value; true while it is less than three frames old.
// @fn 0x0040EF00 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetRecentFlag20Value_0040EF00(AIEntity_t* self, int32_t* value)
{
    *value = self->flag20Value;
    return g_AiFrameCounter_0075F71C < self->flag20Frame + 3;
}

// True for less than five frames after the frame in +260, which cAI_ControllerCombatMelee_OnEntityRemoved
// (004447A0) stores when the entity leaves melee combat.
// @fn 0x00420A60 eax(ecx)
extern "C" int32_t AIEntity_t_IsWithinFiveFrames_00420A60(AIEntity_t* self)
{
    return g_AiFrameCounter_0075F71C < AT(uint32_t, self, 0x260) + 5;
}

// Gives the task a new sequence id and starts it as the current action.
// @fn 0x00420A80 void(ecx,s0)
extern "C" void AIEntity_t_StartPerformRequest_00420A80(AIEntity_t* self, AITask_t* task)
{
    cAI_PerformManager_t* manager = GetPerformManager(self);
    Page_SetManager_00550570(task, NextTaskCounter_00439240());
    cAI_PerformManager_t_StartAction_007B8500(manager, task);
}

// ---- Subpacks (leaders only: these do not check for a missing pack) ----

// Creates a subpack with the given id. The original does not check that a slot was free.
// @fn 0x00420AD0 void(ecx,s0)
extern "C" void AIEntity_t_AddSubpack_00420AD0(AIEntity_t* self, int32_t subpackId)
{
    cAI_Pack* pack = self->pack;
    uint8_t slot = cAI_Pack_FindFreeSubpackSlot_004680D0(pack);
    cAI_Subpack* subpack = cAI_Pack_CreateSubpack_0045A2B0(pack);
    subpack->combatType = subpackId;
    AiSubpackEntry_t* entry = &GetSubpackEntries(pack)[slot];
    entry->id = subpackId;
    entry->subpack = subpack;
    pack->subpackCount++;
}

// @fn 0x00420AE0 void(ecx,s0)
extern "C" void AIEntity_t_RemoveSubpack_00420AE0(AIEntity_t* self, int32_t subpackId)
{
    cAI_Pack* pack = self->pack;
    cAI_Pack_DestroySubpackAt_007CACC0(pack, cAI_Pack_FindSubpackSlot_007CAD50(pack, subpackId));
    pack->subpackCount--;
}

// Returns 0 when there is no such subpack or it already has the goal.
// @fn 0x00420AF0 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_AddGoalToSubpack_00420AF0(AIEntity_t* self, int32_t subpackId, cAI_Goal_t* goal)
{
    cAI_Subpack* subpack = cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId);
    if (!subpack) {
        return 0;
    }
    return cAI_Subpack_AddGoal_0041D820(subpack, goal);
}

// @fn 0x00420B00 void(ecx,s0,s1)
extern "C" void AIEntity_t_RemoveGoalFromSubpack_00420B00(AIEntity_t* self, int32_t subpackId, cAI_Goal_t* goal)
{
    cAI_Subpack_RemoveGoalByName_007CBB50(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId), goal);
}

// @fn 0x00420B10 void(ecx,s0)
extern "C" void AIEntity_t_RemoveAllSubpackGoals_00420B10(AIEntity_t* self, int32_t subpackId)
{
    cAI_Subpack_RemoveAllGoals_007CBB00(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId));
}

// @fn 0x00420B20 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetSubpackCombatType_00420B20(AIEntity_t* self, int32_t subpackId, int32_t stance)
{
    cAI_Subpack_SetStance_0046A290(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId), stance);
}

// Sets one of the subpack's three distances; `which` is 0, 1 or 2.
// @fn 0x00420B30 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_SetSubpackDistances_00420B30(AIEntity_t* self, int32_t subpackId, int32_t which,
                                                        word_t distance)
{
    cAI_Subpack_SetDistance_0043E7DC(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId), which, distance);
}

// Sets the range of idle animations the subpack picks from; 0, 0 restores the default.
// @fn 0x00420B40 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_SetSubpackTimeRange_00420B40(AIEntity_t* self, int32_t subpackId, int32_t first,
                                                        int32_t last)
{
    cAI_Subpack_SetIdleAnimRange_007CB14C(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId), first, last);
}

// @fn 0x00420B50 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetSubpackIgnoreBoundary_00420B50(AIEntity_t* self, int32_t subpackId, int32_t ignore)
{
    cAI_Subpack_SetFlag578_00468AF0(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId), ignore);
}

// Sets how the subpack's members follow the leader in its hunt objectives.
// @fn 0x00420B80 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_SetSubpackHuntFollowMode_00420B80(AIEntity_t* self, int32_t subpackId,
                                                             int32_t followLeader, int32_t followMode)
{
    cAI_Subpack_SetHuntFollowMode_0042B6A0(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId), followLeader,
                                           followMode);
}

// ---- The pack's enemies, remembered under the id of the pack's owner ----

// @fn 0x00420B90 void(ecx,s0)
extern "C" void AIEntity_t_AddEnemy_00420B90(AIEntity_t* self, int32_t enemyId)
{
    cAI_LeaderMemoryManager_t_AddLeaderEnemy_004681D0(g_AiLeaderMemoryManager_006E6D80, GetPackOwnerId(self->pack),
                                                      enemyId);
}

// @fn 0x00420BA0 void(ecx,s0)
extern "C" void AIEntity_t_RemoveEnemy_00420BA0(AIEntity_t* self, int32_t enemyId)
{
    cAI_LeaderMemoryManager_t_RemoveLeaderEnemy_007B59D0(g_AiLeaderMemoryManager_006E6D80,
                                                         GetPackOwnerId(self->pack), enemyId);
}

// @fn 0x00420BB0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_HasEnemy_00420BB0(AIEntity_t* self, int32_t enemyId)
{
    return cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80,
                                                              GetPackOwnerId(self->pack), enemyId);
}

// ---- Subpack members ----

// Id of the subpack the pack member belongs to, NO_SUBPACK if none.
// @fn 0x00420BC0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetSubpackOfMember_00420BC0(AIEntity_t* self, int32_t memberId)
{
    cAI_Pack* pack = self->pack;
    if (!pack || pack->subpackCount == 0) {
        return NO_SUBPACK;
    }
    if (aAI_EntityIDArray_FindSlot_00440DB0(pack, memberId) == NO_MEMBER_SLOT) {
        return NO_SUBPACK;
    }
    const AiSubpackEntry_t* entries = GetSubpackEntries(pack);
    for (int i = 0; i < MAX_SUBPACKS; i++) {
        int32_t subpackId = entries[i].id;
        if (subpackId != NO_SUBPACK && aAI_EntityIDArray_Contains_004134CC(entries[i].subpack, memberId)) {
            return subpackId;
        }
    }
    return NO_SUBPACK;
}

// @fn 0x00420BE0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetSubpackMemberCount_00420BE0(AIEntity_t* self, int32_t subpackId)
{
    return cAI_Subpack_GetMemberCount_00468A30(cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId));
}

// Entity id of the index-th member of the subpack, 0 past the end.
// @fn 0x00420BF0 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_GetSubpackMemberByIndex_00420BF0(AIEntity_t* self, int32_t subpackId, uint32_t index)
{
    int32_t memberIds[MAX_SUBPACK_MEMBERS];
    cAI_Subpack* subpack = cAI_Pack_GetSubpackById_0041DFB0(self->pack, subpackId);
    uint8_t count = aAI_EntityIDArray_CopyIds_00440F80(subpack, memberIds);
    if (index >= count) {
        return 0;
    }
    return memberIds[index];
}

// Removes every goal aimed at the target from all of the leader's subpacks.
// @fn 0x00420C00 void(ecx,s0)
extern "C" void AIEntity_t_RemoveGoalsWithTarget_00420C00(AIEntity_t* self, int32_t targetId)
{
    cAI_Pack* pack = self->pack;
    if (!pack || pack->subpackCount == 0) {
        return;
    }
    const AiSubpackEntry_t* entries = GetSubpackEntries(pack);
    for (int i = 0; i < MAX_SUBPACKS; i++) {
        if (entries[i].id != NO_SUBPACK) {
            cAI_Subpack_RemoveGoalsWithTarget_007CBBE0(entries[i].subpack, targetId);
        }
    }
}

// Removes every goal about the buddy from all of the leader's subpacks.
// @fn 0x00420C10 void(ecx,s0)
extern "C" void AIEntity_t_RemoveGoalsWithBuddy_00420C10(AIEntity_t* self, int32_t buddyId)
{
    cAI_Pack* pack = self->pack;
    if (!pack || pack->subpackCount == 0) {
        return;
    }
    const AiSubpackEntry_t* entries = GetSubpackEntries(pack);
    for (int i = 0; i < MAX_SUBPACKS; i++) {
        if (entries[i].id != NO_SUBPACK) {
            cAI_Subpack_RemoveGoalsWithBuddy_007CBC90(entries[i].subpack, buddyId);
        }
    }
}
