// cAI_Manager_t (singleton 006E5F78): goal definitions, priority records, search details, help
// requests, recent and seen positions, execution/cutscene state, and some of the script commands.
//
// The manager keeps several small fixed arrays with a count next to each. Lookups return the
// array's capacity as "not found" (8 for help requests and seen entities, 32 for recent positions).
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_String.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_GOALS = 112,
    MAX_PRIORITY_RECORDS = 16,
    MAX_HELP_REQUESTS = 8,
    MAX_RECENT_POSITIONS = 32,
    MAX_SEEN_ENTITIES = 8,

    AREA_NONE = 0xFF,
    AI_LEVEL_NONE = 9,
    SEARCH_DETAILS_NONE = 9,
    FIRST_HUNTER_ID = 6,  // hunter index 0 is AI identifier 6
    EXECUTION_END_DELAY_MS = 500,

    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,
};

// Array at 240, count at 300.
struct AIPriorityRecord {
    int32_t ownerId;  // 0 = free
    uint8_t priority;
    uint8_t unk_5[3];
    uint32_t frame;  // when it was last set
};
MH2_SIZE(AIPriorityRecord, 0xC);

// One at 304.
struct AISearchDetails {
    int32_t nameIndex;  // from cAI_IdentifierManager_t, 9 = none
    float unk_4;
    int32_t unk_8;
    float unk_C;
    int32_t unk_10;
    int32_t unk_14;
    int32_t unk_18;
    int32_t unk_1C;
};
MH2_SIZE(AISearchDetails, 0x20);

// Array at 850, count at A10.
struct AIHelpRequest {
    int32_t ownerId;
    int32_t type;
    int32_t state;  // 0 open, 1 claimed, 8 unused
    int32_t unk_C;
    float position[4];
    int32_t unk_20;
    int32_t helperId;  // who took the request
    int32_t unk_28;
    int32_t candidateId;  // nearest one to offer help so far
    float candidateDistSq;
    uint32_t candidateFrame;
};
MH2_SIZE(AIHelpRequest, 0x38);

// Array at A14, count at D14.
struct AIRecentPosition {
    int32_t type;
    uint32_t expiryTime;
    float position[4];
};
MH2_SIZE(AIRecentPosition, 0x18);

// Array at D1C, count at DBC.
struct AISeenEntity {
    CEntity* entity;
    float position[4];
};
MH2_SIZE(AISeenEntity, 0x14);

static inline AIPriorityRecord* PriorityRecords(cAI_Manager_t* self) { return &AT(AIPriorityRecord, self, 0x240); }
static inline AISearchDetails* DefaultSearchDetails(cAI_Manager_t* self) { return &AT(AISearchDetails, self, 0x304); }
static inline AIHelpRequest* HelpRequests(cAI_Manager_t* self) { return &AT(AIHelpRequest, self, 0x850); }
static inline AIRecentPosition* RecentPositions(cAI_Manager_t* self) { return &AT(AIRecentPosition, self, 0xA14); }
static inline AISeenEntity* SeenEntities(cAI_Manager_t* self) { return &AT(AISeenEntity, self, 0xD1C); }

static inline AIEntityManager_t* EntityManager(cAI_Manager_t* self) { return (AIEntityManager_t*)self->entityManager; }
static inline bool IsEmpty(const char* text) { return strlen(text) == 0; }

