// cAI_LeaderMemoryManager_t (singleton 006E6D80): what each leader knows about each of its enemies,
// plus a few leftovers of cAI_Manager_t (singleton 006E5F78): its frame update, gestures, seen
// entities and the script commands that send somebody to a node.
//
// A leader memory holds up to 32 enemy records and a map from entity id to record. A lookup that
// finds nothing returns 32; an unused map entry is 41 hex.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cAI_EnemyMemory_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_LeaderMemory_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_LEADERS = 32,
    MAX_ENEMIES = 32,
    MAX_PAIRS = 128,
    NO_SLOT = 0x41,  // unused entry of leaderByEntity and enemyByEntity

    MAX_SEEN_ENTITIES = 8,
    FIRST_HUNTER_ID = 6,  // gestures are kept for AI identifiers from 6 on
    GESTURE_NONE = 8,
    REQUEST_FINISHED = 6,
    CUTSCENE_END_DELAY_MS = 500,
};

// Manager array at 850, count at A10.
struct HelpRequest {
    int32_t ownerId;
    int32_t type;
    int32_t state;
    int32_t unk_C;
    float position[4];
    int32_t unk_20;
    int32_t helperId;  // who took the request
    int32_t unk_28[4];
};
MH2_SIZE(HelpRequest, 0x38);

// Manager array at D1C, count at DBC.
struct SeenEntity {
    CEntity* entity;
    float position[4];
};
MH2_SIZE(SeenEntity, 0x14);

// Manager array at 448, by AI identifier minus 6.
struct Gesture {
    uint8_t type;  // 8 = none
    uint8_t nextType;
    uint8_t unk_2[2];
    int32_t taskId;  // the reaction task the gesture belongs to
    int32_t animId;
    int32_t started;
    int32_t unk_10;
};
MH2_SIZE(Gesture, 0x14);

// Memory manager array at C8, count at 4C8.
struct LeaderEnemyPair {
    int32_t leaderId;
    int32_t enemyId;
};
MH2_SIZE(LeaderEnemyPair, 8);

static inline HelpRequest* HelpRequests(cAI_Manager_t* self) { return &AT(HelpRequest, self, 0x850); }
static inline SeenEntity* SeenEntities(cAI_Manager_t* self) { return &AT(SeenEntity, self, 0xD1C); }
static inline Gesture* Gestures(cAI_Manager_t* self) { return &AT(Gesture, self, 0x448); }
static inline LeaderEnemyPair* Pairs(cAI_LeaderMemoryManager_t* self) { return &AT(LeaderEnemyPair, self, 0xC8); }

// The record in a slot. The original also uses this with the "not found" values.
static inline AiKnownTarget_t* EnemyInSlot(cAI_LeaderMemory_t* memory, uint8_t slot)
{
    cAI_EnemyMemory_t** enemies = memory->enemies;
    return (AiKnownTarget_t*)enemies[slot];
}

