// Ped combat acts: the states of a gun fight from cover (CPedActGunCoverCombat), plus the start
// and hand-over of the blind gun fight and the update of the blind melee fight, where the ped
// attacks a remembered place.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"

enum GunCoverState {
    GUNCOVER_COVER_SEEK = 0,
    GUNCOVER_COVER_WAIT = 2,
    GUNCOVER_COVER_EXIT = 3,
    GUNCOVER_STATE_6 = 6,
    GUNCOVER_MOVE_TO_POINT = 7,
    GUNCOVER_PEEK = 0x0B,
    GUNCOVER_BACK_AWAY = 0x0D,
    GUNCOVER_NONE = 0x0E,
    GUNCOVER_NUM_STATES = 0x0F,
};

enum BlindMeleeState {
    BLINDMELEE_GO = 0,
    BLINDMELEE_ATTACK = 1,
    BLINDMELEE_BACK_AWAY = 2,
    BLINDMELEE_DONE = 3,
};

enum NavPointType {
    NAVPOINT_PED = 0,
    NAVPOINT_ENTITY = 1,
    NAVPOINT_POSITION = 3,
    NAVPOINT_NONE = 6,
};

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_WANTS_COVER = 0x80;
// The word at +1C of a ped's perception: what it is armed with.
static const uint32_t ARMED_GUN = 1;
static const uint32_t ARMED_MELEE = 2;
// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_100 = 0x100;
static const uint32_t BODY_FLAG_200 = 0x200;
static const uint32_t BODY_FLAG_8000000 = 0x8000000;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];

extern uint32_t g_GameTimeMs_006ECE6C;

// Gun combat, shared by every ped that is in it.
extern uint32_t g_NumPedsInState_006EADA4[GUNCOVER_NUM_STATES];
extern float g_NextState6Time_006EADE0;
extern CAutoPed* g_Token1Owner_006EADE4;
extern CAutoPed* g_Token2Owner_006EADE8;
extern CAutoPed* g_Token3Owner_006EADEC;
extern CAutoPed* g_Token4Owner_006EADF0;
extern CAutoPed* g_Token5Owner_006EADF4;
extern float g_Token2Expiry_006EAE00;
extern float g_Token2ReadyTime_006EAE04;
extern float g_Token3Expiry_006EAE08;
extern float g_Token3ReadyTime_006EAE0C;
extern float g_Token4Expiry_006EAE10;
extern float g_Token5Expiry_006EAE14;
extern float g_Token5ReadyTime_006EAE18;
extern int32_t g_State6Entered_006EAE1C;
extern PtrList_t g_GunCombatPeds_006EAE20;

float RandomFloatInRange_0057DC70(float low, float high);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
float GetGameTimeSeconds_00414DA0();
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);

void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
float Vec3_Length_0060DA40(const Vec3* v);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
int32_t Sphere_ContainsPoint_004D91A0(const Vec3* point, const ColSphere_t* sphere);

CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CPedSpace* Sub_004742F0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);

void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t slack);

CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
int32_t CNavPoint_IsTargetValid_00469BE0(CNavPoint* self);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec3* position);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
int32_t CNavTactics_IsStopped_0049D4D0(CNavTactics* self);
void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const Vec3* position, float distance);

