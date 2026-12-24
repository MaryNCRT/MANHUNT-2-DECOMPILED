// Loading compiled script programs ("chunk" files), starting and stopping the scripts of an entity,
// the per-frame update of all script managers, and part of the virtual machine's opcodes.
//
// A program file is a run of chunks: a 4-letter tag, a 32-bit size, then the data. NAME, DATA, CODE,
// ENTT (what the script belongs to), SCPT (table of script entry points) and SMEM (memory needed).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPtrArray_t.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/ScriptProgram_t.h"
#include "mh2/classes/ScriptSymbol_t.h"

// CScriptVM::state
enum ScriptState : int32_t {
    kScriptHalted = 0,  // (?) set by opcodes the machine does not support
    kScriptRunning = 1,
    kScriptStopped = 2,
    kScriptRunToEnd = 5,  // runs without a time limit
};

// Slots of CEScriptManager::eventVms
enum ScriptEventSlot : int32_t {
    kEventOnCreate = 0,
    kEventLevelStart2 = 78,  // (?) a second script that InitLevelManager runs once
    kNumEventSlots = 104,
};

// CEScriptManager_Process returns this when the manager has nothing left to run.
const int32_t kManagerFinished = 2;

const uint32_t kNoTimeLimit = 0xFFFFFFFF;
const int32_t kChunkNotFound = -1;

// Vtable offsets of the file streams
enum : uint32_t {
    kStreamGetSize = 0x8,
    kStreamRead = 0xC,  // (buffer, size), returns the bytes read
    kStreamClose = 0x18,
};

struct ChunkHeader {
    char tag[4];
    int32_t size;  // of the data that follows
};
MH2_SIZE(ChunkHeader, 8);

extern "C" {
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);

CEntity* FindEntityByName_004EC530(const char* name);
CEntity* SpawnStoredEntity_00523F90(const char* name);

PtrListNode_t* CPtrArray_t_AddHead_005DF6E0(CPtrArray_t* self, void* data);
PtrListNode_t* CPtrArray_t_AddTail_005DF780(CPtrArray_t* self, void* data);
void CPtrArray_t_Remove_005DFA30(CPtrArray_t* self, PtrListNode_t* node);
void CPtrArray_t_Clear_005DFD40(CPtrArray_t* self);

ScriptProgram_t* ScriptProgram_t_Construct_005D2370(ScriptProgram_t* self);
void* ScriptProgram_t_Allocate_005D23C0(uint32_t size, int32_t extraSize);
void* ScriptProgram_t_CloneGlobals_005D23E0(ScriptProgram_t* self);
CScriptVM* ScriptProgram_t_CreateVMForEntity_005D2480(ScriptProgram_t* self, void* entity, const char* entityName);
int32_t ScriptProgram_t_ReadEntityChunk_005D24E0(ScriptProgram_t* self, const uint8_t* file, int32_t offset,
                                                 int32_t* unused);
int32_t ScriptProgram_t_IsNamed_005D2520(ScriptProgram_t* self, const char* name);
int32_t ScriptProgram_t_FindChunk_005DE7D0(const uint8_t* file, const char* tag, int32_t size);
int32_t ScriptProgram_t_GetMemorySize_005DE870(const uint8_t* file, int32_t size);
ScriptProgram_t* FindEntityProgram_005DEC10(const char* entityName);

CEScriptManager* CEScriptManager_Construct_005E01A0(CEScriptManager* self);
CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName);
int32_t CEScriptManager_RunOnCreate_005DF490(CEScriptManager* self);
int32_t CEScriptManager_LoadLevelScript_005DFAC0(CEScriptManager* self, const char* levelName);
void CEScriptManager_DestroyVM_005DFB50(CEScriptManager* self, CScriptVM* vm, int32_t freeVm);
int32_t CEScriptManager_Process_005DFD80(CEScriptManager* self, uint32_t timeLimit);
CEScriptManager* FindManager_005DF910(CEntity* entity);
CEScriptManager* CreateManager_005E04A0();
PtrListNode_t* RegisterManager_005DF900(CEScriptManager* manager);
void QueueManagerDestroy_005DFC80(CEScriptManager** manager);
void RestoreGlobals_005DF4F0(int32_t restore);
void SaveGlobals_005DF680();

