// DXUT, Microsoft's Direct3D sample framework: creating the device, moving to another adapter,
// choosing settings that come closest to a wish, and enumerating what each adapter can do.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10EnumDeviceInfo_t.h"
#include "mh2/classes/CD3D10EnumOutputInfo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9DeviceCombo_t.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9EnumDeviceInfo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_ABORT = (HResult)0x80004004;
static const HResult RESULT_FAIL = (HResult)0x80004005;
static const HResult RESULT_OUT_OF_MEMORY = (HResult)0x8007000E;
static const HResult RESULT_INVALID_ARGUMENT = (HResult)0x80070057;
static const HResult DXUTERR_DEVICEREMOVED = (HResult)0x8004090A;
static const HResult DXGI_ERROR_NOT_FOUND = (HResult)0x887A0002;

static const uint32_t MONITOR_DEFAULTTOPRIMARY = 1;
static const int32_t GWL_STYLE = -16;
static const int32_t CW_USEDEFAULT = (int32_t)0x80000000;

// D3DDEVTYPE
enum D3D9DeviceType {
    D3DDEVTYPE_HAL = 1,
    D3DDEVTYPE_REF = 2,
    D3DDEVTYPE_SW = 3,
};

// D3DFORMAT
enum D3D9Format {
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_D32 = 71,
    D3DFMT_D16 = 80,
};

// D3DSWAPEFFECT
enum D3D9SwapEffect {
    D3DSWAPEFFECT_DISCARD = 1,
    D3DSWAPEFFECT_COPY = 3,
};

static const uint32_t D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40;
static const uint32_t D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL = 2;
static const uint32_t D3DPRESENT_INTERVAL_DEFAULT = 0;
static const uint32_t D3DUSAGE_DEPTHSTENCIL = 2;
static const int32_t D3DRTYPE_SURFACE = 1;
static const int32_t D3DMULTISAMPLE_16_SAMPLES = 16;

// D3D10_DRIVER_TYPE
enum D3D10DriverType {
    D3D10_DRIVER_TYPE_HARDWARE = 0,
    D3D10_DRIVER_TYPE_REFERENCE = 1,
};

static const uint32_t D3D10_SDK_VERSION = 29;
static const uint32_t D3D10_MAX_MULTISAMPLE_SAMPLE_COUNT = 32;

struct WinRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
};

// MONITORINFO
struct MonitorInfo {
    uint32_t size;
    WinRect monitor;
    WinRect work;
    uint32_t flags;
};
MH2_SIZE(MonitorInfo, 0x28);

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

// DXGI_OUTPUT_DESC
struct DxgiOutputDesc {
    wchar16 deviceName[32];
    WinRect desktopCoordinates;
    int32_t attachedToDesktop;
    int32_t rotation;
    void* monitor;
};
MH2_SIZE(DxgiOutputDesc, 0x5C);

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

// CD3D9EnumDSMSConflict: a depth format and a multisample type that do not work together.
struct DepthMultiSampleConflict {
    uint32_t depthStencilFormat;
    uint32_t multiSampleType;
};
MH2_SIZE(DepthMultiSampleConflict, 8);

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<word_t>, 0xC);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];     // CRITICAL_SECTION
extern const uint8_t g_IID_IDXGIDevice_0063909C[];  // GUID

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
int32_t imp_GetMonitorInfoW(void* monitor, MonitorInfo* info);
int32_t imp_GetWindowLongW(void* window, int32_t index);
int32_t imp_AdjustWindowRect(WinRect* rect, uint32_t style, int32_t hasMenu);

// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x007A5D00 al(ecx)
bool DXUTState_t_GetDeviceCreated_007A5D00(DXUTState_t* self);
// @abi 0x004924C0 eax(ecx)
void* DXUTState_t_GetAdapterMonitor_004924C0(DXUTState_t* self);
// @abi 0x004022B0 void(ecx,s0:b)
void DXUTState_t_SetAutoChangeAdapter_004022B0(DXUTState_t* self, bool value);

// @abi 0x004C1540 al()
bool DXUTIsWindowed_004C1540();
// @abi 0x00408620 eax()
void* DXUTGetHWND_00408620();
// @abi 0x007A6AF0 eax()
void* DXUTGetHWNDFocus_007A6AF0();
// @abi 0x007A6BF0 eax()
void* DXUTGetHWNDDeviceWindowed_007A6BF0();
// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x007A6FB0 eax()
void* DXUTGetDXGIFactory_007A6FB0();
// @abi 0x004142A0 eax(s0,s1)
void* DXUTMonitorFromWindow_004142A0(void* window, uint32_t flags);
// @abi 0x0040A2E0 eax(s0,s1)
HResult DXUTGetAdapterOrdinalFromMonitor_0040A2E0(void* monitor, int32_t* adapterOrdinal);
// @abi 0x00403CE0 eax(s0,s1)
HResult DXUTGetOutputOrdinalFromMonitor_00403CE0(void* monitor, int32_t* outputOrdinal);
// @abi 0x007A6F00 eax(s0)
DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);
// @abi 0x004034B0 al(s0)
bool DXUTIsD3D9Settings_004034B0(const DXUTDeviceSettings* settings);
// @abi 0x007A8DE0 eax(s0,s1,s2)
HResult DXUTFindValidDeviceSettings_007A8DE0(DXUTDeviceSettings* out, const DXUTDeviceSettings* in,
                                             const DXUTMatchOptions* options);
