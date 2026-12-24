// Commands and timers of the combat controllers (aAI_ControllerCombat), a few queries of the base
// controller, the distances an objective is judged by, and the boundary and camp controllers.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AICombatSlot_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_ControllerBoundary.h"
#include "mh2/classes/cAI_ControllerCamp.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/classes/neo_PathSearch_ConfigDarkNodeSearch.h"

// MSVC 2005 std::vector and its checked iterator.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

// Working data of a path search (?): only its vectors are known.
struct PathSearchState {
    StdVector<StdVector<word_t>> paths;
    StdVector<word_t> vectors[3];  // the second holds the nodes of the path found
};

// An idle animation and how likely it is among the others of its set.
struct IdleAnimChoice {
    uint8_t anim;  // 1..19, see aAI_Controller_GetIdleAnimId_0043C500
    uint8_t weight;
};
struct IdleAnimSet {
    StdVector<IdleAnimChoice> choices;
    uint32_t totalWeight;
};

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern CAutoPed* g_VisionTargets_006EB01C[];  // the first is the player
extern float g_DarkLightThreshold_00693878;
extern float g_CombatRangeZonesSq_00687E68[5];  // squared outer distances of range zones 0..4
extern uint8_t vt_CGraphPath_0063BC8C[];

int32_t Random_00401000();
void _invalid_parameter_noinfo_00618954();
void DebugLines_Print_0053D8D0(uint32_t line, const char* format, ...);
void modAI_Delete_0041BE80(void* object);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
float Vec3_LengthSquared_0060DA30(const void* v);
void Vec3Normalise_0041A840(Vec3* self);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
uint32_t cGEN_Timer_t_GetTime_00569AA0();

const char* CPedBodyAnim_t_GetBodyAnimName_00489520(int32_t animId);
CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAllGroups);

void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void PtrList_t_Clear_00605A80(PtrList_t* self);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     void* request);
void CGraphPath_StepBackward_007A99E0(CGraphPath* self);
GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
void* ConfigDarkNodeSearch_Constructor_0043C5E0(neo_PathSearch_ConfigDarkNodeSearch* self);
void* Sub_00411CAC(void* self);
bool PathSearch_SearchFromNode_00588BB0(PathSearchState* self, GraphNode_t* from,
                                        neo_PathSearch_ConfigDarkNodeSearch* config);
void DestroySearchState_004CBC00(PathSearchState* self);
StdVectorIterator<word_t>* vector_end_007AA080(StdVector<word_t>* self, StdVectorIterator<word_t>* result);
StdVectorIterator<word_t>* VectorIteratorSubtract_007B9F00(const StdVectorIterator<word_t>* self,
                                                           StdVectorIterator<word_t>* result, int32_t count);
word_t* VectorIteratorDereference_00436010(const StdVectorIterator<word_t>* self);

word_t aAI_Controller_GetNoticeRangeType_0043BA00(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_CanNoticeEntity_0043CCB0(aAI_Controller* self, CAutoPed* ped, int32_t entityId,
                                                int32_t rangeType);
void aAI_Controller_SetNoticedEntityId_0043B9B0(aAI_Controller* self, uint8_t slot, word_t entityId);
int32_t aAI_Controller_GetIdleAnimId_0043C500(aAI_Controller* self);
word_t aAI_Controller_GetSlotFlag08_0043B690(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command,
                                          word_t commandId);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t slot, word_t state);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
void aAI_Controller_SpeakOnClassChange_0043C8D0(aAI_Controller* self);

AITaskParams_t* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, void* target, word_t a6);
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);

void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
void AIEntity_t_PlaySpeech_0043F980(AIEntity_t* self, int32_t speechType, int32_t priority);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);

