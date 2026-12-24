// AiRoutines_t: the idle routines of a character (stand, follow a path, search an area, patrol)
// and the node lists they use. cAI_ObjectiveBeBuddy: the objective of a buddy who follows a leader.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    NO_ROUTINE = 9,  // index returned when no routine matches
    MAX_PATH_NODES = 16,
    NO_ENTITY_SLOT = 16,

    // AiRoutine_t::type
    ROUTINE_PATH = 0,
    ROUTINE_TYPE_1 = 1,
    ROUTINE_AREA = 4,
    ROUTINE_PATROL = 5,
    ROUTINE_NONE = 7,

    // AiRoutine_t::kind, also the type of a speech
    KIND_0 = 0,
    KIND_1 = 1,
    KIND_DEFAULT = 0x13,
    KIND_NONE = 0x22,

    COMMAND_GENERIC_ACTION = 0x16,

    // Words 0 (now) and 1 (before) of the ped's perception
    PERCEPTION_SNEAKING = 0x40,  // (?)
    PERCEPTION_FLAG_10000 = 0x10000,
};

// cAI_ObjectiveBeBuddy::state, as far as the functions here show it
enum BuddyState {
    BUDDY_IDLE = 0,
    BUDDY_FOLLOW_LEADER = 1,
    BUDDY_GOTO_NODE = 2,
    BUDDY_HOLD_NEAR_LEADER = 4,
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" AIEntity_t* g_AiEntities_006E5B74[];

// ---- Called functions ----

// @abi 0x00401000 eax()
extern "C" int32_t Random_00401000();
// @abi 0x00580ED0 eax(s0)
extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x0041BE80 void(s0)
extern "C" void modAI_Delete_0041BE80(void* object);

// @abi 0x0045F0D0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindRoutineByType_0045F0D0(AiRoutines_t* self, int32_t type);
// @abi 0x0045DBC2 void(ecx)
extern "C" void cAI_EntityIdle_t_RecycleUsedNodes_0045DBC2(AiRoutines_t* self);
// @abi 0x00438540 void(ecx)
extern "C" void AiRoutines_t_ShufflePatrolNodes_00438540(AiRoutines_t* self);
// @abi 0x0045B20C eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindUnvisitedAreaNode_0045B20C(AiRoutines_t* self, void* node);
// @abi 0x0045F2E0 void(ecx,s0)
extern "C" void AiRoutines_t_AddUnvisitedAreaNode_0045F2E0(AiRoutines_t* self, word_t node);
// @abi 0x007C6CBC eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindPatrolNode_007C6CBC(AiRoutines_t* self, void* node);
// @abi 0x0045F520 void(ecx)
extern "C" void AiRoutines_t_ResetPatrolNodeList_0045F520(AiRoutines_t* self);
// @abi 0x0045F2A0 void(ecx)
extern "C" void AiRoutines_t_FreeAreaNodeLists_0045F2A0(AiRoutines_t* self);
// @abi 0x00460250 void(ecx,s0)
extern "C" void AiRoutines_t_BuildAreaNodes_00460250(AiRoutines_t* self, float radius);
// @abi 0x004603D0 void(ecx,s0)
extern "C" void AiRoutines_t_BuildPatrolNodes_004603D0(AiRoutines_t* self, float radius);
// @abi 0x0045F0A0 void(ecx,s0)
extern "C" void AiRoutines_t_PushRoutine_0045F0A0(AiRoutines_t* self, AiRoutine_t* routine);
// @abi 0x00446B60 eax(ecx)
extern "C" AiRoutine_t* AiRoutines_t_AllocRoutine_00446B60(AiRoutines_t* self);
// @abi 0x004603A0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindPathNodeInsertIndex_004603A0(AiRoutines_t* self, void* node);
// @abi 0x0045F010 void(ecx)
extern "C" void AiRoutines_t_ResetHomeAndAnchor_0045F010(AiRoutines_t* self);
// @abi 0x0045F210 void(ecx)
extern "C" void AiRoutines_t_ResetAreaNodeLists_0045F210(AiRoutines_t* self);
// @abi 0x0045F970 void(ecx)
extern "C" void AiRoutines_t_SetHomeFromEntity_0045F970(AiRoutines_t* self);
// @abi 0x0044FA00 void(ecx)
extern "C" void AiRoutines_t_InitShortWaitRoutine_0044FA00(AiRoutines_t* self);
// @abi 0x00458E10 void(ecx)
extern "C" void AiRoutines_t_InitLongWaitRoutine_00458E10(AiRoutines_t* self);
// @abi 0x00460720 void(ecx)
extern "C" void AiRoutines_t_Shutdown_00460720(AiRoutines_t* self);

// @abi 0x004C6AB0 void(ecx)
extern "C" void CGraphPath_StepForward_004C6AB0(CGraphPath* self);
// @abi 0x004378C0 eax(ecx)
extern "C" void* CGraphPath_GetCurrentNode_004378C0(CGraphPath* self);

// @abi 0x00440DB0 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t id);
// @abi 0x007BC100 void(ecx)
extern "C" void aAI_Objective_ResetBase_007BC100(aAI_Objective* self);
// @abi 0x004411E0 eax(ecx)
extern "C" void* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self);
// @abi 0x00441410 void(ecx)
extern "C" void aAI_Objective_ReleaseBusySlots_00441410(aAI_Objective* self);
// @abi 0x00461440 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ClearEngageTimer_00461440(cAI_ObjectiveBeBuddy* self);

