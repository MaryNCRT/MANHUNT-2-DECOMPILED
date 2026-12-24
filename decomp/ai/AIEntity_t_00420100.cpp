// The per frame update of all AI entities, and what one entity does in it: following whether it is
// incapacitated, noticing enemies right next to it, looking at a target, and its cries of pain.
// Also which speech an entity may use, and the spoken look hints of the player.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/cAI_EntityPlayer.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    PLAYER_ID = 2,
    MAX_ENEMY_IDS = 32,
    LEVEL_NONE = 9,  // sight levels: nothing noticed
    CLASS_PLAYER = 0x20F,
    ACT_EVADE = 7,
    GAME_STATE_PLAYING = 1,

    // AITaskParams_t::type
    COMMAND_PLAY_ANIM = 0x0E,
    COMMAND_CONTACT = 0x14,

    ANIM_PURPOSE_NONE = 0x22,
    PHRASE_21 = 0x21,
    PHRASE_NONE = 0x45,

    // AISpeechRequest_t::priority
    PRIORITY_06 = 0x06,
    PRIORITY_PAIN = 0x0D,
    PRIORITY_0E = 0x0E,

    // CPed::pedFlags
    PED_FLAG_10 = 0x10,
    PED_FLAG_400000 = 0x400000,
    // CEntity::flags
    ENTITY_FLAG_800 = 0x800,
    // CAutoPed::autoPedFlags
    AUTO_PED_FLAG_2 = 0x02,
    AUTO_PED_FLAGS_18 = 0x18,

    // AIEntity_t::debugState
    DEBUG_STATE_LOOK_AT = 0x42,
    DEBUG_STATE_DEATH_ANIM_OVER = 0x44,
    DEBUG_STATE_INACTIVE = 0x45,
    DEBUG_STATE_INCAPACITATED = 0x46,
    DEBUG_STATE_TRANQUILISED = 0x47,
};

// First word of CPedPerception_t.
static const uint32_t BODY_FLAG_2 = 0x2;
static const uint32_t BODY_FLAGS_600 = 0x600;
static const uint32_t BODY_FLAG_400000 = 0x400000;
static const uint32_t BODY_FLAG_80000000 = 0x80000000;

// What happened to a ped since the last frame (AIEntity_t_TakePedEvents).
enum PedEvents {
    PED_EVENT_01 = 0x001,
    PED_EVENT_02 = 0x002,
    PED_EVENT_04 = 0x004,
    PED_EVENT_08 = 0x008,
    PED_EVENT_10 = 0x010,
    PED_EVENT_KILLED = 0x020,
    PED_EVENT_40 = 0x040,
    PED_EVENT_80 = 0x080,
    PED_EVENT_100 = 0x100,
};

// AISpeechRequest_t::speechType
enum {
    SPEECH_LOW_HEALTH_PAIN = 0x11,
    SPEECH_16 = 0x16,
    SPEECH_17 = 0x17,
    SPEECH_18 = 0x18,
    SPEECH_19 = 0x19,
    SPEECH_1A = 0x1A,
    SPEECH_DEATH = 0x1B,
    SPEECH_1D = 0x1D,
    SPEECH_1E = 0x1E,
    SPEECH_22 = 0x22,
    SPEECH_SILENT_DEATH = 0x28,  // queues nothing
    SPEECH_NONE = 0x29,
};

// Sounds of cAI_SoundManager_t.
enum {
    SOUND_PAIN = 0x0C,
    SOUND_EXECUTION_OTHER = 0x0D,
    SOUND_EXECUTION_GROUP_B = 0x0E,  // also the pain of a tranquilised entity
    SOUND_EXECUTION_GROUP_A = 0x0F,
};

// The time hint counter's values that have a line.
enum {
    LOOK_HINT_NONE = 0,
    LOOK_HINT_FIRST = 1,
    LOOK_HINT_SECOND = 4,
    LOOK_HINT_THIRD = 5,
    DIRECTOR_SPEECH_LOOK_HINTS = 10,  // three lines for each of three hint sets
};

static const float EYE_HEIGHT = 1.5f;

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];
extern AIEntity_t* g_AiEntities_006E5B74[];
extern uint32_t g_AiFrameCounter_0075F71C;
extern int32_t g_GameState_006D3834;
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern cAI_Manager_t g_AiManager_006E5F78;
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern cDMAudio g_DMAudio_00696ED8;
extern bool g_Unknown_00696EE8;  // no hints are spoken while it is set

// ---- Called functions ----

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* other);
// @abi 0x00416420 eax(s0,s1,s2:b)
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
// @abi 0x0041FB00 eax(s0,s1,s2)
int32_t IsPositionHiddenOrOutOfRange_0041FB00(const Vec4* position, const Vec4* viewer, float range);
// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AA0 eax()
word_t cGEN_Timer_t_GetTime_00569AA0();
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// Negative values name a preset length (00569AE0).
// @abi 0x00569B70 eax(s0)
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t preset);

// @abi 0x0041F840 void(ecx)
void AIEntityManager_t_OnPlayerAreaChange_0041F840(AIEntityManager_t* self);
// @abi 0x00431D80 void(ecx,s0)
void cAI_Manager_t_UpdateNearestThreatPosition_00431D80(cAI_Manager_t* self, const Vec4* position);
// @abi 0x004344F0 void(ecx)
void cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(cAI_Manager_t* self);
// @abi 0x00434950 eax(ecx,s0,s1)
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
// @abi 0x007B5560 al(ecx,s0,s1)
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* ids);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
// @abi 0x0045F600 void(ecx,s0)
void cAI_UniqueIdManager_t_ReportFinished_0045F600(void* self, int32_t id);
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
// @abi 0x007B8780 void(ecx,s0)
void cAI_PerformManager_t_QueueComms_007B8780(AIPerform_t* self, AISpeechRequest_t* request);
// @abi 0x004395E0 void(ecx)
void cAI_PerformManager_t_Update_004395E0(AIPerform_t* self);
// @abi 0x007CC4E0 eax(ecx,s0,s1)
int32_t AiSenses_t_Update_007CC4E0(AISenses_t* self, int32_t reactOnly, word_t evenIfDeaf);
// @abi 0x007CAC40 void(ecx)
void cAI_Pack_UpdateSubpacks_007CAC40(cAI_Pack* self);

