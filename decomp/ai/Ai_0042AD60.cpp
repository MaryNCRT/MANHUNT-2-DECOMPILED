// AI goals and the script definitions they are made from (cAI_Goal_t, cAI_GoalDefinition_t),
// and the idle routines of a character with their node lists (AiRoutines_t).
//
// A goal definition carries a command (AITaskParams_t) with the details of the goal; the
// SetCommand... functions make that command the first time one of them is used.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"

enum {
    GOAL_NONE = 0x12,          // cAI_Goal_t::type
    ALERT_LEVEL_DEFAULT = 9,   // cAI_Goal_t::alertLevel

    COMMAND_GOTO = 1,          // AITaskParams_t::type
    COMMAND_NONE = 0x12,

    ROUTINE_TYPE_1 = 1,        // AiRoutine_t::type
    ROUTINE_TYPE_2 = 2,
    ROUTINE_TYPE_6 = 6,
    ROUTINE_NONE = 7,
    KIND_DEFAULT = 0x13,       // AiRoutine_t::kind

    NO_ROUTINE = 9,            // index returned when no routine matches
    NODE_NOT_FOUND = -1,
};

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0041C540 eax()
AITaskParams_t* CreateAITaskParams_0041C540();
// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(int32_t type);
// @abi 0x007AAFF0 void(s0)
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x0045C990 void(ecx,s0)
void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x00422913 void(ecx,s0)
void AITaskParams_t_PushAction_00422913(AITaskParams_t* self, void* action);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x00427980 void(ecx,s0)
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x00427BA0 void(ecx,s0:b)
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);

// @abi 0x0045ED30 void(ecx)
void cAI_GoalDefinition_t_ResetData_0045ED30(cAI_GoalDefinition_t* self);
// @abi 0x0045ED70 eax()
word_t AllocNextGoalId_0045ED70();

// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
// @abi 0x0041A380 eax(ecx,s0)
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);

// @abi 0x0045F010 void(ecx)
void AiRoutines_t_ResetHomeAndAnchor_0045F010(AiRoutines_t* self);
// @abi 0x0045F050 void(s0)
void AiRoutines_t_InitRoutineDefaults_0045F050(AiRoutine_t* routine);
// @abi 0x0045F210 void(ecx)
void AiRoutines_t_ResetAreaNodeLists_0045F210(AiRoutines_t* self);
// @abi 0x0045F650 void(ecx,s0)
void AiRoutines_t_SwapPatrolNodeToCursor_0045F650(AiRoutines_t* self, int32_t index);
}

// strcpy, which the original has inlined everywhere here: no check of the length.
static void CopyString(char* to, const char* from)
{
    do {
        *to++ = *from;
    } while (*from++ != 0);
}

// ---- cAI_Goal_t ----

// Also used by other classes that keep a name at +8, such as textures.
// @fn 0x0042AD60 void(ecx,s0)
extern "C" void cAI_Goal_t_SetName_0042AD60(cAI_Goal_t* self, const char* name)
{
    CopyString(self->name, name);
}

// @fn 0x00438DE0 void(ecx,s0)
extern "C" void cAI_Goal_t_GetName_00438DE0(cAI_Goal_t* self, char* name)
{
    CopyString(name, self->name);
}

// The position of the goal, or null if it has none.
// @fn 0x0045EA50 eax(ecx)
extern "C" float* cAI_Goal_t_GetPosition_0045EA50(cAI_Goal_t* self)
{
    return self->hasPosition != 0 ? self->position : nullptr;
}

// Puts the defaults in a goal that is not active.
// @fn 0x0045EB30 void(ecx)
extern "C" void cAI_Goal_t_ResetData_0045EB30(cAI_Goal_t* self)
{
    if (self->active != 0) {
        return;
    }
    self->id = 0;
    self->name[0] = 0;
    AT(int32_t, self, 0x2C) = 0;
    AT(int32_t, self, 0x30) = 0;
    self->targetId = 0;
    self->type = GOAL_NONE;
    self->memberId = 0;
    self->node = nullptr;
    for (int i = 3; i >= 0; i--) {
        self->position[i] = 0.0f;
    }
    self->hasPosition = 0;
    self->radius = 0.0f;
    self->path = nullptr;
    AT(uint8_t, self, 0x5C) = 0;
    self->alertLevel = ALERT_LEVEL_DEFAULT;
    self->distance = 0;
    self->guardFlag = 0;
    self->moveMode = 1;
    AT(int32_t, self, 0x74) = 0;
    AT(int32_t, self, 0x78) = 0;
    AT(int32_t, self, 0x7C) = 0;
    AT(int32_t, self, 0x80) = 0;
    AT(int32_t, self, 0x84) = 0;
}

