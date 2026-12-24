// What one AI character hears (AiHearing_t) and what a leader knows about one enemy
// (AiKnownTarget_t).
//
// Hearing works with a delay: a heard entity, sound or reaction is queued with the frame it is
// due, and the update of that frame hands it on.
// A known target keeps the last known node and position, the evidence behind them (seen or heard,
// and how strong), and several timers. All its times come from cGEN_Timer_t, 0 meaning "not running".
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    LEVEL_NONE = 9,  // contact level of evidence and sounds: nothing

    EVIDENCE_SEEN = 0,
    EVIDENCE_HEARD = 1,

    AREA_REPORT_KIND_NONE = 4,

    // Durations for cGEN_Timer_t_GetTimeFromNow: seconds, or a negative code for a shorter time
    DURATION_1_SECOND = 1,
    DURATION_10_SECONDS = 10,
    DURATION_500_MS = -4,

    EVENT_HEARING_REACTION = 0x40,

    CLASS_PLAYER = 0x20F,         // CEntity::classFlags
    ENTITY_FLAG_800 = 0x800,      // CEntity::flags
    BODY_STATE_CRAWL = 0x45,      // CPedBodyAnim_t::currentState
    BODY_FLAG_800000 = 0x800000,  // CPedPerception_t::bodyFlags

    MAX_SHARE_UPDATES = 4,
};

extern "C" {
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint32_t g_AiFrameCounter_0075F71C;

// Set by a script command: characters this close to the entity go deaf.
extern CEntity* g_DeafZoneEntity_00706514;
extern float g_DeafZoneRadius_00706518;

// The last sound position that was matched to a node, good for one frame.
extern uint32_t g_SoundNodeCacheFrame_006E7B28;
extern Vec4 g_SoundNodeCacheSource_006E7B2C;
extern GraphNode_t* g_SoundNodeCacheNode_006E7B3C;
extern Vec4 g_SoundNodeCachePosition_006E7B40;

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0057DE70 al(s0,s1,s2)
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
// @abi 0x0041AFE0 st0(ecx,s0)
float Vec3Distance_0041AFE0(const Vec3* self, const Vec3* other);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
// @abi 0x00419B70 eax(s0)
GraphNode_t* Graph_FindNearestNode_00419B70(const Vec4* position);

// @abi 0x0042C222 eax(ecx,s0)
CAutoPed* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, AIEntity_t* entity);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0043AF00 eax(ecx,s0)
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(void* self, int32_t id);

// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004204D0 eax(ecx)
GraphNode_t* AIEntity_t_FindDarkNeighbourNode_004204D0(AIEntity_t* self);
// @abi 0x00420570 eax(ecx)
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t duration);

// @abi 0x0046AC60 void(ecx,s0,s1:b)
void AiHearing_t_SetDeaf_0046AC60(AiHearing_t* self, int32_t duration, uint8_t mode);
// @abi 0x0046ACF0 void(ecx)
void AiHearing_t_ResetAlertReaction_0046ACF0(AiHearing_t* self);
// @abi 0x0046B090 void(ecx)
void AiHearing_t_ClearPendingEntity_0046B090(AiHearing_t* self);
// @abi 0x0046B0F0 void(ecx)
void AiHearing_t_ClearPendingSound_0046B0F0(AiHearing_t* self);
// @abi 0x0046B120 void(ecx)
void AiHearing_t_FlushPendingSound_0046B120(AiHearing_t* self);
// @abi 0x0046B290 void(ecx)
void AiHearing_t_ClearPendingReaction_0046B290(AiHearing_t* self);
// @abi 0x0046B3E0 eax(s0,s1,s2)
Vec4* AiHearing_t_AdjustPositionToNode_0046B3E0(Vec4* out, GraphNode_t* node, const Vec4* position);
// @abi 0x0046B670 void(ecx,s0,s1)
void AiHearing_t_ProcessSounds_0046B670(AiHearing_t* self, word_t reactOnly, word_t evenIfDeaf);
// @abi 0x0046E1B0 void(ecx,s0)
void AiHearing_t_PlayHeardReaction_0046E1B0(AiHearing_t* self, int32_t level);
// @abi 0x004B5750 void(ecx,s0,s1)
void AiHearing_t_ReportHeardEntity_004B5750(AiHearing_t* self, int32_t heardId, int32_t enemyId);
// @abi 0x007CBEC0 void(ecx)
void AiHearing_t_UpdateDeafTimer_007CBEC0(AiHearing_t* self);

