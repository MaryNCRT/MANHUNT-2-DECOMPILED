// Two pack coordinators: the state updates of cAI_CoordinateInvestigate (listen, run, walk) and most
// of cAI_CoordinateKillEnemy (state updates, joining members to controllers, sight and sidestep tests).
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_MEMBERS = 16,
    MAX_CONTROLLERS = 16,
    MAX_SUBPACK_IDS = 32,

    // cAI_CoordinateInvestigate::state
    INVESTIGATE_LISTEN = 0,
    INVESTIGATE_RUN = 1,
    INVESTIGATE_WALK = 2,

    // Indexes of cAI_CoordinateInvestigate's awareness thresholds
    THRESHOLD_AFTER_LISTENING = 0,  // asked once the minimum listening time is over
    THRESHOLD_RUN = 1,
    THRESHOLD_WALK = 2,

    // cAI_CoordinateKillEnemy::state
    KILL_BLIND_COMBAT = 0,
    KILL_COMBAT = 1,
    KILL_ORBIT = 2,
    KILL_CHASE = 3,
    KILL_GOTO_GUNFIRE = 4,
    KILL_FOLLOW_THROUGH = 5,
    KILL_NONE = 6,

    // Controller kinds, kept beside the controller in the coordinator's list
    CONTROLLER_MELEE = 2,
    CONTROLLER_COMBAT_BLIND = 3,
    CONTROLLER_COVER_FIRST = 4,
    CONTROLLER_COVER = 5,
    CONTROLLER_COVER_LAST = 6,
    CONTROLLER_ORBIT = 8,
    CONTROLLER_GOTO = 9,
    CONTROLLER_STOP = 0x0B,
    CONTROLLER_FOLLOW_THROUGH = 0x0F,
    CONTROLLER_GOTO_GUNFIRE = 0x19,

    // Slot states of a coordinator's members
    SLOT_ASSIGNED = 0,
    SLOT_FREE = 1,

    COMMAND_CONTACT_REPORT = 0x14,
    COMMAND_COORDINATOR = 0x15,

    AWARENESS_BLIND_COMBAT = 4,  // cAI_Awareness_t::flags
    AWARENESS_LEVEL_NONE = 9,

    COMMS_PRIORITY = 7,
    SPEECH_COMBAT_COMMS = 1,
    SPEECH_ORBIT_COMMS = 2,
    SPEECH_INVESTIGATE_COMMS = 3,

    ANIM_PURPOSE_NONE = 0x22,
    PHRASE_ENEMY_NEAR = 0x0C,
    SOUND_ENEMY_NEAR = 0x0C,

    EVENT_MEMBER_IN_COMBAT = 0x2D,  // (?) sent once to a fighting member when the enemy has a gun

    PATH_CONNECTIONS = 0x23,
};

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern int32_t g_KillCommsSent_006E7AF0;         // counts combat comms
extern int32_t g_KillThresholdSets_006E7AF4;     // counts CreateThresholds calls
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world

float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
void ClearQueryResults_004DD7B0();
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
int32_t IsDistanceInRange_0045C4E0(const Vec4* a, const Vec4* b);

CGraphPath* CGraphPath_CGraphPath_007AA630(CGraphPath* self);
void CGraphPath_Dtor_004187B0(CGraphPath* self);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     GraphPathRequest_t* request);
void* GraphPathRequest_t_Set_00414F00(GraphPathRequest_t* self, word_t maxCost, uint8_t allowPartial);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

void* CreateCommand_0046D670(word_t type);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);

AISpeechRequest_t* AllocSpeechRequest_004902B0();
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, word_t speakerId, word_t priority);
void AISpeechRequest_t_SetNameId_00426000(AISpeechRequest_t* self, uint8_t nameId);
void AISpeechRequest_t_AddListener_004260C0(AISpeechRequest_t* self, word_t entityId);
// Two setters the linker merged with those of the script manager: here they store the request's
// speechType (+7C) and handle (+84).
word_t CEScriptManager_SetOnHunterIdle_005DF380(void* self, word_t speechType);
word_t CEScriptManager_SetOnStartStunned_005DF390(void* self, word_t handle);
word_t cAI_UniqueIdManager_t_NewId_004351A0(void* self);

AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
int32_t cAI_Awareness_t_IsFlag3Not4_00455FB0(cAI_Awareness_t* self);

AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
void cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(void* self, int32_t leaderId, int32_t enemyId);
void cAI_LeaderMemoryManager_t_SetEnemyFlag64_00437EB0(void* self, int32_t leaderId, int32_t enemyId);
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self);
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);

void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus);
word_t aAI_Controller_SetSignalFlag_0043B4E0(aAI_Controller* self, word_t flag);
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
word_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, int32_t* outIds);

