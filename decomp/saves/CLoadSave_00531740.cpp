// The central part of CLoadSave, the save/load/delete state machine: the state dispatcher, the
// handlers that start loading and saving, the slot texts, and reading and writing the save files.
// Also the checkpoint save made by a save point.
//
// A handler returns the state it moved to, or 1 when it stays where it is.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SaveSlot_t.h"
#include "mh2/classes/SaveSlots_t.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/String_t.h"

typedef char16_t wchar16;

static const uint32_t kNumSlots = 8;
static const uint32_t kMaxPath = 260;

struct SystemTime {
    uint16_t year, month, dayOfWeek, day, hour, minute, second, milliseconds;
};

struct TimeZoneInformation {
    uint32_t words[43];
};
MH2_SIZE(TimeZoneInformation, 0xAC);

// The version text at the start of a save file, copied as a block.
struct SaveVersion {
    uint32_t words[3];
};

extern "C" {
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
void SaveEntityStates_004EC6A0(uint8_t* data);
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
void CharDamage_t_BackupPlayerSurface_005B8EE0(CharDamage_t* self, void* memory);
void CPlayer_SaveInventory_00598210(CPlayer* self);
void SaveCounts_005B3120();
void SetCanSave_0056A830();
void CMhGlobalData_StoreLevelStats_0056BD90(CMhGlobalData* self);
void SaveInventory_0056A610(SavedSlot_t* slots);
void SaveGlobals_005DF680();
uint8_t ReturnFalse_005D13C0();
word_t SetPaused_005C3BD0(word_t paused);
int32_t AlwaysTrue_004202E6();
uint32_t Clock_t_GetElapsedMs_004B1840();
void Camera_t_EndScene_005B7700();

String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
wchar16* AsciiToWide_0056B9A0(const char* text, int32_t length);
void WideStrConcat_0056BA10(const wchar16* first, const wchar16* second, wchar16* out);
int32_t wcstombs_s_0061B799(uint32_t* outCount, char* out, uint32_t size, const wchar16* text, uint32_t maxCount);

MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
String_t* Page_GetName_00426B91(neo_Page* self);
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
void ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t* self, bool newGameAfter);

int32_t CLoadSave_IsAcceptPressed_0056C4A0(CLoadSave* self);
int32_t CLoadSave_IsCancelPressed_0056C510(CLoadSave* self);
word_t CLoadSave_ShowMessage_0056C570(word_t message, word_t a2);
wchar16* CLoadSave_WriteSaveTitle_0056C610(SaveProfile_t* profile);
int32_t CLoadSave_WaitSaveMessage_0056C6E0(CLoadSave* self);
int32_t CLoadSave_SetDoneState_0056C790(CLoadSave* self);
int32_t CLoadSave_WriteSlot_0056C7F0(CLoadSave* self, int32_t slot, const SaveProfile_t* profile, uint32_t size);
void CLoadSave_BeginLoad_0056C8D0(CLoadSave* self);
int32_t CLoadSave_BeginCheckDevice_0056C8E0(CLoadSave* self);
int32_t CLoadSave_HandleNoSpace_0056C960(CLoadSave* self);
int32_t CLoadSave_WriteSlotAndReport_0056CA70(CLoadSave* self);
int32_t CLoadSave_Finish_0056CC20(CLoadSave* self);
int32_t CLoadSave_HandleSaveFailedPrompt_0056CDC0(CLoadSave* self);
int32_t CLoadSave_HandleContinuePrompt_0056CE50(CLoadSave* self);
int32_t CLoadSave_HandleLoadDone_0056CEE0(CLoadSave* self);
int32_t CLoadSave_HandleLoadMessage_0056CF90(CLoadSave* self);
int32_t CLoadSave_HandleLoadFailed_0056CFF0(CLoadSave* self);
int32_t CLoadSave_HandleLoadCancelled_0056D040(CLoadSave* self);
int32_t CLoadSave_HandleLoadConfirm_0056D460(CLoadSave* self);
int32_t CLoadSave_HandleCancelPrompt_0056D4A0(CLoadSave* self);
int32_t CLoadSave_BeginLoadCheck_0056D560(CLoadSave* self);
int32_t CLoadSave_HandleAcceptToExit_0056D5B0(CLoadSave* self);
int32_t CLoadSave_HandleLoading_0056D800(CLoadSave* self, word_t unused);

BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
word_t GetSaveSize_0056E4F0();
void GetSlotPath_0056ED10(SaveSlots_t* self, int32_t slot, wchar16* outPath);
bool SaveFileExists_0056EBD0(const wchar16* path);
int32_t ReadSlotInfo_0056E5F0(SaveSlots_t* self, const wchar16* path, SaveSlot_t* slot);
bool SaveSlots_t_AreAllSlotsEmpty_0056EC60(SaveSlots_t* self);

void imp_GetSystemTime(SystemTime* out);
uint32_t imp_GetTimeZoneInformation(TimeZoneInformation* out);
int32_t imp_SystemTimeToTzSpecificLocalTime(const TimeZoneInformation* zone, const SystemTime* utc, SystemTime* outLocal);
int32_t imp_SetFileAttributesW(const wchar16* path, uint32_t attributes);
void* imp_CreateFileW(const wchar16* path, uint32_t access, uint32_t share, void* security, uint32_t disposition,
                      uint32_t attributes, void* templateFile);
int32_t imp_WriteFile(void* file, const void* buffer, uint32_t size, uint32_t* bytesWritten, void* overlapped);
int32_t imp_CloseHandle(void* handle);

extern CPlayer* g_Player_00789490;
extern CMhGlobalData g_GlobalData_007604AC;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern CText g_GlobalText_0075FC9C;
extern CEntity** g_EntityInstances_00757520;
extern uint32_t g_NumEntityInstances_00757524;
extern uint8_t g_RestoreEntityStates_0075754A;
extern uint8_t g_SavedGameGlobals_0078F710[];
extern uint8_t g_SavedLevelGlobals_0078D6F8[];
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_InputEnabled_006B17C4;
extern char g_SaveVersion_006EBF80[];
extern const char* g_SaveFileVersion_006B0C00;  // "1.0.5"
extern bool g_CanSave_0075F758;
extern bool g_0075CA04;                         // (?) a new game save is under way; cleared when it has succeeded
extern wchar16 g_SlotDateText_0076BB80[];

extern SaveProfile_t* g_SaveBuffer_0076BB6C;    // a save file as read or to be written
extern int32_t g_SaveCreateFailed_0076BB74;     // after an error: 1 no file could be made, 0 writing failed
extern int32_t g_SaveResult_0076BB78;           // SaveResult
extern int32_t g_SaveSlot_0076B314;             // the slot chosen in the menu
extern int32_t g_SaveRequest_0076B304;          // which save or load operation the menu asked for (?)
extern int32_t g_UseMemoryCard_0076B334;                      // (?) nothing is loaded while it is 0
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxResult_0075CAC8;     // -1 while open, then the chosen answer
extern uint8_t g_SaveConfirmed_007064D7;        // (?)
extern uint8_t g_NewGameSaveStarted_0075F0F0;         // (?)
extern uint8_t g_SaveOperationActive_0075F0F2;  // (?)
extern uint8_t g_0075F0F3;                      // (?) set by HandleLoadDone when loading for request 5 failed
}
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x0057FAB0 void(ecx,s0)
// @abi 0x004EC6A0 void(s0)
// @abi 0x005B8D00 eax()
// @abi 0x005B8EE0 void(ecx,s0)
// @abi 0x00598210 void(ecx)
// @abi 0x005B3120 void()
// @abi 0x0056A830 void()
// @abi 0x0056BD90 void(ecx)
// @abi 0x0056A610 void(s0)
// @abi 0x005DF680 void()
// @abi 0x005D13C0 al()
// @abi 0x005C3BD0 eax(s0)
// @abi 0x004202E6 eax()
// @abi 0x004B1840 eax()
// @abi 0x005B7700 void()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056B9A0 eax(s0,s1)
// @abi 0x0056BA10 void(s0,s1,s2)
// @abi 0x0061B799 eax(s0,s1,s2,s3,s4)
// @abi 0x00562DF0 eax()
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x005622E0 void(ecx)
// @abi 0x00426B91 eax(ecx)
// @abi 0x00594D60 eax()
// @abi 0x00594730 void(ecx,s0:b)
// @abi 0x0056C4A0 eax(ecx)
// @abi 0x0056C510 eax(ecx)
// @abi 0x0056C570 eax(s0,s1)
// @abi 0x0056C610 eax(s0)
// @abi 0x0056C6E0 eax(ecx)
// @abi 0x0056C790 eax(ecx)
// @abi 0x0056C7F0 eax(ecx,s0,s1,s2)
// @abi 0x0056C8D0 void(ecx)
// @abi 0x0056C8E0 eax(ecx)
// @abi 0x0056C960 eax(ecx)
// @abi 0x0056CA70 eax(ecx)
// @abi 0x0056CC20 eax(ecx)
// @abi 0x0056CDC0 eax(ecx)
// @abi 0x0056CE50 eax(ecx)
// @abi 0x0056CEE0 eax(ecx)
// @abi 0x0056CF90 eax(ecx)
// @abi 0x0056CFF0 eax(ecx)
// @abi 0x0056D040 eax(ecx)
// @abi 0x0056D460 eax(ecx)
// @abi 0x0056D4A0 eax(ecx)
// @abi 0x0056D560 eax(ecx)
// @abi 0x0056D5B0 eax(ecx)
// @abi 0x0056D800 eax(ecx,s0)
// @abi 0x0053BCC0 eax(s0,s1)
// @abi 0x0056E4F0 eax()
// @abi 0x0056ED10 void(ecx,s0,s1)
// @abi 0x0056EBD0 al(s0)
// @abi 0x0056E5F0 eax(ecx,s0,s1)
// @abi 0x0056EC60 al(ecx)

