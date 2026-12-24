// DXUT, Microsoft's Direct3D sample framework: the Direct3D 10 performance counters, the command
// line, and the creation of the Direct3D 10 device with its swap chain.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/CD3D10EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- Types ------------------------------------------------------------------------------------

typedef char16_t wchar16;
typedef int32_t HResult;

static const HResult RESULT_OK = 0;
static const HResult RESULT_FAIL = (HResult)0x80004005;
static const HResult RESULT_OUT_OF_MEMORY = (HResult)0x8007000E;

// DXUT's own errors
static const HResult DXUTERR_MEDIANOTFOUND = (HResult)0x80040903;
static const HResult DXUTERR_CREATINGDEVICE = (HResult)0x80040905;
static const HResult DXUTERR_CREATINGDEVICEOBJECTS = (HResult)0x80040907;
static const HResult DXUTERR_RESETTINGDEVICEOBJECTS = (HResult)0x80040908;

// D3D10_DRIVER_TYPE
static const uint32_t D3D10_DRIVER_TYPE_HARDWARE = 0;
static const uint32_t D3D10_DRIVER_TYPE_REFERENCE = 1;

static const uint32_t D3D10_SDK_VERSION = 29;
static const uint32_t D3D10_ASYNC_GETDATA_DONOTFLUSH = 1;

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

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION
extern uint8_t g_IID_IDXGIDevice_0063909C[];

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
wchar16** imp_CommandLineToArgvW(const wchar16* commandLine, int32_t* count);

// _wtoi
// @abi 0x00617CBF eax(s0)
int32_t WideToInt_00617CBF(const wchar16* text);
// wcstod
// @abi 0x00617CAC st0(s0,s1)
double WideToDouble_00617CAC(const wchar16* text, wchar16** end);

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x004CC900 eax(s0,s1,s2)
HResult StringCopyWorkerW_004CC900(wchar16* out, uint32_t size, const wchar16* text);
// @abi 0x004AE450 eax(s0,s1,s2)
HResult StringCchPrintfW_004AE450(wchar16* out, uint32_t size, const wchar16* format, ...);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x00402970 void(ecx,s0)
void DXUTState_t_SetOverrideOutput_00402970(DXUTState_t* self, int32_t value);
// @abi 0x004029B0 void(ecx,s0)
void DXUTState_t_SetOverrideStartX_004029B0(DXUTState_t* self, int32_t value);
// @abi 0x00402A30 void(ecx,s0)
void DXUTState_t_SetOverrideStartY_00402A30(DXUTState_t* self, int32_t value);
// @abi 0x00402AB0 void(ecx,s0)
void DXUTState_t_SetOverrideWidth_00402AB0(DXUTState_t* self, int32_t value);
// @abi 0x00402B30 void(ecx,s0)
void DXUTState_t_SetOverrideHeight_00402B30(DXUTState_t* self, int32_t value);
// @abi 0x00402BB0 void(ecx,s0:b)
void DXUTState_t_SetOverrideForceHAL_00402BB0(DXUTState_t* self, bool value);
// @abi 0x00402C30 void(ecx,s0:b)
void DXUTState_t_SetOverrideForceREF_00402C30(DXUTState_t* self, bool value);
// @abi 0x00402C70 void(ecx,s0:b)
void DXUTState_t_SetOverrideForcePureHWVP_00402C70(DXUTState_t* self, bool value);
// @abi 0x00402CB0 void(ecx,s0:b)
void DXUTState_t_SetOverrideForceHWVP_00402CB0(DXUTState_t* self, bool value);
// @abi 0x00402D30 void(ecx,s0:b)
void DXUTState_t_SetOverrideForceSWVP_00402D30(DXUTState_t* self, bool value);
// @abi 0x00402DB0 void(ecx,s0:b)
void DXUTState_t_SetOverrideConstantFrameTime_00402DB0(DXUTState_t* self, bool value);
// @abi 0x00402DF0 void(ecx,s0)
void DXUTState_t_SetOverrideConstantTimePerFrame_00402DF0(DXUTState_t* self, float value);
// @abi 0x00402E30 void(ecx,s0)
void DXUTState_t_SetOverrideQuitAfterFrame_00402E30(DXUTState_t* self, int32_t value);
// @abi 0x00402EB0 void(ecx,s0)
void DXUTState_t_SetOverrideForceVsync_00402EB0(DXUTState_t* self, int32_t value);
// @abi 0x00402F30 void(ecx,s0:b)
void DXUTState_t_SetOverrideRelaunchMCE_00402F30(DXUTState_t* self, bool value);
// @abi 0x00402130 void(ecx,s0:b)
void DXUTState_t_SetShowMsgBoxOnError_00402130(DXUTState_t* self, bool value);
// @abi 0x00402170 void(ecx,s0:b)
void DXUTState_t_SetNoStats_00402170(DXUTState_t* self, bool value);
// @abi 0x00402830 void(ecx,s0:b)
void DXUTState_t_SetAutomation_00402830(DXUTState_t* self, bool value);
// @abi 0x004026B0 void(ecx,s0:b)
void DXUTState_t_SetDeviceObjectsReset_004026B0(DXUTState_t* self, bool value);
// @abi 0x00401450 void(ecx,s0)
void DXUTState_t_SetDXGIAdapter_00401450(DXUTState_t* self, void* value);
// @abi 0x004A4D00 eax(ecx)
void* DXUTState_t_GetD3D10SwapChainResizedFuncUserContext_004A4D00(DXUTState_t* self);

