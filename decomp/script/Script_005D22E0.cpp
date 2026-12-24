// Script programs (compiled "MHLS" files), the list of loaded programs, and the script manager's
// table of event scripts.
//
// A ScriptProgram_t is one compiled script. Its target says what it belongs to: one entity, an
// entity type, a level or the whole game. A CEScriptManager belongs to one entity and holds the
// virtual machines (CScriptVM) that run that entity's scripts.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPtrArray_t.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/ScriptProgram_t.h"
#include "mh2/classes/ScriptTarget_t.h"
#include "mh2/classes/String_t.h"

// ScriptTarget_t::kind
enum ScriptTargetKind : int32_t {
    kTargetEntity = 0,
    kTargetEntityType = 1,
    kTargetLevel = 2,
};

// CScriptVM::state
enum ScriptState : int32_t {
    kScriptRunning = 1,
    kScriptRunToEnd = 5,  // CScriptVM_CanRun always lets it go on, without a time limit
};

// Slots of CEScriptManager::eventVms
enum ScriptEventSlot : int32_t {
    kEventOnEnterTrigger = 4,
    kEventOnLeaveTrigger = 5,
    kEventOnVeryHighSighting = 6,
    kEventOnHighSighting = 7,
    kEventOnMediumSighting = 8,
    kEventOnStartStunned = 25,
};

// Bits of CEntity::classFlags
enum : uint32_t {
    kClassPed = 0x3,
    kClassTrigger = 0x400001,
};

// Vtable offsets of the file streams
enum : uint32_t {
    kStreamRead = 0xC,    // (buffer, size), returns the bytes read
    kStreamClose = 0x18,
};

extern "C" {
Heap_t* GetHeap_00580E30();
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
CScriptVM* ScriptVM_t_ScriptVM_t_005E13F0(CScriptVM* self, void* entity, void* code, void* data, uint32_t codeSize,
                                          uint32_t dataSize, const char* name);
void ScriptVM_t_PushParam_005E08D0(CScriptVM* self, word_t value);
int32_t ScriptVM_t_Resume_005E1500(CScriptVM* self);
int32_t CScriptVM_IsRunning_004031B6(CScriptVM* self);
CEntity* FindEntityByName_004EC530(const char* name);
CEntity* SpawnStoredEntity_00523F90(const char* name);
void CUseable_TryAbortUse_00533880(CUseable* self, int32_t a1);
int32_t ScriptTarget_t_IsGameScript_005D22D0(ScriptTarget_t* self);
int32_t ScriptProgram_t_FindChunk_005DE7D0(const uint8_t* file, const char* tag, int32_t size);
ScriptProgram_t* LoadProgramFile_005DEA60(const char* path);
ScriptProgram_t* ReadProgram_005DE990(BufferedStream* stream, const char* path);
BufferedStream* File_Open_0053BD00(const char* path);
PtrListNode_t* CPtrArray_t_AddHead_005DF6E0(CPtrArray_t* self, void* data);
void CPtrArray_t_Remove_005DFA30(CPtrArray_t* self, PtrListNode_t* node);
void CEScriptManager_BindEventByName_005DE490(CScriptVM* vm, CEScriptManager* manager);
CEScriptManager* FindManager_005DF910(CEntity* entity);
int32_t CEScriptManager_RemoveScript_005DFBB0(CEScriptManager* self, const char* scriptName, int32_t a2);
int32_t CEScriptManager_IsCurrentScript_005DF550(CEScriptManager* self, const char* scriptName, CScriptVM* vm);
int32_t CEScriptManager_StopScript_005DF5C0(CEScriptManager* self, const char* scriptName);
int32_t StartScript_005DEE00(const char* scriptName, CEntity* entity);
CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

extern String_t g_GameScriptPath_007595BC;
extern int32_t g_CountdownMinutes_0075B72C;
extern int32_t g_CountdownSeconds_0075B730;
extern const char* g_LevelName_007895E4;
extern uint8_t g_CameraPathActive_00789794;
extern uint8_t g_CameraPathActive2_00789795;
extern char g_UniqueEntityName_0078D6B4[28];
extern ScriptProgram_t* g_GameProgram_0078D6E0;
extern CPtrArray_t g_ScriptPrograms_0078D6E4;
extern CEScriptManager* g_LevelScriptManager_0078F700;
extern int32_t g_UniqueEntityCounter_0078FB50;
}
// @abi 0x00580E30 eax()
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005E13F0 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x005E08D0 void(ecx,s0)
// @abi 0x005E1500 eax(ecx)
// @abi 0x004031B6 eax(ecx)
// @abi 0x004EC530 eax(s0)
// @abi 0x00523F90 eax(s0)
// @abi 0x00533880 void(ecx,s0)
// @abi 0x005D22D0 eax(ecx)
// @abi 0x005DE7D0 eax(s0,s1,s2)
// @abi 0x005DEA60 eax(s0)
// @abi 0x005DE990 eax(s0,s1)
// @abi 0x0053BD00 eax(s0)
// @abi 0x005DF6E0 eax(ecx,s0)
// @abi 0x005DFA30 void(ecx,s0)
// @abi 0x005DE490 void(s0,s1)
// @abi 0x005DF910 eax(s0)
// @abi 0x005DFBB0 eax(ecx,s0,s1)
// @abi 0x005DF550 eax(ecx,s0,s1)
// @abi 0x005DF5C0 eax(ecx,s0)
// @abi 0x005DEE00 eax(s0,s1)
// @abi 0x004670B0 void(s0:b)

