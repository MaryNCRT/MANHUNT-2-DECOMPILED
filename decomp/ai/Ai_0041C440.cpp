// The AI's object factory (methods of modAI_Memory, which never use their `this`) and the
// aAI_CommsInstructions list: the steps of a scripted line of hunter speech.
//
// Create* allocates and constructs one object, or returns null when out of memory. Delete* accepts
// null, shuts the object down and frees it. The Delete* functions differ only in the shutdown call.
#include "mh2/types.h"
#include "mh2/classes/AICommsInstruction_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AISpeech_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiObjectiveSlot_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/AiSenses_t.h"
#include "mh2/classes/AiSubpackMember_t.h"
#include "mh2/classes/AiVisionRecord_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/aAI_CommsInstructions.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cAI_Subpack.h"

enum {
    SUBPACK_MEMBERS = 16,
    SUBPACK_OBJECTIVES = 20,
    VISION_RECORDS = 32,
};

// AICommsInstruction_t::type
enum {
    COMMS_SAY_NAME = 4,
    COMMS_NONE = 6,
};

// Defaults of a new instruction, all meaning "none" or "not set".
enum {
    ANIM_PURPOSE_NONE = 0x22,
    ANIM_WAIT_MODE_DEFAULT = 3,
    NAME_KIND_NONE = 2,
    PHRASE_NONE = 0x45,
};

// AITaskParams_t::type
enum {
    TASK_ANIM = 0x0E,
    TASK_PHRASE = 0x0F,
};

enum { PHRASE_SERVANT_NAME = 7 };

extern "C" {
extern uint8_t vt_cAI_PerformTaskAudio_0063CF4C[];
extern uint8_t vt_cAI_Subpack_0063DCE4[];
extern uint8_t vt_CGraphPath_0063BC8C[];
extern uint8_t vt_aAI_CommsInstructions_0063BDB4[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// Constructors and resets
// @abi 0x00435530 eax(ecx)
aAI_PerformTask* aAI_PerformTask_Construct_00435530(aAI_PerformTask* self);
// @abi 0x004B0360 void(ecx)
void cAI_PerformTaskAudio_Reset_004B0360(cAI_PerformTaskAudio* self);
// @abi 0x00438700 void(ecx)
void cAI_PerformTaskQueue_t_Construct_00438700(cAI_PerformTaskQueue_t* self);
// @abi 0x004390C0 void(ecx)
void cAI_PerformManager_t_Reset_004390C0(cAI_PerformManager_t* self);
// @abi 0x0046C670 void(ecx)
void AiKnownTarget_t_ResetFields_0046C670(AiKnownTarget_t* self);
// @abi 0x0046D360 void(ecx)
void AiSenses_t_ResetFields_0046D360(AiSenses_t* self);
// @abi 0x0043AA00 void(ecx)
void AISpeech_t_Reset_0043AA00(AISpeech_t* self);
// @abi 0x00402D80 eax(ecx)
aAI_EntityIDArray* aAI_EntityIDArray_Constructor_00402D80(aAI_EntityIDArray* self);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00468DD0 void(ecx)
void cAI_Subpack_ResetFields_00468DD0(cAI_Subpack* self);
// @abi 0x00427170 eax(ecx)
AIContactInfo_t* AIContactInfo_t_AIContactInfo_t_00427170(AIContactInfo_t* self);
// @abi 0x00428570 void(ecx)
void AITaskParams_t_Reset_00428570(AITaskParams_t* self);
// @abi 0x0046D5C0 void(ecx)
void AiVision_t_ResetFields_0046D5C0(AiVision_t* self);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);

// Shutdowns
// @abi 0x00415D60 void(ecx)
void AiSearchSpot_t_Term_00415D60(AiSearchSpot_t* self);
// @abi 0x0041D380 void(ecx)
void AITask_t_ShutdownIfActive_0041D380(AITask_t* self);
// @abi 0x00436470 void(ecx)
void cAI_PerformSequence_t_ShutdownIfInitialised_00436470(cAI_PerformSequence_t* self);
// @abi 0x004248D0 void(ecx)
void AIEntity_t_Destroy_004248D0(AIEntity_t* self);
// @abi 0x004371B0 void(ecx)
void cAI_AnimPlayer_t_ShutdownIfInitialised_004371B0(cAI_AnimPlayer_t* self);
// @abi 0x00426140 void(ecx)
void AISpeechRequest_t_Dtor_00426140(AISpeechRequest_t* self);
// @abi 0x0045EDB0 void(ecx)
void cAI_GoalDefinition_t_ShutdownIfActive_0045EDB0(cAI_GoalDefinition_t* self);
// @abi 0x00460940 void(ecx)
void AiRoutines_t_ShutdownIfActive_00460940(AiRoutines_t* self);
// @abi 0x00438510 void(ecx)
void cAI_ActionPerformer_t_Destruct_00438510(cAI_ActionPerformer_t* self);
// @abi 0x00438FF0 void(ecx)
void cAI_PerformTaskQueue_t_ShutdownIfInitialised_00438FF0(cAI_PerformTaskQueue_t* self);
// @abi 0x00439930 void(ecx)
void cAI_PerformManager_t_ShutdownIfInitialised_00439930(cAI_PerformManager_t* self);
// @abi 0x0046C230 void(ecx)
void AiKnownTarget_t_ShutdownIfActive_0046C230(AiKnownTarget_t* self);
// @abi 0x0046D3C0 void(ecx)
void AiSenses_t_ShutdownIfActive_0046D3C0(AiSenses_t* self);
// @abi 0x0043AB40 void(ecx)
void AISpeech_t_ShutdownIfInitialised_0043AB40(AISpeech_t* self);
// @abi 0x00427180 void(ecx)
void AIContactInfo_t_Release_00427180(AIContactInfo_t* self);
// @abi 0x00428860 void(ecx)
void AITaskParams_t_Shutdown_00428860(AITaskParams_t* self);
// @abi 0x0046D830 void(ecx)
void AiVision_t_ShutdownIfActive_0046D830(AiVision_t* self);

// Task parameters, speech requests and instructions
// @abi 0x0045C990 void(ecx,s0)
void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00427AB0 void(ecx,s0)
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x00427BA0 void(ecx,s0:b)
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
// @abi 0x00425F80 eax(ecx,s0:b)
int32_t AISpeechRequest_t_HasListenerIndex_00425F80(AISpeechRequest_t* self, uint8_t index);
// @abi 0x00425F70 eax(ecx,s0:b)
word_t AISpeechRequest_t_GetListenerId_00425F70(AISpeechRequest_t* self, uint8_t index);
// @abi 0x00426010 ax(ecx)
uint16_t AISpeechRequest_t_GetNameId_00426010(AISpeechRequest_t* self);
// @abi 0x0041CC30 void(ecx,s0:b)
void aAI_CommsInstructions_ClearInstruction_0041CC30(aAI_CommsInstructions* self, uint8_t index);
// @abi 0x0041CC80 void(ecx,s0)
void aAI_CommsInstructions_AppendInstruction_0041CC80(aAI_CommsInstructions* self,
                                                      AICommsInstruction_t* instruction);
}

