// Ped combat acts: the state changes, attack tokens and small queries of gun fights from cover
// (CPedActGunCoverCombat), melee fights (CPedActMeleeCombat) and their blind variants, where
// the ped attacks a remembered place.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CMeleeCombatPerception.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum PedActType {
    ACT_MELEE_COMBAT = 0x0F,
    ACT_BLIND_MELEE_COMBAT = 0x11,
    ACT_12 = 0x12,
    ACT_GUN_COVER_COMBAT = 0x14,
    ACT_BLIND_GUN_COMBAT = 0x15,
};

enum GunCoverState {
    GUNCOVER_WAIT = 5,
    GUNCOVER_STATE_6 = 6,
    GUNCOVER_MOVE_TO_POINT = 7,
    GUNCOVER_APPROACH = 8,
    GUNCOVER_STATE_9 = 9,
    GUNCOVER_STATE_0B = 0x0B,
    GUNCOVER_FAILED = 0x0C,
    GUNCOVER_NUM_STATES = 0x0E,
};

enum MeleeState {
    MELEE_APPROACH = 1,
    MELEE_COVER_3 = 3,
    MELEE_COVER_4 = 4,
    MELEE_HIDE = 5,
    MELEE_DELAY = 0x0A,
    MELEE_STATE_0C = 0x0C,
    MELEE_STATE_0E = 0x0E,
    MELEE_STATE_0F = 0x0F,
    MELEE_CIRCLE = 0x10,
    MELEE_STATE_11 = 0x11,
    MELEE_STATE_12 = 0x12,
    MELEE_FIND_SPACE = 0x13,
    MELEE_STATE_15 = 0x15,
};

enum NavPointType { NAVPOINT_PED = 0, NAVPOINT_NODE = 2 };

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_WANTS_COVER = 0x80;
// The word at +1C of a ped's perception: what it is armed with.
static const uint32_t ARMED_GUN = 1;
static const uint32_t ARMED_MELEE = 2;

extern "C" {
extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActMeleeCombat_0063E598[];

extern uint32_t g_GameTimeMs_006ECE6C;

// Gun combat, shared by every ped that is in it.
extern int32_t g_CoverNeeded_006892F8;
extern uint32_t g_NumPedsInState_006EADA4[GUNCOVER_NUM_STATES];
extern CAutoPed* g_Token1Owner_006EADE4;
extern CAutoPed* g_Token5Owner_006EADF4;
extern float g_Token1Expiry_006EADF8;
extern float g_Token1ReadyTime_006EADFC;
extern float g_Token5ReadyTime_006EAE18;
extern PtrList_t g_GunCombatPeds_006EAE20;

// Melee combat, shared by the group.
extern int32_t g_LeaderTargetHealth_006EAE40;
extern int32_t g_LeaderAttacking_006EAE44;
extern CAutoPed* g_GroupLeader_006EAE4C;
extern int32_t g_GroupBacksOff_006EAE50;
extern int32_t g_State0ETaken_006EAE5C;
extern PtrList_t g_MeleePeds_006EAE70;
extern PtrList_t g_ApproachingPeds_006EAE80;
extern PtrList_t g_FindSpacePeds_006EAE90;

void Mem_Free_00580EF0(void* memory);
float RandomFloatInRange_0057DC70(float low, float high);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);

CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);
CPedAct* FindInList_0051D390(CPedAct* first, int32_t type);

void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t close);
void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius);
void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t spread);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t spread);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);

void* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
void CNavTactics_GoToNode_0049D980(CNavTactics* self, void* node, const Vec3* position);
void CNavTactics_GoToPed_0049DA10(CNavTactics* self, CAutoPed* ped, const Vec3* position);
void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const Vec3* position, float distance);

int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
word_t Sub_00496AF0(CCombat_t* self);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);
bool CPedTorsoAnim_t_IsWallTapObstruct_004224D0(CPedTorsoAnim_t* self);
int32_t CMeleeCombatPerception_GetLastAction_004A6B30(CMeleeCombatPerception* self);
float CMeleeCombatPerception_GetLastActionTime_004A6B50(CMeleeCombatPerception* self);
int32_t PedCondition_t_GetHealthPercent_00474070(PedCondition_t* self);
int32_t PickCircleDirection_0047CB50(CAutoPed* ped);

