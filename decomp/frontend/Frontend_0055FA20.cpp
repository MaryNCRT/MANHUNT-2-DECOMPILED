// The front end, third part: a few menu items (delete game, start link, brightness slider,
// controller layout), the menu manager's frame and "back" step, what every page does to draw and
// select its items, the save games page, the scene selection page with its episodes, and one step
// of the execution tutorial.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/ExecutionPrompt_t.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/SaveSlot_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TvGlitch_t.h"
#include "mh2/classes/neo_Command.h"
#include "mh2/classes/neo_ControllerSetup.h"
#include "mh2/classes/neo_DeleteGame.h"
#include "mh2/classes/neo_Episode.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_Picture.h"
#include "mh2/classes/neo_SaveGamesPage.h"
#include "mh2/classes/neo_SceneSelectionPage.h"
#include "mh2/classes/neo_SliderBrightness.h"
#include "mh2/classes/neo_SlotInfo.h"
#include "mh2/classes/neo_StartLink.h"
#include "mh2/classes/neo_Switch.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

// Entry of the list of all levels; the name "-" ends it.
struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

// What the scene selection page keeps for each scene.
struct SceneRecord {
    String_t levelName;
    String_t textKey;
    String_t pictureName;
    String_t command;  // "load level(...)"
};
MH2_SIZE(SceneRecord, 0x20);

enum {
    kPageRows = 25,
    kPageColumns = 5,
    kSceneCount = 100,
    kLevelNameItemCount = 5,
    kStarCount = 5,
    kTutorialButtonCount = 3,

    // neo_Item type
    kItemTypeCommand = 4,
    kItemTypeSaveAndRun = 5,
    kItemTypeLoadGame = 6,
    kItemTypeSave = 7,
    kItemTypeControllerSetup = 0xB,
    kItemTypeDeleteGame = 0xF,

    kSoundAccept = 2,
    kSoundBack = 3,
    kMouseLeft = 1,
    kFrontendModePause = 2,
    kRenderState2 = 2,             // (?) set to 1 while the menu's noise is drawn
    kTransitionBack = 3,           // passed to OpenPage
    kLeaveTransition = 2,          // passed to the page's StartTransition
    kMessageScreen36 = 0x36,       // (?) shown when the save games page is skipped
    kSlotEmpty = 1,                // SaveSlot_t status
    kSlotCorrupt = -1,
};

// Byte offsets of the virtual functions used here.
enum {
    ITEM_DELETE = 0x00,
    ITEM_RENDER = 0x0C,
    ITEM_REFRESH = 0x18,

    PAGE_UPDATE = 0x04,
    PAGE_RENDER = 0x08,
    PAGE_SET_MANAGER = 0x0C,
    PAGE_SET_TARGET_PAGE = 0x10,
    PAGE_START_TRANSITION = 0x34,
    PAGE_ALIGN_ITEMS = 0x3C,
    PAGE_RENDER_BUTTON_INFO = 0x40,

    NOISE_UPDATE = 0x00,
};

extern "C" {
int32_t GetFrontendMode_004103A7();
uint32_t TextStyle_t_GetTextColour_0040FA36();
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
HudManager_t* HudManager_t_GetInstance_0041CD6C();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
String_t* Page_GetName_00426B91(neo_Page* self);
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
word_t ReturnZero_004E08D0();
void NullStub_004E1150();
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);
void CIniFileHandler_ReadStringVec2String_0053C080(CIniFileHandler* self, String_t* first, Vec2* pair, String_t* second);
void CIniFileHandler_ReadFourStrings_0053C240(CIniFileHandler* self, String_t* a, String_t* b, String_t* c, String_t* d);
void UnloadPictures3_0053DFD0();
bool Sub_0053EC40();
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
void DrawMouseCursor_00543240();
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
void PrintText_00544180(const wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font,
                        bool scaleForLanguage);
