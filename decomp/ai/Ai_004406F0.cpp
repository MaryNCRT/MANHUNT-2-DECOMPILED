// The shared bases of the AI's squad logic: aAI_EntityIDArray (slots holding entity ids),
// aAI_Coordinator (shares members out over controllers) and aAI_Objective (a subpack's goal,
// which creates the coordinators), plus the speech requests they send to entities.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_ObjectiveIdle.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_aAI_Coordinator_0063D304[];
extern uint8_t vt_aAI_Objective_0063D344[];

extern CAutoPed* g_AiPeds_006E5A70[65];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern cAI_UniqueIdManager_t g_AiUniqueIdManager_006E7250;
extern int32_t g_RepeatedPositionTime_006E7AA4;  // one for all coordinators
}

// @abi 0x00580ED0 eax(s0)
extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x0060D830 void(s0,s1,s2)
extern "C" void Vec3_Sub_0060D830(Vec4* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA30 st0(s0)
extern "C" float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
extern "C" int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t preset);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);

// @abi 0x0046D670 eax(s0)
extern "C" AITaskParams_t* CreateCommand_0046D670(int32_t type);
// @abi 0x00427840 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427C80 void(ecx,s0)
extern "C" void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);

// @abi 0x004902B0 eax()
extern "C" AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x00425F20 void(ecx,s0,s1)
extern "C" void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId, int32_t priority);
// @abi 0x00426020 void(ecx,s0)
extern "C" void AISpeechRequest_t_SetParams_00426020(AISpeechRequest_t* self, AITaskParams_t* params);
// @abi 0x004260C0 void(ecx,s0)
extern "C" void AISpeechRequest_t_AddListener_004260C0(AISpeechRequest_t* self, int32_t listenerId);
// The next two are setters of field 7C and 80, code the original shares with CEScriptManager.
// @abi 0x005DF380 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
// @abi 0x005DF390 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnStartStunned_005DF390(AISpeechRequest_t* self, int32_t uniqueId);
// @abi 0x004351A0 eax(ecx)
extern "C" int32_t cAI_UniqueIdManager_t_NewId_004351A0(cAI_UniqueIdManager_t* self);
// @abi 0x007ADFA0 void(ecx,s0,s1)
extern "C" void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);

// @abi 0x0051D2F0 eax(ecx)
extern "C" int32_t Sub_0051D2F0(CAutoPed* self);

// @abi 0x00440D60 void(ecx)
extern "C" void aAI_EntityIDArray_Reset_00440D60(aAI_EntityIDArray* self);
// @abi 0x00440D70 void(ecx,s0:b,s1)
extern "C" void aAI_EntityIDArray_SetId_00440D70(aAI_EntityIDArray* self, uint8_t slot, int32_t entityId);
// @abi 0x00440D90 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t slot);

// @abi 0x0041BE56 eax(ecx)
extern "C" int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
// @abi 0x0043FCE0 void(ecx)
extern "C" void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self);
// @abi 0x0043FDD0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ResetSlotAndUnassign_0043FDD0(aAI_Coordinator* self, uint8_t slot);
// @abi 0x0043FE30 eax(ecx,s0:b)
extern "C" int32_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
// @abi 0x0043FF90 void(ecx,s0:b)
extern "C" void aAI_Coordinator_UpdateSlotTaskWait_0043FF90(aAI_Coordinator* self, uint8_t slot);
// @abi 0x004403D0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ClearControllerEntry_004403D0(aAI_Coordinator* self, uint8_t entry);
// @abi 0x004403F0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_DeleteControllerAt_004403F0(aAI_Coordinator* self, uint8_t entry);
// @abi 0x004405C0 al(ecx)
extern "C" uint8_t aAI_Coordinator_FindFreeControllerEntry_004405C0(aAI_Coordinator* self);

// @abi 0x00441090 eax(ecx,s0:b)
extern "C" int32_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t slot);

