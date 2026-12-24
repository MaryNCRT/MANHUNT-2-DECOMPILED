// AIEntity_t: the AI side of a character. Defaults, waking by area, noticing nearby enemies,
// reactions (tranquiliser darts, executions, joining an attack), scripted animations and speech.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AIAnimData_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    SPEECH_REQUEST_SLOTS = 32,
    MAX_ENEMY_IDS = 32,
    PLAYER_ENTITY_ID = 2,

    LEVEL_NONE = 9,  // sight and hearing levels: nothing noticed

    // SpeechTypeToMask: values below 24 name one bit of the mask, the ones from 24 on groups of bits.
    // This is not the numbering of AISpeechRequest_t::speechType (00422140 maps that to the bits).
    SINGLE_SPEECH_TYPES = 24,
    ALL_SPEECH_TYPES = 0xFFFFFF,

    // AISpeechRequest_t::speechType
    SPEECH_TYPE_GRUNT = 0x1F,
    SPEECH_TYPE_SPECIFIC_0 = 0x1F,  // first of the "specific" speech types

    COMMAND_PLAY_ANIM = 0x0E,
    COMMAND_CONTACT = 0x14,

    ANIM_PURPOSE_TRANQ = 8,
    ANIM_PURPOSE_SCRIPT = 0x21,

    TORSO_ANIM_AIM_IDLE = 0x1B5,

    // CAutoPed::autoPedFlags
    PED_SCRIPTED = 0x08,
    PED_FLAG_10 = 0x10,
    PED_FLAG_20 = 0x20,

    // First word of CPedPerception_t
    BODY_FLAG_40 = 0x40,
    BODY_FLAGS_600 = 0x600,
    BODY_FLAGS_700 = 0x700,

    FULL_ALERT = 100,
};

static const float EYE_HEIGHT = 1.5f;
static const float ENEMY_REACT_DISTANCE_SQ = 36.0f;  // 6 m

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];
extern AIEntity_t* g_AiEntities_006E5B74[];
extern AIEntity_t* g_PlayerAiEntity_006E5B7C;  // entry 2 of the table above
extern uint32_t g_AiFrameCounter_0075F71C;
extern Camera_t* g_Camera_00789488;
extern GraphArea_t* g_GraphAreas_006DE104;
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern float g_MaxNoiseRadius_006A5688;
extern float g_00686BCC;  // default of AIEntity_t +264

// ---- Called functions ----

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* v);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const void* a, const void* b);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);
// @abi 0x00416420 eax(s0,s1,s2:b)
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D5630 eax(ecx)
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
// @abi 0x00415340 eax(ecx,s0:b)
int32_t GraphArea_t_HasAreaId_00415340(GraphArea_t* self, int8_t areaId);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// Negative values name a preset length (00569AE0).
// @abi 0x00569B70 eax(s0)
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t preset);

// @abi 0x00421150 eax(ecx)
int32_t AIEntity_t_IsInIdleState_00421150(AIEntity_t* self);
// @abi 0x004204F0 eax(ecx)
int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x004206F0 eax(ecx)
int32_t AIEntity_t_IsHoldingTwoHandedGun_004206F0(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x00421180 eax(ecx)
void* AIEntity_t_GetHomeOrFallbackNode_00421180(AIEntity_t* self);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00420CF0 eax(ecx)
int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self);
// @abi 0x00420D00 eax(ecx)
float* AIEntity_t_GetHeardPosition_00420D00(AIEntity_t* self);
// @abi 0x007AD560 eax(ecx)
int32_t AIEntity_t_IsEnemyReactTimerDone_007AD560(AIEntity_t* self);
// @abi 0x00422510 eax(ecx)
int32_t AIEntity_t_IsLitWhenFlagged_00422510(AIEntity_t* self);
// @abi 0x004229C0 st0(ecx,s0)
float AIEntity_t_GetAngleToEntity_004229C0(AIEntity_t* self, int32_t otherId);
// @abi 0x0043E000 void(ecx,s0,s1)
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);
// @abi 0x00421DD0 void(ecx)
void AIEntity_t_Activate_00421DD0(AIEntity_t* self);
// @abi 0x007ADB30 void(ecx,s0)
void AIEntity_t_SetAllowCombat_007ADB30(AIEntity_t* self, int32_t allow);
// @abi 0x007AD5D0 void(ecx)
void AIEntity_t_EndPedGrapple_007AD5D0(AIEntity_t* self);
// @abi 0x007ACE00 void(ecx,s0,s1,s2)
void AIEntity_t_ReportTaskCancelled_007ACE00(AIEntity_t* self, int32_t taskId, int32_t memberId, int32_t sourceId);
// @abi 0x00421850 void(ecx)
void AIEntity_t_ClearSpeechQueue_00421850(AIEntity_t* self);
// @abi 0x00421B60 void(ecx)
void AIEntity_t_ResetProximity_00421B60(AIEntity_t* self);
// @abi 0x00421E90 void(ecx)
void AIEntity_t_ClearVisibleEnemies_00421E90(AIEntity_t* self);
// @abi 0x004218F0 void(ecx,s0,s1,s2)
void AIEntity_t_SaySpeechWithParams0A_004218F0(AIEntity_t* self, int32_t speakerId, void* params, int32_t speechType);
// @abi 0x007AE550 void(ecx,s0,s1)
void AIEntity_t_SaySpeechWithParams0E_007AE550(AIEntity_t* self, int32_t speakerId, void* params);
// @abi 0x007ADFA0 void(ecx,s0,s1)
void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
// @abi 0x007AD630 eax(ecx)
int32_t AIEntity_t_TakeReactionSpeechFinished_007AD630(AIEntity_t* self);
// @abi 0x00422490 void(ecx)
void AIEntity_t_StartReactionTimer_00422490(AIEntity_t* self);
// @abi 0x004244E0 void(ecx)
void AIEntity_t_SayJoinAttack_004244E0(AIEntity_t* self);
// @abi 0x004CCBB0 void(ecx)
void AIEntity_t_PlayExecutionReaction_004CCBB0(AIEntity_t* self);
// @abi 0x00417A00 eax(ecx,s0)
int32_t FindActionAnimByName_00417A00(AIEntity_t* self, const char* name);
// @abi 0x00452DF0 eax(ecx,s0)
int32_t FindTatAnimByName_00452DF0(AIEntity_t* self, const char* name);

