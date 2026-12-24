// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_CoordinateSearch.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"

extern "C" {
void cAI_ControllerIdle_ResetData_007BFCB0(void*);
void aAI_EntityIDArray_Allocate16_00440FF0(void*);
void aAI_Controller_ResetAllSlots_0043B540(void*);
void cAI_ControllerIdle_ClearCandidates_0044C2B0(void*);
void cAI_CoordinateGuard_RemoveEnemyController_00454490(void*, uint8_t);
void cAI_CoordinateGuard_ResetData_004536E0(void*);
void aAI_Coordinator_ClearControllerList_007BC000(void*);
void aAI_Coordinator_ResetAllSlots_00440B00(void*);
void cAI_CoordinateGuard_ResetEnemies_004551C0(void*);
word_t AITaskParams_t_GetSubjectId_00427B20(void*);
word_t AITaskParams_t_GetReversePath_00427690(void*);
void AITaskParams_t_Destroy_00428850(void*);
void DeleteAITaskParams_007AAFF0(void*);
uint8_t* aAI_Coordinator_GetSlotController_0043FEB0(void*, uint8_t);
void aAI_Controller_RemoveEntity_0043D2D0(void*, word_t);
void aAI_Coordinator_ClearSlotController_0043FE90(void*, uint8_t);
void aAI_Coordinator_SetSlotState_0043FE10(void*, uint8_t, word_t);
void aAI_Coordinator_SetSlotValue04_0043FE40(void*, uint8_t, word_t);
void AIEntity_t_SetAlertState_00421130(void*, word_t);
word_t cAI_CoordinateInvestigate_StateToAlertLevel_00459420(word_t);
word_t cAI_CoordinateKillEnemy_StateToAlertLevel_0045B660(word_t);
void cAI_CoordinateSearch_ResetData_0045DF30(void*);
word_t AITaskParams_t_GetNode_00427330(void*);
word_t AITaskParams_t_GetSearchType_00427EF0(void*);
word_t cAI_CoordinateSearch_GenerateNodes_0045E6F0(void*, word_t);
extern uint8_t g_AiEntities_006E5B74[];
extern uint8_t g_006E7AF8[];
}
// @abi 0x007BFCB0 void(ecx)
// @abi 0x00440FF0 void(ecx)
// @abi 0x0043B540 void(ecx)
// @abi 0x0044C2B0 void(ecx)
// @abi 0x00454490 eax(ecx,s0:b)
// @abi 0x004536E0 void(ecx)
// @abi 0x007BC000 void(ecx)
// @abi 0x00440B00 void(ecx)
// @abi 0x004551C0 void(ecx)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x0043FEB0 eax(ecx,s0:b)
// @abi 0x0043D2D0 void(ecx,s0)
// @abi 0x0043FE90 void(ecx,s0:b)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00459420 eax(s0)
// @abi 0x0045B660 eax(s0)
// @abi 0x0045DF30 void(ecx)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427EF0 eax(ecx)
// @abi 0x0045E6F0 eax(ecx,s0)

// @fn 0x0044C660 void(ecx,s0)
extern "C" void cAI_ControllerIdle_Init_0044C660(cAI_ControllerIdle* self, word_t a1)
{
    cAI_ControllerIdle_ResetData_007BFCB0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
    cAI_ControllerIdle_ClearCandidates_0044C2B0(self);
    self->patrolFinished = 0;
    self->currentNode = nullptr;
}

// @fn 0x00453B50 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_SetMemberAnnounced_00453B50(cAI_CoordinateGuard* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x920) = a2;
}

// @fn 0x00453B70 eax(ecx,s0:b)
extern "C" word_t cAI_CoordinateGuard_GetMemberAnnounced_00453B70(cAI_CoordinateGuard* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x920);
}

// @fn 0x00453B90 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ResetEnemy_00453B90(cAI_CoordinateGuard* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x30C) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x318) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x310) = 26;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x314) = 5;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x31C) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x320) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x324) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x328) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x32C) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x330) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x334) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x34C) = 0;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x35C) = 0.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x358) = 0.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x354) = 0.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x350) = 0.0f;
    AT(float, (uint8_t*)(((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 27) << 5) + (word_t)self), 0x0) = 1.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x348) = 0.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x344) = 0.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x340) = 0.0f;
    AT(float, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x33C) = 0.0f;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x364) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x368) = 0;
}

