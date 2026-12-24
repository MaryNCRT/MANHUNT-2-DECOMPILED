// The weapon manager's static lists (live weapons and shots, weapon and shot types), and the
// deleting destructors of a few weapon classes.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/CAreaShot.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CProjectileShotTypeData.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/String_t.h"

extern "C" {
extern LinkedList_t g_ActiveShots_00797F88;
extern LinkedList_t g_ActiveWeapons_00797F98;
extern LinkedList_t g_WeaponTypes_00797FA8;
extern LinkedList_t g_ShotTypes_00797FB8;

extern uint8_t vt_CThrowingWeapon_0066D0BC[];
extern uint8_t vt_CWeaponTypeData_0065C3F0[];

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
void CWeapon_Dtor_00603420(CWeapon* self);
void CShotTypeData_Destructor_004F12F0(CShotTypeData* self);
CShot* CShot_CShot_005FE9D0(CShot* self, CShotTypeData* type);
// @abi 0x00600D80 eax(ecx,s0)
CShot* CProjectileShot_CProjectileShot_00600D80(CProjectileShot* self, CShotTypeData* type);
// @abi 0x00600E10 eax(ecx,s0)
CShot* CAreaShot_CAreaShot_00600E10(CAreaShot* self, CShotTypeData* type);
}

// Returns the object at the list's iterator and moves the iterator on; null at the end.
static void* NextObject(LinkedList_t& list)
{
    LinkedListNode_t* node = list.iter;
    if (!node) {
        return nullptr;
    }
    void* object = node->data;
    list.iter = node->next;
    return object;
}

static void* FirstObject(LinkedList_t& list)
{
    list.iter = list.head;
    return NextObject(list);
}

// Deletes every object in the list, and its node. Stops early at a node without an object.
static void DeleteAll(LinkedList_t& list)
{
    list.iter = list.head;
    while (list.iter && list.iter->data) {
        void* object = list.iter->data;
        CallThis<void*>(VFUNC(object, 0x00), object, 1);  // deleting destructor
        LinkedList_t_Remove_004EBA80(&list, list.iter);   // moves the iterator to the next node
    }
}

// @fn 0x00604E80 eax(ecx,s0:b)
extern "C" CThrowingWeapon* CThrowingWeapon_ScalarDeletingDtor_00604E80(CThrowingWeapon* self, uint8_t flags)
{
    self->vtable = (void**)vt_CThrowingWeapon_0066D0BC;
    CWeapon_Dtor_00603420(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00604F10 eax(ecx,s0:b)
extern "C" CWeaponTypeData* CWeaponTypeData_ScalarDeletingDtor_00604F10(CWeaponTypeData* self, uint8_t flags)
{
    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_Dtor_005FDB40((String_t*)&self->modelSpecialWeaponAnim);
    String_t_Dtor_005FDB40((String_t*)&self->shotType2);
    String_t_Dtor_005FDB40((String_t*)&self->shotType1);
    String_t_Dtor_005FDB40(&self->name);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00604FA0 eax(ecx,s0:b)
extern "C" CProjectileShotTypeData* CProjectileShotTypeData_ScalarDeletingDtor_00604FA0(CProjectileShotTypeData* self, uint8_t flags)
{
    String_t_Dtor_005FDB40((String_t*)&self->projectile);
    CShotTypeData_Destructor_004F12F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates all live weapons, then all live shots. The iterator is already on the next node during
// each update, so an object may remove itself from its list.
// @fn 0x00604FD0 void()
extern "C" void CWeaponManager_t_Update_00604FD0()
{
    for (void* weapon = FirstObject(g_ActiveWeapons_00797F98); weapon; weapon = NextObject(g_ActiveWeapons_00797F98)) {
        CallThis<void>(VFUNC(weapon, 0x18), weapon);
    }
    for (void* shot = FirstObject(g_ActiveShots_00797F88); shot; shot = NextObject(g_ActiveShots_00797F88)) {
        CallThis<void>(VFUNC(shot, 0x18), shot);
    }
}

// Finds a weapon type by name; null if there is none.
// @fn 0x00605060 eax(s0)
extern "C" CWeaponTypeData* CWeaponManager_t_FindWeaponType_00605060(const String_t* name)
{
    CWeaponTypeData* type = (CWeaponTypeData*)FirstObject(g_WeaponTypes_00797FA8);
    while (type) {
        if (String_t_Equals_005FDA80(&type->name, name->text)) {
            return type;
        }
        type = (CWeaponTypeData*)NextObject(g_WeaponTypes_00797FA8);
    }
    return nullptr;
}

// Finds a shot type by name; null if there is none.
// @fn 0x006050C0 eax(s0)
extern "C" CShotTypeData* CWeaponManager_t_FindShotType_006050C0(const String_t* name)
{
    CShotTypeData* type = (CShotTypeData*)FirstObject(g_ShotTypes_00797FB8);
    while (type) {
        if (String_t_Equals_005FDA80((String_t*)&type->name, name->text)) {
            return type;
        }
        type = (CShotTypeData*)NextObject(g_ShotTypes_00797FB8);
    }
    return nullptr;
}

// Creates a shot of the named type, in the class that type asks for. Null for an unknown class or
// when out of memory. Original bug: an unknown name is not checked and reads through null.
// @fn 0x006053E0 eax(s0)
extern "C" CShot* CWeaponManager_t_CreateShot_006053E0(const String_t* typeName)
{
    CShotTypeData* type = CWeaponManager_t_FindShotType_006050C0(typeName);
    switch (type->shotClass) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5: {
        CShot* shot = (CShot*)Mem_Alloc_00580ED0(0x28);
        return shot ? CShot_CShot_005FE9D0(shot, type) : nullptr;
    }
    case 6:
    case 7: {
        CProjectileShot* shot = (CProjectileShot*)Mem_Alloc_00580ED0(0x48);
        return shot ? CProjectileShot_CProjectileShot_00600D80(shot, type) : nullptr;
    }
    case 8: {
        CAreaShot* shot = (CAreaShot*)Mem_Alloc_00580ED0(0x30);
        return shot ? CAreaShot_CAreaShot_00600E10(shot, type) : nullptr;
    }
    default:
        return nullptr;
    }
}

// Deletes all live weapons and shots.
// @fn 0x00605AC0 void()
extern "C" void CWeaponManager_t_ClearActive_00605AC0()
{
    DeleteAll(g_ActiveWeapons_00797F98);
    DeleteAll(g_ActiveShots_00797F88);
}

// Deletes everything: live weapons and shots, then all weapon and shot types.
// @fn 0x00605B40 void()
extern "C" void CWeaponManager_t_Shutdown_00605B40()
{
    CWeaponManager_t_ClearActive_00605AC0();
    DeleteAll(g_WeaponTypes_00797FA8);
    DeleteAll(g_ShotTypes_00797FB8);
}
