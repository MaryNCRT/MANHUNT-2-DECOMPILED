// The second half of CLoadSave, the save/load/delete state machine: the handlers for the answers to
// its message screens, and the save files themselves (paths, slot list, free space, delete).
//
// A handler returns the state it moved to, or 1 when it stays where it is.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SaveSlots_t.h"

typedef char16_t wchar16;

static const int32_t kNumSlots = 8;
static const int32_t kMaxPath = 260;

struct SystemTime {
    uint16_t year, month, dayOfWeek, day, hour, minute, second, milliseconds;
};

struct FileTime {
    uint32_t low, high;
};

// One entry of SaveSlots_t, which starts at offset 8: what the menu shows of a save file.
struct SaveSlot_t {
    int32_t status;  // SlotStatus
    int32_t currentLevel;
    int32_t unk_8;   // copy of SaveProfile_t +A8
    SystemTime time;
    char version[12];
    int32_t difficulty;
    int32_t lastCompletedLevel;
};
MH2_SIZE(SaveSlot_t, 0x30);

extern "C" {
int32_t AlwaysTrue_004202E6();
int32_t ReturnZero_004E08D0();
uint32_t Clock_t_GetElapsedMs_004B1840();
float GetElapsedSeconds_004C5980();
void DisableCheats_0056F080();
void ApplyWidescreen_00547DE0();

word_t CLoadSave_ClearOperation_0056C470(CLoadSave* self, word_t callerEax);
int32_t CLoadSave_IsAcceptPressed_0056C4A0(CLoadSave* self);
int32_t CLoadSave_IsCancelPressed_0056C510(CLoadSave* self);
word_t CLoadSave_ShowMessage_0056C570(word_t message, word_t a2);
void CLoadSave_ShowCheckingMessage_0056C930();

void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
void InputState_t_ConsumeButtons_0056F390(InputState_t* self);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
void CMhGlobalData_SetLanguage_0056BB70(CMhGlobalData* self, word_t language, word_t a2);

void SaveSlots_t_ScanSlots_00434796(SaveSlots_t* self);
int32_t ReadSaveFile_0056E500(SaveSlots_t* self, const wchar16* path, SaveProfile_t* out);
word_t GetSaveSize_0056E4F0();
void GetSlotPath_0056ED10(SaveSlots_t* self, int32_t slot, wchar16* outPath);
Heap_t* GetHeap_00580E30();
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
int32_t vsnwprintf_s_0061B9DC(wchar16* out, uint32_t size, uint32_t maxCount, const wchar16* format, __builtin_va_list args);

int32_t imp_SHGetFolderPathW(void* window, int32_t folder, void* token, uint32_t flags, wchar16* path);
int32_t imp_SHCreateDirectoryExW(void* window, const wchar16* path, const void* security);
int32_t imp_PathAppendW(wchar16* path, const wchar16* more);
int32_t imp_PathFileExistsW(const wchar16* path);
int32_t imp_SystemTimeToFileTime(const SystemTime* systemTime, FileTime* fileTime);
int32_t imp_CompareFileTime(const FileTime* a, const FileTime* b);
void* imp_LoadLibraryW(const wchar16* name);
int32_t imp_FreeLibrary(void* library);
int32_t imp_GetDiskFreeSpaceW(const wchar16* root, uint32_t* sectorsPerCluster, uint32_t* bytesPerSector,
                              uint32_t* freeClusters, uint32_t* totalClusters);
void* imp_FindFirstFileW(const wchar16* path, void* findData);
int32_t imp_FindClose(void* find);
int32_t imp_DeleteFileW(const wchar16* path);
int32_t imp_SetFileAttributesW(const wchar16* path, uint32_t attributes);

extern CLoadSave g_LoadSave_007605F0;
extern CTextOverlay g_SystemOverlay_006C6BB8;  // controller, disc and save messages
extern CMhGlobalData g_GlobalData_007604AC;
extern int32_t g_GameDifficulty_007604B4;      // the difficulty field of g_GlobalData
extern int32_t g_SystemOverlayActive_006CCF50; // the isActive field of g_SystemOverlay
extern InputState_t g_InputState_0076BE7C;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern SaveProfile_t* g_SaveBuffer_0076BB6C;   // a save file as read or to be written
extern int32_t g_SaveResult_0076BB78;          // SaveResult
extern int32_t g_SaveSlot_0076B314;            // the slot chosen in the menu
extern int32_t g_SaveRequest_0076B304;         // which save or load operation the menu asked for (?)
extern int32_t g_Language_007605DC;
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxResult_0075CAC8;    // -1 while open, then the chosen answer
extern int32_t g_0075C9D4;
extern uint8_t g_SaveConfirmed_007064D7;       // (?)
extern uint8_t g_NewGameSaveStarted_0075F0F0;        // (?)
extern uint8_t g_0075F0F1;                     // (?) set by every SaveAndRun update
extern uint8_t g_SaveOperationActive_0075F0F2; // (?)
extern uint8_t g_0075F0F3;
extern uint8_t vt_CLoadSave_006673C0[];
}
// @abi 0x004202E6 eax()
// @abi 0x004E08D0 eax()
// @abi 0x004B1840 eax()
// @abi 0x004C5980 st0()
// @abi 0x0056F080 void()
// @abi 0x00547DE0 void()
// @abi 0x0056C470 eax(ecx,eax)
// @abi 0x0056C4A0 eax(ecx)
// @abi 0x0056C510 eax(ecx)
// @abi 0x0056C570 eax(s0,s1)
// @abi 0x0056C930 void()
// @abi 0x0058A0E0 void(ecx,s0)
// @abi 0x0056F390 void(ecx)
// @abi 0x00562DF0 eax()
// @abi 0x005622E0 void(ecx)
// @abi 0x0056BB70 void(ecx,s0,s1)
// @abi 0x00434796 void(ecx)
// @abi 0x0056E500 eax(ecx,s0,s1)
// @abi 0x0056E4F0 eax()
// @abi 0x00580E30 eax()
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x0061B9DC eax(s0,s1,s2,s3,s4)

