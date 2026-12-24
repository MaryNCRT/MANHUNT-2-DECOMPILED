// Small straight-line functions of the math code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Vec4_t.h"

extern "C" {
void Vec3_Add_0060D800(void*, void*, word_t);
void Vec3_Scale_0060D860(void*, void*, float);
void Vec3_Sub_0060D830(void*, word_t, word_t);
void Vec3_Negate_0060D8C0(void*, word_t);
void Quat_Set_0057F720(void*, float, float, float, float);
float Vec3_Dot_0060D8E0(word_t, word_t);
void Sub_00636A90();
void Sub_00636AA0();
extern uint8_t g_IdentityQuatX_0076CAA0[];
extern uint8_t g_IdentityQuatY_0076CAA4[];
extern uint8_t g_IdentityQuatZ_0076CAA8[];
extern uint8_t g_IdentityQuatW_0076CAAC[];
extern uint8_t g_QuatIdentity_0076CAB0[];
extern uint8_t g_0076CAB4[];
extern uint8_t g_0076CAB8[];
extern uint8_t g_0076CABC[];
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0057F720 void(ecx,s0,s1,s2,s3)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x00636A90 void()
// @abi 0x00636AA0 void()

// @fn 0x00414A50 eax(ecx)
extern "C" void* Vec4Zero_00414A50(void* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    return self;
}

// @fn 0x00414BF0 eax(ecx,s0)
extern "C" void* Vec4_t_Set_00414BF0(Vec4_t* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    return self;
}

// @fn 0x00414C40 eax(ecx,s0)
extern "C" void* Vec3AddAssign_00414C40(void* self, word_t a1)
{
    Vec3_Add_0060D800(self, self, a1);
    return self;
}

// @fn 0x00414C60 eax(ecx,s0)
extern "C" void* Vec3ScaleAssign_00414C60(void* self, float a1)
{
    Vec3_Scale_0060D860(self, self, a1);
    return self;
}

// @fn 0x00415CA0 eax(s0,s1,s2)
extern "C" void* Vec3Sub_00415CA0(uint8_t* a1, word_t a2, word_t a3)
{
    AT(float, a1, 0xC) = 0.0f;
    AT(float, a1, 0x8) = 0.0f;
    AT(float, a1, 0x4) = 0.0f;
    AT(float, a1, 0x0) = 0.0f;
    Vec3_Sub_0060D830(a1, a2, a3);
    return a1;
}

// @fn 0x0043E9D0 eax(s0,s1)
extern "C" void* Vec3Negate_0043E9D0(uint8_t* a1, word_t a2)
{
    AT(float, a1, 0xC) = 0.0f;
    AT(float, a1, 0x8) = 0.0f;
    AT(float, a1, 0x4) = 0.0f;
    AT(float, a1, 0x0) = 0.0f;
    Vec3_Negate_0060D8C0(a1, a2);
    return a1;
}

// @fn 0x00489160 eax(ecx)
extern "C" void* Vec2Zero_00489160(void* self)
{
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    return self;
}

// @fn 0x004AB3F0 eax(ecx,s0,s1,s2,s3)
extern "C" void* Quat_t_Set_004AB3F0(void* self, float a1, float a2, float a3, float a4)
{
    Quat_Set_0057F720(self, a1, a2, a3, a4);
    return self;
}

// @fn 0x004ADEE0 eax(ecx,s0)
extern "C" void* Matrix_t_operatorAssign_004ADEE0(void* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    AT(float, self, 0x10) = AT(float, a1, 0x10);
    AT(float, self, 0x14) = AT(float, a1, 0x14);
    AT(float, self, 0x18) = AT(float, a1, 0x18);
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    AT(float, self, 0x28) = AT(float, a1, 0x28);
    AT(float, self, 0x2C) = AT(float, a1, 0x2C);
    AT(float, self, 0x30) = AT(float, a1, 0x30);
    AT(float, self, 0x34) = AT(float, a1, 0x34);
    AT(float, self, 0x38) = AT(float, a1, 0x38);
    AT(float, self, 0x3C) = AT(float, a1, 0x3C);
    return self;
}

// @fn 0x004ADFE0 eax(ecx,s0)
extern "C" void* CopyStruct20_004ADFE0(void* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    AT(float, self, 0x10) = AT(float, a1, 0x10);
    AT(float, self, 0x14) = AT(float, a1, 0x14);
    AT(float, self, 0x18) = AT(float, a1, 0x18);
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    return self;
}

// @fn 0x004AE020 eax(ecx)
extern "C" void* Quat_t_SetIdentity_004AE020(void* self)
{
    AT(float, self, 0x0) = AT(float, g_QuatIdentity_0076CAB0, 0);
    AT(float, self, 0x4) = AT(float, g_0076CAB4, 0);
    AT(float, self, 0x8) = AT(float, g_0076CAB8, 0);
    AT(float, self, 0xC) = AT(float, g_0076CABC, 0);
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    return self;
}

// @fn 0x004BDE60 void(s0,s1)
extern "C" void CopyVec3_004BDE60(uint8_t* a1, uint8_t* a2)
{
    AT(float, a2, 0x0) = AT(float, a1, 0x0);
    AT(float, a2, 0x4) = AT(float, a1, 0x4);
    AT(float, a2, 0x8) = AT(float, a1, 0x8);
}

// @fn 0x004F7430 eax(ecx)
extern "C" void* Sub_004F7430(void* self)
{
    AT(float, self, 0x0) = AT(float, g_IdentityQuatX_0076CAA0, 0);
    AT(float, self, 0x4) = AT(float, g_IdentityQuatY_0076CAA4, 0);
    AT(float, self, 0x8) = AT(float, g_IdentityQuatZ_0076CAA8, 0);
    AT(float, self, 0xC) = AT(float, g_IdentityQuatW_0076CAAC, 0);
    AT(float, self, 0x10) = AT(float, g_IdentityQuatX_0076CAA0, 0);
    AT(float, self, 0x14) = AT(float, g_IdentityQuatY_0076CAA4, 0);
    AT(float, self, 0x18) = AT(float, g_IdentityQuatZ_0076CAA8, 0);
    AT(float, self, 0x1C) = AT(float, g_IdentityQuatW_0076CAAC, 0);
    AT(uint8_t, self, 0x28) = 0;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    return self;
}

// @fn 0x0057E390 void(ecx)
extern "C" void Matrix_SetIdentity_0057E390(void* self)
{
    AT(float, self, 0x0) = 1.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x14) = 1.0f;
    AT(float, self, 0x28) = 1.0f;
    AT(float, self, 0x3C) = 1.0f;
}

