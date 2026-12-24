// AI bookkeeping: what each pack leader knows about its enemies, the list of recently
// finished task ids, and the perform (animation, action, speech) tasks and sequences.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/aAI_PerformTask.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_EnemyMemory_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_LeaderMemory_t.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/cAI_PerformTaskAudio.h"
#include "mh2/classes/cAI_PerformTaskQueue_t.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_aAI_PerformTask_0063CEA4[];

word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t duration);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

uint8_t cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(cAI_LeaderMemoryManager_t* self, int32_t leaderId);
uint8_t cAI_LeaderMemoryManager_t_FindFreeLeaderSlot_00434740(cAI_LeaderMemoryManager_t* self);
void cAI_LeaderMemoryManager_t_ClearEnemySlots_00460AF0(cAI_LeaderMemoryManager_t* self, cAI_LeaderMemory_t* memory);
cAI_EnemyMemory_t* cAI_LeaderMemoryManager_t_CreateEnemyMemory_007B5400();
void cAI_LeaderMemoryManager_t_AddEnemy_004807F0(cAI_LeaderMemory_t* memory, cAI_EnemyMemory_t* enemy);
void cAI_LeaderMemoryManager_t_MapEnemy_00423420(cAI_LeaderMemory_t* memory, int32_t enemyId);
uint8_t cAI_LeaderMemoryManager_t_FindEnemy_007B54B0(cAI_LeaderMemoryManager_t* self, cAI_LeaderMemory_t* memory,
                                                     int32_t enemyId);
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670(uint8_t* memory, word_t enemyId);
void cAI_LeaderMemoryManager_t_UnmapEnemy_00434D40(uint8_t* memory, word_t enemyId);
void cAI_LeaderMemoryManager_t_FreeEnemySlot_007B5440(cAI_LeaderMemoryManager_t* self, cAI_LeaderMemory_t* memory,
                                                      uint8_t slot);
void cAI_LeaderMemoryManager_t_AddPair_004347E0(cAI_LeaderMemoryManager_t* self, int32_t leaderId, int32_t enemyId);
void cAI_LeaderMemoryManager_t_RemovePair_00434850(cAI_LeaderMemoryManager_t* self, int32_t leaderId, int32_t enemyId);
void cAI_LeaderMemoryManager_t_ReportInstructionInLeader_007B5820(cAI_LeaderMemory_t* memory, int32_t enemyId,
                                                                  AITaskParams_t* report);
void cAI_LeaderMemoryManager_t_SetEnemyFlag38InLeader_0042E2F0(cAI_LeaderMemory_t* memory, int32_t enemyId);
void cAI_LeaderMemoryManager_t_SetEnemyTemporaryFlag30InLeader_00460CA0(cAI_LeaderMemory_t* memory, int32_t enemyId);
void cAI_LeaderMemoryManager_t_UpgradeEnemyKnowledgeInLeader_007B5860(cAI_LeaderMemory_t* memory, int32_t enemyId,
                                                                      int32_t sourceId);
void cAI_LeaderMemoryManager_t_SetEnemyFlag64InLeader_0041EA10(cAI_LeaderMemory_t* memory, int32_t enemyId);
AIContactInfo_t* cAI_LeaderMemoryManager_t_FillEnemyInfo_007B5AB0(cAI_LeaderMemory_t* memory, uint8_t slot,
                                                                  AIContactInfo_t* info);
void ColArchetype_t_SetLines_004D0990(ColArchetype_t* self, word_t value);
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);

void cAI_UniqueIdManager_t_ClearEntry_004351B0(cAI_UniqueIdManager_t* self, uint8_t slot);

void aAI_PerformTask_ClearActiveQueue_00435430(aAI_PerformTask* self);
void cAI_PerformTaskQueue_t_SkipCurrentGroup_007B7F90(cAI_PerformTaskQueue_t* self);
int32_t cAI_PerformTaskQueue_t_HasPendingCommsStart_004386D0(cAI_PerformTaskQueue_t* self, int32_t* priority);
void cAI_PerformTaskQueue_t_Cancel_00438E30(cAI_PerformTaskQueue_t* self, int32_t taskId);
void cAI_PerformTaskQueue_t_Initialise_007B8120(cAI_PerformTaskQueue_t* self, cAI_PerformSequence_t* sequence,
                                                AIEntity_t* owner, cAI_PerformTaskAction* actionTask,
                                                cAI_PerformTaskAnim* animTask, cAI_PerformTaskAudio* audioTask);
