// Small straight-line functions of the gamestate code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/FlagSet20_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/ShuffleCounter_t.h"

extern "C" {
void CMhGlobalData_ChangeLanguage_0056BEA0(void*, word_t, word_t);
void CMhGlobalData_SetLanguage_0056BB70(void*, word_t, word_t);
void ShuffleCounter_t_Restart_005B3350(void*);
void RandomiseThresholds_005B3370();
void ShuffleCounter_t_Ctor_005B3090(void*);
void ShuffleCounter_t_Increment_005B3600(void*);
void OnExecution_005B37D0();
void CMhGlobalData_Ctor_0056BB00(void*);
void StaticDtorMhGlobalData_006369D0();
void Sub_00636CA0();
extern uint8_t g_CanSave_0075F758[];
extern uint8_t g_GlobalData_007604AC[];
extern uint8_t g_SaveProfile_007604B0[];
extern uint8_t g_007604EC[];
extern uint8_t g_007605D8[];
extern uint8_t g_Language_007605DC[];
extern uint8_t g_SubtitlesEnabled_007605E4[];
extern uint8_t g_SfxVolume_007605E8[];
extern uint8_t g_007605EC[];
extern uint8_t g_ExecutionTimeValid_0076E5B2[];
extern uint8_t g_0077B3F0[];
extern uint8_t g_0077B3F4[];
extern uint8_t g_LastTime_0077B3F8[];
extern uint8_t g_0077B3FC[];
extern uint8_t g_0077B418[];
extern uint8_t g_0077B428[];
extern uint8_t g_0077B42C[];
extern uint8_t g_KillCounter_0077B434[];
extern uint8_t g_0077B444[];
extern uint8_t g_0077B448[];
extern uint8_t g_EnvironmentExecutionCounter_0077B450[];
extern uint8_t g_0077B460[];
extern uint8_t g_0077B464[];
extern uint8_t g_EventCounter_0077B46C[];
extern uint8_t g_0077B47C[];
extern uint8_t g_0077B480[];
extern uint8_t g_TimeCounter_0077B488[];
extern uint8_t g_0077B498[];
extern uint8_t g_0077B49C[];
extern uint8_t g_ExecutionCounter_0077B4A4[];
extern uint8_t g_0077B4B4[];
extern uint8_t g_0077B4B8[];
extern uint8_t g_ViolenceCounter_0077B4C0[];
extern uint8_t g_0077B4D0[];
extern uint8_t g_0077B4D4[];
}
// @abi 0x0056BEA0 eax(ecx,s0,s1)
// @abi 0x0056BB70 eax(ecx,s0,s1)
// @abi 0x005B3350 void(ecx)
// @abi 0x005B3370 eax()
// @abi 0x005B3090 void(ecx)
// @abi 0x005B3600 eax(ecx)
// @abi 0x005B37D0 void()
// @abi 0x0056BB00 eax(ecx)
// @abi 0x006369D0 void()
// @abi 0x00636CA0 void()

// @fn 0x00547CC0 eax()
extern "C" word_t SaveProfile_t_GetDifficulty_00547CC0()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0x100);
}

// @fn 0x00547CD0 void(s0)
extern "C" void SaveProfile_t_SetDifficulty_00547CD0(word_t a1)
{
    AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0x100) = a1;
}

// @fn 0x00547CF0 eax()
extern "C" word_t SaveProfile_t_GetControllerSetup_00547CF0()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xD4);
}

// @fn 0x00547D00 eax()
extern "C" word_t SaveProfile_t_GetInvertLook_00547D00()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xD8);
}

// @fn 0x00547D10 eax()
extern "C" word_t GetInvertAim_00547D10()
{
    return AT(word_t, g_007605D8, 0);
}

// @fn 0x00547D20 eax()
extern "C" word_t SaveProfile_t_GetAimSensitivity_00547D20()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xDC);
}

// @fn 0x00547D30 eax()
extern "C" word_t SaveProfile_t_GetLookX_00547D30()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xE4);
}

