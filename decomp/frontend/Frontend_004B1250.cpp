// Frontend odds and ends: level movies, the eye inset of the menu backgrounds, the tape counter,
// the picture dictionaries, screen fades with a callback, the start page, message boxes and
// small full-screen drawing helpers.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/EyeLayerInset.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/WeaponSlotColours_t.h"
#include "mh2/classes/neo_Picture.h"

typedef uint16_t wchar16;

enum LevelMovie {
    MOVIE_INTRO = 0,
    MOVIE_OUTRO = 1,
    MOVIE_FIRST_LEVEL = 2,
    MOVIE_STINGER = 3,
};

extern "C" {
void Mem_Free_00580EF0(void* memory);
float RandomFloat_00401040();
bool PlayLevelMovie_0041EF56(int32_t movie);

void EyeLayerInset_SetFirstFrame_0053D570(EyeLayerInset* self);

void* LoadTexDictionary_0053DF00(const char* path);
void FindFrontendTextures_0053DF10();
void TextureDictionary_t_Destroy_005CA550(void* dictionary, int32_t unused);
LoadingBar_t* LoadingBar_t_GetInstance_0042E162();

int32_t SetCurrentLevel_0053E2C0(int32_t level);
int32_t AlwaysTrue_004202E6();

MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
String_t* MenuManager_t_GetFirstPageName_00561BC0();
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, String_t* name, int32_t openMode);
void MenuManager_t_SetNoiseLayersEnabled_00562A80(MenuManager_t* self, bool enabled);
void cMusicManager_StopAll_004C5C90(void* self);
void cMusicManager_SetMode_004C5CD0(void* self, uint8_t mode);
void CColourRamp_t_PushRamp_00606B80(int32_t ramp, const char* texture, int32_t row, float time);

void SetAlphaBlendDefault_006094B0();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, int32_t a11, int32_t a12);
void CIm_t_DrawScanlines_0060B530(int32_t red, int32_t green, int32_t blue, int32_t alpha);
void DrawPromptScreen_00548070(const wchar16* text1, const wchar16* text2, const wchar16* text3, const wchar16* text4);
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);

void ResetKeyBindings_00547F30();
void Sub_00547130();
void Sub_00547150();
void Sub_00547170();
void Sub_00547270();

extern void* g_MovieFinishedCallback_006ECBB8;
extern uint8_t g_MusicManager_006FC1B8[];
extern WeaponSlotColours_t g_WeaponSlotColours_0075B57C;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern uint8_t vt_EyeLayerInset_00662F1C[];

// The video tape counter shown on screen: 30 frames a second.
extern int32_t g_TapeHours_0075B73C;
extern int32_t g_TapeMinutes_0075B740;
extern int32_t g_TapeSeconds_0075B744;
extern int32_t g_TapeFrames_0075B748;

extern int32_t g_FrontendMode_0075B7AC;
extern uint8_t g_Unknown_0076F4BC;
extern uint8_t g_0076F5FC;

// The manager starts with the frontend's texture dictionaries: global, gui, in-game and a fourth.
extern TextureManager_t g_TextureManager_0075BDB8;
extern const char* g_GlobalPicturesPath_0075982C;
extern const char* g_GuiPicturesPath_007597FC;
extern const char* g_IngamePicturesPath_0075959C;
extern void* g_LoadingTextures_00759524;

extern int32_t g_0075B718;  // set when a level was picked
extern int32_t g_ContinueSavedLevel_0075B71C;  // nonzero: the level starts without its intro movie
extern uint8_t g_CanSave_0075F758;

// Two pending screen changes, each with a function to run at the end.
extern int32_t g_Callback1Pending_0075B138;
extern int32_t g_Callback1Level_0075B13C;
extern void* g_Callback1_0075B140;
extern int32_t g_Callback2Pending_0075B144;
extern int32_t g_Callback2Level_0075B148;
extern void* g_Callback2_0075B14C;

