// The AI navigation graph: searches over its nodes (nearest, darkest, visible, within reach),
// finding a path, the dynamic lights on the nodes, and freeing the whole graph.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphByteList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/String_t.h"

static const float FAR_AWAY = 999999.875f;
static const float MAX_FLOAT = 3.4028234663852886e+38f;  // FLT_MAX

static const uint8_t CONNECTION_OPEN_FORWARD = 1;  // GraphConnection_t::Flags
static const uint8_t CONNECTION_OPEN_REVERSE = 2;
static const uint8_t NODE_VISITED = 1;             // GraphNode_t::SearchFlags
static const uint32_t TYPE_FLAG_8 = 8;             // CTypeData::flags, marks objects worth hiding at (?)

static const uint8_t LAST_NAME_LETTER = 26;
static const uint16_t NO_NAME_INDEX = 0xFF;

// What the graph's name table points at.
struct GraphNodeName {
    String_t name;
    GraphNode_t* node;
};
MH2_SIZE(GraphNodeName, 0xC);

extern "C" {
extern uint8_t vt_CGraphPath_0063BC8C[];
extern float g_DarkLightThreshold_00693878;
extern uint16_t g_GraphNameLetterIndex_006DE0A8[27];  // where each letter starts in the name table
extern uint32_t g_NumGraphNodes_006DE0E4;
extern uint32_t g_NumGraphPaths_006DE0E8;
extern GraphNode_t* g_GraphNodes_006DE0EC;
extern CGraphPath* g_GraphPaths_006DE0F0;
extern float g_DarkNodesChangeTime_006DE0F4;  // seconds
extern GraphArea_t* g_GraphAreas_006DE104;
extern uint32_t g_NumGraphAreas_006DE108;
extern SortedArray_t g_GraphNodeNames_006DE13C;
extern PtrList_t g_DynamicLightNodes_006DE150;
extern PtrList_t g_DarkNodes_006DE160;
extern uint32_t g_GameTimeMs_006ECE6C;
extern CEntity** g_EntityInstances_00757520;

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void CopyLowercase_00569B90(const char* text, char* out);
void _invalid_parameter_noinfo_00618954();

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
int32_t IsLineBlocked_00416420(const void* from, const void* to, bool seeThrough);

String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);

PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

SortedArray_t* SortedArray_t_SortedArray_t_0041F150(SortedArray_t* self);
void SortedArray_t_Init_00446430(SortedArray_t* self, uint16_t capacity, int32_t descending);
void SortedArray_t_Term_00416750(SortedArray_t* self);
void SortedArray_t_InsertFloatKey_00417DD0(SortedArray_t* self, word_t value, float key);
int32_t SortedArray_t_First_007A9790(SortedArray_t* self);
int32_t SortedArray_t_Next_007A9730(SortedArray_t* self);
int32_t SortedArray_t_SetCursor_004154B0(SortedArray_t* self, uint16_t index);
int32_t SortedArray_t_TryGetCurrent_00416760(SortedArray_t* self, word_t* outValue);
int32_t SortedArray_t_GetCurrentKeyByte_00415520(SortedArray_t* self, uint8_t* outKey);
int32_t SortedArray_t_GetCurrentKeyFloat_004155A0(SortedArray_t* self, float* outKey);
int32_t SortedArray_t_PopCurrent_007AA1A0(SortedArray_t* self, word_t* outValue);
int32_t SortedArray_t_PopFront_004CBB90(SortedArray_t* self, word_t* outValue);
uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self);

void* cAI_NodeQueue_t_Constructor_00428480(SearchQueue_t* self);
void cAI_NodeQueue_t_Init_007C6760(SearchQueue_t* self, uint16_t capacity);
void cAI_NodeQueue_t_Destructor_0045E440(SearchQueue_t* self);
int32_t SearchQueue_t_Push_004CFF80(SearchQueue_t* self, word_t item);
int32_t SearchQueue_t_Pop_004592D0(SearchQueue_t* self, word_t* outItem);

CEntity* EntityList_t_First_007D8970(EntityList_t* self);
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);

