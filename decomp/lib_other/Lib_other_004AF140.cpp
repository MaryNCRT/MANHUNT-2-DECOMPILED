// DXUT, Microsoft's Direct3D sample framework: questions about its state, late creation of the
// Direct3D objects, format helpers, and lookups in the lists of adapters, devices and modes.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10EnumOutputInfo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9DeviceCombo_t.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9EnumDeviceInfo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_INVALID_ARGUMENT = (HResult)0x80070057;
static const HResult DXUTERR_NODIRECT3D = (HResult)0x80040901;

static const uint32_t D3D_SDK_VERSION = 32;

// The Direct3D 9 half of the device settings, with its D3DPRESENT_PARAMETERS.
struct DXUTD3D9DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t deviceType;
    uint32_t adapterFormat;
    uint32_t behaviorFlags;
    uint32_t backBufferWidth;
    uint32_t backBufferHeight;
    uint32_t backBufferFormat;
    uint32_t backBufferCount;
    uint32_t multiSampleType;
    uint32_t multiSampleQuality;
    uint32_t swapEffect;
    void* deviceWindow;
    int32_t windowed;
    int32_t enableAutoDepthStencil;
    uint32_t autoDepthStencilFormat;
    uint32_t presentFlags;
    uint32_t refreshRate;
    uint32_t presentationInterval;
};
MH2_SIZE(DXUTD3D9DeviceSettings, 0x48);

// The Direct3D 10 half, with its DXGI_SWAP_CHAIN_DESC.
struct DXUTD3D10DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t driverType;
    int32_t output;
    uint32_t bufferWidth;
    uint32_t bufferHeight;
    uint32_t refreshRate[2];
    uint32_t bufferFormat;
    uint32_t scanlineOrdering;
    uint32_t scaling;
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

// D3DDISPLAYMODE
struct D3D9DisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    int32_t format;
};
MH2_SIZE(D3D9DisplayMode, 0x10);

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

// CD3D9EnumDSMSConflict: a depth format and a multisample type that do not work together.
struct DepthMultiSampleConflict {
    uint32_t depthStencilFormat;
    uint32_t multiSampleType;
};
MH2_SIZE(DepthMultiSampleConflict, 8);

// Windows KBDLLHOOKSTRUCT.
struct LowLevelKeyInfo {
    uint32_t virtualKey;
    uint32_t scanCode;
    uint32_t flags;
    uint32_t time;
    word_t extraInfo;
};

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<word_t>, 0xC);

// D3DFORMAT
enum D3D9Format {
    D3DFMT_R8G8B8 = 20,
    D3DFMT_A8R8G8B8 = 21,
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_R5G6B5 = 23,
    D3DFMT_X1R5G5B5 = 24,
    D3DFMT_A1R5G5B5 = 25,
    D3DFMT_A4R4G4B4 = 26,
    D3DFMT_R3G3B2 = 27,
    D3DFMT_A8R3G3B2 = 29,
    D3DFMT_X4R4G4B4 = 30,
    D3DFMT_A2B10G10R10 = 31,
    D3DFMT_A8B8G8R8 = 32,
    D3DFMT_A2R10G10B10 = 35,
    D3DFMT_A16B16G16R16 = 36,
    D3DFMT_D16_LOCKABLE = 70,
    D3DFMT_D32 = 71,
    D3DFMT_D15S1 = 73,
    D3DFMT_D24S8 = 75,
    D3DFMT_D24X8 = 77,
    D3DFMT_D24X4S4 = 79,
    D3DFMT_D16 = 80,
    D3DFMT_D32F_LOCKABLE = 82,
    D3DFMT_D24FS8 = 83,
};

