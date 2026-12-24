// Small straight-line functions of the hud code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InvStatusLayout_t.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/WeaponSlotColours_t.h"
#include "mh2/classes/WeaponSwapper.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"
#include "mh2/classes/neo_ContextButtonDisplay.h"
#include "mh2/classes/neo_ExecutionBox.h"
#include "mh2/classes/neo_HealthBar.h"
#include "mh2/classes/neo_PlayerHealthBar.h"
#include "mh2/classes/neo_PlayerStaminaBar.h"
#include "mh2/classes/neo_QuickTimeButtonsDisplay.h"

extern "C" {
void Goals_RefreshText_00547C00();
void CInventory_BuildWeaponPriority_00572910(void*);
float cAI_SoundManager_t_GetPlayerSoundRadius_00428C00(void*);
void Mem_Free_00580EF0(word_t);
void String_t_String_t_005FDA60(void*);
void HudItem_CtorRectColour_0055AC10(void*, float, float, float, float, word_t, word_t, word_t);
word_t HealthBar_Draw_005567B0(void*);
extern uint8_t g_0063C28C[];
extern uint8_t vt_neo_HudItem_00664854[];
extern uint8_t vt_WeaponSwapper_00664860[];
extern uint8_t vt_neo_HealthBar_00664894[];
extern uint8_t vt_neo_PlayerStaminaBar_006648F8[];
extern uint8_t vt_neo_ContextButtonDisplay_0066496C[];
extern uint8_t vt_neo_QuickTimeButtonsDisplay_00664978[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_ScopeOverlayShown_0075B348[];
extern uint8_t g_HealthBarFlash_0075B354[];
extern uint8_t g_ScopeOverlayType_0075B558[];
extern uint8_t g_0075C184[];
extern uint8_t g_GoalsRefreshRequested_0075C9BC[];
extern uint8_t g_Unknown_0075CEFC[];
extern uint8_t g_SlotRequested_0075CF00[];
extern uint8_t g_RequestedSlot_0075CF04[];
extern uint8_t g_WeaponSwapActive_0075CF08[];
extern uint8_t g_WeaponSwapShown_0075CF09[];
extern uint8_t g_WeaponSwapFirst_0075CF0C[];
extern uint8_t g_WeaponSwapSecond_0075CF10[];
extern uint8_t g_0075CF14[];
extern uint8_t g_Unknown_0075CF18[];
extern uint8_t g_SelectorOpen_0075CF1C[];
extern uint8_t g_SelectedSlot_0075CF38[];
extern uint8_t g_Unknown_0075CF3C[];
extern uint8_t g_InventoryChanged_0075CF44[];
extern uint8_t g_SlotTypes_0075CF50[];
extern uint8_t g_0075CF54[];
extern uint8_t g_0075CF58[];
extern uint8_t g_SlotIcons_0075CF5C[];
extern uint8_t g_SlotIcons_0075CF60[];
extern uint8_t g_0075CF64[];
extern uint8_t g_0075CF68[];
extern uint8_t g_0075CF6C[];
extern uint8_t g_MarkerEntities_0075CFA8[];
extern uint8_t g_0075CFAC[];
extern uint8_t g_0075CFB0[];
extern uint8_t g_0075CFB4[];
extern uint8_t g_0075CFB8[];
extern uint8_t g_0075CFBC[];
extern uint8_t g_0075CFC0[];
extern uint8_t g_0075CFC4[];
extern uint8_t g_0075CFC8[];
extern uint8_t g_0075CFCC[];
extern uint8_t g_MapFixed_0075CFF8[];
extern uint8_t g_RadarCentreX_0075CFFC[];
extern uint8_t g_RadarCentreY_0075D000[];
extern uint8_t g_RadarWidth_0075D004[];
extern uint8_t g_RadarHeight_0075D008[];
extern uint8_t g_RadarMapWidth_0075D00C[];
extern uint8_t g_RadarMapHeight_0075D010[];
extern uint8_t g_RadarRotation_0075D014[];
extern uint8_t g_Player_00789490[];
}
// @abi 0x00547C00 void()
// @abi 0x00572910 eax(ecx)
// @abi 0x00428C00 st0(ecx)
// @abi 0x00580EF0 void(s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x0055AC10 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x005567B0 eax(ecx)

// @fn 0x0053E0A0 void()
extern "C" void ShowScopeOverlay_0053E0A0()
{
    AT(word_t, g_ScopeOverlayShown_0075B348, 0) = 1;
}

// @fn 0x0053E0B0 void()
extern "C" void HideScopeOverlay_0053E0B0()
{
    AT(word_t, g_ScopeOverlayShown_0075B348, 0) = 0;
}

// @fn 0x0053E0C0 eax()
extern "C" word_t IsScopeOverlayShown_0053E0C0()
{
    return AT(word_t, g_ScopeOverlayShown_0075B348, 0);
}

// @fn 0x0053E100 void(s0:b)
extern "C" void SetScopeOverlayType_0053E100(uint8_t a1)
{
    AT(word_t, g_ScopeOverlayType_0075B558, 0) = (uint8_t)a1;
}

// @fn 0x0053E110 void()
extern "C" void TriggerHealthBarState2_0053E110()
{
    AT(word_t, g_HealthBarFlash_0075B354, 0) = 1;
}

// @fn 0x0041CA06 void()
extern "C" void Goals_RequestRefresh_0041CA06()
{
    AT(word_t, g_GoalsRefreshRequested_0075C9BC, 0) = 1;
    Goals_RefreshText_00547C00();
}

// @fn 0x0054C040 void()
extern "C" void Inventory_CloseSelector_0054C040()
{
    AT(word_t, g_Unknown_0075CF18, 0) = 0;
    AT(word_t, g_Unknown_0075CF3C, 0) = 0;
    AT(word_t, g_SelectorOpen_0075CF1C, 0) = 0;
}

// @fn 0x0054C060 eax()
extern "C" word_t Inventory_IsSelectorOpen_0054C060()
{
    return AT(word_t, g_SelectorOpen_0075CF1C, 0);
}

// @fn 0x0054C070 void(ecx)
extern "C" void Inventory_ClearIcons_0054C070(void* self)
{
    word_t v1 = AT(word_t, g_0075C184, 0);
    AT(word_t, g_SlotTypes_0075CF50, 0) = -1;
    AT(word_t, g_SlotIcons_0075CF60, 0) = v1;
    AT(word_t, g_0075CF54, 0) = -1;
    AT(word_t, g_0075CF64, 0) = v1;
    AT(word_t, g_0075CF58, 0) = -1;
    AT(word_t, g_0075CF68, 0) = v1;
    AT(word_t, g_SlotIcons_0075CF5C, 0) = -1;
    AT(word_t, g_0075CF6C, 0) = v1;
}

// @fn 0x0054C0B0 void(s0:b)
extern "C" void WeaponSwap_SetActive_0054C0B0(uint8_t a1)
{
    AT(uint8_t, g_WeaponSwapActive_0075CF08, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x0054C0C0 al()
extern "C" uint8_t WeaponSwap_IsActive_0054C0C0()
{
    return AT(uint8_t, g_WeaponSwapActive_0075CF08, 0);
}

// @fn 0x0054C0D0 void(s0:b)
extern "C" void WeaponSwap_SetShown_0054C0D0(uint8_t a1)
{
    AT(uint8_t, g_WeaponSwapShown_0075CF09, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x0054C0E0 al()
extern "C" uint8_t WeaponSwap_IsShown_0054C0E0()
{
    return AT(uint8_t, g_WeaponSwapShown_0075CF09, 0);
}

// @fn 0x0054C0F0 void(s0,s1)
extern "C" void WeaponSwap_SetWeapons_0054C0F0(word_t a1, word_t a2)
{
    AT(word_t, g_WeaponSwapFirst_0075CF0C, 0) = a1;
    AT(word_t, g_WeaponSwapSecond_0075CF10, 0) = a2;
}

// @fn 0x0054C110 void(s0,s1)
extern "C" void WeaponSwap_GetWeapons_0054C110(uint8_t* a1, uint8_t* a2)
{
    AT(word_t, a1, 0x0) = AT(word_t, g_WeaponSwapFirst_0075CF0C, 0);
    AT(word_t, a2, 0x0) = AT(word_t, g_WeaponSwapSecond_0075CF10, 0);
}

// @fn 0x0054C130 void(s0)
extern "C" void WeaponSwap_SetSlot_0054C130(word_t a1)
{
    AT(word_t, g_0075CF14, 0) = a1;
}

// @fn 0x0054C140 eax()
extern "C" word_t WeaponSwap_GetSlot_0054C140()
{
    return AT(word_t, g_0075CF14, 0);
}

// @fn 0x0054C1B0 void(s0)
extern "C" void Inventory_SetSlotQuiet_0054C1B0(word_t a1)
{
    AT(word_t, g_SelectedSlot_0075CF38, 0) = a1;
}

// @fn 0x0054C1C0 void(s0)
extern "C" void Inventory_RequestSlot_0054C1C0(word_t a1)
{
    AT(word_t, g_SlotRequested_0075CF00, 0) = 1;
    AT(word_t, g_RequestedSlot_0075CF04, 0) = a1;
}

// @fn 0x0054C200 void()
extern "C" void Sub_0054C200()
{
    AT(word_t, g_Unknown_0075CEFC, 0) = 1;
}

// @fn 0x0054C210 void()
extern "C" void Inventory_MarkChanged_0054C210()
{
    CInventory_BuildWeaponPriority_00572910(AT(uint8_t*, AT(uint8_t*, g_Player_00789490, 0), 0x1BC));
    AT(word_t, g_InventoryChanged_0075CF44, 0) = 1;
}

// @fn 0x0054CF40 void(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void MapView_t_Set_0054CF40(word_t a1, float a2, float a3, float a4, float a5, float a6, float a7, float a8)
{
    AT(float, g_RadarCentreX_0075CFFC, 0) = a2;
    AT(word_t, g_MapFixed_0075CFF8, 0) = a1;
    AT(float, g_RadarCentreY_0075D000, 0) = a3;
    AT(float, g_RadarWidth_0075D004, 0) = a4;
    AT(float, g_RadarHeight_0075D008, 0) = a5;
    AT(float, g_RadarMapWidth_0075D00C, 0) = a6;
    AT(float, g_RadarMapHeight_0075D010, 0) = a7;
    AT(float, g_RadarRotation_0075D014, 0) = a8;
}

// @fn 0x0054CFE0 st0()
extern "C" float Map_GetPlayerNoise_0054CFE0()
{
    return cAI_SoundManager_t_GetPlayerSoundRadius_00428C00(g_AiSoundManager_006E4B28);
}

// @fn 0x0054D1F0 void()
extern "C" void Map_ClearMarkers_0054D1F0()
{
    AT(word_t, g_MarkerEntities_0075CFA8, 0) = 0;
    AT(word_t, g_0075CFAC, 0) = 0;
    AT(word_t, g_0075CFB0, 0) = 0;
    AT(word_t, g_0075CFB4, 0) = 0;
    AT(word_t, g_0075CFB8, 0) = 0;
    AT(word_t, g_0075CFBC, 0) = 0;
    AT(word_t, g_0075CFC0, 0) = 0;
    AT(word_t, g_0075CFC4, 0) = 0;
    AT(word_t, g_0075CFC8, 0) = 0;
    AT(word_t, g_0075CFCC, 0) = 0;
}

// @fn 0x0054D3C0 void(ecx)
extern "C" void RadarIcon_t_Dtor_0054D3C0(RadarIcon_t* self)
{
    Mem_Free_00580EF0(((word_t)self->name));
}

// @fn 0x0054D450 void(ecx,s0,s1,s2)
extern "C" void RadarIcon_t_StartWander_0054D450(RadarIcon_t* self, uint8_t* a1, float a2, float a3)
{
    self->mode = 2;
    AT(float, self, 0x30) = AT(float, a1, 0x0);
    AT(float, self, 0x34) = AT(float, a1, 0x4);
    AT(float, self, 0x38) = AT(float, a1, 0x8);
    AT(float, self, 0x3C) = AT(float, a1, 0xC);
    AT(float, self, 0x40) = AT(float, a1, 0x0);
    AT(float, self, 0x44) = AT(float, a1, 0x4);
    AT(float, self, 0x48) = AT(float, a1, 0x8);
    AT(float, self, 0x4C) = AT(float, a1, 0xC);
    self->timeLeft = 0;
    self->wanderRadius = a2;
    self->wanderSpeed = a3;
}

// @fn 0x0054D4B0 void(ecx,s0,s1,s2,s3)
extern "C" void RadarIcon_t_StartPatrol_0054D4B0(RadarIcon_t* self, uint8_t* a1, uint8_t* a2, word_t a3, float a4)
{
    self->mode = 3;
    AT(float, self, 0x30) = AT(float, a1, 0x0);
    AT(float, self, 0x34) = AT(float, a1, 0x4);
    AT(float, self, 0x38) = AT(float, a1, 0x8);
    AT(float, self, 0x3C) = AT(float, a1, 0xC);
    self->timeLeft = 0;
    AT(float, self, 0x58) = AT(float, a1, 0x0);
    AT(float, self, 0x5C) = AT(float, a1, 0x4);
    AT(float, self, 0x60) = AT(float, a1, 0x8);
    AT(float, self, 0x64) = AT(float, a1, 0xC);
    AT(float, self, 0x68) = AT(float, a2, 0x0);
    AT(float, self, 0x6C) = AT(float, a2, 0x4);
    AT(float, self, 0x70) = AT(float, a2, 0x8);
    AT(float, self, 0x74) = AT(float, a2, 0xC);
    self->patrolParam = 0.0f;
    self->patrolSpeed = a4;
}

// @fn 0x005506B0 void(ecx,s0)
extern "C" void WeaponSwapperLayout_t_SetPosition_005506B0(WeaponSwapperLayout_t* self, uint8_t* a1)
{
    AT(word_t, self, 0x0) = AT(word_t, a1, 0x0);
    AT(word_t, self, 0x4) = AT(word_t, a1, 0x4);
    AT(word_t, self, 0x8) = AT(word_t, a1, 0x8);
    AT(word_t, self, 0xC) = AT(word_t, a1, 0xC);
}

// @fn 0x005506D0 void(ecx,s0,s1)
extern "C" void WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(WeaponSwapperLayout_t* self, uint8_t* a1, uint8_t* a2)
{
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x1) << 4) + (word_t)self), 0x0) = AT(word_t, a1, 0x0);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x1) << 4) + (word_t)self), 0x4) = AT(word_t, a1, 0x4);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x1) << 4) + (word_t)self), 0x8) = AT(word_t, a1, 0x8);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x1) << 4) + (word_t)self), 0xC) = AT(word_t, a1, 0xC);
}

