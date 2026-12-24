// cAI_Pack and cAI_Subpack: a leader's pack of up to 48 members. Every member belongs to one of up
// to 16 subpacks, and every subpack works on up to 20 objectives, each made from a goal. The pack
// also keeps the area alarms with which its subpacks tell each other where an enemy was seen.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AiAreaAlarm_t.h"
#include "mh2/classes/AiGoal_t.h"
#include "mh2/classes/AiObjectiveSlot_t.h"
#include "mh2/classes/AiSubpackEntry_t.h"
#include "mh2/classes/AiSubpackMember_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_ObjectiveIdle.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_Subpack.h"

enum {
    PACK_CAPACITY = 0x30,  // also "not a member" from FindSlot

    MAX_SUBPACKS = 16,  // also "no such subpack"
    NO_SUBPACK = 0x21,  // subpack id of an empty entry

    MAX_AREA_ALARMS = 8,  // also "no such alarm"

    SUBPACK_CAPACITY = 16,  // also "not a member" from FindSlot

    MAX_OBJECTIVES = 20,  // also "no such objective"
    OBJECTIVE_HUNT_ENEMY = 0,
    OBJECTIVE_IDLE = 0x11,
    OBJECTIVE_NONE = 0x12,

    NO_PRIORITY = 9,

    MEMBER_ASSIGNED = 0,
    MEMBER_FREE = 1,

    DEFAULT_IDLE_RANGE_MIN = 0x1C,
    DEFAULT_IDLE_RANGE_MAX = 0x26,
    DEFAULT_FOLLOW_MODE = 2,
};

extern "C" AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern "C" uint8_t vt_aAI_EntityIDArray_0063D178[];
extern "C" uint8_t vt_cAI_Pack_0063DCD0[];

// ---- Called functions ----

// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x0041C500 eax()
extern "C" cAI_Subpack* CreateAISubpack_0041C500();
// @abi 0x0041C2C0 eax()
extern "C" AiGoal_t* CreateAIGoal_0041C2C0();

// @abi 0x00440DB0 al(ecx,s0)
extern "C" uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440E00 al(ecx)
extern "C" uint8_t aAI_EntityIDArray_FindFreeSlot_00440E00(aAI_EntityIDArray* self);
// @abi 0x007BC080 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_Allocate_007BC080(aAI_EntityIDArray* self, uint8_t capacity);
// @abi 0x00440D40 void(ecx)
extern "C" void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
// @abi 0x00440D60 void(ecx)
extern "C" void aAI_EntityIDArray_Reset_00440D60(aAI_EntityIDArray* self);
// @abi 0x00440D70 void(ecx,s0:b,s1)
extern "C" void aAI_EntityIDArray_SetId_00440D70(aAI_EntityIDArray* self, uint8_t slot, word_t entityId);
// @abi 0x00440D90 void(ecx,s0:b)
extern "C" void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t slot);
// @abi 0x00440F50 al(ecx)
extern "C" uint8_t aAI_EntityIDArray_GetCount_00440F50(aAI_EntityIDArray* self);

// @abi 0x004204B0 eax(ecx)
extern "C" GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);

// @abi 0x007CAC90 void(ecx)
extern "C" void cAI_Pack_ResetFields_007CAC90(cAI_Pack* self);
// @abi 0x007CACC0 void(ecx,s0:b)
extern "C" void cAI_Pack_DestroySubpackAt_007CACC0(cAI_Pack* self, uint8_t slot);
// @abi 0x00468100 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearSubpackSlot_00468100(cAI_Pack* self, uint8_t slot);
// @abi 0x004680A0 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearMemberSubpack_004680A0(cAI_Pack* self, uint8_t memberSlot);
// @abi 0x004680B0 void(ecx,s0:b,s1)
extern "C" void cAI_Pack_SetMemberSubpack_004680B0(cAI_Pack* self, uint8_t memberSlot, word_t subpackId);
// @abi 0x004680C0 eax(ecx,s0:b)
extern "C" word_t cAI_Pack_GetMemberSubpack_004680C0(cAI_Pack* self, uint8_t memberSlot);