// DXGI_FORMAT
enum DxgiFormat {
    DXGI_R32G32B32A32_TYPELESS = 1,
    DXGI_R32G32B32A32_FLOAT = 2,
    DXGI_R32G32B32A32_UINT = 3,
    DXGI_R32G32B32A32_SINT = 4,
    DXGI_R32G32B32_TYPELESS = 5,
    DXGI_R32G32B32_FLOAT = 6,
    DXGI_R32G32B32_UINT = 7,
    DXGI_R32G32B32_SINT = 8,
    DXGI_R16G16B16A16_TYPELESS = 9,
    DXGI_R16G16B16A16_FLOAT = 10,
    DXGI_R16G16B16A16_UNORM = 11,
    DXGI_R16G16B16A16_UINT = 12,
    DXGI_R16G16B16A16_SNORM = 13,
    DXGI_R16G16B16A16_SINT = 14,
    DXGI_D32_FLOAT_S8X24_UINT = 20,
    DXGI_R10G10B10A2_TYPELESS = 23,
    DXGI_R10G10B10A2_UNORM = 24,
    DXGI_R10G10B10A2_UINT = 25,
    DXGI_R8G8B8A8_TYPELESS = 27,
    DXGI_R8G8B8A8_UNORM = 28,
    DXGI_R8G8B8A8_UNORM_SRGB = 29,
    DXGI_R8G8B8A8_UINT = 30,
    DXGI_R8G8B8A8_SNORM = 31,
    DXGI_R8G8B8A8_SINT = 32,
    DXGI_D32_FLOAT = 40,
    DXGI_D24_UNORM_S8_UINT = 45,
    DXGI_D16_UNORM = 55,
    DXGI_B5G6R5_UNORM = 85,
    DXGI_B5G5R5A1_UNORM = 86,
};

// D3DPRESENT_INTERVAL_*
enum PresentInterval : uint32_t {
    D3DPRESENT_INTERVAL_DEFAULT = 0,
    D3DPRESENT_INTERVAL_ONE = 1,
    D3DPRESENT_INTERVAL_TWO = 2,
    D3DPRESENT_INTERVAL_THREE = 4,
    D3DPRESENT_INTERVAL_FOUR = 8,
    D3DPRESENT_INTERVAL_IMMEDIATE = 0x80000000,
};

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION
extern const uint8_t g_IID_IDXGIFactory_00638B4C[];  // GUID

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
word_t imp_CallNextHookEx(void* hook, int32_t code, word_t wParam, word_t lParam);

// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const char16_t* expression, const char16_t* file, uint32_t line);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x004013D0 void(ecx,s0:b)
void DXUTState_t_SetD3D10Available_004013D0(DXUTState_t* self, bool value);
// @abi 0x007A5950 al(ecx)
bool DXUTState_t_GetAllowShortcutKeys_007A5950(DXUTState_t* self);
// @abi 0x007A5890 eax(ecx)
void* DXUTState_t_GetKeyboardHook_007A5890(DXUTState_t* self);
// @abi 0x0043C1CC al(s0)
bool DXUTGetIsWindowedFromDS_0043C1CC(const DXUTDeviceSettings* settings);

// @abi 0x00414110 eax(s0,s1)
HResult DXUT_Dynamic_CreateDXGIFactory_00414110(const void* interfaceId, void** factory);
// @abi 0x004140F0 eax(s0)
void* DXUT_Dynamic_Direct3DCreate9_004140F0(uint32_t sdkVersion);
// @abi 0x004142F0 eax(s0,s1)
void* DXUTMonitorFromRect_004142F0(const void* rect, uint32_t flags);

// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x007A6A80 eax()
void* DXUTGetD3D10Device_007A6A80();
// @abi 0x00405480 void(s0:b)
void DXUTCleanup3D9Environment_00405480(bool releaseSettings);
// @abi 0x0040A7E0 void(s0:b)
void DXUTCleanup3D10Environment_0040A7E0(bool releaseSettings);
// @abi 0x0042CD4C eax(s0:b,s1:b)
CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats);

// CGrowableArray::SetSizeInternal for elements of 4, 16, 8 and 28 bytes.
// @abi 0x0040EBA0 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040EBA0(void* self, int32_t size);
// @abi 0x0040EC70 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040EC70(void* self, int32_t size);
// @abi 0x0040ED40 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040ED40(void* self, int32_t size);
// @abi 0x0040EE10 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040EE10(void* self, int32_t size);

// @abi 0x007A7F40 void(ecx)
void CD3D9Enumeration_t_ResetPossibleMultisampleTypeList_007A7F40(CD3D9Enumeration_t* self);
// @abi 0x0040E840 void(ecx,s0:b,s1:b,s2:b,s3:b)
void CD3D9Enumeration_t_SetPossibleVertexProcessingList_0040E840(CD3D9Enumeration_t* self, uint8_t software,
                                                                 uint8_t hardware, uint8_t pureHardware, uint8_t mixed);

// Defined below.
CD3D10EnumOutputInfo_t* CD3D10Enumeration_t_GetOutputInfo_007A7C40(CD3D10Enumeration_t* self, uint32_t adapterOrdinal,
                                                                  int32_t output);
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
template <class T> static inline const GrowableArray<T>& ListOf(const int32_t (&words)[3])
{
    return *(const GrowableArray<T>*)words;
}

