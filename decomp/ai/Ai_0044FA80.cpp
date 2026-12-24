// Parts of the AI controllers that search for the player (cAI_ControllerSearch) and that stop or
// turn an entity on the spot (cAI_ControllerStop), and of the coordinators that hand pack members
// out to controllers (cAI_CoordinateBoundary, cAI_CoordinateGenericAction).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_ControllerStop.h"
#include "mh2/classes/cAI_CoordinateBoundary.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_ControllerSearch_0063D844[];
extern uint8_t vt_cAI_ControllerStop_0063D894[];
extern uint8_t vt_cAI_CoordinateBoundary_0063D8D8[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id

void Mem_Free_00580EF0(void* memory);
void Vec3_Negate_0060D8C0(void* out, const void* a);
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
EnvironmentalExecution* FindInCylinder_00537000(const void* position, bool skipUsed, float a3, float a4);
word_t ReturnZero_004E08D0();
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t event);

void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);

int32_t AITaskParams_t_GetStopMode_00432112(AITaskParams_t* self);
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
void AITaskParams_t_PushAction_00422913(AITaskParams_t* self, void* action);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
AITaskParams_t* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, CEntity* entity, word_t a6);

void AiRoutines_t_Ctor_0045F6E0(AiRoutines_t* self);
AiRoutine_t* AiRoutines_t_AllocRoutine_00446B60(AiRoutines_t* self);
void AiRoutines_t_ShutdownIfActive_00460940(AiRoutines_t* self);

void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
int32_t aAI_EntityIDArray_HasEntities_0043B4D0(aAI_EntityIDArray* self);
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);

bool aAI_Controller_ChooseIdleAnim_0043D480(aAI_Controller* self, void* aiUseFlags, bool onlyFlag4);
void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t slot, word_t state);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command, word_t commandId);
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
void aAI_Controller_RemoveEntity_0043D2D0(aAI_Controller* self, int32_t entityId);
void aAI_Controller_OnCommandResult_007B9A80(aAI_Controller* self, word_t commandId, int32_t entityId, word_t a3, int32_t succeeded);

void cAI_ControllerGuard_SetSubState_00456F80(aAI_Controller* self, uint8_t slot, word_t state);
void cAI_ControllerSearch_StartGotoNextNode_0044F500(cAI_ControllerSearch* self, word_t startReaction, int32_t useDarkNode);
void cAI_ControllerSearch_StartGotoSearchNode_0044F700(cAI_ControllerSearch* self);
void cAI_ControllerSearch_StartGotoHidingSpot_00450220(cAI_ControllerSearch* self);
void cAI_ControllerSearch_UpdateSlot_00450D20(cAI_ControllerSearch* self);

void cAI_ControllerStop_ReadPosition_00450EC0(cAI_ControllerStop* self, AITaskParams_t* params);
void cAI_ControllerStop_ReadNodeAndPosition_00451030(cAI_ControllerStop* self, AITaskParams_t* params);
void cAI_ControllerStop_StartStopMode1_007C1AB0(cAI_ControllerStop* self);
void cAI_ControllerStop_StartStopMode2_007C1BF0(cAI_ControllerStop* self);
void cAI_ControllerStop_StartFacePosition_00451920(cAI_ControllerStop* self);
void cAI_ControllerStop_StartFaceNode_00451A10(cAI_ControllerStop* self);
void cAI_ControllerStop_StartMeleeAttackVector_007C1D40(cAI_ControllerStop* self);
void cAI_ControllerStop_StartMoveToPosition_00451400(cAI_ControllerStop* self);
void cAI_ControllerStop_UpdateSlot_00451B50(cAI_ControllerStop* self);

