// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AiGoal_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiSenses_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_ObjectiveIdle.h"

extern "C" {
void aAI_Coordinator_RemoveEntity_004409A0(void*, word_t);
void aAI_Objective_SetSlotState_00441080(void*, uint8_t, word_t);
void cAI_ObjectiveBeBuddy_SetSlotState_00460C30(void*, uint8_t, word_t);
word_t AITaskParams_t_GetGoal_00427B90(void*);
void AITaskParams_t_Destroy_00428850(void*);
void DeleteAITaskParams_007AAFF0(void*);
word_t cAI_ObjectiveBeBuddy_ResetBuddyEntity_00460A90(void*);
void cAI_ObjectiveHuntEnemy_SetSlotState_00463310(void*, uint8_t, word_t);
void Sub_00420CC0(void*, word_t);
void cAI_ObjectiveHuntEnemy_ClearNoMemberTimer_00463DD0(void*);
void AiKnownTarget_t_ClearPendingArea_0046BD30(void*);
uint8_t* CreateAISight_0041C560();
void AiVision_t_Init_0046E160(void*, word_t);
void AiSenses_t_DestroyChildren_0043E510(void*);
uint8_t* CreateAITaskParams_0041C540();
void AITaskParams_t_Init_0045C990(void*, word_t);
void String_t_String_t_005FDA60(void*);
void CStrId_t_SetString_005FDD60(void*, word_t);
word_t CAutoPed_StopAct_0051CD20(void*);
word_t CAutoPed_StartEvade_0051D120(void*, word_t, float);
word_t CAutoPed_StartOrbit_0051D170(void*, word_t, float, float);
void CNavPoint_SetPosition_0049CF30(void*, word_t);
void CNavPoint_SetPed_0049D140(void*, word_t);
word_t CPedActGoto_Begin_0047A9B0(void*);
void CPedActGo_StartInternal_0047B3C0(void*, word_t, float, float);
uint8_t* CPedAct_GetPedNavigation_004742D0(void*);
void CPedActEvade_EnterRun_0047BA90(void*);
word_t CAutoPed_StartActHide_0051F1C0(void*, word_t);
word_t CAutoPed_StartActCoverSeek2_0051F0F0(void*, word_t);
word_t CAutoPed_StartActCoverExit_0051F150(void*, void*, void*, word_t);
word_t CPedActCoverSeek_FindCoverNode_0047EAA0(void*, word_t);
word_t CPedActBlindGunCombat_StartCommon_00482210(void*, word_t, word_t, float);
void CNavPoint_SetEntity_0049D0F0(void*, word_t);
void CPedActGunCoverCombat_TryPeek_00482A00(void*);
uint8_t* CPedAct_GetPedMovement_00474300(void*);
void PtrList_t_RemoveData_005F4450(void*, word_t);
extern uint8_t g_00638A9C[];
extern uint8_t g_0063BD50[];
extern uint8_t g_0063CE70[];
extern uint8_t g_0063D83C[];
extern uint8_t vt_CCombatRepeats_0063DD14[];
extern uint8_t vt_CMeleeTraits_0063DD1C[];
extern uint8_t g_0063DDB8[];
extern uint8_t g_0063DF08[];
extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t g_VisionWriteBank_006884A0[];
extern uint8_t g_CoverNeeded_006892F8[];
extern uint8_t g_AiEntities_006E5B74[];
extern uint8_t g_VisionTestCounts_006E7B5C[];
extern uint8_t g_006E7B60[];
extern uint8_t g_VisionSchedulerReady_006E7B64[];
extern uint8_t g_VisionReadBank_006E7B68[];
extern uint8_t g_VisionMostTests_006E7B69[];
extern uint8_t g_VisionFewestTests_006E7B6A[];
extern uint8_t g_VisionSchedulerFrame_006E7B6C[];
extern uint8_t g_VisionUnbalanced_006E7B70[];
extern uint8_t g_State6Entered_006EAE1C[];
extern uint8_t g_LeaderAttacking_006EAE44[];
extern uint8_t g_TargetFleeing_006EAE48[];
extern uint8_t g_GroupLeader_006EAE4C[];
extern uint8_t g_GroupBacksOff_006EAE50[];
extern uint8_t g_LeaderTimeout_006EAE54[];
extern uint8_t g_ApproachingPeds_006EAE80[];
extern uint8_t g_FindSpacePeds_006EAE90[];
}
// @abi 0x004409A0 void(ecx,s0)
// @abi 0x00441080 void(ecx,s0:b,s1)
// @abi 0x00460C30 void(ecx,s0:b,s1)
// @abi 0x00427B90 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00460A90 eax(ecx)
// @abi 0x00463310 void(ecx,s0:b,s1)
// @abi 0x00420CC0 void(ecx,s0)
// @abi 0x00463DD0 void(ecx)
// @abi 0x0046BD30 void(ecx)
// @abi 0x0041C560 eax()
// @abi 0x0046E160 eax(ecx,s0)
// @abi 0x0043E510 void(ecx)
// @abi 0x0041C540 eax()
// @abi 0x0045C990 void(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x0051CD20 eax(ecx)
// @abi 0x0051D120 eax(ecx,s0,s1)
// @abi 0x0051D170 eax(ecx,s0,s1,s2)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D140 eax(ecx,s0)
// @abi 0x0047A9B0 eax(ecx)
// @abi 0x0047B3C0 eax(ecx,s0,s1,s2)
// @abi 0x004742D0 eax(ecx)
// @abi 0x0047BA90 void(ecx)
// @abi 0x0051F1C0 eax(ecx,s0)
// @abi 0x0051F0F0 eax(ecx,s0)
// @abi 0x0051F150 eax(ecx,s0,s1,s2)
// @abi 0x0047EAA0 eax(ecx,s0)
// @abi 0x00482210 eax(ecx,s0,s1,s2)
// @abi 0x0049D0F0 void(ecx,s0)
// @abi 0x00482A00 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x005F4450 void(ecx,s0)

