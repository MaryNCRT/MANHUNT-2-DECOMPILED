// CPed: grapple ends, tranquiliser hits, blood pool and footprints, exploding heads, wall cover
// (enter, leave, move, peek), weapon switching, and blending the ped to a target matrix.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxPrtMult_t.h"

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;
extern float g_MatrixBlendTime_00699180;                    // blend time back from the separate collision matrix
extern float g_CombatStanceTimeStill_00699198;
extern float g_CombatStanceTimeMoving_0069919C;
extern int32_t g_NextHeadExplosion_006992CC;  // 1 to 3, which Explode_Head type comes next
extern const Vec4 g_AxisY_006B3228;
extern int32_t g_GameState_006D3834;
extern uint8_t g_AiManager_006E5F78[];
extern FxManager_t g_FxManager_0076BF38;
extern Vec4 g_ZeroVector_0076CAC0;
extern uint8_t g_SnapCameraParams_0076F222;    // set when wall cover ends with input 38 held last frame (?)
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_NextDecal_00790104;  // the entry CDecals_t_Add fills

// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x0041F061 eax(ecx,s0)
int32_t CPed_TestMatrixFits_0041F061(CPed* self, const Matrix* matrix);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);  // Matrix constructor
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
// @abi 0x0057FC50 void(s0,s1,s2)
void QuatSlerpSetup_0057FC50(Quat* from, Quat* to, void* setup);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t a1);
// @abi 0x004FEEF0 void(ecx)
void CPed_UpdateMatrixBlend_004FEEF0(CPed* self);
// @abi 0x0041F091 void(ecx,s0)
void CPlayer_UpdateLockTarget_0041F091(CPed* self, int32_t a1);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x0053E4C0 void(s0)
void SetDrugFilter_0053E4C0(int32_t enable);
// @abi 0x005AF060 eax(s0)
word_t SetAllFlags_005AF060(word_t a1);
// @abi 0x007B3CF0 void(s0)
void cAI_Manager_t_OnEntityTranquilised_007B3CF0(CEntity* entity);
// @abi 0x00414DA0 st0()
float GetGameTimeSeconds_00414DA0();
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);

// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CEA0 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDamage_0048CEA0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048D100 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallTransition_0048D100(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048D120 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallMove1_0048D120(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x007CDDF0 void(ecx)
void CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(CPedBodyAnim_t* self);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x0042CFC3 eax(ecx,s0,s1,s2)
int32_t CPedBodyAnim_t_PlayIdleAnim_0042CFC3(CPedBodyAnim_t* self, word_t a1, word_t a2, int32_t force);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x004F7580 eax(ecx)
int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004F75C0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireInProgress_004F75C0(CPedBodyAnim_t* self);
// @abi 0x004034F6 eax(ecx)
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);

// @abi 0x0042A6D0 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(CPedTorsoAnim_t* self);
// @abi 0x00491B70 void(ecx)
void CPedTorsoAnim_t_StartAimAlternate_00491B70(CPedTorsoAnim_t* self);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t a1);
// @abi 0x00492930 void(ecx)
void CPedTorsoAnim_t_StartHolster_00492930(CPedTorsoAnim_t* self);
// @abi 0x00492A20 void(ecx,s0)
void CPedTorsoAnim_t_StartSelect_00492A20(CPedTorsoAnim_t* self, CCollectable* item);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t animId, int32_t a3);

// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t a1);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004F66A0 eax(ecx,s0,s1)
const Vec4* CCharacter_GetHeadPosition_004F66A0(CCharacter* self, bool* found, int32_t a2);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F8020 void(ecx,s0)
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
// @abi 0x004FAD30 void(ecx)
void CPed_UpdateCombatStanceTimer_004FAD30(CPed* self);
// @abi 0x004FB120 void(ecx)
void CPed_UpdateWallStandAnim_004FB120(CPed* self);
// @abi 0x0042E0C6 void(ecx,s0)
void CPed_StartWallPeekOrMove_0042E0C6(CPed* self, int32_t input);
// @abi 0x00506400 void(ecx)
void CPed_FinishWallFire_00506400(CPed* self);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526970 eax(ecx)
word_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00527200 void(ecx)
void CCollectable_DisableLightCone_00527200(CCollectable* self);

// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green,
                               int32_t blue, int32_t alpha, float depth, int32_t type, bool a13, float a14,
                               float a15);
// @abi 0x0057D780 eax(ecx)
word_t FxSystem_t_Kill_0057D780(FxSystem_t* self);
// @abi 0x0057B360 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemAtPos_0057B360(FxManager_t* self, const char* name, const Vec4* position,
                                                     const Matrix* matrix, word_t a4);
// @abi 0x0057DAB0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
void* FxPrtMult_t_SetUp_0057DAB0(FxPrtMult_t* self, float red, float green, float blue, float alpha, float size,
                                 float a6, float life);
// @abi 0x0057C920 void(ecx,s0,s1,s2,s3,s4)
void FxSystem_t_AddParticle_0057C920(FxSystem_t* self, const Vec4* position, const Vec4* velocity, float timeStep,
                                     const FxPrtMult_t* multipliers, int32_t isLocalSpace);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);

