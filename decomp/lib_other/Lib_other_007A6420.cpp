// DXUT, Microsoft's Direct3D sample framework: locked getters of its state, the state singleton,
// small device settings and command line helpers, and the strsafe string functions it uses.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/classes/DXUTState_t.h"

typedef uint16_t wchar16;

const int32_t kOk = 0;
const int32_t kErrorInvalidArg = (int32_t)0x80070057;          // E_INVALIDARG
const int32_t kErrorOutOfMemory = (int32_t)0x8007000E;         // E_OUTOFMEMORY
const int32_t kErrorInsufficientBuffer = (int32_t)0x8007007A;  // STRSAFE_E_INSUFFICIENT_BUFFER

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
};
MH2_OFFSET(DXUTD3D9DeviceSettings, windowed, 0x30);

// The Direct3D 10 half, with its DXGI_SWAP_CHAIN_DESC.
struct DXUTD3D10DeviceSettings {
    uint32_t adapterOrdinal;
    int32_t output;
    uint32_t driverType;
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
};
MH2_OFFSET(DXUTD3D10DeviceSettings, windowed, 0x3C);

struct DXUTDeviceSettings {
    int32_t version;  // 0 = Direct3D 9, else Direct3D 10
    union {
        DXUTD3D9DeviceSettings d3d9;
        DXUTD3D10DeviceSettings d3d10;
    };
};

struct DXUTTimer {
    void* callback;
    void* userContext;
    float timeoutInSecs;
    float countdown;
    uint32_t enabled;  // a bool; the padding is copied with it
    uint32_t id;
};
MH2_SIZE(DXUTTimer, 0x18);

struct DXUTTimerArray {  // CGrowableArray<DXUTTimer>
    DXUTTimer* data;
    int32_t size;
    int32_t maxSize;
};

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION
extern DXUTState_t* g_DxutState_006DDBB8;
extern uint32_t g_DxutStateInitFlags_006DDBC0;    // bit 0: GetDXUTState has run once
extern int32_t g_PerfFrequencyRead_006DDBBC;
extern int64_t g_PerfFrequency_00685008;

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
int32_t imp_QueryPerformanceFrequency(int64_t* frequency);
int32_t imp_QueryPerformanceCounter(int64_t* counter);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00401210 void(ecx)
void DXUTState_t_DXUTState_t_00401210(DXUTState_t* self);
// @abi 0x00403E90 void()
void ShutdownDxut_00403E90();
// @abi 0x00616CA4 eax(s0,s1,s2)
int32_t wcsnicmp_00616CA4(const wchar16* a, const wchar16* b, uint32_t count);
// @abi 0x00616ED5 eax(s0,s1,s2,s3)
int32_t vsnwprintf_00616ED5(wchar16* out, uint32_t count, const wchar16* format, __builtin_va_list args);
// @abi 0x00616F0C void(s0,s1,s2)
void _wassert_00616F0C(const char16_t* expression, const char16_t* file, uint32_t line);

DXUTState_t* GetDXUTState_0043189B();
}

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

static int32_t WideLength(const wchar16* text)
{
    const wchar16* end = text;
    while (*end != 0) {
        end++;
    }
    return (int32_t)(end - text);
}

// ---- Locked getters of the state --------------------------------------------------------------

// @fn 0x007A6420 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10DeviceDestroyedFunc_007A6420(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10DeviceDestroyedFunc;
}

// @fn 0x00464030 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10FrameRenderFunc_00464030(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10FrameRenderFunc;
}

// The user contexts are the values handed back to the callbacks above.

// @fn 0x004692F0 eax(ecx)
extern "C" void* DXUTState_t_GetModifyDeviceSettingsFuncUserContext_004692F0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->ModifyDeviceSettingsFuncUserContext;
}

