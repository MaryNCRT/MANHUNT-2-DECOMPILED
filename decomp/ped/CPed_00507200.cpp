// CPed: turns the wanted move mode, ped state and inputs into body and torso animation states each
// frame, and starts a grapple with the nearest ped in front.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/SearchSphere_t.h"

extern "C" {
extern int32_t g_GameState_006D3834;
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_RenderCount_00789478;                 // switched when obstacles have to be probed again (?)
extern uint8_t g_PlayerCamera_0076F240[];  // the first byte forces the aiming stance (?)
extern CPed* g_PlayerEntity_0075752C;
extern LureTrajectory_t g_LureTrajectory_007970A8;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern Vec4 g_AxisY_006B3228;
extern float g_MatrixBlendTime_00699180;
extern float g_MaxAimTwistYaw_00699190;
extern float g_GrappleReach_006991D4;          // 1.1
extern float g_GrappleMaxHeight_006991D8;      // 0.5
extern float g_GrappleMaxAimAngle_006991DC;    // 30 degrees
extern float g_GrappleMaxFacingAngle_006991E0; // 180 degrees
extern float g_GrappleDistance_006991E4;       // 1.2

// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004F7530 eax(ecx)
int32_t CPedBodyAnim_t_WasMoving_004F7530(CPedBodyAnim_t* self);
// @abi 0x0048DCF0 void(ecx,s0)
void CPedBodyAnim_t_SetStateTurn1_0048DCF0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x007CE080 void(ecx)
void CPedBodyAnim_t_SetStateCombatStanceTurn_007CE080(CPedBodyAnim_t* self);
// @abi 0x007CDDF0 void(ecx)
void CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(CPedBodyAnim_t* self);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0043E1F0 eax(ecx)
int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CA20 void(ecx,s0)
void CPedBodyAnim_t_SetStateMove1_0048CA20(CPedBodyAnim_t* self, int32_t animId);
// The current body animation, or the first one still blending.
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x004F7670 eax(ecx)
int32_t CPedBodyAnim_t_IsWallTransitionAnim_004F7670(CPedBodyAnim_t* self);
// @abi 0x004F7580 eax(ecx)
int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self);
// @abi 0x004F75F0 eax(ecx)
int32_t CPedBodyAnim_t_IsUsingObject_004F75F0(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x0048BE40 eax(ecx)
int32_t CPedBodyAnim_t_IsDeadbodyGasDropAnim_0048BE40(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x00402680 eax(ecx)
int32_t CPedBodyAnim_t_IsInState22To26_00402680(CPedBodyAnim_t* self);
// @abi 0x00402900 eax(ecx)
int32_t CPedBodyAnim_t_IsFiring_00402900(CPedBodyAnim_t* self);
// @abi 0x0048F290 void(ecx,s0,s1)
void CPedBodyAnim_t_SetDamage_0048F290(CPedBodyAnim_t* self, int32_t animId, float startTime);
// @abi 0x007CE3E0 eax(ecx,s0)
int32_t CPedBodyAnim_t_StartGrappleAttackIndex_007CE3E0(CPedBodyAnim_t* self, int32_t weapon);
// @abi 0x007CE300 eax(ecx)
int32_t CPedBodyAnim_t_StartGrappleAttack_007CE300(CPedBodyAnim_t* self);

// @abi 0x004F78C0 eax(ecx)
int32_t CPedTorsoAnim_t_IsHolding_004F78C0(CPedTorsoAnim_t* self);
// @abi 0x004A7700 eax(ecx)
int32_t CPedTorsoAnim_t_IsReloading_004A7700(CPedTorsoAnim_t* self);
// @abi 0x00437890 eax(ecx)
int32_t CPedTorsoAnim_t_IsCockingGun_00437890(CPedTorsoAnim_t* self);
// @abi 0x00492B30 eax(ecx)
int32_t CPedTorsoAnim_t_StartReload_00492B30(CPedTorsoAnim_t* self);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
// @abi 0x00493500 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartDamage_00493500(CPedTorsoAnim_t* self, int32_t anim);
// @abi 0x00491820 void(ecx,s0,s1)
void CPedTorsoAnim_t_SetStateAnim_00491820(CPedTorsoAnim_t* self, int32_t state, int32_t anim);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);

// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CPed* self);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CPed* self);
// @abi 0x00515D70 void(s0)
void UpdateCrawling_00515D70(CPed* ped);
// @abi 0x00516400 void(s0)
void StartCrouchTurn_00516400(CPed* ped);
// @abi 0x00516960 void(s0)
void TryStartCrouch_00516960(CPed* ped);
// @abi 0x00516AA0 void(s0)
void UpdateCrouchMovement_00516AA0(CPed* ped);
// @abi 0x005170D0 void(s0)
void ProcessDiveEnd_005170D0(CPed* ped);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F8500 void(ecx)
void CPed_ResetPedState_004F8500(CPed* self);
// @abi 0x004F8640 eax(ecx)
int32_t CPed_GetWallSide_004F8640(CPed* self);
// @abi 0x004F86E0 eax(ecx,s0)
int32_t CPed_TryAttackFallenPed_004F86E0(CPed* self, int32_t startAttack);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A00 eax(ecx)
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F8AC0 eax(ecx)
int32_t CPed_IsHoldingResponder_004F8AC0(CPed* self);  // only the low byte counts
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);  // only the low byte counts
// @abi 0x004F8DA0 al(ecx)
bool Sub_004F8DA0(CPed* self);  // true in body state 0x32, against a wall
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x004F91C0 al(ecx,s0)
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FAD30 void(ecx)
void CPed_UpdateCombatStanceTimer_004FAD30(CPed* self);
// @abi 0x004FB120 void(ecx)
void CPed_UpdateWallStandAnim_004FB120(CPed* self);
// @abi 0x004FDC50 eax(ecx,s0,s1)
int32_t CPed_TryGroundAttack_004FDC50(CPed* self, int32_t attackObjects, int32_t startAttack);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x0042E0C6 void(ecx,s0)
void CPed_StartWallPeekOrMove_0042E0C6(CPed* self, int32_t input);
// @abi 0x00504160 void(ecx,s0)
void CPed_UpdateWallPeek_00504160(CPed* self, int32_t input);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x00505590 void(ecx)
void CPed_UpdateWallMoveAlign_00505590(CPed* self);
// @abi 0x00505780 void(ecx)
void CPed_UpdateWallMove_00505780(CPed* self);
// @abi 0x00506400 void(ecx)
void CPed_FinishWallFire_00506400(CPed* self);
// @abi 0x00506470 eax(ecx,s0)
int32_t CPed_FindWallToHug_00506470(CPed* self, int32_t enter);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
// @abi 0x00507080 void(ecx,s0,s1,s2)
void CPed_StartTurnAnim_00507080(CPed* self, float angle, int32_t turnRound, int32_t playerTurnRound);
// @abi 0x0051D500 void(ecx)
void CAutoPed_ClearMoveRequest_0051D500(CAutoPed* self);