// @abi 0x007CBE30 void(ecx,s0,s1)
extern "C" void cAI_Subpack_Init_007CBE30(cAI_Subpack* self, void* owner, cAI_Pack* pack);
// @abi 0x00469730 void(ecx,s0)
extern "C" void cAI_Subpack_AddMember_00469730(cAI_Subpack* self, int32_t entityId);
// @abi 0x004697B0 void(ecx,s0)
extern "C" void cAI_Subpack_RemoveMember_004697B0(cAI_Subpack* self, int32_t entityId);
// @abi 0x00469830 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_Subpack_ForwardMessage_00469830(cAI_Subpack* self, int32_t taskId, int32_t memberId, int32_t a2,
                                                    int32_t completed);
// @abi 0x00468F90 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberState_00468F90(cAI_Subpack* self, uint8_t memberSlot, word_t state);
// @abi 0x00468FC0 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberObjectiveType_00468FC0(cAI_Subpack* self, uint8_t memberSlot, word_t type);
// @abi 0x00468FE0 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_SetMemberObjectiveSlot_00468FE0(cAI_Subpack* self, uint8_t memberSlot, word_t objectiveSlot);
// @abi 0x00469000 void(ecx,s0:b)
extern "C" void cAI_Subpack_ClearMemberObjectiveSlot_00469000(cAI_Subpack* self, uint8_t memberSlot);
// @abi 0x00469020 eax(ecx,s0:b)
extern "C" word_t cAI_Subpack_GetMemberObjectiveSlot_00469020(cAI_Subpack* self, uint8_t memberSlot);

// @abi 0x00440EB0 void(ecx,s0)
extern "C" void aAI_Objective_AddEntity_00440EB0(aAI_Objective* self, int32_t entityId);
// @abi 0x004413A0 void(ecx,s0)
extern "C" void aAI_Objective_RemoveEntity_004413A0(aAI_Objective* self, int32_t entityId);
// @abi 0x00462ED0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_SetForceNoBoundary_00462ED0(cAI_ObjectiveHuntEnemy* self, word_t ignoreBoundary);
// @abi 0x00466910 void(ecx,s0)
extern "C" void cAI_ObjectiveIdle_SetFlag224_00466910(cAI_ObjectiveIdle* self, int32_t flag);
// @abi 0x007CA970 void(ecx,s0)
extern "C" void cAI_ObjectiveIdle_ForwardMemberToCoordinator_007CA970(cAI_ObjectiveIdle* self, int32_t memberId);
// @abi 0x00458580 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateIdle_SetSlotFlag_00458580(cAI_CoordinateIdle* self, uint8_t slot, word_t flag);
// @abi 0x00440030 void(ecx,s0:b)
extern "C" void aAI_Coordinator_SetSlotSignal_00440030(aAI_Coordinator* self, uint8_t slot);

// @abi 0x0045EBE0 void(ecx)
extern "C" void cAI_Goal_t_Init_0045EBE0(AiGoal_t* self);
// A folded getter: the word at +4, here the goal's id.
// @abi 0x0056A9C0 eax(ecx)
extern "C" int32_t aGEN_Array_IsAllocated_0056A9C0(AiGoal_t* self);

// ---- Typed views of the arrays inside the classes ----

static AiSubpackEntry_t* GetSubpackEntries(cAI_Pack* pack)
{
    return reinterpret_cast<AiSubpackEntry_t*>(pack->subpacks);
}

static AiAreaAlarm_t* GetAreaAlarms(cAI_Pack* pack)
{
    return reinterpret_cast<AiAreaAlarm_t*>(pack->areaAlarms);
}

static AiObjectiveSlot_t* GetObjectives(cAI_Subpack* subpack)
{
    return reinterpret_cast<AiObjectiveSlot_t*>(subpack->objectives);
}

static AiSubpackMember_t* GetMembers(cAI_Subpack* subpack)
{
    return reinterpret_cast<AiSubpackMember_t*>(subpack->members);
}

// ---------------------------------------------------------------- cAI_Pack: subpacks

// The entry that holds the subpack, or MAX_SUBPACKS when the pack does not have it.
// @fn 0x007CAD50 al(ecx,s0)
extern "C" uint8_t cAI_Pack_FindSubpackSlot_007CAD50(cAI_Pack* self, int32_t subpackId)
{
    uint8_t count = self->subpackCount;
    if (count == 0) {
        return MAX_SUBPACKS;
    }
    const AiSubpackEntry_t* entries = GetSubpackEntries(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        int32_t id = entries[slot].id;
        if (id == NO_SUBPACK) {
            continue;
        }
        if (id == subpackId) {
            return slot;
        }
        seen++;
        if (seen == count) {
            break;
        }
    }
    return MAX_SUBPACKS;
}

