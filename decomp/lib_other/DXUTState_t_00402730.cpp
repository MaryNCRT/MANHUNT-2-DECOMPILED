// Locked accessors of DXUTState_t, the state of Microsoft's DXUT framework (window, device, timing).
// Each one holds the DXUT critical section while it touches its field, if thread safety is on.
#include "mh2/types.h"
#include "mh2/classes/DXUTState_t.h"

extern "C" bool g_DXUTThreadSafe_00685000;
extern "C" uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION

extern "C" void imp_EnterCriticalSection(void* section);
extern "C" void imp_LeaveCriticalSection(void* section);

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

// Sets whether the window is the active one.
// @fn 0x00402730 void(ecx,s0:b)
extern "C" void DXUTState_t_SetActive_00402730(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->Active = value;
}

// Is rendering paused?
// @fn 0x007A5EA0 al(ecx)
extern "C" bool DXUTState_t_GetRenderingPaused_007A5EA0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->RenderingPaused;
}

// Sets whether the Direct3D device is lost and waits for a reset.
// @fn 0x004033D7 void(ecx,s0:b)
extern "C" void DXUTState_t_SetDeviceLost_004033D7(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->DeviceLost = value;
}

// Does the game's mouse callback also want plain mouse moves?
// @fn 0x007A5F00 al(ecx)
extern "C" bool DXUTState_t_GetNotifyOnMouseMove_007A5F00(DXUTState_t* self)
{
    DXUTLock lock;
    return self->NotifyOnMouseMove;
}

// Turns automation mode on (the -automation switch).
// @fn 0x00402830 void(ecx,s0:b)
extern "C" void DXUTState_t_SetAutomation_00402830(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->Automation = value;
}

// Marks that the user is moving or resizing the window.
// @fn 0x00402870 void(ecx,s0:b)
extern "C" void DXUTState_t_SetInSizeMove_00402870(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->InSizeMove = value;
}

// Is the user moving or resizing the window?
// @fn 0x007A5F70 al(ecx)
extern "C" bool DXUTState_t_GetInSizeMove_007A5F70(DXUTState_t* self)
{
    DXUTLock lock;
    return self->InSizeMove;
}

// Returns the Direct3D version forced on the command line: 9, 10, or another value for no choice.
// @fn 0x007A5FE0 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideForceAPI_007A5FE0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideForceAPI;
}

// Returns the display adapter forced on the command line.
// @fn 0x007A6040 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideAdapterOrdinal_007A6040(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideAdapterOrdinal;
}

// Forces the display output (monitor) of the adapter to use.
// @fn 0x00402970 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideOutput_00402970(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideOutput = value;
}

// Forces the window's left edge.
// @fn 0x004029B0 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideStartX_004029B0(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideStartX = value;
}

// Returns the forced left edge of the window, -1 for none.
// @fn 0x007A6090 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideStartX_007A6090(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideStartX;
}

// Forces the window's top edge.
// @fn 0x00402A30 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideStartY_00402A30(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideStartY = value;
}

// Returns the forced top edge of the window, -1 for none.
// @fn 0x007A60F0 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideStartY_007A60F0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideStartY;
}

// Forces the back buffer width.
// @fn 0x00402AB0 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideWidth_00402AB0(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideWidth = value;
}

// Returns the forced back buffer width, 0 for none.
// @fn 0x007A6140 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideWidth_007A6140(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideWidth;
}

// Forces the back buffer height.
// @fn 0x00402B30 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideHeight_00402B30(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideHeight = value;
}

// Returns the forced back buffer height, 0 for none.
// @fn 0x007A6190 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideHeight_007A6190(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideHeight;
}

// Forces the hardware (HAL) device.
// @fn 0x00402BB0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideForceHAL_00402BB0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideForceHAL = value;
}

// Is the hardware (HAL) device forced?
// @fn 0x0043D1E0 al(ecx)
extern "C" bool DXUTState_t_GetOverrideForceHAL_0043D1E0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideForceHAL;
}

