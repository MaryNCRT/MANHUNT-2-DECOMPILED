// cAI_Manager_t (singleton 006E5F78), third part: the script commands that define goals, idle
// behaviour, area links and search details, plus priority records, help requests, recent
// positions and the spoken side of gestures.
//
// Script commands return 1 when they worked and -1 when an argument was wrong.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_IdlePathNode_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_PriorityRecord_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,

    MAX_PRIORITY_RECORDS = 16,
    SEARCH_DETAILS_NONE = 9,
    AREA_NONE = 0xFF,
    PLAYER_AI_ID = 2,
    MAX_COUNT_FOR_NAMED_MEMBER = 1,  // a goal for one named member cannot ask for more
    MEMBER_COUNT_EVERYONE = 0x7F,
    HUNT_MAX_DURATION = 16,

    IDLE_ACTION_PATROL = 1,
    IDLE_ACTION_STANDARD = 2,

    AI_LEVEL_LOWEST = 0,
    AI_LEVEL_HIGHEST = 4,
};

enum GoalType {
    GOAL_HUNT_ENEMY = 0,
    GOAL_GOTO = 1,
    GOAL_GUARD = 4,
    GOAL_BUDDY = 7,
    GOAL_MELEE_ATTACK_VECTOR = 0xB,
    GOAL_SHOOT_VECTOR = 0xC,
    GOAL_ORBIT = 0xD,
    GOAL_HIDE = 0xE,
};

static inline cAI_PriorityRecord_t* PriorityRecords(cAI_Manager_t* self)
{
    return &AT(cAI_PriorityRecord_t, self, 0x240);
}
static inline AIEntityManager_t* EntityManager(cAI_Manager_t* self) { return (AIEntityManager_t*)self->entityManager; }
static inline bool IsEmpty(const char* text) { return strlen(text) == 0; }
static inline bool IsZero(const Vec4* v) { return v->x == 0.0f && v->y == 0.0f && v->z == 0.0f; }

static inline Vec4* EntityPosition(void* entity)
{
    Clump_t* clump = (Clump_t*)((CEntity*)entity)->clump;
    return &AT(Vec4, clump->rootFrame, 0x70);
}

extern "C" {
extern uint32_t g_AiFrameCounter_0075F71C;
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI identifier
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI identifier
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern cAI_BanterManager_t g_AiBanterManager_006E5DC0;
extern PtrList_t g_Hunters_00758834;

int32_t Random_00401000();
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* source);
void* List_t_GetCurrent_004154A0(PtrList_t* self);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);
CGraphPath* Graph_FindPathByName_007A9650(const char* name);
uint8_t Graph_FindAreaByName_004150B0(const char* name);

int32_t ScriptLevelToAiLevel_00430280(int32_t scriptLevel);
int32_t ClampToMode_0048CB43(int32_t mode);

cAI_GoalDefinition_t* CreateGoalDefinition_00430260(int32_t sourceLine);
void cAI_GoalDefinition_t_SetName_00413520(cAI_GoalDefinition_t* self, const char* name);
void Texture_t_SetD3DTexture_005CA640(cAI_GoalDefinition_t* self, word_t type);  // shared code, sets +2C
void cAI_GoalDefinition_t_SetName30_0041CD90(cAI_GoalDefinition_t* self, const char* name);
void cAI_GoalDefinition_t_SetTargetName_00437360(cAI_GoalDefinition_t* self, const char* name);
void cAI_GoalDefinition_t_SetMemberName_0043A970(cAI_GoalDefinition_t* self, const char* name);
void cAI_GoalDefinition_t_SetCommandNode_007C69B0(cAI_GoalDefinition_t* self, void* node);
void cAI_GoalDefinition_t_SetCommandPosition_007C6A10(cAI_GoalDefinition_t* self, const Vec4* position);
void cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(cAI_GoalDefinition_t* self, int32_t level);
void cAI_GoalDefinition_t_SetCommandRadius_0045EE70(cAI_GoalDefinition_t* self, float radius);
void cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(cAI_GoalDefinition_t* self, int32_t duration);
void cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(cAI_GoalDefinition_t* self, int32_t areaId);
void cAI_GoalDefinition_t_SetCommandMoveSpeedKind_007C6B80(cAI_GoalDefinition_t* self, int32_t kind);
void cAI_GoalDefinition_t_SetReversePath_007C6BE0(cAI_GoalDefinition_t* self, int32_t reverse);

