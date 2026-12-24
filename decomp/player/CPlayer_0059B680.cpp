// CPlayer: heartbeat sound, holding an execution (gesture and prompts), touching and being hit by others,
// fitting an execution victim into the space available, looking for a drop ahead and line of sight to a ped.
#include <float.h>
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/ExecutionPrompt_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/SaveProfile_t.h"

enum : int32_t {
    // CAutoPed::actState
    ACTSTATE_11 = 0x11,  // (?) fighting blind
    ACTSTATE_15 = 0x15,  // (?) fighting blind
    ACTSTATE_DEAD = 0x1B,

    // CPedBodyAnim_t states
    BODYSTATE_27 = 0x27,
    BODYSTATE_45 = 0x45,  // the player cannot be hit in it

    // CPed::executionState
    EXECUTION_STATE_3 = 3,
    EXECUTION_STATE_ENVIRONMENT = 4,
    EXECUTION_STATE_5 = 5,

    FIRST_ENVIRONMENT_WEAPON = 0x2E,  // execution "weapon" numbers of the environmental executions start here
    HIGHEST_EXECUTION_LEVEL = 3,
    BUTTON_STATE_SHOWN = 1,
    BUTTON_STATE_MATCHED = 3,

    WEAPON_CLASS_AMMO = 3,
    HIT_ENTITY = 8,  // ColResult_t::hitKind
    BONE_ROOT = 1000,

    SOUND_HEARTBEAT_1 = 0x19,
    SOUND_HEARTBEAT_2 = 0x1A,
    AI_SOUND_PLAYER_HIT = 0x19,
};

enum : uint32_t {
    CLASS_PED_BITS = 0x7,         // all three set in CEntity::classFlags: a character
    PED308_FLAG_200 = 0x200,
    PLACEMENT_SKIP_CLASSES = 0x3210,  // entity classes the collision tests here ignore
};

static const int MAX_CONTACT_TRIES = 21;
static const float FULL_TURN_TRIES = 18.0f;  // turns of 10 degrees more each time
static const float NEAR_ZERO = 1e-5f;

extern "C" {
extern float g_FrameTime_006ECE68;       // seconds
extern uint32_t g_GameTimeMs_006ECE6C;
extern const Vec4 g_AxisY_006B3228;
extern Vec4 g_ZeroVector_0076CAC0;
extern uint8_t g_AiSoundManager_006E4B28[];
extern int32_t g_CutsceneRunning_0078D584;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern ColResult_t** g_QueryResults_00705268;
extern int32_t g_IgnoreStreaming_00704FF4;  // treat the whole world as loaded

// Heartbeat settings
extern float g_HeartbeatBaseInterval_006F9010;
extern float g_HeartbeatMinStamina_006F9014;
extern float g_HeartbeatMinPace_006F9018;
extern float g_MaxStress_006F901C;
extern float g_HeartbeatFactorAfterSecond_006F9020;
extern float g_HeartbeatFactorAfterFirst_006F9024;
extern float g_StressDecayRate_006F9038;
extern float g_HeartbeatStressThreshold_006F903C;
extern float g_HeartbeatStressSpeedup_006F9040;
extern float g_HeartbeatStressJitter_006F9044;

extern float g_NextHeartbeatTime_0076E5E0;  // seconds
extern int32_t g_HeartbeatSecondHalf_0076E5F0;

float CPlayer_GetStressLevel_0059B5C0(CPlayer* self);
float RandomFloat_00401040();
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t soundEntity, word_t sound, float volume);
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x005941B0 void(ecx,s0)
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00527320 eax(ecx)
int32_t CWeaponCollectable_GetAnimGroup_00527320(CWeaponCollectable* self);
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// @abi 0x005B5B60 eax(ecx,s0,s1,s2)
ExecutionPrompt_t* ExecutionData_t_GetPrompt_005B5B60(ExecutionData_t* self, word_t weapon, word_t level, word_t index);
// @abi 0x005B5BC0 void(ecx)
void ExecutionData_t_HidePrompts_005B5BC0(ExecutionData_t* self);
// @abi 0x005B5D60 void(ecx,s0,s1)
void ExecutionData_t_ShowPrompts_005B5D60(ExecutionData_t* self, int32_t weapon, int32_t level);
// @abi 0x005B5BF0 eax(ecx)
int32_t ExecutionPrompt_t_GetGesture_005B5BF0(ExecutionPrompt_t* self);
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x0055A230 al(ecx,s0,s1)
bool HudManager_t_SetExecutionButtonState_0055A230(HudManager_t* self, int32_t index, int32_t state);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const Vec4* a, const Vec4* b);
// @abi 0x004202B0 void(s0,s1,s2)
void ClampFloat_004202B0(float* value, float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);

