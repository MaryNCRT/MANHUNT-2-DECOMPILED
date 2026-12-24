// Small straight-line functions of the hud code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InvSlotColour_t.h"
#include "mh2/classes/InventorySlot_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/neo_ExecutionBox.h"
#include "mh2/classes/neo_HudItem.h"
#include "mh2/classes/neo_PlayerHealthBar.h"
#include "mh2/classes/neo_Radar.h"

extern "C" {
void HealthBar_Ctor_00556660(void*, float, float, float, float, word_t, word_t, word_t);
void HudItem_CtorRectColour_0055AC10(void*, float, float, float, float, word_t, word_t, word_t);
void ExecutionBox_Reset_00557710(void*);
void HudItem_SetColour_0055ACC0(void*, word_t, word_t, word_t, word_t);
void String_t_String_t_005FDE50(void*, word_t);
void Sub_00636650();
void StaticDtorRadarIcons_00636680();
void Sub_00636830();
void Sub_00636850();
void FreeAim_t_Ctor_00592AE0(void*);
void StaticDtorFreeAim_00636B90();
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t g_0063CE68[];
extern uint8_t g_0063D294[];
extern uint8_t vt_neo_HudItem_00664854[];
extern uint8_t vt_neo_PlayerHealthBar_006648EC[];
extern uint8_t vt_neo_ExecutionBox_00664A44[];
extern uint8_t vt_neo_Radar_00665E94[];
extern uint8_t g_ScreenWidth_0075A934[];
extern uint8_t g_JitterAmount_0075A93C[];
extern uint8_t g_SelectedSlot_0075CF38[];
extern uint8_t g_IconScale_0075F0C8[];
extern uint8_t g_HudScale_0075F0CC[];
extern uint8_t g_HudScaleInverse_0075F0D0[];
extern uint8_t g_0075F0D4[];
extern uint8_t g_FreeAim_0076DE50[];
extern uint8_t g_LureCurveTexture_007970A0[];
extern uint8_t g_LureTargetTexture_007970A4[];
}
// @abi 0x00556660 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x0055AC10 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00557710 void(ecx)
// @abi 0x0055ACC0 void(ecx,s0,s1,s2,s3)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00636650 void()
// @abi 0x00636680 void()
// @abi 0x00636830 void()
// @abi 0x00636850 void()
// @abi 0x00592AE0 eax(ecx)
// @abi 0x00636B90 void()

// @fn 0x00556BA0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* PlayerHealthBar_Ctor_00556BA0(neo_PlayerHealthBar* self, float a1, float a2, float a3, float a4, word_t a5, word_t a6, word_t a7)
{
    HealthBar_Ctor_00556660(self, a1, a2, a3, a4, a5, a6, a7);
    self->vtable = (void**)vt_neo_PlayerHealthBar_006648EC;
    self->type = 3;
    return self;
}

// @fn 0x00557900 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* ExecutionBox_Ctor_00557900(neo_ExecutionBox* self, float a1, float a2, float a3, float a4, word_t a5, word_t a6, word_t a7)
{
    HudItem_CtorRectColour_0055AC10(self, a1, a2, a3, a4, a5, a6, a7);
    self->vtable = (void**)vt_neo_ExecutionBox_00664A44;
    ExecutionBox_Reset_00557710(self);
    return self;
}

// @fn 0x00559D70 void(ecx,s0,s1,s2,s3,s4)
extern "C" void HudManager_t_SetItemColour_00559D70(HudManager_t* self, word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    HudItem_SetColour_0055ACC0(AT(uint8_t*, ((uint8_t*)self + (a1 * 4)), 0x0), a2, a3, a4, a5);
}

// @fn 0x00559EF0 eax(ecx,s0)
extern "C" word_t HudManager_t_GetItem_00559EF0(HudManager_t* self, word_t a1)
{
    return AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x0);
}

// @fn 0x00559F00 void(ecx)
extern "C" void HudManager_t_ClearActiveItems_00559F00(HudManager_t* self)
{
    AT(word_t, self, 0x34) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    AT(word_t, self, 0x4C) = 0;
    AT(word_t, self, 0x50) = 0;
    AT(word_t, self, 0x54) = 0;
    AT(word_t, self, 0x58) = 0;
    AT(word_t, self, 0x5C) = 0;
    AT(word_t, self, 0x60) = 0;
    AT(word_t, self, 0x64) = 0;
}

// @fn 0x0055AB80 eax(ecx,s0,s1,s2,s3)
extern "C" void* HudItem_CtorRect_0055AB80(neo_HudItem* self, float a1, float a2, float a3, float a4)
{
    self->x = a1;
    self->y = a2;
    *(uint8_t*)&self->blinking = (uint8_t)0;
    *(uint8_t*)&self->active = (uint8_t)0;
    self->width = a3;
    self->entity = nullptr;
    self->height = a4;
    self->vtable = (void**)vt_neo_HudItem_00664854;
    self->textOffsetX = 0.0f;
    self->visible = 1;
    self->textX = 0.0f;
    self->red = 150;
    self->textY = 0.0f;
    self->green = 150;
    float v1 = AT(float, g_0063CE68, 0);
    self->blue = 150;
    self->textScale = v1;
    self->alpha = 255;
    float v2 = AT(float, g_0063D294, 0);
    self->textAlign = 2;
    self->textScaleY = v2;
    String_t_String_t_005FDE50(((uint8_t*)self + 0x4C), (word_t)g_EmptyString_0063B731);
    self->type = 7;
    return self;
}

// @fn 0x0055ACA0 void(ecx,s0,s1,s2,s3)
extern "C" void HudItem_SetRect_0055ACA0(neo_HudItem* self, float a1, float a2, float a3, float a4)
{
    self->x = a1;
    self->y = a2;
    self->width = a3;
    self->height = a4;
}

