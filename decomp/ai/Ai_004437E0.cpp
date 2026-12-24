// The controllers that run a pack's combat: fighting while blinded, fighting from cover and
// melee, plus the start of the cover-seeking and following controllers.
// A controller keeps its members in 16 slots of AI ids; while it updates, currentSlot is the
// slot being worked on. Range zones go from 0 (closest) to 5, and 6 is "target well above".
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_ControllerCombatCover.h"
#include "mh2/classes/cAI_ControllerCombatMelee.h"
#include "mh2/classes/cAI_ControllerCoverSeek.h"
#include "mh2/classes/cAI_ControllerFollow.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_ControllerCombatBlind_0063D444[];
extern uint8_t vt_cAI_ControllerCombatCover_0063D4A4[];
extern uint8_t vt_cAI_ControllerCombatMelee_0063D524[];
extern uint8_t vt_cAI_ControllerCoverSeek_0063D588[];

extern CAutoPed* g_AiPeds_006E5A70[65];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern cAI_SoundManager_t g_AiSoundManager_006E4B28;
extern cAI_Manager_t g_AiManager_006E5F78;
extern cAI_UniqueIdManager_t g_AiUniqueIdManager_006E7250;
extern uint32_t g_AiFrameCounter_0075F71C;
}

// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x007AAFF0 void(s0)
extern "C" void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x00427B20 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
// @abi 0x00427C20 al(ecx)
extern "C" uint8_t AITaskParams_t_GetAreaId_00427C20(AITaskParams_t* self);
// @abi 0x00427E50 st0(ecx)
extern "C" float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x00427330 eax(ecx)
extern "C" void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427D30 eax(ecx)
extern "C" int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00428850 void(ecx)
extern "C" void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);

// @abi 0x00420550 void(ecx,s0)
extern "C" void AIEntity_t_SetDesiredWeaponKind_00420550(AIEntity_t* self, int32_t kind);
// @abi 0x00421130 void(ecx,s0)
extern "C" void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
// @abi 0x00420910 void(ecx)
extern "C" void Sub_00420910(AIEntity_t* self);
// @abi 0x007ADF50 void(ecx,s0)
extern "C" void AIEntity_t_RequestReaction_007ADF50(AIEntity_t* self, int32_t targetId);
// @abi 0x0051D280 eax(ecx)
extern "C" word_t Sub_0051D280(CAutoPed* self);
// @abi 0x0051D2F0 eax(ecx)
extern "C" word_t Sub_0051D2F0(CAutoPed* self);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
extern "C" void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(cAI_SoundManager_t* self, int32_t soundType, CAutoPed* ped, int32_t targetId);
// @abi 0x007B4A40 void(ecx,s0,s1:b)
extern "C" void cAI_Manager_t_SetPriorityRecord_007B4A40(cAI_Manager_t* self, int32_t targetId, uint8_t priority);
// @abi 0x0043AF00 eax(ecx,s0)
extern "C" int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(cAI_UniqueIdManager_t* self, int32_t id);
// @abi 0x00435350 void(ecx,s0)
extern "C" void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(cAI_UniqueIdManager_t* self, int32_t id);
// @abi 0x0041BE56 eax(ecx)
extern "C" int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);

