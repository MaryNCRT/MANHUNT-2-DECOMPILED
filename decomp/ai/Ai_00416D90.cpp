// The AI navigation graph in use: the A* path search, the searches that spread from node to
// node, and blocking connections around a danger. At the end, AI goals made from script goals.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_NodeQueue_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const uint32_t NO_COST = 0xFFFFFFFF;
static const int32_t GRID_SIZE = 32;
static const uint8_t NO_ENTITY_INDEX = 0x30;

enum GraphNodeSearchFlags : uint8_t {
    kNodeVisited = 1,
    kNodeQueued = 4,
};

enum GraphConnectionFlags : uint8_t {
    kConnectionOpenForward = 1,
    kConnectionOpenReverse = 2,
    kConnectionAnyBlocked = 0x1C,
};

enum AiSearchSpotFlags : uint16_t {
    kSpotDark = 1,
    kSpotObject = 2,
};

enum : uint32_t {
    kEntityRemoved = 2,   // CEntity::flags
    kTypeSearchable = 8,  // CTypeData::flags (?): objects the AI looks into or behind
};

// cAI_Goal_t::type
enum : uint32_t {
    GOAL_TYPE_1 = 1,  // the only one with a target node, a path direction and +74/+78
    GOAL_TYPE_4 = 4,  // refers to a second entity
};

// Remembers which two nodes a door or other object lies between.
struct GraphObjectConnection {
    int32_t objectId;
    GraphNode_t* from;
    GraphNode_t* to;
};
MH2_SIZE(GraphObjectConnection, 0xC);

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Checked iterator of the same library.
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

// Element of the path search's heap; the smallest total is on top.
struct PathCandidate {
    GraphNode_t* node;
    uint32_t total;  // cost + estimate
    uint32_t cost;
    float estimate;  // distance left to the end node
};
MH2_SIZE(PathCandidate, 0x10);

typedef StdVector<GraphNode_t*> NodeVector;

extern "C" {
extern uint8_t g_NumGraphObjectConnections_006DE0DE;
extern uint32_t g_NumGraphNodes_006DE0E4;
extern GraphNode_t* g_GraphNodes_006DE0EC;
extern GraphNode_t* g_GraphPathStartNode_006DE0F8;
extern GraphNode_t* g_GraphPathEndNode_006DE0FC;
extern float g_MaxStepDistanceSquared_006DE100;
extern uint32_t g_NumGraphAreas_006DE108;
extern GraphObjectConnection* g_GraphObjectConnections_006DE10C;
extern EntityList_t g_GraphGridBuckets_006DEAF0[GRID_SIZE * GRID_SIZE];  // lists of GraphNode_t*
extern CEntity** g_EntityInstances_00757520;
extern bool g_IsLevelStreamed_00789461;

void _invalid_parameter_noinfo_00618954();
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
int32_t Vec3IsZero_0041A300(const Vec3* self);
float Vec3Distance_0041AFE0(const Vec3* self, const Vec3* other);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);

void CEntity_SetLinkedWaypoints_004E22D0(CEntity* self, GraphNode_t* first, GraphNode_t* second);
void GraphNode_t_RemoveConnectionObjectId_0046BDB0(GraphNode_t* self, GraphNode_t* to, uint32_t objectId);
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
GraphConnection_t* GraphNode_t_FindConnectionTo_0041A390(GraphNode_t* self, GraphNode_t* to);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
word_t GraphConnection_t_GetCost_004152F0(GraphConnection_t* self);
void GraphConnection_t_Block_00415300(GraphConnection_t* self);
int32_t Graph_ClearSearchFlags_00422581();
void Graph_GetGridCell_0041A740(const void* position, int32_t* outX, int32_t* outZ);

cAI_NodeQueue_t* cAI_NodeQueue_t_Constructor_00428480(cAI_NodeQueue_t* self);
void cAI_NodeQueue_t_Init_007C6760(cAI_NodeQueue_t* self, uint16_t capacity);
void cAI_NodeQueue_t_Destructor_0045E440(cAI_NodeQueue_t* self);
int32_t SearchQueue_t_Push_004CFF80(void* self, void* item);
int32_t SearchQueue_t_Pop_004592D0(void* self, GraphNode_t** outItem);

AiSearchSpot_t* AiSearchSpot_t_Create_00414F20();
void AiSearchSpot_t_SetNode_00414E10(AiSearchSpot_t* self, GraphNode_t* node);
void AiSearchSpot_t_SetObject_00414E30(AiSearchSpot_t* self, void* object);
void AiSearchSpot_t_SetLight_00414E50(AiSearchSpot_t* self, float light);
void AiSearchSpot_t_SetFlags_00414E70(AiSearchSpot_t* self, uint16_t flags);
void cAI_UniqueIdManager_t_Shutdown_00435190(void* self);
void DeleteAISearchSpot_00449E80(AiSearchSpot_t* spot);