// @fn 0x0045EBE0 void(ecx)
extern "C" void cAI_Goal_t_Init_0045EBE0(cAI_Goal_t* self)
{
    cAI_Goal_t_ResetData_0045EB30(self);
    self->active = 1;
}

// ---- cAI_GoalDefinition_t ----

// Deletes the command of the definition and marks the definition unused.
// @fn 0x0045EBF0 void(ecx)
extern "C" void cAI_GoalDefinition_t_Destructor_0045EBF0(cAI_GoalDefinition_t* self)
{
    if (self->instructions != nullptr) {
        AITaskParams_t_Destroy_00428850((AITaskParams_t*)self->instructions);
        DeleteAITaskParams_007AAFF0((AITaskParams_t*)self->instructions);
        self->instructions = nullptr;
    }
    self->active = 0;
}

// @fn 0x00413520 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetName_00413520(cAI_GoalDefinition_t* self, const char* name)
{
    CopyString(self->name, name);
}

// @fn 0x0041CD90 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetName30_0041CD90(cAI_GoalDefinition_t* self, const char* name)
{
    CopyString(self->name30, name);
}

// @fn 0x00437360 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetTargetName_00437360(cAI_GoalDefinition_t* self, const char* name)
{
    CopyString(self->targetName, name);
}

// @fn 0x0043A970 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetMemberName_0043A970(cAI_GoalDefinition_t* self, const char* name)
{
    CopyString(self->memberName, name);
}

// @fn 0x004154E0 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetName93_004154E0(cAI_GoalDefinition_t* self, const char* name)
{
    CopyString(self->name93, name);
}

// @fn 0x0045EDB0 void(ecx)
extern "C" void cAI_GoalDefinition_t_ShutdownIfActive_0045EDB0(cAI_GoalDefinition_t* self)
{
    if (self->active != 0) {
        cAI_GoalDefinition_t_Destructor_0045EBF0(self);
    }
}

// Resets the definition, gives it a new id and marks it used.
// @fn 0x007C6980 void(ecx)
extern "C" void cAI_GoalDefinition_t_Init_007C6980(cAI_GoalDefinition_t* self)
{
    cAI_GoalDefinition_t_ResetData_0045ED30(self);
    self->id = (int32_t)AllocNextGoalId_0045ED70();
    self->active = 1;
}

// The command of the definition, made on first use.
static AITaskParams_t* GetOrCreateCommand(cAI_GoalDefinition_t* self)
{
    if (self->instructions == nullptr) {
        self->instructions = CreateCommand_0046D670(COMMAND_NONE);
    }
    return (AITaskParams_t*)self->instructions;
}

// @fn 0x007C69B0 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandNode_007C69B0(cAI_GoalDefinition_t* self, void* node)
{
    AITaskParams_t_SetNode_004272B0(GetOrCreateCommand(self), node);
}

// @fn 0x007C6A10 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandPosition_007C6A10(cAI_GoalDefinition_t* self, const Vec4* position)
{
    AITaskParams_t_SetPosition_00427460(GetOrCreateCommand(self), position);
}

// @fn 0x007C6A70 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(cAI_GoalDefinition_t* self, int32_t level)
{
    AITaskParams_t_SetContactLevel_00427980(GetOrCreateCommand(self), level);
}

// @fn 0x0045EE70 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandRadius_0045EE70(cAI_GoalDefinition_t* self, float radius)
{
    AITaskParams_t_SetRadius_00427DB0(GetOrCreateCommand(self), radius);
}

// @fn 0x007C6AC0 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(cAI_GoalDefinition_t* self, int32_t duration)
{
    AITaskParams_t_SetDuration_00427C80(GetOrCreateCommand(self), duration);
}

// @fn 0x007C6B20 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(cAI_GoalDefinition_t* self, int32_t areaId)
{
    AITaskParams_t_SetAreaId_00427BA0(GetOrCreateCommand(self), (uint8_t)areaId);
}

// @fn 0x007C6B80 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetCommandMoveSpeedKind_007C6B80(cAI_GoalDefinition_t* self, int32_t kind)
{
    AITaskParams_t_SetMoveSpeedKind_00427720(GetOrCreateCommand(self), kind);
}

// @fn 0x007C6BE0 void(ecx,s0)
extern "C" void cAI_GoalDefinition_t_SetReversePath_007C6BE0(cAI_GoalDefinition_t* self, int32_t reverse)
{
    AITaskParams_t_SetReversePath_004275E0(GetOrCreateCommand(self), reverse);
}

