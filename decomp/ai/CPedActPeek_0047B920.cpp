// Ped acts: walking in a squad (CPedActGroupNav) and firing round or over the edge of a wall
// (CPedActPeek): the updates of both, and the search for a spot at the wall to peek from.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFormationPoint.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActGroupNav.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrList_t.h"

enum GroupNavState : int32_t {
    GROUPNAV_ALONE = 0,
    GROUPNAV_IN_SQUAD = 1,
    GROUPNAV_FOLLOW_PED = 2,
};

enum PeekState : int32_t {
    PEEK_GO_TO_WALL = 0,
    PEEK_TAKE_WALL = 1,
    PEEK_CHOOSE_SIDE = 2,
    PEEK_LEAN_OUT = 3,
    PEEK_AIM = 4,
    PEEK_FINISHED = 5,
    PEEK_COOL_DOWN = 6,
};

// CNavPoint::type
enum NavPointType : int32_t {
    NAVPOINT_PED = 0,
    NAVPOINT_ENTITY = 1,
    NAVPOINT_4 = 4,
    NAVPOINT_FORMATION = 5,
};

// CPedBodyAnim_t::currentState
enum BodyState : int32_t {
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_32 = 0x32,
    BT_WALL_33 = 0x33,
    BT_WALL_PEEK = 0x36,
    BT_WALL_FIRE = 0x37,
};

// CPed::pedFlags: which edge of the wall the ped is at
static const uint32_t PED_WALL_LEFT = 0x10000;
static const uint32_t PED_WALL_RIGHT = 0x20000;
// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_10 = 0x10;
static const uint32_t BODY_FLAG_8000000 = 0x8000000;
static const uint32_t ITEM_IS_GUN = 1;  // CItemPerception::flags
static const int32_t HIT_ENTITY = 8;  // ColResult_t::hitKind

static const float SPEED_RUN = 0.75f;
static const float SPEED_WALK = 0.5f;
static const float NO_SPEED_OVERRIDE = -1.0f;
static const float NO_HIT_DISTANCE = 3.4028235e+38f;

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int16_t g_MaterialTypes_0077E918[];              // material id to material type
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type

float GetGameTimeSeconds_00414DA0();
float RandomFloatInRange_0057DC70(float min, float max);

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
Vec4* VectorScale_00430900(Vec4* out, const Vec4* v, float scale);
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);

CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CPedSpace* Sub_004742F0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
PedCondition_t* CPedAct_GetPedCondition_00474310(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);
CSquad* Sub_00474330(CPedAct* self);            // the squad the ped is in now
CSquadController* Sub_00474340(CPedAct* self);  // the ped's squad controller

void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t slack);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);

CAutoPed* CNavTactics_FindPedInFrontOnPath_0049F650(CNavTactics* self, PtrList_t* peds, float distance,
                                                    uint32_t minSharedNodes);
int32_t CNavTactics_SharesNodeWith_007CFB50(CNavTactics* self, CAutoPed* otherPed);
int32_t CNavTactics_IsStopped_0049D4D0(CNavTactics* self);
void CNavTactics_MoveToPosition_004A0020(CNavTactics* self, const Vec3* position);
Vec3* CNavigation_GetMoveDir_00475620(CNavigation* self);
void CNavigation_UpdateGoal_0049B180(CNavigation* self, const CNavPoint* point);
void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, void* formationPoint);
void CNavPoint_SetPed_0049D140(CNavPoint* self, void* ped);

CSquad* CAutoPed_GetSquad_00428552(CAutoPed* self);
int32_t CSquad_AddMember_007CFC60(CSquad* self, CAutoPed* ped);
int32_t CSquad_RemoveMember_004A1560(CSquad* self, CAutoPed* ped);
void CSquad_Rebuild_004A14B0(CSquad* self, int32_t forceSort);
CAutoPed* CSquadController_GetLinkedSlotPed_004A0F00(CSquadController* self);
int32_t CSquadController_IsInFormationPosition_004A0F40(CSquadController* self);
void CPedActGroupNav_EnterState0_00475D40(CPedActGroupNav* self);
void CPedActGroupNav_EnterState1_00475D90(CPedActGroupNav* self);
int32_t CPedActGroupNav_SharesNodeWithLeader_007CCE40(CPedActGroupNav* self);

void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);
void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point);
void CCombat_t_ClearTarget_00494860(CCombat_t* self);
int32_t CCombat_t_IsClipNearlyEmpty_00494CB0(CCombat_t* self);
word_t Sub_00496AF0(CCombat_t* self);  // updates the line of fire and returns whether it is clear
int32_t CGunPerception_GetAmmo_004A6370(CGunPerception* self);

void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CAutoPed_ClearAction4C8_0051D830(CAutoPed* self);
void CAutoPed_SetAction4C8_00434D06(CAutoPed* self);
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsWallFireFinished_00475860(CPedBodyAnim_t* self);
int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec4* point);
int32_t IsTargetAimingAtPed_0047CD20(CAutoPed* ped);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
void ColLine_t_Set_00414D40(ColLine_t* self, const Vec4* start, const Vec4* end);
void ColLine_t_SetStart_0042DFF0(ColLine_t* self, const Vec4* start);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);
int32_t ColLine_t_TestAll_004D63A0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                   int32_t boundsOnly, uint8_t filterByMaterial);
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
void ColResult_t_Reset_00414C80(ColResult_t* self);
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
void MarkIgnoreEntity_004D1040(CEntity* entity);
void PopIgnoreEntity_004D1030();