// A rectangle to be drawn over the HUD once.
extern float g_OverlayX_0075B2C8;
extern float g_OverlayY_0075B2CC;
extern float g_OverlayWidth_0075B2D0;
extern float g_OverlayHeight_0075B2D4;
extern int32_t g_OverlayPending_0075B2D8;
extern int32_t g_OverlayRed_0075B2DC;
extern int32_t g_OverlayGreen_0075B2E0;
extern int32_t g_OverlayBlue_0075B2E4;
extern int32_t g_OverlayAlpha_0075B2E8;

extern int32_t g_0076DE38;
extern bool g_0075C2AC;
extern int32_t g_Unknown_0075B0F4;
extern int32_t g_0075B758;

extern int32_t g_Unknown_0075B0F0;
extern int32_t g_0075B0F8;
extern int32_t g_Unknown_0075B130;
extern int32_t g_InLevel_0075B6F8;
extern int32_t g_Unknown_0075B6FC;
extern int32_t g_0075B700;
extern int32_t g_0076BE44;
extern int32_t g_UseMemoryCard_0076B334;

extern int32_t g_MenuState_006A3DAC;
extern int32_t g_DefaultMenuState_006A432C;

// The message box.
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxVisible_0075C94C;
extern int32_t g_MessageBoxAnswered_0075C950;
extern int32_t g_MessageBoxJustOpened_0075C954;
extern int32_t g_MessageBoxBackEnabled_0075C958;
extern const wchar16* g_MessageBoxText_0075C95C;
extern const wchar16* g_MessageBoxTitle_0075C960;
extern int32_t g_MessageBoxButtonCount_0075C964;
extern const wchar16* g_MessageBoxButtons_0075C968;
extern const wchar16* g_MessageBoxButton2_0075C96C;
extern const wchar16* g_MessageBoxButton3_0075C970;
extern int32_t g_MessageBoxSelected_0075C974;       // from 0
extern int32_t g_MessageBoxConfirmButton_0075C978;  // choosing this one gives result 1
extern bool g_MessageBoxOpaque_0075C97C;

// Menu state set up by Menu_Init.
extern float g_AspectScale_0075A944;
extern float g_0075C2B0;
extern float g_0075C2B4;
extern float g_0075C2B8;
extern float g_0075C2BC;
extern float g_0075C2C0;
extern float g_0075C2C4;
extern float g_0075C2C8;
extern float g_0075C2CC;
extern int32_t g_0075C2D0;
extern int32_t g_0075C2D4;
extern float g_0075C2D8;
extern float g_0075C2DC;
extern float g_0075C2E0;
extern float g_0075C2E4;
extern int32_t g_0075C868;
extern int32_t g_0075C86C;
extern int32_t g_0075C994;
extern int32_t g_0075C998;
extern int32_t g_0075C99C;
extern int32_t g_0075C9A0;
extern int32_t g_0075C9DC;

// Menu mouse cursor and what it points at.
extern int32_t g_0075C8D0;
extern int32_t g_0075C8D4;
extern int32_t g_0075C8D8;
extern int32_t g_0075C8DC;
extern int32_t g_0075C8E0;
extern int32_t g_MousePromptsActive_0075C8E4;
extern int32_t g_0075C8E8;
extern int32_t g_0075C8EC;
extern int32_t g_LeftClicked_0075C8F0;
extern int32_t g_RightClicked_0075C8F4;
extern int32_t g_0075C8F8;
extern int32_t g_Prompt3Clicked_0075C8FC;
extern int32_t g_Prompt4Clicked_0075C900;
extern int32_t g_0075C90C;
extern int32_t g_0075C910;
extern int32_t g_0075C914;
extern int32_t g_0075C91C;
extern float g_MenuCursorX_0075C920;
extern float g_MenuCursorY_0075C924;
extern float g_MenuCursorWidth_0075C928;
extern float g_MenuCursorHeight_0075C92C;

extern const wchar16 g_EmptyLevelName_0075CA08[];
extern int32_t g_MessageScreen_0075CD2C;
}

