// Commands that the AI's idle, orbit, search and stop controllers give to their members: walking a
// path, patrolling, searching for the player, facing something; and how a patrol picks its next stop.
// A controller keeps 16 slots, one per entity; currentSlot is the slot being updated.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerOrbit.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_ControllerStop.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_IdleDefinition_t.h"
#include "mh2/classes/cAI_NodeQueue_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    // AIControllerSlot_t::status
    SLOT_RUNNING = 2,
    SLOT_SUCCEEDED = 4,

    // cAI_IdleDefinition_t::type
    IDLE_TYPE_PATH = 0,
    IDLE_TYPE_STAND = 1,
    IDLE_TYPE_FOLLOW = 2,
    IDLE_TYPE_WANDER = 3,
    IDLE_TYPE_PATROL = 4,
    IDLE_TYPE_GOTO_NODE = 5,
    IDLE_TYPE_EVENT = 6,

    // cAI_IdleSlot_t::subState
    IDLE_FOLLOW_NODE = 0,
    IDLE_FOLLOW_PATH = 1,
    IDLE_PATROL_TO_ENTITY = 5,
    IDLE_PATROL_FINISHED = 8,
    IDLE_RETURN_TO_NODE = 0x0D,
    IDLE_LOOK_AT_EVENT = 0x0F,

    // cAI_ControllerOrbit::subStates
    ORBIT_ORBITING = 0,

    // cAI_SearchSlot_t::subState
    SEARCH_GOTO_HIDING_SPOT = 1,
    SEARCH_LOOK_AROUND = 3,
    SEARCH_GOTO_NODE = 8,

    // cAI_ControllerStop::subStates
    STOP_STOPPED = 0,
    STOP_STANDING = 1,
    STOP_FACE_TARGET = 2,
    STOP_MELEE_VECTOR = 3,
    STOP_MOVE = 4,

    // Types of the commands that go to the entities
    COMMAND_STAND = 0,
    COMMAND_PATH = 3,
    COMMAND_GOTO = 5,
    COMMAND_ORBIT = 8,
    COMMAND_GOTO_COMBAT = 0x0D,

    REACTION_WALKING = 4,  // (?)
    REACTION_NONE = 7,

    SPEECH_TYPE_SEARCHING = 0x0D,

    CONNECTION_NORMAL = 1,

    MAX_CANDIDATES = 8,
    MAX_PATROL_TRIES = 5,
};

const float NO_DISTANCE = 99999.99f;

extern "C" {
extern uint8_t vt_CGraphPath_0063BC8C[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern float g_MaxPatrolDistanceSq_00688184;   // 300 units
extern float g_DarkLightThreshold_00693878;    // light under this is dark

int32_t Random_00401000();
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);

void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     void* request);
void CGraphPath_StepForward_004C6AB0(CGraphPath* self);
void CGraphPath_Dtor_004187B0(CGraphPath* self);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
GraphNode_t* Graph_FindObjectOwner_007A9550(CEntity* object, GraphNode_t* node);
int32_t Graph_CollectNearbyHideSpots_00417420(GraphNode_t* node, cAI_NodeQueue_t* objects, cAI_NodeQueue_t* darkNodes);
EnvironmentalExecution* EnvironmentalExecution_FindByNavNode_00537130(void* navNode);

// The linker folded these queue functions with those of other pointer queues.
cAI_NodeQueue_t* cAI_NodeQueue_t_Constructor_00428480(cAI_NodeQueue_t* self);
void cAI_NodeQueue_t_Init_007C6760(cAI_NodeQueue_t* self, uint16_t capacity);
void cAI_NodeQueue_t_Destructor_0045E440(cAI_NodeQueue_t* self);
uint16_t SortedArray_t_GetCount_00415560(cAI_NodeQueue_t* self);
int32_t SearchQueue_t_Pop_004592D0(cAI_NodeQueue_t* self, word_t* outItem);

void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, void* target, word_t a6);
void AITaskParams_t_SetPath_00489C14(AITaskParams_t* self, void* path);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetSecondPosition_00427570(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);

AISpeechRequest_t* AllocSpeechRequest_004902B0();
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, word_t speakerId, word_t priority);
// Folded with the setter of the request's speech type, which is what it does here.
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, word_t speechType);

void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_SetStateAndSightScale_00422640(AIEntity_t* self, int32_t state, float sightScale);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
word_t Sub_004226B0(AIEntity_t* self);
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);

void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t slot, word_t state);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
int32_t aAI_Controller_IsEntityBeyondRadius_0043CE20(aAI_Controller* self, uint8_t slot, const void* point, float radius);
int32_t aAI_Controller_UpdatePickupSearch_0043D700(aAI_Controller* self);
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
void aAI_Controller_StartReaction_0043C220(aAI_Controller* self, uint8_t slot);
void aAI_Controller_StartIdleAnim_007B9BB0(aAI_Controller* self, AIEntity_t* member, bool cancelReaction);
void aAI_Controller_StartSlotTimer1C_004BDFD0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotValue20_0043B920(aAI_Controller* self, uint8_t slot, word_t value);
void aAI_Controller_SetNoticeRangeType_0043B9E0(aAI_Controller* self, uint8_t slot, word_t type);
void aAI_Controller_StartNoticeTimer_007B9AD0(aAI_Controller* self, uint8_t slot, word_t unused);

