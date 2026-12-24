// How a ped follows its route: short cuts past the path when the line is clear, arriving and
// stopping (CNavigation), keeping the lines between points up to date (CNavLine), and the
// searches and moves of the tactics layer on top (CNavTactics).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

// CNavPoint::type: what the reference points at.
enum {
    NAVPOINT_PED = 0,
    NAVPOINT_ENTITY = 1,
    NAVPOINT_POSITION = 3,
    NAVPOINT_4 = 4,
    NAVPOINT_FORMATION = 5,
};

enum { NAVMODE_NEAR = 2 };  // CNavTactics::mode

enum { CLASS_PLAYER = 0x20F };

// CPed::pedFlags at the end of a wall and while peeking around it; the sides are those of
// CPedActPeek_EnterState4 and of the wall moves (moveX > 0 goes with 20000).
enum { PED_PEEKS_LEFT = 0x10000, PED_PEEKS_RIGHT = 0x20000 };

// What CNavTactics_GoInDirection returns.
enum { GO_MOVING = 0, GO_DONE = 1, GO_NO_WAY = 2 };

enum { WEAPON_CLASS_GUN = 3 };  // CWeapon_GetClass; 0 and 1 are melee weapons

static const float FLOAT_MAX = 3.4028234663852886e+38f;

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern PtrList_t g_OccupiedNavNodes_006EAF1C;
extern Camera_t* g_Camera_00789488;
extern uint8_t vt_CNavLine_0065935C[];

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Length_0060DA40(const void* v);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);

void PtrList_t_Clear_00605A80(PtrList_t* self);
void CGraphPath_Clear_00434620(CGraphPath* self);
GraphNode_t* CGraphPath_GetNextLooped_00416490(CGraphPath* self);
void CGraphPath_PathPopFront_00402800(CGraphPath* self);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
CWeapon* CCharacter_GetCurrentWeapon_004F6700(CPed* self);
int32_t CWeapon_GetClass_00603490(CWeapon* self);
CNavNode* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);

CNavPoint* CNavPoint_CNavPointNode_0049D030(CNavPoint* self, CNavNode* node);
void* CNavPoint_Assign_00475530(CNavPoint* self, const CNavPoint* other);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec3* position);
word_t CNavPoint_SetNode_0049D120(CNavPoint* self, CNavNode* node);
word_t CNavPoint_SetPed_0049D140(CNavPoint* self, void* ped);
word_t CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, void* point);
CMobileNavPoint* CMobileNavPoint_CMobileNavPoint_0049D2B0(CMobileNavPoint* self, CAutoPed* ped);
void CMobileNavPoint_SetPedAndVelocity_0049D300(CMobileNavPoint* self, CAutoPed* ped);

void* CNavLine_CNavLineDefault_0049AF20(CNavLine* self);
void CNavLine_SetPoints_0049D4B0(CNavLine* self, CNavPoint* start, CNavPoint* end);
void CNavLine_UpdateBlocked_0049CFC0(CNavLine* self);
void CNavLine_Update_0049D340(CNavLine* self);
const Vec3* CNavigation_GetVectorIfValid_004755A0(const CNavLine* line);  // the line's direction if it has a length

int32_t CNavNodeFinder_t_UpdateNearestNode_004A0C80(CNavNodeFinder_t* self, const CNavPoint* point, bool anyLink);
CNavNode* CNavNodeFinder_t_FindNodeInDirection_004A08F0(CNavNodeFinder_t* self, const Vec4* direction, uint32_t maxNodes);

int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const void* end);
int32_t CPedSpace_IsLineBlockedByPed_004A2C70(CPedSpace* self, const void* end, void* ignoredCollisionObject);
CNavNode* CPedSpace_FindNearestListedNode_004A2010(CPedSpace* self, const Vec4* position, float distance, PtrList_t* excluded);
CNavNode* CPedSpace_FindNodeInDirectionA_004A5450(CPedSpace* self, const Vec4* direction, const Vec4* eye, const Vec3* position,
                                                  float distance, PtrList_t* excluded);
CNavNode* CPedSpace_FindNodeInDirectionB_004A5700(CPedSpace* self, const Vec4* direction, const Vec4* eye, const Vec3* position,
                                                  float distance, PtrList_t* excluded);
CNavNode* CPedSpace_FindNodeA_004A55C0(CPedSpace* self, const Vec4* eye, const Vec3* position, PtrList_t* excluded);
CNavNode* CPedSpace_FindNodeB_004A5870(CPedSpace* self, const Vec4* eye, const Vec3* position, PtrList_t* excluded);

