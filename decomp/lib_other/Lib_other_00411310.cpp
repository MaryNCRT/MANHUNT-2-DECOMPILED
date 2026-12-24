// Library code that came with the game: parts of DXUT, Microsoft's Direct3D sample framework
// (device enumeration, its timer, late-bound system functions, format conversion), helpers the
// compiler emits for arrays of objects, and pieces of std::vector for two element types.
//
// DXUT's lists empty themselves twice in the destructors: once in the destructor's own code and
// once as the list member is destroyed.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10EnumOutputInfo_t.h"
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
static const HResult RESULT_FAIL = (HResult)0x80004005;
static const HResult RESULT_OUT_OF_MEMORY = (HResult)0x8007000E;
static const HResult RESULT_INVALID_ARGUMENT = (HResult)0x80070057;

// DXUT's CGrowableArray of pointers.
template <class T> struct PointerList {
    T** data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(PointerList<void>, 0xC);

// D3DFORMAT
enum D3D9Format {
    D3DFMT_UNKNOWN = 0,
    D3DFMT_R8G8B8 = 20,
    D3DFMT_A8R8G8B8 = 21,
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_R5G6B5 = 23,
    D3DFMT_X1R5G5B5 = 24,
    D3DFMT_A1R5G5B5 = 25,
    D3DFMT_A4R4G4B4 = 26,
    D3DFMT_R3G3B2 = 27,
    D3DFMT_A8 = 28,
    D3DFMT_A8R3G3B2 = 29,
    D3DFMT_X4R4G4B4 = 30,
    D3DFMT_A2B10G10R10 = 31,
    D3DFMT_A8B8G8R8 = 32,
    D3DFMT_X8B8G8R8 = 33,
    D3DFMT_G16R16 = 34,
    D3DFMT_A2R10G10B10 = 35,
    D3DFMT_A16B16G16R16 = 36,
    D3DFMT_R16F = 111,
    D3DFMT_G16R16F = 112,
    D3DFMT_A16B16G16R16F = 113,
    D3DFMT_R32F = 114,
    D3DFMT_G32R32F = 115,
    D3DFMT_A32B32G32R32F = 116,
};

// DXGI_FORMAT
enum DxgiFormat {
    DXGI_UNKNOWN = 0,
    DXGI_R32G32B32A32_FLOAT = 2,
    DXGI_R16G16B16A16_FLOAT = 10,
    DXGI_R16G16B16A16_UNORM = 11,
    DXGI_R32G32_FLOAT = 16,
    DXGI_R10G10B10A2_UNORM = 24,
    DXGI_R8G8B8A8_UNORM = 28,
    DXGI_R16G16_FLOAT = 34,
    DXGI_R16G16_UNORM = 35,
    DXGI_R32_FLOAT = 41,
    DXGI_R16_FLOAT = 54,
    DXGI_A8_UNORM = 65,
    DXGI_B5G6R5_UNORM = 85,
    DXGI_B5G5R5A1_UNORM = 86,
    DXGI_B8G8R8A8_UNORM = 87,
};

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

// DXGI_OUTPUT_DESC
struct DxgiOutputDesc {
    wchar16 deviceName[32];
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
    int32_t attachedToDesktop;
    int32_t rotation;
    void* monitor;
};
MH2_SIZE(DxgiOutputDesc, 0x5C);

// Element of the 0x14-byte vector: a string and three plain words.
struct StringEntry {
    String_t text;
    uint32_t words[3];
};
MH2_SIZE(StringEntry, 0x14);

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void _wassert_00616F0C(const wchar16* expression, const wchar16* file, uint32_t line);
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);
int32_t _isdigit_l_006182EA(int32_t c, void* locale);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void LipsyncEntry_t_CopyConstruct_007D78A0(StringEntry* dest, const StringEntry* source);

// CGrowableArray::SetSizeInternal for elements of 4, 8, 16 and 28 bytes; size 0 frees the storage.
HResult CGrowableArray_t_SetSizeInternal_0040EBA0(void* self, int32_t size);
HResult CGrowableArray_t_SetSizeInternal_0040ED40(void* self, int32_t size);
HResult CGrowableArray_t_SetSizeInternal_0040EC70(void* self, int32_t size);
HResult CGrowableArray_t_SetSizeInternal_0040EE10(void* self, int32_t size);

void CD3D10EnumAdapterInfo_t_Dtor_00411460(CD3D10EnumAdapterInfo_t* self);
CD3D9Enumeration_t* CD3D9Enumeration_t_CD3D9Enumeration_t_007A8850(void* self);
CD3D10Enumeration_t* CD3D10Enumeration_t_CD3D10Enumeration_t_004112C0(void* self);
HResult CD3D9Enumeration_t_Enumerate_004122C0(CD3D9Enumeration_t* self, void* isDeviceAcceptable, void* userContext);
HResult CD3D10Enumeration_t_Enumerate_00411F20(CD3D10Enumeration_t* self, void* isDeviceAcceptable, void* userContext);
CD3D10EnumOutputInfo_t* CD3D10Enumeration_t_GetOutputInfo_007A7C40(CD3D10Enumeration_t* self, uint32_t adapter,
                                                                  uint32_t output);
