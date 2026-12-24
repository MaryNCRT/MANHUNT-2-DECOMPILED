// Loading the AI navigation graph, and the name tables of the AI's communication scripts.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphByteList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/World_t.h"

static const uint32_t GRAPH_MAGIC = 0x41494E47;  // "GNIA"
static const float MAX_FLOAT = 3.4028234663852886e+38f;  // FLT_MAX

// Bits of a connection in the file.
static const uint32_t FILE_CONNECTION_FORWARD = 1;
static const uint32_t FILE_CONNECTION_REVERSE = 2;
static const uint32_t FILE_CONNECTION_CLIMB = 4;

// GraphConnection_t::Flags
static const uint8_t CONNECTION_OPEN_FORWARD = 1;
static const uint8_t CONNECTION_OPEN_REVERSE = 2;
static const uint8_t CONNECTION_CLIMB = 0x20;

static const uint8_t NUM_NAME_LETTERS = 27;  // a..z and everything else
static const uint16_t NO_NAME_INDEX = 0xFF;

// What the graph's name table points at.
struct GraphNodeName {
    String_t name;
    GraphNode_t* node;
};
MH2_SIZE(GraphNodeName, 0xC);

// Remembers which two nodes a door or other object lies between.
struct GraphObjectConnection {
    int32_t objectId;
    GraphNode_t* from;
    GraphNode_t* to;
};
MH2_SIZE(GraphObjectConnection, 0xC);

extern "C" {
extern uint8_t vt_CGraphPath_0063BC8C[];
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern uint16_t g_GraphNameLetterIndex_006DE0A8[27];  // where each letter starts in the name table
extern uint8_t g_NumGraphObjectConnections_006DE0DE;
extern uint32_t g_NumGraphNodes_006DE0E4;
extern uint32_t g_NumGraphPaths_006DE0E8;
extern GraphNode_t* g_GraphNodes_006DE0EC;
extern CGraphPath* g_GraphPaths_006DE0F0;
extern GraphArea_t* g_GraphAreas_006DE104;
extern uint32_t g_NumGraphAreas_006DE108;
extern GraphObjectConnection* g_GraphObjectConnections_006DE10C;
extern SortedArray_t g_GraphNodeNames_006DE13C;
extern String_t g_GraphName_007595A4;

const char* Paths_GetLevelFolder_0053CF10();
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
void* Mem_Alloc_00580ED0(uint32_t size);
Heap_t* GetHeap_00580E30();
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
World_t* GetWorld_005C31C0(bool mainWorld);

void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDE20(String_t* self, const char* text);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* String_t_AppendChar_005FE030(String_t* self, char c);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);

const uint8_t* Vec3_Assign_0057FF10(void* self, const uint8_t* data);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
float Vec3Distance_0041AFE0(const Vec3* self, const Vec3* other);

PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

void SortedArray_t_Init_00446430(SortedArray_t* self, uint16_t capacity, int32_t descending);
void SortedArray_t_InsertByteKey_007AA200(SortedArray_t* self, word_t value, uint8_t key);
int32_t SortedArray_t_First_007A9790(SortedArray_t* self);
int32_t SortedArray_t_Next_007A9730(SortedArray_t* self);
int32_t SortedArray_t_GetCurrentKeyByte_00415520(SortedArray_t* self, uint8_t* outKey);
uint16_t SortedArray_t_GetCursor_00415550(SortedArray_t* self);

void GraphByteList_t_Alloc_007A94E0(GraphByteList_t* self, int32_t count);
void* GraphNode_t_GraphNode_t_0041A870(GraphNode_t* self);
void GraphNode_t_AllocConnections_007AA7A0(GraphNode_t* self, uint32_t count);
void GraphNode_t_SetConnectionNode_0041A610(GraphNode_t* self, GraphNode_t* to, uint32_t index);
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
word_t GraphNode_t_GetArea_0041A370(GraphNode_t* self);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
void* GraphArea_t_GraphArea_t_00418890(GraphArea_t* self);
void GraphArea_t_AddAreaId_0041ED50(GraphArea_t* self, int32_t areaId);
void GraphArea_t_ConnectArea_007A9F30(GraphArea_t* self, GraphArea_t* area, int32_t forward, int32_t reverse);

