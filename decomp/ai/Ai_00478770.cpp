// The peds' acts, updates: using an object, orbiting a target, peeking, going to a ped or place alone
// or in a group, patrolling and evading; and the searches for nodes to take cover at or to leave it.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGroupNav.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/CPedActPatrol.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedActUse.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

// CPedAct::m_type
enum PedActType : int32_t {
    kActGoto = 1,
};

// CNavPoint::type and CNavigation::m_destType
enum NavPointType : int32_t {
    kNavPointPed = 0,
    kNavPointEntity = 1,
    kNavPointNode = 2,
    kNavPointPosition = 3,
    kNavPointType4 = 4,
    kNavPointFormation = 5,
    kNavPointNone = 6,
};

// CEntity::classFlags
enum EntityClass : uint32_t {
    kClassHunter = 0x1F,
    kClassPlayer = 0x20F,
    kClassHeldUseable = 0xA0001,  // (?) the ped takes hold of it and keeps action 4C8 set
};

enum {
    kEntityFlag8 = 0x8,
    kEntityFlag800 = 0x800,
    kPedFlag10 = 0x10,  // CPed::pedFlags: follows its leader's movement (?)
    kEventUse = 0x4B,
};

enum UseState : int32_t { kUseGo = 0, kUseTurn = 1, kUseUsing = 2, kUseDone = 3 };
enum OrbitState : int32_t { kOrbitStay = 0, kOrbitMoveAway = 1, kOrbitApproach = 2 };
enum GotoState : int32_t { kGotoStart = 0, kGotoGroup = 2, kGotoStuck = 3, kGotoPassing = 5 };
enum PatrolState : int32_t { kPatrolWalk = 0, kPatrolWait = 1 };
enum EvadeState : int32_t { kEvadeRun = 0, kEvadeStay = 1, kEvadeCornered = 2 };

// Which nodes the cover searches prefer.
enum NodeSearchMode : int32_t { kAwayFromTarget = 0, kTowardTarget = 1, kAnyNode = 2 };

static const float kWalkSpeed = 0.5f;
static const float kRunSpeed = 0.75f;
static const float kNoLookDir = 999.99f;

// One stop of a patrol path.
struct PatrolWaitPoint {
    void* node;
    uint32_t waitSeconds;
    Vec4 lookDir;     // x 999.99 means none
    int32_t forward;  // walking direction it counts for, as CPedActPatrol::m_direction
};
MH2_OFFSET(PatrolWaitPoint, waitSeconds, 0x4);
MH2_OFFSET(PatrolWaitPoint, lookDir, 0x8);
MH2_OFFSET(PatrolWaitPoint, forward, 0x18);

extern "C" {
void CPedAct_Update_00474390(CPedAct* self);
CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CPedSpace* Sub_004742F0(CPedAct* self);  // the ped's surroundings
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
PedCondition_t* CPedAct_GetPedCondition_00474310(CPedAct* self);
CSquad* Sub_00474330(CPedAct* self);            // the ped's current squad
CSquadController* Sub_00474340(CPedAct* self);  // the ped's squad controller

void CPedActPeek_EnterState0_00475890(CPedActPeek* self);
int32_t CPedActGroupNav_IsStarting_00475D20(CPedActGroupNav* self);
void CPedActGoto_UpdateGroup_004762A0(CPedActGoto* self);
void CPedActGoto_StopIfPassedTarget_004781A0(CPedActGoto* self);
void CPedActGoto_FindAlternateNode_004781D0(CPedActGoto* self);
void CPedActPatrol_AdvanceNode_0042F200(CPedActPatrol* self);
int32_t CPedActPatrol_IsAtWaitPoint_007CCFE0(CPedActPatrol* self, const PatrolWaitPoint* point);
void CPedActGo_Update_00478D20(CPedActGo* self);
void CPedActEvade_UpdateWalkFlag_00476890(CPedActEvade* self);
void CPedActEvade_UpdateThreat_00479200(CPedActEvade* self);
int32_t CPedActEvade_IsCornered_004793B0(CPedActEvade* self);
void CPedActEvade_EnterRun_0047BA90(CPedActEvade* self);
CPedAct* FindInList_0051D390(CPedAct* first, int32_t type);

void CAutoPed_SetAction4C8_00434D06(CAutoPed* self);
void CAutoPed_ClearAction4C8_0051D830(CAutoPed* self);
CSquad* CAutoPed_GetSquad_00428552(CAutoPed* self);
void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
void CPed_SetUseable_004F8B20(CPed* self, void* useable);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
int32_t CSquad_RemoveMember_004A1560(CSquad* self, CAutoPed* ped);
int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec3* point);

int32_t CPedBodyAnim_t_IsSneakWalking_007CCDE0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSneaking_004A3570(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);

int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);
void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, Vec3* position);
void CCombat_t_ClearTarget_00494860(CCombat_t* self);

void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius);
void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t slack);
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CPedMotion_SetFollowDistance_00499E60(CPedMotion* self, float distance, int32_t slack);

CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec3* position);
void CNavPoint_SetPed_0049D140(CNavPoint* self, void* ped);
void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, void* formationPoint);

