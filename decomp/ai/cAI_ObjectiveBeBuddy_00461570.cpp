// cAI_ObjectiveBeBuddy, second part: the state machine of a buddy who follows a leader (follow,
// wait, spread out, fight), his speech, and the small tests it uses.
// Then the first functions of cAI_ObjectiveHuntEnemy: its investigate timers, member limits and
// controller calls.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    COMMAND_GENERIC_ACTION = 0x16,

    MAX_KNOWN_ENEMIES = 32,
    SLOT_STATE_10 = 10,

    // Speech
    RECENT_LINES = 5,
    NO_LINE = 0x35E3,
    LINES_PER_KIND = 6,
    FIRST_MOVING_LINE = 0x1A94,
    FIRST_WAITING_LINE = 0x1AA0,
    ANIM_PURPOSE_SPEECH = 0x22,  // (?)
    PHRASE_WAITING = 0x38,
    PHRASE_MOVING = 0x39,

    SOUND_INVESTIGATE_ABORTED = 0xC,  // (?)
};

// cAI_ObjectiveBeBuddy::state
enum BuddyState {
    BUDDY_NONE = 0,
    BUDDY_FOLLOW_LEADER = 1,
    BUDDY_GOTO_NODE = 2,
    BUDDY_PATH_TOWARDS_LEADER = 3,
    BUDDY_HOLD_NEAR_LEADER = 4,
    BUDDY_WAIT = 5,
    BUDDY_SPREAD_OUT = 6,
    BUDDY_RETREAT_NODE = 7,
    BUDDY_COMBAT_MELEE = 8,  // subpack stance 0 or 3
    BUDDY_COMBAT_GUN = 9,    // subpack stance 1 or 2
    BUDDY_FLAG_HOLD = 10,    // entered when perception flag 0x10000 of the buddy gets set
    BUDDY_STATE_11 = 11,
};

// cAI_ObjectiveHuntEnemy::state, which coordinator is running
enum HuntState {
    HUNT_NONE = 0,
    HUNT_KILL_ENEMY = 1,
    HUNT_SEARCH = 2,
    HUNT_INVESTIGATE = 3,
    HUNT_BOUNDARY = 4,
    HUNT_WATCH = 5,
    HUNT_GOTO_PED = 6,
    HUNT_SCRIPTED_ACTION = 7,
    HUNT_FOLLOW_LEADER = 8,
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" AIEntity_t* g_AiEntities_006E5B74[];
extern "C" uint8_t g_AiSoundManager_006E4B28[];
extern "C" uint8_t g_AiManager_006E5F78[];
extern "C" uint8_t g_AiLeaderMemoryManager_006E6D80[];

// The last five lines the buddy said, a ring
extern "C" uint8_t g_RecentLineIndex_006E7AFC;
extern "C" int32_t g_RecentLines_006E7B00[RECENT_LINES];
extern "C" int32_t g_RecentLinesReady_006E7B14;

// Squared distances at which the buddy gives up his target
extern "C" float g_GunDropDistanceSquared_006E7B18;
extern "C" float g_MeleeDropDistanceSquared_006E7B1C;

extern "C" uint8_t vt_cAI_ObjectiveBeBuddy_0063DB6C[];
extern "C" uint8_t vt_aAI_EntityIDArray_0063D178[];

// ---- Called functions ----

// @abi 0x00401000 eax()
extern "C" int32_t Random_00401000();
// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x00415C60 st0(ecx,s0)
extern "C" float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x007A9F00 eax(s0,s1,s2)
extern "C" void* Graph_FindDarkNeighbour_007A9F00(void* node, const Vec3* position, word_t a3);

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
extern "C" word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t preset);

// @abi 0x00440D40 void(ecx)
extern "C" void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
// @abi 0x00440FF0 void(ecx)
extern "C" void aAI_EntityIDArray_Allocate16_00440FF0(aAI_EntityIDArray* self);
// @abi 0x00441030 void(ecx)
extern "C" void aAI_Objective_ResetAllSlots_00441030(aAI_Objective* self);
// @abi 0x00441090 eax(ecx,s0:b)
extern "C" word_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t slot);
// @abi 0x004411E0 eax(ecx)
extern "C" void* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self);
// @abi 0x00441240 eax(ecx)
extern "C" word_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self);
// @abi 0x00441410 void(ecx)
extern "C" void aAI_Objective_ReleaseBusySlots_00441410(aAI_Objective* self);
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
extern "C" void aAI_Controller_Speak_007B91B0(void* self, int32_t entityId, int32_t animPurpose, int32_t phrase);

