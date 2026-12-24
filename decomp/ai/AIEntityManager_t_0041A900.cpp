// AIEntityManager_t operations that take entity names from the level scripts, plus a few
// helpers around them: navigation graph directions, speech instruction lists, goals made from
// script parameters, and the idle routines of an entity.
//
// Script operations mostly return 1 when done and -1 when something was missing; the ones that
// answer a question return 0 or 1, and -1 when an entity involved is dead.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AICommsInstruction_t.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_CommsInstructions.h"
#include "mh2/classes/aAI_EntityInterface.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_PerformManager_t.h"

enum {
    SCRIPT_FAILED = -1,
    ENTITY_INDEX_NONE = 0x30,
    SUBPACK_NONE = 0x21,
    MAX_SUBPACK_AREAS = 16,
    MAX_PACK_MEMBERS = 32,
    CONTACT_LEVEL_NONE = 9,
    ANIM_PURPOSE_NONE = 0x22,

    // GraphConnection_t::Flags
    CONNECTION_WALKABLE = 1,

    // AICommsInstruction_t::type
    INSTRUCTION_ANIM = 0,
    INSTRUCTION_PHRASE = 1,
    INSTRUCTION_BEGIN_LOOP = 2,
    INSTRUCTION_END_LOOP = 3,
    INSTRUCTION_SAY_NAME = 4,
    INSTRUCTION_PHRASE_WITH_NAME = 5,

    // CItemPerception::flags
    ITEM_IS_GUN = 1,
    ITEM_IS_MELEE = 2,

    // aAI_EntityInterface::desiredWeaponKind
    WEAPON_KIND_MELEE = 0,
    WEAPON_KIND_FIREARM = 1,
    WEAPON_KIND_NONE = 4,

    // AiRoutine_t::type and weight
    ROUTINE_AREA = 4,
    ROUTINE_PATROL = 5,
    ROUTINE_NONE = 7,
    ROUTINE_WEIGHT_NEVER = 9,
};

// The areas one subpack may use; the manager has an array of these at +CD.
struct SubpackAreas {
    uint8_t areaIds[MAX_SUBPACK_AREAS];
    uint8_t count;
};
static_assert(sizeof(SubpackAreas) == 0x11, "SubpackAreas size");

struct cAI_GoalDefinition_t;

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern CPed* g_AiPeds_006E5A70[];          // game entity of each AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // AI side of each AI id
extern cAI_LeaderMemoryManager_t g_AiLeaderMemoryManager_006E6D80;
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t vt_CGunPerception_0063BDC8[];
extern uint8_t vt_CItemPerception_0063BDD0[];

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);

// ---- Vectors and the navigation graph ----
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x0041A380 eax(ecx,s0)
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
// @abi 0x00416420 eax(s0,s1,s2:b)
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);

// ---- Speech instructions ----
// Makes an empty AITaskParams_t.
// @abi 0x0042F149 eax()
word_t Sub_0042F149();
// @abi 0x0042AB30 void(ecx,s0)
void aAI_CommsInstructions_BuildAnimParams_0042AB30(aAI_CommsInstructions* self, AITaskParams_t* params);
// @abi 0x007AB090 void(ecx,s0)
void aAI_CommsInstructions_BuildPhraseParams_007AB090(aAI_CommsInstructions* self, AITaskParams_t* params);
// @abi 0x0041CD30 void(ecx)
void aAI_CommsInstructions_BeginLoop_0041CD30(aAI_CommsInstructions* self);
// @abi 0x007AB0E0 void(ecx,s0)
void aAI_CommsInstructions_EndLoop_007AB0E0(aAI_CommsInstructions* self, AISpeechRequest_t* request);
// @abi 0x007AB2B0 void(ecx,s0,s1)
void aAI_CommsInstructions_GetSayNameParams_007AB2B0(aAI_CommsInstructions* self, AITaskParams_t* params, AISpeechRequest_t* request);
// @abi 0x00434FC0 void(ecx,s0,s1)
void aAI_CommsInstructions_GetPhraseWithNameParams_00434FC0(aAI_CommsInstructions* self, AITaskParams_t* params, AISpeechRequest_t* request);

// ---- Inventory ----
// @abi 0x004A6330 void(ecx)
void CGunPerception_Clear_004A6330(CGunPerception* self);
// @abi 0x004A6950 void(ecx)
void CItemPerception_Clear_004A6950(CItemPerception* self);
// @abi 0x007D0960 void(ecx,s0)
void CItemPerception_SetItem_007D0960(CItemPerception* self, void* item);
// @abi 0x004A69A0 eax(ecx)
word_t CItemPerception_IsType10_004A69A0(CItemPerception* self);
// @abi 0x005725C0 eax(ecx,s0)
int32_t CInventory_FindNextWeaponSlot_005725C0(CInventory* self, int32_t slot);