// @abi 0x007A6730 al(s0,s1)
bool DXUTIsNextArg_007A6730(const wchar16** commandLine, const wchar16* option);
// @abi 0x007A6980 al(s0,s1)
bool DXUTGetCmdParam_007A6980(const wchar16** commandLine, wchar16* value);
// @abi 0x00408500 void(s0:b,s1)
void DXUTSetConstantFrameTime_00408500(bool enabled, float timePerFrame);

// @abi 0x007A6FB0 eax()
void* DXUTGetDXGIFactory_007A6FB0();
// @abi 0x007A6A80 eax()
void* DXUTGetD3D10Device_007A6A80();
// @abi 0x00492630 eax()
uint32_t* DXUTGetDXGIBackBufferSurfaceDesc_00492630();
// @abi 0x00414130 eax(s0,s1,s2,s3,s4,s5)
HResult DXUT_Dynamic_D3D10CreateDevice_00414130(void* adapter, int32_t driverType, uint32_t flags, word_t unused,
                                                uint32_t sdkVersion, void** device);
// @abi 0x0042CD4C eax(s0:b,s1:b)
CD3D10Enumeration_t* DXUTGetD3D10Enumeration_0042CD4C(bool force, bool enumerateAllAdapterFormats);
// @abi 0x004925A0 eax(ecx,s0)
CD3D10EnumAdapterInfo_t* CD3D10Enumeration_t_GetAdapterInfo_004925A0(CD3D10Enumeration_t* self, int32_t adapterOrdinal);
// @abi 0x00408190 void(s0,s1)
void DXUTUpdateD3D10DeviceStats_00408190(int32_t driverType, const wchar16* adapterDescription);
// @abi 0x004076B0 void()
void DXUTUpdateBackBufferDesc_004076B0();
// @abi 0x00407870 void()
void DXUTSetupCursor_00407870();
// @abi 0x00405760 eax(s0,s1)
HResult DXUTSetupD3D10Views_00405760(void* device, const DXUTDeviceSettings* settings);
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

// The size new[] asks for: everything there is if the product does not fit 32 bits.
static uint32_t ArrayBytes(uint32_t count, uint32_t elementSize)
{
    uint64_t bytes = (uint64_t)count * elementSize;
    return (bytes >> 32) != 0 ? 0xFFFFFFFF : (uint32_t)bytes;
}

// ---- Performance counters ---------------------------------------------------------------------

// The state holds 18 ID3D10Counter pointers from here on: GPU idle, vertex, geometry and pixel
// processing, bandwidths, throughputs, shader limits and cache hit rates.
static const int32_t kFirstCounterOffset = 0x19C;
static const int32_t kCounterCount = 18;

