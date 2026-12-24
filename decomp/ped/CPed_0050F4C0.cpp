// CPed: the per-frame handlers of the body state "firing from wall cover" and of the torso's melee
// attack states, and the callback that ends an execution's damage animation.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CMeleeWeapon.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PlayerConfig_t.h"

extern "C" {
// Animation finish callbacks
// @abi 0x0050DE70 void(s0,s1)
void OnWallFireEnd_0050DE70(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004F6670 void(ecx,s0)
void CCharacter_SetValue20C_004F6670(CPed* self, int32_t value);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x004FAF20 void(ecx,s0)
void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix);
// @abi 0x0041F061 eax(ecx,s0)
int32_t CPed_TestMatrixFits_0041F061(CPed* self, Matrix* matrix);
// @abi 0x00506AE0 void(ecx,s0,s1)
void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x004F8020 void(ecx,s0)
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8500 void(ecx)
void CPed_ResetPedState_004F8500(CPed* self);
// @abi 0x004F7B20 void(ecx)
void CPed_RestoreOriginalHead_004F7B20(CPed* self);
// @abi 0x00502FE0 void()
void CPed_RestoreAllHeads_00502FE0();
// @abi 0x005152B0 void(s0)
void StandUp_005152B0(CPed* ped);
// @abi 0x00516850 al(s0)
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);
// @abi 0x0051C430 void(ecx)
void CObstacleProbe_t_FinishClimbOver_0051C430(CObstacleProbe_t* self);

// @abi 0x00410BB5 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(CPedBodyAnim_t* self);
// @abi 0x007CD200 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireRightAnim_007CD200(CPedBodyAnim_t* self);
// @abi 0x00475860 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireFinished_00475860(CPedBodyAnim_t* self);
// @abi 0x007CDDF0 void(ecx)
void CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(CPedBodyAnim_t* self);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004034F6 eax(ecx)
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x0048BE20 eax(ecx)
int32_t CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(CPedBodyAnim_t* self);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);

// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x004902F0 eax(ecx)
int32_t CPedTorsoAnim_t_GetMeleeAttackType_004902F0(CPedTorsoAnim_t* self);
// @abi 0x00488B20 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(CPedTorsoAnim_t* self);
// @abi 0x00412250 eax(ecx)
int32_t CPedTorsoAnim_t_IsPlayerComboActive_00412250(CPedTorsoAnim_t* self);
// @abi 0x00491310 st0(ecx)
float CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(CPedTorsoAnim_t* self);
// @abi 0x004849E0 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack1Quick_004849E0(CPedTorsoAnim_t* self);
// @abi 0x00484A00 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(CPedTorsoAnim_t* self);
// @abi 0x00484A20 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack2Quick_00484A20(CPedTorsoAnim_t* self);
// @abi 0x00484A40 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(CPedTorsoAnim_t* self);
// @abi 0x00484A60 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(CPedTorsoAnim_t* self);
// @abi 0x00484A80 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(CPedTorsoAnim_t* self);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// @abi 0x005271F0 void(ecx)
void CCollectable_EnableLightCone_005271F0(CCollectable* self);
// @abi 0x00527200 void(ecx)
void CCollectable_DisableLightCone_00527200(CCollectable* self);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, CAnimBlendHierarchy_t* hierarchy, int32_t play);
// @abi 0x00527B40 void(ecx,s0)
void CWeaponCollectable_StartSecondaryAttack_00527B40(CWeaponCollectable* self, int32_t testOnly);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00570640 st0(ecx,s0,s1)
float PlayerConfig_t_GetCollisionDelay_00570640(PlayerConfig_t* self, int32_t weaponClass, int32_t comboStep);
// An empty function; the calls below once told the pad manager to rumble (?).
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

// @abi 0x00525D60 void(s0,s1)
void Collectable_RecordNameFromType_00525D60(int32_t type, char* name);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x00533720 void(ecx)
void CUseable_ReleaseUser_00533720(CUseable* self);
// @abi 0x00536F40 eax(s0,s1:b,s2)
EnvironmentalExecution* FindInRadius_00536F40(const void* position, bool skipUsed, float radius);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);

