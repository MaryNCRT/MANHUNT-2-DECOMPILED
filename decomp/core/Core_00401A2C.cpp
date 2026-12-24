// IsWithinThreeFrames_00401A2C.cpp - small core helpers: the game clock's globals, start-up and shutdown steps of CApp,
// string hashing, and constructors of static tables.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/String_t.h"

// Values of g_AppState_006EC990 used here.
enum AppState {
    APP_STATE_PLAYING = 4,
    APP_STATE_RESTART_LEVEL = 6,
    APP_STATE_LEVEL_END = 12,
};

// What DXUTGetDeviceSettings returns by value; only the field used here is named.
struct DXUTDeviceSettings {
    uint8_t unk_0[0x34];
    int32_t windowed;  // d3d9.pp.Windowed
    uint8_t unk_38[0x28];
};
MH2_SIZE(DXUTDeviceSettings, 0x60);

struct WordPair {
    word_t first;
    word_t second;
};

// One cell of the path graph grid and of the entity grid.
struct GridBucket {
    word_t items;
    int32_t field_4;
    int32_t field_8;
    int32_t field_C;
    int32_t field_10;
    int32_t field_14;  // not set by the constructors
};
MH2_SIZE(GridBucket, 0x18);

struct InstanceStoreBucket {
    word_t field_0;
    word_t field_4;
    int32_t field_8;  // starts at -1
    uint8_t field_C;
    uint8_t pad_D[3];
};
MH2_SIZE(InstanceStoreBucket, 0x10);

struct MapBucket {
    word_t field_0;
    word_t field_4;
    word_t field_8;
    word_t field_C;  // not set by the constructors
};
MH2_SIZE(MapBucket, 0x10);

extern "C" {
// Clock
extern uint32_t g_ClockStartMs_006ECE4C;
extern int32_t g_ClockFrameStartMs_006ECE48;
extern int32_t g_ClockPrevTimeMs_006ECE58;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_FrameTime_006ECE68;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_ClockUnknown_006ECE74;
extern uint32_t g_ClockLastMs_006ECE78;
extern int32_t g_ClockOffsetMs_006ECE7C;
extern int32_t g_FixedStepRequested_006ECE80;
extern int32_t g_FixedStepActive_006ECE84;
extern int32_t g_FixedStepMs_00695034;
extern uint32_t g_AiFrameCounter_0075F71C;

// Application
extern uint8_t* g_GameApp_0079E700;  // +0xC: the platform timer
extern int32_t g_AppState_006EC990;
extern uint8_t g_RestartLevelRequested_006EC995;
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_CutsceneRunning_0078D584;
extern CPlayer* g_Player_00789490;
extern int32_t g_MenuFrames_00789450;
extern bool g_Fullscreen_007604D4;
extern void* g_LoadingTextures_00759524;
extern float g_MouseDelta_0076BE64;
extern float g_0076BE68;
extern int32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern uint8_t g_AudioPauseRequested_00696EF0;
extern uint8_t g_DMAudio_00696ED8[];
extern uint8_t g_ModelList_006ECE38[];
extern uint8_t g_SubtitleText_0075FCB0[];
extern uint8_t g_TextTable_0075FCA0[];
extern uint8_t g_TextTable_0075FCA8[];
extern uint8_t g_TextTable_0075FCB4[];
extern uint8_t g_TextTable_0075FCBC[];
extern const char* g_ModelPathA_00759744;
extern const char* g_ModelPathB_007596B4;
extern const char* g_FxPath_007597EC;

// Tables
extern uint8_t g_EmptyString_00797F4C[];
extern uint32_t g_Crc32Table_006B22E0[256];
extern int32_t g_Table_006CDA00[];
extern GridBucket g_GraphGridBuckets_006DEAF4[1024];
extern GridBucket g_EntityGridBuckets_00706524[1024];
extern InstanceStoreBucket g_InstanceStoreBuckets_00758874[128];
extern MapBucket g_MapBuckets_00759324[16];
extern MapBucket g_HeliPathMapBuckets_00759424[16];
extern float g_0068839C;
extern float g_006883A8;
extern float g_AnimTranslationScale_0069447C;
extern float g_MeleeDropDistanceSquared_006E7B1C;
extern float g_GunDropDistanceSquared_006E7B18;
extern float g_InvAnimTranslationScale_006EB578;
extern uint8_t g_006ECBC0[];
}