// ---- Task parameters and goals ----
// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427510 eax(ecx)
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
// @abi 0x0044F330 eax(ecx)
void* AITaskParams_t_GetPath_0044F330(AITaskParams_t* self);
// @abi 0x00427C20 al(ecx)
uint8_t AITaskParams_t_GetAreaId_00427C20(AITaskParams_t* self);
// @abi 0x00427A00 eax(ecx)
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
// @abi 0x00427D30 eax(ecx)
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
// @abi 0x00427E50 st0(ecx)
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x004277C0 eax(ecx)
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);
// @abi 0x00427690 eax(ecx)
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
// @abi 0x00427870 eax(ecx)
int32_t AITaskParams_t_GetAnimPurpose_00427870(AITaskParams_t* self);
// @abi 0x00422913 void(ecx,s0)
void AITaskParams_t_PushAction_00422913(AITaskParams_t* self, void* action);
// Setter shared with CEScriptManager; on a goal it stores the node.
// @abi 0x005DF300 void(ecx,s0)
void CEScriptManager_SetOnHunterEnterArea_005DF300(void* self, word_t node);
// Setter shared with CEScriptManager; on a goal it stores the alert level.
// @abi 0x005DF350 void(ecx,s0)
void CEScriptManager_SetOnStartIgniting_005DF350(void* self, word_t alertLevel);
// @abi 0x0045EA20 void(ecx,s0)
void cAI_Goal_t_SetPosition_0045EA20(cAI_Goal_t* self, const Vec4* position);
// @abi 0x0045EA60 void(ecx,s0)
void cAI_Goal_t_SetPath_0045EA60(cAI_Goal_t* self, word_t path);
// @abi 0x0045EA80 void(ecx,s0:b)
void cAI_Goal_t_SetByte5C_0045EA80(cAI_Goal_t* self, uint8_t areaId);
// @abi 0x0046BAC0 eax(ecx)
word_t AiGoal_t_GetType_0046BAC0(cAI_Goal_t* self);
// @abi 0x0045EAA0 void(ecx,s0)
void cAI_Goal_t_SetDistance_0045EAA0(cAI_Goal_t* self, word_t distance);
// @abi 0x0045EAC0 void(ecx,s0)
void cAI_Goal_t_SetRadius_0045EAC0(cAI_Goal_t* self, float radius);
// @abi 0x0045EB00 void(ecx,s0)
void cAI_Goal_t_SetMoveMode_0045EB00(cAI_Goal_t* self, word_t moveMode);
// @abi 0x0045EAE0 void(ecx,s0)
void cAI_Goal_t_SetGuardFlag_0045EAE0(cAI_Goal_t* self, word_t guardFlag);
// Folded with the senses' function: clears the "active" word at +0.
// @abi 0x004265E6 void(ecx)
void AiSenses_t_ClearActive_004265E6(void* self);
// @abi 0x0046A3A0 void(s0)
void DeleteAIGoalData_0046A3A0(void* goal);

// ---- AIEntityManager_t and the identifier tables ----
// @abi 0x0041D890 al(ecx,s0)
uint8_t AIEntityManager_t_FindIndexByName_0041D890(AIEntityManager_t* self, const char* name);
// @abi 0x0041D8F0 al(ecx,s0)
uint8_t AIEntityManager_t_FindIndexById_0041D8F0(AIEntityManager_t* self, int32_t id);
// @abi 0x0041F8F0 eax(ecx,s0,s1)
cAI_Goal_t* AIEntityManager_t_CreateGoalFromScript_0041F8F0(AIEntityManager_t* self, cAI_GoalDefinition_t* definition, int32_t skipTarget);
// @abi 0x007B19A0 eax(ecx,s0)
int32_t cAI_IdentifierManager_t_FindSubpack_007B19A0(cAI_IdentifierManager_t* self, const char* name);
// @abi 0x00437F80 void(ecx,s0,s1)
void cAI_IdentifierManager_t_GetSubpackName_00437F80(cAI_IdentifierManager_t* self, int32_t subpack, char* out);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(cAI_LeaderMemoryManager_t* self, int32_t leaderId, int32_t enemyId, AIContactInfo_t* info);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);

// ---- AIEntity_t ----
// @abi 0x00423770 void(ecx)
void AIEntity_t_Reset_00423770(AIEntity_t* self);
// @abi 0x00420470 eax(ecx)
void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x004366B0 eax(ecx)
int32_t AIEntity_t_IsPedFlag800Set_004366B0(AIEntity_t* self);
// @abi 0x00420B00 void(ecx,s0,s1)
void AIEntity_t_RemoveGoalFromSubpack_00420B00(AIEntity_t* self, int32_t subpackId, cAI_Goal_t* goal);
// @abi 0x007AE2C0 void(ecx,s0,s1)
void AIEntity_t_AddSubordinate_007AE2C0(AIEntity_t* self, int32_t memberId, int32_t subpack);
// @abi 0x00420C20 al(ecx,s0)
uint8_t AIEntity_t_GetPackMembers_00420C20(AIEntity_t* self, int32_t* ids);
// @abi 0x00420BB0 eax(ecx,s0)
int32_t AIEntity_t_HasEnemy_00420BB0(AIEntity_t* self, int32_t enemyId);
// @abi 0x00420B90 void(ecx,s0)
void AIEntity_t_AddEnemy_00420B90(AIEntity_t* self, int32_t enemyId);
// @abi 0x00420B80 void(ecx,s0,s1,s2)
void AIEntity_t_SetSubpackHuntFollowMode_00420B80(AIEntity_t* self, int32_t subpackId, int32_t followLeader, int32_t followMode);
// @abi 0x00420BC0 eax(ecx,s0)
int32_t AIEntity_t_GetSubpackOfMember_00420BC0(AIEntity_t* self, int32_t memberId);
// Nonzero when the enemy (0 = any) is within the distance.
// @abi 0x0042F771 eax(ecx,s0,s1)
int32_t AIEntity_t_FindEnemyInRange_0042F771(AIEntity_t* self, int32_t enemyId, float distance);
// @abi 0x0046CE90 void(ecx,s0)
void AIEntity_t_PlaySpecificSpeech_0046CE90(AIEntity_t* self, int32_t index);
// @abi 0x00438800 void(ecx,s0)
void AIEntity_t_RemoveSpeechRequestById_00438800(AIEntity_t* self, int32_t requestId);