int32_t CPedSpace_HasCoverList_00481510(CPedSpace* self);
int32_t IsTargetAimingRecently_0047CF70(CAutoPed* ped);
word_t Sub_00496AF0(CCombat_t* self);  // updates the line of fire and returns whether it is clear
void CCombat_t_ClearTarget_00494860(CCombat_t* self);
void CCombat_t_CheckNeedsReload_00494C30(CCombat_t* self);
int32_t CCombat_t_IsClipNearlyEmpty_00494CB0(CCombat_t* self);
void CCombat_t_FireNow_00495250(CCombat_t* self);
void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, Vec3* position);
void CCombat_t_CheckClipNearlyEmpty_007CF600(CCombat_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(CPedTorsoAnim_t* self);

CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
int32_t CPed_SelectFirearm_0050C730(CPed* self);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
int32_t CAutoPed_StartBlindMeleeCombat_0042BAF6(CAutoPed* self, void* node, const Vec3* target);
int32_t CAutoPed_StartBlindGunCombatA_0051CFC0(CAutoPed* self, void* node, const void* from, const Vec3* target, float distance);
int32_t CAutoPed_StartBlindGunCombatB_0051D020(CAutoPed* self, void* node, const void* from, CEntity* target, float distance);
int32_t CAutoPed_StartBlindGunCombatC_0051D080(CAutoPed* self, void* node, const void* from, CAutoPed* target, float distance);

int32_t CPedActCoverSeek_IsGoSettled_0047D610(CPedActCoverSeek* self);
void CPedActPeek_Abort_00475B80(CPedActPeek* self);
int32_t CPedActPeek_HasClearShot_0047BCE0(CPedActPeek* self, CAutoPed* target, ColResult_t* peekPoint, Vec4* direction);

int32_t CPedActGunCoverCombat_HasAttackToken_00480AB0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_MarkCoverNeeded_00480C30(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateAim_00480C50(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterState9_00480DE0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_TakeAttackToken1_00480EA0(CPedActGunCoverCombat* self, float startDelay, float holdTime);
void CPedActGunCoverCombat_EnterCoverExit_00480F00(CPedActGunCoverCombat* self, int32_t mode, float unused, int32_t a3);
void CPedActGunCoverCombat_EnterCoverExitNear_00481000(CPedActGunCoverCombat* self, int32_t mode, float unused, int32_t a3);
void CPedActGunCoverCombat_EnterWait_00481180(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterFailed_00481230(CPedActGunCoverCombat* self);
int32_t CPedActGunCoverCombat_GetGunCoverState_0042AAE0(CAutoPed* ped);
void CPedActGunCoverCombat_EnterPeek_004816E0(CPedActGunCoverCombat* self, ColResult_t* peekPoint, Vec4* direction);
void CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(CPedActGunCoverCombat* self);
}
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x004D91A0 eax(s0,s1)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x00469BE0 eax(ecx)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049D4D0 eax(ecx)
// @abi 0x0049FE30 void(ecx,s0,s1)
// @abi 0x00481510 eax(ecx)
// @abi 0x0047CF70 eax(s0)
// @abi 0x00496AF0 eax(ecx)
// @abi 0x00494860 void(ecx)
// @abi 0x00494C30 void(ecx)
// @abi 0x00494CB0 eax(ecx)
// @abi 0x00495250 void(ecx)
// @abi 0x00496B00 void(ecx,s0)
// @abi 0x007CF600 void(ecx)
// @abi 0x0042A6D0 eax(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00526AA0 eax(ecx)
// @abi 0x0050C730 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0042BAF6 eax(ecx,s0,s1)
// @abi 0x0051CFC0 eax(ecx,s0,s1,s2,s3)
// @abi 0x0051D020 eax(ecx,s0,s1,s2,s3)
// @abi 0x0051D080 eax(ecx,s0,s1,s2,s3)
// @abi 0x0047D610 eax(ecx)
// @abi 0x00475B80 void(ecx)
// @abi 0x0047BCE0 eax(ecx,s0,s1,s2)
// @abi 0x00480AB0 eax(ecx)
// @abi 0x00480C30 void(ecx)
// @abi 0x00480C50 void(ecx)
// @abi 0x00480DE0 void(ecx)
// @abi 0x00480EA0 void(ecx,s0,s1)
// @abi 0x00480F00 void(ecx,s0,s1,s2)
// @abi 0x00481000 void(ecx,s0,s1,s2)
// @abi 0x00481180 void(ecx)
// @abi 0x00481230 void(ecx)
// @abi 0x0042AAE0 eax(s0)
// @abi 0x004816E0 void(ecx,s0,s1)
// @abi 0x00482FC0 void(ecx)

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

// Changes state, keeps count of how many peds are in each one, and stops the current sub act.
static void ChangeState(CPedActGunCoverCombat* self, int32_t state)
{
    g_NumPedsInState_006EADA4[self->m_state]--;
    self->m_state = state;
    g_NumPedsInState_006EADA4[state]++;
    StopSubAct(self);
}

static bool HasArrived(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation) != 0;
}

static uint32_t ArmedWith(CAutoPed* ped)
{
    return AT(uint32_t, ped->perception, 0x1C);
}

// The act's nav points: where the target is, and the cover it wants.
static CNavPoint* TargetPoint(CPedActGunCoverCombat* self) { return &AT(CNavPoint, self, 0x20); }
static CNavPoint* CoverPoint(CPedActGunCoverCombat* self) { return &AT(CNavPoint, self, 0x58); }

// Type of the ped's last known target position; 0 while the target itself is known.
static int32_t LastTargetPosType(CAutoPed* ped) { return AT(int32_t, ped, 0xFA4); }

static uint8_t* EntityFrame(CEntity* entity) { return *(uint8_t**)entity->clump; }

static float TargetDistance(CPedAct* self)
{
    return CPedAct_GetPedPerception_00474320(self)->targetInfo.distance;
}

static bool HasBodyFlag(CPedAct* self, uint32_t flag)
{
    return (CPedAct_GetPedPerception_00474320(self)->bodyFlags & flag) != 0;
}

static bool HasLineOfFire(CPedAct* self)
{
    return Sub_00496AF0(CPedAct_GetPedMovement_00474300(self)) != 0;
}

static void Normalize(Vec3* v)
{
    const float epsilon = 1e-5f;
    if (__builtin_fabsf(v->x) <= epsilon && __builtin_fabsf(v->y) <= epsilon && __builtin_fabsf(v->z) <= epsilon) {
        return;
    }
    Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

// How far the ped's movement points along the line from itself to the target; above 0 when it gets nearer.
static float MoveTowardsTarget(CPedActGunCoverCombat* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, &self->m_targetPos, &navigation->m_posPos);
    Normalize((Vec3*)&toTarget);

    // The original passes null when the ped has no move direction, which would crash.
    navigation = CPedAct_GetPedNavigation_004742D0(self);
    const Vec3* moveDir = navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
    return Vec3_Dot_0060D8E0((Vec3*)&toTarget, moveDir);
}

// ---- Gun combat from cover ----

// Runs to a point while fighting. The first two peds doing this crouch, and the only one takes attack token 4.
// @fn 0x00481A20 void(ecx,s0,s1)
extern "C" void CPedActGunCoverCombat_EnterMoveToPoint_00481A20(CPedActGunCoverCombat* self, CNavPoint* goal, CNavPoint* lookAt)
{
    ChangeState(self, GUNCOVER_MOVE_TO_POINT);
    self->subAct = nullptr;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);

    // The distance to the second point is worked out but not used.
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, lookAt ? &lookAt->m_pos : nullptr, &navigation->m_posPos);
    Vec3_Length_0060DA40((Vec3*)&delta);

    uint32_t numPeds = g_NumPedsInState_006EADA4[GUNCOVER_MOVE_TO_POINT];
    if (numPeds == 1 && !g_Token4Owner_006EADF0 && !CPedActGunCoverCombat_HasAttackToken_00480AB0(self)) {
        g_Token4Owner_006EADF0 = self->m_pPed;
        g_Token4Expiry_006EAE10 = (float)(AiTimeSeconds() + 4.0);
    }
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = numPeds <= 2 ? 1 : 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;

    if (goal->type == NAVPOINT_NONE) {
        CNavPoint_SetNode_0049D120(goal, CAutoPed_GetCurrentNavNode_0051D480(self->m_pPed->target));
    }
    if (lookAt->type == NAVPOINT_NONE) {
        CNavPoint_SetPed_0049D140(lookAt, self->m_pPed->target);
    }
    navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x0C), navigation, goal, lookAt, 0);
}

