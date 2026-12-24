// More of the AI core: life, sounds, help requests and the player's cover probe of cAI_Manager_t
// (singleton 006E5F78), enemy queries of the leader memory, how a perform sequence turns tasks and
// speech requests into queue entries and works through them, and the upper body animation player.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIAnimData_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_CommsManager_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_LeaderMemory_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/call.h"

namespace {
const uint8_t kMaxRecentPositions = 32;
const uint8_t kMaxHelpRequests = 8;
const int32_t kMaxSearchDetails = 8;
const int32_t kMaxSeenEntities = 8;
const int32_t kNoSearchDetails = 9;
const uint8_t kMaxLeaders = 32;
const int32_t kMaxEnemies = 32;

const int32_t kSoundUpdatesPositions = 2;  // the sound type that OnNewSound reacts to

// AIContactInfo_t::flags
enum ContactFlags {
    CONTACT_FLAG_2 = 0x02,
    CONTACT_FLAG_4 = 0x04,
    CONTACT_FLAG_8 = 0x08,
    CONTACT_PREDICTED = 0x10,
};

// cAI_PerformQueueEntry_t::state
enum QueueEntryState {
    ENTRY_NEW = 0,
    ENTRY_RUNNING = 1,
    ENTRY_DONE = 3,
    ENTRY_CANCELLED = 4,
};

// cAI_PerformQueueEntry_t::type
enum QueueEntryType {
    ENTRY_ANIM = 1,
    ENTRY_AUDIO = 2,
    ENTRY_REPLY = 5,
    ENTRY_OTHER = 6,
};

// AITaskParams_t::type
enum InstructionType {
    INSTRUCTION_ANIM = 0x0E,
    INSTRUCTION_PHRASE = 0x0F,
};

const uint32_t kVtUpdateTask = 0x18;  // aAI_PerformTask

// How many listeners a comms module is meant for.
enum PackSize {
    PACK_ONE = 0,
    PACK_UP_TO_THREE = 1,
    PACK_SEVERAL = 2,
    PACK_FOUR_OR_MORE = 3,
    PACK_ANY = 4,
};

// CAutoPed::autoPedFlags
const uint32_t PED_FLAG_2 = 0x02;
const uint32_t PED_FLAG_10 = 0x10;
const uint32_t PED_FLAG_20 = 0x20;
const uint32_t PED_FLAG_1000 = 0x1000;

const uint32_t kPedFlag400 = 0x400;
const int32_t kBodyState11 = 0x11;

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

const Vec3* PositionOf(const CEntity* entity)
{
    return (const Vec3*)&((Clump_t*)entity->clump)->rootFrame->local.m[3][0];
}

void ClearVec4(void* object, uint32_t offset)
{
    AT(Vec4, object, offset) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
}
}  // namespace

extern "C" {
extern AIEntity_t* g_AiEntities_006E5B74[];     // by AI id
extern CAutoPed* g_AiPeds_006E5A70[];           // by AI id
extern AIEntity_t* g_PlayerAiEntity_006E5B7C;   // entry 2 of the entity table
extern cAI_Manager_t g_AiManager_006E5F78;
extern cAI_CommsManager_t g_AiCommsManager_006E5950;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern int32_t g_NumCommsSelected_006E594C;     // only counted here
extern LinkedListNode_t* g_PedList_00758838;    // first node

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t duration);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);

// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);
// @abi 0x004382C0 void(s0)
void Graph_UnblockConnections_004382C0(PtrList_t* connections);
// @abi 0x0041B730 void(ecx,s0,s1,s2,s3)
void GraphNode_t_BlockConnectionsInRadius_0041B730(GraphNode_t* self, float maxCost, const Vec3* center, float radius,
                                                   PtrList_t* blocked);

// Manager
// @abi 0x0042FF60 al(ecx)
uint8_t cAI_Manager_t_FindLastRecentPosition_0042FF60(cAI_Manager_t* self);
// @abi 0x00432C10 eax(ecx,s0:b,s1)
int32_t cAI_Manager_t_IsRecentPositionVisible_00432C10(cAI_Manager_t* self, uint8_t index, const Vec4* position);
// @abi 0x007B4C10 eax(ecx,s0:b,s1)
int32_t cAI_Manager_t_HasLaterVisiblePosition_007B4C10(cAI_Manager_t* self, uint8_t index, const Vec4* position);
// @abi 0x007B3F80 void(ecx)
void cAI_Manager_t_StartRecentPositionTimer_007B3F80(cAI_Manager_t* self);
// @abi 0x0042FED0 void(ecx,s0:b)
void cAI_Manager_t_RemoveRecentPosition_0042FED0(cAI_Manager_t* self, uint8_t index);
// @abi 0x00432B70 void(ecx,s0,s1)
void cAI_Manager_t_AddRecentPosition_00432B70(cAI_Manager_t* self, int32_t type, const Vec4* position);
// @abi 0x00433490 void(ecx,s0)
void cAI_Manager_t_ReleaseRequestByHelper_00433490(cAI_Manager_t* self, int32_t helperId);
// @abi 0x0042FD40 al(ecx,s0,s1:b)
uint8_t cAI_Manager_t_FindRequestByOwner_0042FD40(cAI_Manager_t* self, int32_t ownerId, uint8_t start);
// @abi 0x007B4F10 void(ecx,s0)
void cAI_Manager_t_RemoveRequestsByOwner_007B4F10(cAI_Manager_t* self, int32_t ownerId);
// @abi 0x0042FD00 void(s0)
void cAI_Manager_t_InitRequest_0042FD00(cAI_HelpRequest_t* request);
// @abi 0x0042F850 void(ecx)
void cAI_Manager_t_FreeGoals_0042F850(cAI_Manager_t* self);
// @abi 0x00432240 void(ecx)
void cAI_Manager_t_ResetSearchDetails_00432240(cAI_Manager_t* self);
// @abi 0x0042F7D0 eax(ecx)
Vec3* cAI_Manager_t_GetNearestThreatPosition_0042F7D0(cAI_Manager_t* self);
// @abi 0x00430360 void(ecx)
void cAI_Manager_t_LoadSearchParameters_00430360(cAI_Manager_t* self);
// @abi 0x0042FAC0 void(ecx)
void cAI_Manager_t_SetDefaultSearchDetails_0042FAC0(cAI_Manager_t* self);
// @abi 0x0042F830 void(ecx)
void cAI_Manager_t_ClearGoalList_0042F830(cAI_Manager_t* self);
// @abi 0x00432210 void(ecx)
void cAI_Manager_t_ClearPriorityRecords_00432210(cAI_Manager_t* self);
// @abi 0x00468130 void(ecx)
void cAI_Manager_t_ClearGestures_00468130(cAI_Manager_t* self);
// @abi 0x0042FCA0 void(ecx)
void cAI_Manager_t_ResetNearestPositions_0042FCA0(cAI_Manager_t* self);
// @abi 0x007B4BD0 void(ecx)
void cAI_Manager_t_InitRequests_007B4BD0(cAI_Manager_t* self);
// @abi 0x0045B3A0 void(ecx)
void cAI_Manager_t_ClearRecentPositions_0045B3A0(cAI_Manager_t* self);
// @abi 0x0042FFD0 void(ecx)
void cAI_Manager_t_ClearSeenEntities_0042FFD0(cAI_Manager_t* self);
// @abi 0x0042E3E0 void(ecx)
void cAI_Manager_t_ResetPlayerCoverProbe_0042E3E0(cAI_Manager_t* self);
// @abi 0x00430030 void(ecx)
void cAI_Manager_t_ResetEntityList_00430030(cAI_Manager_t* self);
// @abi 0x007B2270 void(ecx,s0)
void cAI_IdentifierManager_t_FreeSearchDetails_007B2270(cAI_IdentifierManager_t* self, int32_t index);

