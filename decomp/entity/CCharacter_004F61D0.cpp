// CCharacter (the base of every ped: inventory, ground and lighting) and CDoor, plus the lift toggle
// and the deleting destructors of the conveyor and the lift.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CConveyor.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CLift.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

extern "C" {
extern uint8_t vt_CCharacter_0065E7B4[];
extern uint8_t vt_CDoor_00660E7C[];
extern void* g_Player_00789490;
extern CCollectable** g_EntityInstances_00757520;  // entities by instance number
extern uint32_t g_GameTimeMs_006ECE6C;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
int32_t Random_00401000();
void NullStub_004E1150();

void* CEntity_Constructor_004E6750(CEntity* self, word_t instanceData);
void CEntity_Destructor_004E79A0(CEntity* self);
void CEntity_Kill_004E4AC0(CEntity* self, bool tryEvent55);
void CEntity_PreUpdate_004E4B20(CEntity* self);
word_t CEntity_Update_004E8890(CEntity* self);
void CEntity_SetDynamic_004E60D0(CEntity* self);
void CEntity_OnRemoved_004E4A00(CEntity* self);
int32_t CEntity_SaveSettings_004E1B80(CEntity* self, void* cursor);
CEntity* CreateEntity_004E12A0(void* typeData);
void* FindTypeData_00410435(const char* name);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

CInventory* CInventory_CInventory_00572450(CInventory* self, void* owner, uint32_t numSlots);
word_t CInventory_ReturnMinusOne_005727E0(void* inventory, word_t item);
void CInventory_RemoveItem_00572540(CInventory* self, CCollectable* item);
void Inventory_SelectFromWeapon_0054C7E0(CCollectable* weapon);
int32_t CCollectable_GetType_00526960(CCollectable* self);
void Collectable_RecordNameFromType_00525D60(int32_t type, char* name);

void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void String_t_Dtor_005FDB40(String_t* self);

void CCharacterPhysics_ApplyFeetFriction_0058B860(CCharacterPhysics* self);
int32_t Graph_ConnectNodes_0041E8E0(void* from, void* to, int32_t flags, int32_t bothWays);
void CCharacter_UpdateLighting_004F67B0(CCharacter* self);
Vec4* GetLightColourAt_005C1160(Vec4* out, const void* position, void** outEntity, int32_t testEntities, float height);

void Sub_0052B470(CConveyor* self);
void Sub_0052EDC0(CLift* self);
void CUseable_Dtor_005351D0(CUseable* self);
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void* cursor);
int32_t CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, const char* name, uint8_t value);
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float volume);
void* CEntity_GetAiIdentifier_00411442(CEntity* entity);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00401000 eax()
// @abi 0x004E1150 void()
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x004E79A0 void(ecx)
// @abi 0x004E4AC0 void(ecx,s0:b)
// @abi 0x004E4B20 void(ecx)
// @abi 0x004E8890 eax(ecx)
// @abi 0x004E60D0 void(ecx)
// @abi 0x004E4A00 void(ecx)
// @abi 0x004E1B80 eax(ecx,s0)
// @abi 0x004E12A0 eax(s0)
// @abi 0x00410435 eax(s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00572450 eax(ecx,s0,s1)
// @abi 0x005727E0 eax(ecx,s0)
// @abi 0x00572540 void(ecx,s0)
// @abi 0x0054C7E0 void(s0)
// @abi 0x00526960 eax(ecx)
// @abi 0x00525D60 void(s0,s1)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0058B860 void(ecx)
// @abi 0x0041E8E0 eax(s0,s1,s2,s3)
// @abi 0x004F67B0 void(ecx)
// @abi 0x005C1160 eax(s0,s1,s2,s3,s4)
// @abi 0x0052B470 void(ecx)
// @abi 0x0052EDC0 void(ecx)
// @abi 0x005351D0 void(ecx)
// @abi 0x00588CA0 eax(ecx,s0)
// @abi 0x00587820 eax(ecx,s0,s1:b)
// @abi 0x004C5400 eax(s0,s1,s2)
// @abi 0x00411442 eax(s0)