// Clears a vector together with the fourth float that pads it, last component first.
static void ClearPaddedVector(float* v)
{
    for (int i = 3; i >= 0; i--) {
        v[i] = 0.0f;
    }
}

// ---- Creating AI objects ----

// @fn 0x0041C440 eax()
extern "C" cAI_PerformTaskAudio* CreateAIPerformTaskAudio_0041C440()
{
    auto* task = (cAI_PerformTaskAudio*)Mem_Alloc_00580ED0(0x2C);
    if (!task) {
        return nullptr;
    }
    aAI_PerformTask_Construct_00435530(task);
    task->vtable = (void**)vt_cAI_PerformTaskAudio_0063CF4C;
    AT(int32_t, task, 0x24) = 0;
    task->owner = nullptr;
    cAI_PerformTaskAudio_Reset_004B0360(task);
    return task;
}

// @fn 0x0041C460 eax()
extern "C" cAI_PerformTaskQueue_t* CreateAIPerformTaskQueue_0041C460()
{
    auto* queue = (cAI_PerformTaskQueue_t*)Mem_Alloc_00580ED0(0x224);
    if (!queue) {
        return nullptr;
    }
    queue->animPlaying = 0;
    queue->initialised = 0;
    cAI_PerformTaskQueue_t_Construct_00438700(queue);
    return queue;
}

// @fn 0x0041C480 eax()
extern "C" cAI_PerformManager_t* CreateAIPerform_0041C480()
{
    auto* manager = (cAI_PerformManager_t*)Mem_Alloc_00580ED0(0x28);
    if (!manager) {
        return nullptr;
    }
    manager->initialised = 0;
    cAI_PerformManager_t_Reset_004390C0(manager);
    return manager;
}

