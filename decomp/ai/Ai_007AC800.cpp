// The AI entity manager's list of entities (adding, removing, area activation, script settings by
// entity name) and AIEntity_t's thin wrappers around its game interface.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AIPerform_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_EntityInterface.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];           // by AIEntity_t::id
extern AIEntity_t* g_AiEntities_006E5B74[];     // by AIEntity_t::id
extern AIEntity_t* g_PlayerAiEntity_006E5B7C;   // entry 2 of the table above
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint32_t g_AiFrameCounter_0075F71C;

uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name);
AIEntity_t* AIEntityManager_t_CreateAIEntity_0041D920();
void Sub_0041D740(AIEntityManager_t* self);
void AIEntityManager_t_ClearEntityList_0041D7F0(AIEntityManager_t* self);
void AIEntityManager_t_DeleteEntityByIndex_007AB400(AIEntityManager_t* self, uint8_t index);
void AIEntityManager_t_ClearSubpackAreas_00431483(AIEntityManager_t* self, int32_t subpack);
void AIEntityManager_t_Shutdown_0041FBF0(AIEntityManager_t* self);
cAI_Goal_t* AIEntityManager_t_CreateGoalFromScript_0041F8F0(AIEntityManager_t* self, cAI_GoalDefinition_t* definition, int32_t skipTarget);
int32_t AIEntityManager_t_AddGoalForSubpack_00429380(AIEntityManager_t* self, const char* entityName, const char* subpackName, cAI_Goal_t* goal);

void AIEntity_t_SetWeaponDrawnOverride_00420960(AIEntity_t* self, int32_t drawn);
void AIEntity_t_SetLookAt_004D0290(AIEntity_t* self, int32_t targetId);
void AIEntity_t_SetAllowCombat_007ADB30(AIEntity_t* self, int32_t allow);
void AIEntity_t_UpdateActivationByArea_007AE330(AIEntity_t* self, uint8_t playerArea);
void AIEntity_t_RefreshIdleMembers_004211B0(AIEntity_t* self);
void AIEntity_t_Init_004248E0(AIEntity_t* self, void* entity);
void AIEntity_t_CancelPerformRequest_00420720(AIEntity_t* self, word_t commsId);

GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
CAutoPed* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, AIEntity_t* entity);
int32_t cAI_PerformSequence_t_CancelReplyByCommsId_004355B0(void* self, word_t commsId);
void* cAI_GoalDefinition_t_GetName_0045EC50(cAI_GoalDefinition_t* self);
void cAI_Goal_t_SetName_0042AD60(cAI_Goal_t* self, const char* name);
void AiSenses_t_ClearActive_004265E6(void* self);
void DeleteAIGoalData_0046A3A0(cAI_Goal_t* goal);

void CAutoPed_ClearNavTacticsFlag2FC_0051D550(CAutoPed* self);
void CAutoPed_SetNavTacticsFlag2FC_0051D530(CAutoPed* self);
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
void* FindEntityByName_004EC530(const char* name);
void* SpawnStoredEntity_00523F90(const char* name);
word_t Mem_Alloc_00580ED0(word_t size);
}
// @abi 0x0041D890 al(ecx,s0)
// @abi 0x0041D920 eax()
// @abi 0x0041D740 void(ecx)
// @abi 0x0041D7F0 void(ecx)
// @abi 0x007AB400 void(ecx,s0:b)
// @abi 0x00431483 void(ecx,s0)
// @abi 0x0041FBF0 void(ecx)
// @abi 0x0041F8F0 eax(ecx,s0,s1)
// @abi 0x00429380 eax(ecx,s0,s1,s2)
// @abi 0x00420960 void(ecx,s0)
// @abi 0x004D0290 void(ecx,s0)
// @abi 0x007ADB30 void(ecx,s0)
// @abi 0x007AE330 void(ecx,s0:b)
// @abi 0x004211B0 void(ecx)
// @abi 0x004248E0 void(ecx,s0)
// @abi 0x00420720 void(ecx,s0)
// @abi 0x0042C222 eax(ecx,s0)
// @abi 0x004355B0 eax(ecx,s0)
// @abi 0x0045EC50 eax(ecx)
// @abi 0x0042AD60 void(ecx,s0)
// @abi 0x004265E6 void(ecx)
// @abi 0x0046A3A0 void(s0)
// @abi 0x0051D550 void(ecx)
// @abi 0x0051D530 void(ecx)
// @abi 0x004F8A00 eax(ecx)
// @abi 0x004EC530 eax(s0)
// @abi 0x00523F90 eax(s0)
// @abi 0x00580ED0 eax(s0)