// @fn 0x00547D40 eax()
extern "C" word_t SaveProfile_t_GetLookY_00547D40()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xE8);
}

// @fn 0x00547D50 eax()
extern "C" word_t SaveProfile_t_GetTargetX_00547D50()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xF4);
}

// @fn 0x00547D60 eax()
extern "C" word_t SaveProfile_t_GetTargetY_00547D60()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xF8);
}

// @fn 0x00547D70 eax()
extern "C" word_t GetSubtitles_00547D70()
{
    return AT(word_t, g_SubtitlesEnabled_007605E4, 0);
}

// @fn 0x00547D80 void(s0)
extern "C" void SetSubtitles_00547D80(word_t a1)
{
    AT(word_t, g_SubtitlesEnabled_007605E4, 0) = a1;
}

// @fn 0x00547D90 eax()
extern "C" word_t GetSfxVolume_00547D90()
{
    return AT(word_t, g_SfxVolume_007605E8, 0);
}

// @fn 0x00547DA0 eax()
extern "C" word_t GetMusicVolume_00547DA0()
{
    return AT(word_t, g_007605EC, 0);
}

// @fn 0x00547DB0 eax()
extern "C" word_t SaveProfile_t_GetSoundType_00547DB0()
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xB4);
}

// @fn 0x00547DC0 eax()
extern "C" word_t Sub_00547DC0()
{
    return AT(word_t, g_007604EC, 0) == 1;
}

// @fn 0x0056A350 eax(s0)
extern "C" word_t GetLevelStars_0056A350(word_t a1)
{
    return AT(word_t, ((uint8_t*)(a1 * 0x158) + AT(word_t, g_SaveProfile_007604B0, 0)), 0x108);
}

// @fn 0x0056A4A0 al(s0)
extern "C" uint8_t IsLevelCompleted_0056A4A0(word_t a1)
{
    return AT(uint8_t, ((uint8_t*)(a1 * 0x158) + AT(word_t, g_SaveProfile_007604B0, 0)), 0x104);
}

// @fn 0x0056A590 eax(s0)
extern "C" word_t IsCurrentLevel_0056A590(word_t a1)
{
    return AT(word_t, AT(uint8_t*, g_SaveProfile_007604B0, 0), 0xA4) == a1;
}

// @fn 0x0056A830 void()
extern "C" void SetCanSave_0056A830()
{
    AT(uint8_t, g_CanSave_0075F758, 0) = 1;
}

// @fn 0x0056BE90 void(ecx)
extern "C" void SetFlag_0056BE90(void* self)
{
    AT(word_t, self, 0x0) = 1;
}

// @fn 0x0056BEC0 void(ecx)
extern "C" void CMhGlobalData_ApplySettingsLanguage_0056BEC0(CMhGlobalData* self)
{
    word_t v1 = AT(word_t, g_Language_007605DC, 0);
    CMhGlobalData_ChangeLanguage_0056BEA0(self, v1, 0);
    CMhGlobalData_SetLanguage_0056BB70(self, v1, 0);
}

// @fn 0x0056C0A0 void(ecx,s0)
extern "C" void Settings_t_SetLanguage_0056C0A0(Settings_t* self, word_t a1)
{
    self->language = a1;
    CMhGlobalData_SetLanguage_0056BB70(g_GlobalData_007604AC, a1, 1);
}

// @fn 0x00599F10 void()
extern "C" void Sub_00599F10()
{
    AT(uint8_t, g_ExecutionTimeValid_0076E5B2, 0) = 0;
}

// @fn 0x005B3120 void()
extern "C" void SaveCounts_005B3120()
{
    word_t v1 = AT(word_t, g_0077B4B4, 0);
    word_t v2 = AT(word_t, g_0077B460, 0);
    word_t v3 = AT(word_t, g_0077B444, 0);
    AT(word_t, g_0077B3F4, 0) = (AT(word_t, g_0077B3F4, 0) + 1);
    AT(word_t, g_0077B4B8, 0) = v1;
    word_t v5 = AT(word_t, g_0077B4D0, 0);
    AT(word_t, g_0077B464, 0) = v2;
    word_t v6 = AT(word_t, g_0077B428, 0);
    AT(word_t, g_0077B448, 0) = v3;
    word_t v7 = AT(word_t, g_0077B498, 0);
    AT(word_t, g_0077B4D4, 0) = v5;
    word_t v8 = AT(word_t, g_0077B47C, 0);
    AT(word_t, g_0077B42C, 0) = v6;
    AT(word_t, g_0077B49C, 0) = v7;
    AT(word_t, g_0077B480, 0) = v8;
}