// @abi 0x0057B360 eax(ecx,s0,s1,s2,s3)
word_t FxManager_t_CreateFxSystemAtPos_0057B360(FxManager_t* self, const char* name, const Vec4* position, word_t a3, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x004C9DE0 eax(s0)
word_t GetBankName_004C9DE0(word_t bank);
// @abi 0x004C5830 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayAnimSoundAtPosition_004C5830(const float* position, int32_t bank, const char* sample, int32_t volume,
    int32_t radius);
// @abi 0x005CAA40 void(ecx)
void FollowCamera_t_ResetBehindPlayer_005CAA40(Camera_t* camera);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BB8C0 void(ecx,s0,s1,s2)
void Hierarchy_t_GetBoneTransform_005BB8C0(Clump_t* clump, int32_t boneId, Quat* rotation, float* translation);
// @abi 0x005BB930 void(ecx,s0,s1,s2)
void Hierarchy_t_SetBoneTransform_005BB930(Clump_t* clump, int32_t boneId, const Quat* rotation, const float* translation);

// The matrix constructor: all 0 but m[3][3], which is 1.
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* other);
// @abi 0x00414C40 eax(ecx,s0)
void* Vec3AddAssign_00414C40(void* self, const void* other);
// @abi 0x004F73A0 eax(ecx,s0)
void* Vec3Subtract_004F73A0(void* self, const void* other);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x00580050 st0(ecx,s0:4)
float Vec3_HorizontalAngleTo_00580050(const Vec4* self, Vec4 target);

extern PlayerConfig_t g_PlayerConfig_0076E608;
extern FxManager_t g_FxManager_0076BF38;
extern Camera_t* g_Camera_00789488;
extern uint8_t g_SnapCameraParams_0076F222;  // take the camera offset over at once, one time
}

