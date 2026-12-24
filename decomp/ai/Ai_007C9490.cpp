// Parts of the hunters' AI:
//  - cAI_ObjectiveHuntEnemy: the state machine of a hunt, and its Investigate and GotoPed states
//  - AiHearing_t: turning the sound an entity heard into a queued reaction
//  - AiKnownTarget_t: keeping the last known position of an enemy up to date
//  - AiVision_t: testing one target per turn, and the list of targets
//  - CMeleeTraits: the "training" and "default (balanced)" fighting styles
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiVisionRecord_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    LEVEL_NONE = 9,  // contact level: nothing seen or heard
    LEVEL_MAX = 4,

    AI_ID_PLAYER = 2,

    SENSE_HEARD = 1,
    EVIDENCE_HEARD = 1,

    MAX_TARGETS = 32,

    BODY_STATE_CRAWL = 0x45,  // CPedBodyAnim_t::currentState
    CLASS_MASK_PLAYER = 3,    // low bits of CEntity::classFlags

    // Codes for cGEN_Timer_t_GetTimeFromNow; negative ones are presets in milliseconds
    DURATION_250_MS = -3,
    DURATION_500_MS = -4,
};

// cAI_ObjectiveHuntEnemy::state
enum HuntState {
    HUNT_NONE = 0,
    HUNT_KILL_ENEMY = 1,
    HUNT_SEARCH = 2,
    HUNT_INVESTIGATE = 3,
    HUNT_BOUNDARY = 4,
    HUNT_WATCH = 5,
    HUNT_GOTO_PED = 6,
    HUNT_SCRIPTED_ACTION = 7,
    HUNT_FOLLOW_LEADER = 8,
};

extern "C" {
extern CPlayer* g_Player_00789490;
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

extern int32_t g_SoundAreaId_006E5944;          // area handed on with a heard sound (?)
extern int32_t g_AiIgnoreSight_006E6D60;        // hides the players from everyone's sight
extern int32_t g_AiIgnoreHearing_006E6D64;      // nobody hears the players while set
extern int32_t g_ForcedSightLevel_006E6D6C;     // handed out once as the result of the entity below
extern CEntity* g_ForcedSightEntity_006E6D70;
extern int32_t g_ForcedHearingLevel_006E6D74;   // the same for hearing
extern CEntity* g_ForcedHearingEntity_006E6D78;
extern int32_t g_HeardSoundCount_006E7B24;
extern int32_t g_ShareDarkNode_006E7B50;        // last random answer: may a far hunter guess the dark node?
extern uint8_t g_ShareDarkNodeRolls_006E7B54;   // rolls since the last "no"
extern int32_t g_ShareDarkNodeTime_006E7B58;    // when to roll again
extern int32_t g_VisionSwitch_006938FC;         // set while the AI only tests visibility
extern int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world
extern float g_SpottedRaiseDistance_00789560;   // within it, a spotted player counts as clearly seen
extern int32_t g_HearingLevelOffset_00789598;   // added to every heard level

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0041AFE0 st0(ecx,s0)
float Vec3Distance_0041AFE0(const Vec3* self, const Vec3* other);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* value);
// @abi 0x00419B70 eax(s0)
GraphNode_t* Graph_FindNearestNode_00419B70(const void* position);
// @abi 0x0041A3D0 eax(ecx)
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t duration);

// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, AIEntity_t* aiEntity);
// @abi 0x00537000 eax(s0,s1:b,s2,s3)
EnvironmentalExecution* FindInCylinder_00537000(const void* position, bool skipUsed, float extraRadius, float extraHeight);
// @abi 0x00537490 al()
uint8_t IsPlayerSpotted_00537490();
// @abi 0x0051D480 eax(ecx)
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x005A3F80 al(ecx)
bool CPlayer_IsAboveNearbyPeds_005A3F80(CPlayer* self);
// @abi 0x0059FB70 eax(ecx,s0)
Vec4* CPlayer_FindDropAhead_0059FB70(CPlayer* self, Vec4* out);

// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004204D0 eax(ecx)
GraphNode_t* AIEntity_t_FindDarkNeighbourNode_004204D0(AIEntity_t* self);
// @abi 0x004204F0 eax(ecx)
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x004205B0 eax(ecx)
int32_t AIEntity_t_HasPedFlag10_004205B0(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x00421170 eax(ecx)
word_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self);
// @abi 0x004226C0 st0(ecx)
float AIEntity_t_GetSightScale_004226C0(AIEntity_t* self);
// @abi 0x0043E000 void(ecx,s0,s1)
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);

// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427510 eax(ecx)
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427A00 eax(ecx)
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
// @abi 0x00427BA0 void(ecx,s0:b)
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
// @abi 0x00427F30 eax(ecx)
int32_t AITaskParams_t_GetSenseKind_00427F30(AITaskParams_t* self);

// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
// @abi 0x007BBD40 eax(s0)
AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info);

// @abi 0x00434950 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
// @abi 0x004B9DA0 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_GetEnemyPlayerActionFlag_004B9DA0(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x007B5560 al(ecx,s0,s1)
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* ids);

// @abi 0x00429F60 eax(ecx,s0,s1)
int32_t cAI_SoundManager_t_QueryHeardSound_00429F60(void* self, int32_t listenerId, word_t option);
// @abi 0x004288B0 eax(ecx,s0)
word_t cAI_SoundManager_t_IsHeardSoundFromWeapon_004288B0(void* self, int32_t* targetId);
// @abi 0x00428870 void(ecx,s0,s1,s2,s3,s4)
void cAI_SoundManager_t_GetHeardSound_00428870(void* self, int32_t* level, int32_t* sourceId, const Vec4** position,
                                               float* distance, int32_t* forwardPath);

