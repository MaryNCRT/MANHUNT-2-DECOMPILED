// AIEntityManager_t operations that take entity names from the level scripts: subpack settings
// and queries, idle routines, senses, animation, speech and activation.
//
// Most of them look the entity up by name and hand the work to its AIEntity_t. The int32_t
// results go back to the script: 1 or 0 for an answer, 1 for success, -1 for failure.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"

enum {
    ENTITY_INDEX_NONE = 0x30,
    SUBPACK_NONE = 0x21,
    ENTITY_FLAG_800 = 0x800,  // counts as idle; meaning unknown
};

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern CAutoPed* g_AiPeds_006E5A70[];       // game entity of each AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // AI side of each AI id
extern uint32_t g_AiFrameCounter_0075F71C;

// @abi 0x0041D890 al(ecx,s0)
uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name);
// @abi 0x0041D8F0 al(ecx,s0)
uint8_t AIEntityManager_t_FindIndexById_0041D8F0(AIEntityManager_t* self, int32_t id);
// @abi 0x0041DB10 void(ecx,s0)
void AIEntityManager_t_RemoveEnemyFromAll_0041DB10(AIEntityManager_t* self, int32_t enemyId);
// @abi 0x0041DB80 void(ecx,s0)
void AIEntityManager_t_RemoveFromLeader_0041DB80(AIEntityManager_t* self, int32_t id);
// @abi 0x007AB4B0 void(ecx,s0)
void AIEntityManager_t_RemoveBuddyGoalsFromAll_007AB4B0(AIEntityManager_t* self, int32_t buddyId);
// @abi 0x0041D770 void(ecx)
void AIEntityManager_t_UpdateActivationByArea_0041D770(AIEntityManager_t* self);

// @abi 0x007B19A0 eax(ecx,s0)
int32_t cAI_IdentifierManager_t_FindSubpack_007B19A0(cAI_IdentifierManager_t* self, const char* name);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);

// @abi 0x00420B10 void(ecx,s0)
void AIEntity_t_RemoveAllSubpackGoals_00420B10(AIEntity_t* self, int32_t subpackId);
// @abi 0x00420B20 void(ecx,s0,s1)
void AIEntity_t_SetSubpackCombatType_00420B20(AIEntity_t* self, int32_t subpackId, int32_t stance);
// @abi 0x00420B30 void(ecx,s0,s1,s2)
void AIEntity_t_SetSubpackDistances_00420B30(AIEntity_t* self, int32_t subpackId, int32_t which, word_t distance);
// @abi 0x00420B40 void(ecx,s0,s1,s2)
void AIEntity_t_SetSubpackTimeRange_00420B40(AIEntity_t* self, int32_t subpackId, int32_t first, int32_t last);
// @abi 0x00420B50 void(ecx,s0,s1)
void AIEntity_t_SetSubpackIgnoreBoundary_00420B50(AIEntity_t* self, int32_t subpackId, int32_t ignore);
// @abi 0x00420B60 void(ecx,s0,s1)
void Sub_00420B60(AIEntity_t* self, word_t subpackId, float distance);
// @abi 0x00420BB0 eax(ecx,s0)
int32_t AIEntity_t_HasEnemy_00420BB0(AIEntity_t* self, int32_t enemyId);
// @abi 0x00420BE0 eax(ecx,s0)
int32_t AIEntity_t_GetSubpackMemberCount_00420BE0(AIEntity_t* self, int32_t subpackId);
// @abi 0x00420BF0 eax(ecx,s0,s1)
int32_t AIEntity_t_GetSubpackMemberByIndex_00420BF0(AIEntity_t* self, int32_t subpackId, uint32_t index);
// @abi 0x00420C50 void(ecx,s0)
void AIEntity_t_ForwardMemberToIdleObjective_00420C50(AIEntity_t* self, int32_t memberId);
// @abi 0x00420C60 eax(ecx,s0,s1)
int32_t AIEntity_t_HasGoalInSubpack_00420C60(AIEntity_t* self, int32_t subpackId, const char* goalName);
// @abi 0x00420C80 eax(ecx,s0)
int32_t AIEntity_t_HasSubpack_00420C80(AIEntity_t* self, int32_t subpackId);

