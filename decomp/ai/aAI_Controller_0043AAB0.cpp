// Which line an AI entity says (AISpeech_t picks variants by health and claims one of the four
// speech slots), and the base of the AI controllers, aAI_Controller: the per-slot flags, tasks and
// timers of up to 16 entities, and the commands and event reports it sends for them.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AISpeechSlot_t.h"
#include "mh2/classes/AISpeech_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    NUM_CONTROLLER_SLOTS = 16,
    NUM_SPEECH_SLOTS = 4,
    PRIORITY_NONE = 9,
    REACTION_NONE = 7,
    GESTURE_CLEAR = 8,
    COMMAND_ANIM = 0x0E,
    ALERT_LEVEL_FULL = 100,
    WEAPON_SOUND_0B = 0x0B,
    WEAPON_SOUND_0C = 0x0C,
};

// Which attack token the current entity holds.
enum AttackTokenClass {
    TOKEN_1 = 0,
    TOKEN_2 = 1,
    TOKEN_3 = 2,
    TOKEN_4 = 3,
    TOKEN_5 = 4,
    TOKEN_NONE = 5,
};

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_Config_0063D180[];  // neo::PathSearch::Config

extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern AISpeechSlot_t g_AiSpeechSlots_006E7A60[NUM_SPEECH_SLOTS];
extern int32_t g_AiSpeechSlotsReady_006E7AA0;
extern uint32_t g_AiFrameCounter_0075F71C;
extern CAutoPed* g_Token4Owner_006EADF0;
extern cAI_UniqueIdManager_t g_AiUniqueIdManager_006E7250;
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiSoundManager_006E4B28[];

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0043A7F0 eax(ecx)
int32_t AISpeech_t_IsHealthLow_0043A7F0(AISpeech_t* self);
// @abi 0x007B8F50 eax(ecx)
int32_t AISpeech_t_PickSpeech0C_007B8F50(AISpeech_t* self);
// @abi 0x0043A7A0 eax()
word_t PickSpeechFixed14_0043A7A0();
// @abi 0x007B8E40 eax(ecx)
int32_t AISpeech_t_PickSpeech1DVariant_007B8E40(AISpeech_t* self);
// @abi 0x0043A870 void(ecx)
void AISpeech_t_Shutdown_0043A870(AISpeech_t* self);
// @abi 0x007B8F00 void(ecx)
void AISpeech_t_ResetAllSlots_007B8F00(AISpeech_t* self);
// @abi 0x0043AA00 void(ecx)
void AISpeech_t_Reset_0043AA00(AISpeech_t* self);
// @abi 0x0043A240 void(ecx)
void AISpeech_t_CacheEntity_0043A240(AISpeech_t* self);
// @abi 0x004555C0 eax(s0)
int32_t AISpeech_t_CanClaimSlot_004555C0(int32_t priority);
// @abi 0x0043A9A0 eax(ecx,s0)
int32_t AISpeech_t_IsSpeechDuplicate_0043A9A0(AISpeech_t* self, int32_t entityId);
// @abi 0x004A4D90 al()
uint8_t AISpeech_t_FindFreeOrLowestSlot_004A4D90();
// @abi 0x007B8C90 void(ecx,s0)
void AISpeech_t_InterruptSlotsOfEntity_007B8C90(AISpeech_t* self, int32_t entityId);
// @abi 0x0043AC80 void(ecx)
void AISpeech_t_UpdateSpeech_0043AC80(AISpeech_t* self);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x0051D850 void(ecx,s0:b)
void CAutoPed_RaiseAlertLevelByte_0051D850(CAutoPed* self, uint8_t level);

// @abi 0x00440D90 void(ecx,s0:b)
void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t slot);
// @abi 0x00440DB0 al(ecx,s0)
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440030 void(ecx,s0:b)
void aAI_Coordinator_SetSlotSignal_00440030(aAI_Coordinator* self, uint8_t slot);
// @abi 0x0043B710 void(ecx,s0:b)
void aAI_Controller_ClearPendingTaskId_0043B710(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B7C0 void(ecx,s0:b)
void aAI_Controller_ClearReactionTaskId_0043B7C0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B7E0 eax(ecx,s0:b)
word_t aAI_Controller_HasReactionTask_0043B7E0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B890 void(ecx,s0:b)
void aAI_Controller_ClearSlotTimer1C_0043B890(aAI_Controller* self, uint8_t slot);
// @abi 0x0043BBF0 void(ecx,s0:b)
void aAI_Controller_RemoveCommand_0043BBF0(aAI_Controller* self, uint8_t index);

// @abi 0x0043AF00 eax(ecx,s0)
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(cAI_UniqueIdManager_t* self, int32_t id);
// @abi 0x00435350 void(ecx,s0)
void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(cAI_UniqueIdManager_t* self, int32_t id);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);

