// How an AI entity performs what it was told to do.
//
// cAI_PerformManager_t owns two sequences (0 plays actions, 1 plays comms, that is speech requests)
// and the three tasks they share (action, anim, audio). A sequence has a cAI_PerformTaskQueue_t,
// whose entries are handed to the tasks. The tasks report success or failure back to the queue.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformQueueEntry_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"

enum {
    MAX_QUEUE_ENTRIES = 32,

    ENTRY_DONE = 3,     // cAI_PerformQueueEntry_t::state
    ENTRY_ACTION = 0,   // cAI_PerformQueueEntry_t::type

    TASK_ACTION = 0,    // aAI_PerformTask::taskType
    TASK_ANIM = 1,

    ACTION_NONE = 0x13, // cAI_PerformTaskAction::actionId

    SEQUENCE_ACTION = 0,  // cAI_PerformManager_t::sequences
    SEQUENCE_COMMS = 1,

    // Vtable of aAI_PerformTask
    VT_RESET = 0x00,
    VT_CHECK_FAILED = 0x04,
    VT_CHECK_SUCCEEDED = 0x08,
    VT_INITIALISE = 0x10,
    VT_SHUTDOWN = 0x14,
};

extern "C" {
// ---- Folded getters, named here after what they read in this file ----

// The word at 4.
// @abi 0x0056A9C0 eax(ecx)
int32_t aGEN_Array_IsAllocated_0056A9C0(void* taskOrRequest);
// The word at 8.
// @abi 0x0053AC60 eax(ecx)
int32_t MemoryBufferedStream_GetSize_0053AC60(AITask_t* self);
// The word at C: the priority of a speech request, the entity id of a task.
// @abi 0x00426330 eax(ecx)
int32_t AISpeechRequest_t_GetPriority_00426330(void* requestOrTask);
// The word at 10: the source id of a task, the target entity of an instruction.
// @abi 0x0041D310 eax(ecx)
word_t AITask_t_GetSourceId_0041D310(void* taskOrInstruction);
// The word at 1C: the active queue of a task.
// @abi 0x004271E0 eax(ecx)
word_t Sub_004271E0(void* self);

// ---- Tasks and speech requests ----

// @abi 0x0041D2A0 void(ecx)
void AITask_t_Shutdown_0041D2A0(AITask_t* self);
// @abi 0x0041D300 eax(ecx)
int32_t AITask_t_GetTargetId_0041D300(AITask_t* self);
// @abi 0x0041D320 eax(ecx)
int32_t AITask_t_GetParamsType_0041D320(AITask_t* self);
// @abi 0x0041D330 eax(ecx)
AITaskParams_t* AITask_t_DetachParams_0041D330(AITask_t* self);
// Sets the word at 4, here the id of a speech request.
// @abi 0x0045EB20 void(ecx,s0)
void cAI_Goal_t_SetField04_0045EB20(void* self, int32_t id);
// @abi 0x00425FE0 eax(ecx)
int32_t AISpeechRequest_t_TakeHandle_00425FE0(AISpeechRequest_t* self);
// @abi 0x0043B760 eax(ecx,s0)
int32_t AISpeechRequest_t_IsLowerPriorityThan_0043B760(AISpeechRequest_t* self, int32_t priority);
// @abi 0x00439240 eax()
int32_t NextTaskCounter_00439240();
// @abi 0x0045F600 void(ecx,s0)
void cAI_UniqueIdManager_t_ReportFinished_0045F600(void* self, int32_t uniqueId);

// ---- AI entity ----

// @abi 0x00438800 void(ecx,s0)
void AIEntity_t_RemoveSpeechRequestById_00438800(AIEntity_t* self, int32_t requestId);
// @abi 0x00422D30 void(ecx,s0)
void AIEntity_t_RemoveSpeechRequestByIdAlways_00422D30(AIEntity_t* self, int32_t requestId);
// @abi 0x007ACE00 void(ecx,s0,s1,s2)
void AIEntity_t_ReportTaskCancelled_007ACE00(AIEntity_t* self, int32_t taskId, int32_t targetId, int32_t sourceId);

// ---- Objects made and deleted by modAI_Memory (which ignores its own `this`) ----

// @abi 0x0041C400 eax()
cAI_PerformTaskAction* CreateAIPerformTaskAction_0041C400();
// @abi 0x0041C420 eax()
cAI_PerformTaskAnim* CreateAIPerformTaskAnim_0041C420();
// @abi 0x0041C440 eax()
cAI_PerformTaskAudio* CreateAIPerformTaskAudio_0041C440();
// @abi 0x0041BF00 eax()
cAI_PerformSequence_t* CreateAIPerformSequence_0041BF00();
// @abi 0x0041C340 eax()
cAI_ActionPerformer_t* CreateAIActionPerformer_0041C340();
// @abi 0x0041BF40 eax()
cAI_AnimPlayer_t* CreateAIAnimPlayer_0041BF40();
// @abi 0x0041BEA0 void(s0)
void modAI_DeletePerformTask_0041BEA0(void* task);
// @abi 0x007AAE90 void(s0)
void DeleteAIPerformSequence_007AAE90(cAI_PerformSequence_t* sequence);
// @abi 0x0045C920 void(s0)
void DeleteAIActionPerformer_0045C920(cAI_ActionPerformer_t* performer);
// @abi 0x0045E340 void(s0)
void DeleteAITask_0045E340(AITask_t* task);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// ---- Sequence and queue ----

// @abi 0x007B6630 void(ecx,s0,s1,s2,s3,s4)
void cAI_PerformSequence_t_Initialise_007B6630(cAI_PerformSequence_t* self, cAI_PerformManager_t* manager,
                                               AIEntity_t* owner, cAI_PerformTaskAction* actionTask,
                                               cAI_PerformTaskAnim* animTask, cAI_PerformTaskAudio* audioTask);
// @abi 0x004362D0 void(ecx)
void cAI_PerformSequence_t_Shutdown_004362D0(cAI_PerformSequence_t* self);
// @abi 0x00435570 void(ecx)
void cAI_PerformSequence_t_Update_00435570(cAI_PerformSequence_t* self);
// @abi 0x00453AF0 void(ecx,s0)
void cAI_PerformSequence_t_CancelTask_00453AF0(cAI_PerformSequence_t* self, int32_t taskId);
// @abi 0x007B68B0 void(ecx,s0,s1,s2)
void cAI_PerformSequence_t_StartTask_007B68B0(cAI_PerformSequence_t* self, int32_t taskId, int32_t taskType,
                                              AITaskParams_t* params);
// @abi 0x00489DA0 void(ecx,s0,s1)
void cAI_PerformSequence_t_StartComms_00489DA0(cAI_PerformSequence_t* self, int32_t requestId,
                                               AISpeechRequest_t* request);

// @abi 0x007B7F0C eax(ecx,s0)
int32_t cAI_PerformTaskQueue_t_FindRunningEntry_007B7F0C(cAI_PerformTaskQueue_t* self, int32_t entryId);
// @abi 0x00438770 void(ecx,s0)
void cAI_PerformTaskQueue_t_ClearEntry_00438770(cAI_PerformTaskQueue_t* self, uint32_t index);
// @abi 0x007B7D30 void(ecx,s0)
void cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(cAI_PerformTaskQueue_t* self, int32_t index);
// @abi 0x00438700 void(ecx)
void cAI_PerformTaskQueue_t_Construct_00438700(cAI_PerformTaskQueue_t* self);
// @abi 0x004BF9B0 void(ecx)
void cAI_PerformTaskQueue_t_RegisterWithTasks_004BF9B0(cAI_PerformTaskQueue_t* self);
// @abi 0x00438AC0 void(ecx)
void cAI_PerformTaskQueue_t_StopRunningEntries_00438AC0(cAI_PerformTaskQueue_t* self);
// @abi 0x00438BD0 void(ecx)
void cAI_PerformTaskQueue_t_StopAnimIfPlaying_00438BD0(cAI_PerformTaskQueue_t* self);
// @abi 0x00438E20 void(ecx)
void cAI_PerformTaskQueue_t_Shutdown_00438E20(cAI_PerformTaskQueue_t* self);

// ---- Perform tasks and what they drive ----

// @abi 0x00435430 void(ecx)
void aAI_PerformTask_ClearActiveQueue_00435430(aAI_PerformTask* self);
// @abi 0x004354F0 eax(ecx)
word_t aAI_PerformTask_FailTask_004354F0(aAI_PerformTask* self);
// @abi 0x00435500 void(ecx)
void aAI_PerformTask_CompleteTask_00435500(aAI_PerformTask* self);
// @abi 0x00435510 void(ecx)
void aAI_PerformTask_Reset_00435510(aAI_PerformTask* self);

// @abi 0x0042F550 void(ecx,s0)
void cAI_ActionPerformer_t_Initialise_0042F550(cAI_ActionPerformer_t* self, AIEntity_t* owner);
// @abi 0x007B7AC0 void(ecx)
void cAI_ActionPerformer_t_Shutdown_007B7AC0(cAI_ActionPerformer_t* self);
// @abi 0x007B7140 void(ecx,s0)
void cAI_ActionPerformer_t_UpdateTarget_007B7140(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x007B7210 void(ecx,s0)
void cAI_ActionPerformer_t_UpdateWeaponDrawn_007B7210(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00437710 void(ecx,s0)
void cAI_ActionPerformer_t_UpdateLookAt_00437710(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x004C1980 void(ecx,s0)
void cAI_ActionPerformer_t_UpdateCrouch_004C1980(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x007B70E0 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_HasActionFailed_007B70E0(cAI_ActionPerformer_t* self, int32_t actionType);
// @abi 0x004381F0 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_HasActionFinished_004381F0(cAI_ActionPerformer_t* self, int32_t actionType);

// @abi 0x00421450 void(ecx,s0)
void cAI_AnimPlayer_t_Initialise_00421450(cAI_AnimPlayer_t* self, AIEntity_t* owner);
// @abi 0x0041E610 void(ecx)
void cAI_AnimPlayer_t_PlayPending_0041E610(cAI_AnimPlayer_t* self);

// ---- Perform manager functions of other files ----

// @abi 0x004390C0 void(ecx)
void cAI_PerformManager_t_Reset_004390C0(cAI_PerformManager_t* self);
// @abi 0x007B83E0 eax(ecx,s0)
int32_t cAI_PerformManager_t_OnActionComplete_007B83E0(cAI_PerformManager_t* self, int32_t taskId);
// @abi 0x007B85F0 eax(ecx,s0)
int32_t cAI_PerformManager_t_HandleReplyComms_007B85F0(cAI_PerformManager_t* self, AISpeechRequest_t* request);

extern AIEntity_t* g_AiEntities_006E5B74[];     // by entity id
extern uint8_t g_AiUniqueIdManager_006E7250[];  // a cAI_UniqueIdManager_t
extern uint8_t vt_cAI_PerformTaskAction_0063CEF4[];
extern uint8_t vt_aAI_PerformTask_0063CEA4[];
}

// Entry `index` of the queue; the first one is the one being performed.
static cAI_PerformQueueEntry_t* QueueEntry(cAI_PerformTaskQueue_t* self, int32_t index)
{
    return &AT(cAI_PerformQueueEntry_t, self, 0x18 + index * 0x10);
}

// The object that carries out the actions of an action task.
static cAI_ActionPerformer_t*& ActionPerformer(cAI_PerformTaskAction* self)
{
    return AT(cAI_ActionPerformer_t*, self, 0x24);
}

// The flag that says a task has been initialised.
static int32_t& TaskInitialised(aAI_PerformTask* self)
{
    return AT(int32_t, self, 0x04);
}

static AISpeechRequest_t* CurrentComms(cAI_PerformManager_t* self)
{
    return static_cast<AISpeechRequest_t*>(self->currentComms);
}

static AISpeechRequest_t* PendingComms(cAI_PerformManager_t* self)
{
    return static_cast<AISpeechRequest_t*>(self->pendingComms);
}

static AITask_t* CurrentAction(cAI_PerformManager_t* self)
{
    return static_cast<AITask_t*>(self->currentAction);
}

// ---- cAI_PerformTaskQueue_t ----

// A task finished the entry with this id. The entry is removed at the next update.
// The original does not check for an unknown id (index -1).
// @fn 0x007B8060 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_SetEntryDone_007B8060(cAI_PerformTaskQueue_t* self, int32_t entryId)
{
    int32_t index = cAI_PerformTaskQueue_t_FindRunningEntry_007B7F0C(self, entryId);
    if (QueueEntry(self, index)->type == ENTRY_ACTION) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->actionTask);
    }
    QueueEntry(self, index)->state = ENTRY_DONE;
}

// @fn 0x00440E80 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_ClearEntries_00440E80(cAI_PerformTaskQueue_t* self)
{
    for (uint32_t i = 0; i < MAX_QUEUE_ENTRIES; i++) {
        cAI_PerformTaskQueue_t_ClearEntry_00438770(self, i);
    }
    self->numEntries = 0;
}

// Removes the entries one by one, last one first.
// @fn 0x007B80C0 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_RemoveAllEntries_007B80C0(cAI_PerformTaskQueue_t* self)
{
    while (self->numEntries != 0) {
        cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(self, self->numEntries - 1);
    }
}

// @fn 0x007B8120 void(ecx,s0,s1,s2,s3,s4)
extern "C" void cAI_PerformTaskQueue_t_Initialise_007B8120(cAI_PerformTaskQueue_t* self, cAI_PerformSequence_t* sequence,
                                                           AIEntity_t* owner, cAI_PerformTaskAction* actionTask,
                                                           cAI_PerformTaskAnim* animTask, cAI_PerformTaskAudio* audioTask)
{
    cAI_PerformTaskQueue_t_Construct_00438700(self);
    AT(cAI_PerformSequence_t*, self, 0x04) = sequence;
    self->owner = owner;
    self->actionTask = actionTask;
    self->animTask = animTask;
    self->audioTask = audioTask;
    cAI_PerformTaskQueue_t_RegisterWithTasks_004BF9B0(self);
    cAI_PerformTaskQueue_t_ClearEntries_00440E80(self);
    self->initialised = 1;
}

// Stops and removes everything in the queue, and frees the anim and audio tasks if they were
// working for it. The task id the callers pass is not looked at.
// @fn 0x00438E30 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_Cancel_00438E30(cAI_PerformTaskQueue_t* self, int32_t /*taskId*/)
{
    if (self->numEntries == 0) {
        return;
    }
    cAI_PerformTaskQueue_t_StopRunningEntries_00438AC0(self);
    cAI_PerformTaskQueue_t_RemoveAllEntries_007B80C0(self);
    cAI_PerformTaskQueue_t_StopAnimIfPlaying_00438BD0(self);
    if (self->animTask && Sub_004271E0(self->animTask) == (word_t)self) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->animTask);
    }
    if (self->audioTask && Sub_004271E0(self->audioTask) == (word_t)self) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->audioTask);
    }
    self->taskId = 0;
}

