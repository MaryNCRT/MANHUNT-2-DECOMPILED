// Shots (CShot, CProjectileShot, CAreaShot) and the weapons that fire them (CWeapon,
// CThrowingWeapon, CAmmoWeapon): construction, firing, ammunition, and life time.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAreaShot.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CMeleeWeapon.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CProjectileShotTypeData.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

extern "C" {
extern uint8_t vt_CProjectileShot_0066CFC0[];
extern uint8_t vt_CAreaShot_0066CFE8[];
extern uint8_t vt_CWeapon_0066D024[];
extern uint8_t vt_CAmmoWeapon_0066D084[];

extern float g_FrameTime_006ECE68;
extern PtrList_t g_ActiveShots_00797F88;
extern PtrList_t g_ActiveWeapons_00797F98;

float Vec3_Length_0060DA40(const void* v);
float Vec3_LengthSquared_0060DA30(const void* v);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
int32_t CDecals_t_Add_005E6190(const void* position, void* a1, void* a2, float minSize, float maxSize,
                               float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, float depth, int32_t type, uint8_t useWorldColours, float a14, float a15);
void* FindTypeData_00410435(const char* name);
CEntity* CreateEntity_004E12A0(void* typeData);
void Mem_Free_00580EF0(void* memory);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
int32_t CEffectManager_t_DestroyEffect_005F44E0(void* effect, int32_t destroy);
int32_t TriggerEntityEvent_005DFCC0(void* entity, int32_t event);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

uint8_t CShot_IsActive_005FE4A0(CShot* self);
void CShot_Dtor_005FE410(CShot* self);  // CShot destructor
void* CShot_CShot_005FE9D0(CShot* self, void* typeData);
void CWeapon_ClearFired_00603700(CWeapon* self);
void CMeleeWeapon_Dtor_00603710(CMeleeWeapon* self);  // CMeleeWeapon destructor
}

// @abi 0x0060DA40 st0(s0)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
// @abi 0x00410435 eax(s0)
// @abi 0x004E12A0 eax(s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x005F44E0 eax(s0,s1)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x005C0880 void(ecx)

// CEntity::classFlags values tested here.
enum : uint32_t {
    kClassPlayer = 0x20F,
    kClassResponder = 0x7001,  // has a CCollectableResponder
};

// ColResult_t::hitKind for an entity.
enum { kHitEntity = 8 };

// The frame's length in seconds, never zero or negative.
static inline float FrameTimeOrMinimum()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline void CopyDirection(float* out, const float* in)
{
    out[0] = in[0];
    out[1] = in[1];
    out[2] = in[2];
    out[3] = in[3];
}

// ---------------------------------------------------------------------------------------------
// Shots

// Gives the shot to a weapon and lets the subclass prepare itself.
// @fn 0x005FE4B0 void(ecx,s0)
extern "C" void CShot_Attach_005FE4B0(CShot* self, CWeapon* weapon)
{
    self->weapon = weapon;
    CallThis<void>(VFUNC(self, 0x8), self);
}

// Leaves a random blood pool decal, larger the faster the blood was moving.
// @fn 0x005FE4D0 void(s0,s1)
extern "C" void AddBloodPool_005FE4D0(const void* velocity, const void* position)
{
    float speed = Vec3_Length_0060DA40(velocity);
    if (speed > 8.0f) {
        speed = 8.0f;
    }
    int32_t type = RandomIntInRange_0057DBB0(0, 3) + 15;
    float size = (float)((double)speed * 0.1f);
    CDecals_t_Add_005E6190(position, nullptr, nullptr, size, size, 0.0f, 359.0f, -1, -1, -1, -1, -1.0f, type, 1,
                           1.0f, 30.0f);
}

// Counts the shot's life down, fires it on, and stops it when it is spent or out of time.
// @fn 0x005FE570 void(ecx)
extern "C" void CShot_Update_005FE570(CShot* self)
{
    float frameTime = FrameTimeOrMinimum();
    void* fire = VFUNC(self, 0x14);  // looked up before the store, as in the original
    self->timeLeft -= frameTime;
    if (CallThis<int32_t>(fire, self) != 0 || self->timeLeft <= 0.0f) {
        CallThis<void>(VFUNC(self, 0xC), self, (int32_t)1);
    }
}

