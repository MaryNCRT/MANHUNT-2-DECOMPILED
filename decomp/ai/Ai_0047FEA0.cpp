// Per-frame updates of two ped acts, hiding from a threat (CPedActHide) and choosing what to aim at
// in a gun fight from cover (CPedActGunCoverCombat), plus how wide a formation may be
// (CFormationController) and running after a moving ped (CNavTactics).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"

enum NavPointType {
    NAVPOINT_PED = 0,
    NAVPOINT_ENTITY = 1,
    NAVPOINT_POSITION = 3,
    NAVPOINT_4 = 4,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};

enum HideState {
    HIDE_SEARCH = 0,         // looks for a hiding place
    HIDE_KEEP_AWAY = 1,      // evades the threat until a hiding place turns up
    HIDE_EVADE = 2,          // on the way to an evade node
    HIDE_GO_TO_NODE = 4,     // on the way to the hiding place
    HIDE_STEP_BACK = 5,      // moves further into the dark
    HIDE_HIDDEN = 6,
    HIDE_SEEN = 7,           // the threat looks this way; waits a moment
    HIDE_CORNERED = 8,       // cannot get away: idles until the threat leaves
    HIDE_BACK_AWAY = 9,
};

enum GunCoverState {
    GUNCOVER_COVER_EXIT = 3,
    GUNCOVER_COVER_EXIT_NEAR = 4,
    GUNCOVER_MOVE_TO_POINT = 7,
    GUNCOVER_APPROACH = 8,
    GUNCOVER_STATE_9 = 9,
    GUNCOVER_NUM_STATES = 0x0F,
};

// CPedBodyAnim_t::currentState. These seven are the wall stances.
enum BodyState {
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_FIRE = 0x37,
};

enum NavMode {
    NAV_MODE_CHASE = 3,
    NAV_MODE_BACK_AWAY = 5,
};

// The members of CNavTactics::mobilePoints that a chase uses.
enum ChasePoint {
    CHASE_LAST_TURN = 2,   // the target when its direction was last looked at
    CHASE_LAST_SEEN = 3,   // the target in the previous call
    CHASE_PREDICTED = 4,   // the target, with the velocity it is expected to take
};

static const int32_t ANIM_IDLE_11A = 0x11A;

static const uint32_t ENTITY_FLAG_8 = 8;  // CEntity::flags
// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_FLAG_10 = 0x10;
static const uint32_t AUTOPED_FLAGS_18 = 0x18;
static const uint32_t AUTOPED_WANTS_COVER = 0x80;
static const uint32_t ARMED_GUN = 1;  // CItemPerception::flags
// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_100 = 0x100;
static const uint32_t BODY_FLAG_200 = 0x200;

static const float WALK_SPEED = 0.5f;
static const float RUN_SPEED = 0.75f;
static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern PtrList_t g_OccupiedNavNodes_006EAF1C;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];
extern uint32_t g_NumPedsInState_006EADA4[GUNCOVER_NUM_STATES];
extern const Vec4 g_AxisY_006B3228;

float GetGameTimeSeconds_00414DA0();
word_t ReturnZero_004E08D0();

int32_t Vec3IsZero_0041A300(const Vec3* self);
void Vec3Normalise_0041A840(Vec3* self);
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
float AngleBetweenVectorsDeg_00422760(const Vec3* a, const Vec3* b);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Vec3_Negate_0060D8C0(void* out, const void* a);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
void* Sub_00476DE0(void* self);  // constructs a matrix
void Matrix_SetIdentity_0057E390(Matrix* self);
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const void* axis, float degrees);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const void* centre, float radius);
int32_t Sphere_ContainsPoint_004D91A0(const void* point, const void* sphere);
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);

void CPedAct_Update_00474390(CPedAct* self);
CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CPedSpace* Sub_004742F0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);

int32_t CPedActEvade_IsNotRunning_004028C0(CPedActEvade* self);
void CPedActHide_EnterState0_0047D3B0(CPedActHide* self);
int32_t CPedActHide_IsLineToThreatBlocked_0047DEF0(CPedActHide* self, void* node);
int32_t CPedActHide_IsThreatSeeingUs_0047DF90(CPedActHide* self);
void CPedActHide_EnterEvade_0047E7E0(CPedActHide* self, GraphNode_t* node);
void CPedActHide_ExpireBlockedNodes_0047E990(CPedActHide* self);
void* CPedActHide_FindHidePlace_0047ED90(CPedActHide* self);
void CPedActHide_BlockNode_0047EE60(CPedActHide* self, GraphNode_t* node);
void CPedActHide_EnterState4_0047F210(CPedActHide* self, GraphNode_t* node);
void CPedActHide_AbandonNode_0047F3F0(CPedActHide* self);
void CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(CPedActGunCoverCombat* self);

void* CNavPoint_Ctor_00474AF0(CNavPoint* self);
void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const void* position);
CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, void* formationPoint);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_SetPed_0049D140(CNavPoint* self, void* ped);
void* CMobileNavPoint_operatorAssign_0049AA90(CMobileNavPoint* self, const CMobileNavPoint* other);
CMobileNavPoint* CMobileNavPoint_CMobileNavPointCopy_0049DAB0(CMobileNavPoint* self, const CMobileNavPoint* other);

void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
void* CNavigation_GetDestTarget_00475660(CNavigation* self);
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node);  // works on any list
void CNavigation_SetDestination_0049AD00(CNavigation* self, const CNavPoint* goal, const CNavPoint* target,
                                         const CNavPoint* finalPoint);
