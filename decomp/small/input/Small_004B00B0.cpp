// Small straight-line functions of the input code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CPeripherals.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/PadSample_t.h"
#include "mh2/classes/PlayerConfig_t.h"

extern "C" {
void InputState_t_ClearSticks_0056F380(void*);
word_t MenuRepeat_Left_0053EDB0();
word_t MenuRepeat_Right_0053EE50();
word_t MenuRepeat_Up_0053EEE0();
word_t MenuRepeat_Down_0053EF80();
word_t MenuRepeat_Accept_0053F040();
word_t MenuRepeat_Back_0053F1A0();
void InputState_t_Ctor_0056F960(void*);
void StaticDtorInputState_00636A20();
void Sub_00636A30();
void Sub_00636A40();
void StaticDtorKeyBindings_00636A50();
void Sub_00636A60();
extern uint8_t vt_CPeripherals_00667418[];
extern uint8_t vt_CPad_00667420[];
extern uint8_t vt_CPadManager_00667428[];
extern uint8_t g_006AADE8[];
extern uint8_t g_006AADEC[];
extern uint8_t g_PlayerModel_00757580[];
extern uint8_t g_Unknown_0075B0F4[];
extern uint8_t g_RepeatHeld_0075B5D8[];
extern uint8_t g_0075B5DC[];
extern uint8_t g_0075B5E0[];
extern uint8_t g_0075B5E4[];
extern uint8_t g_0075B5E8[];
extern uint8_t g_0075B5EC[];
extern uint8_t g_0075B5F0[];
extern uint8_t g_0075B5F4[];
extern uint8_t g_0075B5F8[];
extern uint8_t g_0075B5FC[];
extern uint8_t g_0075B600[];
extern uint8_t g_MenuRepeatUp_0075B604[];
extern uint8_t g_0075B608[];
extern uint8_t g_MenuRepeatDown_0075B60C[];
extern uint8_t g_0075B610[];
extern uint8_t g_0075B614[];
extern uint8_t g_0075B618[];
extern uint8_t g_0075B61C[];
extern uint8_t g_ActiveCheats_0076BE40[];
extern uint8_t g_0076BE44[];
extern uint8_t g_MouseDelta_0076BE64[];
extern uint8_t g_0076BE68[];
extern uint8_t g_MouseButtons_0076BE6C[];
extern uint8_t g_InputState_0076BE7C[];
extern uint8_t g_MousePosition_0076BE90[];
extern uint8_t g_0076BE94[];
extern uint8_t g_KeyEvents_0076BEA0[];
extern uint8_t g_0076BEA4[];
extern uint8_t g_0076BEA8[];
extern uint8_t g_0076BEAC[];
extern uint8_t g_0076BEB0[];
extern uint8_t g_0076BEB4[];
extern uint8_t g_0076BEB8[];
extern uint8_t g_0076BEBC[];
extern uint8_t g_0076BEC0[];
extern uint8_t g_0076BEC4[];
extern uint8_t g_0076BEC8[];
extern uint8_t g_0076BECC[];
extern uint8_t g_0076BED0[];
extern uint8_t g_0076BED4[];
extern uint8_t g_0076BED8[];
extern uint8_t g_0076BEDC[];
extern uint8_t g_0076BEE0[];
extern uint8_t g_0076BEE4[];
extern uint8_t g_0076BEE8[];
extern uint8_t g_0076BEEC[];
extern uint8_t g_0076BEF0[];
extern uint8_t g_0076BEF4[];
extern uint8_t g_0076BEF8[];
extern uint8_t g_0076BEFC[];
extern uint8_t g_0076BF00[];
extern uint8_t g_0076BF04[];
extern uint8_t g_0076BF08[];
extern uint8_t g_0076BF0C[];
extern uint8_t g_0076BF10[];
extern uint8_t g_0076BF14[];
}
// @abi 0x0056F380 void(ecx)
// @abi 0x0053EDB0 eax()
// @abi 0x0053EE50 eax()
// @abi 0x0053EEE0 eax()
// @abi 0x0053EF80 eax()
// @abi 0x0053F040 eax()
// @abi 0x0053F1A0 eax()
// @abi 0x0056F960 eax(ecx)
// @abi 0x00636A20 void()
// @abi 0x00636A30 void()
// @abi 0x00636A40 void()
// @abi 0x00636A50 void()
// @abi 0x00636A60 void()

// @fn 0x004B00B0 void()
extern "C" void ClearMouseState_004B00B0()
{
    InputState_t_ClearSticks_0056F380(g_InputState_0076BE7C);
    AT(float, g_0076BE68, 0) = 0.0f;
    AT(word_t, g_MouseButtons_0076BE6C, 0) = 0;
    AT(float, g_MouseDelta_0076BE64, 0) = 0.0f;
}

// @fn 0x0053E150 void()
extern "C" void Sub_0053E150()
{
    AT(word_t, g_Unknown_0075B0F4, 0) = 0;
}

