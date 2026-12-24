// The menu page parser, the scene selection page's update and the execution tutorial's main step.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BackgroundAnimManager_t.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/ExecutionPrompt_t.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/neo_Episode.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_SceneSelectionPage.h"

static const int32_t kNumActions = 54;
static const int32_t kNumKeyEvents = 10;
static const int32_t kPageRows = 25;
static const int32_t kPageColumns = 5;
static const uint32_t kScenesPerRow = 5;
static const int32_t kItemTypeCommand = 4;
static const int32_t kExecuteBank = 1;
static const uint32_t kNumTutorialButtons = 3;

enum ScanCode {
    kScanEscape = 0x01,
    kScanEnter = 0x1C,
    kScanNone = 0xFF,       // ends the list of key events
};

enum FrontEndSound {
    kSoundAccept = 2,
    kSoundCancel = 3,
};

// Virtual functions, by byte offset in the vtable.
enum {
    PAGE_SCROLL_RIGHT = 0x20,
    PAGE_SCROLL_LEFT = 0x24,
    PAGE_SCROLL_STOP = 0x28,
    ITEM_SET_SELECTED = 0x10,
    ITEM_GET_WIDTH = 0x20,
};

enum TutorialState {
    kTutorialIntro = 0,
    kTutorialGesture = 1,
    kTutorialSuccess = 2,
    kTutorialDone = 3,
    kTutorialPaused = 4,
};

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

// What the save profile keeps per level, from offset 0x104.
struct LevelRecord {
    bool completed;
    int32_t stars;
    uint8_t weapons[0x150];
};
MH2_SIZE(LevelRecord, 0x158);

// What the scene selection page keeps for each scene.
struct SceneRecord {
    String_t levelName;
    String_t textKey;
    String_t pictureName;
    String_t command;
};
MH2_SIZE(SceneRecord, 0x20);

// What the tutorial knows about one gesture.
struct TutorialGesture {
    int32_t executionSamples[11];   // number of the EXECUTION sound, by repetition (1 to 3; the rest is unused)
    char executionSound[0x20];
    char bloodSound[0x20];
    float bloodDelay;               // seconds after the success at which the blood appears
};
MH2_SIZE(TutorialGesture, 0x70);

