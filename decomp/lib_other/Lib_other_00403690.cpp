// DXUT, Microsoft's Direct3D sample framework: the device cursor, the command-line overrides, the
// teardown of the Direct3D 9 device, performance counters, shortcut keys and the statistics text.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9DeviceCombo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_FAIL = (HResult)0x80004005;

static const uint32_t D3DFMT_A8R8G8B8 = 21;
static const uint32_t D3DPOOL_SCRATCH = 3;
static const uint32_t D3DPRESENT_INTERVAL_IMMEDIATE = 0x80000000;

// D3DDEVTYPE
static const uint32_t D3DDEVTYPE_HAL = 1;
static const uint32_t D3DDEVTYPE_REF = 2;

// D3D10_DRIVER_TYPE
static const uint32_t D3D10_DRIVER_TYPE_HARDWARE = 0;
static const uint32_t D3D10_DRIVER_TYPE_REFERENCE = 1;

// D3DCREATE behaviour flags
static const uint32_t D3DCREATE_PUREDEVICE = 0x10;
static const uint32_t D3DCREATE_SOFTWARE_VERTEXPROCESSING = 0x20;
static const uint32_t D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40;

// SystemParametersInfo actions
static const uint32_t SPI_SETFILTERKEYS = 0x33;
static const uint32_t SPI_SETTOGGLEKEYS = 0x35;
static const uint32_t SPI_SETSTICKYKEYS = 0x3B;

// The bits of the three accessibility settings share these values: "in use", and "may be switched
// on by its hotkey" with "ask before doing so".
static const uint32_t ACCESSIBILITY_ON = 0x1;
static const uint32_t ACCESSIBILITY_HOTKEY = 0x4 | 0x8;

// ICONINFO
struct IconInfo {
    int32_t isIcon;
    uint32_t hotspotX;
    uint32_t hotspotY;
    void* maskBitmap;
    void* colorBitmap;
};
MH2_SIZE(IconInfo, 0x14);

// BITMAP
struct GdiBitmap {
    int32_t type;
    int32_t width;
    int32_t height;
    int32_t widthBytes;
    uint16_t planes;
    uint16_t bitsPerPixel;
    void* bits;
};
MH2_SIZE(GdiBitmap, 0x18);

// BITMAPINFO
struct GdiBitmapInfo {
    uint32_t size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bitCount;
    uint32_t compression;
    uint32_t imageSize;
    int32_t pixelsPerMeterX;
    int32_t pixelsPerMeterY;
    uint32_t colorsUsed;
    uint32_t colorsImportant;
    uint32_t palette[1];
};
MH2_SIZE(GdiBitmapInfo, 0x2C);

// D3DLOCKED_RECT
struct D3DLockedRect {
    int32_t pitch;
    void* bits;
};
MH2_SIZE(D3DLockedRect, 0x8);

// The Direct3D 9 half of the device settings, with its D3DPRESENT_PARAMETERS from the width on.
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

// The Direct3D 10 half, with its DXGI_SWAP_CHAIN_DESC from the width to swapChainFlags.
struct DXUTD3D10DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t driverType;
    int32_t output;
    uint32_t backBufferWidth;
    uint32_t backBufferHeight;
    uint32_t refreshNumerator;
    uint32_t refreshDenominator;
    uint32_t backBufferFormat;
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

// STICKYKEYS and TOGGLEKEYS
struct AccessibilityKeys {
    uint32_t size;
    uint32_t flags;
};

// FILTERKEYS
struct DXUTFilterKeys {
    uint32_t size;
    uint32_t flags;
    uint32_t waitMs;
    uint32_t delayMs;
    uint32_t repeatMs;
    uint32_t bounceMs;
};

// OSVERSIONINFOW
struct OsVersionInfo {
    uint32_t size;
    uint32_t majorVersion;
    uint32_t minorVersion;
    uint32_t buildNumber;
    uint32_t platformId;
    wchar16 servicePack[128];
};
static_assert(sizeof(OsVersionInfo) == 0x114, "OSVERSIONINFOW size");