// ---- What a program belongs to ----

// True if this is the script of the named level.
// @fn 0x005D22E0 eax(ecx,s0)
extern "C" int32_t ScriptTarget_t_IsLevelScript_005D22E0(ScriptTarget_t* self, const char* levelName)
{
    return self->kind == kTargetLevel && _stricmp(levelName, self->name) == 0;
}

// True if this is a script of the named entity.
// @fn 0x005D2310 eax(ecx,s0)
extern "C" int32_t ScriptTarget_t_IsEntityScript_005D2310(ScriptTarget_t* self, const char* entityName)
{
    return self->kind == kTargetEntity && _stricmp(entityName, self->name) == 0;
}

// True if this is a script of the named entity type.
// @fn 0x005D2340 eax(ecx,s0)
extern "C" int32_t ScriptTarget_t_IsEntityTypeScript_005D2340(ScriptTarget_t* self, const char* typeName)
{
    return self->kind == kTargetEntityType && _stricmp(typeName, self->name) == 0;
}

// ---- Programs ----

// Frees the symbol table. The name, data and code are not freed here.
// @fn 0x005D23A0 void(ecx)
extern "C" void ScriptProgram_t_Destruct_005D23A0(ScriptProgram_t* self)
{
    if (self->symbols != nullptr) {
        Mem_Free_00580EF0(self->symbols);
        self->symbols = nullptr;
    }
}

// Returns a new copy of the program's initial global variables, or null if it has none.
// @fn 0x005D23E0 eax(ecx)
extern "C" void* ScriptProgram_t_CloneGlobals_005D23E0(ScriptProgram_t* self)
{
    if (self->dataSize == 0) {
        return nullptr;
    }
    void* copy = Heap_t_Alloc_00580C30(GetHeap_00580E30(), self->dataSize);
    memcpy(copy, self->data, self->dataSize);
    return copy;
}

// Allocates a virtual machine that runs the program for an entity. Null if out of memory.
static CScriptVM* NewScriptVM(ScriptProgram_t* program, void* entity)
{
    CScriptVM* vm = (CScriptVM*)Mem_Alloc_00580ED0(sizeof(CScriptVM));
    if (vm == nullptr) {
        return nullptr;
    }
    return ScriptVM_t_ScriptVM_t_005E13F0(vm, entity, program->code, program->data, program->codeSize,
                                          program->dataSize, program->name);
}

