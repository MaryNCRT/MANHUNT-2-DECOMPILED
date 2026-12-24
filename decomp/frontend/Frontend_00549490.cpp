// The message screens (memory card, save and quit questions), the "level complete" statistics
// screen, the commands of the menu items and the loader of the menu description file.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BackgroundAnimManager_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/LayeredBackgroundManager_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/ShuffleCounter_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_Command.h"
#include "mh2/classes/neo_Page.h"

typedef uint16_t wchar16;

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

// The screens SetMessageScreen has a question or a message for.
enum MessageScreen {
    kMessageNone = 0,
    kMessageNoCard = 0x09,
    kMessageContinueWithoutSaving = 0x0A,
    kMessageCannotFormat = 0x0C,         // (?) "CAN_FOR"
    kMessageCardNotFormatted = 0x0D,     // (?) "CNT_FOR"
    kMessageNoSpace = 0x0F,
    kMessageNand3 = 0x10,
    kMessageConfirmDelete = 0x11,
    kMessageDeleteFailed = 0x14,
    kMessageLoadNoDirectory = 0x15,
    kMessageCorruptSlot = 0x16,
    kMessageFormatFailed = 0x1E,
    kMessageNoGameDirectory = 0x20,
    kMessageNoFile = 0x21,
    kMessageConfirmLoad = 0x22,
    kMessageOverwriteSave = 0x24,
    kMessageSaveFailed = 0x26,
    kMessageLoadFailed = 0x27,
    kMessageConfirm28 = 0x28,            // (?) "CONF_WM"
    kMessageQuitQuestion = 0x33,
    kMessageContinueUnsaved = 0x34,      // asks "CWOSSUR"
    kMessageContinueUnsaved2 = 0x36,     // the same question
    kMessageQuitGame = 0x39,
};

enum {
    kLevelNone = -1,     // SaveProfile_t::currentLevel
    kLevelNewGame = -2,
    kOutcomeRestart = 4,  // EndLevel: the level is reset and played again
    kOpenMode1 = 1,       // MenuManager_t_OpenPageByName
    PAGE_PARSE = 0x38,    // byte offset of the virtual function that reads the page's section
};

extern "C" {
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x00548690 void(s0,s1,s2)
void MessageBox_OpenOk_00548690(const wchar16* text, const wchar16* a2, const wchar16* a3);
// @abi 0x005491F0 void(s0,s1,s2,s3,s4,s5)
void MessageBox_Ask2_005491F0(const wchar16* text, const wchar16* button1, const wchar16* button2,
                              int32_t selected, int32_t confirmButton, int32_t a6);
// @abi 0x00549220 void(s0,s1,s2,s3,s4,s5)
void MessageBox_Ask3_00549220(const wchar16* text, const wchar16* button1, const wchar16* button2,
                              const wchar16* button3, int32_t selected, int32_t a6);
void MessageBox_DisableBack_005478A0();
// @abi 0x00606B80 void(s0,s1,s2,s3)
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
// @abi 0x00606270 void()
void CColourRamp_t_Update_00606270();
void UpdateInput_0056FDA0();

// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x0053E040 void(s0,s1:b)
void SetCrosshairVisible_0053E040(int32_t visible, bool);
// @abi 0x00549FC0 void(s0,s1,s2,s3)
void DrawFullScreenRect_00549FC0(int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x005472A0 eax()
int32_t CanContinueAfterLevel_005472A0();
// @abi 0x00547E00 eax()
word_t Sub_00547E00();
// @abi 0x005484D0 void(s0,s1,s2,s3)
void DrawPromptScreenArgs_005484D0(const wchar16* title, const wchar16* text2, const wchar16* text3,
                                   const wchar16* text4);
// @abi 0x0053EC60 st0(s0,s1)
float GetFontHeight_0053EC60(word_t font, float scale);
// @abi 0x0053F490 void(s0,s1,s2,s3)
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
// @abi 0x00549D90 void(ecx,edi)
void BuildLevelCompleteText_00549D90(int32_t capacity, wchar16* out);
// @abi 0x0054A050 st0(s0,s1,s2)
float CentreTextX_0054A050(const wchar16* text, float scale, int32_t font);
// @abi 0x00549320 void(s0,s1,s2,s3,s4,s5)
void PrintTextAt_00549320(float x, float y, float scaleX, float scaleY, word_t font, const wchar16* text);
void DrawMenuCursor_00547ED0();
// @abi 0x0054A080 st0(s0,s1,s2,s3)
float RightAlignText8X_0054A080(const char* text, float rightX, float scale, int32_t font);
// @abi 0x005492A0 void(s0,s1,s2,s3,s4,s5)
void PrintfText_005492A0(float x, float y, float scaleX, float scaleY, int32_t font, const char* format, ...);

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB10 eax(ecx,s0)
int32_t String_t_Compare_005FDB10(String_t* self, const char* other);
// @abi 0x005FDBB0 eax(ecx,s0)
char* String_t_Find_005FDBB0(String_t* self, const char* what);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00561BE0 al(ecx)
bool MenuManager_t_IsIngamePage_00561BE0(MenuManager_t* self);
// @abi 0x00562680 void(ecx,s0:b)
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
// @abi 0x00562B00 void(ecx,s0,s1)
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
// @abi 0x00562E20 void(ecx)
void MenuManager_t_SetDefaultSettings_00562E20(MenuManager_t* self);
// @abi 0x00562F00 void(ecx)
void MenuManager_t_ApplyCurrentPage_00562F00(MenuManager_t* self);
// @abi 0x005622E0 void(ecx)
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
// @abi 0x00562740 eax(s0)
neo_Page* MenuManager_t_CreatePage_00562740(String_t* type);
// @abi 0x005626A0 void(ecx,s0)
void MenuManager_t_AddPage_005626A0(MenuManager_t* self, neo_Page* page);
// @abi 0x00426B91 eax(ecx)
String_t* Page_GetName_00426B91(neo_Page* self);

ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
// @abi 0x00594730 void(ecx,s0:b)
void ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t* self, bool newGameAfter);
void ResumeMenuAudio_005476D0();
// @abi 0x0056BE90 void(ecx)
void SetFlag_0056BE90(void* self);
// @abi 0x0053E2E0 void(s0)
void SetLevelAndRefresh_0053E2E0(int32_t level);
// @abi 0x0053E250 void()
void EnterFrontend_0053E250();
void LeaveFrontend_0053E300();
// @abi 0x004CFA50 eax(s0)
int32_t FindLevelIndexByName_004CFA50(const char* name);
// @abi 0x0056A4C0 al(s0)
bool IsLevelUnlocked_0056A4C0(int32_t level);
// @abi 0x00547CD0 void(s0)
void SaveProfile_t_SetDifficulty_00547CD0(word_t difficulty);
// @abi 0x005C3BD0 eax(s0)
word_t SetPaused_005C3BD0(word_t paused);
// @abi 0x005C2EC0 void(s0)
void EndLevel_005C2EC0(int32_t outcome);
// @abi 0x004E1150 void()
void NullStub_004E1150();
void ResetLevelRecords_0056A3C0();
// @abi 0x0056BFF0 void(ecx,s0)
void CMhGlobalData_ResetProfile_0056BFF0(CMhGlobalData* self, int32_t resetSettings);
void StartNewGame_00548540();
void QuitToFrontend_00548520();
void ApplyWidescreen_00547DE0();

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B640 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadFloat4_0053B640(CIniFileHandler* self, float* a, float* b, float* c, float* d);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B500 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadInt4_0053B500(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c, int32_t* d);
// @abi 0x0053B280 void(ecx,s0)
void CIniFileHandler_ReadColour_0053B280(CIniFileHandler* self, uint8_t* colour);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x0053BF40 void(ecx,s0)
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);