int32_t CNavigation_IsLineClear_0049B0A0(CNavigation* self, CNavLine* line, void* target);
int32_t CNavigation_TryStepAhead_0049B2B0(CNavigation* self);
void CNavigation_ComputePathLength_0049B3F0(CNavigation* self);
int32_t CNavigation_IsOutsideArriveRadius_0049AB40(CNavigation* self);
int32_t CNavigation_IsWithinDistanceOfTarget_0049C200(CNavigation* self, float distance);
int32_t CNavigation_HasArrived_0049C260(CNavigation* self);
void CNavigation_UpdateMoveTarget_0049C380(CNavigation* self);
void CNavigation_OccupyNode_0049CA90(CNavigation* self);
int32_t CNavigation_SetPosition_0049AF60(CNavigation* self, const CMobileNavPoint* position);

CPedMotion* CNavTactics_GetMotion_0049D7D0(CNavTactics* self);
void CNavTactics_GoToNode_0049D980(CNavTactics* self, CNavNode* node, const Vec3* position);
int32_t CNavTactics_IsPedInFrontOnPath_0049E910(CNavTactics* self, CAutoPed* other, int32_t otherIsAhead, float distance,
                                                uint32_t minSharedNodes);
float CNavTactics_ChasePed_0049ECD0(CNavTactics* self, CNavPoint* node, CMobileNavPoint* target, float speed, float reach);
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x004F9A80 eax(ecx)
// @abi 0x004F6700 eax(ecx)
// @abi 0x0049D2B0 eax(ecx,s0)
// @abi 0x0049D300 void(ecx,s0)
// @abi 0x004A0C80 eax(ecx,s0,s1:b)
// @abi 0x004A08F0 eax(ecx,s0,s1)
// @abi 0x004A2C70 eax(ecx,s0,s1)
// @abi 0x004A2010 eax(ecx,s0,s1,s2)
// @abi 0x004A5450 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x004A5700 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x004A55C0 eax(ecx,s0,s1,s2)
// @abi 0x004A5870 eax(ecx,s0,s1,s2)
// @abi 0x0049AF60 eax(ecx,s0)
// @abi 0x0049B0A0 eax(ecx,s0,s1)
// @abi 0x0049B2B0 eax(ecx)
// @abi 0x0049B3F0 void(ecx)
// @abi 0x0049C380 void(ecx)
// @abi 0x0049E910 eax(ecx,s0,s1,s2,s3)
// @abi 0x0049ECD0 st0(ecx,s0,s1,s2,s3)

static inline float GameTimeSeconds() { return (float)(g_GameTimeMs_006ECE6C / 1000.0); }

// The points and lines embedded in CNavigation.
static inline CNavNodeFinder_t* NodeFinder(CNavigation* self) { return &AT(CNavNodeFinder_t, self, 0x4); }
static inline CNavPoint* GoalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0xCC); }  // node to walk to
static inline CMobileNavPoint* CurrentPoint(CNavigation* self) { return &AT(CMobileNavPoint, self, 0x1B0); }
static inline CNavLine* MoveLine(CNavigation* self) { return &AT(CNavLine, self, 0x1DC); }    // current point to movePoint
static inline CNavLine* FinalLine(CNavigation* self) { return &AT(CNavLine, self, 0x21C); }   // current point to finalPoint
static inline CNavLine* TargetLine(CNavigation* self) { return &AT(CNavLine, self, 0x25C); }  // current point to targetPoint
static inline CGraphPath* Path(CNavigation* self) { return &AT(CGraphPath, self, 0x2AC); }
static inline PtrList_t* PathNodes(CNavigation* self) { return &AT(PtrList_t, self, 0x2B0); }
static inline int32_t& PathCost(CNavigation* self) { return AT(int32_t, self, 0x2D0); }
static inline Vec4* StopDirection(CNavigation* self) { return &AT(Vec4, self, 0x29C); }  // where to look when standing (?)
static inline int32_t& DirectMoveClear(CNavigation* self) { return AT(int32_t, self, 0x30C); }

// Virtual functions of CNavigation, by vtable offset.
static inline void CalculatePath(CNavigation* self) { CallThis<void>(VFUNC(self, 0x4), self); }
static inline void StopMoving(CNavigation* self, const Vec4* direction) { CallThis<void>(VFUNC(self, 0x10), self, direction); }
static inline int32_t GetNodeFlags(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x30), self); }