extern "C" {
extern uint32_t g_AiFrameCounter_0075F71C;
extern uint8_t g_Unknown_0076F4BC;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern GraphArea_t* g_GraphAreas_006DE104;

int32_t AIEntity_t_StopIfBeingExecuted_00423190(AIEntity_t* self);
void AIEntity_t_StopAllPerforming_00420990(AIEntity_t* self);
void AIEntity_t_UpdateHasProjectile_004206D0(AIEntity_t* self);
void AIEntity_t_OnTranquilised_00423110(AIEntity_t* self);

void AIEntityManager_t_SetAllowCombatForAll_0041F770(AIEntityManager_t* self, int32_t allow);
void AIEntityManager_t_OnExecutionEnd_007AB3B0(AIEntityManager_t* self);
word_t AIEntityManager_t_AddPlayer_00420050(AIEntityManager_t* self, const char* name);
void AIEntityManager_t_SetIdlePatrol_0041EEC0(AIEntityManager_t* self, const char* name, int32_t idleType, int32_t level,
                                              uint32_t waitMin, uint32_t waitMax, float radius);
void AIEntityManager_t_SetIdleAction_00426290(AIEntityManager_t* self, const char* name, int32_t action, int32_t level);
int32_t AIEntityManager_t_SetHuntFollowMode_007ABE10(AIEntityManager_t* self, const char* leader, const char* subpack,
                                                    int32_t followLeader, int32_t mode);

AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
int32_t cAI_IdentifierManager_t_AllocateSearchDetails_0042D370(cAI_IdentifierManager_t* self, const char* name);

// Both belong to the AI memory object 006E4AF4, which they do not use.
cAI_GoalDefinition_t* AllocGoalDefinition_0041C2E0();
void DeleteAIGoalDefinition_007AAEF0(cAI_GoalDefinition_t* goal);

void cAI_GoalDefinition_t_Init_007C6980(cAI_GoalDefinition_t* self);
void cAI_GoalDefinition_t_Destructor_0045EBF0(cAI_GoalDefinition_t* self);
const char* cAI_GoalDefinition_t_GetName_0045EC50(cAI_GoalDefinition_t* self);
void cAI_GoalDefinition_t_SetReversePath_007C6BE0(cAI_GoalDefinition_t* self, int32_t reverse);

void cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
uint32_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
uint32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t offset);
void cGEN_String_CtorText_00569A50(cGEN_String* self, const char* text);
void cGEN_String_Dtor_00569A10(cGEN_String* self);

uint8_t Graph_FindAreaByName_004150B0(const char* name);
void GraphArea_t_AddAreaId_0041ED50(GraphArea_t* self, int32_t areaId);
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CEntity* self);

void cAI_Manager_t_ClearPriorityRecord_0042F9B0(cAI_Manager_t* self, uint8_t index);
void cAI_Manager_t_ClearRecentPosition_0042FEA0(cAI_Manager_t* self, uint8_t index);
word_t cAI_Manager_t_ScriptForceActivate_0044BC30(cAI_Manager_t* self, const char* name);
word_t cAI_Manager_t_ScriptSetHunterHomeNode_0042EFB0(cAI_Manager_t* self, const char* name, const char* node,
                                                      const Vec3* direction);
}
// @abi 0x00423190 eax(ecx)
// @abi 0x00420990 void(ecx)
// @abi 0x004206D0 void(ecx)
// @abi 0x00423110 void(ecx)
// @abi 0x0041F770 void(ecx,s0)
// @abi 0x007AB3B0 void(ecx)
// @abi 0x00420050 eax(ecx,s0)
// @abi 0x0041EEC0 void(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x00426290 void(ecx,s0,s1,s2)
// @abi 0x007ABE10 eax(ecx,s0,s1,s2,s3)
// @abi 0x0042C190 eax(ecx,s0)
// @abi 0x0042D370 eax(ecx,s0)
// @abi 0x0041C2E0 eax()
// @abi 0x007AAEF0 void(s0)
// @abi 0x007C6980 void(ecx)
// @abi 0x0045EBF0 void(ecx)
// @abi 0x0045EC50 eax(ecx)
// @abi 0x007C6BE0 void(ecx,s0)
// @abi 0x00569A90 void(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AA0 eax()
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x00569A50 void(ecx,s0)
// @abi 0x00569A10 void(ecx)
// @abi 0x004150B0 al(s0)
// @abi 0x0041ED50 void(ecx,s0)
// @abi 0x004F8A00 eax(ecx)
// @abi 0x0042F9B0 void(ecx,s0:b)
// @abi 0x0042FEA0 void(ecx,s0:b)
// @abi 0x0044BC30 eax(ecx,s0)
// @abi 0x0042EFB0 eax(ecx,s0,s1,s2)

// ---- Executions, cutscenes and events from the game ----

