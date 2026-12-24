// UpdateLevelProgression_004B09F0.cpp - what happens on the screens after a level: save, next level or back to the frontend.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"

// Values of the application state (g_AppState_006EC990) returned here.
enum AppState {
    APP_STATE_ENTER_FRONTEND = 0,
    APP_STATE_FRONTEND = 1,
    APP_STATE_START_LEVEL = 2,
    APP_STATE_LEVEL_PROGRESSION = 8,
};

// Values of g_MessageScreen_0075CD2C used here.
enum MessageScreen {
    kMessageNone = 0,
    kMessageIdle = 2,  // (?) shown when a question is answered while no menu is active
    kMessageQuitQuestion = 0x33,
    kMessageContinueUnsaved = 0x34,
};

// What the player asked for on the end screens.
enum EndScreenAction {
    END_SCREEN_NONE,
    END_SCREEN_CONTINUE,  // go on to the save page
    END_SCREEN_LEAVE,     // go on without saving, after a question
    END_SCREEN_BACK,
};

enum PlatformVirtual {
    PLATFORM_GET_TIME_MS = 0x04,
};

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

static const int32_t kNumKeyEvents = 10;
static const int32_t kKeyReturn = 0x1C;
static const int32_t kNoKey = 0xFF;
static const int32_t kSpecialLevel = 998;  // (?) no level follows it: saving leads back to the frontend
static const int32_t kMinEndScreenFrames = 30;
static const int32_t kIdleTimeoutMs = 60000;

static const char kCemetery[] = "A15_Cemetery";
static const char kManor[] = "A18_Manor";
static const char kSavePage[] = "ingame completed save";

extern "C" {
extern GameApp* g_GameApp_0079E700;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern int32_t g_GameState_006D3834;
extern int32_t g_ReturnToFrontend_006ECBAC;     // tells CApp_ProcessState to go back to the frontend
extern int32_t g_ReturnAfterSave_006ECBB0;      // go to the frontend when the save page closes
extern int32_t g_ReturnToFrontend_0075CA10;                      // (?) request to return to the frontend, read by 00547E00
extern int32_t g_0075C9C4;                      // (?) the save page is done: go on to the next level
extern bool g_Unknown_00789463;                 // start a level at once, without the end screens
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxResult_0075CAC8;     // -1 none yet, 1 confirmed
extern int32_t g_MessageScreen_0075CD2C;
extern int32_t g_MenuFrames_00789450;           // frames since the level ended
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_Unknown_006944AC;              // (?) the level to go on with
extern char g_CurrentLevelName_00694A30[];
extern LevelName g_LevelNames_006EBF90[];
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_0076BE44;                      // (?) a cheat flag; rules out continuing
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_IdleTimeout_0075B754;
extern cMusicManager g_MusicManager_006FC1B8;
extern cDMAudio g_DMAudio_00696ED8;

// @abi 0x00547E00 eax()
word_t Sub_00547E00();
// @abi 0x00549490 eax(s0)
int32_t SetMessageScreen_00549490(int32_t screen);
// @abi 0x004C5C90 void(ecx)
void cMusicManager_StopAll_004C5C90(cMusicManager* self);
// @abi 0x004C5940 void()
void cDMAudio_ResetTimers_004C5940();
// @abi 0x0053E150 void()
void Sub_0053E150();
// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x004CFA50 eax(s0)
int32_t FindLevelIndexByName_004CFA50(const char* name);
// @abi 0x0056A4C0 al(s0)
bool IsLevelUnlocked_0056A4C0(int32_t level);
// @abi 0x0053E2C0 eax(s0)
word_t SetCurrentLevel_0053E2C0(word_t level);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00562680 void(ecx,s0:b)
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00562B00 void(ecx,s0,s1)
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
// @abi 0x00562420 al(ecx,s0)
bool MenuManager_t_CurrentPageStartsWith_00562420(MenuManager_t* self, const String_t* prefix);
// @abi 0x005623F0 al(ecx,s0)
bool MenuManager_t_IsCurrentPage_005623F0(MenuManager_t* self, const String_t* name);
// @abi 0x005472A0 eax()
int32_t CanContinueAfterLevel_005472A0();
// @abi 0x00548DE0 eax()
int32_t Menu_Accept_00548DE0();
// @abi 0x00548F30 eax()
int32_t Menu_Back_00548F30();
// @abi 0x0056F390 void(ecx)
void InputState_t_ConsumeButtons_0056F390(InputState_t* self);
// @abi 0x004B00E0 eax()
int32_t IsPadButton8JustPressed_004B00E0();
// @abi 0x00541DC0 void()
void OpenStartPage_00541DC0();
// @abi 0x00598370 void()
void CPlayer_ClearSavedInventory_00598370();
}

static bool IsMenuActive()
{
    return MenuManager_t_GetInstance_00562DF0()->active;
}

