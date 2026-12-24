// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AISpeech_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_PerformTask.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"

extern "C" {
word_t cAI_PerformTaskQueue_t_OnTaskFailed_007B8190(void*, word_t);
void cAI_PerformTaskQueue_t_SetEntryDone_007B8060(void*, word_t);
uint8_t* CreateInstruction_00428030(word_t);
void AITaskParams_t_Init_0045C990(void*, word_t);
void AITaskParams_t_CopyCommon_007AEF30(void*, word_t);
void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(void*, word_t, word_t, void*);
void cAI_AnimPlayer_t_ResetState_0044DA30(void*);
void cAI_PerformTaskQueue_t_RemoveAllEntries_007B80C0(void*);
void NullStub_004E1150();
word_t cAI_PerformTaskAction_ExecuteAction_00439B80(void*, void*);
word_t cAI_AnimPlayer_t_Stop_00436910(void*, word_t);
void cAI_PerformTaskAnim_TryStart_007B8B80(void*, word_t);
void AISpeech_t_AbortSpeech_0043A890(void*);
void cAI_PerformTaskAudio_TryStart_004698A0(void*, word_t);
void AISpeech_t_FreeSlotsOfEntity_007B8C30(void*, word_t);
void AISpeech_t_StopVoice_0043A830(void*);
word_t IncrementAICounter_00420450();
void Sub_004271C0(void*, word_t, word_t);
void Sub_004271A0(void*, word_t, word_t);
extern uint8_t g_AiPeds_006E5A70[];
extern uint8_t g_006E7A54[];
extern uint8_t g_006E7A5C[];
}
// @abi 0x007B8190 eax(ecx,s0)
// @abi 0x007B8060 void(ecx,s0)
// @abi 0x00428030 eax(s0)
// @abi 0x0045C990 void(ecx,s0)
// @abi 0x007AEF30 void(ecx,s0)
// @abi 0x007B7F40 void(ecx,s0,s1,s2)
// @abi 0x0044DA30 void(s0)
// @abi 0x007B80C0 void(ecx)
// @abi 0x004E1150 void()
// @abi 0x00439B80 eax(ecx,s0)
// @abi 0x00436910 eax(ecx,s0)
// @abi 0x007B8B80 void(ecx,s0)
// @abi 0x0043A890 void(ecx)
// @abi 0x004698A0 void(ecx,s0)
// @abi 0x007B8C30 void(ecx,s0)
// @abi 0x0043A830 void(ecx)
// @abi 0x00420450 eax()
// @abi 0x004271C0 void(ecx,s0,s1)
// @abi 0x004271A0 void(ecx,s0,s1)

// @fn 0x00434500 eax(ecx)
extern "C" void* cAI_LeaderMemoryManager_t_Construct_00434500(cAI_LeaderMemoryManager_t* self)
{
    AT(word_t, self, 0x4CC) = 0;
    self->initialised = 0;
    return self;
}

// @fn 0x004345F0 void(s0,s1:b)
extern "C" void cAI_LeaderMemoryManager_t_ClearEnemySlot_004345F0(uint8_t* a1, uint8_t a2)
{
    AT(word_t, (a1 + ((uint8_t)a2 * 4)), 0x4) = 0;
}

// @fn 0x00434670 al(s0,s1)
extern "C" uint8_t cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670(uint8_t* a1, word_t a2)
{
    return AT(uint8_t, (a1 + a2), 0x85);
}

// @fn 0x004346D0 void(ecx)
extern "C" void cAI_LeaderMemoryManager_t_ClearLeaders_004346D0(cAI_LeaderMemoryManager_t* self)
{
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    AT(word_t, self, 0x2C) = 0;
    AT(word_t, self, 0x30) = 0;
    AT(word_t, self, 0x34) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    AT(word_t, self, 0x4C) = 0;
    AT(word_t, self, 0x50) = 0;
    AT(word_t, self, 0x54) = 0;
    AT(word_t, self, 0x58) = 0;
    AT(word_t, self, 0x5C) = 0;
    AT(word_t, self, 0x60) = 0;
    AT(word_t, self, 0x64) = 0;
    AT(word_t, self, 0x68) = 0;
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x70) = 0;
    AT(word_t, self, 0x74) = 0;
    AT(word_t, self, 0x78) = 0;
    AT(word_t, self, 0x7C) = 0;
    AT(word_t, self, 0x80) = 0;
    self->numLeaders = (uint8_t)((uint8_t)0);
}

// @fn 0x00434940 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_ClearEntityLeader_00434940(cAI_LeaderMemoryManager_t* self, word_t a1, uint8_t* a2)
{
    AT(uint8_t, (a2 + (word_t)self), 0x85) = 65;
}

