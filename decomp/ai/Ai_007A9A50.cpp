// The AI navigation graph: connections between nodes and areas, how lit each node is, the
// lookup grid, named paths, and the set-up and deletion of the AI module objects.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AreaLink_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphByteList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/cLinkedList_t.h"
#include "mh2/classes/modAI_Debug.h"
#include "mh2/classes/modAI_Memory.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const int32_t GRID_SIZE = 32;

// A std::vector as MSVC 2005 lays it out; the first word is not used here.
struct RawVector {
    uint32_t unused;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(RawVector, 0x10);

// One cell of the graph's lookup grid.
struct GraphGridBucket {
    RawVector nodes;
    uint32_t unk_10[2];
};
MH2_SIZE(GraphGridBucket, 0x18);

// What the graph's name table points at.
struct GraphNodeName {
    String_t name;
    GraphNode_t* node;
};
MH2_SIZE(GraphNodeName, 0xC);

extern "C" {
extern uint8_t vt_CGraphPath_0063BC8C[];
extern uint8_t vt_modAI_Debug_0063BD84[];
extern uint8_t vt_modAI_Memory_0063BDA4[];
extern float g_DarkLightThreshold_00693878;
extern uint32_t g_NumGraphNodes_006DE0E4;
extern GraphNode_t* g_GraphNodes_006DE0EC;
extern float g_DarkNodesChangeTime_006DE0F4;  // seconds
extern int32_t g_GraphPathStartNode_006DE0F8;
extern GraphNode_t* g_GraphPathEndNode_006DE0FC;
extern SortedArray_t g_GraphNodeNames_006DE13C;
extern PtrList_t g_DarkNodes_006DE160;
extern float g_GraphGridScaleX_006DE170;
extern float g_GraphGridMinX_006DE174;
extern float g_GraphGridScaleZ_006DE178;
extern float g_GraphGridMinZ_006DE17C;
extern GraphGridBucket g_GraphGridBuckets_006DEAF0[GRID_SIZE * GRID_SIZE];
extern uint32_t g_GameTimeMs_006ECE6C;
extern CEntity** g_EntityInstances_00757520;
extern PtrList_t g_Hunters_00758834;
extern bool g_IsLevelStreamed_00789461;
extern CPlayer* g_Player_00789490;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, uint32_t count, void* constructor);
void VectorPushBack4_004ACA20(RawVector* self, const void* value);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void cSampleManager_SetChannelLoopPoints_004C8D70(word_t a1, word_t a2, word_t a3);
void NullStub_004E1150();

PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
void* List_t_GetCurrent_004154A0(PtrList_t* self);
void cLinkedList_t_Append_007B7970(cLinkedList_t* self, void* data);
int32_t SortedArray_t_First_007A9790(SortedArray_t* self);
int32_t SortedArray_t_Next_007A9730(SortedArray_t* self);
int32_t SortedArray_t_TryGetCurrent_00416760(SortedArray_t* self, word_t* outValue);
uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self);
int32_t SearchQueue_t_Push_004CFF80(SearchQueue_t* self, word_t item);

ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
int32_t ColLine_t_FindEntityHitExClear_004D65C0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                                ColResult_t* result, float* distance, int32_t boundsOnly);
float SampleGroundColour_00423364(const void* position);
Vec4* GetLightColourAt_005C1160(Vec4* out, const void* position, void** outEntity, int32_t testEntities, float height);

GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);
GraphNode_t* Graph_GetNearestDarkNeighbour_00416300(GraphNode_t* node, const void* position, GraphNode_t* excluded,
                                                    int32_t acceptNode);
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
void GraphNode_t_ResetLight_0041A480(GraphNode_t* self);
int32_t GraphNode_t_SetConnectionFlags_007AA830(GraphNode_t* self, GraphNode_t* to, int32_t flags);
void* GraphConnection_t_GraphConnection_t_004152A0(GraphConnection_t* self);
void Sub_004152C0(GraphConnection_t* self);
void GraphConnection_t_Unblock_00415320(GraphConnection_t* self);
void GraphByteList_t_Free_00414B20(GraphByteList_t* self);
void GraphByteList_t_RemoveAt_004613F4(GraphByteList_t* self, int32_t index);
GraphArea_t* GraphArea_t_GetCurrentConnectedArea_0040EB83(GraphArea_t* self);
void GraphArea_t_IncrementLinkCounts_0041EFEC(AreaLink_t* link, int32_t forward, int32_t reverse);
void GraphArea_t_DecrementLinkCounts_0045F5A3(AreaLink_t* link, int32_t forward, int32_t reverse);
AreaLink_t* GraphArea_t_AddConnectedArea_004D0460(GraphArea_t* self, GraphArea_t* area, int32_t forward, int32_t reverse);
void GraphArea_t_FreeConnection_007A96E0(GraphArea_t* self, AreaLink_t* link);

void* cDBG_Debug_Ctor_0056AB90(cDBG_Debug* self);
void* aGEN_Memory_Ctor_0056ABE0(aGEN_Memory* self);
void Sub_0041BE00(modAI_Debug* self);
void Sub_0041BE70(modAI_Memory* self);

int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
void GraphNode_t_InitLight_0041AEE0(GraphNode_t* self);
void Graph_GetGridCell_0041A740(const Vec3* position, int32_t* outX, int32_t* outZ);
}
// @abi 0x004ACA20 void(ecx,s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x007B7970 void(ecx,s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D65C0 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x00423364 st0(s0)
// @abi 0x005C1160 eax(s0,s1,s2,s3,s4)
// @abi 0x004171E0 eax(s0)
// @abi 0x00416300 eax(s0,s1,s2,s3)
// @abi 0x007AA830 eax(ecx,s0,s1)

static PtrList_t* AreaLinks(GraphArea_t* area)
{
    return reinterpret_cast<PtrList_t*>(area->Links);
}

static PtrList_t* PathNodes(CGraphPath* path)
{
    return reinterpret_cast<PtrList_t*>(path->Nodes);
}

static String_t* PathName(CGraphPath* path)
{
    return reinterpret_cast<String_t*>(&path->Name);
}

