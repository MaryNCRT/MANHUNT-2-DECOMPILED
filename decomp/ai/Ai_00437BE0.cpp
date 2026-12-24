// Carrying out AI instructions: the character actions of cAI_ActionPerformer_t, the queue and manager
// that hand instructions to the action, anim and audio tasks, one speaker's request for a speech slot,
// and the helpers of aAI_Controller that send speech, commands and reactions for a pack member.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIAnimData_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AISpeech_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformQueueEntry_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    SECTOR_NONE = -1,        // CEntity::sectorId

    ENTRY_ACTION = 0,        // cAI_PerformQueueEntry_t::type
    ENTRY_REPLY = 5,         // reports the outcome of a task to the AI entity (?)
    ENTRY_TYPE_NONE = 6,

    ENTRY_DONE = 3,          // cAI_PerformQueueEntry_t::state
    ENTRY_CANCELLED = 4,     // a reply that was taken back (004355B0)
    ENTRY_STATE_NONE = 5,

    COMMS_SCRIPT_ANIM = 0xA,  // AISpeechRequest_t::priority of an animation asked for by the script
    COMMS_SPEAK = 6,

    COMMAND_GOTO = 5,        // AITaskParams_t::type
    COMMAND_SPEAK = 0xE,
    COMMAND_REPORT_CONTACT = 0x14,

    SPEECH_PRIORITY_NONE = 9,

    SLOT_RUNNING = 2,        // AIControllerSlot_t::status
    REACTION_IDLE_ANIM = 4,  // aAI_Controller::reactionType
    REACTION_NONE = 7,
    GESTURE_NONE = 8,        // "no next gesture" for SetGesture
    NOTICE_RANGE_IDLE_ANIM = 4,
    NUM_NOTICE_RANGES = 5,
    MIN_NOTICE_DELAY = 2,    // seconds

    RELATIVE_PED_FACES_TARGET = 0x200000,  // CRelativePerception_t::flags
};

struct cAI_IdentifierManager_t;
struct cAI_LeaderMemoryManager_t;
struct cAI_Manager_t;
struct cAI_UniqueIdManager_t;
struct cAudioManager;

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint8_t g_AudioManager_006EE908[];

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x00416420 eax(s0,s1,s2:b)
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x00419B70 eax(s0)
GraphNode_t* Graph_FindNearestNode_00419B70(const void* position);
// @abi 0x00537130 eax(s0)
EnvironmentalExecution* EnvironmentalExecution_FindByNavNode_00537130(void* navNode);
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
// @abi 0x004A6E70 eax(ecx,s0)
void* CRelativePerception_t_CRelativePerceptionPed_004A6E70(CRelativePerception_t* self, void* ped);
// @abi 0x004A7510 eax(ecx)
int32_t CRelativePerception_t_Update_004A7510(CRelativePerception_t* self);
// @abi 0x004BCA80 eax(ecx,s0,s1:w)
int32_t cAudioManager_IsSpeechContextAudible_004BCA80(cAudioManager* self, void* entity, uint16_t context);

// @abi 0x0041D2A0 void(ecx)
void AITask_t_Shutdown_0041D2A0(AITask_t* self);
// @abi 0x0041D300 eax(ecx)
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);
// @abi 0x0041D310 eax(ecx)
word_t AITask_t_GetSourceId_0041D310(AITask_t* self);
// @abi 0x0053AC60 eax(ecx)
word_t MemoryBufferedStream_GetSize_0053AC60(AITask_t* self);
// The word at +4 of a task or of a speech request.
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(void* taskOrRequest);
// The word at +C: the priority of a speech request, the entity id of a task.
// @abi 0x00426330 eax(ecx)
word_t AISpeechRequest_t_GetPriority_00426330(void* requestOrTask);
// @abi 0x0045E340 void(s0)
void DeleteAITask_0045E340(AITask_t* task);

// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x00417930 void(ecx,s0,s1,s2)
void AIEntity_t_ReportTaskComplete_00417930(AIEntity_t* self, int32_t taskId, int32_t memberId, int32_t sourceId);
// @abi 0x00420470 eax(ecx)
void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004207B0 void(ecx,s0)
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
// @abi 0x00420A80 void(ecx,s0)
void AIEntity_t_StartPerformRequest_00420A80(AIEntity_t* self, AITask_t* task);
// @abi 0x004211C0 st0(ecx)
float AIEntity_t_GetDistanceOverride_004211C0(AIEntity_t* self);
// @abi 0x00422A00 st0(ecx,s0)
float AIEntity_t_GetAngleToPosition_00422A00(AIEntity_t* self, const void* position);
// @abi 0x00422C64 eax(s0)
int32_t IsEntitySpeaking_00422C64(int32_t entityId);
// @abi 0x00422D30 void(ecx,s0)
void AIEntity_t_RemoveSpeechRequestByIdAlways_00422D30(AIEntity_t* self, word_t requestId);
// @abi 0x00438800 void(ecx,s0)
void AIEntity_t_RemoveSpeechRequestById_00438800(AIEntity_t* self, int32_t requestId);
// @abi 0x007ACE00 void(ecx,s0,s1,s2)
void AIEntity_t_ReportTaskCancelled_007ACE00(AIEntity_t* self, int32_t taskId, int32_t memberId, int32_t sourceId);
// @abi 0x007ADFA0 void(ecx,s0,s1)
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CAutoPed* ped);
// @abi 0x004351A0 eax(ecx)
word_t cAI_UniqueIdManager_t_NewId_004351A0(cAI_UniqueIdManager_t* self);
// @abi 0x00433C80 void(ecx,s0,s1,s2,s3:b)
void cAI_Manager_t_SetGesture_00433C80(cAI_Manager_t* self, int32_t entityId, int32_t taskId, int32_t type,
                                       uint8_t nextType);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                          int32_t enemyId, AITaskParams_t* report);

