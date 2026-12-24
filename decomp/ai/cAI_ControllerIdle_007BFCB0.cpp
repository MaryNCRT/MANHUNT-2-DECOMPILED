// The first part of the idle controller (cAI_ControllerIdle), which runs a pack's members while
// nothing is happening: the per-slot timers, the simple commands (wander, go to the idle node),
// and small helpers around the idle definition, speech, patrol candidates and events.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_HelpRequest_t.h"
#include "mh2/classes/cAI_IdleDefinition_t.h"
#include "mh2/classes/cAI_IdleSlot_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    // cAI_IdleDefinition_t::type
    IDLE_FOLLOW = 2,
    IDLE_EVENT = 6,

    // cAI_IdleSlot_t::subState
    SUBSTATE_WANDER = 3,
    SUBSTATE_ANIM_WAIT = 7,
    SUBSTATE_GOTO_IDLE_NODE = 0x0A,
    SUBSTATE_PICKED_ANIM = 0x10,

    // Types of the commands that go to the entities
    COMMAND_WANDER = 2,
    COMMAND_GOTO = 5,

    SLOT_RUNNING = 2,

    // Speech types that removing an entity leaves alone
    SPEECH_DEFAULT = 0x13,
    SPEECH_NONE = 0x22,

    MAX_CANDIDATES = 8,
    MAX_AREAS = 16,

    HELP_REQUEST_NOT_FOUND = 8,
    HELP_REQUEST_STATE_2 = 2,
    HELP_REQUEST_STATE_3 = 3,

    // CEntity::classFlags
    CLASS_HUMAN = 0x0F,
    CLASS_USEABLE = 0x20001,

    EVENT_HUNTER_REACHED_HOME_NODE = 0x25,
};

const float DIRECTION_UNSET = 999.99f;

extern "C" {
extern uint8_t vt_cAI_ControllerIdle_0063D7A4[];
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern cAI_Manager_t g_AiManager_006E5F78;

int32_t Random_00401000();
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

void AIEntity_t_SetStateAndSightScale_00422640(AIEntity_t* self, int32_t state, float sightScale);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t speechType);
int32_t AIEntity_t_HasRoutineOfType_004210F0(AIEntity_t* self, int32_t type);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_MarkPatrolNodeVisited_00421070(AIEntity_t* self, void* node);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

int32_t AiRoutines_t_FindUnvisitedAreaNode_0045B20C(AiRoutines_t* self, void* node);
word_t AiRoutines_t_RemoveUnvisitedAreaNode_0045F340(AiRoutines_t* self, int32_t index);
void AiRoutines_t_AddVisitedAreaNode_0045F3A0(AiRoutines_t* self, void* node);
void AiRoutines_t_MarkAreaNodeVisited_0045F450(AiRoutines_t* self, void* node);

void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);

void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
bool aAI_Controller_ChooseIdleAnim_0043D480(aAI_Controller* self, void* anims, bool onlyType4);

void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t slot, word_t subState);
word_t cAI_ControllerIdle_GetAnimStarted_0044B8F0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_SetAnimStarted_0044B8D0(cAI_ControllerIdle* self, uint8_t slot, word_t started);
void cAI_ControllerIdle_StartStand_0041B610(cAI_ControllerIdle* self, bool blocked);

word_t aAI_Coordinator_GetSubpackCombatType_0043FCC0(aAI_Coordinator* self);
uint8_t cAI_Manager_t_GetSubpackAreas_0042E0A0(cAI_Manager_t* self, word_t subpack, uint8_t* outAreas);
uint8_t cAI_Manager_t_FindRequestByHelper_0042FDA0(cAI_Manager_t* self, int32_t helperId);

EnvironmentalExecution* FindInCylinder_00537000(const float* position, bool skipUsed, float a3, float a4);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
}
// @abi 0x00401000 eax()
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AA0 eax()
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x00422640 void(ecx,s0,s1)
// @abi 0x00420A90 void(ecx,s0)
// @abi 0x004210F0 eax(ecx,s0)
// @abi 0x004204B0 eax(ecx)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x00421070 void(ecx,s0)
// @abi 0x004670B0 void(s0:b)
// @abi 0x0045B20C eax(ecx,s0)
// @abi 0x0045F340 eax(ecx,s0)
// @abi 0x0045F3A0 void(ecx,s0)
// @abi 0x0045F450 void(ecx,s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x00448C80 void(ecx)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043D480 al(ecx,s0,s1:b)
// @abi 0x0044B400 void(ecx,s0:b,s1)
// @abi 0x0044B8F0 eax(ecx,s0:b)
// @abi 0x0044B8D0 void(ecx,s0:b,s1)
// @abi 0x0041B610 void(ecx,s0:b)
// @abi 0x0043FCC0 eax(ecx)
// @abi 0x0042E0A0 al(ecx,s0,s1)
// @abi 0x0042FDA0 al(ecx,s0)
// @abi 0x00537000 eax(s0,s1:b,s2,s3)
// @abi 0x005DFCC0 eax(s0,s1)