// Also right for the orbit controller, which keeps its target in the same place.
CAutoPed* cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(aAI_Controller* self);

void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t slot, word_t subState);
void cAI_ControllerIdle_SetNode_0044B810(cAI_ControllerIdle* self, uint8_t slot, void* node);
void* cAI_ControllerIdle_GetNode_0044B870(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_SetAnimStarted_0044B8D0(cAI_ControllerIdle* self, uint8_t slot, word_t started);
void cAI_ControllerIdle_SetEntity28_0044BA60(cAI_ControllerIdle* self, uint8_t slot, void* entity);
void cAI_ControllerIdle_SetNodeToCurrent_007C02B0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_StartDurationTimer_007BFD80(cAI_ControllerIdle* self, uint8_t slot, uint16_t seconds);
void cAI_ControllerIdle_StartEventLookTimer_0044D830(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_FaceEvent_0044D210(cAI_ControllerIdle* self, uint8_t slot);
bool cAI_ControllerIdle_PickEntityAnim_0044C4A0(cAI_ControllerIdle* self);
int32_t cAI_ControllerIdle_PickPathDirection_0044CCE0(cAI_ControllerIdle* self, void* path, uint8_t slot);
int32_t cAI_ControllerIdle_IsNodeAreaAllowed_007C07C0(cAI_ControllerIdle* self, const GraphNode_t* node);
void cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(cAI_ControllerIdle* self, void* node);
void cAI_ControllerIdle_MarkEntityRecentlyUsed_007C0E40(cAI_ControllerIdle* self, void* entity);
void cAI_ControllerIdle_RemoveCandidateEntity_0044C320(cAI_ControllerIdle* self, void* entity);
CEntity* cAI_ControllerIdle_FindNearestCandidateEntity_0044CE70(cAI_ControllerIdle* self, float* outDistanceSq);
GraphNode_t* cAI_ControllerIdle_FindNearestCandidateNode_0044CFC0(cAI_ControllerIdle* self, float* outDistanceSq);
void cAI_ControllerIdle_GatherCandidates_007C1530(cAI_ControllerIdle* self, GraphNode_t* node);
void cAI_ControllerIdle_StartPatrolToNode_0044D4E0(cAI_ControllerIdle* self, GraphNode_t* node);
void cAI_ControllerIdle_StartWander_007C06A0(cAI_ControllerIdle* self);
void cAI_ControllerIdle_StartStand_0041B610(cAI_ControllerIdle* self, bool blocked);
void cAI_ControllerIdle_StartGotoIdleNode_0044BDC0(cAI_ControllerIdle* self);
void cAI_ControllerIdle_StartGotoEvent_0044C940(cAI_ControllerIdle* self);
void cAI_ControllerIdle_StartFollowNode_0044E8C0(cAI_ControllerIdle* self);
int32_t cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(cAI_CoordinateIdle* self, word_t entity);
int32_t cAI_CoordinateIdle_IsNodeRecentlyUsed_00458480(cAI_CoordinateIdle* self, word_t node);

// Shared by the guard and the search controller: writes the slot's sub state.
void cAI_ControllerGuard_SetSubState_00456F80(aAI_Controller* self, uint8_t slot, word_t subState);
word_t cAI_ControllerSearch_GetSubState_0044F140(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_SetAnimStarted_0044F2E0(cAI_ControllerSearch* self, uint8_t slot, word_t started);
bool cAI_ControllerSearch_PickEntityAnim_0044FA80(cAI_ControllerSearch* self);
void cAI_ControllerSearch_StartSearchTimer_004C54B0(cAI_ControllerSearch* self, uint8_t slot);
int32_t cAI_ControllerSearch_HandleBegin_004505B0(cAI_ControllerSearch* self);
int32_t cAI_ControllerSearch_HandleTaskSucceeded_00450670(cAI_ControllerSearch* self);
int32_t cAI_ControllerSearch_HandleTaskFailed_007C1650(cAI_ControllerSearch* self);
void cAI_ControllerSearch_UpdateExecuting_00450A00(cAI_ControllerSearch* self);
}
// @abi 0x00401000 eax()
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x004C6AB0 void(ecx)
// @abi 0x004187B0 void(ecx)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x007A9550 eax(s0,s1)
// @abi 0x00417420 eax(s0,s1,s2)
// @abi 0x00537130 eax(s0)
// @abi 0x00428480 eax(ecx)
// @abi 0x007C6760 void(ecx,s0:w)
// @abi 0x0045E440 void(ecx)
// @abi 0x00415560 ax(ecx)
// @abi 0x004592D0 eax(ecx,s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x00489C14 void(ecx,s0)
// @abi 0x004275E0 void(ecx,s0)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x004273A0 void(ecx,s0)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00427570 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x004902B0 eax()
// @abi 0x00425F20 void(ecx,s0,s1)
// @abi 0x005DF380 eax(ecx,s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x00422640 void(ecx,s0,s1)
// @abi 0x004204B0 eax(ecx)
// @abi 0x00420570 eax(ecx)
// @abi 0x004226B0 eax(ecx)
// @abi 0x007ADFA0 void(ecx,s0,s1)
// @abi 0x00434950 eax(ecx,s0,s1)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x004458C0 void(ecx,s0:b,s1)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x004346A0 eax(ecx)
// @abi 0x0043CE20 eax(ecx,s0:b,s1,s2)
// @abi 0x0043D700 eax(ecx)
// @abi 0x007B98D0 void(ecx,s0:b)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x0043C220 void(ecx,s0:b)
// @abi 0x007B9BB0 void(ecx,s0,s1:b)
// @abi 0x004BDFD0 void(ecx,s0:b)
// @abi 0x0043B920 void(ecx,s0:b,s1)
// @abi 0x0043B9E0 void(ecx,s0:b,s1)
// @abi 0x007B9AD0 void(ecx,s0:b,s1)
// @abi 0x0041CD06 eax(ecx)
// @abi 0x0044B400 void(ecx,s0:b,s1)
// @abi 0x0044B810 void(ecx,s0:b,s1)
// @abi 0x0044B870 eax(ecx,s0:b)
// @abi 0x0044B8D0 void(ecx,s0:b,s1)
// @abi 0x0044BA60 void(ecx,s0:b,s1)
// @abi 0x007C02B0 void(ecx,s0:b)
// @abi 0x007BFD80 void(ecx,s0:b,s1:w)
// @abi 0x0044D830 void(ecx,s0:b)
// @abi 0x0044D210 void(ecx,s0:b)
// @abi 0x0044C4A0 al(ecx)
// @abi 0x0044CCE0 eax(ecx,s0,s1:b)
// @abi 0x007C07C0 eax(ecx,s0)
// @abi 0x0044C170 void(ecx,s0)
// @abi 0x007C0E40 void(ecx,s0)
// @abi 0x0044C320 void(ecx,s0)
// @abi 0x0044CE70 eax(ecx,s0)
// @abi 0x0044CFC0 eax(ecx,s0)
// @abi 0x007C1530 void(ecx,s0)
// @abi 0x0044D4E0 void(ecx,s0)
// @abi 0x007C06A0 void(ecx)
// @abi 0x0041B610 void(ecx,s0:b)
// @abi 0x0044BDC0 void(ecx)
// @abi 0x0044C940 void(ecx)
// @abi 0x004584E0 eax(ecx,s0)
// @abi 0x00458480 eax(ecx,s0)
// @abi 0x00456F80 void(ecx,s0:b,s1)
// @abi 0x0044F140 eax(ecx,s0:b)
// @abi 0x0044F2E0 void(ecx,s0:b,s1)
// @abi 0x0044FA80 al(ecx)
// @abi 0x004C54B0 void(ecx,s0:b)
// @abi 0x004505B0 eax(ecx)
// @abi 0x00450670 eax(ecx)
// @abi 0x007C1650 eax(ecx)
// @abi 0x00450A00 void(ecx)

static inline cAI_IdleDefinition_t* Definition(cAI_ControllerIdle* self)
{
    return (cAI_IdleDefinition_t*)self->definition;
}

static inline GraphNode_t* IdleNode(cAI_ControllerIdle* self)
{
    return (GraphNode_t*)Definition(self)->node;
}

// The candidates are pointers, whatever the header calls them.
static inline word_t* CandidateEntities(cAI_ControllerIdle* self)
{
    return &AT(word_t, self, 0x918);
}

static inline word_t* CandidateNodes(cAI_ControllerIdle* self)
{
    return &AT(word_t, self, 0x93C);
}

// Where a member stands: the translation of its clump's frame matrix. Null without a ped.
static inline const Vec4* MemberPosition(const AIEntity_t* member)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[member->id];
    return ped ? &AT(const Vec4, *(uint8_t**)ped->clump, 0x70) : nullptr;
}

static inline int32_t CurrentEntityId(aAI_Controller* self)
{
    return self->ids[self->currentSlot];
}

// Marks the current slot as running a new command.
static inline void BeginCommand(aAI_Controller* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
}

static inline AITaskParams_t* NewCommand(word_t type, word_t a2, word_t a3 = 2, void* target = nullptr, word_t a6 = 0)
{
    void* command = CreateCommand_0046D670(type);
    SetupCommand_0043BB20(command, a2, a3, 2, target, a6);
    return (AITaskParams_t*)command;
}

static inline void QueueForEntity(aAI_Controller* self, int32_t entityId, AITaskParams_t* command)
{
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
}

// Queues the command for the member in the current slot; returns that member.
static inline AIEntity_t* QueueForCurrentMember(aAI_Controller* self, AITaskParams_t* command)
{
    int32_t entityId = CurrentEntityId(self);
    QueueForEntity(self, entityId, command);
    return g_AiEntities_006E5B74[entityId];
}

static inline void FaceFrom(AIEntity_t* member, const void* target, const Vec4* position)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, target, position);
    AIEntity_t_SetHeading_00422B80(member, &direction, 0);
}