CScriptVM* ScriptVM_t_ScriptVM_t_005E13F0(CScriptVM* self, void* entity, void* code, void* data, int32_t startOffset,
                                          int32_t dataSize, const char* name);
int32_t CScriptVM_IsRunning_004031B6(CScriptVM* self);
float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self);
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
void ScriptVM_t_ResetState_005E0A80(CScriptVM* self);
int32_t ScriptVM_t_Run_005E1450(CScriptVM* self, uint32_t timeLimit);
void ScriptEventQueue_t_Clear_005E1380(CScriptVM* self);

void CScriptVM_ExecuteBasicOps_005DD650(CScriptVM* self);
void CScriptVM_ExecuteMathOps_005DDFB0(CScriptVM* self);
void CScriptVM_ExecuteGameCommands1_005D2B50(CScriptVM* self);
void CScriptVM_ExecuteGameCommands2_005D4D10(CScriptVM* self);
void CScriptVM_ExecuteGameCommands3_005D6BA0(CScriptVM* self);
void CScriptVM_ExecuteGameCommands4_005DA490(CScriptVM* self);

extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern PtrList_t g_Collectables_00758640;
extern CPtrArray_t g_ScriptPrograms_0078D6E4;
extern CEScriptManager* g_LevelScriptManager_0078F700;
extern uint32_t g_ScriptTicksPerTenth_0078F708;
extern int32_t g_ScriptLimitMode_0078F70C;
extern FixedPool_t g_ScriptManagerPool_0078FB10;
extern CPtrArray_t g_PendingScriptManagers_0078FB2C;  // waiting to be destroyed
extern CPtrArray_t g_ScriptManagers_0078FB3C;
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005811B0 eax(ecx,s0)
// @abi 0x0053BCC0 eax(s0,s1)
// @abi 0x004EC530 eax(s0)
// @abi 0x00523F90 eax(s0)
// @abi 0x005DF6E0 eax(ecx,s0)
// @abi 0x005DF780 eax(ecx,s0)
// @abi 0x005DFA30 void(ecx,s0)
// @abi 0x005DFD40 void(ecx)
// @abi 0x005D2370 eax(ecx)
// @abi 0x005D23C0 eax(s0,s1)
// @abi 0x005D23E0 eax(ecx)
// @abi 0x005D2480 eax(ecx,s0,s1)
// @abi 0x005D24E0 eax(ecx,s0,s1,s2)
// @abi 0x005D2520 eax(ecx,s0)
// @abi 0x005DE870 eax(s0,s1)
// @abi 0x005DEC10 eax(s0)
// @abi 0x005E01A0 eax(ecx)
// @abi 0x005DF1B0 eax(ecx,s0)
// @abi 0x005DF490 eax(ecx)
// @abi 0x005DFAC0 eax(ecx,s0)
// @abi 0x005DFB50 void(ecx,s0,s1)
// @abi 0x005DFD80 eax(ecx,s0)
// @abi 0x005DF910 eax(s0)
// @abi 0x005E04A0 eax()
// @abi 0x005DF900 eax(s0)
// @abi 0x005DFC80 void(s0)
// @abi 0x005DF4F0 void(s0)
// @abi 0x005DF680 void()
// @abi 0x005E13F0 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x004031B6 eax(ecx)
// @abi 0x005E0960 st0(ecx)
// @abi 0x005E0980 eax(ecx)
// @abi 0x005E0A80 void(ecx)
// @abi 0x005E1450 eax(ecx,s0)
// @abi 0x005E1380 void(ecx)
// @abi 0x005DD650 void(ecx)
// @abi 0x005DDFB0 void(ecx)
// @abi 0x005D2B50 void(ecx)
// @abi 0x005D4D10 void(ecx)
// @abi 0x005D6BA0 void(ecx)
// @abi 0x005DA490 void(ecx)

// ---- Lists with a built-in cursor ----

// Returns the item under the list's cursor and moves on; null at the end.
template <class Item, class List> static Item* NextItem(List& list)
{
    PtrListNode_t* node = list.cursor;
    if (node == nullptr) {
        return nullptr;
    }
    list.cursor = node->next;
    return (Item*)node->data;
}