SortedArray_t* SortedArray_t_SortedArray_t_0041F150(SortedArray_t* self);
void SortedArray_t_Init_00446430(SortedArray_t* self, uint16_t capacity, int32_t descending);
void SortedArray_t_Term_00416750(SortedArray_t* self);
uint16_t SortedArray_t_GetCount_00415560(void* self);
void SortedArray_t_InsertFloatKey_00417DD0(SortedArray_t* self, GraphNode_t* value, float key);
int32_t SortedArray_t_PopFront_004CBB90(SortedArray_t* self, GraphNode_t** outValue);

PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

void vector_push_back_00419CE0(StdVector<PathCandidate>* self, const PathCandidate* value);
void push_heap_0041A64C(StdVector<PathCandidate>* firstContainer, PathCandidate* first,
                        StdVector<PathCandidate>* lastContainer, PathCandidate* last, word_t compare);
void _Adjust_heap_007A9C20(PathCandidate* first, int32_t hole, int32_t bottom, PathCandidate value, word_t compare);
void VectorPushBack4_004ACA20(NodeVector* self, GraphNode_t* const* value);
int32_t vector_size_0044B4B4(const NodeVector* self);
StdVectorIterator<GraphNode_t*>* VectorInsert4_007D0540(NodeVector* self, StdVectorIterator<GraphNode_t*>* result,
                                                        NodeVector* container, GraphNode_t** position,
                                                        GraphNode_t* const* value);
void EntityList_t_Reserve_007D8B50(EntityList_t* self, uint32_t count);
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);

word_t cAI_GoalDefinition_t_GetType_0045EC60(cAI_GoalDefinition_t* self);
void* cAI_GoalDefinition_t_GetTargetName_0045ECB0(cAI_GoalDefinition_t* self);
void* cAI_GoalDefinition_t_GetMemberName_0045ECE0(cAI_GoalDefinition_t* self);
void* cAI_GoalDefinition_t_GetName93_0045ED10(cAI_GoalDefinition_t* self);
word_t cAI_GoalDefinition_t_GetId_0045ED20(cAI_GoalDefinition_t* self);
// The next one and three more below are code the linker shares with other classes; the names are
// the other classes'.
void* InvStatusLayout_t_GetAmmoTextRect_00550730(void* self);  // here: the definition's name30
AITaskParams_t* AiRoutines_t_GetAnchorNode_0045EFF0(void* self);  // here: the definition's instructions
void CScriptVM_SetResult_005DA340(void* self, word_t value);  // here: sets the goal's memberId
void CEScriptManager_SetOnHunterEnterArea_005DF300(void* self, GraphNode_t* node);  // here: sets the goal's node

cAI_Goal_t* AIEntityManager_t_CreateGoal_0041D930(AIEntityManager_t* self, uint32_t goalType, const char* targetName);
uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_GetNodeAndPosition_007ACA10(AIEntityManager_t* self, const char* name, GraphNode_t** outNode,
                                                      Vec3** outPosition);
void cAI_Goal_t_SetField04_0045EB20(cAI_Goal_t* self, word_t id);
void cAI_Goal_t_SetFlag30_0045E970(cAI_Goal_t* self);
void cAI_Goal_t_SetPosition_0045EA20(cAI_Goal_t* self, const void* position);
word_t AiGoal_t_GetType_0046BAC0(void* self);
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
void CopyParamsToGoal_0041D9F0(cAI_Goal_t* goal, AITaskParams_t* params);
}
// @abi 0x00618954 void()
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041AFE0 st0(ecx,s0)
// @abi 0x00414A60 eax(ecx)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
// @abi 0x004E22D0 void(ecx,s0,s1)
// @abi 0x0046BDB0 void(ecx,s0,s1)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x0041A390 eax(ecx,s0)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x004152F0 eax(ecx)
// @abi 0x00415300 void(ecx)
// @abi 0x00422581 eax()
// @abi 0x0041A740 void(s0,s1,s2)
// @abi 0x00428480 eax(ecx)
// @abi 0x007C6760 void(ecx,s0:w)
// @abi 0x0045E440 void(ecx)
// @abi 0x004CFF80 eax(ecx,s0)
// @abi 0x004592D0 eax(ecx,s0)
// @abi 0x00414F20 eax()
// @abi 0x00414E10 void(ecx,s0)
// @abi 0x00414E30 void(ecx,s0)
// @abi 0x00414E50 void(ecx,s0)
// @abi 0x00414E70 void(ecx,s0:w)
// @abi 0x00435190 void(ecx)
// @abi 0x00449E80 void(s0)
// @abi 0x0041F150 eax(ecx)
// @abi 0x00446430 void(ecx,s0:w,s1)
// @abi 0x00416750 void(ecx)
// @abi 0x00415560 ax(ecx)
// @abi 0x00417DD0 void(ecx,s0,s1)
// @abi 0x004CBB90 eax(ecx,s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x00419CE0 void(ecx,s0)
// @abi 0x0041A64C void(s0,s1,s2,s3,s4)
// @abi 0x007A9C20 void(s0,s1,s2,s3:4,s7)
// @abi 0x004ACA20 void(ecx,s0)
// @abi 0x0044B4B4 eax(ecx)
// @abi 0x007D0540 eax(ecx,s0,s1,s2,s3)
// @abi 0x007D8B50 void(ecx,s0)
// @abi 0x007D8A30 eax(ecx)
// @abi 0x0045EC60 eax(ecx)
// @abi 0x0045ECB0 eax(ecx)
// @abi 0x0045ECE0 eax(ecx)
// @abi 0x0045ED10 eax(ecx)
// @abi 0x0045ED20 eax(ecx)
// @abi 0x00550730 eax(ecx)
// @abi 0x0045EFF0 eax(ecx)
// @abi 0x005DA340 void(ecx,s0)
// @abi 0x005DF300 void(ecx,s0)
// @abi 0x0041D930 eax(ecx,s0,s1)
// @abi 0x0041D890 al(ecx,s0)
// @abi 0x007ACA10 eax(ecx,s0,s1,s2)
// @abi 0x0045EB20 void(ecx,s0)
// @abi 0x0045E970 void(ecx)
// @abi 0x0045EA20 void(ecx,s0)
// @abi 0x0046BAC0 eax(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x0041D9F0 void(s0,s1)