// @abi 0x0040AF80 eax(s0,s1,s2,s3:b,s4:b)
HResult DXUTChangeDevice_0040AF80(DXUTDeviceSettings* settings, void* deviceFromApp9, void* deviceFromApp10,
                                  bool forceRecreate, bool clipWindowToSingleAdapter);
// @abi 0x007A70D0 eax(s0,s1,s2,s3,s4,s5)
HResult DXUTCreateWindow_007A70D0(const wchar16* title, void* instance, void* icon, void* menu, int32_t x, int32_t y);
// @abi 0x00403011 void(s0)
void DXUTDisplayErrorMessage_00403011(HResult error);
// @abi 0x0040AE00 void(s0)
void DXUTShutdown_0040AE00(int32_t exitCode);
// @abi 0x004073A0 void(s0:b,s1:b)
void DXUTPause_004073A0(bool pauseTime, bool pauseRendering);
// @abi 0x0040E690 eax(s0)
uint32_t DXUTGetAlphaOrColorChannelBits_0040E690(uint32_t format);
// @abi 0x00414130 eax(s0,s1,s2,s3,s4,s5)
HResult DXUT_Dynamic_D3D10CreateDevice_00414130(void* adapter, int32_t driverType, uint32_t flags, word_t unused,
                                                uint32_t sdkVersion, void** device);

// @abi 0x0040F9A0 eax(ecx,s0)
HResult CGrowableArray_t_Add_0040F9A0(GrowableArray<word_t>* self, const word_t* value);
// @abi 0x007A7D50 eax(ecx,s0)
HResult CGrowableArray_t_Add_007A7D50(GrowableArray<DepthMultiSampleConflict>* self,
                                      const DepthMultiSampleConflict* value);
// @abi 0x00411310 void(ecx)
void CD3D10EnumOutputInfo_t_Dtor_00411310(CD3D10EnumOutputInfo_t* self);
// @abi 0x00411380 void(ecx)
void CD3D9EnumDeviceInfo_t_Dtor_00411380(CD3D9EnumDeviceInfo_t* self);
// @abi 0x0040FD50 eax(ecx,s0)
HResult CD3D10Enumeration_t_EnumerateDisplayModes_0040FD50(CD3D10Enumeration_t* self, CD3D10EnumOutputInfo_t* output);
// @abi 0x004115E0 eax(ecx,s0,s1,s2)
HResult CD3D9Enumeration_t_EnumerateDeviceCombos_004115E0(CD3D9Enumeration_t* self, CD3D9EnumAdapterInfo_t* adapter,
                                                          CD3D9EnumDeviceInfo_t* device,
                                                          const GrowableArray<word_t>* adapterFormats);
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
template <class T> static inline GrowableArray<T>* ListOf(int32_t (&words)[3])
{
    return (GrowableArray<T>*)words;
}

// CGrowableArray::GetAt; a bad index is reported, then used all the same.
template <class T> static inline T& ElementAt(const GrowableArray<T>* list, int32_t index)
{
    if (index < 0 || index >= list->size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", DXUT_MISC_H, 0x58);
    }
    return list->data[index];
}

static inline void ReleaseInterface(void* object)
{
    CallStd<uint32_t>(VFUNC(object, 0x08), object);  // Release
}

// Asks for settings close to the wish in everything but the output, which is left unset.
static inline void MatchClosestExceptOutput(DXUTMatchOptions& options)
{
    options.apiVersion = DXUTMATCH_CLOSEST_TO_INPUT;
    options.adapterOrdinal = DXUTMATCH_CLOSEST_TO_INPUT;
    options.deviceType = DXUTMATCH_CLOSEST_TO_INPUT;
    options.windowed = DXUTMATCH_CLOSEST_TO_INPUT;
    options.adapterFormat = DXUTMATCH_CLOSEST_TO_INPUT;
    options.vertexProcessing = DXUTMATCH_CLOSEST_TO_INPUT;
    options.resolution = DXUTMATCH_CLOSEST_TO_INPUT;
    options.backBufferFormat = DXUTMATCH_CLOSEST_TO_INPUT;
    options.backBufferCount = DXUTMATCH_CLOSEST_TO_INPUT;
    options.multiSample = DXUTMATCH_CLOSEST_TO_INPUT;
    options.swapEffect = DXUTMATCH_CLOSEST_TO_INPUT;
    options.depthFormat = DXUTMATCH_CLOSEST_TO_INPUT;
    options.stencilFormat = DXUTMATCH_CLOSEST_TO_INPUT;
    options.presentFlags = DXUTMATCH_CLOSEST_TO_INPUT;
    options.refreshRate = DXUTMATCH_CLOSEST_TO_INPUT;
    options.presentInterval = DXUTMATCH_CLOSEST_TO_INPUT;
}

static inline int32_t Distance(uint32_t a, uint32_t b)
{
    int32_t difference = (int32_t)(a - b);
    return difference < 0 ? (int32_t)(0u - (uint32_t)difference) : difference;
}

// How far a display mode's size is from the wanted one.
template <class Mode> static inline int32_t SizeDistance(const Mode& a, const Mode& b)
{
    return (int32_t)((uint32_t)Distance(a.height, b.height) + (uint32_t)Distance(a.width, b.width));
}

// ---- Creating and changing the device ---------------------------------------------------------