// @abi 0x004204F0 eax(ecx)
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x00420570 eax(ecx)
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x00420530 eax(ecx)
int32_t AIEntity_t_IsHeldWeaponLightOn_00420530(AIEntity_t* self);
// @abi 0x004041B3 eax(ecx)
uint32_t GetLinkedFlag1_004041B3(void* self);
// @abi 0x00401A2C eax(ecx)
uint32_t IsWithinThreeFrames_00401A2C(void* self);
// @abi 0x0041EFB3 eax(ecx)
int32_t AIEntity_t_IsFrame1B4Recent_0041EFB3(AIEntity_t* self);
// @abi 0x00431513 eax(ecx)
int32_t AIEntity_t_IsFrame1B8Recent_00431513(AIEntity_t* self);
// @abi 0x007ADFA0 void(ecx,s0,s1)
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);

// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x0042C222 eax(ecx,s0)
void* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, void* aiEntity);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
// @abi 0x00433C80 void(ecx,s0,s1,s2,s3:b)
void cAI_Manager_t_SetGesture_00433C80(void* self, int32_t entityId, int32_t taskId, int32_t type, uint8_t nextType);

// @abi 0x0041BEE0 eax()
AITask_t* modAI_Memory_NewTask_0041BEE0();
// @abi 0x0041D390 void(ecx)
void AITask_t_Init_0041D390(AITask_t* self);
// @abi 0x0041D300 eax(ecx)
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);
// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);

// @abi 0x0041BF60 eax()
AISpeechRequest_t* modAI_Memory_NewSpeechRequest_0041BF60();
// @abi 0x00426250 void(ecx)
void AISpeechRequest_t_Init_00426250(AISpeechRequest_t* self);
// @abi 0x00425F20 void(ecx,s0,s1)
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, word_t speakerId, word_t priority);
// The setter of field 7C; the original shares its code with CEScriptManager.
// @abi 0x005DF380 eax(ecx,s0)
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, word_t speechType);
// @abi 0x00426070 void(ecx,s0)
void AISpeechRequest_t_AddTask_00426070(AISpeechRequest_t* self, word_t task);
// @abi 0x004260C0 void(ecx,s0)
void AISpeechRequest_t_AddListener_004260C0(AISpeechRequest_t* self, word_t listenerId);
// @abi 0x00426020 void(ecx,s0)
void AISpeechRequest_t_SetParams_00426020(AISpeechRequest_t* self, word_t params);

// @abi 0x00480B30 eax()
CAutoPed* CPedActGunCoverCombat_GetToken1Owner_00480B30();
// @abi 0x00480B70 eax()
CAutoPed* CPedActGunCoverCombat_GetToken2Owner_00480B70();
// @abi 0x00480AF0 eax()
CAutoPed* CPedActGunCoverCombat_GetToken3Owner_00480AF0();
// @abi 0x00480BB0 eax()
CAutoPed* CPedActGunCoverCombat_GetToken5Owner_00480BB0();
}

// Speech variants: a hurt speaker uses another line ------------------------------------------------

// @fn 0x0043AAB0 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech0CHealth_0043AAB0(AISpeech_t* self)
{
    return AISpeech_t_IsHealthLow_0043A7F0(self) ? 0x28 : 0x0C;
}

// @fn 0x0043AAC0 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech0D_0043AAC0(AISpeech_t* self)
{
    return AISpeech_t_IsHealthLow_0043A7F0(self) ? 0x29 : 0x0D;
}

// @fn 0x0043AAD0 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech0E_0043AAD0(AISpeech_t* self)
{
    return AISpeech_t_IsHealthLow_0043A7F0(self) ? 0x29 : 0x0E;
}

// @fn 0x0043AAE0 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech12_0043AAE0(AISpeech_t* self)
{
    return AISpeech_t_IsHealthLow_0043A7F0(self) ? 0x36 : 0x12;
}

// @fn 0x0043AAF0 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech13_0043AAF0(AISpeech_t* self)
{
    return AISpeech_t_IsHealthLow_0043A7F0(self) ? 0x36 : 0x13;
}

