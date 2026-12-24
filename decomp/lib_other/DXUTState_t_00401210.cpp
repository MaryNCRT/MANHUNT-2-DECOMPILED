// DXUTState_t, the state of Microsoft's DXUT framework (window, device, timing): the constructor and locked accessors.
// Each accessor holds the DXUT critical section while it touches its field, if thread safety is on.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/DXUTState_t.h"

extern "C" bool g_DXUTThreadSafe_00685000;
extern "C" uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION

extern "C" void imp_InitializeCriticalSection(void* section);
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

// Turns the DXUT lock on, clears the whole state and sets the defaults that are not zero.
// @fn 0x00401210 void(ecx)
extern "C" void DXUTState_t_DXUTState_t_00401210(DXUTState_t* self)
{
    g_DXUTThreadSafe_00685000 = true;
    imp_InitializeCriticalSection(g_DXUTCriticalSection_006DDBA0);
    memset(self, 0, sizeof(DXUTState_t));

    // 18 floats of unknown purpose, 0x1E4 to 0x228.
    for (int i = 0; i < 18; i++) {
        AT(float, self, 0x1E4 + i * 4) = -1.0f;
    }

    self->AutoChangeAdapter = true;
    self->ShowMsgBoxOnError = true;
    self->AllowShortcutKeysWhenWindowed = true;
    self->Active = true;
    AT(bool, self, 0x2BB) = true;  // CallDefWindowProc in DXUT (?)
    self->HandleEscape = true;
    self->HandleAltEnter = true;
    self->HandlePause = true;

    // -1: not given on the command line.
    self->OverrideStartX = -1;
    self->OverrideStartY = -1;
    self->OverrideForceAPI = -1;
    self->OverrideAdapterOrdinal = -1;
    self->OverrideOutput = -1;
    self->OverrideForceVsync = -1;
}

// Returns the Direct3D 9 object (IDirect3D9).
// @fn 0x0044BD30 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9_0044BD30(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9;
}

// Sets the settings (DXUTDeviceSettings) the current device was made with.
// @fn 0x00401350 void(ecx,s0)
extern "C" void DXUTState_t_SetCurrentDeviceSettings_00401350(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->CurrentDeviceSettings = value;
}

// Returns the settings (DXUTDeviceSettings) the current device was made with.
// @fn 0x004A1020 eax(ecx)
extern "C" void* DXUTState_t_GetCurrentDeviceSettings_004A1020(DXUTState_t* self)
{
    DXUTLock lock;
    return self->CurrentDeviceSettings;
}

// Sets whether Direct3D 10 can be used on this machine.
// @fn 0x004013D0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetD3D10Available_004013D0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->D3D10Available = value;
}

// Returns the DXGI factory (IDXGIFactory).
// @fn 0x007A5530 eax(ecx)
extern "C" void* DXUTState_t_GetDXGIFactory_007A5530(DXUTState_t* self)
{
    DXUTLock lock;
    return self->DXGIFactory;
}

// Sets the DXGI adapter (IDXGIAdapter) of the Direct3D 10 device.
// @fn 0x00401450 void(ecx,s0)
extern "C" void DXUTState_t_SetDXGIAdapter_00401450(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->DXGIAdapter = value;
}

// Sets the Direct3D 10 depth-stencil texture.
// @fn 0x00401490 void(ecx,s0)
extern "C" void DXUTState_t_SetD3D10DepthStencil_00401490(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->D3D10DepthStencil = value;
}

// Sets the view of the Direct3D 10 depth-stencil texture.
// @fn 0x004014D0 void(ecx,s0)
extern "C" void DXUTState_t_SetD3D10DepthStencilView_004014D0(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->D3D10DepthStencilView = value;
}

// Returns the view of the Direct3D 10 depth-stencil texture.
// @fn 0x007A5590 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10DepthStencilView_007A5590(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10DepthStencilView;
}

