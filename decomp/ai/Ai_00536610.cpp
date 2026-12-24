// Environmental executions (list, constructor, destructor), the AI timer, the AI system's
// update and shutdown, and the static constructors/destructors of a few AI globals.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AISystem_t.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_BanterManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/classes/neo_Cylinder.h"
#include "mh2/classes/neo_PathSearch.h"

// A std::vector as MSVC 2005 lays it out; the first word is not used here.
struct RawVector {
    uint32_t unused;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(RawVector, 0x10);

// One cell of the navigation graph's lookup grid.
struct GraphGridBucket {
    RawVector nodes;
    uint32_t unk_10[2];
};
MH2_SIZE(GraphGridBucket, 0x18);

// A checked std::vector iterator.
struct VectorIterator {
    void* container;
    void* position;
};

extern "C" {
extern uint8_t vt_EnvironmentalExecution_006619EC[];
extern uint8_t vt_CMeleeTraits_0063DD1C[];
extern uint8_t vt_CCombatRepeats_0063DD14[];
extern const char g_EmptyString_0063B731[];

extern PtrList_t g_EnvironmentalExecutions_00759304;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_AiFrameCounter_0075F71C;
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern cAI_BanterManager_t g_AiBanterManager_006E5DC0;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];
extern RawVector g_EntityNameHash_00757638[256];
extern GraphGridBucket g_GraphGridBuckets_006DEAF0[1024];
extern uint8_t g_Instance_0076DE20[];
extern uint32_t g_InstanceGuard_0076DE2C;

// AI modules, only passed on by address here.
extern uint8_t g_AiMemory_006E4AF4[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiCommsManager_006E5950[];
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint8_t g_GenMemory_0075F724[];

void* CEntity_Constructor_004E6750(CEntity* self, void* instance);
void CEntity_Destructor_004E79A0(CEntity* self);
void* String_t_String_t_005FDE50(void* self, const char* text);
void String_t_Dtor_005FDB40(void* self);
void* Cylinder_Cylinder_00584300(neo_Cylinder* self);
void Sub_00584320(neo_Cylinder* self);
void* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, void* node);
void EnvironmentalExecution_LinkObjectAndNode_00536A20(EnvironmentalExecution* self);
void Mem_Free_00580EF0(void* block);

void AiSenses_t_ClearActive_004265E6(void* self);
void cAI_UniqueIdManager_t_Shutdown_00435190(void* self);
void cAI_CommsManager_t_Shutdown_007B14D0(void* self);
void cAI_Manager_t_Shutdown_004CBE80(void* self);
void cAI_LeaderMemoryManager_t_Shutdown_0045F6A0(void* self);
void cAI_IdentifierManager_t_Shutdown_007B1BB0(void* self);
void modAI_Memory_Term_00475750(void* self);
void modGEN_Memory_Shutdown_0056A300(void* self);
void NullStub_004E1150();
void cAI_LeaderMemoryManager_t_Update_007B5350(void* self);
void cAI_SoundManager_t_Update_00429EF0(void* self);
void cAI_Manager_t_Update_004344A0(void* self);

void _invalid_parameter_noinfo_00618954();
void* vector_Assign_007AAB80(void* self, const void* other);
void* vector_ErasePath_005881A0(void* self, VectorIterator* result, void* container, void* position);

void* AIContactInfo_t_AIContactInfo_t_00427170(AIContactInfo_t* self);
void* cAI_BanterManager_t_Construct_0042DD20(cAI_BanterManager_t* self);
void* CMeleeTraits_Ctor_00473D00(CMeleeTraits* self);
void StaticDtorAiContactInfo_00635840();
void StaticDtorAiBanterManager_00635890();
void StaticDtorEntityNameHash_00635E20();
}
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x004E79A0 void(ecx)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00584300 eax(ecx)
// @abi 0x00584320 void(ecx)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x00536A20 void(ecx)
// @abi 0x00580EF0 void(s0)
// @abi 0x004265E6 void(ecx)
// @abi 0x00435190 void(ecx)
// @abi 0x007B14D0 void(ecx)
// @abi 0x004CBE80 void(ecx)
// @abi 0x0045F6A0 void(ecx)
// @abi 0x007B1BB0 void(ecx)
// @abi 0x00475750 void(ecx)
// @abi 0x0056A300 void(ecx)
// @abi 0x004E1150 void()
// @abi 0x007B5350 void(ecx)
// @abi 0x00429EF0 void(ecx)
// @abi 0x004344A0 void(ecx)
// @abi 0x007AAB80 eax(ecx,s0)
// @abi 0x005881A0 eax(ecx,s0,s1,s2)
// @abi 0x00427170 eax(ecx)
// @abi 0x0042DD20 eax(ecx)
// @abi 0x00473D00 eax(ecx)

