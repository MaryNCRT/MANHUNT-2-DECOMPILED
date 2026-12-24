// Menu items of the front end, third part: laying out the words and lines of a FlexText, the
// base item (constructor, mouse tests, alignment), and the items for pictures, saved games,
// sliders, switches, commands with an argument and the list of display modes.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/DisplayMode_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FlexTextPart_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SaveSlot_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_AutoSave.h"
#include "mh2/classes/neo_Command.h"
#include "mh2/classes/neo_DeleteGame.h"
#include "mh2/classes/neo_FlexText.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_LoadGame.h"
#include "mh2/classes/neo_Picture.h"
#include "mh2/classes/neo_Save.h"
#include "mh2/classes/neo_SaveAndRun.h"
#include "mh2/classes/neo_SingleListBox.h"
#include "mh2/classes/neo_Slider.h"
#include "mh2/classes/neo_Switch.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

// A word of a FlexText: the characters from `start` up to `end` of one of its parts.
// A forced line break has -1 in all three numbers, and its width is never set.
struct FlexTextWord {
    int32_t part;
    int32_t start;
    int32_t end;
    float width;
};
MH2_SIZE(FlexTextWord, 0x10);

// One line of a FlexText after its words have been laid out.
struct FlexTextLine {
    int32_t firstWord;
    int32_t endWord;
    bool endsParagraph;
    uint8_t unk_9[3];
    float wordsWidth;  // without the spaces between the words
};
MH2_SIZE(FlexTextLine, 0x10);

enum {
    kLineBreak = -1,         // FlexTextWord start
    kAlignJustify = 3,       // FlexText verticalAlign
    kMaxPartChars = 0x200,
    kMaxWords = 0x80,
    kMaxLines = 12,

    // neo_Item align
    kAlignLeft = 0,
    kAlignMiddle = 1,
    kAlignRight = 2,

    // neo_Item type
    kItemTypeSaveAndRun = 5,
    kItemTypeSave = 7,
    kItemTypeSliderBrightness = 10,

    // SaveSlot_t status
    kSlotEmpty = 1,
    kSlotCorrupt = -1,

    // CLoadSave state
    kLoadSaveState21 = 0x21,  // the game has been saved
    kLoadSaveState32 = 0x32,  // the operation is done
    kLoadSaveState3B = 0x3B,  // the save system was left: the menu goes to the "loadsave" page

    // CLoadSave operation
    kOperationAutoSave = 3,
    kOperationSave = 4,
    kOperationLoad = 5,
    kOperationDelete = 8,
    kOperationLoadCorrupt = 0x12,  // (?) asked for when the chosen slot is corrupt

    kMessageCorruptSlot = 0x16,  // SetMessageScreen
    kMessageDisplayMode = 0x37,  // asks whether to keep the new display mode (0054A170)

    kSoundMove = 1,
    kSoundAccept = 2,
    kSoundRefused = 3,

    kMouseLeft = 1,
    kInputButton4 = 4,  // (?) a new press of it holds the save back
};

// Byte offsets of the virtual functions used here.
enum {
    ITEM_GET_WIDTH = 0x20,
    ITEM_SET_X = 0x24,
    SWITCH_ON_CHANGE = 0x2C,
    FLEXTEXT_GET_PART_TEXT = 0x30,
};