// ---- Speech requests ----
// @abi 0x00426330 eax(ecx)
word_t AISpeechRequest_t_GetPriority_00426330(AISpeechRequest_t* self);
// @abi 0x004179C6 eax(ecx)
AITaskParams_t* AISpeechRequest_t_GetParams_004179C6(AISpeechRequest_t* self);
// Folded getter of the word at +4: a request's id.
// @abi 0x0056A9C0 eax(ecx)
int32_t aGEN_Array_IsAllocated_0056A9C0(AISpeechRequest_t* self);
// @abi 0x007B8300 eax(ecx,s0)
int32_t cAI_PerformManager_t_ReleaseComms_007B8300(cAI_PerformManager_t* self, int32_t requestId);
// @abi 0x007B8360 eax(ecx,s0)
int32_t cAI_PerformManager_t_CancelPendingComms_007B8360(cAI_PerformManager_t* self, int32_t requestId);
// @abi 0x00453AF0 void(ecx,s0)
void cAI_PerformSequence_t_CancelTask_00453AF0(cAI_PerformSequence_t* self, int32_t taskId);

// ---- Idle routines ----
// @abi 0x007C6C40 eax(ecx,s0,s1:b,s2:w)
AiRoutine_t* AiRoutines_t_PickWeightedRoutine_007C6C40(AiRoutines_t* self, const uint8_t* indices, uint8_t count, uint16_t totalWeight);
// @abi 0x004387B0 eax(ecx)
AITaskParams_t* AiRoutines_t_CreateGotoCommand_004387B0(AiRoutines_t* self);
// @abi 0x00428B70 eax(ecx)
void* AiRoutines_t_GetNextAreaNode_00428B70(AiRoutines_t* self);
// @abi 0x00453D60 eax(ecx)
void* AiRoutines_t_GetNextPatrolNode_00453D60(AiRoutines_t* self);
}

// ---- Navigation graph ----