cAI_GoalDefinition_t* cAI_Manager_t_FindGoal_007B3E50(cAI_Manager_t* self, const char* name);
void cAI_Manager_t_AddGoal_0042F890(cAI_Manager_t* self, cAI_GoalDefinition_t* goal);
int32_t cAI_Manager_t_LinkArea_007B3EE0(uint8_t area, const char* name);
void cAI_Manager_t_InitSearchDetails_0042FA90(cAI_SearchDetails_t* details);
void cAI_Manager_t_ClearPriorityRecord_0042F9B0(cAI_Manager_t* self, uint8_t index);
void cAI_Manager_t_InitRequest_0042FD00(cAI_HelpRequest_t* request);
void cAI_Manager_t_ClearRecentPosition_0042FEA0(cAI_Manager_t* self, uint8_t index);
cAI_IdlePathNode_t* CreateIdlePathNode_00432E00();

int32_t cAI_IdentifierManager_t_FindSearchDetails_007B1A00(cAI_IdentifierManager_t* self, const char* name);
int32_t cAI_IdentifierManager_t_AllocateSearchDetails_0042D370(cAI_IdentifierManager_t* self, const char* name);

int32_t AIEntityManager_t_RemoveGoalFromDefinition_007ACCF0(AIEntityManager_t* self, const char* leaderName,
                                                            const char* subpackName, cAI_GoalDefinition_t* definition);
int32_t AIEntityManager_t_IsEnemyKnown_007AC010(AIEntityManager_t* self, const char* leaderName,
                                                const char* entityName);
int32_t AIEntityManager_t_IsEnemySeenAtLevel_004C3230(AIEntityManager_t* self, const char* leaderName,
                                                      const char* enemyName, int32_t level);
void AIEntityManager_t_SetIdleAction_007AC510(AIEntityManager_t* self, const char* name, int32_t kind, int32_t weight,
                                              int32_t waitMin, int32_t waitMax, void* path, word_t param28,
                                              word_t param2C);
void AIEntityManager_t_SetIdleStandard_0041EF10(AIEntityManager_t* self, const char* name, int32_t kind,
                                                int32_t weight, int32_t waitMin, int32_t waitMax);
void AIEntityManager_t_UpdateActivationByArea_0041D770(AIEntityManager_t* self);
void AIEntityManager_t_AddIdlePathNode_004C1B50(AIEntityManager_t* self, const char* name, void* pathNode);

int32_t cAI_BanterManager_t_ChooseCommsPurpose3B_007B29A0(cAI_BanterManager_t* self, int32_t entityId,
                                                          int32_t* purpose);
int32_t cAI_BanterManager_t_ChooseCommsPurpose26_00445C50(cAI_BanterManager_t* self, int32_t entityId,
                                                          int32_t* purpose);
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
AITaskParams_t* CreateCommand_0046D670(int32_t type);
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
AISpeechRequest_t* AllocSpeechRequest_004902B0();
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId, int32_t priority);
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
void AISpeechRequest_t_SetParams_00426020(AISpeechRequest_t* self, AITaskParams_t* params);
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
}
// @abi 0x00401000 eax()
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0057DE70 al(s0,s1,s2)
// @abi 0x00414BF0 eax(ecx,s0)
// @abi 0x004154A0 eax(ecx)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x004171E0 eax(s0)
// @abi 0x007A9650 eax(s0)
// @abi 0x004150B0 al(s0)
// @abi 0x00430280 eax(s0)
// @abi 0x0048CB43 eax(s0)
// @abi 0x00430260 eax(s0)
// @abi 0x00413520 void(ecx,s0)
// @abi 0x005CA640 void(ecx,s0)
// @abi 0x0041CD90 void(ecx,s0)
// @abi 0x00437360 void(ecx,s0)
// @abi 0x0043A970 void(ecx,s0)
// @abi 0x007C69B0 void(ecx,s0)
// @abi 0x007C6A10 void(ecx,s0)
// @abi 0x007C6A70 void(ecx,s0)
// @abi 0x0045EE70 void(ecx,s0)
// @abi 0x007C6AC0 void(ecx,s0)
// @abi 0x007C6B20 void(ecx,s0)
// @abi 0x007C6B80 void(ecx,s0)
// @abi 0x007C6BE0 void(ecx,s0)
// @abi 0x007B3E50 eax(ecx,s0)
// @abi 0x0042F890 void(ecx,s0)
// @abi 0x007B3EE0 eax(s0:b,s1)
// @abi 0x0042FA90 void(s0)
// @abi 0x0042F9B0 void(ecx,s0:b)
// @abi 0x0042FD00 void(s0)
// @abi 0x0042FEA0 void(ecx,s0:b)
// @abi 0x00432E00 eax()
// @abi 0x007B1A00 eax(ecx,s0)
// @abi 0x0042D370 eax(ecx,s0)
// @abi 0x007ACCF0 eax(ecx,s0,s1,s2)
// @abi 0x007AC010 eax(ecx,s0,s1)
// @abi 0x004C3230 eax(ecx,s0,s1,s2)
// @abi 0x007AC510 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
// @abi 0x0041EF10 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x0041D770 void(ecx)
// @abi 0x004C1B50 void(ecx,s0,s1)
// @abi 0x007B29A0 eax(ecx,s0,s1)
// @abi 0x00445C50 eax(ecx,s0,s1)
// @abi 0x00474020 eax(ecx)
// @abi 0x0046D670 eax(s0)
// @abi 0x00427840 void(ecx,s0)
// @abi 0x004278B0 void(ecx,s0)
// @abi 0x0044895C void(ecx,s0)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x004902B0 eax()
// @abi 0x00425F20 void(ecx,s0,s1)
// @abi 0x005DF380 eax(ecx,s0)
// @abi 0x00426020 void(ecx,s0)
// @abi 0x007ADFA0 void(ecx,s0,s1)