// @abi 0x005980C0 void(ecx,s0)
void CPlayer_StartScope_005980C0(CPlayer* self, int32_t enable);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x00599110 void(ecx)
void CPlayer_CountGetupPress_00599110(CPlayer* self);
// @abi 0x00599DB0 eax(ecx)
int32_t CPlayer_HasEnoughStamina_00599DB0(CPlayer* self);
// @abi 0x00599EA0 al(s0)
bool CPlayer_IsWeaponSlotEnabled_00599EA0(word_t slot);
// @abi 0x00599F90 st0(ecx)
float CPlayer_GetExecutionHoldTime_00599F90(CPlayer* self);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x004040A2 eax(s0,s1)
int32_t IsActionActive_004040A2(int32_t action, int32_t held);
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x00414DA0 st0()
float GetGameTimeSeconds_00414DA0();

// @abi 0x0051BFD0 void(ecx,s0)
void CObstacleProbe_t_ProbeForward_0051BFD0(CObstacleProbe_t* self, int32_t running);
// @abi 0x00518940 void(ecx,s0,s1:b)
void CObstacleProbe_t_StartClimbOver_00518940(CObstacleProbe_t* self, int32_t unused, bool fromCover);
// @abi 0x0058B9C0 void(ecx)
void Sub_0058B9C0(CCharacterPhysics* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x004F74D0 eax(ecx)
int32_t CAmmoWeapon_CanReload_004F74D0(CAmmoWeapon* self);
// @abi 0x005FC600 void(ecx,s0)
void LureTrajectory_t_SetPlayer_005FC600(LureTrajectory_t* self, CPed* player);
// @abi 0x005FCBE0 void(ecx)
void LureTrajectory_t_Update_005FCBE0(LureTrajectory_t* self);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x004202B0 void(s0,s1,s2)
void ClampFloat_004202B0(float* value, float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// Clears a matrix.
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);

// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(SearchSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D6660 eax(ecx)
int32_t ColLine_t_TestAnything_004D6660(ColLine_t* self);
// @abi 0x0048D3C0 void(s0)
void cAI_Manager_t_StopEntityPerforming_0048D3C0(CEntity* entity);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
}

enum { CLASS_PLAYER = 0x20F, CLASS_WEAPON = 0x3001 };

enum PedState {
    PED_STATE_SNEAK = 3,     // (?) the default for the player; AI peds while input 28 is on
    PED_STATE_UNUSED = 4,    // its handler is an empty function
    PED_STATE_CRAWL = 5,
    PED_STATE_CROUCH = 6,
    PED_STATE_DIVE = 7,
    PED_STATE_AIM = 8,
    PED_STATE_COMBAT = 9,
    PED_STATE_WALL_A = 10,  // the wall states: A and C stand, B and D move
    PED_STATE_WALL_B = 13,
    PED_STATE_WALL_C = 14,
    PED_STATE_WALL_D = 17,
    PED_STATE_CARRY_BODY = 18,
    PED_STATE_CARRY = 19,  // (?)
    PED_STATE_CLIMBING = 20,
};

enum MoveMode { MOVE_NONE, MOVE_WALK, MOVE_RUN, MOVE_SPRINT };

enum { BODY_STATE_CRAWL = 0x45, ANIM_NONE = 0x820 };

enum PedFlag : uint32_t {
    PEDFLAG_USES_SHADOW_STANCE = 0x10,
    PEDFLAG_AIMING = 0x200,
    PEDFLAG_BUSY = 0x400,
    PEDFLAG_COMBAT_STANCE = 0x1000,
    PEDFLAG_AIM_STANCE = 0x4000,
    PEDFLAG_GRAPPLING = 0x40000,
    PEDFLAG_GRAPPLED = 0x80000,
    PEDFLAG_BLOCKING = 0x100000,
};

static const float kNoPitch = 3.4028234663852886e+38f;

static inline bool IsPlayer(const CPed* ped) { return ped->classFlags == CLASS_PLAYER; }
static inline CPlayer* AsPlayer(CPed* ped) { return (CPlayer*)ped; }
static inline bool IsCrouching(CPed* ped) { return (uint8_t)CPed_IsCrouching_004F8D70(ped) != 0; }
static inline const Matrix* RootMatrix(const CPed* ped) { return &((Clump_t*)ped->clump)->rootFrame->local; }
static inline const Vec4* Forward(const CPed* ped) { return (const Vec4*)RootMatrix(ped)->m[2]; }
static inline const Vec4* Position(const CPed* ped) { return (const Vec4*)RootMatrix(ped)->m[3]; }
static inline Vec4* Row(Matrix* matrix, int32_t row) { return (Vec4*)matrix->m[row]; }

// Whether a ped with no move mode should play a turn animation instead of standing.
static bool WantsTurn(CPed* self)
{
    if (IsPlayer(self) && AT(int32_t, self, 0x1134) != 0) {
        return fabs(self->turnAnimSpeed) > 20.0f && fabs(AT(float, self, 0x4BC)) < 20.0f &&
               (AsPlayer(self)->playerFlags & 1) == 0;
    }
    if (self->forcedStandAnim != ANIM_NONE) {
        return true;
    }
    if (fabs(self->turnAnimSpeed) > 0.0f &&
        (fabs(self->turnDelta) == g_MaxAimTwistYaw_00699190 || (self->pedFlags & PEDFLAG_AIM_STANCE))) {
        return true;
    }
    return self->turnDelta != 0.0f && !CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) &&
           !CPedBodyAnim_t_WasMoving_004F7530(self->m_pBodyAnim) && self->turnAnimSpeed == 0.0f;
}