static inline CAutoPed* OwnPed(CNavTactics* self) { return (CAutoPed*)self->ped; }
static inline CPedSpace* OwnPedSpace(CNavTactics* self) { return (CPedSpace*)OwnPed(self)->pedSpace; }

// The clump's frame starts with the entity's world matrix at 40: right, up, at and position.
static inline uint8_t* EntityFrame(const void* entity) { return *(uint8_t**)((const CEntity*)entity)->clump; }

static inline const Vec3* PositionOf(const CNavPoint* point) { return point ? &point->m_pos : nullptr; }

static inline void CopyPoint(CNavPoint* to, const CNavPoint* from)
{
    to->m_pos.x = from->m_pos.x;
    to->m_pos.y = from->m_pos.y;
    to->m_pos.z = from->m_pos.z;
    to->type = from->type;
    to->reference = from->reference;
}

// Whether the point follows something that can move. An entity must not have flag 8.
static inline bool FollowsTarget(const CNavPoint* point)
{
    if (point->type == NAVPOINT_ENTITY) {
        return (((CEntity*)point->reference)->flags & 8) == 0;
    }
    return point->type == NAVPOINT_PED || point->type == NAVPOINT_4 || point->type == NAVPOINT_FORMATION;
}

// Moves the point to where its ped or formation place is now.
static inline void RefreshPoint(CNavPoint* point)
{
    if (point->type == NAVPOINT_PED) {
        CNavPoint_SetPed_0049D140(point, point->reference);
    } else if (point->type == NAVPOINT_FORMATION) {
        CNavPoint_SetFormationPoint_0049D0D0(point, point->reference);
    }
}

static inline void ScaleToUnitLength(void* v)
{
    float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
    Vec3_Scale_0060D860(v, v, scale);
}

static inline void ClearPath(CNavigation* self)
{
    PtrList_t_Clear_00605A80(PathNodes(self));
    PathCost(self) = 0;
}

// Walks straight to the final point when nothing is in the way, and drops the path. Looks again
// only every 0.1 seconds; in between the last answer stands. Returns whether the way is clear.
// @fn 0x0049B890 eax(ecx)
extern "C" int32_t CNavigation_TryDirectMove_0049B890(CNavigation* self)
{
    float now = GameTimeSeconds();
    if (now < self->directMoveTime) {
        if (DirectMoveClear(self)) {
            ClearPath(self);
            CopyPoint(&self->movePoint, &self->finalPoint);
            AT(int32_t, self, 0x31C) = 0;
        }
        return DirectMoveClear(self);
    }
    self->directMoveTime = (float)((double)now + (double)0.1f);

    if (self->finalPoint.type == NAVPOINT_FORMATION) {
        DirectMoveClear(self) = 0;
        return 0;
    }

    CNavLine* finalLine = FinalLine(self);
    CNavLine* moveLine = MoveLine(self);
    CNavLine_Update_0049D340(finalLine);
    if (self->pathCount > 0 && finalLine->length > 0.0f && moveLine->length > 0.0f) {
        const Vec3* moveDirection = CNavigation_GetVectorIfValid_004755A0(moveLine);
        const Vec3* finalDirection = CNavigation_GetVectorIfValid_004755A0(finalLine);
        if (Vec3_Dot_0060D8E0(finalDirection, moveDirection) < 0.0f) {
            return 0;  // the path leads the other way; the last answer is kept
        }
    }

    CNavLine_UpdateBlocked_0049CFC0(finalLine);
    if (!CNavigation_IsLineClear_0049B0A0(self, finalLine, self->m_pDestTarget) || !CNavigation_TryStepAhead_0049B2B0(self)) {
        DirectMoveClear(self) = 0;
        return 0;
    }
    if (self->finalPoint.reference != self->targetPoint.reference) {
        // The way ends short of the target: the line to the target has to be clear as well.
        CNavLine targetLine;
        CNavLine_CNavLineDefault_0049AF20(&targetLine);
        CNavLine_SetPoints_0049D4B0(&targetLine, CurrentPoint(self), &self->targetPoint);
        CNavLine_UpdateBlocked_0049CFC0(&targetLine);
        if (!CNavigation_IsLineClear_0049B0A0(self, &targetLine, self->m_pDestTarget)) {
            DirectMoveClear(self) = 0;
            return 0;
        }
    }
    CGraphPath_Clear_00434620(Path(self));
    CNavPoint_Assign_00475530(&self->movePoint, &self->finalPoint);
    AT(int32_t, self, 0x31C) = 0;
    DirectMoveClear(self) = 1;
    return 1;
}

