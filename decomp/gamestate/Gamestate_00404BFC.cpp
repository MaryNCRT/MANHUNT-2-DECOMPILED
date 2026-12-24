// Level statistics and rating, the save profile owned by CMhGlobalData, and the gameplay
// counters (executions, kills, time, violence) that fire a script event at a random threshold.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/FlagSet20_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/ShuffleCounter_t.h"

struct CEntity;

constexpr int32_t kNumLevelRecords = 128;
constexpr int32_t kNumParTimes = 16;
constexpr uint32_t kNumLevelFlags = 20;
constexpr int32_t kNoMaximum = 0xFFFF;       // ShuffleCounter_t::max when the counter never fires
constexpr int32_t kNoEvent = 0x68;           // first invalid event id: TriggerEntityEvent ignores it
constexpr int8_t kThresholdUsed = -1;        // the hint of this threshold was already given
constexpr int8_t kThresholdNeedsGore = -2;   // see GetExecutionHint

// One weapon the player carried into the level.
struct SavedWeapon {
    char name[0x18];
    char attachment[0x18];
    int32_t ammo;
    int32_t unk_34;
};
MH2_SIZE(SavedWeapon, 0x38);

// SaveProfile_t has 128 of these from offset 0x104.
struct LevelRecord {
    bool completed;
    int32_t stars;
    SavedWeapon weapons[6];
};
MH2_OFFSET(LevelRecord, stars, 0x4);
MH2_OFFSET(LevelRecord, weapons, 0x8);
MH2_SIZE(LevelRecord, 0x158);

extern "C" {
extern SaveProfile_t* g_SaveProfile_007604B0;
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_LevelMinutes_0075CD14;
extern int32_t g_LevelSeconds_0075CD18;
extern const int32_t g_LevelParTimes_00667248[kNumParTimes];
extern int32_t g_HunterCount_0075F760;
extern int32_t g_HunterCount2_0075F75C;
extern bool g_CanSave_0075F758;
extern int32_t g_MaxViolence_0075F764;
extern int32_t g_LevelOutcome_006D3830;
extern uint8_t g_GoalKeys_0075C7F0[120];
extern int32_t g_SavedPlayTime_0076E458;
extern int32_t g_0077B3F4;
extern FlagSet20_t g_LevelFlags_0078D660;

extern uint8_t vt_CMhGlobalData_00667378[];
extern uint8_t* g_GameApp_0079E700;
extern char g_LanguageLetter_006A9982;
extern CText g_LevelText_0075FC88;
extern CText g_GlobalText_0075FC9C;
extern int32_t g_MaxLightQuality_006A9CF4;

extern uint32_t g_GameTimeMs_006ECE6C;
extern bool g_ExecutionTimeValid_0076E5B2;
extern float g_ExecutionStartSeconds_0076E5D0;
extern uint32_t g_ExecutionStartMs_0076E5D4;

extern float g_LastTime_0077B3F8;
extern int32_t g_GoryExecutionDone_0077B400;
extern int32_t g_ExecutionAtThreshold_0077B404;
// Totals at which the director speaks up, picked by RandomiseThresholds.
extern int8_t g_ExecutionThresholds_0077B408[3];
extern int8_t g_KillThresholds_0077B40B[3];
extern int8_t g_TimeThresholds_0077B40E[3];
extern int8_t g_EventThresholds_0077B411[5];

extern ShuffleCounter_t g_0077B418;
extern ShuffleCounter_t g_KillCounter_0077B434;
extern ShuffleCounter_t g_EnvironmentExecutionCounter_0077B450;
extern ShuffleCounter_t g_EventCounter_0077B46C;
extern ShuffleCounter_t g_TimeCounter_0077B488;
extern ShuffleCounter_t g_ExecutionCounter_0077B4A4;
extern ShuffleCounter_t g_ViolenceCounter_0077B4C0;

// @abi 0x00547CC0 eax()
int32_t SaveProfile_t_GetDifficulty_00547CC0();
// @abi 0x0056A350 eax(s0)
int32_t GetLevelStars_0056A350(int32_t level);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x00547D80 void(s0)
void SetSubtitles_00547D80(int32_t on);
// @abi 0x0056AC20 void(ecx)
void TextTable_t_Free_0056AC20(void* table);
// @abi 0x0056B3F0 void(ecx)
void CText_LoadLevelText_0056B3F0(CText* self);
// @abi 0x0056B340 eax(ecx)
int32_t CText_LoadGlobal_0056B340(CText* self);
// @abi 0x005B3370 void()
void RandomiseThresholds_005B3370();
// @abi 0x0041CA06 eax()
word_t Goals_RequestRefresh_0041CA06();
// @abi 0x005D1060 void(ecx)
void FlagSet20_t_Clear_005D1060(FlagSet20_t* self);
// @abi 0x0056BEC0 void(ecx)
void CMhGlobalData_ApplySettingsLanguage_0056BEC0(CMhGlobalData* self);
// @abi 0x004E08D0 eax()
int32_t ReturnZero_004E08D0();
// @abi 0x007A6A10 eax()
uint8_t* DXUTGetD3D9DeviceCaps_007A6A10();
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x005B35E0 void(ecx,s0,s1)
void ShuffleCounter_t_SetRange_005B35E0(ShuffleCounter_t* self, int32_t min, int32_t max);

// Defined further down.
void FlagSet20_t_Set_005D10A0(FlagSet20_t* self, uint32_t index);
}