// ---- Environmental executions ----

// Fades the marker in by one step, up to its full strength.
// @fn 0x00536610 void(ecx)
extern "C" void EnvironmentalExecution_IncreaseMarkerAlpha_00536610(EnvironmentalExecution* self)
{
    self->markerAlpha += 4;
    if (self->markerAlpha > 0xB4) {
        self->markerAlpha = 0xB4;
    }
}

// Builds an empty environmental execution and adds it to the global list.
// @fn 0x005368F0 eax(ecx,s0)
extern "C" void* EnvironmentalExecution_EnvironmentalExecution_005368F0(EnvironmentalExecution* self, void* instance)
{
    CEntity_Constructor_004E6750(self, instance);
    AT(void*, self, 0) = vt_EnvironmentalExecution_006619EC;
    self->markerAlpha = 2;
    self->executionType = 0;
    String_t_String_t_005FDE50(&self->executionObject, g_EmptyString_0063B731);
    Cylinder_Cylinder_00584300((neo_Cylinder*)self->area);

    for (int i = 0; i < 4; i++) {
        self->hunterStart[i] = 0.0f;
        self->hunterStartWorld[i] = 0.0f;
        self->hunterLookWorld[i] = 0.0f;
        self->playerStart[i] = 0.0f;
    }
    float* unnamedVectors = (float*)(&AT(uint8_t, self, 0x224));
    for (int i = 0; i < 8; i++) {
        unnamedVectors[i] = 0.0f;
    }
    self->hunterLookX = 0.0f;
    self->hunterLookZ = 0.0f;
    self->playerLookX = 0.0f;
    self->playerLookZ = 0.0f;

    String_t_String_t_005FDE50(&self->objectAnimation, g_EmptyString_0063B731);
    self->objectEntity = nullptr;
    self->listNode = nullptr;
    self->navNode = nullptr;
    self->inUse = false;
    self->enabled = true;
    self->listNode = PtrList_t_PushFront_00556F10(&g_EnvironmentalExecutions_00759304, self);
    return self;
}

// Connects every environmental execution to its object and nearest navigation node.
// @fn 0x00536F00 void()
extern "C" void EnvironmentalExecution_LinkAll_00536F00()
{
    for (PtrListNode_t* node = g_EnvironmentalExecutions_00759304.head; node; node = node->next) {
        EnvironmentalExecution_LinkObjectAndNode_00536A20((EnvironmentalExecution*)node->data);
    }
}

// Releases every environmental execution that a hunter had claimed.
// @fn 0x00536F20 void()
extern "C" void EnvironmentalExecution_ClearAllInUse_00536F20()
{
    for (PtrListNode_t* node = g_EnvironmentalExecutions_00759304.head; node; node = node->next) {
        ((EnvironmentalExecution*)node->data)->inUse = false;
    }
}

// The environmental execution at this navigation node, or null.
// @fn 0x00537130 eax(s0)
extern "C" EnvironmentalExecution* EnvironmentalExecution_FindByNavNode_00537130(void* navNode)
{
    for (PtrListNode_t* node = g_EnvironmentalExecutions_00759304.head; node; node = node->next) {
        EnvironmentalExecution* execution = (EnvironmentalExecution*)node->data;
        if (execution->navNode == navNode) {
            return execution;
        }
    }
    return nullptr;
}