// During an execution, stops the first entity found that is the one being executed.
// @fn 0x0042F6E0 void(ecx)
extern "C" void cAI_Manager_t_StopOneSpeaker_0042F6E0(cAI_Manager_t* self)
{
    if (!self->executionActive) {
        return;
    }
    AIEntityManager_t* manager = EntityManager(self);
    for (uint8_t i = 0; i < manager->entryCount; i++) {
        AIEntity_t* entity = manager->entries[i]->entity;
        if (entity && AIEntity_t_StopIfBeingExecuted_00423190(entity)) {
            break;
        }
    }
}

// A cutscene starts: nobody may fight until it is over.
// @fn 0x0041B0F0 void(ecx)
extern "C" void cAI_Manager_t_BeginCutscene_0041B0F0(cAI_Manager_t* self)
{
    AT(int32_t, self, 0x43C) = 1;  // cutscene active
    AT(int32_t, self, 0x440) = 0;  // cutscene ended
    AIEntityManager_t_SetAllowCombatForAll_0041F770(EntityManager(self), 0);
}

// Stops everything the entity's AI side is performing, if it has one.
// @fn 0x0048D3C0 void(s0)
extern "C" void cAI_Manager_t_StopEntityPerforming_0048D3C0(CEntity* entity)
{
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
    if (aiEntity) {
        AIEntity_t_StopAllPerforming_00420990(aiEntity);
    }
}

// The entity picked up or dropped something: its AI side checks again whether it has a projectile.
// @fn 0x007B3CA0 void(s0)
extern "C" void cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(CEntity* entity)
{
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
    if (aiEntity) {
        AIEntity_t_UpdateHasProjectile_004206D0(aiEntity);
    }
}

// Tells the entity's AI side that it was hit by a tranquiliser.
// @fn 0x007B3CF0 void(s0)
extern "C" void cAI_Manager_t_OnEntityTranquilised_007B3CF0(CEntity* entity)
{
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, entity);
    if (aiEntity) {
        AIEntity_t_OnTranquilised_00423110(aiEntity);
    }
}

// Where the nearest threat is, or null when none was recorded this frame.
// @fn 0x0042F7D0 eax(ecx)
extern "C" Vec3* cAI_Manager_t_GetNearestThreatPosition_0042F7D0(cAI_Manager_t* self)
{
    if (self->initialised && AT(uint32_t, self, 0x824) == g_AiFrameCounter_0075F71C) {
        return &self->nearestThreatPosition;
    }
    return nullptr;
}

// Whether the timer set by StartRecentPositionTimer is still running.
// @fn 0x007B3D30 eax(ecx)
extern "C" int32_t cAI_Manager_t_IsRecentPositionTimerActive_007B3D30(cAI_Manager_t* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t active = cGEN_Timer_t_HasPassed_00569AB0(self->recentPositionTimer) == 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return active;
}

// ---- Goal definitions ----

// Forgets all goals without freeing them.
// @fn 0x0042F830 void(ecx)
extern "C" void cAI_Manager_t_ClearGoalList_0042F830(cAI_Manager_t* self)
{
    for (int i = 0; i < MAX_GOALS; i++) {
        self->goals[i] = nullptr;
    }
    self->numGoals = 0;
}

// Frees all goals.
// @fn 0x0042F850 void(ecx)
extern "C" void cAI_Manager_t_FreeGoals_0042F850(cAI_Manager_t* self)
{
    for (uint8_t i = 0; i < self->numGoals; i++) {
        cAI_GoalDefinition_t* goal = (cAI_GoalDefinition_t*)self->goals[i];
        cAI_GoalDefinition_t_Destructor_0045EBF0(goal);
        DeleteAIGoalDefinition_007AAEF0(goal);
    }
    cAI_Manager_t_ClearGoalList_0042F830(self);
}

// Takes one goal out of the list, closes the gap and frees it. Does nothing if it is not there.
// @fn 0x007B3DB0 void(ecx,s0)
extern "C" void cAI_Manager_t_RemoveGoal_007B3DB0(cAI_Manager_t* self, cAI_GoalDefinition_t* goal)
{
    uint8_t index = 0;
    while ((cAI_GoalDefinition_t*)self->goals[index] != goal) {
        index++;
        if (index == MAX_GOALS) {
            return;
        }
    }
    for (uint8_t next = index + 1; next < self->numGoals; next++) {
        self->goals[index] = self->goals[next];
        index++;
    }
    self->goals[index] = nullptr;
    self->numGoals--;
    cAI_GoalDefinition_t_Destructor_0045EBF0(goal);
    DeleteAIGoalDefinition_007AAEF0(goal);
}