static inline void*& CounterOf(DXUTState_t* state, int32_t index)
{
    return AT(void*, state, kFirstCounterOffset + index * 4);
}

// Releases every Direct3D 10 performance counter.
// @fn 0x00405930 void()
extern "C" void DXUTDestroyD3D10Counters_00405930()
{
    for (int32_t i = 0; i < kCounterCount; i++) {
        void* counter = LockedGet(CounterOf(GetDXUTState_0043189B(), i));
        if (counter != nullptr) {
            CallStd<uint32_t>(VFUNC(counter, 0x08), counter);  // Release
        }
        LockedSet(CounterOf(GetDXUTState_0043189B(), i), (void*)nullptr);
    }
}

// Collects the results of the Direct3D 10 performance counters and writes them out as text,
// unless statistics are switched off.
// @fn 0x004068D0 void()
extern "C" void DXUTUpdateD3D10CounterStats_004068D0()
{
    const uint32_t TEXT_SIZE = 2048;

    if (LockedGet(GetDXUTState_0043189B()->NoStats)) {
        return;
    }

    float* values = LockedAddress(&AT(float, GetDXUTState_0043189B(), 0x1E4));
    // One variable for all counters: a result that is not ready yet (S_FALSE) counts as success and
    // leaves it alone, so such a counter shows the value of the one before it. The original does not
    // initialise it.
    float data = 0.0f;
    for (int32_t i = 0; i < kCounterCount; i++) {
        void* counter = LockedGet(CounterOf(GetDXUTState_0043189B(), i));
        if (counter != nullptr &&
            CallStd<HResult>(VFUNC(counter, 0x24), counter, &data, (uint32_t)sizeof(data),
                             D3D10_ASYNC_GETDATA_DONOTFLUSH) >= 0) {  // GetData
            values[i] = data;
        }
    }

    wchar16* text = LockedAddress(&AT(wchar16, GetDXUTState_0043189B(), 0xB80));
    StringCchPrintfW_004AE450(text, TEXT_SIZE,
                              u"GPUIdle: %f\n"
                              u"VertexProcessing: %f\n"
                              u"GeometryProcessing: %f\n"
                              u"PixelProcessing: %f\n"
                              u"OtherGPUProcessing: %f\n"
                              u"HostAdapterBandwidthUtilization: %f\n"
                              u"LocalVidmemBandwidthUtilization: %f\n"
                              u"VertexThroughputUtilization: %f\n"
                              u"TriangleSetupThroughputUtilization: %f\n"
                              u"FillrateThroughputUtilization: %f\n"
                              u"VSMemoryLimited: %f\n"
                              u"VSComputationLimited: %f\n"
                              u"GSMemoryLimited: %f\n"
                              u"GSComputationLimited: %f\n"
                              u"PSMemoryLimited: %f\n"
                              u"PSComputationLimited: %f\n"
                              u"PostTransformCacheHitRate: %f\n"
                              u"TextureCacheHitRate: %f\n",
                              (double)values[0], (double)values[1], (double)values[2], (double)values[3],
                              (double)values[4], (double)values[5], (double)values[6], (double)values[7],
                              (double)values[8], (double)values[9], (double)values[10], (double)values[11],
                              (double)values[12], (double)values[13], (double)values[14], (double)values[15],
                              (double)values[16], (double)values[17]);
}

// ---- The command line -------------------------------------------------------------------------