extern "C" {
extern uint8_t g_Unknown_0076F4BC;                    // the cutscene end waits for this
extern CAutoPed* g_AiPeds_006E5A70[];         // by AI identifier
extern AIEntity_t* g_AiEntities_006E5B74[];   // by AI identifier

void cAI_Manager_t_RemoveRequestsByOwner_007B4F10(cAI_Manager_t* self, int32_t ownerId);
int32_t cAI_Manager_t_DefineGoalGotoNode_007B4D10(cAI_Manager_t* self, const char* goalName, const char* memberName,
                                                  int32_t level, const char* nodeName, Vec4* direction, int32_t speed,
                                                  int32_t reversePath, int32_t valueB8, int32_t valueBC);
int32_t cAI_Manager_t_ScriptAddIdlePathNode_007B4DC0(cAI_Manager_t* self, const char* name, const char* nodeName,
                                                     int32_t a3, int32_t a4, Vec4* direction);
void cAI_Manager_t_ClearGesture_0042FC40(cAI_Manager_t* self, uint8_t index);
word_t GestureCallback_00433C70(word_t a1);
uint8_t cAI_Manager_t_FindSeenEntity_00430000(cAI_Manager_t* self, CEntity* entity);
void cAI_Manager_t_RemoveSeenEntity_00432D20(cAI_Manager_t* self, uint8_t index);
void cAI_Manager_t_UpdateAlertSound_007B3FF0(cAI_Manager_t* self);
void cAI_Manager_t_UpdatePriorityRecords_0042F9E0(cAI_Manager_t* self);
void cAI_Manager_t_UpdatePlayerCoverProbe_00433F10(cAI_Manager_t* self, int32_t unblockOnly);
void cAI_Manager_t_UpdateExecutionEnd_007B4140(cAI_Manager_t* self);

void AIEntityManager_t_Update_00420100(AIEntityManager_t* self);
int32_t AIEntityManager_t_SetAllowCombatForAll_0041F770(AIEntityManager_t* self, int32_t allow);
void PtrList_t_Clear_00605A80(PtrList_t* self);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
uint32_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

// Both belong to the AI memory object 006E4AF4, which they do not use.
AiKnownTarget_t* CreateAIKnownTarget_0041C4A0();
void DeleteAIKnownTarget_007AAFA0(AiKnownTarget_t* target);

void AiKnownTarget_t_Init_0046CCF0(AiKnownTarget_t* self);
void AiKnownTarget_t_Update_007CC330(AiKnownTarget_t* self, int32_t a1);
void AiKnownTarget_t_ClearActive_0046B9F0(AiKnownTarget_t* self);
void AiKnownTarget_t_StartLoseSightTimer_007CBF30(AiKnownTarget_t* self);
void AiKnownTarget_t_SetEvidenceSource_0046BA40(AiKnownTarget_t* self, int32_t sourceId);
void AiKnownTarget_t_RequestClearEvidence_0046BA70(AiKnownTarget_t* self);
int32_t AiKnownTarget_t_GetAreaReporter_0046BB40(AiKnownTarget_t* self, int32_t* reporterId);
void AiKnownTarget_t_AcknowledgeAreaReport_007CBFC0(AiKnownTarget_t* self);
void AiKnownTarget_t_GetAreaReport_0046BBD0(AiKnownTarget_t* self, int32_t* outD8, int32_t* outDC, uint8_t* outE0);
void AiKnownTarget_t_IncrementPursuers_0046BC00(AiKnownTarget_t* self);
void AiKnownTarget_t_DecrementPursuers_0046BC10(AiKnownTarget_t* self);
void AiKnownTarget_t_HandleReport_0046D040(AiKnownTarget_t* self, void* report);
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);

void cAI_LeaderMemoryManager_t_ClearLeaders_004346D0(cAI_LeaderMemoryManager_t* self);
void cAI_LeaderMemoryManager_t_ClearEnemySlot_004345F0(uint8_t* memory, uint8_t slot);
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670(uint8_t* memory, word_t enemyId);
}
// @abi 0x007B4F10 void(ecx,s0)
// @abi 0x007B4D10 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
// @abi 0x007B4DC0 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x0042FC40 void(ecx,s0:b)
// @abi 0x00433C70 eax(s0)
// @abi 0x00430000 al(ecx,s0)
// @abi 0x00432D20 void(ecx,s0:b)
// @abi 0x007B3FF0 void(ecx)
// @abi 0x0042F9E0 void(ecx)
// @abi 0x00433F10 void(ecx,s0)
// @abi 0x007B4140 void(ecx)
// @abi 0x00420100 void(ecx)
// @abi 0x0041F770 eax(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AA0 eax()
// @abi 0x00569AB0 eax(s0)
// @abi 0x0041C4A0 eax()
// @abi 0x007AAFA0 void(s0)
// @abi 0x0046CCF0 void(ecx)
// @abi 0x007CC330 void(ecx,s0)
// @abi 0x0046B9F0 void(ecx)
// @abi 0x007CBF30 void(ecx)
// @abi 0x0046BA40 void(ecx,s0)
// @abi 0x0046BA70 void(ecx)
// @abi 0x0046BB40 eax(ecx,s0)
// @abi 0x007CBFC0 void(ecx)
// @abi 0x0046BBD0 void(ecx,s0,s1,s2)
// @abi 0x0046BC00 void(ecx)
// @abi 0x0046BC10 void(ecx)
// @abi 0x0046D040 void(ecx,s0)
// @abi 0x0041D300 eax(ecx)
// @abi 0x004346D0 void(ecx)
// @abi 0x004345F0 void(s0,s1:b)
// @abi 0x00434670 al(s0,s1)