// Walks straight to the target if the line to it is clear; otherwise makes sure there is a path.
// @fn 0x0049BAB0 eax(ecx)
extern "C" int32_t CNavigation_TryDirectToTarget_0049BAB0(CNavigation* self)
{
    if (self->finalPoint.reference == self->targetPoint.reference) {
        if (self->pathCount == 0) {
            CalculatePath(self);
            if (!FollowsTarget(&self->targetPoint)) {
                self->repathTime = (float)((double)GameTimeSeconds() + 5.0);
            }
        }
        return 0;
    }

    CNavLine line;
    line.vtable = (void**)vt_CNavLine_0065935C;
    line.start = nullptr;
    line.end = nullptr;
    AT(Vec4, &line, 0xC) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &line, 0x1C) = {0.0f, 0.0f, 0.0f, 0.0f};
    line.length = FLOAT_MAX;
    // As in the original, flatDistance and heightDifference are left for SetPoints to fill in.
    line.blocked = 0;
    line.blockedByPed = 0;
    CNavLine_SetPoints_0049D4B0(&line, CurrentPoint(self), &self->targetPoint);
    CNavLine_UpdateBlocked_0049CFC0(&line);
    if (!CNavigation_IsLineClear_0049B0A0(self, &line, self->m_pDestTarget)) {
        if (self->pathCount == 0) {
            CalculatePath(self);
        }
        return 0;
    }
    ClearPath(self);
    CopyPoint(&self->movePoint, &self->targetPoint);
    return 1;
}

// Drops the first node of a new path when the ped would have to turn back there: when the way
// to it and the way on from it point in nearly opposite directions on the ground.
// @fn 0x0049BC30 void(ecx)
extern "C" void CNavigation_SkipFirstNodes_0049BC30(CNavigation* self)
{
    CGraphPath* path = Path(self);
    self->pathIterator = self->pathHead;
    GraphNode_t* first = CGraphPath_GetNextLooped_00416490(path);
    if (!first || !self->pathIterator) {
        return;
    }
    GraphNode_t* second = (GraphNode_t*)((PtrListNode_t*)self->pathIterator)->data;
    if (!second) {
        return;
    }

    Vec4 toFirst = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toFirst, first, &self->m_posPos);
    toFirst.y = 0.0f;
    if (Vec3IsZero_0041A300(&toFirst)) {
        return;
    }
    Vec3Normalise_0041A840(&toFirst);

    Vec4 toSecond = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toSecond, second, first);
    toSecond.y = 0.0f;
    if (Vec3IsZero_0041A300(&toSecond)) {
        return;
    }
    Vec3Normalise_0041A840(&toSecond);

    if (Vec3_Dot_0060D8E0(&toFirst, &toSecond) < -0.58f) {
        CGraphPath_PathPopFront_00402800(path);
    }
}

// Runs while the ped is at its goal: starts moving again once a goal that can move has gone
// further away than the arrive radius.
// @fn 0x0049CAF0 void(ecx)
extern "C" void CNavigation_UpdateArrived_0049CAF0(CNavigation* self)
{
    CNavigation_OccupyNode_0049CA90(self);
    if (!FollowsTarget(&self->finalPoint)) {
        return;
    }
    if (self->targetPoint.type == NAVPOINT_PED) {
        CNavPoint_SetNode_0049D120(GoalPoint(self), CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self->targetPoint.reference));
        CNavPoint_SetPed_0049D140(&self->targetPoint, self->targetPoint.reference);
        if (self->targetPoint.reference == self->finalPoint.reference) {
            CNavPoint_SetPed_0049D140(&self->finalPoint, self->targetPoint.reference);
        }
    }
    if (CNavigation_IsOutsideArriveRadius_0049AB40(self)) {
        CalculatePath(self);
        CNavigation_UpdateMoveTarget_0049C380(self);
    }
    if (self->m_secondaryDist > 0.8f && self->targetPoint.type == NAVPOINT_PED) {
        CNavLine_UpdateBlocked_0049CFC0(FinalLine(self));
    }
}