static const uint32_t kPlayerClass = 0x20F;
static const uint32_t kPedClass = 7;
static const uint32_t kWeaponClass = 0x3001;
static const uint32_t kEntityLocked = 8;  // in CEntity::flags of a door

enum DoorSound {
    kDoorSoundStop = 0x1D,
    kDoorSoundOpen = 0x1E,
    kDoorSoundUnlock = 0x1F,
    kDoorSoundLock = 0x20,
    kDoorSoundMove = 0x22
};

// The item in an inventory slot of the character.
static CCollectable* ItemInSlot(CCharacter* self, int32_t slot)
{
    return (CCollectable*)((CInventory*)self->inventory)->slots[slot];
}

// Frame at the root of the entity's model.
static Frame_t* RootFrame(CEntity* self)
{
    return ((Clump_t*)self->clump)->rootFrame;
}

// The original tests this byte for exactly 1.
static bool IsLockable(CDoor* self)
{
    return AT(uint8_t, self, offsetof(CDoor, lockable)) == 1;
}

// Constructor: no ground, no light, and an empty inventory of six slots.
// @fn 0x004F61D0 eax(ecx,s0)
extern "C" CCharacter* CCharacter_Ctor_004F61D0(CCharacter* self, word_t instanceData)
{
    CEntity_Constructor_004E6750(self, instanceData);
    self->lightLevel = 0.5f;
    AT(float, self, 0x1D0) = 0.0f;
    AT(float, self, 0x1D8) = 0.0f;
    self->vtable = (void**)vt_CCharacter_0065E7B4;
    self->isInShadow = 0;
    self->inventory = nullptr;
    self->currentSlot = -1;
    AT(int32_t, self, 0x1C4) = 0;
    AT(int32_t, self, 0x1CC) = 0;
    AT(int32_t, self, 0x1D4) = 0;
    self->groundTriangle = -1;
    self->groundMesh = nullptr;
    self->groundSector = nullptr;
    self->graphLinkBothWays = 0;
    self->graphLinkFrom = nullptr;
    self->graphLinkTo = nullptr;
    AT(int32_t, self, 0x204) = 0;
    AT(uint8_t, self, 0x208) = 0;
    AT(int32_t, self, 0x20C) = 0;
    AT(int32_t, self, 0x210) = 0;
    self->groundMaterial = 0;
    self->onGroundMesh = false;

    CInventory* inventory = (CInventory*)Mem_Alloc_00580ED0(sizeof(CInventory));
    if (inventory)
        inventory = CInventory_CInventory_00572450(inventory, self, 6);
    self->inventory = inventory;
    self->targetAmbientColour[2] = 0.0f;
    self->targetAmbientColour[1] = 0.0f;
    self->targetAmbientColour[0] = 0.0f;
    return self;
}

// Destructor: deletes the inventory.
// @fn 0x004F62B0 void(ecx)
extern "C" void CCharacter_Dtor_004F62B0(CCharacter* self)
{
    void* inventory = self->inventory;
    self->vtable = (void**)vt_CCharacter_0065E7B4;
    if (inventory)
        CallThis<void*>(VFUNC(inventory, 0x0), inventory, 1);
    CEntity_Destructor_004E79A0(self);
}

// Kills the character, unless flag 0x2000000 protects it.
// @fn 0x004F6350 void(ecx,s0:b)
extern "C" void CCharacter_Kill_004F6350(CCharacter* self, bool tryEvent55)
{
    if (!(self->flags & 0x2000000))
        CEntity_Kill_004E4AC0(self, tryEvent55);
}

