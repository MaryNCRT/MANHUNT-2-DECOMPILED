// CShot: starting a shot, tracing it against the world and the peds, and the throwing of objects.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CProjectileShotTypeData.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CThrowable.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"

extern "C" {
extern CPlayer* g_Player_00789490;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int16_t g_MaterialTypes_0077E918[];              // material id to material type
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type
extern int32_t g_IncludeClass100001_00704F64;
extern PtrList_t g_ActiveShots_00797F88;
extern FxManager_t g_FxManager_0076BF38;

// How far to the side of the shooter (Yaw) and above or below him (Pitch) a close combat shot
// reaches, in degrees either way: general, for shot classes 2 and 3, for a ped, for a moving object.
extern float g_MeleeArcYaw_006D9A6C;
extern float g_MeleeArcPitch_006D9A70;
extern float g_MeleeArcYawClass2_006D9A74;
extern float g_MeleeArcPitchClass2_006D9A78;
extern float g_MeleeArcYawClass3_006D9A7C;
extern float g_MeleeArcPitchClass3_006D9A80;
extern float g_MeleeArcYawPhysics_006D9A84;
extern float g_MeleeArcPitchPhysics_006D9A88;
extern float g_MeleeArcYawPed_0076E9E0;
extern float g_MeleeArcPitchPed_0076E9E4;

extern float g_ExitHoleReach_006D9A8C;      // a wall further than this behind the victim gets no exit mark (?)
extern float g_HeadExplodeRange_006991C0;   // further away a hit on the head counts for the body

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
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
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const void* other);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004945B0 eax(ecx,s0)
ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(void* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004D6680 eax(ecx,s0,s1)
int32_t ColLine_t_FindClosestHitDefault_004D6680(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D59C0 eax(ecx)
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
// @abi 0x004D5C20 eax(ecx,s0,s1,s2,s3)
int32_t ColLine_t_HitEntitiesAll_004D5C20(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                          int32_t boundsOnly);
// @abi 0x004D4820 eax(ecx,s0,s1,s2)
int32_t ColLine_t_HitSphereListClosest_004D4820(ColLine_t* self, ColSphereList_t* spheres, ColResult_t* result,
                                                float* distance);
// @abi 0x004DE150 eax(ecx)
int32_t ColSphere_t_FindWorldHits_004DE150(ColSphere_t* self);
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x004DD940 eax(ecx,s0,s1,s2)
int32_t ColSphere_t_HitSphereList_004DD940(ColSphere_t* self, ColSphereList_t* spheres, ColResult_t* result,
                                           float* distance);
// @abi 0x004D85C0 eax(s0,s1,s2,s3)
int32_t Sphere_HitSphere_004D85C0(ColSphere_t* sphere, ColSphere_t* other, ColResult_t* result, float* distance);

// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F9C30 eax(ecx,s0,s1,s2,s3)
int32_t CPed_TestHitZones_004F9C30(CPed* self, int32_t shapeKind, const void* shape, int32_t* hitBone,
                                   int32_t useAimSpread);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x005A6400 void(ecx,s0)
void CPlayer_GetThrowVelocity_005A6400(CPlayer* self, Vec4* velocity);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);

// @abi 0x00492C30 eax(ecx)
int32_t CPedTorsoAnim_t_StartReady_00492C30(CPedTorsoAnim_t* self);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
// @abi 0x004927A0 eax(ecx)
int32_t CPedTorsoAnim_t_StartHoldObstruct_004927A0(CPedTorsoAnim_t* self);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x00402100 eax(ecx)
int32_t CPedTorsoAnim_t_IsBlocking_00402100(CPedTorsoAnim_t* self);
// @abi 0x004935A0 eax(ecx)
int32_t CPedTorsoAnim_t_StartBlock_004935A0(CPedTorsoAnim_t* self);
// @abi 0x004488A0 eax(ecx)
int32_t CPedTorsoAnim_t_StartThrow_004488A0(CPedTorsoAnim_t* self);
// @abi 0x004F7990 eax(ecx)
int32_t CPedTorsoAnim_t_IsFireCharging_004F7990(CPedTorsoAnim_t* self);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x00402540 eax(ecx)
int32_t CPedTorsoAnim_t_IsAiming_00402540(CPedTorsoAnim_t* self);
// @abi 0x00491AD0 eax(ecx)
int32_t CPedTorsoAnim_t_StartAim_00491AD0(CPedTorsoAnim_t* self);
// @abi 0x00404400 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartFireCharge_00404400(CPedTorsoAnim_t* self, int32_t anim);
// @abi 0x005FE3D0 eax(ecx)
int32_t CPedTorsoAnim_t_IsPlayingAnim7C91A6_005FE3D0(CPedTorsoAnim_t* self);

// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, CAnimBlendHierarchy_t* hierarchy,
                                                      int32_t play);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x005272E0 eax(ecx)
int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self);
// @abi 0x0052A0D0 void(ecx,s0,s1,s2)
void CWeaponCollectable_CreateShotTracerFx_0052A0D0(CWeaponCollectable* self, const Vec4* position,
                                                    const Vec4* direction, CShot* shot);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00603560 void(ecx,s0)
void CWeapon_SetDirection_00603560(CWeapon* self, const void* direction);

