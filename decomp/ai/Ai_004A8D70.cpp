// What a leader knows about one enemy (evidence, its timeouts and reports), AI vision (testing,
// reporting, sharing the tests over the frames), the simple melee traits, and parts of the go, goto
// and peek acts.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiVisionRecord_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    LEVEL_NONE = 9,  // contact level: nothing

    // Kinds of evidence; reports use the same numbers for the sense behind them
    EVIDENCE_SEEN = 0,
    EVIDENCE_HEARD = 1,
    SENSE_UPDATE_FROM_ENTITY = 2,  // only refreshes the last known position
    SENSE_NODE_ONLY = 3,           // taken in as seen at level 1, and only if a node is known already (?)

    COMMAND_CONTACT_REPORT = 0x14,

    VISION_SLOTS = 4,         // slots that share the vision tests
    VISION_WARMUP_FRAMES = 5,

    NUM_ATTACK_ROWS = 12,
    NUM_ATTACK_WEIGHTS = 4,

    // CPedBodyAnim_t states against a wall
    BODY_STATE_WALL_TRANSITION = 0x31,
    BODY_STATE_WALL_STAND1 = 0x32,
    BODY_STATE_WALL_MOVE1 = 0x34,
    BODY_STATE_WALL_MOVE2 = 0x35,
    BODY_STATE_WALL_FIRE = 0x37,

    PED_FLAG_10000 = 0x10000,
    PED_FLAG_20000 = 0x20000,
    PED_STATE_E = 0xE,
    BODY_FLAG_8000000 = 0x8000000,       // CPedPerception_t::bodyFlags
    RELATIVE_TARGET_IN_FRONT = 0x100000,  // CRelativePerception_t::flags2, angleToTarget below 90

    // CNavTactics_GoInDirection results
    GO_RESULT_ARRIVED = 1,
    GO_RESULT_NO_WAY = 2,

    // CNavPoint::type
    NAV_POINT_PED = 0,
    NAV_POINT_ENTITY = 1,
    NAV_POINT_NODE = 2,
};