GraphNode_t* Graph_GetNode_00414EE0(int32_t index);
uint32_t Graph_GetClimbCost_004152E0();
uint8_t Graph_GetNameLetter_00414F40(const char* name);
void Graph_AddObjectConnection_00415230(int32_t objectId, GraphNode_t* from, GraphNode_t* to);
void Graph_AddNodeToGrid_007AADF0(GraphNode_t* node);
void Graph_SetGridBounds_0041A7F0(float minX, float minZ, float maxX, float maxZ);
}
// @abi 0x0041AFE0 st0(ecx,s0)

static GraphConnection_t* Connection(GraphNode_t* node, uint32_t index)
{
    return (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(node, index);
}

static GraphArea_t* Area(GraphNode_t* node)
{
    return (GraphArea_t*)GraphNode_t_GetArea_0041A370(node);
}

static GraphByteList_t* NodeObjectIds(GraphNode_t* node)
{
    return reinterpret_cast<GraphByteList_t*>(&node->ObjectIds);
}

// The ids of the objects (doors and such) that stand on a connection.
static GraphByteList_t* ConnectionObjectIds(GraphConnection_t* connection)
{
    return &AT(GraphByteList_t, connection, 0xA);
}

static void* NodeData(const PtrListNode_t* node)
{
    return node ? node->data : nullptr;
}

static uint32_t ReadWord(const uint8_t*& data)
{
    uint32_t value = *(const uint32_t*)data;
    data += 4;
    return value;
}

// Everything in the file is padded to whole words.
static const uint8_t* SkipPadding(const uint8_t* data, uint32_t length)
{
    uint32_t partial = length & 3;
    return partial != 0 ? data + (4 - partial) : data;
}

// Reads a zero-terminated, padded string.
static const uint8_t* ReadString(const uint8_t* data, String_t* out)
{
    CStrId_t_SetString_005FDD60(out, "");
    uint32_t length = 0;
    for (; *data != 0; data++) {
        String_t_AppendChar_005FE030(out, (char)*data);
        length++;
    }
    return SkipPadding(data + 1, length + 1);
}

// The memory for `new T[count]`: the count in front, then the elements, not constructed
// yet. A size that overflows becomes 0xFFFFFFFF.
template <class T> static T* AllocArray(uint32_t count)
{
    uint64_t size = (uint64_t)count * sizeof(T) + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
    if (!block)
        return nullptr;
    block[0] = count;
    return (T*)(block + 1);
}

// Reads one node's connections. Each has its target, its flags and the ids of the objects on it.
static const uint8_t* ReadConnections(const uint8_t* data, GraphNode_t* node)
{
    for (uint32_t i = 0; i < node->NumConnections; i++) {
        uint32_t targetIndex = ReadWord(data);
        GraphNode_t_SetConnectionNode_0041A610(node, &g_GraphNodes_006DE0EC[targetIndex], i);

        uint32_t flags = ReadWord(data);
        if (flags & FILE_CONNECTION_FORWARD)
            Connection(node, i)->Flags |= CONNECTION_OPEN_FORWARD;
        if (flags & FILE_CONNECTION_REVERSE)
            Connection(node, i)->Flags |= CONNECTION_OPEN_REVERSE;
        if (flags & FILE_CONNECTION_CLIMB)
            Connection(node, i)->Flags |= CONNECTION_CLIMB;

        uint32_t numObjects = ReadWord(data);
        GraphByteList_t_Alloc_007A94E0(ConnectionObjectIds(Connection(node, i)), numObjects);
        for (uint32_t j = 0; j < numObjects; j++) {
            uint32_t objectId = ReadWord(data);
            ((uint8_t*)ConnectionObjectIds(Connection(node, i))->Data)[j] = (uint8_t)objectId;
            Graph_AddObjectConnection_00415230(objectId, node, &g_GraphNodes_006DE0EC[targetIndex]);
        }
    }
    return data;
}

// Reads all nodes and tells the grid how far they reach. Named nodes are added to names.
static const uint8_t* ReadNodes(const uint8_t* data, int32_t version, bool allocate, String_t* text, PtrList_t* names)
{
    g_GraphObjectConnections_006DE10C = (GraphObjectConnection*)Mem_Alloc_00580ED0(100 * sizeof(GraphObjectConnection));
    g_NumGraphObjectConnections_006DE0DE = 0;
    const World_t* world = GetWorld_005C31C0(false);

    float minX = MAX_FLOAT;
    float maxX = -MAX_FLOAT;
    float minZ = MAX_FLOAT;
    float maxZ = -MAX_FLOAT;
    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++) {
        GraphNode_t* node = &g_GraphNodes_006DE0EC[i];

        data = ReadString(data, text);  // not used
        node->AreaIndex = *data;
        data += 4;

        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        data = Vec3_Assign_0057FF10(&position, data);
        if (version < 1) {
            // Old files have z up.
            float y = position.y;
            position.y = position.z;
            position.z = -y;
        }
        Vec3_Add_0060D800(&position, &position, world);  // the world starts with its origin
        node->Position.x = position.x;
        node->Position.y = position.y;
        node->Position.z = position.z;
        node->PositionW = position.w;

        if (minX > position.x)
            minX = position.x;
        if (maxX < position.x)
            maxX = position.x;
        if (minZ > position.z)
            minZ = position.z;
        if (maxZ < position.z)
            maxZ = position.z;

        data += 4;
        if (*data == 0) {
            data += 4;
        } else {
            data = ReadString(data, text);
            GraphNodeName* entry = (GraphNodeName*)Mem_Alloc_00580ED0(sizeof(GraphNodeName));
            if (entry)
                String_t_String_t_005FDA60(&entry->name);
            entry->node = node;  // the original does not check the allocation here either
            String_t_AssignString_005FDD40(&entry->name, text);
            PtrList_t_PushFront_00556F10(names, entry);
        }

        data += 4;
        uint32_t numObjects = ReadWord(data);
        GraphByteList_t_Alloc_007A94E0(NodeObjectIds(node), numObjects);
        for (uint32_t j = 0; j < numObjects; j++)
            ((uint8_t*)node->ObjectIds)[j] = (uint8_t)ReadWord(data);

        node->NumConnections = *data;
        data += 4;
        if (node->NumConnections != 0 && allocate)
            GraphNode_t_AllocConnections_007AA7A0(node, node->NumConnections);
        data = ReadConnections(data, node);

        if (version >= 1) {
            node->DefaultLight = *(const float*)(data + 4);
            data += 8;
        }
    }
    Graph_SetGridBounds_0041A7F0(minX, minZ, maxX, maxZ);
    return data;
}

