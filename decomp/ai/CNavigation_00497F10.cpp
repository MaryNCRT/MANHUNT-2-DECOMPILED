// How peds get around: the layout of a squad's formation (CFormationController), the walking
// speed and the distances at which a ped arrives (CPedMotion), and the route to a goal node
// (CNavigation).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CMotion.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum { MAX_FORMATION_SLOTS = 8 };

// CNavPoint::type: what the reference points at.
enum {
    NAVPOINT_PED = 0,
    NAVPOINT_NODE = 2,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};

// How much room SetArriveDistances and SetFollowDistance leave.
enum { SLACK_WIDE = 0, SLACK_MEDIUM = 1, SLACK_TIGHT = 2 };

// One place in the formation. The shared CFormationPoint has the names at 18-2C shifted by 0xC
// and the slot link at 34 as a pointer, so the layout used here is spelled out.
struct FormationSlot {
    void** vtable;
    uint8_t unk_4[0x20];
    uint32_t row;
    uint32_t column;
    float rearOffset;
    float lateralOffset;
    int32_t linkedSlot;  // the slot this one follows, -1 when unused
    int32_t depth;       // number of links to the leader
    float distanceSquared;
    void* ped;
    int32_t occupied;
};
MH2_OFFSET(FormationSlot, row, 0x24);
MH2_SIZE(FormationSlot, 0x48);

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern PtrList_t g_OccupiedNavNodes_006EAF1C;

extern uint8_t vt_CMotion_0065934C[];
extern uint8_t vt_CNavLine_0065935C[];
extern uint8_t vt_CPedMotion_00659374[];
extern uint8_t vt_CNavigation_006593C8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CGraphPath_0063BC8C[];

void Mem_Free_00580EF0(void* memory);
void String_t_Dtor_005FDB40(void* self);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);

float CPed_GetMoveSpeedFromAnim_004FEAB0(void* self);
void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
void CFormationController_Destructor_CFormationController_00497E00(CFormationController* self);

void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
word_t CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
word_t CNavPoint_SetPed_0049D140(CNavPoint* self, void* ped);
void CNavLine_Update_0049D340(CNavLine* self);
void CNavLine_UpdateBlocked_0049CFC0(CNavLine* self);
int32_t CNavLine_IsWithin_0049CF80(CNavLine* self, float radius);

int32_t GraphNode_t_IsDirectionBlocked_0041A900(void* self, const void* direction);
int32_t CNavNodeFinder_t_UpdateNearestNode_004A0C80(CNavNodeFinder_t* self, const CNavPoint* point, bool anyLink);
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* list, void* node);  // true if the list holds node
void CNavigation_ComputePathLength_0049B3F0(CNavigation* self);
void CNavigation_UpdateMoveTarget_0049C380(CNavigation* self);
void CNavigation_UpdateArrived_0049CAF0(CNavigation* self);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x004FEAB0 st0(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x00497E00 void(ecx)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049D120 eax(ecx,s0)
// @abi 0x0049D140 eax(ecx,s0)
// @abi 0x0049D340 void(ecx)
// @abi 0x0049CFC0 void(ecx)
// @abi 0x0049CF80 eax(ecx,s0)
// @abi 0x0041A900 eax(ecx,s0)
// @abi 0x004A0C80 eax(ecx,s0,s1:b)
// @abi 0x00476DB0 eax(ecx,s0)
// @abi 0x0049B3F0 void(ecx)
// @abi 0x0049C380 void(ecx)
// @abi 0x0049CAF0 void(ecx)

static inline FormationSlot* Slots(CFormationController* self) { return &AT(FormationSlot, self, 0x15C); }

static inline float GameTimeSeconds() { return (float)(g_GameTimeMs_006ECE6C / 1000.0); }

static inline CNavigation* PedNavigation(CPedMotion* self)
{
    return (CNavigation*)((CAutoPed*)self->ped)->navigation;
}

// The points and lines embedded in CNavigation.
static inline CNavNodeFinder_t* NodeFinder(CNavigation* self) { return &AT(CNavNodeFinder_t, self, 0x4); }
static inline CNavPoint* GoalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0xCC); }        // node to walk to
static inline CNavPoint* TargetPoint(CNavigation* self) { return &AT(CNavPoint, self, 0xE8); }      // whom or what we are after
static inline CNavPoint* FinalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0x104); }      // where the walk ends
static inline CNavPoint* MovePoint(CNavigation* self) { return &AT(CNavPoint, self, 0x120); }       // the next point on the way
static inline CNavPoint* PathGoalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0x13C); }   // goal of the current path
static inline CMobileNavPoint* CurrentPoint(CNavigation* self) { return &AT(CMobileNavPoint, self, 0x1B0); }
static inline CNavLine* MoveLine(CNavigation* self) { return &AT(CNavLine, self, 0x1DC); }
static inline CNavLine* FinalLine(CNavigation* self) { return &AT(CNavLine, self, 0x21C); }
static inline CNavLine* TargetLine(CNavigation* self) { return &AT(CNavLine, self, 0x25C); }
static inline PtrList_t* PathNodes(CNavigation* self) { return &AT(PtrList_t, self, 0x2B0); }

