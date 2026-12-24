// The state machines of two AI controllers, run for one member at a time (boundary: guards an area
// against a target; idle: stands, patrols, plays idle animations and looks into events), and the
// factory that turns a generic action into its controller.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/cAI_ControllerBoundary.h"
#include "mh2/classes/cAI_ControllerCamp.h"
#include "mh2/classes/cAI_ControllerCoverSeek.h"
#include "mh2/classes/cAI_ControllerFollow.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerHide.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerOrbit.h"
#include "mh2/classes/cAI_ControllerStop.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_IdleDefinition_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"

enum {
    // AIControllerSlot_t::status
    SLOT_PENDING = 1,
    SLOT_RUNNING = 2,
    SLOT_FAILED = 3,
    SLOT_SUCCEEDED = 4,

    // AIBoundarySlot_t::state
    BOUNDARY_STAND = 0,
    BOUNDARY_GOTO_CENTRE = 1,
    BOUNDARY_ATTACK_NEAR_CENTRE = 2,
    BOUNDARY_ATTACK = 3,
    BOUNDARY_ATTACK_EVADING = 4,  // attacking, but the ped is in its evade act

    // cAI_IdleSlot_t::subState
    IDLE_FOLLOW_NODE = 0,
    IDLE_FOLLOW_PATH = 1,
    IDLE_STAND = 2,
    IDLE_PATROL_TO_NODE = 4,
    IDLE_PATROL_TO_ENTITY = 5,
    IDLE_NODE_LOOK = 6,
    IDLE_ANIM_WAIT = 7,
    IDLE_NOTICED_ENTITY = 9,
    IDLE_GOTO_IDLE_NODE = 0x0A,
    IDLE_GOTO_NODE = 0x0B,
    IDLE_TURN_AROUND = 0x0C,
    IDLE_RETURN_TO_NODE = 0x0D,
    IDLE_GOTO_EVENT = 0x0E,
    IDLE_LOOK_AT_EVENT = 0x0F,
    IDLE_PICKED_ANIM = 0x10,
    IDLE_STAND_BLOCKED = 0x11,
    IDLE_NONE = 0x12,

    // Types of the commands that go to the entities
    COMMAND_STAND = 0,
    COMMAND_GOTO = 5,
    COMMAND_GOTO_COMBAT = 0x0D,
    COMMAND_COORDINATOR = 0x15,  // only carries the instructions from a coordinator to a controller

    SIGHT_NONE = 9,  // the target is not seen

    ACT_EVADE = 7,

    SOUND_ENEMY_NEAR = 0x0C,

    REACTION_5 = 5,
    REACTION_6 = 6,

    // cAI_CoordinateGenericAction::controllerType
    ACTION_GOTO = 9,
    ACTION_GOTO_RUN = 0x0A,
    ACTION_STOP = 0x0B,
    ACTION_FOLLOW = 0x0E,
    ACTION_STAND_AT_NODE = 0x10,
    ACTION_FOLLOW_PATH = 0x11,
    ACTION_CAMP = 0x12,
    ACTION_ORBIT = 0x14,
    ACTION_HIDE = 0x15,
    ACTION_COVER_SEEK = 0x16,
    ACTION_STOP_MODE_5 = 0x17,
    ACTION_STOP_MODE_6 = 0x18,
};

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern cAI_SoundManager_t g_AiSoundManager_006E4B28;

void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command,
                                          word_t commandId);
