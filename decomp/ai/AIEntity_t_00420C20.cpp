// AIEntity_t: the parts of a character's AI that pass a request on to one of its modules.
//   pack        the group the entity leads: members, subpacks and area alarms
//   senses      sight and hearing
//   idleModule  the routines followed while nothing happens (area, patrol, home node)
// Every module can be missing; each function then gives a neutral answer.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AiAreaAlarm_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/AiSenses_t.h"
#include "mh2/classes/AiSubpackEntry_t.h"
#include "mh2/classes/AiVisionRecord_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    PACK_SUBPACKS = 16,
    NO_SUBPACK = 0x21,
    PACK_MEMBER_NOT_FOUND = 48,  // the pack's capacity
    AREA_ALARM_NOT_FOUND = 8,    // number of alarms in a pack
    LEVEL_NONE = 9,              // nothing seen or heard
    ROUTINE_NOT_FOUND = 9,

    // Routine kinds the scripts use
    SCRIPT_ROUTINE_3 = 3,
    SCRIPT_ROUTINE_4 = 4,
    SCRIPT_ROUTINE_5 = 5,

    ACT_STATE_PATROL = 0xC,
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" int32_t g_AiIgnoreSight_006E6D60;    // hides entities 2 and 3 from everyone's sight (?)
extern "C" int32_t g_AiIgnoreHearing_006E6D64;  // nobody hears anything while set
extern "C" int32_t g_UnloadedWorldResult_00704FF8;  // what a world query answers outside the loaded world

// ---- Called functions ----

// @abi 0x00440DB0 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x004134CC eax(ecx,s0)
extern "C" int32_t aAI_EntityIDArray_Contains_004134CC(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x0040FAA2 eax(s0)
extern "C" int32_t IsPlayerIdentifier_0040FAA2(int32_t id);

// @abi 0x00467E90 al(ecx,s0)
extern "C" uint8_t cAI_Pack_GetMemberIds_00467E90(cAI_Pack* self, int32_t* ids);
// @abi 0x00468290 void(ecx,s0,s1)
extern "C" void cAI_Pack_ClearAreaAlarmsFor_00468290(cAI_Pack* self, int32_t subpackId, int32_t enemyId);
// @abi 0x004682E0 al(ecx)
extern "C" uint8_t cAI_Pack_FindFreeAreaAlarm_004682E0(cAI_Pack* self);
// @abi 0x007CADB0 al(ecx,s0)
extern "C" uint8_t cAI_Pack_GetEntityAreaId_007CADB0(cAI_Pack* self, int32_t entityId);
// @abi 0x004695E0 al(ecx,s0)
extern "C" uint8_t cAI_Pack_FindAreaAlarmForEnemy_004695E0(cAI_Pack* self, int32_t enemyId);
// @abi 0x004A7EF0 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearAreaAlarm_004A7EF0(cAI_Pack* self, uint8_t index);

// @abi 0x007CB620 void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetMemberUnavailable_007CB620(cAI_Subpack* self, int32_t memberId, int32_t available);
// @abi 0x007CB190 void(ecx,s0)
extern "C" void cAI_Subpack_ForwardMemberToIdleObjective_007CB190(cAI_Subpack* self, int32_t memberId);
// @abi 0x007CB1F0 eax(ecx,s0)
extern "C" int32_t cAI_Subpack_FindGoalByName_007CB1F0(cAI_Subpack* self, const char* name);
// @abi 0x00468DA0 void(ecx)
extern "C" void cAI_Subpack_RefreshIdleMembers_00468DA0(cAI_Subpack* self);

// @abi 0x0046D210 void(ecx,s0)
extern "C" void AiSenses_t_SetVisionEnabled_0046D210(AiSenses_t* self, int32_t enabled);
// @abi 0x0046D220 void(ecx,s0)
extern "C" void AiSenses_t_SetHearingEnabled_0046D220(AiSenses_t* self, int32_t enabled);
// @abi 0x0046D290 eax(ecx,s0,s1,s2)
extern "C" int32_t AiSenses_t_CheckVisibility_0046D290(AiSenses_t* self, word_t target, float range, word_t option);
// @abi 0x0046E130 void(ecx)
extern "C" void AiVision_t_ClearAllRecords_0046E130(AiVision_t* self);
// @abi 0x0046AC40 void(ecx)
extern "C" void AiHearing_t_ClearHeardSound_0046AC40(AiHearing_t* self);
// @abi 0x0046AC60 void(ecx,s0,s1:b)
extern "C" void AiHearing_t_SetDeaf_0046AC60(AiHearing_t* self, int32_t seconds, uint8_t deafFlag);
// @abi 0x004A89C0 st0(ecx)
extern "C" float CVision_t_GetViewDistance_004A89C0(CVision_t* self);

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
extern "C" int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);

