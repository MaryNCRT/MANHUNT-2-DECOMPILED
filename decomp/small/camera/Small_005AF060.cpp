// Small straight-line functions of the camera code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void PlayerCamera_t_SetAllCollisionFlags_00590F00(void*, uint8_t);
void PtrList_t_Clear_00605A80(void*);
extern uint8_t g_PlayerCamera_0076F240[];
extern uint8_t g_0076F2A8[];
}
// @abi 0x00590F00 void(ecx,s0:b)
// @abi 0x00605A80 void(ecx)

// @fn 0x005AF060 void(s0)
extern "C" void SetAllFlags_005AF060(word_t a1)
{
    PlayerCamera_t_SetAllCollisionFlags_00590F00(g_PlayerCamera_0076F240, (uint8_t)a1);
}

// @fn 0x00636C60 void()
extern "C" void Sub_00636C60() {}

// @fn 0x00636C70 void()
extern "C" void Sub_00636C70() {}

// @fn 0x00636C80 void()
extern "C" void Sub_00636C80() {}

// @fn 0x00636C90 void()
extern "C" void Sub_00636C90() {}

// @fn 0x00636CB0 void()
extern "C" void StaticDtorPlayerCamera_00636CB0()
{
    PtrList_t_Clear_00605A80(g_0076F2A8);
}

// @fn 0x00636D40 void()
extern "C" void Sub_00636D40() {}

// @fn 0x00636F70 void()
extern "C" void StaticDtorFollowCamera_00636F70() {}
