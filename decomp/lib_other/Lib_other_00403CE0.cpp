// DXUT, Microsoft's Direct3D sample framework: looking up adapters and outputs, resetting the
// Direct3D 10 swap chain and its views, pausing, timers, the cursor, statistics texts, the
// error message box and the shutdown.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10EnumOutputInfo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/CDXUTTimer_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_FAIL = (HResult)0x80004005;
static const HResult RESULT_OUT_OF_MEMORY = (HResult)0x8007000E;
static const HResult RESULT_INVALID_ARGUMENT = (HResult)0x80070057;

// DXUT's own errors, each with its message in DXUTDisplayErrorMessage.
static const uint32_t DXUTERR_NODIRECT3D = 0x80040901;
static const uint32_t DXUTERR_NOCOMPATIBLEDEVICES = 0x80040902;
static const uint32_t DXUTERR_MEDIANOTFOUND = 0x80040903;
static const uint32_t DXUTERR_NONZEROREFCOUNT = 0x80040904;
static const uint32_t DXUTERR_CREATINGDEVICE = 0x80040905;
static const uint32_t DXUTERR_RESETTINGDEVICE = 0x80040906;
static const uint32_t DXUTERR_CREATINGDEVICEOBJECTS = 0x80040907;
static const uint32_t DXUTERR_RESETTINGDEVICEOBJECTS = 0x80040908;
static const uint32_t DXUTERR_DEVICEREMOVED = 0x8004090A;

// D3D10_DRIVER_TYPE
enum D3D10DriverType {
    D3D10_DRIVER_TYPE_HARDWARE = 0,
    D3D10_DRIVER_TYPE_REFERENCE = 1,
    D3D10_DRIVER_TYPE_SOFTWARE = 3,
};

struct WinRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
};

// MONITORINFOEXW
struct MonitorInfoEx {
    uint32_t size;
    WinRect monitor;
    WinRect work;
    uint32_t flags;
    wchar16 deviceName[32];
};
MH2_SIZE(MonitorInfoEx, 0x68);

// The Direct3D 9 half of the device settings, with its D3DPRESENT_PARAMETERS.
struct DXUTD3D9DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t deviceType;
    uint32_t adapterFormat;
    uint32_t behaviorFlags;
    uint32_t presentParameters[14];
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

// DXGI_SWAP_CHAIN_DESC
struct DxgiSwapChainDesc {
    DxgiMode buffer;
    uint32_t sampleCount;
    uint32_t sampleQuality;
    uint32_t bufferUsage;
    uint32_t bufferCount;
    void* outputWindow;
    int32_t windowed;
    uint32_t swapEffect;
    uint32_t flags;
};
MH2_SIZE(DxgiSwapChainDesc, 0x3C);

struct DXUTD3D10DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t driverType;
    int32_t output;
    DxgiSwapChainDesc swapChain;
    uint32_t createFlags;
    uint32_t syncInterval;
    uint32_t presentFlags;
    bool autoCreateDepthStencil;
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

// DXGI_OUTPUT_DESC
struct DxgiOutputDesc {
    wchar16 deviceName[32];
    WinRect desktopCoordinates;
    int32_t attachedToDesktop;
    int32_t rotation;
    void* monitor;
};
MH2_SIZE(DxgiOutputDesc, 0x5C);

// D3D10_TEXTURE2D_DESC
struct D3D10Texture2DDesc {
    uint32_t width;
    uint32_t height;
    uint32_t mipLevels;
    uint32_t arraySize;
    uint32_t format;
    uint32_t sampleCount;
    uint32_t sampleQuality;
    uint32_t usage;
    uint32_t bindFlags;
    uint32_t cpuAccessFlags;
    uint32_t miscFlags;
};
MH2_SIZE(D3D10Texture2DDesc, 0x2C);

static const uint32_t D3D10_BIND_DEPTH_STENCIL = 0x40;

// D3D10_VIEWPORT
struct D3D10Viewport {
    int32_t topLeftX;
    int32_t topLeftY;
    uint32_t width;
    uint32_t height;
    float minDepth;
    float maxDepth;
};
MH2_SIZE(D3D10Viewport, 0x18);

// D3D10_DEPTH_STENCIL_VIEW_DESC; the words after mipSlice are for texture arrays.
struct D3D10DepthStencilViewDesc {
    uint32_t format;
    uint32_t viewDimension;
    uint32_t mipSlice;
    uint32_t firstArraySlice;
    uint32_t arraySize;
};
MH2_SIZE(D3D10DepthStencilViewDesc, 0x14);

static const uint32_t D3D10_DSV_DIMENSION_TEXTURE2D = 3;
static const uint32_t D3D10_DSV_DIMENSION_TEXTURE2DMS = 5;

struct DXUTTimer {
    void* callback;
    void* userContext;
    float timeoutInSecs;
    float countdown;
    uint32_t enabled;  // a bool; the padding is copied with it
    uint32_t id;
};
MH2_SIZE(DXUTTimer, 0x18);

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<DXUTTimer>, 0xC);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];            // CRITICAL_SECTION
extern const uint8_t g_IID_ID3D10Texture2D_00638B60[];  // GUID

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
void* imp_SetCursor(void* cursor);
uint32_t imp_GetClassLongW(void* window, int32_t index);
int32_t imp_GetWindowRect(void* window, WinRect* rect);
int32_t imp_GetClientRect(void* window, WinRect* rect);
int32_t imp_ClipCursor(const WinRect* rect);
int32_t imp_GetSystemMetrics(int32_t index);
int32_t imp_MessageBoxW(void* window, const wchar16* text, const wchar16* caption, uint32_t type);
word_t imp_SendMessageW(void* window, uint32_t message, word_t wParam, word_t lParam);

// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);
// @abi 0x00617CD5 eax(s0,s1,s2)
int32_t _wcsncmp_00617CD5(const wchar16* a, const wchar16* b, uint32_t count);
// @abi 0x004CC900 eax(s0,s1,s2)
HResult StringCopyWorkerW_004CC900(wchar16* out, uint32_t size, const wchar16* text);
// @abi 0x004AE450 eax(s0,s1,s2)
HResult StringCchPrintfW_004AE450(wchar16* out, uint32_t size, const wchar16* format, ...);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x007A62B0 eax(ecx)
void* DXUTState_t_GetD3D9DeviceResetFunc_007A62B0(DXUTState_t* self);
// @abi 0x007A6310 eax(ecx)
void* DXUTState_t_GetD3D9DeviceLostFunc_007A6310(DXUTState_t* self);
// @abi 0x004315F0 eax(ecx)
void* DXUTState_t_GetD3D9DeviceDestroyedFunc_004315F0(DXUTState_t* self);
// @abi 0x00463E50 eax(ecx)
void* DXUTState_t_GetD3D9FrameRenderFunc_00463E50(DXUTState_t* self);
// @abi 0x007A6360 eax(ecx)
void* DXUTState_t_GetD3D10SwapChainResizedFunc_007A6360(DXUTState_t* self);
// @abi 0x00464030 eax(ecx)
void* DXUTState_t_GetD3D10FrameRenderFunc_00464030(DXUTState_t* self);
// @abi 0x007A63C0 eax(ecx)
void* DXUTState_t_GetD3D10SwapChainReleasingFunc_007A63C0(DXUTState_t* self);
// @abi 0x007A6420 eax(ecx)
void* DXUTState_t_GetD3D10DeviceDestroyedFunc_007A6420(DXUTState_t* self);
// @abi 0x00401550 void(ecx,s0)
void DXUTState_t_SetD3D10RenderTargetView_00401550(DXUTState_t* self, void* value);
// @abi 0x00401490 void(ecx,s0)
void DXUTState_t_SetD3D10DepthStencil_00401490(DXUTState_t* self, void* value);
// @abi 0x004014D0 void(ecx,s0)
void DXUTState_t_SetD3D10DepthStencilView_004014D0(DXUTState_t* self, void* value);
// @abi 0x007A5590 eax(ecx)
void* DXUTState_t_GetD3D10DepthStencilView_007A5590(DXUTState_t* self);
// @abi 0x007A5BE0 al(ecx)
bool DXUTState_t_GetShowCursorWhenFullScreen_007A5BE0(DXUTState_t* self);
// @abi 0x007A5B90 al(ecx)
bool DXUTState_t_GetClipCursorWhenFullScreen_007A5B90(DXUTState_t* self);
// @abi 0x00401D90 void(ecx,s0)
void DXUTState_t_SetFPS_00401D90(DXUTState_t* self, float value);
// @abi 0x00401D10 void(ecx,s0:2)
void DXUTState_t_SetLastStatsUpdateTime_00401D10(DXUTState_t* self, double value);
// @abi 0x00401D50 void(ecx,s0)
void DXUTState_t_SetLastStatsUpdateFrames_00401D50(DXUTState_t* self, uint32_t value);
// @abi 0x00401610 void(ecx,s0:b)
void DXUTState_t_SetDoNotStoreNewSize_00401610(DXUTState_t* self, bool value);

// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x007A6A80 eax()
void* DXUTGetD3D10Device_007A6A80();
// @abi 0x00435F90 eax()
void* DXUTGetDXGISwapChain_00435F90();
// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x00403FD0 al()
bool DXUTIsAppRenderingWithD3D9_00403FD0();
// @abi 0x004C1540 al()
bool DXUTIsWindowed_004C1540();
// @abi 0x007A6B80 eax()
void* DXUTGetHWNDDeviceFullScreen_007A6B80();
// @abi 0x00408620 eax()
void* DXUTGetHWND_00408620();
// @abi 0x004ABE00 eax()
wchar16* DXUTGetWindowTitle_004ABE00();
// @abi 0x004042A0 st0()
float DXUTGetElapsedTime_004042A0();
// @abi 0x00416D1C eax()
CDXUTTimer_t* DXUTGetGlobalTimer_00416D1C();
// @abi 0x00449820 void(ecx)
void CDXUTTimer_t_Stop_00449820(CDXUTTimer_t* self);
// @abi 0x00454090 void(ecx)
void CDXUTTimer_t_Start_00454090(CDXUTTimer_t* self);
// @abi 0x004B6A33 eax(ecx,s0,s1)
HResult CGrowableArray_t_SetAt_004B6A33(GrowableArray<DXUTTimer>* self, int32_t index, const DXUTTimer* value);

