// CPed: which animation answers a hit by a shot, and the search for a wall to stand against.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AttackAnimMap_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedHeadTypeData.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

// The animations of one way to fall, one per stage.
struct FallAnims {
    int32_t launch;
    int32_t land;
    int32_t stun;
    int32_t getUp;
    int32_t die;
};
MH2_SIZE(FallAnims, 0x14);

extern "C" {
extern const int32_t g_HitExplosionSwitch_00667520;      // build switch (?), read-only and 0
extern const int32_t g_PlayerMeleeFallSwitch_00667528;   // build switch (?), read-only and 0
extern float g_HeadExplodeRange_006991C0;            // 10
extern float g_WallProbeDistance_006991D0;               // 0.5
extern float g_WallProbeHeight_0069933C;                 // 0.95
extern const Vec4 g_AxisY_006B3228;

// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x004EF440 eax(ecx)
AttackAnimMap_t* CPedTypeData_GetAttackAnimMap_004EF440(CPedTypeData* self);
// @abi 0x00512360 eax(ecx,s0)
int32_t AttackAnimMap_t_FindAttackType_00512360(AttackAnimMap_t* self, int32_t animId);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CE50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0046D780 void(ecx,s0)
void CPedBodyAnim_t_SetStateDie_0046D780(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x004F77E0 eax(ecx)
int32_t CPedBodyAnim_t_IsFacingWallRight_004F77E0(CPedBodyAnim_t* self);
// @abi 0x00421A60 eax(ecx)
int32_t CPed_IsImmuneToTranq_00421A60(CPed* self);
// @abi 0x00512CF0 eax(s0,s1)
FallAnims* GetMeleeFallAnims_00512CF0(FallAnims* out, int32_t variant);
// @abi 0x00512CA0 eax(s0,s1)
FallAnims* GetGunFallAnims_00512CA0(FallAnims* out, int32_t variant);
// @abi 0x00512970 al(s0)
bool IsOtherFallLaunch_00512970(const FallAnims* fallAnims);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004F6630 void(ecx)
void CCharacter_ReleaseGraphLink_004F6630(CCharacter* self);
// @abi 0x00533720 void(ecx)
void CUseable_ReleaseUser_00533720(CUseable* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005FE480 eax(ecx,s0)
Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);

// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004FB210 eax(ecx,s0,s1,s2,s3,s4:b)
int32_t CPed_LineTestBlocked_004FB210(CPed* self, const Vec4* start, const Vec4* end, ColResult_t* result,
                                      int32_t sightOnly, bool filterByMaterial);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);

// These work on x, y and z only.
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);

// These also clear out->w, and return out.
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
}

enum : uint32_t {
    // CEntity::classFlags
    kClassAutoPed = 0x1F,
    kClassPlayer = 0x20F,

    // CPed::pedFlags, set while an attempt to take cover fails: no wall behind that end of the ped
    kPedNoWallRight = 0x10000,  // the end along the matrix' first row
    kPedNoWallLeft = 0x20000,
};

enum : int32_t {
    kWeaponThrown = 2,
    kWeaponExploder = 4,

    kShotClass1 = 1,
    kShotClass2 = 2,
    kShotClass3 = 3,  // (?) falls like a melee hit
    kShotClass4 = 4,
    kShotClass6 = 6,

    kCollectableFlareGun = 0x7F,
    kAttackTypeHeavy = 4,  // (?)

    kBoneHead = 0x3E9,
    kBoneNeck = 0x410,  // (?)

    // CPedBodyAnim_t states
    kBodyDie = 0x0E,
    kBodyClimbFirst = 0x16,
    kBodyClimbLast = 0x1A,
    kBodyFallLaunch = 0x27,
    kBodyFallLand = 0x2A,
    kBodyFallStun = 0x2B,
    kBodyFallDamage = 0x2C,
    kBodyFallDie = 0x2D,
    kBodyFallGetUp = 0x2F,
    kBodyWallFirst = 0x31,
    kBodyWallFire = 0x37,

