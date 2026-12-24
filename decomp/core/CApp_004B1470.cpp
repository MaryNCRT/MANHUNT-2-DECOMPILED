// CApp_ProcessState_004B1470.cpp - the game's main state machine: movies, frontend, level start, play and level end.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CSubtitleText.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"

// Values of g_AppState_006EC990. 3, 10 and 11 do nothing here.
enum AppState {
    APP_STATE_ENTER_FRONTEND = 0,
    APP_STATE_FRONTEND = 1,
    APP_STATE_START_LEVEL = 2,
    APP_STATE_PLAYING = 4,
    APP_STATE_LEAVE_LEVEL = 5,
    APP_STATE_RESTART_LEVEL = 6,
    APP_STATE_LEVEL_COMPLETED = 7,
    APP_STATE_LEVEL_PROGRESSION = 8,
    APP_STATE_RETURN_TO_FRONTEND = 9,
    APP_STATE_MOVIE = 12,
};

// Values of g_LevelOutcome_006D3830 used here.
enum LevelOutcome {
    LEVEL_COMPLETED = 1,
    LEVEL_RESTART = 4,  // the level is reset and played again
};

// Virtuals of the platform object (CPCPlatform, vtable 0065B824).
enum PlatformVirtual {
    PLATFORM_GET_TIME_MS = 0x04,
    PLATFORM_UNKNOWN_0C = 0x0C,  // does nothing on PC
    PLATFORM_RESET_TIME = 0x10,
    PLATFORM_SYNC_TIME = 0x14,
};

static const int32_t kIdleTimeoutMs = 60000;

extern "C" {
extern GameApp* g_GameApp_0079E700;
extern int32_t g_AppState_006EC990;
extern int32_t g_IdleTimeout_0075B754;
extern bool g_StingerMoviePending_0069452C;    // play the stinger movie on the first visit to the frontend
extern int32_t g_ContinueSavedLevel_0075B71C;  // the save was made inside the level being started
extern int32_t g_LevelOutcome_006D3830;        // LevelOutcome
extern TextureDictionary_t* g_LoadingTextures_00759524;
extern bool g_Unknown_00789463;                // ends the level; UpdateLevelProgression then clears it and starts a level at once, without the end screens (?)
extern int32_t g_ReturnToFrontend_006ECBAC;    // set by UpdateLevelProgression when the player leaves the end screens
extern void* g_Movie_0079E708;                 // the Bink movie being played
extern int32_t g_Paused_0078949C;
extern void* g_MovieFinishedCallback_006ECBB8;
extern cDMAudio g_DMAudio_00696ED8;
extern cMusicManager g_MusicManager_006FC1B8;
extern CText g_LevelText_0075FC88;
extern CSubtitleText g_SubtitleText_0075FCB0;

// @abi 0x004B12B0 al(s0)
bool PlayStingerMovie_004B12B0(void* finished);
// @abi 0x004B1250 al(s0)
bool PlayLevelIntroMovie_004B1250(void* finished);
// @abi 0x004B1290 al(s0)
bool PlayLevelOutroMovie_004B1290(void* finished);
// @abi 0x004B13D0 al()
uint8_t CApp_RunIntro_004B13D0();
// @abi 0x007D2A00 al()
bool CApp_StartLevel_007D2A00();
// @abi 0x004B1770 void()
void CApp_EnterLevelEndScreen_004B1770();
// @abi 0x004C5960 void(ecx)
void cDMAudio_Service_004C5960(cDMAudio* self);
// @abi 0x004AA840 void()
void FlushDeletedAnims_004AA840();
// @abi 0x00606270 void()
void CColourRamp_t_Update_00606270();
// @abi 0x005C4D90 eax()
int32_t Update_005C4D90();
// @abi 0x005C60B0 eax()
int32_t ResetLevel_005C60B0();
// @abi 0x005CA550 al(s0,s1)
bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t unused);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00562680 void(ecx,s0:b)
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
// @abi 0x005625B0 void(ecx,s0:b)
void MenuManager_t_ApplyOptions_005625B0(MenuManager_t* self, bool keepKeyBindings);
// @abi 0x004B1070 void()
void ShutdownLevel_004B1070();
// @abi 0x004C5CD0 void(ecx,s0:b)
void cMusicManager_SetMode_004C5CD0(cMusicManager* self, uint8_t mode);
// @abi 0x004B1100 void()
void LoadFrontendResources_004B1100();
// @abi 0x00541DC0 void()
void OpenStartPage_00541DC0();
// @abi 0x004B1110 eax()
int32_t InitLevel_004B1110();
// @abi 0x0056B3F0 eax(ecx)
int32_t CText_LoadLevelText_0056B3F0(CText* self);
// @abi 0x004B09F0 eax()
int32_t UpdateLevelProgression_004B09F0();
// @abi 0x004B1870 void()
void Clock_t_Tick_004B1870();
// @abi 0x006140C0 al()
bool Movie_Update_006140C0();
// @abi 0x00606EE0 void()
void CVideo_t_ResetTransforms_00606EE0();
// @abi 0x004B0090 void(ecx)
void CSubtitleText_FreeTextTables_004B0090(CSubtitleText* self);
// @abi 0x004C48B0 void()
void CriAdxStream_UpdateAll_004C48B0();
}

static void CallPlatform(int32_t virtualOffset)
{
    void* platform = g_GameApp_0079E700->platform;
    CallThis<void>(VFUNC(platform, virtualOffset), platform);
}

// The work every state shares at the end of a step.
static void UpdateServices()
{
    cDMAudio_Service_004C5960(&g_DMAudio_00696ED8);
    FlushDeletedAnims_004AA840();
    CColourRamp_t_Update_00606270();
}

