// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CLeader.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"

extern "C" {
void cAI_ObjectiveBeBuddy_ResetBuddyEntity_00460A90(void*);
void cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(void*);
void AiKnownTarget_t_ClearAreaAcknowledge_0046BD60(void*);
void AiKnownTarget_t_ClearSharedState_0046BC20(void*);
void AiVision_t_ClearRecordPosition_0046D6D0(void*, uint8_t);
void AiVision_t_ResetFields_0046D5C0(void*);
void AiVision_t_ClearAllRecords_0046E130(void*);
void AiVision_t_CacheEyeData_0046D720(void*);
void CMeleeTraits_InitNothing_0046FCD0(word_t);
void CStrId_t_SetString_005FDD60(void*, word_t);
void CMeleeTraits_SetStanceWeights_0046EB90(void*, float, float, float, float);
void CCombat_t_UpdateLineOfFire_0041E223(void*);
void CNavLine_SetPoints_0049D4B0(void*, word_t, word_t);
word_t CNavigation_IsNodeInPath_00476DB0(void*, word_t);
void CNavPoint_SetPosition_0049CF30(void*, void*);
void PtrList_t_Clear_00605A80(void*);
void CFormationController_Destructor_CFormationController_00497E00(void*);
word_t CAmmoWeapon_GetClipSize_006038D0(void*);
void CHunter_CHunter_00522870(void*, word_t);
void CPedTypeData_Ctor_004F5840(void*, word_t);
void String_t_String_t_005FDA60(void*);
float RandomFloatInRange_0057DC70(float, float);
void PedCondition_t_StartTimedState_00473FD0(void*);
void CPedMotion_SetArriveRadius_00499D60(void*, float);
word_t CPedActController_GetMeleeCombatAct_00474A30(void*);
word_t CPedActController_GetGunCoverCombatAct_00474A70(void*);
word_t ReturnZero_004E08D0();
void CAutoPed_StopAct_0051CD20(void*);
void CPed_SetPedFlag_004F95C0(void*, word_t, word_t);
extern uint8_t g_00639820[];
extern uint8_t g_0063BC60[];
extern uint8_t g_0063BC68[];
extern uint8_t g_0063BD68[];
extern uint8_t vt_CGunPerception_0063BDC8[];
extern uint8_t vt_CItemPerception_0063BDD0[];
extern uint8_t g_0063BEE8[];
extern uint8_t g_0063BEEC[];
extern uint8_t g_0063D184[];
extern uint8_t g_0063D188[];
extern uint8_t g_0063D884[];
extern uint8_t g_0063DE60[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CNavLine_0065935C[];
extern uint8_t vt_CSquad_00659484[];
extern uint8_t vt_CMeleeCombatPerception_006594EC[];
extern uint8_t vt_CLeader_0065BCF4[];
extern uint8_t vt_CHunterTypeData_0065E75C[];
extern uint8_t g_MeleeTraits_006E7B80[];
extern uint8_t g_006E7CAC[];
extern uint8_t g_006E7CB0[];
extern uint8_t g_006E7CF8[];
extern uint8_t g_AttackSlotPeds_006EAEB4[];
extern uint8_t g_006EAEB8[];
extern uint8_t g_AttackSlotTimes_006EAEBC[];
extern uint8_t g_006EAEC0[];
extern uint8_t g_VisionTargetShape_006EB020[];
extern uint8_t g_VisionTargetSphere_006EB028[];
}
// @abi 0x00460A90 eax(ecx)
// @abi 0x00461370 void(ecx)
// @abi 0x0046BD60 void(ecx)
// @abi 0x0046BC20 void(ecx)
// @abi 0x0046D6D0 void(ecx,s0:b)
// @abi 0x0046D5C0 void(ecx)
// @abi 0x0046E130 void(ecx)
// @abi 0x0046D720 void(ecx)
// @abi 0x0046FCD0 eax(s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x0046EB90 void(ecx,s0,s1,s2,s3)
// @abi 0x0041E223 eax(ecx)
// @abi 0x0049D4B0 void(ecx,s0,s1)
// @abi 0x00476DB0 eax(ecx,s0)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00497E00 void(ecx)
// @abi 0x006038D0 eax(ecx)
// @abi 0x00522870 eax(ecx,s0)
// @abi 0x004F5840 eax(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00473FD0 void(ecx)
// @abi 0x00499D60 void(ecx,s0)
// @abi 0x00474A30 eax(ecx)
// @abi 0x00474A70 eax(ecx)
// @abi 0x004E08D0 eax()
// @abi 0x0051CD20 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)

// @fn 0x00461970 void(ecx,s0:b)
extern "C" void cAI_ObjectiveBeBuddy_OnMemberAdded_00461970(cAI_ObjectiveBeBuddy* self, uint8_t a1)
{
    self->buddySlot = (uint8_t)((uint8_t)((uint8_t)a1));
    cAI_ObjectiveBeBuddy_ResetBuddyEntity_00460A90(self);
    cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(self);
}

// @fn 0x0046BD80 void(ecx)
extern "C" void AiKnownTarget_t_ClearAreaSpeech_0046BD80(AiKnownTarget_t* self)
{
    AT(word_t, self, 0xF4) = 0;
    self->speechHandle = 0;
    self->speechExpiry = 0;
    AiKnownTarget_t_ClearAreaAcknowledge_0046BD60(self);
}

// @fn 0x0046C240 void(ecx)
extern "C" void AiKnownTarget_t_ClearShareState_0046C240(AiKnownTarget_t* self)
{
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    AiKnownTarget_t_ClearSharedState_0046BC20(self);
}

// @fn 0x0046DB00 void(ecx,s0:b)
extern "C" void AiVision_t_ClearRecord_0046DB00(AiVision_t* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x20) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x24) = 9;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 5) + (word_t)self), 0x2C) = 0;
    AiVision_t_ClearRecordPosition_0046D6D0(self, (uint8_t)a1);
}

