// CPlayer: choosing which hunter to lock on to, starting a weapon execution or a jump execution, and the prompts,
// speed and blood of an execution while it plays.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BloodEvent_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/ExecutionPrompt_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cMusicManager.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FLAG_2000 = 0x2000,  // only peds on screen can be locked on to
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_VISIBLE_TO_PLAYER = 0x8000000,
};

enum : uint32_t {
    ENTITY_FLAG_1 = 0x1,
    ENTITY_ON_SCREEN = 0x11,  // (?) either bit
    ENTITY_FLAG_100 = 0x100,
};

enum : int32_t {
    COLLECTABLE_TYPE_6E = 0x6E,  // locks on like a melee weapon

    BT_DAMAGE = 0x0D,
    BT_KICK = 0x12,
    BT_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BT_WEAPON_SPECIAL = 0x21,
    BT_GRAB = 0x22,
    BT_USE = 0x30,
    BT_WALL_FIRE = 0x37,

    ANIM_NONE = 0x820,
    ANIM_DAMAGE_EXECUTE_FIRST = 0x29C,  // BAT_DAMAGE_EXECUTE_...: the victim's execution animations

    EXECUTE_FAILED_ATTEMPT = 0x28,
    EXECUTE_JUMP_2D = 0x2D,
    ANIM_GROUP_56 = 0x56,

    EXECUTION_NORMAL = 0,
    EXECUTION_ENVIRONMENT = 1,
    EXECUTION_JUMP = 2,

    EVENT_JUMP_ATTACK_SURVIVED = 0x5B,  // (?) sent to the victim when the jump does not kill it
    CHEAT_20 = 0x20,

    MAX_LOCK_CANDIDATES = 20,
    EXECUTION_WEAPONS = 86,
    EXECUTION_LEVELS = 4,
    LEVEL_JUMP = 3,

    GESTURE_8 = 8,
    BUTTON_CURRENT = 1,
    BUTTON_DONE = 3,
};

extern "C" {
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// The constructor of a matrix: zero, with 1 in the last corner.
// @abi 0x00476DE0 eax(ecx)
Matrix* Sub_00476DE0(Matrix* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);

// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);
// Puts the data before the list's cursor.
// @abi 0x005A0CF0 void(ecx,s0)
void ListInsertBefore_005A0CF0(PtrList_t* self, void* data);
// @abi 0x007B7970 eax(ecx,s0)
PtrListNode_t* cLinkedList_t_Append_007B7970(PtrList_t* self, void* data);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FE030 eax(ecx,s0:b)
String_t* String_t_AppendChar_005FE030(String_t* self, char c);

// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00402900 eax(ecx)
int32_t CPedBodyAnim_t_IsFiring_00402900(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x00402C00 eax(s0,s1)
int32_t CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(int32_t kind, int32_t variant);
// @abi 0x00489520 eax(s0)
const char* CPedBodyAnim_t_GetBodyAnimName_00489520(int32_t animId);
// @abi 0x00489540 void(ecx,s0,s1)
void CPedBodyAnim_t_GetBodyStateName_00489540(CPedBodyAnim_t* self, int32_t state, String_t* name);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CAD0 void(ecx,s0,s1,s2,s3:b)
void CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(CPedBodyAnim_t* self, word_t kind, word_t variant,
                                                   float diePoseRotation, uint8_t diePoseFacesDown);
// @abi 0x007CDC00 void(ecx,s0,s1)
void CPedBodyAnim_t_SetStateUseExecute_007CDC00(CPedBodyAnim_t* self, int32_t kind, int32_t variant);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00586440 void(ecx,s0,s1)
void StreamedAnimationManager_AddUser_00586440(Neo_StreamedAnimationManager* self, int32_t index, void* ped);

// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x00533880 eax(ecx,s0)
int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, void* hierarchy, int32_t play);
// @abi 0x00527320 eax(ecx)
int32_t CWeaponCollectable_GetAnimGroup_00527320(CWeaponCollectable* self);
// @abi 0x00527CB0 void(ecx)
void CWeaponCollectable_UpdateExecutionStageClump_00527CB0(CWeaponCollectable* self);
// @abi 0x00527DA0 eax(ecx,s0)
word_t CWeaponCollectable_HasStageClumpBone_00527DA0(CWeaponCollectable* self, word_t stage);
// @abi 0x00527DF0 void(ecx,s0)
void CWeaponCollectable_SwapInStageClump_00527DF0(CWeaponCollectable* self, int32_t stage);

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FAF20 void(ecx,s0)
void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);

// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x005998D0 void(ecx,s0,s1)
void CPlayer_AddExecutionHealth_005998D0(CPlayer* self, int32_t row, int32_t column);
// @abi 0x0059D780 st0(ecx,s0)
float CPlayer_ScoreTarget_0059D780(CPlayer* self, CPed* target);
// @abi 0x0059DA00 void(ecx,s0,s1)
void CPlayer_SetLockTarget_0059DA00(CPlayer* self, CPed* target, float turnTime);
// @abi 0x005A2660 void(ecx,s0,s1,s2)
void CPlayer_GetAimPoint_005A2660(CPlayer* self, CPed* target, Vec4* point, int32_t lockedWithFirearm);
// @abi 0x005A2910 eax(ecx,s0,s1,s2,s3)
int32_t CPlayer_CanTargetPed_005A2910(CPlayer* self, CPed* target, float maxDistance, float maxAngle,
                                      const Vec4* viewPoint);