void aAI_Coordinator_UpdateControllers_0043FD20(aAI_Coordinator* self);
void aAI_Coordinator_UpdateTaskWaits_00440A90(aAI_Coordinator* self);
void aAI_Coordinator_SetObjectiveDirty_004406E0(aAI_Coordinator* self);
word_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, word_t state);
word_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, word_t controllerKind);
void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t slot, word_t controller);
void aAI_Coordinator_SetSlotValue0C_0043FEC0(aAI_Coordinator* self, uint8_t slot, word_t value);
word_t aAI_Coordinator_GetSlotValue10_0043FF10(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotValue10_0043FEF0(aAI_Coordinator* self, uint8_t slot, word_t value);
void aAI_Coordinator_SetSlotTaskWait_007BBDB0(aAI_Coordinator* self, uint8_t slot, int32_t taskId);
word_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
int32_t aAI_Coordinator_FindEntityNearestTo_00440BE0(aAI_Coordinator* self, const float* position);
int32_t aAI_Coordinator_CanLeaveCombat_007BBF60(aAI_Coordinator* self, int32_t seenLevel, int32_t sourceEntityId);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t kind);
aAI_Controller* aAI_Coordinator_CreateControllerCombatMelee_00440160(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerCombatCover_004401C0(aAI_Coordinator* self);

void cAI_CoordinateInvestigate_ReleaseLeadEntity_007C3E70(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_ReleaseFinishedMembers_007C4460(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_AssignMembers_0045A9F0(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_RemoveRunController_007C3FD0(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_RemoveStopController_007C4080(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_StartWalk_0044F380(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness);
void cAI_CoordinateInvestigate_StartRun_007C4880(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness,
                                                 int32_t startTimer);
int32_t cAI_CoordinateInvestigate_IsThresholdReached_007C4680(cAI_CoordinateInvestigate* self, int32_t index,
                                                              cAI_Awareness_t* awareness);
int32_t cAI_CoordinateInvestigate_CheckTargetSeenTimer_007C4250(cAI_CoordinateInvestigate* self);
int32_t cAI_CoordinateInvestigate_IsMemberNearTarget_00459FA0(cAI_CoordinateInvestigate* self);
word_t cAI_CoordinateInvestigate_TakeArrivedFlag_00459350(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_RefreshController_0045A180(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness,
                                                          int32_t moveSpeedKind);
void cAI_CoordinateInvestigate_SayFoundNothing_007C4160(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_SayInvestigateComms_00429130(cAI_CoordinateInvestigate* self, uint8_t slot);
void cAI_CoordinateInvestigate_UpdateTarget_00459BD0(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness);
void cAI_CoordinateInvestigate_UpdateStart_007C4E90(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness);
void cAI_CoordinateInvestigate_UpdateWalking_007C4930(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness);

void cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(cAI_CoordinateKillEnemy* self, int32_t fromState,
                                                            int32_t toState, cAI_Awareness_t* threshold);
void cAI_CoordinateKillEnemy_SetThreshold_0045B590(cAI_CoordinateKillEnemy* self, word_t from, word_t to, word_t threshold);
int32_t cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(cAI_CoordinateKillEnemy* self, int32_t from, int32_t to,
                                                            cAI_Awareness_t* awareness);
int32_t cAI_CoordinateKillEnemy_UpdateLostTimer_007C5630(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_StartLostTimer_0045BD40(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_StartChase_0045C040(cAI_CoordinateKillEnemy* self, uint32_t useHighLimit);
void cAI_CoordinateKillEnemy_StartChaseOrGunfire_00445DF0(cAI_CoordinateKillEnemy* self, uint32_t useHighLimit);
void cAI_CoordinateKillEnemy_ChooseCombatStart_0045CE30(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_SwitchToFollowThrough_0044BA10(cAI_CoordinateKillEnemy* self, word_t awareness);
void cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_RemoveGotoGunfireController_007C51E0(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_CanSidestepObstacle_0045C9F0(cAI_CoordinateKillEnemy* self, int32_t entityId);
int32_t cAI_CoordinateKillEnemy_IsEnemyUsingGun_007C5370(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_IsArmedEnemySeen_007C5322(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness);
int32_t cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_ReportEnemyPosition_007C5540(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_UpdateTarget_0045C0D0(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness);
void cAI_CoordinateKillEnemy_UpdateBlindCombat_007C59D0(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness);
void cAI_CoordinateKillEnemy_UpdateOrbit_007C5D30(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness);
}
// @abi 0x007C4250 eax(ecx)
// @abi 0x00459FA0 eax(ecx)
// @abi 0x0045A180 void(ecx,s0,s1)
// @abi 0x00459BD0 void(ecx,s0)
// @abi 0x0045A9F0 void(ecx)
// @abi 0x007ADFA0 void(ecx,s0,s1)
// @abi 0x00440BE0 eax(ecx,s0)
// @abi 0x0045C9F0 eax(ecx,s0)
// @abi 0x007C59D0 void(ecx,s0)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x005DF390 eax(ecx,s0)

// The entity id of the pack's leader, by which the leader memory is looked up.
static int32_t LeaderId(const aAI_Coordinator* self)
{
    return AT(int32_t, self->pack, 0x10);
}

// Where the entity stands (in its clump's frame), null if it has no ped.
static const Vec3* EntityPosition(const AIEntity_t* entity)
{
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (ped == nullptr) {
        return nullptr;
    }
    uint8_t* frame = *(uint8_t**)ped->clump;
    return (const Vec3*)(frame + 0x70);
}

// Virtual 2C of a controller: carry out a command from its coordinator.
static void GiveCommand(aAI_Controller* controller, AITaskParams_t* command, aAI_Coordinator* sender)
{
    CallThis<void>(VFUNC(controller, 0x2C), controller, command, sender);
}

// What the leader knows of the enemy, or an empty record. Release it with ReleaseEnemyInfo.
static cAI_Awareness_t* GetEnemyInfo(aAI_Coordinator* self, int32_t enemyId)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(g_AiLeaderMemoryManager_006E6D80,
                                                                            LeaderId(self), enemyId,
                                                                            &g_AiContactInfo_006E4AFC);
    if (info == nullptr) {
        info = AllocFactIfNull_007BBD40(nullptr);
    }
    return (cAI_Awareness_t*)info;
}

static void ReleaseEnemyInfo(cAI_Awareness_t* awareness)
{
    AIContactInfo_t_ClearValid_00427130((AIContactInfo_t*)awareness);
    DeleteAIContactInfo_004AF830((AIContactInfo_t*)awareness);
}

// Makes the members that wait for comms listeners of the leader's message, and queues it.
static void SendCommsToWaitingMembers(aAI_Coordinator* self, AISpeechRequest_t* request)
{
    int32_t messageId = (int32_t)cAI_UniqueIdManager_t_NewId_004351A0(g_AiUniqueIdManager_006E7250);
    CEScriptManager_SetOnStartStunned_005DF390(request, messageId);

    uint8_t numListeners = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0 || aAI_Coordinator_GetSlotValue10_0043FF10(self, slot) == 0) {
            continue;
        }
        aAI_Coordinator_SetSlotValue10_0043FEF0(self, slot, 0);
        aAI_Coordinator_SetSlotValue0C_0043FEC0(self, slot, 1);
        aAI_Coordinator_SetSlotTaskWait_007BBDB0(self, slot, messageId);
        AISpeechRequest_t_AddListener_004260C0(request, entityId);
        numListeners++;
        if (numListeners == self->count) {
            break;
        }
    }
    // The coordinator's pack pointer is used as the leader's AIEntity_t here.
    AIEntity_t_QueueSpeechRequest_007ADFA0((AIEntity_t*)self->pack, request, 0);
}

// ---- cAI_CoordinateInvestigate ----

static void SwitchFromRunToWalk(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    cAI_CoordinateInvestigate_RemoveRunController_007C3FD0(self);
    cAI_CoordinateInvestigate_StartWalk_0044F380(self, awareness);
}

// State "run": walk once the target is noticed again, seen for long enough or close; otherwise
// refresh the controller when the members have arrived.
// @fn 0x007C49E0 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_UpdateRunning_007C49E0(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    if (self->value378 != 0) {
        SwitchFromRunToWalk(self, awareness);
        self->surprised = 1;
        self->value378 = 0;
        return;
    }
    if (cAI_CoordinateInvestigate_IsThresholdReached_007C4680(self, THRESHOLD_WALK, awareness) != 0) {
        SwitchFromRunToWalk(self, awareness);
        self->surprised = 1;
        return;
    }

    if (awareness->seenLevel == AWARENESS_LEVEL_NONE) {
        self->seenTimer = 0;
    } else if (cAI_CoordinateInvestigate_CheckTargetSeenTimer_007C4250(self) != 0) {
        SwitchFromRunToWalk(self, awareness);
        return;
    }
    if (cAI_CoordinateInvestigate_IsMemberNearTarget_00459FA0(self) != 0) {
        SwitchFromRunToWalk(self, awareness);
        return;
    }
    if (cAI_CoordinateInvestigate_TakeArrivedFlag_00459350(self) != 0) {
        cAI_CoordinateInvestigate_RefreshController_0045A180(self, awareness, 1);
        cAI_CoordinateInvestigate_SayFoundNothing_007C4160(self);
    }
}

static void SwitchFromListenToRun(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    cAI_CoordinateInvestigate_RemoveStopController_007C4080(self);
    self->resetSpeech = 1;
    cAI_CoordinateInvestigate_StartRun_007C4880(self, awareness, 1);
}

// State "listen": run when enough is noticed (less is needed after the minimum time); when the
// listening time is over one waiting member speaks and the objective is looked at again.
// @fn 0x007C4B60 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_UpdateListening_007C4B60(cAI_CoordinateInvestigate* self,
                                                                   cAI_Awareness_t* awareness)
{
    if (cAI_CoordinateInvestigate_IsThresholdReached_007C4680(self, THRESHOLD_RUN, awareness) != 0) {
        SwitchFromListenToRun(self, awareness);
        return;
    }
    if (cAI_CoordinateInvestigate_TakeArrivedFlag_00459350(self) != 0) {
        SwitchFromListenToRun(self, awareness);
        self->sayFoundNothing = 0;
        return;
    }

    if (self->minListenTimer != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(self->minListenTimer) != 0
            && cAI_CoordinateInvestigate_IsThresholdReached_007C4680(self, THRESHOLD_AFTER_LISTENING, awareness) != 0) {
            SwitchFromListenToRun(self, awareness);
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }

    if (self->listenTimer != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(self->listenTimer) != 0) {
            self->listenTimer = 0;
            uint8_t membersSeen = 0;
            for (uint8_t slot = 0; slot < MAX_MEMBERS && membersSeen != self->count; slot++) {
                if (self->ids[slot] == 0) {
                    continue;
                }
                membersSeen++;
                if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == SLOT_ASSIGNED
                    && aAI_Coordinator_GetSlotValue04_0043FE60(self, slot) == CONTROLLER_STOP) {
                    cAI_CoordinateInvestigate_SayInvestigateComms_00429130(self, slot);
                    break;
                }
            }
            cAI_CoordinateInvestigate_RemoveStopController_007C4080(self);
            aAI_Coordinator_SetObjectiveDirty_004406E0(self);
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// Fetches what the leader knows of the target and runs the current state on it.
// @fn 0x00491DA0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_UpdateState_00491DA0(cAI_CoordinateInvestigate* self)
{
    cAI_Awareness_t* awareness = GetEnemyInfo(self, self->enemyId);
    cAI_CoordinateInvestigate_UpdateTarget_00459BD0(self, awareness);

    switch (self->state) {
    case INVESTIGATE_LISTEN:
        cAI_CoordinateInvestigate_UpdateListening_007C4B60(self, awareness);
        break;
    case INVESTIGATE_RUN:
        cAI_CoordinateInvestigate_UpdateRunning_007C49E0(self, awareness);
        break;
    case INVESTIGATE_WALK:
        cAI_CoordinateInvestigate_UpdateWalking_007C4930(self, awareness);
        break;
    default:
        cAI_CoordinateInvestigate_UpdateStart_007C4E90(self, awareness);
        break;
    }

    if (self->hasHeard == 0) {
        self->hasHeard = awareness->seenLevel != AWARENESS_LEVEL_NONE;
    }
    ReleaseEnemyInfo(awareness);
}

// Lets the leader tell the waiting members about the place to investigate.
static void SendInvestigateComms(cAI_CoordinateInvestigate* self)
{
    if (self->commsPending == 0) {
        return;
    }
    self->commsPending = 0;
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, LeaderId(self), COMMS_PRIORITY);
    CEScriptManager_SetOnHunterIdle_005DF380(request, SPEECH_INVESTIGATE_COMMS);
    AISpeechRequest_t_SetNameId_00426000(request, AT(uint8_t, self->targetNode, 0x1D));
    SendCommsToWaitingMembers(self, request);
}

// Virtual 24: one update of the coordinator, while it has members.
// @fn 0x0045AF70 void(ecx)
extern "C" void cAI_CoordinateInvestigate_Update_0045AF70(cAI_CoordinateInvestigate* self)
{
    if (self->count == 0) {
        return;
    }
    cAI_CoordinateInvestigate_ReleaseLeadEntity_007C3E70(self);
    cAI_CoordinateInvestigate_UpdateState_00491DA0(self);
    cAI_CoordinateInvestigate_ReleaseFinishedMembers_007C4460(self);
    cAI_CoordinateInvestigate_AssignMembers_0045A9F0(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
    SendInvestigateComms(self);
}

// ---- cAI_CoordinateKillEnemy ----

// Lets the leader tell the waiting members about the fight. With a lead entity that waits for
// its own comms to be requested.
// @fn 0x0045BB00 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_SendCombatComms_0045BB00(cAI_CoordinateKillEnemy* self)
{
    if (self->hasLeadEntity != 0 && self->requestComms == 0) {
        return;
    }
    if (self->commsPending == 0) {
        return;
    }
    self->commsPending = 0;
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, LeaderId(self), COMMS_PRIORITY);
    g_KillCommsSent_006E7AF0++;
    CEScriptManager_SetOnHunterIdle_005DF380(request, self->state == KILL_ORBIT ? SPEECH_ORBIT_COMMS : SPEECH_COMBAT_COMMS);
    SendCommsToWaitingMembers(self, request);
}

static void StartMelee(cAI_CoordinateKillEnemy* self)
{
    aAI_Controller* controller = aAI_Coordinator_CreateControllerCombatMelee_00440160(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_MELEE);
    self->isMelee = 1;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->enemyId);
    AITaskParams_t_SetAreaId_00427BA0(command, self->value2E8);
    AITaskParams_t_SetReversePath_004275E0(command, aAI_Coordinator_GetSubpackValue20_0041BE56(self) == 0);
    AITaskParams_t_SetDuration_00427C80(command, self->longLostTimer);
    GiveCommand(controller, command, self);
}

static void StartCover(cAI_CoordinateKillEnemy* self)
{
    aAI_Controller* controller = aAI_Coordinator_CreateControllerCombatCover_004401C0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_COVER);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->enemyId);
    AITaskParams_t_SetAreaId_00427BA0(command, 6);
    AITaskParams_t_SetDuration_00427C80(command, self->longLostTimer);
    GiveCommand(controller, command, self);
}

// Starts fighting, in melee or from cover as the subpack's combat type asks.
// @fn 0x0045BFD0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_StartCombat_0045BFD0(cAI_CoordinateKillEnemy* self)
{
    int32_t enemyId = self->enemyId;
    self->state = KILL_COMBAT;
    if (AIEntity_t_IsHoldingGun_00420570(g_AiEntities_006E5B74[enemyId]) != 0) {
        self->enemyHadGun = 1;
        self->enemyHadGunCopy = 1;
    }

    switch (aAI_Coordinator_GetSubpackValue20_0041BE56(self)) {
    case 0:
    case 3:
        StartMelee(self);
        break;
    case 1:
    case 2:
        StartCover(self);
        break;
    }
}

static cAI_Awareness_t* NewThreshold(int32_t seenLevel, int32_t heardLevel)
{
    cAI_Awareness_t* threshold = (cAI_Awareness_t*)AllocFactIfNull_007BBD40(nullptr);
    threshold->heardLevel = heardLevel;
    threshold->seenLevel = seenLevel;
    return threshold;
}

// Sets how much must be seen or heard of the enemy for each change of state.
// @fn 0x007C5800 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_CreateThresholds_007C5800(cAI_CoordinateKillEnemy* self)
{
    g_KillThresholdSets_006E7AF4++;
    cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(self, 0, 0, NewThreshold(1, AWARENESS_LEVEL_NONE));
    cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(self, 2, 2, NewThreshold(1, 1));
    cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(self, 3, 3, NewThreshold(1, 1));
    cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(self, 2, 0, NewThreshold(3, AWARENESS_LEVEL_NONE));
    cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(self, 3, 0, NewThreshold(3, AWARENESS_LEVEL_NONE));
    cAI_CoordinateKillEnemy_SetThresholdForStates_007C56F0(self, 3, 2, NewThreshold(2, AWARENESS_LEVEL_NONE));
    cAI_CoordinateKillEnemy_SetThreshold_0045B590(self, 5, 3, (word_t)NewThreshold(2, 2));
}

// Whether the entity is within 20 of the position.
static bool IsEntityNear(const AIEntity_t* entity, const Vec3* position)
{
    if (entity == nullptr) {
        return false;
    }
    const Vec3* entityPosition = EntityPosition(entity);
    return entityPosition != nullptr && !(Vec3DistanceSquared_00415C60(entityPosition, position) > 400.0f);
}

// Whether anyone of the objective's subpack is within 20 of the enemy.
// @fn 0x0045C200 eax(ecx)
extern "C" int32_t cAI_CoordinateKillEnemy_IsAnyPackMemberNear_0045C200(cAI_CoordinateKillEnemy* self)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr) {
        return 0;
    }
    const Vec3* enemyPosition = EntityPosition(enemy);
    if (enemyPosition == nullptr) {
        return 0;
    }

    int32_t memberIds[MAX_SUBPACK_IDS];
    uint8_t numMembers = (uint8_t)aAI_Objective_GetSubpackEntityIds_00440F70(self->objective, memberIds);
    for (uint8_t i = 0; i < numMembers; i++) {
        if (memberIds[i] != 0 && IsEntityNear(g_AiEntities_006E5B74[memberIds[i]], enemyPosition)) {
            return 1;
        }
    }
    return 0;
}

// Whether a member of this coordinator is within 20 of the enemy.
// @fn 0x0045C2D0 eax(ecx)
extern "C" int32_t cAI_CoordinateKillEnemy_IsAnyMemberNear_0045C2D0(cAI_CoordinateKillEnemy* self)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr) {
        return 0;
    }
    const Vec3* enemyPosition = EntityPosition(enemy);
    if (enemyPosition == nullptr) {
        return 0;
    }

    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS && membersSeen != self->count; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        membersSeen++;
        if (IsEntityNear(g_AiEntities_006E5B74[entityId], enemyPosition)) {
            return 1;
        }
    }
    return 0;
}