// @abi 0x0045E9A0 eax(ecx)
word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x004134CC eax(ecx,s0)
int32_t aAI_EntityIDArray_Contains_004134CC(aAI_EntityIDArray* self, int32_t entityId);
// @abi 0x00440F70 al(ecx,s0)
uint8_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, int32_t* ids);
// @abi 0x00441240 eax(ecx)
word_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self);
// @abi 0x00468A80 eax(ecx)
word_t cAI_Subpack_GetIdleValueC_00468A80(cAI_Subpack* self);
// @abi 0x00468A90 eax(ecx)
word_t cAI_Subpack_GetIdleValueB_00468A90(cAI_Subpack* self);
// @abi 0x00468AA0 eax(ecx)
word_t cAI_Subpack_GetIdleValueA_00468AA0(cAI_Subpack* self);

// @abi 0x0045DCC0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x00463210 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_ConsumeInvestigateDone_00463210(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00463400 void(ecx,s0,s1)
void cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(cAI_ObjectiveHuntEnemy* self, int32_t reversePath, int32_t areaId);
// @abi 0x004638D0 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_FindUnassignedMember_004638D0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00463940 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_IsEnemyVisibleAndAlert_00463940(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464480 void(ecx)
void cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464550 void(ecx)
void cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464560 void(ecx)
void cAI_ObjectiveHuntEnemy_CaptureInvestigateResult_00464560(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00464840 eax(ecx,s0)
int32_t cAI_ObjectiveHuntEnemy_IsMemberNearVisibleEnemy_00464840(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x00464910 void(ecx)
void cAI_ObjectiveHuntEnemy_AssignInterceptTargets_00464910(cAI_ObjectiveHuntEnemy* self);
// @abi 0x00465780 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x004658C0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_GoKillEnemyFromInvestigate_004658C0(cAI_ObjectiveHuntEnemy* self,
                                                                const AIContactInfo_t* contact);
// @abi 0x00465BF0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateNone_00465BF0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x00469360 eax(ecx,s0,s1,s2)
int32_t cAI_ObjectiveHuntEnemy_TestTransition_00469360(cAI_ObjectiveHuntEnemy* self, int32_t from, int32_t to,
                                                       AIContactInfo_t* contact);
// @abi 0x0046E3A0 void(ecx)
void cAI_ObjectiveHuntEnemy_StartInvestigateTimer_0046E3A0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x004AA4A0 void(ecx)
void cAI_ObjectiveHuntEnemy_NotifyInvestigatorTargetSeen_004AA4A0(cAI_ObjectiveHuntEnemy* self);
// @abi 0x004AF260 void(ecx)
void cAI_ObjectiveHuntEnemy_StopGotoPedState_004AF260(cAI_ObjectiveHuntEnemy* self);
// @abi 0x004CD920 void(ecx)
void cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7B30 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_AreMembersInAllowedAreas_007C7B30(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C7D10 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C8240 eax(ecx)
int32_t cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8720 eax(ecx,s0,s1,s2,s3)
int32_t cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact,
                                                       int32_t searchType, int32_t reversePath, int32_t keepMembers);
// @abi 0x007C8860 void(ecx)
void cAI_ObjectiveHuntEnemy_FinishInvestigate_007C8860(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8900 eax(ecx,s0,s1)
int32_t cAI_ObjectiveHuntEnemy_AnyMemberMeetsCriteria_007C8900(cAI_ObjectiveHuntEnemy* self, int32_t from, int32_t to);
// @abi 0x007C8A20 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateBoundaryState_007C8A20(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C8C00 void(ecx)
void cAI_ObjectiveHuntEnemy_UpdateBoundaryAlarm_007C8C00(cAI_ObjectiveHuntEnemy* self);
// @abi 0x007C8DB0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateKillEnemy_007C8DB0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C9140 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateSearch_007C9140(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C9290 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateBoundary_007C9290(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007C9AF0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateWatch_007C9AF0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007CA050 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateScriptedAction_007CA050(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
// @abi 0x007CA7F0 void(ecx,s0)
void cAI_ObjectiveHuntEnemy_UpdateFollowLeader_007CA7F0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);

// @abi 0x00404380 void(ecx,s0,s1)
void AiHearing_t_QueueHeardEntity_00404380(AiHearing_t* self, int32_t heardId, int32_t enemyId);
// @abi 0x0046B220 void(ecx,s0,s1,s2,s3,s4,s5)
void AiHearing_t_QueuePendingSound_0046B220(AiHearing_t* self, int32_t level, GraphNode_t* node, const Vec4* position,
                                            int32_t areaId, int32_t forwardPath, int32_t sourceId);
// @abi 0x0046B300 void(ecx,s0,s1)
void AiHearing_t_QueuePendingReaction_0046B300(AiHearing_t* self, int32_t level, const Vec4* position);
// @abi 0x0046B550 eax(ecx,s0,s1,s2)
Vec4* AiHearing_t_ResolveSoundNode_0046B550(AiHearing_t* self, Vec4* outPosition, const Vec4* source,
                                            GraphNode_t** outNode);

// @abi 0x0046BC20 void(ecx)
void AiKnownTarget_t_ClearSharedState_0046BC20(AiKnownTarget_t* self);
// @abi 0x0046BC50 void(ecx)
void AiKnownTarget_t_ClearEvidence_0046BC50(AiKnownTarget_t* self);
// @abi 0x0046BC80 void(ecx)
void AiKnownTarget_t_ClearPrediction_0046BC80(AiKnownTarget_t* self);
// @abi 0x0046BCA0 void(ecx)
void AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(AiKnownTarget_t* self);
// @abi 0x0046BD30 void(ecx)
void AiKnownTarget_t_ClearPendingArea_0046BD30(AiKnownTarget_t* self);
// @abi 0x0046C080 void(ecx)
void AiKnownTarget_t_StartShareTimer_0046C080(AiKnownTarget_t* self);
// @abi 0x0046C240 void(ecx)
void AiKnownTarget_t_ClearShareState_0046C240(AiKnownTarget_t* self);
// @abi 0x0046C600 eax(ecx)
int32_t AiKnownTarget_t_IsLastPositionWrong_0046C600(AiKnownTarget_t* self);

// @abi 0x004A89C0 st0(ecx)
float CVision_t_GetViewDistance_004A89C0(CVision_t* self);
// @abi 0x004AA7A0 eax(ecx,s0,s1)
int32_t CVision_t_SeePed_004AA7A0(CVision_t* self, CPed* ped, float distanceScale);
// @abi 0x004665C0 void(ecx,s0)
void AiVision_t_AddTarget_004665C0(AiVision_t* self, int32_t entityId);
// @abi 0x0046D6D0 void(ecx,s0:b)
void AiVision_t_ClearRecordPosition_0046D6D0(AiVision_t* self, uint8_t index);
// @abi 0x0046D750 eax(ecx)
int32_t AiVision_t_IsRecordForgotten_0046D750(AiVision_t* self);
// @abi 0x0046DB60 void(ecx,s0:b)
void AiVision_t_RemoveRecordAt_0046DB60(AiVision_t* self, uint8_t index);
// @abi 0x0046DBF0 eax(ecx)
int32_t AiVision_t_IsCurrentTargetClose_0046DBF0(AiVision_t* self);
// @abi 0x0046DCB0 eax(ecx,s0)
int32_t AiVision_t_CanSeePed_0046DCB0(AiVision_t* self, CAutoPed* ped);
// @abi 0x0046E130 void(ecx)
void AiVision_t_ClearAllRecords_0046E130(AiVision_t* self);
// @abi 0x004893C0 void(ecx)
void AiVision_t_UpdateRecordTimer_004893C0(AiVision_t* self);

// @abi 0x0046E980 void(ecx,s0,s1,s2,s3,s4,s5,s6)
void CMeleeTraits_SetAttackWeights_0046E980(CMeleeTraits* self, int32_t lastAction, float weight0, float quick, float hard,
                                            float grapple, float block, float unused6);
// @abi 0x0046EB90 void(ecx,s0,s1,s2,s3)
void CMeleeTraits_SetStanceWeights_0046EB90(CMeleeTraits* self, float a1, float a2, float a3, float a4);
// @abi 0x0046EBC0 void(ecx,s0,s1,s2,s3,s4)
void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5);
// @abi 0x0046EC00 void(ecx,s0,s1,s2,s3,s4,s5)
void CMeleeTraits_SetRangeParams_0046EC00(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5, float a6);
// @abi 0x0046EC40 void(ecx,s0,s1,s2)
void CMeleeTraits_SetDelayParams_0046EC40(CMeleeTraits* self, float a1, float a2, float a3);
}

