// The menu system's larger pieces: the loading screen, the table of named options, the page
// factory, opening pages by name, and how a page reacts to input and to being entered.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ConfirmNewGamePage.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/LevelRecord_t.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MenuOption_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SaveSlots_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/StartPageMH.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TexAnimator.h"
#include "mh2/classes/TextTable_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/TvGlitch_t.h"
#include "mh2/classes/neo_ConfirmIngameQuitPage.h"
#include "mh2/classes/neo_ControllerPage.h"
#include "mh2/classes/neo_DefaultSettingsPage.h"
#include "mh2/classes/neo_InfoPage.h"
#include "mh2/classes/neo_IngameBrightnessPage.h"
#include "mh2/classes/neo_IngameMainPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_NewGameBrightnessPage.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_SaveGamesPage.h"
#include "mh2/classes/neo_SceneSelectionPage.h"
#include "mh2/classes/neo_StartLanguageSelectionPage.h"

typedef uint16_t wchar16;

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

enum {
    PAGE_ROWS = 25,
    PAGE_COLUMNS = 5,
    MAX_PAGES = 50,
};

enum Language {
    kLanguageGerman = 1,
    kLanguageFrench = 2,
    kLanguageItalian = 3,
    kLanguageSpanish = 4,
};

enum {
    kItemTypeLink = 4,          // the "Cancel" items are of this type
    kLeaveTransition = 1,
    kEnterTransition = 4,
    kLevelNone = -1,            // SaveProfile_t::currentLevel
    kLevelNewGame = -2,
    kOperationLoadPages = 6,    // CLoadSave::operation while a load or delete page is open (?)
    kOperationSavePages = 7,    // the same for a save page (?)
    MOUSE_MOVED = 0x400,        // bit of the mouse button word
    kTextEffectOutline = 2,
};

// Byte offsets of the virtual functions used here.
enum {
    D3DDEV_GET_BACK_BUFFER = 0x48,
    D3DDEV_SET_RENDER_TARGET = 0x94,
    D3DDEV_BEGIN_SCENE = 0xA4,
    COM_RELEASE = 0x08,

    PAGE_SET_MANAGER = 0x0C,
    PAGE_SET_TARGET_PAGE = 0x10,
    PAGE_ON_PRESSED_80 = 0x20,
    PAGE_ON_PRESSED_40 = 0x24,
    PAGE_ON_NOT_PRESSED = 0x28,
    PAGE_BEFORE_ACTIVATE = 0x2C,  // (?)
    PAGE_START_TRANSITION = 0x34,

    ITEM_RESTORE = 0x1C,  // sliders and switches go back to their saved value

    TIMER_GET_TIME = 0x04,
};

