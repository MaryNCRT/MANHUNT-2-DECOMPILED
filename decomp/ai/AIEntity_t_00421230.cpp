// AIEntity_t: life of its modules (perform manager, pack, senses, idle module, interface), its
// speech request slots, and the small timers and flags that AIEntity_t_Update works with.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AiAreaAlarm_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/AiSenses_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/aAI_EntityInterface.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_PerformManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    AI_ID_2 = 2,               // left out of gestures and the light test (?)
    AREA_ALARM_NOT_FOUND = 8,  // number of alarms in a pack
    MAX_SPEECH_REQUESTS = 32,  // also "not found"
    LEVEL_NONE = 9,            // no sound level remembered
    GESTURE_CLEAR = 8,
    SPEECH_ANIM_TRANQ = 8,     // what 00420A90 cancels

    BODY_ANIM_NONE = 0x820,
    TORSO_ANIM_NONE = 0x1C0,

    // Torso idle animations; each is the first of a pair
    TAT_AIM_ONE_HAND = 0x1B7,
    TAT_AIM_ONE_HAND_TIMED_STATE = 0x1B9,
    TAT_AIM_TWO_HANDS = 0x1BB,
    TAT_AIM_TWO_HANDS_TIMED_STATE = 0x1BD,

    BODY_FLAG_100 = 0x100,      // CPedPerception_t, both flag words
    PED_EVENT_20 = 0x20,        // CPed::events328
    PED_FLAG_80000 = 0x80000,   // CPed::pedFlags

    // CAutoPed::autoPedFlags
    AUTO_PED_SCRIPTED = 0x8,
    AUTO_PED_FLAG_10 = 0x10,
    AUTO_PED_FLAG_20 = 0x20,
    AUTO_PED_FLAG_1000 = 0x1000,  // keeps the two above from being cleared

    // CAutoPed::targetingState
    TARGETING_2 = 2,
    TARGETING_4 = 4,
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern "C" uint8_t g_AiManager_006E5F78[];
extern "C" uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern "C" uint8_t g_AiUniqueIdManager_006E7250[];
extern "C" uint32_t g_AiFrameCounter_0075F71C;
extern "C" uint32_t g_GrapplePedFlag_007D8F70;  // a mask for pedFlags kept in memory, 0x40000 in the exe
extern "C" float g_DarkLightThreshold_00693878;

// ---- Called functions ----

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AA0 eax()
extern "C" uint32_t cGEN_Timer_t_GetTime_00569AA0();
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
extern "C" uint32_t cGEN_Timer_t_GetTimeFromNow_00569B70(uint32_t delay);
// @abi 0x00401000 eax()
extern "C" int32_t Random_00401000();

// @abi 0x0041BE80 void(s0)
extern "C" void modAI_Delete_0041BE80(void* object);
// @abi 0x0041C480 eax()
extern "C" cAI_PerformManager_t* CreateAIPerform_0041C480();
// @abi 0x007AAF40 void(s0)
extern "C" void DeleteAIPerform_007AAF40(cAI_PerformManager_t* perform);
// @abi 0x0041C3E0 eax()
extern "C" cAI_Pack* CreateAIPack_0041C3E0();
// @abi 0x0041C4C0 eax()
extern "C" AiSenses_t* CreateAISenses_0041C4C0();
// @abi 0x0044A870 void(s0)
extern "C" void DeleteAISenses_0044A870(AiSenses_t* senses);
// @abi 0x0041C320 eax()
extern "C" AiRoutines_t* CreateAIIdleModule_0041C320();
// @abi 0x00437F10 void(s0)
extern "C" void DeleteAIIdleModule_00437F10(AiRoutines_t* routines);

