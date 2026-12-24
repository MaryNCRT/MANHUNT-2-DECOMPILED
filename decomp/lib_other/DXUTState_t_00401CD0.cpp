// Locked accessors of DXUTState_t, the state of Microsoft's DXUT framework (window, device, timing).
// Each one holds the DXUT critical section while it touches its field, if thread safety is on.
#include "mh2/types.h"
#include "mh2/classes/DXUTState_t.h"

extern "C" bool g_DXUTThreadSafe_00685000;
extern "C" uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION

extern "C" void imp_EnterCriticalSection(void* section);
extern "C" void imp_LeaveCriticalSection(void* section);

// Windows FILTERKEYS.
struct DXUTFilterKeys {
    uint32_t size;
    uint32_t flags;
    uint32_t waitMs;
    uint32_t delayMs;
    uint32_t repeatMs;
    uint32_t bounceMs;
};
static_assert(sizeof(DXUTFilterKeys) == sizeof(DXUTState_t::StartupFilterKeys), "FILTERKEYS size");

// Holds the DXUT lock for the rest of the scope. The flag is tested again on the way out.
struct DXUTLock {
    DXUTLock()
    {
        if (g_DXUTThreadSafe_00685000) {
            imp_EnterCriticalSection(g_DXUTCriticalSection_006DDBA0);
        }
    }
    ~DXUTLock()
    {
        if (g_DXUTThreadSafe_00685000) {
            imp_LeaveCriticalSection(g_DXUTCriticalSection_006DDBA0);
        }
    }
};

// Remembers the application instance the window is created with.
// @fn 0x00401CD0 void(ecx,s0)
extern "C" void DXUTState_t_SetHInstance_00401CD0(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->HInstance = value;
}

// Sets when the frame statistics were last refreshed, in seconds.
// @fn 0x00401D10 void(ecx,s0:2)
extern "C" void DXUTState_t_SetLastStatsUpdateTime_00401D10(DXUTState_t* self, double value)
{
    DXUTLock lock;
    __builtin_memcpy(self->LastStatsUpdateTime, &value, sizeof(value));
}

// Sets how many frames were drawn since the last statistics refresh.
// @fn 0x00401D50 void(ecx,s0)
extern "C" void DXUTState_t_SetLastStatsUpdateFrames_00401D50(DXUTState_t* self, uint32_t value)
{
    DXUTLock lock;
    self->LastStatsUpdateFrames = value;
}

// Sets the measured frames per second.
// @fn 0x00401D90 void(ecx,s0)
extern "C" void DXUTState_t_SetFPS_00401D90(DXUTState_t* self, float value)
{
    DXUTLock lock;
    self->FPS = value;
}

// Sets the number of the current frame.
// @fn 0x00401DD0 void(ecx,s0)
extern "C" void DXUTState_t_SetCurrentFrameNumber_00401DD0(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->CurrentFrameNumber = value;
}

// Returns the number of the current frame.
// @fn 0x004C9650 eax(ecx)
extern "C" int32_t DXUTState_t_GetCurrentFrameNumber_004C9650(DXUTState_t* self)
{
    DXUTLock lock;
    return self->CurrentFrameNumber;
}

// Remembers the low-level keyboard hook (HHOOK) that blocks shortcut keys.
// @fn 0x00401E50 void(ecx,s0)
extern "C" void DXUTState_t_SetKeyboardHook_00401E50(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->KeyboardHook = value;
}

// Returns the low-level keyboard hook (HHOOK), needed to pass keys on.
// @fn 0x007A5890 eax(ecx)
extern "C" void* DXUTState_t_GetKeyboardHook_007A5890(DXUTState_t* self)
{
    DXUTLock lock;
    return self->KeyboardHook;
}

// Are the Windows shortcut keys allowed in full screen?
// @fn 0x007A58F0 al(ecx)
extern "C" bool DXUTState_t_GetAllowShortcutKeysWhenFullscreen_007A58F0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->AllowShortcutKeysWhenFullscreen;
}

// Are the Windows shortcut keys allowed in a window?
// @fn 0x004BFF30 al(ecx)
extern "C" bool DXUTState_t_GetAllowShortcutKeysWhenWindowed_004BFF30(DXUTState_t* self)
{
    DXUTLock lock;
    return self->AllowShortcutKeysWhenWindowed;
}

// Are the Windows shortcut keys allowed right now?
// @fn 0x007A5950 al(ecx)
extern "C" bool DXUTState_t_GetAllowShortcutKeys_007A5950(DXUTState_t* self)
{
    DXUTLock lock;
    return self->AllowShortcutKeys;
}

// Saves the user's FilterKeys accessibility settings, to restore them later.
// @fn 0x007A59B0 void(ecx,s0:6)
extern "C" void DXUTState_t_SetStartupFilterKeys_007A59B0(DXUTState_t* self, DXUTFilterKeys keys)
{
    DXUTLock lock;
    __builtin_memcpy(self->StartupFilterKeys, &keys, sizeof(keys));
}

// Copies the saved FilterKeys settings to the caller's struct and returns it.
// @fn 0x007A5A40 eax(ecx,s0)
extern "C" DXUTFilterKeys* DXUTState_t_GetStartupFilterKeys_007A5A40(DXUTState_t* self, DXUTFilterKeys* out)
{
    DXUTLock lock;
    __builtin_memcpy(out, self->StartupFilterKeys, sizeof(*out));
    return out;
}

// Does DXUT close the window on Escape?
// @fn 0x007A5AD0 al(ecx)
extern "C" bool DXUTState_t_GetHandleEscape_007A5AD0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->HandleEscape;
}