extern "C" {
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
uint32_t TextStyle_t_GetTextColour_0040FA36();
int32_t GetFrontendMode_004103A7();
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
int32_t IsLeftMouseButtonDown_0048FC10();
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
int32_t FindLevelIndexByName_004CFA50(const char* name);
void CentredToScreen_0053E0D0(Vec2* point);
void SetLevelAndRefresh_0053E2E0(int32_t level);
void QueueFrontendCallback2_0053E390(void* callback);
float GetFontHeight_0053EC60(int32_t font, float scale);
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
void ReturnToFrontend_00541E60();
float MeasureText_00543340(const wchar16* text, int32_t start, int32_t end, float scale, int32_t font, bool scaleForLanguage,
                           bool plainWidth);
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
void PrintText_00544180(const wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font,
                        bool scaleForLanguage);
const wchar16* BuildLevelTitle_00547510(int32_t level);
void ResumeMenuAudio_005476D0();
int32_t Menu_Left_00548B80();
int32_t Menu_Right_00548C30();
int32_t Menu_Accept_00548DE0();
int32_t SetMessageScreen_00549490(int32_t screen);
float FlexText_MeasureLine_00558AE0(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount, int32_t index, float spaceWidth);
float FlexText_GetTextHeight_00558CD0(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount, float lineHeight);
const Vec2* TextStyle_t_GetTextScale_0055BD30();
int32_t TextStyle_t_GetTextFont_0055BD80();
void Item_DrawSelectionBox_0055C150(const wchar16* text, float x, float y, float scaleX, float scaleY, uint32_t red,
                                    uint32_t green, uint32_t blue, uint32_t alpha, int32_t font, word_t unused);
bool Item_IsSelectable_0055C6C0(neo_Item* self);
String_t* Command_GetArgument_0055D210(String_t* result, String_t* command);
bool LoadGame_UpdateLoadState_0055D7A0();
void* LoadGame_Ctor_0055EA80(void* memory);
const String_t* MenuManager_t_GetSavePageName_00561BD0();
bool MenuManager_t_IsCurrentPage_005623F0(MenuManager_t* self, const String_t* name);
bool MenuManager_t_IsPreviousPage_00562480(MenuManager_t* self, const String_t* name);
void MenuManager_t_SetOptionValue_00562630(MenuManager_t* self, const String_t* name, word_t value);
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
void* MenuManager_t_FindTexture_005626C0(const String_t* name);
void MenuManager_t_SetNoiseLayersEnabled_00562A80(MenuManager_t* self, bool enabled);
void MenuManager_t_RealignPages_00562AB0(MenuManager_t* self);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
const wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void Settings_t_SetLanguage_0056C0A0(Settings_t* self, word_t language);
int32_t CLoadSave_GetSlotLastLevel_0056C6A0(CLoadSave* self, int32_t slot);
void InputState_t_ConsumeButtons_0056F390(InputState_t* self);
void* Mem_Alloc_00580ED0(uint32_t size);
bool EntityShadowManager_CreateTextures_005BF5C0(EntityShadowManager* self);
bool IsFullViewWindow_005C3BC0();
word_t SetPaused_005C3BD0(word_t paused);
bool ReturnFalse_005D13C0();
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
int32_t String_t_IndexOf_005FDB80(String_t* self, char c);
char* String_t_Find_005FDBB0(String_t* self, const char* what);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool CVideo_t_SetPendingMode_00606DD0(int32_t width, int32_t height, int32_t refreshRate, int32_t multisample);
uint32_t CVideo_t_GetMultisampleMode_00606EA0(uint32_t index);
void _wassert_00616F0C(const char16_t* message, const char16_t* file, uint32_t line);

extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t vt_neo_SaveAndRun_00664F54[];
extern uint8_t vt_neo_Save_006652D8[];

extern const char* g_LineFeedKey_006A6030;  // "~LF~"
extern const wchar16 g_Space_006A6034[];    // " "
extern int32_t g_FixedPictureAlpha_006A7390;
extern int32_t g_FixedPictureShade_006A7394;  // red, green and blue
extern int32_t g_InputEnabled_006B17C4;
extern float g_PrintScaleY_0075B644;
extern int32_t g_0075B718;  // set when a level was picked
extern int32_t g_0075C9C4;  // (?) set when the menu closes after a save
extern float g_SelectionOffsetLeft_0075F0D8;  // SELECTION_OFFSET of the menu files
extern float g_SelectionOffsetTop_0075F0DC;
extern float g_SelectionOffsetRight_0075F0E0;
extern float g_SelectionOffsetBottom_0075F0E4;
extern int32_t g_SelectedDisplayMode_0075F0E8;  // index into the resolution list
extern bool g_NewGameSaveStarted_0075F0F0;
extern bool g_SaveOperationActive_0075F0F2;
extern int32_t g_SaveAccepted_0075F0F4;  // a save was asked for and has not been started yet
extern bool g_DeleteOperationActive_0075F0F8;
extern bool g_CanSave_0075F758;  // (?) the in-game menu may offer to save
extern CText g_GlobalText_0075FC9C;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern Settings_t g_Settings_007604C8;
extern CLoadSave g_LoadSave_007605F0;
extern uint32_t g_MouseButtons_0076BE6C;  // bit 0 left button
extern InputState_t g_InputState_0076BE7C;
}
// @abi 0x00403076 eax()
// @abi 0x0040FA36 eax()
// @abi 0x004103A7 eax()
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0048FC10 eax()
// @abi 0x004C5540 void(s0,s1)
// @abi 0x004CFA50 eax(s0)
// @abi 0x0053E0D0 void(s0)
// @abi 0x0053E2E0 void(s0)
// @abi 0x0053E390 void(s0)
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x00543340 st0(s0,s1,s2,s3,s4,s5:b,s6:b)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x00547510 eax(s0)
// @abi 0x005476D0 void()
// @abi 0x00548B80 eax()
// @abi 0x00548C30 eax()
// @abi 0x00548DE0 eax()
// @abi 0x00549490 eax(s0)
// @abi 0x00558AE0 st0(ecx,s0,s1,s2,s3)
// @abi 0x00558CD0 st0(ecx,s0,s1,s2)
// @abi 0x0055BD30 eax()
// @abi 0x0055BD80 eax()
// @abi 0x0055C150 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10)
// @abi 0x0055C6C0 al(ecx)
// @abi 0x0055D210 eax(s0,s1)
// @abi 0x0055D7A0 al()
// @abi 0x0055EA80 eax(ecx)
// @abi 0x00561BD0 eax()
// @abi 0x005623F0 al(ecx,s0)
// @abi 0x00562480 al(ecx,s0)
// @abi 0x00562630 void(ecx,s0,s1)
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x005626C0 eax(s0)
// @abi 0x00562A80 void(ecx,s0:b)
// @abi 0x00562AB0 void(ecx)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562DF0 eax()
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056C0A0 void(ecx,s0)
// @abi 0x0056C6A0 eax(ecx,s0)
// @abi 0x0056F390 void(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x005BF5C0 al(ecx)
// @abi 0x005C3BC0 al()
// @abi 0x005C3BD0 eax(s0)
// @abi 0x005D13C0 al()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDB80 eax(ecx,s0:b)
// @abi 0x005FDBB0 eax(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00606DD0 al(s0,s1,s2,s3)
// @abi 0x00606EA0 eax(s0)
// @abi 0x00616F0C void(s0,s1,s2)