// What a leader remembers about one enemy.
// @fn 0x0041C4A0 eax()
extern "C" AiKnownTarget_t* CreateAIKnownTarget_0041C4A0()
{
    auto* target = (AiKnownTarget_t*)Mem_Alloc_00580ED0(0x100);
    if (!target) {
        return nullptr;
    }
    ClearPaddedVector(target->lastKnownPos);
    target->visible = 0;
    AT(int32_t, target, 0x38) = 0;
    AT(int32_t, target, 0x3C) = 0;
    AT(int32_t, target, 0x40) = 0;
    AT(int32_t, target, 0x4C) = 0;
    AT(int32_t, target, 0x54) = 0;
    AT(int32_t, target, 0x58) = 0;
    AT(int32_t, target, 0x5C) = 0;
    AT(int32_t, target, 0x60) = 0;
    target->clearRequested = 0;
    target->hasEvidence = 0;
    AT(int32_t, target, 0x7C) = 0;
    target->hasPrediction = 0;
    AT(int32_t, target, 0x8C) = 0;
    target->hasQueuedEvidence = 0;
    AT(int32_t, target, 0xA8) = 0;
    AT(int32_t, target, 0xAC) = 0;
    target->hasIncomingEvidence = 0;
    AT(int32_t, target, 0xC0) = 0;
    AT(int32_t, target, 0xC4) = 0;
    AT(int32_t, target, 0xD4) = 0;
    AT(int32_t, target, 0xDC) = 0;
    target->hasPendingArea = 0;
    target->areaAcknowledged = 0;
    AT(int32_t, target, 0xF4) = 0;
    target->active = 0;
    AiKnownTarget_t_ResetFields_0046C670(target);
    return target;
}

// @fn 0x0041C4C0 eax()
extern "C" AiSenses_t* CreateAISenses_0041C4C0()
{
    auto* senses = (AiSenses_t*)Mem_Alloc_00580ED0(0x10);
    if (!senses) {
        return nullptr;
    }
    senses->active = 0;
    AiSenses_t_ResetFields_0046D360(senses);
    return senses;
}

// @fn 0x0041C4E0 eax()
extern "C" AISpeech_t* CreateAISpeech_0041C4E0()
{
    auto* speech = (AISpeech_t*)Mem_Alloc_00580ED0(0x34);
    if (!speech) {
        return nullptr;
    }
    AT(int32_t, speech, 0x14) = 0;
    speech->active = 0;
    speech->requested = 0;
    speech->started = 0;
    speech->playing = 0;
    AT(int32_t, speech, 0x28) = 0;
    speech->finished = 0;
    speech->initialised = 0;
    AISpeech_t_Reset_0043AA00(speech);
    return speech;
}

// @fn 0x0041C500 eax()
extern "C" cAI_Subpack* CreateAISubpack_0041C500()
{
    auto* subpack = (cAI_Subpack*)Mem_Alloc_00580ED0(0x584);
    if (!subpack) {
        return nullptr;
    }
    aAI_EntityIDArray_Constructor_00402D80(subpack);
    subpack->vtable = (void**)vt_cAI_Subpack_0063DCE4;
    subpack->active = 0;
    ColLine_t_ColLine_t_00414A60(&AT(ColLine_t, subpack, 0x24));

    auto* members = (AiSubpackMember_t*)subpack->members;
    for (int i = 0; i < SUBPACK_MEMBERS; i++) {
        members[i].needsReassign = 0;
        members[i].disabled = 0;
        members[i].busy = 0;
    }
    auto* objectives = (AiObjectiveSlot_t*)subpack->objectives;
    for (int i = 0; i < SUBPACK_OBJECTIVES; i++) {
        objectives[i].finished = 0;
    }

    subpack->ignoreBoundary = 0;
    subpack->active = 0;
    cAI_Subpack_ResetFields_00468DD0(subpack);
    return subpack;
}

// @fn 0x0041C520 eax()
extern "C" AIContactInfo_t* CreateAIContactInfo_0041C520()
{
    auto* info = (AIContactInfo_t*)Mem_Alloc_00580ED0(0x20);
    if (!info) {
        return nullptr;
    }
    return AIContactInfo_t_AIContactInfo_t_00427170(info);
}

