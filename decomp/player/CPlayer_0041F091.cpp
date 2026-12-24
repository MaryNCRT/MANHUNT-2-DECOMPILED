// CPlayer: finding somebody to lock on to, turning the player to the locked ped, and the update that runs after the
// controls have been processed (aim pitch, crosshair, scope, reload, action checks, sneak minigame).
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FLAG_2000 = 0x2000,  // only peds on screen can be locked on to
    PLAYER_FLAG_4000 = 0x4000,
    PLAYER_SPOTTED = 0x20000,  // stays set until the player stands still
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_FLAG_4000000 = 0x4000000,  // (?) lock-on has been switched off by hand
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_FLAG_AIMING = 0x4,
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_4000000 = 0x4000000,
    PED_FLAG_HEAD_IN_VIEW = 0x8000000,  // (?) with it the aim point is the head
};

enum : uint32_t {
    CLASS_1F = 0x1F,  // (?) a hunter
    LOCK_LINE_MASK = 0xFFFBFFEA,
};

enum : int32_t {
    BODY_0D = 0x0D,
    BODY_0E = 0x0E,
    BODY_12 = 0x12,
    BODY_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BODY_21 = 0x21,
    BODY_22 = 0x22,
    BODY_2D = 0x2D,
    BODY_2E = 0x2E,
    BODY_WALL_STAND1 = 0x32,
    BODY_33 = 0x33,
    BODY_WALL_FIRE = 0x37,
    BODY_41 = 0x41,
    BODY_42 = 0x42,

    TORSO_4 = 4,
    TORSO_5 = 5,
    TORSO_0A = 0x0A,

    BONE_446 = 0x446,
    HIT_ENTITY = 8,
    LOCK_MODE_1 = 1,
    LOCK_MODE_2 = 2,
    EXECUTION_STATE_4 = 4,
    EXECUTION_STATE_JUMP = 5,
    PED_STATE_0A = 0x0A,
    ACTION_NONE = 0x0E,

    ITEM_6E = 0x6E,  // locks on like a melee weapon
    ITEM_7F = 0x7F,  // never aims at the head

    EVENT_QTE_66 = 0x66,  // (?) the sneak minigame ended with +1351 set
    EVENT_QTE_FAILED = 0x67,
};

extern "C" {
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* v, float scale);
// @abi 0x00414BF0 eax(ecx,s0)
Vec4* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* other);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x0048BE70 void(ecx)
void Vec2Normalise_0048BE70(Vec2* self);
// @abi 0x00580050 st0(ecx,s0:4)
float Vec3_HorizontalAngleTo_00580050(const Vec4* self, Vec4 target);
// @abi 0x00580210 st0(ecx,s0:4)
float Vec3_AngleTo_00580210(const Vec4* self, Vec4 target);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057EEE0 void(ecx,s0)
void Matrix_SetTransposed3x3_0057EEE0(Matrix* self, const Matrix* other);
// @abi 0x004202B0 void(s0,s1,s2)
void ClampFloat_004202B0(float* value, float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0049AA50 st0(s0)
float ArcSin_0049AA50(float x);
// @abi 0x0057DB80 st0(s0)
float SinF_0057DB80(int32_t degrees);
// @abi 0x0041A2E0 eax(s0)
int32_t FloorToInt_0041A2E0(float x);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x004F79B0 eax()
uint32_t GetFrameDeltaMs_004F79B0();
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
ColResult_t* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);

// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00402900 eax(ecx)
int32_t CPedBodyAnim_t_IsFiring_00402900(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x004F7580 eax(ecx)
int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self);
// @abi 0x004F75C0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireInProgress_004F75C0(CPedBodyAnim_t* self);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x004034F6 eax(ecx)
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
// @abi 0x0048BE20 eax(ecx)
int32_t CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(CPedBodyAnim_t* self);
// @abi 0x00492B30 eax(ecx)
int32_t CPedTorsoAnim_t_StartReload_00492B30(CPedTorsoAnim_t* self);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x005F8C30 void(ecx,s0)
void FaceAnim_t_Update_005F8C30(FaceAnim_t* self, int32_t updateAnims);

// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x00430B41 eax(ecx)
int32_t CPed_IsCrouching_00430B41(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FAFF0 eax(ecx,s0,s1)
int32_t CPed_IsFreeToAct_004FAFF0(CPed* self, int32_t needBody, int32_t needTorso);
// @abi 0x0051FBB0 void(ecx)
void CAutoPed_Update_0051FBB0(CAutoPed* self);

// @abi 0x004278F6 eax(ecx)
int32_t CPlayer_IsTargetLockActive_004278F6(CPlayer* self);
// @abi 0x004F7510 eax(ecx)
int32_t CPlayer_IsLockedOn_004F7510(CPlayer* self);
// @abi 0x00597E20 eax(ecx)
int32_t CPlayer_IsAimingAtTarget_00597E20(CPlayer* self);
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x005A2660 void(ecx,s0,s1,s2)
void CPlayer_GetAimPoint_005A2660(CPlayer* self, CPed* target, Vec4* point, int32_t lockedWithFirearm);
// @abi 0x005A2910 eax(ecx,s0,s1,s2,s3)
int32_t CPlayer_CanTargetPed_005A2910(CPlayer* self, CPed* target, float maxDistance, float maxAngle,
                                      const Vec4* viewPoint);
// @abi 0x0059DA00 void(ecx,s0,s1)
void CPlayer_SetLockTarget_0059DA00(CPlayer* self, CPed* target, float turnTime);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x00435386 void(ecx,s0,s1,s2,s3,s4,s5)
void CPlayer_SelectTarget_00435386(CPlayer* self, int32_t lockMode, float maxDistance, float maxAngle, float turnTime,
                                   float angleRange, float screenAngle);
// @abi 0x005980C0 void(ecx,s0)
void CPlayer_StartScope_005980C0(CPlayer* self, int32_t enable);
// @abi 0x00598110 void(ecx)
void CPlayer_StopScope_00598110(CPlayer* self);
// @abi 0x005985C0 void(ecx)
void CPlayer_ResetHoldTimers_005985C0(CPlayer* self);
// @abi 0x00598960 void(ecx,s0)
void CPlayer_AddStress_00598960(CPlayer* self, float amount);
// @abi 0x005989F0 void(ecx)
void CPlayer_UpdateBreathingSound_005989F0(CPlayer* self);
// @abi 0x005992F0 void(ecx)
void CPlayer_UpdateStamina_005992F0(CPlayer* self);
// @abi 0x00599FA0 void(ecx)
void CPlayer_UpdateCollisionRadius_00599FA0(CPlayer* self);
// @abi 0x0059B680 void(ecx)
void CPlayer_UpdateHeartbeat_0059B680(CPlayer* self);
// @abi 0x0059DCC0 void(ecx)
void CPlayer_UpdateNearestEnemyInFront_0059DCC0(CPlayer* self);
// @abi 0x005A0630 al(ecx,s0)
bool CPlayer_StartQteFailExecution_005A0630(CPlayer* self, CAutoPed* ped);
// @abi 0x005A2E80 void(ecx,s0)
void CPlayer_CheckJumpExecution_005A2E80(CPlayer* self, int32_t start);
// @abi 0x005A3280 void(ecx,s0)
void CPlayer_CheckExecution_005A3280(CPlayer* self, int32_t start);
// @abi 0x005A4080 void(ecx,s0)
void CPlayer_ChooseAction_005A4080(CPlayer* self, int32_t perform);
// @abi 0x005A5ED0 void(ecx,s0)
void CPlayer_CheckEnvironmentExecution_005A5ED0(CPlayer* self, int32_t start);

// @abi 0x005AF950 void(ecx,s0,s1,s2)
void GetCameraParams_005AF950(CPlayer* self, Vec4* position, const Matrix* matrix, int32_t useRequestedState);
// @abi 0x005AF8D0 void(ecx,s0)
void StartLookAtEntity_005AF8D0(CPlayer* self, void* entity);
// @abi 0x005AF930 void(ecx)
void StopLookAtEntity_005AF930(CPlayer* self);
// @abi 0x00415471 void(s0,s1)
void StartCameraShake_00415471(float amplitude, float frames);

// @abi 0x00434F26 eax()
Vec4* GetCrosshairData_00434F26();
// @abi 0x0053E0C0 eax()
word_t IsScopeOverlayShown_0053E0C0();
// @abi 0x0053E0B0 void()
void HideScopeOverlay_0053E0B0();
// @abi 0x0053E100 void(s0:b)
void SetScopeOverlayType_0053E100(uint8_t type);
// @abi 0x0053E040 void(s0,s1:b)
void SetCrosshairVisible_0053E040(int32_t visible, bool a2);
// Sets how far apart the parts of the crosshair are.
// @abi 0x0053E070 void(s0)
void Sub_0053E070(float value);
// @abi 0x005974C0 void(s0)
void QteGame_t_ShowHudElements_005974C0(int32_t visible);

// @abi 0x0042F6D0 eax(ecx)
word_t cAI_Manager_t_IsExecutionActive_0042F6D0(cAI_Manager_t* self);
// @abi 0x00427FF6 eax(ecx)
int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self);
// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
// @abi 0x00420730 void(ecx)
void AIEntity_t_CancelCurrentPerform_00420730(AIEntity_t* self);
// Makes the hunter speak its reaction to the enemy.
// @abi 0x00425590 void(ecx)
void Sub_00425590(AIEntity_t* self);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0056F950 void()
void InputState_t_ResetReleasedMask_0056F950();

// Lock-on limits: distances in metres, angles in degrees, turn times in milliseconds
extern float g_CloseTargetDistance_006D0234;  // melee, with a lock already
extern float g_ThrowLockDistance_006D023C;
extern float g_MeleeLockDistance_006D0240;
extern int32_t g_LockTurnTime_006D0248;
extern int32_t g_LockTurnTimeSlow_006D024C;  // (?) for weapons, and for a new target while locked on
extern float g_MeleeSwitchAngle_006D0258;
extern float g_MeleeLockAngle_006D025C;
extern float g_FirearmLockAngle_006D0264;
extern float g_KeepLockAngle_006D0268;  // also for throwing

extern float g_ActionHoldTime_006D02B0;
extern float g_ExecutionCheckInterval_006D02B4;
extern float g_AimSpreadRecovery_006D02C4;  // per second

extern float g_MinAimPitch_00699188;  // degrees
extern float g_MaxAimPitch_0069918C;
extern float g_MaxAimTwistYaw_00699190;
extern float g_FrameTime_006ECE68;  // seconds
extern float g_FixedPositionFrames_0076F65C;
extern int32_t g_GameState_006D3834;  // 1 while playing
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_CrosshairVisible_0075B110;
extern int32_t g_CrosshairLockDisabled_0075B114;  // (?) 1 also for the crosshair the mouse shows
extern float g_PlayerStamina_0075B794;            // for the HUD
extern uint8_t g_0076F4BD;
extern uint8_t g_LockOnToggled_0076E5EA;     // (?)
extern bool g_ExecutionTimeValid_0076E5B2;  // an execution is running
extern float g_QteFailStress_006F9050;
extern float g_VisionLightBias_006EB034;
extern InputState_t g_InputState_0076BE7C;
extern Camera_t* g_Camera_00789488;
extern cAI_Manager_t g_AiManager_006E5F78;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
}