extern "C" {
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint32_t g_AiFrameCounter_0075F71C;
extern uint32_t g_GameTimeMs_006ECE6C;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

extern float g_DarkLightThreshold_00693878;
extern int32_t g_AiIgnoreSight_006E6D60;      // hides the players from everyone's sight
extern int32_t g_ForcedSightLevel_006E6D6C;   // handed out once as the result of the entity below
extern CEntity* g_ForcedSightEntity_006E6D70;
extern int32_t g_VisionSwitch_006938FC;       // 0 while a visibility test runs: sight then raises no script events
extern float g_CloseTargetDistanceSq_006884A4;

// The vision scheduler counts the tests of each slot in one bank while it reads the last frame's bank.
extern uint8_t g_VisionTestCounts_006E7B5C[2][VISION_SLOTS];
extern int32_t g_VisionSchedulerReady_006E7B64;
extern uint8_t g_VisionReadBank_006E7B68;
extern uint8_t g_VisionWriteBank_006884A0;
extern uint8_t g_VisionMostTests_006E7B69;
extern uint8_t g_VisionFewestTests_006E7B6A;
extern uint32_t g_VisionSchedulerFrame_006E7B6C;
extern int32_t g_VisionUnbalanced_006E7B70;

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

// @abi 0x0046A250 void(ecx)
void AiKnownTarget_t_ProcessClearRequest_0046A250(AiKnownTarget_t* self);
// @abi 0x0046BC20 void(ecx)
void AiKnownTarget_t_ClearSharedState_0046BC20(AiKnownTarget_t* self);
// @abi 0x0046BC50 void(ecx)
void AiKnownTarget_t_ClearEvidence_0046BC50(AiKnownTarget_t* self);
// @abi 0x0046BC80 void(ecx)
void AiKnownTarget_t_ClearPrediction_0046BC80(AiKnownTarget_t* self);
// @abi 0x0046BCA0 void(ecx)
void AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(AiKnownTarget_t* self);
// @abi 0x0046BCE0 void(ecx)
void AiKnownTarget_t_ClearIncomingEvidence_0046BCE0(AiKnownTarget_t* self);
// @abi 0x0046BD30 void(ecx)
void AiKnownTarget_t_ClearPendingArea_0046BD30(AiKnownTarget_t* self);
// @abi 0x0046BD80 eax(ecx)
word_t AiKnownTarget_t_ClearAreaSpeech_0046BD80(AiKnownTarget_t* self);
// @abi 0x0046BEF0 void(ecx)
void AiKnownTarget_t_UpdateAreaSpeech_0046BEF0(AiKnownTarget_t* self);
// @abi 0x0046BFE0 void(ecx,s0,s1,s2,s3,s4)
void AiKnownTarget_t_SetIncomingEvidence_0046BFE0(AiKnownTarget_t* self, word_t kind, word_t level, word_t sourceId,
                                                  word_t reversePath, word_t areaId);
// @abi 0x0046C050 void(ecx)
void AiKnownTarget_t_StartQueuedEvidenceTimer_0046C050(AiKnownTarget_t* self);
// @abi 0x0046C0B0 void(ecx)
void AiKnownTarget_t_UpdateLastKnownFromEntity_0046C0B0(AiKnownTarget_t* self);
// @abi 0x0046C240 void(ecx)
void AiKnownTarget_t_ClearShareState_0046C240(AiKnownTarget_t* self);
// @abi 0x0046C250 void(ecx,s0)
void AiKnownTarget_t_UpdateLastKnownFromReport_0046C250(AiKnownTarget_t* self, AITaskParams_t* report);
// @abi 0x0046C5A0 eax(ecx,s0)
int32_t AiKnownTarget_t_ShouldDropEvidence_0046C5A0(AiKnownTarget_t* self, float distance);
// @abi 0x0046C6D0 void(ecx)
void AiKnownTarget_t_UpdateVisibility_0046C6D0(AiKnownTarget_t* self);
// @abi 0x0046C740 void(ecx,s0)
void AiKnownTarget_t_UpdateSharing_0046C740(AiKnownTarget_t* self, int32_t membersAway);
// @abi 0x0046CBC0 eax(ecx,s0,s1,s2,s3,s4)
int32_t AiKnownTarget_t_IsEvidenceBetter_0046CBC0(AiKnownTarget_t* self, int32_t newKind, int32_t newLevel,
                                                  int32_t oldKind, int32_t oldLevel, int32_t reporterId);
// @abi 0x0045BCE0 void(ecx)
void AiKnownTarget_t_UpdateSharedCounter_0045BCE0(AiKnownTarget_t* self);
// @abi 0x0045D160 void(ecx)
void AiKnownTarget_t_UpdatePlayerActionTimer_0045D160(AiKnownTarget_t* self);
// @abi 0x004A4BC0 eax(ecx,s0)
int32_t AiKnownTarget_t_IsReportBetterThanIncoming_004A4BC0(AiKnownTarget_t* self, AITaskParams_t* report);
// @abi 0x007CC030 void(ecx)
void AiKnownTarget_t_UpdateAcknowledgeTimer_007CC030(AiKnownTarget_t* self);
// @abi 0x007CC0B0 void(ecx)
void AiKnownTarget_t_StartEvidenceTimer_007CC0B0(AiKnownTarget_t* self);
// @abi 0x00416180 eax(s0,s1,s2)
GraphNode_t* Graph_RandomWalkToLitNode_00416180(void* start, float minDistance, float maxDistance);
// @abi 0x0041A400 st0(ecx)
float GraphNode_t_ComputeLight_0041A400(GraphNode_t* self);

// @abi 0x0046D670 eax(s0)
void* CreateCommand_0046D670(word_t type);
// @abi 0x007AAFF0 void(s0)
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
// @abi 0x00428850 void(ecx)
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
// @abi 0x00427F30 eax(ecx)
int32_t AITaskParams_t_GetSenseKind_00427F30(AITaskParams_t* self);
// @abi 0x00427F10 void(ecx,s0)
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
// @abi 0x00427A00 eax(ecx)
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
// @abi 0x00427980 void(ecx,s0)
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427B20 eax(ecx)
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
// @abi 0x00427AB0 void(ecx,s0)
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x00427690 eax(ecx)
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
// @abi 0x00427C20 al(ecx)
uint8_t AITaskParams_t_GetAreaId_00427C20(AITaskParams_t* self);

// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, void* aiEntity);
// @abi 0x00434950 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
// @abi 0x004226C0 st0(ecx)
float AIEntity_t_GetSightScale_004226C0(AIEntity_t* self);
// @abi 0x004AA7A0 eax(ecx,s0,s1)
int32_t CVision_t_SeePed_004AA7A0(CVision_t* self, CPed* ped, float distanceScale);
// @abi 0x0046D690 void()
void AiVision_t_ResetCameraBudget_0046D690();
// @abi 0x00586790 eax(s0)
int32_t IsPointInLoadedSector_00586790(const Vec3* point);
// @abi 0x0044F1BC eax(s0)
int32_t IsPlayerFlagSet_0044F1BC(CAutoPed* ped);
// @abi 0x004A6E70 eax(ecx,s0)
void* CRelativePerception_t_CRelativePerceptionPed_004A6E70(CRelativePerception_t* self, void* ped);
// @abi 0x004A7510 eax(ecx)
int32_t CRelativePerception_t_Update_004A7510(CRelativePerception_t* self);

// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x0046FCD0 void(s0)
void CMeleeTraits_InitNothing_0046FCD0(int32_t index);
// @abi 0x0046EB90 void(ecx,s0,s1,s2,s3)
void CMeleeTraits_SetStanceWeights_0046EB90(CMeleeTraits* self, float a1, float a2, float a3, float a4);
// @abi 0x0046EBC0 void(ecx,s0,s1,s2,s3,s4)
void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5);

// @abi 0x004742D0 eax(ecx)
word_t CPedAct_GetPedNavigation_004742D0(CPedAct* self);
// @abi 0x004742E0 eax(ecx)
word_t CPedAct_GetPedMotion_004742E0(CPedAct* self);
// @abi 0x00474320 eax(ecx)
word_t CPedAct_GetPedPerception_00474320(CPedAct* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004269DC void(ecx,s0)
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
// @abi 0x0049D0A0 eax(ecx,s0)
CNavPoint* CNavPoint_CNavPointCopy_0049D0A0(CNavPoint* self, const CNavPoint* other);
// @abi 0x0049E7E0 eax(ecx,s0,s1,s2,s3,s4)
int32_t CNavTactics_GoInDirection_0049E7E0(CNavTactics* self, const CNavPoint* target, float minDistance,
                                           float maxDistance, int32_t maxNodes, const Vec3* direction);
// @abi 0x0051CB50 eax(ecx,s0,s1)
int32_t CAutoPed_GotoPosition_0051CB50(CAutoPed* self, void* node, const Vec4* lookPosition);
// @abi 0x0051CC30 eax(ecx,s0,s1)
int32_t CAutoPed_GotoPositionActD_0051CC30(CAutoPed* self, const Vec4* position, const Vec4* lookPosition);
// @abi 0x0051CDC0 eax(ecx,s0)
int32_t CAutoPed_StartAct2_0051CDC0(CAutoPed* self, CAutoPed* target);
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x00475860 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireFinished_00475860(CPedBodyAnim_t* self);
// @abi 0x00475B10 void(ecx,s0)
void CPedActPeek_EnterState6_00475B10(CPedActPeek* self, float duration);
// @abi 0x00434D06 void(ecx)
void CAutoPed_SetAction4C8_00434D06(CAutoPed* self);
}