void TextStyle_t_Push_0055EC60();
void TextStyle_t_Pop_0055BD20();
// @abi 0x0055BD40 void(s0)
void TextStyle_t_SetTextScale_0055BD40(uint8_t* scale);
// @abi 0x0055BD60 void(s0)
void TextStyle_t_SetTextFont_0055BD60(word_t font);
// @abi 0x0055BD90 void(s0)
void TextStyle_t_SetTextColour_0055BD90(word_t colour);
// @abi 0x0055BE20 eax(s0)
int32_t TextStyle_t_ParseHorizontalAlign_0055BE20(const String_t* word);
// @abi 0x0055BF60 void(s0)
void TextStyle_t_SetHorizontalAlign_0055BF60(word_t align);
// @abi 0x0055BDC0 eax(s0)
int32_t TextStyle_t_ParseVerticalAlign_0055BDC0(const String_t* word);
// @abi 0x0055BF90 void(s0)
void TextStyle_t_SetVerticalAlign_0055BF90(word_t align);
// @abi 0x0055BE80 eax(s0)
int32_t TextStyle_t_ParseTextEffect_0055BE80(const String_t* word);
// @abi 0x0055BFB0 void(s0)
void TextStyle_t_SetTextEffect_0055BFB0(word_t effect);
// @abi 0x0055BEE0 void(s0,s1,s2,s3)
void TextStyle_t_SetSelectionOffset_0055BEE0(float a1, float a2, float a3, float a4);
// @abi 0x005639A0 void(s0,s1)
void SetButtonInfoScale_005639A0(float x, float y);
// @abi 0x00563980 void(s0,s1)
void SetButtonInfoPos_00563980(float x, float y);
// @abi 0x005639C0 void(s0)
void SetButtonInfoGap_005639C0(float gap);
// @abi 0x005639D0 void(s0)
void SetButtonInfoColour_005639D0(word_t colour);
// @abi 0x005663B0 void(s0)
void SaveGamesPage_SetSlotInfoYOffset_005663B0(float offset);

