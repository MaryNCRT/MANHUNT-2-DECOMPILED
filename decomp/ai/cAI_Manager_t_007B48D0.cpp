// cAI_Manager_t (singleton 006E5F78), second part: help requests, recent and seen positions,
// gestures, and the script commands that make sounds and define goals.
//
// The manager keeps several small fixed arrays with a count next to each. Lookups return the
// array's capacity as "not found". Script commands return 1 when they worked and -1 when not,
// but the sound commands return 0 for an empty sound name.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_PRIORITY_RECORDS = 16,
    MAX_SEARCH_DETAILS = 8,
    MAX_HELP_REQUESTS = 8,
    MAX_RECENT_POSITIONS = 32,
    MAX_SEEN_ENTITIES = 8,
    MAX_NEARBY_ENTITIES = 20,

    FIRST_HUNTER_ID = 6,  // gestures are kept for AI identifiers from 6 on
    END_HUNTER_ID = 54,
    REQUEST_NO_INDEX = 0xFF,
    REQUEST_CANCELLED = 7,
    GESTURE_NONE = 8,
    GESTURE_ANIM_NONE = 0x820,
    RECENT_POSITION_SECONDS = 180,
    COLLECTABLE_CLASS_FLAGS = 0x1001,
    NEARBY_ENTITY_TYPE = 0x67,

    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,
};

// One at 304, array at 324, count at 424.
struct AISearchDetails {
    int32_t nameIndex;  // 9 = none
    float radius;
    int32_t unk_8[6];
};
MH2_SIZE(AISearchDetails, 0x20);

// Array at 448, by AI identifier minus 6.
struct AIGesture {
    uint8_t type;  // 8 = none
    uint8_t nextType;
    uint8_t unk_2[2];
    int32_t taskId;
    int32_t animId;  // 820 = none
    int32_t started;
    int32_t unk_10;
};
MH2_SIZE(AIGesture, 0x14);

// Array at 850, count at A10.
struct AIHelpRequest {
    int32_t ownerId;
    int32_t type;
    int32_t state;
    GraphNode_t* node;
    Vec4 position;
    int32_t active;    // cleared once the helper has taken the position
    int32_t helperId;  // who took the request
    int32_t unk_28;
    int32_t candidateId;
    float candidateDistSq;
    uint32_t candidateFrame;
};
MH2_SIZE(AIHelpRequest, 0x38);

// Array at A14, count at D14.
struct AIRecentPosition {
    int32_t type;
    uint32_t expiryTime;
    Vec4 position;
};
MH2_SIZE(AIRecentPosition, 0x18);

// Array at D1C, count at DBC.
struct AISeenEntity {
    CEntity* entity;
    Vec4 position;
};
MH2_SIZE(AISeenEntity, 0x14);

struct AIIdlePathNode {
    GraphNode_t* node;
    int32_t unk_4;
    Vec4 direction;  // x = 999.99 for none
    int32_t unk_18;
};
MH2_SIZE(AIIdlePathNode, 0x1C);

struct EntityNode {
    CEntity* entity;
    EntityNode* prev;
    EntityNode* next;
};

static inline AISearchDetails* DefaultSearchDetails(cAI_Manager_t* self) { return &AT(AISearchDetails, self, 0x304); }
static inline AISearchDetails* SearchDetails(cAI_Manager_t* self) { return &AT(AISearchDetails, self, 0x324); }
static inline AIGesture* Gestures(cAI_Manager_t* self) { return &AT(AIGesture, self, 0x448); }
static inline AIHelpRequest* HelpRequests(cAI_Manager_t* self) { return &AT(AIHelpRequest, self, 0x850); }
static inline AIRecentPosition* RecentPositions(cAI_Manager_t* self) { return &AT(AIRecentPosition, self, 0xA14); }
static inline AISeenEntity* SeenEntities(cAI_Manager_t* self) { return &AT(AISeenEntity, self, 0xD1C); }

static inline bool IsEmpty(const char* text) { return strlen(text) == 0; }

