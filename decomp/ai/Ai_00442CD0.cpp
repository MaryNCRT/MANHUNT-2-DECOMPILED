// What the pack controllers order the member they are updating to do: watching for threats while
// camping, fighting while blinded, from cover and in melee, seeking cover and following.
// A controller keeps its members in 16 slots of AI ids; while it updates, currentSlot is the slot
// being worked on. An order is a command object, filled in and queued for the member's AI id.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerCamp.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_ControllerCombatCover.h"
#include "mh2/classes/cAI_ControllerCombatMelee.h"
#include "mh2/classes/cAI_ControllerCoverSeek.h"
#include "mh2/classes/cAI_ControllerFollow.h"
#include "mh2/classes/cAI_ControllerFollowThrough.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_SoundManager_t.h"
#include "mh2/classes/cAI_UniqueIdManager_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[65];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern cAI_SoundManager_t g_AiSoundManager_006E4B28;
extern cAI_Manager_t g_AiManager_006E5F78;
extern cAI_LeaderMemoryManager_t g_AiLeaderMemoryManager_006E6D80;
extern cAI_UniqueIdManager_t g_AiUniqueIdManager_006E7250;
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint32_t g_AiFrameCounter_0075F71C;
extern int32_t g_NumCoverHoldCommands_006E7AA8;
extern int32_t g_NumMeleeHoldCommands_006E7AAC;
extern float g_BlindRangeZonesSq_00687F64[5];  // squared outer distance of zones 0 to 4

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);

// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x00420490 eax(ecx)
int32_t AIEntity_t_IsHoldingMeleeWeapon_00420490(AIEntity_t* self);
// @abi 0x00420570 eax(ecx)
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x00420550 void(ecx,s0)
void AIEntity_t_SetDesiredWeaponKind_00420550(AIEntity_t* self, int32_t kind);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x004207B0 void(ecx,s0)
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
// @abi 0x00420900 void(ecx)
void Sub_00420900(AIEntity_t* self);
// @abi 0x007ADFA0 void(ecx,s0,s1)
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);

// Is the ped's melee blow landing (?): its hit result is ready.
// @abi 0x0051D280 eax(ecx)
word_t Sub_0051D280(CAutoPed* self);
// @abi 0x0051D290 eax(ecx)
int32_t CAutoPed_IsHitResult1_0051D290(CAutoPed* self);
// @abi 0x0051D2B0 eax(ecx)
int32_t CAutoPed_IsHitResult2_0051D2B0(CAutoPed* self);
// The same for hit result 0.
// @abi 0x0051D2D0 eax(ecx)
int32_t Sub_0051D2D0(CAutoPed* self);

// @abi 0x004902B0 eax()
AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x00425F20 void(ecx,s0,s1)
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId, int32_t priority);
// @abi 0x005DF380 eax(ecx,s0)
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(cAI_SoundManager_t* self, int32_t sound, CAutoPed* ped,
                                                    int32_t targetId);
// @abi 0x0042F7A0 eax(ecx,s0,s1,s2)
word_t cAI_Manager_t_IsAnyHunterWithinRadius_0042F7A0(cAI_Manager_t* self, int32_t targetId, const Vec3* position,
                                                      float radius);
// @abi 0x0043AF00 eax(ecx,s0)
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(cAI_UniqueIdManager_t* self, int32_t id);
// @abi 0x00435350 void(ecx,s0)
void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(cAI_UniqueIdManager_t* self, int32_t id);

// Fills in the leader's up to 32 known enemies and returns their number.
// @abi 0x007B5560 al(ecx,s0,s1)
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                       int32_t* enemyIds);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                 int32_t enemyId, AIContactInfo_t* info);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                          int32_t enemyId, AITaskParams_t* report);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);

// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(int32_t type);
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, void* target, word_t a6);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x004273A0 void(ecx,s0)
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x00427F10 void(ecx,s0)
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);

// @abi 0x0043B5D0 void(ecx,s0:b,s1)
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
// @abi 0x0043B5F0 eax(ecx,s0:b)
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B600 void(ecx,s0:b)
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B640 eax(ecx,s0:b)
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
// Slot flag 0C says that the member fights with a gun.
// @abi 0x0043B6E0 eax(ecx,s0:b)
word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043BA90 eax(ecx)
int32_t aAI_Controller_IsTargetDead_0043BA90(aAI_Controller* self);
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command,
                                          word_t commandId);
// @abi 0x004458C0 void(ecx,s0:b,s1)
void aAI_Controller_SetState_004458C0(aAI_Controller* self, uint8_t slot, word_t state);
// @abi 0x004346A0 eax(ecx)
int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
// @abi 0x007C1580 eax(ecx)
int32_t aAI_Controller_HandleTaskSucceeded_007C1580(aAI_Controller* self);
// @abi 0x007BEF60 eax(ecx)
int32_t aAI_Controller_HandleTaskFailed_007BEF60(aAI_Controller* self);
// Is the slot's entity holding a gun?
// @abi 0x007B9720 eax(ecx,s0:b)
int32_t aAI_Controller_CallEntityQuery3C_007B9720(aAI_Controller* self, uint8_t slot);
// @abi 0x004C21A0 eax(ecx,s0,s1,s2)
int32_t aAI_Controller_SpeakGetTaskId_004C21A0(aAI_Controller* self, int32_t entityId, int32_t animPurpose,
                                               int32_t phrase);