void DXUTGetCallbackD3D9DeviceAcceptable_00404A40(void** isDeviceAcceptable, void** userContext);
void DXUTGetCallbackD3D10DeviceAcceptable_00404AD0(void** isDeviceAcceptable, void** userContext);
void ShutdownD3D10Enumeration_004126E0();
void ShutdownD3D9Enumeration_00412710();
bool DXUT_EnsureD3D10APIs_00413FC0();

int32_t imp_QueryPerformanceFrequency(int64_t* frequency);
int32_t imp_QueryPerformanceCounter(int64_t* counter);
void* imp_LoadLibraryW(const wchar16* name);
void* imp_GetModuleHandleW(const wchar16* name);
void* imp_GetProcAddress(void* module, const char* name);
uint32_t imp_ExpandEnvironmentStringsW(const wchar16* source, wchar16* dest, uint32_t size);
uint32_t imp_GetFileAttributesW(const wchar16* path);
intptr_t imp_ShellExecuteW(void* window, const wchar16* operation, const wchar16* file, const wchar16* parameters,
                           const wchar16* directory, int32_t show);

extern CD3D9Enumeration_t* g_D3D9Enumeration_006DDBD0;
extern CD3D10Enumeration_t* g_D3D10Enumeration_006DDBD4;
extern uint32_t g_D3D10EnumerationOnce_006DDBD8;  // bit 0: created
extern uint32_t g_D3D9EnumerationOnce_006DDBDC;   // bit 0: created

extern void* g_ModuleD3D9_006DDBE0;
extern void* g_Direct3DCreate9_006DDBE4;
extern void* g_D3DPERF_BeginEvent_006DDBE8;
extern void* g_D3DPERF_EndEvent_006DDBEC;
extern void* g_D3DPERF_SetMarker_006DDBF0;
extern void* g_D3DPERF_SetRegion_006DDBF4;
extern void* g_D3DPERF_QueryRepeatFrame_006DDBF8;
extern void* g_D3DPERF_SetOptions_006DDBFC;
extern void* g_D3DPERF_GetStatus_006DDC00;
extern void* g_CreateDXGIFactory_006DDC08;
extern void* g_D3D10CreateDevice_006DDC14;
extern void* g_MonitorFromWindow_006DDC40;
extern bool g_MonitorFromWindowLookedUp_006DDC44;
extern void* g_MonitorFromRect_006DDC48;
extern bool g_MonitorFromRectLookedUp_006DDC4C;
extern void* g_XInputEnable_006DDC50;

extern CDXUTTimer_t g_GlobalTimer_006DDC58;
extern uint32_t g_GlobalTimerOnce_006DDC80;  // bit 0: constructed

extern const uint16_t* g_CharTypes_006DCA68;  // C library: class bits of each character
extern int32_t g_LocaleChanged_0079E800;      // C library: not the "C" locale any more
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00616F0C void(s0,s1,s2)
// @abi 0x006185D6 eax(s0,s1,s2,s3)
// @abi 0x006182EA eax(s0,s1)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x007D78A0 void(s0,s1)
// @abi 0x0040EBA0 eax(ecx,s0)
// @abi 0x0040ED40 eax(ecx,s0)
// @abi 0x0040EC70 eax(ecx,s0)
// @abi 0x0040EE10 eax(ecx,s0)
// @abi 0x00411460 void(ecx)
// @abi 0x007A8850 eax(ecx)
// @abi 0x004112C0 eax(ecx)
// @abi 0x004122C0 eax(ecx,s0,s1)
// @abi 0x00411F20 eax(ecx,s0,s1)
// @abi 0x007A7C40 eax(ecx,s0,s1)
// @abi 0x00404A40 void(s0,s1)
// @abi 0x00404AD0 void(s0,s1)
// @abi 0x004126E0 void()
// @abi 0x00412710 void()
// @abi 0x00413FC0 al()

// ---- Device enumeration -----------------------------------------------------------------------

// CGrowableArray::GetAt. A bad index is reported, then used all the same.
template <class T> static T* GetAt(const PointerList<T>* list, int32_t index)
{
    if (index < 0 || index >= list->size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x58);
    }
    return list->data[index];
}

// Destructor: releases the output and frees the list of display modes.
// @fn 0x00411310 void(ecx)
extern "C" void CD3D10EnumOutputInfo_t_Dtor_00411310(CD3D10EnumOutputInfo_t* self)
{
    if (self->DXGIOutput != nullptr) {
        CallStd<uint32_t>(VFUNC(self->DXGIOutput, 0x8), self->DXGIOutput);  // Release
        self->DXGIOutput = nullptr;
    }
    CGrowableArray_t_SetSizeInternal_0040EE10(self->DisplayModeList, 0);
    CGrowableArray_t_SetSizeInternal_0040EE10(self->DisplayModeList, 0);
}

