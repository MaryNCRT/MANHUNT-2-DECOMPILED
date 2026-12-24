// CPedActMeleeCombat: hand to hand fights of AI peds. The constructor and start of the act, the
// group's shared plan (one ped leads, the others hang back or follow), and the functions that
// enter and update most of its states.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum PedActType { ACT_INTERCEPT = 4, ACT_MELEE_COMBAT = 0x0F };

enum MeleeState {
    MELEE_INTERCEPT = 0,
    MELEE_APPROACH = 1,
    MELEE_INTERCEPT_ARMED = 2,
    MELEE_COVER_WAIT = 4,
    MELEE_ORBIT = 7,
    MELEE_STATE_0D = 0x0D,
    MELEE_ORBIT_WAIT = 0x0E,
    MELEE_STATE_0F = 0x0F,
    MELEE_STATE_12 = 0x12,
    MELEE_NONE = 0x17,
};

enum NavPointType { NAVPOINT_PED = 0, NAVPOINT_NONE = 6 };

// CPedActCoverSeek::m_state
enum CoverSeekState { COVERSEEK_FAILED = 4, COVERSEEK_IN_COVER = 5 };  // (?)

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_WANTS_COVER = 0x80;
// CItemPerception::flags
static const uint32_t ARMED_GUN = 1;
// CRelativePerception_t::flags
static const uint32_t TARGET_FLAG_8000 = 0x8000;
static const uint32_t TARGET_FLAG_10000 = 0x10000;

// Distance at which a ped can hit its target.
static const float MELEE_REACH = 1.8f;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActIntercept_0063E21C[];
extern uint8_t vt_CPedActMeleeCombat_0063E598[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

// The plan of the group that fights the same target.
extern int32_t g_LeaderTargetHealth_006EAE40;
extern int32_t g_LeaderAttacking_006EAE44;
extern int32_t g_TargetFleeing_006EAE48;
extern CAutoPed* g_GroupLeader_006EAE4C;
extern int32_t g_GroupBacksOff_006EAE50;
extern float g_LeaderTimeout_006EAE54;
extern float g_CoverWaitEnd_006EAE58;
extern int32_t g_State0ETaken_006EAE5C;
extern Vec4 g_GroupCentre_006EAE60;
extern PtrList_t g_MeleePeds_006EAE70;
extern PtrList_t g_ApproachingPeds_006EAE80;
extern PtrList_t g_FindSpacePeds_006EAE90;

void* Mem_Alloc_00580ED0(uint32_t size);
float RandomFloatInRange_0057DC70(float low, float high);
float GetGameTimeSeconds_00414DA0();
word_t ReturnZero_004E08D0();
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
void Vec3_Negate_0060D8C0(void* out, const void* v);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);

void* CPedAct_Ctor_00474350(CPedAct* self, CAutoPed* ped);
CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
PedCondition_t* CPedAct_GetPedCondition_00474310(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);

CPedActCoverSeek* CPedActCoverSeek_CPedActCoverSeek_0047E0E0(CPedActCoverSeek* self, CAutoPed* ped);
CPedActHide* CPedActHide_CPedActHide_0047ECC0(CPedActHide* self, CAutoPed* ped);
CPedActEvade* CPedActEvade_CPedActEvade_0047E650(CPedActEvade* self, CAutoPed* ped);
CPedActOrbit* CPedActOrbit_CPedActOrbit_00451F40(CPedActOrbit* self, CAutoPed* ped);
CPedActGo* CPedActGo_Ctor_00474B60(CPedActGo* self, CAutoPed* ped);
CPedActFindSpace* CPedActFindSpace_CPedActFindSpace_00477420(CPedActFindSpace* self, CAutoPed* ped);
CPedActGoto* CPedActGoto_CPedActGoto_00477F40(CPedActGoto* self, CAutoPed* ped);
int32_t CPedActCoverSeek_IsGoSettled_0047D610(CPedActCoverSeek* self);

void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t spread);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);
CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavTactics_GoToPed_0049DA10(CNavTactics* self, CAutoPed* ped, const Vec3* position);
void* CNavTactics_FindNodeB_0049E5A0(CNavTactics* self, CNavPoint* target, PtrList_t* excluded);
float CNavTactics_ChaseTarget_0049F730(CNavTactics* self, CAutoPed* target);

CWeapon* CCharacter_GetCurrentWeapon_004F6700(CPed* self);
float CWeapon_GetShotRange_00603720(CWeapon* self);
bool CPed_IsCrawling_0042E11D(CPed* self);
int32_t PedCondition_t_GetHealthPercent_00474070(PedCondition_t* self);
int32_t CMeleeTraits_RollChance12C_0046E8E0(CMeleeTraits* self);
int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
int32_t CCombat_t_UpdateLineOfFire_0041E223(CCombat_t* self);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);