// @fn 0x007A6480 eax(ecx)
extern "C" void* DXUTState_t_GetFrameMoveFuncUserContext_007A6480(DXUTState_t* self)
{
    DXUTLock lock;
    return self->FrameMoveFuncUserContext;
}

// @fn 0x007A64F0 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9DeviceResetFuncUserContext_007A64F0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9DeviceResetFuncUserContext;
}

// @fn 0x007A6550 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9DeviceLostFuncUserContext_007A6550(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9DeviceLostFuncUserContext;
}

// @fn 0x004A3660 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9DeviceDestroyedFuncUserContext_004A3660(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9DeviceDestroyedFuncUserContext;
}

// @fn 0x007A65A0 eax(ecx)
extern "C" void* DXUTState_t_GetD3D9FrameRenderFuncUserContext_007A65A0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D9FrameRenderFuncUserContext;
}

// @fn 0x0043AC20 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10DeviceDestroyedFuncUserContext_0043AC20(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10DeviceDestroyedFuncUserContext;
}

// @fn 0x004A4D00 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10SwapChainResizedFuncUserContext_004A4D00(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10SwapChainResizedFuncUserContext;
}

// @fn 0x007A6600 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10SwapChainReleasingFuncUserContext_007A6600(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10SwapChainReleasingFuncUserContext;
}

// @fn 0x007A6660 eax(ecx)
extern "C" void* DXUTState_t_GetD3D10FrameRenderFuncUserContext_007A6660(DXUTState_t* self)
{
    DXUTLock lock;
    return self->D3D10FrameRenderFuncUserContext;
}

// The text buffer itself, not a copy.
// @fn 0x007A66C0 eax(ecx)
extern "C" wchar16* DXUTState_t_GetStaticFrameStats_007A66C0(DXUTState_t* self)
{
    DXUTLock lock;
    return self->StaticFrameStats;
}

// The text buffer itself, not a copy.
// @fn 0x004B0280 eax(ecx)
extern "C" wchar16* DXUTState_t_GetWindowTitle_004B0280(DXUTState_t* self)
{
    DXUTLock lock;
    return self->WindowTitle;
}

// ---- Device settings --------------------------------------------------------------------------

// @fn 0x004034B0 al(s0)
extern "C" bool DXUTIsD3D9Settings_004034B0(const DXUTDeviceSettings* settings)
{
    return settings != nullptr && settings->version == 0;
}

// @fn 0x00434A40 eax(s0)
extern "C" uint32_t DXUTGetBackBufferWidthFromDS_00434A40(const DXUTDeviceSettings* settings)
{
    if (DXUTIsD3D9Settings_004034B0(settings)) {
        return settings->d3d9.backBufferWidth;
    }
    return settings->d3d10.bufferWidth;
}

// @fn 0x0041F380 eax(s0)
extern "C" uint32_t DXUTGetBackBufferHeightFromDS_0041F380(const DXUTDeviceSettings* settings)
{
    if (DXUTIsD3D9Settings_004034B0(settings)) {
        return settings->d3d9.backBufferHeight;
    }
    return settings->d3d10.bufferHeight;
}

// No settings count as windowed.
// @fn 0x0043C1CC al(s0)
extern "C" bool DXUTGetIsWindowedFromDS_0043C1CC(const DXUTDeviceSettings* settings)
{
    if (settings == nullptr) {
        return true;
    }
    if (DXUTIsD3D9Settings_004034B0(settings)) {
        return settings->d3d9.windowed == 1;
    }
    return settings->d3d10.windowed == 1;
}

// ---- Strings, timing and timers ---------------------------------------------------------------

// If the command line continues with this option (any case; then ':' or the end), steps past it.
// @fn 0x007A6730 al(s0,s1)
extern "C" bool DXUTIsNextArg_007A6730(const wchar16** commandLine, const wchar16* option)
{
    int32_t optionLength = WideLength(option);
    if (WideLength(*commandLine) < optionLength) {
        return false;
    }
    if (wcsnicmp_00616CA4(*commandLine, option, (uint32_t)optionLength) != 0) {
        return false;
    }
    const wchar16* rest = *commandLine + optionLength;
    if (*rest != 0 && *rest != ':') {
        return false;
    }
    *commandLine = rest;
    return true;
}