// The goal with this name (case matters), or null.
// @fn 0x007B3E50 eax(ecx,s0)
extern "C" cAI_GoalDefinition_t* cAI_Manager_t_FindGoal_007B3E50(cAI_Manager_t* self, const char* name)
{
    for (uint8_t i = 0; i < self->numGoals; i++) {
        cAI_GoalDefinition_t* goal = (cAI_GoalDefinition_t*)self->goals[i];
        if (strcmp(cAI_GoalDefinition_t_GetName_0045EC50(goal), name) == 0) {
            return (cAI_GoalDefinition_t*)self->goals[i];
        }
    }
    return nullptr;
}

// ---- Priority records ----

// Every 50 frames, drops the priority records that were not set again lately.
// Original bug: the previous frame number is cut to 8 bits before the comparison, so after
// frame 256 hardly any record counts as old. The count also goes down while it still limits
// the search, so a pass can end before it has seen every record.
// @fn 0x0042F9E0 void(ecx)
extern "C" void cAI_Manager_t_UpdatePriorityRecords_0042F9E0(cAI_Manager_t* self)
{
    uint32_t frame = g_AiFrameCounter_0075F71C;
    if (frame == 0 || frame % 50 != 0 || self->numPriorityRecords == 0) {
        return;
    }
    uint8_t previousFrame = (uint8_t)(frame - 1);
    uint8_t seen = 0;
    for (uint8_t i = 0; i < MAX_PRIORITY_RECORDS; i++) {
        if (seen >= self->numPriorityRecords) {
            break;
        }
        AIPriorityRecord* record = &PriorityRecords(self)[i];
        if (record->ownerId == 0) {
            continue;
        }
        seen++;
        if (record->frame < previousFrame) {
            cAI_Manager_t_ClearPriorityRecord_0042F9B0(self, i);
            self->numPriorityRecords--;
        }
    }
}

// ---- Search details ----

// Empties a set of search details; null is ignored.
// @fn 0x0042FA90 void(s0)
extern "C" void cAI_Manager_t_InitSearchDetails_0042FA90(AISearchDetails* details)
{
    if (!details) {
        return;
    }
    details->nameIndex = SEARCH_DETAILS_NONE;
    details->unk_4 = 0.0f;
    details->unk_8 = 0;
    details->unk_C = 0.0f;
    details->unk_10 = 0;
    details->unk_14 = 0;
    details->unk_18 = 0;
    details->unk_1C = 0;
}

// Sets up the search details called "default", used when a script gives none.
// @fn 0x0042FAC0 void(ecx)
extern "C" void cAI_Manager_t_SetDefaultSearchDetails_0042FAC0(cAI_Manager_t* self)
{
    AISearchDetails* details = DefaultSearchDetails(self);
    cAI_Manager_t_InitSearchDetails_0042FA90(details);

    char name[32] = "default";
    details->nameIndex = cAI_IdentifierManager_t_AllocateSearchDetails_0042D370(&g_AiIdentifierManager_006E5968, name);
    details->unk_4 = 35.0f;
    details->unk_C = 0.06f;
    details->unk_8 = 0;
    details->unk_10 = 85;
    details->unk_14 = 15;
    details->unk_18 = 10;
    details->unk_1C = 25;
}

// ---- Areas and hunters ----

// Links the area called `name` to the area with the given index. No name at all is fine (scripts
// may leave some out); an empty or unknown one fails. The manager itself is not used.
// @fn 0x007B3EE0 eax(s0:b,s1)
extern "C" int32_t cAI_Manager_t_LinkArea_007B3EE0(uint8_t area, const char* name)
{
    if (area == AREA_NONE) {
        return 0;
    }
    if (!name) {
        return 1;
    }
    if (IsEmpty(name)) {
        return 0;
    }
    uint8_t linkedArea = Graph_FindAreaByName_004150B0(name);
    if (linkedArea == AREA_NONE) {
        return 0;
    }
    GraphArea_t_AddAreaId_0041ED50(&g_GraphAreas_006DE104[area], linkedArea);
    return 1;
}