// The linker merged several one-line getters and setters of different classes into one copy;
// the names below say what they do for a task or a speech request.
// Returns the word at +4, the id of a task or of a speech request.
// @abi 0x0056A9C0 eax(ecx)
int32_t aGEN_Array_IsAllocated_0056A9C0(const void* taskOrRequest);
// @abi 0x004902B0 eax()
AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x00460680 void(s0)
void DeleteAISpeechRequest_00460680(AISpeechRequest_t* request);
// @abi 0x00425EE0 void(ecx)
void AISpeechRequest_t_Shutdown_00425EE0(AISpeechRequest_t* self);
// @abi 0x00425F20 void(ecx,s0,s1)
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId, int32_t priority);
// @abi 0x005DF380 eax(ecx,s0)
word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
// Returns the unique id and clears it.
// @abi 0x00425FB0 eax(ecx)
int32_t AISpeechRequest_t_TakeUniqueId_00425FB0(AISpeechRequest_t* self);
// @abi 0x007AE9A0 eax(ecx,s0)
int32_t AISpeechRequest_t_PopTask_007AE9A0(AISpeechRequest_t* self, AITask_t** outTask);
// @abi 0x004261E0 eax(ecx,s0:b)
AITask_t* AISpeechRequest_t_RemoveTaskAt_004261E0(AISpeechRequest_t* self, uint8_t index);
// @abi 0x0041D300 eax(ecx)
int32_t AITask_t_GetTargetId_0041D300(AITask_t* self);
// @abi 0x0041D310 eax(ecx)
int32_t AITask_t_GetSourceId_0041D310(AITask_t* self);
// @abi 0x0041D2A0 void(ecx)
void AITask_t_Shutdown_0041D2A0(AITask_t* self);
// @abi 0x0045E340 void(s0)
void DeleteAITask_0045E340(AITask_t* task);

// @abi 0x0046D670 eax(s0)
AITaskParams_t* CreateCommand_0046D670(int32_t type);
// @abi 0x00428040 void(ecx,s0)
void AITaskParams_t_SetAnimData_00428040(AITaskParams_t* self, void* animData);
// @abi 0x004278B0 void(ecx,s0)
void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427840 void(ecx,s0)
void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x00427C80 void(ecx,s0)
void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x0044895C void(ecx,s0)
void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);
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

// @abi 0x007B5560 al(ecx,s0,s1)
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* ids);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
// @abi 0x00427130 void(ecx)
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
// @abi 0x0045F600 void(ecx,s0)
void cAI_UniqueIdManager_t_ReportFinished_0045F600(void* self, int32_t id);
// @abi 0x0043AF00 eax(ecx,s0)
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(void* self, int32_t id);
// @abi 0x00431B60 eax(s0,s1)
int32_t cAI_Manager_t_IsPlayerListEntityNear_00431B60(const Vec4* position, float radius);

// @abi 0x00496050 eax(ecx)
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
// @abi 0x004F8C70 eax(ecx,s0,s1)
int32_t CPed_PlayTorsoIdleAnim_004F8C70(CPed* self, int32_t animId, float* duration);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00491F50 eax(ecx)
int32_t CPedTorsoAnim_t_StartHold_00491F50(CPedTorsoAnim_t* self);
// @abi 0x0045BAA2 void(ecx)
void CAutoPed_ClearFlag10_0045BAA2(CAutoPed* self);
// @abi 0x0043097C void(ecx)
void CAutoPed_ClearFlags18_0043097C(CAutoPed* self);
// @abi 0x0051CD20 eax(ecx)
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
// @abi 0x0051EC10 void(ecx,s0)
void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
// @abi 0x0051D850 void(ecx,s0:b)
void CAutoPed_RaiseAlertLevelByte_0051D850(CAutoPed* self, uint8_t level);
// @abi 0x0051D490 void(ecx)
void CAutoPed_SetAiRunFlags_0051D490(CAutoPed* self);
// @abi 0x0051E7C0 void(ecx)
void CAutoPed_ClearAiRunFlags_0051E7C0(CAutoPed* self);
// @abi 0x0058B910 void(ecx)
void CCharacterPhysics_ClearHitHistory_0058B910(void* self);
}

// ---- Helpers ----

// The position row of a frame's matrix.
static const Vec4* FramePosition(const void* frame)
{
    return (const Vec4*)((const uint8_t*)frame + 0x70);
}

// Where the ped stands (in its clump's frame), or null without a ped.
static const Vec4* PedPosition(const CAutoPed* ped)
{
    return ped ? FramePosition(AT(void*, ped->clump, 0)) : nullptr;
}

static uint32_t PedBodyFlags(const CAutoPed* ped)
{
    return AT(uint32_t, ped->perception, 0);
}

// ---- Aiming ----