extern "C" {
// Strings
void* String_t_String_t_005FDA60(String_t* self);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
bool String_t_EqualsN_005FDAC0(String_t* self, const char* other, int32_t count);
int32_t String_t_Compare_005FDB10(String_t* self, const char* other);
void* String_t_AssignString_005FDD40(String_t* self, String_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
void* Vec2Zero_00489160(void* self);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void VectorDestructorIterator_00414A10(void* array, uint32_t stride, int32_t count, void* destructor);

// Page files
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
void CIniFileHandler_ReadInt4_0053B500(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c, int32_t* d);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
void CIniFileHandler_ReadCStringFloat_0053B890(CIniFileHandler* self, char* text, float* value);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
void CIniFileHandler_ReadFloatPair3_0053B970(CIniFileHandler* self, float* first, float* second, float* third);
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);
void CIniFileHandler_ReadStringVec2String_0053C080(CIniFileHandler* self, String_t* first, Vec2* pair, String_t* second);
void CIniFileHandler_ReadStringVec2StringToken_0053C120(CIniFileHandler* self, String_t* string1, Vec2* pair,
                                                        String_t* string2, String_t* word);
void CIniFileHandler_ReadTwoStrings_0053C200(CIniFileHandler* self, String_t* a, String_t* b);
void CIniFileHandler_ReadStringTwoVec2_0053C2E0(CIniFileHandler* self, String_t* string, Vec2* a, Vec2* b);
void CIniFileHandler_ReadStringTwoVec2Float_0053C390(CIniFileHandler* self, String_t* string, Vec2* a, Vec2* b, float* value);
void CIniFileHandler_ReadStringVec2TwoStrings_0053C3E0(CIniFileHandler* self, String_t* string1, Vec2* pair,
                                                       String_t* string2, String_t* string3);
void CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(CIniFileHandler* self, String_t* string1, Vec2* pair1,
                                                       String_t* string2, Vec2* pair2);
void CIniFileHandler_ReadThreeStringVec2String_0053C590(CIniFileHandler* self, String_t* string1, Vec2* pair1,
                                                        String_t* string2, Vec2* pair2, String_t* string3, Vec2* pair3,
                                                        String_t* string4);
void CIniFileHandler_ReadFourStringVec2String_0053C630(CIniFileHandler* self, String_t* string1, Vec2* pair1,
                                                       String_t* string2, Vec2* pair2, String_t* string3, Vec2* pair3,
                                                       String_t* string4, Vec2* pair4, String_t* string5);
void CIniFileHandler_ReadKeyBindingLine_0053C690(CIniFileHandler* self, String_t* string1, Vec2* pair1, String_t* string2,
                                                 Vec2* pair2, String_t* string3, String_t* string4, Vec2* pair3, Vec2* pair4);
// @abi 0x0053C890 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
void CIniFileHandler_ReadLongItemLine_0053C890(CIniFileHandler* self, String_t* name, Vec2* position, String_t* textKey,
                                               Vec2* barPosition, Vec2* sampleBoxPosition, Vec2* sampleBoxSize,
                                               Vec2* secondBoxPosition, Vec2* secondBoxSize, String_t* nextPageName);
void CIniFileHandler_ReadStringAndTriple_0053CC40(CIniFileHandler* self, String_t* string, float* first, float* second,
                                                  float* third);

// Text style defaults
void TextStyle_t_SetTextScale_0055BD40(Vec2* scale);
void TextStyle_t_SetTextFont_0055BD60(int32_t font);
// @abi 0x0055BDC0 eax(s0)
int32_t TextStyle_t_ParseVerticalAlign_0055BDC0(const String_t* word);
// @abi 0x0055BE20 eax(s0)
int32_t TextStyle_t_ParseHorizontalAlign_0055BE20(const String_t* word);
// @abi 0x0055BE80 eax(s0)
int32_t TextStyle_t_ParseTextEffect_0055BE80(const String_t* word);
void TextStyle_t_SetHorizontalAlign_0055BF60(int32_t align);
void TextStyle_t_SetVerticalAlign_0055BF90(int32_t align);
void TextStyle_t_SetTextEffect_0055BFB0(int32_t effect);
void TextStyle_t_SetIntraParagraphHeight_0055BFE0(float height);
void TextStyle_t_SetExtraParagraphHeight_0055C010(float height);
void TextStyle_t_SetTextColourRGBA_00561910(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);

// Items
BackgroundAnimManager_t* BackgroundAnimManager_t_GetInstance_00556630();
BackgroundAnim_t* BackgroundAnimManager_t_Find_005563A0(BackgroundAnimManager_t* self, const String_t* name);
int32_t Item_ParsePictureAlign_0055C500(String_t* word);
neo_Item* Item_Create_0055C4A0(const String_t* name, const String_t* textKey, const Vec2* position);
neo_FlexText* FlexText_Create_00558710(const String_t* name, const Vec2* position, const Vec2* boxSize, const Vec2* scale);
neo_AutoSave* AutoSave_Create_00559330(const String_t* name, const Vec2* position, const String_t* nextPage, const String_t* failPage);
neo_GoalFlexText* GoalFlexText_Create_00559410(const Vec2* position, const Vec2* boxSize, const Vec2* scale);
neo_Picture* Picture_Create_0055CA50(const String_t* name, const Vec2* position, const Vec2* size);
// @abi 0x0055D2D0 eax(s0,s1,s2,s3)
neo_KeyBinding* KeyBinding_Create_0055D2D0(const String_t* name, const Vec2* position, String_t* actionName, const Vec2* scale);
neo_Slider* Slider_Create_0055DFF0(const String_t* name, const String_t* textKey, const Vec2* position, const Vec2* barPosition,
                                   float maximum, float step, float value);
neo_Text* Text_Create_0055EFF0(const String_t* name, const Vec2* position, const Vec2* scale);
// @abi 0x0055F080 eax(s0,s1,s2,s3)
neo_SlotInfo* SlotInfo_Create_0055F080(const String_t* name, const Vec2* position, const Vec2* scale, float a4);
neo_Command* Command_Create_0055F120(const String_t* name, const Vec2* position, const String_t* textKey,
                                     const String_t* targetPageName);
neo_SaveAndRun* SaveAndRun_Create_0055F770(const String_t* name, const Vec2* position, String_t* word, const String_t* string84);
neo_Save* Save_Create_0055F850(const String_t* name, const Vec2* position, String_t* word, const String_t* string84);
neo_LoadGame* LoadGame_Create_0055F940(const String_t* name, const Vec2* position, const Vec2* scale, String_t* word);
neo_DeleteGame* DeleteGame_Create_0055FA20(const String_t* name, const Vec2* position, const Vec2* scale, String_t* word);
neo_LinkToPage* LinkToPage_Create_0055FB20(const String_t* name, const String_t* textKey, const Vec2* position, bool openMode);
neo_StartLink* StartLink_Create_0055FC00(const String_t* name, const String_t* textKey, const Vec2* position, bool openMode);
neo_SliderBrightness* SliderBrightness_Create_0055FC70(const String_t* name, const String_t* textKey, const Vec2* position,
                                                       const Vec2* barPosition, const Vec2* sampleBoxPosition,
                                                       const Vec2* sampleBoxSize, const Vec2* secondBoxPosition,
                                                       const Vec2* secondBoxSize, const String_t* nextPageName,
                                                       float maximum, float step, float value);
neo_Switch* Switch_Create_0055FD80(const String_t* name, const String_t* textKey, const Vec2* position, int32_t choiceCount,
                                   const Vec2* choicePositions, const String_t* choiceTextKeys, int32_t selected);
neo_ControllerSetup* ControllerSetup_Create_0055FE00(const String_t* name, const String_t* textKey, const Vec2* position,
                                                     const Vec2* choiceOffset, const String_t* onTextKey,
                                                     const String_t* offTextKey, const Vec2* picturePosition,
                                                     const Vec2* pictureSize);
neo_MenuKeyboard* MenuKeyboard_Create_0055FFA0(const String_t* textKey, const String_t* nextPageName);
// @abi 0x00560F20 eax(s0,s1,s2,s3)
void* SingleListBox_Create_00560F20(const String_t* name, const Vec2* position, String_t* word, const Vec2* scale);
neo_LevelNameFlexText* LevelNameFlexText_Create_005611B0(const Vec2* position, const Vec2* boxSize, const Vec2* scale);
void Sub_006368B0();    // destroys g_LastCommandName

// Scene selection
word_t LayeredPage_IsIdle_00551840(LayeredPage* self);
void LayeredPage_UpdateEffects_00551BC0(LayeredPage* self);
int32_t Pad_Pressed40_00547900();
int32_t Pad_Pressed80_00547930();
// @abi 0x00548B80 eax()
int32_t Menu_Left_00548B80();
// @abi 0x00548C30 eax()
int32_t Menu_Right_00548C30();
int32_t Menu_Up_00548CE0();
int32_t Menu_Down_00548D60();
int32_t Menu_Accept_00548DE0();
int32_t Menu_Back_00548F30();
void CentredToScreen_0053E0D0(Vec2* point);
float GetFontHeight_0053EC60(int32_t font, float scale);
// @abi 0x004CFA50 eax(s0)
int32_t FindLevelIndexByName_004CFA50(const char* name);
bool IsLevelUnlocked_0056A4C0(int32_t level);
uint8_t ReturnFalse_005D13C0();
void Episode_SetStarCount_005666D0(neo_Episode* self, int32_t stars);
uint32_t SceneSelectionPage_GetRowEnd_00566650(neo_SceneSelectionPage* self);
void SceneSelectionPage_SelectNextScene_005668F0(neo_SceneSelectionPage* self);
void SceneSelectionPage_SelectPreviousScene_00566960(neo_SceneSelectionPage* self);
void SceneSelectionPage_SetSelectedItem_005669F0(neo_SceneSelectionPage* self, neo_Item* item);
void SceneSelectionPage_SelectNextRowOfScenes_005671B0(neo_SceneSelectionPage* self);
void SceneSelectionPage_SelectPreviousRowOfScenes_00567260(neo_SceneSelectionPage* self);
void Command_Dispatch_00560050(neo_Item* item, String_t* command);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);