// Entities
// @abi 0x004314C0 eax(ecx)
AIEntityManager_t* AIEntityManager_t_AIEntityManager_t_004314C0(AIEntityManager_t* self);
// @abi 0x007ACB70 void(ecx)
void AIEntityManager_t_Init_007ACB70(AIEntityManager_t* self);
// @abi 0x0041FBF0 void(ecx)
void AIEntityManager_t_Shutdown_0041FBF0(AIEntityManager_t* self);
// @abi 0x004200F0 void(ecx)
void AIEntityManager_t_ShutdownIfActive_004200F0(AIEntityManager_t* self);
// @abi 0x004204F0 eax(ecx)
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x00420470 eax(ecx)
void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x0041DBE2 void(ecx,s0)
void AIEntity_t_SetIdleAimBlocked_0041DBE2(AIEntity_t* self, int32_t blocked);
// @abi 0x0042C222 eax(ecx,s0)
CAutoPed* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);

// Leader memory
// @abi 0x0041CCC0 al(ecx,s0)
uint8_t cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(cAI_LeaderMemoryManager_t* self, int32_t leaderId);
// Shared getter of the word at +14, here the entity id of a known target.
// @abi 0x0041D300 eax(ecx)
word_t AITask_t_GetTargetId_0041D300(void* self);
// @abi 0x007BBD40 eax(s0)
AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info);
// @abi 0x0046BA80 eax(ecx)
int32_t AiKnownTarget_t_GetSeenLevel_0046BA80(AiKnownTarget_t* self);
// @abi 0x0046BAA0 eax(ecx)
int32_t AiKnownTarget_t_GetHeardLevel_0046BAA0(AiKnownTarget_t* self);
// @abi 0x0045E980 eax(ecx)
word_t cAI_Goal_t_GetFlag30_0045E980(void* self);
// @abi 0x0046BAC0 eax(ecx)
word_t AiGoal_t_GetType_0046BAC0(void* self);
// @abi 0x0046BB10 eax(ecx)
word_t AiKnownTarget_t_GetSourceEntity_0046BB10(AiKnownTarget_t* self);
// @abi 0x0046BB30 al(ecx)
uint8_t AiKnownTarget_t_GetPursuerCount_0046BB30(AiKnownTarget_t* self);
// Shared getter of the word at +7C: of a known target, or the speech type of a speech request.
// @abi 0x0046BB20 eax(ecx)
word_t Sub_0046BB20(void* self);
// @abi 0x0046BAD0 eax(ecx)
GraphNode_t* AiKnownTarget_t_GetBestNode_0046BAD0(AiKnownTarget_t* self);
// @abi 0x0046BAF0 eax(ecx)
float* AiKnownTarget_t_GetBestPosition_0046BAF0(AiKnownTarget_t* self);

// Perform queue and tasks
// Shared getter of the word at +1C, here the active queue of a perform task.
// @abi 0x004271E0 eax(ecx)
word_t Sub_004271E0(void* self);
// @abi 0x007B7D30 void(ecx,s0)
void cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(cAI_PerformTaskQueue_t* self, int32_t index);
// @abi 0x00438D60 void(ecx,s0)
void cAI_PerformTaskQueue_t_StartEntry_00438D60(cAI_PerformTaskQueue_t* self, int32_t index);
// @abi 0x007B7F40 void(ecx,s0,s1,s2)
void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(cAI_PerformTaskQueue_t* self, int32_t taskId, int32_t entryType,
                                                    AITaskParams_t* instruction);
// @abi 0x004A3520 void(ecx,s0)
void cAI_PerformSequence_t_OnTaskComplete_004A3520(cAI_PerformSequence_t* self, int32_t taskId);
// Shared getter of the word at +4, here the id of a task.
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(void* self);
// @abi 0x0041D2A0 void(ecx)
void AITask_t_Shutdown_0041D2A0(AITask_t* self);
// @abi 0x0045E340 void(s0)
void DeleteAITask_0045E340(AITask_t* task);

// Instructions
// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x00427AA0 eax(ecx)
AITask_t* AITaskParams_t_GetReplyTask_00427AA0(AITaskParams_t* self);
// @abi 0x00427A90 void(ecx)
void AITaskParams_t_ClearReplyTask_00427A90(AITaskParams_t* self);
// @abi 0x00427940 void(ecx,s0)
void AITaskParams_t_SetPhraseAudible_00427940(AITaskParams_t* self, int32_t audible);
// @abi 0x00427870 eax(ecx)
int32_t AITaskParams_t_GetAnimPurpose_00427870(AITaskParams_t* self);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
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
// @abi 0x00428040 void(ecx,s0)
void AITaskParams_t_SetAnimData_00428040(AITaskParams_t* self, void* animData);
// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427510 eax(ecx)
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
// @abi 0x00427E50 st0(ecx)
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x004277C0 eax(ecx)
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);

// Speech
// @abi 0x00426330 eax(ecx)
word_t AISpeechRequest_t_GetPriority_00426330(AISpeechRequest_t* self);
// @abi 0x00425FA0 ax(ecx)
uint16_t AISpeechRequest_t_GetListenerCount_00425FA0(AISpeechRequest_t* self);
// @abi 0x00426090 void(ecx)
void AISpeechRequest_t_ClearListeners_00426090(AISpeechRequest_t* self);
// Shared getter of the word at +58, here the speech type of a comms module.
// @abi 0x0045EA70 eax(ecx)
word_t cAI_Goal_t_GetPath_0045EA70(void* self);
// @abi 0x00460A50 eax(ecx,s0)
int32_t cAI_CommsModule_HasPackSizeFlag_00460A50(cAI_CommsModule* self, uint32_t packSize);
// Returns the method of the module.
// @abi 0x00425D20 eax(ecx)
word_t Sub_00425D20(cAI_CommsModule* self);
// @abi 0x007AFD20 eax(ecx,s0,s1)
cAI_CommsPrefix* cAI_CommsManager_t_FindMatchingComms_007AFD20(cAI_CommsManager_t* self, cAI_CommsModule* module,
                                                               AISpeechRequest_t* request);