void cAI_PerformTaskQueue_t_Shutdown_00438E20(cAI_PerformTaskQueue_t* self);
void cAI_PerformTaskQueue_t_AddInstruction_007B7F40(cAI_PerformTaskQueue_t* self, int32_t taskId, int32_t entryType,
                                                    AITaskParams_t* params);
cAI_PerformTaskQueue_t* CreateAIPerformTaskQueue_0041C460();
void DeleteAIPerformTaskQueue_004B2750(cAI_PerformTaskQueue_t* queue);
void cAI_PerformManager_t_OnTaskCancelled_00438080(cAI_PerformManager_t* self, int32_t taskId);
void cAI_PerformManager_t_OnTaskComplete_007B8A20(cAI_PerformManager_t* self, int32_t taskId);

AITaskParams_t* CreateAITaskParams_0041C540();
void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type);
void AITaskParams_t_CopyCommon_007AEF30(AITaskParams_t* self, AITaskParams_t* source);
void AITaskParams_t_CopyPathData_007AEFA0(AITaskParams_t* self, AITaskParams_t* source);
}
// @abi 0x0041CCC0 al(ecx,s0)
// @abi 0x00434740 al(ecx)
// @abi 0x00460AF0 void(ecx,s0)
// @abi 0x007B5400 eax()
// @abi 0x004807F0 void(s0,s1)
// @abi 0x00423420 void(s0,s1)
// @abi 0x007B54B0 al(ecx,s0,s1)
// @abi 0x007B5440 void(ecx,s0,s1:b)
// @abi 0x004347E0 void(ecx,s0,s1)
// @abi 0x00434850 void(ecx,s0,s1)
// @abi 0x007B5820 void(s0,s1,s2)
// @abi 0x0042E2F0 void(s0,s1)
// @abi 0x00460CA0 void(s0,s1)
// @abi 0x007B5860 void(s0,s1,s2)
// @abi 0x0041EA10 void(s0,s1)
// @abi 0x007B5AB0 eax(s0,s1:b,s2)
// @abi 0x007B7F90 void(ecx)
// @abi 0x004386D0 eax(ecx,s0)
// @abi 0x00438E30 void(ecx,s0)
// @abi 0x007B8120 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x007B7F40 void(ecx,s0,s1,s2)
// @abi 0x0041C460 eax()
// @abi 0x004B2750 void(s0)
// @abi 0x00438080 void(ecx,s0)
// @abi 0x007B8A20 void(ecx,s0)
// @abi 0x0041C540 eax()
// @abi 0x0045C990 void(ecx,s0)
// @abi 0x007AEF30 void(ecx,s0)
// @abi 0x007AEFA0 void(ecx,s0)

namespace {
const int32_t kMaxLeaders = 32;        // FindLeader returns this for "not found"
const int32_t kMaxEnemies = 32;        // the same for FindEnemy
const uint8_t kNoEnemySlot = 0x41;     // unused entry of enemyByEntity
const uint8_t kNumFinishedIds = 0xFF;  // also the "not found" slot
const int32_t kNoPriority = 9;
const int32_t kNoTask = 0x15;

// One entry of the finished id list, at cAI_UniqueIdManager_t+4.
struct FinishedId {
    int32_t id;  // 0 is free
    uint32_t expiryTime;
};

FinishedId* FinishedIds(cAI_UniqueIdManager_t* self)
{
    return &AT(FinishedId, self, 0x4);
}
}  // namespace

// Leader memories --------------------------------------------------------------------------------