static AreaLink_t* CurrentLink(GraphArea_t* area)
{
    PtrListNode_t* cursor = AreaLinks(area)->cursor;
    return cursor ? (AreaLink_t*)cursor->data : nullptr;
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

static GraphConnection_t* Connection(GraphNode_t* node, uint32_t index)
{
    return (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(node, index);
}

// The ids of the objects (doors and such) that stand on a connection.
static GraphByteList_t* ConnectionObjectIds(GraphConnection_t* connection)
{
    return reinterpret_cast<GraphByteList_t*>(connection->unk_A);
}

static bool IsDark(const GraphNode_t* node)
{
    float light = node->ForceLit ? 1.0f : node->Light;
    return light < g_DarkLightThreshold_00693878;
}

// Moves the link cursor to the link that leads to the given area. False when there is none.
// @fn 0x007A9A50 eax(ecx,s0)
extern "C" int32_t GraphArea_t_FindConnectedArea_007A9A50(GraphArea_t* self, GraphArea_t* area)
{
    PtrList_t* links = AreaLinks(self);
    links->cursor = links->head;
    AreaLink_t* first = CurrentLink(self);
    GraphArea_t* connected = first ? (GraphArea_t*)first->Area : nullptr;
    while (connected) {
        if (connected == area)
            return 1;
        if (links->cursor)
            links->cursor = links->cursor->next;
        connected = GraphArea_t_GetCurrentConnectedArea_0040EB83(self);
    }
    return 0;
}

// The name a node has in the name table, null when it has none.
// @fn 0x007A9DC0 eax(s0)
extern "C" char* Graph_GetNodeName_007A9DC0(GraphNode_t* node)
{
    if (!SortedArray_t_First_007A9790(&g_GraphNodeNames_006DE13C))
        return nullptr;

    word_t value = 0;
    do {
        if (!SortedArray_t_TryGetCurrent_00416760(&g_GraphNodeNames_006DE13C, &value))
            return nullptr;
        GraphNodeName* entry = (GraphNodeName*)value;
        if (entry->node == node)
            return entry->name.text;
    } while (SortedArray_t_Next_007A9730(&g_GraphNodeNames_006DE13C));
    return nullptr;
}

// Sets the flags of the connection between two named nodes, on request in both directions.
// True when every connection was found.
// @fn 0x007A9E50 eax(s0,s1,s2,s3)
extern "C" int32_t Graph_ConnectNodesByName_007A9E50(const char* fromName, const char* toName, int32_t flags,
                                                     int32_t bothWays)
{
    GraphNode_t* from = Graph_FindNodeByName_004171E0(fromName);
    GraphNode_t* to = Graph_FindNodeByName_004171E0(toName);
    int32_t result = GraphNode_t_SetConnectionFlags_007AA830(from, to, flags);
    if (bothWays)
        result &= GraphNode_t_SetConnectionFlags_007AA830(to, from, flags);
    return result;
}

// Queues the entities on the node's connections whose type has flag 8. Returns the queue's length.
// @fn 0x00417390 eax(s0,s1)
extern "C" uint32_t Graph_CollectConnectionObjects_00417390(GraphNode_t* node, SearchQueue_t* queue)
{
    uint32_t numConnections = node->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        GraphByteList_t* ids = ConnectionObjectIds(Connection(node, i));
        uint32_t numIds = (uint32_t)(int32_t)ids->Count;
        for (uint32_t j = 0; j < numIds; j++) {
            CEntity* entity = g_EntityInstances_00757520[((uint8_t*)ids->Data)[j]];
            if (entity && (((CTypeData*)entity->typeData)->flags & 8))
                SearchQueue_t_Push_004CFF80(queue, (word_t)entity);
        }
    }
    // The queue keeps its count where a sorted array does, so the two share the getter.
    return SortedArray_t_GetCount_00415560(reinterpret_cast<SortedArray_t*>(queue));
}

// The dark neighbour of the node that is nearest to the position; no neighbour is left out.
// @fn 0x007A9F00 eax(s0,s1,s2)
extern "C" GraphNode_t* Graph_FindDarkNeighbour_007A9F00(GraphNode_t* node, const void* position, int32_t acceptNode)
{
    return Graph_GetNearestDarkNeighbour_00416300(node, position, nullptr, acceptNode);
}

// Adds to the link counts towards another area; makes the link when there is none yet.
// @fn 0x007A9F30 void(ecx,s0,s1,s2)
extern "C" void GraphArea_t_ConnectArea_007A9F30(GraphArea_t* self, GraphArea_t* area, int32_t forward, int32_t reverse)
{
    if (GraphArea_t_FindConnectedArea_007A9A50(self, area)) {
        GraphArea_t_IncrementLinkCounts_0041EFEC(CurrentLink(self), forward, reverse);
        return;
    }
    AreaLink_t* link = GraphArea_t_AddConnectedArea_004D0460(self, area, forward, reverse);
    if (link)
        PtrList_t_PushFront_00556F10(AreaLinks(self), link);
}

// Counts an opened connection to another area, if the areas are linked.
// @fn 0x007A9FF0 void(ecx,s0,s1,s2)
extern "C" void GraphArea_t_IncrementConnection_007A9FF0(GraphArea_t* self, GraphArea_t* area, int32_t forward,
                                                         int32_t reverse)
{
    if (!forward && !reverse)
        return;
    if (GraphArea_t_FindConnectedArea_007A9A50(self, area))
        GraphArea_t_IncrementLinkCounts_0041EFEC(CurrentLink(self), forward, reverse);
}

// Counts a closed connection to another area, if the areas are linked.
// @fn 0x004343C0 void(ecx,s0,s1,s2)
extern "C" void GraphArea_t_DecrementConnection_004343C0(GraphArea_t* self, GraphArea_t* area, int32_t forward,
                                                         int32_t reverse)
{
    if (!forward && !reverse)
        return;
    if (GraphArea_t_FindConnectedArea_007A9A50(self, area))
        GraphArea_t_DecrementLinkCounts_0045F5A3(CurrentLink(self), forward, reverse);
}

// Empties the path and forgets its cost.
// @fn 0x00434620 void(ecx)
extern "C" void CGraphPath_Clear_00434620(CGraphPath* self)
{
    PtrList_t_Clear_00605A80(PathNodes(self));
    self->TotalCost = 0;
}

// Works out every node's light and lists the dark nodes.
// @fn 0x00417EF0 void()
extern "C" void Graph_InitNodeLights_00417EF0()
{
    PtrList_t_Clear_00605A80(&g_DarkNodes_006DE160);
    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++) {
        GraphNode_t_InitLight_0041AEE0(&g_GraphNodes_006DE0EC[i]);
        GraphNode_t* node = &g_GraphNodes_006DE0EC[i];
        if (IsDark(node))
            PtrList_t_PushFront_00556F10(&g_DarkNodes_006DE160, node);
    }
}

