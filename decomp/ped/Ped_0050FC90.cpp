// Per-frame handlers of ped states: the torso while firing and reloading, crawling, moving in a crouch and
// steering in the air; also the end of a death animation and the steps that enter climbing and crawling.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/SaveProfile_t.h"

extern "C" {
// Animation finish callbacks
void OnTorsoFireEnd_0050E0F0(CAnimBlendAssociation* anim, CPed* ped);
void OnTorsoReloadEnd_0050E160(CAnimBlendAssociation* anim, CPed* ped);

// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);

// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x0050C950 eax(ecx)
int32_t CPedTorsoAnim_t_IsReloadZoomCocking_0050C950(CPedTorsoAnim_t* self);
// @abi 0x00492B30 eax(ecx)
int32_t CPedTorsoAnim_t_StartReload_00492B30(CPedTorsoAnim_t* self);

// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CBF0 void(ecx,s0)
void CPedBodyAnim_t_SetStateCombatStanceFire1_0048CBF0(CPedBodyAnim_t* self, int32_t obstructed);
// @abi 0x0048CCD0 void(ecx,s0)
void CPedBodyAnim_t_SetStateWeaponSpecial_0048CCD0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x0048BEC0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
// @abi 0x004F75C0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireInProgress_004F75C0(CPedBodyAnim_t* self);
// @abi 0x00515340 al(s0)
bool AreBothAnimsPlaying_00515340(CPed* ped);
// @abi 0x00516850 al(s0)
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);
// @abi 0x005163B0 void()
void ShakeCameraForCrouch_005163B0();

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, CAnimBlendHierarchy_t* hierarchy, int32_t play);
// @abi 0x00528E80 eax(ecx,s0)
int32_t CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t attackMode);
// @abi 0x0052B2C0 void(ecx,s0)
void CWeaponCollectable_EjectShellsOnce_0052B2C0(CWeaponCollectable* self, int32_t count);
// @abi 0x00527DA0 eax(ecx,s0)
word_t CWeaponCollectable_HasStageClumpBone_00527DA0(CWeaponCollectable* self, word_t executeVariant);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x004F74D0 eax(ecx)
int32_t CAmmoWeapon_CanReload_004F74D0(CAmmoWeapon* self);
// @abi 0x00603950 eax(ecx,s0)
int32_t CAmmoWeapon_Reload_00603950(CAmmoWeapon* self, int32_t count);
// @abi 0x006038D0 eax(ecx)
word_t CAmmoWeapon_GetClipSize_006038D0(CAmmoWeapon* self);

// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F8AE0 void(ecx)
void CPed_DropAllInventory_004F8AE0(CPed* self);
// @abi 0x004F8D70 al(ecx)
bool CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F8DE0 void(ecx)
void CPed_AddToDeadPedList_004F8DE0(CPed* self);
// @abi 0x004F91C0 al(ecx,s0)
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
// @abi 0x004FE130 void(ecx)
void CPed_UpdateTorsoState_004FE130(CPed* self);
// @abi 0x004FEEF0 void(ecx)
void CPed_UpdateMatrixBlend_004FEEF0(CPed* self);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x004FFA90 void(ecx)
void CPed_CalcGroundSlope_004FFA90(CPed* self);
// @abi 0x0042B011 void(ecx,s0)
void CPed_UpdateModelOffset_0042B011(CPed* self, int32_t a1);
// @abi 0x00500DB0 eax(ecx,s0)
int32_t CPed_IsStandingOnEntity_00500DB0(CPed* self, ColResult_t* result);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow, int32_t skipFitTest,
                                 int32_t freeze);
// @abi 0x005991A0 void(ecx,s0)
void CPlayer_SetPitch_005991A0(CPlayer* self, float pitch);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x00515B80 st0()
float GetPlayerBodyBoneHeight_00515B80();

// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);

// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float a3);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(cAI_SoundManager_t* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);
// @abi 0x005911D0 void(ecx,s0,s1)
void PlayerCamera_t_SetShakeScale_005911D0(PlayerCamera_t* self, int32_t set, float scale);
// @abi 0x005151E0 eax()
uint32_t Pad_GetButton80000000_005151E0();
// @abi 0x00547D00 eax()
word_t SaveProfile_t_GetInvertLook_00547D00();
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();

// @abi 0x005BB870 void(s0,s1,s2)
void Hierarchy_t_UnpackBoneKey_005BB870(const HierarchyKey_t* key, Quat* rotation, float* translation);
// @abi 0x005BB8E0 void(s0,s1,s2)
void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const float* translation);
// @abi 0x00494080 void(ecx,s0,s1)
void Quat_t_SetAxisAngle_00494080(Quat* self, const void* axis, float degrees);
// @abi 0x0057FBC0 void(ecx,s0,s1)
void Quat_SetProduct_0057FBC0(Quat* self, const Quat* a, const Quat* b);
// @abi 0x0057F620 void(ecx,s0,s1)
void Matrix_PreRotate_0057F620(Matrix* self, const void* axis, float angle);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);