namespace {
const uint8_t ENTITY_NOT_FOUND = 0x30;  // one past the last of the 48 entries
const uint8_t AREA_NONE = 0xFF;
const int32_t SUBPACK_COUNT = 32;

// Script commands return these.
const int32_t SCRIPT_OK = 1;
const int32_t SCRIPT_FAILED = -1;

// Byte offsets into aAI_EntityInterface's vtable.
enum InterfaceSlot {
    SLOT_GET_ENTITY = 0x14,
    SLOT_GET_PED = 0x18,
    SLOT_GET_CURRENT_NODE = 0x1C,
    SLOT_FIND_DARK_NEIGHBOUR_NODE = 0x20,
    SLOT_IS_HOLDING_WEAPON = 0x24,
    SLOT_UPDATE_HAS_PROJECTILE = 0x28,
    SLOT_SET_WEAPON_DRAWN = 0x2C,
    SLOT_IS_HELD_WEAPON_LIGHT_ON = 0x30,
    SLOT_SET_DESIRED_WEAPON_KIND = 0x34,
    SLOT_IS_HOLDING_MELEE_WEAPON = 0x38,
    SLOT_IS_HOLDING_GUN = 0x3C,
    SLOT_SET_PED_FLAG_10 = 0x48,
    SLOT_HAS_PED_FLAG_10 = 0x4C,
    SLOT_SET_PED_FLAG_20 = 0x50,
    SLOT_HAS_PED_FLAG_20 = 0x54,
    SLOT_SET_PED_FLAG_40 = 0x58,
    SLOT_HAS_PED_FLAG_40 = 0x5C,
};

AIEntity_t* FindAiEntity(AIEntityManager_t* self, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_NOT_FOUND) {
        return nullptr;
    }
    return self->entries[index]->entity;
}

// Asks the entity's game interface; 0 when it has none.
template <class R> R AskInterface(AIEntity_t* self, InterfaceSlot slot)
{
    aAI_EntityInterface* game = self->entityInterface;
    if (game == nullptr) {
        return 0;
    }
    return CallThis<R>(VFUNC(game, slot), game);
}

void TellInterface(AIEntity_t* self, InterfaceSlot slot, int32_t value)
{
    aAI_EntityInterface* game = self->entityInterface;
    if (game != nullptr) {
        CallThis<void>(VFUNC(game, slot), game, value);
    }
}
}  // namespace

// ---------------------------------------------------------------- settings by entity name

// Forces the named entity's weapon to be drawn or put away.
// @fn 0x007AC800 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetWeaponDrawnOverride_007AC800(AIEntityManager_t* self, const char* name, int32_t drawn)
{
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    AIEntity_t_SetWeaponDrawnOverride_00420960(entity, drawn);
    return SCRIPT_OK;
}

// Sets whether the named entity reacts to enemies.
// @fn 0x00417E20 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetReactToEnemies_00417E20(AIEntityManager_t* self, const char* name, int32_t react)
{
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    entity->reactToEnemies = react;
    return SCRIPT_OK;
}

// Clears (enable) or sets (disable) the navigation tactics' flag at +2FC of the named entity's ped.
// @fn 0x007AC890 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_ClearOrSetNavTacticsFlag2FC_007AC890(AIEntityManager_t* self, const char* name, int32_t clear)
{
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, entity);
    if (ped == nullptr) {
        return SCRIPT_FAILED;
    }
    if (clear != 0) {
        CAutoPed_ClearNavTacticsFlag2FC_0051D550(ped);
    } else {
        CAutoPed_SetNavTacticsFlag2FC_0051D530(ped);
    }
    return SCRIPT_OK;
}

// Sets the byte at +26C of the named entity's ped.
// @fn 0x007AC980 eax(ecx,s0,s1:b)
extern "C" int32_t AIEntityManager_t_SetPedByte26C_007AC980(AIEntityManager_t* self, const char* name, uint8_t value)
{
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, entity);
    if (ped == nullptr) {
        return SCRIPT_FAILED;
    }
    AT(uint8_t, ped, 0x26C) = value;
    return SCRIPT_OK;
}

// Gives the named entity's current graph node and its position. Returns 1 when both are known.
// outPosition is left alone when the entity or its node is missing.
// @fn 0x007ACA10 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_GetNodeAndPosition_007ACA10(AIEntityManager_t* self, const char* name, GraphNode_t** outNode, Vec3** outPosition)
{
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return 0;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(entity);
    *outNode = node;
    if (node == nullptr) {
        return 0;
    }

    Vec3* position = nullptr;
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (ped != nullptr) {
        // The clump's root frame, then the translation row of its world matrix.
        uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
        position = (Vec3*)(frame + 0x70);
    }
    *outPosition = position;
    return position != nullptr;
}