// @abi 0x005A3DF0 al(ecx,s0,s1)
bool CPlayer_PlaceExecutionTarget_005A3DF0(CPlayer* self, word_t kind, word_t variant);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x005A9440 void(ecx)
void CPlayer_FinishExecutionAnim_005A9440(CPlayer* self);

// @abi 0x005AF950 void(ecx,s0,s1,s2)
void GetCameraParams_005AF950(CPlayer* self, Vec4* position, const Matrix* matrix, int32_t useRequestedState);
// @abi 0x005AEFC0 void()
void Sub_005AEFC0();
// @abi 0x005AEFE0 void()
void Sub_005AEFE0();
// @abi 0x005CAE70 al(ecx,s0,s1,s2:b)
bool FollowCamera_t_SelectPreset_005CAE70(void* self, const char* name, float startTime, bool a3);
// @abi 0x00606B80 void(s0,s1,s2,s3)
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
// @abi 0x007B3B90 void(ecx,s0,s1:b)
void cAI_Manager_t_BeginExecution_007B3B90(void* self, CEntity* victim, bool environmental);
// @abi 0x004C5A00 void(ecx,s0,s1)
void cMusicManager_PlayExecutionAudio_004C5A00(cMusicManager* self, int32_t slot, int32_t kind);
// @abi 0x004C64B0 void(ecx,s0,s1,s2,s3)
void cMusicManager_SyncExecutionAudioRate_004C64B0(cMusicManager* self, int32_t stage, float frequencyScale,
                                                   uint32_t frameMs, uint32_t elapsedMs);

// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// The execution data, created on first use.
// @abi 0x004230FF eax()
ExecutionData_t* GetExecutionData_004230FF();
// @abi 0x005B5B60 eax(ecx,s0,s1,s2)
ExecutionPrompt_t* ExecutionData_t_GetPrompt_005B5B60(ExecutionData_t* self, word_t weapon, word_t level, word_t index);
// @abi 0x005B5B80 eax(ecx,s0,s1,s2)
BloodEvent_t* ExecutionData_t_GetBloodEvent_005B5B80(ExecutionData_t* self, word_t weapon, word_t level, word_t index);
// @abi 0x005B5BA0 eax(ecx,s0,s1,s2)
BloodEvent_t* ExecutionData_t_GetSplatEvent_005B5BA0(ExecutionData_t* self, word_t weapon, word_t level, word_t index);
// @abi 0x005B5D60 void(ecx,s0,s1)
void ExecutionData_t_ShowPrompts_005B5D60(ExecutionData_t* self, int32_t weapon, int32_t level);
// @abi 0x005B5BF0 eax(ecx)
int32_t ExecutionPrompt_t_GetGesture_005B5BF0(ExecutionPrompt_t* self);
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x00594660 eax(ecx)
int32_t MouseGesture_t_IsContinuousGesture_00594660(MouseGesture_t* self);
// @abi 0x005941B0 void(ecx,s0)
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x0055A230 al(ecx,s0,s1)
bool HudManager_t_SetExecutionButtonState_0055A230(HudManager_t* self, int32_t index, int32_t state);
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x0042E79E void(ecx,s0,s1,s2,s3,s4)
void CharDamage_t_AddDamage_0042E79E(CharDamage_t* self, void* entity, float u, float v, const char* textureName,
                                     int32_t angle);

extern PtrList_t g_Hunters_00758834;
extern const Vec4 g_AxisY_006B3228;
extern Camera_t* g_Camera_00789488;
extern cMusicManager g_MusicManager_006FC1B8;
extern uint8_t g_AiManager_006E5F78[];
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern String_t g_ExecutionRampTexture_00797718;
extern int32_t g_ActiveCheats_0076BE40;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_MatrixBlendTime_00699180;
extern float g_ViewScale_00788C4C;
extern uint32_t g_ExecutionStartMs_0076E5BC;  // then the time of the last frame of the execution
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline const Vec4* Row(const Matrix* matrix, int row)
{
    return (const Vec4*)matrix->m[row];
}

static inline Matrix* RootMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

static inline Vec4* Position(const CEntity* entity)
{
    return Row(RootMatrix(entity), 3);
}

static inline CHunter* Victim(const CPlayer* self)
{
    return (CHunter*)self->executionTarget;
}

static inline bool IsNearZero(const Vec4& v)
{
    return __builtin_fabsf(v.x) <= 1e-5f && __builtin_fabsf(v.y) <= 1e-5f && __builtin_fabsf(v.z) <= 1e-5f;
}

static inline void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearZero(*v)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

// Gives the ped at the cursor and moves the cursor on; null at the end of the list.
static inline CPed* NextPed(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    CPed* ped = node ? (CPed*)node->data : nullptr;
    if (node) {
        list->cursor = node->next;
    }
    return ped;
}

// The ped at the cursor, which stays where it is.
static inline CPed* PedAtCursor(const PtrList_t* list)
{
    return list->cursor ? (CPed*)list->cursor->data : nullptr;
}

static inline void MoveCursorOn(PtrList_t* list)
{
    if (list->cursor) {
        list->cursor = list->cursor->next;
    }
}

// How good a lock target the ped is (CPlayer_ScoreTarget), lower is better.
static inline float& LockScore(CPed* ped)
{
    return AT(float, ped, 0xFD4);
}

// The direction from the camera to the point where the player would aim at the ped.
static inline Vec4 DirectionFromCamera(CPlayer* self, CPed* ped, const Matrix* camera, Vec4* aimPoint, int32_t locked)
{
    CPlayer_GetAimPoint_005A2660(self, ped, aimPoint, locked);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, aimPoint, Row(camera, 3));
    return direction;
}

