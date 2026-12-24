// Small straight-line functions of the saves code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CLoadSave.h"

extern "C" {
void CLoadSave_ShowMessage_0056C570(word_t, word_t);
void Camera_t_EndScene_005B7700();
extern uint8_t vt_CLoadSave_006673C0[];
extern uint8_t g_FrontendCamera_0075B6F0[];
extern uint8_t g_LoadSave_007605F0[];
}
// @abi 0x0056C570 eax(s0,s1)
// @abi 0x005B7700 void()

// @fn 0x0056C930 void()
extern "C" void CLoadSave_ShowCheckingMessage_0056C930()
{
    CLoadSave_ShowMessage_0056C570(9, 1);
}

// @fn 0x0056CA50 void(ecx)
extern "C" void CLoadSave_HandleDeviceMissing_0056CA50(CLoadSave* self)
{
    CLoadSave_ShowMessage_0056C570(9, 1);
    self->state = 4;
}

// @fn 0x0056CAD0 void(ecx)
extern "C" void CLoadSave_BeginSave_0056CAD0(CLoadSave* self)
{
    CLoadSave_ShowMessage_0056C570(26, 1);
    Camera_t_EndScene_005B7700();
    self->state = 15;
}

// @fn 0x006369E0 void()
extern "C" void StaticDtorLoadSave_006369E0()
{
    AT(uint8_t*, g_LoadSave_007605F0, 0) = vt_CLoadSave_006673C0;
}