// @abi 0x0046002C eax(ecx)
word_t AIEntity_t_GetHandleIdentifier_0046002C(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec4* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x00420570 eax(ecx)
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x00420590 void(ecx,s0)
void AIEntity_t_SetPedFlag10_00420590(AIEntity_t* self, int32_t set);
// @abi 0x004207B0 void(ecx,s0)
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
// @abi 0x00420810 eax(ecx)
int32_t AIEntity_t_IsAlertState1_00420810(AIEntity_t* self);
// @abi 0x004208E0 eax(ecx)
int32_t AIEntity_t_IsCrouching_004208E0(AIEntity_t* self);
// @abi 0x00420990 void(ecx)
void AIEntity_t_StopAllPerforming_00420990(AIEntity_t* self);
// @abi 0x00420A90 void(ecx,s0)
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
// @abi 0x00420C40 void(ecx,s0,s1)
void AIEntity_t_SetMemberAvailable_00420C40(AIEntity_t* self, int32_t memberId, int32_t available);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00420D20 st0(ecx)
float AIEntity_t_GetSightDistance_00420D20(AIEntity_t* self);
// @abi 0x00420D30 void(ecx,s0)
void AIEntity_t_DisableSightFor_00420D30(AIEntity_t* self, int32_t seconds);
// @abi 0x00420D40 void(ecx,s0,s1:b)
void AIEntity_t_DisableHearingFor_00420D40(AIEntity_t* self, int32_t seconds, uint8_t deafFlag);
// @abi 0x00420D50 eax(ecx,s0:b)
int32_t AIEntity_t_IsDeaf_00420D50(AIEntity_t* self, bool checkFlag);
// @abi 0x00421130 void(ecx,s0)
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
// @abi 0x00421150 eax(ecx)
int32_t AIEntity_t_IsInIdleState_00421150(AIEntity_t* self);
// @abi 0x00421170 eax(ecx)
word_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self);
// @abi 0x00421500 void(ecx)
void AIEntity_t_UpdateAimAnim_00421500(AIEntity_t* self);
// @abi 0x00421680 void(ecx)
void AIEntity_t_UpdateExecutionCountdown_00421680(AIEntity_t* self);
// @abi 0x00421990 void(ecx,s0)
void AIEntity_t_AddSpeechRequest_00421990(AIEntity_t* self, AISpeechRequest_t* request);
// @abi 0x00421B00 void(ecx)
void AIEntity_t_EndTranqReaction_00421B00(AIEntity_t* self);
// @abi 0x00421B60 void(ecx)
void AIEntity_t_ResetProximity_00421B60(AIEntity_t* self);
// @abi 0x00421B90 eax(ecx)
word_t AIEntity_t_TakePedEvents_00421B90(AIEntity_t* self);
// @abi 0x00421C10 eax(ecx)
int32_t AIEntity_t_IsIdleOrInactive_00421C10(AIEntity_t* self);
// @abi 0x00421F30 eax(ecx,s0)
int32_t AIEntity_t_IsEnemyVisible_00421F30(AIEntity_t* self, int32_t enemyId);
// @abi 0x004225A0 void(ecx)
void AIEntity_t_StopLookAt_004225A0(AIEntity_t* self);
// @abi 0x00423A00 void(ecx)
void AIEntity_t_UpdateLitVisibility_00423A00(AIEntity_t* self);
// @abi 0x00423B30 void(ecx)
void AIEntity_t_UpdateIdleAim_00423B30(AIEntity_t* self);
// @abi 0x00423BD0 void(ecx)
void AIEntity_t_UpdateWeaponPose_00423BD0(AIEntity_t* self);
// @abi 0x00423C70 eax(ecx,s0)
int32_t AIEntity_t_ShouldReactToEnemy_00423C70(AIEntity_t* self, int32_t enemyId);
// @abi 0x00423DA0 eax(ecx)
int32_t AIEntity_t_HasStayedInPlace_00423DA0(AIEntity_t* self);
// @abi 0x00425050 eax(ecx)
int32_t AIEntity_t_StartTranqReaction_00425050(AIEntity_t* self);
// @abi 0x00425180 eax(ecx)
int32_t AIEntity_t_TryWarpHome_00425180(AIEntity_t* self);
// @abi 0x00425210 void(ecx)
void AIEntity_t_UpdateDelayedReaction_00425210(AIEntity_t* self);
// @abi 0x00425320 void(ecx)
void AIEntity_t_DetectNearbyEnemy_00425320(AIEntity_t* self);
// @abi 0x004256E0 void(ecx)
void AIEntity_t_UpdateExecutionReaction_004256E0(AIEntity_t* self);
// @abi 0x00430150 void(ecx)
void AIEntity_t_StartTimer11C_00430150(AIEntity_t* self);
// @abi 0x004366B0 eax(ecx)
int32_t AIEntity_t_IsPedFlag800Set_004366B0(AIEntity_t* self);
// @abi 0x004394D0 void(ecx)
void AIEntity_t_UpdateEnemyReaction_004394D0(AIEntity_t* self);
// @abi 0x0043E000 void(ecx,s0,s1)
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);
// @abi 0x0048CDB0 void(ecx)
void AIEntity_t_UpdateGestureTimeout_0048CDB0(AIEntity_t* self);
// @abi 0x004923E0 void(ecx)
void AIEntity_t_StartEnemyReactTimer_004923E0(AIEntity_t* self);
// @abi 0x007AD0E0 eax(ecx)
int32_t AIEntity_t_UpdateLowHealthFlag_007AD0E0(AIEntity_t* self);
// @abi 0x007AD170 void(ecx)
void AIEntity_t_CancelGestureOnBodyFlag_007AD170(AIEntity_t* self);
// @abi 0x007AD5D0 void(ecx)
void AIEntity_t_EndPedGrapple_007AD5D0(AIEntity_t* self);
// @abi 0x007AD6B0 eax(ecx)
int32_t AIEntity_t_UpdateLookAt_007AD6B0(AIEntity_t* self);
// @abi 0x007AE5D0 void(ecx,s0,s1)
void AIEntity_t_SaySpeechWithParams06_007AE5D0(AIEntity_t* self, int32_t speakerId, AITaskParams_t* params);
// @abi 0x007AE870 void(ecx,s0)
void AIEntity_t_UpdateTranqReaction_007AE870(AIEntity_t* self, int32_t tranquilised);

// The linker merged one-line getters and setters of different classes into one copy;
// these names say what they do for a speech request.
// @abi 0x0046BB20 eax(ecx)
word_t Sub_0046BB20(AISpeechRequest_t* self);
// @abi 0x005DF380 eax(ecx,s0)
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
// @abi 0x004179C6 eax(ecx)
AITaskParams_t* AISpeechRequest_t_GetParams_004179C6(AISpeechRequest_t* self);
// @abi 0x00426330 eax(ecx)
word_t AISpeechRequest_t_GetPriority_00426330(AISpeechRequest_t* self);
// Returns the unique id and clears it.
// @abi 0x00425FB0 eax(ecx)
word_t AISpeechRequest_t_TakeUniqueId_00425FB0(AISpeechRequest_t* self);
// @abi 0x00425F20 void(ecx,s0,s1)
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId, int32_t priority);
// @abi 0x007AE9A0 eax(ecx,s0)
int32_t AISpeechRequest_t_PopTask_007AE9A0(AISpeechRequest_t* self, AITask_t** outTask);
// @abi 0x00425EE0 void(ecx)
void AISpeechRequest_t_Shutdown_00425EE0(AISpeechRequest_t* self);
// @abi 0x004902B0 eax()
AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x00460680 void(s0)
void DeleteAISpeechRequest_00460680(AISpeechRequest_t* request);
// @abi 0x0041D2A0 void(ecx)
void AITask_t_Shutdown_0041D2A0(AITask_t* self);
// @abi 0x0045E340 void(s0)
void DeleteAITask_0045E340(AITask_t* task);

// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(int32_t type);
// @abi 0x0046D32C eax(ecx)
int32_t AITaskParams_t_GetPhrase_0046D32C(AITaskParams_t* self);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427F10 void(ecx,s0)
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
// @abi 0x00427980 void(ecx,s0)
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427AB0 void(ecx,s0)
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);

// @abi 0x0051D890 void(ecx,s0)
void CAutoPed_SetTargetingState_0051D890(CAutoPed* self, int32_t state);
// Returns -1 while autoPedFlags has 0x80, else 0.
// @abi 0x0051D2F0 eax(ecx)
word_t Sub_0051D2F0(CAutoPed* self);
// @abi 0x0051D300 eax(ecx)
int32_t CAutoPed_IsActFinished_0051D300(CAutoPed* self);
// @abi 0x0051D490 void(ecx)
void CAutoPed_SetAiRunFlags_0051D490(CAutoPed* self);
// @abi 0x0051E770 eax(ecx,s0)
int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);
// @abi 0x0051E7C0 void(ecx)
void CAutoPed_ClearAiRunFlags_0051E7C0(CAutoPed* self);
// @abi 0x0043097C void(ecx)
void CAutoPed_ClearFlags18_0043097C(CAutoPed* self);
// @abi 0x00474A70 eax(ecx)
CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self);
// Returns a global word (006EAE1C); the act it is called on is not used.
// @abi 0x004813D0 eax()
word_t Sub_004813D0();
// @abi 0x00473FD0 void(ecx)
void PedCondition_t_StartTimedState_00473FD0(void* self);
// @abi 0x00474070 eax(ecx)
int32_t PedCondition_t_GetHealthPercent_00474070(void* self);
// @abi 0x0048CBE0 void(ecx,s0)
void CPedBodyAnim_t_SetStateReact_0048CBE0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00491F50 eax(ecx)
int32_t CPedTorsoAnim_t_StartHold_00491F50(CPedTorsoAnim_t* self);
// @abi 0x00598190 eax(ecx)
word_t CPlayer_GetExecuting_00598190(CPlayer* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);

// @abi 0x005B3250 eax()
int32_t GetTimeHint_005B3250();
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB670 eax(ecx)
word_t cSpeechManager_GetField3414_004CB670(cSpeechManager* self);
// @abi 0x004C5710 eax(ecx,s0,s1,s2,s3)
int32_t cDMAudio_PlayDirectorSpeech_004C5710(cDMAudio* self, const float* position, int32_t context, int32_t unused1,
                                             int32_t unused2);

// Defined below.
void AIEntity_t_Update_00425B00(AIEntity_t* self);
void AIEntity_t_PostUpdate_00425900(AIEntity_t* self);
int32_t AIEntity_t_IsSpeechAllowed_00422140(AIEntity_t* self, AISpeechRequest_t* request);
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
void AIEntity_t_SayPainOrDeath_00423E90(AIEntity_t* self, uint32_t events);
void AIEntity_t_UpdateProximityDetection_00424C20(AIEntity_t* self);
}

// ---- Helpers ----

static const Vec4* EntityPosition(const CEntity* entity)
{
    return (const Vec4*)(AT(const uint8_t*, entity->clump, 0) + 0x70);
}

// ---- AIEntityManager_t ----

// Notes in the AI manager that the player is spotted if one entity that sees him has a reason to
// treat him as found. The note is only ever set here, never cleared.
static void UpdatePlayerSpotted(AIEntityManager_t* self)
{
    AIEntity_t* player = g_AiEntities_006E5B74[PLAYER_ID];
    if (!player || !g_AiPeds_006E5A70[PLAYER_ID]) {
        return;
    }
    if (AT(uint32_t, g_AiPeds_006E5A70[PLAYER_ID]->perception, 0) & BODY_FLAG_80000000) {
        return;
    }
    const CAutoPed* playerPed = g_AiPeds_006E5A70[player->id];
    const Vec4* playerPosition = playerPed ? EntityPosition(playerPed) : nullptr;

    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t* entity = self->entries[i]->entity;
        if (entity->id == PLAYER_ID || !entity->isActivated || entity->isDead || entity->isIncapacitated) {
            continue;
        }
        CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
        if (!ped) {
            continue;
        }
        const uint32_t* perception = (const uint32_t*)ped->perception;
        if (perception[0] & BODY_FLAG_400000) {
            continue;
        }
        const bool targetsPlayer = AIEntity_t_GetHandleIdentifier_0046002C(entity) == PLAYER_ID;
        const bool evading = CAutoPed_HasActiveAct_0051E770(ped, ACT_EVADE) != 0;
        if (targetsPlayer && evading) {
            continue;
        }

        // What the entity's leader knows about the player.
        int32_t knownSightLevel = LEVEL_NONE;
        int32_t observerId = 0;
        bool contactFlag4 = false;
        const int32_t leaderId = entity->leaderId;
        if (leaderId) {
            if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                                    PLAYER_ID)) {
                continue;
            }
            AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
                g_AiLeaderMemoryManager_006E6D80, leaderId, PLAYER_ID, &g_AiContactInfo_006E4AFC);
            if (info) {
                contactFlag4 = (info->flags & 4) != 0;
                knownSightLevel = info->sightLevel;
                observerId = info->observerId;
                AIContactInfo_t_ClearValid_00427130(info);
                DeleteAIContactInfo_004AF830(info);
            }
        }

        if (entity->pack) {
            // A leader's own ped, read again as the calls above may have changed the table.
            const CAutoPed* ownPed = g_AiPeds_006E5A70[entity->id];
            if (ownPed && (ownPed->pedFlags & PED_FLAG_400000)) {
                continue;
            }
        }
        if (!AIEntity_t_IsEnemyVisible_00421F30(entity, PLAYER_ID)) {
            continue;
        }

        const bool seesPlayer = AIEntity_t_GetSightLevel_00420CD0(entity, PLAYER_ID) != LEVEL_NONE;
        const bool bodyFlags600 = (perception[0] & BODY_FLAGS_600) != 0;
        if (bodyFlags600) {
            if (seesPlayer) {
                g_AiManager_006E5F78.playerSpotted = 1;
                return;
            }
            if (knownSightLevel != LEVEL_NONE && observerId) {
                CAutoPed* observer = g_AiPeds_006E5A70[observerId];
                if (observer && !CAutoPed_HasActiveAct_0051E770(observer, ACT_EVADE)) {
                    g_AiManager_006E5F78.playerSpotted = 1;
                    return;
                }
            }
        }

        if (!AIEntity_t_IsInAlertState3_00421170(entity)) {
            continue;
        }
        if (AT(int32_t, entity, 0x24C)) {
            g_AiManager_006E5F78.playerSpotted = 1;
            return;
        }
        if (knownSightLevel != LEVEL_NONE && observerId) {
            CAutoPed* observer = g_AiPeds_006E5A70[observerId];
            if (observer) {
                const uint32_t observerFlags = AT(uint32_t, observer->perception, 0);
                const bool observerBusy = (observerFlags & (BODY_FLAG_400000 | BODY_FLAG_80000000)) != 0;
                const bool observerEvading = CAutoPed_HasActiveAct_0051E770(observer, ACT_EVADE) != 0;
                if (!observerBusy && !observerEvading) {
                    g_AiManager_006E5F78.playerSpotted = 1;
                    return;
                }
            }
        }

        const bool holdsGun = AIEntity_t_IsHoldingGun_00420570(entity) != 0;
        const bool autoPedFlag80 = Sub_0051D2F0(ped) != 0;
        if (!holdsGun && ((perception[3] & 7) || (perception[0] & BODY_FLAG_2)) && targetsPlayer) {
            g_AiManager_006E5F78.playerSpotted = 1;
            return;
        }

        const Vec4* position = AIEntity_t_GetPosition_0041D3F0(entity);
        if (targetsPlayer && contactFlag4) {
            bool near = false;
            if (bodyFlags600) {
                near = Vec3DistanceSquared_00415C60(playerPosition, position) < 20.0f * 20.0f;
            } else {
                CPedActController_GetGunCoverCombatAct_00474A70(ped->actController);
                if (!Sub_004813D0()) {
                    near = Vec3DistanceSquared_00415C60(playerPosition, position) < 5.0f * 5.0f;
                }
            }
            if (near) {
                g_AiManager_006E5F78.playerSpotted = 1;
                return;
            }
        }

        if (autoPedFlag80) {
            if (holdsGun) {
                g_AiManager_006E5F78.playerSpotted = 1;
                return;
            }
            continue;
        }
        if (!contactFlag4) {
            continue;
        }
        const float sightDistance = AIEntity_t_GetSightDistance_00420D20(entity);
        if (!IsPositionHiddenOrOutOfRange_0041FB00(playerPosition, position, sightDistance) ||
            !(Vec3DistanceSquared_00415C60(playerPosition, position) > 10.0f * 10.0f)) {
            g_AiManager_006E5F78.playerSpotted = 1;
            return;
        }
    }
}