template <class Item, class List> static Item* FirstItem(List& list)
{
    list.cursor = list.head;
    return NextItem<Item>(list);
}

// Calls a manager's deleting destructor.
static void DeleteManager(CEScriptManager* manager)
{
    CallThis<void>(VFUNC(manager, 0), manager, 1);
}

// Allocates and constructs a manager. Null if the pool is full.
static CEScriptManager* NewManager()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_ScriptManagerPool_0078FB10, sizeof(CEScriptManager));
    return memory != nullptr ? CEScriptManager_Construct_005E01A0((CEScriptManager*)memory) : nullptr;
}

// ---- Program files ----

// Fills the program from a file in memory. Name, data and code go into the memory that follows the
// object, one after the other; the symbol table gets its own block. False if a chunk other than
// DATA is missing.
// @fn 0x005D2550 eax(ecx,s0,s1)
extern "C" int32_t ScriptProgram_t_Parse_005D2550(ScriptProgram_t* self, const uint8_t* file, int32_t size)
{
    int32_t chunk = ScriptProgram_t_FindChunk_005DE7D0(file, "NAME", size);
    if (chunk == kChunkNotFound) {
        return 0;
    }
    uint8_t* memory = (uint8_t*)(self + 1);
    self->name = (char*)memory;
    self->nameLength = AT(uint16_t, file + chunk, 4);
    memcpy(self->name, file + chunk + 8, self->nameLength);
    // Each part advances by the chunk's full 32-bit size, though only the low 16 bits are kept.
    memory += AT(int32_t, file + chunk, 4);

    chunk = ScriptProgram_t_FindChunk_005DE7D0(file, "DATA", size);
    if (chunk != kChunkNotFound) {
        self->data = memory;
        self->dataSize = AT(uint16_t, file + chunk, 4);
        memset(self->data, 0xDA, self->dataSize);
        memcpy(self->data, file + chunk + 8, self->dataSize);
        memory += AT(int32_t, file + chunk, 4);
    }

    chunk = ScriptProgram_t_FindChunk_005DE7D0(file, "CODE", size);
    if (chunk == kChunkNotFound) {
        return 0;
    }
    self->code = memory;
    self->codeSize = AT(uint16_t, file + chunk, 4);
    memset(self->code, 0xC0, self->codeSize);
    memcpy(self->code, file + chunk + 8, self->codeSize);

    chunk = ScriptProgram_t_FindChunk_005DE7D0(file, "ENTT", size);
    if (chunk == kChunkNotFound) {
        return 0;
    }
    self->entityChunkSize = AT(uint16_t, file + chunk, 4);
    int32_t unused = size;
    if (ScriptProgram_t_ReadEntityChunk_005D24E0(self, file, chunk + 8, &unused) == -1) {
        return 0;
    }

    chunk = ScriptProgram_t_FindChunk_005DE7D0(file, "SCPT", size);
    if (chunk == kChunkNotFound) {
        return 0;
    }
    uint32_t symbolBytes = AT(uint32_t, file + chunk, 4);
    self->numSymbols = (uint16_t)(AT(uint16_t, file + chunk, 4) / sizeof(ScriptSymbol_t));
    self->symbols = (ScriptSymbol_t*)Mem_Alloc_00580ED0(
        (uint32_t)(symbolBytes / sizeof(ScriptSymbol_t) * sizeof(ScriptSymbol_t)));
    memcpy(self->symbols, file + chunk + 8, symbolBytes);
    return 1;
}

// Returns the offset of the chunk with this tag, or -1. The first chunk is looked at even if the
// file is empty.
// @fn 0x005DE7D0 eax(s0,s1,s2)
extern "C" int32_t ScriptProgram_t_FindChunk_005DE7D0(const uint8_t* file, const char* tag, int32_t size)
{
    int32_t offset = 0;
    ChunkHeader header = AT(ChunkHeader, file, 0);
    while (strncmp(tag, header.tag, sizeof(header.tag)) != 0) {
        offset += header.size + (int32_t)sizeof(ChunkHeader);
        if (offset >= size) {
            return kChunkNotFound;
        }
        header = AT(ChunkHeader, file, offset);
    }
    return offset;
}

