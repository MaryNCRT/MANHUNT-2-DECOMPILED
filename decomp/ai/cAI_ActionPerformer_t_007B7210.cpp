// cAI_ActionPerformer_t (turns an AI action instruction into something the character does) and
// the queue of instructions waiting for the action, anim and audio tasks (cAI_PerformTaskQueue_t).
//
// The Perform functions return 1 when the instruction is dealt with and 0 when it has to be tried
// again. All of them do nothing while the AI entity is busy using an object (useActActive).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_IdlePathNode_t.h"
#include "mh2/classes/cAI_PerformQueueEntry_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"

enum {
    ACT_USE = 10,           // CAutoPed::actState
    PED_FLAG_LOOK_AT = 4,   // CAutoPed::autoPedFlags: lookAtPosition is set

    ENTRY_NEW = 0,          // cAI_PerformQueueEntry_t::state
    ENTRY_RUNNING = 1,
    ENTRY_RUNNING_PARALLEL = 2,  // running, but the next entry may run beside it (anim wait mode 1)

    ENTRY_ACTION = 0,       // cAI_PerformQueueEntry_t::type
    ENTRY_ANIM = 1,
    ENTRY_AUDIO = 2,
    ENTRY_COMMS_START = 3,
    ENTRY_COMMS_END = 4,    // ends a group of entries
};

extern "C" {
// @abi 0x00420470 eax(ecx)
CAutoPed* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x00420510 void(ecx,s0)
void AIEntity_t_SetWeaponDrawn_00420510(AIEntity_t* self, int32_t drawn);
// @abi 0x00420570 eax(ecx)
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x00420EC0 eax(ecx,s0:b)
cAI_IdlePathNode_t* AIEntity_t_GetIdleSlotEntry_00420EC0(AIEntity_t* self, uint8_t index);
// @abi 0x00421150 eax(ecx)
int32_t AIEntity_t_IsInIdleState_00421150(AIEntity_t* self);
// @abi 0x00437590 eax(ecx)
int32_t AIEntity_t_IsCrouchRequested_00437590(AIEntity_t* self);
// @abi 0x004375B0 eax(ecx)
int32_t AIEntity_t_IsWeaponDrawnRequested_004375B0(AIEntity_t* self);

// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, void* entity);
// @abi 0x0042C222 eax(ecx,s0)
CAutoPed* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);

// Returns the word at 1C of any object: weapon mode of an instruction, active queue of a task.
// @abi 0x004271E0 eax(ecx)
word_t Sub_004271E0(void* self);
// @abi 0x00427230 eax(ecx)
Vec4* AITaskParams_t_GetOptionalVector_00427230(AITaskParams_t* self);
// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427400 eax(ecx)
void* AITaskParams_t_GetTarget_00427400(AITaskParams_t* self);
// @abi 0x00427510 eax(ecx)
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
// @abi 0x004275D0 eax(ecx)
Vec4* AITaskParams_t_GetSecondPosition_004275D0(AITaskParams_t* self);
// @abi 0x00427690 eax(ecx)
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
// @abi 0x00427D30 eax(ecx)
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00427E50 st0(ecx)
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);

// @abi 0x0042BAF6 eax(ecx,s0,s1)
int32_t CAutoPed_StartBlindMeleeCombat_0042BAF6(CAutoPed* self, void* node, Vec4* position);
// @abi 0x0051CD20 eax(ecx)
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
// @abi 0x0051CE90 eax(ecx,s0)
int32_t CAutoPed_StartUse_0051CE90(CAutoPed* self, void* target);
// @abi 0x0051CFC0 eax(ecx,s0,s1,s2,s3)
int32_t CAutoPed_StartBlindGunCombatA_0051CFC0(CAutoPed* self, void* node, Vec4* position, Vec4* secondPosition,
                                               float radius);