// @abi 0x004255A0 void(ecx)
void AIEntity_t_Kill_004255A0(AIEntity_t* self);
// @abi 0x00404480 void(ecx)
void AIEntity_t_ForceActivate_00404480(AIEntity_t* self);
// @abi 0x00421150 eax(ecx)
int32_t AIEntity_t_IsInIdleState_00421150(AIEntity_t* self);
// @abi 0x004205D0 void(ecx,s0)
void AIEntity_t_SetPedFlag20_004205D0(AIEntity_t* self, int32_t set);
// @abi 0x00420630 eax(ecx)
int32_t AIEntity_t_HasPedFlag40_00420630(AIEntity_t* self);
// @abi 0x00420930 void(ecx,s0)
void AIEntity_t_SetCrouchOverride_00420930(AIEntity_t* self, int32_t crouch);
// @abi 0x00420D30 void(ecx,s0)
void AIEntity_t_DisableSightFor_00420D30(AIEntity_t* self, int32_t seconds);
// @abi 0x00420D40 void(ecx,s0,s1:b)
void AIEntity_t_DisableHearingFor_00420D40(AIEntity_t* self, int32_t seconds, uint8_t deafFlag);

// @abi 0x007AD9C0 void(ecx,s0,s1)
void AIEntity_t_SetIdleScripted_007AD9C0(AIEntity_t* self, int32_t scripted, int32_t weapon);
// @abi 0x00420E10 void(ecx,s0)
void AIEntity_t_ClearIdleSlot_00420E10(AIEntity_t* self, int32_t kind);
// @abi 0x00420E30 void(ecx,s0,s1,s2,s3,s4,s5,s6)
void AIEntity_t_SetIdleAction_00420E30(AIEntity_t* self, int32_t kind, int32_t weight, int32_t waitMin,
                                       int32_t waitMax, void* path, word_t param28, word_t param2C);
// @abi 0x00420E50 void(ecx,s0,s1,s2,s3,s4)
void AIEntity_t_SetIdlePatrol_00420E50(AIEntity_t* self, int32_t kind, int32_t weight, int32_t waitMin,
                                       int32_t waitMax, float radius);
// @abi 0x00420E80 void(ecx,s0,s1,s2,s3)
void AIEntity_t_SetIdleStandard_00420E80(AIEntity_t* self, int32_t kind, int32_t weight, int32_t waitMin,
                                         int32_t waitMax);
// @abi 0x00420EA0 void(ecx,s0,s1)
void AIEntity_t_SetScriptedIdleAction_00420EA0(AIEntity_t* self, int32_t kind, int32_t weight);
// @abi 0x00421090 void(ecx,s0,s1)
void AIEntity_t_SetIdleHome_00421090(AIEntity_t* self, void* node, const float* direction);
// @abi 0x00424BC0 void(ecx,s0)
void AIEntity_t_AddIdlePathNode_00424BC0(AIEntity_t* self, void* pathNode);
// @abi 0x00422B80 void(ecx,s0,s1)
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);

// @abi 0x004249C0 void(ecx,s0,s1)
void AIEntity_t_PlayAnim_004249C0(AIEntity_t* self, const char* animName, float loopTime);
// @abi 0x007AE230 void(ecx,s0)
void AIEntity_t_StopAnimByName_007AE230(AIEntity_t* self, const char* name);
// @abi 0x0043F980 void(ecx,s0,s1)
void AIEntity_t_PlaySpeech_0043F980(AIEntity_t* self, int32_t speechType, int32_t priority);
// @abi 0x00424AA0 void(ecx,s0,s1,s2)
void AIEntity_t_PlaySpecificSpeechWithAnim_00424AA0(AIEntity_t* self, int32_t speechSlot, const char* animName,
                                                    float loopTime);
// @abi 0x007ADF00 void(ecx,s0,s1)
void AIEntity_t_SetSpeechTypeEnabled_007ADF00(AIEntity_t* self, int32_t speechType, int32_t enabled);
}

// The AI entity with this name, or null when the name is unknown.
static AIEntity_t* FindEntity(AIEntityManager_t* self, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return nullptr;
    }
    return self->entries[index]->entity;
}

// As FindEntity, but also null when the entity is dead.
static AIEntity_t* FindLivingEntity(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr || entity->isDead != 0) {
        return nullptr;
    }
    return entity;
}