// @abi 0x004E7940 eax(ecx,s0)
StreamedLevelSector* CEntity_LeaveSector_004E7940(CEntity* self, int32_t removeFromGrid);
// @abi 0x004E2260 void(ecx,s0)
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
// @abi 0x004E4D70 void(ecx)
void CEntity_AddToCollectableList_004E4D70(CEntity* self);
// @abi 0x004E80A0 void(s0)
void Grid_Add_004E80A0(CEntity* entity);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x00522E00 void(ecx,s0)
void CPedHead_SetOwnerPed_00522E00(CPedHead* self, CPed* owner);
// @abi 0x00522CA0 void(ecx,s0)
void CPedHead_SyncToBody_00522CA0(CPedHead* self, const Matrix* matrix);
// @abi 0x00523100 void(s0,s1:4,s5,s6)
void ExplodeHeadFx_00523100(CPedHead* head, Vec4 direction, word_t a2, void* clump);
// @abi 0x007CD9C0 eax()
BloodSplatConfig_t* BloodSplatConfig_t_GetSingleton_007CD9C0();
// @abi 0x00595C30 void(ecx,s0)
void BloodSplatConfig_t_ApplyExecutionBlood_00595C30(BloodSplatConfig_t* self, CPed* ped);
// @abi 0x005B3890 void(s0)
void AddViolence_005B3890(uint32_t kind);

void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
void CPed_EndGrapple_00500BD0(CPed* self, int32_t returnToStand, int32_t changeStateArg);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
}

enum {
    kClassPlayer = 0x20F,
    kNoAnim = 0x820,

    // CPedBodyAnim_t states
    kBodyFallLaunch = 0x27,
    kBodyFallLast = 0x2F,
    kBodyWallTransition = 0x31,
    kBodyWallStand = 0x32,
    kBodyWallMove1 = 0x34,
    kBodyWallMove2 = 0x35,
    kBodyWallPeek = 0x36,
    kBodyWallFire = 0x37,

    // CPedTorsoAnim_t states
    kTorsoHolster = 0x10,
    kTorsoSelect = 0x11,

    // CPed::pedState
    kPedWallStand = 0xA,
    kPedWallMove = 0xD,
    kPedWallCrouch = 0xE,
    kPedWallCrouchMove = 0x11,

    // indexes of CPed::inputs, also passed to the wall functions
    kInputWallLeft = 0x15,   // (?) which side is which is not proven
    kInputWallRight = 0x16,

    // CPed::pedFlags
    kPedSeparateCollision = 0x80,
    kPedWallEndLeft = 0x10000,    // tested together with input 15
    kPedWallEndRight = 0x20000,   // tested together with input 16
    kPedGrappling = 0x40000,
    kPedGrappled = 0x80000,
    kPedWallFacingLeft = 0x10000000,
    kPedWallFacingRight = 0x20000000,

    // bones
    kBoneHead = 1000,
    kBoneHeadFrame = 1001,
    kBoneHeadAlternative = 0x415,
};

static inline Matrix* LocalMatrix(CEntity* entity) { return &((Clump_t*)entity->clump)->rootFrame->local; }
static inline Vec4* Row(Matrix* matrix, int32_t row) { return (Vec4*)matrix->m[row]; }
static inline CColData* Collision(CEntity* entity) { return (CColData*)entity->collisionObject; }

// Goes back from the separate collision matrix to the ped's own one. When the ped does not fit
// where it is drawn, it is blended to its own orientation at the position the collision had.
// @fn 0x004FF6D0 void(ecx)
extern "C" void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self)
{
    if (self->pedFlags & kPedSeparateCollision) {
        CPed_SetPedFlag_004F95C0(self, kPedSeparateCollision, 0);
        CColData_SetMatrix_004D0DF0(Collision(self), LocalMatrix(self));
        ((CCharacterPhysics*)self->physics)->entityMatrix = LocalMatrix(self);

        if (!Collision(self)->disabled && !CPed_TestMatrixFits_0041F061(self, LocalMatrix(self))) {
            Matrix target;
            Sub_00476DE0(&target);
            Matrix_t_operatorAssign_004ADEE0(&target, LocalMatrix(self));
            *Row(&target, 3) = *Row(self->collisionMatrix, 3);
            CPed_BlendToMatrix_00506F50(self, &target, g_MatrixBlendTime_00699180, 0, 1, 1);
            Collision(self)->useBoxTest = 0;
            CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
        }
    }
    CPed_SetPedFlag_004F95C0(self, 0x100, 0);
}

