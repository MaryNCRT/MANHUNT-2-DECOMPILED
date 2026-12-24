// Library code that came with the game. DXUT, Microsoft's Direct3D sample framework: listing the
// adapters with everything they can do, finding valid device settings close to the wanted ones,
// and DXGI format names. Also std::vector::insert for the element types of vector_MoveBackward_007D7D30.cpp.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10DeviceCombo_t.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10EnumDeviceInfo_t.h"
#include "mh2/classes/CD3D10EnumOutputInfo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/String_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_FAIL = (HResult)0x80004005;
static const HResult RESULT_OUT_OF_MEMORY = (HResult)0x8007000E;
static const HResult RESULT_INVALID_ARGUMENT = (HResult)0x80070057;
static const HResult DXUTERR_NODIRECT3D = (HResult)0x80040901;

// D3DFORMAT
enum D3D9Format {
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_R5G6B5 = 23,
    D3DFMT_X1R5G5B5 = 24,
    D3DFMT_A2R10G10B10 = 35,
};

// DXGI_FORMAT
enum DxgiFormat {
    DXGI_FORMAT_R16G16B16A16_FLOAT = 10,
    DXGI_FORMAT_R10G10B10A2_UNORM = 24,
    DXGI_FORMAT_R8G8B8A8_UNORM = 28,
    DXGI_FORMAT_R8G8B8A8_UNORM_SRGB = 29,
    DXGI_FORMAT_D32_FLOAT = 40,
};

static const uint32_t D3D10_DRIVER_TYPE_REFERENCE = 1;
static const uint32_t DXGI_USAGE_RENDER_TARGET_OUTPUT = 0x20;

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
    int32_t format;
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
    uint8_t autoCreateDepthStencil;  // bool
    uint8_t padding[3];              // copied with the rest
    uint32_t autoDepthStencilFormat;
};
MH2_SIZE(DXUTD3D10DeviceSettings, 0x5C);

enum DXUTDeviceVersion {
    DXUT_D3D9_DEVICE = 0,
    DXUT_D3D10_DEVICE = 1,
};

struct DXUTDeviceSettings {
    int32_t version;
    union {
        DXUTD3D9DeviceSettings d3d9;
        DXUTD3D10DeviceSettings d3d10;
    };
};
MH2_SIZE(DXUTDeviceSettings, 0x60);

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

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<word_t>, 0xC);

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

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
int32_t imp_MultiByteToWideChar(uint32_t codePage, uint32_t flags, const char* text, int32_t length, wchar16* out,
                                int32_t outSize);
int32_t imp_lstrlenW(const wchar16* text);

// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);
// @abi 0x00617CD5 eax(s0,s1,s2)
int32_t _wcsncmp_00617CD5(const wchar16* a, const wchar16* b, uint32_t count);
// @abi 0x006181D7 eax(s0,s1)
const wchar16* _wcsstr_006181D7(const wchar16* text, const wchar16* wanted);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004AE450 eax(s0,s1,s2)
int32_t StringCchPrintfW_004AE450(wchar16* out, uint32_t size, const wchar16* format, ...);
// @abi 0x004CC900 eax(s0,s1,s2)
int32_t StringCopyWorkerW_004CC900(wchar16* out, uint32_t size, const wchar16* text);

// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x007A6FB0 eax()
void* DXUTGetDXGIFactory_007A6FB0();
// @abi 0x007A6BF0 eax()
word_t DXUTGetHWNDDeviceWindowed_007A6BF0();
// @abi 0x007A6B80 eax()
word_t DXUTGetHWNDDeviceFullScreen_007A6B80();
// @abi 0x00405240 al()
bool DXUTDoesAppSupportD3D9_00405240();
// @abi 0x00405360 al()
bool DXUTDoesAppSupportD3D10_00405360();
// @abi 0x007A7030 al()
bool DXUTIsD3D10Available_007A7030();
// @abi 0x0042CD4C eax(s0:b,s1:b)
CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats);
// @abi 0x004AE6E0 eax(s0:b)
CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force);

// @abi 0x0040F9A0 eax(ecx,s0)
HResult CGrowableArray_t_Add_0040F9A0(GrowableArray<word_t>* self, const word_t* value);
// @abi 0x007A7CF0 eax(ecx,s0)
HResult CGrowableArray_t_Add_007A7CF0(GrowableArray<D3D9DisplayMode>* self, const D3D9DisplayMode* value);
// @abi 0x0040EBA0 eax(ecx,s0)
HResult CGrowableArray_t_SetSizeInternal_0040EBA0(GrowableArray<word_t>* self, int32_t size);
// @abi 0x004B35F2 eax(ecx,s0,s1,s2)
int32_t CGrowableArray_t_IndexOf_004B35F2(const GrowableArray<word_t>* self, const word_t* value, int32_t start,
                                          int32_t count);
// @abi 0x0040E7F0 eax(s0,s1)
int32_t SortModesCallback_0040E7F0(const D3D9DisplayMode* a, const D3D9DisplayMode* b);

// @abi 0x004100D0 void(ecx,s0,s1)
void CD3D10Enumeration_t_EnumerateMultiSampleQualities_004100D0(CD3D10Enumeration_t* self, uint32_t backBufferFormat,
                                                                CD3D10DeviceCombo_t* combo);
// @abi 0x007A8A00 void(ecx)
void CD3D10Enumeration_t_ClearAdapterInfoList_007A8A00(CD3D10Enumeration_t* self);
// @abi 0x0040FFA0 eax(ecx,s0)
HResult CD3D10Enumeration_t_EnumerateDevices_0040FFA0(CD3D10Enumeration_t* self, CD3D10EnumAdapterInfo_t* adapter);
// @abi 0x004118F0 eax(ecx,s0)
HResult CD3D10Enumeration_t_EnumerateOutputs_004118F0(CD3D10Enumeration_t* self, CD3D10EnumAdapterInfo_t* adapter);
// @abi 0x00411460 void(ecx)
void CD3D10EnumAdapterInfo_t_Dtor_00411460(CD3D10EnumAdapterInfo_t* self);
// @abi 0x00414FF0 void(ecx)
void CD3D9Enumeration_t_ClearAdapterInfoList_00414FF0(CD3D9Enumeration_t* self);
// @abi 0x00411CF0 eax(ecx,s0,s1)
HResult CD3D9Enumeration_t_EnumerateDevices_00411CF0(CD3D9Enumeration_t* self, CD3D9EnumAdapterInfo_t* adapter,
                                                     const GrowableArray<word_t>* adapterFormats);
