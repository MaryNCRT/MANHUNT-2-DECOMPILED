// The shared part of the combat controllers (aAI_ControllerCombat: timers, gloating, waiting for
// a target to come back) and of the coordinators that hand a pack's members out to controllers
// (aAI_Coordinator: controller list, member slots, waiting for a member's task to end).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AICombatSlot_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIControllerEntry_t.h"
#include "mh2/classes/AICoordinatorSlot_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_aAI_ControllerCombat_0063D234[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiUniqueIdManager_006E7250[];

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTime_00569AA0();
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(void* self, int32_t id);
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CAutoPed* source, int32_t a3, int32_t a4);

void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t state);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_MarkPlayerHit_0044B970(AIEntity_t* self);
int32_t IsWithinThreeFrames_00401A2C(AIEntity_t* self);

void* CPedActController_GetGunCoverCombatAct_00474A70(void* self);
word_t Sub_004813D0();
uint8_t CHunter_GetNavTacticsByte32E_00521350(CAutoPed* self);
void CHunter_ClearNavTacticsByte32E_00521370(CAutoPed* self);

void aAI_EntityIDArray_Reset_00440D60(aAI_EntityIDArray* self);
void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t slot);
int32_t aAI_EntityIDArray_HasEntities_0043B4D0(aAI_EntityIDArray* self);

void* aAI_Controller_Constructor_0043DD10(aAI_Controller* self);
void aAI_Controller_Shutdown_0043C620(aAI_Controller* self);
int32_t aAI_Controller_IsTargetDead_0043BA90(aAI_Controller* self);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_RemoveEntity_0043D2D0(aAI_Controller* self, int32_t entityId);
void aAI_Controller_RestartIfIdle_007B9A10(aAI_Controller* self, int32_t entityId);
void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);