// @fn 0x0043AB00 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech1B_0043AB00(AISpeech_t* self)
{
    return AISpeech_t_IsHealthLow_0043A7F0(self) ? 0x28 : 0x1B;
}

// Swaps a requested speech id for the variant to play; ids without variants stay as they are.
// @fn 0x0043AE50 eax(ecx,s0)
extern "C" int32_t ChooseSpeechVariant_0043AE50(AISpeech_t* self, int32_t speechId)
{
    switch (speechId) {
    case 0x0C:
        return AISpeech_t_PickSpeech0CHealth_0043AAB0(self);
    case 0x0D:
        return AISpeech_t_PickSpeech0D_0043AAC0(self);
    case 0x0E:
        return AISpeech_t_PickSpeech0E_0043AAD0(self);
    case 0x12:
        return AISpeech_t_PickSpeech12_0043AAE0(self);
    case 0x13:
        return AISpeech_t_PickSpeech13_0043AAF0(self);
    case 0x14:
        return (int32_t)PickSpeechFixed14_0043A7A0();
    case 0x1A:
        return AISpeech_t_PickSpeech0C_007B8F50(self);
    case 0x1B:
        return AISpeech_t_PickSpeech1B_0043AB00(self);
    case 0x1D:
        return AISpeech_t_PickSpeech1DVariant_007B8E40(self);
    default:
        return speechId;
    }
}

// AISpeech_t ---------------------------------------------------------------------------------------

// @fn 0x0043AB40 void(ecx)
extern "C" void AISpeech_t_ShutdownIfInitialised_0043AB40(AISpeech_t* self)
{
    if (self->initialised) {
        AISpeech_t_Shutdown_0043A870(self);
    }
}

// Ties the speech state to an AI entity. The first one ever also empties the shared speech slots.
// @fn 0x004309B0 void(ecx,s0)
extern "C" void AISpeech_t_Initialise_004309B0(AISpeech_t* self, AIEntity_t* aiEntity)
{
    if (!g_AiSpeechSlotsReady_006E7AA0) {
        AISpeech_t_ResetAllSlots_007B8F00(self);
    }
    AISpeech_t_Reset_0043AA00(self);
    self->aiEntity = aiEntity;
    AISpeech_t_CacheEntity_0043A240(self);
    self->initialised = 1;
}

// Takes one of the shared speech slots for the entity, cutting off whoever holds it.
// Returns 0 when no slot may be taken or the same kind of line is already being said.
// @fn 0x007B8FA0 eax(ecx,s0,s1)
extern "C" int32_t AISpeech_t_ClaimSlot_007B8FA0(AISpeech_t* self, int32_t entityId, int32_t priority)
{
    if (entityId == 0) {
        return 0;
    }
    if (priority == PRIORITY_NONE || !AISpeech_t_CanClaimSlot_004555C0(priority)
        || AISpeech_t_IsSpeechDuplicate_0043A9A0(self, entityId)) {
        return 0;
    }

    AISpeechSlot_t* slot = &g_AiSpeechSlots_006E7A60[AISpeech_t_FindFreeOrLowestSlot_004A4D90()];
    if (slot->entityId != 0) {
        AISpeech_t_InterruptSlotsOfEntity_007B8C90(self, slot->entityId);
    }
    uint32_t now = g_AiFrameCounter_0075F71C;
    slot->entityId = entityId;
    slot->priority = priority;
    slot->soundId = self->soundId;
    slot->startFrame = now;
    return 1;
}

// Advances the speech; a speaker whose handle +264 is finished while it talks becomes fully alert.
// @fn 0x0043BD80 void(ecx)
extern "C" void AISpeech_t_Update_0043BD80(AISpeech_t* self)
{
    if (!self->active) {
        return;
    }
    AISpeech_t_UpdateSpeech_0043AC80(self);
    if (self->talking && !self->finished) {
        if (HandleIsFinished_004BE4D0(AT(uint32_t, self->speaker, 0x264))) {
            CAutoPed_RaiseAlertLevelByte_0051D850((CAutoPed*)self->entity, ALERT_LEVEL_FULL);
        }
    }
}

// Entity id array ----------------------------------------------------------------------------------

