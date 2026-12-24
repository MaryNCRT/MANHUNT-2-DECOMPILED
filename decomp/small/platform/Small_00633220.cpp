// Small straight-line functions of the platform code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
word_t Timer_t_Timer_t_005FE3B0(void*);
void CPCPlatform_Constructor_004DF760(void*);
void StaticDtorPlatformA_00637470();
void StaticDtorPlatformB_00637480();
void GameApp_Constructor_004DF400(void*, word_t, word_t);
void StaticDtorGameApp_00637490();
extern uint8_t vt_CPeripherals_00667418[];
extern uint8_t g_Timer_007064E8[];
extern uint8_t g_0076B34C[];
extern uint8_t g_0079E70C[];
extern uint8_t g_0079E718[];
extern uint8_t g_GameAppObject_0079E728[];
}
// @abi 0x005FE3B0 eax(ecx)
// @abi 0x004DF760 eax(ecx)
// @abi 0x00637470 eax()
// @abi 0x00637480 eax()
// @abi 0x004DF400 eax(ecx,s0,s1)
// @abi 0x00637490 void()

// @fn 0x00633220 eax()
extern "C" word_t StaticInit_7064E8_00633220()
{
    return Timer_t_Timer_t_005FE3B0(g_Timer_007064E8);
}

// @fn 0x00635690 eax()
extern "C" word_t StaticInitPlatformA_00635690()
{
    CPCPlatform_Constructor_004DF760(g_0079E718);
    word_t v2 = (word_t)atexit(StaticDtorPlatformA_00637470);
    return v2;
}

// @fn 0x006356B0 eax()
extern "C" word_t StaticInitPlatformB_006356B0()
{
    CPCPlatform_Constructor_004DF760(g_0079E70C);
    word_t v2 = (word_t)atexit(StaticDtorPlatformB_00637480);
    return v2;
}

// @fn 0x006356D0 eax()
extern "C" word_t StaticInitGameApp_006356D0()
{
    GameApp_Constructor_004DF400(g_GameAppObject_0079E728, 0x280, 0x1E0);
    word_t v2 = (word_t)atexit(StaticDtorGameApp_00637490);
    return v2;
}

// @fn 0x006369F0 void()
extern "C" void StaticDtorPeripherals_006369F0()
{
    AT(uint8_t*, g_0076B34C, 0) = vt_CPeripherals_00667418;
}