// @abi 0x0041BE56 eax(ecx)
word_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);

// @abi 0x00425D4C eax(ecx)
CAutoPed* aAI_ControllerCombat_GetTargetEntity_00425D4C(aAI_ControllerCombat* self);
// @abi 0x0043DDB0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetCombatState_0043DDB0(aAI_ControllerCombat* self, uint8_t slot, word_t state);
// @abi 0x0043DDD0 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DDF0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetRangeZone_0043DDF0(aAI_ControllerCombat* self, uint8_t slot, word_t zone);
// @abi 0x0043DE30 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetSpeechFrame_0043DE30(aAI_ControllerCombat* self, uint8_t slot, word_t frame);
// @abi 0x0043DE50 eax(ecx,s0:b)
int32_t aAI_ControllerCombat_IsSpeechFrameOld_0043DE50(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DE70 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetSpeechTaskId_0043DE70(aAI_ControllerCombat* self, uint8_t slot, word_t taskId);
// @abi 0x0043DE90 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetSpeechTaskId_0043DE90(aAI_ControllerCombat* self, uint8_t slot);

// @abi 0x00429AA2 eax(ecx,s0:b)
int32_t cAI_ControllerCamp_GetState_00429AA2(cAI_ControllerCamp* self, uint8_t slot);
// @abi 0x00442AE0 void(ecx)
void cAI_ControllerCamp_CommandCamp_00442AE0(cAI_ControllerCamp* self);
// @abi 0x004CB4C0 eax(ecx)
int32_t cAI_ControllerCamp_StartIfPending_004CB4C0(cAI_ControllerCamp* self);

// @abi 0x00443200 eax(ecx)
word_t Sub_00443200(cAI_ControllerCombatBlind* self);
// @abi 0x00443210 void(ecx)
void cAI_ControllerCombatBlind_UpdateFaceTarget_00443210(cAI_ControllerCombatBlind* self);
// @abi 0x004432F0 void(ecx,s0:b,s1)
void cAI_ControllerCombatBlind_SetAttacking_004432F0(cAI_ControllerCombatBlind* self, uint8_t slot, word_t attacking);
// @abi 0x00443310 eax(ecx,s0:b)
word_t cAI_ControllerCombatBlind_IsAttacking_00443310(cAI_ControllerCombatBlind* self, uint8_t slot);
// @abi 0x00443370 void(ecx,s0:b)
void cAI_ControllerCombatBlind_ClearSlotTimer08_00443370(cAI_ControllerCombatBlind* self, uint8_t slot);
// @abi 0x007BC6D0 void(ecx,s0:b)
void cAI_ControllerCombatBlind_StartSlotTimer08_007BC6D0(cAI_ControllerCombatBlind* self, uint8_t slot);
// @abi 0x007BC740 eax(ecx,s0:b)
int32_t cAI_ControllerCombatBlind_ConsumeSlotTimer08_007BC740(cAI_ControllerCombatBlind* self, uint8_t slot);
// @abi 0x004437E0 eax(ecx)
int32_t cAI_ControllerCombatBlind_AllSlotsBlocked_004437E0(cAI_ControllerCombatBlind* self);
// @abi 0x007BC800 eax(ecx)
int32_t cAI_ControllerCombatBlind_AllSlotsState1_007BC800(cAI_ControllerCombatBlind* self);
// @abi 0x007BC5E0 eax(ecx)
int32_t cAI_ControllerCombatBlind_UpdateAttackState4_007BC5E0(cAI_ControllerCombatBlind* self);
// @abi 0x007BC640 eax(ecx)
int32_t cAI_ControllerCombatBlind_IsWaitingForTask_007BC640(cAI_ControllerCombatBlind* self);
// @abi 0x00443F70 eax(ecx)
int32_t cAI_ControllerCombatBlind_TryStartAttack_00443F70(cAI_ControllerCombatBlind* self);
// @abi 0x00443EF0 void(ecx)
void cAI_ControllerCombatBlind_UpdateZone0_00443EF0(cAI_ControllerCombatBlind* self);
// @abi 0x00443F40 void(ecx)
void cAI_ControllerCombatBlind_UpdateZone1_00443F40(cAI_ControllerCombatBlind* self);

// @abi 0x00444360 void(ecx)
void cAI_ControllerCombatCover_FaceTargetUnlessShooting_00444360(cAI_ControllerCombatCover* self);
// @abi 0x007BCBC0 void(ecx)
void cAI_ControllerCombatMelee_SpeakHitCase2_007BCBC0(cAI_ControllerCombatMelee* self);
// @abi 0x007BCC90 void(ecx)
void cAI_ControllerCombatMelee_SpeakHitCase0_007BCC90(cAI_ControllerCombatMelee* self);

// The original shares this one-line getter between the controllers that have targetId at 520.
// @abi 0x0041CD06 eax(ecx)
CAutoPed* cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(void* self);
// These two are shared with the goto-gunfire controller, whose slots are the same.
// @abi 0x00422891 eax(ecx,s0:b)
int32_t cAI_ControllerGotoGunfire_GetState_00422891(void* self, uint8_t slot);
// @abi 0x00448B00 eax(ecx,s0:b)
float* cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(void* self, uint8_t slot);
// @abi 0x00445C00 void(ecx,s0:b,s1)
void cAI_ControllerFollowThrough_SetState_00445C00(cAI_ControllerFollowThrough* self, uint8_t slot, word_t state);
// @abi 0x00445C20 void(ecx,s0:b,s1)
void cAI_ControllerFollowThrough_SetSlotGoal_00445C20(cAI_ControllerFollowThrough* self, uint8_t slot, float* goal);
}