// Values of CLoadSave::state. The names say what the dispatcher does in that state.
enum LoadSaveState {
    kStateIdle = 0,
    kStay = 1,  // returned only: no change of state
    kStateBeginLoad = 2,
    kStateLoadDevicePrompt = 4,
    kStateBeginCheckDevice = 5,
    kStateCancelPrompt = 6,
    kStateDeviceFound = 7,
    kStateWait8 = 8,
    kStateWait9 = 9,
    kStateLoadStart = 0x0C,
    kStateSaving = 0x0F,
    kStateNoSpace = 0x10,
    kStateContinuePrompt = 0x12,
    kStateSaveFailed = 0x16,
    kStateSaveMessage = 0x17,
    kStateWriteSlot = 0x18,
    kStateLoadCancelled = 0x19,
    kStateOverwriteAccepted = 0x1C,
    kStateFinished = 0x1F,
    kStateSaved = 0x21,
    kStateLoading = 0x24,
    kStateLoadFailed = 0x25,
    kStateLoadDone = 0x26,
    kStateLoadMessage = 0x27,
    kStateLoadError = 0x28,
    kStateNoSaves = 0x2A,
    kStateLoadConfirm = 0x2B,
    kStateSlotsReady = 0x2C,
    kStateBeginLoadCheck = 0x2E,
    kStateAbandoned = 0x2F,
    kStateSetDone = 0x31,
    kStateDone = 0x32,
    kStateExit = 0x3B,
};

// Values of CLoadSave::operation, and it seems of the menu's save request.
enum LoadSaveOperation {
    kOperationLoad1 = 1,
    kOperationSave2 = 2,
    kOperationSave4 = 4,
    kOperationLoad5 = 5,
    kOperationLoad6 = 6,
    kOperationLoad7 = 7,
};

// Values of SaveProfile_t::currentLevel that are not a level.
enum { kLevelNone = -1, kLevelNewGame = -2 };

enum SlotStatus { kSlotBad = -1, kSlotUsed = 0, kSlotEmpty = 1 };

enum SaveResult { kSaveResultPreparing = 2, kSaveResultOk = 3, kSaveResultError = 5 };

// Answers of the message box.
enum { kAnswerNo = 0, kAnswerYes = 1, kAnswerThird = 2 };

static inline int32_t SetState(CLoadSave* self, int32_t state)
{
    self->state = state;
    return state;
}

static inline SaveSlots_t* Slots(CLoadSave* self)
{
    return (SaveSlots_t*)self->slots;
}

static inline SaveSlot_t* GetSlot(SaveSlots_t* slots, int32_t index)
{
    return &AT(SaveSlot_t, slots, 8) + index;
}

static inline Matrix* PlayerMatrix()
{
    return &((Clump_t*)g_Player_00789490->clump)->rootFrame->local;
}

static inline bool IsCurrentPage(const char* name)
{
    neo_Page* page = (neo_Page*)MenuManager_t_GetInstance_00562DF0()->currentPage;
    return String_t_Equals_005FDA80(Page_GetName_00426B91(page), name);
}

static inline bool IsNewGameSavePage()
{
    return MenuManager_t_GetInstance_00562DF0()->active && IsCurrentPage("new game saveslots");
}

