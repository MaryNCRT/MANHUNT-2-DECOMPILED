// Finding ways: the node path of CNavigation, the moves of CNavTactics that look at other peds
// (intercepting, queueing up, strafing, keeping apart, getting unstuck) and the search for the
// navigation node a position belongs to (CNavNodeFinder_t).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

// CNavPoint::type: what the reference points at.
enum {
    NAVPOINT_PED = 0,
    NAVPOINT_NODE = 2,
    NAVPOINT_POSITION = 3,
    NAVPOINT_NONE = 6,
};

// CNavTactics::mode
enum { NAVMODE_STRAFE = 6 };

// CNavTactics::avoidanceState: how the ped notices that it no longer gets anywhere.
enum {
    AVOID_START = 0,    // remember where the ped is
    AVOID_MOVING = 1,   // was it still near that place at the last look?
    AVOID_WAITING = 2,  // it was: give it half a second to get away
    AVOID_REPATH = 3,   // stuck: look for another path
    AVOID_4 = 4,        // goes straight to AVOID_REPATH
    AVOID_NO_PATH = 5,  // there is no other path
};

enum { MAX_BLOCKED_FRAMES = 50 };

enum { CONNECTION_OPEN = 1 };  // GraphConnection_t::Flags

static const float FLOAT_MAX = 3.4028234663852886e+38f;
static const float NEARLY_ZERO = 9.999999747378752e-06f;
static const float SAME_DIRECTION = 0.94f;  // cosine of 20 degrees

// One entry of the breadth-first node search.
struct NodeSearchEntry {
    GraphNode_t* node;
    uint32_t depth;
};

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_CutsceneRunning_0078D584;
extern CPlayer* g_Player_00789490;
extern const Vec4 g_AxisY_006B3228;
extern PtrList_t g_Hunters_00758834;
extern PtrList_t g_BlockedConnections_006EAF3C;
extern int32_t g_RestartNodeSearch_006EAFF8;                // (?) nothing known sets it
extern NodeSearchEntry g_NodeSearchLevels_006DE180[3][100];
extern uint32_t g_NodeSearchCounts_006DEAE0[3];
extern uint8_t vt_CNavPoint_0063E214[];

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);
void ClampFloat_004202B0(float* value, float min, float max);
float FloatMin_00489140(float a, float b);
float ArcSin_0049AA50(float x);
float GetGameTimeSeconds_00414DA0();

void PtrList_t_Clear_00605A80(PtrList_t* self);

int32_t GraphNode_t_CountCharactersHere_007AAAB0(GraphNode_t* self);
int32_t GraphNode_t_IsDirectionBlocked_0041A900(GraphNode_t* self, const void* direction);
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, uint32_t index);
void GraphNode_t_BlockConnectionsInCone_0041B200(GraphNode_t* self, float distance, GraphNode_t* origin,
                                                 const void* direction, float minCosine, PtrList_t* blocked);
void Graph_UnblockConnections_004382C0(PtrList_t* connections);
GraphNode_t* Graph_FindNearestNode_00419B70(const void* position);
GraphPathRequest_t* GraphPathRequest_t_SetFromNodes_00415FC0(GraphPathRequest_t* self, const void* from, const void* to,
                                                             float costScale, bool allowPartial);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     GraphPathRequest_t* request);
uint32_t CGraphPath_GetTotalCost_0042A9A0(CGraphPath* self);
void CGraphPath_StepForward_004C6AB0(CGraphPath* self);
GraphNode_t* CGraphPath_GetNextLooped_00416490(CGraphPath* self);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
void ColLine_t_SetStart_0042DFF0(ColLine_t* self, const void* start);
void ColLine_t_SetEnd_0042E020(ColLine_t* self, const void* end);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t ColLine_t_TestAll_004D63A0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                   int32_t boundsOnly, uint8_t filterByMaterial);

int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsInGrapple_00401FD0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
int32_t CPedMotion_IsStopped_004755E0(CPedMotion* self);
int32_t CPedMotion_IsRunning_004755C0(CPedMotion* self);
int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const void* end);
GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);

CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
void CNavPoint_CopyPosition_0049CEC0(CNavPoint* self, const CNavPoint* other);
void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const void* position);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
void* CMobileNavPoint_operatorAssign_0049AA90(CMobileNavPoint* self, const CMobileNavPoint* other);
void CNavLine_Update_0049D340(CNavLine* self);

void CNavigation_ReleaseNode_00427FDC(CNavigation* self);
void CNavigation_SkipFirstNodes_0049BC30(CNavigation* self);
const Vec3* CNavigation_GetMoveDir_00475620(CNavigation* self);
void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
void* CNavigation_GetDestTarget_00475660(CNavigation* self);
int32_t CNavTactics_IsDirectMoveMode_00401B20(CNavTactics* self);
void CNavTactics_SetMoveDistance_0049E060(CNavTactics* self, float distance);

