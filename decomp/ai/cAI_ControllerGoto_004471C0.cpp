// The controllers that send a pack's members somewhere: cAI_ControllerGoto (go to a place, wait and
// retry when that fails, finish there) and cAI_ControllerGotoGunfire (run to where a shot was heard
// and look around the nodes nearby). Both keep one small record per member.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cAI_GunfireNode_t.h"
#include "mh2/classes/cAI_GunfireSlot_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_SLOTS = 16,
    MAX_GUNFIRE_NODES = 16,

    // AIControllerSlot_t::status
    SLOT_PENDING = 1,
    SLOT_RUNNING = 2,
    SLOT_FAILED = 3,
    SLOT_SUCCEEDED = 4,

    // AIGotoSlot_t::state
    GOTO_MOVING_0 = 0,  // on the way, moveSpeed 0
    GOTO_MOVING_1 = 1,  // on the way, moveSpeed 1
    GOTO_WAIT_RETRY = 3,
    GOTO_DONE = 4,

    // cAI_GunfireSlot_t::subState
    GUNFIRE_RUN_TO_SHOT = 0,
    GUNFIRE_WAIT = 1,
    GUNFIRE_NONE = 4,

    // Speech
    SPEECH_ANIM_PURPOSE = 0x22,
    PHRASE_GUNFIRE_08 = 0x08,
    PHRASE_GUNFIRE_0D = 0x0D,
    PHRASE_GUNFIRE_10 = 0x10,
    PHRASE_GUNFIRE_29 = 0x29,

    COMMAND_WAIT = 0,
    DEBUG_STATE_GOTO_RETRY = 0x24,
    EVENT_REACHED_DESTINATION = 0x1B,  // (?)

    PERCEPTION_SHOOTING = 0x800000,  // first word of CAutoPed::perception (?)
};

extern "C" {
extern uint8_t vt_cAI_ControllerGoto_0063D65C[];
extern uint8_t vt_cAI_ControllerGotoGunfire_0063D6A0[];
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint32_t g_AiFrameCounter_0075F71C;

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);  // below 0: fixed short times
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
void AIEntity_t_ClaimEnvironmentalExecution_00425500(AIEntity_t* self, void* execution);
void Sub_004F8C50(CPed* self, void* destination);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
EnvironmentalExecution* EnvironmentalExecution_FindByNavNode_00537130(void* navNode);
EnvironmentalExecution* FindInCylinder_00537000(const float* position, bool skipUsed, float a3, float a4);

void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);

void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);