// ---------------------------------------------------------------- paths

static inline PtrList_t* PathNodes(CGraphPath* path)
{
    return (PtrList_t*)path->Nodes;
}

static inline GraphNode_t* NodeAt(const PtrListNode_t* listNode)
{
    return listNode ? (GraphNode_t*)listNode->data : nullptr;
}

static inline void ConstructPath(CGraphPath* path)
{
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    PtrList_t* nodes = PathNodes(path);
    nodes->count = 0;
    nodes->head = nullptr;
    nodes->tail = nullptr;
    nodes->cursor = nullptr;
    String_t_String_t_005FDA60((String_t*)&path->Name);
    path->IsNamed = 0;
    path->IsOpen = 1;
    path->TotalCost = 0;
}

// The path's destructor where the original has it inline.
static inline void DestroyPath(CGraphPath* path)
{
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40((String_t*)&path->Name);
    PtrList_t_Clear_00605A80(PathNodes(path));
}

static inline void DropFirstNode(CGraphPath* path)
{
    LinkedList_t_Remove_004EBA80(PathNodes(path), PathNodes(path)->head);
    path->TotalCost = 0;  // to be worked out again
}

// ---------------------------------------------------------------- cAI_ControllerIdle

// Makes the current member walk the path of its idle definition.
// @fn 0x007C0EA0 void(ecx)
extern "C" void cAI_ControllerIdle_StartPathIdle_007C0EA0(cAI_ControllerIdle* self)
{
    void* path = Definition(self)->path;
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_FOLLOW_PATH);
    AITaskParams_t* command = NewCommand(COMMAND_PATH, 2);
    AT(int32_t, command, 0x60) = Definition(self)->taskValue60;
    AITaskParams_t_SetPath_00489C14(command, path);
    AITaskParams_t_SetReversePath_004275E0(
        command, cAI_ControllerIdle_PickPathDirection_0044CCE0(self, path, self->currentSlot));
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    if (Definition(self)->dontRun != 0) {
        AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    }
    AIEntity_t* member = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x14);
}

