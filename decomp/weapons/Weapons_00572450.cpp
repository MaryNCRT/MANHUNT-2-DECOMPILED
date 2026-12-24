// The character's inventory (one item per slot), the petrol puddle of the environmental
// executions, collectables that hand their events to a "responder" (thrown objects such as
// bricks and bottles), and a few questions about shots.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CThrowable.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/DecalType_t.h"
#include "mh2/classes/Decal_t.h"
#include "mh2/classes/GasPuddle.h"
#include "mh2/classes/String_t.h"

enum {
    kClassWeapon = 0x3001,  // CEntity::classFlags, all bits set

    kEntityInLists = 4,         // CEntity::flags
    kCollectableDropped = 2,    // CCollectable::collectableFlags
    kPedFlagAiming = 0x200,   // CPed::pedFlags (?)
    kPedFlag1000000 = 0x1000000,

    kWeaponClassGun = 3,

    kHitEntity = 8,  // ColResult_t::hitKind

    kBodyStateWallFireFirst = 0x31,  // CPedBodyAnim_t::currentState
    kBodyStateWallFireLast = 0x37,

    kDecalShadow = 8,  // the decal type the puddle is drawn with

    kDeleteMemory = 1,  // flags of the deleting destructors
};

// CThrowable::state (names guessed from how CThrowable_Process moves between them)
enum {
    kThrowNone = 0,
    kThrowHeld = 1,
    kThrowPressed = 2,
    kThrowAiming = 4,
    kThrowReleased = 5,
};

extern "C" {
extern uint8_t vt_CInventory_00667A84[];
extern uint8_t vt_GasPuddle_00668E14[];
extern uint8_t vt_CCollectableResponder_00669A24[];
extern uint8_t vt_CCollectableResponderInterface_00669A84[];
extern uint8_t vt_CThrowable_00669B2C[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern ColResult_t** g_SphereContacts_00705140;
extern DecalType_t g_DecalTypes_0078FCA0[];
extern int32_t g_NextDecal_00790104;  // the entry CDecals_t_Add fills
extern Decal_t* g_Decals_00790118;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
bool String_t_Equals_005FDA80(String_t* self, const char* other);

// @abi 0x004E6210 void(ecx)
void CEntity_RemoveFromLists_004E6210(CEntity* self);
// @abi 0x004E1DC0 eax(ecx)
String_t* CEntity_GetTypeName_004E1DC0(CEntity* self);
// @abi 0x004E3000 void(ecx,s0)
void CEntity_CollisionResponse_004E3000(CEntity* self, word_t a1);
void COddEntity_PreRender_004ED290(COddEntity* self);
// @abi 0x00526970 eax(ecx)
int32_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00526CF0 void(ecx)
void CCollectable_PreUpdate_00526CF0(CCollectable* self);
// @abi 0x00528830 void(ecx)
void CCollectable_UpdateAttachToHand_00528830(CCollectable* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);

// @abi 0x0052AC20 eax(ecx,s0)
void* CWeaponCollectable_CWeaponCollectable_0052AC20(CWeaponCollectable* self, CCollectableTypeData* type);
// @abi 0x0052B090 void(ecx)
void CWeaponCollectable_Destructor_0052B090(CWeaponCollectable* self);
// @abi 0x0052A260 eax(ecx,s0,s1,s2,s3)
int32_t CWeaponCollectable_TryPickup_0052A260(
    CWeaponCollectable* self, CPed* ped, int32_t replaceHeld, int32_t select, int32_t a4);
// @abi 0x0052B310 eax(ecx)
int32_t CWeaponCollectable_Drop_0052B310(CWeaponCollectable* self);
// @abi 0x00527EB0 void(ecx)
void CWeaponCollectable_OnStreamIn_00527EB0(CWeaponCollectable* self);
// @abi 0x00527FA0 void(ecx)
void CWeaponCollectable_OnStreamOut_00527FA0(CWeaponCollectable* self);
// @abi 0x005276A0 eax(ecx,s0,s1:b,s2:b)
int32_t CWeaponCollectable_CanAttack_005276A0(
    CWeaponCollectable* self, int32_t attackMode, uint8_t a2, uint8_t a3);
// @abi 0x00528E80 void(ecx,s0)
void CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t attackMode);
// @abi 0x005B67D0 eax(ecx,s0)
void* CCollectableResponder_Ctor_005B67D0(CCollectableResponder* self, int32_t a1);

// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t a1);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00506400 void(ecx)
void CPed_FinishWallFire_00506400(CPed* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x00475860 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireFinished_00475860(CPedBodyAnim_t* self);

// @abi 0x004DB590 eax()
int32_t HasSphereContacts_004DB590();
// @abi 0x00434A82 eax()
uint32_t GetSphereContactCount_00434A82();

void EnvironmentalExecution_Destructor_00537160(EnvironmentalExecution* self);
void GasPuddle_StopGrowing_0059A3A0(GasPuddle* self);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
    float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue, int32_t alpha,
    float depth, int32_t type, bool a14, float a15, float a16);
}