// @fn 0x0046E160 void(ecx,s0)
extern "C" void AiVision_t_Init_0046E160(AiVision_t* self, word_t a1)
{
    AiVision_t_ResetFields_0046D5C0(self);
    AiVision_t_ClearAllRecords_0046E130(self);
    self->entity = (void*)(a1);
    AiVision_t_CacheEyeData_0046D720(self);
    self->active = 1;
}

// @fn 0x00472D40 void(s0)
extern "C" void CMeleeTraits_InitTauntOnly_00472D40(word_t a1)
{
    CMeleeTraits_InitNothing_0046FCD0(a1);
    CStrId_t_SetString_005FDD60((g_006E7CF8 + ((a1 + (a1 * 2)) << 7)), (word_t)g_0063DE60);
    float v3 = AT(float, g_0063BC68, 0);
    AT(float, (g_006E7CAC + ((a1 + (a1 * 2)) << 7)), 0x0) = v3;
    AT(float, (g_006E7CB0 + ((a1 + (a1 * 2)) << 7)), 0x0) = v3;
    CMeleeTraits_SetStanceWeights_0046EB90((g_MeleeTraits_006E7B80 + ((a1 + (a1 * 2)) << 7)), v3, 0.0f, 0.0f, 0.0f);
}

// @fn 0x004948B0 void(ecx,s0,s1)
extern "C" void CCombat_t_SetRangeFar_004948B0(CCombat_t* self, float a1, float a2)
{
    self->farSpread = a2;
    self->farDistance = a1;
}

// @fn 0x00494AF0 eax(ecx)
extern "C" word_t CCombat_t_IsAttackDecisionActive_00494AF0(CCombat_t* self)
{
    return (word_t)self->decisionActive;
}

// @fn 0x00494B00 void(ecx)
extern "C" void CCombat_t_ClearActions_00494B00(CCombat_t* self)
{
    self->fireDuration = 0.0f;
    self->fireOrQuickAttack = 0;
    self->hardDuration = 0.0f;
    self->hardAttack = 0;
    AT(float, self, 0xDC) = 0.0f;
    AT(word_t, self, 0xB4) = 0;
    AT(float, self, 0xE0) = 0.0f;
    AT(word_t, self, 0xB8) = 0;
    self->burstDelay = 0.0f;
}

// @fn 0x00494B50 void()
extern "C" void ResetAttackSlots_00494B50()
{
    AT(float, g_AttackSlotTimes_006EAEBC, 0) = 0.0f;
    AT(word_t, g_AttackSlotPeds_006EAEB4, 0) = 0;
    AT(float, g_006EAEC0, 0) = 0.0f;
    AT(word_t, g_006EAEB8, 0) = 0;
}

