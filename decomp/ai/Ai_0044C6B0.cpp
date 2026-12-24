// Parts of three AI controllers. Idle: task results, facing events, patrol bookkeeping and the
// per-frame update. Orbit: everything but the orbit command itself. Search: the per-slot timers,
// standing still, search animations and speech.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerOrbit.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_HelpRequest_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_NodeQueue_t.h"
#include "mh2/classes/cAI_SearchSlot_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    // AIControllerSlot_t::status
    SLOT_PENDING = 1,
    SLOT_RUNNING = 2,
    SLOT_FAILED = 3,
    SLOT_SUCCEEDED = 4,

    // cAI_IdleSlot_t::subState
    IDLE_SUBSTATE_FOLLOW_PATH = 1,  // (?) the only one whose failure advances the path retry
    IDLE_SUBSTATE_NONE = 0x12,

    // cAI_IdleSlot_t::pathRetryPhase
    PATH_RETRY_START = 0,
    PATH_RETRY_FIRST = 1,
    PATH_RETRY_SECOND = 2,
    PATH_RETRY_LAST = 3,
    PATH_RETRY_NONE = 4,

    ORBIT_SUBSTATE_NONE = 1,

    // cAI_SearchSlot_t::subState
    SEARCH_SUBSTATE_STAND = 0,
    SEARCH_SUBSTATE_ANIM = 4,
    SEARCH_SUBSTATE_ANIM_ALT = 7,

    // Types of the commands that go to the entities
    COMMAND_STAND = 0,
    COMMAND_ANIM = 0x0E,  // an animation chosen by purpose, with its speech

    ANIM_NO_WAIT = 1,  // the queue does not wait for the animation

    DEBUG_STATE_SEARCH_STAND = 0x24,

    MAX_SLOTS = 16,
    MAX_CANDIDATES = 8,

    PERCEPTION_FLAG_100 = 0x100,
};

extern "C" {
extern uint8_t vt_cAI_ControllerOrbit_0063D7E4[];
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern cAI_Manager_t g_AiManager_006E5F78;
extern uint32_t g_AiFrameCounter_0075F71C;

void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Negate_0060D8C0(void* out, const void* v);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

cAI_HelpRequest_t* cAI_Manager_t_GetRequestByHelper_00453A90(cAI_Manager_t* self, int32_t helperId);
void cAI_Manager_t_ReleaseRequestByHelper_00433490(cAI_Manager_t* self, int32_t helperId);

void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_SetStateAndSightScale_00422640(AIEntity_t* self, int32_t state, float sightScale);
void AIEntity_t_SetDesiredWeaponKind_00420550(AIEntity_t* self, int32_t kind);
uint8_t AIEntity_t_GetRandomDelayForState_00420F80(AIEntity_t* self);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
int32_t SendTrackedMessage_007BC170(int32_t entityId, void* params, int32_t urgent);
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);