int32_t aAI_Controller_IsTargetDead_0043BA90(aAI_Controller* self);
int32_t aAI_Controller_CallEntityQuery3C_007B9720(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_SpeakGetTaskId_004C21A0(aAI_Controller* self, int32_t entityId, int32_t animPurpose,
                                               int32_t phrase);
int32_t aAI_Controller_HandleTaskSucceeded_007C1580(aAI_Controller* self);
int32_t aAI_Controller_HandleTaskFailed_007BEF60(aAI_Controller* self);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
word_t aAI_Controller_GetNoticedEntityId_0043B9D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumeNoticeTimer_0043B950(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_UpdateNoticeOthers_007B9DB2(aAI_Controller* self, uint8_t slot);
void aAI_Controller_StartNoticeTimer_007B9AD0(aAI_Controller* self, uint8_t slot, word_t unused);
int32_t aAI_Controller_GetSlotValue20_004101AE(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotValue20_0043B920(aAI_Controller* self, uint8_t slot, word_t value);
void aAI_Controller_ClearSlotTimer1C_0043B890(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumeSlotTimer1C_004133C0(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_HasReactionTask_0043B7E0(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumeReactionDone_00451540(aAI_Controller* self, uint8_t slot);
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearReactionTaskId_0043B7C0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ReportNoticedEntity_007B9590(aAI_Controller* self, uint8_t slot, int32_t contactLevel);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
void aAI_Controller_SetAlertOnAdd_0043B510(aAI_Controller* self, word_t alert);
bool Sub_0041953C(aAI_Controller* self);
void FaceEntity_0043CA80(int32_t entityId, int32_t otherId, bool faceAway);

void cAI_ControllerBoundary_SetState_00441920(cAI_ControllerBoundary* self, uint8_t slot, word_t state);
word_t cAI_ControllerBoundary_GetState_00441940(cAI_ControllerBoundary* self, uint8_t slot);
word_t cAI_ControllerBoundary_ClearWaitTimer_00441A50(cAI_ControllerBoundary* self, uint8_t slot);
word_t cAI_ControllerBoundary_HasWaitTimer_00441A70(cAI_ControllerBoundary* self, uint8_t slot);
void cAI_ControllerBoundary_StartWaitTimer_004419E0(cAI_ControllerBoundary* self, uint8_t slot);
int32_t cAI_ControllerBoundary_ConsumeWaitTimer_007BC410(cAI_ControllerBoundary* self, uint8_t slot);
void cAI_ControllerBoundary_SetSlotValue10_004419A0(cAI_ControllerBoundary* self, uint8_t slot, word_t value);
word_t cAI_ControllerBoundary_GetSlotValue10_004419C0(cAI_ControllerBoundary* self, uint8_t slot);
void cAI_ControllerBoundary_SetSlotFlag0C_00402440(cAI_ControllerBoundary* self, uint8_t slot, uint32_t targetVisible);
CAutoPed* cAI_ControllerBoundary_GetTargetIfInRange_00442070(cAI_ControllerBoundary* self, uint8_t slot);
void cAI_ControllerBoundary_CommandAttackTarget_00441D00(cAI_ControllerBoundary* self, CAutoPed* target);
void cAI_ControllerBoundary_CommandStand_00441DD0(cAI_ControllerBoundary* self);
void cAI_ControllerBoundary_SpeakOnBoundary_007BC500(cAI_ControllerBoundary* self, uint8_t slot);
int32_t cAI_ControllerBoundary_IsTargetOutsideBoundary_00442210(cAI_ControllerBoundary* self);
int32_t cAI_ControllerBoundary_IsTargetInsideBoundary_004422A0(cAI_ControllerBoundary* self);
int32_t cAI_ControllerBoundary_IsSelfFarFromCentre_00442330(cAI_ControllerBoundary* self);
int32_t cAI_ControllerBoundary_IsSelfNearCentre_004423C0(cAI_ControllerBoundary* self, uint8_t slot);
int32_t cAI_ControllerBoundary_UpdateTargetVisible_00442100(cAI_ControllerBoundary* self);
int32_t cAI_ControllerBoundary_StartIfPending_0044B700(cAI_ControllerBoundary* self);

void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t slot, word_t subState);
word_t cAI_ControllerIdle_GetSubState_0044B420(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_StartTimer10_007C00D0(cAI_ControllerIdle* self, uint8_t slot);
int32_t cAI_ControllerIdle_CheckTimer10_00426A00(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_SayIdleSpeech_007C09E0(cAI_ControllerIdle* self);
void cAI_ControllerIdle_ClearSpeechDef_004228BD(cAI_ControllerIdle* self);
void cAI_ControllerIdle_ClearTaskSpeech_0044C740(cAI_ControllerIdle* self);
void cAI_ControllerIdle_UpdateSpeechFinished_0044C710(cAI_ControllerIdle* self);
int32_t cAI_ControllerIdle_IsSpeechDelayExpired_007BFF20(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_ClearSpeechDelay_0044B5B0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_StartLookAtEvent_007C1070(cAI_ControllerIdle* self);
void cAI_ControllerIdle_MarkEventInvestigated_0044C480(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_FaceEvent_0044D210(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_UpdateEventLook_007C0930(cAI_ControllerIdle* self);
word_t cAI_ControllerIdle_IsPhase3_0044BBC0(cAI_ControllerIdle* self, uint8_t slot);
int32_t cAI_ControllerIdle_IsDurationExpired_007BFE00(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_ClearDurationTimer_0044B4E0(cAI_ControllerIdle* self, uint8_t slot);
int32_t cAI_ControllerIdle_CheckAnimTimer_007C0370(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_StartTimer38_007C0420(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_UpdateStand_0044C540(cAI_ControllerIdle* self);
void cAI_ControllerIdle_StartIdleAnimWait_0044C220(cAI_ControllerIdle* self, int32_t slot, bool animPicked);
int32_t cAI_ControllerIdle_IsNearSlotNode_0044D290(cAI_ControllerIdle* self, uint8_t slot);
int32_t cAI_ControllerIdle_CheckWaitTimer_007C01C0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_StartWaitTimer_007C0140(cAI_ControllerIdle* self, uint8_t slot);
int32_t cAI_ControllerIdle_FindNewNodeNearMember_0044D0F0(cAI_ControllerIdle* self, uint8_t slot,
                                                          GraphNode_t** outNode);
void cAI_ControllerIdle_StartGotoNode_0044BE70(cAI_ControllerIdle* self, void* node);
void cAI_ControllerIdle_StartNodeLook_0044C870(cAI_ControllerIdle* self);
void cAI_ControllerIdle_FaceAwayFromEntity_0044D360(cAI_ControllerIdle* self);
void cAI_ControllerIdle_PickNextPatrolTarget_0044E310(cAI_ControllerIdle* self, uint8_t numTries);
void cAI_ControllerIdle_StartTurnAround_0044BF30(cAI_ControllerIdle* self);
void cAI_ControllerIdle_SetEntityIdleNode_007C08F0(cAI_ControllerIdle* self, uint8_t slot, void* node);
void cAI_ControllerIdle_StartReturnToNode_0044E4D0(cAI_ControllerIdle* self);
void cAI_ControllerIdle_SetReturnFlag_0044B890(cAI_ControllerIdle* self, uint8_t slot, word_t flag);
word_t cAI_ControllerIdle_GetReturnFlag_0044B8B0(cAI_ControllerIdle* self, uint8_t slot);
void* cAI_ControllerIdle_GetNode_0044B870(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_StartGotoIdleNode_0044BDC0(cAI_ControllerIdle* self);
void cAI_ControllerIdle_FaceIdleDirection_0044C020(cAI_ControllerIdle* self);
void cAI_ControllerIdle_FireHunterReachedHomeNode_0044C3A0(cAI_ControllerIdle* self);
int32_t cAI_ControllerIdle_IsIdleStillValid_007BFD20(cAI_ControllerIdle* self);
void cAI_ControllerIdle_StartIdle_0044E7A0(cAI_ControllerIdle* self);

void cAI_ControllerGoto_SetAvoidEnemies_00446E60(cAI_ControllerGoto* self, uint32_t avoid);

AITaskParams_t* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(AITaskParams_t* command, word_t kind, word_t a3, word_t a4, word_t target, word_t a6);
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);
void* AITaskParams_t_PopAction_0043765C(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

int32_t AIEntity_t_IsHoldingMeleeWeapon_00420490(AIEntity_t* self);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
void AIEntity_t_RequestReaction_007ADF50(AIEntity_t* self, int32_t targetId);
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);
int32_t AIEntity_t_IsPatrolActState1_00420EE0(AIEntity_t* self);
AITaskParams_t* AIEntity_t_PickRandomIdleAction_00420F60(AIEntity_t* self, int32_t wantFlag10);

word_t Sub_0051D280(CAutoPed* self);  // the ped's hit result, 0 none
int32_t CAutoPed_IsHitResult1_0051D290(CAutoPed* self);
int32_t CAutoPed_IsHitResult2_0051D2B0(CAutoPed* self);
int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);

void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(cAI_SoundManager_t* self, int32_t sound, CAutoPed* ped,
                                                    int32_t targetId);

cAI_ControllerGoto* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self);
cAI_ControllerStop* aAI_Coordinator_CreateControllerStop_00440220(aAI_Coordinator* self);
cAI_ControllerFollow* aAI_Coordinator_CreateControllerFollow_00440250(aAI_Coordinator* self);
cAI_ControllerCamp* aAI_Coordinator_CreateControllerCamp_004402B0(aAI_Coordinator* self);
cAI_ControllerOrbit* aAI_Coordinator_CreateControllerOrbit_00440340(aAI_Coordinator* self);
cAI_ControllerHide* aAI_Coordinator_CreateControllerHide_00440370(aAI_Coordinator* self);
cAI_ControllerCoverSeek* aAI_Coordinator_CreateControllerCoverSeek_004403A0(aAI_Coordinator* self);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type);
}

static int32_t CurrentEntityId(const aAI_Controller* self)
{
    return self->ids[self->currentSlot];
}

// Marks the current member as busy with a new command.
static void BeginCommand(aAI_Controller* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
}

// Sends the command to the current member; returns the member's entity id.
static int32_t QueueForCurrentMember(aAI_Controller* self, AITaskParams_t* command)
{
    uint8_t slot = self->currentSlot;
    int32_t entityId = self->ids[slot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, slot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    return entityId;
}

// ---------------------------------------------------------------- cAI_ControllerBoundary

// Sends the current member at the target. Returns the member's entity.
static AIEntity_t* SendToAttack(cAI_ControllerBoundary* self, word_t state, word_t slotValue10)
{
    BeginCommand(self);
    cAI_ControllerBoundary_SetState_00441920(self, self->currentSlot, state);
    cAI_ControllerBoundary_ClearWaitTimer_00441A50(self, self->currentSlot);
    cAI_ControllerBoundary_SetSlotValue10_004419A0(self, self->currentSlot, slotValue10);

    CAutoPed* target = g_AiPeds_006E5A70[self->targetId];
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_GOTO_COMBAT);
    SetupCommand_0043BB20(command, 0x0A, 2, 2, (word_t)target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    AITaskParams_t_SetReversePath_004275E0(command, 0);
    return g_AiEntities_006E5B74[QueueForCurrentMember(self, command)];
}

// The target came into the area: attack it, if the member holds a melee weapon. (00441B10)
static void StartAttack(cAI_ControllerBoundary* self)
{
    AIEntity_t* member = g_AiEntities_006E5B74[CurrentEntityId(self)];
    if (!AIEntity_t_IsHoldingMeleeWeapon_00420490(member)) {
        return;
    }
    AIEntity_t* entity = SendToAttack(self, BOUNDARY_ATTACK, 1);
    AIEntity_t_SetDebugState_004207B0(entity, 0x1A);
    AIEntity_t_SetAlertState_00421130(entity, 3);
    AIEntity_t_RequestReaction_007ADF50(member, self->targetId);
}

// The same for a member whose ped has begun to evade; it attacks again after that. (00441C10)
static void StartAttackEvading(cAI_ControllerBoundary* self)
{
    if (!AIEntity_t_IsHoldingMeleeWeapon_00420490(g_AiEntities_006E5B74[CurrentEntityId(self)])) {
        return;
    }
    AIEntity_t* entity = SendToAttack(self, BOUNDARY_ATTACK_EVADING, 0);
    AIEntity_t_SetDebugState_004207B0(entity, 0x1B);
    AIEntity_t_SetAlertState_00421130(entity, 1);
}

// Sends the current member back to the centre, or at the target when that is close enough and the
// member holds a gun. (00442470)
static void ReturnToCentre(cAI_ControllerBoundary* self)
{
    cAI_ControllerBoundary_SetSlotValue10_004419A0(self, self->currentSlot, 0);
    CAutoPed* target = cAI_ControllerBoundary_GetTargetIfInRange_00442070(self, self->currentSlot);
    if (target && aAI_Controller_CallEntityQuery3C_007B9720(self, self->currentSlot)) {
        cAI_ControllerBoundary_CommandAttackTarget_00441D00(self, target);
        return;
    }

    BeginCommand(self);
    cAI_ControllerBoundary_SetState_00441920(self, self->currentSlot, BOUNDARY_GOTO_CENTRE);
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_GOTO);
    SetupCommand_0043BB20(command, 0x10, 2, 2, (word_t)target, 0);
    AITaskParams_t_SetNode_004272B0(command, self->centre);
    int32_t targetVisible = target != nullptr;
    AITaskParams_t_SetMoveSpeedKind_00427720(command, targetVisible);
    cAI_ControllerBoundary_SetSlotFlag0C_00402440(self, self->currentSlot, targetVisible);
    AIEntity_t* entity = g_AiEntities_006E5B74[QueueForCurrentMember(self, command)];
    AIEntity_t_SetDebugState_004207B0(entity, 0x1C);
    AIEntity_t_SetAlertState_00421130(entity, 1);
}

// Slot value 10 is set for "report the attack": the member comments on the ped's hit result, if there is
// one, the attack is heard, and the value is cleared until the ped has no hit result again.
static void UpdateHitResult(cAI_ControllerBoundary* self, int32_t entityId, CAutoPed* ped)
{
    word_t reportAttack = cAI_ControllerBoundary_GetSlotValue10_004419C0(self, self->currentSlot);
    word_t hitResult = Sub_0051D280(ped);
    if (!reportAttack) {
        if (!hitResult) {
            cAI_ControllerBoundary_SetSlotValue10_004419A0(self, self->currentSlot, 1);
        }
        return;
    }
    if (hitResult) {
        int32_t targetDead = aAI_Controller_IsTargetDead_0043BA90(self);
        if (CAutoPed_IsHitResult1_0051D290(ped)) {
            if (!targetDead) {
                aAI_Controller_SpeakGetTaskId_004C21A0(self, entityId, 0x14, 0x12);
            }
        } else if (CAutoPed_IsHitResult2_0051D2B0(ped)) {
            if (!targetDead) {
                aAI_Controller_SpeakGetTaskId_004C21A0(self, entityId, 0x15, 0x13);
            }
        }
    }
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, SOUND_ENEMY_NEAR, ped, self->targetId);
    cAI_ControllerBoundary_SetSlotValue10_004419A0(self, self->currentSlot, 0);
}

// Moves the current member between standing, returning to the centre and attacking, by where the
// target and the member are and whether the member sees the target. (00442580)
static void UpdateRunning(cAI_ControllerBoundary* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_RUNNING) {
        return;
    }
    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    int32_t sightLevel = SIGHT_NONE;
    bool seesTarget = false;
    if (entity) {
        sightLevel = AIEntity_t_GetSightLevel_00420CD0(entity, self->targetId);
        seesTarget = sightLevel != SIGHT_NONE;
        AT(int32_t, entity, 0x21C) = !seesTarget;
    }

    uint8_t slot = self->currentSlot;
    word_t state = cAI_ControllerBoundary_GetState_00441940(self, slot);
    if (state == BOUNDARY_STAND || state == BOUNDARY_GOTO_CENTRE || state == BOUNDARY_ATTACK_NEAR_CENTRE) {
        if (!cAI_ControllerBoundary_HasWaitTimer_00441A70(self, slot)) {
            cAI_ControllerBoundary_StartWaitTimer_004419E0(self, slot);
        } else if (cAI_ControllerBoundary_ConsumeWaitTimer_007BC410(self, slot)) {
            int32_t targetDead = aAI_Controller_IsTargetDead_0043BA90(self);
            if (seesTarget && !targetDead) {
                cAI_ControllerBoundary_SpeakOnBoundary_007BC500(self, self->currentSlot);
            }
        }
    }

    if (state == BOUNDARY_ATTACK) {
        if (g_AiPeds_006E5A70[entityId]) {
            UpdateHitResult(self, entityId, g_AiPeds_006E5A70[entityId]);
        }
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (ped && CAutoPed_HasActiveAct_0051E770(ped, ACT_EVADE)) {
            StartAttackEvading(self);
        } else if (sightLevel == SIGHT_NONE || cAI_ControllerBoundary_IsTargetOutsideBoundary_00442210(self)) {
            cAI_ControllerBoundary_CommandStand_00441DD0(self);
        }
        return;
    }
    if (state == BOUNDARY_ATTACK_EVADING) {
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (ped && !CAutoPed_HasActiveAct_0051E770(ped, ACT_EVADE)) {
            StartAttack(self);
        }
        return;
    }
    if (state != BOUNDARY_STAND && state != BOUNDARY_GOTO_CENTRE && state != BOUNDARY_ATTACK_NEAR_CENTRE) {
        return;
    }

    if (state == BOUNDARY_ATTACK_NEAR_CENTRE
        && cAI_ControllerBoundary_IsSelfNearCentre_004423C0(self, self->currentSlot)) {
        cAI_ControllerBoundary_CommandStand_00441DD0(self);
        return;
    }
    if (cAI_ControllerBoundary_IsTargetInsideBoundary_004422A0(self) && sightLevel != SIGHT_NONE) {
        StartAttack(self);
        return;
    }
    if (!cAI_ControllerBoundary_IsSelfFarFromCentre_00442330(self)) {
        return;
    }
    // A member that is already on its way only gets a new command when its view of the target changed.
    if (state == BOUNDARY_STAND || cAI_ControllerBoundary_UpdateTargetVisible_00442100(self)) {
        ReturnToCentre(self);
    }
}

// Updates the current member: a new, finished or failed command first, else the state machine.
// @fn 0x00442820 void(ecx)
extern "C" void cAI_ControllerBoundary_UpdateEntity_00442820(cAI_ControllerBoundary* self)
{
    if (!aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot)) {
        return;
    }
    if (cAI_ControllerBoundary_StartIfPending_0044B700(self)) {
        return;
    }
    if (aAI_Controller_HandleTaskSucceeded_007C1580(self)) {
        return;
    }
    if (aAI_Controller_HandleTaskFailed_007BEF60(self)) {
        return;
    }
    UpdateRunning(self);
}

// ---------------------------------------------------------------- cAI_ControllerIdle

static cAI_IdleDefinition_t* Definition(cAI_ControllerIdle* self)
{
    return (cAI_IdleDefinition_t*)self->definition;
}

// The current member noticed another entity: it stops and speaks, and the noise is heard. (0044C060)
static void StartNoticedEntity(cAI_ControllerIdle* self)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_NOTICED_ENTITY);
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_STAND);
    SetupCommand_0043BB20(command, 0, 1, 0, 0, 0);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x24);

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, 2);
        aAI_Controller_Speak_007B91B0(self, entityId, 4, 0x35);
    }
    cAI_ControllerIdle_StartTimer10_007C00D0(self, self->currentSlot);
    uint8_t slot = self->currentSlot;
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    int32_t noticedId = (int32_t)aAI_Controller_GetNoticedEntityId_0043B9D0(self, slot);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, SOUND_ENEMY_NEAR, ped, noticedId);
    AIEntity_t_SetEnemyVisible_0043E000(entity, noticedId, 1);
}