static CCollectable* ItemInSlot(CInventory* inventory, uint32_t slot)
{
    return (CCollectable*)inventory->slots[slot];
}

static int32_t CollectableTypeOf(CCollectable* item)
{
    return ((CCollectableTypeData*)item->typeData)->collectableType;
}

static bool IsWeapon(CEntity* entity)
{
    return (entity->classFlags & kClassWeapon) == kClassWeapon;
}

// ---- CInventory ----

// Makes an empty inventory with a fixed number of slots.
// @fn 0x00572450 eax(ecx,s0,s1)
extern "C" CInventory* CInventory_CInventory_00572450(CInventory* self, void* owner, uint32_t numSlots)
{
    self->owner = owner;
    self->numSlots = numSlots;
    self->vtable = (void**)vt_CInventory_00667A84;

    // A size that does not fit 32 bits becomes one that cannot be allocated.
    uint64_t bytes = (uint64_t)numSlots * sizeof(void*);
    self->slots = (void**)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes);
    for (uint32_t i = 0; i < self->numSlots; i++) {
        self->slots[i] = nullptr;
    }
    return self;
}

// Deletes every item still carried, then the slots.
// @fn 0x005724B0 void(ecx)
extern "C" void CInventory_Dtor_005724B0(CInventory* self)
{
    self->vtable = (void**)vt_CInventory_00667A84;
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CCollectable* item = ItemInSlot(self, i);
        if (!item) {
            continue;
        }
        if (item->flags & kEntityInLists) {
            CEntity_RemoveFromLists_004E6210(item);
            ItemInSlot(self, i)->flags &= ~kEntityInLists;
        }
        item = ItemInSlot(self, i);
        if (item) {
            CallThis<void>(VFUNC(item, 0x00), item, (int32_t)kDeleteMemory);
        }
    }
    Mem_Free_00580EF0(self->slots);
}

// Puts an item in the slot of its class. Returns 0 when that slot is taken.
// @fn 0x00572510 eax(ecx,s0)
extern "C" int32_t CInventory_AddItem_00572510(CInventory* self, CCollectable* item)
{
    int32_t slot = CCollectable_GetSlotClass_00526970(item);
    if (self->slots[slot]) {
        return 0;
    }
    self->slots[slot] = item;
    return 1;
}

// Empties the slot of the item's class; if it is the selected one, the owner puts it away first.
// @fn 0x00572540 void(ecx,s0)
extern "C" void CInventory_RemoveItem_00572540(CInventory* self, CCollectable* item)
{
    int32_t currentSlot = ((CPed*)self->owner)->currentSlot;
    if (currentSlot == CCollectable_GetSlotClass_00526970(item)) {
        CallThis<void>(VFUNC(self->owner, 0x78), self->owner, 0, 1);
        ((CPed*)self->owner)->wantedSlot = 0;
    }
    int32_t slot = CCollectable_GetSlotClass_00526970(item);
    self->slots[slot] = nullptr;
}

// The next slot after `slot` that holds a weapon, or -1.
// @fn 0x005725C0 eax(ecx,s0)
extern "C" int32_t CInventory_FindNextWeaponSlot_005725C0(CInventory* self, int32_t slot)
{
    int32_t numSlots = (int32_t)self->numSlots;
    do {
        slot++;
        if (slot == numSlots) {
            return -1;
        }
        CCollectable* item = (CCollectable*)self->slots[slot];
        if (item && IsWeapon(item)) {
            return slot;
        }
    } while (slot != -1);
    return slot;
}

// How many slots hold an item with this type name.
// @fn 0x00572600 eax(ecx,s0)
extern "C" int32_t CInventory_CountItemsOfType_00572600(CInventory* self, const String_t* typeName)
{
    int32_t count = 0;
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CCollectable* item = ItemInSlot(self, i);
        if (item) {
            String_t* itemType = CEntity_GetTypeName_004E1DC0(item);
            if (String_t_Equals_005FDA80(itemType, typeName->text)) {
                count++;
            }
        }
    }
    return count;
}

