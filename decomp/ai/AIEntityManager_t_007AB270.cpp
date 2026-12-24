// Speech instruction lists (aAI_CommsInstructions), tasks (AITask_t) and most of the
// AIEntityManager_t operations that take entity names from the level scripts.
//
// The manager keeps up to 48 entries (name + AIEntity_t). A leader owns a pack made of
// subpacks; each subpack has a list of areas it may use, kept in the manager.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/AICommsInstruction_t.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/aAI_CommsInstructions.h"
#include "mh2/classes/aAI_EntityInterface.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"

enum {
    MAX_INSTRUCTIONS = 16,
    INSTRUCTION_PHRASE = 1,
    INSTRUCTION_PHRASE_WITH_NAME = 5,
    NAME_KIND_SERVANT = 0,
    NAME_KIND_AREA = 1,

    TASK_PHRASE = 0x0F,  // AITaskParams_t type: says one phrase
    TASK_PARAMS_KIND_DEFAULT = 0x15,

    MAX_ENTITIES = 48,
    ENTITY_INDEX_NONE = 0x30,

    SUBPACK_NONE = 0x21,
    MAX_SUBPACK_AREAS = 16,
    AREA_NONE = 0xFF,
};

// The areas one subpack may use; the manager has an array of these at +CD.
struct SubpackAreas {
    uint8_t areaIds[MAX_SUBPACK_AREAS];
    uint8_t count;
};
static_assert(sizeof(SubpackAreas) == 0x11, "SubpackAreas size");

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern CEntity* g_AiPeds_006E5A70[];     // game entity of each AI id
extern AIEntity_t* g_AiEntities_006E5B74[];   // AI side of each AI id
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t vt_CGunPerception_0063BDC8[];
extern uint8_t vt_CItemPerception_0063BDD0[];
extern uint8_t vt_aAI_EntityInterface_0063BDDC[];

void Mem_Free_00580EF0(void* memory);

// @abi 0x007AB040 eax()
AICommsInstruction_t* CreateCommsInstruction_007AB040();
// @abi 0x0041CC80 void(ecx,s0)
void aAI_CommsInstructions_AppendInstruction_0041CC80(aAI_CommsInstructions* self, AICommsInstruction_t* instruction);
// @abi 0x0041CC30 void(ecx,s0:b)
void aAI_CommsInstructions_ClearInstruction_0041CC30(aAI_CommsInstructions* self, uint8_t index);
// @abi 0x004CC110 void(ecx,s0:b)
void aAI_CommsInstructions_FreeInstruction_004CC110(aAI_CommsInstructions* self, uint8_t index);
// @abi 0x007AB130 void(ecx,s0,s1)
void aAI_CommsInstructions_SetServantName_007AB130(aAI_CommsInstructions* self, AITaskParams_t* params, AISpeechRequest_t* request);
// @abi 0x007AB1B0 void(s0,s1)
void aAI_CommsInstructions_SetAreaName_007AB1B0(AITaskParams_t* params, AISpeechRequest_t* request);

// @abi 0x0045C990 void(ecx,s0)
void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x007AAFF0 void(s0)
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

