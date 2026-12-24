// The animation and speech tasks an AI entity performs, and AISpeech_t: what one AI entity is
// saying. Only four AI entities can speak at once; they share the slots in g_AiSpeechSlots.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechSlot_t.h"
#include "mh2/classes/AISpeech_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/aAI_PerformTask.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cAudioManager.h"

enum {
    NUM_SPEECH_SLOTS = 4,
    PRIORITY_NONE = 9,
    SPEECH_NONE = 100,
    TASK_TYPE_AUDIO = 2,
};

extern "C" {
extern uint8_t vt_aAI_PerformTask_0063CEA4[];
extern uint8_t vt_cAI_PerformTaskAnim_0063CF20[];
extern uint8_t vt_cAI_PerformTaskAudio_0063CF4C[];

extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern AISpeechSlot_t g_AiSpeechSlots_006E7A60[NUM_SPEECH_SLOTS];
extern int32_t g_AiSpeechSlotsReady_006E7AA0;
extern uint8_t g_AudioManager_006EE908[];
extern CTextOverlay g_SubtitleOverlay_006C07B8;

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();

// @abi 0x00436CC0 void(ecx)
void cAI_AnimPlayer_t_Shutdown_00436CC0(cAI_AnimPlayer_t* self);
// @abi 0x00437450 eax(ecx,s0)
int32_t cAI_AnimPlayer_t_Play_00437450(cAI_AnimPlayer_t* self, AITaskParams_t* instruction);
// @abi 0x007B6BF0 eax(ecx)
int32_t cAI_AnimPlayer_t_Update_007B6BF0(cAI_AnimPlayer_t* self);
// @abi 0x00458A90 void(s0)
void DeleteAIAnimPlayer_00458A90(cAI_AnimPlayer_t* player);
// @abi 0x007B8B30 void(ecx)
void cAI_PerformTaskAnim_CreatePerformer_007B8B30(cAI_PerformTaskAnim* self);

// @abi 0x004354F0 eax(ecx)
word_t aAI_PerformTask_FailTask_004354F0(aAI_PerformTask* self);
// @abi 0x00435510 void(ecx)
void aAI_PerformTask_Reset_00435510(aAI_PerformTask* self);
// @abi 0x007B8190 void(ecx,s0)
void cAI_PerformTaskQueue_t_OnTaskFailed_007B8190(cAI_PerformTaskQueue_t* self, int32_t entryId);
// @abi 0x007B8060 void(ecx,s0)
void cAI_PerformTaskQueue_t_SetEntryDone_007B8060(cAI_PerformTaskQueue_t* self, int32_t entryId);
// @abi 0x00436710 eax()
word_t CountAndReturnZero_00436710();
// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();

// @abi 0x0041C4E0 eax()
AISpeech_t* CreateAISpeech_0041C4E0();
// @abi 0x0044C780 void(s0)
void DeleteAISpeech_0044C780(AISpeech_t* speech);
// @abi 0x004309B0 void(ecx,s0)
void AISpeech_t_Initialise_004309B0(AISpeech_t* self, AIEntity_t* aiEntity);
// @abi 0x0043A870 void(ecx)
void AISpeech_t_Shutdown_0043A870(AISpeech_t* self);
// @abi 0x0043BD80 void(ecx)
void AISpeech_t_Update_0043BD80(AISpeech_t* self);
// @abi 0x0043AF30 eax(ecx,s0)
int32_t AISpeech_t_PlaySpeech_0043AF30(AISpeech_t* self, AITaskParams_t* instruction);
// @abi 0x0043A780 void(ecx)
void AISpeech_t_ClearTalkFlags_0043A780(AISpeech_t* self);
// @abi 0x0041E0D3 eax(ecx)
int32_t HasPositiveCount_0041E0D3(AISpeech_t* self);
// @abi 0x00420990 void(ecx)
void AIEntity_t_StopAllPerforming_00420990(AIEntity_t* self);
// @abi 0x00474070 eax(ecx)
int32_t PedCondition_t_GetHealthPercent_00474070(PedCondition_t* self);

// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x004C5810 void(s0)
void cDMAudio_RequestStopSpeech_004C5810(word_t soundEntityId);
// @abi 0x007D3710 eax(ecx,s0)
int32_t cAudioManager_HasNumberedSpeechBank_007D3710(cAudioManager* self, void* speaker);
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
}