// Works out what each connection costs: its length, more for a climb, double into the dark.
static void CalculateConnectionCosts()
{
    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++) {
        GraphNode_t* node = &g_GraphNodes_006DE0EC[i];
        for (uint32_t j = 0; j < node->NumConnections; j++) {
            GraphConnection_t* connection = Connection(node, j);
            float distance = Vec3Distance_0041AFE0(&node->Position, &((GraphNode_t*)connection->Node)->Position);
            connection->Distance = distance;
            uint32_t cost = (uint32_t)(int64_t)distance;

            if (connection->Flags & CONNECTION_CLIMB) {
                // Only going up is a climb.
                if (((GraphNode_t*)connection->Node)->Position.y > node->Position.y) {
                    connection->Flags = CONNECTION_CLIMB;
                    cost += Graph_GetClimbCost_004152E0();
                } else {
                    connection->Flags = CONNECTION_OPEN_FORWARD;
                }
            }
            if (GraphNode_t_IsDark_0041A3D0((GraphNode_t*)connection->Node))
                cost *= 2;
            connection->Cost = (uint16_t)cost;
        }
    }
}

static CGraphPath* NewPaths(uint32_t count)
{
    CGraphPath* paths = AllocArray<CGraphPath>(count);
    if (!paths)
        return nullptr;

    CGraphPath* path = paths;
    for (int32_t left = (int32_t)count - 1; left >= 0; left--, path++) {
        PtrList_t* nodes = reinterpret_cast<PtrList_t*>(path->Nodes);
        path->vtable = (void**)vt_CGraphPath_0063BC8C;
        nodes->count = 0;
        nodes->head = nullptr;
        nodes->tail = nullptr;
        nodes->cursor = nullptr;
        String_t_String_t_005FDA60(reinterpret_cast<String_t*>(&path->Name));
        path->IsNamed = 0;
        path->IsOpen = 1;
        path->TotalCost = 0;
    }
    return paths;
}