// Where an entity stands (in its clump's frame).
static inline const Vec4* FramePosition(const CEntity* entity)
{
    return &AT(const Vec4, *(uint8_t**)entity->clump, 0x70);
}

// The same, null without an entity.
static inline const Vec4* EntityPosition(const CEntity* entity)
{
    return entity ? FramePosition(entity) : nullptr;
}

static inline void StorePosition(float* to, const Vec4* from)
{
    to[0] = from->x;
    to[1] = from->y;
    to[2] = from->z;
    to[3] = from->w;
}

// ---- cAI_ObjectiveHuntEnemy ----

// The header calls +54 "pack", but it is the AI entity that leads the pack.
static inline int32_t LeaderId(const cAI_ObjectiveHuntEnemy* self)
{
    return ((AIEntity_t*)self->pack)->id;
}

static inline int32_t TargetId(const cAI_ObjectiveHuntEnemy* self)
{
    return (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
}

static inline bool IsTargetStillEnemy(const cAI_ObjectiveHuntEnemy* self)
{
    int32_t leaderId = LeaderId(self);
    int32_t targetId = TargetId(self);
    return cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, targetId) != 0;
}

// Ends the investigation without an attack.
static inline void AbandonInvestigation(cAI_ObjectiveHuntEnemy* self)
{
    cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(self);
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
}

// The investigation found the enemy: store its result, tell the investigator and attack.
static inline void AttackAfterInvestigation(cAI_ObjectiveHuntEnemy* self, int32_t reversePath, int32_t areaId)
{
    cAI_ObjectiveHuntEnemy_FinishInvestigate_007C8860(self);
    cAI_ObjectiveHuntEnemy_NotifyInvestigatorTargetSeen_004AA4A0(self);
    cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(self);
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, reversePath, areaId);
}

// One turn of state 3: a member looks into something suspicious. Goes on to attack, to the boundary, to a
// search, or back to following the leader.
// @fn 0x007C9490 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateInvestigate_007C9490(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact)
{
    if (self->count == 0 && cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(self)) {
        AbandonInvestigation(self);
        return;
    }
    if (!IsTargetStillEnemy(self)) {
        AbandonInvestigation(self);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_ConsumeInvestigateDone_00463210(self)) {
        AttackAfterInvestigation(self, 1, 1);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_INVESTIGATE, HUNT_KILL_ENEMY, contact) ||
        cAI_ObjectiveHuntEnemy_IsMemberNearVisibleEnemy_00464840(self, contact)) {
        AttackAfterInvestigation(self, 0, 0);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_IsEnemyVisibleAndAlert_00463940(self)) {
        cAI_ObjectiveHuntEnemy_GoKillEnemyFromInvestigate_004658C0(self, contact);
        return;
    }
    if (self->followLeader && cAI_ObjectiveHuntEnemy_AreMembersInAllowedAreas_007C7B30(self)) {
        cAI_ObjectiveHuntEnemy_FinishInvestigate_007C8860(self);
        cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(self);
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(self, contact);
        return;
    }

    // Once nobody observed the enemy for a turn, a new observer from this subpack starts the attack, unless
    // it is the member that is still waiting for an assignment.
    int32_t observerId = contact->observerId;
    if (observerId == 0) {
        AT(int32_t, self, 0x258) = 1;
    }
    if (AT(int32_t, self, 0x258) != 0 &&
        cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_NONE, HUNT_INVESTIGATE, contact) &&
        observerId != cAI_ObjectiveHuntEnemy_FindUnassignedMember_004638D0(self) &&
        aAI_EntityIDArray_Contains_004134CC((aAI_EntityIDArray*)self->subpack, observerId)) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        return;
    }

    if (!aAI_Objective_TakeDirty_00441240(self)) {
        return;
    }
    // The coordinator is finished.
    cAI_ObjectiveHuntEnemy_CaptureInvestigateResult_00464560(self);
    cAI_ObjectiveHuntEnemy_ReleaseInvestigateSlot_004CD920(self);
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    cAI_ObjectiveHuntEnemy_StartInvestigateTimer_0046E3A0(self);
    if (self->investigateReached) {
        self->investigateReached = 0;
        if (self->investigateValue33C) {
            self->investigateValue33C = 0;
            cAI_ObjectiveHuntEnemy_NotifyInvestigatorTargetSeen_004AA4A0(self);
            cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
            return;
        }
        int32_t searchType = (int32_t)cAI_Subpack_GetIdleValueB_00468A90(self->subpack);
        cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(self, contact, searchType, 0, 1);
    } else if (self->investigateFound) {
        self->investigateFound = 0;
        int32_t searchType = (int32_t)cAI_Subpack_GetIdleValueA_00468AA0(self->subpack);
        cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(self, contact, searchType, 0, 1);
    } else {
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
    }
}

