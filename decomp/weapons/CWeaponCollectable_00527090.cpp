// Items that can be picked up (CCollectable) and the weapons among them (CWeaponCollectable):
// their attacks, lights, extra models during executions, and spawning. Also the entity of a
// flying shot (CShotEntity) and two lookups in the player's weapon configuration.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ExecutionBloodFx_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/PlayerConfig_t.h"

extern "C" {
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;
extern const char* g_WeaponClassNames_006B1E18[5];  // FISTS BEATER1 BEATER2 BLADE1 BLADE2
extern uint8_t vt_CShotEntity_0065BC2C[];

// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool mainWorld);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x005CC310 void(s0)
void Sub_005CC310(Clump_t* clump);

// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
void Matrix_PreRotate_0057F620(Matrix* self, const Vec4* axis, float degrees);
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
float Vec3_Length_0060DA40(const Vec4* v);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);

// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004CD580 void(ecx)
void CAnimBlendClumpData_t_UnlinkAll_004CD580(void* self);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
void* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BC140 void(s0)
void Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005BBFA0 void(ecx)
void Clump_t_ShowAllAtomics_005BBFA0(Clump_t* self);
// @abi 0x005BC0F0 void(ecx,s0,s1)
void Clump_t_Render_005BC0F0(Clump_t* self, uint32_t lights, int32_t a2);
// @abi 0x005ED940 void(ecx)
void CDebris_t_Render_005ED940(void* self);

// @abi 0x005FB9E0 al(s0)
bool EnableLightCone_005FB9E0(void* entity);
// @abi 0x005FBA00 al(s0)
bool DisableLightCone_005FBA00(void* entity);
// @abi 0x005FBA20 al(s0)
uint8_t IsLightConeEnabled_005FBA20(void* entity);

// @abi 0x004E4A60 void(ecx,s0)
void CEntity_RecreateClump_004E4A60(CEntity* self, Clump_t* source);
// @abi 0x004E39A0 void(ecx,s0,s1)
void BuildSkinBoneBoxesThunk_004E39A0(CEntity* self, Clump_t* clump, void* clumpData);
// @abi 0x004E1A70 void(ecx,s0)
void CEntity_LoadSettings_004E1A70(CEntity* self, word_t settings);
// @abi 0x004E8350 void(ecx,s0)
void CEntity_PlaceInWorld_004E8350(CEntity* self, const Matrix* matrix);
// @abi 0x004E39C0 void(ecx,s0)
void CEntity_UpdateAttachment_004E39C0(CEntity* self, word_t a1);
// @abi 0x004E79A0 void(ecx)
void CEntity_Destructor_004E79A0(CEntity* self);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526CA0 void(ecx)
void CCollectable_UpdateAnimation_00526CA0(CCollectable* self);
// @abi 0x00526FD0 void(ecx)
void CCollectable_Render_00526FD0(CCollectable* self);
// @abi 0x00527000 void(ecx,s0)
void CCollectable_SwapClump_00527000(CCollectable* self, void** otherClump);
// @abi 0x0052A860 void(ecx)
void CCollectable_Destructor_0052A860(CCollectable* self);

word_t CWeaponCollectable_IsUsingThirdShot_00527C50(CWeaponCollectable* self);
word_t CWeaponCollectable_HasStageClumpBone_00527DA0(CWeaponCollectable* self, word_t stage);
// @abi 0x00528E80 eax(ecx,s0)
int32_t CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t mode);
// @abi 0x00529510 void(ecx,s0)
void CWeaponCollectable_EjectShell_00529510(CWeaponCollectable* self, int32_t index);
// @abi 0x0052B090 void(ecx)
void CWeaponCollectable_Destructor_0052B090(CWeaponCollectable* self);

word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x006036D0 eax(ecx,s0)
int32_t CWeapon_TestFire_006036D0(CWeapon* self, int32_t force);
word_t CThrowingWeapon_GetShotEntity_00603780(CThrowingWeapon* self);
// @abi 0x006037C0 void(ecx,s0)
void CAmmoWeapon_SetTotalAmmo_006037C0(CWeapon* self, uint32_t ammo);

// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x004A5E80 void(ecx,s0)
void CPedSpace_AddNearbyEntity_004A5E80(void* self, void* entity);
// @abi 0x00599F20 al(s0)
bool GetTimeSince_00599F20(float* seconds);

// @abi 0x005240F0 void(ecx,s0)
void ExecutionBloodFx_t_Update_005240F0(ExecutionBloodFx_t* self, const Matrix* matrix);
// @abi 0x00524170 void(ecx)
void ExecutionBloodFx_t_Stop_00524170(ExecutionBloodFx_t* self);
// @abi 0x005241A0 void(ecx,s0,s1,s2)
void ExecutionBloodFx_t_Start_005241A0(ExecutionBloodFx_t* self, void* weapon, const Matrix* matrix, void* clump);

void Mem_Free_00580EF0(void* memory);
}

enum : uint32_t {
    COLLECTABLE_PLACED = 0x02,
    COLLECTABLE_SHELLS_EJECTED = 0x10,
    COLLECTABLE_CLUMP_SWAPPED = 0x40,
};

enum { WEAPON_CLASS_THROWING = 2, WEAPON_CLASS_AMMO = 3 };
enum { COLLECTABLE_TYPE_PLIERS = 0x22 };
enum { CLUMP_FORCE_VISIBLE = 4 };
enum { LIGHT_ON_MASK = 3 };

static CWeaponCollectableTypeData* TypeOf(const CWeaponCollectable* self)
{
    return (CWeaponCollectableTypeData*)self->typeData;
}

static CPedBodyAnim_t* OwnerBodyAnim(const CWeaponCollectable* self)
{
    return ((CPed*)self->owner)->m_pBodyAnim;
}

static ExecutionBloodFx_t* BloodFx(CWeaponCollectable* self)
{
    return (ExecutionBloodFx_t*)self->bloodFx;
}

static Frame_t* RootFrame(void* clump)
{
    return ((Clump_t*)clump)->rootFrame;
}

// The position row of a matrix.
static Vec4* Position(Matrix* matrix)
{
    return (Vec4*)matrix->m[3];
}

static const Vec4* Position(const Matrix* matrix)
{
    return (const Vec4*)matrix->m[3];
}

// The frame's world matrix, brought up to date first if something above it moved.
static Matrix* UpdatedWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// Takes the item's torch light out of the world when its part of the level is unloaded.
// @fn 0x00527090 void(ecx)
extern "C" void CCollectable_OnStreamOut_00527090(CCollectable* self)
{
    Light_t* light = (Light_t*)self->torchLight;
    if (light) {
        World_t_RemoveLight_005CF530(GetWorld_005C31C0(false), light);
    }
}

// Rebuilds the matrix that places the torch light on the item, and returns it. Null when this
// type of item has no torch light.
// @fn 0x005270B0 eax(ecx)
extern "C" Matrix* CCollectable_GetAttachMatrix_005270B0(CCollectable* self)
{
    CCollectableTypeData* type = (CCollectableTypeData*)self->typeData;
    if (!type->torchLight) {
        return nullptr;
    }
    Matrix_SetRotateAxisAngle_0057E440(self->attachMatrix, &g_AxisX_006B3218, type->torchLightOrien.x);
    Matrix_PreRotate_0057F620(self->attachMatrix, &g_AxisY_006B3228, type->torchLightOrien.y);
    Matrix_PreRotate_0057F620(self->attachMatrix, &g_AxisZ_006B3238, type->torchLightOrien.z);

    const Vec4* offset = (const Vec4*)&type->torchLightPos;
    Matrix* matrix = self->attachMatrix;
    Vec4* position = Position(matrix);
    position->x = offset->x;
    position->y = offset->y;
    position->z = offset->z;
    position->w = offset->w;
    return matrix;
}

