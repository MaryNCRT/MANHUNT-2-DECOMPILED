// The small pieces of the AI side of a character: AIEntity_t reactions (death, tranquiliser,
// seeing an enemy, being warped home), the comms (speech) modules and prefixes, the speech
// request with its tasks and listeners, and cAI_EntityGame, the AI's view of the game's ped.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/cAI_EntityGame.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    COMMAND_ANIM = 0xE,
    ANIM_PURPOSE_EXECUTION = 7,
    DEBUG_STATE_DEAD = 0x43,

    MAX_LISTENERS = 12,

    SPEECH_TYPE_NONE = 0x29,
    PRIORITY_0E = 0xE,  // not below another request of the same priority
    PRIORITY_NONE = 0xF,

    // CPed::pedFlags
    PED_FLAG_10 = 0x10,
    PED_FLAG_20 = 0x20,
    PED_FLAG_40 = 0x40,

    ENTITY_INTERFACE_ACTIVE = 1,

    ACT_BLIND_MELEE_COMBAT = 0x11,
};

extern "C" {

extern CAutoPed* g_AiPeds_006E5A70[];  // by AI id
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern cAI_UniqueIdManager_t g_AiUniqueIdManager_006E7250;
extern PtrList_t g_Hunters_00758834;
extern CPed* g_PedWithFlag10_0075B784;
extern uint8_t vt_aAI_CommsInstructions_0063BDB4[];
extern uint8_t vt_cAI_CommsModule_0063BF04[];
extern uint8_t vt_cAI_CommsPrefix_0063BF14[];

// ---- Called functions ----

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x007C6E00 eax(ecx,s0)
int32_t AiRoutines_t_IsNodeOnPath_007C6E00(AiRoutines_t* self, void* node);
// @abi 0x007C6FE0 void(ecx,s0)
void AiRoutines_t_InsertPathNode_007C6FE0(AiRoutines_t* self, void* node);
// @abi 0x007AE660 void(ecx,s0)
void AIEntity_t_AddVisibleEnemy_007AE660(AIEntity_t* self, int32_t enemyId);
// @abi 0x007AE6A0 void(ecx,s0)
void AIEntity_t_RemoveVisibleEnemy_007AE6A0(AIEntity_t* self, int32_t enemyId);
// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x007AE480 eax(ecx,s0,s1)
word_t AIEntity_t_SaySpeechWithParams0B_007AE480(AIEntity_t* self, int32_t speakerId, word_t params);
// @abi 0x00421E30 eax(ecx)
void* AIEntity_t_GetHomeNode_00421E30(AIEntity_t* self);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x00421E50 eax(ecx)
int32_t AIEntity_t_GetPhysicsWord84_00421E50(AIEntity_t* self);
// @abi 0x00421E70 eax(ecx)
int32_t AIEntity_t_GetPhysicsWord3C_00421E70(AIEntity_t* self);
// @abi 0x00421D50 void(ecx)
void AIEntity_t_Deactivate_00421D50(AIEntity_t* self);
// @abi 0x00424310 void(ecx,s0,s1)
void AIEntity_t_WarpHome_00424310(AIEntity_t* self, const Vec3* position, void* homeNode);
// @abi 0x00420470 eax(ecx)
void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, void* entity);
// @abi 0x004207B0 void(ecx,s0)
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00425050 eax(ecx)
int32_t AIEntity_t_StartTranqReaction_00425050(AIEntity_t* self);
// @abi 0x00424FA0 eax(ecx)
word_t AIEntity_t_SayEnemyReaction_00424FA0(AIEntity_t* self);
// @abi 0x0043AF00 eax(ecx,s0)
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(cAI_UniqueIdManager_t* self, int32_t id);
// @abi 0x0041CF20 void(ecx)
void aAI_CommsInstructions_FreeAll_0041CF20(aAI_CommsInstructions* self);
// @abi 0x0041CBE0 void(ecx)
void aAI_CommsInstructions_ResetPlayback_0041CBE0(aAI_CommsInstructions* self);
// @abi 0x00425E40 eax(ecx)
word_t cAI_CommsPrefix_Shutdown_00425E40(cAI_CommsPrefix* self);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x007AAFF0 eax(s0)
word_t DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x00426040 void(ecx)
void AISpeechRequest_t_ClearTasks_00426040(AISpeechRequest_t* self);
// @abi 0x00426090 void(ecx)
void AISpeechRequest_t_ClearListeners_00426090(AISpeechRequest_t* self);
// @abi 0x0041D300 eax(ecx)
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);
// @abi 0x0051D480 eax(ecx)
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x007A9F00 eax(s0,s1,s2)
word_t Graph_FindDarkNeighbour_007A9F00(word_t node, const Vec3* position, int32_t a3);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x00527210 eax(ecx)
int32_t CCollectable_IsLightConeEnabled_00527210(CCollectable* self);
// @abi 0x004F6700 eax(ecx)
CWeapon* CCharacter_GetCurrentWeapon_004F6700(CPed* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x0051E710 eax(ecx)
word_t CAutoPed_GetBlindCombatParam_0051E710(CAutoPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x0041D290 void(ecx)
void aAI_EntityInterface_ResetState_0041D290(aAI_EntityInterface* self);
// @abi 0x0041D1A0 void(ecx)
void aAI_EntityInterface_UpdateDesiredWeaponKind_0041D1A0(aAI_EntityInterface* self);

}  // extern "C"

// World position of a ped: in the root frame of its clump.
static const Vec3* PedPosition(CPed* ped)
{
    return &AT(Vec3, AT(uint8_t*, ped->clump, 0), 0x70);
}

// Takes the next item of the list, using the cursor kept in the list itself.
static void* NextItem(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* item = node->data;
    list->cursor = node->next;
    return item;
}

// ---- AIEntity_t ----

// Adds a node to the entity's idle path. The entity takes over the node object: it is freed when
// there is no routine list or when its graph node (first word) is not on the path.
// @fn 0x00424BC0 void(ecx,s0)
extern "C" void AIEntity_t_AddIdlePathNode_00424BC0(AIEntity_t* self, void* pathNode)
{
    AiRoutines_t* routines = (AiRoutines_t*)self->idleModule;
    if (!pathNode) {
        return;
    }
    if (routines && AiRoutines_t_IsNodeOnPath_007C6E00(routines, AT(void*, pathNode, 0))) {
        AiRoutines_t_InsertPathNode_007C6FE0(routines, pathNode);
    } else {
        Mem_Free_00580EF0(pathNode);
    }
}

// @fn 0x0043E000 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible)
{
    if (visible) {
        AIEntity_t_AddVisibleEnemy_007AE660(self, enemyId);
    } else {
        AIEntity_t_RemoveVisibleEnemy_007AE6A0(self, enemyId);
    }
}

// Plays the reaction to an execution and remembers its handle.
// @fn 0x004CCBB0 void(ecx)
extern "C" void AIEntity_t_PlayExecutionReaction_004CCBB0(AIEntity_t* self)
{
    AITaskParams_t* params = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_ANIM);
    AITaskParams_t_SetAnimPurpose_00427840(params, ANIM_PURPOSE_EXECUTION);
    AITaskParams_t_SetAnimWaitMode_004278B0(params, 0);
    AITaskParams_t_SetDuration_00427C80(params, 0);
    self->turnSpeechHandle =
        (int32_t)AIEntity_t_SaySpeechWithParams0B_007AE480(self, self->id, (word_t)params);
}