// One turn of state 6: walking to another character. Attacks or investigates when there is reason to; on
// arrival a search starts around the node that was the goal.
// @fn 0x007C9DA0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateGotoPed_007C9DA0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact)
{
    if (!IsTargetStillEnemy(self)) {
        cAI_ObjectiveHuntEnemy_StopGotoPedState_004AF260(self);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_NONE, HUNT_KILL_ENEMY, contact)) {
        cAI_ObjectiveHuntEnemy_StopGotoPedState_004AF260(self);
        cAI_ObjectiveHuntEnemy_OnEnemySpotted_007C7D10(self, contact);
        cAI_ObjectiveHuntEnemy_StartKillEnemy_00463400(self, 0, 0);
        return;
    }
    // Uses the criteria of the Watch state.
    if (cAI_ObjectiveHuntEnemy_TestTransition_00469360(self, HUNT_WATCH, HUNT_INVESTIGATE, contact) &&
        cAI_ObjectiveHuntEnemy_AnyMemberMeetsCriteria_007C8900(self, HUNT_WATCH, HUNT_INVESTIGATE)) {
        cAI_ObjectiveHuntEnemy_StopGotoPedState_004AF260(self);
        cAI_ObjectiveHuntEnemy_TryInvestigate_00465780(self, contact);
        return;
    }
    if (aAI_Objective_TakeDirty_00441240(self)) {
        cAI_ObjectiveHuntEnemy_StopGotoPedState_004AF260(self);
        AIContactInfo_t* goal = AllocFactIfNull_007BBD40(nullptr);
        goal->node = (GraphNode_t*)self->gotoNode;
        int32_t searchType = (int32_t)cAI_Subpack_GetIdleValueC_00468A80(self->subpack);
        cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(self, goal, searchType, 1, 0);
        AIContactInfo_t_ClearValid_00427130(goal);
        DeleteAIContactInfo_004AF830(goal);
    }
}

// What the leader knows about the enemy; an empty contact when it knows nothing.
static inline AIContactInfo_t* GetContact(int32_t leaderId, int32_t enemyId)
{
    AIContactInfo_t* contact = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId, &g_AiContactInfo_006E4AFC);
    return contact ? contact : AllocFactIfNull_007BBD40(nullptr);
}

// The hunt is over: the subpack's members no longer count the target as visible. Members in alert state 3
// and those with only value100 set keep it.
static inline void ForgetTargetVisibility(cAI_ObjectiveHuntEnemy* self)
{
    int32_t memberIds[MAX_TARGETS];
    uint8_t memberCount = aAI_Objective_GetSubpackEntityIds_00440F70(self, memberIds);
    int32_t targetId = TargetId(self);
    for (uint32_t i = 0; i < memberCount; i++) {
        AIEntity_t* member = g_AiEntities_006E5B74[memberIds[i]];
        if (member && !AIEntity_t_IsInAlertState3_00421170(member) && (member->value100 == 0 || member->onGuard != 0)) {
            AIEntity_t_SetEnemyVisible_0043E000(member, targetId, 0);
        }
    }
}

// One turn of the hunt: updates the boundary and its alarm, then runs the current state.
// @fn 0x00466640 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateState_00466640(cAI_ObjectiveHuntEnemy* self)
{
    int32_t leaderId = LeaderId(self);
    int32_t enemyId = TargetId(self);
    AIContactInfo_t* contact = GetContact(leaderId, enemyId);

    int32_t alarmBefore = self->boundaryAlarm;
    cAI_ObjectiveHuntEnemy_UpdateBoundaryState_007C8A20(self, contact);
    cAI_ObjectiveHuntEnemy_UpdateBoundaryAlarm_007C8C00(self);
    if (alarmBefore != 0 && self->boundaryAlarm == 0) {
        // The alarm just ended, which may have changed what the leader knows.
        AIContactInfo_t_ClearValid_00427130(contact);
        DeleteAIContactInfo_004AF830(contact);
        contact = GetContact(leaderId, enemyId);
    }

    bool wasBusy = self->state != HUNT_NONE;
    switch (self->state) {
    case HUNT_NONE:
        cAI_ObjectiveHuntEnemy_UpdateNone_00465BF0(self, contact);
        break;
    case HUNT_KILL_ENEMY:
        cAI_ObjectiveHuntEnemy_UpdateKillEnemy_007C8DB0(self, contact);
        break;
    case HUNT_SEARCH:
        cAI_ObjectiveHuntEnemy_UpdateSearch_007C9140(self, contact);
        break;
    case HUNT_INVESTIGATE:
        cAI_ObjectiveHuntEnemy_UpdateInvestigate_007C9490(self, contact);
        break;
    case HUNT_BOUNDARY:
        cAI_ObjectiveHuntEnemy_UpdateBoundary_007C9290(self, contact);
        break;
    case HUNT_WATCH:
        cAI_ObjectiveHuntEnemy_UpdateWatch_007C9AF0(self, contact);
        break;
    case HUNT_GOTO_PED:
        cAI_ObjectiveHuntEnemy_UpdateGotoPed_007C9DA0(self, contact);
        break;
    case HUNT_SCRIPTED_ACTION:
        cAI_ObjectiveHuntEnemy_UpdateScriptedAction_007CA050(self, contact);
        break;
    case HUNT_FOLLOW_LEADER:
        cAI_ObjectiveHuntEnemy_UpdateFollowLeader_007CA7F0(self, contact);
        break;
    }
    AIContactInfo_t_ClearValid_00427130(contact);
    DeleteAIContactInfo_004AF830(contact);

    if (TargetId(self) == AI_ID_PLAYER) {
        cAI_ObjectiveHuntEnemy_AssignInterceptTargets_00464910(self);
    }
    if (self->state == HUNT_NONE && wasBusy) {
        ForgetTargetVisibility(self);
    }
}