void CPedActPeek_EnterState1_004758F0(CPedActPeek* self, float duration);
void CPedActPeek_EnterState2_00475970(CPedActPeek* self, float duration);
void CPedActPeek_EnterState3_00479B10(CPedActPeek* self, float duration);
void CPedActPeek_EnterState4_004759E0(CPedActPeek* self, float duration, float secondDuration);
void CPedActPeek_EnterState5_00475AC0(CPedActPeek* self, int32_t result);
void CPedActPeek_ReleaseWallState_00476F00(CPedActPeek* self);
void CPedActPeek_ComputePeekEye_00477230(CPedActPeek* self);
int32_t CPedActPeek_IsPositionTaken_0047A620(CPedActPeek* self, const Vec4* position);
int32_t CPedActPeek_IsTargetInView_004770C0(CPedActPeek* self, const Vec4* target, const Vec4* position,
                                            const Vec4* wallDirection);
int32_t CPedActPeek_CanPeekFrom_00429B23(CPedActPeek* self, const Vec4* threat, const Vec4* position,
                                         const Vec4* direction);
}
// @abi 0x00414DA0 st0()
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA30 st0(s0)
// @abi 0x004308D0 eax(s0,s1,s2)
// @abi 0x00430900 eax(s0,s1,s2)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474310 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x00474330 eax(ecx)
// @abi 0x00474340 eax(ecx)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x00474020 eax(ecx)
// @abi 0x0049F650 eax(ecx,s0,s1,s2)
// @abi 0x007CFB50 eax(ecx,s0)
// @abi 0x0049D4D0 eax(ecx)
// @abi 0x004A0020 void(ecx,s0)
// @abi 0x00475620 eax(ecx)
// @abi 0x0049B180 void(ecx,s0)
// @abi 0x0049D0D0 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x00428552 eax(ecx)
// @abi 0x007CFC60 eax(ecx,s0)
// @abi 0x004A1560 eax(ecx,s0)
// @abi 0x004A14B0 void(ecx,s0)
// @abi 0x004A0F00 eax(ecx)
// @abi 0x004A0F40 eax(ecx)
// @abi 0x00475D40 void(ecx)
// @abi 0x00475D90 void(ecx)
// @abi 0x007CCE40 eax(ecx)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x00496090 void(ecx,s0)
// @abi 0x00494860 void(ecx)
// @abi 0x00494CB0 eax(ecx)
// @abi 0x00496AF0 eax(ecx)
// @abi 0x004A6370 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x0051D830 void(ecx)
// @abi 0x00434D06 void(ecx)
// @abi 0x00402B00 eax(ecx)
// @abi 0x00475860 eax(ecx)
// @abi 0x004A2C00 eax(ecx,s0)
// @abi 0x0047CD20 eax(s0)
// @abi 0x00414A60 eax(ecx)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414D40 void(ecx,s0,s1)
// @abi 0x0042DFF0 void(ecx,s0)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
// @abi 0x004D63A0 eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x004DE2E0 eax(ecx,s0,s1)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x00414C80 void(ecx)
// @abi 0x004DEBD0 ax(ecx)
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x004758F0 void(ecx,s0)
// @abi 0x00475970 void(ecx,s0)
// @abi 0x00479B10 void(ecx,s0)
// @abi 0x004759E0 void(ecx,s0,s1)
// @abi 0x00475AC0 void(ecx,s0)
// @abi 0x00476F00 void(ecx)
// @abi 0x00477230 void(ecx)
// @abi 0x0047A620 eax(ecx,s0)
// @abi 0x004770C0 eax(ecx,s0,s1,s2)
// @abi 0x00429B23 eax(ecx,s0,s1,s2)

static CNavTactics* Navigation(CPedAct* act) { return CPedAct_GetPedNavigation_004742D0(act); }
static CPedMotion* Motion(CPedAct* act) { return CPedAct_GetPedMotion_004742E0(act); }
static CCombat_t* Combat(CPedAct* act) { return CPedAct_GetPedMovement_00474300(act); }
static CPedPerception_t* Perception(CPedAct* act) { return CPedAct_GetPedPerception_00474320(act); }
static CSquad* Squad(CPedAct* act) { return Sub_00474330(act); }

static CNavTactics* NavigationOf(const CAutoPed* ped) { return (CNavTactics*)ped->navigation; }

// Virtual functions of the navigation, by vtable offset.
static int32_t Navigation_Virtual14(CNavTactics* nav) { return CallThis<int32_t>(VFUNC(nav, 0x14), nav); }
static int32_t Navigation_HasArrived(CNavTactics* nav) { return CallThis<int32_t>(VFUNC(nav, 0x18), nav); }
static int32_t Navigation_Virtual1C(CNavTactics* nav, float distance)
{
    return CallThis<int32_t>(VFUNC(nav, 0x1C), nav, distance);
}

// Where the navigation's own ped is.
static const Vec4* OwnPosition(const CNavTactics* nav) { return (const Vec4*)&nav->m_posPos; }

// Side axis (it points to the left of a ped) and position of an entity.
static const Vec4* FrameRow(const CEntity* entity, int32_t offset)
{
    return &AT(const Vec4, AT(uint8_t*, entity->clump, 0), offset);
}
static const Vec4* SideAxis(const CEntity* entity) { return FrameRow(entity, 0x40); }
static const Vec4* Position(const CEntity* entity) { return FrameRow(entity, 0x70); }

// Stored as a float by the original before it is used.
static float GameTimeSeconds() { return (float)(g_GameTimeMs_006ECE6C / 1000.0); }

// ---- CPedActGroupNav ----

// How many sorted members the squad has, the first one included.
static uint32_t NumSorted(const CSquad* squad) { return AT(uint32_t, squad, 0x41C); }

static CAutoPed* FirstMember(CSquad* squad) { return (CAutoPed*)squad->sortedMembers[0]; }

static CAutoPed* FindSquadPedInFront(CPedActGroupNav* self)
{
    return CNavTactics_FindPedInFrontOnPath_0049F650(Navigation(self), (PtrList_t*)self->m_pTarget,
                                                     AT(float, self, 0x2C), AT(uint32_t, self, 0x30));
}