// @abi 0x0045E9A0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
extern "C" word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);

// @abi 0x0046D670 eax(s0)
extern "C" void* CreateCommand_0046D670(word_t type);
// @abi 0x00427AB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x00427720 void(ecx,s0)
extern "C" void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x004272B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427980 void(ecx,s0)
extern "C" void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x0045D8D2 void(ecx,s0)
extern "C" void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);

// @abi 0x004204F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x00420550 void(ecx,s0)
extern "C" void AIEntity_t_SetDesiredWeaponKind_00420550(AIEntity_t* self, int32_t kind);
// @abi 0x00420590 void(ecx,s0)
extern "C" void AIEntity_t_SetPedFlag10_00420590(AIEntity_t* self, int32_t set);
// @abi 0x00420630 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag40_00420630(AIEntity_t* self);
// @abi 0x00420A90 void(ecx,s0)
extern "C" void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t speechType);
// @abi 0x00421130 void(ecx,s0)
extern "C" void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t state);
// @abi 0x00422BB0 void(ecx,s0)
extern "C" void AIEntity_t_FaceEntity_00422BB0(AIEntity_t* self, int32_t otherId);
// The AI id of the entity at AIEntity_t +1C0, 0 without one.
// @abi 0x0046002C eax(ecx)
extern "C" int32_t AIEntity_t_GetHandleIdentifier_0046002C(AIEntity_t* self);
// @abi 0x00496050 eax(ecx)
extern "C" word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
extern "C" word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t preset);

// ---- AiRoutines_t ----

// Index of the first routine with this AiRoutine_t::kind, or NO_ROUTINE.
static uint8_t FindRoutineWithKind(const AiRoutines_t* self, int32_t kind)
{
    if (kind == KIND_NONE) {
        return NO_ROUTINE;
    }
    for (uint8_t i = 0; i < self->routineCount; i++) {
        if (self->routines[i]->kind == kind) {
            return i;
        }
    }
    return NO_ROUTINE;
}

// Index of the routine for one of the seven choices the scripts use, or NO_ROUTINE. Some choices
// stand for a routine type, the others for a routine kind.
// @fn 0x0045FAA0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindRoutineByKind_0045FAA0(AiRoutines_t* self, int32_t choice)
{
    switch (choice) {
    case 0: return AiRoutines_t_FindRoutineByType_0045F0D0(self, ROUTINE_AREA);
    case 1: return AiRoutines_t_FindRoutineByType_0045F0D0(self, ROUTINE_PATH);
    case 2: return AiRoutines_t_FindRoutineByType_0045F0D0(self, ROUTINE_TYPE_1);
    case 3: return FindRoutineWithKind(self, KIND_DEFAULT);
    case 4: return FindRoutineWithKind(self, KIND_0);
    case 5: return FindRoutineWithKind(self, KIND_1);
    case 6: return AiRoutines_t_FindRoutineByType_0045F0D0(self, ROUTINE_PATROL);
    default: return NO_ROUTINE;
    }
}