// @abi 0x00436416 eax(s0,s1)
int32_t DXUTGetMonitorInfo_00436416(void* monitor, MonitorInfoEx* info);
// @abi 0x004AE6E0 eax(s0:b)
CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force);
// @abi 0x0042CD4C eax(s0:b,s1:b)
CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats);
// @abi 0x0040E680 eax(ecx)
void* CD3D9Enumeration_t_GetAdapterInfoList_0040E680(CD3D9Enumeration_t* self);
// @abi 0x0040EA20 eax(ecx)
void* CD3D10Enumeration_t_GetAdapterInfoList_0040EA20(CD3D10Enumeration_t* self);
// @abi 0x0044AD80 eax(ecx,s0,s1,s2,s3,s4)
CD3D10DeviceCombo_t* CD3D10Enumeration_t_GetDeviceSettingsCombo_0044AD80(CD3D10Enumeration_t* self,
                                                                       int32_t adapterOrdinal, int32_t driverType,
                                                                       int32_t output, int32_t backBufferFormat,
                                                                       int32_t windowed);

// @abi 0x00403690 eax(s0,s1,s2:b)
HResult DXUTSetD3D9DeviceCursor_00403690(void* device, void* cursor, bool addWatermark);
// @abi 0x0040ADD0 void(s0:b)
void DXUTCleanup3DEnvironment_0040ADD0(bool releaseSettings);
// @abi 0x0042EA68 void(s0:b)
void DXUTAllowShortcutKeys_0042EA68(bool allow);
// @abi 0x007A9250 al()
bool DXUTReLaunchMediaCenter_007A9250();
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

#define DXUT_MISC_H u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h"

// CGrowableArray::GetAt; a bad index is reported, then used all the same.
template <class T> static inline T& ElementAt(const GrowableArray<T>& list, int32_t index)
{
    if (index < 0 || index >= list.size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", DXUT_MISC_H, 0x58);
    }
    return list.data[index];
}

// The headers keep the list members as plain words.
static inline const GrowableArray<CD3D10EnumOutputInfo_t*>& OutputsOf(const CD3D10EnumAdapterInfo_t* adapter)
{
    return *(const GrowableArray<CD3D10EnumOutputInfo_t*>*)adapter->OutputInfoList;
}

static inline const GrowableArray<CD3D10EnumAdapterInfo_t*>& EnumeratedD3D10Adapters()
{
    CD3D10Enumeration_t* enumeration = DXUTGetD3D10Enumeration_0042CD4C(false, false);
    return *(const GrowableArray<CD3D10EnumAdapterInfo_t*>*)CD3D10Enumeration_t_GetAdapterInfoList_0040EA20(enumeration);
}

static inline void ReleaseInterface(void* object)
{
    CallStd<uint32_t>(VFUNC(object, 0x08), object);  // Release
}

// StringCchCat: appends to a text in a buffer of `size` characters.
static void AppendText(wchar16* text, uint32_t size, const wchar16* more)
{
    uint32_t length = 0;
    while (length < size && text[length] != 0) {
        length++;
    }
    if (length < size) {
        StringCopyWorkerW_004CC900(text + length, size - length, more);
    }
}

// ---- Adapters and outputs ---------------------------------------------------------------------

// Finds the Direct3D 10 output that shows its picture on the monitor.
// @fn 0x00403CE0 eax(s0,s1)
extern "C" HResult DXUTGetOutputOrdinalFromMonitor_00403CE0(void* monitor, int32_t* outputOrdinal)
{
    MonitorInfoEx info;  // filled in, never used
    info.size = sizeof(info);
    DXUTGetMonitorInfo_00436416(monitor, &info);

    const GrowableArray<CD3D10EnumAdapterInfo_t*>& adapters = EnumeratedD3D10Adapters();
    for (int32_t i = 0; i < adapters.size; i++) {
        const GrowableArray<CD3D10EnumOutputInfo_t*>& outputs = OutputsOf(ElementAt(adapters, i));
        for (int32_t j = 0; j < outputs.size; j++) {
            CD3D10EnumOutputInfo_t* output = ElementAt(outputs, j);
            DxgiOutputDesc desc;
            CallStd<HResult>(VFUNC(output->DXGIOutput, 0x1C), output->DXGIOutput, &desc);  // GetDesc
            if (monitor == desc.monitor) {
                *outputOrdinal = output->Output;
                return RESULT_OK;
            }
        }
    }
    return RESULT_FAIL;
}

// Finds the adapter that drives the monitor, with the Direct3D version in use.
// @fn 0x0040A2E0 eax(s0,s1)
extern "C" HResult DXUTGetAdapterOrdinalFromMonitor_0040A2E0(void* monitor, int32_t* adapterOrdinal)
{
    *adapterOrdinal = 0;
    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        CD3D9Enumeration_t* enumeration = DXUTGetD3D9Enumeration_004AE6E0(false);
        void* d3d9 = DXUTGetD3D9Object_0041E650();
        const GrowableArray<CD3D9EnumAdapterInfo_t*>& adapters =
            *(const GrowableArray<CD3D9EnumAdapterInfo_t*>*)CD3D9Enumeration_t_GetAdapterInfoList_0040E680(enumeration);
        for (int32_t i = 0; i < adapters.size; i++) {
            CD3D9EnumAdapterInfo_t* adapter = ElementAt(adapters, i);
            // GetAdapterMonitor
            if (CallStd<void*>(VFUNC(d3d9, 0x3C), d3d9, adapter->AdapterOrdinal) == monitor) {
                *adapterOrdinal = adapter->AdapterOrdinal;
                return RESULT_OK;
            }
        }
    } else {
        MonitorInfoEx info;
        info.size = sizeof(info);
        DXUTGetMonitorInfo_00436416(monitor, &info);

        const GrowableArray<CD3D10EnumAdapterInfo_t*>& adapters = EnumeratedD3D10Adapters();
        for (int32_t i = 0; i < adapters.size; i++) {
            CD3D10EnumAdapterInfo_t* adapter = ElementAt(adapters, i);
            const GrowableArray<CD3D10EnumOutputInfo_t*>& outputs = OutputsOf(adapter);
            for (int32_t j = 0; j < outputs.size; j++) {
                const DxgiOutputDesc* desc = (const DxgiOutputDesc*)ElementAt(outputs, j)->Desc;
                if (_wcsncmp_00617CD5(desc->deviceName, info.deviceName, 32) == 0) {
                    *adapterOrdinal = adapter->AdapterOrdinal;
                    return RESULT_OK;
                }
            }
        }
    }
    return RESULT_FAIL;
}