// The triangle (8 bytes) of the ground mesh the character stands on, or null.
// @fn 0x004F6390 eax(ecx)
extern "C" void* CCharacter_GetGroundTriangle_004F6390(CCharacter* self)
{
    if (!self->groundMesh || self->groundTriangle == -1)
        return nullptr;
    return AT(uint8_t*, self->groundMesh, 0x40) + self->groundTriangle * 8;
}

// Puts the current item away and takes the one in another slot. Returns 0 when it is the current slot already.
// @fn 0x004F63B0 eax(ecx,s0,s1)
extern "C" int32_t CCharacter_SelectInventorySlot_004F63B0(CCharacter* self, int32_t slot, int32_t)
{
    int32_t current = self->currentSlot;
    if (slot == current)
        return 0;
    if (current >= 0) {
        CCollectable* oldItem = ItemInSlot(self, current);
        CallThis<void>(VFUNC(oldItem, 0x98), oldItem);  // OnStreamOut
    }
    CCollectable* newItem = ItemInSlot(self, slot);
    if (newItem) {
        CallThis<void>(VFUNC(newItem, 0x94), newItem);  // OnStreamIn
        self->currentSlot = slot;
    } else {
        self->currentSlot = -1;
    }
    return 1;
}

// Selects an item by its instance number. The slot lookup is a stub that always answers -1,
// so in practice the item is picked up from the instance table.
// @fn 0x004F6430 eax(ecx,s0)
extern "C" int32_t CCharacter_SelectInventoryItem_004F6430(CCharacter* self, uint32_t itemInstance)
{
    int32_t slot = (int32_t)CInventory_ReturnMinusOne_005727E0(self->inventory, itemInstance);
    int32_t current = self->currentSlot;
    if (slot == current)
        return 0;
    if (current >= 0) {
        CCollectable* oldItem = ItemInSlot(self, current);
        CallThis<void>(VFUNC(oldItem, 0x98), oldItem);
    }
    if (slot >= 0) {
        CallThis<int32_t>(VFUNC(self, 0x78), self, slot, 1);  // SelectInventorySlot
        return 1;
    }
    CCollectable* item = g_EntityInstances_00757520[(uint16_t)itemInstance];
    CallThis<int32_t>(VFUNC(item, 0x78), item, (void*)self, 0, 1, 0);  // give it to the character
    CallThis<void>(VFUNC(item, 0x94), item);
    return 1;
}

// Drops the current item. Bug kept: with no item (-1) it reads before the slot array,
// and slot 0 cannot be dropped.
// @fn 0x004F64D0 void(ecx)
extern "C" void CCharacter_DropCurrentItem_004F64D0(CCharacter* self)
{
    if (self->currentSlot != 0) {
        CCollectable* item = ItemInSlot(self, self->currentSlot);
        CallThis<void>(VFUNC(item, 0x80), item);
    }
}

// Creates an item of the given type and gives it to the character. Returns 0 (and deletes the item)
// when the character cannot take it.
// @fn 0x004F6500 eax(ecx,s0,s1)
extern "C" int32_t CCharacter_GiveInventoryItem_004F6500(CCharacter* self, int32_t type, int32_t select)
{
    String_t recordName;
    String_t_String_t_005FDDF0(&recordName, 25);
    Collectable_RecordNameFromType_00525D60(type, recordName.text);
    CCollectable* item = (CCollectable*)CreateEntity_004E12A0(FindTypeData_00410435(recordName.text));
    if (!CallThis<int32_t>(VFUNC(item, 0x78), item, (void*)self, 1, select, 0)) {
        CallThis<void*>(VFUNC(item, 0x0), item, 1);
        String_t_Dtor_005FDB40(&recordName);
        return 0;
    }
    if (self->classFlags == kPlayerClass && select)
        Inventory_SelectFromWeapon_0054C7E0(item);
    String_t_Dtor_005FDB40(&recordName);
    return 1;
}