static GraphConnection_t* Connection(GraphNode_t* node, uint32_t index)
{
    return (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(node, index);
}

static Vec4 Difference(const void* a, const void* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&result, a, b);
    return result;
}

// ---- Setting up ------------------------------------------------------------------------------------

// Drops every node onto the ground: a line from the node to 10 below it, and where it hits the
// node goes 1 above the hit. The original has this as a function of its own, 00415D70.
static void MoveNodesToGround()
{
    Vec4 below = {0.0f, 0.0f, 0.0f, 0.0f};
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);

    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++) {
        float hitDistance = NO_HIT_DISTANCE;
        AT(Vec4, &hit, 0x0) = {0.0f, 0.0f, 0.0f, 0.0f};   // point
        AT(Vec4, &hit, 0x10) = {0.0f, 0.0f, 0.0f, 0.0f};  // normal
        hit.distance = NO_HIT_DISTANCE;
        hit.queryShape = nullptr;
        hit.queryShapeType = 0;
        hit.hitShape = nullptr;
        hit.hitShapeType = 0;
        hit.entity = nullptr;
        hit.hitKind = 0;
        hit.noResponse = 0;
        hit.worldSector = nullptr;
        hit.triangleIndex = -1;
        hit.blocked = 0;
        hit.worldAtomic = nullptr;

        const Vec4* position = (const Vec4*)&g_GraphNodes_006DE0EC[i];
        below = *position;
        below.y = (float)(below.y - 10.0);
        AT(Vec4, &line, 0x0) = *position;  // Start
        AT(Vec4, &line, 0x10) = below;     // End
        Vec3_Sub_0060D830(&line.Delta, &line.End, &line.Start);
        line.LengthSquared = Vec3_LengthSquared_0060DA30(&line.Delta);
        line.Length = (float)sqrt(line.LengthSquared);
        if (line.Length > 0.0f) {
            Vec3_Scale_0060D860(&line.Direction, &line.Delta, (float)(1.0 / line.Length));
        }

        ColLine_t_FindClosestHit_004D6410(&line, 0xFBFFFFFE, &hit, &hitDistance);
        if (hit.hitShape) {
            Vec4 ground = AT(Vec4, &hit, 0x0);
            ground.y = (float)(ground.y + 1.0);
            *(Vec4*)&g_GraphNodes_006DE0EC[i] = ground;
        }
    }
}

// Tells every object recorded as lying between two nodes which nodes those are; an object that
// is gone is taken off their connections. Then frees the table and, in a level that is not
// streamed, moves the nodes to the ground.
// @fn 0x00416D90 void()
extern "C" void Graph_ApplyObjectConnections_00416D90()
{
    for (uint8_t i = 0; i < g_NumGraphObjectConnections_006DE0DE; i++) {
        GraphObjectConnection* connection = &g_GraphObjectConnections_006DE10C[i];
        CEntity* entity = g_EntityInstances_00757520[connection->objectId];
        if (entity) {
            CEntity_SetLinkedWaypoints_004E22D0(entity, connection->from, connection->to);
        } else {
            GraphNode_t_RemoveConnectionObjectId_0046BDB0(connection->from, connection->to, connection->objectId);
            GraphNode_t_RemoveConnectionObjectId_0046BDB0(connection->to, connection->from, connection->objectId);
        }
    }

    if (g_GraphObjectConnections_006DE10C) {
        Mem_Free_00580EF0(g_GraphObjectConnections_006DE10C);
        g_GraphObjectConnections_006DE10C = nullptr;
        g_NumGraphObjectConnections_006DE0DE = 0;
        if (!g_IsLevelStreamed_00789461) {
            MoveNodesToGround();
        }
    }
}

// ---- Searches that spread from a node ------------------------------------------------------------

// Hands a finished spot to the caller's queue, or deletes it when the queue is full.
static void QueueSpot(SearchQueue_t* spots, AiSearchSpot_t* spot)
{
    if (!SearchQueue_t_Push_004CFF80(spots, spot)) {
        cAI_UniqueIdManager_t_Shutdown_00435190(spot);  // marks it unused
        DeleteAISearchSpot_00449E80(spot);
    }
}