// Scales v to length 1, unless every component is practically zero.
static void NormalizeUnlessTiny(Vec3* v)
{
    const float tiny = 1e-5f;
    bool isTiny = fabs(v->x) <= tiny && fabs(v->y) <= tiny && fabs(v->z) <= tiny;
    if (!isTiny) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// Whether the connection that points most nearly in the given direction cannot be walked.
// (The original also copies a fourth component of the direction, which it never uses.)
// @fn 0x0041A900 eax(ecx,s0)
extern "C" int32_t GraphNode_t_IsDirectionBlocked_0041A900(GraphNode_t* self, const Vec3* direction)
{
    if (Vec3IsZero_0041A300(direction)) {
        return 0;
    }
    Vec3 wanted = *direction;
    NormalizeUnlessTiny(&wanted);

    int32_t blocked = 0;
    float bestDot = -2.0f;
    for (uint32_t i = 0; i < self->NumConnections; i++) {
        GraphConnection_t* connection = (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(self, i);
        Vec3 toNode;
        Vec3_Sub_0060D830(&toNode, &((GraphNode_t*)connection->Node)->Position, &self->Position);
        NormalizeUnlessTiny(&toNode);

        float dot = Vec3_Dot_0060D8E0(&toNode, &wanted);
        if (bestDot < dot) {
            bestDot = dot;
            connection = (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(self, i);
            blocked = (connection->Flags & CONNECTION_WALKABLE) == 0;
        }
    }
    return blocked;
}

// ---- aAI_CommsInstructions ----

// Runs the list from the cursor up to the next instruction that gives something to perform and
// returns its task parameters, or null at the end of the list.
// @fn 0x0041D000 eax(ecx,s0)
extern "C" AITaskParams_t* aAI_CommsInstructions_GetNextParams_0041D000(aAI_CommsInstructions* self, AISpeechRequest_t* request)
{
    while (self->cursor != self->numInstructions) {
        AITaskParams_t* params = nullptr;
        bool isLoopControl = false;
        switch (self->instructions[self->cursor]->type) {
        case INSTRUCTION_ANIM:
            params = (AITaskParams_t*)Sub_0042F149();
            aAI_CommsInstructions_BuildAnimParams_0042AB30(self, params);
            break;
        case INSTRUCTION_PHRASE:
            params = (AITaskParams_t*)Sub_0042F149();
            aAI_CommsInstructions_BuildPhraseParams_007AB090(self, params);
            break;
        case INSTRUCTION_BEGIN_LOOP:
            aAI_CommsInstructions_BeginLoop_0041CD30(self);
            isLoopControl = true;
            break;
        case INSTRUCTION_END_LOOP:
            aAI_CommsInstructions_EndLoop_007AB0E0(self, request);
            isLoopControl = true;
            break;
        case INSTRUCTION_SAY_NAME:
            params = (AITaskParams_t*)Sub_0042F149();
            aAI_CommsInstructions_GetSayNameParams_007AB2B0(self, params, request);
            break;
        case INSTRUCTION_PHRASE_WITH_NAME:
            params = (AITaskParams_t*)Sub_0042F149();
            aAI_CommsInstructions_GetPhraseWithNameParams_00434FC0(self, params, request);
            break;
        }
        self->cursor++;
        if (!isLoopControl) {
            return params;
        }
    }
    return nullptr;
}

// ---- aAI_EntityInterface ----

// Chooses the kind of weapon to want from what is in the inventory: melee if there is a melee
// weapon (other than item type 10), else a firearm if there is a gun, else none.
// @fn 0x0041D1A0 void(ecx)
extern "C" void aAI_EntityInterface_UpdateDesiredWeaponKind_0041D1A0(aAI_EntityInterface* self)
{
    CCharacter* character = CallThis<CCharacter*>(VFUNC(self, 0x18), self);
    CInventory* inventory = (CInventory*)character->inventory;
    if (!inventory) {
        return;
    }

    struct {
        CItemPerception item;
        CGunPerception gun;  // must follow: SetItem fills it in for guns
    } perception;
    perception.item.vtable = (void**)vt_CItemPerception_0063BDD0;
    perception.gun.vtable = (void**)vt_CGunPerception_0063BDC8;
    CGunPerception_Clear_004A6330(&perception.gun);
    CItemPerception_Clear_004A6950(&perception.item);

    bool hasMelee = false;
    bool hasGun = false;
    int32_t slot = -1;
    while (!(hasMelee && hasGun)) {
        slot = CInventory_FindNextWeaponSlot_005725C0(inventory, slot);
        if (slot == -1) {
            break;
        }
        CItemPerception_SetItem_007D0960(&perception.item, inventory->slots[slot]);
        if (!hasMelee && (perception.item.flags & ITEM_IS_MELEE) && !CItemPerception_IsType10_004A69A0(&perception.item)) {
            hasMelee = true;
        }
        if (perception.item.flags & ITEM_IS_GUN) {
            hasGun = true;
        }
    }

    if (hasMelee) {
        self->desiredWeaponKind = WEAPON_KIND_MELEE;
    } else {
        self->desiredWeaponKind = hasGun ? WEAPON_KIND_FIREARM : WEAPON_KIND_NONE;
    }
}

// ---- AIEntityManager_t ----

// Lets the second subpack use every area the first one may use. Fails when a name is unknown,
// both are the same subpack, or the second list is full.
// @fn 0x0041D440 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_CopySubpackAreas_0041D440(AIEntityManager_t* self, const char* fromName, const char* toName)
{
    int32_t fromId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, fromName);
    if (fromId == SUBPACK_NONE) {
        return SCRIPT_FAILED;
    }
    int32_t toId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, toName);
    if (toId == SUBPACK_NONE || fromId == toId) {
        return SCRIPT_FAILED;
    }

    SubpackAreas* lists = (SubpackAreas*)self->subpackAreas;
    const SubpackAreas* from = &lists[fromId];
    SubpackAreas* to = &lists[toId];
    uint8_t fromCount = from->count;
    for (uint8_t i = 0; i < fromCount; i++) {
        uint8_t areaId = from->areaIds[i];
        uint8_t slot = 0;
        while (slot < to->count && to->areaIds[slot] != areaId) {
            slot++;
        }
        if (slot < to->count) {
            continue;  // already there
        }
        if (to->count >= MAX_SUBPACK_AREAS) {
            return SCRIPT_FAILED;
        }
        to->areaIds[to->count] = areaId;
        to->count++;
    }
    return 1;
}

// Allocates and constructs an AIEntity_t; null when there is no memory.
// @fn 0x0041D920 eax()
extern "C" AIEntity_t* AIEntityManager_t_CreateAIEntity_0041D920()
{
    AIEntity_t* entity = (AIEntity_t*)Mem_Alloc_00580ED0(0x2AC);
    if (!entity) {
        return nullptr;
    }

    // The constructor (00424760), then Reset for the remaining defaults.
    entity->forcedActive = 0;
    entity->isActivated = 0;
    entity->pendingDeactivate = 0;
    AT(int32_t, entity, 0xA8) = 0;
    entity->shuttingDown = 0;
    entity->enemyReactPending = 0;
    entity->reactToEnemies = 0;
    entity->reactSpeechPlaying = 0;
    entity->isDead = 0;
    entity->diedByKill = 0;
    AT(int32_t, entity, 0xD8) = 0;
    entity->scriptWordDC = 0;
    entity->idleScripted = 0;
    entity->idleScriptedWeapon = 0;
    entity->allowCombat = 0;
    entity->keepAwake = 0;
    entity->enabled = 0;
    entity->value100 = 0;
    entity->onGuard = 0;
    entity->wasIncapacitated = 0;
    entity->isIncapacitated = 0;
    entity->surpriseActive = 0;
    entity->tranqReactionBlocked = 0;
    entity->gestureActive = 0;
    AT(int32_t, entity, 0x128) = 0;
    AT(float, entity, 0x144) = 0.0f;  // fourth component of the position
    entity->proximityPosition.z = 0.0f;
    entity->proximityPosition.y = 0.0f;
    entity->proximityPosition.x = 0.0f;
    entity->lowHealth = 0;
    entity->sightState = 0;
    AT(int32_t, entity, 0x1C8) = 0;
    entity->sightStateFlag = 0;
    entity->executionActive = 0;
    entity->turnPending = 0;
    entity->turnDone = 0;
    entity->beingExecuted = 0;
    entity->reactionRequested = 0;
    entity->flag1F4 = 0;
    entity->goalFlag204 = 0;
    entity->crouchOverride = 0;
    entity->goalFlag20C = 0;
    entity->weaponDrawnOverride = 0;
    entity->lowDetailVisible = 0;
    AT(int32_t, entity, 0x21C) = 0;
    entity->inEventIdle = 0;
    AT(int32_t, entity, 0x234) = 0;
    AT(int32_t, entity, 0x238) = 0;
    AT(int32_t, entity, 0x23C) = 0;
    entity->talkFlagA = 0;
    entity->talkFlagB = 0;
    entity->aimAnimActive = 0;
    AT(int32_t, entity, 0x24C) = 0;
    entity->useActActive = 0;
    entity->flag20Value = 0;
    entity->allowIdleAim = 0;
    entity->idleAimPlaying = 0;
    entity->idleAimBlocked = 0;
    entity->lookAtActive = 0;
    AT(int32_t, entity, 0x298) = 0;
    entity->active = 0;
    AIEntity_t_Reset_00423770(entity);
    return entity;
}

// Copies the parameters given by a script into a goal; some apply only to certain goal types.
// @fn 0x0041D9F0 void(s0,s1)
extern "C" void CopyParamsToGoal_0041D9F0(cAI_Goal_t* goal, AITaskParams_t* params)
{
    void* node = AITaskParams_t_GetNode_00427330(params);
    if (node) {
        CEScriptManager_SetOnHunterEnterArea_005DF300(goal, (word_t)node);
    }
    const Vec4* position = AITaskParams_t_GetPosition_00427510(params);
    if (position) {
        cAI_Goal_t_SetPosition_0045EA20(goal, position);
    }
    void* path = AITaskParams_t_GetPath_0044F330(params);
    if (path) {
        cAI_Goal_t_SetPath_0045EA60(goal, (word_t)path);
    }
    uint8_t areaId = AITaskParams_t_GetAreaId_00427C20(params);
    if (areaId != 0) {
        cAI_Goal_t_SetByte5C_0045EA80(goal, areaId);
    }
    int32_t alertLevel = AITaskParams_t_GetContactLevel_00427A00(params);
    if (alertLevel != CONTACT_LEVEL_NONE) {
        CEScriptManager_SetOnStartIgniting_005DF350(goal, alertLevel);
    }

    switch (AiGoal_t_GetType_0046BAC0(goal)) {
    case 0:
    case 4:
    case 6:
    case 10:
    case 13:
    case 14:
    case 15:
        cAI_Goal_t_SetDistance_0045EAA0(goal, AITaskParams_t_GetDuration_00427D30(params));
        break;
    }

    float radius = AITaskParams_t_GetRadius_00427E50(params);
    if (radius != 0.0f) {
        cAI_Goal_t_SetRadius_0045EAC0(goal, radius);
    }
    if (AiGoal_t_GetType_0046BAC0(goal) == 1) {
        cAI_Goal_t_SetMoveMode_0045EB00(goal, AITaskParams_t_GetMoveSpeedKind_004277C0(params));
    }
    word_t type = AiGoal_t_GetType_0046BAC0(goal);
    if (type == 0 || type == 4) {
        cAI_Goal_t_SetGuardFlag_0045EAE0(goal, AITaskParams_t_GetReversePath_00427690(params));
    }
}

// Removes the matching goal from one of a leader's subpacks; 1 when the leader is there and alive.
// @fn 0x007AB520 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_RemoveGoalForSubpack_007AB520(AIEntityManager_t* self, const char* leaderName,
                                                                   const char* subpackName, cAI_Goal_t* goal)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader || leader->isDead) {
        return 0;
    }
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    AIEntity_t_RemoveGoalFromSubpack_00420B00(leader, subpackId, goal);
    return 1;
}