// Whether a member within 5 of an armed enemy has a free line to it, eye to eye. Only asked when
// the awareness comes from no particular entity; success is noted in the leader's memory.
// @fn 0x0045C380 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateKillEnemy_HasLineOfSightToEnemy_0045C380(cAI_CoordinateKillEnemy* self,
                                                                          cAI_Awareness_t* awareness)
{
    if (self->count == 0 || awareness->sourceEntityId != 0) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr || AIEntity_t_IsHoldingWeapon_004204F0(enemy) == 0) {
        return 0;
    }
    const Vec4* enemyPosition = (const Vec4*)AIEntity_t_GetPosition_0041D3F0(enemy);
    if (enemyPosition == nullptr) {
        return 0;
    }
    Vec4 enemyEye = *enemyPosition;
    enemyEye.y = (float)(enemyEye.y + 1.5);

    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS && membersSeen != self->count; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        membersSeen++;
        AIEntity_t* member = g_AiEntities_006E5B74[entityId];
        if (member == nullptr) {
            continue;
        }
        const Vec4* memberPosition = (const Vec4*)AIEntity_t_GetPosition_0041D3F0(member);
        if (memberPosition == nullptr) {
            continue;
        }
        Vec4 memberEye = *memberPosition;
        memberEye.y = (float)(memberEye.y + 1.5);
        if (Vec3DistanceSquared_00415C60((const Vec3*)&memberEye, (const Vec3*)&enemyEye) > 25.0f) {
            continue;
        }
        if (IsLineBlocked_00416420(&enemyEye, &memberEye, false) == 0) {
            cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId);
            return 1;
        }
    }
    return 0;
}