// Is the entity holding a weapon?
// @abi 0x00402080 eax(s0)
extern "C" int32_t CallEntityQuery24_00402080(int32_t entityId);
// Is the slot's entity holding a gun?
// @abi 0x007B9720 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_CallEntityQuery3C_007B9720(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B580 void(ecx,s0:b)
extern "C" void aAI_Controller_ResetSlotBase_0043B580(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
// @abi 0x0043B5F0 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B690 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotFlag08_0043B690(aAI_Controller* self, uint8_t slot);
// Slot flag 0C says that the member fights with a gun.
// @abi 0x0043B6A0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotFlag0C_0043B6A0(aAI_Controller* self, uint8_t slot, int32_t hasGun);
// @abi 0x0043B6E0 eax(ecx,s0:b)
extern "C" word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043BB60 void(ecx)
extern "C" void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
// @abi 0x0043C620 void(ecx)
extern "C" void aAI_Controller_Shutdown_0043C620(aAI_Controller* self);
// @abi 0x0043C7F0 void(ecx)
extern "C" void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
// @abi 0x00445890 eax(ecx)
extern "C" word_t aAI_Controller_GetCurrentStatus_00445890(aAI_Controller* self);
// @abi 0x00448C80 void(ecx)
extern "C" void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
// @abi 0x004C21A0 eax(ecx,s0,s1,s2)
extern "C" int32_t aAI_Controller_SpeakGetTaskId_004C21A0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);
// @abi 0x004CC990 void(ecx,s0)
extern "C" void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
// @abi 0x007B9400 void(ecx,s0,s1,s2)
extern "C" void aAI_Controller_SendMessageTo_007B9400(aAI_Controller* self, int32_t entityId, int32_t priority, int32_t speechType);
// @abi 0x007BEF60 eax(ecx)
extern "C" int32_t aAI_Controller_HandleTaskFailed_007BEF60(aAI_Controller* self);
// @abi 0x007C1580 eax(ecx)
extern "C" int32_t aAI_Controller_HandleTaskSucceeded_007C1580(aAI_Controller* self);

// @abi 0x0043DCA0 void(ecx)
extern "C" void aAI_ControllerCombat_ReportAttackState_0043DCA0(aAI_ControllerCombat* self);
// @abi 0x0043DDB0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetCombatState_0043DDB0(aAI_ControllerCombat* self, uint8_t slot, word_t state);
// @abi 0x0043DDD0 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DDF0 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetRangeZone_0043DDF0(aAI_ControllerCombat* self, uint8_t slot, word_t zone);
// @abi 0x0043DE50 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_IsSpeechFrameOld_0043DE50(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DE70 void(ecx,s0:b,s1)
extern "C" void aAI_ControllerCombat_SetSpeechTaskId_0043DE70(aAI_ControllerCombat* self, uint8_t slot, word_t taskId);
// @abi 0x0043DE90 eax(ecx,s0:b)
extern "C" word_t aAI_ControllerCombat_GetSpeechTaskId_0043DE90(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E470 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_UpdateAttackHit_0043E470(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043E5D0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandFaceTarget_0043E5D0(aAI_ControllerCombat* self);
// @abi 0x0043E770 eax(ecx)
extern "C" int32_t aAI_ControllerCombat_TrySignalCoordinator_0043E770(aAI_ControllerCombat* self);
// @abi 0x0043EB60 void(ecx)
extern "C" void aAI_ControllerCombat_Destructor_0043EB60(aAI_ControllerCombat* self);
// @abi 0x0043F160 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ComputeRangeZone_0043F160(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043F2C0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandApproachTarget_0043F2C0(aAI_ControllerCombat* self);
// @abi 0x00486060 void(ecx)
extern "C" void aAI_ControllerCombat_ResetCombat_00486060(aAI_ControllerCombat* self);
// @abi 0x007B9F90 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_ResetCombatSlot_007B9F90(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x007BA660 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_HasTargetLineOfSight_007BA660(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x007BB710 void(ecx)
extern "C" void aAI_ControllerCombat_UpdateCombatSpeech_007BB710(aAI_ControllerCombat* self);

// @abi 0x004432C0 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_ResetBlindSlot_004432C0(cAI_ControllerCombatBlind* self, uint8_t slot);
// @abi 0x00443710 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_AnnounceTargetNear_00443710(cAI_ControllerCombatBlind* self, uint8_t slot);
// @abi 0x00443D90 void(ecx)
extern "C" void cAI_ControllerCombatBlind_CommandBlindAttack_00443D90(cAI_ControllerCombatBlind* self);
// @abi 0x00443E50 void(ecx)
extern "C" void cAI_ControllerCombatBlind_CommandReposition_00443E50(cAI_ControllerCombatBlind* self);
// @abi 0x004441C0 void(ecx)
extern "C" void cAI_ControllerCombatCover_CommandTakeCover_004441C0(cAI_ControllerCombatCover* self);
// @abi 0x00444530 void(ecx)
extern "C" void cAI_ControllerCombatCover_UpdateZone4_00444530(cAI_ControllerCombatCover* self);
// @abi 0x00444560 void(ecx)
extern "C" void cAI_ControllerCombatCover_UpdateZone5_00444560(cAI_ControllerCombatCover* self);
// @abi 0x00444990 void(ecx)
extern "C" void cAI_ControllerCombatMelee_CommandMeleeAttack_00444990(cAI_ControllerCombatMelee* self);
// @abi 0x00444AA0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_CommandHoldWithGun_00444AA0(cAI_ControllerCombatMelee* self);
// @abi 0x00444DF0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateZone6_00444DF0(cAI_ControllerCombatMelee* self);
// @abi 0x004452F0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateZone5_004452F0(cAI_ControllerCombatMelee* self);
// @abi 0x007BCE30 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateHitSpeech_007BCE30(cAI_ControllerCombatMelee* self);
// @abi 0x007BD040 void(ecx)
extern "C" void cAI_ControllerCoverSeek_CommandSeekCover_007BD040(cAI_ControllerCoverSeek* self);

// Defined below.
extern "C" void aAI_ControllerCombat_ShutdownAndClear_007BC880(aAI_ControllerCombat* self);
extern "C" int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);

// ---- Combat while blinded ----

// Has every member's blind attack failed, or its state 1 command while without a gun? False when
// there are no members.
// @fn 0x004437E0 eax(ecx)
extern "C" int32_t cAI_ControllerCombatBlind_AllSlotsBlocked_004437E0(cAI_ControllerCombatBlind* self)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < 16; slot++) {
        if (seen == self->count) {
            break;
        }
        if (self->ids[slot] != 0) {
            seen++;
            if (self->blindSlots[slot].failed == 0) {
                return 0;
            }
        }
    }
    return 1;
}