// @abi 0x004902B0 eax()
AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x004179C6 eax(ecx)
AITaskParams_t* AISpeechRequest_t_GetParams_004179C6(AISpeechRequest_t* self);
// @abi 0x00425F20 void(ecx,s0,s1)
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, word_t speakerId, word_t priority);
// @abi 0x00425FD0 void(ecx,s0)
void AISpeechRequest_t_SetHandle_00425FD0(AISpeechRequest_t* self, word_t handle);
// @abi 0x00426020 void(ecx,s0)
void AISpeechRequest_t_SetParams_00426020(AISpeechRequest_t* self, AITaskParams_t* params);
// @abi 0x004260C0 void(ecx,s0)
void AISpeechRequest_t_AddListener_004260C0(AISpeechRequest_t* self, word_t listenerId);
// @abi 0x0046BB20 eax(ecx)
word_t Sub_0046BB20(AISpeechRequest_t* self);
// @abi 0x005DF380 eax(ecx,s0)
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, word_t speechType);
// @abi 0x005DF390 eax(ecx,s0)
word_t CEScriptManager_SetOnStartStunned_005DF390(AISpeechRequest_t* self, word_t uniqueId);
// @abi 0x007AE9A0 eax(ecx,s0)
int32_t AISpeechRequest_t_PopTask_007AE9A0(AISpeechRequest_t* self, AITask_t** outTask);

// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(word_t type);
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
// @abi 0x007AAFF0 void(s0)
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427400 eax(ecx)
void* AITaskParams_t_GetTarget_00427400(AITaskParams_t* self);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427690 eax(ecx)
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x004277C0 eax(ecx)
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00427980 void(ecx,s0)
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x00427AA0 eax(ecx)
AITask_t* AITaskParams_t_GetReplyTask_00427AA0(AITaskParams_t* self);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427D30 eax(ecx)
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x00427E50 st0(ecx)
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x00427F10 void(ecx,s0)
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
// @abi 0x00428060 eax(ecx)
void* AITaskParams_t_GetAnimData_00428060(AITaskParams_t* self);
// @abi 0x0044F330 eax(ecx)
void* AITaskParams_t_GetPath_0044F330(AITaskParams_t* self);

// @abi 0x004C66C0 void(s0)
void SyncIdleMovement_004C66C0(CAutoPed* ped);
// @abi 0x0051CDC0 eax(ecx,s0)
int32_t CAutoPed_StartAct2_0051CDC0(CAutoPed* self, CAutoPed* target);
// @abi 0x0051CE50 eax(ecx,s0)
int32_t CAutoPed_StartActB_0051CE50(CAutoPed* self, word_t unused);
// @abi 0x0051CED0 eax(ecx,s0,s1)
int32_t CAutoPed_StartPatrol_0051CED0(CAutoPed* self, void* path, int32_t forward);
// @abi 0x0051CF20 eax(ecx,s0,s1)
int32_t CAutoPed_StartPatrolActE_0051CF20(CAutoPed* self, void* path, int32_t forward);
// @abi 0x0051D0E0 eax(ecx,s0)
int32_t CAutoPed_StartAct16_0051D0E0(CAutoPed* self, void* node);
// Not 0 when the character could not start what it was told to do (?)
// @abi 0x0051D230 eax(ecx)
word_t Sub_0051D230(CAutoPed* self);
// @abi 0x0051E6F0 void(ecx,s0)
void CAutoPed_SetHideActParam_0051E6F0(CAutoPed* self, float distance);
// @abi 0x0051E7B0 void(ecx,s0)
void Sub_0051E7B0(CAutoPed* self, word_t unused);
// @abi 0x0051F1C0 eax(ecx,s0)
int32_t CAutoPed_StartActHide_0051F1C0(CAutoPed* self, CAutoPed* target);
// @abi 0x0051F3A0 eax(ecx,s0)
int32_t CAutoPed_StartActGunCombat1_0051F3A0(CAutoPed* self, CAutoPed* target);
// @abi 0x0051F400 eax(ecx,s0,s1,s2)
int32_t CAutoPed_StartActGunCoverCombatA_0051F400(CAutoPed* self, CAutoPed* target, void* node, float maxDistance);

// @abi 0x007B7330 void(ecx,s0)
void cAI_ActionPerformer_t_SetMoveSpeed_007B7330(cAI_ActionPerformer_t* self, int32_t speed);
// @abi 0x00438480 void(ecx)
void cAI_ActionPerformer_t_CopyIdleNodes_00438480(cAI_ActionPerformer_t* self);
// @abi 0x00459DE0 void(ecx)
void cAI_ActionPerformer_t_ApplyPathNodes_00459DE0(cAI_ActionPerformer_t* self);
// @abi 0x00465EB0 void(ecx,s0)
void cAI_ActionPerformer_t_CopyPath_00465EB0(cAI_ActionPerformer_t* self, CGraphPath* source);
// @abi 0x00447D20 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformStand_00447D20(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x004105B0 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformStop_004105B0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00437940 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformGotoPosition_00437940(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x007B7400 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction04_007B7400(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00437AD0 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction05_00437AD0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00437B40 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction06_00437B40(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00437C80 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction08_00437C80(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x004996C0 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction0A_004996C0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x007B7880 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction0D_007B7880(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00451180 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction0E_00451180(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x0043ED90 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction10_0043ED90(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x004380D0 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction11_004380D0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);
// @abi 0x00438170 eax(ecx,s0)
int32_t cAI_ActionPerformer_t_PerformAction12_00438170(cAI_ActionPerformer_t* self, AITaskParams_t* instruction);

