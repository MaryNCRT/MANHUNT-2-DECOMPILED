// cAI_Manager_t (singleton 006E5F78): the script commands that look an entity up by name, and the
// start and end of an execution.
//
// Nearly all of these check that the names are not empty and hand over to AIEntityManager_t. Most
// return -1 (SCRIPT_FAILED) for an empty name; the entity manager mostly returns the same when it
// does not know the entity (DisableEntityCollision and IsActive return 0).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"

enum {
    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,
    ENTITY_NOT_FOUND = 48,

    EVENT_EXECUTION_START = 0x3A,
    EVENT_ENVIRONMENTAL_EXECUTION_START = 0x54,
};

extern "C" {
extern uint32_t g_AiFrameCounter_0075F71C;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;

uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_IsGoalInSubpack_00496710(AIEntityManager_t* self, const char* leader, const char* subpack, const char* goal);
int32_t AIEntityManager_t_HasSubpack_007AC0E0(AIEntityManager_t* self, const char* leader, const char* subpack);
int32_t AIEntityManager_t_GetSubpackNameOf_007AC180(AIEntityManager_t* self, char* out, const char* name);
int32_t AIEntityManager_t_GetLeaderNameOf_0042A5C0(AIEntityManager_t* self, char* out, const char* name);
int32_t AIEntityManager_t_DisableEntityCollision_004A48F0(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_ClearEntityFlag20_007AC330(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_SetEntityFlag20_0042AF70(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_HasEntityFlag40_007AC3D0(AIEntityManager_t* self, const char* name);
void AIEntityManager_t_DisableSightFor_007AC450(AIEntityManager_t* self, const char* name, int32_t seconds);
void AIEntityManager_t_DisableHearingFor_00422CB0(AIEntityManager_t* self, const char* name, int32_t seconds, int32_t deafFlag);
void AIEntityManager_t_SetIdleScripted_0045A550(AIEntityManager_t* self, const char* name, int32_t scripted, int32_t withWeapon);
void AIEntityManager_t_SetActive_007AC640(AIEntityManager_t* self, const char* name, int32_t active);
int32_t AIEntityManager_t_IsActive_00403550(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_ForceActivate_0041F2B0(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_SetCrouchOverride_007AC770(AIEntityManager_t* self, const char* name, int32_t crouch);
int32_t AIEntityManager_t_SetWeaponDrawnOverride_007AC800(AIEntityManager_t* self, const char* name, int32_t drawn);
int32_t AIEntityManager_t_SetReactToEnemies_00417E20(AIEntityManager_t* self, const char* name, int32_t react);
int32_t AIEntityManager_t_ClearOrSetNavTacticsFlag2FC_007AC890(AIEntityManager_t* self, const char* name, int32_t clear);
int32_t AIEntityManager_t_SetPedByte26C_007AC980(AIEntityManager_t* self, const char* name, uint8_t value);
int32_t AIEntityManager_t_SetPedFlags308Bit1_004336B0(AIEntityManager_t* self, const char* name, int32_t set);
int32_t AIEntityManager_t_SetPedFlags308Bit20_004C3710(AIEntityManager_t* self, const char* name, int32_t set);
void AIEntityManager_t_ClearIdleSlot_007AC4B0(AIEntityManager_t* self, const char* name, int32_t kind);
int32_t AIEntityManager_t_IsIdle_0041EB90(AIEntityManager_t* self, const char* name);
void AIEntityManager_t_SetIdleDirection_004C2E90(AIEntityManager_t* self, const char* name, const Vec3* direction);
int32_t AIEntityManager_t_ForwardToIdleObjective_007AC5A0(AIEntityManager_t* self, const char* name);
int32_t AIEntityManager_t_SetAllowCombat_007ACAE0(AIEntityManager_t* self, const char* name, int32_t allow);
int32_t AIEntityManager_t_SetSubpackTimeRange_007ABD40(AIEntityManager_t* self, const char* leader, const char* subpack,
                                                       uint32_t minimum, uint32_t maximum);
int32_t AIEntityManager_t_PlayAnim_0041F0F0(AIEntityManager_t* self, const char* name, const char* anim, float time);
int32_t AIEntityManager_t_StopAnim_0045A5E0(AIEntityManager_t* self, const char* name, const char* anim);
int32_t AIEntityManager_t_PlaySpecificSpeech_007AC690(AIEntityManager_t* self, const char* name, int32_t index);
int32_t AIEntityManager_t_PlaySpecificSpeechWithAnim_0041F210(AIEntityManager_t* self, const char* name, int32_t index,
                                                              const char* anim, float time);
int32_t AIEntityManager_t_SetSpeechTypeEnabled_0045E600(AIEntityManager_t* self, const char* name, int32_t speechType,
                                                        int32_t enabled);
void AIEntityManager_t_OnExecutionStart_007AB300(AIEntityManager_t* self, CEntity* victim);

AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
int32_t AIEntity_t_StartUseAct_007ACED0(AIEntity_t* self, CEntity* entity, void* target);
int32_t CAutoPed_StartUse_0051CE90(CEntity* self, void* target);

uint8_t IsPlayerSpotted_00537490();
HudManager_t* HudManager_t_GetInstance_0041CD6C();
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
void StartExecutionTimer_00599ED0();
void Sub_00599F10();
}

// @abi 0x0041D890 al(ecx,s0)
// @abi 0x00496710 eax(ecx,s0,s1,s2)
// @abi 0x007AC0E0 eax(ecx,s0,s1)
// @abi 0x007AC180 eax(ecx,s0,s1)
// @abi 0x0042A5C0 eax(ecx,s0,s1)
// @abi 0x004A48F0 eax(ecx,s0)
// @abi 0x007AC330 eax(ecx,s0)
// @abi 0x0042AF70 eax(ecx,s0)
// @abi 0x007AC3D0 eax(ecx,s0)
// @abi 0x007AC450 void(ecx,s0,s1)
// @abi 0x00422CB0 void(ecx,s0,s1,s2)
// @abi 0x0045A550 void(ecx,s0,s1,s2)
// @abi 0x007AC640 void(ecx,s0,s1)
// @abi 0x00403550 eax(ecx,s0)
// @abi 0x0041F2B0 eax(ecx,s0)
// @abi 0x007AC770 eax(ecx,s0,s1)
// @abi 0x007AC800 eax(ecx,s0,s1)
// @abi 0x00417E20 eax(ecx,s0,s1)
// @abi 0x007AC890 eax(ecx,s0,s1)
// @abi 0x007AC980 eax(ecx,s0,s1:b)
// @abi 0x004336B0 eax(ecx,s0,s1)
// @abi 0x004C3710 eax(ecx,s0,s1)
// @abi 0x007AC4B0 void(ecx,s0,s1)
// @abi 0x0041EB90 eax(ecx,s0)
// @abi 0x004C2E90 void(ecx,s0,s1)
// @abi 0x007AC5A0 eax(ecx,s0)
// @abi 0x007ACAE0 eax(ecx,s0,s1)
// @abi 0x007ABD40 eax(ecx,s0,s1,s2,s3)
// @abi 0x0041F0F0 eax(ecx,s0,s1,s2)
// @abi 0x0045A5E0 eax(ecx,s0,s1)
// @abi 0x007AC690 eax(ecx,s0,s1)
// @abi 0x0041F210 eax(ecx,s0,s1,s2,s3)
// @abi 0x0045E600 eax(ecx,s0,s1,s2)
// @abi 0x007AB300 void(ecx,s0)
// @abi 0x0042C190 eax(ecx,s0)
// @abi 0x007ACED0 eax(ecx,s0,s1)
// @abi 0x0051CE90 eax(ecx,s0)
// @abi 0x00537490 al()
// @abi 0x0041CD6C eax()
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00599ED0 void()
// @abi 0x00599F10 void()

static inline bool IsEmpty(const char* text)
{
    return text[0] == '\0';
}

static inline AIEntityManager_t* Entities(cAI_Manager_t* self)
{
    return (AIEntityManager_t*)self->entityManager;
}

// The AI entity with that name, or null.
static AIEntity_t* FindEntity(AIEntityManager_t* entities, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(entities, name);
    if (index == ENTITY_NOT_FOUND) {
        return nullptr;
    }
    return entities->entries[index]->entity;
}

// Script 6E: whether the leader's subpack has the named goal.
// @fn 0x007B3120 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptIsGoalNameInSubpack_007B3120(cAI_Manager_t* self, const char* leader, const char* subpack, const char* goal)
{
    if (IsEmpty(leader) || IsEmpty(subpack) || IsEmpty(goal)) {
        return 0;
    }
    return AIEntityManager_t_IsGoalInSubpack_00496710(Entities(self), leader, subpack, goal);
}

// Script A8: whether the leader has the named subpack.
// @fn 0x00492360 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptDoesLeaderHaveSubpack_00492360(cAI_Manager_t* self, const char* leader, const char* subpack)
{
    if (IsEmpty(leader) || IsEmpty(subpack)) {
        return 0;
    }
    return AIEntityManager_t_HasSubpack_007AC0E0(Entities(self), leader, subpack);
}

// Script 315: copies the name of the subpack the entity belongs to into `out`.
// Returns 1 when a name was copied, 0 for an empty name or a dead entity, -1 when not found.
// @fn 0x007B31B0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptGetEntitySubpackName_007B31B0(cAI_Manager_t* self, char* out, const char* name)
{
    if (IsEmpty(name)) {
        return 0;
    }
    return AIEntityManager_t_GetSubpackNameOf_007AC180(Entities(self), out, name);
}

// Script 316: copies the name of the entity's leader into `out`. Returns as the function above.
// @fn 0x007B3200 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptGetEntityLeaderName_007B3200(cAI_Manager_t* self, char* out, const char* name)
{
    if (IsEmpty(name)) {
        return 0;
    }
    return AIEntityManager_t_GetLeaderNameOf_0042A5C0(Entities(self), out, name);
}

// Turns the entity's collision off.
// @fn 0x007B3250 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptDisableEntityCollision_007B3250(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_DisableEntityCollision_004A48F0(Entities(self), name);
}

// Clears ped flag 20 of the entity.
// @fn 0x0044F290 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptClearPedFlag20_0044F290(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_ClearEntityFlag20_007AC330(Entities(self), name);
}

// Sets ped flag 20 of the entity.
// @fn 0x007B32A0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptSetPedFlag20_007B32A0(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetEntityFlag20_0042AF70(Entities(self), name);
}

// Whether the entity has ped flag 40; 0 when it is dead.
// @fn 0x007B32F0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptHasPedFlag40_007B32F0(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_HasEntityFlag40_007AC3D0(Entities(self), name);
}

// Blinds the entity for some seconds: 0 is for good, a negative time gives its sight back.
// @fn 0x00459A40 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptDisableSight_00459A40(cAI_Manager_t* self, const char* name, int32_t seconds)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_DisableSightFor_007AC450(Entities(self), name, seconds);
    return SCRIPT_OK;
}

