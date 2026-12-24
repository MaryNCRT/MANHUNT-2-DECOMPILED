// Ped cover acts: hiding from a threat (CPedActHide), running to cover (CPedActCoverSeek),
// leaving it again (CPedActCoverExit), and the attack tokens and start forwarders of gun
// fights from cover (CPedActGunCoverCombat).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum PedActType {
    ACT_COVER_EXIT = 0x18,
    ACT_HIDE = 0x19,
};

enum NavPointType {
    NAVPOINT_PED = 0,
    NAVPOINT_NONE = 6,
};

enum CoverSeekState {
    COVERSEEK_MOVE_TO_NODE = 1,
    COVERSEEK_GO = 3,
    COVERSEEK_FACE_TARGET = 4,
    COVERSEEK_FACE_AWAY = 5,
};

enum CoverExitState {
    COVEREXIT_STATE_0 = 0,
    COVEREXIT_MOVE_TO_NODE = 1,
    COVEREXIT_GO_TO_TARGET = 2,
    COVEREXIT_BACK_AWAY = 3,
    COVEREXIT_DONE = 6,
    COVEREXIT_FAILED = 7,
};

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_WANTS_COVER = 0x80;

static const float WALK_SPEED = 0.5f;
static const float RUN_SPEED = 0.75f;

extern "C" {
extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActCoverSeek_0063E4B0[];
extern uint8_t vt_CPedActCoverExit_0063E4E8[];
extern uint8_t vt_CPedActHide_0063E510[];
extern uint8_t vt_CPedActGunCoverCombat_0063E538[];

extern uint32_t g_GameTimeMs_006ECE6C;

// Attack tokens: who holds each one, when it runs out, and from when it counts (seconds).
extern CAutoPed* g_Token1Owner_006EADE4;
extern CAutoPed* g_Token2Owner_006EADE8;
extern CAutoPed* g_Token3Owner_006EADEC;
extern CAutoPed* g_Token4Owner_006EADF0;
extern CAutoPed* g_Token5Owner_006EADF4;
extern float g_Token1Expiry_006EADF8;
extern float g_Token1ReadyTime_006EADFC;
extern float g_Token2Expiry_006EAE00;
extern float g_Token2ReadyTime_006EAE04;
extern float g_Token3Expiry_006EAE08;
extern float g_Token3ReadyTime_006EAE0C;
extern float g_Token4Expiry_006EAE10;
extern float g_Token5Expiry_006EAE14;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Negate_0060D8C0(void* out, const void* a);
float Vec3_LengthSquared_0060DA30(const void* v);

void* CPedAct_Ctor_00474350(CPedAct* self, CAutoPed* ped);
CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedActEvade* CPedActEvade_CPedActEvade_0047E650(CPedActEvade* self, CAutoPed* ped);
void Sub_0047D6F0(CPedActCoverExit* self);
void CPedActHide_BlockNode_0047EE60(CPedActHide* self, GraphNode_t* node);

void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t spread);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t spread);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);

void* CNavPoint_CNavPointNode_0049D030(CNavPoint* self, void* node);
void* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavTactics_GoToNode_0049D980(CNavTactics* self, void* node, const Vec3* position);
void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const Vec3* position, float distance);

int32_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x0047E650 eax(ecx,s0)
// @abi 0x0047D6F0 void(ecx)
// @abi 0x0047EE60 void(ecx,s0)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049D030 eax(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D980 void(ecx,s0,s1)
// @abi 0x0049FE30 void(ecx,s0,s1)
// @abi 0x00496050 eax(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x004F9A80 eax(ecx)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D5630 eax(ecx)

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

// Moves an act to a new state and drops its sub act. False when it is in that state already.
template <class Act> static bool ChangeState(Act* self, int32_t state)
{
    if (self->m_state == state) {
        return false;
    }
    self->m_state = state;
    StopSubAct(self);
    self->subAct = nullptr;
    return true;
}

static void DeleteAct(CPedAct* act)
{
    if (act) {
        CallThis<void>(VFUNC(act, 0x00), act, 1);
    }
}

// Stops walking; the ped turns to the direction, if there is one.
static void StopNavigation(CPedAct* self, const Vec4* direction)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, direction);
}