// Updates every entity in two passes, counts the dead ones, gives the peds their targeting state
// and finds the threat nearest to the player.
// @fn 0x00420100 void(ecx)
extern "C" void AIEntityManager_t_Update_00420100(AIEntityManager_t* self)
{
    if (self->entryCount == 0 || !self->constructed) {
        return;
    }
    AIEntityManager_t_OnPlayerAreaChange_0041F840(self);
    self->deadCount = 0;

    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t* entity = self->entries[i]->entity;
        AIEntity_t_Update_00425B00(entity);

        const bool dead = entity->isDead != 0;
        if (dead) {
            self->deadCount++;
        }
        if (entity->id == PLAYER_ID) {
            continue;
        }
        CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
        if (!ped || (ped->pedFlags & PED_FLAG_400000)) {
            continue;
        }
        const bool pedFlag10 = (ped->pedFlags & PED_FLAG_10) != 0;

        if (dead || !entity->enabled) {
            CAutoPed_SetTargetingState_0051D890(ped, 4);
            continue;
        }
        const bool idle = AIEntity_t_IsIdleOrInactive_00421C10(entity) != 0;
        const bool pedFlag800 = AIEntity_t_IsPedFlag800Set_004366B0(entity) != 0;
        if (pedFlag800 || idle) {
            CAutoPed_SetTargetingState_0051D890(ped, AIEntity_t_IsDeaf_00420D50(entity, true) ? 3 : 0);
            if (idle) {
                continue;
            }
        } else {
            CAutoPed_SetTargetingState_0051D890(ped, AIEntity_t_IsAlertState1_00420810(entity) ? 1 : 2);
        }
        if (!pedFlag10) {
            cAI_Manager_t_UpdateNearestThreatPosition_00431D80(&g_AiManager_006E5F78,
                                                               AIEntity_t_GetPosition_0041D3F0(entity));
        }
    }

    for (uint8_t i = 0; i < self->entryCount; i++) {
        AIEntity_t_PostUpdate_00425900(self->entries[i]->entity);
    }
    UpdatePlayerSpotted(self);
}

// ---- Speech ----

// Whether the entity's speech mask allows a request: the mask bit of its type (any nonzero value),
// or 1 for types without one. Type 0 is judged by the phrase of its command. Some phrases that are
// not allowed are only taken out of the command, and the request goes ahead without words.
// @fn 0x00422140 eax(ecx,s0)
extern "C" int32_t AIEntity_t_IsSpeechAllowed_00422140(AIEntity_t* self, AISpeechRequest_t* request)
{
    switch (Sub_0046BB20(request)) {
    case 0x00: break;
    case 0x06: return self->speechTypeMask & 0x000010;
    case 0x07: return self->speechTypeMask & 0x000004;
    case 0x08: return self->speechTypeMask & 0x000002;
    case 0x09: return self->speechTypeMask & 0x000001;
    case 0x0A: return self->speechTypeMask & 0x000080;
    case 0x0B: return self->speechTypeMask & 0x000100;
    case 0x0C: return self->speechTypeMask & 0x000200;
    case 0x0D: return self->speechTypeMask & 0x000400;
    case 0x0E: return self->speechTypeMask & 0x000800;
    case 0x0F: return self->speechTypeMask & 0x001000;
    case 0x10: return self->speechTypeMask & 0x000020;
    case 0x11:
    case 0x12: return self->speechTypeMask & 0x010000;
    case 0x13: return self->speechTypeMask & 0x200000;
    case 0x14: return self->speechTypeMask & 0x000040;
    case 0x15: return self->speechTypeMask & 0x400000;
    default: return 1;
    }

    AITaskParams_t* params = AISpeechRequest_t_GetParams_004179C6(request);
    if (!params || params->type != COMMAND_PLAY_ANIM) {
        return 1;
    }

    uint32_t phraseMask;
    switch (AITaskParams_t_GetPhrase_0046D32C(params)) {
    case 0x08:
    case 0x3B: return self->speechTypeMask & 0x000008;
    case 0x09: return self->speechTypeMask & 0x000010;
    case 0x0A: phraseMask = 0x000004; break;
    case 0x0B: phraseMask = 0x000002; break;
    case 0x0C: return self->speechTypeMask & 0x000001;
    case 0x0D:
    case 0x0E: phraseMask = 0x000080; break;
    case 0x0F: phraseMask = 0x000100; break;
    case 0x10: phraseMask = 0x000200; break;
    case 0x11: return self->speechTypeMask & 0x000400;
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x19:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25: return self->speechTypeMask & 0x000800;
    case 0x16:
    case 0x3A: return self->speechTypeMask & 0x001000;
    case 0x17: return self->speechTypeMask & 0x004000;
    case 0x18: return self->speechTypeMask & 0x008000;
    case 0x1A: return self->speechTypeMask & 0x000040;
    case 0x1B: return self->speechTypeMask & 0x000020;
    case 0x1C: return self->speechTypeMask & 0x100000;
    case 0x1D:
    case 0x1E: return self->speechTypeMask & 0x200000;
    case 0x1F: return self->speechTypeMask & 0x400000;
    case 0x20: return self->speechTypeMask & 0x020000;
    case 0x21: return self->speechTypeMask & 0x040000;
    case 0x26:
    case 0x27: return self->speechTypeMask & 0x080000;
    case 0x28:
    case 0x29: return self->speechTypeMask & 0x010000;
    case 0x36: return self->speechTypeMask & 0x002000;
    case 0x37: return self->speechTypeMask & 0x800000;
    default: return 1;
    }
    if (!(self->speechTypeMask & phraseMask)) {
        AITaskParams_t_SetPhrase_0044895C(params, PHRASE_NONE);
    }
    return 1;
}