int32_t IsTargetThreatening_0047C910(CAutoPed* ped);
int32_t IsTargetGettingAway_0047C9F0(CAutoPed* ped);
int32_t IsFacingTarget_0047CBA0(CAutoPed* ped);
int32_t IsTargetAimingAtPed_0047CD20(CAutoPed* ped);
int32_t IsGunTargetAiming_007CD0C0(CAutoPed* ped);
int32_t AreEnoughAttackersCloser_0047D190(CAutoPed* ped, PtrList_t* attackers, uint32_t enough);

void CPedActMeleeCombat_TryBecomeLeader_00485010(CPedActMeleeCombat* self);
void CPedActMeleeCombat_ExitState_007CD2C0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterState15_004860D0(CPedActMeleeCombat* self, void* node);
void CPedActMeleeCombat_EnterDelay_00486150(CPedActMeleeCombat* self, float seconds, void* callback);
void CPedActMeleeCombat_EnterState11_004863C0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterHide_004867E0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterCoverSeek_00486830(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterFindSpace_00486FC0(CPedActMeleeCombat* self);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x004E08D0 eax()
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474310 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x0047E0E0 eax(ecx,s0)
// @abi 0x0047ECC0 eax(ecx,s0)
// @abi 0x0047E650 eax(ecx,s0)
// @abi 0x00451F40 eax(ecx,s0)
// @abi 0x00474B60 eax(ecx,s0)
// @abi 0x00477420 eax(ecx,s0)
// @abi 0x00477F40 eax(ecx,s0)
// @abi 0x0047D610 eax(ecx)
// @abi 0x00499D60 void(ecx,s0)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049DA10 void(ecx,s0,s1)
// @abi 0x0049E5A0 eax(ecx,s0,s1)
// @abi 0x0049F730 st0(ecx,s0)
// @abi 0x004F6700 eax(ecx)
// @abi 0x00603720 st0(ecx)
// @abi 0x0042E11D al(ecx)
// @abi 0x00474070 eax(ecx)
// @abi 0x0046E8E0 eax(ecx)
// @abi 0x00496070 eax(ecx)
// @abi 0x0041E223 eax(ecx)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x0047C910 eax(s0)
// @abi 0x0047C9F0 eax(s0)
// @abi 0x0047CBA0 eax(s0)
// @abi 0x0047CD20 eax(s0)
// @abi 0x007CD0C0 eax(s0)
// @abi 0x0047D190 eax(s0,s1,s2)
// @abi 0x00485010 void(ecx)
// @abi 0x007CD2C0 void(ecx)
// @abi 0x004860D0 void(ecx,s0)
// @abi 0x00486150 void(ecx,s0,s1)
// @abi 0x004863C0 void(ecx)
// @abi 0x004867E0 void(ecx)
// @abi 0x00486830 void(ecx)
// @abi 0x00486FC0 void(ecx)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static void StopSubAct(CPedActMeleeCombat* self)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
    }
}

// Leaves the current state, stores the new one and stops the current sub act.
static void ChangeState(CPedActMeleeCombat* self, int32_t state)
{
    CPedActMeleeCombat_ExitState_007CD2C0(self);
    self->m_state = state;
    StopSubAct(self);
}

static void StopNavigation(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, (const Vec4*)nullptr);  // no direction to face
}

static PedCondition_t* ConditionOf(CAutoPed* ped)
{
    return (PedCondition_t*)ped->aiTimers;
}

// Where a ped's navigation thinks it is: a position and an unused fourth word.
static const Vec4* PositionOf(CAutoPed* ped)
{
    return (const Vec4*)&((CNavTactics*)ped->navigation)->m_posPos;
}

static void AimAtTarget(CPedActMeleeCombat* self)
{
    CAutoPed* target = self->m_pPed->target;
    CCombat_t_SetTargetPed_007CF840(CPedAct_GetPedMovement_00474300(self), target);
}

static float TargetDistance(CPedActMeleeCombat* self)
{
    return CPedAct_GetPedPerception_00474320(self)->targetInfo.distance;
}

static uint32_t TargetFlags(CPedActMeleeCombat* self)
{
    return CPedAct_GetPedPerception_00474320(self)->targetInfo.flags;
}

// List iteration through the list's own cursor.
static CAutoPed* NextPed(PtrList_t& list)
{
    PtrListNode_t* node = list.cursor;
    if (!node) {
        return nullptr;
    }
    list.cursor = node->next;
    return (CAutoPed*)node->data;
}

static CAutoPed* FirstPed(PtrList_t& list)
{
    list.cursor = list.head;
    return NextPed(list);
}