word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
word_t GraphNode_t_GetArea_0041A370(GraphNode_t* self);
float GraphNode_t_GetLight_00414D80(GraphNode_t* self);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
void GraphNode_t_UpdateDynamicLight_0041A410(GraphNode_t* self);
void GraphNode_t_FreeConnections_0041A8B0(GraphNode_t* self);
word_t GraphConnection_t_GetCost_004152F0(GraphConnection_t* self);
void GraphByteList_t_RemoveAt_004613F4(GraphByteList_t* self, int32_t index);
void GraphArea_t_FreeConnections_00416570(GraphArea_t* self);
void GraphArea_t_Dtor_004188E0(GraphArea_t* self);
void GraphArea_t_IncrementConnection_007A9FF0(GraphArea_t* self, GraphArea_t* area, int32_t forward, int32_t reverse);
void GraphArea_t_DecrementConnection_004343C0(GraphArea_t* self, GraphArea_t* area, int32_t forward, int32_t reverse);

uint8_t Graph_GetNameLetter_00414F40(const char* name);
int32_t Graph_ClearSearchFlags_00422581();
void Graph_ClearDynamicLightNodes_00418050();
void Graph_ClearGrid_00410670();
void Graph_GetNodesInRadius_0041BAC0(EntityList_t* out, const void* position, float radius);
bool Graph_FindPath_00419D70(GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags, GraphPathRequest_t* request);
int32_t Graph_BuildPath_007AA260(PtrList_t* nodes);
GraphPathRequest_t* GraphPathRequest_t_SetFromNodes_00415FC0(GraphPathRequest_t* self, const void* from,
                                                              const void* to, float costScale, bool allowPartial);
}
// @abi 0x00618954 void()
// @abi 0x007D8A30 eax(ecx)
// @abi 0x0041BAC0 void(ecx,s0,s1)
// @abi 0x00419D70 al(s0,s1,s2,s3)
// @abi 0x007AA260 eax(s0)

static GraphConnection_t* Connection(GraphNode_t* node, uint32_t index)
{
    return (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(node, index);
}

// The ids of the objects (doors and such) that stand on a connection.
static GraphByteList_t* ConnectionObjectIds(GraphConnection_t* connection)
{
    return &AT(GraphByteList_t, connection, 0xA);
}

static PtrList_t* PathNodes(CGraphPath* path)
{
    return reinterpret_cast<PtrList_t*>(path->Nodes);
}

static String_t* PathName(CGraphPath* path)
{
    return reinterpret_cast<String_t*>(&path->Name);
}

static bool HasObject(const void* objectIds, int8_t numObjectIds, const CEntity* object)
{
    uint32_t count = (uint32_t)(int32_t)numObjectIds;
    for (uint32_t i = 0; i < count; i++) {
        if (g_EntityInstances_00757520[((const uint8_t*)objectIds)[i]] == object)
            return true;
    }
    return false;
}

static float NodeLight(const GraphNode_t* node)
{
    return node->ForceLit ? 1.0f : node->Light;
}

static float DistanceSquared(const void* a, const void* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    return Vec3_LengthSquared_0060DA30(&delta);
}

// A queue keeps its count where a sorted array does, so the two share the getter.
static uint16_t QueueCount(SearchQueue_t* queue)
{
    return SortedArray_t_GetCount_00415560(reinterpret_cast<SortedArray_t*>(queue));
}

// The data at the list's cursor, which moves on; null at the end.
static void* TakeNext(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node)
        return nullptr;
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

// PtrList_t's Clear, which the original has inlined in some places.
static void ClearList(PtrList_t* list)
{
    list->cursor = list->head;
    while (list->head)
        LinkedList_t_Remove_004EBA80(list, list->head);
    list->count = 0;
    list->head = nullptr;
    list->tail = nullptr;
    list->cursor = nullptr;
}

// EntityList_t's First (007D8970), inlined: moves the list's iterator to the start.
static void* FirstInList(EntityList_t* list)
{
    CEntity** begin = list->begin;
    if (begin > list->end)
        _invalid_parameter_noinfo_00618954();
    CEntity** end = list->end;
    bool isValid = list->begin <= end;
    list->iterPos = begin;
    list->iterOwner = list;
    if (!isValid)
        _invalid_parameter_noinfo_00618954();

    if (!list->iterOwner || list->iterOwner != list)
        _invalid_parameter_noinfo_00618954();
    if (list->iterPos == end)
        return nullptr;
    if (!list->iterOwner)
        _invalid_parameter_noinfo_00618954();
    if (list->iterPos >= ((EntityList_t*)list->iterOwner)->end)
        _invalid_parameter_noinfo_00618954();
    return *list->iterPos;
}

// Finds which node an object belongs to: the given node, when the object is on it or on one of
// its connections, or else a neighbour that has the object. Null when there is none.
// @fn 0x007A9550 eax(s0,s1)
extern "C" GraphNode_t* Graph_FindObjectOwner_007A9550(CEntity* object, GraphNode_t* node)
{
    if (HasObject(node->ObjectIds, node->NumObjectIds, object))
        return node;

    uint32_t numConnections = node->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphConnection_t* connection = Connection(node, i);
        GraphByteList_t* ids = ConnectionObjectIds(connection);
        if (HasObject(ids->Data, ids->Count, object))
            return node;
        GraphNode_t* neighbour = (GraphNode_t*)connection->Node;
        if (HasObject(neighbour->ObjectIds, neighbour->NumObjectIds, object))
            return neighbour;
    }
    return nullptr;
}