// @abi 0x005BC3D0 eax(ecx,s0,s1)
extern "C" int32_t ModelList_t_Load_005BC3D0(void* self, const char* pathA, const char* pathB);
// @abi 0x005BC270 void(ecx)
extern "C" void Sub_005BC270(void* modelList);
// @abi 0x005BC330 void(ecx)
extern "C" void ModelList_t_Unload_005BC330(void* self);
// @abi 0x00572B40 eax(s0)
extern "C" int32_t Fx_t_Init_00572B40(const char* projectPath);
// @abi 0x00572B70 void()
extern "C" void Fx_t_Exit_00572B70();
// @abi 0x00606F50 al()
extern "C" bool CVideo_t_ApplyPendingMode_00606F50();
// @abi 0x005C3A70 void()
extern "C" void SetGameViewWindow_005C3A70();
// @abi 0x00562DF0 eax()
extern "C" MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00562AB0 void(ecx)
extern "C" void MenuManager_t_RealignPages_00562AB0(MenuManager_t* self);
// @abi 0x00561C00 void(ecx)
extern "C" void MenuManager_t_LoadStaticTextures_00561C00(MenuManager_t* self);
// @abi 0x007A6F00 eax(s0)
extern "C" DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);
// @abi 0x004B0340 al()
extern "C" uint8_t IsDeviceLostFlag_004B0340();
// @abi 0x00613FB0 void(s0:b)
extern "C" void Movie_Pause_00613FB0(uint8_t pause);
// @abi 0x00613FD0 eax()
extern "C" int32_t Movie_Close_00613FD0();
// @abi 0x0056B2C0 void(ecx,s0:b)
extern "C" void CSubtitleText_SetPaused_0056B2C0(void* self, uint8_t paused);
// @abi 0x005981B0 eax(ecx)
extern "C" int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005C4520 void(s0:b)
extern "C" void OpenPauseMenu_005C4520(bool openPage);
// @abi 0x005C3BD0 eax(s0)
extern "C" word_t SetPaused_005C3BD0(word_t paused);
// @abi 0x004B0180 void()
extern "C" void ClearKeyStates_004B0180();
// @abi 0x0056F380 void(ecx)
extern "C" void InputState_t_ClearSticks_0056F380(InputState_t* self);
// @abi 0x007D5660 void(ecx,s0,s1)
extern "C" void cDMAudio_SetFocusMute_007D5660(void* self, uint32_t a1, uint32_t a2);
// @abi 0x0053DF70 eax()
extern "C" int32_t LoadGuiPictures_0053DF70();
// @abi 0x004B1110 eax()
extern "C" int32_t InitLevel_004B1110();
// @abi 0x004B1470 eax()
extern "C" int32_t CApp_ProcessState_004B1470();
// @abi 0x005CA550 void(s0,s1)
extern "C" void TextureDictionary_t_Destroy_005CA550(void* dictionary, int32_t a2);
// @abi 0x004B1070 void()
extern "C" void ShutdownLevel_004B1070();
// @abi 0x0056AC20 void(ecx)
extern "C" void TextTable_t_Free_0056AC20(void* self);
// @abi 0x005F4530 void()
extern "C" void CEffectManager_t_Shutdown_005F4530();
// @abi 0x005DF4B0 void()
extern "C" void DestroyGameManager_005DF4B0();
// @abi 0x005DF170 void()
extern "C" void UnloadAllPrograms_005DF170();
// @abi 0x004C53C0 void()
extern "C" void cDMAudio_Terminate_004C53C0();
// @abi 0x005B8D00 eax()
extern "C" void* CharDamage_t_GetInstance_005B8D00();
// @abi 0x005B9700 void()
extern "C" void CharDamage_t_Shutdown_005B9700();
// @abi 0x00589100 eax()
extern "C" word_t ShutdownTextOverlays_00589100();
// @abi 0x00608700 void()
extern "C" void CIm_t_Shutdown_00608700();
// @abi 0x004E1150 void()
extern "C" void NullStub_004E1150();
// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);