static bool IsSearchableObject(const CEntity* object)
{
    return (((const CTypeData*)object->typeData)->flags & kTypeSearchable) != 0;
}

// Collects places worth searching by spreading out from start over open connections: nodes
// darker than maxLight, and searchable objects at nodes and on connections. Stays within radius
// of position (-1: no limit) and inside one area (-1: all). Returns 1 when `spots` is not empty.
// @fn 0x00416E30 eax(s0,s1,s2,s3,s4,s5)
extern "C" int32_t Graph_CollectSearchSpots_00416E30(GraphNode_t* start, const void* position, float radius,
                                                     int32_t areaIndex, float maxLight, SearchQueue_t* spots)
{
    if (!start) {
        return 0;
    }
    if (areaIndex != -1 && (areaIndex < 0 || (uint32_t)areaIndex >= g_NumGraphAreas_006DE108)) {
        return 0;
    }
    if (radius == -1.0f && areaIndex == -1) {
        return 0;
    }
    if (!Graph_ClearSearchFlags_00422581()) {
        return 0;
    }

    float radiusSquared = 0.0f;
    if (radius != -1.0f) {
        radiusSquared = radius * radius;
    }

    cAI_NodeQueue_t open;
    cAI_NodeQueue_t_Constructor_00428480(&open);
    cAI_NodeQueue_t_Init_007C6760(&open, 48);
    start->SearchFlags |= kNodeQueued;
    SearchQueue_t_Push_004CFF80(&open, start);

    GraphNode_t* node = nullptr;
    while (SearchQueue_t_Pop_004592D0(&open, &node)) {
        node->SearchFlags &= ~kNodeQueued;
        node->SearchFlags |= kNodeVisited;

        bool foundObject = false;
        float light = node->ForceLit ? 1.0f : node->Light;
        bool isDark = maxLight > light;

        // The signed count is compared as unsigned: a negative one would run past the end.
        uint32_t numObjects = (uint32_t)(int32_t)node->NumObjectIds;
        for (uint32_t i = 0; i < numObjects; i++) {
            CEntity* object = g_EntityInstances_00757520[((const uint8_t*)node->ObjectIds)[i]];
            if (object && !(object->flags & kEntityRemoved) && IsSearchableObject(object)) {
                foundObject = true;
                AiSearchSpot_t* spot = AiSearchSpot_t_Create_00414F20();
                AiSearchSpot_t_SetNode_00414E10(spot, node);
                AiSearchSpot_t_SetObject_00414E30(spot, object);
                uint16_t flags = kSpotObject;
                if (isDark) {
                    AiSearchSpot_t_SetLight_00414E50(spot, light);
                    flags = kSpotObject | kSpotDark;
                }
                AiSearchSpot_t_SetFlags_00414E70(spot, flags);
                QueueSpot(spots, spot);
            }
        }

        if (isDark && !foundObject) {
            AiSearchSpot_t* spot = AiSearchSpot_t_Create_00414F20();
            AiSearchSpot_t_SetNode_00414E10(spot, node);
            AiSearchSpot_t_SetLight_00414E50(spot, light);
            AiSearchSpot_t_SetFlags_00414E70(spot, kSpotDark);
            QueueSpot(spots, spot);
        }

        uint32_t numConnections = node->NumConnections;
        for (uint32_t i = 0; i < numConnections; i++) {
            GraphConnection_t* connection = Connection(node, i);
            if (!(connection->Flags & kConnectionOpenForward)) {
                continue;
            }
            GraphNode_t* next = (GraphNode_t*)connection->Node;
            if (next->SearchFlags & kNodeVisited) {
                continue;
            }

            if (!(next->SearchFlags & kNodeQueued)) {
                if (areaIndex != -1 && next->AreaIndex != areaIndex) {
                    next->SearchFlags |= kNodeVisited;
                    continue;
                }
                if (radius != -1.0f) {
                    Vec4 offset = Difference(position, next);
                    if (radiusSquared < Vec3_LengthSquared_0060DA30(&offset)) {
                        next->SearchFlags |= kNodeVisited;
                        continue;
                    }
                }
                if (!(next->SearchFlags & kNodeQueued)) {
                    next->SearchFlags |= kNodeQueued;
                    SearchQueue_t_Push_004CFF80(&open, next);
                }
            }

            uint32_t numConnectionObjects = (uint32_t)(int32_t)connection->NumObjectIds;
            for (uint32_t j = 0; j < numConnectionObjects; j++) {
                const uint8_t* objectIds = AT(const uint8_t*, connection, 0xA);
                CEntity* object = g_EntityInstances_00757520[objectIds[j]];
                // Unlike above, a removed object is not left out.
                if (object && IsSearchableObject(object)) {
                    AiSearchSpot_t* spot = AiSearchSpot_t_Create_00414F20();
                    AiSearchSpot_t_SetNode_00414E10(spot, node);
                    AiSearchSpot_t_SetObject_00414E30(spot, object);
                    AiSearchSpot_t_SetFlags_00414E70(spot, kSpotObject);
                    QueueSpot(spots, spot);
                }
            }
        }
    }

    cAI_NodeQueue_t_Destructor_0045E440(&open);
    return SortedArray_t_GetCount_00415560(spots) != 0;  // shared code: the queue's count
}