void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
word_t Sub_0051D280(CAutoPed* self);
void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
int32_t CAutoPed_StartBlindMeleeCombat_0042BAF6(CAutoPed* self, void* node, const Vec3* target);
int32_t CAutoPed_StartBlindGunCombatA_0051CFC0(CAutoPed* self, void* from, void* node, const Vec3* target, float distance);
int32_t CAutoPed_StartActMeleeAttack_0051F210(CAutoPed* self, CAutoPed* target);
int32_t CAutoPed_StartActGunCoverCombatA_0051F400(CAutoPed* self, CAutoPed* target, void* node, float distance);
int32_t CAutoPed_StartActGunCoverCombatB_0051F460(CAutoPed* self, CAutoPed* target, CAutoPed* ped, float distance);
void CPedActController_StartGunCoverCombat_004745B0(CPedActController* self, CAutoPed* target, int32_t mode);
CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self);

int32_t CPedActPeek_IsState6TimerDone_00475B90(CPedActPeek* self);
void CPedActBlindGunCombat_StartCommon_00482210(CPedActBlindGunCombat* self, void* node, const void* from, float distance);

void CPedActGunCoverCombat_Destructor_004808B0(CPedActGunCoverCombat* self);
int32_t CPedActGunCoverCombat_HasAttackToken_00480AB0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterWait_00481180(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterFailed_00481230(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterCoverWait_00481D10(CPedActGunCoverCombat* self);
int32_t CPedActGunCoverCombat_IsTargetTooClose_00481F70(CPedActGunCoverCombat* self);
int32_t CPedActGunCoverCombat_IsTargetTooFar_004820C0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateFailed_004832A0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterState6_00483630(CPedActGunCoverCombat* self);

void CPedActMeleeCombat_Destructor_00484B70(CPedActMeleeCombat* self);
void CPedActMeleeCombat_ResetGroup_004850F0();
void CPedActMeleeCombat_RemoveFromFindSpaceList_00486030(CPedActMeleeCombat* self);
void CPedActMeleeCombat_RemoveFromApproachList_00486040(CPedActMeleeCombat* self);
void CPedActMeleeCombat_ExitState_007CD2C0(CPedActMeleeCombat* self);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x0051D390 eax(s0,s1)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x00499D60 void(ecx,s0)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049D980 void(ecx,s0,s1)
// @abi 0x0049DA10 void(ecx,s0,s1)
// @abi 0x0049FE30 void(ecx,s0,s1)
// @abi 0x00496070 eax(ecx)
// @abi 0x00496AF0 eax(ecx)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x004224D0 al(ecx)
// @abi 0x004A6B30 eax(ecx)
// @abi 0x004A6B50 st0(ecx)
// @abi 0x00474070 eax(ecx)
// @abi 0x0047CB50 eax(s0)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0051D280 eax(ecx)
// @abi 0x0051EC10 void(ecx,s0)
// @abi 0x0042BAF6 eax(ecx,s0,s1)
// @abi 0x0051CFC0 eax(ecx,s0,s1,s2,s3)
// @abi 0x0051F210 eax(ecx,s0)
// @abi 0x0051F400 eax(ecx,s0,s1,s2)
// @abi 0x0051F460 eax(ecx,s0,s1,s2)
// @abi 0x004745B0 void(ecx,s0,s1)
// @abi 0x00474A70 eax(ecx)
// @abi 0x00475B90 eax(ecx)
// @abi 0x00482210 void(ecx,s0,s1,s2)
// @abi 0x00480AB0 eax(ecx)
// @abi 0x00481D10 void(ecx)
// @abi 0x00481F70 eax(ecx)
// @abi 0x004820C0 eax(ecx)
// @abi 0x004832A0 void(ecx)
// @abi 0x00483630 void(ecx)
// @abi 0x004808B0 void(ecx)
// @abi 0x004850F0 void()
// @abi 0x00486030 void(ecx)
// @abi 0x00486040 void(ecx)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static void StopSubAct(CPedAct* self)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
    }
}

static void StopNavigation(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, 0);
}

static bool HasArrived(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation) != 0;
}

// Changes state, keeps count of how many peds are in each one, and stops the current sub act.
static void ChangeState(CPedActGunCoverCombat* self, int32_t state)
{
    g_NumPedsInState_006EADA4[self->m_state]--;
    self->m_state = state;
    g_NumPedsInState_006EADA4[state]++;
    StopSubAct(self);
}