// CGrowableArray::GetAt; a bad index is reported, then used all the same.
template <class T> static inline T& ElementAt(const GrowableArray<T>& list, int32_t index)
{
    if (index < 0 || index >= list.size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", DXUT_MISC_H, 0x58);
    }
    return list.data[index];
}

// ---- Questions about the state ----------------------------------------------------------------

// @fn 0x004AF140 al()
extern "C" bool DXUTIsRenderingPaused_004AF140()
{
    return LockedGet(GetDXUTState_0043189B()->PauseRenderingCount) > 0;
}

// @fn 0x007A6C70 al()
extern "C" bool DXUTIsTimePaused_007A6C70()
{
    return LockedGet(GetDXUTState_0043189B()->PauseTimeCount) > 0;
}

// @fn 0x007A6CE0 al()
extern "C" bool DXUTIsActive_007A6CE0()
{
    return LockedGet(GetDXUTState_0043189B()->Active);
}

// @fn 0x004C1540 al()
extern "C" bool DXUTIsWindowed_004C1540()
{
    void* settings = LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    return DXUTGetIsWindowedFromDS_0043C1CC((const DXUTDeviceSettings*)settings);
}

// @fn 0x007A6D40 al()
extern "C" bool DXUTHasD3D9Device_007A6D40()
{
    return LockedGet(GetDXUTState_0043189B()->D3D9Device) != nullptr;
}

// Whether DXUT is being shut down; ShutdownDxut sets this before it frees anything.
// @fn 0x0043C3A0 al()
extern "C" bool DXUTIsShuttingDown_0043C3A0()
{
    return LockedGet(GetDXUTState_0043189B()->ShuttingDown);
}

// ---- Callbacks --------------------------------------------------------------------------------

// The callback that accepts or rejects a Direct3D 9 device, and the value handed back to it.
// @fn 0x00404A40 void(s0,s1)
extern "C" void DXUTGetCallbackD3D9DeviceAcceptable_00404A40(void** isDeviceAcceptable, void** userContext)
{
    *isDeviceAcceptable = LockedGet(GetDXUTState_0043189B()->IsD3D9DeviceAcceptableFunc);
    void* context = LockedGet(GetDXUTState_0043189B()->IsD3D9DeviceAcceptableFuncUserContext);
    *userContext = context;
}

// The same for Direct3D 10.
// @fn 0x00404AD0 void(s0,s1)
extern "C" void DXUTGetCallbackD3D10DeviceAcceptable_00404AD0(void** isDeviceAcceptable, void** userContext)
{
    *isDeviceAcceptable = LockedGet(GetDXUTState_0043189B()->IsD3D10DeviceAcceptableFunc);
    void* context = LockedGet(GetDXUTState_0043189B()->IsD3D10DeviceAcceptableFuncUserContext);
    *userContext = context;
}

// ---- Direct3D objects, created on first use ---------------------------------------------------

// Creates the DXGI factory if there is none yet, and notes whether Direct3D 10 is available.
// @fn 0x00404C10 eax()
extern "C" HResult DXUTDelayLoadDXGI_00404C10()
{
    void* factory = LockedGet(GetDXUTState_0043189B()->DXGIFactory);
    if (factory == nullptr) {
        DXUT_Dynamic_CreateDXGIFactory_00414110(g_IID_IDXGIFactory_00638B4C, &factory);
        LockedSet(GetDXUTState_0043189B()->DXGIFactory, factory);
        if (factory == nullptr) {
            DXUTState_t_SetD3D10Available_004013D0(GetDXUTState_0043189B(), false);
            return DXUTERR_NODIRECT3D;
        }
        DXUTState_t_SetD3D10Available_004013D0(GetDXUTState_0043189B(), true);
    }
    return RESULT_OK;
}

// Creates the Direct3D 9 object if there is none yet.
// @fn 0x00404CD0 eax()
extern "C" HResult DXUTDelayLoadD3D9_00404CD0()
{
    if (LockedGet(GetDXUTState_0043189B()->D3D9) == nullptr) {
        void* d3d9 = DXUT_Dynamic_Direct3DCreate9_004140F0(D3D_SDK_VERSION);
        if (d3d9 == nullptr) {
            return DXUTERR_NODIRECT3D;
        }
        LockedSet(GetDXUTState_0043189B()->D3D9, d3d9);
    }
    return RESULT_OK;
}

// @fn 0x0041E650 eax()
extern "C" void* DXUTGetD3D9Object_0041E650()
{
    DXUTDelayLoadD3D9_00404CD0();
    return LockedGet(GetDXUTState_0043189B()->D3D9);
}

