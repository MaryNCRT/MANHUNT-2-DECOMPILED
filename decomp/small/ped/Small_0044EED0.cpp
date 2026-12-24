// Small straight-line functions of the ped code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CHeadDriver.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedPushback_t.h"
#include "mh2/classes/PedCondition_t.h"

extern "C" {
void CPed_SetPedFlag_004F95C0(void*, word_t, word_t);
void CColData_UpdateFromMatrix_004D1FE0(void*);
void CColData_SavePreviousPosition_004D2FB0(void*);
word_t CColData_OverlapsWorld_007D8DD0(void*, uint8_t);
void CColData_SetMatrix_004D0DF0(void*, word_t);
word_t CColData_OverlapsAnything_004CC1E0(void*, word_t, uint8_t);
void CPedPushback_t_Start_00513F50(void*, word_t, float, float);
word_t cDMAudio_PlayOneShot_004C5400(word_t, word_t, float);
void PlayClimbMeshSound_005143E0(void*);
void CPedBodyAnim_t_SetBodyState_0048C950(void*, word_t, word_t);
uint8_t CPed_IsTransitionShapeBlocked_004F91C0(void*, word_t);
void CPed_StopTorsoAction_004FE010(void*, word_t);
word_t CPedBodyAnim_t_ChangeState_0048E970(void*, word_t);
void CPedTorsoAnim_t_StartWallTap_007CE9F0(void*, word_t, word_t);
void CPedTorsoAnim_t_AdvanceState_004930C0(void*, word_t);
extern uint8_t g_0063BC68[];
extern uint8_t g_0063BD68[];
extern uint8_t g_0063CE70[];
extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t g_0065F134[];
extern uint8_t g_CrawlingAllowed_007587ED[];
}
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004D1FE0 eax(ecx)
// @abi 0x004D2FB0 void(ecx)
// @abi 0x007D8DD0 eax(ecx,s0:b)
// @abi 0x004D0DF0 void(ecx,s0)
// @abi 0x004CC1E0 eax(ecx,s0,s1:b)
// @abi 0x00513F50 eax(ecx,s0,s1,s2)
// @abi 0x004C5400 eax(s0,s1,s2)
// @abi 0x005143E0 void(s0)
// @abi 0x0048C950 void(ecx,s0,s1)
// @abi 0x004F91C0 al(ecx,s0)
// @abi 0x004FE010 void(ecx,s0)
// @abi 0x0048E970 eax(ecx,s0)
// @abi 0x007CE9F0 eax(ecx,s0,s1)
// @abi 0x004930C0 eax(ecx,s0)

// @fn 0x0044EED0 void(ecx,s0)
extern "C" void CPed_SetVector0FD8_0044EED0(CPed* self, uint8_t* a1)
{
    AT(float, self, 0xFD8) = AT(float, a1, 0x0);
    AT(float, self, 0xFDC) = AT(float, a1, 0x4);
    AT(float, self, 0xFE0) = AT(float, a1, 0x8);
    AT(float, self, 0xFE4) = AT(float, a1, 0xC);
}

// @fn 0x0046E550 st0(ecx)
extern "C" float PedCondition_t_GetNextAttackTime_0046E550(PedCondition_t* self)
{
    return (float)(self->lastAttackTime + 0.20000000298023224f);
}

// @fn 0x00474010 void(ecx)
extern "C" void PedCondition_t_ClearTimedState_00474010(PedCondition_t* self)
{
    self->timedStateEnd = 0.0f;
}

// @fn 0x00474200 eax(ecx,s0)
extern "C" word_t CPedAct_IsSameType_00474200(CPedAct* self, uint8_t* a1)
{
    return ((word_t)self->m_type) == AT(word_t, a1, 0xC);
}

// @fn 0x00474220 st0()
extern "C" float CPedAct_GetTimeout_00474220()
{
    return AT(float, g_0063CE70, 0);
}

// @fn 0x00474250 eax(ecx)
extern "C" word_t CPedActGoto_IsState2_00474250(CPedActGoto* self)
{
    return ((word_t)self->m_state) == 2;
}

// @fn 0x00474260 eax(ecx)
extern "C" word_t CPedActGoto_IsState3_00474260(CPedActGoto* self)
{
    return ((word_t)self->m_state) == 3;
}

// @fn 0x004742D0 eax(ecx)
extern "C" word_t CPedAct_GetPedNavigation_004742D0(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF44);
}

