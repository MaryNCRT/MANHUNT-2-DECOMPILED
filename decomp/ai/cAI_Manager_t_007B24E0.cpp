// cAI_BanterManager_t (singleton 006E5DC0): keeps hunters from chatting at the same spot or in the
// same pair too often. Then the cAI_Manager_t script commands for leaders, subpacks and enemies.
//
// A position or pair blocks new banter until its expiry time has passed.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/cAI_BanterManager_t.h"
#include "mh2/classes/cAI_BanterPair_t.h"
#include "mh2/classes/cAI_BanterPosition_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_BANTER_POSITIONS = 8,
    MAX_BANTER_PAIRS = 16,  // also "not found"

    BANTER_LONG_MS = 30000,
    BANTER_SHORT_MS = 2000,

    ENTITY_NONE = 0x30,
    SUBPACK_NONE = 0x21,
    MAX_SUBPACK_AREAS = 16,

    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,
};

// Speech purposes chosen here; the second of each pair is used when another hunter can hear it.
enum {
    COMMS_08 = 0x08,
    COMMS_08_TO_HUNTER = 0x3B,
    COMMS_11 = 0x11,
    COMMS_11_TO_HUNTER = 0x26,
};

// The areas one subpack may use; the entity manager has an array of these at CD.
struct AISubpackAreas {
    uint8_t areaIds[MAX_SUBPACK_AREAS];
    uint8_t count;
};
MH2_SIZE(AISubpackAreas, 0x11);

