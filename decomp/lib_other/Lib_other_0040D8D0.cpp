// DXUT, Microsoft's Direct3D sample framework: drawing one frame with Direct3D 9 or 10, and
// testing and building the Direct3D 9 settings for one device combination. Also the partition
// step of a std::sort.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D9DeviceCombo_t.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9EnumDeviceInfo_t.h"
#include "mh2/classes/CDXUTTimer_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult D3DERR_DEVICELOST = (HResult)0x88760868;
static const HResult D3DERR_DRIVERINTERNALERROR = (HResult)0x88760827;
static const HResult DXGI_STATUS_OCCLUDED = (HResult)0x087A0001;
static const HResult DXGI_ERROR_DEVICE_REMOVED = (HResult)0x887A0005;
static const HResult DXGI_ERROR_DEVICE_RESET = (HResult)0x887A0007;
static const HResult DXUTERR_NOCOMPATIBLEDEVICES = (HResult)0x80040902;
static const HResult DXUTERR_MEDIANOTFOUND = (HResult)0x80040903;
static const HResult DXUTERR_RESETTINGDEVICEOBJECTS = (HResult)0x80040908;
static const HResult DXUTERR_DEVICEREMOVED = (HResult)0x8004090A;

static const uint32_t D3DCREATE_SOFTWARE_VERTEXPROCESSING = 0x20;
static const uint32_t D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40;
static const uint32_t D3DCREATE_MIXED_VERTEXPROCESSING = 0x80;
static const uint32_t D3DDEVCAPS_HWTRANSFORMANDLIGHT = 0x10000;
static const uint32_t D3DPRESENT_BACK_BUFFERS_MAX = 3;
static const uint32_t D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL = 2;
static const uint32_t D3DPRESENT_INTERVAL_DEFAULT = 0;
static const uint32_t DXGI_PRESENT_TEST = 1;

// D3DSWAPEFFECT
enum D3D9SwapEffect {
    D3DSWAPEFFECT_DISCARD = 1,
    D3DSWAPEFFECT_FLIP = 2,
    D3DSWAPEFFECT_COPY = 3,
};

// D3DDISPLAYMODE
struct D3D9DisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    int32_t format;
};
MH2_SIZE(D3D9DisplayMode, 0x10);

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

// How closely the settings that are found must follow one wish.
enum DXUTMatchType : int32_t {
    DXUTMATCH_IGNORE_INPUT = 0,
    DXUTMATCH_PRESERVE_INPUT = 1,
    DXUTMATCH_CLOSEST_TO_INPUT = 2,
};

struct DXUTMatchOptions {
    DXUTMatchType apiVersion;
    DXUTMatchType adapterOrdinal;
    DXUTMatchType output;
    DXUTMatchType deviceType;
    DXUTMatchType windowed;
    DXUTMatchType adapterFormat;
    DXUTMatchType vertexProcessing;
    DXUTMatchType resolution;
    DXUTMatchType backBufferFormat;
    DXUTMatchType backBufferCount;
    DXUTMatchType multiSample;
    DXUTMatchType swapEffect;
    DXUTMatchType depthFormat;
    DXUTMatchType stencilFormat;
    DXUTMatchType presentFlags;
    DXUTMatchType refreshRate;
    DXUTMatchType presentInterval;
};
MH2_SIZE(DXUTMatchOptions, 0x44);

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<word_t>, 0xC);

// Element of the sorted arrays.
struct SortEntry {
    float key;
    word_t value1;
    word_t value2;
};
MH2_SIZE(SortEntry, 0xC);

// Entries equal to the pivot after partitioning.
struct SortRange {
    SortEntry* first;
    SortEntry* last;
};

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION
extern int64_t g_LastFrameTime_006DDBC8;          // performance counter when the last frame began

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
void imp_Sleep(uint32_t milliseconds);
int32_t imp_QueryPerformanceCounter(int64_t* counter);

// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x004A1020 eax(ecx)
void* DXUTState_t_GetCurrentDeviceSettings_004A1020(DXUTState_t* self);
// @abi 0x007A5EA0 al(ecx)
bool DXUTState_t_GetRenderingPaused_007A5EA0(DXUTState_t* self);
// @abi 0x004033D7 void(ecx,s0:b)
void DXUTState_t_SetDeviceLost_004033D7(DXUTState_t* self, bool value);
// @abi 0x00402270 st0(ecx)
float DXUTState_t_GetTimePerFrame_00402270(DXUTState_t* self);
// @abi 0x00495510 al(ecx)
bool DXUTState_t_GetConstantFrameTime_00495510(DXUTState_t* self);
// @abi 0x00401C10 void(ecx,s0:2)
void DXUTState_t_SetTime_00401C10(DXUTState_t* self, double value);
// @abi 0x00401C50 void(ecx,s0:2)
void DXUTState_t_SetAbsoluteTime_00401C50(DXUTState_t* self, double value);
// @abi 0x00401C90 void(ecx,s0)
void DXUTState_t_SetElapsedTime_00401C90(DXUTState_t* self, float value);
// @abi 0x007A6480 eax(ecx)
void* DXUTState_t_GetFrameMoveFuncUserContext_007A6480(DXUTState_t* self);
// @abi 0x00463E50 eax(ecx)
void* DXUTState_t_GetD3D9FrameRenderFunc_00463E50(DXUTState_t* self);
// @abi 0x007A65A0 eax(ecx)
void* DXUTState_t_GetD3D9FrameRenderFuncUserContext_007A65A0(DXUTState_t* self);
// @abi 0x00464030 eax(ecx)
void* DXUTState_t_GetD3D10FrameRenderFunc_00464030(DXUTState_t* self);
// @abi 0x007A6660 eax(ecx)
void* DXUTState_t_GetD3D10FrameRenderFuncUserContext_007A6660(DXUTState_t* self);
// @abi 0x007A5600 al(ecx)
bool DXUTState_t_GetRenderingOccluded_007A5600(DXUTState_t* self);
// @abi 0x0041C9C6 void(ecx,s0:b)
void DXUTState_t_SetRenderingOccluded_0041C9C6(DXUTState_t* self, bool value);
// @abi 0x004C9650 eax(ecx)
int32_t DXUTState_t_GetCurrentFrameNumber_004C9650(DXUTState_t* self);
// @abi 0x00401DD0 void(ecx,s0)
void DXUTState_t_SetCurrentFrameNumber_00401DD0(DXUTState_t* self, int32_t value);
// @abi 0x00410700 eax(ecx)
int32_t DXUTState_t_GetOverrideQuitAfterFrame_00410700(DXUTState_t* self);