// Fields the class headers do not have yet.
static inline float& AimPitch(CPlayer* self) { return AT(float, self, 0x334); }         // degrees
static inline float& AimTwist(CPlayer* self) { return AT(float, self, 0x33C); }         // of the upper body, degrees
static inline float WallHeading(CPlayer* self) { return AT(float, self, 0x3A4); }
static inline float& WallAngle(CPlayer* self) { return AT(float, self, 0x3A8); }        // heading relative to the wall
static inline bool& FiredShot(CPlayer* self) { return AT(bool, self, 0x1024); }         // in this update
static inline bool& FiredShotBefore(CPlayer* self) { return AT(bool, self, 0x1025); }   // in the last one
static inline bool& WantsStandingScope(CPlayer* self) { return AT(bool, self, 0x1102); }  // (?)
static inline int32_t& UsingMouse(CPlayer* self) { return AT(int32_t, self, 0x1134); }
static inline float LockMaxDistance(CPlayer* self) { return AT(float, self, 0x11BC); }
static inline float& LastTargetDistance(CPlayer* self) { return AT(float, self, 0x11C0); }
static inline int32_t& SearchTarget(CPlayer* self) { return AT(int32_t, self, 0x11C4); }  // (?) a lock was asked for
// The names lockTurnTimeLeft (11D0) and lockTurnTime (11D4) in the header are the wrong way round.
static inline int32_t LockTurnTotal(CPlayer* self) { return AT(int32_t, self, 0x11D0); }  // milliseconds
static inline int32_t& LockTurnLeft(CPlayer* self) { return AT(int32_t, self, 0x11D4); }  // milliseconds
static inline float& ShownSpread(CPlayer* self) { return AT(float, self, 0x11DC); }     // follows crosshairSpread
static inline float LookStickTime(CPlayer* self) { return AT(float, self, 0x1224); }
static inline float& ExecutionCheckTimer(CPlayer* self) { return AT(float, self, 0x1248); }
static inline CAutoPed* QtePed(CPlayer* self) { return AT(CAutoPed*, self, 0x136C); }
static inline bool HasHeadTarget(CPed* ped) { return AT(uint8_t, ped, 0xEFC) != 0; }    // (?) set by the script too

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return (Frame_t*)((Clump_t*)entity->clump)->rootFrame;
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Vec4* Position(const CEntity* entity)
{
    return Row(&RootFrame(entity)->local, 3);
}

static inline float ToDegrees(float radians)
{
    return (float)((double)radians * 180.0 / (double)3.1415927f);
}

static inline float AngleFromCosine(float cosine)
{
    ClampFloat_004202B0(&cosine, -1.0f, 1.0f);
    return ToDegrees(ACos_004226E0(cosine));
}

// Length of a vector with two components.
static inline float Length2(float x, float y)
{
    float lengthSquared = (float)((double)x * x + (double)y * y);
    return (float)sqrt(lengthSquared);
}

static inline bool IsHoldingItem6E(CPlayer* self)
{
    return CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr
        && CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == ITEM_6E;
}

static inline CAmmoWeaponTypeData* HeldFirearmType(CPlayer* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return (CAmmoWeaponTypeData*)((CWeapon*)item->primaryShot)->typeData;
}

// Whether what the player's body does leaves room for locking on.
static inline bool CanLockOnNow(CPlayer* self, bool firearm)
{
    if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0)) {
        return true;
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (torso->m_state == TORSO_4 || torso->m_state == TORSO_5) {
        return true;
    }
    if (firearm && self->m_pBodyAnim->currentState == BODY_WALL_FIRE
        && CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->speed >= 0.0f) {
        return true;
    }
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsFiring_00402900(body)) {
        return true;
    }
    if (IsValue150InRange_007C1630(body) && torso->disabled == 0) {
        return true;
    }
    if (CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(body)) {
        return true;
    }
    switch (body->currentState) {
    case BODY_COMBAT_STANCE_FIRE_CHARGE:
    case BODY_21:
    case BODY_12:
    case BODY_22:
    case BODY_WALL_FIRE:
    case BODY_0D:
    case BODY_WALL_STAND1:
    case BODY_33:
        return true;
    default:
        return false;
    }
}

// Locks on to the hunter in the middle of the camera's view, if there is one within maxDistance.
static inline void LockOnToPedInView(CPlayer* self, float maxDistance, float maxAngle, float turnTime)
{
    Matrix* camera = GetSyncedMatrix_0044FB40((Frame_t*)g_Camera_00789488->frame);
    Vec4 start = *Row(camera, 3);
    Vec4 ahead;
    Vec4 end;
    VectorAdd_004308D0(&end, &start, VectorScale_00430900(&ahead, Row(camera, 2), maxDistance));
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = FLT_MAX;
    MarkIgnoreEntity_004D1040(self);
    if (ColLine_t_FindClosestHitEx_004D6490(&line, LOCK_LINE_MASK, 1, 1, &hit, &distance, 1, 1)
        && hit.hitKind == HIT_ENTITY && (hit.entity->classFlags & CLASS_1F) == CLASS_1F
        && hit.entity != (CEntity*)self->lastLockTarget) {
        Vec4 viewPoint = *Position(self);
        GetCameraParams_005AF950(self, &viewPoint, &RootFrame(self)->local, 0);
        CPed* ped = (CPed*)hit.entity;
        if (CPlayer_CanTargetPed_005A2910(self, ped, maxDistance, maxAngle, &viewPoint)) {
            CPlayer_SetLockTarget_0059DA00(self, ped, turnTime);
        }
    }
    PopIgnoreEntity_004D1030();
}