// Are all members in combat state 1? False when there are no members.
// @fn 0x007BC800 eax(ecx)
extern "C" int32_t cAI_ControllerCombatBlind_AllSlotsState1_007BC800(cAI_ControllerCombatBlind* self)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < 16; slot++) {
        if (seen == self->count) {
            break;
        }
        if (self->ids[slot] != 0) {
            seen++;
            if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, slot) != 1) {
                return 0;
            }
        }
    }
    return 1;
}

// @fn 0x00443930 void(ecx)
extern "C" void cAI_ControllerCombatBlind_Destructor_00443930(cAI_ControllerCombatBlind* self)
{
    self->vtable = (void**)vt_cAI_ControllerCombatBlind_0063D444;
    if (self->initialised != 0) {
        aAI_ControllerCombat_ShutdownAndClear_007BC880(self);
    }
    aAI_ControllerCombat_Destructor_0043EB60(self);
}

// Resets one slot at all three levels of the class.
// @fn 0x00443C50 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_ResetSlot_00443C50(cAI_ControllerCombatBlind* self, uint8_t slot)
{
    cAI_ControllerCombatBlind_ResetBlindSlot_004432C0(self, slot);
    aAI_ControllerCombat_ResetCombatSlot_007B9F90(self, slot);
    aAI_Controller_ResetSlotBase_0043B580(self, slot);
}