static SaveProfile_t* Profile(CMhGlobalData* self)
{
    return (SaveProfile_t*)self->profile;
}

static LevelRecord* LevelRecords(SaveProfile_t* profile)
{
    return &AT(LevelRecord, profile, 0x104);
}

static float GameTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// The widescreen option of the current profile.
// @fn 0x00404BFC eax()
extern "C" int32_t SaveProfile_t_GetWidescreen_00404BFC()
{
    return g_SaveProfile_007604B0->widescreen;
}

// Splits the level time into the minutes and seconds the result screen shows.
// @fn 0x00549250 void(s0)
extern "C" void SetLevelTime_00549250(uint32_t milliseconds)
{
    uint32_t seconds = milliseconds / 1000;
    g_LevelMinutes_0075CD14 = seconds / 60;
    g_LevelSeconds_0075CD18 = seconds % 60;
}

// Time to beat for a bonus star on the current level; 0 when the level has none.
// @fn 0x0056A330 eax()
extern "C" int32_t GetLevelParTime_0056A330()
{
    if (g_LevelNumber_006ECBA0 < kNumParTimes) {
        return g_LevelParTimes_00667248[g_LevelNumber_006ECBA0];
    }
    return 0;
}

// Clears the hunter counts, the save permission and the profile's copy of the goals.
// @fn 0x0056A370 void()
extern "C" void ResetLevelStats_0056A370()
{
    g_HunterCount_0075F760 = 0;
    g_HunterCount2_0075F75C = 0;
    g_CanSave_0075F758 = false;
    memset(g_SaveProfile_007604B0->goals, 0, sizeof(g_SaveProfile_007604B0->goals));
}

// Clears every level record: completion, stars and the weapons carried in.
// @fn 0x0056A3C0 void()
extern "C" void ResetLevelRecords_0056A3C0()
{
    for (int32_t level = 0; level < kNumLevelRecords; level++) {
        LevelRecord* record = &LevelRecords(g_SaveProfile_007604B0)[level];
        record->completed = false;
        record->stars = 0;
        for (SavedWeapon& weapon : record->weapons) {
            weapon.name[0] = 0;
            weapon.attachment[0] = 0;
            weapon.ammo = 0;
        }
    }
    // The original stores this eight times, an unrolled loop over the same field.
    for (int32_t i = 0; i < 8; i++) {
        g_SaveProfile_007604B0->currentLevel = -1;
    }
}

// Counts a hunter created in the level.
// @fn 0x0056A5B0 void()
extern "C" void IncrementHunterCount_0056A5B0()
{
    if (g_LevelOutcome_006D3830 != 4) {
        g_HunterCount_0075F760++;
    }
}

