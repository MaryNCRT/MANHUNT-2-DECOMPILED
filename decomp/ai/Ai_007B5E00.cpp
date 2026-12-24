// The AI's perform sequences and what they drive: cAI_PerformSequence_t turns a task or a speech
// request into a queue of instructions, cAI_AnimPlayer_t plays the animation instructions and
// cAI_ActionPerformer_t carries out the action instructions.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIAnimData_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

namespace {
// What an entry of the perform queue is.
enum QueueEntryType {
    ENTRY_ACTION = 0,
    ENTRY_ANIM = 1,
    ENTRY_COMMS_START = 3,
    ENTRY_COMMS_END = 4,
    ENTRY_REPLY = 5,
};

// AITaskParams_t type: which data the instruction carries.
enum InstructionType {
    INSTRUCTION_GOTO = 0x05,
    INSTRUCTION_08 = 0x08,
    INSTRUCTION_0C = 0x0C,
    INSTRUCTION_0D = 0x0D,
    INSTRUCTION_ANIM = 0x0E,
    INSTRUCTION_COMMS_START = 0x10,
    INSTRUCTION_REPLY = 0x11,
};

const int32_t kTaskTypeComms = 0x14;
const int32_t kTaskTypeNone = 0x15;

const int32_t kPurposeScripted = 0x21;
const int32_t kPurposeNone = 0x22;

const int32_t kNoAnim = -1;
const uint32_t kEndless = 0xFFFFFFFF;

// The part of cAI_AnimPlayer_t that describes the current animation, at +8.
struct AnimState {
    int32_t active;
    int32_t playing;  // 0 while the animation still has to be started
    int32_t animId;
    AITaskParams_t* instruction;  // the player's own copy, kept until the animation starts
    int32_t unk_10;
    int32_t scripted;
    int32_t purpose;
    uint32_t endTime;
    int32_t finished;
};
MH2_SIZE(AnimState, 0x24);

AnimState* StateOf(cAI_AnimPlayer_t* player)
{
    return (AnimState*)&player->active;
}

// The action the action performer has to carry out.
int32_t& ActionOf(AITaskParams_t* instruction)
{
    return AT(int32_t, instruction, 0x38);
}
}  // namespace

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;

// @abi 0x00401000 eax()
int32_t Random_00401000();

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTime_00569AA0();
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t duration);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

// Instructions
// @abi 0x00428030 eax(s0)
AITaskParams_t* CreateInstruction_00428030(int32_t sourceLine);
// @abi 0x007AAFF0 void(s0)
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x0045C990 void(ecx,s0)
void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x007AEF30 void(ecx,s0)
void AITaskParams_t_CopyCommon_007AEF30(AITaskParams_t* self, AITaskParams_t* source);
// @abi 0x004284B0 eax(ecx,s0)
int32_t AITaskParams_t_CopyMoveData_004284B0(AITaskParams_t* self, AITaskParams_t* source);
// @abi 0x004286E0 void(ecx,s0)
void AITaskParams_t_CopyNodeAndMoveSpeed_004286E0(AITaskParams_t* self, AITaskParams_t* source);
// @abi 0x007AF030 void(ecx,s0)
void AITaskParams_t_MoveAnimData_007AF030(AITaskParams_t* self, AITaskParams_t* source);
// @abi 0x00428060 eax(ecx)
AIAnimData_t* AITaskParams_t_GetAnimData_00428060(AITaskParams_t* self);
void* AITaskParams_t_GetTarget_00427400(AITaskParams_t* self);
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
Vec4* AITaskParams_t_GetSecondPosition_004275D0(AITaskParams_t* self);
void AITaskParams_t_SetSecondPosition_00427570(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427E50 st0(ecx)
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x00427D30 eax(ecx)
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
int32_t AITaskParams_t_GetAnimPurpose_00427870(AITaskParams_t* self);
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
int32_t AITaskParams_t_GetAnimWaitMode_004278D0(AITaskParams_t* self);
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427A70 void(ecx,s0)
void AITaskParams_t_SetReplyTask_00427A70(AITaskParams_t* self, AITask_t* task);

// Speech requests and tasks
// @abi 0x004179C6 eax(ecx)
AITaskParams_t* AISpeechRequest_t_GetParams_004179C6(AISpeechRequest_t* self);
// @abi 0x007AE9A0 eax(ecx,s0)
int32_t AISpeechRequest_t_PopTask_007AE9A0(AISpeechRequest_t* self, AITask_t** outTask);
word_t AITask_t_GetSourceId_0041D310(AITask_t* self);
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);