// On its own: joins a ped that walks alone in front, unless the way of this ped is much longer.
static void GroupNav_UpdateAlone(CPedActGroupNav* self)
{
    if (Navigation_Virtual14(Navigation(self))) {
        return;
    }
    if (NumSorted(Squad(self)) != 1) {
        CPedActGroupNav_EnterState1_00475D90(self);
        return;
    }

    CAutoPed* other = FindSquadPedInFront(self);
    if (!other || NumSorted(CAutoPed_GetSquad_00428552(other)) >= 2) {
        return;
    }
    float otherDistance = NavigationOf(other)->targetLine.length;
    if (Navigation(self)->targetLine.length < otherDistance + 6.0) {
        CSquad_AddMember_007CFC60(CAutoPed_GetSquad_00428552(other), self->m_pPed);
        CPedActGroupNav_EnterState1_00475D90(self);
    }
}

// Walks to the ped's place in the formation, slower when it is near and the first member walks. While
// walking it also sets the stance: +A0 of the motion forces the combat-ready one, +A4 forbids it (0051EC70).
// A ped that lags behind takes it and the first member drops it; a ped in place copies the first member.
static void GroupNav_KeepPlace(CPedActGroupNav* self)
{
    Sub_00474340(self);
    Motion(self)->speedOverride = SPEED_RUN;
    if ((Navigation_Virtual1C(Navigation(self), 5.5f) && FirstMember(Squad(self))->motion->m_speed == SPEED_WALK) ||
        (5.5f > Navigation(self)->m_secondaryDist && FirstMember(Squad(self))->motion->m_speed_34 != SPEED_RUN)) {
        Motion(self)->speedOverride = SPEED_WALK;
    }

    float farDistance = 1.0f;
    const CFormationPoint* place = (const CFormationPoint*)Sub_00474340(self)->formationPoint.reference;
    if (AT(uint32_t, place, 0x24) > 0) {  // its row; the first row keeps closer
        CPedMotion_SetArriveDistances_00499DA0(Motion(self), 2.2f, 1);
        farDistance = 2.7f;
    } else {
        CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 2);
    }

    if (Motion(self)->m_speed_34 != SPEED_WALK) {
        return;
    }
    if (farDistance < Navigation(self)->m_secondaryDist) {
        Motion(self)->fieldA4 = 0;
        Motion(self)->fieldA0 = 1;
        FirstMember(Squad(self))->motion->fieldA4 = 1;
        FirstMember(Squad(self))->motion->fieldA0 = 0;
        return;
    }

    if (PedCondition_t_IsTimedStateActive_00474020((PedCondition_t*)FirstMember(Squad(self))->aiTimers) &&
        !PedCondition_t_IsTimedStateActive_00474020(CPedAct_GetPedCondition_00474310(self))) {
        Motion(self)->fieldA4 = 0;
        Motion(self)->fieldA0 = 1;
    } else if (!PedCondition_t_IsTimedStateActive_00474020((PedCondition_t*)FirstMember(Squad(self))->aiTimers) &&
               PedCondition_t_IsTimedStateActive_00474020(CPedAct_GetPedCondition_00474310(self))) {
        Motion(self)->fieldA4 = 1;
        Motion(self)->fieldA0 = 0;
    } else {
        Motion(self)->fieldA0 = 0;
        Motion(self)->fieldA4 = 0;
    }
    FirstMember(Squad(self))->motion->fieldA4 = 0;
    FirstMember(Squad(self))->motion->fieldA0 = 0;
}

// Stands still while the ped it is linked to is moving and the place is already in position behind the
// leader (004A0F40), else goes on to the place.
static void GroupNav_FollowFormation(CPedActGroupNav* self)
{
    if (Sub_00474340(self)->formationPoint.type != NAVPOINT_FORMATION) {
        CSquad_Rebuild_004A14B0(Squad(self), 0);
    }
    CAutoPed* linked = CSquadController_GetLinkedSlotPed_004A0F00(Sub_00474340(self));
    if (linked->motion->m_speed_34 != 0.0f && CSquadController_IsInFormationPosition_004A0F40(Sub_00474340(self))) {
        Motion(self)->speedOverride = 0.0f;
        return;
    }
    CNavPoint* place = &Sub_00474340(self)->formationPoint;
    CNavigation_UpdateGoal_0049B180(Navigation(self), place);
    GroupNav_KeepPlace(self);
}

// In a squad: leaves it when the ped has over 11 m more to go than the first member, or shares no node
// with it; changes to a squad in front that is at least as large.
static void GroupNav_UpdateInSquad(CPedActGroupNav* self)
{
    if (Navigation_Virtual14(Navigation(self))) {
        CPedActGroupNav_EnterState0_00475D40(self);
        return;
    }
    float firstDistance = NavigationOf(FirstMember(Squad(self)))->targetLine.length;
    if (Navigation(self)->targetLine.length > firstDistance + 11.0) {
        CPedActGroupNav_EnterState0_00475D40(self);
        return;
    }

    const CSquadController* controller = Sub_00474340(self);
    if (controller->ownSquad == controller->squad) {
        if (NumSorted(Squad(self)) == 1) {
            CPedActGroupNav_EnterState0_00475D40(self);
            return;
        }
        CSquad_Rebuild_004A14B0(Squad(self), 0);
    }

    CAutoPed* other = FindSquadPedInFront(self);
    const CSquad* otherSquad = other ? CAutoPed_GetSquad_00428552(other) : nullptr;
    if (other && otherSquad != Squad(self)) {
        uint32_t otherCount = (uint32_t)CAutoPed_GetSquad_00428552(other)->members.count;
        if (otherCount >= (uint32_t)Squad(self)->members.count &&
            NumSorted(CAutoPed_GetSquad_00428552(other)) < 8) {
            CSquad_RemoveMember_004A1560(Squad(self), self->m_pPed);
            CSquad_AddMember_007CFC60(CAutoPed_GetSquad_00428552(other), self->m_pPed);
            return;
        }
    }

    controller = Sub_00474340(self);
    if (FirstMember((CSquad*)controller->squad) == ((CSquad*)controller->ownSquad)->leader) {
        Motion(self)->speedOverride = NO_SPEED_OVERRIDE;
        return;
    }

    if (Navigation_HasArrived(Navigation(self)) &&
        Navigation_HasArrived(NavigationOf(FirstMember(Squad(self)))) &&
        Navigation(self)->targetPoint.type == NAVPOINT_PED) {
        const CNavPoint* target = &Navigation(self)->targetPoint;
        CCombat_t_SetTarget_00496090(Combat(self), target);
    } else {
        CCombat_t_ClearTarget_00494860(Combat(self));
    }

    if (CPedActGroupNav_SharesNodeWithLeader_007CCE40(self)) {
        GroupNav_FollowFormation(self);
    } else {
        CPedActGroupNav_EnterState0_00475D40(self);
    }
}