// @abi 0x0051D080 eax(ecx,s0,s1,s2,s3)
int32_t CAutoPed_StartBlindGunCombatC_0051D080(CAutoPed* self, void* node, Vec4* position, void* target, float radius);
// @abi 0x0051D120 eax(ecx,s0,s1)
int32_t CAutoPed_StartEvade_0051D120(CAutoPed* self, void* target, float distance);
// @abi 0x0051D170 eax(ecx,s0,s1,s2)
int32_t CAutoPed_StartOrbit_0051D170(CAutoPed* self, void* target, float radius, float duration);
// @abi 0x0051D230 eax(ecx)
word_t Sub_0051D230(CAutoPed* self);
// @abi 0x0051D300 eax(ecx)
int32_t CAutoPed_IsActFinished_0051D300(CAutoPed* self);
// @abi 0x0051D450 void(ecx)
void CAutoPed_SetMotionTurnLimit075_0051D450(CAutoPed* self);
// @abi 0x0051D460 void(ecx)
void CAutoPed_SetMotionTurnLimit050_0051D460(CAutoPed* self);
// @abi 0x0051D470 void(ecx)
void CAutoPed_ClearMotionTurnLimit_0051D470(CAutoPed* self);
// @abi 0x0051E690 eax(ecx)
int32_t CAutoPed_IsUseActPhase3_0051E690(CAutoPed* self);
// @abi 0x0051E6B0 eax(ecx)
int32_t CAutoPed_IsBlindMeleePhase3_0051E6B0(CAutoPed* self);
// @abi 0x0051E790 void(ecx,s0)
void CAutoPed_SetPatrolPath_0051E790(CAutoPed* self, LinkedList_t* waitPoints);
// @abi 0x0051EF60 eax(ecx,s0)
int32_t CAutoPed_StartActGoto_0051EF60(CAutoPed* self, void* target);
// @abi 0x0051F030 eax(ecx,s0)
int32_t CAutoPed_StartActCoverSeek0_0051F030(CAutoPed* self, void* target);
// @abi 0x0051F090 eax(ecx,s0)
int32_t CAutoPed_StartActCoverSeek1_0051F090(CAutoPed* self, void* target);
// @abi 0x0051F0F0 eax(ecx,s0)
int32_t CAutoPed_StartActCoverSeek2_0051F0F0(CAutoPed* self, void* target);
// @abi 0x0051F210 eax(ecx,s0)
int32_t CAutoPed_StartActMeleeAttack_0051F210(CAutoPed* self, void* target);
// @abi 0x0051F280 eax(ecx,s0)
int32_t CAutoPed_StartActMeleeDefend_0051F280(CAutoPed* self, void* target);
// @abi 0x0051F340 eax(ecx,s0)
int32_t CAutoPed_StartActGunCombat0_0051F340(CAutoPed* self, void* target);
// @abi 0x00473FD0 eax(ecx)
int32_t PedCondition_t_StartTimedState_00473FD0(PedCondition_t* self);
// @abi 0x00474010 void(ecx)
void PedCondition_t_ClearTimedState_00474010(PedCondition_t* self);

// Also the base reset of the action performer: clears the words at 4, 8 and C when word 0 is 0.
// @abi 0x0046D360 void(ecx)
void AiSenses_t_ResetFields_0046D360(void* self);
// @abi 0x0041BE80 void(s0)
void modAI_Delete_0041BE80(void* object);
// @abi 0x0041CB50 eax()
CGraphPath* CreateGraphPath_0041CB50();
// @abi 0x004C6AB0 void(ecx)
void CGraphPath_StepForward_004C6AB0(CGraphPath* self);
// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x007B7970 eax(ecx,s0)
void* cLinkedList_t_Append_007B7970(LinkedList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(LinkedList_t* self);

// @abi 0x004353E0 void(ecx,s0)
void aAI_PerformTask_AddQueue_004353E0(aAI_PerformTask* self, cAI_PerformTaskQueue_t* queue);
// @abi 0x00435430 void(ecx)
void aAI_PerformTask_ClearActiveQueue_00435430(aAI_PerformTask* self);
// The state starts at cAI_AnimPlayer_t::active.
// @abi 0x0044DA30 eax(s0)
word_t cAI_AnimPlayer_t_ResetState_0044DA30(int32_t* state);
// @abi 0x00463D20 void(ecx,s0)
void cAI_PerformSequence_t_OnTaskCancelled_00463D20(cAI_PerformSequence_t* self, int32_t taskId);
// @abi 0x007B7D30 void(ecx,s0)
void cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(cAI_PerformTaskQueue_t* self, int32_t index);

extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern int32_t g_LastPerformEntryId_006E7A58;
}