// Now and then looks whether the current member notices another entity.
static void UpdateNotice(cAI_ControllerIdle* self)
{
    if (!aAI_Controller_ConsumeNoticeTimer_0043B950(self, self->currentSlot)) {
        return;
    }
    if (!aAI_Controller_UpdateNoticeOthers_007B9DB2(self, self->currentSlot)) {
        aAI_Controller_StartNoticeTimer_007B9AD0(self, self->currentSlot, 1);
        return;
    }
    CallThis<void>(VFUNC(self, 0x1C), self, (int32_t)self->currentSlot);  // the command was aborted
    StartNoticedEntity(self);
}

// Lets the current member say something, or play an idle animation, unless it is busy with
// something that this would disturb. (0044D8D0)
static void StartIdleSpeech(cAI_ControllerIdle* self)
{
    uint8_t slot = self->currentSlot;
    int32_t entityId = self->ids[slot];
    word_t subState = cAI_ControllerIdle_GetSubState_0044B420(self, slot);
    if (subState == IDLE_NODE_LOOK || subState == IDLE_ANIM_WAIT || subState == IDLE_PICKED_ANIM) {
        cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
        return;
    }

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity->gestureActive || entity->idleScriptedWeapon) {
        cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
        return;
    }
    if (entity->lookAtActive) {
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (ped && ped->targetingState) {
            cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
            return;
        }
    }

    int32_t standing = cAI_ControllerIdle_GetSubState_0044B420(self, slot) == IDLE_STAND;
    if (!standing && cAI_ControllerIdle_GetSubState_0044B420(self, slot) == IDLE_FOLLOW_PATH) {
        standing = AIEntity_t_IsPatrolActState1_00420EE0(entity);
    }
    if (standing) {
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (ped && !(AT(uint8_t, ped->perception, 0x0) & 0x40)) {
            cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
            return;
        }
    }

    AITaskParams_t* params = AIEntity_t_PickRandomIdleAction_00420F60(entity, standing);
    if (!params) {
        cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
        return;
    }
    const void* action = AITaskParams_t_PopAction_0043765C(params);
    memcpy(&AT(uint8_t, self, 0x8DC), action, 0x38);  // the speech definition, with speechType
    self->hasSpeech = 1;
    cAI_ControllerIdle_SayIdleSpeech_007C09E0(self);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// Looking to a node: handles the reaction the member may be busy with. A gesture, or a timer that
