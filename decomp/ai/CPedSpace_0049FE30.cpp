// How an AI ped sees the ground around it: CPedSpace (nearby peds and navigation nodes, sweeps
// against other peds), the search for the nearest navigation node, and a few of the navigation
// tactics and squad functions that use them.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CFormationPoint.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"

// std::vector as MSVC 2005 lays it out.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Checked iterator of the same library.
template <class T> struct StdVectorIterator {
    void* container;
    T* position;
};

enum {
    NAVPOINT_POSITION = 3,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};
enum { NAVMODE_BACK_AWAY = 5 };
enum { CLASS_PLAYER = 0x20F, CLASS_USEABLE = 0x20001 };
enum { ACTSTATE_DEAD = 0x1B };         // dead peds are never in the way
enum { MAX_NEARBY_NODES = 16 };

static const float NO_LIMIT = 3.4028234663852886e+38f;
static const float NEARLY_ZERO = 9.999999747378752e-06f;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CMobileNavPoint_0065939C[];
extern uint8_t vt_CNavTactics_00659434[];
extern uint8_t vt_CPedSpace_006594D4[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_DarkLightThreshold_00693878;
extern PtrList_t g_DarkNodes_006DE160;
extern PtrList_t g_VisitedNavNodes_006EAFE8;
extern PtrList_t g_Hunters_00758834;
extern CPlayer* g_Player_00789490;

void _invalid_parameter_noinfo_00618954();
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Length_0060DA40(const void* v);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);
void* Vec3ScaleAssign_00414C60(void* self, float scale);
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
float FloatMin_00489140(float a, float b);
void Matrix_SetIdentity_0057E390(void* self);

void PtrList_t_Clear_00605A80(PtrList_t* self);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);

PedSpaceTriangle_t* MovePedSpaceTriangles_007CFF80(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                  PedSpaceTriangle_t* dest);
CSphere_t* MoveSpheres_007CFFE0(const CSphere_t* first, const CSphere_t* last, CSphere_t* dest);
void* VectorEraseRange_005C2470(void* self, void* result, void* firstContainer, void* first, void* lastContainer, void* last);
void VectorPushBack4_004ACA20(void* self, const void* value);

void* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const void* centre, float radius);

GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, uint32_t index);

void* CNavigation_CNavigation_0049BDB0(CNavigation* self);
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node);
void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
void CNavTactics_SetMoveDistance_0049E060(CNavTactics* self, float distance);

CPed* CSquadController_GetLinkedSlotPed_004A0F00(CSquadController* self);
void* CAutoPed_GetSquad_00428552(CAutoPed* self);
void CSquad_Rebuild_004A14B0(CSquad* self, int32_t forceSort);

int32_t CPedSpace_SweepSphereVsSphere_004A24B0(const void* moving, const Vec4* movement, const SearchSphere_t* other,
                                             void* nearest, void* hitPoint, void* hitNormal);