// @abi 0x00492462 void(ecx,s0)
void AIEntity_t_SetExecutionActive_00492462(AIEntity_t* self, int32_t active);
// @abi 0x004208C0 void(ecx)
void AIEntity_t_SetBeingExecuted_004208C0(AIEntity_t* self);
// @abi 0x004227D0 void(ecx)
void AIEntity_t_Shutdown_004227D0(AIEntity_t* self);
// @abi 0x00423710 void(s0)
void DeleteAIEntity_00423710(AIEntity_t* entity);
// @abi 0x00420C00 void(ecx,s0)
void AIEntity_t_RemoveGoalsWithTarget_00420C00(AIEntity_t* self, int32_t targetId);
// @abi 0x00420C10 void(ecx,s0)
void AIEntity_t_RemoveGoalsWithBuddy_00420C10(AIEntity_t* self, int32_t buddyId);
// @abi 0x004234A0 void(ecx,s0)
void AIEntity_t_RemoveSubordinate_004234A0(AIEntity_t* self, int32_t subordinateId);
// @abi 0x00424B80 void(ecx)
void AIEntity_t_ReleaseAllSubordinates_00424B80(AIEntity_t* self);
// @abi 0x004549D0 void(ecx)
void AIEntity_t_MakeLeader_004549D0(AIEntity_t* self);
// @abi 0x00420AD0 void(ecx,s0)
void AIEntity_t_AddSubpack_00420AD0(AIEntity_t* self, int32_t subpackId);
// @abi 0x00420AE0 void(ecx,s0)
void AIEntity_t_RemoveSubpack_00420AE0(AIEntity_t* self, int32_t subpackId);
// @abi 0x00420AF0 eax(ecx,s0,s1)
int32_t AIEntity_t_AddGoalToSubpack_00420AF0(AIEntity_t* self, int32_t subpackId, cAI_Goal_t* goal);
// @abi 0x00420B90 void(ecx,s0)
void AIEntity_t_AddEnemy_00420B90(AIEntity_t* self, int32_t enemyId);
// @abi 0x00420BA0 void(ecx,s0)
void AIEntity_t_RemoveEnemy_00420BA0(AIEntity_t* self, int32_t enemyId);

// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
// @abi 0x007B19A0 eax(ecx,s0)
int32_t cAI_IdentifierManager_t_FindSubpack_007B19A0(cAI_IdentifierManager_t* self, const char* name);
// @abi 0x007B23C0 eax(ecx,s0)
int32_t cAI_IdentifierManager_t_AllocateSubpack_007B23C0(cAI_IdentifierManager_t* self, const char* name);

// @abi 0x00434950 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x007B59D0 void(ecx,s0,s1)
void cAI_LeaderMemoryManager_t_RemoveLeaderEnemy_007B59D0(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x004C69E0 void(ecx,s0)
void cAI_Manager_t_OnEntityRemoved_004C69E0(void* self, CEntity* entity);

// @abi 0x007CB530 eax()
cAI_Goal_t* cAI_Subpack_CreateDefaultGoal_007CB530();
// @abi 0x0045E9B0 void(ecx,s0)
void cAI_Goal_t_SetType_0045E9B0(cAI_Goal_t* self, int32_t type);
// @abi 0x0045E990 void(ecx,s0)
void cAI_Goal_t_SetTargetId_0045E990(cAI_Goal_t* self, int32_t targetId);

// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t flag, int32_t enable);
// @abi 0x004150B0 al(s0)
uint8_t Graph_FindAreaByName_004150B0(const char* name);
// @abi 0x0041D740 void(ecx)
void Sub_0041D740(AIEntityManager_t* self);
}

// ---- aAI_CommsInstructions ----

// Adds "say this phrase" to the list.
// @fn 0x007AB270 void(ecx,s0)
extern "C" void aAI_CommsInstructions_AddPhrase_007AB270(aAI_CommsInstructions* self, int32_t phrase)
{
    AICommsInstruction_t* instruction = CreateCommsInstruction_007AB040();
    instruction->phrase = phrase;
    instruction->type = INSTRUCTION_PHRASE;
    aAI_CommsInstructions_AppendInstruction_0041CC80(self, instruction);
}

// Adds "say this phrase with a name in it" to the list.
// @fn 0x0045B340 void(ecx,s0,s1)
extern "C" void aAI_CommsInstructions_AddPhraseWithName_0045B340(aAI_CommsInstructions* self, int32_t phrase, int32_t nameKind)
{
    AICommsInstruction_t* instruction = CreateCommsInstruction_007AB040();
    instruction->phrase = phrase;
    instruction->type = INSTRUCTION_PHRASE_WITH_NAME;
    instruction->nameKind = nameKind;
    aAI_CommsInstructions_AppendInstruction_0041CC80(self, instruction);
}

// Empties the list without freeing the instructions.
// @fn 0x0041CF00 void(ecx)
extern "C" void aAI_CommsInstructions_ClearAll_0041CF00(aAI_CommsInstructions* self)
{
    for (uint8_t i = 0; i < MAX_INSTRUCTIONS; i++) {
        aAI_CommsInstructions_ClearInstruction_0041CC30(self, i);
    }
    self->numInstructions = 0;
}

