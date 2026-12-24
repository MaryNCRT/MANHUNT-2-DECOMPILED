// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AISystem_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CLeader.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
void CNavPoint_SetPosition_0049CF30(void*, word_t);
void CNavLine_Update_0049D340(void*);
void PtrList_t_Clear_00605A80(void*);
void CNavTactics_SetMoveDistance_0049E060(void*, float);
void cAI_Manager_t_OnEntityRemoved_004C69E0(void*, void*);
void CAutoPed_StartAct1B_0051CD60(void*);
void CPed_Die_005049E0(void*, bool);
void Sub_004F8C40(word_t);
void CAutoPed_ClearMoveRequest_0051D500(void*);
word_t PtrList_t_PushFront_00556F10(void*, void*);
void CEntity_PlaceInWorld_004E8350(void*, word_t);
word_t cGEN_Timer_t_PresetToMs_00569AE0(word_t);
void NullStub_004E1150();
void modGEN_Memory_Initialise_0056A1E0(void*);
void modAI_Memory_Init_00432E60(void*);
void cAI_IdentifierManager_t_Initialise_007B1B60(void*);
void cAI_LeaderMemoryManager_t_Initialise_007B5510(void*);
void cAI_Manager_t_Initialise_007B5170(void*);
void cAI_CommsManager_t_Initialise_0042C060(void*);
void cAI_SoundManager_t_Initialise_007AFC80(void*);
void cAI_UniqueIdManager_t_Initialise_004233D0(void*);
void cAI_BanterManager_t_Initialise_0042DFE0(void*);
void modAI_Debug_modAI_Debug_007AAE70(void*);
void StaticDtorAiDebug_00635830();
void modAI_Memory_modAI_Memory_004023C0(void*);
void StaticDtorAiMemory_00635850();
void cAI_IdentifierManager_t_Construct_007B188C(void*);
void StaticDtorAiIdentifierManager_00635880();
void cAI_Manager_t_Construct_00434110(void*);
void StaticDtorAiManager_006358A0();
void cAI_LeaderMemoryManager_t_Construct_00434500(void*);
void StaticDtorAiLeaderMemoryManager_006358B0();
void Sub_00636AE0();
void cAI_ControllerIdle_Constructor_0044C5C0(void*);
void StaticDtorAiControllerIdle_00636AF0();
extern uint8_t g_0063BEEC[];
extern uint8_t g_DynamicLightNodes_006DE150[];
extern uint8_t g_DarkNodes_006DE160[];
extern uint8_t g_006E4AF0[];
extern uint8_t g_AiMemory_006E4AF4[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiCommsManager_006E5950[];
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiBanterManager_006E5DC0[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint8_t g_UnusedSearchNodes_006E7ABC[];
extern uint8_t g_GameTimeMs_006ECE6C[];
extern uint8_t g_EntityLightsSetUp_0075754C[];
extern uint8_t g_AiFrameCounter_0075F71C[];
extern uint8_t g_GenMemory_0075F724[];
extern uint8_t g_0076CF30[];
}
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D340 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x0049E060 void(ecx,s0)
// @abi 0x004C69E0 void(ecx,s0)
// @abi 0x0051CD60 eax(ecx)
// @abi 0x005049E0 void(ecx,s0:b)
// @abi 0x004F8C40 eax(s0)
// @abi 0x0051D500 void(ecx)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004E8350 eax(ecx,s0)
// @abi 0x00569AE0 eax(s0)
// @abi 0x004E1150 void()
// @abi 0x0056A1E0 void(ecx)
// @abi 0x00432E60 void(ecx)
// @abi 0x007B1B60 void(ecx)
// @abi 0x007B5510 void(ecx)
// @abi 0x007B5170 eax(ecx)
// @abi 0x0042C060 eax(ecx)
// @abi 0x007AFC80 void(ecx)
// @abi 0x004233D0 void(ecx)
// @abi 0x0042DFE0 void(ecx)
// @abi 0x007AAE70 eax(ecx)
// @abi 0x00635830 eax()
// @abi 0x004023C0 eax(ecx)
// @abi 0x00635850 eax()
// @abi 0x007B188C eax(ecx)
// @abi 0x00635880 void()
// @abi 0x00434110 eax(ecx)
// @abi 0x006358A0 eax()
// @abi 0x00434500 eax(ecx)
// @abi 0x006358B0 void()
// @abi 0x00636AE0 void()
// @abi 0x0044C5C0 eax(ecx)
// @abi 0x00636AF0 eax()

// @fn 0x0049D120 void(ecx,s0)
extern "C" void CNavPoint_SetNode_0049D120(CNavPoint* self, word_t a1)
{
    self->type = 2;
    self->reference = (void*)(a1);
    CNavPoint_SetPosition_0049CF30(self, a1);
}

// @fn 0x0049D4B0 void(ecx,s0,s1)
extern "C" void CNavLine_SetPoints_0049D4B0(CNavLine* self, word_t a1, word_t a2)
{
    self->start = (void*)(a1);
    self->end = (void*)(a2);
    CNavLine_Update_0049D340(self);
}

// @fn 0x004A0020 void(ecx,s0)
extern "C" void CNavTactics_MoveToPosition_004A0020(CNavTactics* self, word_t a1)
{
    self->mode = 4;
    AT(word_t, self, 0x448) = 0;
    self->m_isStuck = 0;
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x2B0));
    AT(word_t, self, 0x2D0) = 0;
    AT(word_t, ((uint8_t*)self + 0xE8), 0x14) = 3;
    AT(word_t, ((uint8_t*)self + 0xE8), 0x18) = a1;
    CNavPoint_SetPosition_0049CF30(((uint8_t*)self + 0xE8), a1);
    AT(word_t, ((uint8_t*)self + 0x104), 0x14) = 3;
    AT(word_t, ((uint8_t*)self + 0x104), 0x18) = a1;
    CNavPoint_SetPosition_0049CF30(((uint8_t*)self + 0x104), a1);
    AT(word_t, ((uint8_t*)self + 0x120), 0x14) = 3;
    AT(word_t, ((uint8_t*)self + 0x120), 0x18) = a1;
    CNavPoint_SetPosition_0049CF30(((uint8_t*)self + 0x120), a1);
    CNavTactics_SetMoveDistance_0049E060(self, AT(float, g_0063BEEC, 0));
}