void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self);
void aAI_Coordinator_DeleteAllControllers_0045BC20(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_ClearSlotController_0043FE90(aAI_Coordinator* self, uint8_t slot);
word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, word_t state);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, word_t value);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type);
void aAI_Coordinator_DeleteController_00440620(aAI_Coordinator* self, aAI_Controller* controller);
void aAI_Coordinator_DeleteControllerAt_004403F0(aAI_Coordinator* self, uint8_t entry);
void aAI_Coordinator_UpdateControllers_0043FD20(aAI_Coordinator* self);
void aAI_Coordinator_UpdateTaskWaits_00440A90(aAI_Coordinator* self);
cAI_ControllerIdle* aAI_Coordinator_CreateControllerIdle_004400D0(aAI_Coordinator* self);
void cAI_CoordinateBoundary_AssignBoundaryController_00452040(cAI_CoordinateBoundary* self, uint8_t slot);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00537000 eax(s0,s1:b,s2,s3)
// @abi 0x004E08D0 eax()
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00432112 eax(ecx)
// @abi 0x00427510 eax(ecx)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427E50 st0(ecx)
// @abi 0x00422913 void(ecx,s0)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x0045F6E0 void(ecx)
// @abi 0x00446B60 eax(ecx)
// @abi 0x00460940 void(ecx)
// @abi 0x00440D40 void(ecx)
// @abi 0x0043B4D0 eax(ecx)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x0043D480 al(ecx,s0,s1:b)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x00448C80 void(ecx)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x007B98D0 void(ecx,s0:b)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x0043D2D0 void(ecx,s0)
// @abi 0x007B9A80 void(ecx,s0,s1,s2,s3)
// @abi 0x00456F80 void(ecx,s0:b,s1)
// @abi 0x0044F500 void(ecx,s0,s1)
// @abi 0x0044F700 void(ecx)
// @abi 0x00450220 void(ecx)
// @abi 0x00450D20 void(ecx)
// @abi 0x007C1AB0 void(ecx)
// @abi 0x007C1BF0 void(ecx)
// @abi 0x00451920 void(ecx)
// @abi 0x00451A10 void(ecx)
// @abi 0x007C1D40 void(ecx)
// @abi 0x00451400 void(ecx)
// @abi 0x00451B50 void(ecx)
// @abi 0x0043FCE0 void(ecx)
// @abi 0x0045BC20 void(ecx)
// @abi 0x007BC040 void(ecx,s0,s1)
// @abi 0x00440620 void(ecx,s0)
// @abi 0x004403F0 void(ecx,s0:b)
// @abi 0x0043FD20 void(ecx)
// @abi 0x00440A90 void(ecx)
// @abi 0x004400D0 eax(ecx)
// @abi 0x00452040 void(ecx,s0:b)

namespace {
const uint8_t kNumSlots = 16;  // also "not found" for slot searches

// CEntity::classFlags
const uint32_t kClassPed = 0xF;
const uint32_t kClassUseable = 0x20001;
const uint32_t kClassExecutionArea = 0x80000001;

const int32_t kEventMeleeAttackVectorCompleted = 0x3B;  // OnMeleeAttackVectorCompleted
const word_t kCommandIdle = 0x15;
const int32_t kControllerNone = 0x1A;
const uint16_t kWaitForever = 49999;

// AIControllerSlot_t::status
enum SlotStatus {
    SLOT_BEGIN = 1,
    SLOT_RUNNING = 2,
    SLOT_FAILED = 3,
    SLOT_SUCCEEDED = 4,
};

// Per-slot states that mean "doing nothing"
const word_t kSearchStateNone = 9;
const word_t kStopStateNone = 6;
const word_t kStopStateFaceEntity = 5;

// cAI_ControllerStop::mode
enum StopMode {
    STOP_MODE_1 = 1,
    STOP_MODE_2 = 2,
    STOP_FACE_POSITION = 3,
    STOP_FACE_NODE = 4,
    STOP_MELEE_ATTACK_VECTOR = 5,
    STOP_MOVE_TO_POSITION = 6,
    STOP_FACE_ENTITY = 7,
};

void SetPosition(cAI_ControllerStop* self, const float* from)
{
    self->position[0] = from[0];
    self->position[1] = from[1];
    self->position[2] = from[2];
    self->position[3] = from[3];
}
}  // namespace

// ---- cAI_ControllerSearch ----

// Picks an idle animation from the AI use flags of the useable to search. False when there is no
// useable or it has no flags. The last argument is set for a ped that has a targeting state.
// @fn 0x0044FA80 al(ecx)
extern "C" bool cAI_ControllerSearch_PickEntityAnim_0044FA80(cAI_ControllerSearch* self)
{
    CUseable* useable = (CUseable*)self->entity;
    if (!useable || (useable->classFlags & kClassUseable) != kClassUseable) {
        return false;
    }
    uint32_t totalWeight = AT(uint32_t, useable, 0x1FC);
    if (totalWeight < 1) {
        return false;
    }

    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[self->currentSlot]];
    bool targeting = false;
    if ((ped->classFlags & kClassPed) == kClassPed) {
        targeting = ped->targetingState != 0;
    }
    return aAI_Controller_ChooseIdleAnim_0043D480(self, &AT(uint8_t, useable, 0x1EC), targeting);
}

