// The full-screen save messages ("Saving", "No memory card", ...) and the small state handlers
// of CLoadSave, the save/load/delete state machine.
//
// A handler returns the state it moved to, or 1 when it stays where it is.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SaveSlots_t.h"

typedef uint16_t wchar16;

extern "C" {
void DrawFullScreenRect_00549FC0(int32_t red, int32_t green, int32_t blue, int32_t alpha);
void CIm_t_DrawScanlines_0060B530(int32_t red, int32_t green, int32_t blue, int32_t alpha);
void DrawPromptScreen_00548070(const wchar16* text1, const wchar16* text2, const wchar16* text3, const wchar16* text4);
bool IsMessageScreenDialog_00549D30();
int32_t CText_CopyText_0056B6A0(CText* self, const char* key, wchar16* out);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void WideToChar_0053ED10(char* out, const wchar16* text);
void PrintfText_005492A0(float x, float y, float scaleX, float scaleY, int32_t font, const char* format, ...);
int32_t WideStrSizeBytes_0056BAC0(const wchar16* text);
void GetLevelNameText_00547490(int32_t level, wchar16** outNumber, wchar16** outName);

int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
int32_t CTextOverlay_SetTextByKey_0058B360(CTextOverlay* self, const char* key, int32_t playSound);
void CTextOverlay_Update_0058A3D0(CTextOverlay* self, int32_t timeStepMs, int32_t playSound);
void CTextOverlay_Render_0058ACB0(CTextOverlay* self);

MenuManager_t* MenuManager_t_GetInstance_00562DF0();
bool MenuManager_t_IsIngamePage_00561BE0(MenuManager_t* self);
void* MenuManager_t_GetSavePageName_00561BD0();  // a String_t
bool MenuManager_t_IsPreviousPage_00562480(MenuManager_t* self, const void* name);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const void* name, int32_t a2);
void MenuManager_t_SetNoiseLayersEnabled_00562A80(MenuManager_t* self, bool enabled);

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void CMhGlobalData_ResetProfile_0056BFF0(CMhGlobalData* self, int32_t a1);
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
uint32_t Clock_t_GetElapsedMs_004B1840();
void Camera_t_EndScene_005B7700();
int32_t AlwaysTrue_004202E6();
int32_t ReturnZero_004E08D0();

void* SaveSlots_t_Ctor_0056ECA0(SaveSlots_t* self);
void SaveSlots_t_CheckDiskSpace_0056E710(SaveSlots_t* self, uint8_t* outDeviceOk, int32_t* outResult);
void SaveSlots_t_ScanSlots_00434796(SaveSlots_t* self);
void WriteSlotFile_0056EE30(SaveSlots_t* self);
int32_t GetSaveResult_004156FC();
word_t CLoadSave_ShowMessage_0056C570(word_t message, word_t a2);

extern CText g_GlobalText_0075FC9C;
extern CTextOverlay g_SystemOverlay_006C6BB8;   // controller, disc and save messages
extern CMhGlobalData g_GlobalData_007604AC;
extern char g_TextBuffer_0075CC50[];
extern wchar16 g_EmptyText_0075CD28[];
extern int32_t g_MessageBoxShown_0075CD20;      // (?)
extern int32_t g_MessageBoxResult_0075CAC8;     // -1 while open, then the chosen answer
extern int32_t g_SaveRequest_0076B304;          // which save or load operation the menu asked for (?)
extern char g_SaveVersion_006EBF80[];
extern int32_t g_InputEnabled_006B17C4;
extern uint8_t g_ButtonsDown_0076BE8C;          // low byte of the button mask
extern uint8_t g_ButtonsPrevious_0076BE98;      // the same, one frame earlier
extern uint8_t g_SaveConfirmed_007064D7;        // (?)
extern uint8_t g_NewGameSaveStarted_0075F0F0;         // (?)
extern int32_t g_LevelNumber_006ECBA0;
extern uint8_t vt_CLoadSave_006673C0[];
}
// @abi 0x00549FC0 void(s0,s1,s2,s3)
// @abi 0x0060B530 void(s0,s1,s2,s3)
// @abi 0x00548070 void(s0,s1,s2,s3)
// @abi 0x00549D30 al()
// @abi 0x0056B6A0 eax(ecx,s0,s1)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056BAC0 eax(s0)
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
// @abi 0x0058A3D0 void(ecx,s0,s1)
// @abi 0x0058ACB0 void(ecx)
// @abi 0x00562DF0 eax()
// @abi 0x00561BE0 al(ecx)
// @abi 0x00561BD0 eax()
// @abi 0x00562480 al(ecx,s0)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562A80 void(ecx,s0:b)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0056BFF0 void(ecx,s0)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x004B1840 eax()
// @abi 0x005B7700 void()
// @abi 0x004202E6 eax()
// @abi 0x004E08D0 eax()
// @abi 0x0056ECA0 eax(ecx)
// @abi 0x0056E710 void(ecx,s0,s1)
// @abi 0x00434796 void(ecx)
// @abi 0x0056EE30 void(ecx)
// @abi 0x004156FC eax()
// @abi 0x0056C570 eax(s0,s1)