// @fn 0x00443ED0 eax(ecx,s0:b)
extern "C" void* cAI_ControllerCombatBlind_ScalarDeletingDestructor_00443ED0(cAI_ControllerCombatBlind* self, uint8_t flags)
{
    cAI_ControllerCombatBlind_Destructor_00443930(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Target in the closest zone: members with a gun reposition, others strike blindly.
// Word BE8 is set once the target has held a gun with body flag 0x800000 set (shooting (?)), or held
// one when the parameters were read.
// @fn 0x00443EF0 void(ecx)
extern "C" void cAI_ControllerCombatBlind_UpdateZone0_00443EF0(cAI_ControllerCombatBlind* self)
{
    cAI_ControllerCombatBlind_AnnounceTargetNear_00443710(self, self->currentSlot);
    if (aAI_Controller_CallEntityQuery3C_007B9720(self, self->currentSlot) != 0) {
        cAI_ControllerCombatBlind_CommandReposition_00443E50(self);
        return;
    }
    if (AT(int32_t, self, 0xBE8) != 0) {
        aAI_Coordinator_GetSubpackValue20_0041BE56(self->coordinator);  // result not used
    }
    cAI_ControllerCombatBlind_CommandBlindAttack_00443D90(self);
}

// Target in zone 1: the same choice as in zone 0.
// @fn 0x00443F40 void(ecx)
extern "C" void cAI_ControllerCombatBlind_UpdateZone1_00443F40(cAI_ControllerCombatBlind* self)
{
    cAI_ControllerCombatBlind_AnnounceTargetNear_00443710(self, self->currentSlot);
    if (aAI_Controller_CallEntityQuery3C_007B9720(self, self->currentSlot) != 0) {
        cAI_ControllerCombatBlind_CommandReposition_00443E50(self);
    } else {
        cAI_ControllerCombatBlind_CommandBlindAttack_00443D90(self);
    }
}

// Starts a blind attack if the current member may do one; returns whether it did.
// @fn 0x00443F70 eax(ecx)
extern "C" int32_t cAI_ControllerCombatBlind_TryStartAttack_00443F70(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == 4 ||
        aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == 6) {
        return 0;
    }
    if (AT(int32_t, self, 0xBE8) == 0 || aAI_Coordinator_GetSubpackValue20_0041BE56(self->coordinator) != 0) {
        return 0;
    }
    if (aAI_Controller_CallEntityQuery3C_007B9720(self, self->currentSlot) != 0) {
        return 0;
    }
    cAI_ControllerCombatBlind_CommandBlindAttack_00443D90(self);
    return 1;
}

// ---- Combat from cover ----

// Takes the orders out of the task parameters, then frees them.
// @fn 0x004440A0 void(ecx,s0,s1)
extern "C" void cAI_ControllerCombatCover_ReadParams_004440A0(cAI_ControllerCombatCover* self, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    self->targetId = AITaskParams_t_GetSubjectId_00427B20(params);
    self->maxInCover = AITaskParams_t_GetAreaId_00427C20(params);
    float radius = AITaskParams_t_GetRadius_00427E50(params);
    self->coverRadius = radius;
    if (radius > 0.0f) {
        self->coverPosition = (float*)AITaskParams_t_GetNode_00427330(params);
        self->hasCoverPosition = 1;
    }
    self->openingWait = AITaskParams_t_GetDuration_00427D30(params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// A new member draws its gun and reacts to the target.
// @fn 0x00444130 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatCover_OnEntityAdded_00444130(cAI_ControllerCombatCover* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetDesiredWeaponKind_00420550(entity, 1);
    if (aAI_Controller_GetSlotFlag08_0043B690(self, slot) != 0) {
        aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 1);
    }
    AIEntity_t_RequestReaction_007ADF50(entity, self->targetId);
}

// Clears the controller, unless it is in use.
// @fn 0x00444180 void(ecx)
extern "C" void cAI_ControllerCombatCover_Reset_00444180(cAI_ControllerCombatCover* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_ControllerCombat_ResetCombat_00486060(self);
    self->coverRadius = 0.0f;
    self->maxInCover = 0;
    self->numInCover = 0;
    self->coverPosition = nullptr;
    self->hasCoverPosition = 0;
    AT(int32_t, self, 0xB18) = 0;
}

// Turns the current member to the target, unless it is in combat state 3 and its ped has flag 0x80
// of autoPedFlags set (shooting (?)).
// @fn 0x00444360 void(ecx)
extern "C" void cAI_ControllerCombatCover_FaceTargetUnlessShooting_00444360(cAI_ControllerCombatCover* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == 3 &&
        Sub_0051D2F0(g_AiPeds_006E5A70[self->ids[self->currentSlot]]) != 0) {
        return;
    }
    aAI_ControllerCombat_CommandFaceTarget_0043E5D0(self);
}

