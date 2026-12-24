// Small straight-line functions of the gamestate code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void SaveProfile_t_SetDifficulty_00547CD0(word_t);
extern uint8_t vt_CMhGlobalData_00667378[];
extern uint8_t g_0075C878[];
extern uint8_t g_GlobalData_007604AC[];
}
// @abi 0x00547CD0 void(s0)

// @fn 0x005490F0 void()
extern "C" void CommitDifficulty_005490F0()
{
    SaveProfile_t_SetDifficulty_00547CD0(AT(word_t, g_0075C878, 0));
}

// @fn 0x006369D0 void()
extern "C" void StaticDtorMhGlobalData_006369D0()
{
    AT(uint8_t*, g_GlobalData_007604AC, 0) = vt_CMhGlobalData_00667378;
}

// @fn 0x00636CA0 void()
extern "C" void Sub_00636CA0() {}