// Fills in the speech task for the current "say name" instruction: only a servant's name
// gives a phrase, an area name leaves the task empty.
// @fn 0x007AB2B0 void(ecx,s0,s1)
extern "C" void aAI_CommsInstructions_GetSayNameParams_007AB2B0(aAI_CommsInstructions* self, AITaskParams_t* params,
                                                                AISpeechRequest_t* request)
{
    AITaskParams_t_Init_0045C990(params, TASK_PHRASE);
    if (self->instructions[self->cursor]->nameKind == NAME_KIND_SERVANT) {
        aAI_CommsInstructions_SetServantName_007AB130(self, params, request);
    }
}

// Fills in the speech task for the current "phrase with name" instruction; an area name is
// taken from the request.
// @fn 0x00434FC0 void(ecx,s0,s1)
extern "C" void aAI_CommsInstructions_GetPhraseWithNameParams_00434FC0(aAI_CommsInstructions* self, AITaskParams_t* params,
                                                                       AISpeechRequest_t* request)
{
    AITaskParams_t_Init_0045C990(params, TASK_PHRASE);
    AITaskParams_t_SetPhrase_0044895C(params, self->instructions[self->cursor]->phrase);
    if (self->instructions[self->cursor]->nameKind == NAME_KIND_AREA) {
        aAI_CommsInstructions_SetAreaName_007AB1B0(params, request);
    }
}

// Frees every instruction and empties the list.
// @fn 0x0041CF20 void(ecx)
extern "C" void aAI_CommsInstructions_FreeAll_0041CF20(aAI_CommsInstructions* self)
{
    for (uint8_t i = 0; i < MAX_INSTRUCTIONS; i++) {
        if (self->instructions[i] != nullptr) {
            aAI_CommsInstructions_FreeInstruction_004CC110(self, i);
        }
    }
    aAI_CommsInstructions_ClearAll_0041CF00(self);
}

// ---- Compiler-made deleting destructors ----