// If the window was dragged to a monitor of another adapter, moves the device to that adapter.
// @fn 0x0040BF70 void()
extern "C" void DXUTCheckForWindowChangingMonitors_0040BF70()
{
    if (!LockedGet(GetDXUTState_0043189B()->AutoChangeAdapter)) {
        return;
    }
    if (LockedGet(GetDXUTState_0043189B()->IgnoreSizeChange)) {
        return;
    }
    if (!DXUTState_t_GetDeviceCreated_007A5D00(GetDXUTState_0043189B()) || !DXUTIsWindowed_004C1540()) {
        return;
    }

    void* windowMonitor = DXUTMonitorFromWindow_004142A0(DXUTGetHWND_00408620(), MONITOR_DEFAULTTOPRIMARY);
    if (windowMonitor == DXUTState_t_GetAdapterMonitor_004924C0(GetDXUTState_0043189B())) {
        return;
    }
    int32_t ordinal;
    if (DXUTGetAdapterOrdinalFromMonitor_0040A2E0(windowMonitor, &ordinal) < 0) {
        return;
    }

    DXUTDeviceSettings current;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&current);
    if (DXUTIsD3D9Settings_004034B0(&settings)) {
        settings.d3d9.adapterOrdinal = ordinal;
    } else {
        settings.d3d10.adapterOrdinal = ordinal;
        if (DXUTGetOutputOrdinalFromMonitor_00403CE0(windowMonitor, &ordinal) >= 0) {
            settings.d3d10.output = ordinal;
        }
    }

    DXUTMatchOptions options;  // DXUT forgets to set options.output
    MatchClosestExceptOutput(options);
    options.apiVersion = DXUTMATCH_PRESERVE_INPUT;
    options.adapterOrdinal = DXUTMATCH_PRESERVE_INPUT;
    if (DXUTFindValidDeviceSettings_007A8DE0(&settings, &settings, &options) < 0) {
        return;
    }

    HResult result = DXUTChangeDevice_0040AF80(&settings, nullptr, nullptr, false, false);
    if (result == RESULT_ABORT) {
        // The application turned the new settings down, so do not try again.
        DXUTState_t_SetAutoChangeAdapter_004022B0(GetDXUTState_0043189B(), false);
    } else if (result < 0) {
        DXUTShutdown_0040AE00(0);
        DXUTPause_004073A0(false, false);
    }
}