static const uint32_t VER_PLATFORM_WIN32_NT = 2;
static const int32_t WH_KEYBOARD_LL = 13;

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
int32_t imp_GetIconInfo(void* icon, IconInfo* info);
int32_t imp_GetObjectW(void* object, int32_t size, void* out);
void* imp_GetDC(void* window);
int32_t imp_ReleaseDC(void* window, void* dc);
void* imp_CreateCompatibleDC(void* dc);
int32_t imp_DeleteDC(void* dc);
void* imp_SelectObject(void* dc, void* object);
int32_t imp_DeleteObject(void* object);
int32_t imp_GetDIBits(void* dc, void* bitmap, uint32_t firstLine, uint32_t lines, void* bits, GdiBitmapInfo* info,
                      uint32_t usage);
int32_t imp_SystemParametersInfoW(uint32_t action, uint32_t size, void* data, uint32_t flags);
int32_t imp_UnhookWindowsHookEx(void* hook);
void* imp_SetWindowsHookExW(int32_t type, void* procedure, void* module, uint32_t threadId);
void* imp_GetModuleHandleW(const wchar16* name);
int32_t imp_GetVersionExW(OsVersionInfo* info);

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x0043D1E0 al(ecx)
bool DXUTState_t_GetOverrideForceHAL_0043D1E0(DXUTState_t* self);
// @abi 0x00453100 al(ecx)
bool DXUTState_t_GetOverrideForceHWVP_00453100(DXUTState_t* self);
// @abi 0x007A61F0 al(ecx)
bool DXUTState_t_GetOverrideForceSWVP_007A61F0(DXUTState_t* self);
// @abi 0x007A6550 eax(ecx)
void* DXUTState_t_GetD3D9DeviceLostFuncUserContext_007A6550(DXUTState_t* self);
// @abi 0x004A3660 eax(ecx)
void* DXUTState_t_GetD3D9DeviceDestroyedFuncUserContext_004A3660(DXUTState_t* self);
// @abi 0x004026B0 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsReset_004026B0(DXUTState_t* self, bool value);
// @abi 0x00402630 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsCreated_00402630(DXUTState_t* self, bool value);
// @abi 0x007A5A40 eax(ecx,s0)
DXUTFilterKeys* DXUTState_t_GetStartupFilterKeys_007A5A40(DXUTState_t* self, DXUTFilterKeys* out);
// @abi 0x00401E50 void(ecx,s0)
void DXUTState_t_SetKeyboardHook_00401E50(DXUTState_t* self, void* value);
// @abi 0x007A66C0 eax(ecx)
wchar16* DXUTState_t_GetStaticFrameStats_007A66C0(DXUTState_t* self);

// @abi 0x004034B0 al(s0)
bool DXUTIsD3D9Settings_004034B0(const DXUTDeviceSettings* settings);
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x00406FF0 eax(s0,s1,s2)
word_t DXUTLowLevelKeyboardProc_00406FF0(int32_t code, word_t message, word_t keyInfo);

// @abi 0x004AE6E0 eax(s0:b)
CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force);
// @abi 0x0042CD4C eax(s0:b,s1:b)
CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats);
// @abi 0x0046ADD0 eax(ecx,s0,s1,s2,s3,s4)
CD3D9DeviceCombo_t* CD3D9Enumeration_t_GetDeviceSettingsCombo_0046ADD0(CD3D9Enumeration_t* self,
                                                                     int32_t adapterOrdinal, int32_t deviceType,
                                                                     int32_t adapterFormat, int32_t backBufferFormat,
                                                                     int32_t windowed);
// @abi 0x0044AD80 eax(ecx,s0,s1,s2,s3,s4)
CD3D10DeviceCombo_t* CD3D10Enumeration_t_GetDeviceSettingsCombo_0044AD80(CD3D10Enumeration_t* self,
                                                                       int32_t adapterOrdinal, int32_t driverType,
                                                                       int32_t output, int32_t backBufferFormat,
                                                                       int32_t windowed);
// @abi 0x00413620 eax(s0,s1:b)
const wchar16* DXUTD3DFormatToString_00413620(uint32_t format, bool withPrefix);
// @abi 0x00413A10 eax(s0,s1:b)
const wchar16* DXUTDXGIFormatToString_00413A10(uint32_t format, bool withPrefix);
// @abi 0x004CC900 eax(s0,s1,s2)
HResult StringCopyWorkerW_004CC900(wchar16* out, uint32_t size, const wchar16* text);
// @abi 0x004AE450 eax(s0,s1,s2)
HResult StringCchPrintfW_004AE450(wchar16* out, uint32_t size, const wchar16* format, ...);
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