// Reads the named paths: a name and the indices of the nodes along it.
static const uint8_t* ReadPaths(const uint8_t* data)
{
    g_NumGraphPaths_006DE0E8 = ReadWord(data);
    if (g_NumGraphPaths_006DE0E8 == 0) {
        g_GraphPaths_006DE0F0 = nullptr;
        return data;
    }

    g_GraphPaths_006DE0F0 = NewPaths(g_NumGraphPaths_006DE0E8);
    for (uint32_t i = 0; i < g_NumGraphPaths_006DE0E8; i++) {
        char name[260];
        uint32_t length = 0;
        while (length < 256) {
            name[length] = (char)*data++;
            if (name[length] == 0)
                break;
            length++;
        }
        data = SkipPadding(data, length + 1);

        CGraphPath* path = &g_GraphPaths_006DE0F0[i];
        PtrList_t* nodes = reinterpret_cast<PtrList_t*>(path->Nodes);
        CStrId_t_SetString_005FDD60(reinterpret_cast<String_t*>(&path->Name), name);
        for (uint32_t left = ReadWord(data); left != 0; left--) {
            GraphNode_t* node = Graph_GetNode_00414EE0(ReadWord(data));
            path->TotalCost = 0;
            PtrList_t_PushFront_00556F10(nodes, node);
        }

        // A closed path names its first node again at the end. The list is in reverse order, so
        // the tail that is dropped is the first of the two.
        if (NodeData(nodes->head) == NodeData(nodes->tail)) {
            path->IsOpen = 0;
            LinkedList_t_Remove_004EBA80(nodes, nodes->tail);
            path->TotalCost = 0;
        } else {
            path->IsOpen = 1;
        }
        path->IsNamed = 1;
    }
    return data;
}

// Reads the names of the areas; at first each area carries just its own id.
static const uint8_t* ReadAreas(const uint8_t* data, String_t* text)
{
    uint32_t count = ReadWord(data);
    g_NumGraphAreas_006DE108 = count;
    GraphArea_t* areas = AllocArray<GraphArea_t>(count);
    if (areas) {
        GraphArea_t* area = areas;
        for (int32_t left = (int32_t)count - 1; left >= 0; left--)
            GraphArea_t_GraphArea_t_00418890(area++);
    }
    g_GraphAreas_006DE104 = areas;

    for (uint32_t i = 0; i < g_NumGraphAreas_006DE108; i++) {
        data = ReadString(data, text);
        String_t_AssignString_005FDD40(reinterpret_cast<String_t*>(&g_GraphAreas_006DE104[i].Name), text);
    }
    for (uint32_t i = 0; i < g_NumGraphAreas_006DE108; i++) {
        GraphArea_t_AddAreaId_0041ED50(&g_GraphAreas_006DE104[i], i);
        g_GraphAreas_006DE104[i].AllAreas = 1;
    }
    return data;
}

// Puts the nodes in the grid and in their areas, and links areas that a connection joins.
static void LinkNodesToAreas()
{
    for (uint32_t i = 0; i < g_NumGraphNodes_006DE0E4; i++) {
        GraphNode_t* node = &g_GraphNodes_006DE0EC[i];
        Graph_AddNodeToGrid_007AADF0(node);
        PtrList_t_PushFront_00556F10(reinterpret_cast<PtrList_t*>(Area(node)->Nodes), node);

        for (uint32_t j = 0; j < node->NumConnections; j++) {
            GraphArea_t* otherArea = Area((GraphNode_t*)Connection(node, j)->Node);
            if (otherArea == Area(node))
                continue;
            uint8_t flags = Connection(node, j)->Flags;
            int32_t forward = (flags & CONNECTION_OPEN_FORWARD) != 0;
            int32_t reverse = (flags & CONNECTION_OPEN_REVERSE) != 0;
            GraphArea_t_ConnectArea_007A9F30(Area(node), otherArea, forward, reverse);
        }
    }
}

// Moves the named nodes into the table sorted by first letter, and notes where each letter starts.
static void BuildNameTable(PtrList_t* names)
{
    SortedArray_t_Init_00446430(&g_GraphNodeNames_006DE13C, (uint16_t)names->count, 0);
    while (names->count > 0) {
        GraphNodeName* entry = (GraphNodeName*)NodeData(names->head);
        LinkedList_t_Remove_004EBA80(names, names->head);
        uint8_t letter = Graph_GetNameLetter_00414F40(entry->name.text);
        SortedArray_t_InsertByteKey_007AA200(&g_GraphNodeNames_006DE13C, (word_t)entry, letter);
    }

    // The letters after the last one in use keep their old index.
    SortedArray_t_First_007A9790(&g_GraphNodeNames_006DE13C);
    uint8_t key = 0;
    for (uint8_t letter = 0; letter < NUM_NAME_LETTERS; letter++) {
        if (!SortedArray_t_GetCurrentKeyByte_00415520(&g_GraphNodeNames_006DE13C, &key))
            break;
        g_GraphNameLetterIndex_006DE0A8[letter] = NO_NAME_INDEX;
        if (key != letter)
            continue;
        g_GraphNameLetterIndex_006DE0A8[letter] = SortedArray_t_GetCursor_00415550(&g_GraphNodeNames_006DE13C);
        do {
            if (!SortedArray_t_Next_007A9730(&g_GraphNodeNames_006DE13C))
                break;
            if (!SortedArray_t_GetCurrentKeyByte_00415520(&g_GraphNodeNames_006DE13C, &key))
                break;
        } while (key == letter);
    }
}