// @fn 0x00438FF0 void(ecx)
extern "C" void cAI_PerformTaskQueue_t_ShutdownIfInitialised_00438FF0(cAI_PerformTaskQueue_t* self)
{
    if (self->initialised != 0) {
        cAI_PerformTaskQueue_t_Shutdown_00438E20(self);
    }
}

// ---- cAI_PerformManager_t: set-up ----

// Makes the three tasks and the two sequences that share them.
// @fn 0x004390E0 void(ecx)
extern "C" void cAI_PerformManager_t_CreateTasks_004390E0(cAI_PerformManager_t* self)
{
    self->actionTask = CreateAIPerformTaskAction_0041C400();
    CallThis<void>(VFUNC(self->actionTask, VT_INITIALISE), self->actionTask, self->owner);
    self->animTask = CreateAIPerformTaskAnim_0041C420();
    CallThis<void>(VFUNC(self->animTask, VT_INITIALISE), self->animTask, self->owner);
    self->audioTask = CreateAIPerformTaskAudio_0041C440();
    CallThis<void>(VFUNC(self->audioTask, VT_INITIALISE), self->audioTask, self->owner);

    for (int i = 0; i < 2; i++) {
        self->sequences[i] = CreateAIPerformSequence_0041BF00();
        cAI_PerformSequence_t_Initialise_007B6630(self->sequences[i], self, self->owner, self->actionTask,
                                                  self->animTask, self->audioTask);
    }
}