// @abi 0x007B8A9C eax(s0)
int32_t cAI_PerformTaskAction_CanPerform_007B8A9C(AITaskParams_t* instruction);
// @abi 0x0042F8C0 void(ecx,s0)
void cAI_PerformTaskAction_FinishStart_0042F8C0(cAI_PerformTaskAction* self, AITaskParams_t* instruction);
// @abi 0x00435430 void(ecx)
void aAI_PerformTask_ClearActiveQueue_00435430(aAI_PerformTask* self);
// @abi 0x004354F0 eax(ecx)
word_t aAI_PerformTask_FailTask_004354F0(aAI_PerformTask* self);
// @abi 0x004271E0 eax(ecx)
word_t Sub_004271E0(aAI_PerformTask* self);

// @abi 0x00438770 void(ecx,s0)
void cAI_PerformTaskQueue_t_ClearEntry_00438770(cAI_PerformTaskQueue_t* self, uint32_t index);
// @abi 0x00438AC0 void(ecx)
void cAI_PerformTaskQueue_t_StopRunningEntries_00438AC0(cAI_PerformTaskQueue_t* self);
// @abi 0x007B7F0C eax(ecx,s0)
int32_t cAI_PerformTaskQueue_t_FindRunningEntry_007B7F0C(cAI_PerformTaskQueue_t* self, int32_t entryId);
// @abi 0x007B80C0 void(ecx)
void cAI_PerformTaskQueue_t_RemoveAllEntries_007B80C0(cAI_PerformTaskQueue_t* self);
// @abi 0x004355C0 eax(ecx,s0,s1)
int32_t cAI_PerformSequence_t_IsPlayingAnim_004355C0(cAI_PerformSequence_t* self, int32_t isActionAnim, int32_t animId);
// @abi 0x00453AF0 void(ecx,s0)
void cAI_PerformSequence_t_CancelTask_00453AF0(cAI_PerformSequence_t* self, int32_t taskId);
// @abi 0x00463D20 void(ecx,s0)
void cAI_PerformSequence_t_OnTaskCancelled_00463D20(cAI_PerformSequence_t* self, int32_t taskId);
// @abi 0x00439210 void(ecx)
void cAI_PerformManager_t_ReleaseAction_00439210(cAI_PerformManager_t* self);
// @abi 0x007B8360 eax(ecx,s0)
int32_t cAI_PerformManager_t_CancelPendingComms_007B8360(cAI_PerformManager_t* self, int32_t requestId);

// @abi 0x0043A410 eax(s0:w)
int32_t AISpeech_t_GetSpeechPriority_0043A410(uint16_t soundId);
// @abi 0x0043A4C0 eax(s0:w)
int32_t AISpeech_t_IsPriorityExempt_0043A4C0(uint16_t soundId);
// @abi 0x007B8C30 void(ecx,s0)
void AISpeech_t_FreeSlotsOfEntity_007B8C30(AISpeech_t* self, int32_t entityId);
// @abi 0x007B8FA0 eax(ecx,s0,s1)
int32_t AISpeech_t_ClaimSlot_007B8FA0(AISpeech_t* self, int32_t entityId, int32_t priority);

// @abi 0x0043B520 void(ecx,s0)
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
// @abi 0x0043B600 void(ecx,s0:b)
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B640 eax(ecx,s0:b)
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B7A0 void(ecx,s0:b,s1)
void aAI_Controller_SetReactionTaskId_0043B7A0(aAI_Controller* self, uint8_t slot, word_t taskId);
// @abi 0x0043B9D0 eax(ecx,s0:b)
word_t aAI_Controller_GetNoticedEntityId_0043B9D0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B9E0 void(ecx,s0:b,s1)
void aAI_Controller_SetNoticeRangeType_0043B9E0(aAI_Controller* self, uint8_t slot, word_t rangeType);
// @abi 0x0043BA00 eax(ecx,s0:b)
word_t aAI_Controller_GetNoticeRangeType_0043BA00(aAI_Controller* self, uint8_t slot);
// @abi 0x0043C500 eax(ecx)
int32_t aAI_Controller_GetIdleAnimId_0043C500(aAI_Controller* self);
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command,
                                          word_t commandId);
// @abi 0x007B98D0 void(ecx,s0:b)
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
// Sets reactionType to 7 (none).
// @abi 0x007D8F60 eax(esi)
word_t aAI_Controller_StartIdleAnim_Part_007D8F60(aAI_Controller* self);
}

namespace {

cAI_Manager_t* AiManager() { return (cAI_Manager_t*)g_AiManager_006E5F78; }

int32_t NewUniqueId()
{
    return (int32_t)cAI_UniqueIdManager_t_NewId_004351A0((cAI_UniqueIdManager_t*)g_AiUniqueIdManager_006E7250);
}

CAutoPed* PedOf(cAI_ActionPerformer_t* performer)
{
    return (CAutoPed*)AIEntity_t_GetEntity_00420470(performer->owner);
}

// Rows of the character's root matrix, four floats each.
const Vec4* PositionOf(const CAutoPed* ped) { return &AT(Vec4, AT(uint8_t*, ped->clump, 0), 0x70); }
const Vec4* DirectionOf(const CAutoPed* ped) { return &AT(Vec4, AT(uint8_t*, ped->clump, 0), 0x60); }

}  // namespace