// First step of a frame: friction under the feet while on the ground.
// @fn 0x004F65A0 void(ecx)
extern "C" void CCharacter_PreProcess_004F65A0(CCharacter* self)
{
    CCharacterPhysics* physics = (CCharacterPhysics*)self->physics;
    if (physics->hasGroundContact)
        CCharacterPhysics_ApplyFeetFriction_0058B860(physics);
    CEntity_PreUpdate_004E4B20(self);
}

// True when this is the player and the contact is with another ped (class bits 0xF).
// @fn 0x004F65C0 eax(ecx,s0)
extern "C" int32_t CCharacter_IsPlayerTouchingPed_004F65C0(CCharacter* self, const ColResult_t* contact)
{
    if ((self->classFlags & kPlayerClass) == kPlayerClass && contact->hitKind == 8
        && (contact->entity->classFlags & 0xF) == 0xF)
        return 1;
    return 0;
}

// Clears the flags of the graph connection the character has claimed (?), every frame.
// @fn 0x004F6600 void(ecx)
extern "C" void CCharacter_ClearGraphLink_004F6600(CCharacter* self)
{
    GraphNode_t* from = self->graphLinkFrom;
    GraphNode_t* to = self->graphLinkTo;
    if (from && to)
        Graph_ConnectNodes_0041E8E0(from, to, 0, self->graphLinkBothWays);
}

// Sets flag 1 on the character's graph connection, both ways, and forgets it.
// @fn 0x004F6630 void(ecx)
extern "C" void CCharacter_ReleaseGraphLink_004F6630(CCharacter* self)
{
    GraphNode_t* from = self->graphLinkFrom;
    GraphNode_t* to = self->graphLinkTo;
    if (from && to) {
        Graph_ConnectNodes_0041E8E0(from, to, 1, 1);
        self->graphLinkFrom = nullptr;
        self->graphLinkTo = nullptr;
    }
}

// Stores a new value at 0x20C and keeps the last different, non-zero one at 0x210.
// @fn 0x004F6670 void(ecx,s0)
extern "C" void CCharacter_SetValue20C_004F6670(CCharacter* self, int32_t value)
{
    int32_t previous = AT(int32_t, self, 0x20C);
    AT(int32_t, self, 0x20C) = value;
    if (previous != value && previous != 0)
        AT(int32_t, self, 0x210) = previous;
}

// Position of the head; a plain character only knows the position of its model.
// @fn 0x004F66A0 eax(ecx,s0,s1)
extern "C" void* CCharacter_GetHeadPosition_004F66A0(CCharacter* self, bool* found, int32_t)
{
    if (found)
        *found = true;
    return RootFrame(self)->local.m[3];
}

// The item in the current slot, or null.
// @fn 0x00421A6F eax(ecx)
extern "C" CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self)
{
    if (self->currentSlot == -1)
        return nullptr;
    return ItemInSlot(self, self->currentSlot);
}

// @fn 0x004F66E0 eax(ecx,s0:b)
extern "C" CCharacter* CCharacter_ScalarDeletingDtor_004F66E0(CCharacter* self, uint8_t flags)
{
    CCharacter_Dtor_004F62B0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// The weapon of the current item, or null when that is no weapon.
// @fn 0x004F6700 eax(ecx)
extern "C" void* CCharacter_GetCurrentWeapon_004F6700(CCharacter* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item && (item->classFlags & kWeaponClass) == kWeaponClass)
        return AT(void*, item, 0x204);
    return nullptr;
}

