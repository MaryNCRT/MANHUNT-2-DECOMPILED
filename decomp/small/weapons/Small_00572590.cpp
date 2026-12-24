// Small straight-line functions of the weapons code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/GasPuddle.h"

extern "C" {
word_t CCollectable_GetSlotClass_00526970(void*);
void EnvironmentalExecution_EnvironmentalExecution_005368F0(void*, word_t);
void GasPuddle_StopGrowing_0059A3A0(void*);
void CWeapon_CWeapon_00603A80(void*, word_t, word_t);
void PtrList_t_Clear_00605A80(void*);
extern uint8_t vt_GasPuddle_00668E14[];
extern uint8_t vt_CThrowingWeapon_0066D0BC[];
extern uint8_t g_ActiveShots_00797F88[];
extern uint8_t g_ActiveWeapons_00797F98[];
extern uint8_t g_WeaponTypes_00797FA8[];
extern uint8_t g_ShotTypes_00797FB8[];
}
// @abi 0x00526970 eax(ecx)
// @abi 0x005368F0 eax(ecx,s0)
// @abi 0x0059A3A0 void(ecx)
// @abi 0x00603A80 eax(ecx,s0,s1)
// @abi 0x00605A80 void(ecx)

// @fn 0x00572590 eax(ecx,s0)
extern "C" word_t CInventory_ContainsItem_00572590(CInventory* self, uint8_t* a1)
{
    word_t v1 = CCollectable_GetSlotClass_00526970(a1);
    return AT(word_t, (((uint8_t*)self->slots) + (v1 * 4)), 0x0) == (word_t)a1;
}

// @fn 0x005A09E0 eax(ecx,s0)
extern "C" void* GasPuddle_Ctor_005A09E0(GasPuddle* self, word_t a1)
{
    EnvironmentalExecution_EnvironmentalExecution_005368F0(self, a1);
    self->vtable = (void**)vt_GasPuddle_00668E14;
    self->shadowIndex = -1;
    GasPuddle_StopGrowing_0059A3A0(self);
    return self;
}

// @fn 0x00604E50 eax(ecx,s0,s1)
extern "C" void* CThrowingWeapon_CThrowingWeapon_00604E50(CThrowingWeapon* self, word_t a1, word_t a2)
{
    CWeapon_CWeapon_00603A80(self, a1, a2);
    self->fuseTime = 0.0f;
    self->vtable = (void**)vt_CThrowingWeapon_0066D0BC;
    return self;
}

// @fn 0x00637350 void()
extern "C" void StaticDtorShotTypeDataList_00637350()
{
    PtrList_t_Clear_00605A80(g_WeaponTypes_00797FA8);
}

// @fn 0x00637360 void()
extern "C" void StaticDtorWeaponTypeDataList_00637360()
{
    PtrList_t_Clear_00605A80(g_ShotTypes_00797FB8);
}

// @fn 0x00637370 void()
extern "C" void StaticDtorWeaponList_00637370()
{
    PtrList_t_Clear_00605A80(g_ActiveWeapons_00797F98);
}

// @fn 0x00637380 void()
extern "C" void StaticDtorShotList_00637380()
{
    PtrList_t_Clear_00605A80(g_ActiveShots_00797F88);
}