// @abi 0x00403FD0 al()
bool DXUTIsAppRenderingWithD3D9_00403FD0();
// @abi 0x004AF140 al()
bool DXUTIsRenderingPaused_004AF140();
// @abi 0x007A6CE0 al()
bool DXUTIsActive_007A6CE0();
// @abi 0x004C1540 al()
bool DXUTIsWindowed_004C1540();
// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x007A6A80 eax()
void* DXUTGetD3D10Device_007A6A80();
// @abi 0x00435F90 eax()
void* DXUTGetDXGISwapChain_00435F90();
// @abi 0x007A6BF0 eax()
void* DXUTGetHWNDDeviceWindowed_007A6BF0();
// @abi 0x007A6B80 eax()
void* DXUTGetHWNDDeviceFullScreen_007A6B80();
// @abi 0x007A6F00 eax(s0)
DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);
// @abi 0x007A8DE0 eax(s0,s1,s2)
HResult DXUTFindValidDeviceSettings_007A8DE0(DXUTDeviceSettings* out, const DXUTDeviceSettings* in,
                                             const DXUTMatchOptions* options);
// @abi 0x0040AF80 eax(s0,s1,s2,s3:b,s4:b)
HResult DXUTChangeDevice_0040AF80(DXUTDeviceSettings* settings, void* deviceFromApp9, void* deviceFromApp10,
                                  bool forceRecreate, bool clipWindowToSingleAdapter);
// @abi 0x0040BBD0 eax()
HResult DXUTToggleFullScreen_0040BBD0();
// @abi 0x00409130 eax()
HResult DXUTReset3DEnvironment9_00409130();
// @abi 0x00409A90 eax()
HResult DXUTReset3DEnvironment10_00409A90();
// @abi 0x0040C160 eax()
HResult DXUTHandleDeviceRemoved_0040C160();
// @abi 0x00403011 void(s0)
void DXUTDisplayErrorMessage_00403011(HResult error);
// @abi 0x0040AE00 void(s0)
void DXUTShutdown_0040AE00(int32_t exitCode);

// @abi 0x007A67D0 edxeax(s0)
uint64_t GetElapsedMicroseconds_007A67D0(const int64_t* start);
// @abi 0x00416D1C eax()
CDXUTTimer_t* DXUTGetGlobalTimer_00416D1C();
// @abi 0x00414700 void(ecx,s0,s1,s2)
void CDXUTTimer_t_GetTimeValues_00414700(CDXUTTimer_t* self, double* time, double* absoluteTime, float* elapsedTime);
// @abi 0x00404250 st0()
double DXUTGetTime_00404250();
// @abi 0x00407C10 void()
void DXUTUpdateFrameStats_00407C10();
// @abi 0x00407560 void()
void DXUTHandleTimers_00407560();
// @abi 0x00406030 void()
void DXUTStartPerformanceCounters_00406030();
// @abi 0x00406480 void()
void DXUTStopPerformanceCounters_00406480();
// @abi 0x004068D0 void()
void DXUTUpdateD3D10CounterStats_004068D0();

// @abi 0x007A7A80 eax(s0,s1:4,s5)
HResult DXUTFindValidD3D9Resolution_007A7A80(const CD3D9DeviceCombo_t* combo, D3D9DisplayMode wanted,
                                             D3D9DisplayMode* found);
// @abi 0x0040E690 eax(s0)
uint32_t DXUTGetAlphaOrColorChannelBits_0040E690(uint32_t format);
// @abi 0x0040E720 eax(s0)
uint32_t DXUTGetDepthBits_0040E720(uint32_t format);
// @abi 0x0040E790 eax(s0)
uint32_t DXUTGetStencilBits_0040E790(uint32_t format);

// @abi 0x0040EBA0 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040EBA0(GrowableArray<word_t>* self, int32_t size);
// @abi 0x0040F9A0 eax(ecx,s0)
HResult CGrowableArray_t_Add_0040F9A0(GrowableArray<word_t>* self, const word_t* value);
// @abi 0x007A79BC eax(ecx,s0,s1)
HResult CGrowableArray_t_SetAt_007A79BC(GrowableArray<word_t>* self, int32_t index, const word_t* value);
// @abi 0x0049815C al(ecx,s0)
bool CGrowableArray_t_Contains_0049815C(const GrowableArray<word_t>* self, const word_t* value);
// @abi 0x004B35F2 eax(ecx,s0,s1,s2)
int32_t CGrowableArray_t_IndexOf_004B35F2(const GrowableArray<word_t>* self, const word_t* value, int32_t start,
                                          int32_t count);

// @abi 0x005B9C30 void(s0,s1,s2,s3)
void Median_005B9C30(SortEntry* first, SortEntry* middle, SortEntry* last, word_t compare);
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

#define DXUT_MISC_H u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h"

// The headers keep the list members as plain words.
template <class T> static inline const GrowableArray<T>* ListOf(const int32_t (&words)[3])
{
    return (const GrowableArray<T>*)words;
}