// runs out, sets slot value 20; from then on the end of the gesture ends the reaction. Returns
// whether the reaction is over, and with it the command.
static bool UpdateReaction(cAI_ControllerIdle* self)
{
    bool timerRanOut = false;
    if (!aAI_Controller_GetSlotValue20_004101AE(self, self->currentSlot)) {
        const AIEntity_t* entity = g_AiEntities_006E5B74[CurrentEntityId(self)];
        if (entity) {
            bool gestureActive = entity->gestureActive != 0;
            if (!gestureActive) {
                timerRanOut = aAI_Controller_ConsumeSlotTimer1C_004133C0(self, self->currentSlot) != 0;
            }
            if (gestureActive || timerRanOut) {
                aAI_Controller_SetSlotValue20_0043B920(self, self->currentSlot, 1);
                aAI_Controller_ClearSlotTimer1C_0043B890(self, self->currentSlot);
            }
        }
    }
    if (!timerRanOut && !aAI_Controller_HasReactionTask_0043B7E0(self, self->currentSlot)) {
        return false;
    }
    if (aAI_Controller_ConsumeReactionDone_00451540(self, self->currentSlot)) {
        return true;
    }
    if (!aAI_Controller_GetSlotValue20_004101AE(self, self->currentSlot)) {
        return false;
    }
    const AIEntity_t* entity = g_AiEntities_006E5B74[CurrentEntityId(self)];
    if (!entity || entity->gestureActive) {
        return false;
    }
    aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
    aAI_Controller_ClearReactionTaskId_0043B7C0(self, self->currentSlot);
    return true;
}