// @fn 0x00550700 void(ecx,s0)
extern "C" void InvStatusLayout_t_SetAmmoTextRect_00550700(InvStatusLayout_t* self, uint8_t* a1)
{
    AT(word_t, self, 0x30) = AT(word_t, a1, 0x0);
    AT(word_t, self, 0x34) = AT(word_t, a1, 0x4);
    AT(word_t, self, 0x38) = AT(word_t, a1, 0x8);
    AT(word_t, self, 0x3C) = AT(word_t, a1, 0xC);
}

// @fn 0x00550720 void(ecx,s0)
extern "C" void InvStatusLayout_t_SetAmmoSpacing_00550720(InvStatusLayout_t* self, float a1)
{
    self->ammoSpacing = a1;
}

// @fn 0x00550730 eax(ecx)
extern "C" void* InvStatusLayout_t_GetAmmoTextRect_00550730(InvStatusLayout_t* self)
{
    return (uint8_t*)self + 0x30;
}

// @fn 0x00550740 eax(ecx)
extern "C" void* InvStatusLayout_t_GetAmmoSpacing_00550740(InvStatusLayout_t* self)
{
    return (uint8_t*)self + 0x40;
}

// @fn 0x005553D0 void(ecx,s0,s1)
extern "C" void WeaponSlotColours_t_GetColour_005553D0(WeaponSlotColours_t* self, uint8_t* a1, word_t a2)
{
    AT(word_t, a1, 0x0) = AT(word_t, ((uint8_t*)self + (a2 * 4)), 0x0);
}

