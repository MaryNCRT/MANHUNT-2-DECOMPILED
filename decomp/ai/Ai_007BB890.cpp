// Larger pieces of several AI controllers: speech timers and the outer range zone in combat, choosing
// where cAI_ControllerGoto runs, the remarks of idle and guarding members, and the walk to the next
// patrol or search node.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AICombatSlot_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/cAI_ControllerCombatMelee.h"
#include "mh2/classes/cAI_ControllerFollowThrough.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerGuard.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiBanterManager_006E5DC0[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern int32_t g_SearchListsBuilt_006E7AB4;
extern int32_t g_LeadSearchGiven_006E7AB8;

// Peds, random numbers and time.
// @abi 0x0051E770 eax(ecx,s0)
int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x0043BCE0 eax(s0)
word_t Random4To7_0043BCE0(const void* unused);
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AA0 eax()
word_t cGEN_Timer_t_GetTime_00569AA0();
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

// Vectors.
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);

// Entities, their memory and their sounds.
// @abi 0x004F9420 void(ecx,s0:b,s1)
void CPed_SetForcedStandAnim_004F9420(CPed* self, uint8_t enable, int32_t animId);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004207B0 void(ecx,s0)
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00421050 eax(ecx,s0)
int32_t AIEntity_t_IsUnvisitedAreaNode_00421050(AIEntity_t* self, void* node);
// @abi 0x004226A0 void(ecx,s0)
void Sub_004226A0(AIEntity_t* self, word_t sightStateFlag);
// @abi 0x00422B80 void(ecx,s0,s1)
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
// @abi 0x0040224C eax(ecx)
word_t GetLinkedField1A0_0040224C(void* self);
// @abi 0x0041A3D0 eax(ecx)
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
// @abi 0x007B5560 al(ecx,s0,s1)
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* enemyIds);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
// @abi 0x007B2840 eax(ecx,s0,s1)
int32_t cAI_BanterManager_t_ChooseIdleComms_007B2840(void* self, int32_t id, int32_t* phrase);
// @abi 0x0042D490 void(ecx,s0)
void cAI_BanterManager_t_AddPosition_0042D490(void* self, const Vec4* position);

// Commands.
// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(word_t type);
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x007BC170 eax(s0,s1,s2)
int32_t SendTrackedMessage_007BC170(int32_t entityId, AITaskParams_t* params, int32_t urgent);

// The controller base.
// @abi 0x0043B520 void(ecx,s0)
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
// @abi 0x0043B5F0 eax(ecx,s0:b)
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B600 void(ecx,s0:b)
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B640 eax(ecx,s0:b)
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B6E0 eax(ecx,s0:b)
word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B6F0 void(ecx,s0:b,s1)
void aAI_Controller_SetPendingTaskId_0043B6F0(aAI_Controller* self, uint8_t slot, word_t taskId);
// @abi 0x0043B7C0 void(ecx,s0:b)
void aAI_Controller_ClearReactionTaskId_0043B7C0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B7E0 eax(ecx,s0:b)
word_t aAI_Controller_HasReactionTask_0043B7E0(aAI_Controller* self, uint8_t slot);
// @abi 0x00451540 eax(ecx,s0:b)
int32_t aAI_Controller_ConsumeReactionDone_00451540(aAI_Controller* self, uint8_t slot);
// @abi 0x004BDFD0 void(ecx,s0:b)
void aAI_Controller_StartSlotTimer1C_004BDFD0(aAI_Controller* self, uint8_t slot);
// @abi 0x0043B920 void(ecx,s0:b,s1)
void aAI_Controller_SetSlotValue20_0043B920(aAI_Controller* self, uint8_t slot, word_t value);
// @abi 0x0043BA50 void(ecx,s0:b)
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
// @abi 0x0043C220 void(ecx,s0:b)
void aAI_Controller_StartReaction_0043C220(aAI_Controller* self, uint8_t slot);
// @abi 0x007B98D0 void(ecx,s0:b)
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
// @abi 0x004926C0 void(ecx,s0:b,s1)
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
// @abi 0x0043CE20 eax(ecx,s0:b,s1,s2)
int32_t aAI_Controller_IsEntityBeyondRadius_0043CE20(aAI_Controller* self, uint8_t slot, const void* point,
                                                     float radius);
// @abi 0x0043D5B0 eax(ecx,s0:b,s1,s2)
GraphNode_t* aAI_Controller_FindPathNode_0043D5B0(aAI_Controller* self, uint8_t slot, GraphNode_t* goal,
                                                  GraphNode_t* from);