void aAI_ControllerCombat_ResetCombat_00486060(aAI_ControllerCombat* self);
word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_SetCombatState_0043DDB0(aAI_ControllerCombat* self, uint8_t slot, word_t state);
void aAI_ControllerCombat_StartGloatTimer_007BA220(aAI_ControllerCombat* self, uint8_t slot);
int32_t aAI_ControllerCombat_ConsumeGloatTimer_007BA2C0(aAI_ControllerCombat* self, uint8_t slot);
int32_t aAI_ControllerCombat_TakeSlotFlag28_0042E340(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_SetSlotFlag28_0043E0D0(aAI_ControllerCombat* self, uint8_t slot, word_t value);
CAutoPed* aAI_ControllerCombat_GetTargetEntity_00425D4C(aAI_ControllerCombat* self);
void aAI_ControllerCombat_StartTravelTimer_0043F020(aAI_ControllerCombat* self, uint8_t slot);

word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
aAI_Controller* aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_ClearSlotTaskWait_0043FF70(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_DeleteControllerAt_004403F0(aAI_Coordinator* self, uint8_t entry);

AIContactInfo_t* CreateAIContactInfo_0041C520();
void AIContactInfo_t_Init_00427190(AIContactInfo_t* self);
cAI_ControllerIdle* cAI_ControllerIdle_Create_0041C100();
cAI_ControllerGoto* cAI_ControllerGoto_Create_0041C080();
cAI_ControllerGotoGunfire* cAI_ControllerGotoGunfire_Create_0041C0A0();
cAI_ControllerCombatMelee* cAI_ControllerCombatMelee_Create_0041C000();
cAI_ControllerCombatBlind* cAI_ControllerCombatBlind_Create_0041BFC0();
cAI_ControllerCombatCover* cAI_ControllerCombatCover_Create_0041BFE0();
cAI_ControllerSearch* cAI_ControllerSearch_Create_0041C140();
cAI_ControllerStop* cAI_ControllerStop_Create_0041C160();
cAI_ControllerFollow* cAI_ControllerFollow_Create_0041C040();
cAI_ControllerFollowThrough* cAI_ControllerFollowThrough_Create_0041C060();
cAI_ControllerCamp* cAI_ControllerCamp_Create_0041BFA0();
cAI_ControllerGuard* cAI_ControllerGuard_Create_0041C0C0();
cAI_ControllerBoundary* cAI_ControllerBoundary_Create_0041BF80();
cAI_ControllerOrbit* cAI_ControllerOrbit_Create_0041C120();
cAI_ControllerHide* cAI_ControllerHide_Create_0041C0E0();
cAI_ControllerCoverSeek* cAI_ControllerCoverSeek_Create_0041C020();
}
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x0040FAA2 eax(s0)
// @abi 0x0043AF00 eax(ecx,s0)
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x0044B970 void(ecx)
// @abi 0x00401A2C eax(ecx)
// @abi 0x00474A70 eax(ecx)
// @abi 0x00521350 al(ecx)
// @abi 0x00521370 void(ecx)
// @abi 0x0043B4D0 eax(ecx)
// @abi 0x0043DD10 eax(ecx)
// @abi 0x0043C620 void(ecx)
// @abi 0x0043BA90 eax(ecx)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x0043D2D0 void(ecx,s0)
// @abi 0x007B9A10 void(ecx,s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x00486060 void(ecx)
// @abi 0x007BA220 void(ecx,s0:b)
// @abi 0x007BA2C0 eax(ecx,s0:b)
// @abi 0x0042E340 eax(ecx,s0:b)
// @abi 0x00425D4C eax(ecx)
// @abi 0x0043F020 void(ecx,s0:b)
// @abi 0x004403F0 void(ecx,s0:b)
// @abi 0x0041C520 eax()
// @abi 0x0041C100 eax()
// @abi 0x0041C080 eax()
// @abi 0x0041C0A0 eax()
// @abi 0x0041C000 eax()
// @abi 0x0041BFC0 eax()
// @abi 0x0041BFE0 eax()
// @abi 0x0041C140 eax()
// @abi 0x0041C160 eax()
// @abi 0x0041C040 eax()
// @abi 0x0041C060 eax()
// @abi 0x0041BFA0 eax()
// @abi 0x0041C0C0 eax()
// @abi 0x0041BF80 eax()
// @abi 0x0041C120 eax()
// @abi 0x0041C0E0 eax()
// @abi 0x0041C020 eax()

namespace {
const uint8_t kNumSlots = 16;             // also "not found" for the controller searches
const uint32_t kClassHunter = 0x1F;       // CEntity::classFlags
const uint32_t kClassPlayer = 0x20F;
const int32_t kAiSoundTargetHit = 0x15;   // (?)
const int32_t kAnimPurposeSpeech = 0x22;  // (?)
const int32_t kPhraseGloat = 0x19;

// AICombatSlot_t::state
enum CombatState {
    COMBAT_WAIT_TRAVEL = 0xC,
    COMBAT_NONE = 0x12,
};

const Vec3* PositionOf(const CAutoPed* ped)
{
    uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
    return &AT(Vec3, frame, 0x70);
}

// Tells a new controller which pack it works for (vtable +4) and returns it.
template <class T> T* StartController(aAI_Coordinator* self, T* controller)
{
    CallThis<void>(VFUNC(controller, 0x4), controller, self->pack);
    return controller;
}
}  // namespace

// ---- Combat controllers ----

// Whether the slot's taunt timer has run out; if so it is set again, 4 to 8 seconds ahead.
// @fn 0x007BAAD0 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ConsumeTimer2C_007BAAD0(aAI_ControllerCombat* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t* tauntTimer = &self->combatSlots[slot].tauntTimer;
    if (!cGEN_Timer_t_HasPassed_00569AB0(*tauntTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    uint32_t delay = (uint32_t)Random_00401000() % 4001 + 4000;
    *tauntTimer = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x0043EA80 eax(ecx)
extern "C" aAI_ControllerCombat* aAI_ControllerCombat_Constructor_0043EA80(aAI_ControllerCombat* self)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};

    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_aAI_ControllerCombat_0063D234;
    AT(Vec4, self, 0x4E0) = zero;
    for (int i = 0; i < kNumSlots; i++) {
        AICombatSlot_t* slot = &self->combatSlots[i];
        AT(int32_t, slot, 0x1C) = 0;
        slot->gloatDone = 0;
        slot->reportHit = 0;
        slot->lostTargetDone = 0;
        slot->openingWaitDone = 0;
        slot->attackLatched = 0;
    }
    self->openingWait = 0;
    AT(Vec4, self, 0xAC8) = zero;
    AT(Vec4, self, 0xAD8) = zero;
    AT(Vec4, self, 0xAE8) = zero;
    AT(Vec4, self, 0xAF8) = zero;
    self->initialised = 0;
    aAI_ControllerCombat_ResetCombat_00486060(self);
    return self;
}

// @fn 0x0043EB60 void(ecx)
extern "C" void aAI_ControllerCombat_Destructor_0043EB60(aAI_ControllerCombat* self)
{
    self->vtable = (void**)vt_aAI_ControllerCombat_0063D234;
    if (self->initialised) {
        aAI_Controller_Shutdown_0043C620(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Sets the alert state of the current slot's entity: 3 while it fights, 1 while it only waits to
// travel or is in one of the gun cover acts with the global flag of 004813D0 set (?).
// @fn 0x007BB070 void(ecx)
extern "C" void aAI_ControllerCombat_UpdateEntityMode_007BB070(aAI_ControllerCombat* self)
{
    int32_t entityId = self->ids[self->currentSlot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];

    bool fighting = aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) != COMBAT_WAIT_TRAVEL;
    if (fighting) {
        int32_t act = ped->actState;
        if (act == 0x12 || act == 0x13 || act == 0x14 || act == 0x15) {
            // The act is made when it does not exist yet; its address is not used.
            CPedActController_GetGunCoverCombatAct_00474A70(ped->actController);
            fighting = Sub_004813D0() == 0;
        }
    }
    AIEntity_t_SetAlertState_00421130(entity, fighting ? 3 : 1);
}

// Once the target is dead: starts the slot's gloat timer, and speaks when it runs out.
// @fn 0x004510D0 void(ecx)
extern "C" void aAI_ControllerCombat_UpdateGloat_004510D0(aAI_ControllerCombat* self)
{
    if (!aAI_Controller_IsTargetDead_0043BA90(self)) {
        return;
    }
    uint8_t slot = self->currentSlot;
    if (self->combatSlots[slot].gloatTimer == 0) {
        aAI_ControllerCombat_StartGloatTimer_007BA220(self, slot);
        return;
    }
    if (aAI_ControllerCombat_ConsumeGloatTimer_007BA2C0(self, slot)) {
        aAI_Controller_Speak_007B91B0(self, self->ids[self->currentSlot], kAnimPurposeSpeech, kPhraseGloat);
    }
}

// Only while the target is a player: makes the AI sound for a hit noted earlier in the slot, then
// notes a new one when the slot's own entity made AI sound 7 or 8 (its attack ?) at most three
// frames ago; 007AF940 keeps that frame at AIEntity_t+1B0.
// @fn 0x0043EF50 void(ecx)
extern "C" void aAI_ControllerCombat_UpdateTargetHitReport_0043EF50(aAI_ControllerCombat* self)
{
    int32_t targetId = CallThis<int32_t>(VFUNC(self, 0x20), self);
    if (!targetId || !IsPlayerIdentifier_0040FAA2(targetId)) {
        return;
    }
    if (aAI_ControllerCombat_TakeSlotFlag28_0042E340(self, self->currentSlot)) {
        CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
        if (!target) {
            return;
        }
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, kAiSoundTargetHit, target, 0, 0);
        if (g_AiEntities_006E5B74[targetId]) {
            AIEntity_t_MarkPlayerHit_0044B970(g_AiEntities_006E5B74[targetId]);
        }
    }

    int32_t entityId = self->ids[self->currentSlot];
    if (!entityId) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity || !IsWithinThreeFrames_00401A2C(entity)) {
        return;
    }
    // The type of the ped's own target point: 0 is a ped.
    if (AT(int32_t, g_AiPeds_006E5A70[entityId], 0xFA4) == 0) {
        aAI_ControllerCombat_SetSlotFlag28_0043E0D0(self, self->currentSlot, 1);
    }
}

// Puts the slot back to "no combat state" and ends its command with the given status.
// @fn 0x00441EC0 void(ecx,s0,s1)
extern "C" void aAI_ControllerCombat_EndCombatCommand_00441EC0(aAI_ControllerCombat* self, word_t slot, word_t status)
{
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, (uint8_t)slot, COMBAT_NONE);
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, status);
}