// Allocate and construct a coordinator, null when out of memory. The original also passes the
// AI memory module in ecx, which they ignore.
// @abi 0x0041C200 eax()
extern "C" aAI_Coordinator* cAI_CoordinateIdle_Create_0041C200();
// @abi 0x0041C240 eax()
extern "C" aAI_Coordinator* cAI_CoordinateKillEnemy_Create_0041C240();
// @abi 0x0041C260 eax()
extern "C" aAI_Coordinator* cAI_CoordinateSearch_Create_0041C260();
// @abi 0x0041C220 eax()
extern "C" aAI_Coordinator* cAI_CoordinateInvestigate_Create_0041C220();
// @abi 0x0041C1E0 eax()
extern "C" aAI_Coordinator* cAI_CoordinateGuard_Create_0041C1E0();
// @abi 0x0041C180 eax()
extern "C" aAI_Coordinator* cAI_CoordinateBoundary_Create_0041C180();
// @abi 0x0041C1A0 eax()
extern "C" aAI_Coordinator* cAI_CoordinateGenericAction_Create_0041C1A0();
// @abi 0x0041C1C0 eax()
extern "C" aAI_Coordinator* cAI_CoordinateGenericCombat_Create_0041C1C0();

extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
extern "C" uint8_t aAI_EntityIDArray_FindFreeSlot_00440E00(aAI_EntityIDArray* self);
extern "C" void aAI_EntityIDArray_ClearAllIds_00440E30(aAI_EntityIDArray* self);
extern "C" aAI_EntityIDArray* aAI_EntityIDArray_Constructor_00402D80(aAI_EntityIDArray* self);
extern "C" void aAI_Objective_ResetBase_007BC100(aAI_Objective* self);

enum { kNumSlots = 16 };

// Slot states of coordinators and objectives.
enum { kSlotAssigned = 0, kSlotFree = 1, kSlotWaiting = 2 };

enum { kTaskAnim = 0xE, kAnimPurposeNone = 0x22, kAnimNoWait = 1 };

// Where the entity stands (in its clump's frame), null if it has no ped.
// @fn 0x004406F0 eax(s0)
extern "C" Vec3* GetEntityPositionById_004406F0(int32_t entityId)
{
    CAutoPed* ped = g_AiPeds_006E5A70[g_AiEntities_006E5B74[entityId]->id];
    if (!ped) {
        return nullptr;
    }
    uint8_t* frame = *(uint8_t**)ped->clump;
    return (Vec3*)(frame + 0x70);
}

// ---------------------------------------------------------------- aAI_Coordinator

// Makes a member play one or two animations (by purpose) without waiting for them.
// @fn 0x007BBE20 void(ecx,s0,s1,s2)
extern "C" void aAI_Coordinator_Speak_007BBE20(aAI_Coordinator* self, int32_t entityId, int32_t animPurpose,
                                               int32_t secondAnimPurpose)
{
    (void)self;
    AITaskParams_t* params = CreateCommand_0046D670(kTaskAnim);
    AITaskParams_t_SetAnimPurpose_00427840(params, animPurpose);
    if (secondAnimPurpose != kAnimPurposeNone) {
        AITaskParams_t_SetAnimPurpose_00427840(params, secondAnimPurpose);
    }
    AITaskParams_t_SetAnimWaitMode_004278B0(params, kAnimNoWait);
    AITaskParams_t_SetDuration_00427C80(params, 0);

    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, 6);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
}

// Queues a speech request on an entity, if the coordinator has members.
// The listener is the pack's word at +10, which cAI_Pack::Init sets to 1 (?).
// @fn 0x0040F040 void(ecx,s0,s1,s2)
extern "C" void aAI_Coordinator_SendMessageTo_0040F040(aAI_Coordinator* self, int32_t entityId, int32_t priority,
                                                       int32_t speechType)
{
    if (self->count == 0 || entityId == 0) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, priority);
    AISpeechRequest_t_AddListener_004260C0(request, self->pack->active);
    CEScriptManager_SetOnHunterIdle_005DF380(request, speechType);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
}