// ---- cAI_ActionPerformer_t: 1 when the instruction is dealt with, 0 when it failed (00439B80 then fails the task) ----

// Action 7: hide from the target.
// @fn 0x00437BE0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction07_00437BE0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    CAutoPed* target = (CAutoPed*)AITaskParams_t_GetTarget_00427400(instruction);
    CAutoPed* ped = PedOf(self);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartActHide_0051F1C0(ped, target);
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(
        (cAI_IdentifierManager_t*)g_AiIdentifierManager_006E5968, ped);
    if (aiEntity) {
        float distance = AIEntity_t_GetDistanceOverride_004211C0(aiEntity);
        if (distance != -1.0f) {
            CAutoPed_SetHideActParam_0051E6F0(ped, distance);
        }
    }
    return Sub_0051D230(ped) == 0;
}

// Action 9: character action 2 on the target, at the instruction's speed.
// @fn 0x007B74D0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction09_007B74D0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    CAutoPed* target = (CAutoPed*)AITaskParams_t_GetTarget_00427400(instruction);
    CAutoPed* ped = PedOf(self);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartAct2_0051CDC0(ped, target);
    if (Sub_0051D230(ped) != 0) {
        return 0;
    }
    cAI_ActionPerformer_t_SetMoveSpeed_007B7330(self, AITaskParams_t_GetMoveSpeedKind_004277C0(instruction));
    return 1;
}

// Action 0B: character action 0x16 at the instruction's node. Nothing to do when the "reverse path"
// value is set.
// @fn 0x007B75E0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction0B_007B75E0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    if (AITaskParams_t_GetReversePath_00427690(instruction) != 0) {
        return 1;
    }
    void* node = AITaskParams_t_GetNode_00427330(instruction);
    int32_t duration = AITaskParams_t_GetDuration_00427D30(instruction);
    CAutoPed* ped = PedOf(self);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartAct16_0051D0E0(ped, node);
    Sub_0051E7B0(ped, duration);
    return Sub_0051D230(ped) == 0;
}

// Action 0C: character action 0xB.
// @fn 0x007B7730 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction0C_007B7730(cAI_ActionPerformer_t* self, AITaskParams_t* /*instruction*/)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    CAutoPed* ped = PedOf(self);
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    CAutoPed_StartActB_0051CE50(ped, 0);
    return Sub_0051D230(ped) == 0;
}

// Action 0F: fight the target with a gun; from cover near the instruction's node when it has a radius.
// Always counts as dealt with.
// @fn 0x00437FC0 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformAction0F_00437FC0(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    CAutoPed* target = (CAutoPed*)AITaskParams_t_GetTarget_00427400(instruction);
    float radius = AITaskParams_t_GetRadius_00427E50(instruction);
    bool useCover = radius > 0.0f;
    void* node = useCover ? AITaskParams_t_GetNode_00427330(instruction) : nullptr;
    CAutoPed* ped = PedOf(self);
    if (ped) {
        SyncIdleMovement_004C66C0(ped);
        if (useCover) {
            CAutoPed_StartActGunCoverCombatA_0051F400(ped, target, node, radius);
        } else {
            CAutoPed_StartActGunCombat1_0051F3A0(ped, target);
        }
    }
    return 1;
}

// Action 2: follow a copy of the instruction's path.
// @fn 0x007B7B20 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformFollowPath_007B7B20(cAI_ActionPerformer_t* self, AITaskParams_t* instruction)
{
    if (self->owner->useActActive != 0) {
        return 1;
    }
    CGraphPath* path = (CGraphPath*)AITaskParams_t_GetPath_0044F330(instruction);
    int32_t reversePath = AITaskParams_t_GetReversePath_00427690(instruction);
    cAI_ActionPerformer_t_CopyPath_00465EB0(self, path);
    CAutoPed* ped = PedOf(self);
    // The original reads the sector before it checks that there is a character.
    bool useActE = AT(int32_t, instruction, 0x60) != 0 || ped->sectorId == SECTOR_NONE;
    if (!ped) {
        return 0;
    }
    SyncIdleMovement_004C66C0(ped);
    if (useActE) {
        CAutoPed_StartPatrolActE_0051CF20(ped, self->currentPath, reversePath);
    } else {
        CAutoPed_StartPatrol_0051CED0(ped, self->currentPath, reversePath);
    }
    if (Sub_0051D230(ped) != 0) {
        return 0;
    }
    cAI_ActionPerformer_t_SetMoveSpeed_007B7330(self, AITaskParams_t_GetMoveSpeedKind_004277C0(instruction));
    cAI_ActionPerformer_t_CopyIdleNodes_00438480(self);
    cAI_ActionPerformer_t_ApplyPathNodes_00459DE0(self);
    return 1;
}

// ---- cAI_PerformTaskQueue_t ----

