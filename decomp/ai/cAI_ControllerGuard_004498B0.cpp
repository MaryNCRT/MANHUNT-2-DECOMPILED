// Entity controllers of the AI: the guard controller (cAI_ControllerGuard: members stand at or
// wander around a guard node), the hide controller (cAI_ControllerHide), the update of the
// goto-gunfire controller and the idle controller's instructions.
// A controller keeps 16 slots, one per entity id; currentSlot is the slot being updated.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cAI_ControllerGuard.h"
#include "mh2/classes/cAI_ControllerHide.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_GuardSlot_t.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_HideSlot_t.h"
#include "mh2/classes/cAI_IdleDefinition_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_SLOTS = 16,

    // AIControllerSlot_t state
    SLOT_BEGIN = 1,
    SLOT_EXECUTING = 2,
    SLOT_FAILED = 3,
    SLOT_SUCCEEDED = 4,

    // cAI_GuardSlot_t::subState
    GUARD_STAND = 2,
    GUARD_NONE = 3,

    // cAI_HideSlot_t::subState
    HIDE_NONE = 1,

    COMMAND_STAND = 0,
    DEBUG_STATE_GUARD_STAND = 0x17,

    // Anim purposes of speech that removing an entity leaves alone
    SPEECH_DEFAULT = 0x13,
    SPEECH_NONE = 0x22,

    PHRASE_HIDING = 0x14,  // (?)

    EVENT_GUARD_IDLE = 0x4C,  // script event OnGuardIdle
};