// @fn 0x00439180 void(ecx)
extern "C" void cAI_PerformManager_t_DestroyTasks_00439180(cAI_PerformManager_t* self)
{
    for (int i = 0; i < 2; i++) {
        cAI_PerformSequence_t_Shutdown_004362D0(self->sequences[i]);
        DeleteAIPerformSequence_007AAE90(self->sequences[i]);
        self->sequences[i] = nullptr;
    }

    CallThis<void>(VFUNC(self->audioTask, VT_SHUTDOWN), self->audioTask);
    modAI_DeletePerformTask_0041BEA0(self->audioTask);
    self->audioTask = nullptr;
    CallThis<void>(VFUNC(self->animTask, VT_SHUTDOWN), self->animTask);
    modAI_DeletePerformTask_0041BEA0(self->animTask);
    self->animTask = nullptr;
    CallThis<void>(VFUNC(self->actionTask, VT_SHUTDOWN), self->actionTask);
    modAI_DeletePerformTask_0041BEA0(self->actionTask);
    self->actionTask = nullptr;
}

// Deletes the current action. There must be one.
// @fn 0x00439210 void(ecx)
extern "C" void cAI_PerformManager_t_ReleaseAction_00439210(cAI_PerformManager_t* self)
{
    AITask_t_Shutdown_0041D2A0(CurrentAction(self));
    DeleteAITask_0045E340(CurrentAction(self));
    self->currentAction = nullptr;
}