// @abi 0x0043DA50 eax(ecx,s0:b,s1,s2)
GraphNode_t* aAI_Controller_FindDarkNode_0043DA50(aAI_Controller* self, uint8_t slot, GraphNode_t* node,
                                                  GraphNode_t* currentNode);
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
// @abi 0x007B92C0 eax(ecx,s0,s1,s2)
int32_t aAI_Controller_SpeakTracked_007B92C0(aAI_Controller* self, int32_t entityId, int32_t animPurpose,
                                             int32_t phrase);

// Combat controllers.
// @abi 0x007BAAA0 al(ecx)
bool aAI_ControllerCombat_IsTargetBusy_007BAAA0(aAI_ControllerCombat* self);
// @abi 0x007BAAD0 eax(ecx,s0:b)
int32_t aAI_ControllerCombat_ConsumeTimer2C_007BAAD0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x007BB190 void(ecx,s0:b)
void aAI_ControllerCombat_SpeakTaunt_007BB190(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DFD0 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetSlotValue1C_0043DFD0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DFB0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetSlotValue1C_0043DFB0(aAI_ControllerCombat* self, uint8_t slot, word_t value);
// @abi 0x0043DDD0 eax(ecx,s0:b)
word_t aAI_ControllerCombat_GetCombatState_0043DDD0(aAI_ControllerCombat* self, uint8_t slot);
// @abi 0x0043DDF0 void(ecx,s0:b,s1)
void aAI_ControllerCombat_SetRangeZone_0043DDF0(aAI_ControllerCombat* self, uint8_t slot, word_t zone);
// @abi 0x00441EC0 void(ecx,s0,s1)
void aAI_ControllerCombat_EndCombatCommand_00441EC0(aAI_ControllerCombat* self, word_t slot, word_t status);
// @abi 0x007BCA00 void(ecx,s0:b)
void cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(cAI_ControllerCombatMelee* self, uint8_t slot);
// @abi 0x00444AA0 void(ecx)
void cAI_ControllerCombatMelee_CommandHoldWithGun_00444AA0(cAI_ControllerCombatMelee* self);
// @abi 0x00444CD0 void(ecx,s0:b)
void cAI_ControllerCombatMelee_CommandCircleTarget_00444CD0(cAI_ControllerCombatMelee* self, bool closeIn);

// The other controllers.
// @abi 0x00422891 eax(ecx,s0:b)
int32_t cAI_ControllerGotoGunfire_GetState_00422891(void* self, uint8_t slot);
// @abi 0x00445C00 void(ecx,s0:b,s1)
void cAI_ControllerFollowThrough_SetState_00445C00(cAI_ControllerFollowThrough* self, uint8_t slot, word_t state);
// @abi 0x00446930 void(ecx)
void cAI_ControllerFollowThrough_CommandSearchPoint_00446930(cAI_ControllerFollowThrough* self);
// @abi 0x00446FF0 eax(ecx,s0:b)
int32_t cAI_ControllerGoto_GetState_00446FF0(cAI_ControllerGoto* self, uint8_t slot);
// @abi 0x00447050 void(ecx,s0:b,s1)
void cAI_ControllerGoto_SetTargetEntityId_00447050(cAI_ControllerGoto* self, uint8_t slot, int32_t entityId);
// @abi 0x00447070 eax(ecx,s0:b)
int32_t cAI_ControllerGoto_GetTargetEntityId_00447070(cAI_ControllerGoto* self, uint8_t slot);
// @abi 0x004472C0 void(ecx)
void cAI_ControllerGoto_CommandGoto_004472C0(cAI_ControllerGoto* self);
// @abi 0x00447440 void(ecx,s0)
void cAI_ControllerGoto_CommandGotoVsEntity_00447440(cAI_ControllerGoto* self, int32_t targetId);
// @abi 0x00447610 al(ecx,s0:b,s1:b)
bool cAI_ControllerGoto_IsAtDestination_00447610(cAI_ControllerGoto* self, uint8_t slot, uint8_t atNode);
// @abi 0x0044F300 eax(ecx,s0:b)
void* cAI_ControllerSearch_GetAnimStarted_0044F300(void* self, uint8_t slot);
// @abi 0x00449D70 void(ecx,s0:b)
void cAI_ControllerGuard_ClearSpeech_00449D70(cAI_ControllerGuard* self, uint8_t slot);
// @abi 0x004103D0 void(ecx,s0:b)
void cAI_ControllerGuard_StartSpeechTimer_004103D0(cAI_ControllerGuard* self, uint8_t slot);
// @abi 0x007BF060 void(ecx,s0:b)
void cAI_ControllerGuard_SetSpeechTimerNow_007BF060(cAI_ControllerGuard* self, uint8_t slot);
// @abi 0x00456F80 void(ecx,s0:b,s1)
void cAI_ControllerGuard_SetSubState_00456F80(void* self, uint8_t slot, word_t subState);
// @abi 0x004228BD void(ecx)
void cAI_ControllerIdle_ClearSpeechDef_004228BD(cAI_ControllerIdle* self);
// @abi 0x00419AF0 void(ecx,s0:b)
void cAI_ControllerIdle_StartSpeechTimer_00419AF0(cAI_ControllerIdle* self, uint8_t slot);
// @abi 0x007C0010 eax(ecx,s0:b)
int32_t cAI_ControllerIdle_CheckSpeechTimer_007C0010(cAI_ControllerIdle* self, uint8_t slot);
// @abi 0x007BFF90 void(ecx,s0:b)
void cAI_ControllerIdle_SetSpeechTimerNow_007BFF90(cAI_ControllerIdle* self, uint8_t slot);
// @abi 0x007C0E00 void(ecx,s0)
void cAI_ControllerIdle_MarkNodeRecentlyUsed_007C0E00(cAI_ControllerIdle* self, void* node);
// @abi 0x0044C360 void(ecx,s0)
void cAI_ControllerIdle_RemoveCandidateNode_0044C360(cAI_ControllerIdle* self, GraphNode_t* node);
// @abi 0x0044B400 void(ecx,s0:b,s1)
void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t slot, word_t subState);
// @abi 0x0044B810 void(ecx,s0:b,s1)
void cAI_ControllerIdle_SetNode_0044B810(cAI_ControllerIdle* self, uint8_t slot, GraphNode_t* node);
}