void CNavNodeFinder_t_GatherNodesInRadius_004A0A90(CNavNodeFinder_t* self, GraphNode_t* start, const void* point, float radius);
void CNavNodeFinder_t_WalkToNearestNode_004A0960(CNavNodeFinder_t* self, bool anyLink);
void ClearVisitedNodes_004A0C30();
int32_t CNavNodeFinder_t_UpdateNearestNode_004A0C80(CNavNodeFinder_t* self, const CNavPoint* point, bool anyLink);
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x004202B0 void(s0,s1,s2)
// @abi 0x00489140 st0(s0,s1)
// @abi 0x0049AA50 st0(s0)
// @abi 0x00414DA0 st0()
// @abi 0x00605A80 void(ecx)
// @abi 0x007AAAB0 eax(ecx)
// @abi 0x0041A900 eax(ecx,s0)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x0041B200 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x004382C0 void(s0)
// @abi 0x00419B70 eax(s0)
// @abi 0x00415FC0 eax(ecx,s0,s1,s2,s3:b)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x0042A9A0 eax(ecx)
// @abi 0x004C6AB0 void(ecx)
// @abi 0x00416490 eax(ecx)
// @abi 0x00414A60 eax(ecx)
// @abi 0x0042DFF0 void(ecx,s0)
// @abi 0x0042E020 void(ecx,s0)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D63A0 eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x00420320 eax(ecx)
// @abi 0x00401FD0 eax(ecx)
// @abi 0x00402B00 eax(ecx)
// @abi 0x007CD180 eax(ecx)
// @abi 0x007CD8D0 eax(ecx)
// @abi 0x004755E0 eax(ecx)
// @abi 0x004755C0 eax(ecx)
// @abi 0x004A2C00 eax(ecx,s0)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049CEC0 void(ecx,s0)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049AA90 eax(ecx,s0)
// @abi 0x0049D340 void(ecx)
// @abi 0x00427FDC void(ecx)
// @abi 0x0049BC30 void(ecx)
// @abi 0x00475620 eax(ecx)
// @abi 0x004031F6 eax(ecx)
// @abi 0x00475660 eax(ecx)
// @abi 0x00401B20 eax(ecx)
// @abi 0x0049E060 void(ecx,s0)
// @abi 0x004A0A90 void(ecx,s0,s1,s2)
// @abi 0x004A0960 void(ecx,s0:b)
// @abi 0x004A0C30 void()
// @abi 0x004A0C80 eax(ecx,s0,s1:b)

// The points and lines embedded in CNavigation.
static inline CNavNodeFinder_t* NodeFinder(CNavigation* self) { return &AT(CNavNodeFinder_t, self, 0x4); }
static inline CNavPoint* GoalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0xCC); }  // node to walk to
static inline CNavPoint* StopPoint(CNavigation* self) { return &AT(CNavPoint, self, 0x158); }  // goal when it cannot go on (?)
static inline CNavPoint* PreviousFinalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0x174); }
static inline CNavPoint* PathStartPoint(CNavigation* self) { return &AT(CNavPoint, self, 0x194); }  // where the path was made
static inline CMobileNavPoint* CurrentPoint(CNavigation* self) { return &AT(CMobileNavPoint, self, 0x1B0); }
static inline CNavLine* MoveLine(CNavigation* self) { return &AT(CNavLine, self, 0x1DC); }    // current point to movePoint
static inline CNavLine* FinalLine(CNavigation* self) { return &AT(CNavLine, self, 0x21C); }   // current point to finalPoint
static inline CNavLine* TargetLine(CNavigation* self) { return &AT(CNavLine, self, 0x25C); }  // current point to targetPoint
static inline Vec4* StopDirection(CNavigation* self) { return &AT(Vec4, self, 0x29C); }
static inline CGraphPath* Path(CNavigation* self) { return &AT(CGraphPath, self, 0x2AC); }
static inline PtrList_t* PathNodes(CNavigation* self) { return &AT(PtrList_t, self, 0x2B0); }
static inline int32_t& PathCost(CNavigation* self) { return AT(int32_t, self, 0x2D0); }

static inline int32_t& GoalWayBlocked(CNavigation* self) { return AT(int32_t, self, 0x2E4); }
static inline float& NodeDistance(CNavigation* self) { return AT(float, self, 0x2F4); }  // (?) distance to the first node
static inline int32_t& IsHalted(CNavigation* self) { return AT(int32_t, self, 0x31C); }  // (?)
static inline int16_t& LastPathCost(CNavigation* self) { return AT(int16_t, self, 0x32C); }  // -1: none
static inline bool& PathGotLonger(CNavigation* self) { return AT(bool, self, 0x32E); }

static inline float& AvoidanceTime(CNavTactics* self) { return AT(float, self, 0x430); }
static inline int32_t& ForceRepath(CNavTactics* self) { return AT(int32_t, self, 0x450); }
static inline uint32_t& BlockedFrames(CNavTactics* self) { return AT(uint32_t, self, 0x454); }

static inline CAutoPed* OwnPed(CNavTactics* self) { return (CAutoPed*)self->ped; }

// Virtual functions of CNavigation, by vtable offset.
static inline void CalculatePath(CNavigation* self) { CallThis<void>(VFUNC(self, 0x4), self); }
static inline void StopMoving(CNavigation* self, const Vec4* direction) { CallThis<void>(VFUNC(self, 0x10), self, direction); }
static inline int32_t ShouldTestMoveLine(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x14), self); }  // (?)
static inline int32_t GetConnectionFlags(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x2C), self); }
static inline int32_t GetNodeFlags(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x30), self); }