// Values of CLoadSave::state whose meaning shows in these handlers.
enum LoadSaveState {
    kStay = 1,  // returned only: no change of state
    kStateCheckDevice = 2,
    kStateCheckingLoadDevice = 4,
    kStateBeginCheckDevice = 5,
    kStateSlotUsed = 0x0D,
    kStateNoDevice = 0x15,
    kStateSlotEmpty = 0x1B,
    kStateFinished = 0x1F,
    kStateContinueDeclined = 0x20,
    kStateLoadStart = 0x24,
    kStateLoadFailed = 0x25,
    kStateLoadDone = 0x26,
    kStateLoadMessage = 0x27,
    kStateLoadError = 0x28,
    kStateDone = 0x32,
    kStateExit = 0x3B,
};

enum LoadSaveOperation {
    kOperationLoad1 = 1,
    kOperationSave2 = 2,
    kOperationSave4 = 4,
    kOperationLoad5 = 5,
    kOperationLoad6 = 6,
    kOperationLoad7 = 7,
};

enum SlotStatus { kSlotBad = -1, kSlotUsed = 0, kSlotEmpty = 1 };

enum SaveResult { kSaveResultOk = 3, kSaveResultError = 5 };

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

// The game clock in seconds.
static inline float ElapsedSeconds()
{
    return (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
}

// Closes the message screen and ends the running operation. Returns the unchanged state.
// @fn 0x0056CC20 eax(ecx)
extern "C" int32_t CLoadSave_Finish_0056CC20(CLoadSave* self)
{
    g_SaveConfirmed_007064D7 = 0;
    self->messageTime = -1;
    g_SystemOverlayActive_006CCF50 = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_SystemOverlay_006C6BB8, 0);
    g_MessageBoxOpen_0075C948 = 0;
    CLoadSave_ShowMessage_0056C570(0, 1);
    self->firstCall = 1;
    AT(int32_t, self, 0xAD30) = 0;
    self->operation = 0;
    InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
    return self->state;
}