// Allocates a program with the extra memory its file asks for. Null if out of memory.
static ScriptProgram_t* NewProgram(const uint8_t* file, int32_t size)
{
    int32_t memorySize = ScriptProgram_t_GetMemorySize_005DE870(file, size);
    void* memory = ScriptProgram_t_Allocate_005D23C0(sizeof(ScriptProgram_t), memorySize);
    return memory != nullptr ? ScriptProgram_t_Construct_005D2370((ScriptProgram_t*)memory) : nullptr;
}

// Reads the next program from an open script file that holds several. Null at the end or on failure.
// A program that cannot be parsed is not freed.
// @fn 0x005DE990 eax(s0,s1)
extern "C" ScriptProgram_t* ReadProgram_005DE990(BufferedStream* stream, const char* /*path*/)
{
    ChunkHeader header;
    if (CallThis<int32_t>(VFUNC(stream, kStreamRead), stream, &header, (int32_t)sizeof(header)) != sizeof(header)) {
        return nullptr;
    }
    uint8_t* file = (uint8_t*)Mem_Alloc_00580ED0((uint32_t)header.size);
    int32_t bytesRead = CallThis<int32_t>(VFUNC(stream, kStreamRead), stream, file, header.size);
    if (header.size != bytesRead) {
        Mem_Free_00580EF0(file);
        return nullptr;
    }
    ScriptProgram_t* program = NewProgram(file, header.size);
    if (program != nullptr && !ScriptProgram_t_Parse_005D2550(program, file, header.size)) {
        program = nullptr;
    }
    Mem_Free_00580EF0(file);
    return program;
}

// Loads a file that holds a single program. Null on failure; as above, a program that cannot be
// parsed is not freed.
// @fn 0x005DEA60 eax(s0)
extern "C" ScriptProgram_t* LoadProgramFile_005DEA60(const char* path)
{
    BufferedStream* stream = RawFile_Open_0053BCC0(path, 1);
    if (stream == nullptr) {
        return nullptr;
    }
    int32_t size = CallThis<int32_t>(VFUNC(stream, kStreamGetSize), stream);
    ScriptProgram_t* program = nullptr;
    ChunkHeader header;
    if (CallThis<int32_t>(VFUNC(stream, kStreamRead), stream, &header, (int32_t)sizeof(header)) == sizeof(header)) {
        size -= (int32_t)sizeof(header);
        uint8_t* file = (uint8_t*)Mem_Alloc_00580ED0((uint32_t)size);
        if (CallThis<int32_t>(VFUNC(stream, kStreamRead), stream, file, size) != size) {
            CallThis<void>(VFUNC(stream, kStreamClose), stream);
            Mem_Free_00580EF0(file);
            return nullptr;
        }
        program = NewProgram(file, header.size);
        if (program != nullptr && !ScriptProgram_t_Parse_005D2550(program, file, header.size)) {
            CallThis<void>(VFUNC(stream, kStreamClose), stream);
            Mem_Free_00580EF0(file);
            return nullptr;
        }
        Mem_Free_00580EF0(file);
    }
    CallThis<void>(VFUNC(stream, kStreamClose), stream);
    return program;
}

// ---- Opcodes ----