// @fn 0x0051D600 void(ecx)
extern "C" void CAutoPed_DropDeadStop_0051D600(CAutoPed* self)
{
    cAI_Manager_t_OnEntityRemoved_004C69E0(g_AiManager_006E5F78, self);
    CAutoPed_StartAct1B_0051CD60(self);
    CPed_Die_005049E0(self, 0);
}

// @fn 0x0051D6B0 void(ecx)
extern "C" void CAutoPed_SetAction4D4_0051D6B0(CAutoPed* self)
{
    AT(word_t, self, 0x4D4) = 1;
}

// @fn 0x0051D6D0 void(ecx)
extern "C" void CAutoPed_SetAction544_0051D6D0(CAutoPed* self)
{
    AT(word_t, self, 0x544) = 1;
}

// @fn 0x0051D6E0 void(ecx)
extern "C" void CAutoPed_ClearAction544_0051D6E0(CAutoPed* self)
{
    AT(word_t, self, 0x544) = 0;
}

// @fn 0x0051D710 void(ecx)
extern "C" void CAutoPed_SetAction500_0051D710(CAutoPed* self)
{
    AT(word_t, self, 0x500) = 1;
}

// @fn 0x0051D720 void(ecx)
extern "C" void CAutoPed_ClearAction500_0051D720(CAutoPed* self)
{
    AT(word_t, self, 0x500) = 0;
}

