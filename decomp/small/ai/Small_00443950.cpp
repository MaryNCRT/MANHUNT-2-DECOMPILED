// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cAI_ControllerGuard.h"
#include "mh2/classes/cAI_ControllerHide.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerOrbit.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_ControllerStop.h"
#include "mh2/classes/cAI_CoordinateBoundary.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_CoordinateGenericCombat.h"
#include "mh2/classes/cAI_CoordinateGuard.h"

extern "C" {
void cAI_ControllerCombatBlind_Reset_00443160(void*);
void aAI_EntityIDArray_Allocate16_00440FF0(void*);
void aAI_Controller_ResetAllSlots_0043B540(void*);
void cAI_ControllerGotoGunfire_ResetData_00448EC0(void*);
word_t AITaskParams_t_GetNode_00427330(void*);
uint8_t* AITaskParams_t_GetPosition_00427510(void*);
void cAI_ControllerGotoGunfire_GatherNodes_00449920(void*);
void AITaskParams_t_Destroy_00428850(void*);
void DeleteAITaskParams_007AAFF0(void*);
void aAI_Controller_ResetSlotBase_0043B580(void*, uint8_t);
void cAI_ControllerGuard_ResetData_00449BA0(void*);
void cAI_ControllerHide_ResetData_0044AC00(void*);
void aAI_Controller_Constructor_0043DD10(void*);
void cAI_ControllerIdle_ResetData_007BFCB0(void*);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t);
void cAI_ControllerIdle_StartSpeechDelay_007BFE80(void*, uint8_t);
void cAI_ControllerIdle_StartSpeechTimer_00419AF0(void*, uint8_t);
word_t AITaskParams_t_GetSubjectId_00427B20(void*);
float AITaskParams_t_GetRadius_00427E50(void*);
word_t AITaskParams_t_GetDuration_00427D30(void*);
void cAI_ControllerOrbit_ResetData_0044EB00(void*);
word_t AITaskParams_t_GetTarget_00427400(void*);
word_t AITaskParams_t_GetMoveSpeedKind_004277C0(void*);
word_t AITaskParams_t_GetReversePath_00427690(void*);
word_t AITaskParams_t_GetSearchFlag_00427F70(void*);
void AIEntity_t_SetStateAndSightScale_00422640(void*, word_t, float);
void cAI_ControllerSearch_ResetData_0044F070(void*);
void cAI_ControllerStop_ResetData_00450DE0(void*);
void cAI_CoordinateBoundary_ResetData_00451CB0(void*);
void aAI_Coordinator_ClearControllerList_007BC000(void*);
void aAI_Coordinator_ResetAllSlots_00440B00(void*);
void cAI_CoordinateGenericAction_ResetData_00452530(void*);
void cAI_CoordinateGenericCombat_ResetData_004530A0(void*);
extern uint8_t vt_cAI_ControllerIdle_0063D7A4[];
extern uint8_t g_00659400[];
extern uint8_t g_AiPeds_006E5A70[];
extern uint8_t g_AiEntities_006E5B74[];
}
// @abi 0x00443160 void(ecx)
// @abi 0x00440FF0 void(ecx)
// @abi 0x0043B540 void(ecx)
// @abi 0x00448EC0 void(ecx)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427510 eax(ecx)
// @abi 0x00449920 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x0043B580 void(ecx,s0:b)
// @abi 0x00449BA0 void(ecx)
// @abi 0x0044AC00 void(ecx)
// @abi 0x0043DD10 eax(ecx)
// @abi 0x007BFCB0 void(ecx)
// @abi 0x004670B0 void(s0:b)
// @abi 0x007BFE80 void(ecx,s0:b)
// @abi 0x00419AF0 void(ecx,s0:b)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427E50 st0(ecx)
// @abi 0x00427D30 eax(ecx)
// @abi 0x0044EB00 void(ecx)
// @abi 0x00427400 eax(ecx)
// @abi 0x004277C0 eax(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x00427F70 eax(ecx)
// @abi 0x00422640 void(ecx,s0,s1)
// @abi 0x0044F070 void(ecx)
// @abi 0x00450DE0 void(ecx)
// @abi 0x00451CB0 void(ecx)
// @abi 0x007BC000 void(ecx)
// @abi 0x00440B00 void(ecx)
// @abi 0x00452530 void(ecx)
// @abi 0x004530A0 void(ecx)