// Picks a random area node that was not visited yet. When all were visited they are recycled
// first, and the anchor node is returned if there is one.
// @fn 0x00428B70 eax(ecx)
extern "C" void* AiRoutines_t_GetNextAreaNode_00428B70(AiRoutines_t* self)
{
    if (self->unvisitedCount == 0) {
        cAI_EntityIdle_t_RecycleUsedNodes_0045DBC2(self);
        if (self->anchorNode) {
            return self->anchorNode;
        }
    }
    uint32_t index = (uint32_t)Random_00401000() % (uint32_t)self->unvisitedCount;
    return self->unvisitedAreaNodes[index];
}

// The patrol node at the cursor; shuffles the list when the cursor is at its end. Without patrol
// nodes it is the home node.
// @fn 0x00453D60 eax(ecx)
extern "C" void* AiRoutines_t_GetNextPatrolNode_00453D60(AiRoutines_t* self)
{
    if (self->patrolCount == 0) {
        return self->homeNode;
    }
    if (self->patrolCursor == self->patrolCount) {
        AiRoutines_t_ShufflePatrolNodes_00438540(self);
    }
    return self->patrolNodes[self->patrolCursor];
}

// Adds an area node unless it is already in the unvisited list.
// @fn 0x00444C90 void(ecx,s0)
extern "C" void AiRoutines_t_AddAreaNodeUnique_00444C90(AiRoutines_t* self, void* node)
{
    if (AiRoutines_t_FindUnvisitedAreaNode_0045B20C(self, node) == -1) {
        AiRoutines_t_AddUnvisitedAreaNode_0045F2E0(self, (word_t)node);
    }
}

// Is the node on the path of the path routine? Leaves the path's cursor at the node, or at the end.
// @fn 0x007C6E00 eax(ecx,s0)
extern "C" int32_t AiRoutines_t_IsNodeOnPath_007C6E00(AiRoutines_t* self, void* node)
{
    if (!node) {
        return 0;
    }
    uint8_t index = AiRoutines_t_FindRoutineByKind_0045FAA0(self, 1);
    if (index == NO_ROUTINE) {
        return 0;
    }
    CGraphPath* path = (CGraphPath*)self->routines[index]->path;
    if (!path) {
        return 0;
    }
    // Rewind: the cursor (+10) goes to the first list entry (+8); an entry starts with its node.
    void** first = AT(void**, path, offsetof(CGraphPath, Nodes) + sizeof(int32_t));
    AT(void**, path, offsetof(CGraphPath, Nodes) + 3 * sizeof(int32_t)) = first;
    void* current = first ? *first : nullptr;
    while (current) {
        if (current == node) {
            return 1;
        }
        CGraphPath_StepForward_004C6AB0(path);
        current = CGraphPath_GetCurrentNode_004378C0(path);
    }
    return 0;
}

// Frees the path nodes and empties their list.
// @fn 0x0045FDB0 void(ecx)
extern "C" void AiRoutines_t_FreePathNodes_0045FDB0(AiRoutines_t* self)
{
    if (self->pathNodeCount == 0) {
        return;
    }
    for (uint8_t i = 0; i < self->pathNodeCount; i++) {
        if (self->pathNodes[i]) {
            Mem_Free_00580EF0(self->pathNodes[i]);
        }
    }
    for (int i = 0; i < MAX_PATH_NODES; i++) {
        self->pathNodes[i] = nullptr;
    }
    self->pathNodeCount = 0;
}

// Makes room for this many patrol nodes; the word at +B0 (in returnHomeRoutine) says there are some.
// @fn 0x007C6ED0 void(ecx,s0)
extern "C" void AiRoutines_t_AllocPatrolNodes_007C6ED0(AiRoutines_t* self, uint32_t capacity)
{
    AiRoutines_t_ResetPatrolNodeList_0045F520(self);
    if (capacity == 0) {
        return;
    }
    self->patrolCapacity = (int32_t)capacity;
    // operator new[]: a size that does not fit 32 bits asks for everything, which fails.
    uint64_t bytes = (uint64_t)capacity * sizeof(void*);
    uint32_t size = bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
    self->patrolNodes = (void**)Mem_Alloc_00580ED0(size);
    self->returnHomeRoutine[13] = 1;
}

// @fn 0x007C6F50 void(ecx)
extern "C" void AiRoutines_t_FreePatrolNodes_007C6F50(AiRoutines_t* self)
{
    if (self->patrolCapacity == 0) {
        return;
    }
    Mem_Free_00580EF0(self->patrolNodes);
    AiRoutines_t_ResetPatrolNodeList_0045F520(self);
    self->returnHomeRoutine[13] = 0;
}