// ---- AiRoutines_t: the routine list ----

// Appends a routine. There is no check that the list (9 entries) has room.
// @fn 0x0045F0A0 void(ecx,s0)
extern "C" void AiRoutines_t_PushRoutine_0045F0A0(AiRoutines_t* self, AiRoutine_t* routine)
{
    self->routines[self->routineCount] = routine;
    if (routine->type != ROUTINE_NONE) {
        self->activeRoutineCount++;
    }
    if (routine->kind == KIND_DEFAULT) {
        self->hasDefaultKind13 = 1;
    }
    self->routineCount++;
}

// Index of the first routine of this type, or NO_ROUTINE.
// @fn 0x0045F0D0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindRoutineByType_0045F0D0(AiRoutines_t* self, int32_t type)
{
    if (type == ROUTINE_NONE || self->activeRoutineCount == 0) {
        return NO_ROUTINE;
    }
    for (uint8_t i = 0; i < self->routineCount; i++) {
        if (self->routines[i]->type == type) {
            return i;
        }
    }
    return NO_ROUTINE;
}

// What the constructor of AiRoutine_t clears; the rest is left as it was.
static void ConstructRoutine(AiRoutine_t* routine)
{
    AT(int32_t, routine, 0x08) = 0;
    AT(int32_t, routine, 0x0C) = 0;
    AT(int32_t, routine, 0x10) = 0;
    AT(int32_t, routine, 0x28) = 0;
    AT(int32_t, routine, 0x2C) = 0;
    AT(int32_t, routine, 0x34) = 0;
}

// Makes a routine with default values. It is not added to the list.
// The original writes the defaults through a null pointer when there is no memory.
// @fn 0x00446B60 eax(ecx)
extern "C" AiRoutine_t* AiRoutines_t_AllocRoutine_00446B60(AiRoutines_t* /*self*/)
{
    AiRoutine_t* routine = (AiRoutine_t*)Mem_Alloc_00580ED0(sizeof(AiRoutine_t));
    if (routine != nullptr) {
        ConstructRoutine(routine);
    }
    AiRoutines_t_InitRoutineDefaults_0045F050(routine);
    return routine;
}

// @fn 0x004387B0 eax(ecx)
extern "C" AITaskParams_t* AiRoutines_t_CreateGotoCommand_004387B0(AiRoutines_t* /*self*/)
{
    AITaskParams_t* command = CreateAITaskParams_0041C540();
    AITaskParams_t_Init_0045C990(command, COMMAND_GOTO);
    return command;
}

// Picks one of the routines whose indices are given, at random; a routine counts weight + 1 times.
// totalWeight is the sum of those counts.
// @fn 0x007C6C40 eax(ecx,s0,s1:b,s2:w)
extern "C" AiRoutine_t* AiRoutines_t_PickWeightedRoutine_007C6C40(AiRoutines_t* self, const uint8_t* indices,
                                                                  uint8_t count, uint16_t totalWeight)
{
    if (count == 0) {
        return nullptr;
    }
    int32_t remaining = (int32_t)((uint32_t)Random_00401000() % totalWeight);
    for (uint8_t i = 0; i < count; i++) {
        AiRoutine_t* routine = self->routines[indices[i]];
        remaining -= (uint8_t)(routine->weight + 1);
        if (remaining < 0) {
            return routine;
        }
    }
    return nullptr;
}

// ---- AiRoutines_t: nodes of the area to search ----

// Memory for an array of pointers. As in operator new[], a size that does not fit 32 bits
// asks for everything, which fails.
static void** AllocNodeList(uint32_t capacity)
{
    uint64_t bytes = (uint64_t)capacity * sizeof(void*);
    return (void**)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes);
}

// Position of a node in a list, or NODE_NOT_FOUND.
static int32_t FindNode(void* const* nodes, uint32_t count, void* node)
{
    for (uint32_t i = 0; i < count; i++) {
        if (nodes[i] == node) {
            return (int32_t)i;
        }
    }
    return NODE_NOT_FOUND;
}

// Makes room for this many nodes in both the unvisited and the visited list.
// @fn 0x0042ADB0 void(ecx,s0)
extern "C" void AiRoutines_t_AllocAreaNodeLists_0042ADB0(AiRoutines_t* self, uint32_t capacity)
{
    AiRoutines_t_ResetAreaNodeLists_0045F210(self);
    if (capacity == 0) {
        return;
    }
    self->areaNodeCapacity = (int32_t)capacity;
    self->unvisitedAreaNodes = AllocNodeList(capacity);
    self->visitedAreaNodes = AllocNodeList(capacity);
}