// ---- Lists and timers -------------------------------------------------------------------------

// Makes room for `size` timers, at least doubling the storage; size 0 frees it.
// @fn 0x00403B90 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_SetSizeInternal_00403B90(GrowableArray<DXUTTimer>* self, int32_t size)
{
    if (size < 0) {
        _wassert_00616F0C(u"false", DXUT_MISC_H, 0x149);
        return RESULT_INVALID_ARGUMENT;
    }
    if (size == 0) {
        if (self->data != nullptr) {
            free(self->data);
            self->data = nullptr;
        }
        self->maxSize = 0;
        self->size = 0;
        return RESULT_OK;
    }
    if (self->data == nullptr || size > self->maxSize) {
        uint32_t oldMax = (uint32_t)self->maxSize;
        uint32_t growBy = oldMax != 0 ? oldMax : 16;
        if (oldMax + growBy > 0x7FFFFFFF) {
            growBy = 0x7FFFFFFF - oldMax;
        }
        int32_t grown = (int32_t)(oldMax + growBy);
        int32_t newMax = size > grown ? size : grown;
        if (0xFFFFFFFFu / (uint32_t)newMax < 0x18) {  // the byte count would overflow
            return RESULT_INVALID_ARGUMENT;
        }
        DXUTTimer* data = (DXUTTimer*)realloc(self->data, (uint32_t)newMax * sizeof(DXUTTimer));
        if (data == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
        self->data = data;
        self->maxSize = newMax;
    }
    return RESULT_OK;
}

// Counts the enabled timers down by the frame time and calls those that have run out.
// @fn 0x00407560 void()
extern "C" void DXUTHandleTimers_00407560()
{
    float elapsed = DXUTGetElapsedTime_004042A0();
    GrowableArray<DXUTTimer>* timers = (GrowableArray<DXUTTimer>*)LockedGet(GetDXUTState_0043189B()->TimerList);
    if (timers == nullptr) {
        return;
    }
    for (int32_t i = 0; i < timers->size; i++) {
        DXUTTimer timer = ElementAt(*timers, i);
        if ((uint8_t)timer.enabled == 0) {
            continue;
        }
        timer.countdown = (float)((double)timer.countdown - elapsed);
        if (timer.countdown < 0.0f) {
            CallStd<void>(timer.callback, timer.id, timer.userContext);
            // The callback may have changed the timer, so read it again.
            timer = ElementAt(*timers, i);
            timer.countdown = timer.timeoutInSecs;
        }
        CGrowableArray_t_SetAt_004B6A33(timers, i, &timer);
    }
}

// Pauses or resumes time and rendering. Both are counted, so each pause needs its own resume;
// the counts do not go below zero.
// @fn 0x004073A0 void(s0:b,s1:b)
extern "C" void DXUTPause_004073A0(bool pauseTime, bool pauseRendering)
{
    int32_t timeCount = LockedGet(GetDXUTState_0043189B()->PauseTimeCount);
    timeCount += pauseTime ? 1 : -1;
    if (timeCount < 0) {
        timeCount = 0;
    }
    LockedSet(GetDXUTState_0043189B()->PauseTimeCount, timeCount);

    int32_t renderingCount = LockedGet(GetDXUTState_0043189B()->PauseRenderingCount);
    renderingCount += pauseRendering ? 1 : -1;
    if (renderingCount < 0) {
        renderingCount = 0;
    }
    LockedSet(GetDXUTState_0043189B()->PauseRenderingCount, renderingCount);

    CDXUTTimer_t* timer = DXUTGetGlobalTimer_00416D1C();
    if (timeCount > 0) {
        CDXUTTimer_t_Stop_00449820(timer);
    } else {
        CDXUTTimer_t_Start_00454090(timer);
    }

    LockedSet(GetDXUTState_0043189B()->RenderingPaused, renderingCount > 0);
    LockedSet(GetDXUTState_0043189B()->TimePaused, timeCount > 0);

    void* pauseFunc = LockedGet(GetDXUTState_0043189B()->PauseFunc);
    if (pauseFunc != nullptr) {
        CallStd<void>(pauseFunc, pauseTime, pauseRendering);
    }
}

// Makes every frame count as the same time; the command line option overrides both arguments.
// @fn 0x00408500 void(s0:b,s1)
extern "C" void DXUTSetConstantFrameTime_00408500(bool enabled, float timePerFrame)
{
    if (LockedGet(GetDXUTState_0043189B()->OverrideConstantFrameTime)) {
        enabled = LockedGet(GetDXUTState_0043189B()->OverrideConstantFrameTime);
        timePerFrame = LockedGet(GetDXUTState_0043189B()->OverrideConstantTimePerFrame);
    }
    LockedSet(GetDXUTState_0043189B()->ConstantFrameTime, enabled);
    LockedSet(GetDXUTState_0043189B()->TimePerFrame, timePerFrame);
}

// ---- Device settings and callbacks ------------------------------------------------------------

// Whether going from the old to the new settings needs only a reset, not a new device. A device
// that is given must also be the current one.
// @fn 0x007A6DB0 al(s0,s1,s2,s3)
extern "C" bool DXUTCanDeviceBeReset_007A6DB0(const DXUTDeviceSettings* oldSettings,
                                              const DXUTDeviceSettings* newSettings, void* deviceFromApp9,
                                              void* deviceFromApp10)
{
    if (oldSettings == nullptr || oldSettings->version != newSettings->version) {
        return false;
    }
    if (newSettings->version == 0) {
        if (GetD3DDevice_00404010() == nullptr) {
            return false;
        }
        if (deviceFromApp9 != nullptr && deviceFromApp9 != GetD3DDevice_00404010()) {
            return false;
        }
        const DXUTD3D9DeviceSettings& before = oldSettings->d3d9;
        const DXUTD3D9DeviceSettings& after = newSettings->d3d9;
        return before.adapterOrdinal == after.adapterOrdinal && before.deviceType == after.deviceType &&
               before.behaviorFlags == after.behaviorFlags;
    }
    if (DXUTGetD3D10Device_007A6A80() == nullptr) {
        return false;
    }
    if (deviceFromApp10 != nullptr && deviceFromApp10 != DXUTGetD3D10Device_007A6A80()) {
        return false;
    }
    const DXUTD3D10DeviceSettings& before = oldSettings->d3d10;
    const DXUTD3D10DeviceSettings& after = newSettings->d3d10;
    return before.adapterOrdinal == after.adapterOrdinal && before.driverType == after.driverType &&
           before.createFlags == after.createFlags && before.swapChain.sampleCount == after.swapChain.sampleCount &&
           before.swapChain.sampleQuality == after.swapChain.sampleQuality;
}

// Whether the application can run on Direct3D 9: it has set one of the callbacks, unless the
// answer was forced.
// @fn 0x00405240 al()
extern "C" bool DXUTDoesAppSupportD3D9_00405240()
{
    if (LockedGet(GetDXUTState_0043189B()->UseD3DVersionOverride)) {
        return LockedGet(GetDXUTState_0043189B()->AppSupportsD3D9Override);
    }
    return LockedGet(GetDXUTState_0043189B()->IsD3D9DeviceAcceptableFunc) != nullptr ||
           LockedGet(GetDXUTState_0043189B()->D3D9DeviceCreatedFunc) != nullptr ||
           DXUTState_t_GetD3D9DeviceResetFunc_007A62B0(GetDXUTState_0043189B()) != nullptr ||
           DXUTState_t_GetD3D9DeviceLostFunc_007A6310(GetDXUTState_0043189B()) != nullptr ||
           DXUTState_t_GetD3D9DeviceDestroyedFunc_004315F0(GetDXUTState_0043189B()) != nullptr ||
           DXUTState_t_GetD3D9FrameRenderFunc_00463E50(GetDXUTState_0043189B()) != nullptr;
}

// The same question for Direct3D 10.
// @fn 0x00405360 al()
extern "C" bool DXUTDoesAppSupportD3D10_00405360()
{
    if (LockedGet(GetDXUTState_0043189B()->UseD3DVersionOverride)) {
        return LockedGet(GetDXUTState_0043189B()->AppSupportsD3D10Override);
    }
    return LockedGet(GetDXUTState_0043189B()->IsD3D10DeviceAcceptableFunc) != nullptr ||
           LockedGet(GetDXUTState_0043189B()->D3D10DeviceCreatedFunc) != nullptr ||
           DXUTState_t_GetD3D10SwapChainResizedFunc_007A6360(GetDXUTState_0043189B()) != nullptr ||
           DXUTState_t_GetD3D10FrameRenderFunc_00464030(GetDXUTState_0043189B()) != nullptr ||
           DXUTState_t_GetD3D10SwapChainReleasingFunc_007A63C0(GetDXUTState_0043189B()) != nullptr ||
           DXUTState_t_GetD3D10DeviceDestroyedFunc_007A6420(GetDXUTState_0043189B()) != nullptr;
}

// ---- Back buffer and views --------------------------------------------------------------------

// Creates the render target view of the back buffer, sets the viewport to all of it and, if the
// settings ask for one, creates a depth buffer with its view; then binds the views.
// @fn 0x00405760 eax(s0,s1)
extern "C" HResult DXUTSetupD3D10Views_00405760(void* device, const DXUTDeviceSettings* settings)
{
    void* swapChain = DXUTGetDXGISwapChain_00435F90();
    void* depthStencilView = nullptr;
    void* renderTargetView = nullptr;
    void* backBuffer;
    // GetBuffer
    HResult result = CallStd<HResult>(VFUNC(swapChain, 0x24), swapChain, 0,
                                      (const void*)g_IID_ID3D10Texture2D_00638B60, &backBuffer);
    if (result < 0) {
        return result;
    }
    D3D10Texture2DDesc backBufferDesc;
    CallStd<void>(VFUNC(backBuffer, 0x30), backBuffer, &backBufferDesc);  // GetDesc

    D3D10Viewport viewport;
    viewport.topLeftX = 0;
    viewport.topLeftY = 0;
    viewport.width = backBufferDesc.width;
    viewport.height = backBufferDesc.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    CallStd<void>(VFUNC(device, 0x78), device, 1, &viewport);  // RSSetViewports

    // CreateRenderTargetView
    result = CallStd<HResult>(VFUNC(device, 0x130), device, backBuffer, (void*)nullptr, &renderTargetView);
    if (backBuffer != nullptr) {
        ReleaseInterface(backBuffer);
        backBuffer = nullptr;
    }
    if (result < 0) {
        return result;
    }
    DXUTState_t_SetD3D10RenderTargetView_00401550(GetDXUTState_0043189B(), renderTargetView);

    if (settings->d3d10.autoCreateDepthStencil) {
        void* depthStencil = nullptr;
        D3D10Texture2DDesc depthDesc;
        depthDesc.width = backBufferDesc.width;
        depthDesc.height = backBufferDesc.height;
        depthDesc.mipLevels = 1;
        depthDesc.arraySize = 1;
        depthDesc.format = settings->d3d10.autoDepthStencilFormat;
        depthDesc.sampleCount = settings->d3d10.swapChain.sampleCount;
        depthDesc.sampleQuality = settings->d3d10.swapChain.sampleQuality;
        depthDesc.usage = 0;
        depthDesc.bindFlags = D3D10_BIND_DEPTH_STENCIL;
        depthDesc.cpuAccessFlags = 0;
        depthDesc.miscFlags = 0;
        // CreateTexture2D
        result = CallStd<HResult>(VFUNC(device, 0x124), device, &depthDesc, (void*)nullptr, &depthStencil);
        if (result < 0) {
            return result;
        }
        DXUTState_t_SetD3D10DepthStencil_00401490(GetDXUTState_0043189B(), depthStencil);

        D3D10DepthStencilViewDesc viewDesc;
        viewDesc.format = depthDesc.format;
        viewDesc.viewDimension =
            depthDesc.sampleCount > 1 ? D3D10_DSV_DIMENSION_TEXTURE2DMS : D3D10_DSV_DIMENSION_TEXTURE2D;
        viewDesc.mipSlice = 0;
        // CreateDepthStencilView
        result = CallStd<HResult>(VFUNC(device, 0x134), device, depthStencil, &viewDesc, &depthStencilView);
        if (result < 0) {
            return result;
        }
        DXUTState_t_SetD3D10DepthStencilView_004014D0(GetDXUTState_0043189B(), depthStencilView);
    }

    depthStencilView = DXUTState_t_GetD3D10DepthStencilView_007A5590(GetDXUTState_0043189B());
    CallStd<void>(VFUNC(device, 0x60), device, 1, &renderTargetView, depthStencilView);  // OMSetRenderTargets
    return result;
}

// Refreshes the state's copy of the back buffer's description; it is all zero if there is no
// back buffer.
// @fn 0x004076B0 void()
extern "C" void DXUTUpdateBackBufferDesc_004076B0()
{
    void* backBuffer;
    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        void* device = LockedGet(GetDXUTState_0043189B()->D3D9Device);
        // GetBackBuffer
        HResult result = CallStd<HResult>(VFUNC(device, 0x48), device, 0, 0, 0, &backBuffer);
        uint32_t* desc = LockedAddress(GetDXUTState_0043189B()->BackBufferSurfaceDesc9);
        for (int32_t i = 0; i < 8; i++) {
            desc[i] = 0;
        }
        if (result < 0) {
            return;
        }
        CallStd<HResult>(VFUNC(backBuffer, 0x30), backBuffer, desc);  // GetDesc
    } else {
        void* swapChain = LockedGet(GetDXUTState_0043189B()->DXGISwapChain);
        // GetBuffer
        HResult result = CallStd<HResult>(VFUNC(swapChain, 0x24), swapChain, 0,
                                          (const void*)g_IID_ID3D10Texture2D_00638B60, &backBuffer);
        uint32_t* desc = LockedAddress(GetDXUTState_0043189B()->BackBufferSurfaceDesc10);
        for (int32_t i = 0; i < 5; i++) {
            desc[i] = 0;
        }
        if (result < 0) {
            return;
        }
        D3D10Texture2DDesc texture;
        CallStd<void>(VFUNC(backBuffer, 0x30), backBuffer, &texture);  // GetDesc
        desc[0] = texture.width;
        desc[1] = texture.height;
        desc[2] = texture.format;
        desc[3] = texture.sampleCount;
        desc[4] = texture.sampleQuality;
    }
    if (backBuffer != nullptr) {
        ReleaseInterface(backBuffer);
    }
}

