// DXUT, Microsoft's Direct3D sample framework: creating and resetting the Direct3D 9 device,
// switching between window and full screen, scoring what the hardware can do against what is
// wanted, and enumerating Direct3D 10 display modes and Direct3D 9 setting combinations.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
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

static const HResult D3DERR_DEVICELOST = (HResult)0x88760868;
static const HResult DXGI_ERROR_NOT_FOUND = (HResult)0x887A0002;
static const HResult DXGI_ERROR_MORE_DATA = (HResult)0x887A0003;
static const HResult DXGI_ERROR_NOT_CURRENTLY_AVAILABLE = (HResult)0x887A0022;

static const HResult DXUTERR_MEDIANOTFOUND = (HResult)0x80040903;
static const HResult DXUTERR_CREATINGDEVICE = (HResult)0x80040905;
static const HResult DXUTERR_RESETTINGDEVICE = (HResult)0x80040906;
static const HResult DXUTERR_CREATINGDEVICEOBJECTS = (HResult)0x80040907;
static const HResult DXUTERR_RESETTINGDEVICEOBJECTS = (HResult)0x80040908;

// D3DDEVTYPE
enum D3D9DeviceType {
    D3DDEVTYPE_HAL = 1,
    D3DDEVTYPE_REF = 2,
    D3DDEVTYPE_SW = 3,
};

static const int32_t D3D10_DRIVER_TYPE_REFERENCE = 1;

// D3DFORMAT
static const int32_t D3DFMT_A8R8G8B8 = 21;
static const int32_t D3DFMT_X8R8G8B8 = 22;

// DXGI_FORMAT
static const uint32_t DXGI_FORMAT_R16G16B16A16_FLOAT = 10;
static const uint32_t DXGI_FORMAT_R10G10B10A2_UNORM = 24;
static const uint32_t DXGI_FORMAT_R8G8B8A8_UNORM = 28;
static const uint32_t DXGI_FORMAT_R8G8B8A8_UNORM_SRGB = 29;

// D3DCREATE_...
static const uint32_t D3DCREATE_PUREDEVICE = 0x10;
static const uint32_t D3DCREATE_SOFTWARE_VERTEXPROCESSING = 0x20;
static const uint32_t D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40;
static const uint32_t D3DCREATE_MIXED_VERTEXPROCESSING = 0x80;

static const uint32_t D3DDEVCAPS_HWTRANSFORMANDLIGHT = 0x10000;
static const uint32_t D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING = 0x80000;
static const int32_t D3DRTYPE_TEXTURE = 3;

static const int32_t SM_REMOTESESSION = 0x1000;
static const uint32_t ENUM_CURRENT_SETTINGS = 0xFFFFFFFF;

// The Direct3D 9 device settings; from backBufferWidth on they are D3DPRESENT_PARAMETERS.
struct DXUTD3D9DeviceSettings {
    int32_t adapterOrdinal;
    int32_t deviceType;
    int32_t adapterFormat;
    uint32_t behaviorFlags;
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
    uint32_t autoDepthStencilFormat;
    uint32_t flags;
    uint32_t refreshRate;
    uint32_t presentationInterval;
};
MH2_SIZE(DXUTD3D9DeviceSettings, 0x48);

// D3DDISPLAYMODE
struct D3D9DisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    int32_t format;
};
MH2_SIZE(D3D9DisplayMode, 0x10);

// D3DADAPTER_IDENTIFIER9
struct D3D9AdapterIdentifier {
    char driver[512];
    char description[512];
    uint8_t rest[0x4C];  // device name, driver version, ids
};
MH2_SIZE(D3D9AdapterIdentifier, 0x44C);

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

// The Direct3D 10 device settings; from buffer to swapChainFlags they are a DXGI_SWAP_CHAIN_DESC.
struct DXUTD3D10DeviceSettings {
    int32_t adapterOrdinal;
    int32_t driverType;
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

// What to do with each wanted setting: ignore it, keep it, or get as close as possible.
enum DXUTMatchType : int32_t {
    DXUTMT_IGNORE_INPUT = 0,
    DXUTMT_PRESERVE_INPUT = 1,
    DXUTMT_CLOSEST_TO_INPUT = 2,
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

// DEVMODEW
struct WinDevMode {
    wchar16 deviceName[32];
    uint16_t specVersion;
    uint16_t driverVersion;
    uint16_t size;
    uint16_t driverExtra;
    uint32_t fields;
    uint8_t position[16];
    int16_t color;
    int16_t duplex;
    int16_t yResolution;
    int16_t ttOption;
    int16_t collate;
    wchar16 formName[32];
    uint16_t logPixels;
    uint32_t bitsPerPel;
    uint32_t pelsWidth;
    uint32_t pelsHeight;
    uint32_t displayFlags;
    uint32_t displayFrequency;
    uint32_t rest[8];
};
MH2_SIZE(WinDevMode, 0xDC);

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<word_t>, 0xC);

// CD3D9EnumDSMSConflict: a depth format and a multisample type that do not work together.
struct DepthMultiSampleConflict {
    uint32_t depthStencilFormat;
    uint32_t multiSampleType;
};
MH2_SIZE(DepthMultiSampleConflict, 8);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
int32_t imp_MultiByteToWideChar(uint32_t codePage, uint32_t flags, const char* text, int32_t length, wchar16* out,
                                int32_t outLength);
int32_t imp_GetSystemMetrics(int32_t index);
int32_t imp_EnumDisplaySettingsW(const wchar16* deviceName, uint32_t mode, WinDevMode* devMode);

// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004CC900 eax(s0,s1,s2)
HResult StringCopyWorkerW_004CC900(wchar16* out, uint32_t size, const wchar16* text);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x004033D7 void(ecx,s0:b)
void DXUTState_t_SetDeviceLost_004033D7(DXUTState_t* self, bool value);
// @abi 0x0042F0EC void(ecx,s0)
void DXUTState_t_SetExitCode_0042F0EC(DXUTState_t* self, int32_t value);
// @abi 0x00402630 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsCreated_00402630(DXUTState_t* self, bool value);
// @abi 0x004026B0 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsReset_004026B0(DXUTState_t* self, bool value);
// @abi 0x004025B0 void(ecx,s0:b)
void DXUTState_t_SetInsideDeviceCallback_004025B0(DXUTState_t* self, bool value);
// @abi 0x007A62B0 eax(ecx)
void* DXUTState_t_GetD3D9DeviceResetFunc_007A62B0(DXUTState_t* self);
// @abi 0x007A64F0 eax(ecx)
void* DXUTState_t_GetD3D9DeviceResetFuncUserContext_007A64F0(DXUTState_t* self);
// @abi 0x007A6550 eax(ecx)
void* DXUTState_t_GetD3D9DeviceLostFuncUserContext_007A6550(DXUTState_t* self);

// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x007A6AF0 eax()
void* DXUTGetHWNDFocus_007A6AF0();
// @abi 0x0048D1D0 eax()
uint32_t* DXUTGetD3D9BackBufferSurfaceDesc_0048D1D0();
// @abi 0x004076B0 void()
void DXUTUpdateBackBufferDesc_004076B0();
// @abi 0x00407870 void()
void DXUTSetupCursor_00407870();
// @abi 0x007A6F00 eax(s0)
DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);
// @abi 0x004034B0 al(s0)
bool DXUTIsD3D9Settings_004034B0(const DXUTDeviceSettings* settings);
// @abi 0x0043C1CC al(s0)
bool DXUTGetIsWindowedFromDS_0043C1CC(const DXUTDeviceSettings* settings);
// @abi 0x007A8DE0 eax(s0,s1,s2)
HResult DXUTFindValidDeviceSettings_007A8DE0(DXUTDeviceSettings* out, const DXUTDeviceSettings* in,
                                             const DXUTMatchOptions* options);
