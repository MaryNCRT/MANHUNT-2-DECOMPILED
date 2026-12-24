// The script machine's maths, string and wait commands, the names scripts use for events, the
// per-frame run of one script manager, and the loading of a level's scripts.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CPtrArray_t.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/PtrListNode_t.h"

// CScriptVM::state
enum ScriptState : int32_t {
    kScriptHalted = 0,
    kScriptStopped = 2,
    kScriptSleeping = 3,
    kScriptRunToEnd = 5,     // runs without a time limit
    kScriptEventHandled = 6,  // the event's handler has ended
    kScriptRemoved = 7,       // (?) ended, and its machine is to be destroyed
};

// Slots of CEScriptManager::eventVms
enum ScriptEventSlot : int32_t {
    kEventOnCreate = 0,
    kEventOnDestroy = 1,
    kEvent30 = 30,  // OnDestroy runs after this one and the next (?)
    kEvent85 = 85,
};

// What CEScriptManager_Process returns
enum ScriptManagerStatus : int32_t {
    kManagerHasScripts = 1,
    kManagerFinished = 2,
};

// CScriptVM::opcode, the commands CScriptVM_ExecuteMathOps handles
enum ScriptMathOp : int32_t {
    kOpHalt = 0x55,
    kOpRound = 0x59,
    kOpFloor = 0x5A,
    kOpAbsInt = 0x5B,
    kOpAbsFloat = 0x5C,
    kOpSqrt = 0x5E,
    kOpSin = 0x64,
    kOpCos = 0x65,
    kOpTan = 0x66,
    kOpExp = 0x67,
    kOpLog = 0x68,
    kOpRandom = 0x69,
    kOpSleep = 0x6A,
    kOpAssert = 0x6B,
    kOpConcatStrings = 0x6C,
    kOpCopyString = 0x6D,
    kOpBeginWait1 = 0x6E,
    kOpBeginWait2 = 0x6F,
    kOpBeginWait3 = 0x70,
    kOpBeginWait4 = 0x71,
    kOpBeginWait5 = 0x72,
    kOpBeginWaitWithParams = 0x73,
    kOpEndWait = 0x74,
    kOpHalt2 = 0x75,
};

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