// The index of the area with this name, in any case; 0xFF when there is none.
// @fn 0x004150B0 al(s0)
extern "C" uint8_t Graph_FindAreaByName_004150B0(const char* name)
{
    char wanted[128];
    char areaName[128];
    CopyLowercase_00569B90(name, wanted);
    for (uint32_t i = 0; i < g_NumGraphAreas_006DE108; i++) {
        CopyLowercase_00569B90((const char*)g_GraphAreas_006DE104[i].Name, areaName);
        if (strcmp(areaName, wanted) == 0)
            return (uint8_t)i;
    }
    return 0xFF;
}

// The open neighbour of the node that lies furthest in the direction from "to" towards "from":
// the one nearest to a point 100 times as far out. The node itself stands in for a missing "from".
// @fn 0x00416070 eax(s0,s1,s2,s3)
extern "C" GraphNode_t* Graph_GetNeighbourInDirection_00416070(GraphNode_t* node, const void* from, const void* to,
                                                               GraphNode_t* excluded)
{
    if (!from)
        from = node;

    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&target, from, to);
    Vec3_Scale_0060D860(&target, &target, 100.0f);
    Vec3_Add_0060D800(&target, &target, to);

    uint32_t numConnections = node->NumConnections;
    GraphNode_t* nearest = nullptr;
    float nearestDistance = FAR_AWAY;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphConnection_t* connection = Connection(node, i);
        if (!connection || !(connection->Flags & CONNECTION_OPEN_FORWARD))
            continue;
        GraphNode_t* neighbour = (GraphNode_t*)connection->Node;
        if (neighbour == excluded)
            continue;

        Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&delta, &target, neighbour);
        float distance = Vec3_Length_0060DA40(&delta);
        if (nearestDistance > distance) {
            nearestDistance = distance;
            nearest = neighbour;
        }
    }
    return nearest;
}

// Walks from node to random neighbours, each further from the start than the one before, until it
// is past the maximum distance or finds no way on. Returns the last lit node on the way (the
// start if there was none, or if the walk reaches a node without connections).
// @fn 0x00416180 eax(s0,s1,s2)
extern "C" GraphNode_t* Graph_RandomWalkToLitNode_00416180(GraphNode_t* start, float minDistance, float maxDistance)
{
    if (maxDistance == 0.0f && minDistance == 0.0f)
        return start;

    float maxDistanceSquared = maxDistance * maxDistance;
    float minDistanceSquared = minDistance * minDistance;
    float reached = 0.0f;
    GraphNode_t* lastLit = start;
    GraphNode_t* current = start;
    for (;;) {
        uint32_t numConnections = current->NumConnections;
        if (numConnections == 0)
            return start;

        // As many tries as there are connections, though the same one may come up again.
        uint32_t triesLeft = numConnections;
        GraphNode_t* next;
        float distance;
        for (;;) {
            uint32_t index = (uint32_t)Random_00401000() % numConnections;
            next = (GraphNode_t*)Connection(current, index)->Node;
            distance = DistanceSquared(start, next);
            if (reached < distance)
                break;
            if (--triesLeft == 0)
                return lastLit;
        }

        reached = distance;
        if (maxDistanceSquared < distance) {
            // The original only takes this last node when it is nearer than the minimum distance,
            // which cannot be unless the minimum is above the maximum.
            if (minDistanceSquared <= distance || GraphNode_t_IsDark_0041A3D0(next))
                return lastLit;
            return next;
        }

        current = next;
        if (!GraphNode_t_IsDark_0041A3D0(next))
            lastLit = next;
    }
}