void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetEntityId);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCurrentStatus_00445890(aAI_Controller* self);
int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t slot, word_t state);
word_t aAI_Controller_GetSlotFlag08_0043B690(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotFlag0C_0043B6A0(aAI_Controller* self, uint8_t slot, word_t flag);
void aAI_Controller_SetPendingTaskId_0043B6F0(aAI_Controller* self, uint8_t slot, word_t taskId);
void aAI_Controller_ClearPendingTaskId_0043B710(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumePendingTaskDone_004B3190(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_HandleTaskFailed_007BEF60(aAI_Controller* self);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
// Shared with the search controller, whose slots have the same size and start.
void cAI_ControllerGuard_SetSubState_00456F80(aAI_Controller* self, uint8_t slot, word_t subState);

void cAI_ControllerIdle_Destructor_0044C640(cAI_ControllerIdle* self);
void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t slot, word_t subState);
word_t cAI_ControllerIdle_GetSubState_0044B420(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_ClearDurationTimer_0044B4E0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_ClearSpeechDef_004228BD(cAI_ControllerIdle* self);
int32_t cAI_ControllerIdle_CheckEventLookTimer_004C83A0(cAI_ControllerIdle* self, uint8_t slot);
word_t cAI_ControllerIdle_GetPathRetryPhase_0044BAA0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_SetPathRetryPhase_0044BA80(cAI_ControllerIdle* self, uint8_t slot, word_t phase);
void cAI_ControllerIdle_StartPhaseTimer_007C0570(cAI_ControllerIdle* self, uint8_t slot);
int32_t cAI_ControllerIdle_CheckPhaseTimer_007C05E0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(cAI_ControllerIdle* self, void* node);
void cAI_ControllerIdle_ClearCandidates_0044C2B0(cAI_ControllerIdle* self);
void cAI_ControllerIdle_GatherDarkNeighbours_007C1300(cAI_ControllerIdle* self, void* node);
void cAI_ControllerIdle_UpdateSlot_0044E9A0(cAI_ControllerIdle* self);

void cAI_CoordinateIdle_AddRecentNode_00458870(cAI_CoordinateIdle* self, void* node);
void cAI_CoordinateIdle_AddRecentEntity_00458800(cAI_CoordinateIdle* self, void* entity);
int32_t cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(cAI_CoordinateIdle* self, void* entity);

void* Graph_FindObjectOwner_007A9550(void* object, void* node);
uint32_t Graph_CollectConnectionObjects_00417390(GraphNode_t* node, SearchQueue_t* queue);
cAI_NodeQueue_t* cAI_NodeQueue_t_Constructor_00428480(cAI_NodeQueue_t* self);
void cAI_NodeQueue_t_Init_007C6760(cAI_NodeQueue_t* self, uint16_t capacity);
void cAI_NodeQueue_t_Destructor_0045E440(cAI_NodeQueue_t* self);
uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self);
int32_t SearchQueue_t_Pop_004592D0(SearchQueue_t* self, word_t* outItem);

void cAI_ControllerOrbit_StartOrbit_0044EB70(cAI_ControllerOrbit* self);

word_t cAI_ControllerSearch_GetAnimStarted_0044F300(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_SetAnimStarted_0044F2E0(cAI_ControllerSearch* self, uint8_t slot, word_t started);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x00453A90 eax(ecx,s0)
// @abi 0x00433490 void(ecx,s0)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x00422640 void(ecx,s0,s1)
// @abi 0x00420550 void(ecx,s0)
// @abi 0x00420F80 al(ecx)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00420A90 void(ecx,s0)
// @abi 0x004670B0 void(s0:b)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x007BC170 eax(s0,s1,s2)
// @abi 0x00427840 void(ecx,s0)
// @abi 0x004278B0 void(ecx,s0)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x00448C80 void(ecx)
// @abi 0x0043BB60 void(ecx)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x00445890 eax(ecx)
// @abi 0x004346A0 eax(ecx)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x004458C0 void(ecx,s0:b,s1)
// @abi 0x0043B690 eax(ecx,s0:b)
// @abi 0x0043B6A0 void(ecx,s0:b,s1)
// @abi 0x0043B6F0 void(ecx,s0:b,s1)
// @abi 0x0043B710 void(ecx,s0:b)
// @abi 0x004B3190 eax(ecx,s0:b)
// @abi 0x007BEF60 eax(ecx)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x00456F80 void(ecx,s0:b,s1)
// @abi 0x0044C640 void(ecx)
// @abi 0x0044B400 void(ecx,s0:b,s1)
// @abi 0x0044B420 eax(ecx,s0:b)
// @abi 0x0044B4E0 void(ecx,s0:b)
// @abi 0x004228BD void(ecx)
// @abi 0x004C83A0 eax(ecx,s0:b)
// @abi 0x0044BAA0 eax(ecx,s0:b)
// @abi 0x0044BA80 void(ecx,s0:b,s1)
// @abi 0x007C0570 void(ecx,s0:b)
// @abi 0x007C05E0 eax(ecx,s0:b)
// @abi 0x0044C170 void(ecx,s0)
// @abi 0x0044C2B0 void(ecx)
// @abi 0x007C1300 void(ecx,s0)
// @abi 0x0044E9A0 void(ecx)
// @abi 0x00458870 void(ecx,s0)
// @abi 0x00458800 void(ecx,s0)
// @abi 0x004584E0 eax(ecx,s0)
// @abi 0x007A9550 eax(s0,s1)
// @abi 0x00417390 eax(s0,s1)
// @abi 0x00428480 eax(ecx)
// @abi 0x007C6760 void(ecx,s0:w)
// @abi 0x0045E440 void(ecx)
// @abi 0x00415560 ax(ecx)
// @abi 0x004592D0 eax(ecx,s0)
// @abi 0x0044EB70 void(ecx)
// @abi 0x0044F300 eax(ecx,s0:b)
// @abi 0x0044F2E0 void(ecx,s0:b,s1)

static inline cAI_SearchSlot_t& SearchSlot(cAI_ControllerSearch* self, uint8_t slot)
{
    return ((cAI_SearchSlot_t*)self->slotData)[slot];
}

// The root frame of an entity's clump, which holds its world matrix.
static inline uint8_t* ClumpFrame(CEntity* entity)
{
    return *(uint8_t**)entity->clump;
}

// Sets a timer to go off this many seconds from now.
static inline void StartTimer(int32_t* timer, word_t seconds)
{
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    *timer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    cGEN_Timer_t_Dtor_00569B60(&clock);
}

// Whether a timer that is set has gone off; clears it when it has.
static inline int32_t ConsumeTimer(int32_t* timer)
{
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0((uint32_t)*timer);
    if (passed != 0) {
        *timer = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&clock);
    return passed != 0;
}

// ---------------------------------------------------------------- idle

// The slot's task was cancelled: back to pending, ready for a new one.
// @fn 0x0044C6B0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_OnTaskCancelled_0044C6B0(cAI_ControllerIdle* self, uint8_t slot)
{
    cAI_ControllerIdle_SetSubState_0044B400(self, slot, IDLE_SUBSTATE_NONE);
    cAI_ControllerIdle_ClearDurationTimer_0044B4E0(self, slot);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_PENDING);
}

// Forgets the idle speech once the current slot has finished saying it.
// @fn 0x0044C710 void(ecx)
extern "C" void cAI_ControllerIdle_UpdateSpeechFinished_0044C710(cAI_ControllerIdle* self)
{
    if (self->hasSpeech != 0 && aAI_Controller_ConsumePendingTaskDone_004B3190(self, self->currentSlot) != 0) {
        cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
    }
}

// Drops the idle speech, finished or not.
// @fn 0x0044C740 void(ecx)
extern "C" void cAI_ControllerIdle_ClearTaskSpeech_0044C740(cAI_ControllerIdle* self)
{
    if (self->hasSpeech != 0) {
        aAI_Controller_ClearPendingTaskId_0043B710(self, self->currentSlot);
        cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
    }
}

// When the current slot has looked at its event long enough, gives up the help request it was
// answering and takes the entity out of the event idle.
// @fn 0x007C0930 void(ecx)
extern "C" void cAI_ControllerIdle_UpdateEventLook_007C0930(cAI_ControllerIdle* self)
{
    if (cAI_ControllerIdle_CheckEventLookTimer_004C83A0(self, self->currentSlot) == 0) {
        return;
    }
    int32_t entityId = self->ids[self->currentSlot];
    if (entityId == 0) {
        return;
    }
    if (cAI_Manager_t_GetRequestByHelper_00453A90(&g_AiManager_006E5F78, entityId) != nullptr) {
        cAI_Manager_t_ReleaseRequestByHelper_00433490(&g_AiManager_006E5F78, entityId);
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity != nullptr) {
        AT(int32_t, entity, 0x230) = 0;  // in an event idle
    }
}

// Picks the next way of retrying a path that failed, by whether the last attempt survived the
// one second phase timer. The last phase gets no timer and stays until something resets it.
// @fn 0x0044C7D0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_AdvancePathRetryPhase_0044C7D0(cAI_ControllerIdle* self, uint8_t slot)
{
    word_t next;
    switch (cAI_ControllerIdle_GetPathRetryPhase_0044BAA0(self, slot)) {
    case PATH_RETRY_START:
        next = cAI_ControllerIdle_CheckPhaseTimer_007C05E0(self, slot) != 0 ? PATH_RETRY_START : PATH_RETRY_FIRST;
        break;
    case PATH_RETRY_FIRST:
        next = cAI_ControllerIdle_CheckPhaseTimer_007C05E0(self, slot) != 0 ? PATH_RETRY_START : PATH_RETRY_SECOND;
        break;
    case PATH_RETRY_SECOND:
        if (cAI_ControllerIdle_CheckPhaseTimer_007C05E0(self, slot) == 0) {
            cAI_ControllerIdle_SetPathRetryPhase_0044BA80(self, slot, PATH_RETRY_LAST);
            return;
        }
        next = PATH_RETRY_SECOND;
        break;
    case PATH_RETRY_NONE:
        next = PATH_RETRY_START;
        break;
    default:
        return;
    }
    cAI_ControllerIdle_SetPathRetryPhase_0044BA80(self, slot, next);
    cAI_ControllerIdle_StartPhaseTimer_007C0570(self, slot);
}

// Remembers a patrol node as used, for this controller and for the whole coordinator.
// @fn 0x007C0E00 void(ecx,s0)
extern "C" void cAI_ControllerIdle_MarkNodeRecentlyUsed_007C0E00(cAI_ControllerIdle* self, void* node)
{
    cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(self, node);
    cAI_CoordinateIdle_AddRecentNode_00458870((cAI_CoordinateIdle*)self->coordinator, node);
}

// The same for an entity near the current node: its node counts as used, the coordinator
// remembers the entity.
// @fn 0x007C0E40 void(ecx,s0)
extern "C" void cAI_ControllerIdle_MarkEntityRecentlyUsed_007C0E40(cAI_ControllerIdle* self, void* entity)
{
    void* node = Graph_FindObjectOwner_007A9550(entity, self->currentNode);
    cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(self, node);
    cAI_CoordinateIdle_AddRecentEntity_00458800((cAI_CoordinateIdle*)self->coordinator, entity);
}

// Turns the slot's entity towards the event it was asked to look at.
// @fn 0x0044D210 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_FaceEvent_0044D210(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity == nullptr) {
        return;
    }
    cAI_HelpRequest_t* request = cAI_Manager_t_GetRequestByHelper_00453A90(&g_AiManager_006E5F78, entityId);
    if (request == nullptr) {
        return;
    }
    // Without a ped the original hands a null position to the subtraction.
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    const uint8_t* position = ped != nullptr ? ClumpFrame((CEntity*)ped) + 0x70 : nullptr;
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &request->position, position);
    AIEntity_t_SetHeading_00422B80(entity, &direction, 0);
}

