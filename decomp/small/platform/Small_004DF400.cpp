// Small straight-line functions of the platform code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CPCPlatform.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/Platform.h"
#include "mh2/classes/Timer_t.h"

extern "C" {
void RenderFrame_004B03C0();
void EnsureTimerCalibrated_005FE2E0();
void Timer_t_Start_005FE3A0(void*);
void Timer_t_GetElapsedTicks_005FE070(void*);
uint8_t* ShaderManager_t_GetInstance_0060D7D0();
uint8_t ShaderManager_t_OnLostDevice_0060D4C0(void*);
uint8_t CVideo_t_ReleaseBackBuffers_00606DA0();
uint8_t* CharDamage_t_GetInstance_005B8D00();
uint8_t CharDamage_t_ReleaseSurfaces_005B8CB0(void*);
uint8_t* EntityShadowManager_GetInstance_00403076();
uint8_t EntityShadowManager_DestroyTextures_005BE530(void*);
uint8_t CColourRamp_t_ReleaseRampTextures_00605C50();
void ShiftPadHistory_0056E440();
void GameApp_Update_004DF4D0();
word_t GameApp_Render_004DF570(void*);
void CPeripherals_Ctor_0056E1F0(void*);
void StaticDtorPeripherals_006369F0();
extern uint8_t g_0065B7D8[];
extern uint8_t vt_Platform_0065B7F8[];
extern uint8_t vt_CPCPlatform_0065B824[];
extern uint8_t g_0066ECA4[];
extern uint8_t g_Timer_007064E8[];
extern uint8_t g_007064EC[];
extern uint8_t g_0076B34C[];
extern uint8_t g_CalibrationTick_00797F78[];
extern uint8_t g_00797F7C[];
extern uint8_t g_ScreenWidth_0079BF3C[];
extern uint8_t g_ScreenHeight_0079BF40[];
extern uint8_t g_BinkSurfaceTypes_0079E5BC[];
extern uint8_t g_0079E5C0[];
extern uint8_t g_0079E5C4[];
extern uint8_t g_0079E5C8[];
extern uint8_t g_0079E5CC[];
extern uint8_t g_0079E5D0[];
extern uint8_t g_0079E5D4[];
extern uint8_t g_0079E5D8[];
extern uint8_t g_0079E5DC[];
extern uint8_t g_0079E5E0[];
extern uint8_t g_GameApp_0079E700[];
}
// @abi 0x004B03C0 eax()
// @abi 0x005FE2E0 eax()
// @abi 0x005FE3A0 void(ecx)
// @abi 0x005FE070 edxeax(ecx)
// @abi 0x0060D7D0 eax()
// @abi 0x0060D4C0 al(ecx)
// @abi 0x00606DA0 al()
// @abi 0x005B8D00 eax()
// @abi 0x005B8CB0 al(ecx)
// @abi 0x00403076 eax()
// @abi 0x005BE530 al(ecx)
// @abi 0x00605C50 al()
// @abi 0x0056E440 void()
// @abi 0x004DF4D0 eax()
// @abi 0x004DF570 eax(ecx)
// @abi 0x0056E1F0 eax(ecx)
// @abi 0x006369F0 void()

// @fn 0x004DF400 eax(ecx,s0,s1)
extern "C" void* GameApp_Constructor_004DF400(GameApp* self, word_t a1, word_t a2)
{
    self->width = a1;
    self->title = (char*)g_0065B7D8;
    self->height = a2;
    self->platform = nullptr;
    self->app = nullptr;
    *(uint8_t*)&self->initialised = (uint8_t)0;
    AT(word_t, self, 0x20) = 0;
    return self;
}

// @fn 0x004DF5A0 eax()
extern "C" word_t GameApp_PostRender_004DF5A0()
{
    RenderFrame_004B03C0();
    return 1;
}

// @fn 0x004DF760 eax(ecx)
extern "C" void* CPCPlatform_Constructor_004DF760(CPCPlatform* self)
{
    self->vtable = (void**)vt_CPCPlatform_0065B824;
    EnsureTimerCalibrated_005FE2E0();
    Timer_t_Start_005FE3A0(g_Timer_007064E8);
    return self;
}

// @fn 0x004DF780 void(ecx)
extern "C" void Platform_Destructor_004DF780(Platform* self)
{
    self->vtable = (void**)vt_Platform_0065B7F8;
}

// @fn 0x004DF7B0 void()
extern "C" void CPCPlatform_SyncTime_004DF7B0()
{
    word_t v2 = AT(word_t, g_00797F7C, 0);
    AT(word_t, g_Timer_007064E8, 0) = AT(word_t, g_CalibrationTick_00797F78, 0);
    AT(word_t, g_007064EC, 0) = v2;
}