// Takes an item out of the inventory (type 0x10 always stays), and out of the world on request.
// @fn 0x004F6730 void(ecx,s0,s1)
extern "C" void CCharacter_RemoveInventoryItem_004F6730(CCharacter* self, CCollectable* item, int32_t removeEntity)
{
    if (CCollectable_GetType_00526960(item) == 0x10)
        return;

    if (item == CCharacter_GetCurrentInventoryItem_00421A6F(self)) {
        CallThis<void>(VFUNC(item, 0x98), item);
        CallThis<int32_t>(VFUNC(self, 0x78), self, 0, 1);  // SelectInventorySlot
    }
    CInventory_RemoveItem_00572540((CInventory*)self->inventory, item);
    item->owner = nullptr;
    if (removeEntity) {
        if (CCollectable_GetType_00526960(item) == 0x55)
            CEntity_SetDynamic_004E60D0(self);  // the character, not the item
        CEntity_OnRemoved_004E4A00(item);
    }
    TriggerEntityEvent_005DFCC0(self, 0x53);
}

// Per-frame update.
// @fn 0x004F6E60 void(ecx)
extern "C" void CCharacter_Process_004F6E60(CCharacter* self)
{
    CEntity_Update_004E8890(self);
    bool wantsLight = (self->flags & 0x11) != 0
        || ((self->classFlags & kPedClass) == kPedClass && (((CPed*)self)->pedFlags & 0x10) != 0);
    if (wantsLight && (self->groundTriangle != -1 || !self->onGroundMesh))
        CCharacter_UpdateLighting_004F67B0(self);
    CCharacter_ClearGraphLink_004F6600(self);
    AT(uint8_t, self, 0x208) = 0;
}

// Updates the lighting; the player's target colour is first taken from the ground below,
// when in contact with it or when forced.
// @fn 0x004F7020 void(ecx,s0:b)
extern "C" void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force)
{
    if (self == g_Player_00789490
        && (force || ((CCharacterPhysics*)self->physics)->hasGroundContact)) {
        if (!self->groundMesh)
            return;
        int32_t triangle = self->groundTriangle;
        if (triangle >= 0 && triangle < AT(int32_t, self->groundMesh, 0x8)) {
            void* entityBelow = nullptr;
            void* headPosition = CallThis<void*>(VFUNC(self, 0x74), self, (void*)nullptr, 0);
            Vec4 out;
            Vec4 colour = *GetLightColourAt_005C1160(&out, headPosition, &entityBelow, 1, 5.0f);
            self->targetAmbientColour[0] = colour.x;
            self->targetAmbientColour[1] = colour.y;
            self->targetAmbientColour[2] = colour.z;
            self->targetAmbientColour[3] = colour.w;
        }
    }
    CCharacter_UpdateLighting_004F67B0(self);
}

// Stores the mesh of a ground hit, and updates the lighting when there was none before.
// @fn 0x004F70D0 void(ecx,s0)
extern "C" void CCharacter_SetGroundMesh_004F70D0(CCharacter* self, const ColResult_t* hit)
{
    bool hadMesh = self->groundMesh != nullptr;
    self->groundMesh = hit->worldSector;
    if (!hadMesh && self->groundMesh)
        CCharacter_UpdateLightingFromGround_004F7020(self, true);
}

// Remembers what the character stands on: a triangle of the world, or the material of an entity.
// @fn 0x004F7100 void(ecx,s0)
extern "C" void CCharacter_SetGroundFromCollision_004F7100(CCharacter* self, const ColResult_t* hit)
{
    if (hit->hitKind == 10) {
        self->groundTriangle = hit->triangleIndex;
        CCharacter_SetGroundMesh_004F70D0(self, hit);
        self->groundSector = (StreamedLevelSector*)hit->worldAtomic;
        self->onGroundMesh = true;
    } else if (hit->hitKind == 8) {
        self->groundMaterial = AT(int16_t, hit->entity->typeData, 0x54);
        self->groundMesh = nullptr;
        self->groundSector = nullptr;
        self->groundTriangle = -1;
        self->onGroundMesh = false;
    }
}

