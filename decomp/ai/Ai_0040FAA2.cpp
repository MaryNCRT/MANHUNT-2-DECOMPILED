// The AI navigation graph's small parts: nodes, connections, areas, named paths, and the
// search spots that a graph flood fill hands to the AI.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/AreaLink_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphByteList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/aAI_EntityIDArray.h"

// Remembers which two nodes a door or other object lies between.
struct GraphObjectConnection {
    int32_t objectId;
    GraphNode_t* from;
    GraphNode_t* to;
};
MH2_SIZE(GraphObjectConnection, 0xC);

// GraphConnection_t::Flags: the open states and their blocked counterparts.
enum GraphConnectionFlags : uint8_t {
    kConnectionOpenForward = 1,
    kConnectionOpenReverse = 2,
    kConnectionOpenBoth = 3,
    kConnectionBlockedForward = 4,
    kConnectionBlockedReverse = 8,
    kConnectionBlockedBoth = 0x10,
};

extern "C" {
extern uint8_t g_NumGraphObjectConnections_006DE0DE;
extern uint32_t g_NumGraphNodes_006DE0E4;
extern uint32_t g_NumGraphPaths_006DE0E8;
extern GraphNode_t* g_GraphNodes_006DE0EC;
extern CGraphPath* g_GraphPaths_006DE0F0;
extern GraphArea_t* g_GraphAreas_006DE104;
extern uint32_t g_NumGraphAreas_006DE108;
extern GraphObjectConnection* g_GraphObjectConnections_006DE10C;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
int32_t GraphNode_t_SetConnectionFlags_007AA830(GraphNode_t* self, GraphNode_t* to, int32_t flags);
uint32_t Graph_GetClimbCost_004152E0();
AiSearchSpot_t* AiSearchSpot_t_Alloc_0041BEC0();
void cAI_UniqueIdManager_t_Shutdown_00435190(void* self);

void AiSearchSpot_t_Clear_00414DD0(AiSearchSpot_t* self);
void AiSearchSpot_t_Init_0048D420(AiSearchSpot_t* self);
int32_t GraphArea_t_HasAreaId_00415340(GraphArea_t* self, int8_t areaId);
void GraphArea_t_ResetAreaIds_00415380(GraphArea_t* self);
void GraphArea_t_IncrementLinkCounts_0041EFEC(AreaLink_t* link, int32_t forward, int32_t reverse);
}
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x007AA830 eax(ecx,s0,s1)
// @abi 0x0041BEC0 eax()
// @abi 0x00435190 void(ecx)

static PtrList_t* PathNodes(CGraphPath* path)
{
    return reinterpret_cast<PtrList_t*>(path->Nodes);
}

static void* NodeData(const PtrListNode_t* node)
{
    return node ? node->data : nullptr;
}

// Is the AI identifier a player's? RegisterPlayer (00463DF0) hands out 2 and 3 to players.
// @fn 0x0040FAA2 eax(s0)
extern "C" int32_t IsPlayerIdentifier_0040FAA2(int32_t id)
{
    return id == 2 || id == 3;
}

// The entity's AI identifier, 0 without an entity.
// @fn 0x00411442 eax(s0)
extern "C" word_t CEntity_GetAiIdentifier_00411442(CEntity* entity)
{
    if (!entity)
        return 0;
    return (word_t)entity->aiIdentifier;
}

// Is the entity id in the array? FindSlot answers the array's capacity when it is
// not; this assumes a capacity of 16.
// @fn 0x004134CC eax(ecx,s0)
extern "C" int32_t aAI_EntityIDArray_Contains_004134CC(aAI_EntityIDArray* self, int32_t entityId)
{
    if (entityId == 0)
        return 0;
    return aAI_EntityIDArray_FindSlot_00440DB0(self, entityId) != 16;
}

// Frees the list's bytes.
// @fn 0x00414B20 void(ecx)
extern "C" void GraphByteList_t_Free_00414B20(GraphByteList_t* self)
{
    if (self->Data) {
        Mem_Free_00580EF0(self->Data);
        self->Data = nullptr;
        self->Count = 0;
    }
}