static void ClearNavPoint(CNavPoint* point)
{
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->m_pos = {0.0f, 0.0f, 0.0f};
    point->posW = 0.0f;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// How closely the ped's motion follows a target. Each distance is set through its own call.
static void SetFollowDistances(CPedActMeleeCombat* self, float arriveRadius, float nearDistance, float distance4C, float distance54)
{
    CPedMotion_SetArriveRadius_00499D60(CPedAct_GetPedMotion_004742E0(self), arriveRadius);
    CPedMotion* motion = CPedAct_GetPedMotion_004742E0(self);
    motion->runDistance = nearDistance;
    AT(float, motion, 0x54) = (float)(nearDistance + 1.0);
    AT(float, CPedAct_GetPedMotion_004742E0(self), 0x4C) = distance4C;
    CPedAct_GetPedMotion_004742E0(self)->departRadius = nearDistance;
    AT(float, CPedAct_GetPedMotion_004742E0(self), 0x54) = distance54;
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
}

static void RunUpright(CPedActMeleeCombat* self)
{
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;
}

// ---- Construction ----

// @fn 0x004853C0 eax(ecx,s0)
extern "C" CPedActMeleeCombat* CPedActMeleeCombat_CPedActMeleeCombat_004853C0(CPedActMeleeCombat* self, CAutoPed* ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActMeleeCombat_0063E598;
    ClearNavPoint(&AT(CNavPoint, self, 0x70));
    ClearNavPoint(&AT(CNavPoint, self, 0x8C));  // m_homePos, m_homeType, m_homePtr

    void* memory = Mem_Alloc_00580ED0(sizeof(CPedActCoverSeek));
    self->m_pCoverSeek = memory ? CPedActCoverSeek_CPedActCoverSeek_0047E0E0((CPedActCoverSeek*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActHide));
    self->m_pHide = memory ? CPedActHide_CPedActHide_0047ECC0((CPedActHide*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActEvade));
    self->m_pEvade = memory ? CPedActEvade_CPedActEvade_0047E650((CPedActEvade*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActOrbit));
    self->m_pOrbit = memory ? CPedActOrbit_CPedActOrbit_00451F40((CPedActOrbit*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActGo));
    self->m_pGo = memory ? CPedActGo_Ctor_00474B60((CPedActGo*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActFindSpace));
    self->m_pFindSpace = memory ? CPedActFindSpace_CPedActFindSpace_00477420((CPedActFindSpace*)memory, ped) : nullptr;

    CPedActIntercept* intercept = (CPedActIntercept*)Mem_Alloc_00580ED0(sizeof(CPedActIntercept));
    if (intercept) {
        CPedActGoto_CPedActGoto_00477F40(intercept, ped);
        intercept->vtable = (void**)vt_CPedActIntercept_0063E21C;
        intercept->m_type = ACT_INTERCEPT;
    }
    self->m_pIntercept = intercept;
    self->m_type = ACT_MELEE_COMBAT;
    return self;
}

// ---- The group ----

// The average position of the peds that approach the target or look for space around it, or the
// ped's own position when there are none.
// @fn 0x00485B20 void(ecx,s0)
extern "C" void CPedActMeleeCombat_GetGroupCentre_00485B20(CPedActMeleeCombat* self, Vec4* centre)
{
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t count = 0;
    for (CAutoPed* ped = FirstPed(g_FindSpacePeds_006EAE90); ped; ped = NextPed(g_FindSpacePeds_006EAE90)) {
        Vec3_Add_0060D800(&sum, &sum, PositionOf(ped));
        count++;
    }
    for (CAutoPed* ped = FirstPed(g_ApproachingPeds_006EAE80); ped; ped = NextPed(g_ApproachingPeds_006EAE80)) {
        Vec3_Add_0060D800(&sum, &sum, PositionOf(ped));
        count++;
    }
    if (count == 0) {
        *centre = *PositionOf(self->m_pPed);
        return;
    }
    Vec3_Scale_0060D860(centre, &sum, (float)(1.0 / count));
}

// Whether another melee fighter is within the given distance of this ped's target.
// @fn 0x00485C90 eax(ecx,s0)
extern "C" int32_t CPedActMeleeCombat_IsAllyNearTarget_00485C90(CPedActMeleeCombat* self, float distance)
{
    for (CAutoPed* ped = FirstPed(g_MeleePeds_006EAE70); ped; ped = NextPed(g_MeleePeds_006EAE70)) {
        if (ped == self->m_pPed) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, PositionOf(ped), PositionOf(self->m_pPed->target));
        if (Vec3_Length_0060DA40(&offset) < distance) {
            return 1;
        }
    }
    return 0;
}