static void GroupNav_EnterStateBySquadSize(CPedActGroupNav* self)
{
    if (NumSorted(Squad(self)) == 1) {
        CPedActGroupNav_EnterState0_00475D40(self);
    } else {
        CPedActGroupNav_EnterState1_00475D90(self);
    }
}

// Waits for one ped (+1C): joins it when it is near its goal; otherwise goes back to walking alone or in
// the squad once that ped stands still or has got ahead of this one.
static void GroupNav_UpdateFollowPed(CPedActGroupNav* self)
{
    const CSquadController* controller = Sub_00474340(self);
    if (controller->ownSquad == controller->squad) {
        CSquad_Rebuild_004A14B0(Squad(self), 1);
    }
    if (NumSorted(Squad(self)) == 1 && GameTimeSeconds() > AT(float, self, 0x28)) {
        CPedActGroupNav_EnterState0_00475D40(self);
        Motion(self)->speedOverride = NO_SPEED_OVERRIDE;
    }
    if (self->m_pPed->target || Motion(self)->m_speed == SPEED_RUN) {
        CPedActGroupNav_EnterState1_00475D90(self);
        return;
    }

    CAutoPed*& followed = AT(CAutoPed*, self, 0x1C);
    CCombat_t_SetTargetPed_007CF840(Combat(self), followed);
    float followedDistance = NavigationOf(followed)->m_secondaryDist;
    if (NumSorted(CAutoPed_GetSquad_00428552(followed)) >= 2) {
        GroupNav_EnterStateBySquadSize(self);
    } else if (2.4f > followedDistance) {
        if (NumSorted(Squad(self)) != 1) {
            CPedActGroupNav_EnterState1_00475D90(self);
        } else if (CNavTactics_SharesNodeWith_007CFB50(Navigation(self), followed) &&
                   NumSorted(CAutoPed_GetSquad_00428552(followed)) < 2) {
            CSquad_AddMember_007CFC60(CAutoPed_GetSquad_00428552(followed), self->m_pPed);
            CPedActGroupNav_EnterState1_00475D90(self);
        } else {
            CPedActGroupNav_EnterState0_00475D40(self);
        }
    } else {
        const Vec4* followedPosition = OwnPosition(NavigationOf(followed));
        Vec4 fromFollowed;
        Vec3Sub_00415CA0(&fromFollowed, OwnPosition(Navigation(self)), followedPosition);
        if (followed->motion->m_speed_34 != 0.0f &&
            !(Vec3_Dot_0060D8E0(&fromFollowed, CNavigation_GetMoveDir_00475620(Navigation(self))) < 0.0f)) {
            return;
        }
        GroupNav_EnterStateBySquadSize(self);
    }
    Motion(self)->speedOverride = NO_SPEED_OVERRIDE;
}

// @fn 0x0047B920 void(ecx)
extern "C" void CPedActGroupNav_Update_0047B920(CPedActGroupNav* self)
{
    switch (self->m_state) {
    case GROUPNAV_ALONE:
        GroupNav_UpdateAlone(self);
        break;
    case GROUPNAV_IN_SQUAD:
        GroupNav_UpdateInSquad(self);
        break;
    case GROUPNAV_FOLLOW_PED:
        GroupNav_UpdateFollowPed(self);
        break;
    }
}

// ---- CPedActPeek ----

// Whether the ped can peek at the threat from what the line has hit, and that is solid cover.
static bool Peek_IsUsableCover(CPedActPeek* self, const Vec4* threatEye, ColResult_t* hit)
{
    if (!CPedActPeek_CanPeekFrom_00429B23(self, threatEye, (const Vec4*)&hit->point, (const Vec4*)&hit->normal)) {
        return false;
    }
    int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
    return g_MaterialStopsFilteredLine_0066A7F8[g_MaterialTypes_0077E918[material]] != 0;
}

static int32_t SetPeekDirection(Vec3* direction, float x, float y)
{
    direction->x = x;
    direction->y = y;
    direction->z = 0.0f;
    return 1;
}