int32_t CNavigation_HasField254Or258_00475680(CNavigation* self);
void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
void* CNavigation_GetSecondPathNode_0049B290(CNavigation* self);
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node);  // works on any list
void CNavTactics_GoToNode_0049D980(CNavTactics* self, CNavNode* node, const Vec3* position);
void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const Vec4* target, float distance);
CNavNode* CNavTactics_FindNodeInDirectionA_0049E180(CNavTactics* self, CNavPoint* target, CNavPoint* from, float distance,
                                                    const Vec4* direction, PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeA_0049E2E0(CNavTactics* self, CNavPoint* target, PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeTowardTargetA_0049F450(CNavTactics* self, CNavPoint* target, CNavPoint* from, float distance,
                                                     PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeAwayFromTargetA_0049F4D0(CNavTactics* self, CNavPoint* target, CNavPoint* from, float distance,
                                                       PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeInDirectionB_0049E440(CNavTactics* self, CNavPoint* target, CNavPoint* from, float distance,
                                                    const Vec4* direction, PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeB_0049E5A0(CNavTactics* self, CNavPoint* target, PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeTowardTargetB_0049F550(CNavTactics* self, CNavPoint* target, CNavPoint* from, float distance,
                                                     PtrList_t* excluded);
CNavNode* CNavTactics_FindNodeAwayFromTargetB_0049F5D0(CNavTactics* self, CNavPoint* target, CNavPoint* from, float distance,
                                                       PtrList_t* excluded);

PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
void PtrList_t_Clear_00605A80(PtrList_t* self);

float GetGameTimeSeconds_00414DA0();
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const Vec3* v);
int32_t Vec3IsZero_0041A300(const Vec3* self);
void Vec3Normalise_0041A840(Vec3* self);
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* source);
float AngleBetweenVectorsDeg_00422760(const Vec3* a, const Vec3* b);

extern uint32_t g_GameTimeMs_006ECE6C;
extern PtrList_t g_PeekingPeds_006EAD10;
extern PtrList_t g_OccupiedNavNodes_006EAF1C;
extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;  // next node of the walk in progress
extern Camera_t* g_Camera_00789488;
}
// @abi 0x00474390 void(ecx)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474310 eax(ecx)
// @abi 0x00474330 eax(ecx)
// @abi 0x00474340 eax(ecx)
// @abi 0x00475890 void(ecx)
// @abi 0x00475D20 eax(ecx)
// @abi 0x004762A0 void(ecx)
// @abi 0x004781A0 void(ecx)
// @abi 0x004781D0 void(ecx)
// @abi 0x0042F200 void(ecx)
// @abi 0x007CCFE0 eax(ecx,s0)
// @abi 0x00478D20 void(ecx)
// @abi 0x00476890 void(ecx)
// @abi 0x00479200 void(ecx)
// @abi 0x004793B0 eax(ecx)
// @abi 0x0047BA90 void(ecx)
// @abi 0x0051D390 eax(s0,s1)
// @abi 0x00434D06 void(ecx)
// @abi 0x0051D830 void(ecx)
// @abi 0x00428552 eax(ecx)
// @abi 0x0051EC10 void(ecx,s0)
// @abi 0x004F8B20 void(ecx,s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x004A1560 eax(ecx,s0)
// @abi 0x004A2C00 eax(ecx,s0)
// @abi 0x007CCDE0 eax(ecx)
// @abi 0x004903F0 eax(ecx)
// @abi 0x004757C0 eax(ecx)
// @abi 0x004034F6 eax(ecx)
// @abi 0x004A3570 eax(ecx)
// @abi 0x00402B00 eax(ecx)
// @abi 0x00496070 eax(ecx)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x00496B00 void(ecx,s0)
// @abi 0x00494860 void(ecx)
// @abi 0x00499D60 void(ecx,s0)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x00499E60 void(ecx,s0,s1)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049D0D0 void(ecx,s0)
// @abi 0x00475680 eax(ecx)
// @abi 0x004031F6 eax(ecx)
// @abi 0x0049B290 eax(ecx)
// @abi 0x00476DB0 eax(ecx,s0)
// @abi 0x0049D980 void(ecx,s0,s1)
// @abi 0x0049FE30 void(ecx,s0,s1)
// @abi 0x0049E180 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x0049E2E0 eax(ecx,s0,s1)
// @abi 0x0049F450 eax(ecx,s0,s1,s2,s3)
// @abi 0x0049F4D0 eax(ecx,s0,s1,s2,s3)
// @abi 0x0049E440 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x0049E5A0 eax(ecx,s0,s1)
// @abi 0x0049F550 eax(ecx,s0,s1,s2,s3)
// @abi 0x0049F5D0 eax(ecx,s0,s1,s2,s3)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00414DA0 st0()
// @abi 0x005C0880 void(ecx)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00414BF0 eax(ecx,s0)
// @abi 0x00422760 st0(ecx,s0)

// ---- Helpers ----

// Virtual functions of the acts, by vtable offset.
static void Act_Update(CPedAct* act) { CallThis<void>(VFUNC(act, 0x4), act); }
static void Act_Stop(CPedAct* act) { CallThis<void>(VFUNC(act, 0x8), act); }
static int32_t Act_Slot20(CPedAct* act) { return CallThis<int32_t>(VFUNC(act, 0x20), act); }

static CNavTactics* Navigation(CPedAct* act) { return CPedAct_GetPedNavigation_004742D0(act); }
static CPedMotion* Motion(CPedAct* act) { return CPedAct_GetPedMotion_004742E0(act); }
static CCombat_t* Combat(CPedAct* act) { return CPedAct_GetPedMovement_00474300(act); }

// Virtual functions of the ped's navigation, by vtable offset.
static void Navigation_SetDestination(CNavigation* navigation, CNavPoint* target, CNavPoint* secondary)
{
    CallThis<void>(VFUNC(navigation, 0xC), navigation, target, secondary, (void*)nullptr);
}
// Stops the ped and lets it turn to the direction, if one is given (0049D720 CNavTactics_StopMoving).
static void Navigation_Stop(CNavigation* navigation, const Vec4* direction)
{
    CallThis<void>(VFUNC(navigation, 0x10), navigation, direction);
}
static int32_t Navigation_HasArrived(CNavigation* navigation)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation);
}
static int32_t Navigation_IsWithin(CNavigation* navigation, float distance)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x1C), navigation, distance);
}