void PauseMenuAudio_00547670();
int32_t Pad_Pressed200_005479B0();
word_t SaveProfile_t_GetDifficulty_00547CC0();
int32_t Menu_Accept_00548DE0();
int32_t Menu_PadButton8_00548F00();
void MessageBox_Update_00549100();
word_t SetMessageScreen_00549490(word_t screen);
void TvGlitch_t_Update_0054FEE0(TvGlitch_t* self);
void* LayeredPage_Ctor_00553100(void* memory);
void JitterPosition_00553610(Vec2* position);
void* BackgroundAnim_t_GetCurrentFrame_00556550(BackgroundAnim_t* self);
bool HudManager_t_ShowExecutionButton_0055A200(HudManager_t* self, int32_t index, int32_t button);
bool HudManager_t_ResetExecutionButtons_0055A220(HudManager_t* self);
bool HudManager_t_SetExecutionButtonState_0055A230(HudManager_t* self, int32_t index, int32_t state);
void* Item_Ctor_0055C040(void* memory);
void Item_DrawPicture_0055C3E0(neo_Item* self, const Vec2* position);
neo_Item* Item_Create_0055C4A0(const String_t* name, const String_t* textKey, const Vec2* position);
uint8_t Item_IsSelectable_0055C6C0(neo_Item* self);
neo_Picture* Picture_Create_0055CA50(const String_t* name, const Vec2* position, const Vec2* size);
void SingleListBox_ResetSelection_0055D3E0();
void* Switch_Ctor_0055E2B0(neo_Switch* self);
void* SliderBrightness_Ctor_0055EB40(neo_SliderBrightness* self);
void Item_DrawText_0055ECF0(neo_Item* self, const Vec2* position);
void Switch_Render_00560C70(neo_Switch* self);
void MenuManager_t_UpdateColourRamp_00562150(MenuManager_t* self);
void MenuManager_t_OpenPage_00562290(MenuManager_t* self, int32_t pageIndex, int32_t transition, uint8_t openMode);
neo_Page* MenuManager_t_FindPage_005624B0(MenuManager_t* self, const String_t* name);
void MenuManager_t_ApplyOptions_005625B0(MenuManager_t* self, bool keepKeyBindings);
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
void* MenuManager_t_FindTexture_005626C0(const String_t* name);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_Load_00563590(MenuManager_t* self);
void Page_AddItemToColumn_00563BC0(neo_Page* self, neo_Item* item, int32_t column);
void Page_AddItemToRow_00563C00(neo_Page* self, neo_Item* item, int32_t row);
neo_Item* Page_FindItem_00564040(neo_Page* self, const String_t* name);
uint8_t Page_IsIngame_00564200(neo_Page* self);
void Page_SetSelection_005642C0(neo_Page* self, uint32_t row, uint32_t column);
void Page_AlignItem_005644C0(neo_Page* self, neo_Item* item);
uint8_t Page_IsPlayFromHub_00564690(String_t* name);
int32_t Page_ParseItem_00564E80(neo_Page* self, String_t* token, CIniFileHandler* file);
neo_Item* Page_AddParsedItem_00565D00(neo_Page* self, String_t* key, void* iniFile);
void Page_Update_00565E10(neo_Page* self);
bool SaveGamesPage_ParseAllowSkip_005664D0(String_t* text, int32_t* value);
uint32_t* Episode_DarkenColour_005666E0(uint32_t* out, uint32_t colour, uint16_t amount);
neo_Episode* Episode_Create_00566760(String_t* name, String_t* textKey, const Vec2* position);
void SceneSelectionPage_AddLevelNameItem_00566890(neo_SceneSelectionPage* self, neo_Item* item, int32_t* count);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void CMhGlobalData_ResetSettings_0056BEF0(CMhGlobalData* self, int32_t applyLanguage);
void Settings_t_SetDefaults_0056C190(Settings_t* self);
void InputState_t_ConsumeButtons_0056F390(InputState_t* self);
void* Mem_Alloc_00580ED0(word_t size);
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
int32_t ExecutionPrompt_t_GetGesture_005B5BF0(ExecutionPrompt_t* self);
word_t SetPaused_005C3BD0(word_t paused);
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
int32_t String_t_Compare_005FDB10(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
int32_t String_t_IndexOf_005FDB80(String_t* self, char c);
void String_t_ToUpper_005FDBD0(String_t* self);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool CVideo_t_SetPendingMode_00606DD0(int32_t width, int32_t height, int32_t refreshRate, int32_t multisample);
word_t PopRenderState_006095B0();
void PushSetRenderState_00609600(word_t state, word_t value);

extern uint8_t vt_neo_SaveAndRun_00664F54[];
extern uint8_t vt_neo_Command_00665248[];
extern uint8_t vt_neo_DeleteGame_006652A8[];
extern uint8_t vt_neo_ControllerSetup_00665398[];
extern uint8_t vt_neo_SceneSelectionPage_00666004[];

// Look of the button hints at the bottom of a page.
extern float g_ButtonInfoX_006A7BF4;
extern float g_ButtonInfoY_006A7C74;
extern float g_ButtonInfoScaleX_006A8174;
extern float g_ButtonInfoScaleY_006A8178;
extern float g_ButtonInfoGap_006A817C;
extern uint8_t g_ButtonInfoColour_006A8180[4];  // red, green, blue, alpha

// Look of an episode's stars.
extern float g_StarGap_006A8764;
extern float g_StarOffsetX_006A8CE4;
extern float g_StarOffsetY_006A8CE8;
extern float g_StarWidth_006A8CEC;
extern float g_StarHeight_006A8CF0;
extern void* g_StarTexture_0075F710;
extern String_t g_StarTextureName_0075F714;

extern int32_t g_InputEnabled_006B17C4;
extern LevelName g_LevelNames_006EBF90[];
extern float g_TimeStep_006ECE54;  // seconds
extern int32_t g_Unknown_0075B0F4;         // blocks menu input while set
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_0075C9C4;  // (?) set when the save games page is skipped
extern int32_t g_MessageScreen_0075CD2C;
extern bool g_StartLinkBrightening_0075F0F9;
extern float g_SlotInfoOffsetY_0075F704;  // from the selected save slot's item to its description
extern String_t g_SlotInfoName_0075F708;
extern CText g_GlobalText_0075FC9C;
extern CMhGlobalData g_GlobalData_007604AC;
extern Settings_t g_Settings_007604C8;
extern uint8_t* g_SaveSlots_0076B324;  // SaveSlots_t; the slots start at 8
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_Paused_0078949C;
}
// @abi 0x004103A7 eax()
// @abi 0x0040FA36 eax()
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x0041CD6C eax()
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x00426B91 eax(ecx)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x004E08D0 eax()
// @abi 0x004E1150 void()
// @abi 0x0053B190 al(ecx,s0)
// @abi 0x0053B260 eax(ecx,s0)
// @abi 0x0053B8F0 void(ecx,s0)
// @abi 0x0053BF40 void(ecx,s0)
// @abi 0x0053C080 void(ecx,s0,s1,s2)
// @abi 0x0053C240 void(ecx,s0,s1,s2,s3)
// @abi 0x0053DFD0 void()
// @abi 0x0053EC40 al()
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x00543240 void()
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x00547670 void()
// @abi 0x005479B0 eax()
// @abi 0x00547CC0 eax()
// @abi 0x00548DE0 eax()
// @abi 0x00548F00 eax()
// @abi 0x00549100 void()
// @abi 0x00549490 eax(s0)
// @abi 0x0054FEE0 void(ecx)
// @abi 0x00553100 eax(ecx)
// @abi 0x00553610 void(s0)
// @abi 0x00556550 eax(ecx)
// @abi 0x0055A200 al(ecx,s0,s1)
// @abi 0x0055A220 al(ecx)
// @abi 0x0055A230 al(ecx,s0,s1)
// @abi 0x0055C040 eax(ecx)
// @abi 0x0055C3E0 void(ecx,s0)
// @abi 0x0055C4A0 eax(s0,s1,s2)
// @abi 0x0055C6C0 al(ecx)
// @abi 0x0055CA50 eax(s0,s1,s2)
// @abi 0x0055D3E0 void()
// @abi 0x0055E2B0 eax(ecx)
// @abi 0x0055EB40 eax(ecx)
// @abi 0x0055ECF0 void(ecx,s0)
// @abi 0x00560C70 void(ecx)
// @abi 0x00562150 void(ecx)
// @abi 0x00562290 void(ecx,s0,s1,s2:b)
// @abi 0x005624B0 eax(ecx,s0)
// @abi 0x005625B0 void(ecx,s0:b)
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x005626C0 eax(s0)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562DF0 eax()
// @abi 0x00563590 void(ecx)
// @abi 0x00563BC0 void(ecx,s0,s1)
// @abi 0x00563C00 void(ecx,s0,s1)
// @abi 0x00564040 eax(ecx,s0)
// @abi 0x00564200 al(ecx)
// @abi 0x005642C0 void(ecx,s0,s1)
// @abi 0x005644C0 void(ecx,s0)
// @abi 0x00564690 al(s0)
// @abi 0x00564E80 eax(ecx,s0,s1)
// @abi 0x00565D00 eax(ecx,s0,s1)
// @abi 0x00565E10 void(ecx)
// @abi 0x005664D0 al(edi,s0)
// @abi 0x005666E0 eax(s0,s1,s2:w)
// @abi 0x00566760 eax(s0,s1,s2)
// @abi 0x00566890 void(ecx,s0,s1)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056BEF0 void(ecx,s0)
// @abi 0x0056C190 void(ecx)
// @abi 0x0056F390 void(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x005941B0 void(ecx,s0)
// @abi 0x00594420 eax()
// @abi 0x005B5BF0 eax(ecx)
// @abi 0x005C3BD0 eax(s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB10 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDB80 eax(ecx,s0:b)
// @abi 0x005FDBD0 void(ecx)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00606DD0 al(s0,s1,s2,s3)
// @abi 0x006095B0 eax()
// @abi 0x00609600 void(s0,s1)