// The position of a point that may be missing.
static inline const Vec3* PositionOf(const CNavPoint* point) { return point ? &point->m_pos : nullptr; }

static inline bool IsNearlyZero(const Vec4& v)
{
    return (float)fabs(v.x) <= NEARLY_ZERO && (float)fabs(v.y) <= NEARLY_ZERO && (float)fabs(v.z) <= NEARLY_ZERO;
}

static inline void ScaleToUnit(Vec4* v) { Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v))); }

// Takes over place and target but, as the original does, not the fourth word of the position.
static inline void CopyPoint(CNavPoint* to, const CNavPoint* from)
{
    to->m_pos.x = from->m_pos.x;
    to->m_pos.y = from->m_pos.y;
    to->m_pos.z = from->m_pos.z;
    to->type = from->type;
    to->reference = from->reference;
}

// Aims a point at a bare position. The reference keeps the address of the caller's vector, which
// is a local one in all uses here: the original's dangling pointer, kept.
static inline void PointAtPosition(CNavPoint* point, Vec4* position)
{
    point->type = NAVPOINT_POSITION;
    point->reference = position;
    CNavPoint_SetPosition_0049CF30(point, position);
}

// Moves the list's cursor on and returns the item it was at.
static inline CAutoPed* TakeNextPed(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    CAutoPed* ped = (CAutoPed*)node->data;
    list->cursor = node->next;
    return ped;
}

// Finds the node path to the goal and sets the points and lines to follow from it. Returns whether
// there is no way (m_isStuck).
// @fn 0x0049C700 eax(ecx)
extern "C" int32_t CNavigation_CalculatePathVirtual_0049C700(CNavigation* self)
{
    self->m_isStuck = 0;
    GraphNode_t* currentNode = (GraphNode_t*)self->m_pCurrentNode;
    if (currentNode == self->m_pDestTarget && (uint32_t)GraphNode_t_CountCharactersHere_007AAAB0(currentNode) > 1) {
        // already there, sharing the node with others
        PtrList_t_Clear_00605A80(PathNodes(self));
        PathCost(self) = 0;
        return 0;
    }

    CNavigation_ReleaseNode_00427FDC(self);
    GoalWayBlocked(self) = 0;

    if (self->m_destType != NAVPOINT_NONE) {
        GraphNode_t* from = (GraphNode_t*)self->m_pCurrentNode;
        GraphNode_t* to = (GraphNode_t*)self->m_pDestTarget;
        GraphPathRequest_t request;
        GraphPathRequest_t_SetFromNodes_00415FC0(&request, from, to, 10.0f, true);
        self->m_isStuck = CGraphPath_FindPath_0041A180(Path(self), from, to, GetConnectionFlags(self), &request) == 0;

        // On the way to the player, notice when the path suddenly gets much longer or is gone.
        CPlayer* player = g_Player_00789490;
        bool followsPlayer = (self->m_destType == NAVPOINT_PED && self->m_pDestTarget == player) ||
                             (self->m_destType == NAVPOINT_NODE &&
                              self->m_pDestTarget == CAutoPed_GetCurrentNavNode_0051D480(player));
        if (followsPlayer) {
            if (LastPathCost(self) != -1) {
                if (CGraphPath_GetTotalCost_0042A9A0(Path(self)) > (uint32_t)(LastPathCost(self) + 80) ||
                    self->pathCount == 0 || self->m_isStuck) {
                    PathGotLonger(self) = true;
                }
            }
            LastPathCost(self) = (int16_t)CGraphPath_GetTotalCost_0042A9A0(Path(self));
        } else {
            LastPathCost(self) = -1;
            PathGotLonger(self) = false;
        }
    }

    // The last step from the goal node to the final point may lead through something.
    if (!self->m_isStuck && self->m_pDestTarget != self->finalPoint.reference) {
        Vec4 toFinal = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toFinal, &self->finalPoint.m_pos, &GoalPoint(self)->m_pos);
        if (GraphNode_t_IsDirectionBlocked_0041A900((GraphNode_t*)self->m_pDestTarget, &toFinal)) {
            Vec4 toNode = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&toNode, self->m_pCurrentNode, &self->m_posPos);
            float distance = Vec3_Length_0060DA40(&toNode);
            if (self->m_pDestTarget == (void*)self->m_pCurrentNode && distance < self->arriveRadius) {
                self->m_isStuck = 1;
            } else {
                // go to the node instead
                GoalWayBlocked(self) = 1;
                CNavPoint_operatorAssign_0049CF00(PreviousFinalPoint(self), &self->finalPoint);
                CNavPoint_operatorAssign_0049CF00(&self->targetPoint, GoalPoint(self));
                CNavPoint_operatorAssign_0049CF00(&self->finalPoint, GoalPoint(self));
            }
        }
    }

    if (self->m_isStuck) {
        CopyPoint(StopPoint(self), GoalPoint(self));
        StopMoving(self, nullptr);
    } else {
        self->pathIterator = self->pathHead;
        CNavigation_SkipFirstNodes_0049BC30(self);
        CNavPoint_CopyPosition_0049CEC0(PathStartPoint(self), CurrentPoint(self));
        PtrListNode_t* first = (PtrListNode_t*)self->pathHead;
        if (first && first->data) {
            CNavPoint_SetNode_0049D120(&self->movePoint, first->data);
        } else {
            CNavPoint_operatorAssign_0049CF00(&self->movePoint, &self->targetPoint);
        }
    }

    CNavLine_Update_0049D340(MoveLine(self));
    CNavLine_Update_0049D340(TargetLine(self));
    CNavLine_Update_0049D340(FinalLine(self));

    CopyPoint(&self->pathGoalPoint, GoalPoint(self));
    StopDirection(self)->w = 0.0f;
    StopDirection(self)->z = 0.0f;
    StopDirection(self)->y = 0.0f;
    StopDirection(self)->x = 0.0f;
    return self->m_isStuck;
}