// Notes whether the target runs away from the group: it is out of reach (or its flag 10000 is
// set), its body flags 600 are set and it moves away from the group's centre.
// @fn 0x00485DB0 void(ecx)
extern "C" void CPedActMeleeCombat_UpdateTargetFleeing_00485DB0(CPedActMeleeCombat* self)
{
    if (TargetDistance(self) > MELEE_REACH || (TargetFlags(self) & TARGET_FLAG_10000)) {
        if (((CPedPerception_t*)self->m_pPed->target->perception)->bodyFlags & 0x600) {
            Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
            CPedActMeleeCombat_GetGroupCentre_00485B20(self, &centre);
            Vec4 toCentre = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&toCentre, &centre, PositionOf(self->m_pPed->target));
            if (Vec3_Dot_0060D8E0(&toCentre, self->m_pPed->target->moveVelocity) < 0.0f) {
                g_TargetFleeing_006EAE48 = 1;
                return;
            }
        }
    }
    g_TargetFleeing_006EAE48 = 0;
}

// Runs the group's plan. The leader watches for a fleeing target, gives up the lead after 15
// seconds of that, and makes the group back off once it has taken more than 5 percent of the
// target's health. Returns 1 when this ped should back off; the others do so while they are
// within 14 of the group's centre. No tactics against a target with a gun.
// @fn 0x00485EB0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateGroupTactics_00485EB0(CPedActMeleeCombat* self)
{
    if (CCombat_t_HasGun_00496070((CCombat_t*)self->m_pPed->target->m_pAim)) {
        return 0;
    }
    CPedActMeleeCombat_TryBecomeLeader_00485010(self);

    if (g_GroupLeader_006EAE4C == self->m_pPed) {
        int32_t wasFleeing = g_TargetFleeing_006EAE48;
        CPedActMeleeCombat_UpdateTargetFleeing_00485DB0(self);
        if (g_TargetFleeing_006EAE48 && !wasFleeing) {
            g_LeaderTimeout_006EAE54 = (float)(GetGameTimeSeconds_00414DA0() + 15.0);
            CPedActMeleeCombat_GetGroupCentre_00485B20(self, &g_GroupCentre_006EAE60);
        }
        if (!g_TargetFleeing_006EAE48) {
            return 0;
        }
        g_LeaderAttacking_006EAE44 = 0;
        if (AiTimeSeconds() > g_LeaderTimeout_006EAE54) {
            g_GroupBacksOff_006EAE50 = 0;
            g_GroupLeader_006EAE4C = nullptr;
        }
        int32_t healthLimit = g_LeaderTargetHealth_006EAE40 - 5;
        if (healthLimit > PedCondition_t_GetHealthPercent_00474070(ConditionOf(self->m_pPed->target))) {
            g_GroupBacksOff_006EAE50 = 1;
            return 1;
        }
        return 0;
    }

    if (g_GroupBacksOff_006EAE50) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &g_GroupCentre_006EAE60, PositionOf(self->m_pPed));
        if (Vec3_Length_0060DA40(&offset) < 14.0f) {
            return 1;
        }
    }
    return 0;
}

// ---- Entering states ----

// Stands at walking pace for up to 3 seconds; a draw of 1.5 or less means no wait at all.
// @fn 0x004861E0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterState0F_004861E0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_STATE_0F) {
        return;
    }
    ChangeState(self, MELEE_STATE_0F);
    CNavPoint target;  // not used
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    self->subAct = nullptr;
    StopNavigation(self);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
    float wait = RandomFloatInRange_0057DC70(0.5f, 3.0f);
    if (wait > 1.5f) {
        self->m_state0FEnd = wait + AiTimeSeconds();
    } else {
        self->m_state0FEnd = AiTimeSeconds();
    }
}

// Once the orbit act has settled: moves on to state 0F or 11, the latter after up to 4 seconds.
// @fn 0x00486560 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateOrbit_00486560(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    CNavPoint target;  // not used
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    CPedPerception_t* perception = CPedAct_GetPedPerception_00474320(self);
    if (self->m_pOrbit->m_state != 0) {
        return 0;
    }
    if (perception->targetInfo.distance > MELEE_REACH
        && CMeleeTraits_RollChance12C_0046E8E0(&g_MeleeTraits_006E7B80[CPedAct_GetPedCondition_00474310(self)->meleeTraitIndex])) {
        CPedActMeleeCombat_EnterState0F_004861E0(self);
    } else {
        float wait = RandomFloatInRange_0057DC70(0.0f, 4.0f);
        if (wait > 1.0f) {
            CPedActMeleeCombat_EnterDelay_00486150(self, wait, (void*)CPedActMeleeCombat_EnterState11_004863C0);
        } else {
            CPedActMeleeCombat_EnterState11_004863C0(self);
        }
    }
    AT(float, self, 0x30) = (float)(AiTimeSeconds() + 9.0);
    return 0;
}