static inline int32_t IsLockedWithFirearm(CPlayer* self)
{
    return (self->playerFlags & PLAYER_LOCKED_ON) && CPed_HasFirearm_004F89A0(self) ? 1 : 0;
}

// Whether what the player's body is doing leaves room for choosing a target.
static inline bool CanSelectTargetNow(CPlayer* self, bool melee)
{
    if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0)) {
        return true;
    }
    if (!melee && self->m_pBodyAnim->currentState == BT_WALL_FIRE
        && CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->speed >= 0.0f) {
        return true;
    }
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsFiring_00402900(body)) {
        return true;
    }
    if (IsValue150InRange_007C1630(body) && AT(int32_t, self->m_pTorsoAnim, 0xB4) == 0) {
        return true;
    }
    int32_t state = body->currentState;
    return state == BT_COMBAT_STANCE_FIRE_CHARGE || state == BT_WEAPON_SPECIAL || state == BT_KICK || state == BT_GRAB
        || state == BT_WALL_FIRE || state == BT_DAMAGE;
}

// Puts the ped into the list of lock candidates, which is sorted by score; with equal scores the ped nearer to the
// middle of the view comes first.
static inline void InsertCandidateSorted(CPlayer* self, CPed* ped, float score, const Matrix* camera, Vec4* aimPoint)
{
    PtrList_t* candidates = &self->lockCandidates;
    candidates->cursor = candidates->head;
    while (CPed* other = PedAtCursor(candidates)) {
        float otherScore = LockScore(other);
        if (otherScore > score) {
            ListInsertBefore_005A0CF0(candidates, ped);
            return;
        }
        if (score == otherScore) {
            Vec4 toPed = DirectionFromCamera(self, ped, camera, aimPoint, IsLockedWithFirearm(self));
            Vec4 toOther = DirectionFromCamera(self, other, camera, aimPoint, IsLockedWithFirearm(self));
            NormaliseUnlessZero(&toPed);
            NormaliseUnlessZero(&toOther);
            float pedOffCentre = (float)(1.0 - Vec3_Dot_0060D8E0(&toPed, Row(camera, 2)));
            float otherOffCentre = (float)(1.0 - Vec3_Dot_0060D8E0(&toOther, Row(camera, 2)));
            if (otherOffCentre > pedOffCentre) {
                ListInsertBefore_005A0CF0(candidates, ped);
                return;
            }
        }
        MoveCursorOn(candidates);
    }
    cLinkedList_t_Append_007B7970(candidates, ped);
}

// Of the lock candidates, finds the one nearest to the middle of the view whose direction on the screen (degrees round
// the middle) is less than angleRange from screenAngle. The old target is left out.
static inline PtrListNode_t* FindCandidateInDirection(CPlayer* self, const CPed* oldTarget, const Matrix* camera,
                                                      float angleRange, float screenAngle)
{
    PtrList_t* candidates = &self->lockCandidates;
    float best = FLT_MAX;
    PtrListNode_t* bestNode = nullptr;
    Vec4 aimPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    candidates->cursor = candidates->head;
    for (CPed* ped = PedAtCursor(candidates); ped; MoveCursorOn(candidates), ped = PedAtCursor(candidates)) {
        if (ped == oldTarget || ((self->playerFlags & PLAYER_FLAG_2000) && !(ped->flags & ENTITY_ON_SCREEN))) {
            continue;
        }
        Vec4 direction = DirectionFromCamera(self, ped, camera, &aimPoint, 0);
        NormaliseUnlessZero(&direction);
        Vec3_Cross_0060D910(&side, Row(camera, 2), &direction);
        NormaliseUnlessZero(&side);

        float cosine = Vec3_Dot_0060D8E0(&side, Row(camera, 0));
        if (cosine < -1.0f) {
            cosine = -1.0f;
        } else if (cosine > 1.0f) {
            cosine = 1.0f;
        }
        float angle = (float)((double)ACos_004226E0(cosine) * 180.0 / (double)3.1415927f);
        if (Vec3_Dot_0060D8E0(&side, Row(camera, 1)) > 0.0f) {
            angle = (float)(360.0 - angle);
        }
        float difference = __builtin_fabsf((float)((double)angle - screenAngle));
        if (difference > 180.0f) {
            difference = (float)(360.0 - difference);
        }
        if (!(angleRange > difference)) {
            continue;
        }

        // 0 in the middle of the view, 1 behind the camera
        float offCentre = (float)((2.0 - (Vec3_Dot_0060D8E0(&direction, Row(camera, 2)) + 1.0)) * 0.5);
        if (ped == self->lastLockTarget && offCentre < 1e-4f) {
            continue;
        }
        if (best > offCentre) {
            best = offCentre;
            bestNode = candidates->cursor;
        }
    }
    return bestNode;
}

