// The AI's squad coordinators for scripted actions, plain combat and guarding a place:
// cAI_CoordinateGenericAction, cAI_CoordinateGenericCombat and cAI_CoordinateGuard. The guard
// coordinator keeps a list of up to 16 enemies near its post and a record for each of its members.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_ControllerGuard.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_CoordinateGenericCombat.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_GuardMember_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_CoordinateGenericAction_0063D918[];
extern uint8_t vt_cAI_CoordinateGenericCombat_0063D95C[];

extern CAutoPed* g_AiPeds_006E5A70[65];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern int32_t g_AiFrameCounter_0075F71C;
}

// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
extern "C" int32_t Random_00401000();

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AA0 eax()
extern "C" int32_t cGEN_Timer_t_GetTime_00569AA0();
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// Positive durations are seconds; -1 to -6 are presets below two seconds.
// @abi 0x00569B70 eax(s0)
extern "C" int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t duration);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);

// @abi 0x0046D670 eax(s0)
extern "C" AITaskParams_t* CreateCommand_0046D670(int32_t type);
// @abi 0x007AAFF0 void(s0)
extern "C" void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x00428850 void(ecx)
extern "C" void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x00427B20 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
// @abi 0x00427AB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x00427E50 st0(ecx)
extern "C" float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x00427DB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x00427330 eax(ecx)
extern "C" void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x004272B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427D30 eax(ecx)
extern "C" int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00427460 void(ecx,s0)
extern "C" void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427980 void(ecx,s0)
extern "C" void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);

// @abi 0x00421130 void(ecx,s0)
extern "C" void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
// @abi 0x0043E000 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);
// @abi 0x004204F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x00420CD0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00420A90 void(ecx,s0)
extern "C" void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);

// @abi 0x007C1FD0 void(ecx)
extern "C" void aAI_Coordinator_Shutdown_007C1FD0(aAI_Coordinator* self);
// @abi 0x0043FCE0 void(ecx)
extern "C" void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self);
// @abi 0x0043FD20 void(ecx)
extern "C" void aAI_Coordinator_UpdateControllers_0043FD20(aAI_Coordinator* self);
// @abi 0x00440A90 void(ecx)
extern "C" void aAI_Coordinator_UpdateTaskWaits_00440A90(aAI_Coordinator* self);
// @abi 0x0043FDA0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ResetSlot_0043FDA0(aAI_Coordinator* self, uint8_t slot);
// @abi 0x0043FEB0 eax(ecx,s0:b)
extern "C" void* aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t slot);
// @abi 0x00440050 eax(ecx,s0:b)
extern "C" int32_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
// @abi 0x00440690 void(ecx,s0:b)
extern "C" void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
// @abi 0x004406E0 void(ecx)
extern "C" void aAI_Coordinator_SetObjectiveDirty_004406E0(aAI_Coordinator* self);
// @abi 0x004402E0 eax(ecx)
extern "C" cAI_ControllerGuard* aAI_Coordinator_CreateControllerGuard_004402E0(aAI_Coordinator* self);
// @abi 0x007BC040 void(ecx,s0,s1)
extern "C" void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type);
// @abi 0x007BBE20 void(ecx,s0,s1,s2)
extern "C" void aAI_Coordinator_Speak_007BBE20(aAI_Coordinator* self, int32_t entityId, int32_t animPurpose,
                                               int32_t secondAnimPurpose);

// @abi 0x004528C0 void(ecx)
extern "C" void cAI_CoordinateGenericAction_CreateStandIdle_004528C0(cAI_CoordinateGenericAction* self);
// @abi 0x00452940 void(ecx)
extern "C" void cAI_CoordinateGenericAction_CreatePathIdle_00452940(cAI_CoordinateGenericAction* self);
// @abi 0x00452EE0 void(ecx)
extern "C" void cAI_CoordinateGenericAction_CreateController_00452EE0(cAI_CoordinateGenericAction* self);
// @abi 0x004525E0 void(ecx)
extern "C" void cAI_CoordinateGenericAction_AssignIdleMembers_004525E0(cAI_CoordinateGenericAction* self);

// @abi 0x00453680 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_UpdateCombat_00453680(cAI_CoordinateGenericCombat* self);
// @abi 0x007C2600 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_AssignIdleMembers_007C2600(cAI_CoordinateGenericCombat* self);