// Values of CLoadSave::state whose meaning shows in these handlers.
enum LoadSaveState {
    kStay = 1,  // returned only: no change of state
    kStateCheckDevice = 2,
    kStateBeginCheckDevice = 5,
    kStateNoCardPrompt = 6,  // waits for the answer to kMessageNoCardLoad
    kStateDeviceFound = 7,
    kStateSaving = 0x0F,
    kStateDone = 0x32,
};

// Values of CLoadSave::operation.
enum { kOperationLoad5 = 5, kOperationLoad6 = 6 };

// Message screens. MessageScreen_Update draws the plain ones; for the prompts SetMessageScreen opens a
// message box, whose answer ends up in g_MessageBoxResult.
enum {
    kMessageNone = 0,
    kMessageNoCardLoad = 0x0A,  // prompt "NOMC_LD"
    kMessageNoSpace = 0x0F,     // prompt "IN_SPA2"
    kMessageNand3 = 0x10,       // prompt "NAND_03"
    kMessageSaving = 0x1A,      // plain "SAVING"
    kMessageSaveFailed = 0x26,  // prompt "SAV_FAI"
};

static const int32_t kSaveFailed = 5;  // GetSaveResult

static inline wchar16* GetText(const char* key)
{
    return CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, nullptr);
}

static inline void DrawBlackScreen()
{
    DrawFullScreenRect_00549FC0(0, 0, 0, 255);
}

// Finishes and draws the message that was put in the system overlay.
static inline void DrawOverlay()
{
    CTextOverlay_Update_0058A3D0(&g_SystemOverlay_006C6BB8, -1, 1);
    CTextOverlay_Render_0058ACB0(&g_SystemOverlay_006C6BB8);
}

static inline void DrawOverlayText(const wchar16* text)
{
    CTextOverlay_SetText_0058B2B0(&g_SystemOverlay_006C6BB8, text, 0, -1);
    DrawOverlay();
}

static inline void DrawOverlayKey(const char* key)
{
    CTextOverlay_SetTextByKey_0058B360(&g_SystemOverlay_006C6BB8, key, 0);
    DrawOverlay();
}

static inline void DrawScanlines()
{
    CIm_t_DrawScanlines_0060B530(0, 0, 0, 32);
}

// Prints one line of text with the default font.
static inline void PrintLine(const char* key, float x, float y)
{
    wchar16 text[80];
    CText_CopyText_0056B6A0(&g_GlobalText_0075FC9C, key, text);
    WideToChar_0053ED10(g_TextBuffer_0075CC50, text);
    PrintfText_005492A0(x, y, 1.0f, 1.0f, 1, g_TextBuffer_0075CC50);
}

static inline int32_t SetState(CLoadSave* self, int32_t state)
{
    self->state = state;
    return state;
}

static inline SaveSlots_t* Slots(CLoadSave* self)
{
    return (SaveSlots_t*)self->slots;
}