    // Body animations, named as in the game's own table (689E78). FWD and BKW: falls forwards, backwards.
    BAT_DIE_FWD = 0x372,
    BAT_DIE_FIREARM_LEG_LEFT = 0x376,
    BAT_DIE_FIREARM_LEG_RIGHT = 0x377,
    BAT_DIE_FIREARM_TORSO_FWD = 0x378,
    BAT_DIE_FIREARM_TORSO_BKW = 0x379,
    BAT_DIE_FIREARM_HEAD_FWD = 0x37A,
    BAT_DIE_FIREARM_HEAD_BKW = 0x37B,
    BAT_DIE_EXPLODE_FWD = 0x37C,
    BAT_DIE_EXPLODE_BKW = 0x37D,
    BAT_FLARE_GUN_DIE = 0x45A,
    BAT_FALL_LAUNCH_EXPLODE_FWD = 0x564,
    BAT_FALL_LAUNCH_EXPLODE_BKW = 0x565,
    BAT_FALL_LAUNCH_LADDER = 0x574,
    BAT_FALL_LAUNCH_KNOCKOVER_FWD = 0x578,
    BAT_FALL_LAUNCH_KNOCKOVER_BKW = 0x579,
    HIT_BACK_KNOCKDOWN_LAUNCH = 0x57D,
    HIT_FRONT_KNOCKOUT_LAUNCH = 0x57E,
    HIT_BACK_KNOCKOUT_LAUNCH = 0x581,
    BAT_FALL_LAND_EXPLODE_FWD = 0x58C,
    BAT_FALL_LAND_EXPLODE_BKW = 0x58D,
    BAT_FALL_LAND_LADDER = 0x5A1,
    BAT_FALL_LAND_KNOCKOVER_FWD = 0x5A5,
    BAT_FALL_LAND_KNOCKOVER_BKW = 0x5A6,
    HIT_BACK_KNOCKDOWN_LAND = 0x5AA,
    HIT_FRONT_KNOCKOUT_LAND = 0x5AB,
    HIT_BACK_KNOCKOUT_LAND = 0x5AE,
    BAT_FALL_LAND_DIE_EXPLODE = 0x5AF,  // BAT_FALL_DIE_EXPLODE in the table, as is 690
    BAT_FALL_STUN_MELEE_FWD = 0x5B2,
    BAT_FALL_STUN_MELEE_BKW = 0x5B3,
    BAT_FALL_STUN_CURL = 0x5B4,
    BAT_FALL_DAMAGE_STOMP_FWD = 0x5BA,
    BAT_FALL_DAMAGE_KICK = 0x5BC,
    BAT_FALL_DIE_FWD = 0x5BE,
    BAT_FALL_DIE_BKW = 0x5BF,
    BAT_FALL_DIE_KICK = 0x5C3,
    BAT_FALL_DIE_TRANQ = 0x5C4,
    HIT_FRONT_KNOCKOUT_DIE_POSE = 0x68C,
    HIT_BACK_KNOCKOUT_DIE_POSE = 0x68D,
    BAT_FALL_DIE_EXPLODE = 0x690,
    BAT_FALL_GETUP_FWD = 0x694,
    BAT_FALL_GETUP_CURL = 0x696,
    BAT_FALL_GETUP_KNOCKOVER_FWD = 0x698,
    BAT_FALL_GETUP_KNOCKOVER_BKW = 0x699,
    kAnimNone = 0x820,  // keep the state's present animation
};

static inline const Vec4* Row(CEntity* entity, int32_t row)
{
    return (const Vec4*)((Clump_t*)entity->clump)->rootFrame->local.m[row];
}
static inline const Vec4* Right(CEntity* entity) { return Row(entity, 0); }
static inline const Vec4* Forward(CEntity* entity) { return Row(entity, 2); }
static inline const Vec4* Position(CEntity* entity) { return Row(entity, 3); }

static void SetAnim(CPed* self, int32_t state, int32_t animId)
{
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, state, animId);
}

// Starts the fall with the animations chosen before.
static void LaunchFall(CPed* self)
{
    CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kAnimNone);
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

static bool IsImmuneToTranq(CPed* self) { return (uint8_t)CPed_IsImmuneToTranq_00421A60(self) != 0; }

static const char* ShotName(const CShotTypeData* type) { return type->nameLen != 0 ? type->name : nullptr; }