// Ends the item's own animation. The model is left at the last frame if the animation was
// playing forwards, or was stopped in its second half; otherwise at the first frame.
// @fn 0x00527140 void(ecx)
extern "C" void CCollectable_StopAnim_00527140(CCollectable* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (!anim) {
        return;
    }
    const CAnimBlendHierarchy_t* hierarchy = (CAnimBlendHierarchy_t*)anim->hierarchy;
    bool atEnd;
    if (0.0001f > __builtin_fabsf(anim->speed)) {
        atEnd = (double)hierarchy->totalTime * 0.5 <= anim->currentTime;
    } else {
        atEnd = anim->speed >= 0.0001f;
    }
    CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, atEnd ? hierarchy->totalTime : 0.0f);
    CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)self->animAssociation, 0.0f, 0);
    CCollectable_UpdateAnimation_00526CA0(self);
    CAnimBlendClumpData_t_UnlinkAll_004CD580(((Clump_t*)self->clump)->extraData);
    QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->animAssociation);
    self->animAssociation = nullptr;
}

// Switches the item's torch beam on.
// @fn 0x005271F0 void(ecx)
extern "C" void CCollectable_EnableLightCone_005271F0(CCollectable* self)
{
    EnableLightCone_005FB9E0(self);
}

// Switches the item's torch beam off.
// @fn 0x00527200 void(ecx)
extern "C" void CCollectable_DisableLightCone_00527200(CCollectable* self)
{
    DisableLightCone_005FBA00(self);
}

// @fn 0x00527210 eax(ecx)
extern "C" int32_t CCollectable_IsLightConeEnabled_00527210(CCollectable* self)
{
    return IsLightConeEnabled_005FBA20(self);
}

// Virtual slot 3, overrides CEntity::RecreateClump: gives the weapon a new model. The model of a
// throwing weapon's shot is renewed too and taken out of the world, unless the player is in one
// of the body states or animations that need it there. The main weapon then gets the new model.
// @fn 0x00527220 void(ecx,s0)
extern "C" void CWeaponCollectable_RecreateClump_00527220(CWeaponCollectable* self, Clump_t* source)
{
    CEntity_RecreateClump_004E4A60(self, source);
    if (CWeapon_GetClass_00603490((CWeapon*)self->primaryShot) == WEAPON_CLASS_THROWING) {
        CPedBodyAnim_t* bodyAnim = g_Player_00789490->m_pBodyAnim;
        const int32_t state = bodyAnim->currentState;
        if (state < 0x31 || state > 0x37) {
            const int32_t anim = bodyAnim->animIds[state];
            if ((anim < 0x7B3 || anim > 0x7B6) && anim != 0x7B9 && anim != 0x7BA) {
                CEntity* shot = (CEntity*)CThrowingWeapon_GetShotEntity_00603780((CThrowingWeapon*)self->primaryShot);
                CallThis<void>(VFUNC(shot, 0x0C), shot, source);

                shot = (CEntity*)CThrowingWeapon_GetShotEntity_00603780((CThrowingWeapon*)self->primaryShot);
                Clump_t* shotClump = (Clump_t*)shot->clump;
                if (shotClump->world) {
                    GetWorld_005C31C0(false);  // the callee ignores it
                    Sub_005CC310(shotClump);
                }
            }
        }
    }
    CallThis<void>(VFUNC(self->primaryShot, 0x10), self->primaryShot, self->clump, 0);
}

// The melee type of the weapon (0 to 4, from its settings), or 5 for anything that is not a
// melee weapon.
// @fn 0x005272E0 eax(ecx)
extern "C" int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self)
{
    CWeapon* weapon = (CWeapon*)self->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1) {
        return ((CMeleeWeaponTypeData*)((CWeapon*)self->primaryShot)->typeData)->meleeClass;
    }
    return 5;
}

// Which set of gun animations the weapon uses; 14 when it is not a gun.
// @fn 0x00527590 eax(ecx)
extern "C" int32_t CWeaponCollectable_GetGunAnimGroup_00527590(CWeaponCollectable* self)
{
    switch (CCollectable_GetType_00526960(self)) {
    case 0x5B:
        return 0;
    case 0x28:
        return 1;
    case 0x29:
        return 2;
    case 0x33:
        return 3;
    case 0x30:
        return 4;
    case 0x2C:
    case 0x2D:
        return 5;
    case 0x82:
        return 6;
    case 0x7F:
        return 7;
    case 0x32:
    case 0x5F:
        return 8;
    case 0x34:
        return 9;
    case 0x2E:
    case 0x2F:
        return 10;
    case 0x31:
        return 11;
    case 0x83:
        return 12;
    case 0x6E:
        return 13;
    default:
        return 14;
    }
}