// The game clock in seconds.
static inline float ElapsedSeconds()
{
    return (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
}

// "Creating save, do not remove the card".
// @fn 0x00549EF0 void()
extern "C" void DrawCreatingSave_00549EF0()
{
    PrintLine("CREATIN", 0.23f, 0.28f);
    PrintLine("NO_REMV", 0.1f, 0.5f);
}

// "No memory card". In game, or for save request 2, the text is looked up a second time under
// the same key (other platforms had another text there).
// @fn 0x0054B3B0 void()
extern "C" void DrawNoMemoryCard_0054B3B0()
{
    DrawBlackScreen();
    const wchar16* text = GetText("NOMC_SV");
    if (MenuManager_t_IsIngamePage_00561BE0(MenuManager_t_GetInstance_00562DF0()) || g_SaveRequest_0076B304 == 2) {
        text = GetText("NOMC_SV");
    }
    DrawOverlayText(text);
}

// "There are no saves", with an OK prompt.
// @fn 0x0054B430 void()
extern "C" void DrawNoSaves_0054B430()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("MC_NOSA"));
    DrawPromptScreen_00548070(g_EmptyText_0075CD28, g_EmptyText_0075CD28, GetText("OKC"), g_EmptyText_0075CD28);
    DrawScanlines();
}

// Title and prompt of the save name screen.
// @fn 0x0054B4C0 void()
extern "C" void DrawSaveNameInput_0054B4C0()
{
    DrawBlackScreen();
    PrintLine("SAV_GAM", 0.33f, 0.28f);
    PrintLine("SG_INPU", 0.31f, 0.5f);
}

// "Checking the memory card".
// @fn 0x0054B5B0 void()
extern "C" void DrawCheckingCard_0054B5B0()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("CHECKIN"));
}

// "Saving".
// @fn 0x0054B600 void()
extern "C" void DrawSaving_0054B600()
{
    g_MessageBoxShown_0075CD20 = 0;
    DrawBlackScreen();
    DrawOverlayText(GetText("SAVING"));
}

// "Loading".
// @fn 0x0054B660 void()
extern "C" void DrawLoading_0054B660()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("LOADING"));
}

// "Reading the memory card". The original looks that text up, but then shows the
// "format the card?" text instead.
// @fn 0x0054B6B0 void()
extern "C" void DrawReadingCard_0054B6B0()
{
    DrawBlackScreen();
    GetText("MEMREAD");  // the result is not used
    DrawOverlayKey("CAN_FOR");
}

// "Format the card?".
// @fn 0x0054B700 void()
extern "C" void DrawConfirmFormat_0054B700()
{
    DrawBlackScreen();
    GetText("CAN_FOR");  // the result is not used
    DrawOverlayKey("CAN_FOR");
}

// "Formatting".
// @fn 0x0054B750 void()
extern "C" void DrawFormatting_0054B750()
{
    DrawBlackScreen();
    GetText("FORMATI");  // the result is not used
    DrawOverlayKey("FORMATI");
}

// "Format successful".
// @fn 0x0054B7A0 void()
extern "C" void DrawFormatSucceeded_0054B7A0()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("FOR_SUC"));
}

// "No game directory".
// @fn 0x0054B7F0 void()
extern "C" void DrawNoGameDirectory_0054B7F0()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("NO_GDIR"));
}

// "Overwrite this save?", with OK and Back prompts.
// @fn 0x0054B840 void()
extern "C" void DrawOverwritePrompt_0054B840()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("OVWR_PR"));
    const wchar16* accept = GetText("OKC");
    const wchar16* cancel = GetText("BACKT");
    DrawPromptScreen_00548070(g_EmptyText_0075CD28, g_EmptyText_0075CD28, cancel, accept);
    DrawScanlines();
}

// Console storage message 3. The original starts a switch on the save request here, but every
// case shows the same text.
// @fn 0x0054B8D0 void()
extern "C" void DrawNandMessage3_0054B8D0()
{
    DrawBlackScreen();
    DrawOverlayKey("NAND_03");
}

// "Not enough space".
// @fn 0x0054B920 void()
extern "C" void DrawNoSpace_0054B920()
{
    DrawBlackScreen();
    DrawOverlayKey("IN_SPCC");
}

// "Deleting".
// @fn 0x0054B960 void()
extern "C" void DrawDeleting_0054B960()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("DELETIN"));
    DrawScanlines();
}

// "Delete successful".
// @fn 0x0054B9C0 void()
extern "C" void DrawDeleteSucceeded_0054B9C0()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("DEL_SUC"));
    DrawScanlines();
}

// "Save successful".
// @fn 0x0054BA20 void()
extern "C" void DrawSaveSucceeded_0054BA20()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("SAV_SUC"));
    DrawScanlines();
}