// @fn 0x00494FE0 eax(ecx)
extern "C" word_t CCombat_t_ClearField1D0_00494FE0(CCombat_t* self)
{
    AT(word_t, self, 0x1D0) = 0;
    return 0;
}

// @fn 0x00496050 eax(ecx)
extern "C" word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self)
{
    return (uint8_t)(((uint8_t)(AT(word_t, AT(uint8_t*, ((uint8_t*)self->ped), 0xF54), 0x1C)) & 2)) == 2;
}

// @fn 0x00496AF0 eax(ecx)
extern "C" word_t Sub_00496AF0(CCombat_t* self)
{
    CCombat_t_UpdateLineOfFire_0041E223(self);
    return AT(word_t, self, 0x1F8);
}

// @fn 0x00499C70 void(ecx)
extern "C" void CPedMotion_Stop_00499C70(CPedMotion* self)
{
    self->wantedSpeed = 0.0f;
    self->m_speed_34 = 0.0f;
}

// @fn 0x00499EE0 eax(ecx,s0,s1)
extern "C" void* CNavLine_CNavLine_00499EE0(CNavLine* self, word_t a1, word_t a2)
{
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    self->vtable = (void**)vt_CNavLine_0065935C;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    CNavLine_SetPoints_0049D4B0(self, a1, a2);
    return self;
}

// @fn 0x0049AA90 eax(ecx,s0)
extern "C" void* CMobileNavPoint_operatorAssign_0049AA90(CMobileNavPoint* self, uint8_t* a1)
{
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    self->type = (int32_t)(AT(word_t, a1, 0x14));
    self->reference = (void*)(AT(word_t, a1, 0x18));
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    self->velocityW = AT(float, a1, 0x28);
    return self;
}

// @fn 0x0049AF20 eax(ecx)
extern "C" void* CNavLine_CNavLineDefault_0049AF20(CNavLine* self)
{
    self->vtable = (void**)vt_CNavLine_0065935C;
    self->start = nullptr;
    self->end = nullptr;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    self->blocked = 0;
    float v1 = AT(float, g_0063BC60, 0);
    self->blockedByPed = 0;
    self->length = v1;
    return self;
}

// @fn 0x0049AFF0 eax(ecx,s0)
extern "C" word_t CNavigation_IsNodeInPath_0049AFF0(CNavigation* self, word_t a1)
{
    return CNavigation_IsNodeInPath_00476DB0(((uint8_t*)self + 0x2B0), a1);
}

// @fn 0x0049C2C0 eax()
extern "C" word_t CNavigation_GetNodeFlags_0049C2C0()
{
    return 3;
}

// @fn 0x0049CF00 void(ecx,s0)
extern "C" void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, uint8_t* a1)
{
    self->reference = (void*)(AT(word_t, a1, 0x18));
    self->type = (int32_t)(AT(word_t, a1, 0x14));
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
}

// @fn 0x0049D0D0 void(ecx,s0)
extern "C" void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, uint8_t* a1)
{
    self->reference = (void*)a1;
    self->type = 5;
    CNavPoint_SetPosition_0049CF30(self, (a1 + 0x4));
}

// @fn 0x0049D0F0 void(ecx,s0)
extern "C" void CNavPoint_SetEntity_0049D0F0(CNavPoint* self, uint8_t* a1)
{
    uint8_t* v2 = AT(uint8_t*, AT(uint8_t*, a1, 0xB8), 0x0);
    self->type = 1;
    self->reference = (void*)a1;
    CNavPoint_SetPosition_0049CF30(self, (v2 + 0x70));
}

// @fn 0x0049D140 void(ecx,s0)
extern "C" void CNavPoint_SetPed_0049D140(CNavPoint* self, uint8_t* a1)
{
    uint8_t* v2 = AT(uint8_t*, AT(uint8_t*, a1, 0xB8), 0x0);
    self->type = 0;
    self->reference = (void*)a1;
    CNavPoint_SetPosition_0049CF30(self, (v2 + 0x70));
}