namespace {

enum : uint32_t { CLASS_PLAYER = 0x20F };

enum BodyState {
    BT_DAMAGE = 0x0D,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BT_WALL_FIRE = 0x37,
};

enum TorsoState {
    TT_FIRE = 3,
    TT_MELEE_ATTACK1 = 6,
    TT_SELECT = 0x11,
    TT_RELOAD1 = 0x12,
    TT_RELOAD2 = 0x13,
};

enum : int32_t {
    PED_STATE_CLIMB_OVER = 0x14,
    ITEM_TYPE_10 = 0x10,
    ITEM_TYPE_6E = 0x6E,
    ITEM_TYPE_NONE = 0x8F,          // no broken version
    FIRST_CROUCH_WALL_FIRE = 0x7CF,  // from here on the wall fire animations do not step out (?)
    BONE_ROOT = 1000,
};

// Torso melee animations start here, ten for each weapon class and kind of swing; the body has
// a matching one for each, used when the whole ped swings.
enum : int32_t {
    FIRST_MELEE_ANIM = 0x65,
    FIRST_HARD_ANIM1 = 0x6F,
    LAST_MELEE_ANIM_INDEX = 0x41,
    TORSO_TO_BODY_ANIM = 0x437,
    ANIMS_PER_SWING = 10,
};

enum : uint32_t {
    PED_FLAG_WALL_SHOT_FIRED = 1,
    PED_FLAG_MELEE_HIT_TESTED = 2,
    PED_FLAG_200 = 0x200,
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG308_SWING_LINKED = 0x2000,  // a hard first swing has run past its end time (?)
};

// The current animation, or the first one still blending, or the previous one.
inline CAnimBlendAssociation* GetActiveAnim(CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (bodyAnim->m_pBlendAnims[i] != nullptr) {
            return (CAnimBlendAssociation*)bodyAnim->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

inline float TotalTime(const CAnimBlendAssociation* anim)
{
    return ((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

inline bool IsPlayer(const CEntity* entity) { return entity->classFlags == CLASS_PLAYER; }
inline Frame_t* RootFrame(CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }
inline Vec4* Position(CEntity* entity) { return (Vec4*)RootFrame(entity)->local.m[3]; }
inline CColData* Collision(CPed* ped) { return (CColData*)ped->collisionObject; }

inline void UpdateIfDirty(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

inline void StopTorsoFiring(CPed* ped)
{
    CPedTorsoAnim_t_RequestDefault_0041F300(ped->m_pTorsoAnim, 0);
    CPedTorsoAnim_t_ForceStateChange_00493740(ped->m_pTorsoAnim, 0);
}

inline void Physics_ZeroVelocity(CPed* ped) { CallThis<void>(VFUNC(ped->physics, 0x44), ped->physics); }

}  // namespace

// Fires the item once from the place beside the corner that the ped is stepping out to.
static void FireFromWall(CPed* self, CWeaponCollectable* item)
{
    CWeapon* shot = (CWeapon*)item->secondaryShot;
    Matrix muzzle;
    Sub_00476DE0(&muzzle);
    Vec4 chestHeight = {0.0f, 1.5f, 0.0f, 0.0f};
    Vec4 chest;
    Vec4_t_Set_00414BF0(muzzle.m[3], VectorAdd_004308D0(&chest, &AT(Vec4, self, 0x384), &chestHeight));
    if (CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(self->m_pBodyAnim) != 0) {
        Vec3AddAssign_00414C40(muzzle.m[3], &AT(Vec4, self, 0x394));
    } else {
        Vec3Subtract_004F73A0(muzzle.m[3], &AT(Vec4, self, 0x394));
    }

    Matrix* ownMatrix = shot->matrix;
    shot->matrix = &muzzle;
    CWeaponCollectable_StartSecondaryAttack_00527B40(item, 0);
    if (shot->fired != 0 && IsPlayer(self)) {
        aAI_EntityInterface_NullStub_ret4_004670B0(1);
    }
    shot->matrix = ownMatrix;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_WALL_SHOT_FIRED, 1);
}

// Body state "firing from wall cover". The animation runs forwards to step out and backwards to
// step back in. Items that count as melee here fire once, 0.2 seconds in; with other items the ped
// moves and turns with the animation, between the place at the wall (+384) and one side step (+394)
// away. Letting the state go when the animation has run out leaves the wall altogether.
// @fn 0x0050F4C0 void(ecx)
extern "C" void CPed_UpdateBodyWallFire_0050F4C0(CPed* self)
{
    CAnimBlendAssociation* anim = GetActiveAnim(self->m_pBodyAnim);
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)&OnWallFireEnd_0050DE70, (word_t)self);
    bool steppingOut = anim->speed >= 0.0f;
    float time = GetActiveAnim(self->m_pBodyAnim)->currentTime;
    float totalTime = TotalTime(GetActiveAnim(self->m_pBodyAnim));

    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    bool isSelecting = self->m_pTorsoAnim->m_state == TT_SELECT;
    bool firesOnce = CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0 || CCollectable_GetType_00526960(item) == ITEM_TYPE_6E;

    if (steppingOut) {
        CPed_SetCombatStanceTimer_00503280(self, 1);
        if (!isSelecting && firesOnce) {
            CPed_StopTorsoAction_004FE010(self, 1);
            if (!(anim->currentTime >= 0.2f)) {
                CPed_SetPedFlag_004F95C0(self, PED_FLAG_WALL_SHOT_FIRED, 0);
            } else if ((self->pedFlags & PED_FLAG_WALL_SHOT_FIRED) == 0) {
                FireFromWall(self, item);
            }
        } else if (self->m_pBodyAnim->currentState == BT_WALL_FIRE) {
            CAnimBlendAssociation* current = (CAnimBlendAssociation*)self->m_pBodyAnim->m_pCurAnim;
            if (TotalTime(current) > current->currentTime && self->m_pTorsoAnim->m_state != TT_RELOAD1 &&
                self->m_pTorsoAnim->m_state != TT_RELOAD2) {
                StopTorsoFiring(self);
            }
        }
    } else {
        CPed_SetCombatStanceTimer_00503280(self, 0);
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
        if (self->m_pTorsoAnim->m_state == TT_FIRE && CCollectable_IsShotgun_00526B20(item) == 0) {
            StopTorsoFiring(self);
        }
    }

    int32_t pedState = self->pedState;
    if (pedState == 0xD || pedState == 0x11 || pedState == 0xA || pedState == 0xE) {
        if (self->m_pBodyAnim->requestedState == BT_WALL_FIRE) {
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_200, 1);
            if (CPed_IsHoldingThrowable_004F8A20(self) != 0) {
                void* throwable = AT(void*, item, 0x278);  // CCollectableResponderInterface::responder
                CallThis<void>(VFUNC(throwable, 0x58), throwable);
            }
        } else {
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_200, 0);
            CPed_SetCombatStanceTimer_00503280(self, 0);
            if (CPed_IsHoldingThrowable_004F8A20(self) != 0) {
                void* throwable = AT(void*, item, 0x278);
                CallThis<void>(VFUNC(throwable, 0x5C), throwable);  // cancels the throw
            }
        }
    } else if (totalTime <= time) {
        CPed_LeaveWallCover_00505360(self, 0, 0);
        CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(self->m_pBodyAnim);
        if (self->m_pBodyAnim->animIds[BT_WALL_FIRE] >= FIRST_CROUCH_WALL_FIRE) {
            CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);
        } else if (item == nullptr || CCollectable_GetType_00526960(item) != ITEM_TYPE_6E) {
            CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
        }
        CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
        CPed_SetHeadingFromMatrix_004FAF20(self, nullptr);
        CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
        return;
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    bodyAnim->m_wantedDirX = bodyAnim->requestedState == BT_WALL_FIRE ? 1.0f : 0.0f;
    bodyAnim->m_wantedDirZ = 0.0f;

    if (item != nullptr && ((CCollectableTypeData*)item->typeData)->torchLight != 0 && !IsPlayer(self)) {
        if (CPedBodyAnim_t_IsWallFireFinished_00475860(self->m_pBodyAnim) != 0) {
            CCollectable_EnableLightCone_005271F0(item);
        } else {
            CCollectable_DisableLightCone_00527200(item);
        }
    }

    if (firesOnce && (item == nullptr || CCollectable_GetType_00526960(item) != ITEM_TYPE_10)) {
        return;
    }
    bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState == BT_WALL_FIRE) {
        CAnimBlendAssociation* current = (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
        if (TotalTime(current) <= current->currentTime) {
            return;
        }
    }

    float fraction = (float)((double)time / totalTime);
    int32_t animId = bodyAnim->animIds[bodyAnim->currentState];
    if (animId == 0x7C7 || animId == 0x7C9 || animId == 0x7CB || animId == 0x7D3 || animId == 0x7CD ||
        CPedBodyAnim_t_IsWallFireRightAnim_007CD200(bodyAnim) != 0) {
        Vec4 position = AT(Vec4, self, 0x384);
        Vec4 sideStep = {0.0f, 0.0f, 0.0f, 0.0f};
        if (CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(bodyAnim) != 0) {
            Vec3_Scale_0060D860(&sideStep, &AT(Vec4, self, 0x394), fraction);
            Vec3_Add_0060D800(&position, &position, &sideStep);
        } else {
            Vec3_Scale_0060D860(&sideStep, &AT(Vec4, self, 0x394), fraction);
            Vec3_Sub_0060D830(&position, &position, &sideStep);
        }
        position.y = Position(self)->y;

        Matrix target = {};
        target.m[3][3] = 1.0f;
        Matrix_t_operatorAssign_004ADEE0(&target, &RootFrame(self)->local);
        *(Vec4*)target.m[3] = position;

        Vec4 move = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&move, &position, Position(self));
        if (Vec3_LengthSquared_0060DA30(&move) > 0.001f &&
            (!IsPlayer(self) || CPed_TestMatrixFits_0041F061(self, &target) != 0)) {
            *Position(self) = position;
        }
    }