static void UpdateTurning(CPed* self)
{
    if (self->forcedStandAnim != ANIM_NONE) {
        CPedBodyAnim_t_SetStateTurn1_0048DCF0(self->m_pBodyAnim, self->forcedStandAnim);
        return;
    }

    bool combatStance = (self->pedFlags & PEDFLAG_COMBAT_STANCE) != 0;
    int32_t anim;
    switch (self->pedState) {
    case 0:
        if (combatStance) {
            CPedBodyAnim_t_SetStateCombatStanceTurn_007CE080(self->m_pBodyAnim);
            return;
        }
        if (CCharacter_IsInShadow_00411EE7(self) && IsPlayer(self) &&
            (AsPlayer(self)->playerFlags & 0x20000) == 0) {
            anim = 0xD;
        } else {
            anim = IsPlayer(self) ? 0xA : 0xB;
        }
        break;
    case 1:
        anim = 0xB;
        break;
    case 2:
        if (combatStance) {
            CPedBodyAnim_t_SetStateCombatStanceTurn_007CE080(self->m_pBodyAnim);
            return;
        }
        anim = 0xC;
        break;
    case PED_STATE_SNEAK:
        if (combatStance) {
            CPedBodyAnim_t_SetStateCombatStanceTurn_007CE080(self->m_pBodyAnim);
            return;
        }
        anim = IsPlayer(self) && CCharacter_IsInShadow_00411EE7(self) ? 0xD : 0xA;
        break;
    case PED_STATE_CRAWL:
        UpdateCrawling_00515D70(self);
        return;
    case PED_STATE_CROUCH:
        StartCrouchTurn_00516400(self);
        return;
    case PED_STATE_DIVE:
        ProcessDiveEnd_005170D0(self);
        return;
    case PED_STATE_AIM:
        if (self->m_pBodyAnim->currentState == BODY_STATE_CRAWL) {
            UpdateCrawling_00515D70(self);
            return;
        }
        if (IsCrouching(self)) {
            StartCrouchTurn_00516400(self);
            return;
        }
        // fall through
    case PED_STATE_COMBAT: {
        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->currentState != 2 && bodyAnim->currentState != 3 && bodyAnim->m_blendDone != 0) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, 2, IsPlayer(self) ? 0xA : 0xB);
        }
        CPedBodyAnim_t_SetStateCombatStanceTurn_007CE080(self->m_pBodyAnim);
        return;
    }
    case PED_STATE_WALL_A:
    case PED_STATE_WALL_B:
    case PED_STATE_WALL_C:
    case PED_STATE_WALL_D:
        CPed_UpdateWallStandAnim_004FB120(self);
        AT(float, self, 0x48C) = 0.0f;
        return;
    case PED_STATE_CARRY_BODY:
        anim = 0xE;
        break;
    case PED_STATE_CARRY:
        anim = 0xF;
        break;
    default:
        return;
    }
    CPedBodyAnim_t_SetStateTurn1_0048DCF0(self->m_pBodyAnim, anim);
}

// Picks the standing animation for the ped state.
static void UpdateStandingAnim(CPed* self, CPedBodyAnim_t* bodyAnim)
{
    bool combatStance = (self->pedFlags & PEDFLAG_COMBAT_STANCE) != 0;
    int32_t anim;
    switch (self->pedState) {
    case 0:
        if (combatStance) {
            CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(bodyAnim);
            return;
        }
        if (CCharacter_IsInShadow_00411EE7(self) && IsPlayer(self) &&
            (AsPlayer(self)->playerFlags & 0x20000) == 0) {
            anim = CPlayer_HasEnoughStamina_00599DB0(AsPlayer(self)) ? 6 : 7;
        } else if (IsPlayer(self)) {
            anim = 0;
        } else {
            anim = CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 3 : 2;
        }
        break;
    case 1:
        anim = CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 3 : 2;
        break;
    case 2:
        if (combatStance) {
            CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(bodyAnim);
            return;
        }
        anim = CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 5 : 4;
        break;
    case PED_STATE_SNEAK: {
        if (combatStance) {
            CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(bodyAnim);
            return;
        }
        bool tired = IsPlayer(self) && !CPlayer_HasEnoughStamina_00599DB0(AsPlayer(self));
        if (IsPlayer(self) && self->isInShadow != 0) {
            anim = tired ? 7 : 6;
        } else {
            anim = tired ? 1 : 0;
        }
        break;
    }
    case PED_STATE_UNUSED:
        NullStub_004E1150();
        return;
    case PED_STATE_CRAWL:
        UpdateCrawling_00515D70(self);
        return;
    case PED_STATE_CROUCH:
        UpdateCrouchMovement_00516AA0(self);
        return;
    case PED_STATE_DIVE:
        ProcessDiveEnd_005170D0(self);
        return;
    case PED_STATE_AIM:
        if (bodyAnim->currentState == BODY_STATE_CRAWL) {
            UpdateCrawling_00515D70(self);
            return;
        }
        if (IsCrouching(self)) {
            UpdateCrouchMovement_00516AA0(self);
            return;
        }
        // fall through
    case PED_STATE_COMBAT:
        CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(bodyAnim);
        return;
    case PED_STATE_WALL_A:
    case PED_STATE_WALL_C:
        CPed_UpdateWallStandAnim_004FB120(self);
        AT(float, self, 0x48C) = 0.0f;
        return;
    case PED_STATE_WALL_B:
    case PED_STATE_WALL_D:
        CPed_UpdateWallMove_00505780(self);
        AT(float, self, 0x48C) = 0.0f;
        return;
    case PED_STATE_CARRY_BODY:
        anim = 8;
        break;
    case PED_STATE_CARRY:
        anim = 9;
        break;
    default:
        return;
    }
    CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, anim);
}

static void UpdateStanding(CPed* self)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsState9To12_0043E1F0(bodyAnim)) {
        return;
    }
    int32_t requested = bodyAnim->requestedState;
    if ((requested >= 9 && requested <= 12) || requested == 0x1F) {
        return;
    }

    UpdateStandingAnim(self, bodyAnim);

    if (self->m_pBodyAnim->currentState == 0xD) {
        self->m_pBodyAnim->m_wantedDirX = self->moveX;
        self->m_pBodyAnim->m_wantedDirZ = self->moveY;
    }
}