// Stands still for 4 to 7 seconds. Three times in ten, or when the condition's word 68 is 1,
// there is no wait.
// @fn 0x00486660 void(ecx)
extern "C" void CPedActMeleeCombat_EnterState0D_00486660(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_STATE_0D) {
        return;
    }
    ChangeState(self, MELEE_STATE_0D);
    self->subAct = nullptr;
    StopNavigation(self);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    if (RandomFloatInRange_0057DC70(0.0f, 10.0f) < 3.0f || AT(int32_t, CPedAct_GetPedCondition_00474310(self), 0x68) == 1) {
        self->m_waitEnd = 0.0f;
        return;
    }
    float now = AiTimeSeconds();
    self->m_waitEnd = RandomFloatInRange_0057DC70(4.0f, 7.0f) + now;
}

// Runs up to the target until it is in reach of the ped's weapon.
// @fn 0x004868C0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterApproach_004868C0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_APPROACH) {
        return;
    }
    ChangeState(self, MELEE_APPROACH);
    self->subAct = nullptr;
    CAutoPed* target = self->m_pPed->target;
    CNavTactics_GoToPed_0049DA10(CPedAct_GetPedNavigation_004742D0(self), target, nullptr);

    CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(self->m_pPed);
    float range = (float)((double)CWeapon_GetShotRange_00603720(weapon) + 0.2f);
    SetFollowDistances(self, range, (float)((double)range + 0.1f), (float)((double)range + 0.2f), (float)(range + 2.0));
    RunUpright(self);
    PtrList_t_PushFront_00556F10(&g_ApproachingPeds_006EAE80, self->m_pPed);
}

// Runs to where the target will be, watching it.
// @fn 0x00486A00 void(ecx)
extern "C" void CPedActMeleeCombat_EnterIntercept_00486A00(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_INTERCEPT) {
        return;
    }
    ChangeState(self, MELEE_INTERCEPT);
    self->subAct = self->m_pIntercept;
    CallThis<void>(VFUNC(self->m_pIntercept, 0x18), self->m_pIntercept, self->m_pPed->target);

    CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(self->m_pPed);
    float range = (float)((double)CWeapon_GetShotRange_00603720(weapon) + 0.1f);
    SetFollowDistances(self, range, (float)((double)range + 0.1f), (float)((double)range + 0.2f), (float)(range + 1.0));
    RunUpright(self);
    AimAtTarget(self);
}

// The same against an armed target. Its time limit is longer after a delay state (12) or when
// the search for cover has ended.
// @fn 0x00486B50 void(ecx)
extern "C" void CPedActMeleeCombat_EnterInterceptArmed_00486B50(CPedActMeleeCombat* self)
{
    CPedActCoverSeek* coverSeek = self->m_pCoverSeek;
    bool longer = self->m_state == MELEE_STATE_12
        || (self->subAct == coverSeek
            && (coverSeek->m_state == COVERSEEK_FAILED || CPedActCoverSeek_IsGoSettled_0047D610(coverSeek)));
    float now = AiTimeSeconds();
    float duration = longer ? RandomFloatInRange_0057DC70(5.0f, 15.0f) : RandomFloatInRange_0057DC70(2.0f, 5.0f);
    AT(float, self, 0x24) = duration + now;

    if (self->m_state == MELEE_INTERCEPT_ARMED) {
        return;
    }
    ChangeState(self, MELEE_INTERCEPT_ARMED);
    self->subAct = self->m_pIntercept;
    CallThis<void>(VFUNC(self->m_pIntercept, 0x18), self->m_pIntercept, self->m_pPed->target);
    SetFollowDistances(self, 1.2f, 1.5f, 1.6f, 2.0f);
    RunUpright(self);
}

// Circles the target at a distance of 2.2 to 3.2. While the ped is still busy with certain
// animations it only stores the state and tries again 0.3 seconds later.
// @fn 0x00486CC0 void(ecx)
extern "C" void CPedActMeleeCombat_EnterOrbit_00486CC0(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_ORBIT) {
        return;
    }
    CPedActMeleeCombat_ExitState_007CD2C0(self);

    int32_t bodyState = self->m_pPed->m_pBodyAnim->currentState;
    bool busy = bodyState == 0x1D || bodyState == 0x1E;
    if (!busy) {
        CPedTorsoAnim_t* torso = self->m_pPed->m_pTorsoAnim;
        int32_t state = AT(int32_t, torso, 0x88);
        int32_t requested = torso->m_requestedState;
        busy = (state >= 6 && state <= 9) || (requested >= 6 && requested <= 8);
    }
    if (busy) {
        self->m_state = MELEE_ORBIT;
        CPedActMeleeCombat_EnterDelay_00486150(self, 0.3f, (void*)CPedActMeleeCombat_EnterOrbit_00486CC0);
        return;
    }

    self->m_state = MELEE_ORBIT;
    StopSubAct(self);
    self->subAct = self->m_pOrbit;
    CallThis<void>(VFUNC(self->m_pOrbit, 0x18), self->m_pOrbit, self->m_pPed->target, 2.2f, 3.2f, 1);
    CNavPoint target;  // not used
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    float speed = RandomFloatInRange_0057DC70(0.0f, 100.0f) > 70.0f ? 0.5f : 0.75f;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = speed;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
}