// @abi 0x00501970 void(ecx,s0)
void CPed_FallAwayFrom_00501970(CPed* self, const Vec4* position);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x0050BC10 eax(ecx,s0,s1)
int32_t CPed_IgnoreCollisionWith_0050BC10(CPed* self, ColResult_t* contact, CEntity* other);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x0051D620 eax(ecx,s0,s1,s2)
int32_t CAutoPed_RegisterAttacker_0051D620(CAutoPed* self, CShot* shot, float damage, CAutoPed* attacker);
// @abi 0x0051E740 void(ecx,s0)
void CAutoPed_SetBlindCombatParam_0051E740(CAutoPed* self, void* hitPed);
// @abi 0x004F73C0 eax(ecx)
int32_t Damage_IsKind1To3_004F73C0(void* self);
// @abi 0x005FE480 eax(ecx,s0)
Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out);
void NullStub_004E1150();

// @abi 0x004DBA10 void(ecx,s0)
void ColSphereList_t_Alloc_004DBA10(ColSphereList_t* self, uint32_t count);
// @abi 0x004A17C0 eax(ecx,s0)
void* CSphere_t_operatorAssign_004A17C0(ColSphere_t* self, const CSphere_t* other);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x004D1170 eax(ecx,s0)
CColData* CColData_Constructor_004D1170(CColData* self, Matrix* matrix);
// @abi 0x007D8D10 eax(ecx)
ColArchetype_t* ColArchetype_t_Constructor_007D8D10(ColArchetype_t* self);
// @abi 0x007D8DA0 void(ecx,s0)
void CColData_SetArchetype_007D8DA0(CColData* self, ColArchetype_t* archetype);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D0FF0 void(ecx)
void CColData_InvalidateTransforms_004D0FF0(CColData* self);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
void ClearQueryResults_004DD7B0();
// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, word_t index);
// @abi 0x004DE920 eax(ecx,s0,s1)
int32_t ColSphere_t_FindAllHits_004DE920(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x004DB7D0 eax(ecx,s0)
int32_t ColSphereList_t_TestAnything_004DB7D0(ColSphereList_t* self, uint32_t skipClasses);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x0057F590 void(ecx,s0)
void Matrix_PostMultiply_0057F590(Matrix* self, const Matrix* other);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D5630 eax(ecx)
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D56C0 eax(ecx,s0,s1)
int32_t ColLine_t_HitWorldClosest_004D56C0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D60F0 eax(ecx,s0,s1,s2,s3)
int32_t ColLine_t_FindEntityHit_004D60F0(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance,
                                         int32_t boundsOnly);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Matrix* LocalMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

static inline Vec4* Position(const CEntity* entity)
{
    return Row(LocalMatrix(entity), 3);
}

// A Vec3 field together with the unused fourth float behind it
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline float Clamp01(float value)
{
    if (value < 0.0f) {
        return 0.0f;
    }
    return value > 1.0f ? 1.0f : value;
}

static inline float FrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline bool IsNearZero(const Vec4& v)
{
    return __builtin_fabsf(v.x) <= NEAR_ZERO && __builtin_fabsf(v.y) <= NEAR_ZERO && __builtin_fabsf(v.z) <= NEAR_ZERO;
}

static inline void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static inline ExecutionData_t* GetExecutionData()
{
    if (!g_ExecutionData_0077B4DC) {
        ExecutionData_t* memory = (ExecutionData_t*)Mem_Alloc_00580ED0(sizeof(ExecutionData_t));
        g_ExecutionData_0077B4DC = memory ? ExecutionData_t_Ctor_005B5AD0(memory) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

// Beats faster and less regularly the higher the stress is, and slower with more stamina; gets louder as
// health goes down. The two halves of a beat are separate sounds.
// @fn 0x0059B680 void(ecx)
extern "C" void CPlayer_UpdateHeartbeat_0059B680(CPlayer* self)
{
    if (self->actState == ACTSTATE_DEAD) {
        return;
    }

    float decayed = (float)(self->stress - (double)FrameTime() * g_StressDecayRate_006F9038);
    self->stress = decayed;
    if (decayed < 0.0f) {
        self->stress = 0.0f;
    }
    float stress = CPlayer_GetStressLevel_0059B5C0(self);
    self->stress = stress;

    float pace = self->stamina;
    if (g_HeartbeatMinStamina_006F9014 > pace) {
        pace = g_HeartbeatMinStamina_006F9014;
    }

    float volume = (float)(self->health / (double)(uint32_t)((CTypeData*)self->typeData)->hitPoints);
    volume = (float)(1.0 - volume);
    volume = (float)((double)volume * volume);
    volume = (float)(volume * (double)0.8f);

    float jitter = 1.0f;
    float threshold = g_HeartbeatStressThreshold_006F903C;
    if (threshold < stress) {
        float perUnit = (float)(1.0 / ((double)g_MaxStress_006F901C - threshold));
        float excess = Clamp01((float)(((double)stress - threshold) * perUnit));
        float speedup = (float)(1.0 - (double)g_HeartbeatStressSpeedup_006F9040 * excess);
        speedup = Clamp01((float)((double)speedup * speedup));
        pace = (float)((double)speedup * pace);

        float jitterScale = g_HeartbeatStressJitter_006F9044;
        double random = RandomFloat_00401040();
        float deviation = (float)(random + random - 1.0);
        deviation = (float)pow(deviation, 3.0);
        jitterScale = (float)((double)jitterScale * excess);
        jitter = (float)((double)deviation * jitterScale + 1.0);
    }
    if (g_HeartbeatMinPace_006F9018 > pace) {
        pace = g_HeartbeatMinPace_006F9018;
    }

    if (!(0.0f < self->health)) {
        return;
    }
    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    if (!(g_NextHeartbeatTime_0076E5E0 < now)) {
        return;
    }
    float interval = g_HeartbeatBaseInterval_006F9010;
    float factor;
    if (g_HeartbeatSecondHalf_0076E5F0 == 0) {
        factor = g_HeartbeatFactorAfterFirst_006F9024;
        cDMAudio_PlayOneShot_004C5400((word_t)self->soundEntityId, SOUND_HEARTBEAT_1, volume);
    } else {
        factor = g_HeartbeatFactorAfterSecond_006F9020;
        cDMAudio_PlayOneShot_004C5400((word_t)self->soundEntityId, SOUND_HEARTBEAT_2, volume);
    }
    interval = (float)((double)interval * factor);
    g_HeartbeatSecondHalf_0076E5F0 ^= 1;
    g_NextHeartbeatTime_0076E5E0 = (float)((double)interval * pace * jitter + now);
}

// While the execute button is held: stands still, asks for the mouse gesture of this weapon and level and
// shows its prompts. Without gestures (SaveProfile_t::execType 0) it only marks the gesture as started.
// @fn 0x0059B9C0 void(ecx)
extern "C" void CPlayer_UpdateExecutionHold_0059B9C0(CPlayer* self)
{
    self->executionHoldTime = (float)((double)self->executionHoldTime + FrameTime());
    AT(int32_t, self, 0x4E4) = 0;
    AT(int32_t, self, 0x4E8) = 0;
    AT(int32_t, self, 0x59C) = 0;
    AT(int32_t, self, 0x548) = 1;
    AT(int32_t, self, 0x4D8) = 0;
    if (g_SaveProfile_007604B0->execType == 0 && self->executionHoldStarted == 0) {
        self->gestureStarted = true;
        return;
    }

    MouseGesture_t* gesture = MouseGesture_t_GetInstance_00594420();
    int32_t weapon;
    if (self->executionState == EXECUTION_STATE_ENVIRONMENT) {
        EnvironmentalExecution* execution = (EnvironmentalExecution*)((CHunter*)self->executionTarget)->envExecution;
        if (!execution) {
            return;
        }
        weapon = execution->executionType + FIRST_ENVIRONMENT_WEAPON;
    } else {
        weapon = CWeaponCollectable_GetAnimGroup_00527320(
            (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self));
    }
    self->executionWeapon = weapon;

    int32_t level = CPlayer_GetExecutionLevel_00599840(self);
    if (self->executionState == EXECUTION_STATE_5) {
        level = HIGHEST_EXECUTION_LEVEL;
    }

    ExecutionPrompt_t* prompt = ExecutionData_t_GetPrompt_005B5B60(GetExecutionData(), weapon, level, 0);
    if (gesture->matched) {
        bool alreadyStarted = self->executionHoldStarted != 0;
        self->gestureStarted = true;
        self->gestureMatched = true;
        if (!alreadyStarted) {
            HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), 0, BUTTON_STATE_MATCHED);
        }
        self->executionHoldStarted = 1;
        MouseGesture_t_SetGesture_005941B0(gesture, 0);
        AT(float, self, 0x1158) = 0.0f;
        AT(float, self, 0x115C) = 0.0f;
    } else if (!self->gestureStarted) {
        bool wrongGesture = self->executionHoldTime == 0.0f;
        if (!wrongGesture) {
            int32_t current = gesture->gesture;
            wrongGesture = current != ExecutionPrompt_t_GetGesture_005B5BF0(prompt);
        }
        if (wrongGesture) {
            MouseGesture_t_SetGesture_005941B0(gesture, ExecutionPrompt_t_GetGesture_005B5BF0(prompt));
        }
    }

    // Once the gesture has started the level no longer changes.
    if (self->gestureLevel != level && self->gestureStarted) {
        level = self->gestureLevel;
    }
    if (!GetExecutionData()->started || self->gestureLevel != level) {
        ExecutionData_t_HidePrompts_005B5BC0(g_ExecutionData_0077B4DC);
        ExecutionData_t_ShowPrompts_005B5D60(GetExecutionData(), weapon, level);
        int32_t button = self->executionHoldStarted;
        HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), button, BUTTON_STATE_SHOWN);
        self->gestureLevel = level;
    }
}