// Gives the entity's ped its full stamina back.
// @fn 0x00440800 void(s0)
extern "C" void RestoreEntityStamina_00440800(int32_t entityId)
{
    if (entityId == 0) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return;
    }
    PedCondition_t* condition = (PedCondition_t*)ped->aiTimers;
    condition->stamina = condition->maxRunTime;
}

// May the members stop fighting? Only when the subpack's value is 0 or 2, neither argument
// forbids it and no member's ped has bit 7 of its flags set.
// @fn 0x007BBF60 eax(ecx,s0,s1)
extern "C" int32_t aAI_Coordinator_CanLeaveCombat_007BBF60(aAI_Coordinator* self, int32_t a1, int32_t a2)
{
    int32_t subpackValue = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    if (subpackValue != 0 && subpackValue != 2) {
        return 0;
    }
    if (a2 != 0 || a1 == 3 || self->count == 0) {
        return 0;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kNumSlots && seen != self->count; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        seen++;
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (ped && Sub_0051D2F0(ped)) {
            return 0;
        }
    }
    return 1;
}

// @fn 0x004408B0 eax(ecx)
extern "C" aAI_Coordinator* aAI_Coordinator_Constructor_004408B0(aAI_Coordinator* self)
{
    aAI_EntityIDArray_Constructor_00402D80(self);
    self->vtable = (void**)vt_aAI_Coordinator_0063D304;
    for (int32_t i = 0; i < kNumSlots; i++) {
        AICoordinatorSlot_t* slot = &self->slots[i];
        AT(int32_t, slot, 0x0C) = 0;
        AT(int32_t, slot, 0x10) = 0;
        slot->signal = 0;
    }
    self->commsPending = 0;
    self->value220 = 0;
    self->restrictToAreas = 0;
    // Both positions are four floats.
    AT(Vec4, self, 0x2AC) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, self, 0x2BC) = {0.0f, 0.0f, 0.0f, 0.0f};
    self->samePositionRepeated = 0;
    self->initialised = 0;
    aAI_Coordinator_ResetBase_0043FCE0(self);
    return self;
}

// Puts an entity in the first free slot.
// @fn 0x00440950 void(ecx,s0)
extern "C" void aAI_Coordinator_AddEntity_00440950(aAI_Coordinator* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindFreeSlot_00440E00(self);
    CallThis<void>(VFUNC(self, 0x10), self, slot);
    aAI_Coordinator_ResetSlotAndUnassign_0043FDD0(self, slot);
    aAI_EntityIDArray_SetId_00440D70(self, slot, entityId);
    void* onAdded = VFUNC(self, 0x08);
    self->count++;
    CallThis<void>(onAdded, self, slot);
}

// Takes an entity out of its slot, first taking it off its controller if it is assigned to one.
// @fn 0x004409A0 void(ecx,s0)
extern "C" void aAI_Coordinator_RemoveEntity_004409A0(aAI_Coordinator* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotAssigned) {
        CallThis<void>(VFUNC(self, 0x18), self, slot);
    }
    CallThis<void>(VFUNC(self, 0x0C), self, slot);
    CallThis<void>(VFUNC(self, 0x10), self, slot);
    aAI_Coordinator_ResetSlotAndUnassign_0043FDD0(self, slot);
    self->count--;
}

// The first member whose slot is in state 2, 0 if there is none.
// @fn 0x004409F0 eax(ecx)
extern "C" int32_t aAI_Coordinator_FindEntityInState2_004409F0(aAI_Coordinator* self)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kNumSlots && seen != self->count; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        seen++;
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotWaiting) {
            return entityId;
        }
    }
    return 0;
}