// Tests a line beside an obstacle, whose hit points from both sides are given: a little outside
// both points and moved sideways by the sidestep offset. When the line hits the same single
// obstacle from both sides again, tries once more from the new hit points, up to a distance of 3.
// @fn 0x0045C560 eax(ecx,s0,s1)
extern "C" int32_t cAI_CoordinateKillEnemy_IsSidestepClear_0045C560(cAI_CoordinateKillEnemy* self, const Vec4* nearHit,
                                                                    const Vec4* farHit)
{
    if (self->sidestepDistance > 3.0f) {
        return 0;
    }

    Vec4 nearPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&nearPoint, nearHit, self->backDirection);
    Vec4 farPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&farPoint, farHit, self->throughDirection);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, &nearPoint, self->sidestepOffset);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &farPoint, self->sidestepOffset);

    ColLine_t forwardLine;
    ColLine_t_ColLine_t_00415CF0(&forwardLine, &start, &end);
    ClearQueryResults_004DD7B0();
    bool forwardClear = ColLine_t_HitWorldAll_004D59C0(&forwardLine) == 0;
    if (g_QueryResultCount_0070526C > 1) {
        return 0;
    }
    // Read even when nothing was hit, as in the original; the point is not used then.
    Vec4 newNearHit = *(const Vec4*)&g_QueryResults_00705268[0]->point;

    ColLine_t backLine;
    ColLine_t_ColLine_t_00415CF0(&backLine, &end, &start);
    ClearQueryResults_004DD7B0();
    if (ColLine_t_HitWorldAll_004D59C0(&backLine) == 0) {
        return forwardClear;
    }
    if (forwardClear || g_QueryResultCount_0070526C > 1) {
        return 0;
    }
    Vec4 newFarHit = *(const Vec4*)&g_QueryResults_00705268[0]->point;
    if (IsDistanceInRange_0045C4E0(&newNearHit, &newFarHit) == 0) {
        return 0;
    }
    self->sidestepDistance = (float)(self->sidestepDistance + 0.5);
    return cAI_CoordinateKillEnemy_IsSidestepClear_0045C560(self, &newNearHit, &newFarHit);
}