// Parts the two peds of a grapple: both get their collision and physics back and, when asked,
// return to a standing animation. A partner without health left dies instead.
// Called on the grappling ped; the partner is always followed without a null check.
// @fn 0x00500BD0 void(ecx,s0,s1)
extern "C" void CPed_EndGrapple_00500BD0(CPed* self, int32_t returnToStand, int32_t changeStateArg)
{
    CPed* partner = self->grapplePartner;

    CPed_EndMatrixBlend_004FF260(partner, 0);
    CPed_SetPedFlag_004F95C0(partner, kPedGrappled, 0);
    CPed_SetPedFlag_004F95C0(partner, 0x400, 0);
    CPed_SetPedFlag_004F95C0(partner, 0x800, 0);
    partner->grapplePartner = nullptr;
    Collision(partner)->useBoxTest = 0;
    CallThis<void>(VFUNC(partner->physics, 0x44), partner->physics);
    if (partner->health > 0.0f) {
        CallThis<void>(VFUNC(partner, 0x1C4), partner);  // FinishWeaponSwitch
        CallThis<void>(VFUNC(partner->physics, 0x3C), partner->physics);
    }

    CPed_EndMatrixBlend_004FF260(self, 0);
    CPed_SetPedFlag_004F95C0(self, kPedGrappling, 0);
    self->grapplePartner = nullptr;
    CPed_SetPedFlag_004F95C0(self, 0x400, 0);
    CPed_SetPedFlag_004F95C0(self, 0x800, 0);
    Collision(self)->useBoxTest = 0;
    CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
    CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch

    if (returnToStand) {
        const CPedBodyAnim_t* anim = self->m_pBodyAnim;
        // a grapple animation of 543 or later has already killed an AI partner (?)
        if (!(partner->health <= 0.0f) &&
            (partner->classFlags == kClassPlayer || anim->requestedState != 0x26 || anim->animIds[0x26] < 0x543)) {
            CPedBodyAnim_t_SetStateStand1_0048DC10(partner->m_pBodyAnim, kNoAnim);
            CPedBodyAnim_t_TryChangeState_0048F5D0(partner->m_pBodyAnim, changeStateArg);
        } else {
            CallThis<void>(VFUNC(partner, 0x58), partner, (int32_t)0);  // Die
        }
        CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, kNoAnim);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, changeStateArg);
        if (partner->classFlags != kClassPlayer) {
            AT(uint32_t, partner, 0xF7C) |= 2;  // CAutoPed::autoPedFlags
        }
    }
    if (self->classFlags == kClassPlayer) {
        CPlayer_UpdateLockTarget_0041F091(self, 1);
    }
}

// A tranquiliser hit. The player only gets the drugged screen; another ped falls down once it has
// taken enough hits. Returns 1 when the ped goes down.
// @fn 0x00500F20 eax(ecx,s0,s1,s2)
extern "C" int32_t CPed_ApplyTranq_00500F20(CPed* self, float duration, int32_t boneId, int32_t weaponType)
{
    self->tranqHits += 1;
    self->tranqEndTime = (float)((double)(float)(g_GameTimeMs_006ECE6C / 1000.0) + duration);

    if (self->classFlags == kClassPlayer) {
        SetDrugFilter_0053E4C0(1);
        SetAllFlags_005AF060(0);
        return 0;
    }

    CPed_StopTorsoAction_004FE010(self, 1);
    if ((self->pedFlags & 0x10) || self->tranqHits < AT(uint8_t, self, 0x418)) {
        return 0;
    }

    if (CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
        CPedBodyAnim_t_SetStateFallDamage_0048CEA0(self->m_pBodyAnim, 0x5BD);
    } else {
        if (boneId == kBoneHeadFrame) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLaunch, 0x576);
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2A, 0x5A3);
        } else {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLaunch, 0x575);
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2A, 0x5A2);
        }
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2B, 0x5B5);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLast, 0x696);
        CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kNoAnim);
    }
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);

    // +314 is the time left lying on the ground
    if (weaponType == 0x7F) {
        AT(float, self, 0x314) = 0.1f;
        self->tranqEndTime = (float)((double)GetGameTimeSeconds_00414DA0() + (double)0.1f);
    } else {
        AT(float, self, 0x314) = 30.0f;
        self->tranqEndTime = (float)((double)GetGameTimeSeconds_00414DA0() + 30.0 + 3.0);
    }
    cAI_Manager_t_OnEntityTranquilised_007B3CF0(self);
    return 1;
}