// @fn 0x00460DE0 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_RemoveMemberFromController_00460DE0(cAI_ObjectiveBeBuddy* self, word_t a1)
{
    aAI_Coordinator_RemoveEntity_004409A0(((uint8_t*)self->controller), AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0));
    aAI_Objective_SetSlotState_00441080(self, (uint8_t)a1, 1);
    cAI_ObjectiveBeBuddy_SetSlotState_00460C30(self, (uint8_t)a1, 0);
}

// @fn 0x00461860 eax(ecx,s0)
extern "C" word_t cAI_ObjectiveBeBuddy_SetGoal_00461860(cAI_ObjectiveBeBuddy* self, uint8_t* a1)
{
    self->goal = (void*)(AITaskParams_t_GetGoal_00427B90(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
    return cAI_ObjectiveBeBuddy_ResetBuddyEntity_00460A90(self);
}

// @fn 0x00463850 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_RemoveMemberFromController_00463850(cAI_ObjectiveHuntEnemy* self, word_t a1)
{
    aAI_Coordinator_RemoveEntity_004409A0(((uint8_t*)self->controller), AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0));
    aAI_Objective_SetSlotState_00441080(self, (uint8_t)a1, 1);
    cAI_ObjectiveHuntEnemy_SetSlotState_00463310(self, (uint8_t)a1, 0);
}

// @fn 0x00464DF0 void(ecx,s0:b)
extern "C" void cAI_ObjectiveHuntEnemy_OnMemberAdded_00464DF0(cAI_ObjectiveHuntEnemy* self, uint8_t a1)
{
    Sub_00420CC0(AT(uint8_t*, (g_AiEntities_006E5B74 + (AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0) * 4)), 0x0), 1);
    cAI_ObjectiveHuntEnemy_ClearNoMemberTimer_00463DD0(self);
}