// @abi 0x0045FAA0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindRoutineByKind_0045FAA0(AiRoutines_t* self, int32_t kind);
// @abi 0x0045F0D0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindRoutineByType_0045F0D0(AiRoutines_t* self, int32_t type);
// @abi 0x004604D0 void(ecx,s0)
extern "C" void AiRoutines_t_RemoveRoutineByKind_004604D0(AiRoutines_t* self, int32_t kind);
// @abi 0x00446B60 eax(ecx)
extern "C" AiRoutine_t* AiRoutines_t_AllocRoutine_00446B60(AiRoutines_t* self);
// @abi 0x00460500 void(ecx,s0,s1)
extern "C" void AiRoutines_t_AddRoutine_00460500(AiRoutines_t* self, AiRoutine_t* routine, float radius);
// @abi 0x004607B0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void AiRoutines_t_SetAreaRoutine_004607B0(AiRoutines_t* self, int32_t kind, int32_t weight,
                                                     int32_t waitMin, int32_t waitMax, float radius);
// @abi 0x0045F7C0 eax(ecx)
extern "C" AITaskParams_t* AiRoutines_t_CreateReturnHomeCommand_0045F7C0(AiRoutines_t* self);
// @abi 0x004387B0 eax(ecx)
extern "C" AITaskParams_t* AiRoutines_t_CreateGotoCommand_004387B0(AiRoutines_t* self);
// @abi 0x00422913 void(ecx,s0)
extern "C" void AITaskParams_t_PushAction_00422913(AITaskParams_t* self, void* action);
// @abi 0x0045B20C eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindUnvisitedAreaNode_0045B20C(AiRoutines_t* self, void* node);
// @abi 0x007C6D00 eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindRemainingPatrolNode_007C6D00(AiRoutines_t* self, void* node);
// @abi 0x0045F650 void(ecx,s0)
extern "C" void AiRoutines_t_SwapPatrolNodeToCursor_0045F650(AiRoutines_t* self, int32_t index);
// @abi 0x007C6D70 void(ecx,s0)
extern "C" void AiRoutines_t_SkipPatrolNeighbours_007C6D70(AiRoutines_t* self, void* node);
// @abi 0x0045EFF0 eax(ecx)
extern "C" void* AiRoutines_t_GetAnchorNode_0045EFF0(AiRoutines_t* self);
// @abi 0x0045F000 eax(ecx)
extern "C" void* AiRoutines_t_GetHomeNode_0045F000(AiRoutines_t* self);

// @abi 0x0051D3D0 eax(ecx)
extern "C" CPedAct* CAutoPed_GetPatrolAct_0051D3D0(CAutoPed* self);
// @abi 0x00401000 eax()
extern "C" int32_t Random_00401000();

// ---- Helpers ----

static AiSenses_t* Senses(const AIEntity_t* self)
{
    return reinterpret_cast<AiSenses_t*>(self->senses);
}

static AiVision_t* Vision(const AIEntity_t* self)
{
    AiSenses_t* senses = Senses(self);
    return senses ? senses->vision : nullptr;
}