static void StopSubAct(CPedAct* act)
{
    if (act->subAct) {
        Act_Stop(act->subAct);
    }
}

// Position of the point the ped itself is at.
static const Vec4* OwnPosition(const void* navigation)
{
    return &AT(const Vec4, navigation, 0x1B4);
}

static const Vec4* ForwardAxis(const CEntity* entity) { return &AT(const Vec4, AT(uint8_t*, entity->clump, 0), 0x60); }
static const Vec4* Position(const CEntity* entity) { return &AT(const Vec4, AT(uint8_t*, entity->clump, 0), 0x70); }

static CPedPerception_t* Perception(CAutoPed* ped) { return (CPedPerception_t*)ped->perception; }

static bool IsOfClass(const CEntity* entity, uint32_t flags) { return (entity->classFlags & flags) == flags; }

// Stored as a float by the original before it is used.
static float GameTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static Vec3* AsVec3(Vec4* v) { return (Vec3*)v; }
static const Vec3* AsVec3(const Vec4* v) { return (const Vec3*)v; }

static bool IsTiny(float value)
{
    return __builtin_fabsf(value) <= 1e-05f;
}

static void NormaliseUnlessTiny(Vec4* v)
{
    if (!(IsTiny(v->x) && IsTiny(v->y) && IsTiny(v->z))) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(AsVec3(v)));
        Vec3_Scale_0060D860(AsVec3(v), AsVec3(v), scale);
    }
}

// ---- CPedActUse ----

// Turns the ped to the object on the ground plane. Returns the direction in toTarget.
static void FaceUseTarget(CPedActUse* self, Vec4* toTarget)
{
    Vec3_Sub_0060D830(toTarget, Position(self->m_pTarget), Position(self->m_pPed));
    toTarget->y = 0.0f;
    if (!Vec3IsZero_0041A300(AsVec3(toTarget))) {
        Vec3Normalise_0041A840(AsVec3(toTarget));
        Navigation_Stop(Navigation(self), toTarget);
    } else {
        Navigation_Stop(Navigation(self), nullptr);
    }
}

// Walks to the object, turns to it and uses it for the act's delay.
// @fn 0x00478770 void(ecx)
extern "C" void CPedActUse_Update_00478770(CPedActUse* self)
{
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};

    switch (self->m_state) {
    case kUseGo: {
        Motion(self)->m_speed = kWalkSpeed;
        if (Navigation_HasArrived(Navigation(self))) {
            self->m_state = kUseTurn;
            return;
        }
        const Vec3* destination = &Navigation(self)->finalPoint.m_pos;
        if (CPedSpace_IsLineBlocked_004A2C00(Sub_004742F0(self), destination)) {
            self->m_state = kUseDone;
        }
        break;
    }
    case kUseTurn:
        if (!IsOfClass(self->m_pTarget, kClassHeldUseable)) {
            FaceUseTarget(self, &toTarget);
            self->m_state = kUseUsing;
            self->m_useStart = GameTimeSeconds();
            return;
        }
        FaceUseTarget(self, &toTarget);
        CPed_SetUseable_004F8B20(self->m_pPed, self->m_pTarget);
        if (Vec3_Dot_0060D8E0(AsVec3(ForwardAxis(self->m_pPed)), AsVec3(&toTarget)) > (double)0.9986f) {
            CAutoPed_SetAction4C8_00434D06(self->m_pPed);
            self->m_useStart = GetGameTimeSeconds_00414DA0();
            self->m_state = kUseUsing;
            TriggerEntityEvent_005DFCC0(self->m_pPed, kEventUse);
        }
        break;
    case kUseUsing:
        if (GameTimeSeconds() > (double)self->m_useDelay + self->m_useStart) {
            CAutoPed_ClearAction4C8_0051D830(self->m_pPed);
            self->m_state = kUseDone;
            return;
        }
        if (IsOfClass(self->m_pTarget, kClassHeldUseable)) {
            CAutoPed_SetAction4C8_00434D06(self->m_pPed);
        }
        break;
    }
}

// ---- CPedActOrbit ----

// The ped stays between these two distances of the target. By offset, as the header has the two
// names the wrong way round.
static float InnerRadius(const CPedActOrbit* self) { return AT(const float, self, 0x14); }
static float OuterRadius(const CPedActOrbit* self) { return AT(const float, self, 0x18); }

// Set: walk backwards from a target that is too near, instead of the evade act.
static int32_t BacksAway(const CPedActOrbit* self) { return AT(const int32_t, self, 0x20); }

static void BackAwayFromTarget(CPedActOrbit* self)
{
    const Vec4* target = OwnPosition(((CAutoPed*)self->m_pTarget)->navigation);
    CNavTactics_BackAwayFrom_0049FE30(Navigation(self), target, InnerRadius(self));
}