extern "C" {
extern CEntity* g_AiPeds_006E5A70[];         // by AI identifier
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI identifier
extern float g_BanterPositionRadiusSq_00686C78;

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AA0 eax()
word_t cGEN_Timer_t_GetTime_00569AA0();
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x00416420 eax(s0,s1,s2:b)
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
// @abi 0x004229C0 st0(ecx,s0)
float AIEntity_t_GetAngleToEntity_004229C0(AIEntity_t* self, int32_t otherId);

// @abi 0x0042D430 void(ecx,s0:b)
void cAI_BanterManager_t_ClearPosition_0042D430(cAI_BanterManager_t* self, uint8_t index);
// @abi 0x007B24B0 void(ecx,s0:b)
void cAI_BanterManager_t_RemovePosition_007B24B0(cAI_BanterManager_t* self, uint8_t index);
// @abi 0x0044B660 void(ecx,s0:b)
void cAI_BanterManager_t_ClearPair_0044B660(cAI_BanterManager_t* self, uint8_t index);
// @abi 0x0042D570 void(ecx)
void cAI_BanterManager_t_UpdatePairs_0042D570(cAI_BanterManager_t* self);
// @abi 0x0042D690 al(ecx,s0,s1)
uint8_t cAI_BanterManager_t_FindPair_0042D690(cAI_BanterManager_t* self, int32_t speakerId, int32_t listenerId);
// @abi 0x0042DAF0 eax(ecx,s0,s1)
AIEntity_t* cAI_BanterManager_t_FindNearbyHunter_0042DAF0(cAI_BanterManager_t* self, AIEntity_t* entity, int32_t rangeType);

// @abi 0x0041D890 al(ecx,s0)
uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name);
// @abi 0x007AB640 void(ecx,s0)
void AIEntityManager_t_RemoveEntity_007AB640(AIEntityManager_t* self, const char* name);
// @abi 0x004202A0 void(ecx,s0)
void AIEntityManager_t_AddEntityByName_004202A0(AIEntityManager_t* self, const char* name);
// @abi 0x007AB760 void(ecx,s0)
void AIEntityManager_t_SetEntityAsLeader_007AB760(AIEntityManager_t* self, const char* name);
// @abi 0x007AB7B0 eax(ecx,s0,s1)
int32_t AIEntityManager_t_AddSubpackForLeader_007AB7B0(AIEntityManager_t* self, const char* leaderName, const char* subpackName);
// @abi 0x007AB830 eax(ecx,s0,s1)
int32_t AIEntityManager_t_RemoveSubpackForLeader_007AB830(AIEntityManager_t* self, const char* leaderName, const char* subpackName);
// @abi 0x007AB8E0 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_SetSubordinate_007AB8E0(AIEntityManager_t* self, const char* leaderName, const char* subpackName, const char* hunterName);
// @abi 0x0040D900 eax(ecx,s0,s1)
int32_t AIEntityManager_t_RemoveSubordinate_0040D900(AIEntityManager_t* self, const char* leaderName, const char* hunterName);
// @abi 0x007ABA70 eax(ecx,s0,s1)
int32_t AIEntityManager_t_AddEnemy_007ABA70(AIEntityManager_t* self, const char* leaderName, const char* enemyName);
// @abi 0x007ABB10 eax(ecx,s0,s1)
int32_t AIEntityManager_t_RemoveEnemy_007ABB10(AIEntityManager_t* self, const char* leaderName, const char* enemyName);
// @abi 0x0041E240 eax(ecx,s0,s1)
int32_t AIEntityManager_t_AddPackMembersAsEnemies_0041E240(AIEntityManager_t* self, const char* leaderName, const char* otherLeaderName);
// @abi 0x00426AE0 eax(ecx,s0,s1)
int32_t AIEntityManager_t_RemoveAllGoalsForSubpack_00426AE0(AIEntityManager_t* self, const char* leaderName, const char* subpackName);
// @abi 0x00459730 eax(ecx,s0,s1)
int32_t AIEntityManager_t_DefineAreaForSubpack_00459730(AIEntityManager_t* self, const char* subpackName, const char* areaName);
// @abi 0x007AB9D0 eax(ecx,s0,s1)
int32_t AIEntityManager_t_RemoveAreaForSubpack_007AB9D0(AIEntityManager_t* self, const char* subpackName, const char* areaName);
// @abi 0x0041D440 eax(ecx,s0,s1)
int32_t AIEntityManager_t_CopySubpackAreas_0041D440(AIEntityManager_t* self, const char* fromSubpackName, const char* toSubpackName);
// @abi 0x007ABBE0 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_SetSubpackCombatType_007ABBE0(AIEntityManager_t* self, const char* leaderName, const char* subpackName, int32_t combatType);
// @abi 0x00469900 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_SetSubpackIgnoreBoundary_00469900(AIEntityManager_t* self, const char* leaderName, const char* subpackName, int32_t ignoreBoundary);
// @abi 0x0041E510 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_SetSubpackBoundaryDistance_0041E510(AIEntityManager_t* self, const char* leaderName, const char* subpackName, float distance);
// @abi 0x0044DAE0 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_IsInSubpack_0044DAE0(AIEntityManager_t* self, const char* leaderName, const char* subpackName, const char* entityName);
// @abi 0x00469DF0 eax(ecx,s0,s1)
int32_t AIEntityManager_t_GetNumInSubpack_00469DF0(AIEntityManager_t* self, const char* leaderName, const char* subpackName);
// @abi 0x007AC010 eax(ecx,s0,s1)
int32_t AIEntityManager_t_IsEnemyKnown_007AC010(AIEntityManager_t* self, const char* leaderName, const char* entityName);
// @abi 0x0041EB90 eax(ecx,s0)
int32_t AIEntityManager_t_IsIdle_0041EB90(AIEntityManager_t* self, const char* name);
// @abi 0x00449570 eax(ecx,s0)
int32_t AIEntityManager_t_IsEntityFlag100Set_00449570(AIEntityManager_t* self, const char* name);
// @abi 0x007AC2C0 eax(ecx,s0)
int32_t AIEntityManager_t_IsEntityFlag104Set_007AC2C0(AIEntityManager_t* self, const char* name);
// @abi 0x0041E820 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_IsEnemyInRange_0041E820(AIEntityManager_t* self, const char* name, const char* enemyName, float distance);
}

static inline cAI_BanterPosition_t* Positions(cAI_BanterManager_t* self) { return &AT(cAI_BanterPosition_t, self, 0x4); }
static inline cAI_BanterPair_t* Pairs(cAI_BanterManager_t* self) { return &AT(cAI_BanterPair_t, self, 0xA8); }
static inline AIEntityManager_t* EntityManager(cAI_Manager_t* self) { return (AIEntityManager_t*)self->entityManager; }
static inline bool IsEmpty(const char* text) { return strlen(text) == 0; }

// Where the entity's ped stands (in its clump's frame), null if it has no ped.
static const Vec4* PedPosition(const AIEntity_t* entity)
{
    CEntity* ped = g_AiPeds_006E5A70[entity->id];
    if (ped == nullptr) {
        return nullptr;
    }
    return &AT(const Vec4, *(uint8_t**)ped->clump, 0x70);
}

// ---- Banter ----

// Time until which a pair may not banter again: 30 seconds from now, or 2 for the short kind.
// @fn 0x007B24E0 eax(s0)
extern "C" uint32_t GetBanterExpiry_007B24E0(int32_t longDelay)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t now = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
    uint32_t expiry = now + (longDelay != 0 ? BANTER_LONG_MS : BANTER_SHORT_MS);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return expiry;
}

