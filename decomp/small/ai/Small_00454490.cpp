// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_ObjectiveIdle.h"
#include "mh2/classes/cAI_ObjectiveScriptedAction.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"

extern "C" {
void aAI_Coordinator_ReleaseSlotsOfController_00440070(void*, word_t);
void aAI_Coordinator_DeleteController_00440620(void*, word_t);
void AiRoutines_t_RemoveAllRoutines_007C6FA0(void*);
word_t cAI_Goal_t_GetMemberId_0045EA00(void*);
void AIEntity_t_SetPedFlag10_00420590(void*, word_t);
void AIEntity_t_SetPedFlag20_004205D0(void*, word_t);
float cAI_Goal_t_GetRadius_0045EAD0(void*);
void AIEntity_t_SetViewDistance_004207C0(void*, float);
void AIEntity_t_SetPedFlag40_00420610(void*, word_t);
void cAI_ObjectiveIdle_ResetSlot_004362B7(void*, uint8_t);
void aAI_Objective_ReleaseBusySlots_00441410(void*);
void cAI_ObjectiveBeBuddy_DestroyController_00460D00(void*);
void cAI_ObjectiveBeBuddy_CancelSpeech_00461290(void*);
uint8_t* AITaskParams_t_GetGoal_00427B90(void*);
word_t cAI_Goal_t_GetDistance_0045EAB0(void*);
void AITaskParams_t_Destroy_00428850(void*);
void DeleteAITaskParams_007AAFF0(void*);
void cAI_ObjectiveHuntEnemy_DestroyController_00463320(void*);
void aAI_Coordinator_RemoveEntity_004409A0(void*, word_t);
void aAI_Objective_SetSlotState_00441080(void*, uint8_t, word_t);
void aAI_Objective_ResetBase_007BC100(void*);
void cAI_Subpack_DestroyAllObjectives_0046A740(void*);
void aAI_EntityIDArray_FreeArray_00440D40(void*);
extern uint8_t g_AiEntities_006E5B74[];
}
// @abi 0x00440070 void(ecx,s0)
// @abi 0x00440620 void(ecx,s0)
// @abi 0x007C6FA0 void(ecx)
// @abi 0x0045EA00 eax(ecx)
// @abi 0x00420590 void(ecx,s0)
// @abi 0x004205D0 void(ecx,s0)
// @abi 0x0045EAD0 st0(ecx)
// @abi 0x004207C0 void(ecx,s0)
// @abi 0x00420610 void(ecx,s0)
// @abi 0x004362B7 void(ecx,s0:b)
// @abi 0x00441410 void(ecx)
// @abi 0x00460D00 void(ecx)
// @abi 0x00461290 void(ecx)
// @abi 0x00427B90 eax(ecx)
// @abi 0x0045EAB0 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00463320 void(ecx)
// @abi 0x004409A0 void(ecx,s0)
// @abi 0x00441080 void(ecx,s0:b,s1)
// @abi 0x007BC100 void(ecx)
// @abi 0x0046A740 void(ecx)
// @abi 0x00440D40 void(ecx)

// @fn 0x00454490 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_RemoveEnemyController_00454490(cAI_CoordinateGuard* self, uint8_t a1)
{
    word_t v1 = AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5)), 0x318);
    aAI_Coordinator_ReleaseSlotsOfController_00440070(self, v1);
    aAI_Coordinator_DeleteController_00440620(self, v1);
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x310) = 26;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x318) = 0;
    AT(word_t, (uint8_t*)((((uint8_t)a1 + ((uint8_t)a1 * 2)) << 5) + (word_t)self), 0x314) = 5;
}

// @fn 0x0045EFF0 eax(ecx)
extern "C" word_t AiRoutines_t_GetAnchorNode_0045EFF0(AiRoutines_t* self)
{
    return (word_t)self->anchorNode;
}

// @fn 0x0045F000 eax(ecx)
extern "C" word_t AiRoutines_t_GetHomeNode_0045F000(AiRoutines_t* self)
{
    return (word_t)self->homeNode;
}

// @fn 0x0045F010 void(ecx)
extern "C" void AiRoutines_t_ResetHomeAndAnchor_0045F010(AiRoutines_t* self)
{
    self->entity = nullptr;
    self->homeNode = nullptr;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x74) = 0.0f;
    AT(float, self, 0x70) = 0.0f;
    AT(float, self, 0x6C) = 0.0f;
    self->anchorNode = nullptr;
    AT(float, self, 0xC4) = 0.0f;
    AT(float, self, 0xC0) = 0.0f;
    AT(float, self, 0xBC) = 0.0f;
    AT(float, self, 0xB8) = 0.0f;
    self->hasDefaultKind13 = 0;
}