// Creates a virtual machine for the entity if the program is a script of the named entity type.
// @fn 0x005D2420 eax(ecx,s0,s1)
extern "C" CScriptVM* ScriptProgram_t_CreateVMForType_005D2420(ScriptProgram_t* self, void* entity, const char* typeName)
{
    if (!ScriptTarget_t_IsEntityTypeScript_005D2340(&self->target, typeName)) {
        return nullptr;
    }
    return NewScriptVM(self, entity);
}

// Creates a virtual machine for the entity if the program is a script of the named entity.
// @fn 0x005D2480 eax(ecx,s0,s1)
extern "C" CScriptVM* ScriptProgram_t_CreateVMForEntity_005D2480(ScriptProgram_t* self, void* entity, const char* entityName)
{
    if (!ScriptTarget_t_IsEntityScript_005D2310(&self->target, entityName)) {
        return nullptr;
    }
    return NewScriptVM(self, entity);
}

// Reads the target (kind, then name) from the file's entity chunk; entityChunkSize is already set.
// Returns the offset just after the chunk. The size is not checked against the 64-byte name.
// @fn 0x005D24E0 eax(ecx,s0,s1,s2)
extern "C" int32_t ScriptProgram_t_ReadEntityChunk_005D24E0(ScriptProgram_t* self, const uint8_t* file, int32_t offset,
                                                            int32_t* /*unused*/)
{
    const int32_t kindSize = 4;
    int32_t nameOffset = offset + kindSize;
    self->target.kind = AT(int32_t, file, offset);
    memcpy(self->target.name, file + nameOffset, (size_t)(self->entityChunkSize - kindSize));
    return nameOffset + self->entityChunkSize - kindSize;
}

// True if the program has this name (compared over the program's name length, case-sensitive).
// @fn 0x005D2520 eax(ecx,s0)
extern "C" int32_t ScriptProgram_t_IsNamed_005D2520(ScriptProgram_t* self, const char* name)
{
    return self->name != nullptr && strncmp(name, self->name, self->nameLength) == 0;
}

// ---- Helpers of the script commands ----

// Makes a name "SCE(0000)", "SCE(0001)", ... that no entity has yet. Returns a static buffer.
// @fn 0x005D2890 eax()
extern "C" char* MakeUniqueEntityName_005D2890()
{
    memset(g_UniqueEntityName_0078D6B4, 0, sizeof(g_UniqueEntityName_0078D6B4));
    do {
        int32_t number = g_UniqueEntityCounter_0078FB50++;
        _snprintf(g_UniqueEntityName_0078D6B4, sizeof(g_UniqueEntityName_0078D6B4) - 1, "SCE(%04d)", number);
    } while (FindEntityByName_004EC530(g_UniqueEntityName_0078D6B4) != nullptr);
    return g_UniqueEntityName_0078D6B4;
}

// True while a scripted camera path plays (either of its two flags).
// @fn 0x005D4CF0 eax()
extern "C" int32_t IsCameraPathActive_005D4CF0()
{
    return g_CameraPathActive_00789794 != 0 || g_CameraPathActive2_00789795 != 0;
}

// Script command: makes the object unusable. If someone is using it, tries to end that use.
// @fn 0x005D6AF0 void(ecx)
extern "C" void DisableUse_005D6AF0(CUseable* self)
{
    bool inUse = self->user != nullptr;
    self->canToggle = true;  // the header's name is wrong: this flag means "use disabled"
    if (inUse) {
        CUseable_TryAbortUse_00533880(self, 1);
    }
}

// True when the on-screen countdown has reached 0:00.
// @fn 0x005D6B80 eax()
extern "C" int32_t IsCountdownFinished_005D6B80()
{
    return g_CountdownMinutes_0075B72C == 0 && g_CountdownSeconds_0075B730 == 0;
}

// Sets an unknown ped value to 5 if the entity has all three low class bits and ped flag 0x4000000.
// Nothing calls it.
// @fn 0x005DA250 void(s0)
extern "C" void SetPedField310_005DA250(CPed* ped)
{
    if ((ped->classFlags & 7) == 7 && (ped->pedFlags & 0x4000000) != 0) {
        AT(float, ped, 0x310) = 5.0f;
    }
}