// Execution tutorial
word_t ExecutionTutorial_t_RestoreTextState_005946E0(ExecutionTutorial_t* self);
void ExecutionTutorial_t_NextGesture_005947A0(ExecutionTutorial_t* self, bool advance);
const char* ExecutionTutorial_t_GetGestureTextKey_00594860(int32_t gesture);
void ExecutionTutorial_t_CheckPause_005948F0(ExecutionTutorial_t* self);
void ExecutionTutorial_t_DrawText_00594950(ExecutionTutorial_t* self, const char* key, float x, float y, bool highlighted);
void ExecutionTutorial_t_DrawBackground_00594B40();
// @abi 0x00594C20 void(ecx,s0)
void ExecutionTutorial_t_PlaySound_00594C20(ExecutionTutorial_t* self, const char* name);
void ExecutionTutorial_t_PlayVoice_00594C90(ExecutionTutorial_t* self, const char* name);
void ExecutionTutorial_t_PlayBloodSuccess_00594ED0(ExecutionTutorial_t* self);
void ExecutionTutorial_t_PlayFalls_00595000(ExecutionTutorial_t* self);
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
HudManager_t* HudManager_t_GetInstance_0041CD6C();
bool HudManager_t_HideExecutionButton_0055A210(HudManager_t* self, uint32_t box);
bool HudManager_t_ResetExecutionButtons_0055A220(HudManager_t* self);
bool HudManager_t_SetExecutionButtonState_0055A230(HudManager_t* self, int32_t index, int32_t state);
void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self);
void StartNewGame_00548540();
void QuitToFrontend_00548520();
void StopStreamEvent_004CE0F0();
void StopAllOneShotEvents_00402200();
bool cSampleManager_IsSampleBankLoaded_00401F20(uint8_t bank);
void cSampleManager_FreeBankInfo_007D5F60(cSampleManager* self, uint8_t bank);
void cSampleManager_UnloadBank_007D6820(cSampleManager* self, int32_t bank);
void cDMAudio_Service_004C5960(cDMAudio* self);
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
uint32_t Clock_t_GetElapsedMs_004B1840();
int32_t GetKeyState_004B0110(int32_t scanCode);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);

extern String_t g_LastCommandName_0075F6F8;         // name of the last COMMAND item parsed
extern uint32_t g_LastCommandNameInit_0075F700;     // bit 0: constructed
extern int32_t g_Language_007605DC;
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_MouseButtons_0076BE6C;
extern Vec2 g_MousePosition_0076BE90;
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];
extern int32_t g_ControlLayout_007605E0;
extern int32_t g_ActionKeys_0076E1C8[][kNumActions];    // scan code bound to each action, per layout
extern float g_FrameTime_006ECE68;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern LevelName g_LevelNames_006EBF90[];
extern cDMAudio g_DMAudio_00696ED8;
extern cSampleManager g_SampleManager_006FC2E0;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;

extern TutorialGesture g_TutorialGestures_006CEBF4[];
extern bool g_TutorialFallsPlayed_0076DF94;
extern bool g_TutorialBloodPlayed_0076DF95;

// Where the tutorial's texts go.
extern float g_TutorialGestureTextX_006CF060;
extern float g_TutorialGestureTextY_006CF064;
extern float g_TutorialPromptY2_006CF06C;
extern float g_TutorialPromptX_006CF070;
extern float g_TutorialPromptY1_006CF074;
extern float g_TutorialSuccessTime_006CF078;        // seconds the success text stays
extern float g_TutorialSuccessX_006CF07C;
extern float g_TutorialSuccessY_006CF080;
extern float g_TutorialIntroY2_006CF084;
extern float g_TutorialIntroX_006CF088;
extern float g_TutorialIntroY1_006CF08C;
}

// The headers show the engine's string objects as a bare char*.
static inline String_t* AsString(char** field) { return (String_t*)field; }

static inline LevelRecord& GetLevelRecord(int32_t level)
{
    return (&AT(LevelRecord, g_SaveProfile_007604B0, 0x104))[level];
}

// ---- Page parser --------------------------------------------------------------------------------

// The languages in which "Cancel" is moved to the right, away from "Apply", and by how much.
static double CancelOffset(int32_t language)
{
    switch (language) {
    case 1:
    case 2:
        return (double)0.1f;
    case 3:
    case 4:
        return (double)0.05f;
    default:
        return 0.0;
    }
}