extern "C" {
extern uint32_t g_AiFrameCounter_0075F71C;
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI identifier
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI identifier
extern EntityNode* g_EntityListHead_00757628;
extern EntityNode* g_EntityListIter_00757630;
extern float g_RecentPositionMaxDistSq_00687208;   // 256 (16 units); farther ones never count as visible
extern float g_RecentPositionNearDistSq_0068720C;  // 25 (5 units); nearer ones always do

int32_t ScriptSoundLevelToAi_004302E0(int32_t scriptLevel);
int32_t CEntity_SwitchLinkedWaypoints_004E2310(CEntity* self, int32_t flags, const char* fromName);
word_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
int32_t CCollectable_GetType_00526960(CCollectable* self);
void AIEntity_t_SetGestureActive_00420830(AIEntity_t* self, int32_t active);
void AIEntityManager_t_OnEntityDied_007ABEE0(AIEntityManager_t* self, int32_t entityId);

GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
float Vec3DistanceSquared_00415C60(const Vec4* self, const Vec4* other);
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
void* Mem_Alloc_00580ED0(uint32_t size);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
uint32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);

void cAI_GoalDefinition_t_SetCommandPosition_007C6A10(cAI_GoalDefinition_t* self, const Vec4* position);
void cAI_GoalDefinition_t_SetName93_004154E0(cAI_GoalDefinition_t* self, const char* name);

int32_t cAI_Manager_t_ScriptTriggerSound_007B36EC(cAI_Manager_t* self, const char* soundName, CEntity* entity,
                                                  int32_t unique, int32_t showOnRadar);
void cAI_Manager_t_ClearPriorityRecord_0042F9B0(cAI_Manager_t* self, uint8_t index);
void cAI_Manager_t_InitSearchDetails_0042FA90(AISearchDetails* details);
void cAI_Manager_t_ClearGesture_0042FC40(cAI_Manager_t* self, uint8_t index);
int32_t cAI_Manager_t_ChooseGestureAnim_004322A0(cAI_Manager_t* self, uint8_t index, int32_t type);
void cAI_Manager_t_InitRequest_0042FD00(AIHelpRequest* request);
void cAI_Manager_t_RemoveRequest_00432950(cAI_Manager_t* self, uint8_t index);
uint8_t cAI_Manager_t_FindRequestByOwner_0042FD40(cAI_Manager_t* self, int32_t ownerId, uint8_t start);
uint8_t cAI_Manager_t_FindRequestByHelper_0042FDA0(cAI_Manager_t* self, int32_t helperId);
void cAI_Manager_t_ClearRecentPosition_0042FEA0(cAI_Manager_t* self, uint8_t index);
void cAI_Manager_t_RemoveRecentPosition_0042FED0(cAI_Manager_t* self, uint8_t index);
void cAI_Manager_t_ExpireRecentPositions_00432A60(cAI_Manager_t* self);
uint8_t cAI_Manager_t_FindSeenEntity_00430000(cAI_Manager_t* self, CEntity* entity);

void cAI_Manager_t_AddGoal_0042F890(cAI_Manager_t* self, cAI_GoalDefinition_t* goal);
int32_t cAI_Manager_t_DefineGoalGuard_00430B50(cAI_Manager_t* self, const char* goalName, int32_t level,
                                               const char* nodeName, float radius, float duration, int32_t memberCount,
                                               cAI_GoalDefinition_t** goal);
int32_t cAI_Manager_t_DefineGoalGoto_00430FF0(cAI_Manager_t* self, const char* goalName, const char* memberName,
                                              int32_t level, GraphNode_t* node, Vec4* direction, int32_t speed,
                                              int32_t reversePath, int32_t valueB8, const char* targetName,
                                              int32_t valueBC);
int32_t cAI_Manager_t_DefineGoalHide_00431280(cAI_Manager_t* self, const char* goalName, const char* memberName,
                                              int32_t level, const char* name30, int32_t memberCount, float radius,
                                              int32_t duration);
int32_t cAI_Manager_t_DefineGoalCoverSeek_004C9F50(cAI_Manager_t* self, const char* goalName, const char* memberName,
                                                   int32_t level, const char* name30, int32_t memberCount,
                                                   int32_t duration);