// ---- cAI_Manager_t: help requests ----

// Withdraws the requests of everyone who has a finished request that nobody took.
// @fn 0x00433A50 void(ecx)
extern "C" void cAI_Manager_t_CancelFinishedRequests_00433A50(cAI_Manager_t* self)
{
    // Removing requests moves the later ones up, so the one after a removed request can be missed.
    for (uint8_t i = 0; i < self->numHelpRequests; i++) {
        HelpRequest* request = &HelpRequests(self)[i];
        if (request->state != REQUEST_FINISHED || request->helperId != 0) {
            continue;
        }
        int32_t ownerId = request->ownerId;
        cAI_Manager_t_RemoveRequestsByOwner_007B4F10(self, ownerId);
        AIEntity_t* owner = g_AiEntities_006E5B74[ownerId];
        if (owner != nullptr) {
            AT(uint8_t, owner, 0x22C) = 0;
        }
    }
}

// ---- cAI_Manager_t: script commands ----

// Script command: a goal to go to a node.
// @fn 0x0041E460 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGotoNode_0041E460(cAI_Manager_t* self, const char* goalName,
                                                                   const char* memberName, int32_t level,
                                                                   const char* nodeName, int32_t speed,
                                                                   int32_t reversePath, int32_t valueBC)
{
    return cAI_Manager_t_DefineGoalGotoNode_007B4D10(self, goalName, memberName, level, nodeName, nullptr, speed,
                                                     reversePath, 0, valueBC);
}

// Script command: a goal to go to a node and face a direction there.
// @fn 0x0043A310 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGotoNodeDirection_0043A310(cAI_Manager_t* self, const char* goalName,
                                                                            const char* memberName, int32_t level,
                                                                            const char* nodeName, Vec4* direction,
                                                                            int32_t speed, int32_t reversePath,
                                                                            int32_t valueBC)
{
    return cAI_Manager_t_DefineGoalGotoNode_007B4D10(self, goalName, memberName, level, nodeName, direction, speed,
                                                     reversePath, 0, valueBC);
}

// ScriptDefineGoalGotoNode with the goal's value B8 set to 1.
// @fn 0x00453F50 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGotoNodeAlt_00453F50(cAI_Manager_t* self, const char* goalName,
                                                                      const char* memberName, int32_t level,
                                                                      const char* nodeName, int32_t speed,
                                                                      int32_t reversePath, int32_t valueBC)
{
    return cAI_Manager_t_DefineGoalGotoNode_007B4D10(self, goalName, memberName, level, nodeName, nullptr, speed,
                                                     reversePath, 1, valueBC);
}

// ScriptDefineGoalGotoNodeDirection with the goal's value B8 set to 1.
// @fn 0x007B5120 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGotoNodeDirectionAlt_007B5120(
    cAI_Manager_t* self, const char* goalName, const char* memberName, int32_t level, const char* nodeName,
    Vec4* direction, int32_t speed, int32_t reversePath, int32_t valueBC)
{
    return cAI_Manager_t_DefineGoalGotoNode_007B4D10(self, goalName, memberName, level, nodeName, direction, speed,
                                                     reversePath, 1, valueBC);
}

// Script command: adds a node to an idle path. An x of 999.99 stands for "no direction".
// @fn 0x00433C30 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptAddIdlePathNodeNoDirection_00433C30(cAI_Manager_t* self, const char* name,
                                                                           const char* nodeName, int32_t a3,
                                                                           int32_t a4)
{
    Vec4 noDirection = {999.99f, 0.0f, 0.0f, 0.0f};
    return cAI_Manager_t_ScriptAddIdlePathNode_007B4DC0(self, name, nodeName, a3, a4, &noDirection);
}