BackgroundAnimManager_t* BackgroundAnimManager_t_GetInstance_00556630();
// @abi 0x005565F0 void(ecx,s0)
void BackgroundAnimManager_t_ParseAnim_005565F0(BackgroundAnimManager_t* self, CIniFileHandler* file);
// @abi 0x0042B033 eax()
word_t PageEffectSettings_t_GetInstance_0042B033();
// @abi 0x00554A90 void(ecx,s0)
void PageEffectSettings_t_ParseEffect_00554A90(void* self, CIniFileHandler* file);
LayeredBackgroundManager_t* LayeredBackgroundManager_t_GetInstance_00551390();
// @abi 0x00550A60 void(ecx,s0)
void LayeredBackgroundManager_t_ParseBackground_00550A60(LayeredBackgroundManager_t* self, CIniFileHandler* file);

extern CText g_GlobalText_0075FC9C;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_MenuFilePath_0075963C;
extern CMhGlobalData g_GlobalData_007604AC;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern LevelName g_LevelNames_006EBF90[];
extern wchar16 g_EmptyText_0075CD28[];

extern int32_t g_MessageScreen_0075CD2C;
extern int32_t g_MessageScreenStartSeconds_0075CD1C;  // clock when the screen was set
extern int32_t g_MessageBoxResult_0075CAC8;           // -1 while open, then the chosen answer
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_HideMouseCursor_0075CD24;
extern int32_t g_SaveRequest_0076B304;                // which save or load operation is under way
extern int32_t g_SaveSlot_0076B314;

extern int32_t g_MenuFrames_00789450;  // frames since the level ended
extern int32_t g_0076BE44;
extern int32_t g_LevelMinutes_0075CD14;
extern int32_t g_LevelSeconds_0075CD18;
extern int32_t g_LevelStars_0075F768;
extern float g_LevelCompleteTitleY_006A438C;  // 0.16
extern float g_LevelCompleteStatsY_006A440C;  // 0.32
extern ShuffleCounter_t g_KillCounter_0077B434;
extern ShuffleCounter_t g_EnvironmentExecutionCounter_0077B450;
extern ShuffleCounter_t g_ExecutionCounter_0077B4A4;

extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_Unknown_006944AC;            // (?) the level to go on with
extern int32_t g_ContinueSavedLevel_0075B71C;  // the save was made inside the level being started
extern int32_t g_0075C9C4;                    // (?) set when the menu closes after a save
extern bool g_CanSave_0075F758;
extern bool g_Unknown_00789463;               // ends the level and goes straight to the level progression
}

static wchar16* GetText(const char* key)
{
    return CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, nullptr);
}

static void AskTwoButtons(const char* message, const char* button1, const char* button2,
                          int32_t selected, int32_t confirmButton, int32_t a6)
{
    const wchar16* text2 = GetText(button2);
    const wchar16* text1 = GetText(button1);
    MessageBox_Ask2_005491F0(GetText(message), text1, text2, selected, confirmButton, a6);
}

static void AskThreeButtons(const char* message, const char* button1, const char* button2,
                            const char* button3, int32_t selected)
{
    const wchar16* text3 = GetText(button3);
    const wchar16* text2 = GetText(button2);
    const wchar16* text1 = GetText(button1);
    MessageBox_Ask3_00549220(GetText(message), text1, text2, text3, selected, 0);
}

static bool IsCurrentPage(const char* name)
{
    neo_Page* page = (neo_Page*)MenuManager_t_GetInstance_00562DF0()->currentPage;
    return String_t_Equals_005FDA80(Page_GetName_00426B91(page), name);
}

static bool IsIngamePage()
{
    return MenuManager_t_IsIngamePage_00561BE0(MenuManager_t_GetInstance_00562DF0());
}