// @fn 0x004443D0 void(ecx)
extern "C" void cAI_ControllerCombatCover_Destructor_004443D0(cAI_ControllerCombatCover* self)
{
    self->vtable = (void**)vt_cAI_ControllerCombatCover_0063D4A4;
    if (self->initialised != 0) {
        aAI_ControllerCombat_ShutdownAndClear_007BC880(self);
    }
    aAI_ControllerCombat_Destructor_0043EB60(self);
}

// Zones 0 to 3 and 6: go into cover while there is room for one more, else approach the target.
// @fn 0x004444E0 void(ecx)
extern "C" void cAI_ControllerCombatCover_UpdateZoneNear_004444E0(cAI_ControllerCombatCover* self)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, self->currentSlot, 3);
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == 3) {
        return;
    }
    if (aAI_ControllerCombat_TrySignalCoordinator_0043E770(self) != 0) {
        return;
    }
    if (self->numInCover < self->maxInCover) {
        cAI_ControllerCombatCover_CommandTakeCover_004441C0(self);
    } else {
        aAI_ControllerCombat_CommandApproachTarget_0043F2C0(self);
    }
}

// @fn 0x00444580 eax(ecx,s0:b)
extern "C" void* cAI_ControllerCombatCover_ScalarDeletingDestructor_00444580(cAI_ControllerCombatCover* self, uint8_t flags)
{
    cAI_ControllerCombatCover_Destructor_004443D0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates the current member by its distance to the target. With a given cover position it always
// takes cover.
// @fn 0x004445A0 void(ecx)
extern "C" void cAI_ControllerCombatCover_UpdateEntity_004445A0(cAI_ControllerCombatCover* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) == 0) {
        return;
    }
    int32_t zone = aAI_ControllerCombat_ComputeRangeZone_0043F160(self, self->currentSlot);
    if (self->hasCoverPosition != 0) {
        aAI_ControllerCombat_SetRangeZone_0043DDF0(self, self->currentSlot, zone);
        cAI_ControllerCombatCover_CommandTakeCover_004441C0(self);
    } else {
        switch (zone) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 6:
            cAI_ControllerCombatCover_UpdateZoneNear_004444E0(self);
            break;
        case 4:
            cAI_ControllerCombatCover_UpdateZone4_00444530(self);
            break;
        case 5:
            cAI_ControllerCombatCover_UpdateZone5_00444560(self);
            break;
        }
    }
    aAI_ControllerCombat_UpdateCombatSpeech_007BB710(self);
    aAI_ControllerCombat_ReportAttackState_0043DCA0(self);
}

// Shared by the three combat controllers.
// @fn 0x007BC880 void(ecx)
extern "C" void aAI_ControllerCombat_ShutdownAndClear_007BC880(aAI_ControllerCombat* self)
{
    aAI_Controller_Shutdown_0043C620(self);
    self->initialised = 0;
}

// ---- Melee combat ----