// Virtual functions of CNavigation, by vtable offset.
static inline void CalculatePath(CNavigation* self) { CallThis<void>(VFUNC(self, 0x4), self); }
static inline void StopMoving(CNavigation* self, int32_t a) { CallThis<void>(VFUNC(self, 0x10), self, a); }
static inline int32_t HasArrived(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x18), self); }
static inline int32_t GetNodeFlags(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x30), self); }

// Clears the vector at 29C.
static inline void ClearVector29C(CNavigation* self)
{
    AT(float, self, 0x2A8) = 0.0f;
    AT(float, self, 0x2A4) = 0.0f;
    AT(float, self, 0x2A0) = 0.0f;
    AT(float, self, 0x29C) = 0.0f;
}

static inline void CopyPoint(CNavPoint* to, const CNavPoint* from)
{
    to->m_pos.x = from->m_pos.x;
    to->m_pos.y = from->m_pos.y;
    to->m_pos.z = from->m_pos.z;
    to->type = from->type;
    to->reference = from->reference;
}

// ---- CFormationController ----

// Counts for every slot how many links lead to the leader's slot, and keeps the largest count.
// @fn 0x00497F10 void(ecx,s0,s1)
extern "C" void CFormationController_ComputeSlotDepths_00497F10(CFormationController* self, uint32_t leaderSlot,
                                                                uint32_t /*numPeds*/)
{
    FormationSlot* slots = Slots(self);
    self->maxDepth = 0;
    for (uint32_t i = 0; i < MAX_FORMATION_SLOTS; i++) {
        if (slots[i].linkedSlot == -1) {
            slots[i].depth = -1;
            continue;
        }
        uint32_t depth = 0;
        for (uint32_t slot = i; slot != leaderSlot; slot = (uint32_t)slots[slot].linkedSlot) {
            depth++;
        }
        slots[i].depth = (int32_t)depth;
        if (depth > self->maxDepth) {
            self->maxDepth = depth;
        }
    }
}