// Keeps up to 4 away from the target for 1.5 to 3.5 seconds, running if the ped ran before.
// @fn 0x00486E20 void(ecx)
extern "C" void CPedActMeleeCombat_EnterOrbitWait_00486E20(CPedActMeleeCombat* self)
{
    if (self->m_state == MELEE_ORBIT_WAIT) {
        return;
    }
    ChangeState(self, MELEE_ORBIT_WAIT);
    self->subAct = self->m_pOrbit;
    CPedAct_GetPedPerception_00474320(self);  // result not used
    StopNavigation(self);
    bool wasRunning = CPedAct_GetPedMotion_004742E0(self)->m_speed_34 == 0.75f;
    CallThis<void>(VFUNC(self->m_pOrbit, 0x18), self->m_pOrbit, self->m_pPed->target, 0.0f, 4.0f, 1);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = wasRunning ? 0.75f : 0.5f;
    float now = AiTimeSeconds();
    self->m_stateEnd = RandomFloatInRange_0057DC70(1.5f, 3.5f) + now;
}

// Starts the fight: joins the list of melee fighters, resets every timer and picks the first
// state, which is updated right away.
// @fn 0x004870F0 void(ecx,s0,s1)
extern "C" void CPedActMeleeCombat_Start_004870F0(CPedActMeleeCombat* self, CAutoPed* target, int32_t isArmed)
{
    PtrList_t_PushFront_00556F10(&g_MeleePeds_006EAE70, self->m_pPed);
    AT(float, self, 0x24) = 0.0f;
    self->m_delayEnd = 0.0f;
    self->m_waitEnd = 0.0f;
    self->m_pTarget = target;
    AT(float, self, 0x30) = 0.0f;
    self->m_isArmed = isArmed;
    self->m_stateEnd = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    self->m_state0FEnd = 0.0f;
    AT(int32_t, self, 0x1C) = 0;
    AT(float, self, 0x40) = (float)(AiTimeSeconds() + 7.0);
    AT(float, self, 0x68) = 0.0f;
    SetFollowDistances(self, 1.2f, 1.25f, 1.4f, 1.4f);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;

    self->m_state = MELEE_NONE;
    CNavPoint* coverPoint = &AT(CNavPoint, self, 0x70);
    coverPoint->reference = nullptr;
    coverPoint->type = NAVPOINT_NONE;
    self->m_homeType = NAVPOINT_NONE;
    self->m_homePtr = nullptr;
    self->m_nextOrbitCheck = 0.0f;
    AT(int32_t, self, 0x50) = MELEE_NONE;
    AT(int32_t, self, 0x6C) = 0;

    // ReturnZero is a check that was compiled out (it is passed the ped), so nobody hides here.
    if (!CPedActMeleeCombat_IsAllyNearTarget_00485C90(self, 12.0f) && ReturnZero_004E08D0()) {
        CPedActMeleeCombat_EnterHide_004867E0(self);
    } else {
        AimAtTarget(self);
        if (self->m_isArmed && IsGunTargetAiming_007CD0C0(self->m_pPed)) {
            CPedActMeleeCombat_EnterCoverSeek_00486830(self);
        } else if (TargetDistance(self) < 5.0f && AreEnoughAttackersCloser_0047D190(self->m_pPed, &g_MeleePeds_006EAE70, 2)) {
            CPedActMeleeCombat_EnterFindSpace_00486FC0(self);
        } else {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
        }
    }
    CallThis<void>(VFUNC(self, 0x04), self);  // Update
}

// ---- Updating states ----

// On the way to the target: takes cover from a gun, leaves room when others are closer, and
// approaches once the target is in reach and nothing is in the way.
// @fn 0x00487630 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateIntercept_00487630(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    float distance = TargetDistance(self);
    if (!CPedActMeleeCombat_IsAllyNearTarget_00485C90(self, 12.0f) && ReturnZero_004E08D0()) {
        CPedActMeleeCombat_EnterHide_004867E0(self);
        return 0;
    }
    if (self->m_isArmed && IsGunTargetAiming_007CD0C0(self->m_pPed)) {
        CPedActMeleeCombat_EnterCoverSeek_00486830(self);
        return 0;
    }
    if (distance < 5.0f && AreEnoughAttackersCloser_0047D190(self->m_pPed, &g_MeleePeds_006EAE70, 2)
        && !CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self))) {
        CPedActMeleeCombat_EnterFindSpace_00486FC0(self);
        return 0;
    }
    if (AreEnoughAttackersCloser_0047D190(self->m_pPed, &g_MeleePeds_006EAE70, 3)) {
        // Three others are ahead: walk, unless the target has flag 8000 and is near.
        float speed = (TargetFlags(self) & TARGET_FLAG_8000) && TargetDistance(self) < 9.0f ? -1.0f : 0.5f;
        CPedAct_GetPedMotion_004742E0(self)->speedOverride = speed;
        return 0;
    }
    if (!(distance < MELEE_REACH)) {
        return 0;
    }
    if (!g_LeaderAttacking_006EAE44 && !(CPedAct_GetPedPerception_00474320(self)->items.flags & ARMED_GUN)) {
        return 0;
    }
    if ((TargetFlags(self) & TARGET_FLAG_10000)
        && !(__builtin_fabsf(CPedAct_GetPedPerception_00474320(self)->targetInfo.angleToTarget) > 0.0f)) {
        return 0;
    }
    if (!CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self)) && !IsTargetGettingAway_0047C9F0(self->m_pPed)) {
        CPedActMeleeCombat_EnterApproach_004868C0(self);
    }
    return 0;
}