static int32_t FindSubpackId(const char* subpackName)
{
    return cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
}

// ---------------------------------------------------------------- subpacks

// Script: drops every goal of a living leader's subpack. Returns 1, or -1 on failure.
// @fn 0x00426AE0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_RemoveAllGoalsForSubpack_00426AE0(AIEntityManager_t* self, const char* leaderName,
                                                                       const char* subpackName)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return -1;
    }
    AIEntity_t_RemoveAllSubpackGoals_00420B10(leader, FindSubpackId(subpackName));
    return 1;
}

// Script: sets how a subpack fights. Returns 1, 0 when the leader is unknown, or -1 when it is dead.
// @fn 0x007ABBE0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_SetSubpackCombatType_007ABBE0(AIEntityManager_t* self, const char* leaderName,
                                                                   const char* subpackName, int32_t combatType)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (leader->isDead != 0) {
        return -1;
    }
    AIEntity_t_SetSubpackCombatType_00420B20(leader, FindSubpackId(subpackName), combatType);
    return 1;
}

// Script: sets one of a subpack's three distances; `which` is 0, 1 or 2. Returns 1, or -1 on failure.
// @fn 0x007ABC90 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t AIEntityManager_t_SetSubpackDistances_007ABC90(AIEntityManager_t* self, const char* leaderName,
                                                                  const char* subpackName, int32_t which, word_t distance)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return -1;
    }
    AIEntity_t_SetSubpackDistances_00420B30(leader, FindSubpackId(subpackName), which, distance);
    return 1;
}

// Script: sets the range of idle animations a subpack picks from. Returns 1, or -1 on failure.
// @fn 0x007ABD40 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t AIEntityManager_t_SetSubpackTimeRange_007ABD40(AIEntityManager_t* self, const char* leaderName,
                                                                  const char* subpackName, int32_t first, int32_t last)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return -1;
    }
    AIEntity_t_SetSubpackTimeRange_00420B40(leader, FindSubpackId(subpackName), first, last);
    return 1;
}

// Script: lets a subpack ignore its boundary, or not. Returns 1, or -1 on failure.
// @fn 0x00469900 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_SetSubpackIgnoreBoundary_00469900(AIEntityManager_t* self, const char* leaderName,
                                                                       const char* subpackName, int32_t ignoreBoundary)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return -1;
    }
    AIEntity_t_SetSubpackIgnoreBoundary_00420B50(leader, FindSubpackId(subpackName), ignoreBoundary);
    return 1;
}

// Script: sets a subpack's boundary distance. Returns 1, or -1 on failure.
// @fn 0x0041E510 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_SetSubpackBoundaryDistance_0041E510(AIEntityManager_t* self, const char* leaderName,
                                                                         const char* subpackName, float distance)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return -1;
    }
    Sub_00420B60(leader, FindSubpackId(subpackName), distance);
    return 1;
}

// Takes a dying entity out of everyone's plans (enemy lists, its leader's pack, buddy goals)
// and marks it dead.
// @fn 0x007ABEE0 void(ecx,s0)
extern "C" void AIEntityManager_t_OnEntityDied_007ABEE0(AIEntityManager_t* self, int32_t id)
{
    if (AIEntityManager_t_FindIndexById_0041D8F0(self, id) == ENTITY_INDEX_NONE) {
        return;
    }
    AIEntityManager_t_RemoveEnemyFromAll_0041DB10(self, id);
    AIEntityManager_t_RemoveFromLeader_0041DB80(self, id);
    AIEntityManager_t_RemoveBuddyGoalsFromAll_007AB4B0(self, id);
    AIEntity_t_Kill_004255A0(g_AiEntities_006E5B74[id]);
}

// Script: how many members a living leader's subpack has; 0 when there is no such subpack.
// @fn 0x00469DF0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_GetNumInSubpack_00469DF0(AIEntityManager_t* self, const char* leaderName,
                                                              const char* subpackName)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return 0;
    }
    int32_t subpackId = FindSubpackId(subpackName);
    if (subpackId == SUBPACK_NONE) {
        return 0;
    }
    return AIEntity_t_GetSubpackMemberCount_00420BE0(leader, subpackId);
}

