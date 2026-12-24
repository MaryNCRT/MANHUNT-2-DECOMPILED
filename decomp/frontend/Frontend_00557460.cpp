// Menu items of the front end: text boxes (FlexText and the auto-save and goal boxes built on
// it), pictures, key bindings, sliders, commands and page links, with the text style names they
// are parsed from, plus the main page of the in-game menu.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/FlexTextPart_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextStyle_t.h"
#include "mh2/classes/neo_AutoSave.h"
#include "mh2/classes/neo_Command.h"
#include "mh2/classes/neo_DefaultSettingsPage.h"
#include "mh2/classes/neo_FlexText.h"
#include "mh2/classes/neo_GoalFlexText.h"
#include "mh2/classes/neo_IngameMainPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_KeyBinding.h"
#include "mh2/classes/neo_LinkToPage.h"
#include "mh2/classes/neo_Picture.h"
#include "mh2/classes/neo_SaveAndRun.h"
#include "mh2/classes/neo_Slider.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

// One line of a FlexText after its words have been laid out.
struct FlexTextLine {
    int32_t firstWord;
    int32_t endWord;
    bool endsParagraph;
    uint8_t unk_9[3];
    float wordsWidth;  // without the spaces between the words
};
MH2_SIZE(FlexTextLine, 0x10);

// A word of the menu files and the number it stands for.
struct NamedValue {
    const char* name;
    int32_t value;
};
MH2_SIZE(NamedValue, 0x8);

enum {
    kAlignJustify = 3,       // FlexText horizontalAlign
    kPartKey = 0,            // FlexTextPart_t kind
    kPartRawText = 1,
    kPartKeyChars = 12,
    kItemTypeAutoSave = 0x11,
    kGoalCount = 6,
    kActionCount = 54,
    kLanguageCount = 7,

    kLoadSaveState3B = 0x3B,  // (?) failed or cancelled: the menu goes to the "loadsave" page
    kRequestNewGameSave = 2,  // g_SaveRequest
    kRequestScanSlots = 6,

    kSoundAccept = 2,
};

// Byte offsets of the virtual functions used here.
enum {
    ITEM_SET_SELECTED = 0x10,
    ITEM_APPLY = 0x14,
    ITEM_REFRESH = 0x18,
};

extern "C" {
word_t Goals_RequestRefresh_0041CA06();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, uint32_t red, uint32_t green, uint32_t blue,
                               uint32_t alpha, void* texture, bool s9, int32_t s10, int32_t s11);
void ClearKeyStates_004B0180();
void SetCurrentLevelName_004B0510(int32_t level);
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
void CentredToScreen_0053E0D0(Vec2* point);
float GetFontHeight_0053EC60(int32_t font, float scale);
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
int32_t Menu_Accept_00548DE0();
int32_t Menu_Back_00548F30();
bool LayeredPage_StartTransition_00551530(neo_DefaultSettingsPage* self, int32_t transition);
neo_FlexText* FlexText_Ctor_00558600(void* memory);
void FlexText_Render_00558E80(neo_FlexText* self);
neo_GoalFlexText* GoalFlexText_Ctor_005593F0(void* memory);
neo_Item* Item_Ctor_0055C040(void* memory);
bool Item_IsMouseOver_0055C2F0(neo_Item* self, const Vec2* point);
neo_Picture* Picture_Ctor_0055CA00(void* memory);
neo_KeyBinding* KeyBinding_Ctor_0055D250(void* memory);
neo_Slider* Slider_Ctor_0055DBC0(void* memory);
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
void* MenuManager_t_FindTexture_005626C0(const String_t* name);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void Page_Dtor_00563AF0(neo_Page* self);
neo_Item* Page_FindItem_00564040(neo_Page* self, const String_t* name);
void Page_Render_005640C0(neo_Page* self);
void Page_SelectItemByName_005647E0(neo_Page* self, const String_t* name);
void Page_Update_00565E10(neo_Page* self);
void ResetLevelRecords_0056A3C0();
const wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
const wchar16* CText_GetMouseRightText_0056B7B0(CText* self);
void CMhGlobalData_ResetProfile_0056BFF0(CMhGlobalData* self, int32_t s0);
word_t CLoadSave_AreSlotsScanned_0056C490(CLoadSave* self);
void InputState_t_ConsumeButtons_0056F390(InputState_t* self);
void* Mem_Alloc_00580ED0(int32_t size);
void Mem_Free_00580EF0(void* memory);
void CopyWideN_0058A080(wchar16* dest, const wchar16* source, int32_t count);
word_t ClosePauseMenu_005C4590();
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
int32_t String_t_IndexOf_005FDB80(String_t* self, char c);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
String_t* String_t_AppendChar_005FE030(String_t* self, char c);