// @abi 0x0046B9F0 void(ecx)
void AiKnownTarget_t_ClearActive_0046B9F0(AiKnownTarget_t* self);
// @abi 0x0046BC20 void(ecx)
void AiKnownTarget_t_ClearSharedState_0046BC20(AiKnownTarget_t* self);
// @abi 0x0046BC30 void(ecx)
void AiKnownTarget_t_ClearLastKnownPosition_0046BC30(AiKnownTarget_t* self);
// @abi 0x0046BC50 void(ecx)
void AiKnownTarget_t_ClearEvidence_0046BC50(AiKnownTarget_t* self);
// @abi 0x0046BC80 void(ecx)
void AiKnownTarget_t_ClearPrediction_0046BC80(AiKnownTarget_t* self);
// @abi 0x0046BCA0 void(ecx)
void AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(AiKnownTarget_t* self);
// @abi 0x0046BCE0 void(ecx)
void AiKnownTarget_t_ClearIncomingEvidence_0046BCE0(AiKnownTarget_t* self);
// @abi 0x0046BD10 void(ecx)
void AiKnownTarget_t_ClearReportedArea_0046BD10(AiKnownTarget_t* self);
// @abi 0x0046BD60 void(ecx)
void AiKnownTarget_t_ClearAreaAcknowledge_0046BD60(AiKnownTarget_t* self);
// @abi 0x0046BD80 eax(ecx)
word_t AiKnownTarget_t_ClearAreaSpeech_0046BD80(AiKnownTarget_t* self);
// @abi 0x0046C240 void(ecx)
void AiKnownTarget_t_ClearShareState_0046C240(AiKnownTarget_t* self);
// @abi 0x0046C4C0 eax(ecx,s0)
int32_t AiKnownTarget_t_IsReporterNearer_0046C4C0(AiKnownTarget_t* self, int32_t reporterId);
}

// Where an entity stands (in its clump's frame), null without an entity.
static inline const Vec4* EntityPosition(const CEntity* entity)
{
    return entity ? &AT(const Vec4, *(uint8_t**)entity->clump, 0x70) : nullptr;
}

static inline void StorePosition(float* to, const Vec4* from)
{
    to[0] = from->x;
    to[1] = from->y;
    to[2] = from->z;
    to[3] = from->w;
}

// Sets a time field to the moment that lies the given duration from now.
static inline void StartTimer(int32_t* time, int32_t duration)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    *time = cGEN_Timer_t_GetTimeFromNow_00569B70(duration);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- AiHearing_t ----

// Notes where a sound came from and triggers the reaction event, if reactions are on and the
// sound's level reaches the minimum.
// @fn 0x0046AD60 void(ecx,s0,s1)
extern "C" void AiHearing_t_ReactToSound_0046AD60(AiHearing_t* self, int32_t level, const Vec4* position)
{
    if (!self->reactionEnabled || level == LEVEL_NONE || level < self->reactionMinLevel) {
        return;
    }
    StorePosition(self->reactionPos, position);
    self->reactionTriggered = 1;
    CAutoPed* ped = cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, (AIEntity_t*)self->entity);
    if (ped) {
        TriggerEntityEvent_005DFCC0((CEntity*)ped, EVENT_HEARING_REACTION);
    }
}

