// Small straight-line functions of the hud code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/neo_HudItem.h"

extern "C" {
void String_t_String_t_005FDE50(void*, word_t);
word_t InvStatus_GetSelectedInventorySlot_0054C1A0();
void LureTrajectory_t_LureTrajectory_t_005FC7E0(void*);
void StaticDtorLureTrajectory_00637290();
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t g_0063CE68[];
extern uint8_t g_0063D294[];
extern uint8_t vt_neo_HudItem_00664854[];
extern uint8_t g_SlotIcons_0075CF5C[];
extern uint8_t g_LureTrajectory_007970A8[];
}
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x0054C1A0 eax()
// @abi 0x005FC7E0 eax(ecx)
// @abi 0x00637290 void()

// @fn 0x0055AC10 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* HudItem_CtorRectColour_0055AC10(neo_HudItem* self, float a1, float a2, float a3, float a4, word_t a5, word_t a6, word_t a7)
{
    self->x = a1;
    self->red = a5;
    self->y = a2;
    self->width = a3;
    self->blue = a7;
    self->height = a4;
    self->vtable = (void**)vt_neo_HudItem_00664854;
    self->textOffsetX = 0.0f;
    self->visible = 1;
    self->textX = 0.0f;
    *(uint8_t*)&self->blinking = (uint8_t)0;
    self->textY = 0.0f;
    *(uint8_t*)&self->active = (uint8_t)0;
    float v1 = AT(float, g_0063CE68, 0);
    self->green = a6;
    self->textScale = v1;
    self->alpha = 255;
    float v2 = AT(float, g_0063D294, 0);
    self->entity = nullptr;
    self->textScaleY = v2;
    self->textAlign = 2;
    String_t_String_t_005FDE50(((uint8_t*)self + 0x4C), (word_t)g_EmptyString_0063B731);
    self->type = 7;
    return self;
}

// @fn 0x0055ACC0 void(ecx,s0,s1,s2,s3)
extern "C" void HudItem_SetColour_0055ACC0(neo_HudItem* self, word_t a1, word_t a2, word_t a3, word_t a4)
{
    self->red = a1;
    self->green = a2;
    self->blue = a3;
    self->alpha = a4;
}

// @fn 0x0055B7B0 eax()
extern "C" word_t InvStatus_GetSelectedSlotIcon_0055B7B0()
{
    word_t v1 = InvStatus_GetSelectedInventorySlot_0054C1A0();
    return AT(word_t, (g_SlotIcons_0075CF5C + (v1 * 4)), 0x0);
}

// @fn 0x00635460 eax()
extern "C" word_t StaticInitLureTrajectory_00635460()
{
    LureTrajectory_t_LureTrajectory_t_005FC7E0(g_LureTrajectory_007970A8);
    word_t v2 = (word_t)atexit(StaticDtorLureTrajectory_00637290);
    return v2;
}

// @fn 0x00636650 void()
extern "C" void Sub_00636650() {}

// @fn 0x00636830 void()
extern "C" void Sub_00636830() {}

// @fn 0x00636850 void()
extern "C" void Sub_00636850() {}

// @fn 0x00636B90 void()
extern "C" void StaticDtorFreeAim_00636B90() {}
