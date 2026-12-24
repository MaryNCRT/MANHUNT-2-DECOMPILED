// Parts of the AI core: how a speech request without a comms module is queued, how queue entries are
// started, the full body animation player, the speech state machine, picking up objects, and three
// steps of the combat controller (opening wait, approaching the target, losing it).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIAnimData_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AISpeech_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_PerformTask.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/call.h"

struct AnimState;

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t g_DMAudio_00696ED8[];

// Instructions
// @abi 0x004179C6 eax(ecx)
AITaskParams_t* AISpeechRequest_t_GetParams_004179C6(AISpeechRequest_t* self);
// @abi 0x00428030 eax(s0)
AITaskParams_t* CreateInstruction_00428030(int32_t sourceLine);
// @abi 0x0045C990 void(ecx,s0)
void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type);
// @abi 0x00427870 eax(ecx)
int32_t AITaskParams_t_GetAnimPurpose_00427870(AITaskParams_t* self);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x0046D32C eax(ecx)
int32_t AITaskParams_t_GetPhrase_0046D32C(AITaskParams_t* self);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00427960 eax(ecx)
int32_t AITaskParams_t_GetPhraseAudible_00427960(AITaskParams_t* self);
// @abi 0x00427940 void(ecx,s0)
void AITaskParams_t_SetPhraseAudible_00427940(AITaskParams_t* self, int32_t audible);
// @abi 0x00427890 eax(ecx)
int32_t AITaskParams_t_GetSecondAnimPurpose_00427890(AITaskParams_t* self);
// @abi 0x004278D0 eax(ecx)
int32_t AITaskParams_t_GetAnimWaitMode_004278D0(AITaskParams_t* self);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427D30 eax(ecx)
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00428060 eax(ecx)
AIAnimData_t* AITaskParams_t_GetAnimData_00428060(AITaskParams_t* self);
// @abi 0x00427AA0 eax(ecx)
AITask_t* AITaskParams_t_GetReplyTask_00427AA0(AITaskParams_t* self);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x0041D300 eax(ecx)
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);

// Perform queue
// @abi 0x007B7F40 void(ecx,s0,s1,s2)
void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(cAI_PerformTaskQueue_t* self, int32_t taskId, int32_t type,
                                                    AITaskParams_t* instruction);
// @abi 0x0041CC6B eax()
int32_t NextEntryId_0041CC6B();
// @abi 0x004354D0 void(ecx,s0)
void aAI_PerformTask_StartQueue_004354D0(aAI_PerformTask* self, cAI_PerformTaskQueue_t* queue);
// @abi 0x00435440 eax(ecx,s0)
int32_t aAI_PerformTask_CanTaskStart_00435440(aAI_PerformTask* self, cAI_PerformTaskQueue_t* queue);
// @abi 0x00435410 void(ecx,s0)
void aAI_PerformTask_SetActiveQueue_00435410(aAI_PerformTask* self, word_t queue);
// @abi 0x00435430 void(ecx)
void aAI_PerformTask_ClearActiveQueue_00435430(aAI_PerformTask* self);

// Animation
// @abi 0x007B6A60 eax(ecx)
int32_t cAI_AnimPlayer_t_ChooseTalkAnim_007B6A60(cAI_AnimPlayer_t* self);
// @abi 0x007B6D00 void(s0,s1)
void CopyAnimInstruction_007B6D00(AnimState* state, AITaskParams_t* source);
// @abi 0x0042C222 eax(ecx,s0)
CAutoPed* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
// @abi 0x00506E40 eax(ecx,s0,s1,s2)
int32_t CPed_PlayFullBodyAnim_00506E40(CPed* self, word_t animId, word_t outLength, int32_t force);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004179DD eax(ecx)
void* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x005E09A0 void(s0,s1)
void OnScriptText_005E09A0(void* anim, void* entity);

// AI entities
// @abi 0x00420A80 void(ecx,s0)
void AIEntity_t_StartPerformRequest_00420A80(AIEntity_t* self, AITask_t* task);
// @abi 0x0041EFB3 eax(ecx)
int32_t AIEntity_t_IsFrame1B4Recent_0041EFB3(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00420CF0 eax(ecx)
int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self);
// @abi 0x00420A60 eax(ecx)
int32_t AIEntity_t_IsWithinFiveFrames_00420A60(AIEntity_t* self);
// @abi 0x004207B0 void(ecx,s0)
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);

// Speech and sound
// @abi 0x0041E0D3 eax(ecx)
int32_t HasPositiveCount_0041E0D3(AISpeech_t* self);
// @abi 0x007B90B0 eax(ecx)
int32_t AISpeech_t_RequestSpeech_007B90B0(AISpeech_t* self);
// @abi 0x0043A650 void(ecx)
void AISpeech_t_ClearRequest_0043A650(AISpeech_t* self);
// @abi 0x0043A700 void(ecx)
void AISpeech_t_SetTalkFlags_0043A700(AISpeech_t* self);
// @abi 0x0043A830 void(ecx)
void AISpeech_t_StopVoice_0043A830(AISpeech_t* self);
// @abi 0x0043AE50 eax(ecx,s0)
int32_t ChooseSpeechVariant_0043AE50(AISpeech_t* self, int32_t speechId);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);
// @abi 0x004C5930 eax(ecx)
word_t cDMAudio_IsDirectorSpeechActive_004C5930(void* self);
// @abi 0x0053D8D0 void(s0,s1)
void DebugLines_Print_0053D8D0(uint32_t line, const char* format, ...);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