// Sequences
// @abi 0x007B7F40 void(ecx,s0,s1,s2)
void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(cAI_PerformTaskQueue_t* self, int32_t taskId, int32_t entryType,
                                                    AITaskParams_t* instruction);
// @abi 0x00438E30 void(ecx,s0)
void cAI_PerformTaskQueue_t_Cancel_00438E30(cAI_PerformTaskQueue_t* self, int32_t taskId);
// @abi 0x00435640 void(ecx)
void cAI_PerformSequence_t_Construct_00435640(cAI_PerformSequence_t* self);
// @abi 0x0044BB10 void(ecx,s0,s1,s2)
void cAI_PerformSequence_t_CreateQueue_0044BB10(cAI_PerformSequence_t* self, cAI_PerformTaskAction* actionTask,
                                                cAI_PerformTaskAnim* animTask, cAI_PerformTaskAudio* audioTask);
// @abi 0x004AAE00 void(ecx)
void cAI_PerformSequence_t_DestroyQueue_004AAE00(cAI_PerformSequence_t* self);
// @abi 0x007B5D50 void(ecx,s0)
void cAI_PerformSequence_t_AddFollowPath_007B5D50(cAI_PerformSequence_t* self, AITaskParams_t* source);
word_t cAI_PerformSequence_t_AddAction00_004356E0(cAI_PerformSequence_t* self, word_t source);
// @abi 0x004356D0 eax(s0)
cAI_CommsModule* cAI_PerformSequence_t_SelectComms_004356D0(AISpeechRequest_t* request);
// @abi 0x0046D990 void(ecx,s0,s1)
void cAI_PerformSequence_t_AddCommsModule_0046D990(cAI_PerformSequence_t* self, cAI_CommsModule* module,
                                                   AISpeechRequest_t* request);
// @abi 0x00436480 void(ecx,s0,s1)
void cAI_PerformSequence_t_AddTaskInstructions_00436480(cAI_PerformSequence_t* self, int32_t taskType,
                                                        AITaskParams_t* params);
// @abi 0x007B66D0 void(ecx,s0)
void cAI_PerformSequence_t_AddCommsInstructions_007B66D0(cAI_PerformSequence_t* self, AISpeechRequest_t* request);

// Animation player
void cAI_AnimPlayer_t_Reset_00436750(cAI_AnimPlayer_t* self);
word_t cAI_AnimPlayer_t_ClearCurrent_00436B10(cAI_AnimPlayer_t* self);
void cAI_AnimPlayer_t_Shutdown_00436CC0(cAI_AnimPlayer_t* self);
// @abi 0x00436910 void(ecx,s0)
void cAI_AnimPlayer_t_Stop_00436910(cAI_AnimPlayer_t* self, int32_t finished);
// @abi 0x00436CD0 eax(ecx,s0,s1)
int32_t cAI_AnimPlayer_t_PlayUpperBodyAnim_00436CD0(cAI_AnimPlayer_t* self, AITaskParams_t* instruction,
                                                    float* outLength);
// @abi 0x00436F30 eax(ecx,s0,s1)
int32_t cAI_AnimPlayer_t_PlayFullBodyAnim_00436F30(cAI_AnimPlayer_t* self, AITaskParams_t* instruction,
                                                   float* outLength);

// Entities
// @abi 0x0042C222 eax(ecx,s0)
CAutoPed* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
word_t cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, uint8_t* entity);
// @abi 0x00420470 eax(ecx)
void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x004F8A00 eax(ecx)
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
// @abi 0x00474020 eax(ecx)
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
// @abi 0x0051CD20 eax(ecx)
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
word_t Sub_0051D230(CAutoPed* self);
// @abi 0x0051EC10 void(ecx,s0)
void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
}

// Sequence: action instructions ------------------------------------------------------------------
//
// Each of these makes one instruction from the parameters of a task and puts it in the queue. The
// number given to CreateInstruction is a line of the original source file.

// Action 0A: takes over the target.
// @fn 0x007B5E00 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction0A_007B5E00(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(959);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_0C);
    AITaskParams_t_CopyCommon_007AEF30(instruction, source);
    ActionOf(instruction) = 0x0A;
    AITaskParams_t_SetTarget_004273A0(instruction, AITaskParams_t_GetTarget_00427400(source));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ACTION, instruction);
}