// Looks for cover between the ped and the target, and for the way to fire past it: over it (y = 1), or
// round its right (x = 1) or left (x = -1) edge, tested 1.5 m to that side. With nothing in between,
// looks for cover 1.5 m beside the line, to fire from its near edge. peekPoint gets the place at the wall.
// @fn 0x0047BCE0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPedActPeek_HasClearShot_0047BCE0(CPedActPeek* self, CAutoPed* target, ColResult_t* peekPoint,
                                                     Vec3* direction)
{
    if (GameTimeSeconds() < self->m_state6End + 0.0) {
        return 0;
    }

    Vec4 targetEye = *Position(target);
    Vec4 ownEye = *Position(self->m_pPed);
    targetEye.y += 1.7f;
    ownEye.y += 1.2f;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &ownEye, &targetEye);
    if (Vec3_LengthSquared_0060DA30(&offset) > 400.0f) {
        return 0;
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &ownEye, &targetEye);
    float distance = NO_HIT_DISTANCE;
    ColResult_t_Reset_00414C80(peekPoint);
    Vec4 scaled;
    Vec4 moved;
    if (ColLine_t_FindClosestHitEx_004D6490(&line, 0, 1, 0, peekPoint, &distance, 0, 0)) {
        if (!Peek_IsUsableCover(self, &targetEye, peekPoint)) {
            return 0;
        }

        ColResult_t unused;
        ColResult_t_Constructor_004DEB10(&unused);
        line.Start.y += 0.5f;
        line.End.y += 0.5f;
        ColLine_t_UpdateDirection_00414CD0(&line);
        if (!ColLine_t_TestAll_004D63A0(&line, 0, 1, 0, 0, 0)) {
            return SetPeekDirection(direction, 0.0f, 1.0f);
        }

        Vec4 start;
        Vec4 end;
        VectorAdd_004308D0(&start, &ownEye, VectorScale_00430900(&scaled, SideAxis(self->m_pPed), 1.5f));
        VectorAdd_004308D0(&end, &targetEye, VectorScale_00430900(&scaled, SideAxis(self->m_pPed), 1.5f));
        ColLine_t_Set_00414D40(&line, &start, &end);
        if (!ColLine_t_TestAll_004D63A0(&line, 0, 1, 0, 0, 0)) {
            return SetPeekDirection(direction, -1.0f, 0.0f);
        }

        start = *Vec3Sub_00415CA0(&moved, &ownEye, VectorScale_00430900(&scaled, SideAxis(self->m_pPed), 1.5f));
        end = *Vec3Sub_00415CA0(&moved, &targetEye, VectorScale_00430900(&scaled, SideAxis(self->m_pPed), 1.5f));
        ColLine_t_Set_00414D40(&line, &start, &end);
        if (ColLine_t_TestAll_004D63A0(&line, 0, 1, 0, 0, 0)) {
            return 0;
        }
        return SetPeekDirection(direction, 1.0f, 0.0f);
    }

    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&side, SideAxis(self->m_pPed), 1.5f);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, &ownEye, &side);
    side = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&side, SideAxis(self->m_pPed), 1.5f);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &targetEye, &side);
    ColLine_t_Set_00414D40(&line, &start, &end);
    if (ColLine_t_FindClosestHitEx_004D6490(&line, 0, 1, 0, peekPoint, &distance, 0, 0)) {
        if (!Peek_IsUsableCover(self, &targetEye, peekPoint)) {
            return 0;
        }
        return SetPeekDirection(direction, 1.0f, 0.0f);
    }

    start = *Vec3Sub_00415CA0(&moved, &ownEye, VectorScale_00430900(&scaled, SideAxis(self->m_pPed), 1.5f));
    end = *Vec3Sub_00415CA0(&moved, &targetEye, VectorScale_00430900(&scaled, SideAxis(self->m_pPed), 1.5f));
    ColLine_t_Set_00414D40(&line, &start, &end);
    if (!ColLine_t_FindClosestHitEx_004D6490(&line, 0, 1, 0, peekPoint, &distance, 0, 0) ||
        !Peek_IsUsableCover(self, &targetEye, peekPoint)) {
        return 0;
    }
    return SetPeekDirection(direction, -1.0f, 0.0f);
}

// The act's peek direction: m_leanSide is its x, and these are its y and z.
static bool PeeksOverTop(const CPedActPeek* self) { return AT(float, self, 0x60) == 1.0f; }
static float& StopsWhenLineIsClear(CPedActPeek* self) { return AT(float, self, 0x64); }  // 1 or 0

static ColSphere_t* EyeSphere(CPedActPeek* self) { return &AT(ColSphere_t, self, 0x8C); }
static ColSphere_t* PeekEyeSphere(CPedActPeek* self) { return &AT(ColSphere_t, self, 0xB4); }

static void SetMove(CPed* ped, float x, float y)
{
    ped->moveX = x;
    ped->moveY = y;
}

static void SetMoveMode(CPed* ped, int32_t mode)
{
    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = mode;
}

static bool IsBodyStateBetween(const CPed* ped, int32_t first, int32_t last)
{
    int32_t state = ((const CPedBodyAnim_t*)ped->m_pBodyAnim)->currentState;
    return state >= first && state <= last;
}

static bool IsWallFireFinished(const CAutoPed* ped)
{
    return CPedBodyAnim_t_IsWallFireFinished_00475860((CPedBodyAnim_t*)ped->m_pBodyAnim) != 0;
}

// The ped's own target point is not a ped, and it has fired from the wall.
static bool HasFiredAtNonPed(const CAutoPed* ped)
{
    return AT(int32_t, ped->targetNavPoint, 0x14) != NAVPOINT_PED && IsWallFireFinished(ped);
}

static bool HasGun(CPedActPeek* self) { return (Perception(self)->items.flags & ITEM_IS_GUN) != 0; }

// Puts the ped at the edge of the wall it is going to lean round.
static void Peek_SetWallFlags(CPedActPeek* self)
{
    if (self->m_leanSide == -1.0f) {
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_LEFT, 1);
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_RIGHT, 0);
    } else {
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_LEFT, 0);
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_RIGHT, 1);
    }
}

// Whether the target's eyes are hidden from where the ped is standing.
static bool Peek_IsTargetEyeBlocked(CPedActPeek* self)
{
    Vec4 eye = *Position(self->m_pPed->target);
    eye.y += 1.8f;
    return CPedSpace_IsLineBlocked_004A2C00(Sub_004742F0(self), &eye) != 0;
}