// @fn 0x0045F2A0 void(ecx)
extern "C" void AiRoutines_t_FreeAreaNodeLists_0045F2A0(AiRoutines_t* self)
{
    if (self->areaNodeCapacity == 0) {
        return;
    }
    Mem_Free_00580EF0(self->unvisitedAreaNodes);
    Mem_Free_00580EF0(self->visitedAreaNodes);
    AiRoutines_t_ResetAreaNodeLists_0045F210(self);
}

// @fn 0x0045B20C eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindUnvisitedAreaNode_0045B20C(AiRoutines_t* self, void* node)
{
    return FindNode(self->unvisitedAreaNodes, (uint32_t)self->unvisitedCount, node);
}

// Takes a node out of the unvisited list, keeping the order, and returns it.
// @fn 0x0045F340 eax(ecx,s0)
extern "C" void* AiRoutines_t_RemoveUnvisitedAreaNode_0045F340(AiRoutines_t* self, uint32_t index)
{
    void* removed = self->unvisitedAreaNodes[index];
    for (; index + 1 < (uint32_t)self->unvisitedCount; index++) {
        self->unvisitedAreaNodes[index] = self->unvisitedAreaNodes[index + 1];
    }
    self->unvisitedAreaNodes[index] = nullptr;
    self->unvisitedCount--;
    return removed;
}

// Takes a node out of the visited list, keeping the order, and returns it.
// @fn 0x0045F3C0 eax(ecx,s0)
extern "C" void* AiRoutines_t_RemoveVisitedAreaNode_0045F3C0(AiRoutines_t* self, uint32_t index)
{
    void* removed = self->visitedAreaNodes[index];
    for (; index + 1 < (uint32_t)self->visitedCount; index++) {
        self->visitedAreaNodes[index] = self->visitedAreaNodes[index + 1];
    }
    self->visitedAreaNodes[index] = nullptr;
    self->visitedCount--;
    return removed;
}

// ---- AiRoutines_t: patrol nodes ----
// The nodes before patrolCursor have been visited in this round.

// @fn 0x007C6CBC eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindPatrolNode_007C6CBC(AiRoutines_t* self, void* node)
{
    return FindNode(self->patrolNodes, (uint32_t)self->patrolCount, node);
}

// Starts a new round with the nodes in random order.
// @fn 0x00438540 void(ecx)
extern "C" void AiRoutines_t_ShufflePatrolNodes_00438540(AiRoutines_t* self)
{
    self->patrolCursor = 0;
    for (int32_t swaps = self->patrolCount * 2; swaps > 0; swaps--) {
        uint32_t a = (uint32_t)Random_00401000() % (uint32_t)self->patrolCount;
        uint32_t b = (uint32_t)Random_00401000() % (uint32_t)self->patrolCount;
        if (a != b) {
            void* node = self->patrolNodes[a];
            self->patrolNodes[a] = self->patrolNodes[b];
            self->patrolNodes[b] = node;
        }
    }
}

// Position of a node among those not visited in this round, or NODE_NOT_FOUND.
// The index is a byte: with more than 255 nodes the original can search forever.
// @fn 0x007C6D00 eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindRemainingPatrolNode_007C6D00(AiRoutines_t* self, void* node)
{
    uint32_t count = (uint32_t)self->patrolCount;
    if (count == 0 || (uint32_t)self->patrolCursor == count) {
        return NODE_NOT_FOUND;
    }
    for (uint8_t i = (uint8_t)self->patrolCursor; i < count; i++) {
        if (self->patrolNodes[i] == node) {
            return i;
        }
    }
    return NODE_NOT_FOUND;
}

// Counts the nodes connected to this one as visited in this round.
// @fn 0x007C6D70 void(ecx,s0)
extern "C" void AiRoutines_t_SkipPatrolNeighbours_007C6D70(AiRoutines_t* self, GraphNode_t* node)
{
    uint32_t count = node->NumConnections;
    for (uint32_t i = 0; i < count; i++) {
        GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(node, i);
        if (connection == nullptr || connection->Node == nullptr) {
            continue;
        }
        int32_t index = AiRoutines_t_FindRemainingPatrolNode_007C6D00(self, connection->Node);
        if (index != NODE_NOT_FOUND) {
            AiRoutines_t_SwapPatrolNodeToCursor_0045F650(self, index);
        }
    }
}