// Switches to a message screen, opens its question if it has one and sets the matching colour
// ramp. Returns the screen shown before.
// @fn 0x00549490 eax(s0)
extern "C" int32_t SetMessageScreen_00549490(int32_t screen)
{
    float seconds = (float)((double)Clock_t_GetElapsedMs_004B1840() / 1000.0);
    int32_t oldScreen = g_MessageScreen_0075CD2C;
    g_MessageScreenStartSeconds_0075CD1C = (int32_t)seconds;
    g_MessageBoxResult_0075CAC8 = -1;
    g_HideMouseCursor_0075CD24 = 0;

    switch (screen) {
    case kMessageNoCard:
        if (g_SaveRequest_0076B304 == 5 || g_SaveRequest_0076B304 == 6) {
            AskTwoButtons("NOMC_LD", "RETRY", "RTPM", 1, 1, 0);
        } else if (g_SaveRequest_0076B304 == 1) {
            AskTwoButtons("NOMC_IN", "RETRY", "CWOS", 1, 2, 0);
            MessageBox_DisableBack_005478A0();
        } else if (IsCurrentPage("ingame completed save")) {
            AskTwoButtons("NOMC_SV", "RETRY", "CWOS", 1, 2, 0);
            MessageBox_DisableBack_005478A0();
        } else if (IsIngamePage()) {
            AskTwoButtons("NOMC_SV", "RETRY", "RTPM", 1, 2, 0);
        } else {
            AskThreeButtons("NOMC_SV", "RETRY", "RTPM", "CWOS", 1);
        }
        break;
    case kMessageContinueWithoutSaving:
        AskTwoButtons("CWOSSUR", "YES", "NO", 2, 1, 0);
        break;
    case kMessageCannotFormat:
        if (IsIngamePage()) {
            AskTwoButtons("CAN_FOR", "YES", "NO", 2, 2, 0);
        } else {
            AskThreeButtons("CAN_FOR", "YES", "NO", "CWOS", 2);
        }
        break;
    case kMessageCardNotFormatted:
        AskTwoButtons("CNT_FOR", "RETRY", "RTPM", 1, 1, 0);
        break;
    case kMessageNoSpace:
        if (IsIngamePage() || g_SaveRequest_0076B304 == 1) {
            AskTwoButtons("IN_SPA2", "RETMENU", "RTPM", 2, 2, 0);
            MessageBox_DisableBack_005478A0();
        } else {
            AskThreeButtons("IN_SPA2", "RETMENU", "RTPM", "CWOS", 1);
        }
        break;
    case kMessageNand3:
        if (IsIngamePage()) {
            AskTwoButtons("NAND_03", "RETMENU", "RTPM", 2, 2, 0);
        } else {
            AskThreeButtons("NAND_03", "RETMENU", "RTPM", "CWOS", 1);
        }
        break;
    case kMessageConfirmDelete:
        AskTwoButtons("CNF_DEL", "YES", "NO", 2, 1, 0);
        break;
    case kMessageDeleteFailed:
        AskTwoButtons("DEL_FAI", "YES", "NO", 1, 1, 0);
        break;
    case kMessageLoadNoDirectory:
        MessageBox_OpenOk_00548690(GetText("LD_NDIR"), nullptr, nullptr);
        break;
    case kMessageCorruptSlot:
        MessageBox_OpenOk_00548690(GetText("CRPTLDF"), nullptr, nullptr);
        break;
    case kMessageFormatFailed:
        AskThreeButtons("FMT_FAI", "YES", "CWOS", "NO", 3);
        break;
    case kMessageNoGameDirectory:
        if (IsIngamePage()) {
            AskTwoButtons("NO_GDIR", "YES", "NO", 2, 2, 0);
        } else {
            AskThreeButtons("NO_GDIR", "YES", "NO", "CWOS", 1);
        }
        break;
    case kMessageNoFile:
        if (IsIngamePage()) {
            AskTwoButtons("NO_FILE", "YES", "NO", 2, 2, 0);
        } else {
            AskThreeButtons("NO_FILE", "YES", "NO", "CWOS", 1);
        }
        break;
    case kMessageConfirmLoad:
        AskTwoButtons("CNF_LD", "YES", "NO", 2, 1, 0);
        break;
    case kMessageOverwriteSave:
        if (MenuManager_t_GetInstance_00562DF0()->active && IsCurrentPage("new game saveslots")) {
            AskThreeButtons("OVWR_SA", "YES", "NO", "CWOS", 1);
        } else {
            AskTwoButtons("OVWR_SA", "YES", "NO", 2, 1, 0);
        }
        break;
    case kMessageSaveFailed:
        AskTwoButtons("SAV_FAI", "YES", "NO", 2, 1, 0);
        break;
    case kMessageLoadFailed:
        AskTwoButtons("LOAD_FA", "YES", "NO", 1, 1, 0);
        break;
    case kMessageConfirm28:
        AskTwoButtons("CONF_WM", "YES", "NO", 2, 1, 0);
        break;
    case kMessageQuitQuestion:
        AskTwoButtons("UQUIT?", "NO", "YES", 1, 2, 1);
        break;
    case kMessageContinueUnsaved:
    case kMessageContinueUnsaved2:
        AskTwoButtons("CWOSSUR", "NO", "YES", 1, 2, 1);
        break;
    default:
        break;
    }

    g_MessageScreen_0075CD2C = screen;
    CColourRamp_t_PushRamp_00606B80(0, screen == kMessageNone ? "FE_genramps" : "FE_colramps", 1, 0.0f);
    CColourRamp_t_Update_00606270();
    UpdateInput_0056FDA0();
    return oldScreen;
}

static void DrawStatLabel(const char* key, float y, float scaleY)
{
    PrintTextAt_00549320(0.19f, y, 1.0f, scaleY, 2, GetText(key));
}

static void DrawStatValue(const char* text, float y, float scaleY)
{
    float x = RightAlignText8X_0054A080(text, 0.8f, 1.0f, 2);
    PrintfText_005492A0(x, y, 1.0f, scaleY, 2, "%s", text);
}

static void DrawStatCount(int32_t count, float y)
{
    char text[32];
    sprintf(text, "%d", count < 0 ? 0 : count);
    DrawStatValue(text, y, 0.9f);
}