void cAI_ControllerGoto_ClearVia_00446ED0(cAI_ControllerGoto* self);
void cAI_ControllerGoto_ClearArriveFacing_00446F00(cAI_ControllerGoto* self);
void cAI_ControllerGoto_SetState_00446FD0(cAI_ControllerGoto* self, uint8_t slot, int32_t state);
int32_t cAI_ControllerGoto_GetState_00446FF0(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearArriveTimer_00447010(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearRetryTimer_00447030(cAI_ControllerGoto* self, uint8_t slot);
int32_t cAI_ControllerGoto_GetTargetEntityId_00447070(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearStaggerTimer_004471A0(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_StartStaggerTimer_007BE250(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_CommandGoto_004472C0(cAI_ControllerGoto* self);
void cAI_ControllerGoto_ChooseGotoCommand_00447950(cAI_ControllerGoto* self, word_t a1);
void cAI_ControllerGoto_TurnAtDestination_00447E20(cAI_ControllerGoto* self, word_t slot, word_t atNode);
void cAI_ControllerGoto_UpdateEntity_00448990(cAI_ControllerGoto* self);

// The gunfire controller shares these two with cAI_ControllerFollowThrough (same slot layout).
void cAI_ControllerFollowThrough_SetState_00445C00(aAI_Controller* self, uint8_t slot, int32_t state);
void cAI_ControllerFollowThrough_SetSlotGoal_00445C20(aAI_Controller* self, uint8_t slot, float* goal);
void cAI_ControllerGotoGunfire_CommandRunToGunfire_00448B10(cAI_ControllerGotoGunfire* self);
void cAI_ControllerGotoGunfire_StartWait_004490D0(cAI_ControllerGotoGunfire* self);
void cAI_ControllerGotoGunfire_StartMoveToNode_00449200(cAI_ControllerGotoGunfire* self);
float* cAI_ControllerGotoGunfire_FindPathNodeNearTarget_0043F690(cAI_ControllerGotoGunfire* self, uint8_t slot);
}
// @abi 0x00401000 eax()
// @abi 0x00580EF0 void(s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00420570 eax(ecx)
// @abi 0x00425500 void(ecx,s0)
// @abi 0x004F8C50 void(ecx,s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00537130 eax(s0)
// @abi 0x00537000 eax(s0,s1:b,s2,s3)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x00448C80 void(ecx)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043BB60 void(ecx)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x00446ED0 void(ecx)
// @abi 0x00446F00 void(ecx)
// @abi 0x00446FD0 void(ecx,s0:b,s1)
// @abi 0x00446FF0 eax(ecx,s0:b)
// @abi 0x00447010 void(ecx,s0:b)
// @abi 0x00447030 void(ecx,s0:b)
// @abi 0x00447070 eax(ecx,s0:b)
// @abi 0x004471A0 void(ecx,s0:b)
// @abi 0x007BE250 void(ecx,s0:b)
// @abi 0x004472C0 void(ecx)
// @abi 0x00447950 void(ecx,s0)
// @abi 0x00447E20 void(ecx,s0,s1)
// @abi 0x00448990 void(ecx)
// @abi 0x00445C00 void(ecx,s0:b,s1)
// @abi 0x00445C20 void(ecx,s0:b,s1)
// @abi 0x00448B10 void(ecx)
// @abi 0x004490D0 void(ecx)
// @abi 0x00449200 void(ecx)
// @abi 0x0043F690 eax(ecx,s0:b)

static cAI_GunfireSlot_t* GunfireSlots(cAI_ControllerGotoGunfire* self)
{
    return reinterpret_cast<cAI_GunfireSlot_t*>(self->slotData);
}

static cAI_GunfireNode_t* GunfireNodes(cAI_ControllerGotoGunfire* self)
{
    return reinterpret_cast<cAI_GunfireNode_t*>(self->nodes);
}

// ---------------------------------------------------------------- cAI_ControllerGoto

// Remembers the frame in which the slot's entity joined.
// @fn 0x004471C0 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_MarkAddedFrame_004471C0(cAI_ControllerGoto* self, uint8_t slot)
{
    self->gotoSlots[slot].addedFrame = (int32_t)g_AiFrameCounter_0075F71C;
}

// @fn 0x004471E0 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_ClearAddedFrame_004471E0(cAI_ControllerGoto* self, uint8_t slot)
{
    self->gotoSlots[slot].addedFrame = 0;
}

// Whether the slot's entity joined within the last five AI frames.
// @fn 0x00447200 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGoto_WasAddedRecently_00447200(cAI_ControllerGoto* self, uint8_t slot)
{
    uint32_t addedFrame = (uint32_t)self->gotoSlots[slot].addedFrame;
    if (addedFrame == 0) {
        return 0;
    }
    return g_AiFrameCounter_0075F71C <= addedFrame + 5;
}

// Makes the current entity wait before it tries to go there again.
// @fn 0x007BE300 void(ecx)
extern "C" void cAI_ControllerGoto_CommandWaitRetry_007BE300(cAI_ControllerGoto* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, GOTO_WAIT_RETRY);

    void* command = CreateCommand_0046D670(COMMAND_WAIT);
    SetupCommand_0043BB20(command, 0, 2, 2, 0, 0);

    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_GOTO_RETRY);
}

// Tells the slot's ped it is done: with the destination once somebody arrived, else with none.
// @fn 0x00447550 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_FinishAtDestination_00447550(cAI_ControllerGoto* self, uint8_t slot)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    void* destination = nullptr;
    if (self->anyFinished && self->arrived) {
        destination = self->destination;
    }
    Sub_004F8C50(ped, destination);
    TriggerEntityEvent_005DFCC0(ped, EVENT_REACHED_DESTINATION);
}

// Once only: starts the stagger timers of every member but the given one.
// @fn 0x004CFC70 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_StaggerOthers_004CFC70(cAI_ControllerGoto* self, uint8_t exceptSlot)
{
    if (self->staggered) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_SLOTS; slot++) {
        if (seen == self->count) {
            break;
        }
        if (self->ids[slot] != 0) {
            seen++;
            if (slot != exceptSlot) {
                cAI_ControllerGoto_StartStaggerTimer_007BE250(self, slot);
            }
        }
    }
    self->staggered = 1;
}