int32_t cAI_Manager_t_ScriptSetIdlePatrol_007B45F0(cAI_Manager_t* self, const char* name, int32_t idleType,
                                                   int32_t level, uint32_t minimum, uint32_t maximum,
                                                   const char* pathName, int32_t a7, int32_t a8);
}
// @abi 0x004302E0 eax(s0)
// @abi 0x004E2310 eax(ecx,s0,s1)
// @abi 0x00411442 eax(s0)
// @abi 0x00526960 eax(ecx)
// @abi 0x00420830 void(ecx,s0)
// @abi 0x007ABEE0 void(ecx,s0)
// @abi 0x004171E0 eax(s0)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x007C6A10 void(ecx,s0)
// @abi 0x004154E0 void(ecx,s0)
// @abi 0x007B36EC eax(ecx,s0,s1,s2,s3)
// @abi 0x0042F9B0 void(ecx,s0:b)
// @abi 0x0042FA90 void(s0)
// @abi 0x0042FC40 void(ecx,s0:b)
// @abi 0x004322A0 eax(ecx,s0:b,s1)
// @abi 0x0042FD00 void(s0)
// @abi 0x00432950 void(ecx,s0:b)
// @abi 0x0042FD40 al(ecx,s0,s1:b)
// @abi 0x0042FDA0 al(ecx,s0)
// @abi 0x0042FEA0 void(ecx,s0:b)
// @abi 0x0042FED0 void(ecx,s0:b)
// @abi 0x00432A60 void(ecx)
// @abi 0x00430000 al(ecx,s0)
// @abi 0x0042F890 void(ecx,s0)
// @abi 0x00430B50 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00430FF0 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9)
// @abi 0x00431280 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x004C9F50 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x007B45F0 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7)

// ---- Script commands: waypoints and sounds ----

// Script command: reconnects the two waypoints linked to an entity (a door, say) with new flags.
// The manager itself is not used. An unknown level gives 0, not the usual -1.
// @fn 0x007B48D0 eax(s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSwitchLinkedWaypoints_007B48D0(CEntity* entity, int32_t scriptLevel,
                                                                      const char* fromName)
{
    int32_t flags = ScriptSoundLevelToAi_004302E0(scriptLevel);
    if (flags == -1) {
        return 0;
    }
    return CEntity_SwitchLinkedWaypoints_004E2310(entity, flags, fromName);
}

// Script command: a "unique" sound that stays off the radar. The unique flag goes into the sound's
// record and must match for a sound to count as already made; what else it is for is unknown (?).
// @fn 0x004044C0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptTriggerSoundUniqueNoRadar_004044C0(cAI_Manager_t* self, const char* soundName,
                                                                          CEntity* entity)
{
    return cAI_Manager_t_ScriptTriggerSound_007B36EC(self, soundName, entity, 1, 0);
}

// Script command: a sound that stays off the radar.
// @fn 0x00415410 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptTriggerSoundNoRadar_00415410(cAI_Manager_t* self, const char* soundName,
                                                                    CEntity* entity)
{
    return cAI_Manager_t_ScriptTriggerSound_007B36EC(self, soundName, entity, 0, 0);
}

// Script command: a unique sound, shown on the radar.
// @fn 0x0042EA90 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptTriggerSoundUnique_0042EA90(cAI_Manager_t* self, const char* soundName,
                                                                   CEntity* entity)
{
    return cAI_Manager_t_ScriptTriggerSound_007B36EC(self, soundName, entity, 1, 1);
}

// Script command: a sound, shown on the radar.
// @fn 0x00402B80 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptTriggerSoundPlain_00402B80(cAI_Manager_t* self, const char* soundName,
                                                                  CEntity* entity)
{
    return cAI_Manager_t_ScriptTriggerSound_007B36EC(self, soundName, entity, 0, 1);
}

// ---- Search details ----

// The search details with this name index (0 = the default ones), or null.
// @fn 0x0042FB80 eax(ecx,s0)
extern "C" AISearchDetails* cAI_Manager_t_GetSearchDetails_0042FB80(cAI_Manager_t* self, int32_t nameIndex)
{
    if (nameIndex == 0) {
        return DefaultSearchDetails(self);
    }
    for (uint8_t i = 0; i < self->numSearchDetails; i++) {
        if (SearchDetails(self)[i].nameIndex == nameIndex) {
            return &SearchDetails(self)[i];
        }
    }
    return nullptr;
}

// ---- Gestures ----

// Stops the gesture of a hunter if it has started.
// @fn 0x00431C40 void(ecx,s0)
extern "C" void cAI_Manager_t_CancelGesture_00431C40(cAI_Manager_t* self, int32_t entityId)
{
    uint8_t index = (uint8_t)(entityId - FIRST_HUNTER_ID);
    if (!Gestures(self)[index].started) {
        return;
    }
    cAI_Manager_t_ClearGesture_0042FC40(self, index);
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return;
    }
    ped->scriptedAnimCallback = nullptr;
    AIEntity_t* aiEntity = g_AiEntities_006E5B74[entityId];
    if (aiEntity) {
        AIEntity_t_SetGestureActive_00420830(aiEntity, 0);
    }
}