// ---- AiRoutines_t: set-up ----

// @fn 0x0045F6E0 eax(ecx)
extern "C" AiRoutines_t* AiRoutines_t_Ctor_0045F6E0(AiRoutines_t* self)
{
    ConstructRoutine((AiRoutine_t*)self->homeRoutine);
    for (int i = 3; i >= 0; i--) {
        self->homePos[i] = 0.0f;
    }
    ConstructRoutine((AiRoutine_t*)self->returnHomeRoutine);
    for (int i = 3; i >= 0; i--) {
        self->anchorPos[i] = 0.0f;
    }
    ConstructRoutine((AiRoutine_t*)self->shortWaitRoutine);
    ConstructRoutine((AiRoutine_t*)self->longWaitRoutine);
    self->hasDefaultKind13 = 0;
    for (AiRoutine_t*& routine : self->routines) {
        routine = nullptr;
    }
    self->routineCount = 0;
    self->activeRoutineCount = 0;
    self->active = 0;
    self->pathNodeCount = 0;
    AiRoutines_t_ResetHomeAndAnchor_0045F010(self);
    return self;
}

// A command that sends the character back to its place, or null if it has none or is busy
// with a scripted weapon or a look-at.
// @fn 0x0045F7C0 eax(ecx)
extern "C" AITaskParams_t* AiRoutines_t_CreateReturnHomeCommand_0045F7C0(AiRoutines_t* self)
{
    AiRoutine_t* returnHome = (AiRoutine_t*)self->returnHomeRoutine;
    AIEntity_t* entity = (AIEntity_t*)self->entity;
    if (returnHome->node == nullptr || entity->idleScriptedWeapon != 0 || entity->lookAtActive != 0) {
        return nullptr;
    }
    AITaskParams_t* command = AiRoutines_t_CreateGotoCommand_004387B0(self);
    AITaskParams_t_PushAction_00422913(command, returnHome);
    return command;
}

// Makes the node where the character is now, and the way it faces, its home and its anchor,
// and sets up the routine that brings it back there. homePos and anchorPos hold a direction
// (the frame's matrix is at +40: +60 is its facing row, +70 would be the position).
// @fn 0x0045F970 void(ecx)
extern "C" void AiRoutines_t_SetHomeFromEntity_0045F970(AiRoutines_t* self)
{
    AIEntity_t* aiEntity = (AIEntity_t*)self->entity;
    self->homeNode = AIEntity_t_GetCurrentNode_004204B0(aiEntity);
    CEntity* entity = cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968,
                                                                 (AIEntity_t*)self->entity);
    if (entity != nullptr) {
        uint8_t* frame = AT(uint8_t*, entity->clump, 0);
        const float* facing = (const float*)(frame + 0x60);
        for (int i = 0; i < 4; i++) {
            self->homePos[i] = facing[i];
        }
    }

    self->anchorNode = self->homeNode;
    for (int i = 0; i < 4; i++) {
        self->anchorPos[i] = self->homePos[i];
    }

    AiRoutine_t* returnHome = (AiRoutine_t*)self->returnHomeRoutine;
    AiRoutines_t_InitRoutineDefaults_0045F050(returnHome);
    returnHome->type = ROUTINE_TYPE_2;
    returnHome->waitMin = 120;
    returnHome->waitMax = 300;
    returnHome->node = self->anchorNode;
    returnHome->position = self->anchorPos;

    AiRoutine_t* home = (AiRoutine_t*)self->homeRoutine;
    AiRoutines_t_InitRoutineDefaults_0045F050(home);
    *home = *returnHome;
}

// @fn 0x0044FA00 void(ecx)
extern "C" void AiRoutines_t_InitShortWaitRoutine_0044FA00(AiRoutines_t* self)
{
    AiRoutine_t* routine = (AiRoutine_t*)self->shortWaitRoutine;
    AiRoutines_t_InitRoutineDefaults_0045F050(routine);
    routine->type = ROUTINE_TYPE_1;
    routine->waitMin = 20;
    routine->waitMax = 30;
    routine->weight = 0;
}

// @fn 0x00458E10 void(ecx)
extern "C" void AiRoutines_t_InitLongWaitRoutine_00458E10(AiRoutines_t* self)
{
    AiRoutine_t* routine = (AiRoutine_t*)self->longWaitRoutine;
    AiRoutines_t_InitRoutineDefaults_0045F050(routine);
    routine->type = ROUTINE_TYPE_6;
    routine->waitMin = 12000;
    routine->waitMax = 13000;
}