// Formats a message about a script parameter of the wrong type. The text is then dropped: the
// original has no output call left.
// @fn 0x00416636 void(s0,s1,ecx)
extern "C" void ReportTypeMismatch_00416636(int32_t variable, int32_t requiredType, int32_t foundType)
{
    int32_t types[2] = {requiredType, foundType};
    const char* names[2] = {nullptr, nullptr};  // left uninitialised for unknown types in the original
    for (int i = 0; i < 2; i++) {
        switch (types[i]) {
        case 0: names[i] = "Integer"; break;
        case 1: names[i] = "Float"; break;
        case 2: names[i] = "Char PTR"; break;
        case 3: names[i] = "Undefined"; break;
        }
    }
    char message[128];
    _snprintf(message, sizeof(message), "Required tType of %d. script variable: %s.\nFound type: %s", variable, names[0],
              names[1]);
}

// Makes a string the command's result and pushes it: first the pointer, then the length.
// @fn 0x005DA350 void(ecx,s0)
extern "C" void CScriptVM_PushString_005DA350(CScriptVM* self, const char* text)
{
    AT(word_t, self, 0x3C) = (word_t)text;  // CScriptVM::result, here a pointer
    word_t length = strlen(text);
    ScriptVM_t_PushParam_005E08D0(self, (word_t)text);
    ScriptVM_t_PushParam_005E08D0(self, length);
}

// ---- Script files ----

// Reads the 8-byte file header: "MHLS", then two 16-bit version numbers. Closes the stream if it
// is too short.
// @fn 0x005DE3E0 edxeax(s0)
extern "C" uint64_t ReadScriptFileHeader_005DE3E0(BufferedStream* stream)
{
    uint32_t magic = 0;
    uint32_t versions = 0;
    if (CallThis<int32_t>(VFUNC(stream, kStreamRead), stream, &magic, 4) != 4 ||
        CallThis<int32_t>(VFUNC(stream, kStreamRead), stream, &versions, 4) != 4) {
        CallThis<void>(VFUNC(stream, kStreamClose), stream);
    }
    return magic | ((uint64_t)versions << 32);
}

// True if the header is that of a script file of version 3.9.
// @fn 0x005DE450 eax(s0)
extern "C" int32_t CheckScriptFileHeader_005DE450(const char* header)
{
    return strncmp(header, "MHLS", 4) == 0 && AT(int16_t, header, 4) == 3 && AT(int16_t, header, 6) == 9;
}

// Returns the value in the program file's SMEM chunk (how much memory the script needs), or -1.
// @fn 0x005DE870 eax(s0,s1)
extern "C" int32_t ScriptProgram_t_GetMemorySize_005DE870(const uint8_t* file, int32_t size)
{
    int32_t chunk = ScriptProgram_t_FindChunk_005DE7D0(file, "SMEM", size);
    if (chunk == -1) {
        return -1;
    }
    return AT(int32_t, file + chunk, 8);
}

// ---- Scripts by entity name ----

// The script manager of the named entity, or null.
static CEScriptManager* FindManagerByEntityName(const char* entityName)
{
    CEntity* entity = FindEntityByName_004EC530(entityName);
    return entity != nullptr ? FindManager_005DF910(entity) : nullptr;
}

// Removes a script from the named entity, or from the level if the name is the level's.
// @fn 0x005DE8A0 eax(s0,s1,s2)
extern "C" int32_t RemoveScriptFrom_005DE8A0(const char* scriptName, const char* entityName, int32_t a3)
{
    if (_stricmp(entityName, g_LevelName_007895E4) == 0) {
        CEScriptManager* levelManager = g_LevelScriptManager_0078F700;
        if (levelManager == nullptr || CEScriptManager_FindVM_005DF1B0(levelManager, scriptName) == nullptr) {
            return 0;
        }
        return CEScriptManager_RemoveScript_005DFBB0(levelManager, scriptName, a3);
    }
    CEScriptManager* manager = FindManagerByEntityName(entityName);
    return manager != nullptr ? CEScriptManager_RemoveScript_005DFBB0(manager, scriptName, a3) : 0;
}