extern CPlayer* g_Player_00789490;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_Unknown_007894A4;  // set when a level starts without a player
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;
extern float g_MatrixBlendTime_00699180;
extern float g_AirControlMaxSpeed_006D0224;
extern float g_AirControlAcceleration_006D0228;
extern const Vec4 g_AxisX_006B3218;
extern uint8_t g_AiSoundManager_006E4B28[];  // cAI_SoundManager_t
extern uint8_t g_PlayerCamera_0076F240[];    // PlayerCamera_t
}

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,
    WEAPON_CLASS_AMMO = 3,

    PED_FLAG_1 = 0x1,
    PED_FLAG_ITEM_CHANGED = 0x2,  // the shot has been fired or the round loaded in this animation
    PED_FLAG_4000000 = 0x4000000,

    PED_FLAG308_1 = 0x1,
    PED_FLAG308_LOOPED_RELOAD = 0x10,  // the reload animation was sent back for another round (?)
    PED_FLAG308_STOP_RELOAD = 0x40,    // end the reload after this round (?)
    PED_FLAG308_RELOAD_AGAIN = 0x80,

    COLLECTABLE_SHELLS_EJECTED = 0x10,

    PED_STATE_CRAWL = 5,
    TRANSITION_SHAPE_CROUCH_STAND = 6,

    // CPed::inputs
    INPUT_FIRE = 7,  // (?)
    INPUT_CRAWL_FORWARD = 17,
    INPUT_CRAWL_BACK = 18,
    INPUT_CRAWL_TURN_NEGATIVE = 19,
    INPUT_CRAWL_TURN_POSITIVE = 20,
    INPUT_RUN = 27,  // (?) also ends a crouch as soon as there is room
    INPUT_AIM = 31,
    INPUT_TURN_180 = 37,

    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_FIRE = 3,
    TT_HOLD1 = 12,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,

    TAT_RELOAD_15F = 0x15F,
    TAT_RELOAD_SHOTGUN_COCK = 0x160,  // this and the later ones only work the action

    BT_STAND1 = 0x00,
    BT_DIE = 0x0E,
    BT_REACT = 0x11,
    BT_COMBAT_STANCE = 0x1C,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BT_FALL_DIE = 0x2D,
    BT_FALL_DIE_DAMAGE = 0x2E,
    BT_CROUCH = 0x44,
    BT_CRAWL = 0x45,
    BT_CROUCH_IDLE = 0x46,
    BT_CROUCH_TURN_180 = 0x48,
    BT_CROUCH_SIDESTEP = 0x49,

    ANIM_DIE_428 = 0x428,
    ANIM_DIE_449 = 0x449,
    ANIM_WEAPON_SPECIAL_4F5 = 0x4F5,
    ANIM_7B4 = 0x7B4,
    ANIM_CROUCH_SIDESTEP_801 = 0x801,
    ANIM_NONE = 0x820,

    ITEM_2C = 0x2C,
    ITEM_2D = 0x2D,
    ITEM_6E = 0x6E,

    SOUND_ITEM_0B = 0xB,
    AI_SOUND_RELOAD = 0x1B,  // (?)

    CAMERA_SHAKE_CRAWL = 4,
    CONTROLLER_BUTTON_40000000 = 0x40000000,
};
static const uint32_t CONTROLLER_BUTTON_80000000 = 0x80000000u;

static CAnimBlendAssociation* TorsoAnim(CPed* ped)
{
    return (CAnimBlendAssociation*)ped->m_pTorsoAnim->m_pCurAnim;
}

static CAnimBlendHierarchy_t* HierarchyOf(CAnimBlendAssociation* anim)
{
    return (CAnimBlendHierarchy_t*)anim->hierarchy;
}

static CWeaponCollectableTypeData* TypeOf(CWeaponCollectable* item)
{
    return (CWeaponCollectableTypeData*)item->typeData;
}

static CColData* ColDataOf(CPed* ped)
{
    return (CColData*)ped->collisionObject;
}

// The matrix of the ped's model: rows are x axis, y axis, z axis (forward) and position.
static Matrix* ModelMatrix(CPed* ped)
{
    return &(*(Frame_t**)ped->clump)->local;
}

static Vec4* Row(Matrix* matrix, int32_t row)
{
    return (Vec4*)matrix->m[row];
}

static void Normalise(Vec4* v)
{
    float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
    Vec3_Scale_0060D860(v, v, scale);
}

static bool IsNearZero(const Vec4& v)
{
    return (float)fabs(v.x) <= 1e-5f && (float)fabs(v.y) <= 1e-5f && (float)fabs(v.z) <= 1e-5f;
}

static Vec4 Negated(const Vec4& v)
{
    Vec4 out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&out, &v);
    return out;
}

static Vec4 Scaled(const Vec4* v, float scale)
{
    Vec4 out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&out, v, scale);
    return out;
}

// Keeps the animation of the item in hand at the same time as the torso animation.
static void SyncItemAnim(CPed* ped, CWeaponCollectable* item)
{
    if (item->animAssociation != nullptr) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)item->animAssociation,
                                                      TorsoAnim(ped)->currentTime);
        CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)item->animAssociation, 0.0f, 0);
    }
}