// Defined further down.
uint32_t TextStyle_t_GetTextColour_0040FA36();
bool Item_WasClicked_0055C660(neo_Item* self);

extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t vt_neo_AutoSave_00664AD8[];
extern uint8_t vt_neo_IngameMainPage_00664E74[];
extern uint8_t vt_neo_SaveAndRun_00664F54[];
extern uint8_t vt_neo_KeyBinding_00665120[];

extern const char* g_LineFeedKey_006A6030;  // "~LF~"
extern const char* g_ActionNames_006A71B8[];  // "ACTION_USE" ...
extern NamedValue g_VerticalAligns_006A7290[];
extern NamedValue g_HorizontalAligns_006A72B0[];
extern NamedValue g_TextEffects_006A72D0[];
extern TextStyle_t g_TextStyles_006A72E8[];
extern float g_KeyBoxWidthScales_006A73B8[];  // one for each language
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_CurrentFont_0075AD9C;
extern char g_GoalKeys_0075C7F0[][16];
extern bool g_0075CA04;  // (?) set once the new game save has gone through
extern float g_SelectionOffsetLeft_0075F0D8;  // SELECTION_OFFSET of the menu files
extern float g_SelectionOffsetTop_0075F0DC;
extern float g_SelectionOffsetRight_0075F0E0;
extern float g_SelectionOffsetBottom_0075F0E4;
extern int32_t g_TextStyleTop_0075F0EC;
extern bool g_NewGameSaveStarted_0075F0F0;
extern bool g_0075F0F1;  // (?) set by every SaveAndRun update
extern bool g_SaveOperationActive_0075F0F2;
extern bool g_CanSave_0075F758;  // (?) the in-game menu may offer to save
extern CText g_LevelText_0075FC88;
extern CText g_GlobalText_0075FC9C;
extern CMhGlobalData g_GlobalData_007604AC;
extern int32_t g_Language_007605DC;
extern CLoadSave g_LoadSave_007605F0;
extern int32_t g_SaveRequest_0076B304;
extern int32_t g_SaveSlot_0076B314;
extern uint32_t g_MouseButtons_0076BE6C;  // bit 0 left button
extern InputState_t g_InputState_0076BE7C;
}
// @abi 0x0041CA06 eax()
// @abi 0x0042041B eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x004B0180 void()
// @abi 0x004B0510 eax(s0)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x0053E0D0 void(s0)
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x00548DE0 eax()
// @abi 0x00548F30 eax()
// @abi 0x00551530 al(ecx,s0)
// @abi 0x00558600 eax(ecx)
// @abi 0x00558E80 void(ecx)
// @abi 0x005593F0 eax(ecx)
// @abi 0x0055C040 eax(ecx)
// @abi 0x0055C2F0 al(ecx,s0)
// @abi 0x0055CA00 eax(ecx)
// @abi 0x0055D250 eax(ecx)
// @abi 0x0055DBC0 eax(ecx)
// @abi 0x005622E0 void(ecx)
// @abi 0x005626C0 eax(s0)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562DF0 eax()
// @abi 0x00563AF0 void(ecx)
// @abi 0x00564040 eax(ecx,s0)
// @abi 0x005640C0 void(ecx)
// @abi 0x005647E0 void(ecx,s0)
// @abi 0x00565E10 void(ecx)
// @abi 0x0056A3C0 eax()
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056B7B0 eax(ecx)
// @abi 0x0056BFF0 eax(ecx,s0)
// @abi 0x0056C490 eax(ecx)
// @abi 0x0056F390 void(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0058A080 void(s0,s1,s2)
// @abi 0x005C4590 eax()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDB80 eax(ecx,s0:b)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FE030 eax(ecx,s0:b)

// The headers give a string object's first word only (its text pointer).
template <class T> static inline String_t* AsString(T* field) { return (String_t*)field; }