// new uint32_t[count]: a size that overflows asks for the impossible 0xFFFFFFFF bytes.
static uint32_t* NewPixels(uint32_t count)
{
    uint64_t bytes = (uint64_t)count * sizeof(uint32_t);
    return (uint32_t*)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes);
}

// ---- Cursor -----------------------------------------------------------------------------------

// Draws a Windows cursor into a Direct3D surface and makes it the cursor of the device.
// The watermark is a small grey "D3D" in the top left corner.
// @fn 0x00403690 eax(s0,s1,s2:b)
extern "C" HResult DXUTSetD3D9DeviceCursor_00403690(void* device, void* cursor, bool addWatermark)
{
    // One bit per pixel, the leftmost pixel in the highest bit.
    static const uint16_t kWatermark[5] = {0xCCC0, 0xA2A0, 0xA4A0, 0xA2A0, 0xCCC0};

    HResult result = RESULT_FAIL;
    IconInfo icon = {};
    GdiBitmap mask;
    void* surface = nullptr;  // IDirect3DSurface9*
    void* screenDC = nullptr;
    void* maskDC = nullptr;
    void* colorDC = nullptr;
    uint32_t* maskPixels = nullptr;
    uint32_t* colorPixels = nullptr;

    // Every failure leaves the block for the cleanup below.
    do {
        if (!imp_GetIconInfo(cursor, &icon)) {
            break;
        }
        if (!imp_GetObjectW(icon.maskBitmap, sizeof(mask), &mask)) {
            break;
        }

        // A cursor without a colour bitmap has both its masks in one, the AND mask above the XOR mask.
        uint32_t width = mask.width;
        uint32_t sourceHeight = mask.height;
        bool blackAndWhite = icon.colorBitmap == nullptr;
        uint32_t height = blackAndWhite ? sourceHeight / 2 : sourceHeight;

        // CreateOffscreenPlainSurface
        result = CallStd<HResult>(VFUNC(device, 0x90), device, width, height, D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH,
                                  &surface, (void*)nullptr);
        if (result < 0) {
            break;
        }

        maskPixels = NewPixels(width * sourceHeight);

        GdiBitmapInfo info;
        memset(&info, 0, sizeof(info));
        info.size = 0x28;  // the header without the palette
        info.width = width;
        info.height = sourceHeight;
        info.planes = 1;
        info.bitCount = 32;
        info.compression = 0;

        screenDC = imp_GetDC(nullptr);
        maskDC = imp_CreateCompatibleDC(screenDC);
        if (maskDC == nullptr) {
            result = RESULT_FAIL;
            break;
        }
        void* previousObject = imp_SelectObject(maskDC, icon.maskBitmap);
        imp_GetDIBits(maskDC, icon.maskBitmap, 0, sourceHeight, maskPixels, &info, 0);
        imp_SelectObject(maskDC, previousObject);

        if (!blackAndWhite) {
            colorPixels = NewPixels(width * height);
            colorDC = imp_CreateCompatibleDC(screenDC);
            if (colorDC == nullptr) {
                result = RESULT_FAIL;
                break;
            }
            imp_SelectObject(colorDC, icon.colorBitmap);
            imp_GetDIBits(colorDC, icon.colorBitmap, 0, height, colorPixels, &info, 0);
        }

        // The bitmaps are stored bottom row first. The rows of the surface are taken to be tightly
        // packed: the pitch is ignored, and so is a failed lock.
        D3DLockedRect locked;
        CallStd<HResult>(VFUNC(surface, 0x34), surface, &locked, (void*)nullptr, 0u);  // LockRect
        uint32_t* out = (uint32_t*)locked.bits;
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                uint32_t index = width * (height - 1 - y) + x;
                uint32_t color;
                uint32_t maskPixel;
                if (blackAndWhite) {
                    color = maskPixels[index];
                    maskPixel = maskPixels[width * (sourceHeight - 1 - y) + x];
                } else {
                    color = colorPixels[index];
                    maskPixel = maskPixels[index];
                }

                *out = maskPixel == 0 ? color | 0xFF000000 : 0;
                if (addWatermark && x < 12 && y < 5 && (kWatermark[y] & (1 << (15 - x))) != 0) {
                    *out |= 0xFF808080;
                }
                out++;
            }
        }
        CallStd<HResult>(VFUNC(surface, 0x38), surface);  // UnlockRect

        // SetCursorProperties
        result = CallStd<HResult>(VFUNC(device, 0x28), device, icon.hotspotX, icon.hotspotY, surface);
        if (result >= 0) {
            result = RESULT_OK;
        }
    } while (false);

    if (icon.maskBitmap != nullptr) {
        imp_DeleteObject(icon.maskBitmap);
    }
    if (icon.colorBitmap != nullptr) {
        imp_DeleteObject(icon.colorBitmap);
    }
    if (screenDC != nullptr) {
        imp_ReleaseDC(nullptr, screenDC);
    }
    if (colorDC != nullptr) {
        imp_DeleteDC(colorDC);
    }
    if (maskDC != nullptr) {
        imp_DeleteDC(maskDC);
    }
    if (colorPixels != nullptr) {
        Mem_Free_00580EF0(colorPixels);
    }
    if (maskPixels != nullptr) {
        Mem_Free_00580EF0(maskPixels);
    }
    if (surface != nullptr) {
        CallStd<uint32_t>(VFUNC(surface, 0x08), surface);  // Release
    }
    return result;
}