namespace {
enum {
    PLAYER_ID = 2,
    MAX_ENEMIES = 32,

    // AIControllerSlot_t::status
    STATUS_PENDING = 1,
    STATUS_RUNNING = 2,
    STATUS_FAILED = 3,
    STATUS_SUCCEEDED = 4,

    // AICombatSlot_t::state
    COMBAT_HOLD_WITH_GUN = 0x0B,
    COMBAT_CIRCLE_NEAR = 0x10,
    COMBAT_CIRCLE_FAR = 0x11,

    REACTION_NONE = 7,
    REACTION_WALKING = 4,  // (?)

    COMMAND_GOTO_NODE = 5,
    COMMAND_PLAY_ANIM = 0x0E,

    // Speech definitions of type SPEECH_ONLY are said without an idle animation.
    SPEECH_ONLY = 0x13,
    PHRASE_NONE = 0x45,
    PHRASE_37 = 0x37,

    CONTACT_FLAG_4 = 4,
};
const float EPSILON = 1e-5f;

int32_t CurrentId(const aAI_Controller* self) { return self->ids[self->currentSlot]; }

uint32_t BodyFlags(const CAutoPed* ped) { return ((const CPedPerception_t*)ped->perception)->bodyFlags; }

uint8_t* FrameOf(const CAutoPed* ped) { return AT(uint8_t*, ped->clump, 0x0); }

// Null if the entity has no ped.
const Vec4* PositionOf(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? &AT(const Vec4, FrameOf(ped), 0x70) : nullptr;
}

void Normalize(Vec4* v)
{
    Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

void NormalizeUnlessZero(Vec4* v)
{
    if (!(fabs(v->x) <= EPSILON && fabs(v->y) <= EPSILON && fabs(v->z) <= EPSILON)) {
        Normalize(v);
    }
}

// Asks the leader's memory whether bit 2 of what it knows about the enemy is set.
uint32_t LeaderContactFlag(int32_t leaderId, int32_t enemyId)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return 0;
    }
    uint32_t flag = (info->flags & CONTACT_FLAG_4) != 0;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    return flag;
}

// Says the phrase without an animation and remembers the task.
void SayPhraseOnly(aAI_Controller* self, int32_t entityId, int32_t phrase)
{
    const AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity) {
        cAI_BanterManager_t_AddPosition_0042D490(g_AiBanterManager_006E5DC0, PositionOf(entity));
    }
    int32_t animPurpose = phrase == PHRASE_37 ? 0x11 : 0x22;
    int32_t taskId = aAI_Controller_SpeakTracked_007B92C0(self, entityId, animPurpose, phrase);
    aAI_Controller_SetPendingTaskId_0043B6F0(self, self->currentSlot, taskId);
}

// Restarts the phase of the outer combat zone with a random length in seconds.
void StartZone6Phase(aAI_ControllerCombat* self, int32_t phase, int32_t minSeconds, int32_t maxSeconds)
{
    int32_t seconds = RandomIntInRange_0057DBB0(minSeconds, maxSeconds);
    self->combatSlots[self->currentSlot].zone6Timer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    self->combatSlots[self->currentSlot].zone6Phase = phase;
    self->combatSlots[self->currentSlot].zone6Count = 0;
}

bool Zone6TimerPassed(aAI_ControllerCombat* self)
{
    return cGEN_Timer_t_HasPassed_00569AB0(self->combatSlots[self->currentSlot].zone6Timer) != 0;
}