// @abi 0x0040AF80 eax(s0,s1,s2,s3:b,s4:b)
HResult DXUTChangeDevice_0040AF80(DXUTDeviceSettings* settings, void* deviceFromApp9, void* deviceFromApp10,
                                  bool forceRecreate, bool clipWindowToSingleAdapter);
// @abi 0x0040AE00 void(s0)
void DXUTShutdown_0040AE00(int32_t exitCode);

// @abi 0x004AE6E0 eax(s0:b)
CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force);
// @abi 0x007A7A10 eax(ecx,s0)
CD3D9EnumAdapterInfo_t* CD3D9Enumeration_t_GetAdapterInfo_007A7A10(CD3D9Enumeration_t* self, int32_t adapterOrdinal);
// @abi 0x0046ADD0 eax(ecx,s0,s1,s2,s3,s4)
CD3D9DeviceCombo_t* CD3D9Enumeration_t_GetDeviceSettingsCombo_0046ADD0(CD3D9Enumeration_t* self, int32_t adapterOrdinal,
                                                                     int32_t deviceType, int32_t adapterFormat,
                                                                     int32_t backBufferFormat, int32_t windowed);
// @abi 0x0040FAC0 void(ecx,s0)
void CD3D9Enumeration_t_BuildDepthStencilFormatList_0040FAC0(CD3D9Enumeration_t* self, CD3D9DeviceCombo_t* combo);
// @abi 0x0040FB60 void(ecx,s0)
void CD3D9Enumeration_t_BuildMultiSampleTypeList_0040FB60(CD3D9Enumeration_t* self, CD3D9DeviceCombo_t* combo);
// @abi 0x0040FC00 void(ecx,s0)
void CD3D9Enumeration_t_BuildDSMSConflictList_0040FC00(CD3D9Enumeration_t* self, CD3D9DeviceCombo_t* combo);
// @abi 0x007A7DB0 void(ecx,s0,s1)
void CD3D9Enumeration_t_BuildPresentIntervalList_007A7DB0(CD3D9Enumeration_t* self, const CD3D9EnumDeviceInfo_t* device,
                                                          CD3D9DeviceCombo_t* combo);
// @abi 0x0040E690 eax(s0)
uint32_t DXUTGetAlphaOrColorChannelBits_0040E690(uint32_t format);
// @abi 0x0040EA30 eax(s0)
uint32_t DXUTGetDXGIColorChannelBits_0040EA30(uint32_t format);

// @abi 0x0040F9A0 eax(ecx,s0)
HResult CGrowableArray_t_Add_0040F9A0(GrowableArray<word_t>* self, const word_t* value);
// @abi 0x00436870 eax(ecx,s0)
HResult CGrowableArray_t_Add_00436870(GrowableArray<DxgiMode>* self, const DxgiMode* value);
// @abi 0x004B35F2 eax(ecx,s0,s1,s2)
int32_t CGrowableArray_t_IndexOf_004B35F2(const GrowableArray<word_t>* self, const word_t* value, int32_t start,
                                          int32_t count);
// @abi 0x0040EBA0 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040EBA0(GrowableArray<word_t>* self, int32_t size);
// @abi 0x0040ED40 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040ED40(GrowableArray<DepthMultiSampleConflict>* self, int32_t size);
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
#define DXUT_CPP u"W:\\Manhunt2_PC\\mh2_vs2005\\DXUT\\Core\\DXUT.cpp"

// The headers keep the list members as plain words.
template <class T> static inline GrowableArray<T>* ListOf(int32_t (&words)[3])
{
    return (GrowableArray<T>*)words;
}

template <class T> static inline const GrowableArray<T>* ListOf(const int32_t (&words)[3])
{
    return (const GrowableArray<T>*)words;
}

