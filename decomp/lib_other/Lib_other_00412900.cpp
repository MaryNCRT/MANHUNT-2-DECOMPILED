// Library code that came with the game. DXUT, Microsoft's Direct3D sample framework: choosing the
// device settings closest to the wanted ones, converting settings between Direct3D 9 and 10,
// format names, functions looked up at run time and its timer. Two C library functions, and
// pieces of std::vector and std::sort for the element types also seen in vector_MoveBackward_007D7D30.cpp.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9DeviceCombo_t.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9EnumDeviceInfo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/CDXUTTimer_t.h"
#include "mh2/classes/String_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult DXUTERR_NOCOMPATIBLEDEVICES = (HResult)0x80040902;

// DXUT's CGrowableArray of pointers.
template <class T> struct PointerList {
    T** data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(PointerList<void>, 0xC);

// D3DFORMAT, the values used outside the name table
static const uint32_t D3DFMT_D24FS8 = 83;

// DXGI_FORMAT
static const uint32_t DXGI_FORMAT_R8G8B8A8_UNORM = 28;
static const uint32_t DXGI_FORMAT_D32_FLOAT = 40;

// D3DDEVTYPE
enum D3D9DeviceType {
    D3DDEVTYPE_HAL = 1,
    D3DDEVTYPE_REF = 2,
    D3DDEVTYPE_NULLREF = 4,
};

// D3D10_DRIVER_TYPE
enum D3D10DriverType {
    D3D10_DRIVER_TYPE_HARDWARE = 0,
    D3D10_DRIVER_TYPE_REFERENCE = 1,
    D3D10_DRIVER_TYPE_NULL = 2,
};

static const uint32_t D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40;
static const uint32_t D3DSWAPEFFECT_DISCARD = 1;
static const uint32_t D3DMULTISAMPLE_NONMASKABLE = 1;
static const uint32_t DXGI_USAGE_RENDER_TARGET_OUTPUT = 0x20;

// D3DPRESENT_INTERVAL_...
static const uint32_t D3DPRESENT_INTERVAL_DEFAULT = 0;
static const uint32_t D3DPRESENT_INTERVAL_TWO = 2;
static const uint32_t D3DPRESENT_INTERVAL_THREE = 4;
static const uint32_t D3DPRESENT_INTERVAL_FOUR = 8;
static const uint32_t D3DPRESENT_INTERVAL_IMMEDIATE = 0x80000000;

// D3DDISPLAYMODE
struct D3D9DisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    int32_t format;
};
MH2_SIZE(D3D9DisplayMode, 0x10);

// The Direct3D 9 device settings; from backBufferWidth on they are D3DPRESENT_PARAMETERS.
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
    uint32_t deviceWindow;  // HWND
    int32_t windowed;
    int32_t enableAutoDepthStencil;
    uint32_t autoDepthStencilFormat;
    uint32_t flags;
    uint32_t refreshRate;
    uint32_t presentationInterval;
};
MH2_SIZE(DXUTD3D9DeviceSettings, 0x48);

// DXGI_MODE_DESC
struct DxgiMode {
    int32_t width;
    int32_t height;
    uint32_t refreshNumerator;
    uint32_t refreshDenominator;
    uint32_t format;
    uint32_t scanlineOrdering;
    uint32_t scaling;
};
MH2_SIZE(DxgiMode, 0x1C);

// The Direct3D 10 device settings; from buffer to swapChainFlags they are a DXGI_SWAP_CHAIN_DESC.
struct DXUTD3D10DeviceSettings {
    uint32_t adapterOrdinal;
    uint32_t driverType;
    int32_t output;
    DxgiMode buffer;
    uint32_t sampleCount;
    uint32_t sampleQuality;
    uint32_t bufferUsage;
    uint32_t bufferCount;
    uint32_t outputWindow;  // HWND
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

// What to do with each wanted setting: ignore it, keep it, or get as close as possible.
enum DXUTMatchType {
    DXUTMT_IGNORE_INPUT = 0,
    DXUTMT_PRESERVE_INPUT = 1,
    DXUTMT_CLOSEST_TO_INPUT = 2,
};

struct DXUTMatchOptions {
    int32_t apiVersion;
    int32_t adapterOrdinal;
    int32_t output;
    int32_t deviceType;
    int32_t windowed;
    int32_t adapterFormat;
    int32_t vertexProcessing;
    int32_t resolution;
    int32_t backBufferFormat;
    int32_t backBufferCount;
    int32_t multiSample;
    int32_t swapEffect;
    int32_t depthFormat;
    int32_t stencilFormat;
    int32_t presentFlags;
    int32_t refreshRate;
    int32_t presentInterval;
};
MH2_SIZE(DXUTMatchOptions, 0x44);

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

// OSVERSIONINFOA
struct OsVersionInfo {
    uint32_t size;
    uint32_t majorVersion;
    uint32_t minorVersion;
    uint32_t buildNumber;
    uint32_t platformId;
    char servicePack[128];
};
MH2_SIZE(OsVersionInfo, 0x94);

// Element of the 0x14-byte vector: a string and three plain words.
struct StringEntry {
    String_t text;
    uint32_t words[3];
};
MH2_SIZE(StringEntry, 0x14);

// MSVC 2005 std::vector and its iterator, which knows the vector it belongs to.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

template <class T> struct VectorIterator {
    StdVector<T>* container;
    T* position;
};

struct SortEntry {
    float key;
    word_t value1;
    word_t value2;
};
MH2_SIZE(SortEntry, 0xC);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);
const wchar16* _wcsstr_006181D7(const wchar16* text, const wchar16* wanted);
void _invalid_parameter_noinfo_00618954();

void* DXUTGetD3D9Object_0041E650();
CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force);
void* CD3D9Enumeration_t_GetAdapterInfoList_0040E680(CD3D9Enumeration_t* self);
bool DXUTDoesD3D9ComboMatchPreserveOptions_007A81B0(const CD3D9DeviceCombo_t* combo, const DXUTD3D9DeviceSettings* wanted,
                                                    const DXUTMatchOptions* match);