// @fn 0x0045F050 void(s0)
extern "C" void AiRoutines_t_InitRoutineDefaults_0045F050(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 7;
    AT(word_t, a1, 0x4) = 34;
    AT(word_t, a1, 0x8) = 0;
    AT(word_t, a1, 0xC) = 0;
    AT(word_t, a1, 0x10) = 0;
    AT(uint16_t, a1, 0x14) = (uint16_t)0;
    AT(uint16_t, a1, 0x16) = (uint16_t)0;
    AT(word_t, a1, 0x18) = 9;
    AT(word_t, a1, 0x1C) = 0;
    AT(word_t, a1, 0x20) = 0;
    AT(word_t, a1, 0x24) = 0;
    AT(word_t, a1, 0x28) = 0;
    AT(word_t, a1, 0x2C) = 0;
    AT(uint16_t, a1, 0x30) = (uint16_t)0;
    AT(word_t, a1, 0x34) = 0;
}

// @fn 0x0045F210 void(ecx)
extern "C" void AiRoutines_t_ResetAreaNodeLists_0045F210(AiRoutines_t* self)
{
    self->unvisitedAreaNodes = nullptr;
    self->visitedAreaNodes = nullptr;
    self->unvisitedCount = 0;
    self->visitedCount = 0;
    self->areaNodeCapacity = 0;
}

// @fn 0x0045F2E0 void(ecx,s0)
extern "C" void AiRoutines_t_AddUnvisitedAreaNode_0045F2E0(AiRoutines_t* self, word_t a1)
{
    AT(word_t, (((uint8_t*)self->unvisitedAreaNodes) + (((word_t)self->unvisitedCount) * 4)), 0x0) = a1;
    self->unvisitedCount = (int32_t)((((word_t)self->unvisitedCount) + 1));
}

// @fn 0x0045F3A0 void(ecx,s0)
extern "C" void AiRoutines_t_AddVisitedAreaNode_0045F3A0(AiRoutines_t* self, word_t a1)
{
    AT(word_t, (((uint8_t*)self->visitedAreaNodes) + (((word_t)self->visitedCount) * 4)), 0x0) = a1;
    self->visitedCount = (int32_t)((((word_t)self->visitedCount) + 1));
}

// @fn 0x0045F520 void(ecx)
extern "C" void AiRoutines_t_ResetPatrolNodeList_0045F520(AiRoutines_t* self)
{
    self->patrolNodes = nullptr;
    self->patrolCount = 0;
    self->patrolCapacity = 0;
    self->patrolCursor = 0;
}

// @fn 0x0045F650 void(ecx,s0)
extern "C" void AiRoutines_t_SwapPatrolNodeToCursor_0045F650(AiRoutines_t* self, word_t a1)
{
    uint8_t* v1 = ((uint8_t*)self->patrolNodes);
    word_t v2 = ((word_t)self->patrolCursor);
    word_t v3 = AT(word_t, (v1 + (v2 * 4)), 0x0);
    AT(word_t, (uint8_t*)((word_t)v1 + (v2 * 4)), 0x0) = AT(word_t, (v1 + (a1 * 4)), 0x0);
    AT(word_t, (((uint8_t*)self->patrolNodes) + (a1 * 4)), 0x0) = v3;
    self->patrolCursor = (int32_t)((((word_t)self->patrolCursor) + 1));
}

// @fn 0x00460720 void(ecx)
extern "C" void AiRoutines_t_Shutdown_00460720(AiRoutines_t* self)
{
    AiRoutines_t_RemoveAllRoutines_007C6FA0(self);
    self->active = 0;
}

// @fn 0x00460950 eax(ecx)
extern "C" word_t cAI_ObjectiveBeBuddy_GetRequiredMember_00460950(cAI_ObjectiveBeBuddy* self)
{
    uint8_t* v1 = ((uint8_t*)self->goal);
    return cAI_Goal_t_GetMemberId_0045EA00(v1);
}

// @fn 0x004609E0 void(s0,s1)
extern "C" void cAI_ObjectiveBeBuddy_GetMemberLimits_004609E0(uint8_t* a1, uint8_t* a2)
{
    AT(uint8_t, a1, 0x0) = 1;
    AT(uint8_t, a2, 0x0) = 1;
}