// Sends a living entity home: within 3 m of its home node it is deactivated (returns 1),
// further away it is warped there.
// @fn 0x00425180 eax(ecx)
extern "C" int32_t AIEntity_t_TryWarpHome_00425180(AIEntity_t* self)
{
    if (self->isDead) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return 0;
    }
    const Vec3* position = PedPosition(ped);
    void* homeNode = AIEntity_t_GetHomeNode_00421E30(self);
    if (!homeNode) {
        return 0;
    }
    if (Vec3DistanceSquared_00415C60(position, (const Vec3*)homeNode) < 9.0f) {
        if (!AIEntity_t_GetPhysicsWord84_00421E50(self) && AIEntity_t_GetPhysicsWord3C_00421E70(self)) {
            return 0;
        }
        AIEntity_t_Deactivate_00421D50(self);
        return 1;
    }
    AIEntity_t_WarpHome_00424310(self, position, homeNode);
    return 0;
}

// Claims an environmental execution spot for this entity, unless another hunter already has it.
// Null releases the claim.
// @fn 0x00425500 void(ecx,s0)
extern "C" void AIEntity_t_ClaimEnvironmentalExecution_00425500(AIEntity_t* self, void* execution)
{
    if (!execution) {
        AT(void*, self, 0x2A0) = nullptr;
        return;
    }
    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    void* hunter = NextItem(&g_Hunters_00758834);
    void* ownEntity = AIEntity_t_GetEntity_00420470(self);
    while (hunter) {
        if (hunter != ownEntity) {
            AIEntity_t* other =
                cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, hunter);
            if (other && AT(void*, other, 0x2A0) == execution) {
                return;
            }
        }
        hunter = NextItem(&g_Hunters_00758834);
    }
    AT(void*, self, 0x2A0) = execution;
}

