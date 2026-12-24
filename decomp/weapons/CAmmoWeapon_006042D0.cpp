// Firearms: where a shot goes (aim direction plus spread), where its tracer or flash ends up, and
// firing the shots of the weapon's pool. A shotgun has several shots per round, other guns one.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Vec4_t.h"

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_PED_BITS = 0xF,
    HIT_ENTITY = 8,
    HIT_MASK_SHOT = 0x5000,
};

static const double PI = 3.1415927410125732;
static const int32_t NO_SHOT_INDEX = -1;  // spread in a random direction instead of the shot's place in the ring

extern "C" {
extern Camera_t* g_Camera_00789488;
extern ColResult_t** g_QueryResults_00705268;
extern float g_CrosshairSpreadToDegrees_006D0298;  // (?) scales the player's crosshair spread to the aim's
extern int32_t g_InfiniteAmmo_0076BE4C;            // (?) firing uses no ammo while set
extern bool g_FirstShotExact_00797F84;             // the next shotgun blast's first pellet gets no spread

// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x00434F26 eax()
void* GetCrosshairData_00434F26();
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);

// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec3* axis, float degrees);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4_t* self, uint8_t* source);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004DA250 void(s0,s1,s2,s3)
void Segment_ClosestPoint_004DA250(const Vec4* point, const Vec4* start, const Vec4* end, Vec4* closest);
}

static inline CEntity* Owner(CAmmoWeapon* self)
{
    return (CEntity*)self->ped;
}

static inline CAmmoWeaponTypeData* AmmoType(CAmmoWeapon* self)
{
    return (CAmmoWeaponTypeData*)self->typeData;
}

static inline bool IsPlayer(const CEntity* entity)
{
    return entity && (entity->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
}

// The matrix of the entity's root frame (its clump's first member).
static inline Matrix* EntityMatrix(const CEntity* entity)
{
    return &AT(Frame_t*, entity->clump, 0)->local;
}

static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

// Where the shot's effect ends, and whether it ends at a character (0x88).
static inline Vec4* EffectPosition(CAmmoWeapon* self)
{
    return &AT(Vec4, self, 0x78);
}

// World matrix of the muzzle of the weapon the owner holds. The original goes on to read through
// the null pointer when the weapon has no muzzle frame.
static inline Matrix* HeldMuzzleMatrix(CAmmoWeapon* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F((CCharacter*)self->ped);
    Frame_t* muzzle = AT(Frame_t*, item, 0x230);
    if (!muzzle) {
        return nullptr;
    }
    if (muzzle->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(muzzle);
    }
    return &muzzle->world;
}

// Aim spread the player's crosshair shows at the moment.
static inline float CrosshairSpread(const CEntity* player)
{
    return (float)((double)AT(float, player, 0x11DC) * g_CrosshairSpreadToDegrees_006D0298);
}

// Works out the direction of one shot: `direction` if given, else where the player looks or aims,
// else the weapon's own direction; then turns it off by up to `spread` degrees. Shots 0 and 1 go
// straight, later ones are spaced evenly on a ring, and a negative index picks a random offset.
// @fn 0x006042D0 eax(ecx,s0,s1,s2,s3)
extern "C" Vec4* CAmmoWeapon_GetAimDirection_006042D0(CAmmoWeapon* self, Vec4* out, float spread, const Vec4* direction,
                                                      int32_t shotIndex)
{
    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->collectable && CCollectable_IsScopedWeapon_00526AA0((CCollectable*)self->collectable)) {
        spread = 0.0f;
    }

    if (direction) {
        *out = *direction;
    } else {
        CEntity* ped = Owner(self);
        if (ped && ped->classFlags == CLASS_PLAYER) {
            bool useCamera;
            if (CPlayer_IsFreeAiming_00599290((CPlayer*)ped)) {
                useCamera = IsScopeOverlayActive_00598150() != 0;
                if (!useCamera) {
                    Vec4_t_Set_00414BF0((Vec4_t*)out, (uint8_t*)GetCrosshairData_00434F26());
                }
            } else {
                useCamera = ReturnFalse_005D13C0() != 0;
                if (!useCamera) {
                    Vec4_t_Set_00414BF0((Vec4_t*)out, (uint8_t*)Row(EntityMatrix(Owner(self)), 2));
                }
            }
            if (useCamera) {
                Matrix* camera = GetSyncedMatrix_0044FB40((Frame_t*)g_Camera_00789488->frame);
                Vec4_t_Set_00414BF0((Vec4_t*)out, (uint8_t*)Row(camera, 2));
            }
        } else {
            *out = AT(Vec4, self->direction, 0);
        }
    }

    if (!(spread > 0.0f)) {
        return out;
    }

    // Turn an upward offset around the aim direction and add it.
    CAmmoWeaponTypeData* type = AmmoType(self);
    Matrix roll = {};
    roll.m[3][3] = 1.0f;
    Vec4 rotated = {0.0f, 0.0f, 0.0f, 0.0f};
    float offset;
    if (shotIndex < 0) {
        float degrees = RandomFloatInRange_0057DC70(0.0f, 360.0f);
        Matrix_SetRotateAxisAngle_0057E440(&roll, (const Vec3*)out, degrees);
        float angle = (float)((double)RandomFloatInRange_0057DC70(-spread, spread) * PI / 180.0);
        offset = (float)sin(angle);
    } else if (shotIndex < 2) {
        Matrix_SetIdentity_0057E390(&roll);
        offset = 0.0f;
    } else {
        uint32_t ringShots = (uint32_t)type->maxShots - 2;
        float degrees = (float)(360.0 / (double)ringShots * (double)shotIndex);
        Matrix_SetRotateAxisAngle_0057E440(&roll, (const Vec3*)out, degrees);
        float angle = (float)((double)spread * PI / 180.0);
        offset = (float)sin(angle);
    }

    Vec4 up = {0.0f, offset, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&rotated, &up, &roll);
    Vec3_Add_0060D800(out, out, &rotated);
    if (!Vec3IsZero_0041A300(out)) {
        Vec3_Scale_0060D860(out, out, (float)(1.0 / (double)Vec3_Length_0060DA40(out)));
    }
    return out;
}