// Works out where a ped moving at the given speed can meet the target and writes that place to
// `out`. Returns the time until then in seconds (1 when there is no answer).
// @fn 0x0049DC50 st0(ecx,s0,s1,s2,s3)
extern "C" float CNavTactics_PredictIntercept_0049DC50(CNavTactics* self, const CMobileNavPoint* target, float speed,
                                                       float reach, CNavPoint* out)
{
    Vec4 travel = {target->velocity.x, target->velocity.y, target->velocity.z, target->velocityW};
    CNavPoint ownPoint;
    CNavPoint_CNavPointPed_0049D060(&ownPoint, OwnPed(self));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, PositionOf(target), &ownPoint.m_pos);

    if (IsNearlyZero(travel)) {
        // The target stands still: go right there.
        CNavPoint_CopyPosition_0049CEC0(out, target);
        Vec4 fromTarget = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromTarget, &self->m_posPos, PositionOf(target));
        float distance = Vec3_Length_0060DA40(&fromTarget);
        if (reach > distance) {
            return 0.0f;
        }
        if (speed == 0.0f) {
            return 1.0f;
        }
        return distance / speed;
    }

    // |offset + travel * t| = speed * t, as a * t^2 + b * t + c = 0
    float travelSquared = Vec3_Dot_0060D8E0(&travel, &travel);
    float offsetDotTravel = Vec3_Dot_0060D8E0(&offset, &travel);
    float c = Vec3_Dot_0060D8E0(&offset, &offset);
    float b = (float)(offsetDotTravel * 2.0);
    float a = (float)(travelSquared - (double)speed * speed);
    float bSquared = (float)((double)b * b);
    float discriminant = (float)(bSquared - 4.0 * a * c);

    float time;
    if (a < 0.01f) {
        // Meant for equal speeds, where the equation is linear. It also takes every case where the
        // ped is the faster one (a < 0): the original's bug, kept.
        if ((float)fabs(b) <= NEARLY_ZERO) {
            time = 0.0f;
        } else {
            time = (float)(-(double)c / b);
        }
        if (time < 0.0f) {
            time = 1.0f;
        }
    } else if (discriminant < 0.0f) {
        time = 1.0f;
    } else if (discriminant == 0.0f) {
        time = (float)(-(double)b / (a * 2.0));
        if (time < 0.0f) {
            time = 1.0f;
        }
    } else {
        float root = (float)sqrt(discriminant);
        double twoA = (double)a + a;
        float time1 = (float)(((double)root - b) / twoA);
        float time2 = (float)((-(double)b - root) / twoA);
        if (time1 <= 0.0f && time2 <= 0.0f) {
            time = 1.0f;
        } else if (time1 < 0.0f && time2 >= 0.0f) {
            time = time2;
        } else if (time1 >= 0.0f && time2 < 0.0f) {
            time = time1;
        } else {
            time = FloatMin_00489140(time1, time2);
        }
    }

    if (time == 0.0f) {
        CNavPoint_CopyPosition_0049CEC0(out, target);
        return time;
    }

    Vec3_Scale_0060D860(&travel, &travel, time);
    Vec4 meetingPlace = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&meetingPlace, PositionOf(target), &travel);
    PointAtPosition(out, &meetingPlace);
    return time;
}

// Whether both peds move the same way.
static inline bool MoveSameWay(CNavigation* own, CNavigation* other)
{
    if (!CNavigation_GetMoveDir_00475620(own) || !CNavigation_GetMoveDir_00475620(other)) {
        return false;
    }
    const Vec3* otherDirection = CNavigation_GetMoveDir_00475620(other);
    const Vec3* ownDirection = CNavigation_GetMoveDir_00475620(own);
    return Vec3_Dot_0060D8E0(ownDirection, otherDirection) > SAME_DIRECTION;
}