// Starts looking for cover from the target. Takes attack token 1 when the ped was hit within the last second.
// @fn 0x00481BB0 void(ecx,s0,s1,s2)
extern "C" void CPedActGunCoverCombat_EnterCoverSeek_00481BB0(CPedActGunCoverCombat* self, int32_t mode, float a2, int32_t a3)
{
    ChangeState(self, GUNCOVER_COVER_SEEK);
    self->subAct = self->m_pCoverSeek;

    CNavPoint threat;
    threat.vtable = (void**)vt_CNavPoint_0063E214;
    threat.m_pos.x = 0.0f;
    threat.m_pos.y = 0.0f;
    threat.m_pos.z = 0.0f;
    threat.posW = 0.0f;
    threat.type = NAVPOINT_NONE;
    threat.reference = nullptr;
    CNavPoint_SetPed_0049D140(&threat, self->m_pPed->target);
    CallThis<void>(VFUNC(self->m_pCoverSeek, 0x18), self->m_pCoverSeek, &threat, TargetPoint(self), mode, a3, a2, 1.5f,
                   (float)(self->m_maxDist - 1.0), 4);

    self->m_stateEnd = (float)(AiTimeSeconds() + 1.0);
    if (AiTimeSeconds() < self->m_pPed->lastHitTime + 1.0) {
        CPedActGunCoverCombat_TakeAttackToken1_00480EA0(self, 0.0f, 10.0f);
    }
}

// Waits crouched in cover for a moment. With other peds in the fight it may take attack token 5.
// @fn 0x00481D10 void(ecx)
extern "C" void CPedActGunCoverCombat_EnterCoverWait_00481D10(CPedActGunCoverCombat* self)
{
    ChangeState(self, GUNCOVER_COVER_WAIT);
    self->subAct = nullptr;
    CCombat_t_CheckNeedsReload_00494C30(CPedAct_GetPedMovement_00474300(self));
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;

    float now = AiTimeSeconds();
    self->m_waitEnd = RandomFloatInRange_0057DC70(1.5f, 3.0f) + now;
    self->m_stateEnd = (float)(AiTimeSeconds() + 1.0);

    if (g_GunCombatPeds_006EAE20.count > 1 && !g_Token5Owner_006EADF4 && !CPedActGunCoverCombat_HasAttackToken_00480AB0(self)) {
        g_Token5Owner_006EADF4 = self->m_pPed;
        now = AiTimeSeconds();
        g_Token5Expiry_006EAE14 = (float)(now + 9.0);
        g_Token5ReadyTime_006EAE18 = RandomFloatInRange_0057DC70(1.5f, 4.5f) + now;
    }
}