// The item with this entity name, or null.
// @fn 0x00572650 eax(ecx,s0)
extern "C" CCollectable* CInventory_FindItemByName_00572650(CInventory* self, const char* name)
{
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CCollectable* item = ItemInSlot(self, i);
        if (item && String_t_Equals_005FDA80((String_t*)&item->name, name)) {
            return ItemInSlot(self, i);
        }
    }
    return nullptr;
}

// The item of this collectable type and its slot, or null (the slot is then left alone).
// @fn 0x005726A0 eax(ecx,s0,s1)
extern "C" CCollectable* CInventory_FindItemByTypeId_005726A0(CInventory* self, int32_t type, uint32_t* slot)
{
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CCollectable* item = ItemInSlot(self, i);
        if (item && CollectableTypeOf(item) == type) {
            *slot = i;
            return ItemInSlot(self, i);
        }
    }
    return nullptr;
}

// The item of this collectable type, or null.
// @fn 0x005726F0 eax(ecx,s0)
extern "C" CCollectable* CInventory_FindItemByTypeId2_005726F0(CInventory* self, int32_t type)
{
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CCollectable* item = ItemInSlot(self, i);
        if (item && CollectableTypeOf(item) == type) {
            return item;
        }
    }
    return nullptr;
}

// The slot that holds an item of this collectable type, or -1.
// @fn 0x00572740 eax(ecx,s0)
extern "C" int32_t CInventory_FindSlotIndex_00572740(CInventory* self, int32_t type)
{
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CCollectable* item = ItemInSlot(self, i);
        if (item && CollectableTypeOf(item) == type) {
            return (int32_t)i;
        }
    }
    return -1;
}

// The first slot whose item fires a weapon of this class, or -1.
// @fn 0x00572780 eax(ecx,s0)
extern "C" int32_t CInventory_FindSlotByWeaponClass_00572780(CInventory* self, int32_t weaponClass)
{
    for (uint32_t i = 0; i < self->numSlots; i++) {
        CWeaponCollectable* item = (CWeaponCollectable*)self->slots[i];
        if (item && IsWeapon(item) && item->primaryShot
            && CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) == weaponClass) {
            return (int32_t)i;
        }
    }
    return -1;
}

// @fn 0x00572B20 eax(ecx,s0:b)
extern "C" CInventory* CInventory_ScalarDeletingDtor_00572B20(CInventory* self, uint8_t flags)
{
    CInventory_Dtor_005724B0(self);
    if (flags & kDeleteMemory) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Is this a gun with ammunition left, in the clip or in reserve?
// @fn 0x00599CB0 al(eax)
extern "C" bool IsGunWithAmmo_00599CB0(CWeaponCollectable* item)
{
    if (!item || !IsWeapon(item)) {
        return false;
    }
    if (CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) != kWeaponClassGun) {
        return false;
    }
    CAmmoWeapon* gun = (CAmmoWeapon*)item->primaryShot;
    return gun->reserveAmmo != 0 || gun->clipAmmo != 0;
}

// ---- GasPuddle ----

// Draws the puddle as a decal on the ground below it. It always reuses the decal entry it got
// when it was placed, so the ring index of the decals is swapped for the time of the call.
// @fn 0x0059A270 void(ecx,s0,s1:b)
extern "C" void GasPuddle_DrawShadow_0059A270(GasPuddle* self, float size, bool visible)
{
    int32_t savedNextDecal = g_NextDecal_00790104;
    Vec4 direction = {0.0f, 1.0f, 0.0f, 0.0f};

    g_DecalTypes_0078FCA0[kDecalShadow].alpha = visible ? 0xFF : 0;
    g_NextDecal_00790104 = self->shadowIndex;

    uint8_t* frame = *(uint8_t**)self->clump;
    const Vec4* position = (const Vec4*)(frame + 0x70);
    CDecals_t_Add_005E6190(position, &direction, nullptr, size, size, self->angle, self->angle,
        -1, -1, -1, -1, -1.0f, kDecalShadow, true, 1.0f, 90.0f);

    g_NextDecal_00790104 = savedNextDecal;
}