// @abi 0x0041E350 void(ecx,s0)
extern "C" void cAI_PerformManager_t_Initialise_0041E350(cAI_PerformManager_t* self, AIEntity_t* owner);
// @abi 0x004395C0 void(ecx)
extern "C" void cAI_PerformManager_t_Shutdown_004395C0(cAI_PerformManager_t* self);
// @abi 0x007CAFE0 void(ecx,s0)
extern "C" void cAI_Pack_Init_007CAFE0(cAI_Pack* self, void* owner);
// @abi 0x00468980 void(ecx)
extern "C" void cAI_Pack_Shutdown_00468980(cAI_Pack* self);
// @abi 0x007CAF80 al(ecx,s0,s1)
extern "C" uint8_t cAI_Pack_FindAreaAlarm_007CAF80(cAI_Pack* self, int32_t subpackId, int32_t enemyId);
// @abi 0x004A7EF0 void(ecx,s0:b)
extern "C" void cAI_Pack_ClearAreaAlarm_004A7EF0(cAI_Pack* self, uint8_t slot);
// @abi 0x00435100 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_RemoveLeader_00435100(void* self, int32_t leaderId);
// @abi 0x00466970 void(ecx,s0)
extern "C" void AiSenses_t_Init_00466970(AiSenses_t* self, void* entity);
// @abi 0x0046D3B0 void(ecx)
extern "C" void AiSenses_t_Shutdown_0046D3B0(AiSenses_t* self);
// @abi 0x007C7080 void(ecx,s0)
extern "C" void AiRoutines_t_Init_007C7080(AiRoutines_t* self, void* entity);
// @abi 0x00460720 void(ecx)
extern "C" void AiRoutines_t_Shutdown_00460720(AiRoutines_t* self);
// @abi 0x007AE9E0 eax(ecx,s0)
extern "C" int32_t AISpeechRequest_t_DeleteTaskById_007AE9E0(AISpeechRequest_t* self, int32_t taskId);

// @abi 0x0040FAA2 eax(s0)
extern "C" int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x00431C40 void(ecx,s0)
extern "C" void cAI_Manager_t_CancelGesture_00431C40(void* self, int32_t entityId);
// @abi 0x00433C80 void(ecx,s0,s1,s2,s3:b)
extern "C" void cAI_Manager_t_SetGesture_00433C80(void* self, int32_t entityId, int32_t taskId, int32_t type,
                                                  uint8_t nextType);
// @abi 0x0043AF00 eax(ecx,s0)
extern "C" int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(void* self, int32_t id);
// @abi 0x00435350 void(ecx,s0)
extern "C" void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(void* self, int32_t id);

// @abi 0x004206F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingTwoHandedGun_004206F0(AIEntity_t* self);
// @abi 0x00420830 void(ecx,s0)
extern "C" void AIEntity_t_SetGestureActive_00420830(AIEntity_t* self, int32_t active);
// @abi 0x00420990 void(ecx)
extern "C" void AIEntity_t_StopAllPerforming_00420990(AIEntity_t* self);
// @abi 0x00420A90 void(ecx,s0)
extern "C" void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
// @abi 0x00420C40 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetMemberAvailable_00420C40(AIEntity_t* self, int32_t memberId, int32_t available);
// @abi 0x00421180 eax(ecx)
extern "C" void* AIEntity_t_GetHomeOrFallbackNode_00421180(AIEntity_t* self);
// @abi 0x00422670 eax(ecx)
extern "C" word_t AIEntity_t_GetSightState_00422670(AIEntity_t* self);  // +1C4, the state set by 00422640
// @abi 0x00459170 void(ecx,s0)
extern "C" void AIEntity_t_SetSensesEnabled_00459170(AIEntity_t* self, int32_t enabled);