// CGrowableArray::GetAt; a bad index is reported, then used all the same.
template <class T> static inline const T& ElementAt(const GrowableArray<T>* list, int32_t index)
{
    if (index < 0 || index >= list->size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", DXUT_MISC_H, 0x58);
    }
    return list->data[index];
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

// The size new[] asks for: everything there is if the product does not fit 32 bits.
static uint32_t ArrayBytes(uint32_t count, uint32_t elementSize)
{
    uint64_t bytes = (uint64_t)count * elementSize;
    return (bytes >> 32) != 0 ? 0xFFFFFFFF : (uint32_t)bytes;
}

// ---- The Direct3D 9 device --------------------------------------------------------------------

// Writes the text that names the Direct3D 9 device, for example "HAL (pure hw vp): <adapter>".
// @fn 0x00407DE0 void(s0,s1,s2)
extern "C" void DXUTUpdateD3D9DeviceStats_00407DE0(int32_t deviceType, uint32_t behaviorFlags,
                                                   const D3D9AdapterIdentifier* identifier)
{
    const uint32_t SIZE = 256;

    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }
    wchar16* stats = (wchar16*)LockedAddress(GetDXUTState_0043189B()->DeviceStats);
    if (deviceType == D3DDEVTYPE_REF) {
        StringCopyWorkerW_004CC900(stats, SIZE, u"REF");
    } else if (deviceType == D3DDEVTYPE_HAL) {
        StringCopyWorkerW_004CC900(stats, SIZE, u"HAL");
    } else if (deviceType == D3DDEVTYPE_SW) {
        StringCopyWorkerW_004CC900(stats, SIZE, u"SW");
    }

    const bool isHal = deviceType == D3DDEVTYPE_HAL;
    if ((behaviorFlags & D3DCREATE_HARDWARE_VERTEXPROCESSING) != 0 && (behaviorFlags & D3DCREATE_PUREDEVICE) != 0) {
        AppendText(stats, SIZE, isHal ? u" (pure hw vp)" : u" (simulated pure hw vp)");
    } else if ((behaviorFlags & D3DCREATE_HARDWARE_VERTEXPROCESSING) != 0) {
        AppendText(stats, SIZE, isHal ? u" (hw vp)" : u" (simulated hw vp)");
    } else if ((behaviorFlags & D3DCREATE_MIXED_VERTEXPROCESSING) != 0) {
        AppendText(stats, SIZE, isHal ? u" (mixed vp)" : u" (simulated mixed vp)");
    } else if ((behaviorFlags & D3DCREATE_SOFTWARE_VERTEXPROCESSING) != 0) {
        AppendText(stats, SIZE, u" (sw vp)");
    }

    if (!isHal) {
        return;
    }
    AppendText(stats, SIZE, u": ");
    const DXUTDeviceSettings* settings =
        (const DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    if (settings == nullptr) {
        return;
    }
    const DXUTD3D9DeviceSettings& d3d9 = settings->d3d9;
    const CD3D9DeviceCombo_t* combo = CD3D9Enumeration_t_GetDeviceSettingsCombo_0046ADD0(
        DXUTGetD3D9Enumeration_004AE6E0(false), d3d9.adapterOrdinal, d3d9.deviceType, d3d9.adapterFormat,
        d3d9.backBufferFormat, d3d9.windowed);
    if (combo != nullptr) {
        const CD3D9EnumAdapterInfo_t* adapter = AT(const CD3D9EnumAdapterInfo_t*, combo, 0x50);
        AppendText(stats, SIZE, &AT(const wchar16, adapter, 0x450));  // its unique description
    } else {
        wchar16 description[512];
        imp_MultiByteToWideChar(0, 0, identifier->description, -1, description, 512);
        description[511] = 0;
        AppendText(stats, SIZE, description);
    }
}

// Creates the Direct3D 9 device from the current settings, or takes the one the application made,
// and runs the application's "device created" and "device reset" callbacks.
// @fn 0x00408DC0 eax(s0)
extern "C" HResult DXUTCreate3DEnvironment9_00408DC0(void* deviceFromApp)
{
    void* newDevice = nullptr;
    DXUTDeviceSettings* settings = (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);

    if (deviceFromApp == nullptr) {
        void* d3d9 = DXUTGetD3D9Object_0041E650();
        uint32_t behaviorFlags = settings->d3d9.behaviorFlags;
        void* focusWindow = DXUTGetHWNDFocus_007A6AF0();
        HResult created = CallStd<HResult>(VFUNC(d3d9, 0x40), d3d9, settings->d3d9.adapterOrdinal,
                                           settings->d3d9.deviceType, focusWindow, behaviorFlags,
                                           &settings->d3d9.backBufferWidth, &newDevice);  // CreateDevice
        if (created == D3DERR_DEVICELOST) {
            DXUTState_t_SetDeviceLost_004033D7(GetDXUTState_0043189B(), true);
            return RESULT_OK;
        }
        if (created < 0) {
            return DXUTERR_CREATINGDEVICE;
        }
    } else {
        CallStd<uint32_t>(VFUNC(deviceFromApp, 0x04), deviceFromApp);  // AddRef
        newDevice = deviceFromApp;
    }
    LockedSet(GetDXUTState_0043189B()->D3D9Device, newDevice);

    // The exit code tells that the reference device was used, unless there is another one already.
    if (settings->d3d9.deviceType == D3DDEVTYPE_REF && LockedGet(GetDXUTState_0043189B()->ExitCode) == 0) {
        DXUTState_t_SetExitCode_0042F0EC(GetDXUTState_0043189B(), 10);
    } else if (settings->d3d9.deviceType == D3DDEVTYPE_HAL && LockedGet(GetDXUTState_0043189B()->ExitCode) == 10) {
        DXUTState_t_SetExitCode_0042F0EC(GetDXUTState_0043189B(), 0);
    }

    DXUTUpdateBackBufferDesc_004076B0();
    DXUTSetupCursor_00407870();

    uint8_t* caps = LockedAddress(GetDXUTState_0043189B()->Caps9);
    void* device = GetD3DDevice_00404010();
    CallStd<HResult>(VFUNC(device, 0x1C), device, caps);  // GetDeviceCaps

    CD3D9EnumAdapterInfo_t* adapter = CD3D9Enumeration_t_GetAdapterInfo_007A7A10(DXUTGetD3D9Enumeration_004AE6E0(false),
                                                                                 settings->d3d9.adapterOrdinal);
    DXUTUpdateD3D9DeviceStats_00407DE0(settings->d3d9.deviceType, settings->d3d9.behaviorFlags,
                                       &AT(D3D9AdapterIdentifier, adapter, 0x4));

    uint32_t* backBufferDesc = DXUTGetD3D9BackBufferSurfaceDesc_0048D1D0();

    // Created
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
    void* createdFunc = LockedGet(GetDXUTState_0043189B()->D3D9DeviceCreatedFunc);
    HResult result = RESULT_OK;
    if (createdFunc != nullptr) {
        void* userContext = LockedGet(GetDXUTState_0043189B()->D3D9DeviceCreatedFuncUserContext);
        result = CallStd<HResult>(createdFunc, GetD3DDevice_00404010(), backBufferDesc, userContext);
    }
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);
    if (GetD3DDevice_00404010() == nullptr) {  // the callback shut DXUT down
        return RESULT_FAIL;
    }
    if (result < 0) {
        return result == DXUTERR_MEDIANOTFOUND ? DXUTERR_MEDIANOTFOUND : DXUTERR_CREATINGDEVICEOBJECTS;
    }
    DXUTState_t_SetDeviceObjectsCreated_00402630(GetDXUTState_0043189B(), true);

    // Reset
    DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), true);
    void* resetFunc = DXUTState_t_GetD3D9DeviceResetFunc_007A62B0(GetDXUTState_0043189B());
    result = RESULT_OK;
    if (resetFunc != nullptr) {
        void* userContext = DXUTState_t_GetD3D9DeviceResetFuncUserContext_007A64F0(GetDXUTState_0043189B());
        result = CallStd<HResult>(resetFunc, GetD3DDevice_00404010(), backBufferDesc, userContext);
    }
    DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), false);
    if (GetD3DDevice_00404010() == nullptr) {
        return RESULT_FAIL;
    }
    if (result < 0) {
        return result == DXUTERR_MEDIANOTFOUND ? DXUTERR_MEDIANOTFOUND : DXUTERR_RESETTINGDEVICEOBJECTS;
    }
    DXUTState_t_SetDeviceObjectsReset_004026B0(GetDXUTState_0043189B(), true);
    return RESULT_OK;
}