// Where an entity stands (in its clump's frame), null without an entity.
static inline const Vec4* EntityPosition(const CEntity* entity)
{
    return entity ? &AT(const Vec4, *(uint8_t**)entity->clump, 0x70) : nullptr;
}

// The position of the ped that belongs to an AI id.
static inline const Vec4* AiEntityPosition(int32_t id)
{
    return EntityPosition(g_AiPeds_006E5A70[g_AiEntities_006E5B74[id]->id]);
}

static inline float DistanceSquared(const void* a, const void* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    return Vec3_LengthSquared_0060DA30(&difference);
}

static inline float Distance(const void* a, const void* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    return Vec3_Length_0060DA40((const Vec3*)&difference);
}

static inline AiVisionRecord_t* VisionRecords(AiVision_t* self)
{
    return (AiVisionRecord_t*)self->records;
}

static inline CNavTactics* Navigation(CPedAct* act)
{
    return (CNavTactics*)CPedAct_GetPedNavigation_004742D0(act);
}

static inline float GameTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// ---- Known targets ----

// Notes news about the target for the leader to call out: it came into view, the evidence changed
// its kind, or the target is in another area than the one last reported.
// @fn 0x004A8D70 void(ecx)
extern "C" void AiKnownTarget_t_UpdatePendingArea_004A8D70(AiKnownTarget_t* self)
{
    if (!self->hasEvidence) {
        return;
    }
    if (!self->visible) {
        int32_t level = self->evidenceLevel;
        if (level < 2 || level == LEVEL_NONE || (level == 2 && self->evidenceKind == EVIDENCE_HEARD)) {
            return;
        }
    }

    // D0/D4: kind and visibility last reported, D8/DC: the same of the pending report
    int32_t reportedKind = AT(int32_t, self, 0xD0);
    bool cameIntoView = self->visible && AT(int32_t, self, 0xD4) == 0 && AT(int32_t, self, 0xDC) == 0;
    int32_t visible = cameIntoView ? 1 : self->visible;
    int32_t kind = visible ? EVIDENCE_SEEN : reportedKind;

    bool news = cameIntoView;
    if (!news && !self->visible) {
        int32_t pendingKind = AT(int32_t, self, 0xD8);
        if (self->evidenceKind == EVIDENCE_SEEN) {
            if (reportedKind != EVIDENCE_SEEN && pendingKind != EVIDENCE_SEEN) {
                kind = EVIDENCE_SEEN;
                news = true;
            }
        } else if (self->evidenceKind == EVIDENCE_HEARD) {
            if (reportedKind != EVIDENCE_SEEN && reportedKind != EVIDENCE_HEARD && pendingKind != EVIDENCE_SEEN &&
                pendingKind != EVIDENCE_HEARD) {
                kind = EVIDENCE_HEARD;
                news = true;
            }
        } else {
            return;
        }
    }
    if (!news) {
        int32_t area = ((GraphNode_t*)self->lastKnownNode)->AreaIndex;
        if (area == self->reportedAreaId || area == self->pendingAreaId) {
            return;
        }
    }

    AiKnownTarget_t_ClearAreaSpeech_0046BD80(self);
    self->hasPendingArea = 1;
    AT(int32_t, self, 0xD8) = kind;
    AT(int32_t, self, 0xDC) = visible;
    self->pendingAreaId = ((GraphNode_t*)self->lastKnownNode)->AreaIndex;
    self->areaReporterId = self->evidenceSourceId;
}

// Whether a reporter is nearer to the last known position than the source of the incoming evidence;
// true without such a source.
// @fn 0x0046C4C0 eax(ecx,s0)
extern "C" int32_t AiKnownTarget_t_IsReporterNearer_0046C4C0(AiKnownTarget_t* self, int32_t reporterId)
{
    int32_t sourceId = self->incomingSourceId;
    if (sourceId == 0) {
        return 1;
    }
    float reporterDistance = DistanceSquared(AiEntityPosition(reporterId), self->lastKnownPos);
    return DistanceSquared(AiEntityPosition(sourceId), self->lastKnownPos) > reporterDistance;
}

// For heard evidence, guesses where the target went: a random walk from the last known node, the
// longer the further away the source of the evidence is.
// @fn 0x0046CA70 void(ecx)
extern "C" void AiKnownTarget_t_UpdatePrediction_0046CA70(AiKnownTarget_t* self)
{
    if (self->evidenceKind != EVIDENCE_HEARD) {
        AiKnownTarget_t_ClearPrediction_0046BC80(self);
        return;
    }
    AIEntity_t* source = g_AiEntities_006E5B74[self->evidenceSourceId];
    if (!source) {
        return;
    }
    float distance = Distance(EntityPosition(g_AiPeds_006E5A70[source->id]), self->lastKnownPos);
    if (distance < 10.0f || AiKnownTarget_t_ShouldDropEvidence_0046C5A0(self, distance)) {
        AiKnownTarget_t_ClearPrediction_0046BC80(self);
        return;
    }

    float change = (float)((double)distance - self->sourceDistance);
    if (change < 0.0f) {
        change = -change;
    }
    if (change <= 8.0f) {
        return;
    }
    self->sourceDistance = distance;
    float excess = (float)(distance - 10.0);
    float maxDistance = (float)(excess * 0.25);
    float minDistance = (float)(excess * 0.0);
    GraphNode_t* node = Graph_RandomWalkToLitNode_00416180(self->lastKnownNode, minDistance, maxDistance);
    self->predictedNode = node;
    self->predictedPos = (float*)node;  // a node starts with its position
    self->hasPrediction = 1;
}