// Handles one keyword of a page file: a setting of the page, a default text style or an item.
// Returns the item made, or null.
// @fn 0x00564E80 eax(ecx,s0,s1)
extern "C" neo_Item* Page_ParseItem_00564E80(neo_Page* self, String_t* keyword, CIniFileHandler* ini)
{
    // Most lines start with the item's name; the switches, the slider and the controller setup
    // read theirs into string2 instead.
    String_t string1;
    String_t string2;
    String_t string3;
    String_t onTextKey;
    String_t offTextKey;
    String_t nextPageName;
    String_t unusedString;
    String_t_String_t_005FDA60(&string1);
    String_t_String_t_005FDA60(&string2);
    String_t_String_t_005FDA60(&string3);
    String_t_String_t_005FDA60(&onTextKey);
    String_t_String_t_005FDA60(&offTextKey);
    String_t_String_t_005FDA60(&nextPageName);
    String_t_String_t_005FDA60(&unusedString);

    void* item = nullptr;
    Vec2 position = {0.0f, 0.0f};
    Vec2 size = {0.0f, 0.0f};
    Vec2 firstBoxPosition = {0.0f, 0.0f};
    Vec2 firstBoxSize = {0.0f, 0.0f};
    Vec2 secondBoxPosition = {0.0f, 0.0f};
    Vec2 secondBoxSize = {0.0f, 0.0f};

    if (!(g_LastCommandNameInit_0075F700 & 1)) {
        g_LastCommandNameInit_0075F700 |= 1;
        String_t_String_t_005FDA60(&g_LastCommandName_0075F6F8);
        atexit(Sub_006368B0);
    }

    auto is = [keyword](const char* word) { return String_t_Equals_005FDA80(keyword, word); };

    if (is("PAGENAME")) {
        CIniFileHandler_ReadQuotedString_0053BF40(ini, AsString(&self->name));
    } else if (is("DEFAULT_TEXT_SCALE")) {
        CIniFileHandler_ReadFloat2_0053B4C0(ini, &position.x, &position.y);
        TextStyle_t_SetTextScale_0055BD40(&position);
    } else if (is("DEFAULT_TEXT_FONT")) {
        int32_t font;
        CIniFileHandler_ReadInt_0053B6D0(ini, &font);
        TextStyle_t_SetTextFont_0055BD60(font);
    } else if (is("DEFAULT_COLOR")) {
        int32_t red, green, blue, alpha;
        CIniFileHandler_ReadInt4_0053B500(ini, &red, &green, &blue, &alpha);
        TextStyle_t_SetTextColourRGBA_00561910((uint8_t)red, (uint8_t)green, (uint8_t)blue, (uint8_t)alpha);
    } else if (is("DEFAULT_HALIGN")) {
        String_t word;
        String_t_String_t_005FDA60(&word);
        CIniFileHandler_ReadString_0053B8F0(ini, &word);
        TextStyle_t_SetHorizontalAlign_0055BF60(TextStyle_t_ParseHorizontalAlign_0055BE20(&word));
        String_t_Dtor_005FDB40(&word);
    } else if (is("DEFAULT_VALIGN")) {
        String_t word;
        String_t_String_t_005FDA60(&word);
        CIniFileHandler_ReadString_0053B8F0(ini, &word);
        TextStyle_t_SetVerticalAlign_0055BF90(TextStyle_t_ParseVerticalAlign_0055BDC0(&word));
        String_t_Dtor_005FDB40(&word);
    } else if (is("DEFAULT_TEXT_EFFECT")) {
        String_t word;
        String_t_String_t_005FDA60(&word);
        CIniFileHandler_ReadString_0053B8F0(ini, &word);
        TextStyle_t_SetTextEffect_0055BFB0(TextStyle_t_ParseTextEffect_0055BE80(&word));
        String_t_Dtor_005FDB40(&word);
    } else if (is("DEFAULT_INTRA_PARAGRAPH_HEIGHT")) {
        float height;
        CIniFileHandler_ReadFloat_0053B260(ini, &height);
        TextStyle_t_SetIntraParagraphHeight_0055BFE0(height);
    } else if (is("DEFAULT_EXTER_PARAGRAPH_HEIGHT")) {
        float height;
        CIniFileHandler_ReadFloat_0053B260(ini, &height);
        TextStyle_t_SetExtraParagraphHeight_0055C010(height);
    } else if (is("BUTTONINFO")) {
        String_t* hint = &((String_t*)self->buttonHints)[self->buttonHintCount];
        self->buttonHintCount++;
        CIniFileHandler_ReadQuotedString_0053BF40(ini, hint);
    } else if (is("BACKGROUND")) {
        CIniFileHandler_ReadStringTwoVec2_0053C2E0(ini, AsString(&self->backgroundTextureName),
                                                   (Vec2*)&self->backgroundX, (Vec2*)&self->backgroundWidth);
    } else if (is("BKGANIM")) {
        CIniFileHandler_ReadStringTwoVec2_0053C2E0(ini, &string1, (Vec2*)&self->backgroundX, (Vec2*)&self->backgroundWidth);
        AT(BackgroundAnim_t*, self, 0x220) =
            BackgroundAnimManager_t_Find_005563A0(BackgroundAnimManager_t_GetInstance_00556630(), &string1);
    } else if (is("PARENT")) {
        CIniFileHandler_ReadQuotedString_0053BF40(ini, AsString(&self->parentName));
    } else if (is("BK_TRANSITION")) {
        CIniFileHandler_ReadString_0053B8F0(ini, &string1);
        AT(bool, self, 0x15) = !String_t_Equals_005FDA80(&string1, "BACKGRDHOLD");  // open mode used by GoBack
    } else if (is("ITEM")) {
        CIniFileHandler_ReadStringVec2String_0053C080(ini, &string1, &position, &string2);
        item = Item_Create_0055C4A0(&string1, &string2, &position);
    } else if (is("CENTERITEMS")) {
        char text[256];
        CIniFileHandler_ReadCStringFloat_0053B890(ini, text, &self->itemAlignX);
        String_t word;
        String_t_String_t_005FDE50(&word, text);
        self->itemAlign = Item_ParsePictureAlign_0055C500(&word);
        String_t_Dtor_005FDB40(&word);
    } else if (is("LINKTOPAGE")) {
        String_t textKey;
        String_t_String_t_005FDA60(&textKey);
        CIniFileHandler_ReadStringVec2StringToken_0053C120(ini, &string1, &position, &textKey, &string3);
        if (String_t_Equals_005FDA80(&textKey, "DEV SELECTION")) {
            item = nullptr;     // the developers' page is not offered
        } else {
            bool openMode = !String_t_Equals_005FDA80(&string3, "BACKGRDHOLD");
            item = LinkToPage_Create_0055FB20(&string1, &textKey, &position, openMode);
        }
        String_t_Dtor_005FDB40(&textKey);
    } else if (is("STARTLINK")) {
        String_t textKey;
        String_t_String_t_005FDA60(&textKey);
        CIniFileHandler_ReadStringVec2StringToken_0053C120(ini, &string1, &position, &textKey, &string3);
        bool openMode = !String_t_Equals_005FDA80(&string3, "BACKGRDHOLD");
        item = StartLink_Create_0055FC00(&string1, &textKey, &position, openMode);
        String_t_Dtor_005FDB40(&textKey);
    } else if (is("COMMAND")) {
        CIniFileHandler_ReadStringVec2TwoStrings_0053C3E0(ini, &string1, &position, &string2, &string3);
        double offset = CancelOffset(g_Language_007605DC);
        if (offset != 0.0 && String_t_Equals_005FDA80(&g_LastCommandName_0075F6F8, "Apply") &&
            String_t_Equals_005FDA80(&string1, "Cancel")) {
            position.x = (float)(position.x + offset);
        }
        String_t_AssignString_005FDD40(&g_LastCommandName_0075F6F8, &string1);
        item = Command_Create_0055F120(&string1, &position, &string2, &string3);
    } else if (is("KEYBINDING")) {
        CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(ini, &string1, &size, &string2, &firstBoxPosition);
        item = KeyBinding_Create_0055D2D0(&string1, &size, &string2, &firstBoxPosition);
    } else if (is("SINGLELISTBOX")) {
        CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(ini, &string1, &size, &string2, &firstBoxPosition);
        item = SingleListBox_Create_00560F20(&string1, &size, &string2, &firstBoxPosition);
    } else if (is("SAVEANDRUN")) {
        CIniFileHandler_ReadStringVec2TwoStrings_0053C3E0(ini, &string1, &position, &string2, &string3);
        item = SaveAndRun_Create_0055F770(&string1, &position, &string2, &string3);
    } else if (is("SAVE")) {
        CIniFileHandler_ReadStringVec2TwoStrings_0053C3E0(ini, &string1, &position, &string2, &string3);
        item = Save_Create_0055F850(&string1, &position, &string2, &string3);
    } else if (is("AUTOSAVE")) {
        CIniFileHandler_ReadStringVec2TwoStrings_0053C3E0(ini, &string1, &position, &string2, &string3);
        item = AutoSave_Create_00559330(&string1, &position, &string2, &string3);
    } else if (is("SWITCH")) {
        String_t choices[2];
        Vec2 choicePositions[2];
        VectorConstructorIterator_004149D0(choices, sizeof(String_t), 2, (void*)String_t_String_t_005FDA60);
        VectorConstructorIterator_004149D0(choicePositions, sizeof(Vec2), 2, (void*)Vec2Zero_00489160);
        CIniFileHandler_ReadThreeStringVec2String_0053C590(ini, &string2, &position, &string3, &choicePositions[0], &choices[0],
                                                           &choicePositions[1], &choices[1]);
        item = Switch_Create_0055FD80(&string2, &string3, &position, 2, choicePositions, choices, 0);
        VectorDestructorIterator_00414A10(choices, sizeof(String_t), 2, (void*)String_t_Dtor_005FDB40);
    } else if (is("SWITCH3")) {
        String_t choices[3];
        Vec2 choicePositions[3];
        VectorConstructorIterator_004149D0(choices, sizeof(String_t), 3, (void*)String_t_String_t_005FDA60);
        VectorConstructorIterator_004149D0(choicePositions, sizeof(Vec2), 3, (void*)Vec2Zero_00489160);
        CIniFileHandler_ReadFourStringVec2String_0053C630(ini, &string2, &position, &string3, &choicePositions[0], &choices[0],
                                                          &choicePositions[1], &choices[1], &choicePositions[2], &choices[2]);
        item = Switch_Create_0055FD80(&string2, &string3, &position, 3, choicePositions, choices, 0);
        VectorDestructorIterator_00414A10(choices, sizeof(String_t), 3, (void*)String_t_Dtor_005FDB40);
    } else if (is("SLIDER")) {
        CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(ini, &string2, &position, &string3, &size);
        item = Slider_Create_0055DFF0(&string2, &string3, &position, &size, 1.0f, 0.1f, 0.5f);
    } else if (is("SLIDER_BRIGHT")) {
        CIniFileHandler_ReadLongItemLine_0053C890(ini, &string1, &position, &string2, &size, &firstBoxPosition, &firstBoxSize,
                                                  &secondBoxPosition, &secondBoxSize, &nextPageName);
        item = SliderBrightness_Create_0055FC70(&string1, &string2, &position, &size, &firstBoxPosition, &firstBoxSize,
                                                &secondBoxPosition, &secondBoxSize, &nextPageName, 1.0f, 0.1f, 0.5f);
    } else if (is("TEXT")) {
        CIniFileHandler_ReadStringTwoVec2_0053C2E0(ini, &string1, &position, &size);
        item = Text_Create_0055EFF0(&string1, &position, &size);
    } else if (is("PIC")) {
        CIniFileHandler_ReadStringTwoVec2_0053C2E0(ini, &string1, &position, &size);
        String_t_Compare_005FDB10(&string1, "MH2_controller");  // the original ignores the result
        item = Picture_Create_0055CA50(&string1, &position, &size);
    } else if (is("SLOTINFO")) {
        float value = 0.1f;
        CIniFileHandler_ReadStringTwoVec2Float_0053C390(ini, &string1, &position, &size, &value);
        item = SlotInfo_Create_0055F080(&string1, &position, &size, value);
    } else if (is("LOADGAME")) {
        CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(ini, &string1, &position, &string2, &size);
        item = LoadGame_Create_0055F940(&string1, &position, &size, &string2);
    } else if (is("DELETEGAME")) {
        CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(ini, &string1, &position, &string2, &size);
        item = DeleteGame_Create_0055FA20(&string1, &position, &size, &string2);
    } else if (is("CONTROLLERSETUP")) {
        Vec2* picturePosition = &firstBoxPosition;
        Vec2* pictureSize = &firstBoxSize;
        CIniFileHandler_ReadKeyBindingLine_0053C690(ini, &string2, &position, &string3, &size, &onTextKey, &offTextKey,
                                                    picturePosition, pictureSize);
        item = ControllerSetup_Create_0055FE00(&string2, &string3, &position, &size, &onTextKey, &offTextKey,
                                               picturePosition, pictureSize);
    } else if (is("GOALFLEXTEXT")) {
        Vec2 textPosition = {0.0f, 0.0f};
        Vec2 boxSize = {0.0f, 0.0f};
        Vec2 scale = {0.0f, 0.0f};
        CIniFileHandler_ReadFloatPair3_0053B970(ini, &textPosition.x, &boxSize.x, &scale.x);
        item = GoalFlexText_Create_00559410(&textPosition, &boxSize, &scale);
    } else if (is("LEVELNAMEFLEXTEXT")) {
        Vec2 textPosition = {0.0f, 0.0f};
        Vec2 boxSize = {0.0f, 0.0f};
        Vec2 scale = {0.0f, 0.0f};
        CIniFileHandler_ReadFloatPair3_0053B970(ini, &textPosition.x, &boxSize.x, &scale.x);
        item = LevelNameFlexText_Create_005611B0(&textPosition, &boxSize, &scale);
    } else if (is("FLEXTEXT")) {
        Vec2 textPosition = {0.0f, 0.0f};
        Vec2 boxSize = {0.0f, 0.0f};
        Vec2 scale = {0.0f, 0.0f};
        String_t name;
        String_t_String_t_005FDA60(&name);
        CIniFileHandler_ReadStringAndTriple_0053CC40(ini, &name, &textPosition.x, &boxSize.x, &scale.x);
        item = FlexText_Create_00558710(&name, &textPosition, &boxSize, &scale);
        String_t_Dtor_005FDB40(&name);
    } else if (is("KEYBOARD")) {
        String_t textKey;
        String_t keyboardNextPage;
        String_t_String_t_005FDA60(&textKey);
        String_t_String_t_005FDA60(&keyboardNextPage);
        CIniFileHandler_ReadTwoStrings_0053C200(ini, &textKey, &keyboardNextPage);
        item = MenuKeyboard_Create_0055FFA0(&textKey, &keyboardNextPage);
        String_t_Dtor_005FDB40(&keyboardNextPage);
        String_t_Dtor_005FDB40(&textKey);
    }

    String_t_Dtor_005FDB40(&unusedString);
    String_t_Dtor_005FDB40(&nextPageName);
    String_t_Dtor_005FDB40(&offTextKey);
    String_t_Dtor_005FDB40(&onTextKey);
    String_t_Dtor_005FDB40(&string3);
    String_t_Dtor_005FDB40(&string2);
    String_t_Dtor_005FDB40(&string1);
    return (neo_Item*)item;
}