word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_SetCombatState_0043DDB0(aAI_ControllerCombat* self, uint8_t slot, word_t state);
void aAI_ControllerCombat_SetAttackLatched_0043E330(aAI_ControllerCombat* self, uint8_t slot, word_t latched);
word_t aAI_ControllerCombat_IsAttackLatched_0043E350(aAI_ControllerCombat* self, uint8_t slot);
CAutoPed* aAI_ControllerCombat_GetTargetEntity_00425D4C(aAI_ControllerCombat* self);
void aAI_ControllerCombat_StartTimer3C_0048F540(aAI_ControllerCombat* self, uint8_t slot);
int32_t aAI_ControllerCombat_ConsumeTimer18_004C11D0(aAI_ControllerCombat* self, uint8_t slot);
int32_t aAI_ControllerCombat_ConsumeTimer2C_007BAAD0(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_UpdateTargetPosition_0043E820(aAI_ControllerCombat* self);
bool aAI_ControllerCombat_IsTargetBusy_007BAAA0(aAI_ControllerCombat* self);
bool aAI_ControllerCombat_IsTargetAbove_0043F530(aAI_ControllerCombat* self, CAutoPed* ped);
void aAI_ControllerCombat_InitCombatTimers_007BB890(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_UpdateGloat_004510D0(aAI_ControllerCombat* self);
uint8_t aAI_ControllerCombat_ShouldFaceTarget_0043F480(aAI_ControllerCombat* self);
int32_t aAI_ControllerCombat_UpdateOpeningWait_007BABE0(aAI_ControllerCombat* self);
int32_t aAI_ControllerCombat_UpdateLostTarget_007BB300(aAI_ControllerCombat* self);
void aAI_ControllerCombat_UpdateEntityMode_007BB070(aAI_ControllerCombat* self);
void aAI_ControllerCombat_UpdateTargetHitReport_0043EF50(aAI_ControllerCombat* self);

void aAI_Coordinator_Speak_007BBE20(void* self, int32_t entityId, int32_t animPurpose, int32_t secondAnimPurpose);
void aAI_Coordinator_ClearControllerEntry_004403D0(aAI_Coordinator* self, uint8_t entry);
Vec3* GetEntityPositionById_004406F0(int32_t entityId);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
void cAI_Manager_t_MarkPlayerSeenThisFrame_0042F7C0(void* self);
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* enemyIds);
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
uint8_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, int32_t* ids);

word_t cAI_ControllerBoundary_GetState_00441940(cAI_ControllerBoundary* self, uint8_t slot);
void cAI_ControllerBoundary_SetState_00441920(cAI_ControllerBoundary* self, uint8_t slot, word_t state);
word_t cAI_ControllerBoundary_GetSlotFlag0C_00441980(cAI_ControllerBoundary* self, uint8_t slot);
CAutoPed* cAI_ControllerBoundary_GetTargetIfInRange_00442070(cAI_ControllerBoundary* self, uint8_t slot);
int32_t cAI_ControllerCamp_GetState_00429AA2(cAI_ControllerCamp* self, uint8_t slot);
}
// @abi 0x00401000 eax()
// @abi 0x00618954 void()
// @abi 0x0053D8D0 void(s0,s1)
// @abi 0x0041BE80 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0041A840 void(ecx)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D5630 eax(ecx)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569AA0 eax()
// @abi 0x00489520 eax(s0)
// @abi 0x00432931 eax(s0,s1,s2:b)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x007A99E0 void(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0043C5E0 eax(ecx)
// @abi 0x00411CAC eax(ecx)
// @abi 0x00588BB0 al(ecx,s0,s1)
// @abi 0x004CBC00 void(ecx)
// @abi 0x007AA080 eax(ecx,s0)
// @abi 0x007B9F00 eax(ecx,s0,s1)
// @abi 0x00436010 eax(ecx)
// @abi 0x0043BA00 eax(ecx,s0:b)
// @abi 0x0043CCB0 eax(ecx,s0,s1,s2)
// @abi 0x0043B9B0 void(ecx,s0:b,s1)
// @abi 0x0043C500 eax(ecx)
// @abi 0x0043B690 eax(ecx,s0:b)
// @abi 0x0043B6E0 eax(ecx,s0:b)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043BB60 void(ecx)
// @abi 0x004458C0 void(ecx,s0:b,s1)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x0043C8D0 void(ecx)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x004273A0 void(ecx,s0)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x004275E0 void(ecx,s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x0043F980 void(ecx,s0,s1)
// @abi 0x00420570 eax(ecx)
// @abi 0x004204F0 eax(ecx)
// @abi 0x0043DDD0 eax(ecx,s0:b)
// @abi 0x0043DDB0 void(ecx,s0:b,s1)
// @abi 0x0043E330 void(ecx,s0:b,s1)
// @abi 0x0043E350 eax(ecx,s0:b)
// @abi 0x00425D4C eax(ecx)
// @abi 0x0048F540 void(ecx,s0:b)
// @abi 0x004C11D0 eax(ecx,s0:b)
// @abi 0x007BAAD0 eax(ecx,s0:b)
// @abi 0x0043E820 void(ecx)
// @abi 0x007BAAA0 al(ecx)
// @abi 0x0043F530 al(ecx,s0)
// @abi 0x007BB890 void(ecx,s0:b)
// @abi 0x004510D0 void(ecx)
// @abi 0x0043F480 al(ecx)
// @abi 0x007BABE0 eax(ecx)
// @abi 0x007BB300 eax(ecx)
// @abi 0x007BB070 void(ecx)
// @abi 0x0043EF50 void(ecx)
// @abi 0x007BBE20 void(ecx,s0,s1,s2)
// @abi 0x004403D0 void(ecx,s0:b)
// @abi 0x004406F0 eax(s0)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x0042F7C0 void(ecx)
// @abi 0x007B5560 al(ecx,s0,s1)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x00427130 void(ecx)
// @abi 0x004AF830 void(s0)
// @abi 0x0045E9A0 eax(ecx)
// @abi 0x00440F70 al(ecx,s0)
// @abi 0x00441940 eax(ecx,s0:b)
// @abi 0x00441920 void(ecx,s0:b,s1)
// @abi 0x00441980 eax(ecx,s0:b)
// @abi 0x00442070 eax(ecx,s0:b)
// @abi 0x00429AA2 eax(ecx,s0:b)