// @fn 0x007A6FB0 eax()
extern "C" void* DXUTGetDXGIFactory_007A6FB0()
{
    DXUTDelayLoadDXGI_00404C10();
    return LockedGet(GetDXUTState_0043189B()->DXGIFactory);
}

// @fn 0x007A7030 al()
extern "C" bool DXUTIsD3D10Available_007A7030()
{
    DXUTDelayLoadDXGI_00404C10();
    return LockedGet(GetDXUTState_0043189B()->D3D10Available);
}

// ---- Keyboard hook ----------------------------------------------------------------------------

// Keyboard hook that swallows the Windows keys while shortcut keys are not allowed.
// @fn 0x00406FF0 eax(s0,s1,s2)
extern "C" word_t DXUTLowLevelKeyboardProc_00406FF0(int32_t code, word_t message, word_t keyInfo)
{
    const int32_t HC_ACTION = 0;
    const word_t WM_KEYDOWN = 0x100;
    const word_t WM_KEYUP = 0x101;
    const uint32_t VK_LWIN = 0x5B;
    const uint32_t VK_RWIN = 0x5C;

    if (code != HC_ACTION) {
        void* hook = LockedGet(GetDXUTState_0043189B()->KeyboardHook);
        return imp_CallNextHookEx(hook, code, message, keyInfo);
    }
    if (message >= WM_KEYDOWN && message <= WM_KEYUP) {
        if (!DXUTState_t_GetAllowShortcutKeys_007A5950(GetDXUTState_0043189B())) {
            uint32_t key = ((const LowLevelKeyInfo*)keyInfo)->virtualKey;
            if (key == VK_LWIN || key == VK_RWIN) {
                return 1;
            }
        }
    }
    void* hook = DXUTState_t_GetKeyboardHook_007A5890(GetDXUTState_0043189B());
    return imp_CallNextHookEx(hook, HC_ACTION, message, keyInfo);
}

// ---- Device settings --------------------------------------------------------------------------