static void ConstructNavPoint(CNavPoint* point)
{
    AT(float, point, 0x10) = 0.0f;
    point->m_pos.z = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.x = 0.0f;
    point->reference = nullptr;
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->type = NAVPOINT_NONE;
}

// All that is left of a nav point's destructor.
static void DestroyNavPoint(CNavPoint* point)
{
    point->vtable = (void**)vt_CNavPoint_0063E214;
}

// Walks when no melee weapon is out and the secondary distance is short, runs otherwise.
static void ChooseSpeedToNode(CPedAct* self)
{
    if (!(CPedAct_GetPedNavigation_004742D0(self)->m_secondaryDist > 3.5f)
        && !CCombat_t_HasMeleeWeapon_00496050(CPedAct_GetPedMovement_00474300(self))) {
        CPedAct_GetPedMotion_004742E0(self)->m_speed = WALK_SPEED;
    } else {
        CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    }
}

// ---- Hiding ----

// Starts hiding from the same threat again, with another search distance.
// @fn 0x0047D310 void(ecx,s0)
extern "C" void CPedActHide_Restart_0047D310(CPedActHide* self, float distance)
{
    AT(float, self, 0x40) = distance;
    CallThis<void>(VFUNC(self, 0x08), self);
    CallThis<void>(VFUNC(self, 0x18), self, &AT(CNavPoint, self, 0x18));
}

// @fn 0x0047D340 void(ecx)
extern "C" void CPedActHide_Stop_0047D340(CPedActHide* self)
{
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    self->m_pPed->autoPedFlags &= ~AUTOPED_WANTS_COVER;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x144) = 1;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x15C) = 0;
    StopSubAct(self);
}

// @fn 0x0047D3B0 void(ecx)
extern "C" void CPedActHide_EnterState0_0047D3B0(CPedActHide* self)
{
    if (!ChangeState(self, 0)) {
        return;
    }
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
}

// ---- Seeking cover ----