// Starts or ends the relaxed aiming pose an entity holds while it talks: only when it stands
// around idle and able to act, with no weapon drawn other than a melee weapon.
// @fn 0x00421500 void(ecx)
extern "C" void AIEntity_t_UpdateAimAnim_00421500(AIEntity_t* self)
{
    const int32_t field238 = AT(int32_t, self, 0x238);
    const int32_t talking = self->talkFlagA;
    const int32_t gesturing = self->gestureActive;

    const bool idle = AIEntity_t_IsInIdleState_00421150(self) && !self->idleScripted;
    const bool able = !self->isIncapacitated && !self->isDead && self->isActivated && !self->beingExecuted;

    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    const uint32_t bodyFlags = PedBodyFlags(ped);
    CCombat_t* combat = (CCombat_t*)ped->m_pAim;
    const bool nonMeleeWeaponDrawn = !CCombat_t_HasMeleeWeapon_00496050(combat) && combat->weaponDrawn;

    int32_t wanted = 0;
    if (talking && !field238 && !gesturing && idle && able && !(bodyFlags & BODY_FLAGS_600) &&
        !nonMeleeWeaponDrawn) {
        wanted = self->talkFlagB ? (bodyFlags & BODY_FLAG_40) != 0 : 1;
    }
    if (wanted == self->aimAnimActive) {
        return;
    }

    if (wanted) {
        if (!AIEntity_t_IsHoldingTwoHandedGun_004206F0(self)) {
            float duration = 0.0f;
            if (!CPed_PlayTorsoIdleAnim_004F8C70(ped, TORSO_ANIM_AIM_IDLE, &duration)) {
                return;
            }
            ped->autoPedFlags |= PED_FLAG_10 | PED_FLAG_20;
        }
        self->aimAnimActive = 1;
    } else {
        self->aimAnimActive = 0;
        if (!field238 && !gesturing) {
            CAutoPed_ClearFlag10_0045BAA2(ped);
            ped->autoPedFlags &= ~PED_FLAG_20;
        }
    }
}

// ---- Speech requests ----

// Cancels the tasks of the request in a slot, reports each of them, and frees the request.
// @fn 0x007AD350 void(ecx,s0:b)
extern "C" void AIEntity_t_DeleteSpeechRequest_007AD350(AIEntity_t* self, uint8_t slot)
{
    AISpeechRequest_t* request = self->speechRequests[slot];

    AITask_t* task = nullptr;
    while (AISpeechRequest_t_PopTask_007AE9A0(request, &task)) {
        int32_t taskId = aGEN_Array_IsAllocated_0056A9C0(task);
        int32_t targetId = AITask_t_GetTargetId_0041D300(task);
        int32_t sourceId = AITask_t_GetSourceId_0041D310(task);
        AIEntity_t_ReportTaskCancelled_007ACE00(self, taskId, targetId, sourceId);
        AITask_t_Shutdown_0041D2A0(task);
        DeleteAITask_0045E340(task);
    }

    AISpeechRequest_t_Shutdown_00425EE0(request);
    DeleteAISpeechRequest_00460680(request);
    self->speechRequests[slot] = nullptr;
    self->speechRequestCount--;
}

// The bits of AIEntity_t::speechTypeMask that a script's speech type or group of types stands for.
// @fn 0x00421F90 eax(s0)
extern "C" uint32_t SpeechTypeToMask_00421F90(int32_t speechType)
{
    if (speechType >= 0 && speechType < SINGLE_SPEECH_TYPES) {
        return 1u << speechType;
    }
    switch (speechType) {
    case 0x18: return 0x00007F;  // types 0-6
    case 0x19: return 0x000380;  // types 7-9
    case 0x1A: return 0x00FC00;  // types 10-15
    case 0x1B: return 0x070000;  // types 16-18
    case 0x1C: return 0x180000;  // types 19-20
    case 0x1D: return 0xE00000;  // types 21-23
    case 0x1E: return 0x07FFFF;  // types 0-18
    case 0x1F: return 0xF80000;  // types 19-23
    case 0x20: return ALL_SPEECH_TYPES;
    default: return 0;
    }
}

// Removes the speech request with this id and tells whoever waits for it that it is over.
// Does nothing while the entity is being shut down.
// @fn 0x00438800 void(ecx,s0)
extern "C" void AIEntity_t_RemoveSpeechRequestById_00438800(AIEntity_t* self, int32_t requestId)
{
    if (self->shuttingDown) {
        return;
    }
    uint8_t checked = 0;
    for (uint8_t slot = 0; slot < SPEECH_REQUEST_SLOTS; slot++) {
        AISpeechRequest_t* request = self->speechRequests[slot];
        if (!request) {
            continue;
        }
        if (aGEN_Array_IsAllocated_0056A9C0(request) == requestId) {
            int32_t uniqueId = AISpeechRequest_t_TakeUniqueId_00425FB0(request);
            if (uniqueId) {
                cAI_UniqueIdManager_t_ReportFinished_0045F600(g_AiUniqueIdManager_006E7250, uniqueId);
            }
            AIEntity_t_DeleteSpeechRequest_007AD350(self, slot);
            return;
        }
        checked++;
        if (checked == self->speechRequestCount) {
            return;
        }
    }
}

// Queues a grunt for the entity itself. The argument (the attack type) is not used.
// @fn 0x007AE720 void(ecx,s0)
extern "C" void AIEntity_t_SayGrunt_007AE720(AIEntity_t* self, int32_t /*attackType*/)
{
    if (!self->perform) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    const int32_t id = self->id;
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, id, 3);
    CEScriptManager_SetOnHunterIdle_005DF380(request, SPEECH_TYPE_GRUNT);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[id], request, 0);
}