// Updates every member that waits for a task to end.
// @fn 0x00440A90 void(ecx)
extern "C" void aAI_Coordinator_UpdateTaskWaits_00440A90(aAI_Coordinator* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        if (self->slots[slot].waitTaskId != 0) {
            aAI_Coordinator_UpdateSlotTaskWait_0043FF90(self, slot);
        }
        seen++;
        if (seen == self->count) {
            break;
        }
    }
}

// @fn 0x00440B00 void(ecx)
extern "C" void aAI_Coordinator_ResetAllSlots_00440B00(aAI_Coordinator* self)
{
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        CallThis<void>(VFUNC(self, 0x10), self, slot);
        aAI_Coordinator_ResetSlotAndUnassign_0043FDD0(self, slot);
    }
}

// Empties the list of controllers without deleting them.
// @fn 0x007BC000 void(ecx)
extern "C" void aAI_Coordinator_ClearControllerList_007BC000(aAI_Coordinator* self)
{
    for (uint8_t entry = 0; entry < kNumSlots; entry++) {
        aAI_Coordinator_ClearControllerEntry_004403D0(self, entry);
    }
    self->numControllers = 0;
}

// Adds a controller. A full list is not noticed: the entry then lands on numControllers.
// @fn 0x007BC040 void(ecx,s0,s1)
extern "C" void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type)
{
    uint8_t entry = aAI_Coordinator_FindFreeControllerEntry_004405C0(self);
    self->controllers[entry].controller = controller;
    self->controllers[entry].type = type;
    self->numControllers++;
}

// @fn 0x0045BC20 void(ecx)
extern "C" void aAI_Coordinator_DeleteAllControllers_0045BC20(aAI_Coordinator* self)
{
    for (uint8_t entry = 0; entry < kNumSlots; entry++) {
        if (self->controllers[entry].controller) {
            aAI_Coordinator_DeleteControllerAt_004403F0(self, entry);
        }
    }
}

// Sets samePositionRepeated when the two positions are less than 10 apart and the time set by
// the previous call has not passed yet, then restarts that time (45 seconds).
// @fn 0x00440CA0 void(ecx)
extern "C" void aAI_Coordinator_UpdateRepeatedPosition_00440CA0(aAI_Coordinator* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, &self->positionA, &self->positionB);
    if (Vec3_LengthSquared_0060DA30(&difference) < 100.0f && g_RepeatedPositionTime_006E7AA4 != 0 &&
        !cGEN_Timer_t_HasPassed_00569AB0(g_RepeatedPositionTime_006E7AA4)) {
        self->samePositionRepeated = 1;
    }
    g_RepeatedPositionTime_006E7AA4 = cGEN_Timer_t_GetTimeFromNow_00569B70(45);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---------------------------------------------------------------- aAI_EntityIDArray

// The slot that holds the entity id, or the capacity when it is not in the array.
// @fn 0x00440DB0 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId)
{
    uint8_t capacity = self->capacity;
    if (self->count == 0) {
        return capacity;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < capacity; slot++) {
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        if (id == entityId) {
            return slot;
        }
        seen++;
        if (seen == self->count) {
            break;
        }
    }
    return capacity;
}

// The first empty slot, or the capacity when all are taken.
// @fn 0x00440E00 al(ecx)
extern "C" uint8_t aAI_EntityIDArray_FindFreeSlot_00440E00(aAI_EntityIDArray* self)
{
    uint8_t capacity = self->capacity;
    for (uint8_t slot = 0; slot < capacity; slot++) {
        if (self->ids[slot] == 0) {
            return slot;
        }
    }
    return capacity;
}

// @fn 0x00440E30 void(ecx)
extern "C" void aAI_EntityIDArray_ClearAllIds_00440E30(aAI_EntityIDArray* self)
{
    for (uint8_t slot = 0; slot < self->capacity; slot++) {
        self->ids[slot] = 0;
    }
}

