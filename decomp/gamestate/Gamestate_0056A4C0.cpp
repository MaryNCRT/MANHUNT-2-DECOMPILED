// Level results and unlocking, the inventory and statistics kept in the save profile, the
// settings file, and the random thresholds at which the director speaks up.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FlagSet20_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LevelRecord_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/ShuffleCounter_t.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"

typedef char16_t wchar16;
typedef char LevelName[0x14];

constexpr size_t kMaxLevelNameCompare = 0x40;
constexpr int32_t kStarsPerLevel = 3;        // average needed to unlock the bonus level
constexpr int32_t kFirstSavedSlot = 1;       // slot 0 of the inventory is not saved here
constexpr int32_t kLastSavedSlot = 4;
constexpr size_t kMaxSavedName = 23;
constexpr uint32_t kClassWeapon = 0x3001;
constexpr int32_t kWeaponClassAmmo = 3;
constexpr int32_t kNoAmmo = -1;
constexpr uint32_t kNumLevelFlags = 20;
constexpr int32_t kNoSector = -2;            // the level is not a streamed one
constexpr int32_t kNumActions = 54;
constexpr int8_t kThresholdUsed = -1;        // the hint of this threshold was already given
constexpr double kMaxThresholdCount = 15.0;

constexpr int32_t kMaxPath = 260;
constexpr uint32_t kGenericRead = 0x80000000;
constexpr uint32_t kGenericWrite = 0x40000000;
constexpr uint32_t kCreateAlways = 2;
constexpr uint32_t kOpenExisting = 3;
constexpr uint32_t kAttributeNormal = 0x80;

enum Language { kEnglish = 0, kGerman = 1, kFrench = 2, kItalian = 3, kSpanish = 4, kRussian = 6 };

// Primary language ids of Windows.
enum { kLangGerman = 0x07, kLangSpanish = 0x0A, kLangFrench = 0x0C, kLangItalian = 0x10 };

extern "C" {
extern LevelName g_LevelNames_006EBF90[];
extern SaveProfile_t* g_SaveProfile_007604B0;
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_PreviousStars_0075F754;  // -1 when the level was not completed before
extern int32_t g_LevelStars_0075F768;

extern int32_t g_0076BE44;
extern CPlayer* g_Player_00789490;
extern ModelList_t g_ModelList_006ECE38;
extern ModelList_t g_LevelModels_007575B4;

extern int32_t g_HunterCount_0075F760;
extern int32_t g_HunterCount2_0075F75C;
extern int32_t g_SavedPlayTime_0076E458;
extern int32_t g_0077B3F4;
extern uint8_t g_GoalKeys_0075C7F0[120];
extern FlagSet20_t g_LevelFlags_0078D660;
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern ShuffleCounter_t g_KillCounter_0077B434;
extern ShuffleCounter_t g_EnvironmentExecutionCounter_0077B450;
extern ShuffleCounter_t g_ExecutionCounter_0077B4A4;
extern ShuffleCounter_t g_ViolenceCounter_0077B4C0;

extern Settings_t g_Settings_007604C8;
extern int32_t g_ActionKeys_0076E1C8[][kNumActions];  // key or button bound to each action, per layout
extern int32_t g_DefaultKeys0_006D03A8[kNumActions];
extern bool g_LanguageItemLocked_0079E704;

extern int8_t g_ExecutionThresholds_0077B408[3];
extern int8_t g_KillThresholds_0077B40B[3];
extern int8_t g_TimeThresholds_0077B40E[3];
extern int8_t g_EventThresholds_0077B411[5];

void* imp_CreateFileW(const wchar16* path, uint32_t access, uint32_t share, void* security, uint32_t disposition,
                      uint32_t attributes, void* templateFile);
int32_t imp_ReadFile(void* file, void* buffer, uint32_t size, uint32_t* bytesRead, void* overlapped);
int32_t imp_WriteFile(void* file, const void* buffer, uint32_t size, uint32_t* bytesWritten, void* overlapped);
int32_t imp_CloseHandle(void* handle);
int32_t imp_GetSystemMetrics(int32_t index);
uint16_t imp_GetUserDefaultUILanguage();

// @abi 0x004CFA50 eax(s0)
int32_t FindLevelIndexByName_004CFA50(const char* name);
// @abi 0x0056A350 eax(s0)
int32_t GetLevelStars_0056A350(int32_t level);
// @abi 0x0056A840 eax(s0)
int32_t CalcLevelStars_0056A840(int32_t levelTime);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x006037C0 void(ecx,s0)
void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x005C07A0 eax(ecx)
char* Frame_t_GetName_005C07A0(Frame_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0059A560 eax(ecx,s0)
CCollectable* CPlayer_GiveItem_0059A560(CPlayer* self, const String_t* typeName);
// @abi 0x005BC300 eax(ecx,s0)
Clump_t* ModelList_t_CloneByName_005BC300(ModelList_t* self, const char* name);
// @abi 0x00599D50 void(ecx,s0)
void CPlayer_SwitchToBestWeapon_00599D50(CPlayer* self, int32_t a1);
// @abi 0x005D10C0 eax(ecx,s0)
int32_t FlagSet20_t_Get_005D10C0(FlagSet20_t* self, uint32_t index);
// @abi 0x0056E470 al(s0,s1,s2,s3:b)
bool GetSavePath_0056E470(wchar16* outPath, const wchar16* folder, const wchar16* file, bool createFolder);
// @abi 0x0056C0A0 void(ecx,s0)
void Settings_t_SetLanguage_0056C0A0(Settings_t* self, word_t language);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float low, float high);
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x005B31B0 eax()
int32_t GetExecutionHint_005B31B0();
// @abi 0x005B3210 eax()
int32_t GetKillHint_005B3210();
// @abi 0x005B3250 eax()
int32_t GetTimeHint_005B3250();
// @abi 0x005B32E0 eax()
int32_t GetEventHint_005B32E0();
}