// True if the virtual machine is the one running the named script of the named entity.
// @fn 0x005DE920 eax(s0,s1,s2)
extern "C" int32_t IsScriptOnEntity_005DE920(const char* scriptName, const char* entityName, CScriptVM* vm)
{
    CEScriptManager* manager = FindManagerByEntityName(entityName);
    return manager != nullptr ? CEScriptManager_IsCurrentScript_005DF550(manager, scriptName, vm) : 0;
}

// Stops a script of the named entity. True if it was found.
// @fn 0x005DE960 eax(s0,s1)
extern "C" int32_t StopScriptOnEntity_005DE960(const char* scriptName, const char* entityName)
{
    CEScriptManager* manager = FindManagerByEntityName(entityName);
    return manager != nullptr ? CEScriptManager_StopScript_005DF5C0(manager, scriptName) : 0;
}

// Opens a script file and checks its header; the stream goes to *outStream. False on failure.
// A file too short for the header is closed twice, here and in ReadScriptFileHeader (original bug).
// @fn 0x005DEB90 eax(s0,s1)
extern "C" int32_t OpenScriptFile_005DEB90(const char* path, BufferedStream** outStream)
{
    BufferedStream* stream = File_Open_0053BD00(path);
    *outStream = stream;
    if (stream == nullptr) {
        return 0;
    }
    uint64_t header = ReadScriptFileHeader_005DE3E0(stream);
    if (!CheckScriptFileHeader_005DE450((const char*)&header)) {
        CallThis<void>(VFUNC(*outStream, kStreamClose), *outStream);
        return 0;
    }
    return 1;
}

// ---- The list of loaded programs ----

// The list keeps its own cursor; these two walk it as the original's inlined iterator does.
static void RewindPrograms()
{
    g_ScriptPrograms_0078D6E4.cursor = g_ScriptPrograms_0078D6E4.head;
}

// Returns the program under the cursor and moves on; null at the end.
static ScriptProgram_t* NextProgram()
{
    PtrListNode_t* node = g_ScriptPrograms_0078D6E4.cursor;
    if (node == nullptr || node->data == nullptr) {
        return nullptr;
    }
    ScriptProgram_t* program = (ScriptProgram_t*)node->data;
    g_ScriptPrograms_0078D6E4.cursor = node->next;
    return program;
}

// Finds the first loaded script of the named entity.
// @fn 0x005DEC10 eax(s0)
extern "C" ScriptProgram_t* FindEntityProgram_005DEC10(const char* entityName)
{
    RewindPrograms();
    while (ScriptProgram_t* program = NextProgram()) {
        if (ScriptTarget_t_IsEntityScript_005D2310(&program->target, entityName)) {
            return program;
        }
    }
    return nullptr;
}

// Finds the loaded script of the named level.
// @fn 0x005DEC60 eax(s0)
extern "C" ScriptProgram_t* FindLevelProgram_005DEC60(const char* levelName)
{
    RewindPrograms();
    while (ScriptProgram_t* program = NextProgram()) {
        if (ScriptTarget_t_IsLevelScript_005D22E0(&program->target, levelName)) {
            return program;
        }
    }
    return nullptr;
}

// Finds the loaded script of the whole game.
// @fn 0x005DECB0 eax()
extern "C" ScriptProgram_t* FindGameProgram_005DECB0()
{
    RewindPrograms();
    while (ScriptProgram_t* program = NextProgram()) {
        if (ScriptTarget_t_IsGameScript_005D22D0(&program->target)) {
            return program;
        }
    }
    return nullptr;
}

// Loads the game-wide script at start-up; it stays loaded between levels.
// @fn 0x005DECF0 eax()
extern "C" int32_t LoadGameProgram_005DECF0()
{
    ScriptProgram_t* program = LoadProgramFile_005DEA60(g_GameScriptPath_007595BC.text);
    g_GameProgram_0078D6E0 = program;
    if (program == nullptr) {
        return 0;
    }
    CPtrArray_t_AddHead_005DF6E0(&g_ScriptPrograms_0078D6E4, program);
    return 1;
}