// Makes the member stand with its gun; it speaks on the phase's first update.
void HoldInZone6(cAI_ControllerCombatMelee* self, int32_t entityId)
{
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) != COMBAT_HOLD_WITH_GUN) {
        cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(self, self->currentSlot);
        cAI_ControllerCombatMelee_CommandHoldWithGun_00444AA0(self);
    }
    if (self->combatSlots[self->currentSlot].zone6Count == 1) {
        aAI_Controller_Speak_007B91B0(self, entityId, 0x17, 0x17);
    }
}

void CircleInZone6(cAI_ControllerCombatMelee* self, bool closeIn)
{
    word_t state = closeIn ? COMBAT_CIRCLE_NEAR : COMBAT_CIRCLE_FAR;
    if (aAI_ControllerCombat_GetCombatState_0043DDD0(self, self->currentSlot) != state) {
        cAI_ControllerCombatMelee_ReleaseAttackPlace_007BCA00(self, self->currentSlot);
        cAI_ControllerCombatMelee_CommandCircleTarget_00444CD0(self, closeIn);
    }
}
}  // namespace

// ---------------------------------------------------------------- combat

// Staggers the slot's speech timers so that the members do not all talk at once, says a taunt that
// is due, and reports once per slot when the member is in act 7 against a target.
// @fn 0x007BB890 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_InitCombatTimers_007BB890(aAI_ControllerCombat* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    bool noBodyFlags = !ped || (BodyFlags(ped) & 0x600) == 0;
    int32_t hasAct7 = CAutoPed_HasActiveAct_0051E770(ped, 7);  // the original asks even without a ped

    bool resetTimerB = noBodyFlags || !hasAct7;
    bool resetTimerA = noBodyFlags || hasAct7;
    bool resetTaunt = true;
    if (aAI_ControllerCombat_IsTargetBusy_007BAAA0(self)) {
        resetTimerB = true;
        resetTimerA = true;
        resetTaunt = false;
    }

    AICombatSlot_t* combatSlot = &self->combatSlots[slot];
    cGEN_Timer_t timer;
    if (resetTimerB) {
        cGEN_Timer_t_Ctor_00569A90(&timer);
        uint32_t delay = (uint32_t)Random_00401000() % 2001 + 1000;
        combatSlot->speechTimerB = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    if (resetTimerA) {
        cGEN_Timer_t_Ctor_00569A90(&timer);
        uint32_t delay = (uint32_t)Random_00401000() % 4001 + 4000;
        combatSlot->speechTimerA = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    if (resetTaunt) {
        cGEN_Timer_t_Ctor_00569A90(&timer);
        uint32_t delay = (uint32_t)Random_00401000() % 4001 + 4000;
        combatSlot->tauntTimer = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
        delay = (uint32_t)Random_00401000() % 7001 + 3000;
        AT(uint32_t, combatSlot, 0x30) = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }

    if (aAI_ControllerCombat_ConsumeTimer2C_007BAAD0(self, slot)) {
        aAI_ControllerCombat_SpeakTaunt_007BB190(self, slot);
    }

    if (!hasAct7 || !ped) {
        return;
    }
    const CAutoPed* target = g_AiPeds_006E5A70[self->targetId];
    if (!target || (BodyFlags(target) & 0x80000000u)) {
        return;
    }
    if (aAI_ControllerCombat_GetSlotValue1C_0043DFD0(self, slot) == 0) {
        aAI_ControllerCombat_SetSlotValue1C_0043DFB0(self, slot, 1);
        aAI_Controller_Speak_007B91B0(self, entityId, 0x22, 0x28);
        cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 0x0C, ped, self->targetId);
    }
}

// @fn 0x004430D0 void(ecx,s0)
extern "C" void cAI_ControllerCombatBlind_OnCommandAborted_004430D0(aAI_ControllerCombat* self, word_t slot)
{
    aAI_ControllerCombat_EndCombatCommand_00441EC0(self, slot, STATUS_PENDING);
}

// @fn 0x004446F0 void(ecx,s0)
extern "C" void aAI_ControllerCombat_OnCommandFailed_004446F0(aAI_ControllerCombat* self, word_t slot)
{
    aAI_ControllerCombat_EndCombatCommand_00441EC0(self, slot, STATUS_FAILED);
}

// @fn 0x00444700 void(ecx,s0)
extern "C" void aAI_ControllerCombat_OnCommandSucceeded_00444700(aAI_ControllerCombat* self, word_t slot)
{
    aAI_ControllerCombat_EndCombatCommand_00441EC0(self, slot, STATUS_SUCCEEDED);
}