// Creates the Direct3D 9 enumeration object if there is none yet.
// @fn 0x00411340 eax()
extern "C" HResult DXUTCreateD3D9Enumeration_00411340()
{
    if (g_D3D9Enumeration_006DDBD0 == nullptr) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CD3D9Enumeration_t));
        g_D3D9Enumeration_006DDBD0 = memory != nullptr ? CD3D9Enumeration_t_CD3D9Enumeration_t_007A8850(memory) : nullptr;
        if (g_D3D9Enumeration_006DDBD0 == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
    }
    return RESULT_OK;
}

// Destructor: deletes the device's setting combinations, each with its five lists.
// @fn 0x00411380 void(ecx)
extern "C" void CD3D9EnumDeviceInfo_t_Dtor_00411380(CD3D9EnumDeviceInfo_t* self)
{
    PointerList<CD3D9DeviceCombo_t>* combos = (PointerList<CD3D9DeviceCombo_t>*)self->DeviceSettingsComboList;
    for (int32_t i = 0; i < combos->size; i++) {
        CD3D9DeviceCombo_t* combo = GetAt(combos, i);
        if (combo != nullptr) {
            CGrowableArray_t_SetSizeInternal_0040ED40(&AT(uint8_t, combo, 0x44), 0);  // depth/multisample conflicts
            CGrowableArray_t_SetSizeInternal_0040EBA0(&AT(uint8_t, combo, 0x38), 0);  // present intervals
            CGrowableArray_t_SetSizeInternal_0040EBA0(&AT(uint8_t, combo, 0x2C), 0);  // multisample qualities
            CGrowableArray_t_SetSizeInternal_0040EBA0(combo->MultiSampleTypeList, 0);
            CGrowableArray_t_SetSizeInternal_0040EBA0(combo->DepthStencilFormatList, 0);
            Mem_Free_00580EF0(combo);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(combos, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(combos, 0);
}

// Creates the Direct3D 10 enumeration object if there is none yet.
// @fn 0x0040D9D0 eax()
extern "C" HResult DXUTCreateD3D10Enumeration_0040D9D0()
{
    if (g_D3D10Enumeration_006DDBD4 == nullptr) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CD3D10Enumeration_t));
        g_D3D10Enumeration_006DDBD4 = memory != nullptr ? CD3D10Enumeration_t_CD3D10Enumeration_t_004112C0(memory) : nullptr;
        if (g_D3D10Enumeration_006DDBD4 == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
    }
    return RESULT_OK;
}

// Destructor: deletes the adapter's devices and frees its lists.
// @fn 0x007A8910 void(ecx)
extern "C" void CD3D9EnumAdapterInfo_t_Dtor_007A8910(CD3D9EnumAdapterInfo_t* self)
{
    PointerList<CD3D9EnumDeviceInfo_t>* devices = (PointerList<CD3D9EnumDeviceInfo_t>*)self->DeviceInfoList;
    for (int32_t i = 0; i < devices->size; i++) {
        CD3D9EnumDeviceInfo_t* device = GetAt(devices, i);
        if (device != nullptr) {
            CD3D9EnumDeviceInfo_t_Dtor_00411380(device);
            Mem_Free_00580EF0(device);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(devices, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(devices, 0);
    CGrowableArray_t_SetSizeInternal_0040EC70(&AT(uint8_t, self, 0x650), 0);  // display modes
}

// Deletes all adapters found so far.
// @fn 0x007A8A00 void(ecx)
extern "C" void CD3D10Enumeration_t_ClearAdapterInfoList_007A8A00(CD3D10Enumeration_t* self)
{
    PointerList<CD3D10EnumAdapterInfo_t>* adapters = (PointerList<CD3D10EnumAdapterInfo_t>*)self->AdapterInfoList;
    for (int32_t i = 0; i < adapters->size; i++) {
        CD3D10EnumAdapterInfo_t* adapter = GetAt(adapters, i);
        if (adapter != nullptr) {
            CD3D10EnumAdapterInfo_t_Dtor_00411460(adapter);
            Mem_Free_00580EF0(adapter);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(adapters, 0);
}

// Deletes all adapters found so far.
// @fn 0x00414FF0 void(ecx)
extern "C" void CD3D9Enumeration_t_ClearAdapterInfoList_00414FF0(CD3D9Enumeration_t* self)
{
    PointerList<CD3D9EnumAdapterInfo_t>* adapters = (PointerList<CD3D9EnumAdapterInfo_t>*)self->AdapterInfoList;
    for (int32_t i = 0; i < adapters->size; i++) {
        CD3D9EnumAdapterInfo_t* adapter = GetAt(adapters, i);
        if (adapter != nullptr) {
            CD3D9EnumAdapterInfo_t_Dtor_007A8910(adapter);
            Mem_Free_00580EF0(adapter);
        }
    }
    CGrowableArray_t_SetSizeInternal_0040EBA0(adapters, 0);
}

// Destructor.
// @fn 0x0046A410 void(ecx)
extern "C" void CD3D10Enumeration_t_Dtor_0046A410(CD3D10Enumeration_t* self)
{
    CD3D10Enumeration_t_ClearAdapterInfoList_007A8A00(self);
    CGrowableArray_t_SetSizeInternal_0040EBA0(self->AdapterInfoList, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(self->DepthStencilPossibleList, 0);
}

// Chooses whether every adapter format is listed, and enumerates again if asked to.
// The new enumeration always runs on the global object, not on self.
// @fn 0x007A8AC0 void(ecx,s0:b,s1:b)
extern "C" void CD3D10Enumeration_t_SetEnumerateAllAdapterFormats_007A8AC0(CD3D10Enumeration_t* self, bool all,
                                                                           bool enumerateNow)
{
    self->EnumerateAllAdapterFormats = all;
    if (enumerateNow) {
        void* isDeviceAcceptable;
        void* userContext;
        DXUTGetCallbackD3D10DeviceAcceptable_00404AD0(&isDeviceAcceptable, &userContext);
        CD3D10Enumeration_t_Enumerate_00411F20(g_D3D10Enumeration_006DDBD4, isDeviceAcceptable, userContext);
    }
}

// Destructor.
// @fn 0x007A8B70 void(ecx)
extern "C" void CD3D9Enumeration_t_Dtor_007A8B70(CD3D9Enumeration_t* self)
{
    CD3D9Enumeration_t_ClearAdapterInfoList_00414FF0(self);
    CGrowableArray_t_SetSizeInternal_0040EBA0(self->AdapterInfoList, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(self->PresentIntervalList, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(self->MultiSampleTypeList, 0);
    CGrowableArray_t_SetSizeInternal_0040EBA0(self->DepthStencilPossibleList, 0);
}

// The Direct3D 10 enumeration, created on first use and filled if it is empty or force is set.
// @fn 0x0042CD4C eax(s0:b,s1:b)
extern "C" CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats)
{
    if ((g_D3D10EnumerationOnce_006DDBD8 & 1) == 0) {
        g_D3D10EnumerationOnce_006DDBD8 |= 1;
        DXUTCreateD3D10Enumeration_0040D9D0();
        atexit(ShutdownD3D10Enumeration_004126E0);
    }
    if (!g_D3D10Enumeration_006DDBD4->HasEnumerated || force) {
        CD3D10Enumeration_t_SetEnumerateAllAdapterFormats_007A8AC0(g_D3D10Enumeration_006DDBD4, enumerateAllAdapterFormats,
                                                                  false);
        void* isDeviceAcceptable;
        void* userContext;
        DXUTGetCallbackD3D10DeviceAcceptable_00404AD0(&isDeviceAcceptable, &userContext);
        CD3D10Enumeration_t_Enumerate_00411F20(g_D3D10Enumeration_006DDBD4, isDeviceAcceptable, userContext);
    }
    return g_D3D10Enumeration_006DDBD4;
}

// The desktop's display mode on an output: its size with 60 Hz and a standard format.
// If the output is unknown, mode keeps what the caller put there.
// @fn 0x004127C0 eax(s0,s1,s2)
extern "C" HResult DXUTGetD3D10AdapterDisplayMode_004127C0(uint32_t adapter, uint32_t output, DxgiMode* mode)
{
    if (mode == nullptr) {
        return RESULT_INVALID_ARGUMENT;
    }
    CD3D10Enumeration_t* enumeration = DXUTGetD3D10Enumeration_0042CD4C(false, false);
    CD3D10EnumOutputInfo_t* info = CD3D10Enumeration_t_GetOutputInfo_007A7C40(enumeration, adapter, output);
    if (info != nullptr) {
        mode->width = 640;
        mode->height = 480;
        mode->refreshNumerator = 60;
        mode->refreshDenominator = 1;
        mode->format = DXGI_R8G8B8A8_UNORM;
        mode->scaling = 0;
        mode->scanlineOrdering = 0;
        DxgiOutputDesc desc;
        CallStd<HResult>(VFUNC(info->DXGIOutput, 0x1C), info->DXGIOutput, &desc);  // GetDesc
        mode->width = desc.right - desc.left;
        mode->height = desc.bottom - desc.top;
    }
    if (mode->format == DXGI_B8G8R8A8_UNORM) {
        mode->format = DXGI_R8G8B8A8_UNORM;
    }
    return RESULT_OK;
}

// The Direct3D 9 enumeration, created on first use and filled if it is empty or force is set.
// @fn 0x004AE6E0 eax(s0:b)
extern "C" CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force)
{
    if ((g_D3D9EnumerationOnce_006DDBDC & 1) == 0) {
        g_D3D9EnumerationOnce_006DDBDC |= 1;
        DXUTCreateD3D9Enumeration_00411340();
        atexit(ShutdownD3D9Enumeration_00412710);
    }
    if (!g_D3D9Enumeration_006DDBD0->HasEnumerated || force) {
        void* isDeviceAcceptable;
        void* userContext;
        DXUTGetCallbackD3D9DeviceAcceptable_00404A40(&isDeviceAcceptable, &userContext);
        CD3D9Enumeration_t_Enumerate_004122C0(g_D3D9Enumeration_006DDBD0, isDeviceAcceptable, userContext);
    }
    return g_D3D9Enumeration_006DDBD0;
}

// ---- Timer ------------------------------------------------------------------------------------

// The timer's 64-bit tick counts are declared as pairs of words in the class header.
static int64_t& Ticks(int32_t (&words)[2])
{
    return *(int64_t*)words;
}

// Constructor: a stopped timer.
// @fn 0x007A91F0 eax(ecx)
extern "C" CDXUTTimer_t* CDXUTTimer_t_CDXUTTimer_t_007A91F0(CDXUTTimer_t* self)
{
    Ticks(self->QPFTicksPerSec) = 0;
    Ticks(self->StopTime) = 0;
    Ticks(self->LastElapsedTime) = 0;
    Ticks(self->BaseTime) = 0;
    self->TimerStopped = true;
    int64_t frequency;
    imp_QueryPerformanceFrequency(&frequency);
    Ticks(self->QPFTicksPerSec) = frequency;
    return self;
}

// Starts the timer; the time it stood still does not count.
// @fn 0x00454090 void(ecx)
extern "C" void CDXUTTimer_t_Start_00454090(CDXUTTimer_t* self)
{
    int64_t now;
    imp_QueryPerformanceCounter(&now);
    if (self->TimerStopped) {
        Ticks(self->BaseTime) += now - Ticks(self->StopTime);
    }
    Ticks(self->StopTime) = 0;
    Ticks(self->LastElapsedTime) = now;
    self->TimerStopped = false;
}

// Stops the timer if it is running.
// @fn 0x00449820 void(ecx)
extern "C" void CDXUTTimer_t_Stop_00449820(CDXUTTimer_t* self)
{
    if (!self->TimerStopped) {
        int64_t now;
        imp_QueryPerformanceCounter(&now);
        Ticks(self->StopTime) = now;
        Ticks(self->LastElapsedTime) = now;
        self->TimerStopped = true;
    }
}

// The time the timer was stopped at, or the current time if it runs.
// @fn 0x004A4C90 eax(ecx,s0)
extern "C" int64_t* CDXUTTimer_t_GetAdjustedCurrentTime_004A4C90(CDXUTTimer_t* self, int64_t* time)
{
    int64_t stopTime = Ticks(self->StopTime);
    if (stopTime != 0) {
        *time = stopTime;
    } else {
        imp_QueryPerformanceCounter(time);
    }
    return time;
}

// ---- System functions looked up at run time -----------------------------------------------------

// Loads d3d9.dll and looks up its functions, once. Returns whether the library is there.
// @fn 0x00413EF0 al()
extern "C" bool DXUT_EnsureD3D9APIs_00413EF0()
{
    if (g_ModuleD3D9_006DDBE0 != nullptr) {
        return true;
    }
    g_ModuleD3D9_006DDBE0 = imp_LoadLibraryW(u"d3d9.dll");
    if (g_ModuleD3D9_006DDBE0 != nullptr) {
        g_Direct3DCreate9_006DDBE4 = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "Direct3DCreate9");
        g_D3DPERF_BeginEvent_006DDBE8 = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_BeginEvent");
        g_D3DPERF_EndEvent_006DDBEC = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_EndEvent");
        g_D3DPERF_SetMarker_006DDBF0 = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_SetMarker");
        g_D3DPERF_SetRegion_006DDBF4 = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_SetRegion");
        g_D3DPERF_QueryRepeatFrame_006DDBF8 = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_QueryRepeatFrame");
        g_D3DPERF_SetOptions_006DDBFC = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_SetOptions");
        g_D3DPERF_GetStatus_006DDC00 = imp_GetProcAddress(g_ModuleD3D9_006DDBE0, "D3DPERF_GetStatus");
    }
    return g_ModuleD3D9_006DDBE0 != nullptr;
}

// Direct3DCreate9, or null without Direct3D 9.
// @fn 0x004140F0 eax(s0)
extern "C" void* DXUT_Dynamic_Direct3DCreate9_004140F0(uint32_t sdkVersion)
{
    if (DXUT_EnsureD3D9APIs_00413EF0() && g_Direct3DCreate9_006DDBE4 != nullptr) {
        return CallStd<void*>(g_Direct3DCreate9_006DDBE4, sdkVersion);
    }
    return nullptr;
}

// CreateDXGIFactory, or an error without Direct3D 10.
// @fn 0x00414110 eax(s0,s1)
extern "C" HResult DXUT_Dynamic_CreateDXGIFactory_00414110(const void* interfaceId, void** factory)
{
    if (DXUT_EnsureD3D10APIs_00413FC0() && g_CreateDXGIFactory_006DDC08 != nullptr) {
        return CallStd<HResult>(g_CreateDXGIFactory_006DDC08, interfaceId, factory);
    }
    return RESULT_FAIL;
}

// D3D10CreateDevice without a software rasterizer, or an error without Direct3D 10.
// The flags come third here but are the system function's fourth argument.
// @fn 0x00414130 eax(s0,s1,s2,s3,s4,s5)
extern "C" HResult DXUT_Dynamic_D3D10CreateDevice_00414130(void* adapter, int32_t driverType, uint32_t flags, word_t unused,
                                                           uint32_t sdkVersion, void** device)
{
    if (DXUT_EnsureD3D10APIs_00413FC0() && g_D3D10CreateDevice_006DDC14 != nullptr) {
        void* software = nullptr;
        return CallStd<HResult>(g_D3D10CreateDevice_006DDC14, adapter, driverType, software, flags, sdkVersion, device);
    }
    return RESULT_FAIL;
}

// What Windows headers return as the primary monitor where the monitor functions are missing.
static void* const PRIMARY_MONITOR = (void*)(uintptr_t)0x12340042;

// MonitorFromWindow, or the primary monitor on systems without it.
// @fn 0x004142A0 eax(s0,s1)
extern "C" void* DXUTMonitorFromWindow_004142A0(void* window, uint32_t flags)
{
    if (!g_MonitorFromWindowLookedUp_006DDC44) {
        g_MonitorFromWindowLookedUp_006DDC44 = true;
        void* user32 = imp_GetModuleHandleW(u"USER32");
        if (user32 != nullptr) {
            g_MonitorFromWindow_006DDC40 = imp_GetProcAddress(user32, "MonitorFromWindow");
        }
    }
    if (g_MonitorFromWindow_006DDC40 != nullptr) {
        return CallStd<void*>(g_MonitorFromWindow_006DDC40, window, flags);
    }
    return PRIMARY_MONITOR;
}

// MonitorFromRect, or the primary monitor on systems without it.
// @fn 0x004142F0 eax(s0,s1)
extern "C" void* DXUTMonitorFromRect_004142F0(const void* rect, uint32_t flags)
{
    if (!g_MonitorFromRectLookedUp_006DDC4C) {
        g_MonitorFromRectLookedUp_006DDC4C = true;
        void* user32 = imp_GetModuleHandleW(u"USER32");
        if (user32 != nullptr) {
            g_MonitorFromRect_006DDC48 = imp_GetProcAddress(user32, "MonitorFromRect");
        }
    }
    if (g_MonitorFromRect_006DDC48 != nullptr) {
        return CallStd<void*>(g_MonitorFromRect_006DDC48, rect, flags);
    }
    return PRIMARY_MONITOR;
}

// ---- Formats ----------------------------------------------------------------------------------

// The Direct3D 10 format closest to a Direct3D 9 one.
// @fn 0x00414340 eax(s0)
extern "C" uint32_t ConvertFormatD3D9ToDXGI_00414340(uint32_t format)
{
    switch (format) {
    case D3DFMT_R8G8B8:
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_A4R4G4B4:
    case D3DFMT_R3G3B2:
    case D3DFMT_A8R3G3B2:
    case D3DFMT_X4R4G4B4:
        return DXGI_R8G8B8A8_UNORM;
    case D3DFMT_R5G6B5:
        return DXGI_B5G6R5_UNORM;
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
        return DXGI_B5G5R5A1_UNORM;
    case D3DFMT_A8:
        return DXGI_A8_UNORM;
    case D3DFMT_A2B10G10R10:
    case D3DFMT_A2R10G10B10:
        return DXGI_R10G10B10A2_UNORM;
    case D3DFMT_A8B8G8R8:
    case D3DFMT_X8B8G8R8:
        return DXGI_B8G8R8A8_UNORM;
    case D3DFMT_G16R16:
        return DXGI_R16G16_UNORM;
    case D3DFMT_A16B16G16R16:
        return DXGI_R16G16B16A16_UNORM;
    case D3DFMT_R16F:
        return DXGI_R16_FLOAT;
    case D3DFMT_G16R16F:
        return DXGI_R16G16_FLOAT;
    case D3DFMT_A16B16G16R16F:
        return DXGI_R16G16B16A16_FLOAT;
    case D3DFMT_R32F:
        return DXGI_R32_FLOAT;
    case D3DFMT_G32R32F:
        return DXGI_R32G32_FLOAT;
    case D3DFMT_A32B32G32R32F:
        return DXGI_R32G32B32A32_FLOAT;
    default:
        return DXGI_UNKNOWN;
    }
}

// The Direct3D 9 format for a Direct3D 10 one.
// @fn 0x00414490 eax(s0)
extern "C" uint32_t ConvertFormatDXGIToD3D9_00414490(uint32_t format)
{
    switch (format) {
    case DXGI_R8G8B8A8_UNORM:
        return D3DFMT_A8R8G8B8;
    case DXGI_B5G6R5_UNORM:
        return D3DFMT_R5G6B5;
    case DXGI_B5G5R5A1_UNORM:
        return D3DFMT_A1R5G5B5;
    case DXGI_A8_UNORM:
        return D3DFMT_A8;
    case DXGI_R10G10B10A2_UNORM:
        return D3DFMT_A2B10G10R10;
    case DXGI_B8G8R8A8_UNORM:
        return D3DFMT_A8B8G8R8;
    case DXGI_R16G16_UNORM:
        return D3DFMT_G16R16;
    case DXGI_R16G16B16A16_UNORM:
        return D3DFMT_A16B16G16R16;
    case DXGI_R16_FLOAT:
        return D3DFMT_R16F;
    case DXGI_R16G16_FLOAT:
        return D3DFMT_G16R16F;
    case DXGI_R16G16B16A16_FLOAT:
        return D3DFMT_A16B16G16R16F;
    case DXGI_R32_FLOAT:
        return D3DFMT_R32F;
    case DXGI_R32G32_FLOAT:
        return D3DFMT_G32R32F;
    case DXGI_R32G32B32A32_FLOAT:
        return D3DFMT_A32B32G32R32F;
    default:
        return D3DFMT_UNKNOWN;
    }
}

// ---- More system functions ----------------------------------------------------------------------

// Starts Windows Media Center again. Returns whether that worked.
// @fn 0x007A9250 al()
extern "C" bool DXUTReLaunchMediaCenter_007A9250()
{
    wchar16 path[260];
    if (imp_ExpandEnvironmentStringsW(u"%SystemRoot%\\ehome\\ehshell.exe", path, 260) == 0) {
        return false;
    }
    if (imp_GetFileAttributesW(path) == 0xFFFFFFFFu) {
        return false;
    }
    return imp_ShellExecuteW(nullptr, u"open", path, nullptr, nullptr, 1) > 32;
}

// Turns controller input and vibration on or off, if XInput is installed.
// @fn 0x00414650 void(s0:b)
extern "C" void DXUTEnableXInput_00414650(bool enable)
{
    if (g_XInputEnable_006DDC50 == nullptr) {
        void* xinput = imp_LoadLibraryW(u"xinput1_3.dll");
        if (xinput != nullptr) {
            g_XInputEnable_006DDC50 = imp_GetProcAddress(xinput, "XInputEnable");
        }
    }
    if (g_XInputEnable_006DDC50 != nullptr) {
        CallStd<void>(g_XInputEnable_006DDC50, (int32_t)enable);
    }
}

// Restarts the timer's clock from now (or from the time it was stopped at).
// @fn 0x007A9370 void(ecx)
extern "C" void CDXUTTimer_t_Reset_007A9370(CDXUTTimer_t* self)
{
    int64_t now;
    CDXUTTimer_t_GetAdjustedCurrentTime_004A4C90(self, &now);
    Ticks(self->BaseTime) = now;
    Ticks(self->LastElapsedTime) = now;
    Ticks(self->StopTime) = 0;
    self->TimerStopped = false;
}

// ---- Compiler helpers and C library ---------------------------------------------------------------

// Constructs the elements of an array, first to last.
// @fn 0x004149D0 void(s0,s1,s2,s3)
extern "C" void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor)
{
    uint8_t* element = (uint8_t*)array;
    for (; count > 0; count--) {
        CallThis<void>(constructor, element);
        element += stride;
    }
}

// Destroys the elements of an array, last to first.
// @fn 0x00414A10 void(s0,s1,s2,s3)
extern "C" void VectorDestructorIterator_00414A10(void* array, uint32_t stride, int32_t count, void* destructor)
{
    uint8_t* element = (uint8_t*)array + stride * (uint32_t)count;
    for (; count > 0; count--) {
        element -= stride;
        CallThis<void>(destructor, element);
    }
}

// isdigit of the C library.
// @fn 0x00416726 eax(s0)
extern "C" int32_t isdigit_00416726(int32_t c)
{
    const int32_t DIGIT = 4;
    if (g_LocaleChanged_0079E800 != 0) {
        return _isdigit_l_006182EA(c, nullptr);
    }
    return g_CharTypes_006DCA68[c] & DIGIT;
}

// DXUT's timer, constructed on first use.
// @fn 0x00416D1C eax()
extern "C" CDXUTTimer_t* DXUTGetGlobalTimer_00416D1C()
{
    if ((g_GlobalTimerOnce_006DDC80 & 1) == 0) {
        g_GlobalTimerOnce_006DDC80 |= 1;
        CDXUTTimer_t_CDXUTTimer_t_007A91F0(&g_GlobalTimer_006DDC58);
    }
    return &g_GlobalTimer_006DDC58;
}

// Whether both of the object's pointers are set and the first one's count is above zero.
// The class is not known; nothing in the game calls this directly.
struct TwoPointerObject {
    word_t unk_0[2];
    void* counted;
    void* other;
};
MH2_OFFSET(TwoPointerObject, counted, 0x8);

// @fn 0x0041E0D3 eax(ecx)
extern "C" int32_t HasPositiveCount_0041E0D3(const TwoPointerObject* self)
{
    if (self->counted == nullptr || self->other == nullptr) {
        return 0;
    }
    return AT(int32_t, self->counted, 0x88) > 0;
}

// ---- std::vector of 0x14-byte entries that start with a string ------------------------------------

// Number of whole entries between two addresses.
static int32_t CountBetween(const StringEntry* first, const StringEntry* last)
{
    return (int32_t)((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(StringEntry);
}

static void AssignEntry(StringEntry* dest, const StringEntry* source)
{
    String_t_AssignString_005FDD40(&dest->text, &source->text);
    dest->words[0] = source->words[0];
    dest->words[1] = source->words[1];
    dest->words[2] = source->words[2];
}

// Number of entries.
// @fn 0x004CB710 eax(ecx)
extern "C" int32_t vector_Size_004CB710(const StdVector<StringEntry>* self)
{
    if (self->first == nullptr) {
        return 0;
    }
    return CountBetween(self->first, self->last);
}

// Copies a range to the storage that ends at destEnd, last entry first; returns the start of the copy.
// @fn 0x007D7040 eax(s0,s1,s2,s3,s4:b,s5:b)
extern "C" StringEntry* vector_CopyBackward_007D7040(const StringEntry* first, const StringEntry* last, StringEntry* destEnd,
                                                     StringEntry* unused, uint8_t tag1, uint8_t tag2)
{
    while (last != first) {
        last--;
        destEnd--;
        AssignEntry(destEnd, last);
    }
    return destEnd;
}

// Assigns one value to every entry of a range.
// @fn 0x00408370 void(s0,s1,s2)
extern "C" void vector_Fill_00408370(StringEntry* first, StringEntry* last, const StringEntry* value)
{
    for (; first != last; first++) {
        AssignEntry(first, value);
    }
}

// Passes the range on with two empty tag objects; works out the start of the copy itself.
// @fn 0x004CC020 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" void* vector_CopyBackwardDispatch_004CC020(StringEntry* first, StringEntry* last, StringEntry* destEnd,
                                                    StringEntry* destEndAgain, StringEntry* destEndThird, uint8_t tag)
{
    vector_CopyBackward_007D7040(first, last, destEnd, destEnd, 0, 0);
    return destEnd - CountBetween(first, last);
}

// Copy-constructs a range in raw storage; returns the end of the copy. The original's exception
// frame only destroys the finished copies if one throws; that part is not written out.
// @fn 0x007D7CA0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" StringEntry* vector_UninitializedCopy_007D7CA0(const StringEntry* first, const StringEntry* last,
                                                          StringEntry* dest, void* allocator, StringEntry* destAgain,
                                                          uint8_t tag)
{
    for (; first != last; first++) {
        LipsyncEntry_t_CopyConstruct_007D78A0(dest, first);
        dest++;
    }
    return dest;
}

// ---- std::vector of 16-bit values ------------------------------------------------------------

// Fills a range with one value.
// @fn 0x004CC0B0 void(s0,s1,s2)
extern "C" void vector_FillU16_004CC0B0(uint16_t* first, uint16_t* last, const uint16_t* value)
{
    for (; first != last; first++) {
        *first = *value;
    }
}

// Copies a range, which may overlap, to the storage that ends at destEnd; returns the start of the copy.
// @fn 0x0042E6B0 eax(s0,s1,s2)
extern "C" uint16_t* vector_MoveBackwardU16_0042E6B0(const uint16_t* first, const uint16_t* last, uint16_t* destEnd)
{
    int32_t count = (int32_t)((const uint8_t*)last - (const uint8_t*)first) >> 1;
    uint16_t* dest = destEnd - count;
    if (count > 0) {
        uint32_t size = (uint32_t)count * 2;
        _memmove_s_006185D6(dest, size, first, size);
    }
    return dest;
}