int32_t CNavigation_IsPointBehind_0049B000(CNavigation* self, const CNavPoint* point);
void* CNavigation_GetSecondPathNode_0049B290(CNavigation* self);
void CNavTactics_GoToNode_0049D980(CNavTactics* self, void* node, const Vec3* position);
void CNavTactics_SetPointTowards_0049DB10(CNavTactics* self, CNavPoint* point);
float CNavTactics_PredictIntercept_0049DC50(CNavTactics* self, const CMobileNavPoint* target, float speed, float reach,
                                            CNavPoint* out);
void CNavTactics_SetMoveDistance_0049E060(CNavTactics* self, float distance);
void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const void* position, float distance);

void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);
int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec3* point);

void CCombat_t_ClearTarget_00494860(CCombat_t* self);
void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point);
word_t Sub_00496AF0(CCombat_t* self);  // updates the line of fire and returns whether the world or a thing is in the way
void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, const void* position);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);

void CAutoPed_ClearFlags18_0043097C(CAutoPed* self);
void CAutoPed_ClearFlag10_0045BAA2(CAutoPed* self);
int32_t CAutoPed_IsBodyPlayingAnim11A_0051D240(CAutoPed* self);
void CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(CPedBodyAnim_t* self, int32_t animId);
}
// @abi 0x00414DA0 st0()
// @abi 0x004E08D0 eax()
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x00422760 st0(ecx,s0)
// @abi 0x00580390 void(ecx,s0,s1)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00476DE0 eax(ecx)
// @abi 0x0057E390 void(ecx)
// @abi 0x0057E440 void(ecx,s0,s1)
// @abi 0x00414A60 eax(ecx)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x004D91A0 eax(s0,s1)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x00474390 void(ecx)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x004028C0 eax(ecx)
// @abi 0x0047D3B0 void(ecx)
// @abi 0x0047DEF0 eax(ecx,s0)
// @abi 0x0047DF90 eax(ecx)
// @abi 0x0047E7E0 void(ecx,s0)
// @abi 0x0047E990 void(ecx)
// @abi 0x0047ED90 eax(ecx)
// @abi 0x0047EE60 void(ecx,s0)
// @abi 0x0047F210 void(ecx,s0)
// @abi 0x0047F3F0 void(ecx)
// @abi 0x00482FC0 void(ecx)
// @abi 0x00474AF0 eax(ecx)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D0D0 void(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049AA90 eax(ecx,s0)
// @abi 0x0049DAB0 eax(ecx,s0)
// @abi 0x004031F6 eax(ecx)
// @abi 0x00475660 eax(ecx)
// @abi 0x00476DB0 eax(ecx,s0)
// @abi 0x0049AD00 void(ecx,s0,s1,s2)
// @abi 0x0049B000 eax(ecx,s0)
// @abi 0x0049B290 eax(ecx)
// @abi 0x0049D980 void(ecx,s0,s1)
// @abi 0x0049DB10 void(ecx,s0)
// @abi 0x0049DC50 st0(ecx,s0,s1,s2,s3)
// @abi 0x0049E060 void(ecx,s0)
// @abi 0x0049FE30 void(ecx,s0,s1)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x004A2C00 eax(ecx,s0)
// @abi 0x00494860 void(ecx)
// @abi 0x00496090 void(ecx,s0)
// @abi 0x00496AF0 eax(ecx)
// @abi 0x00496B00 void(ecx,s0)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x0043097C void(ecx)
// @abi 0x0045BAA2 void(ecx)
// @abi 0x0051D240 eax(ecx)
// @abi 0x0048CAC0 void(ecx,s0)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static CNavTactics* Navigation(CPedAct* self) { return CPedAct_GetPedNavigation_004742D0(self); }
static CPedMotion* Motion(CPedAct* self) { return CPedAct_GetPedMotion_004742E0(self); }
static CCombat_t* Combat(CPedAct* self) { return CPedAct_GetPedMovement_00474300(self); }
static CNavTactics* NavigationOf(CAutoPed* ped) { return (CNavTactics*)ped->navigation; }

// The four words of a position or direction, of which the headers name three.
static Vec4& Whole(Vec3& v) { return *(Vec4*)&v; }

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

static void ClearPoint(CNavPoint* point)
{
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// Makes the point a fixed position. As in the original it keeps the address of the caller's
// vector, which is a local one: only the copied position is good afterwards.
static void PointAtPosition(CNavPoint* point, const Vec4* position)
{
    point->type = NAVPOINT_POSITION;
    point->reference = (void*)position;
    CNavPoint_SetPosition_0049CF30(point, position);
}

static Vec4 Difference(const void* a, const void* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&result, a, b);
    return result;
}

static Vec4 Sum(const void* a, const void* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&result, a, b);
    return result;
}

static Vec4 Scaled(const void* a, float scale)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&result, a, scale);
    return result;
}

static Vec4 Negated(const void* a)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&result, a);
    return result;
}

static bool IsNearlyZero(const Vec4& v)
{
    const float epsilon = 1e-5f;
    return __builtin_fabsf(v.x) <= epsilon && __builtin_fabsf(v.y) <= epsilon && __builtin_fabsf(v.z) <= epsilon;
}

// Leaves a vector of no length alone.
static void Normalize(Vec4* v)
{
    if (!IsNearlyZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// The direction the ped moves in, or null when there is none (the callers then crash, as in the original).
static const Vec3* MoveDirection(CPedAct* self)
{
    CNavTactics* navigation = Navigation(self);
    return navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
}

// Stops walking; the ped turns to the direction, if there is one.
static void StopNavigation(CPedAct* self, const Vec4* direction)
{
    CNavTactics* navigation = Navigation(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, direction);
}

static bool HasArrived(CNavTactics* navigation)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation) != 0;
}

