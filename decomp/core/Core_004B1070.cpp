// ShutdownLevel_004B1070.cpp - starting and ending a level, the per-frame clock update, and the constructor of
// a static data-block object.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"

// Virtuals of the platform object (CPCPlatform, vtable 0065B824).
enum PlatformVirtual {
    PLATFORM_UNKNOWN_0C = 0x0C,  // does nothing on PC
    PLATFORM_RESET_TIME = 0x10,
    PLATFORM_SYNC_TIME = 0x14,
};

// Script variables kept in the save file so a level can be continued.
enum {
    SAVED_GAME_GLOBALS_OFFSET = 0x55E58,
    SAVED_GAME_GLOBALS_SIZE = 0x400,
    SAVED_LEVEL_GLOBALS_OFFSET = 0x56258,
    SAVED_LEVEL_GLOBALS_SIZE = 0x2000,
};

// A data layout is a list of items of four words: (?), element size, (?), count.
// Its size in bytes is the sum of element size * count.
enum {
    LAYOUT_ITEM_WORDS = 4,
    DATA_LAYOUT_WORDS = 8,    // two items
    HEADER_LAYOUT_WORDS = 4,  // one item
};

extern "C" {
extern GameApp* g_GameApp_0079E700;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern CPlayer* g_Player_00789490;
extern CutsceneCamera_t g_CutsceneCamera_0077E640;
extern char g_CurrentLevelName_00694A30[];
extern bool g_RestartLevelRequested_006EC995;
extern int32_t g_ContinueSavedLevel_0075B71C;  // the save was made inside the level being started
extern uint8_t g_SavedGameGlobals_0078F710[];
extern uint8_t g_SavedLevelGlobals_0078D6F8[];
extern int32_t g_Unknown_007894A4;  // set when a level starts without a player

// Memory phases
extern uint16_t g_MemPhase_0076CEDC;
extern uint8_t g_MemPhaseFlag_006B324C;
extern uint8_t g_SavedMemPhaseFlag_0076CEFC;
extern int32_t g_HeapBytesAfterLevel_00788C44;

// Clock
extern uint32_t g_ClockFrameStartMs_006ECE48;
extern float g_TimeStep_006ECE54;  // the previous frame's g_FrameTime
extern uint32_t g_ClockPrevTimeMs_006ECE58;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern uint16_t g_FrameRandom_006ECE60;
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_ClockUnknown_006ECE74;  // frames since the clock was reset
extern uint32_t g_ClockLastMs_006ECE78;
extern uint32_t g_ClockOffsetMs_006ECE7C;
extern int32_t g_FixedStepActive_006ECE84;
extern int32_t g_Unknown_006ECE88;
extern float g_Unknown_006ECE8C;
extern int32_t g_FixedStepMs_00695034;
extern int32_t g_Paused_0078949C;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock

extern int32_t g_DataLayout_006A319C[DATA_LAYOUT_WORDS];      // 16 * 1 + 100 * 1 bytes
extern int32_t g_HeaderLayout_006A31BC[HEADER_LAYOUT_WORDS];  // 16 * 1 bytes

void Sub_005E87D0(word_t value);
void NullStub_004E1150();
Heap_t* GetHeap_00580E30();
void SetMemPhase1_00580930();
void SetMemPhase2_00580E80();
void Heap_t_BeginLevelPhase_005808F0(Heap_t* self);
void ReleaseHeapReserve_00580EC0();
word_t Mem_Alloc_00580ED0(word_t size);
word_t ReturnZero_004BDE80(word_t a1);
void Clock_t_Start_004B1820();
void Clock_t_ResetFrameCounters_007D2A70();
uint32_t Clock_t_GetElapsedMs_004B1840();
void CVermin_t_Init_005F0EA0();
void CVermin_t_Shutdown_005F0020();
void UnloadLevel_005C6DD0();
void Shutdown_005C5A80();
void Sub_00547650();
void FreeLevelData_005CB230();
void ClearStore_00523CE0();
void CutsceneCamera_t_Reset_00583B10(CutsceneCamera_t* self, bool force);
bool CColourRamp_t_SetDefaultRamp_00605DD0(const char* textureName, int32_t slice);
bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime);
void UnloadGuiPictures_0053DFA0(bool findTextures);
void CreateSceneCamera_005C3CB0();
int32_t CWeather_t_Init_005F5C60();
void CFogPatch_t_Reset_005E6780();
void CFogPatch_t_SnapToGround_005E81F0();
void SetWorld_005C31B0(word_t world);
int32_t LoadLevel_005C6670(const char* levelName);
uint8_t IsLevelDataLoaded_004B05F0();
void SetGlobalsSaved_005DF4E0(word_t saved);
void ResetLevelStats_0056A370();
void InitLevelManager_005E0370(const char* levelName, int32_t continueSavedLevel);
void ApplyControlSettingsToPlayer_0053E120();
HudManager_t* HudManager_t_GetInstance_0041CD6C();
void InitVision_004AA560();
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
void InitScreenFxGlobals_00522EB0();
void ResetAttackSlots_00494B50();
int32_t Random_00401000();
}
// @abi 0x005C6DD0 void()
// @abi 0x005C5A80 void()
// @abi 0x00583B10 void(ecx,s0:b)
// @abi 0x00605C90 al(s0,s1,s2)
// @abi 0x005F5C60 eax()
// @abi 0x005E81F0 void()
// @abi 0x005C6670 eax(s0)
// @abi 0x005E0370 void(s0,s1)
// @abi 0x004AA560 void()

