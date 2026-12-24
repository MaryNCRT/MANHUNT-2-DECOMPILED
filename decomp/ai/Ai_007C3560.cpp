// AI coordinators, which hand the members of one subpack to controllers:
// the end of CoordinateGuard (enemies near a guarded spot), CoordinateIdle with its rings of
// recently used places, and the first part of CoordinateInvestigate.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_CoordinateGuard_0063D9E4[];
extern uint8_t vt_cAI_CoordinateIdle_0063DA24[];

extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint32_t g_GameTimeMs_006ECE6C;

void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(Vec4* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// The original also passes the AI memory (6E4AF4) in ecx; it is not used.
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t state);

void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
void aAI_EntityIDArray_Allocate16_00440FF0(aAI_EntityIDArray* self);
int32_t aAI_EntityIDArray_HasEntities_0043B4D0(aAI_EntityIDArray* self);
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);

void aAI_Controller_RemoveEntity_0043D2D0(aAI_Controller* self, int32_t entityId);
int32_t cAI_ControllerIdle_IsStandIdle_0044B280(cAI_ControllerIdle* self);

void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self);
void aAI_Coordinator_Shutdown_007C1FD0(aAI_Coordinator* self);
void aAI_Coordinator_ClearControllerList_007BC000(aAI_Coordinator* self);
void aAI_Coordinator_ResetAllSlots_00440B00(aAI_Coordinator* self);
void aAI_Coordinator_DeleteAllControllers_0045BC20(aAI_Coordinator* self);
void aAI_Coordinator_DeleteController_00440620(aAI_Coordinator* self, aAI_Controller* controller);
void aAI_Coordinator_DeleteControllerAt_004403F0(aAI_Coordinator* self, uint8_t entry);
void aAI_Coordinator_ReleaseSlotsOfController_00440070(aAI_Coordinator* self, aAI_Controller* controller);
void aAI_Coordinator_UpdateControllers_0043FD20(aAI_Coordinator* self);
void aAI_Coordinator_UpdateTaskWaits_00440A90(aAI_Coordinator* self);
int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_ClearSlotController_0043FE90(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, int32_t state);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, int32_t value);
void aAI_Coordinator_SetSlotSignal_00440030(aAI_Coordinator* self, uint8_t slot);