static bool IsShotgunShot(const CShotTypeData* type)
{
    return strcmp("shotgunShot", ShotName(type)) == 0 || strcmp("sawnoffShot", ShotName(type)) == 0;
}

// Falls over like someone pushed, and dies of it.
static void SetKnockoverAnims(CPed* self, bool fromFront)
{
    SetAnim(self, kBodyFallLaunch, fromFront ? BAT_FALL_LAUNCH_KNOCKOVER_BKW : BAT_FALL_LAUNCH_KNOCKOVER_FWD);
    SetAnim(self, kBodyFallLand, fromFront ? BAT_FALL_LAND_KNOCKOVER_BKW : BAT_FALL_LAND_KNOCKOVER_FWD);
    SetAnim(self, kBodyFallDie, fromFront ? BAT_FALL_DIE_BKW : BAT_FALL_DIE_FWD);
}

// Hit while already falling or lying: how it goes on from there.
static void ReactWhileFallen(CPed* self, int32_t variant)
{
    const CPedBodyAnim_t* body = self->m_pBodyAnim;
    int32_t state = body->currentState;
    int32_t animId = body->animIds[state];
    bool curledUp = (state == kBodyFallDamage && animId >= BAT_FALL_DAMAGE_STOMP_FWD && animId <= BAT_FALL_DAMAGE_KICK) ||
                    (state == kBodyFallStun && animId == BAT_FALL_STUN_CURL);
    FallAnims result;

    if (IsImmuneToTranq(self)) {
        FallAnims anims = *GetMeleeFallAnims_00512CF0(&result, variant);
        if (curledUp) {
            SetAnim(self, kBodyFallDie, BAT_FALL_DIE_KICK);
        } else if (self->tranqHits != 0) {
            SetAnim(self, kBodyFallDie, BAT_FALL_DIE_TRANQ);
        } else {
            bool forwards = IsOtherFallLaunch_00512970(&anims);
            SetAnim(self, kBodyFallLaunch, anims.launch);
            SetAnim(self, kBodyFallLand, anims.land);
            SetAnim(self, kBodyFallStun, forwards ? BAT_FALL_STUN_MELEE_FWD : BAT_FALL_STUN_MELEE_BKW);
            SetAnim(self, kBodyFallDie, anims.die);
        }
        return;
    }

    if (curledUp) {
        SetAnim(self, kBodyFallGetUp, BAT_FALL_GETUP_CURL);
        return;
    }
    FallAnims anims = *GetGunFallAnims_00512CA0(&result, variant);
    SetAnim(self, kBodyFallLaunch, anims.launch);
    SetAnim(self, kBodyFallLand, anims.land);
    if (IsOtherFallLaunch_00512970(&anims)) {
        SetAnim(self, kBodyFallStun, BAT_FALL_STUN_MELEE_FWD);
        SetAnim(self, kBodyFallGetUp, BAT_FALL_GETUP_KNOCKOVER_FWD);
    } else {
        SetAnim(self, kBodyFallStun, BAT_FALL_STUN_MELEE_BKW);
        SetAnim(self, kBodyFallGetUp, BAT_FALL_GETUP_KNOCKOVER_BKW);
    }
}

// Hit on a ladder or the like: lets go and falls.
static void FallOffClimbable(CPed* self)
{
    SetAnim(self, kBodyFallLaunch, BAT_FALL_LAUNCH_LADDER);
    SetAnim(self, kBodyFallLand, BAT_FALL_LAND_LADDER);
    self->m_pBodyAnim->m_liesForwards = false;
    AT(bool, self->m_pBodyAnim, 0x1A5) = true;
    LaunchFall(self);
    ((CCharacterPhysics*)self->physics)->climbing = 0;
    CColData* collision = (CColData*)self->collisionObject;
    collision->disabled &= 0xFE;
    collision->ignoreEntities = 0;
    CColData_CollideAllEntities_004D0F00((CColData*)self->collisionObject);
    self->ledgeShapeForced = 0;
    CCharacter_ReleaseGraphLink_004F6630(self);
    if (self->useable != nullptr) {
        CUseable_ReleaseUser_00533720((CUseable*)self->useable);
    }
}