// Makes room for count bytes; the old block is kept when it is already large enough.
// @fn 0x007A94E0 void(ecx,s0)
extern "C" void GraphByteList_t_Alloc_007A94E0(GraphByteList_t* self, int32_t count)
{
    if (count == 0)
        return;
    if (count > self->Count) {
        Mem_Free_00580EF0(self->Data);
        self->Data = Mem_Alloc_00580ED0(count);
    }
    self->Count = (int8_t)count;
}

// Removes one entry by swapping it with the last one.
// @fn 0x004613F4 void(ecx,s0)
extern "C" void GraphByteList_t_RemoveAt_004613F4(GraphByteList_t* self, int32_t index)
{
    if (index < 0 || index >= self->Count || self->Count == 0)
        return;

    int32_t last = self->Count - 1;
    if (index != last) {
        uint8_t* bytes = (uint8_t*)self->Data;
        uint8_t removed = bytes[index];
        bytes[index] = bytes[last];
        bytes[last] = removed;
    }
    self->Count--;
}

// How lit the node is; nodes that are forced lit count as fully lit.
// @fn 0x00414D80 st0(ecx)
extern "C" float GraphNode_t_GetLight_00414D80(GraphNode_t* self)
{
    if (self->ForceLit)
        return 1.0f;
    return self->Light;
}

// Zeroes an unused spot's fields.
// @fn 0x00414DD0 void(ecx)
extern "C" void AiSearchSpot_t_Clear_00414DD0(AiSearchSpot_t* self)
{
    if (!self->IsUsed) {
        self->Node = nullptr;
        self->Light = 0.0f;
        self->Object = nullptr;
        self->Flags = 0;
    }
}

// Clears an unused spot and marks it used.
// @fn 0x0048D420 void(ecx)
extern "C" void AiSearchSpot_t_Init_0048D420(AiSearchSpot_t* self)
{
    if (!self->IsUsed) {
        AiSearchSpot_t_Clear_00414DD0(self);
        self->IsUsed = 1;
    }
}

// @fn 0x00414E10 void(ecx,s0)
extern "C" void AiSearchSpot_t_SetNode_00414E10(AiSearchSpot_t* self, GraphNode_t* node)
{
    if (self->IsUsed)
        self->Node = node;
}

// @fn 0x00414E20 eax(ecx)
extern "C" GraphNode_t* AiSearchSpot_t_GetNode_00414E20(AiSearchSpot_t* self)
{
    if (!self->IsUsed)
        return nullptr;
    return (GraphNode_t*)self->Node;
}

// @fn 0x00414E30 void(ecx,s0)
extern "C" void AiSearchSpot_t_SetObject_00414E30(AiSearchSpot_t* self, void* object)
{
    if (self->IsUsed)
        self->Object = object;
}

// @fn 0x00414E40 eax(ecx)
extern "C" void* AiSearchSpot_t_GetObject_00414E40(AiSearchSpot_t* self)
{
    if (!self->IsUsed)
        return nullptr;
    return self->Object;
}

// @fn 0x00414E50 void(ecx,s0)
extern "C" void AiSearchSpot_t_SetLight_00414E50(AiSearchSpot_t* self, float light)
{
    if (self->IsUsed)
        self->Light = light;
}

// @fn 0x00414E60 st0(ecx)
extern "C" float AiSearchSpot_t_GetLight_00414E60(AiSearchSpot_t* self)
{
    if (!self->IsUsed)
        return 0.0f;
    return self->Light;
}

// @fn 0x00414E70 void(ecx,s0:w)
extern "C" void AiSearchSpot_t_SetFlags_00414E70(AiSearchSpot_t* self, uint16_t flags)
{
    if (self->IsUsed)
        self->Flags = flags;
}

// Does the spot have all of the given flags?
// @fn 0x00437A70 eax(ecx,s0:w)
extern "C" int32_t AiSearchSpot_t_HasFlags_00437A70(AiSearchSpot_t* self, uint16_t flags)
{
    if (!self->IsUsed)
        return 0;
    if (self->Flags == 0)
        return flags == 0;
    return (self->Flags & flags) == flags;
}