// Whether another ped walks the same way ahead of this one (or behind it when otherIsAhead is 0):
// after the same ped in the same direction, or towards the same node with at least minSharedNodes
// further nodes in common.
// @fn 0x0049E910 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CNavTactics_IsPedInFrontOnPath_0049E910(CNavTactics* self, CAutoPed* other, int32_t otherIsAhead,
                                                           float distance, uint32_t minSharedNodes)
{
    CNavigation* otherNavigation = (CNavigation*)other->navigation;
    if (IsHalted(self) || IsHalted(otherNavigation)) {
        return 0;
    }

    if (self->targetPoint.reference == otherNavigation->targetPoint.reference && self->targetPoint.type == NAVPOINT_PED) {
        bool inOrder = otherIsAhead ? self->pathLength > otherNavigation->pathLength
                                    : self->pathLength < otherNavigation->pathLength;
        if (inOrder && MoveSameWay(self, otherNavigation)) {
            return 1;
        }
    }

    if (!CNavigation_GetFirstPathNode_004031F6(self)) {
        return 0;
    }
    void* otherNode = CNavigation_GetFirstPathNode_004031F6(otherNavigation);
    if (CNavigation_GetFirstPathNode_004031F6(self) != otherNode) {
        return 0;
    }
    if (otherIsAhead ? NodeDistance(self) < NodeDistance(otherNavigation)
                     : NodeDistance(self) > NodeDistance(otherNavigation)) {
        return 0;
    }

    if (distance < NodeDistance(otherNavigation) && NodeDistance(self) > distance) {
        // Both are still far from the node: do they come from the same side?
        Vec4 otherToNode;
        Vec3Sub_00415CA0(&otherToNode, CNavigation_GetFirstPathNode_004031F6(otherNavigation), &otherNavigation->m_posPos);
        if (Vec3IsZero_0041A300(&otherToNode)) {
            return 0;
        }
        Vec3Normalise_0041A840(&otherToNode);

        Vec4 ownToNode;
        Vec3Sub_00415CA0(&ownToNode, CNavigation_GetFirstPathNode_004031F6(self), &self->m_posPos);
        if (Vec3IsZero_0041A300(&ownToNode)) {
            return 0;
        }
        Vec3Normalise_0041A840(&ownToNode);
        return Vec3_Dot_0060D8E0(&otherToNode, &ownToNode) > SAME_DIRECTION;
    }

    // Count the nodes both paths share after the first one.
    self->pathIterator = self->pathHead;
    uint32_t sharedNodes = 0;
    CGraphPath_StepForward_004C6AB0(Path(self));
    otherNavigation = (CNavigation*)other->navigation;
    otherNavigation->pathIterator = otherNavigation->pathHead;
    CGraphPath_StepForward_004C6AB0(Path((CNavigation*)other->navigation));
    while (CGraphPath_GetNextLooped_00416490(Path(self)) &&
           CGraphPath_GetNextLooped_00416490(Path((CNavigation*)other->navigation))) {
        GraphNode_t* otherNext = CGraphPath_GetNextLooped_00416490(Path((CNavigation*)other->navigation));
        if (CGraphPath_GetNextLooped_00416490(Path(self)) != otherNext) {
            break;
        }
        sharedNodes++;
    }
    return sharedNodes >= minSharedNodes;
}

// Whether the ped is supposed to be getting along right now.
static inline bool IsWalkingFreely(CNavTactics* self)
{
    CAutoPed* ped = OwnPed(self);
    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)ped->m_pBodyAnim;
    return CPedBodyAnim_t_IsMoving_00420320(bodyAnim) && !CPedBodyAnim_t_IsInGrapple_00401FD0(bodyAnim) &&
           !CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) && !CPedMotion_IsStopped_004755E0(ped->motion) &&
           !CPedBodyAnim_t_IsStationaryState_007CD180(bodyAnim) && !(ped->autoPedFlags & 8) && !self->m_isStuck &&
           !(ped->motion->turnAngle > 10.0f) && !CPedBodyAnim_t_IsExecuteDamage_007CD8D0(bodyAnim);
}

// Whether anything of the kinds in the mask (?) stands on the line from the current node to the next point.
static inline bool IsWayFromNodeBlocked(CNavTactics* self)
{
    const CNavPoint* next = (const CNavPoint*)MoveLine(self)->end;
    if (next->type == NAVPOINT_NODE && next->reference == (void*)self->m_pCurrentNode) {
        return true;
    }
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColLine_t_SetStart_0042DFF0(&line, self->m_pCurrentNode);
    ColLine_t_SetEnd_0042E020(&line, PositionOf((const CNavPoint*)MoveLine(self)->end));
    line.End.y = (float)(line.End.y + (double)0.3f);
    ColLine_t_UpdateDirection_00414CD0(&line);
    return ColLine_t_TestAll_004D63A0(&line, 0x247000, 1, 1, 0, 0) != 0;
}