// @fn 0x004DF7D0 eax()
extern "C" word_t CPCPlatform_UpdateScreenSize_004DF7D0()
{
    AT(word_t, AT(uint8_t*, g_GameApp_0079E700, 0), 0x4) = AT(word_t, g_ScreenWidth_0079BF3C, 0);
    AT(word_t, AT(uint8_t*, g_GameApp_0079E700, 0), 0x8) = AT(word_t, g_ScreenHeight_0079BF40, 0);
    return 1;
}

// @fn 0x004DF820 void()
extern "C" void CPCPlatform_ResetTime_004DF820()
{
    Timer_t_GetElapsedTicks_005FE070(g_Timer_007064E8);
    word_t v3 = AT(word_t, g_00797F7C, 0);
    AT(word_t, g_Timer_007064E8, 0) = AT(word_t, g_CalibrationTick_00797F78, 0);
    AT(word_t, g_007064EC, 0) = v3;
}

// @fn 0x005FE3B0 eax(ecx)
extern "C" void* Timer_t_Timer_t_005FE3B0(Timer_t* self)
{
    self->startLow = -1;
    self->startHigh = -1;
    EnsureTimerCalibrated_005FE2E0();
    return self;
}

// @fn 0x00613B20 st0()
extern "C" float Movie_GetVolume_00613B20()
{
    return AT(float, g_0066ECA4, 0);
}

// @fn 0x00613B30 void()
extern "C" void Movie_InitBinkSurfaceMap_00613B30()
{
    AT(word_t, g_0079E5DC, 0) = 1;
    AT(word_t, g_0079E5E0, 0) = 2;
    AT(word_t, g_BinkSurfaceTypes_0079E5BC, 0) = 3;
    AT(word_t, g_0079E5D4, 0) = 4;
    AT(word_t, g_0079E5C0, 0) = 5;
    AT(word_t, g_0079E5D8, 0) = 6;
    AT(word_t, g_0079E5C4, 0) = 9;
    AT(word_t, g_0079E5C8, 0) = 10;
    AT(word_t, g_0079E5CC, 0) = 8;
    AT(word_t, g_0079E5D0, 0) = 7;
}

// @fn 0x00615250 al(s0,s1)
extern "C" uint8_t ModifyDeviceSettings_00615250(word_t a1, word_t a2)
{
    return 1;
}

// @fn 0x00615260 eax(s0,s1,s2)
extern "C" word_t OnD3D9CreateDevice_00615260(word_t a1, word_t a2, word_t a3)
{
    return 0;
}

// @fn 0x006152B0 al(s0)
extern "C" uint8_t OnD3D9LostDevice_006152B0(word_t a1)
{
    ShaderManager_t_OnLostDevice_0060D4C0(ShaderManager_t_GetInstance_0060D7D0());
    CVideo_t_ReleaseBackBuffers_00606DA0();
    CharDamage_t_ReleaseSurfaces_005B8CB0(CharDamage_t_GetInstance_005B8D00());
    EntityShadowManager_DestroyTextures_005BE530(EntityShadowManager_GetInstance_00403076());
    return CColourRamp_t_ReleaseRampTextures_00605C50();
}

// @fn 0x006152F0 al(s0)
extern "C" uint8_t OnD3D9DestroyDevice_006152F0(word_t a1)
{
    ShaderManager_t_OnLostDevice_0060D4C0(ShaderManager_t_GetInstance_0060D7D0());
    CVideo_t_ReleaseBackBuffers_00606DA0();
    CharDamage_t_ReleaseSurfaces_005B8CB0(CharDamage_t_GetInstance_005B8D00());
    EntityShadowManager_DestroyTextures_005BE530(EntityShadowManager_GetInstance_00403076());
    return CColourRamp_t_ReleaseRampTextures_00605C50();
}

// @fn 0x00615330 eax(s0,s1,s2,s3)
extern "C" word_t OnFrameMove_00615330(word_t a1, word_t a2, word_t a3, word_t a4)
{
    ShiftPadHistory_0056E440();
    GameApp_Update_004DF4D0();
    uint8_t* v4 = AT(uint8_t*, g_GameApp_0079E700, 0);
    return GameApp_Render_004DF570(v4);
}

// @fn 0x00615410 eax(s0,s1,s2,s3,s4,s5)
extern "C" word_t MsgProc_00615410(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    return 0;
}

// @fn 0x00634630 eax()
extern "C" word_t StaticInitPeripherals_00634630()
{
    CPeripherals_Ctor_0056E1F0(g_0076B34C);
    word_t v2 = (word_t)atexit(StaticDtorPeripherals_006369F0);
    return v2;
}

// @fn 0x00635CD0 void()
extern "C" void Sub_00635CD0() {}