// Takes attack token 2 (when alone in the fight) or 3. With allowToken1, half of the time token 1 if it is free.
// @fn 0x00481E60 void(ecx,s0,s1,s2)
extern "C" void CPedActGunCoverCombat_TakeAttackToken2Or3_00481E60(CPedActGunCoverCombat* self, float startDelay, float holdTime,
                                                                   int32_t allowToken1)
{
    if (allowToken1 && RandomIntInRange_0057DBB0(0, 1) == 1 && !g_Token1Owner_006EADE4
        && !CPedActGunCoverCombat_HasAttackToken_00480AB0(self)) {
        CPedActGunCoverCombat_TakeAttackToken1_00480EA0(self, startDelay, holdTime);
        return;
    }
    if (g_GunCombatPeds_006EAE20.count == 1 && !g_Token2Owner_006EADE8
        && !CPedActGunCoverCombat_HasAttackToken_00480AB0(self)) {
        g_Token2Owner_006EADE8 = self->m_pPed;
        float now = AiTimeSeconds();
        g_Token2Expiry_006EAE00 = now + holdTime;
        g_Token2ReadyTime_006EAE04 = now + startDelay;
        return;
    }
    if (!g_Token3Owner_006EADEC && !CPedActGunCoverCombat_HasAttackToken_00480AB0(self)) {
        g_Token2Owner_006EADE8 = nullptr;
        g_Token3Owner_006EADEC = self->m_pPed;
        float now = AiTimeSeconds();
        g_Token3Expiry_006EAE08 = now + holdTime;
        g_Token3ReadyTime_006EAE0C = now + startDelay;
    }
}

// Whether the target is nearer than the minimum distance and the ped, if a body flag is set, still moves towards it.
// @fn 0x00481F70 eax(ecx)
extern "C" int32_t CPedActGunCoverCombat_IsTargetTooClose_00481F70(CPedActGunCoverCombat* self)
{
    if (!(self->param9C > self->m_targetDist)) {
        return 0;
    }
    if (!HasBodyFlag(self, BODY_FLAG_100) && !HasBodyFlag(self, BODY_FLAG_200)) {
        return 1;
    }
    return MoveTowardsTarget(self) > 0.0f;
}

// Whether the target is beyond the maximum distance and the ped, if a body flag is set, moves away from it.
// @fn 0x004820C0 eax(ecx)
extern "C" int32_t CPedActGunCoverCombat_IsTargetTooFar_004820C0(CPedActGunCoverCombat* self)
{
    if (!(self->m_maxDist < self->m_targetDist)) {
        return 0;
    }
    if (!HasBodyFlag(self, BODY_FLAG_100) && !HasBodyFlag(self, BODY_FLAG_200)) {
        return 1;
    }
    return MoveTowardsTarget(self) < 0.0f;
}

// @fn 0x00482830 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void CPedActGunCoverCombat_Start_00482830(CPedActGunCoverCombat* self, word_t unused, const CNavPoint* target, float minDist,
                                                     float maxDist, int32_t a5, int32_t a6)
{
    // The first ped of a fight resets the shared state.
    if (g_GunCombatPeds_006EAE20.count == 0) {
        g_NextState6Time_006EADE0 = 0.0f;
        for (int32_t i = 0; i < GUNCOVER_NUM_STATES; i++) {
            g_NumPedsInState_006EADA4[i] = 0;
        }
    }
    PtrList_t_PushFront_00556F10(&g_GunCombatPeds_006EAE20, self->m_pPed);
    CPed_SelectFirearm_0050C730(self->m_pPed);

    self->m_targetPos = target->m_pos;
    self->targetType = target->type;
    self->targetPtr = target->reference;
    self->m_waitEnd = 0.0f;
    self->m_nextPeekTime = 0.0f;
    AT(int32_t, self, 0x8C) = 2;
    AT(float, self, 0x7C) = 0.0f;
    AT(float, self, 0x84) = 0.0f;

    // Keep the distance range at least 2 wide.
    self->param9C = minDist;
    self->m_maxDist = maxDist;
    if (maxDist < 2.0f) {
        self->m_maxDist = 2.0f;
    }
    float range = self->m_maxDist - minDist;
    if (range < 2.0f) {
        self->m_maxDist = (float)((2.0 - range) + self->m_maxDist);
    }

    self->m_targetDist = 0.0f;
    AT(int32_t, self, 0x90) = a6;
    AT(float, self, 0xAC) = 0.0f;
    AT(int32_t, self, 0x94) = 0;
    AT(int32_t, self, 0x50) = NAVPOINT_NONE;  // the nav point at +3C
    AT(void*, self, 0x54) = nullptr;
    self->m_coverType = NAVPOINT_NONE;
    self->m_coverPtr = nullptr;
    self->m_targetIsPed = 1;
    CPedActGunCoverCombat_MarkCoverNeeded_00480C30(self);

    self->m_state = GUNCOVER_NONE;
    AT(int32_t, self, 0xA8) = a5;
    AT(int32_t, self, 0xB4) = 0;
    AT(int32_t, self, 0xD8) = 1;
    self->m_wallFireEnd = 0;
    self->m_wasWallFiring = false;
    self->m_stateEnd = (float)(AiTimeSeconds() + 1.5);
    AT(float, self, 0x88) = 0.0f;
    AT(float, self, 0xD4) = 0.0f;
    CPedActGunCoverCombat_EnterWait_00481180(self);
    CallThis<void>(VFUNC(self, 0x04), self);  // Update
}