// @abi 0x0045E9A0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
extern "C" word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);

// @abi 0x0046D670 eax(s0)
extern "C" void* CreateCommand_0046D670(word_t type);
// @abi 0x00427AB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x0045D8D2 void(ecx,s0)
extern "C" void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);

// @abi 0x0040EF00 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetRecentFlag20Value_0040EF00(AIEntity_t* self, int32_t* value);
// @abi 0x0041D3F0 eax(ecx)
extern "C" Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x00420490 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingMeleeWeapon_00420490(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
extern "C" void* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004204F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x00420570 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x004205F0 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag20_004205F0(AIEntity_t* self);

// @abi 0x0040FAA2 eax(s0)
extern "C" int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x004344F0 void(ecx)
extern "C" void cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(void* self);
// @abi 0x007B5560 al(ecx,s0,s1)
extern "C" uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* ids);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
extern "C" void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped,
                                                               int32_t targetId);

// @abi 0x0042ABD0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsLeaderSneaking_0042ABD0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00435E50 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateLeaderInCombatTimer_00435E50(cAI_ObjectiveBeBuddy* self);
// @abi 0x00446510 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ResetFields_00446510(cAI_ObjectiveBeBuddy* self);
// @abi 0x004539D0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StopCombat_004539D0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00460C40 eax(ecx,s0:b)
extern "C" word_t cAI_ObjectiveBeBuddy_GetSlotState_00460C40(cAI_ObjectiveBeBuddy* self, uint8_t slot);
// @abi 0x00460CF0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ClearController_00460CF0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00460D00 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_DestroyController_00460D00(cAI_ObjectiveBeBuddy* self);
// @abi 0x00460E20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(cAI_ObjectiveBeBuddy* self);
// @abi 0x00460E80 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_StartGotoNode_00460E80(cAI_ObjectiveBeBuddy* self, void* node);
// @abi 0x00460EE0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_StartPathTowardsLeader_00460EE0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00460FC0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartHoldNearLeader_00460FC0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461020 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_StartSpreadOut_00461020(cAI_ObjectiveBeBuddy* self);
// @abi 0x004610F0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_StartRetreatNode_004610F0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461290 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_CancelSpeech_00461290(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461370 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(cAI_ObjectiveBeBuddy* self);
// @abi 0x004615D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldReposition_004615D0(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461A10 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartCombat_00461A10(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461B20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StopController_00461B20(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461B40 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(cAI_ObjectiveBeBuddy* self, float* distanceSquared);
// @abi 0x00462190 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateFlagHold_00462190(cAI_ObjectiveBeBuddy* self);
// @abi 0x004622A0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_CheckEngageEnemy_004622A0(cAI_ObjectiveBeBuddy* self);
// @abi 0x004623B0 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldDropTarget_004623B0(cAI_ObjectiveBeBuddy* self,
                                                                  float dropDistanceSquared);
// @abi 0x00462550 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateMembers_00462550(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C7140 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateBuddyThreat_007C7140(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C7380 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsBuddysTarget_007C7380(cAI_ObjectiveBeBuddy* self, int32_t enemyId);
// @abi 0x007C73F0 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_TurnBuddyToLeader_007C73F0(cAI_ObjectiveBeBuddy* self, int32_t onlyWithFlag40);
// @abi 0x007C7580 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_HasFlagJustSet_007C7580(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C7660 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartRepositionTimer_007C7660(cAI_ObjectiveBeBuddy* self);

// ---- Helpers ----