// State "combat": fight blind when the enemy is only known to be near, chase it when it got away.
// @fn 0x0045CCD0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateCombat_0045CCD0(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    int32_t justLost = cAI_CoordinateKillEnemy_UpdateLostTimer_007C5630(self);
    int32_t hasLineOfSight = 0;
    if (justLost != 0) {
        hasLineOfSight = cAI_CoordinateKillEnemy_HasLineOfSightToEnemy_0045C380(self, awareness);
    }
    if ((awareness->flags & AWARENESS_BLIND_COMBAT) != 0 || hasLineOfSight != 0) {
        cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(self);
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
        return;
    }
    if (justLost != 0) {
        return;
    }

    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 1, 1, awareness) != 0) {
        if (aAI_Coordinator_CanLeaveCombat_007BBF60(self, awareness->seenLevel, awareness->sourceEntityId) == 0) {
            // Still fighting: note when a melee enemy takes out a gun.
            if (self->enemyHadGun == 0 && self->isMelee != 0
                && AIEntity_t_IsHoldingGun_00420570(g_AiEntities_006E5B74[self->enemyId]) != 0) {
                self->enemyHadGun = 1;
                self->enemyHadGunCopy = 1;
            }
            return;
        }
        cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(self);
    } else {
        if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 2, 2, awareness) != 0) {
            return;
        }
        int32_t nearestId = aAI_Coordinator_FindEntityNearestTo_00440BE0(self, self->targetPosition);
        if (nearestId != 0 && cAI_CoordinateKillEnemy_CanSidestepObstacle_0045C9F0(self, nearestId) != 0) {
            return;
        }
        cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(self);
        if (IsPlayerIdentifier_0040FAA2(self->enemyId) != 0) {
            CAutoPed* enemyPed = g_AiPeds_006E5A70[self->enemyId];
            if (enemyPed != nullptr && enemyPed->health <= 0.0f) {
                self->objective->finished = 1;
                return;
            }
        }
    }
    cAI_CoordinateKillEnemy_StartChase_0045C040(self, 0);
    self->value3A8 = 0;
}

