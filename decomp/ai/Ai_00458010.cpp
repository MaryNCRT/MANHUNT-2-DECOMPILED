// AI group behaviour, three long updates:
//  - cAI_CoordinateGuard: what the guards do about one known enemy, by the state of that enemy
//  - cAI_CoordinateInvestigate: sending the free member to look, and what the members say meanwhile
//  - cAI_ObjectiveHuntEnemy: state 7, calling for help and waiting for the helpers
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_HelpRequest_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern cAI_Manager_t g_AiManager_006E5F78;
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiBanterManager_006E5DC0[];
extern int32_t g_AiGuardEnemySeen_006E63A0;  // (?) set when an approached enemy is plainly seen

void* Vec4_t_Set_00414BF0(void* self, const void* value);
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
void Sub_00420900(AIEntity_t* self);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self);
void AIEntity_t_FaceEntity_00422BB0(AIEntity_t* self, int32_t otherId);
int32_t AIEntity_t_IsFacingEntity_00423220(AIEntity_t* self, int32_t otherId);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
void cAI_CoordinateGuard_StopEnemy_00431540(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_Manager_t_UpdateNearestUnseenPosition_00431CA0(cAI_Manager_t* self, const Vec4* position);
void cAI_Manager_t_CreateRequests_00433D30(cAI_Manager_t* self, int32_t ownerId, int32_t type, int32_t state,
                                           GraphNode_t* node, const Vec4* position, uint32_t expireTime);
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus);
void cAI_CoordinateGuard_StopEnemyWithTimer_0043D270(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, word_t value);
int32_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, word_t value);
void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t slot, aAI_Controller* controller);
void aAI_Coordinator_SetSlotValue0C_0043FEC0(aAI_Coordinator* self, uint8_t slot, word_t value);
int32_t aAI_Coordinator_GetSlotValue0C_0043FEE0(aAI_Coordinator* self, uint8_t slot);
int32_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
void RestoreEntityStamina_00440800(int32_t entityId);
void cAI_CoordinateGuard_StartCombat_00454140(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateGuard_StartGotoOrStop_004542C0(cAI_CoordinateGuard* self, uint8_t enemyIndex, void* node,
                                                  const void* position, int32_t useHighLimit);
void cAI_CoordinateGuard_RemoveEnemyController_00454490(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateGuard_ResetEnemyController_00454530(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateGuard_RandomiseEnemyDistance_00455440(cAI_CoordinateGuard* self, uint8_t enemyIndex,
                                                         const void* enemyPosition);
int32_t cAI_CoordinateGuard_CanAnyMemberSeeEnemy_00455840(cAI_CoordinateGuard* self, int32_t enemyId,
                                                          int32_t onlyIfArmed);
int32_t cAI_CoordinateGuard_IsArmedMemberNear_00455B00(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_StartApproach_00456840(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateGuard_StartGotoPoint_00456AC0(cAI_CoordinateGuard* self, uint8_t enemyIndex, const void* position,
                                                 int32_t useHighLimit);
void cAI_CoordinateGuard_UpdateApproach_00456C80(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateGuard_StartIntercept_00456E70(cAI_CoordinateGuard* self, uint8_t enemyIndex, const void* position);
void cAI_CoordinateGuard_StartWeaponResponse_00456FB0(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateInvestigate_UpdateTargetTracking_0045A670(cAI_CoordinateInvestigate* self, int32_t memberId);
int32_t cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0(void* self);
int32_t cAI_Goal_t_GetTargetId_0045E9A0(void* self);
void cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(cAI_ObjectiveHuntEnemy* self, int32_t reversePath, int32_t areaId);
void cAI_ObjectiveHuntEnemy_StartInvestigate_004634F0(cAI_ObjectiveHuntEnemy* self, const void* awareness,
                                                      int32_t setFlag388);
void cAI_ObjectiveHuntEnemy_StartWatchFromMember_004635F0(cAI_ObjectiveHuntEnemy* self, int32_t entityId);
cAI_HelpRequest_t* cAI_Manager_t_GetRequestByOwner_00463B30(cAI_Manager_t* self, int32_t ownerId, uint8_t start,
                                                            uint8_t* foundIndex);
void cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self);
void cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(cAI_ObjectiveHuntEnemy* self);
void cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(cAI_ObjectiveHuntEnemy* self, const AIContactInfo_t* contact);
void cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(void* self, int32_t leaderId, int32_t enemyId);
int32_t cAI_ObjectiveHuntEnemy_TestTransition_00469360(cAI_ObjectiveHuntEnemy* self, int32_t from, int32_t to,
                                                       const AIContactInfo_t* contact);
AITaskParams_t* CreateCommand_0046D670(int32_t type);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
void Sub_0051D200(CAutoPed* self);
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t duration);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
int32_t cAI_BanterManager_t_FindBanterPartnerId_007B2A60(void* self, int32_t entityId);
void cAI_Manager_t_RemoveRequestsByOwner_007B4F10(cAI_Manager_t* self, int32_t ownerId);
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
int32_t aAI_Coordinator_CanLeaveCombat_007BBF60(aAI_Coordinator* self, int32_t sightLevel, int32_t observerId);
int32_t cAI_CoordinateGuard_IsEnemyTimer5CExpired_007C2CF0(cAI_CoordinateGuard* self, uint8_t enemyIndex);
int32_t cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
int32_t cAI_ObjectiveHuntEnemy_AnyMemberMeetsCriteria_007C8900(cAI_ObjectiveHuntEnemy* self, int32_t from, int32_t to);
}
// @abi 0x00414BF0 eax(ecx,s0)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x0041BE56 eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
// @abi 0x004204B0 eax(ecx)
// @abi 0x004204F0 eax(ecx)
// @abi 0x00420900 void(ecx)
// @abi 0x00420A90 void(ecx,s0)
// @abi 0x00420CF0 eax(ecx)
// @abi 0x00422BB0 void(ecx,s0)
// @abi 0x00423220 eax(ecx,s0)
// @abi 0x00427130 void(ecx)
// @abi 0x00427F10 void(ecx,s0)
// @abi 0x00431540 void(ecx,s0:b)
// @abi 0x00431CA0 void(ecx,s0)
// @abi 0x00433D30 void(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x00434950 eax(ecx,s0,s1)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x0043C690 void(ecx,s0,s1)
// @abi 0x0043D270 void(ecx,s0:b)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE30 eax(ecx,s0:b)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x0043FE70 void(ecx,s0:b,s1)
// @abi 0x0043FEC0 void(ecx,s0:b,s1)
// @abi 0x0043FEE0 eax(ecx,s0:b)
// @abi 0x00440050 eax(ecx,s0:b)
// @abi 0x00440690 void(ecx,s0:b)
// @abi 0x00440800 void(s0)
// @abi 0x00454140 void(ecx,s0:b)
// @abi 0x004542C0 void(ecx,s0:b,s1,s2,s3)
// @abi 0x00454490 void(ecx,s0:b)
// @abi 0x00454530 void(ecx,s0:b)
// @abi 0x00455440 void(ecx,s0:b,s1)
// @abi 0x00455840 eax(ecx,s0,s1)
// @abi 0x00455B00 eax(ecx,s0)
// @abi 0x00455E00 void(ecx,s0)
// @abi 0x00456840 void(ecx,s0:b)
// @abi 0x00456AC0 void(ecx,s0:b,s1,s2)
// @abi 0x00456C80 void(ecx,s0:b)
// @abi 0x00456E70 void(ecx,s0:b,s1)
// @abi 0x00456FB0 void(ecx,s0:b)
// @abi 0x0045A670 void(ecx,s0)
// @abi 0x0045BAD0 eax(ecx)
// @abi 0x0045E9A0 eax(ecx)
// @abi 0x00463400 void(ecx,s0,s1)
// @abi 0x004634F0 void(ecx,s0,s1)
// @abi 0x004635F0 void(ecx,s0)
// @abi 0x00463B30 eax(ecx,s0,s1:b,s2)
// @abi 0x00464480 void(ecx)
// @abi 0x00464550 void(ecx)
// @abi 0x00465780 void(ecx,s0)
// @abi 0x00469270 void(ecx,s0,s1)
// @abi 0x00469360 eax(ecx,s0,s1,s2)
// @abi 0x0046D670 eax(s0)
// @abi 0x004AF830 void(s0)
// @abi 0x0051D200 void(ecx)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x007B2A60 eax(ecx,s0)
// @abi 0x007B4F10 void(ecx,s0)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x007BBF60 eax(ecx,s0,s1)
// @abi 0x007C2CF0 eax(ecx,s0:b)
// @abi 0x007C2F50 eax(ecx,s0)
// @abi 0x007C7D10 void(ecx,s0)
// @abi 0x007C8900 eax(ecx,s0,s1)

namespace {

const int32_t kCommandSenses = 0x14;
const int32_t kLevelNone = 9;  // sight and hearing levels: 9 is none, else higher is surer
const int32_t kNumSlots = 16;
const int32_t kNumControllers = 16;

// cAI_GuardEnemy_t::state
enum {
    kEnemyCombat = 0,
    kEnemyWeaponResponse = 1,
    kEnemyApproach = 2,
    kEnemyGotoPoint = 3,
    kEnemyGotoNode = 4,
};

// Controller kinds, kept beside the controller in the coordinator's list
enum {
    kControllerCombatBlind = 3,
    kControllerGoto = 9,
    kControllerGotoRun = 0xA,
    kControllerStop = 0xB,
    kControllerSearch = 0xD,
};

// aAI_Coordinator: state of a member's slot
enum { kSlotAssigned = 0, kSlotFree = 1 };

// cAI_CoordinateInvestigate::state
enum { kInvestigateListen = 0, kInvestigateRun = 1, kInvestigateWalk = 2 };

// cAI_ObjectiveHuntEnemy::state
enum { kHuntNone = 0, kHuntKillEnemy = 1, kHuntInvestigate = 3, kHuntWatch = 5 };

// cAI_HelpRequest_t::state. Names are guesses from the use here.
enum {
    kRequestOpen = 0,
    kRequestClaimed = 1,
    kRequestWaiting = 2,
    kRequestReady = 3,
    kRequestGotoWatched = 4,
    kRequestGotoInvestigated = 5,
};

// Arguments of aAI_Controller_Speak. The names of the purposes say when they are used here.
enum {
    kAnimPurposeHeard = 0xA,
    kAnimPurposeSaw = 0xB,
    kAnimPurposeGoAfterSeen = 0xC,
    kAnimPurposeGoAfterHeard = 0xD,
    kAnimPurposeSurprised = 0xE,
    kAnimPurposeNone = 0x22,

    kPhraseWalkSeen = 0xC,
    kPhraseWalkHeard = 0xD,
    kPhraseRun = 0xE,
    kPhraseListen = 0xF,
    kPhrasePartnerReply = 0x27,
    kPhraseCallHelp = 0x29,
};

const int32_t kWeaponSoundAlert = 0xC;  // (?)

bool IsLevelAtLeast(int32_t level, int32_t minimum)
{
    return level != kLevelNone && level >= minimum;
}

// The pack's word at 10 is used as the leader's id.
int32_t LeaderId(const cAI_Pack* pack)
{
    return pack->active;
}

// Where the entity's ped stands; null when it has no ped.
const Vec4* PedPosition(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? &AT(const Vec4, *(uint8_t**)ped->clump, 0x70) : nullptr;
}

float DistanceSquared(const void* a, const void* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    return Vec3_LengthSquared_0060DA30(&delta);
}

// ---- cAI_CoordinateGuard ----

cAI_GuardEnemy_t& Enemy(cAI_CoordinateGuard* self, uint8_t index)
{
    return ((cAI_GuardEnemy_t*)self->enemies)[index];
}

// What the pack knows of an enemy, copied out of its contact record.
struct EnemyContact {
    int32_t sight;
    int32_t hearing;
    GraphNode_t* node;
    const Vec3* position;
    int32_t observerId;
    int32_t isBlind;       // flag 4: blind combat
    int32_t useHighLimit;  // flag 8 without flag 10
};

AIContactInfo_t* GetContactInfo(const aAI_Coordinator* self, int32_t enemyId)
{
    return cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack),
                                                           enemyId, &g_AiContactInfo_006E4AFC);
}

EnemyContact CopyAndDelete(AIContactInfo_t* info)
{
    EnemyContact contact;
    contact.sight = info->sightLevel;
    contact.hearing = info->hearingLevel;
    contact.node = info->node;
    contact.position = info->position;
    contact.observerId = info->observerId;
    contact.isBlind = (info->flags >> 2) & 1;
    contact.useHighLimit = (info->flags & 8) != 0 && (info->flags & 0x10) == 0;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    return contact;
}

void SetEnemyFlag38(const aAI_Coordinator* self, int32_t enemyId)
{
    cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack),
                                                      enemyId);
}

// Tells the pack's leader about the enemy, as sense 3.
void ReportEnemy(const aAI_Coordinator* self, int32_t enemyId)
{
    AITaskParams_t* report = CreateCommand_0046D670(kCommandSenses);
    AITaskParams_t_SetSenseKind_00427F10(report, 3);
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack),
                                                         enemyId, report);
}

