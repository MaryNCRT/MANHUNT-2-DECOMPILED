// Melee fights of AI peds: states of CPedActMeleeCombat, the queries and timers of the ped's
// combat component (CCombat_t), and the start of the squad formation code.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CFormationPoint.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum MeleeState {
    MELEE_COVER_SEEK = 3,
    MELEE_FIND_SPACE = 0x13,
    MELEE_FIND_SPACE_NEAR = 0x14,
    MELEE_ATTACK = 0x16,
};

enum NavPointType { NAVPOINT_PED = 0, NAVPOINT_POSITION = 3, NAVPOINT_NONE = 6 };

// CPedActHide::m_state
static const int32_t HIDE_HIDDEN = 6;  // (?)

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_WANTS_COVER = 0x80;
// The word at +1C of a ped's perception: what it is armed with.
static const uint32_t ARMED_GUN = 1;
static const uint32_t ARMED_MELEE = 2;

static const int32_t NUM_ATTACK_SLOTS = 2;
static const int32_t NUM_FORMATION_SLOTS = 8;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CFormationPoint_0065932C[];
extern uint8_t vt_CFormationController_00659334[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern uint32_t g_AttackFlag_007D8F00;             // a mask for attackFlags kept in memory, 0x400000 in the exe
extern uint8_t g_MeleeTraitAttackTime_006E7CD8[];  // float at +158 of the 0x180 byte melee traits
extern PtrList_t g_MeleePeds_006EAE70;
extern PtrList_t g_ApproachingPeds_006EAE80;
extern PtrList_t g_FindSpacePeds_006EAE90;
extern CAutoPed* g_AttackSlotPeds_006EAEB4[NUM_ATTACK_SLOTS];
extern float g_AttackSlotTimes_006EAEBC[NUM_ATTACK_SLOTS];
extern int32_t g_FormationLinks_006EAEFC[];

void Mem_Free_00580EF0(void* memory);
float RandomFloatInRange_0057DC70(float low, float high);
float GetGameTimeSeconds_00414DA0();
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
PedCondition_t* CPedAct_GetPedCondition_00474310(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);
int32_t IsTargetThreatening_0047C910(CAutoPed* ped);

void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t spread);
CNavPoint* CNavPoint_CNavPointNode_0049D030(CNavPoint* self, void* node);
CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
float CNavTactics_ChaseTarget_0049F730(CNavTactics* self, CAutoPed* target);
void CSquadController_SetFormationTargets_004A0E90(CSquadController* self, CNavPoint* target, Vec3* b, Vec3* c);

CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
int32_t CWeapon_GetClass_00603490(CWeapon* self);
int32_t CGunPerception_GetAmmo_004A6370(CGunPerception* self);
int32_t CGunPerception_GetClipSize_004A6380(CGunPerception* self);
void CGunPerception_GetBurstDurationByWeapon_004A6510(CGunPerception* self, float* shortest, float* longest);
void CGunPerception_GetBurstDelayByWeapon_004A6610(CGunPerception* self, float* shortest, float* longest);