// The dark neighbour of the node that is nearest to the position. With acceptNode the node itself
// will do if it is dark. Neither may be the excluded node.
// @fn 0x00416300 eax(s0,s1,s2,s3)
extern "C" GraphNode_t* Graph_GetNearestDarkNeighbour_00416300(GraphNode_t* node, const void* position,
                                                               GraphNode_t* excluded, int32_t acceptNode)
{
    if (!node || !position)
        return nullptr;

    float threshold = g_DarkLightThreshold_00693878;
    if (acceptNode && node != excluded && GraphNode_t_GetLight_00414D80(node) < threshold)
        return node;

    uint32_t numConnections = node->NumConnections;
    GraphNode_t* nearest = nullptr;
    float nearestDistance = 0.0f;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphNode_t* neighbour = (GraphNode_t*)Connection(node, i)->Node;
        if (neighbour == excluded || NodeLight(neighbour) >= threshold)
            continue;
        float distance = DistanceSquared(position, neighbour);
        if (!nearest || nearestDistance > distance) {
            nearestDistance = distance;
            nearest = neighbour;
        }
    }
    return nearest;
}

// The cost of walking the whole path, worked out once and then kept. 0 when two nodes that follow
// each other are not connected.
// @fn 0x0042A9A0 eax(ecx)
extern "C" int32_t CGraphPath_GetTotalCost_0042A9A0(CGraphPath* self)
{
    if (self->TotalCost != 0)
        return self->TotalCost;

    PtrList_t* nodes = PathNodes(self);
    nodes->cursor = nodes->head;
    GraphNode_t* from = (GraphNode_t*)TakeNext(nodes);
    GraphNode_t* to = (GraphNode_t*)TakeNext(nodes);
    if (!from && !to)
        return 0;

    int32_t total = 0;
    while (to) {
        uint32_t index = 0;
        while (index < from->NumConnections && Connection(from, index)->Node != to)
            index++;
        if (index >= from->NumConnections) {
            total = 0;
            break;
        }
        total += (int32_t)GraphConnection_t_GetCost_004152F0(Connection(from, index));
        from = to;
        to = (GraphNode_t*)TakeNext(nodes);
    }
    self->TotalCost = total;
    return total;
}

// The node with this name, or null. The name table is sorted by first letter.
// @fn 0x004171E0 eax(s0)
extern "C" GraphNode_t* Graph_FindNodeByName_004171E0(const char* name)
{
    uint8_t letter = Graph_GetNameLetter_00414F40(name);
    if (letter > LAST_NAME_LETTER)
        return nullptr;
    uint16_t index = g_GraphNameLetterIndex_006DE0A8[letter];
    if (index == NO_NAME_INDEX)
        return nullptr;
    if (!SortedArray_t_SetCursor_004154B0(&g_GraphNodeNames_006DE13C, index))
        return nullptr;

    String_t wanted;
    String_t_String_t_005FDE50(&wanted, name);
    GraphNode_t* found = nullptr;
    uint8_t key = 0;
    while (SortedArray_t_GetCurrentKeyByte_00415520(&g_GraphNodeNames_006DE13C, &key) && key == letter) {
        word_t value = 0;
        if (!SortedArray_t_TryGetCurrent_00416760(&g_GraphNodeNames_006DE13C, &value))
            break;
        GraphNodeName* entry = (GraphNodeName*)value;
        if (String_t_Equals_005FDA80(&entry->name, wanted.text) && entry->node) {
            found = entry->node;
            break;
        }
        if (!SortedArray_t_Next_007A9730(&g_GraphNodeNames_006DE13C))
            break;
    }
    String_t_Dtor_005FDB40(&wanted);
    return found;
}

// Queues the places to hide around a node: the node and its neighbours where they are dark, and
// the neighbours' objects whose type has flag 8. True when either queue has something in it.
// @fn 0x00417420 eax(s0,s1,s2)
extern "C" int32_t Graph_CollectNearbyHideSpots_00417420(GraphNode_t* node, SearchQueue_t* objects,
                                                         SearchQueue_t* darkNodes)
{
    float threshold = g_DarkLightThreshold_00693878;
    if (NodeLight(node) < threshold)
        SearchQueue_t_Push_004CFF80(darkNodes, (word_t)node);

    uint32_t numConnections = node->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphNode_t* neighbour = (GraphNode_t*)Connection(node, i)->Node;
        if (NodeLight(neighbour) < threshold)
            SearchQueue_t_Push_004CFF80(darkNodes, (word_t)neighbour);

        uint32_t numObjects = (uint32_t)(int32_t)neighbour->NumObjectIds;
        for (uint32_t j = 0; j < numObjects; j++) {
            CEntity* entity = g_EntityInstances_00757520[((uint8_t*)neighbour->ObjectIds)[j]];
            if (entity && (((CTypeData*)entity->typeData)->flags & TYPE_FLAG_8))
                SearchQueue_t_Push_004CFF80(objects, (word_t)entity);
        }
    }
    return QueueCount(objects) != 0 || QueueCount(darkNodes) != 0;
}