static void SetMenuActive(bool active)
{
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), active);
}

static bool IsCurrentPage(const char* pageName)
{
    String_t name;
    String_t_String_t_005FDE50(&name, pageName);
    bool isCurrent = MenuManager_t_IsCurrentPage_005623F0(MenuManager_t_GetInstance_00562DF0(), &name);
    String_t_Dtor_005FDB40(&name);
    return isCurrent;
}

static void OpenPage(const char* pageName)
{
    String_t name;
    String_t_String_t_005FDE50(&name, pageName);
    MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &name, 1);
    String_t_Dtor_005FDB40(&name);
}

// The "ingame completed..." pages are open and shown.
static bool IsCompletedMenuShown()
{
    String_t prefix;
    String_t_String_t_005FDE50(&prefix, "ingame completed");
    bool shown = MenuManager_t_CurrentPageStartsWith_00562420(MenuManager_t_GetInstance_00562DF0(), &prefix) &&
                 IsMenuActive();
    String_t_Dtor_005FDB40(&prefix);
    return shown;
}

static void StopSounds()
{
    cMusicManager_StopAll_004C5C90(&g_MusicManager_006FC1B8);
    cDMAudio_ResetTimers_004C5940();
}

static int32_t ReturnToFrontend()
{
    SetMessageScreen_00549490(kMessageNone);
    g_ReturnToFrontend_006ECBAC = 1;
    return APP_STATE_LEVEL_PROGRESSION;
}

// True in the frame Return goes down while the quit question is shown: that key answers the question.
static bool IsReturnAnsweringQuitQuestion()
{
    if (g_MessageScreen_0075CD2C != kMessageQuitQuestion || g_InputEnabled_006B17C4 == 0) {
        return false;
    }
    for (const KeyEvent_t& event : g_KeyEvents_0076BEA0) {
        if (event.scanCode == kKeyReturn) {
            return event.pressed != 0;
        }
        if (event.scanCode == kNoKey) {
            break;
        }
    }
    return false;
}

static EndScreenAction ReadEndScreenAction(bool canContinue)
{
    bool returnAnswersQuestion = IsReturnAnsweringQuitQuestion();
    if (g_0076BE44 == 0 && Menu_Accept_00548DE0() != 0 && !IsMenuActive() && !returnAnswersQuestion) {
        if (!canContinue) {
            return END_SCREEN_LEAVE;
        }
        return IsCompletedMenuShown() ? END_SCREEN_NONE : END_SCREEN_CONTINUE;
    }

    if (Menu_Back_00548F30() != 0 && !IsCurrentPage("ingame completed cwos")) {
        return IsMenuActive() ? END_SCREEN_LEAVE : END_SCREEN_BACK;
    }
    if (canContinue && IsPadButton8JustPressed_004B00E0() != 0 && !IsMenuActive()) {
        return END_SCREEN_LEAVE;
    }
    return END_SCREEN_NONE;
}

// Stores the progress, except after the last two levels, and goes back to the start page.
static int32_t LeaveToStartPage()
{
    bool noLevelInProgress = g_SaveProfile_007604B0->currentLevel < 0;
    const char* lastLevelName = g_LevelNames_006EBF90[g_SaveProfile_007604B0->lastCompletedLevel].text;
    bool wasCemetery = _stricmp(lastLevelName, kCemetery) == 0;
    bool wasManor = _stricmp(lastLevelName, kManor) == 0;
    if (!wasCemetery && !wasManor) {
        g_Unknown_006944AC = noLevelInProgress ? g_LevelNumber_006ECBA0 + 1 : g_LevelNumber_006ECBA0;
        g_SaveProfile_007604B0->lastCompletedLevel = g_LevelNumber_006ECBA0;
        g_SaveProfile_007604B0->nextLevel = g_Unknown_006944AC;
    }
    StopSounds();
    SetMessageScreen_00549490(kMessageNone);
    OpenStartPage_00541DC0();
    CPlayer_ClearSavedInventory_00598370();
    return APP_STATE_ENTER_FRONTEND;
}