void CPedActMeleeCombat_ResetGroup_004850F0();
int32_t CPedActMeleeCombat_IsAllyNearTarget_00485C90(CPedActMeleeCombat* self, float distance);
void CPedActMeleeCombat_EnterDelay_00486150(CPedActMeleeCombat* self, float seconds, void* callback);
void CPedActMeleeCombat_EnterState0D_00486660(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterState0C_00486740(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterHide_004867E0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterApproach_004868C0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterIntercept_00486A00(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterInterceptArmed_00486B50(CPedActMeleeCombat* self);
void CPedActMeleeCombat_ExitState_007CD2C0(CPedActMeleeCombat* self);

void CCombat_t_ClearTarget_00494860(CCombat_t* self);
int32_t CCombat_t_IsClipNearlyEmpty_00494CB0(CCombat_t* self);
void CCombat_t_SetTarget_00496090(CCombat_t* self, CNavPoint* target);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474310 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x0047C910 eax(s0)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049D030 eax(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049F730 st0(ecx,s0)
// @abi 0x004A0E90 void(ecx,s0,s1,s2)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00603490 eax(ecx)
// @abi 0x004A6370 eax(ecx)
// @abi 0x004A6380 eax(ecx)
// @abi 0x004A6510 void(ecx,s0,s1)
// @abi 0x004A6610 void(ecx,s0,s1)
// @abi 0x004850F0 void()
// @abi 0x00485C90 eax(ecx,s0)
// @abi 0x00486150 void(ecx,s0,s1)
// @abi 0x00486660 void(ecx)
// @abi 0x00486740 void(ecx)
// @abi 0x004867E0 void(ecx)
// @abi 0x004868C0 void(ecx)
// @abi 0x00486A00 void(ecx)
// @abi 0x00486B50 void(ecx)
// @abi 0x007CD2C0 void(ecx)
// @abi 0x00496090 void(ecx,s0)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// Leaves the current state, stores the new one and stops the current sub act.
static void ChangeState(CPedActMeleeCombat* self, int32_t state)
{
    CPedActMeleeCombat_ExitState_007CD2C0(self);
    self->m_state = state;
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
    }
}

static PedCondition_t* ConditionOf(CAutoPed* ped)
{
    return (PedCondition_t*)ped->aiTimers;
}

static CPedPerception_t* PerceptionOf(CAutoPed* ped)
{
    return (CPedPerception_t*)ped->perception;
}

static uint32_t ArmedWith(CAutoPed* ped)
{
    return AT(uint32_t, ped->perception, 0x1C);
}

static CAutoPed* PedOf(CCombat_t* self)
{
    return (CAutoPed*)self->ped;
}

static void AimAtTarget(CPedActMeleeCombat* self)
{
    CAutoPed* target = self->m_pPed->target;
    CCombat_t_SetTargetPed_007CF840(CPedAct_GetPedMovement_00474300(self), target);
}

// The perception's gun part, reached through a pointer to the perception itself.
static CGunPerception* GunPerceptionOf(CCombat_t* self)
{
    return &AT(CGunPerception, self->gunPerception, 0x18);
}

// How full the clip is, 0 to 1.
static float ClipRatio(CCombat_t* self)
{
    double ammo = (uint32_t)CGunPerception_GetAmmo_004A6370(GunPerceptionOf(self));
    double clipSize = (uint32_t)CGunPerception_GetClipSize_004A6380(GunPerceptionOf(self));
    return (float)(ammo / clipSize);
}

// ---- CPedActMeleeCombat ----

// Runs to cover from the target.
// @fn 0x00486830 void(ecx)
extern "C" void CPedActMeleeCombat_EnterCoverSeek_00486830(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_COVER_SEEK) {
        return;
    }
    ChangeState(self, MELEE_COVER_SEEK);
    self->subAct = self->m_pCoverSeek;
    CNavPoint threat;
    CNavPoint_CNavPointPed_0049D060(&threat, self->m_pPed->target);
    CPedActCoverSeek* coverSeek = self->m_pCoverSeek;
    CallThis<void>(VFUNC(coverSeek, 0x18), coverSeek, &threat, &threat, 1, 0, -1.0f, 0.0f, 50.0f, 6);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;
}

// Stands still and attacks for as long as the ped's melee trait says. The two flags in the
// ped's condition are set even when the act is in this state already.
// @fn 0x00486F20 void(ecx)
extern "C" void CPedActMeleeCombat_EnterAttack_00486F20(CPedActMeleeCombat* self)
{
    PedCondition_t* condition = ConditionOf(self->m_pPed);
    AT(int32_t, condition, 0x38) = 1;
    AT(int32_t, condition, 0x3C) = 1;
    if (self->m_state == MELEE_ATTACK) {
        return;
    }
    ChangeState(self, MELEE_ATTACK);
    self->subAct = nullptr;
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, 0);

    float now = AiTimeSeconds();
    int32_t trait = CPedAct_GetPedCondition_00474310(self)->meleeTraitIndex;
    self->m_stateEnd = AT(float, g_MeleeTraitAttackTime_006E7CD8, trait * 0x180) + now;
}

// Looks for a free place around the target and joins the list of peds that do so.
// @fn 0x00486FC0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterFindSpace_00486FC0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_FIND_SPACE) {
        return;
    }
    ChangeState(self, MELEE_FIND_SPACE);
    self->subAct = self->m_pFindSpace;
    CNavPoint center;
    CNavPoint_CNavPointPed_0049D060(&center, self->m_pPed->target);
    CPedActFindSpace* findSpace = self->m_pFindSpace;
    CallThis<void>(VFUNC(findSpace, 0x18), findSpace, 2.4f, 2.2f, 3.5f, &center, &g_FindSpacePeds_006EAE90);
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
    PtrList_t_PushFront_00556F10(&g_FindSpacePeds_006EAE90, self->m_pPed);
}