// @abi 0x0041EF56 al(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00401040 st0()
// @abi 0x0053D570 void(ecx)
// @abi 0x0053DF00 eax(s0)
// @abi 0x0053DF10 void()
// @abi 0x005CA550 void(s0,s1)
// @abi 0x0042E162 eax()
// @abi 0x0053E2C0 eax(s0)
// @abi 0x004202E6 eax()
// @abi 0x00562DF0 eax()
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x00561BC0 eax()
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562A80 void(ecx,s0:b)
// @abi 0x004C5C90 void(ecx)
// @abi 0x004C5CD0 void(ecx,s0:b)
// @abi 0x00606B80 void(s0,s1,s2,s3)
// @abi 0x006094B0 void()
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0060B530 void(s0,s1,s2,s3)
// @abi 0x00548070 void(s0,s1,s2,s3)
// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
// @abi 0x00547F30 void()
// @abi 0x00547130 void()
// @abi 0x00547150 void()
// @abi 0x00547170 void()
// @abi 0x00547270 void()

// Plays the movie before the current level; `finished` is kept to be called afterwards.
// Returns false if there is no movie to play.
// @fn 0x004B1250 al(s0)
extern "C" bool PlayLevelIntroMovie_004B1250(void* finished)
{
    g_MovieFinishedCallback_006ECBB8 = finished;
    return PlayLevelMovie_0041EF56(MOVIE_INTRO);
}

// Plays the movie of the first level (A01_Escape_Asylum).
// @fn 0x004B1270 al(s0)
extern "C" bool PlayFirstLevelMovie_004B1270(void* finished)
{
    g_MovieFinishedCallback_006ECBB8 = finished;
    return PlayLevelMovie_0041EF56(MOVIE_FIRST_LEVEL);
}

// Plays the movie after the current level.
// @fn 0x004B1290 al(s0)
extern "C" bool PlayLevelOutroMovie_004B1290(void* finished)
{
    g_MovieFinishedCallback_006ECBB8 = finished;
    return PlayLevelMovie_0041EF56(MOVIE_OUTRO);
}

// Plays the "stinger" movie.
// @fn 0x004B12B0 al(s0)
extern "C" bool PlayStingerMovie_004B12B0(void* finished)
{
    g_MovieFinishedCallback_006ECBB8 = finished;
    return PlayLevelMovie_0041EF56(MOVIE_STINGER);
}

// @fn 0x0053D350 void(ecx)
extern "C" void EyeLayerInset_Dtor_0053D350(EyeLayerInset* self)
{
    AT(void*, self, 0) = vt_EyeLayerInset_00662F1C;
    if (self->picture) {
        CallThis<void>(VFUNC(self->picture, 0x0), self->picture, 1);  // delete
    }
}

// Forgets the picture's texture, so that it is looked up again.
// @fn 0x0053D560 void(ecx)
extern "C" void EyeLayerInset_ResetTextures_0053D560(EyeLayerInset* self)
{
    if (self->picture) {
        ((neo_Picture*)self->picture)->texture = nullptr;
    }
}

// @fn 0x0053D590 eax(ecx)
extern "C" EyeLayerInset* EyeLayerInset_Ctor_0053D590(EyeLayerInset* self)
{
    AT(void*, self, 0) = vt_EyeLayerInset_00662F1C;
    self->picture = nullptr;
    self->u0 = 0.0f;
    self->v0 = 0.0f;
    self->u1 = 0.0f;
    self->v1 = 0.0f;
    self->frame = 0;
    self->timer = 0.0f;
    self->interval = 0.0f;
    EyeLayerInset_SetFirstFrame_0053D570(self);
    return self;
}