// Sends the current member on its patrol to an entity. When that has animations to use there, the
// member goes all the way to its node and starts the one that was picked.
// @fn 0x0044D6F0 void(ecx,s0)
extern "C" void cAI_ControllerIdle_StartPatrolToEntity_0044D6F0(cAI_ControllerIdle* self, CEntity* entity)
{
    bool animPicked = cAI_ControllerIdle_PickEntityAnim_0044C4A0(self);
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_PATROL_TO_ENTITY);
    cAI_ControllerIdle_SetAnimStarted_0044B8D0(self, self->currentSlot, 0);
    cAI_ControllerIdle_SetEntity28_0044BA60(self, self->currentSlot, entity);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10);
    AITaskParams_t_SetNode_004272B0(command,
                                    Graph_FindObjectOwner_007A9550(entity, (GraphNode_t*)self->currentNode));
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);

    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (animPicked) {
        AITaskParams_t_SetRadius_00427DB0(command, 0.0f);
        aAI_Controller_StartIdleAnim_007B9BB0(self, member, true);
    } else {
        AITaskParams_t_SetRadius_00427DB0(command, 0.4f);
    }
    QueueForEntity(self, entityId, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x22);
    cAI_ControllerIdle_MarkEntityRecentlyUsed_007C0E40(self, entity);
    cAI_ControllerIdle_RemoveCandidateEntity_0044C320(self, entity);
}

// Makes the current member stand and look towards an event for a while.
// @fn 0x007C1070 void(ecx)
extern "C" void cAI_ControllerIdle_StartLookAtEvent_007C1070(cAI_ControllerIdle* self)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_LOOK_AT_EVENT);
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0);
    int32_t entityId = CurrentEntityId(self);
    QueueForEntity(self, entityId, command);
    cAI_ControllerIdle_StartEventLookTimer_0044D830(self, self->currentSlot);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x39);
    cAI_ControllerIdle_FaceEvent_0044D210(self, self->currentSlot);
}

// Adds the hiding places and the dark nodes next to a node to the candidates of the patrol, except
// those the coordinator used lately.
// @fn 0x007C1300 void(ecx,s0)
extern "C" void cAI_ControllerIdle_GatherDarkNeighbours_007C1300(cAI_ControllerIdle* self, GraphNode_t* node)
{
    cAI_NodeQueue_t objects;
    cAI_NodeQueue_t_Constructor_00428480(&objects);
    cAI_NodeQueue_t_Init_007C6760(&objects, MAX_CANDIDATES);
    cAI_NodeQueue_t darkNodes;
    cAI_NodeQueue_t_Constructor_00428480(&darkNodes);
    cAI_NodeQueue_t_Init_007C6760(&darkNodes, MAX_CANDIDATES);

    cAI_CoordinateIdle* coordinator = (cAI_CoordinateIdle*)self->coordinator;
    if (Graph_CollectNearbyHideSpots_00417420(node, &objects, &darkNodes)) {
        while (SortedArray_t_GetCount_00415560(&objects) != 0) {
            word_t object = 0;
            SearchQueue_t_Pop_004592D0(&objects, &object);
            if (!cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(coordinator, object)) {
                CandidateEntities(self)[self->numCandidateEntities] = object;
                self->numCandidateEntities++;
            }
        }
        while (SortedArray_t_GetCount_00415560(&darkNodes) != 0) {
            word_t darkNode = 0;
            SearchQueue_t_Pop_004592D0(&darkNodes, &darkNode);
            if (!cAI_CoordinateIdle_IsNodeRecentlyUsed_00458480(coordinator, darkNode)) {
                CandidateNodes(self)[self->numCandidateNodes] = darkNode;
                self->numCandidateNodes++;
            }
        }
    }
    cAI_NodeQueue_t_Destructor_0045E440(&objects);
    cAI_NodeQueue_t_Destructor_0045E440(&darkNodes);
}