extern "C" {
void* GetD3DDevice_00404010();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
String_t* Page_GetName_00426B91(neo_Page* self);
int32_t CLoadSave_InitialisingGameScreenHandler_0042E7E8(CLoadSave* self, int32_t operation);
void ClearKeyStates_004B0180();
void CObstacleProbe_t_SetPed_005180F0(CObstacleProbe_t* self, void* value);
void* LoadTexDictionary_0053DF00(const char* path);
void CentredToScreen_0053E0D0(Vec2* point);
float GetFontHeight_0053EC60(int32_t font, float scale);
void SetTextColour_0053F490(uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha);
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
void PrintText_00544180(wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t style, bool scaleForLanguage);
void GetLevelNameText_00547490(int32_t level, wchar16** outNumber, wchar16** outName);
void SetMenuState_005476B0(int32_t state);
int32_t Pad_Pressed40_00547900();
int32_t Pad_Pressed80_00547930();
int32_t Menu_Left_00548B80();
int32_t Menu_Right_00548C30();
int32_t Menu_Up_00548CE0();
int32_t Menu_Down_00548D60();
int32_t Menu_Accept_00548DE0();
int32_t Menu_Back_00548F30();
void CommitDifficulty_005490F0();
void* TvGlitch_t_Ctor_0054FE50(TvGlitch_t* self);
void TexAnimator_SetRangeY_0054FE80(void* self, float from, float to);
void TvGlitch_t_SetHeight_0054FEA0(TvGlitch_t* self, float height);
void TvGlitch_t_SetMaxOnTime_0054FEB0(TvGlitch_t* self, float seconds);
void TvGlitch_t_SetMaxOffTime_0054FEC0(TvGlitch_t* self, float seconds);
void TvGlitch_t_SetProbability_0054FED0(TvGlitch_t* self, float percent);
void* ConfirmNewGamePage_Ctor_00550540(ConfirmNewGamePage* self);
LayeredPage* LayeredPage_Ctor_00553100(LayeredPage* self);
void* StartPageMH_Ctor_00554E70(StartPageMH* self);
void* TexAnimator_Ctor_00554F30(TexAnimator* self);
void TexAnimator_SetRangeX_00554F70(TexAnimator* self, float from, float to);
void TexAnimator_SetFrameCount_00554F90(TexAnimator* self, uint32_t frameCount);
void TexAnimator_SetDirection_00554FC0(TexAnimator* self, int32_t direction);
void TexAnimator_SetEnabled_00554FD0(TexAnimator* self, bool enabled);
void TexAnimator_SetTiling_00554FE0(TexAnimator* self, uint32_t tilesX, uint32_t tilesY);
void BackgroundAnim_t_Restart_00556320(BackgroundAnim_t* self);
void* ConfirmIngameQuitPage_Ctor_00556C50(neo_ConfirmIngameQuitPage* self);
void* ControllerPage_Ctor_005572C0(neo_ControllerPage* self, int32_t plain);
void* IngameMainPage_Ctor_0055ADC0(neo_IngameMainPage* self);
bool Item_IsMouseOverRow_0055C210(neo_Item* self, const Vec2* point);
bool Item_IsMouseOver_0055C2F0(neo_Item* self, const Vec2* point);
bool Item_IsSelectable_0055C6C0(neo_Item* self);
void* InfoPage_Ctor_00561940(neo_InfoPage* self);
void* NewGameBrightnessPage_Ctor_005619A0(neo_NewGameBrightnessPage* self);
void* StartLanguageSelectionPage_Ctor_005619F0(neo_StartLanguageSelectionPage* self);
void* DefaultSettingsPage_Ctor_00561A40(neo_DefaultSettingsPage* self, int32_t plain);
void MenuOption_t_Set_00561AC0(MenuOption_t* self, const String_t* name, int32_t* value, int32_t maximum);
void MenuManager_t_LoadStaticTextures_00561C00(MenuManager_t* self);
void MenuManager_t_OpenPage_00562290(MenuManager_t* self, int32_t pageIndex, int32_t transition, uint8_t openMode);
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
void MenuManager_t_ApplyOptions_005625B0(MenuManager_t* self, bool keepKeyBindings);
void MenuManager_t_CreateSceneSelectionPage_005626E0(MenuManager_t* self);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_LoadMenuFile_00562F60(MenuManager_t* self);
neo_Page* Page_Ctor_00563A10(neo_Page* self);
void Page_SelectNextRow_00563C40(neo_Page* self);
void Page_SelectPreviousRow_00563CE0(neo_Page* self);
void Page_SelectPreviousColumn_00563D80(neo_Page* self);
void Page_SelectNextColumn_00563E20(neo_Page* self);
neo_Item* Page_FindItem_00564040(neo_Page* self, const String_t* name);
void InfoPage_UpdateSelected_00564220(neo_Page* self);
void Page_UpdateUnselectedItems_00564260(neo_Page* self);
void Page_SetSelection_005642C0(neo_Page* self, uint32_t row, uint32_t column);
void Page_SelectItemByName_005647E0(neo_Page* self, const String_t* name);
void Page_SelectDifficultyItem_00564820(neo_Page* self);
void* SaveGamesPage_Ctor_00566390(neo_SaveGamesPage* self);
neo_SceneSelectionPage* SceneSelectionPage_Ctor_00566F60(neo_SceneSelectionPage* self);
void TextTable_t_Free_0056AC20(TextTable_t* self);
wchar16* StringToUpperWide_0056AEA0(wchar16* text);
void WideStrCpy_0056B050(wchar16* out, const wchar16* text);
int32_t WideStrLen_0056B080(const wchar16* text);
void* CText_Ctor_0056B540(CText* self);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void ShiftPadHistory_0056E440();
bool SaveSlots_t_HasAnySave_0056EC40(SaveSlots_t* self);
bool SaveSlots_t_AreAllSlotsEmpty_0056EC60(SaveSlots_t* self);
void InputState_t_ClearSticks_0056F380(InputState_t* self);
void* Mem_Alloc_00580ED0(uint32_t size);
void ClearCurrentCamera_005B7720();
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t clear);
void* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name);
bool Texture_t_SetRenderTarget_005CA650(void* self);
void CEScriptManager_SetOnCreate_005DF1F0(void* self, word_t value);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void* CVideo_t_GetCurrentBackBuffer_00606C90();
void CVideo_t_EndFrame_00607030();
void SetAlphaBlendDefault_006094B0();
void Begin2D_0060B610(int32_t action);

// Defined further down.
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);

extern uint8_t vt_CText_00665598[];
extern uint8_t vt_neo_IngameBrightnessPage_00665634[];