// The subpack with this id, or null.
// @fn 0x0041DFB0 eax(ecx,s0)
extern "C" cAI_Subpack* cAI_Pack_GetSubpackById_0041DFB0(cAI_Pack* self, int32_t subpackId)
{
    uint8_t count = self->subpackCount;
    if (count == 0) {
        return nullptr;
    }
    const AiSubpackEntry_t* entries = GetSubpackEntries(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        int32_t id = entries[slot].id;
        if (id == NO_SUBPACK) {
            continue;
        }
        if (id == subpackId) {
            return entries[slot].subpack;
        }
        seen++;
        if (seen == count) {
            break;
        }
    }
    return nullptr;
}

// Makes a subpack for this pack. The caller stores it in an entry.
// @fn 0x0045A2B0 eax(ecx)
extern "C" cAI_Subpack* cAI_Pack_CreateSubpack_0045A2B0(cAI_Pack* self)
{
    cAI_Subpack* subpack = CreateAISubpack_0041C500();
    cAI_Subpack_Init_007CBE30(subpack, self->owner, self);
    return subpack;
}

// ---------------------------------------------------------------- cAI_Pack: area alarms

// @fn 0x004A7EF0 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearAreaAlarm_004A7EF0(cAI_Pack* self, uint8_t slot)
{
    AiAreaAlarm_t* alarm = &GetAreaAlarms(self)[slot];
    alarm->enemyId = 0;
    alarm->subpackId = NO_SUBPACK;
    alarm->areaId = 0;
    AT(int32_t, alarm, 0xC) = 0;  // set when another subpack has answered the alarm
}

// Clears every alarm the subpack raised about the enemy.
// @fn 0x00468290 void(ecx,s0,s1)
extern "C" void cAI_Pack_ClearAreaAlarmsFor_00468290(cAI_Pack* self, int32_t subpackId, int32_t enemyId)
{
    const AiAreaAlarm_t* alarms = GetAreaAlarms(self);
    for (uint8_t slot = 0; slot < MAX_AREA_ALARMS; slot++) {
        if (alarms[slot].subpackId == subpackId && alarms[slot].enemyId == enemyId) {
            cAI_Pack_ClearAreaAlarm_004A7EF0(self, slot);
        }
    }
}

// The first unused alarm, or MAX_AREA_ALARMS when all are taken.
// @fn 0x004682E0 al(ecx)
extern "C" uint8_t cAI_Pack_FindFreeAreaAlarm_004682E0(cAI_Pack* self)
{
    const AiAreaAlarm_t* alarms = GetAreaAlarms(self);
    for (uint8_t slot = 0; slot < MAX_AREA_ALARMS; slot++) {
        if (alarms[slot].subpackId == NO_SUBPACK) {
            return slot;
        }
    }
    return MAX_AREA_ALARMS;
}

// The area of the node the entity stands at. The original does not check that there is a node.
// @fn 0x007CADB0 al(ecx,s0)
extern "C" uint8_t cAI_Pack_GetEntityAreaId_007CADB0(cAI_Pack* /*self*/, int32_t entityId)
{
    return AIEntity_t_GetCurrentNode_004204B0(g_AiEntities_006E5B74[entityId])->AreaIndex;
}

// ---------------------------------------------------------------- cAI_Pack: members

// Passes a finished task on to the subpack the member belongs to.
// @fn 0x007CADE0 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_Pack_ForwardMessage_007CADE0(cAI_Pack* self, int32_t taskId, int32_t memberId, int32_t a2,
                                                 int32_t completed)
{
    if (self->subpackCount == 0) {
        return;
    }
    uint8_t memberSlot = aAI_EntityIDArray_FindSlot_00440DB0(self, memberId);
    if (memberSlot == PACK_CAPACITY) {
        return;
    }
    int32_t subpackId = (int32_t)cAI_Pack_GetMemberSubpack_004680C0(self, memberSlot);

    const AiSubpackEntry_t* entries = GetSubpackEntries(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        int32_t id = entries[slot].id;
        if (id == NO_SUBPACK) {
            continue;
        }
        if (id == subpackId) {
            cAI_Subpack* subpack = entries[slot].subpack;
            if (subpack) {
                cAI_Subpack_ForwardMessage_00469830(subpack, taskId, memberId, a2, completed);
            }
            return;
        }
        seen++;
        if (seen == self->subpackCount) {
            return;
        }
    }
}