// Copies the settings of the current device, or zeros if there is none. Returned by value in the
// original: the caller passes the place for the result and gets it back.
// @fn 0x007A6F00 eax(s0)
extern "C" DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result)
{
    DXUTDeviceSettings none;
    const DXUTDeviceSettings* settings =
        (const DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    if (settings == nullptr) {
        memset(&none, 0, sizeof(none));
        settings = &none;
    }
    *result = *settings;
    return result;
}

// The monitor the settings' adapter (Direct3D 9) or output (Direct3D 10) shows its picture on.
// @fn 0x0040A290 eax(s0)
extern "C" void* DXUTGetMonitorFromSettings_0040A290(const DXUTDeviceSettings* settings)
{
    const uint32_t MONITOR_DEFAULTTONEAREST = 2;

    if (settings->version == 0) {
        void* d3d9 = DXUTGetD3D9Object_0041E650();
        return CallStd<void*>(VFUNC(d3d9, 0x3C), d3d9, settings->d3d9.adapterOrdinal);  // GetAdapterMonitor
    }
    CD3D10Enumeration_t* enumeration = DXUTGetD3D10Enumeration_0042CD4C(false, false);
    CD3D10EnumOutputInfo_t* output =
        CD3D10Enumeration_t_GetOutputInfo_007A7C40(enumeration, settings->d3d10.adapterOrdinal, settings->d3d10.output);
    if (output == nullptr) {
        return nullptr;
    }
    const void* desktopRect = &AT(uint8_t, output, 0x4C);  // Desc.DesktopCoordinates
    return DXUTMonitorFromRect_004142F0(desktopRect, MONITOR_DEFAULTTONEAREST);
}

// Releases whatever belongs to the current device, for either API.
// @fn 0x0040ADD0 void(s0:b)
extern "C" void DXUTCleanup3DEnvironment_0040ADD0(bool releaseSettings)
{
    if (GetD3DDevice_00404010() != nullptr) {
        DXUTCleanup3D9Environment_00405480(releaseSettings);
    }
    if (DXUTGetD3D10Device_007A6A80() != nullptr) {
        DXUTCleanup3D10Environment_0040A7E0(releaseSettings);
    }
}

// ---- Formats ----------------------------------------------------------------------------------

// Bits per colour channel of a D3DFORMAT, 0 if it is not a display format.
// @fn 0x0040E690 eax(s0)
extern "C" uint32_t DXUTGetAlphaOrColorChannelBits_0040E690(uint32_t format)
{
    switch (format) {
    case D3DFMT_R8G8B8:
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_A8B8G8R8:
        return 8;
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
        return 5;
    case D3DFMT_A4R4G4B4:
    case D3DFMT_X4R4G4B4:
        return 4;
    case D3DFMT_R3G3B2:
    case D3DFMT_A8R3G3B2:
        return 2;
    case D3DFMT_A2B10G10R10:
    case D3DFMT_A2R10G10B10:
        return 10;
    case D3DFMT_A16B16G16R16:
        return 16;
    default:
        return 0;
    }
}

// Depth bits of a D3DFORMAT, 0 if it is not a depth format.
// @fn 0x0040E720 eax(s0)
extern "C" uint32_t DXUTGetDepthBits_0040E720(uint32_t format)
{
    switch (format) {
    case D3DFMT_D32:
    case D3DFMT_D32F_LOCKABLE:
        return 32;
    case D3DFMT_D24S8:
    case D3DFMT_D24X8:
    case D3DFMT_D24X4S4:
    case D3DFMT_D24FS8:
        return 24;
    case D3DFMT_D16_LOCKABLE:
    case D3DFMT_D16:
        return 16;
    case D3DFMT_D15S1:
        return 15;
    default:
        return 0;
    }
}

// Stencil bits of a D3DFORMAT, 0 if it has none.
// @fn 0x0040E790 eax(s0)
extern "C" uint32_t DXUTGetStencilBits_0040E790(uint32_t format)
{
    switch (format) {
    case D3DFMT_D15S1:
        return 1;
    case D3DFMT_D24X4S4:
        return 4;
    case D3DFMT_D24S8:
    case D3DFMT_D24FS8:
        return 8;
    default:
        return 0;
    }
}

// Bits per colour channel of a DXGI_FORMAT, 0 if it is not one of the usual colour formats.
// @fn 0x0040EA30 eax(s0)
extern "C" uint32_t DXUTGetDXGIColorChannelBits_0040EA30(uint32_t format)
{
    switch (format) {
    case DXGI_R32G32B32A32_TYPELESS:
    case DXGI_R32G32B32A32_FLOAT:
    case DXGI_R32G32B32A32_UINT:
    case DXGI_R32G32B32A32_SINT:
    case DXGI_R32G32B32_TYPELESS:
    case DXGI_R32G32B32_FLOAT:
    case DXGI_R32G32B32_UINT:
    case DXGI_R32G32B32_SINT:
        return 32;
    case DXGI_R16G16B16A16_TYPELESS:
    case DXGI_R16G16B16A16_FLOAT:
    case DXGI_R16G16B16A16_UNORM:
    case DXGI_R16G16B16A16_UINT:
    case DXGI_R16G16B16A16_SNORM:
    case DXGI_R16G16B16A16_SINT:
        return 16;
    case DXGI_R10G10B10A2_TYPELESS:
    case DXGI_R10G10B10A2_UNORM:
    case DXGI_R10G10B10A2_UINT:
        return 10;
    case DXGI_R8G8B8A8_TYPELESS:
    case DXGI_R8G8B8A8_UNORM:
    case DXGI_R8G8B8A8_UNORM_SRGB:
    case DXGI_R8G8B8A8_UINT:
    case DXGI_R8G8B8A8_SNORM:
    case DXGI_R8G8B8A8_SINT:
        return 8;
    case DXGI_B5G6R5_UNORM:
    case DXGI_B5G5R5A1_UNORM:
        return 5;
    default:
        return 0;
    }
}

// qsort order of display modes: by width, height, format, then refresh rate.
// @fn 0x0040E7F0 eax(s0,s1)
extern "C" int32_t SortModesCallback_0040E7F0(const D3D9DisplayMode* a, const D3D9DisplayMode* b)
{
    if (a->width != b->width) {
        return a->width > b->width ? 1 : -1;
    }
    if (a->height != b->height) {
        return a->height > b->height ? 1 : -1;
    }
    if (a->format != b->format) {
        return a->format > b->format ? 1 : -1;
    }
    if (a->refreshRate != b->refreshRate) {
        return a->refreshRate > b->refreshRate ? 1 : -1;
    }
    return 0;
}

// ---- CGrowableArray ---------------------------------------------------------------------------
// The four-byte version serves lists of pointers and lists of numbers alike.

// The index of a value among count elements from start on, -1 if it is not there.
// @fn 0x004B35F2 eax(ecx,s0,s1,s2)
extern "C" int32_t CGrowableArray_t_IndexOf_004B35F2(const GrowableArray<word_t>* self, const word_t* value, int32_t start,
                                                     int32_t count)
{
    if (start < 0 || start >= self->size || count < 0 || start + count > self->size) {
        _wassert_00616F0C(u"false", DXUT_MISC_H, 0x1E5);
        return -1;
    }
    int32_t end = start + count;
    for (int32_t i = start; i < end; i++) {
        if (self->data[i] == *value) {
            return i;
        }
    }
    return -1;
}

// @fn 0x0049815C al(ecx,s0)
extern "C" bool CGrowableArray_t_Contains_0049815C(const GrowableArray<word_t>* self, const word_t* value)
{
    if (self->size <= 0) {
        return false;
    }
    return CGrowableArray_t_IndexOf_004B35F2(self, value, 0, self->size) != -1;
}

// @fn 0x007A79BC eax(ecx,s0,s1)
extern "C" HResult CGrowableArray_t_SetAt_007A79BC(GrowableArray<word_t>* self, int32_t index, const word_t* value)
{
    if (index < 0 || index >= self->size) {
        _wassert_00616F0C(u"false", DXUT_MISC_H, 0x1CD);
        return RESULT_INVALID_ARGUMENT;
    }
    self->data[index] = *value;
    return RESULT_OK;
}

// Add: appends a value once there is room for it. One version per element size.

// @fn 0x0040F9A0 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_Add_0040F9A0(GrowableArray<word_t>* self, const word_t* value)
{
    HResult result = CGrowableArray_t_SetSizeInternal_0040EBA0(self, self->size + 1);
    if (result < 0) {
        return result;
    }
    self->data[self->size] = *value;
    self->size++;
    return RESULT_OK;
}

// @fn 0x007A7CF0 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_Add_007A7CF0(GrowableArray<D3D9DisplayMode>* self, const D3D9DisplayMode* value)
{
    HResult result = CGrowableArray_t_SetSizeInternal_0040EC70(self, self->size + 1);
    if (result < 0) {
        return result;
    }
    self->data[self->size] = *value;
    self->size++;
    return RESULT_OK;
}

// @fn 0x007A7D50 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_Add_007A7D50(GrowableArray<DepthMultiSampleConflict>* self,
                                                 const DepthMultiSampleConflict* value)
{
    HResult result = CGrowableArray_t_SetSizeInternal_0040ED40(self, self->size + 1);
    if (result < 0) {
        return result;
    }
    self->data[self->size] = *value;
    self->size++;
    return RESULT_OK;
}