// Turns the current slot's entity against the current patrol entity's forward (?) axis, the third
// row of its matrix.
// @fn 0x0044D360 void(ecx)
extern "C" void cAI_ControllerIdle_FaceAwayFromEntity_0044D360(cAI_ControllerIdle* self)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&direction, ClumpFrame((CEntity*)self->currentEntity) + 0x60);
    AIEntity_t_SetHeading_00422B80(entity, &direction, 0);
}

// @fn 0x0044D3C0 eax(ecx,s0:b)
extern "C" cAI_ControllerIdle* cAI_ControllerIdle_ScalarDeletingDestructor_0044D3C0(cAI_ControllerIdle* self, uint8_t flags)
{
    cAI_ControllerIdle_Destructor_0044C640(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The slot's task failed.
// @fn 0x0044D3E0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_OnTaskFailed_0044D3E0(cAI_ControllerIdle* self, uint8_t slot)
{
    if (cAI_ControllerIdle_GetSubState_0044B420(self, slot) == IDLE_SUBSTATE_FOLLOW_PATH) {
        cAI_ControllerIdle_AdvancePathRetryPhase_0044C7D0(self, slot);
    }
    cAI_ControllerIdle_ClearDurationTimer_0044B4E0(self, slot);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_FAILED);
}

// Collects the entities on a node's connections that nobody in the pack used lately, as
// candidates to patrol to.
// @fn 0x007C11C0 void(ecx,s0)
extern "C" void cAI_ControllerIdle_GatherNodeEntities_007C11C0(cAI_ControllerIdle* self, GraphNode_t* node)
{
    cAI_NodeQueue_t found;
    cAI_NodeQueue_t_Constructor_00428480(&found);
    cAI_NodeQueue_t_Init_007C6760(&found, MAX_CANDIDATES);
    cAI_CoordinateIdle* coordinator = (cAI_CoordinateIdle*)self->coordinator;
    if (Graph_CollectConnectionObjects_00417390(node, (SearchQueue_t*)&found) != 0) {
        while (SortedArray_t_GetCount_00415560((SortedArray_t*)&found) != 0) {
            word_t entity = 0;
            SearchQueue_t_Pop_004592D0((SearchQueue_t*)&found, &entity);
            if (cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(coordinator, (void*)entity) == 0) {
                // The header has these as int32_t, but they are entity pointers.
                AT(word_t, &self->candidateEntities[self->numCandidateEntities], 0x0) = entity;
                self->numCandidateEntities++;
            }
        }
    }
    cAI_NodeQueue_t_Destructor_0045E440(&found);
}

// Collects everything around a node that is worth patrolling to.
// @fn 0x007C1530 void(ecx,s0)
extern "C" void cAI_ControllerIdle_GatherCandidates_007C1530(cAI_ControllerIdle* self, GraphNode_t* node)
{
    cAI_ControllerIdle_ClearCandidates_0044C2B0(self);
    cAI_ControllerIdle_GatherNodeEntities_007C11C0(self, node);
    cAI_ControllerIdle_GatherDarkNeighbours_007C1300(self, node);
}

// Runs every occupied slot, then sends off the commands they queued (vtable +24). Does nothing
// in the AI's first five frames.
// @fn 0x0044EA30 void(ecx)
extern "C" void cAI_ControllerIdle_Update_0044EA30(cAI_ControllerIdle* self)
{
    if (g_AiFrameCounter_0075F71C < 5 || self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    for (self->currentSlot = 0; self->currentSlot < MAX_SLOTS; self->currentSlot++) {
        if (self->ids[self->currentSlot] != 0) {
            cAI_ControllerIdle_UpdateSlot_0044E9A0(self);
            aAI_Controller_ReportEntityEvents_004CC990(self, 0);
            updated++;
            if (updated == self->count) {
                break;
            }
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---------------------------------------------------------------- orbit

// Clears the data of a controller that is not running.
// @fn 0x0044EB00 void(ecx)
extern "C" void cAI_ControllerOrbit_ResetData_0044EB00(cAI_ControllerOrbit* self)
{
    if (self->initialised == 0) {
        aAI_Controller_ResetBase_0043C7F0(self);
        self->radius = 0.0f;
        self->targetEntityId = 0;
        self->distance = 0.0f;
    }
}

// Makes the current slot pending again if its task succeeded; returns whether it did.
// Several controllers use this one.
// @fn 0x007C1580 eax(ecx)
extern "C" int32_t aAI_Controller_HandleTaskSucceeded_007C1580(aAI_Controller* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_SUCCEEDED) {
        return 0;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_PENDING);
    return 1;
}

// @fn 0x00464360 void(ecx)
extern "C" void cAI_ControllerOrbit_Destructor_00464360(cAI_ControllerOrbit* self)
{
    self->vtable = (void**)vt_cAI_ControllerOrbit_0063D7E4;
    if (self->initialised != 0) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x0044ED10 void(ecx,s0:b)
extern "C" void cAI_ControllerOrbit_OnTaskFailed_0044ED10(cAI_ControllerOrbit* self, uint8_t slot)
{
    aAI_Controller_SetState_004458C0(self, slot, ORBIT_SUBSTATE_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_FAILED);
}

// @fn 0x0044ED30 void(ecx,s0:b)
extern "C" void cAI_ControllerOrbit_OnTaskSucceeded_0044ED30(cAI_ControllerOrbit* self, uint8_t slot)
{
    aAI_Controller_SetState_004458C0(self, slot, ORBIT_SUBSTATE_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_SUCCEEDED);
}

// @fn 0x0044ED50 void(ecx,s0:b)
extern "C" void cAI_ControllerOrbit_OnTaskCancelled_0044ED50(cAI_ControllerOrbit* self, uint8_t slot)
{
    aAI_Controller_SetState_004458C0(self, slot, ORBIT_SUBSTATE_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_PENDING);
}

// Starts the orbit if the current slot is waiting for a task; returns whether it was.
// @fn 0x007C15E0 eax(ecx)
extern "C" int32_t cAI_ControllerOrbit_HandleBegin_007C15E0(cAI_ControllerOrbit* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_PENDING) {
        return 0;
    }
    cAI_ControllerOrbit_StartOrbit_0044EB70(self);
    return 1;
}

// @fn 0x0044EDA0 eax(ecx,s0:b)
extern "C" cAI_ControllerOrbit* cAI_ControllerOrbit_ScalarDeletingDestructor_0044EDA0(cAI_ControllerOrbit* self, uint8_t flags)
{
    cAI_ControllerOrbit_Destructor_00464360(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Handles whichever status the current slot is in.
// @fn 0x0044EDC0 void(ecx)
extern "C" void cAI_ControllerOrbit_UpdateSlot_0044EDC0(cAI_ControllerOrbit* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) != 0
        || cAI_ControllerOrbit_HandleBegin_007C15E0(self) != 0
        || aAI_Controller_HandleTaskSucceeded_007C1580(self) != 0
        || aAI_Controller_HandleTaskFailed_007BEF60(self) != 0) {
        return;
    }
    aAI_Controller_GetCurrentStatus_00445890(self);  // the result is not used
}

// Runs every occupied slot, then sends off the commands they queued (vtable +24).
// @fn 0x0044EE00 void(ecx)
extern "C" void cAI_ControllerOrbit_Update_0044EE00(cAI_ControllerOrbit* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    for (self->currentSlot = 0; self->currentSlot < MAX_SLOTS; self->currentSlot++) {
        if (self->ids[self->currentSlot] != 0) {
            cAI_ControllerOrbit_UpdateSlot_0044EDC0(self);
            aAI_Controller_ReportEntityEvents_004CC990(self, self->targetEntityId);
            updated++;
            if (updated == self->count) {
                break;
            }
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---------------------------------------------------------------- search

// Prepares an entity that joined the search.
// @fn 0x0044EFE0 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_OnEntityAdded_0044EFE0(cAI_ControllerSearch* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetStateAndSightScale_00422640(entity, 1, 0.0f);
    aAI_EntityInterface_NullStub_ret4_004670B0(1);
    aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 0);
    if (aAI_Controller_GetSlotFlag08_0043B690(self, slot) != 0) {
        AIEntity_t_SetDesiredWeaponKind_00420550(entity, 1);
        aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 1);
    }
}

// Clears the data of a controller that is not running (value670 is left alone).
// @fn 0x0044F070 void(ecx)
extern "C" void cAI_ControllerSearch_ResetData_0044F070(cAI_ControllerSearch* self)
{
    if (self->initialised == 0) {
        aAI_Controller_ResetBase_0043C7F0(self);
        self->radius = 0.0f;
        self->node = nullptr;
        self->entity = nullptr;
        self->run = 0;
        self->value66C = 0;
        self->speechTimer = 0;
        AT(int32_t, self, 0x67C) = 0;
        self->value680 = 0;
    }
}

// Tells the coordinator about the current slot if its task failed; returns whether it did.
// @fn 0x007C1650 eax(ecx)
extern "C" int32_t cAI_ControllerSearch_HandleTaskFailed_007C1650(cAI_ControllerSearch* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_FAILED) {
        return 0;
    }
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
    return 1;
}

// @fn 0x007C16B0 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_StartTimer04_007C16B0(cAI_ControllerSearch* self, uint8_t slot)
{
    StartTimer(&SearchSlot(self, slot).timer04, 1);
}

// True when the one second timer is not running or has just gone off.
// @fn 0x00454590 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerSearch_CheckTimer04_00454590(cAI_ControllerSearch* self, uint8_t slot)
{
    int32_t* timer = &SearchSlot(self, slot).timer04;
    return *timer != 0 ? ConsumeTimer(timer) : 1;
}

// Lets the slot look around for a random time that depends on its entity.
// @fn 0x007C1730 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_StartLookTimer_007C1730(cAI_ControllerSearch* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (entity == nullptr) {
        return;
    }
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    uint8_t seconds = AIEntity_t_GetRandomDelayForState_00420F80(entity);
    SearchSlot(self, slot).lookTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    cGEN_Timer_t_Dtor_00569B60(&clock);
}

// True once when the slot has looked around long enough.
// @fn 0x007C1800 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerSearch_CheckLookTimer_007C1800(cAI_ControllerSearch* self, uint8_t slot)
{
    int32_t* timer = &SearchSlot(self, slot).lookTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Times the slot's search animation; -1 means the default of 4 seconds.
// @fn 0x007C18B0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerSearch_StartAnimTimer_007C18B0(cAI_ControllerSearch* self, uint8_t slot, int32_t seconds)
{
    StartTimer(&SearchSlot(self, slot).animTimer, seconds == -1 ? 4 : seconds);
}

// True once when the slot's search animation is over.
// @fn 0x0045A310 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerSearch_CheckAnimTimer_0045A310(cAI_ControllerSearch* self, uint8_t slot)
{
    int32_t* timer = &SearchSlot(self, slot).animTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// @fn 0x004C54B0 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_StartSearchTimer_004C54B0(cAI_ControllerSearch* self, uint8_t slot)
{
    StartTimer(&SearchSlot(self, slot).searchTimer, 15);
}

// True once when the slot's 15 seconds of searching are over.
// @fn 0x007C1920 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerSearch_CheckSearchTimer_007C1920(cAI_ControllerSearch* self, uint8_t slot)
{
    int32_t* timer = &SearchSlot(self, slot).searchTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Tells the current slot's entity to stand still.
// @fn 0x00423260 void(ecx)
extern "C" void cAI_ControllerSearch_StartStand_00423260(cAI_ControllerSearch* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, SEARCH_SUBSTATE_STAND);

    void* command = CreateCommand_0046D670(COMMAND_STAND);
    SetupCommand_0043BB20(command, 0, 2, 2, 0, 0);

    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_SEARCH_STAND);
}

// Starts waiting for the slot's search animation, or ends the task (vtable +18) when the wait is
// over. The status and sub-state changes go to the current slot, not to the one passed in.
// @fn 0x0044F920 void(ecx,s0,s1:b)
extern "C" void cAI_ControllerSearch_StartSearchAnimWait_0044F920(cAI_ControllerSearch* self, uint32_t slot, uint8_t alternative)
{
    if (cAI_ControllerSearch_GetAnimStarted_0044F300(self, (uint8_t)slot) != 0) {
        if (cAI_ControllerSearch_CheckAnimTimer_0045A310(self, (uint8_t)slot) != 0) {
            CallThis<void>(VFUNC(self, 0x18), self, slot);
        }
        return;
    }
    cAI_ControllerSearch_StartAnimTimer_007C18B0(self, (uint8_t)slot, (int32_t)(int64_t)self->pickedAnimTime);
    cAI_ControllerSearch_SetAnimStarted_0044F2E0(self, (uint8_t)slot, 1);
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, alternative ? SEARCH_SUBSTATE_ANIM_ALT : SEARCH_SUBSTATE_ANIM);
}

// Whether bit 100 of the body flags of the slot's ped is set.
// @fn 0x00441470 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerSearch_IsMemberPedFlag100_00441470(cAI_ControllerSearch* self, uint8_t slot)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    if (ped == nullptr) {
        return 0;
    }
    return (((CPedPerception_t*)ped->perception)->bodyFlags & PERCEPTION_FLAG_100) != 0;
}

// Makes the slot's entity play the speech animation of purpose 0, and remembers the task in the
// current slot (not in the one passed in).
// @fn 0x007C19D0 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_SaySpeech_007C19D0(cAI_ControllerSearch* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (g_AiEntities_006E5B74[entityId] == nullptr) {
        return;
    }
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(command, 0);
    AITaskParams_t_SetAnimWaitMode_004278B0(command, ANIM_NO_WAIT);
    int32_t taskId = SendTrackedMessage_007BC170(entityId, command, 1);
    aAI_Controller_SetPendingTaskId_0043B6F0(self, self->currentSlot, taskId);
}

// Stops what SaySpeech started.
// @fn 0x0044FA50 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_StopSpeech_0044FA50(cAI_ControllerSearch* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (entity != nullptr) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, 0);
    }
}