// @abi 0x00453920 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ResetMember_00453920(cAI_CoordinateGuard* self, uint8_t slot);
// @abi 0x004539A0 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_SetMemberSpeechTimer_004539A0(cAI_CoordinateGuard* self, uint8_t slot, int32_t time);
// @abi 0x00453B90 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ResetEnemy_00453B90(cAI_CoordinateGuard* self, uint8_t enemyIndex);
// @abi 0x00454110 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_AddEnemy_00454110(cAI_CoordinateGuard* self, int32_t enemyId);
// @abi 0x00454140 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StartCombat_00454140(cAI_CoordinateGuard* self, uint8_t enemyIndex);
// @abi 0x00454490 eax(ecx,s0:b)
extern "C" word_t cAI_CoordinateGuard_RemoveEnemyController_00454490(cAI_CoordinateGuard* self, uint8_t enemyIndex);

namespace {

const uint8_t kNumSlots = 16;
const uint8_t kNoEnemy = 16;

// Values of the coordinators' controllerType and mode.
enum {
    kTypeCombatMelee = 2,
    kTypeCombatOpen = 4,  // (?) 00453290 uses the cover controller for it too, but it gets no node
    kTypeCombatCover = 5,
    kTypeStand = 0x10,  // the guard coordinator uses it for its guard controller
    kTypePath = 0x11,
    kTypeNone = 0x1A,
};

const int32_t kCommandParams = 0x15;
const int32_t kSightNone = 9;
const int32_t kAnimWarning = 6;
const int32_t kAnimNone = 0x22;

cAI_GuardEnemy_t& Enemy(cAI_CoordinateGuard* self, uint8_t index)
{
    return ((cAI_GuardEnemy_t*)self->enemies)[index];
}

cAI_GuardMember_t& Member(cAI_CoordinateGuard* self, uint8_t slot)
{
    return ((cAI_GuardMember_t*)self->members)[slot];
}

}  // namespace

// ---- cAI_CoordinateGenericAction ----

// @fn 0x007C2400 void(ecx)
extern "C" void cAI_CoordinateGenericAction_Destructor_007C2400(cAI_CoordinateGenericAction* self)
{
    self->vtable = (void**)vt_cAI_CoordinateGenericAction_0063D918;
    if (self->initialised) {
        aAI_Coordinator_Shutdown_007C1FD0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Takes members that signalled they are done off their controller. After a stand or path action
// they go on idling in the same way; after any other the objective is told to look again.
// @fn 0x007C2450 void(ecx)
extern "C" void cAI_CoordinateGenericAction_ReplaceFinishedMembers_007C2450(cAI_CoordinateGenericAction* self)
{
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
            if (self->controllerType == kTypeStand) {
                cAI_CoordinateGenericAction_CreateStandIdle_004528C0(self);
            } else if (self->controllerType == kTypePath) {
                cAI_CoordinateGenericAction_CreatePathIdle_00452940(self);
            } else {
                aAI_Coordinator_SetObjectiveDirty_004406E0(self);
            }
        }
        numSeen++;
        if (numSeen == self->count) {
            return;
        }
    }
}