// Whether the hunter with this index holds a two-handed gun. The manager itself is not used.
// @fn 0x00418130 eax(s0:b)
extern "C" int32_t cAI_Manager_t_IsHunterHoldingTwoHandedGun_00418130(uint8_t hunterIndex)
{
    CEntity* hunter = g_AiIdentifierManager_006E5968.entities[hunterIndex + FIRST_HUNTER_ID];
    if (!hunter) {
        return 0;
    }
    return CPed_IsHoldingTwoHandedGun_004F8A00(hunter);
}

// ---- Help requests ----

// Index of the first request made by `ownerId`, looking from `start` on; 8 if there is none.
// @fn 0x0042FD40 al(ecx,s0,s1:b)
extern "C" uint8_t cAI_Manager_t_FindRequestByOwner_0042FD40(cAI_Manager_t* self, int32_t ownerId, uint8_t start)
{
    if (ownerId == 0) {
        return MAX_HELP_REQUESTS;
    }
    for (uint8_t i = start; i < self->numHelpRequests; i++) {
        if (HelpRequests(self)[i].ownerId == ownerId) {
            return i;
        }
    }
    return MAX_HELP_REQUESTS;
}

// Index of the request that `helperId` has taken on; 8 if there is none.
// @fn 0x0042FDA0 al(ecx,s0)
extern "C" uint8_t cAI_Manager_t_FindRequestByHelper_0042FDA0(cAI_Manager_t* self, int32_t helperId)
{
    if (helperId == 0) {
        return MAX_HELP_REQUESTS;
    }
    for (uint8_t i = 0; i < self->numHelpRequests; i++) {
        if (HelpRequests(self)[i].helperId == helperId) {
            return i;
        }
    }
    return MAX_HELP_REQUESTS;
}

// Marks an open request as claimed.
// @fn 0x0042FE00 void(ecx,s0:b)
extern "C" void cAI_Manager_t_SetRequestClaimed_0042FE00(cAI_Manager_t* self, uint8_t index)
{
    AIHelpRequest* request = &HelpRequests(self)[index];
    if (request->state == 0) {
        request->state = 1;
    }
}

// Withdraws `helperId` as candidate from every request that nobody has taken yet.
// @fn 0x0042FE30 void(ecx,s0)
extern "C" void cAI_Manager_t_ClearHelperCandidate_0042FE30(cAI_Manager_t* self, int32_t helperId)
{
    if (helperId == 0) {
        return;
    }
    for (uint8_t i = 0; i < self->numHelpRequests; i++) {
        AIHelpRequest* request = &HelpRequests(self)[i];
        if (request->helperId == 0 && request->candidateId == helperId) {
            request->candidateDistSq = 0.0f;
            request->candidateId = 0;
            request->candidateFrame = 0;
        }
    }
}

// ---- Recent positions ----

// Removes one recent position and moves the later ones up.
// @fn 0x0042FED0 void(ecx,s0:b)
extern "C" void cAI_Manager_t_RemoveRecentPosition_0042FED0(cAI_Manager_t* self, uint8_t index)
{
    AIRecentPosition* positions = RecentPositions(self);
    for (uint8_t next = index + 1; next < self->numRecentPositions; next++) {
        positions[index] = positions[next];
        index++;
    }
    cAI_Manager_t_ClearRecentPosition_0042FEA0(self, index);
    self->numRecentPositions--;
}

// Index of the newest recent position of type 0; 32 if there is none.
// @fn 0x0042FF60 al(ecx)
extern "C" uint8_t cAI_Manager_t_FindLastRecentPosition_0042FF60(cAI_Manager_t* self)
{
    for (int16_t i = (int16_t)(self->numRecentPositions - 1); i >= 0; i--) {
        if (RecentPositions(self)[i].type == 0) {
            return (uint8_t)i;
        }
    }
    return MAX_RECENT_POSITIONS;
}

// Starts the timer read by IsRecentPositionTimerActive.
// @fn 0x007B3F80 void(ecx)
extern "C" void cAI_Manager_t_StartRecentPositionTimer_007B3F80(cAI_Manager_t* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->recentPositionTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-4);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- Seen entities ----