// Copies a string into a buffer of `size` characters; cuts it and returns an error if it does not fit.
// @fn 0x004CC900 eax(s0,s1,s2)
extern "C" int32_t StringCopyWorkerW_004CC900(wchar16* out, uint32_t size, const wchar16* text)
{
    if (size == 0) {
        return kErrorInvalidArg;
    }
    int32_t result = kOk;
    while (size != 0 && *text != 0) {
        *out++ = *text++;
        size--;
    }
    if (size == 0) {
        out--;
        result = kErrorInsufficientBuffer;
    }
    *out = 0;
    return result;
}

// Microseconds since `start`, a performance counter value.
// @fn 0x007A67D0 edxeax(s0)
extern "C" uint64_t GetElapsedMicroseconds_007A67D0(const int64_t* start)
{
    if (g_PerfFrequencyRead_006DDBBC == 0) {
        g_PerfFrequencyRead_006DDBBC = 1;
        imp_QueryPerformanceFrequency(&g_PerfFrequency_00685008);
    }
    int64_t startTime = *start;
    int64_t now;
    imp_QueryPerformanceCounter(&now);
    return ((uint64_t)now - (uint64_t)startTime) * 1000000u / (uint64_t)g_PerfFrequency_00685008;
}

// Formats into a buffer of `size` characters; cuts the text and returns an error if it does not fit.
// @fn 0x007A6890 eax(s0,s1,s2,s3)
extern "C" int32_t StringVPrintfWorkerW_007A6890(wchar16* out, uint32_t size, const wchar16* format, __builtin_va_list args)
{
    if (size == 0) {
        return kErrorInvalidArg;
    }
    uint32_t maxLength = size - 1;
    int32_t length = vsnwprintf_00616ED5(out, maxLength, format, args);
    if (length < 0 || (uint32_t)length > maxLength) {
        out[maxLength] = 0;
        return kErrorInsufficientBuffer;
    }
    if ((uint32_t)length == maxLength) {
        out[maxLength] = 0;
    }
    return kOk;
}

// Overwrites one timer of the list.
// @fn 0x004B6A33 eax(ecx,s0,s1)
extern "C" int32_t CGrowableArray_t_SetAt_004B6A33(DXUTTimerArray* self, int32_t index, const DXUTTimer* value)
{
    if (index < 0 || index >= self->size) {
        _wassert_00616F0C(u"false", u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x1CD);
        return kErrorInvalidArg;
    }
    self->data[index] = *value;
    return kOk;
}

// ---- The state singleton and the functions that use it ----------------------------------------

// Allocates the state if there is none yet.
// @fn 0x007A6900 eax()
extern "C" int32_t DXUTCreateState_007A6900()
{
    if (g_DxutState_006DDBB8 == nullptr) {
        DXUTState_t* state = (DXUTState_t*)Mem_Alloc_00580ED0(sizeof(DXUTState_t));
        if (state == nullptr) {
            g_DxutState_006DDBB8 = nullptr;
            return kErrorOutOfMemory;
        }
        DXUTState_t_DXUTState_t_00401210(state);
        g_DxutState_006DDBB8 = state;
    }
    return kOk;
}

// @fn 0x004AE450 eax(s0,s1,s2)
extern "C" int32_t StringCchPrintfW_004AE450(wchar16* out, uint32_t size, const wchar16* format, ...)
{
    if (size > 0x7FFFFFFF) {
        return kErrorInvalidArg;
    }
    __builtin_va_list args;
    __builtin_va_start(args, format);
    int32_t result = StringVPrintfWorkerW_007A6890(out, size, format, args);
    __builtin_va_end(args);
    return result;
}