// CGrowableArray::GetAt; a bad index is reported, then used all the same.
template <class T> static inline T& ElementAt(const GrowableArray<T>* list, int32_t index)
{
    if (index < 0 || index >= list->size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", DXUT_MISC_H, 0x58);
    }
    return list->data[index];
}

static inline int32_t Distance(uint32_t a, uint32_t b)
{
    int32_t difference = (int32_t)(a - b);
    return difference < 0 ? (int32_t)(0u - (uint32_t)difference) : difference;
}

static inline bool HasHardwareTransform(const CD3D9DeviceCombo_t* combo)
{
    const CD3D9EnumDeviceInfo_t* device = AT(const CD3D9EnumDeviceInfo_t*, combo, 0x54);
    return (AT(uint32_t, device->Caps, 0x1C) & D3DDEVCAPS_HWTRANSFORMANDLIGHT) != 0;  // D3DCAPS9::DevCaps
}

static inline const GrowableArray<D3D9DisplayMode>* DisplayModesOf(const CD3D9DeviceCombo_t* combo)
{
    const CD3D9EnumAdapterInfo_t* adapter = AT(const CD3D9EnumAdapterInfo_t*, combo, 0x50);
    return ListOf<D3D9DisplayMode>(adapter->DisplayModeList);
}

static inline bool HasPresentInterval(const CD3D9DeviceCombo_t* combo, const uint32_t* interval)
{
    const GrowableArray<word_t>* intervals = ListOf<word_t>(combo->PresentIntervalList);
    return intervals->size > 0 &&
           CGrowableArray_t_IndexOf_004B35F2(intervals, (const word_t*)interval, 0, intervals->size) != -1;
}

// ---- Drawing a frame --------------------------------------------------------------------------

// Tries to get a lost Direct3D 9 device back. False if this frame cannot be drawn.
static bool RecoverDevice9(void* device)
{
    HResult result = CallStd<HResult>(VFUNC(device, 0x0C), device);  // TestCooperativeLevel
    if (result < 0) {
        if (result == D3DERR_DEVICELOST) {
            return false;
        }

        // A window has to follow the desktop when its format has changed.
        if (DXUTIsWindowed_004C1540()) {
            void* d3d9 = DXUTGetD3D9Object_0041E650();
            const DXUTDeviceSettings* inUse =
                (const DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B());
            D3D9DisplayMode desktop;
            CallStd<HResult>(VFUNC(d3d9, 0x20), d3d9, inUse->d3d9.adapterOrdinal, &desktop);  // GetAdapterDisplayMode
            if (inUse->d3d9.adapterFormat != desktop.format) {
                DXUTMatchOptions match;  // the original never sets `output`
                match.apiVersion = DXUTMATCH_PRESERVE_INPUT;
                match.adapterOrdinal = DXUTMATCH_PRESERVE_INPUT;
                match.deviceType = DXUTMATCH_PRESERVE_INPUT;
                match.windowed = DXUTMATCH_PRESERVE_INPUT;
                match.adapterFormat = DXUTMATCH_PRESERVE_INPUT;
                match.vertexProcessing = DXUTMATCH_CLOSEST_TO_INPUT;
                match.resolution = DXUTMATCH_CLOSEST_TO_INPUT;
                match.backBufferFormat = DXUTMATCH_CLOSEST_TO_INPUT;
                match.backBufferCount = DXUTMATCH_CLOSEST_TO_INPUT;
                match.multiSample = DXUTMATCH_CLOSEST_TO_INPUT;
                match.swapEffect = DXUTMATCH_CLOSEST_TO_INPUT;
                match.depthFormat = DXUTMATCH_CLOSEST_TO_INPUT;
                match.stencilFormat = DXUTMATCH_CLOSEST_TO_INPUT;
                match.presentFlags = DXUTMATCH_CLOSEST_TO_INPUT;
                match.refreshRate = DXUTMATCH_CLOSEST_TO_INPUT;
                match.presentInterval = DXUTMATCH_CLOSEST_TO_INPUT;

                DXUTDeviceSettings current;
                DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&current);
                settings.d3d9.adapterFormat = desktop.format;
                if (DXUTFindValidDeviceSettings_007A8DE0(&settings, &settings, &match) < 0) {
                    DXUTDisplayErrorMessage_00403011(DXUTERR_NOCOMPATIBLEDEVICES);
                    DXUTShutdown_0040AE00(0);
                    // Goes on regardless, as DXUT does.
                }
                if (DXUTChangeDevice_0040AF80(&settings, nullptr, nullptr, false, false) < 0 &&
                    DXUTToggleFullScreen_0040BBD0() < 0) {
                    DXUTShutdown_0040AE00(0);
                }
                return false;
            }
        }

        result = DXUTReset3DEnvironment9_00409130();
        if (result < 0) {
            if (result == D3DERR_DEVICELOST) {
                return false;
            }
            if (result == DXUTERR_RESETTINGDEVICEOBJECTS || result == DXUTERR_MEDIANOTFOUND) {
                DXUTDisplayErrorMessage_00403011(result);
                DXUTShutdown_0040AE00(0);
                return false;
            }
            // The reset failed: try a new device with the same settings.
            DXUTDeviceSettings* settings =
                (DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B());
            if (DXUTChangeDevice_0040AF80(settings, nullptr, nullptr, true, false) < 0) {
                DXUTShutdown_0040AE00(0);
                return false;
            }
        }
    }
    DXUTState_t_SetDeviceLost_004033D7(GetDXUTState_0043189B(), false);
    return true;
}