int32_t CPedSpace_IsNodeSearchValid_004A1830(CPedSpace* self);
void CPedSpace_ClassifyNodes_004A5190(CPedSpace* self, const void* viewpoint);
int32_t CPedSpace_GetNodeDepthA_007CFDA0(CPedSpace* self, uint32_t index);
void* CPedSpace_GetNodeA_007CFE00(CPedSpace* self, uint32_t index);
int32_t CPedSpace_GetNodeDepthB_007CFE60(CPedSpace* self, uint32_t index);
void* CPedSpace_GetNodeB_00492BB0(CPedSpace* self, uint32_t index);
}
// @abi 0x00618954 void()
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00414C60 eax(ecx,s0)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x00489140 st0(s0,s1)
// @abi 0x0057E390 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x007CFF80 eax(s0,s1,s2)
// @abi 0x007CFFE0 eax(s0,s1,s2)
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x004ACA20 void(ecx,s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D7D00 eax(s0,s1)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x0049BDB0 eax(ecx)
// @abi 0x00476DB0 eax(ecx,s0)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049E060 void(ecx,s0)
// @abi 0x004A0F00 eax(ecx)
// @abi 0x00428552 eax(ecx)
// @abi 0x004A14B0 void(ecx,s0)
// @abi 0x004A24B0 eax(s0,s1,s2,s3,s4,s5)
// @abi 0x004A1830 eax(ecx)
// @abi 0x004A5190 void(ecx,s0)
// @abi 0x007CFDA0 eax(ecx,s0)
// @abi 0x007CFE00 eax(ecx,s0)
// @abi 0x007CFE60 eax(ecx,s0)
// @abi 0x00492BB0 eax(ecx,s0)

// The AI clock in seconds.
static inline float AiTimeSeconds()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

static inline float Abs(float value) { return __builtin_fabsf(value); }

static inline bool IsPlayerClass(const CEntity* entity) { return (entity->classFlags & CLASS_PLAYER) == CLASS_PLAYER; }

static inline CNavigation* NavigationOf(const void* ped) { return (CNavigation*)((CAutoPed*)ped)->navigation; }

// Position (four floats) of the entity's root frame.
static inline Vec4* FramePosition(const CEntity* entity)
{
    Clump_t* clump = (Clump_t*)entity->clump;
    return (Vec4*)&clump->rootFrame->local.m[3];
}

// Starts a walk over the list with its own cursor; returns the first item, null for an empty list.
static inline void* FirstItem(PtrList_t* list)
{
    PtrListNode_t* node = list->head;
    list->cursor = node;
    if (!node) {
        return nullptr;
    }
    void* item = node->data;
    list->cursor = node->next;
    return item;
}

static inline void* NextItem(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* item = node->data;
    list->cursor = node->next;
    return item;
}

template <class T> static inline bool IsInRange(const StdVector<T>* vector, uint32_t index)
{
    return vector->first && index < (uint32_t)(vector->last - vector->first);
}

// vector::operator[] with the library's range check.
template <class T> static inline T CheckedAt(const StdVector<T>* vector, uint32_t index)
{
    if (!IsInRange(vector, index)) {
        _invalid_parameter_noinfo_00618954();
    }
    return vector->first[index];
}

// vector::end() and vector::begin() with the library's checks, in the order erase(begin, end) needs.
template <class T> static inline T* CheckedEnd(const StdVector<T>* vector)
{
    T* last = vector->last;
    if (vector->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    return last;
}
template <class T> static inline T* CheckedBegin(const StdVector<T>* vector)
{
    T* first = vector->first;
    if (first > vector->last) {
        _invalid_parameter_noinfo_00618954();
    }
    return first;
}

// Empties a vector of words.
static inline void ClearWordVector(StdVector<void*>* vector)
{
    void** last = CheckedEnd(vector);
    void** first = CheckedBegin(vector);
    StdVectorIterator<void*> result;
    VectorEraseRange_005C2470(vector, &result, vector, first, vector, last);
}

template <class T> static inline void ResetVector(StdVector<T>* vector)
{
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
}

template <class T> static inline void FreeVector(StdVector<T>* vector)
{
    if (vector->first) {
        Mem_Free_00580EF0(vector->first);
    }
    ResetVector(vector);
}

static inline StdVector<PedSpaceTriangle_t>* TriangleVector(CPedSpace* self) { return &AT(StdVector<PedSpaceTriangle_t>, self, 0x8); }
static inline StdVector<CSphere_t>* SphereVector(CPedSpace* self) { return &AT(StdVector<CSphere_t>, self, 0x18); }
static inline StdVector<PedSpaceTriangle_t>* TriangleVector28(CPedSpace* self) { return &AT(StdVector<PedSpaceTriangle_t>, self, 0x28); }
static inline StdVector<void*>* EntityVector(CPedSpace* self) { return &AT(StdVector<void*>, self, 0x38); }
static inline StdVector<void*>* PedVector(CPedSpace* self) { return &AT(StdVector<void*>, self, 0x48); }
static inline StdVector<int32_t>* NodeListB(CPedSpace* self) { return &AT(StdVector<int32_t>, self, 0x64); }
static inline StdVector<int32_t>* NodeListA(CPedSpace* self) { return &AT(StdVector<int32_t>, self, 0x74); }

// ---- CNavNodeFinder_t: the nodes around a ped, embedded in CNavigation at +4 ----

static inline CNavNodeFinder_t* NodeFinder(CNavigation* navigation) { return &AT(CNavNodeFinder_t, navigation, 0x4); }
static inline GraphNode_t** FoundNodes(CNavNodeFinder_t* finder) { return &AT(GraphNode_t*, finder, 0x40); }
// How many links each found node is away from the first one.
static inline uint32_t* FoundDepths(CNavNodeFinder_t* finder) { return &AT(uint32_t, finder, 0x80); }
static inline uint32_t& NumFound(CNavNodeFinder_t* finder) { return AT(uint32_t, finder, 0xC0); }
static inline uint32_t& MaxFoundDepth(CNavNodeFinder_t* finder) { return AT(uint32_t, finder, 0xC4); }

// Goes from the current node to whichever neighbour is nearer to the finder's position (and
// within 5 m) until none is; forgets the node when it ends up more than 5 m away.
// Without anyLink, links with no flags set are not used.
// @fn 0x004A0960 void(ecx,s0:b)
extern "C" void CNavNodeFinder_t_WalkToNearestNode_004A0960(CNavNodeFinder_t* self, bool anyLink)
{
    const void* position = &AT(Vec4, self, 0x14);
    for (;;) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, position, self->currentNode);
        float nearestDistanceSq = Vec3_LengthSquared_0060DA30(&offset);
        GraphNode_t* nearest = (GraphNode_t*)self->currentNode;

        for (uint32_t i = 0; i < ((GraphNode_t*)self->currentNode)->NumConnections; i++) {
            GraphConnection_t* link = GraphNode_t_GetConnection_0041A380((GraphNode_t*)self->currentNode, i);
            if (!anyLink && link->Flags == 0) {
                continue;
            }
            GraphNode_t* neighbour = (GraphNode_t*)link->Node;
            Vec4 neighbourOffset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&neighbourOffset, position, neighbour);
            float distanceSq = Vec3_LengthSquared_0060DA30(&neighbourOffset);
            if (distanceSq < 25.0f && nearestDistanceSq > distanceSq) {
                nearestDistanceSq = distanceSq;
                nearest = neighbour;
            }
        }
        if (nearest == self->currentNode) {
            break;
        }
        self->currentNode = nearest;
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, position, self->currentNode);
    if (Vec3_LengthSquared_0060DA30(&offset) > 25.0f) {
        self->currentNode = nullptr;
    }
}