// Notices when the ped has stopped getting anywhere and then looks for another path. Returns 1
// while it is held up (states 3 and 4, or no other path has been found just now).
// @fn 0x0049F800 eax(ecx)
extern "C" int32_t CNavTactics_UpdateObstacleAvoidance_0049F800(CNavTactics* self)
{
    CMobileNavPoint* lastPoint = &self->mobilePoints[0];
    CMobileNavPoint* waitPoint = &self->mobilePoints[1];
    CMobileNavPoint* current = CurrentPoint(self);

    if (g_CutsceneRunning_0078D584 || !(OwnPed(self)->flags & 0x11) || !(self->m_moveDist > 0.0f) ||
        self->m_moveDist < 0.5f) {
        AvoidanceTime(self) = -1.0f;
        CopyPoint(lastPoint, current);
        lastPoint->velocity.x = current->velocity.x;
        lastPoint->velocity.y = current->velocity.y;
        lastPoint->velocity.z = current->velocity.z;
        lastPoint->velocityW = current->velocityW;
        self->avoidanceState = AVOID_MOVING;
        waitPoint->reference = nullptr;
        waitPoint->type = NAVPOINT_NONE;
        return 0;
    }

    float minDistance = 0.25f;  // less than this since the last look counts as standing still
    if (!IsWalkingFreely(self)) {
        self->avoidanceState = AVOID_START;
    } else if (CPedMotion_IsRunning_004755C0(OwnPed(self)->motion)) {
        minDistance = 0.4f;
    }

    if (ForceRepath(self)) {
        ForceRepath(self) = 0;
        self->avoidanceState = AVOID_REPATH;
    } else if (!MoveLine(self)->blockedByPed &&
               (!MoveLine(self)->blocked || !ShouldTestMoveLine(self) || CNavTactics_IsDirectMoveMode_00401B20(self))) {
        BlockedFrames(self) = 0;
    } else {
        // Only where the way is not steep: count how long something is in it.
        float slope = CNavigation_GetMoveDir_00475620(self)->y;
        ClampFloat_004202B0(&slope, -1.0f, 1.0f);
        float degrees = (float)(ArcSin_0049AA50(slope) * 180.0 / 3.1415927410125732);
        if ((float)fabs(degrees) < 10.0f && IsWayFromNodeBlocked(self)) {
            BlockedFrames(self)++;
        }
    }
    if (BlockedFrames(self) > MAX_BLOCKED_FRAMES) {
        self->avoidanceState = AVOID_REPATH;
    }

    Vec4 moved;
    switch (self->avoidanceState) {
    case AVOID_START:
        AvoidanceTime(self) = -1.0f;
        CMobileNavPoint_operatorAssign_0049AA90(lastPoint, current);
        self->avoidanceState = AVOID_MOVING;
        waitPoint->type = NAVPOINT_NONE;
        waitPoint->reference = nullptr;
        break;

    case AVOID_MOVING:
        Vec3Sub_00415CA0(&moved, &lastPoint->m_pos, &current->m_pos);
        if (minDistance > Vec3_Length_0060DA40(&moved)) {
            AvoidanceTime(self) = (float)(GetGameTimeSeconds_00414DA0() + 0.5);
            CMobileNavPoint_operatorAssign_0049AA90(waitPoint, current);
            self->avoidanceState = AVOID_WAITING;
        }
        break;

    case AVOID_WAITING:
        Vec3Sub_00415CA0(&moved, &waitPoint->m_pos, &current->m_pos);
        if (minDistance < Vec3_Length_0060DA40(&moved)) {
            self->avoidanceState = AVOID_START;
        } else {
            float endTime = AvoidanceTime(self);
            if (GetGameTimeSeconds_00414DA0() > endTime) {
                self->avoidanceState = AVOID_REPATH;
            }
        }
        break;

    case AVOID_REPATH: {
        if (BlockedFrames(self) > MAX_BLOCKED_FRAMES) {
            BlockedFrames(self) = 0;
        }
        self->blockedCheckTime = 0.0f;
        CAutoPed* ped = OwnPed(self);
        if (AT(int32_t, ped->physics, 0x84) && CPedSpace_IsLineBlocked_004A2C00(ped->pedSpace, self->m_pCurrentNode)) {
            // The current node cannot be reached: choose it anew.
            CNavNode* oldNode = self->m_pCurrentNode;
            self->m_pCurrentNode = nullptr;
            bool anyLink = GetNodeFlags(self) != 0;
            CNavNodeFinder_t_UpdateNearestNode_004A0C80(NodeFinder(self), current, anyLink);
            if (self->m_pCurrentNode != oldNode) {
                CalculatePath(self);
                if (!self->m_isStuck) {
                    self->avoidanceState = AVOID_START;
                    self->blockedCheckTime = 0.0f;
                }
            }
        } else if ((void*)self->m_pCurrentNode == CNavigation_GetDestTarget_00475660(self)) {
            self->avoidanceState = AVOID_NO_PATH;
            self->m_isStuck = 1;
            return 1;
        }

        // Look for a path that does not leave the node in the present direction.
        PtrList_t_Clear_00605A80(&g_BlockedConnections_006EAF3C);
        GraphNode_t* node = (GraphNode_t*)self->m_pCurrentNode;
        GraphNode_t_BlockConnectionsInCone_0041B200(node, 2.0f, node, CNavigation_GetMoveDir_00475620(self), -0.175f,
                                                    &g_BlockedConnections_006EAF3C);
        CalculatePath(self);
        Graph_UnblockConnections_004382C0(&g_BlockedConnections_006EAF3C);
        PtrList_t_Clear_00605A80(&g_BlockedConnections_006EAF3C);
        if (self->m_isStuck) {
            self->avoidanceState = AVOID_NO_PATH;
            break;
        }
        self->m_isStuck = 0;
        double now = GetGameTimeSeconds_00414DA0();
        self->repathTime = (float)(now + (self->mode == 3 ? 2.0 : 7.0));
        self->avoidanceState = AVOID_START;
        break;
    }

    case AVOID_4:
        self->avoidanceState = AVOID_REPATH;
        break;

    case AVOID_NO_PATH:
        if (!self->m_isStuck) {
            self->blockedCheckTime = 0.0f;
            self->avoidanceState = AVOID_START;
        }
        break;
    }

    CMobileNavPoint_operatorAssign_0049AA90(lastPoint, current);
    return self->avoidanceState == AVOID_REPATH || self->avoidanceState == AVOID_4;
}