// Chooses the ped to lock on to and collects the candidates in lockCandidates. With lock mode 0 only gives up the
// target. With a negative screenAngle takes the ped with the best score, otherwise the next one from the old target
// in that direction on the screen.
// @fn 0x00435386 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void CPlayer_SelectTarget_00435386(CPlayer* self, int32_t lockMode, float maxDistance, float maxAngle,
                                              float turnTime, float angleRange, float screenAngle)
{
    bool melee = CPed_IsHoldingMeleeWeapon_004FDFC0(self)
        || CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == COLLECTABLE_TYPE_6E;
    CPed* oldTarget = self->target;
    PtrList_t* candidates = &self->lockCandidates;
    AT(float, self, 0x11C0) = 0.0f;
    self->playerFlags &= ~PLAYER_LOCKED_ON;
    candidates->cursor = candidates->head;
    while (CPed* ped = NextPed(candidates)) {
        LockScore(ped) = 0.0f;
    }
    PtrList_t_Clear_00605A80(candidates);
    AT(float, self, 0x11BC) = maxDistance;
    self->target = nullptr;
    self->lockMode = lockMode;
    if (lockMode != 0) {
        if (!(self->health > 0.0f) || self->tranqHits != 0 || !CanSelectTargetNow(self, melee)) {
            return;
        }
    }

    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    Vec4 viewPoint = *Position(self);
    GetCameraParams_005AF950(self, &viewPoint, RootMatrix(self), 0);

    CPed* found[MAX_LOCK_CANDIDATES];
    int32_t foundCount = 0;
    for (CPed* ped = NextPed(&g_Hunters_00758834); ped && foundCount < MAX_LOCK_CANDIDATES;
         ped = NextPed(&g_Hunters_00758834)) {
        if (CPlayer_CanTargetPed_005A2910(self, ped, maxDistance, maxAngle, &viewPoint)) {
            found[foundCount++] = ped;
        } else if (!melee) {
            CPed_SetPedFlag_004F95C0(ped, PED_FLAG_VISIBLE_TO_PLAYER, 0);
        }
    }

    Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
    if (cameraFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(cameraFrame);
    }
    const Matrix* camera = &cameraFrame->world;
    Vec4 aimPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    PtrList_t_Clear_00605A80(candidates);
    for (int32_t i = 0; i < foundCount; i++) {
        CPed* ped = found[i];
        float score = CPlayer_ScoreTarget_0059D780(self, ped);
        LockScore(ped) = score;
        if (i != 0 && screenAngle < 0.0f) {
            InsertCandidateSorted(self, ped, score, camera, &aimPoint);
        } else {
            PtrList_t_PushFront_00556F10(candidates, ped);
            if (screenAngle < 0.0f) {
                LockScore(ped) = CPlayer_ScoreTarget_0059D780(self, ped);
            }
        }
    }

    PtrListNode_t* chosen = screenAngle < 0.0f
        ? candidates->head
        : FindCandidateInDirection(self, oldTarget, camera, angleRange, screenAngle);
    if (chosen && chosen->data) {
        CPlayer_SetLockTarget_0059DA00(self, (CPed*)chosen->data, turnTime);
    }
}

// The pending target becomes the one being executed; both peds remember where they stood.
static inline void TakePendingTarget(CPlayer* self)
{
    CHunter* victim = (CHunter*)self->pendingTarget;
    self->executionTarget = victim;
    AT(int32_t, self, 0x1184) = AT(uint8_t, self, 0x12E5);
    AT(uint8_t, self, 0x102C) = 0;
    AT(Vec4, victim, 0xF24) = *Position(victim);
    AT(Vec4, self, 0xF24) = *Position(self);
}

static inline void AddExecutionAnimUsers(CPlayer* self)
{
    Neo_StreamedAnimationManager* animations = g_StreamedAnimationManager_00789470;
    StreamedAnimationManager_AddUser_00586440(animations, self->executionAnimHandle, self);
    StreamedAnimationManager_AddUser_00586440(animations, self->executionAnimHandle, self->executionTarget);
}

// Takes the victim out of the game's hands: no AI, collision or physics while its execution plays.
static inline void DisableVictim(CPlayer* self)
{
    AT(int32_t, self->executionTarget, 0x3D4) = 1;
    Victim(self)->autoPedFlags |= 2;
    AT(int32_t, Victim(self)->collisionObject, 0x2C) = 1;  // collision off
    CallThis<void>(VFUNC(Victim(self)->physics, 0x44), Victim(self)->physics);
    CallThis<void>(VFUNC(Victim(self)->physics, 0x38), Victim(self)->physics);
    Victim(self)->flags |= ENTITY_FLAG_100;
    CPed_SetPedFlag_004F95C0(Victim(self), PED_FLAG_800, 1);
    Victim(self)->flags |= ENTITY_FLAG_1;
}

static inline void StopVictimUsingObject(CPlayer* self)
{
    CUseable* useable = (CUseable*)Victim(self)->useable;
    if (useable && useable->user == self->executionTarget) {
        CUseable_TryAbortUse_00533880(useable, 1);
    }
}

static inline void SetExecutionAnimTimes(CPlayer* self, float time)
{
    CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim), time);
    CAnimBlendAssociation_SetCurrentTime_004AAA10(
        CPedBodyAnim_t_GetCurrentAnim_004179DD(Victim(self)->m_pBodyAnim), time);
}