// @abi 0x007A8910 void(ecx)
void CD3D9EnumAdapterInfo_t_Dtor_007A8910(CD3D9EnumAdapterInfo_t* self);

// @abi 0x004127C0 eax(s0,s1,s2)
HResult DXUTGetD3D10AdapterDisplayMode_004127C0(uint32_t adapter, uint32_t output, DxgiMode* mode);
// @abi 0x0040F7C0 eax(s0,s1:7,s8)
HResult DXUTFindValidD3D10Resolution_0040F7C0(const CD3D10DeviceCombo_t* combo, DxgiMode wanted, DxgiMode* found);
// @abi 0x007A93C0 void(s0,s1)
void DXUTConvertDeviceSettings9to10_007A93C0(const DXUTD3D9DeviceSettings* in, DXUTD3D10DeviceSettings* out);
// @abi 0x004147C0 void(s0,s1)
void DXUTConvertDeviceSettings10to9_004147C0(const DXUTD3D10DeviceSettings* in, DXUTD3D9DeviceSettings* out);
// @abi 0x007A8BF0 void(s0,s1,s2)
void DXUTBuildOptimalD3D10DeviceSettings_007A8BF0(DXUTD3D10DeviceSettings* optimal, const DXUTD3D10DeviceSettings* wanted,
                                                  const DXUTMatchOptions* match);
// @abi 0x0040E860 void(s0,s1,s2)
void DXUTBuildOptimalD3D9DeviceSettings_0040E860(DXUTD3D9DeviceSettings* optimal, const DXUTD3D9DeviceSettings* wanted,
                                                 const DXUTMatchOptions* match);
// @abi 0x00413120 eax(s0,s1,s2,s3)
HResult DXUTFindValidD3D10DeviceSettings_00413120(DXUTD3D10DeviceSettings* out, const DXUTD3D10DeviceSettings* wanted,
                                                  const DXUTMatchOptions* match, const DXUTD3D10DeviceSettings* optimal);
// @abi 0x00412900 eax(s0,s1,s2,s3)
HResult DXUTFindValidD3D9DeviceSettings_00412900(DXUTD3D9DeviceSettings* out, const DXUTD3D9DeviceSettings* wanted,
                                                 const DXUTMatchOptions* match, const DXUTD3D9DeviceSettings* optimal);

// @abi 0x004195E0 void()
void vector__Xlen_004195E0();
// @abi 0x00533AB0 eax(s0,s1)
uint16_t* Alloc16_00533AB0(uint32_t count, word_t hint);
// @abi 0x007D7E00 eax(s0,s1,s2)
uint16_t* vector_MoveU16_007D7E00(const uint16_t* first, const uint16_t* last, uint16_t* dest);
// @abi 0x004CC2A0 eax(s0,s1,s2)
uint16_t* vector_FillNU16_004CC2A0(uint16_t* first, uint32_t count, const uint16_t* value);
// @abi 0x004CC0B0 void(s0,s1,s2)
void vector_FillU16_004CC0B0(uint16_t* first, uint16_t* last, const uint16_t* value);
// @abi 0x0042E6B0 eax(s0,s1,s2)
uint16_t* vector_MoveBackwardU16_0042E6B0(const uint16_t* first, const uint16_t* last, uint16_t* destEnd);

// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x004CB710 eax(ecx)
int32_t vector_Size_004CB710(const StdVector<StringEntry>* self);
// @abi 0x00551880 eax(s0,s1)
StringEntry* allocator_KeyFrame_t_allocate_00551880(uint32_t count, const void* hint);
// @abi 0x004756F0 eax(ecx,s0,s1,s2)
StringEntry* vector_UninitializedMove_004756F0(void* allocator, const StringEntry* first, const StringEntry* last,
                                               StringEntry* dest);
// @abi 0x004BE410 eax(ecx,s0,s1,s2)
StringEntry* vector_UninitializedFillNRet_004BE410(void* allocator, StringEntry* dest, uint32_t count,
                                                   const StringEntry* value);
// @abi 0x007D7E40 void(s0,s1)
void vector_DestroyRange_007D7E40(StringEntry* first, StringEntry* last);
// @abi 0x00408370 void(s0,s1,s2)
void vector_Fill_00408370(StringEntry* first, StringEntry* last, const StringEntry* value);
// @abi 0x007D7D30 eax(s0,s1,s2)
void* vector_MoveBackward_007D7D30(StringEntry* first, StringEntry* last, StringEntry* destEnd);
}

// ---- Helpers ----------------------------------------------------------------------------------

// The headers keep the list members as plain words.
template <class T> static inline GrowableArray<T>* ListOf(int32_t (&words)[3])
{
    return (GrowableArray<T>*)words;
}

template <class T> static inline void InitList(GrowableArray<T>* list)
{
    list->data = nullptr;
    list->size = 0;
    list->maxSize = 0;
}

static inline void CheckIndex(int32_t index, int32_t size)
{
    if (index < 0 || index >= size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x58);
    }
}

// CGrowableArray::GetAt; a bad index is reported, then used all the same.
template <class T> static inline T& ElementAt(const GrowableArray<T>* list, int32_t index)
{
    CheckIndex(index, list->size);
    return list->data[index];
}

// CGrowableArray::Add, unless the value is there already.
static void AddUnique(GrowableArray<word_t>* list, int32_t value)
{
    word_t word = (word_t)value;
    if (list->size <= 0 || CGrowableArray_t_IndexOf_004B35F2(list, &word, 0, list->size) == -1) {
        CGrowableArray_t_Add_0040F9A0(list, &word);
    }
}

// StringCchCopyW: copies at most size - 1 characters and ends the string.
static void CopyString(wchar16* out, uint32_t size, const wchar16* text)
{
    while (*text != 0) {
        *out++ = *text++;
        if (--size == 0) {
            out--;  // no room left for the end
            break;
        }
    }
    *out = 0;
}

// StringCchCatW: appends to the string in a buffer of `size` characters.
static void AppendString(wchar16* out, uint32_t size, const wchar16* text)
{
    for (uint32_t length = 0; length < size; length++) {
        if (out[length] == 0) {
            StringCopyWorkerW_004CC900(out + length, size - length, text);
            return;
        }
    }
}

// The number that tells adapters with the same description apart.
static void AppendAdapterNumber(wchar16* description, uint32_t size, int32_t adapterOrdinal)
{
    wchar16 number[100];
    StringCchPrintfW_004AE450(number, 100, u" (#%d)", adapterOrdinal);
    AppendString(description, size, number);
}