static AiHearing_t* Hearing(const AIEntity_t* self)
{
    AiSenses_t* senses = Senses(self);
    return senses ? senses->hearing : nullptr;
}

static AiRoutines_t* Routines(const AIEntity_t* self)
{
    return reinterpret_cast<AiRoutines_t*>(self->idleModule);
}

static AiSubpackEntry_t* Subpacks(cAI_Pack* pack)
{
    return reinterpret_cast<AiSubpackEntry_t*>(pack->subpacks);
}

static AiAreaAlarm_t* AreaAlarms(cAI_Pack* pack)
{
    return reinterpret_cast<AiAreaAlarm_t*>(pack->areaAlarms);
}

// Finds the subpack the member belongs to; false when it is in none. The subpack pointer itself is
// never tested for null, as in the original.
static bool FindSubpackOfMember(cAI_Pack* pack, int32_t memberId, cAI_Subpack** found)
{
    if (pack->subpackCount == 0)
        return false;
    if (aAI_EntityIDArray_FindSlot_00440DB0(pack, memberId) == PACK_MEMBER_NOT_FOUND)
        return false;

    const AiSubpackEntry_t* entries = Subpacks(pack);
    for (int i = 0; i < PACK_SUBPACKS; i++) {
        if (entries[i].id == NO_SUBPACK)
            continue;
        cAI_Subpack* subpack = entries[i].subpack;
        if (aAI_EntityIDArray_Contains_004134CC(subpack, memberId)) {
            *found = subpack;
            return true;
        }
    }
    return false;
}

static const AiSubpackEntry_t* FindSubpackEntry(cAI_Pack* pack, int32_t subpackId)
{
    if (pack->subpackCount == 0)
        return nullptr;
    const AiSubpackEntry_t* entries = Subpacks(pack);
    for (int i = 0; i < PACK_SUBPACKS; i++) {
        if (entries[i].id == subpackId)
            return &entries[i];
    }
    return nullptr;
}

static void RemoveRoutineIfPresent(AiRoutines_t* routines, int32_t kind)
{
    if (AiRoutines_t_FindRoutineByKind_0045FAA0(routines, kind) != ROUTINE_NOT_FOUND)
        AiRoutines_t_RemoveRoutineByKind_004604D0(routines, kind);
}

// A goto command that ends in the given routine; null while a scripted weapon idle or a
// look-at is running.
static AITaskParams_t* CreateGotoWithRoutine(AiRoutines_t* routines, int32_t* routine)
{
    const AIEntity_t* entity = static_cast<const AIEntity_t*>(routines->entity);
    if (entity->idleScriptedWeapon != 0 || entity->lookAtActive != 0)
        return nullptr;
    AITaskParams_t* command = AiRoutines_t_CreateGotoCommand_004387B0(routines);
    AITaskParams_t_PushAction_00422913(command, routine);
    return command;
}

// ---- Pack ----

// Copies the ids of the pack's members and returns how many there are.
// @fn 0x00420C20 al(ecx,s0)
extern "C" uint8_t AIEntity_t_GetPackMembers_00420C20(AIEntity_t* self, int32_t* ids)
{
    if (!self->pack)
        return 0;
    return cAI_Pack_GetMemberIds_00467E90(self->pack, ids);
}

// Tells the member's subpack whether the member can be used (1 on activate, 0 on deactivate).
// @fn 0x00420C40 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetMemberAvailable_00420C40(AIEntity_t* self, int32_t memberId, int32_t available)
{
    if (!self->pack)
        return;
    cAI_Subpack* subpack;
    if (FindSubpackOfMember(self->pack, memberId, &subpack))
        cAI_Subpack_SetMemberUnavailable_007CB620(subpack, memberId, available);
}