// ---- Scene selection page -----------------------------------------------------------------------

static inline SceneRecord* Scenes(neo_SceneSelectionPage* self) { return (SceneRecord*)self->sceneStrings; }

static inline uint32_t RowStart(uint32_t scene) { return scene / kScenesPerRow * kScenesPerRow; }

// Is the point on the item's text? `slot` is read again after the width call, as in the original.
static bool IsPointOnItem(void* const* slot, const Vec2& point)
{
    neo_Item* item = (neo_Item*)*slot;
    float x = item->x;
    float width = CallThis<float>(VFUNC(item, ITEM_GET_WIDTH), item, (int32_t)0);
    item = (neo_Item*)*slot;
    float y = item->y;
    float height = GetFontHeight_0053EC60(item->font, 1.0f);
    return x < point.x && (double)x + width > point.x && y < point.y && (double)y + height > point.y;
}

// The default page selection offers every scene, unlocked or not.
static bool IsDefaultPageSelection(neo_SceneSelectionPage* self)
{
    return String_t_EqualsN_005FDAC0(AsString(&self->name), "DefPageSel_", 10);
}

// Selects what a click hit: a scene of the visible row or one of the page's commands.
static void HandleClick(neo_SceneSelectionPage* self, const Vec2& cursor)
{
    for (uint32_t i = 0; i < kScenesPerRow; i++) {
        if (IsPointOnItem(&self->levelNameItems[i], cursor)) {
            self->selectedScene = i + RowStart(self->selectedScene);
            self->selectionChanged = true;
            SceneSelectionPage_SetSelectedItem_005669F0(self, nullptr);
        }
    }
    // The original leaves out the last row and the last column.
    for (int32_t row = 0; row < kPageRows - 1; row++) {
        for (int32_t column = 0; column < kPageColumns - 1; column++) {
            void** slot = &self->items[row * kPageColumns + column];
            neo_Item* item = (neo_Item*)*slot;
            if (item != nullptr && item->type == kItemTypeCommand && IsPointOnItem(slot, cursor)) {
                SceneSelectionPage_SetSelectedItem_005669F0(self, (neo_Item*)*slot);
            }
        }
    }
}