static LevelRecord_t* GetLevelRecord(int32_t level)
{
    return &((LevelRecord_t*)((uint8_t*)g_SaveProfile_007604B0 + 0x104))[level];
}

// The stars of the first `count` levels together, or 0 if one of them is not completed.
static int32_t SumLevelStars(int32_t count)
{
    int32_t total = 0;
    for (int32_t level = 0; level < count; level++) {
        const LevelRecord_t* record = GetLevelRecord(level);
        if (!record->completed) {
            return 0;
        }
        total += record->stars;
    }
    return total;
}

// Whether the player may start a level. The tutorial and completed levels are always open.
// A18_Manor opens with an average of 3 stars in the levels before A15_Cemetery, and
// A15_Cemetery opens together with A18_Manor.
// @fn 0x0056A4C0 al(s0)
extern "C" bool IsLevelUnlocked_0056A4C0(int32_t level)
{
    for (;;) {
        if (strncmp(g_LevelNames_006EBF90[level], "Execution_Tutorial", kMaxLevelNameCompare) == 0) {
            return true;
        }
        if (GetLevelRecord(level)->completed) {
            return true;
        }
        if (level == FindLevelIndexByName_004CFA50("A18_Manor")) {
            int32_t count = FindLevelIndexByName_004CFA50("A15_Cemetery");
            return SumLevelStars(count) >= count * kStarsPerLevel;
        }
        if (level != FindLevelIndexByName_004CFA50("A15_Cemetery")) {
            return false;
        }
        level = FindLevelIndexByName_004CFA50("A18_Manor");
    }
}

// Writes the names and ammo of the player's items in inventory slots 1 to 4 to `slots`.
// @fn 0x0056A610 void(s0)
extern "C" void SaveInventory_0056A610(SavedSlot_t* slots)
{
    CPlayer* player = g_Player_00789490;
    if (g_0076BE44 != 0) {
        return;
    }

    for (int32_t i = kFirstSavedSlot; i <= kLastSavedSlot; i++) {
        SavedSlot_t* slot = &slots[i];
        CWeaponCollectable* item = (CWeaponCollectable*)((CInventory*)player->inventory)->slots[i];
        if (item == nullptr) {
            slot->itemName[0] = '\0';
            slot->ammo = kNoAmmo;
            continue;
        }

        const CTypeData* typeData = (const CTypeData*)item->typeData;
        // An unnamed type gives a null pointer, which strncpy does not survive.
        const char* typeName = typeData->nameLen != 0 ? typeData->name : nullptr;
        strncpy(slot->itemName, typeName, kMaxSavedName);
        strncpy(slot->headName, "", kMaxSavedName);

        slot->ammo = kNoAmmo;
        if (item->classFlags == kClassWeapon) {
            CAmmoWeapon* weapon = (CAmmoWeapon*)item->primaryShot;
            if (CWeapon_GetClass_00603490(weapon) == kWeaponClassAmmo) {
                slot->ammo = weapon->clipAmmo + weapon->reserveAmmo;
            }
        }

        // A severed head also needs to know whose it is.
        if (strcmp(slot->itemName, "Severed_Head_(CT)") == 0) {
            const char* headName = Frame_t_GetName_005C07A0(((Clump_t*)item->clump)->rootFrame);
            strncpy(slot->headName, headName, kMaxSavedName);
        }
    }
}