// Handles one command-line option, without its '/' or '-': most of them override a device setting.
// Steps `text` past what it understood; false if the option is unknown or lacks its value.
static bool ParseOption(const wchar16*& text, wchar16* value)
{
    // An option that needs a value and has none is tried against the remaining names, as in the original.
    auto isOption = [&](const wchar16* name) { return DXUTIsNextArg_007A6730(&text, name); };
    auto hasValue = [&](const wchar16* name) { return isOption(name) && DXUTGetCmdParam_007A6980(&text, value); };

    if (hasValue(u"forceapi")) {
        int32_t number = WideToInt_00617CBF(value);
        LockedSet(GetDXUTState_0043189B()->OverrideForceAPI, number);
    } else if (hasValue(u"adapter")) {
        int32_t number = WideToInt_00617CBF(value);
        LockedSet(GetDXUTState_0043189B()->OverrideAdapterOrdinal, number);
    } else if (isOption(u"windowed")) {
        LockedSet(GetDXUTState_0043189B()->OverrideWindowed, true);
    } else if (hasValue(u"output")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideOutput_00402970(GetDXUTState_0043189B(), number);
    } else if (isOption(u"fullscreen")) {
        LockedSet(GetDXUTState_0043189B()->OverrideFullScreen, true);
    } else if (isOption(u"forcehal")) {
        DXUTState_t_SetOverrideForceHAL_00402BB0(GetDXUTState_0043189B(), true);
    } else if (isOption(u"forceref")) {
        DXUTState_t_SetOverrideForceREF_00402C30(GetDXUTState_0043189B(), true);
    } else if (isOption(u"forcepurehwvp")) {
        DXUTState_t_SetOverrideForcePureHWVP_00402C70(GetDXUTState_0043189B(), true);
    } else if (isOption(u"forcehwvp")) {
        DXUTState_t_SetOverrideForceHWVP_00402CB0(GetDXUTState_0043189B(), true);
    } else if (isOption(u"forceswvp")) {
        DXUTState_t_SetOverrideForceSWVP_00402D30(GetDXUTState_0043189B(), true);
    } else if (hasValue(u"forcevsync")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideForceVsync_00402EB0(GetDXUTState_0043189B(), number);
    } else if (hasValue(u"width")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideWidth_00402AB0(GetDXUTState_0043189B(), number);
    } else if (hasValue(u"height")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideHeight_00402B30(GetDXUTState_0043189B(), number);
    } else if (hasValue(u"startx")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideStartX_004029B0(GetDXUTState_0043189B(), number);
    } else if (hasValue(u"starty")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideStartY_00402A30(GetDXUTState_0043189B(), number);
    } else if (isOption(u"constantframetime")) {
        float timePerFrame = 0.0333f;
        if (DXUTGetCmdParam_007A6980(&text, value)) {
            timePerFrame = (float)WideToDouble_00617CAC(value, nullptr);
        }
        DXUTState_t_SetOverrideConstantFrameTime_00402DB0(GetDXUTState_0043189B(), true);
        DXUTState_t_SetOverrideConstantTimePerFrame_00402DF0(GetDXUTState_0043189B(), timePerFrame);
        DXUTSetConstantFrameTime_00408500(true, timePerFrame);
    } else if (hasValue(u"quitafterframe")) {
        int32_t number = WideToInt_00617CBF(value);
        DXUTState_t_SetOverrideQuitAfterFrame_00402E30(GetDXUTState_0043189B(), number);
    } else if (isOption(u"noerrormsgboxes")) {
        DXUTState_t_SetShowMsgBoxOnError_00402130(GetDXUTState_0043189B(), false);
    } else if (isOption(u"nostats")) {
        DXUTState_t_SetNoStats_00402170(GetDXUTState_0043189B(), true);
    } else if (isOption(u"relaunchmce")) {
        DXUTState_t_SetOverrideRelaunchMCE_00402F30(GetDXUTState_0043189B(), true);
    } else if (isOption(u"automation")) {
        DXUTState_t_SetAutomation_00402830(GetDXUTState_0043189B(), true);
    } else {
        return false;
    }
    return true;
}

// Reads the options "/name" or "-name", some with ":value", from the program's command line.
// @fn 0x00408760 void(s0)
extern "C" void DXUTParseCommandLine_00408760(const wchar16* commandLine)
{
    int32_t count;
    wchar16** arguments = imp_CommandLineToArgvW(commandLine, &count);

    for (int32_t i = 1; i < count; i++) {
        wchar16 value[260];
        const wchar16* text = arguments[i];
        if (*text == '/' || *text == '-') {
            text++;
            if (ParseOption(text, value)) {
                continue;
            }
        }

        // Not understood: its first word goes to a log that is compiled out.
        StringCopyWorkerW_004CC900(value, 256, text);
        wchar16* end = value;
        while (*end > ' ') {
            end++;
        }
        *end = 0;
        NullStub_004E1150();  // log: "Unrecognized flag: %s", value
    }
}