// The nodes of a path.
static LinkedList_t* PathNodes(CGraphPath* path)
{
    return &AT(LinkedList_t, path, 0x04);
}

// The performer's own copy of the character's idle path nodes.
static LinkedList_t* IdleNodes(cAI_ActionPerformer_t* self)
{
    return &AT(LinkedList_t, self, 0x10);
}

// Entry `index` of the queue; the first one is the one being performed.
static cAI_PerformQueueEntry_t* QueueEntry(cAI_PerformTaskQueue_t* self, int32_t index)
{
    return &AT(cAI_PerformQueueEntry_t, self, 0x18 + index * 0x10);
}

// ---- cAI_ActionPerformer_t: extras that go with an instruction ----

// Draws or puts away the weapon. Weapon mode 0 draws it, mode 1 draws it if it is a gun;
// otherwise the AI entity's own wish decides.
// @fn 0x007B7210 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_UpdateWeaponDrawn_007B7210(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return;
    }
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return;
    }
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, ped);
    if (!aiEntity) {
        return;
    }
    word_t weaponMode = Sub_004271E0(instruction);
    if (weaponMode == 0 || (weaponMode == 1 && AIEntity_t_IsHoldingGun_00420570(aiEntity) != 0)) {
        AIEntity_t_SetWeaponDrawn_00420510(aiEntity, 1);
    } else {
        AIEntity_t_SetWeaponDrawn_00420510(aiEntity, AIEntity_t_IsWeaponDrawnRequested_004375B0(aiEntity));
    }
}

// Gives the character the position to look at, if the instruction has one.
// @fn 0x00437710 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_UpdateLookAt_00437710(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return;
    }
    Vec4* lookAt = AITaskParams_t_GetOptionalVector_00427230(instruction);
    if (!lookAt) {
        return;
    }
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return;
    }
    ped->autoPedFlags |= PED_FLAG_LOOK_AT;
    Vec4* pedLookAt = &AT(Vec4, ped, 0xF68);
    pedLookAt->x = lookAt->x;
    pedLookAt->y = lookAt->y;
    pedLookAt->z = lookAt->z;
    pedLookAt->w = lookAt->w;
}

// Makes the character crouch when the instruction or the AI entity asks for it.
// @fn 0x004C1980 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_UpdateCrouch_004C1980(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return;
    }
    int32_t crouch = AT(int32_t, instruction, 0x64);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return;
    }
    if (crouch == 0) {
        AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, ped);
        if (aiEntity) {
            crouch = AIEntity_t_IsCrouchRequested_00437590(aiEntity);
        }
    }
    if (ped->motion) {
        ped->motion->m_crouch = crouch != 0;
    }
}

// Sets the character's movement speed (CPedMotion::m_speed): 0 runs (0.75), 1 walks (0.5),
// 2 sets it to 0. Others are ignored.
// @fn 0x007B7330 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_SetMoveSpeed_007B7330(cAI_ActionPerformer_t* self, int32_t speed)
{
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return;
    }
    switch (speed) {
    case 0:
        CAutoPed_SetMotionTurnLimit075_0051D450(ped);
        break;
    case 1:
        CAutoPed_SetMotionTurnLimit050_0051D460(ped);
        break;
    case 2:
        CAutoPed_ClearMotionTurnLimit_0051D470(ped);
        break;
    }
}

// ---- cAI_ActionPerformer_t: is it done? ----

// True when the character has arrived, or is gone.
// @fn 0x004CDA40 eax(ecx)
extern "C" int32_t cAI_ActionPerformer_t_IsMoveFinished_004CDA40(cAI_ActionPerformer_t* self)
{
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    return !ped || CAutoPed_IsActFinished_0051D300(ped) != 0;
}