// @fn 0x0047D4A0 void(ecx)
extern "C" void CPedActCoverSeek_Destructor_0047D4A0(CPedActCoverSeek* self)
{
    self->vtable = (void**)vt_CPedActCoverSeek_0063E4B0;
    DeleteAct(self->m_pGo);
    DestroyNavPoint(&AT(CNavPoint, self, 0x5C));
    DestroyNavPoint(&AT(CNavPoint, self, 0x40));
    DestroyNavPoint(&AT(CNavPoint, self, 0x24));
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// Takes cover from a ped: the ped is both the target and the threat.
// @fn 0x0047D4E0 void(ecx,s0,s1,s2)
extern "C" void CPedActCoverSeek_StartOverload9_0047D4E0(CPedActCoverSeek* self, CAutoPed* ped, int32_t mode, const Vec4* direction)
{
    CNavPoint threat;
    CNavPoint_CNavPointPed_0049D060(&threat, ped);
    CallThis<void>(VFUNC(self, 0x20), self, ped, &threat, mode, direction);
}

// The target given as a ped.
// @fn 0x0047D520 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActCoverSeek_StartOverload8_0047D520(CPedActCoverSeek* self, CAutoPed* targetPed, const CNavPoint* threat, int32_t mode, const Vec4* direction)
{
    CNavPoint target;
    CNavPoint_CNavPointPed_0049D060(&target, targetPed);
    CallThis<void>(VFUNC(self, 0x1C), self, &target, threat, mode, direction);
}

// Fills in the default angle and distances. The original picks the maximum distance by the
// mode of the previous start; the new mode is stored only later, in Start.
// @fn 0x0047D560 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActCoverSeek_StartOverload7_0047D560(CPedActCoverSeek* self, const CNavPoint* target, const CNavPoint* threat, int32_t mode, const Vec4* direction)
{
    float maxDistance;
    switch (self->m_mode) {
    case 1:
    case 3:
        maxDistance = 12.0f;
        break;
    case 2:
        maxDistance = 10.0f;
        break;
    default:
        maxDistance = 7.0f;
        break;
    }
    float minCosine = (float)cos(1.5707963705062866);  // a right angle
    CallThis<void>(VFUNC(self, 0x18), self, target, threat, mode, direction, minCosine, 4.0f, maxDistance, 4);
}

// @fn 0x0047D5F0 void(ecx)
extern "C" void CPedActCoverSeek_Stop_0047D5F0(CPedActCoverSeek* self)
{
    self->m_pPed->autoPedFlags &= ~AUTOPED_WANTS_COVER;
    StopSubAct(self);
}

// @fn 0x0047D610 eax(ecx)
extern "C" int32_t CPedActCoverSeek_IsGoSettled_0047D610(CPedActCoverSeek* self)
{
    return self->m_state == COVERSEEK_GO && AT(int32_t, self->m_pGo, 0x10) == 0;
}

// @fn 0x0047D630 void(ecx,s0)
extern "C" void CPedActCoverSeek_EnterMoveToNode_0047D630(CPedActCoverSeek* self, void* node)
{
    if (!ChangeState(self, COVERSEEK_MOVE_TO_NODE)) {
        return;
    }
    CNavTactics_GoToNode_0049D980(CPedAct_GetPedNavigation_004742D0(self), node, nullptr);
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    ChooseSpeedToNode(self);
}

// ---- Leaving cover ----

// The target ped is also the threat.
// @fn 0x0047D710 void(ecx,s0,s1,s2)
extern "C" void CPedActCoverExit_StartOverload8_0047D710(CPedActCoverExit* self, CAutoPed* ped, int32_t mode, const Vec4* direction)
{
    CNavPoint threat;
    CNavPoint_CNavPointPed_0049D060(&threat, ped);
    CallThis<void>(VFUNC(self, 0x1C), self, ped, &threat, mode, direction);
}

// The target given as a ped.
// @fn 0x0047D750 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActCoverExit_StartOverload7_0047D750(CPedActCoverExit* self, CAutoPed* targetPed, const CNavPoint* threat, int32_t mode, const Vec4* direction)
{
    CNavPoint target;
    CNavPoint_CNavPointPed_0049D060(&target, targetPed);
    CallThis<void>(VFUNC(self, 0x18), self, &target, threat, mode, direction);
}

// Remembers the node the ped stands at.
// @fn 0x0047D940 void(ecx)
extern "C" void CPedActCoverExit_EnterState0_0047D940(CPedActCoverExit* self)
{
    if (!ChangeState(self, COVEREXIT_STATE_0)) {
        return;
    }
    AT(CNavNode*, self, 0x10) = CPedAct_GetPedNavigation_004742D0(self)->m_pCurrentNode;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
}

// @fn 0x0047D9A0 void(ecx,s0)
extern "C" void CPedActCoverExit_EnterMoveToNode_0047D9A0(CPedActCoverExit* self, void* node)
{
    if (!ChangeState(self, COVEREXIT_MOVE_TO_NODE)) {
        return;
    }
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CNavTactics_GoToNode_0049D980(CPedAct_GetPedNavigation_004742D0(self), node, nullptr);
    ChooseSpeedToNode(self);
}

// Runs to the target: to its current node when it is a ped, else to the point itself.
// @fn 0x0047DA50 void(ecx)
extern "C" void CPedActCoverExit_EnterState2_0047DA50(CPedActCoverExit* self)
{
    if (!ChangeState(self, COVEREXIT_GO_TO_TARGET)) {
        return;
    }
    CPedMotion_SetArriveDistances_00499DA0(CPedAct_GetPedMotion_004742E0(self), 2.0f, 2);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    if (self->m_targetType == NAVPOINT_PED) {
        void* node = CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self->m_targetPtr);
        CNavTactics_GoToNode_0049D980(CPedAct_GetPedNavigation_004742D0(self), node, nullptr);
    } else {
        CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
        CallThis<void>(VFUNC(navigation, 0x08), navigation, &AT(CNavPoint, self, 0x40));
    }
}

// @fn 0x0047DAE0 void(ecx)
extern "C" void CPedActCoverExit_EnterState3_0047DAE0(CPedActCoverExit* self)
{
    if (!ChangeState(self, COVEREXIT_BACK_AWAY)) {
        return;
    }
    CPedMotion_SetArriveDistances_00499DA0(CPedAct_GetPedMotion_004742E0(self), 1.0f, 2);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    CNavTactics_BackAwayFrom_0049FE30(CPedAct_GetPedNavigation_004742D0(self), &self->m_targetPos, 5.0f);
}

