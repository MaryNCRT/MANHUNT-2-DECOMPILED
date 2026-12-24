// Script VM helpers: entity type tests used by script commands, the queue of messages (events) a
// VM has received, and starting and running a VM. The event queue is the head of the VM object.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/ScriptEventQueue_t.h"
#include "mh2/classes/ScriptEvent_t.h"
#include "mh2/classes/ScriptParam_t.h"
#include "mh2/classes/String_t.h"

// CScriptVM::state
enum ScriptState {
    SCRIPT_RUNNING = 1,
    SCRIPT_STOPPED = 2,
    // The handler has ended. 7 and 8 (the script destroyed its own entity) also end it; from
    // here on the oldest event is dropped.
    SCRIPT_EVENT_HANDLED = 6,
};

// Bits of CEntity::classFlags tested here.
enum {
    CLASS_HUNTER = 0x1F,
    CLASS_LIGHT = 0x401,
    CLASS_WEAPON = 0x3001,
    CLASS_20001 = 0x20001,
    CLASS_200001 = 0x200001,
    CLASS_400001 = 0x400001,
    CLASS_4000001 = 0x4000001,
};

const int32_t WEAPON_CLASS_AMMO = 3;  // CWeapon_GetClass

const int32_t PARAM_NONE = 3;  // ScriptParam_t::type
const int32_t NUM_EVENT_PARAMS = 8;

const int32_t VM_STACK_WORDS = 256;

// Words of script code.
const int32_t OP_PUSH_REGISTER = 0x10;  // followed by the register's number
const int32_t REGISTER_RESULT = 1;      // CScriptVM::result
const int32_t COMMAND_END_CUTSCENE = 0x149;

// The parameters of an event, as passed by value.
struct ScriptEventParams {
    ScriptParam_t params[NUM_EVENT_PARAMS];
};

extern "C" {
extern FixedPool_t g_ScriptManagerPool_0078FB10;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);

// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);

// @abi 0x005FE2E0 eax()
int32_t EnsureTimerCalibrated_005FE2E0();
// @abi 0x005FE3A0 void(ecx)
void Timer_t_Start_005FE3A0(void* self);

// @abi 0x005E0760 eax(ecx,s0)
int32_t CScriptVM_CanRun_005E0760(CScriptVM* self, uint32_t timeLimit);
// @abi 0x005E0A00 eax(s0,s1)
CScriptVM* SendMessageToEntity_005E0A00(const char* scriptName, const char* entityName);
// @abi 0x005E0A60 void(ecx,s0)
void ScriptVM_t_RewindCode_005E0A60(CScriptVM* self, int32_t numWords);
// @abi 0x005E0A80 void(ecx)
void ScriptVM_t_ResetState_005E0A80(CScriptVM* self);
// @abi 0x005E0D80 void(ecx)
void ScriptVM_t_DispatchOpcode_005E0D80(CScriptVM* self);
}

static inline ScriptParam_t* EventParams(ScriptEvent_t* event)
{
    return (ScriptParam_t*)event;
}

static void ConstructParams(ScriptParam_t* params)
{
    for (int32_t i = 0; i < NUM_EVENT_PARAMS; i++) {
        params[i].type = PARAM_NONE;
        String_t_String_t_005FDA60(&params[i].text);
    }
}

static void DestroyParams(ScriptParam_t* params)
{
    for (int32_t i = NUM_EVENT_PARAMS - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(&params[i].text);
    }
}

static void CopyParam(ScriptParam_t* to, const ScriptParam_t* from)
{
    to->type = from->type;
    AT(int32_t, to, 0x4) = AT(int32_t, from, 0x4);
    AT(float, to, 0x8) = AT(float, from, 0x8);
    String_t_AssignString_005FDD40(&to->text, &from->text);
}

// Type tests of the script commands. A null entity is never of the type.
static inline int32_t HasClass(const CEntity* entity, uint32_t mask)
{
    return entity && (entity->classFlags & mask) == mask;
}

// @fn 0x005E0C30 eax(s0)
extern "C" int32_t IsEntityLight_005E0C30(CEntity* entity)
{
    return HasClass(entity, CLASS_LIGHT);
}

// @fn 0x005E0C60 eax(s0)
extern "C" int32_t IsHunter_005E0C60(CEntity* entity)
{
    return HasClass(entity, CLASS_HUNTER);
}

// @fn 0x005E0C80 eax(s0)
extern "C" int32_t IsSwitchableEntity_005E0C80(CEntity* entity)
{
    return HasClass(entity, CLASS_20001) || HasClass(entity, CLASS_LIGHT) || HasClass(entity, CLASS_400001) ||
           HasClass(entity, CLASS_200001);
}