static void ChangeState(CPedActMeleeCombat* self, int32_t state)
{
    CPedActMeleeCombat_ExitState_007CD2C0(self);
    self->m_state = state;
    StopSubAct(self);
}

static void DeleteAct(CPedAct* act)
{
    if (act) {
        CallThis<void>(VFUNC(act, 0x00), act, 1);
    }
}

static uint32_t ArmedWith(CAutoPed* ped)
{
    return AT(uint32_t, ped->perception, 0x1C);
}

// ---- Gun combat from cover ----

// The ped holding attack token 5, once the token's start delay has passed.
// @fn 0x00480BB0 eax()
extern "C" CAutoPed* CPedActGunCoverCombat_GetToken5Owner_00480BB0()
{
    if (AiTimeSeconds() > g_Token5ReadyTime_006EAE18) {
        return g_Token5Owner_006EADF4;
    }
    return nullptr;
}

// @fn 0x007CD240 eax(ecx)
extern "C" int32_t CPedActGunCoverCombat_CanBeInterrupted_007CD240(CPedActGunCoverCombat* self)
{
    if (!CPedActPeek_IsState6TimerDone_00475B90(self->m_pPeek)) {
        return 0;
    }
    switch (self->m_state) {
    case GUNCOVER_STATE_0B:
    case GUNCOVER_MOVE_TO_POINT:
    case GUNCOVER_APPROACH:
    case GUNCOVER_STATE_6:
        return 0;
    }
    return 1;
}

// Aims while moving when the target is near and roughly ahead.
// @fn 0x00480C50 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateAim_00480C50(CPedActGunCoverCombat* self)
{
    CPedPerception_t* perception = CPedAct_GetPedPerception_00474320(self);
    float distance = AT(float, perception, 0x130);
    if (distance < 12.0f && __builtin_fabsf(AT(float, perception, 0x11C)) < 60.0f) {
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x140) = 1;
    } else {
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x140) = 0;
    }
}

// Walks up to the target until it is within the given distance.
// @fn 0x00480D60 void(ecx,s0)
extern "C" void CPedActGunCoverCombat_EnterApproach_00480D60(CPedActGunCoverCombat* self, float distance)
{
    ChangeState(self, GUNCOVER_APPROACH);
    CPedMotion_SetArriveDistances_00499DA0(CPedAct_GetPedMotion_004742E0(self), distance, 1);
    CAutoPed* target = self->m_pPed->target;
    CNavTactics_GoToPed_0049DA10(CPedAct_GetPedNavigation_004742D0(self), target, nullptr);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
}

// Moves to the target point. The first few peds doing this crouch, unless a perception flag forbids it.
// @fn 0x00480DE0 void(ecx)
extern "C" void CPedActGunCoverCombat_EnterState9_00480DE0(CPedActGunCoverCombat* self)
{
    ChangeState(self, GUNCOVER_STATE_9);
    CPedMotion_SetArriveDistancesDefault_004269DC(CPedAct_GetPedMotion_004742E0(self), 1);

    int32_t crouch = 0;
    float speed = 0.75f;
    if ((AT(uint32_t, CPedAct_GetPedPerception_00474320(self), 0x108) & 0x10000) == 0) {
        uint32_t numPeds = g_NumPedsInState_006EADA4[GUNCOVER_STATE_9];
        if (numPeds <= 4) {
            crouch = 1;
            if (numPeds > 2) {
                speed = 0.5f;
            }
        }
    }
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = crouch;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = speed;

    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x08), navigation, (uint8_t*)self + 0x20);  // the CNavPoint around m_targetPos
}

// Takes attack token 1 if it is free and the ped has no token yet.
// @fn 0x00480EA0 void(ecx,s0,s1)
extern "C" void CPedActGunCoverCombat_TakeAttackToken1_00480EA0(CPedActGunCoverCombat* self, float startDelay, float holdTime)
{
    if (g_Token1Owner_006EADE4 || CPedActGunCoverCombat_HasAttackToken_00480AB0(self)) {
        return;
    }
    g_Token1Owner_006EADE4 = self->m_pPed;
    float now = AiTimeSeconds();
    g_Token1Expiry_006EADF8 = now + holdTime;
    g_Token1ReadyTime_006EADFC = now + startDelay;
}