// Collects up to 16 nodes within the radius of the point, spreading out from the given node along
// the links, with the number of links to each. Only the player may use links without flag 1.
// Every node that was looked at is marked and put on the visited list.
// @fn 0x004A0A90 void(ecx,s0,s1,s2)
extern "C" void CNavNodeFinder_t_GatherNodesInRadius_004A0A90(CNavNodeFinder_t* self, GraphNode_t* start, const Vec4* point,
                                                            float radius)
{
    float radiusSq = radius * radius;
    PtrList_t_Clear_00605A80(&g_VisitedNavNodes_006EAFE8);

    GraphNode_t** nodes = FoundNodes(self);
    uint32_t* depths = FoundDepths(self);
    nodes[0] = start;
    depths[0] = 0;
    NumFound(self) = 1;
    start->Visited = 1;
    PtrList_t_PushFront_00556F10(&g_VisitedNavNodes_006EAFE8, start);
    MaxFoundDepth(self) = 0;
    bool isPlayer = AT(CEntity*, self, 0x28)->classFlags == CLASS_PLAYER;

    for (uint32_t i = 0; i < NumFound(self); i++) {
        GraphNode_t* from = nodes[i];
        uint32_t depth = depths[i];
        for (uint32_t j = 0; j < from->NumConnections; j++) {
            if (NumFound(self) == MAX_NEARBY_NODES) {
                break;
            }
            GraphConnection_t* link = GraphNode_t_GetConnection_0041A380(from, j);
            GraphNode_t* node = (GraphNode_t*)link->Node;
            if (node->Visited || (!isPlayer && !(link->Flags & 1))) {
                continue;
            }
            node->Visited = 1;
            PtrList_t_PushFront_00556F10(&g_VisitedNavNodes_006EAFE8, node);

            Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&offset, point, node);
            if (radiusSq > Vec3_LengthSquared_0060DA30(&offset)) {
                nodes[NumFound(self)] = node;
                depths[NumFound(self)] = depth + 1;
                if (depths[NumFound(self)] > MaxFoundDepth(self)) {
                    MaxFoundDepth(self) = depths[NumFound(self)];
                }
                NumFound(self)++;
                node->Visited = 1;
            }
        }
    }
}

// ---- CNavTactics ----