// Lets the puddle's decal fade out: its life is cut to what its alpha still needs.
// @fn 0x0059A320 void(ecx)
extern "C" void GasPuddle_ReleaseShadow_0059A320(GasPuddle* self)
{
    Decal_t* decal = &g_Decals_00790118[self->shadowIndex];
    int32_t fadeFrames = decal->alpha / 10 - 1;
    if (decal->life > fadeFrames) {
        decal->life = fadeFrames;
    }
}

// @fn 0x0059A360 void(ecx)
extern "C" void GasPuddle_StartGrowing_0059A360(GasPuddle* self)
{
    if (self->growing) {
        return;
    }
    g_DecalTypes_0078FCA0[kDecalShadow].alpha = 0xFF;
    self->growing = true;
    self->startTime = (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// @fn 0x005A0A10 void(ecx)
extern "C" void GasPuddle_Dtor_005A0A10(GasPuddle* self)
{
    self->vtable = (void**)vt_GasPuddle_00668E14;
    GasPuddle_ReleaseShadow_0059A320(self);
    GasPuddle_StopGrowing_0059A3A0(self);
    EnvironmentalExecution_Destructor_00537160(self);
}

// Grows the puddle a little each frame, more slowly the longer it has been growing, until it
// is 2.7 across. The step does not depend on the frame time.
// @fn 0x005A0A30 void(ecx)
extern "C" void GasPuddle_UpdateSize_005A0A30(GasPuddle* self)
{
    if (!self->growing) {
        return;
    }
    if (!(self->size <= 2.7f)) {
        GasPuddle_StopGrowing_0059A3A0(self);
        return;
    }
    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    float elapsed = (float)((double)now - self->startTime);
    float slowdown = (float)((double)elapsed * 0.4f);
    float exponent = (float)(-3.0 - slowdown);
    float step = (float)exp(exponent);
    self->size = (float)((double)step + self->size);
}

// @fn 0x005A4060 eax(ecx,s0:b)
extern "C" GasPuddle* GasPuddle_ScalarDeletingDtor_005A4060(GasPuddle* self, uint8_t flags)
{
    GasPuddle_Dtor_005A0A10(self);
    if (flags & kDeleteMemory) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- CThrowable: the responder of objects that can be thrown ----

// The owner attacks with the object (vtable slot 0x0C). The entity hit last is not used.
// @fn 0x005B6620 void(ecx,s0)
extern "C" void CThrowable_OnAttack_005B6620(CThrowable* self, CEntity* /*lastHit*/)
{
    CWeaponCollectable* item = (CWeaponCollectable*)self->owner;
    CPed* ped = (CPed*)item->owner;
    CWeaponCollectable_StartAttack_00528E80(item, 0);
    CPed_SetCombatStanceTimer_00503280(ped, 0);
    CPed_SetPedFlag_004F95C0(ped, kPedFlagAiming, 0);
    if (ped->m_pBodyAnim->currentState == kBodyStateWallFireLast) {
        CPed_FinishWallFire_00506400(ped);
    }
}

// The attack button was pressed (vtable slot 0x54): starts a throw, or lets go of one that is
// being aimed. Returns 0 when the throw is in a state that takes no input.
// @fn 0x005B6670 eax(ecx,s0)
extern "C" int32_t CThrowable_RequestAttack_005B6670(CThrowable* self, int32_t /*attackMode*/)
{
    if (self->state == kThrowAiming) {
        self->state = kThrowReleased;
        return 1;
    }
    if (self->state == kThrowHeld || self->state == kThrowNone) {
        self->state = kThrowPressed;
        return 1;
    }
    return 0;
}

// Ends the shot in progress (vtable slot 0x38).
// @fn 0x005B67B0 void(ecx)
extern "C" void CThrowable_StopShot_005B67B0(CThrowable* self)
{
    CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)self->owner)->primaryShot;
    CShot* shot = weapon->currentShot;
    if (shot) {
        CallThis<void>(VFUNC(shot, 0x0C), shot, 1);
    }
}

// ---- CCollectableResponderInterface: a weapon that forwards its events to its responder ----

// @fn 0x005B6800 void(ecx)
extern "C" void CCollectableResponderInterface_Dtor_005B6800(CCollectableResponderInterface* self)
{
    self->vtable = (void**)vt_CCollectableResponderInterface_00669A84;
    if (self->responder) {
        CallThis<void>(VFUNC(self->responder, 0x08), self->responder);
        if (self->responder) {
            CallThis<void>(VFUNC(self->responder, 0x00), self->responder, (int32_t)kDeleteMemory);
        }
    }
    CWeaponCollectable_Destructor_0052B090(self);
}

// Tells the responder about everything touched this frame, unless the object lies dropped, then
// does the normal collision response.
// @fn 0x005B6840 void(ecx,s0)
extern "C" void CCollectableResponderInterface_OnCollision_005B6840(CCollectableResponderInterface* self, word_t a1)
{
    if (!(self->collectableFlags & kCollectableDropped) && HasSphereContacts_004DB590()) {
        for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
            ColResult_t* contact = g_SphereContacts_00705140[i];
            CCollectableResponder* responder = self->responder;
            if (contact->hitKind == kHitEntity) {
                CallThis<void>(VFUNC(responder, 0x28), responder, contact->entity, contact);
            } else {
                CallThis<void>(VFUNC(responder, 0x2C), responder, contact);
            }
        }
    }
    CEntity_CollisionResponse_004E3000(self, a1);
}