// @fn 0x00481230 void(ecx)
extern "C" void CPedActGunCoverCombat_EnterFailed_00481230(CPedActGunCoverCombat* self)
{
    ChangeState(self, GUNCOVER_FAILED);
    self->subAct = nullptr;
    StopNavigation(self);
    float now = AiTimeSeconds();
    if (now >= AT(float, self, 0x80)) {
        AT(float, self, 0x80) = (float)(now + 0.5);
    }
    self->m_stateEnd = 0.0f;
}

// The gun combat state of any ped; it must have a gun combat act running.
// @fn 0x0042AAE0 eax(s0)
extern "C" int32_t CPedActGunCoverCombat_GetGunCoverState_0042AAE0(CAutoPed* ped)
{
    CPedAct* act = FindInList_0051D390(ped->actController, ACT_GUN_COVER_COMBAT);
    return ((CPedActGunCoverCombat*)act)->m_state;
}

// @fn 0x004812F0 void(ecx)
extern "C" void CPedActBlindGunCombat_Stop_004812F0(CPedActBlindGunCombat* self)
{
    StopSubAct(self);
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x1EC) = 0;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x140) = 0;
}

// Whether the other act already attacks the same target, with a gun or by hand.
// @fn 0x00481330 eax(ecx,s0)
extern "C" int32_t CPedActBlindGunCombat_IsSameAs_00481330(CPedActBlindGunCombat* self, CPedAct* other)
{
    if (self->m_type == other->m_type) {
        return self->m_targetPtr == ((CPedActBlindGunCombat*)other)->m_targetPtr;
    }
    if (other->m_type == ACT_BLIND_MELEE_COMBAT) {
        return self->m_targetPtr == ((CPedActBlindMeleeCombat*)other)->m_targetPtr;
    }
    return 0;
}

// @fn 0x00481370 eax(ecx,s0)
extern "C" int32_t CPedActGunCoverCombat_IsSameAs_00481370(CPedActGunCoverCombat* self, CPedAct* other)
{
    if (self->m_type == other->m_type) {
        return other->m_pPed->target == self->m_pPed->target
            && ((CPedActGunCoverCombat*)other)->targetPtr == self->targetPtr;
    }
    if (other->m_type == ACT_MELEE_COMBAT) {
        return other->m_pPed->target == self->m_pPed->target;
    }
    return 0;
}

// Whether any cover nodes were found near the ped.
// @fn 0x00481510 eax(ecx)
extern "C" int32_t CPedSpace_HasCoverList_00481510(CPedSpace* self)
{
    uint8_t* begin = (uint8_t*)self->nodeListBBegin;
    if (!begin) {
        return 0;
    }
    return (AT(uint8_t*, self, 0x6C) - begin) >> 2 != 0;  // +6C is the end of the vector
}

// @fn 0x004816C0 eax(ecx,s0:b)
extern "C" CPedActGunCoverCombat* CPedActGunCoverCombat_ScalarDeletingDtor_004816C0(CPedActGunCoverCombat* self, uint8_t flags)
{
    CPedActGunCoverCombat_Destructor_004808B0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004819D0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateCoverExitNear_004819D0(CPedActGunCoverCombat* self)
{
    if (!Sub_00496AF0(CPedAct_GetPedMovement_00474300(self))) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    int32_t exitState = self->m_pCoverExit->m_state;
    if (exitState == 6) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
    } else if (exitState == 7) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
    } else {
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x1EC) = 1;
    }
}

// @fn 0x00481180 void(ecx)
extern "C" void CPedActGunCoverCombat_EnterWait_00481180(CPedActGunCoverCombat* self)
{
    ChangeState(self, GUNCOVER_WAIT);
    self->subAct = nullptr;
    float now = AiTimeSeconds();
    if (now >= AT(float, self, 0x78)) {
        AT(float, self, 0x78) = RandomFloatInRange_0057DC70(0.2f, 0.5f) + now;
    }
    StopNavigation(self);
    self->m_stateEnd = 0.0f;
}