// Puts an entity into one of a leader's subpacks. 0 when a name is unknown, -1 when one is dead.
// @fn 0x007AB8E0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_SetSubordinate_007AB8E0(AIEntityManager_t* self, const char* leaderName,
                                                             const char* subpackName, const char* subordinateName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;  // not checked for null, unlike below
    if (leader->isDead) {
        return SCRIPT_FAILED;
    }
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);

    index = AIEntityManager_t_FindIndexByName_0041D890(self, subordinateName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* subordinate = self->entries[index]->entity;
    if (!subordinate || subordinate->isDead) {
        return SCRIPT_FAILED;
    }
    AIEntity_t_AddSubordinate_007AE2C0(leader, subordinate->id, subpackId);
    return 1;
}

// Makes every member of the second leader's pack an enemy of the first leader. Stops with -1 at
// a dead member.
// @fn 0x0041E240 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_AddPackMembersAsEnemies_0041E240(AIEntityManager_t* self, const char* leaderName,
                                                                      const char* otherLeaderName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader || leader->isDead) {
        return SCRIPT_FAILED;
    }
    index = AIEntityManager_t_FindIndexByName_0041D890(self, otherLeaderName);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* otherLeader = self->entries[index]->entity;
    if (!otherLeader || otherLeader->isDead) {
        return SCRIPT_FAILED;
    }

    int32_t memberIds[MAX_PACK_MEMBERS];
    uint8_t memberCount = AIEntity_t_GetPackMembers_00420C20(otherLeader, memberIds);
    for (uint8_t i = 0; i < memberCount; i++) {
        int32_t memberId = memberIds[i];
        if (AIEntity_t_HasEnemy_00420BB0(leader, memberId)) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        if (member->isDead) {
            return SCRIPT_FAILED;
        }
        AIEntity_t_AddEnemy_00420B90(leader, memberId);
    }
    return 1;
}