// Picks the walk or run animation for the ped state.
static void UpdateMovingAnim(CPed* self, bool running)
{
    int32_t anim;
    switch (self->pedState) {
    case 0:
    case 1:
        anim = running ? 0x3D : CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 0x29 : 0x1D;
        break;
    case 2:
        anim = running ? 0x3D : CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 0x39 : 0x2D;
        break;
    case PED_STATE_SNEAK:
        if (!running) {
            anim = 0x45;
        } else if (IsPlayer(self) && self->inputs[27] != 0 && (self->inputs[19] != 0 || self->inputs[20] != 0)) {
            anim = 0x3D;
        } else {
            anim = 0x49;
        }
        break;
    case PED_STATE_UNUSED:
        NullStub_004E1150();
        return;
    case PED_STATE_CRAWL:
        UpdateCrawling_00515D70(self);
        return;
    case PED_STATE_CROUCH:
        UpdateCrouchMovement_00516AA0(self);
        return;
    case PED_STATE_DIVE:
        ProcessDiveEnd_005170D0(self);
        return;
    case PED_STATE_AIM:
        if (self->m_pBodyAnim->currentState == BODY_STATE_CRAWL) {
            UpdateCrawling_00515D70(self);
            return;
        }
        if (IsCrouching(self)) {
            UpdateCrouchMovement_00516AA0(self);
            return;
        }
        anim = 0x4D;
        break;
    case PED_STATE_COMBAT:
        anim = 0x51;
        break;
    case PED_STATE_WALL_A:
    case PED_STATE_WALL_C:
        CPed_UpdateWallMoveAlign_00505590(self);
        return;
    case PED_STATE_CARRY_BODY:
        anim = 0x55;
        break;
    case PED_STATE_CARRY:
        anim = 0x59;
        break;
    default:
        return;
    }
    CPedBodyAnim_t_SetStateMove1_0048CA20(self->m_pBodyAnim, anim);
}

static void UpdateMoveMode(CPed* self)
{
    switch (self->moveMode) {
    case MOVE_NONE: {
        bool turn = WantsTurn(self);
        if (self->tranqHits != 0 && !IsPlayer(self)) {
            return;
        }
        if (turn) {
            UpdateTurning(self);
        } else {
            UpdateStanding(self);
        }
        return;
    }
    case MOVE_WALK:
        UpdateMovingAnim(self, false);
        break;
    case MOVE_RUN:
        UpdateMovingAnim(self, true);
        break;
    case MOVE_SPRINT:
        if (self->pedState == 0) {
            CPedBodyAnim_t_SetStateMove1_0048CA20(self->m_pBodyAnim, 0x41);
        }
        break;
    default:
        return;
    }
    self->m_pBodyAnim->m_wantedDirX = self->moveX;
    self->m_pBodyAnim->m_wantedDirZ = self->moveY;
}

// While another body state is requested, keeps the animation of the standing state (0) up to date.
static void UpdateStandStateAnim(CPed* self)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t current = bodyAnim->currentState;
    if (bodyAnim->requestedState == 0 || current == 0 || current == 1 || bodyAnim->m_blendDone == 0) {
        return;
    }

    int32_t anim;
    switch (self->pedState) {
    case 1:
        anim = CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 3 : 2;
        break;
    case 2:
        anim = CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 5 : 4;
        break;
    case PED_STATE_SNEAK:
        anim = (IsPlayer(self) || (self->pedFlags & PEDFLAG_USES_SHADOW_STANCE)) &&
                       CCharacter_IsInShadow_00411EE7(self)
                   ? 6
                   : 0;
        break;
    case PED_STATE_UNUSED:
        NullStub_004E1150();
        return;
    case PED_STATE_CRAWL:
        UpdateCrawling_00515D70(self);
        return;
    case PED_STATE_CROUCH:
        UpdateCrouchMovement_00516AA0(self);
        return;
    case PED_STATE_DIVE:
        ProcessDiveEnd_005170D0(self);
        return;
    case PED_STATE_AIM:
        if (current == BODY_STATE_CRAWL) {
            UpdateCrawling_00515D70(self);
            return;
        }
        if (IsCrouching(self)) {
            UpdateCrouchMovement_00516AA0(self);
            return;
        }
        // fall through
    case 0:
    case PED_STATE_COMBAT:
        if (IsPlayer(self)) {
            anim = 0;
        } else {
            anim = CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 3 : 2;
        }
        break;
    case PED_STATE_CARRY_BODY:
        anim = 8;
        break;
    case PED_STATE_CARRY:
        anim = 9;
        break;
    default:
        return;
    }
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0, anim);
}

// The player's crouch button, and standing up from a crouch with the climb button.
static void UpdateCrouchInput(CPed* self)
{
    bool crouch = self->inputs[46] != 0 && (AsPlayer(self)->playerFlags & 0x200000) == 0 && self->inputs[0] == 0 &&
                  self->m_pBodyAnim->currentState != 0x30 && (self->pedFlags & PEDFLAG_BUSY) == 0 &&
                  CPlayer_IsWeaponSlotEnabled_00599EA0(6) && self->inputs[21] == 0 && self->inputs[22] == 0;

    bool standUp = false;
    if (self->inputs[11] != 0 && IsCrouching(self) && self->pedState == PED_STATE_CROUCH &&
        CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->blendAmount > 0.8f) {
        standUp = true;
        self->inputs[11] = 0;
    }

    if (crouch || standUp) {
        TryStartCrouch_00516960(self);
        self->inputs[0] = 0;
    }
}

// Climbs over what is in front when the climb button is down and nothing forbids it.
static void UpdateClimbInput(CPed* self)
{
    if (self->inputs[11] == 0 || AT(int32_t, self, 0x220) != 0 ||
        CPedBodyAnim_t_IsWallTransitionAnim_004F7670(self->m_pBodyAnim) || !CPlayer_IsWeaponSlotEnabled_00599EA0(2)) {
        return;
    }
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(bodyAnim) || self->pedState == PED_STATE_CROUCH ||
        self->inputs[46] != 0 || CPedBodyAnim_t_IsUsingObject_004F75F0(bodyAnim)) {
        return;
    }
    Sub_0058B9C0((CCharacterPhysics*)self->physics);
    if ((self->pedFlags & PEDFLAG_BUSY) || ((CCharacterPhysics*)self->physics)->hasGroundContact == 0) {
        return;
    }

    bool running = CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) ||
                   CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim);
    if (self->lastProbeSwitch != g_RenderCount_00789478) {
        CObstacleProbe_t_ProbeForward_0051BFD0(&self->obstacleProbe, running);
    }
    if (AT(int32_t, self, 0x7FC) != 1) {  // the probe's result: 1 is nothing found
        CObstacleProbe_t_StartClimbOver_00518940(&self->obstacleProbe, 0, Sub_004F8DA0(self));
        self->inputs[4] = 0;
    }
}

