// DXUT, Microsoft's Direct3D sample framework: changing the device or its settings, freeing the
// Direct3D 10 device, following the window's size, and the window procedure.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CDXUTTimer_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_FALSE = 1;
static const HResult RESULT_ABORT = (HResult)0x80004004;
static const HResult RESULT_OUT_OF_MEMORY = (HResult)0x8007000E;
static const HResult DXUTERR_NODIRECT3D = (HResult)0x80040901;
static const HResult DXUTERR_NOCOMPATIBLEDEVICES = (HResult)0x80040902;
static const HResult DXUTERR_MEDIANOTFOUND = (HResult)0x80040903;
static const HResult DXUTERR_NONZEROREFCOUNT = (HResult)0x80040904;
static const HResult DXUTERR_CREATINGDEVICE = (HResult)0x80040905;
static const HResult DXUTERR_RESETTINGDEVICEOBJECTS = (HResult)0x80040908;
static const HResult D3DERR_DRIVERINTERNALERROR = (HResult)0x88760827;
static const HResult D3DERR_DEVICELOST = (HResult)0x88760868;
static const HResult DXGI_STATUS_OCCLUDED = (HResult)0x087A0001;

static const uint32_t DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH = 2;
static const uint32_t MONITOR_DEFAULTTOPRIMARY = 1;
static const uint32_t ES_CONTINUOUS = 0x80000000;
static const uint32_t ES_DISPLAY_REQUIRED = 2;

enum WindowLongIndex {
    GWL_STYLE = -16,
    GWL_EXSTYLE = -20,
};

static const uint32_t WS_POPUP = 0x80000000;
static const uint32_t WS_MINIMIZE = 0x20000000;
static const uint32_t WS_MAXIMIZE = 0x01000000;
static const uint32_t WS_SYSMENU = 0x00080000;
static const uint32_t WPF_RESTORETOMAXIMIZED = 2;

// For ShowWindow and WINDOWPLACEMENT.
enum ShowCommand {
    SW_HIDE = 0,
    SW_SHOWMINIMIZED = 2,
    SW_SHOW = 5,
    SW_MINIMIZE = 6,
    SW_RESTORE = 9,
};

// For SetWindowPos.
enum SetWindowPosFlag {
    SWP_NOSIZE = 1,
    SWP_NOMOVE = 2,
    SWP_NOZORDER = 4,
    SWP_NOREDRAW = 8,
};

enum WindowMessage {
    WM_DESTROY = 0x02,
    WM_SIZE = 0x05,
    WM_PAINT = 0x0F,
    WM_CLOSE = 0x10,
    WM_ACTIVATEAPP = 0x1C,
    WM_SETCURSOR = 0x20,
    WM_GETMINMAXINFO = 0x24,
    WM_NCHITTEST = 0x84,
    WM_KEYDOWN = 0x100,
    WM_KEYUP = 0x101,
    WM_SYSKEYDOWN = 0x104,
    WM_SYSKEYUP = 0x105,
    WM_SYSCOMMAND = 0x112,
    WM_MENUCHAR = 0x120,
    WM_MOUSEMOVE = 0x200,
    WM_LBUTTONDOWN = 0x201,
    WM_MOUSEWHEEL = 0x20A,
    WM_XBUTTONDBLCLK = 0x20D,
    WM_ENTERMENULOOP = 0x211,
    WM_EXITMENULOOP = 0x212,
    WM_POWERBROADCAST = 0x218,
    WM_ENTERSIZEMOVE = 0x231,
    WM_EXITSIZEMOVE = 0x232,
};

struct WinPoint {
    int32_t x;
    int32_t y;
};

struct WinRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
};

// MINMAXINFO
struct MinMaxInfo {
    WinPoint reserved;
    WinPoint maxSize;
    WinPoint maxPosition;
    WinPoint minTrackSize;
    WinPoint maxTrackSize;
};
MH2_SIZE(MinMaxInfo, 0x28);

// MONITORINFO
struct MonitorInfo {
    uint32_t size;
    WinRect monitor;
    WinRect work;
    uint32_t flags;
};
MH2_SIZE(MonitorInfo, 0x28);

// WINDOWPLACEMENT
struct WindowPlacement {
    uint32_t length;
    uint32_t flags;
    uint32_t showCommand;
    WinPoint minPosition;
    WinPoint maxPosition;
    WinRect normalPosition;
};
MH2_SIZE(WindowPlacement, 0x2C);

// D3DPRESENT_PARAMETERS
struct D3D9PresentParameters {
    uint32_t backBufferWidth;
    uint32_t backBufferHeight;
    int32_t backBufferFormat;
    uint32_t backBufferCount;
    uint32_t multiSampleType;
    uint32_t multiSampleQuality;
    uint32_t swapEffect;
    void* deviceWindow;
    int32_t windowed;
    int32_t enableAutoDepthStencil;
    int32_t autoDepthStencilFormat;
    uint32_t flags;
    uint32_t refreshRate;
    uint32_t presentationInterval;
};
MH2_SIZE(D3D9PresentParameters, 0x38);

struct DXUTD3D9DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t deviceType;
    int32_t adapterFormat;
    uint32_t behaviorFlags;
    D3D9PresentParameters present;
};
MH2_SIZE(DXUTD3D9DeviceSettings, 0x48);

// DXGI_MODE_DESC
struct DxgiMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshNumerator;
    uint32_t refreshDenominator;
    uint32_t format;
    uint32_t scanlineOrdering;
    uint32_t scaling;
};
MH2_SIZE(DxgiMode, 0x1C);

struct DXUTD3D10DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t driverType;
    int32_t output;
    DxgiMode buffer;
    uint32_t sampleCount;
    uint32_t sampleQuality;
    uint32_t bufferUsage;
    uint32_t bufferCount;
    void* outputWindow;
    int32_t windowed;
    uint32_t swapEffect;
    uint32_t swapChainFlags;
    uint32_t createFlags;
    uint32_t syncInterval;
    uint32_t presentFlags;
    uint32_t autoCreateDepthStencil;  // a bool; the padding is copied with it
    uint32_t autoDepthStencilFormat;
};
MH2_SIZE(DXUTD3D10DeviceSettings, 0x5C);

struct DXUTDeviceSettings {
    int32_t version;  // 0 = Direct3D 9, else Direct3D 10
    union {
        DXUTD3D9DeviceSettings d3d9;
        DXUTD3D10DeviceSettings d3d10;
    };
};
MH2_SIZE(DXUTDeviceSettings, 0x60);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
uint32_t imp_SetThreadExecutionState(uint32_t flags);
int32_t imp_ShowWindow(void* window, int32_t command);
int32_t imp_GetWindowLongW(void* window, int32_t index);
int32_t imp_SetWindowLongW(void* window, int32_t index, int32_t value);
int32_t imp_GetWindowPlacement(void* window, WindowPlacement* placement);
int32_t imp_SetWindowPlacement(void* window, const WindowPlacement* placement);
int32_t imp_SetWindowPos(void* window, void* insertAfter, int32_t x, int32_t y, int32_t width, int32_t height,
                         uint32_t flags);