// The same closer to the target, keeping clear of the approaching peds.
// @fn 0x00487060 void(ecx)
extern "C" void CPedActMeleeCombat_EnterFindSpaceNear_00487060(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_FIND_SPACE_NEAR) {
        return;
    }
    ChangeState(self, MELEE_FIND_SPACE_NEAR);
    self->subAct = self->m_pFindSpace;
    CNavPoint center;
    CNavPoint_CNavPointPed_0049D060(&center, self->m_pPed->target);
    CPedActFindSpace* findSpace = self->m_pFindSpace;
    CallThis<void>(VFUNC(findSpace, 0x18), findSpace, 1.3f, 0.0f, 2.4f, &center, &g_ApproachingPeds_006EAE80);
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
}

// Hiding: crouches and watches the target once hidden, attacks half a second after being
// threatened there. Before that, joins the attack when another ped is near the target.
// @fn 0x00487B30 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateHide_00487B30(CPedActMeleeCombat* self)
{
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    if (self->m_pHide->m_state == HIDE_HIDDEN) {
        CPedAct_GetPedPerception_00474320(self);  // result not used
        if (IsTargetThreatening_0047C910(self->m_pPed)) {
            CPedActMeleeCombat_EnterDelay_00486150(self, 0.5f, (void*)CPedActMeleeCombat_EnterInterceptArmed_00486B50);
            return 0;
        }
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;
        AimAtTarget(self);
        return 0;
    }
    if (g_MeleePeds_006EAE70.count > 1 && CPedActMeleeCombat_IsAllyNearTarget_00485C90(self, 7.0f)) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
    }
    return 0;
}

// Waits crouched in the hiding place until threatened, joined by others, or no longer hidden.
// @fn 0x00487BD0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateHideWait_00487BD0(CPedActMeleeCombat* self)
{
    CCombat_t_ClearTarget_00494860(CPedAct_GetPedMovement_00474300(self));
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;
    if (IsTargetThreatening_0047C910(self->m_pPed)) {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        CPedActMeleeCombat_EnterDelay_00486150(self, 0.5f, (void*)CPedActMeleeCombat_EnterInterceptArmed_00486B50);
        return 0;
    }
    if (g_MeleePeds_006EAE70.count > 1) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        return 0;
    }
    if (self->m_pHide->m_state != HIDE_HIDDEN) {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        CPedActMeleeCombat_EnterHide_004867E0(self);
    }
    return 0;
}

// Attacks until the time is over, then dissolves the group's plan and goes after the target.
// @fn 0x00487DB0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateAttack_00487DB0(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    if (AiTimeSeconds() < self->m_stateEnd) {
        return 0;
    }
    AT(int32_t, ConditionOf(self->m_pPed), 0x38) = 0;
    CPedActMeleeCombat_ResetGroup_004850F0();
    CPedActMeleeCombat_EnterIntercept_00486A00(self);
    return 0;
}

// Approaches again when the target is out of reach or the search for a place has ended.
// @fn 0x00487FE0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateFindSpaceNear_00487FE0(CPedActMeleeCombat* self)
{
    float targetDistance = AT(float, CPedAct_GetPedPerception_00474320(self), 0x130);
    if (targetDistance > 3.5f || self->m_pFindSpace->m_state == 3 || self->m_pFindSpace->m_state == 5) {
        CPedActMeleeCombat_EnterApproach_004868C0(self);
    }
    return 0;
}

