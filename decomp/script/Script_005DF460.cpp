// Script managers: one per scripted entity, plus one for the level and one for the game.
// A manager owns the virtual machines (VMs) of its scripts and has a slot per event. This file
// creates and destroys managers, finds them, fires their events and saves the script globals;
// at the end are a few VM helpers and the entity type tests used by script commands.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CPtrArray_t.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/ScriptProgram_t.h"
#include "mh2/classes/ShuffleCounter_t.h"
#include "mh2/classes/String_t.h"

// CScriptVM::state. The names of 4 and 5 are guesses from CScriptVM_CanRun (?).
enum ScriptState {
    SCRIPT_RUNNING = 1,
    SCRIPT_STOPPED = 2,
    SCRIPT_SLEEPING = 3,
    SCRIPT_UNTIMED = 4,
    SCRIPT_RUN_TO_END = 5,
};

// How a running script is cut off within a frame.
enum ScriptLimitMode {
    SCRIPT_LIMIT_TIME = 1,
    SCRIPT_LIMIT_INSTRUCTIONS = 2,
};

enum ScriptEventId {
    SCRIPT_EVENT_ON_CREATE = 0,
    SCRIPT_EVENT_ON_DESTROY = 1,
    SCRIPT_EVENT_COUNT = 0x68,
};

// Bits of CEntity::classFlags tested here.
enum {
    CLASS_CHARACTER = 0x3,
    CLASS_PED = 0x7,
    CLASS_AUTO_PED = 0xF,
    CLASS_COLLECTABLE = 0x1001,
    CLASS_60001 = 0x60001,
    CLASS_A0001 = 0xA0001,
    CLASS_200001 = 0x200001,
    CLASS_400001 = 0x400001,
};

// Script value that stands for the entity the script runs on ("this").
const word_t SCRIPT_THIS_ENTITY = 0x49;

extern "C" {
extern uint8_t vt_CEScriptManager_0066C5E8[];

extern CEScriptManager* g_LevelScriptManager_0078F700;
extern CEScriptManager* g_GameScriptManager_0078F704;
extern uint8_t g_SavedLevelGlobals_0078D6F8[];
extern uint8_t g_SavedGameGlobals_0078F710[];
extern uint32_t g_ScriptTicksPer5Seconds_0078F6F8;
extern uint32_t g_ScriptTicksPerTenth_0078F708;
extern int32_t g_ScriptLimitMode_0078F70C;
extern uint32_t g_ScriptInstructionLimit_006D6D3C;
extern uint32_t g_TimerFrequency_00797F68;  // low half of a 64-bit value

extern FixedPool_t g_ScriptManagerPool_0078FB10;
extern CPtrArray_t g_PendingScriptManagers_0078FB2C;  // waiting to be destroyed
extern CPtrArray_t g_ScriptManagers_0078FB3C;
extern ShuffleCounter_t g_EventCounter_0077B46C;
extern String_t g_LevelName_007895E4;

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);

// @abi 0x005DFA30 void(ecx,s0)
void CPtrArray_t_Remove_005DFA30(CPtrArray_t* self, PtrListNode_t* node);
// @abi 0x005DFD40 void(ecx)
void CPtrArray_t_Clear_005DFD40(CPtrArray_t* self);
// @abi 0x005DF780 eax(ecx,s0)
PtrListNode_t* CPtrArray_t_AddTail_005DF780(CPtrArray_t* self, void* data);

// @abi 0x005DECB0 eax()
ScriptProgram_t* FindGameProgram_005DECB0();
// @abi 0x005DEC60 eax(s0)
ScriptProgram_t* FindLevelProgram_005DEC60(const char* levelName);
// @abi 0x005DEC10 eax(s0)
ScriptProgram_t* FindEntityProgram_005DEC10(const char* entityName);
// @abi 0x005DED90 eax(s0,s1)
int32_t CreateTypeVMs_005DED90(const char* typeName, CEScriptManager* manager);
// @abi 0x005DF820 eax(ecx,s0,s1)
int32_t CEScriptManager_AddProgramVMs_005DF820(CEScriptManager* self, ScriptProgram_t* program, int32_t runOnCreate);
// @abi 0x005DF1B0 eax(ecx,s0)
CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName);
// @abi 0x005DF3A0 eax(ecx,s0)
int32_t CEScriptManager_TriggerEvent_005DF3A0(CEScriptManager* self, int32_t eventId);
// @abi 0x005DF900 eax(s0)
PtrListNode_t* RegisterManager_005DF900(CEScriptManager* manager);
// @abi 0x005DF4D0 eax()
int32_t AreGlobalsSaved_005DF4D0();
// @abi 0x005DF4E0 void(s0)
void SetGlobalsSaved_005DF4E0(int32_t saved);