// @fn 0x0043B490 eax(ecx,s0:b)
extern "C" aAI_EntityIDArray* aAI_EntityIDArray_ScalarDeletingDestructor_0043B490(aAI_EntityIDArray* self, uint8_t flags)
{
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0043B4B0 eax(ecx,s0:b)
extern "C" void* Config_ScalarDeletingDestructor_0043B4B0(void* self, uint8_t flags)
{
    AT(void*, self, 0) = vt_Config_0063D180;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0043B4D0 eax(ecx)
extern "C" int32_t aAI_EntityIDArray_HasEntities_0043B4D0(aAI_EntityIDArray* self)
{
    return self->count != 0;
}

// Controller slots ---------------------------------------------------------------------------------

// @fn 0x0043B520 void(ecx,s0)
extern "C" void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType)
{
    if (reactionType != REACTION_NONE) {
        self->reactionType = reactionType;
    }
}

// Forgets the entity of every slot and lets the derived controller reset its own slot data.
// @fn 0x0043B540 void(ecx)
extern "C" void aAI_Controller_ResetAllSlots_0043B540(aAI_Controller* self)
{
    for (uint8_t slot = 0; slot < NUM_CONTROLLER_SLOTS; slot++) {
        aAI_EntityIDArray_ClearId_00440D90(self, slot);
        CallThis<void>(VFUNC(self, 0x10), self, slot);
    }
}

// @fn 0x0043B650 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotFlag08_0043B650(aAI_Controller* self, uint8_t slot, uint32_t value)
{
    uint32_t& flag = self->slots[slot].flag08;
    if (value && !flag) {
        self->numSlotFlag08++;
    } else if (!value && flag) {
        self->numSlotFlag08--;
    }
    flag = value;
}

// @fn 0x0043B6A0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_SetSlotFlag0C_0043B6A0(aAI_Controller* self, uint8_t slot, uint32_t value)
{
    uint32_t& flag = self->slots[slot].hasGunFlag;
    if (value && !flag) {
        self->numSlotFlag0C++;
    } else if (!value && flag) {
        self->numSlotFlag0C--;
    }
    flag = value;
}

// True once, when the slot's pending task has finished.
// @fn 0x004B3190 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_ConsumePendingTaskDone_004B3190(aAI_Controller* self, uint8_t slot)
{
    int32_t taskId = self->slots[slot].pendingTaskId;
    if (!cAI_UniqueIdManager_t_IsFinished_0043AF00(&g_AiUniqueIdManager_006E7250, taskId)) {
        return 0;
    }
    cAI_UniqueIdManager_t_RemoveFinishedId_00435350(&g_AiUniqueIdManager_006E7250, taskId);
    aAI_Controller_ClearPendingTaskId_0043B710(self, slot);
    return 1;
}

// True once, when the slot's reaction task has finished.
// @fn 0x00451540 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_ConsumeReactionDone_00451540(aAI_Controller* self, uint8_t slot)
{
    int32_t taskId = self->slots[slot].reactionTaskId;
    if (!cAI_UniqueIdManager_t_IsFinished_0043AF00(&g_AiUniqueIdManager_006E7250, taskId)) {
        return 0;
    }
    cAI_UniqueIdManager_t_RemoveFinishedId_00435350(&g_AiUniqueIdManager_006E7250, taskId);
    aAI_Controller_ClearReactionTaskId_0043B7C0(self, slot);
    return 1;
}

// Sets the slot's timer to three seconds from now.
// @fn 0x004BDFD0 void(ecx,s0:b)
extern "C" void aAI_Controller_StartSlotTimer1C_004BDFD0(aAI_Controller* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->slots[slot].timer1C = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(3);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True once, when the slot's timer was set and has run out.
// @fn 0x004133C0 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_ConsumeSlotTimer1C_004133C0(aAI_Controller* self, uint8_t slot)
{
    uint32_t& expiry = self->slots[slot].timer1C;
    if (expiry == 0) {
        return 0;
    }
    int32_t expired = 0;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(expiry)) {
        aAI_Controller_ClearSlotTimer1C_0043B890(self, slot);
        expired = 1;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return expired;
}

// @fn 0x004101AE eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_GetSlotValue20_004101AE(aAI_Controller* self, uint8_t slot)
{
    return AT(int32_t, &self->slots[slot], 0x20);
}

// True once, when the slot's notice timer was set and has run out.
// @fn 0x0043B950 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_ConsumeNoticeTimer_0043B950(aAI_Controller* self, uint8_t slot)
{
    uint32_t& noticeTimer = self->slots[slot].noticeTimer;
    uint32_t expiry = noticeTimer;
    if (expiry == 0) {
        return 0;
    }
    int32_t expired = 0;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(expiry)) {
        noticeTimer = 0;
        expired = 1;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return expired;
}

// Raises the signal of the slot this entity has in the coordinator (its slots differ from ours).
// @fn 0x0043BA50 void(ecx,s0:b)
extern "C" void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    aAI_Coordinator* coordinator = self->coordinator;
    uint8_t coordinatorSlot = aAI_EntityIDArray_FindSlot_00440DB0((aAI_EntityIDArray*)coordinator, entityId);
    aAI_Coordinator_SetSlotSignal_00440030(coordinator, coordinatorSlot);
}

// Is the entity with this AI id holding a weapon?
// @fn 0x00402080 eax(s0)
extern "C" int32_t CallEntityQuery24_00402080(int32_t entityId)
{
    return AIEntity_t_IsHoldingWeapon_004204F0(g_AiEntities_006E5B74[entityId]);
}

// Is the controller's target (virtual 0x20) dead? Unknown targets count as alive.
// @fn 0x0043BA90 eax(ecx)
extern "C" int32_t aAI_Controller_IsTargetDead_0043BA90(aAI_Controller* self)
{
    int32_t targetId = CallThis<int32_t>(VFUNC(self, 0x20), self);
    if (IsPlayerIdentifier_0040FAA2(targetId)) {
        CAutoPed* player = g_AiPeds_006E5A70[targetId];
        return player && player->health <= 0.0f;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[targetId];
    return target ? target->isDead : 0;
}

// Commands -----------------------------------------------------------------------------------------

// The original does not check for a failed allocation, here and in AllocSpeechRequest.
// @fn 0x004639A0 eax()
extern "C" AITask_t* AllocTask_004639A0()
{
    AITask_t* task = modAI_Memory_NewTask_0041BEE0();
    AITask_t_Init_0041D390(task);
    return task;
}

// @fn 0x004902B0 eax()
extern "C" AISpeechRequest_t* AllocSpeechRequest_004902B0()
{
    AISpeechRequest_t* request = modAI_Memory_NewSpeechRequest_0041BF60();
    AISpeechRequest_t_Init_00426250(request);
    return request;
}

// Packs all queued commands into one request from the leader to the entities they are meant for.
// @fn 0x0043BC10 void(ecx)
extern "C" void aAI_Controller_FlushCommands_0043BC10(aAI_Controller* self)
{
    if (self->numQueuedCommands == 0) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    // Field +464 is used as an AI entity here, not as a pack.
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, ((AIEntity_t*)self->pack)->id, 7);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);

    uint8_t numCommands = self->numQueuedCommands;
    for (uint8_t i = 0; i < numCommands; i++) {
        AITask_t* task = (AITask_t*)self->queuedCommands[i];
        AISpeechRequest_t_AddTask_00426070(request, (word_t)task);
        AISpeechRequest_t_AddListener_004260C0(request, AITask_t_GetTargetId_0041D300(task));
        aAI_Controller_RemoveCommand_0043BBF0(self, i);
    }
    AIEntity_t_QueueSpeechRequest_007ADFA0((AIEntity_t*)self->pack, request, 0);
}