// ---- cAI_Manager_t: gestures ----

// Gives a hunter a gesture for a reaction task. Type 8 clears the gesture; type 0 does nothing
// while another gesture is set.
// @fn 0x00433C80 void(ecx,s0,s1,s2,s3:b)
extern "C" void cAI_Manager_t_SetGesture_00433C80(cAI_Manager_t* self, int32_t entityId, int32_t taskId, int32_t type,
                                                  uint8_t nextType)
{
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    uint8_t index = (uint8_t)(entityId - FIRST_HUNTER_ID);
    if (ped == nullptr) {
        return;
    }
    if (type == GESTURE_NONE) {
        cAI_Manager_t_ClearGesture_0042FC40(self, index);
        ped->scriptedAnimCallback = nullptr;
        return;
    }

    Gesture* gesture = &Gestures(self)[index];
    uint8_t currentType = gesture->type;
    if (type == 0) {
        if (currentType != GESTURE_NONE) {
            return;
        }
    } else if (currentType == 0) {
        ped->scriptedAnimCallback = nullptr;
    }
    cAI_Manager_t_ClearGesture_0042FC40(self, index);
    gesture->nextType = nextType;
    gesture->type = (uint8_t)type;
    gesture->taskId = taskId;
    ped->scriptedAnimCallback = (void*)GestureCallback_00433C70;
}

// ---- cAI_Manager_t: seen entities ----

// Puts an entity and where it is now at the end of the seen list. It is taken out first if it was
// already there; a full list loses its oldest entry.
// @fn 0x00433E10 void(ecx,s0)
extern "C" void cAI_Manager_t_MarkEntitySeen_00433E10(cAI_Manager_t* self, CEntity* entity)
{
    if (entity == nullptr) {
        return;
    }
    uint8_t oldIndex = cAI_Manager_t_FindSeenEntity_00430000(self, entity);
    if (oldIndex != MAX_SEEN_ENTITIES) {
        cAI_Manager_t_RemoveSeenEntity_00432D20(self, oldIndex);
    }
    if (self->numSeenEntities == MAX_SEEN_ENTITIES) {
        cAI_Manager_t_RemoveSeenEntity_00432D20(self, 0);
    }

    SeenEntity* seen = &SeenEntities(self)[self->numSeenEntities];
    seen->entity = entity;
    const float* position = ((Clump_t*)entity->clump)->rootFrame->local.m[3];
    seen->position[0] = position[0];
    seen->position[1] = position[1];
    seen->position[2] = position[2];
    seen->position[3] = position[3];
    self->numSeenEntities++;
}

// ---- cAI_Manager_t: frame update ----

// Forgets the graph connections that are blocked around the player, without opening them again.
// @fn 0x0042E3E0 void(ecx)
extern "C" void cAI_Manager_t_ResetPlayerCoverProbe_0042E3E0(cAI_Manager_t* self)
{
    PtrList_t_Clear_00605A80(&AT(PtrList_t, self, 0xDC0));
    AT(int32_t, self, 0xDD0) = 0;
    AT(int32_t, self, 0xDD4) = 0;
    AT(uint32_t, self, 0xDD8) = 0;
}