// Steps sideways around the target, 0.55 to the side the given direction points to. Returns 0, and
// stops the ped, when that direction leads neither way.
// @fn 0x004A00B0 eax(ecx,s0,s1)
extern "C" int32_t CNavTactics_StrafeAround_004A00B0(CNavTactics* self, const CNavPoint* target, const Vec4* wantedDirection)
{
    self->mode = NAVMODE_STRAFE;
    AT(int32_t, self, 0x448) = 0;
    self->m_isStuck = 0;
    PtrList_t_Clear_00605A80(PathNodes(self));
    PathCost(self) = 0;

    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, PositionOf(target), &self->m_posPos);
    if (!IsNearlyZero(toTarget)) {
        ScaleToUnit(&toTarget);
    }
    Vec4 direction = *wantedDirection;
    if (!IsNearlyZero(direction)) {
        ScaleToUnit(&direction);
    }

    Vec4 side;
    Vec3_Cross_0060D910(&side, &g_AxisY_006B3228, &toTarget);
    Vec3_Scale_0060D860(&side, &side, 0.55f);
    float sideways = Vec3_Dot_0060D8E0(&side, &direction);
    if (sideways < 0.01f && sideways > -0.01f) {
        StopMoving(self, nullptr);
        return 0;
    }

    Vec4 place = {0.0f, 0.0f, 0.0f, 0.0f};
    if (sideways < 0.0f) {
        Vec3_Sub_0060D830(&place, &self->m_posPos, &side);
    } else {
        Vec3_Add_0060D800(&place, &self->m_posPos, &side);
    }
    PointAtPosition(&self->targetPoint, &place);
    PointAtPosition(&self->finalPoint, &place);
    PointAtPosition(&self->movePoint, &place);
    CNavTactics_SetMoveDistance_0049E060(self, 1.3f);
    return 1;
}

// Adds up how far to move away from each listed ped (all hunters without a list) that is closer
// than the given distance, and finds the nearest of them. Returns whether there is one.
// @fn 0x004A0670 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CNavTactics_GetSeparationOffset_004A0670(CNavTactics* self, float distance, Vec4* offset,
                                                            CAutoPed** nearest, PtrList_t* peds)
{
    if (!peds) {
        peds = &g_Hunters_00758834;
    }
    Vec4 away = {0.0f, 0.0f, 0.0f, 0.0f};
    PtrList_t unusedList = {0, nullptr, nullptr, nullptr};  // never filled, only cleared at the end
    CNavPoint pedPoint;
    pedPoint.vtable = (void**)vt_CNavPoint_0063E214;
    pedPoint.m_pos = {0.0f, 0.0f, 0.0f};
    pedPoint.posW = 0.0f;
    pedPoint.type = NAVPOINT_NONE;
    pedPoint.reference = nullptr;

    float maxSquared = (float)((double)distance * distance);
    float nearestSquared = FLOAT_MAX;
    offset->w = 0.0f;
    offset->z = 0.0f;
    offset->y = 0.0f;
    offset->x = 0.0f;
    *nearest = nullptr;

    peds->cursor = peds->head;
    for (CAutoPed* ped = TakeNextPed(peds); ped; ped = TakeNextPed(peds)) {
        if (ped == self->ped) {
            continue;
        }
        CNavPoint_SetPed_0049D140(&pedPoint, ped);
        Vec3_Sub_0060D830(&away, &self->m_posPos, &pedPoint.m_pos);
        float squared = Vec3_LengthSquared_0060DA30(&away);
        if (!(maxSquared > squared)) {
            continue;
        }
        if (nearestSquared > squared) {
            nearestSquared = squared;
            *nearest = ped;
        }
        if (!IsNearlyZero(away)) {
            ScaleToUnit(&away);
        }
        float pedDistance = (float)sqrt(squared);
        Vec3_Scale_0060D860(&away, &away, (float)((double)distance - pedDistance));
        Vec3_Add_0060D800(offset, offset, &away);
    }

    int32_t found = *nearest != nullptr;
    PtrList_t_Clear_00605A80(&unusedList);
    return found;
}

static inline void ClearVisited(uint32_t level)
{
    for (uint32_t i = 0; i < g_NodeSearchCounts_006DEAE0[level]; i++) {
        g_NodeSearchLevels_006DE180[level][i].node->Visited = 0;
    }
}