// @fn 0x00443950 void(ecx,s0)
extern "C" void cAI_ControllerCombatBlind_Initialise_00443950(cAI_ControllerCombatBlind* self, word_t a1)
{
    cAI_ControllerCombatBlind_Reset_00443160(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x004494C0 void(ecx,s0)
extern "C" void cAI_ControllerGotoGunfire_Init_004494C0(cAI_ControllerGotoGunfire* self, word_t a1)
{
    cAI_ControllerGotoGunfire_ResetData_00448EC0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00449A50 void(ecx,s0,s1)
extern "C" void cAI_ControllerGotoGunfire_SetInstructions_00449A50(cAI_ControllerGotoGunfire* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->node = (void*)(AITaskParams_t_GetNode_00427330(a1));
    uint8_t* v2 = AITaskParams_t_GetPosition_00427510(a1);
    AT(float, self, 0x564) = AT(float, v2, 0x0);
    AT(float, self, 0x568) = AT(float, v2, 0x4);
    AT(float, self, 0x56C) = AT(float, v2, 0x8);
    AT(float, self, 0x570) = AT(float, v2, 0xC);
    float v7 = AT(float, self, 0x568);
    AT(float, self, 0x568) = (float)(v7 + 0.5f);
    AT(float, self, 0x568) = ((float)((float)(v7 + 0.5f) - AT(float, g_00659400, 0)) + 0.800000011920929f);
    cAI_ControllerGotoGunfire_GatherNodes_00449920(self);
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x00449C30 void(ecx,s0)
extern "C" void cAI_ControllerGuard_ResetSlot_00449C30(cAI_ControllerGuard* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 156) * 8)), 0x0) = 3;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E4) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E8) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4EC) = 0;
    AT(uint8_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4F0) = (uint8_t)0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4F4) = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x00449CA0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerGuard_GetIsWandering_00449CA0(cAI_ControllerGuard* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E4);
}

// @fn 0x00449D10 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_ClearWaitTimer_00449D10(cAI_ControllerGuard* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E8) = 0;
}

// @fn 0x00449D70 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_ClearSpeech_00449D70(cAI_ControllerGuard* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4EC) = 0;
}

// @fn 0x0044A140 void(ecx,s0)
extern "C" void cAI_ControllerGuard_Init_0044A140(cAI_ControllerGuard* self, word_t a1)
{
    cAI_ControllerGuard_ResetData_00449BA0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x0044AC40 void(ecx,s0)
extern "C" void cAI_ControllerHide_ResetSlot_0044AC40(cAI_ControllerHide* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E0) = 1;
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E4) = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x0044ACD0 void(ecx,s0:b)
extern "C" void cAI_ControllerHide_ClearTimer_0044ACD0(cAI_ControllerHide* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x4E4) = 0;
}

// @fn 0x0044AD60 eax(ecx)
extern "C" word_t cAI_ControllerHide_GetTargetPed_0044AD60(cAI_ControllerHide* self)
{
    return AT(word_t, (g_AiPeds_006E5A70 + (((word_t)self->targetEntityId) * 4)), 0x0);
}

// @fn 0x0044AE50 eax(ecx)
extern "C" word_t cAI_ControllerHide_GetTargetEntityId_0044AE50(cAI_ControllerHide* self)
{
    return (word_t)self->targetEntityId;
}

// @fn 0x0044AE80 void(ecx,s0)
extern "C" void cAI_ControllerHide_Init_0044AE80(cAI_ControllerHide* self, word_t a1)
{
    cAI_ControllerHide_ResetData_0044AC00(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x0044B280 eax(ecx)
extern "C" word_t cAI_ControllerIdle_IsStandIdle_0044B280(cAI_ControllerIdle* self)
{
    return AT(word_t, self, 0x8A0) == 1;
}

// @fn 0x0044B370 void(ecx,s0)
extern "C" void cAI_ControllerIdle_ResetSlot_0044B370(cAI_ControllerIdle* self, word_t a1)
{
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E0) = 18;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E4) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E8) = 0;
    AT(word_t, ((uint8_t*)self + (((((uint8_t)a1 + 21) << 4) - ((uint8_t)a1 + 21)) * 4)), 0x0) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4F0) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4F4) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4F8) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4FC) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x500) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x504) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x508) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C) = 4;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x510) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x514) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x518) = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x0044B400 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E0) = a2;
}