// Looks for a ped to lock on to: with force set, or with the stick at rest, the best one; with input 49 or 50 the next
// one to the left or right of the present target; otherwise, with a gun, whoever is in the middle of the view. When
// nobody is found a lock that was there before is kept.
// @fn 0x0041F091 void(ecx,s0)
extern "C" void CPlayer_UpdateLockTarget_0041F091(CPlayer* self, int32_t force)
{
    bool item6E = IsHoldingItem6E(self);
    bool melee = CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0 || item6E;
    bool firearm = CPed_HasFirearm_004F89A0(self) != 0 && !item6E;
    bool canShoot = CPed_HasFirearm_004F89A0(self) != 0 && !item6E;  // asked twice in the original
    bool throwable = CPed_IsHoldingThrowable_004F8A20(self) != 0;
    CPed* oldTarget = self->target;
    bool wasLockedOn = (self->playerFlags & PLAYER_LOCKED_ON) != 0;
    if (force && !wasLockedOn) {
        SearchTarget(self) = 1;
    }
    if (self->health <= 0.0f || self->tranqHits != 0) {
        return;
    }
    if (UsingMouse(self) != 0 && SearchTarget(self) == 0) {
        return;
    }
    if (!CanLockOnNow(self, firearm)) {
        return;
    }
    uint32_t flags = self->playerFlags;
    if (flags & PLAYER_FLAG_4000000) {
        return;
    }

    // With none of the three kinds of weapon the original leaves these unset.
    float maxDistance = 0.0f;
    float maxAngle = 0.0f;
    float turnTime = 0.0f;
    if (throwable) {
        maxDistance = g_ThrowLockDistance_006D023C;
        maxAngle = g_KeepLockAngle_006D0268;
        turnTime = (float)g_LockTurnTimeSlow_006D024C;
    }
    if (melee) {
        maxDistance = CPlayer_IsTargetLockActive_004278F6(self) ? g_CloseTargetDistance_006D0234
                                                              : g_MeleeLockDistance_006D0240;
        maxAngle = force ? g_MeleeSwitchAngle_006D0258 : g_MeleeLockAngle_006D025C;
        turnTime = (float)((flags & PLAYER_LOCKED_ON) ? g_LockTurnTimeSlow_006D024C : g_LockTurnTime_006D0248);
    } else if (firearm) {
        float minRange = HeldFirearmType(self)->minFireRange;
        double maxRange = HeldFirearmType(self)->maxFireRange;
        maxDistance = (float)((maxRange - minRange) * 0.5 + minRange);
        if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self))
            && !CPed_IsCrouching_00430B41(self)) {
            WantsStandingScope(self) = true;
            CPlayer_ClearLockTarget_005A7150(self);
            return;
        }
        maxAngle = g_FirearmLockAngle_006D0264;
        turnTime = CPedBodyAnim_t_IsWallFireInProgress_004F75C0(self->m_pBodyAnim)
            ? 50.0f
            : (float)g_LockTurnTimeSlow_006D024C;
    }

    float stickX = g_InputState_0076BE7C.moveX;
    float stickY = g_InputState_0076BE7C.moveY;
    bool chooseBest = force || UsingMouse(self) != 0
        || (SearchTarget(self) != 0
            && (float)((double)stickX * stickX + (double)stickY * stickY) < (double)1e-4f);
    if (chooseBest) {
        CPlayer_SelectTarget_00435386(self, 0, maxDistance, maxAngle, turnTime, 0.0f, -1.0f);
    } else if (self->inputs[49] != 0 || self->inputs[50] != 0) {
        float side = self->inputs[49] != 0 ? -1.0f : 1.0f;
        // The direction on the screen as an angle, 0 up and clockwise: 270 or 90.
        Vec2 direction = {side, 0.0f};
        if ((float)((double)direction.x * direction.x + 0.0) > (double)1e-4f) {
            Vec2Normalise_0048BE70(&direction);
        }
        float angle = AngleFromCosine((float)(0.0 * direction.x + direction.y));
        if ((float)(direction.y * 0.0 + direction.x) < 0.0f) {
            angle = (float)(360.0 - angle);
        }
        float angleRange = __builtin_fabsf(side) > (double)0.1f ? 70.0f : 45.0f;
        CPlayer_SelectTarget_00435386(self, 0, maxDistance, maxAngle, turnTime, angleRange, angle);
    } else if (!(self->playerFlags & PLAYER_LOCKED_ON) && !melee) {
        LockOnToPedInView(self, maxDistance, maxAngle, turnTime);
    }

    flags = self->playerFlags;
    if ((flags & PLAYER_LOCKED_ON) || g_LockOnToggled_0076E5EA) {
        return;
    }
    if (wasLockedOn) {
        if (0.3f > LookStickTime(self) || !canShoot) {
            self->target = oldTarget;
            self->playerFlags = flags | PLAYER_LOCKED_ON;
            return;
        }
    } else if (!canShoot) {
        return;
    }
    self->playerFlags = flags | PLAYER_FLAG_2000;
}

// Whether the ped has got out of the lock: dead, being executed or in one of three body states.
static inline bool IsLostAsTarget(CPed* ped)
{
    int32_t state = ped->m_pBodyAnim->currentState;
    return state == BODY_0E || state == BODY_2D || state == BODY_2E
        || CPedBodyAnim_t_IsExecuteDamage_007CD8D0(ped->m_pBodyAnim) || ped->health <= 0.0f;
}

// Without a melee weapon: drops the lock when the aim point is too high or low, and looks for another target when
// something is in the way of the line to it.
static inline void CheckAimLine(CPlayer* self, const Vec4& viewPoint, const Vec4& aimPoint)
{
    Matrix* bone = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, BONE_446));
    Vec4 direction;
    Vec3Sub_00415CA0(&direction, &aimPoint, Row(bone, 3));
    Vec3Normalise_0041A840(&direction);
    float pitch = ToDegrees(ArcSin_0049AA50(direction.y));
    if ((double)g_MinAimPitch_00699188 - 8.0 > pitch || (double)g_MaxAimPitch_0069918C - 8.0 < pitch) {
        CPlayer_ClearLockTarget_005A7150(self);
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &viewPoint, &aimPoint);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = FLT_MAX;
    if (self->target) {
        MarkIgnoreEntity_004D1040(self->target);
    }
    MarkIgnoreEntity_004D1040(self);
    if (ColLine_t_FindClosestHitEx_004D6490(&line, LOCK_LINE_MASK, 1, 1, &hit, &distance, 0, 1)) {
        if (hit.hitKind == HIT_ENTITY && (hit.entity->classFlags & CLASS_1F) == CLASS_1F) {
            CPlayer_SelectTarget_00435386(self, self->lockMode, LockMaxDistance(self), g_KeepLockAngle_006D0268,
                                          (float)g_LockTurnTime_006D0248, 0.0f, -1.0f);
        } else {
            if (self->target) {
                self->target = nullptr;
            }
            AT(Vec4, &self->aimPosition, 0) = aimPoint;
        }
    } else if (!self->target) {
        CPlayer_ClearLockTarget_005A7150(self);
    }
    PopIgnoreEntity_004D1030();
}