// Torso state "fire": lets the weapon go off at the right time of the animation. Items 2C and 2D keep firing
// while the button is held. Also moves the weapon's own animation along and starts matching body states.
// @fn 0x0050FC90 void(ecx)
extern "C" void CPed_UpdateTorsoFire_0050FC90(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    CAnimBlendAssociation_SetFinishCallback_004AADD0(TorsoAnim(self), (word_t)&OnTorsoFireEnd_0050E0F0, (word_t)self);
    if (item == nullptr) {
        return;
    }

    float time = TorsoAnim(self)->currentTime;
    float fireDelay = TypeOf(item)->fireDelay;
    auto* weapon = (CAmmoWeapon*)item->primaryShot;
    float& nextShotDelay = AT(float, self, 0x3B8);
    int32_t& stopSoundPlayed = AT(int32_t, item, 0x200);

    if (CCollectable_GetType_00526960(item) == ITEM_2C || CCollectable_GetType_00526960(item) == ITEM_2D) {
        if ((self->inputs[INPUT_FIRE] != 0 || time <= 0.03f) && weapon->clipAmmo != 0) {
            if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
                nextShotDelay = 0.0f;
                CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
            }
            if (time >= 0.0f) {
                if (nextShotDelay < 0.0001f) {
                    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
                    int32_t wanted = torsoAnim->m_requestedState;
                    if (time > 0.0f && wanted != torsoAnim->m_state && wanted != TT_AIM1 && wanted != TT_HOLD1 &&
                        wanted != TT_DEFAULT) {
                        CPedTorsoAnim_t_ForceStateChange_00493740(torsoAnim, 0);
                    } else {
                        if (self->classFlags == CLASS_PLAYER) {
                            aAI_EntityInterface_NullStub_ret4_004670B0(CCollectable_GetType_00526960(item) == ITEM_6E ? 4 : 2);
                        }
                        CWeaponCollectable_StartAttack_00528E80(item, 1);
                        nextShotDelay = 0.05f;
                        stopSoundPlayed = 0;
                        if (time >= 0.5f) {
                            CAnimBlendAssociation_Start_004AAB80(TorsoAnim(self), 0.0f);
                            CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 0);
                        }
                    }
                } else {
                    double delay = nextShotDelay;
                    nextShotDelay = (float)(delay - GetFrameDelta_004892F0());
                }
            }
        } else {
            // button released or clip empty: go to the end part of the animation
            if (TorsoAnim(self)->currentTime < 0.5f) {
                CAnimBlendAssociation_Start_004AAB80(TorsoAnim(self), 0.5f);
            }
            if (stopSoundPlayed == 0) {
                cDMAudio_PlayOneShot_004C5400((word_t)item->soundEntityId, SOUND_ITEM_0B, 1.0f);
                stopSoundPlayed = 1;
            }
        }
    } else if (fireDelay <= time) {
        if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0 || time == 0.0f) {
            if (self->classFlags == CLASS_PLAYER) {
                aAI_EntityInterface_NullStub_ret4_004670B0(CCollectable_IsShotgun_00526B20(item) != 0 ? 3 : 2);
            }
            CallThis<void>(VFUNC(item, 0x90), item);  // attacks
            cDMAudio_PlayOneShot_004C5400((word_t)item->soundEntityId, SOUND_ITEM_0B, 1.0f);
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
        }
    } else {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 0);
    }

    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO) {
        auto* gun = (CAmmoWeapon*)item->primaryShot;
        auto* gunType = (CAmmoWeaponTypeData*)gun->typeData;
        auto* fireEmptyAnim = AT(CAnimBlendHierarchy_t*, gun, 0xA8);
        if (gun->clipAmmo == 0 && fireEmptyAnim != nullptr) {
            CCollectable_PlayAnim_00528B90(item, fireEmptyAnim, 1);
        } else {
            CCollectable_PlayAnim_00528B90(item, AT(CAnimBlendHierarchy_t*, item, 0x1F0), 1);
        }
        SyncItemAnim(self, item);

        // Guns that are cocked by hand throw the shell out then, not now.
        bool cockedByHand = gunType->modelReloadCockAnimLen != 0 && gunType->modelReloadCockAnim != nullptr;
        if (!cockedByHand && self->classFlags == CLASS_PLAYER) {
            float ejectDelay = TypeOf(item)->shellEjectDelayFire;
            if (ejectDelay >= 0.0f && TorsoAnim(self)->currentTime >= ejectDelay) {
                CWeaponCollectable_EjectShellsOnce_0052B2C0(item, 0);
            }
        }
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (time < 0.1f && bodyAnim->m_blendDone != 0 &&
        (bodyAnim->currentState == BT_COMBAT_STANCE || bodyAnim->currentState == BT_COMBAT_STANCE_FIRE_CHARGE)) {
        CPedBodyAnim_t_SetStateCombatStanceFire1_0048CBF0(bodyAnim, 0);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        return;
    }
    if (bodyAnim->currentState == BT_COMBAT_STANCE_FIRE1) {
        if (HierarchyOf(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim))->totalTime > time) {
            CAnimBlendAssociation_Start_004AAB80(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim), time);
        }
    } else if (CCollectable_IsShotgun_00526B20(item) != 0 && time < 0.1f && self->m_pBodyAnim->currentState < BT_REACT) {
        CPedBodyAnim_t_SetStateWeaponSpecial_0048CCD0(self->m_pBodyAnim, ANIM_WEAPON_SPECIAL_4F5);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    }
}