// ---- AiHearing_t ----

// The heard level after the global offset and the listener's own reduction (+29C). A result above 4
// (a negative reduction) is not used: the level then stays as it was.
static inline int32_t AdjustHeardLevel(int32_t level, const AIEntity_t* listener)
{
    int32_t adjusted = level + g_HearingLevelOffset_00789598;
    if (adjusted < 0) {
        adjusted = 0;
    } else if (adjusted >= LEVEL_MAX) {
        adjusted = LEVEL_MAX;
    }
    adjusted -= AT(int32_t, listener, 0x29C);
    if (adjusted < 0) {
        adjusted = 0;
    }
    return adjusted > LEVEL_MAX ? level : adjusted;
}

// Asks the sound manager what the entity hears and queues the reaction to it. With reactOnly the
// sound is not reported, only the reaction; evenIfDeaf (low byte) ignores deafness.
// @fn 0x0046B670 void(ecx,s0,s1)
extern "C" void AiHearing_t_ProcessSounds_0046B670(AiHearing_t* self, word_t reactOnly, word_t evenIfDeaf)
{
    AIEntity_t* listener = (AIEntity_t*)self->entity;
    CEntity* listenerPed = cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, listener);
    if ((self->deaf && (uint8_t)evenIfDeaf == 0) ||
        !cAI_SoundManager_t_QueryHeardSound_00429F60(g_AiSoundManager_006E4B28, listener->id, AT(word_t, self, 0xC))) {
        AT(CAutoPed*, listenerPed, 0xF64) = nullptr;
        return;
    }

    int32_t weaponTargetId = 0;
    bool fromWeapon =
        cAI_SoundManager_t_IsHeardSoundFromWeapon_004288B0(g_AiSoundManager_006E4B28, &weaponTargetId) != 0;
    int32_t level = LEVEL_NONE;
    int32_t sourceId = 0;
    const Vec4* soundPosition = nullptr;
    float distance = 0.0f;
    int32_t forwardPath = 0;
    cAI_SoundManager_t_GetHeardSound_00428870(g_AiSoundManager_006E4B28, &level, &sourceId, &soundPosition, &distance,
                                              &forwardPath);

    if (g_ForcedHearingEntity_006E6D78 && listenerPed == g_ForcedHearingEntity_006E6D78) {
        level = g_ForcedHearingLevel_006E6D74;
        g_ForcedHearingEntity_006E6D78 = nullptr;
        g_ForcedHearingLevel_006E6D74 = LEVEL_NONE;
    }
    if (level != LEVEL_NONE) {
        level = AdjustHeardLevel(level, listener);
    }

    if (fromWeapon) {
        if (reactOnly == 0 && !AIEntity_t_HasPedFlag10_004205B0(listener)) {
            AIEntity_t_SetEnemyVisible_0043E000(listener, weaponTargetId, 1);
            AiHearing_t_QueueHeardEntity_00404380(self, sourceId, weaponTargetId);
        }
        return;
    }

    Vec4 position = *soundPosition;
    int32_t leaderId = listener->leaderId;
    if (leaderId == 0) {
        return;
    }
    g_HeardSoundCount_006E7B24 += 1;

    // A sound without a source is blamed on the player.
    bool sourceUnknown = false;
    if (sourceId == 0) {
        sourceId = AI_ID_PLAYER;
        sourceUnknown = true;
        if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                                AI_ID_PLAYER)) {
            return;
        }
    }
    if (g_AiIgnoreHearing_006E6D64 != 0 && IsPlayerIdentifier_0040FAA2(sourceId)) {
        return;
    }
    if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, sourceId)) {
        return;
    }

    int32_t areaId = g_SoundAreaId_006E5944;
    if (reactOnly == 0) {
        GraphNode_t* node = nullptr;
        if (sourceUnknown) {
            Vec4 resolved;
            position = *AiHearing_t_ResolveSoundNode_0046B550(self, &resolved, &position, &node);
        } else {
            node = AIEntity_t_GetCurrentNode_004204B0(g_AiEntities_006E5B74[sourceId]);
        }
        AiHearing_t_QueuePendingSound_0046B220(self, level, node, &position, areaId, forwardPath, sourceId);
        AT(CAutoPed*, listenerPed, 0xF64) = g_AiPeds_006E5A70[sourceId];

        // The loudest sounds give the source away at any distance (without an area), others within 15 m.
        bool noticed = false;
        if (level == LEVEL_MAX && areaId == 0) {
            noticed = true;
        } else if (level >= 2) {
            const Vec3* listenerPosition = AIEntity_t_GetPosition_0041D3F0(listener);
            noticed = Vec3DistanceSquared_00415C60((const Vec3*)&position, listenerPosition) < 225.0f;
        }
        if (noticed) {
            AIEntity_t_SetEnemyVisible_0043E000(listener, sourceId, 1);
        }
    }
    AiHearing_t_QueuePendingReaction_0046B300(self, level, &position);
}

// ---- AiKnownTarget_t ----