// Gives the player the items that SaveInventory wrote, with their ammo and head models.
// @fn 0x0056A720 void(s0)
extern "C" void RestoreInventory_0056A720(SavedSlot_t* slots)
{
    CPlayer* player = g_Player_00789490;

    for (int32_t i = kFirstSavedSlot; i <= kLastSavedSlot; i++) {
        SavedSlot_t* slot = &slots[i];

        String_t itemName;
        String_t_String_t_005FDE50(&itemName, slot->itemName);
        String_t empty;
        bool hasItem = !String_t_Equals_005FDA80(&itemName, String_t_String_t_005FDE50(&empty, "")->text);
        String_t_Dtor_005FDB40(&empty);

        if (hasItem) {
            CWeaponCollectable* item = (CWeaponCollectable*)CPlayer_GiveItem_0059A560(player, &itemName);
            if (item != nullptr) {
                if (item->classFlags == kClassWeapon) {
                    CAmmoWeapon* weapon = (CAmmoWeapon*)item->primaryShot;
                    if (CWeapon_GetClass_00603490(weapon) == kWeaponClassAmmo) {
                        CAmmoWeapon_SetTotalAmmo_006037C0(weapon, slot->ammo);
                    }
                }

                String_t headName;
                String_t_String_t_005FDE50(&headName, slot->headName);
                if (headName.length != 0) {
                    Clump_t* head = ModelList_t_CloneByName_005BC300(&g_ModelList_006ECE38, headName.text);
                    if (head == nullptr) {
                        head = ModelList_t_CloneByName_005BC300(&g_LevelModels_007575B4, headName.text);
                    }
                    if (head != nullptr) {
                        CallThis<void>(VFUNC(item, 0x0C), item, head);  // sets the clump
                    }
                }
                String_t_Dtor_005FDB40(&headName);
            }
        }
        String_t_Dtor_005FDB40(&itemName);
    }

    CPlayer_SwitchToBestWeapon_00599D50(player, 0);
}

// Rates the level just played, keeps the stars if they beat the stored ones, and marks the level
// completed. With 3 stars on average before A15_Cemetery, that level counts as completed too.
// @fn 0x0056A8D0 void(s0)
extern "C" void StoreLevelResult_0056A8D0(int32_t levelTime)
{
    int32_t stars = CalcLevelStars_0056A840(levelTime);
    LevelRecord_t* record = GetLevelRecord(g_LevelNumber_006ECBA0);
    if (record->completed) {
        g_PreviousStars_0075F754 = GetLevelStars_0056A350(g_LevelNumber_006ECBA0);
        if (g_PreviousStars_0075F754 < stars) {
            record->stars = stars;
        }
    } else {
        g_PreviousStars_0075F754 = -1;
        record->stars = stars;
    }
    g_LevelStars_0075F768 = stars;

    int32_t cemetery = FindLevelIndexByName_004CFA50("A15_Cemetery");
    int32_t total = SumLevelStars(cemetery);
    g_LevelStars_0075F768 = CalcLevelStars_0056A840(levelTime);
    if (total >= cemetery * kStarsPerLevel) {
        GetLevelRecord(cemetery)->completed = true;
    }
    GetLevelRecord(g_LevelNumber_006ECBA0)->completed = true;
}

static SaveProfile_t* Profile(CMhGlobalData* self)
{
    return (SaveProfile_t*)self->profile;
}