// @abi 0x005E1450 eax(ecx,s0)
int32_t ScriptVM_t_Run_005E1450(CScriptVM* self, uint32_t timeLimit);
// @abi 0x005E0A80 void(ecx)
void ScriptVM_t_ResetState_005E0A80(CScriptVM* self);
// @abi 0x005E1380 void(ecx)
void ScriptEventQueue_t_Clear_005E1380(CScriptVM* self);

// @abi 0x005FE2E0 eax()
int32_t EnsureTimerCalibrated_005FE2E0();
// @abi 0x005FE070 edxeax(ecx)
int64_t Timer_t_GetElapsedTicks_005FE070(void* self);
// @abi 0x004B1810 eax()
uint32_t Clock_t_GetGameTimeMs_004B1810();
// @abi 0x005B3600 eax(ecx)
int32_t ShuffleCounter_t_Increment_005B3600(ShuffleCounter_t* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CEntity* self, uint32_t flag, int32_t enable);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);

int32_t CScriptVM_IsRunning_004031B6(CScriptVM* self);
}

// Puts the event's script back to running if it had stopped.
// @fn 0x005DF460 eax(ecx,s0)
extern "C" int32_t CEScriptManager_RestartEvent_005DF460(CEScriptManager* self, int32_t eventId)
{
    CScriptVM* vm = self->eventVms[eventId];
    if (vm && vm->state == SCRIPT_STOPPED) {
        vm->state = SCRIPT_RUNNING;
        return 1;
    }
    return 0;
}

// Starts the OnCreate script, if there is one.
// @fn 0x005DF490 eax(ecx)
extern "C" int32_t CEScriptManager_RunOnCreate_005DF490(CEScriptManager* self)
{
    CScriptVM* vm = self->eventVms[SCRIPT_EVENT_ON_CREATE];
    if (vm) {
        vm->state = SCRIPT_RUNNING;
        return 1;
    }
    return 0;
}

// @fn 0x005DF4B0 void()
extern "C" void DestroyGameManager_005DF4B0()
{
    CEScriptManager* manager = g_GameScriptManager_0078F704;
    if (manager) {
        CallThis<void>(VFUNC(manager, 0), manager, 1);  // delete
        g_GameScriptManager_0078F704 = nullptr;
    }
}

// Copies the saved script variables back into the game's and the level's scripts.
// @fn 0x005DF4F0 void(s0)
extern "C" void RestoreGlobals_005DF4F0(int32_t restore)
{
    if (!restore || !AreGlobalsSaved_005DF4D0()) {
        return;
    }
    CEScriptManager* game = g_GameScriptManager_0078F704;
    if (game) {
        memcpy(game->globals, g_SavedGameGlobals_0078F710, game->globalsSize);
    }
    CEScriptManager* level = g_LevelScriptManager_0078F700;
    if (level) {
        memcpy(level->globals, g_SavedLevelGlobals_0078D6F8, level->globalsSize);
    }
}

// Whether the first script called scriptName in this manager is vm.
// @fn 0x005DF550 eax(ecx,s0,s1)
extern "C" int32_t CEScriptManager_IsCurrentScript_005DF550(CEScriptManager* self, const char* scriptName, CScriptVM* vm)
{
    if (!scriptName || !*scriptName) {
        return 0;
    }
    self->scripts.cursor = self->scripts.head;
    while (self->scripts.cursor) {
        CScriptVM* candidate = (CScriptVM*)self->scripts.cursor->data;
        if (!candidate) {
            break;
        }
        if (_stricmp(candidate->name, scriptName) == 0) {
            return candidate == vm;
        }
        if (self->scripts.cursor) {
            self->scripts.cursor = self->scripts.cursor->next;
        }
    }
    return 0;
}