// What follows once new evidence has been stored.
static inline void OnEvidenceTaken(AiKnownTarget_t* self)
{
    AiKnownTarget_t_StartEvidenceTimer_007CC0B0(self);
    AiKnownTarget_t_UpdatePrediction_0046CA70(self);
    AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(self);
    AiKnownTarget_t_StartQueuedEvidenceTimer_0046C050(self);
}

// Takes the incoming evidence over if it beats the present evidence; if not, queues it, provided the
// queue's delay is over and it beats what is queued.
// @fn 0x0046CD00 void(ecx)
extern "C" void AiKnownTarget_t_ApplyIncomingEvidence_0046CD00(AiKnownTarget_t* self)
{
    if (!self->hasIncomingEvidence) {
        return;
    }

    bool accept = true;
    if (self->hasEvidence) {
        if (self->shareUpdateCount != 0 && self->incomingKind == EVIDENCE_SEEN && AT(int32_t, self, 0x58) == 0) {
            // Really seen again: the shared guesses are over
            AiKnownTarget_t_ClearSharedState_0046BC20(self);
            AT(int32_t, self, 0x44) = 0;
            self->shareUpdateCount = 0;
        } else {
            accept = AiKnownTarget_t_IsEvidenceBetter_0046CBC0(self, self->incomingKind, self->incomingLevel,
                                                               self->evidenceKind, self->evidenceLevel, 0) != 0;
        }
    }
    if (accept) {
        self->evidenceKind = self->incomingKind;
        self->evidenceLevel = self->incomingLevel;
        AT(int32_t, self, 0x7C) = AT(int32_t, self, 0xC0);  // area id
        self->hasEvidence = 1;
        self->evidenceSourceId = self->incomingSourceId;
        AT(int32_t, self, 0x8C) = AT(int32_t, self, 0xC4);  // reverse path
        OnEvidenceTaken(self);
        return;
    }

    if (self->queuedTime != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(self->queuedTime)) {
            self->queuedTime = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
        if (self->queuedTime != 0) {
            return;
        }
    }
    if (self->hasQueuedEvidence &&
        !AiKnownTarget_t_IsEvidenceBetter_0046CBC0(self, self->incomingKind, self->incomingLevel, self->queuedKind,
                                                   self->queuedLevel, 0)) {
        return;
    }
    self->queuedKind = self->incomingKind;
    self->queuedLevel = self->incomingLevel;
    self->hasQueuedEvidence = 1;
    self->queuedSourceId = self->incomingSourceId;
    AT(int32_t, self, 0xA8) = AT(int32_t, self, 0xC0);
    AT(int32_t, self, 0xAC) = AT(int32_t, self, 0xC4);
}