// Contact with another entity; nonzero if the collision is to be ignored. The player can leave burnt objects
// he is standing in, and an execution or his lock target does not push him.
// @fn 0x0059D3C0 eax(ecx,s0,s1)
extern "C" int32_t CPlayer_OnTouchEntity_0059D3C0(CPlayer* self, ColResult_t* contact, CEntity* other)
{
    if (!other) {
        return CPed_IgnoreCollisionWith_0050BC10(self, contact, other);
    }

    CTypeData* typeData = (CTypeData*)other->typeData;
    const char* model = typeData->modelLen != 0 ? (const char*)typeData->model : nullptr;
    if (model && (strncmp(model, "burned_car", 11) == 0 || strncmp(model, "Burn_PointPapers_Burnt", 23) == 0)) {
        Vec4 away = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&away, Position(self), Position(other));
        Vec4 velocity = {self->moveVelocity[0], self->moveVelocity[1], self->moveVelocity[2], self->moveVelocity[3]};
        if (Vec3IsZero_0041A300(&away)) {
            return 1;
        }
        if (!Vec3IsZero_0041A300(&velocity)) {
            Vec3Normalise_0041A840(&away);
            Vec3Normalise_0041A840(&velocity);
            float angle = AngleBetweenVectorsDeg_00422760(&away, &velocity);
            if (90.0f > angle) {
                return 1;
            }
        }
    }

    if ((other->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS) {
        CPed* ped = (CPed*)other;
        if (self->m_pBodyAnim->currentState == BODYSTATE_27 && AT(uint8_t, self, 0x6A8) == 0 &&
            !(self->health <= 0.0f) && (ped->flags308 & PED308_FLAG_200) != PED308_FLAG_200) {
            CPed_FallAwayFrom_00501970(ped, Position(self));
        }

        CEntity* hitEntity = contact->hitKind == HIT_ENTITY ? contact->entity : nullptr;
        if ((hitEntity == self && CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0 &&
             IsValue150InRange_007C1630(self->m_pBodyAnim) == 0) ||
            other == self->target) {
            contact->noResponse = 1;
        }

        int32_t state = self->executionState;
        if (state == EXECUTION_STATE_ENVIRONMENT || state == EXECUTION_STATE_3 || state == EXECUTION_STATE_5 ||
            AT(int32_t, self, 0x12FC) != 0) {
            Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&offset, Position(self), Position(other));
            if (Vec3_LengthSquared_0060DA30(&offset) > 0.36f) {
                AT(int32_t, self, 0x12FC) = 1;
                return 1;
            }
        }
    }
    return CPed_IgnoreCollisionWith_0050BC10(self, contact, other);
}