// Sets how one of a leader's subpacks follows while hunting.
// @fn 0x007ABE10 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t AIEntityManager_t_SetHuntFollowMode_007ABE10(AIEntityManager_t* self, const char* leaderName,
                                                                const char* subpackName, int32_t followLeader,
                                                                int32_t followMode)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader || leader->isDead) {
        return SCRIPT_FAILED;
    }
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    AIEntity_t_SetSubpackHuntFollowMode_00420B80(leader, subpackId, followLeader, followMode);
    return 1;
}

// Whether an entity belongs to the named subpack of a leader; -1 when either is dead.
// @fn 0x0044DAE0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_IsInSubpack_0044DAE0(AIEntityManager_t* self, const char* leaderName,
                                                          const char* subpackName, const char* memberName)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader) {
        return 0;
    }
    if (leader->isDead) {
        return SCRIPT_FAILED;
    }
    int32_t subpackId = cAI_IdentifierManager_t_FindSubpack_007B19A0(&g_AiIdentifierManager_006E5968, subpackName);
    if (subpackId == SUBPACK_NONE) {
        return 0;
    }

    index = AIEntityManager_t_FindIndexByName_0041D890(self, memberName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* member = self->entries[index]->entity;
    if (!member) {
        return 0;
    }
    if (member->isDead) {
        return SCRIPT_FAILED;
    }
    if (member->id == 0) {
        return 0;
    }
    return AIEntity_t_GetSubpackOfMember_00420BC0(leader, member->id) == subpackId;
}

// Whether the named enemy, or any enemy when the name is empty, is within a distance of the
// entity; -1 when either is dead.
// @fn 0x0041E820 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_IsEnemyInRange_0041E820(AIEntityManager_t* self, const char* name,
                                                             const char* enemyName, float distance)
{
    size_t enemyNameLength = strlen(enemyName);
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* entity = self->entries[index]->entity;
    if (!entity) {
        return 0;
    }
    if (entity->isDead) {
        return SCRIPT_FAILED;
    }

    int32_t enemyId = 0;
    if (enemyNameLength != 0) {
        index = AIEntityManager_t_FindIndexByName_0041D890(self, enemyName);
        if (index == ENTITY_INDEX_NONE) {
            return 0;
        }
        AIEntity_t* enemy = self->entries[index]->entity;
        if (!enemy) {
            return 0;
        }
        if (enemy->isDead) {
            return SCRIPT_FAILED;
        }
        enemyId = enemy->id;
        if (enemyId == 0) {
            return 0;
        }
    }
    return AIEntity_t_FindEnemyInRange_0042F771(entity, enemyId, distance) != 0;
}

// Whether a leader sees an enemy at least at the given level; level 9 ("none") accepts any
// sighting. -1 when either is dead.
// @fn 0x004C3230 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_IsEnemySeenAtLevel_004C3230(AIEntityManager_t* self, const char* leaderName,
                                                                 const char* enemyName, int32_t level)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, leaderName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader) {
        return 0;
    }
    if (leader->isDead) {
        return SCRIPT_FAILED;
    }
    int32_t leaderId = leader->id;
    if (leaderId == 0) {
        return 0;
    }

    index = AIEntityManager_t_FindIndexByName_0041D890(self, enemyName);
    if (index == ENTITY_INDEX_NONE) {
        return 0;
    }
    AIEntity_t* enemy = self->entries[index]->entity;
    if (!enemy) {
        return 0;
    }
    if (enemy->isDead) {
        return SCRIPT_FAILED;
    }
    if (enemy->id == 0) {
        return 0;
    }

    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(&g_AiLeaderMemoryManager_006E6D80, leaderId, enemy->id,
                                                                            &g_AiContactInfo_006E4AFC);
    if (!info) {
        return 0;
    }
    int32_t sightLevel = info->sightLevel;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    if (sightLevel == CONTACT_LEVEL_NONE) {
        return 0;
    }
    if (level == CONTACT_LEVEL_NONE) {
        return 1;
    }
    return sightLevel >= level;
}

// Copies out the name of the subpack an entity is in. 0 when it or its leader is dead, -1 when
// something is missing.
// @fn 0x007AC180 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_GetSubpackNameOf_007AC180(AIEntityManager_t* self, char* out, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = self->entries[index]->entity;
    if (!entity) {
        return SCRIPT_FAILED;
    }
    if (entity->isDead) {
        return 0;
    }
    int32_t entityId = entity->id;
    if (entityId == 0) {
        return SCRIPT_FAILED;
    }

    index = AIEntityManager_t_FindIndexById_0041D8F0(self, entity->leaderId);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader) {
        return SCRIPT_FAILED;
    }
    if (leader->isDead) {
        return 0;
    }
    int32_t subpackId = AIEntity_t_GetSubpackOfMember_00420BC0(leader, entityId);
    cAI_IdentifierManager_t_GetSubpackName_00437F80(&g_AiIdentifierManager_006E5968, subpackId, out);
    return 1;
}

// Copies out the name of an entity's leader. 0 when either is dead, -1 when something is missing.
// @fn 0x0042A5C0 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_GetLeaderNameOf_0042A5C0(AIEntityManager_t* self, char* out, const char* name)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = self->entries[index]->entity;
    if (!entity) {
        return SCRIPT_FAILED;
    }
    if (entity->isDead) {
        return 0;
    }
    if (entity->id == 0) {
        return SCRIPT_FAILED;
    }

    index = AIEntityManager_t_FindIndexById_0041D8F0(self, entity->leaderId);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* leader = self->entries[index]->entity;
    if (!leader) {
        return SCRIPT_FAILED;
    }
    if (leader->isDead) {
        return 0;
    }
    CEntity* leaderEntity = (CEntity*)AIEntity_t_GetEntity_00420470(leader);
    const char* leaderName = (const char*)leaderEntity->name;
    do {
        *out++ = *leaderName;
    } while (*leaderName++ != '\0');
    return 1;
}