// Reports an enemy that was in blind combat on the last update and holds a weapon.
void ReportIfStillArmed(const aAI_Coordinator* self, const cAI_GuardEnemy_t& enemy, int32_t enemyId)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[enemyId];
    if (entity && AT(int32_t, &enemy, 0x28) != 0 && AIEntity_t_IsHoldingWeapon_004204F0(entity)) {
        ReportEnemy(self, enemyId);
        SetEnemyFlag38(self, enemyId);
    }
}

// Forgets the leave timer once it has run out. Until then the enemy still counts as seen.
void UpdateLeaveTimer(cAI_GuardEnemy_t& enemy)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(enemy.leaveTimer)) {
        enemy.leaveTimer = 0;
        enemy.leaveTimerSet = 0;
    } else {
        enemy.seen = 1;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// State 0. The members go on fighting while the enemy is perceived, answer with their weapons when it
// is beyond the outer radius, and go to cut it off once it has been lost for long enough.
void UpdateEnemyCombat(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    const int32_t enemyId = enemy.entityId;
    AIContactInfo_t* info = GetContactInfo(self, enemyId);
    if (!info) {
        return;
    }
    const int32_t wasBlind = self->blindCombat;
    const EnemyContact contact = CopyAndDelete(info);
    self->blindCombat = contact.isBlind;
    if (!contact.position) {
        return;
    }

    if (self->blindCombat != 0) {
        if (contact.hearing != kLevelNone) {
            SetEnemyFlag38(self, enemyId);
        } else {
            ReportEnemy(self, enemyId);
        }
    }
    if (self->blindCombat != 0 && contact.hearing != kLevelNone) {
        AT(int32_t, &enemy, 0x28) = 1;
    } else {
        ReportIfStillArmed(self, enemy, enemyId);
        AT(int32_t, &enemy, 0x28) = 0;
    }

    const bool isPerceived = contact.sight != kLevelNone || IsLevelAtLeast(contact.hearing, 2);
    const bool staysInCombat =
        isPerceived && (enemy.controllerType == kControllerCombatBlind ||
                        !aAI_Coordinator_CanLeaveCombat_007BBF60(self, contact.sight, contact.observerId));
    if (!staysInCombat) {
        if (enemy.leaveTimer == 0) {
            return;
        }
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(enemy.leaveTimer)) {
            enemy.leaveTimer = 0;
            enemy.leaveTimerSet = 0;
            cAI_CoordinateGuard_StopEnemyWithTimer_0043D270(self, enemyIndex);
            cAI_CoordinateGuard_StartIntercept_00456E70(self, enemyIndex, contact.position);
        } else {
            enemy.seen = 1;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    const float distanceSq = Vec3DistanceSquared_00415C60(self->guardPosition, contact.position);
    if (self->outerRadiusSq >= distanceSq) {
        enemy.seen = 1;
        if (wasBlind != self->blindCombat) {
            // Blind and ordinary combat have different controllers.
            cAI_CoordinateGuard_StopEnemyWithTimer_0043D270(self, enemyIndex);
            cAI_CoordinateGuard_StartCombat_00454140(self, enemyIndex);
        }
    } else {
        cAI_CoordinateGuard_StopEnemyWithTimer_0043D270(self, enemyIndex);
        cAI_CoordinateGuard_StartWeaponResponse_00456FB0(self, enemyIndex);
    }
}

// State 1. An enemy that comes within the engage radius is fought. One outside it that is lost is cut
// off once the leave timer runs out, or approached when there is no timer.
void UpdateEnemyWeaponResponse(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    const int32_t enemyId = enemy.entityId;
    // The other states test for a missing record; this one does not, in the original too.
    const EnemyContact contact = CopyAndDelete(GetContactInfo(self, enemyId));
    if (!contact.position) {
        return;
    }

    if (contact.isBlind && contact.hearing != kLevelNone) {
        SetEnemyFlag38(self, enemyId);
        AT(int32_t, &enemy, 0x28) = 1;
    } else {
        if (contact.isBlind) {
            ReportEnemy(self, enemyId);
        }
        ReportIfStillArmed(self, enemy, enemyId);
        AT(int32_t, &enemy, 0x28) = 0;
    }

    const bool isPerceived = contact.sight != kLevelNone || IsLevelAtLeast(contact.hearing, 2);
    const float distanceSq = DistanceSquared(self->guardPosition, contact.position);
    if (self->engageRadiusSq >= distanceSq) {
        if (isPerceived) {
            cAI_CoordinateGuard_StopEnemy_00431540(self, enemyIndex);
            cAI_CoordinateGuard_StartCombat_00454140(self, enemyIndex);
        } else {
            enemy.seen = 1;
        }
        return;
    }

    if (contact.isBlind ||
        (isPerceived && !aAI_Coordinator_CanLeaveCombat_007BBF60(self, contact.sight, contact.observerId))) {
        enemy.seen = 1;
        return;
    }
    if (enemy.leaveTimer != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(enemy.leaveTimer)) {
            enemy.leaveTimer = 0;
            enemy.leaveTimerSet = 0;
            cAI_CoordinateGuard_StopEnemy_00431540(self, enemyIndex);
            cAI_CoordinateGuard_StartIntercept_00456E70(self, enemyIndex, contact.position);
        } else {
            enemy.seen = 1;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }
    if (contact.sight != kLevelNone) {
        cAI_CoordinateGuard_StopEnemy_00431540(self, enemyIndex);
        cAI_CoordinateGuard_StartApproach_00456840(self, enemyIndex);
        enemy.intercept = 1;
    }
}

// State 2. Follows an enemy that moves about outside the engage radius, and goes over to combat, to
// its position or to a weapon response when it comes in or is noticed well enough.
void UpdateEnemyApproach(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    const int32_t enemyId = enemy.entityId;
    AIContactInfo_t* info = GetContactInfo(self, enemyId);
    if (!info) {
        return;
    }
    const EnemyContact contact = CopyAndDelete(info);
    if (!contact.position || !contact.node) {
        return;
    }
    const int32_t stance = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    const bool isMeleeStance = stance == 0 || stance == 3;

    if (self->engageRadiusSq >= Vec3DistanceSquared_00415C60(self->guardPosition, contact.position)) {
        cAI_CoordinateGuard_ResetEnemyController_00454530(self, enemyIndex);
        if (contact.sight != kLevelNone) {
            cAI_CoordinateGuard_StartCombat_00454140(self, enemyIndex);
            cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
        } else if (isMeleeStance) {
            cAI_CoordinateGuard_StartGotoOrStop_004542C0(self, enemyIndex, contact.node, contact.position,
                                                         contact.useHighLimit);
        } else {
            cAI_CoordinateGuard_StartGotoPoint_00456AC0(self, enemyIndex, contact.position, contact.useHighLimit);
        }
        return;
    }

    if (!isMeleeStance && self->value304 != 0 &&
        (IsLevelAtLeast(contact.sight, 1) || IsLevelAtLeast(contact.hearing, 3))) {
        int32_t isNoticed = cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(self, enemyId);
        if (!isNoticed) {
            isNoticed = cAI_CoordinateGuard_CanAnyMemberSeeEnemy_00455840(self, enemyId, 1);
            if (isNoticed) {
                SetEnemyFlag38(self, enemyId);
            }
        }
        const int32_t isArmedMemberNear = cAI_CoordinateGuard_IsArmedMemberNear_00455B00(self, enemyId);
        if (isNoticed || isArmedMemberNear) {
            cAI_CoordinateGuard_ResetEnemyController_00454530(self, enemyIndex);
            cAI_CoordinateGuard_StartWeaponResponse_00456FB0(self, enemyIndex);
            cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
            return;
        }
    }

    bool isPerceived = contact.sight != kLevelNone || IsLevelAtLeast(contact.hearing, 2);
    if (contact.isBlind) {
        isPerceived = true;
        ReportEnemy(self, enemyId);
        SetEnemyFlag38(self, enemyId);
    }
    int32_t& wasPerceived = AT(int32_t, &enemy, 0x24);
    if (isPerceived && !wasPerceived) {
        cAI_CoordinateGuard_UpdateApproach_00456C80(self, enemyIndex);
        enemy.intercept = 0;
        wasPerceived = 1;
        return;
    }
    wasPerceived = isPerceived;

    if (!isPerceived) {
        if (enemy.leaveTimer != 0) {
            UpdateLeaveTimer(enemy);
            if (enemy.leaveTimer != 0) {
                return;
            }
        }
        if (!isMeleeStance) {
            return;
        }
        // Still within 6 units of where it was last known to be.
        const Vec4 lastPosition = {enemy.position[0], enemy.position[1], enemy.position[2], enemy.position[3]};
        AIEntity_t* entity = g_AiEntities_006E5B74[enemyId];
        if (!entity) {
            return;
        }
        if (Vec3DistanceSquared_00415C60(AIEntity_t_GetPosition_0041D3F0(entity), &lastPosition) > 36.0f) {
            return;
        }
        enemy.seen = 1;
        return;
    }

    enemy.seen = 1;
    if (contact.isBlind || IsLevelAtLeast(contact.sight, 3)) {
        g_AiGuardEnemySeen_006E63A0 = 1;
    }
    const float stopDistanceSq = enemy.stopDistanceSq;
    const Vec4 lastPosition = {enemy.position[0], enemy.position[1], enemy.position[2], enemy.position[3]};
    if (!(stopDistanceSq >= Vec3DistanceSquared_00415C60(contact.position, &lastPosition))) {
        cAI_CoordinateGuard_UpdateApproach_00456C80(self, enemyIndex);
        enemy.intercept = 0;
        cAI_CoordinateGuard_RandomiseEnemyDistance_00455440(self, enemyIndex, contact.position);
    }
}

// State 3. The members are on their way to a point. The enemy is fought when it is noticed inside the
// engage radius; outside it gets a weapon response or an approach, by how well it is noticed.
void UpdateEnemyGotoPoint(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    const int32_t enemyId = enemy.entityId;
    AIContactInfo_t* info = GetContactInfo(self, enemyId);
    if (!info) {
        return;
    }
    const EnemyContact contact = CopyAndDelete(info);
    if (!contact.position) {
        return;
    }

    if (self->engageRadiusSq >= DistanceSquared(self->guardPosition, contact.position)) {
        if (IsLevelAtLeast(contact.sight, 1) || IsLevelAtLeast(contact.hearing, 3)) {
            if (cAI_CoordinateGuard_IsEnemyTimer5CExpired_007C2CF0(self, enemyIndex)) {
                cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
                cAI_CoordinateGuard_StartCombat_00454140(self, enemyIndex);
                cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
            }
            return;
        }
        if (IsLevelAtLeast(contact.sight, 0) || IsLevelAtLeast(contact.hearing, 2)) {
            enemy.seen = 1;
            const Vec4 lastPosition = {enemy.position[0], enemy.position[1], enemy.position[2], enemy.position[3]};
            // Go to the new position when it is over 2 units from the old one.
            if (!(Vec3DistanceSquared_00415C60(contact.position, &lastPosition) <= 4.0f)) {
                cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
                cAI_CoordinateGuard_StartGotoPoint_00456AC0(self, enemyIndex, contact.position, contact.useHighLimit);
            }
            return;
        }
    } else {
        if (IsLevelAtLeast(contact.sight, 2) || IsLevelAtLeast(contact.hearing, 3)) {
            cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
            cAI_CoordinateGuard_StartWeaponResponse_00456FB0(self, enemyIndex);
            cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
            return;
        }
        if (IsLevelAtLeast(contact.sight, 1) || IsLevelAtLeast(contact.hearing, 2)) {
            cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
            cAI_CoordinateGuard_StartApproach_00456840(self, enemyIndex);
            enemy.intercept = 0;
            return;
        }
    }
    if (enemy.leaveTimer != 0) {
        UpdateLeaveTimer(enemy);
    }
}

// State 4. As state 3, for members on their way to a node or stopped to face the enemy.
void UpdateEnemyGotoNode(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    const int32_t enemyId = enemy.entityId;
    AIContactInfo_t* info = GetContactInfo(self, enemyId);
    if (!info) {
        return;
    }
    const EnemyContact contact = CopyAndDelete(info);
    if (!contact.position || !contact.node) {
        return;
    }

    if (self->engageRadiusSq >= Vec3DistanceSquared_00415C60(self->guardPosition, contact.position) &&
        (IsLevelAtLeast(contact.sight, 1) || IsLevelAtLeast(contact.hearing, 3))) {
        if (cAI_CoordinateGuard_IsEnemyTimer5CExpired_007C2CF0(self, enemyIndex)) {
            cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
            cAI_CoordinateGuard_StartCombat_00454140(self, enemyIndex);
            self->valueA5C = 1;
            cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
        }
        return;
    }
    if (IsLevelAtLeast(contact.sight, 2) || IsLevelAtLeast(contact.hearing, 3)) {
        cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
        cAI_CoordinateGuard_StartWeaponResponse_00456FB0(self, enemyIndex);
        self->valueA5C = 1;
        cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
        return;
    }
    if (IsLevelAtLeast(contact.sight, 0) || IsLevelAtLeast(contact.hearing, 2)) {
        enemy.seen = 1;
        const Vec4 lastPosition = {enemy.position[0], enemy.position[1], enemy.position[2], enemy.position[3]};
        // Go to the new position when it is over 2 units from the old one.
        if (!(Vec3DistanceSquared_00415C60(contact.position, &lastPosition) <= 4.0f)) {
            cAI_CoordinateGuard_RemoveEnemyController_00454490(self, enemyIndex);
            cAI_CoordinateGuard_StartGotoOrStop_004542C0(self, enemyIndex, contact.node, contact.position,
                                                         contact.useHighLimit);
        }
        return;
    }
    if (enemy.leaveTimer != 0) {
        UpdateLeaveTimer(enemy);
    }
}

// ---- cAI_CoordinateInvestigate ----

void SaySlotLine(cAI_CoordinateInvestigate* self, uint8_t slot, int32_t memberId, int32_t animPurpose, int32_t phrase)
{
    // The original passes the coordinator where a controller is expected; Speak does not use it.
    aAI_Controller_Speak_007B91B0(self, memberId, animPurpose, phrase);
    aAI_Coordinator_SetSlotValue0C_0043FEC0(self, slot, 1);  // has spoken
}

// Listening: the member says once that it saw or heard something.
void StartListening(cAI_CoordinateInvestigate* self, uint8_t slot, int32_t memberId, bool isSeen)
{
    if (!aAI_Coordinator_GetSlotValue0C_0043FEE0(self, slot)) {
        if (isSeen) {
            AIEntity_t_FaceEntity_00422BB0(g_AiEntities_006E5B74[memberId], self->enemyId);
            cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0(self);  // result not used
            SaySlotLine(self, slot, memberId, kAnimPurposeSaw, kPhraseListen);
        } else {
            SaySlotLine(self, slot, memberId, kAnimPurposeHeard, kPhraseListen);
        }
    }
    CAutoPed* ped = g_AiPeds_006E5A70[memberId];
    if (ped) {
        TriggerEntityEvent_005DFCC0(ped, 0x1F);
        TriggerEntityEvent_005DFCC0(ped, 0x23);
        Sub_0051D200(ped);
    }
}

// Running there: a line for going, and 5 seconds until the partner says something.
void StartRunning(cAI_CoordinateInvestigate* self, uint8_t slot, int32_t memberId, bool isSeen)
{
    if (self->resetSpeech != 0) {
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        aAI_Coordinator_SetSlotValue0C_0043FEC0(self, slot, 0);
        AIEntity_t_CancelSpeechWithAnim_00420A90(member, kAnimPurposeHeard);
        AIEntity_t_CancelSpeechWithAnim_00420A90(member, kAnimPurposeSaw);
    }
    if (!aAI_Coordinator_GetSlotValue0C_0043FEE0(self, slot)) {
        if (self->resetSpeech == 0) {
            aAI_Controller_Speak_007B91B0(self, memberId,
                                          isSeen ? kAnimPurposeGoAfterSeen : kAnimPurposeGoAfterHeard, kPhraseRun);
        }
        aAI_Coordinator_SetSlotValue0C_0043FEC0(self, slot, 1);
    }
    self->resetSpeech = 0;
    CAutoPed* ped = g_AiPeds_006E5A70[memberId];
    if (ped) {
        TriggerEntityEvent_005DFCC0(ped, 0x20);
        TriggerEntityEvent_005DFCC0(ped, 0x22);
        TriggerEntityEvent_005DFCC0(ped, 0x23);
    }
    AT(int32_t, self, 0x384) = cGEN_Timer_t_GetTimeFromNow_00569B70(5);
}

// Walking there: stops the lines said before and says that the member is going to look.
void StartWalking(cAI_CoordinateInvestigate* self, uint8_t slot, int32_t memberId, bool isSeenWell)
{
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    if (!aAI_Coordinator_GetSlotValue0C_0043FEE0(self, slot)) {
        aAI_Coordinator_SetSlotValue0C_0043FEC0(self, slot, 1);
    }
    AIEntity_t_CancelSpeechWithAnim_00420A90(member, kAnimPurposeHeard);
    AIEntity_t_CancelSpeechWithAnim_00420A90(member, kAnimPurposeSaw);
    AIEntity_t_CancelSpeechWithAnim_00420A90(member, kAnimPurposeGoAfterSeen);
    AIEntity_t_CancelSpeechWithAnim_00420A90(member, kAnimPurposeGoAfterHeard);

    const bool isSurprised = self->surprised != 0 && AIEntity_t_IsFacingEntity_00423220(member, self->enemyId);
    aAI_Controller_Speak_007B91B0(self, memberId, isSurprised ? kAnimPurposeSurprised : kAnimPurposeNone,
                                  isSeenWell ? kPhraseWalkSeen : kPhraseWalkHeard);
    CAutoPed* ped = g_AiPeds_006E5A70[memberId];
    if (ped) {
        TriggerEntityEvent_005DFCC0(ped, 0x21);
        TriggerEntityEvent_005DFCC0(ped, 0x22);
        TriggerEntityEvent_005DFCC0(ped, 0x23);
    }
    Sub_00420900(member);
}

// The first controller that moves members, stops them or has them search; null when there is none.
const AIControllerEntry_t* FindMoveController(const cAI_CoordinateInvestigate* self)
{
    for (int32_t i = 0; i < kNumControllers; ++i) {
        const AIControllerEntry_t* entry = &self->controllers[i];
        if (entry->controller && ((entry->type >= kControllerGoto && entry->type <= kControllerStop) ||
                                  entry->type == kControllerSearch)) {
            return entry;
        }
    }
    return nullptr;
}

// Gives a free member to a controller, with the speech and script events that belong to the state.
void AssignMember(cAI_CoordinateInvestigate* self, uint8_t slot, int32_t memberId, const AIControllerEntry_t* entry)
{
    aAI_Controller* controller = entry->controller;
    const int32_t controllerType = entry->type;
    AIContactInfo_t* contact = GetContactInfo(self, self->enemyId);
    const bool isSeen = contact->sightLevel != kLevelNone;
    const bool isSeenWell = isSeen && contact->sightLevel > 2;

    bool playsSound = false;
    switch (self->state) {
    case kInvestigateListen:
        StartListening(self, slot, memberId, isSeen);
        break;
    case kInvestigateRun:
        StartRunning(self, slot, memberId, isSeen);
        break;
    case kInvestigateWalk:
        StartWalking(self, slot, memberId, isSeenWell);
        playsSound = true;
        break;
    }

    const bool memberHears =
        IsLevelAtLeast(AIEntity_t_GetHearingLevel_00420CF0(g_AiEntities_006E5B74[memberId]), 2);
    const int32_t hearing = contact->hearingLevel;
    const bool isHeard =
        memberHears || IsLevelAtLeast(hearing, 3) || (hearing == 2 && contact->observerId == memberId);
    if (isHeard && (controllerType <= kControllerGotoRun || controllerType == kControllerSearch)) {
        cAI_CoordinateInvestigate_UpdateTargetTracking_0045A670(self, memberId);
    }
    AIContactInfo_t_ClearValid_00427130(contact);
    DeleteAIContactInfo_004AF830(contact);

    aAI_Controller_AddEntity_0043C690(controller, memberId, 1);
    if (playsSound) {
        cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kWeaponSoundAlert,
                                                       g_AiPeds_006E5A70[memberId], self->enemyId);
    }
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, kSlotAssigned);
    aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, controllerType);
}