// @fn 0x00454110 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_AddEnemy_00454110(cAI_CoordinateGuard* self, word_t a1)
{
    uint8_t v1 = self->numEnemies;
    AT(word_t, (uint8_t*)(((v1 + (v1 * 2)) << 5) + (word_t)self), 0x30C) = a1;
    self->numEnemies = (uint8_t)((self->numEnemies + 1));
}

// @fn 0x00454530 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ResetEnemyController_00454530(cAI_CoordinateGuard* self, uint8_t a1)
{
    cAI_CoordinateGuard_RemoveEnemyController_00454490(self, (uint8_t)a1);
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x34C) = 0;
    AT(float, (uint8_t*)(((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 27) << 5) + (word_t)self), 0x0) = 1.0f;
}

// @fn 0x00456090 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_Init_00456090(cAI_CoordinateGuard* self, word_t a1)
{
    cAI_CoordinateGuard_ResetData_004536E0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    aAI_Coordinator_ClearControllerList_007BC000(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
    cAI_CoordinateGuard_ResetEnemies_004551C0(self);
}

// @fn 0x0043FDA0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ResetSlot_0043FDA0(aAI_Coordinator* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x10) = 1;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x14) = 26;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x18) = 0;
}

// @fn 0x00458560 void(ecx,s0:b)
extern "C" void cAI_CoordinateIdle_ResetSlotData_00458560(cAI_CoordinateIdle* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x2D0) = 0;
}

// @fn 0x00458580 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateIdle_SetSlotFlag_00458580(cAI_CoordinateIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x2D0) = a2;
}

// @fn 0x004585A0 eax(ecx,s0:b)
extern "C" word_t cAI_CoordinateIdle_GetSlotFlag_004585A0(cAI_CoordinateIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x2D0);
}

// @fn 0x00458E90 void(ecx,s0,s1)
extern "C" void cAI_CoordinateInvestigate_SetInstructions_00458E90(cAI_CoordinateInvestigate* self, uint8_t* a1, word_t a2)
{
    self->objective = (aAI_Objective*)(a2);
    self->enemyId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    self->sayComms = (int32_t)(AITaskParams_t_GetReversePath_00427690(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x00458EE0 void(ecx,s0)
extern "C" void aAI_Coordinator_ReleaseEntity_00458EE0(aAI_Coordinator* self, word_t a1)
{
    uint8_t* v1 = aAI_Coordinator_GetSlotController_0043FEB0(self, (uint8_t)a1);
    aAI_Controller_RemoveEntity_0043D2D0(v1, AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0));
    aAI_Coordinator_ClearSlotController_0043FE90(self, (uint8_t)a1);
    aAI_Coordinator_SetSlotState_0043FE10(self, (uint8_t)a1, 1);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, (uint8_t)a1, 26);
}

// @fn 0x00458F50 eax(ecx)
extern "C" word_t cAI_CoordinateInvestigate_IsRunning_00458F50(cAI_CoordinateInvestigate* self)
{
    return ((word_t)self->previousState) == 1;
}

// @fn 0x00458F60 eax(ecx)
extern "C" word_t cAI_CoordinateInvestigate_IsWalking_00458F60(cAI_CoordinateInvestigate* self)
{
    return ((word_t)self->previousState) == 2;
}

// @fn 0x00458F70 eax(ecx)
extern "C" word_t cAI_CoordinateInvestigate_GetValue33C_00458F70(cAI_CoordinateInvestigate* self)
{
    return AT(word_t, self, 0x33C);
}

// @fn 0x00458F80 eax(ecx)
extern "C" word_t cAI_CoordinateInvestigate_GetHasHeard_00458F80(cAI_CoordinateInvestigate* self)
{
    return (word_t)self->hasHeard;
}

// @fn 0x00458FB0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_SetForceMove_00458FB0(cAI_CoordinateInvestigate* self)
{
    self->forceMove = 1;
}

// @fn 0x00459130 void(ecx,s0:b)
extern "C" void cAI_CoordinateInvestigate_OnEntityRemoved_00459130(cAI_CoordinateInvestigate* self, uint8_t a1)
{
    uint8_t* v3 = AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0);
    AIEntity_t_SetAlertState_00421130(v3, 4);
    AT(word_t, v3, 0x1C8) = 0;
}