// The headers give a string object's first word only (its text pointer).
template <class T> static inline String_t* AsString(T* field) { return (String_t*)field; }

static inline neo_Item* Choices(neo_Switch* self) { return (neo_Item*)self->choices; }

static inline neo_Page* CurrentPage(MenuManager_t* self) { return (neo_Page*)self->currentPage; }

static inline neo_Item* ItemAt(neo_Page* page, uint32_t row, uint32_t column)
{
    return (neo_Item*)page->items[row * kPageColumns + column];
}

static inline SceneRecord* Scenes(neo_SceneSelectionPage* self) { return (SceneRecord*)self->sceneStrings; }

static inline void SetPosition(neo_Item* item, const Vec2* position)
{
    item->x = position->x;
    item->y = position->y;
}

// A scale of zero keeps the one the constructor took from the text style.
static inline void SetScaleIfGiven(neo_Item* item, const Vec2* scale)
{
    if (scale->x != 0.0f) {
        item->scaleX = scale->x;
    }
    if (scale->y != 0.0f) {
        item->scaleY = scale->y;
    }
}

// An item's text colour as one word: red in the low byte, then green, blue and alpha.
static inline uint32_t& TextColour(neo_Item* item) { return AT(uint32_t, &item->red, 0); }

// The constructor of neo::Command, which the compiler put inside its users.
static inline void ConstructCommand(neo_Command* command)
{
    Item_Ctor_0055C040(command);
    command->vtable = (void**)vt_neo_Command_00665248;
    String_t_String_t_005FDA60(AsString(&command->targetPageName));
    command->type = kItemTypeCommand;
    command->resumePending = false;
}

// Makes the item that deletes a saved game. The slot is the number after the '_' of the item's
// menu file word.
// @fn 0x0055FA20 eax(s0,s1,s2,s3)
extern "C" neo_DeleteGame* DeleteGame_Create_0055FA20(const String_t* name, const Vec2* position, const Vec2* scale, String_t* word)
{
    neo_DeleteGame* item = (neo_DeleteGame*)Mem_Alloc_00580ED0(0x8C);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_SaveAndRun_00664F54;
        item->slot = 0;
        String_t_String_t_005FDA60(AsString(&item->string7C));
        String_t_String_t_005FDA60(AsString(&item->string84));
        item->vtable = (void**)vt_neo_DeleteGame_006652A8;
        item->type = kItemTypeDeleteGame;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetPosition(item, position);
    TextColour(item) = TextStyle_t_GetTextColour_0040FA36();
    SetScaleIfGiven(item, scale);

    // The original does not check the length either.
    char digits[8];
    int32_t digitCount = 0;
    int32_t separator = String_t_IndexOf_005FDB80(word, '_');
    for (const char* c = word->text + separator + 1; *c != '\0'; c++) {
        digits[digitCount++] = *c;
    }
    digits[digitCount] = '\0';
    item->slot = atoi(digits);
    return item;
}

// Makes the text of the start link pulse: its alpha runs up to 255, then down to 125 and so on.
static inline void StartLink_Pulse(neo_StartLink* self)
{
    float& pulse = AT(float, self, 0x7C);
    float step = (float)(g_TimeStep_006ECE54 * 260.0);
    if (g_StartLinkBrightening_0075F0F9) {
        double brighter = (double)pulse + step;
        if (brighter > 255.0) {
            g_StartLinkBrightening_0075F0F9 = false;
            pulse = 255.0f;
        } else {
            pulse = (float)brighter;
        }
    } else if (pulse < step) {
        g_StartLinkBrightening_0075F0F9 = true;
        pulse = 125.0f;
    } else {
        pulse = pulse - step;
    }
    self->alpha = (uint8_t)(int32_t)pulse;
}

// Opens the page the link is named after when start, accept or the left mouse button is pressed.
// @fn 0x0055FB90 void(ecx)
extern "C" void StartLink_Update_0055FB90(neo_StartLink* self)
{
    if (Pad_Pressed200_005479B0() != 0 || Menu_Accept_00548DE0() != 0 ||
        (g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & kMouseLeft) != 0)) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
        int32_t openMode = AT(uint8_t, &self->openMode, 0);
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->name), openMode);
        InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
    }
    StartLink_Pulse(self);
}