// @fn 0x0046AD20 void(ecx)
extern "C" void cAI_ControllerSearch_Destructor_0046AD20(cAI_ControllerSearch* self)
{
    self->vtable = (void**)vt_cAI_ControllerSearch_0063D844;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x0044FBE0 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_OnTaskFailed_0044FBE0(cAI_ControllerSearch* self, uint8_t slot)
{
    cAI_ControllerGuard_SetSubState_00456F80(self, slot, kSearchStateNone);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_FAILED);
}

// @fn 0x0044FC00 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_OnTaskCancelled_0044FC00(cAI_ControllerSearch* self, uint8_t slot)
{
    cAI_ControllerGuard_SetSubState_00456F80(self, slot, kSearchStateNone);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_BEGIN);
}

// Sends the current entity to the next node on the way (second argument 0: along the path).
// @fn 0x00450200 void(ecx,s0)
extern "C" void cAI_ControllerSearch_StartGotoNextNodeWalk_00450200(cAI_ControllerSearch* self, word_t startReaction)
{
    cAI_ControllerSearch_StartGotoNextNode_0044F500(self, startReaction, 0);
}

// The same with second argument 1, which looks for a dark node instead.
// @fn 0x00450210 void(ecx,s0)
extern "C" void cAI_ControllerSearch_StartGotoNextNodeRun_00450210(cAI_ControllerSearch* self, word_t startReaction)
{
    cAI_ControllerSearch_StartGotoNextNode_0044F500(self, startReaction, 1);
}

// Turns the current entity so that it looks away from the hiding place, against its frame's
// direction at +60.
// @fn 0x00450530 void(ecx)
extern "C" void cAI_ControllerSearch_FaceAwayFromEntity_00450530(cAI_ControllerSearch* self)
{
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    CEntity* hidingPlace = (CEntity*)self->entity;
    uint8_t* frame = AT(uint8_t*, hidingPlace->clump, 0x0);

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&direction, frame + 0x60);
    AIEntity_t_SetHeading_00422B80(aiEntity, &direction, 0);
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x00450590 eax(ecx,s0:b)
extern "C" cAI_ControllerSearch* cAI_ControllerSearch_ScalarDeletingDestructor_00450590(cAI_ControllerSearch* self, uint8_t flags)
{
    cAI_ControllerSearch_Destructor_0046AD20(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Starts the search of the current slot: to the hiding place when there is one, else straight to
// the search node (when it belongs to an execution area) or to the next node on the way there.
// Returns 0 when the slot is not in its begin state.
// @fn 0x004505B0 eax(ecx)
extern "C" int32_t cAI_ControllerSearch_HandleBegin_004505B0(cAI_ControllerSearch* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_BEGIN) {
        return 0;
    }
    aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);

    CEntity* hidingPlace = (CEntity*)self->entity;
    if (hidingPlace) {
        if (hidingPlace->classFlags != kClassExecutionArea) {
            cAI_ControllerSearch_StartGotoHidingSpot_00450220(self);
            return 1;
        }
        self->node = ((EnvironmentalExecution*)hidingPlace)->navNode;
        cAI_ControllerSearch_StartGotoSearchNode_0044F700(self);
        return 1;
    }

    if (self->node) {
        // A node starts with its position.
        if (FindInCylinder_00537000(self->node, false, 1.1f, 0.0f)) {
            cAI_ControllerSearch_StartGotoSearchNode_0044F700(self);
        } else if (ReturnZero_004E08D0()) {
            cAI_ControllerSearch_StartGotoNextNodeRun_00450210(self, 1);
        } else {
            cAI_ControllerSearch_StartGotoNextNodeWalk_00450200(self, 1);
        }
    }
    return 1;
}

