// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/neo_PathSearch_ConfigDarkNodeSearch.h"

extern "C" {
uint8_t* CreateInstruction_00428030(word_t);
void AITaskParams_t_Init_0045C990(void*, word_t);
void AITaskParams_t_CopyCommon_007AEF30(void*, void*);
word_t AITaskParams_t_GetTarget_00427400(void*);
void AITaskParams_t_SetTarget_004273A0(void*, word_t);
word_t AITaskParams_t_GetMoveSpeedKind_004277C0(void*);
void AITaskParams_t_SetMoveSpeedKind_00427720(void*, word_t);
void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(void*, word_t, word_t, void*);
word_t AITaskParams_t_GetDuration_00427D30(void*);
void AITaskParams_t_SetDuration_00427C80(void*, word_t);
word_t AITaskParams_t_GetReversePath_00427690(void*);
void AITaskParams_t_SetReversePath_004275E0(void*, word_t);
word_t AITaskParams_t_GetNode_00427330(void*);
void AITaskParams_t_SetNode_004272B0(void*, word_t);
word_t AITaskParams_t_GetPosition_00427510(void*);
void AITaskParams_t_SetPosition_00427460(void*, word_t);
void cAI_AnimPlayer_t_ClearCurrent_00436B10(void*);
word_t Random_00401000();
void CAutoPed_StopAct_0051CD20(void*);
uint8_t* AllocTask_004639A0();
void AITask_t_SetTask_0041D2D0(void*, word_t, word_t, word_t, word_t);
void cAI_Goal_t_SetField04_0045EB20(void*, word_t);
void aAI_Controller_PushCommand_0043BBD0(void*, void*);
void Mem_Free_00580EF0(word_t);
word_t aAI_Objective_GetSubpackCombatType_00440FD0(void*);
word_t aAI_Objective_GetSubpackValue20_00440FE0(void*);
extern uint8_t g_0063D190[];
extern uint8_t vt_neo_PathSearch_ConfigDarkNodeSearch_0063D198[];
extern uint8_t g_AiPeds_006E5A70[];
extern uint8_t g_AiFrameCounter_0075F71C[];
}
// @abi 0x00428030 eax(s0)
// @abi 0x0045C990 void(ecx,s0)
// @abi 0x007AEF30 void(ecx,s0)
// @abi 0x00427400 eax(ecx)
// @abi 0x004273A0 void(ecx,s0)
// @abi 0x004277C0 eax(ecx)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x007B7F40 void(ecx,s0,s1,s2)
// @abi 0x00427D30 eax(ecx)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x00427690 eax(ecx)
// @abi 0x004275E0 void(ecx,s0)
// @abi 0x00427330 eax(ecx)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427510 eax(ecx)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00436B10 eax(ecx)
// @abi 0x00401000 eax()
// @abi 0x0051CD20 eax(ecx)
// @abi 0x004639A0 eax()
// @abi 0x0041D2D0 void(ecx,s0,s1,s2,s3)
// @abi 0x0045EB20 void(ecx,s0)
// @abi 0x0043BBD0 void(ecx,s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00440FD0 eax(ecx)
// @abi 0x00440FE0 eax(ecx)