// Puts the muzzle flash light out at once, if the weapon is held by a ped that is still there.
// @fn 0x00527AE0 void(ecx)
extern "C" void CWeaponCollectable_StopMuzzleLight_00527AE0(CWeaponCollectable* self)
{
    CPed* owner = (CPed*)self->owner;
    if (!owner || (owner->flags & 0x11)) {
        return;
    }
    Light_t* light = (Light_t*)self->muzzleLight;
    if (!light || !(light->flags & LIGHT_ON_MASK)) {
        return;
    }
    self->muzzleFlashTimer = 0.0f;
    light->flags &= ~LIGHT_ON_MASK;
    light = (Light_t*)self->muzzleLight;
    if (light->world) {
        World_t_RemoveLight_005CF530(light->world, light);
    }
}

// @fn 0x00527B20 eax(ecx)
extern "C" int32_t CWeaponCollectable_IsMuzzleLightOn_00527B20(CWeaponCollectable* self)
{
    Light_t* light = (Light_t*)self->muzzleLight;
    return light && (light->flags & LIGHT_ON_MASK);
}

// Attacks with the secondary weapon (the kick). With testOnly it only finds out what would be
// hit, and the current weapon stays as it is.
// @fn 0x00527B40 void(ecx,s0)
extern "C" void CWeaponCollectable_StartSecondaryAttack_00527B40(CWeaponCollectable* self, int32_t testOnly)
{
    if (testOnly) {
        CWeapon_TestFire_006036D0((CWeapon*)self->secondaryShot, 0);
        return;
    }
    void* weapon = self->secondaryShot;
    self->currentShot = weapon;
    CallThis<void>(VFUNC(weapon, 0x08), weapon, 0);
}

// Attacks with the third weapon (tapping a wall with the item).
// @fn 0x00427FD1 void(ecx)
extern "C" void CWeaponCollectable_StartThirdAttack_00427FD1(CWeaponCollectable* self)
{
    void* weapon = self->thirdShot;
    self->currentShot = weapon;
    CallThis<void>(VFUNC(weapon, 0x08), weapon, 0);
}

// True while the secondary weapon is in use and the owner's body animation 0x12 is below 0x468.
// @fn 0x00527BC0 eax(ecx)
extern "C" int32_t CWeaponCollectable_IsSecondaryAnimEarly_00527BC0(CWeaponCollectable* self)
{
    return self->currentShot == self->secondaryShot && self->owner && OwnerBodyAnim(self)->animIds[0x12] <= 0x467;
}

// True while the secondary weapon is in use and the owner's body animation 0x12 is 0x468 or above.
// @fn 0x00527BF0 eax(ecx)
extern "C" int32_t CWeaponCollectable_IsSecondaryAnimLate_00527BF0(CWeaponCollectable* self)
{
    return self->currentShot == self->secondaryShot && self->owner && OwnerBodyAnim(self)->animIds[0x12] > 0x467;
}

// True while the fists are in use and the owner's torso animation 6 is 0x7C.
// @fn 0x00527C20 eax(ecx)
extern "C" int32_t CWeaponCollectable_IsFistsShotAnim7C_00527C20(CWeaponCollectable* self)
{
    return self->currentShot == self->fistsShot && self->owner &&
           ((CPed*)self->owner)->m_pTorsoAnim->stateAnim[6] == 0x7C;
}

// True while the third weapon is in use and the owner is in body state 0x12 with animation
// 0x46D or 0x46E.
// @fn 0x00527C70 eax(ecx)
extern "C" int32_t CWeaponCollectable_IsThirdShotAnim46D_00527C70(CWeaponCollectable* self)
{
    if (!CWeaponCollectable_IsUsingThirdShot_00527C50(self) || !self->owner) {
        return 0;
    }
    CPedBodyAnim_t* bodyAnim = OwnerBodyAnim(self);
    if (bodyAnim->currentState != 0x12) {
        return 0;
    }
    const int32_t anim = bodyAnim->animIds[0x12];
    return anim == 0x46D || anim == 0x46E;
}