// Fills the five visible episode items with the names and stars of the current row.
static void UpdateEpisodeItems(neo_SceneSelectionPage* self)
{
    for (uint32_t i = 0; i < kScenesPerRow; i++) {
        int32_t level = FindLevelIndexByName_004CFA50(Scenes(self)[i + RowStart(self->selectedScene)].textKey.text);
        int32_t stars = GetLevelRecord(level).stars;
        neo_Episode* episode = (neo_Episode*)self->levelNameItems[i];
        CallThis<void>(VFUNC(episode, ITEM_SET_SELECTED), episode, (int32_t)0);
        Episode_SetStarCount_005666D0(episode, stars);
        bool locked = !IsLevelUnlocked_0056A4C0(level) && !IsDefaultPageSelection(self);

        uint32_t scene = i + RowStart(self->selectedScene);
        String_t* textKey = AsString(&episode->textKey);
        if (scene >= SceneSelectionPage_GetRowEnd_00566650(self)) {
            CStrId_t_SetString_005FDD60(textKey, "");
        } else if (locked) {
            CStrId_t_SetString_005FDD60(textKey, "LVL_CLO");
        } else {
            String_t_AssignString_005FDD40(textKey, &Scenes(self)[scene].levelName);
        }
    }
}

// Shows the picture of the selected scene, or for a moment after a change the transition picture.
static void UpdateLevelPicture(neo_SceneSelectionPage* self)
{
    bool& showingTransition = AT(bool, self, 0x400);
    neo_Item* picture = (neo_Item*)self->levelPicture;
    if (self->transitionTimer <= 0.0f) {
        String_t_AssignString_005FDD40(AsString(&picture->pictureName), &Scenes(self)[self->selectedScene].pictureName);
        if (showingTransition) {
            ((neo_Item*)self->levelPicture)->texture = nullptr;
            showingTransition = false;
        }
    } else {
        String_t_AssignString_005FDD40(AsString(&picture->pictureName), AsString(&self->transitionName));
        float frameTime = g_FrameTime_006ECE68;
        if (!(frameTime > 0.0f)) {
            frameTime = 0.0001f;
        }
        self->transitionTimer = self->transitionTimer - frameTime;
        if (!showingTransition) {
            ((neo_Item*)self->levelPicture)->texture = nullptr;
            showingTransition = true;
        }
    }
}