// Shows the message for the chosen slot: no device, empty, or used.
// @fn 0x0056CB60 eax(ecx)
extern "C" int32_t CLoadSave_HandleSlotState_0056CB60(CLoadSave* self)
{
    if (!AlwaysTrue_004202E6()) {
        CLoadSave_ShowMessage_0056C570(0x20, 1);
        return SetState(self, kStateNoDevice);
    }
    if (GetSlot(Slots(self), g_SaveSlot_0076B314)->status == kSlotEmpty) {
        CLoadSave_ShowMessage_0056C570(0x21, 1);
        return SetState(self, kStateSlotEmpty);
    }
    CLoadSave_ShowMessage_0056C570(0x24, 1);
    return SetState(self, kStateSlotUsed);
}

// @fn 0x0056CBC0 eax(ecx)
extern "C" CLoadSave* CLoadSave_Ctor_0056CBC0(CLoadSave* self)
{
    self->vtable = (void**)vt_CLoadSave_006673C0;
    self->enabled = 0;
    self->result = 0;
    // The original keeps its zero in eax across this call; see CLoadSave_ClearOperation.
    int32_t zero = (int32_t)CLoadSave_ClearOperation_0056C470(self, 0);
    self->finished = zero;
    self->operation = zero;
    self->slot = zero;
    AT(int32_t, self, 0xAD4C) = zero;
    AT(int32_t, self, 0xAD10) = zero;
    AT(int32_t, self, 0xAD30) = zero;
    self->messageTime = -1;
    AT(int32_t, self, 0xAD48) = -1;
    self->inputChecked = 1;
    return self;
}

// "Saving failed": give up, or try again.
// @fn 0x0056CDC0 eax(ecx)
extern "C" int32_t CLoadSave_HandleSaveFailedPrompt_0056CDC0(CLoadSave* self)
{
    if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
        CLoadSave_Finish_0056CC20(self);
        g_NewGameSaveStarted_0075F0F0 = 0;
        g_SaveOperationActive_0075F0F2 = 0;
        return SetState(self, kStateFinished);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
        if (self->operation == kOperationSave2) {
            return SetState(self, kStateBeginCheckDevice);
        }
        if (self->operation == kOperationSave4) {
            return SetState(self, kStateLoadFailed);
        }
    }
    return self->state;
}

// @fn 0x0056CE20 eax(ecx)
extern "C" int32_t CLoadSave_HandleFinishPrompt_0056CE20(CLoadSave* self)
{
    if (g_MessageBoxResult_0075CAC8 == kAnswerYes || g_MessageBoxResult_0075CAC8 == kAnswerNo) {
        g_NewGameSaveStarted_0075F0F0 = 0;
        CLoadSave_Finish_0056CC20(self);
        return SetState(self, kStateFinished);
    }
    return self->state;
}

// @fn 0x0056CE50 eax(ecx)
extern "C" int32_t CLoadSave_HandleContinuePrompt_0056CE50(CLoadSave* self)
{
    if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
        g_NewGameSaveStarted_0075F0F0 = 0;
        CLoadSave_ShowMessage_0056C570(0x28, 1);
        return SetState(self, kStateContinueDeclined);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
        if (self->operation != kOperationLoad1) {
            g_NewGameSaveStarted_0075F0F0 = 0;
            CLoadSave_Finish_0056CC20(self);
            return SetState(self, kStateFinished);
        }
        // Halts the whole game for three seconds.
        uint32_t start = Clock_t_GetElapsedMs_004B1840();
        while (Clock_t_GetElapsedMs_004B1840() - start < 3000) {
        }
        return kStay;
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerThird) {
        return SetState(self, kStateBeginCheckDevice);
    }
    return kStay;
}