// @fn 0x0041C540 eax()
extern "C" AITaskParams_t* CreateAITaskParams_0041C540()
{
    auto* params = (AITaskParams_t*)Mem_Alloc_00580ED0(0x6C);
    if (!params) {
        return nullptr;
    }
    ClearPaddedVector(&params->vector.x);
    ClearPaddedVector(&params->position.x);
    ClearPaddedVector(&params->secondPosition.x);
    AT(int32_t, params, 0x60) = 0;
    AT(int32_t, params, 0x64) = 0;
    AT(int32_t, params, 0x68) = 0;
    params->initialised = 0;
    AITaskParams_t_Reset_00428570(params);
    return params;
}

// @fn 0x0041C560 eax()
extern "C" AiVision_t* CreateAISight_0041C560()
{
    auto* vision = (AiVision_t*)Mem_Alloc_00580ED0(0x424);
    if (!vision) {
        return nullptr;
    }
    vision->active = 0;
    vision->enabled = 0;
    auto* records = (AiVisionRecord_t*)vision->records;
    for (int i = 0; i < VISION_RECORDS; i++) {
        ClearPaddedVector(records[i].position);
    }
    vision->blind = 0;
    vision->active = 0;
    AiVision_t_ResetFields_0046D5C0(vision);
    return vision;
}

// ---- Deleting AI objects ----

// @fn 0x00449E80 void(s0)
extern "C" void DeleteAISearchSpot_00449E80(AiSearchSpot_t* spot)
{
    if (spot) {
        AiSearchSpot_t_Term_00415D60(spot);
        Mem_Free_00580EF0(spot);
    }
}

// @fn 0x0045E340 void(s0)
extern "C" void DeleteAITask_0045E340(AITask_t* task)
{
    if (task) {
        AITask_t_ShutdownIfActive_0041D380(task);
        Mem_Free_00580EF0(task);
    }
}

// @fn 0x007AAE90 void(s0)
extern "C" void DeleteAIPerformSequence_007AAE90(cAI_PerformSequence_t* sequence)
{
    if (sequence) {
        cAI_PerformSequence_t_ShutdownIfInitialised_00436470(sequence);
        Mem_Free_00580EF0(sequence);
    }
}

// @fn 0x00423710 void(s0)
extern "C" void DeleteAIEntity_00423710(AIEntity_t* entity)
{
    if (entity) {
        AIEntity_t_Destroy_004248D0(entity);
        Mem_Free_00580EF0(entity);
    }
}

// @fn 0x00458A90 void(s0)
extern "C" void DeleteAIAnimPlayer_00458A90(cAI_AnimPlayer_t* player)
{
    if (player) {
        cAI_AnimPlayer_t_ShutdownIfInitialised_004371B0(player);
        Mem_Free_00580EF0(player);
    }
}

// @fn 0x00460680 void(s0)
extern "C" void DeleteAISpeechRequest_00460680(AISpeechRequest_t* request)
{
    if (request) {
        AISpeechRequest_t_Dtor_00426140(request);
        Mem_Free_00580EF0(request);
    }
}

// @fn 0x007AAEF0 void(s0)
extern "C" void DeleteAIGoalDefinition_007AAEF0(cAI_GoalDefinition_t* goal)
{
    if (goal) {
        cAI_GoalDefinition_t_ShutdownIfActive_0045EDB0(goal);
        Mem_Free_00580EF0(goal);
    }
}

// @fn 0x00437F10 void(s0)
extern "C" void DeleteAIIdleModule_00437F10(AiRoutines_t* routines)
{
    if (routines) {
        AiRoutines_t_ShutdownIfActive_00460940(routines);
        Mem_Free_00580EF0(routines);
    }
}

// @fn 0x0045C920 void(s0)
extern "C" void DeleteAIActionPerformer_0045C920(cAI_ActionPerformer_t* performer)
{
    if (performer) {
        cAI_ActionPerformer_t_Destruct_00438510(performer);
        Mem_Free_00580EF0(performer);
    }
}

// @fn 0x004B2750 void(s0)
extern "C" void DeleteAIPerformTaskQueue_004B2750(cAI_PerformTaskQueue_t* queue)
{
    if (queue) {
        cAI_PerformTaskQueue_t_ShutdownIfInitialised_00438FF0(queue);
        Mem_Free_00580EF0(queue);
    }
}