extern "C" {
extern int32_t g_LevelNumber_006ECBA0;
extern LevelName g_LevelNames_006EBF90[];
extern LevelName g_LevelFolders_006EB580[];
extern const char* g_LevelsPath_007595E4;
extern const char* g_LevelScriptFolder_0075971C;     // "Scripts/"
extern const char* g_LevelScriptExtension_007595D4;  // ".mls"
extern int32_t g_NumScriptPrograms_0078D6DC;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0041A2C0 st0(s0)
float FloorF_0041A2C0(float x);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x004B1810 eax()
uint32_t Clock_t_GetGameTimeMs_004B1810();
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

// @abi 0x005DED20 eax(s0)
int32_t LoadScriptFile_005DED20(const char* path);
// @abi 0x005DFB50 void(ecx,s0,s1)
void CEScriptManager_DestroyVM_005DFB50(CEScriptManager* self, CScriptVM* vm, int32_t freeVm);
// @abi 0x004031B6 eax(ecx)
int32_t CScriptVM_IsRunning_004031B6(CScriptVM* self);
// @abi 0x005E0960 st0(ecx)
float ScriptVM_t_PopFloatParam_005E0960(CScriptVM* self);
// @abi 0x005E0980 eax(ecx)
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
// @abi 0x005E0A80 void(ecx)
void ScriptVM_t_ResetState_005E0A80(CScriptVM* self);
// @abi 0x005E1450 eax(ecx,s0)
int32_t ScriptVM_t_Run_005E1450(CScriptVM* self, uint32_t timeLimit);

// The setters of the event slots. Each only stores the machine in its slot (the trigger and
// sighting ones check the entity's class first), so some share their code with unrelated classes.
// @abi 0x005DF1F0 void(ecx,s0)
void CEScriptManager_SetOnCreate_005DF1F0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x00554FC0 void(ecx,s0)
void TexAnimator_SetDirection_00554FC0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005FE470 void(ecx,s0)
void Sub_005FE470(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF200 void(ecx,s0)
void CEScriptManager_SetOnUseByPlayer_005DF200(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF210 void(ecx,s0)
void CEScriptManager_SetOnEnterTrigger_005DF210(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF240 void(ecx,s0)
void CEScriptManager_SetOnLeaveTrigger_005DF240(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF270 void(ecx,s0)
void CEScriptManager_SetOnVeryHighSighting_005DF270(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF2A0 void(ecx,s0)
void CEScriptManager_SetOnHighSighting_005DF2A0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF2D0 void(ecx,s0)
void CEScriptManager_SetOnMediumSighting_005DF2D0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF300 void(ecx,s0)
void CEScriptManager_SetOnHunterEnterArea_005DF300(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF310 void(ecx,s0)
void CEScriptManager_SetOnPlayerEnterArea_005DF310(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF320 void(ecx,s0)
void CEScriptManager_SetOnPickupInventoryItem_005DF320(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF330 void(ecx,s0)
void CEScriptManager_SetOnStartBurning_005DF330(CEScriptManager* self, CScriptVM* vm);
// @abi 0x0045EA60 void(ecx,s0)
void cAI_Goal_t_SetPath_0045EA60(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF340 void(ecx,s0)
void CEScriptManager_SetOnStartExploding_005DF340(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF350 void(ecx,s0)
void CEScriptManager_SetOnStartIgniting_005DF350(CEScriptManager* self, CScriptVM* vm);
// @abi 0x0045EAA0 void(ecx,s0)
void cAI_Goal_t_SetDistance_0045EAA0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF360 void(ecx,s0)
void CEScriptManager_SetOnBeingShot_005DF360(CEScriptManager* self, CScriptVM* vm);
// @abi 0x0045EAE0 void(ecx,s0)
void cAI_Goal_t_SetGuardFlag_0045EAE0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x0045EB00 void(ecx,s0)
void cAI_Goal_t_SetMoveMode_0045EB00(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF370 void(ecx,s0)
void CEScriptManager_SetOnFriendEnteringBuddyRadius_005DF370(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005666D0 void(ecx,s0)
void Episode_SetStarCount_005666D0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF380 eax(ecx,s0)
CScriptVM* CEScriptManager_SetOnHunterIdle_005DF380(CEScriptManager* self, CScriptVM* vm);
// @abi 0x005DF390 eax(ecx,s0)
CScriptVM* CEScriptManager_SetOnStartStunned_005DF390(CEScriptManager* self, CScriptVM* vm);
// @abi 0x00425FD0 void(ecx,s0)
void AISpeechRequest_t_SetHandle_00425FD0(CEScriptManager* self, CScriptVM* vm);
// @abi 0x00426020 void(ecx,s0)
void AISpeechRequest_t_SetParams_00426020(CEScriptManager* self, CScriptVM* vm);
}

// ---- Strings ----

static void CopyString(char* destination, const char* source)
{
    while ((*destination++ = *source++) != '\0') {
    }
}

static void AppendString(char* destination, const char* source)
{
    CopyString(destination + strlen(destination), source);
}

// ---- Text keys ----

// Replaces the text with its "not inverted" version (_NI) if it is one of the few keys, each on
// one level only, that have one.
// @fn 0x005D28F0 void(s0)
extern "C" void RemapNonInvertedTextKey_005D28F0(char* key)
{
    const char* level = g_LevelNames_006EBF90[g_LevelNumber_006ECBA0].text;
    if (strcmp(key, "EXEC") == 0 && _stricmp(level, "A01_Escape_Asylum") == 0) {
        sprintf(key, "EXEC_NI");
    } else if (strcmp(key, "GOAL5") == 0 && _stricmp(level, "A01_Escape_Asylum") == 0) {
        sprintf(key, "GL5_NI");
    } else if (strcmp(key, "NEX1") == 0 && _stricmp(level, "A01_Escape_Asylum") == 0) {
        sprintf(key, "NEX1_NI");
    } else if (strcmp(key, "JUMPTUT") == 0 && _stricmp(level, "A02_The_Old_House") == 0) {
        sprintf(key, "JPTU_NI");
    } else if (strcmp(key, "EE2") == 0 && _stricmp(level, "A04_SM_Nightclub") == 0) {
        sprintf(key, "EE2_NI");
    } else if (strcmp(key, "TGOAL06") == 0 && _stricmp(level, "A07_2Tolerance_Zone") == 0) {
        sprintf(key, "TGL6_NI");
    } else if (strcmp(key, "GOAL_4") == 0 && _stricmp(level, "A09_Burn") == 0) {
        sprintf(key, "GL4_NI");
    } else if (strcmp(key, "B11_A") == 0 && _stricmp(level, "A09_Burn") == 0) {
        sprintf(key, "B11A_NI");
    }
}

// ---- Opcodes ----

static void SetFloatResult(CScriptVM* vm, float value)
{
    AT(float, &vm->result, 0) = value;
}

// Lets the script run to its end without a time limit until kOpEndWait.
static void BeginWait(CScriptVM* vm)
{
    if (vm->isWaitActive == 0) {
        vm->savedState = vm->state;
        vm->state = kScriptRunToEnd;
        vm->isWaitActive = 1;
    }
}

// Runs the opcodes 0x55 to 0x75: maths, sleeping, strings and waits.
// @fn 0x005DDFB0 void(ecx)
extern "C" void CScriptVM_ExecuteMathOps_005DDFB0(CScriptVM* self)
{
    switch (self->opcode) {
    case kOpHalt:
    case kOpHalt2:
        self->state = kScriptHalted;
        break;
    case kOpRound: {
        float value = (float)(ScriptVM_t_PopFloatParam_005E0960(self) + 0.5);
        self->result = (int32_t)(int64_t)FloorF_0041A2C0(value);
        break;
    }
    case kOpFloor:
        self->result = (int32_t)(int64_t)FloorF_0041A2C0(ScriptVM_t_PopFloatParam_005E0960(self));
        break;
    case kOpAbsInt: {
        int32_t value = (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
        self->result = value < 0 ? (int32_t)(0u - (uint32_t)value) : value;
        break;
    }
    case kOpAbsFloat:
        SetFloatResult(self, (float)fabs(ScriptVM_t_PopFloatParam_005E0960(self)));
        break;
    case kOpSqrt:
        SetFloatResult(self, (float)sqrt(ScriptVM_t_PopFloatParam_005E0960(self)));
        break;
    case kOpSin:
        SetFloatResult(self, (float)sin(ScriptVM_t_PopFloatParam_005E0960(self)));
        break;
    case kOpCos:
        SetFloatResult(self, (float)cos(ScriptVM_t_PopFloatParam_005E0960(self)));
        break;
    case kOpTan:
        SetFloatResult(self, (float)tan(ScriptVM_t_PopFloatParam_005E0960(self)));
        break;
    case kOpExp:
        SetFloatResult(self, (float)exp(ScriptVM_t_PopFloatParam_005E0960(self)));
        break;
    case kOpLog:
        SetFloatResult(self, (float)log(ScriptVM_t_PopFloatParam_005E0960(self)));
        // The original has no break here: it goes on to pop another parameter and overwrites the
        // logarithm with a random number.
        [[fallthrough]];
    case kOpRandom: {
        uint32_t limit = (uint32_t)ScriptVM_t_PopIntParam_005E0980(self);
        self->result = (int32_t)(((uint32_t)Random_00401000() & 0xFFFF) % limit);
        break;
    }
    case kOpSleep:
        self->sleepDuration = (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
        self->sleepStart = (int32_t)Clock_t_GetGameTimeMs_004B1810();
        self->savedState = self->state;
        self->state = kScriptSleeping;
        break;
    case kOpAssert:
        if (ScriptVM_t_PopIntParam_005E0980(self) == 0) {
            aAI_EntityInterface_NullStub_ret4_004670B0(2);  // an error report, empty in this build
        }
        break;
    case kOpConcatStrings: {
        // Every string comes with a size; only the destination's is used.
        ScriptVM_t_PopIntParam_005E0980(self);
        const char* second = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        ScriptVM_t_PopIntParam_005E0980(self);
        const char* first = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        uint32_t size = (uint32_t)ScriptVM_t_PopIntParam_005E0980(self);
        char* destination = (char*)ScriptVM_t_PopIntParam_005E0980(self);
        destination[0] = '\0';
        strncat(destination, first, size);
        strncat(destination, second, size);
        break;
    }
    case kOpCopyString: {
        // The sizes are ignored.
        ScriptVM_t_PopIntParam_005E0980(self);
        const char* source = (const char*)ScriptVM_t_PopIntParam_005E0980(self);
        ScriptVM_t_PopIntParam_005E0980(self);
        char* destination = (char*)ScriptVM_t_PopIntParam_005E0980(self);
        CopyString(destination, source);
        break;
    }
    case kOpBeginWaitWithParams:
        ScriptVM_t_PopIntParam_005E0980(self);
        ScriptVM_t_PopIntParam_005E0980(self);
        BeginWait(self);
        break;
    case kOpBeginWait1:
    case kOpBeginWait2:
    case kOpBeginWait3:
    case kOpBeginWait4:
    case kOpBeginWait5:
        BeginWait(self);
        break;
    case kOpEndWait:
        self->state = self->savedState;
        self->savedState = 0;
        self->isWaitActive = 0;
        break;
    default:
        break;
    }
}

// ---- Script managers ----

// Puts a script's machine in the manager's slot for the event the script is named after. Scripts
// with any other name are left alone. Case matters, and three of the names start with a capital.
// @fn 0x005DE490 void(s0,s1)
extern "C" void CEScriptManager_BindEventByName_005DE490(CScriptVM* vm, CEScriptManager* manager)
{
    if (strcmp(vm->name, "oncreate") == 0) {
        CEScriptManager_SetOnCreate_005DF1F0(manager, vm);
    }
    if (strcmp(vm->name, "ondestroy") == 0) {
        TexAnimator_SetDirection_00554FC0(manager, vm);
    }
    if (strcmp(vm->name, "ondamage") == 0) {
        Sub_005FE470(manager, vm);
    }

    const char* name = vm->name;
    if (strcmp(name, "onusebyplayer") == 0) {
        CEScriptManager_SetOnUseByPlayer_005DF200(manager, vm);
    } else if (strcmp(name, "onentertrigger") == 0) {
        CEScriptManager_SetOnEnterTrigger_005DF210(manager, vm);
    } else if (strcmp(name, "onleavetrigger") == 0) {
        CEScriptManager_SetOnLeaveTrigger_005DF240(manager, vm);
    } else if (strcmp(name, "onveryhighsighting") == 0) {
        CEScriptManager_SetOnVeryHighSighting_005DF270(manager, vm);
    } else if (strcmp(name, "onhighsighting") == 0) {
        CEScriptManager_SetOnHighSighting_005DF2A0(manager, vm);
    } else if (strcmp(name, "onmediumsighting") == 0) {
        CEScriptManager_SetOnMediumSighting_005DF2D0(manager, vm);
    } else if (strcmp(name, "onhunterenterarea") == 0) {
        CEScriptManager_SetOnHunterEnterArea_005DF300(manager, vm);
    } else if (strcmp(name, "onplayerenterarea") == 0) {
        CEScriptManager_SetOnPlayerEnterArea_005DF310(manager, vm);
    } else if (strcmp(name, "onpickupinventoryitem") == 0) {
        CEScriptManager_SetOnPickupInventoryItem_005DF320(manager, vm);
    } else if (strcmp(name, "onstartburning") == 0) {
        // The original tests this name twice in a row.
        CEScriptManager_SetOnStartBurning_005DF330(manager, vm);
    } else if (strcmp(name, "onstopburning") == 0) {
        cAI_Goal_t_SetPath_0045EA60(manager, vm);
    } else if (strcmp(name, "onstartexploding") == 0) {
        CEScriptManager_SetOnStartExploding_005DF340(manager, vm);
    } else if (strcmp(name, "onstartigniting") == 0) {
        CEScriptManager_SetOnStartIgniting_005DF350(manager, vm);
    } else if (strcmp(name, "onstopigniting") == 0) {
        cAI_Goal_t_SetDistance_0045EAA0(manager, vm);
    } else if (strcmp(name, "onbeingshot") == 0) {
        CEScriptManager_SetOnBeingShot_005DF360(manager, vm);
    } else if (strcmp(name, "onstartelectrocuting") == 0) {
        cAI_Goal_t_SetGuardFlag_0045EAE0(manager, vm);
    } else if (strcmp(name, "onstopelectrocuting") == 0) {
        cAI_Goal_t_SetMoveMode_0045EB00(manager, vm);
    } else if (strcmp(name, "onfriendenteringbuddyradius") == 0) {
        CEScriptManager_SetOnFriendEnteringBuddyRadius_005DF370(manager, vm);
    } else if (strcmp(name, "onfriendleavingbuddyradius") == 0) {
        Episode_SetStarCount_005666D0(manager, vm);
    } else if (strcmp(name, "Onhunteridle") == 0) {
        CEScriptManager_SetOnHunterIdle_005DF380(manager, vm);
    } else if (strcmp(name, "Onstartstunned") == 0) {
        CEScriptManager_SetOnStartStunned_005DF390(manager, vm);
    } else if (strcmp(name, "Onstopstunned") == 0) {
        AISpeechRequest_t_SetHandle_00425FD0(manager, vm);
    } else if (strcmp(name, "onhunterreachednode") == 0) {
        AISpeechRequest_t_SetParams_00426020(manager, vm);
    }
}

// Loads the current level's script file, <levels><level>\Scripts/<level>.mls, and adds the number of
// programs in it to the total, which it returns.
// @fn 0x005DEEC0 eax()
extern "C" int32_t LoadLevelScripts_005DEEC0()
{
    const char* folder = g_LevelFolders_006EB580[g_LevelNumber_006ECBA0].text;
    uint32_t size = (uint32_t)(strlen(g_LevelsPath_007595E4) + strlen(folder) + strlen(g_LevelScriptFolder_0075971C) +
                               strlen(folder) + strlen(g_LevelScriptExtension_007595D4) + 5);
    char* path = (char*)Mem_Alloc_00580ED0(size);
    CopyString(path, g_LevelsPath_007595E4);
    AppendString(path, folder);
    AppendString(path, "\\");
    AppendString(path, g_LevelScriptFolder_0075971C);
    AppendString(path, folder);
    AppendString(path, g_LevelScriptExtension_007595D4);

    // A file that cannot be opened counts as -1.
    g_NumScriptPrograms_0078D6DC += LoadScriptFile_005DED20(path);
    Mem_Free_00580EF0(path);
    return g_NumScriptPrograms_0078D6DC;
}

// Makes the machine under the list's cursor the current one and moves the cursor on; the current
// machine is null at the end of the list.
static CScriptVM* NextVm(CEScriptManager* manager)
{
    PtrListNode_t* node = manager->scripts.cursor;
    CScriptVM* vm = nullptr;
    if (node != nullptr) {
        vm = (CScriptVM*)node->data;
        manager->scripts.cursor = node->next;
    }
    manager->currentVm = vm;
    return vm;
}

static CScriptVM* FirstVm(CEScriptManager* manager)
{
    manager->scripts.cursor = manager->scripts.head;
    return NextVm(manager);
}

static void DestroyAllVms(CEScriptManager* manager)
{
    FirstVm(manager);
    while (manager->currentVm != nullptr) {
        CEScriptManager_DestroyVM_005DFB50(manager, manager->currentVm, 1);
        NextVm(manager);
    }
}

// Runs the manager's scripts for a frame. While the entity's OnCreate script has not finished,
// only that one runs. Once OnDestroy has run, all of the manager's machines are destroyed.
// @fn 0x005DFD80 eax(ecx,s0)
extern "C" int32_t CEScriptManager_Process_005DFD80(CEScriptManager* self, uint32_t timeLimit)
{
    CScriptVM* onCreate = self->eventVms[kEventOnCreate];
    bool runAll = true;
    if (self->entity == nullptr) {
        onCreate = nullptr;
    } else if (onCreate != nullptr) {
        runAll = onCreate->state == kScriptEventHandled || onCreate->state == kScriptStopped;
    }

    FirstVm(self);
    while (self->currentVm != nullptr) {
        if ((self->currentVm == onCreate || runAll) && CScriptVM_IsRunning_004031B6(self->currentVm)) {
            int32_t state = ScriptVM_t_Run_005E1450(self->currentVm, timeLimit);
            if (self->currentVm == nullptr) {
                break;
            }
            // These two events are followed by OnDestroy at once.
            if (self->currentVm == self->eventVms[kEvent30] || self->currentVm == self->eventVms[kEvent85]) {
                CScriptVM* onDestroy = self->eventVms[kEventOnDestroy];
                if (onDestroy != nullptr) {
                    self->currentVm = onDestroy;
                    onDestroy->state = kScriptRunToEnd;
                    state = ScriptVM_t_Run_005E1450(self->currentVm, timeLimit);
                }
            }
            if (state == kScriptEventHandled) {
                if (self->currentVm != nullptr) {
                    self->currentVm->state = kScriptStopped;
                    ScriptVM_t_ResetState_005E0A80(self->currentVm);
                    if (self->currentVm == self->eventVms[kEventOnDestroy]) {
                        DestroyAllVms(self);
                    }
                }
            } else if (state == kScriptRemoved) {
                if (self->currentVm == self->eventVms[kEventOnDestroy]) {
                    DestroyAllVms(self);
                } else {
                    CEScriptManager_DestroyVM_005DFB50(self, self->currentVm, 1);
                }
            }
        }
        NextVm(self);
    }
    return self->scripts.count != 0 ? kManagerHasScripts : kManagerFinished;
}