// @fn 0x004255A0 void(ecx)
extern "C" void AIEntity_t_Kill_004255A0(AIEntity_t* self)
{
    AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_DEAD);
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped && (ped->flags308 & 1)) {
        self->diedByKill = 1;
    }
    self->isDead = 1;
    AIEntity_t_ClaimEnvironmentalExecution_00425500(self, nullptr);
}

// Starts the tranquiliser reaction again whenever its timer has run out.
// @fn 0x007AE870 void(ecx,s0)
extern "C" void AIEntity_t_UpdateTranqReaction_007AE870(AIEntity_t* self, int32_t tranquilised)
{
    if (!self->isIncapacitated || !tranquilised || self->tranqReactionBlocked) {
        return;
    }
    if (self->surpriseTimer) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        int32_t passed = cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->surpriseTimer);
        cGEN_Timer_t_Dtor_00569B60(&timer);
        if (!passed) {
            return;
        }
    }
    AIEntity_t_StartTranqReaction_00425050(self);
}

// Says the "enemy seen" line once when a reaction is pending, then waits for it to finish.
// @fn 0x004394D0 void(ecx)
extern "C" void AIEntity_t_UpdateEnemyReaction_004394D0(AIEntity_t* self)
{
    bool startSpeech = false;
    if (self->enemyReactPending) {
        if (!self->perform) {
            self->enemyReactPending = 0;
            self->reactSpeechPlaying = 0;
            return;
        }
        startSpeech = !self->reactSpeechPlaying;
    }
    self->enemyReactPending = 0;
    if (startSpeech) {
        AIEntity_t_SayEnemyReaction_00424FA0(self);
        self->reactEnemyId = 0;
        self->reactSpeechPlaying = 1;
        return;
    }
    self->reactEnemyId = 0;
    if (self->reactSpeechPlaying &&
        cAI_UniqueIdManager_t_IsFinished_0043AF00(&g_AiUniqueIdManager_006E7250, self->reactSpeechHandle)) {
        self->reactSpeechHandle = 0;
        self->reactSpeechPlaying = 0;
    }
}

// ---- cAI_CommsModule and cAI_CommsPrefix ----

// @fn 0x00425D00 void(ecx)
extern "C" void cAI_CommsModule_Shutdown_00425D00(cAI_CommsModule* self)
{
    if (self->active) {
        self->active = 0;
        aAI_CommsInstructions_FreeAll_0041CF20(self);
    }
}

// Default values; only for a module that is not in use.
// @fn 0x007AE940 void(ecx)
extern "C" void cAI_CommsModule_Reset_007AE940(cAI_CommsModule* self)
{
    if (self->active) {
        return;
    }
    aAI_CommsInstructions_ResetPlayback_0041CBE0(self);
    self->speechType = SPEECH_TYPE_NONE;
    self->aiType = 3;
    self->method = 3;
    self->priority = PRIORITY_NONE;
    self->prefixFlags = 0;
}