// @fn 0x0051D730 eax(ecx)
extern "C" word_t CAutoPed_GetAction500_0051D730(CAutoPed* self)
{
    return AT(word_t, self, 0x500);
}

// @fn 0x0051D740 void(ecx)
extern "C" void CAutoPed_SetAction4F8_0051D740(CAutoPed* self)
{
    AT(word_t, self, 0x4F8) = 1;
}

// @fn 0x0051D750 void(ecx)
extern "C" void CAutoPed_ClearAction4F8_0051D750(CAutoPed* self)
{
    AT(word_t, self, 0x4F8) = 0;
}

// @fn 0x0051D760 void(ecx)
extern "C" void CAutoPed_SetAction4FC_0051D760(CAutoPed* self)
{
    AT(word_t, self, 0x4FC) = 1;
}

// @fn 0x0051D770 void(ecx)
extern "C" void CAutoPed_ClearAction4FC_0051D770(CAutoPed* self)
{
    AT(word_t, self, 0x4FC) = 0;
}

// @fn 0x0051D780 void(ecx)
extern "C" void CAutoPed_SetAction538_0051D780(CAutoPed* self)
{
    AT(word_t, self, 0x538) = 1;
}

// @fn 0x0051D790 void(ecx)
extern "C" void CAutoPed_ClearAction538_0051D790(CAutoPed* self)
{
    AT(word_t, self, 0x538) = 0;
}

// @fn 0x0051D7A0 eax(ecx)
extern "C" word_t CAutoPed_GetAction538_0051D7A0(CAutoPed* self)
{
    return AT(word_t, self, 0x538);
}

// @fn 0x0051D7B0 void(ecx)
extern "C" void CAutoPed_SetAction4E4_0051D7B0(CAutoPed* self)
{
    AT(word_t, self, 0x4E4) = 1;
}

// @fn 0x0051D7C0 void(ecx)
extern "C" void CAutoPed_ClearAction4E4_0051D7C0(CAutoPed* self)
{
    AT(word_t, self, 0x4E4) = 0;
}

// @fn 0x0051D7D0 eax(ecx)
extern "C" word_t CAutoPed_GetAction4E4_0051D7D0(CAutoPed* self)
{
    return AT(word_t, self, 0x4E4);
}

// @fn 0x0051D7E0 void(ecx)
extern "C" void CAutoPed_SetAction4E8_0051D7E0(CAutoPed* self)
{
    AT(word_t, self, 0x4E8) = 1;
}

// @fn 0x0051D7F0 void(ecx)
extern "C" void CAutoPed_ClearAction4E8_0051D7F0(CAutoPed* self)
{
    AT(word_t, self, 0x4E8) = 0;
}

// @fn 0x0051D800 eax(ecx)
extern "C" word_t CAutoPed_GetAction4E8_0051D800(CAutoPed* self)
{
    return AT(word_t, self, 0x4E8);
}

// @fn 0x0051D810 eax(ecx)
extern "C" word_t CAutoPed_GetAction4F4_0051D810(CAutoPed* self)
{
    return AT(word_t, self, 0x4F4);
}

// @fn 0x0051D830 void(ecx)
extern "C" void CAutoPed_ClearAction4C8_0051D830(CAutoPed* self)
{
    AT(word_t, self, 0x4C8) = 0;
}

// @fn 0x0051D840 eax(ecx)
extern "C" word_t CAutoPed_GetAction4C8_0051D840(CAutoPed* self)
{
    return AT(word_t, self, 0x4C8);
}

// @fn 0x0051D8D0 eax(s0)
extern "C" word_t CAutoPed_SetLod_0051D8D0(word_t a1)
{
    Sub_004F8C40(a1);
    return 1;
}

// @fn 0x0051E7C0 void(ecx)
extern "C" void CAutoPed_ClearAiRunFlags_0051E7C0(CAutoPed* self)
{
    self->autoPedFlags = (uint32_t)((((word_t)self->autoPedFlags) & -2));
    CAutoPed_ClearMoveRequest_0051D500(self);
}