// @fn 0x00466830 void(ecx,s0)
extern "C" void cAI_ObjectiveIdle_SetGoal_00466830(cAI_ObjectiveIdle* self, uint8_t* a1)
{
    self->goal = (void*)(AITaskParams_t_GetGoal_00427B90(a1));
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x0046BAC0 eax(ecx)
extern "C" word_t AiGoal_t_GetType_0046BAC0(AiGoal_t* self)
{
    return (word_t)self->type;
}

// @fn 0x0046BB10 eax(ecx)
extern "C" word_t AiKnownTarget_t_GetSourceEntity_0046BB10(AiKnownTarget_t* self)
{
    return (word_t)self->evidenceSourceId;
}

// @fn 0x0046BB20 eax(ecx)
extern "C" word_t Sub_0046BB20(AiKnownTarget_t* self)
{
    return AT(word_t, self, 0x7C);
}

// @fn 0x0046BB30 al(ecx)
extern "C" uint8_t AiKnownTarget_t_GetPursuerCount_0046BB30(AiKnownTarget_t* self)
{
    return self->pursuerCount;
}

// @fn 0x0046BBD0 void(ecx,s0,s1,s2)
extern "C" void AiKnownTarget_t_GetAreaReport_0046BBD0(AiKnownTarget_t* self, uint8_t* a1, uint8_t* a2, uint8_t* a3)
{
    AT(word_t, a1, 0x0) = AT(word_t, self, 0xD8);
    AT(word_t, a2, 0x0) = AT(word_t, self, 0xDC);
    AT(uint8_t, a3, 0x0) = (uint8_t)(AT(uint8_t, self, 0xE0));
}

// @fn 0x0046BC00 void(ecx)
extern "C" void AiKnownTarget_t_IncrementPursuers_0046BC00(AiKnownTarget_t* self)
{
    self->pursuerCount = (uint8_t)((self->pursuerCount + 1));
}

// @fn 0x0046BC10 void(ecx)
extern "C" void AiKnownTarget_t_DecrementPursuers_0046BC10(AiKnownTarget_t* self)
{
    self->pursuerCount = (uint8_t)((self->pursuerCount + 255));
}

// @fn 0x0046BC20 void(ecx)
extern "C" void AiKnownTarget_t_ClearSharedState_0046BC20(AiKnownTarget_t* self)
{
    AT(word_t, self, 0x38) = 0;
    self->shareTime = 0;
}

// @fn 0x0046BC30 void(ecx)
extern "C" void AiKnownTarget_t_ClearLastKnownPosition_0046BC30(AiKnownTarget_t* self)
{
    self->lastKnownNode = nullptr;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
}

// @fn 0x0046BC50 void(ecx)
extern "C" void AiKnownTarget_t_ClearEvidence_0046BC50(AiKnownTarget_t* self)
{
    self->hasEvidence = 0;
    self->evidenceTime = 0;
    self->evidenceKind = 4;
    self->evidenceLevel = 9;
    self->evidenceSourceId = 0;
    AT(word_t, self, 0x7C) = 0;
    AT(word_t, self, 0x8C) = 0;
}

// @fn 0x0046BC80 void(ecx)
extern "C" void AiKnownTarget_t_ClearPrediction_0046BC80(AiKnownTarget_t* self)
{
    self->sourceDistance = 0.0f;
    self->hasPrediction = 0;
    self->predictedNode = nullptr;
    self->predictedPos = nullptr;
}

// @fn 0x0046BCA0 void(ecx)
extern "C" void AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(AiKnownTarget_t* self)
{
    self->hasQueuedEvidence = 0;
    self->queuedTime = 0;
    self->queuedKind = 4;
    self->queuedLevel = 9;
    self->queuedSourceId = 0;
    AT(word_t, self, 0xA8) = 0;
    AT(word_t, self, 0xAC) = 0;
}

// @fn 0x0046BCE0 void(ecx)
extern "C" void AiKnownTarget_t_ClearIncomingEvidence_0046BCE0(AiKnownTarget_t* self)
{
    self->hasIncomingEvidence = 0;
    self->incomingKind = 4;
    self->incomingLevel = 9;
    self->incomingSourceId = 0;
    AT(word_t, self, 0xC0) = 0;
    AT(word_t, self, 0xC4) = 0;
}

// @fn 0x0046BD10 void(ecx)
extern "C" void AiKnownTarget_t_ClearReportedArea_0046BD10(AiKnownTarget_t* self)
{
    self->reportedAreaId = -1;
    AT(word_t, self, 0xD0) = 4;
    AT(word_t, self, 0xD4) = 0;
}

// @fn 0x0046BD60 void(ecx)
extern "C" void AiKnownTarget_t_ClearAreaAcknowledge_0046BD60(AiKnownTarget_t* self)
{
    self->areaAcknowledged = 0;
    self->areaAcknowledgeExpiry = 0;
    AiKnownTarget_t_ClearPendingArea_0046BD30(self);
}

// @fn 0x0046BFE0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void AiKnownTarget_t_SetIncomingEvidence_0046BFE0(AiKnownTarget_t* self, word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    self->incomingSourceId = a3;
    self->incomingKind = a1;
    self->incomingLevel = a2;
    self->hasIncomingEvidence = 1;
    AT(word_t, self, 0xC0) = a5;
    AT(word_t, self, 0xC4) = a4;
}