// Start and end of a walk through the instructions.
// @abi 0x0041CBB0 void(ecx)
void Sub_0041CBB0(aAI_CommsInstructions* self);
// @abi 0x0041CBD0 void(ecx)
void Sub_0041CBD0(aAI_CommsInstructions* self);
// @abi 0x0041D000 eax(ecx,s0)
AITaskParams_t* aAI_CommsInstructions_GetNextParams_0041D000(aAI_CommsInstructions* self, AISpeechRequest_t* request);
// @abi 0x007B6370 void(ecx,s0)
void cAI_PerformSequence_t_AddCommsStart_007B6370(cAI_PerformSequence_t* self, AISpeechRequest_t* request);
// @abi 0x007B6270 void(ecx,s0)
void cAI_PerformSequence_t_AddCommsAnim_007B6270(cAI_PerformSequence_t* self, AISpeechRequest_t* request);
// @abi 0x007B6690 void(ecx,s0)
void cAI_PerformSequence_t_AddSelectedComms_007B6690(cAI_PerformSequence_t* self, AISpeechRequest_t* request);
// @abi 0x007B6550 void(ecx,s0)
void cAI_PerformSequence_t_AddCommsReplies_007B6550(cAI_PerformSequence_t* self, AISpeechRequest_t* request);
// @abi 0x007B5EB0 void(ecx,s0)
void cAI_PerformSequence_t_AddDirectComms_007B5EB0(cAI_PerformSequence_t* self, AISpeechRequest_t* request);
// @abi 0x004024C0 void(ecx)
void cAI_PerformSequence_t_AddCommsEnd_004024C0(cAI_PerformSequence_t* self);