// Runs to a node: drops the wish for cover on arrival, and attacks as soon as the ped's own
// navigation point is a ped.
// @fn 0x00488020 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState15_00488020(CPedActMeleeCombat* self)
{
    if (((CNavPoint*)self->m_pPed->targetNavPoint)->type == NAVPOINT_PED) {
        if (AT(uint8_t, CPedAct_GetPedPerception_00474320(self), 0x1C) & ARMED_GUN) {
            CPedActMeleeCombat_EnterInterceptArmed_00486B50(self);
        } else {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
        }
    } else {
        CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
        if (CallThis<int32_t>(VFUNC(navigation, 0x18), navigation)) {
            CAutoPed* ped = self->m_pPed;
            if (((CNavPoint*)ped->targetNavPoint)->type != NAVPOINT_PED) {
                ped->autoPedFlags &= ~AUTOPED_WANTS_COVER;
            }
        }
    }
    CCombat_t_SetTarget_00496090(CPedAct_GetPedMovement_00474300(self), &AT(CNavPoint, self, 0x8C));
    return 0;
}

// Faces the target for a moment, then goes after it; which way depends on whether the target
// (not this ped) has a gun.
// @fn 0x00488770 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState12_00488770(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    if (AiTimeSeconds() > AT(float, self, 0x20)) {
        if (ArmedWith(self->m_pPed->target) & ARMED_GUN) {
            CPedActMeleeCombat_EnterInterceptArmed_00486B50(self);
        } else {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
        }
    }
    return 0;
}

// Chases the target until the wait is over.
// @fn 0x004887F0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState0C_004887F0(CPedActMeleeCombat* self)
{
    AT(int32_t, ConditionOf(self->m_pPed), 0x38) = 0;
    AimAtTarget(self);

    CAutoPed* target = self->m_pPed->target;
    float chase = CNavTactics_ChaseTarget_0049F730(CPedAct_GetPedNavigation_004742D0(self), target);
    AT(float, CPedAct_GetPedMovement_00474300(self), 0x130) = chase;

    AimAtTarget(self);
    if (AiTimeSeconds() < self->m_waitEnd) {
        return 0;
    }
    CPedActMeleeCombat_EnterState0D_00486660(self);
    return 0;
}

// Evading. Returns 1 while the target's perception flag 0x400000 is clear, unless the ped
// starts to wait.
// @fn 0x0048D310 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState0B_0048D310(CPedActMeleeCombat* self)
{
    CCombat_t_ClearTarget_00494860(CPedAct_GetPedMovement_00474300(self));
    if (AT(int32_t, self, 0x1C) != 0 && self->m_pEvade->m_state == 0) {
        CPedActMeleeCombat_EnterState0C_00486740(self);
        return 0;
    }
    return (PerceptionOf(self->m_pPed->target)->bodyFlags & 0x400000) == 0;
}

// ---- CCombat_t ----

// Whether all three of these attack flags are set.
// @fn 0x00417DA0 eax(ecx)
extern "C" int32_t CPedPerception_t_HasAllAttackFlags_00417DA0(CPedPerception_t* self)
{
    uint32_t flags = self->attackFlags;
    return (flags & 0x100000) && (flags & g_AttackFlag_007D8F00) && (flags & 0x2000000);
}

// @fn 0x00494860 void(ecx)
extern "C" void CCombat_t_ClearTarget_00494860(CCombat_t* self)
{
    self->hasTarget = 0;
    self->lineOfFireChecked = 0;
}

// @fn 0x004948D0 eax(ecx)
extern "C" int32_t CCombat_t_IsTargetCloseAndFacing_004948D0(CCombat_t* self)
{
    return self->targetDistance < 2.5f && AT(float, PerceptionOf(PedOf(self)), 0x118) < 20.0f;
}

// @fn 0x00494910 eax(ecx)
extern "C" int32_t CCombat_t_IsTargetWithinMeleeRange_00494910(CCombat_t* self)
{
    return self->targetDistance < 2.5f;
}

// @fn 0x00494AC0 eax(ecx)
extern "C" int32_t CCombat_t_HasReachedWantedCombo_00494AC0(CCombat_t* self)
{
    return self->wantedCombo != 0 && PedOf(self)->m_pTorsoAnim->comboStep == self->wantedCombo;
}