// @fn 0x005553E0 void(ecx,s0)
extern "C" void WeaponSwapper_SetLayout_005553E0(WeaponSwapper* self, word_t a1)
{
    self->layout = (WeaponSwapperLayout_t*)(a1);
    self->state = 0;
    *(uint8_t*)&self->animating = (uint8_t)0;
}

// @fn 0x005557D0 eax(ecx)
extern "C" void* WeaponSwapper_Ctor_005557D0(WeaponSwapper* self)
{
    self->vtable = (void**)vt_neo_HudItem_00664854;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x4C));
    self->layout = nullptr;
    self->nubTexture = nullptr;
    self->currentWeapon = 0;
    self->nextWeapon = 0;
    self->state = 0;
    self->leftBank = 0;
    self->vtable = (void**)vt_WeaponSwapper_00664860;
    self->slot = 11;
    self->animTime = 0.0f;
    self->anim = nullptr;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x7C) = 0.0f;
    AT(float, self, 0x80) = 1.0f;
    AT(float, self, 0x84) = 1.0f;
    AT(float, self, 0x88) = 0.0f;
    *(uint8_t*)&self->animating = (uint8_t)0;
    *(uint8_t*)&self->resetTime = (uint8_t)0;
    self->nubAlpha = 0.0f;
    AT(uint8_t, self, 0x8E) = (uint8_t)0;
    self->type = 11;
    return self;
}