// Finds where the effect of a shot at a target `distance` away ends: at the muzzle for a very near
// target, else at the first thing on the line of fire (for a character, the nearest point of its
// body's axis), else at the end of the line.
// @fn 0x006045A0 void(ecx,s0)
extern "C" void CAmmoWeapon_CreateMuzzleEffect_006045A0(CAmmoWeapon* self, float distance)
{
    if (distance < 4.0f) {
        Matrix* muzzle = HeldMuzzleMatrix(self);
        *EffectPosition(self) = *Row(muzzle, 3);
        AT(int32_t, self, 0x88) = 0;
        return;
    }

    const void* direction;
    Vec4 aim;
    if (distance < 7.0f) {
        direction = HeldMuzzleMatrix(self);  // first row of the matrix
    } else {
        direction = CAmmoWeapon_GetAimDirection_006042D0(self, &aim, 0.0f, nullptr, NO_SHOT_INDEX);
    }

    Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&reach, direction, 36.2f);
    Vec4 end = reach;
    CCombat_t* combat = AT(CCombat_t*, self->ped, 0xF4C);
    Vec4 start = AT(Vec4, &combat->aimOrigin, 0);
    Vec3_Add_0060D800(&end, &end, &start);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    MarkIgnoreEntity_004D1040(Owner(self));
    if (ColLine_t_HitAll_00434A8C(&line, HIT_MASK_SHOT, 1, 1, 0, 1)) {
        SortQueryResults_004DD7E0();
        ColResult_t* hit = g_QueryResults_00705268[0];
        if (hit->hitKind == HIT_ENTITY && (hit->entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS) {
            AT(int32_t, self, 0x88) = 1;
            Vec4* feet = Row(EntityMatrix(hit->entity), 3);
            Vec4 head = *feet;
            head.y = (float)((double)head.y + 2.0);
            Segment_ClosestPoint_004DA250((const Vec4*)&hit->point, feet, &head, EffectPosition(self));
        } else {
            *EffectPosition(self) = AT(Vec4, &hit->point, 0);
            AT(int32_t, self, 0x88) = 0;
        }
    } else {
        *EffectPosition(self) = end;
    }

    // Too close to the shooter: use the muzzle after all.
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, EffectPosition(self), &start);
    if (Vec3_LengthSquared_0060DA30(&delta) < 16.0f) {
        Matrix* muzzle = HeldMuzzleMatrix(self);
        *EffectPosition(self) = *Row(muzzle, 3);
    }
    PopIgnoreEntity_004D1030();
}