static bool IsWithinDistance(CPedAct* self, float distance)
{
    CNavTactics* navigation = Navigation(self);
    return CallThis<int32_t>(VFUNC(navigation, 0x1C), navigation, distance) != 0;
}

// ---- Hiding ----

static CNavPoint* ThreatPoint(CPedActHide* self) { return &AT(CNavPoint, self, 0x18); }

// When the threat was noticed looking this way.
static float& SeenTime(CPedActHide* self) { return AT(float, self, 0x34); }

static void AimAtThreat(CPedActHide* self)
{
    CCombat_t_SetTarget_00496090(Combat(self), ThreatPoint(self));
}

// Moves to a new state and stops the sub act. False when it is in that state already.
static bool ChangeState(CPedActHide* self, int32_t state)
{
    if (self->m_state == state) {
        return false;
    }
    self->m_state = state;
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
    }
    return true;
}

static void SetTightFollowing(CPedActHide* self)
{
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 2);
}

// Inlined copy of 0047D420: no hiding place yet, so stays away from the threat.
static void EnterKeepAway(CPedActHide* self)
{
    if (!ChangeState(self, HIDE_KEEP_AWAY)) {
        return;
    }
    self->subAct = self->m_pEvade;
    CallThis<void>(VFUNC(self->m_pEvade, 0x24), self->m_pEvade, ThreatPoint(self), self->m_newSearchDist);
    Motion(self)->m_crouch = 0;
    Motion(self)->m_speed = RUN_SPEED;
    SetTightFollowing(self);
}

// Inlined copy of 0047DC80: crouches and walks on to a dark neighbour of the hiding place, or a
// bit further the way it came in.
static void EnterStepBack(CPedActHide* self)
{
    if (!ChangeState(self, HIDE_STEP_BACK)) {
        return;
    }
    self->subAct = nullptr;
    Motion(self)->m_crouch = 1;
    Motion(self)->m_speed = WALK_SPEED;

    GraphNode_t* node = (GraphNode_t*)Navigation(self)->m_pCurrentNode;
    void* darkNode = nullptr;
    for (uint32_t i = 0; i < (uint8_t)node->NumConnections; i++) {
        if (GraphNode_t_IsDark_0041A3D0((GraphNode_t*)GraphNode_t_GetConnection_0041A380(node, i)->Node)) {
            darkNode = GraphNode_t_GetConnection_0041A380(node, i)->Node;
        }
    }
    if (darkNode) {
        CNavTactics_GoToNode_0049D980(Navigation(self), darkNode, nullptr);
    } else {
        Vec4 behind = Negated(MoveDirection(self));
        Vec3_Add_0060D800(&behind, &behind, &Navigation(self)->m_posPos);
        CNavTactics_BackAwayFrom_0049FE30(Navigation(self), &behind, 2.5f);
    }
    SetTightFollowing(self);
}

// Inlined copy of 0047F490: stands still, facing the way it came in.
static void EnterHidden(CPedActHide* self)
{
    if (!ChangeState(self, HIDE_HIDDEN)) {
        return;
    }
    self->subAct = nullptr;
    Vec4 direction = Negated(MoveDirection(self));
    StopNavigation(self, &direction);
    CPedActHide_BlockNode_0047EE60(self, (GraphNode_t*)Navigation(self)->m_pCurrentNode);
}

// Inlined copy of 0047DDD0: turns to the threat.
static void EnterSeen(CPedActHide* self)
{
    if (!ChangeState(self, HIDE_SEEN)) {
        return;
    }
    self->subAct = nullptr;
    Vec4 toThreat = Difference(&self->m_threatPos, &Navigation(self)->m_posPos);
    StopNavigation(self, &toThreat);
    SeenTime(self) = AiTimeSeconds();
}

static void UpdateGoToNode(CPedActHide* self)
{
    // Until then the ped only watches the threat.
    if (GetGameTimeSeconds_00414DA0() < self->m_stateEnd) {
        Motion(self)->m_speed = 0.0f;
        AimAtThreat(self);
        return;
    }
    // Looks for another place when the way leads past the threat, or when the threat can see the place.
    if (!self->m_hasEnteredHide && !CNavigation_IsPointBehind_0049B000(Navigation(self), ThreatPoint(self))) {
        CPedActHide_EnterState0_0047D3B0(self);
        return;
    }
    Motion(self)->m_speed = RUN_SPEED;
    if (Navigation(self)->m_secondaryDist < 6.0f
        && !CPedActHide_IsLineToThreatBlocked_0047DEF0(self, CNavigation_GetDestTarget_00475660(Navigation(self)))) {
        CPedActHide_EnterState0_0047D3B0(self);
        return;
    }
    if (IsWithinDistance(self, 1.0f)) {
        EnterStepBack(self);
        return;
    }
    if (CNavigation_IsNodeInPath_00476DB0(&g_OccupiedNavNodes_006EAF1C, CNavigation_GetDestTarget_00475660(Navigation(self)))) {
        CPedActHide_EnterState0_0047D3B0(self);
    }
}

static void UpdateHidden(CPedActHide* self)
{
    // Keeps its own node on the list of blocked ones.
    for (uint32_t i = 0; i < (uint32_t)self->m_numBlocked; i++) {
        CNavTactics* navigation = Navigation(self);
        void* destNode = navigation->m_destType == NAVPOINT_NONE ? nullptr : navigation->m_pDestTarget;
        if (self->m_blockedNodes[i] == destNode) {
            self->m_blockedUntil[i] = (float)(AiTimeSeconds() + 60.0);
        }
    }
    if (CPedActHide_IsThreatSeeingUs_0047DF90(self)) {
        EnterSeen(self);
    } else {
        Motion(self)->m_crouch = 1;
    }
}