// Saves the script variables of the game and the level, for RestoreGlobals.
// @fn 0x005DF680 void()
extern "C" void SaveGlobals_005DF680()
{
    CEScriptManager* game = g_GameScriptManager_0078F704;
    if (game) {
        memcpy(g_SavedGameGlobals_0078F710, game->globals, game->globalsSize);
    }
    CEScriptManager* level = g_LevelScriptManager_0078F700;
    if (level) {
        memcpy(g_SavedLevelGlobals_0078D6F8, level->globals, level->globalsSize);
    }
    SetGlobalsSaved_005DF4E0(1);
}

// Finds the script manager of an entity: the one whose first script runs on it.
// @fn 0x005DF910 eax(s0)
extern "C" CEScriptManager* FindManager_005DF910(CEntity* entity)
{
    PtrListNode_t* next = g_ScriptManagers_0078FB3C.head;
    g_ScriptManagers_0078FB3C.cursor = next;
    if (!next) {
        return nullptr;
    }
    // The cursor starts on the head again, so the first manager is looked at twice.
    CEScriptManager* manager = (CEScriptManager*)next->data;
    while (manager) {
        PtrListNode_t* firstScript = manager->scripts.head;
        if (firstScript && ((CScriptVM*)firstScript->data)->entity == entity) {
            return manager;
        }
        if (!next) {
            break;
        }
        manager = (CEScriptManager*)next->data;
        next = next->next;
        g_ScriptManagers_0078FB3C.cursor = next;
    }
    return nullptr;
}

// @fn 0x005DF960 eax(s0,s1)
extern "C" int32_t RestartEntityEvent_005DF960(CEntity* entity, int32_t eventId)
{
    CEScriptManager* manager = FindManager_005DF910(entity);
    return manager ? CEScriptManager_RestartEvent_005DF460(manager, eventId) : 0;
}

// Whether the entity still runs a script for one of four events, OnDestroy among them.
// @fn 0x005DF990 al(s0)
extern "C" bool IsAnyLifeEventRunning_005DF990(CEntity* entity)
{
    CEScriptManager* manager = FindManager_005DF910(entity);
    if (!manager) {
        return false;
    }
    const int32_t events[4] = {0x1E, 0x55, SCRIPT_EVENT_ON_DESTROY, 0x54};
    for (int32_t i = 0; i < 4; i++) {
        CScriptVM* vm = manager->eventVms[events[i]];
        if (vm && CScriptVM_IsRunning_004031B6(vm)) {
            return true;
        }
    }
    return false;
}

// Stops the entity's OnCreate script and rewinds it.
// @fn 0x005DFA00 void(s0)
extern "C" void StopOnCreate_005DFA00(CEntity* entity)
{
    CEScriptManager* manager = FindManager_005DF910(entity);
    if (!manager) {
        return;
    }
    CScriptVM* vm = manager->eventVms[SCRIPT_EVENT_ON_CREATE];
    if (vm) {
        vm->state = SCRIPT_STOPPED;
        ScriptVM_t_ResetState_005E0A80(vm);
    }
}

// The three loaders return the number of scripts added.
// @fn 0x005DFA90 eax(ecx)
extern "C" int32_t CEScriptManager_LoadGameScript_005DFA90(CEScriptManager* self)
{
    ScriptProgram_t* program = FindGameProgram_005DECB0();
    return program ? CEScriptManager_AddProgramVMs_005DF820(self, program, 1) : 0;
}

// @fn 0x005DFAC0 eax(ecx,s0)
extern "C" int32_t CEScriptManager_LoadLevelScript_005DFAC0(CEScriptManager* self, const char* levelName)
{
    ScriptProgram_t* program = FindLevelProgram_005DEC60(levelName);
    return program ? CEScriptManager_AddProgramVMs_005DF820(self, program, 1) : 0;
}