// @fn 0x0044B420 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_GetSubState_0044B420(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E0);
}

// @fn 0x0044B4E0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_ClearDurationTimer_0044B4E0(cAI_ControllerIdle* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E4) = 0;
}

// @fn 0x0044B5B0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_ClearSpeechDelay_0044B5B0(cAI_ControllerIdle* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4E8) = 0;
}

// @fn 0x0044B810 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetNode_0044B810(cAI_ControllerIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4F8) = a2;
}

// @fn 0x0044B870 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_GetNode_0044B870(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4F8);
}

// @fn 0x0044B890 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetReturnFlag_0044B890(cAI_ControllerIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4FC) = a2;
}

// @fn 0x0044B8B0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_GetReturnFlag_0044B8B0(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x4FC);
}

// @fn 0x0044B8D0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetAnimStarted_0044B8D0(cAI_ControllerIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x500) = a2;
}

// @fn 0x0044B8F0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_GetAnimStarted_0044B8F0(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x500);
}

// @fn 0x0044BA60 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetEntity28_0044BA60(cAI_ControllerIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x508) = a2;
}

// @fn 0x0044BA80 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetPathRetryPhase_0044BA80(cAI_ControllerIdle* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C) = a2;
}

// @fn 0x0044BAA0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_GetPathRetryPhase_0044BAA0(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C);
}

// @fn 0x0044BB60 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_IsPhase0_0044BB60(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C) == 0;
}

// @fn 0x0044BB80 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_IsPhase1_0044BB80(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C) == 1;
}

// @fn 0x0044BBA0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_IsPhase2_0044BBA0(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C) == 2;
}

// @fn 0x0044BBC0 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerIdle_IsPhase3_0044BBC0(cAI_ControllerIdle* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x50C) == 3;
}

// @fn 0x0044C2B0 void(ecx)
extern "C" void cAI_ControllerIdle_ClearCandidates_0044C2B0(cAI_ControllerIdle* self)
{
    AT(word_t, self, 0x918) = 0;
    AT(word_t, self, 0x91C) = 0;
    AT(word_t, self, 0x920) = 0;
    AT(word_t, self, 0x924) = 0;
    AT(word_t, self, 0x928) = 0;
    AT(word_t, self, 0x92C) = 0;
    AT(word_t, self, 0x930) = 0;
    AT(word_t, self, 0x934) = 0;
    self->numCandidateEntities = (uint8_t)((uint8_t)0);
    self->candidateNodes = nullptr;
    AT(word_t, self, 0x940) = 0;
    AT(word_t, self, 0x944) = 0;
    AT(word_t, self, 0x948) = 0;
    AT(word_t, self, 0x94C) = 0;
    AT(word_t, self, 0x950) = 0;
    AT(word_t, self, 0x954) = 0;
    AT(word_t, self, 0x958) = 0;
    self->numCandidateNodes = (uint8_t)((uint8_t)0);
}

// @fn 0x0044C5C0 eax(ecx)
extern "C" void* cAI_ControllerIdle_Constructor_0044C5C0(cAI_ControllerIdle* self)
{
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerIdle_0063D7A4;
    AT(word_t, self, 0x8A8) = 0;
    AT(word_t, self, 0x8AC) = 0;
    AT(word_t, self, 0x8B0) = 0;
    AT(word_t, self, 0x8C8) = 0;
    AT(word_t, self, 0x8CC) = 0;
    AT(word_t, self, 0x8D4) = 0;
    self->hasDefinition = 0;
    AT(word_t, self, 0x8E4) = 0;
    AT(word_t, self, 0x8E8) = 0;
    AT(word_t, self, 0x8EC) = 0;
    AT(word_t, self, 0x904) = 0;
    AT(word_t, self, 0x908) = 0;
    AT(word_t, self, 0x910) = 0;
    self->hasSpeech = 0;
    self->patrolFinished = 0;
    self->initialised = 0;
    cAI_ControllerIdle_ResetData_007BFCB0(self);
    return self;
}