// Removes the task with this id from the request and frees it. Returns 0 when it has no such task.
// @fn 0x007AE9E0 eax(ecx,s0)
extern "C" int32_t AISpeechRequest_t_DeleteTaskById_007AE9E0(AISpeechRequest_t* self, int32_t taskId)
{
    for (uint8_t i = 0; i < self->taskCount; i++) {
        if (aGEN_Array_IsAllocated_0056A9C0(self->tasks[i]) == taskId) {
            AITask_t* task = AISpeechRequest_t_RemoveTaskAt_004261E0(self, i);
            AITask_t_Shutdown_0041D2A0(task);
            DeleteAITask_0045E340(task);
            return 1;
        }
    }
    return 0;
}

// ---- Positions and enemies ----

// The signed angle in degrees, on the ground plane, between the way the ped faces and a position.
// @fn 0x00422A00 st0(ecx,s0)
extern "C" float AIEntity_t_GetAngleToPosition_00422A00(AIEntity_t* self, const Vec3* position)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    const Vec4* ownPosition = PedPosition(ped);
    const uint8_t* frame = AT(uint8_t*, ped->clump, 0);  // the ped must exist, whatever the line above says
    const Vec4 forward = AT(Vec4, frame, 0x60);
    const Vec4 side = AT(Vec4, frame, 0x40);

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, position, ownPosition);
    direction.y = 0.0f;
    if (direction.x == 0.0f && direction.z == 0.0f) {
        return 0.0f;
    }

    const float tiny = 1e-05f;
    const bool isTiny = fabs(direction.x) <= tiny && fabs(direction.y) <= tiny && fabs(direction.z) <= tiny;
    if (!isTiny) {
        Vec3_Scale_0060D860(&direction, &direction, 1.0f / Vec3_Length_0060DA40(&direction));
    }

    float angle = AngleBetweenVectorsDeg_00422760(&direction, &forward);
    if (Vec3_Dot_0060D8E0(&direction, &side) < 0.0f) {
        angle = -angle;
    }
    return angle;
}

// The id of the first enemy the leader knows about that is within range, or 0.
// With an enemy id only that enemy counts.
// @fn 0x0042F771 eax(ecx,s0,s1)
extern "C" int32_t AIEntity_t_FindEnemyInRange_0042F771(AIEntity_t* self, int32_t enemyId, float range)
{
    const float rangeSq = range * range;
    if (!self->leaderId) {
        return 0;
    }
    int32_t ids[MAX_ENEMY_IDS];
    const uint8_t count =
        cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, self->leaderId, ids);
    if (!count) {
        return 0;
    }

    const Vec4* ownPosition = PedPosition(g_AiPeds_006E5A70[self->id]);
    for (uint8_t i = 0; i < count; i++) {
        const int32_t id = ids[i];
        if (enemyId && enemyId != id) {
            continue;
        }
        const Vec4* enemyPosition = PedPosition(g_AiPeds_006E5A70[g_AiEntities_006E5B74[id]->id]);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, ownPosition, enemyPosition);
        if (rangeSq >= Vec3_LengthSquared_0060DA30(&offset)) {
            return id;
        }
    }
    return 0;
}

// True when the entity should react to an enemy: the timer has run out, and the enemy was not
// already seen, or seen or heard within 6 m, by the entity or its leader.
// @fn 0x00423C70 eax(ecx,s0)
extern "C" int32_t AIEntity_t_ShouldReactToEnemy_00423C70(AIEntity_t* self, int32_t enemyId)
{
    if (!enemyId || !AIEntity_t_IsEnemyReactTimerDone_007AD560(self)) {
        return 0;
    }
    const int32_t ownSight = AIEntity_t_GetSightLevel_00420CD0(self, enemyId);
    if (ownSight != LEVEL_NONE && ownSight >= 1) {
        return 0;
    }

    const Vec4* ownPosition = PedPosition(g_AiPeds_006E5A70[self->id]);
    const int32_t ownHearing = AIEntity_t_GetHearingLevel_00420CF0(self);
    if (ownHearing != LEVEL_NONE && ownHearing >= 2) {
        const float* heardPosition = AIEntity_t_GetHeardPosition_00420D00(self);
        if (heardPosition && Vec3DistanceSquared_00415C60(ownPosition, heardPosition) < ENEMY_REACT_DISTANCE_SQ) {
            return 0;
        }
    }

    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, self->leaderId, enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return 1;
    }
    const Vec3* knownPosition = info->position;
    const int32_t sight = info->sightLevel;
    const int32_t hearing = info->hearingLevel;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);

    if (knownPosition) {
        if (sight != LEVEL_NONE && sight >= 1 &&
            Vec3DistanceSquared_00415C60(ownPosition, knownPosition) < ENEMY_REACT_DISTANCE_SQ) {
            return 0;
        }
        if (hearing != LEVEL_NONE && hearing >= 2 &&
            Vec3DistanceSquared_00415C60(ownPosition, knownPosition) < ENEMY_REACT_DISTANCE_SQ) {
            return 0;
        }
    }
    return 1;
}

// True once the ped has been found within 0.1 m of the remembered position at least twice while
// any of its body flags 700 were set. Moving further remembers the new position and starts again.
// @fn 0x00423DA0 eax(ecx)
extern "C" int32_t AIEntity_t_HasStayedInPlace_00423DA0(AIEntity_t* self)
{
    if (Vec3IsZero_0041A300(&self->proximityPosition)) {
        return 0;
    }
    const Vec4* ownPosition = PedPosition(g_AiPeds_006E5A70[self->id]);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->proximityPosition, ownPosition);
    if (Vec3_LengthSquared_0060DA30(&offset) > 0.1f * 0.1f) {
        AT(Vec4, self, 0x138) = *ownPosition;  // proximityPosition and the word after it
        self->proximityPositionSet = 0;
        return 0;
    }

    // Despite its name this field counts how often the ped was found in place.
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped && (PedBodyFlags(ped) & BODY_FLAGS_700)) {
        self->proximityPositionSet++;
    }
    return self->proximityPositionSet >= 2;
}