// Once a cutscene is over, waits half a second and then lets everyone fight again.
// (004301D0 in the original, reached by a jump from the end of Update.)
static inline void UpdateCutsceneEnd(cAI_Manager_t* self)
{
    int32_t& cutsceneActive = AT(int32_t, self, 0x43C);
    if (!cutsceneActive || !AT(int32_t, self, 0x440) || !g_Unknown_0076F4BC) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (self->resumeCombatTime == 0) {
        self->resumeCombatTime = cGEN_Timer_t_GetTime_00569AA0() + CUTSCENE_END_DELAY_MS;
    } else if (cGEN_Timer_t_HasPassed_00569AB0(self->resumeCombatTime)) {
        self->resumeCombatTime = 0;
        AIEntityManager_t_SetAllowCombatForAll_0041F770((AIEntityManager_t*)self->entityManager, 1);
        cutsceneActive = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Runs the whole AI manager for one frame.
// @fn 0x004344A0 void(ecx)
extern "C" void cAI_Manager_t_Update_004344A0(cAI_Manager_t* self)
{
    // This frame's alert state starts at 0; UpdateAlertSound compares it with the last one.
    AT(int32_t, self, 0x42C) = AT(int32_t, self, 0x428);
    AT(int32_t, self, 0x428) = 0;
    AIEntityManager_t_Update_00420100((AIEntityManager_t*)self->entityManager);
    cAI_Manager_t_UpdateAlertSound_007B3FF0(self);
    cAI_Manager_t_UpdatePriorityRecords_0042F9E0(self);
    cAI_Manager_t_UpdatePlayerCoverProbe_00433F10(self, 0);
    cAI_Manager_t_CancelFinishedRequests_00433A50(self);
    cAI_Manager_t_UpdateExecutionEnd_007B4140(self);
    UpdateCutsceneEnd(self);
}

// Opens the graph connections that were blocked around the player again, without blocking new ones.
// @fn 0x004344F0 void(ecx)
extern "C" void cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(cAI_Manager_t* self)
{
    cAI_Manager_t_UpdatePlayerCoverProbe_00433F10(self, 1);
}

// ---- cAI_LeaderMemoryManager_t: start, stop, update ----

// @fn 0x0045F6A0 void(ecx)
extern "C" void cAI_LeaderMemoryManager_t_Shutdown_0045F6A0(cAI_LeaderMemoryManager_t* self)
{
    if (self->initialised) {
        memset(self->leaderByEntity, NO_SLOT, sizeof(self->leaderByEntity));
        self->initialised = 0;
    }
}

// Updates everything every leader knows about its enemies.
// @fn 0x007B5350 void(ecx)
extern "C" void cAI_LeaderMemoryManager_t_Update_007B5350(cAI_LeaderMemoryManager_t* self)
{
    if (self->numLeaders == 0) {
        return;
    }
    for (int leader = 0; leader < MAX_LEADERS; leader++) {
        cAI_LeaderMemory_t* memory = self->leaders[leader];
        if (memory == nullptr || memory->numEnemies == 0) {
            continue;
        }
        for (int slot = 0; slot < MAX_ENEMIES; slot++) {
            AiKnownTarget_t* enemy = (AiKnownTarget_t*)memory->enemies[slot];
            if (enemy != nullptr) {
                // C6 counts the members in stance 0 or 3, C7 those in stance 1 or 2
                int32_t flag = (&AT(uint8_t, memory, 0xC6))[1] != 0 && (&AT(uint8_t, memory, 0xC6))[0] == 0;
                AiKnownTarget_t_Update_007CC330(enemy, flag);
            }
        }
    }
}

// Makes a new, empty enemy record. A failed allocation is not caught.
// @fn 0x007B5400 eax()
extern "C" AiKnownTarget_t* cAI_LeaderMemoryManager_t_CreateEnemyMemory_007B5400()
{
    AiKnownTarget_t* enemy = CreateAIKnownTarget_0041C4A0();
    AiKnownTarget_t_Init_0046CCF0(enemy);
    return enemy;
}

// Deletes the enemy record in a slot of a leader memory.
// @fn 0x007B5440 void(ecx,s0,s1:b)
extern "C" void cAI_LeaderMemoryManager_t_FreeEnemySlot_007B5440(cAI_LeaderMemoryManager_t* /*self*/,
                                                                 cAI_LeaderMemory_t* memory, uint8_t slot)
{
    AiKnownTarget_t* enemy = EnemyInSlot(memory, slot);
    AiKnownTarget_t_ClearActive_0046B9F0(enemy);
    DeleteAIKnownTarget_007AAFA0(enemy);
    cAI_LeaderMemoryManager_t_ClearEnemySlot_004345F0((uint8_t*)memory, slot);
    memory->numEnemies--;
}

// ---- cAI_LeaderMemoryManager_t: lookups ----

// First free enemy slot of a leader memory; 32 if it is full.
// @fn 0x0043FF4C al(s0)
extern "C" uint8_t cAI_LeaderMemoryManager_t_FindFreeEnemySlot_0043FF4C(cAI_LeaderMemory_t* memory)
{
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        if (memory->enemies[i] == nullptr) {
            return i;
        }
    }
    return MAX_ENEMIES;
}

// Slot of an enemy in a leader memory; 32 if the leader does not know it.
// @fn 0x007B54B0 al(ecx,s0,s1)
extern "C" uint8_t cAI_LeaderMemoryManager_t_FindEnemy_007B54B0(cAI_LeaderMemoryManager_t* /*self*/,
                                                                cAI_LeaderMemory_t* memory, int32_t enemyId)
{
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        cAI_EnemyMemory_t* enemy = memory->enemies[i];
        // 0041D300 returns the word at 14, which is the entity id here
        if (enemy != nullptr && (int32_t)AITask_t_GetTargetId_0041D300((AITask_t*)enemy) == enemyId) {
            return i;
        }
    }
    return MAX_ENEMIES;
}