// Tasks to instructions
// @abi 0x004356E0 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction00_004356E0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435720 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction01_00435720(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x0042E480 void(ecx,s0)
void cAI_PerformSequence_t_AddGotoThenFollowPath_0042E480(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x004743C0 void(ecx,s0)
void cAI_PerformSequence_t_AddGotoThenAction00_004743C0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x004358D0 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction09_004358D0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435810 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction04_00435810(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435870 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction05_00435870(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435930 void(ecx,s0)
void cAI_PerformSequence_t_AddAction06_00435930(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x004359B0 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction07_004359B0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435A10 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction08_00435A10(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435B80 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction0D_00435B80(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435C40 void(ecx,s0)
void cAI_PerformSequence_t_AddAction0F_00435C40(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435BE0 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction0E_00435BE0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435CC0 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction10_00435CC0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435D20 void(ecx,s0)
void cAI_PerformSequence_t_AddAction11_00435D20(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435DB0 void(ecx,s0)
void cAI_PerformSequence_t_AddAction12_00435DB0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x004357B0 void(ecx,s0)
void cAI_PerformSequence_t_AddGotoPosition_004357B0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x004D0F60 void(ecx,s0)
void cAI_PerformSequence_t_AddGotoThenAction0A_004D0F60(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435AD0 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction0B_00435AD0(cAI_PerformSequence_t* self, AITaskParams_t* source);
// @abi 0x00435B40 eax(ecx,s0)
word_t cAI_PerformSequence_t_AddAction0C_00435B40(cAI_PerformSequence_t* self, AITaskParams_t* source);

// Characters
// @abi 0x00496050 eax(ecx)
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
// @abi 0x00474020 eax(ecx)
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
// @abi 0x007B69F0 eax(ecx,s0,s1,s2)
int32_t cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(cAI_AnimPlayer_t* self, int32_t first, int32_t last,
                                                   int32_t previous);
// @abi 0x007B6E70 eax(ecx)
int32_t cAI_AnimPlayer_t_ChooseIdleAnim_007B6E70(cAI_AnimPlayer_t* self);
// @abi 0x007B6F80 eax(ecx)
int32_t cAI_AnimPlayer_t_ChooseAnim19A_007B6F80(cAI_AnimPlayer_t* self);
// @abi 0x0044DA30 void(s0)
void cAI_AnimPlayer_t_ResetState_0044DA30(AnimState* state);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x0043097C void(ecx)
void CAutoPed_ClearFlags18_0043097C(CAutoPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F8C70 eax(ecx,s0,s1)
int32_t CPed_PlayTorsoIdleAnim_004F8C70(CPed* self, int32_t animId, float* duration);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x005E09A0 void(s0,s1)
void OnScriptText_005E09A0(void* anim, void* entity);

// Actions
// @abi 0x004C66C0 void(s0)
void SyncIdleMovement_004C66C0(CAutoPed* ped);
// @abi 0x0051CC30 eax(ecx,s0,s1)
int32_t CAutoPed_GotoPositionActD_0051CC30(CAutoPed* self, void* node, const Vec4* finalPosition);
// @abi 0x0051CB50 eax(ecx,s0,s1)
int32_t CAutoPed_GotoPosition_0051CB50(CAutoPed* self, void* node, const Vec4* finalPosition);
// @abi 0x0049A790 void(ecx,s0)
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
// @abi 0x0051D210 void(ecx,s0)
void Sub_0051D210(CAutoPed* self, float radius);
// @abi 0x0051D230 eax(ecx)
word_t Sub_0051D230(CAutoPed* self);
// @abi 0x007B7330 void(ecx,s0)
void cAI_ActionPerformer_t_SetMoveSpeed_007B7330(cAI_ActionPerformer_t* self, int32_t speed);
}

// Manager: life ----------------------------------------------------------------------------------

// @fn 0x00434110 eax(ecx)
extern "C" cAI_Manager_t* cAI_Manager_t_Construct_00434110(cAI_Manager_t* self)
{
    self->initialised = 0;
    self->defaultSearchDetails.restrictToArea = 0;
    for (int32_t i = 0; i < kMaxSearchDetails; i++) {
        self->searchDetails[i].restrictToArea = 0;
    }
    self->playerSpotted = 0;
    AT(int32_t, self, 0x42C) = 0;
    self->executionActive = 0;
    self->executionEnding = 0;
    self->cutsceneActive = 0;
    self->cutsceneEnded = 0;
    ClearVec4(self, 0x828);  // nearest unseen position
    ClearVec4(self, 0x83C);  // nearest threat position
    for (int32_t i = 0; i < kMaxHelpRequests; i++) {
        ClearVec4(&self->helpRequests[i], 0x10);
        self->helpRequests[i].active = 0;
    }
    for (int32_t i = 0; i < kMaxRecentPositions; i++) {
        self->recentPositions[i].type = 0;
        ClearVec4(&self->recentPositions[i], 0x08);
    }
    for (int32_t i = 0; i < kMaxSeenEntities; i++) {
        ClearVec4(&self->seenEntities[i], 0x04);
    }
    self->blockedConnections.count = 0;
    self->blockedConnections.head = nullptr;
    self->blockedConnections.tail = nullptr;
    self->blockedConnections.cursor = nullptr;
    AT(int32_t, self, 0xDE8) = 0;
    AT(int32_t, self, 0xDEC) = 0;
    AT(int32_t, self, 0xDF0) = 0;
    self->initialised = 0;
    self->entityManager = nullptr;
    return self;
}

// @fn 0x007B5170 eax(ecx)
extern "C" int32_t cAI_Manager_t_Initialise_007B5170(cAI_Manager_t* self)
{
    cAI_Manager_t_LoadSearchParameters_00430360(self);
    cAI_Manager_t_ResetSearchDetails_00432240(self);
    cAI_Manager_t_SetDefaultSearchDetails_0042FAC0(self);
    cAI_Manager_t_ClearGoalList_0042F830(self);

    AIEntityManager_t* entityManager = (AIEntityManager_t*)Mem_Alloc_00580ED0(sizeof(AIEntityManager_t));
    if (entityManager) {
        entityManager = AIEntityManager_t_AIEntityManager_t_004314C0(entityManager);
    }
    self->entityManager = entityManager;
    AIEntityManager_t_Init_007ACB70(entityManager);

    cAI_Manager_t_ClearPriorityRecords_00432210(self);
    cAI_Manager_t_ClearGestures_00468130(self);
    self->playerSpotted = 0;
    AT(int32_t, self, 0x42C) = 0;
    self->executionActive = 0;
    self->executionEnding = 0;
    self->cutsceneActive = 0;
    self->cutsceneEnded = 0;
    self->resumeCombatTime = 0;
    cAI_Manager_t_ResetNearestPositions_0042FCA0(self);
    cAI_Manager_t_InitRequests_007B4BD0(self);
    cAI_Manager_t_ClearRecentPositions_0045B3A0(self);
    cAI_Manager_t_ClearSeenEntities_0042FFD0(self);
    cAI_Manager_t_ResetPlayerCoverProbe_0042E3E0(self);
    cAI_Manager_t_ResetEntityList_00430030(self);
    AT(int32_t, self, 0xDE8) = 0;
    AT(int32_t, self, 0xDEC) = 0;
    AT(int32_t, self, 0xDF0) = 0;
    AT(int32_t, self, 0xDF4) = 0;
    AT(int32_t, self, 0xDF8) = 0;
    AT(int32_t, self, 0xDFC) = 0;
    AT(int32_t, self, 0xE00) = 0;
    self->initialised = 1;
    AT(uint8_t, self, 0xE04) = 1;  // the player's cover probe is allowed
    return 1;
}

// @fn 0x004CBE80 void(ecx)
extern "C" void cAI_Manager_t_Shutdown_004CBE80(cAI_Manager_t* self)
{
    AIEntityManager_t_Shutdown_0041FBF0((AIEntityManager_t*)self->entityManager);
    AIEntityManager_t* entityManager = (AIEntityManager_t*)self->entityManager;
    if (entityManager) {
        AIEntityManager_t_ShutdownIfActive_004200F0(entityManager);
        Mem_Free_00580EF0(entityManager);
    }
    self->entityManager = nullptr;
    cAI_Manager_t_FreeGoals_0042F850(self);

    if (self->defaultSearchDetails.index != kNoSearchDetails) {
        cAI_IdentifierManager_t_FreeSearchDetails_007B2270(&g_AiIdentifierManager_006E5968,
                                                           self->defaultSearchDetails.index);
    }
    for (int32_t i = 0; i < kMaxSearchDetails; i++) {
        if (self->searchDetails[i].index != kNoSearchDetails) {
            cAI_IdentifierManager_t_FreeSearchDetails_007B2270(&g_AiIdentifierManager_006E5968,
                                                               self->searchDetails[i].index);
        }
    }
    cAI_Manager_t_ResetSearchDetails_00432240(self);
    self->initialised = 0;

    LinkedList_t* blocked = (LinkedList_t*)&self->blockedConnections;
    blocked->iter = blocked->head;
    while (blocked->head) {
        LinkedList_t_Remove_004EBA80(blocked, blocked->head);
    }
    blocked->count = 0;
    blocked->head = nullptr;
    blocked->tail = nullptr;
    blocked->iter = nullptr;
}

// Manager: sounds, help requests, cover ----------------------------------------------------------

// A sound of type 2 becomes a recent position. Positions after the last one that FindLastRecentPosition
// gives are dropped when they can be seen from the new sound (half a metre up).
// @fn 0x00433520 void(ecx,s0,s1)
extern "C" void cAI_Manager_t_OnNewSound_00433520(cAI_Manager_t* self, int32_t type, const Vec4* position)
{
    if (type != kSoundUpdatesPositions) {
        return;
    }

    uint8_t numObsolete = 0;
    int16_t last = cAI_Manager_t_FindLastRecentPosition_0042FF60(self);
    if (last == kMaxRecentPositions) {
        last = -1;
    }

    Vec4 raised = *position;
    raised.y = (float)(raised.y + 0.5);

    uint8_t obsolete[kMaxRecentPositions];
    bool timerStarted = false;
    for (uint8_t i = 0; i < self->numRecentPositions; i++) {
        if (self->recentPositions[i].type == 0 ||
            !cAI_Manager_t_IsRecentPositionVisible_00432C10(self, i, &raised)) {
            continue;
        }
        if (!timerStarted && i < last && cAI_Manager_t_HasLaterVisiblePosition_007B4C10(self, i, &raised)) {
            cAI_Manager_t_StartRecentPositionTimer_007B3F80(self);
            timerStarted = true;
        }
        if (i > last) {
            obsolete[numObsolete++] = i;
        }
    }

    for (uint8_t i = 0; i < numObsolete; i++) {
        cAI_Manager_t_RemoveRecentPosition_0042FED0(self, obsolete[i]);
        // The positions behind the removed one moved up.
        for (uint8_t k = i + 1; k < numObsolete; k++) {
            obsolete[k]--;
        }
    }

    cAI_Manager_t_AddRecentPosition_00432B70(self, 1, position);
}

// Asks for two helpers at a position. Whatever the owner asked for or helped with before is dropped.
// @fn 0x00433D30 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void cAI_Manager_t_CreateRequests_00433D30(cAI_Manager_t* self, int32_t ownerId, int32_t type, int32_t state,
                                                      GraphNode_t* node, const Vec4* position, uint32_t expireTime)
{
    AIEntity_t* owner = g_AiEntities_006E5B74[ownerId];
    if (!owner) {
        return;
    }
    if (owner->inEventIdle) {
        cAI_Manager_t_ReleaseRequestByHelper_00433490(&g_AiManager_006E5F78, ownerId);
        owner->inEventIdle = 0;
    }
    uint8_t& numOwnRequests = AT(uint8_t, owner, 0x22C);
    if (cAI_Manager_t_FindRequestByOwner_0042FD40(self, ownerId, 0) != kMaxHelpRequests) {
        cAI_Manager_t_RemoveRequestsByOwner_007B4F10(self, ownerId);
        numOwnRequests = 0;
    }

    for (int32_t i = 0; i < 2; i++) {
        if (self->numHelpRequests >= kMaxHelpRequests) {
            continue;
        }
        cAI_HelpRequest_t* request = &self->helpRequests[self->numHelpRequests];
        cAI_Manager_t_InitRequest_0042FD00(request);
        request->ownerId = ownerId;
        AT(int32_t, request, 0x04) = type;
        request->state = state;
        request->node = node;
        AT(Vec4, request, 0x10) = *position;
        request->active = 1;
        AT(uint32_t, request, 0x28) = expireTime;
        numOwnRequests++;
        self->numHelpRequests++;
    }
}

// While the player holds a weapon and no threat is near, closes the graph connections around the
// player up to the nearest character. The connections open again when that ends, and always when
// unblockOnly is set. After a threat it takes a while before connections are closed again.
// @fn 0x00433F10 void(ecx,s0)
extern "C" void cAI_Manager_t_UpdatePlayerCoverProbe_00433F10(cAI_Manager_t* self, int32_t unblockOnly)
{
    AIEntity_t* player = g_PlayerAiEntity_006E5B7C;
    if (!player) {
        return;
    }
    int32_t& blocking = AT(int32_t, self, 0xDD0);
    GraphNode_t*& blockedAround = AT(GraphNode_t*, self, 0xDD4);
    uint32_t& threatEndTime = AT(uint32_t, self, 0xDD8);

    int32_t holdingWeapon = AIEntity_t_IsHoldingWeapon_004204F0(player);
    bool threatNear = cAI_Manager_t_GetNearestThreatPosition_0042F7D0(self) != nullptr;
    uint32_t block = holdingWeapon && !threatNear && !unblockOnly;
    block &= AT(uint8_t, self, 0xE04);

    if (threatNear) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        threatEndTime = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70((word_t)-4);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    } else if (threatEndTime != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(threatEndTime)) {
            threatEndTime = 0;
        } else {
            block = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }

    if (!block && !blocking) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(player);
    if (!node) {
        return;
    }

    if (blocking) {
        Graph_UnblockConnections_004382C0(&self->blockedConnections);
        PtrList_t_Clear_00605A80(&self->blockedConnections);
        blocking = 0;
        blockedAround = nullptr;
    }
    if (!block) {
        return;
    }

    CAutoPed* playerPed = g_AiPeds_006E5A70[player->id];
    const Vec3* playerPosition = playerPed ? PositionOf(playerPed) : nullptr;
    float nearest = 100.0f;
    for (LinkedListNode_t* item = g_PedList_00758838; item; item = item->next) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, playerPosition, PositionOf((CEntity*)item->data));
        float distance = Vec3_Length_0060DA40((const Vec3*)&offset);
        if (nearest > distance) {
            nearest = distance;
        }
    }
    GraphNode_t_BlockConnectionsInRadius_0041B730(node, 1.5f, playerPosition, nearest, &self->blockedConnections);
    blocking = 1;
    blockedAround = node;
}

// Leader memory ----------------------------------------------------------------------------------

// Writes the ids of all enemies the leader knows and returns how many there are.
// @fn 0x007B5560 al(ecx,s0,s1)
extern "C" uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                  int32_t* enemyIds)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (slot == kMaxLeaders) {
        return 0;
    }
    cAI_LeaderMemory_t* memory = self->leaders[slot];
    uint8_t count = 0;
    for (int32_t i = 0; i < kMaxEnemies; i++) {
        if (memory->enemies[i]) {
            enemyIds[count] = (int32_t)AITask_t_GetTargetId_0041D300(memory->enemies[i]);
            count++;
        }
    }
    return count;
}

// Copies what a leader knows about one enemy to `info`, or to a new contact when that is null.
// @fn 0x007B5AB0 eax(s0,s1:b,s2)
extern "C" AIContactInfo_t* cAI_LeaderMemoryManager_t_FillEnemyInfo_007B5AB0(cAI_LeaderMemory_t* memory, uint8_t slot,
                                                                             AIContactInfo_t* info)
{
    info = AllocFactIfNull_007BBD40(info);
    AiKnownTarget_t* target = (AiKnownTarget_t*)memory->enemies[slot];
    if (!target) {
        return info;
    }

    info->sightLevel = AiKnownTarget_t_GetSeenLevel_0046BA80(target);
    info->hearingLevel = AiKnownTarget_t_GetHeardLevel_0046BAA0(target);
    if ((int32_t)cAI_Goal_t_GetFlag30_0045E980(target)) {
        info->flags |= CONTACT_FLAG_2;
    } else {
        info->flags &= ~CONTACT_FLAG_2;
    }
    if ((int32_t)AiGoal_t_GetType_0046BAC0(target)) {
        info->flags |= CONTACT_FLAG_4;
    } else {
        info->flags &= ~CONTACT_FLAG_4;
    }
    info->observerId = (int32_t)AiKnownTarget_t_GetSourceEntity_0046BB10(target);
    AT(uint8_t, info, 0x1C) = AiKnownTarget_t_GetPursuerCount_0046BB30(target);
    if ((int32_t)Sub_0046BB20(target)) {
        info->flags |= CONTACT_FLAG_8;
    } else {
        info->flags &= ~CONTACT_FLAG_8;
    }
    AT(int32_t, info, 0x14) = AT(int32_t, target, 0xC8);

    GraphNode_t* node = AiKnownTarget_t_GetBestNode_0046BAD0(target);
    if (!node) {
        return info;
    }
    float* position = AiKnownTarget_t_GetBestPosition_0046BAF0(target);
    if (!position) {
        return info;
    }
    if (target->positionPredicted) {
        info->flags |= CONTACT_PREDICTED;
    } else {
        info->flags &= ~CONTACT_PREDICTED;
    }
    info->node = node;
    info->position = (Vec3*)position;
    return info;
}

// Perform sequence: working through the queue ----------------------------------------------------

// Updates a perform task if it works for this queue.
static void UpdateTask(cAI_PerformTaskQueue_t* queue, void* task)
{
    if (task && (cAI_PerformTaskQueue_t*)Sub_004271E0(task) == queue) {
        CallThis<void>(VFUNC(task, kVtUpdateTask), task);
    }
}

// Removes finished entries and starts new ones. Entry 1 may run next to entry 0 when it is sound or a
// reply. (00438F20 in the original, reached by a jump.)
static void UpdateEntries(cAI_PerformTaskQueue_t* queue)
{
    cAI_PerformQueueEntry_t* first = &queue->entries[0];
    cAI_PerformQueueEntry_t* second = &queue->entries[1];

    if (queue->numEntries == 0 || first->state == ENTRY_RUNNING) {
        return;
    }
    if (first->state == ENTRY_CANCELLED) {
        first->state = ENTRY_DONE;
    }
    if (first->state == ENTRY_DONE) {
        cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(queue, 0);
        if (queue->numEntries == 0) {
            cAI_PerformSequence_t_OnTaskComplete_004A3520(queue->sequence, queue->taskId);
            queue->taskId = 0;
            return;
        }
    }
    if (first->state == ENTRY_CANCELLED || first->state == ENTRY_DONE) {
        return;
    }
    if (first->state == ENTRY_NEW) {
        cAI_PerformTaskQueue_t_StartEntry_00438D60(queue, 0);
        return;
    }

    if (queue->numEntries == 1 || second->state == ENTRY_RUNNING) {
        return;
    }
    if (second->state == ENTRY_CANCELLED) {
        second->state = ENTRY_DONE;
    }
    if (second->state == ENTRY_DONE) {
        cAI_PerformTaskQueue_t_RemoveEntry_007B7D30(queue, 1);
        if (queue->numEntries == 1) {
            return;
        }
    }
    if (second->state == ENTRY_NEW && (second->type == ENTRY_AUDIO || second->type == ENTRY_REPLY)) {
        cAI_PerformTaskQueue_t_StartEntry_00438D60(queue, 1);
    }
}

// @fn 0x00435570 void(ecx)
extern "C" void cAI_PerformSequence_t_Update_00435570(cAI_PerformSequence_t* self)
{
    cAI_PerformTaskQueue_t* queue = self->queue;
    if (queue->numEntries == 0) {
        return;
    }
    UpdateTask(queue, queue->actionTask);
    UpdateTask(queue, queue->audioTask);
    UpdateTask(queue, queue->animTask);
    UpdateEntries(queue);
}

// Takes back a reply that still waits in the queue. Returns 1 when the reply was found.
// @fn 0x004355B0 eax(ecx,s0)
extern "C" int32_t cAI_PerformSequence_t_CancelReplyByCommsId_004355B0(cAI_PerformSequence_t* self, int32_t commsId)
{
    cAI_PerformTaskQueue_t* queue = self->queue;
    for (uint32_t i = 0; i < (uint32_t)queue->numEntries; i++) {
        cAI_PerformQueueEntry_t* entry = &queue->entries[i];
        if (entry->type != ENTRY_REPLY || entry->state == ENTRY_DONE || !entry->instruction) {
            continue;
        }
        AITaskParams_t* instruction = entry->instruction;
        AITask_t* task = AITaskParams_t_GetReplyTask_00427AA0(instruction);
        if (!task || (int32_t)aGEN_Array_IsAllocated_0056A9C0(task) != commsId) {
            continue;
        }
        if (entry->state != ENTRY_DONE) {
            entry->state = ENTRY_CANCELLED;
            AITask_t_Shutdown_0041D2A0(task);
            DeleteAITask_0045E340(task);
            AITaskParams_t_ClearReplyTask_00427A90(instruction);
        }
        return 1;
    }
    return 0;
}

// Perform sequence: speech -----------------------------------------------------------------------

// Picks at random one of the comms modules that have the request's speech type and suit its number of
// listeners. Null when the request has no speech type. As in the original, there is no check for
// "no module fits" (division by zero) or for more than 16 that do.
// @fn 0x004356D0 eax(s0)
extern "C" cAI_CommsModule* cAI_PerformSequence_t_SelectComms_004356D0(AISpeechRequest_t* request)
{
    cAI_CommsManager_t* manager = &g_AiCommsManager_006E5950;
    if ((int32_t)Sub_0046BB20(request) == 0) {
        return nullptr;
    }
    uint8_t numCandidates = 0;
    uint16_t candidates[16];
    int32_t speechType = (int32_t)Sub_0046BB20(request);
    g_NumCommsSelected_006E594C++;

    uint16_t numListeners = AISpeechRequest_t_GetListenerCount_00425FA0(request);
    bool one = numListeners == 1;
    bool upToThree = numListeners <= 3;
    bool several = numListeners > 1;
    bool fourOrMore = numListeners >= 4;

    for (uint16_t i = 0; i < manager->numModules; i++) {
        cAI_CommsModule* module = &manager->modules[i];
        if ((int32_t)cAI_Goal_t_GetPath_0045EA70(module) != speechType) {
            continue;
        }
        if ((one && cAI_CommsModule_HasPackSizeFlag_00460A50(module, PACK_ONE)) ||
            (upToThree && cAI_CommsModule_HasPackSizeFlag_00460A50(module, PACK_UP_TO_THREE)) ||
            (several && cAI_CommsModule_HasPackSizeFlag_00460A50(module, PACK_SEVERAL)) ||
            (fourOrMore && cAI_CommsModule_HasPackSizeFlag_00460A50(module, PACK_FOUR_OR_MORE)) ||
            cAI_CommsModule_HasPackSizeFlag_00460A50(module, PACK_ANY)) {
            candidates[numCandidates++] = i;
        }
    }
    uint32_t choice = (uint32_t)Random_00401000() % numCandidates;
    return &manager->modules[candidates[choice]];
}

// Queues the remaining instructions of a comms list, one entry each.
static void AddCommsList(cAI_PerformSequence_t* self, aAI_CommsInstructions* list, AISpeechRequest_t* request,
                         int32_t method)
{
    AITaskParams_t* instruction;
    while ((instruction = aAI_CommsInstructions_GetNextParams_0041D000(list, request)) != nullptr) {
        int32_t entryType = ENTRY_OTHER;
        if (instruction->type == INSTRUCTION_ANIM) {
            entryType = ENTRY_ANIM;
        } else if (instruction->type == INSTRUCTION_PHRASE) {
            entryType = ENTRY_AUDIO;
            AITaskParams_t_SetPhraseAudible_00427940(instruction, method);
        }
        cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, entryType, instruction);
    }
}

// Queues what comes before the module's own instructions, if there is a prefix that fits.
// @fn 0x007B63D0 void(ecx,s0,s1)
extern "C" void cAI_PerformSequence_t_AddCommsPrefix_007B63D0(cAI_PerformSequence_t* self, cAI_CommsModule* module,
                                                              AISpeechRequest_t* request)
{
    if ((int32_t)Sub_0046BB20(request) == 0) {
        return;
    }
    cAI_CommsPrefix* prefix =
        cAI_CommsManager_t_FindMatchingComms_007AFD20(&g_AiCommsManager_006E5950, module, request);
    if (!prefix) {
        return;
    }
    Sub_0041CBB0(prefix);
    int32_t method = (int32_t)Sub_00425D20(module);
    AddCommsList(self, prefix, request, method);
    Sub_0041CBD0(prefix);
}

// @fn 0x0046D990 void(ecx,s0,s1)
extern "C" void cAI_PerformSequence_t_AddCommsModule_0046D990(cAI_PerformSequence_t* self, cAI_CommsModule* module,
                                                              AISpeechRequest_t* request)
{
    if ((int32_t)Sub_0046BB20(request) == 0) {
        return;
    }
    int32_t method = (int32_t)Sub_00425D20(module);
    Sub_0041CBB0(module);
    AddCommsList(self, module, request, method);
    Sub_0041CBD0(module);
}

// Queues everything a speech request needs. Its priority decides whether the request itself says
// what to play or a comms module is chosen for it.
// @fn 0x007B66D0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddCommsInstructions_007B66D0(cAI_PerformSequence_t* self,
                                                                    AISpeechRequest_t* request)
{
    int32_t priority = (int32_t)AISpeechRequest_t_GetPriority_00426330(request);
    if (priority == 0 || priority == 0x06 || priority == 0x0B || priority == 0x0E) {
        cAI_PerformSequence_t_AddCommsStart_007B6370(self, request);
        cAI_PerformSequence_t_AddDirectComms_007B5EB0(self, request);
        cAI_PerformSequence_t_AddCommsEnd_004024C0(self);
        return;
    }
    if (priority == 0x0A) {
        cAI_PerformSequence_t_AddCommsStart_007B6370(self, request);
        cAI_PerformSequence_t_AddCommsAnim_007B6270(self, request);
        cAI_PerformSequence_t_AddSelectedComms_007B6690(self, request);
        cAI_PerformSequence_t_AddCommsEnd_004024C0(self);
        return;
    }
    cAI_CommsModule* module = cAI_PerformSequence_t_SelectComms_004356D0(request);
    cAI_PerformSequence_t_AddCommsStart_007B6370(self, request);
    cAI_PerformSequence_t_AddCommsPrefix_007B63D0(self, module, request);
    cAI_PerformSequence_t_AddCommsModule_0046D990(self, module, request);
    cAI_PerformSequence_t_AddCommsReplies_007B6550(self, request);
    cAI_PerformSequence_t_AddCommsEnd_004024C0(self);
    AISpeechRequest_t_ClearListeners_00426090(request);
}

// Perform sequence: tasks ------------------------------------------------------------------------

// Queues the instructions that carry out a task.
// @fn 0x00436480 void(ecx,s0,s1)
extern "C" void cAI_PerformSequence_t_AddTaskInstructions_00436480(cAI_PerformSequence_t* self, int32_t taskType,
                                                                   AITaskParams_t* params)
{
    switch (taskType) {
    case 0x00: cAI_PerformSequence_t_AddAction00_004356E0(self, params); break;
    case 0x01: cAI_PerformSequence_t_AddAction01_00435720(self, params); break;
    case 0x02: cAI_PerformSequence_t_AddGotoThenFollowPath_0042E480(self, params); break;
    case 0x03: cAI_PerformSequence_t_AddGotoThenAction00_004743C0(self, params); break;
    case 0x04: cAI_PerformSequence_t_AddAction09_004358D0(self, params); break;
    case 0x05: cAI_PerformSequence_t_AddAction04_00435810(self, params); break;
    case 0x06: cAI_PerformSequence_t_AddAction05_00435870(self, params); break;
    case 0x07: cAI_PerformSequence_t_AddAction06_00435930(self, params); break;
    case 0x08: cAI_PerformSequence_t_AddAction07_004359B0(self, params); break;
    case 0x09: cAI_PerformSequence_t_AddAction08_00435A10(self, params); break;
    case 0x0A: cAI_PerformSequence_t_AddAction0D_00435B80(self, params); break;
    case 0x0B: cAI_PerformSequence_t_AddAction0F_00435C40(self, params); break;
    case 0x0C: cAI_PerformSequence_t_AddAction0E_00435BE0(self, params); break;
    case 0x0D: cAI_PerformSequence_t_AddAction10_00435CC0(self, params); break;
    case 0x0E: cAI_PerformSequence_t_AddAction11_00435D20(self, params); break;
    case 0x0F: cAI_PerformSequence_t_AddAction12_00435DB0(self, params); break;
    case 0x10: cAI_PerformSequence_t_AddGotoPosition_004357B0(self, params); break;
    case 0x11: cAI_PerformSequence_t_AddGotoThenAction0A_004D0F60(self, params); break;
    case 0x12: cAI_PerformSequence_t_AddAction0B_00435AD0(self, params); break;
    case 0x13: cAI_PerformSequence_t_AddAction0C_00435B40(self, params); break;
    }
}

// Animation player -------------------------------------------------------------------------------

// @fn 0x007B6A60 eax(ecx)
extern "C" int32_t cAI_AnimPlayer_t_ChooseTalkAnim_007B6A60(cAI_AnimPlayer_t* self)
{
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);
    CCombat_t* combat = (CCombat_t*)ped->m_pAim;
    if ((int32_t)CCombat_t_HasMeleeWeapon_00496050(combat) == 0 && combat->weaponDrawn) {
        return 2;
    }
    PedCondition_t* condition = (PedCondition_t*)ped->aiTimers;
    if (condition && PedCondition_t_IsTimedStateActive_00474020(condition)) {
        return cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x6A, 0x6E, AT(int32_t, self, 0x30));
    }
    return cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x65, 0x69, AT(int32_t, self, 0x30));
}