// An attack button is down: pours gas, ends an execution hold, attacks a ped on the ground or
// makes the held item attack.
static void UpdateAttackInput(CPed* self)
{
    AT(float, self, 0x678) = GetGameTimeSeconds_00414DA0();
    CPlayer* player = IsPlayer(self) ? AsPlayer(self) : nullptr;

    if (player && player->carriedEntity &&
        (AT(uint32_t, AT(void*, player->carriedEntity, 0x6C), 0xB0) & 0x400000) &&
        !CPedBodyAnim_t_IsDeadbodyGasDropAnim_0048BE40(self->m_pBodyAnim) && player->selectedWeaponSlot != 5) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, 9, 0xF4);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        player->gasPouring = true;
        return;
    }

    CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self));  // result unused
    if (self->executionState == 2) {
        CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
        if (CPedTorsoAnim_t_IsHolding_004F78C0(torsoAnim)) {
            CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)torsoAnim->m_pCurAnim, 1.0f, 0);
        }
        self->executionState = 0;
        return;
    }

    bool lockedOn = player && (player->playerFlags & 1);
    bool torsoDisabled = self->m_pTorsoAnim->disabled != 0;
    if (lockedOn) {
        if (player->target && CPedBodyAnim_t_IsFallenOrDying_00427261(player->target->m_pBodyAnim) &&
            CPed_TryGroundAttack_004FDC50(self, 0, 1)) {
            return;
        }
    } else {
        // Both are always tried.
        bool attackedPed = CPed_TryAttackFallenPed_004F86E0(self, 1) != 0;
        bool attackedGround = CPed_TryGroundAttack_004FDC50(self, 0, 1) != 0;
        if (attackedPed || attackedGround) {
            return;
        }
    }
    if (torsoDisabled) {
        return;
    }

    if (!IsPlayer(self) ||
        (player->executionAnimHandle == -1 && !CPlayer_IsExecuting_005981B0(player)) ||
        MouseGesture_t_GetInstance_00594420()->gesture == 1) {
        int32_t attack = self->inputs[7] != 0 || CPed_IsHoldingThrowable_004F8A20(self) ? 1 : 2;
        CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        CallThis<void>(VFUNC(item, 0x8C), item, attack, (bool)(self->inputs[9] != 0), (bool)(self->inputs[10] != 0));
    }

    if (CPed_IsHoldingMeleeWeapon_004FDFC0(self) && self->m_pTorsoAnim->m_requestedState != 0xB &&
        self->pedState != PED_STATE_WALL_B && self->pedState != PED_STATE_WALL_D &&
        self->pedState != PED_STATE_WALL_A && self->pedState != PED_STATE_WALL_C) {
        CPed_LeaveWallCover_00505360(self, 0, 0);
    }
}

// Whether the block button puts the ped in the blocking stance.
static bool UpdateBlockInput(CPed* self)
{
    if (self->inputs[14] == 0) {
        if (self->pedState == PED_STATE_COMBAT) {
            CPed_ResetPedState_004F8500(self);
        }
        return false;
    }
    if (!CPed_IsHoldingMeleeWeapon_004FDFC0(self) && (uint8_t)CPed_IsHoldingResponder_004F8AC0(self) == 0) {
        return false;
    }
    int32_t torsoState = self->m_pTorsoAnim->m_state;
    return torsoState != 6 && torsoState != 7 && torsoState != 8 && !CPed_HasFirearm_004F89A0(self);
}

static void UpdateReloadInput(CPed* self)
{
    bool blocked = IsPlayer(self) && AT(uint8_t, self, 0x12EE) != 0;
    if (self->inputs[3] == 0 || blocked ||
        (CCharacter_GetCurrentInventoryItem_00421A6F(self)->classFlags & CLASS_WEAPON) != CLASS_WEAPON) {
        return;
    }

    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    CAmmoWeapon* weapon = (CAmmoWeapon*)item->primaryShot;
    // These two are loaded shell by shell and cocked (?)
    bool loadsSingly = CCollectable_GetType_00526960(item) == 0x2E || CCollectable_GetType_00526960(item) == 0x2F;
    if (!weapon || CWeapon_GetClass_00603490(weapon) != 3 || CPedTorsoAnim_t_IsReloading_004A7700(self->m_pTorsoAnim) ||
        (!CAmmoWeapon_CanReload_004F74D0(weapon) && CCollectable_GetType_00526960(item) != 0x6E)) {
        return;
    }

    if (!loadsSingly) {
        CPedTorsoAnim_t_StartReload_00492B30(self->m_pTorsoAnim);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        return;
    }
    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    if (torsoAnim->m_state == 3 || CPedTorsoAnim_t_IsCockingGun_00437890(torsoAnim)) {
        self->flags308 |= 0x80;  // reload later
        return;
    }
    CPedTorsoAnim_t_StartReload_00492B30(torsoAnim);
    CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
    if (weapon->clipAmmo > 0) {
        self->flags308 |= 0x40;
    } else {
        self->flags308 &= ~0x40u;
    }
}