// A shot or blow hits the player. Returns what CAutoPed_RegisterAttacker says, 0 if he cannot be hit now.
// @fn 0x0059DAB0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPlayer_OnHit_0059DAB0(CPlayer* self, CShot* shot, float damage, word_t)
{
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (body->currentState == BODYSTATE_45 || body->requestedState == BODYSTATE_45 || g_CutsceneRunning_0078D584 != 0) {
        return 0;
    }

    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, AI_SOUND_PLAYER_HIT, self, 1, 1);
    if (CWeapon_GetClass_00603490(shot->weapon) != WEAPON_CLASS_AMMO) {
        CPlayer_StopFreeLook_00598EB0(self);
    }
    CAutoPed* attacker = (CAutoPed*)shot->weapon->ped;
    int32_t result = CAutoPed_RegisterAttacker_0051D620(self, shot, damage, attacker);
    if (attacker && (attacker->actState == ACTSTATE_11 || attacker->actState == ACTSTATE_15)) {
        CAutoPed_SetBlindCombatParam_0051E740(attacker, self);
    }

    CPed* lastAttacker = (CPed*)static_cast<CPed*>(self)->lastAttacker;  // the one at +0x2A0, not CAutoPed's at +0xFB4
    if (result == 0 || !lastAttacker) {
        return result;
    }

    // Direction the hit came from: degrees from ahead, 180 to 360 on the side matrix row 0 points to.
    // Only a removed debug call used it.
    Vec4 toAttacker = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 difference;
    if (Damage_IsKind1To3_004F73C0(shot->typeData)) {
        toAttacker = *Vec3Sub_00415CA0(&difference, Position(lastAttacker), Position(self));
    } else {
        Vec4 origin;
        toAttacker = *Vec3Sub_00415CA0(&difference, CShot_GetOrigin_005FE480(shot, &origin), Position(self));
    }
    if (Vec3_LengthSquared_0060DA30(&toAttacker) != 0.0f) {
        Vec3Normalise_0041A840(&toAttacker);
    }
    float angle = Vec3_Dot_0060D8E0(Row(LocalMatrix(self), 2), &toAttacker);
    ClampFloat_004202B0(&angle, -1.0f, 1.0f);
    angle = (float)(ACos_004226E0(angle) * 180.0 / (double)3.1415927410125732f);
    if (angle != 0.0f && Vec3_Dot_0060D8E0(Row(LocalMatrix(self), 0), &toAttacker) > 0.0f) {
        angle = (float)(360.0 - angle);
    }
    NullStub_004E1150();  // the original passes (int)(angle / 45), the eighth of the circle; the stub ignores it
    return result;
}