    if (!steppingOut || AT(int32_t, self, 0x3AC) != 0) {
        float heading = (float)((double)AT(float, self, 0x3A8) * fraction + AT(float, self, 0x3A4));
        CallThis<void>(VFUNC(self, 0x1C0), self, heading, (int32_t)1);  // SetHeading
    }
}

// What happens to a melee weapon after the moment of its blow: one that broke in the blow is
// swapped for its broken version, and one that has no uses left bursts (player only).
static void UpdateWeaponAtBlow(CPed* self, CWeaponCollectable* item, CWeapon* weapon)
{
    if ((self->pedFlags & PED_FLAG_MELEE_HIT_TESTED) == 0) {
        if (CallThis<int32_t>(VFUNC(item, 0x90), item) != 0 && weapon->fired != 0) {
            if (IsPlayer(self)) {
                bool quick = CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(self->m_pTorsoAnim) != 0;
                aAI_EntityInterface_NullStub_ret4_004670B0(quick ? 0 : 1);
            }
            int32_t brokenType = ((CWeaponCollectableTypeData*)item->typeData)->brokenCollectable;
            if ((item->collectableFlags & 8) != 0 && brokenType != ITEM_TYPE_NONE) {
                char recordName[80];
                Collectable_RecordNameFromType_00525D60(brokenType, recordName);
                CCollectable* broken = (CCollectable*)CreateEntity_004E12A0(FindTypeData_00410435(recordName));
                ((CInventory*)self->inventory)->slots[self->currentSlot] = broken;
                CallThis<void>(VFUNC(item, 0), item, (int32_t)1);  // deleting destructor
                broken->owner = self;
                CallThis<void>(VFUNC(broken, 0x94), broken);
                CCharacter_GetCurrentInventoryItem_00421A6F(self);
            }
        }
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_MELEE_HIT_TESTED, 1);
        return;
    }

    if (!IsPlayer(self) || AT(int32_t, weapon, 0x70) != 0) {  // usesLeft
        return;
    }
    CWeaponCollectableTypeData* typeData = (CWeaponCollectableTypeData*)item->typeData;
    Vec4 position = *Position(item);
    if (typeData->destructEffectLen != 0) {
        FxSystem_t* effect = (FxSystem_t*)FxManager_t_CreateFxSystemAtPos_0057B360(
            &g_FxManager_0076BF38, typeData->destructEffect, &position, 0, 0);
        if (effect != nullptr) {
            FxSystem_t_PlayAndKill2_0057C8C0(effect);
        }
    }
    if (CPedTorsoAnim_t_IsPlayerComboActive_00412250(self->m_pTorsoAnim) == 0 && typeData->destructSoundLen != 0) {
        for (int32_t bank = 0; bank < 9; bank++) {
            if (_stricmp((const char*)GetBankName_004C9DE0(bank), "WEAPONS") == 0) {
                cDMAudio_PlayAnimSoundAtPosition_004C5830(&position.x, bank, typeData->destructSound, -1, -1);
            }
        }
    }
    CallThis<void>(VFUNC(self, 0x80), self, item, (int32_t)1);
}