// Loads the level's AI navigation graph: nodes with their connections, named paths and areas.
// With allocate false the nodes and their connections of the last load are filled in again.
// The name is not used; the file is the one in g_GraphName. Returns false when it is missing.
// @fn 0x004189D0 al(s0,s1:b)
extern "C" bool Graph_Load_004189D0(const char* name, bool allocate)
{
    (void)name;
    if (g_GameState_006D3834 != 1)
        return true;

    String_t path;
    String_t_String_t_005FDE20(&path, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&path, &g_GraphName_007595A4);
    BufferedStream* file = RawFile_Open_0053BCC0(path.text, 1);
    if (!file) {
        String_t_Dtor_005FDB40(&path);
        return false;
    }
    uint32_t size = CallThis<uint32_t>(VFUNC(file, 0x8), file);
    uint8_t* buffer = (uint8_t*)Mem_Alloc_00580ED0(size);
    CallThis<void>(VFUNC(file, 0xC), file, buffer, size);  // read
    CallThis<void>(VFUNC(file, 0x18), file);               // close

    const uint8_t* data = buffer;
    int32_t version = 0;
    if (*(const uint32_t*)data == GRAPH_MAGIC) {
        version = *(const int32_t*)(data + 4);
        data += 8;
    }

    g_NumGraphNodes_006DE0E4 = ReadWord(data);
    if (g_NumGraphNodes_006DE0E4 == 0) {
        g_GraphNodes_006DE0EC = nullptr;  // the file's memory is never freed in this case
    } else {
        if (allocate) {
            uint32_t count = g_NumGraphNodes_006DE0E4;
            GraphNode_t* nodes = AllocArray<GraphNode_t>(count);
            if (nodes)
                VectorConstructorIterator_004149D0(nodes, sizeof(GraphNode_t), count,
                                                   (void*)&GraphNode_t_GraphNode_t_0041A870);
            g_GraphNodes_006DE0EC = nodes;
        }

        PtrList_t names = {0, nullptr, nullptr, nullptr};
        String_t text;
        String_t_String_t_005FDE50(&text, "                                ");

        data = ReadNodes(data, version, allocate, &text, &names);
        CalculateConnectionCosts();
        data = ReadPaths(data);
        ReadAreas(data, &text);
        LinkNodesToAreas();
        BuildNameTable(&names);

        Heap_t_Free_00580D80(GetHeap_00580E30(), buffer);
        String_t_Dtor_005FDB40(&text);
        names.cursor = names.head;
        while (names.head)
            LinkedList_t_Remove_004EBA80(&names, names.head);
    }
    String_t_Dtor_005FDB40(&path);
    return true;
}

struct NamedValue {
    const char* name;
    int32_t value;
};

// The value with exactly this name, or notFound.
template <uint32_t N> static int32_t FindNamedValue(const NamedValue (&table)[N], const char* name, int32_t notFound)
{
    for (const NamedValue& entry : table) {
        if (strcmp(name, entry.name) == 0)
            return entry.value;
    }
    return notFound;
}

// The communication action with this name, 41 for an unknown one.
// @fn 0x007AFF40 eax(s0)
extern "C" int32_t ParseCommsAction_007AFF40(const char* text)
{
    static const NamedValue actions[] = {
        {"CombatMelee", 1},
        {"Chase", 2},
        {"RunToInvestigate", 3},
        {"Search", 4},
        {"CallOffAlert", 5},
        {"FailedSearch", 6},
        {"ProbableHearing", 7},
        {"ProbableSighting", 8},
        {"DefiniteSighting", 9},
        {"WalkToInvestigate", 10},
        {"StopAndListen", 11},
        {"NegativeInvestigate", 12},
        {"SearchTaunt", 13},
        {"CombatTaunt", 14},
        {"ChaseTaunt", 15},
        {"HideInSafeZone", 16},
        {"JoinAttack", 20},
        {"ShoutForHelp", 17},
        {"ShoutForAssistance", 18},
        {"IdleMumbling", 19},
        {"Chatting", 21},
        {"PainHigh", 22},
        {"PainMedium", 23},
        {"PainLight", 24},
        {"PainLong", 25},
        {"PainBurning", 26},
        {"GenericDeath", 27},
        {"ExecutionDeath", 28},
        {"BurningDeath", 29},
        {"TripwireNeck", 30},
        {"Grunt", 31},
        {"Specific1", 32},
        {"Specific2", 33},
        {"FlareDeath", 34},
        {"Specific4", 35},
        {"Specific5", 36},
        {"Specific6", 37},
        {"Specific7", 38},
        {"Specific8", 39},
        {"CancelSpeech", 40},
    };
    return FindNamedValue(actions, text, 41);
}