// @fn 0x007AAF40 void(s0)
extern "C" void DeleteAIPerform_007AAF40(cAI_PerformManager_t* manager)
{
    if (manager) {
        cAI_PerformManager_t_ShutdownIfInitialised_00439930(manager);
        Mem_Free_00580EF0(manager);
    }
}

// @fn 0x007AAFA0 void(s0)
extern "C" void DeleteAIKnownTarget_007AAFA0(AiKnownTarget_t* target)
{
    if (target) {
        AiKnownTarget_t_ShutdownIfActive_0046C230(target);
        Mem_Free_00580EF0(target);
    }
}

// @fn 0x0044A870 void(s0)
extern "C" void DeleteAISenses_0044A870(AiSenses_t* senses)
{
    if (senses) {
        AiSenses_t_ShutdownIfActive_0046D3C0(senses);
        Mem_Free_00580EF0(senses);
    }
}

// @fn 0x0044C780 void(s0)
extern "C" void DeleteAISpeech_0044C780(AISpeech_t* speech)
{
    if (speech) {
        AISpeech_t_ShutdownIfInitialised_0043AB40(speech);
        Mem_Free_00580EF0(speech);
    }
}

// The shared static record is never freed.
// @fn 0x004AF830 void(s0)
extern "C" void DeleteAIContactInfo_004AF830(AIContactInfo_t* info)
{
    if (info != &g_AiContactInfo_006E4AFC && info) {
        AIContactInfo_t_Release_00427180(info);
        Mem_Free_00580EF0(info);
    }
}

// @fn 0x007AAFF0 void(s0)
extern "C" void DeleteAITaskParams_007AAFF0(AITaskParams_t* params)
{
    if (params) {
        AITaskParams_t_Shutdown_00428860(params);
        Mem_Free_00580EF0(params);
    }
}

// Shared by several types whose shutdown compiled to the same code: the callers pass goals (entity
// manager and subpack) as well as the vision and hearing of AiSenses_t.
// @fn 0x0046A3A0 void(s0)
extern "C" void DeleteAIGoalData_0046A3A0(void* object)
{
    if (object) {
        AiVision_t_ShutdownIfActive_0046D830((AiVision_t*)object);
        Mem_Free_00580EF0(object);
    }
}

// An empty, unnamed path that counts as open.
// @fn 0x0041CB50 eax()
extern "C" CGraphPath* CreateGraphPath_0041CB50()
{
    auto* path = (CGraphPath*)Mem_Alloc_00580ED0(0x28);
    if (!path) {
        return nullptr;
    }
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    path->Nodes[0] = 0;
    path->Nodes[1] = 0;
    path->Nodes[2] = 0;
    path->Nodes[3] = 0;
    String_t_String_t_005FDA60((String_t*)&path->Name);
    path->IsNamed = 0;
    path->TotalCost = 0;
    path->IsOpen = 1;
    return path;
}

// ---- aAI_CommsInstructions ----

// Goes back to the first instruction, outside any loop. Does nothing while the list is active.
// @fn 0x0041CBE0 void(ecx)
extern "C" void aAI_CommsInstructions_ResetPlayback_0041CBE0(aAI_CommsInstructions* self)
{
    if (self->active == 0) {
        self->cursor = 0;
        self->playing = 0;
        self->inLoop = 0;
        self->loopStart = 0;
        self->loopListener = 0;
    }
}

// Unlike the other Create functions this one does not check for a failed allocation.
// @fn 0x007AB040 eax()
extern "C" AICommsInstruction_t* CreateCommsInstruction_007AB040()
{
    auto* instruction = (AICommsInstruction_t*)Mem_Alloc_00580ED0(0x14);
    instruction->type = COMMS_NONE;
    instruction->animPurpose = ANIM_PURPOSE_NONE;
    instruction->animWaitMode = ANIM_WAIT_MODE_DEFAULT;
    instruction->nameKind = NAME_KIND_NONE;
    instruction->phrase = PHRASE_NONE;
    return instruction;
}

// @fn 0x004CC110 void(ecx,s0:b)
extern "C" void aAI_CommsInstructions_FreeInstruction_004CC110(aAI_CommsInstructions* self, uint8_t index)
{
    Mem_Free_00580EF0(self->instructions[index]);
    self->instructions[index] = nullptr;
    aAI_CommsInstructions_ClearInstruction_0041CC30(self, index);
    self->numInstructions--;
}