// Notes the current level in the profile as completed, with the next one to play after it.
// Not done while an old level is being replayed.
static inline void StoreLevelProgress()
{
    if (!g_SaveProfile_007604B0->replaying) {
        g_SaveProfile_007604B0->lastCompletedLevel = g_LevelNumber_006ECBA0;
        g_SaveProfile_007604B0->nextLevel = g_LevelNumber_006ECBA0 + 1;
    }
}

// Saves the level as it is now into the profile, for a save point that was used, and opens the
// save page. On PC that last part never runs. The player's rotation is set to the save point's
// while the entities are saved, so that a loaded game starts facing the right way.
// @fn 0x00531740 void(ecx)
extern "C" void CTrigger_SaveCheckpoint_00531740(CTrigger* self)
{
    const uint32_t kEntityStates = 0xAD08;
    const uint32_t kInventory = 0x55D08;
    const uint32_t kGameGlobals = 0x55E58;
    const uint32_t kLevelGlobals = 0x56258;

    // The save point itself is taken out of the entity list, so it is not saved.
    if (self->instanceIndex != -1 && (uint32_t)self->instanceIndex < g_NumEntityInstances_00757524) {
        g_EntityInstances_00757520[self->instanceIndex] = nullptr;
    }

    Matrix playerMatrix;
    Matrix_t_operatorAssign_004ADEE0(&playerMatrix, PlayerMatrix());
    Quat_ToMatrix_0057FAB0((const Quat*)self->rotation, PlayerMatrix());
    SaveEntityStates_004EC6A0(&AT(uint8_t, g_SaveProfile_007604B0, kEntityStates));
    g_RestoreEntityStates_0075754A = 1;
    Matrix_t_operatorAssign_004ADEE0(PlayerMatrix(), &playerMatrix);

    CharDamage_t_BackupPlayerSurface_005B8EE0(CharDamage_t_GetInstance_005B8D00(), nullptr);
    CPlayer_SaveInventory_00598210(g_Player_00789490);
    SaveCounts_005B3120();
    SetCanSave_0056A830();
    CMhGlobalData_StoreLevelStats_0056BD90(&g_GlobalData_007604AC);
    SaveInventory_0056A610(&AT(SavedSlot_t, g_SaveProfile_007604B0, kInventory));
    SaveGlobals_005DF680();
    memcpy(&AT(uint8_t, g_SaveProfile_007604B0, kGameGlobals), g_SavedGameGlobals_0078F710, 0x400);
    memcpy(&AT(uint8_t, g_SaveProfile_007604B0, kLevelGlobals), g_SavedLevelGlobals_0078D6F8, 0x2000);

    g_SaveProfile_007604B0->currentLevel = g_LevelNumber_006ECBA0;
    StoreLevelProgress();

    if (ReturnFalse_005D13C0()) {
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "ingame save");
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &pageName, 1);
        String_t_Dtor_005FDB40(&pageName);
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), true);
        SetPaused_005C3BD0(1);
        g_InputEnabled_006B17C4 = 1;
    }
}