namespace {
const uint8_t kNumSlots = 16;
const int kNumNoticeRanges = 5;
const int kMaxIds = 32;
const int32_t kNoAnim = 0x820;
const uint32_t kPedClassMask = 0x1F;  // all set for hunters (?)
const uint32_t kNumControllerTypes = 0x1A;
const float kEyeHeight = 1.5f;

// AIControllerSlot_t::status
const word_t STATUS_RUNNING = 2;

// AICombatSlot_t::state
enum CombatState {
    COMBAT_HOLD_FACING = 6,
    COMBAT_FACE_TARGET = 8,
    COMBAT_WAIT_SHORT = 0xD,
};

// Command types for CreateCommand
enum CommandType {
    COMMAND_WAIT = 0,  // (?)
    COMMAND_HOLD_FACING = 7,
    COMMAND_FACE_TARGET = 0xB,
    COMMAND_ATTACK_TARGET = 0xD,
    COMMAND_CAMP = 0x13,
};

// Animation purposes of a speaker, and the sound that goes with it (?)
const int32_t kSpeakWithMelee = 0x16;
const int32_t kSpeakWithGun = 0x22;
const int32_t kPhraseTaunt = 0x16;
const int32_t kSoundTauntAbove = 0xA;
const int32_t kSoundTauntLevel = 0xB;
const int32_t kSoundTaunt = 0xC;

Vec3* PositionOf(const CAutoPed* ped)
{
    uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
    return &AT(Vec3, frame, 0x70);
}

// Where the entity's ped is; null when it has none.
Vec3* PositionOf(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? PositionOf(ped) : nullptr;
}

float DistanceBetween(const Vec3* a, const Vec3* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    return Vec3_Length_0060DA40(&delta);
}

float DistanceSquaredBetween(const Vec3* a, const Vec3* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    return Vec3_LengthSquared_0060DA30(&delta);
}

// The word called "pack" is the AI entity of the leader.
int32_t LeaderId(const void* leader)
{
    return ((const AIEntity_t*)leader)->id;
}

// Hands the command to the member being updated; returns the member's entity id.
int32_t QueueForCurrentMember(aAI_Controller* self, AITaskParams_t* command)
{
    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    return entityId;
}

PtrList_t* PathNodes(CGraphPath* path)
{
    return (PtrList_t*)path->Nodes;
}

GraphNode_t* CurrentPathNode(CGraphPath* path)
{
    PtrListNode_t* cursor = PathNodes(path)->cursor;
    return cursor ? (GraphNode_t*)cursor->data : nullptr;
}

void DestroyPath(CGraphPath* path)
{
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40((String_t*)&path->Name);
    PtrList_t_Clear_00605A80(PathNodes(path));
}

// The debug library's check that an iterator can be read or moved on.
void CheckIterator(const IdleAnimSet* set, const IdleAnimChoice* choice)
{
    if (choice >= set->choices.last) {
        _invalid_parameter_noinfo_00618954();
    }
}
}  // namespace

extern "C" float aAI_Objective_GetMinDistanceToGoal_004414C0(aAI_Objective* self);
extern "C" float aAI_Objective_GetEnemySeenDistance_004415D0(aAI_Objective* self, int32_t enemyId);
extern "C" void aAI_ControllerCombat_CommandFaceTarget_0043E5D0(aAI_ControllerCombat* self);
extern "C" void aAI_ControllerCombat_SpeakTaunt_007BB190(aAI_ControllerCombat* self, uint8_t slot);
extern "C" int32_t aAI_ControllerCombat_ConsumeTimer14_007BA050(aAI_ControllerCombat* self, uint8_t slot);

// ---- aAI_Controller ----

// Lets the member notice one of the enemies its leader knows: the first one it can see, by the
// chance of its notice range. Returns 1 when it noticed one.
// @fn 0x007B9DB2 eax(ecx,s0:b)
extern "C" int32_t aAI_Controller_UpdateNoticeOthers_007B9DB2(aAI_Controller* self, uint8_t slot)
{
    int32_t rangeType = (int32_t)aAI_Controller_GetNoticeRangeType_0043BA00(self, slot);
    if (rangeType >= kNumNoticeRanges) {
        return 0;
    }
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return 0;
    }

    int32_t enemyIds[kMaxIds];
    uint8_t numEnemies = cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80,
                                                                        LeaderId(self->pack), enemyIds);
    uint8_t chance = self->noticeRanges[rangeType].chance;
    for (uint8_t i = 0; i < numEnemies; i++) {
        int32_t enemyId = enemyIds[i];
        if (aAI_Controller_CanNoticeEntity_0043CCB0(self, ped, enemyId, rangeType) &&
            (uint32_t)Random_00401000() % 100 < chance) {
            aAI_Controller_SetNoticedEntityId_0043B9B0(self, slot, enemyId);
            return 1;
        }
    }
    return 0;
}