int32_t imp_GetWindowRect(void* window, WinRect* rect);
int32_t imp_GetClientRect(void* window, WinRect* rect);
int32_t imp_AdjustWindowRect(WinRect* rect, uint32_t style, int32_t hasMenu);
int32_t imp_IsIconic(void* window);
int32_t imp_IsZoomed(void* window);
int32_t imp_IsWindowVisible(void* window);
void* imp_GetMenu(void* window);
int32_t imp_SetMenu(void* window, void* menu);
int32_t imp_DestroyMenu(void* menu);
int32_t imp_DestroyWindow(void* window);
int32_t imp_UnregisterClassW(const wchar16* name, void* instance);
void* imp_SetCursor(void* cursor);
int32_t imp_ClipCursor(const WinRect* rect);
int32_t imp_GetCursorPos(WinPoint* point);
int32_t imp_ScreenToClient(void* window, WinPoint* point);
word_t imp_SendMessageW(void* window, uint32_t message, word_t wParam, word_t lParam);
word_t imp_DefWindowProcW(void* window, uint32_t message, word_t wParam, word_t lParam);
void imp_PostQuitMessage(int32_t exitCode);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x004034B0 al(s0)
bool DXUTIsD3D9Settings_004034B0(const DXUTDeviceSettings* settings);
// @abi 0x00434A40 eax(s0)
uint32_t DXUTGetBackBufferWidthFromDS_00434A40(const DXUTDeviceSettings* settings);
// @abi 0x00401810 void(ecx,s0)
void DXUTState_t_SetFullScreenBackBufferWidthAtModeChange_00401810(DXUTState_t* self, uint32_t value);
// @abi 0x0041F380 eax(s0)
uint32_t DXUTGetBackBufferHeightFromDS_0041F380(const DXUTDeviceSettings* settings);
// @abi 0x00401850 void(ecx,s0)
void DXUTState_t_SetFullScreenBackBufferHeightAtModeChange_00401850(DXUTState_t* self, uint32_t value);
// @abi 0x00401890 void(ecx,s0)
void DXUTState_t_SetWindowBackBufferWidthAtModeChange_00401890(DXUTState_t* self, uint32_t value);
// @abi 0x004018D0 void(ecx,s0)
void DXUTState_t_SetWindowBackBufferHeightAtModeChange_004018D0(DXUTState_t* self, uint32_t value);
// @abi 0x007A5660 eax(ecx)
void* DXUTState_t_GetMenu_007A5660(DXUTState_t* self);
// @abi 0x007A6A80 eax()
void* DXUTGetD3D10Device_007A6A80();
// @abi 0x007A6600 eax(ecx)
void* DXUTState_t_GetD3D10SwapChainReleasingFuncUserContext_007A6600(DXUTState_t* self);
// @abi 0x004026B0 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsReset_004026B0(DXUTState_t* self, bool value);
// @abi 0x0043AC20 eax(ecx)
void* DXUTState_t_GetD3D10DeviceDestroyedFuncUserContext_0043AC20(DXUTState_t* self);
// @abi 0x00402630 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsCreated_00402630(DXUTState_t* self, bool value);
// @abi 0x00435F90 eax()
void* DXUTGetDXGISwapChain_00435F90();
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00405930 void()
void DXUTDestroyD3D10Counters_00405930();
// @abi 0x00403011 void(s0)
void DXUTDisplayErrorMessage_00403011(HResult error);
// @abi 0x0043C1CC al(s0)
bool DXUTGetIsWindowedFromDS_0043C1CC(const DXUTDeviceSettings* settings);
// @abi 0x007A56C0 eax(ecx)
uint32_t DXUTState_t_GetWindowedStyleAtModeChange_007A56C0(DXUTState_t* self);
// @abi 0x007A6BF0 eax()
void* DXUTGetHWNDDeviceWindowed_007A6BF0();
// @abi 0x007A6B80 eax()
void* DXUTGetHWNDDeviceFullScreen_007A6B80();
// @abi 0x00425660 eax(ecx)
uint32_t* DXUTState_t_GetWindowedPlacement_00425660(DXUTState_t* self);
// @abi 0x004019D0 void(ecx,s0:b)
void DXUTState_t_SetTopmostWhileWindowed_004019D0(DXUTState_t* self, bool value);
// @abi 0x00401950 void(ecx,s0)
void DXUTState_t_SetWindowedStyleAtModeChange_00401950(DXUTState_t* self, uint32_t value);
// @abi 0x00401790 void(ecx,s0)
void DXUTState_t_SetMenu_00401790(DXUTState_t* self, void* value);
// @abi 0x0040A290 eax(s0)
void* DXUTGetMonitorFromSettings_0040A290(const DXUTDeviceSettings* settings);
// @abi 0x00436416 eax(s0,s1)
int32_t DXUTGetMonitorInfo_00436416(void* monitor, MonitorInfo* info);
// @abi 0x004142A0 eax(s0,s1)
void* DXUTMonitorFromWindow_004142A0(void* window, uint32_t flags);
// @abi 0x00408620 eax()
void* DXUTGetHWND_00408620();
// @abi 0x00404CD0 eax()
HResult DXUTDelayLoadD3D9_00404CD0();
// @abi 0x00404C10 eax()
HResult DXUTDelayLoadDXGI_00404C10();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x007A6250 eax(ecx)
void* DXUTState_t_GetModifyDeviceSettingsFunc_007A6250(DXUTState_t* self);
// @abi 0x004692F0 eax(ecx)
void* DXUTState_t_GetModifyDeviceSettingsFuncUserContext_004692F0(DXUTState_t* self);
// @abi 0x0044BD30 eax(ecx)
void* DXUTState_t_GetD3D9_0044BD30(DXUTState_t* self);
// @abi 0x007A5530 eax(ecx)
void* DXUTState_t_GetDXGIFactory_007A5530(DXUTState_t* self);
// @abi 0x00401350 void(ecx,s0)
void DXUTState_t_SetCurrentDeviceSettings_00401350(DXUTState_t* self, void* value);
// @abi 0x004073A0 void(s0:b,s1:b)
void DXUTPause_004073A0(bool pauseTime, bool pauseRendering);
// @abi 0x00403FD0 al()
bool DXUTIsAppRenderingWithD3D9_00403FD0();
// @abi 0x00401BD0 void(ecx,s0:b)
void DXUTState_t_SetIgnoreSizeChange_00401BD0(DXUTState_t* self, bool value);
// @abi 0x00404D60 void(s0)
void DXUTUpdateDeviceSettingsWithOverrides_00404D60(DXUTDeviceSettings* settings);
// @abi 0x007A6DB0 al(s0,s1,s2,s3)
bool DXUTCanDeviceBeReset_007A6DB0(const DXUTDeviceSettings* oldSettings, const DXUTDeviceSettings* newSettings,
                                   void* deviceFromApp9, void* deviceFromApp10);
// @abi 0x00409130 eax()
HResult DXUTReset3DEnvironment9_00409130();
// @abi 0x00409A90 eax()
HResult DXUTReset3DEnvironment10_00409A90();
// @abi 0x004033D7 void(ecx,s0:b)
void DXUTState_t_SetDeviceLost_004033D7(DXUTState_t* self, bool value);
// @abi 0x0040AE00 void(s0)
void DXUTShutdown_0040AE00(int32_t exitCode);
// @abi 0x0040ADD0 void(s0:b)
void DXUTCleanup3DEnvironment_0040ADD0(bool releaseSettings);
// @abi 0x00408DC0 eax(s0)
HResult DXUTCreate3DEnvironment9_00408DC0(void* deviceFromApp);
// @abi 0x00409480 eax(s0)
HResult DXUTCreate3DEnvironment10_00409480(void* deviceFromApp);
// @abi 0x004BFF30 al(ecx)
bool DXUTState_t_GetAllowShortcutKeysWhenWindowed_004BFF30(DXUTState_t* self);
// @abi 0x007A58F0 al(ecx)
bool DXUTState_t_GetAllowShortcutKeysWhenFullscreen_007A58F0(DXUTState_t* self);
// @abi 0x0042EA68 void(s0:b)
void DXUTAllowShortcutKeys_0042EA68(bool allow);
// @abi 0x00401710 void(ecx,s0)
void DXUTState_t_SetAdapterMonitor_00401710(DXUTState_t* self, void* value);
// @abi 0x00407960 void()
void DXUTUpdateStaticFrameStats_00407960();
// @abi 0x007A5720 al(ecx)
bool DXUTState_t_GetTopmostWhileWindowed_007A5720(DXUTState_t* self);
// @abi 0x007A6F00 eax(s0)
DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);
// @abi 0x004C1540 al()
bool DXUTIsWindowed_004C1540();
// @abi 0x00402470 void(ecx,s0:b)
void DXUTState_t_SetDeviceCreated_00402470(DXUTState_t* self, bool value);
// @abi 0x004076B0 void()
void DXUTUpdateBackBufferDesc_004076B0();
// @abi 0x00405760 eax(s0,s1)
HResult DXUTSetupD3D10Views_00405760(void* device, const DXUTDeviceSettings* settings);
// @abi 0x00407870 void()
void DXUTSetupCursor_00407870();
// @abi 0x004025B0 void(ecx,s0:b)
void DXUTState_t_SetInsideDeviceCallback_004025B0(DXUTState_t* self, bool value);
// @abi 0x00492630 eax()
uint32_t* DXUTGetDXGIBackBufferSurfaceDesc_00492630();
// @abi 0x004A4D00 eax(ecx)
void* DXUTState_t_GetD3D10SwapChainResizedFuncUserContext_004A4D00(DXUTState_t* self);
// @abi 0x007A63C0 eax(ecx)
void* DXUTState_t_GetD3D10SwapChainReleasingFunc_007A63C0(DXUTState_t* self);
// @abi 0x004AF140 al()
bool DXUTIsRenderingPaused_004AF140();
// @abi 0x004C3930 al(ecx)
bool DXUTState_t_GetDeviceObjectsCreated_004C3930(DXUTState_t* self);
// @abi 0x007A5E30 al(ecx)
bool DXUTState_t_GetDeviceObjectsReset_007A5E30(DXUTState_t* self);
// @abi 0x00404250 st0()
double DXUTGetTime_00404250();
// @abi 0x004042A0 st0()
float DXUTGetElapsedTime_004042A0();
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x00463E50 eax(ecx)
void* DXUTState_t_GetD3D9FrameRenderFunc_00463E50(DXUTState_t* self);
// @abi 0x007A65A0 eax(ecx)
void* DXUTState_t_GetD3D9FrameRenderFuncUserContext_007A65A0(DXUTState_t* self);
// @abi 0x00464030 eax(ecx)
void* DXUTState_t_GetD3D10FrameRenderFunc_00464030(DXUTState_t* self);
// @abi 0x007A5600 al(ecx)
bool DXUTState_t_GetRenderingOccluded_007A5600(DXUTState_t* self);
// @abi 0x007A6660 eax(ecx)
void* DXUTState_t_GetD3D10FrameRenderFuncUserContext_007A6660(DXUTState_t* self);
// @abi 0x004A1020 eax(ecx)
void* DXUTState_t_GetCurrentDeviceSettings_004A1020(DXUTState_t* self);
// @abi 0x0041C9C6 void(ecx,s0:b)
void DXUTState_t_SetRenderingOccluded_0041C9C6(DXUTState_t* self, bool value);
// @abi 0x0042EBE6 void(ecx,s0:b)
void DXUTState_t_SetMinimized_0042EBE6(DXUTState_t* self, bool value);
// @abi 0x00401AD0 void(ecx,s0:b)
void DXUTState_t_SetMaximized_00401AD0(DXUTState_t* self, bool value);
// @abi 0x007A5780 al(ecx)
bool DXUTState_t_GetMinimized_007A5780(DXUTState_t* self);
// @abi 0x007A57E0 al(ecx)
bool DXUTState_t_GetMaximized_007A57E0(DXUTState_t* self);
// @abi 0x007A5F70 al(ecx)
bool DXUTState_t_GetInSizeMove_007A5F70(DXUTState_t* self);
// @abi 0x0040BF70 void()
void DXUTCheckForWindowChangingMonitors_0040BF70();
// @abi 0x007A6CE0 al()
bool DXUTIsActive_007A6CE0();
// @abi 0x00402730 void(ecx,s0:b)
void DXUTState_t_SetActive_00402730(DXUTState_t* self, bool value);
// @abi 0x00414650 void(s0:b)
void DXUTEnableXInput_00414650(bool enable);
// @abi 0x007A5830 al(ecx)
bool DXUTState_t_GetMinimizedWhileFullscreen_007A5830(DXUTState_t* self);
// @abi 0x00401B50 void(ecx,s0:b)
void DXUTState_t_SetMinimizedWhileFullscreen_00401B50(DXUTState_t* self, bool value);
// @abi 0x007A5F00 al(ecx)
bool DXUTState_t_GetNotifyOnMouseMove_007A5F00(DXUTState_t* self);
// @abi 0x00402870 void(ecx,s0:b)
void DXUTState_t_SetInSizeMove_00402870(DXUTState_t* self, bool value);
// @abi 0x007A5BE0 al(ecx)
bool DXUTState_t_GetShowCursorWhenFullScreen_007A5BE0(DXUTState_t* self);
// @abi 0x007A9370 void(ecx)
void CDXUTTimer_t_Reset_007A9370(CDXUTTimer_t* self);
// @abi 0x00416D1C eax()
CDXUTTimer_t* DXUTGetGlobalTimer_00416D1C();
// @abi 0x00401D10 void(ecx,s0:2)
void DXUTState_t_SetLastStatsUpdateTime_00401D10(DXUTState_t* self, double value);
// @abi 0x00479520 al(ecx)
bool DXUTState_t_GetHandleAltEnter_00479520(DXUTState_t* self);
// @abi 0x007A6D40 al()
bool DXUTHasD3D9Device_007A6D40();
// @abi 0x00403F80 al()
bool DXUTCallAllowToggleFullScreen_00403F80();
// @abi 0x0040BBD0 eax()
HResult DXUTToggleFullScreen_0040BBD0();
// @abi 0x007A5AD0 al(ecx)
bool DXUTState_t_GetHandleEscape_007A5AD0(DXUTState_t* self);
// @abi 0x007A5B30 al(ecx)
bool DXUTState_t_GetHandlePause_007A5B30(DXUTState_t* self);
// @abi 0x007A6C70 al()
bool DXUTIsTimePaused_007A6C70();
// @abi 0x00401650 void(ecx,s0)
void DXUTState_t_SetHWNDFocus_00401650(DXUTState_t* self, void* value);
// @abi 0x00401690 void(ecx,s0)
void DXUTState_t_SetHWNDDeviceFullScreen_00401690(DXUTState_t* self, void* value);
// @abi 0x004016D0 void(ecx,s0)
void DXUTState_t_SetHWNDDeviceWindowed_004016D0(DXUTState_t* self, void* value);
}