// Keeps the "loaded" message up while messageTime, used as a counter of calls here, is at most 50;
// then takes over the difficulty of the loaded profile and finishes.
// @fn 0x0056CEE0 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadDone_0056CEE0(CLoadSave* self)
{
    if (self->messageTime <= 50) {
        self->messageTime++;
        return kStay;
    }

    if (self->operation == kOperationLoad1) {
        if (g_SaveProfile_007604B0->currentLevel >= 0) {
            g_GameDifficulty_007604B4 = g_SaveProfile_007604B0->difficulty;
        } else {
            g_GameDifficulty_007604B4 = -1;
        }
    } else if (self->operation == kOperationLoad5) {
        if (ReturnZero_004E08D0() && self->state == kStateLoadDone) {
            g_0075F0F3 = 1;
            CLoadSave_ShowMessage_0056C570(0x27, 1);
            return SetState(self, kStateLoadError);
        }
    }

    g_0075C9D4 = 0;
    self->result = 1;
    self->finished = 1;
    DisableCheats_0056F080();
    return CLoadSave_Finish_0056CC20(self);
}

// For save request 5 the message stays up for more than three seconds.
// @fn 0x0056CF90 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadMessage_0056CF90(CLoadSave* self)
{
    if (g_SaveRequest_0076B304 == 5) {
        float now = ElapsedSeconds();
        if (!((double)now - self->messageTime > 3.0)) {
            return self->state;
        }
    }
    CLoadSave_Finish_0056CC20(self);
    return SetState(self, kStateLoadDone);
}

// @fn 0x0056CFF0 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadFailed_0056CFF0(CLoadSave* self)
{
    if (self->state != 6 && self->state != 7) {
        if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
            return SetState(self, kStateLoadStart);
        }
        if (g_MessageBoxResult_0075CAC8 != kAnswerNo) {
            return kStay;
        }
        self->result = 2;
        self->finished = 1;
    }
    CLoadSave_Finish_0056CC20(self);
    return SetState(self, kStateLoadFailed);
}

// @fn 0x0056D040 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadCancelled_0056D040(CLoadSave* self)
{
    int32_t operation = self->operation;
    self->result = 2;
    self->finished = 1;
    if (operation == kOperationLoad6) {
        g_SaveOperationActive_0075F0F2 = 0;
        CLoadSave_Finish_0056CC20(self);
        return SetState(self, kStateDone);
    }
    if (operation == kOperationLoad7) {
        g_NewGameSaveStarted_0075F0F0 = 0;
        CLoadSave_Finish_0056CC20(self);
        return SetState(self, kStateDone);
    }
    self->state = kStateDone;
    return CLoadSave_Finish_0056CC20(self);
}

// Reads a save file into the save buffer and fills the slot from it. Returns 0, or 2 on failure.
// @fn 0x0056E5F0 eax(ecx,s0,s1)
extern "C" int32_t ReadSlotInfo_0056E5F0(SaveSlots_t* self, const wchar16* path, SaveSlot_t* slot)
{
    if (ReadSaveFile_0056E500(self, path, g_SaveBuffer_0076BB6C) != 0) {
        slot->status = kSlotBad;
        return 2;
    }
    const SaveProfile_t* profile = g_SaveBuffer_0076BB6C;
    slot->status = kSlotUsed;
    int32_t i = 0;
    do {
        slot->version[i] = profile->version[i];
    } while (profile->version[i++] != '\0');
    slot->time = AT(const SystemTime, profile, 0x8C);
    slot->currentLevel = profile->currentLevel;
    slot->unk_8 = AT(const int32_t, profile, 0xA8);
    slot->difficulty = profile->difficulty;
    slot->lastCompletedLevel = profile->lastCompletedLevel;
    return 0;
}

// Copies the save buffer over the profile and applies its language and widescreen setting.
// @fn 0x0056E900 void()
extern "C" void CommitSaveBuffer_0056E900()
{
    memcpy(g_SaveProfile_007604B0, g_SaveBuffer_0076BB6C, 0x1582FC);
    CMhGlobalData_SetLanguage_0056BB70(&g_GlobalData_007604AC, g_Language_007605DC, 1);
    ApplyWidescreen_00547DE0();
}