// Picks the next idle animation by weight and works out how long it plays. With onlyAnim4 set
// nothing but animation 4 can be picked. False when one is still chosen or none came up.
// @fn 0x0043D480 al(ecx,s0,s1:b)
extern "C" bool aAI_Controller_ChooseIdleAnim_0043D480(aAI_Controller* self, const IdleAnimSet* set, bool onlyAnim4)
{
    self->pickedAnimTime = -1.0f;
    int32_t roll = (int32_t)((uint32_t)Random_00401000() % set->totalWeight);
    if (self->idleAnim != 0) {
        return false;
    }
    const IdleAnimChoice* choice = set->choices.first;
    if (!choice || set->choices.last - choice == 0) {
        return false;
    }

    int32_t weightSum = 0;
    if (choice > set->choices.last) {
        _invalid_parameter_noinfo_00618954();
    }
    while (true) {
        const IdleAnimChoice* last = set->choices.last;
        if (set->choices.first > last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (choice == last) {
            break;
        }
        CheckIterator(set, choice);
        weightSum += choice->weight;
        CheckIterator(set, choice);
        if ((choice->anim == 4 || !onlyAnim4) && roll <= weightSum) {
            CheckIterator(set, choice);
            self->idleAnim = choice->anim;
            break;
        }
        CheckIterator(set, choice);
        choice++;
    }

    if (self->idleAnim == 0) {
        return false;
    }
    self->lastIdleAnim = self->idleAnim;
    int32_t animId = aAI_Controller_GetIdleAnimId_0043C500(self);
    if (animId != kNoAnim) {
        const char* name = CPedBodyAnim_t_GetBodyAnimName_00489520(animId);
        const CAnimBlendHierarchy_t* hierarchy = FindHierarchy_00432931(name, "PlayerAnims", true);
        if (hierarchy) {
            self->pickedAnimTime = (float)((int32_t)hierarchy->totalTime + 1);
        }
    }
    return true;
}

// Finds a place to stop short of the goal: walks up to three nodes back from it along the path and
// returns the first that is lit, else the last one looked at. The goal itself when the slot's
// flag 08 is set or there is no path.
// @fn 0x0043D5B0 eax(ecx,s0:b,s1,s2)
extern "C" GraphNode_t* aAI_Controller_FindPathNode_0043D5B0(aAI_Controller* self, uint8_t slot, GraphNode_t* goal,
                                                             GraphNode_t* from)
{
    if (aAI_Controller_GetSlotFlag08_0043B690(self, slot)) {
        return goal;
    }

    CGraphPath path;
    path.vtable = (void**)vt_CGraphPath_0063BC8C;
    PathNodes(&path)->count = 0;
    PathNodes(&path)->head = nullptr;
    PathNodes(&path)->tail = nullptr;
    PathNodes(&path)->cursor = nullptr;
    String_t_String_t_005FDA60((String_t*)&path.Name);
    path.IsNamed = 0;
    path.IsOpen = 1;
    path.TotalCost = 0;
    if (!CGraphPath_FindPath_0041A180(&path, from, goal, 3, nullptr)) {
        DestroyPath(&path);
        return goal;
    }

    PathNodes(&path)->cursor = PathNodes(&path)->tail;
    GraphNode_t* previous = goal;
    GraphNode_t* node = CurrentPathNode(&path);
    float threshold = g_DarkLightThreshold_00693878;
    uint8_t stepsLeft = 3;
    while (node) {
        if (stepsLeft == 0) {
            break;
        }
        stepsLeft--;
        float light = node->ForceLit ? 1.0f : node->Light;
        if (threshold <= light) {
            break;
        }
        previous = node;
        CGraphPath_StepBackward_007A99E0(&path);
        node = CurrentPathNode(&path);
    }
    DestroyPath(&path);
    return node ? node : previous;
}

// Looks for a dark node from the given one on, in the direction the member faces and not through
// the player's node. Returns the given node when the slot's flag 08 is set or there is none.
// @fn 0x0043DA50 eax(ecx,s0:b,s1,s2)
extern "C" GraphNode_t* aAI_Controller_FindDarkNode_0043DA50(aAI_Controller* self, uint8_t slot, GraphNode_t* node,
                                                             GraphNode_t* /*currentNode*/)
{
    if (aAI_Controller_GetSlotFlag08_0043B690(self, slot)) {
        return node;
    }

    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    CAutoPed* player = g_VisionTargets_006EB01C[0];
    if (ped && (ped->classFlags & kPedClassMask) == kPedClassMask && player) {
        GraphNode_t* playerNode = CAutoPed_GetCurrentNavNode_0051D480(player);
        neo_PathSearch_ConfigDarkNodeSearch config;
        ConfigDarkNodeSearch_Constructor_0043C5E0(&config);
        AT(GraphNode_t*, &config, 0x20) = playerNode;
        uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
        AT(Vec4, &config, 0xC) = AT(Vec4, frame, 0x60);
        Vec3Normalise_0041A840(&config.direction);
        AT(float, &config, 0x1C) = 3.14159274f;  // widest angle from the direction (?)
        config.maxPathLength = 15;

        PathSearchState search;
        Sub_00411CAC(&search);
        if (PathSearch_SearchFromNode_00588BB0(&search, node, &config)) {
            StdVectorIterator<word_t> end;
            StdVectorIterator<word_t> last;
            GraphNode_t* found = (GraphNode_t*)*VectorIteratorDereference_00436010(
                VectorIteratorSubtract_007B9F00(vector_end_007AA080(&search.vectors[1], &end), &last, 1));
            DestroySearchState_004CBC00(&search);
            return found;
        }
        DestroySearchState_004CBC00(&search);
    }
    DebugLines_Print_0053D8D0(1, "could not find valid dark node!");
    return node;
}

// ---- aAI_ControllerCombat ----

// Whether the slot's first speech timer has run out; if so it is set again, 4 to 8 seconds ahead.
// @fn 0x007BA050 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ConsumeTimer14_007BA050(aAI_ControllerCombat* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t* speechTimer = &self->combatSlots[slot].speechTimerA;
    if (!cGEN_Timer_t_HasPassed_00569AB0(*speechTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    uint32_t delay = (uint32_t)Random_00401000() % 4001 + 4000;
    *speechTimer = cGEN_Timer_t_GetTime_00569AA0() + delay;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Reports a new attack by the member, once per attack: type 0, 1 or 2 by the perception's body
// flags 200 and 100. Returns 0 when there is no attack or it was reported before.
// @fn 0x007BA560 eax(ecx,s0:b,s1)
extern "C" int32_t aAI_ControllerCombat_PollAttackType_007BA560(aAI_ControllerCombat* self, uint8_t slot,
                                                                int32_t* attackType)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    const CPedPerception_t* perception = (const CPedPerception_t*)ped->perception;
    if (!perception) {
        return 0;
    }
    if ((perception->attackFlags & 7) == 0) {
        aAI_ControllerCombat_SetAttackLatched_0043E330(self, slot, 0);
        return 0;
    }
    if (aAI_ControllerCombat_IsAttackLatched_0043E350(self, slot)) {
        return 0;
    }
    aAI_ControllerCombat_SetAttackLatched_0043E330(self, slot, 1);
    if (perception->bodyFlags & 0x200) {
        *attackType = 0;
    } else {
        *attackType = (perception->bodyFlags & 0x100) ? 1 : 2;
    }
    return 1;
}

// Orders the current member to stand and keep facing the target.
// @fn 0x007BA6E0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandHoldFacing_007BA6E0(aAI_ControllerCombat* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_HOLD_FACING) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_HOLD_FACING);

    word_t param3 = 2;
    word_t param4 = 2;
    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot)) {  // has a gun
        param3 = 1;
        param4 = 0;
    }
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_HOLD_FACING);
    SetupCommand_0043BB20(command, 6, param3, param4, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 6);
}