// @fn 0x00436870 eax(ecx,s0)
extern "C" HResult CGrowableArray_t_Add_00436870(GrowableArray<DxgiMode>* self, const DxgiMode* value)
{
    HResult result = CGrowableArray_t_SetSizeInternal_0040EE10(self, self->size + 1);
    if (result < 0) {
        return result;
    }
    self->data[self->size] = *value;
    self->size++;
    return RESULT_OK;
}

// ---- Lookups in the enumerations --------------------------------------------------------------

// @fn 0x007A7A10 eax(ecx,s0)
extern "C" CD3D9EnumAdapterInfo_t* CD3D9Enumeration_t_GetAdapterInfo_007A7A10(CD3D9Enumeration_t* self,
                                                                              int32_t adapterOrdinal)
{
    const GrowableArray<CD3D9EnumAdapterInfo_t*>& adapters = ListOf<CD3D9EnumAdapterInfo_t*>(self->AdapterInfoList);
    for (int32_t i = 0; i < adapters.size; i++) {
        CD3D9EnumAdapterInfo_t* adapter = ElementAt(adapters, i);
        if (adapter->AdapterOrdinal == adapterOrdinal) {
            return adapter;
        }
    }
    return nullptr;
}

// @fn 0x00418680 eax(ecx,s0,s1)
extern "C" CD3D9EnumDeviceInfo_t* CD3D9Enumeration_t_GetDeviceInfo_00418680(CD3D9Enumeration_t* self, int32_t adapterOrdinal,
                                                                            int32_t deviceType)
{
    CD3D9EnumAdapterInfo_t* adapter = CD3D9Enumeration_t_GetAdapterInfo_007A7A10(self, adapterOrdinal);
    if (adapter == nullptr) {
        return nullptr;
    }
    const GrowableArray<CD3D9EnumDeviceInfo_t*>& devices = ListOf<CD3D9EnumDeviceInfo_t*>(adapter->DeviceInfoList);
    for (int32_t i = 0; i < devices.size; i++) {
        CD3D9EnumDeviceInfo_t* device = ElementAt(devices, i);
        if (device->DeviceType == deviceType) {
            return device;
        }
    }
    return nullptr;
}