// "Load successful".
// @fn 0x0054BA80 void()
extern "C" void DrawLoadSucceeded_0054BA80()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("LOAD_SU"));
    DrawScanlines();
}

// The notice about automatic saving.
// @fn 0x0054BAE0 void()
extern "C" void DrawAutosaveNotice_0054BAE0()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("AS_001"));
}

// A message about automatic saving, with an OK prompt.
// @fn 0x0054BB30 void()
extern "C" void DrawAutosavePrompt_0054BB30()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("AS_005"));
    DrawPromptScreen_00548070(g_EmptyText_0075CD28, g_EmptyText_0075CD28, GetText("OKC"), g_EmptyText_0075CD28);
    DrawScanlines();
}

// Asks whether to go on without automatic saving.
// @fn 0x0054BBC0 void()
extern "C" void DrawNoAutosavePrompt_0054BBC0()
{
    DrawBlackScreen();
    DrawOverlayText(GetText("AS_004"));
    const wchar16* accept = GetText("OKC");
    const wchar16* cancel = GetText("CONOSAV");
    DrawPromptScreen_00548070(g_EmptyText_0075CD28, g_EmptyText_0075CD28, cancel, accept);
    DrawScanlines();
}

// @fn 0x0056C3B0 eax(ecx,s0:b)
extern "C" CLoadSave* CLoadSave_ScalarDeletingDtor_0056C3B0(CLoadSave* self, uint8_t flags)
{
    self->vtable = (void**)vt_CLoadSave_006673C0;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Resets the profile, keeps a copy of the empty one titled "EMPTY" and creates the slot list.
// @fn 0x0056C3D0 eax(ecx)
extern "C" int32_t CLoadSave_Init_0056C3D0(CLoadSave* self)
{
    const uint32_t kProfileHeaderSize = 0xAD08;  // the part of SaveProfile_t that is copied

    CMhGlobalData_ResetProfile_0056BFF0(&g_GlobalData_007604AC, 1);

    uint8_t* emptyProfile = &AT(uint8_t, self, 0x8);
    // The original stores the address of the version text, then copies the profile over it.
    AT(const char*, emptyProfile, 0) = g_SaveVersion_006EBF80;
    self->slot = 0;
    memcpy(emptyProfile, g_GlobalData_007604AC.profile, kProfileHeaderSize);

    // Five characters, without the terminator.
    const wchar16* empty = GetText("EMPTY");
    wchar16* title = &AT(wchar16, emptyProfile, 0xC);
    for (int32_t i = 0; i < 5; i++) {
        title[i] = empty[i];
    }
    CMhGlobalData_ResetProfile_0056BFF0(&g_GlobalData_007604AC, 1);

    void* memory = Mem_Alloc_00580ED0(sizeof(SaveSlots_t));
    self->slots = memory ? SaveSlots_t_Ctor_0056ECA0((SaveSlots_t*)memory) : nullptr;
    return 1;
}

// In the source this surely returned nothing, but the constructor keeps its zero in eax across
// the call and goes on using it, so eax has to come back unchanged.
// @fn 0x0056C470 eax(ecx,eax)
extern "C" word_t CLoadSave_ClearOperation_0056C470(CLoadSave* self, word_t callerEax)
{
    self->operation = 0;
    self->firstCall = 1;
    return callerEax;
}

// True when the player accepts: answer 1 of the message box, or button 4 newly pressed.
// @fn 0x0056C4A0 eax(ecx)
extern "C" int32_t CLoadSave_IsAcceptPressed_0056C4A0(CLoadSave* self)
{
    if (IsMessageScreenDialog_00549D30()) {
        return g_MessageBoxResult_0075CAC8 == 1;
    }
    AT(int32_t, self, 0xAD2C) = 1;
    if (g_InputEnabled_006B17C4 == 0 || (g_ButtonsPrevious_0076BE98 & 4) || !(g_ButtonsDown_0076BE8C & 4)) {
        return 0;
    }
    cDMAudio_PlayFrontEndSound_004C5540(2, -1.0f);
    return 1;
}

// True when the player cancels: answer 0 of the message box, or button 1 newly pressed.
// @fn 0x0056C510 eax(ecx)
extern "C" int32_t CLoadSave_IsCancelPressed_0056C510(CLoadSave* self)
{
    if (IsMessageScreenDialog_00549D30()) {
        return g_MessageBoxResult_0075CAC8 == 0;
    }
    AT(int32_t, self, 0xAD2C) = 1;
    if (g_InputEnabled_006B17C4 == 0 || (g_ButtonsPrevious_0076BE98 & 1) || !(g_ButtonsDown_0076BE8C & 1)) {
        return 0;
    }
    cDMAudio_PlayFrontEndSound_004C5540(3, -1.0f);
    return 1;
}

// @fn 0x0056C580 eax(ecx)
extern "C" int32_t CLoadSave_HandleRetryPrompt10_0056C580(CLoadSave* self)
{
    switch (g_MessageBoxResult_0075CAC8) {
    case 0:
        return SetState(self, 0x10);
    case 1:
        return SetState(self, 0x3B);
    case 2:
        return SetState(self, kStateBeginCheckDevice);
    default:
        return kStay;
    }
}

// @fn 0x0056C5C0 eax(ecx)
extern "C" int32_t CLoadSave_HandleRetryPrompt11_0056C5C0(CLoadSave* self)
{
    switch (g_MessageBoxResult_0075CAC8) {
    case 0:
        g_SaveConfirmed_007064D7 = 1;
        return SetState(self, 0x11);
    case 1:
        g_NewGameSaveStarted_0075F0F0 = 0;
        return SetState(self, 0x1F);
    case 2:
        return SetState(self, kStateBeginCheckDevice);
    default:
        return kStay;
    }
}

// Writes the number text of the current level (level 0 for a new game) into the profile's
// title. Returns that text. The object itself (ecx) is not used.
// @fn 0x0056C610 eax(s0)
extern "C" wchar16* CLoadSave_WriteSaveTitle_0056C610(SaveProfile_t* profile)
{
    const int32_t kNewGame = -2;
    int32_t level = profile->currentLevel == kNewGame ? 0 : g_LevelNumber_006ECBA0;

    wchar16* number;
    wchar16* name;
    GetLevelNameText_00547490(level, &number, &name);
    memcpy(profile->title, number, WideStrSizeBytes_0056BAC0(number));
    return number;
}

// Leaves the save message up for three seconds, then goes back to the save page if the menu
// came from there.
// @fn 0x0056C6E0 eax(ecx)
extern "C" int32_t CLoadSave_WaitSaveMessage_0056C6E0(CLoadSave* self)
{
    if (!((double)ElapsedSeconds() - self->messageTime > 3.0)) {
        return kStay;
    }
    if (MenuManager_t_IsIngamePage_00561BE0(MenuManager_t_GetInstance_00562DF0())) {
        g_NewGameSaveStarted_0075F0F0 = 0;
        MenuManager_t_GetInstance_00562DF0();
        const void* savePage = MenuManager_t_GetSavePageName_00561BD0();
        if (MenuManager_t_IsPreviousPage_00562480(MenuManager_t_GetInstance_00562DF0(), savePage)) {
            MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
            MenuManager_t_OpenPageByName_00562B00(menu, MenuManager_t_GetSavePageName_00561BD0(), 1);
            MenuManager_t_SetNoiseLayersEnabled_00562A80(menu, true);
        }
    }
    return SetState(self, 0x21);
}

// @fn 0x0056C790 eax(ecx)
extern "C" int32_t CLoadSave_SetDoneState_0056C790(CLoadSave* self)
{
    if (self->operation == kOperationLoad6 || self->operation == kOperationLoad5) {
        return SetState(self, 0x18);
    }
    return SetState(self, kStateDone);
}

// @fn 0x0056C7B0 eax(ecx)
extern "C" int32_t CLoadSave_HandleAcceptCancel_0056C7B0(CLoadSave* self)
{
    if (CLoadSave_IsAcceptPressed_0056C4A0(self)) {
        g_SaveConfirmed_007064D7 = 1;
        return SetState(self, kStateCheckDevice);
    }
    if (CLoadSave_IsCancelPressed_0056C510(self)) {
        return SetState(self, kStateDone);
    }
    return kStay;
}

// Writes the profile to the chosen slot and reads the slot list again. The arguments are not
// used: WriteSlotFile takes slot and data from globals. Returns 0 when writing failed.
// @fn 0x0056C7F0 eax(ecx,s0,s1,s2)
extern "C" int32_t CLoadSave_WriteSlot_0056C7F0(CLoadSave* self, int32_t slot, const SaveProfile_t* profile, uint32_t size)
{
    WriteSlotFile_0056EE30(Slots(self));
    if (GetSaveResult_004156FC() == kSaveFailed) {
        return 0;
    }
    SaveSlots_t_ScanSlots_00434796(Slots(self));
    return 1;
}

// Notes the time and asks, with the "no memory card" prompt for loading, whether to go on.
// @fn 0x0056C8E0 eax(ecx)
extern "C" int32_t CLoadSave_BeginCheckDevice_0056C8E0(CLoadSave* self)
{
    self->messageTime = (int32_t)ElapsedSeconds();
    CLoadSave_ShowMessage_0056C570(kMessageNoCardLoad, 1);
    return SetState(self, kStateNoCardPrompt);
}

// On PC the storage device is always there.
// @fn 0x0056C940 eax(ecx)
extern "C" int32_t CLoadSave_CheckDevice_0056C940(CLoadSave* self)
{
    return SetState(self, AlwaysTrue_004202E6() ? kStateDeviceFound : 0x2E);
}

// @fn 0x0056C960 eax(ecx)
extern "C" int32_t CLoadSave_HandleNoSpace_0056C960(CLoadSave* self)
{
    if (ReturnZero_004E08D0() == 0) {
        CLoadSave_ShowMessage_0056C570(kMessageNoSpace, 1);
        return SetState(self, 0x12);
    }
    if (self->operation == 1) {
        return SetState(self, kStateDone);
    }
    CLoadSave_ShowMessage_0056C570(kMessageSaving, 1);
    return SetState(self, 0x18);
}

// Checks the free disk space and picks the message and state for the outcome.
// @fn 0x0056C9B0 eax(ecx)
extern "C" int32_t CLoadSave_HandleSpaceCheck_0056C9B0(CLoadSave* self)
{
    uint8_t deviceOk;
    int32_t result;
    SaveSlots_t_CheckDiskSpace_0056E710(Slots(self), &deviceOk, &result);
    self->diskSpaceResult = result;

    if (deviceOk == 1 && result == 0) {
        if (self->operation == 1) {
            CLoadSave_ShowMessage_0056C570(kMessageSaveFailed, 1);
            return SetState(self, 0x16);
        }
        CLoadSave_ShowMessage_0056C570(kMessageSaving, 1);
        return SetState(self, kStateSaving);
    }
    if (deviceOk == 0) {
        CLoadSave_ShowMessage_0056C570(kMessageNand3, 1);
        return SetState(self, 0x13);
    }
    CLoadSave_ShowMessage_0056C570(kMessageNoSpace, 1);
    return SetState(self, 0x12);
}

// @fn 0x0056CA70 eax(ecx)
extern "C" int32_t CLoadSave_WriteSlotAndReport_0056CA70(CLoadSave* self)
{
    Camera_t_EndScene_005B7700();
    WriteSlotFile_0056EE30(Slots(self));
    if (GetSaveResult_004156FC() == kSaveFailed) {
        CLoadSave_ShowMessage_0056C570(kMessageSaveFailed, 1);
        return SetState(self, 0x16);
    }
    CLoadSave_ShowMessage_0056C570(kMessageSaving, 1);
    Camera_t_EndScene_005B7700();
    return SetState(self, kStateSaving);
}

// @fn 0x0056CB00 eax(ecx)
extern "C" int32_t CLoadSave_HandleOverwritePrompt_0056CB00(CLoadSave* self)
{
    if (CLoadSave_IsCancelPressed_0056C510(self)) {
        CLoadSave_ShowMessage_0056C570(kMessageNone, 1);
        return SetState(self, 0x1F);
    }
    if (CLoadSave_IsAcceptPressed_0056C4A0(self) == 1) {
        g_SaveConfirmed_007064D7 = 1;
        CLoadSave_ShowMessage_0056C570(kMessageSaving, 1);
        Camera_t_EndScene_005B7700();
        return SetState(self, kStateSaving);
    }
    return kStay;
}