static void UpdateCornered(CPedActHide* self)
{
    AimAtThreat(self);
    Motion(self)->speedOverride = 0.0f;
    if (GetGameTimeSeconds_00414DA0() > self->m_waitEnd
        && (CPedAct_GetPedPerception_00474320(self)->targetInfo.distance > 3.0f
            || !CPedActEvade_IsNotRunning_004028C0(self->m_pEvade))) {
        CAutoPed_ClearFlags18_0043097C(self->m_pPed);
        CAutoPed_ClearFlag10_0045BAA2(self->m_pPed);
        Motion(self)->m_crouch = 1;
        if (!CPedActEvade_IsNotRunning_004028C0(self->m_pEvade)) {
            self->m_state = HIDE_KEEP_AWAY;
            Motion(self)->m_crouch = 0;
            Motion(self)->speedOverride = -1.0f;
        }
        return;
    }
    if (self->m_pPed->grapplePartner) {
        return;
    }
    if (!CAutoPed_IsBodyPlayingAnim11A_0051D240(self->m_pPed)) {
        self->m_waitEnd = (float)(GetGameTimeSeconds_00414DA0() + 3.0);
    }
    self->m_pPed->autoPedFlags |= AUTOPED_FLAGS_18;
    self->m_pPed->autoPedFlags |= AUTOPED_FLAG_10;
    CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(self->m_pPed->m_pBodyAnim, ANIM_IDLE_11A);
}

static void UpdateBackAway(CPedActHide* self)
{
    Motion(self)->speedOverride = WALK_SPEED;
    int32_t evadeState = self->m_pEvade->m_evadeState;
    if (evadeState != 1 && evadeState != 2) {
        Motion(self)->m_speed = RUN_SPEED;
        self->m_state = HIDE_KEEP_AWAY;
        return;
    }
    AimAtThreat(self);
    Motion(self)->m_speed = WALK_SPEED;
    const Vec3* targetPosition = &NavigationOf(self->m_pPed->target)->m_posPos;
    CNavTactics_BackAwayFrom_0049FE30(Navigation(self), targetPosition, 5.0f);
    if (AT(int32_t, Navigation(self), 0x448)) {  // cannot go any further (?)
        self->m_waitEnd = (float)(GetGameTimeSeconds_00414DA0() + 3.0);
        StopNavigation(self, nullptr);
        self->m_state = HIDE_CORNERED;
    }
}

// Runs the act of hiding from a threat for one frame.
// @fn 0x0047FEA0 void(ecx)
extern "C" void CPedActHide_Update_0047FEA0(CPedActHide* self)
{
    CPedActHide_ExpireBlockedNodes_0047E990(self);
    CPedAct_Update_00474390(self);
    if (CPedAct_GetPedPerception_00474320(self)->items.flags & ARMED_GUN) {
        Combat(self)->weaponDrawn = 0;
    }
    Motion(self)->m_crouch = 0;
    RefreshPoint(ThreatPoint(self));

    // Gives up a node that cannot be reached, or that another ped has taken in the meantime.
    bool abandon = Navigation(self)->m_isStuck != 0;
    if (!abandon) {
        CNavTactics* navigation = Navigation(self);
        abandon = !HasArrived(navigation)
            && CNavigation_IsNodeInPath_00476DB0(&g_OccupiedNavNodes_006EAF1C, navigation->m_pDestTarget)
            && self->m_state == HIDE_GO_TO_NODE;
    }
    if (abandon) {
        CPedActHide_AbandonNode_0047F3F0(self);
    }

    // The field's name does not fit: it holds whether something stands between the ped and the threat.
    self->m_hasEnteredHide = CPedSpace_IsLineBlocked_004A2C00(Sub_004742F0(self), &self->m_threatPos);
    self->m_pPed->autoPedFlags |= AUTOPED_WANTS_COVER;
    AT(int32_t, Combat(self), 0x13C) = 0;
    AT(int32_t, Combat(self), 0x144) = 0;
    AT(int32_t, Combat(self), 0x15C) = 1;

    switch (self->m_state) {
    case HIDE_SEARCH: {
        GraphNode_t* hidePlace = (GraphNode_t*)CPedActHide_FindHidePlace_0047ED90(self);
        if (hidePlace) {
            CPedActHide_EnterState4_0047F210(self, hidePlace);
            break;
        }
        if (!self->m_hasEnteredHide) {
            // The search for an evade node was taken out of the game; it never finds one.
            GraphNode_t* evadeNode = (GraphNode_t*)ReturnZero_004E08D0();
            if (evadeNode) {
                CPedActHide_EnterEvade_0047E7E0(self, evadeNode);
                break;
            }
        }
        EnterKeepAway(self);
        break;
    }
    case HIDE_KEEP_AWAY: {
        if (self->m_pEvade->m_evadeState == 2) {
            self->m_state = HIDE_BACK_AWAY;
            break;
        }
        GraphNode_t* hidePlace = (GraphNode_t*)CPedActHide_FindHidePlace_0047ED90(self);
        if (hidePlace) {
            CPedActHide_EnterState4_0047F210(self, hidePlace);
            break;
        }
        if (!self->m_hasEnteredHide) {
            GraphNode_t* evadeNode = (GraphNode_t*)ReturnZero_004E08D0();
            if (evadeNode) {
                CPedActHide_EnterEvade_0047E7E0(self, evadeNode);
            }
        }
        break;
    }
    case HIDE_EVADE:
        Motion(self)->m_speed = RUN_SPEED;
        if (IsWithinDistance(self, 3.0f)) {
            EnterKeepAway(self);
        }
        break;
    case HIDE_GO_TO_NODE:
        UpdateGoToNode(self);
        break;
    case HIDE_STEP_BACK:
        if (Navigation(self)->mode == NAV_MODE_BACK_AWAY) {
            CNavTactics_SetMoveDistance_0049E060(Navigation(self), 0.75f);
        }
        if (HasArrived(Navigation(self))) {
            EnterHidden(self);
        }
        break;
    case HIDE_HIDDEN:
        UpdateHidden(self);
        break;
    case HIDE_SEEN:
        AimAtThreat(self);
        if (!CPedActHide_IsThreatSeeingUs_0047DF90(self)) {
            EnterHidden(self);
        } else {
            double runTime = SeenTime(self) + (double)0.2f;
            if (GetGameTimeSeconds_00414DA0() > runTime) {
                CPedActHide_EnterState0_0047D3B0(self);
            }
        }
        break;
    case HIDE_CORNERED:
        UpdateCornered(self);
        break;
    case HIDE_BACK_AWAY:
        UpdateBackAway(self);
        break;
    }
}

