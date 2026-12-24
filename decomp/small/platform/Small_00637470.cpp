// Small straight-line functions of the platform code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void Platform_Destructor_004DF780(void*);
extern uint8_t g_0079E70C[];
extern uint8_t g_0079E718[];
}
// @abi 0x004DF780 void(ecx)

// @fn 0x00637470 void()
extern "C" void StaticDtorPlatformA_00637470()
{
    Platform_Destructor_004DF780(g_0079E718);
}

// @fn 0x00637480 void()
extern "C" void StaticDtorPlatformB_00637480()
{
    Platform_Destructor_004DF780(g_0079E70C);
}