// Whether the body should swing along with the torso.
static bool ShouldBodySwing(CPed* self, bool isMoving, float time, float endTime, float quickDelay)
{
    if (!isMoving) {
        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        return CPedBodyAnim_t_IsStandingState_004034F6(bodyAnim) != 0 || bodyAnim->currentState == BT_COMBAT_STANCE_FIRE1 ||
               bodyAnim->currentState == BT_COMBAT_STANCE_FIRE2 || bodyAnim->currentState == BT_COMBAT_STANCE_FIRE_CHARGE;
    }
    if (endTime < time && CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(self->m_pTorsoAnim) != 0) {
        self->flags308 |= PED_FLAG308_SWING_LINKED;
        return true;
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (CPedTorsoAnim_t_IsMeleeAttack1Quick_004849E0(torso) != 0 &&
        ((self->flags308 & PED_FLAG308_SWING_LINKED) != 0 || (double)quickDelay + (double)0.06666667f < time)) {
        return true;
    }
    return CPedTorsoAnim_t_IsMeleeAttack2Quick_00484A20(torso) != 0 || CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(torso) != 0 ||
           CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(torso) != 0 || CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(torso) != 0;
}

// Puts the body in the swing that belongs to the torso's animation, at the same time in it.
static void SwingBodyWithTorso(CPed* self, int32_t torsoAnimId, float time)
{
    int32_t bodyAnimId = torsoAnimId + TORSO_TO_BODY_ANIM;
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnimId != bodyAnim->animIds[bodyAnim->currentState] &&
        (uint32_t)(bodyAnimId - (FIRST_MELEE_ANIM + TORSO_TO_BODY_ANIM)) <= LAST_MELEE_ANIM_INDEX) {
        CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_COMBAT_STANCE_FIRE1, bodyAnimId);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);

        bodyAnim = self->m_pBodyAnim;
        CAnimBlendAssociation* current = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim);
        CAnimBlendAssociation* previous = (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
        if (previous != nullptr && current != nullptr) {
            // Cross-fade in the time the torso takes.
            float blendTime = self->m_pTorsoAnim->activeBlendTime;
            previous->blendTarget = 0.0f;
            previous->blendDelta = blendTime == 0.0f ? 0.0f : (float)(-1.0 / blendTime);
            current->blendTarget = 1.0f;
            current->blendDelta = blendTime == 0.0f ? 0.0f : (float)(1.0 / blendTime);
        }
    }
    bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState == BT_COMBAT_STANCE_FIRE1 || bodyAnim->currentState == BT_COMBAT_STANCE_FIRE2) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim), time);
    }
}