// Gives the node its default light back, and updates the list of dark nodes if that changed it.
// @fn 0x00418060 void(s0)
extern "C" void Graph_ResetNodeLight_00418060(GraphNode_t* node)
{
    bool wasDark = IsDark(node);
    GraphNode_t_ResetLight_0041A480(node);
    bool isDark = IsDark(node);
    if (wasDark == isDark)
        return;

    if (wasDark)
        PtrList_t_RemoveData_005F4450(&g_DarkNodes_006DE160, node);
    else
        PtrList_t_PushFront_00556F10(&g_DarkNodes_006DE160, node);
    g_DarkNodesChangeTime_006DE0F4 = (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// Turns the last search's result into a node list by following the parent links back from the end.
// @fn 0x007AA260 eax(s0)
extern "C" int32_t Graph_BuildPath_007AA260(PtrList_t* nodes)
{
    PtrList_t_Clear_00605A80(nodes);
    if (!g_GraphPathStartNode_006DE0F8 || !g_GraphPathEndNode_006DE0FC)
        return 0;
    for (GraphNode_t* node = g_GraphPathEndNode_006DE0FC; node; node = (GraphNode_t*)node->Parent)
        PtrList_t_PushFront_00556F10(nodes, node);
    return 1;
}

// Frees all links to other areas.
// @fn 0x00416570 void(ecx)
extern "C" void GraphArea_t_FreeConnections_00416570(GraphArea_t* self)
{
    PtrList_t* links = AreaLinks(self);
    links->cursor = links->head;
    AreaLink_t* link = CurrentLink(self);
    while (link) {
        GraphArea_t_FreeConnection_007A96E0(self, link);
        LinkedList_t_Remove_004EBA80(links, links->cursor);
        link = (AreaLink_t*)List_t_GetCurrent_004154A0(links);
    }
}

// An empty, unnamed path.
// @fn 0x007AA630 eax(ecx)
extern "C" CGraphPath* CGraphPath_CGraphPath_007AA630(CGraphPath* self)
{
    self->vtable = (void**)vt_CGraphPath_0063BC8C;
    PtrList_t* nodes = PathNodes(self);
    nodes->count = 0;
    nodes->head = nullptr;
    nodes->tail = nullptr;
    nodes->cursor = nullptr;
    String_t_String_t_005FDA60(PathName(self));
    self->IsNamed = 0;
    self->TotalCost = 0;
    self->IsOpen = 1;
    return self;
}

// The path's destructor.
// @fn 0x004187B0 void(ecx)
extern "C" void CGraphPath_Dtor_004187B0(CGraphPath* self)
{
    self->vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40(PathName(self));
    PtrList_t_Clear_00605A80(PathNodes(self));
}

// The area's destructor. Complains when links are still allocated; the report function is
// an empty one that the linker merged with others.
// @fn 0x004188E0 void(ecx)
extern "C" void GraphArea_t_Dtor_004188E0(GraphArea_t* self)
{
    if (self->NumLinksAllocated != 0) {
        cSampleManager_SetChannelLoopPoints_004C8D70(
            (word_t)"W:\\Manhunt2_PC\\Code\\src\\ai\\graph.cpp", 4005,
            (word_t)"GraphArea destructor called, but Area Connection memory still allocated.");
    }
    PtrList_t_Clear_00605A80(reinterpret_cast<PtrList_t*>(self->Nodes));
    String_t_Dtor_005FDB40(reinterpret_cast<String_t*>(&self->Name));
    PtrList_t_Clear_00605A80(AreaLinks(self));
}

// Is an idle animation other than number 17 set? Nothing calls this; the class is a guess
// from the field's offset (?).
// @fn 0x0041953C al(ecx)
extern "C" bool Sub_0041953C(aAI_Controller* self)
{
    return self->idleAnim != 0 && self->idleAnim != 17;
}

// The node's connection that leads to the given node, or null.
// @fn 0x0041A390 eax(ecx,s0)
extern "C" GraphConnection_t* GraphNode_t_FindConnectionTo_0041A390(GraphNode_t* self, GraphNode_t* to)
{
    uint32_t numConnections = self->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        if (Connection(self, i)->Node == to)
            return Connection(self, i);
    }
    return nullptr;
}

// Is the node dark enough to hide in?
// @fn 0x0041A3D0 eax(ecx)
extern "C" int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self)
{
    return IsDark(self);
}