// Action 06: takes over the target, the radius and the duration.
// @fn 0x00435930 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction06_00435930(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(905);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_08);
    AITaskParams_t_CopyCommon_007AEF30(instruction, source);
    ActionOf(instruction) = 0x06;
    AITaskParams_t_SetTarget_004273A0(instruction, AITaskParams_t_GetTarget_00427400(source));
    AITaskParams_t_SetRadius_00427DB0(instruction, AITaskParams_t_GetRadius_00427E50(source));
    AITaskParams_t_SetDuration_00427C80(instruction, AITaskParams_t_GetDuration_00427D30(source));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ACTION, instruction);
}

// Action 0F: takes over the target, the radius and the node.
// @fn 0x00435C40 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction0F_00435C40(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(1046);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_0D);
    AITaskParams_t_CopyCommon_007AEF30(instruction, source);
    ActionOf(instruction) = 0x0F;
    AITaskParams_t_SetTarget_004273A0(instruction, AITaskParams_t_GetTarget_00427400(source));
    AITaskParams_t_SetRadius_00427DB0(instruction, AITaskParams_t_GetRadius_00427E50(source));
    AITaskParams_t_SetNode_004272B0(instruction, AITaskParams_t_GetNode_00427330(source));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ACTION, instruction);
}

// Action 11: takes over the target and the radius, and the node and position when there is a node.
// @fn 0x00435D20 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction11_00435D20(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(1084);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_0D);
    AITaskParams_t_CopyCommon_007AEF30(instruction, source);
    ActionOf(instruction) = 0x11;
    void* node = AITaskParams_t_GetNode_00427330(source);
    if (node) {
        AITaskParams_t_SetNode_004272B0(instruction, node);
        if (AITaskParams_t_GetPosition_00427510(source)) {
            AITaskParams_t_SetPosition_00427460(instruction, AITaskParams_t_GetPosition_00427510(source));
        }
    }
    AITaskParams_t_SetTarget_004273A0(instruction, AITaskParams_t_GetTarget_00427400(source));
    AITaskParams_t_SetRadius_00427DB0(instruction, AITaskParams_t_GetRadius_00427E50(source));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ACTION, instruction);
}

// Action 12: takes over the node, both positions and the radius.
// @fn 0x00435DB0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddAction12_00435DB0(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(1115);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_0D);
    AITaskParams_t_CopyCommon_007AEF30(instruction, source);
    ActionOf(instruction) = 0x12;
    AITaskParams_t_SetNode_004272B0(instruction, AITaskParams_t_GetNode_00427330(source));
    AITaskParams_t_SetPosition_00427460(instruction, AITaskParams_t_GetPosition_00427510(source));
    AITaskParams_t_SetSecondPosition_00427570(instruction, AITaskParams_t_GetSecondPosition_004275D0(source));
    AITaskParams_t_SetRadius_00427DB0(instruction, AITaskParams_t_GetRadius_00427E50(source));
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ACTION, instruction);
}

// Action 03: goes to a position. Parameters without goto data of their own still give the node and
// the move speed.
// @fn 0x004357B0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddGotoPosition_004357B0(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(831);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_GOTO);
    AITaskParams_t_CopyCommon_007AEF30(instruction, source);
    AT(int32_t, instruction, 0x60) = AT(int32_t, source, 0x60);
    ActionOf(instruction) = 0x03;
    if (!AITaskParams_t_CopyMoveData_004284B0(instruction, source)) {
        AITaskParams_t_CopyNodeAndMoveSpeed_004286E0(instruction, source);
    }
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ACTION, instruction);
}

// @fn 0x0042E480 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddGotoThenFollowPath_0042E480(cAI_PerformSequence_t* self,
                                                                     AITaskParams_t* source)
{
    cAI_PerformSequence_t_AddGotoPosition_004357B0(self, source);
    cAI_PerformSequence_t_AddFollowPath_007B5D50(self, source);
}

// @fn 0x004743C0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddGotoThenAction00_004743C0(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    cAI_PerformSequence_t_AddGotoPosition_004357B0(self, source);
    cAI_PerformSequence_t_AddAction00_004356E0(self, (word_t)source);
}