// Fills the slots after the first row. Each ped follows the one in front of it at 3 metres; a
// last row that is not full is centred.
// @fn 0x00498040 void(ecx,s0,s1,s2)
extern "C" void CFormationController_SetupRearRows_00498040(CFormationController* self, uint32_t numLeft,
                                                            uint32_t numRight, float /*spacing*/)
{
    uint32_t slot = numLeft + numRight + 1;
    for (uint32_t row = 1; row < self->numRows; row++) {
        if (slot == MAX_FORMATION_SLOTS) {
            return;
        }
        uint32_t firstColumn = 0;
        if (MAX_FORMATION_SLOTS - slot < self->numColumns) {
            firstColumn = (uint32_t)((int32_t)(slot + self->numColumns - MAX_FORMATION_SLOTS) / 2);
        }
        for (uint32_t column = firstColumn; column < self->numColumns; column++) {
            if (slot == MAX_FORMATION_SLOTS) {
                break;
            }
            FormationSlot* point = &Slots(self)[slot];
            point->column = column;
            point->rearOffset = -3.0f;
            point->row = row;
            point->lateralOffset = 0.0f;
            point->linkedSlot = (int32_t)(firstColumn - self->numColumns + slot);
            point->occupied = 0;
            point->ped = nullptr;
            slot++;
        }
    }
}

// If there is still room for last time's split to the left and right of the leader, and there
// are no rows, uses it again. Returns whether it did.
// @fn 0x004980F0 eax(ecx,s0,s1)
extern "C" int32_t CFormationController_KeepPreviousSpread_004980F0(CFormationController* self, uint32_t* numLeft,
                                                                    uint32_t* numRight)
{
    if (*numLeft < self->numLeft || *numRight < self->numRight || self->numRows != 0) {
        return 0;
    }
    *numLeft = self->numLeft;
    *numRight = self->numRight;
    self->numColumns = *numLeft + *numRight + 1;
    return 1;
}

// Changes the leader. When the new one already had a slot, the split moves one place to its side.
// @fn 0x007CF890 void(ecx,s0,s1)
extern "C" void CFormationController_SetLeaderPed_007CF890(CFormationController* self, void* ped, uint32_t /*numPeds*/)
{
    if (ped == self->leaderPed) {
        return;
    }
    if (self->leaderPed) {
        uint32_t numLeft = self->numLeft;
        uint32_t slot = 0;
        while (slot < MAX_FORMATION_SLOTS && Slots(self)[slot].ped != ped) {
            slot++;
        }
        if (slot < MAX_FORMATION_SLOTS) {
            if (slot > numLeft) {
                self->numLeft = numLeft + 1;
                if (self->numRight > 0) {
                    self->numRight--;
                }
            } else if (slot < numLeft) {
                if (numLeft > 0) {
                    self->numLeft = numLeft - 1;
                }
                self->numRight++;
            }
        }
    }
    self->leaderPed = ped;
}