// Every goal starts the same way. The number is the line in the original source (debug allocator).
static cAI_GoalDefinition_t* NewGoal(int32_t sourceLine, const char* goalName, GoalType type)
{
    cAI_GoalDefinition_t* goal = CreateGoalDefinition_00430260(sourceLine);
    cAI_GoalDefinition_t_SetName_00413520(goal, goalName);
    Texture_t_SetD3DTexture_005CA640(goal, type);
    return goal;
}

// ---- Goals ----

// Script command 157: takes a goal away from a leader's subpack.
// @fn 0x007B4330 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptRemoveGoalFromSubpack_007B4330(cAI_Manager_t* self, const char* leaderName,
                                                                      const char* subpackName, const char* goalName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName) || IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = cAI_Manager_t_FindGoal_007B3E50(self, goalName);
    return AIEntityManager_t_RemoveGoalFromDefinition_007ACCF0(EntityManager(self), leaderName, subpackName, goal);
}

// Script command: a goal to hunt an enemy. The third argument is not used.
// @fn 0x00466180 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalHuntEnemy_00466180(cAI_Manager_t* self, const char* goalName,
                                                                    const char* enemyName, int32_t /*unused*/,
                                                                    uint32_t duration)
{
    if (IsEmpty(goalName) || IsEmpty(enemyName)) {
        return SCRIPT_FAILED;
    }
    if (duration == 0 || duration > HUNT_MAX_DURATION) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = NewGoal(0x653, goalName, GOAL_HUNT_ENEMY);
    cAI_GoalDefinition_t_SetName30_0041CD90(goal, enemyName);
    cAI_GoalDefinition_t_SetReversePath_007C6BE0(goal, 0);
    cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(goal, duration);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// Makes a goal to guard a node and hands it back; the caller finishes it and adds it.
// @fn 0x00430B50 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_DefineGoalGuard_00430B50(cAI_Manager_t* self, const char* goalName, int32_t level,
                                                          const char* nodeName, float radius, float duration,
                                                          int32_t memberCount, cAI_GoalDefinition_t** goal)
{
    if (IsEmpty(goalName) || IsEmpty(nodeName)) {
        return SCRIPT_FAILED;
    }
    GraphNode_t* node = Graph_FindNodeByName_004171E0(nodeName);
    if (!node) {
        return SCRIPT_FAILED;
    }
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    if (aiLevel == AI_LEVEL_HIGHEST || aiLevel == AI_LEVEL_LOWEST) {
        return SCRIPT_FAILED;
    }
    *goal = nullptr;
    cAI_GoalDefinition_t* newGoal = NewGoal(0x6F5, goalName, GOAL_GUARD);
    cAI_GoalDefinition_t_SetCommandNode_007C69B0(newGoal, node);
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(newGoal, aiLevel);
    cAI_GoalDefinition_t_SetCommandRadius_0045EE70(newGoal, radius);
    cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(newGoal, (int32_t)(int64_t)duration);
    cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(newGoal, memberCount);
    cAI_GoalDefinition_t_SetReversePath_007C6BE0(newGoal, 1);
    *goal = newGoal;
    return SCRIPT_OK;
}