// Makes the ped's own place its goal and forgets the path. The goal is put 0.1 in front of it in
// the given direction. Without one the last direction is used, or else the way the ped faces.
// @fn 0x0049CC30 void(ecx,s0)
extern "C" void CNavigation_StopMoving_0049CC30(CNavigation* self, const Vec4* direction)
{
    CMobileNavPoint* current = CurrentPoint(self);
    RefreshPoint(current);

    Vec4* stopDirection = StopDirection(self);
    if (direction) {
        stopDirection->x = direction->x;
        stopDirection->y = direction->y;
        stopDirection->z = direction->z;
        stopDirection->w = direction->w;
    } else if (Vec3IsZero_0041A300(stopDirection)) {
        StopMoving(self, &AT(const Vec4, EntityFrame(current->reference), 0x60));
        return;
    }

    ClearPath(self);
    CNavPoint_SetNode_0049D120(GoalPoint(self), self->m_pCurrentNode);
    CNavPoint_SetNode_0049D120(&self->pathGoalPoint, self->m_pCurrentNode);

    CNavPoint* movePoint = &self->movePoint;
    movePoint->type = NAVPOINT_POSITION;
    movePoint->reference = &current->m_pos;
    CNavPoint_SetPosition_0049CF30(movePoint, &current->m_pos);

    stopDirection->y = 0.0f;
    if (!Vec3IsZero_0041A300(stopDirection)) {
        if (!Vec3IsZero_0041A300(stopDirection)) {
            ScaleToUnitLength(stopDirection);
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&offset, stopDirection, 0.1f);
        Vec3_Add_0060D800(&movePoint->m_pos, &movePoint->m_pos, &offset);
    }

    CopyPoint(&self->targetPoint, movePoint);
    CopyPoint(&self->finalPoint, movePoint);
    CNavLine_Update_0049D340(MoveLine(self));
    CNavLine_Update_0049D340(TargetLine(self));
    CNavLine_Update_0049D340(FinalLine(self));
    CNavigation_OccupyNode_0049CA90(self);
    CNavigation_ComputePathLength_0049B3F0(self);
}

// Lowers the point to whatever is below it, up to 10 metres down.
// @fn 0x0049D170 void(s0)
extern "C" void DropPointToGround_0049D170(Vec4* point)
{
    if (!point) {
        return;
    }
    Vec4 below = *point;
    below.y = (float)((double)below.y - 10.0);

    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    float distance = FLOAT_MAX;
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);

    AT(Vec4, &line, 0x0) = *point;
    AT(Vec4, &result, 0x0) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &result, 0x10) = {0.0f, 0.0f, 0.0f, 0.0f};
    result.distance = FLOAT_MAX;
    result.queryShape = nullptr;
    result.queryShapeType = 0;
    result.hitShape = nullptr;
    result.hitShapeType = 0;
    result.entity = nullptr;
    result.hitKind = 0;
    result.noResponse = 0;
    result.worldSector = nullptr;
    result.triangleIndex = -1;
    result.blocked = 0;
    result.worldAtomic = nullptr;
    AT(Vec4, &line, 0x10) = below;
    ColLine_t_UpdateDirection_00414CD0(&line);

    ColLine_t_FindClosestHit_004D6410(&line, 0xFFFFFFFE, &result, &distance);
    if (result.hitShape) {
        point->y = result.point.y;
    }
}

// Brings both ends up to date, then works out the unit direction, the length, and the direction
// and length on the ground.
// @fn 0x0049D340 void(ecx)
extern "C" void CNavLine_Update_0049D340(CNavLine* self)
{
    CNavPoint* start = (CNavPoint*)self->start;
    if (FollowsTarget(start)) {
        RefreshPoint(start);
    }
    CNavPoint* end = (CNavPoint*)self->end;
    if (FollowsTarget(end)) {
        RefreshPoint(end);
    }

    Vec4* direction = &AT(Vec4, self, 0xC);
    Vec4* flatDirection = &AT(Vec4, self, 0x1C);
    Vec3_Sub_0060D830(direction, PositionOf((CNavPoint*)self->end), PositionOf((CNavPoint*)self->start));
    self->length = Vec3_Length_0060DA40(direction);
    flatDirection->x = direction->x;
    flatDirection->y = direction->y;
    flatDirection->z = direction->z;
    flatDirection->w = direction->w;
    flatDirection->y = 0.0f;
    self->flatDistance = Vec3_Length_0060DA40(flatDirection);
    self->heightDifference = direction->y;

    if (!(self->length > 0.0f) || Vec3IsZero_0041A300(direction)) {
        return;
    }
    if (!Vec3IsZero_0041A300(direction)) {
        ScaleToUnitLength(direction);
    }
    if (self->flatDistance > 0.0f && !Vec3IsZero_0041A300(flatDirection)) {
        Vec3Normalise_0041A840(flatDirection);
    }
}