// Hands the member to the idle objective of its subpack.
// @fn 0x00420C50 void(ecx,s0)
extern "C" void AIEntity_t_ForwardMemberToIdleObjective_00420C50(AIEntity_t* self, int32_t memberId)
{
    if (!self->pack)
        return;
    cAI_Subpack* subpack;
    if (FindSubpackOfMember(self->pack, memberId, &subpack))
        cAI_Subpack_ForwardMemberToIdleObjective_007CB190(subpack, memberId);
}

// Looks for a goal by name in one subpack; 0 when the subpack does not exist.
// @fn 0x00420C60 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_HasGoalInSubpack_00420C60(AIEntity_t* self, int32_t subpackId, const char* goalName)
{
    if (!self->pack)
        return 0;
    const AiSubpackEntry_t* entry = FindSubpackEntry(self->pack, subpackId);
    if (!entry)
        return 0;
    return cAI_Subpack_FindGoalByName_007CB1F0(entry->subpack, goalName);
}

// @fn 0x00420C80 eax(ecx,s0)
extern "C" int32_t AIEntity_t_HasSubpack_00420C80(AIEntity_t* self, int32_t subpackId)
{
    if (!self->pack)
        return 0;
    return FindSubpackEntry(self->pack, subpackId) != nullptr;
}

// ---- Senses ----

// Switches sight and hearing together. Unlike the others it needs the senses to exist.
// @fn 0x00459170 void(ecx,s0)
extern "C" void AIEntity_t_SetSensesEnabled_00459170(AIEntity_t* self, int32_t enabled)
{
    AiSenses_t_SetVisionEnabled_0046D210(Senses(self), enabled);
    AiSenses_t_SetHearingEnabled_0046D220(Senses(self), enabled);
}

// How well the entity sees another one; 9 = not at all.
// @fn 0x00420CD0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId)
{
    const AiVision_t* vision = Vision(self);
    if (!vision || vision->targetCount == 0)
        return LEVEL_NONE;
    if (g_AiIgnoreSight_006E6D60 != 0 && IsPlayerIdentifier_0040FAA2(targetId))
        return LEVEL_NONE;

    const AiVisionRecord_t* records = reinterpret_cast<const AiVisionRecord_t*>(vision->records);
    for (int i = 0; i < vision->targetCount; i++) {
        if (records[i].entityId == targetId)
            return records[i].level;
    }
    return LEVEL_NONE;
}

// How clearly the entity hears something; 9 = nothing.
// @fn 0x00420CF0 eax(ecx)
extern "C" int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self)
{
    const AiHearing_t* hearing = Hearing(self);
    if (!hearing || g_AiIgnoreHearing_006E6D64 != 0)
        return LEVEL_NONE;
    return hearing->heardLevel;
}

// Where the last sound came from, null without hearing.
// @fn 0x00420D00 eax(ecx)
extern "C" float* AIEntity_t_GetHeardPosition_00420D00(AIEntity_t* self)
{
    AiHearing_t* hearing = Hearing(self);
    return hearing ? hearing->heardPos : nullptr;
}

// Forgets everything seen and heard.
// @fn 0x00420D10 void(ecx)
extern "C" void AIEntity_t_ResetSenses_00420D10(AIEntity_t* self)
{
    AiSenses_t* senses = Senses(self);
    if (!senses)
        return;
    if (senses->vision)
        AiVision_t_ClearAllRecords_0046E130(senses->vision);
    if (senses->hearing)
        AiHearing_t_ClearHeardSound_0046AC40(senses->hearing);
}

// @fn 0x00420D20 st0(ecx)
extern "C" float AIEntity_t_GetSightDistance_00420D20(AIEntity_t* self)
{
    const AiVision_t* vision = Vision(self);
    if (!vision || !vision->eyeData)
        return 0.0f;
    return CVision_t_GetViewDistance_004A89C0(static_cast<CVision_t*>(vision->eyeData));
}

