// Small straight-line functions of the weapons code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAreaShotTypeData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableResponder.h"
#include "mh2/classes/CMeleeWeapon.h"
#include "mh2/classes/CProjectileShotTypeData.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CThrowable.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CTripwireWeaponTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/GasPuddle.h"
#include "mh2/classes/PlayerConfig_t.h"

extern "C" {
void String_t_String_t_005FDA60(void*);
void String_t_Dtor_005FDB40(void*);
word_t AvoidRepeatedFallVariant_00512930(word_t);
void CPedTorsoAnim_t_StartPickup_00492910(void*);
void CPedTorsoAnim_t_AdvanceState_004930C0(void*, word_t);
word_t CEntity_PreUpdate_004E4B20(void*);
void GasPuddle_UpdateSize_005A0A30(void*);
void GasPuddle_DrawShadow_0059A270(void*, float, uint8_t);
void ColResult_t_Constructor_004DEB10(void*);
void CWeapon_Dtor_00603420(void*);
void CWeapon_CWeapon_00603A80(void*, word_t, void*);
word_t PtrList_t_PushFront_00556F10(void*, void*);
void CShotTypeData_Constructor_004F1220(void*);
void StaticDtorShotTypeDataList_00637350();
void StaticDtorWeaponTypeDataList_00637360();
void StaticDtorWeaponList_00637370();
void StaticDtorShotList_00637380();
void CTypeData_Destructor_004F28C0(void*);
extern uint8_t vt_CWeaponTypeData_0065C3F0[];
extern uint8_t vt_CShotTypeData_0065D3B4[];
extern uint8_t vt_CCollectableResponder_00669A24[];
extern uint8_t vt_CShot_0066CF70[];
extern uint8_t vt_CMeleeWeapon_0066D054[];
extern uint8_t vt_CTripwireWeaponTypeData_0066D0FC[];
extern uint8_t vt_CAreaShotTypeData_0066D10C[];
extern uint8_t vt_CProjectileShotTypeData_0066D11C[];
extern uint8_t g_00699AB8[];
extern uint8_t g_00699AF8[];
extern uint8_t g_00699B38[];
extern uint8_t g_00699BA0[];
extern uint8_t g_00699C70[];
extern uint8_t g_GasPuddleTypeData_0076F0A0[];
extern uint8_t g_ActiveWeapons_00797F98[];
}
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00512930 eax(s0)
// @abi 0x00492910 eax(ecx)
// @abi 0x004930C0 eax(ecx,s0)
// @abi 0x004E4B20 eax(ecx)
// @abi 0x005A0A30 void(ecx)
// @abi 0x0059A270 void(ecx,s0,s1:b)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x00603420 void(ecx)
// @abi 0x00603A80 eax(ecx,s0,s1)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004F1220 eax(ecx)
// @abi 0x00637350 eax()
// @abi 0x00637360 eax()
// @abi 0x00637370 eax()
// @abi 0x00637380 eax()
// @abi 0x004F28C0 void(ecx)

// @fn 0x004ED300 eax(ecx)
extern "C" void* CWeaponTypeData_Constructor_004ED300(CWeaponTypeData* self)
{
    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x10));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x18));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x20));
    return self;
}

// @fn 0x004F0B50 void(ecx)
extern "C" void CAmmoWeaponTypeData_Destructor_004F0B50(CAmmoWeaponTypeData* self)
{
    String_t_Dtor_005FDB40(((uint8_t*)self + 0xA0));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x4C));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x44));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x3C));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x34));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x2C));
    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x20));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x18));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x10));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x8));
}

// @fn 0x004F12F0 void(ecx)
extern "C" void CShotTypeData_Destructor_004F12F0(CShotTypeData* self)
{
    self->vtable = (void**)vt_CShotTypeData_0065D3B4;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x98));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x90));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x88));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x80));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x78));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x70));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x68));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x60));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0xC));
}

// @fn 0x005126B0 eax(s0,s1)
extern "C" word_t Sub_005126B0(word_t a1, word_t a2)
{
    return AT(word_t, (g_00699AB8 + ((a2 + (a1 * 4)) * 4)), 0x0);
}

// @fn 0x005126D0 eax(s0,s1)
extern "C" word_t Sub_005126D0(word_t a1, word_t a2)
{
    return AT(word_t, (g_00699AF8 + ((a2 + (a1 * 4)) * 4)), 0x0);
}

