// Small straight-line functions of the script code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/ScriptEventQueue_t.h"
#include "mh2/classes/ScriptProgram_t.h"
#include "mh2/classes/ScriptTarget_t.h"
#include "mh2/classes/ScriptVM_t.h"

extern "C" {
uint8_t* GetHeap_00580E30();
word_t Heap_t_Alloc_00580C30(void*, word_t);
void StartCameraLookAt_005D0FB0(word_t, float);
void NullStub_004E1150();
void CAmmoWeapon_SetTotalAmmo_006037C0(void*, word_t);
void StartCameraTurn_005D05A0(word_t, float);
void CTextOverlay_SetPriority_0058A0E0(void*, word_t);
void ShuffleCounter_t_SetRange_005B35E0(void*, word_t, word_t);
void String_t_String_t_005FDA60(void*);
word_t CPtrArray_t_AddHead_005DF6E0(void*, word_t);
void CScriptVM_ResetStack_005E0700(void*);
void CScriptVM_ResetRegisters_005E06C0(void*);
void Timer_t_Timer_t_005FE3B0(void*);
void ScriptVM_t_Init_005E0F80(void*, word_t, word_t, word_t, word_t, word_t, word_t);
word_t ScriptVM_t_Run_005E1450(void*, word_t);
void Sub_00637080();
void Sub_00637090();
void StaticDtorScriptList_006370A0();
void FixedPool_t_InitWithHeapFallback_005811F0(void*, word_t, word_t);
void StaticDtorScriptManagerPool_006370B0();
void StaticDtorScriptManagerList_006370C0();
void StaticDtorPendingScriptManagerList_006370D0();
void Sub_00637140();
void Sub_006370E0();
void Sub_006370F0();
void Sub_00637100();
void Sub_00637110();
extern uint8_t g_SubtitleOverlay_006C07B8[];
extern uint8_t g_006C6B50[];
extern uint8_t g_ExecutionCounter_0077B4A4[];
extern uint8_t g_0078F6FC[];
extern uint8_t g_ScriptManagerPool_0078FB10[];
extern uint8_t g_ScriptManagers_0078FB3C[];
}
// @abi 0x00580E30 eax()
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x005D0FB0 void(s0,s1)
// @abi 0x004E1150 void()
// @abi 0x006037C0 void(ecx,s0)
// @abi 0x005D05A0 void(s0,s1)
// @abi 0x0058A0E0 void(ecx,s0)
// @abi 0x005B35E0 eax(ecx,s0,s1)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005DF6E0 eax(ecx,s0)
// @abi 0x005E0700 void(ecx)
// @abi 0x005E06C0 eax(ecx)
// @abi 0x005FE3B0 eax(ecx)
// @abi 0x005E0F80 void(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x005E1450 eax(ecx,s0)
// @abi 0x00637080 void()
// @abi 0x00637090 void()
// @abi 0x006370A0 eax()
// @abi 0x005811F0 eax(ecx,s0,s1)
// @abi 0x006370B0 void()
// @abi 0x006370C0 eax()
// @abi 0x006370D0 eax()
// @abi 0x00637140 void()
// @abi 0x006370E0 void()
// @abi 0x006370F0 void()
// @abi 0x00637100 void()
// @abi 0x00637110 void()

// @fn 0x005D22D0 eax(ecx)
extern "C" word_t ScriptTarget_t_IsGameScript_005D22D0(ScriptTarget_t* self)
{
    return ((word_t)self->kind) == 3;
}

// @fn 0x005D2370 eax(ecx)
extern "C" void* ScriptProgram_t_Construct_005D2370(ScriptProgram_t* self)
{
    self->data = nullptr;
    self->code = nullptr;
    self->name = nullptr;
    self->symbols = nullptr;
    self->numSymbols = (uint16_t)((uint16_t)0);
    self->nameLength = (uint16_t)((uint16_t)0);
    self->entityChunkSize = (uint16_t)((uint16_t)0);
    self->codeSize = (uint16_t)((uint16_t)0);
    self->dataSize = (uint16_t)((uint16_t)0);
    return self;
}

// @fn 0x005D23C0 eax(s0,s1)
extern "C" word_t ScriptProgram_t_Allocate_005D23C0(word_t a1, word_t a2)
{
    uint8_t* v1 = GetHeap_00580E30();
    return Heap_t_Alloc_00580C30(v1, (a1 + a2));
}