// @fn 0x0057E4B0 void(ecx,s0)
extern "C" void Matrix_Translate_0057E4B0(void* self, word_t a1)
{
    Vec3_Add_0060D800(((uint8_t*)self + 0x30), ((uint8_t*)self + 0x30), a1);
}

// @fn 0x0057EEE0 void(ecx,s0)
extern "C" void Matrix_SetTransposed3x3_0057EEE0(void* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, a1, 0x10);
    AT(float, self, 0x8) = AT(float, a1, 0x20);
    AT(float, self, 0x10) = AT(float, a1, 0x4);
    AT(float, self, 0x14) = AT(float, a1, 0x14);
    AT(float, self, 0x18) = AT(float, a1, 0x24);
    AT(float, self, 0x20) = AT(float, a1, 0x8);
    AT(float, self, 0x24) = AT(float, a1, 0x18);
    AT(float, self, 0x28) = AT(float, a1, 0x28);
}

// @fn 0x0057F740 eax(ecx,s0)
extern "C" void* Quat_Subtract_0057F740(void* self, uint8_t* a1)
{
    AT(float, self, 0x0) = (AT(float, self, 0x0) - AT(float, a1, 0x0));
    AT(float, self, 0x4) = (AT(float, self, 0x4) - AT(float, a1, 0x4));
    AT(float, self, 0x8) = (AT(float, self, 0x8) - AT(float, a1, 0x8));
    AT(float, self, 0xC) = (AT(float, self, 0xC) - AT(float, a1, 0xC));
    return self;
}