// @fn 0x0056C830 eax(ecx)
extern "C" int32_t CLoadSave_LoadSlot_0056C830(CLoadSave* self)
{
    wchar16 path[kMaxPath];
    GetSlotPath_0056ED10(Slots(self), self->slot, path);
    ReadSlotInfo_0056E5F0(Slots(self), path, GetSlot(Slots(self), self->slot));
    if (GetSlot(Slots(self), self->slot)->status == kSlotUsed) {
        CommitSaveBuffer_0056E900();
        return SetState(self, kStateLoadDone);
    }
    return SetState(self, kStateLoadFailed);
}

// @fn 0x0056D460 eax(ecx)
extern "C" int32_t CLoadSave_HandleLoadConfirm_0056D460(CLoadSave* self)
{
    if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
        CLoadSave_ShowMessage_0056C570(0x1B, 0);
        return SetState(self, kStateLoadStart);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
        g_SaveOperationActive_0075F0F2 = 0;
        return CLoadSave_Finish_0056CC20(self);
    }
    return kStay;
}

// @fn 0x0056D4A0 eax(ecx)
extern "C" int32_t CLoadSave_HandleCancelPrompt_0056D4A0(CLoadSave* self)
{
    if (g_MessageBoxResult_0075CAC8 != kAnswerYes) {
        if (CLoadSave_IsCancelPressed_0056C510(self)) {
            return SetState(self, kStateCheckDevice);
        }
        return kStay;
    }

    if (self->operation == kOperationLoad1) {
        return SetState(self, 0x19);
    }
    if (self->operation != kOperationLoad6) {
        return SetState(self, kStateDone);
    }
    if (g_0075F0F1) {
        // Starts over as save request 6, with its own message (?)
        CLoadSave_Finish_0056CC20(self);
        self->firstCall = 0;
        g_0075F0F1 = 0;
        g_NewGameSaveStarted_0075F0F0 = 1;
        g_SaveRequest_0076B304 = 6;
        CLoadSave_ShowMessage_0056C570(0x2C, 1);
        return SetState(self, 0x19);
    }
    CLoadSave_Finish_0056CC20(self);
    g_SaveOperationActive_0075F0F2 = 0;
    g_NewGameSaveStarted_0075F0F0 = 0;
    MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
    return SetState(self, 0x2E);
}

// @fn 0x0056D560 eax(ecx)
extern "C" int32_t CLoadSave_BeginLoadCheck_0056D560(CLoadSave* self)
{
    CLoadSave_ShowCheckingMessage_0056C930();
    self->messageTime = (int32_t)ElapsedSeconds();
    return SetState(self, kStateCheckingLoadDevice);
}

// Returns 0, not 1, while waiting.
// @fn 0x0056D5B0 eax(ecx)
extern "C" int32_t CLoadSave_HandleAcceptToExit_0056D5B0(CLoadSave* self)
{
    self->inputChecked = 1;
    if (CLoadSave_IsAcceptPressed_0056C4A0(self)) {
        CLoadSave_Finish_0056CC20(self);
        return SetState(self, kStateExit);
    }
    return 0;
}

// On PC the storage device is always there, so only the first part ever runs.
// @fn 0x0056D680 eax(ecx)
extern "C" int32_t CLoadSave_HandleSaveDevicePrompt_0056D680(CLoadSave* self)
{
    if (AlwaysTrue_004202E6()) {
        g_MessageBoxOpen_0075C948 = 0;
        SaveSlots_t_ScanSlots_00434796(Slots(self));
        return SetState(self, 0);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
        return SetState(self, kStateCheckDevice);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
        return SetState(self, kStateBeginCheckDevice);
    }
    if (g_MessageBoxResult_0075CAC8 == kAnswerThird) {
        CLoadSave_Finish_0056CC20(self);
        MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
        return SetState(self, kStateExit);
    }
    return kStay;
}