// ---- Device settings --------------------------------------------------------------------------

// Replaces parts of the device settings by what the command line asked for.
// @fn 0x00404D60 void(s0)
extern "C" void DXUTUpdateDeviceSettingsWithOverrides_00404D60(DXUTDeviceSettings* settings)
{
    if (DXUTIsD3D9Settings_004034B0(settings)) {
        DXUTD3D9DeviceSettings& d3d9 = settings->d3d9;

        if (LockedGet(GetDXUTState_0043189B()->OverrideAdapterOrdinal) != -1) {
            d3d9.adapterOrdinal = LockedGet(GetDXUTState_0043189B()->OverrideAdapterOrdinal);
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideFullScreen)) {
            d3d9.windowed = 0;
        }
        if (LockedGet(GetDXUTState_0043189B()->OverrideWindowed)) {
            d3d9.windowed = 1;
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideForceREF)) {
            d3d9.deviceType = D3DDEVTYPE_REF;
        } else if (DXUTState_t_GetOverrideForceHAL_0043D1E0(GetDXUTState_0043189B())) {
            d3d9.deviceType = D3DDEVTYPE_HAL;
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideWidth) != 0) {
            d3d9.backBufferWidth = LockedGet(GetDXUTState_0043189B()->OverrideWidth);
        }
        if (LockedGet(GetDXUTState_0043189B()->OverrideHeight) != 0) {
            d3d9.backBufferHeight = LockedGet(GetDXUTState_0043189B()->OverrideHeight);
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideForcePureHWVP)) {
            d3d9.behaviorFlags &= ~D3DCREATE_SOFTWARE_VERTEXPROCESSING;
            d3d9.behaviorFlags |= D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE;
        } else if (DXUTState_t_GetOverrideForceHWVP_00453100(GetDXUTState_0043189B())) {
            d3d9.behaviorFlags &= ~(D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE);
            d3d9.behaviorFlags |= D3DCREATE_HARDWARE_VERTEXPROCESSING;
        } else if (DXUTState_t_GetOverrideForceSWVP_007A61F0(GetDXUTState_0043189B())) {
            d3d9.behaviorFlags &= ~(D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE);
            d3d9.behaviorFlags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
        }
    } else {
        DXUTD3D10DeviceSettings& d3d10 = settings->d3d10;

        if (LockedGet(GetDXUTState_0043189B()->OverrideAdapterOrdinal) != -1) {
            d3d10.adapterOrdinal = LockedGet(GetDXUTState_0043189B()->OverrideAdapterOrdinal);
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideFullScreen)) {
            d3d10.windowed = 0;
        }
        if (LockedGet(GetDXUTState_0043189B()->OverrideWindowed)) {
            d3d10.windowed = 1;
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideForceREF)) {
            d3d10.driverType = D3D10_DRIVER_TYPE_REFERENCE;
        } else if (DXUTState_t_GetOverrideForceHAL_0043D1E0(GetDXUTState_0043189B())) {
            d3d10.driverType = D3D10_DRIVER_TYPE_HARDWARE;
        }

        if (LockedGet(GetDXUTState_0043189B()->OverrideWidth) != 0) {
            d3d10.backBufferWidth = LockedGet(GetDXUTState_0043189B()->OverrideWidth);
        }
        if (LockedGet(GetDXUTState_0043189B()->OverrideHeight) != 0) {
            d3d10.backBufferHeight = LockedGet(GetDXUTState_0043189B()->OverrideHeight);
        }
    }
}