// How far bone 447 (chest) is turned during body animation 7B4 while reloading: 60 degrees, going back to 0 in the last
// 0.2 seconds before the animation ends (or before the last round of a looped reload is in).
static float GetReloadTurnAngle(CPed* ped, CAmmoWeapon* weapon, CAnimBlendAssociation* torsoAnim, float loopEnd)
{
    const double BLEND_TIME = 0.2f;
    if ((ped->flags308 & PED_FLAG308_STOP_RELOAD) != 0) {
        uint32_t clipAmmo = weapon->clipAmmo;
        if (clipAmmo == (uint32_t)CAmmoWeapon_GetClipSize_006038D0(weapon) - 1 &&
            torsoAnim->currentTime > loopEnd - BLEND_TIME) {
            return (float)(((double)loopEnd - torsoAnim->currentTime) / BLEND_TIME * 60.0);
        }
    }
    float totalTime = HierarchyOf(torsoAnim)->totalTime;
    if (totalTime - BLEND_TIME < torsoAnim->currentTime) {
        return (float)(((double)totalTime - torsoAnim->currentTime) / BLEND_TIME * 60.0);
    }
    return 60.0f;
}

// Torso state "reload" of guns: plays the weapon's own reload animation, puts the ammunition in at the right
// time (round by round for looped reloads) and throws the shells out.
// @fn 0x00510870 void(ecx)
extern "C" void CPed_UpdateTorsoReload_00510870(CPed* self)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0(TorsoAnim(self), (word_t)&OnTorsoReloadEnd_0050E160, (word_t)self);
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item == nullptr) {
        return;
    }
    auto* weapon = (CAmmoWeapon*)item->primaryShot;
    if (weapon == nullptr || CWeapon_GetClass_00603490(weapon) != WEAPON_CLASS_AMMO) {
        return;
    }

    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    auto* anim = (CAnimBlendAssociation*)torsoAnim->m_pCurAnim;
    auto* weaponType = (CAmmoWeaponTypeData*)weapon->typeData;
    uint32_t& ammoShown = AT(uint32_t, weapon, 0x68);  // the clip's content when last set (?)
    bool clipEmpty = weapon->clipAmmo == 0;
    int32_t state = torsoAnim->m_state;

    if ((state == TT_RELOAD1 || state == TT_RELOAD2) && torsoAnim->stateAnim[state] >= TAT_RELOAD_SHOTGUN_COCK) {
        // only works the action
        CAnimBlendHierarchy_t* cockAnim;
        if (CPedTorsoAnim_t_IsReloadZoomCocking_0050C950(torsoAnim) != 0) {
            cockAnim = AT(CAnimBlendHierarchy_t*, weapon, 0xA0);
        } else {
            cockAnim = AT(CAnimBlendHierarchy_t*, weapon, 0x9C);
        }
        if (cockAnim != nullptr) {
            CCollectable_PlayAnim_00528B90(item, cockAnim, 1);
        }
        if (weapon->clipAmmo == 0 && CAmmoWeapon_CanReload_004F74D0(weapon) != 0) {
            CPedTorsoAnim_t_StartReload_00492B30(self->m_pTorsoAnim);
            self->flags308 &= ~(PED_FLAG308_STOP_RELOAD | PED_FLAG308_RELOAD_AGAIN);
            return;
        }
        float ejectDelay = TypeOf(CCharacter_GetCurrentInventoryItem_00421A6F(self))->shellEjectDelayFire;
        if (ejectDelay >= 0.0f && TorsoAnim(self)->currentTime >= ejectDelay) {
            CWeaponCollectable_EjectShellsOnce_0052B2C0(item, 0);
        }
    } else {
        auto* reloadEmptyAnim = AT(CAnimBlendHierarchy_t*, weapon, 0xA4);
        if (clipEmpty && reloadEmptyAnim != nullptr) {
            CCollectable_PlayAnim_00528B90(item, reloadEmptyAnim, 1);
        } else if (torsoAnim->stateAnim[torsoAnim->m_state] != TAT_RELOAD_15F) {
            CCollectable_PlayAnim_00528B90(item, AT(CAnimBlendHierarchy_t*, weapon, 0x98), 1);
        }

        float loopStart = weaponType->reloadLoop_AC[0];
        float loopEnd = weaponType->reloadLoop_AC[1];
        auto* soundManager = (cAI_SoundManager_t*)g_AiSoundManager_006E4B28;
        if (weaponType->reloadLoop != 0) {
            if (loopEnd <= anim->currentTime) {
                if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
                    CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
                    CAmmoWeapon_Reload_00603950(weapon, 1);
                    cAI_SoundManager_t_TriggerSound_007AF940(soundManager, AI_SOUND_RELOAD, self, 1, 1);

                    int32_t wanted = self->m_pTorsoAnim->m_requestedState;
                    bool mayGoOn = wanted == TT_RELOAD1 || wanted == TT_RELOAD2 || wanted == TT_DEFAULT ||
                                   wanted == TT_HOLD1 || wanted == TT_AIM1;
                    if (mayGoOn && CAmmoWeapon_CanReload_004F74D0(weapon) != 0) {
                        CAnimBlendAssociation_Start_004AAB80(anim, weaponType->reloadLoop_AC[0]);
                        self->flags308 |= PED_FLAG308_LOOPED_RELOAD;
                    } else {
                        ammoShown = weapon->clipAmmo;
                        if ((self->flags308 & PED_FLAG308_STOP_RELOAD) != 0) {
                            CAnimBlendAssociation_SetSpeed_004AABA0(TorsoAnim(self), 0.0f, 0);
                            CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 0);
                            return;
                        }
                    }
                }
            } else {
                if (loopStart > anim->currentTime && self->m_pTorsoAnim->m_requestedState == TT_FIRE) {
                    self->m_pTorsoAnim->m_requestedState = self->m_pTorsoAnim->m_state;
                }
                CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 0);
            }
        } else if (HierarchyOf(anim)->totalTime * 0.5 <= anim->currentTime &&
                   CCollectable_GetType_00526960(item) != ITEM_6E) {
            CAmmoWeapon_Reload_00603950(weapon, 0);
            cAI_SoundManager_t_TriggerSound_007AF940(soundManager, AI_SOUND_RELOAD, self, 1, 1);
            ammoShown = weapon->clipAmmo;
        }

        float fireEjectDelay = TypeOf(CCharacter_GetCurrentInventoryItem_00421A6F(self))->shellEjectDelayFire;
        float reloadEjectDelay = TypeOf(CCharacter_GetCurrentInventoryItem_00421A6F(self))->shellEjectDelayReload;
        if (reloadEjectDelay >= 0.0f) {
            if (TorsoAnim(self)->currentTime < reloadEjectDelay) {
                item->collectableFlags &= ~COLLECTABLE_SHELLS_EJECTED;
            } else if (fireEjectDelay >= 0.0f) {
                CWeaponCollectable_EjectShellsOnce_0052B2C0(item, 1);
            } else {
                // the shells of all shots since the last reload
                CWeaponCollectable_EjectShellsOnce_0052B2C0(item, (int32_t)((double)ammoShown - (double)weapon->clipAmmo));
            }
        }

        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->animIds[bodyAnim->currentState] == ANIM_7B4) {
            float angle = GetReloadTurnAngle(self, weapon, anim, weaponType->reloadLoop_AC[1]);
            Quat rotation;
            Hierarchy_t_UnpackBoneKey_005BB870(AT(HierarchyKey_t*, self, 0x68C), &rotation, nullptr);
            Quat turn;
            Quat_t_SetAxisAngle_00494080(&turn, &g_AxisX_006B3218, angle);
            Quat turned;
            Quat_SetProduct_0057FBC0(&turned, &rotation, &turn);
            Hierarchy_t_PackBoneKey_005BB8E0(AT(HierarchyKey_t*, self, 0x68C), &turned, nullptr);
        }
    }

    SyncItemAnim(self, item);
    if (self->combatStanceTimer > 0.0f) {
        CPed_SetCombatStanceTimer_00503280(self, 1);
    }
    if (self->m_pTorsoAnim->m_requestedState == TT_FIRE) {
        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        if (CPedBodyAnim_t_IsWallFireInProgress_004F75C0(bodyAnim) != 0 &&
            CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim)->speed < 0.0f) {
            CPed_UpdateTorsoState_004FE130(self);
        }
    }
}