// Did this speaker talk to this listener recently?
// @fn 0x007B2580 eax(ecx,s0,s1)
extern "C" int32_t cAI_BanterManager_t_HavePairBantered_007B2580(cAI_BanterManager_t* self, int32_t speakerId, int32_t listenerId)
{
    cAI_BanterManager_t_UpdatePairs_0042D570(self);
    return cAI_BanterManager_t_FindPair_0042D690(self, speakerId, listenerId) != MAX_BANTER_PAIRS;
}

// Is the target within 75 degrees of where the entity looks?
// @fn 0x0042D760 eax(s0,s1)
extern "C" int32_t IsFacingEntity_0042D760(AIEntity_t* entity, AIEntity_t* target)
{
    if (entity == nullptr || target == nullptr) {
        return 0;
    }
    float angle = (float)fabs(AIEntity_t_GetAngleToEntity_004229C0(entity, target->id));
    if (angle > 75.0f) {
        return 0;
    }
    return 1;
}

// Meant to test whether something blocks the line between two entities, 1.5 above their positions.
// Original bug: both ends are the first entity's position, the second is only checked for null.
// @fn 0x0042D7A0 eax(s0,s1)
extern "C" int32_t IsLineBlocked_0042D7A0(AIEntity_t* entity, AIEntity_t* other)
{
    if (entity == nullptr || other == nullptr) {
        return 1;
    }
    const Vec4* position = PedPosition(entity);
    if (position == nullptr) {
        return 0;
    }
    Vec4 from = *position;
    from.y = (float)(from.y + 1.5);
    Vec4 to = *position;
    to.y = (float)(to.y + 1.5);
    return IsLineBlocked_00416420(&from, &to, false);
}

// Forgets all banter positions.
// @fn 0x0044B450 void(ecx)
extern "C" void cAI_BanterManager_t_ClearPositions_0044B450(cAI_BanterManager_t* self)
{
    for (uint8_t i = 0; i < MAX_BANTER_POSITIONS; i++) {
        cAI_BanterManager_t_ClearPosition_0042D430(self, i);
    }
    self->numPositions = 0;
}