// The dark node nearest to the position within the radius, searched outwards from the start node.
// The start node itself is taken at once if it is dark and in range.
// @fn 0x00417560 eax(s0,s1,s2)
extern "C" GraphNode_t* Graph_FindDarkNodeInRange_00417560(GraphNode_t* start, const void* position, float radius)
{
    if (!start || !position)
        return nullptr;
    float radiusSquared = radius * radius;
    if (radiusSquared <= 0.0f)
        return nullptr;

    float threshold = g_DarkLightThreshold_00693878;
    if (Vec3DistanceSquared_00415C60(position, start) < radiusSquared &&
        GraphNode_t_GetLight_00414D80(start) < threshold)
        return start;
    if (!Graph_ClearSearchFlags_00422581())
        return nullptr;

    SearchQueue_t queue;
    cAI_NodeQueue_t_Constructor_00428480(&queue);
    cAI_NodeQueue_t_Init_007C6760(&queue, 32);
    start->SearchFlags |= NODE_VISITED;
    SearchQueue_t_Push_004CFF80(&queue, (word_t)start);

    float nearestDistance = FAR_AWAY;
    GraphNode_t* nearest = nullptr;
    while (QueueCount(&queue) != 0) {
        word_t item = 0;
        SearchQueue_t_Pop_004592D0(&queue, &item);
        GraphNode_t* node = (GraphNode_t*)item;
        uint32_t numConnections = node->NumConnections;
        for (uint32_t i = 0; i < numConnections; i++) {
            GraphNode_t* neighbour = (GraphNode_t*)Connection(node, i)->Node;
            if (neighbour->SearchFlags & NODE_VISITED)
                continue;
            neighbour->SearchFlags |= NODE_VISITED;
            float distance = DistanceSquared(position, neighbour);
            if (!(radiusSquared > distance))
                continue;
            if (NodeLight(neighbour) < threshold && nearestDistance > distance) {
                nearestDistance = distance;
                nearest = neighbour;
            }
            SearchQueue_t_Push_004CFF80(&queue, (word_t)neighbour);
        }
    }
    cAI_NodeQueue_t_Destructor_0045E440(&queue);
    return nearest;
}

// The node nearest to the start node that has a clear line to the target, searched outwards over
// open connections. The limit is a squared distance from the start.
// @fn 0x00417740 eax(s0,s1,s2)
extern "C" GraphNode_t* Graph_FindNearestVisibleNode_00417740(const void* target, GraphNode_t* start,
                                                              float maxDistanceSquared)
{
    if (!target)
        return nullptr;
    if (!start || !Graph_ClearSearchFlags_00422581())
        return nullptr;

    SearchQueue_t queue;
    cAI_NodeQueue_t_Constructor_00428480(&queue);
    cAI_NodeQueue_t_Init_007C6760(&queue, 32);
    start->SearchFlags |= NODE_VISITED;
    SearchQueue_t_Push_004CFF80(&queue, (word_t)start);
    start->SearchFlags |= NODE_VISITED;

    float nearestDistance = 0.0f;
    GraphNode_t* nearest = nullptr;
    while (QueueCount(&queue) != 0) {
        word_t item = 0;
        SearchQueue_t_Pop_004592D0(&queue, &item);
        GraphNode_t* node = (GraphNode_t*)item;
        float distance = DistanceSquared(start, node);
        if (maxDistanceSquared < distance)
            continue;

        if (!IsLineBlocked_00416420(node, target, false) && (!nearest || nearestDistance > distance)) {
            nearest = node;
            nearestDistance = distance;
        }

        uint32_t numConnections = node->NumConnections;
        for (uint32_t i = 0; i < numConnections; i++) {
            if (!(Connection(node, i)->Flags & CONNECTION_OPEN_FORWARD))
                continue;
            GraphNode_t* neighbour = (GraphNode_t*)Connection(node, i)->Node;
            if (neighbour->SearchFlags & NODE_VISITED)
                continue;
            SearchQueue_t_Push_004CFF80(&queue, (word_t)neighbour);
            neighbour->SearchFlags |= NODE_VISITED;
        }
    }

    // Empties the queue, which is empty already.
    word_t leftover = (word_t)target;
    while (SearchQueue_t_Pop_004592D0(&queue, &leftover)) {
    }
    cAI_NodeQueue_t_Destructor_0045E440(&queue);
    return nearest;
}