// Controllers
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
// @abi 0x0043B5F0 eax(ecx,s0:b)
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B600 void(ecx,s0:b)
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B640 eax(ecx,s0:b)
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B6E0 eax(ecx,s0:b)
word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043C410 void(ecx,s0:b,s1)
void aAI_Controller_SetPickupActive_0043C410(aAI_Controller* self, uint8_t slot, word_t active);
// @abi 0x0043C430 eax(ecx,s0:b)
word_t aAI_Controller_IsPickupActive_0043C430(aAI_Controller* self, uint8_t slot);
// @abi 0x0043C440 void(ecx,s0:b,s1)
void aAI_Controller_SetPickupStage_0043C440(aAI_Controller* self, uint8_t slot, word_t stage);
// @abi 0x0043C460 eax(ecx,s0:b)
word_t aAI_Controller_GetPickupStage_0043C460(aAI_Controller* self, uint8_t slot);
// @abi 0x0043C470 void(ecx,s0:b,s1)
void aAI_Controller_SetPickupEntity_0043C470(aAI_Controller* self, uint8_t slot, word_t entity);
// @abi 0x0043C490 eax(ecx,s0:b)
word_t aAI_Controller_GetPickupEntity_0043C490(aAI_Controller* self, uint8_t slot);
// @abi 0x0043C4A0 eax(ecx)
int32_t aAI_Controller_IsOtherSlotPickingUp_0043C4A0(aAI_Controller* self);
// @abi 0x0043CEB0 void(ecx,s0,s1,s2:b)
void aAI_Controller_CommandMoveTo_0043CEB0(aAI_Controller* self, const Vec4* position, float radius, bool fast);
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command,
                                          word_t commandId);
// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(word_t type);
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, void* target, word_t a6);