// Script command: a goal to stand at a node and hit a point. The point is lowered by one unit.
// @fn 0x00430C60 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalMeleeAttackVector_00430C60(cAI_Manager_t* self, const char* goalName,
                                                                            const char* memberName, int32_t level,
                                                                            const char* nodeName, const Vec4* target)
{
    if (IsEmpty(goalName) || IsEmpty(nodeName)) {
        return SCRIPT_FAILED;
    }
    GraphNode_t* node = Graph_FindNodeByName_004171E0(nodeName);
    if (!node || !target || IsZero(target)) {
        return SCRIPT_FAILED;
    }
    if (Vec4NearlyEqual_0057DE70(target, (const Vec4*)&node->Position, 1e-5f)) {
        return SCRIPT_FAILED;
    }
    Vec4 position = *target;
    position.y -= 1.0f;
    cAI_GoalDefinition_t* goal = NewGoal(0x80B, goalName, GOAL_MELEE_ATTACK_VECTOR);
    cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(goal, ScriptLevelToAiLevel_00430280(level));
    cAI_GoalDefinition_t_SetCommandNode_007C69B0(goal, node);
    cAI_GoalDefinition_t_SetCommandPosition_007C6A10(goal, &position);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// Script command: a goal to shoot at a point, from a node if one is named. The member name
// "EVERYONE" gives the goal to the whole subpack.
// @fn 0x00430DB0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalShootVector_00430DB0(cAI_Manager_t* self, const char* goalName,
                                                                      const char* memberName, int32_t level,
                                                                      const char* nodeName, const Vec4* target)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    bool everyone = strcmp(memberName, "EVERYONE") == 0;
    GraphNode_t* node = nullptr;
    if (!IsEmpty(nodeName)) {
        node = Graph_FindNodeByName_004171E0(nodeName);
        if (!node) {
            return SCRIPT_FAILED;
        }
    }
    if (IsZero(target)) {
        return SCRIPT_FAILED;
    }
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    cAI_GoalDefinition_t* goal = NewGoal(0x860, goalName, GOAL_SHOOT_VECTOR);
    if (!everyone) {
        cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    }
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(goal, aiLevel);
    if (node) {
        cAI_GoalDefinition_t_SetCommandNode_007C69B0(goal, node);
    }
    cAI_GoalDefinition_t_SetCommandPosition_007C6A10(goal, target);
    cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(goal, everyone ? MEMBER_COUNT_EVERYONE : 1);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// Script command: a goal to be somebody's buddy around a node.