// Script override: the total, and the total minus the second argument (at most the total).
// @fn 0x0056A5D0 void(s0,s1)
extern "C" void SetHunterCounts_0056A5D0(int32_t total, int32_t remaining)
{
    if (remaining > total) {
        remaining = total;
    }
    g_HunterCount_0075F760 = total;
    g_HunterCount2_0075F75C = total - remaining;
}

// @fn 0x0056A5F0 void()
extern "C" void IncrementSecondHunterCount_0056A5F0()
{
    if (g_LevelOutcome_006D3830 != 4) {
        g_HunterCount2_0075F75C++;
    }
}

// Rates the level: up to 3 stars for violence, one for beating the par time and one for
// playing on hardcore. A negative time asks for the stars already stored.
// @fn 0x0056A840 eax(s0)
extern "C" int32_t CalcLevelStars_0056A840(int32_t levelTime)
{
    if (levelTime < 0) {
        return GetLevelStars_0056A350(g_LevelNumber_006ECBA0);
    }

    int32_t bonus = 0;
    if (SaveProfile_t_GetDifficulty_00547CC0() == 1) {
        bonus = 1;
    }
    if (levelTime < GetLevelParTime_0056A330()) {
        bonus++;
    }

    int32_t maxViolence = g_MaxViolence_0075F764;
    if (maxViolence == 0) {
        maxViolence = g_HunterCount_0075F760 * 3;
    }
    // Rounded to the nearest star. Divides by zero in a level without hunters, as the original does.
    int32_t stars = (maxViolence / 2 + g_ViolenceCounter_0077B4C0.total * 3) / maxViolence;
    if (stars > 3) {
        stars = 3;
    }
    return stars + bonus;
}