// Takes the last known node and position from a member's report. When the report is about a sound right
// where the player is, the position is guessed instead: below the drop ahead of the player if he stands
// above the others, else an execution spot close by.
// @fn 0x0046C250 void(ecx,s0)
extern "C" void AiKnownTarget_t_UpdateLastKnownFromReport_0046C250(AiKnownTarget_t* self, AITaskParams_t* report)
{
    if (AT(int32_t, self, 0x54) != 0) {
        return;
    }
    void* node = AITaskParams_t_GetNode_00427330(report);
    const Vec4* position = AITaskParams_t_GetPosition_00427510(report);
    if (self->lastKnownNode) {
        Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&moved, position, self->lastKnownPos);
        if (Vec3_LengthSquared_0060DA30(&moved) > 64.0f) {
            AiKnownTarget_t_ClearPrediction_0046BC80(self);
        }
    }
    self->lastKnownNode = node;
    StorePosition(self->lastKnownPos, position);
    self->positionPredicted = 0;

    if (AITaskParams_t_GetSenseKind_00427F30(report) == SENSE_HEARD &&
        AITaskParams_t_GetContactLevel_00427A00(report) != LEVEL_NONE) {
        Vec4 heardPosition = *AITaskParams_t_GetPosition_00427510(report);
        Vec4 playerPosition = *FramePosition(g_Player_00789490);
        if (Vec3DistanceSquared_00415C60((const Vec3*)&heardPosition, (const Vec3*)&playerPosition) < 1.0f &&
            CPlayer_IsAboveNearbyPeds_005A3F80(g_Player_00789490)) {
            Vec4 drop;
            CPlayer_FindDropAhead_0059FB70(g_Player_00789490, &drop);
            if (Vec3_Length_0060DA40((const Vec3*)&drop) > 0.0f) {
                StorePosition(self->lastKnownPos, &drop);
                self->lastKnownNode = Graph_FindNearestNode_00419B70(self->lastKnownPos);
                self->positionPredicted = 1;
                AT(int32_t, self, 0xC8) = 0;
                return;
            }
        }

        float extraRadius = 1.0f;
        float extraHeight = 1.0f;
        if (GraphNode_t_IsDark_0041A3D0((GraphNode_t*)CAutoPed_GetCurrentNavNode_0051D480(g_Player_00789490))) {
            extraRadius = 7.5f;
            extraHeight = 2.0f;
        }
        EnvironmentalExecution* spot = FindInCylinder_00537000(position, true, extraRadius, extraHeight);
        if (spot) {
            Vec4_t_Set_00414BF0(self->lastKnownPos, FramePosition(spot));
            self->lastKnownNode = (void*)spot->navNode;
            AITaskParams_t_SetReversePath_004275E0(report, 1);
            AITaskParams_t_SetAreaId_00427BA0(report, 0);
            self->positionPredicted = 1;
        }
    }
    AT(int32_t, self, 0xC8) = 0;
}

// The target slipped into the dark: forget that it was visible, and the evidence.
static inline void LoseSight(AiKnownTarget_t* self)
{
    self->visible = 0;
    self->loseSightTime = 0;
    AiKnownTarget_t_ClearShareState_0046C240(self);
    AiKnownTarget_t_ClearEvidence_0046BC50(self);
    AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(self);
    AiKnownTarget_t_ClearPendingArea_0046BD30(self);
}

// Rolls (at most once per half second, all targets together) whether a hunter that is far away may know
// the dark node: 2 in 3, but "no" at the latest after 5 rolls.
static inline void RollShareDarkNode()
{
    if (g_ShareDarkNodeTime_006E7B58 != 0 && !cGEN_Timer_t_HasPassed_00569AB0(g_ShareDarkNodeTime_006E7B58)) {
        return;
    }
    if (g_ShareDarkNodeRolls_006E7B54 < 5) {
        g_ShareDarkNode_006E7B50 = (uint32_t)Random_00401000() % 100 >= 33 ? 1 : 0;
    } else {
        g_ShareDarkNode_006E7B50 = 0;
    }
    int32_t nextRoll = cGEN_Timer_t_GetTimeFromNow_00569B70(DURATION_500_MS);
    g_ShareDarkNodeRolls_006E7B54 += 1;
    g_ShareDarkNodeTime_006E7B58 = nextRoll;
    if (g_ShareDarkNode_006E7B50 == 0) {
        g_ShareDarkNodeRolls_006E7B54 = 0;
    }
}

// The target went out of sight this turn. If there is a dark node next to it, the hunter that saw it last
// either knows that this is where it went, or loses it at once.
static inline void OnTargetOutOfSight(AiKnownTarget_t* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    AT(int32_t, self, 0x44) = cGEN_Timer_t_GetTimeFromNow_00569B70(DURATION_250_MS);
    cGEN_Timer_t_Dtor_00569B60(&timer);

    AIEntity_t* target = g_AiEntities_006E5B74[self->entityId];
    GraphNode_t* darkNode = AIEntity_t_FindDarkNeighbourNode_004204D0(target);
    if (darkNode) {
        bool far = false;
        bool knowsNode = false;
        AIEntity_t* observer = g_AiEntities_006E5B74[self->evidenceSourceId];
        if (observer) {
            cGEN_Timer_t rollTimer;
            cGEN_Timer_t_Ctor_00569A90(&rollTimer);
            RollShareDarkNode();
            const Vec4* observerPosition = EntityPosition(g_AiPeds_006E5A70[observer->id]);
            const Vec4* targetPosition = EntityPosition(g_AiPeds_006E5A70[target->id]);
            knowsNode = true;
            if (Vec3DistanceSquared_00415C60((const Vec3*)targetPosition, (const Vec3*)observerPosition) > 144.0f) {
                far = true;
                knowsNode = g_ShareDarkNode_006E7B50 != 0;
            }
            cGEN_Timer_t_Dtor_00569B60(&rollTimer);
        }
        if (knowsNode) {
            AT(int32_t, self, 0x38) = 1;
            self->lastKnownNode = darkNode;
            StorePosition(self->lastKnownPos, (const Vec4*)darkNode);  // a node starts with its position
            AiKnownTarget_t_StartShareTimer_0046C080(self);
        } else {
            LoseSight(self);
            if (far) {
                self->darkNodeChecked = 1;
            }
        }
    }
    AT(int32_t, self, 0x5C) = 1;
}