// Deafens the entity for some seconds: 0 is for good, a negative time gives its hearing back.
// The low byte of `deafFlag` is kept; AIEntity_t_IsDeaf can report it instead of plain deafness.
// @fn 0x007B3340 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptDisableHearing_007B3340(cAI_Manager_t* self, const char* name, int32_t seconds, int32_t deafFlag)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_DisableHearingFor_00422CB0(Entities(self), name, seconds, deafFlag);
    return SCRIPT_OK;
}

// Script 1B5: puts the entity's idling under script control, or gives it back.
// @fn 0x007B33A0 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetIdleScripted_007B33A0(cAI_Manager_t* self, const char* name, int32_t scripted, int32_t withWeapon)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_SetIdleScripted_0045A550(Entities(self), name, scripted, withWeapon);
    return SCRIPT_OK;
}

// Enables or disables the entity's AI.
// @fn 0x007B3400 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetActive_007B3400(cAI_Manager_t* self, const char* name, int32_t active)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_SetActive_007AC640(Entities(self), name, active);
    return SCRIPT_OK;
}

// Whether the entity's AI is enabled.
// @fn 0x007B3450 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptIsActive_007B3450(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsActive_00403550(Entities(self), name);
}

// Script 1BF: keeps the entity active whatever area the player is in.
// @fn 0x0044BC30 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptForceActivate_0044BC30(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_ForceActivate_0041F2B0(Entities(self), name);
}