// Follows up what the current member is doing, until its idle time is over. (0044DC90)
static void UpdateRunning(cAI_ControllerIdle* self)
{
    if (cAI_ControllerIdle_IsDurationExpired_007BFE00(self, self->currentSlot)) {
        cAI_ControllerIdle_ClearDurationTimer_0044B4E0(self, self->currentSlot);
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_SUCCEEDED);
        return;
    }
    cAI_ControllerIdle_UpdateSpeechFinished_0044C710(self);

    uint8_t slot = self->currentSlot;
    GraphNode_t* node = nullptr;
    switch (cAI_ControllerIdle_GetSubState_0044B420(self, slot)) {
    case IDLE_FOLLOW_PATH:
        cAI_ControllerIdle_UpdateStand_0044C540(self);
        break;
    case IDLE_PATROL_TO_NODE:
        if (cAI_ControllerIdle_IsNearSlotNode_0044D290(self, slot)) {
            int32_t entityId = CurrentEntityId(self);
            if (entityId && g_AiPeds_006E5A70[entityId]) {
                CAutoPed_StopAct_0051CD20(g_AiPeds_006E5A70[entityId]);
            }
        }
        break;
    case IDLE_NODE_LOOK:
        if (UpdateReaction(self)) {
            CallThis<void>(VFUNC(self, 0x18), self, (int32_t)self->currentSlot);  // the command succeeded
        } else {
            UpdateNotice(self);
        }
        return;
    case IDLE_ANIM_WAIT:
        cAI_ControllerIdle_StartIdleAnimWait_0044C220(self, slot, false);
        break;
    case IDLE_NOTICED_ENTITY:
        if (cAI_ControllerIdle_CheckTimer10_00426A00(self, slot)) {
            aAI_Controller_ReportNoticedEntity_007B9590(self, self->currentSlot, 3);
        }
        return;
    case IDLE_GOTO_IDLE_NODE:
        if (cAI_ControllerIdle_FindNewNodeNearMember_0044D0F0(self, slot, &node)) {
            cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_NONE);
            cAI_ControllerIdle_StartGotoNode_0044BE70(self, node);
        }
        break;
    case IDLE_TURN_AROUND:
        if (cAI_ControllerIdle_CheckWaitTimer_007C01C0(self, slot)) {
            CallThis<void>(VFUNC(self, 0x18), self, (int32_t)self->currentSlot);
        }
        return;
    case IDLE_LOOK_AT_EVENT:
        cAI_ControllerIdle_FaceEvent_0044D210(self, slot);
        cAI_ControllerIdle_UpdateEventLook_007C0930(self);
        break;
    case IDLE_PICKED_ANIM:
        cAI_ControllerIdle_StartIdleAnimWait_0044C220(self, slot, true);
        UpdateNotice(self);
        return;
    case IDLE_STAND_BLOCKED:
        if (cAI_ControllerIdle_CheckAnimTimer_007C0370(self, slot)) {
            CallThis<void>(VFUNC(self, 0x1C), self, (int32_t)self->currentSlot);
            cAI_ControllerIdle_StartTimer38_007C0420(self, self->currentSlot);
        } else {
            FaceEntity_0043CA80(CurrentEntityId(self), 2, true);  // away from the player
        }
        break;
    default:
        break;
    }

    if (cAI_ControllerIdle_IsSpeechDelayExpired_007BFF20(self, self->currentSlot)) {
        cAI_ControllerIdle_ClearSpeechDelay_0044B5B0(self, self->currentSlot);
        StartIdleSpeech(self);
    }
}