static void CallPlatform(int32_t virtualOffset)
{
    void* platform = g_GameApp_0079E700->platform;
    CallThis<void>(VFUNC(platform, virtualOffset), platform);
}

// Unloads the level and everything that belongs to it, and restarts the clock.
// @fn 0x004B1070 void()
extern "C" void ShutdownLevel_004B1070()
{
    Sub_005E87D0(0);
    NullStub_004E1150();
    GetHeap_00580E30();  // SetMemPhase1 is a member function but does not use the heap
    SetMemPhase1_00580930();
    Clock_t_Start_004B1820();
    Clock_t_ResetFrameCounters_007D2A70();
    CVermin_t_Shutdown_005F0020();
    UnloadLevel_005C6DD0();
    Shutdown_005C5A80();
    Sub_00547650();
    CallPlatform(PLATFORM_SYNC_TIME);
    CallPlatform(PLATFORM_RESET_TIME);
    FreeLevelData_005CB230();
    ClearStore_00523CE0();
    CutsceneCamera_t_Reset_00583B10(&g_CutsceneCamera_0077E640, false);
    ReleaseHeapReserve_00580EC0();

    // Memory phase 3: between levels.
    Heap_t* heap = GetHeap_00580E30();
    uint8_t phaseFlag = g_MemPhaseFlag_006B324C;
    g_MemPhase_0076CEDC = 3;
    g_SavedMemPhaseFlag_0076CEFC = phaseFlag;
    g_MemPhaseFlag_006B324C = 0;
    g_HeapBytesAfterLevel_00788C44 = heap->currentBytes;

    // Never true: the tested function always returns 0.
    if (ReturnZero_004BDE80(1) != 0 || ReturnZero_004BDE80(2) != 0) {
        CallPlatform(PLATFORM_RESET_TIME);
        CallPlatform(PLATFORM_UNKNOWN_0C);
    }
}