// End of a death animation. After an execution the ped goes on with the matching "lies dead" animation, else it
// drops what it carries. Once it lies still, its collision and physics are switched off and it joins the dead.
// @fn 0x00510DF0 void(s0,s1)
extern "C" void OnDieEnd_00510DF0(CAnimBlendAssociation* anim, CPed* ped)
{
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    bool executedInPlace = false;
    bool normalDeath = bodyAnim->currentState == BT_DIE && bodyAnim->animIds[BT_DIE] >= ANIM_DIE_428 &&
                       bodyAnim->animIds[BT_DIE] < ANIM_DIE_449;

    if (CPedBodyAnim_t_IsExecuteDeath_0048BEC0(bodyAnim) != 0) {
        CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
        if (item != nullptr && item->classFlags == CLASS_WEAPON &&
            CWeaponCollectable_HasStageClumpBone_00527DA0(item, (word_t)bodyAnim->m_executeVariant) != 0) {
            CallThis<void>(VFUNC(ped, 0x80), ped, item, (int32_t)1);
        }
        int32_t dieAnim = bodyAnim->animIds[BT_DIE];
        if (normalDeath) {
            CPedBodyAnim_t_SetStateFallDie_0048CF40(bodyAnim, dieAnim + 0x243);
            CPedBodyAnim_t_Update_00410BA9(bodyAnim);
            bodyAnim->m_skipBlend = 1;
            CPedBodyAnim_t_ChangeState_0048E970(bodyAnim, 0);
        } else {
            AT(int32_t, ped, 0x3D4) = 0;  // heading no longer locked
            CPedBodyAnim_t_SetStateFallDie_0048CF40(bodyAnim, dieAnim + 0x248);
            CPedBodyAnim_t_Update_00410BA9(bodyAnim);
            bodyAnim->m_skipBlend = 1;
            CPedBodyAnim_t_ChangeState_0048E970(bodyAnim, 0);
            bodyAnim->m_liesForwards = AT(int32_t, bodyAnim, 0x1D4) != 0;
            executedInPlace = true;
            float heading = ped->heading + AT(float, bodyAnim, 0x1D0);
            CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // SetHeading
            CPed_CalcGroundSlope_004FFA90(ped);
            AT(float, ped, 0x440) = AT(float, ped, 0x43C);
            AT(float, ped, 0x44C) = AT(float, ped, 0x448);
            CPed_UpdateModelOffset_0042B011(ped, 0);
        }
    } else if (ped->classFlags != CLASS_PLAYER) {
        CPed_DropAllInventory_004F8AE0(ped);
    }

    int32_t state = bodyAnim->currentState;
    auto* physics = (CCharacterPhysics*)ped->physics;
    if (state != BT_FALL_DIE_DAMAGE) {
        if (state != BT_DIE && state != BT_FALL_DIE) {
            return;
        }
        if (physics->isAwake != 0 && physics->hasGroundContact == 0) {
            return;  // still falling
        }
    }

    if (ped->classFlags != CLASS_PLAYER && (ped->flags308 & PED_FLAG308_1) == 0) {
        CPed_EndMatrixBlend_004FF260(ped, 1);
        void* entityAnim = ped->entityAnim;
        ped->flags |= 1;
        CEntityAnim_Update_004033CC(entityAnim, ped);
        CallThis<void>(VFUNC(ped, 0x50), ped, (int32_t)1);
        ped->flags &= ~1u;
        if (!executedInPlace) {
            CPed_SetPedFlag_004F95C0(ped, PED_FLAG_4000000, 1);
            CPed_AddToDeadPedList_004F8DE0(ped);
        }
    }

    ColResult_t ground;
    ColResult_t_Constructor_004DEB10(&ground);
    bool onEntity = CPed_IsStandingOnEntity_00500DB0(ped, &ground) != 0;
    CColData* colData = ColDataOf(ped);
    AT(int32_t, ped, 0x228) = onEntity;
    colData->useBoxTest = 1;
    if ((ped->flags308 & PED_FLAG308_1) == 0) {
        ColDataOf(ped)->disabled |= 1;
    }
    CallThis<void>(VFUNC(ped->physics, 0x44), ped->physics);
    CallThis<void>(VFUNC(ped->physics, 0x38), ped->physics);
    CPed_EndSeparateCollisionMatrix_004FF6D0(ped);
    ColDataOf(ped)->useBoxTest = 1;
    if ((ped->flags308 & PED_FLAG308_1) == 0) {
        ColDataOf(ped)->disabled |= 1;
    }
}