// Blinds the entity for some seconds; 0 = until further notice, negative = it sees again.
// @fn 0x00420D30 void(ecx,s0)
extern "C" void AIEntity_t_DisableSightFor_00420D30(AIEntity_t* self, int32_t seconds)
{
    AiVision_t* vision = Vision(self);
    if (!vision)
        return;

    vision->blindExpiry = 0;
    if (seconds < 0) {
        vision->blind = 0;
        return;
    }
    vision->blind = 1;
    if (seconds != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        vision->blindExpiry = cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// Deafens the entity for some seconds; 0 = until further notice, negative = it hears again.
// The flag is what AIEntity_t_IsDeaf reports when asked for it.
// @fn 0x00420D40 void(ecx,s0,s1:b)
extern "C" void AIEntity_t_DisableHearingFor_00420D40(AIEntity_t* self, int32_t seconds, uint8_t deafFlag)
{
    if (AiHearing_t* hearing = Hearing(self))
        AiHearing_t_SetDeaf_0046AC60(hearing, seconds, deafFlag);
}

// Is the entity deaf (also when it has no hearing)? With checkFlag, a deafened entity answers
// with the flag it was deafened with.
// @fn 0x00420D50 eax(ecx,s0:b)
extern "C" int32_t AIEntity_t_IsDeaf_00420D50(AIEntity_t* self, bool checkFlag)
{
    const AiHearing_t* hearing = Hearing(self);
    if (!hearing)
        return 1;
    if (hearing->deaf == 0)
        return 0;
    return checkFlag ? AT(uint8_t, hearing, 0x28) : 1;
}

// Sight test up to 18 metres. While it runs, world queries outside the loaded world answer 1.
// @fn 0x00420D70 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_CanSeePosition_00420D70(AIEntity_t* self, word_t target, word_t option)
{
    if (self->isIncapacitated != 0 || self->isDead != 0 || !self->senses)
        return 0;

    const bool previous = g_UnloadedWorldResult_00704FF8 != 0;
    g_UnloadedWorldResult_00704FF8 = 1;
    const int32_t visible = AiSenses_t_CheckVisibility_0046D290(Senses(self), target, 18.0f, option);
    g_UnloadedWorldResult_00704FF8 = previous;
    return visible;
}

// @fn 0x00420DD0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntity_t_CanSeePositionAtRange_00420DD0(AIEntity_t* self, word_t target, float range,
                                                             word_t option)
{
    if (self->isIncapacitated != 0 || self->isDead != 0 || !self->senses)
        return 0;
    return AiSenses_t_CheckVisibility_0046D290(Senses(self), target, range, option);
}

// ---- Idle routines ----

// Removes the routine of this kind.
// @fn 0x00420E10 void(ecx,s0)
extern "C" void AIEntity_t_ClearIdleSlot_00420E10(AIEntity_t* self, int32_t kind)
{
    if (AiRoutines_t* routines = Routines(self))
        AiRoutines_t_RemoveRoutineByKind_004604D0(routines, kind);
}

// Replaces the routine of this kind with one that follows a path (type 0).
// @fn 0x00420E30 void(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void AIEntity_t_SetIdleAction_00420E30(AIEntity_t* self, int32_t kind, int32_t weight, int32_t waitMin,
                                                  int32_t waitMax, void* path, word_t param28, word_t param2C)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return;

    if (waitMin == waitMax)
        waitMax++;
    RemoveRoutineIfPresent(routines, kind);

    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(routines);
    routine->weight = weight;
    routine->path = path;
    AT(word_t, routine, 0x28) = param28;
    routine->type = 0;
    routine->waitMin = (uint16_t)waitMin;
    routine->waitMax = (uint16_t)waitMax;
    AT(word_t, routine, 0x2C) = param2C;
    AiRoutines_t_AddRoutine_00460500(routines, routine, -1.0f);
}