// @fn 0x00414EE0 eax(s0)
extern "C" GraphNode_t* Graph_GetNode_00414EE0(int32_t index)
{
    return &g_GraphNodes_006DE0EC[index];
}

// Allocates a search spot and marks it used. A failed allocation is not checked for.
// @fn 0x00414F20 eax()
extern "C" AiSearchSpot_t* AiSearchSpot_t_Create_00414F20()
{
    AiSearchSpot_t* spot = AiSearchSpot_t_Alloc_0041BEC0();
    AiSearchSpot_t_Init_0048D420(spot);
    return spot;
}

// The bucket a node name sorts into: 0..25 for its first letter in either case, 26 for
// anything else and for an empty name.
// @fn 0x00414F40 al(s0)
extern "C" uint8_t Graph_GetNameLetter_00414F40(const char* name)
{
    if ((uint16_t)strlen(name) != 0) {
        uint8_t first = (uint8_t)name[0];
        uint8_t letter;
        if (first >= 'a' && first <= 'z')
            letter = first - 'a';
        else
            letter = first - 'A';
        if (letter < 26)
            return letter;
    }
    return 26;
}

// Sets the flags of the connection between two nodes, on request in both directions.
// Returns 1 when every connection asked for exists.
// @fn 0x0041E8E0 eax(s0,s1,s2,s3)
extern "C" int32_t Graph_ConnectNodes_0041E8E0(GraphNode_t* from, GraphNode_t* to, int32_t flags, int32_t bothWays)
{
    if (!from)
        return 0;
    if (!to)
        return 0;

    int32_t found = GraphNode_t_SetConnectionFlags_007AA830(from, to, flags);
    if (bothWays) {
        int32_t foundBack = GraphNode_t_SetConnectionFlags_007AA830(to, from, flags);
        return found && foundBack;
    }
    return found;
}

// The path with this exact name, or null.
// @fn 0x007A9650 eax(s0)
extern "C" CGraphPath* Graph_FindPathByName_007A9650(const char* name)
{
    for (uint32_t i = 0; i < g_NumGraphPaths_006DE0E8; i++) {
        // The name is a String_t inside the path; its first word is the text.
        if (strcmp((const char*)g_GraphPaths_006DE0F0[i].Name, name) == 0)
            return &g_GraphPaths_006DE0F0[i];
    }
    return nullptr;
}

// Forgets which nodes the last search visited. Returns 0 when there is no graph.
// @fn 0x00422581 eax()
extern "C" int32_t Graph_ClearSearchFlags_00422581()
{
    if (g_NumGraphNodes_006DE0E4 == 0)
        return 0;
    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++)
        g_GraphNodes_006DE0EC[i].SearchFlags = 0;
    return 1;
}

// Records the two nodes an object lies between, once per object. The table holds 100
// entries; when it fills up the last one is reused.
// @fn 0x00415230 void(s0,s1,s2)
extern "C" void Graph_AddObjectConnection_00415230(int32_t objectId, GraphNode_t* from, GraphNode_t* to)
{
    GraphObjectConnection* connections = g_GraphObjectConnections_006DE10C;
    uint8_t count = g_NumGraphObjectConnections_006DE0DE;
    for (uint8_t i = 0; i < count; i++) {
        if (connections[i].objectId == objectId)
            return;
    }

    GraphObjectConnection* added = &connections[count];
    added->objectId = objectId;
    added->from = from;
    added->to = to;
    g_NumGraphObjectConnections_006DE0DE++;
    if (g_NumGraphObjectConnections_006DE0DE == 100)
        g_NumGraphObjectConnections_006DE0DE = 99;
}

// Blocks an open connection, remembering how it was open. Climb connections are left alone.
// @fn 0x00415300 void(ecx)
extern "C" void GraphConnection_t_Block_00415300(GraphConnection_t* self)
{
    if (self->Flags == kConnectionOpenBoth)
        self->Flags = kConnectionBlockedBoth;
    else if (self->Flags == kConnectionOpenReverse)
        self->Flags = kConnectionBlockedReverse;
    else if (self->Flags == kConnectionOpenForward)
        self->Flags = kConnectionBlockedForward;
}