// @fn 0x0046D2D0 void(ecx)
extern "C" void AiSenses_t_CreateVision_0046D2D0(AiSenses_t* self)
{
    uint8_t* v1 = CreateAISight_0041C560();
    word_t v2 = ((word_t)self->entity);
    self->vision = (AiVision_t*)v1;
    AiVision_t_Init_0046E160(v1, v2);
}

// @fn 0x0046D3B0 void(ecx)
extern "C" void AiSenses_t_Shutdown_0046D3B0(AiSenses_t* self)
{
    AiSenses_t_DestroyChildren_0043E510(self);
    self->active = 0;
}

// @fn 0x0046D670 eax(s0)
extern "C" void* CreateCommand_0046D670(word_t a1)
{
    uint8_t* v1 = CreateAITaskParams_0041C540();
    AITaskParams_t_Init_0045C990(v1, a1);
    return v1;
}

// @fn 0x0046D690 void()
extern "C" void AiVision_t_ResetCameraBudget_0046D690()
{
    AT(word_t, g_VisionTestCounts_006E7B5C, 0) = 0;
    AT(word_t, g_006E7B60, 0) = 0;
    AT(uint8_t, g_VisionReadBank_006E7B68, 0) = (uint8_t)0;
    AT(uint8_t, g_VisionWriteBank_006884A0, 0) = (uint8_t)1;
    AT(word_t, g_VisionSchedulerFrame_006E7B6C, 0) = 0;
    AT(uint8_t, g_VisionMostTests_006E7B69, 0) = (uint8_t)0;
    AT(uint8_t, g_VisionFewestTests_006E7B6A, 0) = (uint8_t)0;
    AT(word_t, g_VisionUnbalanced_006E7B70, 0) = 0;
    AT(word_t, g_VisionSchedulerReady_006E7B64, 0) = 1;
}

// @fn 0x0046D6D0 void(ecx,s0:b)
extern "C" void AiVision_t_ClearRecordPosition_0046D6D0(AiVision_t* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x28) = 0;
    AT(float, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x1C) = 0.0f;
    AT(float, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x18) = 0.0f;
    AT(float, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x14) = 0.0f;
    AT(float, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x10) = 0.0f;
}

// @fn 0x0046EB90 void(ecx,s0,s1,s2,s3)
extern "C" void CMeleeTraits_SetStanceWeights_0046EB90(CMeleeTraits* self, float a1, float a2, float a3, float a4)
{
    AT(float, self, 0xF4) = a1;
    AT(float, self, 0xF8) = a2;
    AT(float, self, 0xFC) = a3;
    AT(float, self, 0x100) = a4;
}

// @fn 0x0046EBC0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5)
{
    AT(float, self, 0x110) = 0.0f;
    AT(float, self, 0x114) = a1;
    AT(float, self, 0x11C) = a2;
    AT(float, self, 0x120) = a3;
    AT(float, self, 0x124) = a4;
    AT(float, self, 0x128) = a5;
}

// @fn 0x0046EC00 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void CMeleeTraits_SetRangeParams_0046EC00(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5, float a6)
{
    AT(float, self, 0x154) = a1;
    AT(float, self, 0x158) = a2;
    AT(float, self, 0x15C) = a3;
    AT(float, self, 0x160) = a4;
    AT(float, self, 0x168) = a5;
    AT(float, self, 0x164) = a6;
}