// ---- The Direct3D 10 device -------------------------------------------------------------------

// Creates the Direct3D 10 device and its swap chain from the current settings, or takes the device
// the application made, and runs the application's "device created" and "swap chain resized" callbacks.
// @fn 0x00409480 eax(s0)
extern "C" HResult DXUTCreate3DEnvironment10_00409480(void* deviceFromApp)
{
    void* newDevice = nullptr;
    void* swapChain = nullptr;
    DXUTDeviceSettings* settings = (DXUTDeviceSettings*)LockedGet(GetDXUTState_0043189B()->CurrentDeviceSettings);

    void* factory = DXUTGetDXGIFactory_007A6FB0();
    CallStd<HResult>(VFUNC(factory, 0x20), factory, (void*)nullptr, 0u);  // MakeWindowAssociation

    if (deviceFromApp == nullptr) {
        void* adapter = nullptr;
        if (settings->d3d10.driverType == D3D10_DRIVER_TYPE_HARDWARE) {
            HResult found = CallStd<HResult>(VFUNC(factory, 0x1C), factory, settings->d3d10.adapterOrdinal,
                                             &adapter);  // EnumAdapters
            if (found < 0) {
                return DXUTERR_CREATINGDEVICE;
            }
        }

        HResult result = DXUT_Dynamic_D3D10CreateDevice_00414130(adapter, settings->d3d10.driverType,
                                                                 settings->d3d10.createFlags, 0, D3D10_SDK_VERSION,
                                                                 &newDevice);
        if (result < 0) {
            return DXUTERR_CREATINGDEVICE;
        }
        if (settings->d3d10.driverType != D3D10_DRIVER_TYPE_HARDWARE) {
            // Without an adapter of our own, ask the device which one it uses.
            void* dxgiDevice = nullptr;
            result = CallStd<HResult>(VFUNC(newDevice, 0x00), newDevice, (void*)g_IID_IDXGIDevice_0063909C,
                                      &dxgiDevice);  // QueryInterface
            if (result >= 0 && dxgiDevice != nullptr) {
                CallStd<HResult>(VFUNC(dxgiDevice, 0x1C), dxgiDevice, &adapter);  // GetAdapter
            }
            if (dxgiDevice != nullptr) {
                CallStd<uint32_t>(VFUNC(dxgiDevice, 0x08), dxgiDevice);  // Release
            }
        }
        DXUTState_t_SetDXGIAdapter_00401450(GetDXUTState_0043189B(), adapter);
        if (result < 0) {
            return DXUTERR_CREATINGDEVICE;
        }

        // Count the adapter's outputs, then keep them all.
        uint32_t outputCount = 0;
        void* output = nullptr;
        while (CallStd<HResult>(VFUNC(adapter, 0x1C), adapter, outputCount, &output) >= 0) {  // EnumOutputs
            if (output != nullptr) {
                CallStd<uint32_t>(VFUNC(output, 0x08), output);  // Release
                output = nullptr;
            }
            outputCount++;
        }
        void** outputs = (void**)Mem_Alloc_00580ED0(ArrayBytes(outputCount, sizeof(void*)));
        if (outputs == nullptr) {
            return RESULT_OUT_OF_MEMORY;
        }
        for (uint32_t i = 0; i < outputCount; i++) {
            CallStd<HResult>(VFUNC(adapter, 0x1C), adapter, i, &outputs[i]);  // EnumOutputs
        }
        LockedSet(GetDXUTState_0043189B()->DXGIOutputArray, (void*)outputs);
        LockedSet(GetDXUTState_0043189B()->DXGIOutputArraySize, outputCount);

        HResult created = CallStd<HResult>(VFUNC(factory, 0x28), factory, newDevice, &settings->d3d10.backBufferWidth,
                                           &swapChain);  // CreateSwapChain
        if (created < 0) {
            return DXUTERR_CREATINGDEVICE;
        }
    } else {
        // The application's device comes without a swap chain, which stays null.
        CallStd<uint32_t>(VFUNC(deviceFromApp, 0x04), deviceFromApp);  // AddRef
        newDevice = deviceFromApp;
    }
    LockedSet(GetDXUTState_0043189B()->D3D10Device, newDevice);
    LockedSet(GetDXUTState_0043189B()->DXGISwapChain, swapChain);

    // The exit code tells that the reference device was used, unless there is another one already.
    if (settings->d3d10.driverType == D3D10_DRIVER_TYPE_REFERENCE &&
        LockedGet(GetDXUTState_0043189B()->ExitCode) == 0) {
        LockedSet(GetDXUTState_0043189B()->ExitCode, 10);
    } else if (settings->d3d10.driverType == D3D10_DRIVER_TYPE_HARDWARE &&
               LockedGet(GetDXUTState_0043189B()->ExitCode) == 10) {
        LockedSet(GetDXUTState_0043189B()->ExitCode, 0);
    }

    DXUTUpdateBackBufferDesc_004076B0();
    DXUTSetupCursor_00407870();

    CD3D10EnumAdapterInfo_t* adapterInfo = CD3D10Enumeration_t_GetAdapterInfo_004925A0(
        DXUTGetD3D10Enumeration_0042CD4C(false, false), settings->d3d10.adapterOrdinal);
    DXUTUpdateD3D10DeviceStats_00408190(settings->d3d10.driverType, &AT(const wchar16, adapterInfo, 0x4));

    uint32_t* backBufferDesc = DXUTGetDXGIBackBufferSurfaceDesc_00492630();

    // Created
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
    void* createdFunc = LockedGet(GetDXUTState_0043189B()->D3D10DeviceCreatedFunc);
    HResult result = RESULT_OK;
    if (createdFunc != nullptr) {
        void* userContext = LockedGet(AT(void*, GetDXUTState_0043189B(), 0x3E0));
        result = CallStd<HResult>(createdFunc, DXUTGetD3D10Device_007A6A80(), backBufferDesc, userContext);
    }
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);
    if (DXUTGetD3D10Device_007A6A80() == nullptr) {  // the callback shut DXUT down
        return RESULT_FAIL;
    }
    if (result < 0) {
        return result == DXUTERR_MEDIANOTFOUND ? DXUTERR_MEDIANOTFOUND : DXUTERR_CREATINGDEVICEOBJECTS;
    }
    LockedSet(GetDXUTState_0043189B()->DeviceObjectsCreated, true);

    if (DXUTSetupD3D10Views_00405760(newDevice, settings) < 0) {
        return DXUTERR_CREATINGDEVICEOBJECTS;
    }

    // Swap chain resized
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, true);
    void* resizedFunc = LockedGet(GetDXUTState_0043189B()->D3D10SwapChainResizedFunc);
    result = RESULT_OK;
    if (resizedFunc != nullptr) {
        void* userContext = DXUTState_t_GetD3D10SwapChainResizedFuncUserContext_004A4D00(GetDXUTState_0043189B());
        result = CallStd<HResult>(resizedFunc, DXUTGetD3D10Device_007A6A80(), swapChain, backBufferDesc, userContext);
    }
    LockedSet(GetDXUTState_0043189B()->InsideDeviceCallback, false);
    if (DXUTGetD3D10Device_007A6A80() == nullptr) {
        return RESULT_FAIL;
    }
    if (result < 0) {
        return result == DXUTERR_MEDIANOTFOUND ? DXUTERR_MEDIANOTFOUND : DXUTERR_RESETTINGDEVICEOBJECTS;
    }
    DXUTState_t_SetDeviceObjectsReset_004026B0(GetDXUTState_0043189B(), true);
    return RESULT_OK;
}