// @fn 0x005206A0 void(ecx)
extern "C" void CHunter_ClearLeader_005206A0(CHunter* self)
{
    self->leader = nullptr;
}

// @fn 0x005212D0 eax(ecx)
extern "C" word_t CHunter_IsInactive_005212D0(CHunter* self)
{
    return (((word_t)self->flags) & 0x800) == 0x800;
}

// @fn 0x00522B40 void(ecx,s0)
extern "C" void CLeader_AddFollower_00522B40(CLeader* self, uint8_t* a1)
{
    AT(word_t, a1, 0x1018) = PtrList_t_PushFront_00556F10(((uint8_t*)self + 0x104C), a1);
}

// @fn 0x00536390 void(ecx,s0)
extern "C" void EnvironmentalExecution_Spawn_00536390(EnvironmentalExecution* self, word_t a1)
{
    CEntity_PlaceInWorld_004E8350(self, a1);
    uint8_t* v3 = AT(uint8_t*, ((uint8_t*)self->clump), 0x0);
    AT(float, self, 0x1CC) = AT(float, v3, 0x70);
    AT(float, self, 0x1D0) = AT(float, (v3 + 0x70), 0x4);
    AT(float, self, 0x1D4) = AT(float, (v3 + 0x70), 0x8);
    AT(float, self, 0x1D8) = AT(float, (v3 + 0x70), 0xC);
}

// @fn 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self)
{
    self->running = 0;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    return self;
}

// @fn 0x00569AA0 eax()
extern "C" word_t cGEN_Timer_t_GetTime_00569AA0()
{
    return AT(word_t, g_GameTimeMs_006ECE6C, 0);
}

// @fn 0x00569B70 eax(s0)
extern "C" word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t a1)
{
    word_t v1 = cGEN_Timer_t_PresetToMs_00569AE0(a1);
    return v1 + AT(word_t, g_GameTimeMs_006ECE6C, 0);
}

// @fn 0x00569BF0 eax(ecx)
extern "C" void* AISystem_t_Ctor_00569BF0(AISystem_t* self)
{
    self->initialised = 0;
    return self;
}

// @fn 0x00569C00 void(ecx)
extern "C" void AISystem_t_Initialise_00569C00(AISystem_t* self)
{
    NullStub_004E1150();
    modGEN_Memory_Initialise_0056A1E0(g_GenMemory_0075F724);
    modAI_Memory_Init_00432E60(g_AiMemory_006E4AF4);
    cAI_IdentifierManager_t_Initialise_007B1B60(g_AiIdentifierManager_006E5968);
    cAI_LeaderMemoryManager_t_Initialise_007B5510(g_AiLeaderMemoryManager_006E6D80);
    cAI_Manager_t_Initialise_007B5170(g_AiManager_006E5F78);
    cAI_CommsManager_t_Initialise_0042C060(g_AiCommsManager_006E5950);
    cAI_SoundManager_t_Initialise_007AFC80(g_AiSoundManager_006E4B28);
    cAI_UniqueIdManager_t_Initialise_004233D0(g_AiUniqueIdManager_006E7250);
    cAI_BanterManager_t_Initialise_0042DFE0(g_AiBanterManager_006E5DC0);
    AT(word_t, g_AiFrameCounter_0075F71C, 0) = 0;
    self->initialised = 1;
    AT(word_t, g_EntityLightsSetUp_0075754C, 0) = 0;
}

// @fn 0x00588C90 void(ecx,s0:b)
extern "C" void SetFlag8_00588C90(void* self, uint8_t a1)
{
    AT(uint8_t, self, 0x8) = (uint8_t)((uint8_t)a1);
}