// @abi 0x005FE470 void(ecx,s0)
void Sub_005FE470(CShot* self, word_t a1);
// @abi 0x005FE480 eax(ecx,s0)
Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out);
// @abi 0x005FE430 eax(ecx)
int32_t CShot_IsMelee_005FE430(CShot* self);
// @abi 0x005FEBF0 al(ecx,s0,s1)
bool CShot_ProcessWorldHit_005FEBF0(CShot* self, ColResult_t* hit, float holeSize);
// @abi 0x0042B0B6 al(ecx,s0,s1,s2)
bool CShot_ProcessPedHit_0042B0B6(CShot* self, CPed* ped, int32_t boneId, ColLine_t* line);
// @abi 0x00602050 eax(ecx,s0,s1,s2)
int32_t CShot_FindEntitiesHit_00602050(CShot* self, int32_t* hitCount, float range, float* distance);
// @abi 0x005B6E30 void()
void Sub_005B6E30();  // tells the listening objects that a shot is about to be traced
// @abi 0x005B6E90 void()
void Sub_005B6E90();  // and that it is done
// @abi 0x005F0070 void(s0,s1)
void CVermin_t_ShootAlongLine_005F0070(const Vec4* start, const Vec4* end);

// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x0058CB50 void(ecx,s0)
void CRigidBodyPhysics_SetAngularVelocity_0058CB50(CPointMassPhysics* self, const Vec4* angularVelocity);

// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(void* self, const char* other);
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint,
                                                           const void* position, Matrix* parentMatrix, word_t a4);
// @abi 0x0057D410 void(ecx)
void FxSystem_t_CopyParentMatrix_0057D410(FxSystem_t* self);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
}

namespace {

enum : uint32_t {
    kClassPlayer = 0x20F,     // CEntity::classFlags
    kClassCharacter = 0xF,    // all bits set: a living character
    kClassPed = 7,            // all bits set: any ped

    kPedFlagBlock = 0x100000,       // CPed::pedFlags (?): wants to block
    kPedFlagObstructed = 0x1000000, // (?)

    kTypeSmashable = 0x10,    // CTypeData::flags
};

enum : int32_t {
    kShapeLine = 0,  // CShotTypeData::testShape
    kShapeSphere = 1,

    kWeaponClass0 = 0,  // CWeaponTypeData::weaponClass; 0 and 1 are close combat
    kWeaponClass1 = 1,
    kWeaponAmmo = 3,
    kWeaponExploder = 4,

    kHitEntity = 8,  // ColResult_t::hitKind

    kBoneHead = 0x3E9,
    kBoneBody = 0x448,
    kBoneDuckedTarget = 0x447,  // (?)