// The graphics card is gone: unless the application's callback refuses, looks for another device
// that is close to the current settings.
// @fn 0x0040C160 eax()
extern "C" HResult DXUTHandleDeviceRemoved_0040C160()
{
    void* deviceRemoved = LockedGet(GetDXUTState_0043189B()->DeviceRemovedFunc);
    if (deviceRemoved != nullptr) {
        void* userContext = LockedGet(GetDXUTState_0043189B()->DeviceRemovedFuncUserContext);
        if (!CallStd<bool>(deviceRemoved, userContext)) {
            return DXUTERR_DEVICEREMOVED;
        }
    }

    DXUTDeviceSettings* settings = (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    DXUTMatchOptions options;  // DXUT forgets to set options.output
    MatchClosestExceptOutput(options);
    if (DXUTFindValidDeviceSettings_007A8DE0(settings, settings, &options) < 0) {
        return DXUTERR_DEVICEREMOVED;
    }
    if (DXUTChangeDevice_0040AF80(settings, nullptr, nullptr, true, false) < 0) {
        return DXUTERR_DEVICEREMOVED;
    }
    return RESULT_OK;
}

// Creates the device from the settings, and the window first if there is none. Unless told to
// keep the settings as they are, replaces them with the closest ones that work.
// @fn 0x0040E220 eax(s0,s1:b,s2:b)
extern "C" HResult DXUTCreateDevice_0040E220(DXUTDeviceSettings* settings, bool preserveInput,
                                             bool clipWindowToSingleAdapter)
{
    LockedSet(GetDXUTState_0043189B()->DeviceCreateCalled, true);

    if (!LockedGet(GetDXUTState_0043189B()->WindowCreated)) {
        // An earlier attempt to create the window must have failed.
        if (LockedGet(GetDXUTState_0043189B()->WindowCreateCalled)) {
            return RESULT_FAIL;
        }
        HResult result =
            DXUTCreateWindow_007A70D0(u"Direct3D Window", nullptr, nullptr, nullptr, CW_USEDEFAULT, CW_USEDEFAULT);
        if (result < 0) {
            return result;
        }
    }

    if (!preserveInput) {
        DXUTMatchOptions options;
        MatchClosestExceptOutput(options);
        options.output = DXUTMATCH_CLOSEST_TO_INPUT;
        HResult result = DXUTFindValidDeviceSettings_007A8DE0(settings, settings, &options);
        if (result < 0) {
            DXUTDisplayErrorMessage_00403011(result);
            return result;
        }
    }

    HResult result = DXUTChangeDevice_0040AF80(settings, nullptr, nullptr, false, clipWindowToSingleAdapter);
    return result < 0 ? result : RESULT_OK;
}

// ---- Choosing settings ------------------------------------------------------------------------

// Fills in the ideal Direct3D 9 settings: the wished value where the match options care for the
// input, else a default. Whether a device supports them is not checked here.
// @fn 0x0040E860 void(s0,s1,s2)
extern "C" void DXUTBuildOptimalD3D9DeviceSettings_0040E860(DXUTD3D9DeviceSettings* optimal,
                                                            const DXUTD3D9DeviceSettings* wish,
                                                            const DXUTMatchOptions* options)
{
    void* d3d9 = DXUTGetD3D9Object_0041E650();
    D3D9DisplayMode desktop;
    memset(optimal, 0, sizeof(*optimal));

    if (options->adapterOrdinal == DXUTMATCH_IGNORE_INPUT) {
        optimal->adapterOrdinal = 0;
    } else {
        optimal->adapterOrdinal = wish->adapterOrdinal;
    }

    if (options->deviceType == DXUTMATCH_IGNORE_INPUT) {
        optimal->deviceType = D3DDEVTYPE_HAL;
    } else {
        optimal->deviceType = wish->deviceType;
    }

    if (options->windowed == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.windowed = 1;
    } else {
        optimal->present.windowed = wish->present.windowed;
    }

    if (options->adapterFormat == DXUTMATCH_IGNORE_INPUT) {
        // The desktop's format, but at least 8 bits per channel in full screen.
        CallStd<HResult>(VFUNC(d3d9, 0x20), d3d9, optimal->adapterOrdinal, &desktop);  // GetAdapterDisplayMode
        if (optimal->present.windowed == 0 && DXUTGetAlphaOrColorChannelBits_0040E690(desktop.format) < 8) {
            optimal->adapterFormat = D3DFMT_X8R8G8B8;
        } else {
            optimal->adapterFormat = desktop.format;
        }
    } else {
        optimal->adapterFormat = wish->adapterFormat;
    }

    if (options->vertexProcessing == DXUTMATCH_IGNORE_INPUT) {
        optimal->behaviorFlags = D3DCREATE_HARDWARE_VERTEXPROCESSING;
    } else {
        optimal->behaviorFlags = wish->behaviorFlags;
    }

    if (options->resolution == DXUTMATCH_IGNORE_INPUT) {
        if (optimal->present.windowed != 0) {
            optimal->present.backBufferWidth = 640;
            optimal->present.backBufferHeight = 480;
        } else {
            CallStd<HResult>(VFUNC(d3d9, 0x20), d3d9, optimal->adapterOrdinal, &desktop);  // GetAdapterDisplayMode
            optimal->present.backBufferWidth = desktop.width;
            optimal->present.backBufferHeight = desktop.height;
        }
    } else {
        optimal->present.backBufferWidth = wish->present.backBufferWidth;
        optimal->present.backBufferHeight = wish->present.backBufferHeight;
    }

    if (options->backBufferFormat == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.backBufferFormat = optimal->adapterFormat;
    } else {
        optimal->present.backBufferFormat = wish->present.backBufferFormat;
    }

    if (options->backBufferCount == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.backBufferCount = 1;
    } else {
        optimal->present.backBufferCount = wish->present.backBufferCount;
    }

    if (options->multiSample == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.multiSampleType = 0;
        optimal->present.multiSampleQuality = 0;
    } else {
        optimal->present.multiSampleType = wish->present.multiSampleType;
        optimal->present.multiSampleQuality = wish->present.multiSampleQuality;
    }

    if (options->swapEffect == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.swapEffect = D3DSWAPEFFECT_DISCARD;
    } else {
        optimal->present.swapEffect = wish->present.swapEffect;
    }

    if (options->depthFormat == DXUTMATCH_IGNORE_INPUT && options->stencilFormat == DXUTMATCH_IGNORE_INPUT) {
        bool lowColor = DXUTGetAlphaOrColorChannelBits_0040E690(optimal->present.backBufferFormat) < 8;
        optimal->present.autoDepthStencilFormat = lowColor ? D3DFMT_D16 : D3DFMT_D32;
    } else {
        optimal->present.autoDepthStencilFormat = wish->present.autoDepthStencilFormat;
    }

    if (options->presentFlags == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.flags = D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL;
    } else {
        optimal->present.flags = wish->present.flags;
    }

    if (options->refreshRate == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.refreshRate = 0;
    } else {
        optimal->present.refreshRate = wish->present.refreshRate;
    }

    if (options->presentInterval == DXUTMATCH_IGNORE_INPUT) {
        optimal->present.presentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
    } else {
        optimal->present.presentationInterval = wish->present.presentationInterval;
    }
}

// Finds the adapter's display mode closest in size to the wanted one. A window can have any
// size, so there the wish is the answer. If nothing is found the wish is returned with an error.
// @fn 0x007A7A80 eax(s0,s1:4,s5)
extern "C" HResult DXUTFindValidD3D9Resolution_007A7A80(const CD3D9DeviceCombo_t* combo, D3D9DisplayMode wanted,
                                                        D3D9DisplayMode* found)
{
    D3D9DisplayMode best = {0, 0, 0, 0};
    if (combo->Windowed != 0) {
        *found = wanted;
        return RESULT_OK;
    }

    CD3D9EnumAdapterInfo_t* adapter = AT(CD3D9EnumAdapterInfo_t*, combo, 0x50);
    const GrowableArray<D3D9DisplayMode>* modes = ListOf<D3D9DisplayMode>(adapter->DisplayModeList);
    int32_t bestDistance = 100000;
    for (int32_t i = 0; i < modes->size; i++) {
        const D3D9DisplayMode& mode = ElementAt(modes, i);
        if (mode.format != combo->AdapterFormat) {
            continue;
        }
        int32_t distance = SizeDistance(mode, wanted);
        if (distance < bestDistance) {
            best = mode;
            bestDistance = distance;
            if (distance == 0) {
                break;
            }
        }
    }

    if (best.width == 0) {
        *found = wanted;
        return RESULT_FAIL;
    }
    *found = best;
    return RESULT_OK;
}

// The same for Direct3D 10, except that a window is made no larger than what fits on the
// monitor's work area with its borders.
// @fn 0x0040F7C0 eax(s0,s1:7,s8)
extern "C" HResult DXUTFindValidD3D10Resolution_0040F7C0(const CD3D10DeviceCombo_t* combo, DxgiMode wanted,
                                                         DxgiMode* found)
{
    DxgiMode best = {0, 0, 0, 0, 0, 0, 0};
    CD3D10EnumOutputInfo_t* output;

    if (combo->Windowed != 0) {
        *found = wanted;

        output = AT(CD3D10EnumOutputInfo_t*, combo, 0x34);
        MonitorInfo info;
        info.size = sizeof(info);
        imp_GetMonitorInfoW(((const DxgiOutputDesc*)output->Desc)->monitor, &info);

        // What the borders add to a window as large as the work area is what the picture must lose.
        uint32_t workWidth = (uint32_t)info.work.right - (uint32_t)info.work.left;
        uint32_t workHeight = (uint32_t)info.work.bottom - (uint32_t)info.work.top;
        WinRect window = info.work;
        imp_AdjustWindowRect(&window, imp_GetWindowLongW(DXUTGetHWNDDeviceWindowed_007A6BF0(), GWL_STYLE), 0);
        uint32_t maxWidth = workWidth * 2 - (uint32_t)window.right + (uint32_t)window.left;
        uint32_t maxHeight = workHeight * 2 - (uint32_t)window.bottom + (uint32_t)window.top;

        found->width = found->width < maxWidth ? found->width : maxWidth;
        found->height = found->height < maxHeight ? found->height : maxHeight;
        return RESULT_OK;
    }

    output = AT(CD3D10EnumOutputInfo_t*, combo, 0x34);
    const GrowableArray<DxgiMode>* modes = ListOf<DxgiMode>(output->DisplayModeList);
    int32_t bestDistance = 100000;
    for (int32_t i = 0; i < modes->size; i++) {
        const DxgiMode& mode = ElementAt(modes, i);
        int32_t distance = SizeDistance(mode, wanted);
        if (distance < bestDistance) {
            best = mode;
            bestDistance = distance;
            if (distance == 0) {
                break;
            }
        }
    }

    if (best.width == 0) {
        *found = wanted;
        return RESULT_FAIL;
    }
    *found = best;
    return RESULT_OK;
}

// ---- CGrowableArray::SetSizeInternal ----------------------------------------------------------

// Makes room for `size` elements, at least doubling the storage; size 0 frees it.
template <class T> static inline HResult SetSizeInternal(GrowableArray<T>* list, int32_t size)
{
    if (size < 0) {
        _wassert_00616F0C(u"false", DXUT_MISC_H, 0x149);
        return RESULT_INVALID_ARGUMENT;
    }
    if (size == 0) {
        if (list->data != nullptr) {
            free(list->data);
            list->data = nullptr;
        }
        list->maxSize = 0;
        list->size = 0;
        return RESULT_OK;
    }
    if (list->data == nullptr || size > list->maxSize) {
        uint32_t oldMax = (uint32_t)list->maxSize;
        uint32_t growBy = oldMax != 0 ? oldMax : 16;
        if (oldMax + growBy > 0x7FFFFFFF) {
            growBy = 0x7FFFFFFF - oldMax;
        }
        int32_t grown = (int32_t)(oldMax + growBy);
        int32_t newMax = size > grown ? size : grown;
        if (0xFFFFFFFFu / (uint32_t)newMax < sizeof(T)) {  // the byte count would overflow
            return RESULT_INVALID_ARGUMENT;
        }
        T* data = (T*)realloc(list->data, (uint32_t)newMax * sizeof(T));
        if (data == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
        list->data = data;
        list->maxSize = newMax;
    }
    return RESULT_OK;
}

// For single words: numbers or pointers.
// @fn 0x0040EBA0 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_SetSizeInternal_0040EBA0(GrowableArray<word_t>* self, int32_t size)
{
    return SetSizeInternal(self, size);
}

// @fn 0x0040EC70 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_SetSizeInternal_0040EC70(GrowableArray<D3D9DisplayMode>* self, int32_t size)
{
    return SetSizeInternal(self, size);
}

// @fn 0x0040ED40 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_SetSizeInternal_0040ED40(GrowableArray<DepthMultiSampleConflict>* self, int32_t size)
{
    return SetSizeInternal(self, size);
}

// @fn 0x0040EE10 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_SetSizeInternal_0040EE10(GrowableArray<DxgiMode>* self, int32_t size)
{
    return SetSizeInternal(self, size);
}

// ---- Direct3D 9 enumeration -------------------------------------------------------------------

// Lists the depth formats that work with the combination's adapter and back buffer formats.
// @fn 0x0040FAC0 void(ecx,s0)
extern "C" void CD3D9Enumeration_t_BuildDepthStencilFormatList_0040FAC0(CD3D9Enumeration_t* self,
                                                                        CD3D9DeviceCombo_t* combo)
{
    const GrowableArray<word_t>* possible = ListOf<word_t>(self->DepthStencilPossibleList);
    for (int32_t i = 0; i < possible->size; i++) {
        word_t format = ElementAt(possible, i);
        // CheckDeviceFormat
        HResult result = CallStd<HResult>(VFUNC(self->D3D9, 0x28), self->D3D9, combo->AdapterOrdinal, combo->DeviceType,
                                          combo->AdapterFormat, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE,
                                          (uint32_t)format);
        if (result < 0) {
            continue;
        }
        // CheckDepthStencilMatch
        result = CallStd<HResult>(VFUNC(self->D3D9, 0x30), self->D3D9, combo->AdapterOrdinal, combo->DeviceType,
                                  combo->AdapterFormat, combo->BackBufferFormat, (uint32_t)format);
        if (result >= 0) {
            CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(combo->DepthStencilFormatList), &format);
        }
    }
}

// Lists the multisample types that work with the combination, each with its number of quality
// levels in a second list.
// @fn 0x0040FB60 void(ecx,s0)
extern "C" void CD3D9Enumeration_t_BuildMultiSampleTypeList_0040FB60(CD3D9Enumeration_t* self, CD3D9DeviceCombo_t* combo)
{
    const GrowableArray<word_t>* possible = ListOf<word_t>(self->MultiSampleTypeList);
    for (int32_t i = 0; i < possible->size; i++) {
        word_t type = ElementAt(possible, i);
        uint32_t qualityLevels;
        // CheckDeviceMultiSampleType
        HResult result = CallStd<HResult>(VFUNC(self->D3D9, 0x2C), self->D3D9, combo->AdapterOrdinal, combo->DeviceType,
                                          combo->BackBufferFormat, combo->Windowed, (uint32_t)type, &qualityLevels);
        if (result < 0) {
            continue;
        }
        CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(combo->MultiSampleTypeList), &type);
        uint32_t maxLevels = (uint32_t)self->MultisampleQualityMax + 1;
        word_t levels = qualityLevels > maxLevels ? maxLevels : qualityLevels;
        CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(combo->MultiSampleQualityList), &levels);
    }
}

