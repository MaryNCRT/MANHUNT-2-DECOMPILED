// Small straight-line functions of the entity code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/neo_CHelicopter.h"

extern "C" {
void HeliSearchlight_t_SetTargetPosition_00537260(void*, word_t, uint8_t);
void CTypeData_Destructor_004F28C0(void*);
void PtrList_t_Clear_00605A80(void*);
extern uint8_t g_00759178[];
extern uint8_t g_0077B4E0[];
extern uint8_t g_0077B65C[];
}
// @abi 0x00537260 void(ecx,s0,s1:b)
// @abi 0x004F28C0 void(ecx)
// @abi 0x00605A80 void(ecx)

// @fn 0x00537880 void(ecx,s0)
extern "C" void CHelicopter_SetSearchlightLookAt_00537880(neo_CHelicopter* self, word_t a1)
{
    HeliSearchlight_t_SetTargetPosition_00537260(((uint8_t*)self + 0x1C4), a1, (uint8_t)1);
}

// @fn 0x00635F50 void()
extern "C" void StaticDtorTypeData_759178_00635F50()
{
    CTypeData_Destructor_004F28C0(g_00759178);
}

// @fn 0x00636CC0 void()
extern "C" void StaticDtorTypeData_77B4E0_00636CC0()
{
    CTypeData_Destructor_004F28C0(g_0077B4E0);
}

// @fn 0x00636CD0 void()
extern "C" void Sub_00636CD0()
{
    PtrList_t_Clear_00605A80(g_0077B65C);
}