namespace {
const int32_t NUM_SLOTS = 16;
const int32_t SIGHT_NONE = 9;
const int32_t WEAPON_SOUND_HIT = 0x0C;

// AIControllerSlot_t::status
enum SlotStatus {
    STATUS_RUNNING = 2,
};

// States of a camping member.
enum CampState {
    CAMP_THREATENED = 0,
    CAMP_CAMPING = 1,
};

// AICombatSlot_t's state; which command the member was last given.
enum CombatState {
    COMBAT_APPROACH = 1,
    COMBAT_MELEE_ATTACK = 2,
    COMBAT_TAKE_COVER = 3,
    COMBAT_BLIND_ATTACK = 4,
    COMBAT_REPOSITION = 5,
    COMBAT_6 = 6,
    COMBAT_COVER_HOLD = 9,
    COMBAT_HOLD_WITH_GUN = 0x0B,
    COMBAT_CIRCLE_NEAR = 0x10,
    COMBAT_CIRCLE_FAR = 0x11,
};

const Vec3* PositionOf(const CAutoPed* ped)
{
    uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
    return &AT(Vec3, frame, 0x70);
}

// Null if the entity has no ped.
const Vec3* PositionOf(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? PositionOf(ped) : nullptr;
}

int32_t CurrentId(const aAI_Controller* self)
{
    return self->ids[self->currentSlot];
}

// Marks the current member as busy with a new command.
void StartCommand(aAI_Controller* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
}

void StartCombatCommand(aAI_ControllerCombat* self, int32_t state)
{
    StartCommand(self);
    aAI_ControllerCombat_SetCombatState_0043DDB0(self, self->currentSlot, state);
}

// Queues the command for the current member and returns the member's AI id.
int32_t QueueForCurrentMember(aAI_Controller* self, AITaskParams_t* command)
{
    int32_t entityId = CurrentId(self);
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    return entityId;
}

void QueueWithDebugState(aAI_Controller* self, AITaskParams_t* command, int32_t debugState)
{
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], debugState);
}
}  // namespace

// ---- Camping ----

// Looks through the enemies the member's leader knows for the one with the highest sight level within the
// camp's radius; at equal levels the present target wins. Returns its sight level and stores its
// id, or returns 9 for none. *threatId is left alone if there is nothing to look through.
// @fn 0x00442CD0 eax(ecx,s0)
extern "C" int32_t cAI_ControllerCamp_FindNearestThreat_00442CD0(cAI_ControllerCamp* self, int32_t* threatId)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[CurrentId(self)];
    if (entity->leaderId == 0) {
        return SIGHT_NONE;
    }
    int32_t enemyIds[32];
    uint8_t numEnemies = cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(&g_AiLeaderMemoryManager_006E6D80,
                                                                       entity->leaderId, enemyIds);
    if (numEnemies == 0) {
        return SIGHT_NONE;
    }
    const Vec3* position = PositionOf(entity);
    if (!position) {
        return SIGHT_NONE;
    }

    int32_t bestLevel = SIGHT_NONE;
    int32_t bestId = 0;
    for (int32_t i = 0; i < numEnemies; i++) {
        int32_t enemyId = enemyIds[i];
        int32_t level = AIEntity_t_GetSightLevel_00420CD0(entity, enemyId);
        if (level == SIGHT_NONE) {
            continue;
        }
        const AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
        if (!enemy) {
            continue;
        }
        const Vec3* enemyPosition = PositionOf(enemy);
        if (!enemyPosition) {
            continue;
        }
        if (self->radiusSq < Vec3DistanceSquared_00415C60(position, enemyPosition)) {
            continue;
        }
        if (bestLevel == SIGHT_NONE || level > bestLevel || (level == bestLevel && enemyId == self->targetId)) {
            bestLevel = level;
            bestId = enemyId;
        }
    }
    *threatId = bestId;
    return bestLevel;
}

