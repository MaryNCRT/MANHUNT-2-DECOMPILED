// Small straight-line functions of the player code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/PendingExecution_t.h"

extern "C" {
word_t StreamedAnimationManager_RequestAnimation_005864A0(void*, void*, word_t);
word_t SetPaused_005C3BD0(word_t);
void CPed_SetPedFlag_004F95C0(void*, word_t, word_t);
word_t CPed_UpdateBodyTurnBig_0050E4B0(void*);
void CPed_UpdateBodyDamage_00511A30(void*);
void CPed_UpdateBodyKick_0050CC80(void*);
word_t CPlayer_SetTargetPitch_0059D690(void*, float);
void CPed_UpdateBodyFallLaunch_00511D80(void*);
void CPlayer_ClearLockTarget_005A7150(void*);
void CPed_UpdateBodyFallDamage_0050F1E0(void*);
word_t ExecutionData_t_ParseFailState_005B5930(word_t);
void QteGame_t_Ctor_00597550(void*);
void StaticDtorQteGame_00636C00();
void Sub_00636C10();
void Sub_00636C20();
void PlayerConfig_t_PlayerConfig_t_005706E0(void*);
void StaticDtorPlayerConfig_00636C50();
void Sub_00636C30();
extern uint8_t g_0063BD50[];
extern uint8_t g_0063DD60[];
extern uint8_t g_ActionHoldTime_006D02B0[];
extern uint8_t g_006D055C[];
extern uint8_t g_QteLength_006D0C54[];
extern uint8_t g_ClockPrevTimeMs_006ECE58[];
extern uint8_t g_QteGame_0076DFD0[];
extern uint8_t g_SavedPlayTime_0076E458[];
extern uint8_t g_PlayerConfig_0076E608[];
extern uint8_t g_StreamedAnimationManager_00789470[];
}
// @abi 0x005864A0 eax(ecx,s0,s1)
// @abi 0x005C3BD0 eax(s0)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x0050E4B0 eax(ecx)
// @abi 0x00511A30 eax(ecx)
// @abi 0x0050CC80 eax(ecx)
// @abi 0x0059D690 eax(ecx,s0)
// @abi 0x00511D80 eax(ecx)
// @abi 0x005A7150 void(ecx)
// @abi 0x0050F1E0 void(ecx)
// @abi 0x005B5930 eax(s0)
// @abi 0x00597550 eax(ecx)
// @abi 0x00636C00 void()
// @abi 0x00636C10 void()
// @abi 0x00636C20 void()
// @abi 0x005706E0 eax(ecx)
// @abi 0x00636C50 void()
// @abi 0x00636C30 void()

// @fn 0x00596AE0 eax(ecx)
extern "C" void* Bouquet_t_Ctor_00596AE0(Bouquet_t* self)
{
    *(uint8_t*)&self->ready = (uint8_t)0;
    AT(word_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    return self;
}

// @fn 0x00598050 void(ecx,s0)
extern "C" void Sub_00598050(CPlayer* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self->typeData), 0x1538) = a1;
}

// @fn 0x00598100 void(ecx,s0:b)
extern "C" void Sub_00598100(CPlayer* self, uint8_t a1)
{
    AT(uint8_t, self, 0x1100) = (uint8_t)((uint8_t)a1);
}

// @fn 0x00598190 eax(ecx)
extern "C" word_t CPlayer_GetExecuting_00598190(CPlayer* self)
{
    return (word_t)self->executing;
}

// @fn 0x005981A0 eax(ecx)
extern "C" word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self)
{
    return (uint8_t)self->executionPending;
}

// @fn 0x005981F0 void(ecx)
extern "C" void CPlayer_UpdatePlayTime_005981F0(CPlayer* self)
{
    word_t v1 = AT(word_t, g_ClockPrevTimeMs_006ECE58, 0);
    AT(word_t, g_SavedPlayTime_0076E458, 0) = (AT(word_t, g_SavedPlayTime_0076E458, 0) + (v1 - AT(word_t, self, 0x10F8)));
    AT(word_t, self, 0x10F8) = v1;
}

// @fn 0x005983B0 void(ecx)
extern "C" void CPlayer_FinishPitchMove_005983B0(CPlayer* self)
{
    float v1 = self->targetPitch;
    self->playerFlags = (uint32_t)((((word_t)self->playerFlags) & 0xF7FFFFBF));
    self->pitch = v1;
}

// @fn 0x005985C0 void(ecx)
extern "C" void CPlayer_ResetHoldTimers_005985C0(CPlayer* self)
{
    float v1 = AT(float, g_ActionHoldTime_006D02B0, 0);
    AT(float, self, 0x123C) = 0.0f;
    AT(float, self, 0x1240) = (float)(v1 * 0.25f);
    AT(float, self, 0x1244) = ((float)(v1 * 0.25f) * 3.0f);
}

// @fn 0x005990F0 void(ecx)
extern "C" void Sub_005990F0(CPlayer* self)
{
    self->getupCountActive = 1;
}