// Lets the blood pool under a dead ped grow a little every frame until it has its full size.
// @fn 0x00501090 void(ecx)
extern "C" void CPed_UpdateBloodPool_00501090(CPed* self)
{
    if (self->classFlags == kClassPlayer || !(self->health <= 0.0f)) {
        return;
    }
    const CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t state = bodyAnim->currentState;
    if (state != 0xE && state != 0x2D && state != 0x2E) {
        return;
    }
    const CAnimBlendAssociation* anim = (const CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    if (anim && (anim->flags & 2)) {
        return;  // still falling
    }
    int32_t poolMode = AT(int32_t, self, 0x240);  // 0 no pool, 1 always at the head
    if ((self->flags308 & 0x800) || poolMode == 0 || !(self->bloodPoolMaxRadius > self->bloodPoolRadius)) {
        return;
    }

    const CPedHead* head = self->head;
    bool atHead = !head || head->hidden || AT(int32_t, head, 0x1C0);
    if (poolMode == 1) {
        atHead = true;
    }

    Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 position = atHead ? *CPed_GetHeadBonePosition_004F9A80(self) : *Row(LocalMatrix(self), 3);

    if (self->bloodPoolId == -1) {
        int32_t type = RandomIntInRange_0057DBB0(0, 1) + 0x13;
        AT(int32_t, self, 0x6AC) = type;
        self->bloodPoolId =
            CDecals_t_Add_005E6190(&position, &up, nullptr, self->bloodPoolRadius, self->bloodPoolRadius, 90.0f,
                                   90.0f, -1, -1, -1, -1, -1.0f, type, true, 1.0f, 90.0f);
    } else {
        // draw into the entry the pool already has
        int32_t savedNext = g_NextDecal_00790104;
        g_NextDecal_00790104 = self->bloodPoolId;
        CDecals_t_Add_005E6190(&position, &up, nullptr, self->bloodPoolRadius, self->bloodPoolRadius, 90.0f, 90.0f,
                               -1, -1, -1, -1, -1.0f, AT(int32_t, self, 0x6AC), true, 1.0f, 90.0f);
        g_NextDecal_00790104 = savedNext;
    }
    self->bloodPoolRadius = (float)((double)self->bloodPoolRadius + (double)0.01f);
}

// Starts the splash effect of a step at one of the feet. The last four effects are kept.
// @fn 0x005012B0 void(ecx,s0:b,s1:b)
extern "C" void CPed_LeaveFootprint_005012B0(CPed* self, bool stepEffect, bool firstFoot)
{
    Frame_t* foot1 = CPed_GetBoneNode_004F7E00(self, 0x400);
    Frame_t* foot2 = CPed_GetBoneNode_004F7E00(self, 0x436);
    Frame_t* foot = firstFoot ? foot1 : foot2;
    if (foot->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(foot);
    }

    FxSystem_t** slot = (FxSystem_t**)&self->footprintFx[self->footprintIndex];
    if (*slot) {
        FxSystem_t_Kill_0057D780(*slot);
        *slot = nullptr;
    }

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&matrix);
    *Row(&matrix, 3) = *Row(&foot->world, 3);
    matrix.m[3][1] = (float)((double)matrix.m[3][1] + (double)0.03f);
    *Row(&matrix, 2) = g_AxisY_006B3228;
    *Row(&matrix, 0) = *Row(LocalMatrix(self), 0);
    *Row(&matrix, 1) = *Row(LocalMatrix(self), 2);

    *slot = FxManager_t_CreateFxSystemAtPos_0057B360(&g_FxManager_0076BF38, stepEffect ? "WATSTEP" : "water",
                                                     &g_ZeroVector_0076CAC0, &matrix, 0);
    if (*slot) {
        FxPrtMult_t multipliers;
        FxPrtMult_t_SetUp_0057DAB0(&multipliers, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f);
        FxSystem_t_AddParticle_0057C920(*slot, &g_ZeroVector_0076CAC0, &g_ZeroVector_0076CAC0, 0.0f, &multipliers,
                                        0);
        self->footprintIndex = (self->footprintIndex + 1) % 4;
    }
}

// Knocks the ped over so that it falls away from a position, unless it is already falling.
// @fn 0x00501970 void(ecx,s0)
extern "C" void CPed_FallAwayFrom_00501970(CPed* self, const Vec4* position)
{
    if (CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
        return;
    }
    int32_t state = self->m_pBodyAnim->currentState;
    if (state >= kBodyFallLaunch && state <= kBodyFallLast) {
        return;
    }

    Matrix* matrix = LocalMatrix(self);
    Vec4 away = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&away, Row(matrix, 3), position);
    away.y = 0.0f;
    if (Vec3_Dot_0060D8E0(&away, Row(LocalMatrix(self), 2)) < 0.0f) {
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLaunch, 0x57A);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2A, 0x5A7);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2B, 0x5B3);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLast, 0x699);
    } else {
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLaunch, 0x57D);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2A, 0x5AA);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2B, 0x5B2);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLast, 0x698);
    }
    CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kNoAnim);
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

// Puts the position of a matrix on the ground: looks from 0.8 above it to 1.5 below, ignoring the
// ped itself. False when there is no ground there.
// @fn 0x00501AA0 al(ecx,s0)
extern "C" bool CPed_DropMatrixToGround_00501AA0(CPed* self, Matrix* matrix)
{
    Vec4* position = Row(matrix, 3);

    Vec4 offset = {0.0f, 0.8f, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, position, &offset);
    offset = {0.0f, -1.5f, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, position, &offset);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = 3.4028234663852886e+38f;
    MarkIgnoreEntity_004D1040(self);
    ColLine_t_FindClosestHitEx_004D6490(&line, 0xFBFFFFFE, 1, 0, &result, &distance, 0, 0);

    bool found = result.hitShape != nullptr;
    if (found) {
        *position = AT(Vec4, &result, 0x0);
    }
    PopIgnoreEntity_004D1030();
    return found;
}

// Position of the head: from the head bone when the skeleton can be trusted, otherwise the
// character's estimate.
// @fn 0x00501BD0 eax(ecx,s0,s1:b)
extern "C" const Vec4* CPed_GetHeadPosition_00501BD0(CPed* self, bool* found, bool forceBone)
{
    if (g_GameState_006D3834 == 1 && g_CutsceneRunning_0078D584 == 0 && AT(uint8_t, self->physics, 0x94) == 0 && !forceBone) {
        if (found) {
            *found = true;
        }
        return CCharacter_GetHeadPosition_004F66A0(self, nullptr, 0);
    }

    Frame_t* bone;
    if (CPed_GetBoneNode_004F7E00(self, kBoneHead)) {
        if (found) {
            *found = true;
        }
        bone = CPed_GetBoneNode_004F7E00(self, kBoneHead);
    } else if (CPed_GetBoneNode_004F7E00(self, kBoneHeadAlternative)) {
        if (found) {
            *found = true;
        }
        bone = CPed_GetBoneNode_004F7E00(self, kBoneHeadAlternative);
    } else {
        CPed_GetBoneNode_004F7E00(self, kBoneHead);  // the results are not used
        CPed_GetBoneNode_004F7E00(self, kBoneHeadAlternative);
        if (found) {
            *found = false;
        }
        return CCharacter_GetHeadPosition_004F66A0(self, nullptr, 0);
    }
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    return Row(&bone->world, 3);
}