// Lets at most two peds attack at once. A slot is free again 10 seconds after it was taken,
// or when its time lies in the future (the clock was reset).
// @fn 0x00494B70 al(s0)
extern "C" bool RequestAttackSlot_00494B70(CAutoPed* ped)
{
    float now = AiTimeSeconds();
    for (int32_t i = 0; i < NUM_ATTACK_SLOTS; i++) {
        if (g_AttackSlotPeds_006EAEB4[i] == ped) {
            return true;
        }
        if (g_AttackSlotTimes_006EAEBC[i] > now) {
            g_AttackSlotPeds_006EAEB4[i] = nullptr;
            g_AttackSlotTimes_006EAEBC[i] = 0.0f;
        }
        if (!g_AttackSlotPeds_006EAEB4[i] || (float)(g_AttackSlotTimes_006EAEBC[i] + 10.0) < now) {
            g_AttackSlotPeds_006EAEB4[i] = ped;
            g_AttackSlotTimes_006EAEBC[i] = now;
            return true;
        }
    }
    return false;
}

// Asks for a reload when less than two thirds of the clip are left.
// @fn 0x00494C30 void(ecx)
extern "C" void CCombat_t_CheckNeedsReload_00494C30(CCombat_t* self)
{
    if (ClipRatio(self) < 0.666f) {
        self->needsReload = 1;
    }
}

// @fn 0x00494CB0 eax(ecx)
extern "C" int32_t CCombat_t_IsClipNearlyEmpty_00494CB0(CCombat_t* self)
{
    return ClipRatio(self) <= 0.15f;
}

// @fn 0x007CF600 void(ecx)
extern "C" void CCombat_t_CheckClipNearlyEmpty_007CF600(CCombat_t* self)
{
    if (CCombat_t_IsClipNearlyEmpty_00494CB0(self)) {
        self->needsReload = 1;
    }
}

// The aim spread at a distance, interpolated between the near, middle and far points.
// @fn 0x00494D50 st0(ecx,s0)
extern "C" float CCombat_t_GetAimSpread_00494D50(CCombat_t* self, float distance)
{
    if (self->nearDistance > distance) {
        return self->nearSpread;
    }
    if (self->midDistance > distance) {
        return (float)(((double)self->midSpread - self->nearSpread) * ((double)distance - self->nearDistance)
                           / ((double)self->midDistance - self->nearDistance)
                       + self->nearSpread);
    }
    if (self->farDistance > distance) {
        return (float)(((double)self->farSpread - self->midSpread) * ((double)distance - self->midDistance)
                           / ((double)self->farDistance - self->midDistance)
                       + self->midSpread);
    }
    return self->farSpread;
}

// Stores the spread of the distance's range in the ped's condition, without interpolating.
// @fn 0x00494E20 void(ecx,s0)
extern "C" void CCombat_t_SetSpreadForDistance_00494E20(CCombat_t* self, float distance)
{
    if (distance < 0.0f) {
        return;
    }
    float spread;
    if (self->nearDistance > distance) {
        spread = 100.0f;
    } else if (self->midDistance > distance) {
        spread = self->nearSpread;
    } else if (self->farDistance > distance) {
        spread = self->midSpread;
    } else {
        spread = self->farSpread;
    }
    ConditionOf(PedOf(self))->aimSpread = spread;
}

// Draws the pause before the next burst: next to none within 3 m, else the ped's own range
// (-1 when not set) or that of the weapon.
// @fn 0x00494EA0 void(ecx)
extern "C" void CCombat_t_RandomizeBurstDelay_00494EA0(CCombat_t* self)
{
    PedCondition_t* condition = ConditionOf(PedOf(self));
    float shortest;
    float longest;
    if (self->targetDistance < 3.0f) {
        shortest = 0.0f;
        longest = 0.1f;
    } else if (condition->burstDelayMin == -1.0f || condition->burstDelayMax == -1.0f) {
        CGunPerception_GetBurstDelayByWeapon_004A6610(GunPerceptionOf(self), &shortest, &longest);
    } else {
        shortest = condition->burstDelayMin;
        longest = condition->burstDelayMax;
    }
    if (AT(int32_t, self, 0x1F4) != 0) {
        shortest = (float)((double)shortest * 1.2f);
        longest = (float)((double)longest * 1.2f);
    }
    self->burstDelay = RandomFloatInRange_0057DC70(shortest, longest);
}