// Makes the entity run once it is within 10 units of the search node, and restarts its walk.
// @fn 0x00450970 void(ecx,s0:b)
extern "C" void cAI_ControllerSearch_SwitchToRunIfNear_00450970(cAI_ControllerSearch* self, uint8_t slot)
{
    if (self->run || self->value680) {
        return;
    }
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    if (!aiEntity) {
        return;
    }

    const Vec3* nodePosition = (const Vec3*)self->node;
    if (Vec3DistanceSquared_00415C60(AIEntity_t_GetPosition_0041D3F0(aiEntity), nodePosition) > 100.0f) {
        return;
    }
    self->run = 1;
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_BEGIN);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, kSearchStateNone);
    cAI_ControllerSearch_StartGotoNextNodeWalk_00450200(self, 0);
}

// Updates every used slot, then sends the queued commands (vtable +24).
// @fn 0x00450D70 void(ecx)
extern "C" void cAI_ControllerSearch_Update_00450D70(cAI_ControllerSearch* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);

    uint8_t numUpdated = 0;
    for (self->currentSlot = 0; self->currentSlot < kNumSlots; self->currentSlot++) {
        if (self->ids[self->currentSlot] == 0) {
            continue;
        }
        cAI_ControllerSearch_UpdateSlot_00450D20(self);
        aAI_Controller_ReportEntityEvents_004CC990(self, 0);
        numUpdated++;
        if (numUpdated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---- cAI_ControllerStop ----

// @fn 0x00450DE0 void(ecx)
extern "C" void cAI_ControllerStop_ResetData_00450DE0(cAI_ControllerStop* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->mode = 0;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    self->radiusSq = 0.0f;
    self->targetEntityId = 0;
    self->node = nullptr;
}

// A failed stop signals the coordinator in mode 1 and is tried again in the others, except the
// melee attack vector and facing an entity, where nothing happens. Returns 0 when the slot has not failed.
// @fn 0x00450E40 eax(ecx)
extern "C" int32_t cAI_ControllerStop_HandleTaskFailed_00450E40(cAI_ControllerStop* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_FAILED) {
        return 0;
    }
    switch (self->mode) {
    case STOP_MODE_1:
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        break;
    case STOP_MODE_2:
    case STOP_FACE_POSITION:
    case STOP_FACE_NODE:
    case STOP_MOVE_TO_POSITION:
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_BEGIN);
        break;
    default:
        break;
    }
    return 1;
}

// Takes the position from the instructions if they have one.
// @fn 0x00450F00 void(ecx,s0)
extern "C" void cAI_ControllerStop_ReadOptionalPosition_00450F00(cAI_ControllerStop* self, AITaskParams_t* params)
{
    const Vec4* position = AITaskParams_t_GetPosition_00427510(params);
    if (position) {
        SetPosition(self, &position->x);
    }
}

// Takes position, entity and node; with a node also the radius, at least 0.5, as its square.
// @fn 0x00450F40 void(ecx,s0)
extern "C" void cAI_ControllerStop_ReadPositionEntityNode_00450F40(cAI_ControllerStop* self, AITaskParams_t* params)
{
    SetPosition(self, &AITaskParams_t_GetPosition_00427510(params)->x);
    self->targetEntityId = AITaskParams_t_GetSubjectId_00427B20(params);
    self->node = AITaskParams_t_GetNode_00427330(params);
    if (self->node) {
        float radius = AITaskParams_t_GetRadius_00427E50(params);
        if (radius < 0.5f) {
            radius = 0.5f;
        }
        self->radiusSq = radius * radius;
    }
}

// Takes the node and the position; without a position the node's own is used.
// @fn 0x00450FE0 void(ecx,s0)
extern "C" void cAI_ControllerStop_ReadNodeOrPosition_00450FE0(cAI_ControllerStop* self, AITaskParams_t* params)
{
    self->node = AITaskParams_t_GetNode_00427330(params);
    const Vec4* position = AITaskParams_t_GetPosition_00427510(params);
    if (!position) {
        position = (const Vec4*)self->node;
    }
    SetPosition(self, &position->x);
}

// @fn 0x0043B810 void(ecx,s0)
extern "C" void cAI_ControllerStop_ReadEntity_0043B810(cAI_ControllerStop* self, AITaskParams_t* params)
{
    self->targetEntityId = AITaskParams_t_GetSubjectId_00427B20(params);
}