// The date of a slot as "JAN 31 2008", in a shared buffer; an empty text for an empty slot.
// A month that is not 1 to 12 leaves the name null.
// @fn 0x0056C6C0 eax(ecx,s0)
extern "C" wchar16* CLoadSave_GetSlotDateText_0056C6C0(CLoadSave* self, int32_t slotIndex)
{
    static const char* const kMonthKeys[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                               "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    const SaveSlot_t* slot = GetSlot(Slots(self), slotIndex);
    if (slot->status == kSlotEmpty) {
        return AsciiToWide_0056B9A0("", 0);
    }

    const SystemTime time = AT(const SystemTime, slot->date, 0);
    const wchar16* monthName = nullptr;
    if (time.month >= 1 && time.month <= 12) {
        monthName = CText_GetText_0056B730(&g_GlobalText_0075FC9C, kMonthKeys[time.month - 1], nullptr);
    }
    char dayAndYear[256];
    _snprintf(dayAndYear, sizeof(dayAndYear), " %d %d", time.day, time.year);
    const wchar16* wideDayAndYear = AsciiToWide_0056B9A0(dayAndYear, (int32_t)strlen(dayAndYear));
    WideStrConcat_0056BA10(monthName, wideDayAndYear, g_SlotDateText_0076BB80);
    return g_SlotDateText_0076BB80;
}

// The time of a slot as "3:05:09pm"; an empty text for an empty slot.
// @fn 0x0056C6D0 eax(ecx,s0)
extern "C" wchar16* CLoadSave_GetSlotTimeText_0056C6D0(CLoadSave* self, int32_t slotIndex)
{
    const SaveSlot_t* slot = GetSlot(Slots(self), slotIndex);
    if (slot->status == kSlotEmpty) {
        return AsciiToWide_0056B9A0("", 0);
    }

    const SystemTime time = AT(const SystemTime, slot->date, 0);
    uint8_t hour24 = (uint8_t)time.hour;
    uint8_t hour = hour24 > 12 ? hour24 - 12 : hour24;
    if (hour == 0) {
        hour = 12;
    }
    uint8_t second = (uint8_t)time.second;
    if (second >= 60) {
        second = 59;
    }
    char text[256];
    _snprintf(text, sizeof(text), "%d:%02d:%02d%s", hour, time.minute, second, hour24 >= 12 ? "pm" : "am");
    return AsciiToWide_0056B9A0(text, (int32_t)strlen(text));
}

// Brings the profile up to date and writes it to the slot. `level` only matters by its kind: a
// level (0 or more), kLevelNone, or anything else for a new game, which clears the progress. When
// writing fails, the levels in the profile are put back, except nextLevel.
// @fn 0x0056CC80 eax(ecx,s0)
extern "C" int32_t CLoadSave_SaveProfile_0056CC80(CLoadSave* self, int32_t level)
{
    const int32_t oldLastCompletedLevel = g_SaveProfile_007604B0->lastCompletedLevel;
    const int32_t oldCurrentLevel = g_SaveProfile_007604B0->currentLevel;

    if (level >= 0) {
        g_SaveProfile_007604B0->currentLevel = g_LevelNumber_006ECBA0;
        StoreLevelProgress();
    } else if (level == kLevelNone) {
        g_SaveProfile_007604B0->currentLevel = kLevelNone;
        StoreLevelProgress();
    } else {
        g_SaveProfile_007604B0->nextLevel = 0;
        g_SaveProfile_007604B0->lastCompletedLevel = 0;
    }

    SaveProfile_t* profile = g_SaveProfile_007604B0;
    AT(SaveVersion, profile, 0) = AT(const SaveVersion, g_SaveVersion_006EBF80, 0);
    CLoadSave_WriteSaveTitle_0056C610(profile);
    if (CLoadSave_WriteSlot_0056C7F0(self, self->slot, profile, sizeof(SaveProfile_t))) {
        g_CanSave_0075F758 = false;
        return SetState(self, kStateSaved);
    }
    g_SaveProfile_007604B0->currentLevel = oldCurrentLevel;
    g_SaveProfile_007604B0->lastCompletedLevel = oldLastCompletedLevel;
    return SetState(self, kStateFinished);
}

// Decides what a load operation does first. On PC the storage device is always there, so the
// parts for a missing one never run.
// @fn 0x0056D0A0 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadStart_0056D0A0(CLoadSave* self)
{
    CLoadSave_ShowMessage_0056C570(0x19, 1);

    if (!AlwaysTrue_004202E6()) {
        if (self->operation == kOperationLoad1) {
            return SetState(self, kStateNoSpace);
        }
        if (self->operation != kOperationLoad6) {
            return SetState(self, kStateLoadFailed);
        }
        CLoadSave_ShowMessage_0056C570(0x15, 1);
        return SetState(self, kStateNoSaves);
    }

    if (!AlwaysTrue_004202E6()) {
        if (self->operation == kOperationLoad6) {
            CLoadSave_ShowMessage_0056C570(0x15, 1);
            return SetState(self, kStateNoSaves);
        }
        if (self->operation == kOperationLoad7) {
            CLoadSave_Finish_0056CC20(self);
            return SetState(self, kStateLoadFailed);
        }
        CLoadSave_ShowMessage_0056C570(0x27, 1);
        return SetState(self, kStateLoadError);
    }

    if (self->operation == kOperationLoad6 && SaveSlots_t_AreAllSlotsEmpty_0056EC60(Slots(self))) {
        CLoadSave_ShowMessage_0056C570(0x15, 1);
        return SetState(self, kStateNoSaves);
    }
    if (self->operation == kOperationLoad6 || self->operation == kOperationLoad7) {
        CLoadSave_Finish_0056CC20(self);
        g_SaveOperationActive_0075F0F2 = 0;
        return SetState(self, kStateSlotsReady);
    }
    if (g_SaveRequest_0076B304 == kOperationLoad5) {
        CLoadSave_ShowMessage_0056C570(0x22, 0);
        return SetState(self, kStateLoadConfirm);
    }
    CLoadSave_ShowMessage_0056C570(0x1B, 0);
    return SetState(self, kStateLoading);
}

// The answer to "no memory card" while loading. On PC the device is always there, so only the
// first part ever runs. Requests 5 and 6 have the two answers the other way round.
// @fn 0x0056D380 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadDevicePrompt_0056D380(CLoadSave* self)
{
    if (AlwaysTrue_004202E6()) {
        g_MessageBoxOpen_0075C948 = 0;
        CLoadSave_ShowMessage_0056C570(0x1C, 1);
        if (self->operation == kOperationLoad5) {
            self->operation = kOperationLoad6;
        }
        return SetState(self, kStateLoadStart);
    }

    if (g_SaveRequest_0076B304 == kOperationLoad5 || g_SaveRequest_0076B304 == kOperationLoad6) {
        if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
            return SetState(self, kStateBeginLoad);
        }
        if (g_MessageBoxResult_0075CAC8 != kAnswerNo) {
            return kStay;
        }
    } else {
        if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
            return SetState(self, kStateBeginLoad);
        }
        if (g_MessageBoxResult_0075CAC8 != kAnswerYes) {
            return kStay;
        }
        if (g_SaveRequest_0076B304 == kOperationLoad1 || IsCurrentPage("ingame completed save")) {
            return SetState(self, kStateBeginCheckDevice);
        }
        // The request is tested again, as in the original.
        if (g_SaveRequest_0076B304 != kOperationLoad5 && g_SaveRequest_0076B304 != kOperationLoad6) {
            MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
        }
    }
    CLoadSave_Finish_0056CC20(self);
    return SetState(self, kStateExit);
}