// @fn 0x005D2800 void(ecx,s0,s1,s2,s3)
extern "C" void Sub_005D2800(void* self, float a1, float a2, float a3, float a4)
{
    AT(float, self, 0x1C4) = a1;
    AT(float, self, 0x1C8) = a2;
    AT(float, self, 0x1CC) = a3;
    AT(float, self, 0x1D0) = a4;
}

// @fn 0x005D2830 void(s0,s1)
extern "C" void CameraLookAtTimed_005D2830(word_t a1, word_t a2)
{
    StartCameraLookAt_005D0FB0(a1, (float)((float)(int32_t)a2 / 1000.0f));
}

// @fn 0x005D2860 void(s0,s1)
extern "C" void Sub_005D2860(word_t a1, word_t a2)
{
    NullStub_004E1150();
}

// @fn 0x005D2B30 void(ecx,s0)
extern "C" void Sub_005D2B30(void* self, word_t a1)
{
    CAmmoWeapon_SetTotalAmmo_006037C0(self, ((AT(word_t, self, 0x64) + AT(word_t, self, 0x5C)) + a1));
}

// @fn 0x005D4CC0 void(s0,s1)
extern "C" void CameraTurnTimed_005D4CC0(word_t a1, word_t a2)
{
    StartCameraTurn_005D05A0(a1, (float)((float)(int32_t)a2 / 1000.0f));
}

// @fn 0x005D6B10 void()
extern "C" void Sub_005D6B10()
{
    AT(word_t, g_006C6B50, 0) = 0;
    CTextOverlay_SetPriority_0058A0E0(g_SubtitleOverlay_006C07B8, 0);
}

// @fn 0x005D6B30 void(ecx,s0)
extern "C" void Sub_005D6B30(void* self, uint8_t* a1)
{
    AT(float, self, 0xDC) = AT(float, a1, 0x0);
    AT(float, self, 0xE0) = AT(float, a1, 0x4);
    AT(float, self, 0xE4) = AT(float, a1, 0x8);
    AT(float, self, 0xE8) = AT(float, a1, 0xC);
}

// @fn 0x005D6B60 void(s0,s1)
extern "C" void Sub_005D6B60(word_t a1, word_t a2)
{
    ShuffleCounter_t_SetRange_005B35E0(g_ExecutionCounter_0077B4A4, a1, a2);
}

// @fn 0x005DA340 void(ecx,s0)
extern "C" void CScriptVM_SetResult_005DA340(CScriptVM* self, word_t a1)
{
    self->result = a1;
}

// @fn 0x005DA470 eax(ecx)
extern "C" void* Sub_005DA470(void* self)
{
    AT(word_t, self, 0x0) = 3;
    String_t_String_t_005FDA60(((uint8_t*)self + 0xC));
    return self;
}

// @fn 0x005DF1F0 void(ecx,s0)
extern "C" void CEScriptManager_SetOnCreate_005DF1F0(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x1C) = a1;
}

// @fn 0x005DF200 void(ecx,s0)
extern "C" void CEScriptManager_SetOnUseByPlayer_005DF200(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x28) = a1;
}

// @fn 0x005DF300 void(ecx,s0)
extern "C" void CEScriptManager_SetOnHunterEnterArea_005DF300(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x40) = a1;
}

// @fn 0x005DF310 void(ecx,s0)
extern "C" void CEScriptManager_SetOnPlayerEnterArea_005DF310(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x44) = a1;
}

// @fn 0x005DF320 void(ecx,s0)
extern "C" void CEScriptManager_SetOnPickupInventoryItem_005DF320(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x48) = a1;
}

// @fn 0x005DF330 void(ecx,s0)
extern "C" void CEScriptManager_SetOnStartBurning_005DF330(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x54) = a1;
}

// @fn 0x005DF340 void(ecx,s0)
extern "C" void CEScriptManager_SetOnStartExploding_005DF340(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x5C) = a1;
}

// @fn 0x005DF350 void(ecx,s0)
extern "C" void CEScriptManager_SetOnStartIgniting_005DF350(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x60) = a1;
}

// @fn 0x005DF360 void(ecx,s0)
extern "C" void CEScriptManager_SetOnBeingShot_005DF360(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x68) = a1;
}