// @fn 0x0053D5C0 eax(ecx,s0:b)
extern "C" EyeLayerInset* EyeLayerInset_ScalarDeletingDtor_0053D5C0(EyeLayerInset* self, uint8_t flags)
{
    EyeLayerInset_Dtor_0053D350(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00434CC0 eax()
extern "C" WeaponSlotColours_t* WeaponSlotColours_t_GetInstance_00434CC0()
{
    return &g_WeaponSlotColours_0075B57C;
}

// Moves the tape counter on by one frame; it wraps after 99:59:59.
// @fn 0x0053DDB0 void()
extern "C" void TapeCounter_Advance_0053DDB0()
{
    if (++g_TapeFrames_0075B748 < 30) {
        return;
    }
    g_TapeFrames_0075B748 = 0;
    if (++g_TapeSeconds_0075B744 < 60) {
        return;
    }
    g_TapeSeconds_0075B744 = 0;
    if (++g_TapeMinutes_0075B740 < 60) {
        return;
    }
    g_TapeMinutes_0075B740 = 0;
    if (++g_TapeHours_0075B73C >= 100) {
        g_TapeHours_0075B73C = 0;
    }
}

static float RandomInRange(double minimum, double maximum)
{
    return (float)(RandomFloat_00401040() * (maximum - minimum) + minimum);
}

// Starts the tape counter at a random time.
// @fn 0x0053DE20 void()
extern "C" void TapeCounter_Randomise_0053DE20()
{
    float frames = RandomInRange(0.0, 20.0);
    float seconds = RandomInRange(0.0, 50.0);
    float minutes = RandomInRange(0.0, 50.0);
    float hours = RandomInRange(0.0, 2.0);
    g_TapeHours_0075B73C = (int32_t)hours;
    g_TapeMinutes_0075B740 = (int32_t)minutes;
    g_TapeSeconds_0075B744 = (int32_t)seconds;
    g_TapeFrames_0075B748 = (int32_t)frames;
}

// @fn 0x004103A7 eax()
extern "C" int32_t GetFrontendMode_004103A7()
{
    return g_FrontendMode_0075B7AC;
}

// @fn 0x0053DEE0 eax()
extern "C" int32_t Sub_0053DEE0()
{
    return !g_Unknown_0076F4BC && g_0076F5FC;
}

// Loads global_pc.tex. The original also passes 0, 0 to LoadTexDictionary, which ignores them.
// @fn 0x0053DF20 eax()
extern "C" int32_t LoadGlobalPictures_0053DF20()
{
    g_TextureManager_0075BDB8.dictionary0 = LoadTexDictionary_0053DF00(g_GlobalPicturesPath_0075982C);
    if (!g_TextureManager_0075BDB8.dictionary0) {
        return 0;
    }
    FindFrontendTextures_0053DF10();
    return 1;
}

// @fn 0x0053DF50 void()
extern "C" void UnloadGlobalPictures_0053DF50()
{
    if (g_TextureManager_0075BDB8.dictionary0) {
        TextureDictionary_t_Destroy_005CA550(g_TextureManager_0075BDB8.dictionary0, 0);
        g_TextureManager_0075BDB8.dictionary0 = nullptr;
    }
}

// Loads gui_pc.tex unless it is loaded already. (LoadTexDictionary ignores two more arguments, 0 and 1.)
// @fn 0x0053DF70 eax()
extern "C" int32_t LoadGuiPictures_0053DF70()
{
    if (!g_TextureManager_0075BDB8.dictionary1) {
        g_TextureManager_0075BDB8.dictionary1 = LoadTexDictionary_0053DF00(g_GuiPicturesPath_007597FC);
        if (!g_TextureManager_0075BDB8.dictionary1) {
            return 0;
        }
    }
    FindFrontendTextures_0053DF10();
    return 1;
}

// @fn 0x0053DFA0 void(s0:b)
extern "C" void UnloadGuiPictures_0053DFA0(bool findTextures)
{
    if (g_TextureManager_0075BDB8.dictionary1) {
        TextureDictionary_t_Destroy_005CA550(g_TextureManager_0075BDB8.dictionary1, 1);
        g_TextureManager_0075BDB8.dictionary1 = nullptr;
    }
    if (findTextures) {
        FindFrontendTextures_0053DF10();
    }
}

// Frees the fourth picture dictionary.
// @fn 0x0053DFD0 void()
extern "C" void UnloadPictures3_0053DFD0()
{
    void*& dictionary3 = AT(void*, &g_TextureManager_0075BDB8.dictionary2, sizeof(void*));
    if (dictionary3) {
        TextureDictionary_t_Destroy_005CA550(dictionary3, 0);
        dictionary3 = nullptr;
    }
}

// Loads ingame_pc.tex. (LoadTexDictionary ignores two more arguments, 0 and 0.)
// @fn 0x0053DFF0 eax()
extern "C" int32_t LoadIngamePictures_0053DFF0()
{
    g_TextureManager_0075BDB8.dictionary2 = LoadTexDictionary_0053DF00(g_IngamePicturesPath_0075959C);
    if (!g_TextureManager_0075BDB8.dictionary2) {
        return 0;
    }
    FindFrontendTextures_0053DF10();
    return 1;
}

// @fn 0x0053E020 void()
extern "C" void UnloadIngamePictures_0053E020()
{
    if (g_TextureManager_0075BDB8.dictionary2) {
        TextureDictionary_t_Destroy_005CA550(g_TextureManager_0075BDB8.dictionary2, 0);
        g_TextureManager_0075BDB8.dictionary2 = nullptr;
    }
}

// Frees the loading screen's textures.
// @fn 0x0053E1B0 void()
extern "C" void UnloadLoadingTextures_0053E1B0()
{
    LoadingBar_t_GetInstance_0042E162();  // the inlined member function does not use the object
    if (g_LoadingTextures_00759524) {
        TextureDictionary_t_Destroy_005CA550(g_LoadingTextures_00759524, 0);
        g_LoadingTextures_00759524 = nullptr;
    }
}

// @fn 0x0053E2E0 void(s0)
extern "C" void SetLevelAndRefresh_0053E2E0(int32_t level)
{
    SetCurrentLevel_0053E2C0(level);
    g_0075B718 = 1;
}

// Asks for `callback` to be run at the end of the first kind of screen change; ignored if one is pending.
// @fn 0x0053E360 void(s0)
extern "C" void QueueFrontendCallback1_0053E360(void* callback)
{
    if (g_Callback1Pending_0075B138 == 0) {
        g_Callback1Pending_0075B138 = 1;
        g_Callback1Level_0075B13C = 255;
        g_Callback1_0075B140 = callback;
    }
}

// The same for the second kind, which counts from 0.
// @fn 0x0053E390 void(s0)
extern "C" void QueueFrontendCallback2_0053E390(void* callback)
{
    if (g_Callback2Pending_0075B144 == 0) {
        g_Callback2Pending_0075B144 = 1;
        g_Callback2Level_0075B148 = 0;
        g_Callback2_0075B14C = callback;
    }
}

// Draws the requested overlay rectangle once, then goes back to a white full-screen one.
// @fn 0x0053E3C0 void()
extern "C" void DrawPendingOverlayRect_0053E3C0()
{
    if (g_OverlayPending_0075B2D8 == 0) {
        return;
    }
    SetAlphaBlendDefault_006094B0();
    g_OverlayPending_0075B2D8 = 0;
    CIm_t_DrawSprite_0042041B(g_OverlayX_0075B2C8, g_OverlayY_0075B2CC, g_OverlayWidth_0075B2D0, g_OverlayHeight_0075B2D4,
                              g_OverlayRed_0075B2DC, g_OverlayGreen_0075B2E0, g_OverlayBlue_0075B2E4,
                              g_OverlayAlpha_0075B2E8, nullptr, false, 0, 0);
    g_OverlayX_0075B2C8 = 0.0f;
    g_OverlayY_0075B2CC = 0.0f;
    g_OverlayWidth_0075B2D0 = 1.0f;
    g_OverlayHeight_0075B2D4 = 1.0f;
    g_OverlayRed_0075B2DC = 255;
    g_OverlayGreen_0075B2E0 = 255;
    g_OverlayBlue_0075B2E4 = 255;
    g_OverlayAlpha_0075B2E8 = 255;
}

// While 0076DE38 is set, holds back the flag 0075B0F4 (keeping a copy in 0075C2AC) and
// every seventh call puts it back and returns true.
// @fn 0x0053F360 al()
extern "C" bool Sub_0053F360()
{
    if (g_0076DE38 == 0) {
        return false;
    }
    bool wasSet = g_Unknown_0075B0F4 != 0;
    int32_t calls = g_0075B758;
    g_0075C2AC = wasSet;
    g_Unknown_0075B0F4 = 0;
    g_0075B758 = calls + 1;
    if (calls <= 5) {
        return false;
    }
    g_Unknown_0075B0F4 = wasSet;
    g_0075B758 = 0;
    return true;
}

// Opens the first menu page and puts the frontend in its starting state, without music.
// @fn 0x00541DC0 void()
extern "C" void OpenStartPage_00541DC0()
{
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), true);

    MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
    MenuManager_t_OpenPageByName_00562B00(menu, MenuManager_t_GetFirstPageName_00561BC0(), 1);
    MenuManager_t_SetNoiseLayersEnabled_00562A80(menu, true);

    g_Unknown_0075B0F0 = 1;
    g_0075B0F8 = 1;
    g_0075B700 = 0;
    g_Unknown_0075B130 = 0;
    g_Unknown_0075B6FC = 0;
    g_InLevel_0075B6F8 = 0;

    cMusicManager_StopAll_004C5C90(g_MusicManager_006FC1B8);
    cMusicManager_SetMode_004C5CD0(g_MusicManager_006FC1B8, 0);

    if (g_TextureManager_0075BDB8.dictionary0) {
        CColourRamp_t_PushRamp_00606B80(0, "FE_genramps", 1, 0.0f);
    }
}