// Draws the length of the next burst from the ped's own range (-1 when not set) or the weapon's.
// @fn 0x00494F60 void(ecx)
extern "C" void CCombat_t_RandomizeFireDuration_00494F60(CCombat_t* self)
{
    PedCondition_t* condition = ConditionOf(PedOf(self));
    float shortest;
    float longest;
    if (condition->burstDurationMin == -1.0f || condition->burstDurationMax == -1.0f) {
        CGunPerception_GetBurstDurationByWeapon_004A6510(GunPerceptionOf(self), &shortest, &longest);
    } else {
        shortest = condition->burstDurationMin;
        longest = condition->burstDurationMax;
    }
    self->fireDuration = RandomFloatInRange_0057DC70(shortest, longest);
}

// Starts the quick or hard attack that leads from the current combo step to the wanted combo.
// Returns 0 when there is none; an attack that is already under way counts as success.
// @fn 0x00494FF0 eax(ecx)
extern "C" int32_t CCombat_t_UpdateComboInput_00494FF0(CCombat_t* self)
{
    if (self->fireOrQuickAttack || self->hardAttack) {
        return 1;
    }

    int32_t step = PedOf(self)->m_pTorsoAnim->comboStep;
    bool quick = false;
    bool hard = false;
    switch (self->wantedCombo) {
    case 1:
        quick = step == 0;
        break;
    case 2:
        hard = step == 0;
        break;
    case 3:
        quick = step == 0 || step == 1;
        break;
    case 4:
        quick = step == 0;
        hard = step == 1;
        break;
    case 5:
        quick = step == 0 || step == 1 || step == 3;
        break;
    case 6:
        quick = step == 0 || step == 1;
        hard = step == 3;
        break;
    }

    if (quick) {
        self->fireStartTime = GetGameTimeSeconds_00414DA0();
        self->fireDuration = 0.15f;
        return 1;
    }
    if (hard) {
        self->hardStartTime = GetGameTimeSeconds_00414DA0();
        self->hardDuration = 0.15f;
        return 1;
    }
    return 0;
}

// @fn 0x004950C0 eax(ecx)
extern "C" int32_t CCombat_t_GetQuickAttackInput_004950C0(CCombat_t* self)
{
    if (AiTimeSeconds() >= self->quickInputTime) {
        return self->fireOrQuickAttack;
    }
    return 0;
}

// @fn 0x00495100 eax(ecx)
extern "C" int32_t CCombat_t_GetHardAttackInput_00495100(CCombat_t* self)
{
    if (AiTimeSeconds() >= self->hardInputTime) {
        return self->hardAttack;
    }
    return 0;
}

// @fn 0x00495250 void(ecx)
extern "C" void CCombat_t_FireNow_00495250(CCombat_t* self)
{
    self->fireOrQuickAttack = 1;
    self->fireStartTime = AiTimeSeconds();
    self->fireDuration = 0.05f;
    self->burstDelay = 1.0f;
}

// @fn 0x004952A0 void(ecx)
extern "C" void CCombat_t_MarkFired_004952A0(CCombat_t* self)
{
    self->nextFireTime = AiTimeSeconds();
}

// The up to date world matrix of a held item's frame at +230, or null without one.
// @fn 0x007CF630 eax(ecx)
extern "C" Matrix* GetFrameMatrixAt230_007CF630(CCollectable* self)
{
    Frame_t* frame = AT(Frame_t*, self, 0x230);
    if (!frame) {
        return nullptr;
    }
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// Whether the held item is a weapon whose class fits what the ped is armed with: classes 0
// and 1 are melee weapons, 3 is a gun.
// @fn 0x007CF680 eax(ecx)
extern "C" int32_t CCombat_t_CanTargetWithWeapon_007CF680(CCombat_t* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self));
    if ((AT(uint32_t, item, 0x70) & 0x3001) != 0x3001) {
        return 0;
    }
    CWeapon* weapon = AT(CWeapon*, item, 0x204);
    if (CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1) {
        if (ArmedWith(PedOf(self)) & ARMED_MELEE) {
            return 1;
        }
    }
    return CWeapon_GetClass_00603490(weapon) == 3 && (ArmedWith(PedOf(self)) & ARMED_GUN);
}

// @fn 0x00496070 eax(ecx)
extern "C" int32_t CCombat_t_HasGun_00496070(CCombat_t* self)
{
    return (ArmedWith(PedOf(self)) & ARMED_GUN) != 0;
}