// When the evidence has run out, the queued evidence takes its place; without any, all is cleared.
// @fn 0x007CC190 void(ecx)
extern "C" void AiKnownTarget_t_UpdateEvidenceTimeout_007CC190(AiKnownTarget_t* self)
{
    if (!self->hasEvidence) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->evidenceTime)) {
        self->evidenceTime = 0;
        if (self->hasQueuedEvidence) {
            self->evidenceKind = self->queuedKind;
            self->evidenceLevel = self->queuedLevel;
            AT(int32_t, self, 0x7C) = AT(int32_t, self, 0xA8);
            self->hasEvidence = 1;
            self->evidenceSourceId = self->queuedSourceId;
            AT(int32_t, self, 0x8C) = AT(int32_t, self, 0xAC);
            OnEvidenceTaken(self);
        } else {
            AiKnownTarget_t_ClearEvidence_0046BC50(self);
            AiKnownTarget_t_ClearShareState_0046C240(self);
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// The per-frame update of what a leader knows about one enemy. membersAway: the leader has members in
// stance 1 or 2 and none in stance 0 or 3.
// @fn 0x007CC330 void(ecx,s0)
extern "C" void AiKnownTarget_t_Update_007CC330(AiKnownTarget_t* self, int32_t membersAway)
{
    if (!self->hasIncomingEvidence && AT(int32_t, self, 0x5C) != 0 && membersAway) {
        self->visible = 0;
        self->loseSightTime = 0;
        AiKnownTarget_t_ClearShareState_0046C240(self);
        AiKnownTarget_t_ClearEvidence_0046BC50(self);
        AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(self);
        AiKnownTarget_t_ClearPendingArea_0046BD30(self);
    }
    AiKnownTarget_t_ProcessClearRequest_0046A250(self);
    AiKnownTarget_t_UpdateVisibility_0046C6D0(self);
    AiKnownTarget_t_ApplyIncomingEvidence_0046CD00(self);
    AiKnownTarget_t_ClearIncomingEvidence_0046BCE0(self);
    AiKnownTarget_t_UpdateEvidenceTimeout_007CC190(self);
    AiKnownTarget_t_UpdatePendingArea_004A8D70(self);
    AiKnownTarget_t_UpdateAcknowledgeTimer_007CC030(self);
    AiKnownTarget_t_UpdateAreaSpeech_0046BEF0(self);
    AiKnownTarget_t_UpdatePlayerActionTimer_0045D160(self);
    AT(int32_t, self, 0x4C) = 0;
    AiKnownTarget_t_UpdateSharing_0046C740(self, membersAway);
    AiKnownTarget_t_UpdateSharedCounter_0045BCE0(self);
}

static inline void DeleteReport(AITaskParams_t* report)
{
    AITaskParams_t_Destroy_00428850(report);
    DeleteAITaskParams_007AAFF0(report);
}

// Takes in a report that the target was seen or heard, and deletes the report.
// @fn 0x0046D040 void(ecx,s0)
extern "C" void AiKnownTarget_t_HandleReport_0046D040(AiKnownTarget_t* self, AITaskParams_t* report)
{
    int32_t sense = AITaskParams_t_GetSenseKind_00427F30(report);
    if (sense == SENSE_UPDATE_FROM_ENTITY) {
        AiKnownTarget_t_UpdateLastKnownFromEntity_0046C0B0(self);
        DeleteReport(report);
        return;
    }

    int32_t level = AITaskParams_t_GetContactLevel_00427A00(report);
    if (sense == EVIDENCE_SEEN) {
        // +40: the target is really in sight, or where it was reported there is light
        GraphNode_t* node = (GraphNode_t*)AITaskParams_t_GetNode_00427330(report);
        int32_t inSight;
        if ((level != LEVEL_NONE && level > 0) || !node) {
            inSight = 1;
        } else {
            float lightMin = g_DarkLightThreshold_00693878;
            inSight = GraphNode_t_ComputeLight_0041A400(node) > lightMin;
        }
        AT(int32_t, self, 0x40) = inSight;
    }

    AT(int32_t, self, 0x54) = 0;
    if (sense == SENSE_NODE_ONLY) {
        if (!self->lastKnownNode) {
            DeleteReport(report);
            return;
        }
        AT(int32_t, self, 0x54) = 1;
    }
    AiKnownTarget_t_UpdateLastKnownFromReport_0046C250(self, report);
    if (sense == SENSE_NODE_ONLY) {
        sense = EVIDENCE_SEEN;
        level = 1;
        AITaskParams_t_SetSenseKind_00427F10(report, EVIDENCE_SEEN);
        AITaskParams_t_SetContactLevel_00427980(report, 1);
    }

    if (AiKnownTarget_t_IsReportBetterThanIncoming_004A4BC0(self, report)) {
        int32_t subjectId = AITaskParams_t_GetSubjectId_00427B20(report);
        int32_t reversePath = AITaskParams_t_GetReversePath_00427690(report);
        uint8_t areaId = AITaskParams_t_GetAreaId_00427C20(report);
        AiKnownTarget_t_SetIncomingEvidence_0046BFE0(self, sense, level, subjectId, reversePath, areaId);
        AT(int32_t, self, 0x58) = AT(int32_t, self, 0x54);
    }
    DeleteReport(report);
}

// ---- Vision ----

// Tests whether an entity is seen within a range, which replaces the view distance during the test.
// Stores the contact level (9 none) and returns whether there is one.
// @fn 0x0046D4B0 eax(ecx,s0,s1,s2)
extern "C" int32_t AiVision_t_TestVisibility_0046D4B0(AiVision_t* self, int32_t entityId, float range, int32_t* level)
{
    if (self->blind) {
        return 0;
    }
    if (g_AiIgnoreSight_006E6D60 && IsPlayerIdentifier_0040FAA2(entityId)) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return 0;
    }

    ViewFrustum_t* frustum = (ViewFrustum_t*)((CVision_t*)self->eyeData)->frustum;
    float savedDistance = frustum->distance;
    frustum->distance = range;
    int32_t savedSwitch = g_VisionSwitch_006938FC;
    g_VisionSwitch_006938FC = 0;

    float scale = AIEntity_t_GetSightScale_004226C0((AIEntity_t*)self->entity);
    *level = CVision_t_SeePed_004AA7A0((CVision_t*)self->eyeData, ped, scale);

    CEntity* forcedEntity = g_ForcedSightEntity_006E6D70;
    int32_t forcedLevel = g_ForcedSightLevel_006E6D6C;
    if (forcedEntity &&
        forcedEntity == cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, self->entity)) {
        *level = forcedLevel;
        g_ForcedSightEntity_006E6D70 = nullptr;
        g_ForcedSightLevel_006E6D6C = LEVEL_NONE;
    }

    g_VisionSwitch_006938FC = savedSwitch;
    frustum->distance = savedDistance;
    return *level != LEVEL_NONE;
}

// Reports every enemy in sight to the leader.
// @fn 0x007CC650 void(ecx)
extern "C" void AiVision_t_ReportVisible_007CC650(AiVision_t* self)
{
    if (self->targetCount == 0) {
        return;
    }
    AIEntity_t* entity = (AIEntity_t*)self->entity;
    int32_t leaderId = entity->leaderId;
    if (leaderId == 0) {
        return;
    }
    int32_t ownId = entity->id;
    for (uint8_t i = 0; i < self->targetCount; i++) {
        AiVisionRecord_t* record = &VisionRecords(self)[i];
        int32_t enemyId = record->entityId;
        if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId)) {
            continue;
        }
        int32_t level = record->level;
        if (level == LEVEL_NONE) {
            continue;
        }
        AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_CONTACT_REPORT);
        AITaskParams_t_SetSenseKind_00427F10(report, EVIDENCE_SEEN);
        AITaskParams_t_SetContactLevel_00427980(report, level);
        AITaskParams_t_SetNode_004272B0(report, record->node);
        AITaskParams_t_SetPosition_00427460(report, (const Vec4*)record->position);
        AITaskParams_t_SetSubjectId_00427AB0(report, ownId);
        cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId, report);
    }
}