// @fn 0x0049D7D0 eax(ecx)
extern "C" word_t CNavTactics_GetMotion_0049D7D0(CNavTactics* self)
{
    return AT(word_t, ((uint8_t*)self->ped), 0xF48);
}

// @fn 0x004A0900 eax(ecx)
extern "C" void* CNavNodeFinder_t_CNavNodeFinder_004A0900(CNavNodeFinder_t* self)
{
    float v1 = AT(float, g_00639820, 0);
    AT(float, self, 0x0) = v1;
    AT(float, self, 0x4) = v1;
    AT(float, self, 0x8) = v1;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(uint8_t*, self, 0x10) = vt_CNavPoint_0063E214;
    AT(float, self, 0x18) = 0.0f;
    AT(word_t, self, 0x24) = 6;
    AT(float, self, 0x1C) = 0.0f;
    AT(word_t, self, 0x28) = 0;
    float v2 = AT(float, g_0063BC60, 0);
    self->currentNode = nullptr;
    self->bestDistance = v2;
    AT(word_t, self, 0x30) = 0;
    self->numNodes = 0;
    return self;
}

// @fn 0x004A0E90 void(ecx,s0,s1,s2)
extern "C" void CSquadController_SetFormationTargets_004A0E90(CSquadController* self, uint8_t* a1, uint8_t* a2, uint8_t* a3)
{
    AT(float, self, 0x8) = AT(float, a1, 0x4);
    AT(float, self, 0xC) = AT(float, a1, 0x8);
    AT(float, self, 0x10) = AT(float, a1, 0xC);
    AT(word_t, self, 0x18) = AT(word_t, a1, 0x14);
    AT(word_t, self, 0x1C) = AT(word_t, a1, 0x18);
    AT(float, self, 0x24) = AT(float, a2, 0x4);
    AT(float, self, 0x28) = AT(float, a2, 0x8);
    AT(float, self, 0x2C) = AT(float, a2, 0xC);
    AT(word_t, self, 0x34) = AT(word_t, a2, 0x14);
    AT(word_t, self, 0x38) = AT(word_t, a2, 0x18);
    AT(float, self, 0x40) = AT(float, a3, 0x4);
    AT(float, self, 0x44) = AT(float, a3, 0x8);
    AT(float, self, 0x48) = AT(float, a3, 0xC);
    AT(word_t, self, 0x50) = AT(word_t, a3, 0x14);
    AT(word_t, self, 0x54) = AT(word_t, a3, 0x18);
}

// @fn 0x004A1450 void(ecx)
extern "C" void CSquad_Destructor_CSquad_004A1450(CSquad* self)
{
    self->vtable = (void**)vt_CSquad_00659484;
    self->dirty = 0;
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x424));
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x434));
    AT(uint8_t*, self, 0x444) = vt_CNavPoint_0063E214;
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x434));
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x424));
    CFormationController_Destructor_CFormationController_00497E00(((uint8_t*)self + 0x18));
}

// @fn 0x004A6330 void(ecx)
extern "C" void CGunPerception_Clear_004A6330(CGunPerception* self)
{
    self->weaponFlags = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    self->gun = nullptr;
}

// @fn 0x004A6350 void(ecx,s0)
extern "C" void CGunPerception_SetGun_004A6350(CGunPerception* self, word_t a1)
{
    word_t v2 = AT(word_t, self, 0xC);
    AT(word_t, self, 0x8) = ((word_t)self->weaponFlags);
    self->weaponFlags = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = v2;
    self->gun = (void*)(a1);
}

// @fn 0x004A6380 eax(ecx)
extern "C" word_t CGunPerception_GetClipSize_004A6380(CGunPerception* self)
{
    uint8_t* v2 = AT(uint8_t*, ((uint8_t*)self->gun), 0x204);
    return CAmmoWeapon_GetClipSize_006038D0(v2);
}

// @fn 0x004A6950 void(ecx)
extern "C" void CItemPerception_Clear_004A6950(CItemPerception* self)
{
    self->flags = 0;
    self->previousFlags = 0;
    self->item = nullptr;
    self->itemKind = 0;
    self->previousItemKind = 0;
}

// @fn 0x004A6990 eax(ecx)
extern "C" word_t CItemPerception_IsType32_004A6990(CItemPerception* self)
{
    return ((word_t)self->itemKind) == 50;
}