// First free leader slot; 32 if there is none.
// @fn 0x00434740 al(ecx)
extern "C" uint8_t cAI_LeaderMemoryManager_t_FindFreeLeaderSlot_00434740(cAI_LeaderMemoryManager_t* self)
{
    for (uint8_t i = 0; i < MAX_LEADERS; i++) {
        if (self->leaders[i] == nullptr) {
            return i;
        }
    }
    return MAX_LEADERS;
}

// Slot of a leader's memory; 32 if it has none.
// @fn 0x0041CCC0 al(ecx,s0)
extern "C" uint8_t cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(cAI_LeaderMemoryManager_t* self, int32_t leaderId)
{
    for (uint8_t i = 0; i < MAX_LEADERS; i++) {
        cAI_LeaderMemory_t* memory = self->leaders[i];
        if (memory != nullptr && memory->leaderId == leaderId) {
            return i;
        }
    }
    return MAX_LEADERS;
}

// Forgets which leader each entity belongs to.
// @fn 0x0042B050 void(ecx)
extern "C" void cAI_LeaderMemoryManager_t_ResetEntityToLeaderMap_0042B050(cAI_LeaderMemoryManager_t* self)
{
    memset(self->leaderByEntity, NO_SLOT, sizeof(self->leaderByEntity));
}

// ---- cAI_LeaderMemoryManager_t: leader and enemy pairs ----

// @fn 0x004347B0 void(ecx)
extern "C" void cAI_LeaderMemoryManager_t_ClearPairs_004347B0(cAI_LeaderMemoryManager_t* self)
{
    for (int i = 0; i < MAX_PAIRS; i++) {
        LeaderEnemyPair* pair = &Pairs(self)[i];
        pair->leaderId = 0;
        pair->enemyId = 0;
    }
    self->numPairs = 0;
}

// Adds a pair unless it is already there or the list is full.
// @fn 0x004347E0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_AddPair_004347E0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                           int32_t enemyId)
{
    LeaderEnemyPair* pairs = Pairs(self);
    for (uint8_t i = 0; i < self->numPairs; i++) {
        if (pairs[i].leaderId == leaderId && pairs[i].enemyId == enemyId) {
            return;
        }
    }
    if (self->numPairs == MAX_PAIRS) {
        return;
    }
    pairs[self->numPairs].leaderId = leaderId;
    pairs[self->numPairs].enemyId = enemyId;
    self->numPairs++;
}

// Removes a pair and moves the later ones up.
// @fn 0x00434850 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_RemovePair_00434850(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                              int32_t enemyId)
{
    LeaderEnemyPair* pairs = Pairs(self);
    for (uint8_t i = 0; i < self->numPairs; i++) {
        if (pairs[i].leaderId != leaderId || pairs[i].enemyId != enemyId) {
            continue;
        }
        uint8_t last = i;
        for (uint8_t next = i + 1; next < self->numPairs; next++) {
            pairs[last].leaderId = pairs[next].leaderId;
            pairs[last].enemyId = pairs[next].enemyId;
            last++;
        }
        pairs[last].leaderId = 0;
        pairs[last].enemyId = 0;
        self->numPairs--;
        return;
    }
}