// Script: the AI id of one member of a living leader's subpack; 0 when there is no such subpack.
// @fn 0x007ABF70 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_GetEntityInSubpack_007ABF70(AIEntityManager_t* self, const char* leaderName,
                                                                 const char* subpackName, uint32_t memberIndex)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return 0;
    }
    int32_t subpackId = FindSubpackId(subpackName);
    if (subpackId == SUBPACK_NONE) {
        return 0;
    }
    return AIEntity_t_GetSubpackMemberByIndex_00420BF0(leader, subpackId, memberIndex);
}

// Script: does this leader count the entity as an enemy? Returns 1 or 0, or -1 when either is dead.
// @fn 0x007AC010 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_IsEnemyKnown_007AC010(AIEntityManager_t* self, const char* leaderName,
                                                           const char* entityName)
{
    AIEntity_t* leader = FindEntity(self, leaderName);
    if (leader == nullptr) {
        return 0;
    }
    if (leader->isDead != 0) {
        return -1;
    }
    AIEntity_t* enemy = FindEntity(self, entityName);
    if (enemy == nullptr) {
        return 0;
    }
    if (enemy->isDead != 0) {
        return -1;
    }
    if (enemy->id == 0) {
        return 0;
    }
    return AIEntity_t_HasEnemy_00420BB0(leader, enemy->id) != 0;
}

// Script: does a living leader's subpack have a goal with this name? Returns 1 or 0.
// @fn 0x00496710 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_IsGoalInSubpack_00496710(AIEntityManager_t* self, const char* leaderName,
                                                              const char* subpackName, const char* goalName)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return 0;
    }
    int32_t subpackId = FindSubpackId(subpackName);
    if (subpackId == SUBPACK_NONE) {
        return 0;
    }
    return AIEntity_t_HasGoalInSubpack_00420C60(leader, subpackId, goalName) != 0;
}

// Script: does this living leader have the subpack? Returns 1 or 0.
// @fn 0x007AC0E0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_HasSubpack_007AC0E0(AIEntityManager_t* self, const char* leaderName,
                                                         const char* subpackName)
{
    AIEntity_t* leader = FindLivingEntity(self, leaderName);
    if (leader == nullptr) {
        return 0;
    }
    int32_t subpackId = FindSubpackId(subpackName);
    if (subpackId == SUBPACK_NONE) {
        return 0;
    }
    return AIEntity_t_HasSubpack_00420C80(leader, subpackId) != 0;
}

// ---------------------------------------------------------------- entity state

// Script: is the entity idle? Returns 1 or 0, or -1 when it is unknown or dead.
// @fn 0x0041EB90 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_IsIdle_0041EB90(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindLivingEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (ped != nullptr && (ped->flags & ENTITY_FLAG_800) != 0) {
        return 1;
    }
    return AIEntity_t_IsInIdleState_00421150(entity) != 0;
}

// Script: is the entity's word at +100 set? Returns 1 or 0, or -1 when it is unknown or dead.
// @fn 0x00449570 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_IsEntityFlag100Set_00449570(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindLivingEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    return AT(int32_t, entity, 0x100) != 0;
}

// Script: is the entity's word at +104 set? Returns 1 or 0, or -1 when it is unknown or dead.
// @fn 0x007AC2C0 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_IsEntityFlag104Set_007AC2C0(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindLivingEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    return AT(int32_t, entity, 0x104) != 0;
}

// Script: clears the ped's flag 20 and notes when. Returns 1, or -1 on failure.
// @fn 0x007AC330 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_ClearEntityFlag20_007AC330(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindLivingEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_SetPedFlag20_004205D0(entity, 0);
    entity->flag20Frame = g_AiFrameCounter_0075F71C;
    entity->flag20Value = 0;
    return 1;
}

// Script: sets the ped's flag 20 and notes when. Returns 1, or -1 on failure.
// @fn 0x0042AF70 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_SetEntityFlag20_0042AF70(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindLivingEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_SetPedFlag20_004205D0(entity, 1);
    entity->flag20Frame = g_AiFrameCounter_0075F71C;
    entity->flag20Value = 1;
    return 1;
}

// Script: is the ped's flag 40 set? Returns 1 or 0 (also 0 when dead), or -1 when it is unknown.
// @fn 0x007AC3D0 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_HasEntityFlag40_007AC3D0(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    if (entity->isDead != 0) {
        return 0;
    }
    return AIEntity_t_HasPedFlag40_00420630(entity) != 0;
}