// Copies the level's counters, goals and flags to the profile; RestoreLevelStats reads them back.
// @fn 0x0056BD90 void(ecx)
extern "C" void CMhGlobalData_StoreLevelStats_0056BD90(CMhGlobalData* self)
{
    Profile(self)->hunterCount = g_HunterCount_0075F760;
    Profile(self)->hunterCount2 = g_HunterCount2_0075F75C;
    Profile(self)->killCount = g_KillCounter_0077B434.total;
    Profile(self)->executionCount = g_ExecutionCounter_0077B4A4.total;
    Profile(self)->counter450Total = g_EnvironmentExecutionCounter_0077B450.total;
    Profile(self)->violenceTotal = g_ViolenceCounter_0077B4C0.total;
    Profile(self)->playTime = g_SavedPlayTime_0076E458;
    AT(int32_t, self->profile, 0x5827C) = g_0077B3F4;

    // The sector the player is in, where a streamed level starts next time.
    if (g_IsLevelStreamed_00789461) {
        AT(int32_t, self->profile, 0x58278) = g_SectorManager_00789464->currentSector;
        g_SectorManager_00789464->startSector = AT(int32_t, self->profile, 0x58278);
    } else {
        AT(int32_t, self->profile, 0x58278) = kNoSector;
    }

    memcpy(Profile(self)->goals, g_GoalKeys_0075C7F0, sizeof(g_GoalKeys_0075C7F0));

    uint32_t* savedFlags = &Profile(self)->levelFlags;
    *savedFlags = 0;
    for (uint32_t i = 0; i < kNumLevelFlags; i++) {
        *savedFlags |= (uint32_t)FlagSet20_t_Get_005D10C0(&g_LevelFlags_0078D660, i) << i;
    }
}

static void* InvalidHandle()
{
    return (void*)(intptr_t)-1;
}

// Writes the settings, with the current key bindings, to settings.dat.
// @fn 0x0056C0C0 al(ecx)
extern "C" bool Settings_t_Save_0056C0C0(Settings_t* self)
{
    for (int32_t i = 0; i < kNumActions; i++) {
        self->keyBindings[i] = g_ActionKeys_0076E1C8[0][i];
    }

    wchar16 path[kMaxPath];
    GetSavePath_0056E470(path, u"settings", u"settings.dat", true);
    void* file = imp_CreateFileW(path, kGenericWrite, 0, nullptr, kCreateAlways, kAttributeNormal, nullptr);
    if (file == InvalidHandle()) {
        return false;
    }

    uint32_t bytesWritten = 0;
    bool written = imp_WriteFile(file, self, sizeof(Settings_t), &bytesWritten, nullptr) != 0;
    imp_CloseHandle(file);
    return written;
}

// Fills in the settings of a first start: the desktop's size, the language of Windows, default keys.
// @fn 0x0056C190 void(ecx)
extern "C" void Settings_t_SetDefaults_0056C190(Settings_t* self)
{
    int32_t width = imp_GetSystemMetrics(0);
    int32_t height = imp_GetSystemMetrics(1);
    if (width > 0 && height > 0) {
        self->screenWidth = (float)width;
        self->screenHeight = (float)height;
    } else {
        self->screenWidth = 640.0f;
        self->screenHeight = 480.0f;
    }
    self->refreshRate = 0;
    self->fullscreen = true;
    AT(int32_t, self, 0x10) = 1;
    self->textureFilter = 2;
    self->lightQuality = 0;
    self->antialiasing = 0;
    self->multisampleType = 0;
    self->shadows = 1;
    self->shadowMapSize = 256;
    self->noiseFx = 1;
    AT(uint8_t, self, 0x30) = 0;
    self->brightness = 8;
    self->invertAim = 0;
    self->controlType = 0;

    int32_t language;
    switch (imp_GetUserDefaultUILanguage() & 0x3FF) {
    case kLangGerman:
        language = kGerman;
        break;
    case kLangSpanish:
        language = kSpanish;
        break;
    case kLangFrench:
        language = kFrench;
        break;
    case kLangItalian:
        language = kItalian;
        break;
    default:
        language = kEnglish;
        break;
    }
    if (g_LanguageItemLocked_0079E704) {
        language = kEnglish;
    }
    // Always the global settings, whichever `self` is.
    Settings_t_SetLanguage_0056C0A0(&g_Settings_007604C8, language);

    self->subtitles = 1;
    self->volumeSfx = 16;
    self->volumeMusic = 16;
    for (int32_t i = 0; i < kNumActions; i++) {
        self->keyBindings[i] = g_DefaultKeys0_006D03A8[i];
    }
}