// Moves the patrol on from a node towards the node of the idle definition: to the first node on the
// way with something around it to go to. The goal itself becomes the candidate when nothing else is
// left. The patrol is finished when the node is the goal or there is no way to it.
// @fn 0x0044E060 void(ecx,s0)
extern "C" void cAI_ControllerIdle_AdvancePatrolPath_0044E060(cAI_ControllerIdle* self, GraphNode_t* from)
{
    if (!IdleNode(self)) {
        return;
    }
    if (from == IdleNode(self)) {
        self->patrolFinished = 1;
        cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(self, IdleNode(self));
        return;
    }

    CGraphPath path;
    ConstructPath(&path);
    if (!CGraphPath_FindPath_0041A180(&path, from, IdleNode(self), CONNECTION_NORMAL, nullptr)) {
        self->patrolFinished = 1;
        cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(self, IdleNode(self));
        DestroyPath(&path);
        return;
    }

    PtrList_t* nodes = PathNodes(&path);
    self->currentNode = NodeAt(nodes->head);  // where it already is
    DropFirstNode(&path);
    self->currentNode = NodeAt(nodes->head);
    while (self->currentNode) {
        DropFirstNode(&path);
        cAI_ControllerIdle_GatherCandidates_007C1530(self, (GraphNode_t*)self->currentNode);
        if (self->numCandidateEntities > 0 || self->numCandidateNodes > 0) {
            CGraphPath_Dtor_004187B0(&path);
            return;
        }
        if (self->currentNode == IdleNode(self)) {
            self->numCandidateNodes++;
            CandidateNodes(self)[0] = (word_t)self->currentNode;
            CGraphPath_Dtor_004187B0(&path);
            return;
        }
        self->currentNode = NodeAt(nodes->head);
    }

    self->currentNode = IdleNode(self);
    cAI_ControllerIdle_GatherCandidates_007C1530(self, IdleNode(self));
    if (self->numCandidateEntities == 0 && self->numCandidateNodes == 0) {
        CandidateNodes(self)[0] = (word_t)self->currentNode;
        self->numCandidateNodes = 1;
    }
    CGraphPath_Dtor_004187B0(&path);
}

// The last node on the way to the node of the idle definition that can be reached through the dark
// only. The start itself when the next one is lit, or when there is no way.
// @fn 0x0044E220 eax(ecx,s0)
extern "C" GraphNode_t* cAI_ControllerIdle_GetNextNodeToIdleNode_0044E220(cAI_ControllerIdle* self, GraphNode_t* from)
{
    GraphNode_t* goal = IdleNode(self);
    if (from == goal) {
        return from;
    }

    CGraphPath path;
    ConstructPath(&path);
    GraphNode_t* result = from;
    if (CGraphPath_FindPath_0041A180(&path, from, goal, CONNECTION_NORMAL, nullptr)) {
        PtrList_t* nodes = PathNodes(&path);
        float darkLight = g_DarkLightThreshold_00693878;
        nodes->cursor = nodes->head;
        while (GraphNode_t* node = NodeAt(nodes->cursor)) {
            float light = node->ForceLit != 0 ? 1.0f : node->Light;
            if (darkLight < light) {
                break;
            }
            result = node;
            CGraphPath_StepForward_004C6AB0(&path);
        }
    }
    DestroyPath(&path);
    return result;
}

static inline void EndPatrol(cAI_ControllerIdle* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_SUCCEEDED);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_PATROL_FINISHED);
}

// Sends the current member to the nearest candidate of its patrol, an entity or a node. While there
// is none within reach the patrol moves on along its way, for at most five tries in all.
// @fn 0x0044E310 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_PickNextPatrolTarget_0044E310(cAI_ControllerIdle* self, uint8_t numTries)
{
    for (; numTries < MAX_PATROL_TRIES; numTries++) {
        aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
        AIEntity_t* member = g_AiEntities_006E5B74[CurrentEntityId(self)];
        AIEntity_t_SetStateAndSightScale_00422640(member, 1, 0.0f);

        CEntity* entity = nullptr;
        float entityDistanceSq = NO_DISTANCE;
        if (self->numCandidateEntities > 0) {
            entity = cAI_ControllerIdle_FindNearestCandidateEntity_0044CE70(self, &entityDistanceSq);
        }
        GraphNode_t* node = nullptr;
        float nodeDistanceSq = NO_DISTANCE;
        if (self->numCandidateNodes > 0) {
            node = cAI_ControllerIdle_FindNearestCandidateNode_0044CFC0(self, &nodeDistanceSq);
        }

        float maxDistanceSq = g_MaxPatrolDistanceSq_00688184;
        if (entityDistanceSq < maxDistanceSq || nodeDistanceSq < maxDistanceSq) {
            if (entityDistanceSq <= nodeDistanceSq) {
                self->currentEntity = entity;
                cAI_ControllerIdle_StartPatrolToEntity_0044D6F0(self, entity);
            } else {
                self->currentEntity = nullptr;
                cAI_ControllerIdle_StartPatrolToNode_0044D4E0(self, node);
            }
            return;
        }

        if (self->currentNode == IdleNode(self)) {
            self->patrolFinished = 1;
        }
        if (self->patrolFinished != 0) {
            EndPatrol(self);
            return;
        }
        GraphNode_t* memberNode = AIEntity_t_GetCurrentNode_004204B0(member);
        if (!memberNode) {
            EndPatrol(self);
            return;
        }
        cAI_ControllerIdle_AdvancePatrolPath_0044E060(self, memberNode);
    }
    EndPatrol(self);
    cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(self, IdleNode(self));
}