// Makes another ped with a gun fight the same target.
// @fn 0x004827E0 void(ecx,s0)
extern "C" void CPedActGunCoverCombat_GiveTo_004827E0(CPedActGunCoverCombat* self, CAutoPed* ped)
{
    if (!(ArmedWith(ped) & ARMED_GUN)) {
        return;
    }
    CAutoPed* target = self->m_pPed->target;
    if (self->targetType == NAVPOINT_NODE) {
        CAutoPed_StartActGunCoverCombatA_0051F400(ped, target, self->targetPtr, self->m_maxDist);
        return;
    }
    // The original jumps to 0051F2E0 here, the ped's own "start gun combat" with mode 1.
    if (AT(uint32_t, ped, 0x74) & 0x800) {
        return;
    }
    ped->actState = ACT_GUN_COVER_COMBAT;
    CAutoPed_SetTarget_0051EC10(ped, target);
    AT(int32_t, ped->navigation, 0x2F8) = 1;
    CPedActController_StartGunCoverCombat_004745B0(ped->actController, ped->target, 1);
}

// Clears the ped's "wants cover" flag. A ped that is not fighting a ped directly keeps the flag
// while cover is needed and any other ped in gun combat does fight one.
// @fn 0x00482FC0 void(ecx)
extern "C" void CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(CPedActGunCoverCombat* self)
{
    if (self->targetType == NAVPOINT_PED) {
        self->m_pPed->autoPedFlags &= ~AUTOPED_WANTS_COVER;
        g_CoverNeeded_006892F8 = 0;
        return;
    }

    if (g_CoverNeeded_006892F8) {
        PtrList_t* peds = &g_GunCombatPeds_006EAE20;
        peds->cursor = peds->head;
        while (peds->cursor) {
            CAutoPed* ped = (CAutoPed*)peds->cursor->data;
            peds->cursor = peds->cursor->next;
            if (!ped) {
                break;
            }
            if (CPedActController_GetGunCoverCombatAct_00474A70(ped->actController)->targetType == NAVPOINT_PED) {
                return;
            }
        }
        g_CoverNeeded_006892F8 = 0;
    }
    self->m_pPed->autoPedFlags &= ~AUTOPED_WANTS_COVER;
}

// @fn 0x004834F0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateApproach_004834F0(CPedActGunCoverCombat* self)
{
    if (CPedActGunCoverCombat_IsTargetTooClose_00481F70(self) || CPedActGunCoverCombat_IsTargetTooFar_004820C0(self)) {
        CPedActGunCoverCombat_UpdateFailed_004832A0(self);
    } else if (HasArrived(self)) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
    }
}

// @fn 0x00483530 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateState0A_00483530(CPedActGunCoverCombat* self)
{
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x1EC) = 0;
    if (HasArrived(self)) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
    }
    if (CPedActGunCoverCombat_IsTargetTooClose_00481F70(self) || CPedActGunCoverCombat_IsTargetTooFar_004820C0(self)) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
    }
}

// Backs away from the target.
// @fn 0x00483580 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateState0D_00483580(CPedActGunCoverCombat* self)
{
    CNavPoint target;
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    CNavTactics_BackAwayFrom_0049FE30(CPedAct_GetPedNavigation_004742D0(self), &target.m_pos, 7.0f);

    if (AT(int32_t, CPedAct_GetPedNavigation_004742D0(self), 0x448)) {  // cannot back away (?)
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    if (HasArrived(self)) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    if (self->targetPtr == target.reference) {
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x1EC) = 1;
    } else if (CPedActGunCoverCombat_IsTargetTooClose_00481F70(self) || CPedActGunCoverCombat_IsTargetTooFar_004820C0(self)) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
    }
}

// Starts a blind gun fight against a ped. m_atPed is set when the node is the one the ped is at now.
// @fn 0x00483950 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActBlindGunCombat_Start_00483950(CPedActBlindGunCombat* self, void* node, const void* from, CAutoPed* target, float distance)
{
    CNavPoint_SetPed_0049D140((CNavPoint*)((uint8_t*)self + 0x48), target);  // the CNavPoint around m_targetPos
    CPedActBlindGunCombat_StartCommon_00482210(self, node, from, distance);
    if (node == CAutoPed_GetCurrentNavNode_0051D480(target)) {
        self->m_atPed = 1;
    }
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
    CPedMotion_SetArriveRadius_00499D60(CPedAct_GetPedMotion_004742E0(self), 4.0f);
    CPedMotion* motion = CPedAct_GetPedMotion_004742E0(self);
    motion->runDistance = 6.0f;
    AT(float, motion, 0x54) = 7.0f;
    AT(float, CPedAct_GetPedMotion_004742E0(self), 0x4C) = 10.0f;
}