// Whether to stop moving and fight, because the enemy uses a gun near a member (or a member
// asked for it).
static bool CheckWantsCombat(cAI_CoordinateKillEnemy* self)
{
    if (self->wantsCombat == 0 && cAI_CoordinateKillEnemy_IsEnemyUsingGun_007C5370(self) != 0) {
        self->wantsCombat = cAI_CoordinateKillEnemy_IsAnyMemberNear_0045C2D0(self);
    }
    return self->wantsCombat != 0;
}

static void EnterWantedCombat(cAI_CoordinateKillEnemy* self)
{
    cAI_CoordinateKillEnemy_ReportEnemyPosition_007C5540(self);
    cAI_CoordinateKillEnemy_ChooseCombatStart_0045CE30(self);
    self->wantsCombat = 0;
    cAI_CoordinateKillEnemy_StartLostTimer_0045BD40(self);
}

// State "chase": fight as soon as the enemy is noticed well enough or shoots nearby.
// @fn 0x007C5E50 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateChase_007C5E50(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    if ((awareness->flags & AWARENESS_BLIND_COMBAT) != 0) {
        cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(self);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 1, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(self);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }
    if (CheckWantsCombat(self)) {
        cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(self);
        EnterWantedCombat(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 2, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
    }
}

// State "go to gunfire": the same decisions as in a chase.
// @fn 0x007C6020 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateGotoGunfire_007C6020(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    if ((awareness->flags & AWARENESS_BLIND_COMBAT) != 0) {
        cAI_CoordinateKillEnemy_RemoveGotoGunfireController_007C51E0(self);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 1, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveGotoGunfireController_007C51E0(self);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }
    if (CheckWantsCombat(self)) {
        cAI_CoordinateKillEnemy_RemoveGotoGunfireController_007C51E0(self);
        EnterWantedCombat(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 2, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveGotoGunfireController_007C51E0(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
    }
}

// State "follow through": as in a chase, but goes back to chasing on a fainter trace.
// @fn 0x0042A710 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateFollowThrough_0042A710(cAI_CoordinateKillEnemy* self,
                                                                     cAI_Awareness_t* awareness)
{
    if ((awareness->flags & AWARENESS_BLIND_COMBAT) != 0) {
        cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(self);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 1, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(self);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }
    if (CheckWantsCombat(self)) {
        cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(self);
        EnterWantedCombat(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 2, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 5, 3, awareness) != 0) {
        cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(self);
        cAI_CoordinateKillEnemy_StartChaseOrGunfire_00445DF0(self, cAI_Awareness_t_IsFlag3Not4_00455FB0(awareness));
    }
}