// Empties a leader memory: no leader, no enemies, no entity mapped to an enemy slot.
// @fn 0x007B58B0 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_InitLeaderMemory_007B58B0(cAI_LeaderMemoryManager_t* self,
                                                                    cAI_LeaderMemory_t* memory)
{
    memory->leaderId = 0;
    cAI_LeaderMemoryManager_t_ClearEnemySlots_00460AF0(self, memory);
    memory->numEnemies = 0;
    (&AT(uint8_t, memory, 0xC6))[0] = 0;
    (&AT(uint8_t, memory, 0xC6))[1] = 0;
    memset(memory->enemyByEntity, kNoEnemySlot, sizeof(memory->enemyByEntity));
}

// Stores a leader memory in the first free slot. The original does not check for a full table.
// @fn 0x00468180 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_AddLeaderMemory_00468180(cAI_LeaderMemoryManager_t* self,
                                                                   cAI_LeaderMemory_t* memory)
{
    uint8_t slot = cAI_LeaderMemoryManager_t_FindFreeLeaderSlot_00434740(self);
    self->leaders[slot] = memory;
    self->numLeaders++;
}

// Gives a leader a memory of an enemy. Entity 2 is left out while the word at 4CC is set (?).
// @fn 0x007B5920 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_AddEnemyMemory_007B5920(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                  int32_t enemyId)
{
    if (enemyId == 2 && AT(int32_t, self, 0x4CC) != 0) {
        return;
    }
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == kMaxLeaders) {
        return;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    cAI_EnemyMemory_t* enemy = cAI_LeaderMemoryManager_t_CreateEnemyMemory_007B5400();
    // Sets enemy->entityId; the linker merged that setter with ColArchetype_t::SetLines.
    ColArchetype_t_SetLines_004D0990((ColArchetype_t*)enemy, enemyId);
    cAI_LeaderMemoryManager_t_AddEnemy_004807F0(memory, enemy);
    cAI_LeaderMemoryManager_t_MapEnemy_00423420(memory, enemyId);
}

// Makes a leader forget an enemy and frees the memory of it.
// @fn 0x0048DEE0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_RemoveEnemyMemory_0048DEE0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                     int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == kMaxLeaders) {
        return;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    uint8_t enemySlot = cAI_LeaderMemoryManager_t_GetEnemyIndex_00434670((uint8_t*)memory, enemyId);
    cAI_LeaderMemoryManager_t_UnmapEnemy_00434D40((uint8_t*)memory, enemyId);
    cAI_LeaderMemoryManager_t_FreeEnemySlot_007B5440(self, memory, enemySlot);
}

// Records that an entity is an enemy of a leader: its memory and the leader/enemy pair.
// @fn 0x004681D0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_AddLeaderEnemy_004681D0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                  int32_t enemyId)
{
    cAI_LeaderMemoryManager_t_AddEnemyMemory_007B5920(self, leaderId, enemyId);
    cAI_LeaderMemoryManager_t_AddPair_004347E0(self, leaderId, enemyId);
}

// Undoes AddLeaderEnemy.
// @fn 0x007B59D0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_RemoveLeaderEnemy_007B59D0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                     int32_t enemyId)
{
    cAI_LeaderMemoryManager_t_RemoveEnemyMemory_0048DEE0(self, leaderId, enemyId);
    cAI_LeaderMemoryManager_t_RemovePair_00434850(self, leaderId, enemyId);
}

// The next five pass a request on to the leader's memory of one enemy. None of them checks that
// the leader was found: for an unknown one the original reads past the end of the leader table.

// Hands a report about an enemy to the leader's memory of it.
// @fn 0x0041F3C0 void(ecx,s0,s1,s2)
extern "C" void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                     int32_t enemyId, AITaskParams_t* report)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    cAI_LeaderMemoryManager_t_ReportInstructionInLeader_007B5820(self->leaders[leaderSlot], enemyId, report);
}

// Sets the flag at 38 of the leader's memory of an enemy.
// @fn 0x00469270 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                  int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    cAI_LeaderMemoryManager_t_SetEnemyFlag38InLeader_0042E2F0(self->leaders[leaderSlot], enemyId);
}