// @fn 0x00430EE0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalBuddy_00430EE0(cAI_Manager_t* self, const char* goalName,
                                                                const char* memberName, const char* targetName,
                                                                const char* nodeName, float radius)
{
    if (IsEmpty(goalName) || IsEmpty(memberName) || IsEmpty(targetName)) {
        return SCRIPT_FAILED;
    }
    if (IsEmpty(nodeName) || radius <= 0.0f) {
        return SCRIPT_FAILED;
    }
    GraphNode_t* node = Graph_FindNodeByName_004171E0(nodeName);
    if (!node) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = NewGoal(0x91F, goalName, GOAL_BUDDY);
    cAI_GoalDefinition_t_SetTargetName_00437360(goal, targetName);
    cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    cAI_GoalDefinition_t_SetCommandNode_007C69B0(goal, node);
    cAI_GoalDefinition_t_SetCommandRadius_0045EE70(goal, radius);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// Adds a goal to go to a node or to an entity. How close is close enough depends on the speed
// (0 is the kind with the wide radius) and on whether the target is an entity.
// @fn 0x00430FF0 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9)
extern "C" int32_t cAI_Manager_t_DefineGoalGoto_00430FF0(cAI_Manager_t* self, const char* goalName,
                                                         const char* memberName, int32_t level, GraphNode_t* node,
                                                         Vec4* direction, int32_t speed, int32_t reversePath,
                                                         int32_t valueB8, const char* targetName, int32_t valueBC)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    bool everyone = strcmp(memberName, "EVERYONE") == 0;
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    if (aiLevel == AI_LEVEL_LOWEST) {
        return SCRIPT_FAILED;
    }
    int32_t speedKind = ClampToMode_0048CB43(speed);
    bool hasTarget = targetName != nullptr;

    cAI_GoalDefinition_t* goal = NewGoal(0xA2E, goalName, GOAL_GOTO);
    if (!everyone) {
        cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    }
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(goal, aiLevel);
    if (node) {
        cAI_GoalDefinition_t_SetCommandNode_007C69B0(goal, node);
    }
    if (direction) {
        cAI_GoalDefinition_t_SetCommandPosition_007C6A10(goal, direction);
    }
    cAI_GoalDefinition_t_SetCommandMoveSpeedKind_007C6B80(goal, speedKind);
    cAI_GoalDefinition_t_SetReversePath_007C6BE0(goal, reversePath);

    float radius;
    if (speedKind == 0) {
        radius = hasTarget ? 1.8f : 0.8f;
    } else {
        radius = hasTarget ? 1.4f : 0.4f;
    }
    cAI_GoalDefinition_t_SetCommandRadius_0045EE70(goal, radius);

    goal->valueB8 = valueB8;
    goal->valueBC = valueBC;
    if (hasTarget) {
        cAI_GoalDefinition_t_SetTargetName_00437360(goal, targetName);
    }
    cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(goal, everyone ? MEMBER_COUNT_EVERYONE : 1);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// Script command: a goal to circle an enemy at a whole-number radius.
// @fn 0x00431170 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalOrbit_00431170(cAI_Manager_t* self, const char* goalName,
                                                                const char* memberName, int32_t level,
                                                                const char* name30, uint32_t radius, int32_t duration,
                                                                int32_t memberCount)
{
    if (IsEmpty(goalName) || IsEmpty(name30)) {
        return SCRIPT_FAILED;
    }
    if (!IsEmpty(memberName) && memberCount > MAX_COUNT_FOR_NAMED_MEMBER) {
        return SCRIPT_FAILED;
    }
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    if (aiLevel == AI_LEVEL_LOWEST) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = NewGoal(0xABD, goalName, GOAL_ORBIT);
    cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(goal, aiLevel);
    cAI_GoalDefinition_t_SetCommandRadius_0045EE70(goal, (float)radius);
    cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(goal, duration);
    cAI_GoalDefinition_t_SetName30_0041CD90(goal, name30);
    cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(goal, memberCount);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// Adds a goal to hide. Unlike the others it does not check the goal's own name.
// @fn 0x00431280 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_DefineGoalHide_00431280(cAI_Manager_t* self, const char* goalName,
                                                         const char* memberName, int32_t level, const char* name30,
                                                         int32_t memberCount, float radius, int32_t duration)
{
    if (IsEmpty(name30)) {
        return SCRIPT_FAILED;
    }
    if (!IsEmpty(memberName) && memberCount > MAX_COUNT_FOR_NAMED_MEMBER) {
        return SCRIPT_FAILED;
    }
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    if (aiLevel == AI_LEVEL_LOWEST) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = NewGoal(0xB51, goalName, GOAL_HIDE);
    cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(goal, aiLevel);
    cAI_GoalDefinition_t_SetName30_0041CD90(goal, name30);
    cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(goal, memberCount);
    cAI_GoalDefinition_t_SetCommandRadius_0045EE70(goal, radius);
    cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(goal, duration);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// ---- Enemies, idling, areas and searching ----

// Script command 175: does the leader know the enemy at least at this level?
// @fn 0x007B4520 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptCanLeaderSenseEnemy_007B4520(cAI_Manager_t* self, const char* leaderName,
                                                                    const char* enemyName, int32_t level)
{
    if (IsEmpty(leaderName) || IsEmpty(enemyName)) {
        return SCRIPT_FAILED;
    }
    if (!AIEntityManager_t_IsEnemyKnown_007AC010(EntityManager(self), leaderName, enemyName)) {
        return 0;
    }
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    return AIEntityManager_t_IsEnemySeenAtLevel_004C3230(EntityManager(self), leaderName, enemyName, aiLevel);
}