// Builds the collision used to find room for an execution: a sphere for the player, one for the victim at 0.7
// of `offset` and one behind the player, placed at `matrix`.
// @fn 0x0059EC40 void(ecx,s0,s1)
extern "C" void CPlayer_CreatePlacementCollision_0059EC40(CPlayer* self, const Vec4* offset, Matrix* matrix)
{
    ColSphereList_t* spheres = (ColSphereList_t*)Mem_Alloc_00580ED0(sizeof(ColSphereList_t));
    if (spheres) {
        *spheres = {};
    }
    Vec3_Length_0060DA40(offset);  // result unused in the original as well
    ColSphereList_t_Alloc_004DBA10(spheres, 3);

    CSphere_t sphere = {};
    Whole(sphere.centre) = {0.0f, 1.1f, 0.0f, 0.0f};
    sphere.radius = 1.05f;
    sphere.radiusSquared = 1.1024998426437378f;
    CSphere_t_operatorAssign_004A17C0(&spheres->spheres[0], &sphere);

    Vec4 height = {0.0f, 1.1f, 0.0f, 0.0f};
    Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&reach, offset, 0.7f);
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&centre, &reach, &height);
    Whole(sphere.centre) = centre;
    sphere.radius = 0.8f;
    sphere.radiusSquared = 0.64000004529953f;
    CSphere_t_operatorAssign_004A17C0(&spheres->spheres[1], &sphere);

    Whole(sphere.centre) = {0.0f, 1.1f, -1.0f, 0.0f};
    sphere.radius = 0.8f;
    sphere.radiusSquared = 0.64000004529953f;
    CSphere_t_operatorAssign_004A17C0(&spheres->spheres[2], &sphere);

    ColSphere_t* bound = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
    if (bound) {
        *bound = {};
    }
    AT(ColSphere_t*, self, 0x132C) = bound;
    Whole(bound->centre) = {0.0f, 1.1f, 0.0f, 0.0f};
    bound->radius = 4.0f;
    bound->radiusSq = 16.0f;

    Matrix* ownMatrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (ownMatrix) {
        *ownMatrix = {};
        ownMatrix->m[3][3] = 1.0f;
    }
    self->placementBuffer = ownMatrix;
    Matrix_t_operatorAssign_004ADEE0(ownMatrix, matrix);

    CColData* colData = (CColData*)Mem_Alloc_00580ED0(sizeof(CColData));
    self->placementColData = colData ? CColData_Constructor_004D1170(colData, (Matrix*)self->placementBuffer) : nullptr;
    ColArchetype_t* shapes = (ColArchetype_t*)Mem_Alloc_00580ED0(sizeof(ColArchetype_t));
    self->placementShapes = shapes ? ColArchetype_t_Constructor_007D8D10(shapes) : nullptr;
    self->placementShapes->spheres = spheres;
    self->placementShapes->boundSphere = AT(ColSphere_t*, self, 0x132C);

    CColData_SetArchetype_007D8DA0(self->placementColData, self->placementShapes);
    CColData_SetMatrix_004D0DF0(self->placementColData, (Matrix*)self->placementBuffer);
    CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    CColData_SavePreviousPosition_004D2FB0(self->placementColData);
}