// Lists the pairs of the combination's depth formats and multisample types that cannot be used
// together.
// @fn 0x0040FC00 void(ecx,s0)
extern "C" void CD3D9Enumeration_t_BuildDSMSConflictList_0040FC00(CD3D9Enumeration_t* self, CD3D9DeviceCombo_t* combo)
{
    const GrowableArray<word_t>* depthFormats = ListOf<word_t>(combo->DepthStencilFormatList);
    const GrowableArray<word_t>* multiSampleTypes = ListOf<word_t>(combo->MultiSampleTypeList);
    for (int32_t i = 0; i < depthFormats->size; i++) {
        uint32_t depthFormat = (uint32_t)ElementAt(depthFormats, i);
        for (int32_t j = 0; j < multiSampleTypes->size; j++) {
            uint32_t type = (uint32_t)ElementAt(multiSampleTypes, j);
            // CheckDeviceMultiSampleType
            HResult result = CallStd<HResult>(VFUNC(self->D3D9, 0x2C), self->D3D9, combo->AdapterOrdinal,
                                              combo->DeviceType, depthFormat, combo->Windowed, type, (uint32_t*)nullptr);
            if (result < 0) {
                DepthMultiSampleConflict conflict;
                conflict.depthStencilFormat = depthFormat;
                conflict.multiSampleType = type;
                CGrowableArray_t_Add_007A7D50(ListOf<DepthMultiSampleConflict>(combo->DSMSConflictList), &conflict);
            }
        }
    }
}