// Makes the brightness slider with its two sample boxes. Rendering uses only the height of each
// box size, and not the second box's position.
// @fn 0x0055FC70 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11)
extern "C" neo_SliderBrightness* SliderBrightness_Create_0055FC70(const String_t* name, const String_t* textKey, const Vec2* position,
                                                                  const Vec2* barPosition, const Vec2* sampleBoxPosition,
                                                                  const Vec2* sampleBoxSize, const Vec2* secondBoxPosition,
                                                                  const Vec2* secondBoxSize, const String_t* nextPageName,
                                                                  float maximum, float step, float value)
{
    neo_SliderBrightness* item = (neo_SliderBrightness*)Mem_Alloc_00580ED0(0xBC);
    if (item != nullptr) {
        item = (neo_SliderBrightness*)SliderBrightness_Ctor_0055EB40(item);
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    item->maximum = maximum;
    item->step = step;
    item->value = value;
    item->barX = barPosition->x;
    item->barY = barPosition->y;
    TextColour(item) = TextStyle_t_GetTextColour_0040FA36();
    item->sampleBoxX = sampleBoxPosition->x;
    item->sampleBoxY = sampleBoxPosition->y;
    AT(Vec2, item, 0x98) = *sampleBoxSize;
    AT(Vec2, item, 0xA0) = *secondBoxPosition;
    AT(Vec2, item, 0xA8) = *secondBoxSize;
    String_t_AssignString_005FDD40(AsString(&item->nextPageName), nextPageName);
    CallThis<void>(VFUNC(item, ITEM_REFRESH), item);
    return item;
}

// Makes the switch between the two controller layouts; its choices are named "on" and "off".
// @fn 0x0055FE00 eax(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" neo_ControllerSetup* ControllerSetup_Create_0055FE00(const String_t* name, const String_t* textKey, const Vec2* position,
                                                                const Vec2* choiceOffset, const String_t* onTextKey,
                                                                const String_t* offTextKey, const Vec2* picturePosition,
                                                                const Vec2* pictureSize)
{
    neo_ControllerSetup* item = (neo_ControllerSetup*)Mem_Alloc_00580ED0(0x90);
    if (item != nullptr) {
        Switch_Ctor_0055E2B0(item);
        item->vtable = (void**)vt_neo_ControllerSetup_00665398;
        item->type = kItemTypeControllerSetup;
        item->language = 0;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    TextColour(item) = TextStyle_t_GetTextColour_0040FA36();
    item->choiceCount = 2;

    // new neo::Item[2]: the number of elements is stored in front of the array
    int32_t* memory = (int32_t*)Mem_Alloc_00580ED0(0xF4);
    neo_Item* choices = nullptr;
    if (memory != nullptr) {
        choices = (neo_Item*)(memory + 1);
        *memory = 2;
        VectorConstructorIterator_004149D0(choices, 0x78, 2, (void*)Item_Ctor_0055C040);
    }
    item->choices = choices;
    item->selectedIndex = 0;

    CStrId_t_SetString_005FDD60(AsString(&choices[0].name), "on");
    String_t_AssignString_005FDD40(AsString(&Choices(item)[0].textKey), onTextKey);
    Vec2 choicePosition;
    choicePosition.x = position->x + choiceOffset->x;
    choicePosition.y = choiceOffset->y + position->y;
    SetPosition(&Choices(item)[0], &choicePosition);
    Choices(item)[0].selected = true;
    AT(int32_t, &Choices(item)[0], 0x68) = 0x10;

    CStrId_t_SetString_005FDD60(AsString(&Choices(item)[1].name), "off");
    String_t_AssignString_005FDD40(AsString(&Choices(item)[1].textKey), offTextKey);
    choicePosition.x = (float)((double)position->x + choiceOffset->x + 0.1);
    choicePosition.y = choiceOffset->y + position->y;
    SetPosition(&Choices(item)[1], &choicePosition);
    Choices(item)[1].selected = false;
    AT(int32_t, &Choices(item)[1], 0x68) = 0x10;

    item->pictureX = picturePosition->x;
    item->pictureY = picturePosition->y;
    item->pictureWidth = pictureSize->x;
    item->pictureHeight = pictureSize->y;
    CallThis<void>(VFUNC(item, ITEM_REFRESH), item);
    return item;
}

// Picture of a controller layout (0 or 1) in a language, or null for a language without one.
static inline const char* ControllerPictureName(bool secondLayout, int32_t language)
{
    switch (language) {
    case 0: return secondLayout ? "contB_e" : "contA_e";
    case 1: return secondLayout ? "contB_g" : "contA_g";
    case 2: return secondLayout ? "contB_f" : "contA_f";
    case 3: return secondLayout ? "contB_i" : "contA_i";
    case 4: return secondLayout ? "contB_s" : "contA_s";
    case 6: return secondLayout ? "contB_r" : "contA_r";
    default: return nullptr;
    }
}

// Draws the switch with the picture of the selected layout, looked up again when the language
// has changed.
// @fn 0x00560CC0 void(ecx)
extern "C" void ControllerSetup_Render_00560CC0(neo_ControllerSetup* self)
{
    int32_t language = g_Settings_007604C8.language;
    if (language != self->language) {
        self->language = language;
        self->texture = nullptr;
    }
    if (self->texture == nullptr) {
        const char* pictureName = ControllerPictureName(self->selectedIndex != 0, language);
        if (pictureName != nullptr) {
            String_t name;
            String_t_String_t_005FDE50(&name, pictureName);
            MenuManager_t_GetInstance_00562DF0();
            self->texture = MenuManager_t_FindTexture_005626C0(&name);
            String_t_Dtor_005FDB40(&name);
        }
    }
    Switch_Render_00560C70(self);
}

// Goes back to the parent of the current page, if it has one. The page may play a transition
// first and open its target itself when that is over.
// @fn 0x005622E0 void(ecx)
extern "C" void MenuManager_t_GoBack_005622E0(MenuManager_t* self)
{
    if (!self->active || self->currentPage == nullptr) {
        return;
    }
    if (String_t_Equals_005FDA80(AsString(&CurrentPage(self)->parentName), "")) {
        return;
    }
    cDMAudio_PlayFrontEndSound_004C5540(kSoundBack, -1.0f);

    // The list ends with a null pointer.
    int32_t parent = 0;
    for (;; parent++) {
        neo_Page* page = (neo_Page*)self->pages[parent];
        if (page == nullptr) {
            return;
        }
        if (String_t_Equals_005FDA80(AsString(&page->name), CurrentPage(self)->parentName)) {
            break;
        }
    }

    neo_Page* page = CurrentPage(self);
    uint8_t openMode = AT(uint8_t, page, 0x15);
    if (page != nullptr) {
        page->openMode = openMode;
        CallThis<void>(VFUNC(CurrentPage(self), PAGE_SET_MANAGER), CurrentPage(self), self);
        CallThis<void>(VFUNC(CurrentPage(self), PAGE_SET_TARGET_PAGE), CurrentPage(self), parent);
        if (CallThis<bool>(VFUNC(CurrentPage(self), PAGE_START_TRANSITION), CurrentPage(self), (int32_t)kLeaveTransition)) {
            return;
        }
    }
    if (String_t_Compare_005FDB10(Page_GetName_00426B91(CurrentPage(self)), "ingame controls") == 0 ||
        String_t_Compare_005FDB10(Page_GetName_00426B91(CurrentPage(self)), "controls2") == 0) {
        UnloadPictures3_0053DFD0();
    }
    MenuManager_t_OpenPage_00562290(self, parent, kTransitionBack, openMode);
}

// Puts all settings back to their defaults and shows them, the resolution list included.
// @fn 0x00562E20 void(ecx)
extern "C" void MenuManager_t_SetDefaultSettings_00562E20(MenuManager_t* self)
{
    CMhGlobalData_ResetSettings_0056BEF0(&g_GlobalData_007604AC, 0);
    Settings_t_SetDefaults_0056C190(&g_Settings_007604C8);
    CVideo_t_SetPendingMode_00606DD0((int32_t)(int64_t)g_Settings_007604C8.screenWidth, (int32_t)(int64_t)g_Settings_007604C8.screenHeight,
                                     g_Settings_007604C8.refreshRate, g_Settings_007604C8.multisampleType);
    MenuManager_t_ApplyOptions_005625B0(self, false);

    String_t itemName;
    String_t_String_t_005FDE50(&itemName, "RESO");
    String_t pageName;
    String_t_String_t_005FDE50(&pageName, "video");
    Page_FindItem_00564040(MenuManager_t_FindPage_005624B0(self, &pageName), &itemName);
    String_t_Dtor_005FDB40(&pageName);
    String_t_Dtor_005FDB40(&itemName);
    SingleListBox_ResetSelection_0055D3E0();
}

// Runs and draws the menu for one frame, then the noise over it.
// @fn 0x00563860 void(ecx)
extern "C" void MenuManager_t_UpdateAndRender_00563860(MenuManager_t* self)
{
    if (g_Unknown_0075B0F4 == 1 || ReturnZero_004E08D0() != 0) {
        return;
    }
    MessageBox_Update_00549100();
    if (g_MessageScreen_0075CD2C != 0 || g_MessageBoxOpen_0075C948 != 0) {
        return;
    }

    if (self->active) {
        if (!self->loaded) {
            MenuManager_t_Load_00563590(self);
        }
        if (GetFrontendMode_004103A7() == kFrontendModePause) {
            if (g_Paused_0078949C == 0) {
                return;
            }
        } else {
            PauseMenuAudio_00547670();
        }
        MenuManager_t_UpdateColourRamp_00562150(self);
        if (self->currentPage != nullptr) {
            CallThis<void>(VFUNC(self->currentPage, PAGE_UPDATE), self->currentPage);
            if (self->currentPage != nullptr) {  // the update may have closed the menu
                CallThis<void>(VFUNC(self->currentPage, PAGE_RENDER), self->currentPage);
            }
        }
    }

    if (!self->loaded) {
        return;
    }
    PushSetRenderState_00609600(kRenderState2, 1);
    if (self->noiseLayer0 != nullptr && self->noiseLayer1 != nullptr && self->noiseLayer2 != nullptr) {
        if (self->active) {
            CallThis<void>(VFUNC(self->noiseLayer0, NOISE_UPDATE), self->noiseLayer0);
            if (self->active) {
                CallThis<void>(VFUNC(self->noiseLayer1, NOISE_UPDATE), self->noiseLayer1);
            }
        }
        if (Sub_0053EC40()) {
            CallThis<void>(VFUNC(self->noiseLayer2, NOISE_UPDATE), self->noiseLayer2);
        }
    }
    // The header calls this field backgroundAnim, but it is the glitch that drives noise layer 3.
    TvGlitch_t* glitch = AT(TvGlitch_t*, self, 0x20);
    if (glitch != nullptr) {
        TvGlitch_t_Update_0054FEE0(glitch);
    }
    if (self->noiseLayer3 != nullptr && Sub_0053EC40() && self->noiseLayer3 != nullptr) {
        CallThis<void>(VFUNC(self->noiseLayer3, NOISE_UPDATE), self->noiseLayer3);
    }
    PopRenderState_006095B0();
}

// Selects the item with this name; the last one if there are several.
static inline void SelectItemNamed(neo_Page* self, const char* name)
{
    for (uint32_t row = 0; row < kPageRows; row++) {
        for (uint32_t column = 0; column < kPageColumns; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr && String_t_Equals_005FDA80(AsString(&item->name), name)) {
                self->selectedRow = row;
                self->selectedColumn = column;
            }
        }
    }
}