// Opcodes 47-4A: strings.
// @fn 0x005DE310 void(ecx)
extern "C" void CScriptVM_ExecuteStringOps_005DE310(CScriptVM* self)
{
    switch (self->opcode) {
    case 0x47:
    case 0x4A:
        self->state = kScriptHalted;
        break;

    case 0x48: {  // copy; the closing zero lands one past the end if the destination is full
        int32_t destSize = (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
        char* dest = (char*)ScriptVM_t_PopIntParam_005E0980(self);
        int32_t sourceSize = (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
        const char* source = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        int32_t length = destSize < sourceSize ? destSize : sourceSize;
        memcpy(dest, source, (size_t)length);
        dest[length] = '\0';
        break;
    }

    case 0x49: {  // compare: -1, 0 or 1; the sizes are not used
        ScriptVM_t_PopIntParam_005E0980(self);
        const uint8_t* a = (const uint8_t*)ScriptVM_t_PopIntParam_005E0980(self);
        ScriptVM_t_PopIntParam_005E0980(self);
        const uint8_t* b = (const uint8_t*)ScriptVM_t_PopIntParam_005E0980(self);
        while (*a == *b && *a != 0) {
            a++;
            b++;
        }
        self->compareResult = *a == *b ? 0 : (*a < *b ? -1 : 1);
        break;
    }
    }
}

// Opcodes 4B-54: floating point; 4B, 4C and 54 do nothing. The right operand is popped first.
// 47 and 4A never get here: the dispatcher sends them to the string group.
// @fn 0x005D26F0 void(ecx)
extern "C" void CScriptVM_ExecuteFloatOps_005D26F0(CScriptVM* self)
{
    float& result = AT(float, &self->result, 0);
    switch (self->opcode) {
    case 0x47:
    case 0x4A:
        self->state = kScriptHalted;
        break;

    case 0x4D:  // integer to float
        result = (float)(int32_t)ScriptVM_t_PopIntParam_005E0980(self);
        break;

    case 0x4E: {  // compare: the difference is kept as a float
        float right = ScriptVM_t_PopFloatParam_005E0960(self);
        double left = ScriptVM_t_PopFloatParam_005E0960(self);
        AT(float, &self->compareResult, 0) = (float)(left - right);
        break;
    }

    case 0x4F:
        result = -result;
        break;

    case 0x50: {
        float right = ScriptVM_t_PopFloatParam_005E0960(self);
        double left = ScriptVM_t_PopFloatParam_005E0960(self);
        result = (float)(left + right);
        break;
    }

    case 0x51: {
        float right = ScriptVM_t_PopFloatParam_005E0960(self);
        double left = ScriptVM_t_PopFloatParam_005E0960(self);
        result = (float)(left - right);
        break;
    }

    case 0x52: {
        float right = ScriptVM_t_PopFloatParam_005E0960(self);
        double left = ScriptVM_t_PopFloatParam_005E0960(self);
        result = (float)(left * right);
        break;
    }

    case 0x53: {
        float right = ScriptVM_t_PopFloatParam_005E0960(self);
        double left = ScriptVM_t_PopFloatParam_005E0960(self);
        result = (float)(left / right);
        break;
    }
    }
}

// Reads the next opcode and hands it to the group it belongs to. Opcodes above 3D9 do nothing.
// @fn 0x005E0D80 void(ecx)
extern "C" void ScriptVM_t_DispatchOpcode_005E0D80(CScriptVM* self)
{
    int32_t opcode = AT(int32_t, self->code, self->programCounter);
    self->programCounter += 4;
    self->opcode = opcode;

    if (opcode <= 0x46) {
        CScriptVM_ExecuteBasicOps_005DD650(self);
    } else if (opcode <= 0x4A) {
        CScriptVM_ExecuteStringOps_005DE310(self);
    } else if (opcode <= 0x54) {
        CScriptVM_ExecuteFloatOps_005D26F0(self);
    } else if (opcode <= 0x75) {
        CScriptVM_ExecuteMathOps_005DDFB0(self);
    } else if (opcode <= 0x14C) {
        CScriptVM_ExecuteGameCommands1_005D2B50(self);
    } else if (opcode <= 0x1D9) {
        CScriptVM_ExecuteGameCommands2_005D4D10(self);
    } else if (opcode < 0x307) {
        CScriptVM_ExecuteGameCommands3_005D6BA0(self);
    } else if (opcode <= 0x3D9) {
        CScriptVM_ExecuteGameCommands4_005DA490(self);
    }
    self->instructionCount++;
}

// Calls a function for every dynamic entity, every static one and every collectable.
// @fn 0x005DA390 void(s0)
extern "C" void ForAllEntities_005DA390(void* callback)
{
    PtrList_t* const lists[] = {&g_DynamicEntities_00757624, &g_StaticEntities_007575EC, &g_Collectables_00758640};
    for (PtrList_t* list : lists) {
        for (CEntity* entity = FirstItem<CEntity>(*list); entity != nullptr; entity = NextItem<CEntity>(*list)) {
            CallC<void>(callback, entity);
        }
    }
}

// ---- Starting and stopping scripts ----

// Starts a script on an entity. If the entity has no such script yet, it gets the one from the first
// loaded program of that name. False if the script already runs or was not found.
// @fn 0x005DEE00 eax(s0,s1)
extern "C" int32_t StartScript_005DEE00(const char* scriptName, CEntity* entity)
{
    if (entity == nullptr) {
        return 0;
    }
    CEScriptManager* manager = FindManager_005DF910(entity);
    if (manager == nullptr) {
        manager = CreateManager_005E04A0();
    } else {
        CScriptVM* vm = CEScriptManager_FindVM_005DF1B0(manager, scriptName);
        if (vm != nullptr) {
            if (CScriptVM_IsRunning_004031B6(vm)) {
                return 0;
            }
            vm->state = kScriptRunning;
            return 1;
        }
    }

    g_ScriptPrograms_0078D6E4.cursor = g_ScriptPrograms_0078D6E4.head;
    while (g_ScriptPrograms_0078D6E4.cursor != nullptr && g_ScriptPrograms_0078D6E4.cursor->data != nullptr) {
        ScriptProgram_t* program = NextItem<ScriptProgram_t>(g_ScriptPrograms_0078D6E4);
        if (ScriptProgram_t_IsNamed_005D2520(program, scriptName)) {
            // Null (and a crash) if the program is not written for this entity.
            CScriptVM* vm = ScriptProgram_t_CreateVMForEntity_005D2480(program, entity, entity->name);
            vm->listNode = CPtrArray_t_AddHead_005DF6E0(&manager->scripts, vm);
            vm->state = kScriptRunning;
            return 1;
        }
    }
    return 0;
}

// Makes the script under the list's cursor the current one, without moving the cursor.
static void SelectScriptAtCursor(CEScriptManager* self)
{
    PtrListNode_t* node = self->scripts.cursor;
    self->currentVm = node != nullptr ? (CScriptVM*)node->data : nullptr;
}

// Makes the script with this name (any case) the current one. False if there is none.
static bool SelectScriptByName(CEScriptManager* self, const char* scriptName)
{
    self->scripts.cursor = self->scripts.head;
    SelectScriptAtCursor(self);
    while (self->currentVm != nullptr) {
        if (_stricmp(self->currentVm->name, scriptName) == 0) {
            return true;
        }
        self->currentVm = NextItem<CScriptVM>(self->scripts);
        SelectScriptAtCursor(self);
    }
    return false;
}

// Goes back to the script that was current before a search.
static void ReselectScript(CEScriptManager* self, CScriptVM* vm)
{
    self->scripts.cursor = vm->listNode;
    self->currentVm = (CScriptVM*)vm->listNode->data;
}

// Stops a script and rewinds it. False if the manager has none of that name.
// @fn 0x005DF5C0 eax(ecx,s0)
extern "C" int32_t CEScriptManager_StopScript_005DF5C0(CEScriptManager* self, const char* scriptName)
{
    if (scriptName == nullptr || *scriptName == '\0') {
        return 0;
    }
    CScriptVM* previous = self->currentVm;
    bool found = SelectScriptByName(self, scriptName);
    if (found) {
        self->currentVm->state = kScriptStopped;
        ScriptVM_t_ResetState_005E0A80(self->currentVm);
    }
    if (previous != nullptr) {
        ReselectScript(self, previous);
    }
    return found;
}

// Takes a script out of the manager and, if asked, frees it. False if there is none of that name.
// @fn 0x005DFBB0 eax(ecx,s0,s1)
extern "C" int32_t CEScriptManager_RemoveScript_005DFBB0(CEScriptManager* self, const char* scriptName, int32_t freeVm)
{
    if (scriptName == nullptr || *scriptName == '\0') {
        return 0;
    }
    CScriptVM* previous = self->currentVm;
    if (!SelectScriptByName(self, scriptName)) {
        if (previous != nullptr) {
            ReselectScript(self, previous);
        }
        return 0;
    }
    CScriptVM* vm = self->currentVm;
    bool removesPrevious = previous == vm;
    CEScriptManager_DestroyVM_005DFB50(self, vm, freeVm);
    if (previous != nullptr && !removesPrevious) {
        ReselectScript(self, previous);
    }
    return 1;
}

// Gives the manager a virtual machine for each script in the program. They all share one copy of the
// program's variables. Returns the number of scripts.
// @fn 0x005DF820 eax(ecx,s0,s1)
extern "C" int32_t CEScriptManager_AddProgramVMs_005DF820(CEScriptManager* self, ScriptProgram_t* program,
                                                          int32_t runOnCreate)
{
    self->code = program->code;
    self->globals = ScriptProgram_t_CloneGlobals_005D23E0(program);
    self->globalsSize = program->dataSize;
    self->codeSize = program->codeSize;

    int32_t numScripts = program->numSymbols;
    for (int32_t i = 0; i < numScripts; i++) {
        ScriptSymbol_t* symbol = &program->symbols[i];
        CScriptVM* vm = (CScriptVM*)Mem_Alloc_00580ED0(sizeof(CScriptVM));
        if (vm != nullptr) {
            vm = ScriptVM_t_ScriptVM_t_005E13F0(vm, self->entity, self->code, self->globals, symbol->codeOffset, 0,
                                                symbol->name);
        }
        vm->listNode = CPtrArray_t_AddHead_005DF6E0(&self->scripts, vm);  // no check for a failed allocation
        if (symbol->eventId < kNumEventSlots) {
            self->eventVms[symbol->eventId] = vm;
        }
    }
    if (runOnCreate) {
        CEScriptManager_RunOnCreate_005DF490(self);
    }
    return numScripts;
}

// Gives an entity the script written for another one, unless it already has scripts. The entity is
// spawned if it is not in the world yet. Returns the number of scripts added.
// @fn 0x005E0550 eax(s0,s1)
extern "C" int32_t CopyScriptToEntity_005E0550(const char* entityName, const char* sourceName)
{
    CEntity* entity = FindEntityByName_004EC530(entityName);
    if (entity == nullptr) {
        entity = SpawnStoredEntity_00523F90(entityName);
        if (entity == nullptr) {
            return 0;
        }
    }
    CEntity* source = FindEntityByName_004EC530(sourceName);
    if (entity == source) {
        return 0;
    }

    CEScriptManager* oldManager = FindManager_005DF910(entity);
    CEScriptManager* sourceManager = FindManager_005DF910(source);
    if (sourceManager != nullptr && sourceManager->eventVms[kEventOnCreate] != nullptr && oldManager != nullptr &&
        oldManager->eventVms[kEventOnCreate] != nullptr) {
        // A debug message that is never shown; nothing is overwritten either.
        char message[128];
        memset(message, 0, sizeof(message));
        _snprintf(message, sizeof(message) - 1, "entity %s had an OnCreate script which will now get overwritten",
                  entityName);
    }
    if (oldManager != nullptr) {
        return 0;
    }

    ScriptProgram_t* program = FindEntityProgram_005DEC10(sourceName);
    if (program == nullptr) {
        return 0;
    }
    CEScriptManager* manager = NewManager();
    manager->entity = entity;
    int32_t numScripts = CEScriptManager_AddProgramVMs_005DF820(manager, program, 1);
    if (numScripts == 0) {
        DeleteManager(manager);
    } else {
        manager->listNode = RegisterManager_005DF900(manager);
    }
    return numScripts;
}

// ---- All managers ----

// Destroys the level's manager and those of all entities. The game-wide one stays.
// @fn 0x005DFF70 void()
extern "C" void DestroyAllManagers_005DFF70()
{
    // Move every manager to the pending list first.
    while (g_ScriptManagers_0078FB3C.head != nullptr) {
        g_ScriptManagers_0078FB3C.cursor = g_ScriptManagers_0078FB3C.head;
        CEScriptManager* manager = (CEScriptManager*)g_ScriptManagers_0078FB3C.head->data;
        if (manager == nullptr) {
            break;
        }
        if (g_LevelScriptManager_0078F700 == manager) {
            g_LevelScriptManager_0078F700 = nullptr;
        }
        CPtrArray_t_Remove_005DFA30(&g_ScriptManagers_0078FB3C, manager->listNode);
        manager->listNode = nullptr;
        CPtrArray_t_AddTail_005DF780(&g_PendingScriptManagers_0078FB2C, manager);
    }
    if (g_LevelScriptManager_0078F700 != nullptr) {
        g_LevelScriptManager_0078F700->listNode = nullptr;
        CPtrArray_t_AddTail_005DF780(&g_PendingScriptManagers_0078FB2C, g_LevelScriptManager_0078F700);
        g_LevelScriptManager_0078F700 = nullptr;
    }

    CPtrArray_t& pending = g_PendingScriptManagers_0078FB2C;
    for (CEScriptManager* manager = FirstItem<CEScriptManager>(pending); manager != nullptr;
         manager = NextItem<CEScriptManager>(pending)) {
        DeleteManager(manager);
    }
    pending.cursor = pending.head;
    while (pending.head != nullptr) {
        CPtrArray_t_Remove_005DFA30(&pending, pending.head);
    }
    pending.count = 0;
    pending.head = nullptr;
    pending.tail = nullptr;
    pending.cursor = nullptr;
}

// Runs the level's scripts and, if asked, those of all entities, then destroys the managers that
// are waiting for it.
// @fn 0x005E0080 void(s0)
extern "C" void ProcessAll_005E0080(int32_t runEntityScripts)
{
    g_ScriptManagers_0078FB3C.cursor = g_ScriptManagers_0078FB3C.head;
    CEScriptManager* level = g_LevelScriptManager_0078F700;
    if (level != nullptr && level->scripts.count != 0) {
        CEScriptManager_Process_005DFD80(level, g_ScriptTicksPerTenth_0078F708);
    }
    if (runEntityScripts) {
        while (CEScriptManager* manager = NextItem<CEScriptManager>(g_ScriptManagers_0078FB3C)) {
            if (CEScriptManager_Process_005DFD80(manager, g_ScriptTicksPerTenth_0078F708) == kManagerFinished) {
                QueueManagerDestroy_005DFC80(&manager);
            }
        }
    }
    CPtrArray_t& pending = g_PendingScriptManagers_0078FB2C;
    pending.cursor = pending.head;
    while (CEScriptManager* manager = NextItem<CEScriptManager>(pending)) {
        DeleteManager(manager);
    }
    CPtrArray_t_Clear_005DFD40(&pending);
}

// Runs one of the level's scripts to its end, then frees it. Its event slot is not cleared.
static void RunLevelScriptOnce(CScriptVM* vm, int32_t restoreGlobals)
{
    vm->state = kScriptRunToEnd;
    ScriptVM_t_Run_005E1450(vm, kNoTimeLimit);
    if (!restoreGlobals) {
        SaveGlobals_005DF680();
    }
    CPtrArray_t_Remove_005DFA30(&g_LevelScriptManager_0078F700->scripts, vm->listNode);
    ScriptEventQueue_t_Clear_005E1380(vm);
    Mem_Free_00580EF0(vm);
    g_ScriptLimitMode_0078F70C = 1;
}

// Creates the level's script manager and runs its start scripts. With restoreGlobals the script
// variables saved earlier are put back first; without it they are saved after the start scripts.
// Returns the number of scripts, 0 if the level has none.
// @fn 0x005E0370 eax(s0,s1)
extern "C" int32_t InitLevelManager_005E0370(const char* levelName, int32_t restoreGlobals)
{
    CEScriptManager* manager = NewManager();
    g_LevelScriptManager_0078F700 = manager;
    int32_t numScripts = CEScriptManager_LoadLevelScript_005DFAC0(manager, levelName);
    if (numScripts == 0) {
        if (g_LevelScriptManager_0078F700 != nullptr) {
            DeleteManager(g_LevelScriptManager_0078F700);
        }
        g_LevelScriptManager_0078F700 = nullptr;
        return 0;
    }

    RestoreGlobals_005DF4F0(restoreGlobals);
    const ScriptEventSlot startScripts[] = {kEventOnCreate, kEventLevelStart2};
    for (ScriptEventSlot slot : startScripts) {
        CScriptVM* vm = g_LevelScriptManager_0078F700->eventVms[slot];
        if (vm != nullptr) {
            RunLevelScriptOnce(vm, restoreGlobals);
            numScripts = g_LevelScriptManager_0078F700->scripts.count;
        }
    }
    return numScripts;
}