// Lets the enumeration try every multisample type: none, non-maskable, and 2 to 16 samples.
// @fn 0x007A7F40 void(ecx)
extern "C" void CD3D9Enumeration_t_ResetPossibleMultisampleTypeList_007A7F40(CD3D9Enumeration_t* self)
{
    GrowableArray<word_t>* types = ListOf<word_t>(self->MultiSampleTypeList);
    CGrowableArray_t_SetSizeInternal_0040EBA0(types, 0);
    for (int32_t i = 0; i <= D3DMULTISAMPLE_16_SAMPLES; i++) {
        word_t type = (word_t)i;
        CGrowableArray_t_Add_0040F9A0(types, &type);
    }
}

// Whether a device of this type can be created, tried out with a tiny window buffer. The
// hardware device is taken as working.
static bool CanCreateDevice(CD3D9Enumeration_t* self, const CD3D9EnumAdapterInfo_t* adapter,
                            const CD3D9EnumDeviceInfo_t* info)
{
    if (info->DeviceType == D3DDEVTYPE_HAL) {
        return true;
    }
    D3D9DisplayMode mode;
    // GetAdapterDisplayMode, always of the first adapter
    CallStd<HResult>(VFUNC(self->D3D9, 0x20), self->D3D9, 0, &mode);

    D3D9PresentParameters present;
    memset(&present, 0, sizeof(present));
    present.backBufferWidth = 1;
    present.backBufferHeight = 1;
    present.backBufferFormat = mode.format;
    present.backBufferCount = 1;
    present.swapEffect = D3DSWAPEFFECT_COPY;
    present.windowed = 1;
    present.deviceWindow = DXUTGetHWNDFocus_007A6AF0();

    void* d3d9 = self->D3D9;
    void* device = nullptr;
    void* focusWindow = DXUTGetHWNDFocus_007A6AF0();
    // CreateDevice
    HResult result = CallStd<HResult>(VFUNC(d3d9, 0x40), d3d9, adapter->AdapterOrdinal, info->DeviceType, focusWindow,
                                      D3DCREATE_HARDWARE_VERTEXPROCESSING, &present, &device);
    if (result < 0) {
        return false;
    }
    if (device != nullptr) {
        ReleaseInterface(device);
    }
    return true;
}

