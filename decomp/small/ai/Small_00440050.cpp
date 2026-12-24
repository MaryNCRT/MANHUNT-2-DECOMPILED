// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_ControllerBoundary.h"
#include "mh2/classes/cAI_ControllerCamp.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_ControllerCombatCover.h"
#include "mh2/classes/cAI_ControllerCombatMelee.h"
#include "mh2/classes/cAI_ControllerCoverSeek.h"
#include "mh2/classes/cAI_ControllerFollow.h"
#include "mh2/classes/cAI_ControllerFollowThrough.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"

extern "C" {
uint8_t aAI_EntityIDArray_CopyIds_00440F80(void*, word_t);
word_t AITaskParams_t_GetSubjectId_00427B20(void*);
word_t AITaskParams_t_GetNode_00427330(void*);
void AITaskParams_t_Destroy_00428850(void*);
void DeleteAITaskParams_007AAFF0(void*);
void AIEntity_t_SetAlertState_00421130(void*, word_t);
void aAI_Controller_ResetSlotBase_0043B580(void*, uint8_t);
void cAI_ControllerBoundary_Reset_00416790(void*);
void aAI_EntityIDArray_Allocate16_00440FF0(void*);
void aAI_Controller_ResetAllSlots_0043B540(void*);
void cAI_ControllerBoundary_SetBoundaryRadius_00441E80(void*, float);
void AIEntity_t_SetDesiredWeaponKind_00420550(void*, word_t);
void aAI_Controller_SetSlotFlag0C_0043B6A0(void*, uint8_t, word_t);
void cAI_ControllerCamp_Reset_00442990(void*);
void AIEntity_t_RequestReaction_007ADF50(void*, word_t);
void Sub_00420910(void*);
void aAI_ControllerCombat_ResetCombat_00486060(void*);
void aAI_ControllerCombat_GetCombatState_0043DDD0(void*, uint8_t);
void cAI_ControllerCombatCover_Reset_00444180(void*);
void aAI_ControllerCombat_SetRangeZone_0043DDF0(void*, uint8_t, word_t);
void cAI_ControllerCombatCover_FaceTargetUnlessShooting_00444360(void*);
uint8_t AITaskParams_t_GetAreaId_00427C20(void*);
word_t AITaskParams_t_GetReversePath_00427690(void*);
word_t AITaskParams_t_GetDuration_00427D30(void*);
void aAI_ControllerCombat_ResetCombatSlot_007B9F90(void*, uint8_t);
void cAI_ControllerCombatMelee_Reset_007BC8A0(void*);
void cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(void*, uint8_t);
void aAI_ControllerCombat_EndCombatCommand_00441EC0(void*, word_t, word_t);
void aAI_Controller_GetSlotFlag0C_0043B6E0(void*, uint8_t);
void cAI_ControllerCombatMelee_CommandMeleeAttack_00444990(void*);
void cAI_ControllerCoverSeek_Reset_00434AB0(void*);
word_t AITaskParams_t_GetMoveSpeedKind_004277C0(void*);
word_t aAI_Controller_GetSlotStatus_0043B5F0(void*, uint8_t);
void cAI_ControllerFollow_Reset_007BD260(void*);
void cAI_ControllerFollowThrough_Reset_00445BC0(void*);
void cAI_ControllerGoto_Reset_004477E0(void*);
extern uint8_t g_0063D38C[];
extern uint8_t g_AiEntities_006E5B74[];
extern uint8_t g_FollowThroughInstances_006E7AB0[];
extern uint8_t g_AiFrameCounter_0075F71C[];
}
// @abi 0x00440F80 al(ecx,s0)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427330 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x0043B580 void(ecx,s0:b)
// @abi 0x00416790 void(ecx)
// @abi 0x00440FF0 void(ecx)
// @abi 0x0043B540 void(ecx)
// @abi 0x00441E80 void(ecx,s0)
// @abi 0x00420550 void(ecx,s0)
// @abi 0x0043B6A0 void(ecx,s0:b,s1)
// @abi 0x00442990 void(ecx)
// @abi 0x007ADF50 void(ecx,s0)
// @abi 0x00420910 void(ecx)
// @abi 0x00486060 void(ecx)
// @abi 0x0043DDD0 eax(ecx,s0:b)
// @abi 0x00444180 void(ecx)
// @abi 0x0043DDF0 void(ecx,s0:b,s1)
// @abi 0x00444360 void(ecx)
// @abi 0x00427C20 al(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x00427D30 eax(ecx)
// @abi 0x007B9F90 void(ecx,s0:b)
// @abi 0x007BC8A0 void(ecx)
// @abi 0x007BCA00 void(ecx,s0:b)
// @abi 0x00441EC0 void(ecx,s0,s1)
// @abi 0x0043B6E0 eax(ecx,s0:b)
// @abi 0x00444990 eax(ecx)
// @abi 0x00434AB0 void(ecx)
// @abi 0x004277C0 eax(ecx)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x007BD260 void(ecx)
// @abi 0x00445BC0 void(ecx)
// @abi 0x004477E0 void(ecx)