// Looks for an enemy within 12 m, then within 20 m, and reports it to the leader. It counts as
// clearly seen (level 3) when near, unarmed and in plain sight. One that is only in plain sight, or
// near and unarmed but behind something, gives level 1; any other is not reported.
// @fn 0x00425320 void(ecx)
extern "C" void AIEntity_t_DetectNearbyEnemy_00425320(AIEntity_t* self)
{
    bool clear = true;
    int32_t enemyId = AIEntity_t_FindEnemyInRange_0042F771(self, 0, 12.0f);
    if (!enemyId) {
        enemyId = AIEntity_t_FindEnemyInRange_0042F771(self, 0, 20.0f);
        if (!enemyId) {
            return;
        }
        clear = false;
    }

    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return;
    }
    if (AIEntity_t_IsHoldingWeapon_004204F0(enemy)) {
        clear = false;
    }

    AIEntity_t* own = g_AiEntities_006E5B74[self->id];
    if (!own) {
        return;
    }
    const Vec4* ownPosition = PedPosition(g_AiPeds_006E5A70[own->id]);
    if (!ownPosition) {
        return;
    }
    Vec4 ownEye = *ownPosition;
    ownEye.y += EYE_HEIGHT;

    const Vec4* enemyPosition = PedPosition(g_AiPeds_006E5A70[enemy->id]);
    if (!enemyPosition) {
        return;
    }
    Vec4 enemyEye = *enemyPosition;
    enemyEye.y += EYE_HEIGHT;

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &ownEye, &enemyEye);
    if (ColLine_t_TestWorld_004D5630(&line)) {
        if (!clear) {
            return;
        }
        clear = false;
    }

    GraphNode_t* enemyNode = AIEntity_t_GetCurrentNode_004204B0(enemy);
    if (!enemyNode) {
        return;
    }
    const int32_t leaderId = self->leaderId;
    if (!leaderId) {
        return;
    }

    AITaskParams_t* report = CreateCommand_0046D670(COMMAND_CONTACT);
    AITaskParams_t_SetSenseKind_00427F10(report, 0);
    AITaskParams_t_SetContactLevel_00427980(report, clear ? 3 : 1);
    AITaskParams_t_SetNode_004272B0(report, enemyNode);
    AITaskParams_t_SetPosition_00427460(report, enemyPosition);
    AITaskParams_t_SetSubjectId_00427AB0(report, self->id);
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId, report);
    AIEntity_t_SetEnemyVisible_0043E000(self, enemyId, 1);
}

// ---- Waking, defaults and warping ----

// Wakes the entity, or marks it to be put to sleep, depending on whether an area (the one the
// player is in (?)) reaches the area it stands in or its home area.
// @fn 0x007AE330 void(ecx,s0:b)
extern "C" void AIEntity_t_UpdateActivationByArea_007AE330(AIEntity_t* self, uint8_t areaIndex)
{
    if (self->forcedActive || self->keepAwake) {
        if (!self->isActivated) {
            AIEntity_t_Activate_00421DD0(self);
        }
        return;
    }
    if (self->isDead) {
        return;
    }
    GraphArea_t* area = g_GraphAreas_006DE104 + areaIndex;
    if (!area) {
        return;
    }
    const GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(self);
    if (!node) {
        return;
    }

    int32_t reachable = 0;
    if (self->isActivated) {
        reachable = GraphArea_t_HasAreaId_00415340(area, (int8_t)node->AreaIndex);
    }
    if (!reachable) {
        const GraphNode_t* home = (const GraphNode_t*)AIEntity_t_GetHomeOrFallbackNode_00421180(self);
        if (home) {
            reachable = GraphArea_t_HasAreaId_00415340(area, (int8_t)home->AreaIndex);
        }
    }

    if (self->isActivated && !self->pendingDeactivate) {
        if (!reachable) {
            self->pendingDeactivate = 1;
        }
    } else if (reachable) {
        if (!self->isActivated) {
            AIEntity_t_Activate_00421DD0(self);
        } else {
            self->pendingDeactivate = 0;
        }
    }
}