// @fn 0x004358D0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction09_004358D0(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x377);
    AITaskParams_t_Init_0045C990(v1, 11);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 9;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    AITaskParams_t_SetMoveSpeedKind_00427720(v1, AITaskParams_t_GetMoveSpeedKind_004277C0(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435810 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction04_00435810(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x355);
    AITaskParams_t_Init_0045C990(v1, 6);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 4;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435870 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction05_00435870(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x366);
    AITaskParams_t_Init_0045C990(v1, 7);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 5;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x004359B0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction07_004359B0(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x39C);
    AITaskParams_t_Init_0045C990(v1, 9);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 7;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435A10 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction08_00435A10(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x3AD);
    AITaskParams_t_Init_0045C990(v1, 10);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 8;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    AITaskParams_t_SetDuration_00427C80(v1, AITaskParams_t_GetDuration_00427D30(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435B80 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction0D_00435B80(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x3F3);
    AITaskParams_t_Init_0045C990(v1, 13);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 13;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    AITaskParams_t_SetReversePath_004275E0(v1, AITaskParams_t_GetReversePath_00427690(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435BE0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction0E_00435BE0(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x405);
    AITaskParams_t_Init_0045C990(v1, 13);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 14;
    AITaskParams_t_SetTarget_004273A0(v1, AITaskParams_t_GetTarget_00427400(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435CC0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction10_00435CC0(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x42A);
    AITaskParams_t_Init_0045C990(v1, 13);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 16;
    AITaskParams_t_SetNode_004272B0(v1, AITaskParams_t_GetNode_00427330(a1));
    AITaskParams_t_SetPosition_00427460(v1, AITaskParams_t_GetPosition_00427510(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435AD0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction0B_00435AD0(cAI_PerformSequence_t* self, uint8_t* a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x3D0);
    AITaskParams_t_Init_0045C990(v1, 19);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 11;
    AITaskParams_t_SetNode_004272B0(v1, AITaskParams_t_GetNode_00427330(a1));
    AITaskParams_t_SetDuration_00427C80(v1, AITaskParams_t_GetDuration_00427D30(a1));
    AITaskParams_t_SetReversePath_004275E0(v1, AITaskParams_t_GetReversePath_00427690(a1));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00436CC0 void(ecx)
extern "C" void cAI_AnimPlayer_t_Shutdown_00436CC0(cAI_AnimPlayer_t* self)
{
    cAI_AnimPlayer_t_ClearCurrent_00436B10(self);
    self->initialised = 0;
}

// @fn 0x0043BBF0 void(ecx,s0:b)
extern "C" void aAI_Controller_RemoveCommand_0043BBF0(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x470) = 0;
    self->numQueuedCommands = (uint8_t)((self->numQueuedCommands + 255));
}

// @fn 0x0043BCC0 void(ecx,s0)
extern "C" void aAI_Controller_SetSignalSent_0043BCC0(aAI_Controller* self, word_t a1)
{
    self->signalSent = a1;
}

// @fn 0x0043BCD0 eax(ecx)
extern "C" word_t aAI_Controller_IsSignalSent_0043BCD0(aAI_Controller* self)
{
    return (word_t)self->signalSent;
}

// @fn 0x0043BCE0 eax(s0)
extern "C" word_t Random4To7_0043BCE0(word_t a1)
{
    return (Random_00401000() & 3) + 4;
}

// @fn 0x0043C020 void(ecx)
extern "C" void Sub_0043C020(aAI_Controller* self)
{
    CAutoPed_StopAct_0051CD20(AT(uint8_t*, (g_AiPeds_006E5A70 + (AT(word_t, (((uint8_t*)self->ids) + (self->currentSlot * 4)), 0x0) * 4)), 0x0));
}

// @fn 0x0043C410 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetPickupActive_0043C410(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x44) = a2;
}

// @fn 0x0043C430 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_IsPickupActive_0043C430(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x44);
}

// @fn 0x0043C440 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetPickupStage_0043C440(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x48) = a2;
}

// @fn 0x0043C460 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetPickupStage_0043C460(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x48);
}

// @fn 0x0043C470 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetPickupEntity_0043C470(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x4C) = a2;
}

// @fn 0x0043C490 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetPickupEntity_0043C490(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x4C);
}

// @fn 0x0043C5E0 eax(ecx)
extern "C" void* ConfigDarkNodeSearch_Constructor_0043C5E0(neo_PathSearch_ConfigDarkNodeSearch* self)
{
    self->maxPathNodes = 8;
    self->maxPathLength = 10;
    self->vtable = (void**)vt_neo_PathSearch_ConfigDarkNodeSearch_0063D198;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(word_t, self, 0x20) = 0;
    AT(float, self, 0x1C) = AT(float, g_0063D190, 0);
    return self;
}

// @fn 0x0043CA30 void(ecx,s0,s1,s2)
extern "C" void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t a1, word_t a2, word_t a3)
{
    uint8_t* v1 = AllocTask_004639A0();
    AITask_t_SetTask_0041D2D0(v1, AT(word_t, ((uint8_t*)self->pack), 0x10), 0, a1, a2);
    cAI_Goal_t_SetField04_0045EB20(v1, a3);
    aAI_Controller_PushCommand_0043BBD0(self, v1);
}

// @fn 0x0043DDB0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetCombatState_0043DDB0(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x4F0) = a2;
}

// @fn 0x0043DDD0 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x4F0);
}

// @fn 0x0043DDF0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetRangeZone_0043DDF0(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x4F4) = a2;
}