// @fn 0x0041D0E0 eax(ecx,s0:b)
extern "C" CGunPerception* CGunPerception_ScalarDeletingDtor_0041D0E0(CGunPerception* self, uint8_t deleteFlags)
{
    self->vtable = (void**)vt_CGunPerception_0063BDC8;
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0041D100 eax(ecx,s0:b)
extern "C" CItemPerception* CItemPerception_ScalarDeletingDtor_0041D100(CItemPerception* self, uint8_t deleteFlags)
{
    CGunPerception* gunPerception = (CGunPerception*)(self + 1);  // embedded right after, at +18
    self->vtable = (void**)vt_CItemPerception_0063BDD0;
    gunPerception->vtable = (void**)vt_CGunPerception_0063BDC8;
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0041D170 eax(ecx,s0:b)
extern "C" aAI_EntityInterface* aAI_EntityInterface_ScalarDeletingDtor_0041D170(aAI_EntityInterface* self, uint8_t deleteFlags)
{
    self->vtable = (void**)vt_aAI_EntityInterface_0063BDDC;
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- AITask_t ----

// Frees the task's parameters and marks it unused.
// @fn 0x0041D2A0 void(ecx)
extern "C" void AITask_t_Shutdown_0041D2A0(AITask_t* self)
{
    if (self->params != nullptr) {
        AITaskParams_t_Destroy_00428850(self->params);
        DeleteAITaskParams_007AAFF0(self->params);
        self->params = nullptr;
    }
    self->active = 0;
}

// Sets the defaults, unless the task is in use.
// @fn 0x0041D340 void(ecx)
extern "C" void AITask_t_Reset_0041D340(AITask_t* self)
{
    if (self->active != 0) {
        return;
    }
    self->id = 0;
    AT(int32_t, self, 0x08) = 0;
    AT(int32_t, self, 0x0C) = 0;
    self->sourceId = 1;
    self->targetId = 0;
    self->paramsKind = TASK_PARAMS_KIND_DEFAULT;
    self->params = nullptr;
}

// Shuts the task down if it is in use.
// @fn 0x0041D380 void(ecx)
extern "C" void AITask_t_ShutdownIfActive_0041D380(AITask_t* self)
{
    if (self->active != 0) {
        AITask_t_Shutdown_0041D2A0(self);
    }
}

// @fn 0x0041D390 void(ecx)
extern "C" void AITask_t_Init_0041D390(AITask_t* self)
{
    AITask_t_Reset_0041D340(self);
    self->active = 1;
}

// ---- AIEntity_t ----

// Whether the game entity of this AI has flag 800 set (meaning unknown).
// @fn 0x004366B0 eax(ecx)
extern "C" int32_t AIEntity_t_IsPedFlag800Set_004366B0(AIEntity_t* self)
{
    CEntity* entity = g_AiPeds_006E5A70[self->id];
    if (entity == nullptr) {
        return 0;
    }
    return (entity->flags & 0x800) == 0x800;
}

// Position of the game entity (in its clump's frame matrix), or null when there is none.
// @fn 0x0041D3F0 eax(ecx)
extern "C" Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self)
{
    CEntity* entity = g_AiPeds_006E5A70[self->id];
    if (entity == nullptr) {
        return nullptr;
    }
    uint8_t* frame = *(uint8_t**)entity->clump;
    return &AT(Vec3, frame, 0x70);
}

// Blocks or allows the idle aim animation; blocking also forgets that one is playing.
// @fn 0x0041DBE2 void(ecx,s0)
extern "C" void AIEntity_t_SetIdleAimBlocked_0041DBE2(AIEntity_t* self, int32_t blocked)
{
    self->idleAimBlocked = blocked;
    if (blocked != 0) {
        self->idleAimPlaying = 0;
    }
}

// ---- AIEntityManager_t ----

// Constructor.
// @fn 0x004314C0 eax(ecx)
extern "C" AIEntityManager_t* AIEntityManager_t_AIEntityManager_t_004314C0(AIEntityManager_t* self)
{
    self->constructed = 1;
    self->active = 0;
    Sub_0041D740(self);
    return self;
}

// Tells every AI that an execution has begun, and the victim that it is the one.
// @fn 0x007AB300 void(ecx,s0)
extern "C" void AIEntityManager_t_OnExecutionStart_007AB300(AIEntityManager_t* self, CEntity* victim)
{
    if (self->entryCount == 0) {
        return;
    }
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t* entity = self->entries[i]->entity;
        if (entity != nullptr) {
            AIEntity_t_SetExecutionActive_00492462(entity, 1);
        }
    }
    AIEntity_t* victimAi = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, victim);
    if (victimAi != nullptr) {
        AIEntity_t_SetBeingExecuted_004208C0(victimAi);
    }
}

// Tells every AI that the execution is over.
// @fn 0x007AB3B0 void(ecx)
extern "C" void AIEntityManager_t_OnExecutionEnd_007AB3B0(AIEntityManager_t* self)
{
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t* entity = self->entries[i]->entity;
        if (entity != nullptr) {
            AIEntity_t_SetExecutionActive_00492462(entity, 0);
        }
    }
}

// Forgets all entries without freeing them.
// @fn 0x0041D7F0 void(ecx)
extern "C" void AIEntityManager_t_ClearEntityList_0041D7F0(AIEntityManager_t* self)
{
    for (int i = 0; i < MAX_ENTITIES; i++) {
        self->entries[i] = nullptr;
    }
    self->entryCount = 0;
}

// Shuts down and frees one entity and its entry, then closes the gap in the list.
// @fn 0x007AB400 void(ecx,s0:b)
extern "C" void AIEntityManager_t_DeleteEntityByIndex_007AB400(AIEntityManager_t* self, uint8_t index)
{
    AIEntityEntry_t* entry = self->entries[index];
    AIEntity_t* entity = entry->entity;
    AIEntity_t_Shutdown_004227D0(entity);
    DeleteAIEntity_00423710(entity);
    Mem_Free_00580EF0(entry);

    uint8_t to = index;
    for (uint8_t from = index + 1; from < self->entryCount; from++) {
        self->entries[to] = self->entries[from];
        to++;
    }
    self->entries[to] = nullptr;
    self->entryCount--;
}

// Index of the entry with this name, or ENTITY_INDEX_NONE.
// @fn 0x0041D890 al(ecx,s0)
extern "C" uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name)
{
    uint8_t count = self->entryCount;
    for (uint8_t i = 0; i < count; i++) {
        if (strcmp(self->entries[i]->name, name) == 0) {
            return i;
        }
    }
    return ENTITY_INDEX_NONE;
}