// @fn 0x004742E0 eax(ecx)
extern "C" word_t CPedAct_GetPedMotion_004742E0(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF48);
}

// @fn 0x004742F0 eax(ecx)
extern "C" word_t Sub_004742F0(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF58);
}

// @fn 0x00474300 eax(ecx)
extern "C" word_t CPedAct_GetPedMovement_00474300(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF4C);
}

// @fn 0x00474310 eax(ecx)
extern "C" word_t CPedAct_GetPedCondition_00474310(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF50);
}

// @fn 0x00474320 eax(ecx)
extern "C" word_t CPedAct_GetPedPerception_00474320(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF54);
}

// @fn 0x00474330 eax(ecx)
extern "C" word_t Sub_00474330(CPedAct* self)
{
    return AT(word_t, AT(uint8_t*, ((uint8_t*)self->m_pPed), 0xF5C), 0x5C);
}

// @fn 0x00474340 eax(ecx)
extern "C" word_t Sub_00474340(CPedAct* self)
{
    return AT(word_t, ((uint8_t*)self->m_pPed), 0xF5C);
}

// @fn 0x00474350 eax(ecx,s0)
extern "C" void* CPedAct_Ctor_00474350(CPedAct* self, word_t a1)
{
    self->vtable = (void**)vt_CPedAct_0063E1F8;
    self->m_pPed = (CAutoPed*)(a1);
    self->subAct = nullptr;
    self->m_type = 28;
    return self;
}

// @fn 0x00474AF0 eax(ecx)
extern "C" void* CNavPoint_Ctor_00474AF0(CNavPoint* self)
{
    self->posW = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    self->vtable = (void**)vt_CNavPoint_0063E214;
    AT(float, self, 0x8) = 0.0f;
    self->type = 6;
    AT(float, self, 0xC) = 0.0f;
    self->reference = nullptr;
    return self;
}

// @fn 0x00474B20 st0()
extern "C" float CPedAct_GetTimeout5_00474B20()
{
    return AT(float, g_0063BD68, 0);
}

// @fn 0x00474B50 st0()
extern "C" float CPedAct_GetTimeout100_00474B50()
{
    return AT(float, g_0063BC68, 0);
}

// @fn 0x00474BD0 eax(ecx)
extern "C" word_t CPedActGo_IsState4_00474BD0(CPedActGo* self)
{
    return ((word_t)self->m_state) == 4;
}

// @fn 0x004B7CB0 eax(s0)
extern "C" word_t GetSpeechCharacterName_004B7CB0(uint8_t* a1)
{
    return AT(word_t, AT(uint8_t*, a1, 0x6C), 0x180);
}

// @fn 0x004E11A0 void(ecx)
extern "C" void Sub_004E11A0(CPed* self)
{
    CPed_SetPedFlag_004F95C0(self, 2, 0);
    self->flags308 = (uint32_t)((((word_t)self->flags308) & -17));
}

// @fn 0x004E11C0 eax(ecx)
extern "C" word_t Sub_004E11C0(CPed* self)
{
    return AT(word_t, self, 0xF14);
}

// @fn 0x004E11D0 void(ecx,s0)
extern "C" void Sub_004E11D0(CPed* self, word_t a1)
{
    AT(word_t, self, 0xF14) = a1;
}

// @fn 0x004E11E0 void(ecx,s0:b)
extern "C" void Sub_004E11E0(CPed* self, uint8_t a1)
{
    AT(word_t, self, 0xF18) = (uint8_t)a1;
}

// @fn 0x004E11F0 eax(ecx)
extern "C" word_t Sub_004E11F0(CPed* self)
{
    return AT(word_t, self, 0xF18);
}

// @fn 0x004E1200 eax(ecx)
extern "C" word_t Sub_004E1200(CPed* self)
{
    return AT(word_t, self, 0xF1C);
}

// @fn 0x004E1210 void(ecx,s0:b)
extern "C" void Sub_004E1210(CPed* self, uint8_t a1)
{
    AT(word_t, self, 0xF1C) = (uint8_t)a1;
}

// @fn 0x004E1220 eax(ecx)
extern "C" word_t Sub_004E1220(CPed* self)
{
    return (word_t)self->objectF20;
}

// @fn 0x004F84F0 void(ecx,s0)
extern "C" void CPed_SetPedState_004F84F0(CPed* self, word_t a1)
{
    self->pedState = a1;
}