extern "C" {
extern uint8_t vt_cAI_ControllerGuard_0063D6F0[];
extern uint8_t vt_cAI_ControllerHide_0063D740[];
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id

int32_t Random_00401000();
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
void* AITaskParams_t_PopAction_0043765C(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);

void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
void aAI_Controller_SpeakOnClassChange_0043C8D0(aAI_Controller* self);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
int32_t aAI_Controller_ConsumePendingTaskDone_004B3190(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
int32_t aAI_Controller_HandleTaskSucceeded_007C1580(aAI_Controller* self);

void cAI_ControllerGotoGunfire_UpdateReadyState_00448F30(cAI_ControllerGotoGunfire* self);
void cAI_ControllerGotoGunfire_UpdateSlot_00449870(cAI_ControllerGotoGunfire* self);

// The search controller's slots have the same layout as the guard's, and the linker folded
// their accessors: sub state at +0, and at +C "anim started" there, the speech definition here.
word_t cAI_ControllerSearch_GetSubState_0044F140(aAI_Controller* self, uint8_t slot);
void* cAI_ControllerSearch_GetAnimStarted_0044F300(aAI_Controller* self, uint8_t slot);
word_t cAI_ControllerGuard_GetIsWandering_00449CA0(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_ClearSpeech_00449D70(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_FaceGuardDirection_0044A690(cAI_ControllerGuard* self, uint8_t slot);
int32_t cAI_ControllerGuard_HandleBegin_007BF8E0(cAI_ControllerGuard* self);

// Shared with the follow-through controller: writes the slot's sub state.
void cAI_ControllerFollowThrough_SetState_00445C00(aAI_Controller* self, uint8_t slot, word_t state);
void cAI_ControllerHide_ClearTimer_0044ACD0(cAI_ControllerHide* self, uint8_t slot);
void cAI_ControllerHide_StartHide_007BFB40(cAI_ControllerHide* self);
}
// @abi 0x00401000 eax()
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AA0 eax()
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427E50 st0(ecx)
// @abi 0x00427510 eax(ecx)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427A00 eax(ecx)
// @abi 0x00427D30 eax(ecx)
// @abi 0x0043765C eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00420A90 void(ecx,s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x004670B0 void(s0:b)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x00448C80 void(ecx)
// @abi 0x0043BB60 void(ecx)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x0043C8D0 void(ecx)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x004B3190 eax(ecx,s0:b)
// @abi 0x004346A0 eax(ecx)
// @abi 0x007C1580 eax(ecx)
// @abi 0x00448F30 void(ecx)
// @abi 0x00449870 void(ecx)
// @abi 0x0044F140 eax(ecx,s0:b)
// @abi 0x0044F300 eax(ecx,s0:b)
// @abi 0x00449CA0 eax(ecx,s0:b)
// @abi 0x00449D70 void(ecx,s0:b)
// @abi 0x0044A690 void(ecx,s0:b)
// @abi 0x007BF8E0 eax(ecx)
// @abi 0x00445C00 void(ecx,s0:b,s1)
// @abi 0x0044ACD0 void(ecx,s0:b)
// @abi 0x007BFB40 void(ecx)

static inline cAI_GuardSlot_t* GuardSlot(cAI_ControllerGuard* self, uint8_t slot) { return &((cAI_GuardSlot_t*)self->slotData)[slot]; }
static inline cAI_HideSlot_t* HideSlot(cAI_ControllerHide* self, uint8_t slot) { return &((cAI_HideSlot_t*)self->slotData)[slot]; }

// Position of the ped in the slot, from its frame's matrix. Null without a ped, and the
// callers read it all the same, as in the original.
static inline const Vec4* MemberPosition(const aAI_Controller* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? &AT(const Vec4, *(uint8_t**)ped->clump, 0x70) : nullptr;
}

// Squared distance from the guard node to a point one unit above the member's position.
static inline float DistanceSqToGuardNode(const cAI_ControllerGuard* self, uint8_t slot)
{
    Vec4 position = *MemberPosition(self, slot);
    position.y = (float)(position.y + 1.0);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, self->guardNodeCopy, &position);
    return Vec3_LengthSquared_0060DA30(&offset);
}

// Updates every member that runs to a gunfire position, then sends the queued commands.
// @fn 0x004498B0 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_Update_004498B0(cAI_ControllerGotoGunfire* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    cAI_ControllerGotoGunfire_UpdateReadyState_00448F30(self);
    uint8_t updated = 0;
    self->currentSlot = 0;
    do {
        if (self->ids[self->currentSlot] != 0) {
            cAI_ControllerGotoGunfire_UpdateSlot_00449870(self);
            aAI_Controller_ReportEntityEvents_004CC990(self, 0);
            updated++;
            if (updated == self->count) {
                break;
            }
        }
        self->currentSlot++;
    } while (self->currentSlot < MAX_SLOTS);
    CallThis<void>(VFUNC(self, 0x24), self);
}

// Takes the guard node, radius, facing and alert level from the parameters and deletes them.
// @fn 0x00449AF0 void(ecx,s0,s1)
extern "C" void cAI_ControllerGuard_SetInstructions_00449AF0(cAI_ControllerGuard* self, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    self->guardNode = AITaskParams_t_GetNode_00427330(params);
    float radius = AITaskParams_t_GetRadius_00427E50(params);
    self->guardNodeCopy = self->guardNode;
    self->radiusSq = (float)((double)radius * radius);
    const Vec4* facePosition = AITaskParams_t_GetPosition_00427510(params);
    if (facePosition) {
        self->facePosition[0] = facePosition->x;
        self->facePosition[1] = facePosition->y;
        self->facePosition[2] = facePosition->z;
        self->facePosition[3] = facePosition->w;
        self->hasFacePosition = 1;
    }
    self->faceEntityId = AITaskParams_t_GetSubjectId_00427B20(params);
    self->alertLevel = AITaskParams_t_GetContactLevel_00427A00(params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// Clears the instructions, unless the controller is in use. The alert level is left as it was.
// @fn 0x00449BA0 void(ecx)
extern "C" void cAI_ControllerGuard_ResetData_00449BA0(cAI_ControllerGuard* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->radiusSq = 0.0f;
    self->guardNode = nullptr;
    self->guardNodeCopy = nullptr;
    self->facePosition[3] = 0.0f;
    self->facePosition[2] = 0.0f;
    self->facePosition[1] = 0.0f;
    self->facePosition[0] = 0.0f;
    self->hasFacePosition = 0;
    self->faceEntityId = 0;
}

// If the current slot's command failed, makes the slot begin again. Returns 1 when it did.
// @fn 0x007BEF60 eax(ecx)
extern "C" int32_t aAI_Controller_HandleTaskFailed_007BEF60(aAI_Controller* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_FAILED) {
        return 0;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_BEGIN);
    return 1;
}

// Sets the slot's sub state. The search controller uses it too.
// @fn 0x00456F80 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerGuard_SetSubState_00456F80(cAI_ControllerGuard* self, uint8_t slot, word_t subState)
{
    GuardSlot(self, slot)->subState = (int32_t)subState;
}

// Makes the member wait 3 to 6 seconds.
// @fn 0x0045CEC0 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_StartWaitTimer_0045CEC0(cAI_ControllerGuard* self, uint8_t slot)
{
    uint8_t seconds = (uint8_t)((Random_00401000() & 3) + 3);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    GuardSlot(self, slot)->waitTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Has the slot's waiting time run out?
// @fn 0x007BEFC0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGuard_IsWaitTimerExpired_007BEFC0(cAI_ControllerGuard* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t expired = cGEN_Timer_t_HasPassed_00569AB0(GuardSlot(self, slot)->waitTimer);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return expired;
}

// Picks how many times (2 to 6) the speech countdown runs before the next speech.
// @fn 0x007BF030 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_SetRandomSpeechCount_007BF030(cAI_ControllerGuard* self, uint8_t slot)
{
    GuardSlot(self, slot)->speechCountdown = (int8_t)((uint32_t)Random_00401000() % 5 + 2);
}

// Counts the speech countdown down. Returns 1 once it is at zero.
// @fn 0x00449DC0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGuard_DecrementSpeechCount_00449DC0(cAI_ControllerGuard* self, uint8_t slot)
{
    int8_t* countdown = &GuardSlot(self, slot)->speechCountdown;
    int8_t left = (int8_t)(*countdown - 1);
    if (left > 0) {
        *countdown = left;
        return 0;
    }
    *countdown = 0;
    return 1;
}

// Sets the slot's speech timer to 30 seconds from now.
// @fn 0x004103D0 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_StartSpeechTimer_004103D0(cAI_ControllerGuard* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    GuardSlot(self, slot)->speechTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(30);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Sets the slot's speech timer to now, so that it runs out at once.
// @fn 0x007BF060 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_SetSpeechTimerNow_007BF060(cAI_ControllerGuard* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    GuardSlot(self, slot)->speechTimer = (int32_t)cGEN_Timer_t_GetTime_00569AA0();
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Returns 1 and stops the speech timer if it was running and has run out.
// @fn 0x007BF0D0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGuard_CheckSpeechTimer_007BF0D0(cAI_ControllerGuard* self, uint8_t slot)
{
    int32_t* speechTimer = &GuardSlot(self, slot)->speechTimer;
    int32_t time = *speechTimer;
    if (time == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t expired = cGEN_Timer_t_HasPassed_00569AB0(time);
    if (expired) {
        *speechTimer = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return expired ? 1 : 0;
}

// Destructor.
// @fn 0x00448C30 void(ecx)
extern "C" void cAI_ControllerGuard_Destructor_00448C30(cAI_ControllerGuard* self)
{
    self->vtable = (void**)vt_cAI_ControllerGuard_0063D6F0;
    if (self->initialised != 0) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// The slot's command failed.
// @fn 0x0044A170 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_OnTaskFailed_0044A170(cAI_ControllerGuard* self, uint8_t slot)
{
    cAI_ControllerGuard_SetSubState_00456F80(self, slot, GUARD_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_FAILED);
}

// The slot's command succeeded.
// @fn 0x0044A190 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_OnTaskSucceeded_0044A190(cAI_ControllerGuard* self, uint8_t slot)
{
    cAI_ControllerGuard_SetSubState_00456F80(self, slot, GUARD_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_SUCCEEDED);
}

// The slot's command was cancelled: the slot begins again.
// @fn 0x0044A1B0 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_OnTaskCancelled_0044A1B0(cAI_ControllerGuard* self, uint8_t slot)
{
    cAI_ControllerGuard_SetSubState_00456F80(self, slot, GUARD_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_BEGIN);
}

// An entity joined: it becomes calm, its script hears OnGuardIdle and its speech timers start.
// @fn 0x0044A1D0 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_OnEntityAdded_0044A1D0(cAI_ControllerGuard* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    AIEntity_t_SetAlertState_00421130(entity, 0);
    aAI_EntityInterface_NullStub_ret4_004670B0(1);
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (ped) {
        TriggerEntityEvent_005DFCC0((CEntity*)ped, EVENT_GUARD_IDLE);
    }
    AT(int32_t, entity, 0x104) = 1;  // on guard (?)
    cAI_ControllerGuard_SetRandomSpeechCount_007BF030(self, slot);
    cAI_ControllerGuard_StartSpeechTimer_004103D0(self, slot);
}

// An entity leaves: its alert state becomes 4 and the guard speech it was playing stops.
// @fn 0x0044A240 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_OnEntityRemoved_0044A240(cAI_ControllerGuard* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetAlertState_00421130(entity, 4);
    AT(int32_t, entity, 0x104) = 0;
    void* speech = cAI_ControllerSearch_GetAnimStarted_0044F300(self, slot);
    if (!speech) {
        return;
    }
    aAI_EntityInterface_NullStub_ret4_004670B0(0);
    int32_t animPurpose = AT(int32_t, speech, 0x4);
    if (animPurpose != SPEECH_NONE && animPurpose != SPEECH_DEFAULT) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, animPurpose);
    }
}

// Forgets the current slot's speech once it has finished playing.
// @fn 0x007BF550 void(ecx)
extern "C" void cAI_ControllerGuard_UpdateSpeechFinished_007BF550(cAI_ControllerGuard* self)
{
    uint8_t slot = self->currentSlot;
    if (cAI_ControllerSearch_GetAnimStarted_0044F300(self, slot) && aAI_Controller_ConsumePendingTaskDone_004B3190(self, slot)) {
        cAI_ControllerGuard_ClearSpeech_00449D70(self, self->currentSlot);
    }
}

// Switches the member between wandering and standing.
// @fn 0x007BF5B0 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_ToggleWandering_007BF5B0(cAI_ControllerGuard* self, uint8_t slot)
{
    bool wandering = cAI_ControllerGuard_GetIsWandering_00449CA0(self, slot) != 0;
    GuardSlot(self, slot)->wandering = wandering ? 0 : 1;
}

// Is the member too far from the guard node, that is outside the guard radius (at least 2 units)?
// @fn 0x0044A370 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGuard_IsAwayFromGuardNode_0044A370(cAI_ControllerGuard* self, uint8_t slot)
{
    float limitSq = 4.0f;
    if (limitSq < self->radiusSq) {
        limitSq = self->radiusSq;
    }
    return limitSq < DistanceSqToGuardNode(self, slot) ? 1 : 0;
}

// Is the member within the coordinator's outer radius of the guard node?
// @fn 0x0044A780 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGuard_IsMemberWithinOuterRadius_0044A780(cAI_ControllerGuard* self, uint8_t slot)
{
    float outerRadiusSq = ((const cAI_CoordinateGuard*)self->coordinator)->outerRadiusSq;
    return outerRadiusSq > DistanceSqToGuardNode(self, slot) ? 1 : 0;
}

// Compiler-made deleting destructor (vtable slot 0).
// @fn 0x0044A840 eax(ecx,s0:b)
extern "C" cAI_ControllerGuard* cAI_ControllerGuard_ScalarDeletingDestructor_0044A840(cAI_ControllerGuard* self, uint8_t flags)
{
    cAI_ControllerGuard_Destructor_00448C30(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes the current member stand still and face the guard direction.
// @fn 0x007BF7D0 void(ecx)
extern "C" void cAI_ControllerGuard_StartStand_007BF7D0(cAI_ControllerGuard* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_EXECUTING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, GUARD_STAND);
    void* command = CreateCommand_0046D670(COMMAND_STAND);
    SetupCommand_0043BB20(command, 0, 2, 2, 0, 0);
    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_GUARD_STAND);
    cAI_ControllerGuard_FaceGuardDirection_0044A690(self, self->currentSlot);
}

// Should the current member run to its guard node? Yes at alert level 1 or below, or inside
// the outer radius; at level 2 also when it is less than 40 units from the node.
// @fn 0x0044A900 eax(ecx)
extern "C" int32_t cAI_ControllerGuard_ShouldRun_0044A900(cAI_ControllerGuard* self)
{
    if (self->alertLevel <= 1 || cAI_ControllerGuard_IsMemberWithinOuterRadius_0044A780(self, self->currentSlot)) {
        return 1;
    }
    if (self->alertLevel < 3) {
        int32_t entityId = self->ids[self->currentSlot];
        if (entityId != 0) {
            const Vec3* node = (const Vec3*)self->guardNode;
            const Vec3* position = AIEntity_t_GetPosition_0041D3F0(g_AiEntities_006E5B74[entityId]);
            if (Vec3DistanceSquared_00415C60(node, position) < 1600.0f) {
                return 1;
            }
        }
    }
    return 0;
}

// A member that stands begins something new when its waiting time is over (0044A2D0).
static void UpdateGuardStanding(cAI_ControllerGuard* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_EXECUTING) {
        return;
    }
    uint8_t slot = self->currentSlot;
    if (cAI_ControllerSearch_GetSubState_0044F140(self, slot) == GUARD_STAND && cAI_ControllerGuard_IsWaitTimerExpired_007BEFC0(self, slot)) {
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_BEGIN);
        cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, GUARD_NONE);
    }
}

