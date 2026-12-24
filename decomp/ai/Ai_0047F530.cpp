// The per-frame updates of the armed ped acts: running to cover (CPedActCoverSeek), leaving it
// (CPedActCoverExit), shooting at a remembered place (CPedActBlindGunCombat) and the gun fight from
// cover (CPedActGunCoverCombat), plus the test whether a melee fighter should dodge.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/PtrList_t.h"

enum NavPointType {
    NAVPOINT_PED = 0,
    NAVPOINT_ENTITY = 1,
    NAVPOINT_POSITION = 3,
    NAVPOINT_4 = 4,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};

enum CoverSeekState {
    COVERSEEK_STATE_0 = 0,
    COVERSEEK_MOVE_TO_NODE = 1,
    COVERSEEK_STATE_2 = 2,
    COVERSEEK_GO = 3,
    COVERSEEK_STATE_4 = 4,
    COVERSEEK_STATE_5 = 5,
};

enum CoverExitState {
    COVEREXIT_STATE_0 = 0,
    COVEREXIT_MOVE_TO_NODE = 1,
    COVEREXIT_GO_TO_TARGET = 2,
    COVEREXIT_BACK_AWAY = 3,
    COVEREXIT_STATE_4 = 4,
    COVEREXIT_STATE_5 = 5,
    COVEREXIT_DONE = 6,
    COVEREXIT_FAILED = 7,
};

enum BlindGunState {
    BLINDGUN_GO = 0,
    BLINDGUN_SHOOT = 1,
    BLINDGUN_START_APPROACH = 2,
    BLINDGUN_APPROACH = 3,
};

enum GunCoverState {
    GUNCOVER_COVER_SEEK = 0,
    GUNCOVER_STATE_1 = 1,
    GUNCOVER_COVER_WAIT = 2,
    GUNCOVER_COVER_EXIT = 3,
    GUNCOVER_COVER_EXIT_NEAR = 4,
    GUNCOVER_WAIT = 5,
    GUNCOVER_STATE_6 = 6,
    GUNCOVER_MOVE_TO_POINT = 7,
    GUNCOVER_APPROACH = 8,
    GUNCOVER_STATE_9 = 9,
    GUNCOVER_STATE_0A = 0x0A,
    GUNCOVER_PEEK = 0x0B,
    GUNCOVER_FAILED = 0x0C,
    GUNCOVER_BACK_AWAY = 0x0D,
    GUNCOVER_NUM_STATES = 0x0F,
};

// CPedBodyAnim_t::currentState
enum BodyState {
    BT_DIE = 0x0E,
    BT_FALL_DIE = 0x2D,
    BT_FALL_DIE_DAMAGE = 0x2E,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_FIRE = 0x37,
};

// CPedTorsoAnim_t::m_state
enum TorsoState {
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK2 = 7,
    TT_MELEE_ATTACK3 = 8,
};
// In each attack state the quick swings come first in the animation list, then the hard ones.
static const int32_t FIRST_HARD_ANIM1 = 0x6F;
static const int32_t FIRST_HARD_ANIM2 = 0x87;
static const int32_t FIRST_HARD_ANIM3 = 0x9C;

static const uint32_t ENTITY_FLAG_8 = 8;  // CEntity::flags
static const uint32_t AUTOPED_WANTS_COVER = 0x80;  // CAutoPed::autoPedFlags
// CItemPerception::flags: what the ped is armed with
static const uint32_t ARMED_GUN = 1;
static const uint32_t ARMED_MELEE = 2;
// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_40 = 0x40;
static const uint32_t BODY_FLAG_100 = 0x100;
static const uint32_t BODY_FLAG_200 = 0x200;
static const uint32_t BODY_FLAG_8000000 = 0x8000000;
// CRelativePerception_t::flags and flags2
static const uint32_t RELATIVE_FLAG_8000 = 0x8000;
static const uint32_t RELATIVE_FLAG2_10000 = 0x10000;

static const float RUN_SPEED = 0.75f;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern PtrList_t g_OccupiedNavNodes_006EAF1C;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

// Gun combat, shared by every ped that is in it.
extern uint32_t g_NumPedsInState_006EADA4[GUNCOVER_NUM_STATES];
extern float g_NextState6Time_006EADE0;
extern CAutoPed* g_Token1Owner_006EADE4;
extern CAutoPed* g_Token2Owner_006EADE8;
extern CAutoPed* g_Token3Owner_006EADEC;
extern CAutoPed* g_Token4Owner_006EADF0;
extern CAutoPed* g_Token5Owner_006EADF4;
extern int32_t g_State6Entered_006EAE1C;
extern int32_t g_CoverNeeded_006892F8;
extern int32_t g_WallFireMinBurstMs_0068933C;
extern uint32_t g_WallFirePauseMs_007895B8;

float GetGameTimeSeconds_00414DA0();
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
float Vec3_Length_0060DA40(const Vec3* v);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);

void CPedAct_Update_00474390(CPedAct* self);
CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CPedSpace* Sub_004742F0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);

void CNavPoint_RefreshPosition_004691FC(CNavPoint* self);
int32_t CNavPoint_IsTargetValid_00469BE0(CNavPoint* self);
void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec3* position);
void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, void* formationPoint);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_SetPed_0049D140(CNavPoint* self, void* ped);

int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node);  // works on any list
void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
void* CNavigation_GetSecondPathNode_0049B290(CNavigation* self);
void CNavTactics_GoToPed_0049DA10(CNavTactics* self, void* ped, const Vec3* position);
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
int32_t CPedSpace_HasCoverList_00481510(CPedSpace* self);
int32_t CPedSpace_IsNodeSearchValid_004A1830(CPedSpace* self);
int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec3* point);
void CGunPerception_GetFireRangeByWeapon_004A6390(CGunPerception* self, float* nearRange, float* farRange);
int32_t IsTargetAimingAtPed_0047CD20(CAutoPed* ped);

