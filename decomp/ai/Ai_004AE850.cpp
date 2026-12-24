// AI controllers, one per squad behaviour, each running up to 16 entity slots:
// most of ControllerBoundary (guard an area, attack a target that comes inside), the small
// functions of ControllerCamp (stay at a node) and the first ones of ControllerCombatBlind.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_ControllerBoundary.h"
#include "mh2/classes/cAI_ControllerCamp.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_cAI_ControllerBoundary_0063D3A4[];
extern uint8_t vt_cAI_ControllerCamp_0063D3E4[];
extern uint8_t vt_aAI_EntityIDArray_0063D178[];

extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern cAI_UniqueIdManager_t g_AiUniqueIdManager_006E7250;

// Squared distances of ControllerBoundary.
extern float g_BoundaryFarFromCentreSq_00687F00;
extern float g_BoundaryNearCentreSq_00687F04;
extern float g_BoundaryTargetRangeSq_00687F08;

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(Vec4* out, const Vec3* a, const Vec3* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);

word_t cAI_Goal_t_GetNode_0045EA10(cAI_Goal_t* self);
word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
word_t cAI_Goal_t_GetPath_0045EA70(cAI_Goal_t* self);

int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(cAI_UniqueIdManager_t* self, int32_t id);
void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(cAI_UniqueIdManager_t* self, int32_t id);

AITaskParams_t* CreateCommand_0046D670(int32_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t state);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
void AIEntity_t_FaceEntity_00422BB0(AIEntity_t* self, int32_t otherId);

void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_Shutdown_0043C620(aAI_Controller* self);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t slot, word_t state);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);
int32_t aAI_Controller_CallEntityQuery3C_007B9720(aAI_Controller* self, uint8_t slot);
// Hands the controller on to 0043B5D0 in ecx.
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);

void cAI_ControllerBoundary_SetState_00441920(cAI_ControllerBoundary* self, uint8_t slot, word_t state);
void cAI_ControllerBoundary_SetSlotValue10_004419A0(cAI_ControllerBoundary* self, uint8_t slot, word_t value);
word_t cAI_ControllerBoundary_ClearWaitTimer_00441A50(cAI_ControllerBoundary* self, uint8_t slot);
void cAI_ControllerBoundary_UpdateEntity_00442820(cAI_ControllerBoundary* self);

void cAI_ControllerCamp_CommandCamp_00442AE0(cAI_ControllerCamp* self);
void cAI_ControllerCamp_UpdateEntity_00442ED0(cAI_ControllerCamp* self);

word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_UpdateAttackHit_0043E470(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_EndCombatCommand_00441EC0(aAI_ControllerCombat* self, word_t slot, word_t status);
void cAI_ControllerCombatBlind_ClearSlotTimer08_00443370(cAI_ControllerCombatBlind* self, uint8_t slot);

void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
}
// @abi 0x00401000 eax()
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x0045EA10 eax(ecx)
// @abi 0x0045E9A0 eax(ecx)
// @abi 0x0045EA70 eax(ecx)
// @abi 0x0043AF00 eax(ecx,s0)
// @abi 0x00435350 void(ecx,s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427D30 eax(ecx)
// @abi 0x004277C0 eax(ecx)
// @abi 0x00427E50 st0(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00420570 eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x004204B0 eax(ecx)
// @abi 0x00422BB0 void(ecx,s0)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x0043C620 void(ecx)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043BB60 void(ecx)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x004458C0 void(ecx,s0:b,s1)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x007B9720 eax(ecx,s0:b)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x00441920 void(ecx,s0:b,s1)
// @abi 0x004419A0 void(ecx,s0:b,s1)
// @abi 0x00441A50 eax(ecx,s0:b)
// @abi 0x00442820 void(ecx)
// @abi 0x00442AE0 void(ecx)
// @abi 0x00442ED0 void(ecx)
// @abi 0x0043DDD0 eax(ecx,s0:b)
// @abi 0x0043E470 void(ecx,s0:b)
// @abi 0x00441EC0 void(ecx,s0,s1)
// @abi 0x00443370 void(ecx,s0:b)

