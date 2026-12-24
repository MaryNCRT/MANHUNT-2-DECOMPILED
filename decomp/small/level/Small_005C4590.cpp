// Small straight-line functions of the level code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
uint8_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_SetActive_00562680(void*, uint8_t);
void CColourRamp_t_Restore_00606B60(word_t);
void SetPaused_005C3BD0(word_t);
void ClearKeyStates_004B0180();
void InputState_t_ClearSticks_0056F380(void*);
void String_t_Dtor_005FDB40(void*);
extern uint8_t g_MouseDelta_0076BE64[];
extern uint8_t g_0076BE68[];
extern uint8_t g_MouseButtons_0076BE6C[];
extern uint8_t g_InputState_0076BE7C[];
extern uint8_t g_LevelName_007895E4[];
extern uint8_t g_ExecutionRampTexture_00797718[];
}
// @abi 0x00562DF0 eax()
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x00606B60 eax(s0)
// @abi 0x005C3BD0 eax(s0)
// @abi 0x004B0180 void()
// @abi 0x0056F380 void(ecx)
// @abi 0x005FDB40 void(ecx)

// @fn 0x005C4590 void()
extern "C" void ClosePauseMenu_005C4590()
{
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), (uint8_t)0);
    CColourRamp_t_Restore_00606B60(3);
    SetPaused_005C3BD0(0);
    ClearKeyStates_004B0180();
    InputState_t_ClearSticks_0056F380(g_InputState_0076BE7C);
    AT(float, g_0076BE68, 0) = 0.0f;
    AT(word_t, g_MouseButtons_0076BE6C, 0) = 0;
    AT(float, g_MouseDelta_0076BE64, 0) = 0.0f;
}

// @fn 0x00636640 void()
extern "C" void Sub_00636640() {}

// @fn 0x00636E30 void()
extern "C" void StaticDtorCurrentLevelName_00636E30()
{
    String_t_Dtor_005FDB40(g_LevelName_007895E4);
}

// @fn 0x00636E50 void()
extern "C" void Sub_00636E50() {}

// @fn 0x00636F80 void()
extern "C" void Sub_00636F80() {}

// @fn 0x006372B0 void()
extern "C" void StaticDtorBookendExecutionAnim_006372B0()
{
    String_t_Dtor_005FDB40(g_ExecutionRampTexture_00797718);
}

// @fn 0x006372C0 void()
extern "C" void Sub_006372C0() {}

// @fn 0x00637330 void()
extern "C" void StaticDtorBookendExecutionVectors_00637330() {}