// Resets the Direct3D 9 device to the current settings, with the application's "device lost"
// callback before and its "device reset" callback after.
// @fn 0x00409130 eax()
extern "C" HResult DXUTReset3DEnvironment9_00409130()
{
    void* device = GetD3DDevice_00404010();
    if (device == nullptr) {
        _wassert_00616F0C(u"pd3dDevice != NULL", DXUT_CPP, 0xBDA);
    }

    if (LockedGet(GetDXUTState_0043189B()->DeviceObjectsReset)) {
        LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
        void* lostFunc = LockedGet(GetDXUTState_0043189B()->D3D9DeviceLostFunc);
        if (lostFunc != nullptr) {
            void* userContext = LockedGet(GetDXUTState_0043189B()->D3D9DeviceLostFuncUserContext);
            CallStd<void>(lostFunc, userContext);
        }
        LockedSet(GetDXUTState_0043189B()->DeviceObjectsReset, false);
        LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);
    }

    DXUTDeviceSettings* settings = (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    HResult result = CallStd<HResult>(VFUNC(device, 0x40), device, &settings->d3d9.backBufferWidth);  // Reset
    if (result < 0) {
        return result == D3DERR_DEVICELOST ? D3DERR_DEVICELOST : DXUTERR_RESETTINGDEVICE;
    }

    DXUTUpdateBackBufferDesc_004076B0();
    DXUTSetupCursor_00407870();

    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
    uint32_t* backBufferDesc = DXUTGetD3D9BackBufferSurfaceDesc_0048D1D0();
    void* resetFunc = LockedGet(GetDXUTState_0043189B()->D3D9DeviceResetFunc);
    result = RESULT_OK;
    if (resetFunc != nullptr) {
        void* userContext = LockedGet(GetDXUTState_0043189B()->D3D9DeviceResetFuncUserContext);
        result = CallStd<HResult>(resetFunc, device, backBufferDesc, userContext);
    }
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);

    if (result < 0) {
        if (result != DXUTERR_MEDIANOTFOUND) {
            result = DXUTERR_RESETTINGDEVICEOBJECTS;
        }
        // Let the application release what it has made so far.
        DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), true);
        void* lostFunc = LockedGet(GetDXUTState_0043189B()->D3D9DeviceLostFunc);
        if (lostFunc != nullptr) {
            CallStd<void>(lostFunc, DXUTState_t_GetD3D9DeviceLostFuncUserContext_007A6550(GetDXUTState_0043189B()));
        }
        DXUTState_t_SetInsideDeviceCallback_004025B0(GetDXUTState_0043189B(), false);
        return result;
    }
    DXUTState_t_SetDeviceObjectsReset_004026B0(GetDXUTState_0043189B(), true);
    return RESULT_OK;
}