static inline FlexTextPart_t* Parts(neo_FlexText* self) { return &AT(FlexTextPart_t, self, 0x80); }

static inline bool IsLeftMouseDown() { return g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & 1) != 0; }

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

// The destructor of neo::Item, which the compiler put inside those of its subclasses.
static inline void DestroyItem(neo_Item* item)
{
    item->vtable = (void**)vt_neo_Item_00663E14;
    String_t_Dtor_005FDB40(AsString(&item->pictureName));
    String_t_Dtor_005FDB40(AsString(&item->textKey));
    String_t_Dtor_005FDB40(AsString(&item->name));
}

// Looks a word up in a table of names; 0 if it is not there.
static inline int32_t FindNamedValue(const NamedValue* table, int32_t count, const String_t* word)
{
    const char* text = word->text;
    for (int32_t i = 0; i < count; i++) {
        if (strcmp(table[i].name, text) == 0) {
            return table[i].value;
        }
    }
    return 0;
}

// Starts the page's opening or closing animation. A plain page has none: it only notes which one
// was asked for and returns false.
// @fn 0x00557460 al(ecx,s0)
extern "C" bool DefaultSettingsPage_StartTransition_00557460(neo_DefaultSettingsPage* self, int32_t transition)
{
    if (self->plain == 0) {
        return LayeredPage_StartTransition_00551530(self, transition);
    }
    self->transition = transition;
    return false;
}

// Appends a part that is looked up by its key in a text table when it is drawn.
// @fn 0x00558670 void(ecx,s0,s1)
extern "C" void FlexText_AddKeyPart_00558670(neo_FlexText* self, CText* textSource, const char* key)
{
    FlexTextPart_t* part = &Parts(self)[self->partCount];
    part->kind = kPartKey;
    part->key[kPartKeyChars] = '\0';
    strncpy(part->key, key, kPartKeyChars);
    part->wideText = nullptr;
    part->textSource = textSource;
    self->partCount++;
}

// Appends a part with ready-made text. The text is not copied.
// @fn 0x005586D0 void(ecx,s0)
extern "C" void FlexText_AddTextPart_005586D0(neo_FlexText* self, wchar16* text)
{
    FlexTextPart_t* part = &Parts(self)[self->partCount];
    part->kind = kPartRawText;
    part->wideText = text;
    part->textSource = nullptr;
    self->partCount++;
}