// A new member puts its gun away and reacts to the target. If the target is armed and at most one
// member has slot flag 08, the new member draws a gun after all if it has that flag.
// @fn 0x00444710 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatMelee_OnEntityAdded_00444710(cAI_ControllerCombatMelee* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetDesiredWeaponKind_00420550(entity, 0);
    aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 0);
    AIEntity_t_RequestReaction_007ADF50(entity, self->targetId);
    if (self->numSlotFlag08 != 0 && aAI_Controller_GetSlotFlag08_0043B690(self, slot) != 0 &&
        self->numSlotFlag08 <= 1 && CallEntityQuery24_00402080(self->targetId) != 0) {
        AIEntity_t_SetDesiredWeaponKind_00420550(entity, 1);
        aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 1);
    }
}

// A member leaves: alert state 4, and its finished speech task is forgotten.
// @fn 0x004447A0 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatMelee_OnEntityRemoved_004447A0(cAI_ControllerCombatMelee* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetAlertState_00421130(entity, 4);
    int32_t taskId = (int32_t)aAI_ControllerCombat_GetSpeechTaskId_0043DE90(self, slot);
    if (taskId != 0 && cAI_UniqueIdManager_t_IsFinished_0043AF00(&g_AiUniqueIdManager_006E7250, taskId) != 0) {
        cAI_UniqueIdManager_t_RemoveFinishedId_00435350(&g_AiUniqueIdManager_006E7250, taskId);
    }
    Sub_00420910(entity);
    AT(uint32_t, entity, 0x260) = g_AiFrameCounter_0075F71C;
}

// @fn 0x007BC8A0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_Reset_007BC8A0(cAI_ControllerCombatMelee* self)
{
    aAI_ControllerCombat_ResetCombat_00486060(self);
    self->maxAttackers = 0;
    self->numAttackers = 0;
    self->useStrongAttack = 0;
}

// Before the members update: registers the target with the AI manager and counts the attackers
// (members in combat state 2).
// @fn 0x00444830 void(ecx)
extern "C" void cAI_ControllerCombatMelee_PreUpdate_00444830(cAI_ControllerCombatMelee* self)
{
    if (self->count > 0) {
        cAI_Manager_t_SetPriorityRecord_007B4A40(&g_AiManager_006E5F78, self->targetId, self->maxAttackers);
    }
    uint8_t attackers = 0;
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < 16; slot++) {
        if (seen == self->count) {
            break;
        }
        if (self->ids[slot] != 0) {
            seen++;
            if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, slot) == 2) {
                attackers++;
            }
        }
    }
    self->numAttackers = attackers;
}

// The current member puts its gun away once the target is no longer armed.
// @fn 0x007BC8E0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateGunFlag_007BC8E0(cAI_ControllerCombatMelee* self)
{
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot) == 0) {
        return;
    }
    if (CallEntityQuery24_00402080(self->targetId) != 0) {
        return;
    }
    AIEntity_t_SetDesiredWeaponKind_00420550(g_AiEntities_006E5B74[self->ids[self->currentSlot]], 0);
    aAI_Controller_SetSlotFlag0C_0043B6A0(self, self->currentSlot, 0);
}

// An attacking member stops attacking, which makes room for another.
// @fn 0x007BCA00 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(cAI_ControllerCombatMelee* self, uint8_t slot)
{
    if (self->numAttackers != 0 && aAI_ControllerCombat_GetCombatState_0043DDD0(self, slot) == 2) {
        aAI_ControllerCombat_SetCombatState_0043DDB0(self, slot, 0x12);
        aAI_Controller_SetSlotStatus_0043B5D0(self, slot, 1);
        self->numAttackers--;
    }
}

// @fn 0x00444B80 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerCombatMelee_HasTargetLineOfSight_00444B80(cAI_ControllerCombatMelee* self, uint8_t slot)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    if (ped == nullptr || Sub_0051D280(ped) == 0) {
        return 0;
    }
    return aAI_ControllerCombat_HasTargetLineOfSight_007BA660(self, slot);
}