// ---- Helpers ----------------------------------------------------------------------------------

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

// One field of the DXUT state, read or written under the lock.
template <class T> static inline T LockedGet(const T& field)
{
    DXUTLock lock;
    return field;
}

template <class T> static inline void LockedSet(T& field, T value)
{
    DXUTLock lock;
    field = value;
}

// The address of a buffer inside the state; the lock is taken although nothing is read.
template <class T> static inline T* LockedAddress(T* buffer)
{
    DXUTLock lock;
    return buffer;
}

static inline uint32_t ReleaseInterface(void* object)
{
    return CallStd<uint32_t>(VFUNC(object, 0x08), object);  // Release
}

// Releases the depth stencil, its view and the render target view of Direct3D 10.
static void ReleaseD3D10Views()
{
    void* depthStencil = LockedGet(GetDXUTState_0043189B()->D3D10DepthStencil);
    if (depthStencil != nullptr) {
        ReleaseInterface(depthStencil);
    }
    LockedSet(GetDXUTState_0043189B()->D3D10DepthStencil, (void*)nullptr);

    void* depthStencilView = LockedGet(GetDXUTState_0043189B()->D3D10DepthStencilView);
    if (depthStencilView != nullptr) {
        ReleaseInterface(depthStencilView);
    }
    LockedSet(GetDXUTState_0043189B()->D3D10DepthStencilView, (void*)nullptr);

    void* renderTargetView = LockedGet(GetDXUTState_0043189B()->D3D10RenderTargetView);
    if (renderTargetView != nullptr) {
        ReleaseInterface(renderTargetView);
    }
    LockedSet(GetDXUTState_0043189B()->D3D10RenderTargetView, (void*)nullptr);
}

// Sets the back buffer's size to 0 x 0: the size of the window is used then.
static void ClearBackBufferSize(DXUTDeviceSettings& settings)
{
    if (DXUTIsD3D9Settings_004034B0(&settings)) {
        settings.d3d9.present.backBufferWidth = 0;
    } else {
        settings.d3d10.buffer.width = 0;
    }
    if (DXUTIsD3D9Settings_004034B0(&settings)) {
        settings.d3d9.present.backBufferHeight = 0;
    } else {
        settings.d3d10.buffer.height = 0;
    }
}

static void RememberFullScreenSize(const DXUTDeviceSettings* settings)
{
    uint32_t width = DXUTGetBackBufferWidthFromDS_00434A40(settings);
    DXUTState_t_SetFullScreenBackBufferWidthAtModeChange_00401810(GetDXUTState_0043189B(), width);
    uint32_t height = DXUTGetBackBufferHeightFromDS_0041F380(settings);
    DXUTState_t_SetFullScreenBackBufferHeightAtModeChange_00401850(GetDXUTState_0043189B(), height);
}

static void RememberWindowSize(const DXUTDeviceSettings* settings)
{
    uint32_t width = DXUTGetBackBufferWidthFromDS_00434A40(settings);
    DXUTState_t_SetWindowBackBufferWidthAtModeChange_00401890(GetDXUTState_0043189B(), width);
    uint32_t height = DXUTGetBackBufferHeightFromDS_0041F380(settings);
    DXUTState_t_SetWindowBackBufferHeightAtModeChange_004018D0(GetDXUTState_0043189B(), height);
}

static inline int32_t WindowHasMenu()
{
    return DXUTState_t_GetMenu_007A5660(GetDXUTState_0043189B()) != nullptr ? 1 : 0;
}

static inline void ReadPlacement(void* window, WindowPlacement* placement)
{
    memset(placement, 0, sizeof(*placement));
    placement->length = sizeof(*placement);
    imp_GetWindowPlacement(window, placement);
}

// ---- Freeing the Direct3D 10 device -----------------------------------------------------------