// @fn 0x005B35E0 void(ecx,s0,s1)
extern "C" void ShuffleCounter_t_SetRange_005B35E0(ShuffleCounter_t* self, word_t a1, word_t a2)
{
    self->min = a1;
    self->max = a2;
    ShuffleCounter_t_Restart_005B3350(self);
}

// @fn 0x005B3680 void()
extern "C" void StartLevel_005B3680()
{
    AT(word_t, g_0077B3F0, 0) = (AT(word_t, g_0077B3F0, 0) + 1);
    ShuffleCounter_t_Restart_005B3350(g_ExecutionCounter_0077B4A4);
    ShuffleCounter_t_Restart_005B3350(g_EnvironmentExecutionCounter_0077B450);
    ShuffleCounter_t_Restart_005B3350(g_KillCounter_0077B434);
    ShuffleCounter_t_Restart_005B3350(g_ViolenceCounter_0077B4C0);
    ShuffleCounter_t_Restart_005B3350(g_0077B418);
    ShuffleCounter_t_Restart_005B3350(g_TimeCounter_0077B488);
    ShuffleCounter_t_Restart_005B3350(g_EventCounter_0077B46C);
    AT(float, g_LastTime_0077B3F8, 0) = 0.0f;
    AT(float, g_0077B3FC, 0) = 0.0f;
    RandomiseThresholds_005B3370();
}

// @fn 0x005B36E0 void()
extern "C" void ResetAll_005B36E0()
{
    AT(word_t, g_0077B3F0, 0) = 0;
    AT(word_t, g_0077B3F4, 0) = 0;
    ShuffleCounter_t_Ctor_005B3090(g_ExecutionCounter_0077B4A4);
    ShuffleCounter_t_Ctor_005B3090(g_EnvironmentExecutionCounter_0077B450);
    ShuffleCounter_t_Ctor_005B3090(g_KillCounter_0077B434);
    ShuffleCounter_t_Ctor_005B3090(g_ViolenceCounter_0077B4C0);
    ShuffleCounter_t_Ctor_005B3090(g_0077B418);
    ShuffleCounter_t_Ctor_005B3090(g_TimeCounter_0077B488);
    ShuffleCounter_t_Ctor_005B3090(g_EventCounter_0077B46C);
    AT(float, g_LastTime_0077B3F8, 0) = 0.0f;
    AT(float, g_0077B3FC, 0) = 0.0f;
    RandomiseThresholds_005B3370();
}

// @fn 0x005B3810 void()
extern "C" void Sub_005B3810()
{
    ShuffleCounter_t_Increment_005B3600(g_EnvironmentExecutionCounter_0077B450);
    OnExecution_005B37D0();
}

// @fn 0x005D1060 void(ecx)
extern "C" void FlagSet20_t_Clear_005D1060(FlagSet20_t* self)
{
    AT(word_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    AT(word_t, self, 0x2C) = 0;
    AT(word_t, self, 0x30) = 0;
    AT(word_t, self, 0x34) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    AT(word_t, self, 0x4C) = 0;
}

// @fn 0x006345F0 eax()
extern "C" word_t StaticInitMhGlobalData_006345F0()
{
    CMhGlobalData_Ctor_0056BB00(g_GlobalData_007604AC);
    word_t v2 = (word_t)atexit(StaticDtorMhGlobalData_006369D0);
    return v2;
}

// @fn 0x00634B40 eax()
extern "C" word_t Sub_00634B40()
{
    word_t v1 = (word_t)atexit(Sub_00636CA0);
    return v1;
}