// Whether the slot's entity has the environmental execution of this place for itself: the one of the
// destination node (atNode), or the one the ped stands in. Claims the execution on the way.
// @fn 0x00447610 al(ecx,s0:b,s1:b)
extern "C" bool cAI_ControllerGoto_IsAtDestination_00447610(cAI_ControllerGoto* self, uint8_t slot, bool atNode)
{
    EnvironmentalExecution* execution;
    if (atNode) {
        execution = EnvironmentalExecution_FindByNavNode_00537130(self->destination);
    } else {
        CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
        uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
        execution = FindInCylinder_00537000(&AT(float, frame, 0x70), false, 1.1f, 0.0f);
    }
    if (!execution) {
        return false;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (!entity) {
        return false;
    }
    AIEntity_t_ClaimEnvironmentalExecution_00425500(entity, execution);
    return AT(EnvironmentalExecution*, entity, 0x2A0) == execution;
}

// @fn 0x007BE3F0 void(ecx)
extern "C" void cAI_ControllerGoto_Destructor_007BE3F0(cAI_ControllerGoto* self)
{
    self->vtable = (void**)vt_cAI_ControllerGoto_0063D65C;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// The slot's command was called off: back to pending.
// @fn 0x004477A0 void(ecx,s0)
extern "C" void cAI_ControllerGoto_OnCommandAborted_004477A0(cAI_ControllerGoto* self, word_t slot)
{
    cAI_ControllerGoto_SetState_00446FD0(self, (uint8_t)slot, GOTO_DONE);
    cAI_ControllerGoto_ClearArriveTimer_00447010(self, (uint8_t)slot);
    cAI_ControllerGoto_ClearRetryTimer_00447030(self, (uint8_t)slot);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, SLOT_PENDING);
    cAI_ControllerGoto_ClearAddedFrame_004471E0(self, (uint8_t)slot);
}

// Puts the instructions back to their defaults, unless the controller is running.
// @fn 0x004477E0 void(ecx)
extern "C" void cAI_ControllerGoto_Reset_004477E0(cAI_ControllerGoto* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->destination = nullptr;
    cAI_ControllerGoto_ClearVia_00446ED0(self);
    cAI_ControllerGoto_ClearArriveFacing_00446F00(self);
    self->arriveRadius = 0.0f;
    self->moveSpeed = 0;
    self->finishAtDestination = 0;
    self->avoidEnemies = 0;
    AT(int32_t, self, 0x6DC) = 1;
    AT(int32_t, self, 0x6E0) = 0;
    self->staggered = 0;
    self->anyFinished = 0;
    self->arrived = 0;
}

// @fn 0x00447850 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_OnEntityAdded_00447850(cAI_ControllerGoto* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    cAI_ControllerGoto_MarkAddedFrame_004471C0(self, slot);
    if (self->alertOnAdd) {
        AIEntity_t_SetAlertState_00421130(entity, 1);
    }
}