// Releases everything that belongs to the Direct3D 10 device, with the application's "swap chain
// releasing" and "device destroyed" callbacks; the settings too, if asked.
// @fn 0x0040A7E0 void(s0:b)
extern "C" void DXUTCleanup3D10Environment_0040A7E0(bool releaseSettings)
{
    void* device = DXUTGetD3D10Device_007A6A80();
    if (device == nullptr) {
        return;
    }
    CallStd<void>(VFUNC(device, 0x114), device);  // ClearState

    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
    if (LockedGet(GetDXUTState_0043189B()->DeviceObjectsReset)) {
        void* releasing = LockedGet(GetDXUTState_0043189B()->D3D10SwapChainReleasingFunc);
        if (releasing != nullptr) {
            CallStd<void>(releasing,
                          DXUTState_t_GetD3D10SwapChainReleasingFuncUserContext_007A6600(GetDXUTState_0043189B()));
        }
        DXUTState_t_SetDeviceObjectsReset_004026B0(GetDXUTState_0043189B(), false);
    }

    ReleaseD3D10Views();

    if (LockedGet(GetDXUTState_0043189B()->DeviceObjectsCreated)) {
        void* destroyed = LockedGet(GetDXUTState_0043189B()->D3D10DeviceDestroyedFunc);
        if (destroyed != nullptr) {
            CallStd<void>(destroyed,
                          DXUTState_t_GetD3D10DeviceDestroyedFuncUserContext_0043AC20(GetDXUTState_0043189B()));
        }
        DXUTState_t_SetDeviceObjectsCreated_00402630(GetDXUTState_0043189B(), false);
    }
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);

    // The swap chain must not be full screen when it is released. The flag keeps the size messages
    // this causes from being handled.
    LockedSet(GetDXUTState_0043189B()->ReleasingSwapChain, true);
    void* swapChain = DXUTGetDXGISwapChain_00435F90();
    if (swapChain != nullptr) {
        CallStd<HResult>(VFUNC(swapChain, 0x28), swapChain, 0, (void*)nullptr);  // SetFullscreenState
        ReleaseInterface(swapChain);
    }
    LockedSet(GetDXUTState_0043189B()->DXGISwapChain, (void*)nullptr);
    LockedSet(GetDXUTState_0043189B()->ReleasingSwapChain, false);

    void** outputs = (void**)LockedGet(GetDXUTState_0043189B()->DXGIOutputArray);
    uint32_t outputCount = LockedGet(GetDXUTState_0043189B()->DXGIOutputArraySize);
    for (uint32_t i = 0; i < outputCount; i++) {
        if (outputs[i] != nullptr) {
            ReleaseInterface(outputs[i]);
            outputs[i] = nullptr;
        }
    }
    Mem_Free_00580EF0(outputs);
    LockedSet(GetDXUTState_0043189B()->DXGIOutputArray, (decltype(DXUTState_t::DXGIOutputArray))nullptr);
    LockedSet(GetDXUTState_0043189B()->DXGIOutputArraySize, 0u);

    void* adapter = LockedGet(GetDXUTState_0043189B()->DXGIAdapter);
    if (adapter != nullptr) {
        ReleaseInterface(adapter);
    }
    LockedSet(GetDXUTState_0043189B()->DXGIAdapter, (void*)nullptr);

    DXUTDestroyD3D10Counters_00405930();
    if (ReleaseInterface(device) > 0) {
        DXUTDisplayErrorMessage_00403011(DXUTERR_NONZEROREFCOUNT);
    }
    LockedSet(GetDXUTState_0043189B()->D3D10Device, (void*)nullptr);

    if (releaseSettings) {
        void* settings = LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
        if (settings != nullptr) {
            Mem_Free_00580EF0(settings);
        }
        LockedSet(GetDXUTState_0043189B()->CurrentDeviceSettings, (void*)nullptr);
    }

    uint32_t* backBufferDesc = LockedAddress(GetDXUTState_0043189B()->BackBufferSurfaceDesc10);
    for (int32_t i = 0; i < 5; i++) {
        backBufferDesc[i] = 0;
    }
    LockedSet(GetDXUTState_0043189B()->DeviceCreated, false);
}

// ---- Changing the device ----------------------------------------------------------------------

// Prepares the application's window before a Direct3D 9 device switches to `settings`: its style,
// menu and placement are kept when it goes full screen, and put back when it returns.
static void PrepareWindowForD3D9(const DXUTDeviceSettings* settings, const DXUTDeviceSettings* oldSettings)
{
    if (DXUTGetIsWindowedFromDS_0043C1CC(settings)) {
        if (oldSettings != nullptr && !DXUTGetIsWindowedFromDS_0043C1CC(oldSettings)) {
            RememberFullScreenSize(oldSettings);
            uint32_t style = DXUTState_t_GetWindowedStyleAtModeChange_007A56C0(GetDXUTState_0043189B());
            imp_SetWindowLongW(DXUTGetHWNDDeviceWindowed_007A6BF0(), GWL_STYLE, (int32_t)style);
        }

        // A separate full screen window is hidden; a shared one gets its menu back.
        void* fullScreenWindow = DXUTGetHWNDDeviceFullScreen_007A6B80();
        if (fullScreenWindow != DXUTGetHWNDDeviceWindowed_007A6BF0()) {
            imp_ShowWindow(DXUTGetHWNDDeviceFullScreen_007A6B80(), SW_HIDE);
        }
        fullScreenWindow = DXUTGetHWNDDeviceFullScreen_007A6B80();
        if (fullScreenWindow == DXUTGetHWNDDeviceWindowed_007A6BF0() &&
            DXUTState_t_GetMenu_007A5660(GetDXUTState_0043189B()) != nullptr) {
            void* menu = DXUTState_t_GetMenu_007A5660(GetDXUTState_0043189B());
            imp_SetMenu(DXUTGetHWNDDeviceWindowed_007A6BF0(), menu);
        }
        return;
    }

    if (oldSettings == nullptr || DXUTGetIsWindowedFromDS_0043C1CC(oldSettings)) {
        WindowPlacement* placement =
            (WindowPlacement*)DXUTState_t_GetWindowedPlacement_00425660(GetDXUTState_0043189B());
        memset(placement, 0, sizeof(*placement));
        placement->length = sizeof(*placement);
        imp_GetWindowPlacement(DXUTGetHWNDDeviceWindowed_007A6BF0(), placement);

        const uint32_t WS_EX_TOPMOST = 8;
        uint32_t extendedStyle = (uint32_t)imp_GetWindowLongW(DXUTGetHWNDDeviceWindowed_007A6BF0(), GWL_EXSTYLE);
        DXUTState_t_SetTopmostWhileWindowed_004019D0(GetDXUTState_0043189B(), (extendedStyle & WS_EX_TOPMOST) != 0);

        uint32_t style = (uint32_t)imp_GetWindowLongW(DXUTGetHWNDDeviceWindowed_007A6BF0(), GWL_STYLE);
        style &= ~(WS_MAXIMIZE | WS_MINIMIZE);
        DXUTState_t_SetWindowedStyleAtModeChange_00401950(GetDXUTState_0043189B(), style);
        if (oldSettings != nullptr) {
            RememberWindowSize(oldSettings);
        }
    }

    imp_ShowWindow(DXUTGetHWNDDeviceFullScreen_007A6B80(), SW_HIDE);
    imp_SetWindowLongW(DXUTGetHWNDDeviceFullScreen_007A6B80(), GWL_STYLE, (int32_t)(WS_POPUP | WS_SYSMENU));
    void* fullScreenWindow = DXUTGetHWNDDeviceFullScreen_007A6B80();
    if (fullScreenWindow == DXUTGetHWNDDeviceWindowed_007A6BF0()) {
        void* menu = imp_GetMenu(DXUTGetHWNDDeviceFullScreen_007A6B80());
        DXUTState_t_SetMenu_00401790(GetDXUTState_0043189B(), menu);
        imp_SetMenu(DXUTGetHWNDDeviceFullScreen_007A6B80(), nullptr);
    }

    // A maximized window makes trouble in full screen.
    WindowPlacement placement;
    ReadPlacement(DXUTGetHWNDDeviceFullScreen_007A6B80(), &placement);
    if ((placement.flags & WPF_RESTORETOMAXIMIZED) != 0) {
        placement.flags &= ~WPF_RESTORETOMAXIMIZED;
        placement.showCommand = SW_RESTORE;
        imp_SetWindowPlacement(DXUTGetHWNDDeviceFullScreen_007A6B80(), &placement);
    }
}

static inline bool IsInside(const WinRect& inner, const WinRect& outer)
{
    return inner.left >= outer.left && inner.right <= outer.right && inner.top >= outer.top &&
           inner.bottom <= outer.bottom;
}

// Whether the window must change to fit the back buffer or, if asked, the adapter's monitor.
static bool DoesWindowNeedResize(const DXUTDeviceSettings* settings, bool clipWindowToSingleAdapter)
{
    // The size of the window's inside; for a minimized one, what it will be.
    int32_t width;
    int32_t height;
    WinRect rect;
    if (imp_IsIconic(DXUTGetHWNDDeviceWindowed_007A6BF0()) != 0) {
        WindowPlacement placement;
        ReadPlacement(DXUTGetHWNDDeviceWindowed_007A6BF0(), &placement);
        if ((placement.flags & WPF_RESTORETOMAXIMIZED) != 0 && placement.showCommand == SW_SHOWMINIMIZED) {
            // It would be maximized again, and only Windows knows how big that is.
            imp_ShowWindow(DXUTGetHWNDDeviceWindowed_007A6BF0(), SW_RESTORE);
            imp_GetClientRect(DXUTGetHWNDDeviceWindowed_007A6BF0(), &rect);
            width = rect.right - rect.left;
            height = rect.bottom - rect.top;
            imp_ShowWindow(DXUTGetHWNDDeviceWindowed_007A6BF0(), SW_MINIMIZE);
        } else {
            WinRect frame = {0, 0, 0, 0};
            int32_t hasMenu = WindowHasMenu();
            uint32_t style = DXUTState_t_GetWindowedStyleAtModeChange_007A56C0(GetDXUTState_0043189B());
            imp_AdjustWindowRect(&frame, style, hasMenu);
            const WinRect& normal = placement.normalPosition;
            width = normal.right - normal.left - frame.right + frame.left;
            height = normal.bottom - normal.top - frame.bottom + frame.top;
        }
    } else {
        imp_GetClientRect(DXUTGetHWNDDeviceWindowed_007A6BF0(), &rect);
        width = rect.right - rect.left;
        height = rect.bottom - rect.top;
    }

    bool needed = false;
    if (width != (int32_t)DXUTGetBackBufferWidthFromDS_00434A40(settings) ||
        height != (int32_t)DXUTGetBackBufferHeightFromDS_0041F380(settings)) {
        needed = true;
    }

    if (clipWindowToSingleAdapter && imp_IsIconic(DXUTGetHWNDDeviceWindowed_007A6BF0()) == 0) {
        MonitorInfo info;
        info.size = sizeof(info);
        void* adapterMonitor = DXUTGetMonitorFromSettings_0040A290(settings);
        DXUTGetMonitorInfo_00436416(adapterMonitor, &info);
        void* windowMonitor = DXUTMonitorFromWindow_004142A0(DXUTGetHWND_00408620(), MONITOR_DEFAULTTOPRIMARY);
        imp_GetWindowRect(DXUTGetHWNDDeviceWindowed_007A6BF0(), &rect);
        if (!IsInside(rect, info.work)) {
            // A maximized window on the right monitor may stick out.
            if (windowMonitor != adapterMonitor || imp_IsZoomed(DXUTGetHWNDDeviceWindowed_007A6BF0()) == 0) {
                needed = true;
            }
        }
    }
    return needed;
}