// Draws one frame with Direct3D 9: gets a lost device back, holds the game to 30 frames a second,
// and calls the application's "frame move" and "frame render" callbacks. (0040CFC0, only reached
// from DXUTRender3DEnvironment.)
static void Render3DEnvironment9()
{
    if (LockedGet(GetDXUTState_0043189B()->DeviceLost) || DXUTIsRenderingPaused_004AF140()) {
        imp_Sleep(50);  // nothing to show: leave the processor to others
    }

    void* device = GetD3DDevice_00404010();
    bool deviceLost = LockedGet(GetDXUTState_0043189B()->DeviceLost);
    if (device == nullptr) {
        if (deviceLost) {
            DXUTDeviceSettings current;
            DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&current);
            DXUTChangeDevice_0040AF80(&settings, nullptr, nullptr, false, true);
        }
        return;
    }
    if (deviceLost && !DXUTState_t_GetRenderingPaused_007A5EA0(GetDXUTState_0043189B())) {
        if (!RecoverDevice9(device)) {
            return;
        }
    }

    // The game's own frame limiter, which stock DXUT does not have: 33.366 ms is 29.97 frames a second.
    const uint32_t FRAME_MICROSECONDS = 33366;
    while ((uint32_t)GetElapsedMicroseconds_007A67D0(&g_LastFrameTime_006DDBC8) < FRAME_MICROSECONDS) {
    }
    imp_QueryPerformanceCounter(&g_LastFrameTime_006DDBC8);

    double time;
    double absoluteTime;
    float elapsedTime;
    CDXUTTimer_t_GetTimeValues_00414700(DXUTGetGlobalTimer_00416D1C(), &time, &absoluteTime, &elapsedTime);
    if (LockedGet(GetDXUTState_0043189B()->ConstantFrameTime)) {
        elapsedTime = DXUTState_t_GetTimePerFrame_00402270(GetDXUTState_0043189B());
        time = DXUTGetTime_00404250() + elapsedTime;
    }
    LockedSet(AT(double, GetDXUTState_0043189B(), 0x288), time);          // Time
    LockedSet(AT(double, GetDXUTState_0043189B(), 0x290), absoluteTime);  // AbsoluteTime
    LockedSet(GetDXUTState_0043189B()->ElapsedTime, elapsedTime);

    DXUTUpdateFrameStats_00407C10();
    DXUTHandleTimers_00407560();

    // Either callback may destroy the device.
    void* frameMove = LockedGet(GetDXUTState_0043189B()->FrameMoveFunc);
    if (frameMove != nullptr) {
        void* userContext = DXUTState_t_GetFrameMoveFuncUserContext_007A6480(GetDXUTState_0043189B());
        CallStd<void>(frameMove, time, elapsedTime, userContext);
        device = GetD3DDevice_00404010();
        if (device == nullptr) {
            return;
        }
    }

    if (!LockedGet(GetDXUTState_0043189B()->RenderingPaused)) {
        void* frameRender = DXUTState_t_GetD3D9FrameRenderFunc_00463E50(GetDXUTState_0043189B());
        if (frameRender != nullptr) {
            void* userContext = DXUTState_t_GetD3D9FrameRenderFuncUserContext_007A65A0(GetDXUTState_0043189B());
            CallStd<void>(frameRender, device, time, elapsedTime, userContext);
            device = GetD3DDevice_00404010();
            if (device == nullptr) {
                return;
            }
        }
        void* const none = nullptr;
        HResult result = CallStd<HResult>(VFUNC(device, 0x44), device, none, none, none, none);  // Present
        if (result == D3DERR_DEVICELOST || result == D3DERR_DRIVERINTERNALERROR) {
            DXUTState_t_SetDeviceLost_004033D7(GetDXUTState_0043189B(), true);
        }
    }

    int32_t frame = LockedGet(GetDXUTState_0043189B()->CurrentFrameNumber) + 1;
    LockedSet(GetDXUTState_0043189B()->CurrentFrameNumber, frame);

    if (LockedGet(GetDXUTState_0043189B()->OverrideQuitAfterFrame) != 0 &&
        frame > DXUTState_t_GetOverrideQuitAfterFrame_00410700(GetDXUTState_0043189B())) {
        DXUTShutdown_0040AE00(0);
    }
}