// Lets the current slot's entity stand still for about as long as the way to the target takes.
// @fn 0x0043F3E0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandWaitTravel_0043F3E0(aAI_ControllerCombat* self)
{
    aAI_ControllerCombat_StartTravelTimer_0043F020(self, self->currentSlot);
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, 2);  // running
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_WAIT_TRAVEL);

    int32_t entityId = self->ids[self->currentSlot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    void* command = CreateCommand_0046D670(0);
    SetupCommand_0043BB20(command, 0, 2, 2, 0, 0);
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(entity, 2);
}

// Whether the current slot's hunter is within 10 units of a player target and its navigation has
// raised the flag at CNavTactics+32E. The flag is cleared even when the target is too far away.
// @fn 0x0043F480 al(ecx)
extern "C" uint8_t aAI_ControllerCombat_ShouldFaceTarget_0043F480(aAI_ControllerCombat* self)
{
    int32_t entityId = self->ids[self->currentSlot];
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped || !g_AiEntities_006E5B74[entityId] || (ped->classFlags & kClassHunter) != kClassHunter) {
        return 0;
    }
    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    if (!target || (target->classFlags & kClassPlayer) != kClassPlayer) {
        return 0;
    }
    float distanceSq = Vec3DistanceSquared_00415C60(PositionOf(ped), PositionOf(target));
    uint8_t raised = CHunter_GetNavTacticsByte32E_00521350(ped);
    CHunter_ClearNavTacticsByte32E_00521370(ped);
    return (distanceSq < 100.0f ? 1 : 0) & raised;
}