static void KnockOutFromBehind(CPed* self)
{
    SetAnim(self, kBodyFallLaunch, HIT_BACK_KNOCKOUT_LAUNCH);
    SetAnim(self, kBodyFallLand, HIT_BACK_KNOCKOUT_LAND);
    SetAnim(self, kBodyFallStun, BAT_FALL_STUN_MELEE_FWD);
    SetAnim(self, kBodyFallDie, HIT_BACK_KNOCKOUT_DIE_POSE);
    LaunchFall(self);
}

// Shot classes 1 to 3: knocks the ped down.
static void FallFromBlow(CPed* self, CShot* shot, CPed* attacker, int32_t variant, bool fromFront, bool firedFromWall)
{
    int32_t shotClass = shot->typeData->shotClass;
    FallAnims result;
    if (attacker->classFlags == kClassPlayer && g_PlayerMeleeFallSwitch_00667528 != 0 &&
        AT(int32_t, shot->weapon->typeData, 0x28) == 0) {
        GetMeleeFallAnims_00512CF0(&result, fromFront ? variant : 3);
        SetAnim(self, kBodyFallLaunch, result.launch);
        SetAnim(self, kBodyFallLand, result.land);
        LaunchFall(self);
        return;
    }

    bool isClass3 = shotClass == kShotClass3;
    bool likeMelee = IsImmuneToTranq(self) || isClass3;
    if (!fromFront) {
        if (likeMelee) {
            KnockOutFromBehind(self);
            return;
        }
        SetAnim(self, kBodyFallLaunch, HIT_BACK_KNOCKDOWN_LAUNCH);
        SetAnim(self, kBodyFallLand, HIT_BACK_KNOCKDOWN_LAND);
        SetAnim(self, kBodyFallGetUp, BAT_FALL_GETUP_FWD);
        LaunchFall(self);
        return;
    }

    FallAnims anims = likeMelee ? *GetMeleeFallAnims_00512CF0(&result, variant) : *GetGunFallAnims_00512CA0(&result, variant);
    if (firedFromWall) {
        SetAnim(self, kBodyFallLaunch, HIT_BACK_KNOCKOUT_LAUNCH);
        IsImmuneToTranq(self);  // the original ignores the result
        SetAnim(self, kBodyFallLand, HIT_BACK_KNOCKOUT_LAND);
    } else {
        SetAnim(self, kBodyFallLaunch, anims.launch);
        SetAnim(self, kBodyFallLand, anims.land);
    }
    if (IsImmuneToTranq(self) || isClass3) {
        IsOtherFallLaunch_00512970(&anims);  // the original ignores the result
        SetAnim(self, kBodyFallStun, anims.stun);
        SetAnim(self, kBodyFallDie, anims.die);
    } else {
        SetAnim(self, kBodyFallStun, anims.stun);
    }
    SetAnim(self, kBodyFallGetUp, anims.getUp);
    LaunchFall(self);
}

// Hit by an explosion or by a shotgun. The nearer it was, the further the ped is thrown.
static void FallFromExplosion(CPed* self, CShot* shot, bool fromFront)
{
    const CShotTypeData* type = shot->typeData;
    const Vec4* position = Position(self);
    Vec4 origin;
    Vec4 toOrigin;
    Vec3Sub_00415CA0(&toOrigin, CShot_GetOrigin_005FE480(shot, &origin), position);
    float share = Vec3_Length_0060DA40(&toOrigin) / type->size;
    if (share > 1.0f) {
        share = 1.0f;
    }

    if (g_HitExplosionSwitch_00667520 != 0) {
        SetKnockoverAnims(self, fromFront);
        LaunchFall(self);
        return;
    }
    if (!(share < 0.5f)) {
        SetAnim(self, kBodyDie, fromFront ? BAT_DIE_EXPLODE_FWD : BAT_DIE_EXPLODE_BKW);
        return;
    }

    if (!fromFront) {
        SetAnim(self, kBodyFallLaunch, BAT_FALL_LAUNCH_EXPLODE_FWD);
        SetAnim(self, kBodyFallLand, BAT_FALL_LAND_EXPLODE_FWD);
        SetAnim(self, kBodyFallDie, BAT_FALL_DIE_FWD);
    } else {
        SetAnim(self, kBodyFallLaunch, BAT_FALL_LAUNCH_EXPLODE_BKW);
        if (IsShotgunShot(type)) {
            SetAnim(self, kBodyFallLand, BAT_FALL_LAND_DIE_EXPLODE);
            SetAnim(self, kBodyFallDie, BAT_FALL_DIE_EXPLODE);
        } else {
            SetAnim(self, kBodyFallLand, BAT_FALL_LAND_EXPLODE_BKW);
            SetAnim(self, kBodyFallDie, BAT_FALL_DIE_BKW);
        }
    }
    LaunchFall(self);
    if (IsShotgunShot(type) && !fromFront) {
        SetAnim(self, kBodyDie, BAT_DIE_EXPLODE_FWD);
    }
}