// Tells the navigation where the ped is. While 438 is set (?) every goal is moved there too, so
// the ped has nowhere to go, and a nearest node that cannot be reached is looked up again.
// @fn 0x0049D500 eax(ecx,s0)
extern "C" int32_t CNavTactics_SetPosition_0049D500(CNavTactics* self, const CMobileNavPoint* position)
{
    if (AT(int32_t, self, 0x438) == 0) {
        return CNavigation_SetPosition_0049AF60(self, position);
    }

    CMobileNavPoint* current = CurrentPoint(self);
    CopyPoint(current, position);
    current->velocity.x = position->velocity.x;
    current->velocity.y = position->velocity.y;
    current->velocity.z = position->velocity.z;
    current->velocityW = position->velocityW;
    CopyPoint(&self->movePoint, current);
    CopyPoint(&self->finalPoint, current);
    CopyPoint(&self->targetPoint, current);

    bool anyLink = GetNodeFlags(self) != 0;
    CNavNodeFinder_t_UpdateNearestNode_004A0C80(NodeFinder(self), current, anyLink);
    if (AT(int32_t, OwnPed(self)->physics, 0x84) != 0 &&
        CPedSpace_IsLineBlocked_004A2C00(OwnPedSpace(self), self->m_pCurrentNode)) {
        self->m_pCurrentNode = nullptr;
        anyLink = GetNodeFlags(self) != 0;
        CNavNodeFinder_t_UpdateNearestNode_004A0C80(NodeFinder(self), current, anyLink);
    }
    CNavPoint_SetNode_0049D120(GoalPoint(self), self->m_pCurrentNode);
    return 1;
}

// Whether the ped is where it wants to be. Takes over the distances its motion works with; a
// ped that stands still only has to be within the depart radius.
// @fn 0x0049D800 eax(ecx)
extern "C" int32_t CNavTactics_HasArrived_0049D800(CNavTactics* self)
{
    self->arriveRadius = CNavTactics_GetMotion_0049D7D0(self)->arriveRadius;
    float departRadius = CNavTactics_GetMotion_0049D7D0(self)->departRadius;
    self->departRadius = departRadius;
    if (CNavTactics_GetMotion_0049D7D0(self)->m_speed_34 == 0.0f &&
        CNavigation_IsWithinDistanceOfTarget_0049C200(self, departRadius)) {
        return 1;
    }
    if (FinalLine(self)->blocked) {
        return 0;
    }
    if (CNavigation_HasArrived_0049C260(self)) {
        return 1;
    }
    if (AT(int32_t, OwnPedSpace(self), 0x204) != 0) {
        // The ped space has a position of its own at 1D8 (?); being near the goal from there counts.
        Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&difference, &AT(Vec4, OwnPedSpace(self), 0x1D8), &self->finalPoint.m_pos);
        if (Vec3_Length_0060DA40(&difference) < 0.6f) {
            return 1;
        }
    }
    return 0;
}

// Moves the point to 2.5 metres from the ped, in the direction the point was in.
// The original leaves the point's reference on its own local variable; it is only good for the
// SetPosition call.
// @fn 0x0049DB10 void(ecx,s0)
extern "C" void CNavTactics_SetPointTowards_0049DB10(CNavTactics* self, CNavPoint* point)
{
    const float epsilon = 1e-5f;
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, PositionOf(point), &self->m_posPos);
    bool isZero = __builtin_fabsf(direction.x) <= epsilon && __builtin_fabsf(direction.y) <= epsilon &&
                  __builtin_fabsf(direction.z) <= epsilon;
    if (!isZero) {
        ScaleToUnitLength(&direction);
    }
    Vec3_Scale_0060D860(&direction, &direction, 2.5f);

    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, &self->m_posPos, &direction);
    point->type = NAVPOINT_POSITION;
    point->reference = &position;
    CNavPoint_SetPosition_0049CF30(point, &AT(const Vec3, &position, 0));
}

// The line's direction, or null when it has no length.
static inline const Vec3* DirectionOf(const CNavLine* line) { return line->length > 0.0f ? &line->direction : nullptr; }