namespace {
const uint8_t kNumSlots = 16;

// AIControllerSlot_t::status
enum SlotStatus {
    STATUS_IDLE = 0,
    STATUS_ABORTED = 1,  // the slot is pending again
    STATUS_PENDING = 1,
    STATUS_RUNNING = 2,
    STATUS_FAILED = 3,
    STATUS_SUCCEEDED = 4,
};

const int32_t kBoundaryStand = 0;        // AIBoundarySlot_t::state
const int32_t kBoundaryCommandDone = 5;
const int32_t kCampCommandDone = 2;      // cAI_ControllerCamp::states
const int32_t kCombatFaceTarget = 10;    // AICombatSlot_t::state (?)

// Where a ped stands: the position in its clump's frame.
Vec3* PedPosition(const CAutoPed* ped)
{
    uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
    return &AT(Vec3, frame, 0x70);
}

// The same for an AI entity, null when it has no ped.
Vec3* EntityPosition(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? PedPosition(ped) : nullptr;
}

float DistanceSquared(const Vec3* a, const Vec3* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    return Vec3_LengthSquared_0060DA30(&difference);
}
}  // namespace

// ---- Objective ----

// Where the objective's goal is: its node, else the position of its target entity, else the
// first point of its path. Null when it has none of them.
// @fn 0x004AE850 eax(ecx)
extern "C" void* aAI_Objective_GetGoalPosition_004AE850(aAI_Objective* self)
{
    void* node = (void*)cAI_Goal_t_GetNode_0045EA10((cAI_Goal_t*)self->goal);
    if (node) {
        return node;
    }
    int32_t targetId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
    if (targetId) {
        return EntityPosition(g_AiEntities_006E5B74[targetId]);
    }
    void* path = (void*)cAI_Goal_t_GetPath_0045EA70((cAI_Goal_t*)self->goal);
    if (!path) {
        return nullptr;
    }
    void** firstLink = AT(void**, path, 0x8);
    return firstLink ? *firstLink : nullptr;
}

// ---- ControllerBoundary ----

// @fn 0x00416790 void(ecx)
extern "C" void cAI_ControllerBoundary_Reset_00416790(cAI_ControllerBoundary* self)
{
    aAI_Controller_ResetBase_0043C7F0(self);
    self->targetId = 0;
    self->centre = nullptr;
}

// @fn 0x00402440 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerBoundary_SetSlotFlag0C_00402440(cAI_ControllerBoundary* self, uint8_t slot, uint32_t targetVisible)
{
    self->boundarySlots[slot].targetVisible = targetVisible;
}