// Draws one frame with Direct3D 10. (0040D5C0, only reached from DXUTRender3DEnvironment.)
static void Render3DEnvironment10()
{
    void* device = DXUTGetD3D10Device_007A6A80();
    if (device == nullptr) {
        return;
    }
    void* swapChain = DXUTGetDXGISwapChain_00435F90();
    if (swapChain == nullptr) {
        return;
    }

    if (DXUTIsRenderingPaused_004AF140() || !DXUTIsActive_007A6CE0() ||
        DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
        imp_Sleep(50);  // nothing to show: leave the processor to others
    }

    double time;
    double absoluteTime;
    float elapsedTime;
    CDXUTTimer_t_GetTimeValues_00414700(DXUTGetGlobalTimer_00416D1C(), &time, &absoluteTime, &elapsedTime);
    if (DXUTState_t_GetConstantFrameTime_00495510(GetDXUTState_0043189B())) {
        elapsedTime = DXUTState_t_GetTimePerFrame_00402270(GetDXUTState_0043189B());
        time = DXUTGetTime_00404250() + elapsedTime;
    }
    DXUTState_t_SetTime_00401C10(GetDXUTState_0043189B(), time);
    DXUTState_t_SetAbsoluteTime_00401C50(GetDXUTState_0043189B(), absoluteTime);
    DXUTState_t_SetElapsedTime_00401C90(GetDXUTState_0043189B(), elapsedTime);

    DXUTStartPerformanceCounters_00406030();
    DXUTUpdateFrameStats_00407C10();
    DXUTHandleTimers_00407560();

    // Either callback may destroy the device.
    void* frameMove = LockedGet(GetDXUTState_0043189B()->FrameMoveFunc);
    if (frameMove != nullptr) {
        void* userContext = DXUTState_t_GetFrameMoveFuncUserContext_007A6480(GetDXUTState_0043189B());
        CallStd<void>(frameMove, time, elapsedTime, userContext);
        device = DXUTGetD3D10Device_007A6A80();
        if (device == nullptr) {
            return;
        }
    }

    if (!DXUTState_t_GetRenderingPaused_007A5EA0(GetDXUTState_0043189B())) {
        void* frameRender = DXUTState_t_GetD3D10FrameRenderFunc_00464030(GetDXUTState_0043189B());
        if (frameRender != nullptr && !DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
            void* userContext = DXUTState_t_GetD3D10FrameRenderFuncUserContext_007A6660(GetDXUTState_0043189B());
            CallStd<void>(frameRender, device, time, elapsedTime, userContext);
            if (DXUTGetD3D10Device_007A6A80() == nullptr) {
                return;
            }
        }
    }

    // While the window is covered, only ask whether it still is.
    uint32_t presentFlags;
    if (DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
        presentFlags = DXGI_PRESENT_TEST;
    } else {
        presentFlags = ((const DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B()))
                           ->d3d10.presentFlags;
    }
    uint32_t syncInterval =
        ((const DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B()))
            ->d3d10.syncInterval;
    HResult result = CallStd<HResult>(VFUNC(swapChain, 0x20), swapChain, syncInterval, presentFlags);  // Present

    if (result == DXGI_STATUS_OCCLUDED) {
        DXUTState_t_SetRenderingOccluded_0041C9C6(GetDXUTState_0043189B(), true);
    } else if (result == DXGI_ERROR_DEVICE_RESET) {
        result = DXUTReset3DEnvironment10_00409A90();
        if (result < 0) {
            if (result == DXUTERR_RESETTINGDEVICEOBJECTS || result == DXUTERR_MEDIANOTFOUND) {
                DXUTDisplayErrorMessage_00403011(result);
                DXUTShutdown_0040AE00(0);
                return;
            }
            // The reset failed: try a new device with the same settings.
            DXUTDeviceSettings* settings =
                (DXUTDeviceSettings*)DXUTState_t_GetCurrentDeviceSettings_004A1020(GetDXUTState_0043189B());
            if (DXUTChangeDevice_0040AF80(settings, nullptr, nullptr, true, false) < 0) {
                DXUTShutdown_0040AE00(0);
                return;
            }
        }
    } else if (result == DXGI_ERROR_DEVICE_REMOVED) {
        if (DXUTHandleDeviceRemoved_0040C160() < 0) {
            DXUTDisplayErrorMessage_00403011(DXUTERR_DEVICEREMOVED);
            DXUTShutdown_0040AE00(0);
            return;
        }
    } else if (result >= 0) {
        if (DXUTState_t_GetRenderingOccluded_007A5600(GetDXUTState_0043189B())) {
            DXUTState_t_SetRenderingOccluded_0041C9C6(GetDXUTState_0043189B(), false);
        }
    }

    int32_t frame = DXUTState_t_GetCurrentFrameNumber_004C9650(GetDXUTState_0043189B()) + 1;
    DXUTState_t_SetCurrentFrameNumber_00401DD0(GetDXUTState_0043189B(), frame);
    DXUTStopPerformanceCounters_00406480();
    DXUTUpdateD3D10CounterStats_004068D0();

    if (DXUTState_t_GetOverrideQuitAfterFrame_00410700(GetDXUTState_0043189B()) != 0 &&
        frame > DXUTState_t_GetOverrideQuitAfterFrame_00410700(GetDXUTState_0043189B())) {
        DXUTShutdown_0040AE00(0);
    }
}

// Moves the application on by one frame and draws it.
// @fn 0x0040D8D0 void()
extern "C" void DXUTRender3DEnvironment_0040D8D0()
{
    if (DXUTIsAppRenderingWithD3D9_00403FD0()) {
        Render3DEnvironment9();
    } else {
        Render3DEnvironment10();
    }
}

// ---- Choosing Direct3D 9 settings -------------------------------------------------------------