// Destroys the coordinator and frees its memory when bit 0 of flags is set.
// @fn 0x00452EC0 eax(ecx,s0:b)
extern "C" void* cAI_CoordinateGenericAction_ScalarDeletingDestructor_00452EC0(cAI_CoordinateGenericAction* self,
                                                                               uint8_t flags)
{
    cAI_CoordinateGenericAction_Destructor_007C2400(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00452F80 void(ecx)
extern "C" void cAI_CoordinateGenericAction_Update_00452F80(cAI_CoordinateGenericAction* self)
{
    if (self->count == 0) {
        return;
    }
    cAI_CoordinateGenericAction_CreateController_00452EE0(self);
    cAI_CoordinateGenericAction_ReplaceFinishedMembers_007C2450(self);
    cAI_CoordinateGenericAction_AssignIdleMembers_004525E0(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
}

// ---- cAI_CoordinateGenericCombat ----

// Takes the enemy, the range and the way of fighting from the objective's instructions, which it
// then deletes.
// @fn 0x00452FB0 void(ecx,s0,s1)
extern "C" void cAI_CoordinateGenericCombat_SetInstructions_00452FB0(cAI_CoordinateGenericCombat* self,
                                                                     AITaskParams_t* params, aAI_Objective* objective)
{
    const int32_t kKindMelee = 10;
    const int32_t kKindCover = 11;
    const int32_t kKindOpen = 12;  // (?)

    int32_t kind = params->kind;
    self->objective = objective;
    if (kind == kKindMelee || kind == kKindCover || kind == kKindOpen) {
        if (kind == kKindMelee) {
            self->mode = kTypeCombatMelee;
        } else if (kind == kKindCover) {
            self->mode = kTypeCombatCover;
        } else {
            self->mode = kTypeCombatOpen;
        }
        self->enemyId = AITaskParams_t_GetSubjectId_00427B20(params);
        float radius = AITaskParams_t_GetRadius_00427E50(params);
        self->radiusSq = (float)((double)radius * radius);
        float outerRadius = (float)(radius + 3.0);
        self->outerRadiusSq = (float)((double)outerRadius * outerRadius);
    }
    if (kind == kKindCover) {
        void* node = AITaskParams_t_GetNode_00427330(params);
        AT(void*, self, 0x2D8) = node;
        if (node) {
            // 00453290 hands this to the cover controller as the radius around the node.
            AT(float, self, 0x2DC) = (float)AITaskParams_t_GetDuration_00427D30(params);
        }
    }
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// 0 while any controller exists, else 6.
// @fn 0x00453080 eax(ecx)
extern "C" int32_t cAI_CoordinateGenericCombat_GetAlertLevel_00453080(cAI_CoordinateGenericCombat* self)
{
    return self->numControllers != 0 ? 0 : 6;
}

// @fn 0x004530A0 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_ResetData_004530A0(cAI_CoordinateGenericCombat* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    AT(float, self, 0x2DC) = 0.0f;
    self->mode = kTypeNone;
    self->radiusSq = 0.0f;
    self->enemyId = 0;
    self->outerRadiusSq = 0.0f;
    AT(void*, self, 0x2D8) = nullptr;
}

// Takes members that signalled they are done off their controller and has the objective look again.
// @fn 0x007C2550 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_ReleaseFinishedMembers_007C2550(cAI_CoordinateGenericCombat* self)
{
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
            aAI_Coordinator_SetObjectiveDirty_004406E0(self);
        }
        numSeen++;
        if (numSeen == self->count) {
            return;
        }
    }
}

// @fn 0x007C2750 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_Destructor_007C2750(cAI_CoordinateGenericCombat* self)
{
    self->vtable = (void**)vt_cAI_CoordinateGenericCombat_0063D95C;
    if (self->initialised) {
        aAI_Coordinator_Shutdown_007C1FD0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Destroys the coordinator and frees its memory when bit 0 of flags is set.
// @fn 0x004534A0 eax(ecx,s0:b)
extern "C" void* cAI_CoordinateGenericCombat_ScalarDeletingDestructor_004534A0(cAI_CoordinateGenericCombat* self,
                                                                               uint8_t flags)
{
    cAI_CoordinateGenericCombat_Destructor_007C2750(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004536B0 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_Update_004536B0(cAI_CoordinateGenericCombat* self)
{
    cAI_CoordinateGenericCombat_UpdateCombat_00453680(self);
    cAI_CoordinateGenericCombat_ReleaseFinishedMembers_007C2550(self);
    cAI_CoordinateGenericCombat_AssignIdleMembers_007C2600(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
}

// ---- cAI_CoordinateGuard: set-up and members ----

// @fn 0x004536E0 void(ecx)
extern "C" void cAI_CoordinateGuard_ResetData_004536E0(cAI_CoordinateGuard* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    self->radius = 0.0f;
    self->guardNode = nullptr;
    self->engageRadiusSq = 0.0f;
    self->guardPosition = nullptr;
    self->outerRadiusSq = 0.0f;
    self->isLargeRadius = 0;
    self->edgeRadius = 0.0f;
    self->facePosition[3] = 0.0f;
    self->facePosition[2] = 0.0f;
    self->facePosition[1] = 0.0f;
    self->facePosition[0] = 0.0f;
    self->hasFacePosition = 0;
    self->protectedEntityId = 0;
    self->value304 = 0;
    self->blindCombat = 0;
    self->alertTimer = 0;
    self->lastUpdateFrame = 0;
    self->alertLevel = kSightNone;
    AT(int32_t, self, 0xA5C) = 0;
}

// Puts a member that leaves its controller into alert state 4.
// @fn 0x004537B0 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_OnEntityRemoved_004537B0(cAI_CoordinateGuard* self, uint8_t slot)
{
    int32_t id = self->ids[slot];
    g_AiPeds_006E5A70[id]->autoPedFlags |= 0x100;
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    AIEntity_t_SetAlertState_00421130(entity, 4);
    AT(int32_t, entity, 0x100) = 0;
    AT(int32_t, entity, 0x104) = 1;
}

// Starts the ten second alert timer if any enemy is known.
// @fn 0x007C27A0 void(ecx)
extern "C" void cAI_CoordinateGuard_StartAlertTimer_007C27A0(cAI_CoordinateGuard* self)
{
    if (self->numEnemies == 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->alertTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(10);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x00425020 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_SetMemberEngaged_00425020(cAI_CoordinateGuard* self, uint8_t slot, int32_t engaged)
{
    Member(self, slot).engaged = engaged;
}

// Whether the member's speech timer has just run out; clears it if so.
// @fn 0x007C2810 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateGuard_CheckMemberSpeechTimer_007C2810(cAI_CoordinateGuard* self, uint8_t slot)
{
    cAI_GuardMember_t& member = Member(self, slot);
    int32_t endTime = member.speechTimer;
    if (endTime == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(endTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    member.speechTimer = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x00453A20 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateGuard_HasMemberSpeechTimer_00453A20(cAI_CoordinateGuard* self, uint8_t slot)
{
    return Member(self, slot).speechTimer != 0;
}

// The member may call out again in 9 to 14 seconds.
// @fn 0x007C28C0 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StartMemberCommsTimer_007C28C0(cAI_CoordinateGuard* self, uint8_t slot)
{
    uint32_t delayMs = (uint32_t)Random_00401000() % 5000 + 9000;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    Member(self, slot).commsTimer = (int32_t)((uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delayMs);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Whether the member may call out now; restarts its timer if so.
// @fn 0x007C2950 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateGuard_CheckMemberCommsTimer_007C2950(cAI_CoordinateGuard* self, uint8_t slot)
{
    int32_t endTime = Member(self, slot).commsTimer;
    if (endTime != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        int32_t hasPassed = cGEN_Timer_t_HasPassed_00569AB0(endTime);
        cGEN_Timer_t_Dtor_00569B60(&timer);
        if (!hasPassed) {
            return 0;
        }
    }
    cAI_CoordinateGuard_StartMemberCommsTimer_007C28C0(self, slot);
    return 1;
}

// ---- cAI_CoordinateGuard: enemies ----

// @fn 0x00453C40 void(ecx)
extern "C" void cAI_CoordinateGuard_ClearEnemiesSeen_00453C40(cAI_CoordinateGuard* self)
{
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        Enemy(self, i).seen = 0;
    }
}

// Copies an enemy record (operator=).
// @fn 0x00453C70 eax(ecx,s0)
extern "C" cAI_GuardEnemy_t* cAI_GuardEnemy_t_Assign_00453C70(cAI_GuardEnemy_t* self, const cAI_GuardEnemy_t* other)
{
    self->entityId = other->entityId;
    self->controllerType = other->controllerType;
    self->state = other->state;
    self->controller = other->controller;
    self->seen = other->seen;
    self->delayTimer = other->delayTimer;
    self->active = other->active;
    self->leaveTimer = other->leaveTimer;
    self->leaveTimerSet = other->leaveTimerSet;
    AT(int32_t, self, 0x24) = AT(int32_t, other, 0x24);
    AT(int32_t, (&AT(uint8_t, self, 0x24)), 4) = AT(int32_t, (&AT(uint8_t, other, 0x24)), 4);
    self->numMembers = other->numMembers;
    for (int i = 0; i < 4; i++) {
        self->position[i] = other->position[i];
    }
    self->node = other->node;
    for (int i = 0; i < 4; i++) {
        AT(float, (&AT(uint8_t, self, 0x44)), i * 4) = AT(float, (&AT(uint8_t, other, 0x44)), i * 4);
    }
    self->stopDistanceSq = other->stopDistanceSq;
    self->intercept = other->intercept;
    self->timer5C = other->timer5C;
    return self;
}

// The enemy's index in the list, or 16 when it is not there.
// @fn 0x00453D10 al(ecx,s0)
extern "C" uint8_t cAI_CoordinateGuard_FindEnemy_00453D10(cAI_CoordinateGuard* self, int32_t enemyId)
{
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        if (Enemy(self, i).entityId == enemyId) {
            return i;
        }
    }
    return kNoEnemy;
}

// The smallest and largest number of members on any active enemy; both 0 when there is none or
// the enemy timers were not updated this frame.
// @fn 0x007C2A10 void(ecx,s0,s1)
extern "C" void cAI_CoordinateGuard_GetMemberCountRange_007C2A10(cAI_CoordinateGuard* self, uint8_t* minOut,
                                                                 uint8_t* maxOut)
{
    *minOut = 0;
    *maxOut = 0;
    if (self->numEnemies == 0 || self->lastUpdateFrame != g_AiFrameCounter_0075F71C) {
        return;
    }
    uint8_t fewest = 0;
    uint8_t most = 0;
    bool foundActive = false;
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        const cAI_GuardEnemy_t& enemy = Enemy(self, i);
        if (!enemy.active) {
            continue;
        }
        if (!foundActive) {
            foundActive = true;
            fewest = enemy.numMembers;
            most = enemy.numMembers;
            continue;
        }
        if (enemy.numMembers > most) {
            most = enemy.numMembers;
        }
        if (enemy.numMembers < fewest) {
            fewest = enemy.numMembers;
        }
    }
    *minOut = fewest;
    *maxOut = most;
}

// Index of the first active enemy with this many members on it. Also 0 when there is none.
// @fn 0x00453DD0 al(ecx,s0:b)
extern "C" uint8_t cAI_CoordinateGuard_FindEnemyWithMemberCount_00453DD0(cAI_CoordinateGuard* self, uint8_t numMembers)
{
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        const cAI_GuardEnemy_t& enemy = Enemy(self, i);
        if (enemy.active && enemy.numMembers == numMembers) {
            return i;
        }
    }
    return 0;
}

// Whether the alert timer is still running; clears it once it has run out.
// @fn 0x007C2A90 eax(ecx)
extern "C" int32_t cAI_CoordinateGuard_IsAlertTimerRunning_007C2A90(cAI_CoordinateGuard* self)
{
    if (self->alertTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(self->alertTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 1;
    }
    self->alertTimer = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 0;
}

// Once a frame, makes every enemy active whose delay timer is over or was never set.
// Returns the number of active enemies.
// @fn 0x007C2B50 al(ecx)
extern "C" uint8_t cAI_CoordinateGuard_UpdateEnemyTimers_007C2B50(cAI_CoordinateGuard* self)
{
    if (self->lastUpdateFrame != g_AiFrameCounter_0075F71C) {
        for (uint8_t i = 0; i < self->numEnemies; i++) {
            cAI_GuardEnemy_t& enemy = Enemy(self, i);
            int32_t endTime = enemy.delayTimer;
            enemy.active = 1;
            if (endTime != 0) {
                cGEN_Timer_t timer;
                cGEN_Timer_t_Ctor_00569A90(&timer);
                if (cGEN_Timer_t_HasPassed_00569AB0(endTime)) {
                    enemy.delayTimer = 0;
                } else {
                    enemy.active = 0;
                }
                cGEN_Timer_t_Dtor_00569B60(&timer);
            }
        }
        self->lastUpdateFrame = g_AiFrameCounter_0075F71C;
    }

    uint8_t numActive = 0;
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        if (Enemy(self, i).active) {
            numActive++;
        }
    }
    return numActive;
}

// Takes the enemy off every member's list of visible enemies.
// @fn 0x0041EB10 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_ForgetEnemyForMembers_0041EB10(cAI_CoordinateGuard* self, int32_t enemyId)
{
    if (enemyId == 0) {
        return;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return;
        }
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        numSeen++;
        AIEntity_t* entity = g_AiEntities_006E5B74[id];
        if (entity) {
            AIEntity_t_SetEnemyVisible_0043E000(entity, enemyId, 0);
        }
    }
}

// Takes a member off its controller: through vtable slot 6 when the controller belongs to one of
// the enemies, else directly.
// @fn 0x00453F90 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ReleaseMember_00453F90(cAI_CoordinateGuard* self, uint8_t slot)
{
    if (self->numEnemies == 0) {
        aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        return;
    }
    void* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (!controller) {
        return;
    }
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        if (Enemy(self, i).controller == controller) {
            CallThis<void>(VFUNC(self, 0x18), self, slot);
            return;
        }
    }
    aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
}

// Sets the enemy's timer 5C to 250 ms from now.
// @fn 0x007C2C70 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StartEnemyTimer5C_007C2C70(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    if (enemyIndex >= self->numEnemies) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    Enemy(self, enemyIndex).timer5C = cGEN_Timer_t_GetTimeFromNow_00569B70(-3);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x00454050 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ClearEnemyTimer5C_00454050(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    if (enemyIndex < self->numEnemies) {
        Enemy(self, enemyIndex).timer5C = 0;
    }
}

// Whether the enemy's timer 5C is over or not set; clears it when it has run out.
// @fn 0x007C2CF0 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateGuard_IsEnemyTimer5CExpired_007C2CF0(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    if (enemyIndex >= self->numEnemies) {
        return 0;
    }
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    if (enemy.timer5C != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (!cGEN_Timer_t_HasPassed_00569AB0(enemy.timer5C)) {
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return 0;
        }
        cAI_CoordinateGuard_ClearEnemyTimer5C_00454050(self, enemyIndex);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    return 1;
}

// Ends the action against an enemy and starts its timer 5C.
// @fn 0x0043D270 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StopEnemyWithTimer_0043D270(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_CoordinateGuard_StartEnemyTimer5C_007C2C70(self, enemyIndex);
    cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
    AT(int32_t, self, 0xA5C) = 0;
}

// Ends the action against an enemy.
// @fn 0x00431540 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StopEnemy_00431540(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
    AT(int32_t, self, 0xA5C) = 0;
}

// Whether any member has some sight of the enemy. Always 0 for an enemy that is unknown to the AI
// or for which IsHoldingWeapon is true.
// @fn 0x007C2F50 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(cAI_CoordinateGuard* self, int32_t enemyId)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy || AIEntity_t_IsHoldingWeapon_004204F0(enemy)) {
        return 0;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        numSeen++;
        AIEntity_t* member = g_AiEntities_006E5B74[id];
        if (member && AIEntity_t_GetSightLevel_00420CD0(member, enemyId) != kSightNone) {
            return 1;
        }
    }
    return 0;
}