// The combination of formats a device supports, windowed or full screen.
// @fn 0x0046ADD0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" CD3D9DeviceCombo_t* CD3D9Enumeration_t_GetDeviceSettingsCombo_0046ADD0(CD3D9Enumeration_t* self,
                                                                                  int32_t adapterOrdinal, int32_t deviceType,
                                                                                  int32_t adapterFormat,
                                                                                  int32_t backBufferFormat, int32_t windowed)
{
    CD3D9EnumDeviceInfo_t* device = CD3D9Enumeration_t_GetDeviceInfo_00418680(self, adapterOrdinal, deviceType);
    if (device == nullptr) {
        return nullptr;
    }
    const GrowableArray<CD3D9DeviceCombo_t*>& combos = ListOf<CD3D9DeviceCombo_t*>(device->DeviceSettingsComboList);
    for (int32_t i = 0; i < combos.size; i++) {
        CD3D9DeviceCombo_t* combo = ElementAt(combos, i);
        if (combo->AdapterFormat == adapterFormat && combo->BackBufferFormat == backBufferFormat &&
            combo->Windowed == windowed) {
            return combo;
        }
    }
    return nullptr;
}

// @fn 0x004925A0 eax(ecx,s0)
extern "C" CD3D10EnumAdapterInfo_t* CD3D10Enumeration_t_GetAdapterInfo_004925A0(CD3D10Enumeration_t* self,
                                                                                int32_t adapterOrdinal)
{
    const GrowableArray<CD3D10EnumAdapterInfo_t*>& adapters = ListOf<CD3D10EnumAdapterInfo_t*>(self->AdapterInfoList);
    for (int32_t i = 0; i < adapters.size; i++) {
        CD3D10EnumAdapterInfo_t* adapter = ElementAt(adapters, i);
        if (adapter->AdapterOrdinal == adapterOrdinal) {
            return adapter;
        }
    }
    return nullptr;
}

// @fn 0x007A7C40 eax(ecx,s0,s1)
extern "C" CD3D10EnumOutputInfo_t* CD3D10Enumeration_t_GetOutputInfo_007A7C40(CD3D10Enumeration_t* self,
                                                                             uint32_t adapterOrdinal, int32_t output)
{
    CD3D10EnumAdapterInfo_t* adapter = CD3D10Enumeration_t_GetAdapterInfo_004925A0(self, (int32_t)adapterOrdinal);
    if (adapter == nullptr) {
        return nullptr;
    }
    const GrowableArray<CD3D10EnumOutputInfo_t*>& outputs = ListOf<CD3D10EnumOutputInfo_t*>(adapter->OutputInfoList);
    if (output >= outputs.size) {
        return nullptr;
    }
    return ElementAt(outputs, output);
}

// The combination with this format, windowed or full screen. As in DXUT, the driver type and the
// output are asked for but not compared.
// @fn 0x0044AD80 eax(ecx,s0,s1,s2,s3,s4)
extern "C" CD3D10DeviceCombo_t* CD3D10Enumeration_t_GetDeviceSettingsCombo_0044AD80(CD3D10Enumeration_t* self,
                                                                                    int32_t adapterOrdinal,
                                                                                    int32_t /*driverType*/,
                                                                                    int32_t /*output*/,
                                                                                    int32_t backBufferFormat,
                                                                                    int32_t windowed)
{
    CD3D10EnumAdapterInfo_t* adapter = CD3D10Enumeration_t_GetAdapterInfo_004925A0(self, adapterOrdinal);
    if (adapter == nullptr) {
        return nullptr;
    }
    const GrowableArray<CD3D10DeviceCombo_t*>& combos = ListOf<CD3D10DeviceCombo_t*>(adapter->DeviceSettingsComboList);
    for (int32_t i = 0; i < combos.size; i++) {
        CD3D10DeviceCombo_t* combo = ElementAt(combos, i);
        if (combo->BackBufferFormat == backBufferFormat && combo->Windowed == windowed) {
            return combo;
        }
    }
    return nullptr;
}

// ---- Filling the enumerations -----------------------------------------------------------------