// @fn 0x0044C6D0 void(ecx,s0)
extern "C" void cAI_ControllerIdle_OnEntityAdded_0044C6D0(cAI_ControllerIdle* self, word_t a1)
{
    aAI_EntityInterface_NullStub_ret4_004670B0(1);
    cAI_ControllerIdle_StartSpeechDelay_007BFE80(self, (uint8_t)a1);
    cAI_ControllerIdle_StartSpeechTimer_00419AF0(self, (uint8_t)a1);
}

// @fn 0x0044EAA0 void(ecx,s0,s1)
extern "C" void cAI_ControllerOrbit_SetInstructions_0044EAA0(cAI_ControllerOrbit* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->targetEntityId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    self->radius = AITaskParams_t_GetRadius_00427E50(a1);
    self->distance = (float)(int32_t)(AITaskParams_t_GetDuration_00427D30(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x0044ECB0 eax(ecx)
extern "C" word_t cAI_ControllerOrbit_GetTargetEntityId_0044ECB0(cAI_ControllerOrbit* self)
{
    return (word_t)self->targetEntityId;
}

// @fn 0x0044ECE0 void(ecx,s0)
extern "C" void cAI_ControllerOrbit_Init_0044ECE0(cAI_ControllerOrbit* self, word_t a1)
{
    cAI_ControllerOrbit_ResetData_0044EB00(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x0044EF50 void(ecx,s0,s1)
extern "C" void cAI_ControllerSearch_SetInstructions_0044EF50(cAI_ControllerSearch* self, uint8_t* a1, word_t a2)
{
    self->coordinator = (aAI_Coordinator*)(a2);
    self->entity = (void*)(AITaskParams_t_GetTarget_00427400(a1));
    self->node = (void*)(AITaskParams_t_GetNode_00427330(a1));
    self->run = (int32_t)(AITaskParams_t_GetMoveSpeedKind_004277C0(a1));
    self->value66C = (int32_t)(AITaskParams_t_GetReversePath_00427690(a1));
    self->value670 = (int32_t)(AITaskParams_t_GetSearchFlag_00427F70(a1));
    self->radius = AITaskParams_t_GetRadius_00427E50(a1);
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x0044F040 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_OnEntityRemoved_0044F040(cAI_ControllerSearch* self, uint8_t a1)
{
    AIEntity_t_SetStateAndSightScale_00422640(AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0), 0, 0.0f);
    aAI_EntityInterface_NullStub_ret4_004670B0(0);
}

// @fn 0x0044F0F0 void(ecx,s0)
extern "C" void cAI_ControllerSearch_ResetSlot_0044F0F0(cAI_ControllerSearch* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 156) * 8)), 0x0) = 9;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E4) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E8) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4EC) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4F0) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4F4) = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x0044F140 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerSearch_GetSubState_0044F140(cAI_ControllerSearch* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + 52) + (((uint8_t)a1 + 52) * 2)) * 8)), 0x0);
}

// @fn 0x0044F260 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerSearch_HasLookTimer_0044F260(cAI_ControllerSearch* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4E8) != 0;
}

// @fn 0x0044F2E0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerSearch_SetAnimStarted_0044F2E0(cAI_ControllerSearch* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4EC) = a2;
}

// @fn 0x0044F300 eax(ecx,s0:b)
extern "C" word_t cAI_ControllerSearch_GetAnimStarted_0044F300(cAI_ControllerSearch* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x4EC);
}