// Orders a member that was camping to deal with the target, from the camp's position.
static void CommandFaceThreat(cAI_ControllerCamp* self)
{
    if (cAI_ControllerCamp_GetState_00429AA2(self, self->currentSlot) == CAMP_THREATENED) {
        return;
    }
    int32_t reversePath = cAI_ControllerCamp_GetState_00429AA2(self, self->currentSlot) == CAMP_CAMPING;
    StartCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, CAMP_THREATENED);

    CAutoPed* target = cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(self);
    AITaskParams_t* command = CreateCommand_0046D670(0x13);
    SetupCommand_0043BB20(command, 0x12, 0, 2, target, 1);
    AITaskParams_t_SetNode_004272B0(command, self->position);
    AITaskParams_t_SetDuration_00427C80(command, self->duration);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveSpeedKind);
    AITaskParams_t_SetReversePath_004275E0(command, reversePath);
    QueueWithDebugState(self, command, 0x27);
}

// Switches a running member between camping and the nearest threat.
static void UpdateThreat(cAI_ControllerCamp* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != STATUS_RUNNING) {
        return;
    }
    int32_t threatId = 0;
    int32_t level = cAI_ControllerCamp_FindNearestThreat_00442CD0(self, &threatId);
    uint8_t slot = self->currentSlot;
    if (cAI_ControllerCamp_GetState_00429AA2(self, slot) == CAMP_THREATENED) {
        if (level == SIGHT_NONE) {
            cAI_ControllerCamp_CommandCamp_00442AE0(self);
        } else if (self->targetId != threatId) {
            CallThis<void>(VFUNC(self, 0x1C), self, slot);  // the slot's command ended
            self->targetId = threatId;
            CommandFaceThreat(self);
        }
    } else if (cAI_ControllerCamp_GetState_00429AA2(self, slot) == CAMP_CAMPING && level != SIGHT_NONE) {
        self->targetId = threatId;
        CommandFaceThreat(self);
    }
}

// Updates the current member.
// @fn 0x00442ED0 void(ecx)
extern "C" void cAI_ControllerCamp_UpdateEntity_00442ED0(cAI_ControllerCamp* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) != 0 || cAI_ControllerCamp_StartIfPending_004CB4C0(self) != 0 ||
        aAI_Controller_HandleTaskSucceeded_007C1580(self) != 0 || aAI_Controller_HandleTaskFailed_007BEF60(self) != 0) {
        return;
    }
    UpdateThreat(self);
}

// ---- Combat while blinded ----

// Once per fight: the current member calls out that the target is near, unless any living hunter
// (this member counts too) is within 4 metres of it or the target has one of the flags 0x600 set.
// The slot is not used.
// @fn 0x00443710 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatBlind_AnnounceTargetNear_00443710(cAI_ControllerCombatBlind* self, uint8_t /*slot*/)
{
    if (self->targetNearAnnounced != 0) {
        return;
    }
    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    if (!target || (AT(uint32_t, target->perception, 0x0) & 0x600) != 0) {
        return;
    }
    const Vec3* position = PositionOf(target);
    int32_t targetId = CallThis<int32_t>(VFUNC(self, 0x20), self);
    if (cAI_Manager_t_IsAnyHunterWithinRadius_0042F7A0(&g_AiManager_006E5F78, targetId, position, 4.0f) != 0) {
        return;
    }

    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    int32_t entityId = CurrentId(self);
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, entityId, 8);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0x10);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    AIEntity_t_QueueSpeechRequest_007ADFA0(entity, request, 0);
    self->targetNearAnnounced = 1;
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, WEAPON_SOUND_HIT,
                                                   g_AiPeds_006E5A70[entityId], self->targetId);
    Sub_00420900(entity);
}

// Before the members are updated: reports to the leader's memory while anyone can still act, notes
// where the target went if it moved, and whether it holds a gun. The first time the target has a
// gun and flag 0x800000 set, every slot is reset through the virtual at 14.
// @fn 0x00443980 void(ecx)
extern "C" void cAI_ControllerCombatBlind_PreUpdate_00443980(cAI_ControllerCombatBlind* self)
{
    if (cAI_ControllerCombatBlind_AllSlotsBlocked_004437E0(self) == 0 &&
        cAI_ControllerCombatBlind_AllSlotsState1_007BC800(self) == 0) {
        AITaskParams_t* report = CreateCommand_0046D670(0x14);
        AITaskParams_t_SetSenseKind_00427F10(report, 3);
        cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(&g_AiLeaderMemoryManager_006E6D80,
                                                             AT(int32_t, self->pack, 0x10), self->targetId, report);
    }

    uint32_t& targetMoved = AT(uint32_t, self, 0xBDC);
    targetMoved = 0;
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    // Not checked for null before it is used, as in the original.
    Vec3_Sub_0060D830(&moved, &self->lastTargetPosition, PositionOf(target));
    if (Vec3_LengthSquared_0060DA30(&moved) > 0.2f) {
        self->targetNode = AIEntity_t_GetCurrentNode_004204B0(target);
        const Vec4* position = (const Vec4*)PositionOf(target);
        self->lastTargetPosition.x = position->x;
        self->lastTargetPosition.y = position->y;
        self->lastTargetPosition.z = position->z;
        self->lastTargetPositionW = position->w;
        targetMoved = 1;
    }

    int32_t& gunSeen = AT(int32_t, self, 0xBE8);
    if (AIEntity_t_IsHoldingGun_00420570(target) == 0) {
        if (self->targetHoldingGun != 0 && gunSeen == 0) {
            self->targetHoldingGun = 0;
        }
        return;
    }
    if (self->targetHoldingGun != 0 && gunSeen != 0) {
        return;
    }
    self->targetHoldingGun = 1;
    if ((AT(uint32_t, g_AiPeds_006E5A70[self->targetId]->perception, 0x0) & 0x800000) == 0) {
        return;
    }
    gunSeen = 1;
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < NUM_SLOTS; slot++) {
        if (seen == self->count) {
            break;
        }
        if (self->ids[slot] != 0) {
            seen++;
            CallThis<void>(VFUNC(self, 0x14), self, slot);
        }
    }
}

