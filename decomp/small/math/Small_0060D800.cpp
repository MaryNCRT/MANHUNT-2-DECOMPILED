// Small straight-line functions of the math code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
}


// @fn 0x0060D800 void(s0,s1,s2)
extern "C" void Vec3_Add_0060D800(uint8_t* a1, uint8_t* a2, uint8_t* a3)
{
    AT(float, a1, 0x0) = (AT(float, a2, 0x0) + AT(float, a3, 0x0));
    AT(float, a1, 0x4) = (AT(float, a2, 0x4) + AT(float, a3, 0x4));
    AT(float, a1, 0x8) = (AT(float, a2, 0x8) + AT(float, a3, 0x8));
}

// @fn 0x0060D830 void(s0,s1,s2)
extern "C" void Vec3_Sub_0060D830(uint8_t* a1, uint8_t* a2, uint8_t* a3)
{
    AT(float, a1, 0x0) = (AT(float, a2, 0x0) - AT(float, a3, 0x0));
    AT(float, a1, 0x4) = (AT(float, a2, 0x4) - AT(float, a3, 0x4));
    AT(float, a1, 0x8) = (AT(float, a2, 0x8) - AT(float, a3, 0x8));
}