// @fn 0x005126F0 eax(s0,s1)
extern "C" word_t Sub_005126F0(word_t a1, word_t a2)
{
    return AT(word_t, (g_00699B38 + (((a2 + (a1 * 4)) + a1) * 4)), 0x0);
}

// @fn 0x00512C80 eax(s0,s1)
extern "C" word_t Sub_00512C80(word_t a1, word_t a2)
{
    word_t v1 = AvoidRepeatedFallVariant_00512930(a2);
    return AT(word_t, (g_00699BA0 + (((a1 + (v1 * 4)) + v1) * 4)), 0x0);
}

// @fn 0x00512CF0 eax(s0,s1)
extern "C" void* GetMeleeFallAnims_00512CF0(uint8_t* a1, word_t a2)
{
    word_t v1 = AvoidRepeatedFallVariant_00512930(a2);
    AT(word_t, a1, 0x0) = AT(word_t, (g_00699C70 + ((v1 + (v1 * 4)) * 4)), 0x0);
    AT(word_t, a1, 0x4) = AT(word_t, (g_00699C70 + ((v1 + (v1 * 4)) * 4)), 0x4);
    AT(word_t, a1, 0x8) = AT(word_t, (g_00699C70 + ((v1 + (v1 * 4)) * 4)), 0x8);
    word_t v6 = AT(word_t, (g_00699C70 + ((v1 + (v1 * 4)) * 4)), 0x10);
    AT(word_t, a1, 0xC) = AT(word_t, (g_00699C70 + ((v1 + (v1 * 4)) * 4)), 0xC);
    AT(word_t, a1, 0x10) = v6;
    return a1;
}

// @fn 0x00526970 eax(ecx)
extern "C" word_t CCollectable_GetSlotClass_00526970(CCollectable* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x1F8);
}

// @fn 0x00526BE0 eax(s0)
extern "C" word_t CCollectable_OnEquip_00526BE0(uint8_t* a1)
{
    uint8_t* v1 = AT(uint8_t*, a1, 0x2C0);
    CPedTorsoAnim_t_StartPickup_00492910(v1);
    CPedTorsoAnim_t_AdvanceState_004930C0(v1, 0);
    return 1;
}

// @fn 0x00527BA0 eax(ecx)
extern "C" word_t CWeaponCollectable_IsUsingPrimaryShot_00527BA0(CWeaponCollectable* self)
{
    return ((word_t)self->currentShot) == ((word_t)self->primaryShot);
}

// @fn 0x00527C50 eax(ecx)
extern "C" word_t CWeaponCollectable_IsUsingThirdShot_00527C50(CWeaponCollectable* self)
{
    return ((word_t)self->currentShot) == ((word_t)self->thirdShot);
}

// @fn 0x00527DA0 eax(ecx,s0)
extern "C" word_t CWeaponCollectable_HasStageClumpBone_00527DA0(CWeaponCollectable* self, word_t a1)
{
    return AT(word_t, (((uint8_t*)self->typeData) + (a1 * 4)), 0x3A8) != 0;
}

// @fn 0x0052FEB0 eax(ecx)
extern "C" word_t CShotEntity_PreUpdate_0052FEB0(CShotEntity* self)
{
    self->isTouching = 0;
    return CEntity_PreUpdate_004E4B20(self);
}

// @fn 0x00570020 st0(ecx,s0,s1)
extern "C" float PlayerConfig_t_GetDamageMultiplier_00570020(PlayerConfig_t* self, word_t a1, word_t a2)
{
    return AT(float, ((uint8_t*)self + (((a2 + (a1 * 4)) + a1) * 4)), 0x3F0);
}

// @fn 0x005727E0 eax(ecx,s0)
extern "C" word_t CInventory_ReturnMinusOne_005727E0(word_t a1, word_t a2)
{
    return -1;
}

// @fn 0x0059A3A0 void(ecx)
extern "C" void GasPuddle_StopGrowing_0059A3A0(GasPuddle* self)
{
    self->growing = 0;
}

// @fn 0x005A0CD0 void(ecx)
extern "C" void GasPuddle_Process_005A0CD0(GasPuddle* self)
{
    GasPuddle_UpdateSize_005A0A30(self);
    GasPuddle_DrawShadow_0059A270(self, self->size, (uint8_t)1);
}

// @fn 0x005B67D0 eax(ecx,s0)
extern "C" void* CCollectableResponder_Ctor_005B67D0(CCollectableResponder* self, word_t a1)
{
    self->vtable = (void**)vt_CCollectableResponder_00669A24;
    ColResult_t_Constructor_004DEB10(((uint8_t*)self + 0x4));
    self->field5C = a1;
    self->owner = nullptr;
    return self;
}