// Removes an entry, frees its instruction and moves the later ones up. A reply that was neither
// sent nor taken back is reported as a cancelled task.
// @fn 0x007B7D30 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(cAI_PerformTaskQueue_t* self, int32_t index)
{
    cAI_PerformQueueEntry_t* entry = &self->entries[index];
    if (entry->type == ENTRY_REPLY) {
        if (entry->state == ENTRY_CANCELLED) {
            entry->state = ENTRY_DONE;
        }
        if (entry->state != ENTRY_DONE) {
            AITask_t* task = AITaskParams_t_GetReplyTask_00427AA0(entry->instruction);
            int32_t targetId = (int32_t)AITask_t_GetTargetId_0041D300(task);
            int32_t sourceId = (int32_t)AITask_t_GetSourceId_0041D310(task);
            int32_t taskId = (int32_t)aGEN_Array_IsAllocated_0056A9C0(task);
            AIEntity_t_ReportTaskCancelled_007ACE00(self->owner, taskId, targetId, sourceId);
        }
    }

    entry->type = ENTRY_TYPE_NONE;
    entry->entryId = 0;
    entry->state = ENTRY_STATE_NONE;
    if (entry->instruction) {
        AITaskParams_t_Destroy_00428850(entry->instruction);
        DeleteAITaskParams_007AAFF0(entry->instruction);
        entry->instruction = nullptr;
    }

    uint32_t last = (uint32_t)index;
    while (last + 1 < (uint32_t)self->numEntries) {
        self->entries[last] = self->entries[last + 1];
        last++;
    }
    cAI_PerformTaskQueue_t_ClearEntry_00438770(self, last);
    self->numEntries--;
}

// A task could not carry out its entry: drops everything in the queue, frees the tasks that worked for
// it and tells the sequence that the task is cancelled.
// @fn 0x007B8190 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_OnTaskFailed_007B8190(cAI_PerformTaskQueue_t* self, int32_t entryId)
{
    int32_t index = cAI_PerformTaskQueue_t_FindRunningEntry_007B7F0C(self, entryId);
    if (self->entries[index].type == ENTRY_ACTION) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->actionTask);
    }
    cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(self, index);
    cAI_PerformTaskQueue_t_StopRunningEntries_00438AC0(self);
    cAI_PerformTaskQueue_t_RemoveAllEntries_007B80C0(self);

    if (self->animTask && Sub_004271E0(self->animTask) == (word_t)self) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->animTask);
    }
    if (self->audioTask && Sub_004271E0(self->audioTask) == (word_t)self) {
        aAI_PerformTask_ClearActiveQueue_00435430(self->audioTask);
    }
    cAI_PerformSequence_t_OnTaskCancelled_00463D20(self->sequence, self->taskId);
    self->taskId = 0;
}

// ---- cAI_PerformManager_t ----

// When the finished sequence task is the current action: reports it complete to the entity that asked
// for it and releases it. Returns 1 when it was.
// @fn 0x007B83E0 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_OnActionComplete_007B83E0(cAI_PerformManager_t* self, int32_t taskId)
{
    if (!self->currentAction ||
        (int32_t)MemoryBufferedStream_GetSize_0053AC60((AITask_t*)self->currentAction) != taskId) {
        return 0;
    }
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[(int32_t)AISpeechRequest_t_GetPriority_00426330(self->currentAction)];
    if (aiEntity) {
        int32_t targetId = (int32_t)AITask_t_GetTargetId_0041D300((AITask_t*)self->currentAction);
        int32_t sourceId = (int32_t)AITask_t_GetSourceId_0041D310((AITask_t*)self->currentAction);
        int32_t id = (int32_t)aGEN_Array_IsAllocated_0056A9C0(self->currentAction);
        AIEntity_t_ReportTaskComplete_00417930(aiEntity, id, targetId, sourceId);
    }
    cAI_PerformManager_t_ReleaseAction_00439210(self);
    return 1;
}

// Hands the tasks of a request without a speech type to the entities they are for and drops the
// request. Returns 0 when the request is of a kind that has to be performed instead.
// @fn 0x007B85F0 eax(ecx,s0)
extern "C" int32_t cAI_PerformManager_t_HandleReplyComms_007B85F0(cAI_PerformManager_t* self, AISpeechRequest_t* request)
{
    if (Sub_0046BB20(request) != 0) {
        return 0;
    }
    switch ((int32_t)AISpeechRequest_t_GetPriority_00426330(request)) {
    case 0:
    case COMMS_SPEAK:
    case COMMS_SCRIPT_ANIM:
    case 0xB:
    case 0xE:
        return 0;
    }

    AITask_t* task = nullptr;
    while (AISpeechRequest_t_PopTask_007AE9A0(request, &task) != 0) {
        AIEntity_t* target = g_AiEntities_006E5B74[(int32_t)AITask_t_GetTargetId_0041D300(task)];
        if (target) {
            AIEntity_t_StartPerformRequest_00420A80(target, task);
        } else {
            AITask_t_Shutdown_0041D2A0(task);
            DeleteAITask_0045E340(task);
        }
    }
    AIEntity_t_RemoveSpeechRequestByIdAlways_00422D30(self->owner, aGEN_Array_IsAllocated_0056A9C0(request));
    return 1;
}