// ---- Gun fight from cover ----

// Type of the ped's last known target position; 0 while the target itself is known.
static int32_t LastTargetPosType(CAutoPed* ped) { return AT(CNavPoint, ped->targetNavPoint, 0).type; }

// Where the ped last knew its target to be: a node, and the exact position.
static CNavPoint* LastNodePoint(CPedActGunCoverCombat* self) { return &AT(CNavPoint, self, 0x3C); }
static CNavPoint* LastPositionPoint(CPedActGunCoverCombat* self) { return &AT(CNavPoint, self, 0x58); }

static float& TargetLostTime(CPedActGunCoverCombat* self) { return AT(float, self, 0x88); }
static float& HoldAimEnd(CPedActGunCoverCombat* self) { return AT(float, self, 0xD4); }
static int32_t& MayHoldAim(CPedActGunCoverCombat* self) { return AT(int32_t, self, 0xD8); }
static int32_t& AllowFire(CCombat_t* combat) { return AT(int32_t, combat, 0x13C); }  // (?)

// From a position one above the ground to the height of a head.
static float HeadHeight(float y) { return (float)((double)y - 1.0f + 1.83f); }

static bool IsWallStance(int32_t bodyState)
{
    return bodyState >= BT_WALL_TRANSITION && bodyState <= BT_WALL_FIRE;
}

// The position the ped aims at, or null without a target.
static const Vec3* AimedPosition(CPedAct* self)
{
    CCombat_t* combat = Combat(self);
    return combat->hasTarget ? &AT(Vec3, combat, 0x04) : nullptr;
}

// Remembers where the target was at the moment the ped lost it.
static void RememberTarget(CPedActGunCoverCombat* self)
{
    CNavPoint_SetNode_0049D120(LastNodePoint(self), NavigationOf(self->m_pPed->target)->m_pCurrentNode);
    Vec4 position = Whole(NavigationOf(self->m_pPed->target)->m_posPos);
    PointAtPosition(LastPositionPoint(self), &position);
    CAutoPed* target = self->m_pPed->target;
    CCombat_t_SetTargetPed_007CF840(Combat(self), target);
    self->m_targetIsPed = 0;
    MayHoldAim(self) = 1;
    TargetLostTime(self) = AiTimeSeconds();
}

// Aims at a head that may show up at the remembered position, or along the path while moving.
static void AimAtRememberedPosition(CPedActGunCoverCombat* self)
{
    Vec4 aimPosition = Whole(LastPositionPoint(self)->m_pos);
    aimPosition.y = HeadHeight(aimPosition.y);
    CCombat_t_SetTargetPosition_00496B00(Combat(self), &aimPosition);
    bool lineIsBlocked = Sub_00496AF0(Combat(self)) != 0;
    bool nodeIsDark = LastNodePoint(self)->type != NAVPOINT_NONE
        && GraphNode_t_IsDark_0041A3D0((GraphNode_t*)LastNodePoint(self)->reference);

    // Nothing in the way of a target that was last seen in the dark: shoots at the place.
    if (!lineIsBlocked && nodeIsDark) {
        float now = GetGameTimeSeconds_00414DA0();
        if (now > HoldAimEnd(self) && MayHoldAim(self)) {
            HoldAimEnd(self) = (float)(now + 1.0);
        } else {
            MayHoldAim(self) = 0;
        }
        AllowFire(Combat(self)) = 1;
        return;
    }

    switch (self->m_state) {
    case GUNCOVER_MOVE_TO_POINT:
    case GUNCOVER_STATE_9: {
        CNavPoint lookAt;
        Vec4 endPosition;
        CNavPoint_Ctor_00474AF0(&lookAt);
        // The next node of the path, or the one after it when that is close.
        if (Navigation(self)->m_moveDist > 2.0f && CNavigation_GetFirstPathNode_004031F6(Navigation(self))) {
            CNavPoint_SetNode_0049D120(&lookAt, CNavigation_GetFirstPathNode_004031F6(Navigation(self)));
        } else if (CNavigation_GetSecondPathNode_0049B290(Navigation(self))) {
            CNavPoint_SetNode_0049D120(&lookAt, CNavigation_GetSecondPathNode_0049B290(Navigation(self)));
        } else if (CNavigation_GetFirstPathNode_004031F6(Navigation(self))) {
            CNavPoint_SetNode_0049D120(&lookAt, CNavigation_GetFirstPathNode_004031F6(Navigation(self)));
        } else {
            endPosition = Whole(Navigation(self)->finalPoint.m_pos);
            endPosition.y = HeadHeight(endPosition.y);
            PointAtPosition(&lookAt, &endPosition);
        }
        CCombat_t_SetTarget_00496090(Combat(self), &lookAt);
        break;
    }
    case GUNCOVER_COVER_EXIT:
    case GUNCOVER_APPROACH:
        CCombat_t_SetTargetPosition_00496B00(Combat(self), &aimPosition);
        break;
    }
}