// Keeps the ped at a distance from the target: goes to it when too far, moves away when too near.
// @fn 0x004795A0 void(ecx)
extern "C" void CPedActOrbit_Update_004795A0(CPedActOrbit* self)
{
    CPedAct_Update_00474390(self);
    CPedMotion_SetArriveDistances_00499DA0(Motion(self), (float)(OuterRadius(self) - 0.5), 1);
    CPedMotion_SetFollowDistance_00499E60(Motion(self), (float)(InnerRadius(self) + 0.5), 1);

    CNavPoint targetPoint;
    CNavPoint pedPoint;
    CNavPoint_CNavPointPed_0049D060(&targetPoint, (CAutoPed*)self->m_pTarget);
    CNavPoint_CNavPointPed_0049D060(&pedPoint, self->m_pPed);
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, &targetPoint.m_pos, &pedPoint.m_pos);
    self->m_curDist = Vec3_Length_0060DA40(AsVec3(&toTarget));

    // Takes over the target of a hunter it stays with.
    if (IsOfClass(self->m_pTarget, kClassHunter)) {
        CAutoPed* targetsTarget = ((CAutoPed*)self->m_pTarget)->target;
        if (targetsTarget && !self->m_pPed->target) {
            CAutoPed_SetTarget_0051EC10(self->m_pPed, targetsTarget);
        }
    }

    switch (self->m_state) {
    case kOrbitStay:
        Motion(self)->speedOverride = -1.0f;
        if (self->m_curDist > OuterRadius(self)) {
            self->m_state = kOrbitApproach;
            StopSubAct(self);
            self->subAct = self->m_pGoto;
            CallThis<void>(VFUNC(self->m_pGoto, 0x18), self->m_pGoto, self->m_pTarget);
            CPedMotion_SetArriveDistances_00499DA0(Motion(self), (float)(OuterRadius(self) - 0.5), 1);
            AT(int32_t, self->m_pGoto, 0x64) = 0;
        } else if (self->m_curDist < InnerRadius(self)) {
            StopSubAct(self);
            if (BacksAway(self)) {
                self->subAct = nullptr;
                BackAwayFromTarget(self);
            } else {
                self->subAct = self->m_pEvade;
                CallThis<void>(VFUNC(self->m_pEvade, 0x28), self->m_pEvade, self->m_pTarget, InnerRadius(self));
            }
            self->m_state = kOrbitMoveAway;
        }
        break;

    case kOrbitMoveAway: {
        if (CCombat_t_HasGun_00496070(Combat(self))) {
            Motion(self)->m_speed = kWalkSpeed;
        }
        if (BacksAway(self) && AT(int32_t, Navigation(self), 0x448) == 0) {
            BackAwayFromTarget(self);
        }
        bool done = BacksAway(self) && Navigation_HasArrived(Navigation(self));
        if (done || (self->subAct == self->m_pEvade && self->m_pEvade->m_state == 0)) {
            self->m_state = kOrbitStay;
        }
        break;
    }

    case kOrbitApproach:
        if (!(OuterRadius(self) > Navigation(self)->m_secondaryDist)) {
            Motion(self)->m_speed = kRunSpeed;
        } else if (OuterRadius(self) - 1.5 < Navigation(self)->m_secondaryDist
                   && CCombat_t_HasGun_00496070(Combat(self))) {
            Motion(self)->m_speed = kWalkSpeed;
        } else {
            self->m_state = kOrbitStay;
        }
        break;
    }

    CCombat_t_SetTargetPed_007CF840(Combat(self), (CAutoPed*)self->m_pTarget);
}

// ---- CPedActPeek ----

// Starts to peek from 0.1 m before the given position at the target. The two vectors are kept: the
// side to lean to and one more direction (?).
// @fn 0x004798B0 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActPeek_Start_004798B0(CPedActPeek* self, const Vec4* position, const Vec4* direction,
                                           const Vec4* leanDirection, const CNavPoint* target)
{
    const Vec4* pedPosition = OwnPosition(Navigation(self));
    Vec4 toPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPosition, position, pedPosition);
    toPosition.y = 0.0f;
    float distance = (float)(Vec3_Length_0060DA40(AsVec3(&toPosition)) - (double)0.1f);

    Vec4 peekPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    if (distance <= 0.0f) {
        peekPosition = *OwnPosition(Navigation(self));
    } else {
        NormaliseUnlessTiny(&toPosition);
        Vec3_Scale_0060D860(AsVec3(&toPosition), AsVec3(&toPosition), distance);
        Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&sum, OwnPosition(Navigation(self)), &toPosition);
        peekPosition = sum;
    }

    // The original keeps the address of this local variable as the point's reference.
    CNavPoint* peekPoint = &AT(CNavPoint, self, 0x14);
    peekPoint->type = kNavPointPosition;
    peekPoint->reference = &peekPosition;
    CNavPoint_SetPosition_0049CF30(peekPoint, AsVec3(&peekPosition));

    CNavPoint* targetPoint = &AT(CNavPoint, self, 0x30);
    targetPoint->m_pos = target->m_pos;
    targetPoint->type = target->type;
    targetPoint->reference = target->reference;

    AT(Vec4, self, 0x4C) = *direction;
    AT(Vec4, self, 0x5C) = *leanDirection;
    self->m_state3End = 0.0f;
    AT(float, self, 0x74) = 0.0f;
    AT(float, self, 0x70) = 0.0f;

    ColSphere_t* eyeSphere = &AT(ColSphere_t, self, 0x8C);
    ColSphere_t* hitSphere = &AT(ColSphere_t, self, 0xB4);
    eyeSphere->radius = 0.7f;
    eyeSphere->radiusSq = 0.7f * 0.7f;  // 0.48999998, one float step below 0.49f
    hitSphere->radiusSq = 0.7f * 0.7f;
    hitSphere->radius = 0.7f;
    AT(int32_t, self, 0xDC) = 0;  // the eye positions are not known yet

    PtrList_t_PushFront_00556F10(&g_PeekingPeds_006EAD10, self->m_pPed);
    self->m_state = 2;
    CPedActPeek_EnterState0_00475890(self);
}

// ---- CPedActGoto ----