// Takes the execution off the global list and destroys its members and base.
// @fn 0x00537160 void(ecx)
extern "C" void EnvironmentalExecution_Destructor_00537160(EnvironmentalExecution* self)
{
    AT(void*, self, 0) = vt_EnvironmentalExecution_006619EC;
    if (self->listNode) {
        LinkedList_t_Remove_004EBA80(&g_EnvironmentalExecutions_00759304, self->listNode);
        self->listNode = nullptr;
    }
    String_t_Dtor_005FDB40(&self->objectAnimation);
    Sub_00584320((neo_Cylinder*)self->area);
    String_t_Dtor_005FDB40(&self->executionObject);
    CEntity_Destructor_004E79A0(self);
}

// Destroys the object and frees its memory when bit 0 of flags is set.
// @fn 0x005371C0 eax(ecx,s0:b)
extern "C" void* EnvironmentalExecution_ScalarDeletingDtor_005371C0(EnvironmentalExecution* self, uint8_t flags)
{
    EnvironmentalExecution_Destructor_00537160(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- AI timer ----

// Whether the AI clock has reached this time. (A method, but it never uses its object.)
// @fn 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs)
{
    return g_GameTimeMs_006ECE6C >= timeMs;
}

// Turns a duration into milliseconds: positive values are seconds, -1..-6 are presets.
// @fn 0x00569AE0 eax(s0)
extern "C" int32_t cGEN_Timer_t_PresetToMs_00569AE0(int32_t duration)
{
    if (duration < -6) {
        return 0;
    }
    switch (duration) {
    case -6: return 1500;
    case -5: return 666;
    case -4: return 500;
    case -3: return 250;
    case -2: return 166;
    case -1: return 100;
    case 0: return 0;
    default: return duration * 1000;
    }
}

// Clears the timer if it is running.
// @fn 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self)
{
    if (AT(int32_t, self, 0) != 0) {
        AT(int32_t, self, 0) = 0;
        AT(int32_t, self, 4) = 0;
    }
}

// ---- AI system ----

// Shuts the AI modules down, in the reverse order of their start.
// @fn 0x00569C80 void(ecx)
extern "C" void AISystem_t_Shutdown_00569C80(AISystem_t* self)
{
    AiSenses_t_ClearActive_004265E6(&g_AiBanterManager_006E5DC0);
    cAI_UniqueIdManager_t_Shutdown_00435190(g_AiUniqueIdManager_006E7250);
    // The sound manager's shutdown is identical code, so the linker merged the two.
    cAI_UniqueIdManager_t_Shutdown_00435190(g_AiSoundManager_006E4B28);
    cAI_CommsManager_t_Shutdown_007B14D0(g_AiCommsManager_006E5950);
    cAI_Manager_t_Shutdown_004CBE80(g_AiManager_006E5F78);
    cAI_LeaderMemoryManager_t_Shutdown_0045F6A0(g_AiLeaderMemoryManager_006E6D80);
    cAI_IdentifierManager_t_Shutdown_007B1BB0(g_AiIdentifierManager_006E5968);
    modAI_Memory_Term_00475750(g_AiMemory_006E4AF4);
    modGEN_Memory_Shutdown_0056A300(g_GenMemory_0075F724);
    NullStub_004E1150();  // debug module at 0075F76D
    self->initialised = 0;
}

// Counts the frame and updates the AI modules; the empty calls are modules with no update.
// @fn 0x00569CF0 void(ecx)
extern "C" void AISystem_t_Update_00569CF0(AISystem_t* self)
{
    if (!self->initialised) {
        return;
    }
    g_AiFrameCounter_0075F71C++;
    NullStub_004E1150();  // debug module at 0075F76D
    NullStub_004E1150();  // general memory
    NullStub_004E1150();  // AI memory
    cAI_LeaderMemoryManager_t_Update_007B5350(g_AiLeaderMemoryManager_006E6D80);
    cAI_SoundManager_t_Update_00429EF0(g_AiSoundManager_006E4B28);
    NullStub_004E1150();  // banter manager
    cAI_Manager_t_Update_004344A0(g_AiManager_006E5F78);
    NullStub_004E1150();  // comms manager
}

// ---- Path search ----

// Makes the first queued path the current one and removes it from the queue.
// @fn 0x00588300 void(ecx)
extern "C" void PathSearch_PopPath_00588300(neo_PathSearch* self)
{
    // Each queued path is a vector of 16 bytes.
    if (!self->pathQueueBegin || ((uint8_t*)self->pathQueueEnd - (uint8_t*)self->pathQueueBegin) >> 4 == 0) {
        _invalid_parameter_noinfo_00618954();
    }
    vector_Assign_007AAB80(&AT(uint8_t, self, 0x20), self->pathQueueBegin);

    void* first = self->pathQueueBegin;
    if ((uintptr_t)first > (uintptr_t)self->pathQueueEnd) {
        _invalid_parameter_noinfo_00618954();
    }
    VectorIterator next;
    vector_ErasePath_005881A0(self, &next, self, first);
}

// ---- Static objects ----

// The static object at 0076DE20; the first call only marks it as constructed.
// @fn 0x00434483 eax()
extern "C" void* GetInstance_76DE20_00434483()
{
    if (!(g_InstanceGuard_0076DE2C & 1)) {
        g_InstanceGuard_0076DE2C |= 1;
    }
    return g_Instance_0076DE20;
}

// @fn 0x00632A20 void()
extern "C" void StaticInit_6E4AFC_00632A20()
{
    AIContactInfo_t_AIContactInfo_t_00427170(&g_AiContactInfo_006E4AFC);
    atexit(StaticDtorAiContactInfo_00635840);
}

// @fn 0x00632AC0 void()
extern "C" void StaticInit_6E5DC0_00632AC0()
{
    cAI_BanterManager_t_Construct_0042DD20(&g_AiBanterManager_006E5DC0);
    atexit(StaticDtorAiBanterManager_00635890);
}

// Frees the node lists of the navigation graph's grid, last cell first.
// @fn 0x006357F0 void()
extern "C" void StaticDtorGraphGridBuckets_006357F0()
{
    for (int i = 1023; i >= 0; i--) {
        RawVector* nodes = &g_GraphGridBuckets_006DEAF0[i].nodes;
        if (nodes->begin) {
            Mem_Free_00580EF0(nodes->begin);
        }
        nodes->begin = nullptr;
        nodes->end = nullptr;
        nodes->capacityEnd = nullptr;
    }
}

// Destroys the melee trait table, last entry first.
// @fn 0x00635910 void()
extern "C" void StaticDtorMeleeTraits_00635910()
{
    for (int i = 32; i >= 0; i--) {
        CMeleeTraits* traits = &g_MeleeTraits_006E7B80[i];
        AT(void*, traits, 0) = vt_CMeleeTraits_0063DD1C;
        String_t_Dtor_005FDB40(&traits->name);
        AT(void*, traits, 4) = vt_CCombatRepeats_0063DD14;  // the embedded CCombatRepeats
    }
}

// @fn 0x00632BA0 void()
extern "C" void StaticInit_632BA0_00632BA0()
{
    for (int i = 0; i < 33; i++) {
        CMeleeTraits_Ctor_00473D00(&g_MeleeTraits_006E7B80[i]);
    }
    atexit(StaticDtorMeleeTraits_00635910);
}

// Empties the 256 buckets of the entity name table.
// @fn 0x006333F0 void()
extern "C" void StaticInit_6333F0_006333F0()
{
    for (int i = 0; i < 256; i++) {
        g_EntityNameHash_00757638[i].begin = nullptr;
        g_EntityNameHash_00757638[i].end = nullptr;
        g_EntityNameHash_00757638[i].capacityEnd = nullptr;
    }
    atexit(StaticDtorEntityNameHash_00635E20);
}

// ---- Pieces of functions in other files ----
// Each of these addresses is the middle of a function that starts 11 or 12 bytes earlier and
// makes the stack frame and registers used here; the whole function is decompiled there.
// @skip 0x007BC41C not a function: inside cAI_ControllerBoundary_ConsumeWaitTimer (007BC410)
// @skip 0x007BE44B not a function: inside cAI_ControllerGoto_ConsumeArriveTimer (007BE440)
// @skip 0x007C295B not a function: inside cAI_CoordinateGuard_CheckMemberCommsTimer (007C2950)