// The responder hears of every attempt, also of one that failed.
// @fn 0x005B68C0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CCollectableResponderInterface_TryPickup_005B68C0(
    CCollectableResponderInterface* self, CPed* ped, int32_t replaceHeld, int32_t select, int32_t a4)
{
    int32_t pickedUp = CWeaponCollectable_TryPickup_0052A260(self, ped, replaceHeld, select, a4);
    CallThis<void>(VFUNC(self->responder, 0x14), self->responder);
    return pickedUp;
}

// @fn 0x005B6900 eax(ecx)
extern "C" int32_t CCollectableResponderInterface_Drop_005B6900(CCollectableResponderInterface* self)
{
    if (!CWeaponCollectable_Drop_0052B310(self)) {
        return 0;
    }
    CallThis<void>(VFUNC(self->responder, 0x18), self->responder);
    return 1;
}

// @fn 0x005B6930 void(ecx)
extern "C" void CCollectableResponderInterface_OnStreamIn_005B6930(CCollectableResponderInterface* self)
{
    CWeaponCollectable_OnStreamIn_00527EB0(self);
    CallThis<void>(VFUNC(self->responder, 0x1C), self->responder);
}

// @fn 0x005B6950 void(ecx)
extern "C" void CCollectableResponderInterface_OnStreamOut_005B6950(CCollectableResponderInterface* self)
{
    CWeaponCollectable_OnStreamOut_00527FA0(self);
    CallThis<void>(VFUNC(self->responder, 0x20), self->responder);
}

// Carries out the attack that was asked for (vtable slot 0x88): mode 1 or 2, with the entity
// the responder touched last, if any.
// @fn 0x005B6970 void(ecx)
extern "C" void CCollectableResponderInterface_DoAttack_005B6970(CCollectableResponderInterface* self)
{
    int32_t mode = self->visibleInHand;  // (?) the same field serves as an attack mode here
    if (mode == 0) {
        mode = self->attackMode;
    }

    CCollectableResponder* responder = self->responder;
    ColResult_t* lastContact = &AT(ColResult_t, responder, 0x04);
    CEntity* lastHit = nullptr;
    if (lastContact->hitKind == kHitEntity) {
        lastHit = lastContact->entity;
    }

    if (mode == 1) {
        CallThis<void>(VFUNC(responder, 0x0C), responder, lastHit);
    } else if (mode == 2) {
        CallThis<void>(VFUNC(responder, 0x10), responder, lastHit);
    }
    self->attackMode = 0;
}

// @fn 0x005B69D0 void(ecx)
extern "C" void CCollectableResponderInterface_UpdateAttachToHand_005B69D0(CCollectableResponderInterface* self)
{
    CCollectable_UpdateAttachToHand_00528830(self);
    CallThis<void>(VFUNC(self->responder, 0x24), self->responder);
}

// @fn 0x005B69F0 void(ecx)
extern "C" void CCollectableResponderInterface_PreRender_005B69F0(CCollectableResponderInterface* self)
{
    COddEntity_PreRender_004ED290(self);
    CallThis<void>(VFUNC(self->responder, 0x24), self->responder);
}

// Runs the responder while the object is the one its owner holds.
// @fn 0x005B6A10 void(ecx)
extern "C" void CCollectableResponderInterface_Process_005B6A10(CCollectableResponderInterface* self)
{
    CCollectable_PreUpdate_00526CF0(self);
    if (self->owner && CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->owner) == self) {
        CallThis<void>(VFUNC(self->responder, 0x24), self->responder);
    }
}