// The aim button is up: leaves the aiming stance.
static void StopAiming(CPed* self)
{
    CPed_SetPedFlag_004F95C0(self, 0x40000000, 0);
    if (CPedBodyAnim_t_IsInWallState_00402B00(self->m_pBodyAnim)) {
        CPed_FinishWallFire_00506400(self);
        return;
    }

    bool crouchedAim = self->pedState == PED_STATE_CROUCH && (self->pedFlags & PEDFLAG_AIM_STANCE);
    if (!(self->pedFlags & PEDFLAG_AIMING) && self->pedState != PED_STATE_AIM && !crouchedAim) {
        return;
    }
    CPed_SetPedFlag_004F95C0(self, PEDFLAG_AIMING, 0);
    CPed_SetCombatStanceTimer_00503280(self, 0);
    CPed_UpdateCombatStanceTimer_004FAD30(self);
    CPed_SetPedFlag_004F95C0(self, PEDFLAG_AIM_STANCE, 0);

    if (self->pedState == PED_STATE_AIM) {
        int32_t bodyState = self->m_pBodyAnim->currentState;
        if (bodyState < 0x44 || bodyState > 0x49) {
            CPed_ResetPedState_004F8500(self);
        } else if (bodyState == BODY_STATE_CRAWL) {
            CPed_SetPedState_004F84F0(self, PED_STATE_CRAWL);
        } else {
            CPed_SetPedState_004F84F0(self, PED_STATE_CROUCH);
        }
    }
    if (IsPlayer(self)) {
        CPlayer* player = AsPlayer(self);
        AT(float, player, 0x1228) = 0.5f;
        CPlayer_SetTargetPitch_0059D690(player, kNoPitch);
        player->playerFlags = (player->playerFlags & ~0x4000u) | 0x8000000u;
        CPlayer_ClearLockTarget_005A7150(player);
    }
    if (CPed_IsHoldingThrowable_004F8A20(self)) {
        void* throwing = AT(void*, CCharacter_GetCurrentInventoryItem_00421A6F(self), 0x278);
        int32_t throwState = AT(int32_t, throwing, 0x60);
        if (throwState != 2 && throwState != 3) {
            CallThis<void>(VFUNC(throwing, 0x5C), throwing);
        }
    }
}

// The aim button is down: enters the aiming stance and aims throwables.
static void UpdateAiming(CPed* self)
{
    if (!CPed_HasFirearm_004F89A0(self) && !CPed_IsHoldingThrowable_004F8A20(self)) {
        return;
    }

    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState >= 0x32 && bodyState <= 0x37 && !(self->pedFlags & 0x40000000)) {
        CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
        if (CPedTorsoAnim_t_IsHolding_004F78C0(torsoAnim) || torsoAnim->m_state == 0) {
            CallThis<void>(VFUNC(self, 0x1BC), self);  // fire from the wall
            return;
        }
    }

    bool diving = self->pedState == PED_STATE_DIVE;
    if (self->pedState < PED_STATE_WALL_A && !diving) {
        if (IsPlayer(self)) {
            AsPlayer(self)->playerFlags &= ~0x40u;
            // Stands up to aim; +1014 remembers to crouch again afterwards.
            if (IsCrouching(self) && AT(uint8_t, self, 0x1014) == 0 &&
                !CPed_IsTransitionShapeBlocked_004F91C0(self, 6)) {
                AT(uint8_t, self, 0x1014) = 1;
                TryStartCrouch_00516960(self);
                self->inputs[0] = 0;
            }
            if (CCharacter_GetCurrentInventoryItem_00421A6F(self) &&
                CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self))) {
                CPlayer_StartScope_005980C0(AsPlayer(self), 0);
            }
        }
        CPed_SetPedState_004F84F0(self, PED_STATE_AIM);
        CPed_SetCombatStanceTimer_00503280(self, 1);
        CPed_SetPedFlag_004F95C0(self, PEDFLAG_AIMING, 1);
        CPed_SetPedFlag_004F95C0(self, PEDFLAG_AIM_STANCE, 1);
        if (CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim)) {
            CPedBodyAnim_t_SetStateMove1_0048CA20(self->m_pBodyAnim, 0x4D);
            self->prevMoveMode = self->moveMode;
            self->moveMode = MOVE_RUN;
        }
    }

    if (CPed_IsHoldingThrowable_004F8A20(self) && !diving) {
        void* throwing = AT(void*, CCharacter_GetCurrentInventoryItem_00421A6F(self), 0x278);
        CallThis<void>(VFUNC(throwing, 0x58), throwing);
        LureTrajectory_t_SetPlayer_005FC600(&g_LureTrajectory_007970A8, self);
        LureTrajectory_t_Update_005FCBE0(&g_LureTrajectory_007970A8);
    }
}

// The use button: leaves the wall, uses the near object (AI peds) or looks for a wall to hug.
static void UpdateUseInput(CPed* self)
{
    if (self->inputs[0] == 0) {
        return;
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState >= 0x31 && bodyState <= 0x37) {
        if (bodyState != 0x36) {
            CPed_LeaveWallCover_00505360(self, 0, 0);
        }
    } else if (!self->useable) {
        CPed_FindWallToHug_00506470(self, 1);
    } else if (!IsPlayer(self)) {
        CallThis<void>(VFUNC(self->useable, 0x78), self->useable, self);
    }
}

static void PeekFromWall(CPed* self, int32_t input)
{
    int32_t side = CPed_GetWallSide_004F8640(self);
    if (side == 1) {
        CPed_UpdateWallPeek_00504160(self, input);
    } else if (side == 2) {
        CPed_StartWallPeekOrMove_0042E0C6(self, input);
    }
}

// The two peek buttons; ends a peek when neither is down.
static void UpdatePeekInput(CPed* self)
{
    if (self->pedFlags & (PEDFLAG_AIMING | PEDFLAG_BUSY)) {
        return;
    }
    // The original tests the player's body here, whichever ped this is.
    CPedBodyAnim_t* playerBody = g_PlayerEntity_0075752C->m_pBodyAnim;
    if (CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(playerBody) ||
        CPedBodyAnim_t_IsInState22To26_00402680(playerBody)) {
        return;
    }
    if (self->inputs[22] != 0) {
        PeekFromWall(self, 22);
    } else if (self->inputs[21] != 0) {
        PeekFromWall(self, 21);
    } else if (self->m_pBodyAnim->currentState == 0xF) {
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);
        if (IsPlayer(self)) {
            CPlayer_StopFreeLook_00598EB0(AsPlayer(self));
        }
    }
}