// Selects the item of the profile's difficulty: 0 is "fetish", anything else "hardcore".
static inline void SelectItemOfDifficulty(neo_Page* self)
{
    if (SaveProfile_t_GetDifficulty_00547CC0() == 0) {
        SelectItemNamed(self, "set difficulty to fetish");
    } else {
        SelectItemNamed(self, "set difficulty to hardcore");
    }
}

// Selects the current difficulty on the difficulty page, the first selectable item on others.
// @fn 0x00563EC0 void(ecx)
extern "C" void Page_SelectDefaultItem_00563EC0(neo_Page* self)
{
    if (String_t_Equals_005FDA80(AsString(&self->name), "difficulty")) {
        SelectItemOfDifficulty(self);
        return;
    }
    for (uint32_t row = 0; row < kPageRows; row++) {
        for (uint32_t column = 0; column < kPageColumns; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr && Item_IsSelectable_0055C6C0(item)) {
                self->selectedColumn = column;
                self->selectedRow = row;
                return;
            }
        }
    }
}

// Draws the page: a black screen, the background, the items (all moved by the same small
// jitter), the button hints and the mouse cursor.
// @fn 0x005640C0 void(ecx)
extern "C" void Page_Render_005640C0(neo_Page* self)
{
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, 255, nullptr, false, 0, 0);

    BackgroundAnim_t* animation = (BackgroundAnim_t*)AT(void*, self, 0x220);
    String_t* backgroundName = nullptr;
    if (animation != nullptr) {
        backgroundName = (String_t*)BackgroundAnim_t_GetCurrentFrame_00556550(animation);
    } else if (!String_t_Equals_005FDA80(AsString(&self->backgroundTextureName), "")) {
        backgroundName = AsString(&self->backgroundTextureName);
    }
    if (animation != nullptr || backgroundName != nullptr) {
        MenuManager_t_GetInstance_00562DF0();
        void* texture = MenuManager_t_FindTexture_005626C0(backgroundName);
        if (texture != nullptr) {
            CIm_t_DrawSprite_0042041B(self->backgroundX, self->backgroundY, self->backgroundWidth, self->backgroundHeight, 255, 255, 255,
                                      255, texture, false, 0, 0);
        }
    }

    Vec2 jitter = {0.0f, 0.0f};
    JitterPosition_00553610(&jitter);
    CallThis<void>(VFUNC(self, PAGE_ALIGN_ITEMS), self);
    for (uint32_t row = 0; row < kPageRows; row++) {
        for (uint32_t column = 0; column < kPageColumns; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr) {
                item->pageOffsetX = jitter.x;
                item->pageOffsetY = jitter.y;
                CallThis<void>(VFUNC(item, ITEM_RENDER), item);
            }
        }
    }
    CallThis<void>(VFUNC(self, PAGE_RENDER_BUTTON_INFO), self);
    DrawMouseCursor_00543240();
    NullStub_004E1150();
}