// Hit by a bullet (shot classes 4 and 6).
static void ReactToBullet(CPed* self, CShot* shot, String_t* shotName, int32_t boneId, bool fromFront)
{
    // The caller has dealt with the shotgun names already, so this never happens.
    if (String_t_Equals_005FDA80(shotName, "shotgunShot") || String_t_Equals_005FDA80(shotName, "sawnoffShot")) {
        const Matrix* bone = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, boneId));
        Vec4 origin;
        Vec4 toBone;
        Vec3Sub_00415CA0(&toBone, (const Vec4*)bone->m[3], CShot_GetOrigin_005FE480(shot, &origin));
        float distance = Vec3_Length_0060DA40(&toBone);
        if (distance <= g_HeadExplodeRange_006991C0 &&
            (self->head == nullptr || AT(int32_t, self->head, 0x1C0) == 0)) {
            CPedBodyAnim_t_SetStateDie_0046D780(self->m_pBodyAnim, fromFront ? BAT_DIE_EXPLODE_BKW : BAT_DIE_EXPLODE_FWD);
            CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
            return;
        }
    }

    CCollectable* item = (CCollectable*)shot->weapon->collectable;
    if (item != nullptr && CCollectable_GetType_00526960(item) == kCollectableFlareGun) {
        SetAnim(self, kBodyDie, BAT_FLARE_GUN_DIE);
        return;
    }

    // Running, and hit from the side it moves away from: is knocked over.
    if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0 ||
        CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) != 0) {
        bool movesForwards = self->m_pBodyAnim->m_moveDirZ > 0.0f;
        if (fromFront != movesForwards) {
            SetAnim(self, kBodyFallLaunch, fromFront ? HIT_FRONT_KNOCKOUT_LAUNCH : HIT_BACK_KNOCKOUT_LAUNCH);
            SetAnim(self, kBodyFallLand, fromFront ? HIT_FRONT_KNOCKOUT_LAND : HIT_BACK_KNOCKOUT_LAND);
            LaunchFall(self);
            return;
        }
    }

    switch (boneId) {
    case kBoneHead:
        if (((CPedHeadTypeData*)self->head->typeData)->explodeable != 0) {
            SetAnim(self, kBodyDie, BAT_DIE_FWD);
        } else {
            SetAnim(self, kBodyDie, fromFront ? BAT_DIE_FIREARM_HEAD_BKW : BAT_DIE_FIREARM_HEAD_FWD);
        }
        break;
    case 0x3EA:
    case 0x3FB:
        SetAnim(self, kBodyDie, BAT_DIE_FIREARM_LEG_LEFT);
        break;
    case 0x420:
    case 0x431:
        SetAnim(self, kBodyDie, BAT_DIE_FIREARM_LEG_RIGHT);
        break;
    case 0x3FC:
    case 0x40F:
    case 0x415:
    case 0x432:
    case 0x445:
    case 0x448:
        SetAnim(self, kBodyDie, fromFront ? BAT_DIE_FIREARM_TORSO_BKW : BAT_DIE_FIREARM_TORSO_FWD);
        break;
    default:
        break;
    }
}