// Does one step of the current application state and moves to the next state when it is done.
// Returns 0 if the game must stop: a level could not be started, or the movie callback said so.
// @fn 0x004B1470 eax()
extern "C" int32_t CApp_ProcessState_004B1470()
{
    CallPlatform(PLATFORM_UNKNOWN_0C);

    switch (g_AppState_006EC990) {
    case APP_STATE_ENTER_FRONTEND: {
        void* platform = g_GameApp_0079E700->platform;
        g_IdleTimeout_0075B754 = CallThis<int32_t>(VFUNC(platform, PLATFORM_GET_TIME_MS), platform) + kIdleTimeoutMs;
        g_AppState_006EC990 = APP_STATE_FRONTEND;
        CApp_ProcessState_004B1470();
        if (g_StingerMoviePending_0069452C) {
            PlayStingerMovie_004B12B0((void*)CApp_RunIntro_004B13D0);
            g_StingerMoviePending_0069452C = false;
        }
        break;
    }

    case APP_STATE_FRONTEND:
        Clock_t_Tick_004B1870();
        break;

    case APP_STATE_START_LEVEL:
        // The movie starts the level when it ends; without a movie the level starts now.
        if (g_ContinueSavedLevel_0075B71C == 0 && PlayLevelIntroMovie_004B1250((void*)CApp_StartLevel_007D2A00)) {
            return 1;
        }
        if (!CApp_StartLevel_007D2A00()) {
            return 0;
        }
        break;

    case APP_STATE_PLAYING:
        if (Update_005C4D90() == 0) {
            g_AppState_006EC990 = APP_STATE_LEAVE_LEVEL;
            UpdateServices();
            return 1;
        }
        break;

    case APP_STATE_LEAVE_LEVEL:
        if (g_LevelOutcome_006D3830 == LEVEL_RESTART) {
            ResetLevel_005C60B0();
            if (g_LoadingTextures_00759524) {
                TextureDictionary_t_Destroy_005CA550(g_LoadingTextures_00759524, 0);
                g_LoadingTextures_00759524 = nullptr;
            }
            g_AppState_006EC990 = APP_STATE_PLAYING;
            MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
            return 1;
        }

        ShutdownLevel_004B1070();
        cMusicManager_SetMode_004C5CD0(&g_MusicManager_006FC1B8, 0);
        if (g_Unknown_00789463) {
            LoadFrontendResources_004B1100();
            g_AppState_006EC990 = APP_STATE_LEVEL_PROGRESSION;
            return 1;
        }
        g_ContinueSavedLevel_0075B71C = 0;
        if (g_LevelOutcome_006D3830 == LEVEL_COMPLETED) {
            g_AppState_006EC990 = APP_STATE_LEVEL_COMPLETED;
            return 1;
        }
        LoadFrontendResources_004B1100();
        g_AppState_006EC990 = APP_STATE_ENTER_FRONTEND;
        OpenStartPage_00541DC0();
        return 1;

    case APP_STATE_RESTART_LEVEL:
        ShutdownLevel_004B1070();
        LoadFrontendResources_004B1100();
        InitLevel_004B1110();
        g_AppState_006EC990 = APP_STATE_PLAYING;
        return 1;

    case APP_STATE_LEVEL_COMPLETED:
        CallPlatform(PLATFORM_SYNC_TIME);
        CallPlatform(PLATFORM_RESET_TIME);
        CText_LoadLevelText_0056B3F0(&g_LevelText_0075FC88);
        if (!PlayLevelOutroMovie_004B1290((void*)CApp_EnterLevelEndScreen_004B1770)) {
            CApp_EnterLevelEndScreen_004B1770();
        }
        break;

    case APP_STATE_LEVEL_PROGRESSION:
        g_AppState_006EC990 = UpdateLevelProgression_004B09F0();
        if (g_ReturnToFrontend_006ECBAC != 0) {
            g_AppState_006EC990 = APP_STATE_RETURN_TO_FRONTEND;
            g_ReturnToFrontend_006ECBAC = 0;
            UpdateServices();
            return 1;
        }
        break;

    case APP_STATE_RETURN_TO_FRONTEND:
        CallPlatform(PLATFORM_SYNC_TIME);
        CallPlatform(PLATFORM_RESET_TIME);
        g_AppState_006EC990 = APP_STATE_ENTER_FRONTEND;
        OpenStartPage_00541DC0();
        CApp_ProcessState_004B1470();
        break;

    case APP_STATE_MOVIE: {
        if (g_Movie_0079E708 != nullptr) {
            if (g_Paused_0078949C != 0 || Movie_Update_006140C0()) {
                return 1;
            }
            CVideo_t_ResetTransforms_00606EE0();  // the original also passes 1, which is never read
        }
        CSubtitleText_FreeTextTables_004B0090(&g_SubtitleText_0075FCB0);
        MenuManager_t_ApplyOptions_005625B0(MenuManager_t_GetInstance_00562DF0(), true);

        // Cleared before the call: the callback may start another movie.
        void* finished = g_MovieFinishedCallback_006ECBB8;
        g_MovieFinishedCallback_006ECBB8 = nullptr;
        // CApp_EnterLevelEndScreen has no return value in our source, but leaves 1 in al.
        return finished ? CallC<uint8_t>(finished) : 1;
    }
    }

    // The state may have changed above. While a level waits to start, only the streams are serviced.
    if (g_AppState_006EC990 == APP_STATE_START_LEVEL) {
        CriAdxStream_UpdateAll_004C48B0();
        FlushDeletedAnims_004AA840();
        CColourRamp_t_Update_00606270();
        return 1;
    }
    UpdateServices();
    return 1;
}