// @fn 0x004985C0 eax(ecx,s0:b)
extern "C" CFormationController* CFormationController_ScalarDeletingDestructor_004985C0(CFormationController* self,
                                                                                       uint8_t flags)
{
    CFormationController_Destructor_CFormationController_00497E00(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00499A90 eax(ecx,s0:b)
extern "C" CNavLine* CNavLine_ScalarDeletingDestructor_00499A90(CNavLine* self, uint8_t flags)
{
    self->vtable = (void**)vt_CNavLine_0065935C;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- CPedMotion ----

// Asks for a speed; the ped's own maximum limits what it gets.
static inline void SetSpeed(CPedMotion* self, float speed)
{
    self->wantedSpeed = speed;
    self->m_speed_34 = speed <= self->m_speed ? speed : self->m_speed;
}

// @fn 0x00499C30 void(ecx)
extern "C" void CPedMotion_SetSpeedRun_00499C30(CPedMotion* self)
{
    SetSpeed(self, 0.75f);
}

// @fn 0x00499C50 void(ecx)
extern "C" void CPedMotion_SetSpeedWalk_00499C50(CPedMotion* self)
{
    SetSpeed(self, 0.5f);
}

// How much of its turning a ped keeps at its current speed step: next to nothing when walking,
// all of it when running.
// @fn 0x00499C80 st0(ecx)
extern "C" float CPedMotion_GetTurnScale_00499C80(CPedMotion* self)
{
    float speed = self->m_speed_34;
    if (speed == 0.0f) {
        return 0.0f;
    }
    if (speed == 0.25f || speed == 0.5f) {
        return 0.01f;
    }
    if (speed == 0.75f || speed == 1.0f) {
        return 1.0f;
    }
    return 0.0f;
}

// Hands the arrive and depart radius on to the ped's navigation.
static inline void CopyRadiiToNavigation(CPedMotion* self, float arriveRadius)
{
    PedNavigation(self)->arriveRadius = arriveRadius;
    PedNavigation(self)->departRadius = self->departRadius;
}

// The usual distances, or a set of shorter ones.
// @fn 0x004269DC void(ecx,s0)
extern "C" void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter)
{
    if (!shorter) {
        self->arriveRadius = 2.0f;
        self->runDistance = 3.5f;
        AT(float, self, 0x4C) = 6.0f;
        self->departRadius = 4.0f;
        AT(float, self, 0x54) = 6.0f;
        CopyRadiiToNavigation(self, 2.0f);
    } else {
        self->arriveRadius = 1.5f;
        self->runDistance = 1.8f;
        AT(float, self, 0x4C) = 2.5f;
        self->departRadius = 2.2f;
        AT(float, self, 0x54) = 3.0f;
        CopyRadiiToNavigation(self, 1.5f);
    }
}

// @fn 0x00499D60 void(ecx,s0)
extern "C" void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius)
{
    self->arriveRadius = radius;
    self->departRadius = (float)((double)radius + (double)0.3f);
    CopyRadiiToNavigation(self, radius);
}

// Sets the arrive radius and, by the slack, the distances from which the ped speeds up.
// @fn 0x00499DA0 void(ecx,s0,s1)
extern "C" void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t slack)
{
    double runSlack;
    double farSlack;
    switch (slack) {
    case SLACK_WIDE:
        runSlack = 2.0;
        farSlack = 4.0;
        break;
    case SLACK_MEDIUM:
        runSlack = 1.0;
        farSlack = 2.0;
        break;
    case SLACK_TIGHT:
        runSlack = (double)0.2f;
        farSlack = 0.5;
        break;
    default:
        return;
    }
    CPedMotion_SetArriveRadius_00499D60(self, radius);
    float runDistance = (float)(radius + runSlack);
    self->runDistance = runDistance;
    AT(float, self, 0x54) = (float)(runDistance + 1.0);
    AT(float, self, 0x4C) = (float)(radius + farSlack);
}

// Sets how far away the ped keeps when following, at least 5 metres.
// @fn 0x00499E60 void(ecx,s0,s1)
extern "C" void CPedMotion_SetFollowDistance_00499E60(CPedMotion* self, float distance, int32_t slack)
{
    if (distance < 5.0f) {
        distance = 5.0f;
    }
    switch (slack) {
    case SLACK_WIDE:
        self->followDistance = distance;
        AT(float, self, 0x60) = (float)(distance - 4.0);
        AT(float, self, 0x64) = 2.0f;
        break;
    case SLACK_MEDIUM:
        self->followDistance = distance;
        AT(float, self, 0x60) = (float)(distance - 3.0);
        AT(float, self, 0x64) = 1.0f;
        break;
    case SLACK_TIGHT:
        self->followDistance = distance;
        AT(float, self, 0x60) = (float)(distance - 1.0);
        AT(float, self, 0x64) = 0.0f;
        break;
    }
}