int32_t CCombat_t_UpdateLineOfFire_0041E223(CCombat_t* self);
int32_t CCombat_t_IsClipNearlyEmpty_00494CB0(CCombat_t* self);
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point);
word_t Sub_00496AF0(CCombat_t* self);  // updates the line of fire and returns whether it is clear
void CCombat_t_CheckClipNearlyEmpty_007CF600(CCombat_t* self);
int32_t CPed_SelectFirearm_0050C730(CPed* self);
uint32_t CMeleeTraits_PickAttack_00473C70(CMeleeTraits* self, int32_t lastAction);

int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsWallFireRightAnim_007CD200(CPedBodyAnim_t* self);
int32_t CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(CPedTorsoAnim_t* self);

void CPedActCoverSeek_EnterMoveToNode_0047D630(CPedActCoverSeek* self, void* node);
void CPedActCoverSeek_EnterState5_0047E1E0(CPedActCoverSeek* self);
void CPedActCoverSeek_EnterGo_0047E270(CPedActCoverSeek* self);
void CPedActCoverSeek_EnterState4_0047E420(CPedActCoverSeek* self);
void* CPedActCoverSeek_FindCover_0047EFD0(CPedActCoverSeek* self);

void CPedActCoverExit_EnterState0_0047D940(CPedActCoverExit* self);
void CPedActCoverExit_EnterMoveToNode_0047D9A0(CPedActCoverExit* self, void* node);
void CPedActCoverExit_EnterState2_0047DA50(CPedActCoverExit* self);
void CPedActCoverExit_EnterState3_0047DAE0(CPedActCoverExit* self);
void CPedActCoverExit_EnterDone_0047DB60(CPedActCoverExit* self);
void* CPedActCoverExit_FindExitNode_0047EFE0(CPedActCoverExit* self, int32_t mode, float distance);
void CPedActCoverExit_UpdateState3_0047FB90(CPedActCoverExit* self);
void CPedActCoverExit_UpdateState2_0047FD30(CPedActCoverExit* self);