// Gives the window the size of the back buffer or, if asked, as much of it as fits on the
// adapter's monitor, centred there if it would stick out.
static void ResizeWindowToBackBuffer(const DXUTDeviceSettings* settings, bool clipWindowToSingleAdapter)
{
    if (imp_IsIconic(DXUTGetHWNDDeviceWindowed_007A6BF0()) != 0) {
        imp_ShowWindow(DXUTGetHWNDDeviceWindowed_007A6BF0(), SW_RESTORE);
    }
    if (imp_IsZoomed(DXUTGetHWNDDeviceWindowed_007A6BF0()) != 0) {
        imp_ShowWindow(DXUTGetHWNDDeviceWindowed_007A6BF0(), SW_RESTORE);
    }

    if (!clipWindowToSingleAdapter) {
        WinRect rect = {0, 0, 0, 0};
        rect.right = (int32_t)DXUTGetBackBufferWidthFromDS_00434A40(settings);
        rect.bottom = (int32_t)DXUTGetBackBufferHeightFromDS_0041F380(settings);
        int32_t hasMenu = WindowHasMenu();
        uint32_t style = (uint32_t)imp_GetWindowLongW(DXUTGetHWNDDeviceWindowed_007A6BF0(), GWL_STYLE);
        imp_AdjustWindowRect(&rect, style, hasMenu);
        imp_SetWindowPos(DXUTGetHWNDDeviceWindowed_007A6BF0(), nullptr, 0, 0, rect.right - rect.left,
                         rect.bottom - rect.top, SWP_NOZORDER | SWP_NOMOVE);
        return;
    }

    MonitorInfo adapterInfo;
    adapterInfo.size = sizeof(adapterInfo);
    DXUTGetMonitorInfo_00436416(DXUTGetMonitorFromSettings_0040A290(settings), &adapterInfo);
    MonitorInfo windowInfo;  // asked for but not used
    windowInfo.size = sizeof(windowInfo);
    DXUTGetMonitorInfo_00436416(DXUTMonitorFromWindow_004142A0(DXUTGetHWND_00408620(), MONITOR_DEFAULTTOPRIMARY),
                                &windowInfo);

    const WinRect& work = adapterInfo.work;
    int32_t monitorWidth = work.right - work.left;
    int32_t monitorHeight = work.bottom - work.top;
    int32_t clientWidth = (int32_t)DXUTGetBackBufferWidthFromDS_00434A40(settings);
    int32_t clientHeight = (int32_t)DXUTGetBackBufferHeightFromDS_0041F380(settings);

    WinRect windowRect;  // not used either
    imp_GetWindowRect(DXUTGetHWNDDeviceWindowed_007A6BF0(), &windowRect);

    // DXUT means to keep the window where it is if it fits, but it tests the rectangle at 0, 0.
    WinRect rect = {0, 0, clientWidth, clientHeight};
    int32_t hasMenu = WindowHasMenu();
    uint32_t style = (uint32_t)imp_GetWindowLongW(DXUTGetHWNDDeviceWindowed_007A6BF0(), GWL_STYLE);
    imp_AdjustWindowRect(&rect, style, hasMenu);
    int32_t width = rect.right - rect.left;
    int32_t height = rect.bottom - rect.top;
    if (width > monitorWidth) {
        width = monitorWidth;
    }
    if (height > monitorHeight) {
        height = monitorHeight;
    }
    if (!IsInside(rect, work)) {
        rect.left = work.left + (monitorWidth - width) / 2;
        rect.top = work.top + (monitorHeight - height) / 2;
    }
    imp_SetWindowPos(DXUTGetHWNDDeviceWindowed_007A6BF0(), nullptr, rect.left, rect.top, width, height, SWP_NOZORDER);
}