// Pliers only: makes the gore model for the execution being done (1 to 3) and notes between
// which times it bleeds. The model of an earlier execution is destroyed.
// @fn 0x00527CB0 void(ecx)
extern "C" void CWeaponCollectable_UpdateExecutionStageClump_00527CB0(CWeaponCollectable* self)
{
    if (CCollectable_GetType_00526960(self) != COLLECTABLE_TYPE_PLIERS) {
        return;
    }
    if (self->stageClump) {
        Clump_t_Destroy_005BC140((Clump_t*)self->stageClump);
        self->stageClump = nullptr;
    }
    const int32_t execution = AT(int32_t, OwnerBodyAnim(self), 0x1CC);
    CWeaponCollectableTypeData* type = TypeOf(self);
    if (!type) {
        return;
    }
    if (execution == 1) {
        self->stageClump = Clump_t_Clone_005BC110((Clump_t*)type->goreEffectExec1Clump);
        self->stageFxStart = type->goreEffectExec1Phase1;
        self->stageFxEnd = type->goreEffectExec1Phase2;
    } else if (execution == 2) {
        self->stageClump = Clump_t_Clone_005BC110((Clump_t*)type->goreEffectExec2Clump);
        self->stageFxStart = type->goreEffectExec2Phase1;
        self->stageFxEnd = type->goreEffectExec2Phase2;
    } else if (execution == 3) {
        self->stageClump = Clump_t_Clone_005BC110((Clump_t*)type->goreEffectExec3Clump);
        self->stageFxStart = type->goreEffectExec3Phase1;
        self->stageFxEnd = type->goreEffectExec3Phase2;
    }
}

// True when the weapon has a bone for this execution stage and its model is swapped.
// @fn 0x00527DC0 eax(ecx,s0)
extern "C" int32_t CWeaponCollectable_IsStageClumpAttached_00527DC0(CWeaponCollectable* self, word_t stage)
{
    return CWeaponCollectable_HasStageClumpBone_00527DA0(self, stage) &&
           (self->collectableFlags & COLLECTABLE_CLUMP_SWAPPED);
}

// Shows the weapon with its special model for this execution stage, if it has one.
// @fn 0x00527DF0 void(ecx,s0)
extern "C" void CWeaponCollectable_SwapInStageClump_00527DF0(CWeaponCollectable* self, int32_t stage)
{
    Clump_t* model = (Clump_t*)TypeOf(self)->executeClumps[stage];
    if (!model) {
        return;
    }
    Clump_t* clump = (Clump_t*)Clump_t_Clone_005BC110(model);
    self->stageClumps[stage] = clump;
    clump->entity = self;
    BuildSkinBoneBoxesThunk_004E39A0(self, (Clump_t*)self->stageClumps[stage], nullptr);
    CCollectable_SwapClump_00527000(self, &self->stageClumps[stage]);
    self->clumpFlags |= CLUMP_FORCE_VISIBLE;
    self->stageIndex = stage;
}

// Gives the weapon its normal model back and destroys the execution model.
// @fn 0x00527E50 void(ecx)
extern "C" void CWeaponCollectable_SwapOutStageClump_00527E50(CWeaponCollectable* self)
{
    if (self->stageIndex < 0) {
        return;
    }
    CCollectable_SwapClump_00527000(self, &self->stageClumps[self->stageIndex]);
    Clump_t_Destroy_005BC140((Clump_t*)self->stageClumps[self->stageIndex]);
    self->stageClumps[self->stageIndex] = nullptr;
    self->clumpFlags &= ~CLUMP_FORCE_VISIBLE;
    self->stageIndex = -1;
}