static inline int32_t FindFirstSphereHits(CPlayer* self)
{
    ClearQueryResults_004DD7B0();
    ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(self->placementColData->instance->spheres, 0);
    return ColSphere_t_FindAllHits_004DE920(sphere, PLACEMENT_SKIP_CLASSES, 0);
}

// Moves the placement out of whatever its first sphere touches, 0.1 at a time and only sideways if it can.
// Returns false if it still touches something after 21 steps.
// @fn 0x0059F000 al(ecx)
extern "C" bool CPlayer_ResolvePlacementContacts_0059F000(CPlayer* self)
{
    int tries = 0;
    while (FindFirstSphereHits(self) != 0) {
        if (tries++ >= MAX_CONTACT_TRIES) {
            return false;
        }

        if (__builtin_fabsf((*g_QueryResults_00705268)->normal.y) > 0.01f) {
            Vec4* normal = &Whole((*g_QueryResults_00705268)->normal);
            Vec4 original = *normal;
            normal->y = 0.0f;
            if (Vec3_Length_0060DA40(normal) == 0.0f) {
                *normal = original;
            } else {
                NormaliseUnlessZero(normal);
            }
        }

        Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&step, &(*g_QueryResults_00705268)->normal, 0.1f);
        Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&moved, Row((Matrix*)self->placementBuffer, 3), &step);
        *Row((Matrix*)self->placementBuffer, 3) = moved;
        CColData_InvalidateTransforms_004D0FF0(self->placementColData);
        CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    }
    return true;
}