// Cancels an animation the script asked for, whether it is playing or still waiting.
// @fn 0x007B8890 void(ecx,s0,s1)
extern "C" void cAI_PerformManager_t_CancelScriptAnim_007B8890(cAI_PerformManager_t* self, int32_t isActionAnim, int32_t animId)
{
    if (self->currentComms && AISpeechRequest_t_GetPriority_00426330(self->currentComms) == COMMS_SCRIPT_ANIM &&
        cAI_PerformSequence_t_IsPlayingAnim_004355C0(self->sequences[1], isActionAnim, animId) != 0) {
        int32_t requestId = (int32_t)aGEN_Array_IsAllocated_0056A9C0(self->currentComms);
        self->currentComms = nullptr;
        cAI_PerformSequence_t_CancelTask_00453AF0(self->sequences[1], requestId);
        AIEntity_t_RemoveSpeechRequestById_00438800(self->owner, requestId);
        return;
    }

    if (self->pendingComms && AISpeechRequest_t_GetPriority_00426330(self->pendingComms) == COMMS_SCRIPT_ANIM) {
        AITaskParams_t* params = AISpeechRequest_t_GetParams_004179C6((AISpeechRequest_t*)self->pendingComms);
        AIAnimData_t* anim = (AIAnimData_t*)AITaskParams_t_GetAnimData_00428060(params);
        if (anim && anim->animId == animId && anim->isActionAnim == isActionAnim) {
            cAI_PerformManager_t_CancelPendingComms_007B8360(self, (int32_t)aGEN_Array_IsAllocated_0056A9C0(self->pendingComms));
        }
    }
}

// ---- cAI_PerformTaskAction ----

// Lets the action performer (the task's word at +24) carry out the action; the task fails when it
// cannot.
// @fn 0x00439B80 void(ecx,s0)
extern "C" void cAI_PerformTaskAction_ExecuteAction_00439B80(cAI_PerformTaskAction* self, AITaskParams_t* instruction)
{
    if (cAI_PerformTaskAction_CanPerform_007B8A9C(instruction) != 0) {
        cAI_ActionPerformer_t* performer = AT(cAI_ActionPerformer_t*, self, 0x24);
        int32_t started = 0;
        switch (self->actionId) {
        case 0x00: started = cAI_ActionPerformer_t_PerformStand_00447D20(performer, instruction); break;
        case 0x01: started = cAI_ActionPerformer_t_PerformStop_004105B0(performer, instruction); break;
        case 0x02: started = cAI_ActionPerformer_t_PerformFollowPath_007B7B20(performer, instruction); break;
        case 0x03: started = cAI_ActionPerformer_t_PerformGotoPosition_00437940(performer, instruction); break;
        case 0x04: started = cAI_ActionPerformer_t_PerformAction04_007B7400(performer, instruction); break;
        case 0x05: started = cAI_ActionPerformer_t_PerformAction05_00437AD0(performer, instruction); break;
        case 0x06: started = cAI_ActionPerformer_t_PerformAction06_00437B40(performer, instruction); break;
        case 0x07: started = cAI_ActionPerformer_t_PerformAction07_00437BE0(performer, instruction); break;
        case 0x08: started = cAI_ActionPerformer_t_PerformAction08_00437C80(performer, instruction); break;
        case 0x09: started = cAI_ActionPerformer_t_PerformAction09_007B74D0(performer, instruction); break;
        case 0x0A: started = cAI_ActionPerformer_t_PerformAction0A_004996C0(performer, instruction); break;
        case 0x0B: started = cAI_ActionPerformer_t_PerformAction0B_007B75E0(performer, instruction); break;
        case 0x0C: started = cAI_ActionPerformer_t_PerformAction0C_007B7730(performer, instruction); break;
        case 0x0D: started = cAI_ActionPerformer_t_PerformAction0D_007B7880(performer, instruction); break;
        case 0x0E: started = cAI_ActionPerformer_t_PerformAction0E_00451180(performer, instruction); break;
        case 0x0F: started = cAI_ActionPerformer_t_PerformAction0F_00437FC0(performer, instruction); break;
        case 0x10: started = cAI_ActionPerformer_t_PerformAction10_0043ED90(performer, instruction); break;
        case 0x11: started = cAI_ActionPerformer_t_PerformAction11_004380D0(performer, instruction); break;
        case 0x12: started = cAI_ActionPerformer_t_PerformAction12_00438170(performer, instruction); break;
        }
        cAI_PerformTaskAction_FinishStart_0042F8C0(self, instruction);
        if (started != 0) {
            return;
        }
    }
    aAI_PerformTask_FailTask_004354F0(self);
}

// ---- AISpeech_t ----

// Asks for permission to say the current sound: not 0 when it may be played. A sound that has no
// priority or gets no slot is marked finished at once.
// @fn 0x007B90B0 eax(ecx)
extern "C" int32_t AISpeech_t_RequestSpeech_007B90B0(AISpeech_t* self)
{
    if (!cAudioManager_IsSpeechContextAudible_004BCA80((cAudioManager*)g_AudioManager_006EE908, self->speaker,
                                                       self->soundId)) {
        return 0;
    }
    int32_t entityId = self->aiEntity->id;
    if (IsEntitySpeaking_00422C64(entityId) != 0) {
        AISpeech_t_FreeSlotsOfEntity_007B8C30(self, entityId);
    }

    uint16_t soundId = self->soundId;
    int32_t allowed = AISpeech_t_IsPriorityExempt_0043A4C0(soundId);
    if (allowed != 0) {
        return allowed;
    }
    int32_t priority = AISpeech_t_GetSpeechPriority_0043A410(soundId);
    if (priority != SPEECH_PRIORITY_NONE) {
        allowed = AISpeech_t_ClaimSlot_007B8FA0(self, entityId, priority);
        if (allowed != 0) {
            return allowed;
        }
    }
    self->finished = 1;
    return 0;
}

// ---- aAI_Controller ----