// Reads settings.dat. Returns false when there is none.
// @fn 0x0056C2D0 al(ecx)
extern "C" bool Settings_t_Load_0056C2D0(Settings_t* self)
{
    wchar16 path[kMaxPath];
    GetSavePath_0056E470(path, u"settings", u"settings.dat", false);
    void* file = imp_CreateFileW(path, kGenericRead, 0, nullptr, kOpenExisting, kAttributeNormal, nullptr);
    if (file == InvalidHandle()) {
        return false;
    }

    uint32_t bytesRead = 0;
    if (imp_ReadFile(file, self, sizeof(Settings_t), &bytesRead, nullptr) == 0) {
        imp_CloseHandle(file);
        return false;
    }

    NullStub_004E1150();
    if (self->language == kRussian || g_LanguageItemLocked_0079E704) {
        self->language = kEnglish;
    }
    imp_CloseHandle(file);
    return true;
}

// A random count between two fractions of 15.
static int8_t RandomThreshold(float low, float high)
{
    float count = (float)(RandomFloatInRange_0057DC70(low, high) * kMaxThresholdCount);
    return (int8_t)(int32_t)count;
}

// Picks the totals of executions, kills, time and events at which the director speaks up,
// and strikes out the threshold whose hint is the current one.
// @fn 0x005B3370 void()
extern "C" void RandomiseThresholds_005B3370()
{
    g_ExecutionThresholds_0077B408[0] = RandomThreshold(0.1f, 0.2f);
    g_ExecutionThresholds_0077B408[1] = RandomThreshold(0.2f, 0.5f);
    g_ExecutionThresholds_0077B408[2] = RandomThreshold(0.5f, 1.0f);
    g_KillThresholds_0077B40B[0] = RandomThreshold(0.1f, 0.2f);
    g_KillThresholds_0077B40B[1] = RandomThreshold(0.2f, 0.5f);
    g_KillThresholds_0077B40B[2] = RandomThreshold(0.5f, 1.0f);

    switch (GetExecutionHint_005B31B0()) {
    case 1:
        g_ExecutionThresholds_0077B408[0] = kThresholdUsed;
        break;
    case 4:
        g_ExecutionThresholds_0077B408[1] = kThresholdUsed;
        break;
    case 5:
        g_ExecutionThresholds_0077B408[2] = kThresholdUsed;
        break;
    }

    switch (GetKillHint_005B3210()) {
    case 1:
        g_KillThresholds_0077B40B[0] = kThresholdUsed;
        break;
    case 4:
        g_KillThresholds_0077B40B[1] = kThresholdUsed;
        break;
    case 5:
        g_KillThresholds_0077B40B[2] = kThresholdUsed;
        break;
    }

    g_TimeThresholds_0077B40E[0] = (int8_t)RandomIntInRange_0057DBB0(4, 6);
    g_TimeThresholds_0077B40E[1] = (int8_t)RandomIntInRange_0057DBB0(8, 12);
    g_TimeThresholds_0077B40E[2] = (int8_t)RandomIntInRange_0057DBB0(14, 20);
    g_EventThresholds_0077B411[0] = (int8_t)RandomIntInRange_0057DBB0(2, 3);
    g_EventThresholds_0077B411[1] = (int8_t)RandomIntInRange_0057DBB0(4, 5);
    g_EventThresholds_0077B411[2] = (int8_t)RandomIntInRange_0057DBB0(6, 7);
    g_EventThresholds_0077B411[3] = (int8_t)RandomIntInRange_0057DBB0(8, 10);
    g_EventThresholds_0077B411[4] = (int8_t)RandomIntInRange_0057DBB0(12, 14);

    switch (GetTimeHint_005B3250()) {
    case 1:
        g_TimeThresholds_0077B40E[0] = kThresholdUsed;
        break;
    case 4:
        g_TimeThresholds_0077B40E[1] = kThresholdUsed;
        break;
    case 5:
        g_TimeThresholds_0077B40E[2] = kThresholdUsed;
        break;
    }

    switch (GetEventHint_005B32E0()) {
    case 1:
        g_EventThresholds_0077B411[0] = kThresholdUsed;
        break;
    case 2:
        g_EventThresholds_0077B411[1] = kThresholdUsed;
        break;
    case 3:
        g_EventThresholds_0077B411[2] = kThresholdUsed;
        break;
    // The original strikes out time thresholds here, not event thresholds 3 and 4.
    case 4:
        g_TimeThresholds_0077B40E[1] = kThresholdUsed;
        break;
    case 5:
        g_TimeThresholds_0077B40E[2] = kThresholdUsed;
        break;
    }
}