// Marks an enemy as in sight for a short time.
// @fn 0x007B5A20 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEnemyTemporaryFlag30_007B5A20(cAI_LeaderMemoryManager_t* self,
                                                                           int32_t leaderId, int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    cAI_LeaderMemoryManager_t_SetEnemyTemporaryFlag30InLeader_00460CA0(self->leaders[leaderSlot], enemyId);
}

// Raises what the leader knows about an enemy, naming the entity that saw it.
// @fn 0x007B5A70 void(ecx,s0,s1,s2)
extern "C" void cAI_LeaderMemoryManager_t_UpgradeEnemyKnowledge_007B5A70(cAI_LeaderMemoryManager_t* self,
                                                                         int32_t leaderId, int32_t enemyId,
                                                                         int32_t sourceId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    cAI_LeaderMemoryManager_t_UpgradeEnemyKnowledgeInLeader_007B5860(self->leaders[leaderSlot], enemyId, sourceId);
}

// Asks for the leader's evidence about an enemy to be cleared.
// @fn 0x00437EB0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEnemyFlag64_00437EB0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                  int32_t enemyId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    cAI_LeaderMemoryManager_t_SetEnemyFlag64InLeader_0041EA10(self->leaders[leaderSlot], enemyId);
}

// Allocates an empty leader memory. The original does not check the allocation.
// @fn 0x0046CF50 eax(ecx)
extern "C" cAI_LeaderMemory_t* cAI_LeaderMemoryManager_t_CreateLeaderMemory_0046CF50(cAI_LeaderMemoryManager_t* self)
{
    cAI_LeaderMemory_t* memory = (cAI_LeaderMemory_t*)Mem_Alloc_00580ED0(sizeof(cAI_LeaderMemory_t));
    cAI_LeaderMemoryManager_t_InitLeaderMemory_007B58B0(self, memory);
    return memory;
}

// Starts keeping a memory for a new leader.
// @fn 0x00468D60 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_AddLeader_00468D60(cAI_LeaderMemoryManager_t* self, int32_t leaderId)
{
    cAI_LeaderMemory_t* memory = cAI_LeaderMemoryManager_t_CreateLeaderMemory_0046CF50(self);
    memory->leaderId = leaderId;
    cAI_LeaderMemoryManager_t_AddLeaderMemory_00468180(self, memory);
}

// Forgets a leader: removes all its enemies, then frees its memory.
// Like the original, does not check that the leader was found.
// @fn 0x00435100 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_RemoveLeader_00435100(cAI_LeaderMemoryManager_t* self, int32_t leaderId)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    int32_t storedId = memory->leaderId;
    for (int32_t i = 0; i < kMaxEnemies; i++) {
        cAI_EnemyMemory_t* enemy = memory->enemies[i];
        if (enemy) {
            // Reads enemy->entityId; a getter shared with AITask_t.
            int32_t enemyId = (int32_t)AITask_t_GetTargetId_0041D300((AITask_t*)enemy);
            cAI_LeaderMemoryManager_t_RemoveLeaderEnemy_007B59D0(self, storedId, enemyId);
        }
    }
    Mem_Free_00580EF0(self->leaders[leaderSlot]);
    self->leaders[leaderSlot] = nullptr;
    self->numLeaders--;
}

// Fills in what a leader knows about an enemy (a new record is made when info is null).
// Returns the record, or null when the leader or the enemy is unknown.
// @fn 0x00435160 eax(ecx,s0,s1,s2)
extern "C" AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(cAI_LeaderMemoryManager_t* self,
                                                                            int32_t leaderId, int32_t enemyId,
                                                                            AIContactInfo_t* info)
{
    uint8_t leaderSlot = cAI_LeaderMemoryManager_t_FindLeader_0041CCC0(self, leaderId);
    if (leaderSlot == kMaxLeaders) {
        return nullptr;
    }
    cAI_LeaderMemory_t* memory = self->leaders[leaderSlot];
    uint8_t enemySlot = cAI_LeaderMemoryManager_t_FindEnemy_007B54B0(self, memory, enemyId);
    if (enemySlot == kMaxEnemies) {
        return nullptr;
    }
    return cAI_LeaderMemoryManager_t_FillEnemyInfo_007B5AB0(memory, enemySlot, info);
}