// Updates the current member: speech first, then whichever step its slot state asks for.
// @fn 0x0044AAE0 void(ecx)
extern "C" void cAI_ControllerGuard_UpdateSlot_0044AAE0(cAI_ControllerGuard* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) == 0) {
        return;
    }
    cAI_ControllerGuard_UpdateSpeechFinished_007BF550(self);
    if (cAI_ControllerGuard_HandleBegin_007BF8E0(self) || aAI_Controller_HandleTaskSucceeded_007C1580(self) ||
        aAI_Controller_HandleTaskFailed_007BEF60(self)) {
        return;
    }
    UpdateGuardStanding(self);
}

// Updates every guarding member, then sends the queued commands.
// @fn 0x0044AB30 void(ecx)
extern "C" void cAI_ControllerGuard_Update_0044AB30(cAI_ControllerGuard* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    self->currentSlot = 0;
    do {
        if (self->ids[self->currentSlot] != 0) {
            cAI_ControllerGuard_UpdateSlot_0044AAE0(self);
            aAI_Controller_ReportEntityEvents_004CC990(self, 0);
            aAI_Controller_SpeakOnClassChange_0043C8D0(self);
            updated++;
            if (updated == self->count) {
                break;
            }
        }
        self->currentSlot++;
    } while (self->currentSlot < MAX_SLOTS);
    CallThis<void>(VFUNC(self, 0x24), self);
}