// ---- Help requests ----

// Whether the request `helperId` has taken on is still active, that is, its position not taken yet.
// @fn 0x00453E20 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_GetHelpedRequestActive_00453E20(cAI_Manager_t* self, int32_t helperId)
{
    uint8_t index = cAI_Manager_t_FindRequestByHelper_0042FDA0(self, helperId);
    if (index == MAX_HELP_REQUESTS) {
        return 0;
    }
    return HelpRequests(self)[index].active;
}

// Tells a helper where to go for its request, which is no longer active after that. Returns 0,
// with nothing written, if there is no such request or its owner is gone.
// @fn 0x007B4B70 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_TakeRequestPosition_007B4B70(cAI_Manager_t* self, int32_t helperId,
                                                              GraphNode_t** node, Vec4** position)
{
    uint8_t index = cAI_Manager_t_FindRequestByHelper_0042FDA0(self, helperId);
    if (index == MAX_HELP_REQUESTS) {
        return 0;
    }
    AIHelpRequest* request = &HelpRequests(self)[index];
    if (request->ownerId == 0) {
        return 0;
    }
    *node = request->node;
    *position = &request->position;
    request->active = 0;
    return 1;
}

// The first request made by `ownerId`, looking from `start` on, and its index. Without one the
// result is null and the index FF.
// @fn 0x00463B30 eax(ecx,s0,s1:b,s2)
extern "C" AIHelpRequest* cAI_Manager_t_GetRequestByOwner_00463B30(cAI_Manager_t* self, int32_t ownerId, uint8_t start,
                                                                   uint8_t* foundIndex)
{
    *foundIndex = REQUEST_NO_INDEX;
    if (start >= MAX_HELP_REQUESTS) {
        return nullptr;
    }
    uint8_t index = cAI_Manager_t_FindRequestByOwner_0042FD40(self, ownerId, start);
    if (index == MAX_HELP_REQUESTS) {
        return nullptr;
    }
    *foundIndex = index;
    return &HelpRequests(self)[index];
}

// The request that `helperId` has taken on, or null.
// @fn 0x00453A90 eax(ecx,s0)
extern "C" AIHelpRequest* cAI_Manager_t_GetRequestByHelper_00453A90(cAI_Manager_t* self, int32_t helperId)
{
    uint8_t index = cAI_Manager_t_FindRequestByHelper_0042FDA0(self, helperId);
    if (index == MAX_HELP_REQUESTS) {
        return nullptr;
    }
    return &HelpRequests(self)[index];
}

// ---- Seen entities ----

// Whether a position is less than 2 units from where the entity was last seen.
// @fn 0x004321C0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_IsEntityNearSeenPosition_004321C0(cAI_Manager_t* self, CEntity* entity,
                                                                   const Vec4* position)
{
    if (!entity || !position) {
        return 0;
    }
    uint8_t index = cAI_Manager_t_FindSeenEntity_00430000(self, entity);
    if (index == MAX_SEEN_ENTITIES) {
        return 0;
    }
    return Vec3DistanceSquared_00415C60(position, &SeenEntities(self)[index].position) < 4.0f;
}

// ---- Resetting the arrays ----

// Empties all priority records.
// @fn 0x00432210 void(ecx)
extern "C" void cAI_Manager_t_ClearPriorityRecords_00432210(cAI_Manager_t* self)
{
    for (uint8_t i = 0; i < MAX_PRIORITY_RECORDS; i++) {
        cAI_Manager_t_ClearPriorityRecord_0042F9B0(self, i);
    }
    self->numPriorityRecords = 0;
}

// Empties all search details, the default ones too.
// @fn 0x00432240 void(ecx)
extern "C" void cAI_Manager_t_ResetSearchDetails_00432240(cAI_Manager_t* self)
{
    for (int i = 0; i < MAX_SEARCH_DETAILS; i++) {
        cAI_Manager_t_InitSearchDetails_0042FA90(&SearchDetails(self)[i]);
    }
    self->numSearchDetails = 0;
    cAI_Manager_t_InitSearchDetails_0042FA90(DefaultSearchDetails(self));
}

// Clears the gestures of all hunters.
// @fn 0x00468130 void(ecx)
extern "C" void cAI_Manager_t_ClearGestures_00468130(cAI_Manager_t* self)
{
    for (int id = FIRST_HUNTER_ID; id < END_HUNTER_ID; id++) {
        cAI_Manager_t_ClearGesture_0042FC40(self, (uint8_t)(id - FIRST_HUNTER_ID));
    }
}

