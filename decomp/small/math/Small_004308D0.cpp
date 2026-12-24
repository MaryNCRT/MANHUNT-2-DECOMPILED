// Small straight-line functions of the math code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void Vec3_Add_0060D800(void*, word_t, word_t);
void Vec3_Scale_0060D860(void*, word_t, float);
void Vec3_Sub_0060D830(void*, void*, word_t);
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)

// @fn 0x004308D0 eax(s0,s1,s2)
extern "C" void* VectorAdd_004308D0(uint8_t* a1, word_t a2, word_t a3)
{
    AT(float, a1, 0xC) = 0.0f;
    AT(float, a1, 0x8) = 0.0f;
    AT(float, a1, 0x4) = 0.0f;
    AT(float, a1, 0x0) = 0.0f;
    Vec3_Add_0060D800(a1, a2, a3);
    return a1;
}

// @fn 0x00430900 eax(s0,s1,s2)
extern "C" void* VectorScale_00430900(uint8_t* a1, word_t a2, float a3)
{
    AT(float, a1, 0xC) = 0.0f;
    AT(float, a1, 0x8) = 0.0f;
    AT(float, a1, 0x4) = 0.0f;
    AT(float, a1, 0x0) = 0.0f;
    Vec3_Scale_0060D860(a1, a2, a3);
    return a1;
}

// @fn 0x004952D0 eax(s0,s1,s2)
extern "C" void* Vec4Scale_004952D0(uint8_t* a1, float a2, word_t a3)
{
    AT(float, a1, 0xC) = 0.0f;
    AT(float, a1, 0x8) = 0.0f;
    AT(float, a1, 0x4) = 0.0f;
    AT(float, a1, 0x0) = 0.0f;
    Vec3_Scale_0060D860(a1, a3, a2);
    return a1;
}

// @fn 0x004F73A0 eax(ecx,s0)
extern "C" void* Vec3Subtract_004F73A0(void* self, word_t a1)
{
    Vec3_Sub_0060D830(self, self, a1);
    return self;
}

// @fn 0x0057F720 void(ecx,s0,s1,s2,s3)
extern "C" void Quat_Set_0057F720(void* self, float a1, float a2, float a3, float a4)
{
    AT(float, self, 0x0) = a1;
    AT(float, self, 0x4) = a2;
    AT(float, self, 0x8) = a3;
    AT(float, self, 0xC) = a4;
}

// @fn 0x0060D8C0 void(s0,s1)
extern "C" void Vec3_Negate_0060D8C0(uint8_t* a1, uint8_t* a2)
{
    AT(float, a1, 0x0) = -(AT(float, a2, 0x0));
    AT(float, a1, 0x4) = -(AT(float, a2, 0x4));
    AT(float, a1, 0x8) = -(AT(float, a2, 0x8));
}

// @fn 0x00636A90 void()
extern "C" void Sub_00636A90() {}

// @fn 0x00636AA0 void()
extern "C" void Sub_00636AA0() {}