// Changes to other device settings: resets the device if that is enough, else makes a new one,
// and fits the window to it. When this fails, it goes back to the old settings if it can. A device
// made by the application may be handed in.
// @fn 0x0040AF80 eax(s0,s1,s2,s3:b,s4:b)
extern "C" HResult DXUTChangeDevice_0040AF80(DXUTDeviceSettings* settings, void* deviceFromApp9,
                                             void* deviceFromApp10, bool forceRecreate,
                                             bool clipWindowToSingleAdapter)
{
    DXUTDeviceSettings* oldSettings =
        (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    if (settings == nullptr) {
        return RESULT_FALSE;
    }
    HResult result = settings->version == 0 ? DXUTDelayLoadD3D9_00404CD0() : DXUTDelayLoadDXGI_00404C10();
    if (result < 0) {
        return DXUTERR_NODIRECT3D;
    }

    DXUTDeviceSettings* newSettings = (DXUTDeviceSettings*)Mem_Alloc_00580ED0(sizeof(DXUTDeviceSettings));
    if (newSettings == nullptr) {
        return RESULT_OUT_OF_MEMORY;
    }
    *newSettings = *settings;

    // The application may change the settings or turn them down.
    void* modifySettings = DXUTState_t_GetModifyDeviceSettingsFunc_007A6250(GetDXUTState_0043189B());
    if (modifySettings != nullptr && deviceFromApp9 == nullptr && deviceFromApp10 == nullptr) {
        void* userContext = DXUTState_t_GetModifyDeviceSettingsFuncUserContext_004692F0(GetDXUTState_0043189B());
        if (!CallStd<bool>(modifySettings, newSettings, userContext)) {
            if (oldSettings == nullptr) {
                DXUTDisplayErrorMessage_00403011(DXUTERR_NOCOMPATIBLEDEVICES);
            }
            Mem_Free_00580EF0(newSettings);
            return RESULT_ABORT;
        }
        // The callback shut DXUT down.
        if (DXUTState_t_GetD3D9_0044BD30(GetDXUTState_0043189B()) == nullptr &&
            DXUTState_t_GetDXGIFactory_007A5530(GetDXUTState_0043189B()) == nullptr) {
            Mem_Free_00580EF0(newSettings);
            return RESULT_FALSE;
        }
    }

    DXUTState_t_SetCurrentDeviceSettings_00401350(GetDXUTState_0043189B(), newSettings);
    DXUTPause_004073A0(true, true);
    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        DXUTState_t_SetIgnoreSizeChange_00401BD0(GetDXUTState_0043189B(), true);
    }
    if (deviceFromApp9 == nullptr && deviceFromApp10 == nullptr && oldSettings == nullptr) {
        DXUTUpdateDeviceSettingsWithOverrides_00404D60(newSettings);
    }

    // A back buffer of 0 x 0 takes the size of the window.
    bool keepWindowSize = DXUTGetBackBufferWidthFromDS_00434A40(newSettings) == 0 &&
                          DXUTGetBackBufferHeightFromDS_0041F380(newSettings) == 0;

    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        PrepareWindowForD3D9(newSettings, oldSettings);
    } else if (DXUTGetIsWindowedFromDS_0043C1CC(newSettings)) {
        if (oldSettings != nullptr && !DXUTGetIsWindowedFromDS_0043C1CC(oldSettings)) {
            RememberFullScreenSize(oldSettings);
        }
    } else if (oldSettings != nullptr && DXUTGetIsWindowedFromDS_0043C1CC(oldSettings)) {
        RememberWindowSize(oldSettings);
    }

    if (!forceRecreate &&
        DXUTCanDeviceBeReset_007A6DB0(oldSettings, newSettings, deviceFromApp9, deviceFromApp10)) {
        imp_ShowWindow(DXUTGetHWNDDeviceFullScreen_007A6B80(), SW_SHOW);
        result = DXUTIsD3D9Settings_004034B0(oldSettings) ? DXUTReset3DEnvironment9_00409130()
                                                          : DXUTReset3DEnvironment10_00409A90();
        if (result == D3DERR_DEVICELOST) {
            DXUTState_t_SetDeviceLost_004033D7(GetDXUTState_0043189B(), true);
        } else if (result == DXUTERR_RESETTINGDEVICEOBJECTS || result == DXUTERR_MEDIANOTFOUND) {
            if (oldSettings != nullptr) {
                Mem_Free_00580EF0(oldSettings);
            }
            DXUTDisplayErrorMessage_00403011(result);
            DXUTShutdown_0040AE00(0);
            return result;
        } else if (result < 0) {
            // The reset failed: try again with a new device.
            DXUTState_t_SetCurrentDeviceSettings_00401350(GetDXUTState_0043189B(), oldSettings);
            if (DXUTChangeDevice_0040AF80(newSettings, deviceFromApp9, deviceFromApp10, true,
                                          clipWindowToSingleAdapter) < 0) {
                DXUTShutdown_0040AE00(0);
                return DXUTERR_CREATINGDEVICE;
            }
            DXUTPause_004073A0(false, false);
            return RESULT_OK;
        }
    } else {
        if (oldSettings != nullptr) {
            DXUTCleanup3DEnvironment_0040ADD0(false);
        }
        result = DXUTIsD3D9Settings_004034B0(newSettings) ? DXUTCreate3DEnvironment9_00408DC0(deviceFromApp9)
                                                          : DXUTCreate3DEnvironment10_00409480(deviceFromApp10);
        if (result < 0) {
            if (oldSettings != nullptr) {
                Mem_Free_00580EF0(oldSettings);
            }
            DXUTCleanup3DEnvironment_0040ADD0(true);
            DXUTDisplayErrorMessage_00403011(result);
            DXUTPause_004073A0(false, false);
            DXUTState_t_SetIgnoreSizeChange_00401BD0(GetDXUTState_0043189B(), false);
            return result;
        }
    }

    bool allowShortcutKeys =
        DXUTGetIsWindowedFromDS_0043C1CC(newSettings)
            ? DXUTState_t_GetAllowShortcutKeysWhenWindowed_004BFF30(GetDXUTState_0043189B())
            : DXUTState_t_GetAllowShortcutKeysWhenFullscreen_007A58F0(GetDXUTState_0043189B());
    DXUTAllowShortcutKeys_0042EA68(allowShortcutKeys);
    void* monitor = DXUTGetMonitorFromSettings_0040A290(newSettings);
    DXUTState_t_SetAdapterMonitor_00401710(GetDXUTState_0043189B(), monitor);
    DXUTUpdateStaticFrameStats_00407960();

    // Back from full screen: put the window where it was.
    if (oldSettings != nullptr && !DXUTGetIsWindowedFromDS_0043C1CC(oldSettings) &&
        DXUTGetIsWindowedFromDS_0043C1CC(newSettings)) {
        const WindowPlacement* placement =
            (const WindowPlacement*)DXUTState_t_GetWindowedPlacement_00425660(GetDXUTState_0043189B());
        imp_SetWindowPlacement(DXUTGetHWNDDeviceWindowed_007A6BF0(), placement);

        const intptr_t HWND_TOPMOST = -1;
        const intptr_t HWND_NOTOPMOST = -2;
        bool topmost = DXUTState_t_GetTopmostWhileWindowed_007A5720(GetDXUTState_0043189B());
        imp_SetWindowPos(DXUTGetHWNDDeviceWindowed_007A6BF0(), (void*)(topmost ? HWND_TOPMOST : HWND_NOTOPMOST), 0, 0,
                         0, 0, SWP_NOMOVE | SWP_NOREDRAW | SWP_NOSIZE);
    }

    if (DXUTGetIsWindowedFromDS_0043C1CC(newSettings) && !keepWindowSize &&
        DoesWindowNeedResize(newSettings, clipWindowToSingleAdapter)) {
        ResizeWindowToBackBuffer(newSettings, clipWindowToSingleAdapter);

        // Windows may not have made it that big: then the back buffer follows the window.
        WinRect client;
        imp_GetClientRect(DXUTGetHWNDDeviceWindowed_007A6BF0(), &client);
        if (client.right - client.left != (int32_t)DXUTGetBackBufferWidthFromDS_00434A40(newSettings) ||
            client.bottom - client.top != (int32_t)DXUTGetBackBufferHeightFromDS_0041F380(newSettings)) {
            DXUTDeviceSettings current;
            DXUTDeviceSettings fitted = *DXUTGetDeviceSettings_007A6F00(&current);
            ClearBackBufferSize(fitted);
            result = DXUTChangeDevice_0040AF80(&fitted, nullptr, nullptr, false, clipWindowToSingleAdapter);
            if (result < 0) {
                if (oldSettings != nullptr) {
                    Mem_Free_00580EF0(oldSettings);
                }
                DXUTCleanup3DEnvironment_0040ADD0(true);
                DXUTPause_004073A0(false, false);
                DXUTState_t_SetIgnoreSizeChange_00401BD0(GetDXUTState_0043189B(), false);
                return result;
            }
        }
    }

    if (imp_IsWindowVisible(DXUTGetHWND_00408620()) == 0) {
        imp_ShowWindow(DXUTGetHWND_00408620(), SW_SHOW);
    }
    // In full screen, keep the display from going to sleep.
    imp_SetThreadExecutionState(DXUTIsWindowed_004C1540() ? ES_CONTINUOUS : ES_CONTINUOUS | ES_DISPLAY_REQUIRED);

    if (oldSettings != nullptr) {
        Mem_Free_00580EF0(oldSettings);
    }
    DXUTState_t_SetIgnoreSizeChange_00401BD0(GetDXUTState_0043189B(), false);
    DXUTPause_004073A0(false, false);
    DXUTState_t_SetDeviceCreated_00402470(GetDXUTState_0043189B(), true);
    return RESULT_OK;
}

// ---- Following the window's size --------------------------------------------------------------

// Makes the Direct3D 10 swap chain's buffers as big as the window, with the application's
// "swap chain releasing" and "resized" callbacks. (00409E60, only reached from below.)
static void ResizeDXGIBuffers()
{
    if (LockedGet(GetDXUTState_0043189B()->ReleasingSwapChain)) {
        return;
    }
    void* device = DXUTGetD3D10Device_007A6A80();
    WinRect client;
    imp_GetClientRect(DXUTGetHWND_00408620(), &client);
    DXUTDeviceSettings* settings = (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);

    void* swapChain = DXUTGetDXGISwapChain_00435F90();
    int32_t fullScreen;
    CallStd<HResult>(VFUNC(swapChain, 0x2C), swapChain, &fullScreen, (void*)nullptr);  // GetFullscreenState
    settings->d3d10.windowed = fullScreen == 0 ? 1 : 0;

    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
    void* releasing = LockedGet(GetDXUTState_0043189B()->D3D10SwapChainReleasingFunc);
    if (releasing != nullptr) {
        // DXUT passes the "resized" callback's context, here and below.
        CallStd<void>(releasing, LockedGet(GetDXUTState_0043189B()->D3D10SwapChainResizedFuncUserContext));
    }
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);

    ReleaseD3D10Views();

    uint32_t flags = fullScreen != 0 ? DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH : 0;
    CallStd<HResult>(VFUNC(swapChain, 0x34), swapChain, settings->d3d10.bufferCount, 0, 0,
                     settings->d3d10.buffer.format, flags);  // ResizeBuffers

    if (!LockedGet(GetDXUTState_0043189B()->DoNotStoreNewSize)) {
        settings->d3d10.buffer.width = client.right;
        settings->d3d10.buffer.height = client.bottom;
    }
    DXUTUpdateBackBufferDesc_004076B0();
    DXUTUpdateStaticFrameStats_00407960();
    if (DXUTSetupD3D10Views_00405760(device, settings) < 0) {
        return;
    }
    DXUTSetupCursor_00407870();

    DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), true);
    const uint32_t* backBufferDesc = DXUTGetDXGIBackBufferSurfaceDesc_00492630();
    void* resized = LockedGet(GetDXUTState_0043189B()->D3D10SwapChainResizedFunc);
    HResult result = RESULT_OK;
    if (resized != nullptr) {
        void* userContext = DXUTState_t_GetD3D10SwapChainResizedFuncUserContext_004A4D00(GetDXUTState_0043189B());
        result = CallStd<HResult>(resized, device, swapChain, backBufferDesc, userContext);
    }
    DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), false);

    if (result < 0) {
        DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), true);
        releasing = DXUTState_t_GetD3D10SwapChainReleasingFunc_007A63C0(GetDXUTState_0043189B());
        if (releasing != nullptr) {
            CallStd<void>(releasing,
                          DXUTState_t_GetD3D10SwapChainResizedFuncUserContext_004A4D00(GetDXUTState_0043189B()));
        }
        DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), false);
        DXUTPause_004073A0(false, false);
        imp_PostQuitMessage(0);
    } else {
        DXUTState_t_SetDeviceObjectsReset_004026B0(GetDXUTState_0043189B(), true);
        DXUTPause_004073A0(false, false);
    }
    imp_ShowWindow(DXUTGetHWND_00408620(), SW_SHOW);
}