static inline int32_t Distance(int32_t a, int32_t b)
{
    int32_t difference = (int32_t)((uint32_t)a - (uint32_t)b);
    return difference < 0 ? (int32_t)(0u - (uint32_t)difference) : difference;
}

// ---- Direct3D 10 enumeration ------------------------------------------------------------------

// Fills the adapter's list of setting combinations: every output, driver type, back buffer format
// the output has a mode for, full screen and windowed, as far as the application accepts them.
// @fn 0x00411A20 eax(ecx,s0,s1)
extern "C" HResult CD3D10Enumeration_t_EnumerateDeviceCombos_00411A20(CD3D10Enumeration_t* self, void* factory,
                                                                      CD3D10EnumAdapterInfo_t* adapter)
{
    (void)factory;
    const int32_t backBufferFormats[] = {DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R16G16B16A16_FLOAT,
                                         DXGI_FORMAT_R10G10B10A2_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB};

    GrowableArray<word_t>* outputs = ListOf<word_t>(adapter->OutputInfoList);
    GrowableArray<word_t>* devices = ListOf<word_t>(adapter->DeviceInfoList);
    for (int32_t i = 0; i < outputs->size; i++) {
        CD3D10EnumOutputInfo_t* output = (CD3D10EnumOutputInfo_t*)ElementAt(outputs, i);
        const GrowableArray<DxgiMode>* modes = ListOf<DxgiMode>(output->DisplayModeList);

        for (int32_t j = 0; j < devices->size; j++) {
            CD3D10EnumDeviceInfo_t* device = (CD3D10EnumDeviceInfo_t*)ElementAt(devices, j);

            for (int32_t format : backBufferFormats) {
                for (int32_t windowed = 0; windowed < 2; windowed++) {
                    if (windowed == 0 && modes->size == 0) {
                        continue;
                    }
                    int32_t modesWithFormat = 0;
                    for (int32_t k = 0; k < modes->size; k++) {
                        if (ElementAt(modes, k).format == format) {
                            modesWithFormat++;
                        }
                    }
                    if (modesWithFormat == 0) {
                        continue;
                    }

                    if (self->IsDeviceAcceptableFunc != nullptr &&
                        !CallStd<bool>(self->IsDeviceAcceptableFunc, adapter->AdapterOrdinal, i, device->DeviceType, format,
                                       windowed != 0, self->IsDeviceAcceptableUserContext)) {
                        continue;
                    }

                    CD3D10DeviceCombo_t* combo = (CD3D10DeviceCombo_t*)Mem_Alloc_00580ED0(sizeof(CD3D10DeviceCombo_t));
                    if (combo == nullptr) {
                        return RESULT_OUT_OF_MEMORY;
                    }
                    GrowableArray<word_t>* sampleCounts = &AT(GrowableArray<word_t>, combo, 0x14);
                    GrowableArray<word_t>* sampleQualities = &AT(GrowableArray<word_t>, combo, 0x20);
                    InitList(sampleCounts);
                    InitList(sampleQualities);
                    AT(int32_t, combo, 0x00) = device->AdapterOrdinal;
                    AT(int32_t, combo, 0x04) = device->DeviceType;
                    combo->BackBufferFormat = format;
                    combo->Windowed = windowed != 0;
                    AT(int32_t, combo, 0x10) = output->Output;
                    AT(CD3D10EnumAdapterInfo_t*, combo, 0x2C) = adapter;
                    AT(CD3D10EnumDeviceInfo_t*, combo, 0x30) = device;
                    AT(CD3D10EnumOutputInfo_t*, combo, 0x34) = output;
                    CD3D10Enumeration_t_EnumerateMultiSampleQualities_004100D0(self, format, combo);

                    if (CGrowableArray_t_Add_0040F9A0(ListOf<word_t>(adapter->DeviceSettingsComboList),
                                                      (const word_t*)&combo) < 0) {
                        CGrowableArray_t_SetSizeInternal_0040EBA0(sampleQualities, 0);
                        CGrowableArray_t_SetSizeInternal_0040EBA0(sampleCounts, 0);
                        Mem_Free_00580EF0(combo);
                    }
                }
            }
        }
    }
    return RESULT_OK;
}

// Whether all adapters have different descriptions.
static bool AreDescriptionsUnique(const GrowableArray<word_t>* adapters)
{
    for (int32_t i = 0; i < adapters->size; i++) {
        const CD3D10EnumAdapterInfo_t* a = (const CD3D10EnumAdapterInfo_t*)ElementAt(adapters, i);
        for (int32_t j = i + 1; j < adapters->size; j++) {
            const CD3D10EnumAdapterInfo_t* b = (const CD3D10EnumAdapterInfo_t*)ElementAt(adapters, j);
            if (_wcsncmp_00617CD5(&AT(const wchar16, a, 0x04), &AT(const wchar16, b, 0x04), 128) == 0) {
                return false;
            }
        }
    }
    return true;
}