// Bit of a pack size (0..4) in cAI_CommsModule::prefixFlags.
// @fn 0x00425D60 al(s0)
extern "C" uint8_t PackSizeToMask_00425D60(uint32_t packSize)
{
    return packSize <= 4 ? (uint8_t)(1 << packSize) : 0;
}

// Destructor.
// @fn 0x00425DD0 void(ecx)
extern "C" void cAI_CommsModule_Dtor_00425DD0(cAI_CommsModule* self)
{
    self->vtable = (void**)vt_cAI_CommsModule_0063BF04;
    if (self->active) {
        cAI_CommsModule_Shutdown_00425D00(self);
    }
    self->vtable = (void**)vt_aAI_CommsInstructions_0063BDB4;
}

// @fn 0x00425E10 void(ecx,s0)
extern "C" void cAI_CommsModule_AddPackSizeFlag_00425E10(cAI_CommsModule* self, uint32_t packSize)
{
    self->prefixFlags |= PackSizeToMask_00425D60(packSize);
}

// True as well for an unknown pack size, whose mask is 0.
// @fn 0x00460A50 eax(ecx,s0)
extern "C" int32_t cAI_CommsModule_HasPackSizeFlag_00460A50(cAI_CommsModule* self, uint32_t packSize)
{
    uint8_t mask = PackSizeToMask_00425D60(packSize);
    return (self->prefixFlags & mask) == mask;
}

// @fn 0x00404120 void(ecx)
extern "C" void cAI_CommsPrefix_Reset_00404120(cAI_CommsPrefix* self)
{
    aAI_CommsInstructions_ResetPlayback_0041CBE0(self);
    self->method = 3;
    self->groupSize = 5;
}

// Destructor.
// @fn 0x00425EA0 void(ecx)
extern "C" void cAI_CommsPrefix_Dtor_00425EA0(cAI_CommsPrefix* self)
{
    self->vtable = (void**)vt_cAI_CommsPrefix_0063BF14;
    if (self->active) {
        cAI_CommsPrefix_Shutdown_00425E40(self);
    }
    self->vtable = (void**)vt_aAI_CommsInstructions_0063BDB4;
}

// ---- AISpeechRequest_t ----

// @fn 0x00425EE0 void(ecx)
extern "C" void AISpeechRequest_t_Shutdown_00425EE0(AISpeechRequest_t* self)
{
    if (self->params) {
        AITaskParams_t_Destroy_00428850(self->params);
        DeleteAITaskParams_007AAFF0(self->params);
        self->params = nullptr;
    }
    self->active = 0;
}

// Lower numbers are more important. At equal priority the request also counts as lower, except
// for priority 0E; a request without priority (0F) is only lower than another 0F.
// @fn 0x0043B760 eax(ecx,s0)
extern "C" int32_t AISpeechRequest_t_IsLowerPriorityThan_0043B760(AISpeechRequest_t* self, int32_t priority)
{
    if (self->priority == priority) {
        return self->priority != PRIORITY_0E;
    }
    return self->priority > priority && self->priority != PRIORITY_NONE;
}

// @fn 0x00425F80 eax(ecx,s0:b)
extern "C" int32_t AISpeechRequest_t_HasListenerIndex_00425F80(AISpeechRequest_t* self, uint8_t index)
{
    return index < self->listenerCount;
}

// @fn 0x00425F90 eax(ecx)
extern "C" int32_t AISpeechRequest_t_HasTasks_00425F90(AISpeechRequest_t* self)
{
    return self->taskCount != 0;
}

// @fn 0x004179C6 eax(ecx)
extern "C" AITaskParams_t* AISpeechRequest_t_GetParams_004179C6(AISpeechRequest_t* self)
{
    return self->params;
}

// Index of a listener, or MAX_LISTENERS when it is not there. Looks at all slots, used or not.
// @fn 0x0040434C al(ecx,s0)
extern "C" uint8_t AISpeechRequest_t_FindListenerIndex_0040434C(AISpeechRequest_t* self, int32_t listenerId)
{
    for (uint8_t i = 0; i < MAX_LISTENERS; i++) {
        if (self->listenerIds[i] == listenerId) {
            return i;
        }
    }
    return MAX_LISTENERS;
}