// Once at the target point, or at a good distance from the target, picks what to do next.
// @fn 0x00484390 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateState9_00484390(CPedActGunCoverCombat* self)
{
    if (!HasArrived(self)) {
        bool inRange = (double)self->m_maxDist - 1.0 >= self->m_targetDist && self->param9C <= self->m_targetDist;
        if (!inRange) {
            return;
        }
    }

    // The type of the ped's own target point; anything but "ped" means the target is not in view (?).
    if (AT(int32_t, self->m_pPed, 0xFA4) != NAVPOINT_PED) {
        if (self->targetType == NAVPOINT_PED) {
            CPedActGunCoverCombat_EnterState6_00483630(self);
        } else {
            CPedActGunCoverCombat_EnterFailed_00481230(self);
        }
        return;
    }
    if (Sub_00496AF0(CPedAct_GetPedMovement_00474300(self))) {
        CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
    } else {
        CPedActGunCoverCombat_EnterWait_00481180(self);
    }
}

// ---- Melee combat ----

// @fn 0x00484B70 void(ecx)
extern "C" void CPedActMeleeCombat_Destructor_00484B70(CPedActMeleeCombat* self)
{
    self->vtable = (void**)vt_CPedActMeleeCombat_0063E598;
    DeleteAct(self->m_pCoverSeek);
    DeleteAct(self->m_pHide);
    DeleteAct(self->m_pEvade);
    DeleteAct(self->m_pOrbit);
    DeleteAct(self->m_pGo);
    DeleteAct(self->m_pFindSpace);
    DeleteAct(self->m_pIntercept);
    AT(uint8_t*, self, 0x8C) = vt_CNavPoint_0063E214;
    AT(uint8_t*, self, 0x70) = vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// Whether a target with a gun is busy enough to be rushed: it plays a wall-tap or obstructed
// animation, or its last seen action (0, 1 or 3) is less than 1.5 seconds old.
// @fn 0x00484F50 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_IsArmedTargetBusy_00484F50(CPedActMeleeCombat* self)
{
    CAutoPed* target = self->m_pPed->target;
    if (!target) {
        return 0;
    }
    CCombat_t* targetCombat = (CCombat_t*)target->m_pAim;
    if (!targetCombat || !CCombat_t_HasGun_00496070(targetCombat)) {
        return 0;
    }
    if (target->m_pTorsoAnim && CPedTorsoAnim_t_IsWallTapObstruct_004224D0(target->m_pTorsoAnim)) {
        return 1;
    }

    int32_t action = CMeleeCombatPerception_GetLastAction_004A6B30(&AT(CMeleeCombatPerception, CPedAct_GetPedPerception_00474320(self), 0x4C));
    if (action != 3 && action != 1 && action != 0) {
        return 0;
    }
    float actionTime = CMeleeCombatPerception_GetLastActionTime_004A6B50(&AT(CMeleeCombatPerception, CPedAct_GetPedPerception_00474320(self), 0x4C));
    return (double)AiTimeSeconds() - actionTime < 1.5;
}

// Makes this ped the group's leader when it stands next to the target and either the target's
// perception flags 0x600 are clear or one of the two was hit in the last 0.1 seconds.
// @fn 0x00485010 void(ecx)
extern "C" void CPedActMeleeCombat_TryBecomeLeader_00485010(CPedActMeleeCombat* self)
{
    if (g_LeaderAttacking_006EAE44) {
        return;
    }
    if (AT(float, CPedAct_GetPedPerception_00474320(self), 0x130) < 1.8f) {
        CAutoPed* target = self->m_pPed->target;
        bool attack = (((CPedPerception_t*)target->perception)->bodyFlags & 0x600) == 0;
        if (!attack) {
            float now = AiTimeSeconds();
            attack = now < (double)target->lastHitTime + 0.1f || now < (double)self->m_pPed->lastHitTime + 0.1f;
        }
        if (attack) {
            g_LeaderAttacking_006EAE44 = 1;
        }
    }
    if (!g_LeaderAttacking_006EAE44) {
        return;
    }
    g_LeaderTargetHealth_006EAE40 = PedCondition_t_GetHealthPercent_00474070((PedCondition_t*)self->m_pPed->target->aiTimers);
    g_GroupLeader_006EAE4C = self->m_pPed;
    g_GroupBacksOff_006EAE50 = 0;
}

// Faces the target and runs the stored callback when the delay is over.
// @fn 0x00485110 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateDelay_00485110(CPedActMeleeCombat* self)
{
    CAutoPed* target = self->m_pPed->target;
    CCombat_t_SetTargetPed_007CF840(CPedAct_GetPedMovement_00474300(self), target);
    if (AiTimeSeconds() >= self->m_delayEnd) {
        CallThis<void>(self->m_pDelayCallback, self);
    }
    return 0;
}

// @fn 0x00485340 eax(ecx,s0)
extern "C" int32_t CPedActMeleeCombat_IsSameAs_00485340(CPedActMeleeCombat* self, CPedAct* other)
{
    int32_t type = other->m_type;
    if (self->m_type != type && type != ACT_GUN_COVER_COMBAT && type != ACT_12) {
        return 0;
    }
    return self->m_pPed->target == other->m_pPed->target;
}

// @fn 0x00485380 eax(ecx,s0)
extern "C" int32_t CPedActBlindMeleeCombat_IsSameAs_00485380(CPedActBlindMeleeCombat* self, CPedAct* other)
{
    if (self->m_type == other->m_type) {
        return ((CPedActBlindMeleeCombat*)other)->m_targetPtr == self->m_targetPtr;
    }
    if (other->m_type == ACT_BLIND_GUN_COMBAT) {
        return ((CPedActBlindGunCombat*)other)->m_targetPtr == self->m_targetPtr;
    }
    return 0;
}

// @fn 0x00485560 eax(ecx,s0:b)
extern "C" CPedActMeleeCombat* CPedActMeleeCombat_ScalarDeletingDtor_00485560(CPedActMeleeCombat* self, uint8_t flags)
{
    CPedActMeleeCombat_Destructor_00484B70(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes another ped attack the same target with whatever weapon it has.
// @fn 0x00485A60 void(ecx,s0)
extern "C" void CPedActMeleeCombat_GiveTo_00485A60(CPedActMeleeCombat* self, CAutoPed* ped)
{
    uint32_t armedWith = ArmedWith(ped);
    if (armedWith & ARMED_MELEE) {
        CAutoPed_StartActMeleeAttack_0051F210(ped, self->m_pPed->target);
    } else if (armedWith & ARMED_GUN) {
        CAutoPed_StartActGunCoverCombatB_0051F460(ped, self->m_pPed->target, self->m_pPed, 15.0f);
    }
}

// @fn 0x00485AB0 void(ecx,s0)
extern "C" void CPedActBlindMeleeCombat_GiveTo_00485AB0(CPedActBlindMeleeCombat* self, CAutoPed* ped)
{
    uint32_t armedWith = ArmedWith(ped);
    if (armedWith & ARMED_MELEE) {
        CAutoPed_StartBlindMeleeCombat_0042BAF6(ped, AT(void*, self, 0x48), &self->m_targetPos);
    } else if (armedWith & ARMED_GUN) {
        void* node = AT(void*, self, 0x48);
        CAutoPed_StartBlindGunCombatA_0051CFC0(ped, node, node, &self->m_targetPos, 50.0f);
    }
}

// Cleans up what the current state holds before another one is entered.
// @fn 0x007CD2C0 void(ecx)
extern "C" void CPedActMeleeCombat_ExitState_007CD2C0(CPedActMeleeCombat* self)
{
    switch (self->m_state) {
    case MELEE_APPROACH:
        CPedActMeleeCombat_RemoveFromApproachList_00486040(self);
        break;
    case MELEE_FIND_SPACE:
        CPedActMeleeCombat_RemoveFromFindSpaceList_00486030(self);
        break;
    case MELEE_COVER_3:
    case MELEE_COVER_4:
        self->m_pPed->autoPedFlags |= AUTOPED_WANTS_COVER;
        break;
    case MELEE_STATE_0E:
        g_State0ETaken_006EAE5C = 0;
        break;
    case MELEE_STATE_0F:
        self->m_comboType = 4;
        break;
    }
    // Sub_0051D280 returns the same word that is cleared here.
    if (Sub_0051D280(self->m_pPed)) {
        AT(int32_t, self->m_pPed->aiTimers, 0x38) = 0;
    }
}

// Runs to a node.
// @fn 0x004860D0 void(ecx,s0)
extern "C" void CPedActMeleeCombat_EnterState15_004860D0(CPedActMeleeCombat* self, void* node)
{
    if (self->m_state == MELEE_STATE_15) {
        return;
    }
    ChangeState(self, MELEE_STATE_15);
    self->subAct = nullptr;
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;
    CNavTactics_GoToNode_0049D980(CPedAct_GetPedNavigation_004742D0(self), node, nullptr);
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
}

// Stands still for some seconds, then runs the callback (a member function of the act).
// @fn 0x00486150 void(ecx,s0,s1)
extern "C" void CPedActMeleeCombat_EnterDelay_00486150(CPedActMeleeCombat* self, float seconds, void* callback)
{
    if (self->m_state == MELEE_DELAY) {
        return;
    }
    ChangeState(self, MELEE_DELAY);
    self->subAct = nullptr;
    StopNavigation(self);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    self->m_pDelayCallback = callback;
    self->m_delayEnd = AiTimeSeconds() + seconds;
}

// Circles around the target. Unlike the other states this one leaves the stopped sub act in place.
// @fn 0x004862E0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterCircle_004862E0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_CIRCLE) {
        return;
    }
    ChangeState(self, MELEE_CIRCLE);
    self->m_circleDir = PickCircleDirection_0047CB50(self->m_pPed);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
    float now = AiTimeSeconds();
    self->m_nextCircleFlip = RandomFloatInRange_0057DC70(1.0f, 3.0f) + now;
    now = AiTimeSeconds();
    self->m_circleEnd = RandomFloatInRange_0057DC70(1.5f, 4.0f) + now;
}

// @fn 0x004863C0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterState11_004863C0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_STATE_11) {
        return;
    }
    ChangeState(self, MELEE_STATE_11);
    self->subAct = nullptr;
    CPedMotion_SetArriveRadius_00499D60(CPedAct_GetPedMotion_004742E0(self), 1.2f);
    CPedMotion* motion = CPedAct_GetPedMotion_004742E0(self);
    motion->runDistance = 1.25f;
    AT(float, motion, 0x54) = 2.25f;
    AT(float, CPedAct_GetPedMotion_004742E0(self), 0x4C) = 1.4f;
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
}