// Forgets all seen entities.
// @fn 0x0042FFD0 void(ecx)
extern "C" void cAI_Manager_t_ClearSeenEntities_0042FFD0(cAI_Manager_t* self)
{
    for (int i = 0; i < MAX_SEEN_ENTITIES; i++) {
        AISeenEntity* seen = &SeenEntities(self)[i];
        seen->entity = nullptr;
        seen->position[3] = 0.0f;
        seen->position[2] = 0.0f;
        seen->position[1] = 0.0f;
        seen->position[0] = 0.0f;
    }
    self->numSeenEntities = 0;
}

// Index of the entity among the seen ones; 8 if it is not there.
// @fn 0x00430000 al(ecx,s0)
extern "C" uint8_t cAI_Manager_t_FindSeenEntity_00430000(cAI_Manager_t* self, CEntity* entity)
{
    for (uint8_t i = 0; i < self->numSeenEntities; i++) {
        if (SeenEntities(self)[i].entity == entity) {
            return i;
        }
    }
    return MAX_SEEN_ENTITIES;
}

// ---- End of an execution ----

// Once an execution is over, waits half a second and then puts the AI back to normal.
// @fn 0x007B4140 void(ecx)
extern "C" void cAI_Manager_t_UpdateExecutionEnd_007B4140(cAI_Manager_t* self)
{
    if (!self->executionActive || !AT(int32_t, self, 0x438) || !g_Unknown_0076F4BC) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (self->resumeCombatTime == 0) {
        self->resumeCombatTime = cGEN_Timer_t_GetTime_00569AA0() + EXECUTION_END_DELAY_MS;
    } else if (cGEN_Timer_t_HasPassed_00569AB0(self->resumeCombatTime)) {
        self->resumeCombatTime = 0;
        AIEntityManager_t_OnExecutionEnd_007AB3B0(EntityManager(self));
        self->executionActive = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- Script helpers ----

// Makes a new, empty goal definition. The argument (a source line number in the callers) is not
// used, and a failed allocation is not caught.
// @fn 0x00430260 eax(s0)
extern "C" cAI_GoalDefinition_t* CreateGoalDefinition_00430260(int32_t /*sourceLine*/)
{
    cAI_GoalDefinition_t* goal = AllocGoalDefinition_0041C2E0();
    cAI_GoalDefinition_t_Init_007C6980(goal);
    return goal;
}

// Scripts count levels the other way round than the AI does; 9 for anything unknown.
// @fn 0x00430280 eax(s0)
extern "C" int32_t ScriptLevelToAiLevel_00430280(int32_t scriptLevel)
{
    switch (scriptLevel) {
    case 0:
        return 4;
    case 1:
        return 3;
    case 2:
        return 2;
    case 3:
        return 1;
    case 4:
        return 0;
    default:
        return AI_LEVEL_NONE;
    }
}

// Sound levels are the same in scripts and AI; -1 for anything unknown.
// @fn 0x004302E0 eax(s0)
extern "C" int32_t ScriptSoundLevelToAi_004302E0(int32_t scriptLevel)
{
    switch (scriptLevel) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return -1;
    }
}

// Mode 0 or 1; anything else becomes 2.
// @fn 0x0048CB43 eax(s0)
extern "C" int32_t ClampToMode_0048CB43(int32_t mode)
{
    switch (mode) {
    case 0:
        return 0;
    case 1:
        return 1;
    default:
        return 2;
    }
}

// Left over from a debug message for levels that rely on hunters being set up automatically:
// the text is built and thrown away.
// @fn 0x0043ABA3 void(s0,s1)
extern "C" void CheckAutoSetupHunter_0043ABA3(void* hunter, word_t /*unused*/)
{
    if (AT(uint8_t, hunter, 0x1024)) {
        cGEN_String message;
        cGEN_String_CtorText_00569A50(
            &message, "AI auto setup of hunter has been required.  This must be an old level.");
        cGEN_String_Dtor_00569A10(&message);
    }
}

// ---- Script commands: 1 when done, -1 when refused ----

// Registers the player with the AI and activates it.
// @fn 0x004A4B30 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptAddPlayer_004A4B30(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_AddPlayer_00420050(EntityManager(self), name);
    cAI_Manager_t_ScriptForceActivate_0044BC30(self, name);
    return SCRIPT_OK;
}