// What a line of speech is for, by name; 69 for an unknown one.
// @fn 0x007B0C60 eax(s0)
extern "C" int32_t ParseSpeechPurpose_007B0C60(const char* text)
{
    static const NamedValue purposes[] = {
        {"Address_Many", 0},
        {"Address_Pack", 1},
        {"Start_Melee_Combat", 2},
        {"Start_Chase", 4},
        {"Start_Investigate", 3},
        {"Start_Search", 5},
        {"Probable_Hearing", 10},
        {"Probable_Sighting", 11},
        {"Definite_Sighting", 12},
        {"Call_Off_Alert", 6},
        {"Negative_Chase_Result", 8},
        {"Negative_Chase_Result_Argue", 59},
        {"Negative_Search_Result", 9},
        {"Run_To_Investigate", 13},
        {"Walk_To_Investigate", 14},
        {"Stop_And_Listen", 15},
        {"Curiosity_No_Result", 16},
        {"Taunt_Search", 17},
        {"Taunt_Combat", 21},
        {"Taunt_Chase", 22},
        {"Taunt_Safe_Zone", 24},
        {"Taunt_Death", 25},
        {"Join_Attack", 26},
        {"Enemy_Runs_In_SafeZone", 27},
        {"Chat_Statements", 31},
        {"Mumbling", 29},
        {"ShoutForHelp", 40},
        {"ShoutForAssistance", 41},
        {"Light_Pain", 42},
        {"Medium_Pain", 43},
        {"High_Pain", 44},
        {"Long_Pain", 45},
        {"Burning_Pain", 46},
        {"Generic_Death", 47},
        {"Execution_Death", 48},
        {"Burning_Death", 49},
        {"Tripwire_Neck", 50},
        {"Grunt", 51},
        {"Crawl_Reaction", 58},
        {"Specific_1", 60},
        {"Specific_2", 61},
        {"Specific_3", 62},
        {"Flare_Death", 62},
        {"Specific_4", 63},
        {"Specific_5", 64},
        {"Specific_6", 65},
        {"Specific_7", 66},
        {"Specific_8", 67},
        {"Cancel_Speech", 68},
    };
    return FindNamedValue(purposes, text, 69);
}

// Writes the name of an AI identifier. The original has the copies inlined; the buffer is
// left in eax on every path, though no caller uses it (one only saves and restores eax).
// @fn 0x0042C330 eax(s0,s1)
extern "C" char* GetIdentifierName_0042C330(int32_t id, char* name)
{
    static const char* const identifierNames[64] = {
        "None", nullptr,
        "Player1", "Player2",
        nullptr, nullptr,
        "Entity1", "Entity2", "Entity3", "Entity4", "Entity5", "Entity6",
        "Entity7", "Entity8", "Entity9", "Entity10", "Entity11", "Entity12",
        "Entity13", "Entity14", "Entity15", "Entity16", "Entity17", "Entity18",
        "Entity19", "Entity20", "Entity21", "Entity22", "Entity23", "Entity24",
        "Entity25", "Entity26", "Entity27", "Entity28", "Entity29", "Entity30",
        "Entity31", "Entity32", "Entity33", "Entity34", "Entity35", "Entity36",
        "Entity37", "Entity38", "Entity39", "Entity40", "Entity41", "Entity42",
        "Entity43", "Entity44", "Entity45", "Entity46", "Entity47", "Entity48",
        nullptr, nullptr,
        "FlockSpokesman1", "FlockSpokesman2", "FlockSpokesman3", "FlockSpokesman4",
        "FlockSpokesman5", "FlockSpokesman6", "FlockSpokesman7", "FlockSpokesman8",
    };
    const char* found = (uint32_t)id < 64 ? identifierNames[id] : nullptr;
    if (!found)
        found = "Unknown or Illegal";
    memcpy(name, found, strlen(found) + 1);
    return name;
}