// ---- cAI_PerformManager_t: comms (speech requests) ----

// Forgets the current speech request if it has this id. The request itself is left alone.
// @fn 0x007B8300 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_ReleaseComms_007B8300(cAI_PerformManager_t* self, int32_t requestId)
{
    if (!self->currentComms || aGEN_Array_IsAllocated_0056A9C0(self->currentComms) != requestId) {
        return 0;
    }
    self->currentComms = nullptr;
    return 1;
}

// Drops the waiting speech request if it has this id.
// @fn 0x007B8360 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_CancelPendingComms_007B8360(cAI_PerformManager_t* self, int32_t requestId)
{
    if (!self->pendingComms || aGEN_Array_IsAllocated_0056A9C0(self->pendingComms) != requestId) {
        return 0;
    }
    AIEntity_t_RemoveSpeechRequestById_00438800(self->owner, requestId);
    self->pendingComms = nullptr;
    return 1;
}

// The sequence finished the task with this id. Returns 1 if that was the current speech request.
// @fn 0x0048F920 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_OnCommsComplete_0048F920(cAI_PerformManager_t* self, int32_t requestId)
{
    if (!self->currentComms || aGEN_Array_IsAllocated_0056A9C0(self->currentComms) != requestId) {
        return 0;
    }
    AIEntity_t_RemoveSpeechRequestByIdAlways_00422D30(self->owner, requestId);
    self->currentComms = nullptr;
    return 1;
}