// Appends a patrol node unless it is already in the list. Does not check the capacity.
// @fn 0x0040EB00 void(ecx,s0)
extern "C" void AiRoutines_t_AddPatrolNodeUnique_0040EB00(AiRoutines_t* self, void* node)
{
    if (AiRoutines_t_FindPatrolNode_007C6CBC(self, node) == -1) {
        self->patrolNodes[self->patrolCount] = node;
        self->patrolCount++;
    }
}

// Deletes the routine at this index with the node lists of its type, and closes the gap.
// @fn 0x004600D0 void(ecx,s0:b)
extern "C" void AiRoutines_t_RemoveRoutine_004600D0(AiRoutines_t* self, uint8_t index)
{
    if (self->routines[index]->kind == KIND_DEFAULT) {
        self->hasDefaultKind13 = 0;
    }
    switch (self->routines[index]->type) {
    case ROUTINE_PATH: AiRoutines_t_FreePathNodes_0045FDB0(self); break;
    case ROUTINE_AREA: AiRoutines_t_FreeAreaNodeLists_0045F2A0(self); break;
    case ROUTINE_PATROL: AiRoutines_t_FreePatrolNodes_007C6F50(self); break;
    }
    if (self->routines[index]->type != ROUTINE_NONE) {
        self->activeRoutineCount--;
    }
    if (self->routines[index]) {
        Mem_Free_00580EF0(self->routines[index]);
    }
    self->routines[index] = nullptr;

    uint8_t to = index;
    for (uint8_t from = index + 1; from < self->routineCount; from++) {
        self->routines[to] = self->routines[from];
        to++;
    }
    self->routines[to] = nullptr;
    self->routineCount--;
}

// @fn 0x004604D0 void(ecx,s0)
extern "C" void AiRoutines_t_RemoveRoutineByKind_004604D0(AiRoutines_t* self, int32_t choice)
{
    uint8_t index = AiRoutines_t_FindRoutineByKind_0045FAA0(self, choice);
    if (index != NO_ROUTINE) {
        AiRoutines_t_RemoveRoutine_004600D0(self, index);
    }
}

// Takes over a routine. An area or patrol routine first collects its nodes within the radius
// (-1 for the default); if none are found the routine is deleted instead.
// @fn 0x00460500 void(ecx,s0,s1)
extern "C" void AiRoutines_t_AddRoutine_00460500(AiRoutines_t* self, AiRoutine_t* routine, float radius)
{
    if (routine->type == ROUTINE_AREA) {
        AiRoutines_t_BuildAreaNodes_00460250(self, radius);
        if (self->unvisitedCount == 0) {
            Mem_Free_00580EF0(routine);
            return;
        }
    } else if (routine->type == ROUTINE_PATROL) {
        AiRoutines_t_BuildPatrolNodes_004603D0(self, radius);
        if (self->patrolCapacity == 0) {
            Mem_Free_00580EF0(routine);
            return;
        }
    }
    AiRoutines_t_PushRoutine_0045F0A0(self, routine);
}

// Adds the three routines every character starts with. The words at +C and +10 are not known yet.
// @fn 0x004605B0 void(ecx)
extern "C" void AiRoutines_t_AddDefaultRoutines_004605B0(AiRoutines_t* self)
{
    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(self);
    routine->kind = KIND_DEFAULT;
    AT(int32_t, routine, 0xC) = 1;
    AT(int32_t, routine, 0x10) = 1;
    routine->weight = 0;
    AiRoutines_t_AddRoutine_00460500(self, routine, -1.0f);

    routine = AiRoutines_t_AllocRoutine_00446B60(self);
    routine->kind = KIND_0;
    AT(int32_t, routine, 0xC) = 1;
    routine->weight = 2;
    AiRoutines_t_AddRoutine_00460500(self, routine, -1.0f);

    routine = AiRoutines_t_AllocRoutine_00446B60(self);
    routine->kind = KIND_1;
    AT(int32_t, routine, 0x10) = 1;
    routine->weight = 2;
    AiRoutines_t_AddRoutine_00460500(self, routine, -1.0f);
}

// @fn 0x007C6FA0 void(ecx)
extern "C" void AiRoutines_t_RemoveAllRoutines_007C6FA0(AiRoutines_t* self)
{
    while (self->routineCount > 0) {
        AiRoutines_t_RemoveRoutine_004600D0(self, (uint8_t)(self->routineCount - 1));
    }
}