// Works out the light of the nodes near dynamic lights again. A node that turns dark or lit is
// added to or taken off the list of dark nodes, and the time of the change is noted.
// @fn 0x00417F70 void()
extern "C" void Graph_UpdateDynamicLights_00417F70()
{
    if (g_DynamicLightNodes_006DE150.count == 0)
        return;
    for (PtrListNode_t* item = g_DynamicLightNodes_006DE150.head; item; item = item->next) {
        GraphNode_t* node = (GraphNode_t*)item->data;
        bool wasDark = NodeLight(node) < g_DarkLightThreshold_00693878;
        GraphNode_t_UpdateDynamicLight_0041A410(node);
        bool isDark = NodeLight(node) < g_DarkLightThreshold_00693878;
        if (wasDark == isDark)
            continue;

        if (isDark)
            PtrList_t_PushFront_00556F10(&g_DarkNodes_006DE160, node);
        else
            PtrList_t_RemoveData_005F4450(&g_DarkNodes_006DE160, node);
        g_DarkNodesChangeTime_006DE0F4 = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    }
}

// Lists the nodes just beyond a walking distance from the start: the search spreads from the
// nearest node on, and what is still waiting when it passes the distance is the result.
// True when the list has something in it.
// @fn 0x004183A0 eax(s0,s1,s2)
extern "C" int32_t Graph_CollectNodesWithinDistance_004183A0(GraphNode_t* start, float maxDistance, PtrList_t* outNodes)
{
    if (!start || !Graph_ClearSearchFlags_00422581())
        return 0;

    SortedArray_t open;
    SortedArray_t_SortedArray_t_0041F150(&open);
    SortedArray_t_Init_00446430(&open, 256, 0);
    start->SearchFlags |= NODE_VISITED;
    SortedArray_t_InsertFloatKey_00417DD0(&open, (word_t)start, 0.0f);

    word_t value = 0;
    SortedArray_t_First_007A9790(&open);
    while (SortedArray_t_TryGetCurrent_00416760(&open, &value)) {
        float distance = 0.0f;
        SortedArray_t_GetCurrentKeyFloat_004155A0(&open, &distance);
        if (!(maxDistance >= distance))
            break;
        SortedArray_t_PopCurrent_007AA1A0(&open, &value);
        GraphNode_t* node = (GraphNode_t*)value;
        uint32_t numConnections = node->NumConnections;
        for (uint32_t i = 0; i < numConnections; i++) {
            GraphConnection_t* connection = Connection(node, i);
            if (!(connection->Flags & CONNECTION_OPEN_FORWARD))
                continue;
            GraphNode_t* neighbour = (GraphNode_t*)connection->Node;
            if (neighbour->SearchFlags & NODE_VISITED)
                continue;
            float neighbourDistance = (float)((double)connection->Distance + distance);
            neighbour->SearchFlags |= NODE_VISITED;
            neighbour->Cost = (uint32_t)(int64_t)neighbourDistance;
            SortedArray_t_InsertFloatKey_00417DD0(&open, (word_t)neighbour, neighbourDistance);
        }
    }

    uint32_t numLeft = SortedArray_t_GetCount_00415560(&open);
    ClearList(outNodes);
    for (; numLeft != 0; numLeft--) {
        word_t node = 0;
        if (SortedArray_t_PopFront_004CBB90(&open, &node))
            PtrList_t_PushFront_00556F10(outNodes, (void*)node);
    }
    SortedArray_t_Term_00416750(&open);
    return outNodes->count != 0;
}