// Whether the level complete screen offers to continue.
// @fn 0x005472A0 eax()
extern "C" int32_t CanContinueAfterLevel_005472A0()
{
    // AlwaysTrue is a member function of the save games object 007605F0, which it does not use.
    return g_0076BE44 == 0 && g_UseMemoryCard_0076B334 != 0 && AlwaysTrue_004202E6() != 0;
}

// Picks the level to start. With `keepProgress` the profile's own level is left alone;
// otherwise it is cleared.
// @fn 0x005472D0 void(s0,s1)
extern "C" void StartLevelFromMenu_005472D0(int32_t level, int32_t keepProgress)
{
    SetLevelAndRefresh_0053E2E0(level);
    g_CanSave_0075F758 = 0;
    if (keepProgress) {
        g_ContinueSavedLevel_0075B71C = g_SaveProfile_007604B0->currentLevel == level;
    } else {
        g_SaveProfile_007604B0->currentLevel = -1;
    }
}

// 0 stands for the default state.
// @fn 0x005476B0 void(s0)
extern "C" void SetMenuState_005476B0(int32_t state)
{
    if (state == 0) {
        state = g_DefaultMenuState_006A432C;
    }
    g_MenuState_006A3DAC = state;
}

// Opens a message box with one button; ignored if one is open already.
// @fn 0x00547710 void(s0,s1,s2,s3:b)
extern "C" void MessageBox_Open1_00547710(const wchar16* text, const wchar16* title, const wchar16* button, bool a4)
{
    if (g_MessageBoxOpen_0075C948 != 0) {
        return;
    }
    g_MessageBoxOpen_0075C948 = 1;
    g_MessageBoxVisible_0075C94C = 1;
    g_MessageBoxAnswered_0075C950 = 0;
    g_MessageBoxJustOpened_0075C954 = 1;
    g_MessageBoxText_0075C95C = text;
    g_MessageBoxButtonCount_0075C964 = 1;
    g_MessageBoxButton2_0075C96C = nullptr;
    g_MessageBoxButton3_0075C970 = nullptr;
    g_MessageBoxSelected_0075C974 = 0;
    g_MessageBoxConfirmButton_0075C978 = 0;
    g_MessageBoxBackEnabled_0075C958 = 0;
    g_MessageBoxTitle_0075C960 = title;
    g_MessageBoxButtons_0075C968 = button;
    g_MessageBoxOpaque_0075C97C = a4;
}