// @fn 0x00434D40 void(s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_UnmapEnemy_00434D40(uint8_t* a1, word_t a2)
{
    AT(uint8_t, (a1 + a2), 0x85) = 65;
}

// @fn 0x004351A0 eax(ecx)
extern "C" word_t cAI_UniqueIdManager_t_NewId_004351A0(cAI_UniqueIdManager_t* self)
{
    self->lastId = (int32_t)((((word_t)self->lastId) + 1));
    return (word_t)self->lastId;
}

// @fn 0x004351B0 void(ecx,s0:b)
extern "C" void cAI_UniqueIdManager_t_ClearEntry_004351B0(cAI_UniqueIdManager_t* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)((word_t)self + ((uint8_t)a1 * 8)), 0x4) = 0;
    AT(word_t, (uint8_t*)((word_t)self + ((uint8_t)a1 * 8)), 0x8) = 0;
}

// @fn 0x00435410 void(ecx,s0)
extern "C" void aAI_PerformTask_SetActiveQueue_00435410(aAI_PerformTask* self, word_t a1)
{
    self->activeQueue = (cAI_PerformTaskQueue_t*)(a1);
    self->priority = 0;
}

// @fn 0x00435430 void(ecx)
extern "C" void aAI_PerformTask_ClearActiveQueue_00435430(aAI_PerformTask* self)
{
    self->activeQueue = nullptr;
    self->priority = 9;
}

// @fn 0x004354F0 eax(ecx)
extern "C" word_t aAI_PerformTask_FailTask_004354F0(aAI_PerformTask* self)
{
    word_t v1 = ((word_t)self->entryId);
    uint8_t* v2 = ((uint8_t*)self->activeQueue);
    return cAI_PerformTaskQueue_t_OnTaskFailed_007B8190(v2, v1);
}

// @fn 0x00435500 void(ecx)
extern "C" void aAI_PerformTask_CompleteTask_00435500(aAI_PerformTask* self)
{
    cAI_PerformTaskQueue_t_SetEntryDone_007B8060(((uint8_t*)self->activeQueue), ((word_t)self->entryId));
}

// @fn 0x004356E0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction00_004356E0(cAI_PerformSequence_t* self, word_t a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x30C);
    AITaskParams_t_Init_0045C990(v1, 1);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 0;
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435720 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction01_00435720(cAI_PerformSequence_t* self, word_t a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x31C);
    AITaskParams_t_Init_0045C990(v1, 2);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 1;
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00435B40 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction0C_00435B40(cAI_PerformSequence_t* self, word_t a1)
{
    uint8_t* v1 = CreateInstruction_00428030(0x3E3);
    AITaskParams_t_Init_0045C990(v1, 0);
    AITaskParams_t_CopyCommon_007AEF30(v1, a1);
    AT(word_t, v1, 0x38) = 12;
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(((uint8_t*)self->queue), ((word_t)self->taskId), 0, v1);
}

// @fn 0x00436710 eax()
extern "C" word_t CountAndReturnZero_00436710()
{
    AT(word_t, g_006E7A54, 0) = (AT(word_t, g_006E7A54, 0) + 1);
    return 0;
}

// @fn 0x00436750 void(ecx)
extern "C" void cAI_AnimPlayer_t_Reset_00436750(cAI_AnimPlayer_t* self)
{
    self->owner = nullptr;
    self->previousIdleAnim = 0;
    AT(word_t, self, 0x30) = 0;
}

// @fn 0x00436B10 void(ecx)
extern "C" void cAI_AnimPlayer_t_ClearCurrent_00436B10(cAI_AnimPlayer_t* self)
{
    cAI_AnimPlayer_t_ResetState_0044DA30(((uint8_t*)self + 0x8));
}

// @fn 0x00438770 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_ClearEntry_00438770(cAI_PerformTaskQueue_t* self, uint8_t* a1)
{
    AT(word_t, (uint8_t*)(((word_t)a1 << 4) + (word_t)self), 0x18) = 0;
    AT(word_t, (uint8_t*)(((word_t)a1 << 4) + (word_t)self), 0x1C) = 5;
    AT(word_t, ((uint8_t*)self + ((word_t)(a1 + 0x2) << 4)), 0x0) = 6;
    AT(word_t, (uint8_t*)(((word_t)a1 << 4) + (word_t)self), 0x24) = 0;
}

// @fn 0x00438E20 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_Shutdown_00438E20(cAI_PerformTaskQueue_t* self)
{
    cAI_PerformTaskQueue_t_RemoveAllEntries_007B80C0(self);
    self->initialised = 0;
}