// @fn 0x0046EC40 void(ecx,s0,s1,s2)
extern "C" void CMeleeTraits_SetDelayParams_0046EC40(CMeleeTraits* self, float a1, float a2, float a3)
{
    AT(float, self, 0x170) = a1;
    AT(float, self, 0x174) = a2;
    AT(float, self, 0x16C) = a3;
}

// @fn 0x00473D00 eax(ecx)
extern "C" void* CMeleeTraits_Ctor_00473D00(CMeleeTraits* self)
{
    self->vtable = (void**)vt_CMeleeTraits_0063DD1C;
    AT(uint8_t*, self, 0x4) = vt_CCombatRepeats_0063DD14;
    AT(uint8_t, self, 0x8) = (uint8_t)0;
    AT(uint8_t, self, 0x9) = (uint8_t)0;
    AT(uint8_t, self, 0xA) = (uint8_t)0;
    AT(uint8_t, self, 0xB) = (uint8_t)0;
    AT(word_t, self, 0xC) = 0;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x178));
    float v2 = AT(float, g_0063CE70, 0);
    AT(uint8_t, self, 0x8) = (uint8_t)0;
    AT(uint8_t, self, 0x9) = (uint8_t)0;
    AT(uint8_t, self, 0xA) = (uint8_t)0;
    AT(uint8_t, self, 0xB) = (uint8_t)0;
    AT(word_t, self, 0xC) = 0;
    self->repeatScaleA = v2;
    self->repeatScaleB = v2;
    self->repeatScaleC = v2;
    self->repeatScaleD = AT(float, g_0063DDB8, 0);
    self->maxRepeatA = (uint8_t)((uint8_t)2);
    self->maxRepeatB = (uint8_t)((uint8_t)2);
    self->maxRepeatC = (uint8_t)((uint8_t)2);
    self->maxRepeatD = 3;
    CStrId_t_SetString_005FDD60(((uint8_t*)self + 0x178), (word_t)g_0063DF08);
    return self;
}

// @fn 0x00475530 eax(ecx,s0)
extern "C" void* CNavPoint_Assign_00475530(CNavPoint* self, uint8_t* a1)
{
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    self->type = (int32_t)(AT(word_t, a1, 0x14));
    self->reference = (void*)(AT(word_t, a1, 0x18));
    return self;
}

// @fn 0x004765F0 eax(s0)
extern "C" word_t CPedActIdle_GiveTo_004765F0(uint8_t* a1)
{
    return CAutoPed_StopAct_0051CD20(a1);
}

// @fn 0x00476840 void(ecx)
extern "C" void CPedActEvade_Destruct_00476840(CPedActEvade* self)
{
    AT(uint8_t*, self, 0x28) = vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// @fn 0x00476D30 eax(ecx,s0)
extern "C" word_t CPedActEvade_GiveTo_00476D30(CPedActEvade* self, uint8_t* a1)
{
    float v1 = self->m_distance;
    word_t v2 = ((word_t)self->m_targetPtr);
    return CAutoPed_StartEvade_0051D120(a1, v2, v1);
}

// @fn 0x00476D90 eax(ecx,s0)
extern "C" word_t CPedActOrbit_GiveTo_00476D90(CPedActOrbit* self, uint8_t* a1)
{
    float v1 = self->m_minRadius;
    word_t v2 = ((word_t)self->m_pTarget);
    float v3 = self->m_maxRadius;
    return CAutoPed_StartOrbit_0051D170(a1, v2, v3, v1);
}

// @fn 0x00476DE0 eax(ecx)
extern "C" void* Sub_00476DE0(void* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x3C) = 1.0f;
    return self;
}

// @fn 0x00476E20 void(ecx,s0)
extern "C" void Sub_00476E20(void* self, word_t a1)
{
    AT(word_t, self, 0x14) = 3;
    AT(word_t, self, 0x18) = a1;
    CNavPoint_SetPosition_0049CF30(self, a1);
}

// @fn 0x0047B9C0 eax(ecx,s0)
extern "C" word_t CPedActGoto_Start_0047B9C0(CPedActGoto* self, word_t a1)
{
    CNavPoint_SetPed_0049D140(((uint8_t*)self + 0x18), a1);
    CNavPoint_SetPed_0049D140(((uint8_t*)self + 0x34), a1);
    return CPedActGoto_Begin_0047A9B0(self);
}