// True when the character has finished using the object, or is not using one.
// @fn 0x007B73C0 eax(ecx)
extern "C" int32_t cAI_ActionPerformer_t_IsAction0AFinished_007B73C0(cAI_ActionPerformer_t* self)
{
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    return !ped || ped->actState != ACT_USE || CAutoPed_IsUseActPhase3_0051E690(ped) != 0;
}

// True when the blind melee act is over, or the character is gone.
// @fn 0x0043E060 eax(ecx)
extern "C" int32_t cAI_ActionPerformer_t_IsAction10Finished_0043E060(cAI_ActionPerformer_t* self)
{
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    return !ped || CAutoPed_IsBlindMeleePhase3_0051E6B0(ped) != 0;
}

// Clears the character's timed state while its AI is idle and starts it otherwise.
// Called like a method of the performer, but does not use it.
// @fn 0x004C66C0 void(s0)
extern "C" void SyncIdleMovement_004C66C0(CAutoPed* ped)
{
    if (!ped) {
        return;
    }
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, ped);
    if (!aiEntity) {
        return;
    }
    int32_t idle = AIEntity_t_IsInIdleState_00421150(aiEntity);
    PedCondition_t* condition = (PedCondition_t*)ped->aiTimers;
    if (idle != 0) {
        PedCondition_t_ClearTimedState_00474010(condition);
    } else {
        PedCondition_t_StartTimedState_00473FD0(condition);
    }
}

// The graph node the path's iterator is at, or null.
// @fn 0x004378C0 eax(ecx)
extern "C" void* CGraphPath_GetCurrentNode_004378C0(CGraphPath* self)
{
    LinkedListNode_t* current = PathNodes(self)->iter;
    return current ? current->data : nullptr;
}

// @fn 0x0042F550 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_Initialise_0042F550(cAI_ActionPerformer_t* self, AIEntity_t* owner)
{
    if (self->initialised != 0) {
        return;
    }
    AiSenses_t_ResetFields_0046D360(self);
    self->owner = owner;
    self->initialised = 1;
}

// ---- cAI_ActionPerformer_t: the actions ----

// Action 1: stop whatever the character is doing.
// @fn 0x004105B0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformStop_004105B0(cAI_ActionPerformer_t* self, AITaskParams_t* /*instruction*/)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StopAct_0051CD20(ped);
    return Sub_0051D230(ped) == 0;
}

// Action 4: go to the target.
// @fn 0x007B7400 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction04_007B7400(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartActGoto_0051EF60(ped, target);
    return Sub_0051D230(ped) == 0;
}

// Action 5: evade the target.
// @fn 0x00437AD0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction05_00437AD0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartEvade_0051D120(ped, target, 20.0f);
    return Sub_0051D230(ped) == 0;
}

// Action 6: circle around the target.
// @fn 0x00437B40 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction06_00437B40(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    float radius = AITaskParams_t_GetRadius_00427E50(instruction);
    float duration = (float)AITaskParams_t_GetDuration_00427D30(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartOrbit_0051D170(ped, target, radius, duration);
    return Sub_0051D230(ped) == 0;
}

// Action 8: seek cover from the target, in one of three ways. The way is stored where other
// instructions keep their duration.
// @fn 0x00437C80 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction08_00437C80(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    int32_t mode = AITaskParams_t_GetDuration_00427D30(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    switch (mode) {
    case 0:
        CAutoPed_StartActCoverSeek0_0051F030(ped, target);
        break;
    case 1:
        CAutoPed_StartActCoverSeek1_0051F090(ped, target);
        break;
    case 2:
        CAutoPed_StartActCoverSeek2_0051F0F0(ped, target);
        break;
    }
    return Sub_0051D230(ped) == 0;
}

// Action 0A: use the target object.
// @fn 0x004996C0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction0A_004996C0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartUse_0051CE90(ped, target);
    return Sub_0051D230(ped) == 0;
}