// Torso states "melee attack": deals with a weapon that breaks when the blow lands, makes the body
// swing along where it may, and keeps the weapon's own animation in step with the swing.
// Original's bug: when the item was swapped for its broken version, the deleted item and its weapon
// are still used for the rest of the function.
// @fn 0x005100F0 void(ecx)
extern "C" void CPed_UpdateTorsoMeleeAttack_005100F0(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (self->pedState == PED_STATE_CLIMB_OVER) {
        CObstacleProbe_t_FinishClimbOver_0051C430(&self->obstacleProbe);
        return;
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim,
                                                     (word_t)&NullStub_004E1150, (word_t)self);
    CWeapon* weapon = (CWeapon*)item->primaryShot;
    if (weapon == nullptr || (CWeapon_GetClass_00603490(weapon) != 0 && CWeapon_GetClass_00603490(weapon) != 1)) {
        return;
    }

    CMeleeWeaponTypeData* weaponType = (CMeleeWeaponTypeData*)weapon->typeData;
    int32_t meleeClass = weaponType->meleeClass;
    float time = ((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim)->currentTime;
    int32_t attackType = CPedTorsoAnim_t_GetMeleeAttackType_004902F0(self->m_pTorsoAnim);
    if (PlayerConfig_t_GetCollisionDelay_00570640(&g_PlayerConfig_0076E608, weaponType->meleeClass, attackType) <= time) {
        UpdateWeaponAtBlow(self, item, weapon);
    } else {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_MELEE_HIT_TESTED, 0);
    }

    bool isMoving = CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) != 0;
    float endTime = CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(self->m_pTorsoAnim);
    // The collision delay of the first quick attack (see PlayerConfig_t_GetCollisionDelay).
    float quickDelay = AT(float, &g_PlayerConfig_0076E608, 0x78 + meleeClass * 0xC0);
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (endTime >= time && torso->m_state == TT_MELEE_ATTACK1 && torso->stateAnim[TT_MELEE_ATTACK1] >= FIRST_HARD_ANIM1) {
        self->flags308 &= ~PED_FLAG308_SWING_LINKED;
    }

    bool bodySwings = ShouldBodySwing(self, isMoving, time, endTime, quickDelay);
    int32_t torsoAnimId = self->m_pTorsoAnim->stateAnim[self->m_pTorsoAnim->m_state];
    if (bodySwings) {
        SwingBodyWithTorso(self, torsoAnimId, time);
    }

    int32_t animIndex = torsoAnimId - FIRST_MELEE_ANIM;
    if ((uint32_t)animIndex <= LAST_MELEE_ANIM_INDEX) {
        // The weapon type's animations: three quick swings, then three hard ones.
        int32_t swing = animIndex / ANIMS_PER_SWING;
        CAnimBlendHierarchy_t* wanted = (&AT(CAnimBlendHierarchy_t*, weapon, 0x58))[swing % 2 * 3 + swing / 2];
        CAnimBlendAssociation* itemAnim = (CAnimBlendAssociation*)item->animAssociation;
        void* playing = itemAnim != nullptr ? itemAnim->hierarchy : nullptr;
        if (wanted != nullptr && wanted != playing) {
            CCollectable_PlayAnim_00528B90(item, wanted, 1);
            itemAnim = (CAnimBlendAssociation*)item->animAssociation;
        }
        if (itemAnim != nullptr) {
            CAnimBlendAssociation_SetCurrentTime_004AAA10(itemAnim, time);
            CAnimBlendAssociation_SetSpeed_004AABA0(itemAnim, 0.0f, 0);
        }
    }
    CPed_SetCombatStanceTimer_00503280(self, 1);
}