// Leans out of cover if that gives a clear shot from a place within reach of the target. Not with a scoped weapon.
// @fn 0x00482A00 void(ecx)
extern "C" void CPedActGunCoverCombat_TryPeek_00482A00(CPedActGunCoverCombat* self)
{
    int32_t state = self->m_state;
    if (state == GUNCOVER_PEEK || state == GUNCOVER_MOVE_TO_POINT || state == GUNCOVER_COVER_EXIT || state == GUNCOVER_STATE_6) {
        return;
    }
    if (LastTargetPosType(self->m_pPed) != 0) {
        return;
    }
    if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed))) {
        return;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    ColResult_t peekPoint;
    ColResult_t_Constructor_004DEB10(&peekPoint);
    if (!CPedActPeek_HasClearShot_0047BCE0(self->m_pPeek, self->m_pPed->target, &peekPoint, &direction)) {
        return;
    }
    SearchSphere_t reach;
    SearchSphere_t_Constructor_0043EA00(&reach, (const Vec4*)&self->m_targetPos, self->m_maxDist);
    if (Sphere_ContainsPoint_004D91A0(&peekPoint.point, (const ColSphere_t*)&reach)) {
        CPedActGunCoverCombat_EnterPeek_004816E0(self, &peekPoint, &direction);
    }
}