// The current member's command failed: an event is looked at from where the member is, a path gets
// another try, and everything else ends the idle. (0044DC00)
static void HandleFailed(cAI_ControllerIdle* self)
{
    cAI_ControllerIdle_ClearTaskSpeech_0044C740(self);
    uint8_t slot = self->currentSlot;
    word_t subState = cAI_ControllerIdle_GetSubState_0044B420(self, slot);
    cAI_ControllerIdle_SetSubState_0044B400(self, slot, IDLE_NONE);
    if (subState == IDLE_GOTO_EVENT) {
        cAI_ControllerIdle_StartLookAtEvent_007C1070(self);
        cAI_ControllerIdle_MarkEventInvestigated_0044C480(self, self->currentSlot);
        return;
    }
    if (subState == IDLE_FOLLOW_PATH) {
        slot = self->currentSlot;
        if (!cAI_ControllerIdle_IsPhase3_0044BBC0(self, slot)) {
            aAI_Controller_SetSlotStatus_0043B5D0(self, slot, SLOT_PENDING);
            return;
        }
    }
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
}

// The current member's command is done: starts the step that follows it, or ends the idle and
// tells the coordinator. (0044E5B0)
static void HandleSucceeded(cAI_ControllerIdle* self)
{
    cAI_ControllerIdle_ClearTaskSpeech_0044C740(self);
    uint8_t slot = self->currentSlot;
    word_t subState = cAI_ControllerIdle_GetSubState_0044B420(self, slot);
    cAI_ControllerIdle_SetSubState_0044B400(self, slot, IDLE_NONE);
    switch (subState) {
    case IDLE_FOLLOW_NODE:
        cAI_ControllerIdle_FaceIdleDirection_0044C020(self);
        cAI_ControllerIdle_FireHunterReachedHomeNode_0044C3A0(self);
        break;
    case IDLE_PATROL_TO_NODE:
        cAI_ControllerIdle_StartNodeLook_0044C870(self);
        return;
    case IDLE_PATROL_TO_ENTITY:
        if (Sub_0041953C(self)) {
            cAI_ControllerIdle_FaceAwayFromEntity_0044D360(self);
        }
        cAI_ControllerIdle_StartIdleAnimWait_0044C220(self, self->currentSlot, self->idleAnim != 0);
        return;
    case IDLE_NODE_LOOK:
    case IDLE_ANIM_WAIT:
    case IDLE_PICKED_ANIM:
        cAI_ControllerIdle_PickNextPatrolTarget_0044E310(self, 0);
        return;
    case IDLE_GOTO_IDLE_NODE:
        cAI_ControllerIdle_StartTurnAround_0044BF30(self);
        cAI_ControllerIdle_StartWaitTimer_007C0140(self, self->currentSlot);
        cAI_ControllerIdle_SetEntityIdleNode_007C08F0(self, self->currentSlot, Definition(self)->node);
        return;
    case IDLE_GOTO_NODE:
        cAI_ControllerIdle_StartReturnToNode_0044E4D0(self);
        cAI_ControllerIdle_StartWaitTimer_007C0140(self, self->currentSlot);
        cAI_ControllerIdle_SetReturnFlag_0044B890(self, self->currentSlot, 1);
        slot = self->currentSlot;
        cAI_ControllerIdle_SetEntityIdleNode_007C08F0(self, slot, cAI_ControllerIdle_GetNode_0044B870(self, slot));
        return;
    case IDLE_TURN_AROUND:
        // The member went to another node first: now on to the one of the idle definition.
        slot = self->currentSlot;
        if (cAI_ControllerIdle_GetReturnFlag_0044B8B0(self, slot)
            && cAI_ControllerIdle_GetNode_0044B870(self, slot) != Definition(self)->node) {
            cAI_ControllerIdle_SetReturnFlag_0044B890(self, slot, 0);
            cAI_ControllerIdle_StartGotoIdleNode_0044BDC0(self);
            return;
        }
        break;
    case IDLE_RETURN_TO_NODE:
        cAI_ControllerIdle_StartTurnAround_0044BF30(self);
        slot = self->currentSlot;
        cAI_ControllerIdle_SetEntityIdleNode_007C08F0(self, slot, cAI_ControllerIdle_GetNode_0044B870(self, slot));
        return;
    case IDLE_GOTO_EVENT:
        cAI_ControllerIdle_StartLookAtEvent_007C1070(self);
        cAI_ControllerIdle_MarkEventInvestigated_0044C480(self, self->currentSlot);
        return;
    default:
        break;
    }
    cAI_ControllerIdle_ClearDurationTimer_0044B4E0(self, self->currentSlot);
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
}