// How bright the ground below the node is.
// @fn 0x0041A400 st0(ecx)
extern "C" float GraphNode_t_ComputeLight_0041A400(GraphNode_t* self)
{
    return SampleGroundColour_00423364(&self->Position);
}

// Sets the node's light to the average of the light colour that falls on it now.
// @fn 0x0041A410 void(ecx)
extern "C" void GraphNode_t_UpdateDynamicLight_0041A410(GraphNode_t* self)
{
    Vec4 out;
    void* entity = nullptr;
    Vec4 colour = *GetLightColourAt_005C1160(&out, &self->Position, &entity, self->HasGround, 5.0f);
    self->Light = (float)(((double)colour.x + colour.y + colour.z) / 3.0);
}

// Takes an object off the connection that leads to the given node.
// @fn 0x0046BDB0 void(ecx,s0,s1)
extern "C" void GraphNode_t_RemoveConnectionObjectId_0046BDB0(GraphNode_t* self, GraphNode_t* to, uint32_t objectId)
{
    for (uint8_t i = 0; i < self->NumConnections; i++) {
        GraphConnection_t* connection = Connection(self, i);
        if (!connection || connection->Node != to)
            continue;

        GraphByteList_t* ids = ConnectionObjectIds(connection);
        uint32_t numIds = (uint32_t)(int32_t)ids->Count;
        const uint8_t* bytes = (const uint8_t*)ids->Data;
        for (uint32_t j = 0; j < numIds; j++) {
            if (bytes[j] == 0)
                return;
            if (bytes[j] == objectId) {
                GraphByteList_t_RemoveAt_004613F4(ids, (int32_t)j);
                return;
            }
        }
    }
}

// Allocates the node's connections as `new GraphConnection_t[count]` does: the count in
// front, then the constructed elements. A size that overflows becomes 0xFFFFFFFF.
// @fn 0x007AA7A0 void(ecx,s0)
extern "C" void GraphNode_t_AllocConnections_007AA7A0(GraphNode_t* self, uint32_t count)
{
    self->NumConnections = (uint8_t)count;
    uint64_t size = (uint64_t)count * sizeof(GraphConnection_t) + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
    if (!block) {
        self->Connections = nullptr;
        return;
    }
    block[0] = count;
    VectorConstructorIterator_004149D0(block + 1, sizeof(GraphConnection_t), count,
                                       (void*)&GraphConnection_t_GraphConnection_t_004152A0);
    self->Connections = block + 1;
}

// Sets which node a connection leads to.
// @fn 0x0041A610 void(ecx,s0,s1)
extern "C" void GraphNode_t_SetConnectionNode_0041A610(GraphNode_t* self, GraphNode_t* to, uint32_t index)
{
    if (index < self->NumConnections)
        ((GraphConnection_t*)self->Connections)[index].Node = to;
}