// ---- cAI_ObjectiveHuntEnemy ----

// Stops the current controller and takes back the member's calls for help.
void StopAndCancelRequests(cAI_ObjectiveHuntEnemy* self, AIEntity_t* member, int32_t memberId, bool hasRequests)
{
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    if (hasRequests && AT(int32_t, self, 0x288) != 0) {
        cAI_Manager_t_RemoveRequestsByOwner_007B4F10(&g_AiManager_006E5F78, memberId);
        AT(uint8_t, member, 0x22C) = 0;
    }
}

// Goes on to watch the entity the action was about, or else to investigate.
void FinishScriptedAction(cAI_ObjectiveHuntEnemy* self)
{
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    if (self->scriptedActionActive != 0) {
        cAI_ObjectiveHuntEnemy_StartWatchFromMember_004635F0(self, self->scriptedActionArg);
    } else {
        cAI_ObjectiveHuntEnemy_StartInvestigate_004634F0(self, self->scriptedCriteria, 0);
    }
}

}  // namespace

// One update of what the guards do about a known enemy.
// @fn 0x00458010 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_UpdateEnemy_00458010(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    switch (Enemy(self, enemyIndex).state) {
    case kEnemyCombat:
        UpdateEnemyCombat(self, enemyIndex);
        break;
    case kEnemyWeaponResponse:
        UpdateEnemyWeaponResponse(self, enemyIndex);
        break;
    case kEnemyApproach:
        UpdateEnemyApproach(self, enemyIndex);
        break;
    case kEnemyGotoPoint:
        UpdateEnemyGotoPoint(self, enemyIndex);
        break;
    case kEnemyGotoNode:
        UpdateEnemyGotoNode(self, enemyIndex);
        break;
    }
}