// Whether the target is more than 3 units higher than the given ped.
// @fn 0x0043F530 al(ecx,s0)
extern "C" bool aAI_ControllerCombat_IsTargetAbove_0043F530(aAI_ControllerCombat* self, CAutoPed* ped)
{
    CAutoPed* target = g_AiPeds_006E5A70[self->targetId];
    if (!target || !ped) {
        return false;
    }
    const Vec3* targetPosition = PositionOf(target);
    const Vec3* pedPosition = PositionOf(ped);
    if (!targetPosition || !pedPosition) {
        return false;
    }
    Vec3 difference = {0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, targetPosition, pedPosition);
    return difference.y > 3.0f;
}

// @fn 0x0043F660 eax(ecx,s0:b)
extern "C" aAI_ControllerCombat* aAI_ControllerCombat_ScalarDeletingDestructor_0043F660(aAI_ControllerCombat* self,
                                                                                      uint8_t flags)
{
    aAI_ControllerCombat_Destructor_0043EB60(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Coordinators ----

// Clears the base fields, unless the coordinator is in use.
// @fn 0x0043FCE0 void(ecx)
extern "C" void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self)
{
    if (self->initialised) {
        return;
    }
    aAI_EntityIDArray_Reset_00440D60(self);
    self->pack = nullptr;
    self->objective = nullptr;
    self->commsPending = 0;
    self->value220 = 0;
    self->restrictToAreas = 0;
}

// Runs the update (vtable +30) of every controller the coordinator had when the call began.
// @fn 0x0043FD20 void(ecx)
extern "C" void aAI_Coordinator_UpdateControllers_0043FD20(aAI_Coordinator* self)
{
    uint8_t remaining = self->numControllers;
    if (remaining == 0) {
        return;
    }
    for (uint8_t i = 0; i < kNumSlots; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (controller) {
            CallThis<void>(VFUNC(controller, 0x30), controller);
            if (--remaining == 0) {
                break;
            }
        }
    }
}

// Resets the given contact info, or makes a new one when there is none.
// @fn 0x007BBD40 eax(s0)
extern "C" AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info)
{
    if (!info) {
        info = CreateAIContactInfo_0041C520();
    }
    AIContactInfo_t_Init_00427190(info);
    return info;
}