// @fn 0x005B6CE0 void(ecx)
extern "C" void Sub_005B6CE0(CThrowable* self)
{
    self->state = 0;
}

// @fn 0x005FE410 void(ecx)
extern "C" void CShot_Dtor_005FE410(CShot* self)
{
    self->vtable = (void**)vt_CShot_0066CF70;
}

// @fn 0x005FE420 eax(ecx)
extern "C" word_t CShot_IsProjectile_005FE420(CShot* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x4) == 4;
}

// @fn 0x005FE450 eax(ecx)
extern "C" word_t Sub_005FE450(CShot* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x4) == 7;
}

// @fn 0x005FE460 eax(ecx)
extern "C" word_t Sub_005FE460(CShot* self)
{
    return AT(word_t, self, 0x24);
}

// @fn 0x005FE470 void(ecx,s0)
extern "C" void Sub_005FE470(CShot* self, word_t a1)
{
    AT(word_t, self, 0x24) = a1;
}

// @fn 0x005FE4A0 al(ecx)
extern "C" uint8_t CShot_IsActive_005FE4A0(CShot* self)
{
    return ((word_t)self->listNode) != 0;
}

// @fn 0x005FE9D0 eax(ecx,s0)
extern "C" void* CShot_CShot_005FE9D0(CShot* self, word_t a1)
{
    self->timeLeft = 0.0f;
    self->typeData = (CShotTypeData*)(a1);
    self->vtable = (void**)vt_CShot_0066CF70;
    self->listNode = nullptr;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(word_t, self, 0x24) = 0;
    return self;
}

// @fn 0x00603490 eax(ecx)
extern "C" word_t CWeapon_GetClass_00603490(CWeapon* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x4);
}

// @fn 0x00603500 eax(ecx,s0,s1)
extern "C" void* CWeapon_GetMuzzlePosition_00603500(CWeapon* self, uint8_t* a1, word_t a2)
{
    uint8_t* v1 = ((uint8_t*)self->matrix);
    AT(float, a1, 0x0) = AT(float, v1, 0x30);
    AT(float, a1, 0x4) = AT(float, (v1 + 0x30), 0x4);
    AT(float, a1, 0x8) = AT(float, (v1 + 0x30), 0x8);
    AT(float, a1, 0xC) = AT(float, (v1 + 0x30), 0xC);
    return a1;
}

// @fn 0x00603530 void(ecx,s0)
extern "C" void CWeapon_SetPosition_00603530(CWeapon* self, uint8_t* a1)
{
    uint8_t* v1 = ((uint8_t*)self->matrix);
    AT(float, (v1 + 0x30), 0x0) = AT(float, a1, 0x0);
    AT(float, (v1 + 0x30), 0x4) = AT(float, a1, 0x4);
    AT(float, (v1 + 0x30), 0x8) = AT(float, a1, 0x8);
    AT(float, (v1 + 0x30), 0xC) = AT(float, a1, 0xC);
}

// @fn 0x00603700 void(ecx)
extern "C" void CWeapon_ClearFired_00603700(CWeapon* self)
{
    self->fired = 0;
}

// @fn 0x00603710 void(ecx)
extern "C" void CMeleeWeapon_Dtor_00603710(CMeleeWeapon* self)
{
    self->vtable = (void**)vt_CMeleeWeapon_0066D054;
    CWeapon_Dtor_00603420(self);
}

// @fn 0x00603720 st0(ecx)
extern "C" float CWeapon_GetShotRange_00603720(CWeapon* self)
{
    return AT(float, AT(uint8_t*, AT(uint8_t*, ((uint8_t*)self->shots), 0x0), 0x4), 0x14);
}

// @fn 0x00603780 eax(ecx)
extern "C" word_t CThrowingWeapon_GetShotEntity_00603780(CThrowingWeapon* self)
{
    return AT(word_t, AT(uint8_t*, ((uint8_t*)self->shots), 0x0), 0x28);
}

// @fn 0x00603790 void(ecx,s0)
extern "C" void CThrowingWeapon_SetLaunchVelocity_00603790(CThrowingWeapon* self, uint8_t* a1)
{
    uint8_t* v3 = AT(uint8_t*, ((uint8_t*)self->shots), 0x0);
    AT(float, v3, 0x38) = AT(float, a1, 0x0);
    AT(float, (v3 + 0x38), 0x4) = AT(float, a1, 0x4);
    AT(float, (v3 + 0x38), 0x8) = AT(float, a1, 0x8);
    AT(float, (v3 + 0x38), 0xC) = AT(float, a1, 0xC);
}