// Has the entity remove the current speech request.
// @fn 0x004B7E40 void(ecx)
extern "C" void cAI_PerformManager_t_ReportCommsCancelled_004B7E40(cAI_PerformManager_t* self)
{
    int32_t requestId = aGEN_Array_IsAllocated_0056A9C0(self->currentComms);
    AIEntity_t_RemoveSpeechRequestById_00438800(self->owner, requestId);
}

// Tells the entity named by the current action that the action was cancelled.
// @fn 0x00453160 void(ecx)
extern "C" void cAI_PerformManager_t_ReportActionCancelled_00453160(cAI_PerformManager_t* self)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[AISpeechRequest_t_GetPriority_00426330(self->currentAction)];
    if (!entity) {
        return;
    }
    int32_t targetId = AITask_t_GetTargetId_0041D300(CurrentAction(self));
    int32_t sourceId = (int32_t)AITask_t_GetSourceId_0041D310(self->currentAction);
    int32_t taskId = aGEN_Array_IsAllocated_0056A9C0(self->currentAction);
    AIEntity_t_ReportTaskCancelled_007ACE00(entity, taskId, targetId, sourceId);
}

// Reports the unique id of a speech request that will not be played as finished, so that nobody
// waits for it. Does nothing unless another request is in its way.
// @fn 0x0046A79C void(s0,s1)
extern "C" void ReleaseCommsId_0046A79C(AISpeechRequest_t* request, AISpeechRequest_t* current)
{
    if (!request || !current) {
        return;
    }
    int32_t uniqueId = AISpeechRequest_t_TakeHandle_00425FE0(request);
    if (uniqueId != 0) {
        cAI_UniqueIdManager_t_ReportFinished_0045F600(g_AiUniqueIdManager_006E7250, uniqueId);
    }
}

// ---- cAI_PerformManager_t: running ----

// Performs a task, in place of the current one if there is one. The manager owns the task from here on.
// @fn 0x007B8500 void(ecx,s0)
extern "C" void cAI_PerformManager_t_StartAction_007B8500(cAI_PerformManager_t* self, AITask_t* task)
{
    if (self->currentAction) {
        int32_t oldSequenceId = MemoryBufferedStream_GetSize_0053AC60(CurrentAction(self));
        cAI_PerformSequence_t_CancelTask_00453AF0(self->sequences[SEQUENCE_ACTION], oldSequenceId);
        cAI_PerformManager_t_ReportActionCancelled_00453160(self);
        cAI_PerformManager_t_ReleaseAction_00439210(self);
    }
    self->currentAction = task;
    int32_t sequenceId = MemoryBufferedStream_GetSize_0053AC60(task);
    int32_t taskType = AITask_t_GetParamsType_0041D320(task);
    AITaskParams_t* params = AITask_t_DetachParams_0041D330(task);
    cAI_PerformSequence_t_StartTask_007B68B0(self->sequences[SEQUENCE_ACTION], sequenceId, taskType, params);
}