// @fn 0x004F8C40 eax(s0)
extern "C" word_t Sub_004F8C40(word_t a1)
{
    return 1;
}

// @fn 0x004F8C50 void(ecx,s0)
extern "C" void Sub_004F8C50(CPed* self, word_t a1)
{
    AT(word_t, self, 0x274) = a1;
}

// @fn 0x004F8C60 eax(ecx)
extern "C" word_t Sub_004F8C60(CPed* self)
{
    return AT(word_t, self, 0x274);
}

// @fn 0x004F8D30 void(ecx)
extern "C" void CPed_ClearGroundSlope_004F8D30(CPed* self)
{
    AT(float, self, 0x43C) = 0.0f;
    AT(float, self, 0x440) = 0.0f;
    AT(float, self, 0x448) = 0.0f;
    AT(float, self, 0x44C) = 0.0f;
}

// @fn 0x004F8DA0 al(ecx)
extern "C" uint8_t Sub_004F8DA0(CPed* self)
{
    return (uint8_t)((AT(word_t, ((uint8_t*)self->m_pBodyAnim), 0x150) == 50));
}

// @fn 0x004F9220 al(ecx,s0)
extern "C" uint8_t CPed_IsTransitionShapeBlockedByWorld_004F9220(CPed* self, word_t a1)
{
    CColData_UpdateFromMatrix_004D1FE0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    CColData_SavePreviousPosition_004D2FB0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    uint8_t* v5 = AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8);
    return CColData_OverlapsWorld_007D8DD0(v5, (uint8_t)0) != 0;
}

// @fn 0x004F9260 al(ecx,s0,s1)
extern "C" uint8_t CPed_IsTransitionShapeBlockedAt_004F9260(CPed* self, word_t a1, word_t a2)
{
    uint8_t* v1 = AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8);
    word_t v2 = AT(word_t, v1, 0x1C);
    CColData_SetMatrix_004D0DF0(v1, a2);
    CColData_UpdateFromMatrix_004D1FE0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    CColData_SavePreviousPosition_004D2FB0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    word_t v9 = CColData_OverlapsAnything_004CC1E0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8), 0x3200, (uint8_t)1);
    CColData_SetMatrix_004D0DF0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8), v2);
    CColData_UpdateFromMatrix_004D1FE0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    CColData_SavePreviousPosition_004D2FB0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    return (uint8_t)(v9 != 0);
}

// @fn 0x004F92E0 al(ecx,s0,s1)
extern "C" uint8_t CPed_IsTransitionShapeBlockedAtNoFilter_004F92E0(CPed* self, word_t a1, word_t a2)
{
    uint8_t* v1 = AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8);
    word_t v2 = AT(word_t, v1, 0x1C);
    CColData_SetMatrix_004D0DF0(v1, a2);
    CColData_UpdateFromMatrix_004D1FE0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    CColData_SavePreviousPosition_004D2FB0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    word_t v9 = CColData_OverlapsAnything_004CC1E0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8), 0, (uint8_t)0);
    CColData_SetMatrix_004D0DF0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8), v2);
    CColData_UpdateFromMatrix_004D1FE0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    CColData_SavePreviousPosition_004D2FB0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x6B8));
    return (uint8_t)(v9 != 0);
}

// @fn 0x004F9360 eax(ecx)
extern "C" word_t CPed_GetSpeechChannel_004F9360(CPed* self)
{
    return AT(word_t, self, 0x690);
}

// @fn 0x004F9370 void(ecx,s0)
extern "C" void CPed_SetSpeechChannel_004F9370(CPed* self, word_t a1)
{
    AT(word_t, self, 0x690) = a1;
}

// @fn 0x004F9380 st0(ecx)
extern "C" float Sub_004F9380(CPed* self)
{
    return AT(float, self, 0x694);
}

// @fn 0x004F9390 void(ecx,s0)
extern "C" void Sub_004F9390(CPed* self, float a1)
{
    AT(float, self, 0x694) = a1;
}

// @fn 0x004F93A0 eax(ecx)
extern "C" word_t Sub_004F93A0(CPed* self)
{
    return (word_t)self->stateBeforeClimb;
}

// @fn 0x004F93D0 al(ecx)
extern "C" uint8_t Sub_004F93D0(CPed* self)
{
    return AT(uint8_t, self, 0x2A8);
}

// @fn 0x004F93E0 void(ecx,s0,s1,s2)
extern "C" void CPed_StartPushback_004F93E0(CPed* self, word_t a1, float a2, float a3)
{
    CPedPushback_t_Start_00513F50(((uint8_t*)self->pushback), a1, a2, a3);
}