// Turns the current instruction (type 0) into parameters for an animation task.
// @fn 0x0042AB30 void(ecx,s0)
extern "C" void aAI_CommsInstructions_BuildAnimParams_0042AB30(aAI_CommsInstructions* self, AITaskParams_t* params)
{
    AITaskParams_t_Init_0045C990(params, TASK_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(params, self->instructions[self->cursor]->animPurpose);
    AITaskParams_t_SetAnimWaitMode_004278B0(params, self->instructions[self->cursor]->animWaitMode);
    AITaskParams_t_SetDuration_00427C80(params, 0);
}

// Turns the current instruction (type 1) into parameters for saying a phrase.
// @fn 0x007AB090 void(ecx,s0)
extern "C" void aAI_CommsInstructions_BuildPhraseParams_007AB090(aAI_CommsInstructions* self, AITaskParams_t* params)
{
    AITaskParams_t_Init_0045C990(params, TASK_PHRASE);
    AITaskParams_t_SetPhrase_0044895C(params, self->instructions[self->cursor]->phrase);
}

// End of the loop over the listeners: back to its start for the next listener, or leave it after
// the last one.
// @fn 0x007AB0E0 void(ecx,s0)
extern "C" void aAI_CommsInstructions_EndLoop_007AB0E0(aAI_CommsInstructions* self, AISpeechRequest_t* request)
{
    self->loopListener++;
    if (AISpeechRequest_t_HasListenerIndex_00425F80(request, self->loopListener)) {
        self->cursor = self->loopStart;
    } else {
        self->inLoop = 0;
    }
}

// Makes the task say a listener's name: the loop's current listener, or the first outside a loop.
// @fn 0x007AB130 void(ecx,s0,s1)
extern "C" void aAI_CommsInstructions_SetServantName_007AB130(aAI_CommsInstructions* self, AITaskParams_t* params,
                                                              AISpeechRequest_t* request)
{
    AITaskParams_t_SetPhrase_0044895C(params, PHRASE_SERVANT_NAME);
    uint8_t listener = 0;
    if (self->inLoop) {
        listener = self->loopListener;
    }
    AITaskParams_t_SetSubjectId_00427AB0(params, (int32_t)AISpeechRequest_t_GetListenerId_00425F70(request, listener));
}

// Makes the task name the request's area. Called as a method, but `this` is not used.
// @fn 0x007AB1B0 void(s0,s1)
extern "C" void aAI_CommsInstructions_SetAreaName_007AB1B0(AITaskParams_t* params, AISpeechRequest_t* request)
{
    AITaskParams_t_SetAreaId_00427BA0(params, (uint8_t)AISpeechRequest_t_GetNameId_00426010(request));
}

// @fn 0x007AB1F0 eax(ecx)
extern "C" aAI_CommsInstructions* aAI_CommsInstructions_aAI_CommsInstructions_007AB1F0(aAI_CommsInstructions* self)
{
    self->vtable = (void**)vt_aAI_CommsInstructions_0063BDB4;
    self->active = 0;
    aAI_CommsInstructions_ResetPlayback_0041CBE0(self);
    return self;
}

// Bit 0 of the flags: also free the memory.
// @fn 0x0041CE00 eax(ecx,s0:b)
extern "C" aAI_CommsInstructions* aAI_CommsInstructions_ScalarDeletingDtor_0041CE00(aAI_CommsInstructions* self,
                                                                                   uint8_t flags)
{
    self->vtable = (void**)vt_aAI_CommsInstructions_0063BDB4;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Adds an instruction that needs nothing but its type (loop start and loop end).
// @fn 0x004448E0 void(ecx,s0)
extern "C" void aAI_CommsInstructions_AddSimple_004448E0(aAI_CommsInstructions* self, int32_t type)
{
    AICommsInstruction_t* instruction = CreateCommsInstruction_007AB040();
    instruction->type = type;
    aAI_CommsInstructions_AppendInstruction_0041CC80(self, instruction);
}

// Adds "say a name"; nameKind 0 is the servant's name, 1 the area's.
// @fn 0x007AB220 void(ecx,s0)
extern "C" void aAI_CommsInstructions_AddSayName_007AB220(aAI_CommsInstructions* self, int32_t nameKind)
{
    AICommsInstruction_t* instruction = CreateCommsInstruction_007AB040();
    instruction->nameKind = nameKind;
    instruction->type = COMMS_SAY_NAME;
    aAI_CommsInstructions_AppendInstruction_0041CC80(self, instruction);
}