// Script command: gives an entity a patrol along a named path as an idle action.
// @fn 0x007B45F0 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" int32_t cAI_Manager_t_ScriptSetIdlePatrol_007B45F0(cAI_Manager_t* self, const char* name, int32_t idleType,
                                                              int32_t level, uint32_t minimum, uint32_t maximum,
                                                              const char* pathName, int32_t a7, int32_t a8)
{
    if (IsEmpty(name) || IsEmpty(pathName)) {
        return SCRIPT_FAILED;
    }
    if (idleType != IDLE_ACTION_PATROL || minimum > maximum) {
        return SCRIPT_FAILED;
    }
    CGraphPath* path = Graph_FindPathByName_007A9650(pathName);
    if (!path) {
        return SCRIPT_FAILED;
    }
    int32_t weight = ScriptLevelToAiLevel_00430280(level);
    AIEntityManager_t_SetIdleAction_007AC510(EntityManager(self), name, IDLE_ACTION_PATROL, weight, minimum, maximum,
                                             path, a7, a8);
    return SCRIPT_OK;
}

// Script command 180: gives an entity the standard idle action.
// @fn 0x007B4770 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptSetIdleStandard_007B4770(cAI_Manager_t* self, const char* name,
                                                                int32_t idleType, int32_t level, uint32_t minimum,
                                                                uint32_t maximum)
{
    if (IsEmpty(name) || idleType != IDLE_ACTION_STANDARD || minimum > maximum) {
        return SCRIPT_FAILED;
    }
    int32_t weight = ScriptLevelToAiLevel_00430280(level);
    AIEntityManager_t_SetIdleStandard_0041EF10(EntityManager(self), name, IDLE_ACTION_STANDARD, weight, minimum,
                                               maximum);
    return SCRIPT_OK;
}

// Script commands 1BB to 1BE: links an area to up to four others. A null name is skipped.
// @fn 0x007B4920 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptLinkAreas_007B4920(cAI_Manager_t* self, const char* areaName,
                                                          const char* linked1, const char* linked2,
                                                          const char* linked3, const char* linked4)
{
    if (IsEmpty(areaName)) {
        return SCRIPT_FAILED;
    }
    uint8_t area = Graph_FindAreaByName_004150B0(areaName);
    if (area == AREA_NONE) {
        return SCRIPT_FAILED;
    }
    if (!cAI_Manager_t_LinkArea_007B3EE0(area, linked1) || !cAI_Manager_t_LinkArea_007B3EE0(area, linked2) ||
        !cAI_Manager_t_LinkArea_007B3EE0(area, linked3) || !cAI_Manager_t_LinkArea_007B3EE0(area, linked4)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_UpdateActivationByArea_0041D770(EntityManager(self));
    return SCRIPT_OK;
}

// Script command 197: stores search details under a new name. For a name that already exists the
// original overwrites the default record instead of that name's own.
// @fn 0x004319C0 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" int32_t cAI_Manager_t_ScriptSetSearchDetails_004319C0(cAI_Manager_t* self, const char* name, float radius,
                                                                 int32_t restrictToArea, float maxLightPercent,
                                                                 int32_t keepPercent, int32_t markPercent,
                                                                 int32_t reassignTime, int32_t value1C)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    cAI_SearchDetails_t* details = &self->defaultSearchDetails;
    int32_t index = cAI_IdentifierManager_t_FindSearchDetails_007B1A00(&g_AiIdentifierManager_006E5968, name);
    bool isNew = index == SEARCH_DETAILS_NONE;
    if (isNew) {
        details = &self->searchDetails[self->numSearchDetails];
        index = cAI_IdentifierManager_t_AllocateSearchDetails_0042D370(&g_AiIdentifierManager_006E5968, name);
    }
    cAI_Manager_t_InitSearchDetails_0042FA90(details);
    details->index = index;
    details->radius = radius;
    details->restrictToArea = restrictToArea;
    details->maxLight = (float)(maxLightPercent / 100.0);
    details->keepPercent = keepPercent;
    details->markPercent = markPercent;
    details->reassignTime = reassignTime;
    AT(int32_t, details, 0x1C) = value1C;
    if (isNew) {
        self->numSearchDetails++;
    }
    return SCRIPT_OK;
}

// ---- Priority records ----