// The headers give a string object's first word only (its text pointer).
template <class T> static inline String_t* AsString(T* field) { return (String_t*)field; }

static inline neo_Item* Choices(neo_Switch* self) { return (neo_Item*)self->choices; }

static inline int32_t SlotStatus(int32_t slot) { return (&AT(SaveSlot_t, g_LoadSave_007605F0.slots, 8))[slot].status; }

static inline bool IsLeftMouseDown() { return g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & kMouseLeft) != 0; }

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

// Gives the item the text colour of the current style (red, green, blue and alpha in one word).
static inline void SetStyleColour(neo_Item* item) { AT(uint32_t, &item->red, 0) = TextStyle_t_GetTextColour_0040FA36(); }

// Hands an operation on a saved game to the save system.
static inline void RequestOperation(int32_t slot, int32_t operation)
{
    g_LoadSave_007605F0.slot = slot;
    g_LoadSave_007605F0.operation = operation;
}

// The number after the '_' of the item's menu file word, such as "slot_3".
// Original quirk: the length is not checked, more than seven characters overrun the buffer.
static inline int32_t ParseSlotNumber(String_t* word)
{
    char digits[8];
    int32_t digitCount = 0;
    int32_t separator = String_t_IndexOf_005FDB80(word, '_');
    for (const char* c = word->text + separator + 1; *c != '\0'; c++) {
        digits[digitCount++] = *c;
    }
    digits[digitCount] = '\0';
    return atoi(digits);
}

// The multisample mode of the antialiasing setting, 0 if it is off.
static inline int32_t SelectedMultisampleMode()
{
    if (g_Settings_007604C8.antialiasing <= 0) {
        return 0;
    }
    return (int32_t)CVideo_t_GetMultisampleMode_00606EA0((uint32_t)(g_Settings_007604C8.antialiasing - 1));
}

// Finds and measures the words of all parts and returns how many there are.
// Original quirk: the capacity is ignored.
// @fn 0x00558800 eax(ecx,s0,s1)
extern "C" int32_t FlexText_SplitWords_00558800(neo_FlexText* self, FlexTextWord* words, int32_t capacity)
{
    (void)capacity;
    FlexTextPart_t* parts = &AT(FlexTextPart_t, self, 0x80);
    wchar16 buffer[kMaxPartChars];
    const wchar16* text = nullptr;  // of the current part
    int32_t part = 0;
    int32_t position = 0;
    int32_t wordCount = 0;
    bool inWord = false;

    while (part < self->partCount) {
        FlexTextWord* word = &words[wordCount];
        if (text == nullptr) {
            if (strcmp(parts[part].key, g_LineFeedKey_006A6030) == 0) {
                word->end = kLineBreak;
                word->start = kLineBreak;
                word->part = kLineBreak;
                wordCount++;
                part++;
            } else {
                text = CallThis<const wchar16*>(VFUNC(self, FLEXTEXT_GET_PART_TEXT), self, &parts[part], &buffer[0], (int32_t)kMaxPartChars);
                position = 0;
                if (text == nullptr) {
                    part++;
                }
            }
            continue;
        }

        wchar16 c = text[position];
        bool isSeparator = c == ' ' || c == 0;
        if (!inWord && !isSeparator) {
            inWord = true;
            word->part = part;
            word->start = position;
        } else if (inWord && isSeparator) {
            word->end = position;
            g_PrintScaleY_0075B644 = self->scaleY;
            inWord = false;
            word->width = MeasureText_00543340(text, word->start, word->end, self->scaleX, self->font, true, false);
            wordCount++;
        }
        if (c == 0) {
            part++;
            text = nullptr;
        }
        position++;
    }
    return wordCount;
}

// Distributes the words over lines no wider than the box and returns the number of lines.
// Original quirks: the capacity is ignored, and the width of a line break, which nobody sets,
// takes part in the test for a full line.
// @fn 0x005589D0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t FlexText_BreakLines_005589D0(neo_FlexText* self, FlexTextLine* lines, int32_t capacity, float spaceWidth,
                                                const FlexTextWord* words, int32_t wordCount)
{
    (void)capacity;
    if (wordCount <= 0) {
        return 0;
    }
    float lineWidth = words[0].width;
    int32_t lineCount = 0;
    bool lineOpen = false;
    for (int32_t i = 0; i < wordCount; i++) {
        const FlexTextWord* word = &words[i];
        FlexTextLine* line = &lines[lineCount];
        bool isBreak = word->start == kLineBreak;
        if (!lineOpen) {
            if (!isBreak) {
                line->firstWord = i;
                line->wordsWidth = word->width;
                lineOpen = true;
                lineWidth = word->width;
            }
            continue;
        }
        bool isFull = (double)lineWidth + spaceWidth + word->width >= self->boxWidth;
        if (!isBreak && !isFull) {
            lineWidth = (float)((double)word->width + spaceWidth + lineWidth);
            line->wordsWidth = line->wordsWidth + word->width;
            continue;
        }
        line->endWord = i;
        line->endsParagraph = isBreak;
        lineCount++;
        lineOpen = false;
        if (isFull) {
            i--;  // the word starts the next line
        }
    }
    if (lineOpen) {
        lines[lineCount].endWord = wordCount;
        lines[lineCount].endsParagraph = false;
        lineCount++;
    }
    return lineCount;
}