// Chooses the target while the ped does not know where its enemy is.
static void UpdateLostTarget(CPedActGunCoverCombat* self)
{
    AllowFire(Combat(self)) = 0;
    self->m_stateEnd = 0.0f;
    if (self->m_targetIsPed) {
        RememberTarget(self);
    }

    CNavPoint* lastPosition = LastPositionPoint(self);
    if (self->targetType != NAVPOINT_PED) {
        // Aims at the remembered place again when it lies outside the fighting area and the enemy has left it.
        SearchSphere_t area;
        SearchSphere_t_Constructor_0043EA00(&area, &self->m_targetPos, self->m_maxDist);
        Vec4 position = {lastPosition->m_pos.x, lastPosition->m_pos.y, lastPosition->m_pos.z, 0.0f};
        Vec4 moved = Difference(&lastPosition->m_pos, &NavigationOf(self->m_pPed->target)->m_posPos);
        if (Vec3_Length_0060DA40(&moved) > 3.0f && !Sphere_ContainsPoint_004D91A0(&position, &area)) {
            CCombat_t_SetTarget_00496090(Combat(self), lastPosition);
            CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(self);
        }
    }

    if (lastPosition->type == NAVPOINT_NONE) {
        return;
    }
    Vec4 toPosition = Difference(&lastPosition->m_pos, &Navigation(self)->m_posPos);
    if (Vec3_Length_0060DA40(&toPosition) < 0.75f) {
        // Got there without finding anybody.
        ClearPoint(LastNodePoint(self));
        ClearPoint(lastPosition);
        CCombat_t_ClearTarget_00494860(Combat(self));
        CPedActGunCoverCombat_ReleaseCoverFlag_00482FC0(self);
        return;
    }
    AimAtRememberedPosition(self);
}