// @abi 0x0043DDB0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetCombatState_0043DDB0(aAI_ControllerCombat* self, uint8_t slot, word_t state);
// @abi 0x0043DDD0 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DE10 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetRangeZone_0043DE10(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E110 eax(ecx,s0:b)
word_t aAI_ControllerCombat_ClearTravelTimer_0043E110(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x007BA3B0 eax(ecx,s0:b)
int32_t aAI_ControllerCombat_ConsumeTravelTimer_007BA3B0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E1A0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetSlotFlag38_0043E1A0(aAI_ControllerCombat* self, uint8_t slot, word_t done);
// @abi 0x0043E1C0 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetSlotFlag38_0043E1C0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E220 eax(ecx,s0:b)
word_t aAI_ControllerCombat_ClearTimer3C_0043E220(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x007BA490 eax(ecx,s0:b)
int32_t aAI_ControllerCombat_ConsumeTimer3C_007BA490(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E2B0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetSlotFlag40_0043E2B0(aAI_ControllerCombat* self, uint8_t slot, word_t done);
// @abi 0x0043E2D0 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetSlotFlag40_0043E2D0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E740 void(ecx,s0)
void aAI_ControllerCombat_CancelCurrentSpeech_0043E740(aAI_ControllerCombat* self, word_t slot);
// @abi 0x007BA8A0 void(ecx)
void aAI_ControllerCombat_CommandWaitShort_007BA8A0(aAI_ControllerCombat* self);
// @abi 0x0043F3E0 void(ecx)
void aAI_ControllerCombat_CommandWaitTravel_0043F3E0(aAI_ControllerCombat* self);
// @abi 0x007BA6E0 void(ecx)
void aAI_ControllerCombat_CommandHoldFacing_007BA6E0(aAI_ControllerCombat* self);
// @abi 0x007BAA00 eax(ecx,s0:b)
GraphNode_t* aAI_ControllerCombat_FindNodeTowardsTarget_007BAA00(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x00425D4C eax(ecx)
CAutoPed* aAI_ControllerCombat_GetTargetEntity_00425D4C(aAI_ControllerCombat* self);

// Leader memory
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);

// Objects and lists
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// In this build only an empty shell that clears the list; it shares its code with the shutdown of
// the manager's statics. The arguments suggest it once collected the objects near a position (?).
// @abi 0x00434100 void(s0,s1,s2,s3,s4,s5)
void cAI_Manager_t_ShutdownStatics_00434100(const Vec3* position, PtrList_t* objects, float radius, AIEntity_t* aiEntity,
                                            word_t a5, word_t a6);
// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);
// @abi 0x00476DB0 eax(ecx,s0)
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526970 eax(ecx)
word_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
}

namespace {
// cAI_PerformQueueEntry_t::type
enum QueueEntryType {
    ENTRY_ACTION = 0,
    ENTRY_ANIM = 1,
    ENTRY_AUDIO = 2,
    ENTRY_CLAIM_TASKS = 3,    // makes this queue the active one of the audio and animation tasks
    ENTRY_RELEASE_TASKS = 4,  // undoes that
    ENTRY_REPLY = 5,
};

// cAI_PerformQueueEntry_t::state
enum QueueEntryState {
    ENTRY_RUNNING = 1,
    ENTRY_RUNNING_PARALLEL = 2,  // running, but the next entry may run beside it (wait mode 1)
    ENTRY_DONE = 3,
    ENTRY_CANCELLED = 4,
};

// AITaskParams_t::type
enum InstructionType {
    INSTRUCTION_ANIM = 0x0E,
    INSTRUCTION_PHRASE = 0x0F,
};

const int32_t kAnimPurposeNone = 0x22;
const int32_t kPhraseNone = 0x45;
const int32_t kNoFullBodyAnim = 2;

const uint32_t kVtStartTask = 0x1C;      // aAI_PerformTask: entry id, instruction
const uint32_t kVtEndSlotCommand = 0x1C;  // aAI_Controller: slot
const uint32_t kVtPickUp = 0x78;          // CCollectable: ped and three switches

// CAutoPed::autoPedFlags
const uint32_t PED_FLAG_2 = 0x02;
const uint32_t PED_FLAGS_18 = 0x18;
const uint32_t PED_FLAG_20 = 0x20;

const uint32_t kPedFlag400 = 0x400;
const uint32_t kBodyFlag40 = 0x40;  // CPedPerception_t::bodyFlags
const uint16_t kAnimLoops = 4;      // CAnimBlendAssociation::flags

const uint32_t kClassHunterMask = 0x1F;         // CEntity::classFlags
const uint32_t kClassCollectableMask = 0x1001;

const int32_t kAiSoundSpeech = 0x1E;

// AIControllerSlot_t::status
enum SlotStatus {
    STATUS_RUNNING = 2,
    STATUS_SUCCEEDED = 4,
};

// AIControllerSlot_t::pickupStage
enum PickupStage {
    PICKUP_APPROACH = 0,
    PICKUP_REACH = 1,    // reaching for the object
    PICKUP_RECOVER = 2,  // has it, getting up again
};
const int32_t kPickupBodyState = 0x30;
const int32_t kAnimPickupReach = 0x6C9;
const int32_t kAnimPickupRecover = 0x6CA;

// AICombatSlot_t::state
enum CombatState {
    COMBAT_APPROACH = 0,
    COMBAT_WAIT_WITH_TARGET = 0xA,
    COMBAT_WAIT_TRAVEL = 0xC,
    COMBAT_WAIT_SHORT = 0xD,
    COMBAT_NONE = 0x12,
};

// AITaskParams_t::type of a controller's command
enum CommandType {
    COMMAND_WAIT = 0,
    COMMAND_GOTO = 5,
};

const int32_t kLevelNone = 9;  // of sight and hearing

// Handles of the speaking ped through which it and the audio manager signal each other.
const uint32_t kSpeechSoundId = 0x244;
const uint32_t kHandleRequest = 0x248;
const uint32_t kHandleReady = 0x24C;     // (?)
const uint32_t kHandlePlay = 0x250;      // (?)
const uint32_t kHandleFinished = 0x254;  // (?)
const uint32_t kHandle264 = 0x264;

// Phrase numbers of AISpeech_t_PlaySpeech.
const int32_t kPhrasePainLong = 0x2C;
const int32_t kPhraseBurningDeath = 0x31;
const int32_t kNumPhrases = 0x45;

// The sound of each phrase; 0 for the ones that have none any more.
const uint16_t kPhraseSounds[kNumPhrases] = {
    0,    0,    0,    0,    0,    0,    0,    0,     // 00
    0x50, 0x27, 0x2A, 0x29, 0x28, 0x2B, 0x2C, 0x2D,  // 08
    0x2E, 0x2F, 0x30, 0x31, 0x51, 0x32, 0x33, 0x36,  // 10
    0x35, 0x37, 0x38, 0x3F, 0x40, 0x41, 0x42, 0x43,  // 18
    0x52, 0x51, 0x39, 0x3A, 0x3B, 0x3C, 0x44, 0x45,  // 20
    0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0,    0x4C,  // 28
    0x4E, 0x4B, 0,    0x4F, 0x53, 0x3D, 0x34, 0x3E,  // 30
    0x56, 0x57, 0x58, 0x55, 0x5A, 0x5B, 0x5C, 0x5D,  // 38
    0x5E, 0x5F, 0x60, 0x61, 0x59,                    // 40
};

const char* RemovedPhraseMessage(int32_t phrase)
{
    switch (phrase) {
    case 0x00: return "ADDRESS_GROUP audio no longer recognised.";
    case 0x01: return "ALL_OF_YOU audio no longer recognised.";
    case 0x02: return "COMBAT_MELEE audio no longer recognised.";
    case 0x03: return "INVESTIGATE audio no longer recognised.";
    case 0x04: return "CHASE audio no longer recognised.";
    case 0x05: return "SEARCH audio no longer recognised.";
    case 0x06: return "CALL_OFF_ALERT audio no longer recognised.";
    case 0x07: return "SAY_NAME audio no longer recognised.";
    case 0x2E: return "PAIN_BURNING audio no longer recognised.";
    case 0x32: return "TRIPWIRE_NECK audio no longer recognised.";
    default: return nullptr;
    }
}

// Phrases that are played whatever state the speaker is in: pain, dying and the like (?).
bool IsUrgentPhrase(int32_t phrase)
{
    switch (phrase) {
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2F:
    case 0x30:
    case 0x44:
        return true;
    default:
        return false;
    }
}

const Vec4* PositionOf(const CEntity* entity)
{
    return &AT(Vec4, AT(uint8_t*, entity->clump, 0x0), 0x70);
}

uint32_t* SpeechHandle(AISpeech_t* speech, uint32_t offset)
{
    return &AT(uint32_t, speech->speaker, offset);
}

bool IsSignalled(AISpeech_t* speech, uint32_t offset)
{
    return HandleIsFinished_004BE4D0(*SpeechHandle(speech, offset)) != 0;
}

// Tells the audio manager to play the speech it has made ready, and sets the timeout. (0043AA20)
void BeginTalking(AISpeech_t* self)
{
    if (!HasPositiveCount_0041E0D3(self)) {
        return;
    }
    HandleSignal_004BE4A0(SpeechHandle(self, kHandlePlay), 1);
    self->talking = 1;
    AISpeech_t_SetTalkFlags_0043A700(self);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->timeoutTime = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(20);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// The word called "pack" is the AI entity of the leader.
int32_t LeaderId(const aAI_Controller* self)
{
    return ((const AIEntity_t*)self->pack)->id;
}

// Whether the leader's memory names this member as the one that knows about the target.
bool IsObserverOfTarget(aAI_ControllerCombat* self, int32_t entityId)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->targetId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return false;
    }
    int32_t observerId = info->observerId;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    return observerId == entityId;
}

// Whether the entity sees the target or hears something, at level 2 or above.
bool NoticesTarget(AIEntity_t* aiEntity, int32_t targetId)
{
    int32_t sight = AIEntity_t_GetSightLevel_00420CD0(aiEntity, targetId);
    if (sight != kLevelNone && sight >= 2) {
        return true;
    }
    int32_t hearing = AIEntity_t_GetHearingLevel_00420CF0(aiEntity);
    return hearing != kLevelNone && hearing >= 2;
}

AICombatSlot_t* CurrentCombatSlot(aAI_ControllerCombat* self)
{
    return &self->combatSlots[self->currentSlot];
}

// Takes the current member out of the opening wait.
void EndMemberWait(aAI_ControllerCombat* self)
{
    aAI_ControllerCombat_ClearTimer3C_0043E220(self, self->currentSlot);
    CurrentCombatSlot(self)->state = COMBAT_NONE;
    aAI_ControllerCombat_SetSlotFlag40_0043E2B0(self, self->currentSlot, 1);
}

// Ends the opening wait for everybody.
void EndOpeningWait(aAI_ControllerCombat* self)
{
    EndMemberWait(self);
    aAI_ControllerCombat_CancelCurrentSpeech_0043E740(self, self->currentSlot);
    self->openingWait = 0;
    aAI_ControllerCombat_SetSlotFlag38_0043E1A0(self, self->currentSlot, 1);
}

void EndLostTarget(aAI_ControllerCombat* self)
{
    aAI_ControllerCombat_ClearTravelTimer_0043E110(self, self->currentSlot);
    CurrentCombatSlot(self)->state = COMBAT_NONE;
    aAI_ControllerCombat_SetSlotFlag38_0043E1A0(self, self->currentSlot, 1);
}

// Hands the command to the current member and notes what it is doing.
void QueueForCurrentMember(aAI_Controller* self, AITaskParams_t* command, int32_t debugState)
{
    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], debugState);
}