// Takes whom to hide from, the radius and the time from the parameters and deletes them.
// @fn 0x0044ABA0 void(ecx,s0,s1)
extern "C" void cAI_ControllerHide_SetInstructions_0044ABA0(cAI_ControllerHide* self, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    self->targetEntityId = AITaskParams_t_GetSubjectId_00427B20(params);
    float radius = AITaskParams_t_GetRadius_00427E50(params);
    self->radiusSq = (float)((double)radius * radius);
    self->hideTime = AITaskParams_t_GetDuration_00427D30(params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// Clears the instructions, unless the controller is in use.
// @fn 0x0044AC00 void(ecx)
extern "C" void cAI_ControllerHide_ResetData_0044AC00(cAI_ControllerHide* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->radiusSq = 0.0f;
    self->targetEntityId = 0;
    self->hideTime = 0;
    self->hideTimer = 0;
}

// Sets the slot's timer to 4 to 6 seconds from now.
// @fn 0x0045C130 void(ecx,s0:b)
extern "C" void cAI_ControllerHide_StartTimer_0045C130(cAI_ControllerHide* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t delay = 4000 + (uint32_t)Random_00401000() % 2000;
    HideSlot(self, slot)->timer = (int32_t)((uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Returns 1 and starts the slot's timer again if it was running and has run out.
// @fn 0x007BFA60 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerHide_CheckTimer_007BFA60(cAI_ControllerHide* self, uint8_t slot)
{
    int32_t time = HideSlot(self, slot)->timer;
    if (time == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t expired = cGEN_Timer_t_HasPassed_00569AB0(time);
    if (expired) {
        cAI_ControllerHide_ClearTimer_0044ACD0(self, slot);
        cAI_ControllerHide_StartTimer_0045C130(self, slot);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return expired ? 1 : 0;
}

// Destructor.
// @fn 0x0041FC90 void(ecx)
extern "C" void cAI_ControllerHide_Destructor_0041FC90(cAI_ControllerHide* self)
{
    self->vtable = (void**)vt_cAI_ControllerHide_0063D740;
    if (self->initialised != 0) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// The slot's command failed.
// @fn 0x0044AEB0 void(ecx,s0:b)
extern "C" void cAI_ControllerHide_OnTaskFailed_0044AEB0(cAI_ControllerHide* self, uint8_t slot)
{
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, HIDE_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_FAILED);
}

// The slot's command succeeded.
// @fn 0x0044AED0 void(ecx,s0:b)
extern "C" void cAI_ControllerHide_OnTaskSucceeded_0044AED0(cAI_ControllerHide* self, uint8_t slot)
{
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, HIDE_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_SUCCEEDED);
}

// The slot's command was cancelled: the slot begins again.
// @fn 0x0044AEF0 void(ecx,s0:b)
extern "C" void cAI_ControllerHide_OnTaskCancelled_0044AEF0(cAI_ControllerHide* self, uint8_t slot)
{
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, HIDE_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_BEGIN);
}

// If the current slot is to begin, sends its member to hide. Returns 1 when it did.
// @fn 0x00447C40 eax(ecx)
extern "C" int32_t cAI_ControllerHide_HandleBegin_00447C40(cAI_ControllerHide* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_BEGIN) {
        return 0;
    }
    cAI_ControllerHide_StartHide_007BFB40(self);
    return 1;
}

// Compiler-made deleting destructor (vtable slot 0).
// @fn 0x0044B140 eax(ecx,s0:b)
extern "C" cAI_ControllerHide* cAI_ControllerHide_ScalarDeletingDestructor_0044B140(cAI_ControllerHide* self, uint8_t flags)
{
    cAI_ControllerHide_Destructor_0041FC90(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// A member that is hiding says something each time its timer runs out (0044B160, 0044B100).
static void UpdateHiding(cAI_ControllerHide* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_EXECUTING) {
        return;
    }
    if (cAI_ControllerHide_CheckTimer_007BFA60(self, self->currentSlot)) {
        int32_t entityId = self->ids[self->currentSlot];
        if (entityId != 0) {
            aAI_Controller_Speak_007B91B0(self, entityId, SPEECH_NONE, PHRASE_HIDING);
        }
    }
}

// Updates the current member with whichever step its slot state asks for.
// @fn 0x0044B180 void(ecx)
extern "C" void cAI_ControllerHide_UpdateSlot_0044B180(cAI_ControllerHide* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) || cAI_ControllerHide_HandleBegin_00447C40(self) ||
        aAI_Controller_HandleTaskSucceeded_007C1580(self) || aAI_Controller_HandleTaskFailed_007BEF60(self)) {
        return;
    }
    UpdateHiding(self);
}

// Updates every hiding member, then sends the queued commands.
// @fn 0x0044B1C0 void(ecx)
extern "C" void cAI_ControllerHide_Update_0044B1C0(cAI_ControllerHide* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    self->currentSlot = 0;
    do {
        if (self->ids[self->currentSlot] != 0) {
            cAI_ControllerHide_UpdateSlot_0044B180(self);
            aAI_Controller_ReportEntityEvents_004CC990(self, self->targetEntityId);
            updated++;
            if (updated == self->count) {
                break;
            }
        }
        self->currentSlot++;
    } while (self->currentSlot < MAX_SLOTS);
    CallThis<void>(VFUNC(self, 0x24), self);
}

// Copies the idle definition out of the parameters and deletes them.
// @fn 0x0044B230 void(ecx,s0,s1)
extern "C" void cAI_ControllerIdle_SetInstructions_0044B230(cAI_ControllerIdle* self, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    *(cAI_IdleDefinition_t*)self->definition = *(const cAI_IdleDefinition_t*)AITaskParams_t_PopAction_0043765C(params);
    self->hasDefinition = 1;
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}