    kItemCrossbow = 0x83,  // CCollectableTypeData::collectableType
};

// CShotTypeData::shotClass; 1 to 3 are the close combat ones
enum : int32_t {
    kShotClass1 = 1,
    kShotClass2 = 2,
    kShotClass3 = 3,
    kShotClass4 = 4,
    kShotClass5 = 5,
    kShotClass7 = 7,  // throws the weapon itself
};

// CThrowable::state
enum : int32_t {
    kThrowNone = 0,
    kThrowHeld = 1,
    kThrowPressed = 2,
    kThrowReady = 3,
    kThrowAiming = 4,
    kThrowReleased = 5,
};

// What the throwing ped does this frame, kept at +274 of the thrown object.
enum : uint32_t {
    kActionReady = 0,
    kActionHold = 1,
    kActionBlock = 2,
    kActionNone = 3,
    kActionThrow = 4,
    kActionAim = 5,
    kActionCharge = 6,
    kActionReset = 7,  // becomes kActionIdle
    kActionIdle = 8,
};

const float kEpsilon = 1e-5f;

const Matrix& MatrixOf(const void* entity)
{
    return ((Clump_t*)((const CEntity*)entity)->clump)->rootFrame->local;
}

const float* ForwardOf(const void* entity)
{
    return MatrixOf(entity).m[2];
}

const float* PositionOf(const void* entity)
{
    return MatrixOf(entity).m[3];
}

bool IsPed(const CEntity* entity)
{
    return (entity->classFlags & kClassPed) == kClassPed;
}

bool IsCloseCombat(int32_t shotClass)
{
    return shotClass == kShotClass1 || shotClass == kShotClass3 || shotClass == kShotClass2;
}

CEntity* HitEntity(const ColResult_t* hit)
{
    return hit->hitKind == kHitEntity ? hit->entity : nullptr;
}

// Length 1, unless the vector is as good as zero. A NaN is normalised too, as in the original.
void NormaliseUnlessTiny(Vec4* v)
{
    if (!(fabs(v->x) <= kEpsilon) || !(fabs(v->y) <= kEpsilon) || !(fabs(v->z) <= kEpsilon)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

float Clamp1(float value)
{
    if (value < -1.0f) {
        return -1.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

float ToDegrees(double radians)
{
    return (float)(radians * 180.0 / (double)3.1415927f);
}

// A bone of the ped with its world matrix brought up to date.
Frame_t* SyncedBone(CPed* ped, int32_t boneId)
{
    Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, boneId);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    return bone;
}

void SetRadius(ColSphere_t* sphere, float radius)
{
    sphere->radius = radius;
    sphere->radiusSq = radius * radius;
}

// The line from the muzzle in the direction of the shot.
void MakeShotLine(CShot* self, const Vec4* origin, float range, ColLine_t* line)
{
    Vec4 path = {};
    Vec3_Scale_0060D860(&path, self->direction, range);
    Vec4 end = {};
    Vec3_Add_0060D800(&end, origin, &path);
    ColLine_t_ColLine_t_00415CF0(line, origin, &end);
}

// Whether the shot takes notice of what it hit: thin materials only matter to shot class 3.
// The original also checks the address of the table entry for null, which it never is.
bool StopsShot(const CShot* self, ColResult_t* hit)
{
    int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
    return g_MaterialStopsFilteredLine_0066A7F8[g_MaterialTypes_0077E918[material]] != 0 ||
           self->typeData->shotClass == kShotClass3;
}

// Distance from the origin to the point that was hit.
float HitDistance(const ColResult_t* hit, const Vec4* origin)
{
    Vec4 between = {};
    Vec3_Sub_0060D830(&between, hit, origin);
    return Vec3_Length_0060DA40(&between);
}

// Makes the ped that holds the object carry out its action (005B6AC0).
void RunThrowAction(CWeaponCollectable* item)
{
    CPed* ped = (CPed*)item->owner;
    if (!ped) {
        return;
    }
    uint32_t& action = AT(uint32_t, item, 0x274);
    if (action == kActionReset) {
        action = kActionIdle;
    }

    switch (action) {
    case kActionReady:
        CPedTorsoAnim_t_StartReady_00492C30(ped->m_pTorsoAnim);
        CPedTorsoAnim_t_AdvanceState_004930C0(ped->m_pTorsoAnim, 0);
        break;

    case kActionHold:
    case kActionIdle:
        if (ped->pedFlags & kPedFlagObstructed) {
            CPedTorsoAnim_t_StartHoldObstruct_004927A0(ped->m_pTorsoAnim);
        } else {
            CPedTorsoAnim_t_RequestDefault_0041F300(ped->m_pTorsoAnim, 0);
        }
        CPedTorsoAnim_t_AdvanceState_004930C0(ped->m_pTorsoAnim, 0);
        break;

    case kActionBlock:
        if (ped->classFlags == kClassPlayer) {
            CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
            if (!CPedTorsoAnim_t_IsBlocking_00402100(torso)) {
                CPedTorsoAnim_t_StartBlock_004935A0(torso);
            }
        }
        break;

    case kActionThrow: {
        void* weapon = item->primaryShot;
        if ((item->attackMode == 1 && CallThis<int32_t>(VFUNC(weapon, 0x24), weapon)) ||
            (item->attackMode == 2 &&
             CallThis<int32_t>(VFUNC(item->primaryShot, 0x28), item->primaryShot))) {
            if (ped->m_pTorsoAnim->m_state != 3) {
                CPedTorsoAnim_t_StartThrow_004488A0(ped->m_pTorsoAnim);
                CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
                if (CPedTorsoAnim_t_IsFireCharging_004F7990(torso)) {
                    CPedTorsoAnim_t_ForceStateChange_00493740(torso, 0);
                } else {
                    CPedTorsoAnim_t_AdvanceState_004930C0(torso, 0);
                }
            }
        } else {
            CCollectableResponder* responder = AT(CCollectableResponder*, item, 0x278);
            CallThis<void>(VFUNC(responder, 0x10), responder, (void*)nullptr);
        }
        CCollectable_PlayAnim_00528B90(item, AT(CAnimBlendHierarchy_t*, item, 0x1F0), 1);
        break;
    }

    case kActionAim: {
        CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
        if (!CPedTorsoAnim_t_IsAiming_00402540(torso)) {
            CPedTorsoAnim_t_StartAim_00491AD0(torso);
            CPedTorsoAnim_t_AdvanceState_004930C0(ped->m_pTorsoAnim, 0);
        }
        break;
    }

    case kActionCharge: {
        int32_t anim;
        if (ped->pedState != 8 && CPedBodyAnim_t_IsMoving_00420320(ped->m_pBodyAnim)) {
            anim = 0x63;
        } else if ((uint8_t)CPed_IsCrouching_004F8D70(ped)) {
            anim = 0x64;
        } else {
            anim = 0x62;
        }
        CPedTorsoAnim_t_StartFireCharge_00404400(ped->m_pTorsoAnim, anim);
        CPedTorsoAnim_t_AdvanceState_004930C0(ped->m_pTorsoAnim, 0);
        break;
    }

    default:
        break;
    }
}

}  // namespace

// Turns the state of the throw into what the ped's torso does (vtable slot 0x24 of the responder).
// @fn 0x005B66B0 void(ecx)
extern "C" void CThrowable_Process_005B66B0(CThrowable* self)
{
    CWeaponCollectable* item = (CWeaponCollectable*)self->owner;
    const CPed* ped = (const CPed*)item->owner;
    uint32_t action;

    switch (self->state) {
    case kThrowNone:
    case kThrowHeld:
        if (ped && ped->classFlags == kClassPlayer && (ped->pedFlags & kPedFlagBlock)) {
            action = kActionBlock;
        } else {
            action = self->state == kThrowNone ? kActionIdle : kActionAim;
        }
        break;
    case kThrowPressed:
        if (ped->inputs[7] == 0 && ped->inputs[8] == 0) {
            self->state = kThrowReady;
            return;
        }
        action = kActionCharge;
        break;
    case kThrowReady:
        action = kActionThrow;
        break;
    case kThrowReleased:
        action = kActionNone;
        break;
    default:
        return;
    }

    AT(uint32_t, item, 0x274) = action;
    RunThrowAction(item);
}

// Whether the point lies inside the arc the close combat shot sweeps in front of the shooter and,
// when an entity is given, whether nothing stands between the two. Wears out a close combat weapon
// that passes. The entity may be null.
// @fn 0x004013B6 eax(ecx,s0,s1)
extern "C" int32_t CShot_IsPedInMeleeArc_004013B6(CShot* self, const Vec4* point, CEntity* entity)
{
    const double tiny = 0.0001f;

    Vec4 origin;
    CShot_GetOrigin_005FE480(self, &origin);
    Vec4 delta = {};
    Vec3_Sub_0060D830(&delta, point, &origin);

    float maxYaw;
    float maxPitch;
    int32_t shotClass = self->typeData->shotClass;
    if (shotClass == kShotClass2) {
        maxYaw = g_MeleeArcYawClass2_006D9A74;
        maxPitch = g_MeleeArcPitchClass2_006D9A78;
        if (fabs(delta.x) < tiny && fabs(delta.z) < tiny) {
            return 1;  // straight above or below
        }
    } else if (shotClass == kShotClass3) {
        maxYaw = g_MeleeArcYawClass3_006D9A7C;
        maxPitch = g_MeleeArcPitchClass3_006D9A80;
    } else if (entity && IsPed(entity)) {
        maxYaw = g_MeleeArcYawPed_0076E9E0;
        maxPitch = g_MeleeArcPitchPed_0076E9E4;
    } else if (entity && entity->physics) {
        maxYaw = g_MeleeArcYawPhysics_006D9A84;
        maxPitch = g_MeleeArcPitchPhysics_006D9A88;
    } else {
        maxYaw = g_MeleeArcYaw_006D9A6C;
        maxPitch = g_MeleeArcPitch_006D9A70;
    }

    if (Vec3_Length_0060DA40(&delta) > tiny) {
        NormaliseUnlessTiny(&delta);
        delta.y = Clamp1(delta.y);

        // up and down
        float cosine = (float)sqrt((float)(1.0 - (double)delta.y * delta.y));
        float radians = (float)atan2(delta.y, cosine);
        float pitch = (float)fabs(ToDegrees(radians));
        if (maxPitch < pitch) {
            return 0;
        }

        // left and right
        delta.y = 0.0f;
        if (Vec3_LengthSquared_0060DA30(&delta) < 0.01f) {
            return 0;
        }
        Vec3Normalise_0041A840(&delta);
        float dot = Clamp1(Vec3_Dot_0060D8E0(&delta, ForwardOf(self->weapon->ped)));
        float yaw = (float)fabs(ToDegrees(ACos_004226E0(dot)));
        if (maxYaw < yaw) {
            return 0;
        }

        // anything in between?
        if (entity && self->typeData->shotClass != kShotClass2 && self->typeData->shotClass != kShotClass3) {
            ColLine_t line;
            ColLine_t_ColLine_t_00415CF0(&line, &origin, point);
            MarkIgnoreEntity_004D1040(self->weapon->ped);
            ColResult_t result;
            ColResult_t_Constructor_004DEB10(&result);
            float distance = 3.4028234663852886e+38f;
            if (ColLine_t_FindClosestHitDefault_004D6680(&line, &result, &distance)) {
                if (result.hitKind != kHitEntity) {
                    PopIgnoreEntity_004D1030();
                    return 0;
                }
                // Someone lying in the way does not count, and does not wear out the weapon.
                CEntity* hit = result.entity;
                if ((hit->classFlags & kClassCharacter) == kClassCharacter &&
                    CPedBodyAnim_t_IsFallenOrDying_00427261(((CPed*)hit)->m_pBodyAnim)) {
                    PopIgnoreEntity_004D1030();
                    return 1;
                }
                // Weapons of melee type 2 (what the function returns for them) also go through another ped.
                CWeaponCollectable* item = (CWeaponCollectable*)self->weapon->collectable;
                bool throughPeds = item && CWeaponCollectable_GetAmmoCategory_005272E0(item) == 2;
                CEntity* inTheWay = HitEntity(&result);
                if (inTheWay != entity && !(throughPeds && IsPed(inTheWay))) {
                    PopIgnoreEntity_004D1030();
                    return 0;
                }
            }
            PopIgnoreEntity_004D1030();
        }
    }

    CWeapon* weapon = self->weapon;
    if (CWeapon_GetClass_00603490(weapon) == kWeaponClass0 || CWeapon_GetClass_00603490(weapon) == kWeaponClass1) {
        weapon = self->weapon;
        CPed* shooter = (CPed*)weapon->ped;
        bool noWear = shooter && shooter->classFlags == kClassPlayer &&
                      CPedTorsoAnim_t_IsPlayingAnim7C91A6_005FE3D0(shooter->m_pTorsoAnim);
        int32_t& usesLeft = AT(int32_t, weapon, 0x70);
        if (!noWear && usesLeft > 0) {
            usesLeft -= 1;
        }
    }
    return 1;
}

// Finds what the shot hits of the level itself (despite the name), along a line or in a sphere.
// The hit goes to *result and its distance to *distance; both stay as they are when there is none.
// Returns whether *result holds a hit.
// @fn 0x00600280 eax(ecx,s0,s1,s2)
extern "C" int32_t CShot_FindPedHit_00600280(CShot* self, ColResult_t* result, float range, float* distance)
{
    Vec4 origin;
    CShot_GetOrigin_005FE480(self, &origin);

    int32_t testShape = self->typeData->testShape;
    if (testShape == kShapeLine) {
        ColLine_t line;
        MakeShotLine(self, &origin, range, &line);
        ClearQueryResults_004DD7B0();
        if (ColLine_t_HitWorldAll_004D59C0(&line)) {
            SortQueryResults_004DD7E0();
            for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
                if (StopsShot(self, g_QueryResults_00705268[i])) {
                    CopyStruct54_004945B0(result, g_QueryResults_00705268[i]);
                    *distance = (float)sqrt(result->distance);
                    break;
                }
            }
        }
    } else if (testShape == kShapeSphere) {
        SearchSphere_t sphere;
        SearchSphere_t_Constructor_0043EA00(&sphere, &origin, range);
        if (ColSphere_t_FindWorldHits_004DE150((ColSphere_t*)&sphere)) {
            for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
                int32_t shotClass = self->typeData->shotClass;
                if ((shotClass == kShotClass1 || shotClass == kShotClass2) &&
                    !CShot_IsPedInMeleeArc_004013B6(self, (const Vec4*)g_QueryResults_00705268[i], nullptr)) {
                    continue;
                }
                CopyStruct54_004945B0(result, g_QueryResults_00705268[i]);
                *distance = HitDistance(result, &origin);
                break;
            }
        }
    }
    return result->hitShape != nullptr;
}

// Finds what the shot hits among the entities that are not peds. A bullet goes through things that
// can be smashed (they are dealt with here) up to the first that stops it; a close combat shot takes
// the one straightest ahead. Results as for the function above.
// @fn 0x006004E0 eax(ecx,s0,s1,s2)
extern "C" int32_t CShot_FindWorldHit_006004E0(CShot* self, ColResult_t* result, float range, float* distance)
{
    Vec4 origin;
    CShot_GetOrigin_005FE480(self, &origin);
    ClearQueryResults_004DD7B0();
    if (self->weapon->ped) {
        MarkIgnoreEntity_004D1040(self->weapon->ped);
    }

    int32_t testShape = self->typeData->testShape;
    if (testShape == kShapeLine) {
        ColLine_t line;
        MakeShotLine(self, &origin, range, &line);
        uint32_t skipClasses = 0x7210;
        if (String_t_Equals_005FDA80(&self->weapon->typeData->name, "heligun")) {
            skipClasses = 0x7310;
        }
        ClearQueryResults_004DD7B0();
        ColLine_t_HitEntitiesAll_004D5C20(&line, skipClasses, 1, 1, 0);
        SortQueryResults_004DD7E0();

        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            if (!StopsShot(self, g_QueryResults_00705268[i])) {
                continue;
            }
            ColResult_t* hit = g_QueryResults_00705268[i];
            // only entities are searched, so this is never null
            if (((CTypeData*)HitEntity(hit)->typeData)->flags & kTypeSmashable) {
                CShot_ProcessWorldHit_005FEBF0(self, hit, 0.0f);
                continue;
            }
            CopyStruct54_004945B0(result, hit);
            *distance = (float)sqrt(result->distance);
            break;
        }
    } else if (testShape == kShapeSphere) {
        SearchSphere_t sphere;
        SearchSphere_t_Constructor_0043EA00(&sphere, &origin, range);
        const CPed* shooter = (const CPed*)self->weapon->ped;
        uint32_t skipClasses = 0x7210;
        if (shooter && shooter->m_pTorsoAnim->m_state == 0xB) {
            skipClasses = 0xFFFFFFFE;
        }
        ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)&sphere, skipClasses, 0);

        if (CShot_IsMelee_005FE430(self)) {
            float bestDot = -2.0f;
            Vec4 delta = {};
            for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
                ColResult_t* hit = g_QueryResults_00705268[i];
                if (IsCloseCombat(self->typeData->shotClass) &&
                    !CShot_IsPedInMeleeArc_004013B6(self, (const Vec4*)hit, HitEntity(hit))) {
                    continue;
                }
                Vec3_Sub_0060D830(&delta, hit, &origin);
                if (Vec3IsZero_0041A300(&delta)) {
                    continue;
                }
                Vec3Normalise_0041A840(&delta);
                float dot = Vec3_Dot_0060D8E0(&delta, ForwardOf(self->weapon->ped));
                if (bestDot < dot) {
                    bestDot = dot;
                    CopyStruct54_004945B0(result, hit);
                }
                *distance = HitDistance(result, &origin);
            }
        }
    }

    int32_t found = result->hitShape != nullptr;
    PopIgnoreEntity_004D1030();
    return found;
}