// Starts the pending jump execution: both peds change to their execution animations and are moved together, and the
// camera takes the preset named after the animation. With animation group 56 the jump only costs the victim 30 health,
// and it is an execution only if that kills it. When one of the peds cannot change its state, both go back to the
// states they were in.
// @fn 0x005A72B0 void(ecx)
extern "C" void CPlayer_StartJumpExecution_005A72B0(CPlayer* self)
{
    TakePendingTarget(self);
    self->executionType = EXECUTION_JUMP;
    CWeaponCollectable* weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    int32_t kind = CWeaponCollectable_GetAnimGroup_00527320(weapon);
    bool isFatal = true;
    if (kind == ANIM_GROUP_56) {
        isFatal = false;
        kind = EXECUTE_JUMP_2D;
    }
    if (g_ActiveCheats_0076BE40 != CHEAT_20) {
        CColourRamp_t_PushRamp_00606B80(3, g_ExecutionRampTexture_00797718.text, 3, 0.5f);
    }

    int32_t ownState = self->m_pBodyAnim->currentState;
    int32_t victimState = Victim(self)->m_pBodyAnim->currentState;
    AddExecutionAnimUsers(self);
    const CWeaponCollectableTypeData* weaponType = (CWeaponCollectableTypeData*)weapon->typeData;
    CPedBodyAnim_t_SetStateUseExecute_007CDC00(self->m_pBodyAnim, kind, 0);
    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    cMusicManager_PlayExecutionAudio_004C5A00(&g_MusicManager_006FC1B8, 0, EXECUTION_JUMP);
    g_ExecutionStartMs_0076E5BC = Clock_t_GetElapsedMs_004B1840();
    if (self->m_pBodyAnim->currentState != BT_USE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, ownState, ANIM_NONE);
        return;
    }
    CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(Victim(self)->m_pBodyAnim, kind, 0,
                                                  weaponType->executeDiePoseRotation[0],
                                                  weaponType->executeDiePoseFacesDown[0]);
    CPedBodyAnim_t_TryChangeState_0048F5D0(Victim(self)->m_pBodyAnim, 1);
    CHunter* victim = Victim(self);
    if (victim->m_pBodyAnim->currentState != BT_DAMAGE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, ownState, ANIM_NONE);
        CPedBodyAnim_t_SetBodyState_0048C950(Victim(self)->m_pBodyAnim, victimState, ANIM_NONE);
        return;
    }

    float health = victim->health;
    if (!isFatal) {
        health = (float)(health - 30.0);
        isFatal = health <= 0.0f;
    }
    if (isFatal) {
        AT(CPlayer*, victim, 0x32C) = self;
    } else {
        CEntity_SetHealth_004E1D20(victim, health);
    }
    CPlayer_ClearLockTarget_005A7150(self);

    Matrix* victimMatrix = RootMatrix(Victim(self));
    if (AT(int32_t, self, 0x1184) != 0) {
        // The player goes to the victim, and the victim one unit forward.
        CPed_BlendToMatrix_00506F50(self, victimMatrix, g_MatrixBlendTime_00699180, 1, 0, 1);
        const Matrix* matrix = RootMatrix(Victim(self));
        Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&moved, Row(matrix, 3), Row(matrix, 2));
        *Position(Victim(self)) = moved;
        CPed_BlendToMatrix_00506F50(Victim(self), victimMatrix, g_MatrixBlendTime_00699180, 1, 0, 1);
    } else {
        // The victim goes to the execution position, and the player one unit behind it, both facing as the player does.
        const Matrix* ownMatrix = RootMatrix(self);
        const Vec4* executionPosition = (const Vec4*)&self->executionPosition;
        Matrix matrix;
        Sub_00476DE0(&matrix);
        *Row(&matrix, 0) = *Row(ownMatrix, 0);
        *Row(&matrix, 1) = *Row(ownMatrix, 1);
        *Row(&matrix, 2) = *Row(ownMatrix, 2);
        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&back, Row(&matrix, 2), -1.0f);
        Vec4 behind = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&behind, executionPosition, &back);
        *Row(&matrix, 3) = behind;
        Matrix_t_operatorAssign_004ADEE0(RootMatrix(self), &matrix);
        CPed_BlendToMatrix_00506F50(self, &matrix, g_MatrixBlendTime_00699180, 1, 0, 1);
        *Row(&matrix, 3) = *executionPosition;
        Matrix_t_operatorAssign_004ADEE0(RootMatrix(Victim(self)), &matrix);
        CPed_BlendToMatrix_00506F50(Victim(self), &matrix, g_MatrixBlendTime_00699180, 1, 0, 1);
    }
    CPlayer_PlaceExecutionTarget_005A3DF0(self, kind, 0);
    CCharacter_UpdateLightingFromGround_004F7020(self, true);

    DisableVictim(self);
    if (!CWeaponCollectable_HasStageClumpBone_00527DA0(weapon, 0)) {
        CWeaponCollectable_SwapInStageClump_00527DF0(weapon, 0);
        CCollectable_PlayAnim_00528B90(weapon, weapon->stageAnims[0], 1);
    }
    StopVictimUsingObject(self);
    SetExecutionAnimTimes(self, 0.0f);
    Sub_005AEFE0();

    // The camera preset has the name of the animation without its prefix.
    char prefix[20] = "BAT_DAMAGE_EXECUTE_";
    size_t prefixLength = strlen(prefix);
    int32_t offset = CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(kind, 0);
    const char* animName = CPedBodyAnim_t_GetBodyAnimName_00489520(offset + ANIM_DAMAGE_EXECUTE_FIRST);
    char preset[32];
    _snprintf(preset, 30, "EXEC_%s", animName + prefixLength);
    FollowCamera_t_SelectPreset_005CAE70(g_Camera_00789488, preset, 0.0f, true);
    Sub_005AEFC0();

    self->flags |= ENTITY_FLAG_100;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
    if (isFatal) {
        cAI_Manager_t_BeginExecution_007B3B90(g_AiManager_006E5F78, Victim(self), false);
        CPlayer_AddExecutionHealth_005998D0(self, EXECUTION_JUMP, CPlayer_GetExecutionLevel_00599840(self));
    } else {
        TriggerEntityEvent_005DFCC0(Victim(self), EVENT_JUMP_ATTACK_SURVIVED);
    }
    g_ViewScale_00788C4C = 1.0f;
}