// @fn 0x004390C0 void(ecx)
extern "C" void cAI_PerformManager_t_Reset_004390C0(cAI_PerformManager_t* self)
{
    self->owner = nullptr;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    self->actionTask = nullptr;
    self->animTask = nullptr;
    self->audioTask = nullptr;
    self->currentComms = nullptr;
    self->pendingComms = nullptr;
    self->currentAction = nullptr;
}

// @fn 0x00439240 eax()
extern "C" void* NextTaskCounter_00439240()
{
    uint8_t* v1 = AT(uint8_t*, g_006E7A5C, 0);
    AT(uint8_t*, g_006E7A5C, 0) = (v1 + 0x1);
    return v1 + 0x1;
}

// @fn 0x00439980 void(ecx,s0)
extern "C" void cAI_PerformTaskAction_Abort_00439980(cAI_PerformTaskAction* self, word_t a1)
{
    NullStub_004E1150();
}

// @fn 0x00439D20 eax(ecx,s0,s1)
extern "C" word_t cAI_PerformTaskAction_StartTask_00439D20(cAI_PerformTaskAction* self, word_t a1, uint8_t* a2)
{
    self->actionId = (int32_t)(AT(word_t, a2, 0x38));
    self->entryId = a1;
    return cAI_PerformTaskAction_ExecuteAction_00439B80(self, a2);
}

// @fn 0x00439D90 eax(ecx,s0)
extern "C" word_t cAI_PerformTaskAnim_Abort_00439D90(cAI_PerformTaskAnim* self, word_t a1)
{
    word_t v2 = cAI_AnimPlayer_t_Stop_00436910(((uint8_t*)self->performer), 0);
    self->running = 0;
    return v2;
}

// @fn 0x00439F70 void(ecx,s0,s1)
extern "C" void cAI_PerformTaskAnim_StartTask_00439F70(cAI_PerformTaskAnim* self, word_t a1, word_t a2)
{
    self->entryId = a1;
    cAI_PerformTaskAnim_TryStart_007B8B80(self, a2);
}

// @fn 0x0043A000 void(ecx,s0)
extern "C" void cAI_PerformTaskAudio_Abort_0043A000(cAI_PerformTaskAudio* self, word_t a1)
{
    AISpeech_t_AbortSpeech_0043A890(((uint8_t*)self->speech));
    self->running = 0;
}

// @fn 0x0043A1C0 void(ecx,s0,s1)
extern "C" void cAI_PerformTaskAudio_StartTask_0043A1C0(cAI_PerformTaskAudio* self, word_t a1, word_t a2)
{
    self->entryId = a1;
    cAI_PerformTaskAudio_TryStart_004698A0(self, a2);
}

// @fn 0x0043A240 void(ecx)
extern "C" void AISpeech_t_CacheEntity_0043A240(AISpeech_t* self)
{
    word_t v3 = AT(word_t, (g_AiPeds_006E5A70 + (AT(word_t, ((uint8_t*)self->aiEntity), 0x10) * 4)), 0x0);
    self->entity = (void*)(v3);
    self->speaker = (void*)(v3);
}

// @fn 0x0043A780 void(ecx)
extern "C" void AISpeech_t_ClearTalkFlags_0043A780(AISpeech_t* self)
{
    uint8_t* v1 = ((uint8_t*)self->aiEntity);
    AT(word_t, v1, 0x240) = 0;
    AT(word_t, v1, 0x244) = 0;
}

// @fn 0x0043A7A0 eax()
extern "C" word_t PickSpeechFixed14_0043A7A0()
{
    return 20;
}

// @fn 0x0043A870 void(ecx)
extern "C" void AISpeech_t_Shutdown_0043A870(AISpeech_t* self)
{
    AISpeech_t_FreeSlotsOfEntity_007B8C30(self, AT(word_t, ((uint8_t*)self->aiEntity), 0x10));
    AISpeech_t_StopVoice_0043A830(self);
    self->initialised = 0;
}

// @fn 0x0043B4E0 eax(ecx,s0)
extern "C" word_t aAI_Controller_SetSignalFlag_0043B4E0(aAI_Controller* self, word_t a1)
{
    self->signalCoordinator = a1;
    self->signalSent = 0;
    return a1;
}

// @fn 0x0043B500 eax(ecx)
extern "C" word_t aAI_Controller_GetSignalFlag_0043B500(aAI_Controller* self)
{
    return (word_t)self->signalCoordinator;
}