// Whether an entity sees the enemy.
static int32_t IsSeenByEntity(const cAI_Awareness_t* awareness)
{
    return awareness->seenLevel != AWARENESS_LEVEL_NONE && awareness->sourceEntityId != 0;
}

// The first decision: fight, fight blind (also against an armed enemy in the dark) or chase.
// @fn 0x007C61E0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateStart_007C61E0(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    self->isVisible = IsSeenByEntity(awareness);
    cAI_CoordinateKillEnemy_UpdateTarget_0045C0D0(self, awareness);

    if ((awareness->flags & AWARENESS_BLIND_COMBAT) != 0) {
        if (self->wantsCombat != 0) {
            cAI_CoordinateKillEnemy_ChooseCombatStart_0045CE30(self);
            self->wantsCombat = 0;
        } else {
            cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
        }
        return;
    }

    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 1, awareness) != 0) {
        if (cAI_CoordinateKillEnemy_IsArmedEnemySeen_007C5322(self, awareness) == 0
            || cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0(self) == 0) {
            cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
            return;
        }
        cAI_LeaderMemoryManager_t_SetEnemyFlag64_00437EB0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId);
        AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_CONTACT_REPORT);
        AITaskParams_t_SetSenseKind_00427F10(report, 3);
        cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId,
                                                             report);
        cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId);
        self->wantsCombat = 0;
        cAI_CoordinateKillEnemy_StartBlindCombat_0045BF90(self);
        return;
    }

    if (self->wantsCombat != 0) {
        cAI_CoordinateKillEnemy_ChooseCombatStart_0045CE30(self);
        self->wantsCombat = 0;
        return;
    }
    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 2, awareness) != 0) {
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }
    cAI_CoordinateKillEnemy_StartChase_0045C040(self, cAI_Awareness_t_IsFlag3Not4_00455FB0(awareness));
}

// Fetches what the leader knows of the enemy and runs the current state on it. Then takes over
// the enemy's place, or, when a chase has just lost an enemy that was seen, follows through.
// @fn 0x0045D290 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_UpdateState_0045D290(cAI_CoordinateKillEnemy* self)
{
    int32_t& hadContact = AT(int32_t, self, 0x380);  // the last update took over the enemy's place
    cAI_Awareness_t* awareness = GetEnemyInfo(self, self->enemyId);

    switch (self->state) {
    case KILL_BLIND_COMBAT:
        cAI_CoordinateKillEnemy_UpdateBlindCombat_007C59D0(self, awareness);
        break;
    case KILL_COMBAT:
        cAI_CoordinateKillEnemy_UpdateCombat_0045CCD0(self, awareness);
        break;
    case KILL_ORBIT:
        cAI_CoordinateKillEnemy_UpdateOrbit_007C5D30(self, awareness);
        break;
    case KILL_CHASE:
        cAI_CoordinateKillEnemy_UpdateChase_007C5E50(self, awareness);
        break;
    case KILL_GOTO_GUNFIRE:
        cAI_CoordinateKillEnemy_UpdateGotoGunfire_007C6020(self, awareness);
        break;
    case KILL_FOLLOW_THROUGH:
        cAI_CoordinateKillEnemy_UpdateFollowThrough_0042A710(self, awareness);
        break;
    default:
        cAI_CoordinateKillEnemy_UpdateStart_007C61E0(self, awareness);
        break;
    }

    if (self->isVisible == 0) {
        self->isVisible = IsSeenByEntity(awareness);
    }

    int32_t state = self->state;
    if (state == KILL_CHASE && cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 3, awareness) == 0) {
        if (hadContact != 0 && self->isVisible != 0) {
            cAI_CoordinateKillEnemy_SwitchToFollowThrough_0044BA10(self, (word_t)awareness);
            self->isVisible = 0;
        }
        ReleaseEnemyInfo(awareness);
        hadContact = 0;
        return;
    }
    if (state != KILL_NONE) {
        cAI_CoordinateKillEnemy_UpdateTarget_0045C0D0(self, awareness);
        hadContact = 1;
    }
    ReleaseEnemyInfo(awareness);
}