// Replaces the head with one of the three exploded ones, with blood, and kills the ped.
// headNumber picks the model (1 or 2, 0 counts as 1); a negative one takes the next in turn.
// @fn 0x00503050 void(ecx,s0,s1,s2)
extern "C" void CPed_ExplodeHead_00503050(CPed* self, const Vec4* direction, int32_t headNumber, word_t fxArg)
{
    if (!AT(uint8_t, self, 0xEFC)) {
        return;
    }

    int32_t wanted = headNumber;
    if (wanted < -1) {
        wanted = -1;
    } else if (wanted > 2) {
        wanted = 2;
    } else if (wanted == 0) {
        wanted = 1;
    }

    if (self->head && AT(int32_t, self->head, 0x1C0) == 0 && self->head->hidden == 0) {
        StreamedLevelSector* sector = CEntity_LeaveSector_004E7940(self->head, 1);
        if (self->head) {
            CallThis<void>(VFUNC(self->head, 0x0), self->head, (int32_t)1);  // delete
        }
        self->head = nullptr;

        if (wanted >= 0) {
            g_NextHeadExplosion_006992CC = wanted;
        }
        CTypeData* typeData;
        switch (g_NextHeadExplosion_006992CC) {
        case 1:
            typeData = FindTypeData_00410435("Explode_Head");
            g_NextHeadExplosion_006992CC = 2;
            break;
        case 2:
            typeData = FindTypeData_00410435("Explode_Head2");
            g_NextHeadExplosion_006992CC = 3;
            break;
        case 3:
            typeData = FindTypeData_00410435("Explode_Head3");
            g_NextHeadExplosion_006992CC = 1;
            break;
        default:
            typeData = (CTypeData*)(word_t)headNumber;  // original bug: the number is used as a pointer
            break;
        }

        CPedHead* newHead = (CPedHead*)CreateEntity_004E12A0(typeData);
        self->head = newHead;
        CPedHead_SetOwnerPed_00522E00(newHead, self);
        CEntity_AddToCollectableList_004E4D70(self->head);
        if (sector) {
            CEntity_SetSector_004E2260(self->head, sector);
        }
        Grid_Add_004E80A0(self->head);

        Frame_t* bone = CPed_GetBoneNode_004F7E00(self, kBoneHeadFrame);
        if (bone->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(bone);
        }
        CPedHead_SyncToBody_00522CA0(self->head, &bone->world);
        AT(int32_t, self->head, 0x1C0) = 1;  // exploded
        ExplodeHeadFx_00523100(self->head, *direction, fxArg, self->clump);
        BloodSplatConfig_t_ApplyExecutionBlood_00595C30(BloodSplatConfig_t_GetSingleton_007CD9C0(), self);

        if (!(self->flags308 & 1) && !(self->pedFlags & 0x10)) {
            uint32_t violence = 4;
            CPlayer* attacker = AT(CPlayer*, self, 0xFB4);  // CAutoPed::lastAttacker
            if (attacker && attacker->classFlags == kClassPlayer && !CPlayer_IsExecuting_005981B0(attacker)) {
                violence = 0;
            }
            AddViolence_005B3890(violence);
        }
    }

    if (!CPedBodyAnim_t_IsExecuteDamage_007CD8D0(self->m_pBodyAnim) && self->health > 0.0f) {
        CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);  // Die
    }
}

// Starts or clears the time the ped stays in its combat stance.
// @fn 0x00503280 void(ecx,s0)
extern "C" void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState >= kBodyWallTransition && bodyAnim->currentState < kBodyWallFire) {
        self->combatStanceTimer = 0.0f;
        return;
    }

    float time = 0.0f;
    if (start) {
        bool playerCrouched = self->classFlags == kClassPlayer &&
                              CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(bodyAnim) && self->inputs[31] == 0;
        bool moving = CPedBodyAnim_t_IsMoving_00420320(bodyAnim) != 0;
        if (!playerCrouched) {
            time = moving ? g_CombatStanceTimeMoving_0069919C : g_CombatStanceTimeStill_00699198;
        }
    }
    self->combatStanceTimer = time;
    CPed_UpdateCombatStanceTimer_004FAD30(self);
}

// At the end of a wall: once the delay is over, holding the stick that way starts a peek.
// @fn 0x00504160 void(ecx,s0)
extern "C" void CPed_UpdateWallPeek_00504160(CPed* self, int32_t input)
{
    int32_t state = self->m_pBodyAnim->currentState;
    bool standing = state == 0 || state == 1 || state == 0x1C || state == 0x1B || state == 0x46 ||
                    state == kBodyWallStand || state == 0x33;
    bool firing = state == kBodyWallFire;
    float& peekDelay = AT(float, self, 0x48C);

    if (input == kInputWallRight) {
        if (!(self->pedFlags & kPedWallEndRight)) {
            return;
        }
        if (peekDelay > 0.0f) {
            CPed_UpdateWallStandAnim_004FB120(self);
            float delta = g_FrameTime_006ECE68;
            if (!(delta > 0.0f)) {
                delta = 0.0001f;
            }
            peekDelay -= delta;
        } else if (standing || firing) {
            CPed_StartWallPeekOrMove_0042E0C6(self, kInputWallRight);
        }
    } else if (input == kInputWallLeft) {
        if (!(self->pedFlags & kPedWallEndLeft)) {
            return;
        }
        if (peekDelay > 0.0f) {
            CPed_UpdateWallStandAnim_004FB120(self);
            double delay = peekDelay;
            peekDelay = (float)(delay - GetFrameDelta_004892F0());
        } else if (standing || firing) {
            CPed_StartWallPeekOrMove_0042E0C6(self, kInputWallLeft);
        }
    }
}