// Turns the placement one way until its spheres touch nothing. `turns` counts the tests made, one more if
// none was free. Each turn is added to the ones before: 10, then 20 more, then 30 more degrees...
// `rotation` is work space; its w column is never reset between turns.
static inline bool TurnUntilFree(CPlayer* self, int direction, Matrix* rotation, Vec4* position, Vec4* forward,
                                 int32_t* turns)
{
    int32_t count = 0;
    do {
        count++;
        ColSphereList_t* spheres = self->placementColData->instance->spheres;
        if (ColSphereList_t_TestAnything_004DB7D0(spheres, PLACEMENT_SKIP_CLASSES) == 0) {
            Matrix* matrix = (Matrix*)self->placementBuffer;
            *position = *Row(matrix, 3);
            *forward = *Row(matrix, 2);
            *turns = count;
            return true;
        }
        Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
        Matrix_SetRotateAxisAngle_0057E440(rotation, &up, (float)(direction * count * 10.0));
        Matrix_PostMultiply_0057F590(rotation, (Matrix*)self->placementBuffer);
        *(Matrix*)self->placementBuffer = *rotation;
        CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    } while ((float)count < FULL_TURN_TRIES);
    *turns = count + 1;
    return false;
}

// Turns the placement both ways to find the smaller turn that fits and stores the resulting position and
// direction. False if neither way does.
// @fn 0x0059F320 al(ecx)
extern "C" bool CPlayer_ResolvePlacementPair_0059F320(CPlayer* self)
{
    Matrix rotation = {};
    rotation.m[3][3] = 1.0f;
    Matrix start = {};
    start.m[3][3] = 1.0f;
    Matrix_t_operatorAssign_004ADEE0(&start, (Matrix*)self->placementBuffer);
    CColData_InvalidateTransforms_004D0FF0(self->placementColData);
    CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    Vec4 position1 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 forward1 = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t turns1;
    bool fits1 = TurnUntilFree(self, 1, &rotation, &position1, &forward1, &turns1);

    Matrix_t_operatorAssign_004ADEE0((Matrix*)self->placementBuffer, &start);
    CColData_InvalidateTransforms_004D0FF0(self->placementColData);
    CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    Vec4 position2 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 forward2 = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t turns2;
    bool fits2 = TurnUntilFree(self, -1, &rotation, &position2, &forward2, &turns2);

    if (!fits1 && !fits2) {
        return false;
    }
    bool useFirst = turns1 < turns2;
    Whole(self->placePosition) = useFirst ? position1 : position2;
    Whole(self->placeDirection) = useFirst ? forward1 : forward2;
    return true;
}

// The original has this inlined where an end point is set (same as ColLine_t_UpdateDirection).
static inline void UpdateLine(ColLine_t* line)
{
    Vec3_Sub_0060D830(&line->Delta, &line->End, &line->Start);
    line->LengthSquared = Vec3_LengthSquared_0060DA30(&line->Delta);
    line->Length = (float)sqrt(line->LengthSquared);
    if (line->Length > 0.0f) {
        Vec3_Scale_0060D860(&line->Direction, &line->Delta, (float)(1.0 / line->Length));
    }
}

// Looks ahead in ten steps for the first place without ground, where a line straight down over 1 unit hits
// nothing and the way there is free. Gives the lower end of that line, or the zero vector.
// @fn 0x0059FB70 eax(ecx,s0)
extern "C" Vec4* CPlayer_FindDropAhead_0059FB70(CPlayer* self, Vec4* out)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);

    Vec4 raise = {0.0f, 0.3f, 0.0f, 0.0f};
    Vec4 top = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&top, Position(self), &raise);
    Vec4 start = top;
    Vec4 down = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 bottom = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&bottom, &top, &down);

    Vec4 step = *Row(LocalMatrix(self), 2);
    if (Vec3_LengthSquared_0060DA30(&step) > 1.0f) {
        NormaliseUnlessZero(&step);
    }

    for (int i = 0; i < 10; i++) {
        Whole(line.Start) = top;
        UpdateLine(&line);
        Whole(line.End) = bottom;
        UpdateLine(&line);
        if (ColLine_t_TestWorld_004D5630(&line) == 0) {
            Whole(line.Start) = start;
            ColLine_t_UpdateDirection_00414CD0(&line);
            Whole(line.End) = top;
            ColLine_t_UpdateDirection_00414CD0(&line);
            if (ColLine_t_TestWorld_004D5630(&line) == 0) {
                *out = bottom;
                return out;
            }
        }
        Vec3_Add_0060D800(&top, &top, &step);
        Vec3_Add_0060D800(&bottom, &bottom, &step);
    }
    *out = g_ZeroVector_0076CAC0;
    return out;
}