// @fn 0x00440050 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t a1)
{
    word_t v1 = AT(word_t, (uint8_t*)((((uint8_t)a1 << 5) + (word_t)self) + 44), 0x0);
    AT(word_t, (uint8_t*)((((uint8_t)a1 << 5) + (word_t)self) + 44), 0x0) = 0;
    return v1;
}

// @fn 0x004403D0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ClearControllerEntry_004403D0(aAI_Coordinator* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x228) = 0;
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x22C) = 26;
}

// @fn 0x00440940 eax()
extern "C" word_t aAI_Coordinator_GetType_00440940()
{
    return 6;
}

// @fn 0x00440D60 void(ecx)
extern "C" void aAI_EntityIDArray_Reset_00440D60(aAI_EntityIDArray* self)
{
    self->ids = nullptr;
    self->capacity = (uint8_t)((uint8_t)0);
    self->count = (uint8_t)((uint8_t)0);
}

// @fn 0x00440D70 void(ecx,s0:b,s1)
extern "C" void aAI_EntityIDArray_SetId_00440D70(aAI_EntityIDArray* self, uint8_t a1, word_t a2)
{
    AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) = a2;
}

// @fn 0x00440D90 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t a1)
{
    AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) = 0;
}

// @fn 0x00440F50 al(ecx)
extern "C" uint8_t aAI_EntityIDArray_GetCount_00440F50(aAI_EntityIDArray* self)
{
    return self->count;
}

// @fn 0x00440F70 al(ecx,s0)
extern "C" uint8_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, word_t a1)
{
    uint8_t* v1 = ((uint8_t*)self->subpack);
    return aAI_EntityIDArray_CopyIds_00440F80(v1, a1);
}

// @fn 0x00440FD0 eax(ecx)
extern "C" word_t aAI_Objective_GetSubpackCombatType_00440FD0(aAI_Objective* self)
{
    return AT(word_t, ((uint8_t*)self->subpack), 0x1C);
}

// @fn 0x00440FE0 eax(ecx)
extern "C" word_t aAI_Objective_GetSubpackValue20_00440FE0(aAI_Objective* self)
{
    return AT(word_t, ((uint8_t*)self->subpack), 0x20);
}

// @fn 0x00441080 void(ecx,s0:b,s1)
extern "C" void aAI_Objective_SetSlotState_00441080(aAI_Objective* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x10) = a2;
}

// @fn 0x00441090 eax(ecx,s0:b)
extern "C" word_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x10);
}

// @fn 0x00441240 eax(ecx)
extern "C" word_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self)
{
    word_t v1 = ((word_t)self->dirty);
    self->dirty = 0;
    return v1;
}