// Draws the screen after a completed level: title, time, kills, executions and style points,
// and after 30 frames the prompts for going on or quitting.
// @fn 0x0054AB40 void()
extern "C" void DrawLevelComplete_0054AB40()
{
    // The original passes the level number, which ReturnZero ignores. Always 0 here, so the
    // branches for "nonzero" are dead: they hide the continue prompt and the statistics.
    word_t noStatistics = ReturnZero_004E08D0();
    SetCrosshairVisible_0053E040(0, true);
    DrawFullScreenRect_00549FC0(0, 0, 0, 255);

    if (g_MenuFrames_00789450 < 30) {
        g_HideMouseCursor_0075CD24 = 1;
    } else {
        const wchar16* title = GetText("WELLD");
        if (g_MessageBoxOpen_0075C948 != 0) {
            g_HideMouseCursor_0075CD24 = 0;
        } else {
            bool canContinue = CanContinueAfterLevel_005472A0() != 0;
            if (g_0076BE44 != 0) {
                DrawPromptScreenArgs_005484D0(title, g_EmptyText_0075CD28, GetText("QUITT"), g_EmptyText_0075CD28);
            } else {
                if (noStatistics != 0) {
                    canContinue = false;
                }
                if (Sub_00547E00() != 0) {
                    DrawPromptScreenArgs_005484D0(title, g_EmptyText_0075CD28, GetText("CONTC"), g_EmptyText_0075CD28);
                } else if (canContinue) {
                    const wchar16* quit = GetText("QUITT");
                    const wchar16* saveAndContinue = GetText("ENCONT");
                    DrawPromptScreenArgs_005484D0(title, saveAndContinue, quit, g_EmptyText_0075CD28);
                } else {
                    const wchar16* goOn = GetText("CONTC");
                    const wchar16* quit = GetText("QUITT");
                    DrawPromptScreenArgs_005484D0(title, g_EmptyText_0075CD28, quit, goOn);
                }
                g_HideMouseCursor_0075CD24 = 1;
            }
        }
    }

    double top = g_LevelCompleteTitleY_006A438C;
    float y = (float)(top - GetFontHeight_0053EC60(2, 0.9f));
    SetTextColour_0053F490(168, 168, 168, 200);
    wchar16 levelText[32];
    BuildLevelCompleteText_00549D90(32, levelText);
    float x = CentreTextX_0054A050(levelText, 1.0f, 2);
    PrintTextAt_00549320(x, y, 1.0f, 0.9f, 2, levelText);

    top = g_LevelCompleteStatsY_006A440C;
    y = (float)(top - GetFontHeight_0053EC60(2, 0.9f));
    if (noStatistics != 0) {
        DrawMenuCursor_00547ED0();
        return;
    }
    SetTextColour_0053F490(168, 168, 168, 200);

    // The time, at most 9:59:59, with the leading zeros put in by hand.
    uint32_t hours = (uint32_t)g_LevelMinutes_0075CD14 / 60;
    uint32_t minutes = (uint32_t)g_LevelMinutes_0075CD14 % 60;
    if (hours > 9) {
        hours = 9;
        minutes = 59;
        g_LevelSeconds_0075CD18 = 59;
    }
    uint32_t seconds = (uint32_t)g_LevelSeconds_0075CD18;
    char secondsText[32];
    char minutesText[32];
    char text[32];
    sprintf(secondsText, seconds < 10 ? "0%d" : "%d", seconds);
    sprintf(minutesText, hours >= 1 && minutes < 10 ? "0%d" : "%d", minutes);
    if (hours >= 1) {
        sprintf(text, "%d:%s:%s", hours, minutesText, secondsText);
    } else {
        sprintf(text, "%s:%s", minutesText, secondsText);
    }
    DrawStatLabel("TIME", y, 0.9f);
    DrawStatValue(text, y, 0.9f);

    float next = (float)((double)y + 0.06f);
    next = (float)((double)next + 0.06f);
    y = (float)((double)next - 0.02f);
    DrawStatLabel("HUN_KIL", y, 0.9f);
    DrawStatCount(g_KillCounter_0077B434.total + g_ExecutionCounter_0077B4A4.total, y);

    y = (float)((double)y + 0.06f);
    DrawStatLabel("HUN_EXE", y, 0.9f);
    DrawStatCount(g_ExecutionCounter_0077B4A4.total, y);

    y = (float)((double)y + 0.06f);
    DrawStatLabel("ENV_EXE", y, 0.9f);
    DrawStatCount(g_EnvironmentExecutionCounter_0077B450.total, y);

    int32_t stars = g_LevelStars_0075F768;
    next = (float)((double)y + 0.06f);
    next = (float)((double)next + 0.06f);
    y = (float)((double)next + 0.06f);
    DrawStatLabel("STL_PTS", y, 1.0f);
    sprintf(text, "%d / %d", stars, 5);
    DrawStatValue(text, y, 1.0f);
    SetTextColour_0053F490(168, 200, 168, 200);
}

static void SetMenuActive(bool active)
{
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), active);
}

static void OpenPage(const String_t* name)
{
    MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), name, kOpenMode1);
}