// On the way to an armed target: when the time is over or the target is far, takes cover if
// aimed at. A ped that does not face the target gets 3 more seconds instead.
// @fn 0x004877F0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateInterceptArmed_004877F0(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    if (!IsFacingTarget_0047CBA0(self->m_pPed)) {
        float now = AiTimeSeconds();
        if (now > AT(float, self, 0x24)) {
            AT(float, self, 0x24) = (float)(now + 3.0);
        }
        return 0;
    }

    float distance = TargetDistance(self);
    if (!(AiTimeSeconds() > AT(float, self, 0x24)) && !(distance > 5.0f)) {
        return 0;
    }
    if (g_MeleePeds_006EAE70.count < 2 && ReturnZero_004E08D0()) {
        CPedActMeleeCombat_EnterHide_004867E0(self);
        return 0;
    }
    if (!self->m_isArmed || !IsGunTargetAiming_007CD0C0(self->m_pPed)) {
        return 0;
    }
    CNavPoint target;
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    if (CPedActCoverSeek_IsGoSettled_0047D610(self->m_pCoverSeek) && !(distance < 15.0f)) {
        return 0;
    }
    // After a failed search only try again when there is a node to go to.
    if (self->m_pCoverSeek->m_state != COVERSEEK_FAILED
        || CNavTactics_FindNodeB_0049E5A0(CPedAct_GetPedNavigation_004742D0(self), &target, nullptr)) {
        CPedActMeleeCombat_EnterCoverSeek_00486830(self);
    }
    return 0;
}

// Running to cover: once there, turns its back to where it faced and waits; goes back to the
// target when no cover can be reached; restarts the search in another mode when aimed at.
// @fn 0x00487970 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateCoverSeek_00487970(CPedActMeleeCombat* self)
{
    CPedAct_GetPedPerception_00474320(self);  // result not used
    if (self->m_pCoverSeek->m_state == COVERSEEK_IN_COVER) {
        void* frame = *(void**)self->m_pPed->clump;
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&direction, &AT(Vec4, frame, 0x60));  // the matrix's third row
        CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
        CallThis<void>(VFUNC(navigation, 0x10), navigation, &direction);
        self->m_state = MELEE_COVER_WAIT;
        return 0;
    }
    if (!CPedActCoverSeek_IsGoSettled_0047D610(self->m_pCoverSeek) && self->m_pCoverSeek->m_state != COVERSEEK_FAILED) {
        if (IsTargetAimingAtPed_0047CD20(self->m_pPed) && self->m_pCoverSeek->m_mode == 0) {
            CallThis<void>(VFUNC(self->m_pCoverSeek, 0x24), self->m_pCoverSeek, self->m_pPed->target, 1, (const Vec4*)nullptr);
        }
        return 0;
    }
    if (CPedActCoverSeek_IsGoSettled_0047D610(self->m_pCoverSeek) || self->m_pCoverSeek->m_state == COVERSEEK_FAILED) {
        CPedActMeleeCombat_EnterInterceptArmed_00486B50(self);
    }
    return 0;
}

// Crouched in cover: attacks when threatened, looks for new cover when this one is lost, and
// runs to the stored node when the wait is over.
// @fn 0x00487A50 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateCoverWait_00487A50(CPedActMeleeCombat* self)
{
    self->m_pPed->autoPedFlags |= AUTOPED_WANTS_COVER;
    AimAtTarget(self);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;
    if (IsTargetThreatening_0047C910(self->m_pPed)) {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        CPedActMeleeCombat_EnterInterceptArmed_00486B50(self);
        return 0;
    }
    if (self->m_pCoverSeek->m_state != COVERSEEK_IN_COVER) {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        CPedActMeleeCombat_EnterCoverSeek_00486830(self);
        self->m_pPed->autoPedFlags |= AUTOPED_WANTS_COVER;
        return 0;
    }
    CNavPoint* coverPoint = &AT(CNavPoint, self, 0x70);
    if (((CNavPoint*)self->m_pPed->targetNavPoint)->type != NAVPOINT_PED && coverPoint->type != NAVPOINT_NONE) {
        float waitEnd = g_CoverWaitEnd_006EAE58;
        if (GetGameTimeSeconds_00414DA0() > waitEnd) {
            CPedActMeleeCombat_EnterState15_004860D0(self, coverPoint->reference);
        }
    }
    return 0;
}