// Inserts a path node at its place along the path. Does not check for a full list.
// @fn 0x007C6FE0 void(ecx,s0)
extern "C" void AiRoutines_t_InsertPathNode_007C6FE0(AiRoutines_t* self, void* node)
{
    if (!node) {
        return;
    }
    uint8_t index = AiRoutines_t_FindPathNodeInsertIndex_004603A0(self, node);
    for (uint8_t i = self->pathNodeCount; i > index; i--) {
        self->pathNodes[i] = self->pathNodes[i - 1];
    }
    self->pathNodes[index] = node;
    self->pathNodeCount++;
}

// Prepares the routines of a new entity.
// @fn 0x007C7080 void(ecx,s0)
extern "C" void AiRoutines_t_Init_007C7080(AiRoutines_t* self, void* entity)
{
    AiRoutines_t_ResetHomeAndAnchor_0045F010(self);
    self->entity = entity;
    AiRoutines_t_ResetAreaNodeLists_0045F210(self);
    AiRoutines_t_FreePathNodes_0045FDB0(self);
    AiRoutines_t_ResetPatrolNodeList_0045F520(self);
    AiRoutines_t_SetHomeFromEntity_0045F970(self);
    AiRoutines_t_InitShortWaitRoutine_0044FA00(self);
    AiRoutines_t_InitLongWaitRoutine_00458E10(self);
    self->active = 1;
    AiRoutines_t_AddDefaultRoutines_004605B0(self);
}

// Replaces the chosen routine by an area routine with this weight, wait time range and radius.
// @fn 0x004607B0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void AiRoutines_t_SetAreaRoutine_004607B0(AiRoutines_t* self, int32_t choice, int32_t weight,
                                                     int32_t waitMin, int32_t waitMax, float radius)
{
    if (waitMin == waitMax) {
        waitMax++;
    }
    if (AiRoutines_t_FindRoutineByKind_0045FAA0(self, choice) != NO_ROUTINE) {
        AiRoutines_t_RemoveRoutineByKind_004604D0(self, choice);
    }
    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(self);
    routine->weight = weight;
    routine->type = ROUTINE_AREA;
    routine->waitMin = (uint16_t)waitMin;
    routine->waitMax = (uint16_t)waitMax;
    AiRoutines_t_AddRoutine_00460500(self, routine, radius);
}

// @fn 0x00460940 void(ecx)
extern "C" void AiRoutines_t_ShutdownIfActive_00460940(AiRoutines_t* self)
{
    if (self->active) {
        AiRoutines_t_Shutdown_00460720(self);
    }
}

// ---- cAI_ObjectiveBeBuddy ----

static cAI_Goal_t* GoalOf(const cAI_ObjectiveBeBuddy* self)
{
    return (cAI_Goal_t*)self->goal;
}

// Virtual. Tells how busy the buddy is: writes the priority (0, 3, or 9 for none) and returns
// 0 idle, 1 moving, 2 fighting (?), 9 unknown state.
// @fn 0x00460960 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_EvaluateStatus_00460960(cAI_ObjectiveBeBuddy* self, int32_t* priority)
{
    *priority = 9;
    switch (self->state) {
    case BUDDY_IDLE:
        *priority = 0;
        return 0;
    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        *priority = 3;
        return 1;
    case 8: case 9: case 10: case 11:
        *priority = 3;
        return 2;
    default:
        return 9;
    }
}

// Virtual. Passes a message about one of our entities on to the controller.
// @fn 0x00460A00 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_ObjectiveBeBuddy_OnMessage_00460A00(cAI_ObjectiveBeBuddy* self, word_t a1, int32_t entityId,
                                                        word_t a3, word_t a4)
{
    if (aAI_EntityIDArray_FindSlot_00440DB0(self, entityId) == NO_ENTITY_SLOT) {
        return;
    }
    if (self->controller) {
        CallThis<void>(VFUNC(self->controller, 0x28), self->controller, a1, entityId, a3, a4);
    }
}

// Does not touch the slot timers, the controller and its state, or the enemy.
// @fn 0x00446510 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ResetFields_00446510(cAI_ObjectiveBeBuddy* self)
{
    aAI_Objective_ResetBase_007BC100(self);
    self->buddySlot = 0;
    self->speechRoutine = nullptr;
    self->speechTime = 0;
    self->speechHandle = 0;
    self->leaderInCombat = 0;
    self->leaderCombatExpiry = 0;
    self->engageTime = 0;
    self->lookFlagsState = 1;
    self->repositionTime = 0;
}