// Opens a blocked connection the way it was before.
// @fn 0x00415320 void(ecx)
extern "C" void GraphConnection_t_Unblock_00415320(GraphConnection_t* self)
{
    if (self->Flags == kConnectionBlockedBoth)
        self->Flags = kConnectionOpenBoth;
    else if (self->Flags == kConnectionBlockedReverse)
        self->Flags = kConnectionOpenReverse;
    else if (self->Flags == kConnectionBlockedForward)
        self->Flags = kConnectionOpenForward;
}

// Does the area answer to this id?
// @fn 0x00415340 eax(ecx,s0:b)
extern "C" int32_t GraphArea_t_HasAreaId_00415340(GraphArea_t* self, int8_t areaId)
{
    if (self->AllAreas)
        return 1;
    for (uint8_t i = 0; i < self->NumAreaIds; i++) {
        if (self->AreaIds[i] == areaId)
            return 1;
    }
    return 0;
}

// Drops every id but the area's own first one.
// @fn 0x00415380 void(ecx)
extern "C" void GraphArea_t_ResetAreaIds_00415380(GraphArea_t* self)
{
    self->AllAreas = 0;
    if (self->NumAreaIds != 0) {
        for (uint8_t i = 1; i < self->NumAreaIds; i++)
            self->AreaIds[i] = -1;
        self->NumAreaIds = 1;
    }
}

// Frees a link record made by AddConnectedArea.
// @fn 0x007A96E0 void(ecx,s0)
extern "C" void GraphArea_t_FreeConnection_007A96E0(GraphArea_t* self, AreaLink_t* link)
{
    if (self->NumLinksAllocated != 0) {
        Mem_Free_00580EF0(link);
        self->NumLinksAllocated--;
    }
}

// Counts another node connection over this link, per direction. A method that never uses its area.
// @fn 0x0041EFEC void(s0,s1,s2)
extern "C" void GraphArea_t_IncrementLinkCounts_0041EFEC(AreaLink_t* link, int32_t forward, int32_t reverse)
{
    if (!link)
        return;
    if (forward)
        link->ForwardCount++;
    if (reverse)
        link->ReverseCount++;
}

// Takes a node connection off this link again, per direction, never below zero.
// @fn 0x0045F5A3 void(s0,s1,s2)
extern "C" void GraphArea_t_DecrementLinkCounts_0045F5A3(AreaLink_t* link, int32_t forward, int32_t reverse)
{
    if (!link)
        return;
    if (forward && link->ForwardCount != 0)
        link->ForwardCount--;
    if (reverse && link->ReverseCount != 0)
        link->ReverseCount--;
}

// The connected area at the link list's cursor, or null.
// @fn 0x0040EB83 eax(ecx)
extern "C" GraphArea_t* GraphArea_t_GetCurrentConnectedArea_0040EB83(GraphArea_t* self)
{
    PtrList_t* links = reinterpret_cast<PtrList_t*>(self->Links);
    AreaLink_t* link = (AreaLink_t*)NodeData(links->cursor);
    if (!link)
        return nullptr;
    return (GraphArea_t*)link->Area;
}

// Marks a used spot unused (the shutdown is code shared with other classes).
// @fn 0x00415D60 void(ecx)
extern "C" void AiSearchSpot_t_Term_00415D60(AiSearchSpot_t* self)
{
    if (self->IsUsed)
        cAI_UniqueIdManager_t_Shutdown_00435190(self);
}