// Chooses the animations for a ped hit by a shot: by what hit it, where, from which side, and what
// the ped was doing. Some of them start at once, the others when the ped dies or lands.
// @fn 0x004F9F70 void(ecx,s0,s1,s2)
extern "C" void CPed_ReactToGunHit_004F9F70(CPed* self, CShot* shot, int32_t boneId, int32_t hitFromFront)
{
    bool fromFront = hitFromFront != 0;
    CShotTypeData* type = shot->typeData;
    if (boneId == kBoneNeck || boneId == kBoneHead) {
        AT(int32_t, self, 0x240) = 1;  // blood pool at the head
    }

    bool isThrown = CWeapon_GetClass_00603490(shot->weapon) == kWeaponThrown;
    bool isBullet = type->shotClass == kShotClass4 || type->shotClass == kShotClass6;
    bool firedFromWall = false;
    int32_t variant = fromFront ? 0 : 3;
    // For thrown weapons and bullets the original leaves hitFromFront in this register. Only shot classes
    // 1 to 3 use it, so a thrown weapon with such a shot would crash there as it does here.
    CPed* attacker = nullptr;
    if (!isThrown && !isBullet) {
        attacker = (CPed*)shot->weapon->ped;
        if (attacker != nullptr) {
            const CPedTorsoAnim_t* torso = attacker->m_pTorsoAnim;
            int32_t attackAnim = torso->stateAnim[torso->m_state];
            firedFromWall = attacker->m_pBodyAnim->currentState == kBodyWallFire;
            AttackAnimMap_t* attackMap = CPedTypeData_GetAttackAnimMap_004EF440((CPedTypeData*)self->typeData);
            int32_t attackType = AttackAnimMap_t_FindAttackType_00512360(attackMap, attackAnim);
            if (!firedFromWall && attackType != kAttackTypeHeavy) {
                variant = attackType;
            }
        }
    }

    if (g_HitExplosionSwitch_00667520 != 0 && CWeapon_GetClass_00603490(shot->weapon) != kWeaponExploder) {
        CPed* shooter = (CPed*)shot->weapon->ped;
        if (shooter != nullptr && shooter->classFlags == kClassPlayer) {
            SetKnockoverAnims(self, fromFront);
            LaunchFall(self);
        }
    }

    const CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (!isThrown && ((body->currentState >= kBodyFallLaunch && body->currentState <= kBodyFallGetUp) ||
                      body->requestedState == kBodyFallLaunch)) {
        ReactWhileFallen(self, variant);
        return;
    }
    if (body->currentState >= kBodyClimbFirst && body->currentState <= kBodyClimbLast) {
        FallOffClimbable(self);
        return;
    }

    if (type->shotClass == kShotClass1 || type->shotClass == kShotClass3 || type->shotClass == kShotClass2) {
        FallFromBlow(self, shot, attacker, variant, fromFront, firedFromWall);
        return;
    }
    if (isThrown) {
        if (!fromFront) {
            KnockOutFromBehind(self);
            return;
        }
        SetAnim(self, kBodyFallLaunch, HIT_FRONT_KNOCKOUT_LAUNCH);
        SetAnim(self, kBodyFallLand, HIT_FRONT_KNOCKOUT_LAND);
        SetAnim(self, kBodyFallStun, BAT_FALL_STUN_MELEE_BKW);
        SetAnim(self, kBodyFallDie, HIT_FRONT_KNOCKOUT_DIE_POSE);
        LaunchFall(self);
        return;
    }
    if (CWeapon_GetClass_00603490(shot->weapon) == kWeaponExploder || IsShotgunShot(type)) {
        FallFromExplosion(self, shot, fromFront);
        return;
    }
    if (type->shotClass == kShotClass4 || type->shotClass == kShotClass6) {
        String_t shotName;
        String_t_String_t_005FDE50(&shotName, ShotName(type));
        ReactToBullet(self, shot, &shotName, boneId, fromFront);
        String_t_Dtor_005FDB40(&shotName);
    }
}

static const Vec4 kZero = {0.0f, 0.0f, 0.0f, 0.0f};

static Vec4 Scaled(const Vec4* v, float scale)
{
    Vec4 result = kZero;
    Vec3_Scale_0060D860(&result, v, scale);
    return result;
}

static Vec4 Sum(const Vec4* a, const Vec4* b)
{
    Vec4 result = kZero;
    Vec3_Add_0060D800(&result, a, b);
    return result;
}