// Stops the current animation. `finished` is 0 when it is broken off.
// @fn 0x00436910 void(ecx,s0)
extern "C" void cAI_AnimPlayer_t_Stop_00436910(cAI_AnimPlayer_t* self, int32_t finished)
{
    if (!finished) {
        CAutoPed* body = g_AiPeds_006E5A70[self->owner->id];
        if (body && body->m_pBodyAnim->currentState == kBodyState11) {
            CPedBodyAnim_t_TryChangeState_0048F5D0(body->m_pBodyAnim, 0);
        }
    }
    if (!self->active) {
        return;
    }

    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);
    AT(int32_t, self->owner, 0x238) = 0;
    AT(int32_t, self->owner, 0x23C) = 0;
    ped->autoPedFlags &= ~PED_FLAG_20;

    AIEntity_t* owner = self->owner;
    if (!owner->surpriseActive) {
        if (!owner->idleScriptedWeapon && owner->allowCombat) {
            CAutoPed_ClearFlags18_0043097C(ped);
        }
        if (!self->owner->gestureActive && !(ped->autoPedFlags & PED_FLAG_1000)) {
            ped->autoPedFlags &= ~PED_FLAG_10;
        }
    }

    if (self->playing) {
        if (self->purpose == 0) {
            AIEntity_t_SetIdleAimBlocked_0041DBE2(self->owner, 0);
        }
        if (AT(int32_t, self, 0x18) && self->scripted) {
            CPed_SetPedFlag_004F95C0(ped, kPedFlag400, 0);
        }
    }
    cAI_AnimPlayer_t_ResetState_0044DA30(StateOf(self));
}