// Script: blinds the entity for some seconds; 0 is for good, -1 gives its sight back.
// @fn 0x007AC450 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_DisableSightFor_007AC450(AIEntityManager_t* self, const char* name, int32_t seconds)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_DisableSightFor_00420D30(entity, seconds);
    }
}

// Script: deafens the entity for some seconds; 0 is for good, -1 gives its hearing back.
// @fn 0x00422CB0 void(ecx,s0,s1,s2)
extern "C" void AIEntityManager_t_DisableHearingFor_00422CB0(AIEntityManager_t* self, const char* name, int32_t seconds,
                                                             int32_t deafFlag)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_DisableHearingFor_00420D40(entity, seconds, (uint8_t)deafFlag);
    }
}

// ---------------------------------------------------------------- idle routines

// Script: puts the entity's idling under script control, optionally with its weapon out.
// @fn 0x0045A550 void(ecx,s0,s1,s2)
extern "C" void AIEntityManager_t_SetIdleScripted_0045A550(AIEntityManager_t* self, const char* name, int32_t scripted,
                                                           int32_t weapon)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_SetIdleScripted_007AD9C0(entity, scripted, weapon);
    }
}

// Script: removes the entity's idle routine of this kind.
// @fn 0x007AC4B0 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_ClearIdleSlot_007AC4B0(AIEntityManager_t* self, const char* name, int32_t kind)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_ClearIdleSlot_00420E10(entity, kind);
    }
}

// Script: gives the entity an idle routine that follows a path.
// @fn 0x007AC510 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void AIEntityManager_t_SetIdleAction_007AC510(AIEntityManager_t* self, const char* name, int32_t kind,
                                                         int32_t weight, int32_t waitMin, int32_t waitMax, void* path,
                                                         word_t param28, word_t param2C)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_SetIdleAction_00420E30(entity, kind, weight, waitMin, waitMax, path, param28, param2C);
    }
}

// Script: gives the entity an idle routine that wanders within a radius.
// @fn 0x0041EEC0 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void AIEntityManager_t_SetIdlePatrol_0041EEC0(AIEntityManager_t* self, const char* name, int32_t kind,
                                                         int32_t weight, int32_t waitMin, int32_t waitMax, float radius)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_SetIdlePatrol_00420E50(entity, kind, weight, waitMin, waitMax, radius);
    }
}

// Script: gives the entity a standard idle routine.
// @fn 0x0041EF10 void(ecx,s0,s1,s2,s3,s4)
extern "C" void AIEntityManager_t_SetIdleStandard_0041EF10(AIEntityManager_t* self, const char* name, int32_t kind,
                                                           int32_t weight, int32_t waitMin, int32_t waitMax)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_SetIdleStandard_00420E80(entity, kind, weight, waitMin, waitMax);
    }
}

// Script: gives the entity one of the scripted idle actions.
// @fn 0x00426290 void(ecx,s0,s1,s2)
extern "C" void AIEntityManager_t_SetIdleAction_00426290(AIEntityManager_t* self, const char* name, int32_t kind,
                                                         int32_t weight)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_SetScriptedIdleAction_00420EA0(entity, kind, weight);
    }
}

// Script: sets where the entity idles and which way it faces there. Returns 1, or -1 when it is unknown.
// @fn 0x00465980 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_SetIdleHome_00465980(AIEntityManager_t* self, const char* name, void* node,
                                                          const float* direction)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_SetIdleHome_00421090(entity, node, direction);
    return 1;
}

// Was the entity hurt in this frame or the one before?
// @fn 0x0041EFB3 eax(ecx)
extern "C" int32_t AIEntity_t_IsFrame1B4Recent_0041EFB3(AIEntity_t* self)
{
    return self->lastPainFrame + 1 >= g_AiFrameCounter_0075F71C;
}

// Script: hands the entity to the idle objective of its subpack. Returns 1, or -1 when the
// entity is unknown or has no leader.
// @fn 0x007AC5A0 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_ForwardToIdleObjective_007AC5A0(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr || entity->leaderId == 0) {
        return -1;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[entity->leaderId];
    if (leader == nullptr) {
        return -1;
    }
    AIEntity_t_ForwardMemberToIdleObjective_00420C50(leader, entity->id);
    return 1;
}