// Gets the node and adjusted position found earlier this frame for the same source position.
// @fn 0x0046AFB0 eax(s0,s1,s2)
extern "C" int32_t AiHearing_t_GetCachedSoundNode_0046AFB0(const Vec4* source, GraphNode_t** outNode, Vec4* outPosition)
{
    if (g_SoundNodeCacheFrame_006E7B28 != g_AiFrameCounter_0075F71C) {
        return 0;
    }
    if (!Vec4NearlyEqual_0057DE70(source, &g_SoundNodeCacheSource_006E7B2C, 1e-5f)) {
        return 0;
    }
    *outNode = g_SoundNodeCacheNode_006E7B3C;
    StorePosition(&outPosition->x, &g_SoundNodeCachePosition_006E7B40);
    return 1;
}

// Remembers a result for this frame; only the first of each frame is kept.
// @fn 0x0046B020 void(s0,s1,s2)
extern "C" void AiHearing_t_SetCachedSoundNode_0046B020(const Vec4* source, GraphNode_t* node, const Vec4* position)
{
    if (g_SoundNodeCacheFrame_006E7B28 == g_AiFrameCounter_0075F71C) {
        return;
    }
    g_SoundNodeCacheFrame_006E7B28 = g_AiFrameCounter_0075F71C;
    StorePosition(&g_SoundNodeCacheSource_006E7B2C.x, source);
    g_SoundNodeCacheNode_006E7B3C = node;
    StorePosition(&g_SoundNodeCachePosition_006E7B40.x, position);
}

// Reports the queued heard entity once its frame has come.
// @fn 0x0046B0A0 void(ecx)
extern "C" void AiHearing_t_FlushPendingEntity_0046B0A0(AiHearing_t* self)
{
    if (self->pendingEntityFrame == g_AiFrameCounter_0075F71C) {
        // The field called "level" holds the AI id of the enemy concerned.
        AiHearing_t_ReportHeardEntity_004B5750(self, self->pendingEntityId, self->pendingEntityLevel);
        AiHearing_t_ClearPendingEntity_0046B090(self);
    }
}

// Queues a heard entity for the next frame.
// @fn 0x00404380 void(ecx,s0,s1)
extern "C" void AiHearing_t_QueueHeardEntity_00404380(AiHearing_t* self, int32_t heardId, int32_t enemyId)
{
    self->pendingEntityFrame = g_AiFrameCounter_0075F71C + 1;
    self->pendingEntityLevel = enemyId;
    self->pendingEntityId = heardId;
}

// Queues a heard sound for the next frame. One that is still waiting is handed on right away.
// @fn 0x0046B220 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void AiHearing_t_QueuePendingSound_0046B220(AiHearing_t* self, int32_t level, GraphNode_t* node, const Vec4* position,
                                                       int32_t areaId, int32_t forwardPath, int32_t sourceId)
{
    if (self->pendingSoundFrame != 0) {
        self->pendingSoundFrame = g_AiFrameCounter_0075F71C;
        AiHearing_t_FlushPendingSound_0046B120(self);
    }
    uint32_t frame = g_AiFrameCounter_0075F71C;
    self->pendingSoundNode = node;
    self->pendingSoundLevel = level;
    self->pendingSoundFrame = frame + 1;
    StorePosition(self->pendingSoundPos, position);
    AT(int32_t, self, 0x74) = areaId;       // given to AITaskParams_t_SetAreaId
    AT(int32_t, self, 0x78) = forwardPath;  // 0 sets "reverse path" in the report
    self->pendingSoundSourceId = sourceId;
}

// Plays the queued reaction once its frame has come.
// @fn 0x0046B2C0 void(ecx)
extern "C" void AiHearing_t_FlushPendingReaction_0046B2C0(AiHearing_t* self)
{
    if (self->pendingReactionFrame == g_AiFrameCounter_0075F71C) {
        AiHearing_t_PlayHeardReaction_0046E1B0(self, self->pendingReactionLevel);
        AiHearing_t_ReactToSound_0046AD60(self, self->pendingReactionLevel, (const Vec4*)self->pendingReactionPos);
        AiHearing_t_ClearPendingReaction_0046B290(self);
    }
}