// Moves the ped to the wall it is going to climb: 0.4 in front of the hit point, 1.8 below it, facing the wall.
// @fn 0x005146F0 void(eax,ebx:b,esi)
extern "C" void StartClimb_005146F0(const ColResult_t* wall, bool finishNow, CPed* ped)
{
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    bodyAnim->m_wantedDirX = 0.0f;
    bodyAnim->m_wantedDirZ = 0.0f;

    Vec4 position = AT(const Vec4, wall, 0x00);
    Vec4 normal = AT(const Vec4, wall, 0x10);
    normal.y = 0.0f;
    if (!IsNearZero(normal)) {
        Normalise(&normal);
    }
    // make it point away from where the ped looks
    if (Vec3_Dot_0060D8E0(&normal, Row(ModelMatrix(ped), 2)) > 0.0f) {
        normal = Negated(normal);
    }

    Vec4 offset = Scaled(&normal, 0.4f);
    Vec3_Add_0060D800(&position, &position, &offset);
    position.y = (float)(position.y - (double)1.8f);

    Matrix target = {};
    target.m[3][3] = 1.0f;
    normal = Negated(normal);
    *Row(&target, 2) = {normal.x, 0.0f, normal.z, normal.w};
    if (Vec3IsZero_0041A300(Row(&target, 2)) == 0) {
        Normalise(Row(&target, 2));
    }
    *Row(&target, 1) = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(Row(&target, 0), Row(&target, 1), Row(&target, 2));
    *Row(&target, 3) = position;

    CPed_BlendToMatrix_00506F50(ped, &target, g_MatrixBlendTime_00699180, finishNow, 0, 1);
    ColDataOf(ped)->useBoxTest = 0;
    CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);
    if (finishNow) {
        CPed_EndMatrixBlend_004FF260(ped, 0);
    }
}

// The ped is down on the ground now: starts the crawl state and moves the ped one unit forward, or to the place
// and direction found by the search for a crawl space (0x6F0 is set, direction at 0x704, position at 0x714 (?)).
// @fn 0x005154A0 void(s0,s1)
extern "C" void OnEnterCrawl_005154A0(void* anim, CPed* ped)
{
    CPed_SetPedState_004F84F0(ped, PED_STATE_CRAWL);
    CallThis<void>(VFUNC(ped, 0x1C4), ped);  // FinishWeaponSwitch
    AT(uint8_t, ped, 0x224) = 0;             // no longer getting down
    CallThis<void>(VFUNC(ped->physics, 0x44), ped->physics);

    Matrix target = {};
    target.m[3][3] = 1.0f;
    int32_t& crawlSpaceFound = AT(int32_t, ped, 0x6F0);
    if (crawlSpaceFound != 0) {
        crawlSpaceFound = 0;
        Matrix_t_operatorAssign_004ADEE0(&target, ModelMatrix(ped));
        *Row(&target, 2) = AT(Vec4, ped, 0x704);
        Vec3_Cross_0060D910(Row(&target, 0), Row(&target, 2), Row(&target, 1));
        if (Vec3IsZero_0041A300(Row(&target, 2)) == 0) {
            Normalise(Row(&target, 2));
        }
        if (!IsNearZero(*Row(&target, 0))) {
            Normalise(Row(&target, 0));
        }
        if (Vec3IsZero_0041A300(Row(&target, 1)) == 0) {
            Normalise(Row(&target, 1));
        }

        Vec4 step = Scaled(Row(&target, 2), 1.0f);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, &AT(Vec4, ped, 0x714), &step);
        *Row(&target, 3) = position;
        CPed_BlendToMatrix_00506F50(ped, &target, 0.3f, 1, 1, 1);
        CPed_UpdateMatrixBlend_004FEEF0(ped);
        ColDataOf(ped)->useBoxTest = 0;
        CColData_UpdateFromMatrix_004D1FE0(ColDataOf(ped));
    } else {
        Matrix_t_operatorAssign_004ADEE0(&target, ModelMatrix(ped));
        Vec4 step = Scaled(Row(ModelMatrix(ped), 2), 1.0f);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, Row(ModelMatrix(ped), 3), &step);
        *Row(&target, 3) = position;
        CPed_BlendToMatrix_00506F50(ped, &target, 0.3f, 1, 1, 1);
        CPed_UpdateMatrixBlend_004FEEF0(ped);
        ColDataOf(ped)->useBoxTest = 0;
    }
}