// The font's height, or for a vertically justified text the line height that makes the lines
// fill the box.
// @fn 0x00558B60 st0(ecx,s0,s1)
extern "C" float FlexText_GetLineHeight_00558B60(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount)
{
    float fontHeight = GetFontHeight_0053EC60(self->font, self->scaleY);
    if (self->verticalAlign != kAlignJustify) {
        return fontHeight;
    }
    float advances = 0.0f;
    for (int32_t i = 0; i < lineCount - 1; i++) {
        advances = (lines[i].endsParagraph ? self->extraParagraphHeight : self->intraParagraphHeight) + advances;
    }
    return (float)(((double)self->boxHeight - fontHeight) / advances);  // infinite for a single line
}

// Size of the text after it has been laid out.
// @fn 0x00558D90 eax(ecx,s0)
extern "C" Vec2* FlexText_Measure_00558D90(neo_FlexText* self, Vec2* size)
{
    FlexTextWord words[kMaxWords];
    FlexTextLine lines[kMaxLines];
    int32_t wordCount = FlexText_SplitWords_00558800(self, words, kMaxWords);
    float spaceWidth = GetTextWidth_00543F30(g_Space_006A6034, self->scaleX, self->font, true);
    int32_t lineCount = FlexText_BreakLines_005589D0(self, lines, kMaxLines, spaceWidth, words, wordCount);
    float lineHeight = FlexText_GetLineHeight_00558B60(self, lines, lineCount);
    size->x = 0.0f;
    size->y = 0.0f;
    size->y = FlexText_GetTextHeight_00558CD0(self, lines, lineCount, lineHeight);
    for (int32_t i = 0; i < lineCount; i++) {
        float lineWidth = FlexText_MeasureLine_00558AE0(self, lines, lineCount, i, spaceWidth);
        if (lineWidth > size->x) {
            size->x = lineWidth;
        }
    }
    return size;
}

// Starts the automatic save, waits for it to end, and leaves the page: for the next page, or out
// of the menu if the game was saved. The check in front of the save always fails in this
// version, so the item goes straight to the "fail" page.
// @fn 0x005591B0 void(ecx)
extern "C" void AutoSave_Update_005591B0(neo_AutoSave* self)
{
    if (self->saving) {
        if (g_LoadSave_007605F0.state != kLoadSaveState21) {
            MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->nextPageName), 1);
            self->saving = false;
            return;
        }
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "ingame completed save");
        bool isSavedPage = MenuManager_t_IsCurrentPage_005623F0(MenuManager_t_GetInstance_00562DF0(), &pageName);
        String_t_Dtor_005FDB40(&pageName);
        if (isSavedPage) {
            g_0075C9C4 = 1;
        }
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
        SetPaused_005C3BD0(0);
        self->saving = false;
        return;
    }
    if (!ReturnFalse_005D13C0()) {
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->failPageName), 1);
        return;
    }
    if (ReturnFalse_005D13C0()) {
        g_LoadSave_007605F0.operation = kOperationAutoSave;
        self->saving = true;
        return;
    }
    MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->nextPageName), 1);
}

// The constructor of the base class of all menu items. Scale and font come from the current
// text style.
// @fn 0x0055C040 eax(ecx)
extern "C" neo_Item* Item_Ctor_0055C040(neo_Item* self)
{
    String_t* textKey = AsString(&self->textKey);
    String_t* pictureName = AsString(&self->pictureName);

    self->vtable = (void**)vt_neo_Item_00663E14;
    String_t_String_t_005FDA60(AsString(&self->name));
    String_t_String_t_005FDA60(textKey);
    self->x = 0.0f;
    self->y = 0.0f;
    self->scaleX = 0.0f;
    self->scaleY = 0.0f;
    self->pageOffsetX = 0.0f;
    self->pageOffsetY = 0.0f;
    String_t_String_t_005FDA60(pictureName);
    self->pictureX = 0.0f;
    self->pictureY = 0.0f;
    self->pictureWidth = 0.0f;
    self->pictureHeight = 0.0f;
    self->hidden = false;
    self->blue = 235;
    self->alpha = 235;
    self->green = 235;
    self->red = 235;

    CStrId_t_SetString_005FDD60(textKey, "");
    self->x = 0.0f;
    self->y = 0.0f;
    const Vec2* scale = TextStyle_t_GetTextScale_0055BD30();
    self->scaleX = scale->x;
    self->scaleY = scale->y;
    self->pageOffsetX = 0.0f;
    self->pageOffsetY = 0.0f;
    self->alignCaptured = false;
    self->align = kAlignMiddle;
    self->fade = 1.0f;
    self->alignX = 0.5f;
    self->font = TextStyle_t_GetTextFont_0055BD80();
    self->selected = false;
    AT(int32_t, self, 0x68) = 16;  // handed to Item_DrawSelectionBox, which ignores it
    self->selectionBoxColour[3] = 200;
    self->selectionBoxColour[2] = 200;
    self->selectionBoxColour[1] = 200;
    self->selectionBoxColour[0] = 200;
    self->selectable = true;
    self->texture = nullptr;

    CStrId_t_SetString_005FDD60(pictureName, "");
    self->pictureX = 0.0f;
    self->pictureY = 0.0f;
    self->pictureWidth = 1.0f;
    self->pictureHeight = 1.0f;
    self->pictureAlpha = 255;
    self->pictureBlue = 255;
    self->pictureGreen = 255;
    self->pictureRed = 255;
    self->type = 0;
    self->hidden = false;
    self->drawSelectionBox = true;
    return self;
}