// Spreads the vision tests evenly over the slots: when last frame's counts per slot differ by more than
// one, one character of the busiest slot moves on to the next. Then counts this character's test.
// @fn 0x007CC7D0 void(ecx,s0)
extern "C" void AiVision_t_UpdateScheduler_007CC7D0(AiVision_t* self, int32_t /*unused*/)
{
    if (g_AiFrameCounter_0075F71C < VISION_WARMUP_FRAMES) {
        g_VisionSchedulerReady_006E7B64 = 0;
        AiVision_t_ResetCameraBudget_0046D690();
        return;
    }
    if (!g_VisionSchedulerReady_006E7B64) {
        AiVision_t_ResetCameraBudget_0046D690();
    }
    if (self->targetCount > VISION_SLOTS || self->previousIndex >= VISION_SLOTS || self->currentIndex >= VISION_SLOTS) {
        return;
    }

    if (g_VisionSchedulerFrame_006E7B6C != g_AiFrameCounter_0075F71C) {
        // First call of a frame: swap the banks, look at the finished one and clear the other
        uint8_t newWriteBank = g_VisionReadBank_006E7B68;
        uint8_t newReadBank = g_VisionWriteBank_006884A0;
        g_VisionWriteBank_006884A0 = newWriteBank;
        g_VisionSchedulerFrame_006E7B6C = g_AiFrameCounter_0075F71C;
        g_VisionReadBank_006E7B68 = newReadBank;

        const uint8_t* counts = g_VisionTestCounts_006E7B5C[newReadBank];
        g_VisionMostTests_006E7B69 = counts[0];
        g_VisionFewestTests_006E7B6A = counts[0];
        for (int slot = 1; slot < VISION_SLOTS; slot++) {
            if (counts[slot] > g_VisionMostTests_006E7B69) {
                g_VisionMostTests_006E7B69 = counts[slot];
            }
            if (counts[slot] < g_VisionFewestTests_006E7B6A) {
                g_VisionFewestTests_006E7B6A = counts[slot];
            }
        }
        g_VisionUnbalanced_006E7B70 = g_VisionFewestTests_006E7B6A + 1 < g_VisionMostTests_006E7B69;
        for (int slot = 0; slot < VISION_SLOTS; slot++) {
            g_VisionTestCounts_006E7B5C[newWriteBank][slot] = 0;
        }
    }

    if (g_VisionUnbalanced_006E7B70 &&
        g_VisionTestCounts_006E7B5C[g_VisionReadBank_006E7B68][self->previousIndex] == g_VisionMostTests_006E7B69) {
        self->currentIndex++;
        if (self->currentIndex >= VISION_SLOTS) {
            self->currentIndex = 0;
        }
        g_VisionUnbalanced_006E7B70 = 0;
    }
    g_VisionTestCounts_006E7B5C[g_VisionWriteBank_006884A0][self->currentIndex]++;
}

// The id of the current target when it is seen at level 2 or more and is close, else 0.
// @fn 0x0046DBF0 eax(ecx)
extern "C" int32_t AiVision_t_IsCurrentTargetClose_0046DBF0(AiVision_t* self)
{
    AiVisionRecord_t* record = &VisionRecords(self)[self->currentIndex];
    if (record->level == LEVEL_NONE || record->level < 2) {
        return 0;
    }
    const Vec4* ownPosition = EntityPosition(g_AiPeds_006E5A70[((AIEntity_t*)self->entity)->id]);
    int32_t targetId = record->entityId;
    float distanceSq = DistanceSquared(ownPosition, AiEntityPosition(targetId));
    return distanceSq < g_CloseTargetDistanceSq_006884A4 ? targetId : 0;
}

// Whether nothing rules out seeing a ped. Ruled out when the character stands in a sector that is not
// loaded, and for a ped with perception flag 40000 (?) that has the character in its front half while
// the angle seen from the character is within a limit: 50 degrees, growing with distance to 85.
// @fn 0x0046DCB0 eax(ecx,s0)
extern "C" int32_t AiVision_t_CanSeePed_0046DCB0(AiVision_t* self, CAutoPed* ped)
{
    CEntity* entity = cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, self->entity);
    if (!entity) {
        return 1;
    }
    if (!IsPointInLoadedSector_00586790((const Vec3*)EntityPosition(entity))) {
        return 0;
    }
    if (!ped || !IsPlayerFlagSet_0044F1BC(ped)) {
        return 1;
    }

    CRelativePerception_t relative;
    CRelativePerception_t_CRelativePerceptionPed_004A6E70(&relative, ped);
    relative.target = entity;
    CRelativePerception_t_Update_004A7510(&relative);
    if (!(relative.flags2 & RELATIVE_TARGET_IN_FRONT)) {
        return 1;
    }
    float distance = Distance(EntityPosition(entity), EntityPosition(ped));
    if (distance > 10.0f) {
        distance = 10.0f;
    }
    float limit = (float)(distance * 3.5 + 50.0);
    if (relative.angleFromTarget > limit || relative.angleFromTarget < -limit) {
        return 1;
    }
    return 0;
}

// ---- Melee traits ----

// Sets the chances of the attacks that may follow an action (a row of the table). The fourth and the
// last weight are not used.
// @fn 0x0046E980 void(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void CMeleeTraits_SetAttackWeights_0046E980(CMeleeTraits* self, int32_t lastAction, float weight0, float quick,
                                                       float hard, float /*grapple*/, float block, float /*unused6*/)
{
    if ((uint32_t)lastAction >= NUM_ATTACK_ROWS) {
        return;
    }
    float* row = &self->attackWeights[lastAction * NUM_ATTACK_WEIGHTS];
    row[0] = weight0;
    row[1] = quick;
    row[2] = hard;
    row[3] = block;
}