// Sets the view of the Direct3D 10 back buffer.
// @fn 0x00401550 void(ecx,s0)
extern "C" void DXUTState_t_SetD3D10RenderTargetView_00401550(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->D3D10RenderTargetView = value;
}

// Sets whether the window is fully covered, so drawing is pointless.
// The original starts with a moved first instruction and carries on at 0x00401597.
// @fn 0x0041C9C6 void(ecx,s0:b)
extern "C" void DXUTState_t_SetRenderingOccluded_0041C9C6(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->RenderingOccluded = value;
}

// Is the window fully covered, so drawing is pointless?
// @fn 0x007A5600 al(ecx)
extern "C" bool DXUTState_t_GetRenderingOccluded_007A5600(DXUTState_t* self)
{
    DXUTLock lock;
    return self->RenderingOccluded;
}

// Sets whether a size change must not be remembered as the new window size.
// @fn 0x00401610 void(ecx,s0:b)
extern "C" void DXUTState_t_SetDoNotStoreNewSize_00401610(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->DoNotStoreNewSize = value;
}

// Sets the focus window (HWND).
// @fn 0x00401650 void(ecx,s0)
extern "C" void DXUTState_t_SetHWNDFocus_00401650(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->HWNDFocus = value;
}

// Sets the window (HWND) the device uses in full screen.
// @fn 0x00401690 void(ecx,s0)
extern "C" void DXUTState_t_SetHWNDDeviceFullScreen_00401690(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->HWNDDeviceFullScreen = value;
}

// Sets the window (HWND) the device uses when windowed.
// @fn 0x004016D0 void(ecx,s0)
extern "C" void DXUTState_t_SetHWNDDeviceWindowed_004016D0(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->HWNDDeviceWindowed = value;
}

// Sets the monitor (HMONITOR) of the current adapter.
// @fn 0x00401710 void(ecx,s0)
extern "C" void DXUTState_t_SetAdapterMonitor_00401710(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->AdapterMonitor = value;
}

// Returns the monitor (HMONITOR) of the current adapter.
// @fn 0x004924C0 eax(ecx)
extern "C" void* DXUTState_t_GetAdapterMonitor_004924C0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->AdapterMonitor;
}

// Sets the window menu (HMENU), kept while in full screen.
// @fn 0x00401790 void(ecx,s0)
extern "C" void DXUTState_t_SetMenu_00401790(DXUTState_t* self, void* value)
{
    DXUTLock lock;
    self->Menu = value;
}

// Returns the window menu (HMENU), kept while in full screen.
// @fn 0x007A5660 eax(ecx)
extern "C" void* DXUTState_t_GetMenu_007A5660(DXUTState_t* self)
{
    DXUTLock lock;
    return self->Menu;
}

// Remembers the full-screen back buffer width when the mode changes.
// @fn 0x00401810 void(ecx,s0)
extern "C" void DXUTState_t_SetFullScreenBackBufferWidthAtModeChange_00401810(DXUTState_t* self, uint32_t value)
{
    DXUTLock lock;
    self->FullScreenBackBufferWidthAtModeChange = value;
}

// Remembers the full-screen back buffer height when the mode changes.
// @fn 0x00401850 void(ecx,s0)
extern "C" void DXUTState_t_SetFullScreenBackBufferHeightAtModeChange_00401850(DXUTState_t* self, uint32_t value)
{
    DXUTLock lock;
    self->FullScreenBackBufferHeightAtModeChange = value;
}

// Remembers the windowed back buffer width when the mode changes.
// @fn 0x00401890 void(ecx,s0)
extern "C" void DXUTState_t_SetWindowBackBufferWidthAtModeChange_00401890(DXUTState_t* self, uint32_t value)
{
    DXUTLock lock;
    self->WindowBackBufferWidthAtModeChange = value;
}

// Remembers the windowed back buffer height when the mode changes.
// @fn 0x004018D0 void(ecx,s0)
extern "C" void DXUTState_t_SetWindowBackBufferHeightAtModeChange_004018D0(DXUTState_t* self, uint32_t value)
{
    DXUTLock lock;
    self->WindowBackBufferHeightAtModeChange = value;
}