// @fn 0x00499F20 eax(ecx,s0)
extern "C" CPedMotion* CPedMotion_CPedMotion_00499F20(CPedMotion* self, void* ped)
{
    for (uint32_t offset = 0x4; offset <= 0x20; offset += 4) {
        AT(float, self, offset) = 0.0f;
    }
    self->vtable = (void**)vt_CPedMotion_00659374;
    AT(float, self, 0x24) = 1.0f;
    self->m_crouch = 0;
    AT(int32_t, self, 0x40) = 2;
    self->m_speed = 0.75f;
    self->ped = ped;
    self->speedOverride = -1.0f;
    self->arriveRadius = 1.1f;
    self->runDistance = 1.5f;
    AT(float, self, 0x4C) = 3.0f;
    self->departRadius = 2.0f;
    AT(float, self, 0x54) = 2.5f;
    self->followDistance = 25.0f;
    AT(float, self, 0x60) = 20.0f;
    AT(float, self, 0x64) = 2.5f;
    for (uint32_t offset = 0x70; offset <= 0x8C; offset += 4) {
        AT(float, self, offset) = 0.0f;
    }
    self->turnOnSpot = 0;
    self->wantedSpeed = 0.0f;
    AT(int32_t, self, 0xA0) = 0;
    self->m_speed_34 = 0.0f;
    AT(int32_t, self, 0xA4) = 0;
    self->turnAngle = 0.0f;
    self->stopped = 0;
    AT(float, self, 0x94) = 0.0f;
    AT(float, self, 0x24) = CPed_GetMoveSpeedFromAnim_004FEAB0(ped);
    return self;
}

// @fn 0x0049A010 eax(ecx,s0:b)
extern "C" CMotion* CMotion_ScalarDeletingDestructor_0049A010(CMotion* self, uint8_t flags)
{
    self->vtable = (void**)vt_CMotion_0065934C;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0049A770 void(ecx)
extern "C" void CPedMotion_ScaleVelocity_0049A770(CPedMotion* self)
{
    float scale = CPedMotion_GetTurnScale_00499C80(self);
    AT(float, self, 0x70) = scale * AT(float, self, 0x70);
    AT(float, self, 0x74) = scale * AT(float, self, 0x74);
}

// Follows at 30 metres when the navigation is after a ped, otherwise at 28.
// @fn 0x0049A7B0 void(ecx,s0)
extern "C" void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t slack)
{
    float distance = TargetPoint(PedNavigation(self))->type == NAVPOINT_PED ? 30.0f : 28.0f;
    CPedMotion_SetFollowDistance_00499E60(self, distance, slack);
}

// ---- CNavigation ----

// When the target is a ped: takes over its position, and its node as the goal.
// @fn 0x0049AAD0 void(ecx)
extern "C" void CNavigation_RefreshPedTarget_0049AAD0(CNavigation* self)
{
    CNavPoint* target = TargetPoint(self);
    if (target->type != NAVPOINT_PED) {
        return;
    }
    if (target->reference == FinalPoint(self)->reference) {
        CNavPoint_SetPed_0049D140(FinalPoint(self), target->reference);
    }
    CNavPoint_SetPed_0049D140(target, target->reference);

    void* goalNode = self->m_pDestTarget;
    if (CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)target->reference) != goalNode) {
        CNavPoint_SetNode_0049D120(GoalPoint(self), CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)target->reference));
    }
}

// @fn 0x0049AB40 eax(ecx)
extern "C" int32_t CNavigation_IsOutsideArriveRadius_0049AB40(CNavigation* self)
{
    return CNavLine_IsWithin_0049CF80(FinalLine(self), self->arriveRadius) == 0;
}

// Whether the ped has to keep to its path (?): always, unless 2F8 and 2FC are both set, the wait
// set by DelayRepath is over and neither 2DC nor 2E0 is set.
// @fn 0x0049AB60 eax(ecx)
extern "C" int32_t CNavigation_MustFollowPath_0049AB60(CNavigation* self)
{
    if (AT(int32_t, self, 0x2FC) == 0 || AT(int32_t, self, 0x2F8) == 0) {
        return 1;
    }
    if (GameTimeSeconds() < self->repathTime) {
        return 1;
    }
    return AT(int32_t, self, 0x2DC) != 0 || AT(int32_t, self, 0x2E0) != 0;
}

// @fn 0x0049ABC0 eax(ecx)
extern "C" int32_t CNavigation_IsAtNode_0049ABC0(CNavigation* self)
{
    return CNavLine_IsWithin_0049CF80(MoveLine(self), AT(float, self, 0x2E8)) != 0;
}