// Looks for a lit node near a dark one: the nearest found that is at least 1.7 away from it.
// Goes no further from position than 6.5, or than the node itself is. Returns the node itself
// when it is lit already or there is no such node.
// @fn 0x00418160 eax(s0,s1)
extern "C" GraphNode_t* Graph_FindLitNodeAwayFrom_00418160(GraphNode_t* node, const void* position)
{
    if (!GraphNode_t_IsDark_0041A3D0(node)) {
        return node;
    }
    g_MaxStepDistanceSquared_006DE100 = 4096.0f;
    if (!Graph_ClearSearchFlags_00422581()) {
        return node;
    }

    SortedArray_t open;  // by squared distance to node
    SortedArray_t_SortedArray_t_0041F150(&open);
    SortedArray_t_Init_00446430(&open, 32, 0);
    node->SearchFlags |= kNodeVisited;
    SortedArray_t_InsertFloatKey_00417DD0(&open, node, 0.0f);

    Vec4 offset = Difference(position, node);
    float maxDistanceSquared = Vec3_LengthSquared_0060DA30(&offset);
    if (42.25f > maxDistanceSquared) {
        maxDistanceSquared = 42.25f;
    }

    GraphNode_t* result = node;
    while (SortedArray_t_GetCount_00415560(&open) != 0) {
        GraphNode_t* current = nullptr;
        SortedArray_t_PopFront_004CBB90(&open, &current);
        Vec4 away = Difference(node, current);
        if (Vec3_LengthSquared_0060DA30(&away) >= 2.89f && !GraphNode_t_IsDark_0041A3D0(current)) {
            result = current;
            break;
        }

        uint32_t numConnections = current->NumConnections;
        for (uint32_t i = 0; i < numConnections; i++) {
            if (!(Connection(current, i)->Flags & kConnectionOpenForward)) {
                continue;
            }
            GraphNode_t* next = (GraphNode_t*)Connection(current, i)->Node;
            if (!next || (next->SearchFlags & kNodeVisited)) {
                continue;
            }
            Vec4 toPosition = Difference(position, next);
            if (maxDistanceSquared < Vec3_LengthSquared_0060DA30(&toPosition)) {
                continue;
            }
            Vec4 toNode = Difference(node, next);
            float distanceSquared = Vec3_LengthSquared_0060DA30(&toNode);
            if (g_MaxStepDistanceSquared_006DE100 < distanceSquared) {
                continue;
            }
            SortedArray_t_InsertFloatKey_00417DD0(&open, next, distanceSquared);
            next->SearchFlags |= kNodeVisited;
        }
    }

    GraphNode_t* rest;
    while (SortedArray_t_PopFront_004CBB90(&open, &rest)) {
    }
    SortedArray_t_Term_00416750(&open);
    return result;
}

// ---- Path search -----------------------------------------------------------------------------------

// The heap's comparison object is empty; the original passes whatever is on its stack.
static const word_t COMPARE_CANDIDATES = 0;

// Adds a candidate to the heap (std::push_heap, with its iterator checks).
static void PushCandidate(StdVector<PathCandidate>* open, GraphNode_t* node, uint32_t cost)
{
    PathCandidate added;
    added.node = node;
    added.cost = cost;
    added.estimate = Vec3Distance_0041AFE0(&g_GraphPathEndNode_006DE0FC->Position, &node->Position);
    added.total = (uint32_t)(int64_t)added.estimate + cost;
    vector_push_back_00419CE0(open, &added);

    PathCandidate* last = open->last;
    if (open->first > open->last) {
        _invalid_parameter_noinfo_00618954();
    }
    PathCandidate* first = open->first;
    if (open->first > open->last) {
        _invalid_parameter_noinfo_00618954();
    }
    push_heap_0041A64C(open, first, open, last, COMPARE_CANDIDATES);
}

// Takes the top off the heap (std::pop_heap and pop_back, with their iterator checks).
static void PopCandidate(StdVector<PathCandidate>* open)
{
    PathCandidate* last = open->last;
    if (open->first > open->last) {
        _invalid_parameter_noinfo_00618954();
    }
    PathCandidate* first = open->first;
    if (open->first > open->last) {
        _invalid_parameter_noinfo_00618954();
    }
    if (last - first > 1) {
        PathCandidate value = last[-1];
        last[-1] = *first;
        _Adjust_heap_007A9C20(first, 0, (int32_t)(last - first) - 1, value, COMPARE_CANDIDATES);
    }
    if (open->first && open->last - open->first != 0) {
        open->last--;
    }
}