// @fn 0x00460A90 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ResetBuddyEntity_00460A90(cAI_ObjectiveBeBuddy* self)
{
    uint8_t* v1 = ((uint8_t*)self->goal);
    uint8_t* v3 = AT(uint8_t*, (g_AiEntities_006E5B74 + (cAI_Goal_t_GetMemberId_0045EA00(v1) * 4)), 0x0);
    AIEntity_t_SetPedFlag10_00420590(v3, 1);
    AIEntity_t_SetPedFlag20_004205D0(v3, 1);
    uint8_t* v6 = ((uint8_t*)self->goal);
    AIEntity_t_SetViewDistance_004207C0(v3, cAI_Goal_t_GetRadius_0045EAD0(v6));
    AIEntity_t_SetPedFlag40_00420610(v3, 0);
}

// @fn 0x00460C10 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_ResetSlot_00460C10(cAI_ObjectiveBeBuddy* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x70) = 0;
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x74) = 0;
    cAI_ObjectiveIdle_ResetSlot_004362B7(self, (uint8_t)a1);
}

// @fn 0x00460C30 void(ecx,s0:b,s1)
extern "C" void cAI_ObjectiveBeBuddy_SetSlotState_00460C30(cAI_ObjectiveBeBuddy* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x70) = a2;
}

// @fn 0x00460C40 eax(ecx,s0:b)
extern "C" word_t cAI_ObjectiveBeBuddy_GetSlotState_00460C40(cAI_ObjectiveBeBuddy* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0x70);
}

// @fn 0x00461440 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ClearEngageTimer_00461440(cAI_ObjectiveBeBuddy* self)
{
    self->engageTime = 0;
}

// @fn 0x00461B20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StopController_00461B20(cAI_ObjectiveBeBuddy* self)
{
    aAI_Objective_ReleaseBusySlots_00441410(self);
    cAI_ObjectiveBeBuddy_DestroyController_00460D00(self);
    cAI_ObjectiveBeBuddy_CancelSpeech_00461290(self);
}

// @fn 0x00462CF0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_SetGoal_00462CF0(cAI_ObjectiveHuntEnemy* self, uint8_t* a1)
{
    uint8_t* v1 = AITaskParams_t_GetGoal_00427B90(a1);
    self->goal = (void*)v1;
    self->maxMembers = (uint8_t)((uint8_t)(cAI_Goal_t_GetDistance_0045EAB0(v1)));
    self->minMembers = 1;
    AITaskParams_t_Destroy_00428850(a1);
    DeleteAITaskParams_007AAFF0(a1);
}

// @fn 0x00462ED0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_SetForceNoBoundary_00462ED0(cAI_ObjectiveHuntEnemy* self, word_t a1)
{
    self->ignoreBoundary = a1;
}

// @fn 0x00462F80 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ResetInvestigateState_00462F80(cAI_ObjectiveHuntEnemy* self)
{
    self->investigateReached = 0;
    self->investigateFound = 0;
    self->hasInvestigatedPos = 0;
    self->reinvestigateTime = 0;
    AT(float, self, 0x248) = 0.0f;
    AT(float, self, 0x244) = 0.0f;
    AT(float, self, 0x240) = 0.0f;
    AT(float, self, 0x23C) = 0.0f;
    self->forceMove = 0;
    self->investigateValue33C = 0;
    self->investigateHasHeard = 0;
}

// @fn 0x00463290 void(ecx,s0,s1,s2)
extern "C" void cAI_ObjectiveHuntEnemy_SetTransitionCriteria_00463290(cAI_ObjectiveHuntEnemy* self, word_t a1, word_t a2, word_t a3)
{
    AT(word_t, ((uint8_t*)self + (((a2 + (a1 * 8)) + a1) * 4)), 0xE0) = a3;
}

// @fn 0x00463310 void(ecx,s0:b,s1)
extern "C" void cAI_ObjectiveHuntEnemy_SetSlotState_00463310(cAI_ObjectiveHuntEnemy* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x70) = a2;
}

// @fn 0x00463DD0 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_ClearNoMemberTimer_00463DD0(cAI_ObjectiveHuntEnemy* self)
{
    self->noMemberTime = 0;
}

// @fn 0x00464480 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self)
{
    aAI_Objective_ReleaseBusySlots_00441410(self);
    cAI_ObjectiveHuntEnemy_DestroyController_00463320(self);
}