// Aims at the next node of the path when it lies ahead of the running ped. False when there is none.
static bool AimAlongPath(CPedActGoto* self)
{
    Vec4 node = {0.0f, 0.0f, 0.0f, 0.0f};
    if (Navigation(self)->m_moveDist < 2.3f) {
        if (CNavigation_GetSecondPathNode_0049B290(Navigation(self))) {
            node = *(const Vec4*)CNavigation_GetSecondPathNode_0049B290(Navigation(self));
        }
    } else if (CNavigation_GetFirstPathNode_004031F6(Navigation(self))) {
        node = *(const Vec4*)CNavigation_GetFirstPathNode_004031F6(Navigation(self));
    }
    if (Vec3IsZero_0041A300(AsVec3(&node))) {
        return false;
    }

    Vec4 toNode = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toNode, &node, OwnPosition(Navigation(self)));
    if (!Vec3IsZero_0041A300(AsVec3(&toNode))) {
        Vec3Normalise_0041A840(AsVec3(&toNode));
        if (Vec3_Dot_0060D8E0(AsVec3(&toNode), AsVec3(ForwardAxis(self->m_pPed))) > 0.5f) {
            // From 1 m above the ground to eye height.
            node.y = (float)(node.y - 1.0 + 1.83f);
            CCombat_t_SetTargetPosition_00496B00(Combat(self), AsVec3(&node));
        }
    }
    return true;
}

// Crouches when the ped it follows sneaks, unless the ped itself has to run to keep up.
static bool ShouldCrouchWith(CAutoPed* leader, CAutoPed* ped)
{
    CPedBodyAnim_t* leaderAnim = leader->m_pBodyAnim;
    if ((CPedBodyAnim_t_IsSneakWalking_007CCDE0(leaderAnim) || CPedBodyAnim_t_IsSneakRunning_004903F0(leaderAnim))
        && !CPedBodyAnim_t_IsRunning_004757C0(ped->m_pBodyAnim)) {
        return true;
    }
    return CPedBodyAnim_t_IsStandingState_004034F6(leader->m_pBodyAnim)
        && CPedBodyAnim_t_IsSneaking_004A3570(ped->m_pBodyAnim);
}

// Whether the first of the ped's current squad is the leader of the ped's own squad.
static bool OwnLeaderIsFirst(CPedAct* self)
{
    CSquadController* controller = Sub_00474340(self);
    return (void*)((CSquad*)controller->squad)->sortedMembers[0] == ((CSquad*)controller->ownSquad)->leader;
}

// Number of sorted members of the squad.
static uint32_t NumSorted(const CSquad* squad) { return (uint32_t)squad->dirty; }

// Goes to a ped, node or position: decides what to aim at and whether to crouch, then runs the state.
// @fn 0x0047AAB0 void(ecx)
extern "C" void CPedActGoto_Update_0047AAB0(CPedActGoto* self)
{
    if (Navigation(self)->m_isStuck && self->m_state != kGotoStuck) {
        // Gives up after three seconds when already at the destination's node, else at once.
        self->m_state = kGotoStuck;
        CNavTactics* navigation = Navigation(self);
        void* currentNode = navigation->m_nodePointType == kNavPointNone ? nullptr : navigation->m_nodePointPtr;
        navigation = Navigation(self);
        void* destination = navigation->m_destType == kNavPointNone ? nullptr : navigation->m_pDestTarget;
        if (currentNode == destination) {
            self->m_endTime = (float)(GameTimeSeconds() + 3.0);
        } else {
            self->m_endTime = (float)(GameTimeSeconds() + (double)0.01f);
        }
    } else if (self->m_pPed->target
               && (NumSorted(CAutoPed_GetSquad_00428552(self->m_pPed)) == 1 || self->m_targetType != kNavPointPed
                   || self->m_targetPtr != self->m_pPed->target)) {
        CAutoPed* target = self->m_pPed->target;
        CCombat_t_SetTargetPed_007CF840(Combat(self), target);
    } else if (!(Motion(self)->m_speed_34 == kRunSpeed && AimAlongPath(self))) {
        CCombat_t_ClearTarget_00494860(Combat(self));
    }

    CAutoPed* ped = self->m_pPed;
    if ((ped->pedFlags & kPedFlag10) && self->m_targetType == kNavPointPed && self->m_targetPtr != ped->target) {
        int32_t crouch = ShouldCrouchWith((CAutoPed*)self->m_targetPtr, ped);
        Motion(self)->m_crouch = crouch;
    }

    switch (self->m_state) {
    case kGotoStart:
        CallThis<void>(VFUNC(self, 0x2C), self);
        break;
    case kGotoGroup:
        CPedActGoto_UpdateGroup_004762A0(self);
        break;
    case kGotoStuck: {
        CAutoPed* target = self->m_pPed->target;
        if (target) {
            CCombat_t_SetTargetPed_007CF840(Combat(self), target);
        } else {
            CCombat_t_ClearTarget_00494860(Combat(self));
        }
        if (GameTimeSeconds() > self->m_endTime) {
            CallThis<void>(VFUNC(self, 0x28), self);
        }
        break;
    }
    case kGotoPassing:
        CPedActGoto_StopIfPassedTarget_004781A0(self);
        break;
    }

    AT(int32_t, self, 0x60) = OwnLeaderIsFirst(self);
}