// Range zone 6 of the melee controller: the member goes round four timed phases, circling close,
// standing with its gun, circling far away and standing again.
// @fn 0x00444DF0 void(ecx)
extern "C" void cAI_ControllerCombatMelee_UpdateZone6_00444DF0(cAI_ControllerCombatMelee* self)
{
    aAI_ControllerCombat_SetRangeZone_0043DDF0(self, self->currentSlot, 6);
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);

    if (self->combatSlots[self->currentSlot].zone6Timer == 0) {
        int32_t seconds = RandomIntInRange_0057DBB0(5, 10);
        self->combatSlots[self->currentSlot].zone6Timer = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
        self->combatSlots[self->currentSlot].zone6Phase = 0;
    }

    int32_t entityId = CurrentId(self);
    self->combatSlots[self->currentSlot].zone6Count++;
    switch (self->combatSlots[self->currentSlot].zone6Phase) {
    case 0:
        if (Zone6TimerPassed(self)) {
            StartZone6Phase(self, 1, 2, 10);
        }
        CircleInZone6(self, true);
        break;
    case 1:
        if (Zone6TimerPassed(self)) {
            StartZone6Phase(self, 2, 5, 15);
        }
        HoldInZone6(self, entityId);
        break;
    case 2:
        if (Zone6TimerPassed(self)) {
            StartZone6Phase(self, 3, 2, 10);
        }
        CircleInZone6(self, false);
        break;
    case 3:
        if (Zone6TimerPassed(self)) {
            StartZone6Phase(self, 0, 2, 5);
        }
        HoldInZone6(self, entityId);
        break;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---------------------------------------------------------------- follow through

// Handles a slot whose command failed; returns whether it had. A failed run to the goal turns into
// a search. Otherwise the coordinator is told once the member's reaction is over.
// @fn 0x007BDFB0 eax(ecx)
extern "C" int32_t cAI_ControllerFollowThrough_UpdateOnFailed_007BDFB0(cAI_ControllerFollowThrough* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != STATUS_FAILED) {
        return 0;
    }

    uint8_t slot = self->currentSlot;
    int32_t state = cAI_ControllerGotoGunfire_GetState_00422891(self, slot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, 4);
    if (state == 0) {
        if (g_SearchListsBuilt_006E7AB4) {
            cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, 4);
            cAI_ControllerFollowThrough_CommandSearchPoint_00446930(self);
            return 1;
        }
        if (!g_LeadSearchGiven_006E7AB8) {
            aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_PENDING);
            return 1;
        }
    }

    if (aAI_Controller_HasReactionTask_0043B7E0(self, self->currentSlot)
        && !aAI_Controller_ConsumeReactionDone_00451540(self, self->currentSlot)) {
        const AIEntity_t* entity = g_AiEntities_006E5B74[CurrentId(self)];
        if (!entity || entity->gestureActive) {
            // Still reacting: try again in the next update.
            cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, state);
            return 1;
        }
        aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
        aAI_Controller_ClearReactionTaskId_0043B7C0(self, self->currentSlot);
    }
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
    return 1;
}

// ---------------------------------------------------------------- goto

// Sends the current member on its way. With avoidEnemies set it first looks for an enemy of its
// leader to watch on the way, and leaves the command alone while the one it watches is still seen.
// @fn 0x00447950 void(ecx,s0)
extern "C" void cAI_ControllerGoto_ChooseGotoCommand_00447950(cAI_ControllerGoto* self, word_t onlyWhenMoving)
{
    if (onlyWhenMoving) {
        int32_t state = cAI_ControllerGoto_GetState_00446FF0(self, self->currentSlot);
        if (state < 0 || state > 3) {
            return;
        }
    }

    AIEntity_t* entity = g_AiEntities_006E5B74[CurrentId(self)];
    int32_t leaderId = 0;
    int32_t enemyIds[MAX_ENEMIES];
    uint8_t numEnemies = 0;
    if (self->avoidEnemies) {
        leaderId = AT(int32_t, self->pack, 0x10);
        if (leaderId) {
            numEnemies = cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                                        enemyIds);
        }
    }
    if (numEnemies == 0) {
        if (cAI_ControllerGoto_GetTargetEntityId_00447070(self, self->currentSlot)) {
            cAI_ControllerGoto_CommandGoto_004472C0(self);
        }
        return;
    }

    // Is the enemy it already watches still worth watching?
    int8_t watchedIndex = -1;
    uint32_t keepWatched = 0;
    int32_t watchedId = cAI_ControllerGoto_GetTargetEntityId_00447070(self, self->currentSlot);
    if (watchedId) {
        for (uint8_t i = 0; i < numEnemies; i++) {
            if (enemyIds[i] != watchedId) {
                continue;
            }
            watchedIndex = (int8_t)i;
            uint32_t level = (uint32_t)AIEntity_t_GetSightLevel_00420CD0(entity, watchedId);
            if (level >= 2 && level <= 4) {
                return;
            }
            if (level <= 1) {
                keepWatched = 1;
            } else if (level == 9 || !keepWatched) {
                keepWatched = LeaderContactFlag(leaderId, watchedId);
            }
        }
    }

    // Look for another: the highest sight level from 2 to 4, else one that only the leader knows of.
    // An enemy taken from the leader's memory counts as level 9, so a seen one never replaces it.
    uint32_t found = 0;
    uint8_t bestIndex = 0xFF;
    int32_t bestLevel = 9;
    for (uint8_t i = 0; i < numEnemies; i++) {
        if (i == watchedIndex) {
            continue;
        }
        int32_t level = AIEntity_t_GetSightLevel_00420CD0(entity, enemyIds[i]);
        if (level >= 2 && level <= 4) {
            found = 1;
            if (bestIndex == 0xFF || level > bestLevel) {
                bestLevel = level;
                bestIndex = i;
            }
        } else if (!found) {
            found = LeaderContactFlag(leaderId, enemyIds[i]);
            bestLevel = 9;
            bestIndex = i;  // also when the leader's memory did not have it
        }
    }

    if (found) {
        int32_t enemyId = enemyIds[(int8_t)bestIndex];
        cAI_ControllerGoto_CommandGotoVsEntity_00447440(self, enemyId);
        cAI_ControllerGoto_SetTargetEntityId_00447050(self, self->currentSlot, enemyId);
    } else if (!keepWatched && cAI_ControllerGoto_GetTargetEntityId_00447070(self, self->currentSlot)) {
        cAI_ControllerGoto_CommandGoto_004472C0(self);
        cAI_ControllerGoto_SetTargetEntityId_00447050(self, self->currentSlot, 0);
    }
}