// Saves and shows the outcome. A new game that was saved goes on with the execution tutorial.
// @fn 0x0056D700 eax(ecx)
extern "C" int32_t CLoadSave_HandleSaving_0056D700(CLoadSave* self)
{
    int32_t level;
    if (self->operation == kOperationSave2) {
        level = kLevelNewGame;
        g_SaveProfile_007604B0->currentLevel = level;
    } else if (self->operation == kOperationSave4) {
        level = g_SaveProfile_007604B0->currentLevel;
    } else {
        level = kLevelNone;
    }

    Camera_t_EndScene_005B7700();
    if (CLoadSave_SaveProfile_0056CC80(self, level) != kStateSaved) {
        CLoadSave_ShowMessage_0056C570(0x26, 1);
        return SetState(self, kStateSaveFailed);
    }

    float seconds = (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
    self->messageTime = (int32_t)seconds;
    CLoadSave_ShowMessage_0056C570(0x29, 1);
    if (IsNewGameSavePage()) {
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
        ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t_GetInstance_00594D60(), true);
        g_0075CA04 = false;
    }
    return SetState(self, kStateSaveMessage);
}

static inline int32_t DeclineOverwrite(CLoadSave* self)
{
    g_NewGameSaveStarted_0075F0F0 = 0;
    CLoadSave_Finish_0056CC20(self);
    return SetState(self, kStateFinished);
}

static inline int32_t AcceptOverwrite(CLoadSave* self)
{
    g_SaveConfirmed_007064D7 = 1;
    return SetState(self, kStateOverwriteAccepted);
}

// The new game page asks with a message box of three answers. There answer 0 accepts and 1 declines.
static inline int32_t HandleNewGameOverwriteAnswer(CLoadSave* self)
{
    if (g_MessageBoxResult_0075CAC8 == 1) {
        return DeclineOverwrite(self);
    }
    if (g_MessageBoxResult_0075CAC8 == 0) {
        return AcceptOverwrite(self);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerThird) {
        return SetState(self, kStateBeginCheckDevice);
    }
    return kStay;
}

static inline int32_t HandleIngameOverwriteAnswer(CLoadSave* self)
{
    if (CLoadSave_IsCancelPressed_0056C510(self)) {
        return DeclineOverwrite(self);
    }
    if (CLoadSave_IsAcceptPressed_0056C4A0(self)) {
        return AcceptOverwrite(self);
    }
    return kStay;
}

// The answer to "overwrite this save?".
// @fn 0x0056D8E0 eax(ecx)
extern "C" int32_t CLoadSave_HandleOverwriteAnswer_0056D8E0(CLoadSave* self)
{
    return IsNewGameSavePage() ? HandleNewGameOverwriteAnswer(self) : HandleIngameOverwriteAnswer(self);
}