float DXUTRankD3D9DeviceCombo_004107B0(const CD3D9DeviceCombo_t* combo, const DXUTD3D9DeviceSettings* optimal,
                                       const D3D9DisplayMode* desktop);
void DXUTBuildValidD3D9DeviceSettings_00410C60(DXUTD3D9DeviceSettings* out, const CD3D9DeviceCombo_t* combo,
                                               const DXUTD3D9DeviceSettings* wanted, const DXUTMatchOptions* match);

CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats);
void* CD3D10Enumeration_t_GetAdapterInfoList_0040EA20(CD3D10Enumeration_t* self);
HResult DXUTGetD3D10AdapterDisplayMode_004127C0(uint32_t adapter, uint32_t output, DxgiMode* mode);
bool DXUTDoesD3D10ComboMatchPreserveOptions_0040F2B0(const CD3D10DeviceCombo_t* combo,
                                                     const DXUTD3D10DeviceSettings* wanted,
                                                     const DXUTMatchOptions* match);
float DXUTRankD3D10DeviceCombo_0040F4F0(const CD3D10DeviceCombo_t* combo, const DXUTD3D10DeviceSettings* optimal,
                                        const DxgiMode* desktop);
void DXUTBuildValidD3D10DeviceSettings_00412C80(DXUTD3D10DeviceSettings* out, const CD3D10DeviceCombo_t* combo,
                                                const DXUTD3D10DeviceSettings* wanted, const DXUTMatchOptions* match);

uint32_t ConvertFormatD3D9ToDXGI_00414340(uint32_t format);
uint32_t ConvertFormatDXGIToD3D9_00414490(uint32_t format);
int64_t* CDXUTTimer_t_GetAdjustedCurrentTime_004A4C90(CDXUTTimer_t* self, int64_t* time);

void vector_InsertNU16_004CC3C0(StdVector<uint16_t>* self, VectorIterator<uint16_t> where, uint32_t count,
                                const uint16_t* value);
void vector_InsertN_004CC600(StdVector<StringEntry>* self, VectorIterator<StringEntry> where, uint32_t count,
                             const StringEntry* value);
void vector_UninitializedFillN_007D7D70(StringEntry* dest, uint32_t count, const StringEntry* value, void* allocator,
                                        const StringEntry* valueAgain, uint8_t tag);

void PushHeap_005B94F0(SortEntry* first, int32_t hole, int32_t top, SortEntry value, word_t compare);
void PushHeapDesc_005B9680(SortEntry* first, int32_t hole, int32_t top, SortEntry value, word_t compare);

void __libm_error_support_006232BC(double* arg1, double* arg2, double* result, int32_t code);
int32_t __ctrlfp_0062E566(uint32_t newControl, uint32_t mask);
int32_t __sptype_0062E445(double x);
double __handle_qnan1_0062E2FD(uint32_t opcode, double x, uint32_t savedControl);
double __frnd_0062E40A(double x);
double __except1_0062E350(uint32_t flags, uint32_t opcode, double x, double result, uint32_t savedControl);

void* imp_LoadLibraryW(const wchar16* name);
void* imp_GetModuleHandleW(const wchar16* name);
void* imp_GetProcAddress(void* module, const char* name);
int32_t imp_lstrlenW(const wchar16* text);
int32_t imp_GetVersionExA(OsVersionInfo* info);
int32_t imp_SystemParametersInfoA(uint32_t action, uint32_t param, void* data, uint32_t winIni);
int32_t imp_GetSystemMetrics(int32_t index);

extern void* g_ModuleDXGI_006DDC04;
extern void* g_CreateDXGIFactory_006DDC08;
extern void* g_ModuleD3D10_006DDC0C;
extern void* g_D3D10CreateStateBlock_006DDC10;
extern void* g_D3D10CreateDevice_006DDC14;
extern void* g_D3D10StateBlockMaskUnion_006DDC18;
extern void* g_D3D10StateBlockMaskIntersect_006DDC1C;
extern void* g_D3D10StateBlockMaskDifference_006DDC20;
extern void* g_D3D10StateBlockMaskEnableCapture_006DDC24;
extern void* g_D3D10StateBlockMaskDisableCapture_006DDC28;
extern void* g_D3D10StateBlockMaskEnableAll_006DDC2C;
extern void* g_D3D10StateBlockMaskDisableAll_006DDC30;
extern void* g_D3D10StateBlockMaskGetSetting_006DDC34;
extern void* g_GetMonitorInfo_006DDC38;
extern bool g_GetMonitorInfoLookedUp_006DDC3C;

extern uint32_t g_FloorControlWord_006DD060;  // C library: FPU control word that rounds down
extern int32_t g_UseSse2Math_007A1004;        // C library: SSE2 versions of the maths functions
}
// @abi 0x00616F0C void(s0,s1,s2)
// @abi 0x006181D7 eax(s0,s1)
// @abi 0x00618954 void()
// @abi 0x0041E650 eax()
// @abi 0x004AE6E0 eax(s0:b)
// @abi 0x0040E680 eax(ecx)
// @abi 0x007A81B0 al(s0,s1,s2)
// @abi 0x004107B0 st0(s0,s1,s2)
// @abi 0x00410C60 void(s0,s1,s2,s3)
// @abi 0x0042CD4C eax(s0:b,s1:b)
// @abi 0x0040EA20 eax(ecx)
// @abi 0x004127C0 eax(s0,s1,s2)
// @abi 0x0040F2B0 al(s0,s1,s2)
// @abi 0x0040F4F0 st0(s0,s1,s2)
// @abi 0x00412C80 void(s0,s1,s2,s3)
// @abi 0x00414340 eax(s0)
// @abi 0x00414490 eax(s0)
// @abi 0x004A4C90 eax(ecx,s0)
// @abi 0x004CC3C0 void(ecx,s0:2,s2,s3)
// @abi 0x004CC600 void(ecx,s0:2,s2,s3)
// @abi 0x007D7D70 void(s0,s1,s2,s3,s4,s5:b)
// @abi 0x005B94F0 void(s0,s1,s2,s3:3,s6)
// @abi 0x005B9680 void(s0,s1,s2,s3:3,s6)
// @abi 0x006232BC void(s0,s1,s2,s3)
// @abi 0x0062E566 eax(s0,s1)
// @abi 0x0062E445 eax(s0:2)
// @abi 0x0062E2FD st0(s0,s1:2,s3)
// @abi 0x0062E40A st0(s0:2)
// @abi 0x0062E350 st0(s0,s1,s2:2,s4:2,s6)

