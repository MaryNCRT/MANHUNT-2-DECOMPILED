// Small straight-line functions of the script code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void CPtrArray_t_Clear_005DFD40(void*);
extern uint8_t g_ScriptPrograms_0078D6E4[];
extern uint8_t g_PendingScriptManagers_0078FB2C[];
extern uint8_t g_ScriptManagers_0078FB3C[];
}
// @abi 0x005DFD40 void(ecx)

// @fn 0x00637080 void()
extern "C" void Sub_00637080() {}

// @fn 0x00637090 void()
extern "C" void Sub_00637090() {}

// @fn 0x006370A0 void()
extern "C" void StaticDtorScriptList_006370A0()
{
    CPtrArray_t_Clear_005DFD40(g_ScriptPrograms_0078D6E4);
}

// @fn 0x006370C0 void()
extern "C" void StaticDtorScriptManagerList_006370C0()
{
    CPtrArray_t_Clear_005DFD40(g_ScriptManagers_0078FB3C);
}

// @fn 0x006370D0 void()
extern "C" void StaticDtorPendingScriptManagerList_006370D0()
{
    CPtrArray_t_Clear_005DFD40(g_PendingScriptManagers_0078FB2C);
}

// @fn 0x006370E0 void()
extern "C" void Sub_006370E0() {}

// @fn 0x006370F0 void()
extern "C" void Sub_006370F0() {}

// @fn 0x00637100 void()
extern "C" void Sub_00637100() {}

// @fn 0x00637110 void()
extern "C" void Sub_00637110() {}

// @fn 0x00637140 void()
extern "C" void Sub_00637140() {}