// Turns a member that has arrived away from the player and to one side: 45 degrees left or right of
// the direction straight away from him, whichever is nearer to where it faces.
// @fn 0x00447E20 void(ecx,s0,s1)
extern "C" void cAI_ControllerGoto_TurnAtDestination_00447E20(cAI_ControllerGoto* self, word_t slot, word_t atNode)
{
    int32_t entityId = self->ids[(uint8_t)slot];
    if (!cAI_ControllerGoto_IsAtDestination_00447610(self, (uint8_t)slot, (uint8_t)atNode)) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if ((ped->classFlags & 0xF) != 0xF) {
        return;
    }

    const CAutoPed* player = g_AiPeds_006E5A70[PLAYER_ID];
    Vec4 toPlayer = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPlayer, FrameOf(player) + 0x70, FrameOf(ped) + 0x70);
    Vec4 away = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&away, &toPlayer);

    Vec4* direction = &AT(Vec4, self, 0x6F0);  // turnDirection and its fourth float
    *direction = away;
    direction->y = 0.0f;
    if (!Vec3IsZero_0041A300(direction)) {
        Normalize(direction);
    }

    Vec4 sideA = {-direction->z, 0.0f, direction->x, 0.0f};
    Vec4 sideB = {direction->z, 0.0f, -direction->x, 0.0f};
    Vec3_Add_0060D800(&sideA, &sideA, direction);
    Vec3_Add_0060D800(&sideB, &sideB, direction);
    NormalizeUnlessZero(&sideA);
    NormalizeUnlessZero(&sideB);
    Vec4 facing = AT(Vec4, FrameOf(ped), 0x60);
    NormalizeUnlessZero(&facing);

    float angleA = AngleBetweenVectorsDeg_00422760(&facing, &sideA);
    float angleB = AngleBetweenVectorsDeg_00422760(&facing, &sideB);
    *direction = angleB < angleA ? sideB : sideA;

    AIEntity_t_SetHeading_00422B80(g_AiEntities_006E5B74[entityId], direction, 0);
    if (fabs(AngleBetweenVectorsDeg_00422760(direction, &facing)) > 20.0f) {
        CPed_SetForcedStandAnim_004F9420(ped, 1, 0x0B);
    }
}

// Shared with cAI_ControllerFollowThrough.
// @fn 0x00448A60 void(ecx,s0)
extern "C" void cAI_ControllerGotoGunfire_OnCommandFailed_00448A60(aAI_Controller* self, word_t slot)
{
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_FAILED);
}

// ---------------------------------------------------------------- idle speech