// CGrowableArray::GetAt. A bad index is reported, then used all the same.
template <class T> static T* GetAt(const PointerList<T>* list, int32_t index)
{
    if (index < 0 || index >= list->size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x58);
    }
    return list->data[index];
}

// Number of whole elements between two addresses.
template <class T> static int32_t CountBetween(const T* first, const T* last)
{
    return (int32_t)((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(T);
}

// ---- Choosing device settings -------------------------------------------------------------------

// Finds the Direct3D 9 settings the hardware supports that come closest to the optimal ones,
// among those that keep what the match options say must be kept.
// @fn 0x00412900 eax(s0,s1,s2,s3)
extern "C" HResult DXUTFindValidD3D9DeviceSettings_00412900(DXUTD3D9DeviceSettings* out,
                                                            const DXUTD3D9DeviceSettings* wanted,
                                                            const DXUTMatchOptions* match,
                                                            const DXUTD3D9DeviceSettings* optimal)
{
    float bestRanking = -1.0f;
    CD3D9DeviceCombo_t* bestCombo = nullptr;
    void* d3d9 = DXUTGetD3D9Object_0041E650();
    CD3D9Enumeration_t* enumeration = DXUTGetD3D9Enumeration_004AE6E0(false);
    PointerList<CD3D9EnumAdapterInfo_t>* adapters =
        (PointerList<CD3D9EnumAdapterInfo_t>*)CD3D9Enumeration_t_GetAdapterInfoList_0040E680(enumeration);

    for (int32_t i = 0; i < adapters->size; i++) {
        CD3D9EnumAdapterInfo_t* adapter = GetAt(adapters, i);
        D3D9DisplayMode desktop;
        CallStd<HResult>(VFUNC(d3d9, 0x20), d3d9, adapter->AdapterOrdinal, &desktop);  // GetAdapterDisplayMode

        PointerList<CD3D9EnumDeviceInfo_t>* devices = (PointerList<CD3D9EnumDeviceInfo_t>*)adapter->DeviceInfoList;
        for (int32_t j = 0; j < devices->size; j++) {
            CD3D9EnumDeviceInfo_t* device = GetAt(devices, j);
            PointerList<CD3D9DeviceCombo_t>* combos = (PointerList<CD3D9DeviceCombo_t>*)device->DeviceSettingsComboList;
            for (int32_t k = 0; k < combos->size; k++) {
                CD3D9DeviceCombo_t* combo = GetAt(combos, k);
                // A window has to use the desktop's format.
                if (combo->Windowed != 0 && combo->AdapterFormat != desktop.format) {
                    continue;
                }
                if (!DXUTDoesD3D9ComboMatchPreserveOptions_007A81B0(combo, wanted, match)) {
                    continue;
                }
                float ranking = DXUTRankD3D9DeviceCombo_004107B0(combo, optimal, &desktop);
                if (bestRanking < ranking) {
                    bestRanking = ranking;
                    bestCombo = combo;
                }
            }
        }
    }

    if (bestCombo == nullptr) {
        return DXUTERR_NOCOMPATIBLEDEVICES;
    }
    DXUTD3D9DeviceSettings valid;
    DXUTBuildValidD3D9DeviceSettings_00410C60(&valid, bestCombo, wanted, match);
    *out = valid;
    return RESULT_OK;
}

// Fills in the best Direct3D 10 settings: the wanted value where the match options do not ignore
// it, otherwise a default.
// @fn 0x007A8BF0 void(s0,s1,s2)
extern "C" void DXUTBuildOptimalD3D10DeviceSettings_007A8BF0(DXUTD3D10DeviceSettings* optimal,
                                                             const DXUTD3D10DeviceSettings* wanted,
                                                             const DXUTMatchOptions* match)
{
    memset(optimal, 0, sizeof(*optimal));

    DxgiMode desktop;
    desktop.width = 640;
    desktop.height = 480;
    desktop.refreshNumerator = 60;
    desktop.refreshDenominator = 1;
    desktop.format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desktop.scanlineOrdering = 0;
    desktop.scaling = 0;
    DXUTGetD3D10AdapterDisplayMode_004127C0(optimal->adapterOrdinal, 0, &desktop);

    optimal->adapterOrdinal = match->adapterOrdinal == DXUTMT_IGNORE_INPUT ? 0 : wanted->adapterOrdinal;
    optimal->driverType = match->deviceType == DXUTMT_IGNORE_INPUT ? (uint32_t)D3D10_DRIVER_TYPE_HARDWARE : wanted->driverType;
    optimal->windowed = match->windowed == DXUTMT_IGNORE_INPUT ? 1 : wanted->windowed;
    optimal->output = match->output == DXUTMT_IGNORE_INPUT ? 0 : wanted->output;
    optimal->createFlags = wanted->createFlags;

    if (match->resolution != DXUTMT_IGNORE_INPUT) {
        optimal->buffer.width = wanted->buffer.width;
        optimal->buffer.height = wanted->buffer.height;
    } else if (optimal->windowed != 0) {
        optimal->buffer.width = 640;
        optimal->buffer.height = 480;
    } else {
        optimal->buffer.width = desktop.width;
        optimal->buffer.height = desktop.height;
    }

    optimal->buffer.format = match->backBufferFormat == DXUTMT_IGNORE_INPUT ? desktop.format : wanted->buffer.format;
    optimal->bufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    optimal->bufferCount = match->backBufferCount == DXUTMT_IGNORE_INPUT ? 2 : wanted->bufferCount;

    if (match->multiSample == DXUTMT_IGNORE_INPUT) {
        optimal->sampleCount = 0;
        optimal->sampleQuality = 0;
    } else {
        optimal->sampleCount = wanted->sampleCount;
        optimal->sampleQuality = wanted->sampleQuality;
    }

    optimal->swapEffect = match->swapEffect == DXUTMT_IGNORE_INPUT ? 0 : wanted->swapEffect;

    if (match->depthFormat == DXUTMT_IGNORE_INPUT && match->stencilFormat == DXUTMT_IGNORE_INPUT) {
        optimal->autoCreateDepthStencil = true;
        optimal->autoDepthStencilFormat = DXGI_FORMAT_D32_FLOAT;
    } else {
        optimal->autoCreateDepthStencil = wanted->autoCreateDepthStencil;
        optimal->autoDepthStencilFormat = wanted->autoDepthStencilFormat;
    }

    optimal->presentFlags = match->presentFlags == DXUTMT_IGNORE_INPUT ? 0 : wanted->presentFlags;

    if (match->refreshRate == DXUTMT_IGNORE_INPUT) {
        optimal->buffer.refreshNumerator = 60;
        optimal->buffer.refreshDenominator = 1;
    } else {
        optimal->buffer.refreshNumerator = wanted->buffer.refreshNumerator;
        optimal->buffer.refreshDenominator = wanted->buffer.refreshDenominator;
    }

    optimal->syncInterval = match->presentInterval == DXUTMT_IGNORE_INPUT ? 1 : wanted->syncInterval;
}

// The Direct3D 10 counterpart of DXUTFindValidD3D9DeviceSettings.
// @fn 0x00413120 eax(s0,s1,s2,s3)
extern "C" HResult DXUTFindValidD3D10DeviceSettings_00413120(DXUTD3D10DeviceSettings* out,
                                                             const DXUTD3D10DeviceSettings* wanted,
                                                             const DXUTMatchOptions* match,
                                                             const DXUTD3D10DeviceSettings* optimal)
{
    float bestRanking = -1.0f;
    CD3D10DeviceCombo_t* bestCombo = nullptr;
    CD3D10Enumeration_t* enumeration = DXUTGetD3D10Enumeration_0042CD4C(false, false);
    PointerList<CD3D10EnumAdapterInfo_t>* adapters =
        (PointerList<CD3D10EnumAdapterInfo_t>*)CD3D10Enumeration_t_GetAdapterInfoList_0040EA20(enumeration);

    for (int32_t i = 0; i < adapters->size; i++) {
        CD3D10EnumAdapterInfo_t* adapter = GetAt(adapters, i);
        DxgiMode desktop;
        DXUTGetD3D10AdapterDisplayMode_004127C0(adapter->AdapterOrdinal, 0, &desktop);

        PointerList<CD3D10DeviceCombo_t>* combos = (PointerList<CD3D10DeviceCombo_t>*)adapter->DeviceSettingsComboList;
        for (int32_t j = 0; j < combos->size; j++) {
            CD3D10DeviceCombo_t* combo = GetAt(combos, j);
            if (!DXUTDoesD3D10ComboMatchPreserveOptions_0040F2B0(combo, wanted, match)) {
                continue;
            }
            float ranking = DXUTRankD3D10DeviceCombo_0040F4F0(combo, optimal, &desktop);
            if (bestRanking < ranking) {
                bestRanking = ranking;
                bestCombo = combo;
            }
        }
    }

    if (bestCombo == nullptr) {
        return DXUTERR_NOCOMPATIBLEDEVICES;
    }
    DXUTD3D10DeviceSettings valid;
    DXUTBuildValidD3D10DeviceSettings_00412C80(&valid, bestCombo, wanted, match);
    *out = valid;
    return RESULT_OK;
}

// ---- Format names ---------------------------------------------------------------------------------

// The name of a D3DFORMAT, with or without its "D3DFMT_" prefix.
// @fn 0x00413620 eax(s0,s1:b)
extern "C" const wchar16* DXUTD3DFormatToString_00413620(uint32_t format, bool withPrefix)
{
    const wchar16* name;
    switch (format) {
    case 0: name = u"D3DFMT_UNKNOWN"; break;
    case 20: name = u"D3DFMT_R8G8B8"; break;
    case 21: name = u"D3DFMT_A8R8G8B8"; break;
    case 22: name = u"D3DFMT_X8R8G8B8"; break;
    case 23: name = u"D3DFMT_R5G6B5"; break;
    case 24: name = u"D3DFMT_X1R5G5B5"; break;
    case 25: name = u"D3DFMT_A1R5G5B5"; break;
    case 26: name = u"D3DFMT_A4R4G4B4"; break;
    case 27: name = u"D3DFMT_R3G3B2"; break;
    case 28: name = u"D3DFMT_A8"; break;
    case 29: name = u"D3DFMT_A8R3G3B2"; break;
    case 30: name = u"D3DFMT_X4R4G4B4"; break;
    case 31: name = u"D3DFMT_A2B10G10R10"; break;
    case 32: name = u"D3DFMT_A8B8G8R8"; break;
    case 33: name = u"D3DFMT_X8B8G8R8"; break;
    case 34: name = u"D3DFMT_G16R16"; break;
    case 35: name = u"D3DFMT_A2R10G10B10"; break;
    case 36: name = u"D3DFMT_A16B16G16R16"; break;
    case 40: name = u"D3DFMT_A8P8"; break;
    case 41: name = u"D3DFMT_P8"; break;
    case 50: name = u"D3DFMT_L8"; break;
    case 51: name = u"D3DFMT_A8L8"; break;
    case 52: name = u"D3DFMT_A4L4"; break;
    case 60: name = u"D3DFMT_V8U8"; break;
    case 61: name = u"D3DFMT_L6V5U5"; break;
    case 62: name = u"D3DFMT_X8L8V8U8"; break;
    case 63: name = u"D3DFMT_Q8W8V8U8"; break;
    case 64: name = u"D3DFMT_V16U16"; break;
    case 67: name = u"D3DFMT_A2W10V10U10"; break;
    case 70: name = u"D3DFMT_D16_LOCKABLE"; break;
    case 71: name = u"D3DFMT_D32"; break;
    case 73: name = u"D3DFMT_D15S1"; break;
    case 75: name = u"D3DFMT_D24S8"; break;
    case 77: name = u"D3DFMT_D24X8"; break;
    case 79: name = u"D3DFMT_D24X4S4"; break;
    case 80: name = u"D3DFMT_D16"; break;
    case 81: name = u"D3DFMT_L16"; break;
    case 100: name = u"D3DFMT_VERTEXDATA"; break;
    case 101: name = u"D3DFMT_INDEX16"; break;
    case 102: name = u"D3DFMT_INDEX32"; break;
    case 110: name = u"D3DFMT_Q16W16V16U16"; break;
    case 111: name = u"D3DFMT_R16F"; break;
    case 112: name = u"D3DFMT_G16R16F"; break;
    case 113: name = u"D3DFMT_A16B16G16R16F"; break;
    case 114: name = u"D3DFMT_R32F"; break;
    case 115: name = u"D3DFMT_G32R32F"; break;
    case 116: name = u"D3DFMT_A32B32G32R32F"; break;
    case 117: name = u"D3DFMT_CxV8U8"; break;
    // The rest are four-character codes.
    case 0x3154454D: name = u"D3DFMT_MULTI2_ARGB8"; break;  // MET1
    case 0x31545844: name = u"D3DFMT_DXT1"; break;
    case 0x32545844: name = u"D3DFMT_DXT2"; break;
    case 0x33545844: name = u"D3DFMT_DXT3"; break;
    case 0x34545844: name = u"D3DFMT_DXT4"; break;
    case 0x35545844: name = u"D3DFMT_DXT5"; break;
    case 0x32595559: name = u"D3DFMT_YUY2"; break;
    case 0x59565955: name = u"D3DFMT_UYVY"; break;
    default: name = u"Unknown format"; break;
    }
    if (withPrefix || _wcsstr_006181D7(name, u"D3DFMT_") == nullptr) {
        return name;
    }
    return name + imp_lstrlenW(u"D3DFMT_");
}

// ---- System functions looked up at run time -----------------------------------------------------

// Loads d3d10.dll and dxgi.dll and looks up their functions, once. Returns whether both are there.
// (After a first call that found only one of them, later calls return true.)
// @fn 0x00413FC0 al()
extern "C" bool DXUT_EnsureD3D10APIs_00413FC0()
{
    if (g_ModuleD3D10_006DDC0C != nullptr || g_ModuleDXGI_006DDC04 != nullptr) {
        return true;
    }
    g_ModuleD3D10_006DDC0C = imp_LoadLibraryW(u"d3d10.dll");
    if (g_ModuleD3D10_006DDC0C != nullptr) {
        g_D3D10CreateStateBlock_006DDC10 = imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10CreateStateBlock");
        g_D3D10CreateDevice_006DDC14 = imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10CreateDevice");
        g_D3D10StateBlockMaskUnion_006DDC18 = imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskUnion");
        g_D3D10StateBlockMaskIntersect_006DDC1C =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskIntersect");
        g_D3D10StateBlockMaskDifference_006DDC20 =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskDifference");
        g_D3D10StateBlockMaskEnableCapture_006DDC24 =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskEnableCapture");
        g_D3D10StateBlockMaskDisableCapture_006DDC28 =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskDisableCapture");
        g_D3D10StateBlockMaskEnableAll_006DDC2C =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskEnableAll");
        g_D3D10StateBlockMaskDisableAll_006DDC30 =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskDisableAll");
        g_D3D10StateBlockMaskGetSetting_006DDC34 =
            imp_GetProcAddress(g_ModuleD3D10_006DDC0C, "D3D10StateBlockMaskGetSetting");
    }
    g_ModuleDXGI_006DDC04 = imp_LoadLibraryW(u"dxgi.dll");
    if (g_ModuleDXGI_006DDC04 != nullptr) {
        g_CreateDXGIFactory_006DDC08 = imp_GetProcAddress(g_ModuleDXGI_006DDC04, "CreateDXGIFactory");
    }
    return g_ModuleDXGI_006DDC04 != nullptr && g_ModuleD3D10_006DDC0C != nullptr;
}

// GetMonitorInfo, looked up on first use. On a Windows without it, describes the only monitor.
// @fn 0x00436416 eax(s0,s1)
extern "C" int32_t DXUTGetMonitorInfo_00436416(void* monitor, MonitorInfo* info)
{
    if (!g_GetMonitorInfoLookedUp_006DDC3C) {
        g_GetMonitorInfoLookedUp_006DDC3C = true;
        void* user32 = imp_GetModuleHandleW(u"USER32");
        if (user32 != nullptr) {
            OsVersionInfo version;
            memset(&version.majorVersion, 0, sizeof(version) - 4);
            version.size = sizeof(version);
            imp_GetVersionExA(&version);
            bool isWindowsNT = version.platformId == 2;
            g_GetMonitorInfo_006DDC38 = imp_GetProcAddress(user32, isWindowsNT ? "GetMonitorInfoW" : "GetMonitorInfoA");
        }
    }
    if (g_GetMonitorInfo_006DDC38 != nullptr) {
        return CallStd<int32_t>(g_GetMonitorInfo_006DDC38, monitor, info);
    }

    void* const PRIMARY_MONITOR = (void*)(uintptr_t)0x12340042;  // DXUT's made-up handle
    WinRect work;
    if (monitor == PRIMARY_MONITOR && info != nullptr && info->size >= sizeof(MonitorInfo) &&
        imp_SystemParametersInfoA(0x30, 0, &work, 0) != 0) {  // SPI_GETWORKAREA
        info->monitor.left = 0;
        info->monitor.top = 0;
        info->monitor.right = imp_GetSystemMetrics(0);   // SM_CXSCREEN
        info->monitor.bottom = imp_GetSystemMetrics(1);  // SM_CYSCREEN
        info->work = work;
        info->flags = 1;  // MONITORINFOF_PRIMARY
        return 1;
    }
    return 0;
}

// ---- Timer ------------------------------------------------------------------------------------

// The timer's 64-bit tick counts are declared as pairs of words in the class header.
static int64_t& Ticks(int32_t (&words)[2])
{
    return *(int64_t*)words;
}

// The time since the timer's start, the system's absolute time and the time since the last call,
// all in seconds.
// @fn 0x00414700 void(ecx,s0,s1,s2)
extern "C" void CDXUTTimer_t_GetTimeValues_00414700(CDXUTTimer_t* self, double* time, double* absoluteTime,
                                                    float* elapsedTime)
{
    if (time == nullptr || absoluteTime == nullptr || elapsedTime == nullptr) {
        _wassert_00616F0C(u"pfTime && pfAbsoluteTime && pfElapsedTime",
                          u"W:\\Manhunt2_PC\\mh2_vs2005\\DXUT\\Core\\DXUTmisc.cpp", 0x71);
    }
    int64_t now;
    CDXUTTimer_t_GetAdjustedCurrentTime_004A4C90(self, &now);

    double ticksPerSecond = (double)Ticks(self->QPFTicksPerSec);
    float elapsed = (float)((double)(now - Ticks(self->LastElapsedTime)) / ticksPerSecond);
    Ticks(self->LastElapsedTime) = now;
    // The counter can run backwards when the thread moves to another processor.
    if (elapsed < 0.0f) {
        elapsed = 0.0f;
    }
    *absoluteTime = (double)now / ticksPerSecond;
    *time = (double)(now - Ticks(self->BaseTime)) / (double)Ticks(self->QPFTicksPerSec);
    *elapsedTime = elapsed;
}

// ---- Converting device settings -----------------------------------------------------------------

// Direct3D 10 settings to Direct3D 9. A device type with no counterpart is left as it was.
// @fn 0x004147C0 void(s0,s1)
extern "C" void DXUTConvertDeviceSettings10to9_004147C0(const DXUTD3D10DeviceSettings* in, DXUTD3D9DeviceSettings* out)
{
    out->adapterOrdinal = in->adapterOrdinal;
    if (in->driverType == D3D10_DRIVER_TYPE_HARDWARE) {
        out->deviceType = D3DDEVTYPE_HAL;
    } else if (in->driverType == D3D10_DRIVER_TYPE_REFERENCE) {
        out->deviceType = D3DDEVTYPE_REF;
    } else if (in->driverType == D3D10_DRIVER_TYPE_NULL) {
        out->deviceType = D3DDEVTYPE_NULLREF;
    }
    out->adapterFormat = ConvertFormatDXGIToD3D9_00414490(in->buffer.format);
    out->behaviorFlags = D3DCREATE_HARDWARE_VERTEXPROCESSING;
    out->backBufferWidth = in->buffer.width;
    out->backBufferHeight = in->buffer.height;
    out->backBufferFormat = ConvertFormatDXGIToD3D9_00414490(in->buffer.format);
    out->backBufferCount = in->bufferCount;
    out->multiSampleType = in->sampleCount;
    out->multiSampleQuality = in->sampleQuality;
    out->swapEffect = D3DSWAPEFFECT_DISCARD;
    out->deviceWindow = in->outputWindow;
    out->windowed = in->windowed;
    out->enableAutoDepthStencil = 1;
    out->autoDepthStencilFormat = D3DFMT_D24FS8;
    out->flags = 0;
    if (in->buffer.refreshDenominator == 0) {
        out->refreshRate = 60;
    } else {
        out->refreshRate = in->buffer.refreshNumerator / in->buffer.refreshDenominator;
    }
    switch (in->syncInterval) {
    case 0: out->presentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE; break;
    case 2: out->presentationInterval = D3DPRESENT_INTERVAL_TWO; break;
    case 3: out->presentationInterval = D3DPRESENT_INTERVAL_THREE; break;
    case 4: out->presentationInterval = D3DPRESENT_INTERVAL_FOUR; break;
    default: out->presentationInterval = D3DPRESENT_INTERVAL_DEFAULT; break;
    }
}

// Direct3D 9 settings to Direct3D 10. Leaves the swap effect, the swap chain flags, the scanline
// order, the scaling and the depth buffer settings as they were.
// @fn 0x007A93C0 void(s0,s1)
extern "C" void DXUTConvertDeviceSettings9to10_007A93C0(const DXUTD3D9DeviceSettings* in, DXUTD3D10DeviceSettings* out)
{
    out->adapterOrdinal = in->adapterOrdinal;
    if (in->deviceType == D3DDEVTYPE_HAL) {
        out->driverType = D3D10_DRIVER_TYPE_HARDWARE;
    } else if (in->deviceType == D3DDEVTYPE_REF) {
        out->driverType = D3D10_DRIVER_TYPE_REFERENCE;
    } else if (in->deviceType == D3DDEVTYPE_NULLREF) {
        out->driverType = D3D10_DRIVER_TYPE_NULL;
    }
    out->output = 0;
    out->buffer.width = in->backBufferWidth;
    out->buffer.height = in->backBufferHeight;
    out->buffer.refreshNumerator = in->refreshRate;
    out->buffer.refreshDenominator = 1;
    out->buffer.format = ConvertFormatD3D9ToDXGI_00414340(in->backBufferFormat);
    if (in->multiSampleType == D3DMULTISAMPLE_NONMASKABLE) {
        out->sampleCount = in->multiSampleQuality;
        out->sampleQuality = 0;
    } else {
        out->sampleCount = in->multiSampleType;
        out->sampleQuality = in->multiSampleQuality;
    }
    out->bufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    out->bufferCount = in->backBufferCount;
    out->outputWindow = in->deviceWindow;
    out->windowed = in->windowed;
    out->createFlags = 0;
    switch (in->presentationInterval) {
    case D3DPRESENT_INTERVAL_IMMEDIATE: out->syncInterval = 0; break;
    case D3DPRESENT_INTERVAL_TWO: out->syncInterval = 2; break;
    case D3DPRESENT_INTERVAL_THREE: out->syncInterval = 3; break;
    case D3DPRESENT_INTERVAL_FOUR: out->syncInterval = 4; break;
    default: out->syncInterval = 1; break;
    }
    out->presentFlags = 0;
}

// ---- C library ------------------------------------------------------------------------------------

static uint64_t DoubleToBits(double x)
{
    uint64_t bits;
    memcpy(&bits, &x, sizeof(bits));
    return bits;
}

static double BitsToDouble(uint64_t bits)
{
    double x;
    memcpy(&x, &bits, sizeof(x));
    return x;
}

// floor. The original also takes the second, x87 way if a floating point exception is unmasked in
// the processor's control registers; the C library masks them all, so that test is left out.
// @fn 0x0042DADD st0(s0:2)
extern "C" double floor_0042DADD(double x)
{
    if (g_UseSse2Math_007A1004 != 0) {
        uint64_t bits = DoubleToBits(x);
        bool negative = (bits >> 63) != 0;
        int32_t exponent = (int32_t)(bits >> 52) & 0x7FF;
        if (exponent > 0x432) {  // no fraction bits, infinite or not a number
            if (x != x) {
                __libm_error_support_006232BC(&x, &x, &x, 0x3ED);
            }
            return x;
        }
        if (exponent < 0x3FF) {  // between -1 and 1
            if (!negative) {
                return 0.0;
            }
            return x < 0.0 ? -1.0 : -0.0;
        }
        int32_t fractionBits = 0x433 - exponent;
        double truncated = BitsToDouble(bits >> fractionBits << fractionBits);
        if (negative && x < truncated) {
            truncated -= 1.0;
        }
        return truncated;
    }

    const uint32_t OPCODE_FLOOR = 0xB;
    uint32_t savedControl = (uint32_t)__ctrlfp_0062E566(g_FloorControlWord_006DD060, 0xFFFF);
    if (((DoubleToBits(x) >> 48) & 0x7FF0) == 0x7FF0) {
        int32_t type = __sptype_0062E445(x);
        if (type == 1 || type == 2) {  // infinite
            __ctrlfp_0062E566(savedControl, 0xFFFF);
            return x;
        }
        if (type == 3) {  // quiet NaN
            return __handle_qnan1_0062E2FD(OPCODE_FLOOR, x, savedControl);
        }
        return __except1_0062E350(8, OPCODE_FLOOR, x, x + 1.0, savedControl);  // invalid operation
    }
    double rounded = __frnd_0062E40A(x);
    if (x == rounded || (savedControl & 0x20) != 0) {  // exact, or inexact results are masked
        __ctrlfp_0062E566(savedControl, 0xFFFF);
        return rounded;
    }
    return __except1_0062E350(0x10, OPCODE_FLOOR, x, rounded, savedControl);  // inexact result
}

// The value of a decimal digit in any of the scripts the C library knows, or -1.
// @fn 0x0042F255 eax(s0:w)
extern "C" int32_t wchartodigit_0042F255(uint16_t character)
{
    // The zero of each script; its other digits follow it.
    static const uint16_t ZEROES[] = {
        0x0030,  // ASCII
        0x0660,  // Arabic-Indic
        0x06F0,  // extended Arabic-Indic
        0x0966,  // Devanagari
        0x09E6,  // Bengali
        0x0A66,  // Gurmukhi
        0x0AE6,  // Gujarati
        0x0B66,  // Oriya
        0x0C66,  // Telugu
        0x0CE6,  // Kannada
        0x0D66,  // Malayalam
        0x0E50,  // Thai
        0x0ED0,  // Lao
        0x0F20,  // Tibetan
        0x1040,  // Myanmar
        0x17E0,  // Khmer
        0x1810,  // Mongolian
        0xFF10,  // full width
    };
    for (uint16_t zero : ZEROES) {
        if (character < zero) {
            return -1;
        }
        if (character < zero + 10) {
            return character - zero;
        }
    }
    return -1;
}

// ---- std::vector ------------------------------------------------------------------------------------

// Where an iterator points, as an index. Reports an iterator of another vector.
template <class T> static int32_t IndexOf(StdVector<T>* self, VectorIterator<T> where)
{
    T* first = self->first;
    if (first == nullptr || CountBetween(first, self->last) == 0) {
        return 0;
    }
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    if (where.container == nullptr || where.container != self) {
        _invalid_parameter_noinfo_00618954();
    }
    return CountBetween(first, where.position);
}

// The iterator for an index. Reports one that is out of range.
template <class T> static VectorIterator<T>* MakeIterator(VectorIterator<T>* result, StdVector<T>* self, int32_t index)
{
    T* first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    T* position = first + index;
    if (position > self->last || position < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = position;
    result->container = self;
    return result;
}

// Inserts a 16-bit value; result receives the iterator of the new element.
// @fn 0x00445330 eax(ecx,s0,s1:2,s3)
extern "C" VectorIterator<uint16_t>* vector_InsertU16_00445330(StdVector<uint16_t>* self, VectorIterator<uint16_t>* result,
                                                               VectorIterator<uint16_t> where, const uint16_t* value)
{
    int32_t index = IndexOf(self, where);
    vector_InsertNU16_004CC3C0(self, where, 1, value);
    return MakeIterator(result, self, index);
}

// The same for the 0x14-byte entries.
// @fn 0x007D7F10 eax(ecx,s0,s1:2,s3)
extern "C" VectorIterator<StringEntry>* vector_Insert_007D7F10(StdVector<StringEntry>* self,
                                                               VectorIterator<StringEntry>* result,
                                                               VectorIterator<StringEntry> where, const StringEntry* value)
{
    int32_t index = IndexOf(self, where);
    vector_InsertN_004CC600(self, where, 1, value);
    return MakeIterator(result, self, index);
}

// Adds an entry at the end, in the spare storage if there is some.
// @fn 0x007D8010 void(ecx,s0)
extern "C" void vector_PushBack_007D8010(StdVector<StringEntry>* self, const StringEntry* value)
{
    StringEntry* first = self->first;
    uint32_t size = first != nullptr ? (uint32_t)CountBetween(first, self->last) : 0;
    if (first != nullptr && size < (uint32_t)CountBetween(first, self->end)) {
        StringEntry* last = self->last;
        vector_UninitializedFillN_007D7D70(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }
    VectorIterator<StringEntry> where = {self, self->last};
    if (first > where.position) {
        _invalid_parameter_noinfo_00618954();
    }
    VectorIterator<StringEntry> inserted;
    vector_Insert_007D7F10(self, &inserted, where, value);
}

// ---- std::sort of 12-byte entries by their float key -----------------------------------------------
// The plain versions sort upwards, the Desc versions downwards. The trailing words are the
// comparison object and the library's unused type arguments.

// Rotates a range so that `middle` comes first, one cycle of moves at a time.
// @fn 0x005B9570 void(s0,s1,s2,s3,s4)
extern "C" void Rotate_005B9570(SortEntry* first, SortEntry* middle, SortEntry* last, word_t unused1, word_t unused2)
{
    int32_t shift = CountBetween(first, middle);
    int32_t count = CountBetween(first, last);

    // The greatest common divisor is the number of cycles.
    int32_t cycles = count;
    for (int32_t factor = shift; factor != 0;) {
        int32_t remainder = cycles % factor;
        cycles = factor;
        factor = remainder;
    }
    if (cycles >= count) {
        return;
    }

    for (; cycles > 0; cycles--) {
        SortEntry* start = first + cycles;
        SortEntry saved = *start;
        SortEntry* hole = start;
        SortEntry* next = start + shift;
        if (next == last) {
            next = first;
        }
        while (next != start) {
            *hole = *next;
            hole = next;
            int32_t remaining = CountBetween(next, last);
            if (shift < remaining) {
                next += shift;
            } else {
                next = first + (shift - remaining);
            }
        }
        *hole = saved;
    }
}

static void SwapEntries(SortEntry* a, SortEntry* b)
{
    SortEntry saved = *b;
    *b = *a;
    *a = saved;
}

// Sorts three entries, so that the middle one is the median.
// @fn 0x005B98B0 void(s0,s1,s2,s3)
extern "C" void Med3_005B98B0(SortEntry* first, SortEntry* middle, SortEntry* last, word_t compare)
{
    if (middle->key < first->key) {
        SwapEntries(first, middle);
    }
    if (last->key < middle->key) {
        SwapEntries(middle, last);
    }
    if (middle->key < first->key) {
        SwapEntries(first, middle);
    }
}

// Moves a hole in the heap down to the bottom, then puts the value in from there (largest key on top).
// @fn 0x005B9950 void(s0,s1,s2,s3:3,s6)
extern "C" void AdjustHeap_005B9950(SortEntry* first, int32_t hole, int32_t count, SortEntry value, word_t compare)
{
    int32_t top = hole;
    int32_t child = 2 * hole + 2;
    for (; child < count; child = 2 * child + 2) {
        if (first[child].key < first[child - 1].key) {
            child--;
        }
        first[hole] = first[child];
        hole = child;
    }
    if (child == count) {  // only one child
        first[hole] = first[count - 1];
        hole = count - 1;
    }
    PushHeap_005B94F0(first, hole, top, value, compare);
}

// @fn 0x005B9A00 void(s0,s1,s2,s3)
extern "C" void Med3Desc_005B9A00(SortEntry* first, SortEntry* middle, SortEntry* last, word_t compare)
{
    if (middle->key > first->key) {
        SwapEntries(first, middle);
    }
    if (last->key > middle->key) {
        SwapEntries(middle, last);
    }
    if (middle->key > first->key) {
        SwapEntries(first, middle);
    }
}

// The same as AdjustHeap with the smallest key on top.
// @fn 0x005B9AA0 void(s0,s1,s2,s3:3,s6)
extern "C" void AdjustHeapDesc_005B9AA0(SortEntry* first, int32_t hole, int32_t count, SortEntry value, word_t compare)
{
    int32_t top = hole;
    int32_t child = 2 * hole + 2;
    for (; child < count; child = 2 * child + 2) {
        if (first[child].key > first[child - 1].key) {
            child--;
        }
        first[hole] = first[child];
        hole = child;
    }
    if (child == count) {  // only one child
        first[hole] = first[count - 1];
        hole = count - 1;
    }
    PushHeapDesc_005B9680(first, hole, top, value, compare);
}

// Moves a good pivot to `middle`: the median of three entries, or of nine in a long range.
// `last` is the last entry itself, not the end.
// @fn 0x005B9C30 void(s0,s1,s2,s3)
extern "C" void Median_005B9C30(SortEntry* first, SortEntry* middle, SortEntry* last, word_t compare)
{
    int32_t count = CountBetween(first, last);
    if (count > 40) {
        int32_t step = (count + 1) / 8;
        Med3_005B98B0(first, first + step, first + 2 * step, compare);
        Med3_005B98B0(middle - step, middle, middle + step, compare);
        Med3_005B98B0(last - 2 * step, last - step, last, compare);
        Med3_005B98B0(first + step, middle, last - step, compare);
    } else {
        Med3_005B98B0(first, middle, last, compare);
    }
}

// @fn 0x005B9D60 void(s0,s1,s2,s3)
extern "C" void MedianDesc_005B9D60(SortEntry* first, SortEntry* middle, SortEntry* last, word_t compare)
{
    int32_t count = CountBetween(first, last);
    if (count > 40) {
        int32_t step = (count + 1) / 8;
        Med3Desc_005B9A00(first, first + step, first + 2 * step, compare);
        Med3Desc_005B9A00(middle - step, middle, middle + step, compare);
        Med3Desc_005B9A00(last - 2 * step, last - step, last, compare);
        Med3Desc_005B9A00(first + step, middle, last - step, compare);
    } else {
        Med3Desc_005B9A00(first, middle, last, compare);
    }
}