// @fn 0x00556160 void(ecx,s0,s1)
extern "C" void WeaponSwapperLayout_t_SetNextWeaponRect_00556160(WeaponSwapperLayout_t* self, uint8_t* a1, uint8_t* a2)
{
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x3) << 4) + (word_t)self), 0x0) = AT(word_t, a1, 0x0);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x3) << 4) + (word_t)self), 0x4) = AT(word_t, a1, 0x4);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x3) << 4) + (word_t)self), 0x8) = AT(word_t, a1, 0x8);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x3) << 4) + (word_t)self), 0xC) = AT(word_t, a1, 0xC);
}

// @fn 0x00556190 void(ecx,s0,s1)
extern "C" void WeaponSwapperLayout_t_SetNubRect_00556190(WeaponSwapperLayout_t* self, uint8_t* a1, uint8_t* a2)
{
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x5) << 4) + (word_t)self), 0x0) = AT(word_t, a1, 0x0);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x5) << 4) + (word_t)self), 0x4) = AT(word_t, a1, 0x4);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x5) << 4) + (word_t)self), 0x8) = AT(word_t, a1, 0x8);
    AT(word_t, (uint8_t*)(((word_t)(a2 + 0x5) << 4) + (word_t)self), 0xC) = AT(word_t, a1, 0xC);
}