// @fn 0x0043DE10 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetRangeZone_0043DE10(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x4F4);
}

// @fn 0x0043DE30 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSpeechFrame_0043DE30(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x4FC) = a2;
}

// @fn 0x0043DE70 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSpeechTaskId_0043DE70(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x500) = a2;
}

// @fn 0x0043DE90 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetSpeechTaskId_0043DE90(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x500);
}

// @fn 0x0043DFB0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSlotValue1C_0043DFB0(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x50C) = a2;
}

// @fn 0x0043DFD0 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetSlotValue1C_0043DFD0(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x50C);
}

// @fn 0x0043E0D0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSlotFlag28_0043E0D0(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x518) = a2;
}

// @fn 0x0043E110 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_ClearTravelTimer_0043E110(aAI_ControllerCombat* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x524) = 0;
    return (uint8_t)a1 * 92;
}

// @fn 0x0043E1A0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSlotFlag38_0043E1A0(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x528) = a2;
}

// @fn 0x0043E1C0 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetSlotFlag38_0043E1C0(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x528);
}

// @fn 0x0043E220 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_ClearTimer3C_0043E220(aAI_ControllerCombat* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x52C) = 0;
    return (uint8_t)a1 * 92;
}

// @fn 0x0043E2B0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSlotFlag40_0043E2B0(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x530) = a2;
}

// @fn 0x0043E2D0 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetSlotFlag40_0043E2D0(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x530);
}

// @fn 0x0043E2F0 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_MarkAttackFrame_0043E2F0(aAI_ControllerCombat* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x534) = AT(word_t, g_AiFrameCounter_0075F71C, 0);
}

// @fn 0x0043E310 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetAttackFrame_0043E310(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x534);
}

// @fn 0x0043E330 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetAttackLatched_0043E330(aAI_ControllerCombat* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x538) = a2;
}

// @fn 0x0043E350 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_IsAttackLatched_0043E350(aAI_ControllerCombat* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 92)), 0x538);
}

// @fn 0x0043EB50 eax(ecx)
extern "C" word_t aAI_ControllerCombat_GetTargetId_0043EB50(aAI_ControllerCombat* self)
{
    return (word_t)self->targetId;
}

// @fn 0x00440D40 void(ecx)
extern "C" void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self)
{
    Mem_Free_00580EF0(((word_t)self->ids));
    self->capacity = (uint8_t)((uint8_t)0);
    self->allocated = 0;
}

// @fn 0x0043FCC0 eax(ecx)
extern "C" word_t aAI_Coordinator_GetSubpackCombatType_0043FCC0(aAI_Coordinator* self)
{
    uint8_t* v1 = ((uint8_t*)self->objective);
    return aAI_Objective_GetSubpackCombatType_00440FD0(v1);
}

// @fn 0x0041BE56 eax(ecx)
extern "C" word_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self)
{
    uint8_t* v1 = ((uint8_t*)self->objective);
    return aAI_Objective_GetSubpackValue20_00440FE0(v1);
}

// @fn 0x0043FE10 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x10) = a2;
}

// @fn 0x0043FE30 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x10);
}

// @fn 0x0043FE40 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x14) = a2;
}

// @fn 0x0043FE60 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x14);
}

// @fn 0x0043FE70 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x18) = a2;
}

// @fn 0x0043FE90 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ClearSlotController_0043FE90(aAI_Coordinator* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x18) = 0;
}

// @fn 0x0043FEB0 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x18);
}

// @fn 0x0043FEC0 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotValue0C_0043FEC0(aAI_Coordinator* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x1C) = a2;
}

// @fn 0x0043FEE0 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotValue0C_0043FEE0(aAI_Coordinator* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x1C);
}

// @fn 0x0043FEF0 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotValue10_0043FEF0(aAI_Coordinator* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + 1) << 5)), 0x0) = a2;
}

// @fn 0x0043FF10 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotValue10_0043FF10(aAI_Coordinator* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + 1) << 5)), 0x0);
}

// @fn 0x0043FF70 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ClearSlotTaskWait_0043FF70(aAI_Coordinator* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x24) = 0;
}

// @fn 0x00440030 void(ecx,s0:b)
extern "C" void aAI_Coordinator_SetSlotSignal_00440030(aAI_Coordinator* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 5)), 0x2C) = 1;
}