// @fn 0x004F9410 eax(ecx)
extern "C" void* CPed_GetObstacleProbe_004F9410(CPed* self)
{
    return (uint8_t*)self + 0x72C;
}

// @fn 0x004F9A70 eax(ecx)
extern "C" void* Sub_004F9A70(CHeadDriver* self)
{
    return (uint8_t*)self + 0x50;
}

// @fn 0x0050CC00 eax(ecx)
extern "C" word_t CPed_UpdateBodySkid_0050CC00(CPed* self)
{
    word_t v1 = ((word_t)self->soundEntityId);
    return cDMAudio_PlayOneShot_004C5400(v1, 18, 0.0f);
}

// @fn 0x0050CC20 void(ecx)
extern "C" void CPed_UpdateBodyIdleLoop_0050CC20(CPed* self)
{
    AT(float, ((uint8_t*)self->physics), 0x2C) = 0.0f;
    AT(float, ((uint8_t*)self->physics), 0x34) = 0.0f;
}

// @fn 0x00513F20 eax(ecx,s0)
extern "C" void* CPedPushback_t_Ctor_00513F20(CPedPushback_t* self, word_t a1)
{
    self->ped = (CPed*)(a1);
    self->active = 0;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    self->distance = 0.0f;
    self->speed = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    return self;
}

// @fn 0x00514210 st0()
extern "C" float GetClimbStep_00514210()
{
    return AT(float, g_0065F134, 0);
}

// @fn 0x00514500 void(s0)
extern "C" void UpdateClimbMove_00514500(uint8_t* a1)
{
    PlayClimbMeshSound_005143E0(a1);
    uint8_t* v3 = AT(uint8_t*, a1, 0x2BC);
    float v4 = AT(float, a1, 0x494);
    AT(float, (v3 + 0x174), 0x0) = AT(float, a1, 0x490);
    AT(float, (v3 + 0x174), 0x4) = v4;
}

// @fn 0x00514570 void(s0)
extern "C" void StartClimbFence_00514570(uint8_t* a1)
{
    CPedBodyAnim_t_SetBodyState_0048C950(a1, 24, 0x48C);
}

// @fn 0x00515240 al(s0)
extern "C" uint8_t HasRoomToStand_00515240(uint8_t* a1)
{
    return (uint8_t)(CPed_IsTransitionShapeBlocked_004F91C0(a1, 6)) == 0;
}

// @fn 0x00515290 al(s0)
extern "C" uint8_t Sub_00515290(uint8_t* a1)
{
    return AT(uint8_t, a1, 0x728);
}

// @fn 0x005152A0 al(s0)
extern "C" uint8_t Sub_005152A0(uint8_t* a1)
{
    return AT(uint8_t, a1, 0x729);
}

// @fn 0x00515490 void(s0:b)
extern "C" void SetCrawlEnabled_00515490(uint8_t a1)
{
    AT(uint8_t, g_CrawlingAllowed_007587ED, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005162F0 eax(s0,s1)
extern "C" word_t OnCrouchDownEnd_005162F0(word_t a1, uint8_t* a2)
{
    CPedBodyAnim_t_SetBodyState_0048C950(AT(uint8_t*, a2, 0x2BC), 70, 0x820);
    CPed_StopTorsoAction_004FE010(a2, 1);
    AT(word_t, AT(uint8_t*, a2, 0x2BC), 0x160) = 1;
    uint8_t* v5 = AT(uint8_t*, a2, 0x2BC);
    return CPedBodyAnim_t_ChangeState_0048E970(v5, 0);
}

// @fn 0x00516370 void(s0)
extern "C" void Sub_00516370(uint8_t* a1)
{
    CPedTorsoAnim_t_StartWallTap_007CE9F0(AT(uint8_t*, a1, 0x2C0), 1, 0);
    CPedTorsoAnim_t_AdvanceState_004930C0(AT(uint8_t*, a1, 0x2C0), 0);
    AT(word_t, a1, 0x4E4) = 0;
    AT(word_t, a1, 0x4E8) = 0;
}

// @fn 0x00516830 void(s0,s1)
extern "C" void SetCrouchIdleAnim_00516830(uint8_t* a1, word_t a2)
{
    CPedBodyAnim_t_SetBodyState_0048C950(a1, 70, a2);
}