// @fn 0x00466860 void(s0)
extern "C" void cAI_ObjectiveIdle_EvaluateStatus_00466860(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 9;
}

// @fn 0x00466880 void(s0,s1)
extern "C" void cAI_ObjectiveIdle_GetMemberLimits_00466880(uint8_t* a1, uint8_t* a2)
{
    AT(uint8_t, a1, 0x0) = 0;
    AT(uint8_t, a2, 0x0) = 0;
}

// @fn 0x00466A40 void(ecx,s0)
extern "C" void cAI_ObjectiveIdle_RemoveMemberFromController_00466A40(cAI_ObjectiveIdle* self, word_t a1)
{
    aAI_Coordinator_RemoveEntity_004409A0(((uint8_t*)self->coordinator), AT(word_t, (((uint8_t*)self->ids) + ((uint8_t)a1 * 4)), 0x0));
    aAI_Objective_SetSlotState_00441080(self, (uint8_t)a1, 1);
}

// @fn 0x00466F30 void(ecx)
extern "C" void cAI_ObjectiveScriptedAction_ResetFields_00466F30(cAI_ObjectiveScriptedAction* self)
{
    aAI_Objective_ResetBase_007BC100(self);
    self->targetId = 0;
    self->node = nullptr;
    AT(float, self, 0xCC) = 0.0f;
    AT(float, self, 0xC8) = 0.0f;
    AT(float, self, 0xC4) = 0.0f;
    AT(float, self, 0xC0) = 0.0f;
    self->hasPosition = 0;
    self->radius = 0.0f;
    AT(word_t, self, 0xD4) = 0;
    AT(float, self, 0xE0) = 0.0f;
    AT(word_t, self, 0xD8) = 0;
    AT(word_t, self, 0xE4) = 1;
    AT(float, self, 0xF4) = 0.0f;
    AT(float, self, 0xF0) = 0.0f;
    AT(float, self, 0xEC) = 0.0f;
    AT(float, self, 0xE8) = 0.0f;
    self->hasPosition2 = 0;
    AT(word_t, self, 0xFC) = 0;
    AT(word_t, self, 0x100) = 3;
}

// @fn 0x00466FC0 void(ecx,s0)
extern "C" void cAI_ObjectiveScriptedAction_ResetSlot_00466FC0(cAI_ObjectiveScriptedAction* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x70) = 0;
    cAI_ObjectiveIdle_ResetSlot_004362B7(self, (uint8_t)a1);
}

// @fn 0x004680A0 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearMemberSubpack_004680A0(cAI_Pack* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x18) = 33;
}

// @fn 0x004680B0 void(ecx,s0:b,s1)
extern "C" void cAI_Pack_SetMemberSubpack_004680B0(cAI_Pack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x18) = a2;
}

// @fn 0x004680C0 eax(ecx,s0:b)
extern "C" word_t cAI_Pack_GetMemberSubpack_004680C0(cAI_Pack* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x18);
}

// @fn 0x00468100 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearSubpackSlot_00468100(cAI_Pack* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0xD8) = 33;
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 8)), 0xDC) = 0;
}

// @fn 0x00468A30 eax(ecx)
extern "C" word_t cAI_Subpack_GetMemberCount_00468A30(cAI_Subpack* self)
{
    return self->count;
}

// @fn 0x00468A80 eax(ecx)
extern "C" word_t cAI_Subpack_GetIdleValueC_00468A80(cAI_Subpack* self)
{
    return AT(word_t, self, 0x56C);
}

// @fn 0x00468A90 eax(ecx)
extern "C" word_t cAI_Subpack_GetIdleValueB_00468A90(cAI_Subpack* self)
{
    return AT(word_t, self, 0x568);
}

// @fn 0x00468AA0 eax(ecx)
extern "C" word_t cAI_Subpack_GetIdleValueA_00468AA0(cAI_Subpack* self)
{
    return AT(word_t, self, 0x564);
}

// @fn 0x00468F50 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearMemberSlot_00468F50(cAI_Subpack* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x6C) = 1;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x70) = 18;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x74) = 0;
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 15) * 8)), 0x0) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x7C) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x80) = 0;
}

// @fn 0x00468F90 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberState_00468F90(cAI_Subpack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x6C) = a2;
}

// @fn 0x00468FC0 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberObjectiveType_00468FC0(cAI_Subpack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x70) = a2;
}