// Two buttons; `selected` and `confirmButton` count from 1.
// @fn 0x00547780 void(s0,s1,s2,s3,s4,s5,s6:b)
extern "C" void MessageBox_Open2_00547780(const wchar16* text, const wchar16* title, const wchar16* button1,
                                          const wchar16* button2, int32_t selected, int32_t confirmButton, bool a7)
{
    if (g_MessageBoxOpen_0075C948 != 0) {
        return;
    }
    g_MessageBoxText_0075C95C = text;
    g_MessageBoxTitle_0075C960 = title;
    g_MessageBoxButtons_0075C968 = button1;
    g_MessageBoxAnswered_0075C950 = 0;
    g_MessageBoxButton3_0075C970 = nullptr;
    g_MessageBoxButton2_0075C96C = button2;
    g_MessageBoxOpen_0075C948 = 1;
    g_MessageBoxVisible_0075C94C = 1;
    g_MessageBoxJustOpened_0075C954 = 1;
    g_MessageBoxBackEnabled_0075C958 = 1;
    g_MessageBoxButtonCount_0075C964 = 2;
    g_MessageBoxSelected_0075C974 = selected - 1;
    g_MessageBoxConfirmButton_0075C978 = confirmButton - 1;
    g_MessageBoxOpaque_0075C97C = a7;
}