// Goes to the spot at the wall; gives up when it cannot be reached or is no use any more.
static void Peek_UpdateGoToWall(CPedActPeek* self)
{
    Combat(self)->needsReload = 0;
    AT(int32_t, self, 0xDC) = 0;
    self->m_peekPosPos.y = Navigation(self)->m_posPos.y;
    const Vec4* spot = (const Vec4*)&self->m_peekPosPos;
    if (CPedActPeek_IsPositionTaken_0047A620(self, spot) || CNavTactics_IsStopped_0049D4D0(Navigation(self)) ||
        Navigation(self)->avoidanceState == 3 ||
        IsBodyStateBetween(self->m_pPed, BT_WALL_TRANSITION, BT_WALL_FIRE)) {
        CPedActPeek_EnterState5_00475AC0(self, 1);
        return;
    }

    CNavTactics_MoveToPosition_004A0020(Navigation(self), &self->m_peekPosPos);
    if (AT(int32_t, Navigation(self), 0x258) != 0) {
        CPedActPeek_EnterState5_00475AC0(self, 1);
        return;
    }
    if (!Navigation_HasArrived(Navigation(self))) {
        return;
    }

    if (AT(int32_t, Navigation(self), 0x448) != 0) {
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, OwnPosition(Navigation(self)), spot);
        ColResult_t hit;
        ColResult_t_Constructor_004DEB10(&hit);
        float distance = NO_HIT_DISTANCE;
        if (ColLine_t_FindClosestHit_004D6410(&line, 0x210, &hit, &distance)) {
            Vec4 threat = *Position(self->m_pPed->target);
            threat.y += 1.7f;
            if (!CPedActPeek_CanPeekFrom_00429B23(self, &threat, (const Vec4*)&hit.point,
                                                  (const Vec4*)&hit.normal)) {
                CPedActPeek_EnterState5_00475AC0(self, 1);
                return;
            }
        }
    }
    if (!(Perception(self)->bodyFlags & BODY_FLAG_8000000)) {
        CPedActPeek_EnterState1_004758F0(self, 2.0f);
    }
}

// Presses the action that takes the wall until the body is at it.
static void Peek_UpdateTakeWall(CPedActPeek* self)
{
    Motion(self)->m_speed = SPEED_RUN;
    Motion(self)->m_crouch = 0;
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
    AT(int32_t, self, 0xDC) = 0;

    CAutoPed* ped = self->m_pPed;
    if (IsBodyStateBetween(ped, BT_WALL_32, BT_WALL_FIRE)) {
        CAutoPed_ClearAction4C8_0051D830(ped);
        CPedActPeek_EnterState2_00475970(self, 3.0f);
        return;
    }
    if (GameTimeSeconds() > self->m_state1End) {
        CPedActPeek_EnterState5_00475AC0(self, 1);
        return;
    }
    if (((CPedBodyAnim_t*)ped->m_pBodyAnim)->currentState != BT_WALL_TRANSITION) {
        CAutoPed_SetAction4C8_00434D06(ped);
    }
}

static void Peek_StopAndLeanOut(CPedActPeek* self, float duration)
{
    SetMoveMode(self->m_pPed, 0);
    SetMove(self->m_pPed, 0.0f, 0.0f);
    CPedActPeek_EnterState3_00479B10(self, duration);
}

// Moves along the wall to the edge on the wanted side, or until the line of fire is clear, and leans out.
static void Peek_UpdateChooseSide(CPedActPeek* self)
{
    if (GameTimeSeconds() > self->m_state2End) {
        CPedActPeek_EnterState5_00475AC0(self, 1);
        return;
    }
    if (PeeksOverTop(self)) {
        CPedActPeek_EnterState3_00479B10(self, 3.0f);
        return;
    }

    float move = 0.0f;
    if (StopsWhenLineIsClear(self) == 1.0f) {
        if (Sub_00496AF0(Combat(self))) {
            // The original tests the flags again when one is set, but always ends up here.
            if (!(self->m_pPed->pedFlags & (PED_WALL_LEFT | PED_WALL_RIGHT))) {
                Peek_SetWallFlags(self);
            }
            Peek_StopAndLeanOut(self, 2.0f);
            return;
        }
        bool left = self->m_leanSide == -1.0f;
        if (self->m_pPed->pedFlags & (left ? PED_WALL_LEFT : PED_WALL_RIGHT)) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
        } else {
            move = left ? -1.0f : 1.0f;
        }
    } else if (self->m_leanSide == -1.0f) {
        if (self->m_pPed->pedFlags & PED_WALL_LEFT) {
            Peek_StopAndLeanOut(self, 1.5f);
            return;
        }
        move = -1.0f;
    } else {
        if (self->m_pPed->pedFlags & PED_WALL_RIGHT) {
            Peek_StopAndLeanOut(self, 1.7f);
            return;
        }
        move = 1.0f;
    }
    SetMoveMode(self->m_pPed, 1);
    SetMove(self->m_pPed, move, 0.0f);
}

// The entity a query result is about, null for the world.
static CEntity* HitEntity(const ColResult_t* result)
{
    return result->hitKind == HIT_ENTITY ? result->entity : nullptr;
}

// Whether what was hit where the head would come out is in the way for good: two kinds of entity, or
// another ped at the wall. As in the original, a hit on the world would crash.
static bool BlocksPeek(const ColResult_t* result)
{
    if ((HitEntity(result)->classFlags & 0x60001) == 0x60001 ||
        (HitEntity(result)->classFlags & 0x200001) == 0x200001) {
        return true;
    }
    return (HitEntity(result)->classFlags & 7) == 7 &&
           CPedBodyAnim_t_IsInWallState_00402B00((CPedBodyAnim_t*)((CPed*)HitEntity(result))->m_pBodyAnim);
}