// @abi 0x00474020 eax(ecx)
extern "C" int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
// @abi 0x00474070 eax(ecx)
extern "C" int32_t PedCondition_t_GetHealthPercent_00474070(PedCondition_t* self);
// @abi 0x004AE400 eax(ecx,s0)
extern "C" int32_t CPedBodyAnim_t_FindAnimIndexByName_004AE400(CPedBodyAnim_t* self, const char* name);
// @abi 0x0048FEF0 eax(s0)
extern "C" int32_t CPedTorsoAnim_t_FindTorsoAnimByName_0048FEF0(const char* name);
// @abi 0x004F8C70 eax(ecx,s0,s1)
extern "C" int32_t CPed_PlayTorsoIdleAnim_004F8C70(CPed* self, int32_t animId, float* duration);
// @abi 0x00500BD0 eax(ecx,s0,s1)
extern "C" int32_t CPed_EndGrapple_00500BD0(CPed* self, int32_t a0, int32_t a1);
// @abi 0x0051CE90 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartUse_0051CE90(CAutoPed* self, void* useable);
// @abi 0x0051D1D0 eax(ecx,s0)
extern "C" int32_t CAutoPed_SetActLookAt_0051D1D0(CAutoPed* self, CAutoPed* target);
// @abi 0x0051D480 eax(ecx)
extern "C" GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x0041A400 st0(ecx)
extern "C" float GraphNode_t_ComputeLight_0041A400(GraphNode_t* self);

// ---- Fields the header does not have yet ----

static inline int32_t& GestureActive(AIEntity_t* self) { return AT(int32_t, self, 0x120); }
static inline uint32_t& GestureFrame(AIEntity_t* self) { return AT(uint32_t, self, 0x124); }
static inline uint32_t& Timer11C(AIEntity_t* self) { return AT(uint32_t, self, 0x11C); }
static inline int32_t& SightState(AIEntity_t* self) { return AT(int32_t, self, 0x1C4); }
static inline int32_t& SightStateFlag(AIEntity_t* self) { return AT(int32_t, self, 0x1D0); }
static inline uint32_t& ReactTimerA(AIEntity_t* self) { return AT(uint32_t, self, 0x288); }
static inline uint32_t& LevelReactTimer(AIEntity_t* self) { return AT(uint32_t, self, 0x28C); }
static inline uint32_t& ReactTimerB(AIEntity_t* self) { return AT(uint32_t, self, 0x294); }