// Updates the current member by the status of its command. An idle that is no longer valid ends
// at once.
// @fn 0x0044E9A0 void(ecx)
extern "C" void cAI_ControllerIdle_UpdateSlot_0044E9A0(cAI_ControllerIdle* self)
{
    if (!cAI_ControllerIdle_IsIdleStillValid_007BFD20(self)) {
        cAI_ControllerIdle_ClearTaskSpeech_0044C740(self);
        cAI_ControllerIdle_ClearDurationTimer_0044B4E0(self, self->currentSlot);
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        return;
    }
    switch (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot)) {
    case SLOT_PENDING:
        cAI_ControllerIdle_StartIdle_0044E7A0(self);
        break;
    case SLOT_RUNNING:
        UpdateRunning(self);
        break;
    case SLOT_FAILED:
        HandleFailed(self);
        break;
    case SLOT_SUCCEEDED:
        HandleSucceeded(self);
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------- cAI_CoordinateGenericAction

// Registers the controller under the type and makes the command that will carry its instructions.
static AITaskParams_t* AddController(cAI_CoordinateGenericAction* self, aAI_Controller* controller, int32_t type)
{
    aAI_Coordinator_AddController_007BC040(self, controller, type);
    return CreateCommand_0046D670(COMMAND_COORDINATOR);
}

static void SetInstructions(cAI_CoordinateGenericAction* self, aAI_Controller* controller, AITaskParams_t* command)
{
    CallThis<void>(VFUNC(controller, 0x2C), controller, command, (aAI_Coordinator*)self);
}

// Walks or runs to the action's node, or to its exact position when it has one. (00452740)
static void CreateGoto(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerGoto* controller = aAI_Coordinator_CreateControllerGoto_00440100(self);
    AITaskParams_t* command = AddController(self, controller, self->controllerType);
    AITaskParams_t_SetNode_004272B0(command, self->node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveMode);
    AITaskParams_t_SetReversePath_004275E0(command, self->value308);
    AITaskParams_t_SetRadius_00427DB0(command, self->radius);
    if (self->hasPosition) {
        AITaskParams_t_SetPosition_00427460(command, (const Vec4*)self->position);
    }
    AT(int32_t, command, 0x60) = self->value220;
    SetInstructions(self, controller, command);
    if (self->value31C) {
        aAI_Controller_SetReactionType_0043B520(controller, REACTION_5);
    }
    if (self->value320) {
        aAI_Controller_SetReactionType_0043B520(controller, REACTION_6);
    }
    aAI_Controller_SetAlertOnAdd_0043B510(controller, self->value318 == 0);
    if (self->alertLevel == 3 || self->alertLevel == 4) {
        cAI_ControllerGoto_SetAvoidEnemies_00446E60(controller, 1);
    }
}

// Follows the action's entity. (00452820)
static void CreateFollow(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerFollow* controller = aAI_Coordinator_CreateControllerFollow_00440250(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_FOLLOW);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->entityId);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveMode);
    SetInstructions(self, controller, command);
}