// Asks the responder whether the attack may start. With a2 set, while the ped has flag 0x1000000
// or while it is still in a wall-fire animation, the normal weapon rules decide instead, or
// the answer is no when a3 is set.
// @fn 0x005B6A40 eax(ecx,s0,s1:b,s2:b)
extern "C" int32_t CCollectableResponderInterface_CanAttack_005B6A40(
    CCollectableResponderInterface* self, int32_t attackMode, uint8_t a2, uint8_t a3)
{
    CPed* ped = (CPed*)self->owner;
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (!a2 && !(ped->pedFlags & kPedFlag1000000)) {
        int32_t state = bodyAnim->currentState;
        bool inWallFire = state >= kBodyStateWallFireFirst && state <= kBodyStateWallFireLast;
        if (!inWallFire || CPedBodyAnim_t_IsWallFireFinished_00475860(bodyAnim)) {
            self->attackMode = (uint8_t)attackMode;
            return CallThis<int32_t>(VFUNC(self->responder, 0x54), self->responder, attackMode);
        }
    }
    if (a3) {
        return 0;
    }
    return CWeaponCollectable_CanAttack_005276A0(self, attackMode, a2, 0);
}

// @fn 0x005B6CB0 eax(ecx,s0:b)
extern "C" CCollectableResponder* CCollectableResponder_ScalarDeletingDtor_005B6CB0(
    CCollectableResponder* self, uint8_t flags)
{
    self->vtable = (void**)vt_CCollectableResponder_00669A24;
    if (flags & kDeleteMemory) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x005B6CD0 void(ecx)
extern "C" void CThrowable_SetHeld_005B6CD0(CThrowable* self)
{
    if (self->state == kThrowNone) {
        self->state = kThrowHeld;
    }
}

// Makes the collectable and, for the types that can be thrown, its responder. For any other type
// the original uses the responder pointer without ever setting it, and it uses a null one when the
// allocation fails.
// @fn 0x005B6CF0 eax(ecx,s0)
extern "C" CCollectableResponderInterface* CCollectableResponderInterface_Ctor_005B6CF0(
    CCollectableResponderInterface* self, CCollectableTypeData* type)
{
    CWeaponCollectable_CWeaponCollectable_0052AC20(self, type);
    self->vtable = (void**)vt_CCollectableResponderInterface_00669A84;

    switch (type->collectableType) {
    case 0x05:
    case 0x16:
    case 0x3A:
    case 0x5D:
    case 0x67:
    case 0x81:
    case 0x8B:
    case 0x8C:
    case 0x8E: {
        CThrowable* throwable = (CThrowable*)Mem_Alloc_00580ED0(sizeof(CThrowable));
        if (throwable) {
            CCollectableResponder_Ctor_005B67D0(throwable, 10);
            throwable->vtable = (void**)vt_CThrowable_00669B2C;
            throwable->state = kThrowNone;
        }
        self->responder = throwable;
        break;
    }
    }

    self->responder->owner = self;
    CallThis<void>(VFUNC(self->responder, 0x04), self->responder);
    return self;
}

// @fn 0x005B6E10 eax(ecx,s0:b)
extern "C" CCollectableResponderInterface* CCollectableResponderInterface_ScalarDeletingDtor_005B6E10(
    CCollectableResponderInterface* self, uint8_t flags)
{
    CCollectableResponderInterface_Dtor_005B6800(self);
    if (flags & kDeleteMemory) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Shots ----

// Is the torso in state 6, 7 or 8 with the one animation that belongs to it (0x7C, 0x91, 0xA6)?
// CShot_IsPedInMeleeArc asks this about the player.
// @fn 0x005FE3D0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsPlayingAnim7C91A6_005FE3D0(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return (state == 6 && self->stateAnim[6] == 0x7C)
        || (state == 7 && self->stateAnim[7] == 0x91)
        || (state == 8 && self->stateAnim[8] == 0xA6);
}

// @fn 0x005FE430 eax(ecx)
extern "C" int32_t CShot_IsMelee_005FE430(CShot* self)
{
    int32_t shotClass = self->typeData->shotClass;
    return shotClass == 1 || shotClass == 3 || shotClass == 2;
}

// Where the shot starts: the muzzle position of its weapon.
// @fn 0x005FE480 eax(ecx,s0)
extern "C" Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out)
{
    CallThis<void>(VFUNC(self->weapon, 0x14), self->weapon, out, 0);
    return out;
}