// Destructor.
// @fn 0x00426140 void(ecx)
extern "C" void AISpeechRequest_t_Dtor_00426140(AISpeechRequest_t* self)
{
    if (self->active) {
        AISpeechRequest_t_Shutdown_00425EE0(self);
    }
}

// Removes a listener and closes the gap.
// Original bug: an unknown listener gives index 12, one past the array, so the final write
// clears listenerCount and nameId, and the count then wraps to 255.
// @fn 0x00426170 void(ecx,s0)
extern "C" void AISpeechRequest_t_RemoveListener_00426170(AISpeechRequest_t* self, int32_t listenerId)
{
    int32_t* listeners = self->listenerIds;
    uint8_t slot = AISpeechRequest_t_FindListenerIndex_0040434C(self, listenerId);
    for (uint8_t next = slot + 1; next < self->listenerCount; next++) {
        listeners[slot] = listeners[next];
        slot++;
    }
    listeners[slot] = 0;
    self->listenerCount--;
}

// Default values; only for a request that is not in use.
// @fn 0x004261A0 void(ecx)
extern "C" void AISpeechRequest_t_Reset_004261A0(AISpeechRequest_t* self)
{
    if (self->active) {
        return;
    }
    self->id = 0;
    self->priority = PRIORITY_NONE;
    self->speakerId = 0;
    AT(int32_t, self->unk_78, 0) = 0;
    self->speechType = SPEECH_TYPE_NONE;
    AT(int32_t, self->unk_80, 0) = 0;
    self->handle = 0;
    self->nameId = -1;
    self->params = nullptr;
    AISpeechRequest_t_ClearTasks_00426040(self);
    AISpeechRequest_t_ClearListeners_00426090(self);
}

// Takes a task out of the request, closes the gap and drops the task's target from the
// listeners. Returns the task.
// @fn 0x004261E0 eax(ecx,s0:b)
extern "C" AITask_t* AISpeechRequest_t_RemoveTaskAt_004261E0(AISpeechRequest_t* self, uint8_t index)
{
    AITask_t** tasks = self->tasks;
    AITask_t* task = tasks[index];
    for (uint8_t next = index + 1; next < self->taskCount; next++) {
        tasks[index] = tasks[next];
        index++;
    }
    tasks[index] = nullptr;
    AISpeechRequest_t_RemoveListener_00426170(self, (int32_t)AITask_t_GetTargetId_0041D300(task));
    self->taskCount--;
    return task;
}

// @fn 0x00426250 void(ecx)
extern "C" void AISpeechRequest_t_Init_00426250(AISpeechRequest_t* self)
{
    AISpeechRequest_t_Reset_004261A0(self);
    self->active = 1;
}

// Takes the first task out of the request; returns 0 when there is none.
// @fn 0x007AE9A0 eax(ecx,s0)
extern "C" int32_t AISpeechRequest_t_PopTask_007AE9A0(AISpeechRequest_t* self, AITask_t** outTask)
{
    if (!self->taskCount) {
        return 0;
    }
    *outTask = AISpeechRequest_t_RemoveTaskAt_004261E0(self, 0);
    return 1;
}

// ---- cAI_EntityGame ----

// @fn 0x00426340 eax(ecx)
extern "C" word_t cAI_EntityGame_FindDarkNeighbourNode_00426340(cAI_EntityGame* self)
{
    if (!CallThis<int32_t>(VFUNC(self, 0x24), self)) {
        return 0;
    }
    word_t node = CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self->ped);
    if (!node) {
        return 0;
    }
    return Graph_FindDarkNeighbour_007A9F00(node, PedPosition(self->ped), 1);
}

// Whether the item in hand has a torch and it is on.
// @fn 0x00426390 eax(ecx)
extern "C" int32_t cAI_EntityGame_IsTorchOn_00426390(cAI_EntityGame* self)
{
    if (!self->ped) {
        return 0;
    }
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
    if (!item || !((CCollectableTypeData*)item->typeData)->torchLight) {
        return 0;
    }
    return CCollectable_IsLightConeEnabled_00527210(item);
}