extern int32_t g_MaxLightQuality_006A9CF4;
extern int32_t g_InputEnabled_006B17C4;
extern LevelName g_LevelFolders_006EB580[];
extern LevelName g_LevelNames_006EBF90[];
extern int32_t g_LevelNumber_006ECBA0;
extern void* g_LoadingTextures_00759524;
extern const char* g_LevelsPath_007595E4;
extern const char* g_LoadingPictureFile_00759714;  // file name inside the level's folder
extern int32_t g_TextEffect_0075B690;              // 0 none, 1 shadow, 2 outline
extern Camera_t* g_FrontendCamera_0075B6F0;
extern uint32_t g_IdleTimeout_0075B754;
extern bool g_0075F0F1;  // (?) set on the save slot pages of a new game
extern CText g_GlobalText_0075FC9C;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern Settings_t g_Settings_007604C8;
extern bool g_StereoMode_007604F8;
extern CLoadSave g_LoadSave_007605F0;
extern Vec2 g_MouseDelta_0076BE64;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_NumMultisampleModes_0079BEF8;
extern GameApp* g_GameApp_0079E700;
}
// @abi 0x00404010 eax()
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x00426B91 eax(ecx)
// @abi 0x0042E7E8 eax(ecx,s0)
// @abi 0x004B0180 void()
// @abi 0x005180F0 void(ecx,s0)
// @abi 0x0053DF00 eax(s0)
// @abi 0x0053E0D0 void(s0)
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x00547490 void(s0,s1,s2)
// @abi 0x005476B0 void(s0)
// @abi 0x00547900 eax()
// @abi 0x00547930 eax()
// @abi 0x00548B80 eax()
// @abi 0x00548C30 eax()
// @abi 0x00548CE0 eax()
// @abi 0x00548D60 eax()
// @abi 0x00548DE0 eax()
// @abi 0x00548F30 eax()
// @abi 0x005490F0 void()
// @abi 0x0054FE50 eax(ecx)
// @abi 0x0054FE80 void(ecx,s0,s1)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x0054FEB0 void(ecx,s0)
// @abi 0x0054FEC0 void(ecx,s0)
// @abi 0x0054FED0 void(ecx,s0)
// @abi 0x00550540 eax(ecx)
// @abi 0x00553100 eax(ecx)
// @abi 0x00554E70 eax(ecx)
// @abi 0x00554F30 eax(ecx)
// @abi 0x00554F70 void(ecx,s0,s1)
// @abi 0x00554F90 void(ecx,s0)
// @abi 0x00554FC0 void(ecx,s0)
// @abi 0x00554FD0 void(ecx,s0:b)
// @abi 0x00554FE0 void(ecx,s0,s1)
// @abi 0x00556320 void(ecx)
// @abi 0x00556C50 eax(ecx)
// @abi 0x005572C0 eax(ecx,s0)
// @abi 0x0055ADC0 eax(ecx)
// @abi 0x0055C210 al(ecx,s0)
// @abi 0x0055C2F0 al(ecx,s0)
// @abi 0x0055C6C0 al(ecx)
// @abi 0x00561940 eax(ecx)
// @abi 0x005619A0 eax(ecx)
// @abi 0x005619F0 eax(ecx)
// @abi 0x00561A40 eax(ecx,s0)
// @abi 0x00561AC0 void(ecx,s0,s1,s2)
// @abi 0x00561C00 void(ecx)
// @abi 0x00562290 void(ecx,s0,s1,s2:b)
// @abi 0x005622E0 void(ecx)
// @abi 0x005625B0 void(ecx,s0:b)
// @abi 0x005626E0 void(ecx)
// @abi 0x00562DF0 eax()
// @abi 0x00562F60 void(ecx)
// @abi 0x00563A10 eax(ecx)
// @abi 0x00563C40 void(ecx)
// @abi 0x00563CE0 void(ecx)
// @abi 0x00563D80 void(ecx)
// @abi 0x00563E20 void(ecx)
// @abi 0x00564040 eax(ecx,s0)
// @abi 0x00564220 void(ecx)
// @abi 0x00564260 void(ecx)
// @abi 0x005642C0 void(ecx,s0,s1)
// @abi 0x005647E0 void(ecx,s0)
// @abi 0x00564820 void(ecx)
// @abi 0x00566390 eax(ecx)
// @abi 0x00566F60 eax(ecx)
// @abi 0x0056AC20 void(ecx)
// @abi 0x0056AEA0 eax(s0)
// @abi 0x0056B050 void(s0,s1)
// @abi 0x0056B080 eax(s0)
// @abi 0x0056B540 eax(ecx)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056E440 void()
// @abi 0x0056EC40 al(ecx)
// @abi 0x0056EC60 al(ecx)
// @abi 0x0056F380 void(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x005B7720 void()
// @abi 0x005B80D0 eax(ecx,s0)
// @abi 0x005CA510 eax(ecx,s0)
// @abi 0x005CA650 al(ecx)
// @abi 0x005DF1F0 void(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00606C90 eax()
// @abi 0x00607030 void()
// @abi 0x006094B0 void()
// @abi 0x0060B610 void(s0)

// The headers give a string object's first word only (its text pointer).
static inline String_t* PageName(neo_Page* page) { return (String_t*)&page->name; }
static inline String_t* PageParentName(neo_Page* page) { return (String_t*)&page->parentName; }
static inline String_t* ItemName(neo_Item* item) { return (String_t*)&item->name; }

static inline neo_Page* CurrentPage(MenuManager_t* menu) { return (neo_Page*)menu->currentPage; }

static inline neo_Item* ItemAt(neo_Page* page, uint32_t row, uint32_t column)
{
    return (neo_Item*)page->items[row * PAGE_COLUMNS + column];
}