// Reads the value after ':' up to the first blank into a buffer of 256 characters and steps past it.
// Without a ':' the value is empty and the result false.
// @fn 0x007A6980 al(s0,s1)
extern "C" bool DXUTGetCmdParam_007A6980(const wchar16** commandLine, wchar16* value)
{
    if (**commandLine != ':') {
        *value = 0;
        return false;
    }
    ++*commandLine;
    StringCopyWorkerW_004CC900(value, 256, *commandLine);

    wchar16* end = value;
    while (*end > ' ') {
        end++;
    }
    *end = 0;
    *commandLine += WideLength(value);
    return true;
}

// The DXUT state; the first call creates it and has it deleted at exit.
// @fn 0x0043189B eax()
extern "C" DXUTState_t* GetDXUTState_0043189B()
{
    if ((g_DxutStateInitFlags_006DDBC0 & 1) == 0) {
        g_DxutStateInitFlags_006DDBC0 |= 1;
        DXUTCreateState_007A6900();
        atexit(ShutdownDxut_00403E90);
    }
    return g_DxutState_006DDBB8;
}

// Asks the game whether Alt-Enter may switch to or from full screen; yes if it set no callback.
// The callback's answer is passed on as it is.
// @fn 0x00403F80 al()
extern "C" uint8_t DXUTCallAllowToggleFullScreen_00403F80()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    void* callback;
    {
        DXUTLock lock;
        callback = state->AllowToggleFullScreenFunc;
    }
    if (callback == nullptr) {
        return 1;
    }
    return CallC<uint8_t>(callback);
}

// @fn 0x00403FD0 al()
extern "C" bool DXUTIsAppRenderingWithD3D9_00403FD0()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    const DXUTDeviceSettings* settings;
    {
        DXUTLock lock;
        settings = (const DXUTDeviceSettings*)state->CurrentDeviceSettings;
    }
    return DXUTIsD3D9Settings_004034B0(settings);
}

// D3DSURFACE_DESC, in place.
// @fn 0x0048D1D0 eax()
extern "C" uint32_t* DXUTGetD3D9BackBufferSurfaceDesc_0048D1D0()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->BackBufferSurfaceDesc9;
}

// D3DCAPS9, in place.
// @fn 0x007A6A10 eax()
extern "C" uint8_t* DXUTGetD3D9DeviceCaps_007A6A10()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->Caps9;
}

// @fn 0x007A6A80 eax()
extern "C" void* DXUTGetD3D10Device_007A6A80()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->D3D10Device;
}

// @fn 0x00435F90 eax()
extern "C" void* DXUTGetDXGISwapChain_00435F90()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->DXGISwapChain;
}

// DXGI_SURFACE_DESC, in place.
// @fn 0x00492630 eax()
extern "C" uint32_t* DXUTGetDXGIBackBufferSurfaceDesc_00492630()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->BackBufferSurfaceDesc10;
}

// @fn 0x007A6AF0 eax()
extern "C" void* DXUTGetHWNDFocus_007A6AF0()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->HWNDFocus;
}

// @fn 0x007A6B80 eax()
extern "C" void* DXUTGetHWNDDeviceFullScreen_007A6B80()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->HWNDDeviceFullScreen;
}

// @fn 0x007A6BF0 eax()
extern "C" void* DXUTGetHWNDDeviceWindowed_007A6BF0()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->HWNDDeviceWindowed;
}

// Seconds, as of this frame.
// @fn 0x00404250 st0()
extern "C" double DXUTGetTime_00404250()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return *(const double*)&state->Time;
}

// Seconds since the last frame.
// @fn 0x004042A0 st0()
extern "C" float DXUTGetElapsedTime_004042A0()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->ElapsedTime;
}

// @fn 0x004ABE00 eax()
extern "C" wchar16* DXUTGetWindowTitle_004ABE00()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->WindowTitle;
}