// Makes one entity look at another; an empty target name stops it looking.
// @fn 0x0041F620 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetLookAtTarget_0041F620(AIEntityManager_t* self, const char* name, const char* targetName)
{
    if (self->entryCount == 0) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    int32_t targetId = 0;
    if (targetName[0] != '\0') {
        AIEntity_t* target = FindAiEntity(self, targetName);
        if (target == nullptr) {
            return SCRIPT_FAILED;
        }
        targetId = target->id;
    }
    AIEntity_t_SetLookAt_004D0290(entity, targetId);
    return SCRIPT_OK;
}

// Sets or clears flag 1 of the named entity's ped flags at +308 (a ped with it cannot be tranquilised).
// @fn 0x004336B0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetPedFlags308Bit1_004336B0(AIEntityManager_t* self, const char* name, int32_t set)
{
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (ped == nullptr) {
        return SCRIPT_FAILED;
    }
    if (set != 0) {
        ped->flags308 |= 1u;
    } else {
        ped->flags308 &= ~1u;
    }
    return SCRIPT_OK;
}

// ---------------------------------------------------------------- area activation

// Remembers the area the player is in and lets every entity wake or sleep accordingly.
// @fn 0x0041D770 void(ecx)
extern "C" void AIEntityManager_t_UpdateActivationByArea_0041D770(AIEntityManager_t* self)
{
    if (g_PlayerAiEntity_006E5B7C == nullptr) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(g_PlayerAiEntity_006E5B7C);
    if (node == nullptr || node->AreaIndex == AREA_NONE) {
        return;
    }
    self->playerAreaIndex = node->AreaIndex;
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t_UpdateActivationByArea_007AE330(self->entries[i]->entity, self->playerAreaIndex);
    }
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t_RefreshIdleMembers_004211B0(self->entries[i]->entity);
    }
}

// Updates the activation when the player has moved to another area. Returns nothing: the only
// caller (00420123) overwrites al straight after the call and never reads the rest of eax.
// @fn 0x0041F840 void(ecx)
extern "C" void AIEntityManager_t_OnPlayerAreaChange_0041F840(AIEntityManager_t* self)
{
    if (g_PlayerAiEntity_006E5B7C == nullptr) {
        return;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(g_PlayerAiEntity_006E5B7C);
    if (node != nullptr && node->AreaIndex != AREA_NONE && node->AreaIndex != self->playerAreaIndex) {
        AIEntityManager_t_UpdateActivationByArea_0041D770(self);
    }
}

// Allows or forbids combat for every entity.
// @fn 0x0041F770 eax(ecx,s0)
extern "C" int32_t AIEntityManager_t_SetAllowCombatForAll_0041F770(AIEntityManager_t* self, int32_t allow)
{
    if (self->entryCount == 0) {
        return SCRIPT_FAILED;
    }
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t* entity = self->entries[i]->entity;
        if (entity != nullptr) {
            AIEntity_t_SetAllowCombat_007ADB30(entity, allow);
            if (allow != 0) {
                entity->keepAwake = 0;
            }
        }
    }
    AIEntityManager_t_UpdateActivationByArea_0041D770(self);
    return SCRIPT_OK;
}