// The path's deleting destructor. Flag 1 frees the memory, flag 2 destroys a whole array, whose
// length is in the word before it.
// @fn 0x004187D0 eax(ecx,s0:b)
extern "C" void* CGraphPath_ScalarDeletingDtor_004187D0(CGraphPath* self, uint8_t flags)
{
    if (flags & 2) {
        int32_t* block = (int32_t*)self - 1;
        for (int32_t i = *block - 1; i >= 0; i--) {
            CGraphPath* path = &self[i];
            path->vtable = (void**)vt_CGraphPath_0063BC8C;
            String_t_Dtor_005FDB40(PathName(path));
            ClearList(PathNodes(path));
        }
        if (flags & 1)
            Mem_Free_00580EF0(block);
        return block;
    }

    self->vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40(PathName(self));
    PtrList_t_Clear_00605A80(PathNodes(self));
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Frees the graph: areas, nodes, lookup grid, named paths and the name table. Without freeNodes
// the node array is left alone. Arrays have their length in the word before them.
// @fn 0x00419650 void(s0:b)
extern "C" void Graph_Term_00419650(bool freeNodes)
{
    PtrList_t_Clear_00605A80(&g_DarkNodes_006DE160);
    Graph_ClearDynamicLightNodes_00418050();

    if (g_GraphAreas_006DE104) {
        for (uint32_t i = 0; i < g_NumGraphAreas_006DE108; i++) {
            GraphArea_t_FreeConnections_00416570(&g_GraphAreas_006DE104[i]);
            ClearList(reinterpret_cast<PtrList_t*>(g_GraphAreas_006DE104[i].Nodes));
        }
        GraphArea_t* areas = g_GraphAreas_006DE104;
        if (areas) {
            int32_t* block = (int32_t*)areas - 1;
            for (int32_t i = *block - 1; i >= 0; i--)
                GraphArea_t_Dtor_004188E0(&areas[i]);
            Mem_Free_00580EF0(block);
        }
        g_GraphAreas_006DE104 = nullptr;
    }

    GraphNode_t* nodes = g_GraphNodes_006DE0EC;
    if (nodes && freeNodes) {
        int32_t* block = (int32_t*)nodes - 1;
        for (int32_t i = *block - 1; i >= 0; i--)
            GraphNode_t_FreeConnections_0041A8B0(&nodes[i]);
        Mem_Free_00580EF0(block);
        g_GraphNodes_006DE0EC = nullptr;
    }

    Graph_ClearGrid_00410670();

    if (g_GraphPaths_006DE0F0) {
        for (uint32_t i = 0; i < g_NumGraphPaths_006DE0E8; i++)
            ClearList(PathNodes(&g_GraphPaths_006DE0F0[i]));
        CGraphPath* paths = g_GraphPaths_006DE0F0;
        if (paths) {
            int32_t* block = (int32_t*)paths - 1;
            if (*block == 0)
                Mem_Free_00580EF0(block);
            else
                CallThis<void*>(VFUNC(paths, 0), paths, (int32_t)3);  // deleting destructor, for an array
        }
        g_GraphPaths_006DE0F0 = nullptr;
    }

    if (g_NumGraphNodes_006DE0E4 != 0) {
        word_t value = 0;
        while (SortedArray_t_PopFront_004CBB90(&g_GraphNodeNames_006DE13C, &value)) {
            GraphNodeName* entry = (GraphNodeName*)value;
            if (entry) {
                String_t_Dtor_005FDB40(&entry->name);
                Mem_Free_00580EF0(entry);
            }
        }
        SortedArray_t_Term_00416750(&g_GraphNodeNames_006DE13C);
    }
    g_NumGraphNodes_006DE0E4 = 0;
}

// The graph node nearest to the position, null without a graph. Looks in a circle that doubles
// until it has a node in it.
// @fn 0x00419B70 eax(s0)
extern "C" GraphNode_t* Graph_FindNearestNode_00419B70(const void* position)
{
    if (g_NumGraphNodes_006DE0E4 == 0)
        return nullptr;

    // A list of nodes here; the original's list class is the same for all pointers.
    EntityList_t nearby;
    nearby.begin = nullptr;
    nearby.end = nullptr;
    nearby.capacityEnd = nullptr;
    nearby.iterOwner = nullptr;
    nearby.iterPos = nullptr;

    float radius = 2.0f;
    do {
        Graph_GetNodesInRadius_0041BAC0(&nearby, position, radius);
        radius += radius;
    } while (!FirstInList(&nearby));

    float nearestDistance = MAX_FLOAT;
    GraphNode_t* nearest = nullptr;
    for (GraphNode_t* node = (GraphNode_t*)EntityList_t_First_007D8970(&nearby); node;
         node = (GraphNode_t*)EntityList_t_Next_007D8A30(&nearby)) {
        float distance = DistanceSquared(position, node);
        if (nearestDistance > distance) {
            nearestDistance = distance;
            nearest = node;
        }
    }
    if (nearby.begin)
        Mem_Free_00580EF0(nearby.begin);
    return nearest;
}

// Finds a way between two nodes over connections with any of the given flags, and makes it this
// path. Without a request the default search limits apply. False, with an empty path, when
// there is no way; a request that allows partial paths may end short of the goal.
// @fn 0x0041A180 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to,
                                                int32_t connectionFlags, GraphPathRequest_t* request)
{
    PtrList_t* nodes = PathNodes(self);
    PtrList_t_Clear_00605A80(nodes);
    if (from == to) {
        PtrList_t_PushFront_00556F10(nodes, from);
        self->TotalCost = 0;
        return 1;
    }

    if (request) {
        if (!Graph_FindPath_00419D70(from, to, connectionFlags, request))
            return 0;
    } else {
        GraphPathRequest_t defaultRequest;
        GraphPathRequest_t_SetFromNodes_00415FC0(&defaultRequest, from, to, 10.0f, true);
        if (!Graph_FindPath_00419D70(from, to, connectionFlags, &defaultRequest))
            return 0;
    }
    // The original also passes the connection flags, which BuildPath does not read.
    Graph_BuildPath_007AA260(nodes);

    bool mustReachGoal = !request || !request->AllowPartial;
    void* first = nodes->head ? nodes->head->data : nullptr;
    if (first == from) {
        void* last = nodes->tail ? nodes->tail->data : nullptr;
        if (last == to || !mustReachGoal) {
            self->IsOpen = 1;
            self->IsNamed = 0;
            GraphNode_t* end = nodes->tail ? (GraphNode_t*)nodes->tail->data : nullptr;
            self->TotalCost = (int32_t)end->Cost;
            return 1;
        }
    }
    PtrList_t_Clear_00605A80(nodes);
    self->TotalCost = 0;
    return 0;
}