// @fn 0x007B5510 void(ecx)
extern "C" void cAI_LeaderMemoryManager_t_Initialise_007B5510(cAI_LeaderMemoryManager_t* self)
{
    cAI_LeaderMemoryManager_t_ClearLeaders_004346D0(self);
    cAI_LeaderMemoryManager_t_ResetEntityToLeaderMap_0042B050(self);
    cAI_LeaderMemoryManager_t_ClearPairs_004347B0(self);
    AT(int32_t, self, 0x4CC) = 0;
    self->initialised = 1;
}

// ---- cAI_LeaderMemoryManager_t: by leader id ----

// Notes that an entity belongs to a leader. Stores 32, not 41 hex, if the leader is unknown.
// @fn 0x004086A0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEntityLeader_004086A0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                   int32_t entityId)
{
    self->leaderByEntity[entityId] = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
}

// 1 if the leader has a record of the enemy.
// @fn 0x00434950 eax(ecx,s0,s1)
extern "C" int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(cAI_LeaderMemoryManager_t* self,
                                                                      int32_t leaderId, int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == MAX_LEADERS) {
        return 0;
    }
    return cAI_LeaderMemoryManager_t_FindEnemy_007B54B0(self, self->leaders[leaderSlot], enemyId) != MAX_ENEMIES;
}

// The enemy record's player action flag; 0 for an unknown leader. The original does not check that
// the leader knows the enemy: slot 32 would read past the records.
// @fn 0x004B9DA0 eax(ecx,s0,s1)
extern "C" int32_t cAI_LeaderMemoryManager_t_GetEnemyPlayerActionFlag_004B9DA0(cAI_LeaderMemoryManager_t* self,
                                                                               int32_t leaderId, int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == MAX_LEADERS) {
        return 0;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    uint8_t enemySlot = cAI_LeaderMemoryManager_t_FindEnemy_007B54B0(self, memory, enemyId);
    return EnemyInSlot(memory, enemySlot)->playerActionFlag;
}

// Who reported the area an enemy is in. Returns 0, and leaves reporterId alone, if the leader or the
// enemy is unknown.
// @fn 0x007B5630 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_LeaderMemoryManager_t_GetEnemyMemoryE4_007B5630(cAI_LeaderMemoryManager_t* self,
                                                                       int32_t leaderId, int32_t enemyId,
                                                                       int32_t* reporterId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == MAX_LEADERS) {
        return 0;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    uint8_t enemySlot = memory->enemyByEntity[enemyId];
    if (enemySlot == NO_SLOT) {
        return 0;
    }
    return AiKnownTarget_t_GetAreaReporter_0046BB40(EnemyInSlot(memory, enemySlot), reporterId);
}

// Acknowledges the area report about an enemy. The original does not check that the enemy is known.
// @fn 0x007B56A0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_StartMemoryTimer_007B56A0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                    int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot != MAX_LEADERS) {
        cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
        AiKnownTarget_t_AcknowledgeAreaReport_007CBFC0(EnemyInSlot(memory, memory->enemyByEntity[enemyId]));
    }
}

// Reads the area report about an enemy (two words and the low byte of the area id);
// the outputs stay as they are if there is no record.
// @fn 0x007B5710 void(ecx,s0,s1,s2,s3,s4)
extern "C" void cAI_LeaderMemoryManager_t_GetMemoryD8_007B5710(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                               int32_t enemyId, int32_t* outD8, int32_t* outDC,
                                                               uint8_t* outE0)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == MAX_LEADERS) {
        return;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    uint8_t enemySlot = memory->enemyByEntity[enemyId];
    // The original reads the record before it checks the slot, which makes no difference.
    if (enemySlot != NO_SLOT && EnemyInSlot(memory, enemySlot) != nullptr) {
        AiKnownTarget_t_GetAreaReport_0046BBD0(EnemyInSlot(memory, enemySlot), outD8, outDC, outE0);
    }
}