// Replaces the routine of this kind with one that wanders in an area.
// @fn 0x00420E50 void(ecx,s0,s1,s2,s3,s4)
extern "C" void AIEntity_t_SetIdlePatrol_00420E50(AIEntity_t* self, int32_t kind, int32_t weight, int32_t waitMin,
                                                  int32_t waitMax, float radius)
{
    if (AiRoutines_t* routines = Routines(self))
        AiRoutines_t_SetAreaRoutine_004607B0(routines, kind, weight, waitMin, waitMax, radius);
}

// Replaces the routine of this kind with a standard idle (type 1).
// @fn 0x00420E80 void(ecx,s0,s1,s2,s3)
extern "C" void AIEntity_t_SetIdleStandard_00420E80(AIEntity_t* self, int32_t kind, int32_t weight, int32_t waitMin,
                                                    int32_t waitMax)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return;

    if (waitMin == waitMax)
        waitMax++;
    RemoveRoutineIfPresent(routines, kind);

    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(routines);
    routine->weight = weight;
    routine->type = 1;
    routine->waitMin = (uint16_t)waitMin;
    routine->waitMax = (uint16_t)waitMax;
    AiRoutines_t_AddRoutine_00460500(routines, routine, -1.0f);
}

// Replaces one of the three scripted idle actions. The routine keeps type 7 (none).
// @fn 0x00420EA0 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetScriptedIdleAction_00420EA0(AIEntity_t* self, int32_t kind, int32_t weight)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return;

    RemoveRoutineIfPresent(routines, kind);
    if (kind != SCRIPT_ROUTINE_3 && kind != SCRIPT_ROUTINE_4 && kind != SCRIPT_ROUTINE_5)
        return;

    AiRoutine_t* routine = AiRoutines_t_AllocRoutine_00446B60(routines);
    if (kind == SCRIPT_ROUTINE_3) {
        routine->kind = 0x13;
        AT(int32_t, routine, 0xC) = 1;
        AT(int32_t, routine, 0x10) = 1;
    } else if (kind == SCRIPT_ROUTINE_4) {
        routine->kind = 0;
        AT(int32_t, routine, 0xC) = 1;
    } else {
        routine->kind = 1;
        AT(int32_t, routine, 0x10) = 1;
    }
    routine->weight = weight;
    AiRoutines_t_AddRoutine_00460500(routines, routine, -1.0f);
}

// One node of the path being followed, null past the end.
// @fn 0x00420EC0 eax(ecx,s0:b)
extern "C" void* AIEntity_t_GetIdleSlotEntry_00420EC0(AIEntity_t* self, uint8_t index)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines || index >= routines->pathNodeCount)
        return nullptr;
    return routines->pathNodes[index];
}

// Is the ped patrolling, with its patrol act's word 10 set to 1 (?)
// @fn 0x00420EE0 eax(ecx)
extern "C" int32_t AIEntity_t_IsPatrolActState1_00420EE0(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped || ped->actState != ACT_STATE_PATROL)
        return 0;
    return AT(int32_t, CAutoPed_GetPatrolAct_0051D3D0(ped), 0x10) == 1;
}

// The command that takes the entity back to its place: the return-home command, or, for an entity
// about to be deactivated, a goto with the home routine when there is none.
// @fn 0x00420F20 eax(ecx)
extern "C" AITaskParams_t* AIEntity_t_GetIdleParams_00420F20(AIEntity_t* self)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return nullptr;

    AITaskParams_t* command = AiRoutines_t_CreateReturnHomeCommand_0045F7C0(routines);
    if (command || self->pendingDeactivate == 0)
        return command;

    const AiRoutine_t* home = reinterpret_cast<const AiRoutine_t*>(routines->homeRoutine);
    if (!home->node)
        return nullptr;
    return CreateGotoWithRoutine(routines, routines->homeRoutine);
}

// @fn 0x00420F40 eax(ecx)
extern "C" AITaskParams_t* AIEntity_t_CreateLongWaitCommand_00420F40(AIEntity_t* self)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return nullptr;
    return CreateGotoWithRoutine(routines, routines->longWaitRoutine);
}

