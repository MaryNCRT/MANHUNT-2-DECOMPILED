// Melee fights of AI peds, second part: the update of CPedActMeleeCombat with its approach, stance and
// circle states, the start of the blind melee act, and the parts of CCombat_t that judge the target's
// attack and spread the aim.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum MeleeState {
    MELEE_INTERCEPT = 0,
    MELEE_APPROACH = 1,
    MELEE_INTERCEPT_ARMED = 2,
    MELEE_COVER_SEEK = 3,
    MELEE_COVER_WAIT = 4,
    MELEE_HIDE = 5,
    MELEE_HIDE_WAIT = 6,
    MELEE_ORBIT = 7,
    MELEE_DELAY = 0x0A,
    MELEE_STATE_0B = 0x0B,
    MELEE_STATE_0C = 0x0C,
    MELEE_STATE_0D = 0x0D,
    MELEE_ORBIT_WAIT = 0x0E,
    MELEE_STATE_0F = 0x0F,
    MELEE_CIRCLE = 0x10,
    MELEE_STATE_11 = 0x11,
    MELEE_STATE_12 = 0x12,
    MELEE_FIND_SPACE = 0x13,
    MELEE_FIND_SPACE_NEAR = 0x14,
    MELEE_STATE_15 = 0x15,
    MELEE_ATTACK = 0x16,
};

// What CMeleeTraits_PickStanceAction chooses for state 0F (kept in m_comboType).
enum StanceAction {
    STANCE_ORBIT_WAIT = 0,
    STANCE_CIRCLE = 1,
    STANCE_INTERCEPT = 2,
    STANCE_STATE_11 = 3,
    STANCE_NOT_CHOSEN = 4,
};

enum NavPointType { NAVPOINT_PED = 0, NAVPOINT_POSITION = 3, NAVPOINT_NONE = 6 };

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_FLAG_80 = 0x80;
// CPed::pedFlags
static const uint32_t PED_FLAG_40000 = 0x40000;
static const uint32_t PED_FLAG_80000 = 0x80000;
// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_2 = 2;
static const uint32_t BODY_FLAG_100 = 0x100;
static const uint32_t BODY_FLAG_200 = 0x200;
static const uint32_t BODY_FLAG_10000 = 0x10000;
static const uint32_t BODY_FLAG_400000 = 0x400000;
static const uint32_t BODY_FLAG_80000000 = 0x80000000;
// CItemPerception::flags
static const uint32_t ARMED_MELEE = 2;
// CRelativePerception_t::flags
static const uint32_t TARGET_FLAG_10000 = 0x10000;

// Distance at which a ped can hit its target.
static const float MELEE_REACH = 1.8f;
// Beyond this distance a ped runs after its target again.
static const float MELEE_LOST = 4.5f;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern const Vec4 g_AxisY_006B3228;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];
extern float g_CoverWaitEnd_006EAE58;
extern PtrList_t g_MeleePeds_006EAE70;
extern PtrList_t g_ApproachingPeds_006EAE80;
extern PtrList_t g_FindSpacePeds_006EAE90;

// Reaction times added up by CCombat_t_EvaluateMeleeSituation.
extern float g_ReactionTime_00692BAC;
extern float g_ReactionMargin_00692BB0;

// Function statics of CCombat_t_EvaluateMeleeSituation and the bits that say which are set.
extern float g_OwnGrabTime_006EAEC8;
extern float g_OwnQuickDelay_006EAECC;
extern float g_TargetHardDelay_006EAED0;
extern float g_TargetQuickDelay_006EAED4;
extern uint32_t g_MeleeDelaysSet_006EAED8;

float RandomFloatInRange_0057DC70(float low, float high);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
float GetGameTimeSeconds_00414DA0();
word_t ReturnZero_004E08D0();
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
void Vec3_Negate_0060D8C0(void* out, const void* v);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);

ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
PedCondition_t* CPedAct_GetPedCondition_00474310(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);
void CPedAct_Update_00474390(CPedAct* self);

void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec4* position);
CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavTactics_GoToPed_0049DA10(CNavTactics* self, CAutoPed* ped, const Vec3* position);
void CNavTactics_MoveToPosition_004A0020(CNavTactics* self, const Vec4* position);
int32_t CNavTactics_GetSeparationOffset_004A0670(CNavTactics* self, float distance, Vec4* offset, CAutoPed** nearest,
                                                 PtrList_t* peds);

CWeapon* CCharacter_GetCurrentWeapon_004F6700(CPed* self);
void CWeapon_SetDirection_00603560(CWeapon* self, const float* direction);
bool CPed_IsCrawling_0042E11D(CPed* self);
uint32_t CMeleeTraits_PickStanceAction_0046E840(CMeleeTraits* self);