// Walks outwards from the current node over open connections, up to maxSteps steps, and returns the
// node of the last level that lies best in the given direction (which gets normalised). Without
// any step this is the current node itself. A level has room for 100 nodes; that is not checked.
// @fn 0x004A08F0 eax(ecx,s0,s1)
extern "C" GraphNode_t* CNavNodeFinder_t_FindNodeInDirection_004A08F0(CNavNodeFinder_t* self, Vec4* direction, uint32_t maxSteps)
{
    GraphNode_t* start = (GraphNode_t*)self->currentNode;
    if (!Vec3IsZero_0041A300(direction)) {
        ScaleToUnit(direction);
    }

    uint32_t* counts = g_NodeSearchCounts_006DEAE0;
    counts[0] = 1;
    counts[1] = 0;
    counts[2] = 0;
    g_NodeSearchLevels_006DE180[0][0].node = start;
    g_NodeSearchLevels_006DE180[0][0].depth = 0;
    start->Visited = 1;

    uint32_t level = 0;
    uint32_t nextLevel = 1;
    uint32_t previousLevel = 2;
    uint32_t steps = 0;
    while (counts[level] != 0 && steps < maxSteps) {
        steps++;
        for (uint32_t i = 0; i < counts[level]; i++) {
            GraphNode_t* node = g_NodeSearchLevels_006DE180[level][i].node;
            for (uint32_t j = 0; j < node->NumConnections; j++) {
                if (!(GraphNode_t_GetConnection_0041A380(node, j)->Flags & CONNECTION_OPEN)) {
                    continue;
                }
                GraphNode_t* neighbour = (GraphNode_t*)GraphNode_t_GetConnection_0041A380(node, j)->Node;
                if (!neighbour->Visited) {
                    neighbour->Visited = 1;
                    NodeSearchEntry* entry = &g_NodeSearchLevels_006DE180[nextLevel][counts[nextLevel]];
                    entry->node = neighbour;
                    counts[nextLevel]++;
                    entry->depth = steps;
                }
            }
        }
        ClearVisited(previousLevel);
        counts[previousLevel] = 0;

        uint32_t finished = level;
        level = nextLevel;
        nextLevel = previousLevel;
        previousLevel = finished;
    }

    if (steps == 0) {
        ClearVisited(level);
        ClearVisited(previousLevel);
        return start;
    }

    if (counts[level] == 0) {  // nothing further out: use the level before
        uint32_t empty = level;
        level = previousLevel;
        previousLevel = empty;
    }

    GraphNode_t* best = nullptr;
    float bestCosine = -2.0f;
    Vec4 toNode = {0.0f, 0.0f, 0.0f, 0.0f};
    for (uint32_t i = 0; i < counts[level]; i++) {
        GraphNode_t* node = g_NodeSearchLevels_006DE180[level][i].node;
        node->Visited = 0;
        Vec3_Sub_0060D830(&toNode, node, start);
        if (IsNearlyZero(toNode)) {
            continue;
        }
        ScaleToUnit(&toNode);
        float cosine = Vec3_Dot_0060D8E0(&toNode, direction);
        if (bestCosine < cosine) {
            bestCosine = cosine;
            best = node;
        }
    }
    ClearVisited(previousLevel);
    return best;
}

// Looks through the whole graph for the node nearest to the finder's position.
static inline void FindNodeFromScratch(CNavNodeFinder_t* self, bool anyLink)
{
    CNavPoint* position = &AT(CNavPoint, self, 0x10);
    if (g_RestartNodeSearch_006EAFF8) {
        self->currentNode = nullptr;
        CNavNodeFinder_t_UpdateNearestNode_004A0C80(self, position, anyLink);
    }
    GraphNode_t* node = Graph_FindNearestNode_00419B70(&position->m_pos);
    self->currentNode = node;
    AT(void*, self, 0x30) = node;
}

// Takes over a new position and moves on to the node nearest to it. After more than 1 m the list
// of nodes around it is made again. Always returns 1.
// @fn 0x004A0C80 eax(ecx,s0,s1:b)
extern "C" int32_t CNavNodeFinder_t_UpdateNearestNode_004A0C80(CNavNodeFinder_t* self, const CNavPoint* point, bool anyLink)
{
    CNavPoint* position = &AT(CNavPoint, self, 0x10);
    CopyPoint(position, point);

    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, &position->m_pos, &self->bestPosition);
    float distance = Vec3_Length_0060DA40(&moved);
    self->bestDistance = distance;

    if (!self->currentNode) {
        FindNodeFromScratch(self, anyLink);
        return 1;
    }

    if (distance > 1.0f) {
        CNavNodeFinder_t_GatherNodesInRadius_004A0A90(self, (GraphNode_t*)self->currentNode, &position->m_pos, 5.2f);
        ClearVisitedNodes_004A0C30();
        self->bestPosition = position->m_pos;
        AT(float, self, 0xC) = position->posW;
        self->gatherTime = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    }

    void* oldNode = self->currentNode;
    CNavNodeFinder_t_WalkToNearestNode_004A0960(self, anyLink);
    if (!self->currentNode) {
        FindNodeFromScratch(self, anyLink);
    } else if (self->currentNode != oldNode) {
        AT(void*, self, 0x30) = self->currentNode;
    }
    return 1;
}