// @fn 0x0052B4B0 eax(ecx,s0:b)
extern "C" CConveyor* CConveyor_ScalarDeletingDtor_0052B4B0(CConveyor* self, uint8_t flags)
{
    Sub_0052B470(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// One door in three creaks, at three angles spread over its swing.
// @fn 0x0052B6B0 void(ecx)
extern "C" void CDoor_InitCreakAngles_0052B6B0(CDoor* self)
{
    if ((uint32_t)Random_00401000() % 3 == 1)
        self->creakAngleCount = 3;
    else
        self->creakAngleCount = 0;

    uint32_t random = (uint32_t)Random_00401000();
    float openIn = self->maxOpenAngleIn;
    float openOut = -self->maxOpenAngleOut;
    self->creakPhase = random % 3;

    double swing = (double)openIn - openOut;
    for (int32_t i = 0; i < self->creakAngleCount; i++) {
        float part = (float)((double)i / self->creakAngleCount);
        self->creakAngles[i] = (float)(openIn - part * swing);
    }
}

// Writes the door's settings after those of the entity; returns the number of bytes.
// @fn 0x0052B820 eax(ecx,s0)
extern "C" int32_t CDoor_SaveSettings_0052B820(CDoor* self, void* cursor)
{
    int32_t entityBytes = CEntity_SaveSettings_004E1B80(self, cursor);
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    uint8_t locked = (self->flags & kEntityLocked) != 0;
    int32_t lockedBytes = CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Locked", locked);
    int32_t lockableBytes = CInstanceDataWriter_t_WriteBoolParam_00587820(
        &writer, "Lockable", AT(uint8_t, self, offsetof(CDoor, lockable)));
    NullStub_004E1150();  // the writer's empty destructor
    return lockableBytes + entityBytes + lockedBytes;
}

// Locks the door as soon as it is closed.
// @fn 0x004033C0 void(ecx)
extern "C" void CDoor_Lock_004033C0(CDoor* self)
{
    self->lockWhenClosed = true;
    if (self->soundsEnabled)
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kDoorSoundLock, 1.0f);
}

// Unlocks a locked door.
// @fn 0x0052BC20 void(ecx)
extern "C" void CDoor_Unlock_0052BC20(CDoor* self)
{
    if (!(self->flags & kEntityLocked))
        return;

    self->flags &= ~kEntityLocked;
    if (self->collisionObject)
        ((CColData*)self->collisionObject)->useBoxTest = 0;
    CEntity_SetDynamic_004E60D0(self);
    self->lockWhenClosed = false;
    if (self->soundsEnabled)
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kDoorSoundUnlock, 1.0f);
}

// @fn 0x0052BCA0 st0(ecx)
extern "C" float CDoor_GetPhysicsSpeed_0052BCA0(CDoor* self)
{
    return CallThis<float>(VFUNC(self->physics, 0x14), self->physics);
}

// @fn 0x0052BE30 void(ecx)
extern "C" void CDoor_ArmSoundA_0052BE30(CDoor* self)
{
    if (self->soundsEnabled)
        self->soundAArmed = true;
}

// @fn 0x0052BE50 void(ecx)
extern "C" void CDoor_ArmSoundB_0052BE50(CDoor* self)
{
    if (self->soundsEnabled)
        self->soundBArmed = true;
}

// How the door is used: 0xD when locked, 0xC otherwise. The original also compares the state
// of a player using it with 6, but does nothing with the answer.
// @fn 0x0052BE70 eax(ecx)
extern "C" int32_t CDoor_GetUseType_0052BE70(CDoor* self)
{
    return (self->flags & kEntityLocked) ? 0xD : 0xC;
}

// Remembers which ped (by its AI identifier) touched the door last.
// @fn 0x0052BEA0 void(ecx,s0,s1)
extern "C" void CDoor_OnContact_0052BEA0(CDoor* self, word_t, CEntity* other)
{
    if (other && (other->classFlags & kPedClass) == kPedClass) {
        void* identifier = CEntity_GetAiIdentifier_00411442(other);
        if (identifier)
            self->lastTouchedBy = identifier;
    }
}