// One more hunter is after the enemy. The original does not check that the enemy is known.
// @fn 0x007B5780 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_IncrementMemoryUsers_007B5780(cAI_LeaderMemoryManager_t* self,
                                                                        int32_t leaderId, int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot != MAX_LEADERS) {
        cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
        AiKnownTarget_t_IncrementPursuers_0046BC00(EnemyInSlot(memory, memory->enemyByEntity[enemyId]));
    }
}

// One hunter less is after the enemy.
// @fn 0x007B57D0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_DecrementMemoryUsers_007B57D0(cAI_LeaderMemoryManager_t* self,
                                                                        int32_t leaderId, int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == MAX_LEADERS) {
        return;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    uint8_t enemySlot = memory->enemyByEntity[enemyId];
    if (enemySlot != NO_SLOT) {
        AiKnownTarget_t_DecrementPursuers_0046BC10(EnemyInSlot(memory, enemySlot));
    }
}

// ---- One leader memory ----

// Empties all enemy slots without deleting the records.
// @fn 0x00460AF0 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_ClearEnemySlots_00460AF0(cAI_LeaderMemoryManager_t* /*self*/,
                                                                   cAI_LeaderMemory_t* memory)
{
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        cAI_LeaderMemoryManager_t_ClearEnemySlot_004345F0((uint8_t*)memory, i);
    }
}

// Stores an enemy record in the first free slot. The original does not check for a full memory:
// slot 32 would overwrite the enemy count and part of the map.
// @fn 0x004807F0 void(s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_AddEnemy_004807F0(cAI_LeaderMemory_t* memory, cAI_EnemyMemory_t* enemy)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_FindFreeEnemySlot_0043FF4C(memory);
    cAI_EnemyMemory_t** enemies = memory->enemies;
    enemies[slot] = enemy;
    memory->numEnemies++;
}

// The functions below look the enemy up in the map and do not check that it is there.

// @fn 0x007B5820 void(s0,s1,s2)
extern "C" void cAI_LeaderMemoryManager_t_ReportInstructionInLeader_007B5820(cAI_LeaderMemory_t* memory,
                                                                             int32_t enemyId, void* report)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670((uint8_t*)memory, enemyId);
    AiKnownTarget_t_HandleReport_0046D040(EnemyInSlot(memory, slot), report);
}

// @fn 0x0042E2F0 void(s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEnemyFlag38InLeader_0042E2F0(cAI_LeaderMemory_t* memory, int32_t enemyId)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670((uint8_t*)memory, enemyId);
    AT(int32_t, EnemyInSlot(memory, slot), 0x38) = 1;
}

// Makes the enemy count as visible for a short time.
// @fn 0x00460CA0 void(s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEnemyTemporaryFlag30InLeader_00460CA0(cAI_LeaderMemory_t* memory,
                                                                                   int32_t enemyId)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670((uint8_t*)memory, enemyId);
    AiKnownTarget_t_StartLoseSightTimer_007CBF30(EnemyInSlot(memory, slot));
}

// @fn 0x007B5860 void(s0,s1,s2)
extern "C" void cAI_LeaderMemoryManager_t_UpgradeEnemyKnowledgeInLeader_007B5860(cAI_LeaderMemory_t* memory,
                                                                                 int32_t enemyId, int32_t sourceId)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670((uint8_t*)memory, enemyId);
    AiKnownTarget_t_SetEvidenceSource_0046BA40(EnemyInSlot(memory, slot), sourceId);
}

// Asks for the evidence against the enemy to be cleared.
// @fn 0x0041EA10 void(s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEnemyFlag64InLeader_0041EA10(cAI_LeaderMemory_t* memory, int32_t enemyId)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670((uint8_t*)memory, enemyId);
    AiKnownTarget_t_RequestClearEvidence_0046BA70(EnemyInSlot(memory, slot));
}

// Records in which slot of the leader memory an enemy is.
// @fn 0x00423420 void(s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_MapEnemy_00423420(cAI_LeaderMemory_t* memory, int32_t enemyId)
{
    // The manager is not passed here, and FindEnemy does not use it.
    memory->enemyByEntity[enemyId] = cAI_LeaderMemoryManager_t_FindEnemy_007B54B0(nullptr, memory, enemyId);
}