// Returns the address of the saved window placement (WINDOWPLACEMENT).
// @fn 0x00425660 eax(ecx)
extern "C" uint32_t* DXUTState_t_GetWindowedPlacement_00425660(DXUTState_t* self)
{
    DXUTLock lock;
    return self->WindowedPlacement;
}

// Remembers the window style when leaving windowed mode.
// @fn 0x00401950 void(ecx,s0)
extern "C" void DXUTState_t_SetWindowedStyleAtModeChange_00401950(DXUTState_t* self, uint32_t value)
{
    DXUTLock lock;
    self->WindowedStyleAtModeChange = value;
}

// Returns the window style from before full screen.
// @fn 0x007A56C0 eax(ecx)
extern "C" uint32_t DXUTState_t_GetWindowedStyleAtModeChange_007A56C0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->WindowedStyleAtModeChange;
}

// Sets whether the window was always on top while windowed.
// @fn 0x004019D0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetTopmostWhileWindowed_004019D0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->TopmostWhileWindowed = value;
}

// Was the window always on top while windowed?
// @fn 0x007A5720 al(ecx)
extern "C" bool DXUTState_t_GetTopmostWhileWindowed_007A5720(DXUTState_t* self)
{
    DXUTLock lock;
    return self->TopmostWhileWindowed;
}

// Sets whether the window is minimized.
// The original starts with a moved first instruction and carries on at 0x00401A57.
// @fn 0x0042EBE6 void(ecx,s0:b)
extern "C" void DXUTState_t_SetMinimized_0042EBE6(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->Minimized = value;
}

// Is the window minimized?
// @fn 0x007A5780 al(ecx)
extern "C" bool DXUTState_t_GetMinimized_007A5780(DXUTState_t* self)
{
    DXUTLock lock;
    return self->Minimized;
}

// Sets whether the window is maximized.
// @fn 0x00401AD0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetMaximized_00401AD0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->Maximized = value;
}

// Is the window maximized?
// @fn 0x007A57E0 al(ecx)
extern "C" bool DXUTState_t_GetMaximized_007A57E0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->Maximized;
}

// Sets whether the window was minimized out of full screen.
// @fn 0x00401B50 void(ecx,s0:b)
extern "C" void DXUTState_t_SetMinimizedWhileFullscreen_00401B50(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->MinimizedWhileFullscreen = value;
}

// Was the window minimized out of full screen?
// @fn 0x007A5830 al(ecx)
extern "C" bool DXUTState_t_GetMinimizedWhileFullscreen_007A5830(DXUTState_t* self)
{
    DXUTLock lock;
    return self->MinimizedWhileFullscreen;
}

// Sets whether size messages are ignored, as during a device change.
// @fn 0x00401BD0 void(ecx,s0:b)
extern "C" void DXUTState_t_SetIgnoreSizeChange_00401BD0(DXUTState_t* self, bool value)
{
    DXUTLock lock;
    self->IgnoreSizeChange = value;
}

// Sets the current time, in seconds.
// @fn 0x00401C10 void(ecx,s0:2)
extern "C" void DXUTState_t_SetTime_00401C10(DXUTState_t* self, double value)
{
    DXUTLock lock;
    __builtin_memcpy(self->Time, &value, sizeof(value));
}

// Sets the absolute time, in seconds.
// @fn 0x00401C50 void(ecx,s0:2)
extern "C" void DXUTState_t_SetAbsoluteTime_00401C50(DXUTState_t* self, double value)
{
    DXUTLock lock;
    __builtin_memcpy(self->AbsoluteTime, &value, sizeof(value));
}

// Sets the time since the last frame, in seconds.
// @fn 0x00401C90 void(ecx,s0)
extern "C" void DXUTState_t_SetElapsedTime_00401C90(DXUTState_t* self, float value)
{
    DXUTLock lock;
    self->ElapsedTime = value;
}