// Orders the current member to turn to the target.
// @fn 0x0043E5D0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandFaceTarget_0043E5D0(aAI_ControllerCombat* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_FACE_TARGET) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_FACE_TARGET);

    word_t param3 = 0;
    word_t param4 = 2;
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot)) {  // has a gun
        param3 = 1;
        param4 = 0;
    }
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_FACE_TARGET);
    SetupCommand_0043BB20(command, 4, param3, param4, nullptr, 0);
    AITaskParams_t_SetTarget_004273A0(command, aAI_ControllerCombat_GetTargetEntity_00425D4C(self));
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 7);
}

// Starts the short wait timer, orders the current member to wait and lets it speak.
// @fn 0x007BA8A0 void(ecx)
extern "C" void aAI_ControllerCombat_CommandWaitShort_007BA8A0(aAI_ControllerCombat* self)
{
    aAI_ControllerCombat_StartTimer3C_0048F540(self, self->currentSlot);
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, COMBAT_WAIT_SHORT);

    int32_t entityId = self->ids[self->currentSlot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_WAIT);
    SetupCommand_0043BB20(command, 0, 2, 2, nullptr, 0);
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(entity, 3);
    // A function of the coordinator class, but the original passes the controller.
    aAI_Coordinator_Speak_007BBE20(self, entityId, 6, 0x22);
}