// Seconds to look around while searching: 4 to 11 in most states, 5 to 7 in the others.
// @fn 0x00420F80 al(ecx)
extern "C" uint8_t AIEntity_t_GetRandomDelayForState_00420F80(AIEntity_t* self)
{
    bool longDelay;
    switch (self->debugState) {
    case 0x0F: case 0x11: case 0x15: case 0x17: case 0x1D: case 0x1E:
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28:
    case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x36: case 0x39:
    case 0x3B: case 0x3D: case 0x43: case 0x44: case 0x45: case 0x46:
    case 0x47: case 0x4A: case 0x4B:
        longDelay = false;
        break;
    default:
        longDelay = (uint32_t)self->debugState < 0x4B;
        break;
    }

    const uint32_t shortest = longDelay ? 4 : 5;
    const uint32_t end = longDelay ? 12 : 8;
    return (uint8_t)((uint32_t)Random_00401000() % (end - shortest) + shortest);
}

// Is the node one of the area nodes the entity has not visited yet?
// @fn 0x00421050 eax(ecx,s0)
extern "C" int32_t AIEntity_t_IsUnvisitedAreaNode_00421050(AIEntity_t* self, void* node)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines || !node || routines->unvisitedCount == 0)
        return 0;
    return AiRoutines_t_FindUnvisitedAreaNode_0045B20C(routines, node) != -1;
}

// Marks a patrol node, and the ones connected to it, as done.
// @fn 0x00421070 void(ecx,s0)
extern "C" void AIEntity_t_MarkPatrolNodeVisited_00421070(AIEntity_t* self, void* node)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines || routines->patrolCount == 0 || routines->patrolCursor == routines->patrolCount)
        return;

    const int32_t index = AiRoutines_t_FindRemainingPatrolNode_007C6D00(routines, node);
    if (index != -1) {
        AiRoutines_t_SwapPatrolNodeToCursor_0045F650(routines, index);
        AiRoutines_t_SkipPatrolNeighbours_007C6D70(routines, node);
    }
}

// Sets the node the entity returns to, and the direction it faces there. Without a direction the
// first component becomes 999.99, which stands for "none".
// @fn 0x00421090 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetIdleHome_00421090(AIEntity_t* self, void* node, const float* direction)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return;

    routines->anchorNode = node;
    reinterpret_cast<AiRoutine_t*>(routines->returnHomeRoutine)->node = node;
    if (!direction) {
        routines->anchorPos[3] = 0.0f;
        routines->anchorPos[2] = 0.0f;
        routines->anchorPos[1] = 0.0f;
        routines->anchorPos[0] = 999.99f;
        return;
    }
    for (int i = 0; i < 4; i++)
        routines->anchorPos[i] = direction[i];
}

// @fn 0x004210B0 eax(ecx)
extern "C" void* AIEntity_t_GetIdleHomeNode_004210B0(AIEntity_t* self)
{
    AiRoutines_t* routines = Routines(self);
    return routines ? AiRoutines_t_GetAnchorNode_0045EFF0(routines) : nullptr;
}

// @fn 0x004210D0 eax(ecx)
extern "C" void* AIEntity_t_GetFallbackHomeNode_004210D0(AIEntity_t* self)
{
    AiRoutines_t* routines = Routines(self);
    return routines ? AiRoutines_t_GetHomeNode_0045F000(routines) : nullptr;
}

// Does the entity have a routine of this type? With no active routine it counts as type 1, the
// standard idle.
// @fn 0x004210F0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_HasRoutineOfType_004210F0(AIEntity_t* self, int32_t type)
{
    AiRoutines_t* routines = Routines(self);
    if (!routines)
        return 0;
    if (routines->activeRoutineCount == 0)
        return type == 1;
    return AiRoutines_t_FindRoutineByType_0045F0D0(routines, type) != ROUTINE_NOT_FOUND;
}