// True if the point is at the height of the item's text, wherever it is from left to right.
// The brightness slider has a fixed range instead.
// @fn 0x0055C210 al(ecx,s0)
extern "C" bool Item_IsMouseOverRow_0055C210(neo_Item* self, const Vec2* point)
{
    if (self->type == kItemTypeSliderBrightness) {
        return !(point->y < 0.2f) && !(point->y > 0.45f);
    }
    float top = self->y - g_SelectionOffsetTop_0075F0DC;
    const wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, self->textKey, nullptr);
    GetTextWidth_00543F30(text, self->scaleX, self->font, true);  // the width is not used
    float height = (float)((double)GetFontHeight_0053EC60(self->font, self->scaleY) + g_SelectionOffsetTop_0075F0DC +
                           g_SelectionOffsetBottom_0075F0E4);
    if (top > point->y) {
        return false;
    }
    float bottom = height + top;
    return !(bottom < point->y);
}

// True if the point is on the item's text or the selection box around it.
// @fn 0x0055C2F0 al(ecx,s0)
extern "C" bool Item_IsMouseOver_0055C2F0(neo_Item* self, const Vec2* point)
{
    float left = self->x - g_SelectionOffsetLeft_0075F0D8;
    float top = self->y - g_SelectionOffsetTop_0075F0DC;
    const wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, self->textKey, nullptr);
    float width = (float)((double)GetTextWidth_00543F30(text, self->scaleX, self->font, true) + g_SelectionOffsetLeft_0075F0D8 +
                          g_SelectionOffsetRight_0075F0E0);
    float height = (float)((double)GetFontHeight_0053EC60(self->font, self->scaleY) + g_SelectionOffsetTop_0075F0DC +
                           g_SelectionOffsetBottom_0075F0E4);
    if (left > point->x || top > point->y) {
        return false;
    }
    float right = width + left;
    if (right < point->x) {
        return false;
    }
    float bottom = height + top;
    return !(bottom < point->y);
}

// Moves the item so that its left end, middle or right end is at x. The first call's position
// and alignment are kept and used by all later ones, whatever they pass.
// @fn 0x0055C5B0 void(ecx,s0,s1,s2)
extern "C" void Item_Align_0055C5B0(neo_Item* self, float x, int32_t align, word_t widthArg)
{
    float width = CallThis<float>(VFUNC(self, ITEM_GET_WIDTH), self, widthArg);
    if (self->alignCaptured) {
        x = self->alignX;
        align = self->align;
    } else {
        self->alignX = x;
        self->align = align;
        self->alignCaptured = true;
    }
    switch (align) {
    case kAlignLeft:
        CallThis<void>(VFUNC(self, ITEM_SET_X), self, x);
        break;
    case kAlignMiddle:
        CallThis<void>(VFUNC(self, ITEM_SET_X), self, (float)(x - (double)width * 0.5));
        break;
    case kAlignRight:
        CallThis<void>(VFUNC(self, ITEM_SET_X), self, (float)(x - width));
        break;
    default:
        break;
    }
}

// Draws the picture, moved by its drift or by the page's offset. The picture of the controller
// follows neither, and moves a little to the left outside the full view window.
// @fn 0x0055CAC0 void(ecx)
extern "C" void Picture_Render_0055CAC0(neo_Picture* self)
{
    if (self->hidden) {
        return;
    }
    String_t* pictureName = AsString(&self->pictureName);
    if (!String_t_Equals_005FDA80(pictureName, "")) {
        MenuManager_t_GetInstance_00562DF0();  // the lookup is a member function but uses no fields
        self->texture = MenuManager_t_FindTexture_005626C0(pictureName);
    }
    if (self->texture == nullptr) {
        return;
    }

    int32_t red = self->pictureRed;
    int32_t green = self->pictureGreen;
    int32_t blue = self->pictureBlue;
    int32_t alpha = self->pictureAlpha;
    if (self->fixedColour) {
        red = green = blue = g_FixedPictureShade_006A7394;
        alpha = g_FixedPictureAlpha_006A7390;
    }

    float x;
    float y;
    if (self->drifting) {
        x = (float)((double)self->driftX * self->driftScale * self->driftAmount + self->pictureX);
        y = (float)((double)self->driftY * self->driftScale * self->driftAmount + self->pictureY);
    } else {
        x = self->pictureX + self->pageOffsetX;
        y = self->pictureY + self->pageOffsetY;
    }
    if (String_t_Find_005FDBB0(pictureName, "MH2_controller") != nullptr) {
        float offset = 0.0f;
        if (!IsFullViewWindow_005C3BC0()) {
            offset = -0.06f;
        }
        x = offset + self->pictureX;
        y = self->pictureY;
    }
    CIm_t_DrawSprite_0042041B(x, y, self->pictureWidth, self->pictureHeight, red, green, blue, alpha, self->texture, true, 0, 0);
}