// Makes an entity speak, with an animation. Returns a new id, which the request carries as its unique id.
// @fn 0x007B92C0 eax(ecx,s0,s1,s2)
extern "C" int32_t aAI_Controller_SpeakTracked_007B92C0(aAI_Controller* /*self*/, int32_t entityId, int32_t animPurpose,
                                                        int32_t phrase)
{
    AITaskParams_t* params = CreateCommand_0046D670(COMMAND_SPEAK);
    AITaskParams_t_SetAnimPurpose_00427840(params, animPurpose);
    AITaskParams_t_SetAnimWaitMode_004278B0(params, 1);
    AITaskParams_t_SetPhrase_0044895C(params, phrase);
    AITaskParams_t_SetDuration_00427C80(params, 0);

    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, COMMS_SPEAK);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    int32_t uniqueId = NewUniqueId();
    CEScriptManager_SetOnStartStunned_005DF390(request, uniqueId);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
    return uniqueId;
}

// The same, but the request carries the new id as its handle.
// @fn 0x004C21A0 eax(ecx,s0,s1,s2)
extern "C" int32_t aAI_Controller_SpeakGetTaskId_004C21A0(aAI_Controller* /*self*/, int32_t entityId, int32_t animPurpose,
                                                          int32_t phrase)
{
    AITaskParams_t* params = CreateCommand_0046D670(COMMAND_SPEAK);
    AITaskParams_t_SetAnimPurpose_00427840(params, animPurpose);
    AITaskParams_t_SetAnimWaitMode_004278B0(params, 1);
    AITaskParams_t_SetPhrase_0044895C(params, phrase);
    AITaskParams_t_SetDuration_00427C80(params, 0);

    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, COMMS_SPEAK);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    int32_t taskId = NewUniqueId();
    AISpeechRequest_t_SetHandle_00425FD0(request, taskId);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
    return taskId;
}

// Makes an entity send a message to the leader of the pack.
// @fn 0x007B9400 void(ecx,s0,s1,s2)
extern "C" void aAI_Controller_SendMessageTo_007B9400(aAI_Controller* self, int32_t entityId, int32_t priority,
                                                      int32_t speechType)
{
    if (self->count == 0 || entityId == 0) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, priority);
    AISpeechRequest_t_AddListener_004260C0(request, self->pack->active);  // holds the leader's id
    CEScriptManager_SetOnHunterIdle_005DF380(request, speechType);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
}

// Tells the pack's leader where the entity is that the slot's member has noticed.
// The original never frees the command when there is nothing to report.
// @fn 0x007B9590 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_ReportNoticedEntity_007B9590(aAI_Controller* self, uint8_t slot, int32_t contactLevel)
{
    AITaskParams_t* report = CreateCommand_0046D670(COMMAND_REPORT_CONTACT);
    int32_t leaderId = self->pack->active;
    if (leaderId == 0) {
        return;
    }
    int32_t noticedId = (int32_t)aAI_Controller_GetNoticedEntityId_0043B9D0(self, slot);
    if (noticedId == 0) {
        return;
    }
    AIEntity_t* noticed = g_AiEntities_006E5B74[noticedId];
    if (!noticed) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(noticed);
    if (!node) {
        return;
    }
    const Vec3* position = AIEntity_t_GetPosition_0041D3F0(noticed);
    if (!position) {
        return;
    }
    AITaskParams_t_SetSenseKind_00427F10(report, 0);
    AITaskParams_t_SetContactLevel_00427980(report, contactLevel);
    AITaskParams_t_SetNode_004272B0(report, node);
    AITaskParams_t_SetPosition_00427460(report, (const Vec4*)position);
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0((cAI_LeaderMemoryManager_t*)g_AiLeaderMemoryManager_006E6D80,
                                                         leaderId, noticedId, report);
}

// Makes a member play the gesture that goes with the controller's reaction type, and the one after it.
// Some differ when the member is on its own, or are picked at random.
// @fn 0x0043C220 void(ecx,s0:b)
extern "C" void aAI_Controller_StartReaction_0043C220(aAI_Controller* self, uint8_t slot)
{
    if (self->reactionType == REACTION_NONE) {
        return;
    }
    int32_t taskId = NewUniqueId();
    aAI_Controller_SetReactionTaskId_0043B7A0(self, slot, taskId);
    int32_t entityId = self->ids[slot];

    int32_t gesture;
    uint8_t nextGesture = GESTURE_NONE;
    switch (self->reactionType) {
    case 0:
        gesture = 1;
        break;
    case 1:
        if (self->count == 1) {
            gesture = 2;
            nextGesture = 3;
        } else {
            gesture = (Random_00401000() & 1) ? 3 : 2;
        }
        break;
    case 2:
        if (self->count == 1) {
            gesture = 2;
            nextGesture = 4;
        } else {
            gesture = (Random_00401000() & 1) ? 4 : 2;
        }
        break;
    case 3:
        gesture = 2;
        nextGesture = 4;
        break;
    case REACTION_IDLE_ANIM:
        gesture = 5;
        break;
    case 5:
        gesture = 6;
        break;
    case 6:
        gesture = 2;
        nextGesture = 7;
        break;
    default:
        return;
    }
    cAI_Manager_t_SetGesture_00433C80(AiManager(), entityId, taskId, gesture, nextGesture);
}