// Empties all help requests.
// @fn 0x007B4BD0 void(ecx)
extern "C" void cAI_Manager_t_InitRequests_007B4BD0(cAI_Manager_t* self)
{
    for (int i = 0; i < MAX_HELP_REQUESTS; i++) {
        cAI_Manager_t_InitRequest_0042FD00(&HelpRequests(self)[i]);
    }
    self->numHelpRequests = 0;
}

// Forgets all recent positions and stops their timer.
// @fn 0x0045B3A0 void(ecx)
extern "C" void cAI_Manager_t_ClearRecentPositions_0045B3A0(cAI_Manager_t* self)
{
    for (uint8_t i = 0; i < MAX_RECENT_POSITIONS; i++) {
        cAI_Manager_t_ClearRecentPosition_0042FEA0(self, i);
    }
    self->numRecentPositions = 0;
    self->recentPositionTimer = 0;
}

// ---- Recent positions ----

// Remembers a position for three minutes. A full list loses its oldest entry.
// @fn 0x00432B70 void(ecx,s0,s1)
extern "C" void cAI_Manager_t_AddRecentPosition_00432B70(cAI_Manager_t* self, int32_t type, const Vec4* position)
{
    cAI_Manager_t_ExpireRecentPositions_00432A60(self);
    if (self->numRecentPositions == MAX_RECENT_POSITIONS) {
        cAI_Manager_t_RemoveRecentPosition_0042FED0(self, 0);
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t expiryTime = cGEN_Timer_t_GetTimeFromNow_00569B70(RECENT_POSITION_SECONDS);
    AIRecentPosition* recent = &RecentPositions(self)[self->numRecentPositions];
    recent->type = type;
    recent->expiryTime = expiryTime;
    recent->position = *position;
    self->numRecentPositions++;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Whether a recent position can be seen from `position`: never when far away, always when near,
// and in between if nothing blocks the line.
// @fn 0x00432C10 eax(ecx,s0:b,s1)
extern "C" int32_t cAI_Manager_t_IsRecentPositionVisible_00432C10(cAI_Manager_t* self, uint8_t index,
                                                                  const Vec4* position)
{
    const Vec4* recentPosition = &RecentPositions(self)[index].position;
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, position, recentPosition);
    float distSq = Vec3_LengthSquared_0060DA30(&delta);
    if (g_RecentPositionMaxDistSq_00687208 < distSq) {
        return 0;
    }
    if (g_RecentPositionNearDistSq_0068720C >= distSq) {
        return 1;
    }
    return IsLineBlocked_00416420(recentPosition, position, false) == 0;
}

// Whether a recent position of type 0 newer than the one at `index` can be seen from `position`.
// @fn 0x007B4C10 eax(ecx,s0:b,s1)
extern "C" int32_t cAI_Manager_t_HasLaterVisiblePosition_007B4C10(cAI_Manager_t* self, uint8_t index,
                                                                  const Vec4* position)
{
    for (uint8_t i = index + 1; i < self->numRecentPositions; i++) {
        if (RecentPositions(self)[i].type == 0 &&
            cAI_Manager_t_IsRecentPositionVisible_00432C10(self, i, position)) {
            return 1;
        }
    }
    return 0;
}

// Removes one seen entity and moves the later ones up.
// @fn 0x00432D20 void(ecx,s0:b)
extern "C" void cAI_Manager_t_RemoveSeenEntity_00432D20(cAI_Manager_t* self, uint8_t index)
{
    AISeenEntity* seen = SeenEntities(self);
    for (uint8_t next = index + 1; next < self->numSeenEntities; next++) {
        seen[index] = seen[next];
        index++;
    }
    seen[index].entity = nullptr;
    seen[index].position = {0.0f, 0.0f, 0.0f, 0.0f};
    self->numSeenEntities--;
}

// ---- Idle paths and removed entities ----

// Makes an empty idle path node with no direction; null if there is no memory.
// @fn 0x00432E00 eax()
extern "C" AIIdlePathNode* CreateIdlePathNode_00432E00()
{
    AIIdlePathNode* pathNode = (AIIdlePathNode*)Mem_Alloc_00580ED0(sizeof(AIIdlePathNode));
    if (!pathNode) {
        return nullptr;
    }
    pathNode->node = nullptr;
    pathNode->unk_4 = 0;
    pathNode->direction = {999.99f, 0.0f, 0.0f, 0.0f};
    pathNode->unk_18 = 1;
    return pathNode;
}

// An entity died or is being destroyed: takes it out of the AI and remembers where it was.
// @fn 0x004C69E0 void(ecx,s0)
extern "C" void cAI_Manager_t_OnEntityRemoved_004C69E0(cAI_Manager_t* self, CEntity* entity)
{
    if (!entity) {
        return;
    }
    int32_t entityId = (int32_t)CEntity_GetAiIdentifier_00411442(entity);
    if (entityId == 0) {
        return;
    }
    AIEntityManager_t_OnEntityDied_007ABEE0((AIEntityManager_t*)self->entityManager, entityId);
    Frame_t* frame = ((Clump_t*)entity->clump)->rootFrame;
    cAI_Manager_t_AddRecentPosition_00432B70(self, 0, (const Vec4*)frame->local.m[3]);
}

// ---- Script commands: goals ----

// Script command: a goal to guard a node.
// @fn 0x00432E90 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGuard_00432E90(cAI_Manager_t* self, const char* goalName,
                                                                int32_t level, const char* nodeName, float radius,
                                                                float duration, int32_t memberCount)
{
    cAI_GoalDefinition_t* goal = nullptr;
    int32_t result = cAI_Manager_t_DefineGoalGuard_00430B50(self, goalName, level, nodeName, radius, duration,
                                                            memberCount, &goal);
    if (result == SCRIPT_OK) {
        cAI_Manager_t_AddGoal_0042F890(self, goal);
    }
    return result;
}