// Lists all adapters with their outputs, devices and setting combinations, and gives each a
// description of its own. Adapters without any of these are left out.
// @fn 0x00411F20 eax(ecx,s0,s1)
extern "C" HResult CD3D10Enumeration_t_Enumerate_00411F20(CD3D10Enumeration_t* self, void* isDeviceAcceptable,
                                                          void* userContext)
{
    void* factory = DXUTGetDXGIFactory_007A6FB0();
    if (factory == nullptr) {
        return RESULT_FAIL;
    }
    self->IsDeviceAcceptableUserContext = userContext;
    self->HasEnumerated = true;
    self->IsDeviceAcceptableFunc = isDeviceAcceptable;
    CD3D10Enumeration_t_ClearAdapterInfoList_007A8A00(self);

    GrowableArray<word_t>* adapters = ListOf<word_t>(self->AdapterInfoList);
    for (int32_t i = 0;; i++) {
        void* adapter = nullptr;
        if (CallStd<HResult>(VFUNC(factory, 0x1C), factory, i, &adapter) < 0) {  // EnumAdapters
            break;
        }

        CD3D10EnumAdapterInfo_t* info = (CD3D10EnumAdapterInfo_t*)Mem_Alloc_00580ED0(sizeof(CD3D10EnumAdapterInfo_t));
        if (info == nullptr) {
            if (adapter != nullptr) {
                CallStd<uint32_t>(VFUNC(adapter, 0x08), adapter);  // Release
            }
            return RESULT_OUT_OF_MEMORY;
        }
        InitList(ListOf<word_t>(info->OutputInfoList));
        InitList(ListOf<word_t>(info->DeviceInfoList));
        InitList(ListOf<word_t>(info->DeviceSettingsComboList));
        memset(info, 0, sizeof(*info));
        info->AdapterOrdinal = i;
        CallStd<HResult>(VFUNC(adapter, 0x20), adapter, &AT(uint8_t, info, 0x04));  // GetDesc
        info->Adapter = adapter;

        if (CD3D10Enumeration_t_EnumerateDevices_0040FFA0(self, info) < 0 ||
            CD3D10Enumeration_t_EnumerateOutputs_004118F0(self, info) < 0 ||
            ListOf<word_t>(info->OutputInfoList)->size <= 0 ||
            CD3D10Enumeration_t_EnumerateDeviceCombos_00411A20(self, factory, info) < 0) {
            CD3D10EnumAdapterInfo_t_Dtor_00411460(info);
            Mem_Free_00580EF0(info);
            continue;
        }
        HResult result = CGrowableArray_t_Add_0040F9A0(adapters, (const word_t*)&info);
        if (result < 0) {
            CD3D10EnumAdapterInfo_t_Dtor_00411460(info);
            Mem_Free_00580EF0(info);
            return result;
        }
    }

    bool unique = AreDescriptionsUnique(adapters);
    for (int32_t i = 0; i < adapters->size; i++) {
        CD3D10EnumAdapterInfo_t* info = (CD3D10EnumAdapterInfo_t*)ElementAt(adapters, i);
        wchar16* uniqueDescription = &AT(wchar16, info, 0x128);
        CopyString(uniqueDescription, 100, &AT(const wchar16, info, 0x04));
        if (!unique) {
            AppendAdapterNumber(uniqueDescription, 128, info->AdapterOrdinal);
        }
    }
    return RESULT_OK;
}

// ---- Direct3D 9 enumeration -------------------------------------------------------------------

// Whether all adapters have different descriptions.
static bool AreDescriptionsUnique9(const GrowableArray<word_t>* adapters)
{
    for (int32_t i = 0; i < adapters->size; i++) {
        const CD3D9EnumAdapterInfo_t* a = (const CD3D9EnumAdapterInfo_t*)ElementAt(adapters, i);
        for (int32_t j = i + 1; j < adapters->size; j++) {
            const CD3D9EnumAdapterInfo_t* b = (const CD3D9EnumAdapterInfo_t*)ElementAt(adapters, j);
            if (_stricmp(&AT(const char, a, 0x204), &AT(const char, b, 0x204)) == 0) {
                return false;
            }
        }
    }
    return true;
}