// Once a turn: follows the target from being seen (+40 this turn, +3C the turn before) to hiding in the
// dark, and refreshes the last known position when the share time is over. keepSight stops a target in
// the dark from being lost.
// @fn 0x0046C740 void(ecx,s0)
extern "C" void AiKnownTarget_t_UpdateSharing_0046C740(AiKnownTarget_t* self, word_t keepSight)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);

    if (AT(int32_t, self, 0x40) != 0) {
        AiKnownTarget_t_ClearSharedState_0046BC20(self);
        AT(int32_t, self, 0x44) = 0;
    } else if (AT(int32_t, self, 0x3C) != 0) {
        OnTargetOutOfSight(self);
    } else if (AT(int32_t, self, 0x38) == 0) {
        if (!self->hasEvidence || self->evidenceKind != EVIDENCE_HEARD) {
            cGEN_Timer_t hideTimer;
            cGEN_Timer_t_Ctor_00569A90(&hideTimer);
            int32_t hideTime = AT(int32_t, self, 0x44);
            if (hideTime != 0 && cGEN_Timer_t_HasPassed_00569AB0(hideTime) &&
                AIEntity_t_FindDarkNeighbourNode_004204D0(g_AiEntities_006E5B74[self->entityId]) && keepSight == 0) {
                LoseSight(self);
            }
            cGEN_Timer_t_Dtor_00569B60(&hideTimer);
        }
    } else if (AT(int32_t, self, 0x58) != 0 &&
               !AIEntity_t_IsHoldingWeapon_004204F0(g_AiEntities_006E5B74[self->entityId])) {
        AT(int32_t, self, 0x4C) = 1;
    }

    if (self->shareTime != 0 && cGEN_Timer_t_HasPassed_00569AB0(self->shareTime)) {
        int32_t entityId = self->entityId;
        self->shareTime = 0;
        AIEntity_t* target = g_AiEntities_006E5B74[entityId];
        GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(target);
        // Not checked for null, as in the original.
        const Vec4* position = EntityPosition(g_AiPeds_006E5A70[target->id]);
        self->lastKnownNode = node;
        StorePosition(self->lastKnownPos, position);
    }
    if (AiKnownTarget_t_IsLastPositionWrong_0046C600(self)) {
        AT(int32_t, self, 0x38) = 1;
    }

    // What was true this turn becomes "the turn before".
    AT(int32_t, self, 0x3C) = AT(int32_t, self, 0x40);
    AT(int32_t, self, 0x40) = 0;
    AT(int32_t, self, 0x5C) = AT(int32_t, self, 0x58);
    if (AT(int32_t, self, 0x58) == 0) {
        self->darkNodeChecked = 0;
    }
    AT(int32_t, self, 0x58) = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- AiVision_t ----

static inline AiVisionRecord_t* Records(AiVision_t* self)
{
    return (AiVisionRecord_t*)self->records;
}

static inline AiVisionRecord_t* CurrentRecord(AiVision_t* self)
{
    return &Records(self)[self->currentIndex];
}

// How well the viewer sees the target right now (9 = not at all). A player that does something
// conspicuous, or is spotted at close range, counts as at least level 3.
static inline int32_t LookAtTarget(AiVision_t* self, AIEntity_t* target, CAutoPed* targetPed, int32_t leaderId,
                                   int32_t targetId)
{
    AIEntity_t* viewer = (AIEntity_t*)self->entity;
    float range = (float)(CVision_t_GetViewDistance_004A89C0((CVision_t*)self->eyeData) + 2.0);
    const Vec3* viewerPosition = AIEntity_t_GetPosition_0041D3F0(viewer);
    if (viewerPosition) {
        const Vec3* targetPosition = AIEntity_t_GetPosition_0041D3F0(target);
        if (targetPosition) {
            float distanceSquared = Vec3DistanceSquared_00415C60(viewerPosition, targetPosition);
            float rangeSquared = (float)((double)range * range);
            if (!(rangeSquared > distanceSquared)) {
                return LEVEL_NONE;
            }
        }
    }
    if (!AiVision_t_CanSeePed_0046DCB0(self, targetPed)) {
        return LEVEL_NONE;
    }

    int32_t savedSwitch = g_VisionSwitch_006938FC;
    bool savedWorldResult = g_UnloadedWorldResult_00704FF8 != 0;
    g_VisionSwitch_006938FC = 1;
    g_UnloadedWorldResult_00704FF8 = 1;
    float sightScale = AIEntity_t_GetSightScale_004226C0(viewer);
    int32_t level = CVision_t_SeePed_004AA7A0((CVision_t*)self->eyeData, targetPed, sightScale);
    int32_t forcedLevel = g_ForcedSightLevel_006E6D6C;
    CEntity* forcedEntity = g_ForcedSightEntity_006E6D70;
    g_UnloadedWorldResult_00704FF8 = savedWorldResult;
    if (forcedEntity &&
        forcedEntity == cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, viewer)) {
        level = forcedLevel;
        g_ForcedSightEntity_006E6D70 = nullptr;
        g_ForcedSightLevel_006E6D6C = LEVEL_NONE;
    }

    if ((targetPed->classFlags & CLASS_MASK_PLAYER) == CLASS_MASK_PLAYER) {
        bool conspicuous = AT(int32_t, targetPed->m_pBodyAnim, 0x150) == BODY_STATE_CRAWL &&
                           cAI_LeaderMemoryManager_t_GetEnemyPlayerActionFlag_004B9DA0(
                               g_AiLeaderMemoryManager_006E6D80, leaderId, targetId);
        if (!conspicuous && IsPlayerSpotted_00537490()) {
            const Vec3* targetPosition = AIEntity_t_GetPosition_0041D3F0(target);
            conspicuous =
                g_SpottedRaiseDistance_00789560 > Vec3Distance_0041AFE0(viewerPosition, targetPosition);
        }
        if (conspicuous && (level == LEVEL_NONE || level < 3)) {
            level = 3;
        }
    }
    g_VisionSwitch_006938FC = savedSwitch;
    return level;
}