// @fn 0x00459350 eax(ecx)
extern "C" word_t cAI_CoordinateInvestigate_TakeArrivedFlag_00459350(cAI_CoordinateInvestigate* self)
{
    word_t v1 = ((word_t)self->arrived);
    self->arrived = 0;
    return v1;
}

// @fn 0x00459370 void(ecx)
extern "C" void cAI_CoordinateInvestigate_ClearThresholds_00459370(cAI_CoordinateInvestigate* self)
{
    self->thresholds = nullptr;
    AT(word_t, self, 0x344) = 0;
    AT(word_t, self, 0x348) = 0;
}

// @fn 0x00459390 void(ecx,s0,s1)
extern "C" void cAI_CoordinateInvestigate_SetThreshold_00459390(cAI_CoordinateInvestigate* self, word_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x340) = a2;
}

// @fn 0x00459A20 eax(ecx)
extern "C" word_t cAI_CoordinateInvestigate_GetAlertLevel_00459A20(cAI_CoordinateInvestigate* self)
{
    word_t v1 = ((word_t)self->state);
    return cAI_CoordinateInvestigate_StateToAlertLevel_00459420(v1);
}

// @fn 0x0045B050 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_SetRequestComms_0045B050(cAI_CoordinateKillEnemy* self, word_t a1)
{
    self->requestComms = 1;
}

// @fn 0x0045B4B0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ClearThresholds_0045B4B0(cAI_CoordinateKillEnemy* self)
{
    self->thresholds = nullptr;
    AT(word_t, self, 0x2F4) = 0;
    AT(word_t, self, 0x2F8) = 0;
    AT(word_t, self, 0x2FC) = 0;
    AT(word_t, self, 0x300) = 0;
    AT(word_t, self, 0x304) = 0;
    AT(word_t, self, 0x308) = 0;
    AT(word_t, self, 0x30C) = 0;
    AT(word_t, self, 0x310) = 0;
    AT(word_t, self, 0x314) = 0;
    AT(word_t, self, 0x318) = 0;
    AT(word_t, self, 0x31C) = 0;
    AT(word_t, self, 0x320) = 0;
    AT(word_t, self, 0x324) = 0;
    AT(word_t, self, 0x328) = 0;
    AT(word_t, self, 0x32C) = 0;
    AT(word_t, self, 0x330) = 0;
    AT(word_t, self, 0x334) = 0;
    AT(word_t, self, 0x338) = 0;
    AT(word_t, self, 0x33C) = 0;
    AT(word_t, self, 0x340) = 0;
    AT(word_t, self, 0x344) = 0;
    AT(word_t, self, 0x348) = 0;
    AT(word_t, self, 0x34C) = 0;
    AT(word_t, self, 0x350) = 0;
    AT(word_t, self, 0x354) = 0;
    AT(word_t, self, 0x358) = 0;
    AT(word_t, self, 0x35C) = 0;
    AT(word_t, self, 0x360) = 0;
    AT(word_t, self, 0x364) = 0;
    AT(word_t, self, 0x368) = 0;
    AT(word_t, self, 0x36C) = 0;
    AT(word_t, self, 0x370) = 0;
    AT(word_t, self, 0x374) = 0;
    AT(word_t, self, 0x378) = 0;
    AT(word_t, self, 0x37C) = 0;
}

// @fn 0x0045B590 void(ecx,s0,s1,s2)
extern "C" void cAI_CoordinateKillEnemy_SetThreshold_0045B590(cAI_CoordinateKillEnemy* self, word_t a1, word_t a2, word_t a3)
{
    AT(word_t, ((uint8_t*)self + ((a2 + ((a1 + (a1 * 2)) * 2)) * 4)), 0x2F0) = a3;
}

// @fn 0x0045BF10 eax(ecx)
extern "C" word_t cAI_CoordinateKillEnemy_GetAlertLevel_0045BF10(cAI_CoordinateKillEnemy* self)
{
    word_t v1 = ((word_t)self->state);
    return cAI_CoordinateKillEnemy_StateToAlertLevel_0045B660(v1);
}