extern "C" void StaticDtorGraphGridBuckets_006357F0();
extern "C" void StaticDtorEntityGridBuckets_00635CE0();
extern "C" void StaticDtorEntityInstanceStore_00635F00();
extern "C" void StaticDtor_00635F60();
extern "C" void StaticDtor_00635F70();
extern "C" void StaticDtorHeliPathMap_00635F80();

// 1 while the frame number stored at +0x1B0 is at most 3 frames behind the AI frame counter.
// @fn 0x00401A2C eax(ecx)
extern "C" uint32_t IsWithinThreeFrames_00401A2C(void* self)
{
    return AT(uint32_t, self, 0x1B0) + 3 >= g_AiFrameCounter_0075F71C;
}

// Reads word 0x1A0 of the object at +0xB4, or 0 without one.
// @fn 0x0040224C eax(ecx)
extern "C" word_t GetLinkedField1A0_0040224C(void* self)
{
    void* linked = AT(void*, self, 0xB4);
    if (!linked) {
        return 0;
    }
    return AT(word_t, linked, 0x1A0);
}

// Reads flag bit 1 of the object at +0x14, or 0 without one.
// @fn 0x004041B3 eax(ecx)
extern "C" uint32_t GetLinkedFlag1_004041B3(void* self)
{
    void* linked = AT(void*, self, 0x14);
    if (!linked) {
        return 0;
    }
    return (AT(uint32_t, linked, 4) >> 1) & 1;
}

// Game time in seconds.
// @fn 0x00414DA0 st0()
extern "C" float GetGameTimeSeconds_00414DA0()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// Length of the current frame, never zero or negative.
// @fn 0x004892F0 st0()
extern "C" float GetFrameDelta_004892F0()
{
    float delta = g_FrameTime_006ECE68;
    return delta > 0.0f ? delta : 0.0001f;
}

// Switches the application to the "restart level" state if that was asked for.
// @fn 0x004B0250 void()
extern "C" void EnterStateLevelRestart_004B0250()
{
    if (g_RestartLevelRequested_006EC995) {
        g_AppState_006EC990 = APP_STATE_RESTART_LEVEL;
        g_RestartLevelRequested_006EC995 = 0;
    }
}

// Loads the model list from the two configured paths.
// @fn 0x007D2570 void()
extern "C" void Paths_SetupFromGlobals_007D2570()
{
    char pathA[80];
    char pathB[80];
    sprintf(pathA, "%s", g_ModelPathA_00759744);
    sprintf(pathB, "%s", g_ModelPathB_007596B4);
    ModelList_t_Load_005BC3D0(g_ModelList_006ECE38, pathA, pathB);
    Sub_005BC270(g_ModelList_006ECE38);
}

// Starts the effects system with the configured path.
// @fn 0x007D2640 void()
extern "C" void InitFromPathGlobal_007D2640()
{
    char path[80];
    sprintf(path, "%s", g_FxPath_007597EC);
    Fx_t_Init_00572B40(path);
}

// Applies a pending video mode change, then notes whether the game runs fullscreen.
// @fn 0x007D26C0 void()
extern "C" void UpdateDisplayMode_007D26C0()
{
    if (CVideo_t_ApplyPendingMode_00606F50()) {
        SetGameViewWindow_005C3A70();
        MenuManager_t_RealignPages_00562AB0(MenuManager_t_GetInstance_00562DF0());
    }
    DXUTDeviceSettings result;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&result);
    g_Fullscreen_007604D4 = settings.windowed == 0;
}