// Loads the current level and sets everything up to play it. When the save was made inside this
// level, the saved script variables are put back first. Returns 0 if something failed to load.
// @fn 0x004B1110 eax()
extern "C" int32_t InitLevel_004B1110()
{
    CColourRamp_t_SetDefaultRamp_00605DD0("FE_colramps", 1);
    CColourRamp_t_SetRamp_00605C90(nullptr, 0, 0.0f);
    UnloadGuiPictures_0053DFA0(true);
    Heap_t_BeginLevelPhase_005808F0(GetHeap_00580E30());
    NullStub_004E1150();
    CreateSceneCamera_005C3CB0();
    Clock_t_Start_004B1820();
    Clock_t_ResetFrameCounters_007D2A70();
    if (CWeather_t_Init_005F5C60() == 0) {
        return 0;
    }

    CVermin_t_Init_005F0EA0();
    CFogPatch_t_Reset_005E6780();
    SetWorld_005C31B0(0);
    if (LoadLevel_005C6670(g_CurrentLevelName_00694A30) == 0) {
        return 0;
    }

    g_RestartLevelRequested_006EC995 = false;
    if (IsLevelDataLoaded_004B05F0() == 0) {
        return 0;
    }

    if (g_ContinueSavedLevel_0075B71C != 0) {
        uint8_t* save = (uint8_t*)g_SaveProfile_007604B0;
        memcpy(g_SavedGameGlobals_0078F710, save + SAVED_GAME_GLOBALS_OFFSET, SAVED_GAME_GLOBALS_SIZE);
        memcpy(g_SavedLevelGlobals_0078D6F8, save + SAVED_LEVEL_GLOBALS_OFFSET, SAVED_LEVEL_GLOBALS_SIZE);
        SetGlobalsSaved_005DF4E0(1);
    } else {
        ResetLevelStats_0056A370();
    }

    InitLevelManager_005E0370(g_CurrentLevelName_00694A30, g_ContinueSavedLevel_0075B71C);
    ApplyControlSettingsToPlayer_0053E120();
    HudManager_t_GetInstance_0041CD6C()->visible = true;
    g_Unknown_007894A4 = g_Player_00789490 == nullptr;
    InitVision_004AA560();
    CFogPatch_t_SnapToGround_005E81F0();
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
    InitScreenFxGlobals_00522EB0();
    GetHeap_00580E30();  // SetMemPhase2 is a member function but looks the heap up itself
    SetMemPhase2_00580E80();
    ResetAttackSlots_00494B50();
    return 1;
}

// Works out how long the last frame took (5 to 66 ms, or the fixed step) and moves the game's clocks on.
// Where a time runs backwards the differences are 1 ms short, as in the original.
// @fn 0x004B1870 void()
extern "C" void Clock_t_Tick_004B1870()
{
    uint32_t now = Clock_t_GetElapsedMs_004B1840() + g_ClockOffsetMs_006ECE7C;
    uint32_t start = g_ClockFrameStartMs_006ECE48;
    if (now < start) {
        now += 0xFFFFFFFFu - start;
    } else {
        now -= start;
    }

    uint32_t last = g_ClockLastMs_006ECE78;
    uint32_t delta = now < last ? last - now - 1 : now - last;
    g_FrameDeltaMs_006ECE5C = delta;

    if (g_FixedStepActive_006ECE84 != 0) {
        delta = g_FixedStepMs_00695034 < 0 ? 33 : (uint32_t)g_FixedStepMs_00695034;
    } else {
        g_Unknown_006ECE8C = 0.0f;
        g_Unknown_006ECE88 = 0;
        if (delta < 5) {
            delta = 5;
        } else if (delta > 66) {
            delta = 66;
        }
    }
    g_FrameDeltaMs_006ECE5C = delta;

    g_ClockUnknown_006ECE74++;
    g_TimeStep_006ECE54 = g_FrameTime_006ECE68;
    g_FrameTime_006ECE68 = (float)((double)delta / 1000.0);

    if (g_Paused_0078949C == 0) {
        if (!g_Unknown_0076E5B3) {
            g_GameTimeMs_006ECE6C += delta;
        }
        g_ClockPrevTimeMs_006ECE58 += delta;
    } else if (g_Unknown_0076E5B3) {
        g_ClockPrevTimeMs_006ECE58 += delta;
    }

    g_FrameRandom_006ECE60 = (uint16_t)Random_00401000();

    if (g_FrameDeltaMs_006ECE5C == 0) {
        char message[100];  // built but never shown
        sprintf(message, "time step is fucked: %d (curr game time = %d, last = %d)",
                g_FrameDeltaMs_006ECE5C, now, g_ClockLastMs_006ECE78);
    }
    g_ClockLastMs_006ECE78 = now;
}