// Makes an entity play an animation of the given purpose together with a phrase.
// @fn 0x007B91B0 void(ecx,s0,s1,s2)
extern "C" void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t speakerId, int32_t animPurpose, int32_t phrase)
{
    (void)self;
    AITaskParams_t* params = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(params, animPurpose);
    AITaskParams_t_SetAnimWaitMode_004278B0(params, 1);
    AITaskParams_t_SetPhrase_0044895C(params, phrase);
    AITaskParams_t_SetDuration_00427C80(params, 0);

    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, speakerId, 6);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, (word_t)params);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[speakerId], request, 0);
}

// Entity state -------------------------------------------------------------------------------------

// Is the entity in this slot holding a gun?
// @fn 0x007B9720 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_CallEntityQuery3C_007B9720(aAI_Controller* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (!entity) {
        return 0;
    }
    return AIEntity_t_IsHoldingGun_00420570(entity);
}

// Is the rest of the entity's path short enough to count as arrived?
// @fn 0x0043BFC0 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_IsPathNearlyDone_0043BFC0(aAI_Controller* self, uint8_t slot)
{
    CNavigation* navigation = (CNavigation*)g_AiPeds_006E5A70[self->ids[slot]]->navigation;
    float limit = self->useHighLimit ? 1.5f : 5.0f;  // the field's name is the wrong way round
    return navigation->pathLength <= limit;
}