// @fn 0x00482AE0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdatePeek_00482AE0(CPedActGunCoverCombat* self)
{
    // The weapon is up in these peek states and outside the body animations 0x31 to 0x37.
    int32_t peekState = self->m_pPeek->m_state;
    bool drawn = peekState == 4 || peekState == 5 || peekState == 1 || peekState == 0;
    if (!drawn) {
        int32_t bodyState = self->m_pPed->m_pBodyAnim->currentState;
        drawn = bodyState < 0x31 || bodyState > 0x37;
    }
    CPedAct_GetPedMovement_00474300(self)->weaponDrawn = drawn ? 1 : 0;

    if (self->m_pPeek->m_state == 6) {
        CPed_SetPedFlag_004F95C0(self->m_pPed, 0x10000, 0);
        CPed_SetPedFlag_004F95C0(self->m_pPed, 0x20000, 0);
        AT(float, self, 0xC8) = 0.0f;
        self->m_point1Pos.z = 0.0f;
        self->m_point1Pos.y = 0.0f;
        self->m_point1Pos.x = 0.0f;
        if (HasLineOfFire(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
            self->m_waitEnd = AiTimeSeconds();
        } else {
            CPedActGunCoverCombat_EnterWait_00481180(self);
            self->m_nextPeekTime = AiTimeSeconds();
        }
        self->m_stateEnd = AiTimeSeconds();
    }

    if (TargetDistance(self) > 20.0f || TargetDistance(self) < 1.0f) {
        CPedActPeek_Abort_00475B80(self->m_pPeek);
    }
}

// @fn 0x00482CA0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateCoverSeek_00482CA0(CPedActGunCoverCombat* self)
{
    int32_t seekState = self->m_pCoverSeek->m_state;
    if (seekState == 5) {
        CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
        return;
    }
    if (seekState == 4) {
        AT(int32_t, self, 0xB4) = 1;
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    if (IsTargetAimingRecently_0047CF70(self->m_pPed) && self->m_pCoverSeek->m_mode != 1) {
        CPedActGunCoverCombat_EnterCoverSeek_00481BB0(self, 1, 0.0f, 0);
        return;
    }

    // On the way, reload early when the target is far or not aiming.
    float distance = TargetDistance(self);
    if (self->m_pCoverSeek->m_mode == 1 && self->m_pCoverSeek->m_state != 1) {
        if ((distance > 5.0f && !IsTargetAimingRecently_0047CF70(self->m_pPed)) || distance > 10.0f) {
            CCombat_t_CheckClipNearlyEmpty_007CF600(CPedAct_GetPedMovement_00474300(self));
        }
    }

    if (CPedActCoverSeek_IsGoSettled_0047D610(self->m_pCoverSeek) || self->m_pCoverSeek->m_state == 4) {
        AT(int32_t, self, 0xB4) = 1;
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    CPedAct_GetPedMovement_00474300(self)->weaponDrawn = 1;
}

// @fn 0x00482DA0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateCoverWait_00482DA0(CPedActGunCoverCombat* self)
{
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;
    if (CCombat_t_IsClipNearlyEmpty_00494CB0(CPedAct_GetPedMovement_00474300(self))) {
        CPedAct_GetPedMovement_00474300(self)->needsReload = 1;
    }
    if (CPedActGunCoverCombat_IsTargetTooClose_00481F70(self) || CPedActGunCoverCombat_IsTargetTooFar_004820C0(self)) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
        return;
    }

    if (HasLineOfFire(self)) {
        if (AiTimeSeconds() < self->m_stateEnd || HasBodyFlag(self, BODY_FLAG_8000000)) {
            return;
        }
        float waitEnd = self->m_waitEnd;
        if (!(GetGameTimeSeconds_00414DA0() > waitEnd)) {
            return;
        }
        CPedActGunCoverCombat_EnterCoverExit_00480F00(self, 2, -1.0f, 0);
    } else if (!HasBodyFlag(self, BODY_FLAG_8000000) && !CCombat_t_IsClipNearlyEmpty_00494CB0(CPedAct_GetPedMovement_00474300(self))) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
    } else if (CPedSpace_HasCoverList_00481510(Sub_004742F0(self))) {
        CPedActGunCoverCombat_EnterCoverSeek_00481BB0(self, 1, 0.0f, 0);
    } else {
        CPedActGunCoverCombat_EnterWait_00481180(self);
    }
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
}

// @fn 0x00482F00 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateState1_00482F00(CPedActGunCoverCombat* self)
{
    if (CCombat_t_IsClipNearlyEmpty_00494CB0(CPedAct_GetPedMovement_00474300(self))) {
        CPedAct_GetPedMovement_00474300(self)->needsReload = 1;
    }
    if (CPedActGunCoverCombat_IsTargetTooClose_00481F70(self) || CPedActGunCoverCombat_IsTargetTooFar_004820C0(self)) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
        return;
    }

    if (HasLineOfFire(self)) {
        if (HasArrived(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
        }
    } else if (!HasBodyFlag(self, BODY_FLAG_8000000) && !CCombat_t_IsClipNearlyEmpty_00494CB0(CPedAct_GetPedMovement_00474300(self))) {
        CPedActGunCoverCombat_EnterCoverExitNear_00481000(self, 1, -1.0f, 0);
    } else {
        CPedActGunCoverCombat_EnterCoverSeek_00481BB0(self, 1, 0.0f, 0);
    }
}

// Backs away from the target (00480CD0, which the original jumps to).
static void EnterBackAway(CPedActGunCoverCombat* self)
{
    ChangeState(self, GUNCOVER_BACK_AWAY);
    self->subAct = nullptr;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.75f;
    CNavPoint target;
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    CNavTactics_BackAwayFrom_0049FE30(CPedAct_GetPedNavigation_004742D0(self), &target.m_pos, 7.0f);
}

// @fn 0x004832A0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateFailed_004832A0(CPedActGunCoverCombat* self)
{
    if (LastTargetPosType(self->m_pPed) != 0) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    if (AiTimeSeconds() < self->m_stateEnd) {
        return;
    }
    if (CPedActGunCoverCombat_IsTargetTooFar_004820C0(self)) {
        CPedActGunCoverCombat_EnterState9_00480DE0(self);
        return;
    }
    if (CPedActGunCoverCombat_IsTargetTooClose_00481F70(self) && CNavPoint_IsTargetValid_00469BE0(TargetPoint(self))
        && !HasLineOfFire(self)) {
        EnterBackAway(self);
        return;
    }
    if (AiTimeSeconds() > self->m_failedEnd) {
        if (HasLineOfFire(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
            self->m_waitEnd = GetGameTimeSeconds_00414DA0();
        } else {
            CPedActGunCoverCombat_EnterWait_00481180(self);
            self->m_nextPeekTime = GetGameTimeSeconds_00414DA0();
        }
        self->m_stateEnd = GetGameTimeSeconds_00414DA0();
    }
}

// @fn 0x004833D0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateMoveToPoint_004833D0(CPedActGunCoverCombat* self)
{
    if (self->targetType != NAVPOINT_PED
        && (CPedActGunCoverCombat_IsTargetTooFar_004820C0(self) || CPedActGunCoverCombat_IsTargetTooClose_00481F70(self))) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
        return;
    }
    if (LastTargetPosType(self->m_pPed) == 0) {
        if (HasLineOfFire(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
        } else {
            CPedActGunCoverCombat_EnterWait_00481180(self);
        }
        return;
    }

    CPedActGunCoverCombat_UpdateAim_00480C50(self);
    if (CNavTactics_IsStopped_0049D4D0(CPedAct_GetPedNavigation_004742D0(self))) {
        CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(self);
    }
    if (HasArrived(self)) {
        if (HasLineOfFire(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
        } else {
            CPedActGunCoverCombat_EnterWait_00481180(self);
        }
        CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(self);
        return;
    }
    int32_t drawn = AiTimeSeconds() < AT(float, self, 0xD4) ? 1 : 0;
    CPedAct_GetPedMovement_00474300(self)->weaponDrawn = drawn;
}

// Runs the cover seek act towards the cover point, if there is one, and takes an attack token.
// @fn 0x00483630 void(ecx)
extern "C" void CPedActGunCoverCombat_EnterState6_00483630(CPedActGunCoverCombat* self)
{
    g_State6Entered_006EAE1C = 1;
    ChangeState(self, GUNCOVER_STATE_6);
    self->subAct = self->m_pCoverSeek;
    if (self->m_coverType != NAVPOINT_NONE) {
        CallThis<void>(VFUNC(self->m_pCoverSeek, 0x18), self->m_pCoverSeek, CoverPoint(self), TargetPoint(self), 2, 0, -1.0f,
                       (float)(self->param9C + 1.0), (float)(self->m_maxDist - 1.0), 4);
    }
    CCombat_t_CheckNeedsReload_00494C30(CPedAct_GetPedMovement_00474300(self));

    // The next time depends on whether the target has a gun and on a word of its condition.
    float now = AiTimeSeconds();
    if (now > g_NextState6Time_006EADE0) {
        CAutoPed* ped = self->m_pPed;
        if (ArmedWith(ped->target) & ARMED_GUN) {
            if (AT(int32_t, ped->aiTimers, 0x68) == 1) {
                g_NextState6Time_006EADE0 = RandomFloatInRange_0057DC70(12.0f, 17.0f) + now;
            } else {
                g_NextState6Time_006EADE0 = RandomFloatInRange_0057DC70(6.0f, 12.0f) + now;
            }
        } else {
            g_NextState6Time_006EADE0 = (float)(now + 1.5);
        }
    }

    self->m_stateEnd = AiTimeSeconds();
    float holdTime = RandomFloatInRange_0057DC70(4.5f, 8.0f);
    float startDelay = RandomFloatInRange_0057DC70(2.0f, 4.0f);
    CPedActGunCoverCombat_TakeAttackToken2Or3_00481E60(self, startDelay, holdTime, 0);
}

static CAutoPed* NextGunCombatPed()
{
    PtrListNode_t* node = g_GunCombatPeds_006EAE20.cursor;
    if (!node) {
        return nullptr;
    }
    g_GunCombatPeds_006EAE20.cursor = node->next;
    return (CAutoPed*)node->data;
}

// Whether another ped of the fight, not one waiting in cover, is behind this one: the line from
// that ped to this one points along this one's forward axis. The wait state then crouches (00484070).
// @fn 0x00483810 eax(ecx)
extern "C" int32_t CPedActGunCoverCombat_IsAllyBehind_00483810(CPedActGunCoverCombat* self)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    g_GunCombatPeds_006EAE20.cursor = g_GunCombatPeds_006EAE20.head;
    while (CAutoPed* ped = NextGunCombatPed()) {
        if (CPedActGunCoverCombat_GetGunCoverState_0042AAE0(ped) == GUNCOVER_COVER_WAIT) {
            continue;
        }
        Vec3_Sub_0060D830(&delta, EntityFrame(self->m_pPed) + 0x70, EntityFrame(ped) + 0x70);
        if (Vec3_Dot_0060D8E0((Vec3*)&delta, (Vec3*)(EntityFrame(self->m_pPed) + 0x60)) > 0.0f) {
            return 1;
        }
    }
    return 0;
}

// Leaves the fight: stops the sub act, puts the ped's combat settings back and gives up its attack token.
// @fn 0x004848C0 void(ecx)
extern "C" void CPedActGunCoverCombat_Stop_004848C0(CPedActGunCoverCombat* self)
{
    g_NumPedsInState_006EADA4[self->m_state]--;
    PtrList_t_RemoveData_005F4450(&g_GunCombatPeds_006EAE20, self->m_pPed);
    CPedAct_GetPedMovement_00474300(self)->longerBursts = 0;
    StopSubAct(self);
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x164) = 0;
    AT(int32_t, self, 0x50) = NAVPOINT_NONE;  // the nav point at +3C
    AT(void*, self, 0x54) = nullptr;
    self->m_coverType = NAVPOINT_NONE;
    self->m_coverPtr = nullptr;
    self->m_pPed->autoPedFlags &= ~AUTOPED_WANTS_COVER;
    CPedAct_GetPedMovement_00474300(self)->weaponDrawn = 0;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;

    CAutoPed* ped = self->m_pPed;
    if (g_Token1Owner_006EADE4 == ped) {
        g_Token1Owner_006EADE4 = nullptr;
    } else if (g_Token2Owner_006EADE8 == ped) {
        g_Token2Owner_006EADE8 = nullptr;
    } else if (g_Token3Owner_006EADEC == ped) {
        g_Token3Owner_006EADEC = nullptr;
    } else if (g_Token4Owner_006EADF0 == ped) {
        g_Token4Owner_006EADF0 = nullptr;
    } else if (g_Token5Owner_006EADF4 == ped) {
        g_Token5Owner_006EADF4 = nullptr;
    }
}

// ---- Blind gun combat ----

// Shared by the start functions: sets both nav points and starts walking to the node. Without a
// position to fight from, the node is used for that too.
// @fn 0x00482210 void(ecx,s0,s1,s2)
extern "C" void CPedActBlindGunCombat_StartCommon_00482210(CPedActBlindGunCombat* self, void* node, const void* from, float distance)
{
    self->m_atPed = 0;
    CNavPoint* fromPoint = &AT(CNavPoint, self, 0x10);
    CNavPoint* nodePoint = &AT(CNavPoint, self, 0x2C);
    Vec4 position;
    if (from) {
        position = *(const Vec4*)from;
        position.y += 1.0f;
        fromPoint->type = NAVPOINT_POSITION;
        fromPoint->reference = &position;  // the original leaves this pointer to its own stack behind
        CNavPoint_SetPosition_0049CF30(fromPoint, (const Vec3*)&position);
    } else {
        CNavPoint_SetNode_0049D120(fromPoint, node);
    }
    CNavPoint_SetNode_0049D120(nodePoint, node);
    AT(float, self, 0x70) = distance;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = 0.5f;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);

    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x0C), navigation, nodePoint, fromPoint, 0);
    AT(int32_t, self, 0x68) = 0;
    self->m_state = 0;
    self->m_startTime = AiTimeSeconds();
}