// Moves away from the target until the ped is the arrive radius plus the distance from it;
// farther away than that already, it stops (virtual at +0x10).
// @fn 0x0049FE30 void(ecx,s0,s1)
extern "C" void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const Vec4* target, float distance)
{
    self->mode = NAVMODE_BACK_AWAY;
    AT(int32_t, self, 0x448) = 0;
    self->m_isStuck = 0;

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->m_posPos, target);
    float currentDistance = Vec3_Length_0060DA40(&offset);
    float wantedDistance = self->arriveRadius + distance;
    PtrList_t_Clear_00605A80(&AT(PtrList_t, self, 0x2B0));
    AT(int32_t, self, 0x2D0) = 0;

    if (wantedDistance < currentDistance) {
        CallThis<void>(VFUNC(self, 0x10), self, 0);
        return;
    }

    if (!(Abs(offset.x) <= NEARLY_ZERO) || !(Abs(offset.y) <= NEARLY_ZERO) || !(Abs(offset.z) <= NEARLY_ZERO)) {
        Vec3_Scale_0060D860(&offset, &offset, (float)(1.0 / Vec3_Length_0060DA40(&offset)));
    }
    Vec3_Scale_0060D860(&offset, &offset, wantedDistance);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, target, &offset);

    CNavPoint goal;
    goal.vtable = (void**)vt_CNavPoint_0063E214;
    goal.m_pos.x = position.x;
    goal.m_pos.y = position.y;
    goal.m_pos.z = position.z;
    goal.posW = 0.0f;
    goal.type = NAVPOINT_POSITION;
    goal.reference = &position;
    AT(int32_t, self, 0x448) = 0;
    CNavPoint_operatorAssign_0049CF00(&self->targetPoint, &goal);
    CNavPoint_operatorAssign_0049CF00(&self->finalPoint, &goal);
    CNavPoint_operatorAssign_0049CF00(&self->movePoint, &goal);
    CNavTactics_SetMoveDistance_0049E060(self, 0.75f);
}

static inline void InitNavPoint(CNavPoint* point, void* vtable)
{
    point->vtable = (void**)vtable;
    point->m_pos.x = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.z = 0.0f;
    point->posW = 0.0f;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// lastChaseTime (+0x444) is left as it was, as in the original.
// @fn 0x004A03C0 eax(ecx,s0)
extern "C" CNavTactics* CNavTactics_CNavTactics_004A03C0(CNavTactics* self, void* ped)
{
    CNavigation_CNavigation_0049BDB0(self);
    self->vtable = (void**)vt_CNavTactics_00659434;
    InitNavPoint(&self->point330, vt_CNavPoint_0063E214);
    for (int32_t i = 0; i < 5; i++) {
        CMobileNavPoint* point = &self->mobilePoints[i];
        InitNavPoint(point, vt_CMobileNavPoint_0065939C);
        point->velocity.x = 0.0f;
        point->velocity.y = 0.0f;
        point->velocity.z = 0.0f;
        point->velocityW = 0.0f;
    }
    self->mode = 0;
    AT(float, self, 0x430) = 0.0f;
    AT(int32_t, self, 0x438) = 0;
    self->nextInterceptTime = 0.0f;
    AT(int32_t, self, 0x448) = 0;
    AT(int32_t, self, 0x44C) = 0;
    self->interceptTime = 0.0f;
    AT(int32_t, self, 0x450) = 0;
    AT(int32_t, self, 0x454) = 0;
    self->avoidanceState = 1;
    self->ped = ped;
    return self;
}

// ---- Squads ----

// Is the formation place less than 5 m from the leader, and on the far side of the leader from
// where the ped in the linked slot is heading?
// @fn 0x004A0F40 eax(ecx)
extern "C" int32_t CSquadController_IsInFormationPosition_004A0F40(CSquadController* self)
{
    CNavigation* leaderNavigation = NavigationOf(((CSquad*)self->ownSquad)->leader);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->formationPoint.m_pos, &leaderNavigation->m_posPos);
    float distance = Vec3_Length_0060DA40(&offset);

    CNavigation* linkedNavigation = NavigationOf(CSquadController_GetLinkedSlotPed_004A0F00(self));
    const Vec3* direction = nullptr;
    if (linkedNavigation->m_moveDist > 0.0f) {
        direction = &linkedNavigation->m_moveDir;
    }
    if (distance < 5.0f && direction && Vec3_Dot_0060D8E0(&offset, direction) < 0.0f) {
        return 1;
    }
    return 0;
}

// Sends the ped back to its own squad.
static inline void ReturnToOwnSquad(void* ped)
{
    CSquadController* controller = (CSquadController*)((CAutoPed*)ped)->squadController;
    controller->squad = controller->ownSquad;
}

// Takes the ped out of the squad. When it is the leader, everybody else goes back to their own
// squad and the leader stays as the only member.
// @fn 0x004A1560 eax(ecx,s0)
extern "C" int32_t CSquad_RemoveMember_004A1560(CSquad* self, CAutoPed* ped)
{
    if (self->leader == ped) {
        self->dirty = 1;
        self->sortedMembers[0] = ped;
        for (void* member = FirstItem(&self->sortedList); member; member = NextItem(&self->sortedList)) {
            ReturnToOwnSquad(member);
        }
        for (void* member = FirstItem(&self->members); member; member = NextItem(&self->members)) {
            ReturnToOwnSquad(member);
        }
        PtrList_t_Clear_00605A80(&self->sortedList);
        PtrList_t_Clear_00605A80(&self->members);
        PtrList_t_PushFront_00556F10(&self->members, ped);
    } else {
        PtrList_t_RemoveData_005F4450(&self->members, ped);
    }
    ReturnToOwnSquad(ped);
    CSquad_Rebuild_004A14B0(self, 1);
    return 1;
}