// @fn 0x004A69A0 eax(ecx)
extern "C" word_t CItemPerception_IsType10_004A69A0(CItemPerception* self)
{
    return ((word_t)self->itemKind) == 16;
}

// @fn 0x004A69B0 eax(ecx)
extern "C" word_t CItemPerception_IsType82_004A69B0(CItemPerception* self)
{
    return ((word_t)self->itemKind) == 130;
}

// @fn 0x004A6E30 void(ecx)
extern "C" void CRelativePerception_t_Clear_004A6E30(CRelativePerception_t* self)
{
    self->flags = 0;
    self->flags2 = 0;
    self->ped = nullptr;
    self->target = nullptr;
}

// @fn 0x004A75F0 void(ecx)
extern "C" void CPedPerception_t_Destructor_CPedPerception_004A75F0(CPedPerception_t* self)
{
    AT(uint8_t*, self, 0x4C) = vt_CMeleeCombatPerception_006594EC;
    AT(uint8_t*, self, 0x18) = vt_CItemPerception_0063BDD0;
    AT(uint8_t*, self, 0x30) = vt_CGunPerception_0063BDC8;
}

// @fn 0x004A7610 void(ecx)
extern "C" void CPedPerception_t_Clear_004A7610(CPedPerception_t* self)
{
    self->previousBodyFlags = 0;
    self->stateFlags = 0;
    self->attackFlags = 0;
    self->previousAttackFlags = 0;
    self->ped = nullptr;
    self->bodyFlags = 0;
}

// @fn 0x004A76F0 eax(ecx)
extern "C" word_t CPedPerception_t_GetTargetPerception_004A76F0(CPedPerception_t* self)
{
    return AT(word_t, AT(uint8_t*, self, 0x114), 0xF54);
}

// @fn 0x004A8920 void(s0)
extern "C" void SetPlayerVisionSphere_004A8920(word_t a1)
{
    AT(word_t, g_VisionTargetSphere_006EB028, 0) = a1;
}

// @fn 0x004A8930 void(s0)
extern "C" void SetPlayerVisionShape_004A8930(word_t a1)
{
    AT(word_t, g_VisionTargetShape_006EB020, 0) = a1;
}

// @fn 0x004E1110 eax(ecx,s0)
extern "C" void* CLeader_Constructor_004E1110(CLeader* self, word_t a1)
{
    CHunter_CHunter_00522870(self, a1);
    self->vtable = (void**)vt_CLeader_0065BCF4;
    AT(word_t, self, 0x104C) = 0;
    AT(word_t, self, 0x1050) = 0;
    AT(word_t, self, 0x1054) = 0;
    AT(word_t, self, 0x1058) = 0;
    return self;
}

// @fn 0x004E1270 eax(ecx)
extern "C" word_t Sub_004E1270(CHunter* self)
{
    return (word_t)self->senses;
}

// @fn 0x004F5990 eax(ecx,s0)
extern "C" void* CHunterTypeData_Ctor_004F5990(CHunterTypeData* self, word_t a1)
{
    CPedTypeData_Ctor_004F5840(self, a1);
    self->vtable = (void**)vt_CHunterTypeData_0065E75C;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x13F8));
    self->swingPause = 0.0f;
    float v3 = AT(float, g_0063BEE8, 0);
    AT(uint8_t, self, 0x1418) = 0;
    self->hitAccuracy = v3;
    self->blockAccuracy = AT(float, g_0063D184, 0);
    float v5 = AT(float, g_0063BD68, 0);
    self->grappleMeTime = v5;
    self->grappleYouTime = v5;
    float v6 = AT(float, g_0063D188, 0);
    self->hideHealth = RandomFloatInRange_0057DC70(v3, v6);
    return self;
}

// @fn 0x0051C5E0 void(ecx,s0)
extern "C" void Sub_0051C5E0(CAutoPed* self, uint8_t* a1)
{
    AT(float, self, 0xFE8) = AT(float, a1, 0x0);
    AT(float, self, 0xFEC) = AT(float, a1, 0x4);
    AT(float, self, 0xFF0) = AT(float, a1, 0x8);
    AT(float, self, 0xFF4) = AT(float, a1, 0xC);
}