// Tests whether the current target is seen and stores the level, node and position in its record.
// Returns whether a target that had been forgotten is seen again at close range; with keepRecord always 0.
// @fn 0x0046DE30 eax(ecx,s0)
extern "C" int32_t AiVision_t_TestCurrentTarget_0046DE30(AiVision_t* self, word_t keepRecord)
{
    int32_t targetId = CurrentRecord(self)->entityId;
    if (targetId == 0 || (g_AiIgnoreSight_006E6D60 != 0 && IsPlayerIdentifier_0040FAA2(targetId))) {
        return 0;
    }
    AIEntity_t* viewer = (AIEntity_t*)self->entity;
    int32_t leaderId = viewer->leaderId;
    if (leaderId == 0 ||
        !cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, targetId)) {
        return 0;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[targetId];
    if (!target) {
        return 0;
    }
    if (!target->isActivated) {
        CurrentRecord(self)->level = LEVEL_NONE;
        AiVision_t_ClearRecordPosition_0046D6D0(self, self->currentIndex);
        return 0;
    }
    CAutoPed* targetPed = g_AiPeds_006E5A70[targetId];
    if (!targetPed) {
        return 0;
    }

    AiVision_t_UpdateRecordTimer_004893C0(self);
    int32_t wasForgotten = 0;
    if (keepRecord == 0) {
        wasForgotten = AiVision_t_IsRecordForgotten_0046D750(self);
    }
    int32_t level = LEVEL_NONE;
    if (!self->blind) {
        level = LookAtTarget(self, target, targetPed, leaderId, targetId);
    }

    CurrentRecord(self)->level = level;
    if (targetId == AI_ID_PLAYER) {
        self->unk_420 = 0;
    }
    AiVision_t_ClearRecordPosition_0046D6D0(self, self->currentIndex);
    if (level == LEVEL_NONE) {
        return 0;
    }
    if (level >= 2) {
        AIEntity_t_SetEnemyVisible_0043E000(viewer, targetId, 1);
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(target);
    CurrentRecord(self)->node = node;
    const Vec3* position = AIEntity_t_GetPosition_0041D3F0(target);
    Vec4_t_Set_00414BF0(CurrentRecord(self)->position, position);
    if (keepRecord != 0 || wasForgotten == 0) {
        return 0;
    }
    return AiVision_t_IsCurrentTargetClose_0046DBF0(self);
}

// Makes the list of targets match the leader's list of enemies: removes records of others, adds the
// missing ones. Only done between two rounds, when the first target is the current one.
// @fn 0x007CC980 void(ecx)
extern "C" void AiVision_t_SyncTargetList_007CC980(AiVision_t* self)
{
    if (self->currentIndex != 0) {
        return;
    }
    int32_t enemyIds[MAX_TARGETS];
    uint8_t enemyCount = 0;
    int32_t leaderId = ((AIEntity_t*)self->entity)->leaderId;
    if (leaderId != 0) {
        enemyCount = cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyIds);
    }
    if (enemyCount == 0) {
        AiVision_t_ClearAllRecords_0046E130(self);
        return;
    }

    uint8_t recordCount = self->targetCount;
    int32_t enemyHasRecord[MAX_TARGETS] = {};
    int32_t recordIsEnemy[MAX_TARGETS] = {};
    for (uint32_t enemy = 0; enemy < enemyCount; enemy++) {
        for (uint32_t record = 0; record < recordCount; record++) {
            if (!recordIsEnemy[record] && Records(self)[record].entityId == enemyIds[enemy]) {
                enemyHasRecord[enemy] = 1;
                recordIsEnemy[record] = 1;
                break;
            }
        }
    }

    // Removing a record moves the later ones up, but the flags stay where they are (a bug of the
    // original): after the first removal the same flag is found again and the rest goes too.
    uint8_t index = 0;
    for (uint8_t remaining = recordCount; remaining != 0; remaining--) {
        if (recordIsEnemy[index]) {
            index++;
        } else {
            AiVision_t_RemoveRecordAt_0046DB60(self, index);
        }
    }

    for (uint32_t enemy = 0; enemy < enemyCount; enemy++) {
        if (!enemyHasRecord[enemy]) {
            AiVision_t_AddTarget_004665C0(self, enemyIds[enemy]);
        }
    }
}

// ---- CMeleeTraits ----

// Fills a table entry with the fighting style used in training.
// @fn 0x0046EC70 void(s0)
extern "C" void CMeleeTraits_InitTraining_0046EC70(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 90.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 80.0f, 0.0f, 0.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 70.0f, 30.0f, 1.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 70.0f, 30.0f, 1.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 70.0f, 30.0f, 1.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 50.0f, 50.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 95.0f, 0.0f, 0.0f, 0.0f, 5.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 80.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 70.0f, 10.0f, 20.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 70.0f, 20.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 90.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 30.0f, 20.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 3.0f, 30.0f, 700.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    traits->maxRepeatA = 10;
    traits->maxRepeatB = 10;
    AT(float, traits, 0x108) = 50.0f;
    traits->maxRepeatC = 10;
    traits->maxRepeatD = 10;
    AT(float, traits, 0x10C) = 50.0f;
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "training");
}

// Fills a table entry with the balanced default fighting style.
// @fn 0x0046EFD0 void(s0)
extern "C" void CMeleeTraits_InitDefault_0046EFD0(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 60.0f;
    traits->chance130 = 35.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 45.0f, 45.0f, 0.0f, 40.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 30.0f, 10.0f, 5.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 30.0f, 40.0f, 5.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 30.0f, 30.0f, 5.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 20.0f, 10.0f, 10.0f, 2.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 70.0f, 0.0f, 0.0f, 0.0f, 30.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 50.0f, 10.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 55.0f, 10.0f, 5.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 20.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 20.0f, 10.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 20.0f, 5.0f, 0.0f, 0.0f, 50.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 20.0f, 0.0f, 0.0f, 5.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 20.0f, 20.0f, 10.0f, 10.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 1.3f, 3.2f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "default (balanced)");
}