// ---- CPedSpace ----

// @fn 0x004A4E20 eax(ecx,s0)
extern "C" CPedSpace* CPedSpace_CPedSpace_004A4E20(CPedSpace* self, CEntity* ped)
{
    self->vtable = (void**)vt_CPedSpace_006594D4;
    ResetVector(TriangleVector(self));
    ResetVector(SphereVector(self));
    ResetVector(TriangleVector28(self));
    ResetVector(EntityVector(self));
    ResetVector(PedVector(self));
    AT(float, self, 0x5C) = 0.0f;
    AT(void*, self, 0x60) = nullptr;
    ResetVector(NodeListB(self));
    ResetVector(NodeListA(self));
    self->nodeSearchDistance = 0.0f;
    for (int32_t i = 0; i < 6; i++) {
        ColResult_t_Constructor_004DEB10(&AT(ColResult_t, self, 0x88 + i * 0x54));
    }

    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, self, 0x280) = zero;
    AT(Vec4, self, 0x290) = zero;
    AT(Vec4, self, 0x2AC) = zero;
    self->ped = ped;
    AT(int32_t, self, 0x2BC) = 0;
    AT(int32_t, self, 0x2C0) = 1;
    AT(Vec4, self, 0x2C8) = zero;  // centre
    AT(Vec4, self, 0x2D8) = zero;  // position
    AT(int32_t, self, 0x2F0) = 0;
    self->isPlayer = IsPlayerClass(ped);

    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        for (int32_t row = 0; row < 4; row++) {
            for (int32_t column = 0; column < 4; column++) {
                matrix->m[row][column] = 0.0f;
            }
        }
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    self->matrix = matrix;
    Matrix_SetIdentity_0057E390(matrix);
    return self;
}

// @fn 0x007D0270 void(ecx)
extern "C" void CPedSpace_Destructor_CPedSpace_007D0270(CPedSpace* self)
{
    self->vtable = (void**)vt_CPedSpace_006594D4;
    if (self->matrix) {
        Mem_Free_00580EF0(self->matrix);
    }
    FreeVector(NodeListA(self));
    FreeVector(NodeListB(self));
    FreeVector(PedVector(self));
    FreeVector(EntityVector(self));
    FreeVector(TriangleVector28(self));
    FreeVector(SphereVector(self));
    FreeVector(TriangleVector(self));
}

static inline void ClearTriangles(StdVector<PedSpaceTriangle_t>* triangles)
{
    PedSpaceTriangle_t* last = CheckedEnd(triangles);
    PedSpaceTriangle_t* first = CheckedBegin(triangles);
    if (first != last) {
        triangles->last = MovePedSpaceTriangles_007CFF80(last, triangles->last, first);
    }
}

// Empties the triangles, spheres and nearby entities; the memory is kept.
// @fn 0x007D03C0 void(ecx)
extern "C" void CPedSpace_ClearVectors_007D03C0(CPedSpace* self)
{
    ClearTriangles(TriangleVector28(self));
    ClearTriangles(TriangleVector(self));

    StdVector<CSphere_t>* spheres = SphereVector(self);
    CSphere_t* last = CheckedEnd(spheres);
    CSphere_t* first = CheckedBegin(spheres);
    if (first != last) {
        spheres->last = MoveSpheres_007CFFE0(last, spheres->last, first);
    }

    ClearWordVector(EntityVector(self));
}

// Lists the hunters, and the player, that are less than 10 m away.
// @fn 0x004A4FD0 void(ecx)
extern "C" void CPedSpace_UpdateNearbyPeds_004A4FD0(CPedSpace* self)
{
    PtrList_t* hunters = &g_Hunters_00758834;
    hunters->cursor = hunters->head;
    StdVector<void*>* peds = PedVector(self);
    ClearWordVector(peds);

    CPed* ped = (CPed*)self->ped;
    Vec4 position = *FramePosition(ped);
    Vec4 offset;
    void* nearby;
    while ((nearby = NextItem(hunters)) != nullptr) {
        CPed* hunter = (CPed*)nearby;
        if (hunter == ped || (hunter->flags & 0x800) || (hunter->flags & 6)) {
            continue;
        }
        offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &position, &hunter->lastPosition);
        if (Vec3_LengthSquared_0060DA30(&offset) < 100.0f) {
            VectorPushBack4_004ACA20(peds, &nearby);
        }
    }

    CPlayer* player = g_Player_00789490;
    if ((CPed*)player != ped) {
        offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &position, FramePosition(player));
        if (Vec3_LengthSquared_0060DA30(&offset) < 100.0f) {
            nearby = g_Player_00789490;
            VectorPushBack4_004ACA20(peds, &nearby);
        }
    }
    AT(float, self, 0x58) = AiTimeSeconds();
}