// Lists the adapter's device types that work, each with its possible setting combinations.
// @fn 0x00411CF0 eax(ecx,s0,s1)
extern "C" HResult CD3D9Enumeration_t_EnumerateDevices_00411CF0(CD3D9Enumeration_t* self, CD3D9EnumAdapterInfo_t* adapter,
                                                                const GrowableArray<word_t>* adapterFormats)
{
    const int32_t deviceTypes[] = {D3DDEVTYPE_HAL, D3DDEVTYPE_SW, D3DDEVTYPE_REF};
    for (int32_t deviceType : deviceTypes) {
        CD3D9EnumDeviceInfo_t* info = (CD3D9EnumDeviceInfo_t*)Mem_Alloc_00580ED0(sizeof(CD3D9EnumDeviceInfo_t));
        if (info == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
        GrowableArray<word_t>* combos = ListOf<word_t>(info->DeviceSettingsComboList);
        combos->data = nullptr;
        combos->size = 0;
        combos->maxSize = 0;
        info->AdapterOrdinal = adapter->AdapterOrdinal;
        info->DeviceType = deviceType;

        // GetDeviceCaps
        HResult result = CallStd<HResult>(VFUNC(self->D3D9, 0x38), self->D3D9, adapter->AdapterOrdinal, deviceType,
                                          (void*)info->Caps);
        if (result >= 0 && CanCreateDevice(self, adapter, info) &&
            CD3D9Enumeration_t_EnumerateDeviceCombos_004115E0(self, adapter, info, adapterFormats) >= 0 &&
            combos->size > 0) {
            CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(adapter->DeviceInfoList), (const word_t*)&info);
        } else {
            CD3D9EnumDeviceInfo_t_Dtor_00411380(info);
            Mem_Free_00580EF0(info);
        }
    }
    return RESULT_OK;
}

// ---- Direct3D 10 enumeration ------------------------------------------------------------------

