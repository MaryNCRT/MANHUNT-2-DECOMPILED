// Small straight-line functions of the saves code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/SaveSlots_t.h"

extern "C" {
word_t SetMessageScreen_00549490(word_t);
uint8_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_SetActive_00562680(void*, uint8_t);
uint8_t* ExecutionTutorial_t_GetInstance_00594D60();
void ExecutionTutorial_t_Start_00594730(void*, uint8_t);
void CLoadSave_Finish_0056CC20(void*);
void AllocSaveBuffer_0056E8D0();
void CLoadSave_Ctor_0056CBC0(void*);
void StaticDtorLoadSave_006369E0();
extern uint8_t g_0075CA04[];
extern uint8_t g_NewGameSaveStarted_0075F0F0[];
extern uint8_t g_LoadSave_007605F0[];
extern uint8_t g_SaveBuffer_0076BB6C[];
extern uint8_t g_0076BB70[];
extern uint8_t g_SaveCreateFailed_0076BB74[];
extern uint8_t g_SaveResult_0076BB78[];
}
// @abi 0x00549490 eax(s0)
// @abi 0x00562DF0 eax()
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x00594D60 eax()
// @abi 0x00594730 void(ecx,s0:b)
// @abi 0x0056CC20 eax(ecx)
// @abi 0x0056E8D0 void()
// @abi 0x0056CBC0 eax(ecx)
// @abi 0x006369E0 void()

// @fn 0x0056C490 eax(ecx)
extern "C" word_t CLoadSave_AreSlotsScanned_0056C490(CLoadSave* self)
{
    return AT(uint8_t, ((uint8_t*)self->slots), 0x4);
}

// @fn 0x0056C570 eax(s0,s1)
extern "C" word_t CLoadSave_ShowMessage_0056C570(word_t a1, word_t a2)
{
    return SetMessageScreen_00549490(a1);
}

// @fn 0x0056C660 eax(ecx,s0)
extern "C" word_t CLoadSave_GetSlotDifficulty_0056C660(CLoadSave* self, word_t a1)
{
    return AT(word_t, ((uint8_t*)(((a1 + (a1 * 2)) + 3) << 4) + ((word_t)self->slots)), 0x0);
}

// @fn 0x0056C680 eax(ecx,s0)
extern "C" word_t CLoadSave_GetSlotCurrentLevel_0056C680(CLoadSave* self, word_t a1)
{
    return AT(word_t, (((uint8_t*)self->slots) + ((a1 + (a1 * 2)) << 4)), 0xC);
}

// @fn 0x0056C6A0 eax(ecx,s0)
extern "C" word_t CLoadSave_GetSlotLastLevel_0056C6A0(CLoadSave* self, word_t a1)
{
    return AT(word_t, (((uint8_t*)self->slots) + ((a1 + (a1 * 2)) << 4)), 0x34);
}

// @fn 0x0056C8D0 void(ecx)
extern "C" void CLoadSave_BeginLoad_0056C8D0(CLoadSave* self)
{
    self->state = 12;
}

// @fn 0x0056CD80 void(ecx)
extern "C" void CLoadSave_AbandonSave_0056CD80(CLoadSave* self)
{
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), (uint8_t)0);
    ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t_GetInstance_00594D60(), (uint8_t)1);
    AT(uint8_t, g_0075CA04, 0) = 0;
    AT(uint8_t, g_NewGameSaveStarted_0075F0F0, 0) = 0;
    CLoadSave_Finish_0056CC20(self);
}

// @fn 0x0056E4F0 eax()
extern "C" word_t GetSaveSize_0056E4F0()
{
    return 0x1582FC;
}

// @fn 0x0056ECA0 eax(ecx)
extern "C" void* SaveSlots_t_Ctor_0056ECA0(SaveSlots_t* self)
{
    self->scanned = 0;
    AT(word_t, g_SaveBuffer_0076BB6C, 0) = 0;
    AT(word_t, g_0076BB70, 0) = 0;
    AT(word_t, g_SaveCreateFailed_0076BB74, 0) = 0;
    AT(word_t, g_SaveResult_0076BB78, 0) = 0;
    AllocSaveBuffer_0056E8D0();
    AT(word_t, g_SaveCreateFailed_0076BB74, 0) = 0;
    AT(word_t, self, 0x8) = 1;
    AT(word_t, self, 0x38) = 1;
    AT(word_t, self, 0x68) = 1;
    AT(word_t, self, 0x98) = 1;
    AT(word_t, self, 0xC8) = 1;
    AT(word_t, self, 0xF8) = 1;
    AT(word_t, self, 0x128) = 1;
    AT(word_t, self, 0x158) = 1;
    AT(word_t, g_SaveResult_0076BB78, 0) = 3;
    return self;
}

// @fn 0x00634610 eax()
extern "C" word_t StaticInitLoadSave_00634610()
{
    CLoadSave_Ctor_0056CBC0(g_LoadSave_007605F0);
    word_t v2 = (word_t)atexit(StaticDtorLoadSave_006369E0);
    return v2;
}