// Puts the player where the victim's execution animation needs it: one unit behind the victim, facing the same way.
// If CPlayer +1184 is set the victim is first turned to face away from the player.
static inline void PlacePlayerBehindVictim(CPlayer* self)
{
    Matrix* victimMatrix = RootMatrix(Victim(self));
    Vec4* victimPosition = Row(victimMatrix, 3);
    Matrix matrix;
    Sub_00476DE0(&matrix);
    if (AT(int32_t, self, 0x1184) != 0) {
        Vec4 difference;
        Vec4 away = *Vec3Sub_00415CA0(&difference, victimPosition, Position(self));
        away.y = 0.0f;
        Vec3Normalise_0041A840(&away);
        *Row(&matrix, 2) = away;
        *Row(&matrix, 0) = Vec4{away.z, 0.0f, -away.x, 0.0f};
        *Row(&matrix, 1) = g_AxisY_006B3228;
        Vec4 position = *victimPosition;
        Matrix_t_operatorAssign_004ADEE0(victimMatrix, &matrix);
        *victimPosition = position;
        CPed_SetHeadingFromMatrix_004FAF20(Victim(self), nullptr);
    } else {
        Matrix_t_operatorAssign_004ADEE0(&matrix, victimMatrix);
    }
    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&forward, Row(victimMatrix, 2), 1.0f);
    Vec4 behind = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&behind, victimPosition, &forward);
    *Row(&matrix, 3) = behind;
    CPed_BlendToMatrix_00506F50(self, &matrix, g_MatrixBlendTime_00699180, 1, 0, 1);
}

// Starts the pending weapon execution, of the level the player has held the button for. Some hunters fight off an
// execution below level 2: that plays the failed attempt instead. When one of the peds cannot change its state, both
// go back to the states they were in.
// @fn 0x005A7F20 void(ecx)
extern "C" void CPlayer_StartNormalExecution_005A7F20(CPlayer* self)
{
    TakePendingTarget(self);
    CWeaponCollectable* weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    bool fails = AT(uint8_t, Victim(self)->typeData, 0x1418) != 0  // CHunterTypeData::executionsFail
        && CPlayer_GetExecutionLevel_00599840(self) < 2;
    int32_t kind = CWeaponCollectable_GetAnimGroup_00527320(weapon);
    int32_t stage = CPlayer_GetExecutionLevel_00599840(self) + 1;
    if (fails) {
        kind = EXECUTE_FAILED_ATTEMPT;
        stage = 1;
    }
    if (g_ActiveCheats_0076BE40 != CHEAT_20) {
        CColourRamp_t_PushRamp_00606B80(3, g_ExecutionRampTexture_00797718.text, stage, 0.5f);
    }

    int32_t ownState = self->m_pBodyAnim->currentState;
    int32_t victimState = Victim(self)->m_pBodyAnim->currentState;
    AddExecutionAnimUsers(self);
    const CWeaponCollectableTypeData* weaponType = (CWeaponCollectableTypeData*)weapon->typeData;
    CPedBodyAnim_t_SetStateUseExecute_007CDC00(self->m_pBodyAnim, kind, stage);
    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    cMusicManager_PlayExecutionAudio_004C5A00(&g_MusicManager_006FC1B8, CPlayer_GetExecutionLevel_00599840(self),
                                              EXECUTION_NORMAL);
    g_ExecutionStartMs_0076E5BC = Clock_t_GetElapsedMs_004B1840();
    if (self->m_pBodyAnim->currentState != BT_USE) {
        String_t stateName;  // left over from a message
        String_t_String_t_005FDA60(&stateName);
        CPedBodyAnim_t_GetBodyStateName_00489540(self->m_pBodyAnim, self->m_pBodyAnim->currentState, &stateName);
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, ownState, ANIM_NONE);
        String_t_Dtor_005FDB40(&stateName);
        return;
    }
    CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(Victim(self)->m_pBodyAnim, kind, stage,
                                                  weaponType->executeDiePoseRotation[stage],
                                                  weaponType->executeDiePoseFacesDown[stage]);
    CPedBodyAnim_t_TryChangeState_0048F5D0(Victim(self)->m_pBodyAnim, 1);
    CHunter* victim = Victim(self);
    if (victim->m_pBodyAnim->currentState != BT_DAMAGE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, ownState, ANIM_NONE);
        CPedBodyAnim_t_SetBodyState_0048C950(Victim(self)->m_pBodyAnim, victimState, ANIM_NONE);
        return;
    }

    float health = victim->health;
    if (!fails) {
        health = (float)((double)health - ((CWeaponCollectableTypeData*)weapon->typeData)->executeDamage);
    }
    if (health <= 0.0f) {
        AT(CPlayer*, victim, 0x32C) = self;
    } else {
        CEntity_SetHealth_004E1D20(victim, health);
    }
    CPlayer_ClearLockTarget_005A7150(self);
    if (!CPlayer_PlaceExecutionTarget_005A3DF0(self, kind, stage)) {
        PlacePlayerBehindVictim(self);
    }

    DisableVictim(self);
    if (!CWeaponCollectable_HasStageClumpBone_00527DA0(weapon, stage) && !fails) {
        CWeaponCollectable_SwapInStageClump_00527DF0(weapon, stage);
        CCollectable_PlayAnim_00528B90(weapon, weapon->stageAnims[stage], 1);
        CWeaponCollectable_UpdateExecutionStageClump_00527CB0(weapon);
    }
    StopVictimUsingObject(self);
    CWeaponCollectable* currentItem = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    float startTime = ((CWeaponCollectableTypeData*)currentItem->typeData)->executeStartTime[stage];
    SetExecutionAnimTimes(self, startTime);

    // One of the camera presets of this stage: the name alone, or with _1 to _n when there are several.
    int32_t presetCount = weaponType->executeNumTvps[stage];
    if (presetCount > 0) {
        const String_t* presetName = (const String_t*)weaponType->executeTvp + stage;
        String_t preset;
        String_t_String_t_005FDE50(&preset, presetName->length != 0 ? presetName->text : nullptr);
        if (fails) {
            CStrId_t_SetString_005FDD60(&preset, "EXECUTE_FAILED_ATTEMPT");
        } else if (presetCount > 1) {
            int32_t number = RandomIntInRange_0057DBB0(1, presetCount);
            String_t_AppendChar_005FE030(&preset, '_');
            String_t_AppendChar_005FE030(&preset, (char)('0' + number));
        }
        Sub_005AEFE0();
        FollowCamera_t_SelectPreset_005CAE70(g_Camera_00789488, preset.text, startTime, true);
        Sub_005AEFC0();
        String_t_Dtor_005FDB40(&preset);
    }

    self->flags |= ENTITY_FLAG_100;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
    cAI_Manager_t_BeginExecution_007B3B90(g_AiManager_006E5F78, Victim(self), false);
    CPlayer_AddExecutionHealth_005998D0(self, EXECUTION_NORMAL, CPlayer_GetExecutionLevel_00599840(self));
    g_ViewScale_00788C4C = 1.0f;
}