// Tests the shot (shape is its ColLine_t or its sphere) against one ped. Stores the bone that was
// hit and its distance from the muzzle. Bullets are tested against the hit zones and may miss at
// long range; close combat shots only against the ped's collision spheres and the arc, but fallen
// peds are hit by shot class 2 alone, and only when the shooter faces them.
// @fn 0x00421A86 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CShot_TestEntityHit_00421A86(CShot* self, CPed* ped, void* shape, float* distance,
                                                int32_t* boneId)
{
    int32_t hit = 0;
    bool fallen = false;
    if (IsCloseCombat(self->typeData->shotClass) && CPedBodyAnim_t_IsFallenOrDying_00427261(ped->m_pBodyAnim)) {
        if (self->typeData->shotClass != kShotClass2) {
            return 0;
        }
        fallen = true;
    }

    if (CWeapon_GetClass_00603490(self->weapon) != kWeaponAmmo && !fallen) {
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float hitDistance = 3.4028234663852886e+38f;
        const CShotTypeData* type = self->typeData;
        if (type->testShape == kShapeSphere || type->shotClass == kShotClass3) {
            ColSphere_t* sphere = (ColSphere_t*)shape;
            int32_t bodyState = ped->m_pBodyAnim->currentState;
            if (ped->classFlags == kClassPlayer && bodyState >= 0x4C && bodyState <= 0x4E &&
                type->shotClass == kShotClass1) {
                // The player is harder to hit in these states: one small sphere, and a smaller shot.
                Matrix* bone = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(ped, kBoneDuckedTarget));
                SearchSphere_t target;
                SearchSphere_t_Constructor_0043EA00(&target, (const Vec4*)bone->m[3], 0.4f);
                float radius = sphere->radius;
                SetRadius(sphere, (float)(radius * (double)0.4f));
                hit = Sphere_HitSphere_004D85C0(sphere, (ColSphere_t*)&target, &result, &hitDistance);
                SetRadius(sphere, radius);
            } else {
                hit = ColSphere_t_HitSphereList_004DD940(
                    sphere, ((CColData*)ped->collisionObject)->instance->spheres, &result, &hitDistance);
            }
        } else if (type->testShape == kShapeLine) {
            hit = ColLine_t_HitSphereListClosest_004D4820(
                (ColLine_t*)shape, ((CColData*)ped->collisionObject)->instance->spheres, &result, &hitDistance);
        }

        *boneId = kBoneBody;
        if (!hit) {
            return 0;
        }
        if (IsCloseCombat(self->typeData->shotClass)) {
            Frame_t* bone = SyncedBone(ped, kBoneBody);
            hit = CShot_IsPedInMeleeArc_004013B6(self, (const Vec4*)bone->world.m[3], ped);
        }
    } else {
        hit = CPed_TestHitZones_004F9C30(ped, self->typeData->testShape, shape, boneId,
                                         self->weapon->ped == g_Player_00789490);
        if (!hit) {
            return 0;
        }

        if (fallen) {
            const void* shooter = self->weapon->ped;
            if (shooter) {
                Vec4 toPed;
                Vec3Sub_00415CA0(&toPed, PositionOf(ped), PositionOf(shooter));
                if (Vec3_LengthSquared_0060DA30(&toPed) > (double)0.0001f) {
                    Vec3Normalise_0041A840(&toPed);
                    float dot = Vec3_Dot_0060D8E0(&toPed, ForwardOf(self->weapon->ped));
                    if (0.5f > dot) {
                        return 0;
                    }
                }
            }
        } else {
            Vec4 bonePosition = *(const Vec4*)SyncedBone(ped, *boneId)->world.m[3];
            Vec4 buffer;
            const Vec4* origin = CShot_GetOrigin_005FE480(self, &buffer);
            Vec4 between = {};
            Vec3_Sub_0060D830(&between, &bonePosition, origin);
            float range = Vec3_Length_0060DA40(&between);

            const CPed* shooter = (const CPed*)self->weapon->ped;
            const CAmmoWeaponTypeData* weaponType = (const CAmmoWeaponTypeData*)self->weapon->typeData;
            float minRange = weaponType->minFireRange;
            bool byPlayer = shooter && (shooter->classFlags & kClassPlayer) == kClassPlayer;

            // Everyone but the player misses more often the further away the target is. The type calls
            // the last number a hit probability, but it is used as the chance to miss at minRange.
            if (minRange < range && !byPlayer) {
                float maxRange = weaponType->maxFireRange;
                float nearChance = weaponType->maxFireRangeHitProbability;
                double fraction = ((double)range - minRange) / ((double)maxRange - minRange);
                float missChance = (float)(fraction * (1.0 - nearChance) + nearChance);
                float roll = RandomFloatInRange_0057DC70(0.0f, 1.0f);
                if (missChance >= roll) {
                    hit = 0;
                } else if (*boneId == kBoneHead) {
                    *boneId = kBoneBody;
                }
            }

            bool scoped = byPlayer && IsScopeOverlayActive_00598150();
            if (g_HeadExplodeRange_006991C0 < range && *boneId == kBoneHead && !scoped) {
                *boneId = kBoneBody;
            }
        }
    }

    if (!hit) {
        return 0;
    }
    Frame_t* bone = SyncedBone(ped, *boneId);
    Vec4 buffer;
    const Vec4* origin = CShot_GetOrigin_005FE480(self, &buffer);
    Vec4 between = {};
    Vec3_Sub_0060D830(&between, bone->world.m[3], origin);
    *distance = Vec3_Length_0060DA40(&between);
    return 1;
}