// Starts the level the saved game asks for, or opens the item's page if there is none.
static void PlayGame(const String_t* targetPage)
{
    SaveProfile_t* profile = g_SaveProfile_007604B0;
    int32_t level = profile->currentLevel;
    bool replaying = false;

    if (level >= 0) {
        // Once the story is over (the last completed level is one of the two final ones), any
        // level but that one is played again only for its score.
        int32_t lastCompleted = profile->lastCompletedLevel;
        const char* lastName = g_LevelNames_006EBF90[lastCompleted].text;
        bool isCemetery = _stricmp(lastName, "A15_Cemetery") == 0;
        bool isManor = _stricmp(lastName, "A18_Manor") == 0;
        if (isCemetery || isManor) {
            replaying = level != lastCompleted || g_SaveProfile_007604B0->replaying;
        }
    } else if (level == kLevelNewGame) {
        level = 0;
    } else if (level == kLevelNone) {
        level = profile->nextLevel;
        if (level == FindLevelIndexByName_004CFA50("A15_Cemetery")) {
            int32_t manor = FindLevelIndexByName_004CFA50("A18_Manor");
            if (IsLevelUnlocked_0056A4C0(manor)) {
                level = manor;
            }
        }
    } else {
        level = profile->lastCompletedLevel + 1;
    }

    if (level == kLevelNone) {
        OpenPage(targetPage);
        return;
    }
    g_SaveProfile_007604B0->replaying = replaying;
    ResumeMenuAudio_005476D0();
    SetFlag_0056BE90(&g_GlobalData_007604AC.startRequested);
    SetLevelAndRefresh_0053E2E0(level);
    g_ContinueSavedLevel_0075B71C = g_SaveProfile_007604B0->currentLevel == level;
    SetLevelAndRefresh_0053E2E0(level);
    EnterFrontend_0053E250();
    SetMenuActive(false);
}

// Runs a menu command that has no argument. Most commands end by opening the item's target page.
// @fn 0x0055CC60 void(s0,s1)
extern "C" void Command_Execute_0055CC60(neo_Command* item, String_t* command)
{
    const String_t* targetPage = (const String_t*)&item->targetPageName;

    if (String_t_Equals_005FDA80(command, "Execution Tutorial")) {
        SetMenuActive(false);
        ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t_GetInstance_00594D60(), false);
    } else if (String_t_Equals_005FDA80(command, "play game")) {
        PlayGame(targetPage);
    } else if (String_t_Equals_005FDA80(command, "set difficulty to fetish")) {
        SaveProfile_t_SetDifficulty_00547CD0(0);
        OpenPage(targetPage);
    } else if (String_t_Equals_005FDA80(command, "set difficulty to hardcore")) {
        SaveProfile_t_SetDifficulty_00547CD0(1);
        OpenPage(targetPage);
    } else if (String_t_Equals_005FDA80(command, "quit game")) {
        g_Unknown_006944AC = g_LevelNumber_006ECBA0;
        const char* lastName = g_LevelNames_006EBF90[g_SaveProfile_007604B0->lastCompletedLevel].text;
        if (_stricmp(lastName, "A15_Cemetery") != 0 && _stricmp(lastName, "A18_Manor") != 0) {
            g_SaveProfile_007604B0->lastCompletedLevel = g_LevelNumber_006ECBA0;
            g_SaveProfile_007604B0->nextLevel = g_Unknown_006944AC;
        }
        LeaveFrontend_0053E300();
        SetMenuActive(true);
        OpenPage(targetPage);
        SetPaused_005C3BD0(0);
    } else if (String_t_Equals_005FDA80(command, "restart 1")) {
        SetMenuActive(false);
        SetPaused_005C3BD0(0);
        g_SaveProfile_007604B0->currentLevel = kLevelNone;
        g_SaveProfile_007604B0->nextLevel = g_SaveProfile_007604B0->lastCompletedLevel;
        g_ContinueSavedLevel_0075B71C = 0;
        g_Unknown_00789463 = true;
    } else if (String_t_Equals_005FDA80(command, "restart 2")) {
        SetMenuActive(false);
        SetPaused_005C3BD0(0);
        EndLevel_005C2EC0(kOutcomeRestart);
    } else if (String_t_Equals_005FDA80(command, "ingame continue")) {
        item->resumePending = true;
    } else if (String_t_Equals_005FDA80(command, "cancel autosave")) {
        item->resumePending = true;
        NullStub_004E1150();
    } else if (String_t_Equals_005FDA80(command, "cwos new game")) {
        NullStub_004E1150();
        g_SaveSlot_0076B314 = 0;
        ResetLevelRecords_0056A3C0();
        CMhGlobalData_ResetProfile_0056BFF0(&g_GlobalData_007604AC, 0);
        g_SaveProfile_007604B0->lastCompletedLevel = 0;
        g_SaveProfile_007604B0->currentLevel = kLevelNewGame;
        SetMenuActive(false);
        StartNewGame_00548540();
        QuitToFrontend_00548520();
    } else if (String_t_Equals_005FDA80(command, "cwos end level")) {
        NullStub_004E1150();
        SetMenuActive(false);
        g_0075C9C4 = 1;
        SetPaused_005C3BD0(0);
    } else if (String_t_Equals_005FDA80(command, "scene select test")) {
        // With a level in the profile the page opened is the one named like the command itself.
        OpenPage(g_SaveProfile_007604B0->currentLevel < 0 ? targetPage : command);
    } else if (String_t_Equals_005FDA80(command, "play from hub")) {
        ResumeMenuAudio_005476D0();
        int32_t level = FindLevelIndexByName_004CFA50("A02_The_Old_House");
        g_Unknown_006944AC = level;
        SetFlag_0056BE90(&g_GlobalData_007604AC.startRequested);
        AT(bool, g_SaveProfile_007604B0, 0x104 + level * 0x158) = true;  // the level's record: unlocked (?)
        g_CanSave_0075F758 = false;
        SetLevelAndRefresh_0053E2E0(level);
        g_ContinueSavedLevel_0075B71C = g_SaveProfile_007604B0->currentLevel == level;
        EnterFrontend_0053E250();
        SetMenuActive(false);
    } else if (String_t_Equals_005FDA80(command, "set default settings")) {
        MenuManager_t_SetDefaultSettings_00562E20(MenuManager_t_GetInstance_00562DF0());
        OpenPage(targetPage);
        ApplyWidescreen_00547DE0();
    } else if (String_t_Equals_005FDA80(command, "Apply")) {
        if (IsCurrentPage("new game")) {
            MenuManager_t_ApplyCurrentPage_00562F00(MenuManager_t_GetInstance_00562DF0());
            OpenPage(targetPage);
        } else {
            MenuManager_t* manager = MenuManager_t_GetInstance_00562DF0();
            MenuManager_t_ApplyCurrentPage_00562F00(manager);
            MenuManager_t_GoBack_005622E0(manager);
        }
    } else if (String_t_Equals_005FDA80(command, "Cancel")) {
        MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
    } else if (String_t_Equals_005FDA80(command, "QuitGame")) {
        SetMessageScreen_00549490(kMessageQuitGame);
    }
}