// Drops the positions whose time is up.
// @fn 0x007B25D0 void(ecx)
extern "C" void cAI_BanterManager_t_UpdatePositions_007B25D0(cAI_BanterManager_t* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t now = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
    for (uint8_t i = 0; i < MAX_BANTER_POSITIONS; i++) {
        uint32_t expireTime = Positions(self)[i].expireTime;
        if (expireTime != 0 && expireTime <= now) {
            cAI_BanterManager_t_RemovePosition_007B24B0(self, i);
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// May somebody start talking here? Not when all slots are taken or an active position is too near.
// @fn 0x0042D970 eax(ecx,s0)
extern "C" int32_t cAI_BanterManager_t_IsPositionFree_0042D970(cAI_BanterManager_t* self, const Vec3* position)
{
    if (self->numPositions == 0) {
        return 1;
    }
    cAI_BanterManager_t_UpdatePositions_007B25D0(self);
    if (self->numPositions == MAX_BANTER_POSITIONS) {
        return 0;
    }
    if (self->numPositions == 0) {
        return 1;
    }
    uint8_t numChecked = 0;
    for (uint8_t i = 0; i < MAX_BANTER_POSITIONS && numChecked != self->numPositions; i++) {
        const cAI_BanterPosition_t* active = &Positions(self)[i];
        if (active->expireTime == 0) {
            continue;
        }
        numChecked++;
        double distanceSq = Vec3DistanceSquared_00415C60(position, &active->position);
        if (!(distanceSq > g_BanterPositionRadiusSq_00686C78)) {
            return 0;
        }
    }
    return 1;
}

// Makes a pair wait longer before it may banter again; never shortens the wait.
// @fn 0x0042DA30 void(ecx,s0:b,s1)
extern "C" void cAI_BanterManager_t_ExtendPair_0042DA30(cAI_BanterManager_t* self, uint8_t index, int32_t longDelay)
{
    if (self->numPairs == 0 || index >= self->numPairs) {
        return;
    }
    cAI_BanterPair_t* pair = &Pairs(self)[index];
    uint32_t oldExpiry = pair->expireTime;
    uint32_t newExpiry = GetBanterExpiry_007B24E0(longDelay);
    if (newExpiry > oldExpiry) {
        pair->expireTime = newExpiry;
    }
}

// Remembers that one entity talked to another. Ignored when the list is full.
// @fn 0x004CB910 void(ecx,s0,s1,s2)
extern "C" void cAI_BanterManager_t_AddPair_004CB910(cAI_BanterManager_t* self, int32_t speakerId, int32_t listenerId, int32_t longDelay)
{
    if (self->numPairs >= MAX_BANTER_PAIRS || speakerId == 0 || listenerId == 0) {
        return;
    }
    uint32_t expiry = GetBanterExpiry_007B24E0(longDelay);
    cAI_BanterPair_t* pair = &Pairs(self)[self->numPairs];
    pair->speakerId = speakerId;
    pair->listenerId = listenerId;
    pair->expireTime = expiry;
    AT(int32_t, pair, 0xC) = 0;  // expired
    self->numPairs++;
}

// Constructor. Leaves the expiry times and both counts alone; Reset clears those.
// @fn 0x0042DD20 eax(ecx)
extern "C" cAI_BanterManager_t* cAI_BanterManager_t_Construct_0042DD20(cAI_BanterManager_t* self)
{
    self->initialised = 0;
    for (int i = 0; i < MAX_BANTER_POSITIONS; i++) {
        AT(Vec4, &Positions(self)[i], 0) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    }
    for (int i = 0; i < MAX_BANTER_PAIRS; i++) {
        AT(int32_t, &Pairs(self)[i], 0xC) = 0;
    }
    self->initialised = 0;
    return self;
}

// Picks speech purpose 11, or 26 when another hunter is near. Returns 0 when the entity should not
// talk here.
// @fn 0x00445C50 eax(ecx,s0,s1)
extern "C" int32_t cAI_BanterManager_t_ChooseCommsPurpose26_00445C50(cAI_BanterManager_t* self, int32_t entityId, int32_t* purpose)
{
    *purpose = COMMS_11;
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity == nullptr) {
        return 0;
    }
    const Vec4* position = PedPosition(entity);
    if (position == nullptr || !cAI_BanterManager_t_IsPositionFree_0042D970(self, (const Vec3*)position)) {
        return 0;
    }
    if (cAI_BanterManager_t_FindNearbyHunter_0042DAF0(self, entity, 1) != nullptr) {
        *purpose = COMMS_11_TO_HUNTER;
    }
    return 1;
}

// The same with speech purposes 8 and 3B.
// @fn 0x007B29A0 eax(ecx,s0,s1)
extern "C" int32_t cAI_BanterManager_t_ChooseCommsPurpose3B_007B29A0(cAI_BanterManager_t* self, int32_t entityId, int32_t* purpose)
{
    *purpose = COMMS_08;
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity == nullptr) {
        return 0;
    }
    const Vec4* position = PedPosition(entity);
    if (position == nullptr || !cAI_BanterManager_t_IsPositionFree_0042D970(self, (const Vec3*)position)) {
        return 0;
    }
    if (cAI_BanterManager_t_FindNearbyHunter_0042DAF0(self, entity, 1) != nullptr) {
        *purpose = COMMS_08_TO_HUNTER;
    }
    return 1;
}

// Identifier of a hunter near enough to talk to, 0 if there is none or this is no place to talk.
// @fn 0x007B2A60 eax(ecx,s0)
extern "C" int32_t cAI_BanterManager_t_FindBanterPartnerId_007B2A60(cAI_BanterManager_t* self, int32_t entityId)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity == nullptr) {
        return 0;
    }
    const Vec4* position = PedPosition(entity);
    if (position == nullptr || !cAI_BanterManager_t_IsPositionFree_0042D970(self, (const Vec3*)position)) {
        return 0;
    }
    AIEntity_t* partner = cAI_BanterManager_t_FindNearbyHunter_0042DAF0(self, entity, 0);
    return partner != nullptr ? partner->id : 0;
}

// Forgets all positions and pairs.
// @fn 0x0042DFD0 void(ecx)
extern "C" void cAI_BanterManager_t_Reset_0042DFD0(cAI_BanterManager_t* self)
{
    cAI_BanterManager_t_ClearPositions_0044B450(self);
    for (uint8_t i = 0; i < MAX_BANTER_PAIRS; i++) {
        cAI_BanterManager_t_ClearPair_0044B660(self, i);
    }
    self->numPairs = 0;
}

// ---- cAI_Manager_t: entities and subpack areas ----