// Gives every field its default. Does nothing on an entity that is in use.
// @fn 0x00423770 void(ecx)
extern "C" void AIEntity_t_Reset_00423770(AIEntity_t* self)
{
    if (self->active) {
        return;
    }
    self->forcedActive = 0;
    self->isActivated = 1;
    self->pendingDeactivate = 0;
    self->id = 0;
    self->entityInterface = nullptr;
    self->perform = nullptr;
    self->pack = nullptr;
    self->senses = nullptr;
    self->shuttingDown = 0;
    AIEntity_t_ClearSpeechQueue_00421850(self);

    self->viewDistance = 0.0f;
    self->viewDistanceSq = 0.0f;
    self->leaderId = 0;
    self->idleModule = nullptr;
    AT(float, self, 0x264) = g_00686BCC;
    self->enemyReactPending = 0;
    self->reactToEnemies = 1;
    self->reactEnemyId = 0;
    self->reactSpeechPlaying = 0;
    self->reactSpeechHandle = 0;
    self->isDead = 0;
    AT(int32_t, self, 0xD8) = 0;
    self->diedByKill = 0;
    self->scriptWordDC = 0;
    self->idleScripted = 0;
    self->idleScriptedWeapon = 0;
    self->allowCombat = 1;
    self->keepAwake = 0;
    self->enabled = 1;
    self->alertState = 0;
    self->value100 = 0;
    self->onGuard = 0;
    self->debugState = 0x4B;
    AT(int32_t, self, 0x26C) = 0x4B;
    self->wasIncapacitated = 0;
    self->isIncapacitated = 0;
    self->surpriseActive = 0;
    self->tranqReactionBlocked = 0;
    self->surpriseTimer = 0;
    self->timer11C = 0;
    self->gestureActive = 0;
    self->gestureFrame = 0;
    AT(int32_t, self, 0x128) = 0;
    self->enemyReactTimer = 1;
    AIEntity_t_ResetProximity_00421B60(self);

    self->visibleEnemyCount = 0;
    AIEntity_t_ClearVisibleEnemies_00421E90(self);

    self->distanceDefault = -1.0f;
    self->attackSoundFrame = 0;
    self->distanceOverrideA = -1.0f;
    self->lastPainFrame = 0;
    self->distanceOverrideB = -1.0f;
    AT(int32_t, self, 0x1B8) = 0;
    self->lowHealth = 0;
    self->entityHandle = 0;
    self->sightState = 0;
    AT(int32_t, self, 0x1C8) = 0;
    self->executionActive = 0;
    self->turnPending = 0;
    self->turnDone = 0;
    self->turnSpeechHandle = 0;
    self->beingExecuted = 0;
    self->scriptedCountdown = 0;
    self->speechTypeMask = ALL_SPEECH_TYPES;
    self->reactionRequested = 0;
    self->flag1F4 = 0;
    self->reactionTimer = 0;  // reactionTargetId (+1F8) is left as it was
    self->reactionSpeechHandle = 0;
    self->goalFlag204 = 0;
    self->crouchOverride = 0;
    self->goalFlag20C = 0;
    self->weaponDrawnOverride = 0;
    self->lowDetailFrame = 0;
    self->lowDetailVisible = 0;
    AT(int32_t, self, 0x21C) = 0;
    self->allowIdleAim = 1;
    AT(uint8_t, self, 0x22C) = 0;
    self->inEventIdle = 0;
    self->idleAimPlaying = 0;
    self->idleAimBlocked = 0;
    AT(int32_t, self, 0x234) = 0;
    AT(int32_t, self, 0x238) = 0;  // +23C is left as it was
    self->talkFlagA = 0;
    self->talkFlagB = 0;
    self->aimAnimActive = 0;
    self->lookAtActive = 0;
    self->lookAtId = 0;
    self->lookAtTimer = 0;
    AT(int32_t, self, 0x24C) = 0;
    self->useActActive = 0;
    self->playerHitFrame = 0;
    self->flag20Frame = 0;
    self->flag20Value = 0;
    self->meleeExitFrame = 0;
    self->soundReactTimer1000 = 0;
    self->soundLevelReactTimer = 0;
    self->lastLevel = LEVEL_NONE;
    self->soundReactTimer500 = 0;
    AT(int32_t, self, 0xA8) = 0;
    AT(int32_t, self, 0x298) = 0;
    AT(int32_t, self, 0x29C) = 0;
    AT(int32_t, self, 0x2A8) = 0x820;
    AT(int32_t, self, 0x2A4) = 0;
    self->claimedExecution = nullptr;
    self->scriptPercent = 50;
}

// Puts the ped at its home node, unless the player is too near (noise radius + 4 m) to where it is
// now or to the node, or a hunter is within 3 m of the node.
// @fn 0x00424310 void(ecx,s0,s1)
extern "C" void AIEntity_t_WarpHome_00424310(AIEntity_t* self, const Vec3* position, void* homeNode)
{
    const float radius = (float)((double)g_MaxNoiseRadius_006A5688 + 4.0);
    const float radiusSq = radius * radius;

    AIEntity_t* player = g_PlayerAiEntity_006E5B7C;
    if (!player) {
        return;
    }
    const Vec4* playerPosition = PedPosition(g_AiPeds_006E5A70[player->id]);
    if (!playerPosition) {
        return;
    }
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, playerPosition, position);
    if (radiusSq > Vec3_LengthSquared_0060DA30(&offset)) {
        return;
    }
    const Vec4* homePosition = (const Vec4*)homeNode;  // a node starts with its position
    if (radiusSq > Vec3DistanceSquared_00415C60(playerPosition, homePosition)) {
        return;
    }
    if (cAI_Manager_t_IsPlayerListEntityNear_00431B60(homePosition, 3.0f)) {
        return;
    }

    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    CAutoPed_StopAct_0051CD20(ped);
    Vec4 target = *homePosition;
    CallThis<void>(VFUNC(ped, 0x3C), ped, &target, 1);
    CCharacterPhysics_ClearHitHistory_0058B910(ped->physics);
}

// ---- Being seen ----