// Sends the current member, crouched, back towards the node of its idle definition, as far as the
// way there is dark.
// @fn 0x0044E4D0 void(ecx)
extern "C" void cAI_ControllerIdle_StartReturnToNode_0044E4D0(cAI_ControllerIdle* self)
{
    GraphNode_t* slotNode = (GraphNode_t*)cAI_ControllerIdle_GetNode_0044B870(self, self->currentSlot);
    GraphNode_t* node = cAI_ControllerIdle_GetNextNodeToIdleNode_0044E220(self, slotNode);
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_RETURN_TO_NODE);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    command->crouch = 1;
    AITaskParams_t_SetRadius_00427DB0(command, -1.0f);
    int32_t entityId = CurrentEntityId(self);
    QueueForEntity(self, entityId, command);
    cAI_ControllerIdle_SetNode_0044B810(self, self->currentSlot, node);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x37);
}

// Starts what the idle definition says for the current member, and the timer for how long: a random
// time from its minimum up to its maximum. A patrol to a node outside the allowed areas ends at once,
// without a timer.
// @fn 0x0044E7A0 void(ecx)
extern "C" void cAI_ControllerIdle_StartIdle_0044E7A0(cAI_ControllerIdle* self)
{
    uint16_t minTime = Definition(self)->minTime;
    uint16_t maxTime = Definition(self)->maxTime;
    switch (Definition(self)->type) {
    case IDLE_TYPE_PATH:
        cAI_ControllerIdle_StartPathIdle_007C0EA0(self);
        break;
    case IDLE_TYPE_STAND:
        cAI_ControllerIdle_StartStand_0041B610(self, false);
        break;
    case IDLE_TYPE_FOLLOW:
        cAI_ControllerIdle_StartFollowNode_0044E8C0(self);
        break;
    case IDLE_TYPE_WANDER:
        cAI_ControllerIdle_StartWander_007C06A0(self);
        break;
    case IDLE_TYPE_PATROL:
        aAI_Controller_SetNoticeRangeType_0043B9E0(self, self->currentSlot, 0);
        if (!cAI_ControllerIdle_IsNodeAreaAllowed_007C07C0(self, IdleNode(self))) {
            EndPatrol(self);
            cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(self, IdleNode(self));
            return;
        }
        cAI_ControllerIdle_PickNextPatrolTarget_0044E310(self, 0);
        break;
    case IDLE_TYPE_GOTO_NODE:
        cAI_ControllerIdle_StartGotoIdleNode_0044BDC0(self);
        cAI_ControllerIdle_SetNodeToCurrent_007C02B0(self, self->currentSlot);
        break;
    case IDLE_TYPE_EVENT:
        cAI_ControllerIdle_StartGotoEvent_0044C940(self);
        break;
    }

    uint16_t range = (uint16_t)(maxTime - minTime);
    uint32_t extra = range != 0 ? (uint32_t)Random_00401000() % range : 0;
    cAI_ControllerIdle_StartDurationTimer_007BFD80(self, self->currentSlot, (uint16_t)(minTime + extra));
}

// Sends the current member to the node of its idle definition; without a node its task counts as
// done. The word at +34 of the definition turns this into the other way of going to the node.
// @fn 0x0044E8C0 void(ecx)
extern "C" void cAI_ControllerIdle_StartFollowNode_0044E8C0(cAI_ControllerIdle* self)
{
    if (AT(int32_t, Definition(self), 0x34) != 0) {
        Definition(self)->type = IDLE_TYPE_GOTO_NODE;
        cAI_ControllerIdle_StartIdle_0044E7A0(self);
        return;
    }

    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_FOLLOW_NODE);
    GraphNode_t* node = IdleNode(self);
    if (!node) {
        CallThis<void>(VFUNC(self, 0x18), self, (int32_t)self->currentSlot);  // the command succeeded
        return;
    }
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    AITaskParams_t_SetRadius_00427DB0(command, 0.4f);
    AIEntity_t* member = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x13);
}

// ---------------------------------------------------------------- cAI_ControllerOrbit

// Makes the current member circle the target. The command itself also gets the target when that is
// an enemy of the pack's leader.
// @fn 0x0044EB70 void(ecx)
extern "C" void cAI_ControllerOrbit_StartOrbit_0044EB70(cAI_ControllerOrbit* self)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, ORBIT_ORBITING);

    int32_t leaderId = AT(int32_t, self->pack, 0x10);
    int32_t targetId = CallThis<int32_t>(VFUNC(self, 0x20), self);
    CAutoPed* enemy = nullptr;
    if (cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, targetId)) {
        enemy = cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(self);
    }

    AITaskParams_t* command = NewCommand(COMMAND_ORBIT, 7, 2, enemy);
    AITaskParams_t_SetTarget_004273A0(command, cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(self));
    AITaskParams_t_SetRadius_00427DB0(command, self->radius);
    // The header calls +528 a distance, but it goes out as the duration.
    AITaskParams_t_SetDuration_00427C80(command, (int32_t)(int64_t)AT(float, self, 0x528));
    AIEntity_t* member = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x2D);
}