// True if the combination can do everything the match options say must be kept from the wanted
// settings. As in DXUT, the back buffer count, swap effect and present flags are not tested.
// @fn 0x007A81B0 al(s0,s1,s2)
extern "C" bool DXUTDoesD3D9ComboMatchPreserveOptions_007A81B0(const CD3D9DeviceCombo_t* combo,
                                                               const DXUTD3D9DeviceSettings* wanted,
                                                               const DXUTMatchOptions* match)
{
    if (match->adapterOrdinal == DXUTMATCH_PRESERVE_INPUT && (uint32_t)combo->AdapterOrdinal != wanted->adapterOrdinal) {
        return false;
    }
    if (match->deviceType == DXUTMATCH_PRESERVE_INPUT && (uint32_t)combo->DeviceType != wanted->deviceType) {
        return false;
    }
    if (match->windowed == DXUTMATCH_PRESERVE_INPUT && combo->Windowed != wanted->present.windowed) {
        return false;
    }
    if (match->adapterFormat == DXUTMATCH_PRESERVE_INPUT && combo->AdapterFormat != wanted->adapterFormat) {
        return false;
    }
    if (match->vertexProcessing == DXUTMATCH_PRESERVE_INPUT &&
        (wanted->behaviorFlags & D3DCREATE_HARDWARE_VERTEXPROCESSING) != 0 && !HasHardwareTransform(combo)) {
        return false;
    }

    if (match->resolution == DXUTMATCH_PRESERVE_INPUT) {
        const GrowableArray<D3D9DisplayMode>* modes = DisplayModesOf(combo);
        bool found = false;
        for (int32_t i = 0; i < modes->size && !found; i++) {
            const D3D9DisplayMode& mode = ElementAt(modes, i);
            found = mode.format == combo->AdapterFormat && mode.width == wanted->present.backBufferWidth &&
                    mode.height == wanted->present.backBufferHeight;
        }
        if (!found) {
            return false;
        }
    }

    if (match->backBufferFormat == DXUTMATCH_PRESERVE_INPUT &&
        combo->BackBufferFormat != wanted->present.backBufferFormat) {
        return false;
    }

    if (match->multiSample == DXUTMATCH_PRESERVE_INPUT) {
        const GrowableArray<uint32_t>* types = ListOf<uint32_t>(combo->MultiSampleTypeList);
        const GrowableArray<uint32_t>* qualities = ListOf<uint32_t>(combo->MultiSampleQualityList);
        bool found = false;
        for (int32_t i = 0; i < types->size && !found; i++) {
            uint32_t type = ElementAt(types, i);
            const uint32_t& qualityLevels = ElementAt(qualities, i);
            found = type == wanted->present.multiSampleType && qualityLevels > wanted->present.multiSampleQuality;
        }
        if (!found) {
            return false;
        }
    }

    const GrowableArray<uint32_t>* depthFormats = ListOf<uint32_t>(combo->DepthStencilFormatList);
    uint32_t wantedDepthFormat = (uint32_t)wanted->present.autoDepthStencilFormat;
    if (match->depthFormat == DXUTMATCH_PRESERVE_INPUT && wantedDepthFormat != 0) {
        // To keep both depth and stencil, the format itself has to be there.
        if (match->stencilFormat == DXUTMATCH_PRESERVE_INPUT &&
            !CGrowableArray_t_Contains_0049815C(ListOf<word_t>(combo->DepthStencilFormatList),
                                                (const word_t*)&wanted->present.autoDepthStencilFormat)) {
            return false;
        }
        uint32_t wantedBits = DXUTGetDepthBits_0040E720(wantedDepthFormat);
        bool found = false;
        for (int32_t i = 0; i < depthFormats->size; i++) {
            if (DXUTGetDepthBits_0040E720(ElementAt(depthFormats, i)) == wantedBits) {
                found = true;
            }
        }
        if (!found) {
            return false;
        }
    }
    if (match->stencilFormat == DXUTMATCH_PRESERVE_INPUT && wantedDepthFormat != 0) {
        uint32_t wantedBits = DXUTGetStencilBits_0040E790(wantedDepthFormat);
        bool found = false;
        for (int32_t i = 0; i < depthFormats->size; i++) {
            if (DXUTGetStencilBits_0040E790(ElementAt(depthFormats, i)) == wantedBits) {
                found = true;
            }
        }
        if (!found) {
            return false;
        }
    }

    if (match->refreshRate == DXUTMATCH_PRESERVE_INPUT) {
        const GrowableArray<D3D9DisplayMode>* modes = DisplayModesOf(combo);
        bool found = false;
        for (int32_t i = 0; i < modes->size && !found; i++) {
            const D3D9DisplayMode& mode = ElementAt(modes, i);
            found = mode.format == combo->AdapterFormat && mode.refreshRate == wanted->present.refreshRate;
        }
        if (!found) {
            return false;
        }
    }

    if (match->presentInterval == DXUTMATCH_PRESERVE_INPUT &&
        !HasPresentInterval(combo, &wanted->present.presentationInterval)) {
        return false;
    }
    return true;
}

// Picks the depth-stencil format of the combination that suits the match options best.
// Returns false, with format 0, if there is none.
static bool ChooseDepthStencilFormat(const CD3D9DeviceCombo_t* combo, const DXUTD3D9DeviceSettings* wanted,
                                     const DXUTMatchOptions* match, GrowableArray<word_t>* ranking, uint32_t* format)
{
    const int32_t WRONG_BITS = 10000;  // added to the ranking; the lowest ranking wins
    const GrowableArray<uint32_t>* formats = ListOf<uint32_t>(combo->DepthStencilFormatList);

    CGrowableArray_t_SetSizeInternal_0040EBA0(ranking, formats->size);
    uint32_t channelBits = DXUTGetAlphaOrColorChannelBits_0040E690((uint32_t)combo->BackBufferFormat);

    uint32_t wantedDepthBits = 0;
    if (wanted != nullptr) {
        wantedDepthBits = DXUTGetDepthBits_0040E720((uint32_t)wanted->present.autoDepthStencilFormat);
    }
    for (int32_t i = 0; i < formats->size; i++) {
        uint32_t bits = DXUTGetDepthBits_0040E720(ElementAt(formats, i));
        int32_t rank;
        if (match->depthFormat == DXUTMATCH_PRESERVE_INPUT) {
            rank = bits == wantedDepthBits ? 0 : WRONG_BITS;
        } else if (match->depthFormat == DXUTMATCH_IGNORE_INPUT) {
            rank = Distance(bits, channelBits * 4);  // as many bits as the picture has
        } else {
            rank = Distance(bits, wantedDepthBits);
        }
        word_t value = (word_t)rank;
        CGrowableArray_t_Add_0040F9A0(ranking, &value);
    }

    uint32_t wantedStencilBits = 0;
    if (wanted != nullptr) {
        wantedStencilBits = DXUTGetStencilBits_0040E790((uint32_t)wanted->present.autoDepthStencilFormat);
    }
    for (int32_t i = 0; i < formats->size; i++) {
        uint32_t candidate = ElementAt(formats, i);
        uint32_t rank = (uint32_t)ElementAt(ranking, i);
        uint32_t bits = DXUTGetStencilBits_0040E790(candidate);
        if (match->stencilFormat == DXUTMATCH_PRESERVE_INPUT) {
            if (bits != wantedStencilBits) {
                rank += WRONG_BITS;
            }
        } else if (match->stencilFormat == DXUTMATCH_IGNORE_INPUT) {
            rank += bits;
        } else {
            rank += (uint32_t)Distance(bits, wantedStencilBits);
        }
        word_t value = (word_t)rank;
        CGrowableArray_t_SetAt_007A79BC(ranking, i, &value);
    }

    int32_t bestRank = 100000;
    int32_t bestIndex = -1;
    for (int32_t i = 0; i < formats->size; i++) {
        int32_t rank = (int32_t)ElementAt(ranking, i);
        if (rank < bestRank) {
            bestRank = rank;
            bestIndex = i;
        }
    }
    if (bestIndex < 0) {
        *format = 0;
        return false;
    }
    *format = ElementAt(formats, bestIndex);
    return true;
}