// Clears a trait and names it.
static inline CMeleeTraits* InitNamedTraits(int32_t index, const char* name)
{
    CMeleeTraits_InitNothing_0046FCD0(index);
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, name);
    return traits;
}

// Sets up a trait that only ever makes hard attacks.
// @fn 0x00472C40 void(s0)
extern "C" void CMeleeTraits_InitHardOnly_00472C40(int32_t index)
{
    CMeleeTraits* traits = InitNamedTraits(index, "hard only");
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
}

// Sets up a trait that waits and counters.
// @fn 0x00472DA0 void(s0)
extern "C" void CMeleeTraits_InitCounterOnly_00472DA0(int32_t index)
{
    CMeleeTraits* traits = InitNamedTraits(index, "counter only");
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 0.0f, 5.0f, 5.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 0.0f, 10.0f, 0.0f, 0.0f, 5.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 0.0f, 10.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 0.0f, 10.0f, 0.0f, 5.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

// Sets up a trait that only ever blocks.
// @fn 0x00472F90 void(s0)
extern "C" void CMeleeTraits_InitBlockOnly_00472F90(int32_t index)
{
    CMeleeTraits* traits = InitNamedTraits(index, "block only");
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
}

// Meant to be a trait that only ever grapples. The weight it sets is the one that is ignored, so all
// its weights stay zero.
// @fn 0x004730E0 void(s0)
extern "C" void CMeleeTraits_InitGrappleOnly_004730E0(int32_t index)
{
    CMeleeTraits* traits = InitNamedTraits(index, "grapple only");
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f);
}

// ---- Acts ----

// Peek: state 4, with two end times; ped flag 10000 is for leaning left, 20000 for right.
// @fn 0x004759E0 void(ecx,s0,s1)
extern "C" void CPedActPeek_EnterState4_004759E0(CPedActPeek* self, float duration, float secondDuration)
{
    if (self->m_state == 4) {
        return;
    }
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x8), self->subAct);  // Stop
    }
    self->subAct = nullptr;
    self->m_state = 4;
    AT(float, self, 0x70) = (float)((double)GameTimeSeconds() + duration);
    AT(float, self, 0x74) = (float)((double)GameTimeSeconds() + secondDuration);
    bool left = self->m_leanSide == -1.0f;
    CPed_SetPedFlag_004F95C0(self->m_pPed, PED_FLAG_10000, left ? 1 : 0);
    CPed_SetPedFlag_004F95C0(self->m_pPed, PED_FLAG_20000, left ? 0 : 1);
}

// The direction of the line to the next point, null when there is none.
static inline const Vec3* MoveDirection(const CNavTactics* navigation)
{
    return navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
}

// The direction of the line to the final point, null when there is none.
static inline const Vec3* FinalDirection(const CNavTactics* navigation)
{
    return navigation->m_secondaryDist > 0.0f ? &navigation->m_secondaryDir : nullptr;
}

// Go: sets the state from the way that was found: 1 when it leads in the wanted direction, 4 when it
// does not, 3 without a way.
// @fn 0x004766A0 void(ecx,s0,s1)
extern "C" void CPedActGo_ClassifyResult_004766A0(CPedActGo* self, const Vec3* /*direction*/, word_t /*unused*/)
{
    if (!MoveDirection(Navigation(self))) {
        self->m_state = 3;
        return;
    }
    // Without a final direction the original passes null on to the dot product
    float finalDot = Vec3_Dot_0060D8E0(&self->m_dir, FinalDirection(Navigation(self)));
    float moveDot = Vec3_Dot_0060D8E0(&self->m_dir, MoveDirection(Navigation(self)));
    self->m_state = finalDot > 0.0f && moveDot > 0.0f ? 1 : 4;
}

// Go: heads in a direction (the act's own one if none is given) and sets the state from the result.
// @fn 0x00476780 void(ecx,s0,s1)
extern "C" void CPedActGo_StartTowards_00476780(CPedActGo* self, const Vec3* direction, word_t a2)
{
    if (!direction) {
        direction = &self->m_dir;
    }
    CPedMotion_SetArriveDistancesDefault_004269DC((CPedMotion*)CPedAct_GetPedMotion_004742E0(self), 1);
    CNavPoint oldFinalPoint;  // not used
    CNavPoint_CNavPointCopy_0049D0A0(&oldFinalPoint, &Navigation(self)->finalPoint);

    // The header has the names of the two distances swapped: +14 is the minimum, +18 the maximum
    int32_t result = CNavTactics_GoInDirection_0049E7E0(Navigation(self), &AT(CNavPoint, self, 0x28), self->m_maxDist,
                                                        self->m_minDist, self->m_option, direction);
    AT(Vec4, self, 0x64) = *(const Vec4*)direction;  // m_usedDir
    if (result == 0) {
        CPedActGo_ClassifyResult_004766A0(self, direction, a2);
    } else if (result == GO_RESULT_ARRIVED) {
        self->m_state = 0;
    } else if (result == GO_RESULT_NO_WAY) {
        self->m_state = 3;
    }
}