// @fn 0x00599100 void(ecx)
extern "C" void Sub_00599100(CPlayer* self)
{
    *(uint8_t*)&self->getupCountActive = (uint8_t)0;
    self->getupPressCount = 0;
}

// @fn 0x00599A60 eax(ecx)
extern "C" word_t CPlayer_PrepareEnvironmentExecution_00599A60(CPlayer* self)
{
    uint8_t* v1 = ((uint8_t*)self->executionTarget);
    word_t v2 = AT(word_t, self, 0x1184);
    self->pendingTarget = (void*)v1;
    self->pendingExecutionType = 1;
    self->environmentObject = (void*)(AT(word_t, v1, 0x1040));
    AT(uint8_t, self, 0x12E5) = (uint8_t)(v2 != 0);
    word_t v7 = StreamedAnimationManager_RequestAnimation_005864A0(AT(uint8_t*, g_StreamedAnimationManager_00789470, 0), (AT(uint8_t*, AT(uint8_t*, v1, 0x1040), 0x1BC) + 0x2E), 0);
    self->executionHeading = self->heading;
    self->executionAnimHandle = v7;
    self->startExecution = 1;
    return SetPaused_005C3BD0(1);
}

// @fn 0x00599E90 void(s0,s1:b)
extern "C" void CPlayer_SetWeaponSlotEnabled_00599E90(word_t a1, uint8_t a2)
{
    AT(uint8_t, (g_006D055C + (a1 * 8)), 0x0) = (uint8_t)((uint8_t)a2);
}

// @fn 0x00599EA0 al(s0)
extern "C" uint8_t CPlayer_IsWeaponSlotEnabled_00599EA0(word_t a1)
{
    return AT(uint8_t, (g_006D055C + (a1 * 8)), 0x0);
}

// @fn 0x00599F80 void(ecx,s0:b)
extern "C" void CPlayer_SetExecutionsAllowed_00599F80(CPlayer* self, uint8_t a1)
{
    *(uint8_t*)&self->executionsAllowed = (uint8_t)((uint8_t)a1);
}

// @fn 0x00599F90 st0(ecx)
extern "C" float CPlayer_GetExecutionHoldTime_00599F90(CPlayer* self)
{
    return self->executionHoldTime;
}

// @fn 0x0059A0C0 st0()
extern "C" float CPlayer_GetQteParam_0059A0C0()
{
    return AT(float, g_QteLength_006D0C54, 0);
}

// @fn 0x0059A150 void(s0)
extern "C" void CPlayer_SetQteParam_0059A150(float a1)
{
    AT(float, g_QteLength_006D0C54, 0) = a1;
}

// @fn 0x0059A500 eax(ecx)
extern "C" void* PendingExecution_t_Clear_0059A500(PendingExecution_t* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(word_t, self, 0x10) = 0;
    AT(float, self, 0x4) = 0.0f;
    AT(word_t, self, 0x14) = 0;
    AT(float, self, 0x0) = 0.0f;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(uint8_t, self, 0x20) = (uint8_t)0;
    AT(uint8_t, self, 0x21) = (uint8_t)0;
    return self;
}

// @fn 0x005A9180 void(ecx)
extern "C" void Sub_005A9180(CPlayer* self)
{
    CPed_SetPedFlag_004F95C0(self, 1, 0);
    self->playerFlags = (uint32_t)((((word_t)self->playerFlags) & 0xFF7FFFFF));
}

// @fn 0x005A91A0 void(ecx)
extern "C" void Sub_005A91A0(CPlayer* self)
{
    CPed_SetPedFlag_004F95C0(self, 2, 0);
    self->flags308 = (uint32_t)((((word_t)self->flags308) & -17));
    self->playerFlags = (uint32_t)((((word_t)self->playerFlags) & 0xFDFFFFFF));
}

// @fn 0x005B3AA0 eax(ecx)
extern "C" word_t Sub_005B3AA0(CPlayer* self)
{
    word_t v1 = CPed_UpdateBodyTurnBig_0050E4B0(self);
    float v2 = AT(float, g_0063BD50, 0);
    self->playerFlags = (uint32_t)((((word_t)self->playerFlags) & 0xFFFEFFFF));
    AT(float, self, 0x1214) = v2;
    return v1;
}

// @fn 0x005B3BC0 void(ecx)
extern "C" void Sub_005B3BC0(CPlayer* self)
{
    CPed_UpdateBodyDamage_00511A30(self);
    self->staminaDelay = AT(float, ((uint8_t*)self->typeData), 0x1560);
}

// @fn 0x005B3CD0 eax(ecx)
extern "C" word_t Sub_005B3CD0(CPlayer* self)
{
    CPed_UpdateBodyKick_0050CC80(self);
    float v2 = AT(float, g_0063DD60, 0);
    return CPlayer_SetTargetPitch_0059D690(self, v2);
}

// @fn 0x005B3E20 void(ecx)
extern "C" void Sub_005B3E20(CPlayer* self)
{
    CPed_UpdateBodyFallLaunch_00511D80(self);
    CPlayer_ClearLockTarget_005A7150(self);
}