// Tells the application that its device goes away, then releases the Direct3D 9 device and
// forgets everything about it. The device settings survive unless the caller drops them too.
// @fn 0x00405480 void(s0:b)
extern "C" void DXUTCleanup3D9Environment_00405480(bool releaseSettings)
{
    void* device = GetD3DDevice_00404010();
    if (device == nullptr) {
        return;
    }

    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);

    if (LockedGet(GetDXUTState_0043189B()->DeviceObjectsReset)) {
        void* deviceLost = LockedGet(GetDXUTState_0043189B()->D3D9DeviceLostFunc);
        if (deviceLost != nullptr) {
            CallStd<void>(deviceLost, DXUTState_t_GetD3D9DeviceLostFuncUserContext_007A6550(GetDXUTState_0043189B()));
        }
        DXUTState_t_SetDeviceObjectsReset_004026B0(GetDXUTState_0043189B(), false);
    }

    if (LockedGet(GetDXUTState_0043189B()->DeviceObjectsCreated)) {
        void* deviceDestroyed = LockedGet(GetDXUTState_0043189B()->D3D9DeviceDestroyedFunc);
        if (deviceDestroyed != nullptr) {
            CallStd<void>(deviceDestroyed,
                          DXUTState_t_GetD3D9DeviceDestroyedFuncUserContext_004A3660(GetDXUTState_0043189B()));
        }
        DXUTState_t_SetDeviceObjectsCreated_00402630(GetDXUTState_0043189B(), false);
    }

    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);

    CallStd<uint32_t>(VFUNC(device, 0x08), device);  // Release
    LockedSet(GetDXUTState_0043189B()->D3D9Device, (void*)nullptr);

    if (releaseSettings) {
        void* settings = LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
        if (settings != nullptr) {
            Mem_Free_00580EF0(settings);
        }
        LockedSet(GetDXUTState_0043189B()->CurrentDeviceSettings, (void*)nullptr);
    }

    uint32_t* surfaceDesc = LockedAddress(GetDXUTState_0043189B()->BackBufferSurfaceDesc9);
    for (int32_t i = 0; i < 8; i++) {
        surfaceDesc[i] = 0;
    }

    uint8_t* caps = LockedAddress(GetDXUTState_0043189B()->Caps9);
    memset(caps, 0, sizeof(DXUTState_t::Caps9));

    LockedSet(GetDXUTState_0043189B()->DeviceCreated, false);
}

// ---- Performance counters ---------------------------------------------------------------------

// The state holds 18 ID3D10Counter pointers from here on: GPU idle, vertex, geometry and pixel
// processing, bandwidths, throughputs, shader limits and cache hit rates.
static const int32_t kFirstCounterOffset = 0x19C;
static const int32_t kCounterCount = 18;

static inline void* LockedGetCounter(int32_t index)
{
    DXUTState_t* state = GetDXUTState_0043189B();
    return LockedGet(AT(void*, state, kFirstCounterOffset + index * 4));
}

// Starts every Direct3D 10 performance counter there is, unless statistics are switched off.
// @fn 0x00406030 void()
extern "C" void DXUTStartPerformanceCounters_00406030()
{
    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }
    for (int32_t i = 0; i < kCounterCount; i++) {
        void* counter = LockedGetCounter(i);
        if (counter != nullptr) {
            CallStd<void>(VFUNC(counter, 0x1C), counter);  // Begin
        }
    }
}