// The nearest entity around the ped that can be used and says so itself (virtual at +0x74, which
// also gives the distance).
// @fn 0x004A1D40 eax(s0)
extern "C" CEntity* FindNearestUsableEntity_004A1D40(CAutoPed* ped)
{
    StdVector<void*>* entities = EntityVector((CPedSpace*)ped->pedSpace);
    CEntity* nearest = nullptr;
    float nearestDistance = NO_LIMIT;
    float distance;
    for (uint32_t i = 0; IsInRange(entities, i); i++) {
        CEntity* entity = (CEntity*)CheckedAt(entities, i);
        if (!entity || (entity->classFlags & CLASS_USEABLE) != CLASS_USEABLE) {
            continue;
        }
        if (CallThis<int32_t>(VFUNC(entity, 0x74), entity, ped, &distance) && nearestDistance > distance) {
            nearestDistance = distance;
            nearest = entity;
        }
    }
    return nearest;
}

// The dark node nearest to the ped among those its navigation has gathered. The path, whose
// nodes do not count, may be null.
// @fn 0x004A1F10 eax(ecx,s0)
extern "C" GraphNode_t* CPedSpace_FindNearestNodeToPoint_004A1F10(CPedSpace* self, PtrList_t* path)
{
    CNavNodeFinder_t* finder = NodeFinder(NavigationOf(self->ped));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    GraphNode_t* nearest = nullptr;
    float nearestDistanceSq = NO_LIMIT;
    for (uint32_t i = 0; i < NumFound(finder); i++) {
        GraphNode_t* node = FoundNodes(finder)[i];
        if (path && CNavigation_IsNodeInPath_00476DB0(path, node)) {
            continue;
        }
        float light = node->ForceLit ? 1.0f : node->Light;
        if (g_DarkLightThreshold_00693878 > light) {
            Vec3_Sub_0060D830(&offset, node, &self->position);
            float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
            if (nearestDistanceSq > distanceSq) {
                nearestDistanceSq = distanceSq;
                nearest = node;
            }
        }
    }
    return nearest;
}

// The node of the dark node list nearest to the ped, within the radius and not on the path; the
// last answer is remembered at +0x60 and used when there is no search.
// The original searches while the clock is before the time at +0x5C, which it then moves half a
// second ahead; the comparison looks the wrong way round (?).
// @fn 0x004A2010 eax(ecx,s0,s1,s2)
extern "C" void* CPedSpace_FindNearestListedNode_004A2010(CPedSpace* self, int32_t search, float radius, PtrList_t* path)
{
    void*& remembered = AT(void*, self, 0x60);
    float now = AiTimeSeconds();
    if (now < AT(float, self, 0x5C) && search) {
        AT(float, self, 0x5C) = (float)((double)now + 0.5);
        float radiusSq = radius * radius;
        void* nearest = nullptr;
        float nearestDistanceSq = 0.0f;
        PtrList_t* nodes = &g_DarkNodes_006DE160;
        for (void* node = FirstItem(nodes); node; node = NextItem(nodes)) {
            if (CNavigation_IsNodeInPath_00476DB0(path, node)) {
                continue;
            }
            Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&offset, node, &self->position);
            float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
            if (!(radiusSq < distanceSq) && (!nearest || nearestDistanceSq > distanceSq)) {
                nearestDistanceSq = distanceSq;
                nearest = node;
            }
        }
        if (nearest) {
            remembered = nearest;
            return nearest;
        }
    }
    if (remembered && CNavigation_IsNodeInPath_00476DB0(path, remembered)) {
        remembered = nullptr;
    }
    return remembered;
}