// Every 7 to 11 frames checks whether a lit entity can be seen from the camera, and while it can
// keeps its ped fully alert. A ped in targeting state 1 or 2 is always kept alert, unless +21C is set.
// @fn 0x00423A00 void(ecx)
extern "C" void AIEntity_t_UpdateLitVisibility_00423A00(AIEntity_t* self)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    if ((ped->targetingState == 2 || ped->targetingState == 1) && !AT(int32_t, self, 0x21C)) {
        CAutoPed_RaiseAlertLevelByte_0051D850(ped, FULL_ALERT);
        return;
    }

    if (!AIEntity_t_IsLitWhenFlagged_00422510(self)) {
        self->lowDetailFrame = 0;
        self->lowDetailVisible = 0;
        return;
    }
    // Until the next check is due the last answer holds.
    if (self->lowDetailFrame > g_AiFrameCounter_0075F71C) {
        if (self->lowDetailVisible) {
            CAutoPed_RaiseAlertLevelByte_0051D850(ped, FULL_ALERT);
        }
        return;
    }
    const uint32_t delay = (uint32_t)Random_00401000() % 5 + 7;
    self->lowDetailFrame = g_AiFrameCounter_0075F71C + delay;

    const Vec4* cameraPosition = FramePosition(g_Camera_00789488->frame);
    const Vec4* pedPosition = PedPosition(ped);
    if (!cameraPosition || !pedPosition) {
        self->lowDetailVisible = 0;
        return;
    }
    Vec4 eye = *pedPosition;
    eye.y += EYE_HEIGHT;
    if (IsLineBlocked_00416420(&eye, cameraPosition, true)) {
        self->lowDetailVisible = 0;
        return;
    }
    self->lowDetailVisible = 1;
    CAutoPed_RaiseAlertLevelByte_0051D850(ped, FULL_ALERT);
}

// ---- Scripted poses, animations and speech ----

// Puts the entity under script control while idle, or releases it. With `useWeapon` the ped also
// drops what it is doing and stands, ready for the weapon pose.
// @fn 0x007AD9C0 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetIdleScripted_007AD9C0(AIEntity_t* self, int32_t scripted, int32_t useWeapon)
{
    const int32_t usedWeapon = self->idleScriptedWeapon;
    self->idleScripted = scripted;
    self->idleScriptedWeapon = 0;

    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped) {
        return;
    }
    if (!scripted) {
        if (usedWeapon && !AT(int32_t, self, 0x23C) && self->allowCombat) {
            CAutoPed_ClearFlags18_0043097C(ped);
        }
        return;
    }

    self->idleScriptedWeapon = useWeapon;
    if (!useWeapon || usedWeapon || AT(int32_t, self, 0x23C) || !self->allowCombat || self->surpriseActive) {
        return;
    }
    AIEntity_t_EndPedGrapple_007AD5D0(self);
    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = 0;
    CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, 2);
    CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 0);
    ped->autoPedFlags |= PED_SCRIPTED | PED_FLAG_10;
    CAutoPed_StopAct_0051CD20(ped);
    CAutoPed_SetTarget_0051EC10(ped, nullptr);
}

// Builds the command that plays an animation asked for by a script.
static AITaskParams_t* CreateScriptAnimCommand(int32_t isActionAnim, int32_t animId, float loopTime)
{
    const int32_t hasLoopTime = loopTime < 0.0f ? 0 : 1;

    // As in the original, running out of memory is only half handled: the writes below need it.
    AIAnimData_t* anim = (AIAnimData_t*)Mem_Alloc_00580ED0(sizeof(AIAnimData_t));
    if (anim) {
        anim->isActionAnim = 0;
        anim->hasLoopTime = 0;
    }
    anim->isActionAnim = isActionAnim;
    anim->animId = animId;
    anim->hasLoopTime = hasLoopTime;
    anim->loopTime = loopTime;

    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_PLAY_ANIM);
    AITaskParams_t_SetAnimData_00428040(command, anim);
    AITaskParams_t_SetAnimWaitMode_004278B0(command, 1);
    AITaskParams_t_SetAnimPurpose_00427840(command, ANIM_PURPOSE_SCRIPT);
    return command;
}

// Finds an animation by name, first among the action animations, then among the TAT ones.
// Returns a negative id when there is none.
static int32_t FindScriptAnim(AIEntity_t* self, const char* name, int32_t* isActionAnim)
{
    *isActionAnim = 1;
    int32_t animId = FindActionAnimByName_00417A00(self, name);
    if (animId < 0) {
        *isActionAnim = 0;
        animId = FindTatAnimByName_00452DF0(self, name);
    }
    return animId;
}

// Plays an animation by name on an idle entity. A negative loop time means none.
// @fn 0x004249C0 void(ecx,s0,s1)
extern "C" void AIEntity_t_PlayAnim_004249C0(AIEntity_t* self, const char* animName, float loopTime)
{
    if (self->isDead || !AIEntity_t_IsInIdleState_00421150(self)) {
        return;
    }
    int32_t isActionAnim;
    const int32_t animId = FindScriptAnim(self, animName, &isActionAnim);
    if (animId < 0) {
        return;
    }
    AITaskParams_t* command = CreateScriptAnimCommand(isActionAnim, animId, loopTime);
    AIEntity_t_SaySpeechWithParams0A_004218F0(self, self->id, command, 0);
    self->scriptPercent = 0;
}

// Says one of the "specific" speeches while playing an animation, on an idle entity.
// @fn 0x00424AA0 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_PlaySpecificSpeechWithAnim_00424AA0(AIEntity_t* self, int32_t speechIndex,
                                                             const char* animName, float loopTime)
{
    if (self->isDead || !AIEntity_t_IsInIdleState_00421150(self) || !self->perform) {
        return;
    }
    int32_t isActionAnim;
    const int32_t animId = FindScriptAnim(self, animName, &isActionAnim);
    if (animId < 0) {
        return;
    }
    AITaskParams_t* command = CreateScriptAnimCommand(isActionAnim, animId, loopTime);
    AIEntity_t_SaySpeechWithParams0A_004218F0(self, self->id, command, speechIndex + SPEECH_TYPE_SPECIFIC_0);
}

// ---- Reactions ----