// Queues a reaction to a sound for two frames from now. One still waiting is played right away.
// @fn 0x0046B300 void(ecx,s0,s1)
extern "C" void AiHearing_t_QueuePendingReaction_0046B300(AiHearing_t* self, int32_t level, const Vec4* position)
{
    if (level == LEVEL_NONE || !position) {
        return;
    }
    if (self->pendingReactionFrame != 0) {
        self->pendingReactionFrame = g_AiFrameCounter_0075F71C;
        AiHearing_t_FlushPendingReaction_0046B2C0(self);
    }
    uint32_t frame = g_AiFrameCounter_0075F71C;
    self->pendingReactionLevel = level;
    self->pendingReactionFrame = frame + 2;
    StorePosition(self->pendingReactionPos, position);
}

// Clears everything, unless the object is in use.
// @fn 0x0046B390 void(ecx)
extern "C" void AiHearing_t_ResetFields_0046B390(AiHearing_t* self)
{
    if (self->active) {
        return;
    }
    self->enabled = 1;
    self->entity = nullptr;
    AT(int32_t, self, 0xC) = 0;  // second argument of cAI_SoundManager_t_QueryHeardSound
    self->deaf = 0;
    AT(uint8_t, self, 0x28) = 0;  // second argument of SetDeaf
    self->deafExpiry = 0;
    self->heardLevel = LEVEL_NONE;
    self->heardPos[3] = 0.0f;
    self->heardPos[2] = 0.0f;
    self->heardPos[1] = 0.0f;
    self->heardPos[0] = 0.0f;
    AiHearing_t_ResetAlertReaction_0046ACF0(self);
    AiHearing_t_ClearPendingEntity_0046B090(self);
    AiHearing_t_ClearPendingSound_0046B0F0(self);
    AiHearing_t_ClearPendingReaction_0046B290(self);
}

// Finds the node nearest to a sound and the position to use for it. Returns outPosition.
// @fn 0x0046B550 eax(ecx,s0,s1,s2)
extern "C" Vec4* AiHearing_t_ResolveSoundNode_0046B550(AiHearing_t* self, Vec4* outPosition, const Vec4* source, GraphNode_t** outNode)
{
    (void)self;
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!AiHearing_t_GetCachedSoundNode_0046AFB0(source, outNode, &position)) {
        GraphNode_t* node = Graph_FindNearestNode_00419B70(source);
        *outNode = node;
        Vec4 adjusted;
        position = *AiHearing_t_AdjustPositionToNode_0046B3E0(&adjusted, node, source);
        AiHearing_t_SetCachedSoundNode_0046B020(source, *outNode, &position);
    }
    StorePosition(&outPosition->x, &position);
    return outPosition;
}

// @fn 0x0041F280 void(ecx,s0)
extern "C" void AiHearing_t_Init_0041F280(AiHearing_t* self, AIEntity_t* entity)
{
    AiHearing_t_ResetFields_0046B390(self);
    self->entity = entity;
    self->active = 1;
}

// One frame of hearing: goes deaf inside the scripted zone, hands on what is due, then listens.
// @fn 0x0046B950 void(ecx,s0,s1)
extern "C" void AiHearing_t_Update_0046B950(AiHearing_t* self, word_t reactOnly, word_t evenIfDeaf)
{
    if (!self->enabled) {
        return;
    }
    CEntity* zone = g_DeafZoneEntity_00706514;
    if (zone && !(zone->flags & ENTITY_FLAG_800)) {
        const Vec4* zonePosition = EntityPosition(zone);
        const Vec4* ownPosition = EntityPosition((CEntity*)g_AiPeds_006E5A70[((AIEntity_t*)self->entity)->id]);
        if (g_DeafZoneRadius_00706518 > Vec3Distance_0041AFE0((const Vec3*)ownPosition, (const Vec3*)zonePosition)) {
            AiHearing_t_SetDeaf_0046AC60(self, DURATION_1_SECOND, 1);
        }
    }
    AiHearing_t_UpdateDeafTimer_007CBEC0(self);
    AiHearing_t_FlushPendingEntity_0046B0A0(self);
    AiHearing_t_FlushPendingSound_0046B120(self);
    AiHearing_t_FlushPendingReaction_0046B2C0(self);
    AiHearing_t_ProcessSounds_0046B670(self, reactOnly, evenIfDeaf);
}