// @fn 0x0051D200 void(ecx)
extern "C" void Sub_0051D200(CAutoPed* self)
{
    PedCondition_t_StartTimedState_00473FD0(((uint8_t*)self->aiTimers));
}

// @fn 0x0051D210 void(ecx,s0)
extern "C" void Sub_0051D210(CAutoPed* self, float a1)
{
    CPedMotion_SetArriveRadius_00499D60(((uint8_t*)self->motion), a1);
}

// @fn 0x0051D230 eax(ecx)
extern "C" word_t Sub_0051D230(CAutoPed* self)
{
    return AT(word_t, ((uint8_t*)self->navigation), 0x2D4);
}

// @fn 0x0051D280 eax(ecx)
extern "C" word_t Sub_0051D280(CAutoPed* self)
{
    return AT(word_t, ((uint8_t*)self->aiTimers), 0x38);
}

// @fn 0x0051D2F0 eax(ecx)
extern "C" word_t Sub_0051D2F0(CAutoPed* self)
{
    return (word_t)((int32_t)((((word_t)self->autoPedFlags) << 24)) >> 31);
}

// @fn 0x0051D3F0 eax(ecx)
extern "C" word_t CAutoPed_GetMeleeCombatAct_0051D3F0(CAutoPed* self)
{
    uint8_t* v1 = ((uint8_t*)self->actController);
    return CPedActController_GetMeleeCombatAct_00474A30(v1);
}

// @fn 0x0051D410 eax(ecx)
extern "C" word_t CAutoPed_GetActGunCoverCombat_0051D410(CAutoPed* self)
{
    uint8_t* v1 = ((uint8_t*)self->actController);
    return CPedActController_GetGunCoverCombatAct_00474A70(v1);
}

// @fn 0x0051D430 eax(ecx)
extern "C" word_t Sub_0051D430(CAutoPed* self)
{
    return ReturnZero_004E08D0();
}

// @fn 0x0051D450 void(ecx)
extern "C" void CAutoPed_SetMotionTurnLimit075_0051D450(CAutoPed* self)
{
    AT(float, ((uint8_t*)self->motion), 0x28) = AT(float, g_0063BEEC, 0);
}

// @fn 0x0051D460 void(ecx)
extern "C" void CAutoPed_SetMotionTurnLimit050_0051D460(CAutoPed* self)
{
    AT(float, ((uint8_t*)self->motion), 0x28) = AT(float, g_0063D884, 0);
}

// @fn 0x0051D470 void(ecx)
extern "C" void CAutoPed_ClearMotionTurnLimit_0051D470(CAutoPed* self)
{
    AT(float, ((uint8_t*)self->motion), 0x28) = 0.0f;
}

// @fn 0x0051D480 eax(ecx)
extern "C" word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self)
{
    return AT(word_t, ((uint8_t*)self->navigation), 0x30);
}

// @fn 0x0051D4B0 void(ecx)
extern "C" void CAutoPed_StopNavigation_0051D4B0(CAutoPed* self)
{
    AT(word_t, ((uint8_t*)self->navigation), 0x438) = 1;
    AT(word_t, ((uint8_t*)self->navigation), 0x42C) = 0;
    self->autoPedFlags = (uint32_t)((((word_t)self->autoPedFlags) & -2));
    CAutoPed_StopAct_0051CD20(self);
    CPed_SetPedFlag_004F95C0(self, 0x4000, 0);
}

// @fn 0x0051D500 void(ecx)
extern "C" void CAutoPed_ClearMoveRequest_0051D500(CAutoPed* self)
{
    self->autoPedFlags = (uint32_t)((((word_t)self->autoPedFlags) & -3));
    self->moveX = 0.0f;
    self->moveY = 0.0f;
    self->turnAnimSpeed = 0.0f;
    AT(float, self, 0x4BC) = 0.0f;
}

// @fn 0x0051D530 void(ecx)
extern "C" void CAutoPed_SetNavTacticsFlag2FC_0051D530(CAutoPed* self)
{
    AT(word_t, ((uint8_t*)self->navigation), 0x2FC) = 1;
}

// @fn 0x0051D550 void(ecx)
extern "C" void CAutoPed_ClearNavTacticsFlag2FC_0051D550(CAutoPed* self)
{
    AT(word_t, ((uint8_t*)self->navigation), 0x2FC) = 0;
}