// Runs the current state of a load operation, and of the parts of saving that share its states.
// The first call starts `operation`. Returns the new state, or 1 (mostly) while nothing changes.
// @fn 0x0042E7E8 eax(ecx,s0)
extern "C" int32_t CLoadSave_InitialisingGameScreenHandler_0042E7E8(CLoadSave* self, int32_t operation)
{
    if (g_UseMemoryCard_0076B334 == 0) {
        self->result = 2;
        self->finished = 1;
        return SetState(self, kStateIdle);
    }
    if (self->firstCall != 0) {
        self->operation = operation;
        self->firstCall = 0;
        self->state = kStateBeginLoad;
    }

    // Two states can go straight on to the next one.
    for (;;) {
        switch (self->state) {
        case kStateBeginLoad:
            CLoadSave_BeginLoad_0056C8D0(self);
            if (self->state == kStateLoadStart) {
                continue;
            }
            return self->state;
        case kStateLoadStart:
            CLoadSave_HandleLoadStart_0056D0A0(self);
            if (self->state == kStateLoading) {
                continue;
            }
            return self->state;

        case kStateIdle:
        case kStateLoadDone:
            return CLoadSave_HandleLoadDone_0056CEE0(self);
        case kStateLoadDevicePrompt:
            return CLoadSave_HandleLoadDevicePrompt_0056D380(self);
        case kStateBeginCheckDevice:
            return CLoadSave_BeginCheckDevice_0056C8E0(self);
        case kStateCancelPrompt:
            return CLoadSave_HandleCancelPrompt_0056D4A0(self);
        case kStateDeviceFound:
            return SetState(self, kStateLoadStart);
        case kStateWait8:
        case kStateWait9:
            return self->state;
        case kStateSaving:
            return CLoadSave_HandleSaving_0056D700(self);
        case kStateNoSpace:
            return CLoadSave_HandleNoSpace_0056C960(self);
        case kStateContinuePrompt:
            return CLoadSave_HandleContinuePrompt_0056CE50(self);
        case kStateSaveFailed:
            return CLoadSave_HandleSaveFailedPrompt_0056CDC0(self);
        case kStateSaveMessage:
            return CLoadSave_WaitSaveMessage_0056C6E0(self);
        case kStateWriteSlot:
            return CLoadSave_WriteSlotAndReport_0056CA70(self);
        case kStateLoadCancelled:
        case kStateDone:
            return CLoadSave_HandleLoadCancelled_0056D040(self);
        case kStateLoading:
            return CLoadSave_HandleLoading_0056D800(self, 1);
        case kStateLoadMessage:
            return CLoadSave_HandleLoadMessage_0056CF90(self);
        case kStateLoadError:
            return CLoadSave_HandleLoadFailed_0056CFF0(self);
        case kStateNoSaves:
            return CLoadSave_HandleAcceptToExit_0056D5B0(self);
        case kStateLoadConfirm:
            CLoadSave_HandleLoadConfirm_0056D460(self);
            return kStay;
        case kStateBeginLoadCheck:
            return CLoadSave_BeginLoadCheck_0056D560(self);
        case kStateSetDone:
            return CLoadSave_SetDoneState_0056C790(self);

        case kStateLoadFailed:
            if (g_0075F0F3 != 0) {
                if (!CLoadSave_IsAcceptPressed_0056C4A0(self)) {
                    return kStay;
                }
                MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
            }
            self->result = 2;
            self->finished = 1;
            g_SaveOperationActive_0075F0F2 = 0;
            CLoadSave_Finish_0056CC20(self);
            return SetState(self, kStateLoadFailed);

        case kStateAbandoned:
            self->result = 2;
            self->finished = 1;
            CLoadSave_Finish_0056CC20(self);
            return SetState(self, kStateAbandoned);

        default: {
            // The text is not used; a debug build surely printed it.
            char message[256] = {};
            _snprintf(message, 255, "CLoadSave::InitialisingGameScreenHandler caught unsupported case %d\n",
                      self->state);
            return kStay;
        }
        }
    }
}