// @fn 0x00458310 void(ecx,s0:b)
extern "C" void cAI_ObjectiveBeBuddy_StartSlotTimer_00458310(cAI_ObjectiveBeBuddy* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->slotStateTimer[slot * 2 + 1] = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(45);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True once when the slot's timer has run out; clears it.
// @fn 0x007C72B0 eax(ecx,s0:b)
extern "C" int32_t cAI_ObjectiveBeBuddy_ConsumeSlotTimer_007C72B0(cAI_ObjectiveBeBuddy* self, uint8_t slot)
{
    int32_t* slotTime = &self->slotStateTimer[slot * 2 + 1];
    int32_t time = *slotTime;
    if (time == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0((uint32_t)time)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    *slotTime = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x00460CF0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ClearController_00460CF0(cAI_ObjectiveBeBuddy* self)
{
    self->controller = nullptr;
    self->state = BUDDY_IDLE;
}

// Shuts the controller down and deletes it.
// @fn 0x00460D00 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_DestroyController_00460D00(cAI_ObjectiveBeBuddy* self)
{
    if (!self->controller) {
        return;
    }
    CallThis<void>(VFUNC(self->controller, 0x1C), self->controller);
    if (self->state >= 1 && self->state <= 11) {
        modAI_Delete_0041BE80(self->controller);
    }
    cAI_ObjectiveBeBuddy_ClearController_00460CF0(self);
}

// Virtual. Puts the entity that leaves back to its normal behaviour.
// @fn 0x00460D80 void(ecx,s0:b)
extern "C" void cAI_ObjectiveBeBuddy_OnMemberRemoved_00460D80(cAI_ObjectiveBeBuddy* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    bool downButAlive = entity->isIncapacitated && !entity->isDead;
    AIEntity_t_SetPedFlag10_00420590(entity, downButAlive ? 1 : 0);
    AT(int32_t, entity, 0x204) = 0;
    AIEntity_t_SetAlertState_00421130(entity, 4);
    self->buddySlot = 0;
}

// @fn 0x00460E20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(cAI_ObjectiveBeBuddy* self)
{
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = BUDDY_FOLLOW_LEADER;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    AITaskParams_t_SetSubjectId_00427AB0(command, (int32_t)cAI_Goal_t_GetTargetId_0045E9A0(GoalOf(self)));
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    command->kind = 4;
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
}

// @fn 0x00460E80 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_StartGotoNode_00460E80(cAI_ObjectiveBeBuddy* self, void* node)
{
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = BUDDY_GOTO_NODE;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    command->kind = 16;
    AITaskParams_t_SetContactLevel_00427980(command, 1);
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
}

// @fn 0x00460FC0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartHoldNearLeader_00460FC0(cAI_ObjectiveBeBuddy* self)
{
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = BUDDY_HOLD_NEAR_LEADER;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    AITaskParams_t_SetSubjectId_00427AB0(command, (int32_t)cAI_Goal_t_GetTargetId_0045E9A0(GoalOf(self)));
    command->kind = 0;
    AITaskParams_t_SetStopMode_0045D8D2(command, 2);
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
}

// @fn 0x004539D0 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StopCombat_004539D0(cAI_ObjectiveBeBuddy* self)
{
    aAI_Objective_ReleaseBusySlots_00441410(self);
    cAI_ObjectiveBeBuddy_DestroyController_00460D00(self);
    self->enemyId = 0;
}

// Forgets the current speech and stops the buddy saying it.
// @fn 0x00461290 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_CancelSpeech_00461290(cAI_ObjectiveBeBuddy* self)
{
    void* speech = self->speechRoutine;
    self->speechTime = 0;
    if (!speech) {
        return;
    }
    int32_t speechType = AT(int32_t, speech, 0x4);
    self->speechRoutine = nullptr;
    self->speechHandle = 0;
    if (speechType == KIND_NONE || speechType == KIND_DEFAULT) {
        return;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[self->ids[self->buddySlot]];
    if (buddy) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(buddy, speechType);
    }
}

// Is the enemy's entity at +1C0 the buddy?
// @fn 0x007C7380 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsBuddysTarget_007C7380(cAI_ObjectiveBeBuddy* self, int32_t enemyId)
{
    int32_t buddyId = (int32_t)cAI_Goal_t_GetMemberId_0045EA00(GoalOf(self));
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return 0;
    }
    int32_t otherId = AIEntity_t_GetHandleIdentifier_0046002C(enemy);
    return otherId != 0 && otherId == buddyId;
}

// Does the leader hold a weapon while perception flag 0x40 is set?
// @fn 0x0042ABD0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsLeaderSneaking_0042ABD0(cAI_ObjectiveBeBuddy* self)
{
    int32_t leaderId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0(GoalOf(self));
    if (leaderId == 0) {
        return 0;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (!leader || !AIEntity_t_IsHoldingWeapon_004204F0(leader)) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[leaderId];
    if (!ped) {
        return 0;
    }
    return (AT(uint8_t, ped->perception, 0) & PERCEPTION_SNEAKING) != 0;
}

// Picks the buddy's kind of weapon from the stance of the subpack.
// @fn 0x00461370 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(cAI_ObjectiveBeBuddy* self)
{
    if (self->count == 0) {
        return;
    }
    int32_t buddyId = self->ids[self->buddySlot];
    if (buddyId == 0) {
        return;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy) {
        return;
    }
    switch (self->subpack->stance) {
    case 0:
    case 3:
        AIEntity_t_SetDesiredWeaponKind_00420550(buddy, 0);
        break;
    case 1:
    case 2:
        AIEntity_t_SetDesiredWeaponKind_00420550(buddy, 1);
        break;
    }
}

// Turns the buddy to the leader, unless he has no melee weapon and combat word +1EC is set. With
// onlyWithFlag40 his ped flag 0x40 must be set as well.
// @fn 0x007C73F0 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_TurnBuddyToLeader_007C73F0(cAI_ObjectiveBeBuddy* self, int32_t onlyWithFlag40)
{
    int32_t buddyId = (int32_t)cAI_Goal_t_GetMemberId_0045EA00(GoalOf(self));
    CAutoPed* ped = g_AiPeds_006E5A70[buddyId];
    if (ped) {
        CCombat_t* combat = (CCombat_t*)ped->m_pAim;
        if (!CCombat_t_HasMeleeWeapon_00496050(combat) && AT(int32_t, combat, 0x1EC) != 0) {
            return;
        }
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (onlyWithFlag40 && !AIEntity_t_HasPedFlag40_00420630(buddy)) {
        return;
    }
    int32_t leaderId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0(GoalOf(self));
    if (leaderId != 0) {
        AIEntity_t_FaceEntity_00422BB0(buddy, leaderId);
    }
}

// True when no engage timer runs; one that has run out is cleared.
// @fn 0x007C74D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ConsumeEngageTimer_007C74D0(cAI_ObjectiveBeBuddy* self)
{
    if (self->engageTime == 0) {
        return 1;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->engageTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    cAI_ObjectiveBeBuddy_ClearEngageTimer_00461440(self);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// The perception flag words of the buddy's ped: [0] now, [1] before.
static const uint32_t* BuddyPerceptionFlags(const cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = (int32_t)cAI_Goal_t_GetMemberId_0045EA00(GoalOf(self));
    return (const uint32_t*)g_AiPeds_006E5A70[buddyId]->perception;
}

// @fn 0x007C7580 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_HasFlagJustSet_007C7580(cAI_ObjectiveBeBuddy* self)
{
    const uint32_t* flags = BuddyPerceptionFlags(self);
    return !(flags[1] & PERCEPTION_FLAG_10000) && (flags[0] & PERCEPTION_FLAG_10000);
}

// @fn 0x007C75D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsFlagHeld_007C75D0(cAI_ObjectiveBeBuddy* self)
{
    const uint32_t* flags = BuddyPerceptionFlags(self);
    return (flags[1] & PERCEPTION_FLAG_10000) && (flags[0] & PERCEPTION_FLAG_10000);
}

// @fn 0x007C7620 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_HasFlagJustCleared_007C7620(cAI_ObjectiveBeBuddy* self)
{
    const uint32_t* flags = BuddyPerceptionFlags(self);
    return (flags[1] & PERCEPTION_FLAG_10000) && !(flags[0] & PERCEPTION_FLAG_10000);
}

// @fn 0x007C7660 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartRepositionTimer_007C7660(cAI_ObjectiveBeBuddy* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->repositionTime = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(4);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}