// Looks for the current node again when the ped is walking to the node it is said to be at
// already and the physics flag at 84 is set (?).
// @fn 0x0049ABE0 void(ecx)
extern "C" void CNavigation_UpdateCurrentNode_0049ABE0(CNavigation* self)
{
    if (MovePoint(self)->type != NAVPOINT_NODE || MovePoint(self)->reference != self->m_pCurrentNode) {
        return;
    }
    CEntity* ped = (CEntity*)self->m_posPtr;
    if (AT(int32_t, ped->physics, 0x84) == 0) {
        return;
    }
    self->m_pCurrentNode = nullptr;
    bool anyLink = GetNodeFlags(self) != 0;
    CNavNodeFinder_t_UpdateNearestNode_004A0C80(NodeFinder(self), CurrentPoint(self), anyLink);
}

// @fn 0x0049AC40 void(ecx)
extern "C" void CNavigation_CalculatePath_0049AC40(CNavigation* self)
{
    CalculatePath(self);
}

// Tests now and then (every second, or half second for some peds) whether something is in the
// way of the next point. Returns 1 when the way is clear.
// @fn 0x0049AC50 eax(ecx)
extern "C" int32_t CNavigation_CheckPathBlocked_0049AC50(CNavigation* self)
{
    CNavLine* line = MoveLine(self);
    float now = GameTimeSeconds();
    if (now > self->blockedCheckTime) {
        if (line->length < 0.4f) {
            line->blocked = 0;
            line->blockedByPed = 0;
        } else {
            CNavLine_UpdateBlocked_0049CFC0(line);
            // The ped is a member of CNavTactics, the only class built on this one.
            CEntity* ped = (CEntity*)((CNavTactics*)self)->ped;
            double interval = (AT(uint8_t, ped, 0x74) & 0x11) ? 0.5 : 1.0;
            self->blockedCheckTime = (float)(now + interval);
        }
    }
    return line->blocked == 0 && line->blockedByPed == 0;
}

// Sends the ped to one point. If that is no node, the goal is the node the ped is at.
// @fn 0x0049AE30 void(ecx,s0)
extern "C" void CNavigation_SetDestinationPoint_0049AE30(CNavigation* self, const CNavPoint* point)
{
    if (point->type == NAVPOINT_NODE) {
        CopyPoint(GoalPoint(self), point);
    } else {
        CNavPoint_SetNode_0049D120(GoalPoint(self), self->m_pCurrentNode);
    }
    CopyPoint(TargetPoint(self), point);
    CopyPoint(FinalPoint(self), point);
    CNavLine_Update_0049D340(FinalLine(self));
}

// @fn 0x0049AEF0 void(ecx,s0)
extern "C" void CNavigation_DelayRepath_0049AEF0(CNavigation* self, float seconds)
{
    self->repathTime = GameTimeSeconds() + seconds;
}

// Tells the navigation where the ped is now.
// @fn 0x0049AF60 void(ecx,s0)
extern "C" void CNavigation_SetPosition_0049AF60(CNavigation* self, const CMobileNavPoint* position)
{
    CMobileNavPoint* current = CurrentPoint(self);
    CopyPoint(current, position);
    current->velocity.x = position->velocity.x;
    current->velocity.y = position->velocity.y;
    current->velocity.z = position->velocity.z;
    AT(float, current, 0x28) = AT(const float, position, 0x28);

    CNavLine_Update_0049D340(MoveLine(self));
    CNavLine_Update_0049D340(TargetLine(self));
    CNavLine_Update_0049D340(FinalLine(self));
    CNavigation_CheckPathBlocked_0049AC50(self);
    bool anyLink = GetNodeFlags(self) != 0;
    CNavNodeFinder_t_UpdateNearestNode_004A0C80(NodeFinder(self), current, anyLink);
}