// @fn 0x00402D80 eax(ecx)
extern "C" aAI_EntityIDArray* aAI_EntityIDArray_Constructor_00402D80(aAI_EntityIDArray* self)
{
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
    self->allocated = 0;
    aAI_EntityIDArray_Reset_00440D60(self);
    return self;
}

// @fn 0x007BC080 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_Allocate_007BC080(aAI_EntityIDArray* self, uint8_t capacity)
{
    self->ids = (int32_t*)Mem_Alloc_00580ED0(capacity * (uint32_t)sizeof(int32_t));
    self->capacity = capacity;
    self->allocated = 1;
    aAI_EntityIDArray_ClearAllIds_00440E30(self);
}

// ---------------------------------------------------------------- aAI_Objective

// Puts an entity in the first free slot and passes two of the goal's settings on to it.
// @fn 0x00440EB0 void(ecx,s0)
extern "C" void aAI_Objective_AddEntity_00440EB0(aAI_Objective* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindFreeSlot_00440E00(self);
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
    CallThis<void>(VFUNC(self, 0x08), self, slot);
    aAI_EntityIDArray_SetId_00440D70(self, slot, entityId);
    self->count++;
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (AT(int32_t, self->goal, 0x80) != 0) {
        AT(int32_t, entity, 0x204) = 1;
    }
    if (AT(int32_t, self->goal, 0x84) != 0) {
        AT(int32_t, entity, 0x20C) = 1;
    }
    CallThis<void>(VFUNC(self, 0x0C), self, slot);
}

// The first member, 0 if there is none.
// @fn 0x00440F30 eax(ecx)
extern "C" int32_t aAI_Objective_GetFirstEntityId_00440F30(aAI_Objective* self)
{
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] != 0) {
            return self->ids[slot];
        }
    }
    return 0;
}

// Writes the ids in use to out, without gaps, and returns how many there are.
// @fn 0x00440F80 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_CopyIds_00440F80(aAI_EntityIDArray* self, int32_t* out)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t copied = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        out[copied++] = id;
        if (copied == self->count) {
            break;
        }
    }
    return self->count;
}

// Sets the base fields to their defaults, unless the objective is running.
// @fn 0x007BC100 void(ecx)
extern "C" void aAI_Objective_ResetBase_007BC100(aAI_Objective* self)
{
    if (self->initialised) {
        return;
    }
    aAI_EntityIDArray_Reset_00440D60(self);
    self->pack = nullptr;
    self->goal = nullptr;
    self->dirty = 0;
    self->priority = 9;
    self->minMembers = 0;
    self->maxMembers = 0;
    self->finished = 0;
}

// @fn 0x00441030 void(ecx)
extern "C" void aAI_Objective_ResetAllSlots_00441030(aAI_Objective* self)
{
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        aAI_EntityIDArray_ClearId_00440D90(self, slot);
        CallThis<void>(VFUNC(self, 0x08), self, slot);
    }
}

// @fn 0x004362B7 void(ecx,s0:b)
extern "C" void cAI_ObjectiveIdle_ResetSlot_004362B7(cAI_ObjectiveIdle* self, uint8_t slot)
{
    self->memberPending[slot] = kSlotFree;
}

// Starts a new coordinator (virtual 4) for the objective's pack. Like the original it does not
// check whether the allocation failed.
static aAI_Coordinator* InitCoordinator(aAI_Objective* self, aAI_Coordinator* coordinator)
{
    CallThis<void>(VFUNC(coordinator, 0x04), coordinator, self->pack);
    return coordinator;
}

// @fn 0x004410C0 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateIdle_004410C0(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateIdle_Create_0041C200());
}

// @fn 0x004410F0 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateKillEnemy_004410F0(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateKillEnemy_Create_0041C240());
}

// @fn 0x00441120 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateSearch_00441120(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateSearch_Create_0041C260());
}