// Reads a whole save file into `out`. Returns 0 when it is good, 1 for a wrong size, 2 for a wrong
// version (the file has been read then) and 3 when it cannot be opened.
// @fn 0x0056E500 eax(ecx,s0,s1)
extern "C" int32_t ReadSaveFile_0056E500(SaveSlots_t* /*self*/, const wchar16* path, SaveProfile_t* out)
{
    char narrowPath[kMaxPath];
    uint32_t converted = 0;
    wcstombs_s_0061B799(&converted, narrowPath, kMaxPath, path, kMaxPath);
    BufferedStream* file = RawFile_Open_0053BCC0(narrowPath, 1);
    if (file == nullptr) {
        return 3;
    }

    int32_t expectedSize = (int32_t)GetSaveSize_0056E4F0();
    if (CallThis<int32_t>(VFUNC(file, 0x8), file) != expectedSize) {
        CallThis<void>(VFUNC(file, 0x18), file);  // close
        return 1;
    }
    CallThis<int32_t>(VFUNC(file, 0xC), file, out, expectedSize);
    CallThis<void>(VFUNC(file, 0x18), file);
    out->version[11] = '\0';
    return strcmp(out->version, g_SaveFileVersion_006B0C00) != 0 ? 2 : 0;
}

// Puts the version and the local time into the profile and copies it to the save buffer. The
// argument is not used.
// @fn 0x0056E7A0 void(ecx,s0)
extern "C" void PrepareSaveBuffer_0056E7A0(SaveSlots_t* /*self*/, int32_t /*unused*/)
{
    g_SaveResult_0076BB78 = kSaveResultPreparing;
    AT(SaveVersion, g_SaveProfile_007604B0, 0) = AT(const SaveVersion, g_SaveFileVersion_006B0C00, 0);

    SystemTime utc;
    TimeZoneInformation zone;
    SystemTime local;
    imp_GetSystemTime(&utc);
    imp_GetTimeZoneInformation(&zone);
    imp_SystemTimeToTzSpecificLocalTime(&zone, &utc, &local);
    // The day of the week and the milliseconds are not stored.
    g_SaveProfile_007604B0->month = local.month;
    g_SaveProfile_007604B0->day = local.day;
    g_SaveProfile_007604B0->year = local.year;
    g_SaveProfile_007604B0->hour = local.hour;
    g_SaveProfile_007604B0->minute = local.minute;
    g_SaveProfile_007604B0->second = local.second;

    uint32_t size = (uint32_t)GetSaveSize_0056E4F0();
    memset(g_SaveBuffer_0076BB6C, 0, size);
    memcpy(g_SaveBuffer_0076BB6C, g_SaveProfile_007604B0, sizeof(SaveProfile_t));
}

// Fills the slot list from the save files on disk.
// @fn 0x00434796 void(ecx)
extern "C" void SaveSlots_t_ScanSlots_00434796(SaveSlots_t* self)
{
    self->scanned = true;
    for (uint32_t i = 0; i < kNumSlots; i++) {
        GetSlot(self, i)->status = kSlotEmpty;
    }

    wchar16 path[kMaxPath] = {};
    for (uint32_t i = 0; i < kNumSlots; i++) {
        GetSlotPath_0056ED10(self, i, path);
        if (SaveFileExists_0056EBD0(path) && ReadSlotInfo_0056E5F0(self, path, GetSlot(self, i)) != 0) {
            GetSlot(self, i)->status = kSlotBad;
        }
    }
}

// Writes the profile to the chosen slot's file; the outcome goes to g_SaveResult. A file that was
// only partly written is not noticed.
// @fn 0x0056EE30 void(ecx)
extern "C" void WriteSlotFile_0056EE30(SaveSlots_t* self)
{
    const uint32_t kAttributeNormal = 0x80;
    const uint32_t kGenericWrite = 0x40000000;
    const uint32_t kCreateAlways = 2;

    wchar16 path[kMaxPath];
    g_SaveResult_0076BB78 = kSaveResultOk;
    GetSlotPath_0056ED10(self, g_SaveSlot_0076B314, path);
    imp_SetFileAttributesW(path, kAttributeNormal);
    void* file = imp_CreateFileW(path, kGenericWrite, 0, nullptr, kCreateAlways, kAttributeNormal, nullptr);
    if (file == (void*)(intptr_t)-1) {
        g_SaveResult_0076BB78 = kSaveResultError;
        g_SaveCreateFailed_0076BB74 = 1;
        return;
    }

    PrepareSaveBuffer_0056E7A0(self, 2);
    uint32_t bytesWritten = 0;
    uint32_t size = (uint32_t)GetSaveSize_0056E4F0();
    if (!imp_WriteFile(file, g_SaveBuffer_0076BB6C, size, &bytesWritten, nullptr)) {
        g_SaveResult_0076BB78 = kSaveResultError;
        g_SaveCreateFailed_0076BB74 = 0;
    }
    imp_CloseHandle(file);
}