// Action 0D: fight the target hand to hand, attacking or defending. The choice is stored where
// other instructions keep "reverse path".
// @fn 0x007B7880 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction0D_007B7880(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    int32_t attack = AITaskParams_t_GetReversePath_00427690(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (ped) {
        SyncIdleMovement_004C66C0(ped);
        if (attack != 0) {
            CAutoPed_StartActMeleeAttack_0051F210(ped, target);
        } else {
            CAutoPed_StartActMeleeDefend_0051F280(ped, target);
        }
    }
    return 1;
}

// Action 0E: gun combat with the target.
// @fn 0x00451180 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction0E_00451180(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (ped) {
        SyncIdleMovement_004C66C0(ped);
        CAutoPed_StartActGunCombat0_0051F340(ped, target);
    }
    return 1;
}

// Action 10: melee against an enemy that is not seen, at a node and position.
// @fn 0x0043ED90 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction10_0043ED90(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* node = AITaskParams_t_GetNode_00427330(instruction);
    Vec4* position = AITaskParams_t_GetPosition_00427510(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (ped) {
        SyncIdleMovement_004C66C0(ped);
        CAutoPed_StartBlindMeleeCombat_0042BAF6(ped, node, position);
    }
    return 1;
}

// Action 11: gun combat against an unseen target from a position. Without a node in the
// instruction, the node the target's AI is at is used.
// @fn 0x004380D0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction11_004380D0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    Vec4* position = AITaskParams_t_GetPosition_00427510(instruction);
    void* target = AITaskParams_t_GetTarget_00427400(instruction);
    float radius = AITaskParams_t_GetRadius_00427E50(instruction);
    void* node = AITaskParams_t_GetNode_00427330(instruction);
    if (!node) {
        AIEntity_t* targetAi = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, target);
        if (targetAi) {
            node = AIEntity_t_GetCurrentNode_004204B0(targetAi);
        }
    }
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (ped) {
        SyncIdleMovement_004C66C0(ped);
        CAutoPed_StartBlindGunCombatC_0051D080(ped, node, position, target, radius);
    }
    return 1;
}

// Action 12: gun combat against an unseen enemy, given by positions only.
// @fn 0x00438170 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction12_00438170(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    void* node = AITaskParams_t_GetNode_00427330(instruction);
    Vec4* position = AITaskParams_t_GetPosition_00427510(instruction);
    Vec4* secondPosition = AITaskParams_t_GetSecondPosition_004275D0(instruction);
    float radius = AITaskParams_t_GetRadius_00427E50(instruction);
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (ped) {
        SyncIdleMovement_004C66C0(ped);
        CAutoPed_StartBlindGunCombatA_0051CFC0(ped, node, position, secondPosition, radius);
    }
    return 1;
}

// Whether an action has come to its end. Only some actions ever do.
// @fn 0x004381F0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_HasActionFinished_004381F0(cAI_ActionPerformer_t* self, int32_t actionType)
{
    if (self->owner->useActActive != 0) {
        return 0;
    }
    switch (actionType) {
    case 0x03:
        return cAI_ActionPerformer_t_IsMoveFinished_004CDA40(self) != 0;
    case 0x07:
    case 0x08:
        return ReturnZero_004E08D0() != 0;
    case 0x0A:
        return cAI_ActionPerformer_t_IsAction0AFinished_007B73C0(self) != 0;
    case 0x10:
        return cAI_ActionPerformer_t_IsAction10Finished_0043E060(self) != 0;
    default:
        return 0;
    }
}

// ---- cAI_ActionPerformer_t: paths ----

// Hands the idle path nodes to the character's patrol act, or null when there are none.
// @fn 0x00459DE0 void(ecx)
extern "C" void cAI_ActionPerformer_t_ApplyPathNodes_00459DE0(cAI_ActionPerformer_t* self)
{
    LinkedList_t* nodes = IdleNodes(self)->count > 0 ? IdleNodes(self) : nullptr;
    CAutoPed* ped = AIEntity_t_GetEntity_00420470(self->owner);
    if (ped) {
        CAutoPed_SetPatrolPath_0051E790(ped, nodes);
    }
}