// Gives the member time to reach the target: 120 ms for each unit of distance, up to a fifth more
// or less, and at least a second.
// @fn 0x0043F020 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_StartTravelTimer_0043F020(aAI_ControllerCombat* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    aAI_ControllerCombat_UpdateTargetPosition_0043E820(self);
    const AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return;
    }
    const Vec3* position = PositionOf(entity);
    if (!position) {
        return;
    }

    float travelMs = (float)((double)DistanceBetween(position, (const Vec3*)self->targetPosition) * 120.0);
    uint32_t random = (uint32_t)Random_00401000();
    uint32_t variation = random % (1u - (uint32_t)(int64_t)((double)travelMs * -0.2f));
    if ((Random_00401000() & 1) == 0) {
        variation = 0u - variation;
    }
    uint32_t duration = (uint32_t)(int64_t)travelMs + variation;
    if (duration < 1000) {
        duration = 1000;
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->combatSlots[slot].travelTimer = cGEN_Timer_t_GetTime_00569AA0() + duration;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// How far the target is from the member: zone 0 (near) to 5 (far), or 6 when the target stands more
// than 1.8 above it. Any other zone than 6 also clears the slot's data for zone 6.
// @fn 0x0043F160 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ComputeRangeZone_0043F160(aAI_ControllerCombat* self, uint8_t slot)
{
    // Not checked for null before it is used, as in the original.
    const Vec3* position = PositionOf(g_AiEntities_006E5B74[self->ids[slot]]);
    float distanceSq = DistanceSquaredBetween((const Vec3*)self->targetPosition, position);
    float height = self->targetPosition[1] - position->y;
    if (height > 1.8f) {
        return 6;
    }

    AICombatSlot_t* combatSlot = &self->combatSlots[slot];
    combatSlot->zone6Timer = 0;
    combatSlot->zone6Phase = 0;
    combatSlot->zone6Count = 0;
    for (int zone = 0; zone < 5; zone++) {
        if (distanceSq < g_CombatRangeZonesSq_00687E68[zone]) {
            return zone;
        }
    }
    return 5;
}

// Lets the member taunt a target that is busy: one line with a gun in hand, else one of two by
// whether the target is above.
// @fn 0x007BB190 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_SpeakTaunt_007BB190(aAI_ControllerCombat* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return;
    }
    int32_t holdingGun = AIEntity_t_IsHoldingGun_00420570(entity);
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped || !aAI_ControllerCombat_IsTargetBusy_007BAAA0(self)) {
        return;
    }

    int32_t sound;
    if (holdingGun) {
        aAI_Controller_Speak_007B91B0(self, entityId, kSpeakWithGun, kPhraseTaunt);
        sound = kSoundTaunt;
    } else if (aAI_ControllerCombat_IsTargetAbove_0043F530(self, ped)) {
        aAI_Controller_Speak_007B91B0(self, entityId, kSpeakWithMelee, kPhraseTaunt);
        sound = kSoundTauntAbove;
    } else {
        aAI_Controller_Speak_007B91B0(self, entityId, kSpeakWithMelee, kPhraseTaunt);
        sound = kSoundTauntLevel;
    }
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, sound, g_AiPeds_006E5A70[entityId],
                                                   self->targetId);
}

// Lets the current member speak when one of its three speech timers has run out.
// @fn 0x007BB710 void(ecx)
extern "C" void aAI_ControllerCombat_UpdateCombatSpeech_007BB710(aAI_ControllerCombat* self)
{
    if (aAI_ControllerCombat_ConsumeTimer2C_007BAAD0(self, self->currentSlot)) {
        aAI_ControllerCombat_SpeakTaunt_007BB190(self, self->currentSlot);
        return;
    }

    int32_t entityId;
    int32_t animPurpose = kSpeakWithGun;
    int32_t phrase;
    if (aAI_ControllerCombat_ConsumeTimer14_007BA050(self, self->currentSlot)) {
        entityId = self->ids[self->currentSlot];
        AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (!entity) {
            return;
        }
        if (!AIEntity_t_IsHoldingGun_00420570(entity)) {
            animPurpose = kSpeakWithMelee;
        }
        phrase = kPhraseTaunt;
    } else {
        if (!aAI_ControllerCombat_ConsumeTimer18_004C11D0(self, self->currentSlot)) {
            return;
        }
        entityId = self->ids[self->currentSlot];
        phrase = (uint32_t)Random_00401000() % 3 == 0 ? 0x21 : 0x28;
    }
    aAI_Controller_Speak_007B91B0(self, entityId, animPurpose, phrase);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kSoundTaunt,
                                                   g_AiPeds_006E5A70[entityId], self->targetId);
}