// Turns the player's heading and pitch to the wanted ones, over the lock's turn time if some of it is left.
static inline void TurnToAim(CPlayer* self, float heading, float pitch)
{
    int32_t timeLeft = LockTurnLeft(self);
    if (timeLeft <= 0) {
        CallThis<void>(VFUNC(self, 0x1C0), self, heading, (int32_t)1);  // SetHeading
        if (self->lockMode != LOCK_MODE_1) {
            self->pitch = pitch;
        }
        if (CPlayer_IsLockedOn_004F7510(self)) {
            CPlayer_ClearLockTarget_005A7150(self);
        }
        return;
    }

    LockTurnLeft(self) = timeLeft - (int32_t)GetFrameDeltaMs_004F79B0();
    if (LockTurnLeft(self) <= 0) {
        LockTurnLeft(self) = 0;
    }
    float headingToGo = (float)((double)heading - self->lockStartHeading);
    float pitchToGo = (float)((double)pitch - self->lockStartPitch);
    if (headingToGo > 180.0f) {
        headingToGo = (float)-(360.0 - headingToGo);
    }
    if (headingToGo < -180.0f) {
        headingToGo = (float)(headingToGo + 360.0);
    }
    // 1 at the start of the turn, 0 at its end, along half a sine wave
    float halfTurn = (float)((double)LockTurnLeft(self) / LockTurnTotal(self));
    halfTurn = (float)(halfTurn * 180.0);
    float remaining = (float)((1.0 - SinF_0057DB80(FloorToInt_0041A2E0(halfTurn) + 90)) * 0.5);
    float newHeading = (float)(heading - (double)remaining * headingToGo);
    float newPitch = (float)(pitch - (double)pitchToGo * remaining);
    if (newHeading < 0.0f) {
        newHeading = (float)(newHeading + 360.0);
    }
    if (newHeading > 360.0f) {
        newHeading = (float)(newHeading - 360.0);
    }
    CallThis<void>(VFUNC(self, 0x1C0), self, newHeading, (int32_t)1);  // SetHeading

    if (CPedBodyAnim_t_IsInWallState_00402B00(self->m_pBodyAnim)) {
        float fromWall = (float)((double)newHeading - WallHeading(self));
        WallAngle(self) = fromWall;
        if (fromWall > 180.0f) {
            WallAngle(self) = (float)(fromWall - 360.0);
        } else if (fromWall < -180.0f) {
            WallAngle(self) = (float)(fromWall + 360.0);
        }
        AT(int32_t, self, 0x3AC) = 0;
    }
    if (self->lockMode != LOCK_MODE_1) {
        self->pitch = newPitch;
    }
}

// Decides by distance whether the lock aims at the target's head: on when the target comes within the first lock-on
// range, off when it moves out of the second. Some weapons never do.
static inline void UpdateHeadTargeting(CPlayer* self)
{
    CAmmoWeaponTypeData* weaponType = HeldFirearmType(self);
    Vec4 ownPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 headPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    CPlayer_GetAimPoint_005A2660(self, self, &ownPoint, 0);
    int32_t wasSet = (self->target->pedFlags & PED_FLAG_HEAD_IN_VIEW) == PED_FLAG_HEAD_IN_VIEW;
    CPed_SetPedFlag_004F95C0(self->target, PED_FLAG_HEAD_IN_VIEW, 1);
    CPlayer_GetAimPoint_005A2660(self, self->target, &headPoint, 1);
    CPed_SetPedFlag_004F95C0(self->target, PED_FLAG_HEAD_IN_VIEW, wasSet);

    Vec4 difference;
    Vec3Sub_00415CA0(&difference, &headPoint, &ownPoint);
    float distance = Vec3_Length_0060DA40(&difference);
    float headRange = weaponType->lockonTargetRanges[0];
    if (headRange > distance && headRange <= LastTargetDistance(self)) {
        CPed_SetPedFlag_004F95C0(self->target, PED_FLAG_HEAD_IN_VIEW, 1);
    } else {
        double bodyRange = weaponType->lockonTargetRanges[1] + 1.0;
        if (bodyRange <= distance && bodyRange > LastTargetDistance(self)) {
            CPed_SetPedFlag_004F95C0(self->target, PED_FLAG_HEAD_IN_VIEW, 0);
        }
    }
    LastTargetDistance(self) = distance;
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (((CCollectableTypeData*)item->typeData)->collectableType == ITEM_7F) {
        CPed_SetPedFlag_004F95C0(self->target, PED_FLAG_HEAD_IN_VIEW, 0);
    }
}

// Steps back to 0.8 m from a locked melee target that lies on the ground (or from any with item 6E).
static inline void KeepDistanceToTarget(CPlayer* self)
{
    Vec4 targetPosition = *Position(self->target);
    Vec4 away;
    Vec3Sub_00415CA0(&away, Position(self), &targetPosition);
    float height = Position(self)->y;
    away.y = 0.0f;
    if (!CPedBodyAnim_t_IsFallenOrDying_00427261(self->target->m_pBodyAnim)
        && CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) != ITEM_6E) {
        return;
    }
    if (!(Vec3_Length_0060DA40(&away) <= (double)0.8f)) {
        return;
    }
    Vec3Normalise_0041A840(&away);
    Vec4 offset;
    Vec4 sum;
    Vec4* position = Position(self);
    Vec4_t_Set_00414BF0(position,
                        VectorAdd_004308D0(&sum, &targetPosition, VectorScale_00430900(&offset, &away, 0.8f)));
    Position(self)->y = height;
}