// Stops the ped when the place at the given distance along its way is blocked, by the level or
// by another ped, or when it has no way to go.
// @fn 0x0049E060 void(ecx,s0)
extern "C" void CNavTactics_SetMoveDistance_0049E060(CNavTactics* self, float distance)
{
    CMobileNavPoint* current = CurrentPoint(self);
    CNavLine* moveLine = MoveLine(self);
    CNavLine* finalLine = FinalLine(self);
    CMobileNavPoint_SetPedAndVelocity_0049D300(current, OwnPed(self));
    CNavLine_Update_0049D340(moveLine);
    CNavLine_Update_0049D340(finalLine);
    AT(int32_t, self, 0x31C) = 0;
    if (!DirectionOf(moveLine)) {
        StopMoving(self, nullptr);
        return;
    }
    CNavLine_UpdateBlocked_0049CFC0(finalLine);

    Vec4 place = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&place, DirectionOf(moveLine), distance);
    Vec3_Add_0060D800(&place, &place, &current->m_pos);
    if (CPedSpace_IsLineBlocked_004A2C00(OwnPedSpace(self), &place) ||
        CPedSpace_IsLineBlockedByPed_004A2C70(OwnPedSpace(self), &place, nullptr)) {
        StopMoving(self, nullptr);
        AT(int32_t, self, 0x448) = 1;
    }
}

// Where the point looks from: 1.83 above a ped's feet, one metre to the side while it leans out
// from a wall; any other point as it is. The matrix's "right" axis points to the ped's left.
static inline void GetEyePosition(const CNavPoint* point, Vec4* eye)
{
    if (point->type != NAVPOINT_PED) {
        *eye = AT(const Vec4, point, 0x4);
        return;
    }
    const CPed* ped = (const CPed*)point->reference;
    *eye = AT(const Vec4, EntityFrame(ped), 0x70);
    eye->y = 1.83f + eye->y;
    if (ped->pedFlags & PED_PEEKS_LEFT) {
        Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&moved, eye, EntityFrame(ped) + 0x40);
        *eye = moved;
    } else if (ped->pedFlags & PED_PEEKS_RIGHT) {
        Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&moved, eye, EntityFrame(ped) + 0x40);
        *eye = moved;
    }
}

// Without a list of its own the caller gets the nodes that peds stand on left out.
static inline PtrList_t* ExcludedNodes(PtrList_t* excluded) { return excluded ? excluded : &g_OccupiedNavNodes_006EAF1C; }

// Looks for a node of kind A for the target, in a direction from the given point.
// @fn 0x0049E180 eax(ecx,s0,s1,s2,s3,s4)
extern "C" CNavNode* CNavTactics_FindNodeInDirectionA_0049E180(CNavTactics* self, CNavPoint* target, CNavPoint* from,
                                                               float distance, const Vec4* direction, PtrList_t* excluded)
{
    Vec4 eye;
    GetEyePosition(target, &eye);
    return CPedSpace_FindNodeInDirectionA_004A5450(OwnPedSpace(self), direction, &eye, PositionOf(from), distance,
                                                   ExcludedNodes(excluded));
}

// Looks for a node of kind A for the target, starting from the ped.
// @fn 0x0049E2E0 eax(ecx,s0,s1)
extern "C" CNavNode* CNavTactics_FindNodeA_0049E2E0(CNavTactics* self, CNavPoint* target, PtrList_t* excluded)
{
    Vec4 eye;
    GetEyePosition(target, &eye);
    return CPedSpace_FindNodeA_004A55C0(OwnPedSpace(self), &eye, &self->m_posPos, ExcludedNodes(excluded));
}

// Looks for a node of kind B for the target, in a direction from the given point.
// @fn 0x0049E440 eax(ecx,s0,s1,s2,s3,s4)
extern "C" CNavNode* CNavTactics_FindNodeInDirectionB_0049E440(CNavTactics* self, CNavPoint* target, CNavPoint* from,
                                                               float distance, const Vec4* direction, PtrList_t* excluded)
{
    Vec4 eye;
    GetEyePosition(target, &eye);
    return CPedSpace_FindNodeInDirectionB_004A5700(OwnPedSpace(self), direction, &eye, PositionOf(from), distance,
                                                   ExcludedNodes(excluded));
}

// Looks for a node of kind B for the target, starting from the ped.
// @fn 0x0049E5A0 eax(ecx,s0,s1)
extern "C" CNavNode* CNavTactics_FindNodeB_0049E5A0(CNavTactics* self, CNavPoint* target, PtrList_t* excluded)
{
    Vec4 eye;
    GetEyePosition(target, &eye);
    return CPedSpace_FindNodeB_004A5870(OwnPedSpace(self), &eye, &self->m_posPos, ExcludedNodes(excluded));
}