// Destructor: deletes the adapter's outputs, devices and setting combinations, and releases it.
// Each list is emptied twice, the second time as the member is destroyed.
// @fn 0x00411460 void(ecx)
extern "C" void CD3D10EnumAdapterInfo_t_Dtor_00411460(CD3D10EnumAdapterInfo_t* self)
{
    GrowableArray<word_t>* outputs = ListOf<word_t>(self->OutputInfoList);
    for (int32_t i = 0; i < outputs->size; i++) {
        CD3D10EnumOutputInfo_t* output = (CD3D10EnumOutputInfo_t*)ElementAt(outputs, i);
        if (output != nullptr) {
            CD3D10EnumOutputInfo_t_Dtor_00411310(output);
            Mem_Free_00580EF0(output);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(outputs, 0);

    GrowableArray<word_t>* devices = ListOf<word_t>(self->DeviceInfoList);
    for (int32_t i = 0; i < devices->size; i++) {
        CD3D10EnumDeviceInfo_t* device = (CD3D10EnumDeviceInfo_t*)ElementAt(devices, i);
        if (device != nullptr) {
            Mem_Free_00580EF0(device);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(devices, 0);

    GrowableArray<word_t>* combos = ListOf<word_t>(self->DeviceSettingsComboList);
    for (int32_t i = 0; i < combos->size; i++) {
        CD3D10DeviceCombo_t* combo = (CD3D10DeviceCombo_t*)ElementAt(combos, i);
        if (combo != nullptr) {
            CGrowableArray_t_SetSizeInternal_0040EBA0(&AT(GrowableArray<word_t>, combo, 0x20), 0);  // sample qualities
            CGrowableArray_t_SetSizeInternal_0040EBA0(&AT(GrowableArray<word_t>, combo, 0x14), 0);  // sample counts
            Mem_Free_00580EF0(combo);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(combos, 0);

    if (self->Adapter != nullptr) {
        ReleaseInterface(self->Adapter);
        self->Adapter = nullptr;
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(combos, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(devices, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(outputs, 0);
}

// Lists the adapter's outputs that have at least one display mode.
// @fn 0x004118F0 eax(ecx,s0)
extern "C" HResult CD3D10Enumeration_t_EnumerateOutputs_004118F0(CD3D10Enumeration_t* self, CD3D10EnumAdapterInfo_t* adapter)
{
    for (int32_t i = 0;; i++) {
        void* output = nullptr;
        // EnumOutputs
        HResult result = CallStd<HResult>(VFUNC(adapter->Adapter, 0x1C), adapter->Adapter, i, &output);
        if (result == DXGI_ERROR_NOT_FOUND) {
            return RESULT_OK;
        }
        if (result < 0) {
            return result;
        }

        CD3D10EnumOutputInfo_t* info = (CD3D10EnumOutputInfo_t*)Mem_Alloc_00580ED0(sizeof(CD3D10EnumOutputInfo_t));
        if (info == nullptr) {
            if (output != nullptr) {
                ReleaseInterface(output);
            }
            return RESULT_OUT_OF_MEMORY;
        }
        GrowableArray<DxgiMode>* modes = ListOf<DxgiMode>(info->DisplayModeList);
        modes->data = nullptr;
        modes->size = 0;
        modes->maxSize = 0;
        memset(info, 0, sizeof(*info));
        CallStd<HResult>(VFUNC(output, 0x1C), output, (void*)info->Desc);  // GetDesc
        info->Output = i;
        info->DXGIOutput = output;
        CD3D10Enumeration_t_EnumerateDisplayModes_0040FD50(self, info);

        if (modes->size <= 0) {
            CD3D10EnumOutputInfo_t_Dtor_00411310(info);
            Mem_Free_00580EF0(info);
            continue;
        }
        result = CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(adapter->OutputInfoList), (const word_t*)&info);
        if (result < 0) {
            CD3D10EnumOutputInfo_t_Dtor_00411310(info);
            Mem_Free_00580EF0(info);
            return result;
        }
    }
}

// Lists the driver types of the adapter that can create a device. The reference device replaces
// the adapter's interface with its own.
// @fn 0x0040FFA0 eax(ecx,s0)
extern "C" HResult CD3D10Enumeration_t_EnumerateDevices_0040FFA0(CD3D10Enumeration_t* self, CD3D10EnumAdapterInfo_t* adapter)
{
    (void)self;
    const int32_t driverTypes[] = {D3D10_DRIVER_TYPE_HARDWARE, D3D10_DRIVER_TYPE_REFERENCE};
    for (int32_t driverType : driverTypes) {
        CD3D10EnumDeviceInfo_t* info = (CD3D10EnumDeviceInfo_t*)Mem_Alloc_00580ED0(sizeof(CD3D10EnumDeviceInfo_t));
        if (info == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
        info->AdapterOrdinal = adapter->AdapterOrdinal;
        info->DeviceType = driverType;

        void* device = nullptr;
        void* dxgiAdapter = driverType == D3D10_DRIVER_TYPE_HARDWARE ? adapter->Adapter : nullptr;
        if (DXUT_Dynamic_D3D10CreateDevice_00414130(dxgiAdapter, driverType, 0, 0, D3D10_SDK_VERSION, &device) < 0) {
            Mem_Free_00580EF0(info);
            continue;
        }

        if (driverType != D3D10_DRIVER_TYPE_HARDWARE) {
            void* dxgiDevice = nullptr;
            // QueryInterface
            HResult result = CallStd<HResult>(VFUNC(device, 0x00), device, (const void*)g_IID_IDXGIDevice_0063909C, &dxgiDevice);
            if (result >= 0 && dxgiDevice != nullptr) {
                if (adapter->Adapter != nullptr) {
                    ReleaseInterface(adapter->Adapter);
                    adapter->Adapter = nullptr;
                }
                CallStd<HResult>(VFUNC(dxgiDevice, 0x1C), dxgiDevice, &adapter->Adapter);  // GetAdapter
            }
            if (dxgiDevice != nullptr) {
                ReleaseInterface(dxgiDevice);
            }
        }
        if (device != nullptr) {
            ReleaseInterface(device);
        }
        CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(adapter->DeviceInfoList), (const word_t*)&info);
    }
    return RESULT_OK;
}

// Lists the sample counts a back buffer of this format can have, each with its number of quality
// levels in a second list. The adapter's interface is never released.
// @fn 0x004100D0 void(ecx,s0,s1)
extern "C" void CD3D10Enumeration_t_EnumerateMultiSampleQualities_004100D0(CD3D10Enumeration_t* self,
                                                                           uint32_t backBufferFormat,
                                                                           CD3D10DeviceCombo_t* combo)
{
    (void)self;
    void* device = nullptr;
    void* dxgiAdapter = nullptr;
    if (AT(int32_t, combo, 0x04) == D3D10_DRIVER_TYPE_HARDWARE) {
        void* factory = DXUTGetDXGIFactory_007A6FB0();
        const CD3D10EnumAdapterInfo_t* adapter = AT(CD3D10EnumAdapterInfo_t*, combo, 0x2C);
        CallStd<HResult>(VFUNC(factory, 0x1C), factory, adapter->AdapterOrdinal, &dxgiAdapter);  // EnumAdapters
    }
    if (DXUT_Dynamic_D3D10CreateDevice_00414130(dxgiAdapter, AT(int32_t, combo, 0x04), 0, 0, D3D10_SDK_VERSION, &device) < 0) {
        return;
    }

    for (uint32_t samples = 1; samples <= D3D10_MAX_MULTISAMPLE_SAMPLE_COUNT; samples++) {
        uint32_t qualityLevels;
        // CheckMultisampleQualityLevels
        HResult result =
            CallStd<HResult>(VFUNC(device, 0x16C), device, backBufferFormat, samples, &qualityLevels);
        if (result >= 0 && qualityLevels > 0) {
            word_t count = samples;
            CGrowableArray_t_Add_0040F9A0(&AT(GrowableArray<word_t>, combo, 0x14), &count);
            word_t levels = qualityLevels;
            CGrowableArray_t_Add_0040F9A0(&AT(GrowableArray<word_t>, combo, 0x20), &levels);
        }
    }
    if (device != nullptr) {
        ReleaseInterface(device);
    }
}