// @fn 0x0047B9F0 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActGo_StartWithDir_0047B9F0(CPedActGo* self, word_t a1, float a2, float a3, uint8_t* a4)
{
    self->m_useComputedDir = 0;
    AT(float, self, 0x54) = AT(float, a4, 0x0);
    AT(float, self, 0x58) = AT(float, a4, 0x4);
    AT(float, self, 0x5C) = AT(float, a4, 0x8);
    AT(float, self, 0x60) = AT(float, a4, 0xC);
    AT(float, self, 0x50) = 0.0f;
    AT(float, self, 0x4C) = 0.0f;
    AT(float, self, 0x48) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    CPedActGo_StartInternal_0047B3C0(self, a1, a2, a3);
}

// @fn 0x0047BA40 void(ecx,s0,s1)
extern "C" void CPedActGo_StartAway_0047BA40(CPedActGo* self, word_t a1, float a2)
{
    self->m_useComputedDir = 1;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x58) = 0.0f;
    AT(float, self, 0x54) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x48) = 0.0f;
    AT(float, self, 0x4C) = AT(float, g_00638A9C, 0);
    AT(float, self, 0x50) = 0.0f;
    CPedActGo_StartInternal_0047B3C0(self, a1, 0.0f, a2);
}

// @fn 0x0047C2D0 void(ecx,s0,s1)
extern "C" void CPedActEvade_StartFromPoint_0047C2D0(CPedActEvade* self, uint8_t* a1, float a2)
{
    self->m_distance = a2;
    self->subAct = nullptr;
    AT(word_t, self, 0x80) = 0;
    self->m_evadeState = 2;
    AT(float, self, 0x2C) = AT(float, a1, 0x4);
    AT(float, self, 0x30) = AT(float, a1, 0x8);
    AT(float, self, 0x34) = AT(float, a1, 0xC);
    self->m_targetType = (int32_t)(AT(word_t, a1, 0x14));
    self->m_targetPtr = (void*)(AT(word_t, a1, 0x18));
    AT(word_t, CPedAct_GetPedNavigation_004742D0(self), 0x2D4) = 0;
    CPedActEvade_EnterRun_0047BA90(self);
}