// Goes on once the save page is done: the next level, the scene selection after a replayed level,
// or the start page after the last levels.
static int32_t GoToNextLevel(int32_t finishedLevel, bool replaying)
{
    g_0075C9C4 = 0;
    if (_stricmp(g_CurrentLevelName_00694A30, kCemetery) == 0 ||
        _stricmp(g_CurrentLevelName_00694A30, kManor) == 0) {
        return LeaveToStartPage();
    }

    int32_t nextLevel = g_Unknown_006944AC;
    if (nextLevel == FindLevelIndexByName_004CFA50(kCemetery)) {
        int32_t manor = FindLevelIndexByName_004CFA50(kManor);
        if (IsLevelUnlocked_0056A4C0(manor)) {
            nextLevel = manor;
        }
    }

    if (nextLevel == -1) {
        SetCurrentLevel_0053E2C0(finishedLevel + 1);
    } else if (replaying) {
        SetMessageScreen_00549490(kMessageNone);
        SetMenuActive(true);
        OpenPage("scene selection");
        void* platform = g_GameApp_0079E700->platform;
        g_IdleTimeout_0075B754 = CallThis<int32_t>(VFUNC(platform, PLATFORM_GET_TIME_MS), platform) + kIdleTimeoutMs;
        return APP_STATE_FRONTEND;
    } else {
        SetCurrentLevel_0053E2C0(nextLevel);
        g_Unknown_006944AC = nextLevel + 1;
    }

    StopSounds();
    SetMessageScreen_00549490(kMessageNone);
    SetMenuActive(false);
    return APP_STATE_START_LEVEL;
}

// Records the finished level in the profile and opens the save page.
static void OpenSavePage()
{
    InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
    StopSounds();
    SetMessageScreen_00549490(kMessageNone);
    g_SaveProfile_007604B0->currentLevel = -1;
    if (!g_SaveProfile_007604B0->replaying) {
        g_SaveProfile_007604B0->nextLevel = g_Unknown_006944AC;
        g_SaveProfile_007604B0->lastCompletedLevel = g_LevelNumber_006ECBA0;
    }
    SetMenuActive(true);
    OpenPage(kSavePage);
    if (g_LevelNumber_006ECBA0 == kSpecialLevel) {
        g_ReturnAfterSave_006ECBB0 = 1;
    }
}

// One step of the screens after a level. Returns the next application state;
// APP_STATE_LEVEL_PROGRESSION means that the player has not decided yet.
// @fn 0x004B09F0 eax()
extern "C" int32_t UpdateLevelProgression_004B09F0()
{
    g_ReturnToFrontend_006ECBAC = 0;
    bool replaying = g_SaveProfile_007604B0->replaying;

    if (g_GameState_006D3834 == 0 || g_GameState_006D3834 == 2) {
        if (Sub_00547E00() != 0) {
            g_ReturnToFrontend_0075CA10 = 0;
            return ReturnToFrontend();
        }
        g_0075C9C4 = 1;
    }

    if (g_Unknown_00789463) {
        g_Unknown_00789463 = false;
        g_0075C9C4 = 0;
        StopSounds();
        SetMessageScreen_00549490(kMessageNone);
        Sub_0053E150();
        return APP_STATE_START_LEVEL;
    }

    if (g_MessageBoxOpen_0075C948 == 0) {
        int32_t finishedLevel = g_LevelNumber_006ECBA0;
        // Called with the level number, which it ignores; always 0 in this build.
        bool isExtraLevel = ReturnZero_004E08D0() != 0;  // (?)

        if (g_0075C9C4 != 0) {
            if (g_ReturnAfterSave_006ECBB0 != 0) {
                g_ReturnAfterSave_006ECBB0 = 0;
                return ReturnToFrontend();
            }
            return GoToNextLevel(isExtraLevel ? finishedLevel - 1 : finishedLevel, replaying);
        }

        if (g_MenuFrames_00789450 >= kMinEndScreenFrames) {
            bool canContinue = !isExtraLevel && CanContinueAfterLevel_005472A0() != 0;
            EndScreenAction action = ReadEndScreenAction(canContinue);

            if (action == END_SCREEN_BACK) {
                if (g_0076BE44 != 0) {
                    return LeaveToStartPage();
                }
                if (g_LevelNumber_006ECBA0 != kSpecialLevel) {
                    InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
                    SetMessageScreen_00549490(IsCurrentPage(kSavePage) ? kMessageContinueUnsaved
                                                                       : kMessageQuitQuestion);
                }
            } else if (action != END_SCREEN_NONE) {
                if (Sub_00547E00() != 0) {
                    g_ReturnToFrontend_0075CA10 = 0;
                    return ReturnToFrontend();
                }
                if (action == END_SCREEN_CONTINUE) {
                    OpenSavePage();
                    return APP_STATE_LEVEL_PROGRESSION;
                }
                InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
                SetMessageScreen_00549490(kMessageContinueUnsaved);
            }
        }
    }

    int32_t answer = g_MessageBoxResult_0075CAC8;
    bool answeredContinueUnsaved = false;
    if (answer != -1) {
        int32_t oldScreen = SetMessageScreen_00549490(IsMenuActive() ? kMessageNone : kMessageIdle);
        answeredContinueUnsaved = oldScreen == kMessageContinueUnsaved;
    }
    if (answer == 1) {
        if (!answeredContinueUnsaved && !IsCurrentPage(kSavePage)) {
            return LeaveToStartPage();
        }
        g_0075C9C4 = 1;
    }
    return APP_STATE_LEVEL_PROGRESSION;
}