void cAI_CoordinateGuard_AddEnemy_00454110(cAI_CoordinateGuard* self, int32_t enemyId);
uint8_t cAI_CoordinateGuard_FindEnemy_00453D10(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_AddNewEnemy_00458110(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_UpdateEnemy_00458010(cAI_CoordinateGuard* self, uint8_t enemySlot);
void cAI_CoordinateGuard_ResetEnemies_004551C0(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_ClearEnemiesSeen_00453C40(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_RemoveUnseenEnemies_004551F0(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_EngageIntruders_00454FB0(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_BalanceMembers_00456100(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_UpdateMembers_00454D10(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_StartAlertTimer_007C27A0(cAI_CoordinateGuard* self);
// useHighLimit is copied to the new goto controller when set.
void cAI_CoordinateGuard_StartGotoOrStop_004542C0(cAI_CoordinateGuard* self, uint8_t enemySlot, void* node,
                                                  const float* position, int32_t useHighLimit);
void cAI_CoordinateGuard_StartGotoPoint_00456AC0(cAI_CoordinateGuard* self, uint8_t enemySlot,
                                                 const float* position, int32_t useHighLimit);
void cAI_CoordinateGuard_StartApproach_00456840(cAI_CoordinateGuard* self, uint8_t enemySlot);
void cAI_CoordinateGuard_StartWeaponResponse_00456FB0(cAI_CoordinateGuard* self, uint8_t enemySlot);

void cAI_CoordinateIdle_SetSlotFlag_00458580(cAI_CoordinateIdle* self, uint8_t slot, int32_t flag);
void cAI_CoordinateIdle_UpdateMembers_007C3B30(cAI_CoordinateIdle* self);

void cAI_Manager_t_ReleaseRequestByHelper_00433490(void* self, int32_t helperId);
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* enemyIds);
int32_t cAI_LeaderMemoryManager_t_GetEnemyMemoryE4_007B5630(void* self, int32_t leaderId, int32_t enemyId,
                                                            int32_t* reporterId);
void cAI_LeaderMemoryManager_t_StartMemoryTimer_007B56A0(void* self, int32_t leaderId, int32_t enemyId);

word_t cAI_CoordinateInvestigate_RemoveRunController_Part_007D8F40(cAI_CoordinateInvestigate* self);
word_t cAI_CoordinateInvestigate_RemoveWalkController_Part_007D8F50(cAI_CoordinateInvestigate* self);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00440D40 void(ecx)
// @abi 0x00440FF0 void(ecx)
// @abi 0x0043B4D0 eax(ecx)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x0043D2D0 void(ecx,s0)
// @abi 0x0044B280 eax(ecx)
// @abi 0x0043FCE0 void(ecx)
// @abi 0x007C1FD0 void(ecx)
// @abi 0x007BC000 void(ecx)
// @abi 0x00440B00 void(ecx)
// @abi 0x0045BC20 void(ecx)
// @abi 0x00440620 void(ecx,s0)
// @abi 0x004403F0 void(ecx,s0:b)
// @abi 0x00440070 void(ecx,s0)
// @abi 0x0043FD20 void(ecx)
// @abi 0x00440A90 void(ecx)
// @abi 0x0041BE56 eax(ecx)
// @abi 0x0043FEB0 eax(ecx,s0:b)
// @abi 0x0043FE90 void(ecx,s0:b)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x00440030 void(ecx,s0:b)
// @abi 0x00454110 void(ecx,s0)
// @abi 0x00453D10 al(ecx,s0)
// @abi 0x00458110 void(ecx,s0)
// @abi 0x00458010 void(ecx,s0:b)
// @abi 0x004551C0 void(ecx)
// @abi 0x00453C40 void(ecx)
// @abi 0x004551F0 void(ecx)
// @abi 0x00454FB0 void(ecx)
// @abi 0x00456100 void(ecx)
// @abi 0x00454D10 void(ecx)
// @abi 0x007C27A0 void(ecx)
// @abi 0x004542C0 void(ecx,s0:b,s1,s2,s3)
// @abi 0x00456AC0 void(ecx,s0:b,s1,s2)
// @abi 0x00456840 void(ecx,s0:b)
// @abi 0x00456FB0 void(ecx,s0:b)
// @abi 0x00458580 void(ecx,s0:b,s1)
// @abi 0x007C3B30 void(ecx)
// @abi 0x00433490 void(ecx,s0)
// @abi 0x007B5560 al(ecx,s0,s1)
// @abi 0x007B5630 eax(ecx,s0,s1,s2)
// @abi 0x007B56A0 void(ecx,s0,s1)
// @abi 0x007D8F40 eax(esi)
// @abi 0x007D8F50 eax(esi)

enum {
    kNumSlots = 16,             // also the "not found" slot
    kRecentEntities = 0x30,
    kRecentNodes = 0x80,
    kAwarenessNone = 9,
    kControllerWalk = 9,
    kControllerRun = 0xA,
    kControllerStop = 0xB,
    kControllerSearch = 0xD,
    kControllerNone = 0x1A,
};

// CoordinateInvestigate::state
enum { kInvestigateListen = 0, kInvestigateRun = 1, kInvestigateWalk = 2, kInvestigateStart = 3 };

static inline cAI_GuardEnemy_t* GuardEnemies(cAI_CoordinateGuard* self)
{
    return (cAI_GuardEnemy_t*)self->enemies;
}

// The header only declares the first of the 128 nodes.
static inline void** RecentNodes(cAI_CoordinateIdle* self)
{
    return &AT(void*, self, 0x494);
}

// ---------------------------------------------------------------------------------------------
// cAI_CoordinateGuard

// Starts tracking an enemy and sends a controller to a node (or stops, when the radius is small).
// @fn 0x007C3560 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_CoordinateGuard_AddEnemyGoto_007C3560(cAI_CoordinateGuard* self, int32_t enemyId, void* node,
                                                          const float* position, int32_t useHighLimit)
{
    cAI_CoordinateGuard_AddEnemy_00454110(self, enemyId);
    uint8_t enemySlot = cAI_CoordinateGuard_FindEnemy_00453D10(self, enemyId);
    cAI_CoordinateGuard_StartGotoOrStop_004542C0(self, enemySlot, node, position, useHighLimit);
}

// True when flag bit 3 is set and bit 4 is not.
// @fn 0x00455FB0 eax(ecx)
extern "C" int32_t cAI_Awareness_t_IsFlag3Not4_00455FB0(cAI_Awareness_t* self)
{
    uint32_t flags = self->flags;
    return (flags & 0x08) != 0 && (flags & 0x10) == 0;
}

// Drops all members, controllers and enemies.
// @fn 0x007C35C0 void(ecx)
extern "C" void cAI_CoordinateGuard_Shutdown_007C35C0(cAI_CoordinateGuard* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    aAI_Coordinator_DeleteAllControllers_0045BC20(self);
    cAI_CoordinateGuard_ResetEnemies_004551C0(self);
    self->initialised = 0;
}

// @fn 0x007C3610 void(ecx)
extern "C" void cAI_CoordinateGuard_Destructor_007C3610(cAI_CoordinateGuard* self)
{
    self->vtable = (void**)vt_cAI_CoordinateGuard_0063D9E4;
    if (self->initialised) {
        cAI_CoordinateGuard_Shutdown_007C35C0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Goes to the given point when it lies within the engage radius of the guarded position,
// otherwise approaches the enemy and marks it to be intercepted.
// @fn 0x00456E70 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_StartIntercept_00456E70(cAI_CoordinateGuard* self, uint8_t enemySlot,
                                                            const float* position)
{
    if (!position) {
        return;
    }
    cAI_GuardEnemy_t* enemy = &GuardEnemies(self)[enemySlot];
    if (enemy->entityId == 0) {
        return;
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, self->guardPosition, position);
    float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
    if (self->engageRadiusSq > distanceSq) {
        cAI_CoordinateGuard_StartGotoPoint_00456AC0(self, enemySlot, position, 0);
    } else {
        cAI_CoordinateGuard_StartApproach_00456840(self, enemySlot);
        enemy->intercept = 1;
    }
}

// @fn 0x00456F20 eax(ecx,s0:b)
extern "C" cAI_CoordinateGuard* cAI_CoordinateGuard_ScalarDeletingDestructor_00456F20(cAI_CoordinateGuard* self,
                                                                                      uint8_t flags)
{
    cAI_CoordinateGuard_Destructor_007C3610(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Starts tracking an enemy and sends a controller to a point.
// @fn 0x007C3660 void(ecx,s0,s1,s2)
extern "C" void cAI_CoordinateGuard_AddEnemyGotoPoint_007C3660(cAI_CoordinateGuard* self, int32_t enemyId,
                                                               const float* position, int32_t useHighLimit)
{
    cAI_CoordinateGuard_AddEnemy_00454110(self, enemyId);
    uint8_t enemySlot = cAI_CoordinateGuard_FindEnemy_00453D10(self, enemyId);
    cAI_CoordinateGuard_StartGotoPoint_00456AC0(self, enemySlot, position, useHighLimit);
}

// Starts tracking an enemy and approaches it.
// @fn 0x007C36C0 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_AddEnemyApproach_007C36C0(cAI_CoordinateGuard* self, int32_t enemyId)
{
    cAI_CoordinateGuard_AddEnemy_00454110(self, enemyId);
    uint8_t enemySlot = cAI_CoordinateGuard_FindEnemy_00453D10(self, enemyId);
    cAI_CoordinateGuard_StartApproach_00456840(self, enemySlot);
    GuardEnemies(self)[enemySlot].intercept = 0;
}

// Starts tracking an enemy and answers its weapon, or only approaches it when the subpack's
// mode is 0 or 3 or the weapon response is off.
// @fn 0x007C3740 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_AddEnemyWeaponResponse_007C3740(cAI_CoordinateGuard* self, int32_t enemyId)
{
    int32_t subpackMode = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    if (subpackMode == 0 || subpackMode == 3 || self->value304 == 0) {
        cAI_CoordinateGuard_AddEnemyApproach_007C36C0(self, enemyId);
        return;
    }

    cAI_CoordinateGuard_AddEnemy_00454110(self, enemyId);
    uint8_t enemySlot = cAI_CoordinateGuard_FindEnemy_00453D10(self, enemyId);
    cAI_CoordinateGuard_StartWeaponResponse_00456FB0(self, enemySlot);

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    GuardEnemies(self)[enemySlot].delayTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-5);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Goes through the enemies the leader knows of: adds new ones, updates known ones, removes the
// ones no longer known, then shares the members out again.
// @fn 0x007C38B0 void(ecx)
extern "C" void cAI_CoordinateGuard_UpdateEnemies_007C38B0(cAI_CoordinateGuard* self)
{
    int32_t enemyIds[32];

    cAI_CoordinateGuard_ClearEnemiesSeen_00453C40(self);
    // The pack's word at 10 is used as the leader's id here.
    uint8_t numEnemies = cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80,
                                                                        self->pack->active, enemyIds);
    for (int i = 0; i < numEnemies; i++) {
        int32_t enemyId = enemyIds[i];
        uint8_t enemySlot = cAI_CoordinateGuard_FindEnemy_00453D10(self, enemyId);
        if (enemySlot == kNumSlots) {
            cAI_CoordinateGuard_AddNewEnemy_00458110(self, enemyId);
        } else {
            cAI_CoordinateGuard_UpdateEnemy_00458010(self, enemySlot);
        }
    }
    cAI_CoordinateGuard_RemoveUnseenEnemies_004551F0(self);
    cAI_CoordinateGuard_EngageIntruders_00454FB0(self);
    cAI_CoordinateGuard_BalanceMembers_00456100(self);
}

// The original ends with a search for enemy id 2 whose result is not used; it has no effect
// and is left out.
// @fn 0x00458390 void(ecx)
extern "C" void cAI_CoordinateGuard_Update_00458390(cAI_CoordinateGuard* self)
{
    if (self->count == 0) {
        return;
    }
    cAI_CoordinateGuard_UpdateEnemies_007C38B0(self);
    cAI_CoordinateGuard_UpdateMembers_00454D10(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
    cAI_CoordinateGuard_StartAlertTimer_007C27A0(self);
}

// ---------------------------------------------------------------------------------------------
// cAI_CoordinateIdle

// Remembers the objective; the instructions are not needed here and are deleted.
// @fn 0x004583F0 void(ecx,s0,s1)
extern "C" void cAI_CoordinateIdle_SetInstructions_004583F0(cAI_CoordinateIdle* self, AITaskParams_t* instructions,
                                                            aAI_Objective* objective)
{
    self->objective = objective;
    if (instructions) {
        AITaskParams_t_Destroy_00428850(instructions);
        DeleteAITaskParams_007AAFF0(instructions);
    }
}

// Takes the entity in a slot away from its controller, deletes the controller when that was its
// last entity, and frees the slot's state.
// @fn 0x00458420 void(ecx,s0:b)
extern "C" void cAI_CoordinateIdle_ReleaseEntity_00458420(cAI_CoordinateIdle* self, uint8_t slot)
{
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    aAI_Controller_RemoveEntity_0043D2D0(controller, self->ids[slot]);
    if (!aAI_EntityIDArray_HasEntities_0043B4D0((aAI_EntityIDArray*)controller)) {
        aAI_Coordinator_DeleteController_00440620(self, controller);
    }
    aAI_Coordinator_ClearSlotController_0043FE90(self, slot);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, 1);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kControllerNone);
}

// @fn 0x00458480 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateIdle_IsNodeRecentlyUsed_00458480(cAI_CoordinateIdle* self, void* node)
{
    void** nodes = RecentNodes(self);
    uint8_t index = self->recentNodeRead;
    for (uint8_t left = self->numRecentNodes; left != 0; left--) {
        if (nodes[index] == node) {
            return 1;
        }
        index++;
        if (index == kRecentNodes) {
            index = 0;
        }
    }
    return 0;
}

// @fn 0x004584E0 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(cAI_CoordinateIdle* self, int32_t entityId)
{
    uint8_t index = self->recentEntityRead;
    for (uint8_t left = self->numRecentEntities; left != 0; left--) {
        if (self->recentEntities[index] == entityId) {
            return 1;
        }
        index++;
        if (index == kRecentEntities) {
            index = 0;
        }
    }
    return 0;
}

// @fn 0x00458540 void(ecx)
extern "C" void cAI_CoordinateIdle_ResetData_00458540(cAI_CoordinateIdle* self)
{
    if (!self->initialised) {
        aAI_Coordinator_ResetBase_0043FCE0(self);
    }
}

// @fn 0x004586B0 void(ecx)
extern "C" void cAI_CoordinateIdle_ClearRecentLists_004586B0(cAI_CoordinateIdle* self)
{
    for (int i = 0; i < kRecentEntities; i++) {
        self->recentEntities[i] = 0;
        self->recentEntityTimers[i] = 0;
    }
    self->numRecentEntities = 0;
    self->recentEntityWrite = 0;
    self->recentEntityRead = 0;

    void** nodes = RecentNodes(self);
    for (int i = 0; i < kRecentNodes; i++) {
        nodes[i] = nullptr;
        self->recentNodeTimers[i] = 0;
    }
    self->numRecentNodes = 0;
    self->recentNodeWrite = 0;
    self->recentNodeRead = 0;
}

// Drops the oldest entries of both rings once their time has passed.
// @fn 0x00458720 void(ecx)
extern "C" void cAI_CoordinateIdle_ExpireRecentLists_00458720(cAI_CoordinateIdle* self)
{
    uint32_t now = g_GameTimeMs_006ECE6C;

    while (self->numRecentEntities != 0) {
        uint8_t oldest = self->recentEntityRead;
        if (now < (uint32_t)self->recentEntityTimers[oldest]) {
            break;
        }
        self->recentEntityTimers[oldest] = 0;
        self->recentEntities[oldest] = 0;
        self->numRecentEntities--;
        self->recentEntityRead++;
        if (self->recentEntityRead == kRecentEntities) {
            self->recentEntityRead = 0;
        }
    }

    while (self->numRecentNodes != 0) {
        uint8_t oldest = self->recentNodeRead;
        if (now < (uint32_t)self->recentNodeTimers[oldest]) {
            break;
        }
        self->recentNodeTimers[oldest] = 0;
        RecentNodes(self)[oldest] = nullptr;
        self->numRecentNodes--;
        self->recentNodeRead++;
        if (self->recentNodeRead == kRecentNodes) {
            self->recentNodeRead = 0;
        }
    }
}

// Ends the reaction to an idle event of the member in a slot.
// @fn 0x004588E0 void(ecx,s0:b)
extern "C" void cAI_CoordinateIdle_StopEventIdle_004588E0(cAI_CoordinateIdle* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity) {
        AT(int32_t, entity, 0x230) = 0;  // in an event idle
    }
    cAI_Manager_t_ReleaseRequestByHelper_00433490(g_AiManager_006E5F78, entityId);
    cAI_CoordinateIdle_SetSlotFlag_00458580(self, slot, 0);
}

// @fn 0x00435770 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateIdle_IsSlotStandIdle_00435770(cAI_CoordinateIdle* self, uint8_t slot)
{
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (!controller) {
        return 0;
    }
    return cAI_ControllerIdle_IsStandIdle_0044B280((cAI_ControllerIdle*)controller);
}

// A valid slot can be given a controller, except while restricted to areas in subpack mode 1.
// @fn 0x007C39C0 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateIdle_CanAssignSlot_007C39C0(cAI_CoordinateIdle* self, uint8_t slot)
{
    if (slot >= kNumSlots) {
        return 0;
    }
    if (self->restrictToAreas == 0) {
        return 1;
    }
    return aAI_Coordinator_GetSubpackValue20_0041BE56(self) != 1;
}

// @fn 0x007C3A20 void(ecx)
extern "C" void cAI_CoordinateIdle_Destructor_007C3A20(cAI_CoordinateIdle* self)
{
    self->vtable = (void**)vt_cAI_CoordinateIdle_0063DA24;
    if (self->initialised) {
        aAI_Coordinator_Shutdown_007C1FD0(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x00458A40 void(ecx,s0)
extern "C" void cAI_CoordinateIdle_Init_00458A40(cAI_CoordinateIdle* self, cAI_Pack* pack)
{
    cAI_CoordinateIdle_ResetData_00458540(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = pack;
    aAI_Coordinator_ClearControllerList_007BC000(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
    cAI_CoordinateIdle_ClearRecentLists_004586B0(self);
}

// Clears the entity's slot flag and signals its slot, so that it starts over.
// @fn 0x007C3A80 void(ecx,s0)
extern "C" void cAI_CoordinateIdle_RestartEntity_007C3A80(cAI_CoordinateIdle* self, int32_t entityId)
{
    if (self->count == 0) {
        return;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return;
        }
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        numSeen++;
        if (id == entityId) {
            cAI_CoordinateIdle_SetSlotFlag_00458580(self, slot, 0);
            aAI_Coordinator_SetSlotSignal_00440030(self, slot);
        }
    }
}

// Keeps a node from being chosen again for 60 seconds. The count is not limited to the ring's
// size, as in the original.
// @fn 0x00458870 void(ecx,s0)
extern "C" void cAI_CoordinateIdle_AddRecentNode_00458870(cAI_CoordinateIdle* self, void* node)
{
    RecentNodes(self)[self->recentNodeWrite] = node;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t expires = cGEN_Timer_t_GetTimeFromNow_00569B70(60);
    self->recentNodeTimers[self->recentNodeWrite] = expires;
    self->recentNodeWrite++;
    if (self->recentNodeWrite == kRecentNodes) {
        self->recentNodeWrite = 0;
    }
    self->numRecentNodes++;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Keeps an entity from being chosen again for 60 seconds. The count is not limited to the
// ring's size, as in the original.
// @fn 0x00458800 void(ecx,s0)
extern "C" void cAI_CoordinateIdle_AddRecentEntity_00458800(cAI_CoordinateIdle* self, int32_t entityId)
{
    self->recentEntities[self->recentEntityWrite] = entityId;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t expires = cGEN_Timer_t_GetTimeFromNow_00569B70(60);
    self->recentEntityTimers[self->recentEntityWrite] = expires;
    self->recentEntityWrite++;
    if (self->recentEntityWrite == kRecentEntities) {
        self->recentEntityWrite = 0;
    }
    self->numRecentEntities++;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x00458B80 void(ecx,s0:b)
extern "C" void cAI_CoordinateIdle_OnEntityRemoved_00458B80(cAI_CoordinateIdle* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (AT(int32_t, entity, 0x230) != 0) {  // in an event idle
        cAI_CoordinateIdle_StopEventIdle_004588E0(self, slot);
    }
}

// @fn 0x00458C90 eax(ecx,s0:b)
extern "C" cAI_CoordinateIdle* cAI_CoordinateIdle_ScalarDeletingDestructor_00458C90(cAI_CoordinateIdle* self,
                                                                                    uint8_t flags)
{
    cAI_CoordinateIdle_Destructor_007C3A20(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00458E60 void(ecx)
extern "C" void cAI_CoordinateIdle_Update_00458E60(cAI_CoordinateIdle* self)
{
    if (self->count == 0) {
        return;
    }
    cAI_CoordinateIdle_ExpireRecentLists_00458720(self);
    cAI_CoordinateIdle_UpdateMembers_007C3B30(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
}

// ---------------------------------------------------------------------------------------------
// cAI_CoordinateInvestigate

// Gives the investigated position, but only when the previous state was listening.
// @fn 0x00434E30 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateInvestigate_GetTargetPosition_00434E30(cAI_CoordinateInvestigate* self,
                                                                        float** position)
{
    if (self->previousState != kInvestigateListen) {
        return 0;
    }
    *position = self->targetPosition;
    return 1;
}

// @fn 0x00458FC0 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_SetAwareness_00458FC0(cAI_CoordinateInvestigate* self,
                                                                const cAI_Awareness_t* awareness)
{
    memcpy(self->initialAwareness, awareness, sizeof(self->initialAwareness));
    self->hasInitialAwareness = 1;
}

// @fn 0x00458FF0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_ResetData_00458FF0(cAI_CoordinateInvestigate* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    self->enemyId = 0;
    self->targetNode = nullptr;
    for (int i = 0; i < 4; i++) {
        self->targetPosition[i] = 0.0f;
        self->trackedPosition[i] = 0.0f;
        self->firstPosition[i] = 0.0f;
    }
    self->isSearching = 0;
    self->hasFirstPosition = 0;
    self->arrived = 0;
    self->sayFoundNothing = 0;
    self->surprised = 0;
    self->state = kInvestigateStart;
    self->previousState = kInvestigateStart;
    self->resetSpeech = 0;
    AT(int32_t, self, 0x33C) = 0;
    self->seenTimer = 0;
    self->hasHeard = 0;
    self->minListenTime = 5;
    self->maxListenTime = 10;
    self->listenTimer = 0;
    self->minListenTimer = 0;
    self->sayComms = 0;
    self->forceMove = 0;
    self->hasInitialAwareness = 0;
    self->value378 = 0;
    self->runTimer = 0;
    AT(int32_t, self, 0x380) = 0;
    AT(int32_t, self, 0x384) = 0;
    AT(int32_t, self, 0x388) = 0;
}

// @fn 0x00459100 void(ecx,s0:b)
extern "C" void cAI_CoordinateInvestigate_OnEntityAdded_00459100(cAI_CoordinateInvestigate* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    AIEntity_t_SetAlertState_00421130(entity, 1);
    AT(int32_t, entity, 0x1C8) = 1;
}

// Starts the leader's memory timer for the enemy when the member that reported it is one of
// this coordinator's own.
// @fn 0x007C3E70 void(ecx)
extern "C" void cAI_CoordinateInvestigate_ReleaseLeadEntity_007C3E70(cAI_CoordinateInvestigate* self)
{
    if (self->count == 0) {
        return;
    }
    int32_t enemyId = self->enemyId;
    int32_t leaderId = self->pack->active;
    int32_t reporterId = 0;
    if (!cAI_LeaderMemoryManager_t_GetEnemyMemoryE4_007B5630(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId,
                                                             &reporterId)) {
        return;
    }
    if (aAI_EntityIDArray_FindSlot_00440DB0(self, reporterId) != kNumSlots) {
        cAI_LeaderMemoryManager_t_StartMemoryTimer_007B56A0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
    }
}

// Deletes the first walk controller, or the search controller used while walking.
// @fn 0x007C3F20 void(ecx)
extern "C" void cAI_CoordinateInvestigate_RemoveWalkController_007C3F20(cAI_CoordinateInvestigate* self)
{
    for (uint8_t i = 0; i < kNumSlots; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (!controller) {
            continue;
        }
        int32_t type = self->controllers[i].type;
        if (type == kControllerWalk || (type == kControllerSearch && self->state == kInvestigateWalk)) {
            aAI_Coordinator_ReleaseSlotsOfController_00440070(self, controller);
            aAI_Coordinator_DeleteControllerAt_004403F0(self, i);
            cAI_CoordinateInvestigate_RemoveWalkController_Part_007D8F50(self);  // state = start
            return;
        }
    }
}

// Deletes the first run controller, or the search controller used while running.
// @fn 0x007C3FD0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_RemoveRunController_007C3FD0(cAI_CoordinateInvestigate* self)
{
    for (uint8_t i = 0; i < kNumSlots; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (!controller) {
            continue;
        }
        int32_t type = self->controllers[i].type;
        if (type == kControllerRun || (type == kControllerSearch && self->state == kInvestigateRun)) {
            aAI_Coordinator_ReleaseSlotsOfController_00440070(self, controller);
            aAI_Coordinator_DeleteControllerAt_004403F0(self, i);
            cAI_CoordinateInvestigate_RemoveRunController_Part_007D8F40(self);  // state = start
            return;
        }
    }
}

// Ends listening: deletes the first stop controller.
// @fn 0x007C4080 void(ecx)
extern "C" void cAI_CoordinateInvestigate_RemoveStopController_007C4080(cAI_CoordinateInvestigate* self)
{
    self->listenTimer = 0;
    for (uint8_t i = 0; i < kNumSlots; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (controller && self->controllers[i].type == kControllerStop) {
            aAI_Coordinator_ReleaseSlotsOfController_00440070(self, controller);
            aAI_Coordinator_DeleteControllerAt_004403F0(self, i);
            self->state = kInvestigateStart;
            return;
        }
    }
}

// True when both levels are known and the level reaches the threshold.
// @fn 0x00459320 eax(s0,s1)
extern "C" int32_t cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(int32_t threshold, int32_t level)
{
    if (threshold == kAwarenessNone || level == kAwarenessNone) {
        return 0;
    }
    return level >= threshold;
}

// @fn 0x007C412C eax(s0)
extern "C" int32_t cAI_CoordinateInvestigate_StateToThresholdIndex_007C412C(int32_t state)
{
    switch (state) {
    case 3:
        return 2;
    case 4:
        return 1;
    case 5:
        return 0;
    default:
        return 3;
    }
}

// @fn 0x00459420 eax(s0)
extern "C" int32_t cAI_CoordinateInvestigate_StateToAlertLevel_00459420(int32_t state)
{
    switch (state) {
    case kInvestigateListen:
        return 5;
    case kInvestigateRun:
        return 4;
    case kInvestigateWalk:
        return 3;
    default:
        return 6;
    }
}