// Adds the member in this slot to the subpack already noted for the slot.
// @fn 0x004A1680 void(ecx,s0:b)
extern "C" void cAI_Pack_AddMemberToItsSubpack_004A1680(cAI_Pack* self, uint8_t memberSlot)
{
    int32_t entityId = self->ids[memberSlot];
    int32_t subpackId = (int32_t)cAI_Pack_GetMemberSubpack_004680C0(self, memberSlot);
    cAI_Subpack_AddMember_00469730(cAI_Pack_GetSubpackById_0041DFB0(self, subpackId), entityId);
}

// @fn 0x007CAED0 void(ecx,s0:b)
extern "C" void cAI_Pack_RemoveMemberFromSubpack_007CAED0(cAI_Pack* self, uint8_t memberSlot)
{
    int32_t entityId = self->ids[memberSlot];
    int32_t subpackId = (int32_t)cAI_Pack_GetMemberSubpack_004680C0(self, memberSlot);
    cAI_Subpack_RemoveMember_004697B0(cAI_Pack_GetSubpackById_0041DFB0(self, subpackId), entityId);
    cAI_Pack_ClearMemberSubpack_004680A0(self, memberSlot);
}

// Empties all subpack entries without destroying the subpacks.
// @fn 0x007CAF50 void(ecx)
extern "C" void cAI_Pack_ClearAllSubpackSlots_007CAF50(cAI_Pack* self)
{
    for (uint8_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        cAI_Pack_ClearSubpackSlot_00468100(self, slot);
    }
    self->subpackCount = 0;
}

// @fn 0x00463CB0 void(ecx)
extern "C" void cAI_Pack_DestroyAllSubpacks_00463CB0(cAI_Pack* self)
{
    const AiSubpackEntry_t* entries = GetSubpackEntries(self);
    for (uint8_t slot = 0; slot < MAX_SUBPACKS; slot++) {
        if (entries[slot].id != NO_SUBPACK) {
            cAI_Pack_DestroySubpackAt_007CACC0(self, slot);
        }
    }
}

// @fn 0x00468730 void(ecx)
extern "C" void cAI_Pack_ClearAllAreaAlarms_00468730(cAI_Pack* self)
{
    for (uint8_t slot = 0; slot < MAX_AREA_ALARMS; slot++) {
        cAI_Pack_ClearAreaAlarm_004A7EF0(self, slot);
    }
}

// An alarm of any subpack about this enemy in the area the enemy is in now, or MAX_AREA_ALARMS.
// @fn 0x004695E0 al(ecx,s0)
extern "C" uint8_t cAI_Pack_FindAreaAlarmForEnemy_004695E0(cAI_Pack* self, int32_t enemyId)
{
    uint8_t areaId = cAI_Pack_GetEntityAreaId_007CADB0(self, enemyId);
    const AiAreaAlarm_t* alarms = GetAreaAlarms(self);
    for (uint8_t slot = 0; slot < MAX_AREA_ALARMS; slot++) {
        if (alarms[slot].enemyId == enemyId && alarms[slot].areaId == areaId) {
            return slot;
        }
    }
    return MAX_AREA_ALARMS;
}

// The subpack's own alarm about this enemy in the area the enemy is in now, or MAX_AREA_ALARMS.
// @fn 0x007CAF80 al(ecx,s0,s1)
extern "C" uint8_t cAI_Pack_FindAreaAlarm_007CAF80(cAI_Pack* self, int32_t subpackId, int32_t enemyId)
{
    uint8_t areaId = cAI_Pack_GetEntityAreaId_007CADB0(self, enemyId);
    const AiAreaAlarm_t* alarms = GetAreaAlarms(self);
    for (uint8_t slot = 0; slot < MAX_AREA_ALARMS; slot++) {
        const AiAreaAlarm_t& alarm = alarms[slot];
        if (alarm.subpackId == subpackId && alarm.enemyId == enemyId && alarm.areaId == areaId) {
            return slot;
        }
    }
    return MAX_AREA_ALARMS;
}

// ---------------------------------------------------------------- cAI_Pack: lifetime