// Lists the present intervals the device can do. In a window only "default", "one" and
// "immediate" make sense.
// @fn 0x007A7DB0 void(ecx,s0,s1)
extern "C" void CD3D9Enumeration_t_BuildPresentIntervalList_007A7DB0(CD3D9Enumeration_t* self,
                                                                     const CD3D9EnumDeviceInfo_t* device,
                                                                     CD3D9DeviceCombo_t* combo)
{
    const GrowableArray<word_t>& possible = ListOf<word_t>(self->PresentIntervalList);
    for (int32_t i = 0; i < possible.size; i++) {
        word_t interval = ElementAt(possible, i);
        if (combo->Windowed != 0 && (interval == D3DPRESENT_INTERVAL_TWO || interval == D3DPRESENT_INTERVAL_THREE ||
                                     interval == D3DPRESENT_INTERVAL_FOUR)) {
            continue;
        }
        // device + 0x1C: Caps.PresentationIntervals
        if (interval == D3DPRESENT_INTERVAL_DEFAULT || (AT(uint32_t, device, 0x1C) & interval) != 0) {
            CGrowableArray_t_Add_0040F9A0(&AT(GrowableArray<word_t>, combo, 0x38), &interval);  // PresentIntervalList
        }
    }
}

// Replaces the contents of a list of numbers.
template <int N> static void ResetList(int32_t (&words)[3], const uint32_t (&values)[N])
{
    GrowableArray<word_t>* list = (GrowableArray<word_t>*)words;
    CGrowableArray_t_SetSizeInternal_0040EBA0(list, 0);
    for (int i = 0; i < N; i++) {
        word_t value = values[i];
        CGrowableArray_t_Add_0040F9A0(list, &value);
    }
}

// @fn 0x007A7E60 void(ecx)
extern "C" void CD3D9Enumeration_t_ResetPossibleDepthStencilFormats_007A7E60(CD3D9Enumeration_t* self)
{
    static const uint32_t formats[] = {
        D3DFMT_D16, D3DFMT_D15S1, D3DFMT_D24X8, D3DFMT_D24S8, D3DFMT_D24X4S4, D3DFMT_D32,
    };
    ResetList(self->DepthStencilPossibleList, formats);
}

// @fn 0x004C9E40 void(ecx)
extern "C" void CD3D9Enumeration_t_ResetPossiblePresentIntervalList_004C9E40(CD3D9Enumeration_t* self)
{
    static const uint32_t intervals[] = {
        D3DPRESENT_INTERVAL_IMMEDIATE, D3DPRESENT_INTERVAL_DEFAULT, D3DPRESENT_INTERVAL_ONE,
        D3DPRESENT_INTERVAL_TWO,       D3DPRESENT_INTERVAL_THREE,   D3DPRESENT_INTERVAL_FOUR,
    };
    ResetList(self->PresentIntervalList, intervals);
}

// @fn 0x007A8790 void(ecx)
extern "C" void CD3D10Enumeration_t_ResetPossibleDepthStencilFormats_007A8790(CD3D10Enumeration_t* self)
{
    static const uint32_t formats[] = {
        DXGI_D32_FLOAT_S8X24_UINT, DXGI_D32_FLOAT, DXGI_D24_UNORM_S8_UINT, DXGI_D16_UNORM,
    };
    ResetList(self->DepthStencilPossibleList, formats);
}

// Constructor: empty lists, modes from 640x480 up, every usual format and way of vertex processing.
// @fn 0x007A8850 eax(ecx)
extern "C" CD3D9Enumeration_t* CD3D9Enumeration_t_CD3D9Enumeration_t_007A8850(CD3D9Enumeration_t* self)
{
    for (int i = 0; i < 3; i++) {
        self->DepthStencilPossibleList[i] = 0;
        self->MultiSampleTypeList[i] = 0;
        self->PresentIntervalList[i] = 0;
        self->AdapterInfoList[i] = 0;
    }
    self->HasEnumerated = false;
    self->D3D9 = nullptr;
    self->IsDeviceAcceptableFunc = nullptr;
    self->IsDeviceAcceptableUserContext = nullptr;
    self->RequirePostPixelShaderBlending = true;
    self->MinWidth = 640;
    self->MinHeight = 480;
    self->MaxWidth = -1;
    self->MaxHeight = -1;
    self->RefreshMin = 0;
    self->RefreshMax = -1;
    self->MultisampleQualityMax = 0xFFFF;
    CD3D9Enumeration_t_ResetPossibleDepthStencilFormats_007A7E60(self);
    CD3D9Enumeration_t_ResetPossibleMultisampleTypeList_007A7F40(self);
    CD3D9Enumeration_t_ResetPossiblePresentIntervalList_004C9E40(self);
    CD3D9Enumeration_t_SetPossibleVertexProcessingList_0040E840(self, true, true, true, false);
    return self;
}