// Allows or forbids combat for the named entity.
// @fn 0x007ACAE0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetAllowCombat_007ACAE0(AIEntityManager_t* self, const char* name, int32_t allow)
{
    if (self->entryCount == 0) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = FindAiEntity(self, name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    AIEntity_t_SetAllowCombat_007ADB30(entity, allow);
    AIEntityManager_t_UpdateActivationByArea_0041D770(self);
    return SCRIPT_OK;
}

// ---------------------------------------------------------------- the entity list

// Appends a name and its AI entity to the list. The name (27 characters at most) and the list's
// 48 places are not checked.
// @fn 0x0041F870 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_AddEntry_0041F870(AIEntityManager_t* self, const char* name, AIEntity_t* entity)
{
    AIEntityEntry_t* entry = (AIEntityEntry_t*)Mem_Alloc_00580ED0(0x20);
    char* out = entry->name;
    while ((*out++ = *name++) != '\0') {
    }
    entry->entity = entity;
    self->entries[self->entryCount] = entry;
    self->entryCount++;
    entity->distanceDefault = self->defaultDistance;
}

// Deletes every entity, last one first, and empties the list.
// @fn 0x0041F8C0 void(ecx)
extern "C" void AIEntityManager_t_DeleteAllEntities_0041F8C0(AIEntityManager_t* self)
{
    if (self->entryCount == 0) {
        return;
    }
    while (self->entryCount > 0) {
        AIEntityManager_t_DeleteEntityByIndex_007AB400(self, (uint8_t)(self->entryCount - 1));
    }
    AIEntityManager_t_ClearEntityList_0041D7F0(self);
}

// @fn 0x00438350 void(ecx)
extern "C" void AIEntityManager_t_ClearAllSubpackAreas_00438350(AIEntityManager_t* self)
{
    for (int32_t subpack = 0; subpack < SUBPACK_COUNT; subpack++) {
        AIEntityManager_t_ClearSubpackAreas_00431483(self, subpack);
    }
}

// @fn 0x007ACB70 void(ecx)
extern "C" void AIEntityManager_t_Init_007ACB70(AIEntityManager_t* self)
{
    Sub_0041D740(self);
    AIEntityManager_t_ClearEntityList_0041D7F0(self);
    AIEntityManager_t_ClearAllSubpackAreas_00438350(self);
    self->active = 1;
}

// Builds a goal from its script definition and gives it to a subpack of the named leader.
// @fn 0x007ACBC0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_AddGoalFromDefinition_007ACBC0(AIEntityManager_t* self, const char* entityName, const char* subpackName, cAI_GoalDefinition_t* definition)
{
    cAI_Goal_t* goal = AIEntityManager_t_CreateGoalFromScript_0041F8F0(self, definition, 0);
    if (goal == nullptr) {
        return SCRIPT_FAILED;
    }
    cAI_Goal_t_SetName_0042AD60(goal, (const char*)cAI_GoalDefinition_t_GetName_0045EC50(definition));
    if (AIEntityManager_t_AddGoalForSubpack_00429380(self, entityName, subpackName, goal) != 0) {
        return SCRIPT_OK;
    }
    AiSenses_t_ClearActive_004265E6(goal);
    DeleteAIGoalData_0046A3A0(goal);
    return SCRIPT_FAILED;
}

// Gives the named game entity an AI side, unless it already has one. The entity is spawned from
// the stored instances when it is not in the world. With allowMissing the AI side is made even
// when there is no such entity, and the entity's virtual at +64 is not called.
// @fn 0x00420080 void(ecx,s0,s1)
extern "C" void AIEntityManager_t_AddEntity_00420080(AIEntityManager_t* self, const char* name, int32_t allowMissing)
{
    if (AIEntityManager_t_FindIndexByName_0041D890(self, name) != ENTITY_NOT_FOUND) {
        return;
    }
    void* entity = FindEntityByName_004EC530(name);
    if (entity == nullptr) {
        entity = SpawnStoredEntity_00523F90(name);
    }
    if (allowMissing == 0) {
        if (entity == nullptr) {
            return;
        }
        CallThis<void>(VFUNC(entity, 0x64), entity, (int32_t)0);
    }
    AIEntity_t* aiEntity = AIEntityManager_t_CreateAIEntity_0041D920();
    AIEntity_t_Init_004248E0(aiEntity, entity);
    AIEntityManager_t_AddEntry_0041F870(self, name, aiEntity);
    AIEntityManager_t_UpdateActivationByArea_0041D770(self);
}

// @fn 0x004200F0 void(ecx)
extern "C" void AIEntityManager_t_ShutdownIfActive_004200F0(AIEntityManager_t* self)
{
    if (self->active != 0) {
        AIEntityManager_t_Shutdown_0041FBF0(self);
    }
}

// @fn 0x004202A0 void(ecx,s0)
extern "C" void AIEntityManager_t_AddEntityByName_004202A0(AIEntityManager_t* self, const char* name)
{
    AIEntityManager_t_AddEntity_00420080(self, name, 0);
}

// Limits a value to min..max; min wins when the two cross.
// @fn 0x004202B0 void(s0,s1,s2)
extern "C" void ClampFloat_004202B0(float* value, float min, float max)
{
    if (min > *value) {
        *value = min;
    } else if (max < *value) {
        *value = max;
    }
}

// ---------------------------------------------------------------- AIEntity_t: the game interface

// @fn 0x00420470 eax(ecx)
extern "C" void* AIEntity_t_GetEntity_00420470(AIEntity_t* self)
{
    return AskInterface<void*>(self, SLOT_GET_ENTITY);
}

// @fn 0x00420490 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingMeleeWeapon_00420490(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_IS_HOLDING_MELEE_WEAPON);
}

// @fn 0x004204B0 eax(ecx)
extern "C" GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self)
{
    return AskInterface<GraphNode_t*>(self, SLOT_GET_CURRENT_NODE);
}