// Prepares a path search between two positions. The search gives up beyond a cost of
// costScale per unit of Manhattan distance, plus two climbs.
// @fn 0x00415FC0 eax(ecx,s0,s1,s2,s3:b)
extern "C" GraphPathRequest_t* GraphPathRequest_t_SetFromNodes_00415FC0(GraphPathRequest_t* self, const Vec3* from,
                                                                       const Vec3* to, float costScale,
                                                                       bool allowPartial)
{
    self->BestEstimate = 0;
    self->AllowPartial = allowPartial;
    self->BestNode = nullptr;
    self->BestCost = 0;

    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, from, to);
    uint32_t climbCost = Graph_GetClimbCost_004152E0();

    float distance = (float)(fabs(delta.y) + fabs(delta.x) + fabs(delta.z));
    int64_t cost = (int64_t)((double)distance * costScale);
    self->MaxCost = (uint32_t)cost + climbCost * 2;
    return self;
}

// Undoes every association between areas that scripts have made.
// @fn 0x004162C0 void()
extern "C" void Graph_ResetAreaIds_004162C0()
{
    for (uint32_t i = 0; i < g_NumGraphAreas_006DE108; i++) {
        // The original checks the address of the element, not the array.
        GraphArea_t* area = (GraphArea_t*)((uintptr_t)g_GraphAreas_006DE104 + i * sizeof(GraphArea_t));
        if (area)
            GraphArea_t_ResetAreaIds_00415380(area);
    }
}

// Returns the node at the cursor and moves the cursor on. On a closed path, whose last node
// is its first again, the end is skipped: the cursor goes to the head and that node is returned.
// @fn 0x00416490 eax(ecx)
extern "C" GraphNode_t* CGraphPath_GetNextLooped_00416490(CGraphPath* self)
{
    PtrList_t* nodes = PathNodes(self);
    if (!self->IsOpen && NodeData(nodes->cursor) == NodeData(nodes->tail)) {
        nodes->cursor = nodes->head;
        return (GraphNode_t*)NodeData(nodes->cursor);
    }

    PtrListNode_t* current = nodes->cursor;
    if (!current)
        return nullptr;
    GraphNode_t* node = (GraphNode_t*)current->data;
    nodes->cursor = current->next;
    return node;
}

// Moves the cursor to the next node; a closed path goes from its last node to the head.
// @fn 0x004C6AB0 void(ecx)
extern "C" void CGraphPath_StepForward_004C6AB0(CGraphPath* self)
{
    PtrList_t* nodes = PathNodes(self);
    if (!self->IsOpen && NodeData(nodes->cursor) == NodeData(nodes->tail)) {
        nodes->cursor = nodes->head;
        return;
    }
    if (nodes->cursor)
        nodes->cursor = nodes->cursor->next;
}

// Moves the cursor to the previous node; a closed path goes from its first node to the tail.
// @fn 0x007A99E0 void(ecx)
extern "C" void CGraphPath_StepBackward_007A99E0(CGraphPath* self)
{
    PtrList_t* nodes = PathNodes(self);
    if (!self->IsOpen && NodeData(nodes->cursor) == NodeData(nodes->head)) {
        nodes->cursor = nodes->tail;
        return;
    }
    if (nodes->cursor)
        nodes->cursor = nodes->cursor->prev;
}

// Lets the area answer to another id as well. The original does not check for a full list.
// @fn 0x0041ED50 void(ecx,s0)
extern "C" void GraphArea_t_AddAreaId_0041ED50(GraphArea_t* self, int32_t areaId)
{
    if (!GraphArea_t_HasAreaId_00415340(self, (int8_t)areaId)) {
        self->AreaIds[self->NumAreaIds] = (int8_t)areaId;
        self->NumAreaIds++;
    }
}

// Makes the link record for a newly connected area; the caller puts it in the list.
// Null when out of memory.
// @fn 0x004D0460 eax(ecx,s0,s1,s2)
extern "C" AreaLink_t* GraphArea_t_AddConnectedArea_004D0460(GraphArea_t* self, GraphArea_t* area, int32_t forward,
                                                           int32_t reverse)
{
    AreaLink_t* link = (AreaLink_t*)Mem_Alloc_00580ED0(sizeof(AreaLink_t));
    if (!link)
        return nullptr;

    self->NumLinksAllocated++;
    link->ForwardCount = 0;
    link->ReverseCount = 0;
    link->Area = area;
    GraphArea_t_IncrementLinkCounts_0041EFEC(link, forward, reverse);
    return link;
}