// State 0 of the goto: walks alone or with the squad until the destination is reached.
// @fn 0x0047AE90 void(ecx)
extern "C" void CPedActGoto_UpdateGroupNav_0047AE90(CPedActGoto* self)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x18);
    CNavPoint* secondary = &AT(CNavPoint, self, 0x34);

    // Alone: sets the destination again when the navigation has another one.
    if (NumSorted(Sub_00474330(self)) == 1) {
        bool changed;
        if (target->type == kNavPointPed) {
            changed = Navigation(self)->targetPoint.type != kNavPointPed;
        } else {
            changed = Navigation_HasArrived(Navigation(self))
                && Navigation(self)->targetPoint.reference != secondary->reference;
        }
        if (changed) {
            Navigation_SetDestination(Navigation(self), target, secondary);
        }
    }

    if (AT(int32_t, self, 0x64) != 0) {
        Act_Update((CPedAct*)self->m_pGroupNav);
    } else if (NumSorted(Sub_00474330(self)) > 1) {
        CAutoPed* ped = self->m_pPed;
        CSquad_RemoveMember_004A1560(Sub_00474330(self), ped);
    }

    // Another ped stands at the node it is going to.
    CNavTactics* navigation = Navigation(self);
    if (!Navigation_HasArrived(navigation)
        && CNavigation_IsNodeInPath_00476DB0(&g_OccupiedNavNodes_006EAF1C, navigation->m_pDestTarget)
        && target->type == kNavPointNode) {
        void* node = target->reference;
        PtrListNode_t* last = AT(PtrList_t, Navigation(self), 0x2B0).tail;
        if (node == (last ? last->data : nullptr)) {
            CPedActGoto_FindAlternateNode_004781D0(self);
        }
    }

    if (OwnLeaderIsFirst(self)) {
        if (CPedActGroupNav_IsStarting_00475D20(self->m_pGroupNav)
            || (AT(int32_t, self, 0x60) == 0 && OwnLeaderIsFirst(self))) {
            Navigation_SetDestination(Navigation(self), target, secondary);
        }
        if (!IsOfClass(self->m_pPed, kClassPlayer)) {
            if (target->type == kNavPointNode) {
                CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
            } else if (!(self->m_pPed->pedFlags & kPedFlag10)) {
                CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 0);
            } else if (target->type == kNavPointPed) {
                if (CPedBodyAnim_t_IsInWallState_00402B00(((CAutoPed*)target->reference)->m_pBodyAnim)) {
                    CPedMotion_SetArriveDistances_00499DA0(Motion(self), 5.0f, 1);
                } else {
                    CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 1);
                }
            }
        }
        if (Navigation(self)->targetPoint.reference != secondary->reference) {
            return;
        }
    } else {
        // The original calls the search on the squad's first ped but hands it this ped's own acts,
        // so it always finds an act of this ped; the squad is fetched for nothing.
        CPedAct* ownActs = (CPedAct*)self->m_pPed->actController;
        Sub_00474330(self);
        CPedAct* act = FindInList_0051D390(ownActs, kActGoto);
        if (act) {
            if (!Act_Slot20(act) || !Navigation_HasArrived(Navigation(self))) {
                return;
            }
            self->m_state = kGotoGroup;
            if (Act_Slot20(act) && Navigation_IsWithin(Navigation(self), 4.0f)
                && CNavigation_HasField254Or258_00475680(Navigation(self))) {
                self->m_state = kGotoGroup;
            }
            return;
        }
    }

    if (Navigation_HasArrived(Navigation(self))) {
        self->m_state = kGotoGroup;
    }
}

// ---- CPedActPatrol ----

// Fields of the patrol act not in the header yet.
static PtrList_t* WaitPoints(CPedActPatrol* self) { return AT(PtrList_t*, self, 0x3C); }
static PtrListNode_t*& CurrentWaitPoint(CPedActPatrol* self) { return AT(PtrListNode_t*, self, 0x40); }

static const PatrolWaitPoint* WaitPointOf(const PtrListNode_t* entry)
{
    return (const PatrolWaitPoint*)entry->data;
}

static void NextWaitPoint(CPedActPatrol* self)
{
    CurrentWaitPoint(self) = CurrentWaitPoint(self)->next;
    if (!CurrentWaitPoint(self)) {
        CurrentWaitPoint(self) = WaitPoints(self)->head;
    }
}

static void GoToNextNode(CPedActPatrol* self)
{
    CPedActPatrol_AdvanceNode_0042F200(self);
    CNavNode* node = (CNavNode*)((PtrListNode_t*)self->m_pCurrentNode)->data;
    CNavTactics_GoToNode_0049D980(Navigation(self), node, nullptr);
}

// Walks from node to node of the path and waits at its wait points.
// @fn 0x0047B1C0 void(ecx)
extern "C" void CPedActPatrol_Update_0047B1C0(CPedActPatrol* self)
{
    Vec4* lookDir = &AT(Vec4, self, 0x24);

    CPedMotion_SetArriveRadius_00499D60(Motion(self), 0.65f);
    CPedMotion* motion = Motion(self);
    motion->runDistance = 1.0f;
    AT(float, motion, 0x54) = 2.0f;
    AT(float, Motion(self), 0x4C) = 1.6f;

    switch (self->m_state) {
    case kPatrolWalk: {
        if (!Navigation_IsWithin(Navigation(self), AT(float, self, 0x18))) {
            return;
        }
        if (!CurrentWaitPoint(self)
            || !CPedActPatrol_IsAtWaitPoint_007CCFE0(self, WaitPointOf(CurrentWaitPoint(self)))) {
            GoToNextNode(self);
            return;
        }

        const PatrolWaitPoint* point = WaitPointOf(CurrentWaitPoint(self));
        self->m_waitStart = GetGameTimeSeconds_00414DA0();
        self->m_waitTime = (float)point->waitSeconds;
        if (point->lookDir.x == kNoLookDir) {
            *lookDir = {0.0f, 0.0f, 0.0f, 0.0f};
        } else {
            Vec4_t_Set_00414BF0(lookDir, &point->lookDir);
            Vec3Normalise_0041A840(AsVec3(lookDir));
        }

        // Skips a second point at the same node: it is the one for the other direction.
        const PtrListNode_t* reached = CurrentWaitPoint(self);
        NextWaitPoint(self);
        if (WaitPointOf(reached)->node == WaitPointOf(CurrentWaitPoint(self))->node) {
            NextWaitPoint(self);
        }
        self->m_state = kPatrolWait;
        break;
    }
    case kPatrolWait:
        if (GameTimeSeconds() > (double)self->m_waitStart + self->m_waitTime) {
            GoToNextNode(self);
            self->m_waitTime = 0.0f;
            *lookDir = {0.0f, 0.0f, 0.0f, 0.0f};
            self->m_state = kPatrolWalk;
        } else if (self->m_waitTime > 0.0f) {
            Navigation_Stop(Navigation(self), lookDir->x != kNoLookDir ? lookDir : nullptr);
        }
        break;
    }
}