// @fn 0x0043B510 void(ecx,s0)
extern "C" void aAI_Controller_SetAlertOnAdd_0043B510(aAI_Controller* self, word_t a1)
{
    self->alertOnAdd = a1;
}

// @fn 0x0043B580 void(ecx,s0:b)
extern "C" void aAI_Controller_ResetSlotBase_0043B580(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x10) = 1;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x14) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x18) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x1C) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x20) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x24) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x28) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x2C) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x30) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x34) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x38) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x3C) = 6;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x40) = 5;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x44) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x48) = 0;
    AT(word_t, (uint8_t*)(((uint8_t)a1 << 6) + (word_t)self), 0x4C) = 0;
}

// @fn 0x0043B5D0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x10) = a2;
}

// @fn 0x0043B5F0 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x10);
}

// @fn 0x0043B600 void(ecx,s0:b)
extern "C" void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x14) = IncrementAICounter_00420450();
}

// @fn 0x0043B620 void(ecx,s0:b)
extern "C" void aAI_Controller_ClearCommandId_0043B620(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x14) = 0;
}

// @fn 0x0043B640 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x14);
}

// @fn 0x0043B690 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotFlag08_0043B690(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x18);
}

// @fn 0x0043B6E0 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x1C);
}

// @fn 0x0043B6F0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetPendingTaskId_0043B6F0(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x20) = a2;
}

// @fn 0x0043B710 void(ecx,s0:b)
extern "C" void aAI_Controller_ClearPendingTaskId_0043B710(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x20) = 0;
}

// @fn 0x0043B730 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_HasPendingTask_0043B730(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x20) != 0;
}

// @fn 0x0043B7A0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetReactionTaskId_0043B7A0(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x28) = a2;
}

// @fn 0x0043B7C0 void(ecx,s0:b)
extern "C" void aAI_Controller_ClearReactionTaskId_0043B7C0(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x28) = 0;
}

// @fn 0x0043B7E0 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_HasReactionTask_0043B7E0(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x28) != 0;
}

// @fn 0x0043B890 void(ecx,s0:b)
extern "C" void aAI_Controller_ClearSlotTimer1C_0043B890(aAI_Controller* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x2C) = 0;
}

// @fn 0x0043B920 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotValue20_0043B920(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x30) = a2;
}

// @fn 0x0043B9B0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetNoticedEntityId_0043B9B0(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x38) = a2;
}

// @fn 0x0043B9D0 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetNoticedEntityId_0043B9D0(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x38);
}

// @fn 0x0043B9E0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetNoticeRangeType_0043B9E0(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x3C) = a2;
}

// @fn 0x0043BA00 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetNoticeRangeType_0043BA00(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 << 6)), 0x3C);
}

// @fn 0x0043BA10 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotValue30_0043BA10(aAI_Controller* self, uint8_t a1, word_t a2)
{
    AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + 1) << 6)), 0x0) = a2;
}

// @fn 0x0043BA30 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotValue30_0043BA30(aAI_Controller* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + (((uint8_t)a1 + 1) << 6)), 0x0);
}

// @fn 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
extern "C" void SetupCommand_0043BB20(uint8_t* a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    AT(word_t, a1, 0x3C) = a2;
    Sub_004271C0(a1, a3, a4);
    Sub_004271A0(a1, a5, a6);
}

// @fn 0x0043BB60 void(ecx)
extern "C" void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self)
{
    AT(word_t, self, 0x470) = 0;
    AT(word_t, self, 0x474) = 0;
    AT(word_t, self, 0x478) = 0;
    AT(word_t, self, 0x47C) = 0;
    AT(word_t, self, 0x480) = 0;
    AT(word_t, self, 0x484) = 0;
    AT(word_t, self, 0x488) = 0;
    AT(word_t, self, 0x48C) = 0;
    AT(word_t, self, 0x490) = 0;
    AT(word_t, self, 0x494) = 0;
    AT(word_t, self, 0x498) = 0;
    AT(word_t, self, 0x49C) = 0;
    AT(word_t, self, 0x4A0) = 0;
    AT(word_t, self, 0x4A4) = 0;
    AT(word_t, self, 0x4A8) = 0;
    AT(word_t, self, 0x4AC) = 0;
    self->numQueuedCommands = (uint8_t)((uint8_t)0);
}

// @fn 0x0043BBD0 void(ecx,s0)
extern "C" void aAI_Controller_PushCommand_0043BBD0(aAI_Controller* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + (self->numQueuedCommands * 4)), 0x470) = a1;
    self->numQueuedCommands = (uint8_t)((self->numQueuedCommands + 1));
}