// Loads every program in a script file. Returns how many, or -1 if the file could not be opened.
// @fn 0x005DED20 eax(s0)
extern "C" int32_t LoadScriptFile_005DED20(const char* path)
{
    BufferedStream* stream = nullptr;
    if (!OpenScriptFile_005DEB90(path, &stream)) {
        return -1;
    }
    int32_t count = 0;
    while (ScriptProgram_t* program = ReadProgram_005DE990(stream, path)) {
        CPtrArray_t_AddHead_005DF6E0(&g_ScriptPrograms_0078D6E4, program);
        count++;
    }
    CallThis<void>(VFUNC(stream, kStreamClose), stream);
    return count;
}

// Gives a manager a virtual machine for every loaded script of the named entity type, and binds
// those that handle an event. Returns how many were made.
// @fn 0x005DED90 eax(s0,s1)
extern "C" int32_t CreateTypeVMs_005DED90(const char* typeName, CEScriptManager* manager)
{
    int32_t count = 0;
    RewindPrograms();
    while (ScriptProgram_t* program = NextProgram()) {
        CScriptVM* vm = ScriptProgram_t_CreateVMForType_005D2420(program, manager->entity, typeName);
        if (vm != nullptr) {
            vm->listNode = CPtrArray_t_AddHead_005DF6E0(&manager->scripts, vm);
            count++;
            CEScriptManager_BindEventByName_005DE490(vm, manager);
        }
    }
    return count;
}

// Starts a script of the named entity, or of the level if the name is the level's. An entity that
// is not in the world yet is spawned first. False if the script already runs or was not found.
// @fn 0x005DF080 eax(s0,s1)
extern "C" int32_t StartScriptOn_005DF080(const char* scriptName, const char* entityName)
{
    if (_stricmp(entityName, g_LevelName_007895E4) == 0 && g_LevelScriptManager_0078F700 != nullptr) {
        CScriptVM* vm = CEScriptManager_FindVM_005DF1B0(g_LevelScriptManager_0078F700, scriptName);
        if (vm != nullptr) {
            if (CScriptVM_IsRunning_004031B6(vm)) {
                return 0;
            }
            vm->state = kScriptRunning;
            return 1;
        }
    }
    CEntity* entity = FindEntityByName_004EC530(entityName);
    if (entity == nullptr) {
        entity = SpawnStoredEntity_00523F90(entityName);
    }
    return entity != nullptr ? StartScript_005DEE00(scriptName, entity) : 0;
}

// Unloads all programs except the game-wide one. That one was added first, so it is the last in
// the list; anywhere else the original would loop forever on it.
// @fn 0x005DF110 void()
extern "C" void UnloadLevelPrograms_005DF110()
{
    RewindPrograms();
    PtrListNode_t* node = g_ScriptPrograms_0078D6E4.cursor;
    while (node != nullptr && node->data != nullptr) {
        ScriptProgram_t* program = (ScriptProgram_t*)node->data;
        if (program != g_GameProgram_0078D6E0) {
            ScriptProgram_t_Destruct_005D23A0(program);
            Mem_Free_00580EF0(program);
            // Removing the node under the cursor moves the cursor to the next one.
            CPtrArray_t_Remove_005DFA30(&g_ScriptPrograms_0078D6E4, g_ScriptPrograms_0078D6E4.cursor);
            node = g_ScriptPrograms_0078D6E4.cursor;
        } else if (g_ScriptPrograms_0078D6E4.count == 1) {
            break;
        }
    }
}

// Unloads the first program in the list; at shutdown only the game-wide one is left.
// @fn 0x005DF170 void()
extern "C" void UnloadAllPrograms_005DF170()
{
    RewindPrograms();
    PtrListNode_t* node = g_ScriptPrograms_0078D6E4.cursor;
    if (node != nullptr && node->data != nullptr) {
        ScriptProgram_t* program = (ScriptProgram_t*)node->data;
        ScriptProgram_t_Destruct_005D23A0(program);
        Mem_Free_00580EF0(program);
        CPtrArray_t_Remove_005DFA30(&g_ScriptPrograms_0078D6E4, g_ScriptPrograms_0078D6E4.cursor);
    }
}