// Three buttons; `selected` counts from 1.
// @fn 0x00547810 void(s0,s1,s2,s3,s4,s5,s6:b)
extern "C" void MessageBox_Open3_00547810(const wchar16* text, const wchar16* title, const wchar16* button1,
                                          const wchar16* button2, const wchar16* button3, int32_t selected, bool a7)
{
    if (g_MessageBoxOpen_0075C948 != 0) {
        return;
    }
    g_MessageBoxText_0075C95C = text;
    g_MessageBoxTitle_0075C960 = title;
    g_MessageBoxButtons_0075C968 = button1;
    g_MessageBoxButton2_0075C96C = button2;
    g_MessageBoxButton3_0075C970 = button3;
    g_MessageBoxOpen_0075C948 = 1;
    g_MessageBoxVisible_0075C94C = 1;
    g_MessageBoxJustOpened_0075C954 = 1;
    g_MessageBoxConfirmButton_0075C978 = 1;
    g_MessageBoxAnswered_0075C950 = 0;
    g_MessageBoxButtonCount_0075C964 = 3;
    g_MessageBoxSelected_0075C974 = selected - 1;
    g_MessageBoxBackEnabled_0075C958 = 0;
    g_MessageBoxOpaque_0075C97C = a7;
}

// -1 while there is no answer. Then closes the box and returns 1 for a one-button box, whether the
// confirm button was chosen for two buttons, or the chosen button (from 0) for three.
// @fn 0x005478B0 eax()
extern "C" int32_t MessageBox_GetResult_005478B0()
{
    if (g_MessageBoxOpen_0075C948 == 0 || g_MessageBoxAnswered_0075C950 == 0) {
        return -1;
    }
    g_MessageBoxOpen_0075C948 = 0;
    switch (g_MessageBoxButtonCount_0075C964) {
    case 1:
        return 1;
    case 2:
        return g_MessageBoxSelected_0075C974 == g_MessageBoxConfirmButton_0075C978;
    default:
        return g_MessageBoxSelected_0075C974;
    }
}