// When this part of the level is unloaded: takes the weapons (all but the fists) off the active
// list, which also makes them forget their owner, and the lights out of the world.
// @fn 0x00527FA0 void(ecx)
extern "C" void CWeaponCollectable_OnStreamOut_00527FA0(CWeaponCollectable* self)
{
    CCollectable_OnStreamOut_00527090(self);
    if (self->primaryShot) {
        CallThis<void>(VFUNC(self->primaryShot, 0x20), self->primaryShot);
    }
    if (self->secondaryShot) {
        CallThis<void>(VFUNC(self->secondaryShot, 0x20), self->secondaryShot);
    }
    if (self->thirdShot) {
        CallThis<void>(VFUNC(self->thirdShot, 0x20), self->thirdShot);
    }
    Light_t* light = (Light_t*)self->muzzleLight;
    if (light && light->world) {
        World_t_RemoveLight_005CF530(light->world, light);
    }
}

// Reads the entity's settings; a gun placed in the level starts with 18 rounds.
// @fn 0x00528010 void(ecx,s0)
extern "C" void CWeaponCollectable_LoadSettings_00528010(CWeaponCollectable* self, word_t settings)
{
    CEntity_LoadSettings_004E1A70(self, settings);
    CWeapon* weapon = (CWeapon*)self->primaryShot;
    if (weapon && CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO) {
        CAmmoWeapon_SetTotalAmmo_006037C0((CWeapon*)self->primaryShot, 18);
    }
}

// Draws the weapon with its torch model, muzzle flash and execution blood. Weapons nobody holds
// are not drawn while the player is executing someone.
// @fn 0x00528060 void(ecx)
extern "C" void CWeaponCollectable_Render_00528060(CWeaponCollectable* self)
{
    if (!self->owner && g_Player_00789490 && CPlayer_IsExecuting_005981B0(g_Player_00789490)) {
        return;
    }
    if (self->clumpA) {
        Clump_t_ShowAllAtomics_005BBFA0((Clump_t*)self->clumpA);
        Clump_t_Render_005BC0F0((Clump_t*)self->clumpA, 1, 0);
    }
    if (self->muzzleClump && self->muzzleFlashTimer > 0.0f) {
        Clump_t_ShowAllAtomics_005BBFA0((Clump_t*)self->muzzleClump);
        Clump_t_Render_005BC0F0((Clump_t*)self->muzzleClump, 1, 0);
    }
    CCollectable_Render_00526FD0(self);

    ExecutionBloodFx_t* blood = BloodFx(self);
    if (blood->active && blood->emitter) {
        CDebris_t_Render_005ED940(blood->emitter);
    }
}

// Virtual slot 35 (start an attack) of a plain item: only shows or hides it in the hand.
// @fn 0x00528410 eax(ecx,s0,s1,s2)
extern "C" word_t CCollectable_ForwardToSlot33_00528410(CCollectable* self, word_t a1, word_t /*a2*/, word_t /*a3*/)
{
    return CallThis<word_t>(VFUNC(self, 0x84), self, a1);
}

// Virtual slot 36 (stop the attack) of a plain item.
// @fn 0x00528430 eax(ecx)
extern "C" int32_t CCollectable_ForwardToSlot34_00528430(CCollectable* self)
{
    CallThis<void>(VFUNC(self, 0x88), self);
    return 1;
}

// Places the item in the world. If that is within 3 metres of the player, the player's list of
// nearby entities gets it straight away.
// @fn 0x005287A0 void(ecx,s0)
extern "C" void CCollectable_Spawn_005287A0(CCollectable* self, const Matrix* matrix)
{
    CEntity_PlaceInWorld_004E8350(self, matrix);
    if (g_Player_00789490) {
        Vec4 toItem = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toItem, Position(matrix), Position(&RootFrame(g_Player_00789490->clump)->local));
        toItem.w = 0.0f;
        if (Vec3_Length_0060DA40(&toItem) <= 3.0f) {
            CPedSpace_AddNearbyEntity_004A5E80(AT(void*, g_Player_00789490, 0xF58), self);  // CAutoPed::pedSpace
        }
    }
    self->collectableFlags |= COLLECTABLE_PLACED;
}

