// Small straight-line functions of the lib_other code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"

extern "C" {
void CD3D10Enumeration_t_ResetPossibleDepthStencilFormats_007A8790(void*);
word_t FaceAnim_t_GetPed_005F8500(void*);
extern uint8_t g_006DA3D0[];
extern uint8_t g_006DA3D4[];
extern uint8_t g_006DA3D8[];
extern uint8_t g_006DB3D8[];
}
// @abi 0x007A8790 void(ecx)
// @abi 0x005F8500 eax(ecx)

// @fn 0x0040E680 eax(ecx)
extern "C" void* CD3D9Enumeration_t_GetAdapterInfoList_0040E680(CD3D9Enumeration_t* self)
{
    return (uint8_t*)self + 0x58;
}

// @fn 0x0040E840 void(ecx,s0:b,s1:b,s2:b,s3:b)
extern "C" void CD3D9Enumeration_t_SetPossibleVertexProcessingList_0040E840(CD3D9Enumeration_t* self, uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4)
{
    *(uint8_t*)&self->SoftwareVP = (uint8_t)((uint8_t)a1);
    *(uint8_t*)&self->HardwareVP = (uint8_t)((uint8_t)a2);
    *(uint8_t*)&self->PureHardwareVP = (uint8_t)((uint8_t)a3);
    *(uint8_t*)&self->MixedVP = (uint8_t)((uint8_t)a4);
}

// @fn 0x0040EA20 eax(ecx)
extern "C" void* CD3D10Enumeration_t_GetAdapterInfoList_0040EA20(CD3D10Enumeration_t* self)
{
    return (uint8_t*)self + 0x38;
}

// @fn 0x004112C0 eax(ecx)
extern "C" void* CD3D10Enumeration_t_CD3D10Enumeration_t_004112C0(CD3D10Enumeration_t* self)
{
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    self->MaxWidth = -1;
    self->MaxHeight = -1;
    self->RefreshMax = -1;
    *(uint8_t*)&self->HasEnumerated = (uint8_t)0;
    self->IsDeviceAcceptableFunc = nullptr;
    self->IsDeviceAcceptableUserContext = nullptr;
    self->MinWidth = 0x280;
    self->MinHeight = 0x1E0;
    *(uint8_t*)&self->EnumerateAllAdapterFormats = (uint8_t)0;
    self->RefreshMin = 0;
    CD3D10Enumeration_t_ResetPossibleDepthStencilFormats_007A8790(self);
    return self;
}

// @fn 0x004BDE80 eax(s0)
extern "C" word_t ReturnZero_004BDE80(word_t a1)
{
    return 0;
}

// @fn 0x004C67E0 eax(ecx)
extern "C" word_t GetFirstField_004C67E0(void* self)
{
    uint8_t* v1 = AT(uint8_t*, self, 0x48);
    return FaceAnim_t_GetPed_005F8500(v1);
}

// @fn 0x005C96D0 eax(ecx)
extern "C" void* VectorConstruct_005C96D0(void* self)
{
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    return self;
}

// @fn 0x00612260 eax(s0,s1,s2,s3)
extern "C" word_t inflate_trees_fixed_00612260(uint8_t* a1, uint8_t* a2, uint8_t* a3, uint8_t* a4)
{
    AT(word_t, a1, 0x0) = AT(word_t, g_006DA3D0, 0);
    AT(word_t, a2, 0x0) = AT(word_t, g_006DA3D4, 0);
    AT(uint8_t*, a3, 0x0) = g_006DA3D8;
    AT(uint8_t*, a4, 0x0) = g_006DB3D8;
    return 0;
}

// @fn 0x00613B10 void(s0,s1)
extern "C" void zcfree_00613B10(word_t a1, word_t a2)
{
    free((uint8_t*)a2);
}

// @fn 0x00635720 void()
extern "C" void Sub_00635720() {}