// Takes a game entity out of the AI, if the AI knows it by name.
// @fn 0x0042E080 void(ecx,s0)
extern "C" void cAI_Manager_t_RemoveEntityIfSet_0042E080(cAI_Manager_t* self, CEntity* entity)
{
    if (entity == nullptr) {
        return;
    }
    AIEntityManager_t* entities = EntityManager(self);
    const char* name = entity->name;
    if (AIEntityManager_t_FindIndexByName_0041D890(entities, name) != ENTITY_NONE) {
        AIEntityManager_t_RemoveEntity_007AB640(entities, name);
    }
}

// Copies the ids of the areas a subpack may use to areaIds (up to 16) and returns how many.
// @fn 0x0042E0A0 al(ecx,s0,s1)
extern "C" uint8_t cAI_Manager_t_GetSubpackAreas_0042E0A0(cAI_Manager_t* self, int32_t subpackId, uint8_t* areaIds)
{
    if (subpackId == SUBPACK_NONE || areaIds == nullptr) {
        return 0;
    }
    const AISubpackAreas* areas = &AT(AISubpackAreas, EntityManager(self), 0xCD + subpackId * sizeof(AISubpackAreas));
    uint8_t count = areas->count;
    for (uint8_t i = 0; i < count; i++) {
        areaIds[i] = areas->areaIds[i];
    }
    return count;
}

// ---- Script commands: -1 when a name is empty, else 1 or what the entity manager answers ----

// Script 14D: adds an entity to the AI.
// @fn 0x004CB5B0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptAddEntity_004CB5B0(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_AddEntityByName_004202A0(EntityManager(self), name);
    return SCRIPT_OK;
}

// Script 14E: takes an entity out of the AI.
// @fn 0x00490240 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptRemoveEntity_00490240(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_RemoveEntity_007AB640(EntityManager(self), name);
    return SCRIPT_OK;
}

// Script 14F: makes an entity a leader.
// @fn 0x007B2AF0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptSetEntityAsLeader_007B2AF0(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    AIEntityManager_t_SetEntityAsLeader_007AB760(EntityManager(self), name);
    return SCRIPT_OK;
}

// Script 150: gives a leader a new subpack.
// @fn 0x007B2B50 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptAddSubpackForLeader_007B2B50(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_AddSubpackForLeader_007AB7B0(EntityManager(self), leaderName, subpackName);
}

// Script 151: takes a subpack away from a leader.
// @fn 0x007B2BB0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptRemoveSubpackFromLeader_007B2BB0(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_RemoveSubpackForLeader_007AB830(EntityManager(self), leaderName, subpackName);
}

// Script 152: puts a hunter in one of a leader's subpacks.
// @fn 0x007B2C10 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptAddHunterToLeaderSubpack_007B2C10(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName, const char* hunterName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName) || IsEmpty(hunterName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetSubordinate_007AB8E0(EntityManager(self), leaderName, subpackName, hunterName);
}

