// Small straight-line functions of the input code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/InputState_t.h"

extern "C" {
}


// @fn 0x0056F380 void(ecx)
extern "C" void InputState_t_ClearSticks_0056F380(InputState_t* self)
{
    self->moveY = 0.0f;
    self->moveX = 0.0f;
    self->lookY = 0.0f;
    self->lookX = 0.0f;
}

// @fn 0x00636A20 void()
extern "C" void StaticDtorInputState_00636A20() {}

// @fn 0x00636A30 void()
extern "C" void Sub_00636A30() {}

// @fn 0x00636A40 void()
extern "C" void Sub_00636A40() {}

// @fn 0x00636A50 void()
extern "C" void StaticDtorKeyBindings_00636A50() {}

// @fn 0x00636A60 void()
extern "C" void Sub_00636A60() {}