// If the window's inside no longer has the size of the back buffer, changes the back buffer.
// @fn 0x0042F81A void()
extern "C" void DXUTCheckForWindowSizeChange_0042F81A()
{
    if (LockedGet(GetDXUTState_0043189B()->IgnoreSizeChange)) {
        return;
    }
    if (!LockedGet(GetDXUTState_0043189B()->DeviceCreated)) {
        return;
    }
    if (DXUTIsAppRenderingWithD3D9_00403FD0() && !DXUTIsWindowed_004C1540()) {
        return;
    }

    DXUTDeviceSettings current;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&current);
    if (!DXUTIsD3D9Settings_004034B0(&settings)) {
        ResizeDXGIBuffers();
        return;
    }

    WinRect client;
    imp_GetClientRect(DXUTGetHWND_00408620(), &client);
    if ((uint32_t)client.right != DXUTGetBackBufferWidthFromDS_00434A40(&settings) ||
        (uint32_t)client.bottom != DXUTGetBackBufferHeightFromDS_0041F380(&settings)) {
        settings.d3d9.present.backBufferWidth = 0;
        if (DXUTIsD3D9Settings_004034B0(&settings)) {
            settings.d3d9.present.backBufferHeight = 0;
        } else {
            settings.d3d10.buffer.height = 0;
        }
        DXUTChangeDevice_0040AF80(&settings, nullptr, nullptr, false, false);
    }
}

// ---- The window procedure ---------------------------------------------------------------------

// Draws a frame for WM_PAINT; only happens while rendering is paused, the main loop does the rest.
static void PaintWhilePaused()
{
    if (!DXUTIsRenderingPaused_004AF140() ||
        !DXUTState_t_GetDeviceObjectsCreated_004C3930(GetDXUTState_0043189B()) ||
        !DXUTState_t_GetDeviceObjectsReset_007A5E30(GetDXUTState_0043189B())) {
        return;
    }
    double time = DXUTGetTime_00404250();
    float elapsedTime = DXUTGetElapsedTime_004042A0();

    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        void* device = GetD3DDevice_00404010();
        if (device == nullptr) {
            return;
        }
        void* render = DXUTState_t_GetD3D9FrameRenderFunc_00463E50(GetDXUTState_0043189B());
        if (render != nullptr) {
            void* userContext = DXUTState_t_GetD3D9FrameRenderFuncUserContext_007A65A0(GetDXUTState_0043189B());
            CallStd<void>(render, device, time, elapsedTime, userContext);
        }
        HResult result = CallStd<HResult>(VFUNC(device, 0x44), device, (const void*)nullptr, (const void*)nullptr,
                                          (void*)nullptr, (const void*)nullptr);  // Present
        if (result == D3DERR_DEVICELOST) {
            DXUTState_t_SetDeviceLost_004033D7(GetDXUTState_0043189B(), true);
        } else if (result == D3DERR_DRIVERINTERNALERROR) {
            // The driver may recover after a reset.
            DXUTState_t_SetDeviceLost_004033D7(GetDXUTState_0043189B(), true);
        }
        return;
    }

    void* device = DXUTGetD3D10Device_007A6A80();
    if (device == nullptr) {
        return;
    }
    void* render = DXUTState_t_GetD3D10FrameRenderFunc_00464030(GetDXUTState_0043189B());
    if (render != nullptr && !DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
        void* userContext = DXUTState_t_GetD3D10FrameRenderFuncUserContext_007A6660(GetDXUTState_0043189B());
        CallStd<void>(render, device, time, elapsedTime, userContext);
    }
    if (!DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
        // DXUT picks the sync interval here and then does not use it.
        DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B());
    }
    void* swapChain = DXUTGetDXGISwapChain_00435F90();
    const DXUTDeviceSettings* settings =
        (const DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B());
    HResult result =
        CallStd<HResult>(VFUNC(swapChain, 0x20), swapChain, 0, settings->d3d10.presentFlags);  // Present
    if (result == DXGI_STATUS_OCCLUDED) {
        DXUTState_t_SetRenderingOccluded_0041C9C6(GetDXUTState_0043189B(), true);
    } else if (result >= 0 && DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
        DXUTState_t_SetRenderingOccluded_0041C9C6(GetDXUTState_0043189B(), false);
    }
}

// WM_SIZE: pauses while the window is minimized and follows its new size.
static void HandleSizeMessage(word_t sizeType)
{
    const word_t SIZE_RESTORED = 0;
    const word_t SIZE_MINIMIZED = 1;
    const word_t SIZE_MAXIMIZED = 2;

    if (sizeType == SIZE_MINIMIZED) {
        DXUTPause_004073A0(true, true);
        DXUTState_t_SetMinimized_0042EBE6(GetDXUTState_0043189B(), true);
        DXUTState_t_SetMaximized_00401AD0(GetDXUTState_0043189B(), false);
        return;
    }

    WinRect client;
    imp_GetClientRect(DXUTGetHWND_00408620(), &client);
    if (client.top == 0 && client.bottom == 0) {
        return;  // still minimized, whatever the message says
    }

    if (sizeType == SIZE_MAXIMIZED) {
        if (DXUTState_t_GetMinimized_007A5780(GetDXUTState_0043189B())) {
            DXUTPause_004073A0(false, false);
        }
        DXUTState_t_SetMinimized_0042EBE6(GetDXUTState_0043189B(), false);
        DXUTState_t_SetMaximized_00401AD0(GetDXUTState_0043189B(), true);
    } else if (sizeType == SIZE_RESTORED) {
        if (DXUTState_t_GetMaximized_007A57E0(GetDXUTState_0043189B())) {
            DXUTState_t_SetMaximized_00401AD0(GetDXUTState_0043189B(), false);
        } else if (DXUTState_t_GetMinimized_007A5780(GetDXUTState_0043189B())) {
            DXUTPause_004073A0(false, false);
            DXUTState_t_SetMinimized_0042EBE6(GetDXUTState_0043189B(), false);
        } else if (DXUTState_t_GetInSizeMove_007A5F70(GetDXUTState_0043189B())) {
            return;  // the user is dragging the frame; WM_EXITSIZEMOVE comes later
        }
    } else {
        return;
    }
    DXUTCheckForWindowSizeChange_0042F81A();
    DXUTCheckForWindowChangingMonitors_0040BF70();
}