// Keeps a copy of the instruction of an animation that could not be started yet.
// @fn 0x007B6D00 void(s0,s1)
extern "C" void CopyAnimInstruction_007B6D00(AnimState* state, AITaskParams_t* source)
{
    if (state->instruction) {
        return;
    }
    AITaskParams_t* copy = (AITaskParams_t*)CreateCommand_0046D670(INSTRUCTION_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(copy, AITaskParams_t_GetAnimPurpose_00427870(source));
    AITaskParams_t_SetAnimWaitMode_004278B0(copy, AITaskParams_t_GetAnimWaitMode_004278D0(source));
    AITaskParams_t_SetDuration_00427C80(copy, AITaskParams_t_GetDuration_00427D30(source));

    AIAnimData_t* sourceData = AITaskParams_t_GetAnimData_00428060(source);
    if (sourceData) {
        AIAnimData_t* data = (AIAnimData_t*)Mem_Alloc_00580ED0(sizeof(AIAnimData_t));
        if (data) {
            data->isActionAnim = 0;
            data->hasLoopTime = 0;
        }
        *data = *sourceData;  // not checked for null in the original either
        AITaskParams_t_SetAnimData_00428040(copy, data);
    }
    state->instruction = copy;
}

// Plays the upper body animation for the purpose of the instruction. Returns 0 when it could not be
// started; the instruction is then kept for another try.
// @fn 0x00436CD0 eax(ecx,s0,s1)
extern "C" int32_t cAI_AnimPlayer_t_PlayUpperBodyAnim_00436CD0(cAI_AnimPlayer_t* self, AITaskParams_t* instruction,
                                                               float* outLength)
{
    int32_t animId = 0;
    bool isIdle = false;
    int32_t scripted = 0;
    int32_t purpose = AITaskParams_t_GetAnimPurpose_00427870(instruction);
    switch (purpose) {
    case 0x00:
        animId = cAI_AnimPlayer_t_ChooseIdleAnim_007B6E70(self);
        isIdle = true;
        break;
    case 0x05:
    case 0x0E:
        animId = 0x199;
        break;
    case 0x0C:
        animId = 0x1A1;
        break;
    case 0x0F:
        animId = cAI_AnimPlayer_t_ChooseAnim19A_007B6F80(self);
        break;
    case 0x10:
        animId = 0x1A0;
        break;
    case 0x11:
        animId = cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x19E, 0x19F, -1);
        break;
    case 0x12:
        animId = cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x19C, 0x19D, -1);
        break;
    case 0x14:
    case 0x15:
    case 0x17:
        animId = cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x1A2, 0x1A4, -1);
        break;
    case 0x16:
        animId = cAI_AnimPlayer_t_ChooseRandomAnim_007B69F0(self, 0x1B0, 0x1B3, -1);
        break;
    case 0x18:
        animId = 0x19C;
        break;
    case 0x21:
        animId = AITaskParams_t_GetAnimData_00428060(instruction)->animId;
        scripted = 1;
        break;
    }

    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->owner);
    bool hasAnim = animId != 0;
    float length = 0.0f;
    int32_t started = 1;
    if (hasAnim && ((ped->autoPedFlags & PED_FLAG_2) || scripted)) {
        started = CPed_PlayTorsoIdleAnim_004F8C70(ped, animId, &length);
    }

    AnimState* state = StateOf(self);
    if (!state->active) {
        state->instruction = nullptr;
        state->unk_10 = 0;
        state->active = 1;
        state->animId = animId;
        state->scripted = scripted;
        state->purpose = purpose;
    }
    state->playing = started;
    if (!started) {
        CopyAnimInstruction_007B6D00(state, instruction);
        return 0;
    }

    if (hasAnim) {
        ped->autoPedFlags |= PED_FLAG_10;
        AT(int32_t, self->owner, 0x238) = 1;
        ped->autoPedFlags |= PED_FLAG_20;
    }
    if (scripted) {
        CAnimBlendAssociation_SetFinishCallback_004AADD0((CAnimBlendAssociation*)ped->m_pTorsoAnim->m_pCurAnim,
                                                         (word_t)&OnScriptText_005E09A0, (word_t)ped);
    }
    if (isIdle) {
        AIEntity_t_SetIdleAimBlocked_0041DBE2(self->owner, 1);
        if (hasAnim) {
            self->previousIdleAnim = animId;
        }
    }
    *outLength = length;
    return 1;
}