// Presses the ped against a wall, standing or crouched, unless its body or torso is busy.
// @fn 0x00505140 void(ecx,s0,s1)
extern "C" void CPed_EnterWallCover_00505140(CPed* self, int32_t crouched, int32_t otherSide)
{
    int32_t state = self->m_pBodyAnim->currentState;
    if ((state >= kBodyFallLaunch && state <= kBodyFallLast) || (state >= 0x13 && state <= 0x15) ||
        (state >= 0x4C && state <= 0x4E) || (state >= 0x16 && state <= 0x1A)) {
        return;
    }
    if (state != 0x42 && !CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0)) {
        return;
    }
    if (CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(self->m_pTorsoAnim) || self->m_pBodyAnim->currentState == 0x45) {
        return;
    }

    CPed_SetCombatStanceTimer_00503280(self, 0);
    int32_t previousRequest = self->m_pBodyAnim->requestedState;
    int32_t transitionAnim;
    if (crouched) {
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyWallStand, 0x7B3);
        CPed_SetCollisionShape_004F9130(self, 2);
        if ((uint8_t)CPed_IsCrouching_004F8D70(self)) {
            transitionAnim = 0x7AE;
        } else {
            transitionAnim = otherSide ? 0x7AB : 0x7AA;
        }
    } else {
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyWallStand, 0x7B0);
        CPed_SetCollisionShape_004F9130(self, 0);
        transitionAnim = otherSide ? 0x7A8 : 0x7A7;
    }
    CPedBodyAnim_t_SetStateWallTransition_0048D100(self->m_pBodyAnim, transitionAnim);
    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    if (self->m_pBodyAnim->currentState != kBodyWallTransition) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, previousRequest, kNoAnim);  // refused
        return;
    }

    if (crouched) {
        CPed_SetCollisionShape_004F9130(self, 2);
        CPed_SetPedState_004F84F0(self, kPedWallCrouch);
    } else {
        CPed_SetPedState_004F84F0(self, kPedWallStand);
    }
    CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
    CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
    CPed_SetPedFlag_004F95C0(self, 0x800, 1);
    CPed_SetPedFlag_004F95C0(self, 0x4000, 1);

    if (self->classFlags == kClassPlayer) {
        CPlayer* player = (CPlayer*)self;
        CPlayer_ClearLockTarget_005A7150(player);
        player->playerFlags &= ~0x2000u;
        CPlayer_SetTargetPitch_0059D690(player, 3.4028234663852886e+38f);
        player->playerFlags = (player->playerFlags & ~0x4000000u) | 0x8000000u;
    }
    if (CPed_IsHoldingThrowable_004F8A20(self)) {
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        void* throwing = AT(void*, item, 0x278);
        CallThis<void>(VFUNC(throwing, 0x5C), throwing);
    }
    AT(float, self, 0x3A8) = 0.0f;
}

// Takes the ped off the wall and back to a standing state. Without force it does nothing while the
// ped is still on its way to the wall or firing from it.
// @fn 0x00505360 void(ecx,s0,s1)
extern "C" void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState < kBodyWallTransition || bodyAnim->currentState > kBodyWallFire) {
        return;
    }
    if (!force && (bodyAnim->currentState == kBodyWallTransition ||
                   CPedBodyAnim_t_IsWallFireInProgress_004F75C0(bodyAnim))) {
        return;
    }

    CPed_SetPedFlag_004F95C0(self, kPedWallEndLeft, 0);
    CPed_SetPedFlag_004F95C0(self, kPedWallEndRight, 0);
    CPed_SetPedFlag_004F95C0(self, kPedWallFacingRight, 0);
    CPed_SetPedFlag_004F95C0(self, kPedWallFacingLeft, 0);

    bodyAnim = self->m_pBodyAnim;
    if (turnRound) {
        // when firing the ped already faces away from the wall
        bool facesAway =
            bodyAnim->currentState == kBodyWallFire || bodyAnim->animIds[bodyAnim->currentState] == 0x7B4;
        CPedBodyAnim_t_SetStateWallTransition_0048D100(bodyAnim, self->pedState == kPedWallCrouch ? 0x7AC : 0x7A9);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
        CEntityAnim_Update_004033CC(self->entityAnim, self);
        if (!facesAway) {
            CPed_TurnBy180_004F8020(self, 1);
        }
    } else {
        bool fireAnimDone = false;
        if (bodyAnim->currentState == kBodyWallFire) {
            const CAnimBlendAssociation* anim = (const CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
            fireAnimDone = ((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime <= anim->currentTime;
        }
        if (fireAnimDone) {
            CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(bodyAnim);
            CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
            CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
            if (self->m_pTorsoAnim->m_state == 0 && !CPed_IsHoldingMeleeWeapon_004FDFC0(self) &&
                CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) != 0x6E) {
                CPedTorsoAnim_t_StartAimAlternate_00491B70(self->m_pTorsoAnim);
                self->m_pTorsoAnim->skipBlend = 1;
                CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
            }
        } else if (bodyAnim->animIds[bodyAnim->currentState] == 0x7B4 ||
                   (self->pedState == kPedWallCrouch && bodyAnim->currentState == kBodyWallFire)) {
            CPedBodyAnim_t_SetStateWallTransition_0048D100(bodyAnim, 0x7AD);
        }
    }

    CPed_SetPedState_004F84F0(self, self->classFlags == kClassPlayer ? 3 : 8);
    CPed_SetPedFlag_004F95C0(self, 0x4000, 0);
    CPed_SetPedFlag_004F95C0(self, 0x800, 0);
    CPed_SetPedFlag_004F95C0(self, 0x400, 0);
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
    if (self->prevInputs[38]) {
        CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, 0);
        CPed_TurnBy180_004F8020(self, 1);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
        g_SnapCameraParams_0076F222 = 1;
    }
}