// A* search. Leaves the path in the nodes' Parent links, from `to` back to `from`. Uses the
// connections that have one of connectionFlags, or with 0 those that have no flags. A request
// limits the cost, and receives the node that came closest. Returns true when `to` was reached,
// or when the request accepts the way to the closest node.
// @fn 0x00419D70 al(s0,s1,s2,s3)
extern "C" bool Graph_FindPath_00419D70(GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                        GraphPathRequest_t* request)
{
    if (g_NumGraphNodes_006DE0E4 == 0) {
        return false;
    }

    g_GraphPathEndNode_006DE0FC = to;
    g_GraphPathStartNode_006DE0F8 = from;
    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++) {
        GraphNode_t* node = &g_GraphNodes_006DE0EC[i];
        node->Cost = NO_COST;
        node->Parent = nullptr;
    }

    uint32_t maxCost = request ? request->MaxCost : NO_COST;
    from->Cost = 0;

    StdVector<PathCandidate> open;
    open.first = nullptr;
    open.last = nullptr;
    open.end = nullptr;
    uint32_t bestTotal = NO_COST;
    PushCandidate(&open, g_GraphPathStartNode_006DE0F8, g_GraphPathStartNode_006DE0F8->Cost);

    while (open.first && open.last - open.first != 0) {
        PathCandidate* top = open.first;
        if (open.first > open.last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (top >= open.last) {
            _invalid_parameter_noinfo_00618954();
        }
        PathCandidate best = *top;
        if (request && best.total < bestTotal) {
            request->BestNode = best.node;
            AT(float, request, 0xC) = best.estimate;
            request->BestCost = best.cost;
            bestTotal = best.total;
        }
        if (best.node == g_GraphPathEndNode_006DE0FC) {
            break;
        }
        PopCandidate(&open);

        uint32_t costSoFar = best.node->Cost;
        uint32_t numConnections = best.node->NumConnections;
        for (uint32_t i = 0; i < numConnections; i++) {
            GraphConnection_t* connection = Connection(best.node, i);
            uint8_t flags = connection->Flags;
            bool usable = (flags == 0 && connectionFlags == 0) || (flags & (uint8_t)connectionFlags) != 0;
            if (!usable) {
                continue;
            }
            GraphNode_t* next = (GraphNode_t*)connection->Node;
            uint32_t cost = (uint32_t)GraphConnection_t_GetCost_004152F0(connection) + costSoFar;
            if (cost > maxCost || cost >= next->Cost) {
                continue;
            }
            next->Parent = best.node;
            next->Cost = cost;
            PushCandidate(&open, next, cost);
        }
    }

    bool found = (request && request->AllowPartial && !to->Parent) || to->Parent;
    if (!found) {
        g_GraphPathEndNode_006DE0FC = nullptr;
        g_GraphPathStartNode_006DE0F8 = nullptr;
    }
    if (open.first) {
        Mem_Free_00580EF0(open.first);
    }
    return found;
}

// ---- Blocking connections ---------------------------------------------------------------------------

static bool IsNearZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return fabs(v.x) <= epsilon && fabs(v.y) <= epsilon && fabs(v.z) <= epsilon;
}