// Comment on a hit, case 2: the member plays an animation with a phrase.
// @fn 0x007BCBC0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_SpeakHitCase2_007BCBC0(cAI_ControllerCombatMelee* self)
{
    if (aAI_ControllerCombat_IsSpeechFrameOld_0043DE50(self, self->currentSlot) == 0) {
        return;
    }
    int32_t entityId = self->ids[self->currentSlot];
    int32_t taskId = aAI_Controller_SpeakGetTaskId_004C21A0(self, entityId, 0x15, 0x13);
    aAI_ControllerCombat_SetSpeechTaskId_0043DE70(self, self->currentSlot, taskId);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, 0xC, g_AiPeds_006E5A70[entityId], self->targetId);
}

// Comment on a hit, case 0: speech type 0E, no animation.
// @fn 0x007BCC90 void(ecx)
extern "C" void cAI_ControllerCombatMelee_SpeakHitCase0_007BCC90(cAI_ControllerCombatMelee* self)
{
    if (aAI_ControllerCombat_IsSpeechFrameOld_0043DE50(self, self->currentSlot) == 0) {
        return;
    }
    int32_t entityId = self->ids[self->currentSlot];
    aAI_Controller_SendMessageTo_007B9400(self, entityId, 4, 0xE);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, 0xC, g_AiPeds_006E5A70[entityId], self->targetId);
}

// @fn 0x004451B0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_Destructor_004451B0(cAI_ControllerCombatMelee* self)
{
    self->vtable = (void**)vt_cAI_ControllerCombatMelee_0063D524;
    if (self->initialised != 0) {
        aAI_ControllerCombat_ShutdownAndClear_007BC880(self);
    }
    aAI_ControllerCombat_Destructor_0043EB60(self);
}

// Zones 0 and 1: follow up a running attack; otherwise members with a gun approach and the rest attack.
// @fn 0x007BCD10 void(ecx,s0)
extern "C" void cAI_ControllerCombatMelee_UpdateZoneNear_007BCD10(cAI_ControllerCombatMelee* self, int32_t closest)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, self->currentSlot, closest != 0 ? 0 : 1);
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == 2) {
        aAI_ControllerCombat_UpdateAttackHit_0043E470(self, self->currentSlot);
    } else if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot) != 0) {
        aAI_ControllerCombat_CommandApproachTarget_0043F2C0(self);
    } else if (aAI_ControllerCombat_TrySignalCoordinator_0043E770(self) == 0) {
        cAI_ControllerCombatMelee_CommandMeleeAttack_00444990(self);
    }
}

// Zone 2: members with a gun give up their place and hold, others attack.
// @fn 0x004452A0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateZone2_004452A0(cAI_ControllerCombatMelee* self)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, self->currentSlot, 2);
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot) != 0) {
        cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(self, self->currentSlot);
        cAI_ControllerCombatMelee_CommandHoldWithGun_00444AA0(self);
    } else {
        cAI_ControllerCombatMelee_CommandMeleeAttack_00444990(self);
    }
}

// @fn 0x00445440 eax(ecx,s0:b)
extern "C" void* cAI_ControllerCombatMelee_ScalarDeletingDestructor_00445440(cAI_ControllerCombatMelee* self, uint8_t flags)
{
    cAI_ControllerCombatMelee_Destructor_004451B0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates the current member by its distance to the target.
// @fn 0x00445460 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateEntity_00445460(cAI_ControllerCombatMelee* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) != 0) {
        return;
    }
    int32_t zone = aAI_ControllerCombat_ComputeRangeZone_0043F160(self, self->currentSlot);
    cAI_ControllerCombatMelee_UpdateGunFlag_007BC8E0(self);
    switch (zone) {
    case 0:
        cAI_ControllerCombatMelee_UpdateZoneNear_007BCD10(self, 1);
        break;
    case 1:
        cAI_ControllerCombatMelee_UpdateZoneNear_007BCD10(self, 0);
        break;
    case 2:
        cAI_ControllerCombatMelee_UpdateZone2_004452A0(self);
        break;
    case 3:
    case 4:
    case 5:
        cAI_ControllerCombatMelee_UpdateZone5_004452F0(self);
        break;
    case 6:
        cAI_ControllerCombatMelee_UpdateZone6_00444DF0(self);
        break;
    }
    aAI_ControllerCombat_UpdateCombatSpeech_007BB710(self);
    cAI_ControllerCombatMelee_UpdateHitSpeech_007BCE30(self);
    aAI_ControllerCombat_ReportAttackState_0043DCA0(self);
}