// Draws the name of the level in the item's save slot, or that the slot is empty or corrupt.
// @fn 0x0055D4D0 void(ecx)
extern "C" void SaveAndRun_Render_0055D4D0(neo_SaveAndRun* self)
{
    const wchar16* text;
    int32_t status = SlotStatus(self->slot);
    if (status == kSlotCorrupt) {
        text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "CRPT_D", nullptr);
    } else if (status == kSlotEmpty) {
        text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "EMPTY", nullptr);
    } else {
        int32_t level = CLoadSave_GetSlotLastLevel_0056C6A0(&g_LoadSave_007605F0, self->slot);
        text = BuildLevelTitle_00547510(level == -1 ? 0 : level);
    }
    float x = self->x + self->pageOffsetX;
    float y = self->y + self->pageOffsetY;
    GetFrontendMode_004103A7();  // the answer is not used

    if (self->selected) {
        SetTextColour_0053F490(0, 0, 0, 255);
        if (self->drawSelectionBox) {
            const uint8_t* colour = self->selectionBoxColour;
            Item_DrawSelectionBox_0055C150(text, x, y, self->scaleX, self->scaleY, colour[0], colour[1], colour[2], colour[3],
                                           self->font, AT(uint32_t, self, 0x68));
        }
    } else if (Item_IsSelectable_0055C6C0(self)) {
        SetTextColour_0053F490(self->red, self->green, self->blue, self->alpha);
    } else {
        const double dimmed = 0.3f;
        SetTextColour_0053F490((int32_t)(self->red * dimmed), (int32_t)(self->green * dimmed), (int32_t)(self->blue * dimmed), self->alpha);
    }
    PrintText_00544180(text, x, y, self->scaleX, self->scaleY, 0.0f, self->font, true);
}

// Asks for the game to be saved in the item's slot when it is accepted or clicked, once the
// button is no longer newly pressed. After the save it returns to the page the save menu was
// opened from, or closes the menu.
// @fn 0x0055D670 void(ecx)
extern "C" void Save_Update_0055D670(neo_Save* self)
{
    int32_t state = g_LoadSave_007605F0.state;
    if (state == kLoadSaveState21 || state == kLoadSaveState32) {
        MenuManager_t_GetInstance_00562DF0();  // the name's getter is a member function but uses no fields
        const String_t* savePageName = MenuManager_t_GetSavePageName_00561BD0();
        if (MenuManager_t_IsPreviousPage_00562480(MenuManager_t_GetInstance_00562DF0(), savePageName)) {
            MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
            MenuManager_t_OpenPageByName_00562B00(menu, MenuManager_t_GetSavePageName_00561BD0(), 1);
            MenuManager_t_SetNoiseLayersEnabled_00562A80(menu, true);
            return;
        }
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "ingame completed save");
        bool isSavedPage = MenuManager_t_IsCurrentPage_005623F0(MenuManager_t_GetInstance_00562DF0(), &pageName);
        String_t_Dtor_005FDB40(&pageName);
        if (isSavedPage) {
            MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
            g_0075C9C4 = 1;
            SetPaused_005C3BD0(0);
        }
        return;
    }

    if (Menu_Accept_00548DE0() != 0 || IsLeftMouseDown()) {
        g_SaveAccepted_0075F0F4 = 1;
    }
    bool newlyPressed = g_InputEnabled_006B17C4 != 0 && (g_InputState_0076BE7C.heldButtons & kInputButton4) == 0 &&
                        (g_InputState_0076BE7C.buttons & kInputButton4) != 0;
    if (newlyPressed || g_SaveAccepted_0075F0F4 == 0) {
        return;
    }
    g_SaveAccepted_0075F0F4 = 0;
    RequestOperation(self->slot, kOperationSave);
    g_NewGameSaveStarted_0075F0F0 = true;
}

// Asks for the game in the item's slot to be loaded when it is accepted or clicked.
// @fn 0x0055D8D0 void(ecx)
extern "C" void LoadGame_Update_0055D8D0(neo_LoadGame* self)
{
    if (!LoadGame_UpdateLoadState_0055D7A0()) {
        return;
    }
    if (Menu_Accept_00548DE0() == 0 && !IsLeftMouseDown()) {
        return;
    }
    InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
    int32_t status = SlotStatus(self->slot);
    if (status == kSlotEmpty) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundRefused, -1.0f);
        return;
    }
    if (status == kSlotCorrupt) {
        g_SaveOperationActive_0075F0F2 = true;
        RequestOperation(self->slot, kOperationLoadCorrupt);
        SetMessageScreen_00549490(kMessageCorruptSlot);
        return;
    }
    if (IsLeftMouseDown()) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
    }
    g_SaveOperationActive_0075F0F2 = true;
    RequestOperation(self->slot, kOperationLoad);
}

// Asks for the game in the item's slot to be deleted when it is accepted or clicked.
// @fn 0x0055D9C0 void(ecx)
extern "C" void DeleteGame_Update_0055D9C0(neo_DeleteGame* self)
{
    if (g_LoadSave_007605F0.state == kLoadSaveState3B) {
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "loadsave");
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &pageName, 1);
        String_t_Dtor_005FDB40(&pageName);
        return;
    }
    if (g_DeleteOperationActive_0075F0F8) {
        g_DeleteOperationActive_0075F0F8 = false;
        g_LoadSave_007605F0.state = 0;
        return;
    }
    if (Menu_Accept_00548DE0() == 0 && !IsLeftMouseDown()) {
        return;
    }
    if (SlotStatus(self->slot) == kSlotEmpty) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundRefused, -1.0f);
        return;
    }
    if (IsLeftMouseDown()) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
    }
    g_DeleteOperationActive_0075F0F8 = true;
    RequestOperation(self->slot, kOperationDelete);
}