// Notes a priority for an id: the highest one asked for in the current frame stays.
// With all 16 records in use the original writes past the array, onto the count itself.
// @fn 0x007B4A40 void(ecx,s0,s1:b)
extern "C" void cAI_Manager_t_SetPriorityRecord_007B4A40(cAI_Manager_t* self, int32_t id, uint8_t priority)
{
    cAI_PriorityRecord_t* records = PriorityRecords(self);
    uint8_t index = MAX_PRIORITY_RECORDS;
    uint8_t used = 0;
    for (uint8_t i = 0; i < MAX_PRIORITY_RECORDS && used != self->numPriorityRecords; i++) {
        if (records[i].id != 0) {
            used++;
            if (records[i].id == id) {
                index = i;
                break;
            }
        }
    }

    if (index == MAX_PRIORITY_RECORDS) {
        for (uint8_t i = 0; i < MAX_PRIORITY_RECORDS; i++) {
            if (records[i].id == 0) {
                index = i;
                break;
            }
        }
        cAI_Manager_t_ClearPriorityRecord_0042F9B0(self, index);
        records[index].id = id;
        self->numPriorityRecords++;
    }

    cAI_PriorityRecord_t* record = &records[index];
    if (record->frame != g_AiFrameCounter_0075F71C || record->priority < priority) {
        record->priority = priority;
        record->frame = g_AiFrameCounter_0075F71C;
    }
}

// ---- Positions ----

// Is any hunter nearer to the position than the radius?
// @fn 0x00431B60 eax(s0,s1)
extern "C" int32_t cAI_Manager_t_IsPlayerListEntityNear_00431B60(const Vec4* position, float radius)
{
    if (!position || radius <= 0.0f) {
        return 0;
    }
    if (g_Hunters_00758834.count == 0) {
        return 0;
    }
    float radiusSq = radius * radius;
    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    if (!g_Hunters_00758834.cursor) {
        return 0;
    }
    void* entity = g_Hunters_00758834.cursor->data;
    while (entity) {
        const Vec4* entityPosition = EntityPosition(entity);
        if (entityPosition) {
            Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&offset, position, entityPosition);
            if (radiusSq > Vec3_LengthSquared_0060DA30(&offset)) {
                return 1;
            }
        }
        if (g_Hunters_00758834.cursor) {
            g_Hunters_00758834.cursor = g_Hunters_00758834.cursor->next;
        }
        entity = List_t_GetCurrent_004154A0(&g_Hunters_00758834);
    }
    return 0;
}

// Squared distance from the player. Without a player ped the original passes a null position on.
static float DistanceSqToPlayer(const Vec4* position)
{
    CAutoPed* ped = g_AiPeds_006E5A70[g_AiEntities_006E5B74[PLAYER_AI_ID]->id];
    const Vec4* playerPosition = ped ? EntityPosition(ped) : nullptr;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, position, playerPosition);
    return Vec3_LengthSquared_0060DA30(&offset);
}

// While nobody has seen the player this frame, keeps the offered position closest to the player.
// @fn 0x00431CA0 void(ecx,s0)
extern "C" void cAI_Manager_t_UpdateNearestUnseenPosition_00431CA0(cAI_Manager_t* self, const Vec4* position)
{
    if (self->playerSeenFrame == g_AiFrameCounter_0075F71C || !g_AiEntities_006E5B74[PLAYER_AI_ID]) {
        return;
    }
    float distSq = DistanceSqToPlayer(position);
    uint32_t& nearestUnseenFrame = AT(uint32_t, self, 0x81C);
    if (nearestUnseenFrame != g_AiFrameCounter_0075F71C || self->nearestUnseenDistSq > distSq) {
        self->nearestUnseenDistSq = distSq;
        AT(Vec4, self, 0x828) = *position;  // nearestUnseenPosition and its w
        nearestUnseenFrame = g_AiFrameCounter_0075F71C;
    }
}

// Keeps the threat position of this frame that is closest to the player.
// @fn 0x00431D80 void(ecx,s0)
extern "C" void cAI_Manager_t_UpdateNearestThreatPosition_00431D80(cAI_Manager_t* self, const Vec4* position)
{
    if (!g_AiEntities_006E5B74[PLAYER_AI_ID]) {
        return;
    }
    float distSq = DistanceSqToPlayer(position);
    if (self->nearestThreatFrame != g_AiFrameCounter_0075F71C || self->nearestThreatDistSq > distSq) {
        self->nearestThreatDistSq = distSq;
        AT(Vec4, self, 0x83C) = *position;  // nearestThreatPosition and its w
        self->nearestThreatFrame = g_AiFrameCounter_0075F71C;
    }
}

// ---- Gestures ----