// Moves the selection with keys, pad and mouse, refreshes the row of scenes and the picture, and
// starts the chosen scene or runs the chosen command.
// @fn 0x00567310 void(ecx)
extern "C" void SceneSelectionPage_Update_00567310(neo_SceneSelectionPage* self)
{
    if (!(uint8_t)LayeredPage_IsIdle_00551840(self)) {
        LayeredPage_UpdateEffects_00551BC0(self);
        return;
    }

    if (Menu_Up_00548CE0()) {
        SceneSelectionPage_SelectPreviousScene_00566960(self);
    }
    if (Menu_Down_00548D60()) {
        SceneSelectionPage_SelectNextScene_005668F0(self);
    }
    if (Menu_Left_00548B80()) {
        SceneSelectionPage_SelectPreviousRowOfScenes_00567260(self);
    }
    if (Menu_Right_00548C30()) {
        SceneSelectionPage_SelectNextRowOfScenes_005671B0(self);
    }
    if (self->selectionChanged) {
        SceneSelectionPage_SetSelectedItem_005669F0(self, nullptr);
    }

    bool scrolling = false;
    if (Pad_Pressed80_00547930()) {
        CallThis<void>(VFUNC(self, PAGE_SCROLL_RIGHT), self);
        scrolling = true;
    }
    if (Pad_Pressed40_00547900()) {
        CallThis<void>(VFUNC(self, PAGE_SCROLL_LEFT), self);
    } else if (!scrolling) {
        CallThis<void>(VFUNC(self, PAGE_SCROLL_STOP), self);
    }

    if (self->selectionChanged) {
        self->transitionTimer = self->transitionTime;
    }

    Vec2 cursor = g_MousePosition_0076BE90;
    CentredToScreen_0053E0D0(&cursor);
    if (g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & 0x400)) {
        HandleClick(self, cursor);
    }

    UpdateEpisodeItems(self);
    if (self->selectedItem == nullptr) {
        neo_Item* episode = (neo_Item*)self->levelNameItems[self->selectedScene % kScenesPerRow];
        CallThis<void>(VFUNC(episode, ITEM_SET_SELECTED), episode, (int32_t)1);
        UpdateLevelPicture(self);
    }

    // While a command is selected the picture name is not set anew, so "_mono" is added every frame.
    int32_t level = FindLevelIndexByName_004CFA50(Scenes(self)[self->selectedScene].textKey.text);
    if (!IsLevelUnlocked_0056A4C0(level) && !IsDefaultPageSelection(self) && !ReturnFalse_005D13C0()) {
        String_t_AppendCString_005FE000(AsString(&((neo_Item*)self->levelPicture)->pictureName), "_mono");
    }

    if (Menu_Accept_00548DE0() || (g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & 1))) {
        neo_Item* command = (neo_Item*)self->selectedItem;
        if (command == nullptr) {
            if (IsLevelUnlocked_0056A4C0(level) || IsDefaultPageSelection(self) || ReturnFalse_005D13C0()) {
                Command_Dispatch_00560050(nullptr, &Scenes(self)[self->selectedScene].command);
            }
        } else if (String_t_Equals_005FDA80(AsString(&command->name), "Next")) {
            SceneSelectionPage_SelectNextRowOfScenes_005671B0(self);
        } else if (String_t_Equals_005FDA80(AsString(&command->name), "Previous")) {
            SceneSelectionPage_SelectPreviousRowOfScenes_00567260(self);
        } else if (String_t_Equals_005FDA80(AsString(&command->name), "Cancel")) {
            MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
        }
    }
    if (Menu_Back_00548F30()) {
        MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
    }
    LayeredPage_UpdateEffects_00551BC0(self);
}

// ---- Execution tutorial -------------------------------------------------------------------------

// Was this key pressed in this frame? Only the key's first event counts.
static bool WasKeyPressed(int32_t scanCode)
{
    if (g_InputEnabled_006B17C4 == 0) {
        return false;
    }
    for (int32_t i = 0; i < kNumKeyEvents; i++) {
        const KeyEvent_t& event = g_KeyEvents_0076BEA0[i];
        if (event.scanCode == scanCode) {
            return event.pressed != 0;
        }
        if (event.scanCode == kScanNone) {
            return false;
        }
    }
    return false;
}

// Is the key held that is bound to the first action?
static bool IsFirstActionKeyDown()
{
    return GetKeyState_004B0110(g_ActionKeys_0076E1C8[g_ControlLayout_007605E0][0]) != 0;
}

static float GetTimeInSeconds()
{
    return (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
}

// Part of the original at 0x004CA520.
static void UnloadExecuteBank(cSampleManager* samples)
{
    if (cSampleManager_IsSampleBankLoaded_00401F20(kExecuteBank)) {
        cSampleManager_FreeBankInfo_007D5F60(samples, kExecuteBank);
        cSampleManager_UnloadBank_007D6820(samples, kExecuteBank);
    }
}

// Ends the tutorial: clears the hud and the blood, marks the tutorial level as completed with five
// stars and goes on to the scene selection, a new game or the running level.
// Part of the original at 0x00594A10.
static void FinishTutorial(ExecutionTutorial_t* self)
{
    self->textStateSaved = false;
    for (uint32_t i = 0; i < kNumTutorialButtons; i++) {
        HudManager_t_HideExecutionButton_0055A210(HudManager_t_GetInstance_0041CD6C(), i);
    }
    HudManager_t_ResetExecutionButtons_0055A220(HudManager_t_GetInstance_0041CD6C());

    int32_t lastLevel = g_SaveProfile_007604B0->lastCompletedLevel;
    const char* levelName = g_LevelNames_006EBF90[lastLevel].text;
    if ((_stricmp(levelName, "A15_Cemetery") == 0 || _stricmp(levelName, "A18_Manor") == 0) &&
        GetLevelRecord(lastLevel).completed) {
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), true);
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "scene selection");
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &pageName, 1);
        String_t_Dtor_005FDB40(&pageName);
    }

    ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
    ExecutionTutorial_t_RestoreTextState_005946E0(self);
    if (self->newGameAfter) {
        StartNewGame_00548540();
        QuitToFrontend_00548520();
    }

    int32_t tutorialLevel = FindLevelIndexByName_004CFA50("Execution_Tutorial");
    GetLevelRecord(tutorialLevel).stars = 5;
    GetLevelRecord(tutorialLevel).completed = true;
    StopStreamEvent_004CE0F0();
    StopAllOneShotEvents_00402200();
    UnloadExecuteBank(&g_SampleManager_006FC2E0);
}