// Sets when the slot's member may notice something again: after the delay of its notice range, at
// least two seconds.
// @fn 0x007B9AD0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_StartNoticeTimer_007B9AD0(aAI_Controller* self, uint8_t slot, word_t /*unused*/)
{
    int32_t delay = MIN_NOTICE_DELAY;
    int32_t rangeType = (int32_t)aAI_Controller_GetNoticeRangeType_0043BA00(self, slot);
    if (rangeType < NUM_NOTICE_RANGES) {
        delay = self->noticeRanges[rangeType].delaySeconds;
        if (delay < MIN_NOTICE_DELAY) {
            delay = MIN_NOTICE_DELAY;
        }
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->slots[slot].noticeTimer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(delay);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True when the member has a clear way to the node and faces it (within 40 degrees), but something
// blocks the eight metres ahead of it. Never for a node that has an environmental execution.
// @fn 0x0043CB30 eax(ecx,s0:b,s1)
extern "C" int32_t aAI_Controller_IsFacingWallAt_0043CB30(aAI_Controller* self, uint8_t slot, const Vec4* nodePosition)
{
    if (EnvironmentalExecution_FindByNavNode_00537130((void*)nodePosition)) {
        return 0;
    }
    int32_t entityId = self->ids[slot];
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    const CAutoPed* ped = g_AiPeds_006E5A70[aiEntity->id];
    if (!ped) {
        return 0;
    }
    const Vec4* position = PositionOf(ped);
    if (!position || !nodePosition) {
        return 0;
    }

    Vec4 eye = *position;
    eye.y = (float)(eye.y + 1.75);
    Vec4 goal = *nodePosition;
    goal.y = (float)(goal.y + 0.75);
    if (IsLineBlocked_00416420(&eye, &goal, false) != 0) {
        return 0;
    }
    float angle = __builtin_fabsf(AIEntity_t_GetAngleToPosition_00422A00(aiEntity, nodePosition));
    if (angle > 40.0f) {
        return 0;
    }

    Vec4 ahead = *DirectionOf(g_AiPeds_006E5A70[entityId]);
    Vec3ScaleAssign_00414C60(&ahead, 8.0f);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &eye, &ahead);
    return IsLineBlocked_00416420(&eye, &end, false) != 0;
}

// True when the character can notice the entity: within the range's distance, in front of the character
// (less than 90 degrees to the side), look angle within the range's, and with nothing in between.
// @fn 0x0043CCB0 eax(ecx,s0,s1,s2)
extern "C" int32_t aAI_Controller_CanNoticeEntity_0043CCB0(aAI_Controller* self, CAutoPed* ped, int32_t entityId,
                                                           int32_t rangeType)
{
    const Vec4* position = PositionOf(ped);
    if (!position) {
        return 0;
    }
    float maxDistance = self->noticeRanges[rangeType].maxDistance;  // squared
    float maxAngle = self->noticeRanges[rangeType].maxAngle;
    CAutoPed* other = g_AiPeds_006E5A70[entityId];
    if (!other) {
        return 0;
    }
    const Vec4* otherPosition = PositionOf(other);
    if (!otherPosition) {
        return 0;
    }
    if (Vec3DistanceSquared_00415C60((const Vec3*)position, (const Vec3*)otherPosition) > maxDistance) {
        return 0;
    }

    CRelativePerception_t relative;
    CRelativePerception_t_CRelativePerceptionPed_004A6E70(&relative, ped);
    relative.target = other;
    CRelativePerception_t_Update_004A7510(&relative);
    if ((relative.flags & RELATIVE_PED_FACES_TARGET) == 0) {
        return 0;
    }
    if (AT(float, &relative, 0x20) > maxAngle) {  // look angle, 0 when unknown (?)
        return 0;
    }

    Vec4 eye = *position;
    eye.y = (float)(eye.y + 1.5);
    Vec4 otherEye = *otherPosition;
    otherEye.y = (float)(otherEye.y + 1.5);
    return IsLineBlocked_00416420(&eye, &otherEye, false) == 0;
}

// Orders the current member to go to a position, within the radius. Fast is the speed kind with the wider turn limit (?).
// @fn 0x0043CEB0 void(ecx,s0,s1,s2:b)
extern "C" void aAI_Controller_CommandMoveTo_0043CEB0(aAI_Controller* self, const Vec4* position, float radius, bool fast)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    int32_t entityId = self->ids[self->currentSlot];
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    if (!aiEntity) {
        return;
    }
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_GOTO);
    SetupCommand_0043BB20(command, 0x10, 2, 2, 0, 0);
    AITaskParams_t_SetPosition_00427460(command, position);
    AITaskParams_t_SetNode_004272B0(command, Graph_FindNearestNode_00419B70(position));
    AITaskParams_t_SetMoveSpeedKind_00427720(command, fast ? 0 : 1);
    AITaskParams_t_SetRadius_00427DB0(command, radius);
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(aiEntity, 0x20);
}

// Starts the idle animation reaction of the current member and gives its entity the animation to play.
// @fn 0x007B9BB0 void(ecx,s0,s1:b)
extern "C" void aAI_Controller_StartIdleAnim_007B9BB0(aAI_Controller* self, AIEntity_t* aiEntity, bool cancelReaction)
{
    if (cancelReaction) {
        aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
        aAI_Controller_StartIdleAnim_Part_007D8F60(self);
    }
    aAI_Controller_SetReactionType_0043B520(self, REACTION_IDLE_ANIM);
    aAI_Controller_StartReaction_0043C220(self, self->currentSlot);
    aAI_Controller_SetNoticeRangeType_0043B9E0(self, self->currentSlot, NOTICE_RANGE_IDLE_ANIM);
    int32_t animId = aAI_Controller_GetIdleAnimId_0043C500(self);
    if (self->idleAnim == 0) {
        return;
    }
    if (self->idleAnim == 4) {
        aAI_Controller_StartNoticeTimer_007B9AD0(self, self->currentSlot, 0);
    }
    AT(int32_t, aiEntity, 0x2A8) = animId;
}