// Deletes the previously retired path and retires the current one. The current path is kept
// for one more round, probably because the character may still be walking on it (?).
// @fn 0x007B7A50 void(ecx)
extern "C" void cAI_ActionPerformer_t_RetirePath_007B7A50(cAI_ActionPerformer_t* self)
{
    CGraphPath* oldPath = self->retiredPath;
    if (oldPath) {
        PtrList_t_Clear_00605A80(PathNodes(oldPath));
        oldPath->TotalCost = 0;
        modAI_Delete_0041BE80(self->retiredPath);
        self->retiredPath = nullptr;
    }
    self->retiredPath = self->currentPath;
    self->currentPath = nullptr;
}

// Frees the copied idle path nodes and empties their list.
// @fn 0x00438380 void(ecx)
extern "C" void cAI_ActionPerformer_t_FreeNodeList_00438380(cAI_ActionPerformer_t* self)
{
    LinkedList_t* nodes = IdleNodes(self);
    while (nodes->head && nodes->head->data) {
        Mem_Free_00580EF0(nodes->head->data);
        LinkedList_t_Remove_004EBA80(nodes, nodes->head);
    }
    PtrList_t_Clear_00605A80(nodes);
}

// @fn 0x007B7AC0 void(ecx)
extern "C" void cAI_ActionPerformer_t_Shutdown_007B7AC0(cAI_ActionPerformer_t* self)
{
    if (self->initialised == 0) {
        return;
    }
    // Twice, so that the current path goes too.
    cAI_ActionPerformer_t_RetirePath_007B7A50(self);
    cAI_ActionPerformer_t_RetirePath_007B7A50(self);
    cAI_ActionPerformer_t_FreeNodeList_00438380(self);
    cAI_ActionPerformer_t_ApplyPathNodes_00459DE0(self);
    self->initialised = 0;
}

// Makes a copy of `source` the current path. Uses the iterator of `source`.
// @fn 0x00465EB0 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_CopyPath_00465EB0(cAI_ActionPerformer_t* self, CGraphPath* source)
{
    cAI_ActionPerformer_t_RetirePath_007B7A50(self);
    self->currentPath = CreateGraphPath_0041CB50();

    LinkedList_t* sourceNodes = PathNodes(source);
    sourceNodes->iter = sourceNodes->head;
    uint32_t count = (uint32_t)sourceNodes->count;
    for (uint32_t i = 0; i < count; i++) {
        void* node = CGraphPath_GetCurrentNode_004378C0(source);
        if (!node) {
            break;
        }
        CGraphPath* path = self->currentPath;
        path->TotalCost = 0;
        cLinkedList_t_Append_007B7970(PathNodes(path), node);
        CGraphPath_StepForward_004C6AB0(source);
    }
}

// Replaces the performer's idle path nodes by copies of the AI entity's.
// @fn 0x00438480 void(ecx)
extern "C" void cAI_ActionPerformer_t_CopyIdleNodes_00438480(cAI_ActionPerformer_t* self)
{
    cAI_ActionPerformer_t_FreeNodeList_00438380(self);
    uint8_t index = 0;
    cAI_IdlePathNode_t* source = AIEntity_t_GetIdleSlotEntry_00420EC0(self->owner, index);
    while (source) {
        cAI_IdlePathNode_t* copy = (cAI_IdlePathNode_t*)Mem_Alloc_00580ED0(0x1C);
        if (!copy) {
            break;
        }
        AT(Vec4, copy, 0x08) = {0.0f, 0.0f, 0.0f, 0.0f};
        AT(int32_t, copy, 0x00) = AT(int32_t, source, 0x00);
        AT(int32_t, copy, 0x04) = AT(int32_t, source, 0x04);
        AT(float, copy, 0x08) = AT(float, source, 0x08);  // direction
        AT(float, copy, 0x0C) = AT(float, source, 0x0C);
        AT(float, copy, 0x10) = AT(float, source, 0x10);
        AT(float, copy, 0x14) = AT(float, source, 0x14);
        AT(int32_t, copy, 0x18) = AT(int32_t, source, 0x18);
        cLinkedList_t_Append_007B7970(IdleNodes(self), copy);
        index++;
        source = AIEntity_t_GetIdleSlotEntry_00420EC0(self->owner, index);
    }
}