// Destructor: frees the saved matrix and the name of the adjacent door.
// @fn 0x0052C0D0 void(ecx)
extern "C" void CDoor_Dtor_0052C0D0(CDoor* self)
{
    Matrix* initialMatrix = self->initialMatrix;
    self->vtable = (void**)vt_CDoor_00660E7C;
    if (initialMatrix)
        Mem_Free_00580EF0(initialMatrix);
    String_t_Dtor_005FDB40((String_t*)&self->adjacentDoorName);
    CUseable_Dtor_005351D0(self);
}

// The door was used: toggles the lock of both doors of a pair, where they can be locked.
// Once unlocked, this door opens by itself after 0.3 seconds.
// @fn 0x0052C100 void(ecx)
extern "C" void CDoor_OnUsed_0052C100(CDoor* self)
{
    CDoor* adjacent = self->adjacentDoor;
    if (adjacent && IsLockable(adjacent)) {
        if (adjacent->flags & kEntityLocked) {
            CDoor_Unlock_0052BC20(adjacent);
        } else {
            CDoor_Lock_004033C0(adjacent);
            CEntity_SetDynamic_004E60D0(self->adjacentDoor);
        }
    }

    if (!IsLockable(self))
        return;
    if (self->flags & kEntityLocked) {
        CDoor_Unlock_0052BC20(self);
        self->autoOpenPending = true;
        self->autoOpenTime = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
        self->autoOpenDelay = 0.3f;
    } else {
        CDoor_Lock_004033C0(self);
        CEntity_SetDynamic_004E60D0(self);
    }
}

// The faster the door moves, the louder.
// @fn 0x0052C770 void(ecx)
extern "C" void CDoor_PlayOpenSound_0052C770(CDoor* self)
{
    if (self->soundsEnabled) {
        float volume = (float)(CDoor_GetPhysicsSpeed_0052BCA0(self) * 4.0);
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kDoorSoundOpen, volume);
    }
}

// @fn 0x0052C7B0 void(ecx)
extern "C" void CDoor_PlayStopSound_0052C7B0(CDoor* self)
{
    if (self->soundsEnabled) {
        float volume = (float)(CDoor_GetPhysicsSpeed_0052BCA0(self) * 4.0);
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kDoorSoundStop, volume);
    }
}

// Plays the moving sound once each time it is armed.
// @fn 0x0052C7F0 void(ecx)
extern "C" void CDoor_PlayMoveSoundOnce_0052C7F0(CDoor* self)
{
    if (self->soundsEnabled && self->moveSoundArmed) {
        self->moveSoundArmed = false;
        float volume = CDoor_GetPhysicsSpeed_0052BCA0(self);
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kDoorSoundMove, volume);
    }
}

// @fn 0x0052CD50 eax(ecx,s0:b)
extern "C" CDoor* CDoor_ScalarDeletingDtor_0052CD50(CDoor* self, uint8_t flags)
{
    CDoor_Dtor_0052C0D0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Starts the lift, or turns it round: down when above its base height, up when below.
// A lift exactly at its base height stops.
// @fn 0x0052EFB0 void(ecx)
extern "C" void CLift_Toggle_0052EFB0(CLift* self)
{
    enum { kStopped = 0, kUp = 1, kDown = 2 };

    int32_t state = self->state;
    self->moving = 1;
    if (state != kStopped && state != kUp && state != kDown)
        return;

    float height = RootFrame(self)->local.m[3][1];
    if (state != kDown && self->baseHeight < height) {
        self->state = kDown;
    } else if (state != kUp && self->baseHeight > height) {
        self->state = kUp;
    } else if (state == kStopped) {
        self->moving = 0;
    } else if (self->baseHeight == height) {
        self->state = kStopped;
        self->moving = 0;
    }
}

// @fn 0x0052F070 eax(ecx,s0:b)
extern "C" CLift* CLift_ScalarDeletingDtor_0052F070(CLift* self, uint8_t flags)
{
    Sub_0052EDC0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}