// Waits until the player has made the mouse gesture asked for, then goes to the success state.
// Gestures 7 to 9 are continuous: they have to be active for 31 frames in all.
// Part of the original at 0x00594D90.
static void ProcessGesture(ExecutionTutorial_t* self)
{
    MouseGesture_t* mouse = MouseGesture_t_GetInstance_00594420();
    bool done;
    if (mouse->gesture == 7 || mouse->gesture == 9 || mouse->gesture == 8) {
        uint32_t& framesHeld = AT(uint32_t, self, 0x24);
        if (AT(uint8_t, mouse, 0x6) != 0) {     // active in this frame
            framesHeld++;
        }
        done = framesHeld > 30;
        if (done) {
            framesHeld = 0;
        }
    } else {
        done = AT(uint8_t, mouse, 0x5) != 0;    // just matched
    }

    if (done) {
        MouseGesture_t_SetGesture_005941B0(mouse, 0);
        RandomIntInRange_0057DBB0(0, 9);    // the original ignores the result
        char soundName[256];
        _snprintf(soundName, sizeof(soundName), "EXECUTION%d",
                  g_TutorialGestures_006CEBF4[self->gesture].executionSamples[self->repeatCount]);
        ExecutionTutorial_t_PlaySound_00594C20(self, soundName);
        ExecutionTutorial_t_PlayVoice_00594C90(self, "VOICE");
        int32_t button = self->repeatCount - 1;
        self->state = kTutorialSuccess;
        HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), button, 3);
        self->startTime = GetTimeInSeconds();
    } else {
        const ExecutionPrompt_t* prompt = &AT(ExecutionPrompt_t, self, 0x10);
        ExecutionTutorial_t_DrawText_00594950(self, ExecutionTutorial_t_GetGestureTextKey_00594860(prompt->gesture),
                                              g_TutorialGestureTextX_006CF060, g_TutorialGestureTextY_006CF064, false);
    }
    if (self->state != kTutorialSuccess) {
        ExecutionTutorial_t_CheckPause_005948F0(self);
    }
}

// Runs one frame of the execution tutorial: its texts, its keys and the change of its states.
// @fn 0x00595040 void(ecx)
extern "C" void ExecutionTutorial_t_Process_00595040(ExecutionTutorial_t* self)
{
    ExecutionTutorial_t_DrawBackground_00594B40();
    cDMAudio_Service_004C5960(&g_DMAudio_00696ED8);
    float now = GetTimeInSeconds();
    float elapsed = now - self->startTime;

    switch (self->state) {
    case kTutorialIntro:
        g_TutorialBloodPlayed_0076DF95 = false;
        g_TutorialFallsPlayed_0076DF94 = false;
        ExecutionTutorial_t_DrawText_00594950(self, "ETSTRT1", g_TutorialIntroX_006CF088, g_TutorialIntroY1_006CF08C, false);
        ExecutionTutorial_t_DrawText_00594950(self, "ETSTRT2", g_TutorialIntroX_006CF088, g_TutorialIntroY2_006CF084, false);
        if (IsFirstActionKeyDown()) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
            ExecutionTutorial_t_NextGesture_005947A0(self, true);
            self->state = kTutorialGesture;
        } else if (WasKeyPressed(kScanEscape)) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundCancel, -1.0f);
            FinishTutorial(self);
        }
        break;

    case kTutorialGesture:
        g_TutorialBloodPlayed_0076DF95 = false;
        g_TutorialFallsPlayed_0076DF94 = false;
        ProcessGesture(self);
        break;

    case kTutorialSuccess:
        ExecutionTutorial_t_DrawText_00594950(self, "ET_SUCC", g_TutorialSuccessX_006CF07C, g_TutorialSuccessY_006CF080, true);
        if (!g_TutorialBloodPlayed_0076DF95 && elapsed > g_TutorialGestures_006CEBF4[self->gesture].bloodDelay) {
            g_TutorialBloodPlayed_0076DF95 = true;
            ExecutionTutorial_t_PlayBloodSuccess_00594ED0(self);
        }
        if (!g_TutorialFallsPlayed_0076DF94 && elapsed > 0.5f) {
            g_TutorialFallsPlayed_0076DF94 = true;
            ExecutionTutorial_t_PlayFalls_00595000(self);
        }
        if (elapsed > g_TutorialSuccessTime_006CF078) {
            if ((uint32_t)self->gesture >= 9 && (uint32_t)self->repeatCount > 2) {
                self->state = kTutorialDone;
            } else {
                self->state = kTutorialGesture;
                ExecutionTutorial_t_NextGesture_005947A0(self, true);
            }
        }
        break;

    case kTutorialPaused:
        ExecutionTutorial_t_DrawText_00594950(self, "CONTC", g_TutorialPromptX_006CF070, g_TutorialPromptY1_006CF074, false);
        ExecutionTutorial_t_DrawText_00594950(self, "SKPTUT", g_TutorialPromptX_006CF070, g_TutorialPromptY2_006CF06C, false);
        if (WasKeyPressed(kScanEscape)) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundCancel, -1.0f);
            FinishTutorial(self);
        } else if (IsFirstActionKeyDown()) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
            self->state = kTutorialGesture;
            ExecutionTutorial_t_NextGesture_005947A0(self, false);
        }
        break;

    case kTutorialDone:
        ExecutionTutorial_t_DrawText_00594950(self, "ET_SUCC", g_TutorialSuccessX_006CF07C, g_TutorialSuccessY_006CF080, true);
        ExecutionTutorial_t_DrawText_00594950(self, "ETDONE1", g_TutorialPromptX_006CF070, g_TutorialPromptY1_006CF074, false);
        ExecutionTutorial_t_DrawText_00594950(self, "ENCONT", g_TutorialPromptX_006CF070, g_TutorialPromptY2_006CF06C, false);
        if (WasKeyPressed(kScanEnter)) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
            FinishTutorial(self);
        }
        break;
    }
}