// Destructor.
// @fn 0x00438510 void(ecx)
extern "C" void cAI_ActionPerformer_t_Destruct_00438510(cAI_ActionPerformer_t* self)
{
    if (self->initialised != 0) {
        cAI_ActionPerformer_t_Shutdown_007B7AC0(self);
    }
    PtrList_t_Clear_00605A80(IdleNodes(self));
}

// ---- cAI_PerformTaskQueue_t ----

// Whether the first entry is a comms start that has not been handled. If so, the index of
// that entry (always 0) is stored in `index`.
// @fn 0x004386D0 eax(ecx,s0)
extern "C" int32_t cAI_PerformTaskQueue_t_HasPendingCommsStart_004386D0(cAI_PerformTaskQueue_t* self, int32_t* index)
{
    cAI_PerformQueueEntry_t* first = QueueEntry(self, 0);
    if (self->numEntries == 0 || first->type != ENTRY_COMMS_START || first->state != ENTRY_NEW) {
        return 0;
    }
    *index = 0;
    return 1;
}

// Clears the fields of a queue that is not in use.
// @fn 0x00438700 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_Construct_00438700(cAI_PerformTaskQueue_t* self)
{
    if (self->initialised != 0) {
        return;
    }
    self->owner = nullptr;
    AT(cAI_PerformSequence_t*, self, 0x04) = nullptr;
    self->actionTask = nullptr;
    self->animTask = nullptr;
    self->audioTask = nullptr;
    self->taskId = 0;
    self->animPlaying = 0;
}

// Adds the queue to the tasks that will perform its entries.
// @fn 0x004BF9B0 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_RegisterWithTasks_004BF9B0(cAI_PerformTaskQueue_t* self)
{
    if (self->actionTask) {
        aAI_PerformTask_AddQueue_004353E0(self->actionTask, self);
    }
    if (self->animTask) {
        aAI_PerformTask_AddQueue_004353E0(self->animTask, self);
    }
    if (self->audioTask) {
        aAI_PerformTask_AddQueue_004353E0(self->audioTask, self);
    }
}

// A new id for a queue entry.
// @fn 0x0041CC6B eax()
extern "C" int32_t NextEntryId_0041CC6B()
{
    g_LastPerformEntryId_006E7A58++;
    return g_LastPerformEntryId_006E7A58;
}

// Adds a new entry with the type and instruction of `source`. There is no check for a full queue.
// @fn 0x007B7CD0 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_PushEntry_007B7CD0(cAI_PerformTaskQueue_t* self, const cAI_PerformQueueEntry_t* source)
{
    cAI_PerformQueueEntry_t* entry = QueueEntry(self, self->numEntries);
    entry->entryId = 0;
    entry->state = ENTRY_NEW;
    entry->type = source->type;
    entry->instruction = source->instruction;
    self->numEntries++;
}

// Stops the entries being performed at the front of the queue and removes them.
// @fn 0x00438AC0 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_StopRunningEntries_00438AC0(cAI_PerformTaskQueue_t* self)
{
    cAI_PerformQueueEntry_t* first = QueueEntry(self, 0);
    while (self->numEntries != 0) {
        bool nextMayRun = first->state == ENTRY_RUNNING_PARALLEL;
        if (!nextMayRun && first->state != ENTRY_RUNNING) {
            break;
        }
        switch (first->type) {
        case ENTRY_ACTION:
            CallThis<void>(VFUNC(self->actionTask, 0x20), self->actionTask, first->entryId);  // StopTask
            aAI_PerformTask_ClearActiveQueue_00435430(self->actionTask);
            break;
        case ENTRY_ANIM:
            CallThis<void>(VFUNC(self->animTask, 0x20), self->animTask, first->entryId);
            break;
        case ENTRY_AUDIO:
            CallThis<void>(VFUNC(self->audioTask, 0x20), self->audioTask, first->entryId);
            break;
        }
        cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(self, 0);
        if (!nextMayRun) {
            break;
        }
    }
}