// Makes an entity say one of its level-specific lines.
// @fn 0x007AC690 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_PlaySpecificSpeech_007AC690(AIEntityManager_t* self, const char* name, int32_t speechIndex)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = self->entries[index]->entity;
    if (!entity || !cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, entity)) {
        return SCRIPT_FAILED;
    }
    AIEntity_t_PlaySpecificSpeech_0046CE90(entity, speechIndex);
    return 1;
}

// Whether any AI that is alive and able to act, other than the player and one excluded id, is
// closer to a position than the radius.
// @fn 0x0041F4E0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_IsAnyoneNearPosition_0041F4E0(AIEntityManager_t* self, int32_t excludedId,
                                                                   const Vec3* position, float radius)
{
    float radiusSquared = radius * radius;
    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t* entity = self->entries[i]->entity;
        if (!entity) {
            continue;
        }
        if (entity->id != 0 && IsPlayerIdentifier_0040FAA2(entity->id)) {
            continue;
        }
        if (entity->id == excludedId || entity->isIncapacitated || entity->isDead ||
            AIEntity_t_IsPedFlag800Set_004366B0(entity)) {
            continue;
        }
        if (Vec3DistanceSquared_00415C60(position, AIEntity_t_GetPosition_0041D3F0(entity)) < radiusSquared) {
            return 1;
        }
    }
    return 0;
}

// Sets or clears the 0x20 bit of the ped's flags at +308 (meaning unknown).
// @fn 0x004C3710 eax(ecx,s0,s1)
extern "C" int32_t AIEntityManager_t_SetPedFlags308Bit20_004C3710(AIEntityManager_t* self, const char* name, int32_t enable)
{
    uint8_t index = AIEntityManager_t_FindIndexByName_0041D890(self, name);
    if (index == ENTITY_INDEX_NONE) {
        return SCRIPT_FAILED;
    }
    AIEntity_t* entity = self->entries[index]->entity;
    if (!entity) {
        return SCRIPT_FAILED;
    }
    CPed* ped = g_AiPeds_006E5A70[entity->id];
    if (!ped) {
        return SCRIPT_FAILED;
    }
    if (enable) {
        ped->flags308 |= 0x20;
    } else {
        ped->flags308 &= ~0x20u;
    }
    return 1;
}

// Whether a position cannot be seen from another: farther away than the range, or with something
// in between (tested one unit above both). Also true when a position or the range is missing.
// @fn 0x0041FB00 eax(s0,s1,s2)
extern "C" int32_t IsPositionHiddenOrOutOfRange_0041FB00(const Vec4* position, const Vec4* viewer, float range)
{
    if (!position || !viewer || range == 0.0f) {
        return 1;
    }
    float distanceSquared = Vec3DistanceSquared_00415C60((const Vec3*)position, (const Vec3*)viewer);
    if ((float)((double)range * range) < distanceSquared) {
        return 1;
    }
    Vec4 raisedPosition = *position;
    raisedPosition.y += 1.0f;
    Vec4 raisedViewer = *viewer;
    raisedViewer.y += 1.0f;
    return IsLineBlocked_00416420(&raisedViewer, &raisedPosition, false);
}

// Removes from a leader's subpack the goal that matches a script's definition: builds such a goal
// and hands it over for the comparison. The new goal is freed only when that fails.
// @fn 0x007ACCF0 eax(ecx,s0,s1,s2)
extern "C" int32_t AIEntityManager_t_RemoveGoalFromDefinition_007ACCF0(AIEntityManager_t* self, const char* leaderName,
                                                                       const char* subpackName,
                                                                       cAI_GoalDefinition_t* definition)
{
    cAI_Goal_t* goal = AIEntityManager_t_CreateGoalFromScript_0041F8F0(self, definition, 1);
    if (AIEntityManager_t_RemoveGoalForSubpack_007AB520(self, leaderName, subpackName, goal)) {
        return 1;
    }
    AiSenses_t_ClearActive_004265E6(goal);
    DeleteAIGoalData_0046A3A0(goal);
    return SCRIPT_FAILED;
}

// ---- AIEntity_t ----

// Whether a speech request has one of the priorities that may be cancelled by animation purpose
// and its animation is for the given purpose.
static bool IsCancellableWithAnim(AISpeechRequest_t* request, int32_t animPurpose)
{
    word_t priority = AISpeechRequest_t_GetPriority_00426330(request);
    if (priority != 6 && priority != 0 && priority != 0xB && priority != 0xE) {
        return false;
    }
    return AITaskParams_t_GetAnimPurpose_00427870(AISpeechRequest_t_GetParams_004179C6(request)) == animPurpose;
}