// @fn 0x00632A00 eax()
extern "C" word_t StaticInit_6E4AF0_00632A00()
{
    modAI_Debug_modAI_Debug_007AAE70(g_006E4AF0);
    word_t v2 = (word_t)atexit(StaticDtorAiDebug_00635830);
    return v2;
}

// @fn 0x00632A40 eax()
extern "C" word_t StaticInit_6E4AF4_00632A40()
{
    modAI_Memory_modAI_Memory_004023C0(g_AiMemory_006E4AF4);
    word_t v2 = (word_t)atexit(StaticDtorAiMemory_00635850);
    return v2;
}

// @fn 0x00632AA0 eax()
extern "C" word_t StaticInit_6E5968_00632AA0()
{
    cAI_IdentifierManager_t_Construct_007B188C(g_AiIdentifierManager_006E5968);
    word_t v2 = (word_t)atexit(StaticDtorAiIdentifierManager_00635880);
    return v2;
}

// @fn 0x00632AE0 eax()
extern "C" word_t StaticInit_6E5F78_00632AE0()
{
    cAI_Manager_t_Construct_00434110(g_AiManager_006E5F78);
    word_t v2 = (word_t)atexit(StaticDtorAiManager_006358A0);
    return v2;
}

// @fn 0x00632B00 eax()
extern "C" word_t StaticInit_6E6D80_00632B00()
{
    cAI_LeaderMemoryManager_t_Construct_00434500(g_AiLeaderMemoryManager_006E6D80);
    word_t v2 = (word_t)atexit(StaticDtorAiLeaderMemoryManager_006358B0);
    return v2;
}

// @fn 0x006348B0 eax()
extern "C" word_t Sub_006348B0()
{
    word_t v1 = (word_t)atexit(Sub_00636AE0);
    return v1;
}

// @fn 0x006348C0 eax()
extern "C" word_t StaticInitAiControllerIdle_006348C0()
{
    cAI_ControllerIdle_Constructor_0044C5C0(g_0076CF30);
    word_t v2 = (word_t)atexit(StaticDtorAiControllerIdle_00636AF0);
    return v2;
}

// @fn 0x00635740 void()
extern "C" void StaticDtorGraphScratchColResultB_00635740() {}

// @fn 0x00635750 void()
extern "C" void StaticDtorGraphScratchColResultC_00635750() {}

// @fn 0x00635760 void()
extern "C" void StaticDtorGraphScratchColTriangle_00635760() {}

// @fn 0x00635770 void()
extern "C" void StaticDtorGraphScratchColLine_00635770() {}

// @fn 0x00635780 void()
extern "C" void Sub_00635780() {}

// @fn 0x006357A0 void()
extern "C" void StaticDtorGraphScratchColResultA_006357A0() {}

// @fn 0x006357B0 void()
extern "C" void Sub_006357B0() {}

// @fn 0x006357C0 void()
extern "C" void StaticDtorGraph_006357C0() {}

// @fn 0x006357D0 void()
extern "C" void StaticDtorGraphNodeLightList_006357D0()
{
    PtrList_t_Clear_00605A80(g_DarkNodes_006DE160);
}

// @fn 0x006357E0 void()
extern "C" void StaticDtorGraphDynamicLightNodeList_006357E0()
{
    PtrList_t_Clear_00605A80(g_DynamicLightNodes_006DE150);
}

// @fn 0x00635860 void()
extern "C" void StaticDtorAiSoundManager_00635860() {}

// @fn 0x00635870 void()
extern "C" void StaticDtorAiCommsManager_00635870() {}

// @fn 0x00635890 void()
extern "C" void StaticDtorAiBanterManager_00635890() {}

// @fn 0x006358C0 void()
extern "C" void StaticDtorAiUniqueIdManager_006358C0() {}

// @fn 0x006358D0 void()
extern "C" void StaticDtorUnusedSearchNodeList_006358D0()
{
    PtrList_t_Clear_00605A80(g_UnusedSearchNodes_006E7ABC);
}