// Starts the slot's wait: 2 to 5 seconds the first time, 8 to 19 once it has waited before.
// @fn 0x004419E0 void(ecx,s0:b)
extern "C" void cAI_ControllerBoundary_StartWaitTimer_004419E0(cAI_ControllerBoundary* self, uint8_t slot)
{
    AIBoundarySlot_t* boundarySlot = &self->boundarySlots[slot];
    uint32_t seconds;
    if (boundarySlot->waited) {
        seconds = (uint32_t)Random_00401000() % 12 + 8;
    } else {
        seconds = ((uint32_t)Random_00401000() & 3) + 2;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    boundarySlot->waitTimer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70((int32_t)seconds);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Whether the slot's wait has just run out; if so the timer is cleared and the wait noted.
// @fn 0x007BC410 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerBoundary_ConsumeWaitTimer_007BC410(cAI_ControllerBoundary* self, uint8_t slot)
{
    AIBoundarySlot_t* boundarySlot = &self->boundarySlots[slot];
    uint32_t waitTimer = boundarySlot->waitTimer;
    if (!waitTimer) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(waitTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    cAI_ControllerBoundary_ClearWaitTimer_00441A50(self, slot);
    boundarySlot->waited = 1;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Makes the current slot's entity stand and watch the target.
// @fn 0x00441DD0 void(ecx)
extern "C" void cAI_ControllerBoundary_CommandStand_00441DD0(cAI_ControllerBoundary* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerBoundary_SetState_00441920(self, self->currentSlot, kBoundaryStand);
    cAI_ControllerBoundary_SetSlotValue10_004419A0(self, self->currentSlot, 0);

    CAutoPed* target = g_AiPeds_006E5A70[self->targetId];
    AITaskParams_t* command = CreateCommand_0046D670(0);
    SetupCommand_0043BB20(command, 0, 2, 2, (word_t)target, 0);

    uint8_t slot = self->currentSlot;
    int32_t entityId = self->ids[slot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, slot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    AIEntity_t_SetDebugState_004207B0(entity, 0x1D);
    AIEntity_t_SetAlertState_00421130(entity, 1);
}

// Sets the boundary: a target counts as inside within the radius, and as outside again only
// 2 m beyond it.
// @fn 0x00441E80 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_SetBoundaryRadius_00441E80(cAI_ControllerBoundary* self, float radius)
{
    self->innerRadiusSq = (float)((double)radius * radius);
    float outerRadius = (float)(radius + 2.0);
    self->outerRadiusSq = (float)((double)outerRadius * outerRadius);
}

// Lets the current slot's entity say something about the target at the boundary: always when it
// holds no gun, one time in three when it does. The slot argument is not used.
// @fn 0x007BC500 void(ecx,s0:b)
extern "C" void cAI_ControllerBoundary_SpeakOnBoundary_007BC500(cAI_ControllerBoundary* self, uint8_t /*slot*/)
{
    int32_t entityId = self->ids[self->currentSlot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return;
    }
    if (AIEntity_t_IsHoldingGun_00420570(entity)) {
        if ((uint32_t)Random_00401000() % 3 == 0) {
            aAI_Controller_Speak_007B91B0(self, entityId, 0x22, 0x17);
        }
    } else {
        aAI_Controller_Speak_007B91B0(self, entityId, 0x17, 0x17);
    }
}

// @fn 0x0042E8C0 void(ecx)
extern "C" void cAI_ControllerBoundary_Destructor_0042E8C0(cAI_ControllerBoundary* self)
{
    self->vtable = (void**)vt_cAI_ControllerBoundary_0063D3A4;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x00441FD0 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_OnCommandFailed_00441FD0(cAI_ControllerBoundary* self, word_t slot)
{
    cAI_ControllerBoundary_SetState_00441920(self, (uint8_t)slot, kBoundaryCommandDone);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_FAILED);
}

// @fn 0x00441FF0 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_OnCommandSucceeded_00441FF0(cAI_ControllerBoundary* self, word_t slot)
{
    cAI_ControllerBoundary_SetState_00441920(self, (uint8_t)slot, kBoundaryCommandDone);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_SUCCEEDED);
}

// @fn 0x00442010 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_OnCommandAborted_00442010(cAI_ControllerBoundary* self, word_t slot)
{
    cAI_ControllerBoundary_SetState_00441920(self, (uint8_t)slot, kBoundaryCommandDone);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_ABORTED);
}

// @fn 0x00442030 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_SetBoundaryRadiusThunk_00442030(cAI_ControllerBoundary* self, float radius)
{
    cAI_ControllerBoundary_SetBoundaryRadius_00441E80(self, radius);
}

// Gives the current slot its first command when it is still waiting for one.
// @fn 0x0044B700 eax(ecx)
extern "C" int32_t cAI_ControllerBoundary_StartIfPending_0044B700(cAI_ControllerBoundary* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != STATUS_PENDING) {
        return 0;
    }
    cAI_ControllerBoundary_CommandStand_00441DD0(self);
    return 1;
}

// The target's ped if the slot's entity is close enough to it, else null.
// @fn 0x00442070 eax(ecx,s0:b)
extern "C" CAutoPed* cAI_ControllerBoundary_GetTargetIfInRange_00442070(cAI_ControllerBoundary* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (!entityId) {
        return nullptr;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return nullptr;
    }
    const Vec3* position = EntityPosition(entity);
    if (!position || !self->targetId) {
        return nullptr;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    if (!target) {
        return nullptr;
    }
    const Vec3* targetPosition = AIEntity_t_GetPosition_0041D3F0(target);
    if (!targetPosition) {
        return nullptr;
    }
    if (Vec3DistanceSquared_00415C60(position, targetPosition) < g_BoundaryTargetRangeSq_00687F08) {
        return g_AiPeds_006E5A70[self->targetId];
    }
    return nullptr;
}

// @fn 0x00442210 eax(ecx)
extern "C" int32_t cAI_ControllerBoundary_IsTargetOutsideBoundary_00442210(cAI_ControllerBoundary* self)
{
    const Vec3* position = EntityPosition(g_AiEntities_006E5B74[self->targetId]);
    return DistanceSquared(position, (const Vec3*)self->centre) > self->outerRadiusSq ? 1 : 0;
}

// @fn 0x004422A0 eax(ecx)
extern "C" int32_t cAI_ControllerBoundary_IsTargetInsideBoundary_004422A0(cAI_ControllerBoundary* self)
{
    const Vec3* position = EntityPosition(g_AiEntities_006E5B74[self->targetId]);
    return DistanceSquared(position, (const Vec3*)self->centre) < self->innerRadiusSq ? 1 : 0;
}

// Whether the current slot's entity has strayed too far from the centre.
// @fn 0x00442330 eax(ecx)
extern "C" int32_t cAI_ControllerBoundary_IsSelfFarFromCentre_00442330(cAI_ControllerBoundary* self)
{
    const Vec3* position = EntityPosition(g_AiEntities_006E5B74[self->ids[self->currentSlot]]);
    return DistanceSquared(position, (const Vec3*)self->centre) > g_BoundaryFarFromCentreSq_00687F00 ? 1 : 0;
}

// Whether the current slot's entity is back at the centre. The slot argument is not used.
// @fn 0x004423C0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerBoundary_IsSelfNearCentre_004423C0(cAI_ControllerBoundary* self, uint8_t /*slot*/)
{
    const Vec3* position = EntityPosition(g_AiEntities_006E5B74[self->ids[self->currentSlot]]);
    return DistanceSquared(position, (const Vec3*)self->centre) <= g_BoundaryNearCentreSq_00687F04 ? 1 : 0;
}

// @fn 0x00442450 eax(ecx,s0:b)
extern "C" void* cAI_ControllerBoundary_ScalarDeletingDestructor_00442450(cAI_ControllerBoundary* self, uint8_t flags)
{
    cAI_ControllerBoundary_Destructor_0042E8C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates every entity of the controller, then calls the controller's virtual at +24.
// @fn 0x00442860 void(ecx)
extern "C" void cAI_ControllerBoundary_Update_00442860(cAI_ControllerBoundary* self)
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
        cAI_ControllerBoundary_UpdateEntity_00442820(self);
        aAI_Controller_ReportEntityEvents_004CC990(self, self->targetId);
        numUpdated++;
        if (numUpdated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---- Shared by all controllers ----

// @fn 0x00448C80 void(ecx)
extern "C" void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self)
{
    aAI_Controller_Shutdown_0043C620(self);
    self->initialised = 0;
}

// ---- ControllerCamp ----

// Takes the node, duration, speed and radius from the task's parameters, then deletes them.
// @fn 0x004428F0 void(ecx,s0,s1)
extern "C" void cAI_ControllerCamp_ReadParams_004428F0(cAI_ControllerCamp* self, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    self->position = (float*)AITaskParams_t_GetNode_00427330(params);
    AT(int32_t, self, 0x528) = AITaskParams_t_GetDuration_00427D30(params);       // duration
    AT(int32_t, self, 0x52C) = AITaskParams_t_GetMoveSpeedKind_004277C0(params);  // moveSpeedKind
    float radius = AITaskParams_t_GetRadius_00427E50(params);
    self->radiusSq = (float)((double)radius * radius);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// @fn 0x00442990 void(ecx)
extern "C" void cAI_ControllerCamp_Reset_00442990(cAI_ControllerCamp* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->radiusSq = 0.0f;
    self->targetId = 0;
    self->position = nullptr;
    AT(int32_t, self, 0x528) = 0;  // duration
    AT(int32_t, self, 0x52C) = 0;  // moveSpeedKind
}

// @fn 0x00429AA2 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerCamp_GetState_00429AA2(cAI_ControllerCamp* self, uint8_t slot)
{
    return self->states[slot];
}

// @fn 0x007BC590 void(ecx)
extern "C" void cAI_ControllerCamp_Destructor_007BC590(cAI_ControllerCamp* self)
{
    self->vtable = (void**)vt_cAI_ControllerCamp_0063D3E4;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x00442C40 void(ecx,s0)
extern "C" void cAI_ControllerCamp_OnCommandFailed_00442C40(cAI_ControllerCamp* self, word_t slot)
{
    aAI_Controller_SetState_004458C0(self, (uint8_t)slot, kCampCommandDone);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_FAILED);
}

// @fn 0x00442C60 void(ecx,s0)
extern "C" void cAI_ControllerCamp_OnCommandSucceeded_00442C60(cAI_ControllerCamp* self, word_t slot)
{
    aAI_Controller_SetState_004458C0(self, (uint8_t)slot, kCampCommandDone);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_SUCCEEDED);
}

// @fn 0x00442C80 void(ecx,s0)
extern "C" void cAI_ControllerCamp_OnCommandAborted_00442C80(cAI_ControllerCamp* self, word_t slot)
{
    aAI_Controller_SetState_004458C0(self, (uint8_t)slot, kCampCommandDone);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_ABORTED);
}

// Gives the current slot its first command when it is still waiting for one.
// @fn 0x004CB4C0 eax(ecx)
extern "C" int32_t cAI_ControllerCamp_StartIfPending_004CB4C0(cAI_ControllerCamp* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != STATUS_PENDING) {
        return 0;
    }
    cAI_ControllerCamp_CommandCamp_00442AE0(self);
    return 1;
}

// @fn 0x00442E00 eax(ecx,s0:b)
extern "C" void* cAI_ControllerCamp_ScalarDeletingDestructor_00442E00(cAI_ControllerCamp* self, uint8_t flags)
{
    cAI_ControllerCamp_Destructor_007BC590(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates every entity of the controller, then calls the controller's virtual at +24.
// @fn 0x00442F10 void(ecx)
extern "C" void cAI_ControllerCamp_Update_00442F10(cAI_ControllerCamp* self)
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
        cAI_ControllerCamp_UpdateEntity_00442ED0(self);
        aAI_Controller_ReportEntityEvents_004CC990(self, self->targetId);
        numUpdated++;
        if (numUpdated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---- ControllerCombatBlind ----

// Takes the target and duration from the task's parameters, which it deletes, and notes where
// the target is now and whether it holds a gun.
// @fn 0x00442F80 void(ecx,s0,s1)
extern "C" void cAI_ControllerCombatBlind_ReadParams_00442F80(cAI_ControllerCombatBlind* self, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    self->targetId = AITaskParams_t_GetSubjectId_00427B20(params);
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    self->targetNode = AIEntity_t_GetCurrentNode_004204B0(target);

    // The original does not check for a target without a ped either.
    const Vec4* position = (const Vec4*)EntityPosition(target);
    self->lastTargetPosition.x = position->x;
    self->lastTargetPosition.y = position->y;
    self->lastTargetPosition.z = position->z;
    AT(float, self, 0xBD8) = position->w;

    self->openingWait = AITaskParams_t_GetDuration_00427D30(params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);

    int32_t holdingGun = AIEntity_t_IsHoldingGun_00420570(target);
    AT(int32_t, self, 0xBE4) = holdingGun;
    AT(int32_t, self, 0xBE8) = holdingGun;
}

// Notes the failure of an attack (state 4), or of state 1 when the entity holds no gun.
// @fn 0x00443030 void(ecx,s0)
extern "C" void cAI_ControllerCombatBlind_OnCommandFailed_00443030(cAI_ControllerCombatBlind* self, word_t slot)
{
    int32_t state = (int32_t)aAI_ControllerCombat_GetCombatState_0043DDD0(self, (uint8_t)slot);
    if (state == 4 || (!aAI_Controller_CallEntityQuery3C_007B9720(self, (uint8_t)slot) && state == 1)) {
        self->blindSlots[(uint8_t)slot].failed = 1;
    }
    aAI_ControllerCombat_EndCombatCommand_00441EC0(self, slot, STATUS_FAILED);
}

// @fn 0x00443090 void(ecx,s0)
extern "C" void cAI_ControllerCombatBlind_OnCommandSucceeded_00443090(cAI_ControllerCombatBlind* self, word_t slot)
{
    int32_t state = (int32_t)aAI_ControllerCombat_GetCombatState_0043DDD0(self, (uint8_t)slot);
    if (state == 4 || state == 1) {
        self->blindSlots[(uint8_t)slot].failed = 0;
    }
    aAI_ControllerCombat_EndCombatCommand_00441EC0(self, slot, STATUS_SUCCEEDED);
}

// While the current slot attacks (state 4), lets 0043E470 grunt and make the AI sound when an
// attack begins. Always returns 0.
// @fn 0x007BC5E0 eax(ecx)
extern "C" int32_t cAI_ControllerCombatBlind_UpdateAttackState4_007BC5E0(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == 4) {
        aAI_ControllerCombat_UpdateAttackHit_0043E470(self, self->currentSlot);
    }
    return 0;
}

// Keeps the current slot's entity turned to the target while it is in combat state 10.
// @fn 0x00443210 void(ecx)
extern "C" void cAI_ControllerCombatBlind_UpdateFaceTarget_00443210(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) != kCombatFaceTarget) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    if (entity) {
        AIEntity_t_FaceEntity_00422BB0(entity, self->targetId);
    }
}

// Whether the task the controller waits for is still running; notes it once when it finishes.
// @fn 0x007BC640 eax(ecx)
extern "C" int32_t cAI_ControllerCombatBlind_IsWaitingForTask_007BC640(cAI_ControllerCombatBlind* self)
{
    int32_t& waiting = AT(int32_t, self, 0xBF4);
    int32_t& waitDone = AT(int32_t, self, 0xBFC);
    if (waiting && !waitDone) {
        if (!cAI_UniqueIdManager_t_IsFinished_0043AF00(&g_AiUniqueIdManager_006E7250, self->waitTaskId)) {
            return 1;
        }
        cAI_UniqueIdManager_t_RemoveFinishedId_00435350(&g_AiUniqueIdManager_006E7250, self->waitTaskId);
        self->waitTaskId = 0;
        waiting = 0;
        waitDone = 1;
    }
    return 0;
}

// Sets the slot's timer to one second from now.
// @fn 0x007BC6D0 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_StartSlotTimer08_007BC6D0(cAI_ControllerCombatBlind* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->blindSlots[slot].timer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(1);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True when the slot's timer is not set or has run out, in which case it is cleared.
// @fn 0x007BC740 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerCombatBlind_ConsumeSlotTimer08_007BC740(cAI_ControllerCombatBlind* self, uint8_t slot)
{
    uint32_t slotTimer = self->blindSlots[slot].timer;
    if (!slotTimer) {
        return 1;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(slotTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    cAI_ControllerCombatBlind_ClearSlotTimer08_00443370(self, slot);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}