// @fn 0x005561C0 void(ecx,s0)
extern "C" void WeaponSwapperLayout_t_SetLeftBankOffset_005561C0(WeaponSwapperLayout_t* self, uint8_t* a1)
{
    AT(float, self, 0x70) = AT(float, a1, 0x0);
    AT(float, self, 0x74) = AT(float, a1, 0x4);
}

// @fn 0x005561E0 void(ecx,s0)
extern "C" void WeaponSwapperLayout_t_SetWaitScale_005561E0(WeaponSwapperLayout_t* self, uint8_t* a1)
{
    AT(float, self, 0x78) = AT(float, a1, 0x0);
    AT(float, self, 0x7C) = AT(float, a1, 0x4);
}

// @fn 0x00556200 void(ecx,s0)
extern "C" void WeaponSwapperLayout_t_SetNubAlphaFreq_00556200(WeaponSwapperLayout_t* self, float a1)
{
    self->nubAlphaFreq = a1;
}

// @fn 0x00556210 eax(ecx,s0)
extern "C" word_t WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(WeaponSwapperLayout_t* self, uint8_t* a1)
{
    return ((word_t)(a1 + 0x1) << 4) + (word_t)self;
}

// @fn 0x00556220 eax(ecx,s0)
extern "C" word_t WeaponSwapperLayout_t_GetNextWeaponRect_00556220(WeaponSwapperLayout_t* self, uint8_t* a1)
{
    return ((word_t)(a1 + 0x3) << 4) + (word_t)self;
}

// @fn 0x00556230 eax(ecx,s0)
extern "C" word_t WeaponSwapperLayout_t_GetNubRect_00556230(WeaponSwapperLayout_t* self, uint8_t* a1)
{
    return ((word_t)(a1 + 0x5) << 4) + (word_t)self;
}

// @fn 0x00556240 eax(ecx)
extern "C" void* WeaponSwapperLayout_t_GetLeftBankOffset_00556240(WeaponSwapperLayout_t* self)
{
    return (uint8_t*)self + 0x70;
}

// @fn 0x00556250 eax(ecx)
extern "C" void* WeaponSwapperLayout_t_GetWaitScale_00556250(WeaponSwapperLayout_t* self)
{
    return (uint8_t*)self + 0x78;
}

// @fn 0x00556260 st0(ecx)
extern "C" float WeaponSwapperLayout_t_GetNubAlphaFreq_00556260(WeaponSwapperLayout_t* self)
{
    return self->nubAlphaFreq;
}

// @fn 0x00556270 eax(ecx,s0)
extern "C" word_t WeaponSwapperLayout_t_GetCurrentSwivelAnim_00556270(WeaponSwapperLayout_t* self, word_t a1)
{
    return ((word_t)self + ((a1 + (a1 * 2)) * 8)) + 132;
}

// @fn 0x005562B0 eax(ecx,s0)
extern "C" word_t WeaponSwapperLayout_t_GetScaleInAnim_005562B0(WeaponSwapperLayout_t* self, word_t a1)
{
    return ((word_t)self + ((a1 + (a1 * 2)) * 8)) + 228;
}