// Makes a text box whose name is also the key of its text.
// @fn 0x00558710 eax(s0,s1,s2,s3)
extern "C" neo_FlexText* FlexText_Create_00558710(const String_t* name, const Vec2* position, const Vec2* boxSize, const Vec2* scale)
{
    void* memory = Mem_Alloc_00580ED0(0x1E8);
    neo_FlexText* item = memory != nullptr ? FlexText_Ctor_00558600(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetPosition(item, position);
    item->boxWidth = boxSize->x;
    item->boxHeight = boxSize->y;
    FlexText_AddKeyPart_00558670(item, &g_GlobalText_0075FC9C, name->text);
    SetScaleIfGiven(item, scale);
    SetStyleColour(item);
    item->selectable = false;
    return item;
}

// Copies the text of one part into a buffer of `capacity` characters, always terminated.
// @fn 0x005587B0 eax(ecx,s0,s1,s2)
extern "C" wchar16* FlexText_GetPartText_005587B0(neo_FlexText* self, const FlexTextPart_t* part, wchar16* buffer, int32_t capacity)
{
    (void)self;
    const wchar16* text = nullptr;
    if (part->kind == kPartKey) {
        text = CText_GetText_0056B730((CText*)part->textSource, part->key, nullptr);
    } else if (part->kind == kPartRawText) {
        text = (const wchar16*)part->wideText;
    }
    CopyWideN_0058A080(buffer, text, capacity - 1);
    buffer[capacity - 1] = 0;
    return buffer;
}

// Width of one line. A justified line fills the box, except the last one.
// @fn 0x00558AE0 st0(ecx,s0,s1,s2,s3)
extern "C" float FlexText_MeasureLine_00558AE0(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount, int32_t index, float spaceWidth)
{
    const FlexTextLine* line = &lines[index];
    int32_t wordCount = line->endWord - line->firstWord;
    if (self->horizontalAlign == kAlignJustify) {
        if (index < lineCount - 1) {
            return self->boxWidth;
        }
    } else if (wordCount <= 1) {
        return line->wordsWidth;
    }
    return (float)((double)(wordCount - 1) * spaceWidth + line->wordsWidth);
}

// Distance from one line to the next, which has its own factor after the end of a paragraph.
// @fn 0x00558C90 st0(ecx,s0,s1,s2)
extern "C" float FlexText_GetLineAdvance_00558C90(neo_FlexText* self, const FlexTextLine* lines, int32_t index, float lineHeight)
{
    if (lines[index].endsParagraph) {
        return self->extraParagraphHeight * lineHeight;
    }
    return self->intraParagraphHeight * lineHeight;
}

// Height of all lines together: the advances between them plus the font height of the last one.
// @fn 0x00558CD0 st0(ecx,s0,s1,s2)
extern "C" float FlexText_GetTextHeight_00558CD0(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount, float lineHeight)
{
    if (lineCount == 0) {
        return 0.0f;
    }
    float lastLine = GetFontHeight_0053EC60(self->font, self->scaleY);
    float height = 0.0f;
    for (int32_t i = 0; i < lineCount - 1; i++) {
        height = FlexText_GetLineAdvance_00558C90(self, lines, i, lineHeight) + height;
    }
    return height + lastLine;
}

// The message is only shown while the game is being saved.
// @fn 0x005592C0 void(ecx)
extern "C" void AutoSave_Render_005592C0(neo_AutoSave* self)
{
    if (self->saving) {
        FlexText_Render_00558E80(self);
    }
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x005592D0 eax(ecx,s0:b)
extern "C" neo_AutoSave* AutoSave_ScalarDeletingDtor_005592D0(neo_AutoSave* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_AutoSave_00664AD8;
    String_t_Dtor_005FDB40(AsString(&self->failPageName));
    String_t_Dtor_005FDB40(AsString(&self->nextPageName));
    DestroyItem(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes the auto-save message and notes which pages follow a good and a failed save.
// @fn 0x00559330 eax(s0,s1,s2,s3)
extern "C" neo_AutoSave* AutoSave_Create_00559330(const String_t* name, const Vec2* position, const String_t* nextPage, const String_t* failPage)
{
    neo_AutoSave* item = (neo_AutoSave*)Mem_Alloc_00580ED0(0x1FC);
    if (item != nullptr) {
        FlexText_Ctor_00558600(item);
        item->vtable = (void**)vt_neo_AutoSave_00664AD8;
        String_t_String_t_005FDA60(AsString(&item->nextPageName));
        String_t_String_t_005FDA60(AsString(&item->failPageName));
        item->type = kItemTypeAutoSave;
        item->saving = false;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetPosition(item, position);
    item->boxWidth = 0.8f;
    item->boxHeight = 0.8f;
    FlexText_AddKeyPart_00558670(item, &g_GlobalText_0075FC9C, name->text);
    item->scaleX = 1.0f;
    item->scaleY = 1.0f;
    SetStyleColour(item);
    item->selectable = false;
    String_t_AssignString_005FDD40(AsString(&item->nextPageName), nextPage);
    String_t_AssignString_005FDD40(AsString(&item->failPageName), failPage);
    return item;
}

// Makes the text box that lists the goals of the level.
// @fn 0x00559410 eax(s0,s1,s2)
extern "C" neo_GoalFlexText* GoalFlexText_Create_00559410(const Vec2* position, const Vec2* boxSize, const Vec2* scale)
{
    void* memory = Mem_Alloc_00580ED0(0x1E8);
    neo_GoalFlexText* item = memory != nullptr ? GoalFlexText_Ctor_005593F0(memory) : nullptr;
    SetPosition(item, position);
    item->boxWidth = boxSize->x;
    item->boxHeight = boxSize->y;
    SetScaleIfGiven(item, scale);
    SetStyleColour(item);
    item->selectable = false;
    return item;
}

// Rebuilds the text from the current goals, one to a line, and draws it.
// @fn 0x00559490 void(ecx)
extern "C" void GoalFlexText_Render_00559490(neo_GoalFlexText* self)
{
    self->partCount = 0;
    for (int32_t i = 0; i < kGoalCount; i++) {
        const char* goalKey = g_GoalKeys_0075C7F0[i];
        if (goalKey[0] != '\0') {
            FlexText_AddKeyPart_00558670(self, &g_LevelText_0075FC88, goalKey);
            FlexText_AddKeyPart_00558670(self, nullptr, g_LineFeedKey_006A6030);
        }
    }
    FlexText_Render_00558E80(self);
}

// Destroys the item; bit 0 of the flags also frees its memory. FlexText uses it too.
// @fn 0x005594E0 eax(ecx,s0:b)
extern "C" neo_Item* Text_ScalarDeletingDtor_005594E0(neo_Item* self, uint8_t flags)
{
    DestroyItem(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x0055ADE0 eax(ecx,s0:b)
extern "C" neo_IngameMainPage* IngameMainPage_ScalarDeletingDtor_0055ADE0(neo_IngameMainPage* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_IngameMainPage_00664E74;
    Page_Dtor_00563AF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Draws the page and has the goal list brought up to date.
// @fn 0x0055AE10 void(ecx)
extern "C" void IngameMainPage_Render_0055AE10(neo_IngameMainPage* self)
{
    Page_Render_005640C0(self);
    Goals_RequestRefresh_0041CA06();
}

// Updates the page. Going back, or the resume command, closes the menu and returns to the game.
// @fn 0x0055AE20 void(ecx)
extern "C" void IngameMainPage_Update_0055AE20(neo_IngameMainPage* self)
{
    Page_Update_00565E10(self);
    if (Menu_Back_00548F30() != 0) {
        self->resumeRequested = true;
    }
    if (self->resumeRequested) {
        ClearKeyStates_004B0180();
        ClosePauseMenu_005C4590();
        self->resumeRequested = false;
    }
}

// Opens the page with "ingame save" selected if saving is possible; otherwise with
// "ingame continue" selected and the save item, if there is one, not selectable.
// @fn 0x0055AE60 void(ecx,s0,s1)
extern "C" void IngameMainPage_Activate_0055AE60(neo_IngameMainPage* self, int32_t active, int32_t transition)
{
    (void)active;
    (void)transition;
    String_t itemName;
    String_t_String_t_005FDE50(&itemName, "ingame save");
    neo_Item* saveItem = Page_FindItem_00564040(self, &itemName);
    String_t_Dtor_005FDB40(&itemName);

    if (g_CanSave_0075F758 && saveItem != nullptr) {
        String_t_String_t_005FDE50(&itemName, "ingame save");
        Page_SelectItemByName_005647E0(self, &itemName);
        String_t_Dtor_005FDB40(&itemName);

        String_t_String_t_005FDE50(&itemName, "ingame save");
        Page_FindItem_00564040(self, &itemName)->selectable = true;
        String_t_Dtor_005FDB40(&itemName);
        return;
    }

    String_t_String_t_005FDE50(&itemName, "ingame continue");
    Page_SelectItemByName_005647E0(self, &itemName);
    String_t_Dtor_005FDB40(&itemName);
    if (saveItem != nullptr) {
        saveItem->selectable = false;
    }
}

// Destroys the item; bit 0 of the flags also frees its memory. Save uses it too.
// @fn 0x0055BCD0 eax(ecx,s0:b)
extern "C" neo_SaveAndRun* SaveAndRun_ScalarDeletingDtor_0055BCD0(neo_SaveAndRun* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_SaveAndRun_00664F54;
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x84));
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x7C));
    DestroyItem(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Text colour of the style on top of the style stack.
// @fn 0x0040FA36 eax()
extern "C" uint32_t TextStyle_t_GetTextColour_0040FA36()
{
    return g_TextStyles_006A72E8[g_TextStyleTop_0075F0EC].colour;
}

// TOP, CENTER, BOTTOM or JUSTIFY; anything else counts as TOP.
// @fn 0x0055BDC0 eax(s0)
extern "C" int32_t TextStyle_t_ParseVerticalAlign_0055BDC0(const String_t* word)
{
    return FindNamedValue(g_VerticalAligns_006A7290, 4, word);
}

// LEFT, CENTER, RIGHT or JUSTIFY; anything else counts as LEFT.
// @fn 0x0055BE20 eax(s0)
extern "C" int32_t TextStyle_t_ParseHorizontalAlign_0055BE20(const String_t* word)
{
    return FindNamedValue(g_HorizontalAligns_006A72B0, 4, word);
}

// NONE, OUTLINE or SHADOW; anything else counts as NONE.
// @fn 0x0055BE80 eax(s0)
extern "C" int32_t TextStyle_t_ParseTextEffect_0055BE80(const String_t* word)
{
    return FindNamedValue(g_TextEffects_006A72D0, 3, word);
}

// Draws the box behind a selected text, larger than the text by the selection offsets.
// @fn 0x0055C150 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10)
extern "C" void Item_DrawSelectionBox_0055C150(const wchar16* text, float x, float y, float scaleX, float scaleY, uint32_t red,
                                               uint32_t green, uint32_t blue, uint32_t alpha, int32_t font, word_t unused)
{
    (void)unused;
    float left = x - g_SelectionOffsetLeft_0075F0D8;
    float top = y - g_SelectionOffsetTop_0075F0DC;
    float width = (float)((double)GetTextWidth_00543F30(text, scaleX, font, true) + g_SelectionOffsetLeft_0075F0D8 + g_SelectionOffsetRight_0075F0E0);
    float height = (float)((double)GetFontHeight_0053EC60(font, scaleY) + g_SelectionOffsetTop_0075F0DC + g_SelectionOffsetBottom_0075F0E4);
    CIm_t_DrawSprite_0042041B(left, top, width, height, red, green, blue, alpha, nullptr, false, 0, 0);
}

// Draws the item's picture, if it has one, and looks its texture up the first time.
// @fn 0x0055C3E0 void(ecx,s0)
extern "C" void Item_DrawPicture_0055C3E0(neo_Item* self, const Vec2* position)
{
    String_t* pictureName = AsString(&self->pictureName);
    if (String_t_Equals_005FDA80(pictureName, "")) {
        return;
    }
    if (self->texture == nullptr) {
        MenuManager_t_GetInstance_00562DF0();  // the lookup is a member function but uses no fields
        self->texture = MenuManager_t_FindTexture_005626C0(pictureName);
    }
    uint8_t alpha = (uint8_t)(int32_t)((double)self->pictureAlpha * self->fade);
    CIm_t_DrawSprite_0042041B(position->x, position->y, self->pictureWidth, self->pictureHeight, self->pictureRed, self->pictureGreen,
                              self->pictureBlue, alpha, self->texture, false, 0, 0);
}

// Makes a plain menu item.
// @fn 0x0055C4A0 eax(s0,s1,s2)
extern "C" neo_Item* Item_Create_0055C4A0(const String_t* name, const String_t* textKey, const Vec2* position)
{
    void* memory = Mem_Alloc_00580ED0(0x78);
    neo_Item* item = memory != nullptr ? Item_Ctor_0055C040(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    SetStyleColour(item);
    item->selectable = true;
    return item;
}

// left 0, middle 1, right 2, no (or anything else) 3.
// @fn 0x0055C500 eax(s0)
extern "C" int32_t Item_ParsePictureAlign_0055C500(String_t* word)
{
    if (String_t_Equals_005FDA80(word, "left")) {
        return 0;
    }
    if (String_t_Equals_005FDA80(word, "middle")) {
        return 1;
    }
    if (String_t_Equals_005FDA80(word, "right")) {
        return 2;
    }
    String_t_Equals_005FDA80(word, "no");  // the answer makes no difference
    return 3;
}

// Width of the item's text, 0 if it has none.
// @fn 0x0055C560 st0(ecx,s0)
extern "C" float Item_GetWidth_0055C560(neo_Item* self, word_t unused)
{
    (void)unused;
    if (String_t_Equals_005FDA80(AsString(&self->textKey), "")) {
        return 0.0f;
    }
    const wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, self->textKey, nullptr);
    return GetTextWidth_00543F30(text, self->scaleX, self->font, true);
}

// True if the left mouse button is down over the item.
// @fn 0x0055C660 al(ecx)
extern "C" bool Item_WasClicked_0055C660(neo_Item* self)
{
    if (!IsLeftMouseDown()) {
        return false;
    }
    Vec2 mouse;
    mouse.x = g_InputState_0076BE7C.mouseX;
    mouse.y = g_InputState_0076BE7C.mouseY;
    CentredToScreen_0053E0D0(&mouse);
    return Item_IsMouseOver_0055C2F0(self, &mouse);
}

// Makes a picture item; its name is also the name of the texture.
// @fn 0x0055CA50 eax(s0,s1,s2)
extern "C" neo_Picture* Picture_Create_0055CA50(const String_t* name, const Vec2* position, const Vec2* size)
{
    void* memory = Mem_Alloc_00580ED0(0x8C);
    neo_Picture* item = memory != nullptr ? Picture_Ctor_0055CA00(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->pictureName), name);
    item->pictureX = position->x;
    item->pictureY = position->y;
    item->pictureWidth = size->x;
    item->pictureHeight = size->y;
    SetStyleColour(item);
    item->selectable = false;
    return item;
}

// Losing the selection also cancels a pending resume.
// @fn 0x0055CC40 void(ecx,s0:b)
extern "C" void Command_SetSelected_0055CC40(neo_Command* self, bool selected)
{
    self->selected = selected;
    if (!selected) {
        self->resumePending = false;
    }
}

// Builds in `result` the text between the parentheses of a command such as "name(argument)".
// Original quirk: without a closing parenthesis it reads past the end of the text.
// @fn 0x0055D210 eax(s0,s1)
extern "C" String_t* Command_GetArgument_0055D210(String_t* result, String_t* command)
{
    String_t_String_t_005FDE50(result, "");
    int32_t i = String_t_IndexOf_005FDB80(command, '(');
    for (;;) {
        char c = command->text[i + 1];
        i++;
        if (c == ')') {
            break;
        }
        String_t_AppendChar_005FE030(result, c);
    }
    return result;
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055D280 eax(ecx,s0:b)
extern "C" neo_KeyBinding* KeyBinding_ScalarDeletingDtor_0055D280(neo_KeyBinding* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_KeyBinding_00665120;
    String_t_Dtor_005FDB40(AsString(&self->keyName));
    DestroyItem(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes the item that shows and changes the key of one action, given by its name.
// @fn 0x0055D2D0 eax(s0,s1,s2,s3)
extern "C" neo_KeyBinding* KeyBinding_Create_0055D2D0(const String_t* name, const Vec2* position, String_t* actionName, const Vec2* scale)
{
    void* memory = Mem_Alloc_00580ED0(0x88);
    neo_KeyBinding* item = memory != nullptr ? KeyBinding_Ctor_0055D250(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetStyleColour(item);
    String_t_AssignString_005FDD40(AsString(&item->textKey), name);
    SetPosition(item, position);
    item->scaleX = scale->x;
    item->scaleY = scale->y;
    item->actionIndex = -1;
    item->selectable = true;
    item->editing = false;
    CallThis<void>(VFUNC(item, ITEM_SET_SELECTED), item, (int32_t) false);
    item->selectable = false;
    for (int32_t i = 0; i < kActionCount; i++) {
        if (String_t_Equals_005FDA80(actionName, g_ActionNames_006A71B8[i])) {
            item->actionIndex = i;
        }
    }
    return item;
}

// Width of the box around a key name: that of the "right mouse button" text, adjusted for the language.
// @fn 0x0055D380 st0(ecx)
extern "C" float KeyBinding_GetBoxWidth_0055D380(neo_KeyBinding* self)
{
    const wchar16* text = CText_GetMouseRightText_0056B7B0(&g_GlobalText_0075FC9C);
    float scale = (float)((double)self->scaleX + (double)0.1f);
    float width = GetTextWidth_00543F30(text, scale, g_CurrentFont_0075AD9C, true);
    if (g_Language_007605DC < kLanguageCount) {
        width = g_KeyBoxWidthScales_006A73B8[g_Language_007605DC] * width;
    }
    return width;
}

// Starts a new game in the chosen slot: resets the profile and asks for a save. The next update
// sees the outcome.
// @fn 0x0055D3F0 void(ecx)
extern "C" void SaveAndRun_Update_0055D3F0(neo_SaveAndRun* self)
{
    g_0075F0F1 = true;
    if (g_NewGameSaveStarted_0075F0F0) {
        g_NewGameSaveStarted_0075F0F0 = false;
        if (g_LoadSave_007605F0.state != kLoadSaveState3B) {
            g_0075CA04 = true;
        }
        return;
    }
    if (Menu_Accept_00548DE0() == 0 && !IsLeftMouseDown()) {
        return;
    }
    g_SaveSlot_0076B314 = self->slot;
    ResetLevelRecords_0056A3C0();
    CMhGlobalData_ResetProfile_0056BFF0(&g_GlobalData_007604AC, 0);
    SetCurrentLevelName_004B0510(0);
    ((SaveProfile_t*)g_GlobalData_007604AC.profile)->lastCompletedLevel = -1;
    ((SaveProfile_t*)g_GlobalData_007604AC.profile)->nextLevel = -1;
    ((SaveProfile_t*)g_GlobalData_007604AC.profile)->currentLevel = -1;
    if (IsLeftMouseDown()) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
    }
    g_SaveRequest_0076B304 = kRequestNewGameSave;
    g_NewGameSaveStarted_0075F0F0 = true;
}

// Follows the loading of saved games: opens the page its result calls for and asks for the slots
// to be scanned if that has not been done. Returns true if the menu may go on.
// @fn 0x0055D7A0 al()
extern "C" bool LoadGame_UpdateLoadState_0055D7A0()
{
    bool ready = true;
    int32_t state = g_LoadSave_007605F0.state;
    if (state == kLoadSaveState3B) {
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "loadsave");
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &pageName, 1);
        String_t_Dtor_005FDB40(&pageName);
        return false;
    }
    if (g_SaveOperationActive_0075F0F2) {
        switch (state) {
        case 0x2E:
        case 0x2F:
        case 0x3B:  // never reached, handled above
            g_SaveOperationActive_0075F0F2 = false;
            g_LoadSave_007605F0.state = 0;
            MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
            ready = false;
            break;
        case 0x26: {
            g_SaveOperationActive_0075F0F2 = false;
            String_t pageName;
            String_t_String_t_005FDE50(&pageName, "main");
            MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &pageName, 1);
            String_t_Dtor_005FDB40(&pageName);
            g_SaveOperationActive_0075F0F2 = false;
            ready = false;
            break;
        }
        case 0:
        case 0x25:
        case 0x2C:
        case 0x32:
            g_SaveOperationActive_0075F0F2 = false;
            ready = false;
            break;
        default:
            break;
        }
    }
    if (CLoadSave_AreSlotsScanned_0056C490(&g_LoadSave_007605F0) == 0) {
        g_SaveRequest_0076B304 = kRequestScanSlots;
        g_SaveOperationActive_0075F0F2 = true;
        ready = false;
    }
    return ready;
}

// Opens the page the item is named after when it is accepted or clicked.
// @fn 0x0055DAB0 void(ecx)
extern "C" void LinkToPage_Update_0055DAB0(neo_LinkToPage* self)
{
    if (Menu_Accept_00548DE0() == 0 && !Item_WasClicked_0055C660(self)) {
        return;
    }
    int32_t openMode = AT(uint8_t, &self->openMode, 0);
    MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->name), openMode);
    InputState_t_ConsumeButtons_0056F390(&g_InputState_0076BE7C);
    if (IsLeftMouseDown()) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
    }
}

// Goes back to the saved value and applies it.
// @fn 0x0055DFE0 void(ecx)
extern "C" void Slider_Restore_0055DFE0(neo_Slider* self)
{
    void* apply = VFUNC(self, ITEM_APPLY);
    self->value = self->savedValue;
    CallThis<void>(apply, self);
}

// Makes a slider, then lets it fetch the current value of its setting.
// @fn 0x0055DFF0 eax(s0,s1,s2,s3,s4,s5,s6)
extern "C" neo_Slider* Slider_Create_0055DFF0(const String_t* name, const String_t* textKey, const Vec2* position, const Vec2* barPosition,
                                              float maximum, float step, float value)
{
    void* memory = Mem_Alloc_00580ED0(0x90);
    neo_Slider* item = memory != nullptr ? Slider_Ctor_0055DBC0(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    item->maximum = maximum;
    item->step = step;
    item->value = value;
    item->barX = barPosition->x;
    item->barY = barPosition->y;
    SetStyleColour(item);
    CallThis<void>(VFUNC(item, ITEM_REFRESH), item);
    return item;
}