// Writes the page's button hints next to each other. French and German need smaller text on the
// page with the save slots of a new game.
// @fn 0x00564340 void(ecx)
extern "C" void Page_RenderButtonInfo_00564340(neo_Page* self)
{
    enum { kGerman = 1, kFrench = 2 };

    float x = g_ButtonInfoX_006A7BF4;
    float y = g_ButtonInfoY_006A7C74;
    float scaleX = g_ButtonInfoScaleX_006A8174;
    float scaleY = g_ButtonInfoScaleY_006A8178;
    float gap = g_ButtonInfoGap_006A817C;
    int32_t language = g_Settings_007604C8.language;
    if ((language == kFrench || language == kGerman) && String_t_Equals_005FDA80(AsString(&self->name), "new game saveslots")) {
        language = g_Settings_007604C8.language;
        if (language == kFrench) {
            scaleX *= 0.88f;
            scaleY *= 0.88f;
            gap = 0.015f;
            x -= 0.022f;
        } else if (language == kGerman) {
            scaleX *= 0.94f;
            scaleY *= 0.94f;
            x -= 0.01f;
        }
    }

    const uint8_t* colour = g_ButtonInfoColour_006A8180;
    SetTextColour_0053F490(colour[0], colour[1], colour[2], colour[3]);
    for (int32_t i = 0; i < self->buttonHintCount; i++) {
        const char* key = AT(String_t, self, 0x244 + i * 8).text;
        const wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, nullptr);
        PrintText_00544180(text, x, y, scaleX, scaleY, 0.0f, 1, true);
        x = (float)((double)GetTextWidth_00543F30(text, scaleX, 1, false) + gap + x);
    }
}

// Makes the text of all items a bit larger if this is a page of the in-game menu.
// @fn 0x00564510 void(ecx)
extern "C" void Page_EnlargeIngameText_00564510(neo_Page* self)
{
    if (!Page_IsIngame_00564200(self)) {
        return;
    }
    for (uint32_t row = 0; row < kPageRows; row++) {
        for (uint32_t column = 0; column < kPageColumns; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr) {
                item->scaleX += 0.1f;
                item->scaleY += 0.1f;
            }
        }
    }
}

// Whether the row has an item at this height.
static inline bool RowHasHeight(neo_Page* self, uint32_t row, float y)
{
    for (uint32_t column = 0; column < kPageColumns; column++) {
        neo_Item* other = ItemAt(self, row, column);
        if (other != nullptr && (float)(y - 0.0005) < other->y && (float)(y + 0.0005) > other->y) {
            return true;
        }
    }
    return false;
}

// Adds an item to the page: to the (last) row with items at the same height, or else to a row of
// its own. "play from hub" items are deleted instead.
// @fn 0x005646F0 void(ecx,s0)
extern "C" void Page_AddItem_005646F0(neo_Page* self, neo_Item* item)
{
    if (Page_IsPlayFromHub_00564690(AsString(&item->name))) {
        if (item != nullptr) {
            CallThis<void>(VFUNC(item, ITEM_DELETE), item, (int32_t)1);
        }
        return;
    }
    int32_t sameHeightRow = -1;
    for (uint32_t row = 0; row < kPageRows; row++) {
        if (RowHasHeight(self, row, item->y)) {
            sameHeightRow = (int32_t)row;
        }
    }
    if (sameHeightRow == -1) {
        Page_AddItemToColumn_00563BC0(self, item, 0);
    } else {
        Page_AddItemToRow_00563C00(self, item, sameHeightRow);
    }
    Page_AlignItem_005644C0(self, item);
}

// On the difficulty page, selects the item of the current difficulty.
// @fn 0x00564820 void(ecx)
extern "C" void Page_SelectDifficultyItem_00564820(neo_Page* self)
{
    if (String_t_Equals_005FDA80(AsString(&self->name), "difficulty")) {
        SelectItemOfDifficulty(self);
        Page_SetSelection_005642C0(self, self->selectedRow, self->selectedColumn);
    }
}

// Lets the player skip the page if the menu file allows it, and shows the details of the save
// slot whose item is selected.
// @fn 0x005663C0 void(ecx)
extern "C" void SaveGamesPage_Update_005663C0(neo_SaveGamesPage* self)
{
    Page_Update_00565E10(self);
    if (Menu_PadButton8_00548F00() != 0) {
        if (self->allowSkip == 1) {
            SetMessageScreen_00549490(kMessageScreen36);
            return;
        }
        if (self->allowSkip == 2) {
            MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
            g_0075C9C4 = 1;
            SetPaused_005C3BD0(0);
        }
    }

    neo_SlotInfo* slotInfo = (neo_SlotInfo*)Page_FindItem_00564040(self, &g_SlotInfoName_0075F708);
    neo_Item* selected = ItemAt(self, self->selectedRow, self->selectedColumn);
    if (selected->type != kItemTypeSaveAndRun && selected->type != kItemTypeLoadGame && selected->type != kItemTypeSave &&
        selected->type != kItemTypeDeleteGame) {
        slotInfo->slot = -1;
        return;
    }
    int32_t slot = AT(int32_t, selected, 0x78);
    int32_t status = ((SaveSlot_t*)(g_SaveSlots_0076B324 + 8))[slot].status;
    if (status == kSlotEmpty || status == kSlotCorrupt) {
        slot = -1;
    }
    slotInfo->slot = slot;
    slotInfo->y = selected->y + g_SlotInfoOffsetY_0075F704;
}