// Script command: a goal to guard a node while looking at a position.
// @fn 0x00432EF0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGuardLookAt_00432EF0(cAI_Manager_t* self, const char* goalName,
                                                                      int32_t level, const char* nodeName,
                                                                      float radius, float duration,
                                                                      int32_t memberCount, const Vec4* lookAt)
{
    cAI_GoalDefinition_t* goal = nullptr;
    int32_t result = cAI_Manager_t_DefineGoalGuard_00430B50(self, goalName, level, nodeName, radius, duration,
                                                            memberCount, &goal);
    if (result == SCRIPT_OK) {
        cAI_GoalDefinition_t_SetCommandPosition_007C6A10(goal, lookAt);
        cAI_Manager_t_AddGoal_0042F890(self, goal);
    }
    return result;
}

// Script command: a goal to guard a node, with the name of an entity that goes with it.
// @fn 0x00432F60 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGuardAtEntity_00432F60(cAI_Manager_t* self, const char* goalName,
                                                                        int32_t level, const char* nodeName,
                                                                        float radius, float duration,
                                                                        int32_t memberCount, const char* entityName)
{
    if (IsEmpty(entityName)) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = nullptr;
    int32_t result = cAI_Manager_t_DefineGoalGuard_00430B50(self, goalName, level, nodeName, radius, duration,
                                                            memberCount, &goal);
    if (result == SCRIPT_OK) {
        cAI_GoalDefinition_t_SetName93_004154E0(goal, entityName);
        cAI_Manager_t_AddGoal_0042F890(self, goal);
    }
    return result;
}

// Script command: a goal to go to an entity.
// @fn 0x007B4CA0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGotoEntity_007B4CA0(cAI_Manager_t* self, const char* goalName,
                                                                     const char* memberName, int32_t level,
                                                                     const char* entityName, int32_t speed,
                                                                     int32_t reversePath, int32_t valueBC)
{
    if (IsEmpty(entityName)) {
        return SCRIPT_FAILED;
    }
    return cAI_Manager_t_DefineGoalGoto_00430FF0(self, goalName, memberName, level, nullptr, nullptr, speed,
                                                 reversePath, 0, entityName, valueBC);
}

// ScriptDefineGoalGotoEntity with the goal's value B8 set to 1.
// @fn 0x00433050 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalGotoEntityAlt_00433050(cAI_Manager_t* self, const char* goalName,
                                                                        const char* memberName, int32_t level,
                                                                        const char* entityName, int32_t speed,
                                                                        int32_t reversePath, int32_t valueBC)
{
    if (IsEmpty(entityName)) {
        return SCRIPT_FAILED;
    }
    return cAI_Manager_t_DefineGoalGoto_00430FF0(self, goalName, memberName, level, nullptr, nullptr, speed,
                                                 reversePath, 1, entityName, valueBC);
}