static int32_t GridCoordinate(float position, float origin, float scale)
{
    float cell = (float)(((double)position - origin) * scale);
    return (int32_t)(float)floor(cell);
}

static void ClampToGrid(int32_t* coordinate)
{
    if (*coordinate < 0)
        *coordinate = 0;
    else if (*coordinate > GRID_SIZE - 1)
        *coordinate = GRID_SIZE - 1;
}

// The grid cell a position lies in; positions outside the grid get the nearest edge cell.
// @fn 0x0041A740 void(s0,s1,s2)
extern "C" void Graph_GetGridCell_0041A740(const Vec3* position, int32_t* outX, int32_t* outZ)
{
    *outX = GridCoordinate(position->x, g_GraphGridMinX_006DE174, g_GraphGridScaleX_006DE170);
    *outZ = GridCoordinate(position->z, g_GraphGridMinZ_006DE17C, g_GraphGridScaleZ_006DE178);
    ClampToGrid(outX);
    ClampToGrid(outZ);
}

// Lays the 32 x 32 lookup grid over the graph's extent.
// @fn 0x0041A7F0 void(s0,s1,s2,s3)
extern "C" void Graph_SetGridBounds_0041A7F0(float minX, float minZ, float maxX, float maxZ)
{
    g_GraphGridScaleX_006DE170 = (float)(32.0 / ((double)maxX - minX));
    g_GraphGridScaleZ_006DE178 = (float)(32.0 / ((double)maxZ - minZ));
    g_GraphGridMinX_006DE174 = minX;
    g_GraphGridMinZ_006DE17C = minZ;
}

// Destroys the node's connections, last one first, and frees its object ids.
// @fn 0x0041A8B0 void(ecx)
extern "C" void GraphNode_t_FreeConnections_0041A8B0(GraphNode_t* self)
{
    GraphConnection_t* connections = (GraphConnection_t*)self->Connections;
    if (connections) {
        // The array's length is in the word before it.
        uint32_t* block = (uint32_t*)connections - 1;
        for (int32_t i = (int32_t)*block - 1; i >= 0; i--)
            Sub_004152C0(&connections[i]);
        Mem_Free_00580EF0(block);
        self->Connections = nullptr;
        self->NumConnections = 0;
    }
    GraphByteList_t_Free_00414B20(reinterpret_cast<GraphByteList_t*>(&self->ObjectIds));
}

// Sets the node's light, in a streamed level from its stored default and otherwise from the
// ground's colour, and finds out whether an entity lies within 10 units below it.
// @fn 0x0041AEE0 void(ecx)
extern "C" void GraphNode_t_InitLight_0041AEE0(GraphNode_t* self)
{
    if (g_IsLevelStreamed_00789461) {
        self->Light = self->DefaultLight;
    } else {
        float light = SampleGroundColour_00423364(&self->Position);
        self->Light = light;
        self->DefaultLight = light;
    }

    Vec4 below = {0.0f, -10.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&below, &below, &self->Position);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &self->Position, &below);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = NO_HIT_DISTANCE;
    self->HasGround = ColLine_t_FindEntityHitExClear_004D65C0(&line, 0xFFFFFF7F, 1, 0, &result, &distance, 0) != 0;
}

// Adds the dark nodes this node is connected to to the list.
// @fn 0x007AAA20 void(ecx,s0)
extern "C" void GraphNode_t_CollectDarkNeighbours_007AAA20(GraphNode_t* self, cLinkedList_t* nodes)
{
    for (uint32_t i = 0; i < self->NumConnections; i++) {
        if (GraphNode_t_IsDark_0041A3D0((GraphNode_t*)Connection(self, i)->Node))
            cLinkedList_t_Append_007B7970(nodes, Connection(self, i)->Node);
    }
}