// Asks for combat, and lets the member shout, when the enemy is within 2 of its last known place
// and within 7 of the member. With no free line to that place it must be within 5 and a short
// path must lead there.
// @fn 0x0045D3E0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_RequestCombatIfEnemyNear_0045D3E0(cAI_CoordinateKillEnemy* self, int32_t entityId)
{
    if (self->value3A8 == 0) {
        return;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr) {
        return;
    }
    const Vec3* enemyPosition = EntityPosition(enemy);  // used without a null check, as in the original
    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, enemyPosition, self->targetPosition);
    if (Vec3_LengthSquared_0060DA30(&moved) > 4.0f) {
        return;
    }
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (member == nullptr) {
        return;
    }
    const Vec3* memberPosition = AIEntity_t_GetPosition_0041D3F0(member);
    float distanceSq = Vec3DistanceSquared_00415C60(memberPosition, enemyPosition);
    if (distanceSq > 49.0f) {
        return;
    }

    // Places outside the loaded world count as blocked for this one test.
    Vec4 eye = *(const Vec4*)memberPosition;
    bool oldUnloadedResult = g_UnloadedWorldResult_00704FF8 != 0;
    g_UnloadedWorldResult_00704FF8 = 1;
    eye.y = (float)(eye.y + 1.0);
    bool blocked = IsLineBlocked_00416420(&eye, (const Vec4*)self->targetNode, false) != 0;
    g_UnloadedWorldResult_00704FF8 = oldUnloadedResult;

    if (blocked) {
        if (distanceSq > 25.0f) {
            return;
        }
        CGraphPath path;
        CGraphPath_CGraphPath_007AA630(&path);
        GraphNode_t* memberNode = AIEntity_t_GetCurrentNode_004204B0(member);
        GraphNode_t* enemyNode = AIEntity_t_GetCurrentNode_004204B0(enemy);
        GraphPathRequest_t request;
        GraphPathRequest_t_Set_00414F00(&request, 4, false);
        int32_t found = CGraphPath_FindPath_0041A180(&path, memberNode, enemyNode, PATH_CONNECTIONS, &request);
        CGraphPath_Dtor_004187B0(&path);
        if (found == 0) {
            return;
        }
    }

    aAI_Controller_Speak_007B91B0(self, entityId, ANIM_PURPOSE_NONE, PHRASE_ENEMY_NEAR);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, SOUND_ENEMY_NEAR, g_AiPeds_006E5A70[entityId],
                                                   self->enemyId);
    self->wantsCombat = 1;
}

// Controllers that fight or go after the enemy, and so take free members.
static bool TakesFreeMembers(int32_t controllerKind)
{
    switch (controllerKind) {
    case CONTROLLER_MELEE:
    case CONTROLLER_COMBAT_BLIND:
    case CONTROLLER_COVER_FIRST:
    case CONTROLLER_COVER:
    case CONTROLLER_COVER_LAST:
    case CONTROLLER_ORBIT:
    case CONTROLLER_GOTO:
    case CONTROLLER_FOLLOW_THROUGH:
    case CONTROLLER_GOTO_GUNFIRE:
        return true;
    default:
        return false;
    }
}

// Gives a free member to the first running controller that takes one.
static void AssignMember(cAI_CoordinateKillEnemy* self, uint8_t slot, int32_t entityId)
{
    for (uint8_t i = 0; i < MAX_CONTROLLERS; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (controller == nullptr) {
            continue;
        }
        int32_t kind = self->controllers[i].type;
        if (!TakesFreeMembers(kind)) {
            continue;
        }
        aAI_Controller_AddEntity_0043C690(controller, entityId, 1);
        if (kind == CONTROLLER_GOTO || kind == CONTROLLER_GOTO_GUNFIRE) {
            cAI_CoordinateKillEnemy_RequestCombatIfEnemyNear_0045D3E0(self, entityId);
        }
        if (self->hasLeadEntity != 0 && self->requestComms == 0 && self->leadEntityId == entityId) {
            aAI_Controller_SetSignalFlag_0043B4E0(controller, 1);
        }
        aAI_Coordinator_SetSlotState_0043FE10(self, slot, SLOT_ASSIGNED);
        aAI_Coordinator_SetSlotController_0043FE70(self, slot, (word_t)controller);
        aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kind);
        return;
    }
}

// Goes over the members: takes those that signalled off their controller, gives free ones a
// controller, and lets those on the move check whether the enemy is near.
// @fn 0x0045D5C0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_AssignMembers_0045D5C0(cAI_CoordinateKillEnemy* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t membersDone = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot) != 0) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == SLOT_FREE) {
            AssignMember(self, slot, entityId);
        }

        if (self->enemyHadGunCopy != 0 && aAI_Coordinator_GetSlotState_0043FE30(self, slot) == SLOT_ASSIGNED) {
            int32_t kind = (int32_t)aAI_Coordinator_GetSlotValue04_0043FE60(self, slot);
            CAutoPed* ped = g_AiPeds_006E5A70[entityId];
            if (ped == nullptr) {
                continue;  // such a member is not counted, as in the original
            }
            if (kind >= CONTROLLER_MELEE && kind <= CONTROLLER_COVER_LAST) {
                TriggerEntityEvent_005DFCC0(ped, EVENT_MEMBER_IN_COMBAT);
                self->enemyHadGunCopy = 0;
            }
        }

        int32_t kind = (int32_t)aAI_Coordinator_GetSlotValue04_0043FE60(self, slot);
        if (kind == CONTROLLER_GOTO || kind == CONTROLLER_GOTO_GUNFIRE || kind == CONTROLLER_FOLLOW_THROUGH) {
            AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
            if (entity != nullptr) {
                int32_t hearingLevel = AIEntity_t_GetHearingLevel_00420CF0(entity);
                if (hearingLevel != AWARENESS_LEVEL_NONE && hearingLevel >= 2) {
                    self->value3A8 = 1;
                    cAI_CoordinateKillEnemy_RequestCombatIfEnemyNear_0045D3E0(self, entityId);
                }
            }
        }

        membersDone++;
        if (membersDone == self->count) {
            return;
        }
    }
}