// Script: adds a node to the entity's idle path. The entity takes the node over; when the name
// is unknown nobody frees it (original bug).
// @fn 0x004C1B50 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_AddIdlePathNode_004C1B50(AIEntityManager_t* self, const char* name, void* pathNode)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_AddIdlePathNode_00424BC0(entity, pathNode);
    }
}

// Script: turns the entity to a direction, if it is idle.
// @fn 0x004C2E90 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_SetIdleDirection_004C2E90(AIEntityManager_t* self, const char* name,
                                                            const void* direction)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        AIEntity_t_SetHeading_00422B80(entity, direction, 1);
    }
}

// ---------------------------------------------------------------- activation, animation, speech

// Script: switches the entity's AI on or off.
// @fn 0x007AC640 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_SetActive_007AC640(AIEntityManager_t* self, const char* name, int32_t enabled)
{
    if (AIEntity_t* entity = FindEntity(self, name)) {
        entity->enabled = enabled;
    }
}

// Script: is the entity's AI switched on? Returns 1 or 0 (also 0 for an unknown name), or -1
// when the entry has no AI entity.
// @fn 0x00403550 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_IsActive_00403550(AIEntityManager_t* self, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* entity = self->entries[index]->entity;
    if (entity == nullptr) {
        return -1;
    }
    return entity->enabled != 0;
}

// Script: plays an animation, looped for loopTime unless that is negative (?).
// Returns 1, or -1 when the entity is unknown.
// @fn 0x0041F0F0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_PlayAnim_0041F0F0(AIEntityManager_t* self, const char* name, const char* animName,
                                                       float loopTime)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_PlayAnim_004249C0(entity, animName, loopTime);
    return 1;
}

// Script: stops a scripted animation. Returns 1, or -1 when the entity is unknown.
// @fn 0x0045A5E0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_StopAnim_0045A5E0(AIEntityManager_t* self, const char* name, const char* animName)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_StopAnimByName_007AE230(entity, animName);
    return 1;
}

// Script: makes the entity say a line of this type. Returns 1, or -1 when it is unknown.
// @fn 0x004CD5D0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_PlaySpeech_004CD5D0(AIEntityManager_t* self, const char* name, int32_t speechType,
                                                         int32_t priority)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_PlaySpeech_0043F980(entity, speechType, priority);
    return 1;
}

// Script: makes the entity say one particular line while it plays an animation.
// Returns 1, or -1 when it is unknown or has no game entity.
// @fn 0x0041F210 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t AIEntityManager_t_PlaySpecificSpeechWithAnim_0041F210(AIEntityManager_t* self, const char* name,
                                                                         int32_t speechSlot, const char* animName,
                                                                         float loopTime)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr ||
        cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, entity) == nullptr) {
        return -1;
    }
    AIEntity_t_PlaySpecificSpeechWithAnim_00424AA0(entity, speechSlot, animName, loopTime);
    return 1;
}

// Script: allows or forbids one type of speech. Returns 1, or -1 when the entity is unknown.
// @fn 0x0045E600 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_SetSpeechTypeEnabled_0045E600(AIEntityManager_t* self, const char* name,
                                                                   int32_t speechType, int32_t enabled)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_SetSpeechTypeEnabled_007ADF00(entity, speechType, enabled);
    return 1;
}

// Script: wakes the entity and keeps it awake wherever the player is. Returns 1, or -1 when it is unknown.
// @fn 0x0041F2B0 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_ForceActivate_0041F2B0(AIEntityManager_t* self, const char* name)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_ForceActivate_00404480(entity);
    AIEntityManager_t_UpdateActivationByArea_0041D770(self);
    return 1;
}

// Script: makes the entity crouch or stand. Returns 1, or -1 when it is unknown.
// @fn 0x007AC770 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetCrouchOverride_007AC770(AIEntityManager_t* self, const char* name, int32_t crouch)
{
    AIEntity_t* entity = FindEntity(self, name);
    if (entity == nullptr) {
        return -1;
    }
    AIEntity_t_SetCrouchOverride_00420930(entity, crouch);
    return 1;
}