// Queues a speech request, or cancels and frees it: when it is not allowed (unless forced), and
// when the entity is incapacitated and the request is not one for that condition.
// @fn 0x007ADFA0 void(ecx,s0,s1)
extern "C" void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force)
{
    bool accepted = force || (g_GameState_006D3834 == GAME_STATE_PLAYING &&
                              AIEntity_t_IsSpeechAllowed_00422140(self, request));

    if (accepted && self->isIncapacitated) {
        const word_t priority = AISpeechRequest_t_GetPriority_00426330(request);
        const bool hasPhrase21 =
            AISpeechRequest_t_GetParams_004179C6(request) &&
            AITaskParams_t_GetPhrase_0046D32C(AISpeechRequest_t_GetParams_004179C6(request)) == PHRASE_21;
        accepted = priority == PRIORITY_PAIN || priority == PRIORITY_0E || (priority == PRIORITY_06 && hasPhrase21);
    }

    if (accepted) {
        AIEntity_t_AddSpeechRequest_00421990(self, request);
        cAI_PerformManager_t_QueueComms_007B8780(self->perform, request);
        return;
    }

    const int32_t uniqueId = (int32_t)AISpeechRequest_t_TakeUniqueId_00425FB0(request);
    if (uniqueId) {
        cAI_UniqueIdManager_t_ReportFinished_0045F600(g_AiUniqueIdManager_006E7250, uniqueId);
    }
    AITask_t* task = nullptr;
    while (AISpeechRequest_t_PopTask_007AE9A0(request, &task)) {
        AITask_t_Shutdown_0041D2A0(task);
        DeleteAITask_0045E340(task);
    }
    AISpeechRequest_t_Shutdown_00425EE0(request);
    DeleteAISpeechRequest_00460680(request);
}

// The kinds of weapon the player executes with, which differ in the cry and the sound.
enum ExecutionWeapon {
    EXECUTION_WEAPON_NONE,  // not being executed
    EXECUTION_WEAPON_GROUP_A,
    EXECUTION_WEAPON_GROUP_B,
    EXECUTION_WEAPON_OTHER,
};

static ExecutionWeapon GetExecutionWeapon(int32_t collectableType)
{
    switch (collectableType) {
    case 0x10:
    case 0x13:
    case 0x3C:
    case 0x5C:
    case 0x60:
    case 0x61:
    case 0x62:
    case 0x71:
    case 0x79:
    case 0x86:
        return EXECUTION_WEAPON_GROUP_A;
    case 0x12:
    case 0x1A:
    case 0x1C:
    case 0x1E:
    case 0x21:
    case 0x22:
    case 0x63:
    case 0x74:
    case 0x75:
    case 0x76:
    case 0x83:
    case 0x87:
    case 0x88:
    case 0x8A:
        return EXECUTION_WEAPON_GROUP_B;
    default:
        return EXECUTION_WEAPON_OTHER;
    }
}

// Lets the entity cry out for what happened to its ped, and makes other entities hear it.
// @fn 0x00423E90 void(ecx,s0)
extern "C" void AIEntity_t_SayPainOrDeath_00423E90(AIEntity_t* self, uint32_t events)
{
    if (!events || !self->perform) {
        return;
    }

    ExecutionWeapon weapon = EXECUTION_WEAPON_NONE;
    if (self->beingExecuted) {
        CPlayer* player = (CPlayer*)g_AiPeds_006E5A70[PLAYER_ID];
        if (!player) {
            return;
        }
        if ((player->classFlags & CLASS_PLAYER) == CLASS_PLAYER && CPlayer_GetExecuting_00598190(player)) {
            weapon = EXECUTION_WEAPON_OTHER;
        } else {
            CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(player);
            if (!item) {
                return;
            }
            weapon = GetExecutionWeapon(CCollectable_GetType_00526960(item));
        }
    }

    const bool lowHealth = AIEntity_t_UpdateLowHealthFlag_007AD0E0(self) != 0;
    int32_t speechType = SPEECH_NONE;
    bool isPain = false;
    bool isFinal = false;  // death and the like: not counted as pain
    if (events & PED_EVENT_100) {
        speechType = SPEECH_22;
        isFinal = true;
    } else if (events & PED_EVENT_40) {
        speechType = SPEECH_1D;
        isFinal = true;
    } else if (events & PED_EVENT_KILLED) {
        isFinal = true;
        if (!self->beingExecuted) {
            speechType = self->isDead && AT(int32_t, self, 0xD8) ? SPEECH_SILENT_DEATH : SPEECH_DEATH;
        } else if (weapon == EXECUTION_WEAPON_OTHER) {
            speechType = SPEECH_16;
        } else if (weapon == EXECUTION_WEAPON_GROUP_B) {
            speechType = SPEECH_17;
        } else if (weapon == EXECUTION_WEAPON_GROUP_A) {
            speechType = SPEECH_18;
        }
    } else if (events & PED_EVENT_08) {
        speechType = SPEECH_19;
    } else if (events & PED_EVENT_10) {
        speechType = SPEECH_1A;
        isPain = true;
    } else if (events & PED_EVENT_80) {
        speechType = SPEECH_1E;
    } else if (events & PED_EVENT_04) {
        speechType = SPEECH_16;
        isPain = true;
    } else if (events & PED_EVENT_02) {
        speechType = SPEECH_17;
        isPain = true;
    } else if (events & PED_EVENT_01) {
        speechType = SPEECH_18;
        isPain = true;
    }
    if (lowHealth && isPain) {
        speechType = SPEECH_LOW_HEALTH_PAIN;
        AT(uint32_t, self, 0x1B8) = g_AiFrameCounter_0075F71C;
    }

    bool tranquilised = false;
    if (self->surpriseActive || self->tranqReactionBlocked) {
        tranquilised = true;
        AIEntity_t_StopAllPerforming_00420990(self);
    } else if (speechType == SPEECH_SILENT_DEATH) {
        AIEntity_t_StopAllPerforming_00420990(self);
    } else {
        AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
        AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, self->id, PRIORITY_PAIN);
        CEScriptManager_SetOnHunterIdle_005DF380(request, speechType);
        AIEntity_t_QueueSpeechRequest_007ADFA0(self, request, 0);
    }

    int32_t sound;
    if (isFinal) {
        if (!self->beingExecuted) {
            return;
        }
        if (weapon == EXECUTION_WEAPON_OTHER) {
            sound = SOUND_EXECUTION_OTHER;
        } else if (weapon == EXECUTION_WEAPON_GROUP_B) {
            sound = SOUND_EXECUTION_GROUP_B;
        } else if (weapon == EXECUTION_WEAPON_GROUP_A) {
            sound = SOUND_EXECUTION_GROUP_A;
        } else {
            return;
        }
    } else {
        self->lastPainFrame = g_AiFrameCounter_0075F71C;
        if (!self->isIncapacitated) {
            return;
        }
        sound = tranquilised ? SOUND_EXECUTION_GROUP_B : SOUND_PAIN;
    }
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, sound, g_AiPeds_006E5A70[self->id],
                                                   PLAYER_ID);
}