// Fills in settings the combination can really do: for each one the wanted value, the closest
// possible value, or a default, as the match options say.
// @fn 0x00410C60 void(s0,s1,s2,s3)
extern "C" void DXUTBuildValidD3D9DeviceSettings_00410C60(DXUTD3D9DeviceSettings* out, const CD3D9DeviceCombo_t* combo,
                                                          const DXUTD3D9DeviceSettings* wanted,
                                                          const DXUTMatchOptions* match)
{
    void* d3d9 = DXUTGetD3D9Object_0041E650();
    D3D9DisplayMode desktop;
    CallStd<HResult>(VFUNC(d3d9, 0x20), d3d9, combo->AdapterOrdinal, &desktop);  // GetAdapterDisplayMode

    // Vertex processing
    const uint32_t ANY_VERTEXPROCESSING =
        D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MIXED_VERTEXPROCESSING;
    uint32_t behaviorFlags;
    if (match->vertexProcessing == DXUTMATCH_PRESERVE_INPUT) {
        behaviorFlags = wanted->behaviorFlags;
    } else if (match->vertexProcessing == DXUTMATCH_IGNORE_INPUT) {
        behaviorFlags =
            HasHardwareTransform(combo) ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING;
    } else {
        bool hardware = HasHardwareTransform(combo);
        behaviorFlags = wanted->behaviorFlags;
        if (!hardware &&
            (behaviorFlags & (D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MIXED_VERTEXPROCESSING)) != 0) {
            behaviorFlags &= ~(D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MIXED_VERTEXPROCESSING);
            behaviorFlags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
        }
        if ((behaviorFlags & ANY_VERTEXPROCESSING) == 0) {
            behaviorFlags |= hardware ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING;
        }
    }

    // Resolution
    D3D9DisplayMode resolution;
    if (match->resolution == DXUTMATCH_PRESERVE_INPUT) {
        resolution.width = wanted->present.backBufferWidth;
        resolution.height = wanted->present.backBufferHeight;
    } else {
        D3D9DisplayMode wish = desktop;
        if (match->resolution == DXUTMATCH_CLOSEST_TO_INPUT && wanted != nullptr) {
            wish.width = wanted->present.backBufferWidth;
            wish.height = wanted->present.backBufferHeight;
        } else if (combo->Windowed != 0) {
            wish.width = 640;
            wish.height = 480;
        }
        DXUTFindValidD3D9Resolution_007A7A80(combo, wish, &resolution);
    }

    // Back buffer count
    uint32_t backBufferCount;
    if (match->backBufferCount == DXUTMATCH_PRESERVE_INPUT) {
        backBufferCount = wanted->present.backBufferCount;
    } else if (match->backBufferCount == DXUTMATCH_IGNORE_INPUT) {
        backBufferCount = 1;
    } else {
        backBufferCount = wanted->present.backBufferCount;
        if (backBufferCount > D3DPRESENT_BACK_BUFFERS_MAX) {
            backBufferCount = D3DPRESENT_BACK_BUFFERS_MAX;
        } else if (backBufferCount < 1) {
            backBufferCount = 1;
        }
    }

    // Multisampling, which only works with the "discard" swap effect
    uint32_t multiSampleType = 0;
    uint32_t multiSampleQuality = 0;
    if (wanted == nullptr || wanted->present.swapEffect == D3DSWAPEFFECT_DISCARD) {
        if (match->multiSample == DXUTMATCH_PRESERVE_INPUT) {
            multiSampleType = wanted->present.multiSampleType;
            multiSampleQuality = wanted->present.multiSampleQuality;
        } else if (match->multiSample == DXUTMATCH_CLOSEST_TO_INPUT) {
            const GrowableArray<uint32_t>* types = ListOf<uint32_t>(combo->MultiSampleTypeList);
            const GrowableArray<uint32_t>* qualities = ListOf<uint32_t>(combo->MultiSampleQualityList);
            for (int32_t i = 0; i < types->size; i++) {
                uint32_t type = ElementAt(types, i);
                uint32_t qualityLevels = ElementAt(qualities, i);
                if (Distance(type, wanted->present.multiSampleType) <
                    Distance(multiSampleType, wanted->present.multiSampleType)) {
                    multiSampleType = type;
                    multiSampleQuality = qualityLevels - 1;
                    if (multiSampleQuality >= wanted->present.multiSampleQuality) {
                        multiSampleQuality = wanted->present.multiSampleQuality;
                    }
                }
            }
        }
    }

    // Swap effect
    uint32_t swapEffect;
    if (match->swapEffect == DXUTMATCH_PRESERVE_INPUT) {
        swapEffect = wanted->present.swapEffect;
    } else if (match->swapEffect == DXUTMATCH_IGNORE_INPUT) {
        swapEffect = D3DSWAPEFFECT_DISCARD;
    } else {
        swapEffect = wanted->present.swapEffect;
        if (swapEffect != D3DSWAPEFFECT_DISCARD && swapEffect != D3DSWAPEFFECT_FLIP &&
            swapEffect != D3DSWAPEFFECT_COPY) {
            swapEffect = D3DSWAPEFFECT_DISCARD;
        }
    }

    // Depth and stencil
    GrowableArray<word_t> ranking = {nullptr, 0, 0};
    uint32_t depthStencilFormat;
    bool enableDepthStencil = ChooseDepthStencilFormat(combo, wanted, match, &ranking, &depthStencilFormat);

    // Present flags
    uint32_t presentFlags;
    if (match->presentFlags == DXUTMATCH_PRESERVE_INPUT) {
        presentFlags = wanted->present.flags;
    } else {
        presentFlags = match->presentFlags == DXUTMATCH_IGNORE_INPUT ? 0 : wanted->present.flags;
        if (enableDepthStencil) {
            presentFlags |= D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL;
        }
    }

    // Refresh rate; a window has none of its own
    uint32_t refreshRate = 0;
    if (combo->Windowed == 0) {
        if (match->refreshRate == DXUTMATCH_PRESERVE_INPUT) {
            refreshRate = wanted->present.refreshRate;
        } else {
            uint32_t wish = match->refreshRate == DXUTMATCH_CLOSEST_TO_INPUT ? wanted->present.refreshRate
                                                                             : desktop.refreshRate;
            if (wish != 0) {
                const GrowableArray<D3D9DisplayMode>* modes = DisplayModesOf(combo);
                int32_t bestDistance = 100000;
                for (int32_t i = 0; i < modes->size; i++) {
                    const D3D9DisplayMode& mode = ElementAt(modes, i);
                    if (mode.format != combo->AdapterFormat || mode.height != resolution.height ||
                        mode.width != resolution.width) {
                        continue;
                    }
                    int32_t distance = Distance(mode.refreshRate, wish);
                    if (distance < bestDistance) {
                        refreshRate = mode.refreshRate;
                        bestDistance = distance;
                        if (distance == 0) {
                            break;
                        }
                    }
                }
            }
        }
    }

    // Present interval
    uint32_t presentInterval;
    if (match->presentInterval == DXUTMATCH_PRESERVE_INPUT) {
        presentInterval = wanted->present.presentationInterval;
    } else if (match->presentInterval != DXUTMATCH_IGNORE_INPUT &&
               HasPresentInterval(combo, &wanted->present.presentationInterval)) {
        presentInterval = wanted->present.presentationInterval;
    } else {
        presentInterval = D3DPRESENT_INTERVAL_DEFAULT;
    }

    memset(out, 0, sizeof(*out));
    out->adapterOrdinal = (uint32_t)combo->AdapterOrdinal;
    out->deviceType = (uint32_t)combo->DeviceType;
    out->adapterFormat = combo->AdapterFormat;
    out->behaviorFlags = behaviorFlags;
    out->present.backBufferWidth = resolution.width;
    out->present.backBufferHeight = resolution.height;
    out->present.backBufferFormat = combo->BackBufferFormat;
    out->present.backBufferCount = backBufferCount;
    out->present.multiSampleType = multiSampleType;
    out->present.multiSampleQuality = multiSampleQuality;
    out->present.swapEffect = swapEffect;
    out->present.deviceWindow =
        combo->Windowed != 0 ? DXUTGetHWNDDeviceWindowed_007A6BF0() : DXUTGetHWNDDeviceFullScreen_007A6B80();
    out->present.windowed = combo->Windowed;
    out->present.enableAutoDepthStencil = enableDepthStencil;
    out->present.autoDepthStencilFormat = (int32_t)depthStencilFormat;
    out->present.flags = presentFlags;
    out->present.refreshRate = refreshRate;
    out->present.presentationInterval = presentInterval;

    CGrowableArray_t_SetSizeInternal_0040EBA0(&ranking, 0);  // frees it
}