// The ped is at an end of the wall and pushes further: waits for the peek delay, then peeks.
// Part of 505590 and 505780, where the compiler repeated it for each side.
static void WaitThenPeek(CPed* self, int32_t input)
{
    float& peekDelay = AT(float, self, 0x48C);
    if (peekDelay > 0.0f) {
        CPed_UpdateWallStandAnim_004FB120(self);
        double delay = peekDelay;
        peekDelay = (float)(delay - GetFrameDelta_004892F0());
        return;
    }
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsStandingState_004034F6(bodyAnim) || bodyAnim->currentState == kBodyWallFire) {
        CPed_StartWallPeekOrMove_0042E0C6(self, input);
    }
}

// Both wall ends reached at once means there is no wall to move along: leave it, unless peeking.
static bool LeaveTooShortWall(CPed* self)
{
    if (!(self->pedFlags & kPedWallEndLeft) || !(self->pedFlags & kPedWallEndRight)) {
        return false;
    }
    if (self->m_pBodyAnim->currentState != kBodyWallPeek) {
        CPed_LeaveWallCover_00505360(self, 0, 0);
    }
    return true;
}

static bool IsWallMoving(const CPed* self)
{
    int32_t state = self->m_pBodyAnim->currentState;
    return state == kBodyWallMove1 || state == kBodyWallMove2;
}

// Moves the ped along the wall in the direction of the stick (moveX), or peeks round the end.
// @fn 0x00505590 void(ecx)
extern "C" void CPed_UpdateWallMoveAlign_00505590(CPed* self)
{
    bool crouched = self->pedState == kPedWallCrouch;
    if (LeaveTooShortWall(self)) {
        return;
    }

    if (self->moveX > 0.0f) {
        if (IsWallMoving(self)) {
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingRight, 1);
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingLeft, 0);
        }
        if (self->pedFlags & kPedWallEndRight) {
            WaitThenPeek(self, kInputWallRight);
        } else {
            AT(float, self, 0x48C) = 0.5f;
            CPedBodyAnim_t_SetStateWallMove1_0048D120(self->m_pBodyAnim, crouched ? 0x7BA : 0x7B8);
        }
    } else {
        if (IsWallMoving(self)) {
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingRight, 0);
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingLeft, 1);
        }
        if (self->pedFlags & kPedWallEndLeft) {
            WaitThenPeek(self, kInputWallLeft);
        } else {
            AT(float, self, 0x48C) = 0.5f;
            CPedBodyAnim_t_SetStateWallMove1_0048D120(self->m_pBodyAnim, crouched ? 0x7B9 : 0x7B7);
        }
    }
}

// The same from the two wall inputs, for a ped that is moving already; without input it stops.
// Unlike 505590 only the left side updates the facing flags.
// @fn 0x00505780 void(ecx)
extern "C" void CPed_UpdateWallMove_00505780(CPed* self)
{
    if (LeaveTooShortWall(self)) {
        return;
    }

    if (self->inputs[kInputWallRight]) {
        if (self->pedFlags & kPedWallEndRight) {
            WaitThenPeek(self, kInputWallRight);
        }
    } else if (self->inputs[kInputWallLeft]) {
        if (IsWallMoving(self)) {
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingRight, 0);
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingLeft, 1);
        }
        if (self->pedFlags & kPedWallEndLeft) {
            WaitThenPeek(self, kInputWallLeft);
        }
    } else {
        if (self->pedState == kPedWallCrouchMove) {
            CPed_SetPedState_004F84F0(self, kPedWallCrouch);
        }
        if (self->pedState == kPedWallMove) {
            CPed_SetPedState_004F84F0(self, kPedWallStand);
        }
    }
}