// Brings the Direct3D 10 swap chain in line with the current settings: window or full screen,
// and the size. Everything is paused meanwhile; after a failure it stays paused.
// @fn 0x00409A90 eax()
extern "C" HResult DXUTReset3DEnvironment10_00409A90()
{
    LockedSet(GetDXUTState_0043189B()->DeviceObjectsReset, false);
    DXUTPause_004073A0(true, true);

    DXUTDeviceSettings* settings = (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    DxgiSwapChainDesc& wanted = settings->d3d10.swapChain;
    void* swapChain = DXUTGetDXGISwapChain_00435F90();
    DxgiSwapChainDesc current;
    CallStd<HResult>(VFUNC(swapChain, 0x30), swapChain, &current);  // GetDesc

    if (wanted.windowed != 0 && current.windowed != 0) {
        WinRect client;
        imp_GetClientRect(DXUTGetHWND_00408620(), &client);
        wanted.buffer.width = client.right - client.left;
        wanted.buffer.height = client.bottom - client.top;
    }

    HResult result;
    if (current.windowed == wanted.windowed) {
        result = CallStd<HResult>(VFUNC(swapChain, 0x38), swapChain, &wanted.buffer);  // ResizeTarget
    } else if (wanted.windowed != 0) {
        result = CallStd<HResult>(VFUNC(swapChain, 0x28), swapChain, 0, (void*)nullptr);  // SetFullscreenState
    } else {
        DXUTState_t_SetDoNotStoreNewSize_00401610(GetDXUTState_0043189B(), true);
        result = CallStd<HResult>(VFUNC(swapChain, 0x28), swapChain, 1, (void*)nullptr);  // SetFullscreenState
        if (result < 0) {
            return result;  // DoNotStoreNewSize stays set
        }
        DXUTState_t_SetDoNotStoreNewSize_00401610(GetDXUTState_0043189B(), false);
        result = CallStd<HResult>(VFUNC(swapChain, 0x38), swapChain, &wanted.buffer);  // ResizeTarget
    }
    if (result < 0) {
        return result;
    }
    DXUTPause_004073A0(false, false);
    return RESULT_OK;
}

// ---- Cursor -----------------------------------------------------------------------------------

// In full screen, shows or hides the cursor and keeps it inside the window as the settings say;
// in a window, lets it go.
// @fn 0x00407870 void()
extern "C" void DXUTSetupCursor_00407870()
{
    const int32_t GCL_HCURSOR = -12;

    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        void* device = GetD3DDevice_00404010();
        if (!DXUTIsWindowed_004C1540() && device != nullptr) {
            bool show = DXUTState_t_GetShowCursorWhenFullScreen_007A5BE0(GetDXUTState_0043189B());
            imp_SetCursor(nullptr);  // no Windows cursor over a full screen device
            if (show) {
                void* cursor =
                    (void*)(uintptr_t)imp_GetClassLongW(DXUTGetHWNDDeviceFullScreen_007A6B80(), GCL_HCURSOR);
                DXUTSetD3D9DeviceCursor_00403690(device, cursor, false);
            }
            void* current = GetD3DDevice_00404010();
            CallStd<int32_t>(VFUNC(current, 0x30), current, show ? 1 : 0);  // ShowCursor
        }
    }
    if (!DXUTIsWindowed_004C1540() && DXUTState_t_GetClipCursorWhenFullScreen_007A5B90(GetDXUTState_0043189B())) {
        WinRect window;
        imp_GetWindowRect(DXUTGetHWNDDeviceFullScreen_007A6B80(), &window);
        imp_ClipCursor(&window);
    } else {
        imp_ClipCursor(nullptr);
    }
}

