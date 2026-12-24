// Small straight-line functions of the render code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void PushRenderState_00609580(word_t);
void SetRenderState_0060BFC0(word_t, word_t);
void SetBlendFunc_00609480(word_t, word_t);
void PushDepthState_00609520();
}
// @abi 0x00609580 void(s0)
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x00609480 eax(s0,s1)
// @abi 0x00609520 void()

// @fn 0x00609600 void(s0,s1)
extern "C" void PushSetRenderState_00609600(word_t a1, word_t a2)
{
    PushRenderState_00609580(a1);
    SetRenderState_0060BFC0(a1, a2);
}

// @fn 0x0060A1E0 void()
extern "C" void Set2DRenderStates_0060A1E0()
{
    SetRenderState_0060BFC0(1, 0);
    SetRenderState_0060BFC0(21, 0);
    SetRenderState_0060BFC0(12, 1);
    SetRenderState_0060BFC0(13, 1);
    SetRenderState_0060BFC0(7, 2);
    SetRenderState_0060BFC0(9, 0);
    SetRenderState_0060BFC0(2, 0);
    SetRenderState_0060BFC0(41, 2);
    SetBlendFunc_00609480(5, 6);
}

// @fn 0x0060A280 void()
extern "C" void DisableDepth_0060A280()
{
    PushDepthState_00609520();
    SetRenderState_0060BFC0(6, 0);
    SetRenderState_0060BFC0(8, 0);
}

// @fn 0x00636F60 void()
extern "C" void Sub_00636F60() {}

// @fn 0x00637050 void()
extern "C" void Sub_00637050() {}

// @fn 0x00637060 void()
extern "C" void Sub_00637060() {}

// @fn 0x00637070 void()
extern "C" void Sub_00637070() {}

// @fn 0x00637400 void()
extern "C" void Sub_00637400() {}