// Defines a goal to go to the node with this name; direction may be null.
// @fn 0x007B4D10 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" int32_t cAI_Manager_t_DefineGoalGotoNode_007B4D10(cAI_Manager_t* self, const char* goalName,
                                                             const char* memberName, int32_t level,
                                                             const char* nodeName, Vec4* direction, int32_t speed,
                                                             int32_t reversePath, int32_t valueB8, int32_t valueBC)
{
    if (IsEmpty(nodeName)) {
        return SCRIPT_FAILED;
    }
    GraphNode_t* node = Graph_FindNodeByName_004171E0(nodeName);
    if (!node) {
        return SCRIPT_FAILED;
    }
    return cAI_Manager_t_DefineGoalGoto_00430FF0(self, goalName, memberName, level, node, direction, speed,
                                                 reversePath, valueB8, nullptr, valueBC);
}

// Script command: a goal to hide for one named member.
// @fn 0x00433120 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalHideNamed_00433120(cAI_Manager_t* self, const char* goalName,
                                                                    const char* memberName, int32_t level,
                                                                    const char* name30, float radius,
                                                                    int32_t duration)
{
    if (IsEmpty(goalName) || IsEmpty(memberName)) {
        return SCRIPT_FAILED;
    }
    return cAI_Manager_t_DefineGoalHide_00431280(self, goalName, memberName, level, name30, 1, radius, duration);
}

// Script command: a goal to hide for any members, with a radius of 30.
// @fn 0x00433190 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalHide_00433190(cAI_Manager_t* self, const char* goalName,
                                                               int32_t level, const char* name30, int32_t memberCount)
{
    if (IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    char noMember[4] = "";
    return cAI_Manager_t_DefineGoalHide_00431280(self, goalName, noMember, level, name30, memberCount, 30.0f, 0);
}

// Script command: a goal to seek cover, with a duration of 0.
// @fn 0x00436C50 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalCoverSeek_00436C50(cAI_Manager_t* self, const char* goalName,
                                                                    const char* memberName, int32_t level,
                                                                    const char* name30, int32_t memberCount)
{
    return cAI_Manager_t_DefineGoalCoverSeek_004C9F50(self, goalName, memberName, level, name30, memberCount, 0);
}

// Script command: a goal to seek cover, with a duration of 1.
// @fn 0x00489350 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAI_Manager_t_ScriptDefineGoalCoverSeekAlt_00489350(cAI_Manager_t* self, const char* goalName,
                                                                       const char* memberName, int32_t level,
                                                                       const char* name30, int32_t memberCount)
{
    return cAI_Manager_t_DefineGoalCoverSeek_004C9F50(self, goalName, memberName, level, name30, memberCount, 1);
}

// Script command: ScriptSetIdlePatrol with its seventh argument left at 0.
// @fn 0x0041E4C0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" int32_t cAI_Manager_t_ScriptSetIdlePatrolDefault_0041E4C0(cAI_Manager_t* self, const char* name,
                                                                     int32_t idleType, int32_t level,
                                                                     uint32_t minimum, uint32_t maximum,
                                                                     const char* pathName, int32_t a8)
{
    return cAI_Manager_t_ScriptSetIdlePatrol_007B45F0(self, name, idleType, level, minimum, maximum, pathName, 0, a8);
}

// ---- Nearby entities ----

// Steps the game's global walk over all entities; null at the end.
static inline CEntity* NextEntity()
{
    EntityNode* node = g_EntityListIter_00757630;
    if (!node) {
        return nullptr;
    }
    g_EntityListIter_00757630 = node->next;
    return node->entity;
}

// Collects up to 20 collectables of type 67, but only once every scanInterval frames; in between
// the old list stays. Returns how many there are.
// @fn 0x00433340 al(ecx)
extern "C" int8_t cAI_Manager_t_CollectNearbyEntities_00433340(cAI_Manager_t* self)
{
    if (self->nextScanFrame <= g_AiFrameCounter_0075F71C) {
        g_EntityListIter_00757630 = g_EntityListHead_00757628;
        self->numNearbyEntities = 0;
        while (CEntity* entity = NextEntity()) {
            if ((entity->classFlags & COLLECTABLE_CLASS_FLAGS) == COLLECTABLE_CLASS_FLAGS &&
                CCollectable_GetType_00526960((CCollectable*)entity) == NEARBY_ENTITY_TYPE &&
                self->numNearbyEntities < MAX_NEARBY_ENTITIES) {
                self->nearbyEntities[self->numNearbyEntities] = entity;
                self->numNearbyEntities++;
            }
        }
        self->nextScanFrame = self->scanInterval + g_AiFrameCounter_0075F71C;
    }
    return self->numNearbyEntities;
}