// Orbiting at a distance. The first ped to get here sets two words in its condition, the second
// one telling which of the two fighters was hit last. Goes after a target further than 7 away,
// and on to state 11 when the time is over.
// @fn 0x00487C60 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateOrbitWait_00487C60(CPedActMeleeCombat* self)
{
    if (!g_State0ETaken_006EAE5C) {
        CAutoPed* ped = self->m_pPed;
        PedCondition_t* condition = ConditionOf(ped);
        AT(int32_t, condition, 0x38) = 1;
        AT(int32_t, condition, 0x3C) = ped->target->lastHitTime < ped->lastHitTime ? 2 : 1;
        g_State0ETaken_006EAE5C = 1;
    }
    AimAtTarget(self);
    if (TargetDistance(self) > 7.0f) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        AT(int32_t, ConditionOf(self->m_pPed), 0x38) = 0;
        g_State0ETaken_006EAE5C = 0;
        AT(float, self, 0x38) = (float)(AiTimeSeconds() + 3.0);
        return 0;
    }
    if (AiTimeSeconds() < self->m_stateEnd || (self->m_pPed->target->pedFlags & 0x80000) || self->m_pOrbit->m_state != 0) {
        return 0;
    }
    g_State0ETaken_006EAE5C = 0;
    CPedActMeleeCombat_EnterState11_004863C0(self);
    AT(int32_t, ConditionOf(self->m_pPed), 0x38) = 0;
    AT(float, self, 0x38) = (float)(GetGameTimeSeconds_00414DA0() + 1.5);
    return 0;
}

// Waiting for room near the target. Goes after it when it is far or fewer others are closer.
// Each time the timer is over and the target, or the target's own target, was hit in the last
// half second, sets the two words in the ped's condition for 4 to 8 seconds.
// @fn 0x00487E20 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateFindSpace_00487E20(CPedActMeleeCombat* self)
{
    float distance = TargetDistance(self);
    if (!CPed_IsCrawling_0042E11D(self->m_pTarget)) {
        if (distance > 7.0f || !AreEnoughAttackersCloser_0047D190(self->m_pPed, &g_MeleePeds_006EAE70, 2)) {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
        }
    }
    if (!(AiTimeSeconds() > self->m_stateEnd)) {
        return 0;
    }
    AT(int32_t, CPedAct_GetPedCondition_00474310(self), 0x38) = 0;
    if (g_State0ETaken_006EAE5C) {
        return 0;
    }

    CAutoPed* target = self->m_pPed->target;
    if (AiTimeSeconds() - 0.5 < target->lastHitTime) {
        PedCondition_t* condition = CPedAct_GetPedCondition_00474310(self);
        AT(int32_t, condition, 0x38) = 1;
        AT(int32_t, condition, 0x3C) = 1;
        float now = AiTimeSeconds();
        self->m_stateEnd = RandomFloatInRange_0057DC70(4.0f, 8.0f) + now;
        return 0;
    }
    CAutoPed* opponent = target->target;
    if (opponent) {
        float hitTime = opponent->lastHitTime;
        if (GetGameTimeSeconds_00414DA0() - 0.5 < hitTime) {
            PedCondition_t* condition = CPedAct_GetPedCondition_00474310(self);
            AT(int32_t, condition, 0x38) = 1;
            AT(int32_t, condition, 0x3C) = 2;
            float duration = RandomFloatInRange_0057DC70(4.0f, 8.0f);
            self->m_stateEnd = GetGameTimeSeconds_00414DA0() + duration;
        }
    }
    return 0;
}

// Chases the target. In reach, or when it gets further than 4.5 away, goes back to
// intercepting it, in reach with a delay of up to a second.
// @fn 0x004886A0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState11_004886A0(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    if (TargetDistance(self) > 4.5f) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        return 0;
    }
    if (TargetDistance(self) < MELEE_REACH) {
        float wait = RandomFloatInRange_0057DC70(0.2f, 1.0f);
        if (wait > 0.6f) {
            CPedActMeleeCombat_EnterDelay_00486150(self, wait, (void*)CPedActMeleeCombat_EnterIntercept_00486A00);
        } else {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
        }
        return 0;
    }
    CAutoPed* target = self->m_pPed->target;
    CNavTactics_ChaseTarget_0049F730(CPedAct_GetPedNavigation_004742D0(self), target);
    return 0;
}