// Draws one frame of the loading screen: the level's PICLOAD picture, its number and name, and
// the progress bar.
// @fn 0x0041E6DE void(ecx,s0,s1)
extern "C" void LoadingBar_t_DrawLoadingScreen_0041E6DE(LoadingBar_t* self, int32_t total, int32_t progress)
{
    const float RIGHT_EDGE = 0.9f;
    const float TEXT_BOTTOM = 0.73671875f;
    const float LEVEL_TEXT_SCALE = 1.4f;
    const float BAR_X = 0.63828125f;
    const float BAR_Y = 0.81875f;
    const float BAR_WIDTH = 0.26171875f;
    const float BAR_HEIGHT = 0.017578125f;
    const int32_t FONT = 2;

    int32_t previousTextEffect = g_TextEffect_0075B690;
    g_TextEffect_0075B690 = kTextEffectOutline;

    if (progress > total) {
        progress = total;
    }
    float fraction = 0.0f;
    if (total > 0) {
        fraction = (float)((double)progress / (double)(total - 1));
    }

    char picturePath[128];
    _snprintf(picturePath, 127, "%s%s%s", g_LevelsPath_007595E4, g_LevelFolders_006EB580[g_LevelNumber_006ECBA0].text,
              g_LoadingPictureFile_00759714);
    if (!g_LoadingTextures_00759524) {
        // The original also passes 0, 0, which LoadTexDictionary ignores.
        g_LoadingTextures_00759524 = LoadTexDictionary_0053DF00(picturePath);
    }
    void* picture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)g_LoadingTextures_00759524, "PICLOAD");
    Camera_t* camera = g_FrontendCamera_0075B6F0;

    if (g_Settings_007604C8.antialiasing > 0 || g_StereoMode_007604F8) {
        void* backBuffer;
        void* device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, D3DDEV_GET_BACK_BUFFER), device, 0, 0, 0, &backBuffer);
        device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, D3DDEV_SET_RENDER_TARGET), device, 0, backBuffer);
        CallStd<int32_t>(VFUNC(backBuffer, COM_RELEASE), backBuffer);
    } else {
        Texture_t_SetRenderTarget_005CA650(CVideo_t_GetCurrentBackBuffer_00606C90());
    }

    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, D3DDEV_BEGIN_SCENE), device);

    if (Camera_t_BeginScene_005B80D0(camera, 1)) {
        SetAlphaBlendDefault_006094B0();
        Begin2D_0060B610(0);
        CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 255, picture, false, 0, 0);

        wchar16* levelNumber;
        wchar16* levelName;
        GetLevelNameText_00547490(g_LevelNumber_006ECBA0, &levelNumber, &levelName);
        WideStrLen_0056B080(levelNumber);  // the result is not used
        wchar16 levelNumberUpper[256];
        WideStrCpy_0056B050(levelNumberUpper, levelNumber);

        CText text;  // only there to call its upper-case function
        CText_Ctor_0056B540(&text);
        StringToUpperWide_0056AEA0(levelNumberUpper);

        bool hasName = levelName[0] != 0;
        float lineHeight = GetFontHeight_0053EC60(FONT, LEVEL_TEXT_SCALE);
        wchar16* loadingText = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "LOADLEV", nullptr);
        float loadingWidth = GetTextWidth_00543F30(loadingText, 1.0f, FONT, false);
        float numberWidth = GetTextWidth_00543F30(levelNumberUpper, LEVEL_TEXT_SCALE, FONT, false);

        const uint8_t* colour = self->loadingTextColour;
        SetTextColour_0053F490(colour[0], colour[1], colour[2], colour[3]);
        PrintText_00544180(loadingText, (float)((double)RIGHT_EDGE - loadingWidth), TEXT_BOTTOM, 1.0f, 1.0f, 0.0f, FONT, false);

        // The number goes one line above "loading", or two when the level's name comes between them.
        float y = (float)((double)TEXT_BOTTOM - lineHeight);
        if (hasName) {
            y = (float)((double)y - lineHeight);
        }
        colour = self->levelNameColour;
        SetTextColour_0053F490(colour[0], colour[1], colour[2], colour[3]);
        PrintText_00544180(levelNumberUpper, (float)((double)RIGHT_EDGE - numberWidth), y, LEVEL_TEXT_SCALE, LEVEL_TEXT_SCALE,
                           0.0f, FONT, false);
        if (hasName) {
            float nameWidth = GetTextWidth_00543F30(levelName, LEVEL_TEXT_SCALE, FONT, false);
            PrintText_00544180(levelName, (float)((double)RIGHT_EDGE - nameWidth), (float)((double)y + lineHeight),
                               LEVEL_TEXT_SCALE, LEVEL_TEXT_SCALE, 0.0f, FONT, false);
        }

        colour = self->backgroundColour;
        CIm_t_DrawSprite_0042041B(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, colour[0], colour[1], colour[2], colour[3], nullptr,
                                  false, 0, 0);
        colour = self->foregroundColour;
        CIm_t_DrawSprite_0042041B(BAR_X, BAR_Y, (float)((double)fraction * BAR_WIDTH), BAR_HEIGHT, colour[0], colour[1],
                                  colour[2], colour[3], nullptr, false, 0, 0);
        Begin2D_0060B610(1);
        ClearCurrentCamera_005B7720();

        // CText's destructor frees both tables, and so do the tables' own destructors.
        TextTable_t* keys = (TextTable_t*)&text.keys;
        TextTable_t* data = (TextTable_t*)&text.data;
        text.vtable = (void**)vt_CText_00665598;
        TextTable_t_Free_0056AC20(data);
        TextTable_t_Free_0056AC20(keys);
        TextTable_t_Free_0056AC20(data);
        TextTable_t_Free_0056AC20(keys);
    }

    ShiftPadHistory_0056E440();
    CVideo_t_EndFrame_00607030();
    g_TextEffect_0075B690 = previousTextEffect;
}

static void RegisterOption(MenuOption_t* option, const char* name, int32_t* value, int32_t maximum)
{
    String_t optionName;
    String_t_String_t_005FDE50(&optionName, name);
    MenuOption_t_Set_00561AC0(option, &optionName, value, maximum);
    String_t_Dtor_005FDB40(&optionName);
}

// Connects the option names used in the menu file with the settings they change.
// @fn 0x00561C50 void(ecx)
extern "C" void MenuManager_t_RegisterOptions_00561C50(MenuManager_t* self)
{
    MenuOption_t* options = self->options;
    Settings_t* settings = &g_Settings_007604C8;

    RegisterOption(&options[0], "soundType", &g_SaveProfile_007604B0->soundType, 1);
    RegisterOption(&options[1], "subtitles", &settings->subtitles, 1);
    RegisterOption(&options[2], "volumeSFX", &settings->volumeSfx, 16);
    RegisterOption(&options[3], "volumeMusic", &settings->volumeMusic, 16);
    RegisterOption(&options[4], "noise fx", &settings->noiseFx, 1);
    RegisterOption(&options[5], "screen h", &g_SaveProfile_007604B0->screenH, 32);
    RegisterOption(&options[6], "screen v", &g_SaveProfile_007604B0->screenV, 32);
    RegisterOption(&options[7], "controller setup", &g_SaveProfile_007604B0->controllerSetup, 1);
    RegisterOption(&options[8], "invert look", &g_SaveProfile_007604B0->invertLook, 1);
    RegisterOption(&options[9], "invert aim", &settings->invertAim, 1);
    RegisterOption(&options[10], "aim sensitivity", &g_SaveProfile_007604B0->aimSensitivity, 16);
    RegisterOption(&options[11], "vibration", &g_SaveProfile_007604B0->vibration, 1);
    RegisterOption(&options[12], "brightness slider", &settings->brightness, 20);
    RegisterOption(&options[13], "widescreen", &g_SaveProfile_007604B0->widescreen, 1);
    RegisterOption(&options[14], "advancedgun", &g_SaveProfile_007604B0->advancedGun, 1);
    RegisterOption(&options[15], "exectype", &g_SaveProfile_007604B0->execType, 1);
    RegisterOption(&options[16], "targetx", &g_SaveProfile_007604B0->targetX, 16);
    RegisterOption(&options[17], "targety", &g_SaveProfile_007604B0->targetY, 16);
    RegisterOption(&options[18], "lookx", &g_SaveProfile_007604B0->lookX, 16);
    RegisterOption(&options[19], "looky", &g_SaveProfile_007604B0->lookY, 16);
    RegisterOption(&options[20], "shadows", &settings->shadows, 4);
    RegisterOption(&options[21], "texturefilter", &settings->textureFilter, 5);
    RegisterOption(&options[22], "lightquality", &settings->lightQuality, g_MaxLightQuality_006A9CF4);
    RegisterOption(&options[23], "antialiasing", &settings->antialiasing, g_NumMultisampleModes_0079BEF8);
    RegisterOption(&options[24], "controltype", &settings->controlType, 1);
}