// ---- CPedActEvade ----

// States 1 and 2 stand still (004768D0 and 00476910, one copy for each state).
static void EnterStandingState(CPedActEvade* self, int32_t state)
{
    if (self->m_evadeState == state) {
        return;
    }
    self->m_evadeState = state;
    StopSubAct(self);
    self->subAct = nullptr;
    Motion(self)->speedOverride = 0.0f;
}

// Brings the point up to date with the ped or formation point it stands for.
static void RefreshPoint(CNavPoint* point)
{
    switch (point->type) {
    case kNavPointPed:
        CNavPoint_SetPed_0049D140(point, point->reference);
        break;
    case kNavPointFormation:
        CNavPoint_SetFormationPoint_0049D0D0(point, point->reference);
        break;
    case kNavPointEntity:  // the original looks at the entity's flag 8 here, but does nothing either way
    case kNavPointType4:
        break;
    }
}

static void AimAtOwnTarget(CPedAct* self)
{
    CAutoPed* target = self->m_pPed->target;
    if (target) {
        CCombat_t_SetTargetPed_007CF840(Combat(self), target);
    }
}

// Runs from the threat, waits at a distance until it comes nearer, or stands cornered. The ped never
// gets tired of it.
// @fn 0x0047C340 void(ecx)
extern "C" void CPedActEvade_Update_0047C340(CPedActEvade* self)
{
    PedCondition_t* condition = CPedAct_GetPedCondition_00474310(self);
    condition->stamina = condition->maxRunTime;

    switch (self->m_evadeState) {
    case kEvadeRun: {
        Motion(self)->speedOverride = -1.0f;
        Motion(self)->m_speed = kRunSpeed;
        CPedActGo_Update_00478D20(self);
        CPedActEvade_UpdateWalkFlag_00476890(self);
        CPedActEvade_UpdateThreat_00479200(self);
        if (!CPedActEvade_IsCornered_004793B0(self)) {
            return;
        }
        // Stands still until the threat comes nearer than this stage.
        const float& threatDistance = AT(float, self, 0x24);
        if (threatDistance > 25.0f) {
            self->m_distanceStage = 25.0f;
        } else if (threatDistance > 15.0f) {
            self->m_distanceStage = 15.0f;
        } else if (threatDistance > 5.0f) {
            self->m_distanceStage = 5.0f;
        } else {
            EnterStandingState(self, kEvadeCornered);
            return;
        }
        EnterStandingState(self, kEvadeStay);
        break;
    }
    case kEvadeStay: {
        Navigation(self)->run = 1;
        CNavPoint* threat = &AT(CNavPoint, self, 0x28);
        RefreshPoint(threat);
        Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toThreat, &threat->m_pos, OwnPosition(Navigation(self)));
        float distanceSquared = Vec3_LengthSquared_0060DA30(&toThreat);
        float stageSquared = self->m_distanceStage * self->m_distanceStage;
        if (stageSquared > distanceSquared) {
            CPedActEvade_EnterRun_0047BA90(self);
        }
        AimAtOwnTarget(self);
        break;
    }
    case kEvadeCornered:
        Navigation(self)->run = 1;
        AimAtOwnTarget(self);
        self->m_state = 0;
        CPedActGo_Update_00478D20(self);
        if (Navigation(self)->pathLength > 10.0f && !CPedActEvade_IsCornered_004793B0(self)) {
            self->m_evadeState = kEvadeRun;
        } else {
            self->m_state = 2;
        }
        break;
    }
}

// ---- Tests and node searches of the fights ----

// Whether the ped's target points its weapon at the ped. A player locked on to somebody is judged by
// the lock when the ped has a gun, else by where the camera looks.
// @fn 0x0047CD20 eax(s0)
extern "C" int32_t IsTargetAimingAtPed_0047CD20(CAutoPed* ped)
{
    CAutoPed* target = ped->target;
    float angle;
    if (IsOfClass(target, kClassPlayer)) {
        if (CCombat_t_HasGun_00496070((CCombat_t*)ped->m_pAim)) {
            return ((CPlayer*)target)->target == ped;
        }

        Vec4 toPed = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toPed, Position(ped), Position(target));
        toPed.y = 0.0f;
        Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
        if (cameraFrame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(cameraFrame);
        }
        Vec4 view = *(const Vec4*)cameraFrame->world.m[2];
        view.y = 0.0f;
        NormaliseUnlessTiny(&toPed);
        NormaliseUnlessTiny(&view);
        angle = AngleBetweenVectorsDeg_00422760(AsVec3(&toPed), AsVec3(&view));
    } else {
        angle = __builtin_fabsf(Perception(ped)->targetInfo.angleToTarget);
    }

    // Weapons that spread need not point as exactly.
    uint32_t weaponFlags = Perception(target)->gun.weaponFlags;
    float limit = 3.0f;
    if (weaponFlags & 0x40) {
        limit = 9.0f;
    } else if (weaponFlags & 0x4) {
        limit = 5.0f;
    }
    // The first test is redundant, but the original has it.
    return limit > angle || limit + 5.0 > angle;
}