// True when the weapon is within 8 metres of the camera.
// @fn 0x00529470 al(ecx)
extern "C" bool CWeaponCollectable_IsNearCamera_00529470(CWeaponCollectable* self)
{
    const Vec4 camera = *Position(UpdatedWorldMatrix((Frame_t*)g_Camera_00789488->frame));
    Vec4 toItem = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toItem, Position(&RootFrame(self->clump)->local), &camera);
    return !(Vec3_LengthSquared_0060DA30(&toItem) > 64.0f);
}

// Places the weapon in the world; a gun gets the ammunition of a dropped one.
// @fn 0x0052A3F0 void(ecx,s0)
extern "C" void CWeaponCollectable_Spawn_0052A3F0(CWeaponCollectable* self, const Matrix* matrix)
{
    CCollectable_Spawn_005287A0(self, matrix);
    CWeapon* weapon = (CWeapon*)self->primaryShot;
    if (weapon && CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO) {
        weapon = (CWeapon*)self->primaryShot;
        CAmmoWeapon_SetTotalAmmo_006037C0(weapon, ((CAmmoWeaponTypeData*)weapon->typeData)->droppedAmmo);
    }
}

// Moves the weapon with whatever it is attached to, and the muzzle flash model with the weapon.
// @fn 0x0052A430 void(ecx,s0)
extern "C" void CWeaponCollectable_UpdateAttachments_0052A430(CWeaponCollectable* self, word_t a1)
{
    CEntity_UpdateAttachment_004E39C0(self, a1);
    if (!self->muzzleClump) {
        return;
    }
    Vec4* flashPosition = Position(&RootFrame(self->muzzleClump)->local);

    const Matrix* world = UpdatedWorldMatrix(RootFrame(self->clump));
    Matrix_t_operatorAssign_004ADEE0(&RootFrame(self->muzzleClump)->local, world);

    world = UpdatedWorldMatrix(RootFrame(self->clump));
    Vec3_RotateBy_00580390(flashPosition, (const Vec4*)&TypeOf(self)->flashPos, world);

    world = UpdatedWorldMatrix(RootFrame(self->clump));
    Vec3_Add_0060D800(flashPosition, flashPosition, Position(world));

    Frame_t_MarkDirty_005C0820(RootFrame(self->muzzleClump));
}

// Pliers only: runs the blood effect between the start and end time of the current execution,
// and keeps it at its bone.
// @fn 0x0052A7B0 void(ecx)
extern "C" void CWeaponCollectable_UpdateExecutionBloodFx_0052A7B0(CWeaponCollectable* self)
{
    if (CCollectable_GetType_00526960(self) != COLLECTABLE_TYPE_PLIERS) {
        return;
    }
    float time;
    if (!GetTimeSince_00599F20(&time) || self->stageFxEnd < time) {
        ExecutionBloodFx_t_Stop_00524170(BloodFx(self));
    } else if (self->stageFxStart < time && self->stageBone) {
        void* clump = self->stageClump;
        const Matrix* matrix = GetSyncedMatrix_0044FB40((Frame_t*)self->stageBone);
        ExecutionBloodFx_t_Start_005241A0(BloodFx(self), self, matrix, clump);
    }
    Frame_t* bone = (Frame_t*)self->stageBone;
    if (bone) {
        ExecutionBloodFx_t_Update_005240F0(BloodFx(self), UpdatedWorldMatrix(bone));
    }
}

// Virtual slot 36.
// @fn 0x0052B080 eax(ecx)
extern "C" int32_t CWeaponCollectable_StopAttack_0052B080(CWeaponCollectable* self)
{
    return CWeaponCollectable_StartAttack_00528E80(self, 0);
}

// Throws out the empty shells, once per shot or reload, if the camera is near enough to see it.
// A count of 0 or less means the number in the weapon's settings.
// @fn 0x0052B2C0 void(ecx,s0)
extern "C" void CWeaponCollectable_EjectShellsOnce_0052B2C0(CWeaponCollectable* self, int32_t count)
{
    if (self->collectableFlags & COLLECTABLE_SHELLS_EJECTED) {
        return;
    }
    CWeaponCollectableTypeData* type = TypeOf(self);
    if (CWeaponCollectable_IsNearCamera_00529470(self)) {
        if (count <= 0) {
            count = type->shellNumber;
        }
        for (int32_t i = 0; i < count; i++) {
            CWeaponCollectable_EjectShell_00529510(self, i);
        }
    }
    self->collectableFlags |= COLLECTABLE_SHELLS_EJECTED;
}