// True once the time in `nextTime` has passed (or none is set); then sets it `delay` ms ahead.
static inline int32_t RestartIfPassed(uint32_t& nextTime, uint32_t delay)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (nextTime != 0 && !cGEN_Timer_t_HasPassed_00569AB0(nextTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    nextTime = cGEN_Timer_t_GetTime_00569AA0() + delay;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

static inline void SetTimeFromNow(int32_t& time, uint32_t delay)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    time = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(delay);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- Pack ----

// Removes the subpack's alarm about an enemy and returns whether another subpack had answered it.
// @fn 0x00421230 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_TakeAreaAlarmAnswer_00421230(AIEntity_t* self, int32_t subpackId, int32_t enemyId)
{
    cAI_Pack* pack = self->pack;
    if (!pack) {
        return 0;
    }
    uint8_t slot = cAI_Pack_FindAreaAlarm_007CAF80(pack, subpackId, enemyId);
    if (slot == AREA_ALARM_NOT_FOUND) {
        return 0;
    }
    AiAreaAlarm_t* alarm = (AiAreaAlarm_t*)pack->areaAlarms + slot;
    int32_t answered = AT(int32_t, alarm, 0xC);
    cAI_Pack_ClearAreaAlarm_004A7EF0(pack, slot);
    return answered;
}

// ---- Reactions ----

// Makes the entity's ped use something and remembers it when that worked.
// @fn 0x007ACED0 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_StartUseAct_007ACED0(AIEntity_t* self, CAutoPed* ped, void* useable)
{
    if (!CAutoPed_StartUse_0051CE90(ped, useable)) {
        return 0;
    }
    self->useActActive = 1;
    return 1;
}

// Lets the entity react to a sound at most once a second.
// @fn 0x0046D8B0 eax(ecx)
extern "C" int32_t AIEntity_t_TryReactTimer1000_0046D8B0(AIEntity_t* self)
{
    return RestartIfPassed(ReactTimerA(self), 1000);
}

// The same for sounds with a level: a louder one than the last gets through at once.
// @fn 0x007ACF10 eax(ecx,s0)
extern "C" int32_t AIEntity_t_TryReactToSoundLevel_007ACF10(AIEntity_t* self, int32_t level)
{
    bool louder = self->lastLevel == LEVEL_NONE || level > self->lastLevel;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!louder && LevelReactTimer(self) != 0 && !cGEN_Timer_t_HasPassed_00569AB0(LevelReactTimer(self))) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    LevelReactTimer(self) = cGEN_Timer_t_GetTime_00569AA0() + 1000;
    self->lastLevel = level;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Lets the entity react to a sound at most twice a second.
// @fn 0x007AD020 eax(ecx)
extern "C" int32_t AIEntity_t_TryReactTimer500_007AD020(AIEntity_t* self)
{
    return RestartIfPassed(ReactTimerB(self), 500);
}

// Compares the ped's health with its low mark; true only when it has just dropped there.
// @fn 0x007AD0E0 eax(ecx)
extern "C" int32_t AIEntity_t_UpdateLowHealthFlag_007AD0E0(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return 0;
    }
    PedCondition_t* condition = (PedCondition_t*)ped->aiTimers;
    int32_t lowHealthPercent = AT(int32_t, condition, 0x40);
    int32_t isLow = PedCondition_t_GetHealthPercent_00474070(condition) <= lowHealthPercent;
    int32_t justDropped = isLow && self->lowHealth == 0;
    self->lowHealth = isLow;
    return justDropped;
}

// Ends the entity's gesture when flag 100 of the perception's first word is set and that of the
// second is not (now, but not before (?)).
// @fn 0x007AD170 void(ecx)
extern "C" void AIEntity_t_CancelGestureOnBodyFlag_007AD170(AIEntity_t* self)
{
    if (self->id == AI_ID_2) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    CPedPerception_t* perception = (CPedPerception_t*)ped->perception;
    if (perception && (perception->bodyFlags & BODY_FLAG_100) && !(AT(uint32_t, perception, 4) & BODY_FLAG_100)) {
        cAI_Manager_t_CancelGesture_00431C40(g_AiManager_006E5F78, self->id);
        cAI_Manager_t_SetGesture_00433C80(g_AiManager_006E5F78, self->id, 0, 0, GESTURE_CLEAR);
    }
}

// Counts down the frames of a victim's execution and tells its ped at zero.
// @fn 0x00421680 void(ecx)
extern "C" void AIEntity_t_UpdateExecutionCountdown_00421680(AIEntity_t* self)
{
    if (self->beingExecuted && self->scriptedCountdown != 0) {
        self->scriptedCountdown--;
        if (self->scriptedCountdown == 0) {
            g_AiPeds_006E5A70[self->id]->events328 |= PED_EVENT_20;
        }
    }
}

// Ends a hunter's gesture that was not kept alive during the last frame.
// @fn 0x0048CDB0 void(ecx)
extern "C" void AIEntity_t_UpdateGestureTimeout_0048CDB0(AIEntity_t* self)
{
    if (self->id != 0 && IsPlayerIdentifier_0040FAA2(self->id)) {
        return;
    }
    if (GestureActive(self) && GestureFrame(self) + 1 < g_AiFrameCounter_0075F71C) {
        GestureFrame(self) = 0;
        AIEntity_t_SetGestureActive_00420830(self, 0);
    }
}

// ---- Modules ----

// Shuts the entity's interface down. It is deleted if it says so (slot 0x74) or belongs to a
// player; otherwise it is only let go.
// @fn 0x00421700 void(ecx)
extern "C" void AIEntity_t_ShutdownInterface_00421700(AIEntity_t* self)
{
    if (!self->active || !self->entityInterface) {
        return;
    }
    CallThis<void>(VFUNC(self->entityInterface, 0xC), self->entityInterface);
    if (CallThis<int32_t>(VFUNC(self->entityInterface, 0x74), self->entityInterface)) {
        modAI_Delete_0041BE80(self->entityInterface);
    } else if (self->id != 0 && IsPlayerIdentifier_0040FAA2(self->id)) {
        modAI_Delete_0041BE80(self->entityInterface);
    }
    self->entityInterface = nullptr;
}

// @fn 0x0045F1C0 void(ecx)
extern "C" void AIEntity_t_CreatePerform_0045F1C0(AIEntity_t* self)
{
    cAI_PerformManager_t* perform = CreateAIPerform_0041C480();
    self->perform = (AIPerform_t*)perform;
    cAI_PerformManager_t_Initialise_0041E350(perform, self);
}

// Creates a pack owned by this entity; the caller stores it.
// @fn 0x007AD1F0 eax(ecx)
extern "C" cAI_Pack* AIEntity_t_NewPack_007AD1F0(AIEntity_t* self)
{
    cAI_Pack* pack = CreateAIPack_0041C3E0();
    cAI_Pack_Init_007CAFE0(pack, self);
    return pack;
}

// @fn 0x0042D0E0 void(ecx)
extern "C" void AIEntity_t_CreateSenses_0042D0E0(AIEntity_t* self)
{
    AiSenses_t* senses = CreateAISenses_0041C4C0();
    self->senses = (AISenses_t*)senses;
    AiSenses_t_Init_00466970(senses, self);
}

// Shuts down and frees the perform manager, the pack and the senses.
// @fn 0x007AD230 void(ecx)
extern "C" void AIEntity_t_DeleteModules_007AD230(AIEntity_t* self)
{
    if (self->perform) {
        cAI_PerformManager_t_Shutdown_004395C0((cAI_PerformManager_t*)self->perform);
        DeleteAIPerform_007AAF40((cAI_PerformManager_t*)self->perform);
        self->perform = nullptr;
    }
    if (self->pack) {
        cAI_LeaderMemoryManager_t_RemoveLeader_00435100(g_AiLeaderMemoryManager_006E6D80, self->id);
        cAI_Pack_Shutdown_00468980(self->pack);
        modAI_Delete_0041BE80(self->pack);
        self->pack = nullptr;
    }
    if (self->senses) {
        AiSenses_t_Shutdown_0046D3B0((AiSenses_t*)self->senses);
        DeleteAISenses_0044A870((AiSenses_t*)self->senses);
        self->senses = nullptr;
    }
}

// @fn 0x007AD520 void(ecx)
extern "C" void AIEntity_t_CreateIdleModule_007AD520(AIEntity_t* self)
{
    AiRoutines_t* routines = CreateAIIdleModule_0041C320();
    self->idleModule = (AIIdleModule_t*)routines;
    AiRoutines_t_Init_007C7080(routines, self);
}

// @fn 0x00440840 void(ecx)
extern "C" void AIEntity_t_DeleteIdleModule_00440840(AIEntity_t* self)
{
    if (self->idleModule) {
        AiRoutines_t_Shutdown_00460720((AiRoutines_t*)self->idleModule);
        DeleteAIIdleModule_00437F10((AiRoutines_t*)self->idleModule);
        self->idleModule = nullptr;
    }
}

// ---- Speech requests ----

// Puts a request in the first free slot. With all slots taken it is dropped without a word.
// @fn 0x00421990 void(ecx,s0)
extern "C" void AIEntity_t_AddSpeechRequest_00421990(AIEntity_t* self, AISpeechRequest_t* request)
{
    for (uint8_t slot = 0; slot < MAX_SPEECH_REQUESTS; slot++) {
        if (!self->speechRequests[slot]) {
            self->speechRequests[slot] = request;
            self->speechRequestCount++;
            return;
        }
    }
}

// Deletes the task from the request that holds it and returns that request's slot,
// MAX_SPEECH_REQUESTS if none does.
// @fn 0x007AD4A0 al(ecx,s0)
extern "C" uint8_t AIEntity_t_FindSpeechRequestByTask_007AD4A0(AIEntity_t* self, int32_t taskId)
{
    if (self->speechRequestCount == 0) {
        return MAX_SPEECH_REQUESTS;
    }
    uint8_t checked = 0;
    for (uint8_t slot = 0; slot < MAX_SPEECH_REQUESTS; slot++) {
        AISpeechRequest_t* request = self->speechRequests[slot];
        if (!request) {
            continue;
        }
        if (AISpeechRequest_t_DeleteTaskById_007AE9E0(request, taskId)) {
            return slot;
        }
        checked++;
        if (checked == self->speechRequestCount) {
            break;
        }
    }
    return MAX_SPEECH_REQUESTS;
}

// ---- Enemy reaction, tranquilizer ----

// @fn 0x004923E0 void(ecx)
extern "C" void AIEntity_t_StartEnemyReactTimer_004923E0(AIEntity_t* self)
{
    SetTimeFromNow(self->enemyReactTimer, 20);
}

// @fn 0x007AD560 eax(ecx)
extern "C" int32_t AIEntity_t_IsEnemyReactTimerDone_007AD560(AIEntity_t* self)
{
    if (self->enemyReactTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t passed = cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->enemyReactTimer);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return passed;
}

// Stops the reaction to a tranquilizer dart and gives the ped back to its AI.
// @fn 0x00421B00 void(ecx)
extern "C" void AIEntity_t_EndTranqReaction_00421B00(AIEntity_t* self)
{
    AIEntity_t_CancelSpeechWithAnim_00420A90(self, SPEECH_ANIM_TRANQ);
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    if (!(ped->autoPedFlags & AUTO_PED_FLAG_1000) && (ped->autoPedFlags & AUTO_PED_SCRIPTED)) {
        ped->autoPedFlags &= ~(AUTO_PED_SCRIPTED | AUTO_PED_FLAG_10);
    }
    if (!(ped->autoPedFlags & AUTO_PED_FLAG_1000)) {
        ped->autoPedFlags &= ~AUTO_PED_FLAG_10;
    }
    self->surpriseActive = 0;
    self->surpriseTimer = 0;
}

// ---- Animations ----

// Id of a body animation by name, -1 for an empty or unknown name.
// @fn 0x00417A00 eax(ecx,s0)
extern "C" int32_t FindActionAnimByName_00417A00(AIEntity_t* self, const char* name)
{
    if (!name || name[0] == '\0') {
        return -1;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    int32_t anim = CPedBodyAnim_t_FindAnimIndexByName_004AE400((CPedBodyAnim_t*)ped->m_pBodyAnim, name);
    return anim != BODY_ANIM_NONE ? anim : -1;
}

// Id of a torso animation by name, -1 for an empty or unknown name.
// (The original also loads the ped's torso animation object, which the search does not use.)
// @fn 0x00452DF0 eax(ecx,s0)
extern "C" int32_t FindTatAnimByName_00452DF0(AIEntity_t* self, const char* name)
{
    (void)self;
    if (!name || name[0] == '\0') {
        return -1;
    }
    int32_t anim = CPedTorsoAnim_t_FindTorsoAnimByName_0048FEF0(name);
    return anim != TORSO_ANIM_NONE ? anim : -1;
}

// Starts one of the two idle aim animations that suit the gun and the ped's condition.
// Returns whether it started.
// @fn 0x00421C50 eax(ecx)
extern "C" int32_t AIEntity_t_PlayAimVariantAnim_00421C50(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    int32_t timedState = 0;
    if (ped->aiTimers) {
        timedState = PedCondition_t_IsTimedStateActive_00474020((PedCondition_t*)ped->aiTimers);
    }
    int32_t twoHands = AIEntity_t_IsHoldingTwoHandedGun_004206F0(self);
    int32_t variant = Random_00401000() & 1;

    int32_t firstAnim;
    if (timedState) {
        firstAnim = twoHands ? TAT_AIM_TWO_HANDS_TIMED_STATE : TAT_AIM_ONE_HAND_TIMED_STATE;
    } else {
        firstAnim = twoHands ? TAT_AIM_TWO_HANDS : TAT_AIM_ONE_HAND;
    }

    float duration = 0.0f;
    int32_t started = CPed_PlayTorsoIdleAnim_004F8C70(ped, firstAnim + variant, &duration);
    if (started) {
        ped->autoPedFlags |= AUTO_PED_FLAG_10 | AUTO_PED_FLAG_20;
    }
    return started;
}

// Ends a grapple the ped is in.
// @fn 0x007AD5D0 void(ecx)
extern "C" void AIEntity_t_EndPedGrapple_007AD5D0(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    if (ped->pedFlags & g_GrapplePedFlag_007D8F70) {
        CPed_EndGrapple_00500BD0(ped, 1, 0);
    } else if ((ped->pedFlags & PED_FLAG_80000) && ped->grapplePartner) {
        CPed_EndGrapple_00500BD0(ped->grapplePartner, 1, 0);
    }
}

// ---- Activation ----

// Puts the entity to sleep: performing and senses stop, the ped is told through its slot 0x64,
// and the leader no longer counts on it. Entities forced active or kept awake stay as they are.
// @fn 0x00421D50 void(ecx)
extern "C" void AIEntity_t_Deactivate_00421D50(AIEntity_t* self)
{
    if (self->forcedActive || self->keepAwake || !self->isActivated) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    self->isActivated = 0;
    self->pendingDeactivate = 0;
    AIEntity_t_StopAllPerforming_00420990(self);
    AIEntity_t_SetSensesEnabled_00459170(self, 0);
    CallThis<void>(VFUNC(ped, 0x64), ped, (int32_t)1);

    if (self->leaderId != 0) {
        AIEntity_t* leader = g_AiEntities_006E5B74[self->leaderId];
        if (leader) {
            AIEntity_t_SetMemberAvailable_00420C40(leader, self->id, 0);
        }
    }
}

// Wakes the entity again; the opposite of the above.
// @fn 0x00421DD0 void(ecx)
extern "C" void AIEntity_t_Activate_00421DD0(AIEntity_t* self)
{
    if (self->isActivated) {
        return;
    }
    self->isActivated = 1;
    self->pendingDeactivate = 0;
    AIEntity_t_SetSensesEnabled_00459170(self, 1);

    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    CallThis<void>(VFUNC(ped, 0x64), ped, (int32_t)0);

    if (self->leaderId != 0) {
        AIEntity_t* leader = g_AiEntities_006E5B74[self->leaderId];
        if (leader) {
            AIEntity_t_SetMemberAvailable_00420C40(leader, self->id, 1);
        }
    }
}

// @fn 0x00421E30 eax(ecx)
extern "C" void* AIEntity_t_GetHomeNode_00421E30(AIEntity_t* self)
{
    if (!self->idleModule) {
        return nullptr;
    }
    return AIEntity_t_GetHomeOrFallbackNode_00421180(self);
}

// Two words of the ped's physics object. AIEntity_t_TryWarpHome lets the entity sleep at home
// when the first is set or the second is clear.
// @fn 0x00421E50 eax(ecx)
extern "C" word_t AIEntity_t_GetPhysicsWord84_00421E50(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    return ped ? AT(word_t, ped->physics, 0x84) : 0;
}

// @fn 0x00421E70 eax(ecx)
extern "C" word_t AIEntity_t_GetPhysicsWord3C_00421E70(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    return ped ? AT(word_t, ped->physics, 0x3C) : 0;
}

// ---- Delayed reaction ----

// @fn 0x00422490 void(ecx)
extern "C" void AIEntity_t_StartReactionTimer_00422490(AIEntity_t* self)
{
    SetTimeFromNow(self->reactionTimer, 3);
}

// True once, when the speech line of the reaction is over.
// @fn 0x007AD630 eax(ecx)
extern "C" int32_t AIEntity_t_TakeReactionSpeechFinished_007AD630(AIEntity_t* self)
{
    if (self->reactionSpeechHandle == 0
        || !cAI_UniqueIdManager_t_IsFinished_0043AF00(g_AiUniqueIdManager_006E7250, self->reactionSpeechHandle)) {
        return 0;
    }
    cAI_UniqueIdManager_t_RemoveFinishedId_00435350(g_AiUniqueIdManager_006E7250, self->reactionSpeechHandle);
    self->reactionSpeechHandle = 0;
    return 1;
}

// ---- Sight ----

// Whether the ped stands in the light. Asked only in targeting state 2, or for an entity with
// flag 1 or 10 in any state but 4; a ped without a navigation node counts as lit.
// @fn 0x00422510 eax(ecx)
extern "C" int32_t AIEntity_t_IsLitWhenFlagged_00422510(AIEntity_t* self)
{
    if (self->id == AI_ID_2) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped || ped->targetingState == TARGETING_4) {
        return 0;
    }
    if (ped->targetingState != TARGETING_2 && !(AT(uint8_t, ped, 0x74) & 0x11)) {  // CEntity::flags
        return 0;
    }
    float threshold = g_DarkLightThreshold_00693878;
    GraphNode_t* node = CAutoPed_GetCurrentNavNode_0051D480(ped);
    if (node && GraphNode_t_ComputeLight_0041A400(node) <= threshold) {
        return 0;
    }
    return 1;
}

// Keeps the ped looking at the entity lookAtId.
// @fn 0x007AD6B0 eax(ecx)
extern "C" int32_t AIEntity_t_UpdateLookAt_007AD6B0(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return 0;
    }
    CAutoPed* target = g_AiPeds_006E5A70[self->lookAtId];
    if (!target) {
        return 0;
    }
    return CAutoPed_SetActLookAt_0051D1D0(ped, target);
}