// @fn 0x004204D0 eax(ecx)
extern "C" GraphNode_t* AIEntity_t_FindDarkNeighbourNode_004204D0(AIEntity_t* self)
{
    return AskInterface<GraphNode_t*>(self, SLOT_FIND_DARK_NEIGHBOUR_NODE);
}

// @fn 0x004204F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_IS_HOLDING_WEAPON);
}

// @fn 0x00420510 void(ecx,s0)
extern "C" void AIEntity_t_SetWeaponDrawn_00420510(AIEntity_t* self, int32_t drawn)
{
    TellInterface(self, SLOT_SET_WEAPON_DRAWN, drawn);
}

// True when the held weapon's light cone (its flashlight) is switched on.
// @fn 0x00420530 eax(ecx)
extern "C" int32_t AIEntity_t_IsHeldWeaponLightOn_00420530(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_IS_HELD_WEAPON_LIGHT_ON);
}

// @fn 0x00420550 void(ecx,s0)
extern "C" void AIEntity_t_SetDesiredWeaponKind_00420550(AIEntity_t* self, int32_t kind)
{
    TellInterface(self, SLOT_SET_DESIRED_WEAPON_KIND, kind);
}

// @fn 0x00420570 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_IS_HOLDING_GUN);
}

// @fn 0x00420590 void(ecx,s0)
extern "C" void AIEntity_t_SetPedFlag10_00420590(AIEntity_t* self, int32_t set)
{
    TellInterface(self, SLOT_SET_PED_FLAG_10, set);
}

// @fn 0x004205B0 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag10_004205B0(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_HAS_PED_FLAG_10);
}

// @fn 0x004205D0 void(ecx,s0)
extern "C" void AIEntity_t_SetPedFlag20_004205D0(AIEntity_t* self, int32_t set)
{
    TellInterface(self, SLOT_SET_PED_FLAG_20, set);
}

// @fn 0x004205F0 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag20_004205F0(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_HAS_PED_FLAG_20);
}

// @fn 0x00420610 void(ecx,s0)
extern "C" void AIEntity_t_SetPedFlag40_00420610(AIEntity_t* self, int32_t set)
{
    TellInterface(self, SLOT_SET_PED_FLAG_40, set);
}

// @fn 0x00420630 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag40_00420630(AIEntity_t* self)
{
    return AskInterface<int32_t>(self, SLOT_HAS_PED_FLAG_40);
}

// Tests flag 200 in the first word of the ped's perception.
// @fn 0x00420650 eax(ecx)
extern "C" int32_t AIEntity_t_HasPerceptionFlag200_00420650(AIEntity_t* self)
{
    CAutoPed* ped = AskInterface<CAutoPed*>(self, SLOT_GET_PED);
    if (ped == nullptr) {
        return 0;
    }
    return (AT(uint32_t, ped->perception, 0x0) & 0x200) != 0;
}

// True when the frame number stored at +1B8 is the current AI frame or the one before it.
// @fn 0x00431513 eax(ecx)
extern "C" int32_t AIEntity_t_IsFrame1B8Recent_00431513(AIEntity_t* self)
{
    return AT(uint32_t, self, 0x1B8) + 1 >= g_AiFrameCounter_0075F71C;
}

// @fn 0x004206D0 void(ecx)
extern "C" void AIEntity_t_UpdateHasProjectile_004206D0(AIEntity_t* self)
{
    aAI_EntityInterface* game = self->entityInterface;
    if (game != nullptr) {
        CallThis<void>(VFUNC(game, SLOT_UPDATE_HAS_PROJECTILE), game);
    }
}

// @fn 0x004206F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingTwoHandedGun_004206F0(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped == nullptr) {
        return 0;
    }
    return CPed_IsHoldingTwoHandedGun_004F8A00(ped);
}

// Cancels a task by its comms id: first as a reply in this entity's own sequence, otherwise as the
// other entity's perform request. Nothing happens when this entity has no perform module.
// @fn 0x00420710 void(ecx,s0,s1)
extern "C" void AIEntity_t_CancelTaskById_00420710(AIEntity_t* self, word_t commsId, int32_t otherId)
{
    AIPerform_t* perform = self->perform;
    if (perform == nullptr) {
        return;
    }
    if (perform->current != nullptr) {
        void* sequence = AT(void*, perform, 0xC);
        if (cAI_PerformSequence_t_CancelReplyByCommsId_004355B0(sequence, commsId) != 0) {
            return;
        }
    }
    AIEntity_t* other = g_AiEntities_006E5B74[otherId];
    if (other != nullptr) {
        AIEntity_t_CancelPerformRequest_00420720(other, commsId);
    }
}