// Stands still for 0.3 seconds.
// @fn 0x00486460 void(ecx)
extern "C" void CPedActMeleeCombat_EnterState12_00486460(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_STATE_12) {
        return;
    }
    ChangeState(self, MELEE_STATE_12);
    self->subAct = nullptr;
    StopNavigation(self);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    AT(float, self, 0x20) = (float)((double)AiTimeSeconds() + 0.3f);
}

// @fn 0x004864E0 void(ecx)
extern "C" void CPedActMeleeCombat_Stop_004864E0(CPedActMeleeCombat* self)
{
    CPedActMeleeCombat_ExitState_007CD2C0(self);
    if (g_GroupLeader_006EAE4C && self->m_pPed == g_GroupLeader_006EAE4C) {
        CPedActMeleeCombat_ResetGroup_004850F0();
    }
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    PtrList_t_RemoveData_005F4450(&g_MeleePeds_006EAE70, self->m_pPed);
    if (self->m_state == MELEE_APPROACH) {
        PtrList_t_RemoveData_005F4450(&g_ApproachingPeds_006EAE80, self->m_pPed);
    } else if (self->m_state == MELEE_FIND_SPACE) {
        PtrList_t_RemoveData_005F4450(&g_FindSpacePeds_006EAE90, self->m_pPed);
    }
    StopSubAct(self);
    self->m_pPed->autoPedFlags &= ~AUTOPED_WANTS_COVER;
}

// Waits up to 7 seconds; a draw below 3 seconds means no wait at all.
// @fn 0x00486740 void(ecx)
extern "C" void CPedActMeleeCombat_EnterState0C_00486740(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_STATE_0C) {
        return;
    }
    ChangeState(self, MELEE_STATE_0C);
    self->subAct = nullptr;
    float wait = RandomFloatInRange_0057DC70(0.0f, 7.0f);
    if (wait < 3.0f) {
        wait = 0.0f;
    }
    self->m_waitEnd = AiTimeSeconds() + wait;
}

// Runs and hides from the target.
// @fn 0x004867E0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterHide_004867E0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_HIDE) {
        return;
    }
    ChangeState(self, MELEE_HIDE);
    self->subAct = self->m_pHide;
    CallThis<void>(VFUNC(self->m_pHide, 0x1C), self->m_pHide, self->m_pPed->target);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;
}