// Stores the slider's value in the option it is named after. "antialiasing" and "shadows" also
// take effect in the renderer.
// @fn 0x0055DE90 void(ecx)
extern "C" void Slider_Apply_0055DE90(neo_Slider* self)
{
    String_t* name = AsString(&self->name);
    int32_t value = (int32_t)self->value;
    MenuManager_t_SetOptionValue_00562630(MenuManager_t_GetInstance_00562DF0(), name, value);

    Settings_t& settings = g_Settings_007604C8;
    if (String_t_Equals_005FDA80(name, "antialiasing")) {
        int32_t multisample = SelectedMultisampleMode();
        CVideo_t_SetPendingMode_00606DD0((int32_t)(int64_t)settings.screenWidth, (int32_t)(int64_t)settings.screenHeight,
                                         settings.refreshRate, multisample);
        settings.multisampleType = multisample;
    } else if (String_t_Equals_005FDA80(name, "shadows")) {
        if (settings.shadows <= 2) {
            settings.shadowMapSize = 256;
        } else {
            settings.shadowMapSize = settings.shadows == 3 ? 512 : 1024;
        }
        EntityShadowManager_CreateTextures_005BF5C0(EntityShadowManager_GetInstance_00403076());
    }
}

// Selects the previous or next choice with left and right (going round at the ends), or the one
// that is clicked.
// @fn 0x0055E340 void(ecx)
extern "C" void Switch_Update_0055E340(neo_Switch* self)
{
    self->changed = false;
    if (Menu_Left_00548B80() != 0) {
        CallThis<void>(VFUNC(self, SWITCH_ON_CHANGE), self);  // original quirk: called before the change
        cDMAudio_PlayFrontEndSound_004C5540(kSoundMove, -1.0f);
        self->selectedIndex--;
        if (self->selectedIndex < 0) {
            self->selectedIndex = self->choiceCount - 1;
        }
    } else if (Menu_Right_00548C30() != 0) {
        CallThis<void>(VFUNC(self, SWITCH_ON_CHANGE), self);
        cDMAudio_PlayFrontEndSound_004C5540(kSoundMove, -1.0f);
        self->selectedIndex++;
        if (self->selectedIndex == self->choiceCount) {
            self->selectedIndex = 0;
        }
    }

    Vec2 mouse;
    mouse.x = g_InputState_0076BE7C.mouseX;
    mouse.y = g_InputState_0076BE7C.mouseY;
    CentredToScreen_0053E0D0(&mouse);
    for (int32_t i = 0; i < self->choiceCount; i++) {
        if (Choices(self) == nullptr) {
            continue;
        }
        neo_Item* choice = &Choices(self)[i];
        if (Item_IsSelectable_0055C6C0(choice) && Item_IsMouseOver_0055C2F0(choice, &mouse) && IsLeftMouseButtonDown_0048FC10() != 0) {
            if (self->selectedIndex != i) {
                CallThis<void>(VFUNC(self, SWITCH_ON_CHANGE), self);
            }
            self->selectedIndex = i;
            cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
        }
    }

    for (int32_t i = 0; i < self->choiceCount; i++) {
        Choices(self)[i].selected = false;
    }
    Choices(self)[self->selectedIndex].selected = true;
}

// Makes the items of the choices, at positions relative to the switch.
// @fn 0x0055E7F0 void(ecx,s0,s1,s2,s3)
extern "C" void Switch_CreateChoices_0055E7F0(neo_Switch* self, int32_t count, const Vec2* positions, const String_t* textKeys, int32_t selected)
{
    self->selectedIndex = selected;
    self->choiceCount = count;

    // new neo_Item[count]: the number of elements is stored in front of the array, and a size that
    // overflows asks for the largest one.
    const uint32_t kItemSize = 0x78;
    uint64_t size = (uint64_t)(uint32_t)count * kItemSize;
    size = (size > 0xFFFFFFFFu ? 0xFFFFFFFFu : size) + 4;
    int32_t* header = (int32_t*)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
    neo_Item* choices = nullptr;
    if (header != nullptr) {
        choices = (neo_Item*)(header + 1);
        *header = count;
        VectorConstructorIterator_004149D0(choices, kItemSize, count, (void*)Item_Ctor_0055C040);
    }
    self->choices = choices;

    const char* const names[3] = {"first", "second", "third"};
    for (int32_t i = 0; i < count; i++) {
        const char* name = i < 3 ? names[i] : "";
        CStrId_t_SetString_005FDD60(AsString(&Choices(self)[i].name), name);
        String_t_AssignString_005FDD40(AsString(&Choices(self)[i].textKey), &textKeys[i]);
        Vec2 position;
        position.x = positions[i].x + self->x;
        position.y = positions[i].y + self->y;
        neo_Item* choice = &Choices(self)[i];
        SetPosition(choice, &position);
        SetStyleColour(choice);
        choice->selected = i == selected;
        AT(int32_t, choice, 0x68) = 16;  // see Item_Ctor
        choice->selectionBoxColour[0] = 200;
        choice->selectionBoxColour[1] = 200;
        choice->selectionBoxColour[2] = 200;
        choice->selectionBoxColour[3] = 200;
    }
}