// @fn 0x0045D840 void(ecx,s0:b)
extern "C" void OnEntityRemoved_0045D840(void* self, uint8_t a1)
{
    AIEntity_t_SetAlertState_00421130(AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (AT(uint8_t*, self, 0x8) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0), 4);
}

// @fn 0x0045DA80 void(ecx)
extern "C" void cAI_CoordinateSearch_ClearNodes_0045DA80(cAI_CoordinateSearch* self)
{
    self->numNodes = (uint16_t)((uint16_t)0);
    self->nodes = nullptr;
    self->timeoutTimer = 0;
}

// @fn 0x0045E480 void(ecx,s0)
extern "C" void cAI_CoordinateSearch_Init_0045E480(cAI_CoordinateSearch* self, word_t a1)
{
    cAI_CoordinateSearch_ResetData_0045DF30(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    aAI_Coordinator_ClearControllerList_007BC000(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
}

// @fn 0x0045E900 eax(ecx,s0,s1)
extern "C" word_t cAI_CoordinateSearch_SetInstructions_0045E900(cAI_CoordinateSearch* self, uint8_t* a1, word_t a2)
{
    self->objective = (aAI_Objective*)(a2);
    self->centreNode = (void*)(AITaskParams_t_GetNode_00427330(a1));
    self->entityId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    word_t v3 = AITaskParams_t_GetSearchType_00427EF0(a1);
    self->runFlag = (int32_t)(AITaskParams_t_GetReversePath_00427690(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
    return cAI_CoordinateSearch_GenerateNodes_0045E6F0(self, v3);
}

// @fn 0x0045E970 void(ecx)
extern "C" void cAI_Goal_t_SetFlag30_0045E970(cAI_Goal_t* self)
{
    AT(word_t, self, 0x30) = 1;
}

// @fn 0x0045E980 eax(ecx)
extern "C" word_t cAI_Goal_t_GetFlag30_0045E980(cAI_Goal_t* self)
{
    return AT(word_t, self, 0x30);
}

// @fn 0x0045E990 void(ecx,s0)
extern "C" void cAI_Goal_t_SetTargetId_0045E990(cAI_Goal_t* self, word_t a1)
{
    self->targetId = a1;
}

// @fn 0x0045E9A0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self)
{
    return (word_t)self->targetId;
}

// @fn 0x0045E9B0 void(ecx,s0)
extern "C" void cAI_Goal_t_SetType_0045E9B0(cAI_Goal_t* self, word_t a1)
{
    self->type = a1;
}

// @fn 0x0045EA00 eax(ecx)
extern "C" word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self)
{
    return (word_t)self->memberId;
}

// @fn 0x0045EA10 eax(ecx)
extern "C" word_t cAI_Goal_t_GetNode_0045EA10(cAI_Goal_t* self)
{
    return (word_t)self->node;
}

// @fn 0x0045EA20 void(ecx,s0)
extern "C" void cAI_Goal_t_SetPosition_0045EA20(cAI_Goal_t* self, uint8_t* a1)
{
    AT(float, self, 0x44) = AT(float, a1, 0x0);
    AT(float, self, 0x48) = AT(float, a1, 0x4);
    AT(float, self, 0x4C) = AT(float, a1, 0x8);
    AT(float, self, 0x50) = AT(float, a1, 0xC);
    self->hasPosition = 1;
}

// @fn 0x0045EA60 void(ecx,s0)
extern "C" void cAI_Goal_t_SetPath_0045EA60(cAI_Goal_t* self, word_t a1)
{
    self->path = (void*)(a1);
}

// @fn 0x0045EA70 eax(ecx)
extern "C" word_t cAI_Goal_t_GetPath_0045EA70(cAI_Goal_t* self)
{
    return (word_t)self->path;
}

// @fn 0x0045EA80 void(ecx,s0:b)
extern "C" void cAI_Goal_t_SetByte5C_0045EA80(cAI_Goal_t* self, uint8_t a1)
{
    AT(uint8_t, self, 0x5C) = (uint8_t)((uint8_t)a1);
}

// @fn 0x0045EA90 al(ecx)
extern "C" uint8_t cAI_Goal_t_GetByte5C_0045EA90(cAI_Goal_t* self)
{
    return AT(uint8_t, self, 0x5C);
}

// @fn 0x0045EAA0 void(ecx,s0)
extern "C" void cAI_Goal_t_SetDistance_0045EAA0(cAI_Goal_t* self, word_t a1)
{
    self->distance = a1;
}

// @fn 0x0045EAB0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetDistance_0045EAB0(cAI_Goal_t* self)
{
    return (word_t)self->distance;
}

// @fn 0x0045EAC0 void(ecx,s0)
extern "C" void cAI_Goal_t_SetRadius_0045EAC0(cAI_Goal_t* self, float a1)
{
    self->radius = a1;
}

// @fn 0x0045EAD0 st0(ecx)
extern "C" float cAI_Goal_t_GetRadius_0045EAD0(cAI_Goal_t* self)
{
    return self->radius;
}

// @fn 0x0045EAE0 void(ecx,s0)
extern "C" void cAI_Goal_t_SetGuardFlag_0045EAE0(cAI_Goal_t* self, word_t a1)
{
    self->guardFlag = a1;
}

// @fn 0x0045EAF0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetGuardFlag_0045EAF0(cAI_Goal_t* self)
{
    return (word_t)self->guardFlag;
}

// @fn 0x0045EB00 void(ecx,s0)
extern "C" void cAI_Goal_t_SetMoveMode_0045EB00(cAI_Goal_t* self, word_t a1)
{
    self->moveMode = a1;
}

// @fn 0x0045EB10 eax(ecx)
extern "C" word_t cAI_Goal_t_GetMoveMode_0045EB10(cAI_Goal_t* self)
{
    return (word_t)self->moveMode;
}

// @fn 0x0045EB20 void(ecx,s0)
extern "C" void cAI_Goal_t_SetField04_0045EB20(cAI_Goal_t* self, word_t a1)
{
    self->id = a1;
}

// @fn 0x0045EC50 eax(ecx)
extern "C" void* cAI_GoalDefinition_t_GetName_0045EC50(cAI_GoalDefinition_t* self)
{
    return (uint8_t*)self + 0x4;
}

// @fn 0x0045EC60 eax(ecx)
extern "C" word_t cAI_GoalDefinition_t_GetType_0045EC60(cAI_GoalDefinition_t* self)
{
    return (word_t)self->type;
}

// @fn 0x0045ECB0 eax(ecx)
extern "C" void* cAI_GoalDefinition_t_GetTargetName_0045ECB0(cAI_GoalDefinition_t* self)
{
    return (uint8_t*)self + 0x51;
}

// @fn 0x0045ECE0 eax(ecx)
extern "C" void* cAI_GoalDefinition_t_GetMemberName_0045ECE0(cAI_GoalDefinition_t* self)
{
    return (uint8_t*)self + 0x72;
}

// @fn 0x0045ED10 eax(ecx)
extern "C" void* cAI_GoalDefinition_t_GetName93_0045ED10(cAI_GoalDefinition_t* self)
{
    return (uint8_t*)self + 0x93;
}

// @fn 0x0045ED20 eax(ecx)
extern "C" word_t cAI_GoalDefinition_t_GetId_0045ED20(cAI_GoalDefinition_t* self)
{
    return (word_t)self->id;
}

// @fn 0x0045ED30 void(ecx)
extern "C" void cAI_GoalDefinition_t_ResetData_0045ED30(cAI_GoalDefinition_t* self)
{
    AT(uint8_t, self, 0x4) = (uint8_t)0;
    self->type = 18;
    AT(uint8_t, self, 0x30) = (uint8_t)0;
    AT(uint8_t, self, 0x51) = (uint8_t)0;
    AT(uint8_t, self, 0x72) = (uint8_t)0;
    AT(uint8_t, self, 0x93) = (uint8_t)0;
    self->instructions = nullptr;
    self->id = 0;
    self->valueB8 = 0;
    self->valueBC = 0;
    self->valueC0 = 0;
    self->valueC4 = 0;
}

// @fn 0x0045ED70 eax()
extern "C" void* AllocNextGoalId_0045ED70()
{
    uint8_t* v1 = AT(uint8_t*, g_006E7AF8, 0);
    AT(uint8_t*, g_006E7AF8, 0) = (v1 + 0x1);
    return v1 + 0x1;
}