// Set while the task's performer is busy with it.
static int32_t& TaskRunning(aAI_PerformTask* task)
{
    return AT(int32_t, task, 0x24);
}

// Animation task ----------------------------------------------------------------------------------

// @fn 0x0049C2E0 void(ecx)
extern "C" void cAI_PerformTaskAnim_DestroyPerformer_0049C2E0(cAI_PerformTaskAnim* self)
{
    if (self->performer) {
        cAI_AnimPlayer_t_Shutdown_00436CC0((cAI_AnimPlayer_t*)self->performer);
        DeleteAIAnimPlayer_00458A90((cAI_AnimPlayer_t*)self->performer);
        self->performer = nullptr;
    }
}

// Starts the animation; if it cannot play, the task fails at once.
// @fn 0x007B8B80 void(ecx,s0)
extern "C" void cAI_PerformTaskAnim_TryStart_007B8B80(cAI_PerformTaskAnim* self, AITaskParams_t* instruction)
{
    if (!cAI_AnimPlayer_t_Play_00437450((cAI_AnimPlayer_t*)self->performer, instruction)) {
        aAI_PerformTask_FailTask_004354F0(self);
        return;
    }
    TaskRunning(self) = 1;
}

// The failure test always answers 0, so an animation never fails once it has started.
// @fn 0x00439E90 eax(ecx)
extern "C" int32_t cAI_PerformTaskAnim_CheckFailed_00439E90(cAI_PerformTaskAnim* self)
{
    if (!CountAndReturnZero_00436710()) {
        return 0;
    }
    cAI_PerformTaskQueue_t_OnTaskFailed_007B8190(self->activeQueue, self->entryId);
    TaskRunning(self) = 0;
    return 1;
}

// @fn 0x00439EC0 eax(ecx)
extern "C" int32_t cAI_PerformTaskAnim_CheckSucceeded_00439EC0(cAI_PerformTaskAnim* self)
{
    if (!cAI_AnimPlayer_t_Update_007B6BF0((cAI_AnimPlayer_t*)self->performer)) {
        return 0;
    }
    cAI_PerformTaskQueue_t_SetEntryDone_007B8060(self->activeQueue, self->entryId);
    TaskRunning(self) = 0;
    return 1;
}

// The word at 4 (named owner in the header) is only ever used as an "initialised" flag.
// @fn 0x00439F20 void(ecx,s0)
extern "C" void cAI_PerformTaskAnim_Initialise_00439F20(cAI_PerformTaskAnim* self, AIEntity_t* aiEntity)
{
    CallThis<void>(VFUNC(self, 0x0), self);  // Reset
    self->owner_C = aiEntity;
    cAI_PerformTaskAnim_CreatePerformer_007B8B30(self);
    self->owner = (AIEntity_t*)(word_t)1;
}

// @fn 0x00402F00 void(ecx)
extern "C" void cAI_PerformTaskAnim_DestroyAndClear_00402F00(cAI_PerformTaskAnim* self)
{
    cAI_PerformTaskAnim_DestroyPerformer_0049C2E0(self);
    self->owner = nullptr;
}

// @fn 0x00443340 void(ecx)
extern "C" void cAI_PerformTaskAnim_Destructor_00443340(cAI_PerformTaskAnim* self)
{
    self->vtable = (void**)vt_cAI_PerformTaskAnim_0063CF20;
    if (self->owner) {
        cAI_PerformTaskAnim_DestroyAndClear_00402F00(self);
    }
    self->vtable = (void**)vt_aAI_PerformTask_0063CEA4;
}