// Script 19: makes the entity crouch.
// @fn 0x004A7D20 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetCrouchOverride_004A7D20(cAI_Manager_t* self, const char* name, int32_t crouch)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetCrouchOverride_007AC770(Entities(self), name, crouch);
}

// Script 28: makes the entity keep its weapon drawn.
// @fn 0x007B3490 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetWeaponDrawnOverride_007B3490(cAI_Manager_t* self, const char* name, int32_t drawn)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetWeaponDrawnOverride_007AC800(Entities(self), name, drawn);
}

// Sets whether the entity reacts to enemies.
// @fn 0x0042AF00 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetReactToEnemies_0042AF00(cAI_Manager_t* self, const char* name, int32_t react)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetReactToEnemies_00417E20(Entities(self), name, react);
}

// Clears (non-zero) or sets (zero) the flag at +2FC of the ped's navigation tactics.
// @fn 0x0045F250 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptClearOrSetNavTacticsFlag2FC_0045F250(cAI_Manager_t* self, const char* name, int32_t clear)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_ClearOrSetNavTacticsFlag2FC_007AC890(Entities(self), name, clear);
}

// Sets the byte at +26C of the entity's ped.
// @fn 0x007B34E0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetPedByte26C_007B34E0(cAI_Manager_t* self, const char* name, int32_t value)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetPedByte26C_007AC980(Entities(self), name, (uint8_t)value);
}