// Finished ids -----------------------------------------------------------------------------------

// @fn 0x00435190 void(ecx)
extern "C" void cAI_UniqueIdManager_t_Shutdown_00435190(cAI_UniqueIdManager_t* self)
{
    if (self->initialised) {
        self->initialised = 0;
    }
}

// Puts an id in the first free entry, to be dropped after duration preset 3. Does nothing when full.
// @fn 0x004351D0 void(ecx,s0)
extern "C" void cAI_UniqueIdManager_t_AddFinishedId_004351D0(cAI_UniqueIdManager_t* self, int32_t id)
{
    FinishedId* entries = FinishedIds(self);
    for (uint8_t i = 0; i < kNumFinishedIds; i++) {
        if (entries[i].id == 0) {
            cGEN_Timer_t timer;
            entries[i].id = id;
            cGEN_Timer_t_Ctor_00569A90(&timer);
            entries[i].expiryTime = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(3);
            self->numFinished++;
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return;
        }
    }
}

// @fn 0x00435240 void(ecx,s0:b)
extern "C" void cAI_UniqueIdManager_t_RemoveEntry_00435240(cAI_UniqueIdManager_t* self, uint8_t slot)
{
    cAI_UniqueIdManager_t_ClearEntry_004351B0(self, slot);
    self->numFinished--;
}

// Returns the entry that holds an id, or 0xFF. Stops once it has seen as many used entries as there are.
// @fn 0x00437780 al(ecx,s0)
extern "C" uint8_t cAI_UniqueIdManager_t_FindEntry_00437780(cAI_UniqueIdManager_t* self, int32_t id)
{
    const FinishedId* entries = FinishedIds(self);
    uint8_t numSeen = 0;
    for (uint8_t i = 0; i < kNumFinishedIds; i++) {
        if (entries[i].id == 0) {
            continue;
        }
        if (entries[i].id == id) {
            return i;
        }
        numSeen++;
        if (numSeen == self->numFinished) {
            break;
        }
    }
    return 0xFF;
}