// The controller's update (virtual 12): runs every member through the combat steps shared by all
// combat controllers and, when none of those took over, the controller's own (virtual 3C).
// @fn 0x0043FB90 void(ecx)
extern "C" void aAI_ControllerCombat_Update_0043FB90(aAI_ControllerCombat* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_ControllerCombat_UpdateTargetPosition_0043E820(self);
    CallThis<void>(VFUNC(self, 0x38), self);
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    if (self->count > 0) {
        cAI_Manager_t_MarkPlayerSeenThisFrame_0042F7C0(g_AiManager_006E5F78);
    }

    uint8_t numUpdated = 0;
    for (self->currentSlot = 0; self->currentSlot < kNumSlots; self->currentSlot++) {
        if (self->ids[self->currentSlot] == 0) {
            continue;
        }
        aAI_ControllerCombat_InitCombatTimers_007BB890(self, self->currentSlot);
        aAI_ControllerCombat_UpdateGloat_004510D0(self);
        bool facesTarget = false;
        if (aAI_ControllerCombat_ShouldFaceTarget_0043F480(self)) {
            AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
            if (entity) {
                AIEntity_t_PlaySpeech_0043F980(entity, 0xF, 4);
            }
            aAI_ControllerCombat_CommandFaceTarget_0043E5D0(self);
            facesTarget = true;
        }
        if (!aAI_ControllerCombat_UpdateOpeningWait_007BABE0(self) &&
            !aAI_ControllerCombat_UpdateLostTarget_007BB300(self) && !facesTarget) {
            CallThis<void>(VFUNC(self, 0x3C), self);
        }
        aAI_Controller_ReportEntityEvents_004CC990(self, self->targetId);
        aAI_ControllerCombat_UpdateEntityMode_007BB070(self);
        aAI_Controller_SpeakOnClassChange_0043C8D0(self);
        aAI_ControllerCombat_UpdateTargetHitReport_0043EF50(self);
        numUpdated++;
        if (numUpdated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---- aAI_Coordinator ----

// Shuts the controller of an entry down, deletes it and empties the entry. Returns nothing: callers
// that seem to read eax only save it (push eax, pushfd) around copy protection filler.
// @fn 0x004403F0 void(ecx,s0:b)
extern "C" void aAI_Coordinator_DeleteControllerAt_004403F0(aAI_Coordinator* self, uint8_t entry)
{
    aAI_Controller* controller = self->controllers[entry].controller;
    CallThis<void>(VFUNC(controller, 0x28), controller);
    // The original has a switch with a delete for each controller class; all do the same.
    if ((uint32_t)self->controllers[entry].type < kNumControllerTypes) {
        modAI_Delete_0041BE80(controller);
    }
    aAI_Coordinator_ClearControllerEntry_004403D0(self, entry);
    self->numControllers--;
}

// The id of the member nearest to the point; 0 when there are none.
// @fn 0x00440BE0 eax(ecx,s0)
extern "C" int32_t aAI_Coordinator_FindEntityNearestTo_00440BE0(aAI_Coordinator* self, const Vec3* point)
{
    float nearestDistanceSq = 0.0f;
    int32_t nearestId = 0;
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen >= self->count) {
            break;
        }
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        numSeen++;
        float distanceSq = DistanceSquaredBetween(point, GetEntityPositionById_004406F0(entityId));
        if (nearestId == 0 || distanceSq < nearestDistanceSq) {
            nearestDistanceSq = distanceSq;
            nearestId = entityId;
        }
    }
    return nearestId;
}

// ---- aAI_Objective ----

// Distance from the goal's target to the nearest member of the subpack; -1 when there is none.
// @fn 0x004414C0 st0(ecx)
extern "C" float aAI_Objective_GetMinDistanceToGoal_004414C0(aAI_Objective* self)
{
    word_t targetId = cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
    const Vec3* targetPosition = PositionOf(g_AiEntities_006E5B74[targetId]);

    int32_t memberIds[kMaxIds];
    uint8_t numMembers = aAI_Objective_GetSubpackEntityIds_00440F70(self, memberIds);
    float nearest = -1.0f;
    for (int i = 0; i < numMembers; i++) {
        if (memberIds[i] == 0) {
            continue;
        }
        const AIEntity_t* member = g_AiEntities_006E5B74[memberIds[i]];
        const Vec3* position = member ? PositionOf(member) : nullptr;
        if (!position) {
            continue;
        }
        float distance = DistanceBetween(targetPosition, position);
        if (nearest < 0.0f || distance < nearest) {
            nearest = distance;
        }
    }
    return nearest;
}

// Distance from the enemy to the pack member that knows about it, from the leader's memory. When no
// member is named but the enemy is at sight level 3, the nearest subpack member counts. -1 for none.
// @fn 0x004415D0 st0(ecx,s0)
extern "C" float aAI_Objective_GetEnemySeenDistance_004415D0(aAI_Objective* self, int32_t enemyId)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack), enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return -1.0f;
    }
    int32_t sightLevel = info->sightLevel;
    int32_t observerId = info->observerId;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);

    if (observerId == 0) {
        return sightLevel == 3 ? aAI_Objective_GetMinDistanceToGoal_004414C0(self) : -1.0f;
    }
    const Vec3* enemyPosition = PositionOf(g_AiEntities_006E5B74[enemyId]);
    const AIEntity_t* observer = g_AiEntities_006E5B74[observerId];
    if (!observer) {
        return -1.0f;
    }
    return DistanceBetween(enemyPosition, PositionOf(observer));
}