// Tells the entity that was hit, or its responder, about the shot.
// @fn 0x005FE5D0 void(ecx,s0)
extern "C" void CShot_NotifyHitEntity_005FE5D0(CShot* self, ColResult_t* hit)
{
    if (hit->hitKind != kHitEntity) {
        return;
    }
    CEntity* entity = hit->entity;
    if (entity->classFlags == 0x8000001) {
        CallThis<void>(VFUNC(entity, 0x84), entity, self, hit);
    } else if ((entity->classFlags & kClassResponder) == kClassResponder) {
        CCollectableResponder* responder = ((CCollectableResponderInterface*)entity)->responder;
        CallThis<void>(VFUNC(responder, 0x30), responder, self, hit);
    }
}

// Tells the thrown object's own responder what it hit (an entity, or anything else), then the
// entity that was hit.
// @fn 0x005FE6F0 void(ecx,s0)
extern "C" void CProjectileShot_NotifyHitEntity_005FE6F0(CProjectileShot* self, ColResult_t* hit)
{
    CEntity* thrown = (CEntity*)self->hitEntity;
    if ((thrown->classFlags & kClassResponder) == kClassResponder) {
        CCollectableResponder* responder = ((CCollectableResponderInterface*)thrown)->responder;
        if (hit->hitKind == kHitEntity) {
            CallThis<void>(VFUNC(responder, 0x28), responder, hit->entity, hit);
        } else {
            CallThis<void>(VFUNC(responder, 0x2C), responder, hit);
        }
    }
    CShot_NotifyHitEntity_005FE5D0(self, hit);
}

// Active while in the live list, or while the shot's entity still has something in its clump's
// second word (?).
// @fn 0x005FE7A0 al(ecx)
extern "C" bool CProjectileShot_IsActive_005FE7A0(CProjectileShot* self)
{
    if (CShot_IsActive_005FE4A0(self)) {
        return true;
    }
    CEntity* entity = (CEntity*)self->shotEntity;
    return entity != nullptr && AT(void*, entity->clump, 0x4) != nullptr;
}

// Creates the flying entity named by the shot's type and hands it the clump of the weapon's
// collectable.
// @fn 0x005FE7D0 void(ecx)
extern "C" void CProjectileShot_CreateShotEntity_005FE7D0(CProjectileShot* self)
{
    void* entityType = FindTypeData_00410435(((CProjectileShotTypeData*)self->typeData)->projectile);
    CEntity* entity = CreateEntity_004E12A0(entityType);
    self->shotEntity = entity;
    ((CShotEntity*)entity)->shot = self;
    CEntity* collectable = (CEntity*)self->weapon->collectable;
    CallThis<void>(VFUNC(self->shotEntity, 0xC), self->shotEntity, collectable->clump);
}