// @fn 0x005DF370 void(ecx,s0)
extern "C" void CEScriptManager_SetOnFriendEnteringBuddyRadius_005DF370(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x74) = a1;
}

// @fn 0x005DF380 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnHunterIdle_005DF380(CEScriptManager* self, word_t a1)
{
    AT(word_t, self, 0x7C) = a1;
    return a1;
}

// @fn 0x005DF4D0 eax()
extern "C" word_t AreGlobalsSaved_005DF4D0()
{
    return AT(word_t, g_0078F6FC, 0);
}

// @fn 0x005DF4E0 void(s0)
extern "C" void SetGlobalsSaved_005DF4E0(word_t a1)
{
    AT(word_t, g_0078F6FC, 0) = a1;
}

// @fn 0x005DF900 eax(s0)
extern "C" word_t RegisterManager_005DF900(word_t a1)
{
    return CPtrArray_t_AddHead_005DF6E0(g_ScriptManagers_0078FB3C, a1);
}

// @fn 0x005E0830 void(ecx)
extern "C" void Sub_005E0830(void* self)
{
    uint8_t* v1 = AT(uint8_t*, self, 0x38);
    AT(word_t, self, 0x6C) = AT(word_t, (v1 + AT(word_t, self, 0x30)), 0x0);
    AT(uint8_t*, self, 0x38) = (v1 + 0x4);
}

// @fn 0x005E0850 void(ecx)
extern "C" void Sub_005E0850(void* self)
{
    uint8_t* v1 = AT(uint8_t*, self, 0x38);
    AT(word_t, self, 0x70) = AT(word_t, (v1 + AT(word_t, self, 0x30)), 0x0);
    AT(uint8_t*, self, 0x38) = (v1 + 0x4);
}

// @fn 0x005E0870 void(ecx)
extern "C" void ScriptVM_t_ReadOperand74_005E0870(ScriptVM_t* self)
{
    uint8_t* v1 = ((uint8_t*)(uintptr_t)self->pc);
    AT(word_t, self, 0x74) = AT(word_t, (v1 + ((word_t)self->code)), 0x0);
    self->pc = (int32_t)(word_t)((v1 + 0x4));
}

// @fn 0x005E0890 void(ecx)
extern "C" void ScriptVM_t_ReadOperand78_005E0890(ScriptVM_t* self)
{
    uint8_t* v1 = ((uint8_t*)(uintptr_t)self->pc);
    AT(word_t, self, 0x78) = AT(word_t, (v1 + ((word_t)self->code)), 0x0);
    self->pc = (int32_t)(word_t)((v1 + 0x4));
}

// @fn 0x005E08D0 void(ecx,s0)
extern "C" void ScriptVM_t_PushParam_005E08D0(ScriptVM_t* self, word_t a1)
{
    self->paramPos = (int32_t)((((word_t)self->paramPos) + -4));
    AT(word_t, (((uint8_t*)(uintptr_t)self->paramPos) + (word_t)self), 0x80) = a1;
}

// @fn 0x005E0910 void(ecx,s0)
extern "C" void ScriptVM_t_PopVec4Param_005E0910(ScriptVM_t* self, uint8_t* a1)
{
    uint8_t* v1 = ((uint8_t*)(uintptr_t)self->paramPos);
    uint8_t* v2 = AT(uint8_t*, (v1 + (word_t)self), 0x80);
    self->paramPos = (int32_t)(word_t)((v1 + 0x4));
    AT(float, a1, 0x0) = AT(float, v2, 0x0);
    AT(float, a1, 0x4) = AT(float, v2, 0x4);
    AT(float, a1, 0x8) = AT(float, v2, 0x8);
    AT(float, a1, 0xC) = AT(float, v2, 0xC);
}

// @fn 0x005E0980 eax(ecx)
extern "C" word_t ScriptVM_t_PopIntParam_005E0980(ScriptVM_t* self)
{
    uint8_t* v1 = ((uint8_t*)(uintptr_t)self->paramPos);
    word_t v2 = AT(word_t, (v1 + (word_t)self), 0x80);
    self->paramPos = (int32_t)(word_t)((v1 + 0x4));
    return v2;
}