// Marks the entity as one that died by a kill (?). No check for an empty name here.
// @fn 0x0042ED60 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptSetDiedByKill_0042ED60(cAI_Manager_t* self, const char* name)
{
    AIEntity_t* entity = FindEntity(Entities(self), name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    entity->diedByKill = 1;
    return SCRIPT_OK;
}

// Sets the word at +DC of the AI entity (purpose unknown). No check for an empty name here.
// @fn 0x0042ED70 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetEntityWordDC_0042ED70(cAI_Manager_t* self, const char* name, int32_t value)
{
    AIEntity_t* entity = FindEntity(Entities(self), name);
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    AT(int32_t, entity, 0xDC) = value;
    return SCRIPT_OK;
}

// Sets or clears flag 1 of the ped flags at +308 (a ped with it cannot be tranquilised).
// @fn 0x0044B7C0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetPedFlags308Bit1_0044B7C0(cAI_Manager_t* self, const char* name, int32_t set)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetPedFlags308Bit1_004336B0(Entities(self), name, set);
}

// Sets or clears flag 20 of the ped flags at +308.
// @fn 0x007B3530 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetPedFlags308Bit20_007B3530(cAI_Manager_t* self, const char* name, int32_t set)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetPedFlags308Bit20_004C3710(Entities(self), name, set);
}

// Clears the entity's idle routine of the given kind.
// @fn 0x007B3690 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptClearIdleSlot_007B3690(cAI_Manager_t* self, const char* name, int32_t kind)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_ClearIdleSlot_007AC4B0(Entities(self), name, kind);
    return SCRIPT_OK;
}

// Script 19C: turns the entity to a direction, but only while it is idle. A zero direction fails.
// IsIdle returns -1 for an unknown or dead entity, which passes for idle here as in the original.
// @fn 0x0042F050 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetHunterIdleDirection_0042F050(cAI_Manager_t* self, const char* name,
                                                                       const Vec3* direction)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    if (direction->x == 0.0f && direction->y == 0.0f && direction->z == 0.0f) {
        return SCRIPT_FAILED;
    }
    if (AIEntityManager_t_IsIdle_0041EB90(Entities(self), name) == 0) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_SetIdleDirection_004C2E90(Entities(self), name, direction);
    return SCRIPT_OK;
}

// Sends the entity back to the idle objective of its subpack.
// @fn 0x0041B080 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptReturnToIdleObjective_0041B080(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_ForwardToIdleObjective_007AC5A0(Entities(self), name);
}

// Script 71: sets whether the entity may fight.
// @fn 0x0044AD00 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetAllowCombat_0044AD00(cAI_Manager_t* self, const char* name, int32_t allow)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetAllowCombat_007ACAE0(Entities(self), name, allow);
}

// Script 5: sets the range of idle animations a leader's subpack picks from. The minimum may not be above the maximum.
// @fn 0x007B3980 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptSetSubpackRange_007B3980(cAI_Manager_t* self, const char* leader, const char* subpack,
                                                                uint32_t minimum, uint32_t maximum)
{
    if (IsEmpty(leader) || IsEmpty(subpack) || maximum < minimum) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetSubpackTimeRange_007ABD40(Entities(self), leader, subpack, minimum, maximum);
}

// Script 1B3: plays an animation on the entity once.
// @fn 0x0042F2D0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptEntityPlayAnim_0042F2D0(cAI_Manager_t* self, const char* name, const char* anim)
{
    if (IsEmpty(name) || IsEmpty(anim)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_PlayAnim_0041F0F0(Entities(self), name, anim, -1.0f);
}

// Script 1B4: loops an animation on the entity for a time in ms; zero or less is (nearly) forever.
// Times under 100 ms fail.
// @fn 0x0042F330 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptEntityPlayAnimLooped_0042F330(cAI_Manager_t* self, const char* name, const char* anim,
                                                                     float time)
{
    if (IsEmpty(name) || IsEmpty(anim)) {
        return SCRIPT_FAILED;
    }
    if (time <= 0.0f) {
        time = 55000000.0f;
    }
    if (time < 100.0f) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_PlayAnim_0041F0F0(Entities(self), name, anim, time);
}

// Script 1E: stops an animation on the entity.
// @fn 0x0042DA80 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptEntityCancelAnim_0042DA80(cAI_Manager_t* self, const char* name, const char* anim)
{
    if (IsEmpty(name) || IsEmpty(anim)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_StopAnim_0045A5E0(Entities(self), name, anim);
}

// Script 67: makes the entity say one particular line.
// @fn 0x007B3AE0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptPlaySpecificSpeech_007B3AE0(cAI_Manager_t* self, const char* name, int32_t index)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_PlaySpecificSpeech_007AC690(Entities(self), name, index);
}