// World position of a ped's root bone
static inline Vec4 RootBonePosition(CPed* ped)
{
    Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, BONE_ROOT);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    return *Row(&bone->world, 3);
}

// Empties a result; like the original it leaves the unused word at +0x4C alone.
static inline void ClearResult(ColResult_t* result)
{
    Whole(result->point) = {0.0f, 0.0f, 0.0f, 0.0f};
    Whole(result->normal) = {0.0f, 0.0f, 0.0f, 0.0f};
    result->distance = FLT_MAX;
    result->queryShape = nullptr;
    result->queryShapeType = 0;
    result->hitShape = nullptr;
    result->hitShapeType = 0;
    result->entity = nullptr;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->blocked = 0;
    result->worldAtomic = nullptr;
}

// Is the way from one ped to the other free? Tests five parallel lines: 0.5 to both sides, below, above and
// the middle. Each starts `startDistance` after the first ped and ends `endDistance` before the second. A
// `maxHeight` other than 0 limits the difference in height.
// @fn 0x005A0030 al(s0,s1,s2,s3,s4,s5:b)
extern "C" bool CPlayer_HasLineOfSight_005A0030(CPed* from, CPed* to, float startDistance, float endDistance,
                                                float maxHeight, bool closestHit)
{
    Vec4 fromPosition = RootBonePosition(from);
    Vec4 toPosition = RootBonePosition(to);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &toPosition, &fromPosition);
    if (maxHeight != 0.0f && __builtin_fabsf(direction.y) > maxHeight) {
        return false;
    }
    NormaliseUnlessZero(&direction);
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &direction, &g_AxisY_006B3228);

    const float sideways[5] = {-0.5f, 0.5f, 0.0f, 0.0f, 0.0f};
    const float upwards[5] = {0.0f, 0.0f, -0.5f, 0.5f, 0.0f};
    g_IgnoreStreaming_00704FF4 = 1;
    for (int i = 0; i < 5; i++) {
        Vec4 upOffset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&upOffset, &g_AxisY_006B3228, upwards[i]);
        Vec4 sideOffset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&sideOffset, &right, sideways[i]);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&offset, &sideOffset, &upOffset);

        Vec4 startStep = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&startStep, &direction, startDistance);
        Vec4 shiftedFrom = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&shiftedFrom, &fromPosition, &offset);
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&start, &shiftedFrom, &startStep);

        Vec4 endStep = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&endStep, &direction, endDistance);
        Vec4 shiftedTo = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&shiftedTo, &toPosition, &offset);
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&end, &shiftedTo, &endStep);

        ColLine_t line;
        Whole(line.Start) = start;
        Whole(line.End) = end;
        Whole(line.Delta) = {0.0f, 0.0f, 0.0f, 0.0f};
        Whole(line.Direction) = {0.0f, 0.0f, 0.0f, 0.0f};
        ColLine_t_UpdateDirection_00414CD0(&line);

        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float distance = line.LengthSquared;
        int32_t hit = closestHit ? ColLine_t_HitWorldClosest_004D56C0(&line, &result, &distance)
                                 : ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance);
        if (hit == 0) {
            ClearResult(&result);
            hit = ColLine_t_FindEntityHit_004D60F0(&line, PLACEMENT_SKIP_CLASSES, &result, &distance, 0);
        }
        if (hit != 0) {
            g_IgnoreStreaming_00704FF4 = 0;
            return false;
        }
    }
    g_IgnoreStreaming_00704FF4 = 0;
    return true;
}