// Whether the crawling player turns with the look input instead of the turn buttons.
static bool CrawlTurnsWithLook()
{
    if (g_SaveProfile_007604B0->controllerSetup == 0) {
        return g_InputEnabled_006B17C4 == 0 || (g_InputState_0076BE7C.buttons & CONTROLLER_BUTTON_40000000) == 0;
    }
    return g_InputEnabled_006B17C4 != 0 && (g_InputState_0076BE7C.buttons & CONTROLLER_BUTTON_80000000) != 0;
}

// Moves and turns the crawling player from the inputs and puts the camera at his head.
// @fn 0x00515D70 void(s0)
extern "C" void UpdateCrawling_00515D70(CPed* ped)
{
    bool& turning = AT(bool, ped, 0x728);
    bool& moving = AT(bool, ped, 0x729);
    ped->m_pBodyAnim->m_blendDone = 1;
    turning = false;
    moving = false;
    if (ped->classFlags != CLASS_PLAYER || AT(int32_t, ped, 0x1010) == 1) {
        return;
    }
    auto* player = (CPlayer*)ped;

    float turn = 0.0f;
    float forward = 0.0f;
    if (ped->inputs[INPUT_CRAWL_FORWARD] != 0) {
        forward = 1.0f;
    }
    if (ped->inputs[INPUT_CRAWL_BACK] != 0) {
        forward = -1.0f;
    }
    if (ped->inputs[INPUT_CRAWL_TURN_NEGATIVE] != 0) {
        turn = -1.0f;
    }
    if (ped->inputs[INPUT_CRAWL_TURN_POSITIVE] != 0) {
        turn = 1.0f;
    }
    float lookX = g_InputState_0076BE7C.lookX;
    float step = (float)((double)0.02f * forward);
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    float heading = ped->heading;

    float forwardAmount = (float)fabs(forward);
    if (forwardAmount > 0.03f) {
        moving = true;
        double amount = (forwardAmount - 0.13000000081956387) / 0.8699999991804361;
        if (amount < 0.0) {
            amount = 0.0;
        }
        float shake = (float)amount;
        PlayerCamera_t_SetShakeScale_005911D0((PlayerCamera_t*)g_PlayerCamera_0076F240, CAMERA_SHAKE_CRAWL,
                                              (float)(shake * (double)0.95f + (double)0.05f));

        float radians = (float)(heading * (double)3.1415927f / 180.0);
        velocity.x = (float)sin(radians);
        velocity.y = 0.0f;
        velocity.z = (float)cos(radians);
        Vec4 stepVector = Scaled(&velocity, step);
        velocity = Scaled(&stepVector, 100.0f);
    }

    float turnInput = CrawlTurnsWithLook() ? lookX : turn;
    if ((float)fabs(turnInput) > 0.03f) {
        turning = true;
        CallThis<void>(VFUNC(ped, 0x1C0), ped, (float)(heading - turnInput * (double)1.3f), (int32_t)1);  // SetHeading
    }

    Vec4 position = *Row(ModelMatrix(ped), 3);
    CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);
    if (ped->inputs[INPUT_AIM] == 0) {
        CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)ped->physics, &velocity);
    }

    if (g_Unknown_007894A4 == 0 && (player->playerFlags & 0x100) == 0) {
        Matrix* camera = &AT(Frame_t*, g_Player_00789490->camera, 0x100)->local;
        Matrix_t_operatorAssign_004ADEE0(camera, ModelMatrix(ped));
        float pitch = player->pitch;
        if (ped->inputs[INPUT_AIM] == 0) {
            if (Pad_GetButton80000000_005151E0() != 0) {
                float scale = SaveProfile_t_GetInvertLook_00547D00() != 0 ? 0.75f : -0.75f;
                pitch = (float)((double)g_InputState_0076BE7C.lookY * scale + player->pitch);
                if (pitch < -50.0f) {
                    pitch = -50.0f;
                } else if (pitch > 60.0f) {
                    pitch = 60.0f;
                }
            }
            CPlayer_SetPitch_005991A0(player, pitch);
        }
        Matrix_PreRotate_0057F620(camera, Row(camera, 0), pitch);
        *Row(camera, 3) = position;
        camera->m[3][1] = GetPlayerBodyBoneHeight_00515B80() + camera->m[3][1];
    }

    if (ped->inputs[INPUT_AIM] != 0) {
        bool still = step == 0.0f && turn == 0.0f;
        player->crosshairSpread = still ? 0.0f : ((CPlayerTypeData*)ped->typeData)->crosshairSizes.x;
    }
}