// Script 66: the same with an animation, played once.
// @fn 0x0042F4E0 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptPlaySpecificSpeechAnim_0042F4E0(cAI_Manager_t* self, const char* name, int32_t index, const char* anim)
{
    if (IsEmpty(name) || IsEmpty(anim)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_PlaySpecificSpeechWithAnim_0041F210(Entities(self), name, index, anim, -1.0f);
}

// Script 16: allows or forbids a type of speech for the entity.
// @fn 0x007B3B30 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetSpeechTypeEnabled_007B3B30(cAI_Manager_t* self, const char* name, int32_t speechType, int32_t enabled)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetSpeechTypeEnabled_0045E600(Entities(self), name, speechType, enabled);
}

// Makes an entity use something, through its AI when it has one. Returns 0 when it could not start.
// @fn 0x0042F580 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_MakeEntityUse_0042F580(cAI_Manager_t* self, CEntity* entity, void* target)
{
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
    if (aiEntity == nullptr) {
        return CAutoPed_StartUse_0051CE90(entity, target);
    }
    return AIEntity_t_StartUseAct_007ACED0(aiEntity, entity, target);
}

// Script 3CC: sets a percentage of the AI entity (byte at +AC, purpose unknown), kept within 0-100.
// @fn 0x004C6520 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptSetEntityPercent_004C6520(cAI_Manager_t* self, const char* name, int32_t percent)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(Entities(self), name);
    if (index == ENTITY_NOT_FOUND || index >= Entities(self)->entryCount) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = Entities(self)->entries[index]->entity;
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    AT(uint8_t, entity, 0xAC) = (uint8_t)percent;
    return SCRIPT_OK;
}

// Copies the identifiers of the dead entities to `ids` and returns how many there are. The entity
// manager keeps the list (+2F0) and rebuilds it at most once per AI frame (+3B4).
// @fn 0x0042F610 al(ecx,s0)
extern "C" uint8_t cAI_Manager_t_GetDeadEntityIds_0042F610(cAI_Manager_t* self, int32_t* ids)
{
    AIEntityManager_t* entities = Entities(self);
    int32_t* deadIds = &AT(int32_t, entities, 0x2F0);

    if (AT(uint32_t, entities, 0x3B4) != g_AiFrameCounter_0075F71C) {
        uint8_t found = 0;
        for (uint8_t i = 0; i < entities->entryCount && found != entities->deadCount; i++) {
            AIEntityEntry_t* entry = entities->entries[i];
            if (entry != nullptr && entry->entity != nullptr && entry->entity->isDead != 0) {
                deadIds[found] = entry->entity->id;
                found++;
            }
        }
        AT(uint32_t, entities, 0x3B4) = g_AiFrameCounter_0075F71C;
    }

    for (uint8_t i = 0; i < entities->deadCount; i++) {
        ids[i] = deadIds[i];
    }
    return entities->deadCount;
}

// Whether any hunter has spotted the player: the manager's own flag at +428, or the global check.
// @fn 0x00427FF6 eax(ecx)
extern "C" int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self)
{
    return AT(int32_t, self, 0x428) != 0 || IsPlayerSpotted_00537490() != 0;
}

// The player starts executing `victim`: hides the HUD, tells the AI and the victim's script, and
// starts timing the execution. Environmental executions send the victim a different script event.
// @fn 0x007B3B90 void(ecx,s0,s1:b)
extern "C" void cAI_Manager_t_BeginExecution_007B3B90(cAI_Manager_t* self, CEntity* victim, bool environmental)
{
    HudManager_t_GetInstance_0041CD6C()->visible = 0;
    AIEntityManager_t_OnExecutionStart_007AB300(Entities(self), victim);
    self->executionActive = 1;
    AT(int32_t, self, 0x438) = 0;  // execution ending
    TriggerEntityEvent_005DFCC0(victim, environmental ? EVENT_ENVIRONMENTAL_EXECUTION_START : EVENT_EXECUTION_START);
    StartExecutionTimer_00599ED0();
}

// The execution is over: shows the HUD again and marks the execution as ending.
// @fn 0x007B3C60 void(ecx)
extern "C" void cAI_Manager_t_EndExecution_007B3C60(cAI_Manager_t* self)
{
    HudManager_t_GetInstance_0041CD6C()->visible = 1;
    Sub_00599F10();
    self->resumeCombatTime = 0;
    AT(int32_t, self, 0x438) = 1;  // execution ending
}
