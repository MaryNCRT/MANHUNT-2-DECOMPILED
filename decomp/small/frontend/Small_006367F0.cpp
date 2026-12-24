// Small straight-line functions of the frontend code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void String_t_Dtor_005FDB40(void*);
extern uint8_t g_ControllerBTextureName_0075EF44[];
extern uint8_t g_ControllerTextureName_0075EF4C[];
extern uint8_t g_0075F6E0[];
extern uint8_t g_BrightnessSliderName_0075F6E8[];
extern uint8_t g_0075F6F0[];
extern uint8_t g_SlotInfoName_0075F708[];
extern uint8_t g_StarTextureName_0075F714[];
}
// @abi 0x005FDB40 void(ecx)

// @fn 0x006367F0 void()
extern "C" void StaticDtorControllerTextureName_006367F0()
{
    String_t_Dtor_005FDB40(g_ControllerTextureName_0075EF4C);
}

// @fn 0x00636800 void()
extern "C" void StaticDtorControllerBTextureName_00636800()
{
    String_t_Dtor_005FDB40(g_ControllerBTextureName_0075EF44);
}

// @fn 0x00636810 void()
extern "C" void Sub_00636810() {}

// @fn 0x00636820 void()
extern "C" void Sub_00636820() {}

// @fn 0x00636870 void()
extern "C" void StaticDtorFirstPageName_00636870()
{
    String_t_Dtor_005FDB40(g_0075F6E0);
}

// @fn 0x00636880 void()
extern "C" void StaticDtorSavePageName_00636880()
{
    String_t_Dtor_005FDB40(g_0075F6F0);
}

// @fn 0x006368A0 void()
extern "C" void StaticDtorBrightnessSliderName_006368A0()
{
    String_t_Dtor_005FDB40(g_BrightnessSliderName_0075F6E8);
}

// @fn 0x006368C0 void()
extern "C" void StaticDtorSlotInfoName_006368C0()
{
    String_t_Dtor_005FDB40(g_SlotInfoName_0075F708);
}

// @fn 0x006368D0 void()
extern "C" void Sub_006368D0() {}

// @fn 0x006368E0 void()
extern "C" void Sub_006368E0() {}

// @fn 0x006368F0 void()
extern "C" void StaticDtorEpisodeStarTextureName_006368F0()
{
    String_t_Dtor_005FDB40(g_StarTextureName_0075F714);
}