// The window lost (paused) or regained the focus: pauses movies, subtitles, game and sound, and
// forgets held input when the focus is back. Only the low byte of the argument is a flag.
// @fn 0x004B0920 void(s0)
extern "C" void OnFocusChange_004B0920(uint32_t pausedWord)
{
    MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
    uint8_t paused = (uint8_t)pausedWord;

    // Nothing to pause when the menu is already open over a running level.
    if (!AT(uint8_t, &menu->active, 0) || g_AppState_006EC990 != APP_STATE_PLAYING) {
        if (IsDeviceLostFlag_004B0340()) {
            Movie_Pause_00613FB0(paused);
            CSubtitleText_SetPaused_0056B2C0(g_SubtitleText_0075FCB0, paused);
        }
        if (paused && g_AppState_006EC990 == APP_STATE_PLAYING && g_CutsceneRunning_0078D584 == 0 && g_InputEnabled_006B17C4 != 0 &&
            g_Player_00789490 && !CPlayer_IsExecuting_005981B0(g_Player_00789490)) {
            OpenPauseMenu_005C4520(true);
        }
        SetPaused_005C3BD0(paused);
    }
    if (!paused) {
        ClearKeyStates_004B0180();
        InputState_t_ClearSticks_0056F380(&g_InputState_0076BE7C);
        g_0076BE68 = 0.0f;
        g_MouseDelta_0076BE64 = 0.0f;
        g_MouseButtons_0076BE6C = 0;
        g_MenuFrames_00789450 = 0;
    }
    g_AudioPauseRequested_00696EF0 = paused;
    cDMAudio_SetFocusMute_007D5660(g_DMAudio_00696ED8, paused, paused);
}

// Loads the menu pictures and textures, then lets the current page know (virtual 0x2C).
// @fn 0x004B1100 void()
extern "C" void LoadFrontendResources_004B1100()
{
    LoadGuiPictures_0053DF70();
    MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
    MenuManager_t_LoadStaticTextures_00561C00(menu);
    void* page = menu->currentPage;
    if (page) {
        CallThis<void>(VFUNC(page, 0x2C), page);
    }
}

// Loads the level and starts playing it; false if the level could not be loaded.
// @fn 0x007D2A00 al()
extern "C" bool CApp_StartLevel_007D2A00()
{
    if (!InitLevel_004B1110()) {
        return false;
    }
    g_AppState_006EC990 = APP_STATE_PLAYING;
    CApp_ProcessState_004B1470();
    if (g_LoadingTextures_00759524) {
        TextureDictionary_t_Destroy_005CA550(g_LoadingTextures_00759524, 0);
        g_LoadingTextures_00759524 = nullptr;
    }
    return true;
}

// Shuts every subsystem down, leaving the level or the level-end movie first.
// @fn 0x004B13E0 void()
extern "C" void CApp_Shutdown_004B13E0()
{
    if (g_AppState_006EC990 == APP_STATE_PLAYING) {
        ShutdownLevel_004B1070();
    } else if (g_AppState_006EC990 == APP_STATE_LEVEL_END) {
        Movie_Close_00613FD0();
        TextTable_t_Free_0056AC20(g_TextTable_0075FCBC);
        TextTable_t_Free_0056AC20(g_TextTable_0075FCB4);
    }
    ModelList_t_Unload_005BC330(g_ModelList_006ECE38);
    CEffectManager_t_Shutdown_005F4530();
    DestroyGameManager_005DF4B0();
    UnloadAllPrograms_005DF170();
    TextTable_t_Free_0056AC20(g_TextTable_0075FCA8);
    TextTable_t_Free_0056AC20(g_TextTable_0075FCA0);
    cDMAudio_Terminate_004C53C0();
    Fx_t_Exit_00572B70();
    CharDamage_t_GetInstance_005B8D00();
    CharDamage_t_Shutdown_005B9700();
    ShutdownTextOverlays_00589100();
    CIm_t_Shutdown_00608700();
    NullStub_004E1150();
}

// Makes the clock advance 5 ms per step.
// @fn 0x004B17C0 void()
extern "C" void Clock_t_EnableFixedStep_004B17C0()
{
    if (!g_FixedStepRequested_006ECE80) {
        g_FixedStepRequested_006ECE80 = 1;
        g_FixedStepActive_006ECE84 = 1;
        g_FixedStepMs_00695034 = 5;
    }
}

// @fn 0x004B17F0 void()
extern "C" void Clock_t_DisableFixedStep_004B17F0()
{
    if (g_FixedStepRequested_006ECE80) {
        g_FixedStepRequested_006ECE80 = 0;
        g_FixedStepActive_006ECE84 = 0;
    }
}

// The platform timer's current time in milliseconds (virtual 4).
static uint32_t GetPlatformTimeMs()
{
    void* timer = AT(void*, g_GameApp_0079E700, 0xC);
    return CallThis<uint32_t>(VFUNC(timer, 4), timer);
}