// Does the moving sphere hit the other ped, given how that ped moves itself? Not tested are the
// ped itself, moving members of its own squad, dead peds, peds with flags 2 or 4, the ped it is walking to
// and the ped it follows in a formation. The last three arguments go through to the sphere test,
// which keeps the nearest hit in them.
// @fn 0x004A27A0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t CPedSpace_SweepVsPed_004A27A0(CPedSpace* self, const void* moving, const Vec4* movement, CAutoPed* other,
                                               void* nearest, void* hitPoint, void* hitNormal)
{
    if (other == self->ped) {
        return 0;
    }
    void* ownSquad = CAutoPed_GetSquad_00428552((CAutoPed*)self->ped);
    if (CAutoPed_GetSquad_00428552(other) == ownSquad && ((CPedMotion*)other->motion)->m_speed_34 != 0.0f) {
        return 0;
    }
    if (other->actState == ACTSTATE_DEAD || (other->flags & 6)) {
        return 0;
    }

    CNavigation* navigation = NavigationOf(self->ped);
    if (navigation->targetPoint.type == 0 && navigation->targetPoint.reference == other) {
        return 0;
    }
    if (navigation->finalPoint.type == NAVPOINT_FORMATION) {
        void* formationPoint = navigation->finalPoint.reference;
        if (AT(uint32_t, formationPoint, 0x24) != 0) {
            CSquad* squad = (CSquad*)CAutoPed_GetSquad_00428552((CAutoPed*)self->ped);
            int32_t slot = AT(int32_t, formationPoint, 0x34);
            if ((void*)squad->formation.slots[slot].ped_40 == other) {
                return 0;
            }
        }
    }

    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &NavigationOf(other)->m_posPos, 0.55f);

    Vec4 velocity = AT(Vec4, other, 0x344);
    Vec4 relativeMovement = {0.0f, 0.0f, 0.0f, 0.0f};
    if (Vec3IsZero_0041A300(&velocity)) {
        relativeMovement = *movement;
    } else {
        if (!IsPlayerClass(other)) {
            Vec3Normalise_0041A840(&velocity);
            Vec3ScaleAssign_00414C60(&velocity, FloatMin_00489140(3.0f, NavigationOf(other)->m_moveDist));
        }
        Vec4 difference;
        relativeMovement = *Vec3Sub_00415CA0(&difference, movement, &velocity);
    }
    return CPedSpace_SweepSphereVsSphere_004A24B0(moving, &relativeMovement, &sphere, nearest, hitPoint, hitNormal);
}

// Does a nearby ped stand in the line from the ped to the point? Dead peds and those with the given collision
// object do not count.
// @fn 0x004A2C70 eax(ecx,s0,s1)
extern "C" int32_t CPedSpace_IsLineBlockedByPed_004A2C70(CPedSpace* self, const Vec4* point, void* ignoredCollisionObject)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, FramePosition((CEntity*)self->ped), point);
    if (line.LengthSquared == 0.0f) {
        return 0;
    }

    ColSphere_t body;
    AT(Vec4, &body, 0x0) = {0.0f, 0.0f, 0.0f, 0.0f};
    body.radius = 0.0f;
    body.radiusSq = 0.0f;
    AT(Vec4, &body, 0x18) = {0.0f, 0.0f, 0.0f, 0.0f};
    StdVector<void*>* peds = PedVector(self);
    for (uint32_t i = 0; IsInRange(peds, i); i++) {
        CAutoPed* ped = (CAutoPed*)CheckedAt(peds, i);
        if (ped->collisionObject == ignoredCollisionObject || ped->actState == ACTSTATE_DEAD) {
            continue;
        }
        AT(Vec4, &body, 0x0) = *FramePosition(ped);
        body.centre.y += 1.0f;
        body.radius = 0.65f;
        body.radiusSq = 0.42249995470046997f;
        if (Line_TestSphere_004D7D00(&line, &body)) {
            return 1;
        }
    }
    return 0;
}

// ---- Searches in the two lists of classified nodes (A at +0x74, B at +0x64) ----
//
// Each list holds indices into the nodes the navigation has gathered, in order of their number of
// links from the ped's own node. The searches take the best node of the lowest number of links
// at which any node will do. Nodes on the path (which may be null) do not count.

enum NodeList { NODE_LIST_A, NODE_LIST_B };

template <NodeList list> static inline bool HasNode(CPedSpace* self, uint32_t index)
{
    return IsInRange(list == NODE_LIST_A ? NodeListA(self) : NodeListB(self), index);
}
template <NodeList list> static inline uint32_t NodeDepth(CPedSpace* self, uint32_t index)
{
    return list == NODE_LIST_A ? CPedSpace_GetNodeDepthA_007CFDA0(self, index) : CPedSpace_GetNodeDepthB_007CFE60(self, index);
}
template <NodeList list> static inline void* NodeAt(CPedSpace* self, uint32_t index)
{
    return list == NODE_LIST_A ? CPedSpace_GetNodeA_007CFE00(self, index) : CPedSpace_GetNodeB_00492BB0(self, index);
}