// Index of the entry for an AI id (looked up by the entity's name), or ENTITY_INDEX_NONE.
// @fn 0x0041D8F0 al(ecx,s0)
extern "C" uint8_t AIEntityManager_t_FindIndexById_0041D8F0(AIEntityManager_t* self, int32_t id)
{
    if (id == 0) {
        return ENTITY_INDEX_NONE;
    }
    CEntity* entity = g_AiPeds_006E5A70[id];
    if (entity == nullptr) {
        return ENTITY_INDEX_NONE;
    }
    return AIEntityManager_t_FindIndexByName_0041D890(self, entity->name);
}

// Whether a goal of this type is aimed at another entity.
static bool GoalNeedsTarget(uint32_t goalType)
{
    switch (goalType) {
    case 0:
    case 3:
    case 7:
    case 8:
    case 9:
    case 10:
    case 13:
    case 14:
    case 15:
        return true;
    default:
        return false;
    }
}

// Makes a goal of the given type, aimed at the named entity if the type needs one.
// Returns null when that entity does not exist.
// @fn 0x0041D930 eax(ecx,s0,s1)
extern "C" cAI_Goal_t* AIEntityManager_t_CreateGoal_0041D930(AIEntityManager_t* self, uint32_t goalType, const char* targetName)
{
    int32_t targetId = 0;
    if (GoalNeedsTarget(goalType)) {
        uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, targetName);
        if (index == ENTITY_INDEX_NONE) {
            return nullptr;
        }
        targetId = self->entries[index]->entity->id;
    }
    cAI_Goal_t* goal = cAI_Subpack_CreateDefaultGoal_007CB530();
    cAI_Goal_t_SetType_0045E9B0(goal, (int32_t)goalType);
    if (GoalNeedsTarget(goalType)) {
        cAI_Goal_t_SetTargetId_0045E990(goal, targetId);
    }
    return goal;
}

// Makes every leader forget an enemy, along with the goals aimed at it.
// @fn 0x0041DB10 void(ecx,s0)
extern "C" void AIEntityManager_t_RemoveEnemyFromAll_0041DB10(AIEntityManager_t* self, int32_t enemyId)
{
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntityEntry_t* entry = self->entries[i];
        if (entry == nullptr) {
            continue;
        }
        AIEntity_t* leader = entry->entity;
        if (leader == nullptr || leader->pack == nullptr) {
            continue;
        }
        int32_t leaderId = leader->id;
        if (cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId)) {
            cAI_LeaderMemoryManager_t_RemoveLeaderEnemy_007B59D0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
        }
        AIEntity_t_RemoveGoalsWithTarget_00420C00(leader, enemyId);
    }
}

// Takes an entity out of its leader's pack, if it has a leader.
// @fn 0x0041DB80 void(ecx,s0)
extern "C" void AIEntityManager_t_RemoveFromLeader_0041DB80(AIEntityManager_t* self, int32_t id)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    if (entity == nullptr || entity->leaderId == 0) {
        return;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[entity->leaderId];
    if (leader != nullptr) {
        AIEntity_t_RemoveSubordinate_004234A0(leader, id);
    }
}

// Removes the goals that have this entity as buddy from every leader's subpacks.
// @fn 0x007AB4B0 void(ecx,s0)
extern "C" void AIEntityManager_t_RemoveBuddyGoalsFromAll_007AB4B0(AIEntityManager_t* self, int32_t buddyId)
{
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntityEntry_t* entry = self->entries[i];
        if (entry == nullptr) {
            continue;
        }
        AIEntity_t* leader = entry->entity;
        if (leader != nullptr && leader->pack != nullptr) {
            AIEntity_t_RemoveGoalsWithBuddy_00420C10(leader, buddyId);
        }
    }
}

// Gives a goal to one of a living leader's subpacks. Returns 1 if it was added, else 0.
// @fn 0x00429380 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_AddGoalForSubpack_00429380(AIEntityManager_t* self, const char* leaderName,
                                                                const char* subpackName, cAI_Goal_t* goal)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader == nullptr || leader->isDead != 0) {
        return 0;
    }
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    return AIEntity_t_AddGoalToSubpack_00420AF0(leader, subpackId, goal);
}