// @fn 0x005E0A80 void(ecx)
extern "C" void ScriptVM_t_ResetState_005E0A80(ScriptVM_t* self)
{
    CScriptVM_ResetStack_005E0700(self);
    CScriptVM_ResetRegisters_005E06C0(self);
    AT(word_t, self, 0x74) = -1;
    AT(word_t, self, 0x78) = -1;
    AT(word_t, self, 0x6C) = 13;
    AT(word_t, self, 0x70) = 13;
    self->opcodesThisRun = 0;
    self->opcodesTotal = 0;
    AT(word_t, self, 0x480) = 0;
    self->opcode = 14;
    AT(word_t, self, 0x4A8) = 0;
    AT(word_t, self, 0x4AC) = 0;
}

// @fn 0x005E0AD0 eax(s0)
extern "C" word_t Sub_005E0AD0(word_t a1)
{
    return a1 != 0;
}

// @fn 0x005E0EB0 eax(ecx,s0)
extern "C" word_t ScriptEventQueue_t_GetParam_005E0EB0(ScriptEventQueue_t* self, word_t a1)
{
    word_t v1 = ((word_t)self->head);
    self->iterator = (ScriptEvent_t*)(v1);
    self->paramRead = 1;
    return v1 + ((a1 + (a1 * 4)) * 4);
}

// @fn 0x005E13F0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void* ScriptVM_t_ScriptVM_t_005E13F0(ScriptVM_t* self, word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    self->eventCount = (int16_t)((uint16_t)0);
    self->eventHead = nullptr;
    self->eventIterator = nullptr;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(uint8_t, self, 0x18) = (uint8_t)0;
    Timer_t_Timer_t_005FE3B0(((uint8_t*)self + 0x490));
    ScriptVM_t_Init_005E0F80(self, a1, a2, a3, a4, a5, a6);
    return self;
}

// @fn 0x005E1500 eax(ecx)
extern "C" word_t ScriptVM_t_Resume_005E1500(ScriptVM_t* self)
{
    self->status = 5;
    return ScriptVM_t_Run_005E1450(self, -1) == 6;
}

// @fn 0x00635130 eax()
extern "C" word_t Sub_00635130()
{
    word_t v1 = (word_t)atexit(Sub_00637080);
    return v1;
}

// @fn 0x00635140 eax()
extern "C" word_t Sub_00635140()
{
    word_t v1 = (word_t)atexit(Sub_00637090);
    return v1;
}

// @fn 0x00635150 eax()
extern "C" word_t StaticInitScriptList_00635150()
{
    word_t v1 = (word_t)atexit(StaticDtorScriptList_006370A0);
    return v1;
}

// @fn 0x00635160 eax()
extern "C" word_t StaticInitScriptManagerPool_00635160()
{
    FixedPool_t_InitWithHeapFallback_005811F0(g_ScriptManagerPool_0078FB10, 0x210, 70);
    word_t v2 = (word_t)atexit(StaticDtorScriptManagerPool_006370B0);
    return v2;
}

// @fn 0x00635180 eax()
extern "C" word_t StaticInitScriptManagerList_00635180()
{
    word_t v1 = (word_t)atexit(StaticDtorScriptManagerList_006370C0);
    return v1;
}

// @fn 0x00635190 eax()
extern "C" word_t StaticInitPendingScriptManagerList_00635190()
{
    word_t v1 = (word_t)atexit(StaticDtorPendingScriptManagerList_006370D0);
    return v1;
}

// @fn 0x006351A0 eax()
extern "C" word_t Sub_006351A0()
{
    word_t v1 = (word_t)atexit(Sub_00637140);
    return v1;
}

// @fn 0x006351B0 eax()
extern "C" word_t Sub_006351B0()
{
    word_t v1 = (word_t)atexit(Sub_006370E0);
    return v1;
}

// @fn 0x006351C0 eax()
extern "C" word_t Sub_006351C0()
{
    word_t v1 = (word_t)atexit(Sub_006370F0);
    return v1;
}

// @fn 0x006351D0 eax()
extern "C" word_t Sub_006351D0()
{
    word_t v1 = (word_t)atexit(Sub_00637100);
    return v1;
}

// @fn 0x006351E0 eax()
extern "C" word_t Sub_006351E0()
{
    word_t v1 = (word_t)atexit(Sub_00637110);
    return v1;
}