// @fn 0x0041E350 void(ecx,s0)
extern "C" void cAI_PerformManager_t_Initialise_0041E350(cAI_PerformManager_t* self, AIEntity_t* owner)
{
    cAI_PerformManager_t_Reset_004390C0(self);
    self->owner = owner;
    cAI_PerformManager_t_CreateTasks_004390E0(self);
    self->initialised = 1;
}

// @fn 0x004395C0 void(ecx)
extern "C" void cAI_PerformManager_t_Shutdown_004395C0(cAI_PerformManager_t* self)
{
    cAI_PerformManager_t_DestroyTasks_00439180(self);
    if (self->currentAction) {
        cAI_PerformManager_t_ReleaseAction_00439210(self);
    }
    self->initialised = 0;
}

// Updates both sequences, then starts the waiting speech request, cancelling the current one.
// @fn 0x004395E0 void(ecx)
extern "C" void cAI_PerformManager_t_Update_004395E0(cAI_PerformManager_t* self)
{
    cAI_PerformSequence_t_Update_00435570(self->sequences[SEQUENCE_ACTION]);
    cAI_PerformSequence_t_Update_00435570(self->sequences[SEQUENCE_COMMS]);

    if (!self->pendingComms) {
        return;
    }
    if (self->currentComms) {
        int32_t oldId = aGEN_Array_IsAllocated_0056A9C0(self->currentComms);
        cAI_PerformSequence_t_CancelTask_00453AF0(self->sequences[SEQUENCE_COMMS], oldId);
        cAI_PerformManager_t_ReportCommsCancelled_004B7E40(self);
        self->currentComms = nullptr;
    }
    self->currentComms = self->pendingComms;
    self->pendingComms = nullptr;
    int32_t requestId = aGEN_Array_IsAllocated_0056A9C0(self->currentComms);
    cAI_PerformSequence_t_StartComms_00489DA0(self->sequences[SEQUENCE_COMMS], requestId, CurrentComms(self));
}

// Gives a speech request an id and makes it the next one to play, unless it is dealt with as a
// reply or the current or waiting request goes before it; in that case it is removed.
// A waiting request that is replaced is not removed from the entity here.
// @fn 0x007B8780 void(ecx,s0)
extern "C" void cAI_PerformManager_t_QueueComms_007B8780(cAI_PerformManager_t* self, AISpeechRequest_t* request)
{
    int32_t requestId = NextTaskCounter_00439240();
    cAI_Goal_t_SetField04_0045EB20(request, requestId);
    if (cAI_PerformManager_t_HandleReplyComms_007B85F0(self, request)) {
        return;
    }

    if (self->currentComms) {
        int32_t priority = AISpeechRequest_t_GetPriority_00426330(request);
        if (AISpeechRequest_t_IsLowerPriorityThan_0043B760(CurrentComms(self), priority)) {
            ReleaseCommsId_0046A79C(request, CurrentComms(self));
            AIEntity_t_RemoveSpeechRequestById_00438800(self->owner, requestId);
            return;
        }
    }
    if (self->pendingComms) {
        int32_t priority = AISpeechRequest_t_GetPriority_00426330(request);
        if (AISpeechRequest_t_IsLowerPriorityThan_0043B760(PendingComms(self), priority)) {
            AIEntity_t_RemoveSpeechRequestById_00438800(self->owner, requestId);
            return;
        }
    }
    self->pendingComms = request;
}

// ---- cAI_PerformManager_t: reports from the sequences ----

// @fn 0x007B8A20 void(ecx,s0)
extern "C" void cAI_PerformManager_t_OnTaskComplete_007B8A20(cAI_PerformManager_t* self, int32_t taskId)
{
    if (!cAI_PerformManager_t_OnCommsComplete_0048F920(self, taskId)) {
        cAI_PerformManager_t_OnActionComplete_007B83E0(self, taskId);
    }
}