// Drops the ids whose time is up.
// @fn 0x007B5C70 void(ecx)
extern "C" void cAI_UniqueIdManager_t_ExpireEntries_007B5C70(cAI_UniqueIdManager_t* self)
{
    FinishedId* entries = FinishedIds(self);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    for (uint8_t i = 0; i < kNumFinishedIds; i++) {
        if (entries[i].id != 0 && cGEN_Timer_t_HasPassed_00569AB0(entries[i].expiryTime)) {
            cAI_UniqueIdManager_t_RemoveEntry_00435240(self, i);
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Notes that the task with this id is done, after dropping the old ones.
// @fn 0x0045F600 void(ecx,s0)
extern "C" void cAI_UniqueIdManager_t_ReportFinished_0045F600(cAI_UniqueIdManager_t* self, int32_t id)
{
    cAI_UniqueIdManager_t_ExpireEntries_007B5C70(self);
    cAI_UniqueIdManager_t_AddFinishedId_004351D0(self, id);
}

// @fn 0x0043AF00 eax(ecx,s0)
extern "C" int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(cAI_UniqueIdManager_t* self, int32_t id)
{
    return cAI_UniqueIdManager_t_FindEntry_00437780(self, id) != 0xFF;
}

// Returns nothing: eax is left over from the callees, and the one caller that seems to read it
// (007AD630) only saves and restores it around moved code.
// @fn 0x00435350 void(ecx,s0)
extern "C" void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(cAI_UniqueIdManager_t* self, int32_t id)
{
    uint8_t slot = cAI_UniqueIdManager_t_FindEntry_00437780(self, id);
    if (slot != 0xFF) {
        cAI_UniqueIdManager_t_RemoveEntry_00435240(self, slot);
    }
}

// @fn 0x007B5D10 void(ecx)
extern "C" void cAI_UniqueIdManager_t_ClearEntries_007B5D10(cAI_UniqueIdManager_t* self)
{
    for (uint8_t i = 0; i < kNumFinishedIds; i++) {
        cAI_UniqueIdManager_t_ClearEntry_004351B0(self, i);
    }
    self->numFinished = 0;
}

// @fn 0x004233D0 void(ecx)
extern "C" void cAI_UniqueIdManager_t_Initialise_004233D0(cAI_UniqueIdManager_t* self)
{
    self->lastId = 0;
    cAI_UniqueIdManager_t_ClearEntries_007B5D10(self);
    self->initialised = 1;
}

// Perform tasks ----------------------------------------------------------------------------------

// Registers a queue that may use this task; there is room for two, a third is ignored.
// @fn 0x004353E0 void(ecx,s0)
extern "C" void aAI_PerformTask_AddQueue_004353E0(aAI_PerformTask* self, cAI_PerformTaskQueue_t* queue)
{
    for (uint8_t i = 0; i < 2; i++) {
        if (self->queues[i] == nullptr) {
            self->queues[i] = queue;
            return;
        }
    }
}

// Whether it is this queue's turn to use the task: of the queues with a pending start, the one
// with the highest priority value wins, the first one on a tie.
// @fn 0x00435440 eax(ecx,s0)
extern "C" int32_t aAI_PerformTask_CanTaskStart_00435440(aAI_PerformTask* self, cAI_PerformTaskQueue_t* queue)
{
    if (self->priority != kNoPriority && self->priority < 0) {
        cAI_PerformTaskQueue_t_SkipCurrentGroup_007B7F90(self->activeQueue);
    }

    int32_t best = -1;
    int32_t bestPriority = kNoPriority;
    for (int32_t i = 0; i < 2; i++) {
        if (self->queues[i] == nullptr) {
            continue;
        }
        int32_t priority = kNoPriority;
        if (!cAI_PerformTaskQueue_t_HasPendingCommsStart_004386D0(self->queues[i], &priority)) {
            continue;
        }
        if (bestPriority == kNoPriority || (priority != kNoPriority && priority > bestPriority)) {
            bestPriority = priority;
            best = i;
        }
    }

    // With no candidate the original indexes the table with -1, which is the field before it.
    const void* winner = best >= 0 ? (const void*)self->queues[best] : (const void*)self->owner_C;
    return winner == queue;
}

// @fn 0x004354D0 void(ecx,s0)
extern "C" void aAI_PerformTask_StartQueue_004354D0(aAI_PerformTask* self, cAI_PerformTaskQueue_t* queue)
{
    aAI_PerformTask_ClearActiveQueue_00435430(self);
    self->activeQueue = queue;
}

// Clears the task, but only while the field at 4 is not set.
// @fn 0x00435510 void(ecx)
extern "C" void aAI_PerformTask_Reset_00435510(aAI_PerformTask* self)
{
    if (self->owner) {
        return;
    }
    self->owner_C = nullptr;
    self->entryId = 0;
    self->taskType = 3;
    self->queues[0] = nullptr;
    self->queues[1] = nullptr;
    aAI_PerformTask_ClearActiveQueue_00435430(self);
}

// @fn 0x00435530 eax(ecx)
extern "C" aAI_PerformTask* aAI_PerformTask_Construct_00435530(aAI_PerformTask* self)
{
    self->vtable = (void**)vt_aAI_PerformTask_0063CEA4;
    self->owner = nullptr;
    aAI_PerformTask_Reset_00435510(self);
    return self;
}

// @fn 0x00435550 eax(ecx,s0:b)
extern "C" aAI_PerformTask* aAI_PerformTask_ScalarDeletingDestructor_00435550(aAI_PerformTask* self, uint8_t flags)
{
    self->vtable = (void**)vt_aAI_PerformTask_0063CEA4;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Perform sequences ------------------------------------------------------------------------------

// Cancels what the sequence is doing, if anything.
// @fn 0x00453AF0 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_CancelTask_00453AF0(cAI_PerformSequence_t* self, int32_t taskId)
{
    if (self->taskType == kNoTask) {
        return;
    }
    cAI_PerformTaskQueue_t_Cancel_00438E30(self->queue, taskId);
    self->taskType = kNoTask;
    self->taskId = 0;
}

// Whether the sequence's animation player is active with this animation. The first argument is
// compared with the player's field 18 (?).
// @fn 0x004355C0 eax(ecx,s0,s1)
extern "C" int32_t cAI_PerformSequence_t_IsPlayingAnim_004355C0(cAI_PerformSequence_t* self, int32_t value18,
                                                                int32_t animId)
{
    if (!self->queue) {
        return 0;
    }
    cAI_PerformTaskAnim* animTask = self->queue->animTask;
    if (!animTask) {
        return 0;
    }
    cAI_AnimPlayer_t* player = (cAI_AnimPlayer_t*)animTask->performer;
    if (!player || !player->active) {
        return 0;
    }
    return AT(int32_t, player, 0x18) == value18 && player->animId == animId;
}

// @fn 0x00463D20 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_OnTaskCancelled_00463D20(cAI_PerformSequence_t* self, int32_t taskId)
{
    cAI_PerformManager_t_OnTaskCancelled_00438080(self->manager, taskId);
    self->taskType = kNoTask;
    self->taskId = 0;
}

// @fn 0x004A3520 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_OnTaskComplete_004A3520(cAI_PerformSequence_t* self, int32_t taskId)
{
    cAI_PerformManager_t_OnTaskComplete_007B8A20(self->manager, taskId);
    self->taskType = kNoTask;
    self->taskId = 0;
}

// Clears the sequence unless it is initialised.
// @fn 0x00435640 void(ecx)
extern "C" void cAI_PerformSequence_t_Construct_00435640(cAI_PerformSequence_t* self)
{
    if (self->initialised) {
        return;
    }
    self->manager = nullptr;
    self->owner = nullptr;
    self->queue = nullptr;
    self->taskType = kNoTask;
    self->taskId = 0;
}

// Creates the sequence's queue on top of the three shared tasks.
// @fn 0x0044BB10 void(ecx,s0,s1,s2)
extern "C" void cAI_PerformSequence_t_CreateQueue_0044BB10(cAI_PerformSequence_t* self,
                                                           cAI_PerformTaskAction* actionTask,
                                                           cAI_PerformTaskAnim* animTask,
                                                           cAI_PerformTaskAudio* audioTask)
{
    cAI_PerformTaskQueue_t* queue = CreateAIPerformTaskQueue_0041C460();
    self->queue = queue;
    cAI_PerformTaskQueue_t_Initialise_007B8120(queue, self, self->owner, actionTask, animTask, audioTask);
}

// @fn 0x004AAE00 void(ecx)
extern "C" void cAI_PerformSequence_t_DestroyQueue_004AAE00(cAI_PerformSequence_t* self)
{
    cAI_PerformTaskQueue_t_Shutdown_00438E20(self->queue);
    DeleteAIPerformTaskQueue_004B2750(self->queue);
    self->queue = nullptr;
}

// Allocates the parameters of an instruction. The argument is the caller's source line, a debug
// leftover that is not used.
// @fn 0x00428030 eax(s0)
extern "C" AITaskParams_t* CreateInstruction_00428030(int32_t /*sourceLine*/)
{
    return CreateAITaskParams_0041C540();
}

// Queues an instruction to follow the path described by source.
// @fn 0x007B5D50 void(ecx,s0)
extern "C" void cAI_PerformSequence_t_AddFollowPath_007B5D50(cAI_PerformSequence_t* self, AITaskParams_t* source)
{
    AITaskParams_t* params = CreateInstruction_00428030(812);
    AITaskParams_t_Init_0045C990(params, 3);
    AITaskParams_t_CopyCommon_007AEF30(params, source);
    AT(int32_t, params, 0x60) = AT(int32_t, source, 0x60);
    AT(int32_t, params, 0x38) = 2;
    AITaskParams_t_CopyPathData_007AEFA0(params, source);
    cAI_PerformTaskQueue_t_AddInstruction_007B7F40(self->queue, self->taskId, 0, params);
}