static SubpackAreas* GetSubpackAreas(AIEntityManager_t* self, int32_t subpackId)
{
    return (SubpackAreas*)(&self->entryCount + 1) + subpackId;
}

// Adds an area to a subpack's list, unless it is there already or the list is full.
// @fn 0x0041DCE0 void(ecx,s0,s1:b)
extern "C" void AIEntityManager_t_AddAreaToSubpack_0041DCE0(AIEntityManager_t* self, int32_t subpackId, uint8_t areaId)
{
    SubpackAreas* areas = GetSubpackAreas(self, subpackId);
    uint8_t count = areas->count;
    for (uint8_t i = 0; i < count; i++) {
        if (areas->areaIds[i] == areaId) {
            return;
        }
    }
    if (count != MAX_SUBPACK_AREAS) {
        areas->areaIds[count] = areaId;
        areas->count = count + 1;
    }
}

// Removes an area from a subpack's list and closes the gap.
// @fn 0x0041DD30 void(ecx,s0,s1:b)
extern "C" void AIEntityManager_t_RemoveAreaFromSubpack_0041DD30(AIEntityManager_t* self, int32_t subpackId, uint8_t areaId)
{
    SubpackAreas* areas = GetSubpackAreas(self, subpackId);
    uint8_t count = areas->count;
    for (uint8_t i = 0; i < count; i++) {
        if (areas->areaIds[i] != areaId) {
            continue;
        }
        for (uint8_t next = i + 1; next < count; next++) {
            areas->areaIds[next - 1] = areas->areaIds[next];
        }
        areas->count = count - 1;
        return;
    }
}

// Removes an entity for good: reports it to the AI manager if it was alive, takes it out of
// its leader's pack, lets its own pack go, and deletes it.
// The original does not check that the name was found.
// @fn 0x007AB640 void(ecx,s0)
extern "C" void AIEntityManager_t_RemoveEntity_007AB640(AIEntityManager_t* self, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    AIEntity_t* entity = self->entries[index]->entity;
    if (entity->isDead == 0) {
        CEntity* gameEntity = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, entity);
        cAI_Manager_t_OnEntityRemoved_004C69E0(g_AiManager_006E5F78, gameEntity);
    }
    if (entity->leaderId != 0) {
        AIEntity_t_RemoveSubordinate_004234A0(g_AiEntities_006E5B74[entity->leaderId], entity->id);
    }
    if (entity->pack != nullptr) {
        AIEntity_t_ReleaseAllSubordinates_00424B80(entity);
    }
    AIEntityManager_t_DeleteEntityByIndex_007AB400(self, index);
}

// Script: makes the named entity a leader with a pack of its own.
// @fn 0x007AB760 void(ecx,s0)
extern "C" void AIEntityManager_t_SetEntityAsLeader_007AB760(AIEntityManager_t* self, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index != ENTITY_INDEX_NONE) {
        AIEntity_t_MakeLeader_004549D0(self->entries[index]->entity);
    }
}

// Script: sets ped flag 400000, flag 1 of the second flag word and entity flag 8, and turns
// the entity's collision object off. Returns 1, or 0 when the name is unknown.
// @fn 0x004A48F0 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_DisableEntityCollision_004A48F0(AIEntityManager_t* self, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    CPed* ped = (CPed*)cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, self->entries[index]->entity);
    CPed_SetPedFlag_004F95C0(ped, 0x400000, 1);
    ped->flags308 |= 1;
    ped->flags |= 8;
    if (ped->collisionObject != nullptr) {
        AT(int32_t, ped->collisionObject, 0x2C) = 1;  // disabled
    }
    if (ped->collisionObject != nullptr) {
        AT(uint8_t, ped->collisionObject, 0x36) |= 1;
    }
    return 1;
}