// Gives the current member a wait command that carries the target. (0043E860)
void CommandWaitWithTarget(aAI_ControllerCombat* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_WAIT_WITH_TARGET) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_WAIT_WITH_TARGET);

    CAutoPed* target = g_AiPeds_006E5A70[self->targetId];
    word_t param3 = 2;
    word_t param4 = 2;
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot)) {  // has a gun
        param3 = 1;
        param4 = 0;
    }
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_WAIT);
    SetupCommand_0043BB20(command, 0, param3, param4, target, 0);
    QueueForCurrentMember(self, command, 0x24);
}
}  // namespace

// Perform sequence and queue ---------------------------------------------------------------------

// Queues the animation, the phrase and the second animation of a speech request that needs no comms
// module. When the queue waits for the first animation (wait mode 0) the phrase comes last, beside the
// second one; otherwise it goes with the first and the second animation follows it.
// @fn 0x007B5EB0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddDirectComms_007B5EB0(cAI_PerformSequence_t* self, AISpeechRequest_t* request)
{
    AITaskParams_t* params = AISpeechRequest_t_GetParams_004179C6(request);

    AITaskParams_t* anim = CreateInstruction_00428030(0x481);
    AITaskParams_t_Init_0045C990(anim, INSTRUCTION_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(anim, AITaskParams_t_GetAnimPurpose_00427870(params));

    AITaskParams_t* phrase = nullptr;
    const bool hasPhrase = AITaskParams_t_GetPhrase_0046D32C(params) != kPhraseNone;
    if (hasPhrase) {
        phrase = CreateInstruction_00428030(0x48B);
        AITaskParams_t_Init_0045C990(phrase, INSTRUCTION_PHRASE);
        AITaskParams_t_SetPhrase_0044895C(phrase, AITaskParams_t_GetPhrase_0046D32C(params));
        AITaskParams_t_SetPhraseAudible_00427940(phrase, 1);
    }

    AITaskParams_t* secondAnim = nullptr;
    const int32_t secondPurpose = AITaskParams_t_GetSecondAnimPurpose_00427890(params);
    const bool hasSecondAnim = secondPurpose != kAnimPurposeNone;
    if (hasSecondAnim) {
        secondAnim = CreateInstruction_00428030(0x499);
        AITaskParams_t_Init_0045C990(secondAnim, INSTRUCTION_ANIM);
        AITaskParams_t_SetAnimPurpose_00427840(secondAnim, secondPurpose);
    }

    const int32_t waitMode = AITaskParams_t_GetAnimWaitMode_004278D0(params);
    const int32_t duration = AITaskParams_t_GetDuration_00427D30(params);
    AITaskParams_t_SetAnimWaitMode_004278B0(anim, waitMode);
    if (hasSecondAnim) {
        AITaskParams_t_SetAnimWaitMode_004278B0(secondAnim, 1);
        AITaskParams_t_SetDuration_00427C80(anim, 0);
        AITaskParams_t_SetDuration_00427C80(secondAnim, duration);
    } else {
        AITaskParams_t_SetDuration_00427C80(anim, duration);
    }

    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ANIM, anim);
    if (hasSecondAnim && waitMode == 0) {
        cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ANIM, secondAnim);
    }
    if (hasPhrase) {
        cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_AUDIO, phrase);
    }
    if (hasSecondAnim && waitMode != 0) {
        cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, ENTRY_ANIM, secondAnim);
    }
}