static inline cAI_IdleSlot_t& IdleSlot(cAI_ControllerIdle* self, uint8_t slot)
{
    return ((cAI_IdleSlot_t*)self->slotData)[slot];
}

static inline cAI_IdleDefinition_t* Definition(cAI_ControllerIdle* self)
{
    return (cAI_IdleDefinition_t*)self->definition;
}

// Sets a timer to go off this many seconds from now.
static inline void StartTimer(int32_t* timer, word_t seconds)
{
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    *timer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    cGEN_Timer_t_Dtor_00569B60(&clock);
}

// Whether a timer is set and has gone off; leaves it as it is.
static inline int32_t IsTimerExpired(int32_t timer)
{
    if (timer == 0) {
        return 0;
    }
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0(timer);
    cGEN_Timer_t_Dtor_00569B60(&clock);
    return passed;
}

// Whether a timer that is set has gone off; if so, clears it.
static inline int32_t ConsumeTimer(int32_t* timer)
{
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    int32_t expired = cGEN_Timer_t_HasPassed_00569AB0(*timer) != 0;
    if (expired) {
        *timer = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&clock);
    return expired;
}

// Forgets the idle definition, the speech and the chosen entity, unless the controller is running.
// @fn 0x007BFCB0 void(ecx)
extern "C" void cAI_ControllerIdle_ResetData_007BFCB0(cAI_ControllerIdle* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->hasDefinition = 0;
    self->hasSpeech = 0;
    self->currentEntity = nullptr;
}

// An entity leaves the controller: resets its state and sight, and stops its idle speech.
// @fn 0x0044B2D0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_OnEntityRemoved_0044B2D0(cAI_ControllerIdle* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetStateAndSightScale_00422640(entity, 0, 0.0f);
    aAI_EntityInterface_NullStub_ret4_004670B0(0);
    if (self->hasSpeech != 0 && self->speechType != SPEECH_NONE && self->speechType != SPEECH_DEFAULT) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, self->speechType);
    }
}

// Whether the current entity still has a routine of the kind it is idling with. Following and
// events always count as valid.
// @fn 0x007BFD20 eax(ecx)
extern "C" int32_t cAI_ControllerIdle_IsIdleStillValid_007BFD20(cAI_ControllerIdle* self)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    int32_t type = Definition(self)->type;
    if (type == IDLE_FOLLOW || type == IDLE_EVENT) {
        return 1;
    }
    return AIEntity_t_HasRoutineOfType_004210F0(entity, type);
}

// Sets how long the slot's idle lasts, unless that is already running.
// @fn 0x007BFD80 void(ecx,s0:b,s1:w)
extern "C" void cAI_ControllerIdle_StartDurationTimer_007BFD80(cAI_ControllerIdle* self, uint8_t slot, uint16_t seconds)
{
    int32_t* timer = &IdleSlot(self, slot).durationTimer;
    if (*timer == 0) {
        StartTimer(timer, seconds);
    }
}

// Whether the slot's idle has lasted long enough.
// @fn 0x007BFE00 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_IsDurationExpired_007BFE00(cAI_ControllerIdle* self, uint8_t slot)
{
    return IsTimerExpired(IdleSlot(self, slot).durationTimer);
}

// Holds the slot's speech back for 4 to 9 seconds.
// @fn 0x007BFE80 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartSpeechDelay_007BFE80(cAI_ControllerIdle* self, uint8_t slot)
{
    uint32_t seconds = (uint32_t)Random_00401000() % 6 + 4;
    StartTimer(&IdleSlot(self, slot).speechDelay, seconds);
}

// Whether the slot may speak again.
// @fn 0x007BFF20 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_IsSpeechDelayExpired_007BFF20(cAI_ControllerIdle* self, uint8_t slot)
{
    return IsTimerExpired(IdleSlot(self, slot).speechDelay);
}

// Starts the slot's 30 second speech timer.
// @fn 0x00419AF0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartSpeechTimer_00419AF0(cAI_ControllerIdle* self, uint8_t slot)
{
    StartTimer(&IdleSlot(self, slot).speechTimer, 30);
}