// Switches between window and full screen; goes back to the old settings if that fails.
// @fn 0x0040BBD0 eax()
extern "C" HResult DXUTToggleFullScreen_0040BBD0()
{
    DXUTDeviceSettings current;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&current);
    DXUTDeviceSettings currentAgain;
    DXUTDeviceSettings originalSettings = *DXUTGetDeviceSettings_007A6F00(&currentAgain);

    if (DXUTIsD3D9Settings_004034B0(&settings)) {
        settings.d3d9.windowed = settings.d3d9.windowed == 0;
    } else {
        settings.d3d10.windowed = settings.d3d10.windowed == 0;
    }

    DXUTMatchOptions match;  // the original never sets `output`
    match.apiVersion = DXUTMT_PRESERVE_INPUT;
    match.adapterOrdinal = DXUTMT_PRESERVE_INPUT;
    match.windowed = DXUTMT_PRESERVE_INPUT;
    match.deviceType = DXUTMT_CLOSEST_TO_INPUT;
    match.adapterFormat = DXUTMT_IGNORE_INPUT;
    match.vertexProcessing = DXUTMT_CLOSEST_TO_INPUT;
    match.backBufferFormat = DXUTMT_IGNORE_INPUT;
    match.backBufferCount = DXUTMT_CLOSEST_TO_INPUT;
    match.multiSample = DXUTMT_CLOSEST_TO_INPUT;
    match.swapEffect = DXUTMT_CLOSEST_TO_INPUT;
    match.depthFormat = DXUTMT_CLOSEST_TO_INPUT;
    match.stencilFormat = DXUTMT_CLOSEST_TO_INPUT;
    match.presentFlags = DXUTMT_CLOSEST_TO_INPUT;
    match.refreshRate = DXUTMT_IGNORE_INPUT;
    match.presentInterval = DXUTMT_CLOSEST_TO_INPUT;

    // The size used the last time in the mode that is coming.
    uint32_t width;
    uint32_t height;
    if (DXUTGetIsWindowedFromDS_0043C1CC(&settings)) {
        width = LockedGet(GetDXUTState_0043189B()->WindowBackBufferWidthAtModeChange);
        height = LockedGet(GetDXUTState_0043189B()->WindowBackBufferHeightAtModeChange);
    } else {
        width = LockedGet(GetDXUTState_0043189B()->FullScreenBackBufferWidthAtModeChange);
        height = LockedGet(GetDXUTState_0043189B()->FullScreenBackBufferHeightAtModeChange);
    }
    if (width > 0 && height > 0) {
        match.resolution = DXUTMT_CLOSEST_TO_INPUT;
        if (DXUTIsD3D9Settings_004034B0(&settings)) {
            settings.d3d9.backBufferWidth = width;
            settings.d3d9.backBufferHeight = height;
        } else {
            settings.d3d10.buffer.width = width;
            settings.d3d10.buffer.height = height;
        }
    } else {
        match.resolution = DXUTMT_IGNORE_INPUT;
    }

    HResult result = DXUTFindValidDeviceSettings_007A8DE0(&settings, &settings, &match);
    if (result < 0) {
        return result;
    }
    result = DXUTChangeDevice_0040AF80(&settings, nullptr, nullptr, false, false);
    if (result < 0 && result != RESULT_ABORT) {
        if (DXUTChangeDevice_0040AF80(&originalSettings, nullptr, nullptr, false, false) < 0) {
            DXUTShutdown_0040AE00(0);
        }
    }
    return result;
}

// ---- Comparing combinations with the wanted settings --------------------------------------------

// Fields of CD3D10DeviceCombo_t that its header does not have yet.
static inline int32_t AdapterOrdinalOf(const CD3D10DeviceCombo_t* combo) { return AT(int32_t, combo, 0x0); }
static inline int32_t DriverTypeOf(const CD3D10DeviceCombo_t* combo) { return AT(int32_t, combo, 0x4); }
static inline int32_t OutputOf(const CD3D10DeviceCombo_t* combo) { return AT(int32_t, combo, 0x10); }

static inline const GrowableArray<DxgiMode>* DisplayModesOf(const CD3D10DeviceCombo_t* combo)
{
    const CD3D10EnumOutputInfo_t* output = AT(const CD3D10EnumOutputInfo_t*, combo, 0x34);
    return ListOf<DxgiMode>(output->DisplayModeList);
}

static inline const GrowableArray<D3D9DisplayMode>* DisplayModesOf(const CD3D9DeviceCombo_t* combo)
{
    const CD3D9EnumAdapterInfo_t* adapter = AT(const CD3D9EnumAdapterInfo_t*, combo, 0x50);
    return ListOf<D3D9DisplayMode>(adapter->DisplayModeList);
}

// Whether two refresh rates, given as fractions, are less than 0.1 Hz apart.
static bool IsSameRefreshRate(const DxgiMode& a, const DxgiMode& b)
{
    float difference = (float)((double)a.refreshNumerator / (double)a.refreshDenominator -
                               (double)b.refreshNumerator / (double)b.refreshDenominator);
    return fabs(difference) < 0.1f;
}

// Whether one of the multisample types is the wanted one with more quality levels than wanted.
static bool HasMultiSampleMode(const GrowableArray<uint32_t>* types, const GrowableArray<uint32_t>* qualityLevels,
                               uint32_t wantedType, uint32_t wantedQuality)
{
    for (int32_t i = 0; i < types->size; i++) {
        uint32_t type = ElementAt(types, i);
        const uint32_t& levels = ElementAt(qualityLevels, i);
        if (type == wantedType && levels > wantedQuality) {
            return true;
        }
    }
    return false;
}

// Points for a format that is not the wanted one: the closer the bits per channel, the more.
static float RankChannelBits(uint32_t bits, uint32_t wantedBits)
{
    int32_t difference = (int32_t)(bits - wantedBits);
    if (difference < 0) {
        difference = -difference;
    }
    double points = (double)0.9f - (double)difference * (double)0.2f;
    return points > 0.0 ? (float)points : 0.0f;
}