// Forces the reference (REF) device.
// @fn 0x00402C30 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideForceREF_00402C30(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideForceREF = value;
}

// Forces a pure device with hardware vertex processing.
// @fn 0x00402C70 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideForcePureHWVP_00402C70(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideForcePureHWVP = value;
}

// Forces hardware vertex processing.
// @fn 0x00402CB0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideForceHWVP_00402CB0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideForceHWVP = value;
}

// Is hardware vertex processing forced?
// @fn 0x00453100 al(ecx)
extern "C" bool DXUTState_t_GetOverrideForceHWVP_00453100(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideForceHWVP;
}

// Forces software vertex processing.
// @fn 0x00402D30 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideForceSWVP_00402D30(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideForceSWVP = value;
}

// Is software vertex processing forced?
// @fn 0x007A61F0 al(ecx)
extern "C" bool DXUTState_t_GetOverrideForceSWVP_007A61F0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideForceSWVP;
}

// Makes every frame advance the clock by the same time.
// @fn 0x00402DB0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideConstantFrameTime_00402DB0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideConstantFrameTime = value;
}

// Sets the time each frame takes when the frame time is constant, in seconds.
// @fn 0x00402DF0 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideConstantTimePerFrame_00402DF0(DXUTState_t* self, float value)
{
    DXUTLock lock;
    self->OverrideConstantTimePerFrame = value;
}

// Sets the frame after which the program quits.
// @fn 0x00402E30 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideQuitAfterFrame_00402E30(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideQuitAfterFrame = value;
}

// Returns the frame after which the program quits, 0 for never.
// @fn 0x00410700 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideQuitAfterFrame_00410700(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideQuitAfterFrame;
}

// Forces vertical sync off (0) or on (1).
// @fn 0x00402EB0 void(ecx,s0)
extern "C" void DXUTState_t_SetOverrideForceVsync_00402EB0(DXUTState_t* self, int32_t value)
{
    DXUTLock lock;
    self->OverrideForceVsync = value;
}

// Returns the forced vertical sync setting.
// @fn 0x00464680 eax(ecx)
extern "C" int32_t DXUTState_t_GetOverrideForceVsync_00464680(DXUTState_t* self)
{
    DXUTLock lock;
    return self->OverrideForceVsync;
}

// Sets whether Windows Media Center is started again on exit.
// @fn 0x00402F30 void(ecx,s0:b)
extern "C" void DXUTState_t_SetOverrideRelaunchMCE_00402F30(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->OverrideRelaunchMCE = value;
}

// Returns the game's callback that may change the device settings before a device is created.
// @fn 0x007A6250 eax(ecx)
extern "C" void* DXUTState_t_GetModifyDeviceSettingsFunc_007A6250(DXUTState_t* self)
{
    DXUTLock lock;
    return self->ModifyDeviceSettingsFunc;
}

// Returns the game's callback for a reset Direct3D 9 device.
// @fn 0x007A62B0 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9DeviceResetFunc_007A62B0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9DeviceResetFunc;
}

// Returns the game's callback for a lost Direct3D 9 device.
// @fn 0x007A6310 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9DeviceLostFunc_007A6310(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9DeviceLostFunc;
}

// Returns the game's callback for a destroyed Direct3D 9 device.
// @fn 0x004315F0 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9DeviceDestroyedFunc_004315F0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9DeviceDestroyedFunc;
}

// Returns the game's callback that draws a Direct3D 9 frame.
// @fn 0x00463E50 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9FrameRenderFunc_00463E50(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9FrameRenderFunc;
}

// Returns the game's callback for a resized Direct3D 10 swap chain.
// @fn 0x007A6360 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10SwapChainResizedFunc_007A6360(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10SwapChainResizedFunc;
}

// Returns the game's callback for a Direct3D 10 swap chain about to be released.
// @fn 0x007A63C0 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10SwapChainReleasingFunc_007A63C0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10SwapChainReleasingFunc;
}