// Commands the current entity to stand facing the target entity.
// @fn 0x007C1E70 void(ecx)
extern "C" void cAI_ControllerStop_StartFaceEntity_007C1E70(cAI_ControllerStop* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, kStopStateFaceEntity);

    CAutoPed* target = g_AiPeds_006E5A70[self->targetEntityId];
    AITaskParams_t* command = CreateCommand_0046D670(0);
    SetupCommand_0043BB20(command, 0, 2, 2, target, 0);

    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x11);
}

// Tells the level script that the slot's entity has finished its melee attack vector.
// @fn 0x007C1F80 void(ecx,s0:b)
extern "C" void cAI_ControllerStop_FireMeleeAttackVectorCompleted_007C1F80(cAI_ControllerStop* self, uint8_t slot)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    if (ped) {
        TriggerEntityEvent_005DFCC0(ped, kEventMeleeAttackVectorCompleted);
    }
}

// Sets alert state 1. The original is a method of cAI_ControllerStop that does not use its object.
// @fn 0x004515F0 void(s0)
extern "C" void SetEntityMoodIfValid_004515F0(AIEntity_t* entity)
{
    if (entity) {
        AIEntity_t_SetAlertState_00421130(entity, 1);
    }
}

// @fn 0x0043EF00 void(ecx)
extern "C" void cAI_ControllerStop_Destructor_0043EF00(cAI_ControllerStop* self)
{
    self->vtable = (void**)vt_cAI_ControllerStop_0063D894;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Reads what the stop mode needs from the instructions, then deletes them.
// @fn 0x004516A0 void(ecx,s0,s1)
extern "C" void cAI_ControllerStop_SetInstructions_004516A0(cAI_ControllerStop* self, AITaskParams_t* params,
                                                            aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    int32_t mode = AITaskParams_t_GetStopMode_00432112(params);
    switch (mode) {
    case STOP_MODE_1:
        cAI_ControllerStop_ReadPosition_00450EC0(self, params);
        break;
    case STOP_FACE_POSITION:
        cAI_ControllerStop_ReadOptionalPosition_00450F00(self, params);
        break;
    case STOP_FACE_NODE:
        cAI_ControllerStop_ReadPositionEntityNode_00450F40(self, params);
        break;
    case STOP_MELEE_ATTACK_VECTOR:
        cAI_ControllerStop_ReadNodeOrPosition_00450FE0(self, params);
        break;
    case STOP_MOVE_TO_POSITION:
        cAI_ControllerStop_ReadNodeAndPosition_00451030(self, params);
        break;
    case STOP_FACE_ENTITY:
        cAI_ControllerStop_ReadEntity_0043B810(self, params);
        break;
    default:
        break;
    }
    self->mode = mode;
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// @fn 0x00451740 void(ecx,s0:b)
extern "C" void cAI_ControllerStop_OnTaskFailed_00451740(cAI_ControllerStop* self, uint8_t slot)
{
    aAI_Controller_SetState_004458C0(self, slot, kStopStateNone);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_FAILED);
}

// @fn 0x00451760 void(ecx,s0:b)
extern "C" void cAI_ControllerStop_OnTaskSucceeded_00451760(cAI_ControllerStop* self, uint8_t slot)
{
    aAI_Controller_SetState_004458C0(self, slot, kStopStateNone);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_SUCCEEDED);
}

// @fn 0x00451780 void(ecx,s0:b)
extern "C" void cAI_ControllerStop_OnTaskCancelled_00451780(cAI_ControllerStop* self, uint8_t slot)
{
    aAI_Controller_SetState_004458C0(self, slot, kStopStateNone);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, SLOT_BEGIN);
}