int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsHard1Attack_0042B910(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsHard2Attack_004393A0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsHard3Attack_004606E0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsQuick2Attack_007CF2F0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsQuick3Attack_007CF330(CPedBodyAnim_t* self);
int32_t CPedTorsoAnim_t_IsBlocking_00402100(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsSwingPhaseOdd_00404060(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsSwingPhaseEven_007CD290(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_IsBlockDamageReaction_004947D0(CPedTorsoAnim_t* self);
int32_t IsBlockState_0041B1D0(int32_t torsoState);

int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
int32_t CCombat_t_IsOtherHunterFlagged_00437E20(CCombat_t* self);
int32_t CCombat_t_IsOtherHunterAttacking_007CF750(CCombat_t* self);
void CCombat_t_ClearTarget_00494860(CCombat_t* self);
int32_t CCombat_t_IsTargetCloseAndFacing_004948D0(CCombat_t* self);
int32_t CCombat_t_IsTargetWithinMeleeRange_00494910(CCombat_t* self);
float CCombat_t_GetAimSpread_00494D50(CCombat_t* self, float distance);
int32_t CCombat_t_IsTargetInWeaponRange_00495140(CCombat_t* self);
void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, const Vec4* position);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);

int32_t IsTargetGettingAway_0047C9F0(CAutoPed* ped);
int32_t CanCircleTarget_0047CA90(CAutoPed* ped);
int32_t IsTargetInMidRange_0047CAF0(CAutoPed* ped);
int32_t ShouldBackAway_0047CFD0(CAutoPed* ped);
int32_t IsTargetInMidRangeChecked_0047D110(CAutoPed* ped);
int32_t AreEnoughAttackersCloser_0047D190(CAutoPed* ped, PtrList_t* attackers, uint32_t enough);
int32_t IsGunTargetAiming_007CD0C0(CAutoPed* ped);

int32_t CPedActMeleeCombat_ShouldDodge_00484C20(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_IsArmedTargetBusy_00484F50(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_IsAllyNearTarget_00485C90(CPedActMeleeCombat* self, float distance);
int32_t CPedActMeleeCombat_UpdateGroupTactics_00485EB0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_ExitState_007CD2C0(CPedActMeleeCombat* self);

void CPedActMeleeCombat_EnterDelay_00486150(CPedActMeleeCombat* self, float seconds, void* callback);
void CPedActMeleeCombat_EnterState0F_004861E0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterCircle_004862E0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterState11_004863C0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterState12_00486460(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterState0C_00486740(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterHide_004867E0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterCoverSeek_00486830(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterApproach_004868C0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterIntercept_00486A00(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterOrbit_00486CC0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterOrbitWait_00486E20(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterAttack_00486F20(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterFindSpace_00486FC0(CPedActMeleeCombat* self);
void CPedActMeleeCombat_EnterFindSpaceNear_00487060(CPedActMeleeCombat* self);

int32_t CPedActMeleeCombat_UpdateDelay_00485110(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateOrbit_00486560(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateIntercept_00487630(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateInterceptArmed_004877F0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateCoverSeek_00487970(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateCoverWait_00487A50(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateHide_00487B30(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateHideWait_00487BD0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateOrbitWait_00487C60(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateAttack_00487DB0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateFindSpace_00487E20(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateFindSpaceNear_00487FE0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateState15_00488020(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateState11_004886A0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateState12_00488770(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateState0C_004887F0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateState0D_004888A0(CPedActMeleeCombat* self);
int32_t CPedActMeleeCombat_UpdateState0B_0048D310(CPedActMeleeCombat* self);
}
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x004E08D0 eax()
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474310 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x00474390 void(ecx)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049DA10 void(ecx,s0,s1)
// @abi 0x004A0020 void(ecx,s0)
// @abi 0x004A0670 eax(ecx,s0,s1,s2,s3)
// @abi 0x004F6700 eax(ecx)
// @abi 0x00603560 void(ecx,s0)
// @abi 0x0042E11D al(ecx)
// @abi 0x0046E840 eax(ecx)
// @abi 0x00420320 eax(ecx)
// @abi 0x0042B910 eax(ecx)
// @abi 0x004393A0 eax(ecx)
// @abi 0x004606E0 eax(ecx)
// @abi 0x007CF2F0 eax(ecx)
// @abi 0x007CF330 eax(ecx)
// @abi 0x00402100 eax(ecx)
// @abi 0x00404060 eax(ecx)
// @abi 0x007CD290 eax(ecx)
// @abi 0x00488B20 eax(ecx)
// @abi 0x0041DF00 eax(ecx)
// @abi 0x00484A00 eax(ecx)
// @abi 0x00484A40 eax(ecx)
// @abi 0x00484A60 eax(ecx)
// @abi 0x00484A80 eax(ecx)
// @abi 0x004947D0 eax(ecx)
// @abi 0x0041B1D0 eax(s0)
// @abi 0x00496070 eax(ecx)
// @abi 0x00437E20 eax(ecx)
// @abi 0x007CF750 eax(ecx)
// @abi 0x00494860 void(ecx)
// @abi 0x004948D0 eax(ecx)
// @abi 0x00494910 eax(ecx)
// @abi 0x00494D50 st0(ecx,s0)
// @abi 0x00495140 eax(ecx)
// @abi 0x00496B00 void(ecx,s0)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x0047C9F0 eax(s0)
// @abi 0x0047CA90 eax(s0)
// @abi 0x0047CAF0 eax(s0)
// @abi 0x0047CFD0 eax(s0)
// @abi 0x0047D110 eax(s0)
// @abi 0x0047D190 eax(s0,s1,s2)
// @abi 0x007CD0C0 eax(s0)
// @abi 0x00484C20 eax(ecx)
// @abi 0x00484F50 eax(ecx)
// @abi 0x00485C90 eax(ecx,s0)
// @abi 0x00485EB0 eax(ecx)
// @abi 0x007CD2C0 void(ecx)
// @abi 0x00486150 void(ecx,s0,s1)
// @abi 0x004861E0 void(ecx)
// @abi 0x004862E0 void(ecx)
// @abi 0x004863C0 void(ecx)
// @abi 0x00486460 void(ecx)
// @abi 0x00486740 void(ecx)
// @abi 0x004867E0 void(ecx)
// @abi 0x00486830 void(ecx)
// @abi 0x004868C0 void(ecx)
// @abi 0x00486A00 void(ecx)
// @abi 0x00486CC0 void(ecx)
// @abi 0x00486E20 void(ecx)
// @abi 0x00486F20 void(ecx)
// @abi 0x00486FC0 void(ecx)
// @abi 0x00487060 void(ecx)
// @abi 0x00485110 eax(ecx)
// @abi 0x00486560 eax(ecx)
// @abi 0x00487630 eax(ecx)
// @abi 0x004877F0 eax(ecx)
// @abi 0x00487970 eax(ecx)
// @abi 0x00487A50 eax(ecx)
// @abi 0x00487B30 eax(ecx)
// @abi 0x00487BD0 eax(ecx)
// @abi 0x00487C60 eax(ecx)
// @abi 0x00487DB0 eax(ecx)
// @abi 0x00487E20 eax(ecx)
// @abi 0x00487FE0 eax(ecx)
// @abi 0x00488020 eax(ecx)
// @abi 0x004886A0 eax(ecx)
// @abi 0x00488770 eax(ecx)
// @abi 0x004887F0 eax(ecx)
// @abi 0x004888A0 eax(ecx)
// @abi 0x0048D310 eax(ecx)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static float Abs(float value)
{
    return __builtin_fabsf(value);
}

static bool IsNearlyZero(const Vec4& v)
{
    return Abs(v.x) <= 0.00001f && Abs(v.y) <= 0.00001f && Abs(v.z) <= 0.00001f;
}

static void Normalise(Vec4& v)
{
    if (!IsNearlyZero(v)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&v));
        Vec3_Scale_0060D860(&v, &v, scale);
    }
}

static void StopNavigation(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, (const Vec4*)nullptr);  // no direction to face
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

static uint32_t BodyFlags(CAutoPed* ped)
{
    return ((CPedPerception_t*)ped->perception)->bodyFlags;
}

// Where a navigation thinks its ped is: a position and an unused fourth word.
static const Vec4* PositionOf(CNavTactics* navigation)
{
    // The original finds the CNavPoint inside the navigation first, and tests that for null.
    const uintptr_t position = (uintptr_t)&navigation->m_posPos;
    return position != sizeof(void*) ? (const Vec4*)position : nullptr;
}

static void ForgetReference(CNavPoint* point)
{
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

static bool IsUnderFire(CPedActMeleeCombat* self)
{
    return self->m_isArmed && IsGunTargetAiming_007CD0C0(self->m_pPed);
}

// ---- CPedActMeleeCombat ----

// Watches whether the ped still knows where its target is. While it does, the points where the
// target was lost are forgotten. When it loses the target it notes the target's node and position,
// and a ped that seeks cover, waits there or is in state 15 aims at that position (0.8 above it)
// until it comes within 0.75 of it.
// @fn 0x00485580 void(ecx)
extern "C" void CPedActMeleeCombat_UpdateTargetTracking_00485580(CPedActMeleeCombat* self)
{
    CNavPoint* lostNode = &AT(CNavPoint, self, 0x70);
    CNavPoint* lostPosition = &AT(CNavPoint, self, 0x8C);  // m_homePos, m_homeType, m_homePtr
    int32_t& targetWasKnown = AT(int32_t, self, 0x60);     // an integer here, whatever the header says

    bool hiding = self->m_state == MELEE_HIDE;
    if (hiding || AT(CNavPoint, self->m_pPed->targetNavPoint, 0).type == NAVPOINT_PED) {
        if (!hiding) {
            AimAtTarget(self);
        }
        ForgetReference(lostNode);
        ForgetReference(lostPosition);
        targetWasKnown = 1;
        self->m_pPed->autoPedFlags |= AUTOPED_FLAG_80;
        return;
    }

    if (targetWasKnown) {
        CNavPoint_SetNode_0049D120(lostNode, ((CNavTactics*)self->m_pPed->target->navigation)->m_pCurrentNode);
        CNavPoint_operatorAssign_0049CF00(lostPosition, &AT(CNavPoint, self->m_pPed->target->navigation, 0x1B0));
        AimAtTarget(self);
        targetWasKnown = 0;
        float now = AiTimeSeconds();
        g_CoverWaitEnd_006EAE58 = RandomFloatInRange_0057DC70(4.0f, 10.0f) + now;
    }

    if (AT(CNavPoint, self->m_pPed->targetNavPoint, 0).type != NAVPOINT_PED && self->m_state != MELEE_COVER_SEEK
        && self->m_state != MELEE_COVER_WAIT && self->m_state != MELEE_STATE_15) {
        self->m_pPed->autoPedFlags &= ~AUTOPED_FLAG_80;
        return;
    }
    if (lostPosition->type == NAVPOINT_NONE) {
        return;
    }

    const Vec4* position = PositionOf(CPedAct_GetPedNavigation_004742D0(self));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &lostPosition->m_pos, position);
    if (Vec3_Length_0060DA40(&offset) < 0.75f) {
        ForgetReference(lostNode);
        ForgetReference(lostPosition);
        CCombat_t_ClearTarget_00494860(CPedAct_GetPedMovement_00474300(self));
        self->m_pPed->autoPedFlags &= ~AUTOPED_FLAG_80;
        return;
    }
    Vec4 aimPoint = AT(Vec4, &lostPosition->m_pos, 0);
    aimPoint.y = (float)((double)aimPoint.y + 0.8f);
    CCombat_t_SetTargetPosition_00496B00(CPedAct_GetPedMovement_00474300(self), &aimPoint);
    self->m_pPed->autoPedFlags |= AUTOPED_FLAG_80;
}

// Starts a fight against a target that can only be reached blindly: runs from the node towards the
// position, up to 0.4 before whatever is in the way.
// @fn 0x004857C0 void(ecx,s0,s1)
extern "C" void CPedActBlindMeleeCombat_Start_004857C0(CPedActBlindMeleeCombat* self, const Vec4* node, const Vec4* position)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x14);  // m_targetPos, m_targetType, m_targetPtr
    CNavPoint* start = &AT(CNavPoint, self, 0x30);
    target->type = NAVPOINT_POSITION;
    target->reference = (void*)position;
    CNavPoint_SetPosition_0049CF30(target, position);
    CNavPoint_SetNode_0049D120(start, (void*)node);  // a graph node begins with its position
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, node, position);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = 3.4028234663852886e+38f;
    Vec4 end;
    if (0.0f < line.LengthSquared && ColLine_t_FindClosestHit_004D6410(&line, 0x3210, &result, &distance)) {
        end = AT(Vec4, &result.point, 0);
    } else {
        end = *position;
    }

    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&back, node, &end);
    CNavPoint destination;
    destination.vtable = (void**)vt_CNavPoint_0063E214;
    destination.m_pos = {0.0f, 0.0f, 0.0f};
    destination.posW = 0.0f;
    if (!IsNearlyZero(back)) {
        Normalise(back);
        Vec3_Scale_0060D860(&back, &back, 0.4f);
        Vec3_Add_0060D800(&end, &end, &back);
    }
    destination.reference = &end;
    destination.type = NAVPOINT_POSITION;
    CNavPoint_SetPosition_0049CF30(&destination, &end);

    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x0C), navigation, start, &destination, 0);
    self->m_pHitPed = nullptr;
    self->m_state = 0;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;
    CallThis<void>(VFUNC(self, 0x04), self);  // Update
}

// Running up to the target. Against a gun it only takes cover or runs on. Otherwise it hangs back,
// leaves room for others or takes cover as the distance and the others around the target demand.
// @fn 0x004872F0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateApproach_004872F0(CPedActMeleeCombat* self)
{
    AimAtTarget(self);
    float distance = TargetDistance(self);

    if (CCombat_t_HasGun_00496070((CCombat_t*)self->m_pPed->target->m_pAim)) {
        if (IsUnderFire(self)) {
            CPedActMeleeCombat_EnterCoverSeek_00486830(self);
        }
        if ((BodyFlags(self->m_pPed->target) & BODY_FLAG_200)
            && (CPedAct_GetPedPerception_00474320(self)->targetInfo.flags & TARGET_FLAG_10000)) {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
        }
        return 0;
    }

    // Counts the updates in a row in which the target is in front and has its body flag 100 set.
    uint32_t& updatesTargetInFront = AT(uint32_t, self, 0x6C);
    const CRelativePerception_t& targetInfo = ((CPedPerception_t*)self->m_pPed->perception)->targetInfo;
    if ((BodyFlags(self->m_pPed->target) & BODY_FLAG_100) && (targetInfo.flags & TARGET_FLAG_10000)
        && Abs(targetInfo.angleToTarget) < 90.0f) {
        updatesTargetInFront++;
    } else {
        updatesTargetInFront = 0;
    }
    if (updatesTargetInFront > 90) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        updatesTargetInFront = 0;
        return 0;
    }

    if (1.5f > distance) {
        if (BodyFlags(self->m_pPed->target) & BODY_FLAG_80000000) {
            CPedActMeleeCombat_EnterState0C_00486740(self);
            return 0;
        }
        // ReturnZero is a check that was compiled out (it is passed the ped), so nobody hides here.
        if (g_MeleePeds_006EAE70.count < 2 && ReturnZero_004E08D0()) {
            CPedActMeleeCombat_EnterHide_004867E0(self);
            return 0;
        }
        if (IsTargetGettingAway_0047C9F0(self->m_pPed)) {
            CPedActMeleeCombat_EnterIntercept_00486A00(self);
            return 0;
        }
        float nextBackAway = AT(float, self, 0x30);
        if (GetGameTimeSeconds_00414DA0() > nextBackAway && ShouldBackAway_0047CFD0(self->m_pPed)) {
            CPedActMeleeCombat_EnterOrbit_00486CC0(self);
            return 0;
        }
        if (IsUnderFire(self)) {
            CPedActMeleeCombat_EnterCoverSeek_00486830(self);
            return 0;
        }
        if (AreEnoughAttackersCloser_0047D190(self->m_pPed, &g_MeleePeds_006EAE70, 2)) {
            CPedActMeleeCombat_EnterFindSpace_00486FC0(self);
            return 0;
        }
        if ((self->m_pPed->target->pedFlags & PED_FLAG_80000)
            && !(CPedAct_GetPedPerception_00474320(self)->bodyFlags & BODY_FLAG_2)) {
            CPedActMeleeCombat_EnterOrbitWait_00486E20(self);
            return 0;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        CAutoPed* nearest;
        if (CNavTactics_GetSeparationOffset_004A0670(CPedAct_GetPedNavigation_004742D0(self), 1.3f, &offset, &nearest,
                                                     &g_ApproachingPeds_006EAE80)) {
            CPedActMeleeCombat_EnterFindSpaceNear_00487060(self);
        }
        return 0;
    }

    if (BodyFlags(self->m_pPed->target) & BODY_FLAG_80000000) {
        CPedActMeleeCombat_EnterState0C_00486740(self);
        return 0;
    }
    if (IsTargetGettingAway_0047C9F0(self->m_pPed) || MELEE_LOST < distance) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        return 0;
    }
    if (!CPedActMeleeCombat_IsAllyNearTarget_00485C90(self, 12.0f) && ReturnZero_004E08D0()) {
        CPedActMeleeCombat_EnterHide_004867E0(self);
        return 0;
    }
    if (IsUnderFire(self)) {
        CPedActMeleeCombat_EnterCoverSeek_00486830(self);
        return 0;
    }
    if (5.0f > distance && AreEnoughAttackersCloser_0047D190(self->m_pPed, &g_MeleePeds_006EAE70, 2)) {
        CPedActMeleeCombat_EnterFindSpace_00486FC0(self);
    }
    return 0;
}

// Standing in front of the target: chooses what to do next by the ped's melee traits and does it
// once its time has come. Runs after a target that is far and goes to state 11 when it is in reach.
// @fn 0x00488090 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState0F_00488090(CPedActMeleeCombat* self)
{
    float& nextStance = AT(float, self, 0x40);
    AimAtTarget(self);
    if (MELEE_LOST < TargetDistance(self)) {
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        nextStance = (float)(AiTimeSeconds() + 4.0);
        return 0;
    }
    if (TargetDistance(self) < MELEE_REACH) {
        CPedActMeleeCombat_EnterState11_004863C0(self);
        nextStance = (float)(AiTimeSeconds() + 4.0);
        return 0;
    }

    StopNavigation(self);
    if (self->m_comboType == STANCE_NOT_CHOSEN) {
        int32_t traits = CPedAct_GetPedCondition_00474310(self)->meleeTraitIndex;
        self->m_comboType = (int32_t)CMeleeTraits_PickStanceAction_0046E840(&g_MeleeTraits_006E7B80[traits]);
    }
    nextStance = (float)(AiTimeSeconds() + 4.0);

    if (self->m_comboType == STANCE_CIRCLE) {
        if (AiTimeSeconds() > AT(float, self, 0x48) && IsTargetInMidRangeChecked_0047D110(self->m_pPed)) {
            CPedActMeleeCombat_EnterCircle_004862E0(self);
        }
        self->m_comboType = STANCE_NOT_CHOSEN;
        return 0;
    }
    if (self->m_comboType == STANCE_ORBIT_WAIT) {
        float nextOrbitWait = AT(float, self, 0x38);
        if (GetGameTimeSeconds_00414DA0() > nextOrbitWait && CanCircleTarget_0047CA90(self->m_pPed)) {
            self->m_comboType = STANCE_NOT_CHOSEN;
            CPedActMeleeCombat_EnterOrbitWait_00486E20(self);
            return 0;
        }
    }
    if (self->m_comboType == STANCE_STATE_11) {
        float waitEnd = self->m_state0FEnd;
        if (GetGameTimeSeconds_00414DA0() > waitEnd && IsTargetInMidRange_0047CAF0(self->m_pPed)) {
            self->m_comboType = STANCE_NOT_CHOSEN;
            CPedActMeleeCombat_EnterState11_004863C0(self);
            return 0;
        }
    }
    if (self->m_comboType == STANCE_INTERCEPT) {
        float now = GetGameTimeSeconds_00414DA0();
        if (now > self->m_state0FEnd) {
            nextStance = (float)(now + 7.0);
            float delay = RandomFloatInRange_0057DC70(0.0f, 1.0f);
            self->m_comboType = STANCE_NOT_CHOSEN;
            if (delay > 0.5f) {
                CPedActMeleeCombat_EnterDelay_00486150(self, delay, (void*)CPedActMeleeCombat_EnterIntercept_00486A00);
            } else {
                CPedActMeleeCombat_EnterIntercept_00486A00(self);
            }
        }
    }
    return 0;
}

// Side-steps around the target, turning round every 1.5 to 2.5 seconds or when the navigation asks for
// it, until the time is over or the target is too far or in reach.
// @fn 0x00488350 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateCircle_00488350(CPedActMeleeCombat* self)
{
    float& nextCircle = AT(float, self, 0x48);

    Vec4 side;
    const Vec4* toTarget = &AT(Vec4, &CPedAct_GetPedPerception_00474320(self)->targetInfo, 0x2C);
    Vec3_Cross_0060D910(&side, toTarget, &g_AxisY_006B3228);
    Normalise(side);
    if (self->m_circleDir == 0) {
        Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&opposite, &side);
        side = opposite;
    }
    const Vec4* position = PositionOf(CPedAct_GetPedNavigation_004742D0(self));
    Vec4 destination = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&destination, &side, position);
    CNavTactics_MoveToPosition_004A0020(CPedAct_GetPedNavigation_004742D0(self), &destination);
    AimAtTarget(self);

    float distance = TargetDistance(self);
    if (distance > MELEE_LOST) {
        StopNavigation(self);
        CPedActMeleeCombat_EnterIntercept_00486A00(self);
        nextCircle = (float)(AiTimeSeconds() + 2.0);
        return 0;
    }
    if (distance < MELEE_REACH) {
        StopNavigation(self);
        CPedActMeleeCombat_EnterDelay_00486150(self, 1.0f, (void*)CPedActMeleeCombat_EnterState11_004863C0);
        nextCircle = AiTimeSeconds();
        return 0;
    }
    if (AiTimeSeconds() > self->m_circleEnd) {
        StopNavigation(self);
        CPedActMeleeCombat_EnterState0F_004861E0(self);
        nextCircle = (float)(AiTimeSeconds() + 4.0);
        return 0;
    }

    bool turnRound = AT(int32_t, CPedAct_GetPedNavigation_004742D0(self), 0x448) != 0;
    if (!turnRound) {
        float nextFlip = self->m_nextCircleFlip;
        turnRound = GetGameTimeSeconds_00414DA0() > nextFlip;
    }
    if (turnRound) {
        self->m_circleDir = self->m_circleDir == 0;
        StopNavigation(self);
        float now = AiTimeSeconds();
        float end = RandomFloatInRange_0057DC70(1.5f, 2.5f) + now;
        self->m_nextCircleFlip = end;
        self->m_circleEnd = end;
    }
    return 0;
}

// While the target holds a melee weapon and another hunter attacks it, this ped waits in orbit; a
// waiting ped approaches once its time is over or the other's attack has ended.
static void TakeTurns(CPedActMeleeCombat* self)
{
    int32_t& turnState = AT(int32_t, self, 0x50);
    if (AiTimeSeconds() < self->m_nextOrbitCheck) {
        if (turnState == 0) {
            if (self->m_state == MELEE_ORBIT_WAIT) {
                CPedActMeleeCombat_EnterApproach_004868C0(self);
            }
        } else if (!CCombat_t_IsOtherHunterAttacking_007CF750(CPedAct_GetPedMovement_00474300(self))
                   && self->m_state == MELEE_ORBIT_WAIT) {
            self->m_nextOrbitCheck = 0.0f;
            CPedActMeleeCombat_EnterApproach_004868C0(self);
        }
        return;
    }
    if (CCombat_t_IsOtherHunterAttacking_007CF750(CPedAct_GetPedMovement_00474300(self))
        && !CPedBodyAnim_t_IsMoving_00420320(self->m_pPed->m_pBodyAnim)) {
        turnState = MELEE_ORBIT_WAIT;
        self->m_nextOrbitCheck = (float)(GetGameTimeSeconds_00414DA0() + 5.0);
        CPedActMeleeCombat_EnterOrbitWait_00486E20(self);
        return;
    }
    if (g_ApproachingPeds_006EAE80.count < 2
        && CCombat_t_IsOtherHunterFlagged_00437E20(CPedAct_GetPedMovement_00474300(self))) {
        if (RandomFloatInRange_0057DC70(0.0f, 100.0f) > 90.0f) {
            CPedActMeleeCombat_EnterApproach_004868C0(self);
            turnState = 0;
            self->m_nextOrbitCheck = (float)(GetGameTimeSeconds_00414DA0() + 1.0);
        } else if (!CPedBodyAnim_t_IsMoving_00420320(self->m_pPed->m_pBodyAnim)) {
            CPedActMeleeCombat_EnterOrbitWait_00486E20(self);
            float nextCheck = (float)(GetGameTimeSeconds_00414DA0() + 13.0);
            turnState = MELEE_ORBIT_WAIT;
            self->m_nextOrbitCheck = nextCheck;
        }
    }
}

// Answers an attack of the target: shortly after goes to state 11, or backs off into an orbit.
static void Dodge(CPedActMeleeCombat* self)
{
    int32_t choice = ShouldBackAway_0047CFD0(self->m_pPed) ? RandomIntInRange_0057DBB0(0, 3) : 0;
    if (choice == 0) {
        float delay = RandomFloatInRange_0057DC70(0.5f, 0.7f);
        CPedActMeleeCombat_EnterDelay_00486150(self, delay, (void*)CPedActMeleeCombat_EnterState11_004863C0);
    } else if (choice == 1) {
        float delay = RandomFloatInRange_0057DC70(0.3f, 1.5f);
        CPedActMeleeCombat_EnterDelay_00486150(self, delay, (void*)CPedActMeleeCombat_EnterOrbit_00486CC0);
    } else if (choice == 2) {
        CPedActMeleeCombat_EnterOrbit_00486CC0(self);
    }
}

// The act's update: restarts for a new target, lets events change the state (a crawling target, the
// group's plan, being stuck, other hunters, attacks to dodge) and then updates the current state.
// @fn 0x00488B60 void(ecx)
extern "C" void CPedActMeleeCombat_Update_00488B60(CPedActMeleeCombat* self)
{
    if (self->m_pTarget != self->m_pPed->target) {
        CallThis<void>(VFUNC(self, 0x08), self);                                           // Stop
        CallThis<void>(VFUNC(self, 0x18), self, self->m_pPed->target, self->m_isArmed);  // Start
    }
    CPedAct_Update_00474390(self);
    bool cameClose = 2.0f > TargetDistance(self) && 2.0f < self->m_lastTargetDist;
    AT(int32_t, self, 0x5C) = cameClose;
    CPedActMeleeCombat_UpdateTargetTracking_00485580(self);

    if (CPed_IsCrawling_0042E11D(self->m_pTarget)) {
        if (self->m_state != MELEE_FIND_SPACE) {
            CPedActMeleeCombat_ExitState_007CD2C0(self);
            self->m_state = MELEE_FIND_SPACE;
            if (self->subAct) {
                CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
            }
            self->subAct = self->m_pFindSpace;
            CNavPoint target;
            CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
            CallThis<void>(VFUNC(self->m_pFindSpace, 0x18), self->m_pFindSpace, 2.4f, 4.0f, 6.0f, &target,
                           &g_FindSpacePeds_006EAE90);
            CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
            PtrList_t_PushFront_00556F10(&g_FindSpacePeds_006EAE90, self->m_pPed);
        }
        CPedActMeleeCombat_UpdateFindSpace_00487E20(self);  // m_lastTargetDist is not updated on this way
        return;
    }

    if (self->m_state != MELEE_ATTACK && CPedActMeleeCombat_UpdateGroupTactics_00485EB0(self)) {
        CPedActMeleeCombat_EnterAttack_00486F20(self);
        CAutoPed* target = self->m_pPed->target;
        CNavTactics_GoToPed_0049DA10(CPedAct_GetPedNavigation_004742D0(self), target, nullptr);
        CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
    }

    bool stuck = self->m_state != MELEE_HIDE && AiTimeSeconds() > self->m_state12End
        && CPedAct_GetPedNavigation_004742D0(self)->m_isStuck;
    if (stuck || (CPedAct_GetPedPerception_00474320(self)->bodyFlags & BODY_FLAG_400000)) {
        CPedActMeleeCombat_EnterState12_00486460(self);
    }

    if ((((CPedPerception_t*)self->m_pPed->target->perception)->items.flags & ARMED_MELEE)
        && self->m_state != MELEE_FIND_SPACE) {
        TakeTurns(self);
    }
    if (CPedActMeleeCombat_ShouldDodge_00484C20(self)) {
        Dodge(self);
    }
    if (CPedAct_GetPedPerception_00474320(self)->bodyFlags & BODY_FLAG_10000) {
        CPedActMeleeCombat_EnterApproach_004868C0(self);
    }
    if (CPedActMeleeCombat_IsArmedTargetBusy_00484F50(self)) {
        CPedActMeleeCombat_EnterOrbit_00486CC0(self);
    }

    switch (self->m_state) {
    case MELEE_INTERCEPT:       CPedActMeleeCombat_UpdateIntercept_00487630(self); break;
    case MELEE_APPROACH:        CPedActMeleeCombat_UpdateApproach_004872F0(self); break;
    case MELEE_INTERCEPT_ARMED: CPedActMeleeCombat_UpdateInterceptArmed_004877F0(self); break;
    case MELEE_COVER_SEEK:      CPedActMeleeCombat_UpdateCoverSeek_00487970(self); break;
    case MELEE_COVER_WAIT:      CPedActMeleeCombat_UpdateCoverWait_00487A50(self); break;
    case MELEE_HIDE:            CPedActMeleeCombat_UpdateHide_00487B30(self); break;
    case MELEE_HIDE_WAIT:       CPedActMeleeCombat_UpdateHideWait_00487BD0(self); break;
    case MELEE_ORBIT:           CPedActMeleeCombat_UpdateOrbit_00486560(self); break;
    case MELEE_DELAY:           CPedActMeleeCombat_UpdateDelay_00485110(self); break;
    case MELEE_STATE_0B:        CPedActMeleeCombat_UpdateState0B_0048D310(self); break;
    case MELEE_STATE_0C:        CPedActMeleeCombat_UpdateState0C_004887F0(self); break;
    case MELEE_STATE_0D:        CPedActMeleeCombat_UpdateState0D_004888A0(self); break;
    case MELEE_ORBIT_WAIT:      CPedActMeleeCombat_UpdateOrbitWait_00487C60(self); break;
    case MELEE_STATE_0F:        CPedActMeleeCombat_UpdateState0F_00488090(self); break;
    case MELEE_CIRCLE:          CPedActMeleeCombat_UpdateCircle_00488350(self); break;
    case MELEE_STATE_11:        CPedActMeleeCombat_UpdateState11_004886A0(self); break;
    case MELEE_STATE_12:        CPedActMeleeCombat_UpdateState12_00488770(self); break;
    case MELEE_FIND_SPACE:      CPedActMeleeCombat_UpdateFindSpace_00487E20(self); break;
    case MELEE_FIND_SPACE_NEAR: CPedActMeleeCombat_UpdateFindSpaceNear_00487FE0(self); break;
    case MELEE_STATE_15:        CPedActMeleeCombat_UpdateState15_00488020(self); break;
    case MELEE_ATTACK:          CPedActMeleeCombat_UpdateAttack_00487DB0(self); break;
    default:                    AimAtTarget(self); break;
    }
    self->m_lastTargetDist = TargetDistance(self);
}

// ---- CCombat_t ----

// What the target is doing: 1 to 3 quick attack 1 to 3, 4 to 6 hard attack 1 to 3, 7 blocking,
// 8 torso state 0x0A or ped flag 0x40000, 0 nothing of these.
// @fn 0x007CF370 eax(ecx)
extern "C" int32_t CCombat_t_ClassifyTargetAction_007CF370(CCombat_t* self)
{
    CAutoPed* target = ((CAutoPed*)self->ped)->target;
    CPedTorsoAnim_t* torso = target->m_pTorsoAnim;
    CPedBodyAnim_t* body = target->m_pBodyAnim;
    int32_t torsoState = torso->m_state;

    if (torsoState == 6 && torso->stateAnim[6] < 0x6F) {
        return 1;
    }
    int32_t bodyState = body->currentState;
    int32_t bodyAnim = body->animIds[bodyState];
    if ((bodyState == 0x1D || bodyState == 0x1E) && bodyAnim >= 0x49C && bodyAnim < 0x4A1) {
        return 1;
    }
    if (bodyAnim == 0x4B3) {
        return 1;
    }
    if ((torsoState == 7 && torso->stateAnim[7] < 0x87) || CPedBodyAnim_t_IsQuick2Attack_007CF2F0(body)) {
        return 2;
    }
    if (CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(torso) || CPedBodyAnim_t_IsQuick3Attack_007CF330(body)) {
        return 3;
    }
    if (CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(torso) || CPedBodyAnim_t_IsHard1Attack_0042B910(body)) {
        return 4;
    }
    if (CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(torso) || CPedBodyAnim_t_IsHard2Attack_004393A0(body)) {
        return 5;
    }
    if (CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(torso) || CPedBodyAnim_t_IsHard3Attack_004606E0(body)) {
        return 6;
    }
    if (CPedTorsoAnim_t_IsBlocking_00402100(torso) || CPedTorsoAnim_t_IsBlockDamageReaction_004947D0(torso)
        || IsBlockState_0041B1D0(torso->previousState)) {
        return 7;
    }
    if (torsoState == 0x0A || (((CAutoPed*)self->ped)->target->pedFlags & PED_FLAG_40000)) {
        return 8;
    }
    return 0;
}

// Sums up the fight as a number from 0 to 14 for the decision tables: 3 target in torso states 0x15 to 0x17
// or a late state 0x14, 4 to 6 and 14 against a quick attack, 7 to 10 against a hard one (by the time left
// until it hits), 11 against torso state 0x0A, else 2, 1, 0 or 13 by the distance.
// The weapon times are function statics in the original: they are read once, from the first two weapons
// that ever get here, and never again (a bug of the original).
// @fn 0x00495590 eax(ecx)
extern "C" int32_t CCombat_t_EvaluateMeleeSituation_00495590(CCombat_t* self)
{
    CAutoPed* ped = (CAutoPed*)self->ped;
    CPedBodyAnim_t* targetBody = ped->target->m_pBodyAnim;
    CPedTorsoAnim_t* targetTorso = ped->target->m_pTorsoAnim;
    CPedTorsoAnim_t* ownTorso = ped->m_pTorsoAnim;
    CMeleeWeaponTypeData* targetWeapon = (CMeleeWeaponTypeData*)CCharacter_GetCurrentWeapon_004F6700(ped->target)->typeData;
    CMeleeWeaponTypeData* ownWeapon =
        (CMeleeWeaponTypeData*)CCharacter_GetCurrentWeapon_004F6700((CAutoPed*)self->ped)->typeData;

    ped = (CAutoPed*)self->ped;
    float attackTime = 0.0f;
    CAnimBlendAssociation* attackAnim = (CAnimBlendAssociation*)ped->target->m_pTorsoAnim->m_pCurAnim;
    if (attackAnim) {
        attackTime = attackAnim->currentTime;
    }

    if (!(g_MeleeDelaysSet_006EAED8 & 1)) {
        g_TargetQuickDelay_006EAED4 = targetWeapon->combatDelays[0];
        g_MeleeDelaysSet_006EAED8 |= 1;
    }
    if (!(g_MeleeDelaysSet_006EAED8 & 2)) {
        g_TargetHardDelay_006EAED0 = targetWeapon->combatDelays[1];
        g_MeleeDelaysSet_006EAED8 |= 2;
    }
    if (!(g_MeleeDelaysSet_006EAED8 & 4)) {
        g_OwnQuickDelay_006EAECC = ownWeapon->combatDelays[0];
        g_MeleeDelaysSet_006EAED8 |= 4;
    }
    if (!(g_MeleeDelaysSet_006EAED8 & 8)) {
        g_OwnGrabTime_006EAEC8 = ownWeapon->grabTime;
        g_MeleeDelaysSet_006EAED8 |= 8;
    }

    int32_t state = targetTorso->m_state;
    if (state == 0x15 || state == 0x16 || state == 0x17) {
        return 3;
    }
    if (state == 0x14 && targetTorso->stateAnim[0x14] >= 0x17A) {
        return 3;
    }
    int32_t previous = targetTorso->previousState;
    if ((previous == 0x15 || previous == 0x16 || previous == 0x17) && state == 0) {
        return 3;
    }

    if (state == 0x0A) {
        if (CCombat_t_IsTargetCloseAndFacing_004948D0(self)) {
            return 11;
        }
    } else if (CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(targetTorso)
               || CPedTorsoAnim_t_IsSwingPhaseOdd_00404060(targetTorso) || targetBody->currentState == 0x37) {
        if (CCombat_t_IsTargetInWeaponRange_00495140(self)) {
            float timeLeft = g_TargetQuickDelay_006EAED4 - attackTime;
            if ((double)g_ReactionMargin_00692BB0 + g_ReactionTime_00692BAC < timeLeft) {
                return 4;
            }
            if (CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(targetTorso)) {
                if (CPedTorsoAnim_t_IsBlockDamageReaction_004947D0(ownTorso)) {
                    return 5;
                }
                if (ownTorso->m_state == 0x14) {
                    return 6;
                }
                if (!(0.0f > timeLeft)) {
                    return 14;
                }
            } else if (0.0f > timeLeft
                       && (CPedTorsoAnim_t_IsBlockDamageReaction_004947D0(ownTorso) || ownTorso->m_state == 0x14)) {
                return 14;
            }
        }
    } else if (CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(targetTorso)
               || CPedTorsoAnim_t_IsSwingPhaseEven_007CD290(targetTorso)) {
        if (CCombat_t_IsTargetWithinMeleeRange_00494910(self)) {
            float timeLeft = g_TargetHardDelay_006EAED0 - attackTime;
            double margin = g_ReactionMargin_00692BB0;
            if (margin + g_OwnGrabTime_006EAEC8 < timeLeft) {
                return 9;
            }
            if (margin + g_OwnQuickDelay_006EAECC < timeLeft) {
                return 8;
            }
            if (margin + g_ReactionTime_00692BAC < timeLeft) {
                return 7;
            }
            if (0.0f > timeLeft
                && (CPedTorsoAnim_t_IsBlockDamageReaction_004947D0(ownTorso) || (BodyFlags(ped) & BODY_FLAG_10000))) {
                return 10;
            }
        }
    }

    if (CCombat_t_IsTargetCloseAndFacing_004948D0(self)) {
        return 2;
    }
    if (CCombat_t_IsTargetInWeaponRange_00495140(self)) {
        return 1;
    }
    return CCombat_t_IsTargetWithinMeleeRange_00494910(self) ? 0 : 13;
}

// Points the weapon at the target with a random error to the side and up or down that depends on the
// ped's spread at this distance. Also works out the ped's accuracy (condition +1C): 100 below a distance
// of 2, its own value (+20) at 8, and falling to 0 at 50.
// @fn 0x00495BA0 void(ecx)
extern "C" void CCombat_t_ApplyAimError_00495BA0(CCombat_t* self)
{
    float spread = CCombat_t_GetAimSpread_00494D50(self, self->targetDistance);

    // The point to aim at becomes the target point; the fourth word of the position is not copied.
    const CNavPoint* targetPoint = &AT(CNavPoint, self, 0x00);
    CNavPoint* aimPoint = &AT(CNavPoint, self, 0x40);
    aimPoint->m_pos = targetPoint->m_pos;
    aimPoint->type = targetPoint->type;
    aimPoint->reference = targetPoint->reference;
    AT(Vec4, self, 0x5C) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(float, self, 0x6C) = 0.0f;

    PedCondition_t* condition = (PedCondition_t*)((CAutoPed*)self->ped)->aiTimers;
    float baseAccuracy = AT(float, condition, 0x20);
    float distance = self->targetDistance;
    if (2.0f > distance) {
        condition->aimSpread = 100.0f;
    } else if (8.0f > distance) {
        float slope = (float)((100.0 - baseAccuracy) / 6.0);
        condition->aimSpread = (float)((8.0 - distance) * slope + baseAccuracy);
    } else if (distance < 50.0f) {
        float slope = (float)((baseAccuracy - 0.0) / 42.0);
        condition->aimSpread = (float)(baseAccuracy - (distance - 8.0) * slope);
    } else {
        condition->aimSpread = 0.0f;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &aimPoint->m_pos, &self->aimOrigin);
    Normalise(direction);
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &direction, &g_AxisY_006B3228);
    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, &direction, &right);

    float limit = spread / self->targetDistance;
    float error = RandomFloatInRange_0057DC70(-limit, limit);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &right, error);
    Vec3_Add_0060D800(&direction, &direction, &offset);
    error = RandomFloatInRange_0057DC70(-limit, limit);
    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &up, error);
    Vec3_Add_0060D800(&direction, &direction, &offset);
    Normalise(direction);
    CWeapon_SetDirection_00603560(CCharacter_GetCurrentWeapon_004F6700((CAutoPed*)self->ped), &direction.x);
}