// Chooses the body state for this frame from the move mode, ped state and inputs, and starts the
// actions asked for by the inputs: turning round, crouching, climbing, attacking, blocking,
// reloading, aiming, hugging walls and peeking.
// @fn 0x00507200 void(ecx)
extern "C" void CPed_UpdateBodyState_00507200(CPed* self)
{
    if (g_GameState_006D3834 != 1 || (self->pedFlags & PEDFLAG_GRAPPLED)) {
        return;
    }

    if (!(self->pedFlags & PEDFLAG_BUSY)) {
        if (IsPlayer(self) && self->moveMode == MOVE_WALK && self->pedState == 0) {
            self->prevMoveMode = MOVE_WALK;
            self->moveMode = MOVE_RUN;
        }
        UpdateMoveMode(self);
        UpdateStandStateAnim(self);
    }

    if (self->inputs[37] != 0 &&
        (!IsPlayer(self) || (!AsPlayer(self)->startExecution &&
                             CPlayer_GetExecutionHoldTime_00599F90(AsPlayer(self)) == 0.0f))) {
        bool playerTurn = IsPlayer(self) &&
                          (self->m_pBodyAnim->currentState == 8 || self->m_pBodyAnim->requestedState == 8);
        CPed_StartTurnAnim_00507080(self, 180.0f, 1, playerTurn);
    }

    if (IsPlayer(self)) {
        UpdateCrouchInput(self);
    }
    UpdateClimbInput(self);

    if (!Sub_004F6300(self) && CCharacter_GetCurrentInventoryItem_00421A6F(self)) {
        if ((!IsPlayer(self) || CPlayer_IsWeaponSlotEnabled_00599EA0(1)) &&
            (self->inputs[7] != 0 || self->inputs[8] != 0)) {
            UpdateAttackInput(self);
        }
        CPed_SetPedFlag_004F95C0(self, PEDFLAG_BLOCKING, UpdateBlockInput(self));
        UpdateReloadInput(self);
    }

    if (self->inputs[31] == 0 && IsPlayer(self) && self->pedState != PED_STATE_CLIMBING && AT(uint8_t, self, 0x1014) == 1) {
        AT(uint8_t, self, 0x1014) = 0;
        TryStartCrouch_00516960(self);  // back to the crouch it was in before aiming
        self->inputs[0] = 0;
    }
    if (self->inputs[31] == 0 && g_PlayerCamera_0076F240[0] == 0) {
        StopAiming(self);
    } else {
        UpdateAiming(self);
    }

    if (!IsPlayer(self)) {
        if (self->inputs[28] == 0) {
            if (self->pedState == PED_STATE_SNEAK) {
                CPed_ResetPedState_004F8500(self);
            }
        } else if (self->pedState != PED_STATE_SNEAK) {
            CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
            if (CPedBodyAnim_t_IsState9To12_0043E1F0(bodyAnim)) {
                CPedBodyAnim_t_SetStateStand1_0048DC10(bodyAnim, 0);
            }
            CPed_SetPedState_004F84F0(self, PED_STATE_SNEAK);
        }
    }

    UpdateUseInput(self);
    UpdatePeekInput(self);

    if (IsPlayer(self) && self->inputs[51] != 0 && IsActionActive_004040A2(0x33, 0)) {
        CPlayer_CountGetupPress_00599110(AsPlayer(self));
    }
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

static inline double AngleDegrees(float cosine)
{
    return (double)ACos_004226E0(cosine) * 180.0 / 3.1415927410125732;
}

// Whether the ped may be grappled at all; ends the free look of a player who is busy with it.
static bool CanBeGrappled(CPed* self, CPed* other)
{
    if (IsPlayer(self) &&
        ((other->classFlags & 0x1F) != 0x1F || (other->pedFlags & 0x10) || (other->flags308 & 1))) {
        return false;
    }
    float height = (float)fabs((float)((double)Position(other)->y - Position(self)->y));
    if (g_GrappleMaxHeight_006991D8 < height) {
        return false;
    }
    if (other->pedFlags & 0x80) {
        if (!IsPlayer(other) || !(AsPlayer(other)->playerFlags & 0x40000)) {
            return false;
        }
        CPlayer_StopFreeLook_00598EB0(AsPlayer(other));
    }
    if (other->flags308 & 0x100) {
        return false;
    }
    if (IsPlayer(other) && CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(other->m_pBodyAnim)) {
        return false;
    }
    int32_t bodyState = other->m_pBodyAnim->currentState;
    if (!CallThis<int32_t>(VFUNC(other, 0x1D8), other, (int32_t)1, (int32_t)0) && bodyState != 0xD &&
        bodyState != 0x1F && bodyState != 0x22 && !CPedBodyAnim_t_IsFiring_00402900(other->m_pBodyAnim)) {
        return false;
    }
    return other->m_pTorsoAnim->m_state != 0x10 && other->m_pTorsoAnim->m_state != 0x11;
}

// The nearest ped in reach, in front of this one and not behind a wall.
static CPed* FindGrappleTarget(CPed* self)
{
    CPed* closest = nullptr;
    float closestDistanceSq = 0.0f;
    Vec4 forward = *Forward(self);
    float maxFacingAngle = g_GrappleMaxFacingAngle_006991E0;

    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        ColResult_t* result = g_QueryResults_00705268[i];
        CPed* other = result->hitKind == 8 ? (CPed*)result->entity : nullptr;
        if (!CanBeGrappled(self, other)) {
            continue;
        }

        Vec4 toOther;
        Vec3Sub_00415CA0(&toOther, Position(other), Position(self));
        toOther.y = 0.0f;
        Vec3Normalise_0041A840(&toOther);
        float cosine = Vec3_Dot_0060D8E0(&forward, &toOther);
        ClampFloat_004202B0(&cosine, -1.0f, 1.0f);
        if (!(g_GrappleMaxAimAngle_006991DC > AngleDegrees(cosine))) {
            continue;
        }

        Vec4 otherForward = *Forward(other);
        cosine = Vec3_Dot_0060D8E0(&otherForward, &forward);
        ClampFloat_004202B0(&cosine, -1.0f, 1.0f);
        if (IsPlayer(other)) {
            maxFacingAngle = 90.0f;  // stays for the peds after this one too
        }
        if (!(maxFacingAngle > AngleDegrees(-cosine))) {
            continue;
        }

        Vec4 difference;
        Vec4 offset = *Vec3Sub_00415CA0(&difference, Position(other), Position(self));
        float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
        if (closest && !(closestDistanceSq > distanceSq)) {
            continue;
        }

        Vec4 end;
        Vec4 endOffset = {0.0f, 1.5f, 0.0f, 0.0f};
        VectorAdd_004308D0(&end, Position(other), &endOffset);
        Vec4 start;
        Vec4 startOffset = {0.0f, 1.5f, 0.0f, 0.0f};
        VectorAdd_004308D0(&start, Position(self), &startOffset);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
        MarkIgnoreEntity_004D1040(self);
        MarkIgnoreEntity_004D1040(other);
        if (!ColLine_t_TestAnything_004D6660(&line)) {
            closest = other;
            closestDistanceSq = distanceSq;
        }
        PopIgnoreEntity_004D1030();
    }
    return closest;
}