// Each frame while there may be a lock: checks that the target is still good, turns the player to it and works out
// where the shots go.
// @fn 0x005AA3A0 void(ecx)
extern "C" void CPlayer_UpdateAiming_005AA3A0(CPlayer* self)
{
    bool item6E = IsHoldingItem6E(self);
    bool melee = CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0 || item6E;
    bool firearm = CPed_HasFirearm_004F89A0(self) != 0 && !item6E;
    Vec4 viewPoint = *Position(self);
    GetCameraParams_005AF950(self, &viewPoint, &RootFrame(self)->local, 0);

    // Take up the last target again when it can be seen once more.
    if (!self->target) {
        CPed* last = (CPed*)self->lastLockTarget;
        if (last && last->health <= 0.0f) {
            self->lastLockTarget = nullptr;
        }
        last = (CPed*)self->lastLockTarget;
        if (last && CPlayer_CanTargetPed_005A2910(self, last, LockMaxDistance(self), g_KeepLockAngle_006D0268,
                                                  &viewPoint)) {
            self->target = (CPed*)self->lastLockTarget;
        }
    }
    if (self->tranqHits != 0) {
        CPlayer_ClearLockTarget_005A7150(self);
        return;
    }
    if (self->target && IsLostAsTarget(self->target)) {
        CPlayer_ClearLockTarget_005A7150(self);
        CPlayer_UpdateLockTarget_0041F091(self, 1);
        return;
    }
    if (self->lockMode == LOCK_MODE_2 && self->target && ((CAutoPed*)self->target)->target == (CAutoPed*)self) {
        CPlayer_ClearLockTarget_005A7150(self);
        return;
    }
    if (self->lockMode == LOCK_MODE_1 && self->m_pTorsoAnim->m_state != TORSO_0A
        && (CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) || self->turnAnimSpeed != 0.0f)) {
        CPlayer_ClearLockTarget_005A7150(self);
        return;
    }
    if (self->pedFlags & PED_FLAG_800) {
        if (self->target) {
            CallThis<void>(VFUNC(self->target, 0x50), self->target, (int32_t)1);  // SetVisible
            int32_t aiming = CPlayer_IsAimingAtTarget_00597E20(self);
            CPlayer_GetAimPoint_005A2660(self, self->target, (Vec4*)&self->aimPosition, aiming);
        }
        CPlayer_ClearLockTarget_005A7150(self);
    }

    Vec4 aimPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 ownPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->target) {
        CallThis<void>(VFUNC(self->target, 0x50), self->target, (int32_t)1);  // SetVisible
        bool lockedWithFirearm = (self->playerFlags & PLAYER_LOCKED_ON) && CPed_HasFirearm_004F89A0(self);
        CPlayer_GetAimPoint_005A2660(self, self->target, &aimPoint, lockedWithFirearm);
    } else {
        aimPoint = AT(Vec4, &self->aimPosition, 0);
    }
    CPlayer_GetAimPoint_005A2660(self, self, &ownPoint, 0);
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, &aimPoint, &ownPoint);
    float distance = Vec3_Length_0060DA40(&toTarget);
    if (LockMaxDistance(self) + 1.5 < distance) {
        CPlayer_ClearLockTarget_005A7150(self);
        return;
    }
    if (!melee) {
        CheckAimLine(self, viewPoint, aimPoint);
    }
    if (!(self->playerFlags & PLAYER_LOCKED_ON)) {
        return;
    }

    Vec4 scratch;
    if (self->target && !CPedBodyAnim_t_IsFallenOrDying_00427261(self->target->m_pBodyAnim) && melee) {
        Vec4 chestHeight = {0.0f, 1.4f, 0.0f, 0.0f};
        aimPoint = *VectorAdd_004308D0(&scratch, Position(self->target), &chestHeight);
    }

    // Heading from the horizontal direction to the aim point
    toTarget = *Vec3Sub_00415CA0(&scratch, &aimPoint, melee ? Position(self) : &viewPoint);
    float scale = (float)(1.0 / Length2(toTarget.x, toTarget.z));
    Vec2 flat = {scale * toTarget.x, scale * toTarget.z};
    float heading = AngleFromCosine((float)(flat.x * 0.0 + flat.y));
    if (toTarget.x < 0.0f) {
        heading = (float)(360.0 - heading);
    }

    // Pitch, positive downwards, always from the view point
    toTarget = *Vec3Sub_00415CA0(&scratch, &aimPoint, &viewPoint);
    float horizontal = Length2(toTarget.x, toTarget.z);
    scale = (float)(1.0 / Length2(horizontal, toTarget.y));
    float sine = scale * toTarget.y;
    float pitch;
    if (__builtin_fabsf(sine) < (double)1e-4f) {
        pitch = 0.0f;
    } else {
        ClampFloat_004202B0(&sine, -1.0f, 1.0f);
        pitch = -ToDegrees(ArcSin_0049AA50(sine));
    }

    TurnToAim(self, heading, pitch);
    ClampFloat_004202B0(&self->pitch, g_MinAimPitch_00699188, g_MaxAimPitch_0069918C);
    if (!self->target) {
        return;
    }

    int32_t aiming = CPlayer_IsAimingAtTarget_00597E20(self);
    CPlayer_GetAimPoint_005A2660(self, self->target, (Vec4*)&self->aimPosition, aiming);
    if (HasHeadTarget(self->target) && firearm) {
        UpdateHeadTargeting(self);
    }
    if (CPlayer_IsTargetLockActive_004278F6(self) && melee) {
        KeepDistanceToTarget(self);
    }
}

// Keeps the aim pitch within its limits and passes it to the upper body, except for item 6E.
static inline void UpdateAimPitch(CPlayer* self)
{
    if (!(self->pedFlags & PED_FLAG_AIMING)) {
        AimPitch(self) = 0.0f;
        return;
    }
    float minPitch = g_MinAimPitch_00699188;
    if ((uint8_t)CPed_IsCrouching_004F8D70(self)) {
        minPitch = -20.0f;
    } else {
        int32_t state = self->m_pBodyAnim->currentState;
        if (state == BODY_41 || state == BODY_42) {
            minPitch = -5.0f;
        }
    }
    if (minPitch > self->pitch) {
        self->pitch = minPitch;
    } else if (g_MaxAimPitch_0069918C < self->pitch) {
        self->pitch = g_MaxAimPitch_0069918C;
    }
    if (!IsHoldingItem6E(self)) {
        AimPitch(self) = self->pitch;
    }
}