// Moves the ped's root to where the animation has carried its root bone, and the bone back onto it.
static void MoveRootToBone(CPed* ped)
{
    Vec4 bonePosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 position = *Position(ped);
    Hierarchy_t_GetBoneTransform_005BB8C0((Clump_t*)ped->clump, BONE_ROOT, nullptr, &bonePosition.x);

    Frame_t* frame = RootFrame(ped);
    Matrix boneLocal = {};
    boneLocal.m[3][3] = 1.0f;
    Matrix boneWorld = {};
    boneWorld.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&boneLocal);
    *(Vec4*)boneLocal.m[3] = bonePosition;
    Matrix_Multiply_00403418(&boneWorld, &boneLocal, &frame->local);

    Vec3 move;
    Vec3_Sub_0060D830(&move, boneWorld.m[3], Position(ped));
    position.x = (float)((double)position.x + move.x);
    position.z = (float)((double)position.z + move.z);
    bonePosition.x = 0.0f;
    bonePosition.z = 0.0f;
    CPed_SetPosition_00506AE0(ped, &position, 1);
    Hierarchy_t_SetBoneTransform_005BB930((Clump_t*)ped->clump, BONE_ROOT, nullptr, &bonePosition.x);
    CallThis<void>(VFUNC(ped, 0x50), ped, (int32_t)1);
}

// Dragged out of the shadows: the player's root takes over the place and heading of the root bone.
static void TakeOverBonePlace(CPed* ped)
{
    Frame_t* bone = (Frame_t*)CPed_GetBoneNode_004F7E00(ped, BONE_ROOT);
    UpdateIfDirty(bone);
    Vec4 position = *(Vec4*)bone->world.m[3];
    position.y = Position(ped)->y;
    UpdateIfDirty(bone);
    Vec4 side = *(Vec4*)bone->world.m[0];
    float heading = Vec3_HorizontalAngleTo_00580050(&side, Vec4{0.0f, 0.0f, 1.0f, 0.0f});
    ped->m_pBodyAnim->m_skipBlend = 1;
    CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // SetHeading
    CallThis<void>(VFUNC(ped, 0x1B8), ped, &position, (int32_t)1);
    Frame_t* frame = RootFrame(ped);
    UpdateIfDirty(frame);
    *(Vec4*)frame->world.m[3] = position;
    CallThis<void>(VFUNC(ped, 0x50), ped, (int32_t)0);
    g_SnapCameraParams_0076F222 = 1;
}