// Plays the idle animation of the slot's speech definition, with a phrase if the speech timer has
// run out or else half of the time. Definitions of type 0x13 are only a phrase.
// @fn 0x007BF190 void(ecx,s0)
extern "C" void cAI_ControllerGuard_SayIdleSpeech_007BF190(cAI_ControllerGuard* self, int32_t timerExpired)
{
    uint8_t slot = self->currentSlot;
    const void* speech = cAI_ControllerSearch_GetAnimStarted_0044F300(self, slot);  // same place in both slots
    int32_t entityId = self->ids[slot];
    int32_t type = AT(const int32_t, speech, 4);
    int32_t phrase = PHRASE_NONE;

    if (type == SPEECH_ONLY) {
        if (!cAI_BanterManager_t_ChooseIdleComms_007B2840(g_AiBanterManager_006E5DC0, entityId, &phrase)) {
            cAI_ControllerGuard_ClearSpeech_00449D70(self, self->currentSlot);
            return;
        }
        SayPhraseOnly(self, entityId, phrase);
        cAI_ControllerGuard_StartSpeechTimer_004103D0(self, self->currentSlot);
        return;
    }

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_PLAY_ANIM);
    bool wantsToSpeak = timerExpired || (uint32_t)Random_00401000() % 100 < 50;
    bool speaks = false;
    if (wantsToSpeak) {
        if (cAI_BanterManager_t_ChooseIdleComms_007B2840(g_AiBanterManager_006E5DC0, entityId, &phrase)) {
            speaks = true;
            cAI_ControllerGuard_StartSpeechTimer_004103D0(self, self->currentSlot);
            AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
            if (entity) {
                speaks = GetLinkedField1A0_0040224C(entity) != 0;
            }
        } else if (timerExpired) {
            cAI_ControllerGuard_SetSpeechTimerNow_007BF060(self, self->currentSlot);
        }
    }

    AITaskParams_t_SetAnimPurpose_00427840(command, type);
    AITaskParams_t_SetAnimWaitMode_004278B0(command, 1);
    AITaskParams_t_SetDuration_00427C80(command, (uint16_t)Random4To7_0043BCE0(speech));
    if (speaks) {
        AITaskParams_t_SetPhrase_0044895C(command, phrase);
        const AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (entity) {
            cAI_BanterManager_t_AddPosition_0042D490(g_AiBanterManager_006E5DC0, PositionOf(entity));
        }
    }
    int32_t taskId = SendTrackedMessage_007BC170(entityId, command, 0);
    aAI_Controller_SetPendingTaskId_0043B6F0(self, self->currentSlot, taskId);
}

// The same for the idle controller, which has one speech definition for all its members. It speaks
// when phrase 0x37 comes up, when the speech timer has run out, or by the entity's script percentage.
// @fn 0x007C09E0 void(ecx)
extern "C" void cAI_ControllerIdle_SayIdleSpeech_007C09E0(cAI_ControllerIdle* self)
{
    int32_t type = self->speechType;
    int32_t entityId = CurrentId(self);
    int32_t phrase = PHRASE_NONE;

    if (type == SPEECH_ONLY) {
        if (!cAI_BanterManager_t_ChooseIdleComms_007B2840(g_AiBanterManager_006E5DC0, entityId, &phrase)) {
            cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
            return;
        }
        SayPhraseOnly(self, entityId, phrase);
        cAI_ControllerIdle_StartSpeechTimer_00419AF0(self, self->currentSlot);
        return;
    }

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        cAI_ControllerIdle_ClearSpeechDef_004228BD(self);
        return;
    }

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_PLAY_ANIM);
    bool speaks = false;
    if (GetLinkedField1A0_0040224C(entity)) {
        bool hasPhrase =
            cAI_BanterManager_t_ChooseIdleComms_007B2840(g_AiBanterManager_006E5DC0, entityId, &phrase) != 0;
        bool timerExpired = cAI_ControllerIdle_CheckSpeechTimer_007C0010(self, self->currentSlot) != 0;
        if (hasPhrase) {
            speaks = phrase == PHRASE_37 || timerExpired
                  || (uint32_t)Random_00401000() % 100 < entity->scriptPercent;
        }
        if (speaks) {
            cAI_ControllerIdle_StartSpeechTimer_00419AF0(self, self->currentSlot);
        } else if (timerExpired) {
            cAI_ControllerIdle_SetSpeechTimerNow_007BFF90(self, self->currentSlot);
        }
    }

    AITaskParams_t_SetAnimPurpose_00427840(command, type);
    AITaskParams_t_SetAnimWaitMode_004278B0(command, 1);
    AITaskParams_t_SetDuration_00427C80(command, (uint16_t)Random4To7_0043BCE0(&AT(uint8_t, self, 0x8DC)));
    if (speaks) {
        AITaskParams_t_SetPhrase_0044895C(command, phrase);
        cAI_BanterManager_t_AddPosition_0042D490(g_AiBanterManager_006E5DC0, PositionOf(entity));
    }
    int32_t taskId = SendTrackedMessage_007BC170(entityId, command, 1);
    aAI_Controller_SetPendingTaskId_0043B6F0(self, self->currentSlot, taskId);
}

// ---------------------------------------------------------------- walking to a node

// The node is used up and the slot is done: either it needs no visit or the member is already there.
static void FinishPatrolNode(cAI_ControllerIdle* self, GraphNode_t* node)
{
    cAI_ControllerIdle_MarkNodeRecentlyUsed_007C0E00(self, node);
    cAI_ControllerIdle_RemoveCandidateNode_0044C360(self, node);
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_SUCCEEDED);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, 6);
}