// @fn 0x005562D0 eax(ecx,s0)
extern "C" word_t WeaponSwapperLayout_t_GetScaleOutAnim_005562D0(WeaponSwapperLayout_t* self, word_t a1)
{
    return ((word_t)self + ((a1 + (a1 * 2)) * 8)) + 0x114;
}

// @fn 0x00556660 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* HealthBar_Ctor_00556660(neo_HealthBar* self, float a1, float a2, float a3, float a4, word_t a5, word_t a6, word_t a7)
{
    HudItem_CtorRectColour_0055AC10(self, a1, a2, a3, a4, a5, a6, a7);
    self->vtable = (void**)vt_neo_HealthBar_00664894;
    self->flashTimer = 0.0f;
    return self;
}

// @fn 0x00556BF0 eax(ecx)
extern "C" word_t PlayerHealthBar_Draw_00556BF0(neo_PlayerHealthBar* self)
{
    self->entity = (void*)(AT(word_t, g_Player_00789490, 0));
    return HealthBar_Draw_005567B0(self);
}

// @fn 0x00556C00 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* PlayerStaminaBar_Ctor_00556C00(neo_PlayerStaminaBar* self, float a1, float a2, float a3, float a4, word_t a5, word_t a6, word_t a7)
{
    HudItem_CtorRectColour_0055AC10(self, a1, a2, a3, a4, a5, a6, a7);
    self->vtable = (void**)vt_neo_PlayerStaminaBar_006648F8;
    self->type = 4;
    return self;
}

// @fn 0x00556CD0 eax(ecx)
extern "C" void* ContextButtonDisplay_Ctor_00556CD0(neo_ContextButtonDisplay* self)
{
    float v1 = AT(float, g_0063C28C, 0);
    HudItem_CtorRectColour_0055AC10(self, 0.0f, 0.0f, v1, v1, 255, 255, 255);
    self->vtable = (void**)vt_neo_ContextButtonDisplay_0066496C;
    return self;
}

// @fn 0x00556E30 eax(ecx)
extern "C" void* QuickTimeButtonsDisplay_Ctor_00556E30(neo_QuickTimeButtonsDisplay* self)
{
    float v1 = AT(float, g_0063C28C, 0);
    HudItem_CtorRectColour_0055AC10(self, 0.0f, 0.0f, v1, v1, 255, 255, 255);
    self->vtable = (void**)vt_neo_QuickTimeButtonsDisplay_00664978;
    return self;
}

// @fn 0x00557620 void(ecx)
extern "C" void ExecutionBox_ResetToFullSize_00557620(neo_ExecutionBox* self)
{
    self->alpha = 255;
    self->offsetX = 0.0f;
    self->fadeStartTime = 0;
    AT(float, self, 0xA8) = 0.0f;
    self->currentWidth = self->width;
    self->currentHeight = self->height;
}

// @fn 0x00557700 void(ecx)
extern "C" void ExecutionBox_Hide_00557700(neo_ExecutionBox* self)
{
    self->visible = 0;
    self->animState = 6;
}

// @fn 0x00557710 void(ecx)
extern "C" void ExecutionBox_Reset_00557710(neo_ExecutionBox* self)
{
    AT(word_t, self, 0x54) = 0;
    AT(word_t, self, 0x58) = 0;
    AT(word_t, self, 0x5C) = 0;
    self->offsetX = 0.0f;
    AT(float, self, 0xA8) = 0.0f;
    AT(word_t, self, 0x60) = 0;
    float v1 = self->height;
    AT(word_t, self, 0x64) = 0;
    self->currentHeight = v1;
    self->state = 0;
    float v2 = self->width;
    self->animState = 0;
    self->currentWidth = v2;
    self->frameTime = 0;
    self->fadeStartTime = 0;
    self->blue = 0;
    self->green = 0;
    self->red = 0;
    self->innerBlue = 0;
    self->innerGreen = 0;
    self->innerRed = 0;
    self->frame = 0;
    self->frameCount = 0;
    *(uint8_t*)&self->fading = (uint8_t)0;
    self->alpha = 255;
}

// @fn 0x00557790 eax(ecx)
extern "C" word_t ExecutionBox_IsState1_00557790(neo_ExecutionBox* self)
{
    return ((word_t)self->state) == 1;
}

// @fn 0x00559D50 void(ecx,s0,s1)
extern "C" void HudManager_t_SetItemValue_00559D50(HudManager_t* self, word_t a1, word_t a2)
{
    AT(word_t, AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x0), 0x30) = a2;
}