// Restarts the clock from now.
// @fn 0x004B1820 void()
extern "C" void Clock_t_Start_004B1820()
{
    uint32_t now = GetPlatformTimeMs();
    g_ClockStartMs_006ECE4C = now;
    g_ClockLastMs_006ECE78 = now;
}

// Milliseconds since Clock_t_Start. After the timer wraps the result is 1 ms short, as in the original.
// @fn 0x004B1840 eax()
extern "C" uint32_t Clock_t_GetElapsedMs_004B1840()
{
    uint32_t now = GetPlatformTimeMs();
    uint32_t start = g_ClockStartMs_006ECE4C;
    if (now < start) {
        return now + (0xFFFFFFFFu - start);
    }
    return now - start;
}

// Sets the frame times to now, with a frame length of 1 ms.
// @fn 0x007D2A70 void()
extern "C" void Clock_t_ResetFrameCounters_007D2A70()
{
    uint32_t now = Clock_t_GetElapsedMs_004B1840() + (uint32_t)g_ClockOffsetMs_006ECE7C;
    g_ClockUnknown_006ECE74 = 0;
    g_ClockFrameStartMs_006ECE48 = (int32_t)now;
    g_GameTimeMs_006ECE6C = now + 1;
    g_ClockPrevTimeMs_006ECE58 = (int32_t)(now + 1);
    g_FrameDeltaMs_006ECE5C = 1;
}

// Compiler helper: copy-constructs `count` elements of `stride` bytes.
// @fn 0x004B2000 void(s0,s1,s2,s3,s4)
extern "C" void CopyConstructArray_004B2000(uint8_t* dest, uint8_t* source, int32_t stride, int32_t count,
                                            void* copyConstructor)
{
    while (--count >= 0) {
        CallThis<void>(copyConstructor, dest, source);
        dest += stride;
        source += stride;
    }
}

// CRC-32 of the text in lower case; `table` is the object's 256-entry table.
// @fn 0x007D8610 eax(ecx,s0)
extern "C" uint32_t Crc32NoCase_007D8610(const uint32_t* table, const char* text)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (; *text; text++) {
        uint32_t c = (uint32_t)tolower((signed char)*text);
        crc = (crc >> 8) ^ table[(c ^ crc) & 0xFF];
    }
    return ~crc;
}

// Index of the first occurrence of `pattern` in `text`, or -1.
// @fn 0x004D0110 eax(s0,s1)
extern "C" int32_t FindSubstring_004D0110(const char* text, const char* pattern)
{
    int32_t textLength = (int32_t)strlen(text);
    int32_t patternLength = (int32_t)strlen(pattern);
    int32_t positions = textLength - patternLength + 1;
    for (int32_t start = 0; start < positions; start++) {
        int32_t matched = 0;
        while (matched < patternLength && text[start + matched] == pattern[matched]) {
            matched++;
        }
        if (matched == patternLength) {
            return start;
        }
    }
    return -1;
}

// The larger of two floats (b if either is not a number).
// @fn 0x004D0DA0 st0(s0,s1)
extern "C" float Float_Max_004D0DA0(float a, float b)
{
    return b < a ? a : b;
}

// Copy-constructs a two-word value at `dest` (placement new, so null is allowed).
// @fn 0x004EA650 void(s0,s1)
extern "C" void CopyPair_004EA650(WordPair* dest, const WordPair* source)
{
    if (dest) {
        dest->first = source->first;
        dest->second = source->second;
    }
}

// Length of the current frame in milliseconds, at least 1.
// @fn 0x004F79B0 eax()
extern "C" uint32_t GetFrameDeltaMs_004F79B0()
{
    uint32_t delta = g_FrameDeltaMs_006ECE5C;
    return delta ? delta : 1;
}

// Frees the text if the string owns a buffer.
// @fn 0x005FDB40 void(ecx)
extern "C" void String_t_Dtor_005FDB40(String_t* self)
{
    if (self->capacity != 0) {
        Mem_Free_00580EF0(self->text);
        self->text = (char*)g_EmptyString_00797F4C;
        self->length = 0;
        self->capacity = 0;
    }
}

// CRC-32 of the text in upper case, without the final inversion.
// @fn 0x0057A190 eax(s0)
extern "C" uint32_t UppercaseCrc32_0057A190(const char* text)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (; *text; text++) {
        uint32_t c = (uint32_t)toupper((signed char)*text);
        crc = (crc >> 8) ^ g_Crc32Table_006B22E0[(c ^ crc) & 0xFF];
    }
    return crc;
}