// Starts a queue entry: hands its instruction to the task that performs it, or does it at once.
// @fn 0x00438D60 void(ecx,s0)
extern "C" void cAI_PerformTaskQueue_t_StartEntry_00438D60(cAI_PerformTaskQueue_t* self, int32_t index)
{
    cAI_PerformQueueEntry_t* entry = &self->entries[index];
    switch (entry->type) {
    case ENTRY_ACTION: {
        int32_t entryId = NextEntryId_0041CC6B();
        entry->entryId = entryId;
        entry->state = ENTRY_RUNNING;
        aAI_PerformTask_StartQueue_004354D0((aAI_PerformTask*)self->actionTask, self);
        CallThis<void>(VFUNC(self->actionTask, kVtStartTask), self->actionTask, entryId, entry->instruction);
        break;
    }
    case ENTRY_ANIM: {
        AITaskParams_t* instruction = entry->instruction;
        int32_t waitMode = AITaskParams_t_GetAnimWaitMode_004278D0(instruction);
        int32_t entryId = NextEntryId_0041CC6B();
        entry->entryId = entryId;
        switch (waitMode) {
        case 0: entry->state = ENTRY_RUNNING; break;
        case 1: entry->state = ENTRY_RUNNING_PARALLEL; break;
        case 2: entry->state = ENTRY_DONE; break;
        }
        CallThis<void>(VFUNC(self->animTask, kVtStartTask), self->animTask, entryId, instruction);
        self->animPlaying = 0;
        break;
    }
    case ENTRY_AUDIO: {
        int32_t entryId = NextEntryId_0041CC6B();
        entry->entryId = entryId;
        entry->state = ENTRY_RUNNING;
        CallThis<void>(VFUNC(self->audioTask, kVtStartTask), self->audioTask, entryId, entry->instruction);
        break;
    }
    case ENTRY_CLAIM_TASKS: {
        aAI_PerformTask* task = (aAI_PerformTask*)self->audioTask;
        if (!task) {
            task = (aAI_PerformTask*)self->animTask;
        }
        if (!task || !aAI_PerformTask_CanTaskStart_00435440(task, self)) {
            return;  // the entry keeps its state
        }
        if (self->audioTask) {
            aAI_PerformTask_SetActiveQueue_00435410((aAI_PerformTask*)self->audioTask, (word_t)self);
        }
        if (self->animTask) {
            aAI_PerformTask_SetActiveQueue_00435410((aAI_PerformTask*)self->animTask, (word_t)self);
        }
        entry->state = ENTRY_DONE;
        break;
    }
    case ENTRY_RELEASE_TASKS:
        if (self->audioTask) {
            aAI_PerformTask_ClearActiveQueue_00435430((aAI_PerformTask*)self->audioTask);
        }
        if (self->animTask) {
            aAI_PerformTask_ClearActiveQueue_00435430((aAI_PerformTask*)self->animTask);
        }
        entry->state = ENTRY_DONE;
        break;
    case ENTRY_REPLY: {
        if (entry->state == ENTRY_CANCELLED) {
            entry->state = ENTRY_DONE;  // the reply is sent all the same
        }
        AITask_t* reply = AITaskParams_t_GetReplyTask_00427AA0(entry->instruction);
        AIEntity_t* target = g_AiEntities_006E5B74[AITask_t_GetTargetId_0041D300(reply)];
        if (target) {
            AIEntity_t_StartPerformRequest_00420A80(target, reply);
        }
        entry->state = ENTRY_DONE;
        break;
    }
    }
}

// Animation player -------------------------------------------------------------------------------

// Plays the full body animation for the purpose of the instruction. Returns 0 when it could not be
// started; the instruction is then kept for another try.
// @fn 0x00436F30 eax(ecx,s0,s1)
extern "C" int32_t cAI_AnimPlayer_t_PlayFullBodyAnim_00436F30(cAI_AnimPlayer_t* self, AITaskParams_t* instruction,
                                                              float* outLength)
{
    int32_t animId = kNoFullBodyAnim;
    bool needsBodyFlag = false;  // only starts while the body flag 40 is set
    bool mustPlay = false;       // tried again later instead of being skipped
    bool isTalk = false;
    int32_t scripted = 0;
    int32_t force = 0;
    int32_t loops = 0;
    int32_t purpose = AITaskParams_t_GetAnimPurpose_00427870(instruction);
    switch (purpose) {
    case 0x01:
        animId = cAI_AnimPlayer_t_ChooseTalkAnim_007B6A60(self);
        needsBodyFlag = true;
        isTalk = true;
        break;
    case 0x02:
    case 0x03:
        animId = 0x99;
        break;
    case 0x04:
    case 0x07:
        animId = 0x461;
        break;
    case 0x06:
    case 0x0A:
    case 0x0D:
        animId = 0x463;
        break;
    case 0x08:
        animId = 0x11C;
        needsBodyFlag = true;
        mustPlay = true;
        break;
    case 0x09:
        animId = 0x11A;
        needsBodyFlag = true;
        mustPlay = true;
        break;
    case 0x0B:
        animId = 0x462;
        break;
    case 0x21: {
        AIAnimData_t* data = AITaskParams_t_GetAnimData_00428060(instruction);
        loops = data->hasLoopTime;
        animId = data->animId;
        scripted = 1;
        force = 1;
        needsBodyFlag = true;
        mustPlay = true;
        break;
    }
    }

    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);
    bool bodyReady = true;
    if (needsBodyFlag) {
        bodyReady = (((CPedPerception_t*)ped->perception)->bodyFlags & kBodyFlag40) != 0;
    }

    const bool hasAnim = animId != kNoFullBodyAnim;
    const bool pedFlag2 = (ped->autoPedFlags & PED_FLAG_2) != 0;
    float length = 0.0f;
    int32_t started;
    if (!hasAnim || (!pedFlag2 && !scripted)) {
        started = 1;  // nothing to play
    } else if (pedFlag2 && !bodyReady) {
        started = mustPlay ? 0 : 1;
    } else {
        started = CPed_PlayFullBodyAnim_00506E40(ped, animId, (word_t)&length, force);
    }

    if (!self->active) {
        self->scripted = scripted;
        self->active = 1;
        self->animId = animId;
        self->instruction = nullptr;
        AT(int32_t, self, 0x18) = 1;  // a full body animation
        self->purpose = purpose;
    }
    self->playing = started;
    if (!started) {
        CopyAnimInstruction_007B6D00((AnimState*)&self->active, instruction);
        return 0;
    }

    if (hasAnim) {
        ped->autoPedFlags |= PED_FLAGS_18;
        AT(int32_t, self->owner, 0x238) = 1;
        AT(int32_t, self->owner, 0x23C) = 1;
        ped->autoPedFlags |= PED_FLAG_20;
    }
    if (scripted) {
        CPed_SetPedFlag_004F95C0(ped, kPedFlag400, 1);
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)CPedBodyAnim_t_GetCurrentAnim_004179DD(ped->m_pBodyAnim);
        CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)&OnScriptText_005E09A0, (word_t)ped);
        if (loops) {
            anim->flags |= kAnimLoops;
        } else {
            anim->flags &= (uint16_t)~kAnimLoops;
        }
    }
    if (isTalk && hasAnim) {
        AT(int32_t, self, 0x30) = animId;  // not picked again next time
    }
    *outLength = length;
    return 1;
}