// Script: gives a leader a new subpack. Returns 1, 0 when the leader is unknown, or -1 when
// it is dead.
// @fn 0x007AB7B0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_AddSubpackForLeader_007AB7B0(AIEntityManager_t* self, const char* leaderName,
                                                                  const char* subpackName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader->isDead != 0) {
        return -1;
    }
    int32_t subpackId = cAI_IdentifierManager_t_AllocateSubpack_007B23C0(&g_AiIdentifierManager_006E5968, subpackName);
    AIEntity_t_AddSubpack_00420AD0(leader, subpackId);
    return 1;
}

// Script: takes a subpack away from a living leader. Returns 1, or -1 on failure.
// @fn 0x007AB830 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_RemoveSubpackForLeader_007AB830(AIEntityManager_t* self, const char* leaderName,
                                                                     const char* subpackName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return -1;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader == nullptr || leader->isDead != 0) {
        return -1;
    }
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    AIEntity_t_RemoveSubpack_00420AE0(leader, subpackId);
    return 1;
}

// Script: takes a hunter out of a leader's pack; both must be alive. Returns 1, or -1 on failure.
// @fn 0x0040D900 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_RemoveSubordinate_0040D900(AIEntityManager_t* self, const char* leaderName,
                                                                const char* subordinateName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return -1;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader == nullptr || leader->isDead != 0) {
        return -1;
    }
    index = AIEntityManager_t_FindIndexByName_0041D890(self, subordinateName);
    if (index == ENTITY_INDEX_NONE) {
        return -1;
    }
    AIEntity_t* subordinate = self->entries[index]->entity;
    if (subordinate == nullptr || subordinate->isDead != 0) {
        return -1;
    }
    AIEntity_t_RemoveSubordinate_004234A0(leader, subordinate->id);
    return 1;
}

// Script: lets a subpack use an area. Returns 1, or -1 when either name is unknown.
// @fn 0x00459730 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_DefineAreaForSubpack_00459730(AIEntityManager_t* self, const char* subpackName,
                                                                   const char* areaName)
{
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    if (subpackId == SUBPACK_NONE) {
        return -1;
    }
    uint8_t areaId = Graph_FindAreaByName_004150B0(areaName);
    if (areaId == AREA_NONE) {
        return -1;
    }
    AIEntityManager_t_AddAreaToSubpack_0041DCE0(self, subpackId, areaId);
    return 1;
}

// Script: takes an area away from a subpack. Returns 1, or -1 when either name is unknown.
// @fn 0x007AB9D0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_RemoveAreaForSubpack_007AB9D0(AIEntityManager_t* self, const char* subpackName,
                                                                   const char* areaName)
{
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    if (subpackId == SUBPACK_NONE) {
        return -1;
    }
    uint8_t areaId = Graph_FindAreaByName_004150B0(areaName);
    if (areaId == AREA_NONE) {
        return -1;
    }
    AIEntityManager_t_RemoveAreaFromSubpack_0041DD30(self, subpackId, areaId);
    return 1;
}

// Script: makes someone an enemy of a leader. Returns 1, or -1 when either is dead.
// An unknown leader counts as success, and an unknown enemy is not checked for (original bugs).
// @fn 0x007ABA70 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_AddEnemy_007ABA70(AIEntityManager_t* self, const char* leaderName, const char* enemyName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 1;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader->isDead != 0) {
        return -1;
    }
    index = AIEntityManager_t_FindIndexByName_0041D890(self, enemyName);
    AIEntity_t* enemy = self->entries[index]->entity;
    if (enemy->isDead != 0) {
        return -1;
    }
    AIEntity_t_AddEnemy_00420B90(leader, enemy->id);
    return 1;
}

// Script: makes a leader forget an enemy; both must be alive. Returns 1, or -1 on failure.
// @fn 0x007ABB10 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_RemoveEnemy_007ABB10(AIEntityManager_t* self, const char* leaderName, const char* enemyName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return -1;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader == nullptr || leader->isDead != 0) {
        return -1;
    }
    index = AIEntityManager_t_FindIndexByName_0041D890(self, enemyName);
    if (index == ENTITY_INDEX_NONE) {
        return -1;
    }
    AIEntity_t* enemy = self->entries[index]->entity;
    if (enemy == nullptr || enemy->isDead != 0) {
        return -1;
    }
    AIEntity_t_RemoveEnemy_00420BA0(leader, enemy->id);
    return 1;
}