// Creates the page object for a page type of the menu file; null when the type is unknown.
// (A method of MenuManager_t that never looks at its object.)
// @fn 0x00562740 eax(s0)
extern "C" neo_Page* MenuManager_t_CreatePage_00562740(String_t* type)
{
    neo_Page* page = nullptr;
    void* memory;

    if (String_t_Equals_005FDA80(type, "PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_Page));
        page = memory ? Page_Ctor_00563A10((neo_Page*)memory) : nullptr;
    }

    if (String_t_Equals_005FDA80(type, "LAYERED_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(LayeredPage));
        return memory ? (neo_Page*)LayeredPage_Ctor_00553100((LayeredPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "INGAMEMAIN_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_IngameMainPage));
        return memory ? (neo_Page*)IngameMainPage_Ctor_0055ADC0((neo_IngameMainPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "INGAMEBRIGHTNESS_PAGE")) {
        page = (neo_Page*)Mem_Alloc_00580ED0(sizeof(neo_IngameBrightnessPage));
        if (!page) {
            return nullptr;
        }
        Page_Ctor_00563A10(page);
        page->vtable = (void**)vt_neo_IngameBrightnessPage_00665634;
        return page;
    }
    if (String_t_Equals_005FDA80(type, "SCENESELECTION_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_SceneSelectionPage));
        return memory ? (neo_Page*)SceneSelectionPage_Ctor_00566F60((neo_SceneSelectionPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "INGAMECONFIRMQUIT_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_ConfirmIngameQuitPage));
        return memory ? (neo_Page*)ConfirmIngameQuitPage_Ctor_00556C50((neo_ConfirmIngameQuitPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "SAVEGAMES_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_SaveGamesPage));
        return memory ? (neo_Page*)SaveGamesPage_Ctor_00566390((neo_SaveGamesPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "CONTROLLER_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_ControllerPage));
        return memory ? (neo_Page*)ControllerPage_Ctor_005572C0((neo_ControllerPage*)memory, 1) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "LAYERED_CONTROLLER_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_ControllerPage));
        return memory ? (neo_Page*)ControllerPage_Ctor_005572C0((neo_ControllerPage*)memory, 0) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "NEW_GAME_BRIGHTNESS_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_NewGameBrightnessPage));
        return memory ? (neo_Page*)NewGameBrightnessPage_Ctor_005619A0((neo_NewGameBrightnessPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "START_LANGUAGE_SELECTION_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_StartLanguageSelectionPage));
        return memory ? (neo_Page*)StartLanguageSelectionPage_Ctor_005619F0((neo_StartLanguageSelectionPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "DEFAULT_SETTINGS_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_DefaultSettingsPage));
        return memory ? (neo_Page*)DefaultSettingsPage_Ctor_00561A40((neo_DefaultSettingsPage*)memory, 1) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "LAYERED_DEFAULT_SETTINGS_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_DefaultSettingsPage));
        return memory ? (neo_Page*)DefaultSettingsPage_Ctor_00561A40((neo_DefaultSettingsPage*)memory, 0) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "INFO_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(neo_InfoPage));
        return memory ? (neo_Page*)InfoPage_Ctor_00561940((neo_InfoPage*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "START_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(StartPageMH));
        return memory ? (neo_Page*)StartPageMH_Ctor_00554E70((StartPageMH*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(type, "CONFIRMNEWGAME_PAGE")) {
        memory = Mem_Alloc_00580ED0(sizeof(ConfirmNewGamePage));
        return memory ? (neo_Page*)ConfirmNewGamePage_Ctor_00550540((ConfirmNewGamePage*)memory) : nullptr;
    }
    return page;
}

// True for the "Cancel" link of a page that also has an "Apply" item.
static bool IsCancelNextToApply(neo_Page* page, neo_Item* item)
{
    if (item->type != kItemTypeLink || !String_t_Equals_005FDA80(ItemName(item), "Cancel")) {
        return false;
    }
    String_t apply;
    String_t_String_t_005FDE50(&apply, "Apply");
    bool found = Page_FindItem_00564040(page, &apply) != nullptr;
    String_t_Dtor_005FDB40(&apply);
    return found;
}

// Moves a "Cancel" item sideways to make room for the length of "Apply" in the new language.
static void MoveCancelForLanguage(neo_Item* item, int32_t oldLanguage, int32_t newLanguage)
{
    if (newLanguage == kLanguageGerman && oldLanguage != kLanguageGerman) {
        item->x = (float)((double)item->x + 0.1f);
    } else if (oldLanguage == kLanguageGerman && newLanguage != kLanguageGerman) {
        item->x = (float)((double)item->x - 0.1f);
    } else if (newLanguage == kLanguageFrench && oldLanguage != kLanguageFrench) {
        item->x = (float)((double)item->x + 0.1f);
    } else if (oldLanguage == kLanguageFrench && newLanguage != kLanguageFrench) {
        item->x = (float)((double)item->x - 0.1f);
    } else if (newLanguage == kLanguageSpanish && oldLanguage != kLanguageSpanish) {
        item->x = (float)((double)item->x + 0.03f);
    } else if (oldLanguage == kLanguageSpanish && newLanguage != kLanguageSpanish) {
        item->x = (float)((double)item->x - 0.03f);
    } else if (newLanguage == kLanguageItalian && oldLanguage != kLanguageItalian) {
        item->x = (float)((double)item->x + 0.03);
    } else if (oldLanguage == kLanguageItalian && newLanguage != kLanguageItalian) {
        item->x = (float)((double)item->x - 0.03f);
    }
}

// Opens the page with this name, or goes back when it is the current page's parent.
// @fn 0x00562B00 void(ecx,s0,s1)
extern "C" void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode)
{
    String_t* wanted = (String_t*)name;
    if (String_t_Equals_005FDA80(wanted, "")) {
        return;
    }

    if (self->layoutLanguage != g_Settings_007604C8.language) {
        for (int32_t i = 0; i < MAX_PAGES; i++) {
            neo_Page* page = (neo_Page*)self->pages[i];
            if (!page) {
                continue;
            }
            for (int32_t j = 0; j < PAGE_ROWS * PAGE_COLUMNS; j++) {
                neo_Item* item = (neo_Item*)page->items[j];
                if (item && IsCancelNextToApply(page, item)) {
                    MoveCancelForLanguage(item, self->layoutLanguage, g_Settings_007604C8.language);
                }
            }
            // The original does this inside the loop, so only the first page is ever corrected.
            self->layoutLanguage = g_Settings_007604C8.language;
        }
    }

    if (self->currentPage && String_t_Equals_005FDA80(wanted, CurrentPage(self)->parentName)) {
        MenuManager_t_GoBack_005622E0(self);
        return;
    }

    if (String_t_Equals_005FDA80(wanted, "select episode1")) {
        String_t defaultPage;
        String_t_String_t_005FDE50(&defaultPage, "DefPageSel_0");
        MenuManager_t_OpenPageByName_00562B00(self, &defaultPage, 1);
        String_t_Dtor_005FDB40(&defaultPage);
        return;
    }

    int32_t index = 0;
    for (;; index++) {
        neo_Page* page = (neo_Page*)self->pages[index];
        if (!page) {
            return;
        }
        if (String_t_Equals_005FDA80(PageName(page), name->text)) {
            break;
        }
    }

    if (self->currentPage) {
        CurrentPage(self)->openMode = (uint8_t)openMode;
        CallThis<void>(VFUNC(self->currentPage, PAGE_SET_MANAGER), self->currentPage, self);
        CallThis<void>(VFUNC(self->currentPage, PAGE_SET_TARGET_PAGE), self->currentPage, index);
        if (CallThis<bool>(VFUNC(self->currentPage, PAGE_START_TRANSITION), self->currentPage, (int32_t)kLeaveTransition)) {
            return;  // the page opens its target itself when the transition is over
        }
    }
    MenuManager_t_OpenPage_00562290(self, index, kEnterTransition, (uint8_t)openMode);
    ClearKeyStates_004B0180();
}

static TexAnimator* NewTexAnimator()
{
    void* memory = Mem_Alloc_00580ED0(sizeof(TexAnimator));
    return memory ? (TexAnimator*)TexAnimator_Ctor_00554F30((TexAnimator*)memory) : nullptr;
}

static void SetUpNoiseLayer(void* layer, float fromY, uint32_t framesPerSecond, int32_t direction, bool enabled)
{
    TexAnimator* animator = (TexAnimator*)layer;
    TexAnimator_SetRangeX_00554F70(animator, 0.0f, 1.0f);
    TexAnimator_SetRangeY_0054FE80(animator, fromY, 1.0f);
    TexAnimator_SetFrameCount_00554F90(animator, 8);
    // The linker merged TexAnimator's "set frames per second" with this identical function.
    CEScriptManager_SetOnCreate_005DF1F0(animator, framesPerSecond);
    TexAnimator_SetDirection_00554FC0(animator, direction);
    TexAnimator_SetEnabled_00554FD0(animator, enabled);
}

// Creates the noise layers over the menu background, loads the menu file and resets the input.
// @fn 0x00563590 void(ecx)
extern "C" void MenuManager_t_Load_00563590(MenuManager_t* self)
{
    for (int32_t i = 0; i < MAX_PAGES; i++) {
        self->pages[i] = nullptr;
    }

    self->noiseLayer0 = NewTexAnimator();
    SetUpNoiseLayer(self->noiseLayer0, 0.8f, 20, 1, true);
    self->noiseLayer1 = NewTexAnimator();
    SetUpNoiseLayer(self->noiseLayer1, 0.95f, 24, 1, true);
    self->noiseLayer2 = NewTexAnimator();
    SetUpNoiseLayer(self->noiseLayer2, 0.0f, 30, 0, true);
    TexAnimator_SetTiling_00554FE0((TexAnimator*)self->noiseLayer2, 2, 2);
    self->noiseLayer3 = NewTexAnimator();
    SetUpNoiseLayer(self->noiseLayer3, 0.95f, 24, 1, false);

    // The header calls this field backgroundAnim, but it is the glitch that drives noise layer 3.
    void* memory = Mem_Alloc_00580ED0(sizeof(TvGlitch_t));
    TvGlitch_t* glitch = memory ? (TvGlitch_t*)TvGlitch_t_Ctor_0054FE50((TvGlitch_t*)memory) : nullptr;
    self->backgroundAnim = glitch;
    // Two more merged functions: "set animator" and "set the range of y".
    CObstacleProbe_t_SetPed_005180F0((CObstacleProbe_t*)glitch, self->noiseLayer3);
    TexAnimator_SetRangeY_0054FE80(self->backgroundAnim, 0.0f, 1.0f);
    TvGlitch_t_SetHeight_0054FEA0((TvGlitch_t*)self->backgroundAnim, 0.05f);
    TvGlitch_t_SetMaxOffTime_0054FEC0((TvGlitch_t*)self->backgroundAnim, 1.0f);
    TvGlitch_t_SetMaxOnTime_0054FEB0((TvGlitch_t*)self->backgroundAnim, 2.0f);
    TvGlitch_t_SetProbability_0054FED0((TvGlitch_t*)self->backgroundAnim, 50.0f);

    MenuManager_t_LoadStaticTextures_00561C00(self);
    SetMenuState_005476B0(-1);
    self->loaded = true;
    MenuManager_t_LoadMenuFile_00562F60(self);

    InputState_t_ClearSticks_0056F380(&g_InputState_0076BE7C);
    g_MouseDelta_0076BE64.y = 0.0f;
    g_MouseDelta_0076BE64.x = 0.0f;
    g_MouseButtons_0076BE6C = 0;

    if (g_LoadSave_007605F0.finished == 0) {
        CLoadSave_InitialisingGameScreenHandler_0042E7E8(&g_LoadSave_007605F0, 1);
    }
    MenuManager_t_CreateSceneSelectionPage_005626E0(self);
    MenuManager_t_ApplyOptions_005625B0(self, true);
}

// Selects the item under the mouse cursor.
static void SelectItemUnderMouse(neo_Page* self)
{
    Vec2 cursor = {g_InputState_0076BE7C.mouseX, g_InputState_0076BE7C.mouseY};
    CentredToScreen_0053E0D0(&cursor);

    for (uint32_t row = 0; row < PAGE_ROWS; row++) {
        for (uint32_t column = 0; column < PAGE_COLUMNS; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (!item || !Item_IsSelectable_0055C6C0(item)) {
                continue;
            }
            item = ItemAt(self, row, column);
            if (item->type == 0x13) {
                continue;
            }
            bool wholeRow = item->type == 0x9 || item->type == 0xB || item->type == 0x14 || item->type == 0xA;
            bool mouseOver = wholeRow ? Item_IsMouseOverRow_0055C210(item, &cursor) : Item_IsMouseOver_0055C2F0(item, &cursor);
            if (mouseOver) {
                self->selectedRow = row;
                self->selectedColumn = column;
                Page_SetSelection_005642C0(self, row, column);
            }
        }
    }
}

// Updates the items and moves the selection with the pad, the keys or the mouse; "back" leaves the page.
// @fn 0x00565E10 void(ecx)
extern "C" void Page_Update_00565E10(neo_Page* self)
{
    InfoPage_UpdateSelected_00564220(self);
    Page_UpdateUnselectedItems_00564260(self);

    if (Menu_Down_00548D60()) {
        Page_SelectNextRow_00563C40(self);
        Page_SetSelection_005642C0(self, self->selectedRow, self->selectedColumn);
    }
    if (Menu_Up_00548CE0()) {
        Page_SelectPreviousRow_00563CE0(self);
        Page_SetSelection_005642C0(self, self->selectedRow, self->selectedColumn);
    }
    if (Menu_Right_00548C30()) {
        Page_SelectNextColumn_00563E20(self);
        Page_SetSelection_005642C0(self, self->selectedRow, self->selectedColumn);
    }
    if (Menu_Left_00548B80()) {
        Page_SelectPreviousColumn_00563D80(self);
        Page_SetSelection_005642C0(self, self->selectedRow, self->selectedColumn);
    }

    bool nothingPressed = true;
    if (Pad_Pressed80_00547930()) {
        CallThis<void>(VFUNC(self, PAGE_ON_PRESSED_80), self);
        nothingPressed = false;
    }
    if (Pad_Pressed40_00547900()) {
        CallThis<void>(VFUNC(self, PAGE_ON_PRESSED_40), self);
    } else if (nothingPressed) {
        CallThis<void>(VFUNC(self, PAGE_ON_NOT_PRESSED), self);
    }

    if (Menu_Back_00548F30() && !Menu_Accept_00548DE0()) {
        for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
            void* item = self->items[i];
            if (item) {
                CallThis<void>(VFUNC(item, ITEM_RESTORE), item);
            }
        }
        MenuManager_t_ApplyOptions_005625B0(MenuManager_t_GetInstance_00562DF0(), true);
        if (String_t_Equals_005FDA80(PageName(self), "load difficulty")) {
            CommitDifficulty_005490F0();
        }
        MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());

        // Back to page 1 from anywhere but the start page: the menu may stay idle for another minute.
        if (MenuManager_t_GetInstance_00562DF0()->active
            && CurrentPage(MenuManager_t_GetInstance_00562DF0())->targetPage == 1
            && strcmp(Page_GetName_00426B91(CurrentPage(MenuManager_t_GetInstance_00562DF0()))->text, "start") != 0) {
            void* timer = g_GameApp_0079E700->platform;
            g_IdleTimeout_0075B754 = CallThis<uint32_t>(VFUNC(timer, TIMER_GET_TIME), timer) + 60000;
        }
    }

    if (g_InputEnabled_006B17C4 && (g_MouseButtons_0076BE6C & MOUSE_MOVED)) {
        SelectItemUnderMouse(self);
    }
}

static void SetItemSelectable(neo_Page* page, const char* itemName, bool selectable)
{
    String_t name;
    String_t_String_t_005FDE50(&name, itemName);
    Page_FindItem_00564040(page, &name)->selectable = selectable;
    String_t_Dtor_005FDB40(&name);
}

static void SelectItem(neo_Page* page, const char* itemName)
{
    String_t name;
    String_t_String_t_005FDE50(&name, itemName);
    Page_SelectItemByName_005647E0(page, &name);
    String_t_Dtor_005FDB40(&name);
}

// The main page: offers "play game", the scene selection, or both, as the profile's progress allows.
static void SetUpMainPage(neo_Page* self)
{
    SaveProfile_t* profile = g_SaveProfile_007604B0;
    int32_t lastLevel = profile->lastCompletedLevel;
    int32_t currentLevel = profile->currentLevel;
    int32_t nextLevel = profile->nextLevel;
    const char* levelName = g_LevelNames_006EBF90[lastLevel].text;

    // The game's last two levels.
    if (_stricmp(levelName, "A15_Cemetery") != 0 && _stricmp(levelName, "A18_Manor") != 0) {
        SetItemSelectable(self, "play game", true);
        SetItemSelectable(self, "scene select test", false);
        SelectItem(self, "play game");
        return;
    }

    LevelRecord_t* records = &AT(LevelRecord_t, g_SaveProfile_007604B0, 0x104);
    bool completed = records[lastLevel].completed;
    bool canPlay = currentLevel != kLevelNone || (nextLevel == lastLevel && !completed);
    SetItemSelectable(self, "play game", canPlay);
    SetItemSelectable(self, "scene select test", completed);
    SelectItem(self, completed ? "scene select test" : "play game");
}

// The load and save page: what can be chosen depends on the saves there are.
static void SetUpLoadSavePage(neo_Page* self)
{
    if (SaveSlots_t_AreAllSlotsEmpty_0056EC60((SaveSlots_t*)g_LoadSave_007605F0.slots)) {
        SetItemSelectable(self, "load game", false);
        SetItemSelectable(self, "delete game", false);
        SelectItem(self, "new game confirm");
    } else {
        SetItemSelectable(self, "load game", true);
        SetItemSelectable(self, "delete game", true);
    }

    neo_Page* previousPage = (neo_Page*)MenuManager_t_GetInstance_00562DF0()->previousPage;
    if (previousPage && String_t_Equals_005FDA80(PageParentName(previousPage), "loadsave")) {
        return;  // coming back from a page below this one: keep its selection
    }

    if (g_SaveProfile_007604B0->currentLevel != kLevelNewGame) {
        SetItemSelectable(self, "main", true);
        SelectItem(self, "main");
        return;
    }

    bool hasSave = SaveSlots_t_HasAnySave_0056EC40((SaveSlots_t*)g_LoadSave_007605F0.slots);
    String_t mainName;
    String_t_String_t_005FDE50(&mainName, "main");
    bool mainSelectable = SaveSlots_t_HasAnySave_0056EC40((SaveSlots_t*)g_LoadSave_007605F0.slots);
    Page_FindItem_00564040(self, &mainName)->selectable = mainSelectable;
    String_t_Dtor_005FDB40(&mainName);
    SelectItem(self, hasSave ? "main" : "new game confirm");
}

// Called when the page is entered: prepares the special pages, picks the item selected at first
// and starts the transition.
// @fn 0x005648F0 void(ecx,s0:b,s1)
extern "C" void Page_Activate_005648F0(neo_Page* self, bool restartBackground, int32_t transition)
{
    CallThis<void>(VFUNC(self, PAGE_BEFORE_ACTIVATE), self);
    Page_SelectDifficultyItem_00564820(self);

    String_t* name = PageName(self);
    if (String_t_Equals_005FDA80(name, "main")) {
        SetUpMainPage(self);
    } else if (String_t_Equals_005FDA80(name, "loadsave")) {
        SetUpLoadSavePage(self);
    }

    if (String_t_Equals_005FDA80(name, "save game") || String_t_Equals_005FDA80(name, "ingame save")
        || String_t_Equals_005FDA80(name, "ingame completed save")) {
        g_LoadSave_007605F0.operation = kOperationSavePages;
        g_LoadSave_007605F0.state = 2;
    } else if (String_t_Equals_005FDA80(name, "load game") || String_t_Equals_005FDA80(name, "delete game")) {
        g_LoadSave_007605F0.operation = kOperationLoadPages;
        g_LoadSave_007605F0.state = 2;
    }

    if (String_t_Equals_005FDA80(name, "new game saveslots")) {
        g_SaveProfile_007604B0->replaying = false;
    }
    if (String_t_Equals_005FDA80(name, "ingame completed cwos")) {
        SelectItem(self, "ingame completed fullsave");
    }
    if (String_t_Equals_005FDA80(name, "scene select test")) {
        SelectItem(self, "main");
    }
    if (String_t_Equals_005FDA80(name, "new game cwos")) {
        SelectItem(self, "new game saveslots");
    }
    g_0075F0F1 = String_t_Equals_005FDA80(name, "play saveslots") || String_t_Equals_005FDA80(name, "new game saveslots");

    BackgroundAnim_t* background = AT(BackgroundAnim_t*, self, 0x220);  // the header has it as an int
    if (background && restartBackground) {
        BackgroundAnim_t_Restart_00556320(background);
    }
    self->transition = transition;
}