// Adds the scripts written for the entity's type, then those for the entity itself.
// @fn 0x005DFAF0 eax(ecx,s0)
extern "C" int32_t CEScriptManager_LoadEntityScripts_005DFAF0(CEScriptManager* self, CEntity* entity)
{
    self->entity = entity;
    int32_t numScripts = 0;
    CTypeData* typeData = (CTypeData*)entity->typeData;
    if (typeData && typeData->nameLen != 0 && typeData->name) {
        numScripts = CreateTypeVMs_005DED90(typeData->name, self);
    }
    const char* name = entity->name;
    if (name && *name) {
        ScriptProgram_t* program = FindEntityProgram_005DEC10(name);
        if (program) {
            numScripts += CEScriptManager_AddProgramVMs_005DF820(self, program, 1);
        }
    }
    return numScripts;
}

// Takes a script out of the manager and, if asked, frees it.
// @fn 0x005DFB50 void(ecx,s0,s1)
extern "C" void CEScriptManager_DestroyVM_005DFB50(CEScriptManager* self, CScriptVM* vm, int32_t freeVm)
{
    for (int32_t i = 0; i < SCRIPT_EVENT_COUNT; i++) {
        if (self->eventVms[i] == vm) {
            self->eventVms[i] = nullptr;
        }
    }
    CPtrArray_t_Remove_005DFA30(&self->scripts, vm->listNode);
    if (self->currentVm == vm) {
        self->currentVm = nullptr;
    }
    if (freeVm) {
        ScriptEventQueue_t_Clear_005E1380(vm);
        Mem_Free_00580EF0(vm);
    }
}

// Moves a manager from the active list to the list of those to destroy later, and clears
// the caller's pointer to it.
// @fn 0x005DFC80 void(s0)
extern "C" void QueueManagerDestroy_005DFC80(CEScriptManager** manager)
{
    PtrListNode_t* node = (*manager)->listNode;
    if (node) {
        CPtrArray_t_Remove_005DFA30(&g_ScriptManagers_0078FB3C, node);
        (*manager)->listNode = nullptr;
        CPtrArray_t_AddTail_005DF780(&g_PendingScriptManagers_0078FB2C, *manager);
    }
    *manager = nullptr;
}

// Fires an event on an entity's scripts, or on the level script when the entity has none.
// @fn 0x005DFCC0 eax(s0,s1)
extern "C" int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId)
{
    if (eventId >= SCRIPT_EVENT_COUNT) {
        return 0;
    }
    int32_t handled = 0;
    CEScriptManager* manager = FindManager_005DF910(entity);
    if (manager) {
        handled = CEScriptManager_TriggerEvent_005DF3A0(manager, eventId);
        if (eventId == SCRIPT_EVENT_ON_DESTROY) {
            if (!handled) {
                QueueManagerDestroy_005DFC80(&manager);
            }
            return handled;
        }
    } else if (g_LevelScriptManager_0078F700) {
        handled = CEScriptManager_TriggerEvent_005DF3A0(g_LevelScriptManager_0078F700, eventId);
    }
    if (eventId == 0x42) {
        ShuffleCounter_t_Increment_005B3600(&g_EventCounter_0077B46C);
    }
    return handled;
}

// Runs the entity's OnDestroy script to its end, then destroys its manager.
// @fn 0x005E0150 void(s0)
extern "C" void DestroyEntityManager_005E0150(CEntity* entity)
{
    CEScriptManager* manager = FindManager_005DF910(entity);
    if (!manager) {
        return;
    }
    CScriptVM* onDestroy = manager->eventVms[SCRIPT_EVENT_ON_DESTROY];
    if (onDestroy) {
        ScriptVM_t_Run_005E1450(onDestroy, 0xFFFFFFFF);
        CPtrArray_t_Clear_005DFD40(&manager->scripts);
    }
    CPtrArray_t_Remove_005DFA30(&g_ScriptManagers_0078FB3C, manager->listNode);
    CallThis<void>(VFUNC(manager, 0), manager, 1);  // delete
}

// @fn 0x005E01A0 eax(ecx)
extern "C" CEScriptManager* CEScriptManager_Construct_005E01A0(CEScriptManager* self)
{
    self->scripts.count = 0;
    self->scripts.head = nullptr;
    self->scripts.cursor = nullptr;  // the tail is left unset
    self->entity = nullptr;
    self->currentVm = nullptr;
    self->listNode = nullptr;
    self->globals = nullptr;
    self->code = nullptr;
    self->globalsSize = 0;
    self->codeSize = 0;
    self->vtable = (void**)vt_CEScriptManager_0066C5E8;
    for (int32_t i = 0; i < SCRIPT_EVENT_COUNT; i++) {
        self->eventVms[i] = nullptr;
    }
    memset((&AT(uint8_t, self, 0x1C8)), 0x20, 0x40);  // text buffer, filled with spaces
    return self;
}