// Finish callback of the damage animations played on the victim of an execution, and on a player
// who is caught or dragged. The victim of an attacker is killed; without one the ped gets up again.
// @fn 0x00511060 void(s0,s1)
extern "C" void OnDamageEnd_00511060(CAnimBlendAssociation* anim, CPed* ped)
{
    (void)anim;
    const CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    bool inDamage = bodyAnim->currentState == BT_DAMAGE;
    int32_t animId = bodyAnim->animIds[BT_DAMAGE];
    bool movesRoot = inDamage && animId >= 0x345 && animId < 0x366;  // the bone has left the root
    bool isAnim344 = inDamage && animId == 0x344;
    bool isPlayerAnim366To369 = IsPlayer(ped) && inDamage && animId >= 0x366 && animId <= 0x369;
    bool isPlayerAnim36ATo36B = IsPlayer(ped) && inDamage && animId >= 0x36A && animId <= 0x36B;
    bool wasDragged = IsPlayer(ped) && CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(ped->m_pBodyAnim) != 0;

    if (CPedBodyAnim_t_IsExecuteDamage_007CD8D0(ped->m_pBodyAnim) != 0) {
        Collision(ped)->useBoxTest = 0;
        Physics_ZeroVelocity(ped);
        ped->flags &= ~0x100u;
    }
    if (movesRoot) {
        MoveRootToBone(ped);
    }

    CEntity* attacker = AT(CEntity*, ped, 0x32C);
    if (attacker != nullptr) {
        AT(int32_t, ped, 0x420) = 1;
        if (IsPlayer(attacker) && AT(uint8_t, attacker, 0x102C) != 0) {  // the player's execution was finished early
            if (CallThis<bool>(VFUNC(ped, 0x1DC), ped, movesRoot)) {
                return;
            }
        } else {
            CallThis<void>(VFUNC(ped, 0x58), ped, movesRoot);  // dies
        }
        if (movesRoot) {
            EnvironmentalExecution* place = FindInRadius_00536F40(Position(ped), false, 5.0f);
            if (place != nullptr) {
                AT(uint8_t, place, 0x269) = 0;  // enabled
            }
        }
        CAnimBlendAssociation_SetCurrentTime_004AAA10(GetActiveAnim(ped->m_pBodyAnim), 0.0f);
    } else {
        AT(int32_t, ped, 0x3D4) = 0;  // headingLocked
        CPed_SetPedFlag_004F95C0(ped, PED_FLAG_800, 0);
        if (ped->m_pBodyAnim->animIds[BT_DAMAGE] == 0x343) {
            CPed_TurnBy180_004F8020(ped, 1);
            ped->m_pBodyAnim->m_skipBlend = 1;
        }
        if (isPlayerAnim36ATo36B) {
            StandUp_005152B0(ped);
            EndCrouch_00516850(ped->m_pBodyAnim);
        }
        if (isPlayerAnim366To369 || isPlayerAnim36ATo36B || wasDragged) {
            FollowCamera_t_ResetBehindPlayer_005CAA40(g_Camera_00789488);
            if ((ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
                if (wasDragged) {
                    TakeOverBonePlace(ped);
                }
                CPed_SetPedFlag_004F95C0(ped, PED_FLAG_400, 0);
                CPed_SetPedFlag_004F95C0(ped, PED_FLAG_800, 0);
                Collision(ped)->useBoxTest = 0;
                Physics_ZeroVelocity(ped);
                CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);  // wake
                Collision(ped)->disabled &= 0xFE;
                Collision(ped)->ignoreEntities = 0;
                CColData_CollideAllEntities_004D0F00(Collision(ped));
                AT(int32_t, ped, 0xF38) = 0;  // ledgeShapeForced
                AT(int32_t, ped, 0x204) = 0;
                CCharacter_SetValue20C_004F6670(ped, 0);
                CPed_ResetPedState_004F8500(ped);
                if (ped->useable != nullptr) {
                    CUseable_ReleaseUser_00533720((CUseable*)ped->useable);
                }
                ((CPlayer*)ped)->playerFlags &= ~0x20000000u;
            }
        }
        if (isAnim344) {
            ped->scale314 = 0.0f;
            if (ped->headSwapped) {
                CPed_RestoreOriginalHead_004F7B20(ped);
                CPed_RestoreAllHeads_00502FE0();
            }
        }
    }

    if (movesRoot) {
        CallThis<void>(VFUNC(ped->physics, 0x38), ped->physics);  // sleep (?)
        Collision(ped)->disabled |= 1;
    }
}