// ---- Statistics texts -------------------------------------------------------------------------

// Counts the frame and, once more than a second has passed, works out the frame rate and its text.
// @fn 0x00407C10 void()
extern "C" void DXUTUpdateFrameStats_00407C10()
{
    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }
    // The state keeps its doubles as pairs of words.
    double lastTime = LockedGet(*(const double*)GetDXUTState_0043189B()->LastStatsUpdateTime);
    uint32_t frames = LockedGet(GetDXUTState_0043189B()->LastStatsUpdateFrames);
    double now = LockedGet(*(const double*)GetDXUTState_0043189B()->AbsoluteTime);
    frames++;
    LockedSet(GetDXUTState_0043189B()->LastStatsUpdateFrames, frames);

    double passed = now - lastTime;
    if (passed > 1.0) {
        float fps = (float)(frames / passed);
        DXUTState_t_SetFPS_00401D90(GetDXUTState_0043189B(), fps);
        DXUTState_t_SetLastStatsUpdateTime_00401D10(GetDXUTState_0043189B(), now);
        DXUTState_t_SetLastStatsUpdateFrames_00401D50(GetDXUTState_0043189B(), 0);

        wchar16* text = LockedAddress(&AT(wchar16, GetDXUTState_0043189B(), 0x700));  // FPS text, 64 characters
        StringCchPrintfW_004AE450(text, 64, u"%0.2f fps ", (double)fps);
    }
}