// Sends the current member to the patrol node, or to the first node on the path there.
// @fn 0x0044D4E0 void(ecx,s0)
extern "C" void cAI_ControllerIdle_StartPatrolToNode_0044D4E0(cAI_ControllerIdle* self, GraphNode_t* node)
{
    int32_t entityId = CurrentId(self);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!AIEntity_t_IsUnvisitedAreaNode_00421050(entity, node)) {
        FinishPatrolNode(self, node);
        return;
    }

    GraphNode_t* currentNode = AIEntity_t_GetCurrentNode_004204B0(entity);
    GraphNode_t* pathNode = aAI_Controller_FindPathNode_0043D5B0(self, self->currentSlot, node, currentNode);
    float radius = 0.4f;
    if (pathNode == node && GraphNode_t_IsDark_0041A3D0(node)) {
        radius = 2.5f;
    }
    if (!aAI_Controller_IsEntityBeyondRadius_0043CE20(self, self->currentSlot, pathNode, radius)) {
        FinishPatrolNode(self, node);
        return;
    }

    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, 4);

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_GOTO_NODE);
    SetupCommand_0043BB20(command, 0x10, 2, 2, 0, 0);
    AITaskParams_t_SetNode_004272B0(command, pathNode);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    AITaskParams_t_SetRadius_00427DB0(command, radius);
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(entity, 0x20);

    cAI_ControllerIdle_SetNode_0044B810(self, self->currentSlot, node);
    cAI_ControllerIdle_MarkNodeRecentlyUsed_007C0E00(self, node);
    cAI_ControllerIdle_RemoveCandidateNode_0044C360(self, node);
    aAI_Controller_StartSlotTimer1C_004BDFD0(self, self->currentSlot);
    aAI_Controller_SetSlotValue20_0043B920(self, self->currentSlot, 0);

    aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
    self->reactionType = REACTION_NONE;
    aAI_Controller_SetReactionType_0043B520(self, REACTION_WALKING);
    aAI_Controller_StartReaction_0043C220(self, self->currentSlot);
}

// Shared by four controller classes.
// @fn 0x0044EFD0 void(ecx,s0)
extern "C" void cAI_ControllerSearch_OnTaskSucceeded_0044EFD0(aAI_Controller* self, word_t slot)
{
    aAI_Controller_EndSlotCommand_004926C0(self, (uint8_t)slot, STATUS_SUCCEEDED);
}

// Sends the current member towards the node to search, or to a dark node near it. If the member is
// already there the coordinator is told instead.
// @fn 0x0044F500 void(ecx,s0,s1)
extern "C" void cAI_ControllerSearch_StartGotoNextNode_0044F500(cAI_ControllerSearch* self, word_t startReaction,
                                                                int32_t useDarkNode)
{
    int32_t entityId = CurrentId(self);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    GraphNode_t* currentNode = AIEntity_t_GetCurrentNode_004204B0(entity);

    GraphNode_t* goal = (GraphNode_t*)self->node;
    GraphNode_t* pathNode;
    float radius;
    if (useDarkNode) {
        pathNode = aAI_Controller_FindDarkNode_0043DA50(self, self->currentSlot, goal, currentNode);
        radius = 1.0f;
    } else {
        pathNode = aAI_Controller_FindPathNode_0043D5B0(self, self->currentSlot, goal, currentNode);
        goal = (GraphNode_t*)self->node;
        radius = 0.4f;
        if (pathNode == goal && GraphNode_t_IsDark_0041A3D0(goal)) {
            radius = 3.0f;
        }
    }
    if (!aAI_Controller_IsEntityBeyondRadius_0043CE20(self, self->currentSlot, pathNode, radius)) {
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        return;
    }

    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, STATUS_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, 2);  // same place in both slots

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_GOTO_NODE);
    SetupCommand_0043BB20(command, 0x10, 2, 2, 0, 0);
    AITaskParams_t_SetNode_004272B0(command, pathNode);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->run);
    AITaskParams_t_SetRadius_00427DB0(command, radius);
    if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot)) {
        AITaskParams_t_SetRadius_00427DB0(command, 4.0f);
    }
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(entity, self->value680 ? 0x21 : 0x20);

    aAI_Controller_StartSlotTimer1C_004BDFD0(self, self->currentSlot);
    aAI_Controller_SetSlotValue20_0043B920(self, self->currentSlot, 0);
    if (startReaction) {
        aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
        self->reactionType = REACTION_NONE;
        Sub_004226A0(entity, useDarkNode);
        aAI_Controller_SetReactionType_0043B520(self, REACTION_WALKING);
        aAI_Controller_StartReaction_0043C220(self, self->currentSlot);
    }
}