// The static object at 006ECBC0. Only its constructor and destructor use it, so what the block of data
// was for is unknown.
struct LayoutBlock {
    uint8_t unk_0[0x64];
    float field_64;
    float field_68;
    float field_6C;
    float field_70;
    uint8_t unk_74[0x80];
    int32_t allocFailed;
    int32_t dataLayoutWords;
    int32_t headerLayoutWords;
    void* data;
    uint8_t unk_104[0xC];
    uint8_t field_110;
    uint8_t unk_111[0x3];
    int32_t dataSize;
    int32_t headerSize;
    int32_t* dataLayout;
    int32_t* headerLayout;
    // Working values of the size calculation
    int32_t wordIndex;
    int32_t elementSize;
    int32_t count;
    int32_t column;
    uint8_t unk_134[0x8];
    uint8_t key[10];  // (?)
    uint8_t unk_146[0x6];
    int32_t field_14C;
};
MH2_OFFSET(LayoutBlock, allocFailed, 0xF4);
MH2_OFFSET(LayoutBlock, data, 0x100);
MH2_OFFSET(LayoutBlock, field_110, 0x110);
MH2_OFFSET(LayoutBlock, dataSize, 0x114);
MH2_OFFSET(LayoutBlock, column, 0x130);
MH2_OFFSET(LayoutBlock, key, 0x13C);
MH2_OFFSET(LayoutBlock, field_14C, 0x14C);

// Takes the layout word at wordIndex into account and steps to the next one.
static void AddLayoutWord(LayoutBlock* self, const int32_t* layout, int32_t* size)
{
    int32_t column = self->column;
    if (column == 1) {  // element size
        self->elementSize = layout[self->wordIndex];
    }
    if (column == 3) {  // count
        int32_t count = layout[self->wordIndex];
        *size += self->elementSize * count;
        self->count = count;
    }
    self->column = column + 1;
    if (column + 1 >= LAYOUT_ITEM_WORDS) {
        self->column = 0;
    }
    self->wordIndex++;
}

// Constructs the object: works out the sizes of its two layouts and allocates the data block.
// @fn 0x0053D140 eax(ecx)
extern "C" LayoutBlock* Unknown_ctor_0053D140(LayoutBlock* self)
{
    static const uint8_t kKey[10] = {0x04, 0x85, 0x49, 0xC9, 0x2C, 0xA6, 0x66, 0x10, 0x1B, 0xC7};

    self->field_70 = 0.0f;
    self->field_6C = 0.0f;
    self->field_68 = 0.0f;
    self->field_64 = 0.0f;
    self->field_14C = 0;
    self->field_110 = 0;
    for (int32_t i = 0; i < 10; i++) {
        self->key[i] = kKey[i];
    }
    self->dataLayoutWords = DATA_LAYOUT_WORDS;
    self->headerLayoutWords = HEADER_LAYOUT_WORDS;

    self->column = 0;
    self->dataSize = 0;
    self->wordIndex = 0;
    do {
        AddLayoutWord(self, g_DataLayout_006A319C, &self->dataSize);
    } while (self->wordIndex < self->dataLayoutWords);

    self->column = 0;
    self->headerSize = 0;
    self->wordIndex = 0;
    do {
        AddLayoutWord(self, g_HeaderLayout_006A31BC, &self->headerSize);
    } while (self->wordIndex < HEADER_LAYOUT_WORDS);

    void* data = (void*)Mem_Alloc_00580ED0((word_t)self->dataSize);
    self->data = data;
    self->dataLayout = g_DataLayout_006A319C;
    self->headerLayout = g_HeaderLayout_006A31BC;
    self->allocFailed = data == nullptr;
    return self;
}