// ---- AiKnownTarget_t ----

// Marks the target visible and starts the timer that ends it.
// @fn 0x007CBF30 void(ecx)
extern "C" void AiKnownTarget_t_StartLoseSightTimer_007CBF30(AiKnownTarget_t* self)
{
    if (!self->visible) {
        self->visible = 1;
        StartTimer(&self->loseSightTime, DURATION_1_SECOND);
    }
}

// Raises seen evidence of level 1 to level 2 and changes its source.
// @fn 0x0046BA40 void(ecx,s0)
extern "C" void AiKnownTarget_t_SetEvidenceSource_0046BA40(AiKnownTarget_t* self, int32_t sourceId)
{
    if (self->hasEvidence && self->evidenceSourceId != 0 && self->evidenceKind == EVIDENCE_SEEN && self->evidenceLevel == 1) {
        self->evidenceLevel = 2;
        self->evidenceSourceId = sourceId;
    }
}

// @fn 0x0046BA80 eax(ecx)
extern "C" int32_t AiKnownTarget_t_GetSeenLevel_0046BA80(AiKnownTarget_t* self)
{
    if (self->hasEvidence && self->evidenceKind == EVIDENCE_SEEN) {
        return self->evidenceLevel;
    }
    return LEVEL_NONE;
}

// @fn 0x0046BAA0 eax(ecx)
extern "C" int32_t AiKnownTarget_t_GetHeardLevel_0046BAA0(AiKnownTarget_t* self)
{
    if (self->hasEvidence && self->evidenceKind == EVIDENCE_HEARD) {
        return self->evidenceLevel;
    }
    return LEVEL_NONE;
}

// The predicted node, or the last known one without a prediction.
// @fn 0x0046BAD0 eax(ecx)
extern "C" GraphNode_t* AiKnownTarget_t_GetBestNode_0046BAD0(AiKnownTarget_t* self)
{
    return (GraphNode_t*)(self->hasPrediction ? self->predictedNode : self->lastKnownNode);
}

// The predicted position, or the last known one without a prediction.
// @fn 0x0046BAF0 eax(ecx)
extern "C" float* AiKnownTarget_t_GetBestPosition_0046BAF0(AiKnownTarget_t* self)
{
    return self->hasPrediction ? self->predictedPos : self->lastKnownPos;
}

// Gets who reported the pending area, unless that was acknowledged and +F4 is set.
// @fn 0x0046BB40 eax(ecx,s0)
extern "C" int32_t AiKnownTarget_t_GetAreaReporter_0046BB40(AiKnownTarget_t* self, int32_t* outReporterId)
{
    *outReporterId = 0;
    if (!self->hasPendingArea) {
        return 0;
    }
    if (self->areaAcknowledged && AT(int32_t, self, 0xF4) != 0) {
        return 0;
    }
    *outReporterId = self->areaReporterId;
    return 1;
}

// @fn 0x007CBFC0 void(ecx)
extern "C" void AiKnownTarget_t_AcknowledgeAreaReport_007CBFC0(AiKnownTarget_t* self)
{
    self->areaAcknowledged = 1;
    StartTimer(&self->areaAcknowledgeExpiry, DURATION_10_SECONDS);
}

// @fn 0x0046BD30 void(ecx)
extern "C" void AiKnownTarget_t_ClearPendingArea_0046BD30(AiKnownTarget_t* self)
{
    AT(int32_t, self, 0xD8) = AREA_REPORT_KIND_NONE;
    AT(int32_t, self, 0xDC) = 0;
    self->pendingAreaId = -1;
    self->areaReporterId = 0;
    self->hasPendingArea = 0;
}