// Makes another ped attack the same place, with a gun or by hand depending on what it holds.
// @fn 0x00482700 void(ecx,s0)
extern "C" void CPedActBlindGunCombat_GiveTo_00482700(CPedActBlindGunCombat* self, CAutoPed* ped)
{
    uint32_t armedWith = ArmedWith(ped);
    const Vec3* from = &self->m_fromPos;
    float distance = AT(float, self, 0x70);
    if (armedWith & ARMED_GUN) {
        switch (self->m_targetType) {
        case NAVPOINT_PED:
            CAutoPed_StartBlindGunCombatC_0051D080(ped, self->m_nodePtr, from, (CAutoPed*)self->m_targetPtr, distance);
            break;
        case NAVPOINT_POSITION:
            CAutoPed_StartBlindGunCombatA_0051CFC0(ped, self->m_nodePtr, from, &self->m_targetPos, distance);
            break;
        case NAVPOINT_ENTITY:
            CAutoPed_StartBlindGunCombatB_0051D020(ped, self->m_nodePtr, from, (CEntity*)self->m_targetPtr, distance);
            break;
        }
    } else if (armedWith & ARMED_MELEE) {
        CAutoPed_StartBlindMeleeCombat_0042BAF6(ped, self->m_nodePtr, from);
    }
}