// Stops a ped's own movement and collision for the grapple.
static void FreezePed(CPed* ped)
{
    AT(int32_t, ped->collisionObject, 0x2C) = 1;
    CallThis<void>(VFUNC(ped->physics, 0x44), ped->physics);
    CallThis<void>(VFUNC(ped->physics, 0x38), ped->physics);
}

// Moves both peds so that they stand face to face at the grapple distance.
static void AlignGrapple(CPed* self, CPed* target)
{
    Vec4 direction;
    Vec3Sub_00415CA0(&direction, Position(target), Position(self));
    float targetY = Position(target)->y;
    float selfY = Position(self)->y;
    float y = selfY > targetY ? targetY : selfY;
    direction.y = 0.0f;
    Vec3Normalise_0041A840(&direction);

    Matrix place;
    Sub_00476DE0(&place);
    *Row(&place, 2) = direction;
    *Row(&place, 0) = {direction.z, 0.0f, -direction.x, 0.0f};
    *Row(&place, 1) = g_AxisY_006B3228;
    *Row(&place, 3) = *Position(self);
    place.m[3][1] = y;
    CPed_BlendToMatrix_00506F50(self, &place, g_MatrixBlendTime_00699180, 0, 0, 1);

    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&back, &direction);
    *Row(&place, 2) = back;
    *Row(&place, 0) = {-direction.z, 0.0f, direction.x, 0.0f};
    *Row(&place, 1) = g_AxisY_006B3228;
    const Vec4* selfPosition = Position(self);
    Vec4 scaled;
    Vec4 position;
    *Row(&place, 3) = *VectorAdd_004308D0(
        &position, selfPosition, VectorScale_00430900(&scaled, &direction, g_GrappleDistance_006991E4));
    place.m[3][1] = y;
    CPed_BlendToMatrix_00506F50(target, &place, g_MatrixBlendTime_00699180, 0, 0, 1);
}

// Looks for a ped in reach and grapples it. A ped whose torso is in state 0x18 fends the grab off:
// it plays a damage animation and this ped a failed grab.
// @fn 0x00508680 void(ecx)
extern "C" void CPed_MeleeAttackHitTest_00508680(CPed* self)
{
    if ((self->pedFlags & PEDFLAG_GRAPPLED) || g_CutsceneRunning_0078D584 != 0) {
        return;
    }

    float reach = g_GrappleReach_006991D4;
    if (self->flags308 & 0x20) {
        reach = (float)((double)reach + 0.2f);
    }
    Vec4 offset = {0.0f, 1.5f, 0.0f, 0.0f};
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&centre, Position(self), &offset);
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &centre, reach);
    if (IsPlayer(self)) {
        ColSphere_t_FindEntityHits_004DE2E0(&sphere, 0xFFFFFFEF, 1);
    } else if (self->flags308 & 0x20) {
        MarkIgnoreEntity_004D1040(self);
        ColSphere_t_FindEntityHits_004DE2E0(&sphere, 0xFFFFFDEF, 1);
        PopIgnoreEntity_004D1030();
    } else {
        ColSphere_t_FindEntityHits_004DE2E0(&sphere, 0xFFFFFDFF, 1);
    }

    CPed* target = FindGrappleTarget(self);
    if (!target) {
        return;
    }

    if (target->m_pTorsoAnim->m_state == 0x18) {
        if (CPedBodyAnim_t_IsMoving_00420320(target->m_pBodyAnim)) {
            CPedTorsoAnim_t_StartDamage_00493500(target->m_pTorsoAnim, 0x184);
            CPedTorsoAnim_t_AdvanceState_004930C0(target->m_pTorsoAnim, 0);
        } else {
            CPedBodyAnim_t_SetDamage_0048F290(target->m_pBodyAnim, 0x26A, 0.0f);
            CPedBodyAnim_t_ChangeState_0048E970(target->m_pBodyAnim, 0);
        }
        CPedTorsoAnim_t_SetStateAnim_00491820(self->m_pTorsoAnim, 0xA, 0xA9);
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim, 0.0f);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x22, 0x4F7);
        CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim), 0.0f);
        return;
    }

    CWeapon* weapon = (CWeapon*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->primaryShot;
    CWeaponTypeData* weaponType = weapon->typeData;
    CPed_EndMatrixBlend_004FF260(target, 1);
    if (!CPedBodyAnim_t_StartGrappleAttackIndex_007CE3E0(target->m_pBodyAnim, AT(int32_t, weaponType, 0x28)) ||
        !CPedBodyAnim_t_StartGrappleAttack_007CE300(self->m_pBodyAnim)) {
        return;
    }

    if (IsPlayer(self)) {
        CPlayer_ClearLockTarget_005A7150(AsPlayer(self));
    } else if (IsPlayer(target)) {
        CPlayer_ClearLockTarget_005A7150(AsPlayer(target));
    }
    self->grapplePartner = target;
    CPed_SetPedFlag_004F95C0(self, PEDFLAG_GRAPPLING, 1);
    CPed_SetPedFlag_004F95C0(target, PEDFLAG_GRAPPLED, 1);
    target->grapplePartner = self;

    CPed* partner = self->grapplePartner;
    if (IsPlayer(partner)) {
        // The player has as long as the grapple animation lasts to break free.
        CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim);
        AT(float, partner, 0x122C) = AT(float, anim->hierarchy, 0x10);
    }

    FreezePed(self);
    FreezePed(target);
    CAutoPed_ClearMoveRequest_0051D500((CAutoPed*)target);
    cAI_Manager_t_StopEntityPerforming_0048D3C0(self);
    CPed_SetPedFlag_004F95C0(self, 0x400, 1);
    CPed_SetPedFlag_004F95C0(self, 0x800, 1);
    CPed_SetPedFlag_004F95C0(target, 0x400, 1);
    CPed_SetPedFlag_004F95C0(target, 0x800, 1);
    if (!IsPlayer(target)) {
        CPed_ClearTranqEffect_004F8F50(target);
    }

    AlignGrapple(self, target);
    TriggerEntityEvent_005DFCC0(self, 0x3E);
    TriggerEntityEvent_005DFCC0(target, 0x3F);
}