// A finished stop signals the coordinator in mode 1 and begins again in the others, except facing
// an entity, where nothing happens; a melee attack vector also tells the script. Returns 0 when the slot has not succeeded.
// @fn 0x004517A0 eax(ecx)
extern "C" int32_t cAI_ControllerStop_HandleTaskSucceeded_004517A0(cAI_ControllerStop* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_SUCCEEDED) {
        return 0;
    }
    switch (self->mode) {
    case STOP_MODE_1:
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        break;
    case STOP_MODE_2:
    case STOP_FACE_POSITION:
    case STOP_FACE_NODE:
    case STOP_MOVE_TO_POSITION:
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_BEGIN);
        break;
    case STOP_MELEE_ATTACK_VECTOR:
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_BEGIN);
        cAI_ControllerStop_FireMeleeAttackVectorCompleted_007C1F80(self, self->currentSlot);
        break;
    default:
        break;
    }
    return 1;
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x00451A80 eax(ecx,s0:b)
extern "C" cAI_ControllerStop* cAI_ControllerStop_ScalarDeletingDestructor_00451A80(cAI_ControllerStop* self, uint8_t flags)
{
    cAI_ControllerStop_Destructor_0043EF00(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Gives the current entity the command of the stop mode. Returns 0 when the slot is not in its
// begin state.
// @fn 0x00451AA0 eax(ecx)
extern "C" int32_t cAI_ControllerStop_HandleBegin_00451AA0(cAI_ControllerStop* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_BEGIN) {
        return 0;
    }
    switch (self->mode) {
    case STOP_MODE_1:
        cAI_ControllerStop_StartStopMode1_007C1AB0(self);
        break;
    case STOP_MODE_2:
        cAI_ControllerStop_StartStopMode2_007C1BF0(self);
        break;
    case STOP_FACE_POSITION:
        cAI_ControllerStop_StartFacePosition_00451920(self);
        break;
    case STOP_FACE_NODE:
        cAI_ControllerStop_StartFaceNode_00451A10(self);
        break;
    case STOP_MELEE_ATTACK_VECTOR:
        cAI_ControllerStop_StartMeleeAttackVector_007C1D40(self);
        break;
    case STOP_MOVE_TO_POSITION:
        cAI_ControllerStop_StartMoveToPosition_00451400(self);
        break;
    case STOP_FACE_ENTITY:
        cAI_ControllerStop_StartFaceEntity_007C1E70(self);
        break;
    default:
        break;
    }
    return 1;
}

// Updates every used slot, then sends the queued commands (vtable +24).
// @fn 0x00451B90 void(ecx)
extern "C" void cAI_ControllerStop_Update_00451B90(cAI_ControllerStop* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);

    uint8_t numUpdated = 0;
    for (self->currentSlot = 0; self->currentSlot < kNumSlots; self->currentSlot++) {
        if (self->ids[self->currentSlot] == 0) {
            continue;
        }
        cAI_ControllerStop_UpdateSlot_00451B50(self);
        aAI_Controller_ReportEntityEvents_004CC990(self, self->targetEntityId);
        numUpdated++;
        if (numUpdated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---- Coordinators ----

// @fn 0x007C1FD0 void(ecx)
extern "C" void aAI_Coordinator_Shutdown_007C1FD0(aAI_Coordinator* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    aAI_Coordinator_DeleteAllControllers_0045BC20(self);
    self->initialised = 0;
}

// Passes the result of an entity's command on to the controller that has the entity.
// @fn 0x00451C60 void(ecx,s0,s1,s2,s3)
extern "C" void aAI_Coordinator_OnTaskResult_00451C60(aAI_Coordinator* self, word_t commandId, int32_t entityId,
                                                      word_t a3, int32_t succeeded)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (slot == kNumSlots) {
        return;
    }
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (controller) {
        aAI_Controller_OnCommandResult_007B9A80(controller, commandId, entityId, a3, succeeded);
    }
}

// @fn 0x00451CB0 void(ecx)
extern "C" void cAI_CoordinateBoundary_ResetData_00451CB0(cAI_CoordinateBoundary* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    self->distance = -1.0f;
    self->enemyId = 0;
}

// @fn 0x00441AA0 void(ecx)
extern "C" void cAI_CoordinateBoundary_Destructor_00441AA0(cAI_CoordinateBoundary* self)
{
    self->vtable = (void**)vt_cAI_CoordinateBoundary_0063D8D8;
    if (self->initialised) {
        aAI_Coordinator_Shutdown_007C1FD0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x00451DC0 eax(ecx,s0:b)
extern "C" cAI_CoordinateBoundary* cAI_CoordinateBoundary_ScalarDeletingDestructor_00451DC0(cAI_CoordinateBoundary* self, uint8_t flags)
{
    cAI_CoordinateBoundary_Destructor_00441AA0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Gives every member in slot state 1 (idle) a boundary controller.
// @fn 0x004B12E0 void(ecx)
extern "C" void cAI_CoordinateBoundary_AssignIdleMembers_004B12E0(cAI_CoordinateBoundary* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t numChecked = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == 1) {
            cAI_CoordinateBoundary_AssignBoundaryController_00452040(self, slot);
        }
        numChecked++;
        if (numChecked == self->count) {
            break;
        }
    }
}

// Hands out idle members, updates the controllers and deletes those that have no entity left.
// @fn 0x00452160 void(ecx)
extern "C" void cAI_CoordinateBoundary_Update_00452160(cAI_CoordinateBoundary* self)
{
    if (self->count == 0) {
        return;
    }
    cAI_CoordinateBoundary_AssignIdleMembers_004B12E0(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);

    if (self->numControllers == 0) {
        return;
    }
    for (uint8_t i = 0; i < kNumSlots; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (controller && !aAI_EntityIDArray_HasEntities_0043B4D0(controller)) {
            aAI_Coordinator_DeleteControllerAt_004403F0(self, i);
        }
    }
}

// Takes the slot's entity away from its controller, marks the slot idle, and deletes the
// controller if that was its last entity.
// @fn 0x004524D0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ReleaseEntityAndController_004524D0(aAI_Coordinator* self, uint8_t slot)
{
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    aAI_Controller_RemoveEntity_0043D2D0(controller, self->ids[slot]);
    aAI_Coordinator_ClearSlotController_0043FE90(self, slot);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, 1);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kControllerNone);
    if (!aAI_EntityIDArray_HasEntities_0043B4D0(controller)) {
        aAI_Coordinator_DeleteController_00440620(self, controller);
    }
}

// @fn 0x00452530 void(ecx)
extern "C" void cAI_CoordinateGenericAction_ResetData_00452530(cAI_CoordinateGenericAction* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    self->controllerType = kControllerNone;
    self->node = nullptr;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    self->hasPosition = 0;
    self->radius = 0.0f;
    self->entityId = 0;
    self->distance = 0.0f;
    self->path = nullptr;
    AT(int32_t, self, 0x2F4) = 0;
    self->value300 = 0;
    self->moveMode = 1;
    AT(int32_t, self, 0x308) = 0;
    self->alertLevel = 9;
    AT(int32_t, self, 0x310) = 3;
    self->hideTime = 0;
    AT(int32_t, self, 0x318) = 0;
    AT(int32_t, self, 0x31C) = 0;
    AT(int32_t, self, 0x320) = 0;
}

// Makes an idle controller whose only routine (type 1) is to stand for 49999 seconds.
// @fn 0x004528C0 void(ecx)
extern "C" void cAI_CoordinateGenericAction_CreateStandIdle_004528C0(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerIdle* controller = aAI_Coordinator_CreateControllerIdle_004400D0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, 0x10);

    AiRoutines_t routines;
    AiRoutines_t_Ctor_0045F6E0(&routines);
    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(&routines);
    routine->type = 1;
    routine->waitMin = kWaitForever;
    routine->waitMax = kWaitForever;

    AITaskParams_t* command = CreateCommand_0046D670(kCommandIdle);
    AITaskParams_t_PushAction_00422913(command, routine);
    CallThis<void>(VFUNC(controller, 0x2C), controller, command, (aAI_Coordinator*)self);  // SetInstructions
    AiRoutines_t_ShutdownIfActive_00460940(&routines);
}

// The same with a routine of type 0 that follows the action's path.
// @fn 0x00452940 void(ecx)
extern "C" void cAI_CoordinateGenericAction_CreatePathIdle_00452940(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerIdle* controller = aAI_Coordinator_CreateControllerIdle_004400D0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, 0x11);

    AiRoutines_t routines;
    AiRoutines_t_Ctor_0045F6E0(&routines);
    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(&routines);
    routine->type = 0;
    routine->waitMin = kWaitForever;
    routine->waitMax = kWaitForever;
    routine->path = self->path;

    AITaskParams_t* command = CreateCommand_0046D670(kCommandIdle);
    AITaskParams_t_PushAction_00422913(command, routine);
    CallThis<void>(VFUNC(controller, 0x2C), controller, command, (aAI_Coordinator*)self);  // SetInstructions
    AiRoutines_t_ShutdownIfActive_00460940(&routines);
}