// Passes the target's eyes to the ped space's search through its listed nodes: the camera for
// the player, the head for another ped.
// @fn 0x0049E700 eax(ecx,s0,s1,s2)
extern "C" CNavNode* CNavTactics_FindNearestListedNode_0049E700(CNavTactics* self, CNavPoint* target, float distance,
                                                                PtrList_t* excluded)
{
    Vec4 eye;
    if (target->type != NAVPOINT_PED) {
        eye = AT(const Vec4, target, 0x4);
    } else if (((CEntity*)target->reference)->classFlags == CLASS_PLAYER) {
        Frame_t* frame = (Frame_t*)g_Camera_00789488->frame;
        if (frame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(frame);
        }
        eye = AT(const Vec4, &frame->world, 0x30);
    } else {
        eye = *CPed_GetHeadBonePosition_004F9A80((CPed*)target->reference);
    }
    return CPedSpace_FindNearestListedNode_004A2010(OwnPedSpace(self), &eye, distance, excluded);
}

// Sends the ped to a node in the given direction. Done when the point is less than minDistance
// away and ahead, or more than maxDistance away and behind.
// @fn 0x0049E7E0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t CNavTactics_GoInDirection_0049E7E0(CNavTactics* self, CNavPoint* point, float minDistance, float maxDistance,
                                                      uint32_t maxNodes, const Vec4* direction)
{
    self->mode = NAVMODE_NEAR;
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, PositionOf(point), &self->m_posPos);
    float distance = Vec3_Length_0060DA40(&difference);
    if (minDistance > distance && Vec3_Dot_0060D8E0(direction, &difference) > 0.0f) {
        return GO_DONE;
    }
    if (maxDistance < distance && Vec3_Dot_0060D8E0(direction, &difference) < 0.0f) {
        return GO_DONE;
    }

    CNavNode* node = CNavNodeFinder_t_FindNodeInDirection_004A08F0(NodeFinder(self), direction, maxNodes);
    if (!node) {
        StopMoving(self, nullptr);
        return GO_NO_WAY;
    }
    CNavTactics_GoToNode_0049D980(self, node, nullptr);
    CalculatePath(self);
    CNavigation_ComputePathLength_0049B3F0(self);
    return self->m_isStuck ? GO_NO_WAY : GO_MOVING;
}

// Iteration through the list's own cursor.
static inline CAutoPed* NextPed(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    CAutoPed* ped = (CAutoPed*)node->data;
    list->cursor = node->next;
    return ped;
}

// Of the listed peds that walk ahead on the same path, the one with the shortest way to its next
// point, or null.
// @fn 0x0049F650 eax(ecx,s0,s1,s2)
extern "C" CAutoPed* CNavTactics_FindPedInFrontOnPath_0049F650(CNavTactics* self, PtrList_t* peds, float distance,
                                                               uint32_t minSharedNodes)
{
    float nearestDistance = FLOAT_MAX;
    CAutoPed* nearest = nullptr;
    peds->cursor = peds->head;
    for (CAutoPed* ped = NextPed(peds); ped; ped = NextPed(peds)) {
        if (ped == self->ped || !CNavTactics_IsPedInFrontOnPath_0049E910(self, ped, 1, distance, minSharedNodes)) {
            continue;
        }
        float moveDistance = ((CNavigation*)ped->navigation)->m_moveDist;
        if (nearestDistance > moveDistance) {
            nearestDistance = moveDistance;
            nearest = ped;
        }
    }
    return nearest;
}

// Runs after another ped. How close it has to get depends on the weapon in its hands. Returns
// what ChasePed does (?): the time until it can catch up.
// @fn 0x0049F730 st0(ecx,s0)
extern "C" float CNavTactics_ChaseTarget_0049F730(CNavTactics* self, CAutoPed* target)
{
    CNavPoint nodePoint;
    CNavPoint_CNavPointNode_0049D030(&nodePoint, ((CNavigation*)target->navigation)->m_pCurrentNode);
    CMobileNavPoint targetPoint;
    CMobileNavPoint_CMobileNavPoint_0049D2B0(&targetPoint, target);

    float reach = 0.0f;
    bool hasMeleeWeapon = false;
    if (CCharacter_GetCurrentWeapon_004F6700(OwnPed(self))) {
        CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(OwnPed(self));
        hasMeleeWeapon = CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1;
    }
    if (hasMeleeWeapon) {
        reach = 2.4f;
    } else if (CCharacter_GetCurrentWeapon_004F6700(OwnPed(self)) &&
               CWeapon_GetClass_00603490(CCharacter_GetCurrentWeapon_004F6700(OwnPed(self))) == WEAPON_CLASS_GUN) {
        reach = 10.0f;
    }
    return CNavTactics_ChasePed_0049ECD0(self, &nodePoint, &targetPoint, 7.4f, reach);
}