// Ends looking at an entity. With a timer running the ped itself is not told.
// @fn 0x004225A0 void(ecx)
extern "C" void AIEntity_t_StopLookAt_004225A0(AIEntity_t* self)
{
    if (!self->lookAtActive) {
        return;
    }
    if (self->lookAtTimer == 0) {
        CAutoPed* ped = g_AiPeds_006E5A70[self->id];
        if (ped) {
            CAutoPed_SetActLookAt_0051D1D0(ped, nullptr);
        }
    }
    self->lookAtActive = 0;
    self->lookAtId = 0;
    self->lookAtTimer = 0;
}

// Sets the timer at +11C, after which AIEntity_t_Update gives the entity a command 0E, to 200 ms.
// @fn 0x00430150 void(ecx)
extern "C" void AIEntity_t_StartTimer11C_00430150(AIEntity_t* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    Timer11C(self) = cGEN_Timer_t_GetTime_00569AA0() + 200;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Sets the state in which the entity sees with its own sight scale; state 0 is the normal one.
// @fn 0x00422640 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetStateAndSightScale_00422640(AIEntity_t* self, int32_t state, float sightScale)
{
    self->sightScale = sightScale;
    SightState(self) = state;
    if (state == 0) {
        SightStateFlag(self) = 0;
    }
}

// @fn 0x007AD6F0 eax(ecx)
extern "C" int32_t AIEntity_t_HasSightStateFlag_007AD6F0(AIEntity_t* self)
{
    return AIEntity_t_GetSightState_00422670(self) && SightStateFlag(self);
}

// The entity's own sight scale, 0 in the normal state.
// @fn 0x004226C0 st0(ecx)
extern "C" float AIEntity_t_GetSightScale_004226C0(AIEntity_t* self)
{
    return AIEntity_t_GetSightState_00422670(self) ? self->sightScale : 0.0f;
}

// ---- Maths ----

// Arc cosine in radians. Values just outside -1..1 from rounding are pulled back in.
// @fn 0x004226E0 st0(s0)
extern "C" float ACos_004226E0(float x)
{
    float size = __builtin_fabsf(x);
    if (size > 1.0f && size < 1.00001f) {
        x = x > 0.0f ? 1.0f : -1.0f;
    }
    float sineSquared = (float)(1.0 - (double)x * x);
    float sine = (float)sqrt(sineSquared);
    return (float)atan2(sine, x);
}