// Orders the current member to move to the target. One with a gun only does so when its slot timer
// has run out, and starts the timer again.
static void CommandMoveToTarget(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_APPROACH) {
        return;
    }
    if (aAI_Controller_CallEntityQuery3C_007B9720(self, self->currentSlot) != 0) {
        if (cAI_ControllerCombatBlind_ConsumeSlotTimer08_007BC740(self, self->currentSlot) == 0) {
            return;
        }
        cAI_ControllerCombatBlind_StartSlotTimer08_007BC6D0(self, self->currentSlot);
    } else {
        cAI_ControllerCombatBlind_ClearSlotTimer08_00443370(self, self->currentSlot);
    }
    cAI_ControllerCombatBlind_SetAttacking_004432F0(self, self->currentSlot, 0);
    StartCombatCommand(self, COMBAT_APPROACH);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    AITaskParams_t* command = CreateCommand_0046D670(6);
    SetupCommand_0043BB20(command, 5, 2, 2, target, 0);
    AITaskParams_t_SetTarget_004273A0(command, target);
    QueueWithDebugState(self, command, 0x0E);
}

// @fn 0x00443B40 void(ecx)
extern "C" void cAI_ControllerCombatBlind_UpdateMoveToTarget_00443B40(cAI_ControllerCombatBlind* self)
{
    word_t state = aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot);
    if (state != COMBAT_6 && state != COMBAT_BLIND_ATTACK) {
        CommandMoveToTarget(self);
    }
}

// How far the slot's member is from the place the target was last known at: zone 0 (closest) to 5,
// or 7 if no such place is known.
// @fn 0x00443C80 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerCombatBlind_ComputeRangeZone_00443C80(cAI_ControllerCombatBlind* self, uint8_t slot)
{
    if (!self->targetNode) {
        return 7;
    }
    // Not checked for null before it is used, as in the original.
    const Vec3* position = PositionOf(g_AiEntities_006E5B74[self->ids[slot]]);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->lastTargetPosition, position);
    float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
    for (int32_t zone = 0; zone < 5; zone++) {
        if (distanceSq < g_BlindRangeZonesSq_00687F64[zone]) {
            return zone;
        }
    }
    return 5;
}

// Gives the current member a command against the target and starts its slot timer.
static void CommandBlindAction(cAI_ControllerCombatBlind* self, int32_t kind, int32_t a3, bool setStrongAttack,
                               int32_t strongAttack, int32_t debugState)
{
    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    AITaskParams_t* command = CreateCommand_0046D670(0x0D);
    SetupCommand_0043BB20(command, kind, a3, 2, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    if (setStrongAttack) {
        AITaskParams_t_SetReversePath_004275E0(command, strongAttack);  // here: use the strong attack
    }
    QueueWithDebugState(self, command, debugState);
    cAI_ControllerCombatBlind_StartSlotTimer08_007BC6D0(self, self->currentSlot);
}

// Orders the current member to strike blindly. Without a melee weapon it draws one first; an
// entity that is being executed does nothing.
// @fn 0x00443D90 void(ecx)
extern "C" void cAI_ControllerCombatBlind_CommandBlindAttack_00443D90(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_BLIND_ATTACK) {
        return;
    }
    cAI_ControllerCombatBlind_SetAttacking_004432F0(self, self->currentSlot, 1);
    AIEntity_t* entity = g_AiEntities_006E5B74[CurrentId(self)];
    if (AIEntity_t_IsHoldingMeleeWeapon_00420490(entity) == 0) {
        AIEntity_t_SetDesiredWeaponKind_00420550(entity, 0);
        return;
    }
    if (entity->beingExecuted != 0) {
        return;
    }
    StartCombatCommand(self, COMBAT_BLIND_ATTACK);
    switch (aAI_Coordinator_GetSubpackValue20_0041BE56(self->coordinator)) {
    case 0:
        CommandBlindAction(self, 0x0A, 2, true, 1, 0x0A);
        break;
    case 3:
        CommandBlindAction(self, 0x0A, 2, true, 0, 0x0B);
        break;
    }
}