// Picks the body state of the crouching player from the stick: idle, forwards and backwards, or sideways, and the
// speed of its animation. Stands him up when that was asked for and there is room.
// @fn 0x00516AA0 void(s0)
extern "C" void UpdateCrouchMovement_00516AA0(CPed* ped)
{
    if (AreBothAnimsPlaying_00515340(ped)) {
        return;
    }
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->requestedState == BT_CRAWL || bodyAnim->currentState == BT_CROUCH_TURN_180 ||
        bodyAnim->requestedState == BT_STAND1 || ped->classFlags != CLASS_PLAYER) {
        return;
    }

    bool standUp = ped->inputs[INPUT_RUN] != 0;
    ped->moveStartTime = g_GameTimeMs_006ECE6C;
    if (!CPed_IsCrouching_004F8D70(ped)) {
        CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BT_CROUCH_IDLE, ANIM_NONE);
        return;
    }
    if (ped->inputs[INPUT_TURN_180] != 0) {
        if (ped->m_pBodyAnim->currentState != BT_CROUCH_TURN_180) {
            CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BT_CROUCH_TURN_180, ANIM_NONE);
        }
        return;
    }

    auto* type = (CPlayerTypeData*)ped->typeData;
    float moveX = ped->moveX;
    float moveY = ped->moveY;
    float amountX = (float)fabs(moveX);
    float amountY = (float)fabs(moveY);
    float speed = 1.0f;
    float amount;
    if (amountY < 0.2f && amountX < 0.2f) {
        CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BT_CROUCH_IDLE, ANIM_NONE);
        amount = 1.0f;
    } else {
        if (ReturnFalse_005D13C0() != 0) {
            CPlayer_SetTargetPitch_0059D690((CPlayer*)ped, 3.4028234663852886e+38f);
        }
        if (amountX < amountY) {
            amount = moveY;
            if (standUp && !CPed_IsTransitionShapeBlocked_004F91C0(ped, TRANSITION_SHAPE_CROUCH_STAND)) {
                if (EndCrouch_00516850(ped->m_pBodyAnim)) {
                    ShakeCameraForCrouch_005163B0();
                }
            } else {
                speed = moveY > 0.0f ? type->crouchForwardSpeed : type->crouchBackwardSpeed;
                CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BT_CROUCH, ANIM_NONE);
                ped->m_pBodyAnim->m_blendDone = 1;
                CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);
            }
        } else {
            amount = moveX;
            speed = type->crouchSidewaysSpeed;
            CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BT_CROUCH_SIDESTEP, ANIM_CROUCH_SIDESTEP_801);
            ped->m_pBodyAnim->m_blendDone = 1;
            CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);
        }
    }
    CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)ped->m_pBodyAnim->m_pCurAnim, speed * amount, 0);
}

// CPedBodyAnim_t_GetCurrentAnim, inlined in the original: the current animation, else the first one that is being
// blended, else the previous one.
static CAnimBlendAssociation* GetActiveAnim(CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (void* blendAnim : bodyAnim->m_pBlendAnims) {
        if (blendAnim != nullptr) {
            return (CAnimBlendAssociation*)blendAnim;
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

// Adds acceleration * frame time along an axis to the velocity.
static void Accelerate(float* velocity, const Vec4* axis, float acceleration)
{
    float frameTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    Vec4 change = Scaled(axis, acceleration);
    Vec4 frameChange = Scaled(&change, frameTime);
    Vec3_Add_0060D800(velocity, velocity, &frameChange);
}

// Lets the stick steer a ped in the air while its animation lasts. Above a certain speed the stick can only
// slow it down.
// @fn 0x00517BB0 void(s0)
extern "C" void UpdateAirControl_00517BB0(CPed* ped)
{
    auto* physics = (CCharacterPhysics*)ped->physics;
    Vec4 velocity = *(Vec4*)physics->velocity;
    if (physics->hasGroundContact != 0) {
        return;
    }
    CAnimBlendAssociation* anim = GetActiveAnim(ped->m_pBodyAnim);
    if (!(HierarchyOf(anim)->totalTime > anim->currentTime)) {
        return;
    }

    float forwardSpeed = Vec3_Dot_0060D8E0(&velocity, Row(ModelMatrix(ped), 2));
    float sideSpeed = Vec3_Dot_0060D8E0(&velocity, Row(ModelMatrix(ped), 0));
    velocity.y = 0.0f;
    float moveX = ped->moveX;
    float moveY = ped->moveY;
    float speed = Vec3_Length_0060DA40(&velocity);

    float forward;
    float side;
    if (g_AirControlMaxSpeed_006D0224 > speed) {
        forward = moveY;
        side = -moveX;
    } else {
        forward = (float)((forwardSpeed > 0.0f ? moveY - 1.0 : moveY + 1.0) * 0.5);
        side = (float)((sideSpeed > 0.0f ? -(double)moveX - 1.0 : 1.0 - moveX) * 0.5);
    }
    forward = g_AirControlAcceleration_006D0228 * forward;
    side = g_AirControlAcceleration_006D0228 * side;

    Accelerate(physics->velocity, Row(ModelMatrix(ped), 2), forward);
    Accelerate(physics->velocity, Row(ModelMatrix(ped), 0), side);
}