// Whether a Direct3D 10 combination keeps all the settings that must be preserved.
// @fn 0x0040F2B0 al(s0,s1,s2)
extern "C" bool DXUTDoesD3D10ComboMatchPreserveOptions_0040F2B0(const CD3D10DeviceCombo_t* combo,
                                                                const DXUTD3D10DeviceSettings* wanted,
                                                                const DXUTMatchOptions* match)
{
    if (match->adapterOrdinal == DXUTMT_PRESERVE_INPUT && AdapterOrdinalOf(combo) != wanted->adapterOrdinal) {
        return false;
    }
    if (match->deviceType == DXUTMT_PRESERVE_INPUT && DriverTypeOf(combo) != wanted->driverType) {
        return false;
    }
    if (match->windowed == DXUTMT_PRESERVE_INPUT && combo->Windowed != wanted->windowed) {
        return false;
    }
    if (match->output == DXUTMT_PRESERVE_INPUT && OutputOf(combo) != wanted->output) {
        return false;
    }

    if (match->resolution == DXUTMT_PRESERVE_INPUT) {
        const GrowableArray<DxgiMode>* modes = DisplayModesOf(combo);
        bool found = false;
        for (int32_t i = 0; i < modes->size && !found; i++) {
            const DxgiMode& mode = ElementAt(modes, i);
            found = mode.width == wanted->buffer.width && mode.height == wanted->buffer.height;
        }
        if (!found) {
            return false;
        }
    }

    if (match->backBufferFormat == DXUTMT_PRESERVE_INPUT &&
        (uint32_t)combo->BackBufferFormat != wanted->buffer.format) {
        return false;
    }

    if (match->multiSample == DXUTMT_PRESERVE_INPUT &&
        !HasMultiSampleMode(&AT(const GrowableArray<uint32_t>, combo, 0x14), &AT(const GrowableArray<uint32_t>, combo, 0x20),
                            wanted->sampleCount, wanted->sampleQuality)) {
        return false;
    }

    if (match->refreshRate == DXUTMT_PRESERVE_INPUT) {
        const GrowableArray<DxgiMode>* modes = DisplayModesOf(combo);
        for (int32_t i = 0; i < modes->size; i++) {
            if (IsSameRefreshRate(ElementAt(modes, i), wanted->buffer)) {
                return true;
            }
        }
        return false;
    }
    return true;
}

// Scores how close a Direct3D 10 combination comes to the optimal settings.
// @fn 0x0040F4F0 st0(s0,s1,s2)
extern "C" float DXUTRankD3D10DeviceCombo_0040F4F0(const CD3D10DeviceCombo_t* combo, const DXUTD3D10DeviceSettings* optimal,
                                                   const DxgiMode* /*desktop*/)
{
    float ranking = 0.0f;
    if (AdapterOrdinalOf(combo) == optimal->adapterOrdinal) {
        ranking += 1000.0f;
    }
    if (OutputOf(combo) == optimal->output) {
        ranking += 500.0f;
    }
    if (DriverTypeOf(combo) == optimal->driverType) {
        ranking += 100.0f;
    }
    // Looks like a slip kept from Direct3D 9, where 1 is the hardware device.
    if (DriverTypeOf(combo) == D3D10_DRIVER_TYPE_REFERENCE) {
        ranking += 0.1f;
    }
    if (combo->Windowed == optimal->windowed) {
        ranking += 10.0f;
    }

    const GrowableArray<DxgiMode>* modes = DisplayModesOf(combo);
    bool resolutionFound = false;
    for (int32_t i = 0; i < modes->size; i++) {
        const DxgiMode& mode = ElementAt(modes, i);
        if (mode.width == optimal->buffer.width && mode.height == optimal->buffer.height) {
            resolutionFound = true;
        }
    }
    if (resolutionFound) {
        ranking += 1.0f;
    }

    if ((uint32_t)combo->BackBufferFormat == optimal->buffer.format) {
        ranking += 1.0f;
    } else {
        uint32_t wantedBits = DXUTGetDXGIColorChannelBits_0040EA30(optimal->buffer.format);
        uint32_t bits = DXUTGetDXGIColorChannelBits_0040EA30(combo->BackBufferFormat);
        ranking += RankChannelBits(bits, wantedBits);
    }

    if (HasMultiSampleMode(&AT(const GrowableArray<uint32_t>, combo, 0x14), &AT(const GrowableArray<uint32_t>, combo, 0x20),
                           optimal->sampleCount, optimal->sampleQuality)) {
        ranking += 1.0f;
    }

    bool refreshFound = false;
    for (int32_t i = 0; i < modes->size; i++) {
        if (IsSameRefreshRate(ElementAt(modes, i), optimal->buffer)) {
            refreshFound = true;
        }
    }
    if (refreshFound) {
        ranking += 1.0f;
    }
    return ranking;
}