// Orders the current member, who has a gun, to another position.
// @fn 0x00443E50 void(ecx)
extern "C" void cAI_ControllerCombatBlind_CommandReposition_00443E50(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_REPOSITION) {
        return;
    }
    cAI_ControllerCombatBlind_SetAttacking_004432F0(self, self->currentSlot, 0);
    StartCombatCommand(self, COMBAT_REPOSITION);
    switch (aAI_Coordinator_GetSubpackValue20_0041BE56(self->coordinator)) {
    case 1:
        CommandBlindAction(self, 0x0C, 0, false, 0, 0x0D);
        break;
    case 2:
        CommandBlindAction(self, 0x0B, 0, false, 0, 0x0C);
        break;
    }
}

// While the current member strikes blindly: when a blow lands it comments on it (unless the target
// is dead), the AI hears the sound, and the attack is over until the hit result is cleared again.
static void UpdateBlindHit(cAI_ControllerCombatBlind* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) != COMBAT_BLIND_ATTACK) {
        return;
    }
    int32_t entityId = CurrentId(self);
    if (entityId == 0) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return;
    }
    word_t attacking = cAI_ControllerCombatBlind_IsAttacking_00443310(self, self->currentSlot);
    word_t hasHitResult = Sub_0051D280(ped);
    if (attacking == 0) {
        if (hasHitResult == 0) {
            cAI_ControllerCombatBlind_SetAttacking_004432F0(self, self->currentSlot, 1);
        }
        return;
    }
    if (hasHitResult == 0) {
        return;
    }

    int32_t targetDead = aAI_Controller_IsTargetDead_0043BA90(self);
    if (CAutoPed_IsHitResult1_0051D290(ped) != 0) {
        if (targetDead == 0) {
            aAI_Controller_SpeakGetTaskId_004C21A0(self, entityId, 0x14, 0x18);
        }
    } else if (CAutoPed_IsHitResult2_0051D2B0(ped) != 0) {
        if (targetDead == 0) {
            aAI_Controller_SpeakGetTaskId_004C21A0(self, entityId, 0x15, 0x13);
        }
    }
    int32_t targetId = CallThis<int32_t>(VFUNC(self, 0x20), self);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, WEAPON_SOUND_HIT, ped, targetId);
    cAI_ControllerCombatBlind_SetAttacking_004432F0(self, self->currentSlot, 0);
}

// Updates the current member by its distance to where the target was last known.
// @fn 0x00443FE0 void(ecx)
extern "C" void cAI_ControllerCombatBlind_UpdateEntity_00443FE0(cAI_ControllerCombatBlind* self)
{
    AT(int32_t, self, 0xBE0) = 0;
    if (aAI_Controller_IsSlotIdle_004346A0(self) != 0 ||
        cAI_ControllerCombatBlind_UpdateAttackState4_007BC5E0(self) != 0 || Sub_00443200(self) != 0 ||
        cAI_ControllerCombatBlind_TryStartAttack_00443F70(self) != 0 ||
        cAI_ControllerCombatBlind_IsWaitingForTask_007BC640(self) != 0) {
        return;
    }
    cAI_ControllerCombatBlind_UpdateFaceTarget_00443210(self);
    switch (cAI_ControllerCombatBlind_ComputeRangeZone_00443C80(self, self->currentSlot)) {
    case 0:
        cAI_ControllerCombatBlind_UpdateZone0_00443EF0(self);
        break;
    case 1:
        cAI_ControllerCombatBlind_UpdateZone1_00443F40(self);
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        cAI_ControllerCombatBlind_UpdateMoveToTarget_00443B40(self);
        break;
    }
    UpdateBlindHit(self);
}

// ---- Combat from cover ----

// Orders the current member into cover, near the given cover position if there is one.
// @fn 0x004441C0 void(ecx)
extern "C" void cAI_ControllerCombatCover_CommandTakeCover_004441C0(cAI_ControllerCombatCover* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_TAKE_COVER) {
        return;
    }
    StartCombatCommand(self, COMBAT_TAKE_COVER);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    AITaskParams_t* command = CreateCommand_0046D670(0x0D);
    SetupCommand_0043BB20(command, 0x0B, 0, 2, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    if (self->hasCoverPosition != 0) {
        AITaskParams_t_SetNode_004272B0(command, self->coverPosition);
        AITaskParams_t_SetRadius_00427DB0(command, self->coverRadius);
    }
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], self->hasCoverPosition != 0 ? 9 : 8);
}