// ---- std::sort --------------------------------------------------------------------------------

static inline bool Less(const SortEntry* a, const SortEntry* b)
{
    return b->key > a->key;
}

static inline void Swap(SortEntry* a, SortEntry* b)
{
    SortEntry held = *a;
    *a = *b;
    *b = held;
}

// Splits the range around a pivot: smaller keys before it, larger ones after. Returns the run of
// entries equal to the pivot, which are then in their final place. `compare` is only passed on.
// @fn 0x005B9E90 eax(s0,s1,s2,s3)
extern "C" SortRange* UnguardedPartition_005B9E90(SortRange* result, SortEntry* first, SortEntry* last, word_t compare)
{
    int32_t count = (int32_t)((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(SortEntry);
    SortEntry* middle = first + count / 2;
    Median_005B9C30(first, middle, last - 1, compare);

    // The run of entries equal to the pivot, [equalFirst, equalLast).
    SortEntry* equalFirst = middle;
    SortEntry* equalLast = middle + 1;
    while (first < equalFirst && !Less(equalFirst - 1, equalFirst) && !Less(equalFirst, equalFirst - 1)) {
        equalFirst--;
    }
    while (equalLast < last && !Less(equalLast, equalFirst) && !Less(equalFirst, equalLast)) {
        equalLast++;
    }

    // Everything from `greater` on and before `lower` is still to be looked at.
    SortEntry* greater = equalLast;
    SortEntry* lower = equalFirst;
    for (;;) {
        for (; greater < last; greater++) {
            if (Less(equalFirst, greater)) {
                continue;
            }
            if (Less(greater, equalFirst)) {
                break;
            }
            Swap(equalLast++, greater);
        }
        for (; first < lower; lower--) {
            if (Less(lower - 1, equalFirst)) {
                continue;
            }
            if (Less(equalFirst, lower - 1)) {
                break;
            }
            Swap(--equalFirst, lower - 1);
        }

        if (lower == first && greater == last) {
            result->first = equalFirst;
            result->last = equalLast;
            return result;
        }
        if (lower == first) {
            // No room below: move the run up by one.
            if (equalLast != greater) {
                Swap(equalFirst, equalLast);
            }
            equalLast++;
            Swap(equalFirst++, greater++);
        } else if (greater == last) {
            // No room above: move the run down by one.
            lower--;
            equalFirst--;
            if (lower != equalFirst) {
                Swap(lower, equalFirst);
            }
            Swap(equalFirst, --equalLast);
        } else {
            Swap(greater++, --lower);
        }
    }
}