// WM_ACTIVATEAPP: a full screen application pauses while another one is in front.
static void HandleActivateMessage(word_t activated)
{
    if (activated == 1) {
        if (DXUTIsActive_007A6CE0()) {
            return;
        }
        DXUTState_t_SetActive_00402730(GetDXUTState_0043189B(), true);
        DXUTEnableXInput_00414650(true);
        if (DXUTState_t_GetMinimizedWhileFullscreen_007A5830(GetDXUTState_0043189B())) {
            // Direct3D 10 (DXGI) handles this case itself.
            if (DXUTIsD3D9Settings_004034B0((const DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(
                    GetDXUTState_0043189B()))) {
                DXUTPause_004073A0(false, false);
            }
            DXUTState_t_SetMinimizedWhileFullscreen_00401B50(GetDXUTState_0043189B(), false);
        }
        bool allowShortcutKeys =
            DXUTIsWindowed_004C1540()
                ? DXUTState_t_GetAllowShortcutKeysWhenWindowed_004BFF30(GetDXUTState_0043189B())
                : DXUTState_t_GetAllowShortcutKeysWhenFullscreen_007A58F0(GetDXUTState_0043189B());
        DXUTAllowShortcutKeys_0042EA68(allowShortcutKeys);
    } else if (activated == 0) {
        if (!DXUTIsActive_007A6CE0()) {
            return;
        }
        DXUTState_t_SetActive_00402730(GetDXUTState_0043189B(), false);
        DXUTEnableXInput_00414650(false);
        if (!DXUTIsWindowed_004C1540()) {
            imp_ClipCursor(nullptr);
            if (DXUTIsD3D9Settings_004034B0((const DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(
                    GetDXUTState_0043189B()))) {
                DXUTPause_004073A0(true, true);
            }
            DXUTState_t_SetMinimizedWhileFullscreen_00401B50(GetDXUTState_0043189B(), true);
        }
        DXUTAllowShortcutKeys_0042EA68(true);
    }
}

// Notes the state of a key and tells the application's keyboard callback.
static void HandleKeyMessage(uint32_t message, word_t wParam, word_t lParam)
{
    bool keyDown = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
    bool altDown = (lParam & 0x20000000) != 0;

    bool* keys = LockedAddress(GetDXUTState_0043189B()->Keys);
    keys[(uint8_t)wParam] = keyDown;

    void* keyboardFunc = LockedGet(GetDXUTState_0043189B()->KeyboardFunc);
    if (keyboardFunc != nullptr) {
        void* userContext = LockedGet(AT(void*, GetDXUTState_0043189B(), 0x3B8));
        CallStd<void>(keyboardFunc, (uint32_t)wParam, keyDown, altDown, userContext);
    }
}

// Notes the state of the mouse buttons and tells the application's mouse callback.
static void HandleMouseMessage(void* window, uint32_t message, word_t wParam, word_t lParam)
{
    int32_t x = (int16_t)lParam;
    int32_t y = (int16_t)((uint32_t)lParam >> 16);
    int32_t wheelDelta = 0;
    if (message == WM_MOUSEWHEEL) {
        // Only this message counts from the corner of the screen.
        WinPoint point = {x, y};
        imp_ScreenToClient(window, &point);
        x = point.x;
        y = point.y;
        wheelDelta = (int16_t)((uint32_t)wParam >> 16);
    }

    bool leftDown = (wParam & 0x01) != 0;
    bool rightDown = (wParam & 0x02) != 0;
    bool middleDown = (wParam & 0x10) != 0;
    bool side1Down = (wParam & 0x20) != 0;
    bool side2Down = (wParam & 0x40) != 0;

    bool* buttons = LockedAddress(GetDXUTState_0043189B()->MouseButtons);
    buttons[0] = leftDown;
    buttons[1] = middleDown;
    buttons[2] = rightDown;
    buttons[3] = side1Down;
    buttons[4] = side2Down;

    void* mouseFunc = LockedGet(GetDXUTState_0043189B()->MouseFunc);
    if (mouseFunc != nullptr) {
        void* userContext = LockedGet(AT(void*, GetDXUTState_0043189B(), 0x3BC));
        CallStd<void>(mouseFunc, leftDown, rightDown, middleDown, side1Down, side2Down, wheelDelta, x, y, userContext);
    }
}

// The window procedure of the game's window. The application's keyboard, mouse and message
// callbacks come first; the last one may keep DXUT from handling the message.
// @fn 0x0040C290 eax(s0,s1,s2,s3)
extern "C" word_t DXUTStaticWndProc_0040C290(void* window, uint32_t message, word_t wParam, word_t lParam)
{
    const word_t VK_RETURN = 0x0D;
    const word_t VK_PAUSE = 0x13;
    const word_t VK_ESCAPE = 0x1B;
    const word_t VK_F10 = 0x79;

    if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN || message == WM_KEYUP || message == WM_SYSKEYUP) {
        HandleKeyMessage(message, wParam, lParam);
    }

    // All the buttons and the wheel; plain movement only if the application wants it.
    if ((message >= WM_LBUTTONDOWN && message <= WM_XBUTTONDBLCLK) ||
        (DXUTState_t_GetNotifyOnMouseMove_007A5F00(GetDXUTState_0043189B()) && message == WM_MOUSEMOVE)) {
        HandleMouseMessage(window, message, wParam, lParam);
    }

    void* messageFunc = LockedGet(GetDXUTState_0043189B()->WindowMsgFunc);
    if (messageFunc != nullptr) {
        bool noFurtherProcessing = false;
        void* userContext = LockedGet(AT(void*, GetDXUTState_0043189B(), 0x3C0));
        word_t result =
            CallStd<word_t>(messageFunc, window, message, wParam, lParam, &noFurtherProcessing, userContext);
        if (noFurtherProcessing) {
            return result;
        }
    }

    switch (message) {
    case WM_PAINT:
        PaintWhilePaused();
        break;

    case WM_SIZE:
        HandleSizeMessage(wParam);
        break;

    case WM_GETMINMAXINFO: {
        MinMaxInfo* info = (MinMaxInfo*)lParam;
        info->minTrackSize.x = 200;
        info->minTrackSize.y = 200;
        break;
    }

    case WM_ENTERSIZEMOVE:
        DXUTPause_004073A0(true, true);
        DXUTState_t_SetInSizeMove_00402870(GetDXUTState_0043189B(), true);
        break;

    case WM_EXITSIZEMOVE:
        DXUTPause_004073A0(false, false);
        DXUTCheckForWindowSizeChange_0042F81A();
        DXUTCheckForWindowChangingMonitors_0040BF70();
        DXUTState_t_SetInSizeMove_00402870(GetDXUTState_0043189B(), false);
        break;

    case WM_MOUSEMOVE:
        // In full screen the device draws the cursor itself.
        if (DXUTIsActive_007A6CE0() && !DXUTIsWindowed_004C1540() && DXUTIsAppRenderingWithD3D9_00403FD0()) {
            void* device = GetD3DDevice_00404010();
            if (device != nullptr) {
                WinPoint cursor;
                imp_GetCursorPos(&cursor);
                CallStd<void>(VFUNC(device, 0x2C), device, cursor.x, cursor.y, 0);  // SetCursorPosition
            }
        }
        break;

    case WM_SETCURSOR:
        if (DXUTIsActive_007A6CE0() && !DXUTIsWindowed_004C1540()) {
            if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
                void* device = GetD3DDevice_00404010();
                if (device != nullptr && DXUTState_t_GetShowCursorWhenFullScreen_007A5BE0(GetDXUTState_0043189B())) {
                    CallStd<int32_t>(VFUNC(device, 0x30), device, 1);  // ShowCursor
                }
            } else if (!DXUTState_t_GetShowCursorWhenFullScreen_007A5BE0(GetDXUTState_0043189B())) {
                imp_SetCursor(nullptr);
            }
            return 1;  // Windows must not set the cursor of the window class
        }
        break;

    case WM_ACTIVATEAPP:
        HandleActivateMessage(wParam);
        break;

    case WM_ENTERMENULOOP:
        DXUTPause_004073A0(true, true);
        break;

    case WM_EXITMENULOOP:
        DXUTPause_004073A0(false, false);
        break;

    case WM_MENUCHAR:
        return 0x10000;  // MNC_CLOSE: no beep for Alt with a key the menu does not have

    case WM_NCHITTEST:
        if (!DXUTIsWindowed_004C1540()) {
            return 1;  // HTCLIENT, so that the menu cannot be opened in full screen
        }
        break;

    case WM_POWERBROADCAST: {
        const word_t PBT_APMQUERYSUSPEND = 0;
        const word_t PBT_APMRESUMESUSPEND = 7;
        if (wParam == PBT_APMQUERYSUSPEND) {
            return 1;
        }
        if (wParam == PBT_APMRESUMESUSPEND) {
            // The clock ran on while the computer slept.
            CDXUTTimer_t_Reset_007A9370(DXUTGetGlobalTimer_00416D1C());
            DXUTState_t_SetLastStatsUpdateTime_00401D10(GetDXUTState_0043189B(), 0.0);
            return 1;
        }
        break;
    }

    case WM_SYSCOMMAND: {
        const word_t SC_SIZE = 0xF000;
        const word_t SC_MOVE = 0xF010;
        const word_t SC_MAXIMIZE = 0xF030;
        const word_t SC_KEYMENU = 0xF100;
        word_t command = wParam & 0xFFF0;
        if (command == SC_MOVE || command == SC_SIZE || command == SC_MAXIMIZE || command == SC_KEYMENU) {
            if (!DXUTIsWindowed_004C1540()) {
                return 0;
            }
        }
        break;
    }

    case WM_SYSKEYDOWN:
        // Alt-Enter switches between window and full screen.
        if (wParam == VK_RETURN && DXUTState_t_GetHandleAltEnter_00479520(GetDXUTState_0043189B()) &&
            DXUTHasD3D9Device_007A6D40() && (lParam & 0x20000000) != 0) {
            if (DXUTCallAllowToggleFullScreen_00403F80()) {
                DXUTPause_004073A0(true, true);
                DXUTToggleFullScreen_0040BBD0();
                DXUTPause_004073A0(false, false);
            }
            return 0;
        }
        break;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            if (DXUTState_t_GetHandleEscape_007A5AD0(GetDXUTState_0043189B())) {
                imp_SendMessageW(window, WM_CLOSE, 0, 0);
            }
        } else if (wParam == VK_PAUSE) {
            if (DXUTState_t_GetHandlePause_007A5B30(GetDXUTState_0043189B())) {
                DXUTPause_004073A0(!DXUTIsTimePaused_007A6C70(), false);
            }
        }
        break;

    case WM_CLOSE: {
        void* menu = imp_GetMenu(window);
        if (menu != nullptr) {
            imp_DestroyMenu(menu);
        }
        imp_DestroyWindow(window);
        imp_UnregisterClassW(u"Direct3DWindowClass", nullptr);
        DXUTState_t_SetHWNDFocus_00401650(GetDXUTState_0043189B(), nullptr);
        DXUTState_t_SetHWNDDeviceFullScreen_00401690(GetDXUTState_0043189B(), nullptr);
        DXUTState_t_SetHWNDDeviceWindowed_004016D0(GetDXUTState_0043189B(), nullptr);
        return 0;
    }

    case WM_DESTROY:
        imp_PostQuitMessage(0);
        break;
    }

    if (!LockedGet(GetDXUTState_0043189B()->CallDefWindowProc)) {
        return 0;
    }
    // Without a menu, F10 would only make the window wait for a menu key.
    if (LockedGet(GetDXUTState_0043189B()->Menu) == nullptr &&
        (message == WM_SYSKEYDOWN || message == WM_SYSKEYUP) && wParam == VK_F10) {
        return 0;
    }
    return imp_DefWindowProcW(window, message, wParam, lParam);
}