// Sends the weapon's shots off through their slot 0x14 without using ammo. Fails when the weapon
// cannot fire, unless forced. Returns the result of the last shot. Unlike FirePrimary it does not
// move on in the pool, so every pellet uses the same shot object.
// @fn 0x006049A0 eax(ecx,s0)
extern "C" int32_t CAmmoWeapon_FireShot_006049A0(CAmmoWeapon* self, int32_t force)
{
    if (!force && !CallThis<int32_t>(VFUNC(self, 0x24), self)) {
        return 0;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 aim;
    if (self->shotPoolSize > 1) {
        bool result = false;
        for (int32_t i = 0; i < (int32_t)self->shotPoolSize; i++) {
            Vec4 pelletAim;
            self->currentShot = self->shotPool[self->nextShot];
            direction = *CAmmoWeapon_GetAimDirection_006042D0(self, &pelletAim, 0.0f, nullptr, i);
            direction = *CAmmoWeapon_GetAimDirection_006042D0(self, &aim, 0.0f, &direction, NO_SHOT_INDEX);
            AT(Vec4, self->currentShot->direction, 0) = direction;
            result = CallThis<int32_t>(VFUNC(self->currentShot, 0x14), self->currentShot) != 0;
        }
        return result;
    }

    CEntity* ped = Owner(self);
    float spread = IsPlayer(ped) ? CrosshairSpread(ped) : 0.0f;
    direction = *CAmmoWeapon_GetAimDirection_006042D0(self, &aim, spread, nullptr, NO_SHOT_INDEX);
    self->currentShot = self->shotPool[0];
    AT(Vec4, self->currentShot->direction, 0) = direction;
    return CallThis<int32_t>(VFUNC(self->currentShot, 0x14), self->currentShot) != 0;
}

// Fires one round: a shotgun sends off all pellets of its pool but one picked at random, other guns
// a single shot. Uses up a round of the clip and starts the delay until the next one.
// Fails when the weapon cannot fire, unless forced.
// @fn 0x00604B80 eax(ecx,s0)
extern "C" int32_t CAmmoWeapon_FirePrimary_00604B80(CAmmoWeapon* self, int32_t force)
{
    CAmmoWeaponTypeData* type = AmmoType(self);
    if (!force && !CallThis<int32_t>(VFUNC(self, 0x24), self)) {
        g_FirstShotExact_00797F84 = false;
        return 0;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 aim;
    if (self->shotPoolSize > 1) {
        int32_t skipped = RandomIntInRange_0057DBB0(2, (int32_t)(self->shotPoolSize - 1));
        for (int32_t i = 0; i < (int32_t)self->shotPoolSize; i++) {
            float spread = type->shotSpread;
            self->currentShot = self->shotPool[self->nextShot];
            if (i == 0 && g_FirstShotExact_00797F84) {
                spread = 0.0f;
            }
            if (CPlayer_IsFreeAiming_00599290((CPlayer*)self->ped) && IsPlayer(Owner(self))) {
                direction = *CAmmoWeapon_GetAimDirection_006042D0(self, &aim, spread, nullptr, i);
            } else {
                // Others scatter each pellet a little more around its place in the ring.
                Vec4 pelletAim;
                direction = *CAmmoWeapon_GetAimDirection_006042D0(self, &pelletAim, spread, nullptr, i);
                spread = (float)((double)spread * 0.5);
                direction = *CAmmoWeapon_GetAimDirection_006042D0(self, &aim, spread, &direction, NO_SHOT_INDEX);
            }
            AT(Vec4, self->currentShot->direction, 0) = direction;
            if (i != skipped) {
                self->fired = CallThis<int32_t>(VFUNC(self->currentShot, 0x4), self->currentShot, i == 0);
            }
            self->nextShot = (self->nextShot + 1) % self->shotPoolSize;
        }
    } else {
        CEntity* ped = Owner(self);
        const Vec4* source;
        if (!IsPlayer(ped)) {
            source = CAmmoWeapon_GetAimDirection_006042D0(self, &aim, 0.0f, nullptr, NO_SHOT_INDEX);
        } else if (CPlayer_IsFreeAiming_00599290((CPlayer*)ped) && !IsScopeOverlayActive_00598150()) {
            source = (const Vec4*)GetCrosshairData_00434F26();
        } else {
            source = CAmmoWeapon_GetAimDirection_006042D0(self, &aim, CrosshairSpread(Owner(self)), nullptr, NO_SHOT_INDEX);
        }
        direction = *source;
        self->currentShot = self->shotPool[0];
        AT(Vec4, self->currentShot->direction, 0) = direction;
        self->fired = CallThis<int32_t>(VFUNC(self->currentShot, 0x4), self->currentShot, true);
        self->nextShot = (self->nextShot + 1) % self->shotPoolSize;
    }

    if (AT(int32_t, self, 0x8C) == 0 && g_InfiniteAmmo_0076BE4C == 0) {
        self->clipAmmo--;
    }
    self->fireDelay = type->shellReloadTime1;
    g_FirstShotExact_00797F84 = false;
    return 1;
}