// The execution data, created on first use (inlined in the original, unlike GetExecutionData_004230FF).
static inline ExecutionData_t* GetExecutionData()
{
    if (!g_ExecutionData_0077B4DC) {
        void* memory = Mem_Alloc_00580ED0(0xB05E4);
        g_ExecutionData_0077B4DC = memory ? ExecutionData_t_Ctor_005B5AD0((ExecutionData_t*)memory) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

// The body animation being played: the current one, else the first directional blend, else the previous one.
static inline CAnimBlendAssociation* CurrentBodyAnim(const CPedBodyAnim_t* body)
{
    if (body->m_pCurAnim) {
        return (CAnimBlendAssociation*)body->m_pCurAnim;
    }
    for (int32_t i = 0; i < 4; i++) {
        if (body->m_pBlendAnims[i]) {
            return (CAnimBlendAssociation*)body->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)body->m_pPrevAnim;
}

// The class calls it executionHoldStarted, but here it is the number of the prompt the player has to answer now.
static inline uint32_t& CurrentPrompt(CPlayer* self)
{
    return AT(uint32_t, self, 0x1148);
}

static inline void SetButtonState(int32_t index, int32_t state)
{
    HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), index, state);
}

// Checks the player's answer to the current prompt: goes on to the next prompt when it is done, and ends the execution
// when it failed. Returns how fast the execution should play.
static inline float UpdatePrompt(CPlayer* self, MouseGesture_t* gesture, uint32_t weapon, uint32_t level,
                                 uint32_t promptCount, float time)
{
    const float slow = 0.1f;
    float& answeredFrames = AT(float, self, 0x1158);  // counts by 1 while the player makes the movement
    float& idleTime = AT(float, self, 0x115C);        // counts by 0.1 while not
    float speed = 1.0f;

    uint32_t index = CurrentPrompt(self);
    ExecutionPrompt_t* prompt =
        ExecutionData_t_GetPrompt_005B5B60(GetExecutionData_004230FF(), weapon, level, index);
    bool continuous = (uint8_t)MouseGesture_t_IsContinuousGesture_00594660(gesture) != 0;
    float showTime;
    if (!prompt->active) {
        showTime = prompt->startTime;
    } else if (CurrentPrompt(self) == 1) {
        showTime = (float)(prompt->startTime - 0.25);
    } else {
        showTime = ExecutionData_t_GetPrompt_005B5B60(GetExecutionData_004230FF(), weapon, level,
                                                      CurrentPrompt(self) - 1)->endTime;
    }

    if (!GetExecutionData_004230FF()->started) {
        ExecutionData_t_ShowPrompts_005B5D60(GetExecutionData_004230FF(), weapon, level);
        for (uint32_t i = 0; i < CurrentPrompt(self); i++) {
            SetButtonState(i, BUTTON_DONE);
        }
        if (time >= showTime) {
            SetButtonState(CurrentPrompt(self), BUTTON_CURRENT);
        }
    }

    if (showTime <= time) {
        bool done = false;
        if (!continuous) {
            done = AT(uint8_t, gesture, 0x5) != 0;
        } else {
            if (AT(uint8_t, gesture, 0x6) == 0) {
                speed = slow;
                idleTime = (float)((double)idleTime + (double)slow);
            } else {
                answeredFrames = (float)(answeredFrames + 1.0);
            }
            if (prompt->gesture == GESTURE_8) {
                // Has to begin within the first tenth of the prompt.
                double latestStart =
                    ((double)prompt->endTime - prompt->startTime) * (double)slow + prompt->startTime;
                if (latestStart <= time && answeredFrames == 0.0f) {
                    CPlayer_FinishExecutionAnim_005A9440(self);
                } else {
                    done = prompt->endTime <= time;
                }
            } else if (prompt->endTime <= time) {
                if (idleTime < 1.0f || answeredFrames / ((double)idleTime + answeredFrames) >= 0.5) {
                    done = true;
                } else {
                    CPlayer_FinishExecutionAnim_005A9440(self);
                }
            }
        }

        if (done) {
            SetButtonState(CurrentPrompt(self), BUTTON_DONE);
            CurrentPrompt(self)++;
            MouseGesture_t_SetGesture_005941B0(gesture, 0);
            uint32_t next = CurrentPrompt(self);
            answeredFrames = 0.0f;
            idleTime = 0.0f;
            if (next < promptCount) {
                ExecutionPrompt_t* nextPrompt =
                    ExecutionData_t_GetPrompt_005B5B60(GetExecutionData_004230FF(), weapon, level, next);
                MouseGesture_t_SetGesture_005941B0(gesture, ExecutionPrompt_t_GetGesture_005B5BF0(nextPrompt));
            }
        } else {
            int32_t wanted = gesture->gesture;
            if (wanted != ExecutionPrompt_t_GetGesture_005B5BF0(prompt)) {
                MouseGesture_t_SetGesture_005941B0(gesture, ExecutionPrompt_t_GetGesture_005B5BF0(prompt));
            }
            if (CurrentPrompt(self) < promptCount) {
                SetButtonState(CurrentPrompt(self), BUTTON_CURRENT);
            }
        }
    }

    if (!continuous) {
        if (prompt->endTime < time) {
            CPlayer_FinishExecutionAnim_005A9440(self);
        } else if (prompt->startTime <= time && CurrentPrompt(self) < promptCount) {
            speed = slow;
        }
    }
    return speed;
}

// Each frame of an execution with prompts: checks the player's answer, slows the animations of both peds and the
// object down while waiting for it, keeps the sound in step, and puts the blood due by now on the victim (blood
// events) and the player (splat events).
// @fn 0x005A9640 void(ecx)
extern "C" void CPlayer_UpdateExecutionQte_005A9640(CPlayer* self)
{
    if (g_SaveProfile_007604B0->execType == 0) {
        return;
    }
    CAnimBlendAssociation* anim = CurrentBodyAnim(self->m_pBodyAnim);
    MouseGesture_t* gesture = MouseGesture_t_GetInstance_00594420();
    uint32_t weapon = self->executionWeapon;
    int32_t currentLevel = CPlayer_GetExecutionLevel_00599840(self);
    if (self->gestureLevel != currentLevel && self->gestureStarted) {
        currentLevel = self->gestureLevel;
    }
    if (self->executionType == EXECUTION_JUMP) {
        currentLevel = LEVEL_JUMP;
    }
    self->executionLevel = currentLevel;
    uint32_t level = currentLevel;

    // The original reads the counts before it checks the weapon and the level.
    float time = anim->currentTime;
    uint32_t execution = level + weapon * EXECUTION_LEVELS;
    uint32_t promptCount = AT(uint32_t, GetExecutionData(), 0x10204 + execution * 4);
    uint32_t bloodCount = AT(uint32_t, GetExecutionData(), 0x68244 + execution * 4);
    uint32_t splatCount = AT(uint32_t, GetExecutionData(), 0xABAA4 + execution * 4);
    if (weapon >= EXECUTION_WEAPONS || level >= EXECUTION_LEVELS) {
        return;
    }

    float speed = 1.0f;
    if (CurrentPrompt(self) < promptCount) {
        speed = UpdatePrompt(self, gesture, weapon, level, promptCount, time);
    }

    CAnimBlendAssociation_SetSpeed_004AABA0(anim, speed, 0);
    if (self->executionTarget) {
        CAnimBlendAssociation_SetSpeed_004AABA0(
            CPedBodyAnim_t_GetCurrentAnim_004179DD(Victim(self)->m_pBodyAnim), speed, 0);
        const EnvironmentalExecution* environment = Victim(self)->envExecution;
        const CEntity* object = environment ? (CEntity*)environment->objectEntity : nullptr;
        if (object && object->currentAnim) {
            CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)object->currentAnim, speed, 0);
        }
    }

    uint32_t now = Clock_t_GetElapsedMs_004B1840();
    int32_t audioStage = CPlayer_GetExecutionLevel_00599840(self);
    if (self->executionType == EXECUTION_ENVIRONMENT || self->executionType == EXECUTION_JUMP) {
        audioStage = 1;
    }
    uint32_t frameMs = g_FrameDeltaMs_006ECE5C != 0 ? g_FrameDeltaMs_006ECE5C : 1;
    cMusicManager_SyncExecutionAudioRate_004C64B0(&g_MusicManager_006FC1B8, audioStage, speed == 0.0f ? 1.0f : speed,
                                                  frameMs, now - g_ExecutionStartMs_0076E5BC);
    g_ExecutionStartMs_0076E5BC = now;

    uint32_t& nextBlood = AT(uint32_t, self, 0x1150);
    while (nextBlood < bloodCount) {
        const BloodEvent_t* event =
            ExecutionData_t_GetBloodEvent_005B5B80(GetExecutionData(), weapon, level, nextBlood);
        if (time < event->time) {
            break;
        }
        CharDamage_t_AddDamage_0042E79E(CharDamage_t_GetInstance_005B8D00(), self->executionTarget, event->value18,
                                        event->value1C, event->name, 0);
        nextBlood++;
    }
    uint32_t& nextSplat = AT(uint32_t, self, 0x1154);
    while (nextSplat < splatCount) {
        const BloodEvent_t* event =
            ExecutionData_t_GetSplatEvent_005B5BA0(GetExecutionData(), weapon, level, nextSplat);
        if (time < event->time) {
            break;
        }
        CharDamage_t_AddDamage_0042E79E(CharDamage_t_GetInstance_005B8D00(), self, event->value18, event->value1C,
                                        event->name, 0);
        nextSplat++;
    }
}