static bool HitsWall(CPed* self, const Vec4* start, const Vec4* end, ColResult_t* hit)
{
    return CPed_LineTestBlocked_004FB210(self, start, end, hit, 0, true) != 0;
}

static bool IsInWallState(CPed* self)
{
    int32_t state = self->m_pBodyAnim->currentState;
    return state >= kBodyWallFirst && state <= kBodyWallFire;
}

// Where two walls meet in an inner corner: aims two lines from the ped at points 0.3 m and 1.2 m to
// the same side, the one the ped does not face, and takes the middle between both hits.
// Writes the wall position (+374) and the way along the wall; false if one of the lines hit nothing.
static bool FindWallAtCorner(CPed* self, ColResult_t* hit, Vec4* along)
{
    Vec4 scaled, sum, result;
    const Vec4 up = {0.0f, g_WallProbeHeight_0069933C, 0.0f, 0.0f};
    Vec4 middle;
    VectorAdd_004308D0(&middle, Position(self), &up);

    float side = CPedBodyAnim_t_IsFacingWallRight_004F77E0(self->m_pBodyAnim) != 0 ? -0.3f : 1.2f;
    const Vec4* forward = Forward(self);
    VectorAdd_004308D0(&sum, &middle, VectorScale_00430900(&scaled, Right(self), side));
    Vec4 end = *VectorAdd_004308D0(&result, &sum, forward);
    bool firstHit = HitsWall(self, &middle, &end, hit);
    Vec4 first = *(const Vec4*)&hit->point;  // of an earlier line if this one hit nothing

    side = CPedBodyAnim_t_IsFacingWallRight_004F77E0(self->m_pBodyAnim) != 0 ? 1.2f : -0.3f;
    forward = Forward(self);
    Vec3Sub_00415CA0(&sum, &middle, VectorScale_00430900(&scaled, Right(self), side));
    end = *VectorAdd_004308D0(&result, &sum, forward);
    bool secondHit = HitsWall(self, &middle, &end, hit);
    Vec4 second = *(const Vec4*)&hit->point;

    *along = *Vec3Sub_00415CA0(&result, &second, &first);
    AT(Vec4, self, 0x374) = *VectorAdd_004308D0(&sum, &first, VectorScale_00430900(&scaled, along, 0.5f));
    return firstHit && secondHit;
}