static int32_t LeaderId(const aAI_Objective* self)
{
    return (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
}

static int32_t BuddyId(const cAI_ObjectiveBeBuddy* self)
{
    return (int32_t)cAI_Goal_t_GetMemberId_0045EA00((cAI_Goal_t*)self->goal);
}

// ---- cAI_ObjectiveBeBuddy ----

// True once when the reposition timer has run out; clears it.
// @fn 0x00461570 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ConsumeRepositionTimer_00461570(cAI_ObjectiveBeBuddy* self)
{
    if (self->repositionTime == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->repositionTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    self->repositionTime = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Remembers the line and returns 1, or returns 0 when it is one of the last five.
// @fn 0x00461740 eax(s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsNewSpeechLine_00461740(int32_t line)
{
    if (g_RecentLinesReady_006E7B14 == 0) {
        for (int i = 0; i < RECENT_LINES; i++) {
            g_RecentLines_006E7B00[i] = NO_LINE;
        }
        g_RecentLineIndex_006E7AFC = 0;
        g_RecentLinesReady_006E7B14 = 1;
    }
    for (int i = 0; i < RECENT_LINES; i++) {
        if (g_RecentLines_006E7B00[i] == line) {
            return 0;
        }
    }
    g_RecentLines_006E7B00[g_RecentLineIndex_006E7AFC] = line;
    g_RecentLineIndex_006E7AFC++;
    if (g_RecentLineIndex_006E7AFC == RECENT_LINES) {
        g_RecentLineIndex_006E7AFC = 0;
    }
    return 1;
}

// Virtual. The header calls the first field "pack", but the subpack passes its owner, the leader's
// AIEntity_t.
// @fn 0x00461800 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveBeBuddy_Init_00461800(cAI_ObjectiveBeBuddy* self, AIEntity_t* owner, cAI_Subpack* subpack)
{
    cAI_ObjectiveBeBuddy_ResetFields_00446510(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->subpack = subpack;
    self->pack = (cAI_Pack*)owner;
    cAI_ObjectiveBeBuddy_ClearController_00460CF0(self);
    self->initialised = 1;
    aAI_Objective_ResetAllSlots_00441030(self);
}

// Virtual.
// @fn 0x00463030 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_Shutdown_00463030(cAI_ObjectiveBeBuddy* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    cAI_ObjectiveBeBuddy_DestroyController_00460D00(self);
    self->initialised = 0;
}

// Virtual.
// @fn 0x00461890 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_OnCombatTypeChanged_00461890(cAI_ObjectiveBeBuddy* self, word_t /*combatType*/)
{
    if (self->count != 0) {
        cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(self);
    }
}

// Switches three words of the buddy's combat object (their meaning is unknown) when his slot
// becomes busy, or idle in slot state 10.
// @fn 0x007C76C0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateLookFlags_007C76C0(cAI_ObjectiveBeBuddy* self)
{
    int32_t enabled = 1;
    if (aAI_Objective_GetSlotState_00441090(self, self->buddySlot) == 0 &&
        cAI_ObjectiveBeBuddy_GetSlotState_00460C40(self, self->buddySlot) == SLOT_STATE_10) {
        enabled = 0;
    }
    if (self->lookFlagsState == enabled) {
        return;
    }
    self->lookFlagsState = enabled;
    void* combat = g_AiPeds_006E5A70[BuddyId(self)]->m_pAim;
    AT(int32_t, combat, 0x13C) = enabled;
    AT(int32_t, combat, 0x144) = enabled;
    AT(int32_t, combat, 0x15C) = !enabled;
}

// Waits for the leader, or spreads out instead when that is asked for and possible.
// @fn 0x0042C1B6 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(cAI_ObjectiveBeBuddy* self, int32_t trySpreadOut)
{
    if (trySpreadOut && cAI_ObjectiveBeBuddy_StartSpreadOut_00461020(self)) {
        return;
    }
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = BUDDY_WAIT;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    AITaskParams_t_SetSubjectId_00427AB0(command, LeaderId(self));
    command->kind = 0;
    AITaskParams_t_SetStopMode_0045D8D2(command, 2);
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
    cAI_ObjectiveBeBuddy_StartRepositionTimer_007C7660(self);
}

// @fn 0x007C77C0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StopControllerAndReposition_007C77C0(cAI_ObjectiveBeBuddy* self)
{
    aAI_Objective_ReleaseBusySlots_00441410(self);
    cAI_ObjectiveBeBuddy_DestroyController_00460D00(self);
    cAI_ObjectiveBeBuddy_CancelSpeech_00461290(self);
    self->repositionTime = 0;
}

// Is the buddy the target of any enemy the leader knows?
// @fn 0x007C7810 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsAnyEnemyBuddysTarget_007C7810(cAI_ObjectiveBeBuddy* self)
{
    int32_t enemyIds[MAX_KNOWN_ENEMIES];
    const AIEntity_t* owner = (const AIEntity_t*)self->pack;
    uint8_t count =
        cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, owner->id, enemyIds);
    for (uint8_t i = 0; i < count; i++) {
        if (cAI_ObjectiveBeBuddy_IsBuddysTarget_007C7380(self, enemyIds[i])) {
            return 1;
        }
    }
    return 0;
}

// Is the leader within this distance of the buddy? False when either has no position.
// @fn 0x00461D60 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsLeaderCloserThan_00461D60(cAI_ObjectiveBeBuddy* self, float distance)
{
    float limitSquared = (float)((double)distance * distance);
    int32_t buddyId = BuddyId(self);
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[buddy->id];
    if (!ped) {
        return 0;
    }
    // The original tests the address of the position, which is never null in practice.
    uintptr_t buddyPosition = (uintptr_t)AT(uint8_t*, ped->clump, 0) + 0x70;
    if (buddyPosition == 0) {
        return 0;
    }
    int32_t leaderId = LeaderId(self);
    if (leaderId == 0) {
        return 0;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (!leader) {
        return 0;
    }
    const Vec3* leaderPosition = AIEntity_t_GetPosition_0041D3F0(leader);
    if (!leaderPosition) {
        return 0;
    }
    return limitSquared > Vec3DistanceSquared_00415C60((const Vec3*)buddyPosition, leaderPosition);
}

// A dark node next to a sneaking leader who is at most 5 units away, for a buddy with ped flag
// 0x20 and empty hands. Null when there is none.
// @fn 0x00461DF0 eax(ecx)
extern "C" void* cAI_ObjectiveBeBuddy_FindFlankNode_00461DF0(cAI_ObjectiveBeBuddy* self)
{
    AIEntity_t* buddy = g_AiEntities_006E5B74[BuddyId(self)];
    if (!AIEntity_t_HasPedFlag20_004205F0(buddy) || AIEntity_t_IsHoldingWeapon_004204F0(buddy) ||
        !cAI_ObjectiveBeBuddy_IsLeaderSneaking_0042ABD0(self)) {
        return nullptr;
    }
    int32_t leaderId = LeaderId(self);
    if (leaderId == 0) {
        return nullptr;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (!leader) {
        return nullptr;
    }
    const Vec3* buddyPosition = AIEntity_t_GetPosition_0041D3F0(buddy);
    const Vec3* leaderPosition = AIEntity_t_GetPosition_0041D3F0(leader);
    if (Vec3DistanceSquared_00415C60(buddyPosition, leaderPosition) > 25.0f) {
        return nullptr;
    }
    return Graph_FindDarkNeighbour_007A9F00(AIEntity_t_GetCurrentNode_004204B0(leader), leaderPosition, 0);
}

// Half of the time, and only when the leader is a player: picks one of six lines that was not used
// lately. The chosen line is not played here, so only the caller's own phrase is suppressed.
static int32_t PickLine(cAI_ObjectiveBeBuddy* self, const AIEntity_t* buddy, int32_t firstLine)
{
    if (!buddy || !IsPlayerIdentifier_0040FAA2(LeaderId(self))) {
        return 0;
    }
    if (Random_00401000() & 1) {
        return 0;
    }
    int32_t line;
    do {
        line = firstLine + (int32_t)((uint32_t)Random_00401000() % LINES_PER_KIND);
    } while (!cAI_ObjectiveBeBuddy_IsNewSpeechLine_00461740(line));
    return g_AiPeds_006E5A70[LeaderId(self)] != nullptr;
}

// @fn 0x007C78C0 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_SayMovingLine_007C78C0(cAI_ObjectiveBeBuddy* self, AIEntity_t* buddy)
{
    return PickLine(self, buddy, FIRST_MOVING_LINE);
}

// @fn 0x00461F70 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_SayWaitingLine_00461F70(cAI_ObjectiveBeBuddy* self, AIEntity_t* buddy)
{
    return PickLine(self, buddy, FIRST_WAITING_LINE);
}

// @fn 0x00461FE0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_Dtor_00461FE0(cAI_ObjectiveBeBuddy* self)
{
    self->vtable = (void**)vt_cAI_ObjectiveBeBuddy_0063DB6C;
    if (self->initialised) {
        cAI_ObjectiveBeBuddy_Shutdown_00463030(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// The first state: follow or wait, by ped flag 0x20 of the buddy.
// @fn 0x00462150 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateNone_00462150(cAI_ObjectiveBeBuddy* self)
{
    if (self->count == 0) {
        return;
    }
    if (AIEntity_t_HasPedFlag20_004205F0(g_AiEntities_006E5B74[self->ids[self->buddySlot]])) {
        cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
    } else {
        cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 1);
    }
}

// Stops the buddy (stop mode 7) with the nearest enemy as subject, or else the leader.
// @fn 0x00462230 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartFlagHold_00462230(cAI_ObjectiveBeBuddy* self)
{
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = BUDDY_FLAG_HOLD;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    command->kind = 0;
    AITaskParams_t_SetStopMode_0045D8D2(command, 7);
    float distanceSquared;  // not used
    int32_t subjectId = cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(self, &distanceSquared);
    if (subjectId == 0) {
        subjectId = LeaderId(self);
    }
    AITaskParams_t_SetSubjectId_00427AB0(command, subjectId);
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
}

// Speaks about moving on or waiting, unless ped flag 0x20 had the same value a moment ago.
// @fn 0x004624B0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_SayStateChangeLine_004624B0(cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = BuddyId(self);
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    int32_t moving = AIEntity_t_HasPedFlag20_004205F0(buddy);
    int32_t recentValue = 0;
    if (AIEntity_t_GetRecentFlag20Value_0040EF00(buddy, &recentValue) && moving == recentValue) {
        return;
    }
    if (moving) {
        if (!cAI_ObjectiveBeBuddy_SayMovingLine_007C78C0(self, buddy)) {
            aAI_Controller_Speak_007B91B0(self, buddyId, ANIM_PURPOSE_SPEECH, PHRASE_MOVING);
        }
    } else {
        if (!cAI_ObjectiveBeBuddy_SayWaitingLine_00461F70(self, buddy)) {
            aAI_Controller_Speak_007B91B0(self, buddyId, ANIM_PURPOSE_SPEECH, PHRASE_WAITING);
        }
    }
}

// Virtual.
// @fn 0x00462530 eax(ecx,s0:b)
extern "C" cAI_ObjectiveBeBuddy* cAI_ObjectiveBeBuddy_ScalarDeletingDtor_00462530(cAI_ObjectiveBeBuddy* self,
                                                                                  uint8_t flags)
{
    cAI_ObjectiveBeBuddy_Dtor_00461FE0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// What most states check first: an enemy to fight, then perception flag 0x10000. True when either
// made the buddy change state.
static bool ReactToEnemyOrFlag(cAI_ObjectiveBeBuddy* self)
{
    if (cAI_ObjectiveBeBuddy_CheckEngageEnemy_004622A0(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartCombat_00461A10(self);
        return true;
    }
    if (cAI_ObjectiveBeBuddy_HasFlagJustSet_007C7580(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartFlagHold_00462230(self);
        return true;
    }
    return false;
}

static void ChangeToWait(cAI_ObjectiveBeBuddy* self)
{
    cAI_ObjectiveBeBuddy_StopController_00461B20(self);
    cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 1);
    cAI_ObjectiveBeBuddy_SayStateChangeLine_004624B0(self);
}

static void ChangeToFollow(cAI_ObjectiveBeBuddy* self)
{
    cAI_ObjectiveBeBuddy_StopController_00461B20(self);
    cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
    cAI_ObjectiveBeBuddy_SayStateChangeLine_004624B0(self);
}

// @fn 0x00462650 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateFollow_00462650(cAI_ObjectiveBeBuddy* self)
{
    if (ReactToEnemyOrFlag(self)) {
        return;
    }
    if (!AIEntity_t_HasPedFlag20_004205F0(g_AiEntities_006E5B74[BuddyId(self)])) {
        ChangeToWait(self);
        return;
    }
    void* node = cAI_ObjectiveBeBuddy_FindFlankNode_00461DF0(self);
    if (node) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartGotoNode_00460E80(self, node);
    }
}

// @fn 0x004626E0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateGotoNode_004626E0(cAI_ObjectiveBeBuddy* self)
{
    if (ReactToEnemyOrFlag(self)) {
        return;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[BuddyId(self)];
    if (aAI_Objective_TakeDirty_00441240(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        if (!cAI_ObjectiveBeBuddy_StartPathTowardsLeader_00460EE0(self)) {
            cAI_ObjectiveBeBuddy_StartHoldNearLeader_00460FC0(self);
        }
    } else if (!AIEntity_t_HasPedFlag20_004205F0(buddy)) {
        ChangeToWait(self);
    }
}

// @fn 0x00462770 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdatePathTowardsLeader_00462770(cAI_ObjectiveBeBuddy* self)
{
    if (ReactToEnemyOrFlag(self)) {
        return;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[BuddyId(self)];
    if (aAI_Objective_TakeDirty_00441240(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartHoldNearLeader_00460FC0(self);
    } else if (!AIEntity_t_HasPedFlag20_004205F0(buddy)) {
        ChangeToWait(self);
    }
}

// @fn 0x00462800 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateHold_00462800(cAI_ObjectiveBeBuddy* self)
{
    if (ReactToEnemyOrFlag(self)) {
        return;
    }
    if (!AIEntity_t_HasPedFlag20_004205F0(g_AiEntities_006E5B74[BuddyId(self)])) {
        ChangeToWait(self);
    } else if (cAI_ObjectiveBeBuddy_IsLeaderSneaking_0042ABD0(self)) {
        cAI_ObjectiveBeBuddy_TurnBuddyToLeader_007C73F0(self, 1);
    } else {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
    }
}

// Like the other states, but leaving this one also stops the reposition timer.
// @fn 0x00462890 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateWait_00462890(cAI_ObjectiveBeBuddy* self)
{
    if (cAI_ObjectiveBeBuddy_CheckEngageEnemy_004622A0(self)) {
        cAI_ObjectiveBeBuddy_StopControllerAndReposition_007C77C0(self);
        cAI_ObjectiveBeBuddy_StartCombat_00461A10(self);
        return;
    }
    if (cAI_ObjectiveBeBuddy_HasFlagJustSet_007C7580(self)) {
        cAI_ObjectiveBeBuddy_StopControllerAndReposition_007C77C0(self);
        cAI_ObjectiveBeBuddy_StartFlagHold_00462230(self);
        return;
    }
    if (AIEntity_t_HasPedFlag20_004205F0(g_AiEntities_006E5B74[BuddyId(self)])) {
        cAI_ObjectiveBeBuddy_StopControllerAndReposition_007C77C0(self);
        cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
        cAI_ObjectiveBeBuddy_SayStateChangeLine_004624B0(self);
    } else if (cAI_ObjectiveBeBuddy_ShouldReposition_004615D0(self)) {
        cAI_ObjectiveBeBuddy_StopControllerAndReposition_007C77C0(self);
        cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 1);
    } else {
        cAI_ObjectiveBeBuddy_TurnBuddyToLeader_007C73F0(self, 1);
    }
}

// @fn 0x00462920 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateSpreadOut_00462920(cAI_ObjectiveBeBuddy* self)
{
    if (ReactToEnemyOrFlag(self)) {
        return;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[BuddyId(self)];
    if (aAI_Objective_TakeDirty_00441240(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        if (!cAI_ObjectiveBeBuddy_StartRetreatNode_004610F0(self)) {
            cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 0);
        }
    } else if (AIEntity_t_HasPedFlag20_004205F0(buddy)) {
        ChangeToFollow(self);
    }
}

// @fn 0x004629B0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateRetreatNode_004629B0(cAI_ObjectiveBeBuddy* self)
{
    if (ReactToEnemyOrFlag(self)) {
        return;
    }
    if (aAI_Objective_TakeDirty_00441240(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_TurnBuddyToLeader_007C73F0(self, 0);
        cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 0);
    } else if (AIEntity_t_HasPedFlag20_004205F0(g_AiEntities_006E5B74[BuddyId(self)])) {
        ChangeToFollow(self);
    }
}

// Handler of state 11, which goes to the flag hold as soon as its action is done.
// @fn 0x00462A40 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateState11_00462A40(cAI_ObjectiveBeBuddy* self)
{
    if (cAI_ObjectiveBeBuddy_HasFlagJustSet_007C7580(self)) {
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartFlagHold_00462230(self);
        return;
    }
    if (aAI_Objective_TakeDirty_00441240(self)) {
        BuddyId(self);  // result unused in the original
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        cAI_ObjectiveBeBuddy_StartFlagHold_00462230(self);
    }
}

// The melee fight ends when the stance changes to 1 or 2, the buddy has no melee weapon any more,
// or the target is to be dropped.
// @fn 0x00462A80 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldEndCombatStance03_00462A80(cAI_ObjectiveBeBuddy* self)
{
    int32_t stance = self->subpack->stance;
    if (stance == 1 || stance == 2) {
        return 1;
    }
    int32_t buddyId = BuddyId(self);
    if (buddyId != 0) {
        AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
        if (buddy && !AIEntity_t_IsHoldingMeleeWeapon_00420490(buddy)) {
            return 1;
        }
    }
    return cAI_ObjectiveBeBuddy_ShouldDropTarget_004623B0(self, g_MeleeDropDistanceSquared_006E7B1C);
}

// The same for the gun fight, with stances 0 and 3.
// @fn 0x00462AD0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldEndCombatStance12_00462AD0(cAI_ObjectiveBeBuddy* self)
{
    int32_t stance = self->subpack->stance;
    if (stance == 0 || stance == 3) {
        return 1;
    }
    int32_t buddyId = BuddyId(self);
    if (buddyId != 0) {
        AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
        if (buddy && !AIEntity_t_IsHoldingGun_00420570(buddy)) {
            return 1;
        }
    }
    return cAI_ObjectiveBeBuddy_ShouldDropTarget_004623B0(self, g_GunDropDistanceSquared_006E7B18);
}

// Ends the fight and picks the next state: another enemy, follow or wait.
static void LeaveCombat(cAI_ObjectiveBeBuddy* self)
{
    cAI_ObjectiveBeBuddy_StopCombat_004539D0(self);
    if (cAI_ObjectiveBeBuddy_CheckEngageEnemy_004622A0(self)) {
        cAI_ObjectiveBeBuddy_StartCombat_00461A10(self);
    } else if (AIEntity_t_HasPedFlag20_004205F0(g_AiEntities_006E5B74[BuddyId(self)])) {
        cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
    } else {
        cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 1);
    }
}

// @fn 0x00462B20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateCombatStance03_00462B20(cAI_ObjectiveBeBuddy* self)
{
    if (cAI_ObjectiveBeBuddy_ShouldEndCombatStance03_00462A80(self)) {
        LeaveCombat(self);
    }
}

// @fn 0x00462B70 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateCombatStance12_00462B70(cAI_ObjectiveBeBuddy* self)
{
    if (cAI_ObjectiveBeBuddy_ShouldEndCombatStance12_00462AD0(self)) {
        LeaveCombat(self);
    }
}

// Runs the handler of the state, then refreshes the player's cover probe when the state the buddy
// is in now is one where he moves or fights.
// @fn 0x00462BC0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateState_00462BC0(cAI_ObjectiveBeBuddy* self)
{
    switch (self->state) {
    case BUDDY_NONE:
        cAI_ObjectiveBeBuddy_UpdateNone_00462150(self);
        break;
    case BUDDY_FOLLOW_LEADER:
        cAI_ObjectiveBeBuddy_UpdateFollow_00462650(self);
        break;
    case BUDDY_GOTO_NODE:
        cAI_ObjectiveBeBuddy_UpdateGotoNode_004626E0(self);
        break;
    case BUDDY_PATH_TOWARDS_LEADER:
        cAI_ObjectiveBeBuddy_UpdatePathTowardsLeader_00462770(self);
        break;
    case BUDDY_HOLD_NEAR_LEADER:
        cAI_ObjectiveBeBuddy_UpdateHold_00462800(self);
        break;
    case BUDDY_WAIT:
        cAI_ObjectiveBeBuddy_UpdateWait_00462890(self);
        break;
    case BUDDY_SPREAD_OUT:
        cAI_ObjectiveBeBuddy_UpdateSpreadOut_00462920(self);
        break;
    case BUDDY_RETREAT_NODE:
        cAI_ObjectiveBeBuddy_UpdateRetreatNode_004629B0(self);
        break;
    case BUDDY_COMBAT_MELEE:
        cAI_ObjectiveBeBuddy_UpdateCombatStance03_00462B20(self);
        break;
    case BUDDY_COMBAT_GUN:
        cAI_ObjectiveBeBuddy_UpdateCombatStance12_00462B70(self);
        break;
    case BUDDY_FLAG_HOLD:
        cAI_ObjectiveBeBuddy_UpdateFlagHold_00462190(self);
        break;
    case BUDDY_STATE_11:
        cAI_ObjectiveBeBuddy_UpdateState11_00462A40(self);
        break;
    }

    switch (self->state) {
    case BUDDY_FOLLOW_LEADER:
    case BUDDY_GOTO_NODE:
    case BUDDY_PATH_TOWARDS_LEADER:
    case BUDDY_SPREAD_OUT:
    case BUDDY_RETREAT_NODE:
    case BUDDY_COMBAT_MELEE:
    case BUDDY_COMBAT_GUN:
    case BUDDY_STATE_11:
        cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(g_AiManager_006E5F78);
        break;
    }
}

// Virtual. The update of every frame, for a living buddy.
// @fn 0x00462CA0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_Update_00462CA0(cAI_ObjectiveBeBuddy* self)
{
    AIEntity_t* buddy = g_AiEntities_006E5B74[BuddyId(self)];
    if (!buddy || buddy->isDead) {
        return;
    }
    cAI_ObjectiveBeBuddy_UpdateBuddyThreat_007C7140(self);
    cAI_ObjectiveBeBuddy_UpdateLeaderInCombatTimer_00435E50(self);
    cAI_ObjectiveBeBuddy_UpdateState_00462BC0(self);
    cAI_ObjectiveBeBuddy_UpdateMembers_00462550(self);
    self->dirty = 0;
    if (self->state != BUDDY_NONE) {
        CallThis<void>(VFUNC(self->controller, 0x24), self->controller);
    }
}

// ---- cAI_ObjectiveHuntEnemy ----

// Virtual. How many members the current state needs and can use.
// @fn 0x00462D30 void(ecx,s0,s1)
extern "C" void cAI_ObjectiveHuntEnemy_GetMemberLimits_00462D30(cAI_ObjectiveHuntEnemy* self, uint8_t* minimum,
                                                                uint8_t* maximum)
{
    switch (self->state) {
    case HUNT_NONE:
        *minimum = 0;
        *maximum = 0;
        break;
    case HUNT_KILL_ENEMY:
    case HUNT_FOLLOW_LEADER:
        *minimum = self->minMembers;
        *maximum = self->maxMembers;
        break;
    case HUNT_SEARCH:
        *minimum = 1;
        *maximum = self->searchMaxMembers;
        break;
    case HUNT_BOUNDARY:
        *minimum = 1;
        if (self->boundaryMaxMembers == 0) {
            *minimum = 0;
        }
        *maximum = self->boundaryMaxMembers;
        break;
    case HUNT_INVESTIGATE:
    case HUNT_WATCH:
    case HUNT_GOTO_PED:
    case HUNT_SCRIPTED_ACTION:
        *minimum = 1;
        *maximum = 1;
        break;
    }
}

// Only a search takes a new maximum.
// @fn 0x00462E10 void(ecx,s0:b)
extern "C" void cAI_ObjectiveHuntEnemy_SetMaxMembers_00462E10(cAI_ObjectiveHuntEnemy* self, uint8_t maximum)
{
    if (self->state == HUNT_SEARCH) {
        self->searchMaxMembers = maximum;
    }
}

// Does nothing while the timer already runs.
// @fn 0x0046E3A0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartInvestigateTimer_0046E3A0(cAI_ObjectiveHuntEnemy* self)
{
    if (self->investigateTime != 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->investigateTime = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(5);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True when no investigate timer runs; one that has run out is cleared.
// @fn 0x007C7990 eax(ecx)
extern "C" int32_t cAI_ObjectiveHuntEnemy_ConsumeInvestigateTimer_007C7990(cAI_ObjectiveHuntEnemy* self)
{
    if (self->investigateTime == 0) {
        return 1;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->investigateTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    self->investigateTime = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Virtual. The coordinator that kills the enemy wants to know as well.
// @fn 0x00462EE0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_OnCombatTypeChanged_00462EE0(cAI_ObjectiveHuntEnemy* self, word_t combatType)
{
    if (self->state == HUNT_KILL_ENEMY) {
        CallThis<void>(VFUNC(self->controller, 0x34), self->controller, combatType);
    }
}

// Virtual. Breaks off an investigation: the investigator makes a sound about the enemy.
// @fn 0x00462F30 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_OnAbort_00462F30(cAI_ObjectiveHuntEnemy* self)
{
    if (self->state != HUNT_INVESTIGATE) {
        return;
    }
    int32_t investigatorId = self->investigatorId;
    if (investigatorId == 0) {
        return;
    }
    int32_t enemyId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, SOUND_INVESTIGATE_ABORTED,
                                                   g_AiPeds_006E5A70[investigatorId], enemyId);
    self->abortPending = 1;
}

// @fn 0x00462FD0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateController_00462FD0(cAI_ObjectiveHuntEnemy* self)
{
    self->dirty = 0;
    if (self->state != HUNT_NONE) {
        CallThis<void>(VFUNC(self->controller, 0x24), self->controller);
    }
}

// @fn 0x007C7A30 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StartReinvestigateTimer_007C7A30(cAI_ObjectiveHuntEnemy* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->reinvestigateTime = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(5);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}