// @fn 0x00441840 void(ecx,s0,s1)
extern "C" void cAI_ControllerBoundary_ReadParams_00441840(cAI_ControllerBoundary* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->targetId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    self->centre = (float*)(AITaskParams_t_GetNode_00427330(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x004418B0 void(ecx,s0:b)
extern "C" void cAI_ControllerBoundary_OnEntityAdded_004418B0(cAI_ControllerBoundary* self, uint8_t a1)
{
    AIEntity_t_SetAlertState_00421130(AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0), 2);
}

// @fn 0x004418D0 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_ResetSlot_004418D0(cAI_ControllerBoundary* self, word_t a1)
{
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E0) = 5;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E4) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E8) = 0;
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 4)) + 0x13B) * 4)), 0x0) = 1;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4F0) = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x00441920 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerBoundary_SetState_00441920(cAI_ControllerBoundary* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E0) = a2;
}

// @fn 0x00441940 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerBoundary_GetState_00441940(cAI_ControllerBoundary* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E0);
}

// @fn 0x00441980 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerBoundary_GetSlotFlag0C_00441980(cAI_ControllerBoundary* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + 63) + (((uint8_t)a1 + 63) * 4)) * 4)), 0x0);
}

// @fn 0x004419A0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerBoundary_SetSlotValue10_004419A0(cAI_ControllerBoundary* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4F0) = a2;
}

// @fn 0x004419C0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerBoundary_GetSlotValue10_004419C0(cAI_ControllerBoundary* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4F0);
}

// @fn 0x00441A50 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerBoundary_ClearWaitTimer_00441A50(cAI_ControllerBoundary* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E4) = 0;
    return (uint8_t)a1 + ((uint8_t)a1 * 4);
}

// @fn 0x00441A70 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerBoundary_HasWaitTimer_00441A70(cAI_ControllerBoundary* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4E4) != 0;
}

// @fn 0x00441F60 eax(ecx)
extern "C" word_t cAI_ControllerBoundary_GetTargetId_00441F60(cAI_ControllerBoundary* self)
{
    return (word_t)self->targetId;
}

// @fn 0x00441F90 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_Initialise_00441F90(cAI_ControllerBoundary* self, word_t a1)
{
    cAI_ControllerBoundary_Reset_00416790(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
    cAI_ControllerBoundary_SetBoundaryRadius_00441E80(self, AT(float, g_0063D38C, 0));
}

// @fn 0x00442960 void(ecx,s0)
extern "C" void cAI_ControllerCamp_OnEntityAdded_00442960(cAI_ControllerCamp* self, word_t a1)
{
    AIEntity_t_SetDesiredWeaponKind_00420550(AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0), 2);
    aAI_Controller_SetSlotFlag0C_0043B6A0(self, (uint8_t)a1, 0);
}

// @fn 0x004429D0 void(ecx,s0)
extern "C" void cAI_ControllerCamp_ResetSlot_004429D0(cAI_ControllerCamp* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x4E0) = 2;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x00442C10 void(ecx,s0)
extern "C" void cAI_ControllerCamp_Initialise_00442C10(cAI_ControllerCamp* self, word_t a1)
{
    cAI_ControllerCamp_Reset_00442990(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x004430E0 void(ecx,s0)
extern "C" void cAI_ControllerCombatBlind_OnEntityAdded_004430E0(cAI_ControllerCombatBlind* self, word_t a1)
{
    uint8_t* v3 = AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0);
    aAI_Controller_SetSlotFlag0C_0043B6A0(self, (uint8_t)a1, 0);
    AIEntity_t_RequestReaction_007ADF50(v3, ((word_t)self->targetId));
}

// @fn 0x00443120 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_OnEntityRemoved_00443120(cAI_ControllerCombatBlind* self, uint8_t a1)
{
    uint8_t* v3 = AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0);
    AIEntity_t_SetAlertState_00421130(v3, 4);
    Sub_00420910(v3);
    AT(word_t, v3, 0x260) = AT(word_t, g_AiFrameCounter_0075F71C, 0);
}