// Before the members are updated: counts those in cover, and takes bit 2 of what the leader's
// memory knows about the target.
// @fn 0x00444420 void(ecx)
extern "C" void cAI_ControllerCombatCover_PreUpdate_00444420(cAI_ControllerCombatCover* self)
{
    self->numInCover = 0;
    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < NUM_SLOTS; slot++) {
        if (self->ids[slot] != 0) {
            if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, slot) == COMBAT_TAKE_COVER) {
                self->numInCover++;
            }
            seen++;
            if (seen == self->count) {
                break;
            }
        }
    }

    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        &g_AiLeaderMemoryManager_006E6D80, AT(int32_t, self->pack, 0x10), self->targetId, &g_AiContactInfo_006E4AFC);
    int32_t flag = 0;
    if (info) {
        flag = (info->flags >> 2) & 1;
        AIContactInfo_t_ClearValid_00427130(info);
        DeleteAIContactInfo_004AF830(info);
    }
    AT(int32_t, self, 0xB18) = flag;
}

// Orders the current member to stay where it is, watching the target.
static void CommandHoldPosition(cAI_ControllerCombatCover* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_COVER_HOLD) {
        return;
    }
    g_NumCoverHoldCommands_006E7AA8++;
    StartCombatCommand(self, COMBAT_COVER_HOLD);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    AITaskParams_t* command = CreateCommand_0046D670(0);
    SetupCommand_0043BB20(command, 0, 2, 2, target, 0);
    QueueWithDebugState(self, command, 0x23);
}

// Zone 4: face the target while there is room for one more in cover, else hold.
// @fn 0x00444530 void(ecx)
extern "C" void cAI_ControllerCombatCover_UpdateZone4_00444530(cAI_ControllerCombatCover* self)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, self->currentSlot, 4);
    if (self->numInCover < self->maxInCover) {
        cAI_ControllerCombatCover_FaceTargetUnlessShooting_00444360(self);
    } else {
        CommandHoldPosition(self);
    }
}

// ---- Melee combat ----

// Orders the current member to attack in melee. Without a melee weapon it draws one first.
// @fn 0x00444990 void(ecx)
extern "C" void cAI_ControllerCombatMelee_CommandMeleeAttack_00444990(cAI_ControllerCombatMelee* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_MELEE_ATTACK) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[CurrentId(self)];
    if (AIEntity_t_IsHoldingMeleeWeapon_00420490(entity) == 0) {
        AIEntity_t_SetDesiredWeaponKind_00420550(entity, 0);
        return;
    }
    StartCombatCommand(self, COMBAT_MELEE_ATTACK);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    AITaskParams_t* command = CreateCommand_0046D670(0x0D);
    SetupCommand_0043BB20(command, 0x0A, 2, 2, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    AITaskParams_t_SetReversePath_004275E0(command, self->useStrongAttack);  // here: use the strong attack
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], self->useStrongAttack != 0 ? 4 : 5);
    self->numAttackers++;
}

// Orders the current member to stay where it is, watching the target; the set-up differs for one
// with a gun.
// @fn 0x00444AA0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_CommandHoldWithGun_00444AA0(cAI_ControllerCombatMelee* self)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == COMBAT_HOLD_WITH_GUN) {
        return;
    }
    g_NumMeleeHoldCommands_006E7AAC++;
    StartCombatCommand(self, COMBAT_HOLD_WITH_GUN);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    int32_t a3 = 2;
    int32_t a4 = 2;
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot) != 0) {
        a3 = 1;
        a4 = 0;
    }
    AITaskParams_t* command = CreateCommand_0046D670(0);
    SetupCommand_0043BB20(command, 0, a3, a4, target, 0);
    QueueWithDebugState(self, command, 0x25);
}

// The current member's blow had result 1: comments on it, if it has not just spoken.
// The original hides the phrase number 0x12 behind copy-protection arithmetic.
// @fn 0x007BCA70 void(ecx)
extern "C" void cAI_ControllerCombatMelee_SpeakHitCase1_007BCA70(cAI_ControllerCombatMelee* self)
{
    if (aAI_ControllerCombat_IsSpeechFrameOld_0043DE50(self, self->currentSlot) == 0) {
        return;
    }
    int32_t entityId = CurrentId(self);
    int32_t taskId = aAI_Controller_SpeakGetTaskId_004C21A0(self, entityId, 0x14, 0x12);
    aAI_ControllerCombat_SetSpeechTaskId_0043DE70(self, self->currentSlot, taskId);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(&g_AiSoundManager_006E4B28, WEAPON_SOUND_HIT,
                                                   g_AiPeds_006E5A70[entityId], self->targetId);
}

// Orders the current member to circle the target, at 3 metres or at 10.
// @fn 0x00444CD0 void(ecx,s0:b)
extern "C" void cAI_ControllerCombatMelee_CommandCircleTarget_00444CD0(cAI_ControllerCombatMelee* self, bool closeIn)
{
    int32_t entityId = CurrentId(self);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    int32_t state = closeIn ? COMBAT_CIRCLE_NEAR : COMBAT_CIRCLE_FAR;
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) == (word_t)state) {
        return;
    }
    StartCombatCommand(self, state);

    CAutoPed* target = aAI_ControllerCombat_GetTargetEntity_00425D4C(self);
    AITaskParams_t* command = CreateCommand_0046D670(8);
    SetupCommand_0043BB20(command, 7, 0, 2, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, target);
    if (closeIn) {
        AITaskParams_t_SetRadius_00427DB0(command, 3.0f);
        AITaskParams_t_SetDuration_00427C80(command, 6);
    } else {
        AITaskParams_t_SetRadius_00427DB0(command, 10.0f);
        AITaskParams_t_SetDuration_00427C80(command, 0x14);
    }
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(entity, 0x2D);
}