// @fn 0x007CAFE0 void(ecx,s0)
extern "C" void cAI_Pack_Init_007CAFE0(cAI_Pack* self, void* owner)
{
    cAI_Pack_ResetFields_007CAC90(self);
    aAI_EntityIDArray_Allocate_007BC080(self, PACK_CAPACITY);
    self->owner = owner;
    self->active = 1;
    cAI_Pack_ClearAllSubpackSlots_007CAF50(self);
    cAI_Pack_ClearAllAreaAlarms_00468730(self);
}

// Puts the entity in a free slot of the pack and in the given subpack. A full pack is not checked.
// @fn 0x007CB040 void(ecx,s0,s1)
extern "C" void cAI_Pack_AddMember_007CB040(cAI_Pack* self, int32_t entityId, int32_t subpackId)
{
    uint8_t slot = aAI_EntityIDArray_FindFreeSlot_00440E00(self);
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
    cAI_Pack_ClearMemberSubpack_004680A0(self, slot);
    aAI_EntityIDArray_SetId_00440D70(self, slot, entityId);
    cAI_Pack_SetMemberSubpack_004680B0(self, slot, subpackId);
    cAI_Pack_AddMemberToItsSubpack_004A1680(self, slot);
    self->count++;
}

// Turns following the leader on or off. Off puts the mode back to its default.
// @fn 0x0046884C void(ecx,s0,s1)
extern "C" void cAI_ObjectiveHuntEnemy_SetFollowLeaderMode_0046884C(cAI_ObjectiveHuntEnemy* self, int32_t followLeader,
                                                                    int32_t followMode)
{
    self->followLeader = followLeader;
    self->followMode = followLeader ? followMode : DEFAULT_FOLLOW_MODE;
}

// Takes the entity out of its subpack and out of the pack. It must be a member: not checked.
// @fn 0x00489E30 void(ecx,s0)
extern "C" void cAI_Pack_RemoveMember_00489E30(cAI_Pack* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    cAI_Pack_RemoveMemberFromSubpack_007CAED0(self, slot);
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
    cAI_Pack_ClearMemberSubpack_004680A0(self, slot);
    self->count--;
}

// @fn 0x00468980 void(ecx)
extern "C" void cAI_Pack_Shutdown_00468980(cAI_Pack* self)
{
    if (self->count != 0) {
        for (int i = 0; i < PACK_CAPACITY; i++) {
            int32_t entityId = self->ids[i];
            if (entityId != 0) {
                cAI_Pack_RemoveMember_00489E30(self, entityId);
            }
        }
    }
    cAI_Pack_DestroyAllSubpacks_00463CB0(self);
    self->active = 0;
    aAI_EntityIDArray_FreeArray_00440D40(self);
}