// The outcome of the last file operation.
// @fn 0x004156FC eax()
extern "C" int32_t GetSaveResult_004156FC()
{
    return g_SaveResult_0076BB78;
}

// The slot with the latest save time; 0 when no slot is used.
// @fn 0x0056E690 eax(ecx)
extern "C" uint32_t SaveSlots_t_FindNewestSlot_0056E690(SaveSlots_t* self)
{
    uint32_t newest = 0;
    bool first = true;
    FileTime time;
    FileTime newestTime;
    for (uint32_t i = 0; i < kNumSlots; i++) {
        const SaveSlot_t* slot = GetSlot(self, i);
        if (slot->status != kSlotUsed) {
            continue;
        }
        imp_SystemTimeToFileTime(&slot->time, &time);
        if (first) {
            newestTime = time;
            first = false;
            newest = i;
        } else if (imp_CompareFileTime(&time, &newestTime) == 1) {
            newestTime = time;
            newest = i;
        }
    }
    return newest;
}

// Loads the chosen slot, or for operation 1 the newest one. Operations 6 and 7 only read the
// slot list. The argument is not used.
// @fn 0x0056D800 eax(ecx,s0)
extern "C" int32_t CLoadSave_HandleLoading_0056D800(CLoadSave* self, word_t /*unused*/)
{
    if (!Slots(self)->scanned) {
        SaveSlots_t_ScanSlots_00434796(Slots(self));
        if (GetSaveResult_004156FC() == kSaveResultError) {
            CLoadSave_ShowMessage_0056C570(0x27, 1);
            return SetState(self, kStateLoadError);
        }
    }

    if (self->operation == kOperationLoad6 || self->operation == kOperationLoad7) {
        SaveSlots_t_ScanSlots_00434796(Slots(self));
        return CLoadSave_Finish_0056CC20(self);
    }
    if (self->operation == kOperationLoad1) {
        self->slot = (int32_t)SaveSlots_t_FindNewestSlot_0056E690(Slots(self));
        if (GetSlot(Slots(self), self->slot)->status == kSlotEmpty) {
            return SetState(self, kStateLoadFailed);
        }
    }

    if (CLoadSave_LoadSlot_0056C830(self) == kStateLoadDone) {
        self->messageTime = (int32_t)GetElapsedSeconds_004C5980();
        CLoadSave_ShowMessage_0056C570(0x2A, 1);
        return SetState(self, kStateLoadMessage);
    }
    if (self->operation == kOperationLoad1) {
        return SetState(self, kStateLoadFailed);
    }
    CLoadSave_ShowMessage_0056C570(0x27, 1);
    return SetState(self, kStateLoadError);
}

// Builds "<local application data>\Rockstar Games\Manhunt 2\<folder>\<file>" in a buffer of 260
// characters; folder may be null. With createFolder a missing folder is made.
// @fn 0x0056E470 al(s0,s1,s2,s3:b)
extern "C" bool GetSavePath_0056E470(wchar16* outPath, const wchar16* folder, const wchar16* file, bool createFolder)
{
    const int32_t kLocalAppData = 0x1C;  // CSIDL_LOCAL_APPDATA
    if (imp_SHGetFolderPathW(nullptr, kLocalAppData, nullptr, 0, outPath) < 0) {
        outPath[0] = 0;
        return false;
    }
    imp_PathAppendW(outPath, u"Rockstar Games\\Manhunt 2");
    if (folder != nullptr) {
        imp_PathAppendW(outPath, folder);
    }
    if (createFolder && !imp_PathFileExistsW(outPath)) {
        if (imp_SHCreateDirectoryExW(nullptr, outPath, nullptr) != 0) {
            return false;
        }
    }
    imp_PathAppendW(outPath, file);
    return true;
}