// @fn 0x00468FE0 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberObjectiveSlot_00468FE0(cAI_Subpack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x74) = a2;
}

// @fn 0x00469000 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearMemberObjectiveSlot_00469000(cAI_Subpack* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x74) = 0;
}

// @fn 0x00469020 eax(ecx,s0:b)
extern "C" word_t cAI_Subpack_GetMemberObjectiveSlot_00469020(cAI_Subpack* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x74);
}

// @fn 0x00469030 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberNeedsReassign_00469030(cAI_Subpack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + 5) + (((uint8_t)a1 + 5) * 2)) * 8)), 0x0) = a2;
}

// @fn 0x00469050 eax(ecx,s0:b)
extern "C" word_t cAI_Subpack_GetMemberNeedsReassign_00469050(cAI_Subpack* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + 5) + (((uint8_t)a1 + 5) * 2)) * 8)), 0x0);
}

// @fn 0x00469070 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberDisabledFlag_00469070(cAI_Subpack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x7C) = a2;
}

// @fn 0x00469090 eax(ecx,s0:b)
extern "C" word_t cAI_Subpack_GetMemberDisabledFlag_00469090(cAI_Subpack* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x7C);
}

// @fn 0x004690A0 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberBusyFlag_004690A0(cAI_Subpack* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x80) = a2;
}

// @fn 0x004690C0 eax(ecx,s0:b)
extern "C" word_t cAI_Subpack_GetMemberBusyFlag_004690C0(cAI_Subpack* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)), 0x80);
}

// @fn 0x00469180 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearObjectiveEvaluation_00469180(cAI_Subpack* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x204) = 0;
    AT(uint8_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 4)) + 65) * 8)), 0x0) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x209) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x20A) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x20B) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x20C) = (uint8_t)0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x210) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x1FC) = 9;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 8)), 0x200) = 9;
}

// @fn 0x0046A800 void(ecx)
extern "C" void cAI_Subpack_Shutdown_0046A800(cAI_Subpack* self)
{
    cAI_Subpack_DestroyAllObjectives_0046A740(self);
    self->active = 0;
    aAI_EntityIDArray_FreeArray_00440D40(self);
}

// @fn 0x0046AC40 void(ecx)
extern "C" void AiHearing_t_ClearHeardSound_0046AC40(AiHearing_t* self)
{
    self->heardLevel = 9;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
}

// @fn 0x0046ACF0 void(ecx)
extern "C" void AiHearing_t_ResetAlertReaction_0046ACF0(AiHearing_t* self)
{
    self->reactionEnabled = 0;
    self->reactionMinLevel = 9;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    self->reactionTriggered = 0;
}

// @fn 0x0046B090 void(ecx)
extern "C" void AiHearing_t_ClearPendingEntity_0046B090(AiHearing_t* self)
{
    self->pendingEntityFrame = 0;
    self->pendingEntityLevel = 0;
    self->pendingEntityId = 0;
}

// @fn 0x0046B0F0 void(ecx)
extern "C" void AiHearing_t_ClearPendingSound_0046B0F0(AiHearing_t* self)
{
    self->pendingSoundFrame = 0;
    self->pendingSoundLevel = 9;
    self->pendingSoundNode = nullptr;
    AT(float, self, 0x70) = 0.0f;
    AT(float, self, 0x6C) = 0.0f;
    AT(float, self, 0x68) = 0.0f;
    AT(float, self, 0x64) = 0.0f;
    self->pendingSoundAreaId = 0;
    AT(word_t, self, 0x78) = 0;
    self->pendingSoundSourceId = 0;
}

// @fn 0x0046B290 void(ecx)
extern "C" void AiHearing_t_ClearPendingReaction_0046B290(AiHearing_t* self)
{
    self->pendingReactionFrame = 0;
    self->pendingReactionLevel = 9;
    AT(float, self, 0x94) = 0.0f;
    AT(float, self, 0x90) = 0.0f;
    AT(float, self, 0x8C) = 0.0f;
    AT(float, self, 0x88) = 0.0f;
}

// @fn 0x0046B9F0 void(ecx)
extern "C" void AiKnownTarget_t_ClearActive_0046B9F0(AiKnownTarget_t* self)
{
    self->active = 0;
}

// @fn 0x0046BA70 void(ecx)
extern "C" void AiKnownTarget_t_RequestClearEvidence_0046BA70(AiKnownTarget_t* self)
{
    self->clearRequested = 1;
}