// Sends another ped to the same place, or after the same ped or entity.
// @fn 0x00476AD0 eax(ecx,s0)
extern "C" int32_t CPedActGoto_GiveTo_00476AD0(CPedActGoto* self, CAutoPed* ped)
{
    int32_t run = Navigation(self)->run;
    if (self->m_targetType == NAV_POINT_NODE) {
        const Vec4* lookPosition = (const Vec4*)&self->m_secondaryPos;
        if (run) {
            return CAutoPed_GotoPosition_0051CB50(ped, self->m_targetPtr, lookPosition);
        }
        return CAutoPed_GotoPositionActD_0051CC30(ped, (const Vec4*)self->m_targetPtr, lookPosition);
    }
    if (self->m_targetType == NAV_POINT_ENTITY || self->m_targetType == NAV_POINT_PED) {
        return CAutoPed_StartAct2_0051CDC0(ped, (CAutoPed*)self->m_targetPtr);
    }
    return self->m_targetType;  // only left over in the register
}

// Sets the ped's stick input and move mode, keeping the old mode.
static inline void SetMove(CPed* ped, float x, float y, int32_t mode)
{
    ped->moveX = x;
    ped->moveY = y;
    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = mode;
}

// Peek: brings the ped off the wall, one step per call: stops it, moves it back, or gives it action 4C8.
// @fn 0x00476F00 void(ecx)
extern "C" void CPedActPeek_ReleaseWallState_00476F00(CPedActPeek* self)
{
    AT(int32_t, self, 0xDC) = 0;
    const CPedBodyAnim_t* anim = self->m_pPed->m_pBodyAnim;
    int32_t requested = anim->requestedState;
    int32_t current = anim->currentState;
    if (current == BODY_STATE_WALL_TRANSITION || requested == BODY_STATE_WALL_TRANSITION) {
        return;
    }

    const CPedPerception_t* perception = (const CPedPerception_t*)CPedAct_GetPedPerception_00474320(self);
    if ((perception->bodyFlags & BODY_FLAG_8000000) && self->m_pPed->pedState != PED_STATE_E) {
        self->m_result = 0;
    }
    bool currentOnWall = current >= BODY_STATE_WALL_STAND1 && current <= BODY_STATE_WALL_FIRE;
    bool requestedOnWall = requested >= BODY_STATE_WALL_TRANSITION && requested <= BODY_STATE_WALL_FIRE;
    if (!currentOnWall && !requestedOnWall) {
        CPedActPeek_EnterState6_00475B10(self, 4.0f);
        return;
    }

    if (self->m_result != 0 && current != BODY_STATE_WALL_FIRE &&
        !ColSphere_t_FindEntityHits_004DE2E0(&AT(ColSphere_t, self, 0xB4), 0xFFDBFDEF, 0)) {
        self->m_result = 0;
    }
    if (self->m_result != 0 || current == BODY_STATE_WALL_FIRE || requested == BODY_STATE_WALL_FIRE) {
        CPed* ped = self->m_pPed;
        if (!CPedBodyAnim_t_IsWallFireFinished_00475860(ped->m_pBodyAnim) &&
            ((ped->pedFlags & (PED_FLAG_10000 | PED_FLAG_20000)) || ped->pedState == PED_STATE_E)) {
            return;
        }
    } else if (current == BODY_STATE_WALL_MOVE1 || requested == BODY_STATE_WALL_MOVE1 || current == BODY_STATE_WALL_MOVE2 ||
               requested == BODY_STATE_WALL_MOVE2) {
        SetMove(self->m_pPed, 0.0f, 0.0f, 0);
        return;
    }

    CPed* ped = self->m_pPed;
    bool release = CPedBodyAnim_t_IsWallFireFinished_00475860(ped->m_pBodyAnim) != 0;
    if (!release && ped->pedState == PED_STATE_E) {
        perception = (const CPedPerception_t*)CPedAct_GetPedPerception_00474320(self);
        release = __builtin_fabsf(perception->targetInfo.angleFromTarget) < 75.0f;
    }
    if (release) {
        CAutoPed_SetAction4C8_00434D06(self->m_pPed);
    } else {
        SetMove(self->m_pPed, 0.0f, -1.0f, 1);
    }
}

// Peek: whether a target can be shot at from a wall position: at least 2.6 away, roughly opposite
// to the wall direction (unless that is zero or vertical), and, while the ped is on the wall, with the
// ped within 2 of the peek position.
// @fn 0x004770C0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPedActPeek_IsTargetInView_004770C0(CPedActPeek* self, const Vec4* target, const Vec4* position,
                                                       const Vec4* wallDirection)
{
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3* direction = (Vec3*)&toTarget;
    Vec3_Sub_0060D830(&toTarget, target, position);
    if (Vec3_Length_0060DA40(direction) < 2.6f) {
        return 0;
    }
    const float tiny = 1e-05f;
    if (!(__builtin_fabsf(toTarget.x) <= tiny) || !(__builtin_fabsf(toTarget.y) <= tiny) ||
        !(__builtin_fabsf(toTarget.z) <= tiny)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(direction));
        Vec3_Scale_0060D860(direction, direction, scale);
    }

    Vec4 flat = {wallDirection->x, 0.0f, wallDirection->z, wallDirection->w};
    if (!Vec3IsZero_0041A300((const Vec3*)&flat) &&
        Vec3_Dot_0060D8E0(direction, (const Vec3*)wallDirection) > -0.5f) {
        return 0;
    }

    int32_t bodyState = self->m_pPed->m_pBodyAnim->currentState;
    if (bodyState >= BODY_STATE_WALL_STAND1 && bodyState <= BODY_STATE_WALL_FIRE) {
        const Vec3* pedPosition = &Navigation(self)->m_posPos;
        if (Vec3DistanceSquared_00415C60(&self->m_peekPosPos, pedPosition) > 4.0f) {
            return 0;
        }
    }
    return 1;
}