// Does DXUT toggle full screen on Alt+Enter?
// @fn 0x00479520 al(ecx)
extern "C" bool DXUTState_t_GetHandleAltEnter_00479520(DXUTState_t* self)
{
    DXUTLock lock;
    return self->HandleAltEnter;
}

// Does DXUT pause on the Pause key?
// @fn 0x007A5B30 al(ecx)
extern "C" bool DXUTState_t_GetHandlePause_007A5B30(DXUTState_t* self)
{
    DXUTLock lock;
    return self->HandlePause;
}

// Sets whether errors show a message box.
// @fn 0x00402130 void(ecx,s0:b)
extern "C" void DXUTState_t_SetShowMsgBoxOnError_00402130(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->ShowMsgBoxOnError = value;
}

// Sets whether the statistics text is left out (command line 'nostats').
// @fn 0x00402170 void(ecx,s0:b)
extern "C" void DXUTState_t_SetNoStats_00402170(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->NoStats = value;
}

// Is the mouse kept inside the screen in full screen?
// @fn 0x007A5B90 al(ecx)
extern "C" bool DXUTState_t_GetClipCursorWhenFullScreen_007A5B90(DXUTState_t* self)
{
    DXUTLock lock;
    return self->ClipCursorWhenFullScreen;
}

// Is the mouse cursor shown in full screen?
// @fn 0x007A5BE0 al(ecx)
extern "C" bool DXUTState_t_GetShowCursorWhenFullScreen_007A5BE0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->ShowCursorWhenFullScreen;
}

// Does every frame advance time by the same fixed step?
// @fn 0x00495510 al(ecx)
extern "C" bool DXUTState_t_GetConstantFrameTime_00495510(DXUTState_t* self)
{
    DXUTLock lock;
    return self->ConstantFrameTime;
}

// Returns the fixed time step per frame, in seconds.
// @fn 0x00402270 st0(ecx)
extern "C" float DXUTState_t_GetTimePerFrame_00402270(DXUTState_t* self)
{
    DXUTLock lock;
    return self->TimePerFrame;
}

// Sets whether the device follows the window to another monitor's adapter.
// @fn 0x004022B0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetAutoChangeAdapter_004022B0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->AutoChangeAdapter = value;
}

// Sets whether Windows chose the position of the window.
// @fn 0x004022F0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetWindowCreatedWithDefaultPositions_004022F0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->WindowCreatedWithDefaultPositions = value;
}

// Sets the exit code of the program.
// @fn 0x0042F0EC void(ecx,s0)
extern "C" void DXUTState_t_SetExitCode_0042F0EC(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->ExitCode = value;
}

// Returns the exit code of the program.
// @fn 0x004AF1D0 eax(ecx)
extern "C" int32_t DXUTState_t_GetExitCode_004AF1D0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->ExitCode;
}

// Has DXUTInit succeeded?
// @fn 0x007A5C40 al(ecx)
extern "C" bool DXUTState_t_GetDXUTInited_007A5C40(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DXUTInited;
}

// Sets whether the window exists.
// @fn 0x004023F0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetWindowCreated_004023F0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->WindowCreated = value;
}

// Does the window exist?
// @fn 0x007A5CA0 al(ecx)
extern "C" bool DXUTState_t_GetWindowCreated_007A5CA0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->WindowCreated;
}

// Sets whether the Direct3D device exists.
// @fn 0x00402470 void(ecx,s0:b)
extern "C" void DXUTState_t_SetDeviceCreated_00402470(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->DeviceCreated = value;
}

// Does the Direct3D device exist?
// @fn 0x007A5D00 al(ecx)
extern "C" bool DXUTState_t_GetDeviceCreated_007A5D00(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DeviceCreated;
}

// Has DXUTInit been called?
// @fn 0x004AD0D0 al(ecx)
extern "C" bool DXUTState_t_GetDXUTInitCalled_004AD0D0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DXUTInitCalled;
}

// Has window creation been called?
// @fn 0x007A5D70 al(ecx)
extern "C" bool DXUTState_t_GetWindowCreateCalled_007A5D70(DXUTState_t* self)
{
    DXUTLock lock;
    return self->WindowCreateCalled;
}

// Has device creation been called?
// @fn 0x007A5DD0 al(ecx)
extern "C" bool DXUTState_t_GetDeviceCreateCalled_007A5DD0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DeviceCreateCalled;
}

// Marks that a device callback of the game is running.
// @fn 0x004025B0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetInsideDeviceCallback_004025B0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->InsideDeviceCallback = value;
}

// Marks that the main loop is running.
// @fn 0x004025F0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetInsideMainloop_004025F0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->InsideMainloop = value;
}

// Sets whether the game's device-created callback has run.
// @fn 0x00402630 void(ecx,s0:b)
extern "C" void DXUTState_t_SetDeviceObjectsCreated_00402630(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->DeviceObjectsCreated = value;
}

// Has the game's device-created callback run?
// @fn 0x004C3930 al(ecx)
extern "C" bool DXUTState_t_GetDeviceObjectsCreated_004C3930(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DeviceObjectsCreated;
}

// Sets whether the game's device-reset callback has run.
// @fn 0x004026B0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetDeviceObjectsReset_004026B0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->DeviceObjectsReset = value;
}

// Has the game's device-reset callback run?
// @fn 0x007A5E30 al(ecx)
extern "C" bool DXUTState_t_GetDeviceObjectsReset_007A5E30(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DeviceObjectsReset;
}