// @fn 0x004D0F60 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddGotoThenAction0A_004D0F60(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    cAI_PerformSequence_t_AddGotoPosition_004357B0(self, source);
    cAI_PerformSequence_t_AddAction0A_007B5E00(self, source);
}

// Sequence: speech -------------------------------------------------------------------------------

// Queues the animation of a speech request. The animation data moves out of the request.
// @fn 0x007B6270 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddCommsAnim_007B6270(cAI_PerformSequence_t* self, AISpeechRequest_t* request)
{
    AITaskParams_t* source = AISpeechRequest_t_GetParams_004179C6(request);
    AITaskParams_t* instruction = CreateInstruction_00428030(1272);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(instruction, AITaskParams_t_GetAnimPurpose_00427870(source));
    AITaskParams_t_SetAnimWaitMode_004278B0(instruction, AITaskParams_t_GetAnimWaitMode_004278D0(source));
    AITaskParams_t_MoveAnimData_007AF030(instruction, source);
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ANIM, instruction);
}

// Marks the start of a speech in the queue. The request is not used.
// @fn 0x007B6370 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddCommsStart_007B6370(cAI_PerformSequence_t* self, AISpeechRequest_t* /*request*/)
{
    AITaskParams_t* instruction = CreateInstruction_00428030(1309);
    AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_COMMS_START);
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_COMMS_START, instruction);
}

// Queues the tasks that wait in the speech request, one instruction each.
// @fn 0x007B6550 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddCommsReplies_007B6550(cAI_PerformSequence_t* self, AISpeechRequest_t* request)
{
    AITask_t* task = nullptr;
    while (AISpeechRequest_t_PopTask_007AE9A0(request, &task)) {
        AITaskParams_t* instruction = CreateInstruction_00428030(1438);
        AITaskParams_t_Init_0045C990(instruction, INSTRUCTION_REPLY);
        AITaskParams_t_SetReplyTask_00427A70(instruction, task);
        cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_REPLY, instruction);
    }
}

// Marks the end of a speech in the queue.
// @fn 0x004024C0 void(ecx)
extern "C" void cAI_PerformSequence_t_AddCommsEnd_004024C0(cAI_PerformSequence_t* self)
{
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_COMMS_END, nullptr);
}

// Picks a comms module that suits the request and queues its instructions.
// @fn 0x007B6690 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddSelectedComms_007B6690(cAI_PerformSequence_t* self, AISpeechRequest_t* request)
{
    cAI_CommsModule* module = cAI_PerformSequence_t_SelectComms_004356D0(request);
    cAI_PerformSequence_t_AddCommsModule_0046D990(self, module, request);
}

// Sequence: life and start of tasks --------------------------------------------------------------

// @fn 0x007B6630 void(ecx,s0,s1,s2,s3,s4)
extern "C" void cAI_PerformSequence_t_Initialise_007B6630(cAI_PerformSequence_t* self, cAI_PerformManager_t* manager,
                                                          AIEntity_t* owner, cAI_PerformTaskAction* actionTask,
                                                          cAI_PerformTaskAnim* animTask,
                                                          cAI_PerformTaskAudio* audioTask)
{
    cAI_PerformSequence_t_Construct_00435640(self);
    self->owner = owner;
    self->manager = manager;
    cAI_PerformSequence_t_CreateQueue_0044BB10(self, actionTask, animTask, audioTask);
    self->initialised = 1;
}

// @fn 0x004362D0 void(ecx)
extern "C" void cAI_PerformSequence_t_Shutdown_004362D0(cAI_PerformSequence_t* self)
{
    cAI_PerformSequence_t_DestroyQueue_004AAE00(self);
    self->initialised = 0;
}

// @fn 0x00436470 void(ecx)
extern "C" void cAI_PerformSequence_t_ShutdownIfInitialised_00436470(cAI_PerformSequence_t* self)
{
    if (self->initialised) {
        cAI_PerformSequence_t_Shutdown_004362D0(self);
    }
}