// @fn 0x0043FDD0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_ResetSlotAndUnassign_0043FDD0(aAI_Coordinator* self, uint8_t slot)
{
    CallThis<void>(VFUNC(self, 0x14), self, slot);
    AICoordinatorSlot_t* data = &self->slots[slot];
    AT(int32_t, data, 0xC) = 0;
    AT(int32_t, data, 0x10) = 0;
    data->waitTaskId = 0;
    data->waitTimeout = 0;
    data->signal = 0;
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
}

// Makes the slot wait for a task to end, for 20 seconds at most.
// @fn 0x007BBDB0 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotTaskWait_007BBDB0(aAI_Coordinator* self, uint8_t slot, int32_t taskId)
{
    AICoordinatorSlot_t* data = &self->slots[slot];
    data->waitTaskId = taskId;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    data->waitTimeout = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(20);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Ends the slot's wait when its task is finished (the controller may go on with the entity) or
// when the time is up (the slot is given back through vtable +18).
// @fn 0x0043FF90 void(ecx,s0:b)
extern "C" void aAI_Coordinator_UpdateSlotTaskWait_0043FF90(aAI_Coordinator* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    AICoordinatorSlot_t* data = &self->slots[slot];

    if (cAI_UniqueIdManager_t_IsFinished_0043AF00(g_AiUniqueIdManager_006E7250, data->waitTaskId)) {
        aAI_Coordinator_ClearSlotTaskWait_0043FF70(self, slot);
        data->waitTimeout = 0;
        aAI_Controller_RestartIfIdle_007B9A10(aAI_Coordinator_GetSlotController_0043FEB0(self, slot), entityId);
        return;
    }

    uint32_t timeout = data->waitTimeout;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(timeout)) {
        data->waitTimeout = 0;
        aAI_Coordinator_ClearSlotTaskWait_0043FF70(self, slot);
        CallThis<void>(VFUNC(self, 0x18), self, slot);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Gives back (vtable +18) every used slot in state 0 that belongs to the controller.
// @fn 0x00440070 void(ecx,s0)
extern "C" void aAI_Coordinator_ReleaseSlotsOfController_00440070(aAI_Coordinator* self, aAI_Controller* controller)
{
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (self->ids[slot] != 0 && aAI_Coordinator_GetSlotState_0043FE30(self, slot) == 0
            && aAI_Coordinator_GetSlotController_0043FEB0(self, slot) == controller) {
            CallThis<void>(VFUNC(self, 0x18), self, slot);
        }
    }
}

// The CreateController functions make a controller of one kind for the coordinator's pack.

// @fn 0x004400D0 eax(ecx)
extern "C" cAI_ControllerIdle* aAI_Coordinator_CreateControllerIdle_004400D0(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerIdle_Create_0041C100());
}

// @fn 0x00440100 eax(ecx)
extern "C" cAI_ControllerGoto* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerGoto_Create_0041C080());
}

// @fn 0x00440130 eax(ecx)
extern "C" cAI_ControllerGotoGunfire* aAI_Coordinator_CreateControllerGotoGunfire_00440130(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerGotoGunfire_Create_0041C0A0());
}

// @fn 0x00440160 eax(ecx)
extern "C" cAI_ControllerCombatMelee* aAI_Coordinator_CreateControllerCombatMelee_00440160(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerCombatMelee_Create_0041C000());
}

// @fn 0x00440190 eax(ecx)
extern "C" cAI_ControllerCombatBlind* aAI_Coordinator_CreateControllerCombatBlind_00440190(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerCombatBlind_Create_0041BFC0());
}

// @fn 0x004401C0 eax(ecx)
extern "C" cAI_ControllerCombatCover* aAI_Coordinator_CreateControllerCombatCover_004401C0(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerCombatCover_Create_0041BFE0());
}

// @fn 0x004401F0 eax(ecx)
extern "C" cAI_ControllerSearch* aAI_Coordinator_CreateControllerSearch_004401F0(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerSearch_Create_0041C140());
}

// @fn 0x00440220 eax(ecx)
extern "C" cAI_ControllerStop* aAI_Coordinator_CreateControllerStop_00440220(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerStop_Create_0041C160());
}

// @fn 0x00440250 eax(ecx)
extern "C" cAI_ControllerFollow* aAI_Coordinator_CreateControllerFollow_00440250(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerFollow_Create_0041C040());
}