// Lets the current member comment on its blow's result while the target is alive, and notes the
// frame, so that the comment comes once per blow.
// @fn 0x007BCE30 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateHitSpeech_007BCE30(cAI_ControllerCombatMelee* self)
{
    if (self->targetId == 0) {
        return;
    }
    const AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    if (!target || target->isDead != 0) {
        return;
    }
    int32_t entityId = CurrentId(self);
    if (entityId == 0) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return;
    }
    if (Sub_0051D280(ped) == 0) {
        aAI_ControllerCombat_SetSpeechTaskId_0043DE70(self, self->currentSlot, 0);
        return;
    }

    int32_t taskId = (int32_t)aAI_ControllerCombat_GetSpeechTaskId_0043DE90(self, self->currentSlot);
    if (taskId != 0 && cAI_UniqueIdManager_t_IsFinished_0043AF00(&g_AiUniqueIdManager_006E7250, taskId) != 0) {
        cAI_UniqueIdManager_t_RemoveFinishedId_00435350(&g_AiUniqueIdManager_006E7250, taskId);
        aAI_ControllerCombat_SetSpeechFrame_0043DE30(self, self->currentSlot, 0);
    }

    int32_t targetDead = aAI_Controller_IsTargetDead_0043BA90(self);
    if (CAutoPed_IsHitResult1_0051D290(ped) != 0) {
        if (targetDead == 0) {
            cAI_ControllerCombatMelee_SpeakHitCase1_007BCA70(self);
        }
    } else if (CAutoPed_IsHitResult2_0051D2B0(ped) != 0) {
        if (targetDead == 0) {
            cAI_ControllerCombatMelee_SpeakHitCase2_007BCBC0(self);
        }
    } else if (Sub_0051D2D0(ped) != 0) {
        cAI_ControllerCombatMelee_SpeakHitCase0_007BCC90(self);
    }
    aAI_ControllerCombat_SetSpeechFrame_0043DE30(self, self->currentSlot, g_AiFrameCounter_0075F71C);
}

// ---- Seeking cover and following ----

// Orders the current member to seek cover from the target.
// @fn 0x007BD040 void(ecx)
extern "C" void cAI_ControllerCoverSeek_CommandSeekCover_007BD040(cAI_ControllerCoverSeek* self)
{
    StartCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, 0);

    CAutoPed* target = cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(self);
    AITaskParams_t* command = CreateCommand_0046D670(0x0A);
    SetupCommand_0043BB20(command, 9, 2, 2, target, 1);
    AITaskParams_t_SetTarget_004273A0(command, cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(self));
    AITaskParams_t_SetDuration_00427C80(command, self->coverType);  // this command keeps the type there
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    switch (self->coverType) {
    case 0:
        AIEntity_t_SetDebugState_004207B0(entity, 0x2F);
        break;
    case 1:
        AIEntity_t_SetDebugState_004207B0(entity, 0x30);
        break;
    case 2:
        AIEntity_t_SetDebugState_004207B0(entity, 0x31);
        break;
    }
}

// Orders the current member to follow the target.
// @fn 0x007BD2D0 void(ecx)
extern "C" void cAI_ControllerFollow_CommandFollow_007BD2D0(cAI_ControllerFollow* self)
{
    StartCommand(self);
    aAI_Controller_SetState_004458C0(self, self->currentSlot, 0);

    AITaskParams_t* command = CreateCommand_0046D670(0x0B);
    SetupCommand_0043BB20(command, 4, 2, 2, nullptr, 0);
    AITaskParams_t_SetTarget_004273A0(command, cAI_ControllerCoverSeek_GetTargetEntity_0041CD06(self));
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveSpeed);
    QueueWithDebugState(self, command, 0x12);
}

// Sends the current member running to the goal, unless its slot is in state 1.
// @fn 0x007BD4B0 void(ecx)
extern "C" void cAI_ControllerFollowThrough_CommandRunToGoal_007BD4B0(cAI_ControllerFollowThrough* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == 1) {
        return;
    }
    StartCommand(self);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, 0);
    cAI_ControllerFollowThrough_SetSlotGoal_00445C20(self, self->currentSlot, self->goalPosition);

    AITaskParams_t* command = CreateCommand_0046D670(5);
    SetupCommand_0043BB20(command, 0x10, 2, 2, nullptr, 0);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    AITaskParams_t_SetNode_004272B0(command,
                                    cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(self, self->currentSlot));
    QueueWithDebugState(self, command, 0x3E);
}