// Removes entries from the front, up to and including the first comms end.
// @fn 0x0046A480 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_RemoveEntriesToMarker_0046A480(cAI_PerformTaskQueue_t* self)
{
    while (self->numEntries != 0) {
        bool isCommsEnd = QueueEntry(self, 0)->type == ENTRY_COMMS_END;
        cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(self, 0);
        if (isCommsEnd) {
            break;
        }
    }
}

// Which of the first two entries has this id: 0, 1 (only if it is running) or -1.
// The first entry is compared even when the queue is empty.
// @fn 0x007B7F0C eax(ecx,s0)
extern "C" int32_t cAI_PerformTaskQueue_t_FindRunningEntry_007B7F0C(cAI_PerformTaskQueue_t* self, int32_t entryId)
{
    if (QueueEntry(self, 0)->entryId == entryId) {
        return 0;
    }
    cAI_PerformQueueEntry_t* second = QueueEntry(self, 1);
    if ((uint32_t)self->numEntries > 1 && second->state == ENTRY_RUNNING && second->entryId == entryId) {
        return 1;
    }
    return -1;
}

// Stops the animation this queue started, if the anim task is still working for this queue.
// @fn 0x00438BD0 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_StopAnimIfPlaying_00438BD0(cAI_PerformTaskQueue_t* self)
{
    if (self->animPlaying == 0) {
        return;
    }
    cAI_PerformTaskAnim* animTask = self->animTask;
    self->animPlaying = 0;
    if (!animTask || Sub_004271E0(animTask) != (word_t)self) {  // the task's activeQueue
        return;
    }

    cAI_AnimPlayer_t* player = (cAI_AnimPlayer_t*)self->animTask->performer;
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, player->owner);
    // Take the character out of its scripted animation, unless flag 0x1000 protects it.
    if (!(ped->autoPedFlags & 0x1000) && (ped->autoPedFlags & 8)) {
        ped->autoPedFlags &= ~0x18u;
    }
    if (!(ped->autoPedFlags & 0x1000)) {
        ped->autoPedFlags &= ~0x10u;
    }
    ped->autoPedFlags &= ~0x20u;
    AT(int32_t, player->owner, 0x238) = 0;
    AT(int32_t, player->owner, 0x23C) = 0;
    cAI_AnimPlayer_t_ResetState_0044DA30(&player->active);
}

// Queues an instruction. The queue takes the task id of the first instruction it gets.
// @fn 0x007B7F40 void(ecx,s0,s1,s2)
extern "C" void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(cAI_PerformTaskQueue_t* self, int32_t taskId, int32_t type,
                                                              AITaskParams_t* instruction)
{
    if (self->taskId == 0) {
        self->taskId = taskId;
    }
    cAI_PerformQueueEntry_t entry;  // id and state are left unset, PushEntry does not read them
    entry.type = type;
    entry.instruction = instruction;
    cAI_PerformTaskQueue_t_PushEntry_007B7CD0(self, &entry);
}

// Gives up the current group of entries. When that empties the queue, the sequence is told
// that the task was cancelled.
// @fn 0x007B7F90 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_SkipCurrentGroup_007B7F90(cAI_PerformTaskQueue_t* self)
{
    cAI_PerformTaskQueue_t_StopRunningEntries_00438AC0(self);
    cAI_PerformTaskQueue_t_RemoveEntriesToMarker_0046A480(self);
    cAI_PerformTaskQueue_t_StopAnimIfPlaying_00438BD0(self);
    if (self->animTask) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->animTask);
    }
    if (self->audioTask) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->audioTask);
    }
    if (self->numEntries == 0) {
        cAI_PerformSequence_t_OnTaskCancelled_00463D20(AT(cAI_PerformSequence_t*, self, 0x04), self->taskId);
    }
    self->taskId = 0;
}