// Returns 1 if the cancelled task was the current speech request.
// @fn 0x00410310 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_OnCommsCancelled_00410310(cAI_PerformManager_t* self, int32_t requestId)
{
    if (!self->currentComms || aGEN_Array_IsAllocated_0056A9C0(self->currentComms) != requestId) {
        return 0;
    }
    cAI_PerformManager_t_ReportCommsCancelled_004B7E40(self);
    self->currentComms = nullptr;
    return 1;
}

// Returns 1 if the cancelled task was the current action.
// @fn 0x004553A0 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_OnActionCancelled_004553A0(cAI_PerformManager_t* self, int32_t sequenceId)
{
    if (!self->currentAction || MemoryBufferedStream_GetSize_0053AC60(CurrentAction(self)) != sequenceId) {
        return 0;
    }
    cAI_PerformManager_t_ReportActionCancelled_00453160(self);
    cAI_PerformManager_t_ReleaseAction_00439210(self);
    return 1;
}

// @fn 0x00439930 void(ecx)
extern "C" void cAI_PerformManager_t_ShutdownIfInitialised_00439930(cAI_PerformManager_t* self)
{
    if (self->initialised != 0) {
        cAI_PerformManager_t_Shutdown_004395C0(self);
    }
}

// @fn 0x00438080 void(ecx,s0)
extern "C" void cAI_PerformManager_t_OnTaskCancelled_00438080(cAI_PerformManager_t* self, int32_t taskId)
{
    if (!cAI_PerformManager_t_OnCommsCancelled_00410310(self, taskId)) {
        cAI_PerformManager_t_OnActionCancelled_004553A0(self, taskId);
    }
}

// ---- cAI_PerformTaskAction ----

// Checks whether the current action has failed or finished; both checks report it to the queue.
// @fn 0x00439960 void(ecx)
extern "C" void cAI_PerformTaskAction_Update_00439960(cAI_PerformTaskAction* self)
{
    if (self->actionId == ACTION_NONE) {
        return;
    }
    if (!CallThis<int32_t>(VFUNC(self, VT_CHECK_FAILED), self)) {
        CallThis<int32_t>(VFUNC(self, VT_CHECK_SUCCEEDED), self);
    }
}

// Clears the fields of a task that is not in use.
// @fn 0x0044B570 void(ecx)
extern "C" void cAI_PerformTaskAction_Reset_0044B570(cAI_PerformTaskAction* self)
{
    if (TaskInitialised(self) != 0) {
        return;
    }
    aAI_PerformTask_Reset_00435510(self);
    ActionPerformer(self) = nullptr;
    self->actionId = ACTION_NONE;
    self->taskType = TASK_ACTION;
}

// @fn 0x0040F1F0 void(ecx)
extern "C" void cAI_PerformTaskAction_CreatePerformer_0040F1F0(cAI_PerformTaskAction* self)
{
    ActionPerformer(self) = CreateAIActionPerformer_0041C340();
    cAI_ActionPerformer_t_Initialise_0042F550(ActionPerformer(self), self->owner_C);
}

// @fn 0x0044F210 void(ecx)
extern "C" void cAI_PerformTaskAction_DestroyPerformer_0044F210(cAI_PerformTaskAction* self)
{
    cAI_ActionPerformer_t_Shutdown_007B7AC0(ActionPerformer(self));
    DeleteAIActionPerformer_0045C920(ActionPerformer(self));
    ActionPerformer(self) = nullptr;
}

// An instruction aimed at an entity cannot be performed while that entity has flag 2 or 4.
// @fn 0x007B8A9C eax(s0)
extern "C" int32_t cAI_PerformTaskAction_CanPerform_007B8A9C(AITaskParams_t* instruction)
{
    if (!instruction) {
        return 1;
    }
    CEntity* target = (CEntity*)AITask_t_GetSourceId_0041D310(instruction);
    if (!target) {
        return 1;
    }
    uint32_t flags = (uint32_t)target->flags;
    if (flags & 2) {
        return 0;
    }
    return (flags & 4) == 0;
}

// Applies the extras that go with an instruction, after its action was started (or failed to).
// @fn 0x0042F8C0 void(ecx,s0)
extern "C" void cAI_PerformTaskAction_FinishStart_0042F8C0(cAI_PerformTaskAction* self, AITaskParams_t* instruction)
{
    cAI_ActionPerformer_t_UpdateTarget_007B7140(ActionPerformer(self), instruction);
    cAI_ActionPerformer_t_UpdateWeaponDrawn_007B7210(ActionPerformer(self), instruction);
    cAI_ActionPerformer_t_UpdateLookAt_00437710(ActionPerformer(self), instruction);
    cAI_ActionPerformer_t_UpdateCrouch_004C1980(ActionPerformer(self), instruction);
}