// Aiming freely with a gun: turns the upper body to where the crosshair points.
static inline void AimAtCrosshair(CPlayer* self)
{
    if (!CCharacter_GetCurrentInventoryItem_00421A6F(self) || !CPlayer_IsFreeAiming_00599290(self)
        || CPed_IsHoldingThrowable_004F8A20(self)) {
        g_MaxAimTwistYaw_00699190 = 10.0f;
        return;
    }
    g_MaxAimTwistYaw_00699190 = 50.0f;
    Vec4 crosshair = *GetCrosshairData_00434F26();
    Vec4 forward = {0.0f, 0.0f, 1.0f, 0.0f};
    Matrix toLocal;
    Matrix_t_operatorAssign_004ADEE0(&toLocal, &RootFrame(self)->local);
    Matrix_SetTransposed3x3_0057EEE0(&toLocal, &RootFrame(self)->local);
    Vec3_RotateBy_00580390(&crosshair, &crosshair, &toLocal);

    Vec4 vertical = {forward.x, crosshair.y, crosshair.z, 0.0f};
    float pitch = Vec3_AngleTo_00580210(&forward, vertical);
    if (!(crosshair.y < 0.0f)) {
        pitch = -pitch;
    }
    if (g_MinAimPitch_00699188 > pitch) {
        pitch = g_MinAimPitch_00699188;
    } else if (g_MaxAimPitch_0069918C < pitch) {
        pitch = g_MaxAimPitch_0069918C;
    }
    AimPitch(self) = pitch;

    Vec4 sideways = {crosshair.x, forward.y, crosshair.z, 0.0f};
    float yaw = Vec3_HorizontalAngleTo_00580050(&forward, sideways);
    if (g_MaxAimTwistYaw_00699190 < __builtin_fabsf(yaw)) {
        yaw = yaw < 0.0f ? -g_MaxAimTwistYaw_00699190 : g_MaxAimTwistYaw_00699190;
    }
    AimTwist(self) = yaw;
}

// Moves the spread of the crosshair on the screen to the wanted one, by half a unit per second.
static inline void UpdateCrosshairSpread(CPlayer* self)
{
    if (g_CrosshairVisible_0075B110 != 0) {
        if (ShownSpread(self) < self->crosshairSpread) {
            ShownSpread(self) = (float)(GetFrameDelta_004892F0() * 0.5 + ShownSpread(self));
            if (self->crosshairSpread < ShownSpread(self)) {
                ShownSpread(self) = self->crosshairSpread;
            }
        } else if (ShownSpread(self) > self->crosshairSpread) {
            double spread = ShownSpread(self);
            ShownSpread(self) = (float)(spread - GetFrameDelta_004892F0() * 0.5);
            if (self->crosshairSpread > ShownSpread(self)) {
                ShownSpread(self) = self->crosshairSpread;
            }
        }
        g_CrosshairLockDisabled_0075B114 = (self->playerFlags & PLAYER_FLAG_4000000) == PLAYER_FLAG_4000000;
        Sub_0053E070(ShownSpread(self));
    } else if (UsingMouse(self) != 0 && CPed_HasFirearm_004F89A0(self) && !(self->playerFlags & PLAYER_FREE_LOOK)
               && g_CutsceneRunning_0078D584 == 0 && g_InputEnabled_006B17C4 != 0) {
        ShownSpread(self) = 0.0f;
        g_CrosshairLockDisabled_0075B114 = 1;
        Sub_0053E070(0.0f);
        SetCrosshairVisible_0053E040(1, true);
    } else {
        ShownSpread(self) = 0.0f;
    }
}

// The frame time, or a very short time while the game stands still.
static inline float TimeStep()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 1e-4f;
}

// Counts a timer down, or starts it again once it has run out.
static inline void StepActionTimer(float* timer)
{
    if (*timer <= (double)1e-4f) {
        *timer = g_ActionHoldTime_006D02B0;
    } else {
        *timer = *timer - TimeStep();
    }
}

// Looks for things to do and people to execute; the checks are spread over time.
static inline void UpdateActionChecks(CPlayer* self)
{
    if (!CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0) && self->pedState < PED_STATE_0A) {
        CPlayer_ResetHoldTimers_005985C0(self);
        self->selectedWeaponSlot = ACTION_NONE;  // misnamed: the action on offer
    } else {
        StepActionTimer(&AT(float, self, 0x123C));  // picking up
        StepActionTimer(&AT(float, self, 0x1240));  // attacking somebody on the ground
        StepActionTimer(&AT(float, self, 0x1244));  // bodies
        CPlayer_ChooseAction_005A4080(self, 0);
    }

    if (ExecutionCheckTimer(self) <= (double)1e-4f) {
        CPlayer_CheckEnvironmentExecution_005A5ED0(self, 0);
        if (self->executionState != EXECUTION_STATE_4) {
            if (self->executionsAllowed) {
                CPlayer_CheckJumpExecution_005A2E80(self, 0);
            }
            if (self->executionState != EXECUTION_STATE_JUMP) {
                CPlayer_CheckExecution_005A3280(self, 0);
            }
        }
        ExecutionCheckTimer(self) = g_ExecutionCheckInterval_006D02B4;
    } else {
        ExecutionCheckTimer(self) = ExecutionCheckTimer(self) - TimeStep();
    }
}

static inline void EndQte(CPlayer* self)
{
    InputState_t_ResetReleasedMask_0056F950();
    QteGame_t_ShowHudElements_005974C0(1);
}

// The sneak minigame while a hunter (QtePed) looks at the player: ends it when it is over one way or the other.
static inline void UpdateQte(CPlayer* self)
{
    float& cooldown = AT(float, self, 0x135C);
    CAutoPed* ped = QtePed(self);
    if (ped->health <= 0.0f || (self->pedFlags & PED_FLAG_4000000) || ped->tranqHits != 0) {
        cooldown = 0.0f;
        self->qteActive = false;
        StopLookAtEntity_005AF930(self);
        EndQte(self);
        return;
    }
    if (g_ExecutionTimeValid_0076E5B2) {
        cooldown = 0.0f;
        self->qteActive = false;
        StopLookAtEntity_005AF930(self);
        return;
    }
    if (cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78)) {
        self->qteTimeLeft = 0.0f;
        self->qteActive = false;
        cooldown = 0.5f;
        StopLookAtEntity_005AF930(self);
        QteGame_t_ShowHudElements_005974C0(1);
        return;
    }

    double timeLeft = self->qteTimeLeft;
    self->qteTimeLeft = (float)(timeLeft - GetFrameDelta_004892F0());
    if (!CPedBodyAnim_t_IsStandingState_004034F6(self->m_pBodyAnim)) {
        self->qteTimeLeft = -1.0f;
    }
    if (!(self->qteTimeLeft < 0.0f)) {
        return;
    }
    StartLookAtEntity_005AF8D0(self, QtePed(self));
    self->qteTimeLeft = 0.0f;
    CPlayer_AddStress_00598960(self, g_QteFailStress_006F9050);
    if (!(AT(float, self, 0x1358) < 0.0f)) {
        return;
    }
    CPed_SetPedFlag_004F95C0(QtePed(self), PED_FLAG_400, 0);
    AIEntity_t* hunter = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, QtePed(self));
    if (AT(uint8_t, self, 0x1351) == 0) {
        g_VisionLightBias_006EB034 = 255.0f;
        AIEntity_t_CancelCurrentPerform_00420730(hunter);
        Sub_00425590(hunter);
        cooldown = 2.0f;
        g_AiManager_006E5F78.playerSpotted = 1;
        CPlayer_StartQteFailExecution_005A0630(self, QtePed(self));
        StopLookAtEntity_005AF930(self);
        TriggerEntityEvent_005DFCC0(self, EVENT_QTE_FAILED);
    } else {
        cooldown = 0.0f;
        StopLookAtEntity_005AF930(self);
        TriggerEntityEvent_005DFCC0(self, EVENT_QTE_66);
    }
    self->qteActive = false;
    EndQte(self);
}