// Returns the script under the list's cursor and moves the cursor on.
static inline CScriptVM* NextScript(CPtrArray_t* scripts)
{
    PtrListNode_t* node = scripts->cursor;
    if (!node) {
        return nullptr;
    }
    CScriptVM* vm = (CScriptVM*)node->data;
    scripts->cursor = node->next;
    return vm;
}

// @fn 0x005E0200 void(ecx)
extern "C" void CEScriptManager_Destruct_005E0200(CEScriptManager* self)
{
    self->vtable = (void**)vt_CEScriptManager_0066C5E8;
    self->scripts.cursor = self->scripts.head;
    self->currentVm = NextScript(&self->scripts);
    while (self->currentVm) {
        CPtrArray_t_Remove_005DFA30(&self->scripts, self->currentVm->listNode);
        CScriptVM* vm = self->currentVm;
        if (vm) {
            ScriptEventQueue_t_Clear_005E1380(vm);
            Mem_Free_00580EF0(vm);
        }
        self->currentVm = NextScript(&self->scripts);
    }
    void* globals = self->globals;
    if (globals) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), globals);
        self->globals = nullptr;
    }
    CPtrArray_t_Clear_005DFD40(&self->scripts);
}

// Allocates a manager from the pool; null when the pool has no room.
static inline CEScriptManager* NewManager()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_ScriptManagerPool_0078FB10, 0x210);
    return memory ? CEScriptManager_Construct_005E01A0((CEScriptManager*)memory) : nullptr;
}

// Sets the script time limits, creates the game-wide manager and runs its OnCreate script
// once. Returns how many scripts it holds, 0 when there is no game script.
// @fn 0x005E02A0 eax()
extern "C" int32_t InitGameManager_005E02A0()
{
    EnsureTimerCalibrated_005FE2E0();
    uint32_t tenthOfSecond = g_TimerFrequency_00797F68 / 10;
    g_ScriptTicksPerTenth_0078F708 = tenthOfSecond;
    g_ScriptLimitMode_0078F70C = SCRIPT_LIMIT_TIME;
    g_ScriptTicksPer5Seconds_0078F6F8 = tenthOfSecond * 50;

    // The original does not check for a failed allocation: the calls below would crash.
    g_GameScriptManager_0078F704 = NewManager();
    int32_t numScripts = CEScriptManager_LoadGameScript_005DFA90(g_GameScriptManager_0078F704);
    if (!numScripts) {
        CEScriptManager* manager = g_GameScriptManager_0078F704;
        if (manager) {
            CallThis<void>(VFUNC(manager, 0), manager, 1);  // delete
        }
        g_GameScriptManager_0078F704 = nullptr;
        return 0;
    }

    CScriptVM* onCreate = g_GameScriptManager_0078F704->eventVms[SCRIPT_EVENT_ON_CREATE];
    if (!onCreate) {
        return numScripts;
    }
    onCreate->state = SCRIPT_RUN_TO_END;
    ScriptVM_t_Run_005E1450(onCreate, 0xFFFFFFFF);
    // Only unlinked: the VM is not freed and its event slot keeps pointing to it.
    CPtrArray_t_Remove_005DFA30(&g_GameScriptManager_0078F704->scripts, onCreate->listNode);
    return g_GameScriptManager_0078F704->scripts.count;
}

// Creates an empty manager and adds it to the active list.
// @fn 0x005E04A0 eax()
extern "C" CEScriptManager* CreateManager_005E04A0()
{
    CEScriptManager* manager = NewManager();
    // Bug in the original: writes through null when the pool has no room.
    PtrListNode_t* node = RegisterManager_005DF900(manager);
    manager->listNode = node;
    return manager;
}