// @fn 0x0055AD30 void(ecx,s0,s1,s2)
extern "C" void HudItem_SetTextLayout_0055AD30(neo_HudItem* self, word_t a1, float a2, float a3)
{
    self->textX = a2;
    self->textAlign = a1;
    self->textY = a3;
}

// @fn 0x0055AF20 eax(ecx)
extern "C" void* InventorySlot_t_Ctor_0055AF20(InventorySlot_t* self)
{
    self->gridX = 0.0f;
    self->gridY = 0.0f;
    *(uint8_t*)&self->glowing = (uint8_t)0;
    self->iconWidth = 0.0f;
    self->icon = nullptr;
    self->iconHeight = 0.0f;
    return self;
}

// @fn 0x0055AF40 void(ecx,s0,s1)
extern "C" void InventorySlot_t_SetPosition_0055AF40(InventorySlot_t* self, float a1, float a2)
{
    self->gridX = a1;
    self->gridY = a2;
}

// @fn 0x0055AF50 void(ecx,s0)
extern "C" void InventorySlot_t_SetGlow_0055AF50(InventorySlot_t* self, word_t a1)
{
    self->glow = a1;
}

// @fn 0x0055B6B0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void InvSlotColour_t_Set_0055B6B0(InvSlotColour_t* self, word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    self->slot = a1;
    self->red = a2;
    self->green = a3;
    self->blue = a4;
    self->alpha = a5;
}

// @fn 0x0054C1A0 eax()
extern "C" word_t InvStatus_GetSelectedInventorySlot_0054C1A0()
{
    return AT(word_t, g_SelectedSlot_0075CF38, 0);
}

// @fn 0x00565FE0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* Radar_Ctor_00565FE0(neo_Radar* self, float a1, float a2, float a3, float a4, word_t a5, word_t a6, word_t a7)
{
    HudItem_CtorRectColour_0055AC10(self, a1, a2, a3, a4, a5, a6, a7);
    self->vtable = (void**)vt_neo_Radar_00665E94;
    return self;
}

// @fn 0x005FC5D0 void(ecx)
extern "C" void LureTrajectory_t_Reset_005FC5D0(LureTrajectory_t* self)
{
    AT(word_t, g_LureCurveTexture_007970A0, 0) = 0;
    AT(word_t, g_LureTargetTexture_007970A4, 0) = 0;
    self->player = nullptr;
}

// @fn 0x005FC600 void(ecx,s0)
extern "C" void LureTrajectory_t_SetPlayer_005FC600(LureTrajectory_t* self, word_t a1)
{
    self->player = (void*)(a1);
}

// @fn 0x005FC7E0 eax(ecx)
extern "C" void* LureTrajectory_t_LureTrajectory_t_005FC7E0(LureTrajectory_t* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x3C) = 1.0f;
    AT(float, self, 0x5F0) = 0.0f;
    AT(float, self, 0x5EC) = 0.0f;
    AT(float, self, 0x5E8) = 0.0f;
    AT(float, self, 0x5E4) = 0.0f;
    AT(float, self, 0x600) = 0.0f;
    AT(float, self, 0x5FC) = 0.0f;
    AT(float, self, 0x5F8) = 0.0f;
    AT(float, self, 0x5F4) = 0.0f;
    AT(float, self, 0x610) = 0.0f;
    AT(float, self, 0x60C) = 0.0f;
    AT(float, self, 0x608) = 0.0f;
    AT(float, self, 0x604) = 0.0f;
    self->player = nullptr;
    AT(word_t, self, 0x61C) = 0;
    self->showCurve = (uint8_t)((uint8_t)0);
    return self;
}

// @fn 0x006342C0 eax()
extern "C" word_t Sub_006342C0()
{
    word_t v1 = (word_t)atexit(Sub_00636650);
    return v1;
}

// @fn 0x00634340 eax()
extern "C" word_t StaticInitRadarIcons_00634340()
{
    word_t v1 = (word_t)atexit(StaticDtorRadarIcons_00636680);
    return v1;
}

// @fn 0x006343F0 eax()
extern "C" word_t Sub_006343F0()
{
    word_t v1 = (word_t)atexit(Sub_00636830);
    return v1;
}

// @fn 0x00634400 void()
extern "C" void InitInventoryPosFromConstA_00634400()
{
    AT(float, g_IconScale_0075F0C8, 0) = AT(float, g_JitterAmount_0075A93C, 0);
}

// @fn 0x00634410 void()
extern "C" void InitScaleCopy_75F0CC_00634410()
{
    AT(float, g_HudScale_0075F0CC, 0) = AT(float, g_ScreenWidth_0075A934, 0);
}

// @fn 0x00634440 void()
extern "C" void InitScaleInverseTimesConst_75F0D4_00634440()
{
    AT(float, g_0075F0D4, 0) = (AT(float, g_HudScaleInverse_0075F0D0, 0) * 10.0f);
}

// @fn 0x00634460 eax()
extern "C" word_t Sub_00634460()
{
    word_t v1 = (word_t)atexit(Sub_00636850);
    return v1;
}

// @fn 0x006349D0 eax()
extern "C" word_t StaticInitFreeAim_006349D0()
{
    FreeAim_t_Ctor_00592AE0(g_FreeAim_0076DE50);
    word_t v2 = (word_t)atexit(StaticDtorFreeAim_00636B90);
    return v2;
}

// @fn 0x00636660 void()
extern "C" void StaticDtorMapNodes_00636660() {}

// @fn 0x00636670 void()
extern "C" void StaticDtorMapNoises_00636670() {}

// @fn 0x00637290 void()
extern "C" void StaticDtorLureTrajectory_00637290() {}