// Default key bindings and menu state; the cursor starts in the middle of the screen.
// @fn 0x00547F90 void()
extern "C" void Menu_Init_00547F90()
{
    ResetKeyBindings_00547F30();

    g_0075C2B0 = 0.0f;
    g_0075C2B4 = 0.0f;
    g_0075C2B8 = 0.0f;
    g_0075C2BC = 0.0f;
    g_MessageBoxOpen_0075C948 = 0;
    g_MessageBoxVisible_0075C94C = 0;
    g_MessageBoxAnswered_0075C950 = 0;
    g_0075C2C0 = g_AspectScale_0075A944;
    g_0075C2C4 = 1.0f;
    g_0075C2C8 = g_AspectScale_0075A944;
    g_0075C2CC = 1.0f;
    g_0075C2D0 = 1;
    g_0075C2D4 = 0;
    g_0075C994 = 0;
    g_0075C998 = 2;
    g_0075C99C = 0;
    g_0075C9A0 = 7;
    g_0075C868 = 3;
    g_0075C86C = 0;
    g_0075C2D8 = 0.0f;
    g_0075C2DC = 0.5f;
    g_0075C2E0 = 0.0f;
    g_0075C2E4 = 0.5f;

    Sub_00547130();
    Sub_00547270();
    Sub_00547150();
    Sub_00547170();

    g_MenuCursorX_0075C920 = 0.5f;
    g_MenuCursorY_0075C924 = 0.5f;
    g_MenuCursorWidth_0075C928 = 0.04f;
    g_MenuCursorHeight_0075C92C = 0.04f;
    g_0075C8D0 = 0;
    g_0075C8D4 = 0;
    g_0075C8D8 = 0;
    g_0075C8DC = -1;
    g_0075C8E0 = 1;
    g_MousePromptsActive_0075C8E4 = 0;
    g_0075C8E8 = 0;
    g_0075C8EC = 0;
    g_LeftClicked_0075C8F0 = 0;
    g_RightClicked_0075C8F4 = 0;
    g_0075C8F8 = 0;
    g_Prompt3Clicked_0075C8FC = 0;
    g_Prompt4Clicked_0075C900 = 0;
    g_0075C914 = 0;
    g_0075C90C = -1;
    g_0075C910 = -1;
    g_0075C91C = -1;
}

// @fn 0x00547650 void()
extern "C" void Sub_00547650()
{
    if (g_0075C9DC != 0) {
        g_0075C9DC = 0;
    }
}

// Draws the prompt texts and scanlines over the screen. The first text is not used: an empty one
// takes its place.
// @fn 0x005484D0 void(s0,s1,s2,s3)
extern "C" void DrawPromptScreenArgs_005484D0(const wchar16* /*unused*/, const wchar16* text2, const wchar16* text3,
                                              const wchar16* text4)
{
    DrawPromptScreen_00548070(g_EmptyLevelName_0075CA08, text2, text3, text4);
    CIm_t_DrawScanlines_0060B530(0, 0, 0, 32);
}

// Whether the current message screen is one that asks or tells the player something in a dialog.
// @fn 0x00549D30 al()
extern "C" bool IsMessageScreenDialog_00549D30()
{
    switch (g_MessageScreen_0075CD2C) {
    case 9:
    case 10:
    case 12:
    case 13:
    case 15:
    case 16:
    case 17:
    case 20:
    case 21:
    case 22:
    case 30:
    case 32:
    case 33:
    case 34:
    case 36:
    case 38:
    case 39:
    case 40:
    case 51:
    case 52:
    case 54:
    case 55:
    case 57:
        return true;
    default:
        return false;
    }
}

// @fn 0x00549FC0 void(s0,s1,s2,s3)
extern "C" void DrawFullScreenRect_00549FC0(int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, red, green, blue, alpha, nullptr, false, 0, 0);
}

// The x position that centres the text on the screen.
// @fn 0x0054A020 st0(s0,s1,s2)
extern "C" float CentreText8X_0054A020(const char* text, float scale, int32_t font)
{
    return (float)(0.5 - (double)GetTextWidth8_005440E0(text, scale, font, false) * 0.5);
}