// Creates the manager of an entity; it is dropped again when the entity has no scripts.
// Returns the number of scripts.
// @fn 0x005E04F0 eax(s0)
extern "C" int32_t CreateEntityManager_005E04F0(CEntity* entity)
{
    CEScriptManager* manager = NewManager();
    int32_t numScripts = CEScriptManager_LoadEntityScripts_005DFAF0(manager, entity);
    if (numScripts) {
        manager->listNode = RegisterManager_005DF900(manager);
    } else if (manager) {
        CallThis<void>(VFUNC(manager, 0), manager, 1);  // delete
    }
    return numScripts;
}

// @fn 0x005E06A0 eax(ecx,s0:b)
extern "C" CEScriptManager* CEScriptManager_ScalarDeletingDtor_005E06A0(CEScriptManager* self, uint8_t flags)
{
    CEScriptManager_Destruct_005E0200(self);
    if (flags & 1) {
        FixedPool_t_Free_005810C0(&g_ScriptManagerPool_0078FB10, self);
    }
    return self;
}

// Clears the VM's registers and points them back at the start of the code and the stack.
// The result is only what the original leaves in eax; its one caller overwrites it, so the
// original source was probably void.
// @fn 0x005E06C0 eax(ecx)
extern "C" int32_t CScriptVM_ResetRegisters_005E06C0(CScriptVM* self)
{
    memset(&self->programCounter, 0, 0x34);  // 38 to 6B
    void* code = self->code;
    int32_t startOffset = AT(int32_t, self, 0x34);
    int32_t stackStart = AT(int32_t, self, 0x7C);
    AT(void*, self, 0x4C) = code;
    AT(uint8_t*, self, 0x50) = self->stack;
    AT(uint8_t*, self, 0x58) = self->stack;
    self->programCounter = startOffset;
    self->stackOffset = stackStart;
    AT(int32_t, self, 0x60) = stackStart;
    return stackStart;
}

// @fn 0x005E0700 void(ecx)
extern "C" void CScriptVM_ResetStack_005E0700(CScriptVM* self)
{
    memset(self->stack, 0xAC, sizeof(self->stack));
}

// Whether the script is in progress, sleeping included.
// @fn 0x004031B6 eax(ecx)
extern "C" int32_t CScriptVM_IsRunning_004031B6(CScriptVM* self)
{
    switch (self->state) {
    case SCRIPT_RUNNING:
    case SCRIPT_SLEEPING:
    case SCRIPT_UNTIMED:
    case SCRIPT_RUN_TO_END:
        return 1;
    default:
        return 0;
    }
}

// Whether the VM may execute its next instruction: not stopped, not asleep, and still within
// this run's budget of time or instructions. Wakes a script whose sleep is over.
// @fn 0x005E0760 eax(ecx,s0)
extern "C" int32_t CScriptVM_CanRun_005E0760(CScriptVM* self, uint32_t timeLimit)
{
    void* timer = &AT(uint8_t, self, 0x490);  // Timer_t, started by ScriptVM_t_Run
    switch (self->state) {
    case SCRIPT_RUNNING:
        if (g_ScriptLimitMode_0078F70C == SCRIPT_LIMIT_INSTRUCTIONS) {
            return self->instructionCount < g_ScriptInstructionLimit_006D6D3C;
        }
        if (g_ScriptLimitMode_0078F70C == SCRIPT_LIMIT_TIME) {
            int64_t elapsed = Timer_t_GetElapsedTicks_005FE070(timer);
            return elapsed != 0 && elapsed < (int64_t)timeLimit;
        }
        return 0;
    case SCRIPT_SLEEPING:
        if (Clock_t_GetGameTimeMs_004B1810() < (uint32_t)self->sleepStart + (uint32_t)self->sleepDuration) {
            return 0;
        }
        self->sleepDuration = 0;
        self->state = self->savedState;
        self->savedState = 0;
        return 1;
    case SCRIPT_UNTIMED:
        Timer_t_GetElapsedTicks_005FE070(timer);  // result unused
        return 1;
    case SCRIPT_RUN_TO_END:
        return 1;
    default:
        return 0;
    }
}

