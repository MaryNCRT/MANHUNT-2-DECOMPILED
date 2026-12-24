// The game's platform layer: the GameApp object, the PC timer, the Bink movie player with the
// textures it draws to, and the callbacks handed to Microsoft's DXUT framework.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BinkTexContext_t.h"
#include "mh2/classes/BinkTextureSet_t.h"
#include "mh2/classes/CPCPlatform.h"
#include "mh2/classes/DXUTState_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/Platform.h"
#include "mh2/classes/Timer_t.h"

// Virtual functions of the platform object (byte offsets).
enum PlatformVirtual {
    kPlatform_GetTimeMs = 0x04,
    kPlatform_NullStub = 0x0C,
    kPlatform_ResetTime = 0x10,
    kPlatform_ReturnTrue = 0x24,  // does nothing on the PC
};

// Virtual functions of the Direct3D 9 interfaces (byte offsets).
enum D3D9Virtual {
    kUnknown_Release = 0x08,
    kD3D9_CheckDeviceFormat = 0x28,
    kTexture_UnlockRect = 0x50,
    kDevice_BeginScene = 0xA4,
    kDevice_EndScene = 0xA8,
    kDevice_SetTexture = 0x104,
};

enum {
    kD3DDEVTYPE_HAL = 1,
    kD3DRTYPE_SURFACE = 1,
    kD3DRTYPE_TEXTURE = 3,
    kD3DFMT_A8R8G8B8 = 21,
    kD3DFMT_X8R8G8B8 = 22,
    kD3DFMT_D24S8 = 75,
    kD3DUSAGE_DEPTHSTENCIL = 2,
    kD3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING = 0x80000,
};

struct WinRect {
    int32_t left, top, right, bottom;
};

struct BinkRect {
    int32_t left, top, width, height;
};

// The start of RAD's BINK structure.
struct BinkMovie {
    int32_t width;
    int32_t height;
    uint32_t frames;
    uint32_t frameNumber;  // from 1
    uint8_t unk_10[0x24];
    BinkRect frameRects[8];  // the parts of the picture that changed
};
MH2_OFFSET(BinkMovie, frameRects, 0x34);