// Whether a point lies behind the ped, seen in the direction it is walking.
// @fn 0x0049B000 eax(ecx,s0)
extern "C" int32_t CNavigation_IsPointBehind_0049B000(CNavigation* self, const CNavPoint* point)
{
    Vec4 toPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPoint, point ? &point->m_pos : nullptr, &self->m_posPos);
    // As in the original, a ped that has nowhere to go passes a null direction.
    const Vec3* moveDirection = self->m_moveDist > 0.0f ? &self->m_moveDir : nullptr;
    return Vec3_Dot_0060D8E0(moveDirection, (const Vec3*)&toPoint) < 0.0f;
}

// Moves the end of the walk to another node, unless the goal node has no open link that way.
// @fn 0x0049B180 void(ecx,s0)
extern "C" void CNavigation_UpdateGoal_0049B180(CNavigation* self, const CNavPoint* point)
{
    if (self->m_pDestTarget == point->reference) {
        return;
    }
    Vec4 toPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPoint, &point->m_pos, &GoalPoint(self)->m_pos);
    if (GraphNode_t_IsDirectionBlocked_0041A900(self->m_pDestTarget, &toPoint)) {
        return;
    }
    ClearVector29C(self);
    CNavPoint_operatorAssign_0049CF00(FinalPoint(self), point);
    CNavLine_Update_0049D340(FinalLine(self));
    if (HasArrived(self)) {
        CNavPoint_operatorAssign_0049CF00(MovePoint(self), point);
        CNavLine_Update_0049D340(MoveLine(self));
    }
}

// The first node of the path; without a path the goal node, or else the current one.
// @fn 0x0049B250 eax(ecx)
extern "C" void* CNavigation_GetNextNode_0049B250(CNavigation* self)
{
    if (self->pathCount != 0) {
        PtrListNode_t* head = (PtrListNode_t*)self->pathHead;
        return head ? head->data : nullptr;
    }
    if (self->m_destType != NAVPOINT_NONE && self->m_pDestTarget) {
        return self->m_pDestTarget;
    }
    return self->m_pCurrentNode;
}

// @fn 0x004031F6 eax(ecx)
extern "C" void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self)
{
    PtrListNode_t* head = (PtrListNode_t*)self->pathHead;
    return head ? head->data : nullptr;
}

// @fn 0x0049B290 eax(ecx)
extern "C" void* CNavigation_GetSecondPathNode_0049B290(CNavigation* self)
{
    PtrListNode_t* head = (PtrListNode_t*)self->pathHead;
    if (head && head->next) {
        return head->next->data;
    }
    return nullptr;
}

// Takes the node this ped occupies off the list of occupied nodes.
// @fn 0x00427FDC void(ecx)
extern "C" void CNavigation_ReleaseNode_00427FDC(CNavigation* self)
{
    PtrList_t_RemoveData_005F4450(&g_OccupiedNavNodes_006EAF1C, self->occupiedNode);
}

// Whether the way that is left is less than 1.3 times the distance.
static inline bool IsPathShorterThan(CNavigation* self, float distance)
{
    return (double)distance * (double)0.3f + distance > self->pathLength;
}

// Within the distance both in a straight line and along the path. The path does not count when
// the walk ends at a place in a formation.
// @fn 0x0049C200 eax(ecx,s0)
extern "C" int32_t CNavigation_IsWithinDistanceOfTarget_0049C200(CNavigation* self, float distance)
{
    CNavLine_Update_0049D340(FinalLine(self));
    if (!IsPathShorterThan(self, distance) && FinalPoint(self)->type != NAVPOINT_FORMATION) {
        return 0;
    }
    return CNavLine_IsWithin_0049CF80(FinalLine(self), distance) != 0;
}

// @fn 0x0049C260 eax(ecx)
extern "C" int32_t CNavigation_HasArrived_0049C260(CNavigation* self)
{
    CNavLine_Update_0049D340(FinalLine(self));
    if (!IsPathShorterThan(self, self->arriveRadius)) {
        return 0;
    }
    return CNavLine_IsWithin_0049CF80(FinalLine(self), self->arriveRadius) != 0;
}