// Stops every Direct3D 10 performance counter there is, unless statistics are switched off.
// @fn 0x00406480 void()
extern "C" void DXUTStopPerformanceCounters_00406480()
{
    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }
    for (int32_t i = 0; i < kCounterCount; i++) {
        void* counter = LockedGetCounter(i);
        if (counter != nullptr) {
            CallStd<void>(VFUNC(counter, 0x20), counter);  // End
        }
    }
}

// ---- Shortcut keys ----------------------------------------------------------------------------

// The user's StickyKeys or ToggleKeys settings from when the program started.
static inline AccessibilityKeys LockedGetKeys(const uint32_t (&saved)[2])
{
    DXUTLock lock;
    AccessibilityKeys keys = {saved[0], saved[1]};
    return keys;
}

// Allows or blocks the Windows key and the hotkeys of StickyKeys, ToggleKeys and FilterKeys, which
// would throw the player out of a full screen game.
// @fn 0x0042EA68 void(s0:b)
extern "C" void DXUTAllowShortcutKeys_0042EA68(bool allow)
{
    LockedSet(GetDXUTState_0043189B()->AllowShortcutKeys, allow);

    if (allow) {
        // Put everything back as the user had it.
        AccessibilityKeys stickyKeys = LockedGetKeys(GetDXUTState_0043189B()->StartupStickyKeys);
        AccessibilityKeys toggleKeys = LockedGetKeys(GetDXUTState_0043189B()->StartupToggleKeys);
        DXUTFilterKeys filterKeys;
        DXUTState_t_GetStartupFilterKeys_007A5A40(GetDXUTState_0043189B(), &filterKeys);
        imp_SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(stickyKeys), &stickyKeys, 0);
        imp_SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(toggleKeys), &toggleKeys, 0);
        imp_SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(filterKeys), &filterKeys, 0);

        if (LockedGet(GetDXUTState_0043189B()->KeyboardHook) != nullptr) {
            imp_UnhookWindowsHookEx(LockedGet(GetDXUTState_0043189B()->KeyboardHook));
            DXUTState_t_SetKeyboardHook_00401E50(GetDXUTState_0043189B(), nullptr);
        }
        return;
    }

    if (LockedGet(GetDXUTState_0043189B()->KeyboardHook) == nullptr) {
        // Low-level keyboard hooks need Windows 2000 or later.
        OsVersionInfo version;
        version.size = sizeof(version);
        imp_GetVersionExW(&version);
        if (version.platformId == VER_PLATFORM_WIN32_NT && version.majorVersion > 4) {
            void* hook = imp_SetWindowsHookExW(WH_KEYBOARD_LL, (void*)DXUTLowLevelKeyboardProc_00406FF0,
                                               imp_GetModuleHandleW(nullptr), 0);
            DXUTState_t_SetKeyboardHook_00401E50(GetDXUTState_0043189B(), hook);
        }
    }

    // Switch the hotkeys off, but leave alone what the user really has in use.
    AccessibilityKeys stickyKeys = LockedGetKeys(GetDXUTState_0043189B()->StartupStickyKeys);
    if ((stickyKeys.flags & ACCESSIBILITY_ON) == 0) {
        stickyKeys.flags &= ~ACCESSIBILITY_HOTKEY;
        imp_SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(stickyKeys), &stickyKeys, 0);
    }

    AccessibilityKeys toggleKeys = LockedGetKeys(GetDXUTState_0043189B()->StartupToggleKeys);
    if ((toggleKeys.flags & ACCESSIBILITY_ON) == 0) {
        toggleKeys.flags &= ~ACCESSIBILITY_HOTKEY;
        imp_SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(toggleKeys), &toggleKeys, 0);
    }

    DXUTFilterKeys filterKeys;
    DXUTState_t_GetStartupFilterKeys_007A5A40(GetDXUTState_0043189B(), &filterKeys);
    if ((filterKeys.flags & ACCESSIBILITY_ON) == 0) {
        filterKeys.flags &= ~ACCESSIBILITY_HOTKEY;
        imp_SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(filterKeys), &filterKeys, 0);
    }
}

// ---- Statistics text --------------------------------------------------------------------------