// Starts the shot (vtable slot 0x10): the instant classes are fired right away, the others join the
// list of active shots. With muzzleFlash set the flash effect is played too. Returns whether an
// instant shot hit something.
// @fn 0x00600FA0 eax(ecx,s0:b)
extern "C" int32_t CShot_Start_00600FA0(CShot* self, bool muzzleFlash)
{
    int32_t result = 0;
    int32_t shotClass = self->typeData->shotClass;
    if (shotClass == kShotClass4 || shotClass == kShotClass5 || IsCloseCombat(shotClass)) {
        Sub_005FE470(self, 0);
        if (String_t_Equals_005FDA80(&AT(uint8_t, self->typeData, 0x0C), "flareGunShot")) {
            Vec4 origin;
            CShot_GetOrigin_005FE480(self, &origin);
            CWeaponCollectable_CreateShotTracerFx_0052A0D0((CWeaponCollectable*)self->weapon->collectable, &origin,
                                                           (const Vec4*)self->direction, self);
        } else {
            g_IncludeClass100001_00704F64 = 1;
            result = CallThis<int32_t>(VFUNC(self, 0x14), self);  // Fire
            g_IncludeClass100001_00704F64 = 0;
        }
    } else {
        self->timeLeft = self->typeData->aliveTime;
        if (!self->listNode) {
            self->listNode = PtrList_t_PushFront_00556F10(&g_ActiveShots_00797F88, self);
        }
    }

    // The type's flashFxId holds the blueprint of the effect.
    if (!muzzleFlash || !AT(FxSystemBP_t*, self->typeData, 0xB8)) {
        return result;
    }

    CWeapon* weapon = self->weapon;
    CPed* ped = (CPed*)weapon->ped;
    FxSystem_t* flash;
    if (ped) {
        if (!(ped->flags & 0x11)) {
            return result;
        }
        if (ped->classFlags == kClassPlayer &&
            (IsScopeOverlayActive_00598150() || ped->pedState == 5 || IsCrawlingAfterDive_00515260(ped))) {
            return result;
        }
        CWeaponCollectable* item = (CWeaponCollectable*)self->weapon->collectable;
        Vec4 position = AT(Vec4, item->typeData, 0x5AC);  // flashPos
        CallThis<void>(VFUNC(item, 0x50), item, (int32_t)0);
        Matrix* matrix = GetSyncedMatrix_0044FB40(((Clump_t*)item->clump)->rootFrame);
        flash = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(
            &g_FxManager_0076BF38, AT(FxSystemBP_t*, self->typeData, 0xB8), &position, matrix, 0);
        if (!flash) {
            return result;
        }
        FxSystem_t_CopyParentMatrix_0057D410(flash);
    } else {
        Vec4 position = AT(Vec4, weapon, 0x18);  // set for weapons nobody holds
        if (Vec3IsZero_0041A300(&position)) {
            Vec4 buffer;
            position = *CShot_GetOrigin_005FE480(self, &buffer);
        }
        flash = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(
            &g_FxManager_0076BF38, AT(FxSystemBP_t*, self->typeData, 0xB8), &position, nullptr, 0);
    }
    if (flash) {
        FxSystem_t_PlayAndKill2_0057C8C0(flash);
    }
    return result;
}