// @fn 0x005E0CE0 eax(s0)
extern "C" int32_t IsEntityType4000001_005E0CE0(CEntity* entity)
{
    return HasClass(entity, CLASS_4000001);
}

// @fn 0x005E0D10 eax(s0)
extern "C" int32_t IsEntityType20001_005E0D10(CEntity* entity)
{
    return HasClass(entity, CLASS_20001);
}

// @fn 0x005E0D40 eax(s0)
extern "C" int32_t IsAmmoWeaponCollectable_005E0D40(CEntity* entity)
{
    if (!HasClass(entity, CLASS_WEAPON)) {
        return 0;
    }
    CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)entity)->primaryShot;
    return weapon && CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO;
}

// Used when a cutscene is skipped: from the given position, finds the next place where the script
// pushes its result register and calls EndCutscene, and lets the VM run from that push.
// @fn 0x005E0E50 eax(ecx,s0,s1,s2)
extern "C" int32_t ScriptVM_t_JumpToHandlerEnd_005E0E50(CScriptVM* self, int32_t programCounter, int32_t stackOffset,
                                                        int32_t frameOffset)
{
    self->programCounter = programCounter;
    self->stackOffset = stackOffset;
    const uint8_t* code = (const uint8_t*)self->code;
    AT(int32_t, self, 0x60) = frameOffset;

    for (;;) {
        const int32_t* word = (const int32_t*)(code + self->programCounter);
        if (word[0] == COMMAND_END_CUTSCENE && word[-1] == REGISTER_RESULT && word[-2] == OP_PUSH_REGISTER) {
            break;
        }
        self->programCounter += 4;
    }

    self->state = SCRIPT_RUNNING;
    ScriptVM_t_RewindCode_005E0A60(self, 2);
    return 1;
}

// Also clears the flag that ScriptEventQueue_t_GetParam sets.
// @fn 0x005E0ED0 eax(ecx)
extern "C" int32_t ScriptEventQueue_t_HasEvents_005E0ED0(ScriptEventQueue_t* self)
{
    int32_t hasEvents = self->count != 0;
    AT(uint8_t, self, 0x18) = 0;
    return hasEvents;
}

// Copies the parameters only, not the links.
// @fn 0x005E0EE0 eax(ecx,s0)
extern "C" ScriptEvent_t* ScriptEvent_t_Copy_005E0EE0(ScriptEvent_t* self, const ScriptEventParams* source)
{
    for (int32_t i = 0; i < NUM_EVENT_PARAMS; i++) {
        CopyParam(&EventParams(self)[i], &source->params[i]);
    }
    return self;
}

// @fn 0x005E0F40 eax(ecx)
extern "C" ScriptEvent_t* ScriptEvent_t_ScriptEvent_t_005E0F40(ScriptEvent_t* self)
{
    ConstructParams(EventParams(self));
    self->previous = nullptr;
    self->next = nullptr;
    return self;
}

// Attaches the VM to its entity and program. The script's variables take the top of the stack.
// @fn 0x005E0F80 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void ScriptVM_t_Init_005E0F80(CScriptVM* self, void* entity, void* code, void* data, int32_t startOffset,
                                         int32_t dataSize, char* name)
{
    self->entity = entity;
    self->name = name;
    self->code = code;
    AT(void*, self, 0x28) = data;
    AT(int32_t, self, 0x2C) = dataSize;
    AT(int32_t, self, 0x34) = startOffset;
    EnsureTimerCalibrated_005FE2E0();

    int32_t dataWords = (dataSize * 8 + 31) / 32;
    AT(int32_t, self, 0x7C) = (VM_STACK_WORDS - dataWords) * 4;
    ScriptVM_t_ResetState_005E0A80(self);
    self->state = SCRIPT_STOPPED;
    self->savedState = SCRIPT_STOPPED;
}

static ScriptEvent_t* NewEvent()
{
    void* memory = Mem_Alloc_00580ED0(sizeof(ScriptEvent_t));
    return memory ? ScriptEvent_t_ScriptEvent_t_005E0F40((ScriptEvent_t*)memory) : nullptr;
}