// Runs "load level(name)" or "setLanguage(name)". Changing the language also opens the page
// the command item names.
// @fn 0x0055F1A0 void(s0,s1)
extern "C" void Command_ExecuteWithArgument_0055F1A0(neo_Command* item, String_t* command)
{
    String_t argument;
    if (String_t_Find_005FDBB0(command, "load level") != nullptr) {
        Command_GetArgument_0055D210(&argument, command);
        int32_t level = FindLevelIndexByName_004CFA50(argument.text);
        // Original quirks: the message is built every time and never shown, and a long name overruns it.
        char message[128];
        sprintf(message, "Not able to load level with name: %s   open neoMenu.txt and search for this name", argument.text);
        SetLevelAndRefresh_0053E2E0(level);
        g_CanSave_0075F758 = false;
        g_SaveProfile_007604B0->replaying = true;
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
        ResumeMenuAudio_005476D0();
        QueueFrontendCallback2_0053E390((void*)ReturnToFrontend_00541E60);
        g_0075B718 = 0;
        String_t_Dtor_005FDB40(&argument);
    } else if (String_t_Find_005FDBB0(command, "setLanguage") != nullptr) {
        Command_GetArgument_0055D210(&argument, command);
        int32_t language = -1;
        if (String_t_Equals_005FDA80(&argument, "english")) {
            language = 0;
        } else if (String_t_Equals_005FDA80(&argument, "french")) {
            language = 2;
        } else if (String_t_Equals_005FDA80(&argument, "german")) {
            language = 1;
        } else if (String_t_Equals_005FDA80(&argument, "italian")) {
            language = 3;
        } else if (String_t_Equals_005FDA80(&argument, "spanish")) {
            language = 4;
        } else if (String_t_Equals_005FDA80(&argument, "russian")) {
            language = 6;
        }
        if (language != -1) {
            Settings_t_SetLanguage_0056C0A0(&g_Settings_007604C8, language);
        }
        MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
        MenuManager_t_RealignPages_00562AB0(menu);
        MenuManager_t_OpenPageByName_00562B00(menu, AsString(&item->targetPageName), 1);
        String_t_Dtor_005FDB40(&argument);
    }
}

// Switches to the display mode selected in the list, unless it is the current one.
// @fn 0x0055F670 void(ecx)
extern "C" void SingleListBox_Apply_0055F670(neo_SingleListBox* self)
{
    int32_t index = g_SelectedDisplayMode_0075F0E8;
    if (index < 0 || index >= self->modeCount) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x58);
    }
    DisplayMode_t mode = ((const DisplayMode_t*)self->modes)[index];
    int32_t multisample = SelectedMultisampleMode();

    Settings_t& settings = g_Settings_007604C8;
    float height = (float)(uint32_t)mode.height;
    if (settings.screenHeight == height && settings.screenWidth == (double)(uint32_t)mode.width && mode.refreshRate == settings.refreshRate) {
        return;
    }
    CVideo_t_SetPendingMode_00606DD0(mode.width, mode.height, mode.refreshRate, multisample);
    settings.screenWidth = (float)(uint32_t)mode.width;
    settings.refreshRate = mode.refreshRate;
    settings.screenHeight = height;
    SetMessageScreen_00549490(kMessageDisplayMode);
}

// Makes the item that saves in a slot and goes on. The slot is the number after the '_' of the
// item's menu file word.
// @fn 0x0055F770 eax(s0,s1,s2,s3)
extern "C" neo_SaveAndRun* SaveAndRun_Create_0055F770(const String_t* name, const Vec2* position, String_t* word, const String_t* string84)
{
    neo_SaveAndRun* item = (neo_SaveAndRun*)Mem_Alloc_00580ED0(0x8C);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_SaveAndRun_00664F54;
        item->slot = 0;
        String_t_String_t_005FDA60(AsString(&item->string7C));
        String_t_String_t_005FDA60(AsString(&item->string84));
        item->type = kItemTypeSaveAndRun;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetPosition(item, position);
    SetStyleColour(item);
    String_t_AssignString_005FDD40(AsString(&item->string84), string84);
    item->slot = ParseSlotNumber(word);
    return item;
}

// Makes the item that saves in a slot. The slot is the number after the '_' of the item's menu
// file word.
// @fn 0x0055F850 eax(s0,s1,s2,s3)
extern "C" neo_Save* Save_Create_0055F850(const String_t* name, const Vec2* position, String_t* word, const String_t* string84)
{
    neo_Save* item = (neo_Save*)Mem_Alloc_00580ED0(0x8C);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_SaveAndRun_00664F54;
        item->slot = 0;
        String_t_String_t_005FDA60(AsString(&item->string7C));
        String_t_String_t_005FDA60(AsString(&item->string84));
        item->vtable = (void**)vt_neo_Save_006652D8;
        item->type = kItemTypeSave;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetPosition(item, position);
    SetStyleColour(item);
    item->slot = ParseSlotNumber(word);
    String_t_AssignString_005FDD40(AsString(&item->string84), string84);
    return item;
}

// Makes the item that loads the game of a slot. The slot is the number after the '_' of the
// item's menu file word, which the item also keeps.
// @fn 0x0055F940 eax(s0,s1,s2,s3)
extern "C" neo_LoadGame* LoadGame_Create_0055F940(const String_t* name, const Vec2* position, const Vec2* scale, String_t* word)
{
    void* memory = Mem_Alloc_00580ED0(0x94);
    neo_LoadGame* item = memory != nullptr ? (neo_LoadGame*)LoadGame_Ctor_0055EA80(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetPosition(item, position);
    SetStyleColour(item);
    SetScaleIfGiven(item, scale);
    String_t_AssignString_005FDD40(&AT(String_t, item, 0x8C), word);
    item->slot = ParseSlotNumber(word);
    return item;
}