// Sets the slot's speech timer to the current time, so that it goes off at once.
// @fn 0x007BFF90 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_SetSpeechTimerNow_007BFF90(cAI_ControllerIdle* self, uint8_t slot)
{
    cGEN_Timer_t clock;
    cGEN_Timer_t_Ctor_00569A90(&clock);
    IdleSlot(self, slot).speechTimer = (int32_t)cGEN_Timer_t_GetTime_00569AA0();
    cGEN_Timer_t_Dtor_00569B60(&clock);
}

// True once when the slot's speech timer goes off.
// @fn 0x007C0010 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckSpeechTimer_007C0010(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).speechTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Starts the slot's one second timer at +10.
// @fn 0x007C00D0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartTimer10_007C00D0(cAI_ControllerIdle* self, uint8_t slot)
{
    StartTimer(&IdleSlot(self, slot).timer10, 1);
}

// True once when the slot's timer at +10 goes off.
// @fn 0x00426A00 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckTimer10_00426A00(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).timer10;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Lets the slot wait for the time in the idle definition, at least one second.
// @fn 0x007C0140 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartWaitTimer_007C0140(cAI_ControllerIdle* self, uint8_t slot)
{
    uint16_t seconds = (uint16_t)Definition(self)->waitTime;
    if (seconds == 0) {
        seconds = 1;
    }
    StartTimer(&IdleSlot(self, slot).waitTimer, seconds);
}

// True once when the slot has waited long enough.
// @fn 0x007C01C0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckWaitTimer_007C01C0(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).waitTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Remembers the node the slot's entity stands at.
// @fn 0x007C02B0 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_SetNodeToCurrent_007C02B0(cAI_ControllerIdle* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (entity != nullptr) {
        IdleSlot(self, slot).node = AIEntity_t_GetCurrentNode_004204B0(entity);
    }
}

// Sets how long the slot's idle animation runs; -1 means 4 seconds.
// @fn 0x007C0300 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_StartAnimTimer_007C0300(cAI_ControllerIdle* self, uint8_t slot, int32_t seconds)
{
    if (seconds == -1) {
        seconds = 4;
    }
    StartTimer(&IdleSlot(self, slot).animTimer, seconds);
}

// True once when the slot's idle animation has run long enough.
// @fn 0x007C0370 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckAnimTimer_007C0370(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).animTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Starts the slot's 8 second timer at +38, the pause before UpdateStand looks
// for an environmental execution again.
// @fn 0x007C0420 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartTimer38_007C0420(cAI_ControllerIdle* self, uint8_t slot)
{
    StartTimer(&IdleSlot(self, slot).timer38, 8);
}

// Whether the slot's timer at +38 has gone off. Unlike the other timers, one that is not set
// counts as gone off too.
// @fn 0x007C04A0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckTimer38_007C04A0(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).timer38;
    return *timer != 0 ? ConsumeTimer(timer) : 1;
}

// Gives the slot one second before the next way of retrying its path.
// @fn 0x007C0570 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartPhaseTimer_007C0570(cAI_ControllerIdle* self, uint8_t slot)
{
    StartTimer(&IdleSlot(self, slot).phaseTimer, 1);
}

// True once when the slot's path retry second is over.
// @fn 0x007C05E0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckPhaseTimer_007C05E0(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).phaseTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Lets the slot look at an event for 12 seconds.
// @fn 0x0044D830 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartEventLookTimer_0044D830(cAI_ControllerIdle* self, uint8_t slot)
{
    StartTimer(&IdleSlot(self, slot).eventLookTimer, 12);
}

// True once when the slot has looked at the event long enough.
// @fn 0x004C83A0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_CheckEventLookTimer_004C83A0(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t* timer = &IdleSlot(self, slot).eventLookTimer;
    return *timer != 0 ? ConsumeTimer(timer) : 0;
}

// Sends the current entity wandering.
// @fn 0x007C06A0 void(ecx)
extern "C" void cAI_ControllerIdle_StartWander_007C06A0(cAI_ControllerIdle* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, SUBSTATE_WANDER);

    void* command = CreateCommand_0046D670(COMMAND_WANDER);
    SetupCommand_0043BB20(command, 1, 2, 2, 0, 0);

    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x16);
}

// Sends the current entity to the node of its idle definition.
// @fn 0x0044BDC0 void(ecx)
extern "C" void cAI_ControllerIdle_StartGotoIdleNode_0044BDC0(cAI_ControllerIdle* self)
{
    void* node = Definition(self)->node;
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, SUBSTATE_GOTO_IDLE_NODE);

    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GOTO);
    SetupCommand_0043BB20(command, 0x10, 2, 2, 0, 0);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    AITaskParams_t_SetRadius_00427DB0(command, -1.0f);

    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x34);
}