// Handles the page's own keyword of the menu file, ALLOWSKIP; the rest are items.
// @fn 0x00566510 eax(ecx,s0,s1)
extern "C" int32_t SaveGamesPage_ParseItem_00566510(neo_SaveGamesPage* self, String_t* token, CIniFileHandler* file)
{
    String_t unused[7];
    for (int32_t i = 6; i >= 0; i--) {
        String_t_String_t_005FDA60(&unused[i]);
    }

    int32_t result;
    if (String_t_Equals_005FDA80(token, "ALLOWSKIP")) {
        String_t text;
        String_t_String_t_005FDA60(&text);
        CIniFileHandler_ReadString_0053B8F0(file, &text);
        int32_t allowSkip;  // stays uninitialised if the word is not known, as in the original
        SaveGamesPage_ParseAllowSkip_005664D0(&text, &allowSkip);
        self->allowSkip = allowSkip;
        String_t_Dtor_005FDB40(&text);
        result = 0;
    } else {
        result = Page_ParseItem_00564E80(self, token, file);
    }

    for (int32_t i = 0; i < 7; i++) {
        String_t_Dtor_005FDB40(&unused[i]);
    }
    return result;
}

// Draws one star of the episode's rating, darker if it has not been earned.
// @fn 0x005667C0 void(ecx,s0,s1:b)
extern "C" void Episode_DrawStar_005667C0(neo_Episode* self, const Vec2* position, bool earned)
{
    MenuManager_t_GetInstance_00562DF0();
    void* texture = MenuManager_t_FindTexture_005626C0(&g_StarTextureName_0075F714);
    g_StarTexture_0075F710 = texture;
    uint32_t colour = TextColour(self);
    if (!earned) {
        uint32_t darkened;
        colour = *Episode_DarkenColour_005666E0(&darkened, colour, 0x78);
    }
    uint8_t alpha = (uint8_t)(int32_t)((double)(int32_t)(colour >> 24) * self->fade);
    CIm_t_DrawSprite_0042041B(position->x, position->y, g_StarWidth_006A8CEC, g_StarHeight_006A8CF0, colour & 0xFF, (colour >> 8) & 0xFF,
                              (colour >> 16) & 0xFF, alpha, texture, false, 0, 0);
}

// Reads the page's part of the menu file: the scenes, the transition between them, the episodes
// and ordinary items.
// @fn 0x00566A30 void(ecx,s0)
extern "C" void SceneSelectionPage_LoadPage_00566A30(neo_SceneSelectionPage* self, CIniFileHandler* file)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    int32_t levelNameCount = 0;
    while (CIniFileHandler_ReadKey_0053B190(file, &key)) {
        if (String_t_Equals_005FDA80(&key, "ADDTOSELECTIONLIST")) {
            SceneRecord* scene = &Scenes(self)[self->sceneCount];
            CIniFileHandler_ReadFourStrings_0053C240(file, &scene->levelName, &scene->pictureName, &scene->command, &scene->textKey);
            self->sceneCount++;
        } else if (String_t_Equals_005FDA80(&key, "SELECTIONTRANSITION")) {
            CIniFileHandler_ReadQuotedString_0053BF40(file, AsString(&self->transitionName));
        } else if (String_t_Equals_005FDA80(&key, "SELECTIONTRANSITIONTIME")) {
            CIniFileHandler_ReadFloat_0053B260(file, &self->transitionTime);
        } else if (String_t_Equals_005FDA80(&key, "EPISODE")) {
            String_t name;
            String_t_String_t_005FDA60(&name);
            String_t textKey;
            String_t_String_t_005FDA60(&textKey);
            Vec2 position = {0.0f, 0.0f};
            CIniFileHandler_ReadStringVec2String_0053C080(file, &name, &position, &textKey);
            neo_Episode* episode = Episode_Create_00566760(&name, &textKey, &position);
            if (episode != nullptr) {
                Page_AddItem_005646F0(self, episode);
            }
            SceneSelectionPage_AddLevelNameItem_00566890(self, episode, &levelNameCount);
            String_t_Dtor_005FDB40(&textKey);
            String_t_Dtor_005FDB40(&name);
        } else {
            neo_Item* item = Page_AddParsedItem_00565D00(self, &key, file);
            SceneSelectionPage_AddLevelNameItem_00566890(self, item, &levelNameCount);
        }
    }

    String_t pictureItemName;
    String_t_String_t_005FDE50(&pictureItemName, "levelPic");
    self->levelPicture = Page_FindItem_00564040(self, &pictureItemName);
    String_t_Dtor_005FDB40(&pictureItemName);
    String_t_AssignString_005FDD40(AsString(&((neo_Item*)self->levelPicture)->pictureName), &Scenes(self)[0].pictureName);
    ((neo_Item*)self->levelPicture)->hidden = true;
    self->insetPicture = self->levelPicture;
    String_t_Dtor_005FDB40(&key);
}