// Sets both outputs only when drive C has more free space than a save file needs; otherwise they
// stay untouched, and the caller does not initialise them. The byte count is 32-bit and wraps on
// any large disk. The library is freed only when the query fails. All as in the original.
// @fn 0x0056E710 void(ecx,s0,s1)
extern "C" void SaveSlots_t_CheckDiskSpace_0056E710(SaveSlots_t* /*self*/, uint8_t* outDeviceOk, int32_t* outResult)
{
    void* library = imp_LoadLibraryW(u"KERNEL32.DLL");
    if (library == nullptr) {
        return;
    }
    uint32_t sectorsPerCluster = 0;
    uint32_t bytesPerSector = 0;
    uint32_t freeClusters = 0;
    uint32_t totalClusters = 0;
    if (imp_GetDiskFreeSpaceW(u"C:\\", &sectorsPerCluster, &bytesPerSector, &freeClusters, &totalClusters) != 1) {
        imp_FreeLibrary(library);
        return;
    }
    uint32_t needed = (uint32_t)GetSaveSize_0056E4F0();
    if (freeClusters * bytesPerSector * sectorsPerCluster > needed) {
        *outResult = 0;
        *outDeviceOk = 1;
    }
}

// @fn 0x0056E8D0 void()
extern "C" void AllocSaveBuffer_0056E8D0()
{
    uint32_t size = (uint32_t)GetSaveSize_0056E4F0();
    g_SaveBuffer_0076BB6C = (SaveProfile_t*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), size);
    memset(g_SaveBuffer_0076BB6C, 0, size);
}

// @fn 0x0056EBD0 al(s0)
extern "C" bool SaveFileExists_0056EBD0(const wchar16* path)
{
    uint32_t findData[0x250 / 4];  // WIN32_FIND_DATAW
    void* find = imp_FindFirstFileW(path, findData);
    if (find == (void*)(intptr_t)-1) {
        return false;
    }
    imp_FindClose(find);
    return true;
}

// @fn 0x0056EC40 al(ecx)
extern "C" bool SaveSlots_t_HasAnySave_0056EC40(SaveSlots_t* self)
{
    for (int32_t i = 0; i < kNumSlots; i++) {
        if (GetSlot(self, i)->status == kSlotUsed) {
            return true;
        }
    }
    return false;
}

// @fn 0x0056EC60 al(ecx)
extern "C" bool SaveSlots_t_AreAllSlotsEmpty_0056EC60(SaveSlots_t* self)
{
    for (int32_t i = 0; i < kNumSlots; i++) {
        if (GetSlot(self, i)->status != kSlotEmpty) {
            return false;
        }
    }
    return true;
}

// Formats into a buffer that is always taken to hold 32 characters.
// @fn 0x0056EC80 void(s0,s1,s2)
extern "C" void FormatWide_0056EC80(wchar16* out, uint32_t maxCount, const wchar16* format, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, format);
    vsnwprintf_s_0061B9DC(out, 32, maxCount, format, args);
    __builtin_va_end(args);
}

// The full path of a slot's save file, in a buffer of 260 characters. Creates the folder.
// @fn 0x0056ED10 void(ecx,s0,s1)
extern "C" void GetSlotPath_0056ED10(SaveSlots_t* /*self*/, int32_t slot, wchar16* outPath)
{
    wchar16 fileName[32];
    FormatWide_0056EC80(fileName, 32, u"MH2_%02d.sav", slot);
    GetSavePath_0056E470(outPath, u"savegames", fileName, true);
}

// Deletes the chosen slot's file; a write-protected one is made normal first.
// @fn 0x0056EF30 void(ecx)
extern "C" void DeleteSlotFile_0056EF30(SaveSlots_t* self)
{
    const uint32_t kAttributeNormal = 0x80;
    wchar16 path[kMaxPath];
    GetSlotPath_0056ED10(self, g_SaveSlot_0076B314, path);
    g_SaveResult_0076BB78 = kSaveResultOk;
    if (!imp_DeleteFileW(path)) {
        imp_SetFileAttributesW(path, kAttributeNormal);
        if (!imp_DeleteFileW(path)) {
            g_SaveResult_0076BB78 = kSaveResultError;
        }
    }
}