// @fn 0x0052B400 eax(ecx,s0:b)
extern "C" CCollectable* CCollectable_ScalarDeletingDtor_0052B400(CCollectable* self, uint8_t deleteFlags)
{
    CCollectable_Destructor_0052A860(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0052B420 eax(ecx,s0:b)
extern "C" CWeaponCollectable* CWeaponCollectable_ScalarDeletingDtor_0052B420(CWeaponCollectable* self, uint8_t deleteFlags)
{
    CWeaponCollectable_Destructor_0052B090(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destructor. The shot forgets this entity first.
// @fn 0x0052FB40 void(ecx)
extern "C" void CShotEntity_Destructor_0052FB40(CShotEntity* self)
{
    CProjectileShot* shot = (CProjectileShot*)self->shot;
    self->vtable = (void**)vt_CShotEntity_0065BC2C;
    if (shot) {
        shot->shotEntity = nullptr;
    }
    CEntity_Destructor_004E79A0(self);
}

// Places the shot in the world with a random spin.
// @fn 0x0052FB60 void(ecx,s0)
extern "C" void CShotEntity_Spawn_0052FB60(CShotEntity* self, const Matrix* matrix)
{
    self->restFrames = 0;
    AT(int32_t, self, 0x1DC) = 0;
    const float x = RandomFloatInRange_0057DC70(-5.0f, 5.0f);
    const float y = RandomFloatInRange_0057DC70(-5.0f, 5.0f);
    const float z = RandomFloatInRange_0057DC70(-5.0f, 5.0f);
    self->spin[0] = x;
    self->spin[1] = y;
    self->spin[2] = z;
    self->spin[3] = 0.0f;
    CEntity_PlaceInWorld_004E8350(self, matrix);
}

// Virtual slot 22, overrides CEntity::Kill: ends the shot and passes the kill on to the
// item that was thrown.
// @fn 0x0052FC10 void(ecx,s0)
extern "C" void CShotEntity_Die_0052FC10(CShotEntity* self, word_t a1)
{
    if (self->flags & 0x2000000) {
        return;
    }
    CProjectileShot* shot = (CProjectileShot*)self->shot;
    void* thrownItem = shot->hitEntity;  // read first: ending the shot may clear it
    CallThis<void>(VFUNC(shot, 0x0C), shot, 1);
    CallThis<void>(VFUNC(thrownItem, 0x58), thrownItem, a1);
}

// The number of a melee weapon class from its name in the settings, 5 if it is unknown.
// @fn 0x00570140 eax(s0)
extern "C" int32_t PlayerConfig_t_ParseWeaponClass_00570140(const char* name)
{
    for (int32_t i = 0; i < 5; i++) {
        if (_stricmp(name, g_WeaponClassNames_006B1E18[i]) == 0) {
            return i;
        }
    }
    return 5;
}

// How long after the start of a melee attack it can hit, for a weapon class and a step of the
// combo. Odd steps are the quick attacks, even steps the hard ones; 0 for any other step.
// @fn 0x00570640 st0(ecx,s0,s1)
extern "C" float PlayerConfig_t_GetCollisionDelay_00570640(PlayerConfig_t* self, int32_t weaponClass, int32_t comboStep)
{
    uint8_t* config = (uint8_t*)self + 8 + weaponClass * 0xC0;  // WeaponClassConfig_t
    const float* quick = &AT(float, config, 0x70);
    const float* hard = &AT(float, config, 0x80);
    switch (comboStep) {
    case 1:
        return quick[0];
    case 2:
        return hard[0];
    case 3:
        return quick[1];
    case 4:
        return hard[1];
    case 5:
        return quick[2];
    case 6:
        return hard[2];
    default:
        return 0.0f;
    }
}