// ---------------------------------------------------------------- cAI_ControllerSearch

// Sends the current member to the search node, with a reaction on the way. If it is there already
// the coordinator hears of it instead.
// @fn 0x0044F700 void(ecx)
extern "C" void cAI_ControllerSearch_StartGotoSearchNode_0044F700(cAI_ControllerSearch* self)
{
    void* node = self->node;
    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (!aAI_Controller_IsEntityBeyondRadius_0043CE20(self, self->currentSlot, node, 1.0f)) {
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        return;
    }

    BeginCommand(self);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, SEARCH_GOTO_NODE);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->run);
    AITaskParams_t_SetRadius_00427DB0(command, 1.0f);
    QueueForEntity(self, entityId, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x49);

    aAI_Controller_StartSlotTimer1C_004BDFD0(self, self->currentSlot);
    aAI_Controller_SetSlotValue20_0043B920(self, self->currentSlot, 0);
    aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
    self->reactionType = REACTION_NONE;
    aAI_Controller_SetReactionType_0043B520(self, REACTION_WALKING);
    aAI_Controller_StartReaction_0043C220(self, self->currentSlot);
}

// Sends the current member to the node of the hiding place. When that has animations to use there,
// the member goes all the way and starts the one that was picked.
// @fn 0x00450220 void(ecx)
extern "C" void cAI_ControllerSearch_StartGotoHidingSpot_00450220(cAI_ControllerSearch* self)
{
    bool animPicked = cAI_ControllerSearch_PickEntityAnim_0044FA80(self);
    BeginCommand(self);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, SEARCH_GOTO_HIDING_SPOT);
    cAI_ControllerSearch_SetAnimStarted_0044F2E0(self, self->currentSlot, 0);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10);
    AITaskParams_t_SetNode_004272B0(command, self->node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->run);

    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (animPicked) {
        AITaskParams_t_SetRadius_00427DB0(command, 0.0f);
        aAI_Controller_StartIdleAnim_007B9BB0(self, member, false);
    } else {
        AITaskParams_t_SetRadius_00427DB0(command, 0.4f);
    }
    QueueForEntity(self, entityId, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x22);
}

// The current member stays where it is and looks to the search node while the search timer runs.
// @fn 0x00450320 void(ecx)
extern "C" void cAI_ControllerSearch_StartLookAround_00450320(cAI_ControllerSearch* self)
{
    BeginCommand(self);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, SEARCH_LOOK_AROUND);
    aAI_Controller_SetNoticeRangeType_0043B9E0(self, self->currentSlot, self->value66C != 0 ? 2 : 1);
    aAI_Controller_StartNoticeTimer_007B9AD0(self, self->currentSlot, 0);
    cAI_ControllerSearch_StartSearchTimer_004C54B0(self, self->currentSlot);
    AIEntity_t* member = g_AiEntities_006E5B74[CurrentEntityId(self)];
    AIEntity_t_SetDebugState_004207B0(member, 0x29);

    const Vec4* position = MemberPosition(member);
    if (position) {
        FaceFrom(member, self->node, position);
    }
}

// Whether the slot's member is close to the search node with nothing in between: within 4 units, 1
// when the node is dark (without a node: when 004226B0 says so of the member), 1.5 at an execution
// spot.
// @fn 0x00450410 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerSearch_IsNearSearchNode_00450410(cAI_ControllerSearch* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return 0;
    }
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (!member) {
        return 0;
    }

    bool dark = self->node ? GraphNode_t_IsDark_0041A3D0((GraphNode_t*)self->node) != 0
                           : Sub_004226B0(member) != 0;
    float radius = dark ? 1.0f : 4.0f;
    if (EnvironmentalExecution_FindByNavNode_00537130(self->node)) {
        radius = 1.5f;
    }

    const Vec4* position = MemberPosition(member);
    if (!position) {
        return 0;
    }
    // The original does not check here that there is a node.
    float distanceSq = Vec3DistanceSquared_00415C60(position, self->node);
    if (radius * radius < distanceSq) {
        return 0;
    }
    Vec4 eyes = *position;
    eyes.y += 1.0f;
    return IsLineBlocked_00416420(&eyes, (const Vec4*)self->node, false) == 0;
}

// Now and then, every 10 to 24 seconds with a chance of one in five, the searching member says
// something; not while it looks around. (The original has this at 0044FC20.)
static void UpdateSearchSpeech(cAI_ControllerSearch* self)
{
    if (cAI_ControllerSearch_GetSubState_0044F140(self, self->currentSlot) == SEARCH_LOOK_AROUND) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t speechTime = (uint32_t)self->speechTimer;
    bool speak = false;
    if (speechTime != 0) {
        speak = cGEN_Timer_t_HasPassed_00569AB0(speechTime) && (uint32_t)Random_00401000() % 5 == 0;
        if (speak) {
            AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
            int32_t entityId = CurrentEntityId(self);
            AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, 4);
            CEScriptManager_SetOnHunterIdle_005DF380(request, SPEECH_TYPE_SEARCHING);
            AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
        }
    }
    if (speechTime == 0 || speak) {
        uint8_t delay = (uint8_t)((uint32_t)Random_00401000() % 15 + 10);
        self->speechTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(delay);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Updates the current slot: the first handler that has something to do ends the update.
// @fn 0x00450D20 void(ecx)
extern "C" void cAI_ControllerSearch_UpdateSlot_00450D20(cAI_ControllerSearch* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) ||
        aAI_Controller_UpdatePickupSearch_0043D700(self) ||
        cAI_ControllerSearch_HandleBegin_004505B0(self) ||
        cAI_ControllerSearch_HandleTaskSucceeded_00450670(self) ||
        cAI_ControllerSearch_HandleTaskFailed_007C1650(self)) {
        return;
    }
    cAI_ControllerSearch_UpdateExecuting_00450A00(self);
    UpdateSearchSpeech(self);
}