// @fn 0x0056BAE0 eax(ecx,s0:b)
extern "C" CMhGlobalData* CMhGlobalData_ScalarDeletingDtor_0056BAE0(CMhGlobalData* self, uint8_t flags)
{
    self->vtable = (void**)vt_CMhGlobalData_00667378;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Allocates an empty profile.
// @fn 0x0056BB00 eax(ecx)
extern "C" CMhGlobalData* CMhGlobalData_Ctor_0056BB00(CMhGlobalData* self)
{
    self->vtable = (void**)vt_CMhGlobalData_00667378;
    self->startRequested = 0;
    AT(int32_t, self, 0x10) = 0;
    AT(int32_t, self, 0x14) = 2;

    SaveProfile_t* profile = (SaveProfile_t*)Mem_Alloc_00580ED0(0x1582FC);
    if (profile != nullptr) {
        memset(profile, 0, 0x1582FC);
    }
    self->profile = profile;
    // Not guarded: the original crashes here when the allocation failed.
    profile->replaying = false;
    return self;
}

// Stores the language and its letter (used in file names), and optionally loads its texts.
// @fn 0x0056BB70 eax(ecx,s0,s1)
extern "C" int32_t CMhGlobalData_SetLanguage_0056BB70(CMhGlobalData* self, int32_t language, int32_t reloadText)
{
    Profile(self)->language = language;
    if (g_GameApp_0079E700 != nullptr) {
        void* object = AT(void*, g_GameApp_0079E700, 0xC);
        CallThis<void>(VFUNC(object, 0x10), object);
    }

    switch (language) {
    case 0: g_LanguageLetter_006A9982 = 'e'; break;
    case 1: g_LanguageLetter_006A9982 = 'g'; break;
    case 2: g_LanguageLetter_006A9982 = 'f'; break;
    case 3: g_LanguageLetter_006A9982 = 'i'; break;
    case 4: g_LanguageLetter_006A9982 = 's'; break;
    case 5: g_LanguageLetter_006A9982 = 'j'; break;
    case 6: g_LanguageLetter_006A9982 = 'r'; break;
    }
    NullStub_004E1150();

    // Any language but English turns the subtitles on.
    if (language != 0) {
        SetSubtitles_00547D80(1);
    }

    if (reloadText != 0) {
        if (g_LevelText_0075FC88.data != nullptr) {
            TextTable_t_Free_0056AC20(&g_LevelText_0075FC88.data);
            TextTable_t_Free_0056AC20(&g_LevelText_0075FC88.keys);
            CText_LoadLevelText_0056B3F0(&g_LevelText_0075FC88);
        }
        return CText_LoadGlobal_0056B340(&g_GlobalText_0075FC9C);
    }

    if (g_GameApp_0079E700 != nullptr) {
        void* object = AT(void*, g_GameApp_0079E700, 0xC);
        CallThis<void>(VFUNC(object, 0xC), object);
    }
    return 1;
}

// Loads the counters, goals and level flags back from the profile (see StoreLevelStats).
// @fn 0x0056BCA0 void(ecx)
extern "C" void CMhGlobalData_RestoreLevelStats_0056BCA0(CMhGlobalData* self)
{
    g_HunterCount_0075F760 = Profile(self)->hunterCount;
    g_HunterCount2_0075F75C = Profile(self)->hunterCount2;

    int32_t kills = Profile(self)->killCount;
    g_KillCounter_0077B434.total = kills;
    g_KillCounter_0077B434.start = kills;
    int32_t executions = Profile(self)->executionCount;
    g_ExecutionCounter_0077B4A4.total = executions;
    int32_t count450 = Profile(self)->counter450Total;
    g_EnvironmentExecutionCounter_0077B450.total = count450;
    // Unlike the others, violence does not become the counter's start value.
    g_ViolenceCounter_0077B4C0.total = Profile(self)->violenceTotal;
    g_ExecutionCounter_0077B4A4.start = executions;
    g_EnvironmentExecutionCounter_0077B450.start = count450;

    g_SavedPlayTime_0076E458 = Profile(self)->playTime;
    g_0077B3F4 = AT(int32_t, self->profile, 0x5827C);
    RandomiseThresholds_005B3370();

    memcpy(g_GoalKeys_0075C7F0, Profile(self)->goals, sizeof(g_GoalKeys_0075C7F0));
    Goals_RequestRefresh_0041CA06();

    const uint32_t* savedFlags = &Profile(self)->levelFlags;
    FlagSet20_t_Clear_005D1060(&g_LevelFlags_0078D660);
    for (uint32_t i = 0; i < kNumLevelFlags; i++) {
        if (*savedFlags & (1u << i)) {
            FlagSet20_t_Set_005D10A0(&g_LevelFlags_0078D660, i);
        }
    }
}

// SetLanguage, only when the language is a different one.
// @fn 0x0056BEA0 eax(ecx,s0,s1)
extern "C" int32_t CMhGlobalData_ChangeLanguage_0056BEA0(CMhGlobalData* self, int32_t language, int32_t reloadText)
{
    if (Profile(self)->language == language) {
        return 1;
    }
    return CMhGlobalData_SetLanguage_0056BB70(self, language, reloadText);
}

// Puts the profile's options back to their defaults.
// @fn 0x0056BEF0 void(ecx,s0)
extern "C" void CMhGlobalData_ResetSettings_0056BEF0(CMhGlobalData* self, int32_t applyLanguage)
{
    if (applyLanguage != 0) {
        CMhGlobalData_ApplySettingsLanguage_0056BEC0(self);
    }
    AT(int32_t, self->profile, 0xB0) = 16;
    Profile(self)->soundType = 1;
    AT(int32_t, self->profile, 0xB8) = 3;
    AT(int32_t, self->profile, 0xBC) = 3;
    AT(int32_t, self->profile, 0xC0) = 3;
    AT(int32_t, self->profile, 0xC4) = 1;
    int32_t widescreen = ReturnZero_004E08D0();
    Profile(self)->widescreen = widescreen;
    Profile(self)->screenH = 16;
    Profile(self)->screenV = 16;
    Profile(self)->controllerSetup = 0;
    Profile(self)->invertLook = 1;
    Profile(self)->aimSensitivity = 1;
    Profile(self)->vibration = 1;
    Profile(self)->execType = 1;
    Profile(self)->advancedGun = 1;
    Profile(self)->lookX = 8;
    Profile(self)->lookY = 8;
    Profile(self)->targetX = 9;
    Profile(self)->targetY = 7;
    AT(int32_t, self->profile, 0xFC) = 0;
}

// Turns the profile into that of a new game; the options are kept unless asked otherwise.
// @fn 0x0056BFF0 void(ecx,s0)
extern "C" void CMhGlobalData_ResetProfile_0056BFF0(CMhGlobalData* self, int32_t resetSettings)
{
    Profile(self)->version[0] = 0;
    Profile(self)->title[0] = 0;
    Profile(self)->lastCompletedLevel = -1;
    Profile(self)->nextLevel = 0;
    AT(int32_t, self->profile, 0xA8) = 0;
    Profile(self)->currentLevel = -2;
    for (int32_t level = 0; level < kNumLevelRecords; level++) {
        LevelRecord* record = &LevelRecords(Profile(self))[level];
        record->completed = false;
        record->weapons[0].ammo = 3;
    }
    if (resetSettings != 0) {
        CMhGlobalData_ResetSettings_0056BEF0(self, 1);
    }
}

// Limits the light quality to 2 on cards without pixel shader 3.
// @fn 0x0056C070 void(ecx)
extern "C" void Settings_t_ClampLightQuality_0056C070(Settings_t* self)
{
    // High byte of D3DCAPS9::PixelShaderVersion
    uint8_t pixelShaderMajor = DXUTGetD3D9DeviceCaps_007A6A10()[0xCD];
    int32_t maximum = pixelShaderMajor < 3 ? 2 : 3;
    g_MaxLightQuality_006A9CF4 = maximum;
    self->lightQuality = self->lightQuality < maximum ? self->lightQuality : maximum;
}

// Remembers when the execution began, in game time and in real time.
// @fn 0x00599ED0 void()
extern "C" void StartExecutionTimer_00599ED0()
{
    g_ExecutionStartSeconds_0076E5D0 = GameTimeSeconds();
    g_ExecutionStartMs_0076E5D4 = Clock_t_GetElapsedMs_004B1840();
    g_ExecutionTimeValid_0076E5B2 = true;
}

// Game seconds since the execution began; false when none was timed.
// @fn 0x00599F20 al(s0)
extern "C" bool GetTimeSince_00599F20(float* seconds)
{
    if (!g_ExecutionTimeValid_0076E5B2) {
        return false;
    }
    *seconds = GameTimeSeconds() - g_ExecutionStartSeconds_0076E5D0;
    return true;
}

// Real time in milliseconds at which the execution began; false when none was timed.
// @fn 0x00599F60 al(s0)
extern "C" bool GetStartTime_00599F60(uint32_t* milliseconds)
{
    if (!g_ExecutionTimeValid_0076E5B2) {
        return false;
    }
    *milliseconds = g_ExecutionStartMs_0076E5D4;
    return true;
}

// Everything but the event id.
// @fn 0x005B3090 void(ecx)
extern "C" void ShuffleCounter_t_Ctor_005B3090(ShuffleCounter_t* self)
{
    self->count = 0;
    self->min = 1;
    self->max = kNoMaximum;
    self->target = kNoMaximum;
    self->total = 0;
    self->start = 0;
}

// A random count from min + 1 to max.
// @fn 0x005B30B0 eax(ecx)
extern "C" int32_t ShuffleCounter_t_PickTarget_005B30B0(ShuffleCounter_t* self)
{
    uint32_t range = self->max - self->min;
    uint32_t random = Random_00401000() & 0xFFFF;
    return self->min + random % range + 1;
}

// @fn 0x005B3180 void()
extern "C" void SetLastTime_005B3180()
{
    g_LastTime_0077B3F8 = GameTimeSeconds();
}

// Which director hint the number of executions calls for: 1, 4 or 5, or 0 for none.
// @fn 0x005B31B0 eax()
extern "C" int32_t GetExecutionHint_005B31B0()
{
    int32_t executions = g_ExecutionCounter_0077B4A4.total;
    if (executions == g_ExecutionThresholds_0077B408[0]) {
        return 1;
    }
    if (executions == g_ExecutionThresholds_0077B408[1]) {
        return 4;
    }
    if (g_ExecutionThresholds_0077B408[2] == kThresholdNeedsGore && executions > g_ExecutionThresholds_0077B408[1]) {
        // Past the second threshold the last hint waits for a gory execution.
        if (g_GoryExecutionDone_0077B400 == 0) {
            return 0;
        }
        g_ExecutionThresholds_0077B408[2] = kThresholdUsed;
        return 5;
    }
    return executions == g_ExecutionThresholds_0077B408[2] ? 5 : 0;
}

// The same for the number of kills.
// @fn 0x005B3210 eax()
extern "C" int32_t GetKillHint_005B3210()
{
    int32_t kills = g_KillCounter_0077B434.total;
    if (kills == g_KillThresholds_0077B40B[0]) {
        return 1;
    }
    if (kills == g_KillThresholds_0077B40B[1]) {
        return 4;
    }
    return kills == g_KillThresholds_0077B40B[2] ? 5 : 0;
}

// The same for the time counter. Its later hints are dropped once the player has passed the
// matching execution or kill threshold.
// @fn 0x005B3250 eax()
extern "C" int32_t GetTimeHint_005B3250()
{
    int32_t executions = g_ExecutionCounter_0077B4A4.total;
    int32_t kills = g_KillCounter_0077B434.total;
    if (executions > g_ExecutionThresholds_0077B408[1] || kills > g_KillThresholds_0077B40B[1]) {
        g_TimeThresholds_0077B40E[1] = kThresholdUsed;
    }
    if (executions > g_ExecutionThresholds_0077B408[2] || kills > g_KillThresholds_0077B40B[2]) {
        g_TimeThresholds_0077B40E[2] = kThresholdUsed;
    }

    int32_t time = g_TimeCounter_0077B488.total;
    if (time == g_TimeThresholds_0077B40E[0]) {
        return 1;
    }
    if (time == g_TimeThresholds_0077B40E[1]) {
        return 4;
    }
    return time == g_TimeThresholds_0077B40E[2] ? 5 : 0;
}

// The same for the event counter, which has five thresholds.
// @fn 0x005B32E0 eax()
extern "C" int32_t GetEventHint_005B32E0()
{
    int32_t events = g_EventCounter_0077B46C.total;
    for (int32_t i = 0; i < 5; i++) {
        if (events == g_EventThresholds_0077B411[i]) {
            return i + 1;
        }
    }
    return 0;
}

// Back to the start value, with a new random target when the counter has a range.
// @fn 0x005B3350 void(ecx)
extern "C" void ShuffleCounter_t_Restart_005B3350(ShuffleCounter_t* self)
{
    self->total = self->start;
    self->count = self->start;
    if (self->max != kNoMaximum) {
        self->target = ShuffleCounter_t_PickTarget_005B30B0(self);
    }
}

// Fires the counter's event and starts over with the same range.
static void FireAndRestart(ShuffleCounter_t* self)
{
    TriggerEntityEvent_005DFCC0(nullptr, self->eventId);
    ShuffleCounter_t_SetRange_005B35E0(self, self->min, self->max);
}

// Counts one; returns 1 when that fired the event.
// @fn 0x005B3600 eax(ecx)
extern "C" int32_t ShuffleCounter_t_Increment_005B3600(ShuffleCounter_t* self)
{
    self->count++;
    self->total++;
    if (self->count != self->target) {
        return 0;
    }
    FireAndRestart(self);
    return 1;
}

// Counts several; returns 1 when that fired the event.
// @fn 0x005B3640 eax(ecx,s0)
extern "C" int32_t ShuffleCounter_t_Add_005B3640(ShuffleCounter_t* self, int32_t amount)
{
    self->total += amount;
    self->count += amount;
    if (self->count < self->target) {
        return 0;
    }
    FireAndRestart(self);
    return 1;
}

// Counts one on the time counter when at least six seconds passed since SetLastTime.
// @fn 0x005B3750 void()
extern "C" void UpdateTime_005B3750()
{
    float now = GameTimeSeconds();
    if (g_LastTime_0077B3F8 > now) {
        g_LastTime_0077B3F8 = 0.0f;
    }
    uint32_t elapsed = (uint32_t)(int64_t)((double)now - g_LastTime_0077B3F8);
    if (elapsed > 5) {
        ShuffleCounter_t_Add_005B3640(&g_TimeCounter_0077B488, 1);
    }
}

// Counts an execution and notes whether it reached one of the thresholds.
// @fn 0x005B37D0 void()
extern "C" void OnExecution_005B37D0()
{
    ShuffleCounter_t_Increment_005B3600(&g_ExecutionCounter_0077B4A4);
    int32_t executions = g_ExecutionCounter_0077B4A4.total;
    if (executions == g_ExecutionThresholds_0077B408[0] || executions == g_ExecutionThresholds_0077B408[1] ||
        executions == g_ExecutionThresholds_0077B408[2]) {
        g_ExecutionAtThreshold_0077B404 = 1;
    }
}

// Counts a kill. When the execution just before it already earned a hint, the kill
// threshold it reached is used up, so the same victim does not earn two (?).
// @fn 0x005B3820 void()
extern "C" void OnKill_005B3820()
{
    ShuffleCounter_t_Increment_005B3600(&g_KillCounter_0077B434);
    if (g_ExecutionAtThreshold_0077B404 != 0) {
        for (int8_t& threshold : g_KillThresholds_0077B40B) {
            if (g_KillCounter_0077B434.total == threshold) {
                threshold = kThresholdUsed;
                break;
            }
        }
    }
    g_ExecutionAtThreshold_0077B404 = 0;
}

// Adds what a kind of kill is worth to the violence counter.
// @fn 0x005B3890 void(s0)
extern "C" void AddViolence_005B3890(uint32_t kind)
{
    switch (kind) {
    case 0:
        ShuffleCounter_t_Add_005B3640(&g_ViolenceCounter_0077B4C0, 1);
        break;
    case 1:
    case 4:
        ShuffleCounter_t_Add_005B3640(&g_ViolenceCounter_0077B4C0, 2);
        break;
    case 2:
    case 6:
        ShuffleCounter_t_Add_005B3640(&g_ViolenceCounter_0077B4C0, 3);
        break;
    case 3:
    case 5:
        ShuffleCounter_t_Add_005B3640(&g_ViolenceCounter_0077B4C0, 4);
        g_GoryExecutionDone_0077B400 = 1;
        break;
    }
}

// @fn 0x005D10A0 void(ecx,s0)
extern "C" void FlagSet20_t_Set_005D10A0(FlagSet20_t* self, uint32_t index)
{
    if (index < kNumLevelFlags) {
        AT(int32_t, self, index * 4) = 1;
    }
}

// Flags out of range read as set.
// @fn 0x005D10C0 eax(ecx,s0)
extern "C" int32_t FlagSet20_t_Get_005D10C0(FlagSet20_t* self, uint32_t index)
{
    if (index >= kNumLevelFlags) {
        return 1;
    }
    return AT(int32_t, self, index * 4);
}

// Start-up construction of the counters, without an event; some get theirs later.
static void ConstructCounter(ShuffleCounter_t* self)
{
    self->eventId = kNoEvent;
    ShuffleCounter_t_Ctor_005B3090(self);
}

// @fn 0x00634B50 void()
extern "C" void StaticInitExecutionCounter_00634B50()
{
    ConstructCounter(&g_ExecutionCounter_0077B4A4);
}

// @fn 0x00634B60 void()
extern "C" void StaticInitCounter450_00634B60()
{
    ConstructCounter(&g_EnvironmentExecutionCounter_0077B450);
}

// @fn 0x00634B70 void()
extern "C" void StaticInitKillCounter_00634B70()
{
    ConstructCounter(&g_KillCounter_0077B434);
}

// @fn 0x00634B80 void()
extern "C" void StaticInitCounter418_00634B80()
{
    ConstructCounter(&g_0077B418);
}