static void Normalise(Vec4* v)
{
    if (!IsNearZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// Blocks the connections that lead on in `direction`, for nodes that lie in that direction from
// origin: both cosines must be over minDot. Goes on through those nodes for `distance`. The
// connections blocked are added to `blocked`. Normalises the caller's direction.
// @fn 0x0041B200 void(ecx,s0,s1,s2,s3,s4)
extern "C" void GraphNode_t_BlockConnectionsInCone_0041B200(GraphNode_t* self, float distance, GraphNode_t* origin,
                                                            Vec3* direction, float minDot, PtrList_t* blocked)
{
    if (!Vec3IsZero_0041A300(direction)) {
        Vec3_Scale_0060D860(direction, direction, (float)(1.0 / Vec3_Length_0060DA40(direction)));
    }

    self->Visited = 1;
    Vec4 fromOrigin = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 along = {0.0f, 0.0f, 0.0f, 0.0f};
    PtrList_t visited = {0, nullptr, nullptr, nullptr};

    for (uint32_t i = 0; i < self->NumConnections; i++) {
        GraphConnection_t* connection = Connection(self, i);
        if (((GraphNode_t*)connection->Node)->Visited) {
            continue;
        }
        if (!(connection->Flags & (kConnectionOpenForward | kConnectionOpenReverse))) {
            continue;
        }

        Vec3_Sub_0060D830(&fromOrigin, connection->Node, origin);
        if (IsNearZero(fromOrigin)) {
            continue;
        }
        Normalise(&fromOrigin);
        if (!(minDot < Vec3_Dot_0060D8E0(&fromOrigin, direction))) {
            continue;
        }

        Vec3_Sub_0060D830(&along, connection->Node, self);
        Normalise(&along);
        if (minDot < Vec3_Dot_0060D8E0(&along, direction)) {
            PtrList_t_PushFront_00556F10(blocked, connection);
            GraphConnection_t_Block_00415300(connection);
        }

        PtrList_t_PushFront_00556F10(&visited, connection->Node);
        GraphNode_t* next = (GraphNode_t*)connection->Node;
        next->Visited = 1;
        if (distance > connection->Distance) {
            GraphNode_t_BlockConnectionsInCone_0041B200(next, distance - connection->Distance, origin, direction,
                                                        minDot, blocked);
        }
    }

    self->Visited = 0;
    for (PtrListNode_t* entry = visited.head; entry && entry->data; entry = entry->next) {
        ((GraphNode_t*)entry->data)->Visited = 0;
    }
    visited.cursor = visited.head;
    while (visited.head) {
        LinkedList_t_Remove_004EBA80(&visited, visited.head);
    }
}

// std::vector::push_back as the compiler expands it in place.
static void PushBack(NodeVector* nodes, GraphNode_t* const* value)
{
    GraphNode_t** first = nodes->first;
    GraphNode_t** last = nodes->last;
    if (first && (uint32_t)(last - first) < (uint32_t)(nodes->end - first)) {
        *last = *value;
        nodes->last = last + 1;
        return;
    }
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<GraphNode_t*> inserted;
    VectorInsert4_007D0540(nodes, &inserted, nodes, last, value);
}

// Blocks, in both directions, every connection to a node less than radius from center, spreading
// from this node up to a path length of maxCost. The connections blocked are added to `blocked`.
// Uses the nodes' Cost, in whole units, as working space.
// @fn 0x0041B730 void(ecx,s0,s1,s2,s3)
extern "C" void GraphNode_t_BlockConnectionsInRadius_0041B730(GraphNode_t* self, float maxCost, const Vec3* center,
                                                              float radius, PtrList_t* blocked)
{
    NodeVector open;
    open.first = nullptr;
    open.last = nullptr;
    open.end = nullptr;
    NodeVector seen;
    seen.first = nullptr;
    seen.last = nullptr;
    seen.end = nullptr;

    uint32_t costLimit = (uint32_t)(int64_t)maxCost;
    self->Cost = 0;
    GraphNode_t* current = self;
    VectorPushBack4_004ACA20(&open, &current);

    while (open.first && open.last - open.first != 0) {
        // current = open.back(); open.pop_back();
        GraphNode_t** end = open.last;
        if (open.first > open.last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (end - 1 > open.last || end - 1 < open.first) {
            _invalid_parameter_noinfo_00618954();
        }
        if (end - 1 >= open.last) {
            _invalid_parameter_noinfo_00618954();
        }
        current = end[-1];
        if (open.first && open.last - open.first != 0) {
            open.last--;
        }

        for (uint32_t i = 0; i < current->NumConnections; i++) {
            GraphConnection_t* connection = Connection(current, i);
            GraphNode_t* next = (GraphNode_t*)connection->Node;
            // Not checked for null: every connection is expected to have its counterpart.
            GraphConnection_t* back = GraphNode_t_FindConnectionTo_0041A390(next, current);
            Vec4 offset = Difference(center, next);
            if (radius <= Vec3_Length_0060DA40(&offset)) {
                continue;
            }

            if (!(connection->Flags & kConnectionAnyBlocked)) {
                GraphConnection_t_Block_00415300(connection);
                PtrList_t_PushFront_00556F10(blocked, connection);
            }
            if (!(back->Flags & kConnectionAnyBlocked)) {
                GraphConnection_t_Block_00415300(back);
                PtrList_t_PushFront_00556F10(blocked, back);
            }

            uint32_t cost = (uint32_t)(int64_t)((double)current->Cost + connection->Distance);
            if (cost > costLimit) {
                continue;
            }

            uint32_t index = 0;
            while (index < (uint32_t)vector_size_0044B4B4(&seen)) {
                if (!seen.first || index >= (uint32_t)(seen.last - seen.first)) {
                    _invalid_parameter_noinfo_00618954();
                }
                if (seen.first[index] == next) {
                    break;
                }
                index++;
            }

            bool wasSeen = seen.first && index < (uint32_t)(seen.last - seen.first);
            if (!wasSeen) {
                next->Cost = cost;
                PushBack(&open, &next);
                PushBack(&seen, &next);
            } else if (next->Cost > cost) {
                next->Cost = cost;
                PushBack(&open, &next);
            }
        }
    }

    if (seen.first) {
        Mem_Free_00580EF0(seen.first);
    }
    if (open.first) {
        Mem_Free_00580EF0(open.first);
    }
}

// ---- Nodes by place --------------------------------------------------------------------------------

// Starts going through a list and returns its first element, null when it is empty.
static GraphNode_t* FirstNode(EntityList_t* nodes)
{
    CEntity** begin = nodes->begin;
    if (begin > nodes->end) {
        _invalid_parameter_noinfo_00618954();
    }
    nodes->iterPos = begin;
    CEntity** end = nodes->end;
    nodes->iterOwner = nodes;
    if (nodes->begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    if (!nodes->iterOwner || nodes->iterOwner != nodes) {
        _invalid_parameter_noinfo_00618954();
    }
    if (nodes->iterPos == end) {
        return nullptr;
    }
    if (!nodes->iterOwner) {
        _invalid_parameter_noinfo_00618954();
    }
    if (nodes->iterPos >= ((EntityList_t*)nodes->iterOwner)->end) {
        _invalid_parameter_noinfo_00618954();
    }
    return (GraphNode_t*)*nodes->iterPos;
}

// Adds the nodes less than radius from position to the list, looking only through the cells of
// the graph's grid that the circle can touch.
// @fn 0x0041BAC0 void(ecx,s0,s1)
extern "C" void Graph_GetNodesInRadius_0041BAC0(EntityList_t* out, const Vec4* position, float radius)
{
    EntityList_t_Reserve_007D8B50(out, 64);

    float halfSize = (float)(fabs(radius) + (double)0.1f);
    float radiusSquared = radius * radius;
    Vec4 low = *position;
    Vec4 high = *position;
    low.x -= halfSize;
    low.z -= halfSize;
    high.x += halfSize;
    high.z += halfSize;
    int32_t lowX, lowZ, highX, highZ;
    Graph_GetGridCell_0041A740(&low, &lowX, &lowZ);
    Graph_GetGridCell_0041A740(&high, &highX, &highZ);

    for (int32_t x = lowX; x <= highX; x++) {
        for (int32_t z = lowZ; z <= highZ; z++) {
            EntityList_t* cell = &g_GraphGridBuckets_006DEAF0[x * GRID_SIZE + z];
            GraphNode_t* node = FirstNode(cell);
            while (node) {
                Vec4 offset = Difference(position, node);
                if (radiusSquared > Vec3_LengthSquared_0060DA30(&offset)) {
                    PushBack((NodeVector*)out, &node);
                }
                node = (GraphNode_t*)EntityList_t_Next_007D8A30(cell);
            }
        }
    }
}

// ---- Goals from scripts ------------------------------------------------------------------------------

// Makes a goal from its script definition, turning the names in it into ids, a node and a
// position. skipTarget leaves out the entity that name93 names. Null when no goal could be made.
// @fn 0x0041F8F0 eax(ecx,s0,s1)
extern "C" cAI_Goal_t* AIEntityManager_t_CreateGoalFromScript_0041F8F0(AIEntityManager_t* self,
                                                                     cAI_GoalDefinition_t* definition,
                                                                     int32_t skipTarget)
{
    uint32_t type = (uint32_t)cAI_GoalDefinition_t_GetType_0045EC60(definition);
    const char* targetName = nullptr;
    switch (type) {
    case 0:
    case 8:
    case 9:
    case 10:
    case 13:
    case 14:
    case 15:
        targetName = (const char*)InvStatusLayout_t_GetAmmoTextRect_00550730(definition);
        break;
    case 7:
        targetName = (const char*)cAI_GoalDefinition_t_GetTargetName_0045ECB0(definition);
        break;
    }

    cAI_Goal_t* goal = AIEntityManager_t_CreateGoal_0041D930(self, type, targetName);
    if (!goal) {
        return nullptr;
    }
    cAI_Goal_t_SetField04_0045EB20(goal, cAI_GoalDefinition_t_GetId_0045ED20(definition));

    const char* memberName = (const char*)cAI_GoalDefinition_t_GetMemberName_0045ECE0(definition);
    if (strlen(memberName) != 0) {
        uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, memberName);
        if (index != NO_ENTITY_INDEX) {
            AIEntity_t* member = self->entries[index]->entity;
            if (member && member->id != 0) {
                CScriptVM_SetResult_005DA340(goal, member->id);
            }
        }
    }

    if (type == GOAL_TYPE_1) {
        AITaskParams_t* path = AiRoutines_t_GetAnchorNode_0045EFF0(definition);
        if (AITaskParams_t_GetReversePath_00427690(path)) {
            cAI_Goal_t_SetFlag30_0045E970(goal);
        }
        AT(int32_t, goal, 0x74) = definition->valueB8;
        AT(int32_t, goal, 0x78) = definition->valueBC;
    }
    AT(int32_t, goal, 0x80) = definition->valueC0;
    AT(int32_t, goal, 0x84) = definition->valueC4;

    AITaskParams_t* params = AiRoutines_t_GetAnchorNode_0045EFF0(definition);
    if (!params) {
        return goal;
    }
    CopyParamsToGoal_0041D9F0(goal, params);

    if (AiGoal_t_GetType_0046BAC0(goal) == GOAL_TYPE_1) {
        const char* placeName = (const char*)cAI_GoalDefinition_t_GetTargetName_0045ECB0(definition);
        if (strlen(placeName) != 0) {
            GraphNode_t* node = nullptr;
            Vec3* position = nullptr;
            if (AIEntityManager_t_GetNodeAndPosition_007ACA10(self, placeName, &node, &position)) {
                CEScriptManager_SetOnHunterEnterArea_005DF300(goal, node);
                cAI_Goal_t_SetPosition_0045EA20(goal, position);
            }
        }
    }

    const char* otherName = (const char*)cAI_GoalDefinition_t_GetName93_0045ED10(definition);
    if (otherName && strlen(otherName) != 0 && !skipTarget) {
        // Neither an unknown name nor a missing entity is checked for.
        uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, otherName);
        int32_t otherId = self->entries[index]->entity->id;
        if (AiGoal_t_GetType_0046BAC0(goal) == GOAL_TYPE_4) {
            AT(int32_t, goal, 0x7C) = otherId;
        }
    }
    return goal;
}