// ---- Script manager ----

// Finds the manager's virtual machine for the named script.
// @fn 0x005DF1B0 eax(ecx,s0)
extern "C" CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName)
{
    for (PtrListNode_t* node = self->scripts.head; node != nullptr; node = node->next) {
        if (_stricmp(((CScriptVM*)node->data)->name, scriptName) == 0) {
            return (CScriptVM*)node->data;
        }
    }
    return nullptr;
}

// Puts a script in an event slot if the manager's entity is of the right class. If not, the
// original calls an error report that was compiled to nothing.
static void SetEventVM(CEScriptManager* self, ScriptEventSlot slot, CScriptVM* vm, uint32_t requiredClass, int32_t errorCode)
{
    if ((((CEntity*)self->entity)->classFlags & requiredClass) == requiredClass) {
        self->eventVms[slot] = vm;
    } else {
        aAI_EntityInterface_NullStub_ret4_004670B0(errorCode);
    }
}

// Sets the script run when something enters the trigger.
// @fn 0x005DF210 void(ecx,s0)
extern "C" void CEScriptManager_SetOnEnterTrigger_005DF210(CEScriptManager* self, CScriptVM* vm)
{
    SetEventVM(self, kEventOnEnterTrigger, vm, kClassTrigger, 0x22);
}

// Sets the script run when something leaves the trigger.
// @fn 0x005DF240 void(ecx,s0)
extern "C" void CEScriptManager_SetOnLeaveTrigger_005DF240(CEScriptManager* self, CScriptVM* vm)
{
    SetEventVM(self, kEventOnLeaveTrigger, vm, kClassTrigger, 0x22);
}

// Sets the script run on a very high sighting by the ped.
// @fn 0x005DF270 void(ecx,s0)
extern "C" void CEScriptManager_SetOnVeryHighSighting_005DF270(CEScriptManager* self, CScriptVM* vm)
{
    SetEventVM(self, kEventOnVeryHighSighting, vm, kClassPed, 0x15);
}

// Sets the script run on a high sighting by the ped.
// @fn 0x005DF2A0 void(ecx,s0)
extern "C" void CEScriptManager_SetOnHighSighting_005DF2A0(CEScriptManager* self, CScriptVM* vm)
{
    SetEventVM(self, kEventOnHighSighting, vm, kClassPed, 0x15);
}

// Sets the script run on a medium sighting by the ped.
// @fn 0x005DF2D0 void(ecx,s0)
extern "C" void CEScriptManager_SetOnMediumSighting_005DF2D0(CEScriptManager* self, CScriptVM* vm)
{
    SetEventVM(self, kEventOnMediumSighting, vm, kClassPed, 0x15);
}

// Sets the script run when the entity starts to be stunned. The AI speech code shares this machine
// code to set the field at +0x80 of its AISpeechRequest_t to a new id. Returns the value stored,
// as the machine code leaves it in eax; no caller uses it.
// @fn 0x005DF390 eax(ecx,s0)
extern "C" CScriptVM* CEScriptManager_SetOnStartStunned_005DF390(CEScriptManager* self, CScriptVM* vm)
{
    self->eventVms[kEventOnStartStunned] = vm;
    return vm;
}

// Starts the script bound to an event. False if there is none.
// @fn 0x005DF3A0 eax(ecx,s0)
extern "C" int32_t CEScriptManager_TriggerEvent_005DF3A0(CEScriptManager* self, int32_t eventId)
{
    CScriptVM* vm = self->eventVms[eventId];
    if (vm == nullptr) {
        return 0;
    }
    switch (eventId) {
    case 1:  // ondestroy
    case 30:
    case 65:
    case 85:
        vm->state = kScriptRunToEnd;
        break;
    case 13:
        ScriptVM_t_Resume_005E1500(vm);
        break;
    default:
        vm->state = kScriptRunning;
        break;
    }
    return 1;
}