// Starts a task, cancelling the one that was running. Frees the parameters.
// @fn 0x007B68B0 void(ecx,s0,s1,s2)
extern "C" void cAI_PerformSequence_t_StartTask_007B68B0(cAI_PerformSequence_t* self, int32_t taskId, int32_t taskType,
                                                         AITaskParams_t* params)
{
    if (self->taskType != kTaskTypeNone) {
        cAI_PerformTaskQueue_t_Cancel_00438E30(self->queue, self->taskId);
    }
    self->taskId = taskId;
    self->taskType = taskType;
    cAI_PerformSequence_t_AddTaskInstructions_00436480(self, taskType, params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// @fn 0x00489DA0 void(ecx,s0,s1)
extern "C" void cAI_PerformSequence_t_StartComms_00489DA0(cAI_PerformSequence_t* self, int32_t taskId,
                                                          AISpeechRequest_t* request)
{
    self->taskType = kTaskTypeComms;
    self->taskId = taskId;
    cAI_PerformSequence_t_AddCommsInstructions_007B66D0(self, request);
}

// Animation player: state ------------------------------------------------------------------------

// Forgets the current animation and frees the instruction kept for it.
// @fn 0x0044DA30 void(s0)
extern "C" void cAI_AnimPlayer_t_ResetState_0044DA30(AnimState* state)
{
    if (state->active) {
        AITaskParams_t* instruction = state->instruction;
        if (instruction) {
            AITaskParams_t_Destroy_00428850(instruction);
            DeleteAITaskParams_007AAFF0(instruction);
        }
    }
    state->active = 0;
    state->playing = 0;
    state->instruction = nullptr;
    state->unk_10 = 0;
    state->scripted = 0;
    state->endTime = 0;
    state->finished = 0;
    state->animId = kNoAnim;
    state->purpose = kPurposeNone;
}

// @fn 0x00421450 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_Initialise_00421450(cAI_AnimPlayer_t* self, AIEntity_t* owner)
{
    cAI_AnimPlayer_t_Reset_00436750(self);
    self->owner = owner;
    self->active = 0;
    cAI_AnimPlayer_t_ClearCurrent_00436B10(self);
    self->initialised = 1;
}

// @fn 0x004371B0 void(ecx)
extern "C" void cAI_AnimPlayer_t_ShutdownIfInitialised_004371B0(cAI_AnimPlayer_t* self)
{
    if (self->initialised) {
        cAI_AnimPlayer_t_Shutdown_00436CC0(self);
    }
}

// Ends the current animation once it reported its end or its time is over. Returns 1 when it ended.
// @fn 0x007B6BF0 eax(ecx)
extern "C" int32_t cAI_AnimPlayer_t_Update_007B6BF0(cAI_AnimPlayer_t* self)
{
    AnimState* state = StateOf(self);
    if (!state->active || !state->playing) {
        return 0;
    }
    if (state->finished) {
        cAI_AnimPlayer_t_ResetState_0044DA30(state);
        return 1;
    }
    if (state->endTime == kEndless) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t ended = cGEN_Timer_t_HasPassed_00569AB0(state->endTime);
    if (ended) {
        cAI_AnimPlayer_t_Stop_00436910(self, 1);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return ended ? 1 : 0;
}

// Animation player: choosing an animation --------------------------------------------------------

// Random animation id from first to last, but not the previous one (negative: any will do).
// While an animation is active its id is returned instead.
// @fn 0x007B69F0 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(cAI_AnimPlayer_t* self, int32_t first, int32_t last,
                                                              int32_t previous)
{
    if (self->active) {
        return self->animId;
    }
    if (first == last) {
        return first;
    }
    uint32_t count = (uint32_t)(last - first + 1);
    int32_t animId;
    do {
        animId = (int32_t)((uint32_t)Random_00401000() % count) + first;
    } while (previous >= 0 && animId == previous);
    return animId;
}

// Whether the owner holds a two-handed gun, which has its own set of animations.
// @fn 0x004368D0 eax(ecx)
extern "C" int32_t cAI_AnimPlayer_t_IsOwnerFlagged_004368D0(cAI_AnimPlayer_t* self)
{
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);
    if (!ped) {
        return 0;
    }
    return CPed_IsHoldingTwoHandedGun_004F8A00((CPed*)ped);
}

// Idle animation for the upper body, 0 for none: not while a timed condition is active, nor with a
// weapon other than a melee weapon drawn. The original does not check that the owner was found.
// @fn 0x007B6E70 eax(ecx)
extern "C" int32_t cAI_AnimPlayer_t_ChooseIdleAnim_007B6E70(cAI_AnimPlayer_t* self)
{
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);
    PedCondition_t* condition = AT(PedCondition_t*, ped, 0xF50);
    if (condition && PedCondition_t_IsTimedStateActive_00474020(condition)) {
        return 0;
    }
    CCombat_t* combat = AT(CCombat_t*, ped, 0xF4C);
    // 1EC: weapon drawn, see AIEntity_t_SetWeaponDrawn.
    if (!CCombat_t_HasMeleeWeapon_00496050(combat) && AT(int32_t, combat, 0x1EC) != 0) {
        return 0;
    }
    int32_t previous = AT(int32_t, self, 0x2C);
    if (cAI_AnimPlayer_t_IsOwnerFlagged_004368D0(self)) {
        return cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x1AD, 0x1AF, previous);
    }
    return cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x1A9, 0x1AC, previous);
}