extern "C" {
extern bool g_DXUTThreadSafe_00685000;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION
extern uint8_t g_DMAudio_00696ED8[];
extern int64_t g_MovieTimerFrequency_006DBCA8;
extern int32_t g_MovieTileSize_006DB7A4;
extern bool g_MoviePlaying_007064D4;
extern Timer_t g_Timer_007064E8;
extern uint8_t g_SubtitleText_0075FCB0[];
extern int32_t g_0076B350;
extern float g_MouseDelta_0076BE64;
extern float g_0076BE68;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_0076DE38;
extern uint64_t g_TicksPerSecond_00797F58;
extern uint64_t g_TicksPerUs_00797F60;
extern uint64_t g_TimerFrequency_00797F68;
extern float g_SecondsPerTick_00797F70;
extern float g_MsPerTick_00797F74;
extern uint64_t g_CalibrationTick_00797F78;
extern BinkTexContext_t* g_MovieContext_0079E600;
extern BinkTextureSet_t* g_MovieTextures_0079E604;
extern uint32_t g_MovieSkipTime_0079E60C;  // from this time on (ms) a key press ends the movie
extern int32_t g_MovieTimerReady_0079E618;
extern GameApp* g_GameApp_0079E700;
extern BinkMovie* g_Movie_0079E708;
extern GameApp g_GameAppObject_0079E728;

extern uint8_t vt_Platform_0065B7F8[];

void imp_EnterCriticalSection(void* section);
void imp_LeaveCriticalSection(void* section);
int32_t imp_QueryPerformanceCounter(int64_t* counter);
int32_t imp_QueryPerformanceFrequency(int64_t* frequency);
int32_t imp_GetWindowRect(void* window, WinRect* rect);
int32_t imp_GetClientRect(void* window, WinRect* rect);
uint32_t imp_timeEndPeriod(uint32_t period);
int32_t imp_BinkGetRects(BinkMovie* movie, uint32_t flags);
int32_t imp_BinkPause(BinkMovie* movie, int32_t pause);
void imp_BinkClose(BinkMovie* movie);
int32_t imp_BinkWait(BinkMovie* movie);

// @abi 0x0043189B eax()
DXUTState_t* GetDXUTState_0043189B();
// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
void Mem_Free_00580EF0(void* memory);
void Platform_Destructor_004DF780(Platform* self);
// @abi 0x004B13E0 void()
void CApp_Shutdown_004B13E0();
// @abi 0x004B1470 eax()
int32_t CApp_ProcessState_004B1470();
// @abi 0x0056E210 eax()
int32_t CPeripherals_Update_0056E210();
// @abi 0x007D5660 void(ecx,s0,s1)
void cDMAudio_SetFocusMute_007D5660(void* self, int32_t mute, int32_t fully);
// @abi 0x004C5960 void(ecx)
void cDMAudio_Service_004C5960(void* self);
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();
// @abi 0x00589710 void(s0)
void Sub_00589710(int32_t unused);
// @abi 0x0056FDA0 void()
void UpdateInput_0056FDA0();
// @abi 0x004B0250 void()
void EnterStateLevelRestart_004B0250();
// @abi 0x00434C11 void(s0,s1)
void InputState_t_HandleEvent_00434C11(int32_t event, int32_t value);
// @abi 0x004E1150 void()
void NullStub_004E1150();
void InputState_t_ClearSticks_0056F380(InputState_t* self);
// @abi 0x004B0180 void()
void ClearKeyStates_004B0180();
// @abi 0x0056F2E0 eax()
int32_t IsSkipPressed_0056F2E0();
// @abi 0x00613C50 void(s0,s1,s2,s3)
void Movie_DecodeFrame_00613C50(BinkMovie* movie, BinkTextureSet_t* textures, int32_t copyAll, int32_t noSkip);
// @abi 0x00614770 void(eax,s0)
void BinkTextures_SetDrawStates_00614770(BinkTextureSet_t* self, float alpha);
// @abi 0x00614630 void(ebx,s0,s1,s2,s3,s4,s5,s6)
void BinkTextures_DrawQuad_00614630(void* device, float x, float y, float scaleX, float scaleY, int32_t width,
                                    int32_t height, float alpha);
// @abi 0x00614C50 void(s0,s1,s2,s3,s4,s5)
void BinkTextures_DrawTiled_00614C50(BinkTextureSet_t* self, float x, float y, float scaleX, float scaleY,
                                     float alpha);
// @abi 0x00614FD0 eax(s0,s1,s2,s3,s4)
BinkTextureSet_t* BinkTextures_CreateSingle_00614FD0(BinkTexContext_t* context, int32_t width, int32_t height,
                                                     int32_t hasAlpha, int32_t tileSize);
// @abi 0x00614860 eax(s0,s1,s2,s3,s4)
BinkTextureSet_t* BinkTextures_CreateTiled_00614860(BinkTexContext_t* context, int32_t width, int32_t height,
                                                    int32_t hasAlpha, int32_t tileSize);
word_t GameApp_PostRender_004DF5A0();
uint8_t IsDeviceLostFlag_004B0340();  // returns 007064D4
word_t CVideo_t_FlipBackBuffers_00606CC0();
// @abi 0x007D26C0 void()
void UpdateDisplayMode_007D26C0();
// @abi 0x004B0920 void(s0)
void OnFocusChange_004B0920(uint32_t pausedWord);

// Defined below.
uint64_t Timer_t_GetElapsedTicks_005FE070(Timer_t* self);
uint32_t GetPerformanceFrequency_005FE1C0();
uint64_t GetPerformanceCounter_005FE1E0();
void CalibrateTimer_005FE200();
void Movie_Close_00613FD0();
uint32_t RoundUpPow2_00614530(uint32_t value);
void BinkTextures_DrawSingle_00614E80(BinkTextureSet_t* self, float x, float y, float scaleX, float scaleY,
                                      float alpha);
BinkTextureSet_t* BinkTextures_Create_00615150(BinkTexContext_t* context, int32_t width, int32_t height,
                                               int32_t hasAlpha, int32_t tileSize);
void BinkTextures_Destroy_006151B0(BinkTextureSet_t* self);
void BinkTextures_FreeContext_00614510(BinkTexContext_t* context);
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

// The platform object (CPCPlatform) of the running game.
static void* GamePlatform()
{
    return AT(void*, g_GameApp_0079E700, 0xC);
}

// Not a function: the WM_DESTROY case of DXUTStaticWndProc (0040C290), which jumps here. It calls
// PostQuitMessage(0), then runs that function's common tail: if CallDefWindowProc (+2BB) is off, return 0;
// if there is no menu (+23C) and the message is WM_SYSKEYDOWN or WM_SYSKEYUP with VK_F10,
// return 0; otherwise DefWindowProcW. It uses that function's registers and stack frame, pops them
// and returns for it, so it can only be written there.
// @skip 0x0040CBE3 fragment of 0040C290 (jumped to, shares its stack frame); belongs in that function

// ---- GameApp ------------------------------------------------------------------------------------

// Shuts the application down and frees its object, if there is one.
// @fn 0x004DF4A0 eax(ecx)
extern "C" int32_t GameApp_Shutdown_004DF4A0(GameApp* self)
{
    if (self->app != nullptr) {
        CApp_Shutdown_004B13E0();
        Mem_Free_00580EF0(self->app);
        self->app = nullptr;
    }
    return 1;
}

// One frame of game logic. While a save or load is pending only the sound and the input run.
// Returns 0 when the game state could not be processed.
// @fn 0x004DF4D0 eax()
extern "C" int32_t GameApp_Update_004DF4D0()
{
    if (CPeripherals_Update_0056E210() == 0) {
        void* platform = GamePlatform();
        CallThis<void>(VFUNC(platform, kPlatform_ResetTime), platform);
        if (g_0076B350 != 0) {
            cDMAudio_SetFocusMute_007D5660(g_DMAudio_00696ED8, 1, 0);
        }
        if (g_0076B350 != 10) {
            cDMAudio_Service_004C5960(g_DMAudio_00696ED8);
        }
        platform = GamePlatform();
        CallThis<void>(VFUNC(platform, kPlatform_NullStub), platform);
    } else {
        cDMAudio_SetFocusMute_007D5660(g_DMAudio_00696ED8, 0, 0);
        if (CApp_ProcessState_004B1470() == 0) {
            return 0;
        }
    }
    if (g_0076DE38 != 0 && GetFrontendMode_004103A7() == 2) {
        Sub_00589710(0);
    }
    UpdateInput_0056FDA0();
    return 1;
}

// Ends the frame's logic: a platform hook (empty on the PC), a pending level restart, then input event 0x14.
// @fn 0x004DF570 eax(ecx)
extern "C" int32_t GameApp_Render_004DF570(GameApp* self)
{
    void* platform = AT(void*, self, 0xC);
    CallThis<void>(VFUNC(platform, kPlatform_ReturnTrue), platform);
    EnterStateLevelRestart_004B0250();
    InputState_t_HandleEvent_00434C11(0x14, 0);
    return 1;
}

// Runs at exit: destroys the static GameApp object.
// @fn 0x00637490 void()
extern "C" void StaticDtorGameApp_00637490()
{
    if (g_GameAppObject_0079E728.app != nullptr) {
        Mem_Free_00580EF0(g_GameAppObject_0079E728.app);
        g_GameAppObject_0079E728.app = nullptr;
    }
}

// ---- Platform object and timer ------------------------------------------------------------------

// @fn 0x004DF740 eax(ecx,s0:b)
extern "C" Platform* Platform_DeletingDtor_004DF740(Platform* self, uint8_t flags)
{
    self->vtable = (void**)vt_Platform_0065B7F8;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004DF800 eax(ecx,s0:b)
extern "C" CPCPlatform* CPCPlatform_DeletingDtor_004DF800(CPCPlatform* self, uint8_t flags)
{
    Platform_Destructor_004DF780((Platform*)self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Rounds to the nearest whole number and keeps the low 32 bits.
static uint32_t RoundToWord(double value)
{
    return (uint32_t)(int64_t)floor(value + 0.5);
}

// Milliseconds since the platform timer was started.
// @fn 0x004DF790 eax()
extern "C" uint32_t CPCPlatform_GetTimeMs_004DF790()
{
    uint64_t elapsed = Timer_t_GetElapsedTicks_005FE070(&g_Timer_007064E8);
    return RoundToWord((double)elapsed / (double)g_TimerFrequency_00797F68);
}

// Microseconds since the platform timer was started.
// @fn 0x004DF7A0 eax()
extern "C" uint32_t CPCPlatform_GetTimeUs_004DF7A0()
{
    uint64_t elapsed = Timer_t_GetElapsedTicks_005FE070(&g_Timer_007064E8);
    return RoundToWord((double)elapsed / (double)g_TicksPerUs_00797F60);
}

// Performance counter ticks since the timer was started.
// @fn 0x005FE070 edxeax(ecx)
extern "C" uint64_t Timer_t_GetElapsedTicks_005FE070(Timer_t* self)
{
    int64_t now;
    imp_QueryPerformanceCounter(&now);
    uint64_t start = ((uint64_t)self->startHigh << 32) | self->startLow;
    return (uint64_t)now - start;
}

// Ticks per second, low 32 bits only.
// @fn 0x005FE1C0 eax()
extern "C" uint32_t GetPerformanceFrequency_005FE1C0()
{
    int64_t frequency;
    imp_QueryPerformanceFrequency(&frequency);
    return (uint32_t)frequency;
}

// @fn 0x005FE1E0 edxeax()
extern "C" uint64_t GetPerformanceCounter_005FE1E0()
{
    int64_t counter;
    imp_QueryPerformanceCounter(&counter);
    return (uint64_t)counter;
}

// Works out how many ticks make a millisecond and a microsecond, rounded to whole ticks.
// @fn 0x005FE200 void()
extern "C" void CalibrateTimer_005FE200()
{
    g_TicksPerSecond_00797F58 = GetPerformanceFrequency_005FE1C0();
    double ticksPerSecond = (double)g_TicksPerSecond_00797F58;
    g_TimerFrequency_00797F68 = RoundToWord(ticksPerSecond / 1000.0);
    g_TicksPerUs_00797F60 = RoundToWord(ticksPerSecond / 1000000.0);
}

// Calibrates the timer on first use. Returns 1 if it did so now, 0 if it was done before.
// @fn 0x005FE2E0 eax()
extern "C" int32_t EnsureTimerCalibrated_005FE2E0()
{
    if (g_TimerFrequency_00797F68 != 0) {
        return 0;
    }
    CalibrateTimer_005FE200();
    g_MsPerTick_00797F74 = (float)(1.0 / (double)g_TimerFrequency_00797F68);
    g_SecondsPerTick_00797F70 = (float)(1.0 / (double)g_TicksPerSecond_00797F58);
    g_CalibrationTick_00797F78 = GetPerformanceCounter_005FE1E0();
    return 1;
}

// @fn 0x005FE3A0 void(ecx)
extern "C" void Timer_t_Start_005FE3A0(Timer_t* self)
{
    uint64_t now = GetPerformanceCounter_005FE1E0();
    self->startLow = (uint32_t)now;
    self->startHigh = (uint32_t)(now >> 32);
}

// The IDirect3DDevice9 of the DXUT framework.
// @fn 0x00404010 eax()
extern "C" void* GetD3DDevice_00404010()
{
    DXUTState_t* state = GetDXUTState_0043189B();
    DXUTLock lock;
    return state->D3D9Device;
}

// ---- Movies -------------------------------------------------------------------------------------

// @fn 0x00613BA0 void(eax)
extern "C" void Movie_TimerStart_00613BA0(int64_t* timer)
{
    imp_QueryPerformanceCounter(timer);
}

// Microseconds since the timer was last read; restarts it.
// @fn 0x0042BB16 edxeax(esi)
extern "C" uint64_t Movie_TimerElapsedMicros_0042BB16(int64_t* timer)
{
    if (g_MovieTimerReady_0079E618 == 0) {
        g_MovieTimerReady_0079E618 = 1;
        imp_QueryPerformanceFrequency(&g_MovieTimerFrequency_006DBCA8);
    }
    uint64_t before = (uint64_t)*timer;
    imp_QueryPerformanceCounter(timer);
    return ((uint64_t)*timer - before) * 1000000u / (uint64_t)g_MovieTimerFrequency_006DBCA8;
}

// How much of the picture the last decoded frame changed, in percent.
// @fn 0x00613C10 eax(esi)
extern "C" uint32_t Movie_GetDirtyPercent_00613C10(BinkMovie* movie)
{
    uint32_t pictureArea = (uint32_t)movie->height * (uint32_t)movie->width;
    uint32_t dirtyArea = 0;
    int32_t count = imp_BinkGetRects(movie, 0);
    for (int32_t i = 0; i < count; i++) {
        dirtyArea += (uint32_t)movie->frameRects[i].height * (uint32_t)movie->frameRects[i].width;
    }
    return dirtyArea * 100 / pictureArea;
}

// How much larger the window is than its client area.
// @fn 0x00613DB0 void(esi,s0,s1)
extern "C" void Window_GetBorderSize_00613DB0(void* window, int32_t* width, int32_t* height)
{
    WinRect outer;
    WinRect client;
    imp_GetWindowRect(window, &outer);
    imp_GetClientRect(window, &client);
    int32_t borderWidth = client.left - client.right - outer.left + outer.right;
    int32_t borderHeight = client.top - client.bottom - outer.top + outer.bottom;
    *width = borderWidth;
    *height = borderHeight;
}

// @fn 0x00613FB0 void(s0:b)
extern "C" void Movie_Pause_00613FB0(uint8_t pause)
{
    if (g_Movie_0079E708 != nullptr) {
        imp_BinkPause(g_Movie_0079E708, pause);
    }
}

// Ends the movie, if one is open: frees all that belongs to it and forgets held input.
// @fn 0x00613FD0 void()
extern "C" void Movie_Close_00613FD0()
{
    if (g_Movie_0079E708 == nullptr) {
        return;
    }
    imp_BinkClose(g_Movie_0079E708);
    g_Movie_0079E708 = nullptr;
    if (g_MovieTextures_0079E604 != nullptr) {
        BinkTextures_Destroy_006151B0(g_MovieTextures_0079E604);
        g_MovieTextures_0079E604 = nullptr;
    }
    if (g_MovieContext_0079E600 != nullptr) {
        BinkTextures_FreeContext_00614510(g_MovieContext_0079E600);
        g_MovieContext_0079E600 = nullptr;
    }
    imp_timeEndPeriod(1);
    NullStub_004E1150();  // an empty method of the subtitle text (0075FCB0)
    g_MoviePlaying_007064D4 = false;
    InputState_t_ClearSticks_0056F380(&g_InputState_0076BE7C);
    g_0076BE68 = 0.0f;
    g_MouseButtons_0076BE6C = 0;
    g_MouseDelta_0076BE64 = 0.0f;
    ClearKeyStates_004B0180();
}

// Creates the textures of the open movie and decodes its first frame into them.
// @fn 0x00614060 eax()
extern "C" int32_t Movie_CreateTextures_00614060()
{
    BinkTextureSet_t* textures =
        BinkTextures_Create_00615150(g_MovieContext_0079E600, g_Movie_0079E708->width, g_Movie_0079E708->height, 0,
                                     g_MovieTileSize_006DB7A4);
    if (textures == nullptr) {
        return 0;
    }
    if (g_MovieTextures_0079E604 != nullptr) {
        BinkTextures_Destroy_006151B0(g_MovieTextures_0079E604);
    }
    g_MovieTextures_0079E604 = textures;
    Movie_DecodeFrame_00613C50(g_Movie_0079E708, textures, 1, 1);
    return 1;
}

// Waits for the next frame's time and decodes it. Closes the movie after the last frame, or when
// the player skips it, which works from two seconds after the first update.
// Returns false when no movie is running any more.
// @fn 0x006140C0 al()
extern "C" bool Movie_Update_006140C0()
{
    if (g_Movie_0079E708 == nullptr) {
        return false;
    }
    while (imp_BinkWait(g_Movie_0079E708) != 0) {
    }
    Movie_DecodeFrame_00613C50(g_Movie_0079E708, g_MovieTextures_0079E604, 0, 0);
    bool finished = g_Movie_0079E708->frameNumber == g_Movie_0079E708->frames;

    void* platform = GamePlatform();
    uint32_t now = CallThis<uint32_t>(VFUNC(platform, kPlatform_GetTimeMs), platform);
    if (g_MovieSkipTime_0079E60C == 0) {
        g_MovieSkipTime_0079E60C = now + 2000;
    }
    UpdateInput_0056FDA0();
    bool skipped = IsSkipPressed_0056F2E0() != 0 && now > g_MovieSkipTime_0079E60C;
    if (skipped || finished) {
        Movie_Close_00613FD0();
        return false;
    }
    return true;
}

// ---- Textures a movie is decoded into -----------------------------------------------------------

// @fn 0x00614510 void(s0)
extern "C" void BinkTextures_FreeContext_00614510(BinkTexContext_t* context)
{
    if (context != nullptr) {
        free(context);
    }
}

// The next power of two, for sizes up to 1024 (anything above 512 gives 1024). 0 stays 0.
// @fn 0x00614530 eax(eax)
extern "C" uint32_t RoundUpPow2_00614530(uint32_t value)
{
    if (value <= 2) {
        return value;
    }
    uint32_t power = 4;
    while (power < value && power < 1024) {
        power *= 2;
    }
    return power;
}

// Draws a movie that fits in one texture.
// @fn 0x00614E80 void(s0,s1,s2,s3,s4,s5)
extern "C" void BinkTextures_DrawSingle_00614E80(BinkTextureSet_t* self, float x, float y, float scaleX, float scaleY,
                                                 float alpha)
{
    BinkTextures_SetDrawStates_00614770(self, alpha);
    CallStd<int32_t>(VFUNC(self->device, kDevice_SetTexture), self->device, 0, self->texture);
    BinkTextures_DrawQuad_00614630(self->device, x, y, scaleX, scaleY, self->width, self->height, alpha);
}

// @fn 0x006150B0 void(s0,s1,s2,s3,s4,s5)
extern "C" void BinkTextures_Draw_006150B0(BinkTextureSet_t* self, float x, float y, float scaleX, float scaleY,
                                           float alpha)
{
    if (self == nullptr) {
        return;
    }
    if (self->isSingle != 0) {
        BinkTextures_DrawSingle_00614E80(self, x, y, scaleX, scaleY, alpha);
    } else {
        BinkTextures_DrawTiled_00614C50(self, x, y, scaleX, scaleY, alpha);
    }
}

// Unlocks the texture locked last.
// @fn 0x00615130 void(s0)
extern "C" void BinkTextures_Unlock_00615130(BinkTextureSet_t* self)
{
    if (self == nullptr) {
        return;
    }
    void* texture;
    if (self->isSingle != 0) {
        texture = self->texture;
    } else {
        // lockIndex is already the next tile to lock.
        texture = ((void**)self->tiles)[(int32_t)self->lockIndex - 1];
    }
    CallStd<int32_t>(VFUNC(texture, kTexture_UnlockRect), texture, 0);
}

// Creates one texture if the size is a power of two or the card takes any size, else a set of tiles.
// @fn 0x00615150 eax(s0,s1,s2,s3,s4)
extern "C" BinkTextureSet_t* BinkTextures_Create_00615150(BinkTexContext_t* context, int32_t width, int32_t height,
                                                          int32_t hasAlpha, int32_t tileSize)
{
    bool isPow2 = RoundUpPow2_00614530(width) == (uint32_t)width && RoundUpPow2_00614530(height) == (uint32_t)height;
    if (isPow2 || context->nonPow2Supported != 0) {
        return BinkTextures_CreateSingle_00614FD0(context, width, height, hasAlpha, tileSize);
    }
    return BinkTextures_CreateTiled_00614860(context, width, height, hasAlpha, tileSize);
}

// Releases the textures and frees the set.
// @fn 0x006151B0 void(s0)
extern "C" void BinkTextures_Destroy_006151B0(BinkTextureSet_t* self)
{
    if (self == nullptr) {
        return;
    }
    if (self->isSingle != 0) {
        if (self->texture != nullptr) {
            CallStd<uint32_t>(VFUNC(self->texture, kUnknown_Release), self->texture);
        }
        free(self);
        return;
    }
    if (self->tiles == nullptr) {
        return;  // the original does not free the set here
    }
    for (uint32_t i = 0; i < self->numTiles; i++) {
        void* tile = ((void**)self->tiles)[i];
        if (tile != nullptr) {
            CallStd<uint32_t>(VFUNC(tile, kUnknown_Release), tile);
        }
    }
    self->tiles = nullptr;
    free(self);
}

// ---- DXUT callbacks -----------------------------------------------------------------------------

// Can the game run on this device? It needs blending on the back buffer format, a D24S8 depth
// buffer, a 32-bit desktop, vertex and pixel shaders 2.0 and real hardware.
// @fn 0x006151D0 al(s0,s1,s2,s3,s4)
extern "C" bool IsD3D9DeviceAcceptable_006151D0(void* caps, uint32_t adapterFormat, uint32_t backBufferFormat,
                                                word_t /*windowed*/, word_t /*context*/)
{
    // Fields of D3DCAPS9.
    const uint32_t& deviceType = AT(uint32_t, caps, 0x00);
    const uint32_t& adapter = AT(uint32_t, caps, 0x04);
    const uint32_t& vertexShaderVersion = AT(uint32_t, caps, 0xC4);
    const uint32_t& pixelShaderVersion = AT(uint32_t, caps, 0xCC);
    const uint32_t kShaderVersion2 = 0xFFFE0200;  // the original compares both with D3DVS_VERSION(2, 0)

    void* d3d = DXUTGetD3D9Object_0041E650();
    if (CallStd<int32_t>(VFUNC(d3d, kD3D9_CheckDeviceFormat), d3d, adapter, deviceType, adapterFormat,
                         (uint32_t)kD3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING, (uint32_t)kD3DRTYPE_TEXTURE,
                         backBufferFormat) < 0) {
        return false;
    }
    if (CallStd<int32_t>(VFUNC(d3d, kD3D9_CheckDeviceFormat), d3d, adapter, deviceType, adapterFormat,
                         (uint32_t)kD3DUSAGE_DEPTHSTENCIL, (uint32_t)kD3DRTYPE_SURFACE,
                         (uint32_t)kD3DFMT_D24S8) < 0) {
        return false;
    }
    if (adapterFormat != kD3DFMT_A8R8G8B8 && adapterFormat != kD3DFMT_X8R8G8B8) {
        return false;
    }
    if (vertexShaderVersion < kShaderVersion2 || pixelShaderVersion < kShaderVersion2) {
        return false;
    }
    return deviceType == kD3DDEVTYPE_HAL;
}

// Draws one frame. EndScene is called even when BeginScene failed. The back buffers are not flipped
// while a movie plays.
// @fn 0x00615360 void(s0,s1:2,s3,s4)
extern "C" void OnD3D9FrameRender_00615360(void* device, double /*time*/, float /*elapsedTime*/, word_t /*context*/)
{
    if (CallStd<int32_t>(VFUNC(device, kDevice_BeginScene), device) >= 0) {
        GameApp_PostRender_004DF5A0();
    }
    CallStd<int32_t>(VFUNC(device, kDevice_EndScene), device);
    if (!IsDeviceLostFlag_004B0340()) {
        CVideo_t_FlipBackBuffers_00606CC0();
    }
    UpdateDisplayMode_007D26C0();
}

// DXUT's pause callback: DXUTPause (004073A0) passes on its two flags, pause the time and pause the
// rendering. The game counts as paused if either is set. Only the low byte passed on is a flag.
// @fn 0x006153B0 void(s0,s1:b)
extern "C" void OnPause_006153B0(uint32_t pauseTimeWord, uint8_t pauseRendering)
{
    if (g_GameApp_0079E700 == nullptr) {
        return;
    }
    bool paused = (uint8_t)pauseTimeWord != 0 || pauseRendering != 0;
    if (g_GameApp_0079E700->app != nullptr) {
        OnFocusChange_004B0920((pauseTimeWord & 0xFFFFFF00u) | (paused ? 1u : 0u));
    }
}

// Asked by DXUT on Alt+Enter: may the window switch to or from full screen? Not while a movie plays.
// @fn 0x006153F0 al()
extern "C" bool CanToggleFullScreen_006153F0()
{
    if (g_GameApp_0079E700 != nullptr && g_GameApp_0079E700->app != nullptr) {
        return !IsDeviceLostFlag_004B0340();
    }
    return true;
}