// Walks to a node. (00452870 for the node to stand at, 00452E60 for the first node of the path)
static void CreateGotoNode(cAI_CoordinateGenericAction* self, bool firstNodeOfPath)
{
    cAI_ControllerGoto* controller = aAI_Coordinator_CreateControllerGoto_00440100(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_GOTO);
    void* node = self->node;
    if (firstNodeOfPath) {
        const LinkedList_t* pathNodes = (const LinkedList_t*)((CGraphPath*)self->path)->Nodes;
        const LinkedListNode_t* head = pathNodes->head;
        node = head ? head->data : nullptr;
    }
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    SetInstructions(self, controller, command);
}

// Camps around the action's node. (004529C0)
static void CreateCamp(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerCamp* controller = aAI_Coordinator_CreateControllerCamp_004402B0(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_CAMP);
    AITaskParams_t_SetNode_004272B0(command, self->node);
    AITaskParams_t_SetDuration_00427C80(command, self->value2F4);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    AITaskParams_t_SetRadius_00427DB0(command, self->radius);
    SetInstructions(self, controller, command);
}

// Circles the action's entity; the distance travels in the command's duration. (00452A30)
static void CreateOrbit(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerOrbit* controller = aAI_Coordinator_CreateControllerOrbit_00440340(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_ORBIT);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->entityId);
    AITaskParams_t_SetRadius_00427DB0(command, self->radius);
    AITaskParams_t_SetDuration_00427C80(command, (int32_t)self->distance);
    SetInstructions(self, controller, command);
}

// Hides from the action's entity. (00452AA0)
static void CreateHide(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerHide* controller = aAI_Coordinator_CreateControllerHide_00440370(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_HIDE);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->entityId);
    AITaskParams_t_SetRadius_00427DB0(command, self->radius);
    AITaskParams_t_SetDuration_00427C80(command, self->hideTime);
    SetInstructions(self, controller, command);
}

// Takes cover from the action's entity. (00452B00)
static void CreateCoverSeek(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerCoverSeek* controller = aAI_Coordinator_CreateControllerCoverSeek_004403A0(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_COVER_SEEK);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->entityId);
    AITaskParams_t_SetDuration_00427C80(command, self->value310);
    SetInstructions(self, controller, command);
}

// Stops, in the way the instructions say. (00452B50)
static void CreateStop(cAI_CoordinateGenericAction* self)
{
    cAI_ControllerStop* controller = aAI_Coordinator_CreateControllerStop_00440220(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_STOP);
    AITaskParams_t_SetStopMode_0045D8D2(command, self->value300);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->entityId);
    SetInstructions(self, controller, command);
}

// Stops in a mode that needs the action's node and position. (00452BA0 mode 5, 00452C00 mode 6)
static void CreateStopAtNode(cAI_CoordinateGenericAction* self, int32_t stopMode)
{
    cAI_ControllerStop* controller = aAI_Coordinator_CreateControllerStop_00440220(self);
    AITaskParams_t* command = AddController(self, controller, ACTION_STOP);
    AITaskParams_t_SetStopMode_0045D8D2(command, stopMode);
    AITaskParams_t_SetNode_004272B0(command, self->node);
    if (self->hasPosition) {
        AITaskParams_t_SetPosition_00427460(command, (const Vec4*)self->position);
    }
    SetInstructions(self, controller, command);
}

// Creates the controller that carries out the action, unless there is one already. Standing
// at a node and following a path start by walking there.
// @fn 0x00452EE0 void(ecx)
extern "C" void cAI_CoordinateGenericAction_CreateController_00452EE0(cAI_CoordinateGenericAction* self)
{
    if (self->numControllers > 0) {
        return;
    }
    switch (self->controllerType) {
    case ACTION_GOTO:
    case ACTION_GOTO_RUN:
        CreateGoto(self);
        break;
    case ACTION_STOP:
        CreateStop(self);
        break;
    case ACTION_FOLLOW:
        CreateFollow(self);
        break;
    case ACTION_STAND_AT_NODE:
        CreateGotoNode(self, false);
        break;
    case ACTION_FOLLOW_PATH:
        CreateGotoNode(self, true);
        break;
    case ACTION_CAMP:
        CreateCamp(self);
        break;
    case ACTION_ORBIT:
        CreateOrbit(self);
        break;
    case ACTION_HIDE:
        CreateHide(self);
        break;
    case ACTION_COVER_SEEK:
        CreateCoverSeek(self);
        break;
    case ACTION_STOP_MODE_5:
        CreateStopAtNode(self, 5);
        break;
    case ACTION_STOP_MODE_6:
        CreateStopAtNode(self, 6);
        break;
    default:
        break;
    }
}