// @fn 0x00439FB0 eax(ecx,s0:b)
extern "C" cAI_PerformTaskAnim* cAI_PerformTaskAnim_ScalarDeletingDestructor_00439FB0(cAI_PerformTaskAnim* self,
                                                                                    uint8_t flags)
{
    cAI_PerformTaskAnim_Destructor_00443340(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Speech task -------------------------------------------------------------------------------------

// @fn 0x00439FD0 void(ecx)
extern "C" void cAI_PerformTaskAudio_Update_00439FD0(cAI_PerformTaskAudio* self)
{
    if (!TaskRunning(self)) {
        return;
    }
    AISpeech_t_Update_0043BD80(self->speech);
    if (!CallThis<int32_t>(VFUNC(self, 0x8), self)) {  // CheckSucceeded
        CallThis<void>(VFUNC(self, 0x4), self);        // CheckFailed
    }
}

// Clears the task, but only while it is not initialised.
// @fn 0x004B0360 void(ecx)
extern "C" void cAI_PerformTaskAudio_Reset_004B0360(cAI_PerformTaskAudio* self)
{
    if (self->owner) {
        return;
    }
    aAI_PerformTask_Reset_00435510(self);
    self->taskType = TASK_TYPE_AUDIO;
    TaskRunning(self) = 0;
    self->speech = nullptr;
}

// @fn 0x007B8BE0 void(ecx)
extern "C" void cAI_PerformTaskAudio_CreatePerformer_007B8BE0(cAI_PerformTaskAudio* self)
{
    self->speech = CreateAISpeech_0041C4E0();
    AISpeech_t_Initialise_004309B0(self->speech, self->owner_C);
}

// @fn 0x004699C0 void(ecx)
extern "C" void cAI_PerformTaskAudio_DestroyPerformer_004699C0(cAI_PerformTaskAudio* self)
{
    if (self->speech) {
        AISpeech_t_Shutdown_0043A870(self->speech);
        DeleteAISpeech_0044C780(self->speech);
        self->speech = nullptr;
    }
}

// Starts the speech; if it cannot be said, the task fails at once.
// @fn 0x004698A0 void(ecx,s0)
extern "C" void cAI_PerformTaskAudio_TryStart_004698A0(cAI_PerformTaskAudio* self, AITaskParams_t* instruction)
{
    if (!AISpeech_t_PlaySpeech_0043AF30(self->speech, instruction)) {
        aAI_PerformTask_FailTask_004354F0(self);
        return;
    }
    TaskRunning(self) = 1;
}

// The failure test always answers 0, so a speech never fails once it has started.
// @fn 0x0043A0E0 eax(ecx)
extern "C" int32_t cAI_PerformTaskAudio_CheckFailed_0043A0E0(cAI_PerformTaskAudio* self)
{
    if (!ReturnZero_004E08D0()) {
        return 0;
    }
    cAI_PerformTaskQueue_t_OnTaskFailed_007B8190(self->activeQueue, self->entryId);
    TaskRunning(self) = 0;
    return 1;
}

extern "C" int32_t AISpeech_t_ConsumeFinished_007B8E90(AISpeech_t* self);

// @fn 0x0043A110 eax(ecx)
extern "C" int32_t cAI_PerformTaskAudio_CheckSucceeded_0043A110(cAI_PerformTaskAudio* self)
{
    if (!AISpeech_t_ConsumeFinished_007B8E90(self->speech)) {
        return 0;
    }
    cAI_PerformTaskQueue_t_SetEntryDone_007B8060(self->activeQueue, self->entryId);
    TaskRunning(self) = 0;
    return 1;
}

// @fn 0x0043A170 void(ecx,s0)
extern "C" void cAI_PerformTaskAudio_Initialise_0043A170(cAI_PerformTaskAudio* self, AIEntity_t* aiEntity)
{
    CallThis<void>(VFUNC(self, 0x0), self);  // Reset
    self->owner_C = aiEntity;
    cAI_PerformTaskAudio_CreatePerformer_007B8BE0(self);
    self->owner = (AIEntity_t*)(word_t)1;  // an "initialised" flag, as in the animation task
}

// @fn 0x00402A00 void(ecx)
extern "C" void cAI_PerformTaskAudio_DestroyAndClear_00402A00(cAI_PerformTaskAudio* self)
{
    cAI_PerformTaskAudio_DestroyPerformer_004699C0(self);
    self->owner = nullptr;
}

// @fn 0x0042E390 void(ecx)
extern "C" void cAI_PerformTaskAudio_Destructor_0042E390(cAI_PerformTaskAudio* self)
{
    self->vtable = (void**)vt_cAI_PerformTaskAudio_0063CF4C;
    if (self->owner) {
        cAI_PerformTaskAudio_DestroyAndClear_00402A00(self);
    }
    self->vtable = (void**)vt_aAI_PerformTask_0063CEA4;
}

// @fn 0x0043A200 eax(ecx,s0:b)
extern "C" cAI_PerformTaskAudio* cAI_PerformTaskAudio_ScalarDeletingDestructor_0043A200(cAI_PerformTaskAudio* self,
                                                                                      uint8_t flags)
{
    cAI_PerformTaskAudio_Destructor_0042E390(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Speech slots ------------------------------------------------------------------------------------

// @fn 0x0043A280 void(s0:b)
extern "C" void AISpeech_t_FreeSpeechSlot_0043A280(uint8_t slot)
{
    if (slot < NUM_SPEECH_SLOTS) {
        AISpeechSlot_t& entry = g_AiSpeechSlots_006E7A60[slot];
        entry.entityId = 0;
        entry.priority = PRIORITY_NONE;
        entry.soundId = SPEECH_NONE;
        entry.startFrame = 0;
    }
}

// @fn 0x007B8C30 void(ecx,s0)
extern "C" void AISpeech_t_FreeSlotsOfEntity_007B8C30(AISpeech_t* self, int32_t entityId)
{
    (void)self;
    if (!entityId) {
        return;
    }
    for (uint8_t slot = 0; slot < NUM_SPEECH_SLOTS; slot++) {
        if (g_AiSpeechSlots_006E7A60[slot].entityId == entityId) {
            AISpeech_t_FreeSpeechSlot_0043A280(slot);
        }
    }
}

// Like FreeSlotsOfEntity, but also stops whatever the entity is performing.
// @fn 0x007B8C90 void(ecx,s0)
extern "C" void AISpeech_t_InterruptSlotsOfEntity_007B8C90(AISpeech_t* self, int32_t entityId)
{
    (void)self;
    if (!entityId) {
        return;
    }
    for (uint8_t slot = 0; slot < NUM_SPEECH_SLOTS; slot++) {
        if (g_AiSpeechSlots_006E7A60[slot].entityId == entityId) {
            AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
            if (aiEntity) {
                AIEntity_t_StopAllPerforming_00420990(aiEntity);
            }
            AISpeech_t_FreeSpeechSlot_0043A280(slot);
        }
    }
}

// The first free slot; if all are taken, the one with the lowest priority, and the oldest of those.
// @fn 0x004A4D90 al()
extern "C" uint8_t AISpeech_t_FindFreeOrLowestSlot_004A4D90()
{
    uint8_t best = NUM_SPEECH_SLOTS;
    int32_t bestPriority = PRIORITY_NONE;
    for (uint8_t slot = 0; slot < NUM_SPEECH_SLOTS; slot++) {
        const AISpeechSlot_t& entry = g_AiSpeechSlots_006E7A60[slot];
        if (!entry.entityId) {
            return slot;
        }
        if (best == NUM_SPEECH_SLOTS || entry.priority < bestPriority
            || (entry.priority == bestPriority && entry.startFrame < g_AiSpeechSlots_006E7A60[best].startFrame)) {
            best = slot;
            bestPriority = entry.priority;
        }
    }
    return best;
}

// How important a speech is: 4 is the most, 0 the least, 9 means it may not take a slot.
// @fn 0x0043A410 eax(s0:w)
extern "C" int32_t AISpeech_t_GetSpeechPriority_0043A410(uint16_t soundId)
{
    switch (soundId) {
    case 0x28: case 0x38: case 0x56: case 0x57: case 0x59: case 0x5A: case 0x5B:
    case 0x5C: case 0x5D: case 0x5E: case 0x5F: case 0x60: case 0x61:
        return 4;
    case 0x2B: case 0x2C: case 0x2D: case 0x34: case 0x3D: case 0x3F:
    case 0x46: case 0x47: case 0x4B: case 0x51: case 0x52: case 0x58:
        return 3;
    case 0x27: case 0x2E: case 0x30: case 0x31: case 0x33: case 0x35:
    case 0x39: case 0x3A: case 0x3B: case 0x3C: case 0x50: case 0x55:
        return 2;
    case 0x2F: case 0x36: case 0x37: case 0x40:
        return 1;
    case 0x29: case 0x2A: case 0x32: case 0x3E: case 0x41: case 0x42:
    case 0x43: case 0x44: case 0x45: case 0x4E: case 0x53: case 0x54:
        return 0;
    default:
        return PRIORITY_NONE;
    }
}

// Speeches that are said without taking a slot.
// @fn 0x0043A4C0 eax(s0:w)
extern "C" int32_t AISpeech_t_IsPriorityExempt_0043A4C0(uint16_t soundId)
{
    switch (soundId) {
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4C:
    case 0x4F:
        return 1;
    default:
        return 0;
    }
}

static int32_t IsSpeechInAnySlot(uint16_t soundId)
{
    for (uint8_t slot = 0; slot < NUM_SPEECH_SLOTS; slot++) {
        const AISpeechSlot_t& entry = g_AiSpeechSlots_006E7A60[slot];
        if (entry.entityId && entry.soundId == soundId) {
            return 1;
        }
    }
    return 0;
}

// @fn 0x0043A5B0 eax()
extern "C" int32_t AISpeech_t_IsSpeech37Playing_0043A5B0()
{
    return IsSpeechInAnySlot(0x37);
}

// @fn 0x0043A600 eax()
extern "C" int32_t AISpeech_t_IsSpeech3FPlaying_0043A600()
{
    return IsSpeechInAnySlot(0x3F);
}

// Speech state ------------------------------------------------------------------------------------

// @fn 0x0043A650 void(ecx)
extern "C" void AISpeech_t_ClearRequest_0043A650(AISpeech_t* self)
{
    self->soundId = SPEECH_NONE;
    self->active = 0;
    self->requested = 0;
    self->started = 0;
    self->playing = 0;
    AT(uint32_t, self, 0x28) = 0;
    self->finished = 0;
    self->timeoutTime = 0;
}

// Resets the handles through which the speaker and the audio manager signal each other.
// @fn 0x007B8D20 void(ecx)
extern "C" void AISpeech_t_ClearEntitySpeechParams_007B8D20(AISpeech_t* self)
{
    if (!self->speaker) {
        return;
    }
    HandleSignal_004BE4A0(&AT(uint32_t, self->speaker, 0x248), 0);
    HandleSignal_004BE4A0(&AT(uint32_t, self->speaker, 0x24C), 0);
    HandleSignal_004BE4A0(&AT(uint32_t, self->speaker, 0x250), 0);
    HandleSignal_004BE4A0(&AT(uint32_t, self->speaker, 0x254), 0);
    HandleSignal_004BE4A0(&AT(uint32_t, self->speaker, 0x268), 0);
    AT(uint16_t, self->speaker, 0x244) = self->soundId;
}

// @fn 0x0043A700 void(ecx)
extern "C" void AISpeech_t_SetTalkFlags_0043A700(AISpeech_t* self)
{
    switch (self->soundId) {
    case 0x41:
    case 0x42:
    case 0x43:
        self->aiEntity->talkFlagA = 1;
        self->aiEntity->talkFlagB = 0;
        break;
    case 0x5A:
    case 0x5B:
    case 0x5D:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x61:
        self->aiEntity->talkFlagA = 1;
        self->aiEntity->talkFlagB = 1;
        break;
    }
}

// Returns an instruction phrase number, not a sound id: 1D, or three times out of five 1E if the
// speaker has a numbered speech bank.
// @fn 0x007B8E40 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech1DVariant_007B8E40(AISpeech_t* self)
{
    if (!cAudioManager_HasNumberedSpeechBank_007D3710((cAudioManager*)g_AudioManager_006EE908, self->speaker)) {
        return 0x1D;
    }
    return (uint32_t)Random_00401000() % 5 < 3 ? 0x1E : 0x1D;
}

// @fn 0x0043A7F0 eax(ecx)
extern "C" int32_t AISpeech_t_IsHealthLow_0043A7F0(AISpeech_t* self)
{
    int32_t entityId = self->aiEntity->id;
    if (!entityId) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return 0;
    }
    PedCondition_t* condition = (PedCondition_t*)ped->aiTimers;
    int32_t lowHealthPercent = AT(int32_t, condition, 0x40);
    return PedCondition_t_GetHealthPercent_00474070(condition) <= lowHealthPercent;
}

// Takes the subtitle off the screen if the speaker's handle at 268 is finished.
// @fn 0x0043A830 void(ecx)
extern "C" void AISpeech_t_StopVoice_0043A830(AISpeech_t* self)
{
    if (!self->speaker) {
        return;
    }
    if (HandleIsFinished_004BE4D0(AT(uint32_t, self->speaker, 0x268)) && g_SubtitleOverlay_006C07B8.isActive) {
        g_SubtitleOverlay_006C07B8.isActive = 0;
        CTextOverlay_SetPriority_0058A0E0(&g_SubtitleOverlay_006C07B8, 0);
    }
}

// Cuts the current speech off and leaves it marked as finished, so that its task completes.
// @fn 0x0043A890 void(ecx)
extern "C" void AISpeech_t_AbortSpeech_0043A890(AISpeech_t* self)
{
    if (!self->active || !HasPositiveCount_0041E0D3(self)) {
        return;
    }
    cDMAudio_RequestStopSpeech_004C5810(((CEntity*)self->entity)->soundEntityId);
    AISpeech_t_ClearTalkFlags_0043A780(self);
    AISpeech_t_ClearRequest_0043A650(self);
    AISpeech_t_ClearEntitySpeechParams_007B8D20(self);
    AISpeech_t_FreeSlotsOfEntity_007B8C30(self, self->aiEntity->id);
    self->active = 1;
    self->finished = 1;
}

// True once after a speech has finished; also makes room for the next one.
// @fn 0x007B8E90 eax(ecx)
extern "C" int32_t AISpeech_t_ConsumeFinished_007B8E90(AISpeech_t* self)
{
    if (!self->finished) {
        return 0;
    }
    AISpeech_t_ClearTalkFlags_0043A780(self);
    AISpeech_t_FreeSlotsOfEntity_007B8C30(self, self->aiEntity->id);
    AISpeech_t_ClearRequest_0043A650(self);
    return 1;
}

// @fn 0x007B8F00 void(ecx)
extern "C" void AISpeech_t_ResetAllSlots_007B8F00(AISpeech_t* self)
{
    (void)self;
    for (uint8_t slot = 0; slot < NUM_SPEECH_SLOTS; slot++) {
        AISpeech_t_FreeSpeechSlot_0043A280(slot);
    }
    g_AiSpeechSlotsReady_006E7AA0 = 1;
}

// Whether a speech of this priority gets a slot: one is free, or holds a less important speech.
// @fn 0x004555C0 eax(s0)
extern "C" int32_t AISpeech_t_CanClaimSlot_004555C0(int32_t priority)
{
    if (priority == PRIORITY_NONE) {
        return 0;
    }
    const AISpeechSlot_t& entry = g_AiSpeechSlots_006E7A60[AISpeech_t_FindFreeOrLowestSlot_004A4D90()];
    if (!entry.entityId) {
        return 1;
    }
    return priority > entry.priority;
}

// Whether someone is already saying this kind of line. Speeches 30, 31, 33 and 35 count as one kind.
// For those the original also has code that compares the byte at 26C of the two peds, but it is
// never reached: the limit of one such speech is met first.
// @fn 0x0043A9A0 eax(ecx,s0)
extern "C" int32_t AISpeech_t_IsSpeechDuplicate_0043A9A0(AISpeech_t* self, int32_t entityId)
{
    switch (self->soundId) {
    case 0x30:
    case 0x31:
    case 0x33:
    case 0x35:
        break;
    case 0x37:
        return AISpeech_t_IsSpeech37Playing_0043A5B0();
    case 0x3F:
        return AISpeech_t_IsSpeech3FPlaying_0043A600();
    default:
        return 0;
    }

    if (!entityId || !g_AiPeds_006E5A70[entityId]) {
        return 0;
    }
    for (uint8_t slot = 0; slot < NUM_SPEECH_SLOTS; slot++) {
        const AISpeechSlot_t& entry = g_AiSpeechSlots_006E7A60[slot];
        if (!entry.entityId) {
            continue;
        }
        switch (entry.soundId) {
        case 0x30:
        case 0x31:
        case 0x33:
        case 0x35:
            return 1;
        }
    }
    return 0;
}

// Clears everything, but only while it is not initialised.
// @fn 0x0043AA00 void(ecx)
extern "C" void AISpeech_t_Reset_0043AA00(AISpeech_t* self)
{
    if (self->initialised) {
        return;
    }
    self->aiEntity = nullptr;
    self->entity = nullptr;
    self->speaker = nullptr;
    AISpeech_t_ClearRequest_0043A650(self);
}

// Returns a phrase number like the function for 1D: 36 when badly hurt, otherwise 0C one time in three, else 1A.
// @fn 0x007B8F50 eax(ecx)
extern "C" int32_t AISpeech_t_PickSpeech0C_007B8F50(AISpeech_t* self)
{
    if (AISpeech_t_IsHealthLow_0043A7F0(self)) {
        return 0x36;
    }
    return (uint32_t)Random_00401000() % 3 != 0 ? 0x1A : 0x0C;
}