// Speech -----------------------------------------------------------------------------------------

// Takes the current speech through its stages: asked for, made ready by the audio manager, playing,
// finished. While it plays, the AI hears it; after 20 seconds it is given up.
// @fn 0x0043AC80 void(ecx)
extern "C" void AISpeech_t_UpdateSpeech_0043AC80(AISpeech_t* self)
{
    if (!self->active) {
        return;
    }
    const bool hasSoundEntity = HasPositiveCount_0041E0D3(self) != 0;

    if (!self->requested) {
        if (!hasSoundEntity || !AISpeech_t_RequestSpeech_007B90B0(self)) {
            self->finished = 1;
            return;
        }
        HandleSignal_004BE4A0(SpeechHandle(self, kHandleRequest), 1);
        HandleSignal_004BE4A0(SpeechHandle(self, kHandleReady), 0);
        HandleSignal_004BE4A0(SpeechHandle(self, kHandlePlay), 0);
        HandleSignal_004BE4A0(SpeechHandle(self, kHandleFinished), 0);
        HandleSignal_004BE4A0(SpeechHandle(self, kHandle264), 0);
        AT(uint16_t, self->speaker, kSpeechSoundId) = self->soundId;
        self->requested = 1;
        return;
    }

    if (!self->started) {
        if (IsSignalled(self, kHandleFinished) || !hasSoundEntity) {
            self->finished = 1;
            return;
        }
        if (!IsSignalled(self, kHandleReady)) {
            return;
        }
        self->started = 1;
    }

    if (!self->playing) {
        if (IsSignalled(self, kHandleFinished)) {
            self->finished = 1;
            return;
        }
        self->playing = 1;
        BeginTalking(self);
        return;
    }

    if (self->finished) {
        return;
    }
    if (!hasSoundEntity) {
        self->finished = 1;
        return;
    }
    if (IsSignalled(self, kHandleFinished)) {
        self->finished = 1;
        AISpeech_t_StopVoice_0043A830(self);
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->timeoutTime)) {
        self->finished = 1;
        AISpeech_t_StopVoice_0043A830(self);
    } else {
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, kAiSoundSpeech, self->entity, 1, 1);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Sets up the phrase of the instruction as the current speech. What may not or cannot be said is
// marked as finished at once. Always returns 1.
// @fn 0x0043AF30 eax(ecx,s0)
extern "C" int32_t AISpeech_t_PlaySpeech_0043AF30(AISpeech_t* self, AITaskParams_t* instruction)
{
    int32_t phrase = AITaskParams_t_GetPhrase_0046D32C(instruction);
    AISpeech_t_ClearRequest_0043A650(self);

    bool allowed = AITaskParams_t_GetPhraseAudible_00427960(instruction) != 0;
    if (allowed && self->aiEntity->isDead) {
        allowed = IsUrgentPhrase(phrase) || phrase == 0x3E;
    }
    if (allowed && AT(int32_t, self->aiEntity, 0x234)) {
        allowed = phrase == 0x44;
    }
    if (allowed && cDMAudio_IsDirectorSpeechActive_004C5930(g_DMAudio_00696ED8)) {
        allowed = IsUrgentPhrase(phrase);
    }
    if (!allowed) {
        self->finished = 1;
        return 1;
    }

    uint32_t variant = (uint32_t)ChooseSpeechVariant_0043AE50(self, phrase);
    if (variant < (uint32_t)kNumPhrases) {
        const char* message = RemovedPhraseMessage((int32_t)variant);
        if (message) {
            DebugLines_Print_0053D8D0(0x12, message);
            self->finished = 1;
            return 1;
        }
        if (variant == kPhraseBurningDeath) {
            DebugLines_Print_0053D8D0(0x12, "BURNING_DEATH audio no longer recognised.");
            DebugLines_Print_0053D8D0(0x13, "NOTE: Temporarily changed to PAIN_LONG.");
        }
        self->soundId = kPhraseSounds[variant];
        if (variant == kPhraseBurningDeath) {
            AITaskParams_t_SetPhrase_0044895C(instruction, kPhrasePainLong);
        }
    }

    // A victim of an execution only makes the urgent sounds.
    if (!IsUrgentPhrase((int32_t)variant) && self->aiEntity->beingExecuted) {
        self->finished = 1;
        return 1;
    }
    self->active = 1;
    return 1;
}