// Sets how long the slot's entity stays at the destination; 7 seconds if it has the
// environmental execution there, else a quarter of a second (the timer's code -3).
// @fn 0x00454A20 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_StartArriveTimer_00454A20(cAI_ControllerGoto* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    bool atDestination = cAI_ControllerGoto_IsAtDestination_00447610(self, slot, true);
    self->gotoSlots[slot].arriveTimer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70((word_t)(atDestination ? 7 : -3));
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True once when the slot's arrive timer has run out; clears it.
// @fn 0x007BE440 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGoto_ConsumeArriveTimer_007BE440(cAI_ControllerGoto* self, uint8_t slot)
{
    if (self->gotoSlots[slot].arriveTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0(self->gotoSlots[slot].arriveTimer);
    if (passed) {
        cAI_ControllerGoto_ClearArriveTimer_00447010(self, slot);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return passed ? 1 : 0;
}

// Sets when the slot's entity tries again: in 7 seconds if it has the execution there, else in 3.
// @fn 0x007BE530 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_StartRetryTimer_007BE530(cAI_ControllerGoto* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    bool atDestination = cAI_ControllerGoto_IsAtDestination_00447610(self, slot, true);
    self->gotoSlots[slot].retryTimer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(atDestination ? 7 : 3);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True once when the slot's retry timer has run out; clears it.
// @fn 0x00447D70 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGoto_ConsumeRetryTimer_00447D70(cAI_ControllerGoto* self, uint8_t slot)
{
    if (self->gotoSlots[slot].retryTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0(self->gotoSlots[slot].retryTimer);
    if (passed) {
        cAI_ControllerGoto_ClearRetryTimer_00447030(self, slot);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return passed ? 1 : 0;
}

// The current entity is done: finishes it at the destination if asked to, and tells the coordinator.
// @fn 0x0043A3B0 void(ecx)
extern "C" void cAI_ControllerGoto_FinishAndSignal_0043A3B0(cAI_ControllerGoto* self)
{
    if (self->finishAtDestination) {
        cAI_ControllerGoto_FinishAtDestination_00447550(self, self->currentSlot);
    }
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
}

// @fn 0x00448390 eax(ecx,s0:b)
extern "C" void* cAI_ControllerGoto_ScalarDeletingDestructor_00448390(cAI_ControllerGoto* self, uint8_t flags)
{
    cAI_ControllerGoto_Destructor_007BE3F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The slot's command failed. If it was on the way, the controller still counts it as finished.
// @fn 0x00448580 void(ecx,s0)
extern "C" void cAI_ControllerGoto_OnCommandFailed_00448580(cAI_ControllerGoto* self, word_t slot)
{
    bool wasGoing = cAI_ControllerGoto_GetState_00446FF0(self, (uint8_t)slot) == GOTO_MOVING_1 ||
                    cAI_ControllerGoto_GetState_00446FF0(self, (uint8_t)slot) == GOTO_MOVING_0;
    cAI_ControllerGoto_SetState_00446FD0(self, (uint8_t)slot, GOTO_DONE);
    cAI_ControllerGoto_ClearArriveTimer_00447010(self, (uint8_t)slot);
    cAI_ControllerGoto_ClearRetryTimer_00447030(self, (uint8_t)slot);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, SLOT_FAILED);
    if (wasGoing) {
        self->anyFinished = 1;
    }
    cAI_ControllerGoto_TurnAtDestination_00447E20(self, slot, 1);
    cAI_ControllerGoto_ClearAddedFrame_004471E0(self, (uint8_t)slot);
}

// Handles a current entity that waits for a command; returns whether it did.
// @fn 0x007BE5E0 eax(ecx)
extern "C" int32_t cAI_ControllerGoto_UpdateOnPending_007BE5E0(cAI_ControllerGoto* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_PENDING) {
        return 0;
    }
    if (self->avoidEnemies) {
        cAI_ControllerGoto_ChooseGotoCommand_00447950(self, 0);
    }
    // Still pending: nothing was chosen, so simply go.
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) == SLOT_PENDING) {
        cAI_ControllerGoto_CommandGoto_004472C0(self);
    }
    return 1;
}

// Handles a current entity whose command failed; returns whether it did.
// @fn 0x007BE690 eax(ecx)
extern "C" int32_t cAI_ControllerGoto_UpdateOnFailed_007BE690(cAI_ControllerGoto* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_FAILED) {
        return 0;
    }
    cAI_ControllerGoto_CommandWaitRetry_007BE300(self);
    cAI_ControllerGoto_ClearStaggerTimer_004471A0(self, self->currentSlot);
    cAI_ControllerGoto_StartRetryTimer_007BE530(self, self->currentSlot);
    return 1;
}