// Writes the text that names the Direct3D 10 device: "HARDWARE: <adapter>", REFERENCE or SOFTWARE.
// @fn 0x00408190 void(s0,s1)
extern "C" void DXUTUpdateD3D10DeviceStats_00408190(int32_t driverType, const wchar16* adapterDescription)
{
    const uint32_t SIZE = 256;

    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }
    wchar16* stats = (wchar16*)LockedAddress(GetDXUTState_0043189B()->DeviceStats);
    if (driverType == D3D10_DRIVER_TYPE_REFERENCE) {
        StringCopyWorkerW_004CC900(stats, SIZE, u"REFERENCE");
    } else if (driverType == D3D10_DRIVER_TYPE_HARDWARE) {
        StringCopyWorkerW_004CC900(stats, SIZE, u"HARDWARE");
        AppendText(stats, SIZE, u": ");

        const DXUTDeviceSettings* settings =
            (const DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
        if (settings != nullptr) {
            const DXUTD3D10DeviceSettings& d3d10 = settings->d3d10;
            CD3D10DeviceCombo_t* combo = CD3D10Enumeration_t_GetDeviceSettingsCombo_0044AD80(
                DXUTGetD3D10Enumeration_0042CD4C(false, false), d3d10.adapterOrdinal, d3d10.driverType, d3d10.output,
                d3d10.swapChain.buffer.format, d3d10.swapChain.windowed);
            if (combo != nullptr) {
                CD3D10EnumAdapterInfo_t* adapter = AT(CD3D10EnumAdapterInfo_t*, combo, 0x2C);
                AppendText(stats, SIZE, &AT(wchar16, adapter, 0x128));  // its unique description
            } else {
                AppendText(stats, SIZE, adapterDescription);
            }
        }
    } else if (driverType == D3D10_DRIVER_TYPE_SOFTWARE) {
        StringCopyWorkerW_004CC900(stats, SIZE, u"SOFTWARE");
    }
}