// @fn 0x0057FF10 eax(ecx,s0)
extern "C" void* Vec3_Assign_0057FF10(void* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, (a1 + 0xC), -0x8);
    AT(float, self, 0x8) = AT(float, (a1 + 0xC), -0x4);
    return a1 + 0xC;
}

// @fn 0x0060BEE0 void(s0,s1)
extern "C" void MatrixTranspose_0060BEE0(uint8_t* a1, uint8_t* a2)
{
    AT(float, a2, 0x0) = AT(float, a1, 0x0);
    AT(float, a2, 0x10) = AT(float, a1, 0x4);
    AT(float, a2, 0x20) = AT(float, a1, 0x8);
    AT(float, a2, 0x30) = AT(float, a1, 0xC);
    AT(float, a2, 0x4) = AT(float, a1, 0x10);
    AT(float, a2, 0x14) = AT(float, a1, 0x14);
    AT(float, a2, 0x24) = AT(float, a1, 0x18);
    AT(float, a2, 0x34) = AT(float, a1, 0x1C);
    AT(float, a2, 0x8) = AT(float, a1, 0x20);
    AT(float, a2, 0x18) = AT(float, a1, 0x24);
    AT(float, a2, 0x28) = AT(float, a1, 0x28);
    AT(float, a2, 0x38) = AT(float, a1, 0x2C);
    AT(float, a2, 0xC) = AT(float, a1, 0x30);
    AT(float, a2, 0x1C) = AT(float, a1, 0x34);
    AT(float, a2, 0x2C) = AT(float, a1, 0x38);
    AT(float, a2, 0x3C) = AT(float, a1, 0x3C);
}

// @fn 0x0060BF50 void(s0,s1)
extern "C" void MatrixCopy_0060BF50(uint8_t* a1, uint8_t* a2)
{
    AT(float, a2, 0x0) = AT(float, a1, 0x0);
    AT(float, a2, 0x4) = AT(float, a1, 0x4);
    AT(float, a2, 0x8) = AT(float, a1, 0x8);
    AT(float, a2, 0xC) = AT(float, a1, 0xC);
    AT(float, a2, 0x10) = AT(float, a1, 0x10);
    AT(float, a2, 0x14) = AT(float, a1, 0x14);
    AT(float, a2, 0x18) = AT(float, a1, 0x18);
    AT(float, a2, 0x1C) = AT(float, a1, 0x1C);
    AT(float, a2, 0x20) = AT(float, a1, 0x20);
    AT(float, a2, 0x24) = AT(float, a1, 0x24);
    AT(float, a2, 0x28) = AT(float, a1, 0x28);
    AT(float, a2, 0x2C) = AT(float, a1, 0x2C);
    AT(float, a2, 0x30) = AT(float, a1, 0x30);
    AT(float, a2, 0x34) = AT(float, a1, 0x34);
    AT(float, a2, 0x38) = AT(float, a1, 0x38);
    AT(float, a2, 0x3C) = AT(float, a1, 0x3C);
}

// @fn 0x0060DA30 st0(s0)
extern "C" float Vec3_LengthSquared_0060DA30(word_t a1)
{
    return Vec3_Dot_0060D8E0(a1, a1);
}

// @fn 0x00634800 void()
extern "C" void StaticInitZeroQuat_00634800()
{
    Quat_Set_0057F720(g_IdentityQuatX_0076CAA0, 0.0f, 0.0f, 0.0f, 0.0f);
}

// @fn 0x00634820 void()
extern "C" void StaticInitIdentityQuat_00634820()
{
    Quat_Set_0057F720(g_QuatIdentity_0076CAB0, 0.0f, 0.0f, 0.0f, 1.0f);
}

// @fn 0x00634850 eax()
extern "C" word_t Sub_00634850()
{
    word_t v1 = (word_t)atexit(Sub_00636A90);
    return v1;
}

// @fn 0x00634860 eax()
extern "C" word_t Sub_00634860()
{
    word_t v1 = (word_t)atexit(Sub_00636AA0);
    return v1;
}