// Forgets the acknowledgement when its time is up.
// @fn 0x007CC030 void(ecx)
extern "C" void AiKnownTarget_t_UpdateAcknowledgeTimer_007CC030(AiKnownTarget_t* self)
{
    if (self->areaAcknowledgeExpiry == 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->areaAcknowledgeExpiry)) {
        AiKnownTarget_t_ClearAreaAcknowledge_0046BD60(self);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// While the area is being announced: once the speech is finished the pending area becomes the
// reported one. Gives up when the time runs out.
// @fn 0x0046BEF0 void(ecx)
extern "C" void AiKnownTarget_t_UpdateAreaSpeech_0046BEF0(AiKnownTarget_t* self)
{
    if (self->speechExpiry == 0) {
        return;
    }
    if (cAI_UniqueIdManager_t_IsFinished_0043AF00(g_AiUniqueIdManager_006E7250, self->speechHandle)) {
        self->reportedAreaId = self->pendingAreaId;
        AT(int32_t, self, 0xD0) = AT(int32_t, self, 0xD8);
        AT(int32_t, self, 0xD4) = AT(int32_t, self, 0xDC);
        AiKnownTarget_t_ClearAreaSpeech_0046BD80(self);
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->speechExpiry)) {
        AiKnownTarget_t_ClearAreaSpeech_0046BD80(self);
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Counts updates in a row with +4C set; the fifth clears the shared state.
// @fn 0x0045BCE0 void(ecx)
extern "C" void AiKnownTarget_t_UpdateSharedCounter_0045BCE0(AiKnownTarget_t* self)
{
    if (AT(int32_t, self, 0x4C) != 0) {
        self->shareUpdateCount++;
        if (self->shareUpdateCount <= MAX_SHARE_UPDATES) {
            return;
        }
        AiKnownTarget_t_ClearSharedState_0046BC20(self);
        AT(int32_t, self, 0x44) = 0;
    }
    self->shareUpdateCount = 0;
}

// @fn 0x0046BFA0 void(ecx)
extern "C" void AiKnownTarget_t_StartLoseSightTimerIfVisible_0046BFA0(AiKnownTarget_t* self)
{
    if (self->visible && self->loseSightTime == 0) {
        StartTimer(&self->loseSightTime, DURATION_1_SECOND);
    }
}

// @fn 0x007CC0B0 void(ecx)
extern "C" void AiKnownTarget_t_StartEvidenceTimer_007CC0B0(AiKnownTarget_t* self)
{
    StartTimer(&self->evidenceTime, DURATION_1_SECOND);
}

// @fn 0x0046C050 void(ecx)
extern "C" void AiKnownTarget_t_StartQueuedEvidenceTimer_0046C050(AiKnownTarget_t* self)
{
    StartTimer(&self->queuedTime, DURATION_500_MS);
}

// @fn 0x0046C080 void(ecx)
extern "C" void AiKnownTarget_t_StartShareTimer_0046C080(AiKnownTarget_t* self)
{
    StartTimer(&self->shareTime, DURATION_1_SECOND);
}

// Takes the last known node and position from where the target really is.
// @fn 0x0046C0B0 void(ecx)
extern "C" void AiKnownTarget_t_UpdateLastKnownFromEntity_0046C0B0(AiKnownTarget_t* self)
{
    AIEntity_t* target = g_AiEntities_006E5B74[self->entityId];
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(target);
    // Not checked for null, as in the original.
    const Vec4* position = EntityPosition((CEntity*)g_AiPeds_006E5A70[target->id]);
    self->lastKnownNode = node;
    StorePosition(self->lastKnownPos, position);
}

// Whether the target holds a gun and has body flag 800000 set.
// @fn 0x0046C100 eax(ecx)
extern "C" int32_t AiKnownTarget_t_IsTargetAlertVisible_0046C100(AiKnownTarget_t* self)
{
    if (self->entityId == 0) {
        return 0;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[self->entityId];
    if (!target || !AIEntity_t_IsHoldingGun_00420570(target)) {
        return 0;
    }
    CPedPerception_t* perception = (CPedPerception_t*)g_AiPeds_006E5A70[self->entityId]->perception;
    return (perception->bodyFlags & BODY_FLAG_800000) != 0;
}

// Carries out a clear request, but only for seen evidence of level 3 without a source.
// @fn 0x0046A250 void(ecx)
extern "C" void AiKnownTarget_t_ProcessClearRequest_0046A250(AiKnownTarget_t* self)
{
    if (!self->clearRequested) {
        return;
    }
    self->clearRequested = 0;
    if (self->evidenceKind == EVIDENCE_SEEN && self->evidenceLevel == 3 && self->evidenceSourceId == 0) {
        AiKnownTarget_t_ClearEvidence_0046BC50(self);
        self->visible = 0;
        self->loseSightTime = 0;
        AT(int32_t, self, 0x3C) = 0;
        AT(int32_t, self, 0x40) = 0;
    }
}

// Raises a flag for a random time (10 to 14 seconds) when the player starts to crawl while +40 is set.
// @fn 0x0045D160 void(ecx)
extern "C" void AiKnownTarget_t_UpdatePlayerActionTimer_0045D160(AiKnownTarget_t* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (AT(int32_t, self, 0x40) != 0) {
        CAutoPed* ped = g_AiPeds_006E5A70[self->entityId];
        if ((((CEntity*)ped)->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
            if (((CPed*)ped)->m_pBodyAnim->currentState == BODY_STATE_CRAWL) {
                if (!self->playerActionActive) {
                    self->playerActionFlag = 1;
                    uint32_t extra = (uint32_t)Random_00401000() % 5;
                    self->playerActionExpiry = cGEN_Timer_t_GetTimeFromNow_00569B70((int32_t)(extra + 10));
                }
                self->playerActionActive = 1;
            } else {
                self->playerActionActive = 0;
            }
        }
    }
    if (self->playerActionFlag && cGEN_Timer_t_HasPassed_00569AB0(self->playerActionExpiry)) {
        self->playerActionFlag = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x0046C230 void(ecx)
extern "C" void AiKnownTarget_t_ShutdownIfActive_0046C230(AiKnownTarget_t* self)
{
    if (self->active) {
        AiKnownTarget_t_ClearActive_0046B9F0(self);
    }
}

// Decides from new evidence whether the target becomes visible, or starts to be lost.
// @fn 0x007CC110 void(ecx,s0,s1)
extern "C" void AiKnownTarget_t_UpdateVisibilityFlag_007CC110(AiKnownTarget_t* self, int32_t kind, int32_t level)
{
    if (!self->visible) {
        if (kind == EVIDENCE_SEEN && level >= 3) {
            self->visible = 1;
        }
        return;
    }
    if (AT(int32_t, self, 0x58) != 0 || (kind != EVIDENCE_SEEN && kind != EVIDENCE_HEARD)) {
        AiKnownTarget_t_StartLoseSightTimerIfVisible_0046BFA0(self);
    }
}

// Whether no predicted position is needed: +8C is set, or the evidence's source is close enough to
// the last known position (distance).
// @fn 0x0046C5A0 eax(ecx,s0)
extern "C" int32_t AiKnownTarget_t_ShouldDropEvidence_0046C5A0(AiKnownTarget_t* self, float distance)
{
    if (AT(int32_t, self, 0x8C) != 0) {
        return 1;
    }
    if (AiKnownTarget_t_IsTargetAlertVisible_0046C100(self) && distance < 30.0f) {
        return 1;
    }
    return self->hasEvidence && AT(int32_t, self, 0x7C) != 0 && distance < 20.0f;
}

// Checks once (+60) for a target that has a dark node next to it: true when it stands within
// 2.5 of the last known position.
// @fn 0x0046C600 eax(ecx)
extern "C" int32_t AiKnownTarget_t_IsLastPositionWrong_0046C600(AiKnownTarget_t* self)
{
    if (AT(int32_t, self, 0x60) != 0 || AT(int32_t, self, 0x5C) == 0 || AT(int32_t, self, 0x58) == 0 ||
        AT(int32_t, self, 0x38) != 0) {
        return 0;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[self->entityId];
    if (!AIEntity_t_FindDarkNeighbourNode_004204D0(target)) {
        AT(int32_t, self, 0x60) = 0;
        return 0;
    }
    AT(int32_t, self, 0x60) = 1;
    const Vec3* position = AIEntity_t_GetPosition_0041D3F0(target);
    return Vec3DistanceSquared_00415C60(position, (const Vec3*)self->lastKnownPos) < 6.25f;
}

// Clears everything, unless the object is in use.
// @fn 0x0046C670 void(ecx)
extern "C" void AiKnownTarget_t_ResetFields_0046C670(AiKnownTarget_t* self)
{
    if (self->active) {
        return;
    }
    self->entityId = 0;
    self->pursuerCount = 0;
    AiKnownTarget_t_ClearLastKnownPosition_0046BC30(self);
    self->visible = 0;
    self->loseSightTime = 0;
    AiKnownTarget_t_ClearShareState_0046C240(self);
    AT(int32_t, self, 0x44) = 0;
    AT(int32_t, self, 0x4C) = 0;
    self->shareUpdateCount = 0;
    AT(int32_t, self, 0x54) = 0;
    AT(int32_t, self, 0x58) = 0;
    AT(int32_t, self, 0x5C) = 0;
    AT(int32_t, self, 0x60) = 0;
    self->clearRequested = 0;
    AiKnownTarget_t_ClearEvidence_0046BC50(self);
    AiKnownTarget_t_ClearPrediction_0046BC80(self);
    AiKnownTarget_t_ClearQueuedEvidence_0046BCA0(self);
    AiKnownTarget_t_ClearIncomingEvidence_0046BCE0(self);
    AT(int32_t, self, 0xC8) = 0;
    AiKnownTarget_t_ClearReportedArea_0046BD10(self);
    AiKnownTarget_t_ClearAreaSpeech_0046BD80(self);
    self->playerActionActive = 0;
    self->playerActionFlag = 0;
}

// Ends visibility when the lose-sight timer is up, then looks at the incoming evidence.
// @fn 0x0046C6D0 void(ecx)
extern "C" void AiKnownTarget_t_UpdateVisibility_0046C6D0(AiKnownTarget_t* self)
{
    if (self->loseSightTime != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(self->loseSightTime)) {
            self->loseSightTime = 0;
            self->visible = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    if (!self->hasIncomingEvidence) {
        AiKnownTarget_t_StartLoseSightTimerIfVisible_0046BFA0(self);
        return;
    }
    AiKnownTarget_t_UpdateVisibilityFlag_007CC110(self, self->incomingKind, self->incomingLevel);
}

// Whether new evidence should replace old evidence. Of the same kind the higher level wins; on a
// tie the new evidence does, unless a reporter is given who is not nearer to the last known position
// than the source of the incoming evidence.
// @fn 0x0046CBC0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t AiKnownTarget_t_IsEvidenceBetter_0046CBC0(AiKnownTarget_t* self, int32_t newKind, int32_t newLevel,
                                                             int32_t oldKind, int32_t oldLevel, int32_t reporterId)
{
    if (newKind == EVIDENCE_SEEN && oldKind != EVIDENCE_SEEN) {
        // Seen beats the rest, except that strong heard evidence needs a seen level of 2 to 4.
        if (oldKind == EVIDENCE_HEARD && (oldLevel == 3 || oldLevel == 4)) {
            return newLevel >= 2 && newLevel <= 4;
        }
        return 1;
    }
    if (newKind != EVIDENCE_SEEN && oldKind == EVIDENCE_SEEN) {
        // Only strong evidence replaces a weak sighting, and not while the target is visible.
        return !self->visible && oldLevel >= 0 && oldLevel <= 1 && newLevel >= 3 && newLevel <= 4;
    }
    if (newLevel != oldLevel) {
        return newLevel > oldLevel;
    }
    if (reporterId == 0) {
        return 1;
    }
    return AiKnownTarget_t_IsReporterNearer_0046C4C0(self, reporterId);
}

// @fn 0x0046CCF0 void(ecx)
extern "C" void AiKnownTarget_t_Init_0046CCF0(AiKnownTarget_t* self)
{
    AiKnownTarget_t_ResetFields_0046C670(self);
    self->active = 1;
}