// Hash of the text in upper case (hash * 33 + character); 0 for null.
// @fn 0x005890A0 eax(s0)
extern "C" uint32_t HashStringUpper_005890A0(const char* text)
{
    uint32_t hash = 0;
    if (text) {
        for (; *text; text++) {
            signed char c = (signed char)*text;
            if (c >= 'a' && c <= 'z') {
                c -= 'a' - 'A';
            }
            hash = hash * 33 + (uint32_t)(int32_t)c;
        }
    }
    return hash;
}

// Looks a value up for the quick time event game.
// @fn 0x00589B20 eax(s0)
extern "C" int32_t GetTableValue_6CDA00_00589B20(int32_t index)
{
    return g_Table_006CDA00[index];
}

static void ConstructGridBuckets(GridBucket* buckets)
{
    for (int32_t i = 0; i < 1024; i++) {
        buckets[i].items = 0;
        buckets[i].field_4 = 0;
        buckets[i].field_8 = 0;
        buckets[i].field_C = 0;
        buckets[i].field_10 = 0;
    }
}

static void ConstructMapBuckets(MapBucket* buckets)
{
    for (int32_t i = 0; i < 16; i++) {
        buckets[i].field_0 = 0;
        buckets[i].field_4 = 0;
        buckets[i].field_8 = 0;
    }
}

// Static constructor of the path graph's grid.
// @fn 0x006329C0 void()
extern "C" void StaticInit_6329C0_006329C0()
{
    ConstructGridBuckets(g_GraphGridBuckets_006DEAF4);
    atexit(StaticDtorGraphGridBuckets_006357F0);
}

// @fn 0x00632B70 void()
extern "C" void StaticInit_632B70_00632B70()
{
    g_MeleeDropDistanceSquared_006E7B1C = (float)((double)g_0068839C * g_0068839C);
}

// @fn 0x00632B80 void()
extern "C" void StaticInit_632B80_00632B80()
{
    g_GunDropDistanceSquared_006E7B18 = (float)((double)g_006883A8 * g_006883A8);
}

// @fn 0x00632D80 void()
extern "C" void StaticInit_632D80_00632D80()
{
    g_InvAnimTranslationScale_006EB578 = (float)(1.0 / (double)g_AnimTranslationScale_0069447C);
}

// Static constructor of the entity grid.
// @fn 0x00633240 void()
extern "C" void StaticInit_633240_00633240()
{
    ConstructGridBuckets(g_EntityGridBuckets_00706524);
    atexit(StaticDtorEntityGridBuckets_00635CE0);
}

// Static constructor of the entity instance store.
// @fn 0x00633510 void()
extern "C" void StaticInit_633510_00633510()
{
    for (int32_t i = 0; i < 128; i++) {
        InstanceStoreBucket* bucket = &g_InstanceStoreBuckets_00758874[i];
        bucket->field_0 = 0;
        bucket->field_4 = 0;
        bucket->field_8 = -1;
        bucket->field_C = 0;
    }
    atexit(StaticDtorEntityInstanceStore_00635F00);
}

// Only registers a static object's destructor.
// @fn 0x00633580 void()
extern "C" void StaticInit_633580_00633580()
{
    atexit(StaticDtor_00635F60);
}

// @fn 0x00633590 void()
extern "C" void StaticInit_633590_00633590()
{
    ConstructMapBuckets(g_MapBuckets_00759324);
    atexit(StaticDtor_00635F70);
}

// Static constructor of the helicopter path map.
// @fn 0x006335C0 void()
extern "C" void StaticInit_6335C0_006335C0()
{
    ConstructMapBuckets(g_HeliPathMapBuckets_00759424);
    atexit(StaticDtorHeliPathMap_00635F80);
}

// Static destructor of the object at 006ECBC0: frees its buffer unless +0xF4 is set.
// @fn 0x00635A80 void()
extern "C" void StaticDtor_6ECBC0_00635A80()
{
    if (AT(int32_t, g_006ECBC0, 0xF4) == 0) {
        Mem_Free_00580EF0(AT(void*, g_006ECBC0, 0x100));
    }
}