// ---- Errors and shutdown ----------------------------------------------------------------------

// Sets the exit code that belongs to a DXUT error and, if message boxes are on, shows its text.
// @fn 0x00403011 void(s0)
extern "C" void DXUTDisplayErrorMessage_00403011(HResult error)
{
    const int32_t SM_REMOTESESSION = 0x1000;
    const uint32_t MB_ICONERROR = 0x10;
    const uint32_t SIZE = 512;

    wchar16 message[SIZE];
    bool found = true;
    int32_t exitCode;
    switch ((uint32_t)error) {
    case DXUTERR_NODIRECT3D:
        exitCode = 2;
        if (DXUTDoesAppSupportD3D10_00405360() && !DXUTDoesAppSupportD3D9_00405240()) {
            StringCopyWorkerW_004CC900(message, SIZE,
                                       u"Could not initialize Direct3D 10. This application requires a Direct3D 10 "
                                       u"class\ndevice (hardware or reference rasterizer) running on Windows Vista "
                                       u"(or later).");
        } else {
            StringCopyWorkerW_004CC900(message, SIZE,
                                       u"Could not initialize Direct3D 9. Check that the latest version of DirectX "
                                       u"is correctly installed on your system.  Also make sure that this program "
                                       u"was compiled with header files that match the installed DirectX DLLs.");
        }
        break;
    case DXUTERR_NOCOMPATIBLEDEVICES:
        exitCode = 3;
        if (imp_GetSystemMetrics(SM_REMOTESESSION) != 0) {
            StringCopyWorkerW_004CC900(message, SIZE, u"Direct3D does not work over a remote session.");
        } else {
            StringCopyWorkerW_004CC900(message, SIZE, u"Could not find any compatible Direct3D devices.");
        }
        break;
    case DXUTERR_MEDIANOTFOUND:
        exitCode = 4;
        StringCopyWorkerW_004CC900(message, SIZE, u"Could not find required media.");
        break;
    case DXUTERR_NONZEROREFCOUNT:
        exitCode = 5;
        StringCopyWorkerW_004CC900(message, SIZE,
                                   u"The Direct3D device has a non-zero reference count, meaning some objects were "
                                   u"not released.");
        break;
    case DXUTERR_CREATINGDEVICE:
        exitCode = 6;
        StringCopyWorkerW_004CC900(message, SIZE, u"Failed creating the Direct3D device.");
        break;
    case DXUTERR_RESETTINGDEVICE:
        exitCode = 7;
        StringCopyWorkerW_004CC900(message, SIZE, u"Failed resetting the Direct3D device.");
        break;
    case DXUTERR_CREATINGDEVICEOBJECTS:
        exitCode = 8;
        StringCopyWorkerW_004CC900(message, SIZE, u"An error occurred in the device create callback function.");
        break;
    case DXUTERR_RESETTINGDEVICEOBJECTS:
        exitCode = 9;
        StringCopyWorkerW_004CC900(message, SIZE, u"An error occurred in the device reset callback function.");
        break;
    case DXUTERR_DEVICEREMOVED:
        exitCode = 11;
        StringCopyWorkerW_004CC900(message, SIZE, u"The Direct3D device was removed.");
        break;
    default:
        found = false;
        exitCode = 1;
        break;
    }

    LockedSet(GetDXUTState_0043189B()->ExitCode, exitCode);
    bool showMessage = LockedGet(GetDXUTState_0043189B()->ShowMsgBoxOnError);
    if (found && showMessage) {
        const wchar16* caption = u"DXUT Application";
        if (DXUTGetWindowTitle_004ABE00()[0] != 0) {
            caption = DXUTGetWindowTitle_004ABE00();
        }
        imp_MessageBoxW(DXUTGetHWND_00408620(), message, caption, MB_ICONERROR);
    }
}

// Ends DXUT: closes the window, frees the device and the Direct3D objects and, if the command
// line asked for it, starts Media Center again.
// @fn 0x0040AE00 void(s0)
extern "C" void DXUTShutdown_0040AE00(int32_t exitCode)
{
    const uint32_t WM_CLOSE = 0x10;

    void* window = DXUTGetHWND_00408620();
    if (window != nullptr) {
        imp_SendMessageW(window, WM_CLOSE, 0, 0);
    }
    LockedSet(GetDXUTState_0043189B()->ExitCode, exitCode);
    DXUTCleanup3DEnvironment_0040ADD0(true);
    DXUTAllowShortcutKeys_0042EA68(true);

    void* d3d9 = LockedGet(GetDXUTState_0043189B()->D3D9);
    if (d3d9 != nullptr) {
        ReleaseInterface(d3d9);
    }
    LockedSet(GetDXUTState_0043189B()->D3D9, (void*)nullptr);

    void* factory = LockedGet(GetDXUTState_0043189B()->DXGIFactory);
    if (factory != nullptr) {
        ReleaseInterface(factory);
    }
    LockedSet(GetDXUTState_0043189B()->DXGIFactory, (void*)nullptr);

    if (LockedGet(GetDXUTState_0043189B()->OverrideRelaunchMCE)) {
        DXUTReLaunchMediaCenter_007A9250();
    }
}