// Action performer -------------------------------------------------------------------------------

// Sends the character to the node and position of the instruction. Returns 1 when it is on its way
// (or busy with a use action), 0 when that failed.
// @fn 0x00437940 eax(ecx,s0)
extern "C" int32_t cAI_ActionPerformer_t_PerformGotoPosition_00437940(cAI_ActionPerformer_t* self,
                                                                      AITaskParams_t* instruction)
{
    if (self->owner->useActActive) {
        return 1;
    }
    void* node = AITaskParams_t_GetNode_00427330(instruction);
    Vec4* position = AITaskParams_t_GetPosition_00427510(instruction);
    float radius = AITaskParams_t_GetRadius_00427E50(instruction);
    CAutoPed* ped = (CAutoPed*)AIEntity_t_GetEntity_00420470(self->owner);
    // The original reads the sector before it checks that there is a character.
    bool useActD = AT(int32_t, instruction, 0x60) != 0 || ped->sectorId == -1;
    if (!ped) {
        return 0;
    }

    SyncIdleMovement_004C66C0(ped);
    if (useActD) {
        CAutoPed_GotoPositionActD_0051CC30(ped, node, position);
    } else {
        CAutoPed_GotoPosition_0051CB50(ped, node, position);
    }
    if (radius != 0.0f) {
        if (radius < 0.0f) {
            if (ped->motion) {
                CPedMotion_SetArriveDistancesTight_0049A790(ped->motion, 1);
            }
        } else {
            Sub_0051D210(ped, radius);
        }
    }
    if ((int32_t)Sub_0051D230(ped) != 0) {
        return 0;
    }
    cAI_ActionPerformer_t_SetMoveSpeed_007B7330(self, AITaskParams_t_GetMoveSpeedKind_004277C0(instruction));
    return 1;
}