// Picking up objects -----------------------------------------------------------------------------

// Walks the current member to the object and picks it up. Without an object (it is gone already)
// only the animations go on.
// @fn 0x0043CF80 void(ecx,s0)
extern "C" void aAI_Controller_UpdatePickup_0043CF80(aAI_Controller* self, CCollectable* object)
{
    int32_t entityId = self->ids[self->currentSlot];
    const Vec4* objectPosition = object ? PositionOf(object) : nullptr;

    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    if (!aiEntity) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if ((ped->classFlags & kClassHunterMask) != kClassHunterMask) {
        return;
    }
    const CAutoPed* body = g_AiPeds_006E5A70[aiEntity->id];
    if (!body) {
        return;
    }
    const Vec4* position = PositionOf(body);

    if (objectPosition) {
        Vec4 toObject;
        Vec3Sub_00415CA0(&toObject, objectPosition, position);
        if (Vec3_Length_0060DA40(&toObject) > 1.0f) {
            aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
            aAI_Controller_SetPickupStage_0043C440(self, self->currentSlot, PICKUP_APPROACH);
            aAI_Controller_CommandMoveTo_0043CEB0(self, objectPosition, 0.0f, true);
            return;
        }
    }

    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    const int32_t currentAnim = bodyAnim->animIds[bodyAnim->currentState];
    switch (aAI_Controller_GetPickupStage_0043C460(self, self->currentSlot)) {
    case PICKUP_APPROACH:
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
        aAI_Controller_SetPickupStage_0043C440(self, self->currentSlot, PICKUP_REACH);
        CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, kPickupBodyState, kAnimPickupReach);
        CPedBodyAnim_t_ChangeState_0048E970(bodyAnim, 0);
        break;

    case PICKUP_REACH: {
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
        if (currentAnim == kAnimPickupReach) {
            break;
        }
        aAI_Controller_SetPickupStage_0043C440(self, self->currentSlot, PICKUP_RECOVER);
        CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, kPickupBodyState, kAnimPickupRecover);
        CPedBodyAnim_t_ChangeState_0048E970(bodyAnim, 0);

        if (!object || (object->classFlags & kClassCollectableMask) != kClassCollectableMask || object->owner) {
            break;
        }
        CInventory* inventory = (CInventory*)ped->inventory;
        CCollectable* held = (CCollectable*)inventory->slots[CCollectable_GetSlotClass_00526970(object)];
        if (held) {
            int32_t heldType = CCollectable_GetType_00526960(held);
            if (heldType == CCollectable_GetType_00526960(object)) {
                CEntity_OnRemoved_004E4A00(object);  // has one already
                break;
            }
        }
        CallThis<void>(VFUNC(object, kVtPickUp), object, ped, (int32_t)1, (int32_t)0, (int32_t)0);
        break;
    }

    case PICKUP_RECOVER:
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
        if (currentAnim != kAnimPickupRecover) {
            aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_SUCCEEDED);
            aAI_Controller_SetPickupStage_0043C440(self, self->currentSlot, PICKUP_APPROACH);
            aAI_Controller_SetPickupActive_0043C410(self, self->currentSlot, 0);
        }
        break;
    }
}

// Lets the current member look for an object to pick up, or go on with the one it is after.
// Returns 1 while it is busy with that. As the search has been emptied out, the list never holds
// anything and no new object is ever found.
// @fn 0x0043D700 eax(ecx)
extern "C" int32_t aAI_Controller_UpdatePickupSearch_0043D700(aAI_Controller* self)
{
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    if (!aiEntity) {
        return 0;
    }
    const int32_t beingExecuted = aiEntity->beingExecuted;
    const int32_t isDead = aiEntity->isDead;
    const bool hurtRecently = AIEntity_t_IsFrame1B4Recent_0041EFB3(aiEntity) != 0;
    if (aAI_Controller_IsOtherSlotPickingUp_0043C4A0(self) || isDead || beingExecuted || hurtRecently) {
        aAI_Controller_SetPickupStage_0043C440(self, self->currentSlot, PICKUP_APPROACH);
        aAI_Controller_SetPickupActive_0043C410(self, self->currentSlot, 0);
        aAI_Controller_SetPickupEntity_0043C470(self, self->currentSlot, 0);
        return 0;
    }
    const Vec3* position = AIEntity_t_GetPosition_0041D3F0(aiEntity);
    if (!position) {
        return 0;
    }

    PtrList_t objects = {0, nullptr, nullptr, nullptr};
    cAI_Manager_t_ShutdownStatics_00434100(position, &objects, 50.0f, aiEntity, 0x8C, 0x8D);
    const bool foundAny = objects.count > 0;
    CCollectable* found = foundAny && objects.head ? (CCollectable*)objects.head->data : nullptr;
    PtrList_t_Clear_00605A80(&objects);

    const uint8_t slot = self->currentSlot;
    if (!aAI_Controller_IsPickupActive_0043C430(self, slot)) {
        if (!foundAny) {
            PtrList_t_Clear_00605A80(&objects);
            return 0;
        }
        if (found) {
            CallThis<void>(VFUNC(self, kVtEndSlotCommand), self, slot);
            aAI_Controller_SetPickupActive_0043C410(self, self->currentSlot, 1);
            aAI_Controller_SetPickupEntity_0043C470(self, self->currentSlot, (word_t)found);
            aAI_Controller_UpdatePickup_0043CF80(self, found);
        }
    } else if (aAI_Controller_GetPickupStage_0043C460(self, slot) == PICKUP_RECOVER) {
        aAI_Controller_UpdatePickup_0043CF80(self, nullptr);
    } else {
        CCollectable* wanted = (CCollectable*)aAI_Controller_GetPickupEntity_0043C490(self, slot);
        // The list has been cleared above, so an object that is not the first one found is given up.
        if (found != wanted && !CNavigation_IsNodeInPath_00476DB0(&objects, wanted)) {
            CallThis<void>(VFUNC(self, kVtEndSlotCommand), self, slot);
            aAI_Controller_SetPickupActive_0043C410(self, self->currentSlot, 0);
            PtrList_t_Clear_00605A80(&objects);
            return 0;
        }
        aAI_Controller_UpdatePickup_0043CF80(self, wanted);
        if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) == STATUS_SUCCEEDED) {
            PtrList_t_Clear_00605A80(&objects);
            return 0;
        }
    }
    PtrList_t_Clear_00605A80(&objects);
    return 1;
}