// Turns the current entity the way its idle definition says, if that names a direction.
// @fn 0x0044C020 void(ecx)
extern "C" void cAI_ControllerIdle_FaceIdleDirection_0044C020(cAI_ControllerIdle* self)
{
    const float* direction = (const float*)Definition(self)->direction;
    if (direction[0] != DIRECTION_UNSET) {
        AIEntity_t_SetHeading_00422B80(g_AiEntities_006E5B74[self->ids[self->currentSlot]], direction, 1);
    }
}

// Forgets the current speech and holds the next one back for a few seconds.
// @fn 0x004228BD void(ecx)
extern "C" void cAI_ControllerIdle_ClearSpeechDef_004228BD(cAI_ControllerIdle* self)
{
    self->hasSpeech = 0;
    cAI_ControllerIdle_StartSpeechDelay_007BFE80(self, self->currentSlot);
}

// Moves a node, and through the last call its neighbours, from the current entity's unvisited to
// its visited area nodes.
// @fn 0x0044C170 void(ecx,s0)
extern "C" void cAI_ControllerIdle_MarkPatrolNodeUsed_0044C170(cAI_ControllerIdle* self, void* node)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    AiRoutines_t* routines = (AiRoutines_t*)entity->idleModule;
    if (routines == nullptr || routines->unvisitedCount == 0) {
        return;
    }
    int32_t index = AiRoutines_t_FindUnvisitedAreaNode_0045B20C(routines, node);
    if (index != -1) {
        AiRoutines_t_RemoveUnvisitedAreaNode_0045F340(routines, index);
        AiRoutines_t_AddVisitedAreaNode_0045F3A0(routines, node);
        AiRoutines_t_MarkAreaNodeVisited_0045F450(routines, node);
    }
}

// Whether the node lies in one of the areas the subpack is kept to. Without such areas every node does.
// @fn 0x007C07C0 eax(ecx,s0)
extern "C" int32_t cAI_ControllerIdle_IsNodeAreaAllowed_007C07C0(cAI_ControllerIdle* self, const GraphNode_t* node)
{
    uint8_t areas[MAX_AREAS];
    word_t subpack = aAI_Coordinator_GetSubpackCombatType_0043FCC0(self->coordinator);
    uint8_t numAreas = cAI_Manager_t_GetSubpackAreas_0042E0A0(&g_AiManager_006E5F78, subpack, areas);
    if (numAreas == 0) {
        return 1;
    }
    for (uint8_t i = 0; i < numAreas; i++) {
        if (areas[i] == (uint8_t)node->AreaIndex) {
            return 1;
        }
    }
    return 0;
}

// Starts the wait for the slot's idle animation, or, when that is already running, reports to
// virtual 18 once it is over. animPicked: idleAnim holds an animation that was chosen for it.
// @fn 0x0044C220 void(ecx,s0,s1:b)
extern "C" void cAI_ControllerIdle_StartIdleAnimWait_0044C220(cAI_ControllerIdle* self, int32_t slot, bool animPicked)
{
    if (cAI_ControllerIdle_GetAnimStarted_0044B8F0(self, (uint8_t)slot) != 0) {
        if (cAI_ControllerIdle_CheckAnimTimer_007C0370(self, (uint8_t)slot) != 0) {
            CallThis<void>(VFUNC(self, 0x18), self, slot);
        }
        return;
    }
    cAI_ControllerIdle_StartAnimTimer_007C0300(self, (uint8_t)slot, (int32_t)self->pickedAnimTime);
    cAI_ControllerIdle_SetAnimStarted_0044B8D0(self, (uint8_t)slot, 1);
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot,
                                           animPicked ? SUBSTATE_PICKED_ANIM : SUBSTATE_ANIM_WAIT);
}

// Takes an entity off the list of those the patrol may go to.
// @fn 0x0044C320 void(ecx,s0)
extern "C" void cAI_ControllerIdle_RemoveCandidateEntity_0044C320(cAI_ControllerIdle* self, word_t entity)
{
    word_t* candidates = &AT(word_t, self, 0x918);
    for (uint8_t i = 0; i < MAX_CANDIDATES; i++) {
        if (candidates[i] == entity) {
            candidates[i] = 0;
            self->numCandidateEntities--;
            return;
        }
    }
}

// Takes a node off the list of those the patrol may go to.
// @fn 0x0044C360 void(ecx,s0)
extern "C" void cAI_ControllerIdle_RemoveCandidateNode_0044C360(cAI_ControllerIdle* self, word_t node)
{
    word_t* candidates = &AT(word_t, self, 0x93C);
    for (uint8_t i = 0; i < MAX_CANDIDATES; i++) {
        if (candidates[i] == node) {
            candidates[i] = 0;
            self->numCandidateNodes--;
            return;
        }
    }
}