// Scores how close a Direct3D 9 combination comes to the optimal settings.
// @fn 0x004107B0 st0(s0,s1,s2)
extern "C" float DXUTRankD3D9DeviceCombo_004107B0(const CD3D9DeviceCombo_t* combo, const DXUTD3D9DeviceSettings* optimal,
                                                  const D3D9DisplayMode* desktop)
{
    float ranking = 0.0f;
    if (combo->AdapterOrdinal == optimal->adapterOrdinal) {
        ranking += 1000.0f;
    }
    if (combo->DeviceType == optimal->deviceType) {
        ranking += 100.0f;
    }
    if (combo->DeviceType == D3DDEVTYPE_HAL) {
        ranking += 0.1f;
    }
    if (combo->Windowed == optimal->windowed) {
        ranking += 10.0f;
    }

    if (combo->AdapterFormat == optimal->adapterFormat) {
        ranking += 1.0f;
    } else {
        uint32_t wantedBits = DXUTGetAlphaOrColorChannelBits_0040E690(optimal->adapterFormat);
        uint32_t bits = DXUTGetAlphaOrColorChannelBits_0040E690(combo->AdapterFormat);
        ranking += RankChannelBits(bits, wantedBits);
    }

    // Full screen: a bonus for the desktop's format, or for X8R8G8B8 if the desktop has fewer bits.
    if (combo->Windowed == 0) {
        bool goodFormat;
        if (DXUTGetAlphaOrColorChannelBits_0040E690(desktop->format) >= 8) {
            goodFormat = combo->AdapterFormat == desktop->format;
        } else {
            goodFormat = combo->AdapterFormat == D3DFMT_X8R8G8B8;
        }
        if (goodFormat) {
            ranking += 0.1f;
        }
    }

    const CD3D9EnumDeviceInfo_t* device = AT(const CD3D9EnumDeviceInfo_t*, combo, 0x54);
    const bool hardwareTransform = (AT(uint32_t, device->Caps, 0x1C) & D3DDEVCAPS_HWTRANSFORMANDLIGHT) != 0;  // DevCaps
    if ((optimal->behaviorFlags & (D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MIXED_VERTEXPROCESSING)) != 0 &&
        hardwareTransform) {
        ranking += 1.0f;
    }
    if (hardwareTransform) {
        ranking += 0.1f;
    }

    const GrowableArray<D3D9DisplayMode>* modes = DisplayModesOf(combo);
    bool resolutionFound = false;
    for (int32_t i = 0; i < modes->size; i++) {
        const D3D9DisplayMode& mode = ElementAt(modes, i);
        if (mode.format == combo->AdapterFormat && mode.width == optimal->backBufferWidth &&
            mode.height == optimal->backBufferHeight) {
            resolutionFound = true;
        }
    }
    if (resolutionFound) {
        ranking += 1.0f;
    }

    if (combo->BackBufferFormat == optimal->backBufferFormat) {
        ranking += 1.0f;
    } else {
        uint32_t wantedBits = DXUTGetAlphaOrColorChannelBits_0040E690(optimal->backBufferFormat);
        uint32_t bits = DXUTGetAlphaOrColorChannelBits_0040E690(combo->BackBufferFormat);
        ranking += RankChannelBits(bits, wantedBits);
    }
    if (combo->BackBufferFormat == combo->AdapterFormat) {
        ranking += 0.1f;
    }

    if (HasMultiSampleMode(ListOf<uint32_t>(combo->MultiSampleTypeList), ListOf<uint32_t>(combo->MultiSampleQualityList),
                           optimal->multiSampleType, optimal->multiSampleQuality)) {
        ranking += 1.0f;
    }

    const GrowableArray<word_t>* depthFormats = ListOf<word_t>(combo->DepthStencilFormatList);
    if (depthFormats->size > 0 &&
        CGrowableArray_t_IndexOf_004B35F2(depthFormats, (const word_t*)&optimal->autoDepthStencilFormat, 0,
                                          depthFormats->size) != -1) {
        ranking += 1.0f;
    }

    bool refreshFound = false;
    for (int32_t i = 0; i < modes->size; i++) {
        const D3D9DisplayMode& mode = ElementAt(modes, i);
        if (mode.format == combo->AdapterFormat && mode.refreshRate == optimal->refreshRate) {
            refreshFound = true;
        }
    }
    if (refreshFound) {
        ranking += 1.0f;
    }

    const GrowableArray<word_t>* presentIntervals = ListOf<word_t>(combo->PresentIntervalList);
    if (presentIntervals->size > 0 &&
        CGrowableArray_t_IndexOf_004B35F2(presentIntervals, (const word_t*)&optimal->presentationInterval, 0,
                                          presentIntervals->size) != -1) {
        ranking += 1.0f;
    }
    return ranking;
}

// ---- Enumeration ------------------------------------------------------------------------------

// IDXGIOutput::GetDisplayModeList
static inline HResult GetDisplayModeList(CD3D10EnumOutputInfo_t* output, uint32_t format, uint32_t* count, DxgiMode* modes)
{
    return CallStd<HResult>(VFUNC(output->DXGIOutput, 0x20), output->DXGIOutput, format, 0u, count, modes);
}

// Lists the display modes of an output: for R8G8B8A8 only, or for four formats if all are wanted
// or if there are none for the first.
// @fn 0x0040FD50 eax(ecx,s0)
extern "C" HResult CD3D10Enumeration_t_EnumerateDisplayModes_0040FD50(CD3D10Enumeration_t* self,
                                                                      CD3D10EnumOutputInfo_t* output)
{
    const uint32_t formats[4] = {DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R16G16B16A16_FLOAT,
                                 DXGI_FORMAT_R10G10B10A2_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB};
    int32_t formatCount = self->EnumerateAllAdapterFormats ? 4 : 1;
    HResult result = RESULT_OK;

    for (int32_t i = 0; i < formatCount; i++) {
        const uint32_t format = formats[i];
        uint32_t modeCount = 512;
        DxgiMode* modes = (DxgiMode*)Mem_Alloc_00580ED0(ArrayBytes(modeCount, sizeof(DxgiMode)));
        result = GetDisplayModeList(output, format, &modeCount, modes);

        if (result == DXGI_ERROR_NOT_FOUND) {
            if (modes != nullptr) {
                Mem_Free_00580EF0(modes);
            }
            return result;
        }
        if (result == DXGI_ERROR_NOT_CURRENTLY_AVAILABLE) {
            // Over a remote session the desktop's own mode is the only one.
            if (format == DXGI_FORMAT_R8G8B8A8_UNORM && imp_GetSystemMetrics(SM_REMOTESESSION) != 0) {
                WinDevMode devMode;
                devMode.size = sizeof(devMode);
                if (imp_EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &devMode) != 0) {
                    modeCount = 1;
                    modes[0].width = devMode.pelsWidth;
                    modes[0].height = devMode.pelsHeight;
                    modes[0].format = format;
                    modes[0].refreshNumerator = 60;
                    modes[0].refreshDenominator = 1;
                    modes[0].scanlineOrdering = 1;  // progressive
                    modes[0].scaling = 1;           // centered
                    result = RESULT_OK;
                }
            }
        } else if (result == DXGI_ERROR_MORE_DATA) {
            if (modes != nullptr) {
                Mem_Free_00580EF0(modes);
                modes = nullptr;
            }
            result = GetDisplayModeList(output, format, &modeCount, nullptr);
            if (result < 0) {
                return result;
            }
            // Bug of the original: the longer list goes into a variable of its own, is never freed,
            // and the modes are then added from address 0.
            DxgiMode* longerList = (DxgiMode*)Mem_Alloc_00580ED0(ArrayBytes(modeCount, sizeof(DxgiMode)));
            result = GetDisplayModeList(output, format, &modeCount, longerList);
            if (result < 0) {
                if (longerList != nullptr) {
                    Mem_Free_00580EF0(longerList);
                }
                return result;
            }
        }

        if (modeCount == 0 && i == 0) {
            formatCount = 4;  // nothing for R8G8B8A8, so try the others
        } else if (result >= 0) {
            for (uint32_t j = 0; j < modeCount; j++) {
                CGrowableArray_t_Add_00436870(ListOf<DxgiMode>(output->DisplayModeList), modes + j);
            }
        }
        if (modes != nullptr) {
            Mem_Free_00580EF0(modes);
        }
    }
    return result;
}