// ---- Blind melee combat ----

static bool IsBodyAnim1DOr1E(CAutoPed* ped)
{
    int32_t state = ped->m_pBodyAnim->currentState;
    return state == 0x1D || state == 0x1E;
}

// Walks to the remembered place, swings at it once, and is then done.
// @fn 0x00485170 void(ecx)
extern "C" void CPedActBlindMeleeCombat_Update_00485170(CPedActBlindMeleeCombat* self)
{
    Vec4 position = *(const Vec4*)&self->m_targetPos;
    CCombat_t_SetTargetPosition_00496B00(CPedAct_GetPedMovement_00474300(self), (Vec3*)&position);
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x144) = 0;

    switch (self->m_state) {
    case BLINDMELEE_GO:
        if (HasArrived(self)) {
            CCombat_t_FireNow_00495250(CPedAct_GetPedMovement_00474300(self));
            if (IsBodyAnim1DOr1E(self->m_pPed) || CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(self->m_pPed->m_pTorsoAnim)) {
                self->m_state = BLINDMELEE_ATTACK;
                CCombat_t_ClearTarget_00494860(CPedAct_GetPedMovement_00474300(self));
            }
        }
        break;

    case BLINDMELEE_ATTACK:
        if (!IsBodyAnim1DOr1E(self->m_pPed)) {
            int32_t torsoState = self->m_pPed->m_pTorsoAnim->m_state;
            if (torsoState < 6 || torsoState > 9) {
                self->m_state = BLINDMELEE_DONE;
            }
        }
        break;

    case BLINDMELEE_BACK_AWAY:
        CNavTactics_BackAwayFrom_0049FE30(CPedAct_GetPedNavigation_004742D0(self), &self->m_targetPos, 3.0f);
        if (HasArrived(self) || AT(int32_t, CPedAct_GetPedNavigation_004742D0(self), 0x448) != 0) {
            AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
            self->m_state = BLINDMELEE_DONE;
        }
        break;
    }
}