// Puts the node on the list unless it is null or there already; true when it was added.
static bool ExcludeNode(PtrList_t* excluded, void* node)
{
    if (!node || CNavigation_IsNodeInPath_00476DB0(excluded, node)) {
        return false;
    }
    PtrList_t_PushFront_00556F10(excluded, node);
    return true;
}

static bool IsNodeInRange(const CNavNode* node, const Vec3* threat, float minDistance, float maxDistance)
{
    Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toThreat, threat, node);
    float distance = Vec3_Length_0060DA40(AsVec3(&toThreat));
    return minDistance <= distance && distance <= maxDistance;
}

// Finds a node to take cover at that lies within the act's distances of the threat, or null. The
// ped's own node does not count, nor do the occupied ones.
// @fn 0x0047EAA0 eax(ecx,s0)
extern "C" CNavNode* CPedActCoverSeek_FindCoverNode_0047EAA0(CPedActCoverSeek* self, int32_t mode)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x40);
    CNavPoint* start = &AT(CNavPoint, self, 0x5C);
    void*& currentNode = AT(void*, self, 0x10);
    PtrList_t* excluded = &g_OccupiedNavNodes_006EAF1C;

    const Vec4* direction = Vec3IsZero_0041A300(&self->m_dir) ? nullptr : &AT(const Vec4, self, 0x80);
    bool added = ExcludeNode(excluded, currentNode);

    CNavNode* node = nullptr;
    if (direction) {
        node = CNavTactics_FindNodeInDirectionB_0049E440(Navigation(self), target, start, self->m_minCosine, direction, excluded);
    } else {
        if (mode == kAnyNode) {
            node = CNavTactics_FindNodeB_0049E5A0(Navigation(self), target, excluded);
            if (!node) {
                // None: goes to the middle of the range.
                Vec4 toThreat;
                Vec3Sub_00415CA0(&toThreat, &self->m_threatPos, OwnPosition(Navigation(self)));
                float distance = Vec3_Length_0060DA40(AsVec3(&toThreat));
                float middle = (float)(((double)self->m_maxDist + self->m_minDist) * 0.5);
                mode = middle > distance ? kTowardTarget : kAwayFromTarget;
            }
        }
        if (mode == kAwayFromTarget) {
            node = CNavTactics_FindNodeAwayFromTargetB_0049F5D0(Navigation(self), target, start, self->m_minCosine, excluded);
        } else if (mode == kTowardTarget) {
            node = CNavTactics_FindNodeTowardTargetB_0049F550(Navigation(self), target, start, self->m_minCosine, excluded);
        }
    }

    if (added) {
        PtrList_t_RemoveData_005F4450(excluded, currentNode);
    }
    if (node && IsNodeInRange(node, &self->m_threatPos, self->m_minDist, self->m_maxDist)) {
        return node;
    }
    return nullptr;
}

// Next ped of the walk through all peds, null at the end.
static CAutoPed* NextPed()
{
    LinkedListNode_t* entry = g_PedListCursor_00758840;
    if (!entry) {
        return nullptr;
    }
    CAutoPed* ped = (CAutoPed*)entry->data;
    g_PedListCursor_00758840 = entry->next;
    return ped;
}

// Finds a node to go to when leaving cover, within the act's distances of the threat, or null. The
// nodes the peds are at do not count.
// @fn 0x0047EFE0 eax(ecx,s0,s1)
extern "C" CNavNode* CPedActCoverExit_FindExitNode_0047EFE0(CPedActCoverExit* self, int32_t mode, float distance)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x40);
    CNavPoint* start = &AT(CNavPoint, self, 0x5C);
    const Vec4* direction = Vec3IsZero_0041A300(&self->m_dir) ? nullptr : &AT(const Vec4, self, 0x7C);

    PtrList_t excluded = {0, nullptr, nullptr, nullptr};
    g_PedListCursor_00758840 = g_PedList_00758838;
    while (CAutoPed* ped = NextPed()) {
        if (ped->flags & kEntityFlag800) {
            continue;
        }
        CNavNode* occupied = ((CNavigation*)ped->navigation)->m_pCurrentNode;
        if (occupied) {
            PtrList_t_PushFront_00556F10(&excluded, occupied);
        }
    }
    bool added = ExcludeNode(&excluded, self->m_pStartNode);

    CNavNode* node = nullptr;
    if (direction) {
        node = CNavTactics_FindNodeInDirectionA_0049E180(Navigation(self), target, start, distance, direction, &excluded);
    } else if (mode == kAwayFromTarget) {
        node = CNavTactics_FindNodeAwayFromTargetA_0049F4D0(Navigation(self), target, start, distance, &excluded);
    } else if (mode == kTowardTarget) {
        node = CNavTactics_FindNodeTowardTargetA_0049F450(Navigation(self), target, start, distance, &excluded);
    } else if (mode == kAnyNode) {
        node = CNavTactics_FindNodeA_0049E2E0(Navigation(self), target, &excluded);
    }

    if (added) {
        PtrList_t_RemoveData_005F4450(&excluded, self->m_pStartNode);
    }
    PtrList_t_Clear_00605A80(&excluded);

    const float& minDistance = AT(float, self, 0x1C);
    const float& maxDistance = AT(float, self, 0x20);
    if (!node || !IsNodeInRange(node, &self->m_threatPos, minDistance, maxDistance)) {
        node = nullptr;
    }
    PtrList_t_Clear_00605A80(&excluded);  // the list's destructor
    return node;
}