// Whether something is on the line; the ped itself does not count.
static bool Peek_IsLineBlocked(CPedActPeek* self, ColLine_t* line)
{
    MarkIgnoreEntity_004D1040(self->m_pPed);
    return ColLine_t_HitAll_00434A8C(line, 0x210, 1, 0, 0, 0) != 0;
}

// Leaned out for a while: checks the line to the target from the place where the head comes out, tries
// the other side if it is blocked, and goes on to aiming when there is room.
static void Peek_UpdateLeanOut(CPedActPeek* self)
{
    Peek_SetWallFlags(self);
    CPedActPeek_ComputePeekEye_00477230(self);

    if (HasGun(self)) {
        if (CCombat_t_IsClipNearlyEmpty_00494CB0(Combat(self)) ||
            CGunPerception_GetAmmo_004A6370(&Perception(self)->gun) <= 3) {
            Combat(self)->needsReload = 1;
        }
    } else {
        bool right = self->m_leanSide == 1.0f;
        SetMove(self->m_pPed, right ? 0.0f : 1.0f, right ? 1.0f : 0.0f);
    }

    const CPedBodyAnim_t* body = (const CPedBodyAnim_t*)self->m_pPed->m_pBodyAnim;
    if ((body->currentState == BT_WALL_32 || body->currentState == BT_WALL_33) && body->m_blendDone != 0 &&
        (!(Perception(self)->bodyFlags & BODY_FLAG_10) || GameTimeSeconds() > self->m_state3End)) {
        AT(float, Combat(self), 0x38) = 0.0f;
        if (!Sub_00496AF0(Combat(self)) || GameTimeSeconds() < self->m_pPed->lastHitTime + (double)0.3f) {
            if (PeeksOverTop(self)) {
                CPedActPeek_EnterState5_00475AC0(self, 1);
                return;
            }
            // Try the other edge.
            uint32_t flags = self->m_pPed->pedFlags;
            if ((flags & PED_WALL_RIGHT) && (flags & PED_WALL_LEFT)) {
                CPedActPeek_EnterState5_00475AC0(self, 0);
                return;
            }
            StopsWhenLineIsClear(self) = 1.0f;
            self->m_leanSide = (flags & PED_WALL_LEFT) ? 1.0f : -1.0f;
            CPedActPeek_EnterState2_00475970(self, 3.0f);
            return;
        }
    }

    if (!(GameTimeSeconds() > self->m_state3End) || (Perception(self)->bodyFlags & BODY_FLAG_8000000)) {
        return;
    }

    if (IsBodyStateBetween(self->m_pPed, BT_WALL_PEEK, BT_WALL_FIRE)) {
        if (HasGun(self)) {
            SetMove(self->m_pPed, 0.0f, 0.0f);
        } else {
            SetMove(self->m_pPed, self->m_leanSide == 1.0f ? -1.0f : 1.0f, 0.0f);
        }
    }
    if (PeeksOverTop(self)) {
        CPedActPeek_EnterState4_004759E0(self, 6.0f, 2.2f);
        return;
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    CAutoPed* target = self->m_pPed->target;
    const Vec4* aim = OwnPosition(NavigationOf(target));
    Vec4 leaningTarget;
    if (IsBodyStateBetween(target, BT_WALL_TRANSITION, BT_WALL_FIRE)) {
        // The target is at a wall too: aim at where it leans out.
        leaningTarget = *aim;
        aim = &leaningTarget;
        Vec4 moved;
        if (CPedBodyAnim_t_IsInWallState_00402B00((CPedBodyAnim_t*)target->m_pBodyAnim) &&
            (((CPedPerception_t*)target->perception)->bodyFlags & BODY_FLAG_10)) {
            leaningTarget.y += 1.0f;
        } else if (target->pedFlags & PED_WALL_LEFT) {
            leaningTarget = *VectorAdd_004308D0(&moved, &leaningTarget, SideAxis(target));
        } else if (target->pedFlags & PED_WALL_RIGHT) {
            leaningTarget = *Vec3Sub_00415CA0(&moved, &leaningTarget, SideAxis(target));
        }
    }

    const Vec4* peekEye = (const Vec4*)&PeekEyeSphere(self)->centre;
    ColLine_t_Set_00414D40(&line, peekEye, aim);
    line.Start.y = (float)((double)1.83f - 1.2f + line.Start.y);
    line.End.y = (float)((double)1.83f - 1.0f + line.End.y);
    ColLine_t_UpdateDirection_00414CD0(&line);
    bool blocked = Peek_IsLineBlocked(self, &line);
    PopIgnoreEntity_004D1030();
    if (blocked) {
        if (self->m_pPed->pedFlags & PED_WALL_RIGHT) {
            CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_LEFT, 1);
            CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_RIGHT, 0);
            self->m_leanSide = -1.0f;
        } else {
            CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_RIGHT, 1);
            CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_LEFT, 0);
            self->m_leanSide = 1.0f;
        }
        CPedActPeek_ComputePeekEye_00477230(self);
        ColLine_t_SetStart_0042DFF0(&line, peekEye);
        line.Start.y = (float)((double)1.83f - 1.2f + line.Start.y);
        ColLine_t_UpdateDirection_00414CD0(&line);
        if (Peek_IsLineBlocked(self, &line)) {
            CPedActPeek_EnterState5_00475AC0(self, 0);
            PopIgnoreEntity_004D1030();
            return;
        }
        PopIgnoreEntity_004D1030();
    }

    MarkIgnoreEntity_004D1040(self->m_pPed);
    if (!ColSphere_t_FindEntityHits_004DE2E0(PeekEyeSphere(self), 0xFFDBFDEF, 0)) {
        CPedActPeek_EnterState4_004759E0(self, 5.5f, 2.2f);
    } else {
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            if (BlocksPeek(g_QueryResults_00705268[i])) {
                CPedActPeek_EnterState5_00475AC0(self, 0);
                break;
            }
        }
    }
    PopIgnoreEntity_004D1030();
}