// Weapon class 0 or 1.
// @fn 0x004263C0 eax(ecx)
extern "C" int32_t cAI_EntityGame_IsHoldingMeleeWeapon_004263C0(cAI_EntityGame* self)
{
    CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(self->ped);
    if (!weapon) {
        return 0;
    }
    return CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1;
}

// @fn 0x00426400 eax(ecx)
extern "C" int32_t cAI_EntityGame_IsHoldingType2Weapon_00426400(cAI_EntityGame* self)
{
    CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(self->ped);
    return weapon && CWeapon_GetClass_00603490(weapon) == 2;
}

// Parameter of the blind melee combat act, 0 when the ped is not in it.
// @fn 0x00426420 eax(ecx)
extern "C" word_t cAI_EntityGame_GetBlindMeleeParam_00426420(cAI_EntityGame* self)
{
    CAutoPed* ped = (CAutoPed*)self->ped;
    if (ped->actState != ACT_BLIND_MELEE_COMBAT) {
        return 0;
    }
    return CAutoPed_GetBlindCombatParam_0051E710(ped);
}

// Changes ped flag 10 and keeps the ped that got it last in a global. Like the original, any
// "on" value other than 0 and 1 always counts as a change.
// @fn 0x00426440 void(ecx,s0)
extern "C" void cAI_EntityGame_SetPedFlag10_00426440(cAI_EntityGame* self, int32_t on)
{
    int32_t isOn = (self->ped->pedFlags & PED_FLAG_10) != 0;
    if (isOn == on) {
        return;
    }
    CPed_SetPedFlag_004F95C0(self->ped, PED_FLAG_10, on);
    g_PedWithFlag10_0075B784 = on ? self->ped : nullptr;
}

// @fn 0x004264D0 eax(ecx)
extern "C" int32_t cAI_EntityGame_HasPedFlag20_004264D0(cAI_EntityGame* self)
{
    uint32_t flags = self->ped->pedFlags;
    return (flags & PED_FLAG_10) && (flags & PED_FLAG_20);
}

// @fn 0x00426510 eax(ecx)
extern "C" int32_t cAI_EntityGame_HasPedFlag40_00426510(cAI_EntityGame* self)
{
    uint32_t flags = self->ped->pedFlags;
    return (flags & PED_FLAG_10) && (flags & PED_FLAG_40);
}

// Whether the ped cannot act: one of several body states, or hit by a tranquiliser dart.
// @fn 0x00426530 eax(ecx)
extern "C" int32_t cAI_EntityGame_IsIncapacitated_00426530(cAI_EntityGame* self)
{
    CAutoPed* ped = (CAutoPed*)self->ped;
    CPedPerception_t* perception = (CPedPerception_t*)ped->perception;
    if (!perception) {
        return 0;
    }
    uint32_t flags = perception->bodyFlags;
    if ((flags & 0x400000) && !(flags & 0x200000)) {
        return 1;
    }
    if ((flags & 0x80000000) || ped->tranqHits) {
        return 1;
    }
    return (AT(uint32_t, perception, 8) & 0x10000) != 0;
}

// @fn 0x00426580 eax(ecx)
extern "C" int32_t cAI_EntityGame_HasBodyFlag400000_00426580(cAI_EntityGame* self)
{
    CPedPerception_t* perception = (CPedPerception_t*)((CAutoPed*)self->ped)->perception;
    return perception && (perception->bodyFlags & 0x400000);
}

// @fn 0x007AEB60 void(ecx)
extern "C" void cAI_EntityGame_Reset_007AEB60(cAI_EntityGame* self)
{
    aAI_EntityInterface_ResetState_0041D290(self);
    self->ped = nullptr;
}

// @fn 0x00426620 void(ecx,s0)
extern "C" void cAI_EntityGame_Init_00426620(cAI_EntityGame* self, CPed* ped)
{
    cAI_EntityGame_Reset_007AEB60(self);
    self->ped = ped;
    self->flags |= ENTITY_INTERFACE_ACTIVE;
    aAI_EntityInterface_UpdateDesiredWeaponKind_0041D1A0(self);
    CallThis<void>(VFUNC(self, 0x28), self);
}