// Takes an object off the connection that leads to the given node.
// @fn 0x0041A490 void(ecx,s0,s1)
extern "C" void GraphNode_t_RemoveConnectionObject_0041A490(GraphNode_t* self, GraphNode_t* to, CEntity* object)
{
    uint32_t numConnections = self->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphConnection_t* connection = Connection(self, i);
        if (!connection || connection->Node != to)
            continue;

        GraphByteList_t* ids = ConnectionObjectIds(connection);
        uint32_t numIds = (uint32_t)(int32_t)ids->Count;
        for (uint32_t j = 0; j < numIds; j++) {
            uint8_t id = ((uint8_t*)ids->Data)[j];
            if (id == 0)
                return;
            CEntity* entity = g_EntityInstances_00757520[id];
            if (entity && entity == object) {
                GraphByteList_t_RemoveAt_004613F4(ids, (int32_t)j);
                return;
            }
        }
    }
}

// Sets the flags of the connection to the given node. When the two are in different areas, the
// areas' counts of open crossings follow. False when there is no such connection.
// @fn 0x007AA830 eax(ecx,s0,s1)
extern "C" int32_t GraphNode_t_SetConnectionFlags_007AA830(GraphNode_t* self, GraphNode_t* to, int32_t flags)
{
    uint32_t numConnections = self->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphConnection_t* connection = Connection(self, i);
        if (connection->Node != to)
            continue;

        if (self->AreaIndex == to->AreaIndex) {
            connection->Flags = (uint8_t)flags;
            return 1;
        }

        bool wasForward = (connection->Flags & CONNECTION_OPEN_FORWARD) != 0;
        bool wasReverse = (connection->Flags & CONNECTION_OPEN_REVERSE) != 0;
        connection->Flags = (uint8_t)flags;
        bool isForward = (flags & CONNECTION_OPEN_FORWARD) != 0;
        bool isReverse = (flags & CONNECTION_OPEN_REVERSE) != 0;

        GraphArea_t* toArea = (GraphArea_t*)GraphNode_t_GetArea_0041A370(to);
        GraphArea_t* ownArea = (GraphArea_t*)GraphNode_t_GetArea_0041A370(self);
        GraphArea_t_IncrementConnection_007A9FF0(ownArea, toArea, !wasForward && isForward, !wasReverse && isReverse);

        toArea = (GraphArea_t*)GraphNode_t_GetArea_0041A370(to);
        ownArea = (GraphArea_t*)GraphNode_t_GetArea_0041A370(self);
        GraphArea_t_DecrementConnection_004343C0(ownArea, toArea, wasForward && !isForward, wasReverse && !isReverse);
        return 1;
    }
    return 0;
}