// Lists all adapters with their display modes and devices, and gives each a description of its own.
// @fn 0x004122C0 eax(ecx,s0,s1)
extern "C" HResult CD3D9Enumeration_t_Enumerate_004122C0(CD3D9Enumeration_t* self, void* isDeviceAcceptable,
                                                         void* userContext)
{
    void* d3d9 = DXUTGetD3D9Object_0041E650();
    if (d3d9 == nullptr) {
        d3d9 = DXUTGetD3D9Object_0041E650();
        if (d3d9 == nullptr) {
            return DXUTERR_NODIRECT3D;
        }
    }
    self->IsDeviceAcceptableUserContext = userContext;
    self->HasEnumerated = true;
    self->D3D9 = d3d9;
    self->IsDeviceAcceptableFunc = isDeviceAcceptable;
    CD3D9Enumeration_t_ClearAdapterInfoList_00414FF0(self);

    GrowableArray<word_t> adapterFormats = {nullptr, 0, 0};
    const int32_t allowedFormats[] = {D3DFMT_X8R8G8B8, D3DFMT_X1R5G5B5, D3DFMT_R5G6B5, D3DFMT_A2R10G10B10};
    GrowableArray<word_t>* adapters = ListOf<word_t>(self->AdapterInfoList);

    uint32_t adapterCount = CallStd<uint32_t>(VFUNC(d3d9, 0x10), d3d9);  // GetAdapterCount
    for (uint32_t i = 0; i < adapterCount; i++) {
        CD3D9EnumAdapterInfo_t* info = (CD3D9EnumAdapterInfo_t*)Mem_Alloc_00580ED0(sizeof(CD3D9EnumAdapterInfo_t));
        if (info == nullptr) {
            CGrowableArray_t_SetSizeInternal_0040EBA0(&adapterFormats, 0);
            return RESULT_OUT_OF_MEMORY;
        }
        GrowableArray<D3D9DisplayMode>* modes = ListOf<D3D9DisplayMode>(info->DisplayModeList);
        InitList(modes);
        InitList(ListOf<word_t>(info->DeviceInfoList));
        info->AdapterOrdinal = i;
        // GetAdapterIdentifier
        CallStd<HResult>(VFUNC(d3d9, 0x14), d3d9, i, 0u, &AT(uint8_t, info, 0x04));

        // All modes of the wanted size and refresh rate, and the formats they come in.
        CGrowableArray_t_SetSizeInternal_0040EBA0(&adapterFormats, 0);
        for (int32_t format : allowedFormats) {
            uint32_t modeCount = CallStd<uint32_t>(VFUNC(d3d9, 0x18), d3d9, i, format);  // GetAdapterModeCount
            for (uint32_t m = 0; m < modeCount; m++) {
                D3D9DisplayMode mode;
                CallStd<HResult>(VFUNC(d3d9, 0x1C), d3d9, i, format, m, &mode);  // EnumAdapterModes
                if (mode.width < (uint32_t)self->MinWidth || mode.height < (uint32_t)self->MinHeight ||
                    mode.width > (uint32_t)self->MaxWidth || mode.height > (uint32_t)self->MaxHeight ||
                    mode.refreshRate < (uint32_t)self->RefreshMin || mode.refreshRate > (uint32_t)self->RefreshMax) {
                    continue;
                }
                CGrowableArray_t_Add_007A7CF0(modes, &mode);
                AddUnique(&adapterFormats, mode.format);
            }
        }

        // The desktop's format counts too, for windows.
        D3D9DisplayMode desktop;
        CallStd<HResult>(VFUNC(d3d9, 0x20), d3d9, i, &desktop);  // GetAdapterDisplayMode
        AddUnique(&adapterFormats, desktop.format);

        qsort(modes->data, modes->size, sizeof(D3D9DisplayMode),
              (int (*)(const void*, const void*))SortModesCallback_0040E7F0);

        if (CD3D9Enumeration_t_EnumerateDevices_00411CF0(self, info, &adapterFormats) < 0 ||
            ListOf<word_t>(info->DeviceInfoList)->size <= 0) {
            CD3D9EnumAdapterInfo_t_Dtor_007A8910(info);
            Mem_Free_00580EF0(info);
            continue;
        }
        HResult result = CGrowableArray_t_Add_0040F9A0(adapters, (const word_t*)&info);
        if (result < 0) {
            CGrowableArray_t_SetSizeInternal_0040EBA0(&adapterFormats, 0);
            return result;  // info is never freed
        }
    }

    bool unique = AreDescriptionsUnique9(adapters);
    for (int32_t i = 0; i < adapters->size; i++) {
        CD3D9EnumAdapterInfo_t* info = (CD3D9EnumAdapterInfo_t*)ElementAt(adapters, i);
        wchar16* uniqueDescription = &AT(wchar16, info, 0x450);
        imp_MultiByteToWideChar(0, 0, &AT(const char, info, 0x204), -1, uniqueDescription, 100);
        uniqueDescription[100] = 0;
        if (!unique) {
            AppendAdapterNumber(uniqueDescription, 256, info->AdapterOrdinal);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(&adapterFormats, 0);
    return RESULT_OK;
}

// ---- Choosing device settings -----------------------------------------------------------------

// Makes complete Direct3D 10 settings from a combination the device supports: each setting is the
// wanted one, the closest valid one or a default, as the match options say.
// @fn 0x00412C80 void(s0,s1,s2,s3)
extern "C" void DXUTBuildValidD3D10DeviceSettings_00412C80(DXUTD3D10DeviceSettings* out, const CD3D10DeviceCombo_t* combo,
                                                           const DXUTD3D10DeviceSettings* wanted,
                                                           const DXUTMatchOptions* match)
{
    DxgiMode desktop;
    DXUTGetD3D10AdapterDisplayMode_004127C0(AT(const uint32_t, combo, 0x00), AT(const uint32_t, combo, 0x10), &desktop);

    // Resolution. The other fields of the mode stay unset here, as in the original.
    DxgiMode best;
    if (match->resolution == DXUTMT_PRESERVE_INPUT) {
        best.width = wanted->buffer.width;
        best.height = wanted->buffer.height;
    } else {
        if (match->resolution == DXUTMT_CLOSEST_TO_INPUT && wanted != nullptr) {
            best.width = wanted->buffer.width;
            best.height = wanted->buffer.height;
        } else if (combo->Windowed != 0) {
            best.width = 640;
            best.height = 480;
        } else {
            best.width = desktop.width;
            best.height = desktop.height;
        }
        DXUTFindValidD3D10Resolution_0040F7C0(combo, best, &best);
    }

    // Number of back buffers
    uint32_t bufferCount;
    if (match->backBufferCount == DXUTMT_PRESERVE_INPUT) {
        bufferCount = wanted->bufferCount;
    } else if (match->backBufferCount == DXUTMT_IGNORE_INPUT) {
        bufferCount = 2;
    } else {
        bufferCount = wanted->bufferCount;
        if (bufferCount > 3) {
            bufferCount = 3;
        } else if (bufferCount < 1) {
            bufferCount = 1;
        }
    }

    // Multisampling, only possible with the "discard" swap effect
    int32_t sampleCount = 1;
    uint32_t sampleQuality = 0;
    if (wanted == nullptr || wanted->swapEffect == 0) {
        if (match->multiSample == DXUTMT_PRESERVE_INPUT) {
            sampleCount = (int32_t)wanted->sampleCount;
            sampleQuality = wanted->sampleQuality;
        } else if (match->multiSample == DXUTMT_CLOSEST_TO_INPUT) {
            const GrowableArray<word_t>* counts = &AT(const GrowableArray<word_t>, combo, 0x14);
            const GrowableArray<word_t>* qualities = &AT(const GrowableArray<word_t>, combo, 0x20);
            for (int32_t i = 0; i < counts->size; i++) {
                int32_t count = (int32_t)ElementAt(counts, i);
                uint32_t qualityLevels = (uint32_t)ElementAt(qualities, i);
                int32_t wantedCount = (int32_t)wanted->sampleCount;
                if (Distance(count, wantedCount) < Distance(sampleCount, wantedCount)) {
                    sampleCount = count;
                    sampleQuality = qualityLevels - 1;
                    if (sampleQuality >= wanted->sampleQuality) {
                        sampleQuality = wanted->sampleQuality;
                    }
                }
            }
        }
    }

    // Swap effect: 0 (discard) or 1 (sequential) unless it is to be kept as it is
    uint32_t swapEffect = 0;
    if (match->swapEffect == DXUTMT_PRESERVE_INPUT) {
        swapEffect = wanted->swapEffect;
    } else if (match->swapEffect != DXUTMT_IGNORE_INPUT) {
        swapEffect = wanted->swapEffect;
        if (swapEffect != 0 && swapEffect != 1) {
            swapEffect = 0;
        }
    }

    // Depth buffer
    uint8_t autoCreateDepthStencil;
    uint32_t depthStencilFormat;
    if (match->depthFormat == DXUTMT_IGNORE_INPUT && match->stencilFormat == DXUTMT_IGNORE_INPUT) {
        autoCreateDepthStencil = 1;
        depthStencilFormat = DXGI_FORMAT_D32_FLOAT;
    } else {
        autoCreateDepthStencil = wanted->autoCreateDepthStencil;
        depthStencilFormat = wanted->autoDepthStencilFormat;
    }

    // Refresh rate: that of the mode with the right size that comes closest to the wish
    if (combo->Windowed != 0) {
        best.refreshNumerator = 60;
        best.refreshDenominator = 1;
    } else if (match->refreshRate == DXUTMT_PRESERVE_INPUT) {
        best.refreshNumerator = wanted->buffer.refreshNumerator;
        best.refreshDenominator = wanted->buffer.refreshDenominator;
    } else {
        uint32_t wishNumerator = desktop.refreshNumerator;
        uint32_t wishDenominator = desktop.refreshDenominator;
        if (match->refreshRate == DXUTMT_CLOSEST_TO_INPUT) {
            wishNumerator = wanted->buffer.refreshNumerator;
            wishDenominator = wanted->buffer.refreshDenominator;
        }

        const GrowableArray<DxgiMode>* modes =
            ListOf<DxgiMode>(AT(CD3D10EnumOutputInfo_t* const, combo, 0x34)->DisplayModeList);
        float bestDifference = 100000.0f;
        best.refreshNumerator = 60;
        best.refreshDenominator = 1;
        for (int32_t i = 0; i < modes->size; i++) {
            DxgiMode mode = ElementAt(modes, i);
            if (mode.height != best.height || mode.width != best.width) {
                continue;
            }
            float difference = (float)((double)mode.refreshNumerator / (double)mode.refreshDenominator -
                                       (double)wishNumerator / (double)wishDenominator);
            difference = (float)fabs(difference);
            if (bestDifference > difference) {
                bestDifference = difference;
                best.refreshNumerator = mode.refreshNumerator;
                best.refreshDenominator = mode.refreshDenominator;
                if (difference < 0.1f) {
                    break;
                }
            }
        }
    }

    // Vertical sync, off by default for the reference device
    uint32_t syncInterval;
    if (match->presentInterval == DXUTMT_IGNORE_INPUT) {
        syncInterval = AT(const uint32_t, combo, 0x04) != D3D10_DRIVER_TYPE_REFERENCE;
    } else {
        syncInterval = wanted->syncInterval;
    }

    memset(out, 0, sizeof(*out));
    out->adapterOrdinal = AT(const uint32_t, combo, 0x00);
    out->output = AT(const int32_t, combo, 0x10);
    out->buffer.width = best.width;
    out->buffer.height = best.height;
    out->driverType = AT(const uint32_t, combo, 0x04);
    out->buffer.format = combo->BackBufferFormat;
    out->bufferUsage = wanted->bufferUsage | DXGI_USAGE_RENDER_TARGET_OUTPUT;
    out->bufferCount = bufferCount;
    out->sampleCount = (uint32_t)sampleCount;
    out->sampleQuality = sampleQuality;
    out->swapEffect = swapEffect;
    out->outputWindow = (uint32_t)(combo->Windowed != 0 ? DXUTGetHWNDDeviceWindowed_007A6BF0()
                                                        : DXUTGetHWNDDeviceFullScreen_007A6B80());
    out->windowed = combo->Windowed;
    out->buffer.refreshNumerator = best.refreshNumerator;
    out->syncInterval = syncInterval;
    out->buffer.refreshDenominator = best.refreshDenominator;
    out->swapChainFlags = 0;
    out->autoCreateDepthStencil = autoCreateDepthStencil;
    out->autoDepthStencilFormat = depthStencilFormat;
    out->createFlags = wanted->createFlags;
}

// Finds settings the machine supports that are as close to the wanted ones as the match options
// ask. Tries Direct3D 10 first, unless 9 is wanted, then Direct3D 9.
// @fn 0x007A8DE0 eax(s0,s1,s2)
extern "C" HResult DXUTFindValidDeviceSettings_007A8DE0(DXUTDeviceSettings* out, const DXUTDeviceSettings* in,
                                                        const DXUTMatchOptions* match)
{
    HResult result = RESULT_OK;
    if (out == nullptr) {
        return RESULT_INVALID_ARGUMENT;
    }
    DXUTMatchOptions ignoreAll;
    if (match == nullptr) {
        memset(&ignoreAll, 0, sizeof(ignoreAll));
        match = &ignoreAll;
    }

    bool supportsD3D9 = DXUTDoesAppSupportD3D9_00405240();
    bool supportsD3D10 = DXUTDoesAppSupportD3D10_00405360();
    if (!supportsD3D9 && !supportsD3D10) {
        supportsD3D9 = true;
        supportsD3D10 = true;
    }

    bool only10 = match->apiVersion == DXUTMT_PRESERVE_INPUT && in != nullptr && in->version == DXUT_D3D10_DEVICE;
    bool only9 = match->apiVersion == DXUTMT_PRESERVE_INPUT && in != nullptr && in->version == DXUT_D3D9_DEVICE;
    bool prefer9 = match->apiVersion != DXUTMT_IGNORE_INPUT && in != nullptr && in->version == DXUT_D3D9_DEVICE;

    // The tests above allow for missing input; this copy and the rest do not.
    DXUTDeviceSettings valid = *in;
    DXUTDeviceSettings optimal;
    bool found = false;

    if (supportsD3D10 && !prefer9 && !only9) {
        if (DXUTIsD3D10Available_007A7030()) {
            DXUTGetD3D10Enumeration_0042CD4C(false, false);
            DXUTD3D10DeviceSettings wanted;
            memset(&wanted, 0, sizeof(wanted));
            if (in->version == DXUT_D3D9_DEVICE) {
                DXUTConvertDeviceSettings9to10_007A93C0(&in->d3d9, &wanted);
            } else {
                wanted = in->d3d10;
            }
            optimal.version = DXUT_D3D10_DEVICE;
            DXUTBuildOptimalD3D10DeviceSettings_007A8BF0(&optimal.d3d10, &wanted, match);
            valid.version = DXUT_D3D10_DEVICE;
            result = DXUTFindValidD3D10DeviceSettings_00413120(&valid.d3d10, &wanted, match, &optimal.d3d10);
            found = result >= 0;
        } else {
            // 0x80040902, "no compatible devices", if nothing but Direct3D 10 will do
            result = DXUTERR_NODIRECT3D + (only10 ? 1 : 0);
        }
    }

    if (supportsD3D9 && !found) {
        if (only10) {
            return result;
        }
        DXUTGetD3D9Enumeration_004AE6E0(false);
        DXUTD3D9DeviceSettings wanted;
        memset(&wanted, 0, sizeof(wanted));
        if (in->version == DXUT_D3D10_DEVICE) {
            DXUTConvertDeviceSettings10to9_004147C0(&in->d3d10, &wanted);
        } else {
            wanted = in->d3d9;
        }
        optimal.version = DXUT_D3D9_DEVICE;
        DXUTBuildOptimalD3D9DeviceSettings_0040E860(&optimal.d3d9, &wanted, match);
        valid.version = DXUT_D3D9_DEVICE;
        result = DXUTFindValidD3D9DeviceSettings_00412900(&valid.d3d9, &wanted, match, &optimal.d3d9);
        found = result >= 0;
    }

    if (!found) {
        return result;
    }
    *out = valid;
    return RESULT_OK;
}

// ---- Format names -----------------------------------------------------------------------------

// The name of a DXGI_FORMAT, with or without "DXGI_FORMAT_" in front.
// @fn 0x00413A10 eax(s0,s1:b)
extern "C" const wchar16* DXUTDXGIFormatToString_00413A10(uint32_t format, bool withPrefix)
{
    const wchar16* name;
    switch (format) {
    case 1: name = u"DXGI_FORMAT_R32G32B32A32_TYPELESS"; break;
    case 2: name = u"DXGI_FORMAT_R32G32B32A32_FLOAT"; break;
    case 3: name = u"DXGI_FORMAT_R32G32B32A32_UINT"; break;
    case 4: name = u"DXGI_FORMAT_R32G32B32A32_SINT"; break;
    case 5: name = u"DXGI_FORMAT_R32G32B32_TYPELESS"; break;
    case 6: name = u"DXGI_FORMAT_R32G32B32_FLOAT"; break;
    case 7: name = u"DXGI_FORMAT_R32G32B32_UINT"; break;
    case 8: name = u"DXGI_FORMAT_R32G32B32_SINT"; break;
    case 9: name = u"DXGI_FORMAT_R16G16B16A16_TYPELESS"; break;
    case 10: name = u"DXGI_FORMAT_R16G16B16A16_FLOAT"; break;
    case 11: name = u"DXGI_FORMAT_R16G16B16A16_UNORM"; break;
    case 12: name = u"DXGI_FORMAT_R16G16B16A16_UINT"; break;
    case 13: name = u"DXGI_FORMAT_R16G16B16A16_SNORM"; break;
    case 14: name = u"DXGI_FORMAT_R16G16B16A16_SINT"; break;
    case 15: name = u"DXGI_FORMAT_R32G32_TYPELESS"; break;
    case 16: name = u"DXGI_FORMAT_R32G32_FLOAT"; break;
    case 17: name = u"DXGI_FORMAT_R32G32_UINT"; break;
    case 18: name = u"DXGI_FORMAT_R32G32_SINT"; break;
    case 19: name = u"DXGI_FORMAT_R32G8X24_TYPELESS"; break;
    case 20: name = u"DXGI_FORMAT_D32_FLOAT_S8X24_UINT"; break;
    case 21: name = u"DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS"; break;
    case 22: name = u"DXGI_FORMAT_X32_TYPELESS_G8X24_UINT"; break;
    case 23: name = u"DXGI_FORMAT_R10G10B10A2_TYPELESS"; break;
    case 24: name = u"DXGI_FORMAT_R10G10B10A2_UNORM"; break;
    case 25: name = u"DXGI_FORMAT_R10G10B10A2_UINT"; break;
    case 26: name = u"DXGI_FORMAT_R11G11B10_FLOAT"; break;
    case 27: name = u"DXGI_FORMAT_R8G8B8A8_TYPELESS"; break;
    case 28: name = u"DXGI_FORMAT_R8G8B8A8_UNORM"; break;
    case 29: name = u"DXGI_FORMAT_R8G8B8A8_UNORM_SRGB"; break;
    case 30: name = u"DXGI_FORMAT_R8G8B8A8_UINT"; break;
    case 31: name = u"DXGI_FORMAT_R8G8B8A8_SNORM"; break;
    case 32: name = u"DXGI_FORMAT_R8G8B8A8_SINT"; break;
    case 33: name = u"DXGI_FORMAT_R16G16_TYPELESS"; break;
    case 34: name = u"DXGI_FORMAT_R16G16_FLOAT"; break;
    case 35: name = u"DXGI_FORMAT_R16G16_UNORM"; break;
    case 36: name = u"DXGI_FORMAT_R16G16_UINT"; break;
    case 37: name = u"DXGI_FORMAT_R16G16_SNORM"; break;
    case 38: name = u"DXGI_FORMAT_R16G16_SINT"; break;
    case 39: name = u"DXGI_FORMAT_R32_TYPELESS"; break;
    case 40: name = u"DXGI_FORMAT_D32_FLOAT"; break;
    case 41: name = u"DXGI_FORMAT_R32_FLOAT"; break;
    case 42: name = u"DXGI_FORMAT_R32_UINT"; break;
    case 43: name = u"DXGI_FORMAT_R32_SINT"; break;
    case 44: name = u"DXGI_FORMAT_R24G8_TYPELESS"; break;
    case 45: name = u"DXGI_FORMAT_D24_UNORM_S8_UINT"; break;
    case 46: name = u"DXGI_FORMAT_R24_UNORM_X8_TYPELESS"; break;
    case 47: name = u"DXGI_FORMAT_X24_TYPELESS_G8_UINT"; break;
    case 48: name = u"DXGI_FORMAT_R8G8_TYPELESS"; break;
    case 49: name = u"DXGI_FORMAT_R8G8_UNORM"; break;
    case 50: name = u"DXGI_FORMAT_R8G8_UINT"; break;
    case 51: name = u"DXGI_FORMAT_R8G8_SNORM"; break;
    case 52: name = u"DXGI_FORMAT_R8G8_SINT"; break;
    case 53: name = u"DXGI_FORMAT_R16_TYPELESS"; break;
    case 54: name = u"DXGI_FORMAT_R16_FLOAT"; break;
    case 55: name = u"DXGI_FORMAT_D16_UNORM"; break;
    case 56: name = u"DXGI_FORMAT_R16_UNORM"; break;
    case 57: name = u"DXGI_FORMAT_R16_UINT"; break;
    case 58: name = u"DXGI_FORMAT_R16_SNORM"; break;
    case 59: name = u"DXGI_FORMAT_R16_SINT"; break;
    case 60: name = u"DXGI_FORMAT_R8_TYPELESS"; break;
    case 61: name = u"DXGI_FORMAT_R8_UNORM"; break;
    case 62: name = u"DXGI_FORMAT_R8_UINT"; break;
    case 63: name = u"DXGI_FORMAT_R8_SNORM"; break;
    case 64: name = u"DXGI_FORMAT_R8_SINT"; break;
    case 65: name = u"DXGI_FORMAT_A8_UNORM"; break;
    case 66: name = u"DXGI_FORMAT_R1_UNORM"; break;
    case 67: name = u"DXGI_FORMAT_R9G9B9E5_SHAREDEXP"; break;
    case 68: name = u"DXGI_FORMAT_R8G8_B8G8_UNORM"; break;
    case 69: name = u"DXGI_FORMAT_G8R8_G8B8_UNORM"; break;
    case 70: name = u"DXGI_FORMAT_BC1_TYPELESS"; break;
    case 71: name = u"DXGI_FORMAT_BC1_UNORM"; break;
    case 72: name = u"DXGI_FORMAT_BC1_UNORM_SRGB"; break;
    case 73: name = u"DXGI_FORMAT_BC2_TYPELESS"; break;
    case 74: name = u"DXGI_FORMAT_BC2_UNORM"; break;
    case 75: name = u"DXGI_FORMAT_BC2_UNORM_SRGB"; break;
    case 76: name = u"DXGI_FORMAT_BC3_TYPELESS"; break;
    case 77: name = u"DXGI_FORMAT_BC3_UNORM"; break;
    case 78: name = u"DXGI_FORMAT_BC3_UNORM_SRGB"; break;
    case 79: name = u"DXGI_FORMAT_BC4_TYPELESS"; break;
    case 80: name = u"DXGI_FORMAT_BC4_UNORM"; break;
    case 81: name = u"DXGI_FORMAT_BC4_SNORM"; break;
    case 82: name = u"DXGI_FORMAT_BC5_TYPELESS"; break;
    case 83: name = u"DXGI_FORMAT_BC5_UNORM"; break;
    case 84: name = u"DXGI_FORMAT_BC5_SNORM"; break;
    case 85: name = u"DXGI_FORMAT_B5G6R5_UNORM"; break;
    case 86: name = u"DXGI_FORMAT_B5G5R5A1_UNORM"; break;
    case 87: name = u"DXGI_FORMAT_B8G8R8A8_UNORM"; break;
    default: name = u"Unknown format"; break;
    }
    if (withPrefix || _wcsstr_006181D7(name, u"DXGI_FORMAT_") == nullptr) {
        return name;
    }
    return name + imp_lstrlenW(u"DXGI_FORMAT_");
}

// ---- std::vector::insert ----------------------------------------------------------------------
// The original's exception frames, which only undo a half-done insert, are not written out.

// Number of whole elements between two addresses.
template <class T> static inline uint32_t CountBetween(const T* first, const T* last)
{
    return (uint32_t)(((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(T));
}

template <class T> static inline uint32_t SizeOf(const StdVector<T>* self)
{
    return self->first == nullptr ? 0 : CountBetween(self->first, self->last);
}

template <class T> static inline uint32_t CapacityOf(const StdVector<T>* self)
{
    return self->first == nullptr ? 0 : CountBetween(self->first, self->end);
}

// Half as much storage again, or 0 if that is more than a vector can hold.
static inline uint32_t GrownCapacity(uint32_t capacity, uint32_t maxSize)
{
    return maxSize - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
}

// Inserts count copies of a 16-bit value.
// @fn 0x004CC3C0 void(ecx,s0:2,s2,s3)
extern "C" void vector_InsertNU16_004CC3C0(StdVector<uint16_t>* self, VectorIterator<uint16_t> where, uint32_t count,
                                           const uint16_t* value)
{
    const uint32_t maxSize = 0x7FFFFFFF;
    uint16_t copy = *value;  // the value may be in the vector itself
    uint16_t* position = where.position;
    uint32_t capacity = CapacityOf(self);
    if (count == 0) {
        return;
    }
    if (maxSize - SizeOf(self) < count) {
        vector__Xlen_004195E0();
    }

    if (capacity < SizeOf(self) + count) {
        capacity = GrownCapacity(capacity, maxSize);
        if (capacity < SizeOf(self) + count) {
            capacity = SizeOf(self) + count;
        }
        uint16_t* storage = Alloc16_00533AB0(capacity, 0);
        uint16_t* end = vector_MoveU16_007D7E00(self->first, position, storage);
        end = vector_FillNU16_004CC2A0(end, count, &copy);
        vector_MoveU16_007D7E00(position, self->last, end);

        uint32_t newSize = count + SizeOf(self);
        if (self->first != nullptr) {
            Mem_Free_00580EF0(self->first);
        }
        self->end = storage + capacity;
        self->last = storage + newSize;
        self->first = storage;
        return;
    }

    uint16_t* oldLast = self->last;
    if (CountBetween(position, oldLast) < count) {
        // The new elements reach past the old end.
        vector_MoveU16_007D7E00(position, oldLast, position + count);
        vector_FillNU16_004CC2A0(self->last, count - CountBetween(position, self->last), &copy);
        self->last += count;
        vector_FillU16_004CC0B0(position, self->last - count, &copy);
    } else {
        uint16_t* tail = oldLast - count;
        self->last = vector_MoveU16_007D7E00(tail, oldLast, oldLast);
        vector_MoveBackwardU16_0042E6B0(position, tail, oldLast);
        vector_FillU16_004CC0B0(position, position + count, &copy);
    }
}

// Inserts count copies of an entry with a string.
// @fn 0x004CC600 void(ecx,s0:2,s2,s3)
extern "C" void vector_InsertN_004CC600(StdVector<StringEntry>* self, VectorIterator<StringEntry> where, uint32_t count,
                                        const StringEntry* value)
{
    const uint32_t maxSize = 0x0CCCCCCC;
    StringEntry copy;  // the value may be in the vector itself
    String_t_String_t_005FDE20(&copy.text, &value->text);
    copy.words[0] = value->words[0];
    copy.words[1] = value->words[1];
    copy.words[2] = value->words[2];

    StringEntry* position = where.position;
    uint32_t capacity = CapacityOf(self);
    if (count != 0) {
        if (maxSize - SizeOf(self) < count) {
            vector__Xlen_004195E0();
        }

        if (capacity < SizeOf(self) + count) {
            capacity = GrownCapacity(capacity, maxSize);
            if (capacity < SizeOf(self) + count) {
                capacity = (uint32_t)vector_Size_004CB710(self) + count;
            }
            StringEntry* storage = allocator_KeyFrame_t_allocate_00551880(capacity, nullptr);
            StringEntry* end = vector_UninitializedMove_004756F0(self, self->first, position, storage);
            end = vector_UninitializedFillNRet_004BE410(self, end, count, &copy);
            vector_UninitializedMove_004756F0(self, position, self->last, end);

            uint32_t newSize = count + SizeOf(self);
            if (self->first != nullptr) {
                vector_DestroyRange_007D7E40(self->first, self->last);
                Mem_Free_00580EF0(self->first);
            }
            self->end = storage + capacity;
            self->last = storage + newSize;
            self->first = storage;
        } else {
            StringEntry* oldLast = self->last;
            if (CountBetween(position, oldLast) < count) {
                // The new entries reach past the old end.
                vector_UninitializedMove_004756F0(self, position, oldLast, position + count);
                vector_UninitializedFillNRet_004BE410(self, self->last, count - CountBetween(position, self->last), &copy);
                self->last += count;
                vector_Fill_00408370(position, self->last - count, &copy);
            } else {
                StringEntry* tail = oldLast - count;
                self->last = vector_UninitializedMove_004756F0(self, tail, oldLast, oldLast);
                vector_MoveBackward_007D7D30(position, tail, oldLast);
                vector_Fill_00408370(position, position + count, &copy);
            }
        }
    }
    String_t_Dtor_005FDB40(&copy.text);
}