CAutoPed* CPedActGunCoverCombat_GetToken3Owner_00480AF0();
CAutoPed* CPedActGunCoverCombat_GetToken2Owner_00480B70();
void CPedActGunCoverCombat_MarkCoverNeeded_00480C30(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateAim_00480C50(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterApproach_00480D60(CPedActGunCoverCombat* self, float distance);
void CPedActGunCoverCombat_EnterState9_00480DE0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterCoverExit_00480F00(CPedActGunCoverCombat* self, int32_t mode, float dirCosine, const Vec4* direction);
void CPedActGunCoverCombat_EnterWait_00481180(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterFailed_00481230(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateCoverExit_00481820(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateCoverExitNear_004819D0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterMoveToPoint_00481A20(CPedActGunCoverCombat* self, CNavPoint* goal, CNavPoint* lookAt);
void CPedActGunCoverCombat_EnterCoverSeek_00481BB0(CPedActGunCoverCombat* self, int32_t mode, float a2, int32_t a3);
void CPedActGunCoverCombat_EnterCoverWait_00481D10(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_TakeAttackToken2Or3_00481E60(CPedActGunCoverCombat* self, float startDelay, float holdTime, int32_t allowToken1);
int32_t CPedActGunCoverCombat_IsTargetTooClose_00481F70(CPedActGunCoverCombat* self);
int32_t CPedActGunCoverCombat_IsTargetTooFar_004820C0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_TryPeek_00482A00(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdatePeek_00482AE0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateCoverSeek_00482CA0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateCoverWait_00482DA0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateState1_00482F00(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateFailed_004832A0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateMoveToPoint_004833D0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateApproach_004834F0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateState0A_00483530(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateState0D_00483580(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterState6_00483630(CPedActGunCoverCombat* self);
int32_t CPedActGunCoverCombat_IsAllyBehind_00483810(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateTargetPoints_004839F0(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_UpdateState9_00484390(CPedActGunCoverCombat* self);
}
// @abi 0x00414DA0 st0()
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D5630 eax(ecx)
// @abi 0x00474390 void(ecx)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x004691FC void(ecx)
// @abi 0x00469BE0 eax(ecx)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D0D0 void(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x00476DB0 eax(ecx,s0)
// @abi 0x004031F6 eax(ecx)
// @abi 0x0049B290 eax(ecx)
// @abi 0x0049DA10 void(ecx,s0,s1)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x00481510 eax(ecx)
// @abi 0x004A1830 eax(ecx)
// @abi 0x004A2C00 eax(ecx,s0)
// @abi 0x004A6390 void(ecx,s0,s1)
// @abi 0x0047CD20 eax(s0)
// @abi 0x0041E223 eax(ecx)
// @abi 0x00494CB0 eax(ecx)
// @abi 0x00496050 eax(ecx)
// @abi 0x00496090 void(ecx,s0)
// @abi 0x00496AF0 eax(ecx)
// @abi 0x007CF600 void(ecx)
// @abi 0x0050C730 eax(ecx)
// @abi 0x00473C70 eax(ecx,s0)
// @abi 0x00402B00 eax(ecx)
// @abi 0x00410BB5 eax(ecx)
// @abi 0x007CD180 eax(ecx)
// @abi 0x007CD200 eax(ecx)
// @abi 0x0041DF00 eax(ecx)
// @abi 0x0047D630 void(ecx,s0)
// @abi 0x0047E1E0 void(ecx)
// @abi 0x0047E270 void(ecx)
// @abi 0x0047E420 void(ecx)
// @abi 0x0047EFD0 eax(ecx)
// @abi 0x0047D940 void(ecx)
// @abi 0x0047D9A0 void(ecx,s0)
// @abi 0x0047DA50 void(ecx)
// @abi 0x0047DAE0 void(ecx)
// @abi 0x0047DB60 void(ecx)
// @abi 0x0047EFE0 eax(ecx,s0,s1)
// @abi 0x0047FB90 void(ecx)
// @abi 0x0047FD30 void(ecx)
// @abi 0x00480AF0 eax()
// @abi 0x00480B70 eax()
// @abi 0x00480C30 void(ecx)
// @abi 0x00480C50 void(ecx)
// @abi 0x00480D60 void(ecx,s0)
// @abi 0x00480DE0 void(ecx)
// @abi 0x00480F00 void(ecx,s0,s1,s2)
// @abi 0x00481180 void(ecx)
// @abi 0x00481230 void(ecx)
// @abi 0x00481820 void(ecx)
// @abi 0x004819D0 void(ecx)
// @abi 0x00481A20 void(ecx,s0,s1)
// @abi 0x00481BB0 void(ecx,s0,s1,s2)
// @abi 0x00481D10 void(ecx)
// @abi 0x00481E60 void(ecx,s0,s1,s2)
// @abi 0x00481F70 eax(ecx)
// @abi 0x004820C0 eax(ecx)
// @abi 0x00482A00 void(ecx)
// @abi 0x00482AE0 void(ecx)
// @abi 0x00482CA0 void(ecx)
// @abi 0x00482DA0 void(ecx)
// @abi 0x00482F00 void(ecx)
// @abi 0x00482FC0 void(ecx)
// @abi 0x004832A0 void(ecx)
// @abi 0x004833D0 void(ecx)
// @abi 0x004834F0 void(ecx)
// @abi 0x00483530 void(ecx)
// @abi 0x00483580 void(ecx)
// @abi 0x00483630 void(ecx)
// @abi 0x00483810 eax(ecx)
// @abi 0x004839F0 void(ecx)
// @abi 0x00484390 void(ecx)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// Whether the point refers to something that can move.
static bool FollowsTarget(const CNavPoint* point)
{
    if (point->type == NAVPOINT_ENTITY) {
        return (((const CEntity*)point->reference)->flags & ENTITY_FLAG_8) == 0;
    }
    return point->type == NAVPOINT_PED || point->type == NAVPOINT_4 || point->type == NAVPOINT_FORMATION;
}

// Moves the point to where its ped or formation place is now. Entities are not followed.
static void RefreshPoint(CNavPoint* point)
{
    if (!FollowsTarget(point)) {
        return;
    }
    if (point->type == NAVPOINT_PED) {
        CNavPoint_SetPed_0049D140(point, point->reference);
    } else if (point->type == NAVPOINT_FORMATION) {
        CNavPoint_SetFormationPoint_0049D0D0(point, point->reference);
    }
}

static Vec4 Difference(const Vec3* a, const Vec3* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&result, a, b);
    return result;
}

static float Length(const Vec4& v) { return Vec3_Length_0060DA40((const Vec3*)&v); }
static float Dot(const Vec4& a, const Vec3* b) { return Vec3_Dot_0060D8E0((const Vec3*)&a, b); }

// Leaves a vector of no length alone.
static void Normalize(Vec3* v)
{
    const float epsilon = 1e-5f;
    if (__builtin_fabsf(v->x) <= epsilon && __builtin_fabsf(v->y) <= epsilon && __builtin_fabsf(v->z) <= epsilon) {
        return;
    }
    Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

static const Vec3* PedPosition(CPedAct* self)
{
    return &CPedAct_GetPedNavigation_004742D0(self)->m_posPos;
}

// The direction the ped moves in, or null when there is none (the dot product then crashes, as in the original).
static const Vec3* MoveDirection(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
}

static bool HasArrived(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation) != 0;
}

// Whether the ped is on its way to a node that another ped is at.
static bool IsGoalNodeOccupied(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation) == 0
        && CNavigation_IsNodeInPath_00476DB0(&g_OccupiedNavNodes_006EAF1C, navigation->m_pDestTarget);
}

static bool HasLineOfFire(CPedAct* self)
{
    return Sub_00496AF0(CPedAct_GetPedMovement_00474300(self)) != 0;
}

static bool IsClipNearlyEmpty(CPedAct* self)
{
    return CCombat_t_IsClipNearlyEmpty_00494CB0(CPedAct_GetPedMovement_00474300(self)) != 0;
}

// Type of the ped's last known target position; 0 while the target itself is known.
static int32_t LastTargetPosType(CAutoPed* ped) { return AT(CNavPoint, ped->targetNavPoint, 0).type; }

static CPedPerception_t* PerceptionOf(CAutoPed* ped) { return (CPedPerception_t*)ped->perception; }

// ---- Running to cover ----

// Looks for a node to take cover at, and gives up when the ped is stuck, when another ped took its
// node, or when it leaves the allowed range of distances to the threat.
// @fn 0x0047F530 void(ecx)
extern "C" void CPedActCoverSeek_Update_0047F530(CPedActCoverSeek* self)
{
    self->m_pPed->autoPedFlags |= AUTOPED_WANTS_COVER;
    CPedAct_Update_00474390(self);
    RefreshPoint(&AT(CNavPoint, self, 0x24));
    CNavPoint* targetPoint = &AT(CNavPoint, self, 0x40);
    RefreshPoint(targetPoint);

    if (CPedAct_GetPedNavigation_004742D0(self)->m_isStuck || IsGoalNodeOccupied(self)) {
        CPedActCoverSeek_EnterState4_0047E420(self);
    } else if (self->m_state == COVERSEEK_GO || self->m_state == COVERSEEK_MOVE_TO_NODE) {
        Vec4 toThreat = Difference(&self->m_threatPos, PedPosition(self));
        float distance = Length(toThreat);
        Difference(&self->m_targetPos, PedPosition(self));  // not used

        if (distance > self->m_maxDist && Dot(toThreat, MoveDirection(self)) < 0.0f) {
            CPedActCoverSeek_EnterState4_0047E420(self);
        } else if (distance < self->m_minDist && Dot(toThreat, MoveDirection(self)) > 0.0f) {
            CPedActCoverSeek_EnterState4_0047E420(self);
        }
    }

    bool hasMeleeWeapon = (CPedAct_GetPedPerception_00474320(self)->items.flags & ARMED_MELEE) != 0;
    switch (self->m_state) {
    case COVERSEEK_STATE_0:
        if (void* node = CPedActCoverSeek_FindCover_0047EFD0(self)) {
            CPedActCoverSeek_EnterMoveToNode_0047D630(self, node);
        } else if (CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self))) {
            CPedActCoverSeek_EnterState5_0047E1E0(self);
        } else {
            CPedActCoverSeek_EnterGo_0047E270(self);
        }
        break;

    case COVERSEEK_MOVE_TO_NODE:
    case COVERSEEK_STATE_2:
        if (HasArrived(self)) {
            CPedActCoverSeek_EnterState5_0047E1E0(self);
        }
        break;

    case COVERSEEK_GO:
        if (void* node = CPedActCoverSeek_FindCover_0047EFD0(self)) {
            CPedActCoverSeek_EnterMoveToNode_0047D630(self, node);
        } else {
            CPedActGo* go = self->m_pGo;
            bool goEnded = go->m_state == 0 || go->m_state == 2;
            if (!goEnded && CallThis<int32_t>(VFUNC(go, 0x18), go)) {
                goEnded = self->m_pGo->m_state != 0;
            }
            if (goEnded) {
                CPedActCoverSeek_EnterState4_0047E420(self);
            } else if (AT(int32_t, self, 0x94)) {
                self->m_state = COVERSEEK_STATE_0;
                CPedActCoverSeek_EnterGo_0047E270(self);
            }
        }
        break;

    case COVERSEEK_STATE_4:
        if (void* node = CPedActCoverSeek_FindCover_0047EFD0(self)) {
            CPedActCoverSeek_EnterMoveToNode_0047D630(self, node);
        }
        break;

    case COVERSEEK_STATE_5: {
        // Stays while it can shoot at the target, or, without a melee weapon, while the line to it is blocked.
        int32_t stay;
        if (hasMeleeWeapon) {
            AT(float, CPedAct_GetPedMovement_00474300(self), 0x38) = 0.0f;
            stay = CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self));
        } else {
            stay = CPedSpace_IsLineBlocked_004A2C00(Sub_004742F0(self), &self->m_targetPos);
        }
        if (!stay) {
            CPedActCoverSeek_EnterGo_0047E270(self);
        }
        break;
    }
    }

    if (hasMeleeWeapon && !HasArrived(self)) {
        const CNavTactics* navigation = (const CNavTactics*)self->m_pPed->navigation;
        Length(Difference(&self->m_targetPos, &navigation->m_posPos));  // not used
        CCombat_t_SetTarget_00496090(CPedAct_GetPedMovement_00474300(self), targetPoint);
    }
}

// ---- Leaving cover ----

// Whether the distance is inside the act's range, half a metre from either end.
static bool IsWellInRange(CPedActCoverExit* self, float distance)
{
    return AT(float, self, 0x20) - 0.5 > distance && AT(float, self, 0x1C) + 0.5 < distance;
}

// Chooses how to leave: to a node, or straight to the target, or backwards when the threat is too near.
// @fn 0x0047F960 void(ecx)
extern "C" void CPedActCoverExit_UpdateState0_0047F960(CPedActCoverExit* self)
{
    void* node = CPedActCoverExit_FindExitNode_0047EFE0(self, self->m_mode, AT(float, self, 0x78));
    if (node) {
        CPedActCoverExit_EnterMoveToNode_0047D9A0(self, node);
        return;
    }
    if (!CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self))) {
        CPedActCoverExit_EnterDone_0047DB60(self);
        return;
    }

    bool goToTarget;
    if (self->m_threatPtr == self->m_targetPtr) {
        float distance = Length(Difference(&self->m_threatPos, PedPosition(self)));
        goToTarget = IsWellInRange(self, distance) || !(AT(float, self, 0x1C) > distance);
    } else {
        // The target must be at a good distance from the threat, or lie on the threat's side of the ped.
        Vec4 threatToTarget = Difference(&self->m_targetPos, &self->m_threatPos);
        Vec4 toThreat = Difference(&self->m_threatPos, PedPosition(self));
        Vec4 toTarget = Difference(&self->m_targetPos, PedPosition(self));
        goToTarget = IsWellInRange(self, Length(threatToTarget)) || Dot(toTarget, (const Vec3*)&toThreat) > 0.0f;
    }
    if (goToTarget) {
        CPedActCoverExit_EnterState2_0047DA50(self);
    } else {
        CPedActCoverExit_EnterState3_0047DAE0(self);
    }
}

// @fn 0x004804E0 void(ecx)
extern "C" void CPedActCoverExit_Update_004804E0(CPedActCoverExit* self)
{
    self->m_pPed->autoPedFlags |= AUTOPED_WANTS_COVER;
    CPedAct_Update_00474390(self);
    RefreshPoint(&AT(CNavPoint, self, 0x24));

    // The target point follows the ped's own target only while that is known.
    CNavPoint* targetPoint = &AT(CNavPoint, self, 0x40);
    if (self->m_targetType == NAVPOINT_PED && self->m_targetPtr == self->m_pPed->target
        && LastTargetPosType(self->m_pPed) == NAVPOINT_PED && CNavPoint_IsTargetValid_00469BE0(targetPoint)) {
        CNavPoint_RefreshPosition_004691FC(targetPoint);
    }

    // None of these are used.
    Length(Difference(&self->m_threatPos, PedPosition(self)));
    Difference(&self->m_targetPos, PedPosition(self));
    Difference(&self->m_targetPos, &self->m_threatPos);

    bool blocked = CPedAct_GetPedNavigation_004742D0(self)->m_isStuck != 0;
    if (!blocked && IsGoalNodeOccupied(self)) {
        // A node taken by the ped itself is fine.
        CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
        void* goalNode = navigation->m_destType == NAVPOINT_NONE ? nullptr : navigation->m_pDestTarget;
        blocked = goalNode != (void*)CPedAct_GetPedNavigation_004742D0(self)->m_pCurrentNode;
    }
    if (blocked) {
        CPedActCoverExit_EnterState2_0047DA50(self);
    }
    CCombat_t_SetTarget_00496090(CPedAct_GetPedMovement_00474300(self), targetPoint);

    switch (self->m_state) {
    case COVEREXIT_STATE_0:
        CPedActCoverExit_UpdateState0_0047F960(self);
        break;
    case COVEREXIT_MOVE_TO_NODE:
    case COVEREXIT_STATE_4:
        if (HasArrived(self)) {
            CPedActCoverExit_EnterDone_0047DB60(self);
        }
        break;
    case COVEREXIT_GO_TO_TARGET:
        CPedActCoverExit_UpdateState2_0047FD30(self);
        break;
    case COVEREXIT_BACK_AWAY:
        CPedActCoverExit_UpdateState3_0047FB90(self);
        break;
    case COVEREXIT_STATE_5:
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        if ((CPedAct_GetPedPerception_00474320(self)->bodyFlags & BODY_FLAG_40) && HasLineOfFire(self)
            && !CPedBodyAnim_t_IsInWallState_00402B00(self->m_pPed->target->m_pBodyAnim)) {
            CPedActCoverExit_EnterState0_0047D940(self);
        }
        break;
    case COVEREXIT_DONE:
        // Starts again when the target has come out into the open.
        if (!CPedBodyAnim_t_IsInWallState_00402B00(self->m_pPed->target->m_pBodyAnim)) {
            AT(float, CPedAct_GetPedMovement_00474300(self), 0x38) = 0.0f;
            if (HasLineOfFire(self)) {
                CPedActCoverExit_EnterState0_0047D940(self);
            }
        }
        break;
    case COVEREXIT_FAILED:
        break;
    }
}

// ---- Shooting at a remembered place ----

// Aims along the path while a wall is in the way, else at the place itself, and shoots once it
// faces it. When the line is blocked it goes nearer.
// @fn 0x004822F0 void(ecx)
extern "C" void CPedActBlindGunCombat_Update_004822F0(CPedActBlindGunCombat* self)
{
    CNavPoint* targetPoint = &AT(CNavPoint, self, 0x48);
    RefreshPoint(targetPoint);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &CPedAct_GetPedMovement_00474300(self)->aimOrigin, &self->m_targetPos);
    bool lineBlocked = ColLine_t_TestWorld_004D5630(&line) != 0;

    CNavPoint aimPoint;
    aimPoint.posW = 0.0f;
    aimPoint.m_pos.x = 0.0f;
    aimPoint.vtable = (void**)vt_CNavPoint_0063E214;
    aimPoint.m_pos.y = 0.0f;
    aimPoint.type = NAVPOINT_NONE;
    aimPoint.m_pos.z = 0.0f;
    aimPoint.reference = nullptr;

    bool aimAtTarget = false;
    if (lineBlocked) {
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;
        AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x140) = 0;

        // Looks at the next node of the path, or the one after when the next is near.
        float moveDistance = CPedAct_GetPedNavigation_004742D0(self)->m_moveDist;
        if (moveDistance > 2.0f && CNavigation_GetFirstPathNode_004031F6(CPedAct_GetPedNavigation_004742D0(self))) {
            CNavPoint_SetNode_0049D120(&aimPoint, CNavigation_GetFirstPathNode_004031F6(CPedAct_GetPedNavigation_004742D0(self)));
        } else if (CNavigation_GetSecondPathNode_0049B290(CPedAct_GetPedNavigation_004742D0(self))) {
            CNavPoint_SetNode_0049D120(&aimPoint, CNavigation_GetSecondPathNode_0049B290(CPedAct_GetPedNavigation_004742D0(self)));
        } else if (CNavigation_GetFirstPathNode_004031F6(CPedAct_GetPedNavigation_004742D0(self))) {
            CNavPoint_SetNode_0049D120(&aimPoint, CNavigation_GetFirstPathNode_004031F6(CPedAct_GetPedNavigation_004742D0(self)));
        } else {
            aimAtTarget = true;
        }
    } else {
        aimAtTarget = true;
    }
    if (aimAtTarget) {
        CNavPoint_operatorAssign_0049CF00(&aimPoint, targetPoint);
    }
    CCombat_t_SetTarget_00496090(CPedAct_GetPedMovement_00474300(self), &aimPoint);

    if (aimAtTarget) {
        CNavPoint_operatorAssign_0049CF00(&aimPoint, targetPoint);
        Vec4 toTarget = Difference(&self->m_targetPos, PedPosition(self));
        toTarget.y = 0.0f;
        Normalize((Vec3*)&toTarget);
        // The forward axis of the ped's own frame.
        const Vec3* forward = &AT(Vec3, *(uint8_t**)self->m_pPed->clump, 0x60);
        if (Vec3_Dot_0060D8E0(forward, (const Vec3*)&toTarget) > 0.9f) {
            AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
            AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x140) = 1;
            CPedAct_GetPedMovement_00474300(self)->weaponDrawn = 1;
        }
    }

    if (AiTimeSeconds() > self->m_startTime + 5.0) {
        AT(int32_t, self, 0x68) = 1;
    }

    switch (self->m_state) {
    case BLINDGUN_GO:
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        if (HasArrived(self)) {
            self->m_state = BLINDGUN_SHOOT;
        }
        break;

    case BLINDGUN_SHOOT: {
        CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
        CallThis<void>(VFUNC(navigation, 0x10), navigation, (void*)nullptr);
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;
        if (lineBlocked) {
            self->m_state = BLINDGUN_START_APPROACH;
        }
        break;
    }

    case BLINDGUN_START_APPROACH:
        if (self->m_atPed) {
            CNavTactics_GoToPed_0049DA10(CPedAct_GetPedNavigation_004742D0(self), self->m_targetPtr, nullptr);
            CPedMotion_SetArriveDistancesDefault_004269DC(CPedAct_GetPedMotion_004742E0(self), 1);
        } else {
            CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
            CallThis<void>(VFUNC(navigation, 0x0C), navigation, &AT(CNavPoint, self, 0x2C), &AT(CNavPoint, self, 0x10), (void*)nullptr);
            CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
        }
        CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
        self->m_state = BLINDGUN_APPROACH;
        break;

    case BLINDGUN_APPROACH:
        if (!lineBlocked) {
            self->m_state = BLINDGUN_SHOOT;
        } else if (CPedAct_GetPedNavigation_004742D0(self)->m_isStuck) {
            self->m_state = BLINDGUN_START_APPROACH;
        }
        break;
    }
}