// @fn 0x00443160 void(ecx)
extern "C" void cAI_ControllerCombatBlind_Reset_00443160(cAI_ControllerCombatBlind* self)
{
    aAI_ControllerCombat_ResetCombat_00486060(self);
    self->targetNode = nullptr;
    self->lastTargetPositionW = 0.0f;
    AT(float, self, 0xBD4) = 0.0f;
    AT(float, self, 0xBD0) = 0.0f;
    AT(float, self, 0xBCC) = 0.0f;
    AT(word_t, self, 0xBDC) = 0;
    AT(word_t, self, 0xBE0) = 0;
    self->targetHoldingGun = 0;
    self->unkBE8 = 0;
    self->targetNearAnnounced = 0;
    AT(word_t, self, 0xBF0) = 0;
    self->waitingForTask = 0;
    self->waitTaskId = 0;
    self->waitForTaskDone = 0;
    AT(word_t, self, 0xC00) = 0;
}

// @fn 0x00443200 eax(ecx)
extern "C" word_t Sub_00443200(cAI_ControllerCombatBlind* self)
{
    aAI_ControllerCombat_GetCombatState_0043DDD0(self, (uint8_t)(self->currentSlot));
    return 0;
}

// @fn 0x004432C0 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_ResetBlindSlot_004432C0(cAI_ControllerCombatBlind* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 4)), 0xB08) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 4)), 0xB0C) = 0;
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 0x2C4) * 4)), 0x0) = 0;
}

// @fn 0x004432F0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerCombatBlind_SetAttacking_004432F0(cAI_ControllerCombatBlind* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 4)), 0xB0C) = a2;
}

// @fn 0x00443310 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerCombatBlind_IsAttacking_00443310(cAI_ControllerCombatBlind* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 4)), 0xB0C);
}

// @fn 0x00443370 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_ClearSlotTimer08_00443370(cAI_ControllerCombatBlind* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + 236) + (((uint8_t)a1 + 236) * 2)) * 4)), 0x0) = 0;
}

// @fn 0x004443F0 void(ecx,s0)
extern "C" void cAI_ControllerCombatCover_Initialise_004443F0(cAI_ControllerCombatCover* self, word_t a1)
{
    cAI_ControllerCombatCover_Reset_00444180(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00444560 void(ecx)
extern "C" void cAI_ControllerCombatCover_UpdateZone5_00444560(cAI_ControllerCombatCover* self)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, (uint8_t)(self->currentSlot), 5);
    cAI_ControllerCombatCover_FaceTargetUnlessShooting_00444360(self);
}