// Starts switching to another inventory slot, with the holster and select animations or at once.
// Returns 0 when that is not possible now.
// @fn 0x00506BE0 eax(ecx,s0,s1)
extern "C" int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately)
{
    if (self->currentSlot == slot) {
        return 1;
    }
    if (self->classFlags == kClassPlayer && (((CPlayer*)self)->playerFlags & 0x20000000) && g_CutsceneRunning_0078D584 == 0) {
        self->wantedSlot = slot;
        return 1;
    }

    void* slotItem = ((CInventory*)self->inventory)->slots[slot];
    if (self->m_pBodyAnim->currentState == kBodyWallFire) {
        const CAnimBlendAssociation* anim = (const CAnimBlendAssociation*)self->m_pBodyAnim->m_pCurAnim;
        if (((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime > anim->currentTime) {
            return 0;
        }
        CPed_FinishWallFire_00506400(self);
        CPed_SetPedFlag_004F95C0(self, 0x40000000, 1);
    }

    const CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    if (torsoAnim->m_state == kTorsoSelect || torsoAnim->m_requestedState == kTorsoSelect) {
        return 0;
    }
    if (self->classFlags != kClassPlayer && !slotItem) {
        slot = 0;
        if (self->currentSlot == 0) {
            return 1;
        }
    }
    self->wantedSlot = slot;
    if (torsoAnim->m_state == kTorsoHolster || torsoAnim->m_requestedState == kTorsoHolster) {
        return 1;  // the running holster picks the new slot up
    }

    CCollectable* item = (CCollectable*)((CInventory*)self->inventory)->slots[slot];
    if (item) {
        if (CCharacter_GetCurrentInventoryItem_00421A6F(self) &&
            AT(int32_t, CCharacter_GetCurrentInventoryItem_00421A6F(self)->typeData, 0x2B0)) {
            CCollectable_DisableLightCone_00527200(CCharacter_GetCurrentInventoryItem_00421A6F(self));
        }
        if (!immediately &&
            (!CCharacter_GetCurrentInventoryItem_00421A6F(self) ||
             (int32_t)CCollectable_GetSlotClass_00526970(CCharacter_GetCurrentInventoryItem_00421A6F(self)) != 0)) {
            CPedTorsoAnim_t_StartHolster_00492930(self->m_pTorsoAnim);
            CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        } else if (!immediately && (int32_t)CCollectable_GetSlotClass_00526970(item) != 0) {
            CPedTorsoAnim_t_StartSelect_00492A20(self->m_pTorsoAnim, item);
            CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        } else {
            CallThis<void>(VFUNC(self, 0x78), self, self->wantedSlot, (int32_t)1);  // SelectInventorySlot
        }
    } else {
        self->wantedSlot = 0;
    }

    CPed_SetPedFlag_004F95C0(self, 0x100000, 0);
    self->flags308 &= ~2u;
    CPed_SetCombatStanceTimer_00503280(self, 0);
    CPed_UpdateCombatStanceTimer_004FAD30(self);
    self->executionState = 0;
    return 1;
}

// Plays an animation on the whole body. With force the ped first leaves wall cover and grapple.
// The torso is put back to its default state; when it refuses, the old states are asked for again
// and the result is 0.
// @fn 0x00506E40 eax(ecx,s0,s1,s2)
extern "C" int32_t CPed_PlayFullBodyAnim_00506E40(CPed* self, word_t a1, word_t a2, int32_t force)
{
    int32_t oldTorsoRequest = self->m_pTorsoAnim->m_requestedState;
    int32_t oldBodyRequest = self->m_pBodyAnim->requestedState;

    if (force) {
        int32_t state = self->m_pBodyAnim->currentState;
        if (state >= kBodyWallTransition && state <= kBodyWallFire) {
            CPed_LeaveWallCover_00505360(self, 1, 1);
            CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, 0);
            CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
        }
        CPed* partner = self->grapplePartner;
        if (partner) {
            // must run on the ped that holds the other
            CPed_EndGrapple_00500BD0((self->pedFlags & kPedGrappling) ? self : partner, 1, 1);
        }
    }

    if (!CPedBodyAnim_t_PlayIdleAnim_0042CFC3(self->m_pBodyAnim, a1, a2, force)) {
        return 0;
    }
    if (self->m_pBodyAnim->currentState != 0x11) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        if (self->m_pTorsoAnim->m_state != 0) {
            CPedTorsoAnim_t_RequestState_004919C0(self->m_pTorsoAnim, oldTorsoRequest, 0x1C0, 0);
            CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, oldBodyRequest, kNoAnim);
            return 0;
        }
    }
    return 1;
}

// Starts moving the ped smoothly from where it is to a target matrix. The collision goes to the
// target at once if the ped fits there (or skipFitTest is set) and stays at the start otherwise.
// finishNow jumps to the end of the blend; freeze stops physics while it runs.
// @fn 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                            int32_t skipFitTest, int32_t freeze)
{
    if (!skipFitTest) {
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    }
    CPed_EndMatrixBlend_004FF260(self, 1);
    Matrix_t_operatorAssign_004ADEE0(self->blendFromMatrix, LocalMatrix(self));
    Matrix_t_operatorAssign_004ADEE0(self->blendToMatrix, target);

    if (!Collision(self)->disabled) {
        bool fits = skipFitTest || CPed_TestMatrixFits_0041F061(self, target);
        CColData_SetMatrix_004D0DF0(Collision(self), fits ? self->blendToMatrix : self->blendFromMatrix);
        CColData_UpdateFromMatrix_004D1FE0(Collision(self));
        if (freeze) {
            Collision(self)->useBoxTest = 1;
        }
    }

    const Matrix* from = self->blendFromMatrix;
    self->blendTime = duration;
    self->matrixBlendActive = 1;
    const Matrix* to = self->blendToMatrix;
    Quat_SetFromMatrix_0057F770(&self->blendFrom, from);
    Quat_SetFromMatrix_0057F770(&self->blendTo, to);
    QuatSlerpSetup_0057FC50(&self->blendFrom, &self->blendTo, &AT(uint8_t, self, 0x400));

    if (freeze) {
        CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
    }
    if (finishNow) {
        self->matrixBlend = 0.999f;
        CPed_UpdateMatrixBlend_004FEEF0(self);
    } else {
        self->matrixBlend = 0.0f;
    }
}