// Updates every member, then lets the controller send its commands (virtual 0x24).
// @fn 0x004489E0 void(ecx)
extern "C" void cAI_ControllerGoto_Update_004489E0(cAI_ControllerGoto* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    for (self->currentSlot = 0; self->currentSlot < MAX_SLOTS; self->currentSlot++) {
        if (self->ids[self->currentSlot] == 0) {
            continue;
        }
        cAI_ControllerGoto_UpdateEntity_00448990(self);
        int32_t targetId = cAI_ControllerGoto_GetTargetEntityId_00447070(self, self->currentSlot);
        aAI_Controller_ReportEntityEvents_004CC990(self, targetId);
        updated++;
        if (updated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---------------------------------------------------------------- cAI_ControllerGotoGunfire

// @fn 0x00422891 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGotoGunfire_GetState_00422891(cAI_ControllerGotoGunfire* self, uint8_t slot)
{
    return GunfireSlots(self)[slot].subState;
}

// @fn 0x007BE910 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGotoGunfire_IsMemberShootingGun_007BE910(cAI_ControllerGotoGunfire* self,
                                                                          uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity || !AIEntity_t_IsHoldingGun_00420570(entity)) {
        return 0;
    }
    uint32_t flags = AT(uint32_t, g_AiPeds_006E5A70[entityId]->perception, 0x0);
    return (flags & PERCEPTION_SHOOTING) != 0;
}

// Starts the shoot timer (3 seconds) when the member first shoots.
// @fn 0x007BE980 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_StartSayTimer_007BE980(cAI_ControllerGotoGunfire* self, uint8_t slot)
{
    if (self->shootTimer != 0 || !cAI_ControllerGotoGunfire_IsMemberShootingGun_007BE910(self, slot)) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->shootTimer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(3);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x007BEA60 eax(ecx)
extern "C" int32_t cAI_ControllerGotoGunfire_HasReactionTimerExpired_007BEA60(cAI_ControllerGotoGunfire* self)
{
    if (self->timer590 == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0(self->timer590);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return passed;
}

// @fn 0x0041F340 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_SayComms29_0041F340(cAI_ControllerGotoGunfire* self, uint8_t slot)
{
    aAI_Controller_Speak_007B91B0(self, self->ids[slot], SPEECH_ANIM_PURPOSE, PHRASE_GUNFIRE_29);
}

// @fn 0x007BEAE0 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_SayComms0DOnce_007BEAE0(cAI_ControllerGotoGunfire* self, uint8_t slot)
{
    if (!self->saidComms0D) {
        self->saidComms0D = 1;
        aAI_Controller_Speak_007B91B0(self, self->ids[slot], SPEECH_ANIM_PURPOSE, PHRASE_GUNFIRE_0D);
    }
}

// Whether the shoot timer has run out and phrase 0x10 is still unsaid. The slot is not used.
// @fn 0x007BEB20 eax(ecx,s0)
extern "C" int32_t cAI_ControllerGotoGunfire_IsSayTimerExpired_007BEB20(cAI_ControllerGotoGunfire* self,
                                                                        word_t /*slot*/)
{
    if (self->saidComms10 || self->shootTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0(self->shootTimer);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return passed;
}

// @fn 0x00437900 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_SayComms10Once_00437900(cAI_ControllerGotoGunfire* self, uint8_t slot)
{
    if (!self->saidComms10) {
        self->saidComms10 = 1;
        aAI_Controller_Speak_007B91B0(self, self->ids[slot], SPEECH_ANIM_PURPOSE, PHRASE_GUNFIRE_10);
    }
}

// @fn 0x0043F870 void(ecx,s0:b)
extern "C" void cAI_ControllerGotoGunfire_SayComms08_0043F870(cAI_ControllerGotoGunfire* self, uint8_t slot)
{
    aAI_Controller_Speak_007B91B0(self, self->ids[slot], SPEECH_ANIM_PURPOSE, PHRASE_GUNFIRE_08);
}

// @fn 0x0040DC10 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_ClearNodes_0040DC10(cAI_ControllerGotoGunfire* self)
{
    cAI_GunfireNode_t* nodes = GunfireNodes(self);
    for (int32_t i = 0; i < MAX_GUNFIRE_NODES; i++) {
        nodes[i].node = nullptr;
        nodes[i].visited = 0;
    }
    self->numNodes = 0;
    self->numVisited = 0;
}

// @fn 0x00448DE0 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_ClearVisitedNodes_00448DE0(cAI_ControllerGotoGunfire* self)
{
    cAI_GunfireNode_t* nodes = GunfireNodes(self);
    for (int32_t i = 0; i < MAX_GUNFIRE_NODES; i++) {
        nodes[i].visited = 0;
    }
    self->numVisited = 0;
}

// Picks one of the nodes not visited yet and marks it; starts over when all have been visited.
// Divides by zero when there are no nodes at all, as the original does.
// @fn 0x007BEBB0 eax(ecx)
extern "C" void* cAI_ControllerGotoGunfire_PickRandomUnvisitedNode_007BEBB0(cAI_ControllerGotoGunfire* self)
{
    if (self->numVisited == self->numNodes) {
        cAI_ControllerGotoGunfire_ClearVisitedNodes_00448DE0(self);
    }
    uint8_t numUnvisited = (uint8_t)(self->numNodes - self->numVisited);
    uint8_t skip = (uint8_t)((uint32_t)Random_00401000() % (uint32_t)numUnvisited);

    cAI_GunfireNode_t* nodes = GunfireNodes(self);
    for (uint8_t i = 0; i < self->numNodes; i++) {
        if (nodes[i].visited) {
            continue;
        }
        if (skip == 0) {
            nodes[i].visited = 1;
            self->numVisited++;
            return nodes[i].node;
        }
        skip--;
    }
    return self->node;
}

// @fn 0x0040F1A0 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_Destructor_0040F1A0(cAI_ControllerGotoGunfire* self)
{
    self->vtable = (void**)vt_cAI_ControllerGotoGunfire_0063D6A0;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Clears everything about the shot, unless the controller is running.
// @fn 0x00448EC0 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_ResetData_00448EC0(cAI_ControllerGotoGunfire* self)
{
    if (self->initialised) {
        return;
    }
    self->node = nullptr;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    self->playerNear = 0;
    self->allWaiting = 0;
    self->saidComms29 = 0;
    self->saidComms0D = 0;
    self->saidComms10 = 0;
    self->waitTimer = 0;
    self->shootTimer = 0;
    self->timer590 = 0;
    cAI_ControllerGotoGunfire_ClearNodes_0040DC10(self);
    aAI_Controller_ResetBase_0043C7F0(self);
}

// Starts the reaction timer (4 seconds) and has the current entity say phrase 0x10.
// @fn 0x00404B70 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_StartReactionTimer_00404B70(cAI_ControllerGotoGunfire* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->timer590 = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(4);
    cAI_ControllerGotoGunfire_SayComms10Once_00437900(self, self->currentSlot);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x004494A0 eax(ecx,s0:b)
extern "C" void* cAI_ControllerGotoGunfire_ScalarDeletingDestructor_004494A0(cAI_ControllerGotoGunfire* self,
                                                                             uint8_t flags)
{
    cAI_ControllerGotoGunfire_Destructor_0040F1A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Handles a current entity whose command succeeded: after the run it waits, after the wait it moves
// to a node nearby, and after anything else the coordinator hears of it. Returns whether it did.
// @fn 0x007BEC60 eax(ecx)
extern "C" int32_t cAI_ControllerGotoGunfire_HandleTaskSucceeded_007BEC60(cAI_ControllerGotoGunfire* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_SUCCEEDED) {
        return 0;
    }
    uint8_t slot = self->currentSlot;
    int32_t finishedState = cAI_ControllerGotoGunfire_GetState_00422891(self, slot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, GUNFIRE_NONE);
    switch (finishedState) {
    case GUNFIRE_RUN_TO_SHOT:
        cAI_ControllerGotoGunfire_StartWait_004490D0(self);
        break;
    case GUNFIRE_WAIT:
        cAI_ControllerGotoGunfire_StartMoveToNode_00449200(self);
        break;
    default:
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        break;
    }
    return 1;
}

// Handles a current entity that waits for a command: it runs to the shot if there is a path node
// near it, else it waits where it is. Returns whether it did.
// @fn 0x007BEEB0 eax(ecx)
extern "C" int32_t cAI_ControllerGotoGunfire_HandleBegin_007BEEB0(cAI_ControllerGotoGunfire* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_PENDING) {
        return 0;
    }
    float* goal = cAI_ControllerGotoGunfire_FindPathNodeNearTarget_0043F690(self, self->currentSlot);
    if (goal) {
        cAI_ControllerFollowThrough_SetSlotGoal_00445C20(self, self->currentSlot, goal);
        cAI_ControllerGotoGunfire_CommandRunToGunfire_00448B10(self);
    } else {
        cAI_ControllerGotoGunfire_StartWait_004490D0(self);
    }
    return 1;
}

// ---------------------------------------------------------------- CGraphPath

// Drops the first node of the path; its cost has to be worked out again.
// @fn 0x00402800 void(ecx)
extern "C" void CGraphPath_PathPopFront_00402800(CGraphPath* self)
{
    PtrList_t* nodes = reinterpret_cast<PtrList_t*>(self->Nodes);
    LinkedList_t_Remove_004EBA80(nodes, nodes->head);
    self->TotalCost = 0;
}