static bool Matches(String_t* key, const char* name)
{
    return String_t_Compare_005FDB10(key, name) == 0;
}

// Reads the value of one key of the DEFAULTS section. As in the original, most values are not
// initialised, so a line without its value sets whatever was on the stack.
static void ParseMenuDefault(MenuManager_t* self, CIniFileHandler* file, String_t* key)
{
    if (Matches(key, "DEFAULT_TEXT_SCALE")) {
        float scale[2] = {0.0f, 0.0f};
        CIniFileHandler_ReadFloat2_0053B4C0(file, &scale[0], &scale[1]);
        TextStyle_t_SetTextScale_0055BD40((uint8_t*)scale);
    } else if (Matches(key, "DEFAULT_TEXT_FONT")) {
        int32_t font;
        CIniFileHandler_ReadInt_0053B6D0(file, &font);
        TextStyle_t_SetTextFont_0055BD60(font);
    } else if (Matches(key, "DEFAULT_COLOR")) {
        int32_t red, green, blue, alpha;
        CIniFileHandler_ReadInt4_0053B500(file, &red, &green, &blue, &alpha);
        uint32_t colour = (uint32_t)(uint8_t)red | (uint32_t)(uint8_t)green << 8 |
                          (uint32_t)(uint8_t)blue << 16 | (uint32_t)(uint8_t)alpha << 24;
        TextStyle_t_SetTextColour_0055BD90(colour);
    } else if (Matches(key, "DEFAULT_HALIGN")) {
        String_t word;
        String_t_String_t_005FDA60(&word);
        CIniFileHandler_ReadString_0053B8F0(file, &word);
        TextStyle_t_SetHorizontalAlign_0055BF60(TextStyle_t_ParseHorizontalAlign_0055BE20(&word));
        String_t_Dtor_005FDB40(&word);
    } else if (Matches(key, "DEFAULT_VALIGN")) {
        String_t word;
        String_t_String_t_005FDA60(&word);
        CIniFileHandler_ReadString_0053B8F0(file, &word);
        TextStyle_t_SetVerticalAlign_0055BF90(TextStyle_t_ParseVerticalAlign_0055BDC0(&word));
        String_t_Dtor_005FDB40(&word);
    } else if (Matches(key, "DEFAULT_TEXT_EFFECT")) {
        String_t word;
        String_t_String_t_005FDA60(&word);
        CIniFileHandler_ReadString_0053B8F0(file, &word);
        TextStyle_t_SetTextEffect_0055BFB0(TextStyle_t_ParseTextEffect_0055BE80(&word));
        String_t_Dtor_005FDB40(&word);
    } else if (Matches(key, "SELECTION_OFFSET")) {
        float a, b, c, d;
        CIniFileHandler_ReadFloat4_0053B640(file, &a, &b, &c, &d);
        TextStyle_t_SetSelectionOffset_0055BEE0(a, b, c, d);
    } else if (Matches(key, "BUTTONINFO_SCALE")) {
        float x, y;
        CIniFileHandler_ReadFloat2_0053B4C0(file, &x, &y);
        SetButtonInfoScale_005639A0(x, y);
    } else if (Matches(key, "BUTTONINFO_POS")) {
        float x, y;
        CIniFileHandler_ReadFloat2_0053B4C0(file, &x, &y);
        SetButtonInfoPos_00563980(x, y);
    } else if (Matches(key, "BUTTONINFO_GAP")) {
        float gap;
        CIniFileHandler_ReadFloat_0053B260(file, &gap);
        SetButtonInfoGap_005639C0(gap);
    } else if (Matches(key, "BUTTONINFO_COLOR")) {
        uint32_t colour;
        CIniFileHandler_ReadColour_0053B280(file, (uint8_t*)&colour);
        SetButtonInfoColour_005639D0(colour);
    } else if (Matches(key, "SAVEGAMES_PAGE_SLOTINFO_YOFFSET")) {
        float offset = 0.1f;
        CIniFileHandler_ReadFloat_0053B260(file, &offset);
        SaveGamesPage_SetSlotInfoYOffset_005663B0(offset);
    } else if (Matches(key, "COLORRAMP_NAME")) {
        CIniFileHandler_ReadQuotedString_0053BF40(file, (String_t*)&self->colourRampName);
    } else if (Matches(key, "COLORRAMP_RAMP_ID")) {
        CIniFileHandler_ReadInt_0053B6D0(file, &self->colourRampId);
    } else if (Matches(key, "COLORRAMP_SECONDS_IN")) {
        float seconds;
        CIniFileHandler_ReadFloat_0053B260(file, &seconds);
        self->colourRampSecondsIn = seconds;
    } else if (Matches(key, "COLORRAMP_SECONDS_ON")) {
        float seconds;
        CIniFileHandler_ReadFloat_0053B260(file, &seconds);
        self->colourRampSecondsOn = seconds;
    } else if (Matches(key, "COLORRAMP_SECONDS_OUT")) {
        float seconds;
        CIniFileHandler_ReadFloat_0053B260(file, &seconds);
        self->colourRampSecondsOut = seconds;
    } else if (Matches(key, "COLORRAMP_FREQUENCY")) {
        float frequency;
        CIniFileHandler_ReadFloat_0053B260(file, &frequency);
        self->colourRampFrequency = frequency;
    }
}