// ---- cAI_CoordinateGuard: controllers, speech and slots ----

// Creates the controller that stands guard and gives it the post, the radius, where to face, whom
// to protect and the alert level.
// @fn 0x00454930 void(ecx)
extern "C" void cAI_CoordinateGuard_CreateGuardController_00454930(cAI_CoordinateGuard* self)
{
    cAI_ControllerGuard* controller = aAI_Coordinator_CreateControllerGuard_004402E0(self);
    aAI_Coordinator_AddController_007BC040(self, (aAI_Controller*)controller, kTypeStand);

    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    AITaskParams_t_SetNode_004272B0(params, self->guardNode);
    AITaskParams_t_SetRadius_00427DB0(params, self->radius);
    if (self->hasFacePosition) {
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)self->facePosition);
    }
    AITaskParams_t_SetSubjectId_00427AB0(params, self->protectedEntityId);
    AITaskParams_t_SetContactLevel_00427980(params, self->alertLevel);
    CallThis<void>(VFUNC(controller, 0x2C), controller, params, self);
}

// Has the member give a warning and keeps it busy for 666 ms.
// @fn 0x007C3000 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_SayGuardWarning_007C3000(cAI_CoordinateGuard* self, uint8_t slot)
{
    aAI_Coordinator_Speak_007BBE20(self, self->ids[slot], kAnimWarning, kAnimNone);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    cAI_CoordinateGuard_SetMemberSpeechTimer_004539A0(self, slot, cGEN_Timer_t_GetTimeFromNow_00569B70(-5));
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Breaks off the member's warning.
// @fn 0x00454B70 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StopMemberSpeech_00454B70(cAI_CoordinateGuard* self, uint8_t slot)
{
    int32_t id = self->ids[slot];
    if (id == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    if (entity) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, kAnimWarning);
    }
}

// @fn 0x004551A0 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ResetSlot_004551A0(cAI_CoordinateGuard* self, uint8_t slot)
{
    cAI_CoordinateGuard_ResetMember_00453920(self, slot);
    aAI_Coordinator_ResetSlot_0043FDA0(self, slot);
}

// @fn 0x004551C0 void(ecx)
extern "C" void cAI_CoordinateGuard_ResetEnemies_004551C0(cAI_CoordinateGuard* self)
{
    for (uint8_t i = 0; i < kNumSlots; i++) {
        cAI_CoordinateGuard_ResetEnemy_00453B90(self, i);
    }
    self->numEnemies = 0;
}

// Adds an enemy, fights it at once and lets members be shared out to it after 666 ms.
// @fn 0x007C34B0 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_AddEnemyCombat_007C34B0(cAI_CoordinateGuard* self, int32_t enemyId)
{
    cAI_CoordinateGuard_AddEnemy_00454110(self, enemyId);
    uint8_t enemyIndex = cAI_CoordinateGuard_FindEnemy_00453D10(self, enemyId);
    cAI_CoordinateGuard_StartCombat_00454140(self, enemyIndex);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    Enemy(self, enemyIndex).delayTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-5);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}