// Distance from the goal's target to the pack: as the leader's memory has it, else to the nearest
// member of this objective. An objective without members uses the subpack instead, but only for a
// target that holds a weapon. -1 for none.
// @fn 0x004416D0 st0(ecx)
extern "C" float aAI_Objective_GetEnemyDistance_004416D0(aAI_Objective* self)
{
    int32_t targetId = (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
    AIEntity_t* target = g_AiEntities_006E5B74[targetId];
    float distance = aAI_Objective_GetEnemySeenDistance_004415D0(self, targetId);
    if (distance >= 0.0f) {
        return distance;
    }

    if (self->count == 0) {
        if (AIEntity_t_IsHoldingWeapon_004204F0(target)) {
            distance = aAI_Objective_GetMinDistanceToGoal_004414C0(self);
            if (distance >= 0.0f) {
                return distance;
            }
        }
        return -1.0f;
    }

    const Vec3* targetPosition = PositionOf(target);
    float nearest = -1.0f;
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            break;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        const AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        numSeen++;
        const Vec3* position = member ? PositionOf(member) : nullptr;
        if (!position) {
            continue;
        }
        float memberDistance = DistanceBetween(targetPosition, position);
        if (nearest < 0.0f || memberDistance < nearest) {
            nearest = memberDistance;
        }
    }
    return nearest;
}

// ---- cAI_ControllerBoundary ----

// Orders the current member to attack the target from within 2 of the boundary's centre.
// @fn 0x00441D00 void(ecx,s0)
extern "C" void cAI_ControllerBoundary_CommandAttackTarget_00441D00(cAI_ControllerBoundary* self, CAutoPed* target)
{
    const word_t kStateAttack = 2;
    if (cAI_ControllerBoundary_GetState_00441940(self, self->currentSlot) == kStateAttack) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerBoundary_SetState_00441920(self, self->currentSlot, kStateAttack);

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_ATTACK_TARGET);
    SetupCommand_0043BB20(command, 0xB, 0, 2, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    AITaskParams_t_SetNode_004272B0(command, self->centre);
    AITaskParams_t_SetRadius_00427DB0(command, 2.0f);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    AIEntity_t_SetDebugState_004207B0(entity, 0x1C);
    AIEntity_t_SetAlertState_00421130(entity, 3);
}

// Whether the current member's view of the target changed. With slot flag 0C set: 1 when the target
// is out of range. Without: 1 when it is in range and nothing of the world is in between.
// @fn 0x00442100 eax(ecx)
extern "C" int32_t cAI_ControllerBoundary_UpdateTargetVisible_00442100(cAI_ControllerBoundary* self)
{
    word_t slotFlag = cAI_ControllerBoundary_GetSlotFlag0C_00441980(self, self->currentSlot);
    bool inRange = cAI_ControllerBoundary_GetTargetIfInRange_00442070(self, self->currentSlot) != nullptr;
    if (slotFlag) {
        return !inRange;
    }
    if (!inRange) {
        return 0;
    }

    Vec4 start = AT(Vec4, PositionOf(g_AiEntities_006E5B74[self->ids[self->currentSlot]]), 0x0);
    start.y += kEyeHeight;
    Vec4 end = AT(Vec4, PositionOf(g_AiEntities_006E5B74[self->targetId]), 0x0);
    end.y += kEyeHeight;
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    return ColLine_t_TestWorld_004D5630(&line) == 0;
}

// ---- cAI_ControllerCamp ----

// Orders the current member to camp at the controller's position.
// @fn 0x00442AE0 void(ecx)
extern "C" void cAI_ControllerCamp_CommandCamp_00442AE0(cAI_ControllerCamp* self)
{
    const int32_t kStateCamping = 1;
    if (cAI_ControllerCamp_GetState_00429AA2(self, self->currentSlot) == kStateCamping) {
        return;
    }
    // Asked again after the test above, so this is always 0.
    int32_t reversePath = cAI_ControllerCamp_GetState_00429AA2(self, self->currentSlot) == kStateCamping;
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, kStateCamping);

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_CAMP);
    SetupCommand_0043BB20(command, 0x12, 1, 2, nullptr, 0);
    AITaskParams_t_SetNode_004272B0(command, self->position);
    AITaskParams_t_SetDuration_00427C80(command, self->duration);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveSpeedKind);
    AITaskParams_t_SetReversePath_004275E0(command, reversePath);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x26);
    self->targetId = 0;
}