// When all members are free, one of them is given to the controller that goes to look. Members already
// busy go on following the target, and some seconds after one ran off its banter partner says a line.
// @fn 0x0045A9F0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_AssignMembers_0045A9F0(cAI_CoordinateInvestigate* self)
{
    if (self->count == 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);

    // Meant to find the free member nearest to the target, but once one is found no other is compared
    // with it, so this is the first free member.
    float nearestDistanceSq = 3.4028234663852886e+38f;
    int32_t nearestSlot = -1;
    bool isAnyBusy = false;
    for (uint8_t slot = 0; slot < kNumSlots && self->count != 0; ++slot) {
        const int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        const AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) != kSlotFree) {
            isAnyBusy = true;
            break;
        }
        const float distanceSq = DistanceSquared(self->targetPosition, PedPosition(member));
        if (nearestSlot == -1 && nearestDistanceSq > distanceSq) {
            nearestDistanceSq = distanceSq;
            nearestSlot = slot;
        }
    }

    uint8_t numVisited = 0;
    for (uint8_t slot = 0; slot < kNumSlots && numVisited != self->count; ++slot) {
        const int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        ++numVisited;
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        }

        if (!isAnyBusy && aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotFree && nearestSlot == slot) {
            const AIControllerEntry_t* entry = FindMoveController(self);
            if (entry) {
                AssignMember(self, slot, memberId, entry);
            }
        }

        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) != kSlotAssigned) {
            continue;
        }
        RestoreEntityStamina_00440800(memberId);
        if (IsLevelAtLeast(AIEntity_t_GetHearingLevel_00420CF0(member), 2)) {
            cAI_CoordinateInvestigate_UpdateTargetTracking_0045A670(self, memberId);
        }
        cAI_Manager_t_UpdateNearestUnseenPosition_00431CA0(&g_AiManager_006E5F78, PedPosition(member));

        int32_t& partnerSpeakTime = AT(int32_t, self, 0x384);
        if (self->state == kInvestigateRun && partnerSpeakTime != 0 &&
            cGEN_Timer_t_HasPassed_00569AB0(partnerSpeakTime)) {
            partnerSpeakTime = 0;
            const int32_t partnerId =
                cAI_BanterManager_t_FindBanterPartnerId_007B2A60(g_AiBanterManager_006E5DC0, memberId);
            if (partnerId != 0) {
                aAI_Controller_Speak_007B91B0(self, partnerId, kAnimPurposeNone, kPhrasePartnerReply);
            }
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// State 7 of the hunt: a member that found something calls for help and waits for the helpers. Then
// all go to watch the entity it found, or to investigate. Seeing or hearing the enemy ends the wait.
// @fn 0x007CA050 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateScriptedAction_007CA050(cAI_ObjectiveHuntEnemy* self,
                                                                     AIContactInfo_t* contact)
{
    const int32_t memberId = self->scriptedActionActive != 0 ? self->watchEntityId : self->investigatorId;
    AIEntity_t* member = memberId != 0 ? g_AiEntities_006E5B74[memberId] : nullptr;
    if (!member) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    const bool hasRequests = AT(uint8_t, member, 0x22C) != 0;

    const int32_t leaderId = LeaderId(self->pack);
    const int32_t targetId = cAI_Goal_t_GetTargetId_0045E9A0(self->goal);
    if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, targetId)) {
        StopAndCancelRequests(self, member, memberId, hasRequests);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, kHuntNone, kHuntKillEnemy, contact)) {
        StopAndCancelRequests(self, member, memberId, hasRequests);
        cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(self, contact);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, kHuntWatch, kHuntInvestigate, contact) &&
        cAI_ObjectiveHuntEnemy_AnyMemberMeetsCriteria_007C8900(self, kHuntWatch, kHuntInvestigate)) {
        StopAndCancelRequests(self, member, memberId, hasRequests);
        cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(self, contact);
        return;
    }
    if (self->count == 0) {
        return;
    }

    int32_t& helpCalled = AT(int32_t, self, 0x288);
    if (helpCalled == 0) {
        // The original passes the objective where a controller is expected; Speak does not use it.
        aAI_Controller_Speak_007B91B0(self, memberId, kAnimPurposeNone, kPhraseCallHelp);
        CAutoPed* ped = g_AiPeds_006E5A70[memberId];
        cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kWeaponSoundAlert, ped,
                                                       cAI_Goal_t_GetTargetId_0045E9A0(self->goal));
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        const int32_t expireTime = cGEN_Timer_t_GetTimeFromNow_00569B70(4);
        const int32_t requestType = self->scriptedActionActive == 0 ? 1 : 0;
        GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(member);
        const Vec4* position = (const Vec4*)AIEntity_t_GetPosition_0041D3F0(member);
        cAI_Manager_t_CreateRequests_00433D30(&g_AiManager_006E5F78, memberId, requestType, kRequestOpen, node,
                                              position, expireTime);
        helpCalled = 1;
        if (self->scriptedActionActive != 0) {
            AIEntity_t_FaceEntity_00422BB0(member, self->scriptedActionArg);
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    uint8_t index = 0;
    cAI_HelpRequest_t* request =
        cAI_Manager_t_GetRequestByOwner_00463B30(&g_AiManager_006E5F78, memberId, 0, &index);
    if (!request) {
        FinishScriptedAction(self);
        return;
    }

    // Wait until every helper is ready or its request has run out. A helper gets 6 seconds from the
    // moment it takes the request.
    bool isWaitOver = true;
    while (request) {
        int32_t& expireTime = AT(int32_t, request, 0x28);
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        const bool isSettled =
            request->state == kRequestReady ||
            (request->state == kRequestWaiting && cGEN_Timer_t_HasPassed_00569AB0(expireTime)) ||
            (request->state == kRequestOpen && cGEN_Timer_t_HasPassed_00569AB0(expireTime));
        if (!isSettled) {
            if (request->state == kRequestClaimed) {
                expireTime = cGEN_Timer_t_GetTimeFromNow_00569B70(6);
                request->state = kRequestWaiting;
            }
            if (self->scriptedActionActive != 0) {
                AIEntity_t_FaceEntity_00422BB0(member, self->scriptedActionArg);
            }
            isWaitOver = false;
        }
        request = cAI_Manager_t_GetRequestByOwner_00463B30(&g_AiManager_006E5F78, memberId, (uint8_t)(index + 1),
                                                           &index);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    if (!isWaitOver) {
        return;
    }

    // Send the helpers to the same place.
    index = 0;
    request = cAI_Manager_t_GetRequestByOwner_00463B30(&g_AiManager_006E5F78, memberId, 0, &index);
    while (request) {
        AT(int32_t, request, 0x28) = 0;
        if (self->scriptedActionActive != 0) {
            request->state = kRequestGotoWatched;
            AIEntity_t* watched = g_AiEntities_006E5B74[self->scriptedActionArg];
            if (watched) {
                request->node = AIEntity_t_GetCurrentNode_004204B0(watched);
                Vec4_t_Set_00414BF0(&request->position, AIEntity_t_GetPosition_0041D3F0(watched));
                request->active = 1;
            }
        } else {
            const cAI_Awareness_t* awareness = (const cAI_Awareness_t*)self->scriptedCriteria;
            request->state = kRequestGotoInvestigated;
            request->node = (GraphNode_t*)awareness->node;
            Vec4_t_Set_00414BF0(&request->position, awareness->position);
            request->active = 1;
        }
        request = cAI_Manager_t_GetRequestByOwner_00463B30(&g_AiManager_006E5F78, memberId, (uint8_t)(index + 1),
                                                           &index);
    }
    FinishScriptedAction(self);
}