// @fn 0x005B3E90 void(ecx)
extern "C" void Sub_005B3E90(CPlayer* self)
{
    CPed_UpdateBodyFallDamage_0050F1E0(self);
    CPlayer_ClearLockTarget_005A7150(self);
}

// @fn 0x005B5860 void(ecx,s0,s1,s2,s3,s4,s5:b)
extern "C" void ExecutionData_t_AddPrompt_005B5860(ExecutionData_t* self, word_t a1, word_t a2, word_t a3, float a4, float a5, uint8_t a6)
{
    word_t v1 = AT(word_t, ((uint8_t*)self + ((a2 + (a1 * 4)) * 4)), 0x10204);
    AT(float, (uint8_t*)((((v1 + (((a2 + (a1 * 4)) + ((a2 + (a1 * 4)) * 2)) * 4)) << 4) + (word_t)self) + 4), 0x0) = a4;
    AT(word_t, (uint8_t*)((((v1 + (((a2 + (a1 * 4)) + ((a2 + (a1 * 4)) * 2)) * 4)) << 4) + (word_t)self) + 4), 0x8) = a3;
    AT(float, (uint8_t*)((((v1 + (((a2 + (a1 * 4)) + ((a2 + (a1 * 4)) * 2)) * 4)) << 4) + (word_t)self) + 4), 0x4) = a5;
    AT(uint8_t, (uint8_t*)((((v1 + (((a2 + (a1 * 4)) + ((a2 + (a1 * 4)) * 2)) * 4)) << 4) + (word_t)self) + 4), 0xC) = (uint8_t)((uint8_t)a6);
    uint8_t* v2 = AT(uint8_t*, ((uint8_t*)self + ((a2 + (a1 * 4)) * 4)), 0x10204);
    AT(uint8_t*, ((uint8_t*)self + ((a2 + (a1 * 4)) * 4)), 0xB0084) = v2;
    AT(uint8_t*, ((uint8_t*)self + ((a2 + (a1 * 4)) * 4)), 0x10204) = (v2 + 0x1);
}

// @fn 0x005B5B60 eax(ecx,s0,s1,s2)
extern "C" word_t ExecutionData_t_GetPrompt_005B5B60(ExecutionData_t* self, word_t a1, word_t a2, word_t a3)
{
    return (((a3 + (((a2 + (a1 * 4)) + ((a2 + (a1 * 4)) * 2)) * 4)) << 4) + (word_t)self) + 4;
}

// @fn 0x005B5B80 eax(ecx,s0,s1,s2)
extern "C" word_t ExecutionData_t_GetBloodEvent_005B5B80(ExecutionData_t* self, word_t a1, word_t a2, word_t a3)
{
    return (((((a2 + (a1 * 4)) * 25) + a3) << 5) + (word_t)self) + 0x24F44;
}

// @fn 0x005B5BA0 eax(ecx,s0,s1,s2)
extern "C" word_t ExecutionData_t_GetSplatEvent_005B5BA0(ExecutionData_t* self, word_t a1, word_t a2, word_t a3)
{
    return (((((a2 + (a1 * 4)) * 25) + a3) << 5) + (word_t)self) + 0x687A4;
}

// @fn 0x005B5D20 void(ecx,s0,s1,s2)
extern "C" void ExecutionData_t_SetFailState_005B5D20(ExecutionData_t* self, word_t a1, word_t a2, word_t a3)
{
    word_t v1 = ExecutionData_t_ParseFailState_005B5930(a3);
    AT(word_t, ((uint8_t*)self + ((AT(word_t, ((uint8_t*)self + ((a2 + (a1 * 4)) * 4)), 0xB0084) + (((a2 + (a1 * 4)) + ((a2 + (a1 * 4)) * 2)) * 4)) * 4)), 0xAC004) = v1;
}

// @fn 0x00634A50 eax()
extern "C" word_t StaticInitQteGame_00634A50()
{
    QteGame_t_Ctor_00597550(g_QteGame_0076DFD0);
    word_t v2 = (word_t)atexit(StaticDtorQteGame_00636C00);
    return v2;
}

// @fn 0x00634A70 eax()
extern "C" word_t Sub_00634A70()
{
    word_t v1 = (word_t)atexit(Sub_00636C10);
    return v1;
}

// @fn 0x00634A80 eax()
extern "C" word_t Sub_00634A80()
{
    word_t v1 = (word_t)atexit(Sub_00636C20);
    return v1;
}

// @fn 0x00634A90 eax()
extern "C" word_t StaticInitPlayerConfig_00634A90()
{
    PlayerConfig_t_PlayerConfig_t_005706E0(g_PlayerConfig_0076E608);
    word_t v2 = (word_t)atexit(StaticDtorPlayerConfig_00636C50);
    return v2;
}

// @fn 0x00634AB0 eax()
extern "C" word_t Sub_00634AB0()
{
    word_t v1 = (word_t)atexit(Sub_00636C30);
    return v1;
}

// @fn 0x00636BA0 void()
extern "C" void Sub_00636BA0() {}

// @fn 0x00636BB0 void()
extern "C" void Sub_00636BB0() {}

// @fn 0x00636BC0 void()
extern "C" void Sub_00636BC0() {}