// @fn 0x007CB0E0 void(ecx)
extern "C" void cAI_Pack_Dtor_007CB0E0(cAI_Pack* self)
{
    self->vtable = (void**)vt_cAI_Pack_0063DCD0;
    if (self->active != 0) {
        cAI_Pack_Shutdown_00468980(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x004689F0 eax(ecx,s0:b)
extern "C" cAI_Pack* cAI_Pack_ScalarDeletingDtor_004689F0(cAI_Pack* self, uint8_t flags)
{
    cAI_Pack_Dtor_007CB0E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------- cAI_Subpack: settings

// Range of idle animations for the members; 0 and 0 asks for the default range.
// @fn 0x007CB14C void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetIdleAnimRange_007CB14C(cAI_Subpack* self, int32_t first, int32_t last)
{
    if (first == 0 && last == 0) {
        self->idleRangeMin = DEFAULT_IDLE_RANGE_MIN;
        self->idleRangeMax = DEFAULT_IDLE_RANGE_MAX;
        return;
    }
    self->idleRangeMin = first;
    self->idleRangeMax = last;
}

// Lets the members ignore boundaries, and tells the hunt and idle objectives when that changes.
// @fn 0x00468AF0 void(ecx,s0)
extern "C" void cAI_Subpack_SetFlag578_00468AF0(cAI_Subpack* self, int32_t ignoreBoundary)
{
    if (self->ignoreBoundary == ignoreBoundary) {
        return;
    }
    self->ignoreBoundary = ignoreBoundary;
    if (self->objectiveCount == 0) {
        return;
    }
    const AiObjectiveSlot_t* objectives = GetObjectives(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES && seen != self->objectiveCount; slot++) {
        const AiObjectiveSlot_t& entry = objectives[slot];
        if (entry.type == OBJECTIVE_NONE) {
            continue;
        }
        seen++;
        if (entry.type == OBJECTIVE_HUNT_ENEMY) {
            cAI_ObjectiveHuntEnemy_SetForceNoBoundary_00462ED0((cAI_ObjectiveHuntEnemy*)entry.objective, ignoreBoundary);
        } else if (entry.type == OBJECTIVE_IDLE) {
            cAI_ObjectiveIdle_SetFlag224_00466910((cAI_ObjectiveIdle*)entry.objective, ignoreBoundary);
        }
    }
}

// Stores the boundary distance and gives it to every hunt objective.
// @fn 0x00468B80 void(ecx,s0)
extern "C" void cAI_Subpack_SetBoundaryDistance_00468B80(cAI_Subpack* self, float distance)
{
    self->boundaryDistance = distance;
    if (self->objectiveCount == 0) {
        return;
    }
    const AiObjectiveSlot_t* objectives = GetObjectives(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES && seen != self->objectiveCount; slot++) {
        const AiObjectiveSlot_t& entry = objectives[slot];
        if (entry.type == OBJECTIVE_NONE) {
            continue;
        }
        seen++;
        if (entry.type == OBJECTIVE_HUNT_ENEMY) {
            ((cAI_ObjectiveHuntEnemy*)entry.objective)->boundaryDistance = distance;
        }
    }
}

// Tells the hunt objectives of one subpack how far its boundary reaches.
// @fn 0x00468460 void(ecx,s0,s1)
extern "C" void cAI_Pack_SetSubpackBoundaryDistance_00468460(cAI_Pack* self, int32_t subpackId, float distance)
{
    cAI_Subpack_SetBoundaryDistance_00468B80(cAI_Pack_GetSubpackById_0041DFB0(self, subpackId), distance);
}

// Sets how the members follow the leader in every hunt objective.
// @fn 0x0042B6A0 void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetHuntFollowMode_0042B6A0(cAI_Subpack* self, int32_t followLeader, int32_t followMode)
{
    if (self->objectiveCount == 0) {
        return;
    }
    const AiObjectiveSlot_t* objectives = GetObjectives(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES && seen != self->objectiveCount; slot++) {
        const AiObjectiveSlot_t& entry = objectives[slot];
        if (entry.type == OBJECTIVE_NONE) {
            continue;
        }
        seen++;
        if (entry.type == OBJECTIVE_HUNT_ENEMY) {
            cAI_ObjectiveHuntEnemy_SetFollowLeaderMode_0046884C((cAI_ObjectiveHuntEnemy*)entry.objective, followLeader,
                                                                followMode);
        }
    }
}

// ---------------------------------------------------------------- cAI_Subpack: idle objective

// Makes the idle objective, if there is one, restart this member.
// @fn 0x007CB190 void(ecx,s0)
extern "C" void cAI_Subpack_ForwardMemberToIdleObjective_007CB190(cAI_Subpack* self, int32_t memberId)
{
    if (self->count == 0 || self->idleSlot == MAX_OBJECTIVES) {
        return;
    }
    if (aAI_EntityIDArray_FindSlot_00440DB0(self, memberId) == SUBPACK_CAPACITY) {
        return;
    }
    cAI_ObjectiveIdle* idle = (cAI_ObjectiveIdle*)GetObjectives(self)[self->idleSlot].objective;
    cAI_ObjectiveIdle_ForwardMemberToCoordinator_007CA970(idle, memberId);
}

// Marks the slot of this objective as finished.
// @fn 0x007CB2E0 void(ecx,s0)
extern "C" void cAI_Subpack_MarkObjectiveFinished_007CB2E0(cAI_Subpack* self, void* objective)
{
    AiObjectiveSlot_t* objectives = GetObjectives(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES && seen != self->objectiveCount; slot++) {
        AiObjectiveSlot_t& entry = objectives[slot];
        if (entry.type == OBJECTIVE_NONE) {
            continue;
        }
        seen++;
        if (entry.objective == objective) {
            entry.finished = 1;
        }
    }
}

// Signals the slot of every idling entity that is about to be deactivated. The original has this
// as a separate function (00458B10).
static void SignalDeactivatingEntities(cAI_CoordinateIdle* coordinator)
{
    if (coordinator->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < SUBPACK_CAPACITY && seen != coordinator->count; slot++) {
        int32_t entityId = coordinator->ids[slot];
        if (entityId == 0) {
            continue;
        }
        const AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        seen++;
        if (entity && entity->pendingDeactivate != 0) {
            cAI_CoordinateIdle_SetSlotFlag_00458580(coordinator, slot, 0);
            aAI_Coordinator_SetSlotSignal_00440030(coordinator, slot);
        }
    }
}

// @fn 0x00468DA0 void(ecx)
extern "C" void cAI_Subpack_RefreshIdleMembers_00468DA0(cAI_Subpack* self)
{
    if (self->count == 0 || self->idleSlot == MAX_OBJECTIVES) {
        return;
    }
    const cAI_ObjectiveIdle* idle = (const cAI_ObjectiveIdle*)GetObjectives(self)[self->idleSlot].objective;
    cAI_CoordinateIdle* coordinator = (cAI_CoordinateIdle*)idle->coordinator;
    if (coordinator) {
        SignalDeactivatingEntities(coordinator);
    }
}

// Default values for a subpack that is not active yet; an active one is left alone.
// @fn 0x00468DD0 void(ecx)
extern "C" void cAI_Subpack_ResetFields_00468DD0(cAI_Subpack* self)
{
    if (self->active != 0) {
        return;
    }
    aAI_EntityIDArray_Reset_00440D60(self);
    self->entityFloat224 = -1.0f;
    self->owner = nullptr;
    self->boundaryDistance = -1.0f;
    self->pack = nullptr;
    self->combatType = 0x21;
    self->stance = 0;
    self->objectiveCount = 0;
    self->idleSlot = MAX_OBJECTIVES;
    self->sortedCount = 0;
    self->distributedCount = 0;
    // The three distances of cAI_Subpack_SetDistance.
    AT(int32_t, self, 0x564) = 10;
    AT(int32_t, self, 0x568) = 0;
    AT(int32_t, self, 0x56C) = 0;
    self->idleRangeMin = DEFAULT_IDLE_RANGE_MIN;
    self->idleRangeMax = DEFAULT_IDLE_RANGE_MAX;
    self->ignoreBoundary = 0;
}

// ---------------------------------------------------------------- cAI_Subpack: sharing out members

// Hands out members in turn to the objectives of this priority and urgency, one each per round,
// until they have their maximum. Returns 0 once every member is handed out, 1 when some are left.
// @fn 0x00468E50 eax(ecx,s0,s1)
extern "C" int32_t cAI_Subpack_RaiseWantedForPriority_00468E50(cAI_Subpack* self, int32_t priority, int32_t urgency)
{
    if (priority == NO_PRIORITY || urgency == NO_PRIORITY) {
        return 1;
    }
    bool raisedAny;
    do {
        raisedAny = false;
        for (uint8_t i = 0; i < self->sortedCount; i++) {
            AiObjectiveSlot_t* objective = self->sortedObjectives[i];
            if (objective->priority != priority || objective->urgency != urgency ||
                objective->wantedMembers == objective->maxMembers) {
                continue;
            }
            objective->wantedMembers++;
            self->distributedCount++;
            raisedAny = true;
            if (self->distributedCount == self->count) {
                return 0;
            }
        }
    } while (raisedAny);
    return 1;
}

// @fn 0x00433761 eax(ecx,s0:b)
extern "C" int32_t cAI_Subpack_GetMemberState_00433761(cAI_Subpack* self, uint8_t memberSlot)
{
    return GetMembers(self)[memberSlot].state;
}

// @fn 0x007CB340 void(ecx,s0:b,s1)
extern "C" void cAI_Subpack_AssignMemberToObjective_007CB340(cAI_Subpack* self, uint8_t memberSlot,
                                                             AiObjectiveSlot_t* objectiveSlot)
{
    aAI_Objective_AddEntity_00440EB0((aAI_Objective*)objectiveSlot->objective, self->ids[memberSlot]);
    cAI_Subpack_SetMemberObjectiveSlot_00468FE0(self, memberSlot, (word_t)objectiveSlot);
    cAI_Subpack_SetMemberState_00468F90(self, memberSlot, MEMBER_ASSIGNED);
    cAI_Subpack_SetMemberObjectiveType_00468FC0(self, memberSlot, objectiveSlot->type);
}

// ---------------------------------------------------------------- cAI_Subpack: goals

// The subpack's own goal with the same id as the given one, or null.
// @fn 0x007CB3D0 eax(ecx,s0)
extern "C" AiGoal_t* cAI_Subpack_FindGoalWithSameId_007CB3D0(cAI_Subpack* self, AiGoal_t* goal)
{
    if (self->objectiveCount == 0) {
        return nullptr;
    }
    int32_t wantedId = aGEN_Array_IsAllocated_0056A9C0(goal);
    const AiObjectiveSlot_t* objectives = GetObjectives(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES && seen != self->objectiveCount; slot++) {
        if (objectives[slot].type == OBJECTIVE_NONE) {
            continue;
        }
        AiGoal_t* ownGoal = objectives[slot].goal;
        seen++;
        if (aGEN_Array_IsAllocated_0056A9C0(ownGoal) == wantedId) {
            return ownGoal;
        }
    }
    return nullptr;
}

// The objective slot made from this goal, or MAX_OBJECTIVES.
// @fn 0x0041E7B0 al(ecx,s0)
extern "C" uint8_t cAI_Subpack_FindObjectiveSlotByGoal_0041E7B0(cAI_Subpack* self, AiGoal_t* goal)
{
    uint8_t count = self->objectiveCount;
    if (count == 0) {
        return MAX_OBJECTIVES;
    }
    const AiObjectiveSlot_t* objectives = GetObjectives(self);
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES; slot++) {
        if (objectives[slot].type == OBJECTIVE_NONE) {
            continue;
        }
        if (objectives[slot].goal == goal) {
            return slot;
        }
        seen++;
        if (seen == count) {
            break;
        }
    }
    return MAX_OBJECTIVES;
}

// The first unused objective slot, or MAX_OBJECTIVES when all are taken.
// @fn 0x004692B0 al(ecx)
extern "C" uint8_t cAI_Subpack_FindFreeObjectiveSlot_004692B0(cAI_Subpack* self)
{
    if (self->objectiveCount == MAX_OBJECTIVES) {
        return MAX_OBJECTIVES;
    }
    const AiObjectiveSlot_t* objectives = GetObjectives(self);
    for (uint8_t slot = 0; slot < MAX_OBJECTIVES; slot++) {
        if (objectives[slot].type == OBJECTIVE_NONE) {
            return slot;
        }
    }
    return MAX_OBJECTIVES;
}

// Takes the member off its objective and marks it free. It must have one: not checked.
// @fn 0x00469120 void(ecx,s0:b)
extern "C" void cAI_Subpack_UnassignMember_00469120(cAI_Subpack* self, uint8_t memberSlot)
{
    int32_t entityId = self->ids[memberSlot];
    AiObjectiveSlot_t* objectiveSlot =
        (AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, memberSlot);
    aAI_Objective* objective = (aAI_Objective*)objectiveSlot->objective;
    aAI_EntityIDArray_GetCount_00440F50(objective);  // result unused in the original
    aAI_Objective_RemoveEntity_004413A0(objective, entityId);
    objectiveSlot->memberCount = aAI_EntityIDArray_GetCount_00440F50(objective);
    cAI_Subpack_SetMemberState_00468F90(self, memberSlot, MEMBER_FREE);
    cAI_Subpack_SetMemberObjectiveType_00468FC0(self, memberSlot, OBJECTIVE_NONE);
    cAI_Subpack_ClearMemberObjectiveSlot_00469000(self, memberSlot);
}

// Frees every member that works on this objective.
// @fn 0x007CB490 void(ecx,s0)
extern "C" void cAI_Subpack_UnassignMembersOfObjective_007CB490(cAI_Subpack* self, void* objective)
{
    if (self->count == 0) {
        return;
    }
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < SUBPACK_CAPACITY; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        const AiObjectiveSlot_t* objectiveSlot =
            (const AiObjectiveSlot_t*)cAI_Subpack_GetMemberObjectiveSlot_00469020(self, slot);
        if (objectiveSlot && objectiveSlot->objective == objective) {
            cAI_Subpack_UnassignMember_00469120(self, slot);
        }
        seen++;
        if (seen == self->count) {
            break;
        }
    }
}

// A new, initialised goal. Uses no subpack.
// @fn 0x007CB530 eax()
extern "C" AiGoal_t* cAI_Subpack_CreateDefaultGoal_007CB530()
{
    AiGoal_t* goal = CreateAIGoal_0041C2C0();
    cAI_Goal_t_Init_0045EBE0(goal);
    return goal;
}