// @fn 0x007CFA90 void(ecx)
extern "C" void CNavigation_Destructor_CNavigation_007CFA90(CNavigation* self)
{
    self->vtable = (void**)vt_CNavigation_006593C8;
    CNavigation_ReleaseNode_00427FDC(self);

    CGraphPath* path = &AT(CGraphPath, self, 0x2AC);
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40(&path->Name);
    PtrList_t_Clear_00605A80(PathNodes(self));

    TargetLine(self)->vtable = (void**)vt_CNavLine_0065935C;
    FinalLine(self)->vtable = (void**)vt_CNavLine_0065935C;
    MoveLine(self)->vtable = (void**)vt_CNavLine_0065935C;

    static const uint32_t pointOffsets[] = {0x1B0, 0x194, 0x174, 0x158, 0x13C, 0x120, 0x104, 0xE8, 0xCC, 0x14};
    for (uint32_t offset : pointOffsets) {
        AT(CNavPoint, self, offset).vtable = (void**)vt_CNavPoint_0063E214;
    }
}

// @fn 0x0049C360 eax(ecx,s0:b)
extern "C" CNavigation* CNavigation_ScalarDeletingDestructor_0049C360(CNavigation* self, uint8_t flags)
{
    CNavigation_Destructor_CNavigation_007CFA90(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Puts the node the ped is at on the list of occupied nodes, in place of the one it had.
// @fn 0x0049CA90 void(ecx)
extern "C" void CNavigation_OccupyNode_0049CA90(CNavigation* self)
{
    if (!self->m_pCurrentNode) {
        if (self->occupiedNode) {
            CNavigation_ReleaseNode_00427FDC(self);
        }
        return;
    }
    if (self->occupiedNode != self->m_pCurrentNode) {
        if (self->occupiedNode) {
            CNavigation_ReleaseNode_00427FDC(self);
        }
        self->occupiedNode = self->m_pCurrentNode;
    }
    void* node = self->occupiedNode;
    if (!CNavigation_IsNodeInPath_00476DB0(&g_OccupiedNavNodes_006EAF1C, node)) {
        PtrList_t_PushFront_00556F10(&g_OccupiedNavNodes_006EAF1C, node);
    }
}

// Whether there is a path and it leads to the goal.
static inline bool HasPathToGoal(CNavigation* self)
{
    return PathGoalPoint(self)->reference == self->m_pDestTarget && PathGoalPoint(self)->type != NAVPOINT_NONE;
}

// On the way: follows a moving target, and makes a new path when the goal is another one.
// @fn 0x0049CBD0 void(ecx)
extern "C" void CNavigation_UpdateMoving_0049CBD0(CNavigation* self)
{
    ClearVector29C(self);
    CNavigation_RefreshPedTarget_0049AAD0(self);
    if (self->m_destType != NAVPOINT_NONE && !HasPathToGoal(self)) {
        CalculatePath(self);
    }
    CNavigation_UpdateMoveTarget_0049C380(self);
}

// @fn 0x0049CE30 void(ecx)
extern "C" void CNavigation_Update_0049CE30(CNavigation* self)
{
    if (self->m_isStuck && (self->m_destType == NAVPOINT_NONE || HasPathToGoal(self))) {
        StopMoving(self, 0);
        CNavigation_ComputePathLength_0049B3F0(self);
        return;
    }
    if (HasArrived(self)) {
        CNavigation_UpdateArrived_0049CAF0(self);
    } else {
        CNavigation_UpdateMoving_0049CBD0(self);
    }
    CNavLine_Update_0049D340(MoveLine(self));
    CNavLine_Update_0049D340(TargetLine(self));
    CNavLine_Update_0049D340(FinalLine(self));
    CNavigation_ComputePathLength_0049B3F0(self);
}
