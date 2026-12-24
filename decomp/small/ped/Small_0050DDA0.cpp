// Small straight-line functions of the ped code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CPedHead.h"

extern "C" {
void CPed_EndGrapple_00500BD0(void*, word_t, word_t);
void CPed_SetPedState_004F84F0(void*, word_t);
void CPedBodyAnim_t_SetBodyState_0048C950(void*, word_t, word_t);
void CPed_StopTorsoAction_004FE010(void*, word_t);
void UpdateJumpLaunch_00517760(void*);
void CPlayer_ClearLockTarget_005A7150(void*);
void ProcessJumpPhase_00517E80(void* ped, int32_t phase);
void CEntity_Constructor_004E6750(void*, word_t);
word_t RandomIntInRange_0057DBB0(word_t, word_t);
void TargetMarker_t_Ctor_004F79F0(void*);
void Sub_00635E30();
void PtrList_t_Clear_00605A80(void*);
extern uint8_t vt_CPedHead_0065F7D4[];
extern uint8_t g_MarkerFadeTurns_007586A8[];
extern uint8_t g_00758824[];
extern uint8_t g_Hunters_00758834[];
}
// @abi 0x00500BD0 void(ecx,s0,s1)
// @abi 0x004F84F0 void(ecx,s0)
// @abi 0x0048C950 void(ecx,s0,s1)
// @abi 0x004FE010 void(ecx,s0)
// @abi 0x00517760 void(s0)
// @abi 0x005A7150 void(ecx)
// @abi 0x00517E80 void(s0,s1)
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x004F79F0 void(ecx)
// @abi 0x00635E30 void()
// @abi 0x00605A80 void(ecx)

// @fn 0x0050DDA0 void(s0,s1)
extern "C" void OnGrappleBreakEnd_0050DDA0(word_t a1, uint8_t* a2)
{
    CPed_EndGrapple_00500BD0(a2, 0, 0);
    CPed_SetPedState_004F84F0(a2, 3);
}

// @fn 0x00517020 void(s0,s1)
extern "C" void SetDiveUpAnim_00517020(uint8_t* a1, word_t a2)
{
    CPedBodyAnim_t_SetBodyState_0048C950(AT(uint8_t*, a1, 0x2BC), 66, a2);
}

// @fn 0x005171A0 void(s0)
extern "C" void UpdateDive_005171A0(uint8_t* a1)
{
    CPed_StopTorsoAction_004FE010(a1, 1);
}

// @fn 0x005176B0 void(s0,s1)
extern "C" void StartJumpLaunch_005176B0(uint8_t* a1, word_t a2)
{
    CPedBodyAnim_t_SetBodyState_0048C950(a1, 19, a2);
}

// @fn 0x005176D0 void(s0,s1)
extern "C" void StartJumpGlide_005176D0(uint8_t* a1, word_t a2)
{
    CPedBodyAnim_t_SetBodyState_0048C950(a1, 20, a2);
}

// @fn 0x005176F0 void(s0,s1)
extern "C" void StartJumpLand_005176F0(uint8_t* a1, word_t a2)
{
    CPedBodyAnim_t_SetBodyState_0048C950(a1, 21, a2);
}

// @fn 0x005180B0 void(s0)
extern "C" void StartRunJump_005180B0(uint8_t* a1)
{
    UpdateJumpLaunch_00517760(a1);
    CPlayer_ClearLockTarget_005A7150(a1);
    AT(float, a1, 0x1008) = AT(float, AT(uint8_t*, a1, 0x6C), 0x14F0);
    ProcessJumpPhase_00517E80(a1, 0);
}

// @fn 0x00522C40 eax(ecx,s0)
extern "C" void* CPedHead_CPedHead_00522C40(CPedHead* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    uint8_t* v2 = ((uint8_t*)self->typeData);
    self->vtable = (void**)vt_CPedHead_0065F7D4;
    self->ownerPed = nullptr;
    self->altClump = nullptr;
    AT(word_t, self, 0x1C0) = 0;
    self->hidden = 0;
    self->faceAnim = nullptr;
    word_t v3 = AT(word_t, v2, 0x1DC);
    self->skinVariant = (uint32_t)(RandomIntInRange_0057DBB0(0, v3));
    return self;
}

// @fn 0x00633420 eax()
extern "C" word_t StaticInit_7586A8_00633420()
{
    TargetMarker_t_Ctor_004F79F0(g_MarkerFadeTurns_007586A8);
    word_t v2 = (word_t)atexit(Sub_00635E30);
    return v2;
}

// @fn 0x00635E40 void()
extern "C" void Sub_00635E40() {}

// @fn 0x00635E50 void()
extern "C" void Sub_00635E50() {}

// @fn 0x00635E60 void()
extern "C" void Sub_00635E60() {}

// @fn 0x00635E70 void()
extern "C" void Sub_00635E70() {}

// @fn 0x00635E80 void()
extern "C" void Sub_00635E80() {}

// @fn 0x00635EE0 void()
extern "C" void StaticDtorHunterList_00635EE0()
{
    PtrList_t_Clear_00605A80(g_Hunters_00758834);
}

// @fn 0x00635EF0 void()
extern "C" void Sub_00635EF0()
{
    PtrList_t_Clear_00605A80(g_00758824);
}