// @fn 0x0047DB60 void(ecx)
extern "C" void CPedActCoverExit_EnterDone_0047DB60(CPedActCoverExit* self)
{
    if (ChangeState(self, COVEREXIT_DONE)) {
        StopNavigation(self, nullptr);
    }
}

// @fn 0x0047DBA0 void(ecx)
extern "C" void CPedActCoverExit_EnterFailed_0047DBA0(CPedActCoverExit* self)
{
    if (ChangeState(self, COVEREXIT_FAILED)) {
        StopNavigation(self, nullptr);
    }
}

// ---- Comparing acts, and hiding places ----

// Whether the other act is also a hide act, from the same threat.
// @fn 0x0047DBE0 eax(ecx,s0)
extern "C" int32_t CPedActHide_IsSameAs_0047DBE0(CPedActHide* self, CPedActHide* other)
{
    return self->m_type == other->m_type && self->m_threatPtr == other->m_threatPtr;
}

// Whether the other act has the same type and target. Also used by CPedActCoverExit.
// @fn 0x0047DC30 eax(ecx,s0)
extern "C" int32_t CPedActCoverSeek_IsSameAs_0047DC30(CPedActCoverSeek* self, CPedActCoverSeek* other)
{
    return self->m_type == other->m_type && self->m_targetPtr == other->m_targetPtr;
}

// True within 5 units of the point in m_threatPos, and always before the ped has first hidden.
// @fn 0x0047DE80 eax(ecx)
extern "C" int32_t CPedActHide_IsNearHidePlace_0047DE80(CPedActHide* self)
{
    if (!self->m_hasEnteredHide) {
        return 1;
    }
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->m_threatPos, &navigation->m_posPos);
    return Vec3_LengthSquared_0060DA30(&offset) < 25.0f;
}

// True when the world blocks the line from the ped's head to the threat (to its head when it is
// a ped). The callers pass the node they consider, but it is not looked at.
// @fn 0x0047DEF0 eax(ecx,s0)
extern "C" int32_t CPedActHide_IsLineToThreatBlocked_0047DEF0(CPedActHide* self, void* /*node*/)
{
    Vec4 from = *CPed_GetHeadBonePosition_004F9A80(self->m_pPed);
    Vec4 to;
    if (self->m_threatType == NAVPOINT_PED) {
        to = *CPed_GetHeadBonePosition_004F9A80((CPed*)self->m_threatPtr);
    } else {
        to = AT(Vec4, self, 0x1C);  // m_threatPos and the word after it
    }
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &from, &to);
    if (line.Length == 0.0f) {
        return 0;
    }
    return ColLine_t_TestWorld_004D5630(&line) != 0;
}

// ---- Seeking cover, continued ----

// @fn 0x0047E1C0 eax(ecx,s0:b)
extern "C" CPedActCoverSeek* CPedActCoverSeek_ScalarDeletingDtor_0047E1C0(CPedActCoverSeek* self, uint8_t flags)
{
    CPedActCoverSeek_Destructor_0047D4A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Stops and turns to face away from the direction it was moving in.
// @fn 0x0047E1E0 void(ecx)
extern "C" void CPedActCoverSeek_EnterState5_0047E1E0(CPedActCoverSeek* self)
{
    if (!ChangeState(self, COVERSEEK_FACE_AWAY)) {
        return;
    }
    // Without a valid direction the original negates a null pointer.
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    const Vec3* moveDirection = navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&direction, moveDirection);
    StopNavigation(self, &direction);
}

// Stops and turns to the target.
// @fn 0x0047E420 void(ecx)
extern "C" void CPedActCoverSeek_EnterState4_0047E420(CPedActCoverSeek* self)
{
    if (!ChangeState(self, COVERSEEK_FACE_TARGET)) {
        return;
    }
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &self->m_targetPos, &navigation->m_posPos);
    StopNavigation(self, &direction);
}

// ---- Constructors and destructors ----