// Tells the current entity's script that it is back at its home node.
// @fn 0x0044C3A0 void(ecx)
extern "C" void cAI_ControllerIdle_FireHunterReachedHomeNode_0044C3A0(cAI_ControllerIdle* self)
{
    int32_t entityId = self->ids[self->currentSlot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity == nullptr || entity->pendingDeactivate != 0) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (ped != nullptr) {
        TriggerEntityEvent_005DFCC0(ped, EVENT_HUNTER_REACHED_HOME_NODE);
    }
}

// Tells the slot's entity that it has been at this node of its patrol.
// @fn 0x007C08F0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerIdle_SetEntityIdleNode_007C08F0(cAI_ControllerIdle* self, uint8_t slot, void* node)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity != nullptr) {
        AIEntity_t_MarkPatrolNodeVisited_00421070(entity, node);
    }
}

// Whether an event of this type is urgent (?): all but types 0 to 4.
// @fn 0x0044C410 eax(s0)
extern "C" int32_t cAI_ControllerIdle_IsEventUrgent_0044C410(uint32_t eventType)
{
    switch (eventType) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return 0;
    default:
        return 1;
    }
}

// How close to an event of this type the entity goes: 3 units for every type.
// @fn 0x0044C450 st0(s0)
extern "C" float cAI_ControllerIdle_GetEventRadius_0044C450(uint32_t eventType)
{
    (void)eventType;
    return 3.0f;
}

// The slot's entity has looked into the request it was helping with: state 2 becomes 3.
// @fn 0x0044C480 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_MarkEventInvestigated_0044C480(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    uint8_t index = cAI_Manager_t_FindRequestByHelper_0042FDA0(&g_AiManager_006E5F78, entityId);
    if (index == HELP_REQUEST_NOT_FOUND) {
        return;
    }
    cAI_HelpRequest_t* request = &(&AT(cAI_HelpRequest_t, &g_AiManager_006E5F78, 0x850))[index];
    if (request->state == HELP_REQUEST_STATE_2) {
        request->state = HELP_REQUEST_STATE_3;
    }
}

// Picks one of the idle animations that the chosen useable entity offers. A ped with a targeting
// state only gets the ones of type 4.
// @fn 0x0044C4A0 al(ecx)
extern "C" bool cAI_ControllerIdle_PickEntityAnim_0044C4A0(cAI_ControllerIdle* self)
{
    CUseable* useable = (CUseable*)self->currentEntity;
    if (useable == nullptr || (useable->classFlags & CLASS_USEABLE) != CLASS_USEABLE) {
        return false;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[self->currentSlot]];
    bool onlyType4 = false;
    if ((ped->classFlags & CLASS_HUMAN) == CLASS_HUMAN) {
        onlyType4 = ped->targetingState != 0;
    }
    self->idleAnim = 0;

    // The list of animations and weights starts at 1EC, the sum of its weights is at 1FC.
    uint32_t totalWeight = AT(uint32_t, useable, 0x1FC);
    if ((double)totalWeight < 1.0) {
        return false;
    }
    return aAI_Controller_ChooseIdleAnim_0043D480(self, &AT(uint8_t, useable, 0x1EC), onlyType4);
}

// While the current entity stands: every so often checks whether it is in the place of an
// environmental execution, and if so ends the idle there and stands in the other way (?).
// @fn 0x0044C540 void(ecx)
extern "C" void cAI_ControllerIdle_UpdateStand_0044C540(cAI_ControllerIdle* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[self->currentSlot]];
    if (cAI_ControllerIdle_CheckTimer38_007C04A0(self, self->currentSlot) == 0) {
        return;
    }
    uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
    if (FindInCylinder_00537000(&AT(float, frame, 0x70), false, 0.0f, 0.0f) == nullptr) {
        return;
    }
    CallThis<void>(VFUNC(self, 0x1C), self, (uint32_t)self->currentSlot);
    cAI_ControllerIdle_StartStand_0041B610(self, true);
    cAI_ControllerIdle_StartAnimTimer_007C0300(self, self->currentSlot, 4);
}

// @fn 0x0044C640 void(ecx)
extern "C" void cAI_ControllerIdle_Destructor_0044C640(cAI_ControllerIdle* self)
{
    self->vtable = (void**)vt_cAI_ControllerIdle_0063D7A4;
    if (self->initialised != 0) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}