// @fn 0x00441150 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateInvestigate_00441150(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateInvestigate_Create_0041C220());
}

// @fn 0x00441180 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateGuard_00441180(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateGuard_Create_0041C1E0());
}

// @fn 0x004411B0 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateBoundary_004411B0(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateBoundary_Create_0041C180());
}

// @fn 0x004411E0 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateGenericAction_Create_0041C1A0());
}

// @fn 0x00441210 eax(ecx)
extern "C" aAI_Coordinator* aAI_Objective_CreateCoordinateGenericCombat_00441210(aAI_Objective* self)
{
    return InitCoordinator(self, cAI_CoordinateGenericCombat_Create_0041C1C0());
}

// Makes an entity carry out a task: priority 0 when urgent, else 6. Returns the id by which
// the end of the task can be recognised.
// @fn 0x007BC170 eax(s0,s1,s2)
extern "C" int32_t SendTrackedMessage_007BC170(int32_t entityId, AITaskParams_t* params, int32_t urgent)
{
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, urgent ? 0 : 6);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    int32_t uniqueId = cAI_UniqueIdManager_t_NewId_004351A0(&g_AiUniqueIdManager_006E7250);
    CEScriptManager_SetOnStartStunned_005DF390(request, uniqueId);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
    return uniqueId;
}

// Same with speech type 0x13, priority 2 and no task parameters.
// @fn 0x007BC240 eax(s0)
extern "C" int32_t SendTrackedMessage13_007BC240(int32_t entityId)
{
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, 2);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0x13);
    int32_t uniqueId = cAI_UniqueIdManager_t_NewId_004351A0(&g_AiUniqueIdManager_006E7250);
    CEScriptManager_SetOnStartStunned_005DF390(request, uniqueId);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
    return uniqueId;
}

// The objective's version of aAI_Coordinator_SendMessageTo.
// @fn 0x007BC2F0 void(ecx,s0,s1,s2)
extern "C" void aAI_Objective_SendMessageTo_007BC2F0(aAI_Objective* self, int32_t entityId, int32_t priority,
                                                     int32_t speechType)
{
    if (self->count == 0 || entityId == 0) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, priority);
    AISpeechRequest_t_AddListener_004260C0(request, self->pack->active);
    CEScriptManager_SetOnHunterIdle_005DF380(request, speechType);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[entityId], request, 0);
}

// @fn 0x007BC3C0 eax(ecx)
extern "C" aAI_Objective* aAI_Objective_Constructor_007BC3C0(aAI_Objective* self)
{
    aAI_EntityIDArray_Constructor_00402D80(self);
    self->vtable = (void**)vt_aAI_Objective_0063D344;
    self->dirty = 0;
    self->finished = 0;
    self->initialised = 0;
    aAI_Objective_ResetBase_007BC100(self);
    return self;
}

// Takes an entity out of its slot, first taking it off its controller if it was given to one,
// and clears the goal settings AddEntity gave it.
// @fn 0x004413A0 void(ecx,s0)
extern "C" void aAI_Objective_RemoveEntity_004413A0(aAI_Objective* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (aAI_Objective_GetSlotState_00441090(self, slot) == kSlotAssigned) {
        CallThis<void>(VFUNC(self, 0x14), self, slot);
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    AT(int32_t, entity, 0x204) = 0;
    AT(int32_t, entity, 0x20C) = 0;
    CallThis<void>(VFUNC(self, 0x10), self, slot);
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
    CallThis<void>(VFUNC(self, 0x08), self, slot);
    self->count--;
}

// Takes every member that is not free off its controller.
// @fn 0x00441410 void(ecx)
extern "C" void aAI_Objective_ReleaseBusySlots_00441410(aAI_Objective* self)
{
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        if (aAI_Objective_GetSlotState_00441090(self, slot) != kSlotFree) {
            CallThis<void>(VFUNC(self, 0x14), self, slot);
        }
    }
}