// @fn 0x00439A90 eax(ecx)
extern "C" int32_t cAI_PerformTaskAction_CheckFailed_00439A90(cAI_PerformTaskAction* self)
{
    if (self->actionId == ACTION_NONE ||
        !cAI_ActionPerformer_t_HasActionFailed_007B70E0(ActionPerformer(self), self->actionId)) {
        return 0;
    }
    aAI_PerformTask_FailTask_004354F0(self);
    self->actionId = ACTION_NONE;
    return 1;
}

// @fn 0x00439AD0 eax(ecx)
extern "C" int32_t cAI_PerformTaskAction_CheckSucceeded_00439AD0(cAI_PerformTaskAction* self)
{
    if (self->actionId == ACTION_NONE ||
        !cAI_ActionPerformer_t_HasActionFinished_004381F0(ActionPerformer(self), self->actionId)) {
        return 0;
    }
    aAI_PerformTask_CompleteTask_00435500(self);
    self->actionId = ACTION_NONE;
    return 1;
}

// @fn 0x00439B30 void(ecx,s0)
extern "C" void cAI_PerformTaskAction_Initialise_00439B30(cAI_PerformTaskAction* self, AIEntity_t* owner)
{
    CallThis<void>(VFUNC(self, VT_RESET), self);
    self->owner_C = owner;
    cAI_PerformTaskAction_CreatePerformer_0040F1F0(self);
    TaskInitialised(self) = 1;
}

// @fn 0x00424260 void(ecx)
extern "C" void cAI_PerformTaskAction_DestroyAndClear_00424260(cAI_PerformTaskAction* self)
{
    cAI_PerformTaskAction_DestroyPerformer_0044F210(self);
    TaskInitialised(self) = 0;
}

// @fn 0x004334F0 void(ecx)
extern "C" void cAI_PerformTaskAction_Destructor_004334F0(cAI_PerformTaskAction* self)
{
    self->vtable = (void**)vt_cAI_PerformTaskAction_0063CEF4;
    if (TaskInitialised(self) != 0) {
        cAI_PerformTaskAction_DestroyAndClear_00424260(self);
    }
    self->vtable = (void**)vt_aAI_PerformTask_0063CEA4;
}

// Destroys the task; bit 0 of `flags` also frees its memory.
// @fn 0x00439D40 eax(ecx,s0:b)
extern "C" cAI_PerformTaskAction* cAI_PerformTaskAction_ScalarDeletingDestructor_00439D40(cAI_PerformTaskAction* self,
                                                                                          uint8_t flags)
{
    cAI_PerformTaskAction_Destructor_004334F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- cAI_PerformTaskAnim ----

// Starts a waiting animation, then checks whether the current one has finished or failed.
// @fn 0x00439D60 void(ecx)
extern "C" void cAI_PerformTaskAnim_Update_00439D60(cAI_PerformTaskAnim* self)
{
    cAI_AnimPlayer_t_PlayPending_0041E610((cAI_AnimPlayer_t*)self->performer);
    if (!CallThis<int32_t>(VFUNC(self, VT_CHECK_SUCCEEDED), self)) {
        CallThis<int32_t>(VFUNC(self, VT_CHECK_FAILED), self);
    }
}

// Clears the fields of a task that is not in use.
// @fn 0x007B8AE0 void(ecx)
extern "C" void cAI_PerformTaskAnim_Reset_007B8AE0(cAI_PerformTaskAnim* self)
{
    if (TaskInitialised(self) != 0) {
        return;
    }
    aAI_PerformTask_Reset_00435510(self);
    self->taskType = TASK_ANIM;
    AT(int32_t, self, 0x24) = 0;
    self->performer = nullptr;
}

// @fn 0x007B8B30 void(ecx)
extern "C" void cAI_PerformTaskAnim_CreatePerformer_007B8B30(cAI_PerformTaskAnim* self)
{
    cAI_AnimPlayer_t* player = CreateAIAnimPlayer_0041BF40();
    self->performer = player;
    cAI_AnimPlayer_t_Initialise_00421450(player, self->owner_C);
}