// CShot's deleting destructor.
// @fn 0x005FEA00 eax(ecx,s0:b)
extern "C" CShot* CShot_DeletingDtor_005FEA00(CShot* self, uint8_t flags)
{
    CShot_Dtor_005FE410(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00600D80 eax(ecx,s0)
extern "C" CProjectileShot* CProjectileShot_CProjectileShot_00600D80(CProjectileShot* self, void* typeData)
{
    CShot_CShot_005FE9D0(self, typeData);
    self->shotEntity = nullptr;
    self->hitEntity = nullptr;
    AT(CShot*, self, 0x34) = nullptr;  // the shot linked by CThrowingWeapon_FirePrimary
    self->vtable = (void**)vt_CProjectileShot_0066CFC0;
    self->launchVelocity[0] = 0.0f;
    self->launchVelocity[1] = 0.0f;
    self->launchVelocity[2] = 0.0f;
    self->launchVelocity[3] = 0.0f;
    return self;
}

// CProjectileShot's destructor. The shot's own entity goes only when the shot is idle, the
// other one only when it is still active.
// @fn 0x00600DB0 void(ecx)
extern "C" void CProjectileShot_Dtor_00600DB0(CProjectileShot* self)
{
    void* shotEntity = self->shotEntity;
    self->vtable = (void**)vt_CProjectileShot_0066CFC0;
    if (shotEntity != nullptr && !CProjectileShot_IsActive_005FE7A0(self)) {
        CallThis<void>(VFUNC(shotEntity, 0x0), shotEntity, (int32_t)1);
        self->shotEntity = nullptr;
    }
    void* hitEntity = self->hitEntity;
    if (hitEntity != nullptr && CProjectileShot_IsActive_005FE7A0(self)) {
        CallThis<void>(VFUNC(hitEntity, 0x0), hitEntity, (int32_t)1);
        self->hitEntity = nullptr;
    }
    CShot_Dtor_005FE410(self);
}

// @fn 0x00600E10 eax(ecx,s0)
extern "C" CAreaShot* CAreaShot_CAreaShot_00600E10(CAreaShot* self, void* typeData)
{
    CShot_CShot_005FE9D0(self, typeData);
    self->reachTime = 0.0f;
    self->vtable = (void**)vt_CAreaShot_0066CFE8;
    self->growing = 0;
    return self;
}

// CProjectileShot's deleting destructor.
// @fn 0x00602B60 eax(ecx,s0:b)
extern "C" CProjectileShot* CProjectileShot_DeletingDtor_00602B60(CProjectileShot* self, uint8_t flags)
{
    CProjectileShot_Dtor_00600DB0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Starts the area growing, and puts the shot in the live list if it is not there yet.
// @fn 0x00602E70 eax(ecx,s0)
extern "C" int32_t CAreaShot_Start_00602E70(CAreaShot* self, int32_t /*unused*/)
{
    if (self->listNode == nullptr) {
        self->timeLeft = 0.0f;
        self->reachTime = 0.0f;
        self->listNode = PtrList_t_PushFront_00556F10(&g_ActiveShots_00797F88, self);
    }
    self->growing = 1;
    return 0;
}

// Takes the shot out of the live list.
// @fn 0x006032B0 void(ecx,s0)
extern "C" void CShot_Stop_006032B0(CShot* self, int32_t /*unused*/)
{
    if (self->listNode != nullptr) {
        LinkedList_t_Remove_004EBA80(&g_ActiveShots_00797F88, self->listNode);
        self->listNode = nullptr;
    }
}

// CAreaShot's deleting destructor.
// @fn 0x006033F0 eax(ecx,s0:b)
extern "C" CAreaShot* CAreaShot_DeletingDtor_006033F0(CAreaShot* self, uint8_t flags)
{
    self->vtable = (void**)vt_CAreaShot_0066CFE8;
    CShot_Stop_006032B0(self, 1);
    CShot_Dtor_005FE410(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// CWeapon

// CWeapon's destructor: deletes the shots that are not in flight, then the array.
// @fn 0x00603420 void(ecx)
extern "C" void CWeapon_Dtor_00603420(CWeapon* self)
{
    self->vtable = (void**)vt_CWeapon_0066D024;
    if (self->numShots == 0) {
        return;
    }
    for (uint32_t i = 0; i < self->numShots; i++) {
        CShot* shot = self->shots[i];
        if (shot != nullptr && !CallThis<bool>(VFUNC(shot, 0x1C), shot)) {
            shot = self->shots[i];
            if (shot != nullptr) {
                CallThis<void>(VFUNC(shot, 0x0), shot, (int32_t)1);
            }
            self->shots[i] = nullptr;
        }
    }
    Mem_Free_00580EF0(self->shots);
}

// The weapon type's name, or null when it is empty.
// @fn 0x006034A0 eax(ecx)
extern "C" char* CWeapon_GetTypeName_006034A0(CWeapon* self)
{
    if (self->typeData->name.length == 0) {
        return nullptr;
    }
    return self->typeData->name.text;
}

// @fn 0x006034C0 eax(ecx)
extern "C" int32_t CWeapon_CanFirePrimary_006034C0(CWeapon* self)
{
    if (self->numShots == 0) {
        return 0;
    }
    CShot* shot = self->shots[0];
    return CallThis<bool>(VFUNC(shot, 0x1C), shot) ? 0 : 1;
}

// @fn 0x006034E0 eax(ecx)
extern "C" int32_t CWeapon_CanFireSecondary_006034E0(CWeapon* self)
{
    if (self->numShots <= 1) {
        return 0;
    }
    CShot* shot = self->shots[1];
    return CallThis<bool>(VFUNC(shot, 0x1C), shot) ? 0 : 1;
}

// Aims along the given direction, or along the weapon's matrix when it is zero.
// @fn 0x00603560 void(ecx,s0)
extern "C" void CWeapon_SetDirection_00603560(CWeapon* self, const float* direction)
{
    if (Vec3_LengthSquared_0060DA30(direction) > 0.0f) {
        CopyDirection(self->direction, direction);
    } else {
        CopyDirection(self->direction, self->matrix->m[2]);
    }
}

// Starts the first shot. Unless forced, only when the weapon can fire it.
// @fn 0x006035C0 eax(ecx,s0)
extern "C" int32_t CWeapon_FirePrimary_006035C0(CWeapon* self, int32_t force)
{
    if (force == 0 && CallThis<int32_t>(VFUNC(self, 0x24), self) == 0) {
        return 0;
    }
    CopyDirection(self->shots[0]->direction, self->direction);
    CShot* shot = self->shots[0];
    self->fired = CallThis<int32_t>(VFUNC(shot, 0x4), shot, (int32_t)1);
    self->currentShot = self->shots[0];
    return 1;
}

// Fires the first shot at once, without starting it. Unless forced, only when the weapon can
// fire it. Returns what the shot returns.
// @fn 0x00603620 eax(ecx,s0)
extern "C" int32_t CWeapon_FireShot_00603620(CWeapon* self, int32_t force)
{
    if (force == 0 && CallThis<int32_t>(VFUNC(self, 0x24), self) == 0) {
        return 0;
    }
    CShot* shot = self->shots[0];
    // The original looks the function up in the middle of copying the direction.
    uint8_t* vtable = AT(uint8_t*, shot, 0x0);
    shot->direction[0] = self->direction[0];
    float directionY = self->direction[1];
    void* fire = AT(void*, vtable, 0x14);
    shot->direction[1] = directionY;
    shot->direction[2] = self->direction[2];
    shot->direction[3] = self->direction[3];
    return CallThis<int32_t>(fire, shot);
}

// Starts the second shot. Unless forced, only when the weapon can fire it.
// @fn 0x00603670 eax(ecx,s0)
extern "C" int32_t CWeapon_FireSecondary_00603670(CWeapon* self, int32_t force)
{
    if (force == 0 && CallThis<int32_t>(VFUNC(self, 0x28), self) == 0) {
        return 0;
    }
    CopyDirection(self->shots[1]->direction, self->direction);
    CShot* shot = self->shots[1];
    self->fired = CallThis<int32_t>(VFUNC(shot, 0x4), shot, (int32_t)1);
    self->currentShot = self->shots[1];
    return 1;
}

// Fires in query mode: only finds what would be hit (testHitEntity) and does no damage.
// @fn 0x006036D0 eax(ecx,s0)
extern "C" int32_t CWeapon_TestFire_006036D0(CWeapon* self, int32_t force)
{
    self->testFire = 1;
    self->testHitEntity = nullptr;
    CallThis<void>(VFUNC(self, 0x8), self, force);
    self->testFire = 0;
    return 1;
}

// CWeapon's deleting destructor.
// @fn 0x00603BA0 eax(ecx,s0:b)
extern "C" CWeapon* CWeapon_DeletingDtor_00603BA0(CWeapon* self, uint8_t flags)
{
    CWeapon_Dtor_00603420(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Ties the weapon to a frame's world matrix (the clump's root frame when none is given) and
// aims along it.
// @fn 0x00603BC0 void(ecx,s0,s1)
extern "C" void CWeapon_SetFrame_00603BC0(CWeapon* self, Clump_t* clump, Frame_t* frame)
{
    if (frame == nullptr) {
        frame = clump->rootFrame;
    }
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    self->matrix = &frame->world;
    CopyDirection(self->direction, frame->world.m[2]);
}

// Takes the weapon out of the active list and away from its owner.
// @fn 0x00604E20 void(ecx)
extern "C" void CWeapon_RemoveFromActiveList_00604E20(CWeapon* self)
{
    PtrListNode_t* listNode = AT(PtrListNode_t*, self, 0x10);
    if (listNode != nullptr) {
        LinkedList_t_Remove_004EBA80(&g_ActiveWeapons_00797F98, listNode);
        AT(PtrListNode_t*, self, 0x10) = nullptr;
    }
    self->ped = nullptr;
}

// ---------------------------------------------------------------------------------------------
// CThrowingWeapon and CMeleeWeapon

// Throws: links the second shot to the first one and passes on the fuse time, if there is one.
// @fn 0x00603730 eax(ecx,s0)
extern "C" int32_t CThrowingWeapon_FirePrimary_00603730(CThrowingWeapon* self, int32_t force)
{
    if (CWeapon_FirePrimary_006035C0(self, force) == 0) {
        return 0;
    }
    if (self->numShots > 1) {
        AT(CShot*, self->shots[0], 0x34) = self->shots[1];
    }
    if (self->fuseTime > 0.0f) {
        self->shots[0]->timeLeft = self->fuseTime;
    }
    self->fuseTime = 0.0f;
    return 1;
}

// CMeleeWeapon's deleting destructor.
// @fn 0x00603C70 eax(ecx,s0:b)
extern "C" CMeleeWeapon* CMeleeWeapon_DeletingDtor_00603C70(CMeleeWeapon* self, uint8_t flags)
{
    CMeleeWeapon_Dtor_00603710(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// CAmmoWeapon

// Splits a number of rounds between the clip and the reserve, up to the type's maximum.
// @fn 0x006037C0 void(ecx,s0)
extern "C" void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo)
{
    CAmmoWeaponTypeData* type = (CAmmoWeaponTypeData*)self->typeData;
    uint32_t clipSize = (uint32_t)type->clipAmmo;
    if (ammo <= clipSize) {
        self->clipAmmo = ammo;
        self->reserveAmmo = 0;
        AT(uint32_t, self, 0x68) = ammo;  // the clip's content when last set (?)
        return;
    }
    uint32_t maxAmmo = (uint32_t)type->maxClips * clipSize;
    if (ammo > maxAmmo) {
        ammo = maxAmmo;
    }
    self->clipAmmo = clipSize;
    self->reserveAmmo = ammo - clipSize;
    AT(uint32_t, self, 0x68) = clipSize;
}

// @fn 0x00603810 eax(ecx)
extern "C" int32_t CAmmoWeapon_IsReserveFull_00603810(CAmmoWeapon* self)
{
    CAmmoWeaponTypeData* type = (CAmmoWeaponTypeData*)self->typeData;
    uint32_t maxReserve = ((uint32_t)type->maxClips - 1) * (uint32_t)type->clipAmmo;
    return self->reserveAmmo >= maxReserve;
}

// Adds rounds to the reserve, up to its maximum. Returns 0 when it was already full.
// @fn 0x00603830 eax(ecx,s0)
extern "C" int32_t CAmmoWeapon_AddReserveAmmo_00603830(CAmmoWeapon* self, uint32_t ammo)
{
    CAmmoWeaponTypeData* type = (CAmmoWeaponTypeData*)self->typeData;
    uint32_t maxReserve = ((uint32_t)type->maxClips - 1) * (uint32_t)type->clipAmmo;
    if (self->reserveAmmo >= maxReserve) {
        return 0;
    }
    uint32_t reserve = ammo + self->reserveAmmo;
    self->reserveAmmo = reserve <= maxReserve ? reserve : maxReserve;
    return 1;
}

// Adds to the value accumulated this frame, up to the type's limit. At the limit it cuts
// *amount down to what still fitted and returns 1. Despite the field's name this is damage: a
// shotgun's pellets on the player, limited by MAX_PLAYER_SHOTGUN_DAMAGE.
// @fn 0x00603870 eax(ecx,s0)
extern "C" int32_t CAmmoWeapon_LimitShotgunDamage_00603870(CAmmoWeapon* self, float* amount)
{
    float limit = ((CAmmoWeaponTypeData*)self->typeData)->maxPlayerShotgunDamage;
    double total = (double)self->spread + *amount;
    if (limit <= total) {
        *amount = limit - self->spread;
        self->spread = limit;
        return 1;
    }
    self->spread = (float)total;
    return 0;
}

// Ready when the next pooled shot is idle, the fire delay is over and the clip is not empty.
// @fn 0x006038E0 eax(ecx)
extern "C" int32_t CAmmoWeapon_CanFirePrimary_006038E0(CAmmoWeapon* self)
{
    CShot* shot = self->shotPool[self->nextShot];
    if (!CallThis<bool>(VFUNC(shot, 0x1C), shot) && self->fireDelay == 0.0f && self->clipAmmo > 0) {
        return 1;
    }
    return 0;
}

// @fn 0x00603920 void(ecx)
extern "C" void CAmmoWeapon_DestroyFlashEffect_00603920(CAmmoWeapon* self)
{
    void* flashEffect = AT(void*, self, 0x94);
    if (flashEffect != nullptr) {
        CEffectManager_t_DestroyEffect_005F44E0(flashEffect, 1);
        AT(void*, self, 0x94) = nullptr;
    }
}

// Moves rounds from the reserve to the clip: as many as given, or as many as fit when the
// number is zero or too large. Only the player's reserve goes down, unless it runs out.
// Returns 0 when there is no reserve.
// @fn 0x00603950 eax(ecx,s0)
extern "C" int32_t CAmmoWeapon_Reload_00603950(CAmmoWeapon* self, int32_t count)
{
    CAmmoWeaponTypeData* type = (CAmmoWeaponTypeData*)self->typeData;
    if (self->reserveAmmo == 0) {
        return 0;
    }
    if (self->ped != nullptr) {
        TriggerEntityEvent_005DFCC0(self->ped, 0x47);
    }
    int32_t rounds = (int32_t)((uint32_t)type->clipAmmo - self->clipAmmo);
    if (count > 0 && rounds >= count) {
        rounds = count;
    }
    uint32_t reserve = self->reserveAmmo;
    if ((uint32_t)rounds >= reserve) {
        self->clipAmmo += reserve;
        self->reserveAmmo = 0;
        return 1;
    }
    self->clipAmmo += (uint32_t)rounds;
    CEntity* owner = (CEntity*)self->ped;
    if (owner != nullptr && owner->classFlags == kClassPlayer) {
        self->reserveAmmo = reserve - (uint32_t)rounds;
    }
    return 1;
}

// Counts the fire and reload delays down to zero and clears what was accumulated last frame.
// @fn 0x006039D0 void(ecx)
extern "C" void CAmmoWeapon_Update_006039D0(CAmmoWeapon* self)
{
    CWeapon_ClearFired_00603700(self);
    if (self->fireDelay != 0.0f) {
        self->fireDelay -= FrameTimeOrMinimum();
        if (self->fireDelay < 0.0f) {
            self->fireDelay = 0.0f;
        }
    }
    if (self->reloadDelay != 0.0f) {
        self->reloadDelay -= FrameTimeOrMinimum();
        if (self->reloadDelay < 0.0f) {
            self->reloadDelay = 0.0f;
        }
    }
    self->spread = 0.0f;
}

// CAmmoWeapon's destructor: deletes the pooled shots that are not in flight, the pool and the
// flash effect.
// @fn 0x00603F90 void(ecx)
extern "C" void CAmmoWeapon_Dtor_00603F90(CAmmoWeapon* self)
{
    self->vtable = (void**)vt_CAmmoWeapon_0066D084;
    if (self->shotPool != nullptr) {
        for (uint32_t i = 0; i < self->shotPoolSize; i++) {
            CShot* shot = self->shotPool[i];
            if (!CallThis<bool>(VFUNC(shot, 0x1C), shot)) {
                shot = self->shotPool[i];
                if (shot != nullptr) {
                    CallThis<void>(VFUNC(shot, 0x0), shot, (int32_t)1);
                }
            }
        }
        Mem_Free_00580EF0(self->shotPool);
    }
    CAmmoWeapon_DestroyFlashEffect_00603920(self);
    CWeapon_Dtor_00603420(self);
}

// Same as CWeapon_SetFrame; for a gun the frame is the muzzle.
// @fn 0x00604910 void(ecx,s0,s1)
extern "C" void CAmmoWeapon_SetFrame_00604910(CAmmoWeapon* self, Clump_t* clump, Frame_t* frame)
{
    if (frame == nullptr) {
        frame = clump->rootFrame;
    }
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    self->matrix = &frame->world;
    CopyDirection(self->direction, frame->world.m[2]);
}

// CAmmoWeapon's deleting destructor.
// @fn 0x00604980 eax(ecx,s0:b)
extern "C" CAmmoWeapon* CAmmoWeapon_DeletingDtor_00604980(CAmmoWeapon* self, uint8_t flags)
{
    CAmmoWeapon_Dtor_00603F90(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