// The time after a sneak minigame, at the end of which hunters see normally again.
static inline void UpdateQteCooldown(CPlayer* self)
{
    float& cooldown = AT(float, self, 0x135C);
    if (!(cooldown > 0.0f) || CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(self->m_pBodyAnim)) {
        return;
    }
    double before = cooldown;
    cooldown = (float)(before - GetFrameDelta_004892F0());
    if (cooldown < 0.0f) {
        if (AT(int32_t, self, 0x1370) != 0) {
            g_VisionLightBias_006EB034 = 0.0f;
            AT(int32_t, self, 0x1370) = 0;
        }
        cooldown = 0.0f;
    }
}

// The player's update after the controls: aim, CAutoPed's own update, camera shake of shots, crosshair and scope,
// heartbeat and breath, automatic reload, stamina, things to do and people to execute, and the sneak minigame.
// @fn 0x005AB140 void(ecx)
extern "C" void CPlayer_PostProcess_005AB140(CPlayer* self)
{
    cAI_Manager_t_IsExecutionActive_0042F6D0(&g_AiManager_006E5F78);  // result unused
    if (g_GameState_006D3834 != 1) {
        return;
    }
    UpdateAimPitch(self);
    AimAtCrosshair(self);

    if (self->health > 0.0f) {
        if (self->playerFlags & PLAYER_LOCKED_ON) {
            CPlayer_UpdateAiming_005AA3A0(self);
        } else if (self->target && self->target->health <= 0.0f) {
            CPlayer_ClearLockTarget_005A7150(self);
        }
    } else {
        CPlayer_ClearLockTarget_005A7150(self);
    }

    // The update shows the scope and the crosshair again if they are still wanted.
    bool hadNoScope = IsScopeOverlayShown_0053E0C0() == 0;
    HideScopeOverlay_0053E0B0();
    SetCrosshairVisible_0053E040(0, true);
    SetScopeOverlayType_0053E100(0);
    FiredShot(self) = false;
    CAutoPed_Update_0051FBB0(self);
    if (AT(uint8_t, self, 0x1025) == 1 && !FiredShot(self)) {
        StartCameraShake_00415471(0.1f, 30.0f);
        if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self))) {
            self->playerFlags &= ~PLAYER_FLAG_4000;
        }
    }
    FiredShotBefore(self) = FiredShot(self);

    if (!g_0076F4BD && self->health > 0.0f) {
        UpdateCrosshairSpread(self);
    }
    if (IsScopeOverlayShown_0053E0C0() == 1) {
        ShownSpread(self) = 0.0f;
        if (hadNoScope) {
            CPlayer_StartScope_005980C0(self, 1);
        }
    } else if (!hadNoScope) {
        CPlayer_StopScope_00598110(self);
    }

    CPlayer_UpdateNearestEnemyInFront_0059DCC0(self);
    if (g_CutsceneRunning_0078D584 == 0) {
        if (cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78)) {
            self->playerFlags |= PLAYER_SPOTTED;
        } else if ((self->playerFlags & PLAYER_SPOTTED) && !CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim)) {
            self->playerFlags &= ~PLAYER_SPOTTED;
        }
    }
    g_PlayerStamina_0075B794 = self->stamina;
    CPlayer_UpdateHeartbeat_0059B680(self);
    CPlayer_UpdateBreathingSound_005989F0(self);

    // Reload an empty gun
    if (CPed_HasFirearm_004F89A0(self)) {
        CAmmoWeapon* weapon = (CAmmoWeapon*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->primaryShot;
        if (weapon->reserveAmmo != 0 && weapon->clipAmmo == 0 && CPed_IsFreeToAct_004FAFF0(self, 0, 1)) {
            CPedTorsoAnim_t_StartReload_00492B30(self->m_pTorsoAnim);
            CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        }
    }
    CPlayer_UpdateStamina_005992F0(self);
    UpdateActionChecks(self);

    if (self->aimSpread > 1.0f) {
        float spread = (float)(self->aimSpread - (double)TimeStep() * g_AimSpreadRecovery_006D02C4);
        self->aimSpread = spread < 1.0f ? 1.0f : spread;
    }

    // Free look: remember where the player stands and step back from there.
    if (self->freeLookActive && g_FixedPositionFrames_0076F65C == 0.0f) {
        self->warpPending = true;
        AT(Vec4, &self->warpPosition, 0) = *Position(self);
        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&back, Row(&RootFrame(self)->local, 2), 0.325f);
        Vec4* position = Position(self);
        Vec3_Sub_0060D830(position, position, &back);
        Frame_t_MarkDirty_005C0820(RootFrame(self));
    }
    CPlayer_UpdateCollisionRadius_00599FA0(self);

    if (self->qteActive) {
        UpdateQte(self);
    } else {
        UpdateQteCooldown(self);
    }
    FaceAnim_t_Update_005F8C30(self->faceAnim, 0);
}