// Adds an event with these parameters at the end of the queue and returns it. The parameters are
// passed by value and destroyed here. The original does not survive a failed allocation either.
// @fn 0x005E1190 eax(ecx,s0:40)
extern "C" ScriptEvent_t* ScriptEventQueue_t_PushBack_005E1190(ScriptEventQueue_t* self, ScriptEventParams params)
{
    if (self->count == 0) {
        ScriptEvent_t* event = NewEvent();
        self->tail = event;
        self->head = event;
    } else {
        ScriptEvent_t* oldTail = self->tail;
        self->tail = NewEvent();
        self->tail->previous = oldTail;
        oldTail->next = self->tail;
    }

    ScriptEvent_t_Copy_005E0EE0(self->tail, &params);
    self->count++;
    ScriptEvent_t* added = self->tail;
    DestroyParams(params.params);
    return added;
}

// @fn 0x005E1230 void(ecx)
extern "C" void ScriptEventQueue_t_PushEmpty_005E1230(ScriptEventQueue_t* self)
{
    ScriptEventParams params;
    ConstructParams(params.params);
    ScriptEventQueue_t_PushBack_005E1190(self, params);  // destroys the strings
}

// Sets one parameter of the newest event, adding an event if there is none.
// @fn 0x005E1270 void(ecx,s0,s1)
extern "C" void ScriptEventQueue_t_SetLastParam_005E1270(ScriptEventQueue_t* self, int32_t index,
                                                         const ScriptParam_t* param)
{
    if (self->count == 0) {
        ScriptEventQueue_t_PushEmpty_005E1230(self);
    }
    self->iterator = self->tail;
    CopyParam(&EventParams(self->tail)[index], param);
}

// Sets a parameter of the newest event of the named script on the named entity.
// @fn 0x005E12C0 void(s0,s1,s2,s3)
extern "C" void SetMessageParam_005E12C0(const char* scriptName, const char* entityName, int32_t index,
                                         const ScriptParam_t* param)
{
    CScriptVM* vm = SendMessageToEntity_005E0A00(scriptName, entityName);
    if (vm) {
        ScriptEventQueue_t_SetLastParam_005E1270((ScriptEventQueue_t*)vm, index, param);
    }
}

// Unlinks the event and frees it.
// @fn 0x005E12F0 void(ecx,s0)
extern "C" void ScriptEventQueue_t_Remove_005E12F0(ScriptEventQueue_t* self, ScriptEvent_t* event)
{
    if (event == self->iterator) {
        self->iterator = event->next;
    }
    if (event == self->head) {
        self->head = event->next;
    }
    if (event == self->tail) {
        self->tail = event->previous;
    }
    if (event->previous) {
        event->previous->next = event->next;
    }
    if (event->next) {
        event->next->previous = event->previous;
    }
    self->count--;

    DestroyParams(EventParams(event));
    Mem_Free_00580EF0(event);
}

// Removes every event.
// @fn 0x005E1380 void(ecx)
extern "C" void ScriptEventQueue_t_Clear_005E1380(ScriptEventQueue_t* self)
{
    self->iterator = self->head;
    while (self->head) {
        ScriptEventQueue_t_Remove_005E12F0(self, self->head);
    }
    self->count = 0;
    self->head = nullptr;
    self->tail = nullptr;
    self->iterator = nullptr;
}

// Removes the oldest event, or the newest one if asked to.
// @fn 0x005E13C0 void(ecx,s0:b)
extern "C" void ScriptEventQueue_t_PopFront_005E13C0(ScriptEventQueue_t* self, bool newest)
{
    if (self->count == 0) {
        return;
    }
    self->iterator = newest ? self->tail : self->head;
    ScriptEventQueue_t_Remove_005E12F0(self, self->iterator);
}

// Runs the script until it stops, waits or has used up its time. Returns the VM's state.
// @fn 0x005E1450 eax(ecx,s0)
extern "C" int32_t ScriptVM_t_Run_005E1450(CScriptVM* self, uint32_t timeLimit)
{
    Timer_t_Start_005FE3A0((uint8_t*)self + 0x490);

    // The original walks to the end of the entity's name here and does nothing with the result
    // (left over from a debug message); that has no effect and is left out.

    self->instructionCount = 0;
    while (CScriptVM_CanRun_005E0760(self, timeLimit)) {
        ScriptVM_t_DispatchOpcode_005E0D80(self);
        if (self->state >= SCRIPT_EVENT_HANDLED) {
            ScriptEventQueue_t_PopFront_005E13C0((ScriptEventQueue_t*)self, false);
        }
    }
    AT(uint32_t, self, 0x48C) += self->instructionCount;
    return self->state;
}

// Destructor of the static pool of script managers, run at exit.
// @fn 0x006370B0 void()
extern "C" void StaticDtorScriptManagerPool_006370B0()
{
    if (!g_ScriptManagerPool_0078FB10.externalStorage) {
        Mem_Free_00580EF0(g_ScriptManagerPool_0078FB10.storage);
    }
}