// Launches the projectile (vtable slot 0x10): places its entity, sets it moving and puts the shot in
// the active list. A shot of class 7 throws the weapon itself, which leaves the ped's hands.
// @fn 0x00602B80 eax(ecx,s0)
extern "C" int32_t CProjectileShot_Start_00602B80(CProjectileShot* self, int32_t /*muzzleFlash*/)
{
    Vec4 velocity = {};
    if (!self->shotEntity) {
        CallThis<void>(VFUNC(self, 0x08), self);  // creates the entity
    }

    CPed* thrower = (CPed*)self->weapon->ped;
    if (thrower && thrower->classFlags == kClassPlayer) {
        CPlayer_GetThrowVelocity_005A6400((CPlayer*)thrower, &velocity);
    } else if (Vec3_LengthSquared_0060DA30(self->launchVelocity) > 0.0f) {
        velocity = *(const Vec4*)self->launchVelocity;
    } else {
        Vec4 typeVelocity = AT(Vec4, self->typeData, 0xBC);  // linearVelocity
        Vec3_RotateBy_00580390(&velocity, &typeVelocity, self->weapon->matrix);
    }

    Vec4 direction = velocity;
    NormaliseUnlessTiny(&direction);
    CWeapon_SetDirection_00603560(self->weapon, &direction);

    // Turned like the weapon. It is put at the ped first, then moved to the weapon.
    Matrix place;
    Matrix_t_operatorAssign_004ADEE0(&place, self->weapon->matrix);
    Vec4 start = *(const Vec4*)place.m[3];
    CWeapon* weapon = self->weapon;
    if (weapon->ped) {
        *(Vec4*)place.m[3] = *(const Vec4*)PositionOf(weapon->ped);
        if (weapon->collectable) {
            start = *(const Vec4*)PositionOf(weapon->collectable);
        }
    }
    CallThis<void>(VFUNC(self->shotEntity, 0x40), self->shotEntity, &place);
    CEntity_SetDynamic_004E60D0((CEntity*)self->shotEntity);
    CallThis<void>(VFUNC(self->shotEntity, 0x3C), self->shotEntity, &start, (int32_t)0);  // SetPosition
    AT(void*, self->shotEntity, 0x1BC) = self->weapon->ped;

    CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)((CEntity*)self->shotEntity)->physics, &velocity);
    CPointMassPhysics* physics = (CPointMassPhysics*)((CEntity*)self->shotEntity)->physics;
    int32_t physicsClass = ((const CPhysicsTypeData*)physics->typeData)->physicsClass;
    if (physicsClass == 1 || physicsClass == 2 || physicsClass == 4 || physicsClass == 5) {  // the ones that turn
        CRigidBodyPhysics_SetAngularVelocity_0058CB50(physics, &AT(Vec4, self->typeData, 0xCC));
    }

    float aliveTime = self->typeData->aliveTime;
    self->timeLeft = aliveTime != 0.0f ? aliveTime : 0.0f;
    if (!self->listNode) {
        self->listNode = PtrList_t_PushFront_00556F10(&g_ActiveShots_00797F88, self);
    }
    self->detached = 0;

    if (self->typeData->shotClass == kShotClass7) {
        self->hitEntity = self->weapon->collectable;
        if (self->weapon->collectable) {
            void* ped = self->weapon->ped;
            if (ped) {
                CallThis<void>(VFUNC(ped, 0x80), ped, self->hitEntity, (int32_t)0);  // lets go of it
            }
            CallThis<void>(VFUNC(self->hitEntity, 0x48), self->hitEntity);
        }
    }
    return 0;
}