// @fn 0x0047D6F0 void(ecx)
extern "C" void Sub_0047D6F0(CPedActCoverExit* self)
{
    AT(uint8_t*, self, 0x5C) = vt_CNavPoint_0063E214;
    AT(uint8_t*, self, 0x40) = vt_CNavPoint_0063E214;
    AT(uint8_t*, self, 0x24) = vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// @fn 0x0047DC10 eax(ecx,s0)
extern "C" word_t CPedActHide_GiveTo_0047DC10(CPedActHide* self, uint8_t* a1)
{
    word_t v1 = ((word_t)self->m_threatPtr);
    return CAutoPed_StartActHide_0051F1C0(a1, v1);
}

// @fn 0x0047DC20 eax(ecx,s0)
extern "C" word_t CPedActCoverSeek_GiveTo_0047DC20(CPedActCoverSeek* self, uint8_t* a1)
{
    word_t v1 = ((word_t)self->m_targetPtr);
    return CAutoPed_StartActCoverSeek2_0051F0F0(a1, v1);
}

// @fn 0x0047DC60 eax(ecx,s0)
extern "C" word_t CPedActCoverExit_GiveTo_0047DC60(CPedActCoverExit* self, uint8_t* a1)
{
    return CAutoPed_StartActCoverExit_0051F150(a1, ((uint8_t*)self + 0x40), ((uint8_t*)self + 0x40), 0);
}

// @fn 0x0047EFD0 eax(ecx)
extern "C" word_t CPedActCoverSeek_FindCover_0047EFD0(CPedActCoverSeek* self)
{
    word_t v1 = ((word_t)self->m_mode);
    return CPedActCoverSeek_FindCoverNode_0047EAA0(self, v1);
}

// @fn 0x00480910 st0()
extern "C" float Sub_00480910()
{
    return AT(float, g_0063D83C, 0);
}

// @fn 0x00480C30 void(ecx)
extern "C" void CPedActGunCoverCombat_MarkCoverNeeded_00480C30(CPedActGunCoverCombat* self)
{
    uint8_t* v1 = ((uint8_t*)self->m_pPed);
    AT(word_t, v1, 0xF7C) = (AT(word_t, v1, 0xF7C) | 128);
    AT(word_t, g_CoverNeeded_006892F8, 0) = 1;
}

// @fn 0x004813D0 eax()
extern "C" word_t Sub_004813D0()
{
    return AT(word_t, g_State6Entered_006EAE1C, 0);
}

// @fn 0x004838E0 eax(ecx,s0,s1,s2,s3)
extern "C" word_t CPedActBlindGunCombat_StartOverload8_004838E0(CPedActBlindGunCombat* self, word_t a1, word_t a2, word_t a3, float a4)
{
    AT(word_t, ((uint8_t*)self + 0x48), 0x14) = 3;
    AT(word_t, ((uint8_t*)self + 0x48), 0x18) = a3;
    CNavPoint_SetPosition_0049CF30(((uint8_t*)self + 0x48), a3);
    return CPedActBlindGunCombat_StartCommon_00482210(self, a1, a2, a4);
}

// @fn 0x00483920 eax(ecx,s0,s1,s2,s3)
extern "C" word_t CPedActBlindGunCombat_StartOverload7_00483920(CPedActBlindGunCombat* self, word_t a1, word_t a2, word_t a3, float a4)
{
    CNavPoint_SetEntity_0049D0F0(((uint8_t*)self + 0x48), a3);
    return CPedActBlindGunCombat_StartCommon_00482210(self, a1, a2, a4);
}

// @fn 0x00484060 void(ecx)
extern "C" void CPedActGunCoverCombat_ForcePeek_00484060(CPedActGunCoverCombat* self)
{
    AT(float, ((uint8_t*)self->m_pPeek), 0x80) = 0.0f;
    CPedActGunCoverCombat_TryPeek_00482A00(self);
}

// @fn 0x00484C10 st0()
extern "C" float Sub_00484C10()
{
    return AT(float, g_0063BD50, 0);
}

// @fn 0x004850F0 void()
extern "C" void CPedActMeleeCombat_ResetGroup_004850F0()
{
    AT(float, g_LeaderTimeout_006EAE54, 0) = 0.0f;
    AT(word_t, g_LeaderAttacking_006EAE44, 0) = 0;
    AT(word_t, g_TargetFleeing_006EAE48, 0) = 0;
    AT(word_t, g_GroupLeader_006EAE4C, 0) = 0;
    AT(word_t, g_GroupBacksOff_006EAE50, 0) = 0;
}

// @fn 0x00485310 void(ecx)
extern "C" void CPedActBlindMeleeCombat_Stop_00485310(CPedActBlindMeleeCombat* self)
{
    AT(word_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
    AT(word_t, CPedAct_GetPedMovement_00474300(self), 0x144) = 1;
}

// @fn 0x00486030 void(ecx)
extern "C" void CPedActMeleeCombat_RemoveFromFindSpaceList_00486030(CPedActMeleeCombat* self)
{
    PtrList_t_RemoveData_005F4450(g_FindSpacePeds_006EAE90, ((word_t)self->m_pPed));
}

// @fn 0x00486040 void(ecx)
extern "C" void CPedActMeleeCombat_RemoveFromApproachList_00486040(CPedActMeleeCombat* self)
{
    PtrList_t_RemoveData_005F4450(g_ApproachingPeds_006EAE80, ((word_t)self->m_pPed));
}

// @fn 0x00494870 void(ecx,s0,s1)
extern "C" void CCombat_t_SetRangeNear_00494870(CCombat_t* self, float a1, float a2)
{
    self->nearSpread = a2;
    self->nearDistance = a1;
}

// @fn 0x00494890 void(ecx,s0,s1)
extern "C" void CCombat_t_SetRangeMid_00494890(CCombat_t* self, float a1, float a2)
{
    self->midSpread = a2;
    self->midDistance = a1;
}