// ---- Ending help requests ----

// Cancels all requests made by `ownerId`. Those nobody has taken are removed at once; the others
// go when their helper lets go of them.
// @fn 0x007B4F10 void(ecx,s0)
extern "C" void cAI_Manager_t_RemoveRequestsByOwner_007B4F10(cAI_Manager_t* self, int32_t ownerId)
{
    uint8_t index = cAI_Manager_t_FindRequestByOwner_0042FD40(self, ownerId, 0);
    while (index != MAX_HELP_REQUESTS) {
        AIHelpRequest* request = &HelpRequests(self)[index];
        bool isTaken = request->helperId != 0;
        request->ownerId = 0;
        request->state = REQUEST_CANCELLED;

        uint8_t start;
        if (isTaken) {
            start = index + 1;
        } else {
            cAI_Manager_t_RemoveRequest_00432950(self, index);
            start = 0;  // the later requests have moved up
        }
        index = cAI_Manager_t_FindRequestByOwner_0042FD40(self, ownerId, start);
    }
}

// `helperId` lets go of the request it has taken on, which is removed if it was cancelled.
// @fn 0x00433490 void(ecx,s0)
extern "C" void cAI_Manager_t_ReleaseRequestByHelper_00433490(cAI_Manager_t* self, int32_t helperId)
{
    uint8_t index = cAI_Manager_t_FindRequestByHelper_0042FDA0(self, helperId);
    if (index == MAX_HELP_REQUESTS) {
        return;
    }
    AIHelpRequest* request = &HelpRequests(self)[index];
    request->helperId = 0;
    if (request->state == REQUEST_CANCELLED) {
        cAI_Manager_t_RemoveRequest_00432950(self, index);
    }
}

// Whether `helperId` still has a request to help with. A cancelled one is removed.
// @fn 0x007B4FC0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_IsHelpRequestActive_007B4FC0(cAI_Manager_t* self, int32_t helperId)
{
    uint8_t index = cAI_Manager_t_FindRequestByHelper_0042FDA0(self, helperId);
    if (index == MAX_HELP_REQUESTS) {
        return 0;
    }
    if (HelpRequests(self)[index].state != REQUEST_CANCELLED) {
        return 1;
    }
    cAI_Manager_t_RemoveRequest_00432950(self, index);
    return 0;
}

// ---- Choosing gesture animations ----

// Goes on to the next gesture (or starts the first, when no animation was chosen yet) and chooses
// its animation. Returns 0 and clears the gesture when there is nothing left to play;
// `noAnimFound` tells whether that was for want of an animation for type 0.
// @fn 0x007B5040 eax(ecx,s0:b,s1)
extern "C" int32_t cAI_Manager_t_AdvanceGesture_007B5040(cAI_Manager_t* self, uint8_t index, int32_t* noAnimFound)
{
    AIGesture* gesture = &Gestures(self)[index];
    if (gesture->animId != GESTURE_ANIM_NONE) {
        gesture->type = gesture->nextType;
        gesture->nextType = GESTURE_NONE;
        gesture->started = 0;
    }
    *noAnimFound = 0;

    int32_t type = gesture->type;
    if (type == GESTURE_NONE) {
        cAI_Manager_t_ClearGesture_0042FC40(self, index);
        return 0;
    }
    int32_t animId = cAI_Manager_t_ChooseGestureAnim_004322A0(self, index, type);
    gesture->animId = animId;
    if (type == 0 && animId == GESTURE_ANIM_NONE) {
        *noAnimFound = 1;
        cAI_Manager_t_ClearGesture_0042FC40(self, index);
        return 0;
    }
    return 1;
}

// The animation of a hunter's gesture, chosen now if that has not been done; 820 if there is none.
// @fn 0x004A2E50 eax(ecx,s0:b,s1)
extern "C" int32_t cAI_Manager_t_GetGestureAnim_004A2E50(cAI_Manager_t* self, uint8_t index, int32_t* noAnimFound)
{
    AIGesture* gesture = &Gestures(self)[index];
    *noAnimFound = 0;
    if (gesture->animId == GESTURE_ANIM_NONE) {
        cAI_Manager_t_AdvanceGesture_007B5040(self, index, noAnimFound);
    }
    return gesture->animId;
}