// Looks for a wall the ped can stand against, in front of it or in the given direction, with one
// line from each end of its shoulders. On success stores the wall's normal (+364) and the place at
// the wall (+374) and returns 1. Otherwise returns 0; without a direction the ped flags then tell
// which line found no wall. *ready (may be null) is set when nothing is in the way at head height.
// @fn 0x004FB320 eax(ecx,s0,s1)
extern "C" int32_t CPed_FindWallCover_004FB320(CPed* self, int32_t* ready, const Vec4* direction)
{
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);

    Vec4 forward;
    Vec4 right;
    if (direction != nullptr) {
        forward = *direction;
        const Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
        Vec4 left = kZero;
        Vec3_Cross_0060D910(&left, &forward, &up);
        right = kZero;
        Vec3_Negate_0060D8C0(&right, &left);
    } else {
        forward = *Forward(self);
        right = *Right(self);
    }

    if (ready != nullptr) {
        *ready = 0;
        Vec4 head = *Position(self);
        head.y = (float)((double)head.y + 1.65f);
        Vec4 reach = Scaled(&forward, (float)(g_WallProbeDistance_006991D0 + 1.0));
        Vec4 end = Sum(&head, &reach);
        if (!HitsWall(self, &head, &end, &hit)) {
            *ready = 1;
        }
    }

    const Vec4 up = {0.0f, g_WallProbeHeight_0069933C, 0.0f, 0.0f};
    Vec4 startRight = Sum(Position(self), &up);
    Vec4 startLeft = startRight;
    bool narrow = !IsInWallState(self) && (self->classFlags & kClassAutoPed) == kClassAutoPed;
    float halfWidth = (float)((double)g_WallProbeDistance_006991D0 - (narrow ? 0.2f : 0.1f));
    Vec4 offset = Scaled(&right, halfWidth);
    Vec3_Add_0060D800(&startRight, &startRight, &offset);
    offset = Scaled(&right, halfWidth);
    Vec3_Sub_0060D830(&startLeft, &startLeft, &offset);

    float reach = (float)(g_WallProbeDistance_006991D0 + 0.125);
    offset = Scaled(&forward, reach);
    Vec4 endRight = Sum(&startRight, &offset);
    offset = Scaled(&forward, reach);
    Vec4 endLeft = Sum(&startLeft, &offset);
    if (IsInWallState(self)) {
        // Already at a wall: the lines start closer together and spread.
        Vec4 spread = Scaled(&right, 0.125f);
        Vec3_Add_0060D800(&endRight, &endRight, &spread);
        Vec3_Sub_0060D830(&endLeft, &endLeft, &spread);
        Vec3_Sub_0060D830(&startRight, &startRight, &spread);
        Vec3_Add_0060D800(&startLeft, &startLeft, &spread);
    }

    Vec4 pointRight = kZero;
    Vec4 normalRight = kZero;
    Vec4 pointLeft = kZero;
    Vec4 normalLeft = kZero;
    bool hitRight = HitsWall(self, &startRight, &endRight, &hit);
    if (hitRight) {
        pointRight = *(const Vec4*)&hit.point;
        normalRight = *(const Vec4*)&hit.normal;
    } else if (direction != nullptr) {
        CPed_SetPedFlag_004F95C0(self, kPedNoWallRight, 0);
        CPed_SetPedFlag_004F95C0(self, kPedNoWallLeft, 0);
        return 0;
    }
    bool hitLeft = HitsWall(self, &startLeft, &endLeft, &hit);
    if (hitLeft) {
        pointLeft = *(const Vec4*)&hit.point;
        normalLeft = *(const Vec4*)&hit.normal;
    }

    // An outer corner that points at the ped (each wall faces away to its own side) is no cover.
    bool found = hitRight && hitLeft &&
                 !(Vec3_Dot_0060D8E0(&normalRight, &normalLeft) < 0.707f &&
                   Vec3_Dot_0060D8E0(&normalRight, &right) > 0.0f && Vec3_Dot_0060D8E0(&normalLeft, &right) < 0.0f);
    if (!found) {
        bool report = direction == nullptr;
        CPed_SetPedFlag_004F95C0(self, kPedNoWallRight, report && !hitRight);
        CPed_SetPedFlag_004F95C0(self, kPedNoWallLeft, report && !hitLeft);
        return 0;
    }

    Vec4& wallNormal = AT(Vec4, self, 0x364);
    Vec4& wallPosition = AT(Vec4, self, 0x374);
    Vec4 along;
    bool cornerFound = IsInWallState(self) && Vec3_Dot_0060D8E0(&normalRight, &normalLeft) < 0.1f &&
                       FindWallAtCorner(self, &hit, &along);
    if (!cornerFound) {
        along = kZero;
        Vec3_Sub_0060D830(&along, &pointLeft, &pointRight);
        Vec4 half = Scaled(&along, 0.5f);
        wallPosition = Sum(&pointRight, &half);
    }

    Vec4 axisY = g_AxisY_006B3228;
    Vec4 normal = kZero;
    Vec3_Cross_0060D910(&normal, &along, &axisY);
    wallNormal = normal;
    wallNormal.y = 0.0f;
    if (Vec3_LengthSquared_0060DA30(&wallNormal) < 1e-4f) {
        return 0;
    }
    Vec3Normalise_0041A840(&wallNormal);
    offset = Scaled(&wallNormal, (float)((double)g_WallProbeDistance_006991D0 + 0.01f));
    Vec3_Add_0060D800(&wallPosition, &wallPosition, &offset);
    CPed_SetPedFlag_004F95C0(self, kPedNoWallRight, 0);
    CPed_SetPedFlag_004F95C0(self, kPedNoWallLeft, 0);
    if (AT(int32_t, self, 0x3B4) != 0 && ready != nullptr && (self->classFlags & kClassPlayer) != kClassPlayer) {
        *ready = 1;
    }
    return 1;
}