// ---- Combat ----

// Allows or forbids an entity (never a player or a dead one) to fight. Forbidding cancels its combat
// speech and, if nothing else controls the ped, its grapple and its current body animation.
// @fn 0x007ADB30 void(ecx,s0)
extern "C" void AIEntity_t_SetAllowCombat_007ADB30(AIEntity_t* self, int32_t allow)
{
    if (self->id && IsPlayerIdentifier_0040FAA2(self->id)) {
        return;
    }
    if (self->isDead || allow == self->allowCombat) {
        return;
    }
    self->allowCombat = allow;
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }

    if (allow) {
        AT(int32_t, ped->m_pAim, 0x13C) = 1;
        AT(int32_t, ped->m_pAim, 0x144) = 1;
        AT(int32_t, ped->m_pAim, 0x15C) = 0;
        CAutoPed_SetAiRunFlags_0051D490(ped);
        self->keepAwake = 1;
        if (!AT(int32_t, self, 0x23C) && !self->idleScriptedWeapon) {
            CAutoPed_ClearFlags18_0043097C(ped);
        }
        return;
    }

    AIEntity_t_CancelSpeechWithAnim_00420A90(self, 0x04);
    AIEntity_t_CancelSpeechWithAnim_00420A90(self, 0x06);
    AIEntity_t_CancelSpeechWithAnim_00420A90(self, 0x07);
    AIEntity_t_CancelSpeechWithAnim_00420A90(self, 0x0A);
    AIEntity_t_CancelSpeechWithAnim_00420A90(self, 0x0B);
    AIEntity_t_CancelSpeechWithAnim_00420A90(self, 0x0D);
    AT(int32_t, ped->m_pAim, 0x13C) = 0;
    AT(int32_t, ped->m_pAim, 0x144) = 0;
    AT(int32_t, ped->m_pAim, 0x15C) = 1;
    CPedTorsoAnim_t_StartHold_00491F50(ped->m_pTorsoAnim);
    CAutoPed_ClearAiRunFlags_0051E7C0(ped);

    if (AT(int32_t, self, 0x23C) || self->idleScriptedWeapon || self->surpriseActive || self->tranqReactionBlocked) {
        return;
    }
    AIEntity_t_EndPedGrapple_007AD5D0(self);
    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = 0;
    if (self->executionActive) {
        const int32_t variant = Random_00401000() & 1;
        CPedBodyAnim_t_SetStateReact_0048CBE0(ped->m_pBodyAnim, 0x464 + variant);
    } else {
        CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, 2);
    }
    CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 0);
    ped->autoPedFlags |= AUTO_PED_FLAGS_18;
}

// ---- Noticing an enemy close by ----

static void ClearProximityPosition(AIEntity_t* self)
{
    AT(Vec4, self, 0x138) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};  // proximityPosition and the word after it
    self->proximityPositionSet = 0;
}

// Whether an enemy has been close enough for long enough to be noticed: within 1.5 m (0.75 m for a
// crouching player), nothing in between, and either for the length of the timer or, if it does not
// crouch, while the entity's own ped stays in place.
static bool IsEnemyNoticedNearby(AIEntity_t* self, const Vec4* ownPosition, int32_t enemyId, const Vec4* enemyPosition,
                                 int32_t crouching)
{
    float range = 1.5f;
    if (enemyId == PLAYER_ID && crouching) {
        range = 0.75f;
    }
    const float distanceSq = Vec3DistanceSquared_00415C60(ownPosition, enemyPosition);
    const float rangeSq = (float)((double)range * range);
    if (distanceSq > rangeSq) {
        return false;
    }

    Vec4 enemyEyes = *enemyPosition;
    enemyEyes.y += EYE_HEIGHT;
    Vec4 ownEyes = *ownPosition;
    ownEyes.y += EYE_HEIGHT;
    if (IsLineBlocked_00416420(&enemyEyes, &ownEyes, false)) {
        return false;
    }

    bool noticed = false;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!self->proximityTimer) {
        self->proximityTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-5);
        self->proximityFrame = g_AiFrameCounter_0075F71C;
        Vec4_t_Set_00414BF0(&self->proximityPosition, AIEntity_t_GetPosition_0041D3F0(self));
        self->proximityPositionSet = 0;
    } else if (self->proximityFrame < g_AiFrameCounter_0075F71C - 1) {
        // Nobody was near in the last frame: start again.
        self->proximityTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-5);
        self->proximityFrame = g_AiFrameCounter_0075F71C;
        ClearProximityPosition(self);
    } else {
        self->proximityFrame = g_AiFrameCounter_0075F71C;
        const bool timeOver = cGEN_Timer_t_HasPassed_00569AB0(self->proximityTimer) != 0;
        bool stayed = false;
        if (crouching) {
            ClearProximityPosition(self);
        } else {
            stayed = AIEntity_t_HasStayedInPlace_00423DA0(self) != 0;
        }
        noticed = timeOver || stayed;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return noticed;
}