// ---------------------------------------------------------------- cAI_ControllerStop

// Makes the current member stand. The command's third setup word is 0 when it holds a gun, else 2.
static inline void StartStop(cAI_ControllerStop* self, word_t subState, int32_t debugState)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, subState);
    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    word_t a3 = AIEntity_t_IsHoldingGun_00420570(member) ? 0 : 2;
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0, a3);
    QueueForEntity(self, entityId, command);
    AIEntity_t_SetDebugState_004207B0(member, debugState);
}

// @fn 0x007C1AB0 void(ecx)
extern "C" void cAI_ControllerStop_StartStopMode1_007C1AB0(cAI_ControllerStop* self)
{
    StartStop(self, STOP_STOPPED, 0x1E);
}

// @fn 0x007C1BF0 void(ecx)
extern "C" void cAI_ControllerStop_StartStopMode2_007C1BF0(cAI_ControllerStop* self)
{
    StartStop(self, STOP_STANDING, 0x2A);
}

// Sends the current member to the node to attack hand to hand from the given position.
// @fn 0x007C1D40 void(ecx)
extern "C" void cAI_ControllerStop_StartMeleeAttackVector_007C1D40(cAI_ControllerStop* self)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, STOP_MELEE_VECTOR);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO_COMBAT, 0x0D);
    AITaskParams_t_SetNode_004272B0(command, self->node);
    AITaskParams_t_SetPosition_00427460(command, (const Vec4*)self->position);
    AIEntity_t* member = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x32);
}

// Sends the current member, ready to fight, to the node; without one it stays at its own node and
// position. The controller's position goes along as the second one.
// @fn 0x00451400 void(ecx)
extern "C" void cAI_ControllerStop_StartMoveToPosition_00451400(cAI_ControllerStop* self)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, STOP_MOVE);
    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    AITaskParams_t* command = NewCommand(COMMAND_GOTO_COMBAT, 0x0F);
    if (self->node) {
        AITaskParams_t_SetNode_004272B0(command, self->node);
        Vec4 position = *(const Vec4*)self->node;  // a node starts with its position
        position.y -= 1.0f;
        AITaskParams_t_SetPosition_00427460(command, &position);
    } else {
        AITaskParams_t_SetNode_004272B0(command, AIEntity_t_GetCurrentNode_004204B0(member));
        AITaskParams_t_SetPosition_00427460(command, MemberPosition(member));
    }
    AITaskParams_t_SetSecondPosition_00427570(command, (const Vec4*)self->position);
    AITaskParams_t_SetRadius_00427DB0(command, 100.0f);
    QueueForEntity(self, entityId, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x33);
}

// Makes the current member stand and turn to the controller's position.
// @fn 0x00451920 void(ecx)
extern "C" void cAI_ControllerStop_StartFacePosition_00451920(cAI_ControllerStop* self)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, STOP_STANDING);
    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0);
    QueueForEntity(self, entityId, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x2B);
    // Without a ped the original hands a null position to the subtraction.
    FaceFrom(member, self->position, MemberPosition(member));
}

// The current member stands and faces the target ped. (The original has this at 00451220.)
static void StartFaceTarget(cAI_ControllerStop* self)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, STOP_FACE_TARGET);
    CAutoPed* target = g_AiPeds_006E5A70[self->targetEntityId];
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0, 0, target, 1);
    AIEntity_t* member = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x0F);
}

// The current member goes to the node and faces the target ped. (The original has this at 004512B0.)
static void StartGotoNodeFacingTarget(cAI_ControllerStop* self)
{
    BeginCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, STOP_FACE_TARGET);
    CAutoPed* target = g_AiPeds_006E5A70[self->targetEntityId];
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10, 0, target, 1);
    AITaskParams_t_SetNode_004272B0(command, self->node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    AIEntity_t* member = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(member, 0x10);
}

// Makes the current member face the target ped, going to the node first when it is not within the
// controller's radius of it.
// @fn 0x00451A10 void(ecx)
extern "C" void cAI_ControllerStop_StartFaceNode_00451A10(cAI_ControllerStop* self)
{
    if (!self->node) {
        StartFaceTarget(self);
        return;
    }
    const AIEntity_t* member = g_AiEntities_006E5B74[CurrentEntityId(self)];
    if (!member) {
        return;
    }
    const Vec4* position = MemberPosition(member);
    if (!position) {
        return;
    }
    if (Vec3DistanceSquared_00415C60(position, self->node) < self->radiusSq) {
        StartFaceTarget(self);
    } else {
        StartGotoNodeFacingTarget(self);
    }
}