// Makes the node lists again when they are out of date and a viewpoint is given.
static inline void RefreshNodeLists(CPedSpace* self, const void* viewpoint)
{
    if (!CPedSpace_IsNodeSearchValid_004A1830(self) && viewpoint) {
        CPedSpace_ClassifyNodes_004A5190(self, viewpoint);
    }
}

// The node that lies farthest from the point along the direction, more than minimum.
template <NodeList list>
static inline void* FindNodeInDirection(CPedSpace* self, void* direction, const void* viewpoint, const void* point,
                                      float minimum, PtrList_t* path)
{
    if (!Vec3IsZero_0041A300(direction)) {
        Vec3_Scale_0060D860(direction, direction, (float)(1.0 / Vec3_Length_0060DA40(direction)));
    }
    RefreshNodeLists(self, viewpoint);

    CNavNodeFinder_t* finder = NodeFinder(NavigationOf(self->ped));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    void* best = nullptr;
    uint32_t firstOfDepth = 0;
    for (uint32_t depth = 1; depth <= MaxFoundDepth(finder); depth++) {
        for (uint32_t i = firstOfDepth; HasNode<list>(self, i); i++) {
            if (NodeDepth<list>(self, i) != depth) {
                firstOfDepth = i;
                break;
            }
            if (path && CNavigation_IsNodeInPath_00476DB0(path, NodeAt<list>(self, i))) {
                continue;
            }
            Vec3_Sub_0060D830(&offset, NodeAt<list>(self, i), point);
            float along = Vec3_Dot_0060D8E0(&offset, direction);
            if (minimum < along) {
                best = NodeAt<list>(self, i);
                minimum = along;
            }
        }
        if (best) {
            return best;
        }
    }
    return nullptr;
}

// The node nearest to the point.
template <NodeList list>
static inline void* FindNearestNode(CPedSpace* self, const void* viewpoint, const void* point, PtrList_t* path)
{
    RefreshNodeLists(self, viewpoint);

    CNavNodeFinder_t* finder = NodeFinder(NavigationOf(self->ped));
    float nearestDistanceSq = NO_LIMIT;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    void* nearest = nullptr;
    uint32_t firstOfDepth = 0;
    for (uint32_t depth = 1; depth <= MaxFoundDepth(finder); depth++) {
        for (uint32_t i = firstOfDepth; HasNode<list>(self, i); i++) {
            if (NodeDepth<list>(self, i) != depth) {
                firstOfDepth = i;
                break;
            }
            if (path && CNavigation_IsNodeInPath_00476DB0(path, NodeAt<list>(self, i))) {
                continue;
            }
            Vec3_Sub_0060D830(&offset, NodeAt<list>(self, i), point);
            float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
            if (nearestDistanceSq > distanceSq) {
                nearest = NodeAt<list>(self, i);
                nearestDistanceSq = distanceSq;
            }
        }
        if (nearest) {
            return nearest;
        }
    }
    return nullptr;
}

// Normalises the caller's direction in place.
// @fn 0x004A5450 eax(ecx,s0,s1,s2,s3,s4)
extern "C" void* CPedSpace_FindNodeInDirectionA_004A5450(CPedSpace* self, void* direction, const void* viewpoint,
                                                       const void* point, float minimum, PtrList_t* path)
{
    return FindNodeInDirection<NODE_LIST_A>(self, direction, viewpoint, point, minimum, path);
}

// @fn 0x004A55C0 eax(ecx,s0,s1,s2)
extern "C" void* CPedSpace_FindNodeA_004A55C0(CPedSpace* self, const void* viewpoint, const void* point, PtrList_t* path)
{
    return FindNearestNode<NODE_LIST_A>(self, viewpoint, point, path);
}

// Normalises the caller's direction in place.
// @fn 0x004A5700 eax(ecx,s0,s1,s2,s3,s4)
extern "C" void* CPedSpace_FindNodeInDirectionB_004A5700(CPedSpace* self, void* direction, const void* viewpoint,
                                                       const void* point, float minimum, PtrList_t* path)
{
    return FindNodeInDirection<NODE_LIST_B>(self, direction, viewpoint, point, minimum, path);
}

// @fn 0x004A5870 eax(ecx,s0,s1,s2)
extern "C" void* CPedSpace_FindNodeB_004A5870(CPedSpace* self, const void* viewpoint, const void* point, PtrList_t* path)
{
    return FindNearestNode<NODE_LIST_B>(self, viewpoint, point, path);
}