// @fn 0x006038C0 eax(ecx)
extern "C" word_t CAmmoWeapon_GetMaxAmmo_006038C0(CAmmoWeapon* self)
{
    uint8_t* v1 = ((uint8_t*)self->typeData);
    return AT(word_t, v1, 0x6C) * AT(word_t, v1, 0x68);
}

// @fn 0x006038D0 eax(ecx)
extern "C" word_t CAmmoWeapon_GetClipSize_006038D0(CAmmoWeapon* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x6C);
}

// @fn 0x00603C20 eax(ecx,s0,s1)
extern "C" void* CMeleeWeapon_CMeleeWeapon_00603C20(CMeleeWeapon* self, word_t a1, uint8_t* a2)
{
    CWeapon_CWeapon_00603A80(self, a1, a2);
    AT(word_t, self, 0x70) = 0;
    AT(word_t, self, 0x54) = 0;
    self->vtable = (void**)vt_CMeleeWeapon_0066D054;
    AT(word_t, self, 0x58) = 0;
    AT(word_t, self, 0x5C) = 0;
    AT(word_t, self, 0x60) = 0;
    AT(word_t, self, 0x64) = 0;
    AT(word_t, self, 0x68) = 0;
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x70) = AT(word_t, AT(uint8_t*, a2, 0x6C), 0x64C);
    return self;
}

// @fn 0x00604960 void(ecx,s0)
extern "C" void CWeapon_AddToActiveList_00604960(CWeapon* self, word_t a1)
{
    self->listNode = (PtrListNode_t*)(PtrList_t_PushFront_00556F10(g_ActiveWeapons_00797F98, self));
    self->ped = (void*)(a1);
}

// @fn 0x00604EB0 eax(ecx)
extern "C" void* CTripwireWeaponTypeData_CTripwireWeaponTypeData_00604EB0(CTripwireWeaponTypeData* self)
{
    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x10));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x18));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x20));
    self->vtable = (void**)vt_CTripwireWeaponTypeData_0066D0FC;
    return self;
}

// @fn 0x00604EF0 eax(ecx)
extern "C" void* CAreaShotTypeData_CAreaShotTypeData_00604EF0(CAreaShotTypeData* self)
{
    CShotTypeData_Constructor_004F1220(self);
    self->vtable = (void**)vt_CAreaShotTypeData_0066D10C;
    return self;
}

// @fn 0x00604F50 eax(ecx)
extern "C" void* CProjectileShotTypeData_CProjectileShotTypeData_00604F50(CProjectileShotTypeData* self)
{
    CShotTypeData_Constructor_004F1220(self);
    self->vtable = (void**)vt_CProjectileShotTypeData_0066D11C;
    AT(float, self, 0xC8) = 0.0f;
    AT(float, self, 0xC4) = 0.0f;
    AT(float, self, 0xC0) = 0.0f;
    AT(float, self, 0xBC) = 0.0f;
    AT(float, self, 0xD8) = 0.0f;
    AT(float, self, 0xD4) = 0.0f;
    AT(float, self, 0xD0) = 0.0f;
    AT(float, self, 0xCC) = 0.0f;
    String_t_String_t_005FDA60(((uint8_t*)self + 0xDC));
    return self;
}

// @fn 0x00635550 eax()
extern "C" word_t StaticInitShotTypeDataList_00635550()
{
    word_t v1 = (word_t)atexit(StaticDtorShotTypeDataList_00637350);
    return v1;
}

// @fn 0x00635560 eax()
extern "C" word_t StaticInitWeaponTypeDataList_00635560()
{
    word_t v1 = (word_t)atexit(StaticDtorWeaponTypeDataList_00637360);
    return v1;
}

// @fn 0x00635570 eax()
extern "C" word_t StaticInitWeaponList_00635570()
{
    word_t v1 = (word_t)atexit(StaticDtorWeaponList_00637370);
    return v1;
}

// @fn 0x00635580 eax()
extern "C" word_t StaticInitShotList_00635580()
{
    word_t v1 = (word_t)atexit(StaticDtorShotList_00637380);
    return v1;
}

// @fn 0x00635F30 void()
extern "C" void Sub_00635F30() {}

// @fn 0x00636C40 void()
extern "C" void StaticDtorGasPuddleTypeData_00636C40()
{
    CTypeData_Destructor_004F28C0(g_GasPuddleTypeData_0076F0A0);
}