// Writes the part of the statistics line that only changes with the device: Direct3D version, vsync,
// size, formats and multisampling. A "%s" is left in it for the frame rate.
// @fn 0x00407960 void()
extern "C" void DXUTUpdateStaticFrameStats_00407960()
{
    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }
    const DXUTDeviceSettings* settings =
        (const DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);
    if (settings == nullptr) {
        return;
    }

    if (DXUTIsD3D9Settings_004034B0(settings)) {
        const DXUTD3D9DeviceSettings& d3d9 = settings->d3d9;
        CD3D9Enumeration_t* enumeration = DXUTGetD3D9Enumeration_004AE6E0(false);
        if (enumeration == nullptr) {
            return;
        }
        const CD3D9DeviceCombo_t* combo = CD3D9Enumeration_t_GetDeviceSettingsCombo_0046ADD0(
            enumeration, d3d9.adapterOrdinal, d3d9.deviceType, d3d9.adapterFormat, d3d9.backBufferFormat,
            d3d9.windowed);
        if (combo == nullptr) {
            return;
        }

        wchar16 formatText[100];
        if (combo->AdapterFormat == combo->BackBufferFormat) {
            StringCopyWorkerW_004CC900(formatText, 100, DXUTD3DFormatToString_00413620(combo->AdapterFormat, false));
        } else {
            const wchar16* adapterFormat = DXUTD3DFormatToString_00413620(combo->AdapterFormat, false);
            const wchar16* backBufferFormat = DXUTD3DFormatToString_00413620(combo->BackBufferFormat, false);
            StringCchPrintfW_004AE450(formatText, 100, u"backbuf %s, adapter %s", backBufferFormat, adapterFormat);
        }

        wchar16 depthText[100];
        if (d3d9.enableAutoDepthStencil) {
            StringCchPrintfW_004AE450(depthText, 100, u" (%s)",
                                      DXUTD3DFormatToString_00413620(d3d9.autoDepthStencilFormat, false));
        } else {
            depthText[0] = 0;
        }

        wchar16 multiSampleText[100];
        switch (d3d9.multiSampleType) {
        case 0:
            StringCopyWorkerW_004CC900(multiSampleText, 100, u"");
            break;
        case 1:
            StringCopyWorkerW_004CC900(multiSampleText, 100, u" (Nonmaskable Multisample)");
            break;
        default:
            StringCchPrintfW_004AE450(multiSampleText, 100, u" (%dx Multisample)", d3d9.multiSampleType);
            break;
        }

        wchar16* stats = DXUTState_t_GetStaticFrameStats_007A66C0(GetDXUTState_0043189B());
        StringCchPrintfW_004AE450(stats, 256, u"D3D9 %%sVsync %s (%dx%d), %s%s%s",
                                  d3d9.presentationInterval == D3DPRESENT_INTERVAL_IMMEDIATE ? u"off" : u"on",
                                  d3d9.backBufferWidth, d3d9.backBufferHeight, formatText, depthText,
                                  multiSampleText);
    } else {
        const DXUTD3D10DeviceSettings& d3d10 = settings->d3d10;
        CD3D10Enumeration_t* enumeration = DXUTGetD3D10Enumeration_0042CD4C(false, false);
        if (enumeration == nullptr) {
            return;
        }
        const CD3D10DeviceCombo_t* combo = CD3D10Enumeration_t_GetDeviceSettingsCombo_0044AD80(
            enumeration, d3d10.adapterOrdinal, d3d10.driverType, d3d10.output, d3d10.backBufferFormat,
            d3d10.windowed);
        if (combo == nullptr) {
            return;
        }

        wchar16 formatText[100];
        StringCopyWorkerW_004CC900(formatText, 100, DXUTDXGIFormatToString_00413A10(combo->BackBufferFormat, false));

        wchar16 multiSampleText[100];
        StringCchPrintfW_004AE450(multiSampleText, 100, u" (MS%u, Q%u)", d3d10.sampleCount, d3d10.sampleQuality);

        wchar16* stats = DXUTState_t_GetStaticFrameStats_007A66C0(GetDXUTState_0043189B());
        StringCchPrintfW_004AE450(stats, 256, u"D3D10 %%sVsync %s (%dx%d), %s%s",
                                  d3d10.syncInterval == 0 ? u"off" : u"on", d3d10.backBufferWidth,
                                  d3d10.backBufferHeight, formatText, multiSampleText);
    }
}