// @fn 0x0044FBB0 void(ecx,s0)
extern "C" void cAI_ControllerSearch_Init_0044FBB0(cAI_ControllerSearch* self, word_t a1)
{
    cAI_ControllerSearch_ResetData_0044F070(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00450EC0 void(ecx,s0)
extern "C" void cAI_ControllerStop_ReadPosition_00450EC0(cAI_ControllerStop* self, uint8_t* a1)
{
    uint8_t* v1 = AITaskParams_t_GetPosition_00427510(a1);
    AT(float, self, 0x524) = AT(float, v1, 0x0);
    AT(float, self, 0x528) = AT(float, v1, 0x4);
    AT(float, self, 0x52C) = AT(float, v1, 0x8);
    AT(float, self, 0x530) = AT(float, v1, 0xC);
}

// @fn 0x00451030 void(ecx,s0)
extern "C" void cAI_ControllerStop_ReadNodeAndPosition_00451030(cAI_ControllerStop* self, uint8_t* a1)
{
    self->node = (void*)(AITaskParams_t_GetNode_00427330(a1));
    uint8_t* v2 = AITaskParams_t_GetPosition_00427510(a1);
    AT(float, self, 0x524) = AT(float, v2, 0x0);
    AT(float, self, 0x528) = AT(float, v2, 0x4);
    AT(float, self, 0x52C) = AT(float, v2, 0x8);
    AT(float, self, 0x530) = AT(float, v2, 0xC);
}

// @fn 0x004510A0 void(ecx,s0)
extern "C" void cAI_ControllerStop_ResetSlot_004510A0(cAI_ControllerStop* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x4E0) = 6;
    aAI_Controller_ResetSlotBase_0043B580(self, (uint8_t)a1);
}

// @fn 0x00451670 void(ecx,s0)
extern "C" void cAI_ControllerStop_Init_00451670(cAI_ControllerStop* self, word_t a1)
{
    cAI_ControllerStop_ResetData_00450DE0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    self->initialised = 1;
    aAI_Controller_ResetAllSlots_0043B540(self);
}

// @fn 0x00451C20 void(ecx,s0,s1)
extern "C" void cAI_CoordinateBoundary_SetInstructions_00451C20(cAI_CoordinateBoundary* self, uint8_t* a1, word_t a2)
{
    self->objective = (aAI_Objective*)(a2);
    self->enemyId = (int32_t)(AITaskParams_t_GetSubjectId_00427B20(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x00451D80 void(ecx,s0)
extern "C" void cAI_CoordinateBoundary_Init_00451D80(cAI_CoordinateBoundary* self, word_t a1)
{
    cAI_CoordinateBoundary_ResetData_00451CB0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    aAI_Coordinator_ClearControllerList_007BC000(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
}

// @fn 0x00452CE0 void(ecx,s0)
extern "C" void cAI_CoordinateGenericAction_Init_00452CE0(cAI_CoordinateGenericAction* self, word_t a1)
{
    cAI_CoordinateGenericAction_ResetData_00452530(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    aAI_Coordinator_ClearControllerList_007BC000(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
}

// @fn 0x00453350 void(ecx,s0)
extern "C" void cAI_CoordinateGenericCombat_Init_00453350(cAI_CoordinateGenericCombat* self, word_t a1)
{
    cAI_CoordinateGenericCombat_ResetData_004530A0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = (cAI_Pack*)(a1);
    aAI_Coordinator_ClearControllerList_007BC000(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
}

// @fn 0x00453770 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_OnEntityAdded_00453770(cAI_CoordinateGuard* self, uint8_t a1)
{
    word_t v2 = AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0);
    uint8_t* v3 = AT(uint8_t*, (g_AiPeds_006E5A70 + (v2 * 4)), 0x0);
    AT(word_t, v3, 0xF7C) = (AT(word_t, v3, 0xF7C) & 0xFFFFFEFF);
    uint8_t* v5 = AT(uint8_t*, (g_AiEntities_006E5B74 + (v2 * 4)), 0x0);
    AT(word_t, v5, 0x100) = 1;
    AT(word_t, v5, 0x104) = 0;
}

// @fn 0x00453920 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_ResetMember_00453920(cAI_CoordinateGuard* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 4)) + 0x244) * 4)), 0x0) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x914) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x918) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x91C) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x920) = 0;
}

// @fn 0x00453980 eax(ecx,s0:b)
extern "C" word_t cAI_CoordinateGuard_GetMemberEngaged_00453980(cAI_CoordinateGuard* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + 116) + (((uint8_t)a1 + 116) * 4)) * 4)), 0x0);
}

// @fn 0x004539A0 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_SetMemberSpeechTimer_004539A0(cAI_CoordinateGuard* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x914) = a2;
}

// @fn 0x00453A40 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_SetMemberFaceSpeechTimer_00453A40(cAI_CoordinateGuard* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x918) = a2;
}

// @fn 0x00453A60 eax(ecx,s0:b)
extern "C" word_t cAI_CoordinateGuard_GetMemberFaceSpeechTimer_00453A60(cAI_CoordinateGuard* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x918);
}