// Cancels the speech whose animation has the given purpose: the one playing, else the pending one.
// @fn 0x00420A90 void(ecx,s0)
extern "C" void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose)
{
    if (animPurpose == ANIM_PURPOSE_NONE) {
        return;
    }

    // The rest is a function of the perform manager (00439740).
    cAI_PerformManager_t* perform = (cAI_PerformManager_t*)self->perform;
    AISpeechRequest_t* current = (AISpeechRequest_t*)perform->currentComms;
    if (current && IsCancellableWithAnim(current, animPurpose)) {
        int32_t requestId = aGEN_Array_IsAllocated_0056A9C0((AISpeechRequest_t*)perform->currentComms);
        if (cAI_PerformManager_t_ReleaseComms_007B8300(perform, requestId)) {
            cAI_PerformSequence_t_CancelTask_00453AF0(perform->sequences[1], requestId);
            AIEntity_t_RemoveSpeechRequestById_00438800(perform->owner, requestId);
        }
        return;
    }
    AISpeechRequest_t* pending = (AISpeechRequest_t*)perform->pendingComms;
    if (pending && IsCancellableWithAnim(pending, animPurpose)) {
        int32_t requestId = aGEN_Array_IsAllocated_0056A9C0((AISpeechRequest_t*)perform->pendingComms);
        cAI_PerformManager_t_CancelPendingComms_007B8360(perform, requestId);
    }
}

// The routines a weighted choice is made from, as indices into AiRoutines_t::routines.
struct RoutineCandidates {
    uint16_t totalWeight = 0;
    uint8_t count = 0;
    uint8_t indices[12];  // unset until added

    void Add(uint8_t index, const AiRoutine_t* routine)
    {
        indices[count++] = index;
        totalWeight += (uint8_t)routine->weight + 1;
    }
};

// Command to go and do the entity's next idle routine: one of its own chosen by weight, or a
// short wait when there is none or when it has a scripted idle weapon or is looking at something.
// Null when the entity has no routines.
// @fn 0x00420F00 eax(ecx)
extern "C" AITaskParams_t* AIEntity_t_CreateIdleRoutineCommand_00420F00(AIEntity_t* self)
{
    AiRoutines_t* routines = (AiRoutines_t*)self->idleModule;
    if (!routines) {
        return nullptr;
    }

    AiRoutine_t* shortWait = (AiRoutine_t*)routines->shortWaitRoutine;
    AIEntity_t* entity = (AIEntity_t*)routines->entity;
    if (entity->idleScriptedWeapon || entity->lookAtActive) {
        AITaskParams_t* command = AiRoutines_t_CreateGotoCommand_004387B0(routines);
        AITaskParams_t_PushAction_00422913(command, shortWait);
        return command;
    }

    RoutineCandidates candidates;
    for (uint8_t i = 0; i < routines->routineCount; i++) {
        const AiRoutine_t* routine = routines->routines[i];
        if (routine->type != ROUTINE_NONE && routine->weight != ROUTINE_WEIGHT_NEVER) {
            candidates.Add(i, routine);
        }
    }
    AiRoutine_t* chosen = AiRoutines_t_PickWeightedRoutine_007C6C40(routines, candidates.indices, candidates.count,
                                                                    candidates.totalWeight);
    if (!chosen) {
        chosen = shortWait;
    }
    AITaskParams_t* command = AiRoutines_t_CreateGotoCommand_004387B0(routines);
    AITaskParams_t_PushAction_00422913(command, chosen);
    if (chosen->type == ROUTINE_AREA) {
        chosen->node = AiRoutines_t_GetNextAreaNode_00428B70(routines);
    } else if (chosen->type == ROUTINE_PATROL) {
        chosen->node = AiRoutines_t_GetNextPatrolNode_00453D60(routines);
    }
    return command;
}

// Command for a random idle action, chosen by weight among the routines marked with flag10
// (when wantFlag10 is set) or with flagC. If the chosen one lacks flag10, a second action from
// the routines with the flag at +8 is added. Null when nothing fits.
// @fn 0x00420F60 eax(ecx,s0)
extern "C" AITaskParams_t* AIEntity_t_PickRandomIdleAction_00420F60(AIEntity_t* self, int32_t wantFlag10)
{
    AiRoutines_t* routines = (AiRoutines_t*)self->idleModule;
    if (!routines || routines->routineCount == 0) {
        return nullptr;
    }

    RoutineCandidates candidates;
    for (uint8_t i = 0; i < routines->routineCount; i++) {
        const AiRoutine_t* routine = routines->routines[i];
        int32_t fits = wantFlag10 ? routine->flag10 : routine->flagC;
        if (fits && routine->weight != ROUTINE_WEIGHT_NEVER) {
            candidates.Add(i, routine);
        }
    }
    AiRoutine_t* chosen = AiRoutines_t_PickWeightedRoutine_007C6C40(routines, candidates.indices, candidates.count,
                                                                    candidates.totalWeight);
    if (!chosen) {
        return nullptr;
    }
    AITaskParams_t* command = AiRoutines_t_CreateGotoCommand_004387B0(routines);
    AITaskParams_t_PushAction_00422913(command, chosen);

    if (!chosen->flag10) {
        RoutineCandidates followUps;
        for (uint8_t i = 0; i < routines->routineCount; i++) {
            const AiRoutine_t* routine = routines->routines[i];
            if (AT(int32_t, routine, 0x8) && routine->weight != ROUTINE_WEIGHT_NEVER) {
                followUps.Add(i, routine);
            }
        }
        AiRoutine_t* followUp = AiRoutines_t_PickWeightedRoutine_007C6C40(routines, followUps.indices, followUps.count,
                                                                          followUps.totalWeight);
        if (followUp) {
            AITaskParams_t_PushAction_00422913(command, followUp);
        }
    }
    return command;
}