// Animation 19A, or 19B with a two-handed gun.
// @fn 0x007B6F80 eax(ecx)
extern "C" int32_t cAI_AnimPlayer_t_ChooseAnim19A_007B6F80(cAI_AnimPlayer_t* self)
{
    cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);  // result not used
    if (cAI_AnimPlayer_t_IsOwnerFlagged_004368D0(self)) {
        return cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x19B, 0x19B, kNoAnim);
    }
    return cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x19A, 0x19A, kNoAnim);
}

// Animation player: playing ----------------------------------------------------------------------

// Plays "no animation": active at once, and over at the next update.
// @fn 0x007B6940 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_StartEmptyAnim_007B6940(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    int32_t purpose = AITaskParams_t_GetAnimPurpose_00427870(instruction);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (purpose == kPurposeNone) {
        AnimState* state = StateOf(self);
        state->active = 1;
        state->playing = 1;
        state->instruction = nullptr;
        state->unk_10 = 0;
        state->scripted = 0;
        state->purpose = purpose;
        state->endTime = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Upper body animation that ends after its own length.
// @fn 0x004371C0 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_PlayUpperBodyTimed_004371C0(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    float length = 0.0f;  // seconds
    if (!cAI_AnimPlayer_t_PlayUpperBodyAnim_00436CD0(self, instruction, &length)) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t now = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
    self->endTime = now - (uint32_t)(int64_t)((double)length * -1000.0);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Upper body animation of a script: ends after the loop time (in ms) if the script gave one, else
// after its own length.
// @fn 0x00437240 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_PlayUpperBodyScripted_00437240(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    float length = 0.0f;  // seconds
    if (!cAI_AnimPlayer_t_PlayUpperBodyAnim_00436CD0(self, instruction, &length)) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    AIAnimData_t* data = AITaskParams_t_GetAnimData_00428060(instruction);
    float durationMs = data->hasLoopTime ? data->loopTime : (float)((double)length * 1000.0);
    uint32_t now = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
    self->endTime = now + (uint32_t)(int64_t)durationMs;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Full body animation that ends after its own length.
// @fn 0x004372D0 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_PlayFullBodyTimed_004372D0(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    float length = 0.0f;  // seconds
    if (!cAI_AnimPlayer_t_PlayFullBodyAnim_00436F30(self, instruction, &length)) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t now = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
    self->endTime = now - (uint32_t)(int64_t)((double)length * -1000.0);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Full body animation that ends after the duration in the instruction.
// @fn 0x007B7010 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_PlayFullBodyForTime_007B7010(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    float length;  // not used; the original has it written over its own argument
    if (!cAI_AnimPlayer_t_PlayFullBodyAnim_00436F30(self, instruction, &length)) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t duration = AITaskParams_t_GetDuration_00427D30(instruction);
    self->endTime = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(duration);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Full body animation of a script: like the upper body one, but more than 50000 seconds is endless.
// @fn 0x004373A0 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_PlayFullBodyScripted_004373A0(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    float length = 0.0f;  // seconds
    if (!cAI_AnimPlayer_t_PlayFullBodyAnim_00436F30(self, instruction, &length)) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    AIAnimData_t* data = AITaskParams_t_GetAnimData_00428060(instruction);
    float durationMs = data->hasLoopTime ? data->loopTime : (float)((double)length * 1000.0);
    uint32_t endTime = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + (uint32_t)(int64_t)durationMs;
    if (durationMs > 50000000.0f) {
        endTime = kEndless;
    }
    self->endTime = endTime;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Plays the animation of an instruction in the way its purpose asks for. Always returns 1.