// @fn 0x00444690 void(ecx,s0,s1)
extern "C" void cAI_ControllerCombatMelee_ReadParams_00444690(cAI_ControllerCombatMelee* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->targetId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    self->maxAttackers = (uint8_t)((uint8_t)(AITaskParams_t_GetAreaId_00427C20(a1)));
    self->useStrongAttack = (uint32_t)(AITaskParams_t_GetReversePath_00427690(a1));
    self->openingWait = (int32_t)(AITaskParams_t_GetDuration_00427D30(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x00444930 void(ecx,s0)
extern "C" void aAI_ControllerCombat_ResetSlot_00444930(aAI_ControllerCombat* self, word_t a1)
{
    aAI_ControllerCombat_ResetCombatSlot_007B9F90(self, (uint8_t)a1);
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x004451D0 void(ecx,s0)
extern "C" void cAI_ControllerCombatMelee_Initialise_004451D0(cAI_ControllerCombatMelee* self, word_t a1)
{
    cAI_ControllerCombatMelee_Reset_007BC8A0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00445200 void(ecx,s0)
extern "C" void cAI_ControllerCombatMelee_OnCommandAborted_00445200(cAI_ControllerCombatMelee* self, word_t a1)
{
    cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(self, (uint8_t)a1);
    aAI_ControllerCombat_EndCombatCommand_00441EC0(self, a1, 1);
}

// @fn 0x004452F0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateZone5_004452F0(cAI_ControllerCombatMelee* self)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, (uint8_t)(self->currentSlot), 5);
    aAI_Controller_GetSlotFlag0C_0043B6E0(self, (uint8_t)(self->currentSlot));
    cAI_ControllerCombatMelee_CommandMeleeAttack_00444990(self);
}

// @fn 0x00445500 void(ecx,s0,s1)
extern "C" void cAI_ControllerCoverSeek_ReadParams_00445500(cAI_ControllerCoverSeek* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->targetId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    self->coverType = (int32_t)(AITaskParams_t_GetDuration_00427D30(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x004456E0 void(ecx,s0)
extern "C" void cAI_ControllerCoverSeek_Initialise_004456E0(cAI_ControllerCoverSeek* self, word_t a1)
{
    cAI_ControllerCoverSeek_Reset_00434AB0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00445810 void(ecx,s0,s1)
extern "C" void cAI_ControllerFollow_ReadParams_00445810(cAI_ControllerFollow* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->targetId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    self->moveSpeed = (int32_t)(AITaskParams_t_GetMoveSpeedKind_004277C0(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x00445890 eax(ecx)
extern "C" word_t aAI_Controller_GetCurrentStatus_00445890(aAI_Controller* self)
{
    uint8_t v1 = self->currentSlot;
    return aAI_Controller_GetSlotStatus_0043B5F0(self, (uint8_t)v1);
}

// @fn 0x004458A0 void(ecx,s0)
extern "C" void cAI_ControllerFollow_ResetSlot_004458A0(cAI_ControllerFollow* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x4E0) = 1;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x004458C0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x4E0) = a2;
}

// @fn 0x004459D0 void(ecx,s0)
extern "C" void cAI_ControllerFollow_Initialise_004459D0(cAI_ControllerFollow* self, word_t a1)
{
    cAI_ControllerFollow_Reset_007BD260(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00445C00 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerFollowThrough_SetState_00445C00(cAI_ControllerFollowThrough* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E0) = a2;
}

// @fn 0x00445C20 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerFollowThrough_SetSlotGoal_00445C20(cAI_ControllerFollowThrough* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E4) = a2;
}

// @fn 0x00445EC0 void(ecx,s0)
extern "C" void cAI_ControllerFollowThrough_Initialise_00445EC0(cAI_ControllerFollowThrough* self, word_t a1)
{
    cAI_ControllerFollowThrough_Reset_00445BC0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
    AT(uint8_t, g_FollowThroughInstances_006E7AB0, 0) = (AT(uint8_t, g_FollowThroughInstances_006E7AB0, 0) + 1);
}

// @fn 0x00446ED0 void(ecx)
extern "C" void cAI_ControllerGoto_ClearVia_00446ED0(cAI_ControllerGoto* self)
{
    AT(float, self, 0x6B0) = 0.0f;
    AT(float, self, 0x6AC) = 0.0f;
    AT(float, self, 0x6A8) = 0.0f;
    AT(float, self, 0x6A4) = 0.0f;
    self->hasVia = 0;
}

// @fn 0x00446F00 void(ecx)
extern "C" void cAI_ControllerGoto_ClearArriveFacing_00446F00(cAI_ControllerGoto* self)
{
    AT(float, self, 0x6C4) = 0.0f;
    AT(float, self, 0x6C0) = 0.0f;
    AT(float, self, 0x6BC) = 0.0f;
    AT(float, self, 0x6B8) = 0.0f;
    self->hasArriveFacing = 0;
}

// @fn 0x004483B0 void(ecx,s0)
extern "C" void cAI_ControllerGoto_Initialise_004483B0(cAI_ControllerGoto* self, word_t a1)
{
    cAI_ControllerGoto_Reset_004477E0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00448A70 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_OnEntityAdded_00448A70(cAI_ControllerGotoGunfire* self, uint8_t a1)
{
    AIEntity_t_SetAlertState_00421130(AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0), 1);
}

// @fn 0x00448A90 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_OnEntityRemoved_00448A90(cAI_ControllerGotoGunfire* self, uint8_t a1)
{
    uint8_t* v3 = AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0);
    AIEntity_t_SetAlertState_00421130(v3, 4);
    AT(word_t, v3, 0x24C) = 0;
}

// @fn 0x00448AC0 void(ecx,s0)
extern "C" void cAI_ControllerGotoGunfire_ResetSlot_00448AC0(cAI_ControllerGotoGunfire* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E0) = 4;
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E4) = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x00448B00 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(cAI_ControllerGotoGunfire* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E4);
}