// Traces the shot and deals with everything it hits (vtable slot 0x14). Returns whether it hit.
// @fn 0x00602EA0 eax(ecx)
extern "C" int32_t CShot_Fire_00602EA0(CShot* self)
{
    ColResult_t levelHit;
    ColResult_t entityHit;
    ColResult_t meleeHit;
    ColResult_t_Constructor_004DEB10(&levelHit);
    ColResult_t_Constructor_004DEB10(&entityHit);
    ColResult_t_Constructor_004DEB10(&meleeHit);
    int32_t anyHit = 0;
    int32_t pedsHit = 0;
    float pedDistance = 0.0f;  // left unset by the original
    Sub_005B6E30();

    if (CWeapon_GetClass_00603490(self->weapon) == kWeaponAmmo) {
        // Each search shortens the range for the next.
        float range = ((const CAmmoWeaponTypeData*)self->weapon->typeData)->maxFireRange;
        CShot_FindPedHit_00600280(self, &levelHit, range, &range);
        CShot_FindWorldHit_006004E0(self, &entityHit, range, &range);
        anyHit = CShot_FindEntitiesHit_00602050(self, &pedsHit, range, &pedDistance);

        Vec4 buffer;
        Vec4 start = *CShot_GetOrigin_005FE480(self, &buffer);
        Vec4 path = {};
        Vec3_Scale_0060D860(&path, self->direction, 100.0f);
        Vec4 end = {};
        Vec3_Add_0060D800(&end, &start, &path);
        CVermin_t_ShootAlongLine_005F0070(&start, &end);

        // The bullet flies on if it has not hit as many bodies as it can; a bolt stays in the first.
        bool fliesOn = pedsHit <= self->typeData->bodiesHit;
        CCollectable* item = (CCollectable*)self->weapon->collectable;
        bool stuck = item && CCollectable_GetType_00526960(item) == kItemCrossbow && anyHit;
        if (!stuck && fliesOn) {
            if (entityHit.hitShape) {
                anyHit = CShot_ProcessWorldHit_005FEBF0(self, &entityHit, 0.0f);
            } else {
                // The closer the wall is behind the last victim, the larger the third argument.
                float closeness = 0.0f;
                if (pedsHit > 0) {
                    float behind = (float)((double)range - pedDistance);
                    if (!(g_ExitHoleReach_006D9A8C < behind)) {
                        float fraction = (float)((double)behind / g_ExitHoleReach_006D9A8C);
                        closeness = (float)(1.0 - fraction);
                    }
                }
                anyHit = CShot_ProcessWorldHit_005FEBF0(self, &levelHit, closeness);
            }
        }
        Sub_005B6E90();
        return anyHit;
    }

    CWeapon* weapon = self->weapon;
    if (CWeapon_GetClass_00603490(weapon) == kWeaponClass0 || CWeapon_GetClass_00603490(weapon) == kWeaponClass1) {
        *(Vec4*)self->direction = *(const Vec4*)ForwardOf(self->weapon->ped);
        anyHit = CShot_FindEntitiesHit_00602050(self, &pedsHit, self->typeData->size, &pedDistance);
        if (anyHit) {
            anyHit = 1;
        } else {
            const CPed* ped = (const CPed*)self->weapon->ped;
            if (!ped || ped->m_pBodyAnim->currentState != 0x37) {
                if (!CShot_FindWorldHit_006004E0(self, &meleeHit, self->typeData->size, &pedDistance) &&
                    self->typeData->shotClass != kShotClass2) {
                    CShot_FindPedHit_00600280(self, &meleeHit, self->typeData->size, &pedDistance);
                }
                anyHit = CShot_ProcessWorldHit_005FEBF0(self, &meleeHit, 0.0f);
            }
        }
    } else if (CWeapon_GetClass_00603490(self->weapon) == kWeaponExploder) {
        Vec4 origin;
        CShot_GetOrigin_005FE480(self, &origin);
        SearchSphere_t sphere;
        SearchSphere_t_Constructor_0043EA00(&sphere, &origin, self->typeData->size);
        ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)&sphere, 0x3000, 1);
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            ColResult_t* hit = g_QueryResults_00705268[i];
            CEntity* entity = HitEntity(hit);
            if (entity && IsPed(entity)) {
                CShot_ProcessPedHit_0042B0B6(self, (CPed*)entity, kBoneBody, nullptr);
            } else {
                CShot_ProcessWorldHit_005FEBF0(self, hit, 0.0f);
            }
        }
    }
    Sub_005B6E90();
    return anyHit;
}