// ---- Seeking cover ----

// Clears the controller, unless it is in use.
// @fn 0x00434AB0 void(ecx)
extern "C" void cAI_ControllerCoverSeek_Reset_00434AB0(cAI_ControllerCoverSeek* self)
{
    if (self->initialised == 0) {
        aAI_Controller_ResetBase_0043C7F0(self);
        self->targetId = 0;
        self->coverType = 3;
    }
}

// Has the current slot nothing to do?
// @fn 0x004346A0 eax(ecx)
extern "C" int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self)
{
    return aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) == 0;
}

// Other controllers with a target id at +520 share this.
// @fn 0x0041CD06 eax(ecx)
extern "C" CAutoPed* cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(cAI_ControllerCoverSeek* self)
{
    return g_AiPeds_006E5A70[self->targetId];
}

// @fn 0x007BD230 void(ecx)
extern "C" void cAI_ControllerCoverSeek_Destructor_007BD230(cAI_ControllerCoverSeek* self)
{
    self->vtable = (void**)vt_cAI_ControllerCoverSeek_0063D588;
    if (self->initialised != 0) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Sends the current member to cover if its slot is pending; returns whether it did.
// @fn 0x0045A130 eax(ecx)
extern "C" int32_t cAI_ControllerCoverSeek_StartIfPending_0045A130(cAI_ControllerCoverSeek* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != 1) {
        return 0;
    }
    cAI_ControllerCoverSeek_CommandSeekCover_007BD040(self);
    return 1;
}

// @fn 0x00445740 eax(ecx,s0:b)
extern "C" void* cAI_ControllerCoverSeek_ScalarDeletingDestructor_00445740(cAI_ControllerCoverSeek* self, uint8_t flags)
{
    cAI_ControllerCoverSeek_Destructor_007BD230(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Handles the current slot's status: pending, succeeded or failed.
// @fn 0x00445760 void(ecx)
extern "C" void cAI_ControllerCoverSeek_UpdateEntity_00445760(cAI_ControllerCoverSeek* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) != 0 || cAI_ControllerCoverSeek_StartIfPending_0045A130(self) != 0 ||
        aAI_Controller_HandleTaskSucceeded_007C1580(self) != 0 || aAI_Controller_HandleTaskFailed_007BEF60(self) != 0) {
        return;
    }
    aAI_Controller_GetCurrentStatus_00445890(self);  // result not used
}

// Updates every member, then calls virtual function 24.
// @fn 0x004457A0 void(ecx)
extern "C" void cAI_ControllerCoverSeek_Update_004457A0(cAI_ControllerCoverSeek* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    for (self->currentSlot = 0; self->currentSlot < 16; self->currentSlot++) {
        if (self->ids[self->currentSlot] != 0) {
            cAI_ControllerCoverSeek_UpdateEntity_00445760(self);
            aAI_Controller_ReportEntityEvents_004CC990(self, self->targetId);
            updated++;
            if (updated == self->count) {
                break;
            }
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---- Following ----

// Clears the controller, unless it is in use.
// @fn 0x007BD260 void(ecx)
extern "C" void cAI_ControllerFollow_Reset_007BD260(cAI_ControllerFollow* self)
{
    if (self->initialised == 0) {
        aAI_Controller_ResetBase_0043C7F0(self);
        self->targetId = 0;
        self->moveSpeed = 0;
    }
}