// Reads the next command argument as an entity; a special value means the script's own.
// @fn 0x005E08F0 eax(ecx)
extern "C" word_t ScriptVM_t_PopEntityParam_005E08F0(CScriptVM* self)
{
    word_t value = AT(uint32_t, self->stack, self->stackOffset);
    self->stackOffset += 4;
    return value == SCRIPT_THIS_ENTITY ? (word_t)self->entity : value;
}

// @fn 0x005E0960 st0(ecx)
extern "C" float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self)
{
    float value = AT(float, self->stack, self->stackOffset);
    self->stackOffset += 4;
    return value;
}

// Fires event 0x24 on an entity and copies the string that came with it into the entity's
// script manager. Nothing calls this directly; the first argument's type is unknown.
// @fn 0x005E09A0 void(s0,s1)
extern "C" void OnScriptText_005E09A0(void* message, CEntity* entity)
{
    CEScriptManager* manager = FindManager_005DF910(entity);
    if (!manager) {
        return;
    }
    TriggerEntityEvent_005DFCC0(entity, 0x24);
    const char* from = *AT(const char**, message, 0x10);
    char* to = (char*)(&AT(uint8_t, manager, 0x1C8));  // 64 bytes, length not checked
    char c;
    do {
        c = *from++;
        *to++ = c;
    } while (c != '\0');
    if ((entity->classFlags & CLASS_PED) == CLASS_PED) {
        CPed_SetPedFlag_004F95C0(entity, 0x400, 0);
    }
}

// Finds a script by name on the named entity; the level's own name means the level script.
// @fn 0x005E0A00 eax(s0,s1)
extern "C" CScriptVM* SendMessageToEntity_005E0A00(const char* scriptName, const char* entityName)
{
    if (_stricmp(entityName, g_LevelName_007895E4.text) == 0 && g_LevelScriptManager_0078F700) {
        return CEScriptManager_FindVM_005DF1B0(g_LevelScriptManager_0078F700, scriptName);
    }
    CEntity* entity = FindEntityByName_004EC530(entityName);
    if (entity) {
        CEScriptManager* manager = FindManager_005DF910(entity);
        if (manager) {
            return CEScriptManager_FindVM_005DF1B0(manager, scriptName);
        }
    }
    return nullptr;
}

// Moves the program counter back by a number of code words.
// @fn 0x005E0A60 void(ecx,s0)
extern "C" void ScriptVM_t_RewindCode_005E0A60(CScriptVM* self, int32_t numWords)
{
    if (numWords > 0) {
        self->programCounter -= numWords * 4;
    }
}

// Type tests of the script commands. A null entity is never of the type.
static inline int32_t HasClass(const CEntity* entity, uint32_t mask)
{
    return entity && (entity->classFlags & mask) == mask;
}

// @fn 0x005E0AE0 eax(s0)
extern "C" int32_t IsEntityTypeA0001_005E0AE0(CEntity* entity)
{
    return HasClass(entity, CLASS_A0001);
}

// @fn 0x005E0B10 eax(s0,s1)
extern "C" int32_t IsEntityType60001_005E0B10(CEntity* entity, word_t /*unused*/)
{
    return HasClass(entity, CLASS_60001);
}

// @fn 0x005E0B40 eax(s0,s1)
extern "C" int32_t IsEntityType200001_005E0B40(CEntity* entity, word_t /*unused*/)
{
    return HasClass(entity, CLASS_200001);
}

// @fn 0x005E0B70 eax(s0)
extern "C" int32_t IsEntityType400001_005E0B70(CEntity* entity)
{
    return HasClass(entity, CLASS_400001);
}

// @fn 0x005E0BA0 eax(s0)
extern "C" int32_t IsCollectable_005E0BA0(CEntity* entity)
{
    return HasClass(entity, CLASS_COLLECTABLE);
}

// @fn 0x005E0BD0 eax(s0)
extern "C" int32_t IsCharacter_005E0BD0(CEntity* entity)
{
    return HasClass(entity, CLASS_CHARACTER);
}

// @fn 0x005E0BF0 eax(s0)
extern "C" int32_t IsPed_005E0BF0(CEntity* entity)
{
    return HasClass(entity, CLASS_PED);
}

// @fn 0x005E0C10 eax(s0)
extern "C" int32_t IsAutoPed_005E0C10(CEntity* entity)
{
    return HasClass(entity, CLASS_AUTO_PED);
}