// Looks for an enemy right next to an entity that is not yet alerted and reports it to the leader.
// @fn 0x00424C20 void(ecx)
extern "C" void AIEntity_t_UpdateProximityDetection_00424C20(AIEntity_t* self)
{
    if (AT(int32_t, &g_AiManager_006E5F78, 0xDF0)) {
        return;
    }
    if (AIEntity_t_IsInAlertState3_00421170(self)) {
        AIEntity_t_StartEnemyReactTimer_004923E0(self);
        AIEntity_t_ResetProximity_00421B60(self);
        return;
    }
    const int32_t leaderId = self->leaderId;
    if (self->beingExecuted || !leaderId) {
        AIEntity_t_ResetProximity_00421B60(self);
        return;
    }
    int32_t enemyIds[MAX_ENEMY_IDS];
    const uint8_t enemyCount =
        cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyIds);
    if (enemyCount == 0) {
        AIEntity_t_ResetProximity_00421B60(self);
        return;
    }
    const Vec4* ownPosition = AIEntity_t_GetPosition_0041D3F0(self);
    if (!ownPosition) {
        AIEntity_t_ResetProximity_00421B60(self);
        return;
    }

    for (uint8_t i = 0; i < enemyCount; i++) {
        const int32_t enemyId = enemyIds[i];
        if (!enemyId) {
            continue;
        }
        AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
        if (!enemy) {
            continue;
        }
        const Vec4* enemyPosition = AIEntity_t_GetPosition_0041D3F0(enemy);
        if (!enemyPosition) {
            continue;
        }

        // With this flag on its own ped the entity notices the player at once, at any distance.
        bool autoPedFlag200 = false;
        if (enemyId == PLAYER_ID) {
            const CAutoPed* ped = g_AiPeds_006E5A70[self->id];
            autoPedFlag200 = ped && (ped->autoPedFlags & 0x200);
        }
        const int32_t crouching = AIEntity_t_IsCrouching_004208E0(enemy);
        if (!autoPedFlag200 && !IsEnemyNoticedNearby(self, ownPosition, enemyId, enemyPosition, crouching)) {
            continue;
        }

        AIEntity_t_ResetProximity_00421B60(self);
        AITaskParams_t* contact = CreateCommand_0046D670(COMMAND_CONTACT);
        GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(enemy);
        if (!node) {
            continue;  // the original leaks the command here
        }
        AITaskParams_t_SetSenseKind_00427F10(contact, 0);
        AITaskParams_t_SetContactLevel_00427980(contact, 3);
        AITaskParams_t_SetNode_004272B0(contact, node);
        AITaskParams_t_SetPosition_00427460(contact, enemyPosition);
        AITaskParams_t_SetSubjectId_00427AB0(contact, self->id);
        cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId,
                                                             contact);
        if (self->reactToEnemies && AIEntity_t_ShouldReactToEnemy_00423C70(self, enemyId)) {
            self->enemyReactPending = 1;
            self->reactEnemyId = enemyId;
        }
        AIEntity_t_StartEnemyReactTimer_004923E0(self);
        AIEntity_t_SetEnemyVisible_0043E000(self, enemyId, 1);
        return;
    }
}

// ---- Second pass of the update ----

// Notes once that the death animation of a dead entity has come to its end.
static void UpdateDeathAnim(AIEntity_t* self)
{
    if (AT(int32_t, self, 0x234)) {
        return;
    }
    const CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    const CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    const int32_t state = bodyAnim->currentState;
    if (state != 0x0E && state != 0x2D && state != 0x2E) {
        return;
    }
    const void* anim = bodyAnim->m_pCurAnim;
    if (anim && (AT(uint8_t, anim, 0x2E) & 2)) {
        return;
    }
    AT(int32_t, self, 0x234) = 1;
    AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_DEATH_ANIM_OVER);
}

// Keeps the entity looking at another one and takes over that one's alert state.
static void UpdateLookAtTarget(AIEntity_t* self)
{
    if (!self->lookAtActive) {
        return;
    }
    if (!self->isIncapacitated && !self->isDead) {
        AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_LOOK_AT);
    }

    if (self->lookAtTimer) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(self->lookAtTimer)) {
            if (!AIEntity_t_UpdateLookAt_007AD6B0(self)) {
                AIEntity_t_StopLookAt_004225A0(self);
            }
            self->lookAtTimer = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    const CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        AIEntity_t_StopLookAt_004225A0(self);
        return;
    }
    if (!ped->actController->m_pLeader) {
        self->lookAtActive = 0;
        self->lookAtId = 0;
        self->lookAtTimer = 0;
        return;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[self->lookAtId];
    if (!target || target->isDead) {
        AIEntity_t_StopLookAt_004225A0(self);
        return;
    }
    if (target->isIncapacitated && AIEntity_t_GetHandleIdentifier_0046002C(target)) {
        AIEntity_t_SetAlertState_00421130(self, 3);
        return;
    }
    AIEntity_t_SetAlertState_00421130(self, target->alertState);
}

// The second pass of the frame for one entity: senses, speech, reactions and look target. Entities
// that sleep only get their poses updated, dead ones only what is left of their speech.
// @fn 0x00425900 void(ecx)
extern "C" void AIEntity_t_PostUpdate_00425900(AIEntity_t* self)
{
    if (self->id && IsPlayerIdentifier_0040FAA2(self->id)) {
        const CAutoPed* playerPed = g_AiPeds_006E5A70[self->id];
        if (playerPed && (playerPed->autoPedFlags & AUTO_PED_FLAG_2)) {
            cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(&g_AiManager_006E5F78);
        }
    }
    AIEntity_t_UpdateWeaponPose_00423BD0(self);
    if (!self->isActivated) {
        AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_INACTIVE);
    }
    AIEntity_t_UpdateGestureTimeout_0048CDB0(self);
    AIEntity_t_UpdateAimAnim_00421500(self);
    if (!self->keepAwake && !self->forcedActive && !self->isActivated) {
        return;
    }

    AIEntity_t_UpdateExecutionCountdown_00421680(self);
    AIEntity_t_SayPainOrDeath_00423E90(self, (uint32_t)AIEntity_t_TakePedEvents_00421B90(self));
    if (self->isDead) {
        if (self->perform) {
            cAI_PerformManager_t_Update_004395E0(self->perform);
        }
        UpdateDeathAnim(self);
        return;
    }

    if (self->entityInterface) {
        const CAutoPed* ped = g_AiPeds_006E5A70[self->id];
        if (ped && (ped->flags & ENTITY_FLAG_800)) {
            AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_INACTIVE);
            return;
        }
    }
    if (!AIEntity_t_IsInIdleState_00421150(self)) {
        const CAutoPed* ped = g_AiPeds_006E5A70[self->id];
        if (ped) {
            PedCondition_t_StartTimedState_00473FD0(ped->aiTimers);
        }
    }
    AIEntity_t_UpdateLitVisibility_00423A00(self);
    if (self->entityInterface) {
        CallThis<void>(VFUNC(self->entityInterface, 0x10), self->entityInterface, self->isDead);
    }

    if (!self->beingExecuted && self->senses) {
        // The original passes a bool, with rubbish in the unused bytes of the word.
        const word_t evenIfDeaf = AT(int32_t, self, 0x298) != 0;
        const int32_t enemyId = AiSenses_t_Update_007CC4E0(self->senses, self->idleScripted, evenIfDeaf);
        AT(int32_t, self, 0x298) = 0;
        if (enemyId && AIEntity_t_IsInIdleState_00421150(self) && self->reactToEnemies) {
            self->enemyReactPending = 1;
            self->reactEnemyId = enemyId;
        }
    }
    if (!self->idleScripted) {
        AIEntity_t_UpdateProximityDetection_00424C20(self);
    }
    if (self->pack) {
        cAI_Pack_UpdateSubpacks_007CAC40(self->pack);
    }
    if (self->perform) {
        cAI_PerformManager_t_Update_004395E0(self->perform);
        if (self->useActActive) {
            CAutoPed* ped = g_AiPeds_006E5A70[self->id];
            if (ped && CAutoPed_IsActFinished_0051D300(ped)) {
                self->useActActive = 0;
            }
        }
    }
    AIEntity_t_UpdateEnemyReaction_004394D0(self);
    AIEntity_t_UpdateExecutionReaction_004256E0(self);
    AIEntity_t_UpdateDelayedReaction_00425210(self);
    AIEntity_t_UpdateIdleAim_00423B30(self);
    AIEntity_t_CancelGestureOnBodyFlag_007AD170(self);
    UpdateLookAtTarget(self);
}