// The default delay, distance, angle and chance of noticing something, for each kind of notice.
// @fn 0x0043C040 void(ecx)
extern "C" void aAI_Controller_InitNoticeRanges_0043C040(aAI_Controller* self)
{
    AINoticeRange_t* range = self->noticeRanges;

    range[0].delaySeconds = 3;
    range[0].maxDistance = 9.0f;
    range[0].maxAngle = 30.0f;
    range[0].chance = 0;

    range[1].delaySeconds = 3;
    range[1].maxDistance = 16.0f;
    range[1].maxAngle = 25.0f;
    range[1].chance = 0;

    range[2].delaySeconds = -4;
    range[2].maxDistance = 25.0f;
    range[2].maxAngle = 50.0f;
    range[2].chance = 0;

    range[3].delaySeconds = 1;
    range[3].maxDistance = 25.0f;
    range[3].maxAngle = 50.0f;
    range[3].chance = 100;

    range[4].delaySeconds = 10;
    range[4].maxDistance = 25.0f;
    range[4].maxAngle = 25.0f;
    range[4].chance = 100;
}

static void TriggerWeaponSound(int32_t sound, AIEntity_t* entity, int32_t targetId)
{
    CAutoPed* ped = (CAutoPed*)cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, entity);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, sound, ped, targetId);
}

// @fn 0x0043C0F0 void(s0,s1)
extern "C" void aAI_Controller_ReportEvent420670_0043C0F0(AIEntity_t* entity, int32_t targetId)
{
    if (IsWithinThreeFrames_00401A2C(entity)) {
        TriggerWeaponSound(WEAPON_SOUND_0B, entity, targetId);
    }
}

// @fn 0x007B9760 void(s0,s1)
extern "C" void aAI_Controller_ReportEvent420690_007B9760(AIEntity_t* entity, int32_t targetId)
{
    if (AIEntity_t_IsFrame1B4Recent_0041EFB3(entity)) {
        TriggerWeaponSound(WEAPON_SOUND_0C, entity, targetId);
    }
}

// @fn 0x00469A50 void(s0,s1)
extern "C" void aAI_Controller_ReportEvent4206B0_00469A50(AIEntity_t* entity, int32_t targetId)
{
    if (AIEntity_t_IsFrame1B8Recent_00431513(entity)) {
        TriggerWeaponSound(WEAPON_SOUND_0C, entity, targetId);
    }
}

// Sets both slot flags when the light of the entity's held weapon is on, and clears both when neither
// test passes. When only the second test (a flag bit of the linked object) passes, flag 0C keeps its old value.
// @fn 0x007B97C0 void(ecx,s0:b)
extern "C" void aAI_Controller_RefreshSlotFlags_007B97C0(aAI_Controller* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (AIEntity_t_IsHeldWeaponLightOn_00420530(entity)) {
        aAI_Controller_SetSlotFlag08_0043B650(self, slot, 1);
        aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 1);
    } else if (GetLinkedFlag1_004041B3(entity)) {
        aAI_Controller_SetSlotFlag08_0043B650(self, slot, 1);
    } else {
        aAI_Controller_SetSlotFlag08_0043B650(self, slot, 0);
        aAI_Controller_SetSlotFlag0C_0043B6A0(self, slot, 0);
    }
}

// Drops the slot's reaction task and clears the entity's gesture.
// @fn 0x007B98D0 void(ecx,s0:b)
extern "C" void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot)
{
    if (aAI_Controller_HasReactionTask_0043B7E0(self, slot)) {
        aAI_Controller_ClearReactionTaskId_0043B7C0(self, slot);
        cAI_Manager_t_SetGesture_00433C80(g_AiManager_006E5F78, self->ids[slot], 0, GESTURE_CLEAR, GESTURE_CLEAR);
    }
}

// Which attack token does the entity of the current slot hold?
// @fn 0x007B9940 eax(ecx)
extern "C" int32_t aAI_Controller_ClassifyCurrentEntity_007B9940(aAI_Controller* self)
{
    int32_t entityId = self->ids[self->currentSlot];
    if (entityId == 0) {
        return TOKEN_NONE;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return TOKEN_NONE;
    }
    if (CPedActGunCoverCombat_GetToken1Owner_00480B30() == ped) {
        return TOKEN_1;
    }
    if (CPedActGunCoverCombat_GetToken2Owner_00480B70() == ped) {
        return TOKEN_2;
    }
    if (CPedActGunCoverCombat_GetToken3Owner_00480AF0() == ped) {
        return TOKEN_3;
    }
    if (g_Token4Owner_006EADF0 == ped) {
        return TOKEN_4;
    }
    return CPedActGunCoverCombat_GetToken5Owner_00480BB0() == ped ? TOKEN_5 : TOKEN_NONE;
}
