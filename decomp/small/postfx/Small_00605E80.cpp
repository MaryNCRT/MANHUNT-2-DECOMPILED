// Small straight-line functions of the postfx code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void CColourRamp_t_RestoreTopRamp_00605EA0(float);
extern uint8_t g_006592C8[];
extern uint8_t g_ColourRampTop_006DA17C[];
extern uint8_t g_ColourRampStack_00797FC8[];
extern uint8_t g_00797FCC[];
}
// @abi 0x00605EA0 void(s0)

// @fn 0x00605E80 void(s0,s1,s2)
extern "C" void CColourRamp_t_GetStackEntry_00605E80(word_t a1, uint8_t* a2, uint8_t* a3)
{
    AT(word_t, a2, 0x0) = AT(word_t, (g_ColourRampStack_00797FC8 + (a1 * 8)), 0x0);
    AT(word_t, a3, 0x0) = AT(word_t, (g_00797FCC + (a1 * 8)), 0x0);
}

// @fn 0x00606B60 void(s0)
extern "C" void CColourRamp_t_Restore_00606B60(word_t a1)
{
    float v1 = AT(float, g_006592C8, 0);
    AT(word_t, g_ColourRampTop_006DA17C, 0) = a1;
    CColourRamp_t_RestoreTopRamp_00605EA0(v1);
}