// How many characters are at the node: hunters by their current node, the player by the node
// he occupies.
// @fn 0x007AAAB0 eax(ecx)
extern "C" int32_t GraphNode_t_CountCharactersHere_007AAAB0(GraphNode_t* self)
{
    int32_t count = 0;
    if (((CNavigation*)g_Player_00789490->navigation)->occupiedNode == self)
        count = 1;

    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    while (CAutoPed* hunter = (CAutoPed*)TakeNext(&g_Hunters_00758834)) {
        if (((CNavigation*)hunter->navigation)->m_pCurrentNode == (CNavNode*)self)
            count++;
    }
    return count;
}

// Opens all blocked connections in the list again.
// @fn 0x004382C0 void(s0)
extern "C" void Graph_UnblockConnections_004382C0(PtrList_t* connections)
{
    connections->cursor = connections->head;
    while (GraphConnection_t* connection = (GraphConnection_t*)TakeNext(connections))
        GraphConnection_t_Unblock_00415320(connection);
}

// Puts the node in the lookup grid's cell for its position.
// @fn 0x007AADF0 void(s0)
extern "C" void Graph_AddNodeToGrid_007AADF0(GraphNode_t* node)
{
    int32_t x;
    int32_t z;
    Graph_GetGridCell_0041A740(&node->Position, &x, &z);
    // The original checks for null only here, after it has used the node.
    GraphNode_t* added = node;
    if (added)
        VectorPushBack4_004ACA20(&g_GraphGridBuckets_006DEAF0[x * GRID_SIZE + z].nodes, &added);
}

// Empties the lookup grid and frees its memory.
// @fn 0x00410670 void()
extern "C" void Graph_ClearGrid_00410670()
{
    for (GraphGridBucket& bucket : g_GraphGridBuckets_006DEAF0) {
        void* memory = bucket.nodes.begin;
        bucket.nodes.begin = nullptr;
        bucket.nodes.end = nullptr;
        bucket.nodes.capacityEnd = nullptr;
        if (memory)
            Mem_Free_00580EF0(memory);
    }
}

// @fn 0x007AAE70 eax(ecx)
extern "C" modAI_Debug* modAI_Debug_modAI_Debug_007AAE70(modAI_Debug* self)
{
    cDBG_Debug_Ctor_0056AB90(self);
    self->vtable = (void**)vt_modAI_Debug_0063BD84;
    return self;
}

// Destroys the object; flag 1 also frees its memory.
// @fn 0x0041BE10 eax(ecx,s0:b)
extern "C" modAI_Debug* modAI_Debug_ScalarDeletingDtor_0041BE10(modAI_Debug* self, uint8_t flags)
{
    Sub_0041BE00(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// @fn 0x004023C0 eax(ecx)
extern "C" modAI_Memory* modAI_Memory_modAI_Memory_004023C0(modAI_Memory* self)
{
    aGEN_Memory_Ctor_0056ABE0(self);
    self->IsInitialised = 0;
    self->vtable = (void**)vt_modAI_Memory_0063BDA4;
    return self;
}

// Marks the AI memory ready for use; what it once set up is an empty function now.
// @fn 0x00432E60 void(ecx)
extern "C" void modAI_Memory_Init_00432E60(modAI_Memory* self)
{
    if (!self->IsInitialised) {
        NullStub_004E1150();
        self->IsInitialised = 1;
    }
}

// Deletes an object whose destructor is the first virtual function.
// @fn 0x0041BE80 void(s0)
extern "C" void modAI_Delete_0041BE80(void* object)
{
    if (object)
        CallThis<void>(VFUNC(object, 0x0), object, 1);
}

// Deletes an action, animation or audio task; their destructor is the fourth virtual function.
// @fn 0x0041BEA0 void(s0)
extern "C" void modAI_DeletePerformTask_0041BEA0(void* object)
{
    if (object)
        CallThis<void>(VFUNC(object, 0xC), object, 1);
}

// Destroys the object; flag 1 also frees its memory.
// @fn 0x0041C580 eax(ecx,s0:b)
extern "C" modAI_Memory* modAI_Memory_ScalarDeletingDtor_0041C580(modAI_Memory* self, uint8_t flags)
{
    Sub_0041BE70(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}