// CD3D9DeviceCombo's destructor and delete.
static void DeleteCombo(CD3D9DeviceCombo_t* combo)
{
    CGrowableArray_t_SetSizeInternal_0040ED40(ListOf<DepthMultiSampleConflict>(combo->DSMSConflictList), 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(ListOf<word_t>(combo->PresentIntervalList), 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(ListOf<word_t>(combo->MultiSampleQualityList), 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(ListOf<word_t>(combo->MultiSampleTypeList), 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(ListOf<word_t>(combo->DepthStencilFormatList), 0);
    Mem_Free_00580EF0(combo);
}

// Adds to the device every combination of adapter format, back buffer format and window or full
// screen that it supports and the application accepts.
// @fn 0x004115E0 eax(ecx,s0,s1,s2)
extern "C" HResult CD3D9Enumeration_t_EnumerateDeviceCombos_004115E0(CD3D9Enumeration_t* self,
                                                                     CD3D9EnumAdapterInfo_t* adapter,
                                                                     CD3D9EnumDeviceInfo_t* device,
                                                                     const GrowableArray<word_t>* adapterFormats)
{
    const int32_t backBufferFormats[] = {D3DFMT_A8R8G8B8};  // the game cut DXUT's list down to one

    for (int32_t i = 0; i < adapterFormats->size; i++) {
        const int32_t adapterFormat = (int32_t)ElementAt(adapterFormats, i);
        for (int32_t backBufferFormat : backBufferFormats) {
            for (int32_t windowed = 0; windowed < 2; windowed++) {
                if (windowed == 0 && ListOf<D3D9DisplayMode>(adapter->DisplayModeList)->size == 0) {
                    continue;
                }
                if (CallStd<HResult>(VFUNC(self->D3D9, 0x24), self->D3D9, adapter->AdapterOrdinal, device->DeviceType,
                                     adapterFormat, backBufferFormat, windowed) < 0) {  // CheckDeviceType
                    continue;
                }
                if (self->RequirePostPixelShaderBlending &&
                    CallStd<HResult>(VFUNC(self->D3D9, 0x28), self->D3D9, adapter->AdapterOrdinal, device->DeviceType,
                                     adapterFormat, D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING, D3DRTYPE_TEXTURE,
                                     backBufferFormat) < 0) {  // CheckDeviceFormat
                    continue;
                }
                if (self->IsDeviceAcceptableFunc != nullptr &&
                    !CallStd<bool>(self->IsDeviceAcceptableFunc, &device->Caps[0], adapterFormat, backBufferFormat,
                                   windowed != 0, self->IsDeviceAcceptableUserContext)) {
                    continue;
                }

                CD3D9DeviceCombo_t* combo = (CD3D9DeviceCombo_t*)Mem_Alloc_00580ED0(sizeof(CD3D9DeviceCombo_t));
                if (combo == nullptr) {
                    return RESULT_OUT_OF_MEMORY;
                }
                memset(combo->DepthStencilFormatList, 0, sizeof(combo->DepthStencilFormatList));
                memset(combo->MultiSampleTypeList, 0, sizeof(combo->MultiSampleTypeList));
                memset(combo->MultiSampleQualityList, 0, sizeof(combo->MultiSampleQualityList));
                memset(combo->PresentIntervalList, 0, sizeof(combo->PresentIntervalList));
                memset(combo->DSMSConflictList, 0, sizeof(combo->DSMSConflictList));
                combo->AdapterOrdinal = adapter->AdapterOrdinal;
                combo->DeviceType = device->DeviceType;
                combo->AdapterFormat = adapterFormat;
                combo->BackBufferFormat = backBufferFormat;
                combo->Windowed = windowed != 0;

                CD3D9Enumeration_t_BuildDepthStencilFormatList_0040FAC0(self, combo);
                CD3D9Enumeration_t_BuildMultiSampleTypeList_0040FB60(self, combo);
                if (ListOf<word_t>(combo->MultiSampleTypeList)->size == 0) {
                    DeleteCombo(combo);
                    continue;
                }
                CD3D9Enumeration_t_BuildDSMSConflictList_0040FC00(self, combo);
                CD3D9Enumeration_t_BuildPresentIntervalList_007A7DB0(self, device, combo);
                AT(CD3D9EnumAdapterInfo_t*, combo, 0x50) = adapter;
                AT(CD3D9EnumDeviceInfo_t*, combo, 0x54) = device;
                if (CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(device->DeviceSettingsComboList), (const word_t*)&combo) < 0) {
                    DeleteCombo(combo);
                }
            }
        }
    }
    return RESULT_OK;
}