// @fn 0x00421130 void(ecx,s0)
extern "C" void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState)
{
    if (self->alertState != alertState)
        self->alertState = alertState;
}

// @fn 0x00421150 eax(ecx)
extern "C" int32_t AIEntity_t_IsInIdleState_00421150(AIEntity_t* self)
{
    return self->idleScripted != 0 || self->alertState == 0;
}

// @fn 0x00421180 eax(ecx)
extern "C" void* AIEntity_t_GetHomeOrFallbackNode_00421180(AIEntity_t* self)
{
    if (!self->idleModule)
        return nullptr;
    if (void* node = AiRoutines_t_GetAnchorNode_0045EFF0(Routines(self)))
        return node;
    return AiRoutines_t_GetHomeNode_0045F000(Routines(self));
}

// ---- Pack, continued ----

// @fn 0x004211B0 void(ecx)
extern "C" void AIEntity_t_RefreshIdleMembers_004211B0(AIEntity_t* self)
{
    cAI_Pack* pack = self->pack;
    if (!pack || pack->subpackCount == 0)
        return;
    const AiSubpackEntry_t* entries = Subpacks(pack);
    for (int i = 0; i < PACK_SUBPACKS; i++) {
        if (entries[i].id != NO_SUBPACK)
            cAI_Subpack_RefreshIdleMembers_00468DA0(entries[i].subpack);
    }
}

// The distance in force: override B, else override A, else the default (-1 = not set).
// @fn 0x004211C0 st0(ecx)
extern "C" float AIEntity_t_GetDistanceOverride_004211C0(AIEntity_t* self)
{
    if (self->distanceOverrideB != -1.0f)
        return self->distanceOverrideB;
    if (self->distanceOverrideA != -1.0f)
        return self->distanceOverrideA;
    return self->distanceDefault;
}

// Raises an alarm for the area the enemy is in, replacing the subpack's earlier ones about it.
// @fn 0x00421200 void(ecx,s0,s1)
extern "C" void AIEntity_t_RaiseAreaAlarm_00421200(AIEntity_t* self, int32_t subpackId, int32_t enemyId)
{
    cAI_Pack* pack = self->pack;
    if (!pack)
        return;

    cAI_Pack_ClearAreaAlarmsFor_00468290(pack, subpackId, enemyId);
    const uint8_t index = cAI_Pack_FindFreeAreaAlarm_004682E0(pack);
    if (index == AREA_ALARM_NOT_FOUND)
        return;

    AiAreaAlarm_t* alarm = &AreaAlarms(pack)[index];
    alarm->subpackId = subpackId;
    alarm->enemyId = enemyId;
    alarm->areaId = cAI_Pack_GetEntityAreaId_007CADB0(pack, enemyId);
}

// @fn 0x00421210 void(ecx,s0,s1)
extern "C" void AIEntity_t_ClearAreaAlarms_00421210(AIEntity_t* self, int32_t subpackId, int32_t enemyId)
{
    if (self->pack)
        cAI_Pack_ClearAreaAlarmsFor_00468290(self->pack, subpackId, enemyId);
}

// A subpack answers the alarm about an enemy: its own alarm is cleared, another subpack's is
// marked as answered, which 00421230 reports to that subpack.
// @fn 0x00421220 void(ecx,s0,s1)
extern "C" void AIEntity_t_AnswerAreaAlarm_00421220(AIEntity_t* self, int32_t subpackId, int32_t enemyId)
{
    cAI_Pack* pack = self->pack;
    if (!pack)
        return;

    const uint8_t index = cAI_Pack_FindAreaAlarmForEnemy_004695E0(pack, enemyId);
    if (index == AREA_ALARM_NOT_FOUND)
        return;

    AiAreaAlarm_t* alarm = &AreaAlarms(pack)[index];
    if (alarm->subpackId == subpackId)
        cAI_Pack_ClearAreaAlarm_004A7EF0(pack, index);
    else
        AT(int32_t, alarm, 0xC) = 1;
}