// Reads the menu description file: text defaults, pages, background animations, page effects and
// layered backgrounds. Then opens the page "start".
// @fn 0x00562F60 void(ecx)
extern "C" void MenuManager_t_LoadMenuFile_00562F60(MenuManager_t* self)
{
    CIniFileHandler* file = &g_IniFileHandler_006ECD10;
    CIniFileHandler_Open_0053BDE0(file, &g_MenuFilePath_0075963C, 0);

    String_t section;
    String_t_String_t_005FDDF0(&section, 256);
    while (CIniFileHandler_ReadSectionHeader_0053B0A0(file, &section)) {
        if (Matches(&section, "DEFAULTS")) {
            String_t key;
            String_t_String_t_005FDDF0(&key, 256);
            while (CIniFileHandler_ReadKey_0053B190(file, &key)) {
                ParseMenuDefault(self, file, &key);
            }
            String_t_Dtor_005FDB40(&key);
        } else if (String_t_Find_005FDBB0(&section, "PAGE") != nullptr) {
            // The page may change the text defaults for its own items only.
            TextStyle_t_Push_0055EC60();
            neo_Page* page = MenuManager_t_CreatePage_00562740(&section);
            CallThis<void>(VFUNC(page, PAGE_PARSE), page, file);
            MenuManager_t_AddPage_005626A0(self, page);
            TextStyle_t_Pop_0055BD20();
        } else if (String_t_Find_005FDBB0(&section, "BACKGROUNDANIM") != nullptr) {
            BackgroundAnimManager_t_ParseAnim_005565F0(BackgroundAnimManager_t_GetInstance_00556630(), file);
        } else if (String_t_Find_005FDBB0(&section, "EFFECTDATA") != nullptr) {
            PageEffectSettings_t_ParseEffect_00554A90((void*)PageEffectSettings_t_GetInstance_0042B033(), file);
        } else if (String_t_Find_005FDBB0(&section, "LAYEREDBACKGROUND") != nullptr) {
            LayeredBackgroundManager_t_ParseBackground_00550A60(LayeredBackgroundManager_t_GetInstance_00551390(), file);
        }
    }

    String_t startPage;
    String_t_String_t_005FDE50(&startPage, "start");
    MenuManager_t_OpenPageByName_00562B00(self, &startPage, kOpenMode1);
    String_t_Dtor_005FDB40(&startPage);
    CIniFileHandler_Close_0053AFA0(file);
    String_t_Dtor_005FDB40(&section);
}