// Whether to keep shooting at the enemy's cover: he is in a wall stance (one firing from the wall
// counts until that animation ends), or peds are leaving cover or on the move. Against a wall
// stance this stops six seconds after the ped lost sight of him.
static bool IsWorthSuppressing(CPedActGunCoverCombat* self)
{
    const CPedBodyAnim_t* targetAnim = self->m_pPed->target->m_pBodyAnim;
    int32_t targetState = targetAnim->currentState;
    bool inWallStance = IsWallStance(targetState);
    if (inWallStance && targetState == BT_WALL_FIRE) {
        const CAnimBlendAssociation* anim = (const CAnimBlendAssociation*)targetAnim->m_pCurAnim;
        inWallStance = !(((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime <= anim->currentTime);
    }
    if (!inWallStance && g_NumPedsInState_006EADA4[GUNCOVER_COVER_EXIT_NEAR] == 0
        && g_NumPedsInState_006EADA4[GUNCOVER_MOVE_TO_POINT] == 0) {
        return false;
    }
    if (IsWallStance(targetAnim->currentState)) {
        return AiTimeSeconds() < TargetLostTime(self) + 6.0;
    }
    return true;
}

// Whether the line of fire is blocked, but only right next to the aimed position.
static bool IsAimBlockedNearTarget(CPedActGunCoverCombat* self)
{
    bool lineIsBlocked = Sub_00496AF0(Combat(self)) != 0;
    const ColResult_t* lineHit = &AT(ColResult_t, Combat(self), 0x168);
    if (!lineHit->hitShape || !lineIsBlocked) {
        return false;
    }
    if (AT(int32_t, Combat(self), 0x1E4)) {
        return false;
    }
    const Vec3* aimedPosition = AimedPosition(self);
    Vec4 offset;
    Vec3Sub_00415CA0(&offset, &AT(ColResult_t, Combat(self), 0x168).point, aimedPosition);
    return Vec3_Length_0060DA40(&offset) < 2.5f;
}

// Decides what the ped aims at: its enemy, or the place where it last saw him, and whether it
// keeps shooting at the cover he is behind.
// @fn 0x004839F0 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateTargetPoints_004839F0(CPedActGunCoverCombat* self)
{
    if (LastTargetPosType(self->m_pPed) == NAVPOINT_PED) {
        CAutoPed* target = self->m_pPed->target;
        CCombat_t_SetTargetPed_007CF840(Combat(self), target);
        AllowFire(Combat(self)) = 1;
        ClearPoint(LastNodePoint(self));
        ClearPoint(LastPositionPoint(self));
    } else {
        UpdateLostTarget(self);
    }

    AT(int32_t, Combat(self), 0x164) = 0;
    Combat(self)->longerBursts = 0;
    if (AimedPosition(self) && IsWorthSuppressing(self) && IsAimBlockedNearTarget(self)) {
        AT(int32_t, Combat(self), 0x164) = 1;
        AllowFire(Combat(self)) = 1;
        Combat(self)->longerBursts = 1;
    }

    if (LastTargetPosType(self->m_pPed) != NAVPOINT_PED && Combat(self)->targetDistance < 0.75f) {
        CCombat_t_ClearTarget_00494860(Combat(self));
    }
}

// ---- Formations ----

// The free space beside a formation is remembered for five seconds, unless it gets smaller.
struct SideSpace {
    float width;
    float validUntil;
};

// Returns the space to use.
static float UpdateSideSpace(SideSpace* space, float measured)
{
    if (space->width > measured) {
        space->width = measured;
        space->validUntil = (float)(AiTimeSeconds() + 5.0);
        return measured;
    }
    if (AiTimeSeconds() < space->validUntil) {
        return space->width;
    }
    space->width = measured;  // validUntil stays in the past
    return measured;
}

// Peds stand 1.5 apart, or 1.0 where that leaves room for one more.
static float SpacingFor(float space)
{
    return space < 1.5f && space > 1.0f ? 1.0f : 1.5f;
}

static void ClearResult(ColResult_t* result)
{
    Whole(result->point) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(result->normal) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    result->distance = NO_HIT_DISTANCE;
    result->queryShape = nullptr;
    result->hitShape = nullptr;
    result->entity = nullptr;
    result->queryShapeType = 0;
    result->hitShapeType = 0;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->blocked = 0;
    result->worldAtomic = nullptr;
}

// The free distance along the line, less the width of a ped. `distanceSquared` limits the search
// and becomes the squared distance of the hit.
static float FreeDistance(ColLine_t* line, ColResult_t* result, float* distanceSquared, float whenFree)
{
    if (!ColLine_t_FindClosestHit_004D6410(line, (uint32_t)-2, result, distanceSquared)) {
        return whenFree;
    }
    float distance = (float)sqrt(*distanceSquared);
    distance = (float)(distance - (double)0.6f);
    return distance < 0.0f ? 0.0f : distance;
}

// Casts a line to either side, a little ahead of the leader, and works out how many peds fit
// there and how far apart they stand.
// @fn 0x00499020 void(ecx,s0,s1,s2,s3)
extern "C" void CFormationController_MeasureSideSpace_00499020(CFormationController* self, CAutoPed* leader, uint32_t* numLeft,
                                                               uint32_t* numRight, float* spacing)
{
    const float maxSpace = 6.0f;
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    CNavPoint leaderPoint;
    CNavPoint_CNavPointPed_0049D060(&leaderPoint, leader);

    float ahead = 1.0f;
    const CPedPerception_t* perception = (const CPedPerception_t*)leader->perception;
    if ((perception->bodyFlags & BODY_FLAG_200) || (perception->bodyFlags & BODY_FLAG_100)) {
        ahead = 3.0f;
    }

    // Looks behind a leader that walks backwards. One that stands still counts by its last movement.
    Vec4 moveVelocity = {leader->moveVelocity[0], leader->moveVelocity[1], leader->moveVelocity[2], leader->moveVelocity[3]};
    if (IsNearlyZero(moveVelocity)) {
        moveVelocity = AT(Vec4, leader, 0xFF8);
    }
    // The clump's frame has its matrix at +40: side direction, up, forward (+60), position.
    if (Vec3_Dot_0060D8E0(&moveVelocity, AT(uint8_t*, leader->clump, 0) + 0x60) < 0.0f) {
        ahead = 0.0f - ahead;
    }

    Vec4 offset = Scaled(AT(uint8_t*, leader->clump, 0) + 0x60, ahead);
    Vec4 start = Sum(&offset, &leaderPoint.m_pos);
    offset = Scaled(AT(uint8_t*, leader->clump, 0) + 0x40, maxSpace);
    Vec4 end = Sum(&offset, &leaderPoint.m_pos);
    Whole(line.Start) = start;
    Whole(line.End) = end;
    ColResult_t result;
    float distanceSquared;

    ColLine_t_UpdateDirection_00414CD0(&line);
    ColResult_t_Constructor_004DEB10(&result);
    distanceSquared = NO_HIT_DISTANCE;
    float left = FreeDistance(&line, &result, &distanceSquared, maxSpace);

    // The original does not reset the distance here, so a hit on the left hides one further away on the right.
    ClearResult(&result);
    offset = Scaled(AT(uint8_t*, leader->clump, 0) + 0x40, -maxSpace);
    Whole(line.End) = Sum(&offset, &leaderPoint.m_pos);
    ColLine_t_UpdateDirection_00414CD0(&line);
    float right = FreeDistance(&line, &result, &distanceSquared, maxSpace);

    left = UpdateSideSpace(&AT(SideSpace, self, 0x3C8), left);
    right = UpdateSideSpace(&AT(SideSpace, self, 0x3D0), right);

    float leftSpacing = SpacingFor(left);
    float rightSpacing = SpacingFor(right);
    *numLeft = (uint32_t)(int64_t)((double)left / leftSpacing);
    uint32_t rightCount = (uint32_t)(int64_t)((double)right / rightSpacing);
    *numRight = rightCount;
    if (rightCount == 0) {
        *spacing = leftSpacing;
    } else if (*numLeft == 0) {
        *spacing = rightSpacing;
    } else {
        *spacing = leftSpacing < rightSpacing ? leftSpacing : rightSpacing;
    }
}

// ---- Chasing ----

static CMobileNavPoint* ChasePointOf(CNavTactics* self, int32_t which) { return &self->mobilePoints[which]; }

static const float* ReactionTimes(CNavTactics* self)
{
    int32_t traits = AT(int32_t, ((CAutoPed*)self->ped)->aiTimers, 0x44);
    return g_MeleeTraits_006E7B80[traits].delayParams;
}

// Everything but the unused fourth word of the position.
static void CopyMobilePoint(CMobileNavPoint* to, const CMobileNavPoint* from)
{
    to->m_pos = from->m_pos;
    to->type = from->type;
    to->reference = from->reference;
    to->velocity = from->velocity;
    to->velocityW = from->velocityW;
}

// Turns the predicted velocity as far as the target will have turned after the ped's reaction
// time, if it keeps turning the way it did since the last look.
static void PredictTurn(CNavTactics* self, const CMobileNavPoint* target, float targetSpeed)
{
    CMobileNavPoint* lastTurn = ChasePointOf(self, CHASE_LAST_TURN);
    Vec4 direction = {target->velocity.x, target->velocity.y, target->velocity.z, target->velocityW};
    Vec3Normalise_0041A840((Vec3*)&direction);
    Vec4 lastDirection = Whole(lastTurn->velocity);
    Vec3Normalise_0041A840((Vec3*)&lastDirection);
    CMobileNavPoint_operatorAssign_0049AA90(lastTurn, target);

    float turned = AngleBetweenVectorsDeg_00422760((const Vec3*)&direction, (const Vec3*)&lastDirection);
    float now = AiTimeSeconds();
    float elapsed = (float)((double)now - self->lastChaseTime);
    self->lastChaseTime = now;
    float turnTime = ReactionTimes(self)[0];
    if (elapsed == 0.0f) {
        elapsed = 0.03f;
    }
    float turn = (float)((double)turnTime / elapsed * turned);

    Vec4 side;
    Vec3_Cross_0060D910(&side, &lastDirection, &g_AxisY_006B3228);
    if (Vec3_Dot_0060D8E0(&direction, &side) > 0.0f) {
        turn = -turn;
    }

    Matrix rotation;
    Sub_00476DE0(&rotation);
    Matrix_SetIdentity_0057E390(&rotation);
    Matrix_SetRotateAxisAngle_0057E440(&rotation, &g_AxisY_006B3228, turn);
    Vec4* predicted = &Whole(ChasePointOf(self, CHASE_PREDICTED)->velocity);
    Vec3_RotateBy_00580390(predicted, &direction, &rotation);
    Vec3_Scale_0060D860(predicted, predicted, targetSpeed);
}

// Runs after a moving target: works out where it can be met and heads there, or straight for the
// target when that is nearly the same way. Notices with some delay that the target starts, stops
// or turns. Returns the time until they meet.
// @fn 0x0049ECD0 st0(ecx,s0,s1,s2,s3)
extern "C" float CNavTactics_ChasePed_0049ECD0(CNavTactics* self, CNavPoint* node, CMobileNavPoint* target, float speed, float reach)
{
    self->mode = NAV_MODE_CHASE;
    CMobileNavPoint seen;
    CMobileNavPoint_CMobileNavPointCopy_0049DAB0(&seen, target);
    CMobileNavPoint* lastSeen = ChasePointOf(self, CHASE_LAST_SEEN);
    CMobileNavPoint* lastTurn = ChasePointOf(self, CHASE_LAST_TURN);

    float now = AiTimeSeconds();
    if (now - (double)0.05f < self->lastChaseTime) {
        // Chased it a moment ago: a target that starts to move is noticed later, one that stops at once.
        if (!Vec3IsZero_0041A300(&seen.velocity)) {
            if (Vec3IsZero_0041A300(&lastSeen->velocity)) {
                self->nextInterceptTime = (float)((double)now + ReactionTimes(self)[2]);
            }
        } else if (!Vec3IsZero_0041A300(&lastSeen->velocity)) {
            self->nextInterceptTime = 0.0f;
        }
    }
    CopyMobilePoint(lastSeen, &seen);

    now = AiTimeSeconds();
    if (now < self->nextInterceptTime) {
        // Still believes in the old velocity.
        seen.velocity = lastTurn->velocity;
        seen.velocityW = lastTurn->velocityW;
    } else {
        self->nextInterceptTime = (float)((double)now + ReactionTimes(self)[1]);
        CopyMobilePoint(lastTurn, lastSeen);
    }

    CMobileNavPoint* predicted = ChasePointOf(self, CHASE_PREDICTED);
    CopyMobilePoint(predicted, &seen);
    CNavPoint meetingPoint;
    meetingPoint.vtable = (void**)vt_CNavPoint_0063E214;
    Whole(meetingPoint.m_pos) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    ClearPoint(&meetingPoint);

    float targetSpeed = Vec3_Length_0060DA40(&seen.velocity);
    float lastSpeed = Vec3_Length_0060DA40(&lastTurn->velocity);
    now = AiTimeSeconds();
    if (now - (double)0.1f < self->lastChaseTime && targetSpeed > 1.5f && lastSpeed > 1.5f) {
        PredictTurn(self, &seen, targetSpeed);
    } else {
        self->lastChaseTime = now;
        CopyMobilePoint(lastTurn, &seen);
    }

    self->interceptTime = CNavTactics_PredictIntercept_0049DC50(self, predicted, speed, reach, &meetingPoint);
    CNavPoint_operatorAssign_0049CF00(&self->point330, &meetingPoint);
    CNavTactics_SetPointTowards_0049DB10(self, &meetingPoint);

    Vec4 toTarget = Difference(target ? &target->m_pos : nullptr, &self->m_posPos);
    Vec4 toMeeting = Difference(&meetingPoint.m_pos, &self->m_posPos);
    float targetDistanceSquared = Vec3_LengthSquared_0060DA30(&toTarget);
    const CNavPoint* finalPoint = &meetingPoint;
    if (!(Vec3_LengthSquared_0060DA30(&toMeeting) < targetDistanceSquared)) {
        Normalize(&toTarget);
        Normalize(&toMeeting);
        if (Vec3_Dot_0060D8E0(&toTarget, &toMeeting) > 0.86f) {
            finalPoint = target;
        }
    }
    CNavigation_SetDestination_0049AD00(self, node, target, finalPoint);
    return self->interceptTime;
}