// @fn 0x00440280 eax(ecx)
extern "C" cAI_ControllerFollowThrough* aAI_Coordinator_CreateControllerFollowThrough_00440280(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerFollowThrough_Create_0041C060());
}

// @fn 0x004402B0 eax(ecx)
extern "C" cAI_ControllerCamp* aAI_Coordinator_CreateControllerCamp_004402B0(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerCamp_Create_0041BFA0());
}

// @fn 0x004402E0 eax(ecx)
extern "C" cAI_ControllerGuard* aAI_Coordinator_CreateControllerGuard_004402E0(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerGuard_Create_0041C0C0());
}

// @fn 0x00440310 eax(ecx)
extern "C" cAI_ControllerBoundary* aAI_Coordinator_CreateControllerBoundary_00440310(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerBoundary_Create_0041BF80());
}

// @fn 0x00440340 eax(ecx)
extern "C" cAI_ControllerOrbit* aAI_Coordinator_CreateControllerOrbit_00440340(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerOrbit_Create_0041C120());
}

// @fn 0x00440370 eax(ecx)
extern "C" cAI_ControllerHide* aAI_Coordinator_CreateControllerHide_00440370(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerHide_Create_0041C0E0());
}

// @fn 0x004403A0 eax(ecx)
extern "C" cAI_ControllerCoverSeek* aAI_Coordinator_CreateControllerCoverSeek_004403A0(aAI_Coordinator* self)
{
    return StartController(self, cAI_ControllerCoverSeek_Create_0041C020());
}

// The first unused entry of the controller list, 16 when it is full.
// @fn 0x004405C0 al(ecx)
extern "C" uint8_t aAI_Coordinator_FindFreeControllerEntry_004405C0(aAI_Coordinator* self)
{
    for (uint8_t i = 0; i < kNumSlots; i++) {
        if (!self->controllers[i].controller) {
            return i;
        }
    }
    return kNumSlots;
}

// The controller's entry in the list, 16 when it is not there.
// @fn 0x004405E0 al(ecx,s0)
extern "C" uint8_t aAI_Coordinator_FindControllerEntry_004405E0(aAI_Coordinator* self, aAI_Controller* controller)
{
    if (self->numControllers == 0) {
        return kNumSlots;
    }
    for (uint8_t i = 0; i < kNumSlots; i++) {
        if (self->controllers[i].controller == controller) {
            return i;
        }
    }
    return kNumSlots;
}

// Original bug: "not found" (16) is not checked, so an unknown controller reads past the list.
// @fn 0x00440620 void(ecx,s0)
extern "C" void aAI_Coordinator_DeleteController_00440620(aAI_Coordinator* self, aAI_Controller* controller)
{
    aAI_Coordinator_DeleteControllerAt_004403F0(self, aAI_Coordinator_FindControllerEntry_004405E0(self, controller));
}

// The entry of the first controller of the given type, 16 when there is none.
// @fn 0x00440640 al(ecx,s0)
extern "C" uint8_t aAI_Coordinator_FindControllerByType_00440640(aAI_Coordinator* self, int32_t type)
{
    if (self->numControllers == 0) {
        return kNumSlots;
    }
    for (uint8_t i = 0; i < kNumSlots; i++) {
        if (self->controllers[i].controller && self->controllers[i].type == type) {
            return i;
        }
    }
    return kNumSlots;
}

// Takes the slot's entity away from its controller, deletes the controller if that was its last
// one, and resets the slot (vtable +10).
// @fn 0x00440690 void(ecx,s0:b)
extern "C" void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot)
{
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (!controller) {
        return;
    }
    aAI_Controller_RemoveEntity_0043D2D0(controller, self->ids[slot]);
    if (!aAI_EntityIDArray_HasEntities_0043B4D0(controller)) {
        aAI_Coordinator_DeleteController_00440620(self, controller);
    }
    CallThis<void>(VFUNC(self, 0x10), self, slot);
}

// @fn 0x004406E0 void(ecx)
extern "C" void aAI_Coordinator_SetObjectiveDirty_004406E0(aAI_Coordinator* self)
{
    self->objective->dirty = 1;
}