// @fn 0x0047E4C0 eax(ecx,s0)
extern "C" CPedActCoverExit* CPedActCoverExit_CPedActCoverExit_0047E4C0(CPedActCoverExit* self, CAutoPed* ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActCoverExit_0063E4E8;
    ConstructNavPoint(&AT(CNavPoint, self, 0x24));
    ConstructNavPoint(&AT(CNavPoint, self, 0x40));
    ConstructNavPoint(&AT(CNavPoint, self, 0x5C));
    AT(float, self, 0x88) = 0.0f;
    self->m_dir.z = 0.0f;
    self->m_dir.y = 0.0f;
    self->m_dir.x = 0.0f;
    self->m_type = ACT_COVER_EXIT;
    return self;
}

// @fn 0x0047E560 eax(ecx,s0:b)
extern "C" CPedActCoverExit* CPedActCoverExit_ScalarDeletingDtor_0047E560(CPedActCoverExit* self, uint8_t flags)
{
    Sub_0047D6F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0047ECC0 eax(ecx,s0)
extern "C" CPedActHide* CPedActHide_CPedActHide_0047ECC0(CPedActHide* self, CAutoPed* ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActHide_0063E510;
    ConstructNavPoint(&AT(CNavPoint, self, 0x18));
    PtrList_t* blockedNodes = &AT(PtrList_t, self, 0x50);
    blockedNodes->count = 0;
    blockedNodes->head = nullptr;
    blockedNodes->tail = nullptr;
    blockedNodes->cursor = nullptr;

    CPedActEvade* evade = (CPedActEvade*)Mem_Alloc_00580ED0(sizeof(CPedActEvade));
    if (evade) {
        evade = CPedActEvade_CPedActEvade_0047E650(evade, ped);
    }
    self->m_pEvade = evade;
    self->m_type = ACT_HIDE;
    return self;
}

// @fn 0x0047ED50 void(ecx)
extern "C" void CPedActHide_Destructor_0047ED50(CPedActHide* self)
{
    PtrList_t* blockedNodes = &AT(PtrList_t, self, 0x50);
    self->vtable = (void**)vt_CPedActHide_0063E510;
    PtrList_t_Clear_00605A80(blockedNodes);
    DeleteAct(self->m_pEvade);
    PtrList_t_Clear_00605A80(blockedNodes);  // the list's own destructor
    DestroyNavPoint(&AT(CNavPoint, self, 0x18));
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// @fn 0x0047F1F0 eax(ecx,s0:b)
extern "C" CPedActHide* CPedActHide_ScalarDeletingDtor_0047F1F0(CPedActHide* self, uint8_t flags)
{
    CPedActHide_Destructor_0047ED50(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The node in the navigation's nav point at +158, or null when that is unset.
static GraphNode_t* GetNavigationNode(CPedAct* self)
{
    const CNavPoint& point = AT(CNavPoint, CPedAct_GetPedNavigation_004742D0(self), 0x158);
    return point.type != NAVPOINT_NONE ? (GraphNode_t*)point.reference : nullptr;
}

// Gives up on the dark node the ped was using, blocks it for a while, and starts over.
// @fn 0x0047F3F0 void(ecx)
extern "C" void CPedActHide_AbandonNode_0047F3F0(CPedActHide* self)
{
    if (GetNavigationNode(self) && GraphNode_t_IsDark_0041A3D0(GetNavigationNode(self)) && GetNavigationNode(self)) {
        CPedActHide_BlockNode_0047EE60(self, GetNavigationNode(self));
    }
    CPedActHide_EnterState0_0047D3B0(self);
}

// ---- Gun combat from cover ----

// @fn 0x004808B0 void(ecx)
extern "C" void CPedActGunCoverCombat_Destructor_004808B0(CPedActGunCoverCombat* self)
{
    self->vtable = (void**)vt_CPedActGunCoverCombat_0063E538;
    DeleteAct(self->m_pCoverSeek);
    DeleteAct(self->m_pCoverExit);
    DeleteAct(self->m_pPeek);
    DestroyNavPoint(&AT(CNavPoint, self, 0xDC));
    DestroyNavPoint(&AT(CNavPoint, self, 0xB8));
    DestroyNavPoint(&AT(CNavPoint, self, 0x58));
    DestroyNavPoint(&AT(CNavPoint, self, 0x3C));
    DestroyNavPoint(&AT(CNavPoint, self, 0x20));
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// Fights a ped from the default 3 to 20 units away.
// @fn 0x00480920 void(ecx,s0,s1,s2)
extern "C" void CPedActGunCoverCombat_StartOverload9_00480920(CPedActGunCoverCombat* self, CAutoPed* target, word_t paramA8, word_t param90)
{
    CNavPoint targetPoint;
    CNavPoint_CNavPointPed_0049D060(&targetPoint, target);
    CallThis<void>(VFUNC(self, 0x18), self, target, &targetPoint, 3.0f, 20.0f, paramA8, param90);
}

// The place to attack given as a node.
// @fn 0x00480970 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void CPedActGunCoverCombat_StartOverload8_00480970(CPedActGunCoverCombat* self, CAutoPed* target, void* node, float minDistance, float maxDistance, word_t paramA8, word_t param90)
{
    CNavPoint targetPoint;
    CNavPoint_CNavPointNode_0049D030(&targetPoint, node);
    CallThis<void>(VFUNC(self, 0x18), self, target, &targetPoint, minDistance, maxDistance, paramA8, param90);
}

// The place to attack given as a ped.
// @fn 0x004809C0 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void CPedActGunCoverCombat_StartOverload7_004809C0(CPedActGunCoverCombat* self, CAutoPed* target, CAutoPed* placePed, float minDistance, float maxDistance, word_t paramA8, word_t param90)
{
    CNavPoint targetPoint;
    CNavPoint_CNavPointPed_0049D060(&targetPoint, placePed);
    CallThis<void>(VFUNC(self, 0x18), self, target, &targetPoint, minDistance, maxDistance, paramA8, param90);
}

// Frees every attack token whose time has run out.
// @fn 0x00480A10 void()
extern "C" void CPedActGunCoverCombat_ExpireAttackTokens_00480A10()
{
    float now = AiTimeSeconds();
    if (now > g_Token1Expiry_006EADF8) {
        g_Token1Owner_006EADE4 = nullptr;
    }
    if (now > g_Token2Expiry_006EAE00) {
        g_Token2Owner_006EADE8 = nullptr;
    }
    if (now > g_Token3Expiry_006EAE08) {
        g_Token3Owner_006EADEC = nullptr;
    }
    if (now > g_Token4Expiry_006EAE10) {
        g_Token4Owner_006EADF0 = nullptr;
    }
    if (now > g_Token5Expiry_006EAE14) {
        g_Token5Owner_006EADF4 = nullptr;
    }
}

// Whether this act's ped holds any of the five attack tokens.
// @fn 0x00480AB0 eax(ecx)
extern "C" int32_t CPedActGunCoverCombat_HasAttackToken_00480AB0(CPedActGunCoverCombat* self)
{
    CAutoPed* ped = self->m_pPed;
    return g_Token1Owner_006EADE4 == ped || g_Token2Owner_006EADE8 == ped || g_Token3Owner_006EADEC == ped
        || g_Token4Owner_006EADF0 == ped || g_Token5Owner_006EADF4 == ped;
}

// The ped holding attack token 3, once the token's start delay has passed.
// @fn 0x00480AF0 eax()
extern "C" CAutoPed* CPedActGunCoverCombat_GetToken3Owner_00480AF0()
{
    return AiTimeSeconds() > g_Token3ReadyTime_006EAE0C ? g_Token3Owner_006EADEC : nullptr;
}

// The same for token 1.
// @fn 0x00480B30 eax()
extern "C" CAutoPed* CPedActGunCoverCombat_GetToken1Owner_00480B30()
{
    return AiTimeSeconds() > g_Token1ReadyTime_006EADFC ? g_Token1Owner_006EADE4 : nullptr;
}

// The same for token 2.
// @fn 0x00480B70 eax()
extern "C" CAutoPed* CPedActGunCoverCombat_GetToken2Owner_00480B70()
{
    return AiTimeSeconds() > g_Token2ReadyTime_006EAE04 ? g_Token2Owner_006EADE8 : nullptr;
}