// Combat controller ------------------------------------------------------------------------------

// At the start of a fight the one member that knows about the target waits a moment and speaks,
// until it sees or hears the target or its timer has run out. Returns 1 while the current member waits.
// @fn 0x007BABE0 eax(ecx)
extern "C" int32_t aAI_ControllerCombat_UpdateOpeningWait_007BABE0(aAI_ControllerCombat* self)
{
    if (!self->openingWait || aAI_ControllerCombat_GetSlotFlag40_0043E2D0(self, self->currentSlot)) {
        return 0;
    }
    const int32_t entityId = self->ids[self->currentSlot];
    if (entityId == 0) {
        return 0;
    }
    const bool someoneWaits = self->openingWaitEntityId != 0;
    const bool isWaiting = entityId == self->openingWaitEntityId;
    if (someoneWaits && !isWaiting) {
        aAI_ControllerCombat_SetSlotFlag40_0043E2B0(self, self->currentSlot, 1);
        return 0;
    }

    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    if (!aiEntity) {
        EndMemberWait(self);
        if (isWaiting) {
            EndOpeningWait(self);  // does the above once more
        }
        return 0;
    }

    bool justStarted = false;
    if (CurrentCombatSlot(self)->state == COMBAT_NONE) {
        CurrentCombatSlot(self)->state = COMBAT_WAIT_SHORT;
        justStarted = true;
    }
    if (CurrentCombatSlot(self)->state != COMBAT_WAIT_SHORT) {
        return 0;
    }

    if (!someoneWaits) {
        if (IsObserverOfTarget(self, entityId) && justStarted) {
            aAI_ControllerCombat_CommandWaitShort_007BA8A0(self);
            self->openingWaitEntityId = entityId;
            return 1;
        }
        CurrentCombatSlot(self)->state = COMBAT_NONE;
        aAI_ControllerCombat_SetSlotFlag40_0043E2B0(self, self->currentSlot, 1);
        return 0;
    }

    if (!NoticesTarget(aiEntity, self->targetId)
        && !aAI_ControllerCombat_ConsumeTimer3C_007BA490(self, self->currentSlot)) {
        return 1;
    }
    EndOpeningWait(self);
    return 0;
}

// Orders the current member to walk to a node towards the target. In any range zone but 0 (near, and
// the closest member) it gets a wait command with the target instead, and when there is no such node
// it holds its place.
// @fn 0x0043F2C0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandApproachTarget_0043F2C0(aAI_ControllerCombat* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_APPROACH) {
        return;
    }
    if (aAI_ControllerCombat_GetRangeZone_0043DE10(self, self->currentSlot) != 0) {
        CommandWaitWithTarget(self);
        return;
    }
    GraphNode_t* node = aAI_ControllerCombat_FindNodeTowardsTarget_007BAA00(self, self->currentSlot);
    if (!node) {
        aAI_ControllerCombat_CommandHoldFacing_007BA6E0(self);
        aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_APPROACH);
        return;
    }

    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_APPROACH);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    word_t param3 = 2;
    word_t param4 = 2;
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot)) {  // has a gun
        param3 = 1;
        param4 = 0;
    }
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_GOTO);
    SetupCommand_0043BB20(command, 0x10, param3, param4, target, 0);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    QueueForCurrentMember(self, command, 0);
}

// A member that has not noticed the target itself waits about as long as the way to it takes.
// Returns 1 while it waits; it is over for good once the member notices the target, is the one the
// leader's memory names, or its timer has run out.
// @fn 0x007BB300 eax(ecx)
extern "C" int32_t aAI_ControllerCombat_UpdateLostTarget_007BB300(aAI_ControllerCombat* self)
{
    if (aAI_ControllerCombat_GetSlotFlag38_0043E1C0(self, self->currentSlot)) {
        return 0;
    }
    const int32_t entityId = self->ids[self->currentSlot];
    if (entityId == 0) {
        return 0;
    }
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    if (!aiEntity || AIEntity_t_IsWithinFiveFrames_00420A60(aiEntity)) {
        EndLostTarget(self);
        return 0;
    }

    bool justStarted = false;
    if (CurrentCombatSlot(self)->state == COMBAT_NONE) {
        CurrentCombatSlot(self)->state = COMBAT_WAIT_TRAVEL;
        justStarted = true;
    }
    if (CurrentCombatSlot(self)->state != COMBAT_WAIT_TRAVEL) {
        return 0;
    }

    if (IsObserverOfTarget(self, entityId) || NoticesTarget(aiEntity, self->targetId)) {
        EndLostTarget(self);
        return 0;
    }
    if (justStarted) {
        aAI_ControllerCombat_CommandWaitTravel_0043F3E0(self);
        return 1;
    }
    if (!aAI_ControllerCombat_ConsumeTravelTimer_007BA3B0(self, self->currentSlot)) {
        return 1;
    }
    EndLostTarget(self);
    return 0;
}