// The delay before leaning out again has been set (+88, until +84): waits for its end.
static void Peek_UpdateDuck(CPedActPeek* self)
{
    if (!(GameTimeSeconds() > AT(float, self, 0x84))) {
        return;
    }
    if (HasFiredAtNonPed(self->m_pPed)) {
        CPedActPeek_EnterState5_00475AC0(self, 1);
        return;
    }

    MarkIgnoreEntity_004D1040(self->m_pPed);
    if (PeeksOverTop(self)) {
        if (!Peek_IsTargetEyeBlocked(self)) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
            PopIgnoreEntity_004D1030();
            return;
        }
    } else if (ColSphere_t_FindEntityHits_004DE2E0(EyeSphere(self), 0xFFFFFDEF, 0)) {
        PopIgnoreEntity_004D1030();
        return;
    }
    CPedActPeek_EnterState3_00479B10(self, RandomFloatInRange_0057DC70(1.2f, 2.0f));
    AT(int32_t, self, 0x88) = 0;
    PopIgnoreEntity_004D1030();
}

static void Peek_DuckUntil(CPedActPeek* self, float time)
{
    AT(float, self, 0x84) = time;
    AT(int32_t, self, 0x88) = 1;
}

// Aims and fires; ducks for a moment when hit or aimed at, and ends when the time is up and there is
// nothing to fire at.
static void Peek_UpdateAim(CPedActPeek* self)
{
    if (AT(int32_t, self, 0x88) != 0) {
        Peek_UpdateDuck(self);
        return;
    }

    if (self->m_leanSide == -1.0f) {
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_LEFT, 1);
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_RIGHT, 0);
    } else {
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_RIGHT, 1);
        CPed_SetPedFlag_004F95C0(self->m_pPed, PED_WALL_LEFT, 0);
    }

    float now = GameTimeSeconds();
    if (now >= AT(float, self, 0x74)) {
        if (self->m_pPed->lastHitTime + (double)0.2f > now) {
            Peek_DuckUntil(self, (float)((double)RandomFloatInRange_0057DC70(0.2f, 0.6f) + now));
            return;
        }
        if (IsTargetAimingAtPed_0047CD20(self->m_pPed)) {
            float delay = RandomFloatInRange_0057DC70(0.2f, 1.0f);
            Peek_DuckUntil(self, (float)((double)GetGameTimeSeconds_00414DA0() + delay));
            return;
        }
    }

    if (GameTimeSeconds() >= AT(float, self, 0x70)) {
        if (HasFiredAtNonPed(self->m_pPed)) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
            return;
        }
        AT(float, Combat(self), 0x38) = 0.0f;
        if (Sub_00496AF0(Combat(self)) &&
            !CPedBodyAnim_t_IsInWallState_00402B00((CPedBodyAnim_t*)self->m_pPed->target->m_pBodyAnim)) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
            return;
        }
    }

    if (HasGun(self) && IsWallFireFinished(self->m_pPed) && Combat(self)->needsReload != 0) {
        CPedActPeek_EnterState3_00479B10(self, RandomFloatInRange_0057DC70(1.5f, 4.0f));
    }
    if (self->m_state != PEEK_LEAN_OUT) {
        return;
    }

    MarkIgnoreEntity_004D1040(self->m_pPed);
    if (PeeksOverTop(self)) {
        if (!Peek_IsTargetEyeBlocked(self)) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
        }
    } else if (ColSphere_t_FindEntityHits_004DE2E0(EyeSphere(self), 0xFFFFFDEF, 0)) {
        // As in the original, a hit on the world would crash.
        bool pedAtWall = false;
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            const CPed* other = (const CPed*)HitEntity(g_QueryResults_00705268[i]);
            if (IsBodyStateBetween(other, BT_WALL_TRANSITION, BT_WALL_FIRE)) {
                pedAtWall = true;
            }
        }
        if (pedAtWall) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
        } else {
            CPedActPeek_EnterState4_004759E0(self, 0.0f, 0.0f);
        }
    }
    PopIgnoreEntity_004D1030();
}

// Refreshes the target's position, gives up when it is out of view, and runs the current state.
// @fn 0x0047C6E0 void(ecx)
extern "C" void CPedActPeek_Update_0047C6E0(CPedActPeek* self)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x30);
    // An entity (type 1) and type 4 need no refresh; the original tests for them all the same.
    if (self->m_targetType == NAVPOINT_PED) {
        CNavPoint_SetPed_0049D140(target, self->m_targetPtr);
    } else if (self->m_targetType == NAVPOINT_FORMATION) {
        CNavPoint_SetFormationPoint_0049D0D0(target, self->m_targetPtr);
    }

    if (self->m_state != PEEK_FINISHED && self->m_state != PEEK_COOL_DOWN) {
        const Vec4* position = OwnPosition(Navigation(self));
        if (!CPedActPeek_IsTargetInView_004770C0(self, (const Vec4*)&self->m_targetPos, position,
                                                 &AT(Vec4, self, 0x4C))) {
            CPedActPeek_EnterState5_00475AC0(self, 1);
        }
    }
    SetMove(self->m_pPed, 0.0f, 0.0f);

    switch (self->m_state) {
    case PEEK_GO_TO_WALL:
        Peek_UpdateGoToWall(self);
        break;
    case PEEK_TAKE_WALL:
        Peek_UpdateTakeWall(self);
        break;
    case PEEK_CHOOSE_SIDE:
        Peek_UpdateChooseSide(self);
        break;
    case PEEK_LEAN_OUT:
        Peek_UpdateLeanOut(self);
        break;
    case PEEK_AIM:
        Peek_UpdateAim(self);
        break;
    case PEEK_FINISHED:
        CPedActPeek_ReleaseWallState_00476F00(self);
        break;
    }
}