// Script 153: takes a hunter away from a leader.
// @fn 0x007B2CA0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptRemoveHunterFromLeader_007B2CA0(cAI_Manager_t* self,
    const char* leaderName, const char* hunterName)
{
    if (IsEmpty(leaderName) || IsEmpty(hunterName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_RemoveSubordinate_0040D900(EntityManager(self), leaderName, hunterName);
}

// Script 154: makes an entity an enemy of a leader's pack.
// @fn 0x007B2D10 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptAddLeaderEnemy_007B2D10(cAI_Manager_t* self,
    const char* leaderName, const char* enemyName)
{
    if (IsEmpty(leaderName) || IsEmpty(enemyName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_AddEnemy_007ABA70(EntityManager(self), leaderName, enemyName);
}

// Script 155: the entity is no longer an enemy of the leader's pack.
// @fn 0x007B2D80 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptRemoveLeaderEnemy_007B2D80(cAI_Manager_t* self,
    const char* leaderName, const char* enemyName)
{
    if (IsEmpty(leaderName) || IsEmpty(enemyName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_RemoveEnemy_007ABB10(EntityManager(self), leaderName, enemyName);
}

// Script 168: makes every member of another leader's pack an enemy of this leader.
// @fn 0x007B2DF0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptCopyLeaderEnemies_007B2DF0(cAI_Manager_t* self,
    const char* leaderName, const char* otherLeaderName)
{
    if (IsEmpty(leaderName) || IsEmpty(otherLeaderName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_AddPackMembersAsEnemies_0041E240(EntityManager(self), leaderName, otherLeaderName);
}

// Script 19A: removes all goals of a leader's subpack.
// @fn 0x0042B890 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptRemoveAllGoalsFromSubpack_0042B890(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_RemoveAllGoalsForSubpack_00426AE0(EntityManager(self), leaderName, subpackName);
}

// Script 178: lets a subpack use an area.
// @fn 0x004684B0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptAddAreaToSubpack_004684B0(cAI_Manager_t* self,
    const char* subpackName, const char* areaName)
{
    if (IsEmpty(subpackName) || IsEmpty(areaName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_DefineAreaForSubpack_00459730(EntityManager(self), subpackName, areaName);
}

// Script 179: a subpack may no longer use an area.
// @fn 0x007B2E50 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptRemoveAreaFromSubpack_007B2E50(cAI_Manager_t* self,
    const char* subpackName, const char* areaName)
{
    if (IsEmpty(subpackName) || IsEmpty(areaName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_RemoveAreaForSubpack_007AB9D0(EntityManager(self), subpackName, areaName);
}

// Script 28B: adds the areas of the first subpack to those of the second.
// @fn 0x007B2EB0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptCopySubpackAreas_007B2EB0(cAI_Manager_t* self,
    const char* fromSubpackName, const char* toSubpackName)
{
    if (IsEmpty(fromSubpackName) || IsEmpty(toSubpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_CopySubpackAreas_0041D440(EntityManager(self), fromSubpackName, toSubpackName);
}

// Script 182: sets the combat type of a leader's subpack.
// @fn 0x007B2F10 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetSubpackCombatType_007B2F10(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName, int32_t combatType)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetSubpackCombatType_007ABBE0(EntityManager(self), leaderName, subpackName, combatType);
}

// Script 1D5: sets whether a leader's subpack ignores its boundary.
// @fn 0x0046E450 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetSubpackIgnoreBoundary_0046E450(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName, int32_t ignoreBoundary)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetSubpackIgnoreBoundary_00469900(EntityManager(self), leaderName, subpackName, ignoreBoundary);
}

// Script 253: sets the boundary distance of a leader's subpack.
// @fn 0x0042E5D0 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetSubpackBoundaryDistance_0042E5D0(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName, float distance)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetSubpackBoundaryDistance_0041E510(EntityManager(self), leaderName, subpackName, distance);
}

// Script 166: is the entity in this subpack of the leader?
// @fn 0x007B2F70 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptIsEntityInSubpack_007B2F70(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName, const char* entityName)
{
    if (IsEmpty(entityName) || IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsInSubpack_0044DAE0(EntityManager(self), leaderName, subpackName, entityName);
}

// Script 167: number of members in a leader's subpack; 0, not -1, when a name is empty.
// @fn 0x007B2FF0 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptGetNumberInSubpack_007B2FF0(cAI_Manager_t* self,
    const char* leaderName, const char* subpackName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return 0;
    }
    return AIEntityManager_t_GetNumInSubpack_00469DF0(EntityManager(self), leaderName, subpackName);
}

// Script 169: is the entity an enemy of the leader's pack?
// @fn 0x007B3060 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptIsEnemy_007B3060(cAI_Manager_t* self,
    const char* leaderName, const char* entityName)
{
    if (IsEmpty(leaderName) || IsEmpty(entityName)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsEnemyKnown_007AC010(EntityManager(self), leaderName, entityName);
}

// Script 16A: is the entity idle?
// @fn 0x007B30D0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptIsEntityIdleOrDead_007B30D0(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsIdle_0041EB90(EntityManager(self), name);
}

// Script 26F: is the entity's value at 100 set? Its meaning is not known (?).
// @fn 0x0045BF30 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptIsEntityFlag100Set_0045BF30(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsEntityFlag100Set_00449570(EntityManager(self), name);
}

// Script 2F1: is the entity's value at 104 set? Its meaning is not known (?).
// @fn 0x004D03F0 eax(ecx,s0)
extern "C" int32_t cAI_Manager_t_ScriptIsEntityFlag104Set_004D03F0(cAI_Manager_t* self, const char* name)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsEntityFlag104Set_007AC2C0(EntityManager(self), name);
}

// Script 16B: is the enemy this close to the entity? An empty enemy name (allowed) means any enemy.
// @fn 0x0042E800 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptIsEnemyInRange_0042E800(cAI_Manager_t* self,
    const char* name, const char* enemyName, float distance)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_IsEnemyInRange_0041E820(EntityManager(self), name, enemyName, distance);
}