// @fn 0x00437450 eax(ecx,s0)
extern "C" int32_t cAI_AnimPlayer_t_Play_00437450(cAI_AnimPlayer_t* self, AITaskParams_t* instruction)
{
    switch (AITaskParams_t_GetAnimPurpose_00427870(instruction)) {
    case 0x00:
    case 0x05:
    case 0x0C:
    case 0x0E:
    case 0x0F:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
        cAI_AnimPlayer_t_PlayUpperBodyTimed_004371C0(self, instruction);
        break;
    case 0x01:
    case 0x02:
    case 0x03:
    case 0x04:
    case 0x06:
    case 0x07:
    case 0x0A:
    case 0x0B:
    case 0x0D:
        cAI_AnimPlayer_t_PlayFullBodyTimed_004372D0(self, instruction);
        break;
    case 0x08:
    case 0x09:
        cAI_AnimPlayer_t_PlayFullBodyForTime_007B7010(self, instruction);
        break;
    case kPurposeScripted:
        if (AITaskParams_t_GetAnimData_00428060(instruction)->isActionAnim) {
            cAI_AnimPlayer_t_PlayFullBodyScripted_004373A0(self, instruction);
        } else {
            cAI_AnimPlayer_t_PlayUpperBodyScripted_00437240(self, instruction);
        }
        break;
    case kPurposeNone:
        cAI_AnimPlayer_t_StartEmptyAnim_007B6940(self, instruction);
        break;
    }
    return 1;
}

// Tries again to start an animation that could not start when it was asked for.
// @fn 0x0041E610 void(ecx)
extern "C" void cAI_AnimPlayer_t_PlayPending_0041E610(cAI_AnimPlayer_t* self)
{
    if (self->active && !StateOf(self)->playing) {
        cAI_AnimPlayer_t_Play_00437450(self, self->instruction);
    }
}

// AI entity requests -----------------------------------------------------------------------------

// @fn 0x00437590 eax(ecx)
extern "C" int32_t AIEntity_t_IsCrouchRequested_00437590(AIEntity_t* self)
{
    return AT(int32_t, self, 0x204) != 0 || self->crouchOverride != 0;
}

// @fn 0x004375B0 eax(ecx)
extern "C" int32_t AIEntity_t_IsWeaponDrawnRequested_004375B0(AIEntity_t* self)
{
    return AT(int32_t, self, 0x20C) != 0 || self->weaponDrawnOverride != 0;
}

// Action performer -------------------------------------------------------------------------------

// Action 00: stands still, unless the character is busy using something. Always returns 1.
// @fn 0x00447D20 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformStand_00447D20(cAI_ActionPerformer_t* self,
                                                               AITaskParams_t* /*instruction*/)
{
    AIEntity_t* owner = self->owner;
    if (!owner->useActActive) {
        CAutoPed* ped = (CAutoPed*)AIEntity_t_GetEntity_00420470(owner);
        if (ped) {
            CAutoPed_StopAct_0051CD20(ped);
        }
    }
    return 1;
}

// Whether the character failed to do an action: it is gone, or its movement reports a failure.
// Actions 00 and 0C cannot fail.
// @fn 0x007B70E0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_HasActionFailed_007B70E0(cAI_ActionPerformer_t* self, int32_t action)
{
    AIEntity_t* owner = self->owner;
    if (owner->useActActive || action == 0x00 || action == 0x0C) {
        return 0;
    }
    CAutoPed* ped = (CAutoPed*)AIEntity_t_GetEntity_00420470(owner);
    if (ped && !Sub_0051D230(ped)) {
        return 0;
    }
    return 1;
}

// Gives the character the target of an instruction, and its AI side too.
// @fn 0x007B7140 void(ecx,s0)
extern "C" void cAI_ActionPerformer_t_UpdateTarget_007B7140(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive) {
        return;
    }
    // The linker merged the getters of the instruction's words 10 and 14 with those of AITask_t.
    CAutoPed* target = (CAutoPed*)AITask_t_GetSourceId_0041D310((AITask_t*)instruction);
    AITask_t_GetTargetId_0041D300((AITask_t*)instruction);  // result not used
    CAutoPed* ped = (CAutoPed*)AIEntity_t_GetEntity_00420470(self->owner);
    if (!ped) {
        return;
    }
    CAutoPed_SetTarget_0051EC10(ped, target);
    AIEntity_t* aiEntity =
        (AIEntity_t*)cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, (uint8_t*)ped);
    if (aiEntity) {
        AT(CAutoPed*, aiEntity, 0x1C0) = target;
    }
}