// Fills the page without a menu file: a scene for every level, five lines for level names and
// the picture.
// @fn 0x00566C20 void(ecx)
extern "C" void SceneSelectionPage_CreateDefaultList_00566C20(neo_SceneSelectionPage* self)
{
    for (const LevelName* level = g_LevelNames_006EBF90; !(level->text[0] == '-' && level->text[1] == '\0'); level++) {
        SceneRecord* scene = &Scenes(self)[self->sceneCount];
        self->sceneCount++;
        char command[64];
        sprintf(command, "load level(%s)", level->text);
        String_t upperName;
        String_t_String_t_005FDE50(&upperName, level->text);
        String_t_ToUpper_005FDBD0(&upperName);
        String_t_AssignString_005FDD40(&scene->textKey, &upperName);
        CStrId_t_SetString_005FDD60(&scene->levelName, level->text);
        CStrId_t_SetString_005FDD60(&scene->command, command);
        char pictureName[64];  // the first three characters of the level's name
        strncpy(pictureName, level->text, 3);
        pictureName[3] = '\0';
        CStrId_t_SetString_005FDD60(&scene->pictureName, pictureName);
        String_t_Dtor_005FDB40(&upperName);
    }

    for (int32_t i = 0; i < kLevelNameItemCount; i++) {
        String_t blanks;
        String_t_String_t_005FDE50(&blanks, "                               ");
        String_t name;
        String_t_String_t_005FDE50(&name, "levelname");
        Vec2 position;
        position.x = 0.4f;
        position.y = (float)(i * (double)0.1f);
        self->levelNameItems[i] = Item_Create_0055C4A0(&name, &blanks, &position);
        String_t_Dtor_005FDB40(&name);
        String_t_Dtor_005FDB40(&blanks);
        Page_AddItem_005646F0(self, (neo_Item*)self->levelNameItems[i]);
    }

    Vec2 size = {0.3f, 0.3f};
    Vec2 position = {0.0f, 0.0f};
    neo_Picture* picture = Picture_Create_0055CA50(&Scenes(self)[0].pictureName, &position, &size);
    self->levelPicture = picture;
    self->insetPicture = picture;
}

// Draws the episode's picture and name, and its rating: up to five stars. The tutorial and
// episodes without a name have no rating.
// @fn 0x00566E40 void(ecx)
extern "C" void Episode_Render_00566E40(neo_Episode* self)
{
    if (self->hidden) {
        return;
    }
    Vec2 position;
    position.x = self->pictureX + self->pageOffsetX;
    position.y = self->pictureY + self->pageOffsetY;
    Item_DrawPicture_0055C3E0(self, &position);
    position.x = self->x + self->pageOffsetX;
    position.y = self->y + self->pageOffsetY;
    Item_DrawText_0055ECF0(self, &position);

    String_t* textKey = AsString(&self->textKey);
    if (String_t_Compare_005FDB10(textKey, "EXETUT") == 0 || String_t_Equals_005FDA80(textKey, "")) {
        return;
    }
    for (uint32_t i = 0; i < kStarCount; i++) {
        float offsetX = (float)(((double)g_StarGap_006A8764 + g_StarWidth_006A8CEC) * i);
        position.x = self->x + self->pageOffsetX;
        position.y = self->y + self->pageOffsetY;
        Vec2 firstStar;
        firstStar.x = g_StarOffsetX_006A8CE4 + position.x;
        firstStar.y = g_StarOffsetY_006A8CE8 + position.y;
        Vec2 star;
        star.x = firstStar.x + offsetX;
        star.y = firstStar.y + 0.0f;
        Episode_DrawStar_005667C0(self, &star, i < self->starCount);
    }
}

// @fn 0x00566F60 eax(ecx)
extern "C" neo_SceneSelectionPage* SceneSelectionPage_Ctor_00566F60(neo_SceneSelectionPage* self)
{
    LayeredPage_Ctor_00553100(self);
    self->vtable = (void**)vt_neo_SceneSelectionPage_00666004;
    ConstructCommand(&self->command0);
    ConstructCommand(&self->command1);
    String_t_String_t_005FDA60(AsString(&self->transitionName));
    for (int32_t i = 0; i < kSceneCount; i++) {
        SceneRecord* scene = &Scenes(self)[i];
        String_t_String_t_005FDA60(&scene->levelName);
        String_t_String_t_005FDA60(&scene->textKey);
        String_t_String_t_005FDA60(&scene->pictureName);
        String_t_String_t_005FDA60(&scene->command);
    }

    self->selectedScene = 0;
    for (int32_t i = 0; i < kLevelNameItemCount; i++) {
        self->levelNameItems[i] = nullptr;
    }
    AT(bool, self, 0x400) = false;
    CStrId_t_SetString_005FDD60(AsString(&self->transitionName), "");
    self->transitionTime = 0.0f;
    self->transitionTimer = 0.0f;
    self->sceneCount = 0;
    self->levelPicture = nullptr;
    CStrId_t_SetString_005FDD60(AsString(&self->command1.textKey), "prev");
    CStrId_t_SetString_005FDD60(AsString(&self->command0.textKey), "text");
    self->command1.x = 0.5f;
    self->command1.y = 0.5f;
    self->command0.x = 0.6f;
    self->command0.y = 0.6f;
    self->selectedItem = nullptr;
    return self;
}

// Starts the current gesture of the execution tutorial. With advance set it counts as one more
// repetition: after three the next gesture follows, and the hud's three buttons show how far the
// player is. Gesture 6 is left out.
// @fn 0x005947A0 void(ecx,s0:b)
extern "C" void ExecutionTutorial_t_NextGesture_005947A0(ExecutionTutorial_t* self, bool advance)
{
    if (advance && (uint32_t)self->repeatCount > 2) {
        self->gesture++;
        self->repeatCount = 0;
    }
    if (self->gesture == 6) {
        self->gesture = 7;
    }
    int32_t gesture = self->gesture;
    if (advance) {
        if (self->repeatCount == 0) {
            HudManager_t_ResetExecutionButtons_0055A220(HudManager_t_GetInstance_0041CD6C());
            for (int32_t i = 0; i < kTutorialButtonCount; i++) {
                HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), i, 0);
                HudManager_t_ShowExecutionButton_0055A200(HudManager_t_GetInstance_0041CD6C(), i, gesture);
            }
        }
        int32_t button = self->repeatCount;
        HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), button, 1);
    }

    ExecutionPrompt_t* prompt = &AT(ExecutionPrompt_t, self, 0x10);
    prompt->startTime = 0.0f;
    prompt->gesture = gesture;
    prompt->endTime = 0.0f;
    prompt->active = false;
    int32_t mouseGesture = ExecutionPrompt_t_GetGesture_005B5BF0(prompt);
    MouseGesture_t_SetGesture_005941B0(MouseGesture_t_GetInstance_00594420(), mouseGesture);
    AT(bool, self, 0x20) = true;  // (?) the gesture is running
    if (advance) {
        self->repeatCount++;
    }
}