// Sets whether a goal's path is followed backwards. An unknown goal name is not caught.
// @fn 0x00469FB0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptModifyGoalFlag_00469FB0(cAI_Manager_t* self, const char* goalName, int32_t reverse)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = cAI_Manager_t_FindGoal_007B3E50(self, goalName);
    cAI_GoalDefinition_t_SetReversePath_007C6BE0(goal, reverse);
    return SCRIPT_OK;
}

// Sets a goal's value C0. An unknown goal name is not caught.
// @fn 0x007B43F0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptModifyGoalC0_007B43F0(cAI_Manager_t* self, const char* goalName, int32_t value)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    cAI_Manager_t_FindGoal_007B3E50(self, goalName)->valueC0 = value;
    return SCRIPT_OK;
}

// Sets a goal's value C4. An unknown goal name is not caught.
// @fn 0x007B4450 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptModifyGoalC4_007B4450(cAI_Manager_t* self, const char* goalName, int32_t value)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    cAI_Manager_t_FindGoal_007B3E50(self, goalName)->valueC4 = value;
    return SCRIPT_OK;
}

// Removes a goal definition. An unknown name still counts as done.
// @fn 0x0048C890 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptRemoveGoalDefinition_0048C890(cAI_Manager_t* self, const char* goalName)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = cAI_Manager_t_FindGoal_007B3E50(self, goalName);
    if (goal) {
        cAI_Manager_t_RemoveGoal_007B3DB0(self, goal);
    }
    return SCRIPT_OK;
}

// Sets whether the hunters of one of a leader's subpacks follow the leader while hunting, and in
// which mode.
// @fn 0x007B44A0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptSetHuntFollowMode_007B44A0(cAI_Manager_t* self, const char* leader, const char* subpack,
                                                               int32_t followLeader, int32_t mode)
{
    if (IsEmpty(leader) || IsEmpty(subpack)) {
        return SCRIPT_FAILED;
    }
    int32_t clampedMode = ClampToMode_0048CB43(mode);
    return AIEntityManager_t_SetHuntFollowMode_007ABE10(EntityManager(self), leader, subpack, followLeader, clampedMode);
}

// Makes an entity wander within a radius while idle (idle type 0 only), waiting between `waitMin`
// and `waitMax` at each stop. A radius that is not above zero means none (-1).
// @fn 0x00431710 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAI_Manager_t_ScriptSetIdleRadius_00431710(cAI_Manager_t* self, const char* name, int32_t idleType,
                                                              int32_t scriptLevel, uint32_t waitMin, uint32_t waitMax,
                                                              float radius)
{
    if (IsEmpty(name) || idleType != 0) {
        return SCRIPT_FAILED;
    }
    int32_t level = ScriptLevelToAiLevel_00430280(scriptLevel);
    if (waitMin > waitMax) {
        return SCRIPT_FAILED;
    }
    if (radius <= 0.0f) {
        radius = -1.0f;
    }
    AIEntityManager_t_SetIdlePatrol_0041EEC0(EntityManager(self), name, 0, level, waitMin, waitMax, radius);
    return SCRIPT_OK;
}

// Gives an entity one of the idle actions 3 to 5.
// @fn 0x007B4850 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetIdleAction_007B4850(cAI_Manager_t* self, const char* name, int32_t action,
                                                              int32_t scriptLevel)
{
    if (IsEmpty(name) || action < 3 || action > 5) {
        return SCRIPT_FAILED;
    }
    int32_t level = ScriptLevelToAiLevel_00430280(scriptLevel);
    AIEntityManager_t_SetIdleAction_00426290(EntityManager(self), name, action, level);
    return SCRIPT_OK;
}

// Sets the node a hunter returns to, without a direction to face there.
// @fn 0x00402A80 eax(ecx,s0,s1)
extern "C" word_t cAI_Manager_t_ScriptSetHunterHomeNodeNoDirection_00402A80(cAI_Manager_t* self, const char* name,
                                                                            const char* node)
{
    return cAI_Manager_t_ScriptSetHunterHomeNode_0042EFB0(self, name, node, nullptr);
}