// Makes an entity say the line that belongs to a gesture. Some gestures only speak now and then.
// @fn 0x004327A0 void(ecx,s0:b,s1)
extern "C" void cAI_Manager_t_PlayGestureSpeech_004327A0(cAI_Manager_t* self, uint8_t gestureIndex, int32_t entityId)
{
    if (!entityId) {
        return;
    }
    int32_t phrase = 0x45;
    switch (self->gestures[gestureIndex].type) {
    case 2:
        if ((uint32_t)Random_00401000() % 3 == 0) {
            phrase = 0x34;
        }
        break;
    case 3:
        phrase = 0x10;
        break;
    case 4:
        cAI_BanterManager_t_ChooseCommsPurpose3B_007B29A0(&g_AiBanterManager_006E5DC0, entityId, &phrase);
        break;
    case 5: {
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (!ped) {
            return;
        }
        PedCondition_t* condition = AT(PedCondition_t*, ped, 0xF50);
        bool speak;
        if (condition && PedCondition_t_IsTimedStateActive_00474020(condition)) {
            speak = (uint32_t)Random_00401000() % 5 < 3;
        } else {
            speak = (uint32_t)Random_00401000() % 3 == 0;
        }
        if (!speak ||
            !cAI_BanterManager_t_ChooseCommsPurpose26_00445C50(&g_AiBanterManager_006E5DC0, entityId, &phrase)) {
            return;
        }
        break;
    }
    case 6:
    case 7:
        phrase = 0x20;
        break;
    default:
        return;
    }

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return;
    }
    AITaskParams_t* params = CreateCommand_0046D670(0xE);
    AITaskParams_t_SetAnimPurpose_00427840(params, 0x22);
    AITaskParams_t_SetAnimWaitMode_004278B0(params, 1);
    AITaskParams_t_SetPhrase_0044895C(params, phrase);
    AITaskParams_t_SetDuration_00427C80(params, 0);

    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, 6);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    AIEntity_t_QueueSpeechRequest_007ADFA0(entity, request, 0);
}

// ---- Help requests and recent positions ----

// Removes one help request and moves the later ones up.
// @fn 0x00432950 void(ecx,s0:b)
extern "C" void cAI_Manager_t_RemoveRequest_00432950(cAI_Manager_t* self, uint8_t index)
{
    for (uint8_t next = index + 1; next < self->numHelpRequests; next++) {
        self->helpRequests[index] = self->helpRequests[next];
        index++;
    }
    cAI_Manager_t_InitRequest_0042FD00(&self->helpRequests[index]);
    self->numHelpRequests--;
}

// Drops the timed-out positions at the front of the list (the oldest) and moves the rest up.
// @fn 0x00432A60 void(ecx)
extern "C" void cAI_Manager_t_ExpireRecentPositions_00432A60(cAI_Manager_t* self)
{
    if (self->numRecentPositions == 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);

    uint8_t expired = 0;
    while (expired < self->numRecentPositions &&
           cGEN_Timer_t_HasPassed_00569AB0(self->recentPositions[expired].expireTime)) {
        expired++;
    }
    if (expired > 0) {
        uint8_t kept = 0;
        for (uint8_t from = expired; from < self->numRecentPositions; from++) {
            self->recentPositions[kept] = self->recentPositions[from];
            kept++;
        }
        for (uint8_t i = kept; i < self->numRecentPositions; i++) {
            cAI_Manager_t_ClearRecentPosition_0042FEA0(self, i);
        }
        self->numRecentPositions = kept;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- Idle paths ----

// Script command 1A7: adds a node to an entity's idle path. Does nothing, successfully, when the
// third argument is 0 or there is no memory.
// @fn 0x007B4DC0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptAddIdlePathNode_007B4DC0(cAI_Manager_t* self, const char* name,
                                                                const char* nodeName, int32_t a3, int32_t a4,
                                                                Vec4* direction)
{
    if (IsEmpty(name) || IsEmpty(nodeName)) {
        return SCRIPT_FAILED;
    }
    if (a3 == 0) {
        return SCRIPT_OK;
    }
    GraphNode_t* node = Graph_FindNodeByName_004171E0(nodeName);
    if (!node) {
        return SCRIPT_FAILED;
    }
    cAI_IdlePathNode_t* pathNode = CreateIdlePathNode_00432E00();
    if (pathNode) {
        pathNode->node = node;
        AT(int32_t, pathNode, 0x04) = a3;
        Vec4_t_Set_00414BF0(&pathNode->direction, direction);
        AT(int32_t, pathNode, 0x18) = a4;
        AIEntityManager_t_AddIdlePathNode_004C1B50(EntityManager(self), name, pathNode);
    }
    return SCRIPT_OK;
}