// Whether another ped of the melee group has perception flag 0x10000 while this one has not.
// @fn 0x00437E20 eax(ecx)
extern "C" int32_t CCombat_t_IsOtherHunterFlagged_00437E20(CCombat_t* self)
{
    if (PerceptionOf(PedOf(self))->bodyFlags & 0x10000) {
        return 0;
    }
    // The list's own cursor always points at the node after the current one.
    PtrListNode_t* node = g_MeleePeds_006EAE70.head;
    g_MeleePeds_006EAE70.cursor = node;
    while (node) {
        CAutoPed* ped = (CAutoPed*)node->data;
        node = node->next;
        g_MeleePeds_006EAE70.cursor = node;
        if (!ped) {
            break;
        }
        if (ped != self->ped && (PerceptionOf(ped)->bodyFlags & 0x10000)) {
            return 1;
        }
    }
    return 0;
}

// Bug in the original: a null position clears the target and is then read all the same.
// @fn 0x00496B00 void(ecx,s0)
extern "C" void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, Vec3* position)
{
    if (!position) {
        CCombat_t_ClearTarget_00494860(self);
    }
    CNavPoint target;
    target.vtable = (void**)vt_CNavPoint_0063E214;
    target.m_pos.x = position->x;
    target.m_pos.y = position->y;
    target.m_pos.z = position->z;
    AT(float, &target, 0x10) = 0.0f;
    target.type = NAVPOINT_POSITION;
    target.reference = position;
    CCombat_t_SetTarget_00496090(self, &target);
}

// @fn 0x007CF840 void(ecx,s0)
extern "C" void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target)
{
    CNavPoint point;
    CNavPoint_CNavPointPed_0049D060(&point, target);
    CCombat_t_SetTarget_00496090(self, &point);
}

// ---- Squad formations ----

// @fn 0x00497DE0 eax(ecx,s0:b)
extern "C" CFormationPoint* CFormationPoint_ScalarDeletingDestructor_00497DE0(CFormationPoint* self, uint8_t flags)
{
    self->vtable = (void**)vt_CFormationPoint_0065932C;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

static CFormationPoint* FormationSlots(CFormationController* self)
{
    return &AT(CFormationPoint, self, 0x15C);
}

// @fn 0x00497E00 void(ecx)
extern "C" void CFormationController_Destructor_CFormationController_00497E00(CFormationController* self)
{
    self->vtable = (void**)vt_CFormationController_00659334;
    for (int32_t i = NUM_FORMATION_SLOTS - 1; i >= 0; i--) {
        FormationSlots(self)[i].vtable = (void**)vt_CFormationPoint_0065932C;
    }
    AT(CNavPoint, self, 0x20).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x04).vtable = (void**)vt_CNavPoint_0063E214;
}

// Puts the leader in its slot and sends it on to where it was going already.
// @fn 0x00497E30 void(ecx,s0)
extern "C" void CFormationController_SetLeader_00497E30(CFormationController* self, CAutoPed* leader)
{
    leader->squadController->inFormation = 1;
    CFormationPoint* slot = &FormationSlots(self)[self->leaderIndex];
    slot->occupied = 1;
    slot->ped_40 = leader;
    slot->distanceSquared = 0.0f;

    CNavTactics* navigation = (CNavTactics*)leader->navigation;
    void* node = navigation->m_destType == NAVPOINT_NONE ? nullptr : navigation->m_pDestTarget;
    CNavPoint destination;
    CNavPoint_CNavPointNode_0049D030(&destination, node);
    Vec3* position = &AT(Vec3, leader->navigation, 0xE8);
    CSquadController_SetFormationTargets_004A0E90(leader->squadController, &destination, position, position);
}

// Links the slots of a row towards the leader's slot: those before it to the next one, those
// after it to the previous one, and the leader's slot to itself.
// @fn 0x00497EC0 void(s0,s1)
extern "C" void BuildRowLinks_00497EC0(int32_t numBefore, int32_t numAfter)
{
    for (int32_t i = 0; i < numBefore; i++) {
        g_FormationLinks_006EAEFC[i] = i + 1;
    }
    for (int32_t i = numBefore + numAfter; i > numBefore; i--) {
        g_FormationLinks_006EAEFC[i] = i - 1;
    }
    g_FormationLinks_006EAEFC[numBefore] = numBefore;
}