// Starts the reaction to a tranquiliser dart: the ped stops, stands and plays the animation with
// its line. Returns 0 when the entity cannot react.
// @fn 0x00425050 eax(ecx)
extern "C" int32_t AIEntity_t_StartTranqReaction_00425050(AIEntity_t* self)
{
    if (self->tranqReactionBlocked || self->beingExecuted || self->isDead) {
        return 0;
    }
    AITaskParams_t* command = CreateCommand_0046D670(COMMAND_PLAY_ANIM);

    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped) {
        CAutoPed_StopAct_0051CD20(ped);
        CAutoPed_SetTarget_0051EC10(ped, nullptr);
        if (!AT(int32_t, self, 0x23C) && self->allowCombat && !self->idleScriptedWeapon) {
            AIEntity_t_EndPedGrapple_007AD5D0(self);
            ped->prevMoveMode = ped->moveMode;
            ped->moveMode = 0;
            if (!(PedBodyFlags(ped) & BODY_FLAG_40)) {
                CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, 2);
            }
            CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 0);
            ped->autoPedFlags |= PED_SCRIPTED | PED_FLAG_10;
        }
    }

    AITaskParams_t_SetAnimPurpose_00427840(command, ANIM_PURPOSE_TRANQ);
    AITaskParams_t_SetAnimWaitMode_004278B0(command, 0);
    AITaskParams_t_SetDuration_00427C80(command, 20);
    AITaskParams_t_SetPhrase_0044895C(command, 0x44);
    AIEntity_t_SaySpeechWithParams0E_007AE550(self, self->id, command);

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->surpriseTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-4);
    if (ped) {
        ped->autoPedFlags |= PED_FLAG_10;
    }
    self->surpriseActive = 1;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Runs the delayed reaction to a target. While flag1F4 is set the entity waits for its speech to
// end; then a reaction is requested, and it calls out that it joins the attack.
// @fn 0x00425210 void(ecx)
extern "C" void AIEntity_t_UpdateDelayedReaction_00425210(AIEntity_t* self)
{
    if (!self->reactionRequested) {
        if (!self->flag1F4 || !self->reactionTargetId) {
            return;
        }
        if (AIEntity_t_TakeReactionSpeechFinished_007AD630(self)) {
            self->reactionRequested = 1;
            self->flag1F4 = 0;
            self->reactionTimer = 0;
            AIEntity_t_UpdateDelayedReaction_00425210(self);
            return;
        }
        // The wait lasts as long as the target is noticed, and one timer length more.
        if (AIEntity_t_GetSightLevel_00420CD0(self, self->reactionTargetId) != LEVEL_NONE) {
            AIEntity_t_StartReactionTimer_00422490(self);
            return;
        }
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(self->reactionTimer)) {
            self->flag1F4 = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    if (self->flag1F4 || !self->reactionTargetId) {
        self->reactionRequested = 0;
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->reactionTimer)) {
        AIEntity_t_SayJoinAttack_004244E0(self);
    } else {
        self->reactionRequested = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Lets an entity react to an execution going on near it. One that faces the player within 15
// degrees first plays a reaction, held still until the speech is over; one within 50 degrees just
// stops fighting. When the execution ends, combat and movement are given back.
// @fn 0x004256E0 void(ecx)
extern "C" void AIEntity_t_UpdateExecutionReaction_004256E0(AIEntity_t* self)
{
    if (self->beingExecuted) {
        return;
    }

    if (self->executionActive) {
        if (!self->perform) {
            self->executionActive = 0;
            self->turnPending = 0;
            self->turnDone = 0;
            return;
        }
        if (!self->allowCombat) {
            return;
        }
        if (self->turnPending) {
            if (cAI_UniqueIdManager_t_IsFinished_0043AF00(g_AiUniqueIdManager_006E7250, self->turnSpeechHandle)) {
                self->turnSpeechHandle = 0;
                self->turnPending = 0;
                self->turnDone = 1;
                AIEntity_t_SetAllowCombat_007ADB30(self, 0);
            }
            return;
        }

        const float angle = (float)fabs(AIEntity_t_GetAngleToEntity_004229C0(self, PLAYER_ENTITY_ID));
        if (!(angle <= 50.0f)) {
            return;
        }
        if (!self->reactToEnemies || self->turnDone || !(angle <= 15.0f)) {
            self->turnDone = 1;
            AIEntity_t_SetAllowCombat_007ADB30(self, 0);
            return;
        }
        self->turnPending = 1;
        AIEntity_t_PlayExecutionReaction_004CCBB0(self);
        CAutoPed* ped = g_AiPeds_006E5A70[self->id];
        if (ped) {
            AT(int32_t, ped->m_pAim, 0x13C) = 0;
            AT(int32_t, ped->m_pAim, 0x144) = 0;
            AT(int32_t, ped->m_pAim, 0x15C) = 1;
            CPedTorsoAnim_t_StartHold_00491F50(ped->m_pTorsoAnim);
            CAutoPed_ClearAiRunFlags_0051E7C0(ped);
        }
        return;
    }

    // The execution is over.
    if (self->turnDone) {
        self->turnSpeechHandle = 0;
        self->turnPending = 0;
        self->turnDone = 0;
        AIEntity_t_SetAllowCombat_007ADB30(self, 1);
        return;
    }
    if (!self->turnPending) {
        return;
    }
    if (!cAI_UniqueIdManager_t_IsFinished_0043AF00(g_AiUniqueIdManager_006E7250, self->turnSpeechHandle)) {
        return;
    }
    self->turnSpeechHandle = 0;
    self->turnPending = 0;
    self->turnDone = 0;
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped) {
        AT(int32_t, ped->m_pAim, 0x13C) = 1;
        AT(int32_t, ped->m_pAim, 0x144) = 1;
        AT(int32_t, ped->m_pAim, 0x15C) = 0;
        CAutoPed_SetAiRunFlags_0051D490(ped);
    }
}