// @fn 0x00541EE0 void()
extern "C" void MenuRepeat_Update_00541EE0()
{
    AT(word_t, g_0075B5F0, 0) = MenuRepeat_Left_0053EDB0();
    AT(word_t, g_0075B5F4, 0) = (AT(word_t, g_RepeatHeld_0075B5D8, 0) != 0);
    word_t v3 = MenuRepeat_Right_0053EE50();
    word_t v4 = AT(word_t, g_0075B5DC, 0);
    AT(word_t, g_0075B5F8, 0) = v3;
    AT(word_t, g_0075B5FC, 0) = (v4 != 0);
    word_t v5 = MenuRepeat_Up_0053EEE0();
    word_t v6 = AT(word_t, g_0075B5E0, 0);
    AT(word_t, g_0075B600, 0) = v5;
    AT(word_t, g_MenuRepeatUp_0075B604, 0) = (v6 != 0);
    AT(word_t, g_0075B608, 0) = MenuRepeat_Down_0053EF80();
    AT(word_t, g_MenuRepeatDown_0075B60C, 0) = (AT(word_t, g_0075B5E4, 0) != 0);
    word_t v9 = MenuRepeat_Accept_0053F040();
    word_t v10 = AT(word_t, g_0075B5E8, 0);
    AT(word_t, g_0075B610, 0) = v9;
    AT(word_t, g_0075B614, 0) = (v10 != 0);
    word_t v11 = MenuRepeat_Back_0053F1A0();
    word_t v12 = AT(word_t, g_0075B5EC, 0);
    AT(word_t, g_0075B618, 0) = v11;
    AT(word_t, g_0075B61C, 0) = (v12 != 0);
}

// @fn 0x0056E1F0 eax(ecx)
extern "C" void* CPeripherals_Ctor_0056E1F0(CPeripherals* self)
{
    self->vtable = (void**)vt_CPeripherals_00667418;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    return self;
}

// @fn 0x0056E330 eax(ecx)
extern "C" void* PadSample_t_Ctor_0056E330(PadSample_t* self)
{
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    return self;
}

// @fn 0x0056F080 void()
extern "C" void DisableCheats_0056F080()
{
    AT(word_t, g_ActiveCheats_0076BE40, 0) = 0;
    AT(word_t, g_PlayerModel_00757580, 0) = 0;
    AT(word_t, g_0076BE44, 0) = 0;
}

// @fn 0x0056F390 void(ecx)
extern "C" void InputState_t_ConsumeButtons_0056F390(InputState_t* self)
{
    word_t v1 = ((word_t)self->buttons);
    self->heldButtons = (uint32_t)((((word_t)self->heldButtons) & v1));
    self->previousButtons = v1;
}

// @fn 0x0056F560 void()
extern "C" void ResetMousePosition_0056F560()
{
    AT(float, g_MousePosition_0076BE90, 0) = 0.0f;
    AT(float, g_0076BE94, 0) = 0.0f;
}

// @fn 0x0056FFE0 void(ecx,s0,s1,s2)
extern "C" void PlayerConfig_t_BindAction_0056FFE0(PlayerConfig_t* self, word_t a1, word_t a2, word_t a3)
{
    AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x580) = a3;
    AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x658) = (AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x658) | a2);
}

// @fn 0x006346B0 eax()
extern "C" word_t StaticInitInputState_006346B0()
{
    InputState_t_Ctor_0056F960(g_InputState_0076BE7C);
    word_t v2 = (word_t)atexit(StaticDtorInputState_00636A20);
    return v2;
}

// @fn 0x006346D0 eax()
extern "C" word_t Sub_006346D0()
{
    word_t v1 = (word_t)atexit(Sub_00636A30);
    return v1;
}

// @fn 0x006346E0 eax()
extern "C" word_t Sub_006346E0()
{
    word_t v1 = (word_t)atexit(Sub_00636A40);
    return v1;
}

// @fn 0x006346F0 eax()
extern "C" word_t StaticInitKeyBindings_006346F0()
{
    AT(word_t, g_KeyEvents_0076BEA0, 0) = 255;
    AT(word_t, g_0076BEA4, 0) = 0;
    AT(word_t, g_0076BEA8, 0) = 0;
    AT(word_t, g_0076BEAC, 0) = 255;
    AT(word_t, g_0076BEB0, 0) = 0;
    AT(word_t, g_0076BEB4, 0) = 0;
    AT(word_t, g_0076BEB8, 0) = 255;
    AT(word_t, g_0076BEBC, 0) = 0;
    AT(word_t, g_0076BEC0, 0) = 0;
    AT(word_t, g_0076BEC4, 0) = 255;
    AT(word_t, g_0076BEC8, 0) = 0;
    AT(word_t, g_0076BECC, 0) = 0;
    AT(word_t, g_0076BED0, 0) = 255;
    AT(word_t, g_0076BED4, 0) = 0;
    AT(word_t, g_0076BED8, 0) = 0;
    AT(word_t, g_0076BEDC, 0) = 255;
    AT(word_t, g_0076BEE0, 0) = 0;
    AT(word_t, g_0076BEE4, 0) = 0;
    AT(word_t, g_0076BEE8, 0) = 255;
    AT(word_t, g_0076BEEC, 0) = 0;
    AT(word_t, g_0076BEF0, 0) = 0;
    AT(word_t, g_0076BEF4, 0) = 255;
    AT(word_t, g_0076BEF8, 0) = 0;
    AT(word_t, g_0076BEFC, 0) = 0;
    AT(word_t, g_0076BF00, 0) = 255;
    AT(word_t, g_0076BF04, 0) = 0;
    AT(word_t, g_0076BF08, 0) = 0;
    AT(word_t, g_0076BF0C, 0) = 255;
    AT(word_t, g_0076BF10, 0) = 0;
    AT(word_t, g_0076BF14, 0) = 0;
    word_t v1 = (word_t)atexit(StaticDtorKeyBindings_00636A50);
    return v1;
}

// @fn 0x006347B0 eax()
extern "C" word_t Sub_006347B0()
{
    word_t v1 = (word_t)atexit(Sub_00636A60);
    return v1;
}

// @fn 0x00636A00 void()
extern "C" void StaticDtorPadManager_00636A00()
{
    AT(uint8_t*, g_006AADE8, 0) = vt_CPadManager_00667428;
    AT(uint8_t*, g_006AADEC, 0) = vt_CPad_00667420;
}