// ---- Gun combat from cover ----

// Fires at the place where the target was last seen, and moves up to it when the target has gone
// from there or after a while. No more than two peds move at once, unless 10 seconds have passed.
// @fn 0x00483060 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateState6_00483060(CPedActGunCoverCombat* self)
{
    if (!CPedActGunCoverCombat_GetToken2Owner_00480B70() && !CPedActGunCoverCombat_GetToken3Owner_00480AF0()) {
        CPedActGunCoverCombat_TakeAttackToken2Or3_00481E60(self, 3.0f, 4.0f, 1);
    }
    if (LastTargetPosType(self->m_pPed) == NAVPOINT_PED) {
        if (HasLineOfFire(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
        } else {
            CPedActGunCoverCombat_EnterWait_00481180(self);
        }
        return;
    }
    if (CPedActGunCoverCombat_IsTargetTooFar_004820C0(self) && self->targetType != NAVPOINT_PED) {
        CPedActGunCoverCombat_EnterState9_00480DE0(self);
        return;
    }
    CCombat_t_CheckClipNearlyEmpty_007CF600(CPedAct_GetPedMovement_00474300(self));
    CPedActGunCoverCombat_UpdateAim_00480C50(self);
    if (CPedAct_GetPedPerception_00474320(self)->bodyFlags & BODY_FLAG_8000000) {
        return;
    }

    const CNavTactics* targetNavigation = (const CNavTactics*)self->m_pPed->target->navigation;
    // The negated tests keep the original's branches when a distance is not a number.
    if (!(Length(Difference(&targetNavigation->m_posPos, &self->m_coverPos)) > 4.0f)
        && !(AiTimeSeconds() > g_NextState6Time_006EADE0)) {
        return;
    }
    if (self->targetType != NAVPOINT_PED) {
        Vec4 coverToTarget;
        Vec3Sub_00415CA0(&coverToTarget, &self->m_targetPos, &self->m_coverPos);
        if (!(Length(coverToTarget) <= self->m_maxDist)) {
            CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(self);
            return;
        }
    }
    if (g_NumPedsInState_006EADA4[GUNCOVER_MOVE_TO_POINT] < 2 || GetGameTimeSeconds_00414DA0() > g_NextState6Time_006EADE0 + 10.0) {
        CPedActGunCoverCombat_EnterMoveToPoint_00481A20(self, &AT(CNavPoint, self, 0x3C), &AT(CNavPoint, self, 0x58));
    }
}

// Whether the search for cover nodes has been done and found none.
static bool IsWithoutCover(CPedAct* self)
{
    return CPedSpace_IsNodeSearchValid_004A1830(Sub_004742F0(self)) && !CPedSpace_HasCoverList_00481510(Sub_004742F0(self));
}

// Waits for a chance to shoot, and picks the next move from what the target does and the ammo left.
// @fn 0x00484070 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateWait_00484070(CPedActGunCoverCombat* self)
{
    if (CPedActGunCoverCombat_IsAllyBehind_00483810(self)) {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;
    } else {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    }

    if (LastTargetPosType(self->m_pPed) != NAVPOINT_PED) {
        if (IsClipNearlyEmpty(self)) {
            CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
        } else {
            CPedActGunCoverCombat_EnterState6_00483630(self);
        }
        self->m_nextPeekTime = AiTimeSeconds();
        return;
    }

    if (HasLineOfFire(self)) {
        int32_t targetState = self->m_pPed->target->m_pBodyAnim->currentState;
        if (targetState < BT_WALL_TRANSITION || targetState > BT_WALL_FIRE) {
            if (IsClipNearlyEmpty(self)) {
                CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
            } else {
                CPedActGunCoverCombat_EnterCoverExit_00480F00(self, 2, -1.0f, nullptr);
            }
        } else if (AiTimeSeconds() < self->m_nextPeekTime) {
            if (IsWithoutCover(self)) {
                CPedActGunCoverCombat_EnterCoverWait_00481D10(self);
            } else {
                CPedActGunCoverCombat_EnterCoverSeek_00481BB0(self, 2, -1.0f, 0);
            }
        }
        return;
    }

    bool seekCover;
    if (CPedAct_GetPedMovement_00474300(self)->needsReload) {
        seekCover = AT(int32_t, self, 0xA8) && !IsWithoutCover(self)
            && (!AT(int32_t, self, 0xB4) || g_NumPedsInState_006EADA4[GUNCOVER_COVER_SEEK] < 2);
    } else if (IsClipNearlyEmpty(self) && !IsWithoutCover(self)) {
        seekCover = true;
    } else {
        if (CPedActGunCoverCombat_IsTargetTooFar_004820C0(self) || CPedActGunCoverCombat_IsTargetTooClose_00481F70(self)) {
            CPedActGunCoverCombat_EnterFailed_00481230(self);
            return;
        }
        if (!CPedSpace_HasCoverList_00481510(Sub_004742F0(self)) && self->targetType == NAVPOINT_PED) {
            float nearRange;
            float farRange;
            CGunPerception_GetFireRangeByWeapon_004A6390(&CPedAct_GetPedPerception_00474320(self)->gun, &nearRange, &farRange);
            if (farRange < CPedAct_GetPedPerception_00474320(self)->targetInfo.distance) {
                // Every other ped comes nearer.
                bool goNear = (g_NumPedsInState_006EADA4[GUNCOVER_WAIT] & 1) != 0;
                CPedActGunCoverCombat_EnterApproach_00480D60(self, goNear ? nearRange : farRange);
                return;
            }
        }
        float now = GetGameTimeSeconds_00414DA0();
        if (now < self->m_stateEnd || now < self->m_nextPeekTime || !IsTargetAimingAtPed_0047CD20(self->m_pPed)) {
            return;
        }
        seekCover = AT(int32_t, self, 0xA8) && !IsWithoutCover(self);
    }

    if (seekCover) {
        CPedActGunCoverCombat_EnterCoverSeek_00481BB0(self, 2, -1.0f, 0);
    } else {
        AT(int32_t, self, 0xB4) = 0;
        CPedActGunCoverCombat_EnterWait_00481180(self);
    }
}

// Where the ped's combat component aims, or null when it has no target.
static const Vec3* AimPosition(CPedAct* self)
{
    CCombat_t* combat = CPedAct_GetPedMovement_00474300(self);
    return combat->hasTarget ? &AT(Vec3, combat, 0x04) : nullptr;
}

// @fn 0x00484420 void(ecx)
extern "C" void CPedActGunCoverCombat_Update_00484420(CPedActGunCoverCombat* self)
{
    if (LastTargetPosType(self->m_pPed) == NAVPOINT_PED) {
        g_State6Entered_006EAE1C = 0;
    }
    AT(int32_t, self, 0xA8) = 1;
    RefreshPoint(&AT(CNavPoint, self, 0x20));
    if (!(PerceptionOf(self->m_pPed)->items.flags & ARMED_GUN)) {
        CPed_SelectFirearm_0050C730(self->m_pPed);
        return;
    }
    CPedAct_Update_00474390(self);
    CPedActGunCoverCombat_UpdateTargetPoints_004839F0(self);

    const Vec3* pedPosition = PedPosition(self);
    AT(float, self, 0xAC) = Length(Difference(&AT(CNavPoint, self->m_pPed->targetNavPoint, 0).m_pos, pedPosition));
    self->m_targetDist = Length(Difference(&self->m_targetPos, PedPosition(self)));
    CPedActGunCoverCombat_TryPeek_00482A00(self);

    // Raises the weapon when the ped faces the target, and lowers it when it stands turned well away from it.
    const CRelativePerception_t* targetInfo = &CPedAct_GetPedPerception_00474320(self)->targetInfo;
    if (__builtin_fabsf(targetInfo->angleFromTarget) < 20.0f) {
        CPedAct_GetPedMovement_00474300(self)->weaponDrawn = 1;
    } else {
        CCombat_t* combat = CPedAct_GetPedMovement_00474300(self);
        if (!CCombat_t_HasMeleeWeapon_00496050(combat) && combat->weaponDrawn
            && CPedBodyAnim_t_IsStationaryState_007CD180(self->m_pPed->m_pBodyAnim)
            && LastTargetPosType(self->m_pPed) == NAVPOINT_PED && __builtin_fabsf(targetInfo->angleFromTarget) > 40.0f) {
            CPedAct_GetPedMovement_00474300(self)->weaponDrawn = 0;
        }
    }

    // The fight is over when the target dies.
    int32_t targetState = self->m_pPed->target->m_pBodyAnim->currentState;
    if (targetState == BT_DIE || targetState == BT_FALL_DIE || targetState == BT_FALL_DIE_DAMAGE) {
        if (self->subAct) {
            CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
        }
        self->subAct = nullptr;
        CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
        CallThis<void>(VFUNC(navigation, 0x10), navigation, (void*)nullptr);
        g_Token1Owner_006EADE4 = nullptr;
        g_Token2Owner_006EADE8 = nullptr;
        g_Token3Owner_006EADEC = nullptr;
        g_Token4Owner_006EADF0 = nullptr;
        g_Token5Owner_006EADF4 = nullptr;
        return;
    }

    switch (self->m_state) {
    case GUNCOVER_COVER_SEEK:
        CPedActGunCoverCombat_UpdateCoverSeek_00482CA0(self);
        break;
    case GUNCOVER_STATE_1:
        CPedActGunCoverCombat_UpdateState1_00482F00(self);
        break;
    case GUNCOVER_COVER_WAIT:
        CPedActGunCoverCombat_UpdateCoverWait_00482DA0(self);
        break;
    case GUNCOVER_COVER_EXIT:
        CPedActGunCoverCombat_UpdateCoverExit_00481820(self);
        break;
    case GUNCOVER_COVER_EXIT_NEAR:
        CPedActGunCoverCombat_UpdateCoverExitNear_004819D0(self);
        break;
    case GUNCOVER_WAIT:
        CPedActGunCoverCombat_UpdateWait_00484070(self);
        break;
    case GUNCOVER_STATE_6:
        CPedActGunCoverCombat_UpdateState6_00483060(self);
        break;
    case GUNCOVER_MOVE_TO_POINT:
        CPedActGunCoverCombat_UpdateMoveToPoint_004833D0(self);
        break;
    case GUNCOVER_APPROACH:
        CPedActGunCoverCombat_UpdateApproach_004834F0(self);
        break;
    case GUNCOVER_STATE_9:
        CPedActGunCoverCombat_UpdateState9_00484390(self);
        break;
    case GUNCOVER_STATE_0A:
        CPedActGunCoverCombat_UpdateState0A_00483530(self);
        break;
    case GUNCOVER_PEEK:
        CPedActGunCoverCombat_UpdatePeek_00482AE0(self);
        break;
    case GUNCOVER_FAILED:
        CPedActGunCoverCombat_UpdateFailed_004832A0(self);
        break;
    case GUNCOVER_BACK_AWAY:
        CPedActGunCoverCombat_UpdateState0D_00483580(self);
        break;
    }

    if (g_CoverNeeded_006892F8) {
        CPedActGunCoverCombat_MarkCoverNeeded_00480C30(self);
    } else {
        CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(self);
    }

    // After firing for a while, holds fire for a moment when the target starts to shoot from behind a wall.
    if (self->m_pPed && self->m_pPed->target) {
        uint32_t nowMs = g_GameTimeMs_006ECE6C;
        float fireStartTime = CPedAct_GetPedMovement_00474300(self)->fireStartTime;
        int32_t firingMs = (int32_t)(int64_t)((double)nowMs - fireStartTime * 1000.0);
        CPedBodyAnim_t* targetAnim = self->m_pPed->target->m_pBodyAnim;
        bool firedLong = firingMs > g_WallFireMinBurstMs_0068933C;
        bool isWallFiring = CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(targetAnim) || CPedBodyAnim_t_IsWallFireRightAnim_007CD200(targetAnim);
        if (firedLong && isWallFiring) {
            if (!self->m_wasWallFiring) {
                self->m_wallFireEnd = g_WallFirePauseMs_007895B8 + g_GameTimeMs_006ECE6C;
            }
            if (self->m_wallFireEnd != 0 && g_GameTimeMs_006ECE6C < self->m_wallFireEnd) {
                AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;
            }
        } else {
            self->m_wallFireEnd = 0;
        }
        self->m_wasWallFiring = isWallFiring;
    }

    self->m_targetIsPed = LastTargetPosType(self->m_pPed) == NAVPOINT_PED;
    if (AimPosition(self)) {
        const Vec3* position = AimPosition(self);
        self->m_point2Type = NAVPOINT_POSITION;
        self->m_point2Ptr = (void*)position;
        CNavPoint_SetPosition_0049CF30(&AT(CNavPoint, self, 0xDC), position);
    } else {
        self->m_point2Ptr = nullptr;
        self->m_point2Type = NAVPOINT_NONE;
    }
}

// ---- Melee combat ----

static bool IsMeleeAttackQuick(const CPedTorsoAnim_t* torso)
{
    int32_t state = torso->m_state;
    return (state == TT_MELEE_ATTACK1 && torso->stateAnim[TT_MELEE_ATTACK1] < FIRST_HARD_ANIM1)
        || (state == TT_MELEE_ATTACK2 && torso->stateAnim[TT_MELEE_ATTACK2] < FIRST_HARD_ANIM2)
        || (state == TT_MELEE_ATTACK3 && torso->stateAnim[TT_MELEE_ATTACK3] < FIRST_HARD_ANIM3);
}

// Rolls the ped's melee traits for a dodge.
static bool WantsToDodge(CAutoPed* ped)
{
    int32_t traits = AT(int32_t, ped->aiTimers, 0x44);
    return CMeleeTraits_PickAttack_00473C70(&g_MeleeTraits_006E7B80[traits], 4) == 3;
}

// Whether one ped is in reach of the other: nearer for body flag 100 (?) than for flag 200 (?).
static bool IsInReach(const CPedPerception_t* own, const CPedPerception_t* target, float distance, float reach100, float reach200)
{
    bool targetFlag = (own->targetInfo.flags2 & RELATIVE_FLAG2_10000) && (target->bodyFlags & BODY_FLAG_40);
    bool ownFlag = (own->targetInfo.flags & RELATIVE_FLAG_8000) && (own->bodyFlags & BODY_FLAG_40);
    return ((own->bodyFlags & BODY_FLAG_100) && targetFlag && distance < reach100)
        || ((target->bodyFlags & BODY_FLAG_100) && ownFlag && distance < reach100)
        || ((own->bodyFlags & BODY_FLAG_200) && targetFlag && distance < reach200)
        || ((target->bodyFlags & BODY_FLAG_200) && ownFlag && distance < reach200);
}

// Whether to dodge the swing the target is making at this ped. Rolled at most every 0.06 seconds.
// @fn 0x00484C20 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_ShouldDodge_00484C20(CPedActMeleeCombat* self)
{
    float now = AiTimeSeconds();
    if (now < AT(float, self, 0x68)) {
        return 0;
    }
    CAutoPed* ped = self->m_pPed;
    CAutoPed* target = ped->target;
    const CPedPerception_t* own = PerceptionOf(ped);
    const CPedPerception_t* targetPerception = PerceptionOf(target);
    CPedTorsoAnim_t* targetTorso = target->m_pTorsoAnim;
    float distance = own->targetInfo.distance;
    if (target->target != ped) {
        return 0;
    }

    int32_t combo = targetTorso->comboStep;
    if (IsMeleeAttackQuick(targetTorso) || combo == 1 || combo == 3 || combo == 5) {
        AT(float, self, 0x68) = (float)(now + (double)0.06f);
        if (WantsToDodge(ped) && IsInReach(own, targetPerception, distance, 2.8f, 3.5f)) {
            return 1;
        }
    }

    bool hardSwing = CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(targetTorso) != 0;
    combo = targetTorso->comboStep;
    if (hardSwing || combo == 2 || combo == 4 || combo == 6) {
        AT(float, self, 0x68) = (float)(AiTimeSeconds() + (double)0.06f);
        if (WantsToDodge(self->m_pPed) && IsInReach(own, targetPerception, distance, 3.0f, 3.7f)) {
            return 1;
        }
    }
    return 0;
}