// ---- First pass of the update ----

// While an entity stays incapacitated it speaks every 2 to 4.5 seconds, unless it is tranquilised.
static void UpdateIncapacitatedSpeech(AIEntity_t* self)
{
    if (!self->timer11C) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->timer11C)) {
        const uint32_t delay = (uint32_t)Random_00401000() % 2501 + 2000;
        self->timer11C = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
        if (!self->surpriseActive && !self->tranqReactionBlocked) {
            AITaskParams_t* params = CreateCommand_0046D670(COMMAND_PLAY_ANIM);
            AITaskParams_t_SetAnimPurpose_00427840(params, ANIM_PURPOSE_NONE);
            AITaskParams_t_SetAnimWaitMode_004278B0(params, 0);
            AITaskParams_t_SetDuration_00427C80(params, 0);
            const CAutoPed* ped = g_AiPeds_006E5A70[self->id];
            const bool nearlyDead = ped && PedCondition_t_GetHealthPercent_00474070(ped->aiTimers) <= 20;
            AITaskParams_t_SetPhrase_0044895C(params, nearlyDead ? PHRASE_21 : 0x28);
            AIEntity_t_SaySpeechWithParams06_007AE5D0(self, self->id, params);
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// The first pass of the frame for one entity: follows whether its ped is incapacitated. An entity
// that goes down loses sight and hearing and is taken from its leader; one that comes round gets
// them back and looks for an enemy nearby.
// @fn 0x00425B00 void(ecx)
extern "C" void AIEntity_t_Update_00425B00(AIEntity_t* self)
{
    if (!self->keepAwake && !self->forcedActive) {
        if (!self->isActivated) {
            return;
        }
        if (self->pendingDeactivate && AIEntity_t_TryWarpHome_00425180(self)) {
            return;
        }
    }
    if (self->pack && !self->leaderId) {
        return;
    }
    if (!self->entityInterface) {
        return;
    }

    self->wasIncapacitated = self->isIncapacitated;
    self->isIncapacitated = CallThis<int32_t>(VFUNC(self->entityInterface, 0x60), self->entityInterface);
    int32_t tranquilised = CallThis<int32_t>(VFUNC(self->entityInterface, 0x68), self->entityInterface);
    if (self->beingExecuted && self->wasIncapacitated && !self->isIncapacitated) {
        // Nobody comes round while being executed.
        self->isIncapacitated = 1;
        if (self->surpriseActive) {
            tranquilised = 1;
        }
    }
    if (!tranquilised) {
        self->tranqReactionBlocked = 0;
    }
    AIEntity_t_UpdateTranqReaction_007AE870(self, tranquilised);
    if (self->isIncapacitated && !self->isDead) {
        if (tranquilised) {
            AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_TRANQUILISED);
        } else {
            AIEntity_t_SetDebugState_004207B0(self, DEBUG_STATE_INCAPACITATED);
            AIEntity_t_SetAlertState_00421130(self, 1);
        }
    }

    if (self->isIncapacitated == self->wasIncapacitated) {
        if (self->isIncapacitated) {
            UpdateIncapacitatedSpeech(self);
        }
        return;
    }
    if (self->wasIncapacitated && !self->isIncapacitated &&
        CallThis<int32_t>(VFUNC(self->entityInterface, 0x64), self->entityInterface)) {
        self->isIncapacitated = 1;
        return;
    }

    AIEntity_t* leader = self->leaderId ? g_AiEntities_006E5B74[self->leaderId] : nullptr;
    if (self->isIncapacitated) {
        AIEntity_t_DisableHearingFor_00420D40(self, 0, 1);
        AIEntity_t_DisableSightFor_00420D30(self, 0);
        if (tranquilised && AIEntity_t_StartTranqReaction_00425050(self)) {
            self->surpriseActive = 1;
        }
        if (leader) {
            AIEntity_t_SetMemberAvailable_00420C40(leader, self->id, 0);
        }
        AIEntity_t_StartTimer11C_00430150(self);
        if (!tranquilised && !self->isDead) {
            AIEntity_t_SetAlertState_00421130(self, 1);
        }
    } else {
        AIEntity_t_DisableHearingFor_00420D40(self, -1, 1);
        AIEntity_t_DisableSightFor_00420D30(self, -1);
        if (leader) {
            AIEntity_t_SetMemberAvailable_00420C40(leader, self->id, 1);
            AIEntity_t_SetPedFlag10_00420590(self, 0);
        }
        if (self->surpriseActive) {
            AIEntity_t_EndTranqReaction_00421B00(self);
            self->tranqReactionBlocked = 0;
        }
        AIEntity_t_DetectNearbyEnemy_00425320(self);
        self->timer11C = 0;
    }
}

// ---- cAI_EntityPlayer ----

// Speaks the hint that the time counter calls for, each only once, in the words of the current
// hint set.
// @fn 0x007AEC10 void(ecx)
extern "C" void cAI_EntityPlayer_UpdateLookHint_007AEC10(cAI_EntityPlayer* self)
{
    const int32_t hint = GetTimeHint_005B3250();
    if (hint == LOOK_HINT_NONE || self->lookHintsDone[hint]) {
        return;
    }
    self->lookHintsDone[hint] = 1;
    if (g_Unknown_00696EE8) {
        return;
    }
    const int32_t hintSet = (int32_t)cSpeechManager_GetField3414_004CB670(cSpeechManager_GetInstance_004CB2A0());
    if (hintSet < 0 || hintSet > 2) {
        return;
    }
    int32_t line = DIRECTOR_SPEECH_LOOK_HINTS + hintSet * 3;
    switch (hint) {
    case LOOK_HINT_FIRST: break;
    case LOOK_HINT_SECOND: line += 1; break;
    case LOOK_HINT_THIRD: line += 2; break;
    default: return;
    }
    cDMAudio_PlayDirectorSpeech_004C5710(&g_DMAudio_00696ED8, &EntityPosition(self->player)->x, line, -1, -1);
}
